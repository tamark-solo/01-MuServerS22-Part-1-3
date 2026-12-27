"""Farm spots of MonsterSpawn.xml: compact groups of one monster (7x7 tiles) on the hunting places of the Webzen client.

- GuideQuest.txt of MuClient/Data/Lang.mpr: the hunting quests from Lorencia to Raklion (monster, map, place)
- MuServer/Data/MuHelper.xml, HuntAreaInfo: the ten hunting grounds per map of Helper Plus (MapSearchInfo.txt of the client)
- OWN: maps without a place in the client, the thickest places of the server
- TEMPLE: Kardamahal Underground Temple, which has no spawn at all; laid out as Twisted Karutan

A group is filled up to LOW / HIGH monsters. What stands there already counts when it is the same monster (on a ground also the same
element) and does not walk off. Only the blocks "Farm spots" are written, everything else in MonsterSpawn.xml stays. Change the numbers below and run it again:

    python Tools/build_farm_spots.py [--check]
"""
import collections
import random
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "MuServer" / "Data"
SPAWN = DATA / "Monsters" / "MonsterSpawn.xml"
LOW, HIGH = 10, 8       # monsters of a group: places of the guide quests, all others
MOVE = 3                # tiles a monster walks away from its place
OWN = {10: 5, 38: 5, 81: 5, 63: 6, 56: 6, 91: 10, 34: 5}        # map: groups
SKIP_QUEST_MAPS = {91, 110}     # one hint without a real place, both have grounds or OWN
TEMPLE, TEMPLE_NORMAL, TEMPLE_ELITE = 143, (963, 964, 965), (966, 967, 968)
TEMPLE_SINGLES, TEMPLE_GATES = 42, ((123, 20), (107, 11), (111, 148), (124, 41))     # singles per element, places where players arrive
TEMPLE_AREAS = {1: (26, 48), 2: (216, 60), 3: (46, 126), 4: (236, 132), 5: (237, 198)}      # MiniMap.xml
BLOCK = re.compile(r'\t\t<Spot Type="\d" Description="Farm spots[^"]*">.*?</Spot>\r?\n', re.S)
TEMPLE_MAP = re.compile(r'\t<Map Number="143" [^>]*>\r?\n.*?\t</Map>\r?\n', re.S)


def num(node, name, default=0):
    return int(node.get(name) or default)


class World:
    def __init__(self, text):
        self.monster = {num(m, "Index"): m.attrib for m in ET.parse(DATA / "Monsters" / "MonsterList.xml").getroot().iter("Monster")}
        self.files = {num(m, "Number"): m.get("File") for m in ET.parse(DATA / "Map" / "MapList.xml").getroot().iter("Map")
                      if m.get("OccupationState") is None and m.get("MayaState") is None}
        self.names, self.spawns, self.floor = {}, collections.defaultdict(list), {}
        for m in ET.fromstring(text).iter("Map"):
            number = num(m, "Number")
            self.names[number] = m.get("Name")
            for spot in m.iter("Spot"):
                if spot.get("Type") == "0":
                    continue
                for p in spot.iter("Spawn"):
                    x, y = num(p, "StartX"), num(p, "StartY")
                    if spot.get("Type") in "24":        # one monster, up to 3 tiles around its place
                        box = (x, y, x, y, 1)
                    else:
                        box = (x, y, max(x, num(p, "EndX", x) - 1), max(y, num(p, "EndY", y) - 1), num(p, "Count", 1))
                    self.spawns[number].append((num(p, "Index"),) + box + (num(p, "Element"), num(p, "Distance")))

    def tiles(self, number):
        if number not in self.floor:
            self.floor[number] = (DATA / "Map" / "Terrains" / self.files[number]).read_bytes()[3:3 + 65536]
        return self.floor[number]

    def free(self, number, x, y):       # no safe zone, no wall, no hole: the test of CMonsterSetBase::GetPosition
        return 0 <= x < 256 and 0 <= y < 256 and not self.tiles(number)[y * 256 + x] & 0x0D

    def room(self, number, x, y, r=3):
        return sum(self.free(number, a, b) for a in range(x - r, x + r + 1) for b in range(y - r, y + r + 1))

    def farmable(self, index):
        m = self.monster[index]
        return num(m, "RegenTime") <= 60 and m["Name"] != "Evomon" and "Trap" not in m["Name"] and m.get("IsTrap") != "1"

    def inside(self, number, box, element=0, walk=99):
        """monsters of a box by kind; one that stands in a larger area counts with its share"""
        found = collections.Counter()
        for index, x1, y1, x2, y2, count, own, distance in self.spawns[number]:
            w = min(x2, box[2]) - max(x1, box[0]) + 1
            h = min(y2, box[3]) - max(y1, box[1]) + 1
            if w > 0 and h > 0 and distance <= walk and (not element or not own or own == element):
                found[index] += count * w * h / ((x2 - x1 + 1) * (y2 - y1 + 1))
        return found

    def place(self, number, x, y, reach, box=None):
        """the nearest tile with room for a group"""
        best = None
        for a in range(x - reach, x + reach + 1):
            for b in range(y - reach, y + reach + 1):
                if self.free(number, a, b) and (box is None or (box[0] <= a <= box[2] and box[1] <= b <= box[3])):
                    room = min(30, self.room(number, a, b))
                    key = (-room, max(abs(a - x), abs(b - y)), a, b)
                    best = min(best, key) if best else key
        return (best[2], best[3]) if best and -best[0] >= 25 else None

    def missing(self, number, index, x, y, wanted, element=0):
        return max(0, wanted - int(self.inside(number, (x - 3, y - 3, x + 3, y + 3), element, 10)[index]))


def quest_spots(world):
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(ROOT / "Tools" / "LangMprEditor"))
    import lang_mpr_editor
    archive = lang_mpr_editor.MprArchive.open(ROOT / "MuClient" / "Data" / "Lang.mpr")
    name = next(n for n in archive.names() if n.endswith("GuideQuest.txt"))
    lines = archive.get(name).data.decode("cp949", "replace").replace("\r", "").split("\n")
    done, at = set(), 0
    while at + 2 < len(lines):
        if not re.match(r'\d+\t"', lines[at]):
            at += 1
            continue
        row = [v for v in lines[at + 2].split("\t") if v]
        at += 3
        if len(row) < 11 or row[1] != "2":      # 2 = hunt
            continue
        index, number, x, y = int(row[2]), int(row[8]), int(row[9]), int(row[10])
        if number < 0 or number in SKIP_QUEST_MAPS or (number, x, y) in done or not world.farmable(index):
            continue
        done.add((number, x, y))
        spot = world.place(number, x, y, 5)
        if spot:
            yield number, index, spot[0], spot[1], world.missing(number, index, *spot, LOW), 0


def ground_spots(world):
    for a in ET.parse(DATA / "MuHelper.xml").getroot().find("HelperPlus").find("HuntAreaInfo").iter("Area"):
        number, element = num(a, "MapNumber"), num(a, "Element")
        x, y = num(a, "HuntStartX"), num(a, "HuntStartY")
        box = (num(a, "StartX"), num(a, "StartY"), num(a, "EndX"), num(a, "EndY"))
        if not 5 <= box[2] - box[0] <= 40 or not 5 <= box[3] - box[1] <= 40:        # four grounds have a wrong corner
            box = (x - 8, y - 8, x + 8, y + 8)
        spot = world.place(number, x, y, 6, box) or world.place(number, (box[0] + box[2]) // 2, (box[1] + box[3]) // 2, 8)
        if spot is None:
            print("no room: map %d ground %s" % (number, a.get("ID")))
            continue
        if number == TEMPLE:
            yield number, TEMPLE_NORMAL[(element + num(a, "Type")) % 3], spot[0], spot[1], HIGH, element
            continue
        kinds = [(n, i) for i, n in world.inside(number, box).items() if world.farmable(i)]
        if kinds:
            index = max(kinds)[1]
        else:
            index = min((max(abs(s[1] - x), abs(s[2] - y)), s[0]) for s in world.spawns[number] if world.farmable(s[0]))[1]
        yield number, index, spot[0], spot[1], world.missing(number, index, *spot, HIGH, element), element


def own_spots(world):
    for number, groups in OWN.items():
        points = collections.defaultdict(list)
        for index, x1, y1, x2, y2, count, element, _ in world.spawns[number]:
            if world.farmable(index):
                points[index].append(((x1 + x2) // 2, (y1 + y2) // 2, count, element))
        thick = sorted(((-sum(c for a, b, c, _ in places if abs(a - x) <= 5 and abs(b - y) <= 5), index, x, y, element)
                        for index, places in points.items() for x, y, _, element in places))
        each, used, taken = max(1, -(-groups // len(points))), collections.Counter(), []
        for _, index, x, y, element in thick:
            if len(taken) >= groups:
                break
            if used[index] >= each or any(max(abs(x - a), abs(y - b)) < 18 for a, b in taken):
                continue
            spot = world.place(number, x, y, 5)
            if spot:
                used[index] += 1
                taken.append(spot)
                yield number, index, spot[0], spot[1], world.missing(number, index, *spot, HIGH, element), element


def temple_singles(world, spots):
    """every free tile belongs to the element whose area is the shortest way off; singles keep a distance to each other, groups and gates"""
    seeds = [(a, e) for e, a in TEMPLE_AREAS.items()] + [((x, y), e) for x, y, e in spots]
    owner, queue = {}, collections.deque()
    for (x, y), element in seeds:
        near = min((max(abs(a - x), abs(b - y)), a, b) for a in range(256) for b in range(256) if world.free(TEMPLE, a, b))
        if near[1:] not in owner:
            owner[near[1:]] = element
            queue.append(near[1:])
    while queue:
        x, y = queue.popleft()
        for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if (a, b) not in owner and world.free(TEMPLE, a, b):
                owner[(a, b)] = owner[(x, y)]
                queue.append((a, b))
    rng, taken = random.Random(TEMPLE), []
    far = lambda x, y, others, d: all(max(abs(x - a), abs(y - b)) >= d for a, b in others)
    for element in sorted(TEMPLE_AREAS):
        cells = sorted(c for c, e in owner.items() if e == element and world.room(TEMPLE, c[0], c[1], 1) == 9
                       and far(c[0], c[1], TEMPLE_GATES, 13) and far(c[0], c[1], [s[:2] for s in spots], 8))
        rng.shuffle(cells)
        kinds = [k for k in TEMPLE_ELITE for _ in range(2)] + [TEMPLE_NORMAL[i % 3] for i in range(TEMPLE_SINGLES)]
        for distance in (7, 6, 5, 4, 3):
            for c in cells:
                if kinds and far(c[0], c[1], taken, distance):
                    taken.append(c)
                    yield kinds.pop(0), c[0], c[1], element
        if kinds:
            print("temple: %d monsters without a place, element %d" % (len(kinds), element))


def main():
    raw = SPAWN.read_bytes().decode("utf-8")
    text = TEMPLE_MAP.sub("", BLOCK.sub("", raw.replace("\r\n", "\n")))
    world = World(text)
    groups = collections.defaultdict(list)
    for source, spots in (("guide quests", quest_spots(world)), ("hunting grounds", ground_spots(world)), ("map", own_spots(world))):
        for number, index, x, y, count, element in spots:
            groups[(number, source, element > 0)].append((index, x, y, count, element))
    title = lambda i: "\t\t\t<!--(%d) %s [Lv.%s]-->\n" % (i, world.monster[i]["Name"], world.monster[i]["Level"])
    blocks = collections.defaultdict(str)
    for (number, source, elemental), rows in groups.items():
        out, last = '\t\t<Spot Type="%d" Description="Farm spots (%s)">\n' % (3 if elemental else 1, source), None
        for index, x, y, count, element in sorted(rows):
            if count == 0:
                continue
            out += title(index) if index != last else ""
            last = index
            out += '\t\t\t<Spawn Index="%d" Distance="%d" StartX="%d" StartY="%d" EndX="%d" EndY="%d" Dir="-1" Count="%d"%s />\n' % (
                index, MOVE, x - 3, y - 3, x + 4, y + 4, count, ' Element="%d"' % element if elemental else "")     # the end is not part of the area
        blocks[number] += out + "\t\t</Spot>\n" if last is not None else ""
    singles = sorted(temple_singles(world, [(x, y, e) for _, x, y, _, e in groups[(TEMPLE, "hunting grounds", True)]]))
    out, last = '\t\t<Spot Type="4" Description="Single Point Elemental Monsters">\n', None
    for index, x, y, element in singles:
        out += title(index) if index != last else ""
        last = index
        out += '\t\t\t<Spawn Index="%d" Distance="5" StartX="%d" StartY="%d" Dir="-1" Element="%d" />\n' % (index, x, y, element)
    temple = '\t<Map Number="%d" Name="Kardamahal Underground Temple">\n%s\t\t</Spot>\n%s\t</Map>\n' % (TEMPLE, out, blocks.pop(TEMPLE))

    for number, block in blocks.items():
        head = re.search(r'<Map Number="%d" ' % number, text)
        end = text.rfind("\n", 0, text.index("</Map>", head.start())) + 1
        text = text[:end] + block + text[end:]
    at = text.rfind("\n", 0, re.search(r'<Map Number="144" ', text).start()) + 1
    text = text[:at] + temple + text[at:]
    ET.fromstring(text)
    if "\r\n" in raw:
        text = text.replace("\n", "\r\n")
    total = sum(r[3] for (n, _, _), rows in groups.items() for r in rows if n != TEMPLE)
    print("%d groups on %d maps, %d monsters more; temple: %d in groups, %d single" % (
        sum(len(r) for r in groups.values()), len({n for n, _, _ in groups}), total,
        sum(r[3] for r in groups[(TEMPLE, "hunting grounds", True)]), len(singles)))
    if "--check" in sys.argv:
        print("up to date" if text == raw else "MonsterSpawn.xml differs, run without --check")
        return
    SPAWN.write_bytes(text.encode("utf-8"))


if __name__ == "__main__":
    main()
