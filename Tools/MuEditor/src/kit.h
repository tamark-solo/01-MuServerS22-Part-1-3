// Gear of a test character: the Bloodangel set (level 400, 3rd class), the first tier that all 16 classes have, with the same options for
// everybody so the damage of the classes can be compared. It goes to the bag: the server checks class and stats when the player wears it.
#pragma once
#include "gamedata.h"
#include "repo.h"

namespace mu
{
constexpr int KIT_LEVEL = 13, KIT_OPTION = 4;	// +13, luck, additional option +16

struct ClassKit { int armor, right, left, wing; };	// armor: index of the groups 7..11; the others: item type, 0 = none

inline const ClassKit & KitOf(int classCode)
{
	auto t = [](int group, int index) { return group * 512 + index; };
	static const ClassKit kits[CLASS_COUNT] = {
		{ 99, t(5, 41), 0, t(12, 37) },				// Dark Wizard
		{ 98, t(0, 42), t(0, 42), t(12, 36) },		// Dark Knight: a pair, GameServer ObjAttack.cpp adds the damage of both hands
		{ 100, t(4, 28), t(4, 34), t(12, 38) },		// Fairy Elf
		{ 102, t(0, 44), t(0, 44), t(12, 39) },		// Magic Gladiator: a pair
		{ 103, t(2, 22), t(6, 70), t(12, 40) },		// Dark Lord
		{ 101, t(5, 43), t(5, 57), t(12, 43) },		// Summoner
		{ 104, t(0, 46), t(0, 46), t(12, 50) },		// Rage Fighter: a pair
		{ 105, t(3, 19), t(6, 60), t(12, 270) },	// Grow Lancer
		{ 122, t(2, 32), t(6, 87), t(12, 467) },	// Rune Wizard
		{ 180, t(0, 71), t(0, 71), t(12, 472) },	// Slayer: a pair
		{ 212, t(4, 48), t(4, 48), t(12, 489) },	// Gun Crusher: a pair, like its first weapons in StarterInventory.xml
		{ 241, t(5, 41), t(5, 73), t(12, 158) },	// Light Wizard
		{ 259, t(5, 86), t(6, 120), t(12, 27) },	// Lemuria Mage
		{ 306, t(0, 105), 0, t(12, 176) },			// Illusion Knight
		{ 341, t(5, 114), t(5, 133), t(12, 194) },	// Alchemist
		{ 395, t(2, 60), t(6, 102), t(21, 1) } };	// Crusader
	return kits[(classCode >> 4) & 15];
}

// the items of the class, false when ItemList.xml does not have one of them for it
inline bool MakeKit(const GameData & data, int classCode, std::vector<Item> & out)
{
	const ClassKit & k = KitOf(classCode);
	std::vector<int> types = data.SetPieces(8 * 512 + k.armor);
	if (types.size() < 4) return false;		// some classes wear no helm or no gloves
	for (int type : { k.right, k.left, k.wing }) if (type) types.push_back(type);

	out.clear();
	for (int type : types)
	{
		const ItemInfo * i = data.Find(type);
		if (!i || !(i->classMask & (1u << ((classCode >> 4) & 15)))) return false;
		Item it = data.NewItem(type);
		it.setLevel(KIT_LEVEL);
		it.setLuck(true);
		it.setSkill(i->skill > 0);
		if (!data.IsWing(type)) it.setOption(KIT_OPTION);
		if (i->setId[0] > 0) it.setAncient(1 | 8);	// first set of the piece, +10 of its stat
		it.setDurability(data.MaxDurability(type, KIT_LEVEL, false, it.ancient() != 0));
		out.push_back(it);
	}
	return true;
}

// first free place of the bag (8 x 8) and of its bought extensions (8 x 4 each), -1 = full
inline int FreeBagSlot(const GameData & data, const std::vector<Item> & items, const Item & it, int extensions)
{
	auto size = [&](const Item & x, int & w, int & h) { const ItemInfo * i = data.Find(x.type()); w = i ? i->width : 1; h = i ? i->height : 1; };
	int w, h;
	size(it, w, h);
	for (int block = 0; block <= std::min(extensions, 4); ++block)
	{
		const int first = block == 0 ? 12 : 76 + (block - 1) * 32, rows = block == 0 ? 8 : 4;
		std::vector<char> used(8 * rows);
		for (int s = 0; s < 8 * rows; ++s)
		{
			if (items[first + s].empty()) continue;
			int ow, oh;
			size(items[first + s], ow, oh);
			for (int y = s / 8; y < std::min(s / 8 + oh, rows); ++y) for (int x = s % 8; x < std::min(s % 8 + ow, 8); ++x) used[y * 8 + x] = 1;
		}
		for (int y = 0; y + h <= rows; ++y)
			for (int x = 0; x + w <= 8; ++x)
			{
				bool ok = true;
				for (int j = 0; j < h && ok; ++j) for (int n = 0; n < w && ok; ++n) ok = !used[(y + j) * 8 + x + n];
				if (ok) return first + y * 8 + x;
			}
	}
	return -1;
}

// all or nothing; the pieces the character already has (worn or in the bag) are not given again
inline bool GiveKit(Repo & repo, const GameData & data, const wstring & account, const wstring & name)
{
	if (!repo.GuardOffline(account)) return false;
	Row c;
	if (!repo.src->One(CHR, L"Character", { { L"Name", name }, { L"AccountID", account } }, c)) return repo.Fail(L"Không tìm thấy nhân vật " + name + L".");
	std::vector<Item> kit, items = DecodeItems(FromHex(Get(c, L"Inventory")), INVENTORY_SLOTS);
	if (!MakeKit(data, (int)GetInt(c, L"Class"), kit)) return repo.Fail(L"Không thấy đủ bộ Bloodangel của class này trong ItemList.xml. Hãy kiểm tra thư mục Data ở trang Kết nối.");

	std::map<int, int> have;
	for (int s = 0; s < 204; ++s) if (!items[s].empty()) ++have[items[s].type()];	// 204.. = personal shop
	std::vector<Item> give;
	for (const Item & it : kit) if (--have[it.type()] < 0) give.push_back(it);
	if (give.empty()) return repo.Fail(name + L" đã có đủ bộ đồ test.");

	auto area = [&](const Item & it) { const ItemInfo * i = data.Find(it.type()); return i->width * i->height; };
	std::stable_sort(give.begin(), give.end(), [&](const Item & a, const Item & b) { return area(a) > area(b); });
	std::vector<int> places;
	for (const Item & it : give)
	{
		const int slot = FreeBagSlot(data, items, it, (int)GetInt(c, L"InventoryExpansion"));
		if (slot < 0) return repo.Fail(L"Túi đồ của " + name + L" không đủ chỗ cho " + ToStr(give.size()) + L" món. Hãy dọn bớt túi rồi thử lại.");
		items[slot] = it;
		places.push_back(slot);
	}
	for (int slot : places) if (!repo.NewSerial(items[slot])) return false;
	return repo.SaveInventory(account, name, c, items);
}
}
