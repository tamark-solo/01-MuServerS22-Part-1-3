"""Restores the IGC rows and the English texts of the client item tables after a Webzen client update.

A Webzen update replaces MuClient/Data/Local/item.bmd, itemtooltip.bmd and itemtooltiptext.bmd by the Korean files, without the
items added by IGC (flags, jewels 20,500-508, gems 19,210-289, ...). This takes the numbers of the updated file, the texts of a
reference file and adds the rows that only the reference has.

    python restore_item_tables.py --ref <folder with the reference .bmd> --cur <folder with the updated .bmd> --out <folder>

The reference used on 2026-12-25 is git commit aa45eac9a (MuClient/Data/Local).
"""
import argparse
import struct
from pathlib import Path

XOR = (0xFC, 0xCF, 0xAB)	# per record
KEY = 0xE2F1				# GenerateCheckSum2 (main.exe 0x006B3ECF) of the encrypted records
TEXT_XOR = 0xF1				# itemtooltiptext.bmd only: second XOR of the whole record


def checksum(data, key=KEY):
    result = (key << 9) & 0xFFFFFFFF
    for i, (value,) in enumerate(struct.iter_unpack("<I", data[:len(data) & ~3])):
        result = result ^ value if (i + key) % 2 == 0 else (result + value) & 0xFFFFFFFF
        if i % 4 == 0:
            result ^= ((key + result) & 0xFFFFFFFF) >> ((i % 8) + 1)
    return result


def crypt(record, extra=0):
    return bytes(c ^ XOR[j % 3] ^ extra for j, c in enumerate(record))


def load(path, size, counted, extra=0):
    data = path.read_bytes()
    body = data[4 if counted else 0:-4]
    if struct.unpack("<I", data[-4:])[0] != checksum(body):
        raise SystemExit("%s: bad checksum" % path)
    if len(body) % size or (counted and struct.unpack("<I", data[:4])[0] != len(body) // size):
        raise SystemExit("%s: unexpected record size" % path)
    return [crypt(body[i:i + size], extra) for i in range(0, len(body), size)]


def save(path, rows, counted, extra=0):
    body = b"".join(crypt(r, extra) for r in rows)
    path.write_bytes((struct.pack("<I", len(rows)) if counted else b"") + body + struct.pack("<I", checksum(body)))


def merge(ref, cur, key, text):
    """text: (first, last) byte range taken from the reference when the row is in both files."""
    old, new = {key(r): r for r in ref}, {key(r): r for r in cur}
    if len(old) != len(ref) or len(new) != len(cur):
        raise SystemExit("duplicated row ids")
    for k, r in new.items():
        if k in old and old[k][text[0]:text[1]].strip(b"\0"):
            new[k] = r[:text[0]] + old[k][text[0]:text[1]] + r[text[1]:]
    added = [k for k in old if k not in new]
    new.update((k, old[k]) for k in added)
    return [new[k] for k in sorted(new)], added


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("ref", "cur", "out"):
        ap.add_argument("--" + name, type=Path, required=True)
    a = ap.parse_args()

    # item.bmd: int id at 0, name at 0x210 (64 bytes)
    rows, added = merge(load(a.ref / "item.bmd", 708, True), load(a.cur / "item.bmd", 708, True),
                        lambda r: struct.unpack_from("<I", r)[0], (0x210, 0x250))
    save(a.out / "item.bmd", rows, True)
    print("item.bmd: %d rows, %d added" % (len(rows), len(added)))

    # itemtooltip.bmd: 11264 rows, the used ones first; short group, short index, name at 4 (64 bytes)
    used = lambda t: [r for i, r in enumerate(t) if i == 0 or any(r)]
    ref, cur = (load(p / "itemtooltip.bmd", 136, False) for p in (a.ref, a.cur))
    rows, added = merge(used(ref), used(cur), lambda r: struct.unpack_from("<HH", r), (4, 68))
    save(a.out / "itemtooltip.bmd", rows + [bytes(136)] * (len(cur) - len(rows)), False)
    print("itemtooltip.bmd: %d rows, %d added" % (len(rows), len(added)))

    # itemtooltiptext.bmd: short id, text at 2
    rows, added = merge(load(a.ref / "itemtooltiptext.bmd", 260, True, TEXT_XOR), load(a.cur / "itemtooltiptext.bmd", 260, True, TEXT_XOR),
                        lambda r: struct.unpack_from("<H", r)[0], (2, 258))
    save(a.out / "itemtooltiptext.bmd", rows, True, TEXT_XOR)
    print("itemtooltiptext.bmd: %d rows, %d added" % (len(rows), len(added)))


if __name__ == "__main__":
    main()
