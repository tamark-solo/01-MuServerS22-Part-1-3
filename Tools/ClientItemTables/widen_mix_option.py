"""Lets the Goblin recipes of the client take items with an additional option above +16.

Webzen's Mix.bmd asks for an option of exactly 16 (or 20) on the item to upgrade. The server allows +28 (Common.ini Is28Option, Jewel of
Dark Life), and the client (main.exe 0x00A84390) then finds no recipe: the Goblin does nothing. The file of IGC has 16..28 and 20..35.
Run it again after a Webzen client update:

    python widen_mix_option.py [MuClient/Data/Local/mix.bmd]
"""
import struct
import sys
from pathlib import Path

XOR = (0xFC, 0xCF, 0xAB)	# restarts at the header and at each record
GROUPS = 22					# uint32 count of recipes per group
RECORD = 928
MATERIALS = 348				# offset of the first material
MATERIAL = 72				# ushort type from / to, then int32: 8 = option min, 9 = option max
COUNT = 924					# int32 number of materials
WIDER = {16: 28, 20: 35}


def crypt(data):
    return bytes(c ^ XOR[i % 3] for i, c in enumerate(data))


def main():
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2] / "MuClient/Data/Local/mix.bmd"
    data = path.read_bytes()
    head = GROUPS * 4
    total = sum(struct.unpack("<%dI" % GROUPS, crypt(data[:head])))
    if len(data) != head + total * RECORD:
        raise SystemExit("%s: unexpected size" % path)

    out, changed = bytearray(data[:head]), 0
    for i in range(total):
        r = bytearray(crypt(data[head + i * RECORD:head + (i + 1) * RECORD]))
        n = struct.unpack_from("<i", r, COUNT)[0]
        if not 0 <= n <= 8:
            raise SystemExit("recipe %d: %d materials" % (i, n))
        for m in range(n):
            at = MATERIALS + m * MATERIAL + 4 + 8 * 4
            low, high = struct.unpack_from("<ii", r, at)
            if low == high and high in WIDER:
                struct.pack_into("<i", r, at + 4, WIDER[high])
                changed += 1
        out += crypt(r)

    if changed:
        path.write_bytes(out)
    print("%d recipes, %d option limits widened" % (total, changed))


if __name__ == "__main__":
    main()
