"""Puts the English texts back in the client tables after a Webzen (Korean) client update.

It also adds the ancient sets that only the reference has (50-63: Mahes, Bes, ...; the server has them).

Only text columns that are Korean in the updated file are replaced, with the text of the same row of a reference file: the ids
and the numbers stay those of the updated file. serverlist.bmd and Lang.mpr have no reference, their texts are in
client_texts_en.json, with the corrections of the reference texts whose numbers are not those of the updated file.

    python restore_client_texts.py --ref <folder with the reference .bmd> [--local MuClient/Data/Local] [--mpr MuClient/Data/Lang.mpr] [--check]

The reference used on 2026-12-25 is git commit aa45eac9a (MuClient/Data/Local). --check writes nothing.
skill.bmd, movereq.bmd, minimap.bmd, itemleveltooltip.bmd and arcabattlescript.bmd are Korean too, but main.exe 1.21.28.0 does not
read them (Lang.mpr replaced them).
"""
import argparse
import json
import re
import struct
import sys
from pathlib import Path

from restore_item_tables import XOR, checksum, load, save

ROOT = Path(__file__).resolve().parents[2]
E2F1 = 0xE2F1

# file: (header, record, text columns (offset, size), key columns, checksum key or None, XOR restarts at each record)
TABLES = {
    "excellentcommonoption": (4, 120, [(2, 100)], (0, 2), E2F1, True),
    "excellentwingoption": (4, 120, [(2, 100)], (0, 2), E2F1, True),
    "infotooltiptext": (4, 258, [(2, 256)], (0, 2), 0xA4C6, True),
    "itemsetoptiontext": (4, 102, [(1, 100)], (0, 1), E2F1, True),
    "skilltooltiptext": (4, 808, [(2, 256), (268, 256), (532, 256)], (0, 2), E2F1, True),
    "statoptiontext": (4, 260, [(4, 256)], (0, 4), E2F1, True),
    "ruudshopviewinfo": (4, 240, [(4, 64), (68, 64)], (0, 4), E2F1, True),
    "muunoption": (4, 836, [(13, 256), (297, 256), (565, 256)], (0, 8), E2F1, True),
    "helpdata": (0, 136, [(6, 64), (70, 64)], (0, 6), 0xC4F7, True),
    "itemsetoption": (0, 468, [(0, 64), (64, 64)], None, 0xA2F1, True),
    "masterskilltooltip": (0, 808, [(6, 64), (70, 256), (326, 32), (358, 64), (422, 128), (550, 256)], (0, 4), 0x2BC1, True),
    "socketitem": (0, 84, [(12, 64)], None, None, True),
    "quest": (0, 1000, [(6, 34)], None, None, True),
    "jewelofharmonyoption": (0, 180, [(4, 60)], None, None, True),
    "jewelofharmonysmelt": (0, 68, [(4, 60)], (0, 4), None, False),
}
EXTRA = {("masterskilltooltip", 180, 358): b"Requires 'Power Slash Enhancement' of Lv.10 or higher"}	# in another column of the reference

HANGUL = re.compile("[\uac00-\ud7a3]")
FORMAT = re.compile(rb"%[-+0-9.]*l*[a-zA-Z%]")


def xor(data):
    pad = (bytes(XOR) * (len(data) // 3 + 1))[:len(data)]
    return (int.from_bytes(data, "little") ^ int.from_bytes(pad, "little")).to_bytes(len(data), "little")


def text(field):
    return field.split(b"\0")[0]


def korean(field):
    return HANGUL.search(text(field).decode("cp949", "ignore")) is not None


def records(data, header, size, key, restart):
    end = len(data) - (4 if key else 0)
    if (end - header) % size:
        raise SystemExit("unexpected record size")
    if restart:
        return [xor(data[i:i + size]) for i in range(header, end, size)]
    plain = xor(data[header:end])
    return [plain[i:i + size] for i in range(0, len(plain), size)]


def table(name, ref, cur, corrections):
    header, size, columns, ids, key, restart = TABLES[name]
    if key and checksum(cur[header if name != "infotooltiptext" else 4:-4], key) != struct.unpack("<I", cur[-4:])[0]:
        raise SystemExit("%s: bad checksum" % name)
    old, new = (records(d, header, size, key, restart) for d in (ref, cur))
    ident = (lambda i, r: r[ids[0]:ids[1]]) if ids else (lambda i, r: i)
    byid = {}
    for i, r in enumerate(old):
        byid.setdefault(ident(i, r), r)
    changed, left, formats = 0, [], []
    for i, r in enumerate(new):
        for at, length in columns:
            field = r[at:at + length]
            if not korean(field):
                continue
            same = i < len(old) and ident(i, old[i]) == ident(i, r)		# ids can be repeated: the same position first
            other = old[i] if same else byid.get(ident(i, r))
            field_en = text(other[at:at + length]) if other else b""
            field_en = field_en or EXTRA.get((name, i, at), b"")
            for wrong, right in corrections.get(str(i), []):
                field_en = field_en.replace(wrong.encode("ascii"), right.encode("ascii"))
            if not field_en or korean(field_en) or len(field_en) >= length:
                left.append((i, at, text(field).decode("cp949", "replace")))
                continue
            a, b = ([f for f in FORMAT.findall(text(t)) if f != b"%%"] for t in (field_en, field))
            if a != b:
                formats.append((i, at, field_en, text(field).decode("cp949", "replace")))
            r = r[:at] + field_en.ljust(length, b"\0") + r[at + length:]
            changed += 1
        new[i] = r
    body = b"".join(map(xor, new)) if restart else xor(b"".join(new))
    out = cur[:header] + body
    return out + (struct.pack("<I", checksum(body, key)) if key else b""), changed, left, formats


def ancient(ref, cur):
    """The ancient sets (itemsetoption.bmd) and their items (itemsettype.bmd, item code -> 4 set numbers) that only the reference has"""
    names, types = ("itemsetoption.bmd", 468, 0xA2F1), ("itemsettype.bmd", 10, 0xE5F1)
    out, added = {}, set()
    for name, size, key in (names, types):
        for data in (ref[name], cur[name]):
            if checksum(data[:-4], key) != struct.unpack("<I", data[-4:])[0]:
                raise SystemExit("%s: bad checksum" % name)
        old, new = records(ref[name], 0, size, key, True), records(cur[name], 0, size, key, True)
        rows = 0
        for i, r in enumerate(old):
            if name == names[0]:
                missing = text(r[:64]) and not text(new[i][:64])
                if missing:
                    added.add(i)
            else:
                sets, now = ({n for n in struct.unpack("<4H", x[:8]) if n} for x in (r, new[i]))
                missing = now < sets and sets - now <= added	# jewelry can be in several sets
            if missing:
                new[i], rows = r, rows + 1
        body = b"".join(map(xor, new))
        out[name] = body + struct.pack("<I", checksum(body, key)), rows
    return out


def words(data):
    """questwords.bmd: int id, short size, text; each part XORed from the start"""
    at, rows = 0, []
    while at < len(data):
        ident, size = struct.unpack("<IH", xor(data[at:at + 6]))
        rows.append((ident, xor(data[at + 6:at + 6 + size])))
        at += 6 + size
    if at != len(data):
        raise SystemExit("questwords: truncated")
    return rows


def servers(data):
    """serverlist.bmd: short group, name (32), 3 bytes, short size, text"""
    at, rows = 0, []
    while at < len(data):
        head = xor(data[at:at + 39])
        size = struct.unpack("<H", head[37:39])[0]
        rows.append((head, xor(data[at + 39:at + 39 + size])))
        at += 39 + size
    if at != len(data):
        raise SystemExit("serverlist: truncated")
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--ref", type=Path, required=True)
    ap.add_argument("--local", type=Path, default=ROOT / "MuClient/Data/Local")
    ap.add_argument("--mpr", type=Path, default=ROOT / "MuClient/Data/Lang.mpr")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    english = json.loads((Path(__file__).parent / "client_texts_en.json").read_text("utf-8"))
    pending, total_left = {}, 0

    for name in TABLES:
        path = a.local / (name + ".bmd")
        cur = path.read_bytes()
        out, changed, left, formats = table(name, (a.ref / path.name).read_bytes(), cur, english["corrections"].get(name, {}))
        if len(out) != len(cur):
            raise SystemExit("%s: size changed" % name)
        if changed:
            pending[path] = out
        total_left += len(left)
        print("%s: %d texts, %d left, %d with other format codes" % (name, changed, len(left), len(formats)))
        for row in left[:20] + formats[:20]:
            print("   ", *row)

    files = ("itemsetoption.bmd", "itemsettype.bmd")
    current = {n: pending.get(a.local / n) or (a.local / n).read_bytes() for n in files}
    for n, (out, rows) in ancient({n: (a.ref / n).read_bytes() for n in files}, current).items():
        if rows:
            pending[a.local / n] = out
        print("%s: %d rows added" % (n, rows))

    path = a.local / "item.bmd"		# a name of the reference with a broken apostrophe
    rows = load(path, 708, True)
    fixed = [re.sub(rb"(Archangel)[\x80-\xff]+(s )", rb"\1'\2", r[0x210:0x250]).ljust(64, b"\0") for r in rows]
    if any(f != r[0x210:0x250] for f, r in zip(fixed, rows)):
        if not a.check:
            save(path, [r[:0x210] + f + r[0x250:] for f, r in zip(fixed, rows)], True)
        print("item: 1 name")

    path = a.local / "questwords.bmd"
    ref, out, changed = dict(words((a.ref / path.name).read_bytes())), b"", 0
    for ident, t in words(path.read_bytes()):
        if korean(t):
            if ident not in ref or korean(ref[ident]):
                total_left += 1
                print("    questwords", ident, t.decode("cp949", "replace"))
            else:
                t, changed = ref[ident], changed + 1
                for wrong, right in english["corrections"]["questwords"].get(str(ident), []):
                    t = t.replace(wrong.encode("ascii"), right.encode("ascii"))
        out += xor(struct.pack("<IH", ident, len(t))) + xor(t)
    if changed:
        pending[path] = out
    print("questwords: %d texts" % changed)

    path = a.local / "serverlist.bmd"
    out, changed = b"", 0
    for head, t in servers(path.read_bytes()):
        group = str(struct.unpack("<H", head[:2])[0])
        if korean(head[2:34]) or korean(t):
            name, info = english["serverlist"][group]
            info = info.encode("ascii") + b"\0"
            head = head[:2] + name.encode("ascii").ljust(32, b"\0") + head[34:37] + struct.pack("<H", len(info))
            if len(head) != 39:
                raise SystemExit("serverlist: name too long: " + name)
            t, changed = info, changed + 1
        out += xor(head) + xor(t)
    if changed:
        pending[path] = out
    print("serverlist: %d groups" % changed)

    sys.path.insert(0, str(ROOT / "Tools/LangMprEditor"))
    import lang_mpr_editor
    mpr, changed = lang_mpr_editor.MprArchive.open(a.mpr), 0
    for entry in mpr.names():
        if entry.startswith("/Filter"):		# lists of forbidden words and names
            continue
        lines = mpr.get(entry).data.split(b"\n")
        before = changed
        for i, line in enumerate(lines):
            t = line.decode("cp949", "replace")
            if not HANGUL.search(t) or t.lstrip().startswith("/"):
                continue
            for ko, en in english["lang"].get(entry, []) + english["lang"]["*"]:
                t = t.replace(ko, en)
            if entry == "/JPmovereq.txt":	# number, local name, English name
                t = re.sub(r'^(\d+\t)"[^"]*"\t"([^"]*)"', lambda m: '%s"%s"\t"%s"' % (m[1], m[2].replace("_", " "), m[2]), t)
            if entry == "/Text(kor).txt" and t.startswith("5337\t"):	# the Korean text left after the English one
                t = t[:t.index('</FONT>"') + 8] + ("\r" if t.endswith("\r") else "")
            if HANGUL.search(t):
                total_left += 1
                print("    ", entry, i, t[:120])
                continue
            lines[i] = t.encode("cp949")
            changed += 1
        if changed != before:
            mpr.put(entry, b"\n".join(lines))
    print("Lang.mpr: %d lines" % changed)
    print("Korean texts left: %d" % total_left)

    if not a.check:
        for path, out in pending.items():
            path.write_bytes(out)
        if changed:
            mpr.save(a.mpr, backup=False)


if __name__ == "__main__":
    main()
