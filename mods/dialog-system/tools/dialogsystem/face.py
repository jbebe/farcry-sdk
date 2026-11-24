"""Lip motion for a line, as the .lfe record a bark bank's .pfe packs; the layout is in
docs/docs/file-formats/bark-banks.md. The mouth follows the line's loudness, a syllable at a time."""
import struct
import zlib

import numpy as np

# Every retail .lfe carries these 21 FaceFX channels, in this order.
CHANNELS = [0x3E6147AE, 0xF17EDB01, 0x237AE8B0, 0x39A75109, 0xA7247C87, 0x3940E924, 0x2F36FA53, 0x415321DA,
            0x0E12B71D, 0x8CE9FAAD, 0xBFBDEB90, 0x656A8A71, 0x911F0C55, 0xC82A83F1, 0xEA0B0AFB, 0x5F4DBB55,
            0xBA899896, 0x7D185F97, 0xAC8B6730, 0x20470BE2, 0xA4DCC03F]
# The channel that opens the mouth with the voice, and the shapes a syllable takes in turn: the
# channels retail lines key most, from their correlation with the voice (bark-banks.md).
JAW = 0x237AE8B0
SHAPES = [0xF17EDB01, 0xBFBDEB90, 0x3E6147AE, 0x3940E924, 0xA7247C87, 0x8CE9FAAD]
EYEBROW_RAISE = 0xA4DCC03F

HEADER_SIZE = 0x30
TABLE_END = HEADER_SIZE + 20 * len(CHANNELS)
# Four constant bytes between the channel table and the keys, in every retail .lfe.
TABLE_TAIL = bytes.fromhex("d9baf9f3")
KEYS_START = TABLE_END + len(TABLE_TAIL)
LEAD = 0.04
FRAME = 0.01


def _envelope(pcm, rate):
    audio = np.frombuffer(pcm, dtype=np.int16).astype(np.float32) / 32768.0
    hop = int(rate * FRAME)
    frames = max(1, len(audio) // hop)
    rms = np.sqrt(np.mean(audio[: frames * hop].reshape(frames, hop) ** 2, axis=1)) if len(audio) >= hop else np.zeros(1)
    smooth = np.convolve(rms, np.ones(5) / 5, mode="same")
    peak = np.percentile(smooth, 95) or 1.0
    return np.clip(smooth / peak, 0.0, 1.0)


def _syllables(env):
    """Each syllable's peak, as (seconds, loudness 0-1): local maxima above a floor, 90 ms apart."""
    found = []
    for i in range(1, len(env) - 1):
        if env[i] >= 0.2 and env[i] >= env[i - 1] and env[i] > env[i + 1]:
            if found and (i - found[-1][0]) * FRAME < 0.09:
                if env[i] > found[-1][1]:
                    found[-1] = (i, env[i])
                continue
            found.append((i, env[i]))
    return [(i * FRAME, float(level)) for i, level in found]


def channels(pcm, rate):
    """The keys of each channel, (seconds, value), and the line's length."""
    env = _envelope(pcm, rate)
    duration = len(env) * FRAME
    keys = {channel: [] for channel in CHANNELS}
    syllables = _syllables(env)
    previous = -1.0
    for n, (t, level) in enumerate(syllables):
        start = max(previous, t - 0.08, 0.0)
        keys[JAW] += [(start, 0.05), (t - LEAD, 0.2 + 0.45 * level)]
        shape = SHAPES[n % len(SHAPES)]
        keys[shape] += [(max(start, t - 0.1), 0.0), (t - LEAD, 0.3 * level), (min(t + 0.12, duration), 0.0)]
        previous = t
    if syllables:
        keys[JAW].append((min(syllables[-1][0] + 0.12, duration), 0.0))
    if duration > 1.5 and syllables:
        t = max(syllables, key=lambda s: s[1])[0]
        keys[EYEBROW_RAISE] = [(max(t - 0.3, 0.0), 0.0), (t, 0.35), (min(t + 0.6, duration), 0.0)]
    for channel in keys:
        keys[channel] = sorted({round(t, 3): v for t, v in keys[channel] if t >= -LEAD}.items())
    return keys, duration


def record(pcm, rate):
    keys, duration = channels(pcm, rate)
    times = [t for pairs in keys.values() for t, _ in pairs] or [0.0, duration]
    data = b""
    table = b""
    offset = KEYS_START
    for channel in CHANNELS:
        pairs = keys[channel]
        table += struct.pack("<IIIiI", channel, offset, len(pairs), -1, 0)
        data += b"".join(struct.pack("<ff", t, v) for t, v in pairs)
        offset += 8 * len(pairs)
    total = sum(len(pairs) for pairs in keys.values())
    size = KEYS_START + len(data)
    header = struct.pack("<8I", 0x66450002, size, 52, len(CHANNELS), KEYS_START, total, size, 0)
    # The first and last key's times sit between two constants every retail record carries.
    header += struct.pack("<4f", -0.000447, min(times), max(times), 0.16)
    return header + table + TABLE_TAIL + data


def key(sound):
    """A record's key in the .pfe: the CRC-32 of the path the engine would load the loose record from."""
    return zlib.crc32(f"graphics\\characters\\_common\\facial\\generated\\{sound}.lfe".encode())


def _pad(data):
    return data + b"\x7f" * (-len(data) % 16)


def pack(records):
    """A .pfe of (sound id, record) pairs, in the order the bank's sounds are listed."""
    out = _pad(b"\x01\x00\x65\x46" + struct.pack("<I", len(records)) +
               b"".join(struct.pack("<I", key(sound)) for sound, _ in records))
    for _, data in records:
        out += _pad(struct.pack("<I", len(data))) + _pad(data)
    return out
