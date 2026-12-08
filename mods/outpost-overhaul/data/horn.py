"""Write the layer's horn banks from the two horn recordings the user brought, kept beside this script in
horns\\ (not committed): each whole, only its channels averaged so the game can play it from the car.

    python data\\horn.py <work folder>

PyAV reads each recording; `jackall-cli spk new` scaffolds a bank around it on the mod's own ids (0x00F7....:
docs/docs/modding/editing-sound-banks.md, Ids of your own), with the rolloff and the unidentified words of a
retail car sound, and `spk encode` writes layer\\mods\\soundbinary\\<id>.spk. JACKALL_CLI names the CLI if it
is not at its usual place.
"""
import os
import shutil
import subprocess
import sys
import wave

import av
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "scripts"))
from modstatus import MAIN_TREE  # noqa: E402

CLI = os.environ.get("JACKALL_CLI") or os.path.join(MAIN_TREE, "tools", "JackAll", "src", "JackAll.Cli", "bin",
                                                    "Release", "net10.0", "jackall-cli.exe")
# A retail car sound whose rolloff and unidentified words the horn banks copy.
LIKE = os.path.join(MAIN_TREE, "tmp", "gamefiles", "worlds", "worlds", "soundbinary", "0044f150.spk")
LAYER = os.path.join(HERE, "..", "layer", "mods", "soundbinary")
RECORDINGS = os.path.join(HERE, "horns")
# Event id and recording of each horn.
HORNS = (
    (0x00F70000, "car_horn.mp3"),
    (0x00F70003, "truck_horn.mp3"),
)


def run(*args):
    result = subprocess.run([CLI, *args], capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit("jackall-cli %s failed:\n%s%s" % (" ".join(args[:2]), result.stdout, result.stderr))


def mono(path):
    """The recording's rate and its channels averaged, as 16-bit samples, scaled down only where they would clip."""
    with av.open(path) as container:
        stream = container.streams.audio[0]
        frames = [frame.to_ndarray() for frame in container.decode(stream)]
        rate = stream.rate
    samples = np.concatenate(frames, axis=1).astype(float).mean(axis=0)
    return rate, np.int16(samples / max(1.0, np.abs(samples).max()) * 32767)


def main(work):
    os.makedirs(work, exist_ok=True)
    os.makedirs(LAYER, exist_ok=True)
    for event, recording in HORNS:
        rate, samples = mono(os.path.join(RECORDINGS, recording))
        id_text = "%08x" % event
        wav = os.path.join(work, id_text + ".wav")
        with wave.open(wav, "wb") as out:
            out.setnchannels(1)
            out.setsampwidth(2)
            out.setframerate(rate)
            out.writeframes(samples.tobytes())
        folder = os.path.join(work, id_text)
        shutil.rmtree(folder, ignore_errors=True)
        run("spk", "new", "0x" + id_text, wav, "--like", LIKE, "-o", folder)
        run("spk", "encode", os.path.join(folder, id_text + ".xml"))
        shutil.copyfile(os.path.join(folder, id_text + ".spk"), os.path.join(LAYER, id_text + ".spk"))
        print("%s.spk from %s, %.2f s" % (id_text, recording, len(samples) / rate))


if __name__ == "__main__":
    main(sys.argv[1])
