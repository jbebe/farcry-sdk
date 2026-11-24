"""A dialog's voice: its bark bank (.bank, .spk, .pfe), each line streamed from a .sbao, and the
subtitles. The layout is in docs/docs/file-formats/bark-banks.md."""
import hashlib
import re
import struct
import subprocess
import zlib
from dataclasses import dataclass
from pathlib import Path

from . import face
from .graph import Voice
from .model import FREE_MISSIONS, SPEAKERS, DialogError

# The bark tags the engine plays a mission bank's lines under; a tag of a mod's own never plays.
TAG_POOL = ["DIALA", "DIALB", "DIALC", "DIALD", "DIALE", "DIALA1", "DIALA2", "DIALA3", "DIALA4", "DIALB1",
            "DIALB2", "DIALB3", "DIALB4", "GREETAA", "GREETAB", "GREETAC", "GREETAD", "GREETAE", "GREETAF",
            "EXITA", "EXITB", "EXITC", "EXITD", "GREET", "BECKN", "WAITA", "WAITAP"]

BANK_TYPE = 33
RATE = 32000
# Each line is brought to the loudness of the mercenaries' chatter, in LUFS, its peaks limited to the
# ceiling, a linear gain: about -1 dBFS.
LOUDNESS = -14.0
PEAK_CEILING = 0.891
# The rolloff the mercenaries' chatter fades with, out to 80 m; mission dialogue's falls away by 40 m.
ROLLOFF = 0x0044107E
IDS_PER_LINE = 3


@dataclass
class LineVoice:
    name: str
    tag: str
    sound: int
    text: str


def bank_number(character, mission):
    return BANK_TYPE * 42900 + character * 825 + mission * 5


def _crc(text):
    return f"{zlib.crc32(text.encode()):08X}"


def _named(name, text):
    return (f'<value name="text_{name}" type="String">{text}</value>'
            f'<value name="{name}" type="Hash">{_crc(text) if text else "FFFFFFFF"}</value>')


def _state(tag, value):
    return '<object type="State">' + _named("StateTag", tag) + _named("StateValueTag", value) + '</object>'


def bank_xml(speaker, mission, lines, dialog):
    barks = []
    for line in lines:
        spoken = dialog.lines[line.name]
        barks.append(
            '<object type="Bark">' + _named("BarkEventTag", line.tag) + _named("SourceActorTag", speaker) +
            _named("TargetActorTag", "PLY") + '<value name="IsGeneric" type="Bool">False</value>'
            '<object type="EnvironmentStates">' + _state("SPD", "NA") + '</object>'
            '<object type="SourceActorStates">' + _state("MIS", mission) + '</object>'
            '<object type="TargetActorStates" /><object type="BarkVersions"><object type="SoundID">'
            '<value name="HasPlayed" type="Bool">False</value><object type="BarkLines"><object type="Line">' +
            _named("SpeakerName", speaker) + _named("LookAt", "") + _named("GestureTarget", "") +
            _named("FacialEmotion", spoken.emotion) + _named("Gesture", spoken.gesture) +
            '<value name="VariationBank" type="Int32">0</value><value name="ApplyLipSync" type="Bool">True</value>'
            f'<object type="BarkSoundIDs"><object type="SoundID"><value name="SoundID" type="Int32">{line.sound}'
            '</value></object></object></object></object></object></object></object>')
    return '<object hash="6AC71892">' + "".join(barks) + "</object>\n"


def spk_xml(lines, streams):
    out = [f'<SoundBank preamble="0x{lines[0].sound:08x}">']
    for line in lines:
        out.append(f'\t<Play id="0x{line.sound:08x}" sound="0x{line.sound + 1:08x}" rolloff="0x{ROLLOFF:08x}" '
                   'positioned="true" w10="0x00000001" />')
    for line in lines:
        size, samples = streams[line.sound]
        out.append(f'\t<Sample id="0x{line.sound + 1:08x}" audio="0x{line.sound + 2:08x}" w2="0x{size:08x}" '
                   f'w6="0x00000001" w10="0x00000001" w17="0x00000001" w19="0x{RATE:08x}" '
                   f'w20="0x{size * RATE // samples:08x}" w21="0x{samples:08x}" w22="0x{size:08x}" w25="0x00000004" />')
    return "\n".join(out) + "\n</SoundBank>\n"


def sbao(audio_id, ogg):
    """An Ogg Vorbis stream in the 40-byte wrapper retail voice lines use, its GUID made from the id."""
    guid = hashlib.md5(f"dialogsystem/{audio_id:08x}".encode()).digest()
    return (b"\x02\x1f\x00\x10" + struct.pack("<I", 40) + guid + bytes(8) + b"\x00\x00\x00\x50" +
            struct.pack("<I", 2) + ogg)


def gain(source):
    """The gain in dB that brings the line to LOUDNESS."""
    report = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(source), "-ac", "1", "-af",
                             "ebur128", "-f", "null", "-"], capture_output=True, text=True, check=True).stderr
    summary = report[report.rindex("Summary:"):]
    return LOUDNESS - float(re.search(r"I:\s+(-?[\d.]+) LUFS", summary).group(1))


def encode_audio(source, work):
    """The line as 32 kHz mono Ogg Vorbis at the mercenaries' loudness, its 16 kHz samples for the face,
    and its length in samples."""
    ogg = work / (source.stem + ".ogg")
    level = f"volume={gain(source):.2f}dB,alimiter=limit={PEAK_CEILING}:attack=5:release=50:latency=1:level=false"
    # Bit-exact, so the same recording builds the same stream every time.
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(source), "-ac", "1", "-af", level,
                    "-ar", str(RATE), "-c:a", "libvorbis", "-q:a", "4", "-fflags", "+bitexact",
                    "-flags:a", "+bitexact", str(ogg)], check=True)
    pcm = subprocess.run(["ffmpeg", "-loglevel", "error", "-i", str(ogg), "-ac", "1", "-ar", "16000", "-f", "s16le",
                          "-"], capture_output=True, check=True).stdout
    samples = int(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "stream=duration_ts", "-of", "csv=p=0",
                                  str(ogg)], capture_output=True, text=True, check=True).stdout.strip())
    return ogg.read_bytes(), pcm, samples


def plan(dialog, settings, index, first_sound):
    """Where the dialog's lines go: its bank, mission, and each line's tag and sound ids."""
    if len(dialog.lines) > len(TAG_POOL):
        raise DialogError(f"{dialog.source}: {len(dialog.lines)} lines, a bank holds {len(TAG_POOL)}")
    mission = settings.missions[index]
    lines = [LineVoice(name, TAG_POOL[n], first_sound + n * IDS_PER_LINE, line.text)
             for n, (name, line) in enumerate(dialog.lines.items())]
    voice = Voice(bank_number(dialog.character, mission), FREE_MISSIONS[mission], {l.name: l.tag for l in lines})
    return voice, lines


def build(dialog, voice, lines, layer, work, cli):
    """Writes the bank's files into the layer; returns the subtitles as (sound id, text)."""
    barkdata = layer / "mods" / "scripts" / "game" / "barkdata"
    streams_dir = layer / "mods" / "soundbinary" / "loc"
    (barkdata / "loc").mkdir(parents=True, exist_ok=True)
    streams_dir.mkdir(parents=True, exist_ok=True)
    streams, faces = {}, []
    for line in lines:
        ogg, pcm, samples = encode_audio(dialog.lines[line.name].audio, work)
        (streams_dir / f"{line.sound + 2:08x}.sbao").write_bytes(sbao(line.sound + 2, ogg))
        streams[line.sound] = (len(ogg), samples)
        faces.append((line.sound, face.record(pcm, 16000)))
    speaker = SPEAKERS[dialog.character]
    (work / "bank.xml").write_text(bank_xml(speaker, voice.mission, lines, dialog), encoding="utf-8")
    subprocess.run([cli, "fcb", "encode", str(work / "bank.xml"), "-o", str(barkdata / f"{voice.bank}.bank")],
                   check=True, capture_output=True)
    (work / "spk.xml").write_text(spk_xml(lines, streams), encoding="utf-8")
    subprocess.run([cli, "spk", "encode", str(work / "spk.xml"), "-o", str(barkdata / "loc" / f"{voice.bank}.spk")],
                   check=True, capture_output=True)
    (barkdata / f"{voice.bank}.pfe").write_bytes(face.pack(faces))
    return [(line.sound, line.text) for line in lines]
