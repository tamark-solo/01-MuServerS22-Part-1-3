// Class change and level of a test character, with everything the server would have given on the way: free points, points of the class
// quests, master and 4th class points, experience and the quest state. Promote never lowers anything; Lower makes the character what it
// would be right after reaching that class change and level, with its stats back at the start and all the points free.
// Follows GameServer ClassChangeCmd.cpp (ClassUpCommand), QuestInfo.cpp (QuestClear) and MasterSkillSystem.cpp.
#pragma once
#include "gamedata.h"
#include "repo.h"

namespace mu
{
inline bool StartsOn2nd(int base) { return base == 3 || base == 4 || base == 6 || base == 7; }	// MG, DL, RF, GL: no 2nd class change

inline int TierOf(int code)		// 1..5
{
	const int bits = code & 15;
	return bits & 8 ? 5 : bits & 4 ? 4 : bits & 2 ? 3 : bits & 1 ? 2 : 1;
}

inline int ClassOfTier(int base, int tier)
{
	const int bits = (1 << (tier - 1)) - 1;		// 0, 1, 3, 7, 15 and 0, 2, 6, 14
	return (base << 4) | (StartsOn2nd(base) ? bits & ~1 : bits);
}

// the class quests a tier has finished: two bits each, 2 = done, 3 = never taken
inline void FinishQuests(Bytes & quest, int base, int tier)
{
	if (quest.size() < 4) return;
	if (quest[0] == 0) std::fill(quest.begin(), quest.end(), (uint8_t)0xFF);	// what the server does with an empty row
	if (tier >= 4)
	{
		quest[0] = quest[1] = 0xAA;
		quest[2] = tier == 5 ? 0xEA : 0xFA;
		if (tier == 5) quest[3] = 0xEA;
		return;
	}
	const int first = StartsOn2nd(base) ? 4 : 0, last = tier == 3 ? 6 : tier == 2 ? 3 : -1;
	for (int q = first; q <= last; ++q) quest[q / 4] = (uint8_t)((quest[q / 4] & ~(3 << (q % 4 * 2))) | (2 << (q % 4 * 2)));
}

// all the free points a character of this class, tier and normal level has received
inline long long EarnedPoints(const GameData & d, int base, int tier, long long normal)
{
	long long points = (normal - 1) * d.levelPoint[base];
	const int last = tier == 5 ? 14 : tier == 4 ? 9 : tier == 3 ? 6 : tier == 2 ? 3 : -1;
	for (int q = StartsOn2nd(base) ? 4 : 0; q <= last; ++q) points += d.questPoint[q][base];
	if (tier >= 2 && !StartsOn2nd(base)) points += std::max(0LL, normal - 220);	// Hero Status: one more point per level above 220
	return points;
}

inline bool TreeSkill(const Row & c)	// a skill of the master or 4th class tree was learned
{
	for (const Magic & m : DecodeMagic(FromHex(Get(c, L"MagicList")))) if (!m.empty() && m.level > 0) return true;
	return false;
}

inline long long TreePoints3rd(const GameData & d, long long master) { return std::min<long long>(master, d.maxMaster3rd); }
inline long long TreePoints4th(const GameData & d, long long master) { return std::max<long long>(0, std::min<long long>(master, d.max4thPoint) - d.maxMaster3rd); }
inline int TopLevel(const GameData & d, int tier) { return d.maxNormal + (tier >= 4 ? d.maxMaster : tier == 3 ? d.maxMaster3rd : 0); }

inline bool Lower(Repo & repo, const GameData & d, const wstring & account, const wstring & name, int tier, int total)
{
	if (!repo.GuardOffline(account)) return false;
	Row c, start;
	if (!repo.src->One(CHR, L"Character", { { L"Name", name }, { L"AccountID", account } }, c)) return repo.Fail(L"Không tìm thấy nhân vật " + name + L".");
	const int base = ((int)GetInt(c, L"Class") >> 4) & 15;
	if (tier < 1 || tier > 5) return repo.Fail(L"Bậc class phải từ 1 đến 5.");
	if (tier == 2 && StartsOn2nd(base)) return repo.Fail(wstring(ClassName(base)) + L" không có bậc 2: hãy chọn bậc 1 hoặc 3.");
	if (total < d.tierLevel[tier] || total > TopLevel(d, tier))
		return repo.Fail(L"Bậc " + ToStr(tier) + L" có level từ " + ToStr(d.tierLevel[tier]) + L" đến " + ToStr(TopLevel(d, tier)) + L".");
	if (TreeSkill(c)) return repo.Fail(name + L" đã học kỹ năng master. Hãy bỏ các kỹ năng có cấp trong tab Skill trước khi hạ.");
	if (!repo.src->One(CHR, L"DefaultClassType", { { L"Class", ToStr(base << 4) } }, start)) return repo.Fail(L"Không thấy chỉ số gốc của class này trong DefaultClassType.");

	const long long normal = std::min(total, d.maxNormal), master = total - normal;
	Row want = { { L"Class", ToStr(ClassOfTier(base, tier)) }, { L"cLevel", ToStr(normal) }, { L"mLevel", ToStr(master) },
		{ L"Experience", ToStr(Repo::NormalExp(normal - 1)) }, { L"mlExperience", L"0" }, { L"mlNextExp", ToStr(Repo::MasterNextExp((int)master, d.maxNormal, d.maxMaster)) },
		{ L"LevelUpPoint", ToStr(EarnedPoints(d, base, tier, normal)) }, { L"mlPoint", ToStr(TreePoints3rd(d, master)) }, { L"i4thSkillPoint", ToStr(TreePoints4th(d, master)) } };
	for (const wchar_t * stat : { L"Strength", L"Dexterity", L"Vitality", L"Energy", L"Leadership" }) want[stat] = ToStr(GetInt(start, stat));
	for (const wchar_t * fruit : { L"FruitAddPoint", L"FruitDecPoint" }) if (c.count(fruit)) want[fruit] = L"0";
	if (tier < 5) for (const wchar_t * mount : { L"GiantMountType", L"GiantMountWear" }) if (c.count(mount)) want[mount] = L"0";
	Bytes quest = FromHex(Get(c, L"Quest"));
	if (quest.size() >= 4)
	{
		std::fill(quest.begin(), quest.begin() + 4, (uint8_t)0xFF);
		FinishQuests(quest, base, tier);
		want[L"Quest"] = Hex(quest.data(), quest.size(), quest.size());
	}
	Row set;
	for (const auto & kv : want)
	{
		const wstring now = Get(c, kv.first);
		if (kv.first == L"Quest" ? FromHex(now) != quest : !c.count(kv.first) || ToInt(now) != ToInt(kv.second)) set[kv.first] = kv.second;
	}
	return set.empty() || repo.SaveCharacter(account, name, set, {}, c);
}

inline bool Promote(Repo & repo, const GameData & d, const wstring & account, const wstring & name, int tier, int total)
{
	if (!repo.GuardOffline(account)) return false;
	Row c, start;
	if (!repo.src->One(CHR, L"Character", { { L"Name", name }, { L"AccountID", account } }, c)) return repo.Fail(L"Không tìm thấy nhân vật " + name + L".");
	const int code = (int)GetInt(c, L"Class"), base = (code >> 4) & 15, before = TierOf(code);
	const long long oldNormal = GetInt(c, L"cLevel"), oldMaster = GetInt(c, L"mLevel");
	if (tier < 1 || tier > 5) return repo.Fail(L"Bậc class phải từ 1 đến 5.");
	if (tier == 2 && StartsOn2nd(base)) return repo.Fail(wstring(ClassName(base)) + L" không có bậc 2: hãy chọn bậc 3.");
	tier = std::max(tier, before);
	total = std::max(total, (int)(oldNormal + oldMaster));

	const int top = TopLevel(d, tier);
	if (total < d.tierLevel[tier] && tier > before) return repo.Fail(L"Bậc " + ToStr(tier) + L" cần level từ " + ToStr(d.tierLevel[tier]) + L" trở lên.");
	if (total > top) return repo.Fail(L"Bậc " + ToStr(tier) + L" chỉ lên tới level " + ToStr(top) + L". Muốn cao hơn hãy chọn bậc lớn hơn.");
	if (!repo.src->One(CHR, L"DefaultClassType", { { L"Class", ToStr(base << 4) } }, start)) return repo.Fail(L"Không thấy chỉ số gốc của class này trong DefaultClassType.");

	const long long normal = std::max<long long>(oldNormal, std::min(total, d.maxNormal)), master = std::max<long long>(oldMaster, total - normal);
	Row set;
	auto raise = [&](const wchar_t * column, long long value) { if (GetInt(c, column) < value) set[column] = ToStr(value); };
	if (tier > before) set[L"Class"] = ToStr(ClassOfTier(base, tier));
	raise(L"cLevel", normal);
	raise(L"mLevel", master);
	raise(L"Experience", Repo::NormalExp(normal - 1));

	long long spent = 0;	// points already in the stats; the fruits added theirs on top
	for (const wchar_t * stat : { L"Strength", L"Dexterity", L"Vitality", L"Energy", L"Leadership" }) spent += std::max(0LL, GetInt(c, stat) - GetInt(start, stat));
	raise(L"LevelUpPoint", EarnedPoints(d, base, tier, normal) + GetInt(c, L"FruitAddPoint") - spent);

	// skill tree points: the whole amount while no tree skill was learned, else only those of the new levels
	const bool learned = TreeSkill(c);
	raise(L"mlPoint", TreePoints3rd(d, master) + (learned ? GetInt(c, L"mlPoint") - TreePoints3rd(d, oldMaster) : 0));
	raise(L"i4thSkillPoint", TreePoints4th(d, master) + (learned ? GetInt(c, L"i4thSkillPoint") - TreePoints4th(d, oldMaster) : 0));
	const long long next = Repo::MasterNextExp((int)master, d.maxNormal, d.maxMaster);
	if (tier >= 3 && GetInt(c, L"mlNextExp") != next)
	{
		set[L"mlNextExp"] = ToStr(next);
		set[L"mlExperience"] = L"0";
	}

	if (c.count(L"Quest"))
	{
		const Bytes old = FromHex(Get(c, L"Quest"));
		Bytes quest = old;
		FinishQuests(quest, base, tier);
		if (quest != old) set[L"Quest"] = Hex(quest.data(), quest.size(), quest.size());
	}
	if (tier == 5 && c.count(L"GiantMountType")) raise(L"GiantMountType", 1);
	raise(L"Money", Repo::TEST_ZEN);
	raise(L"Ruud", Repo::TEST_RUUD);
	if (!set.empty() && !repo.SaveCharacter(account, name, set, {}, c)) return false;

	Row p;
	repo.src->One(ACC, L"T_InGameShop_Point", { { L"AccountID", account } }, p);
	const long long coins = GetInt(p, L"WCoin");
	if (coins < Repo::TEST_WCOIN && !repo.AddCoins(account, false, Repo::TEST_WCOIN - coins)) return false;

	// the 4th class change also gives the Scroll of Gray Oblivion
	if (before < 4 && tier >= 4)
	{
		Item scroll = Item::make(13 * 512 + 155);
		scroll.setDurability(1);
		return repo.GiveGremory(account, name, 2, scroll, 7, 0);
	}
	return true;
}
}
