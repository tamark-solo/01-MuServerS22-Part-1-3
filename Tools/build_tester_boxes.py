"""Boxes of the test shop: one per level step, each gives the whole gear of the class that opens it (Gremory Case).

Reads MuServer/Data/Items/ItemList.xml and writes the bags in MuServer/Data/ItemBags. Run again after ItemList.xml changes.
"""
import re
from pathlib import Path

DATA = Path(__file__).resolve().parent.parent / "MuServer" / "Data"
CLASSES = [("DW", "DarkWizard"), ("DK", "DarkKnight"), ("ELF", "FairyElf"), ("MG", "MagicGladiator"), ("DL", "DarkLord"), ("SU", "Summoner"),
           ("RF", "RageFighter"), ("GL", "GrowLancer"), ("RW", "RuneWizard"), ("SLA", "Slayer"), ("GC", "GunCrusher"), ("LW", "LightWizard"),
           ("LM", "LemuriaMage"), ("IK", "IllusionKnight"), ("AC", "Alchemist"), ("CR", "Crusader")]
FIRST_WEAPON = {"DW": [(5, 3)], "DK": [(2, 2), (2, 2)], "ELF": [(4, 2), (4, 15)], "MG": [(5, 3), (2, 2)], "DL": [(2, 2)], "SU": [(5, 16)], "RF": [(2, 2), (2, 2)],
                "GL": [(3, 13)], "RW": [(2, 28)], "SLA": [(0, 3), (0, 3)], "GC": [(4, 42), (4, 42)], "LW": [(5, 3)], "LM": [(5, 82)], "IK": [(0, 101)],
                "AC": [(5, 110)], "CR": [(2, 55)]}
PAIR = {"DK", "MG", "RF", "SLA", "GC"}      # one weapon in each hand
STEPS = [("20,73", 400, r"Blood ?angel", 25, "-3;3"), ("20,74", 800, r"Holl?y ?angel", 76, "-3;4"), ("20,75", 1200, r"Manticore", 106, "-3;2"), ("20,76", 1600, r"Imperial", 106, "-3;2")]
FILES = {"20,72": "Item_(20,72,0)_Blood_Angel_Armor_Box_(1)", "20,73": "Item_(20,73,0)_Blood_Angel_Armor_Box_(2)", "20,74": "Item_(20,74,0)_Blood_Angel_Armor_Box_(3)",
         "20,75": "Item_(20,75,0)_Blood_Angel_Armor_Box_(4)", "20,76": "Item_(20,76,0)_Blood_Angel_Weapon_Box", "14,385": "Item_(14,385,0)_Mysterious_Box",
         "20,86": "Item_(20,86,0)_[Speed]_Earring_Box_(Right)"}


def load():
    section, rows = None, {}
    for line in (DATA / "Items" / "ItemList.xml").read_text(encoding="utf-8", errors="replace").splitlines():
        m = re.search(r'<Section Index="(\d+)"', line)
        if m:
            section = int(m[1])
        if "<Item " in line and section is not None:
            a = dict(re.findall(r'(\w+)="([^"]*)"', line))
            rows[section, int(a["Index"])] = a
    return rows


ITEMS = load()


def usable(name, cls):
    return ITEMS[name].get(cls, "0") != "0"


def line(key, level=0, skill=0, luck=0, option=0, exc="-1", ancient=0, socket=0, element=0, dur=None):
    return ('\t\t\t<Item Cat="%d" Index="%d" ItemMinLevel="%d" ItemMaxLevel="%d"%s Skill="%d" Luck="%d" Option="%d" Exc="%s" SetItem="%d" SocketCount="%d" ElementalItem="%d" /> <!-- %s -->'
            % (key[0], key[1], level, level, "" if dur is None else ' Durability="%d"' % dur, skill, luck, option, exc, ancient, socket, element, ITEMS[key]["Name"]))


def gear(short, cls, step, pattern, wing_kind, wing_exc):
    out = []
    ok = [k for k, a in sorted(ITEMS.items()) if a.get("ReqLevel") == str(step) and re.search(pattern, a["Name"], re.I) and usable(k, cls) and not re.search(r"Bound|Speed|\[PC", a["Name"])]
    out += [line(k, 13, 0, 1, 4, "-3;3", 1) for k in ok if 7 <= k[0] <= 11]
    for k in ok:
        if k[0] <= 6:
            two = short in PAIR and ITEMS[k]["Slot"] == "0" and "Two-Hand" not in ITEMS[k]["Name"] and k[0] != 5
            out += [line(k, 13, 1, 1, 4, "-3;3", 1)] * (2 if two else 1)
    wings = [k for k, a in sorted(ITEMS.items()) if a.get("Slot") == "7" and int(a["KindB"]) == wing_kind and usable(k, cls) and "Conqueror" not in a["Name"] and not re.search(r"Bound|\[PC", a["Name"])]
    return out + [line(k, 13 if wing_kind == 25 else 0, 0, 1, 4 if wing_kind == 25 else 0, wing_exc) for k in wings]


def first(short, cls):
    armor = [k for k, a in sorted(ITEMS.items()) if 7 <= k[0] <= 11 and a["KindB"] == "121" and usable(k, cls)]
    out = [line(k, 9, 0, 1, 4, "-3;2") for k in armor]
    out += [line(k, 3 if k == (4, 15) else 9, 1, 1, 4, "-1" if k == (4, 15) else "-3;2", dur=255 if k == (4, 15) else None) for k in FIRST_WEAPON[short]]
    out += [line((12, 29))]
    return out + [line(k, 0, 0, 0, 4, "-3;2") for k in ((13, 21), (13, 23), (13, 13), (13, 12))]


def books(short, cls):
    return [line(k) for k, a in sorted(ITEMS.items()) if a["KindA"] == "10" and usable(k, cls) and k != (12, 26) and not re.search("Bound|Sealed", a["Name"])]


def extras(short, cls):
    out = [line((13, 37)), line((13, 3))]
    if short == "DL":
        out += [line((13, 4)), line((13, 5))]
    out += [line(k, 9, 0, 0, 4, "-3;3") for k in ((13, 21), (13, 24), (13, 13), (13, 12), (13, 28))]
    out += [line(k, 0) for k in ((12, 449), (12, 457))]
    out += [line((12, 208), socket=-2, element=1)] + [line(k, 0, socket=1, element=1) for k in ((12, 221), (12, 231), (12, 241), (12, 251))]
    return out


def write(key, make):
    path = DATA / "ItemBags" / (FILES[key] + ".xml")
    text = path.read_bytes().decode("utf-8-sig")
    nl = "\r\n" if "\r\n" in text else "\n"
    head = text[:text.index("<ItemBag>")].rstrip()
    rows = ["<ItemBag>",
            '<BagConfig Name="%s" ItemRate="10000" SetItemRate="0" SetItemCount="1" MasterySetItemInclude="0" MoneyDrop="0" IsPentagramForBeginnersDrop="0" PartyDropRate="0" PartyOneDropOnly="0" PartyShareType="0" BagUseEffect="-1" BagUseType="2" GCStorageType="2" GCRewardType="17" BagUseRate="10000" />' % FILES[key],
            '<SummonBook Enable="0" DropRate="0" ItemCat="0" ItemIndex="0" />',
            '<AddCoin Enable="0" CoinType="0" CoinValue="0" PlayerMinLevel="1" PlayerMaxLevel="MAX" PlayerMinReset="0" PlayerMaxReset="MAX" />',
            '<Ruud GainRate="0" MinValue="0" MaxValue="0" PlayerMinLevel="1" PlayerMaxLevel="MAX" PlayerMinReset="0" PlayerMaxReset="MAX" />', "",
            '<DropSection UseMode="-1" DisplayName="Section 1">']
    report = []
    for short, cls in CLASSES:
        items = make(short, cls)
        report.append("%s %d" % (short, len(items)))
        flags = " ".join('%s="%d"' % (s, s == short) for s, _ in CLASSES)
        rows += ['\t<DropAllow %s PlayerMinLevel="1" PlayerMaxLevel="MAX" PlayerMinReset="0" PlayerMaxReset="MAX" MapNumber="-1">' % flags,
                 '\t\t<Drop Rate="10000" Type="1" Count="1">'] + items + ["\t\t</Drop>", "\t</DropAllow>"]
    rows += ["</DropSection>", "</ItemBag>", ""]
    path.write_bytes((head + nl * 2 + nl.join(rows).replace("\n", nl) if nl == "\n" else head + nl * 2 + nl.join(rows)).encode())
    print(key, " ".join(report))


write("20,72", first)
for item, step, pattern, kind, exc in STEPS:
    write(item, lambda s, c, a=(step, pattern, kind, exc): gear(s, c, *a))
write("14,385", extras)
write("20,86", books)
