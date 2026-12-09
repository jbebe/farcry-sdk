"""The plugin's fit header: the watch's mount on the forearm bone and each first-person arm's seat offset and strap shift.

    python fit_header.py <mount.json> <seats.json> <strap_shift.json> <fit.h> <name>=<arm model game path> ...
"""
import json
import sys
import zlib

MOUNT, SEATS, STRAPS, TARGET, *ARMS = sys.argv[1:]
BONE = "L D Forearm twist U"
# The CRC-32 the engine knows each arm's model by, in the order the plugin's table lists them.
HASHES = {
    "andre": 0x6929E9EB, "frank": 0x346B3DD8, "hakim": 0xDD8EA3B0, "josip": 0x03FDCFC7, "marty": 0xC59C308A,
    "paul": 0xE845757D, "quarbani": 0x3E349799, "warren clyde": 0x7F67608F, "xianyong": 0x3A437619,
    "warren (characters)": 0x1519F107,
}

mount = json.load(open(MOUNT))["bones"][BONE]["mount_transposed_row_vectors"]
offsets = json.load(open(SEATS))
straps = {key.lower().replace("/", "\\"): value for key, value in json.load(open(STRAPS)).items() if key != "_"}
flat = ["%.6ff," % value for row in mount for value in row]
lines = ["    " + " ".join(flat[i:i + 4]) for i in range(0, 16, 4)]
seats = []
for item in ARMS:
    name, path = item.split("=", 1)
    path = path.lower().replace("/", "\\")
    crc = zlib.crc32(path.encode())
    assert crc == HASHES[name.lower()], "%s: %08X is not the expected %08X" % (name, crc, HASHES[name.lower()])
    seats.append("    {0x%08Xu, %.4ff, %.4ff}, // %s" % (crc, offsets[name], straps.get(path, 0.0), path))

HEADER = """// Written by model\\build-model.ps1 from model\\mount.json and model\\fit.py's measurements: do not edit.
#pragma once

#include <cstdint>

namespace Wristwatch::Fit {

// The watch root's frame on the forearm bone `L D Forearm twist U`, 4x4 rows, the place last.
inline constexpr float kMount[16] = {
%s
};

// Metres by the CRC-32 of the first-person arms' model path: the offset along the dial's normal, negative toward
// the arm, and the strap's shift across the wrist toward the case.
struct Seat {
    uint32_t avatar;
    float offset;
    float strap;
};
inline constexpr Seat kSeats[] = {
%s
};

}
"""
with open(TARGET, "w", newline="\n") as handle:
    handle.write(HEADER % ("\n".join(lines), "\n".join(seats)))
