//////////////////////////////////////////////////////////////////////
// Builds.cpp
// The stat points of the 16 classes, and what a bot gets from the test shop: gear, jewelry, books, bigger bag, Lost Maps.

#include "stdafx.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "Bot.h"

static const char* s_szClass[16] = { "DW", "DK", "ELF", "MG", "DL", "SU", "RF", "GL", "RW", "SLA", "GC", "LW", "LM", "IK", "AC", "CR" };
static const char* s_szStat[5] = { "Sức mạnh", "Nhanh nhẹn", "Thể lực", "Năng lượng", "Mệnh lệnh" };

// ---------------------------------------------------------------- stat points

// Percent of all points: strength, agility, vitality, energy, command. From Scripts\Character\CalcCharacter.lua (damage, defence, speed)
// and FormulaData.xml Character 54..71, 200 / CombatPower (the percent of the skills), the reasons are in wiki/BotTest.md
static const int s_Share[16][5] =
{
	{  0, 20, 25, 55,  0 },	// Dark Wizard: magic damage energy / 9 .. / 4, speed agility / 10
	{ 50, 25, 25,  0,  0 },	// Dark Knight: strength / 6 .. / 4, defence agility / 3
	{ 15, 60, 25,  0,  0 },	// Fairy Elf: agility / 7 .. / 4 against strength / 14 .. / 8
	{ 55, 20, 25,  0,  0 },	// Magic Gladiator: with a sword strength / 6 .. / 4
	{ 45, 10, 20,  0, 25 },	// Dark Lord: strength / 6 + command / 7, his skills command / 20 percent
	{  0, 20, 25, 55,  0 },	// Summoner: energy / 9 .. / 4
	{ 45, 20, 35,  0,  0 },	// Rage Fighter: strength / 7 + vitality / 15
	{ 45, 30, 25,  0,  0 },	// Grow Lancer: strength / 8 + agility / 10, one half of the skills goes by each
	{  0, 20, 25, 55,  0 },	// Rune Wizard: energy, skills + energy / 40 percent
	{ 45, 30, 25,  0,  0 },	// Slayer: strength / 9 + agility / 20
	{  0, 20, 25, 55,  0 },	// Gun Crusher: energy / 8 .. / 4
	{  0, 20, 25, 55,  0 },	// Light Wizard: energy / 5 .. / 3
	{  0, 20, 25, 55,  0 },	// Lemuria Mage: energy / 5 .. / 3
	{ 30, 45, 25,  0,  0 },	// Illusion Knight: agility / 9 + strength / 11, defence strength / 5 + agility / 10
	{  0, 30, 20, 50,  0 },	// Alchemist: energy / 4 .. / 3, defence agility / 2
	{ 45, 30, 25,  0,  0 },	// Crusader: strength / 6 .. / 4, defence agility / 2
};

static bool IsTown(int iMap)
{
	return iMap == 0 || iMap == 2 || iMap == 3 || iMap == 51;
}

// what the best weapon and armour on sale for this level ask for, when it is not much more than the class has anyway
void CBot::GearGoal(int* Goal) const
{
	memset(Goal, 0, sizeof(int) * 5);
	int iAll = this->m_iPoints;

	for (int i = 0; i < 5; i++)
	{
		iAll += this->m_iStats[i];
	}

	struct GOAL { int iScore; int Need[5]; };
	std::map<int, GOAL> Best;

	for (const WORLD_SHOP& Shop : g_World.m_Shops)
	{
		if (IsTown(Shop.iMap) == false || Shop.strFile.find("Tester") != std::string::npos)
		{
			continue;
		}

		for (const WORLD_SHOP_ITEM& Item : Shop.Items)
		{
			std::map<int, WORLD_ITEM>::const_iterator It = g_World.m_Items.find(Item.iType);

			if (It == g_World.m_Items.end() || Item.iType / 512 > 11 || It->second.iSlot < 0 || It->second.iSlot > 6 || It->second.iClass[this->m_iWantedClass] == 0 || It->second.iClass[this->m_iWantedClass] > this->Evolution() ||
				It->second.iReqLevel > this->m_iLevel)
			{
				continue;
			}

			const WORLD_ITEM& Info = It->second;
			GOAL Now = { Info.iDropLevel + Item.iLevel * 3 + this->WeaponFit(Item.iType), { Info.iReqStr ? Info.iReqStr + 5 * Item.iOption : 0, Info.iReqDex, 0, Info.iReqEne, Info.iReqCmd } };
			int iOver = 0;

			for (int i = 0; i < 5; i++)
			{
				iOver += max(0, Now.Need[i] - iAll * s_Share[this->m_iWantedClass][i] / 100);
			}

			if (iOver * 4 <= iAll && (Best.count(Info.iSlot) == 0 || Now.iScore > Best[Info.iSlot].iScore))
			{
				Best[Info.iSlot] = Now;
			}
		}
	}

	for (auto& Pair : this->m_Bag)	// a better piece that waits in the bag
	{
		if (Pair.first >= 12 && this->KeepForLater(Pair.first))
		{
			const WORLD_ITEM& Info = g_World.m_Items[Pair.second.iType];
			GOAL Now = { 0, { Info.iReqStr ? Info.iReqStr + 5 * Pair.second.Option() : 0, Info.iReqDex, 0, Info.iReqEne, Info.iReqCmd } };
			int iOver = 0;

			for (int i = 0; i < 5; i++)
			{
				iOver += max(0, Now.Need[i] - iAll * s_Share[this->m_iWantedClass][i] / 100);
			}

			if (iOver * 3 <= iAll)
			{
				Best[Info.iSlot] = Now;
			}
		}
	}

	for (auto& Pair : Best)
	{
		for (int i = 0; i < 5; i++)
		{
			Goal[i] = max(Goal[i], Pair.second.Need[i]);
		}
	}
}

// the kind of weapon the class fights with
int CBot::WeaponFit(int iType) const
{
	int iGroup = iType / 512;

	if (g_World.m_Items[iType].iSlot != 0)
	{
		return 0;
	}

	switch (this->m_iWantedClass)
	{
		case 0: case 5: case 11: case 12: case 14: return iGroup == 5 ? 500 : 0;
		case 2: return iGroup == 4 ? 500 : 0;
		case 3: return iGroup != 5 ? 500 : 0;	// all points in strength: a staff would be wasted
	}

	return 0;
}

// first what the gear needs, then the stat that is furthest behind its share: an old character with wrong points comes right by itself
void CBot::SpendPoints()
{
	int Goal[5];
	int Spent[5] = {};
	int iSpent = 0;
	this->GearGoal(Goal);

	bool bMany = this->m_iPoints > 150;	// a character that got all its points back

	for (int i = 0; i < (bMany ? 4000 : 90) && this->m_iPoints > 0 && this->m_bDead == false; i++)
	{
		int iAll = this->m_iPoints;

		for (int iStat = 0; iStat < 5; iStat++)
		{
			iAll += this->m_iStats[iStat];
		}

		int iBest = -1;
		int iGap = 0;

		for (int iStat = 0; iStat < 5; iStat++)
		{
			if (Goal[iStat] - this->m_iStats[iStat] > iGap)
			{
				iGap = Goal[iStat] - this->m_iStats[iStat];
				iBest = iStat;
			}
		}

		for (int iStat = 0; iStat < 5 && iGap == 0; iStat++)
		{
			int iMissing = iAll * s_Share[this->m_iWantedClass][iStat] - this->m_iStats[iStat] * 100;
			int iFormer = (iBest < 0) ? -2000000000 : iAll * s_Share[this->m_iWantedClass][iBest] - this->m_iStats[iBest] * 100;
			iBest = (s_Share[this->m_iWantedClass][iStat] > 0 && iMissing > iFormer) ? iStat : iBest;
		}

		PMSG_LVPOINTADD Add{};
		Add.Type = iBest;
		int iBefore = this->Count(S2C_CHARACTER, S2C_CHARACTER_LEVELUP_POINT);
		this->SendSub(Add, C2S_CHARACTER, C2S_CHARACTER_LEVELUP_POINT);
		bool bAnswer = this->Answer(iBefore, S2C_CHARACTER, 2500, S2C_CHARACTER_LEVELUP_POINT);
		int iResult = bAnswer ? this->Last(S2C_CHARACTER, S2C_CHARACTER_LEVELUP_POINT)[4] : -1;

		if (this->Check("Cộng điểm", bAnswer && (iResult & 0xF0) != 0, std::string(s_szClass[this->m_iWantedClass]) + ": " + s_szStat[iBest] + ", kết quả " + std::to_string(iResult) + ", còn " + std::to_string(this->m_iPoints - 1) + " điểm") == false)
		{
			break;
		}

		this->m_iPoints--;
		this->m_iStats[iBest]++;
		Spent[iBest]++;
		iSpent++;
		this->Wait(bMany ? 30 : RandomInt(120, 260));
	}

	if (iSpent >= 15)
	{
		std::string strText;

		for (int i = 0; i < 5; i++)
		{
			strText += Spent[i] ? (strText.empty() ? "" : ", ") + std::string(s_szStat[i]) + " " + std::to_string(Spent[i]) : "";
		}

		this->Say(std::string(s_szClass[this->m_iWantedClass]) + " level " + std::to_string(this->m_iLevel) + " cộng " + strText + "; đang có " + std::to_string(this->m_iStats[0]) + "/" + std::to_string(this->m_iStats[1]) + "/" +
			std::to_string(this->m_iStats[2]) + "/" + std::to_string(this->m_iStats[3]) + (this->m_iWantedClass == 4 ? "/" + std::to_string(this->m_iStats[4]) : ""));
	}
}

// ---------------------------------------------------------------- gear

static int OptionScore(const BAG_ITEM& Item)
{
	int iScore = Item.Option() * 2 + (Item.IsLucky() ? 3 : 0) + (Item.IsAncient() ? 15 : 0);

	for (int i = 0; i < 6; i++)
	{
		iScore += (Item.btInfo[3] >> i & 1) * 6;
	}

	return iScore;
}

// how good a piece of the bag is for this bot, 0: it cannot wear it
int CBot::GearScore(const BAG_ITEM& Item) const
{
	int iScore = this->ItemScore(Item.iType, Item.iLevel, Item.Option());
	const WORLD_ITEM& Info = g_World.m_Items[Item.iType];
	int iLevel = Info.iReqLevel;	// zzzitem.cpp Convert, dump 1406B3C8A

	if (iLevel > 0 && (Info.iKindA == ITEM_KIND_A_PENDANT || Info.iKindA == ITEM_KIND_A_RING))
	{
		iLevel += Item.iLevel * 4 + (Item.IsExcellent() || Item.IsAncient() ? 20 : 0);
	}
	else if (iLevel > 0 && (Info.iKindB == ITEM_KIND_B_WING_1ST || Info.iKindB == ITEM_KIND_B_LORD_CAPE || Info.iKindB == ITEM_KIND_B_RAGEFIGHTER_CAPE || Info.iKindB == ITEM_KIND_B_MONSTER_WING || Info.iKindB == ITEM_KIND_B_PENTAGRAM_ITEM))
	{
		iLevel += Item.iLevel * 4;
	}
	else if (iLevel > 0 && Info.iKindB == ITEM_KIND_B_WING_2ND)
	{
		iLevel += Item.iLevel * 5;
	}

	return (iScore && this->m_iLevel + (this->m_iLevel >= 400 ? this->m_iMasterLevel : 0) >= iLevel) ? iScore + OptionScore(Item) : 0;
}

// a weapon or armour of the bag that is better than the worn one but still asks for more stat points or a few levels: not for sale
bool CBot::KeepForLater(int iPos) const
{
	std::map<int, BAG_ITEM>::const_iterator Item = this->m_Bag.find(iPos);
	const WORLD_ITEM& Info = g_World.m_Items[Item->second.iType];

	if (Item->second.iType / 512 > 11 || Info.iOverlap > 0 || Info.iSlot < 0 || Info.iSlot > 6 || Info.iClass[this->m_iWantedClass] == 0 || Info.iClass[this->m_iWantedClass] > this->Evolution() || Info.iReqLevel > this->m_iLevel + 10)
	{
		return false;
	}

	int iScore = Info.iDropLevel + Item->second.iLevel * 3 + this->WeaponFit(Item->second.iType) + OptionScore(Item->second);

	for (auto& Pair : this->m_Bag)
	{
		const WORLD_ITEM& Other = g_World.m_Items[Pair.second.iType];
		int iOther = Other.iDropLevel + Pair.second.iLevel * 3 + this->WeaponFit(Pair.second.iType) + OptionScore(Pair.second);

		if (Pair.first != iPos && Other.iSlot == Info.iSlot && Pair.second.iType / 512 <= 11 && Other.iClass[this->m_iWantedClass] != 0 && (iOther > iScore || (iOther == iScore && (Pair.first < 12 || Pair.first > iPos))))
		{
			return false;
		}
	}

	return true;
}

// changes everything that lies better in the bag: weapon, armour, wings, jewelry, earrings, pentagram
int CBot::WearBetter()
{
	int iWorn = 0;

	for (int iTry = 0; iTry < 24 && this->m_bDead == false; iTry++)
	{
		int iPos = -1;
		int iTo = -1;
		int iGain = 0;

		for (auto& Pair : this->m_Bag)
		{
			const BAG_ITEM& Item = Pair.second;
			std::map<int, WORLD_ITEM>::const_iterator It = g_World.m_Items.find(Item.iType);

			if (Pair.first < 12 || Pair.first >= 236 || It == g_World.m_Items.end() || It->second.iOverlap > 0 || Item.iType == ITEMGET(4, 7) || Item.iType == ITEMGET(4, 15) || this->m_NoWear.count(Item.iType))
			{
				continue;
			}

			int iSlot = It->second.iSlot;
			int iNew = (iSlot >= 0 && iSlot != 8 && (iSlot <= 11 || (iSlot >= 236 && iSlot <= 238))) ? this->GearScore(Item) : 0;

			if (iNew == 0)
			{
				continue;
			}

			if (iSlot == 10 && this->m_Bag.count(10) && (this->m_Bag.count(11) == 0 || this->GearScore(this->m_Bag[11]) < this->GearScore(this->m_Bag[10])))	// two rings
			{
				iSlot = 11;
			}

			if ((iSlot == 1 && this->m_Bag.count(0) && g_World.m_Items[this->m_Bag[0].iType].bTwoHand) || (iSlot == 0 && this->m_Bag.count(1) && It->second.bTwoHand))
			{
				continue;
			}

			if (iSlot == 1 && this->m_Bag.count(0) && this->m_Bag[0].iType / 512 == 4)	// the other hand of a bow is for its arrows
			{
				continue;
			}

			int iOld = this->m_Bag.count(iSlot) ? max(1, this->GearScore(this->m_Bag[iSlot])) : 0;

			if (iNew - iOld > max(iGain, iOld ? 5 : 0))
			{
				iGain = iNew - iOld;
				iPos = Pair.first;
				iTo = iSlot;
			}
		}

		if (iPos < 0)
		{
			break;
		}

		BAG_ITEM Item = this->m_Bag[iPos];

		if (this->m_Bag.count(iTo))
		{
			int iFree = this->FindFreePlace(this->m_Bag[iTo].iType);

			if (iFree < 0 || this->MoveItem(iTo, iFree) == false)
			{
				this->Log("cannot take off slot %d (free place %d)", iTo, iFree);
				this->m_NoWear.insert(Item.iType);
				continue;
			}

			this->Wait(400);
		}

		bool bOn = this->MoveItem(iPos, iTo);

		if (this->m_bDead)
		{
			break;
		}

		if (this->Check("Mặc đồ", bOn, g_World.ItemName(Item.iType) + " +" + std::to_string(Item.iLevel) + (Item.IsExcellent() ? " excellent" : "") + " vào ô " + std::to_string(iTo) + ", " + s_szClass[this->m_iWantedClass] + " level " +
			std::to_string(this->m_iLevel) + ", chỉ số " + std::to_string(this->m_iStats[0]) + "/" + std::to_string(this->m_iStats[1]) + "/" + std::to_string(this->m_iStats[2]) + "/" + std::to_string(this->m_iStats[3])))
		{
			iWorn++;
		}
		else
		{
			this->m_NoWear.insert(Item.iType);
		}

		this->Wait(RandomInt(400, 900));
	}

	return iWorn;
}

// ---------------------------------------------------------------- the test shop

const WORLD_SHOP* CBot::TestShop() const
{
	for (const WORLD_SHOP& Shop : g_World.m_Shops)
	{
		if (Shop.strFile.find("Tester") != std::string::npos)
		{
			return &Shop;
		}
	}

	return NULL;
}

// uses one thing of the bag; true: it is gone
bool CBot::UseItem(int iType)
{
	int iPos = this->FindBagItem(iType);

	if (iPos < 0)
	{
		return false;
	}

	int iHad = this->CountItem(iType);
	PMSG_USEITEM Use{};
	Use.inventoryPos = iPos;
	this->Pace();
	this->Send(Use, C2S_USE_ITEM);
	return this->WaitFor([&] { return this->CountItem(iType) < iHad; }, 3000);
}

// everything out of the Gremory Case, onto the body or to the merchant, until it is empty or nothing fits any more
void CBot::SortGear(const WORLD_SHOP& Shop, const std::string& strWhat)
{
	for (int i = 0; i < 5; i++)
	{
		size_t iCase = this->m_Case.size();

		if (iCase > 0)
		{
			this->CollectCase(strWhat);
		}

		this->WearBetter();

		if (this->m_Case.empty() || (i > 0 && this->m_Case.size() == iCase))
		{
			break;
		}

		if (this->OpenShop(Shop))
		{
			this->SellJunk();
			this->CloseWindow();
			this->Wait(500);
		}
	}
}

// what a tester does at the shop in Noria: a gear box for every step of levels, jewelry and pets once, books every 40 levels
void CBot::VisitTestShop()
{
	const WORLD_SHOP* lpShop = this->TestShop();
	this->m_dwTestShop = GetTickCount();

	if (lpShop == NULL || this->m_iLevel < 10 || this->m_iMoney < 1000)
	{
		return;
	}

	std::string strBefore = this->m_strDoing;
	this->m_strDoing = "mua đồ ở shop test";
	this->m_NoWear.clear();
	int iTotal = this->m_iLevel + this->m_iMasterLevel;
	int iStep = (iTotal >= 1600) ? 4 : (iTotal >= 1200) ? 3 : (iTotal >= 800) ? 2 : (iTotal >= 400) ? 1 : 0;

	if (this->OpenShop(*lpShop))
	{
		this->SellJunk();
		this->CloseWindow();
		this->Wait(500);
	}

	for (; this->m_iBagPages < 2 && this->FindFreePlace(ITEMGET(14, 162)) >= 0; this->m_iBagPages++)
	{
		bool bUsed = (this->FindBagItem(ITEMGET(14, 162)) >= 0 || this->BuyFrom(*lpShop, ITEMGET(14, 162), 0)) && this->UseItem(ITEMGET(14, 162));

		if (this->Check("Mở rộng túi", bUsed, "Magic Backpack, trước đó đã mở " + std::to_string(this->m_iBagPages) + " trang") == false)
		{
			break;
		}
	}

	if (this->m_iMoney > 1500000000 && this->FreeSpace() == false)
	{
		this->DropJunk();
	}

	if (this->m_iWantedClass == 2 && this->CountItem(ITEMGET(4, 15)) == 0)	// without arrows no bow is worth anything
	{
		this->BuyFrom(*lpShop, ITEMGET(4, 15), 3);
	}

	if (this->m_iBoxStep != iStep || this->NeedsGear())
	{
		if (this->OpenBox(*lpShop, ITEMGET(20, 72) + iStep))
		{
			this->SortGear(*lpShop, "hộp đồ shop test");
			this->m_iBoxStep = iStep;
		}
	}

	if (this->m_iBookLevel == 0 && this->OpenBox(*lpShop, ITEMGET(14, 385)))
	{
		this->SortGear(*lpShop, "hộp trang sức shop test");

		// the pets of the box: one of them is called out
		int iPet = (this->m_iLevel >= 300 && this->FindBagItem(ITEMGET(13, 37)) >= 12) ? ITEMGET(13, 37) : (this->m_iLevel >= 110 && this->FindBagItem(ITEMGET(13, 3)) >= 12) ? ITEMGET(13, 3) : -1;

		if (iPet >= 0 && this->m_bRiding == false)
		{
			this->Dismount();	// one that is still switched on from the last time refuses the next
			this->Check("Thú cưỡi", this->Ride(this->FindBagItem(iPet), true), g_World.ItemName(iPet) + ", level " + std::to_string(this->m_iLevel));
		}
	}

	if (this->m_iBookLevel == 0 || this->m_iLevel >= this->m_iBookLevel + 40)
	{
		if (this->OpenBox(*lpShop, ITEMGET(20, 86)))
		{
			for (int i = 0; i < 4; i++)
			{
				size_t iCase = this->m_Case.size();
				this->CollectCase("hộp sách shop test");
				this->m_NoBook.clear();
				this->LearnSkills(true);

				if (this->m_Case.empty() || (i > 0 && this->m_Case.size() == iCase))
				{
					break;
				}

				if (this->OpenShop(*lpShop))
				{
					this->SellJunk();
					this->CloseWindow();
					this->Wait(500);
				}
			}

			this->m_iBookLevel = this->m_iLevel;
		}
	}

	int iAmmo = (this->m_Bag.count(0) && this->m_Bag[0].iType / 512 == 4 && this->m_iWantedClass == 2) ? (this->NeedsAmmo() ? ITEMGET(4, 15) : 0) : 0;

	for (int i = 0; i < 2 && iAmmo != 0; i++)	// a bow of the box comes without arrows, a crossbow wants bolts
	{
		if (this->BuyFrom(*lpShop, iAmmo, 3) && this->NeedsAmmo())
		{
			this->PutOnItems();
		}

		if (this->NeedsAmmo() == false)
		{
			break;
		}

		iAmmo = ITEMGET(4, 7);
	}

	this->m_NoWear.clear();
	this->m_strDoing = strBefore;
}

// ---------------------------------------------------------------- Kalima

// a Lost Map on the ground opens a gate for three minutes (KalimaGate.cpp), whoever stands on it goes in
bool CBot::Kalima()
{
	static const int s_Level[7] = { 40, 131, 181, 231, 281, 331, 350 };	// KalimaGate.h; Magic Gladiator and Dark Lord could begin 20 levels earlier
	const WORLD_SHOP* lpShop = this->TestShop();
	int iFloor = 0;

	for (int i = 0; i < 7; i++)
	{
		iFloor = (this->m_iLevel >= s_Level[i]) ? i + 1 : iFloor;
	}

	if (lpShop == NULL || iFloor == 0 || this->m_iPkLevel > 3)
	{
		return false;
	}

	static const int s_Weakest[7] = { 17, 32, 46, 62, 79, 95, 111 };	// monsters of the seven floors

	while (iFloor > 1 && s_Weakest[iFloor - 1] > this->MaxMonster())
	{
		iFloor--;
	}

	this->m_strDoing = "đi Kalima";

	auto FindMap = [&] {
		for (auto& Pair : this->m_Bag)
		{
			if (Pair.first >= 12 && Pair.second.iType == ITEMGET(14, 28) && Pair.second.iLevel == iFloor)
			{
				return Pair.first;
			}
		}

		return -1;
	};

	if (s_Weakest[iFloor - 1] > this->MaxMonster() || (FindMap() < 0 && this->BuyFrom(*lpShop, ITEMGET(14, 28), iFloor) == false))
	{
		return false;
	}

	// out of the town: the gate does not open on safe tiles
	std::multimap<int, POINT_XY> Fields;	// by the distance from the shop

	for (const WORLD_SPAWN& Spawn : g_World.m_Spawns)
	{
		POINT_XY Point;
		bool bField = Spawn.iMap == lpShop->iMap && g_World.FindFreePoint(Spawn.iMap, (Spawn.x1 + Spawn.x2) / 2, (Spawn.y1 + Spawn.y2) / 2, 4, Point);

		for (int i = 0; i < 25 && bField; i++)
		{
			bField = g_World.IsSafe(Spawn.iMap, Point.x + (i % 5 - 2) * 2, Point.y + (i / 5 - 2) * 2) == false;
		}

		if (bField)
		{
			Fields.insert(std::make_pair(abs(Point.x - lpShop->x) + abs(Point.y - lpShop->y), Point));
		}
	}

	if (Fields.empty())
	{
		return false;
	}

	std::multimap<int, POINT_XY>::iterator Place = Fields.begin();
	std::advance(Place, RandomInt(0, min(11, (int)Fields.size() - 1)));	// not all on one spot
	POINT_XY Field = Place->second;

	if (this->GoToMapPoint(lpShop->iMap, Field.x, Field.y, 2) == false || g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY))
	{
		this->Log("no place for the gate: field (%d,%d), now at (%d,%d) of map %d", Field.x, Field.y, this->m_iX, this->m_iY, this->m_iMap);
		return false;
	}

	int iPos = FindMap();

	if (iPos < 0)
	{
		return false;
	}

	std::set<int> Others;

	for (auto& Pair : this->m_View)
	{
		Others.insert(Pair.first);
	}

	int iMap = (iFloor == 7) ? 36 : 23 + iFloor;
	PMSG_ITEMTHROW Drop{};
	Drop.px = this->m_iX;
	Drop.py = this->m_iY;
	Drop.Ipos = iPos;
	this->Pace();
	this->Send(Drop, C2S_ITEM_DROP);
	auto Gate = [&] {	// the stones of other players take nobody else in
		VIEW_OBJECT* lpGate = NULL;

		for (auto& Pair : this->m_View)
		{
			if (Pair.second.iClass == 151 + iFloor && Others.count(Pair.first) == 0 && this->Distance(Pair.second.x, Pair.second.y) <= 7)
			{
				lpGate = (lpGate == NULL || this->Distance(Pair.second.x, Pair.second.y) < this->Distance(lpGate->x, lpGate->y)) ? &Pair.second : lpGate;
			}
		}

		return lpGate;
	};
	bool bGate = this->WaitFor([&] { return (Gate() != NULL && this->m_Bag.count(iPos) == 0) || this->m_iMap == iMap; }, 8000);
	std::string strFloor = "Kalima " + std::to_string(iFloor) + ", level " + std::to_string(this->m_iLevel);

	if (this->m_bDead || this->Check("Kalima: mở cổng", bGate, strFloor + (this->m_Bag.count(iPos) ? ", Lost Map còn trong túi. " + this->m_strLastNotice : "")) == false)
	{
		return false;
	}

	if (this->m_iMap != iMap)
	{
		VIEW_OBJECT* lpGate = Gate();

		if (lpGate != NULL)
		{
			this->WalkTo(lpGate->x, lpGate->y, 1, 8000);
		}
	}

	bool bIn = this->WaitFor([&] { return this->m_iMap == iMap; }, 12000);

	if (this->m_bDead || this->Check("Kalima: vào", bIn, strFloor + ", đang ở " + g_World.MapName(this->m_iMap)) == false)
	{
		return false;
	}

	int iKills = this->m_iKills;
	int iDeaths = this->m_iDeaths;
	WORLD_EVENT Event;
	Event.Type = EVENT_MONSTERS;
	Event.strName = "Kalima";
	Event.iNpc = Event.iTicket = Event.iOpen = Event.iDuration = 0;
	this->EventHunt(Event, 150000);
	this->Say("đi " + strFloor + ": hạ " + std::to_string(this->m_iKills - iKills) + " quái" + (this->m_iDeaths > iDeaths ? ", chết ở đó" : ""));

	if (this->m_iMap == iMap)
	{
		this->Check("Kalima: ra", this->WarpTo(0), strFloor + ", ra " + g_World.MapName(this->m_iMap));
	}

	return true;
}
