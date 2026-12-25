"""Builds the X-Shop files of the server from the X-Shop files of the client.

    python build_cash_shop.py            (run in the repository root)

Reads  MuClient/Data/InGameShopScript/512.2014.124/IBSPackage.txt, IBSProduct.txt and MuServer/Data/Items/ItemList.xml.
Writes MuServer/Data/CashShop/512.2014.124/CashItem_Info.xml, CashItem_List.xml, CashItem_Package.xml (their header comments are
kept) and the "stack" products at the end of IBSProduct.txt, which give the shop storage a name for the parts of a split amount.

How the client identifies a purchase (main.exe 1.21.28.0, D2:03, 0x00ABCF10): package number, category, price number (0 when the
package has one price), item code. The shop storage shows an item by product number (Info GUID) and price number (Info ID).
An amount above the stack limit of ItemList.xml (Overlap) is delivered as a package of several stacks.
"""
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from xml.sax.saxutils import quoteattr

CLIENT = Path("MuClient/Data/InGameShopScript/512.2014.124")
SERVER = Path("MuServer/Data/CashShop/512.2014.124")
STACK_PRODUCT = 9001	# first product number of the added stack products
STACK_PRICE = 9001		# first price number
CAPSULES = {(14, 296), (14, 337), (14, 338), (14, 339), (14, 340)}

ELEMENT = {"Fire": 1, "Water": 2, "Earth": 3, "Wind": 4, "Darkness": 5}
# seed sphere 12,395..400: option name of the shop -> item level (Items/Sockets/SocketOption.xml)
SEED = {
    395: ["DMG and Wizardry DMG for every 20Lv", "Attack speed increase", "Maximum Attack/Wizardry increase",
          "Minimum Attack/Wizardry increase", "Attack/Wizardry increase"],
    396: ["Block rating increase", "Defense increase", "Shield protection increase", "Damage reduction", "Damage reflection"],
    397: [None, None, "Skill attack increase", "Attack rating increase"],
    398: [None, "Maximum Life increase", "Maximum Mana increase"],
    399: ["Excellent damage increase", "Excellent damage rate increase", "Critical damage increase", "Critical damage rate increase"],
    400: ["Strength increase", "Agility increase", "Health increase", "Energy increase"],
}
SPECIAL = {
    (12, 449): dict(Level=15, Exc="-3;5"),		# earrings "+15 full option": 5 options
    (12, 457): dict(Level=15, Exc="-3;5"),
    (12, 471): dict(Level=15, Exc="-3;4;1"),	# guardian "+15 full option": 4 options and the elite option
    (20, 123): dict(Type=6, Durability=1),		# season pass vouchers
    (20, 124): dict(Type=6, Durability=1),
}
PERIOD_EQUIP_KIND = {4, 5}	# KindA of rings and pets: an item with an expiry date (Type 2); the others give a buff (Type 1)
INFO = ["GUID", "ID", "Cat", "Index", "Level", "Durability", "Skill", "Luck", "Option", "Exc", "Set", "SocketCount", "SocketInfo",
        "Element", "Type", "Duration", "Description"]
LIST = ["GUID", "iIndex", "iSubIndex", "OptionSelect", "PackageID", "CoinType", "CoinValue", "UniqueID1", "UniqueID2",
        "ShopCategory", "GPRewardValue", "CanBuy", "CanGift", "RandomItemSelect", "Description"]


def rows(path):
    return [l.split("@") for l in path.read_bytes().decode("latin-1").splitlines() if l.strip()]


def element(names, values):
    return "\t<Item " + " ".join("%s=%s" % (n, quoteattr(str(values[n]))) for n in names) + " />"


def write(path, root, lines):
    text = path.read_bytes().decode("ascii").replace("\r\n", "\n")
    head = text[:text.index("<%s>" % root)]
    path.write_bytes((head + "<%s>\n" % root + "\n".join(lines) + "\n</%s>\n" % root).replace("\n", "\r\n").encode("ascii"))


def main():
    items = {}
    for section in ET.parse("MuServer/Data/Items/ItemList.xml").getroot():
        for item in section:
            items[int(section.get("Index")), int(item.get("Index"))] = item.attrib

    packages = rows(CLIENT / "IBSPackage.txt")
    products = [q for q in rows(CLIENT / "IBSProduct.txt") if int(q[0]) < STACK_PRODUCT]
    info, shop, bundles, stacks = [], [], [], {}
    known = {}		# (code, amount) -> (product, price) of a client product with that amount

    def describe(name):
        return re.sub(r"[.;~%']", "", name)[:50]

    def add_info(product, price, code, name, **values):
        entry = dict.fromkeys(INFO, 0)
        entry.update(GUID=product, ID=price, Cat=code[0], Index=code[1], Exc="-1", SocketInfo="-1;-1;-1;-1;-1", Description=describe(name))
        entry.update(values)
        info.append(entry)

    # all prices of the packages that are on sale
    sales = []
    for p in packages:
        code = divmod(int(p[20]), 512)
        prices = [x for x in p[23].split("|") if x]
        found = [q for x in prices for q in products if q[6] == x and q[0] in p[19].split("|")]
        if len(found) != len(prices) or len(prices) != int(p[22]) or any(q[13] != p[20] for q in found):
            sys.exit("package %s: products do not match" % p[2])
        for q in found:
            amount = re.search(r" x(\d+)$", q[1])
            sales.append((p, q, code, int(amount.group(1)) if amount else 1, len(prices)))

    limit = lambda code: max(int(items.get(code, {}).get("Overlap", 0)), 1)
    for p, q, code, amount, _ in sales:
        if amount <= limit(code):
            known.setdefault((code, amount), (q[0], q[6]))

    def stack(code, amount, q):
        """product / price number of one stack, a new client product when the shop has none"""
        if (code, amount) in known:
            return known[code, amount]
        n = len(stacks)
        name = re.sub(r" x\d+$", "", q[1]) + " x%d" % amount
        row = list(q)
        row[0], row[1], row[6] = str(STACK_PRODUCT + n), name, str(STACK_PRICE + n)
        stacks[code, amount] = row
        known[code, amount] = row[0], row[6]
        add_info(row[0], row[6], code, name, Durability=amount)
        return known[code, amount]

    for p, q, code, amount, count in sales:
        item = items.get(code)
        entry = dict.fromkeys(LIST, 0)
        entry.update(GUID=len(shop) + 1, iIndex=p[2], iSubIndex=p[25], OptionSelect=q[6] if count > 1 else 0, CoinType=0 if p[25] == "508" else 1,
                     CoinValue=q[5], UniqueID1=q[0], UniqueID2=q[6], ShopCategory=p[0], CanBuy=int(item is not None),
                     CanGift=int(item is not None and p[9] == "184"), Description=describe(q[1]))

        if amount > limit(code) and code != (20, 122):
            # split: whole stacks, then the rest
            sizes = [amount // 2] * 2 if limit(code) < amount <= 2 * limit(code) and (code, amount // 2) in known and amount % 2 == 0 else \
                [limit(code)] * (amount // limit(code)) + ([amount % limit(code)] if amount % limit(code) else [])
            entry.update(PackageID=len({b[0] for b in bundles}) + 1, UniqueID1=0, UniqueID2=0)
            parts = [stack(code, size, q) for size in sizes]
            bundles += [(entry["PackageID"], i, *part) for i, part in enumerate(parts)]
        else:
            values = dict(SPECIAL.get(code, {}))
            if q[2] == "Duration":
                equip = int(item["KindA"]) in PERIOD_EQUIP_KIND
                values.update(Type=2 if equip else 1, Durability=255 if equip else 0, Duration=q[3])
            elif code == (20, 122):
                values.update(Type=5, Durability=amount)
            elif limit(code) > 1:
                values.update(Durability=amount)
            elif code[0] == 12 and code[1] in SEED:
                values.update(Level=SEED[code[1]].index(q[1]))
            elif code in ((12, 213), (12, 308)):	# "+15 with 5 Empty Socket"
                values.update(Level=15, SocketCount=5, Element=ELEMENT[re.search(r"\((\w+)\)$", q[1]).group(1)])
            elif code == (13, 37):					# CashShop.cpp: 0 black, 1 blue
                values.update(Exc=str(["(Black)", "(Blue)"].index(q[1].split()[-1])), Durability=255)
            name = re.search(r"x(\d+)$", q[1])
            if name and code not in CAPSULES and code != (20, 122) and int(name.group(1)) != amount:
                sys.exit("%s: amount not understood" % q[1])
            add_info(q[0], q[6], code, q[1], **values)
        shop.append(entry)

    if len({e["ID"] for e in info}) != len(info):
        sys.exit("duplicated price numbers")

    write(SERVER / "CashItem_Info.xml", "CashItemInfo", [element(INFO, e) for e in sorted(info, key=lambda e: int(e["ID"]))])
    write(SERVER / "CashItem_List.xml", "CashItemList", [element(LIST, e) for e in shop])
    write(SERVER / "CashItem_Package.xml", "CashItemPackage",
          ['\t<Package GUID="%d" ID="%d" ItemSequence="%d" UniqueID1="%s" UniqueID2="%s" Description="" />' % (i, b, i, a, c) for b, i, a, c in bundles])
    out = products + list(stacks.values())
    (CLIENT / "IBSProduct.txt").write_bytes("".join("@".join(q) + "\r\n" for q in out).encode("latin-1"))
    print("%d prices of %d packages, %d infos, %d bundles, %d added stack products" % (len(shop), len(packages), len(info), len({b[0] for b in bundles}), len(stacks)))
    print("not for sale:", [e["Description"] for e in shop if not e["CanBuy"]])
    print("added:", [q[1] for q in stacks.values()])


if __name__ == "__main__":
    main()
