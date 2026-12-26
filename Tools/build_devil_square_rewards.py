"""Reward bags of Devil Square (ranks 1-5), one DropAllow per class and square: gear and ancient armor only of the receiver's class.

Reads MuServer/Data/Items/ItemList.xml, Items/Ancient/ItemSetType.xml and MuClient/Data/Local/mix.bmd, writes
MuServer/Data/ItemBags/Event_DevilSquare_Rank(1..5)_Reward.xml. Change the tables below, not the bags, and run it again:

    python Tools/build_devil_square_rewards.py
"""
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "MuServer" / "Data"
CLASSES = [("DW", "DarkWizard"), ("DK", "DarkKnight"), ("ELF", "FairyElf"), ("MG", "MagicGladiator"), ("DL", "DarkLord"), ("SU", "Summoner"),
           ("RF", "RageFighter"), ("GL", "GrowLancer"), ("RW", "RuneWizard"), ("SLA", "Slayer"), ("GC", "GunCrusher"), ("LW", "LightWizard"),
           ("LM", "LemuriaMage"), ("IK", "IllusionKnight"), ("AC", "Alchemist"), ("CR", "Crusader")]

# total level of the seven squares (DevilSquare_Classic.xml EntryLevel) and jewels in one stack
SQUARES = [(50, 399, 1), (400, 799, 2), (800, 1099, 3), (1100, 1299, 4), (1300, 1499, 5), (1500, 1699, 6), (1700, "MAX", 8)]
DRAWS = {1: 2, 2: 1, 3: 1, 4: 1, 5: 1}      # rank: draws of the table below
SOLUTION = 4                                # Condor Magical Drops of every win from square 2 (255 make a bound 3rd wing)

BLESS, SOUL, LIFE, CREATION, CHAOS, HARMONY, GUARDIAN = (14, 13), (14, 14), (14, 16), (14, 22), (12, 15), (14, 42), (14, 31)
LOCH, CONDOR_FLAME, CONDOR_FEATHER = (13, 14), (13, 52), (13, 53)
GARUDA_FLAME, GARUDA_FEATHER, SENTENCE = (13, 466), (13, 467), (13, 468)
CONDOR_DROPS = (12, 447)

# n/10000 of one draw: jewels, excellent gear, ancient armor (option +16), then (item, count, rate)
RATES = {
    1: (7500, 2000, 0, [(LOCH, None, 500)]),
    2: (7000, 1400, 800, [(CONDOR_FLAME, None, 500), (CONDOR_FEATHER, None, 300)]),
    3: (5700, 1200, 800, [(SENTENCE, 10, 1400), (CONDOR_FLAME, None, 200), (CONDOR_FEATHER, None, 200), (GARUDA_FLAME, None, 250), (GARUDA_FEATHER, None, 250)]),
}


def load(path):
    section, rows = None, {}
    for row in path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = re.search(r'<Section Index="(\d+)"', row)
        if m:
            section = int(m[1])
        if "<Item " in row and section is not None:
            a = dict(re.findall(r'(\w+)="([^"]*)"', row))
            rows[section, int(a["Index"])] = a
    return rows


ITEMS = load(DATA / "Items" / "ItemList.xml")
SETS = load(DATA / "Items" / "Ancient" / "ItemSetType.xml")


def soul_armor():
    """Armor the client takes for Ancient Hero's Soul (mix 77) and that has an ancient set on the server."""
    raw = (ROOT / "MuClient" / "Data" / "Local" / "mix.bmd").read_bytes()
    out = set()
    for at in range(88, len(raw), 928):
        row = bytes(c ^ b"\xfc\xcf\xab"[i % 3] for i, c in enumerate(raw[at:at + 928]))
        if struct.unpack_from("<i", row, 4)[0] == 77:
            code = struct.unpack_from("<H", row, 348)[0]
            key = (code >> 9, code & 511)
            if any(SETS.get(key, {}).get(t, "0") != "0" for t in ("TierI", "TierII", "TierIII", "TierIV")):
                out.add(key)
    return out


ANCIENT = soul_armor()


def usable(key, cls):
    return ITEMS[key].get(cls, "0") != "0"


def pieces(cls, index):
    return [(part, index) for part in range(7, 12) if (part, index) in ITEMS and usable((part, index), cls)]


def plain_set(cls, top):
    """Best set without level requirement, socket (Type 2) or 380 option (Type 3) up to that drop level."""
    sets = [(int(a["DropLevel"]), k[1]) for k, a in ITEMS.items() if k[0] == 8 and usable(k, cls) and a["Type"] == "1" and a["KindA"] == "3"
            and a["ReqLevel"] == "0" and int(a["DropLevel"]) <= top and "Bound" not in a["Name"]]
    return pieces(cls, max(sets)[1])


def mastery(cls, name):
    return [k for k, a in sorted(ITEMS.items()) if 7 <= k[0] <= 11 and a["KindA"] == "15" and a["Name"].replace(" ", "").lower().startswith(name) and usable(k, cls)]


def gear(cls, square):
    if square == 1:
        return plain_set(cls, 68)
    if square == 2:
        return plain_set(cls, 999)
    return mastery(cls, "bloodangel" if square == 3 else "darkangel")


def item(key, count=None, option=0, exc="-1", ancient=0):
    return ('\t\t\t<Item Cat="%d" Index="%d" ItemMinLevel="0" ItemMaxLevel="0"%s Skill="0" Luck="0" Option="%d" Exc="%s" SetItem="%d" SocketCount="0" ElementalItem="0" /> <!-- %s -->'
            % (key[0], key[1], "" if count is None else ' Durability="%d"' % count, option, exc, ancient, ITEMS[key]["Name"]))


def drop(rate, rows):
    return ['\t\t<Drop Rate="%d" Type="0" Count="1">' % rate] + rows + ["\t\t</Drop>"]


def allow(short, low, high):
    flags = " ".join('%s="%d"' % (s, short in (s, "ALL")) for s, _ in CLASSES)
    return '\t<DropAllow %s PlayerMinLevel="%s" PlayerMaxLevel="%s" PlayerMinReset="0" PlayerMaxReset="MAX" MapNumber="-1">' % (flags, low, high)


def draw():
    out = []
    for number, (low, high, jewels) in enumerate(SQUARES, 1):
        jewel_rate, gear_rate, ancient_rate, extra = RATES[min(number, 3)]
        assert jewel_rate + gear_rate + ancient_rate + sum(r for _, _, r in extra) == 10000
        kinds = [BLESS, SOUL, LIFE, CREATION, CHAOS] + ([HARMONY, GUARDIAN] if number >= 3 else [])
        for short, cls in CLASSES:
            worn = gear(cls, number)
            old = sorted(k for k in ANCIENT if usable(k, cls))
            assert len(worn) >= 4 and len(old) >= 4, (short, number, len(worn), len(old))
            out += ["<!-- Devil Square %d, %s -->" % (number, short), allow(short, low, high)]
            out += drop(jewel_rate, [item(k, jewels) for k in kinds])
            out += drop(gear_rate, [item(k, option=1, exc="-2") for k in worn])
            if ancient_rate:
                out += drop(ancient_rate, [item(k, option=4, ancient=1) for k in old])
            for key, count, rate in extra:
                out += drop(rate, [item(key, count)])
            out.append("\t</DropAllow>")
    return out


HEAD = """<?xml version="1.0" encoding="utf-8"?>
<!--
//~~ Written by Tools\\build_devil_square_rewards.py: change its tables and run it again, a change made here is lost
//~~ Draw sections: rank 1 has two, ranks 2-5 one. Wing Solution: bound items of every win from Devil Square 2
//~~ For detailed explanation of the bags system refer to ### Item Bags System Description ###.txt included in \\Data\\ItemBags\\
-->

<ItemBag>
<BagConfig Name="Event_DevilSquare_Rank(%d)_Reward" ItemRate="10000" SetItemRate="0" SetItemCount="1" MasterySetItemInclude="0" MoneyDrop="0" IsPentagramForBeginnersDrop="0" PartyDropRate="0" PartyOneDropOnly="0" PartyShareType="0" BagUseEffect="-1" BagUseType="2" GCStorageType="2" GCRewardType="13" BagUseRate="10000" />
<SummonBook Enable="0" DropRate="0" ItemCat="0" ItemIndex="0" />
<AddCoin Enable="0" CoinType="0" CoinValue="0" PlayerMinLevel="1" PlayerMaxLevel="MAX" PlayerMinReset="0" PlayerMaxReset="MAX" />
<Ruud GainRate="0" MinValue="1" MaxValue="10" PlayerMinLevel="1" PlayerMaxLevel="MAX" PlayerMinReset="0" PlayerMaxReset="MAX" />
"""


def main():
    table = draw()
    for rank, count in DRAWS.items():
        out = [HEAD % rank]
        for n in range(1, count + 1):
            out += ['<DropSection UseMode="-1" DisplayName="Draw %d">' % n] + table + ["</DropSection>", ""]
        out += ['<DropSection UseMode="-1" DisplayName="Wing Solution">', allow("ALL", 400, "MAX")]
        out += drop(10000, [item(CONDOR_DROPS, SOLUTION)]) + ["\t</DropAllow>", "</DropSection>", "</ItemBag>", ""]
        path = DATA / "ItemBags" / ("Event_DevilSquare_Rank(%d)_Reward.xml" % rank)
        path.write_text("\n".join(out), encoding="utf-8", newline="\r\n")
        print("%s: %d lines, %d KB" % (path.name, len(out), path.stat().st_size // 1024))
    for short, cls in CLASSES:
        print("%-3s" % short, " | ".join(ITEMS[gear(cls, n)[1]]["Name"] + " (%d)" % len(gear(cls, n)) for n in (1, 2, 3, 4)), "| ancient", sum(usable(k, cls) for k in ANCIENT))


if __name__ == "__main__":
    main()
