"""Whether the shipped address table maps Steam RVAs to GOG, so that FCSE::Uplay resolves on both.

    python tools\\FCSE\\tools\\addrlib\\lookup.py 0x004DD4F0 0x00144760
"""
import bisect
import sys
from pathlib import Path

from emit import HEADER, MISSING, decode

TABLE = Path(__file__).resolve().parents[2] / "assets" / "address_table.bin"


def main():
    blob = TABLE.read_bytes()
    refs, targets = decode(blob[HEADER.size:], HEADER.unpack_from(blob)[3])
    unmapped = 0
    for arg in sys.argv[1:]:
        rva = int(arg, 16)
        i = bisect.bisect_left(refs, rva)
        if i < len(refs) and refs[i] == rva and targets[i] != MISSING:
            print(f"0x{rva:08X}  GOG 0x{targets[i]:08X}")
        else:
            unmapped += 1
            print(f"0x{rva:08X}  not mapped: FCSE::Uplay resolves to null on GOG")
    return 1 if unmapped else 0


if __name__ == "__main__":
    sys.exit(main())
