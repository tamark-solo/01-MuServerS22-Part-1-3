//////////////////////////////////////////////////////////////////////
// Mixes.cpp
// The Chaos Goblin. The recipes are those of the client (mix.bmd): the bot lays the materials down as the window of the client
// asks for them and looks at what the server takes, what it gives and what it costs.
#include "stdafx.h"
#include <deque>
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "EnchantItemMix.h"
#include "Bot.h"

#define GOBLIN_NPC		238
#define GOBLIN_MAP		3

struct GOBLIN_PLACE { int iMap; int x; int y; };

static const GOBLIN_PLACE s_Goblins[5] = { { GOBLIN_MAP, 180, 103 }, { 79, 217, 62 }, { 79, 193, 95 }, { 79, 226, 96 }, { 79, 230, 31 } };	// Noria, Loren Market

// the bots of a test spread out: a character sees 75 things at once, and the items on the ground come first
static const GOBLIN_PLACE& Goblin(const CBot& Bot)
{
	return s_Goblins[g_Config.bLab ? Bot.m_iNumber % 5 : 0];
}

struct MIX_STATE	// of all bots together
{
	int iTries = 0;
	int iSuccess = 0;
	int iFail = 0;
	int iRefused = 0;
	std::string strNote;
};

static std::map<int, MIX_STATE> s_State;	// by index in g_World.m_Mixes

static std::string Text(int iValue) { return std::to_string(iValue); }

static std::string MixFeature(const WORLD_MIX& Mix)
{
	int iCode = Mix.iCode;

	switch (Mix.iGroup)
	{
		case 0:
			if (iCode == 2 || iCode == 8 || iCode == 37) return "Goblin: vé event";
			if (iCode == 6 || (iCode >= 15 && iCode <= 17) || (iCode >= 30 && iCode <= 32)) return "Goblin: trái cây, thuốc, đá";
			if (iCode >= 25 && iCode <= 28) return "Goblin: Fenrir";
			if (Mix.iResult >= 0) return "Goblin: bông tai";
			return "Goblin: món khác";
		case 12:
			if (iCode >= 2001 && iCode <= 2024) return "Goblin: +1 đến +9 bằng ngọc";
			if (iCode <= 50) return "Goblin: +10 đến +15";
			if (iCode >= 618 && iCode <= 632) return "Goblin: lõi cánh";
			return "Goblin: đồ huyền thoại";
		case 14: return "Goblin: vũ khí Chaos";
		case 15: case 16: case 17: case 18: return "Goblin: ép cánh";
		case 19: return "Goblin: thẻ Ability";
		case 20: case 21: return "Goblin: ép đồ Ruud";
	}

	return "Ép ở NPC khác";
}

// the mixes that change the main item where it lies: +1 .. +15, wing core, legendary stage and level
static bool KeepsMain(const WORLD_MIX& Mix)
{
	return Mix.iGroup == 12;
}

static bool IsSpiritStone(int iType)
{
	return iType == ITEMGET(12, 99) || (iType >= ITEMGET(12, 404) && iType <= ITEMGET(12, 406));
}

static int StackSize(int iType)
{
	std::map<int, WORLD_ITEM>::const_iterator It = g_World.m_Items.find(iType);
	return (It != g_World.m_Items.end()) ? It->second.iOverlap : 0;
}

// how many pieces of a material the bot puts in: the client leaves some of them open
static int WantedCount(const WORLD_MIX& Mix, size_t i)
{
	const WORLD_MIX_MATERIAL& Material = Mix.Materials[i];

	if (IsSpiritStone(Material.iFrom))
	{
		return 20;	// 5 % each
	}

	if (Mix.iCode == 1 && i > 0)	// chaos weapon: the value of the jewels makes the rate
	{
		return 8;
	}

	return Material.iCountMin;
}

// weapons and armour of the first stages, which every recipe for "any equipment" takes
static bool IsPlainGear(int iType)
{
	std::map<int, WORLD_ITEM>::const_iterator It = g_World.m_Items.find(iType);

	if (It == g_World.m_Items.end())
	{
		return false;
	}

	const WORLD_ITEM& Info = It->second;
	return iType / 512 <= 11 && iType / 512 != 4 && iType % 512 < 18 && Info.iSlot >= 0 && Info.iSlot <= 6 && Info.iCategory == 1 && Info.iOverlap == 0 && Info.strName.find("[") == std::string::npos &&
		Info.strName.find("Archangel") == std::string::npos;
}

static bool Fits(const BAG_ITEM& Item, const WORLD_MIX_MATERIAL& Material)
{
	std::map<int, WORLD_ITEM>::const_iterator It = g_World.m_Items.find(Item.iType);

	if (It == g_World.m_Items.end() || Item.iType < Material.iFrom || Item.iType > Material.iTo)
	{
		return false;
	}

	const WORLD_ITEM& Info = It->second;

	if (Info.iSlot >= 0 && Info.iSlot <= 7 && Info.iOverlap == 0 && Item.iDurability <= 0)	// worn out: the server takes it for no recipe
	{
		return false;
	}

	if (Material.iTo - Material.iFrom > 100 && (Material.iFlags == MIX_FLAG_NORMAL || Material.iFlags == 0) && Material.iCategory == 0 && Material.iKindA == 0 && IsPlainGear(Item.iType) == false)
	{
		return false;
	}

	int iPoints = Item.Option() * (Info.iSlot == 1 && Item.iType / 512 == 6 ? 5 : 4);
	bool bPentagram = Info.iKindA == 8 || (Item.iType >= ITEMGET(12, 200) && Item.iType <= ITEMGET(12, 220)) || (Item.iType >= ITEMGET(12, 306) && Item.iType <= ITEMGET(12, 310)) ||
		(Item.iType >= ITEMGET(12, 499) && Item.iType <= ITEMGET(12, 504));

	if ((Material.iCategory && Info.iCategory != Material.iCategory) || (Material.iKindA && Info.iKindA != Material.iKindA) || (Material.iKindB && Info.iKindB != Material.iKindB))
	{
		return false;
	}

	if (Info.iOverlap == 0 && (Item.iLevel < Material.iLevelMin || Item.iLevel > Material.iLevelMax || iPoints < Material.iOptionMin || iPoints > Material.iOptionMax))
	{
		return false;
	}

	if (Material.iStageMax != 255 && (Item.Option() < Material.iStageMin || Item.Option() > Material.iStageMax))
	{
		return false;
	}

	switch (Material.iFlags)
	{
		case MIX_FLAG_EXCELLENT: return Item.IsExcellent();
		case MIX_FLAG_ANCIENT: return Item.IsAncient();
		case MIX_FLAG_380: return Item.Is380();
		case MIX_FLAG_TAKES_380: return Info.b380 && Item.Is380() == false;
		case MIX_FLAG_SOCKET: return Info.iCategory == 2;
		case MIX_FLAG_PENTAGRAM: return bPentagram;
		case MIX_FLAG_EARRING: return Info.iKindA == 19;
		case MIX_FLAG_HARMONY: return Item.btInfo[6] != 0 && Item.btInfo[6] != 0xFF;
		case MIX_FLAG_NORMAL: return Item.IsExcellent() == false && Item.IsAncient() == false && Item.Is380() == false && Info.iCategory != 2;
	}

	return true;
}

void WriteMixTable()
{
	if (g_World.m_Mixes.empty() || s_State.empty())
	{
		return;
	}

	FILE* fp = fopen((g_Report.m_strFolder + "\\ep-do.csv").c_str(), "wb");

	if (fp == NULL)
	{
		return;
	}

	fprintf(fp, "\xEF\xBB\xBF" "dong,nhom,ma,mon chinh,ty le toi da,lan thu,thanh cong,that bai,bi tu choi,ghi chu\n");

	for (auto& Pair : s_State)
	{
		const WORLD_MIX& Mix = g_World.m_Mixes[Pair.first];
		const MIX_STATE& State = Pair.second;
		fprintf(fp, "%d,\"%s\",%d,\"%s\",%d,%d,%d,%d,%d,\"%s\"\n", Pair.first, MixFeature(Mix).c_str(), Mix.iCode, g_World.ItemName(Mix.Materials[0].iFrom).c_str(), Mix.iMaxRate, State.iTries, State.iSuccess, State.iFail,
			State.iRefused, State.strNote.c_str());
	}

	fclose(fp);
}

// ---------------------------------------------------------------- the bag

int CBot::CountType(int iType, int iLevel) const
{
	int iCount = 0;

	for (auto& Pair : this->m_Bag)
	{
		if (Pair.first >= 12 && Pair.first < 204 && Pair.second.iType == iType && (iLevel < 0 || Pair.second.iLevel == iLevel))
		{
			iCount += StackSize(iType) ? max(1, Pair.second.iDurability) : 1;
		}
	}

	return iCount;
}

int CBot::FindMaterial(const WORLD_MIX_MATERIAL& Material, const std::set<int>& Used) const
{
	for (auto& Pair : this->m_Bag)
	{
		if (Pair.first >= 12 && Pair.first < 204 && Used.count(Pair.first) == 0 && Fits(Pair.second, Material))
		{
			return Pair.first;
		}
	}

	return -1;
}

void CBot::ClearBag()
{
	auto Empty = [&] {
		for (auto& Pair : this->m_Bag)
		{
			if (Pair.first >= 12 && Pair.first < 204)
			{
				return false;
			}
		}

		return true;
	};

	if (Empty())
	{
		return;
	}

	this->Chat("/clearbag");

	if (this->WaitFor(Empty, 4000) == false)
	{
		this->Check("Lệnh /clearbag", false, "Túi còn " + Text((int)this->m_Bag.size()) + " món sau 4 giây. " + this->m_strLastNotice);
		this->Relog();
	}

	this->Wait(300);
}

// a Game Master bot: the item falls at its feet
bool CBot::MakeItem(const ITEM_WISH& Wish)
{
	std::set<int> Before;
	char szText[90];

	for (auto& Pair : this->m_Ground)
	{
		Before.insert(Pair.first);
	}

	sprintf_s(szText, "/item %d %d %d %d %d %d %d %s %d 0 %d 0", Wish.iType / 512, Wish.iType % 512, Wish.iLevel, Wish.iCount, Wish.iSkill, Wish.iLuck, Wish.iOption, Wish.strExc.c_str(), Wish.iSet, Wish.iSockets);

	auto Mine = [&](const std::pair<const int, VIEW_ITEM>& Pair) {
		return Before.count(Pair.first) == 0 && Pair.second.iType == Wish.iType && Pair.second.iLevel == Wish.iLevel && Pair.second.bTried == false && this->Distance(Pair.second.x, Pair.second.y) <= 1 &&
			(StackSize(Wish.iType) == 0 || Wish.iCount == 0 || Pair.second.iDurability == Wish.iCount);
	};

	for (int iTry = 0; iTry < 3; iTry++)
	{
		this->Chat(szText);
		int iFound = -1;
		this->WaitFor([&] {
			for (auto& Pair : this->m_Ground)
			{
				if (Mine(Pair))
				{
					iFound = Pair.first;
				}
			}

			return iFound >= 0;
		}, 3000);

		while (iFound >= 0)
		{
			this->m_Ground[iFound].bTried = true;
			PMSG_ITEMGETREQUEST Get{};
			Get.NumberH = iFound >> 8;
			Get.NumberL = iFound & 0xFF;
			int iHad = this->CountType(Wish.iType);
			int iBefore = this->Count(S2C_ITEM_GET_RESULT);
			this->Pace();
			this->Send(Get, C2S_ITEM_GET, true);

			if (this->Answer(iBefore, S2C_ITEM_GET_RESULT, 3000) && this->WaitFor([&] { return this->CountType(Wish.iType) > iHad; }, 600))
			{
				return true;
			}

			iFound = -1;	// somebody else's: the next one of the kind

			for (auto& Pair : this->m_Ground)
			{
				if (Mine(Pair))
				{
					iFound = Pair.first;
				}
			}

			this->Wait(200);
		}

		this->Wait(500);
	}

	this->Log("could not make %s: %s", g_World.ItemName(Wish.iType).c_str(), szText);
	return false;
}

bool CBot::SplitStack(int iPos, int iCount)
{
	PMSG_REQ_OVERLAP_ITEM_SPLIT Split{};
	Split.btSourcePos = iPos;
	Split.btCount = iCount;
	int iType = this->m_Bag[iPos].iType;
	int iHad = this->m_Bag[iPos].iDurability;
	size_t iItems = this->m_Bag.size();
	this->Pace();
	this->SendSub(Split, C2S_ITEM_MIX_E8, 0x00);
	bool bOk = this->WaitFor([&] { return this->m_Bag.size() > iItems && this->m_Bag[iPos].iDurability == iHad - iCount; }, 3000);
	this->Wait(200);

	if (bOk == false && this->Last(C2S_ITEM_MIX_E8, 0x00).size() > 4 && this->Last(C2S_ITEM_MIX_E8, 0x00)[4] == 3)
	{
		this->Log("the bag is full, no split");
		return false;
	}

	return this->Check("Tách chồng ngọc", bOk, g_World.ItemName(iType) + ": lấy " + Text(iCount) + " từ chồng " + Text(iHad) + ", còn " + Text(this->m_Bag[iPos].iDurability));
}

// iExact: one stack of just this size, as the chaos box wants it
bool CBot::Ensure(int iType, int iLevel, int iCount, bool bExact)
{
	int iStack = StackSize(iType);

	for (int i = 0; i < 12 && this->CountType(iType, iStack ? -1 : iLevel) < iCount; i++)
	{
		if (g_Config.bLab)
		{
			ITEM_WISH Wish;
			Wish.iType = iType;
			Wish.iLevel = iLevel;
			Wish.iCount = iStack ? min(iStack, max(iCount, 50)) : 0;

			if (this->MakeItem(Wish) == false)
			{
				return false;
			}

			continue;
		}

		const WORLD_SHOP* lpShop = NULL;
		const WORLD_SHOP_ITEM* lpItem = NULL;

		for (const WORLD_SHOP& Shop : g_World.m_Shops)
		{
			for (const WORLD_SHOP_ITEM& Item : Shop.Items)
			{
				if (Item.iType == iType && (iStack || Item.iLevel == iLevel) && (lpShop == NULL || Shop.strFile.find("Tester") != std::string::npos))
				{
					lpShop = &Shop;
					lpItem = &Item;
				}
			}
		}

		if (lpShop == NULL || this->BuyFrom(*lpShop, iType, lpItem->iLevel) == false)
		{
			return false;
		}
	}

	if (bExact == false || iStack == 0)
	{
		return this->CountType(iType, iStack ? -1 : iLevel) >= iCount;
	}

	int iLarge = -1;

	for (auto& Pair : this->m_Bag)
	{
		if (Pair.first >= 12 && Pair.second.iType == iType)
		{
			if (Pair.second.iDurability == iCount)
			{
				return true;
			}

			iLarge = (Pair.second.iDurability > iCount) ? Pair.first : iLarge;
		}
	}

	return iLarge >= 0 && this->SplitStack(iLarge, iCount);
}

// ---------------------------------------------------------------- the window

bool CBot::OpenGoblin(bool bInventory)
{
	const GOBLIN_PLACE& Place = Goblin(*this);

	if (this->GoToMapPoint(Place.iMap, Place.x, Place.y, 5) == false)
	{
		return false;
	}

	this->WaitFor([&] { return this->FindNpc(GOBLIN_NPC) != NULL; }, 15000);	// in a crowd he comes into view late
	this->Pace();
	bool bOpen = this->TalkTo(GOBLIN_NPC) && this->Last(S2C_NPC_TALK)[3] == 3;

	if (bOpen == false)	// a person clicks again
	{
		this->Wait(600);
		bOpen = this->TalkTo(GOBLIN_NPC) && this->Last(S2C_NPC_TALK)[3] == 3;
	}

	if (bOpen == false && this->FindNpc(GOBLIN_NPC) == NULL)
	{
		this->Check("Thấy NPC", false, "Đứng ở (" + Text(this->m_iX) + "," + Text(this->m_iY) + ") cách Goblin " + Text(this->Distance(Place.x, Place.y)) + " ô, 15 giây không thấy Goblin; trong tầm nhìn có " + Text((int)this->m_View.size()) + " đối tượng");
		return false;
	}

	if (bOpen == false)
	{
		this->Check("Mở Chaos Goblin", false, "Goblin ở " + g_World.MapName(this->m_iMap) + " không mở cửa sổ ép. " + this->m_strLastNotice);
		return false;
	}

	this->m_Box.clear();

	if (bInventory)
	{
		BYTE btOpen[4] = { 0xC1, 4, C2S_ITEM_MIX_E8, 0x03 };
		this->Pace();
		this->SendRaw(btOpen, 4, false);
		this->Wait(200);
	}

	return true;
}

void CBot::CloseGoblin(bool bInventory)
{
	if (bInventory)
	{
		BYTE btClose[4] = { 0xC1, 4, C2S_ITEM_MIX_E8, 0x04 };
		this->Pace();
		this->SendRaw(btClose, 4, false);
	}
	else
	{
		this->EmptyBox();
		BYTE btClose[3] = { 0xC1, 3, C2S_CHAOSBOX_CLOSE };
		this->SendRaw(btClose, 3, false);
	}

	this->Wait(200);
}

int CBot::EnchantMix(const WORLD_MIX& Mix, int iMain, const std::vector<std::pair<int, int>>& List)
{
	PMSG_REQ_ENCHANT_ITEM_MIX Msg{};
	Msg.iMixID = Mix.iCode;
	Msg.iItemCode = this->m_Bag[iMain].iType;
	Msg.btMainPos = iMain;
	Msg.wUnkD = 1;	// main 0x00A9FCB2
	Msg.btItemCount = (BYTE)min((int)List.size(), MAX_ENCHANT_MIX_ITEM);

	for (int i = 0; i < Msg.btItemCount; i++)
	{
		Msg.Item[i].iItemCode = this->m_Bag[List[i].first].iType;
		Msg.Item[i].btPos = List[i].first;
		Msg.Item[i].btCount = List[i].second;
	}

	int iBefore = this->Count(0xE8, 0x01);
	BYTE* lpMsg = (BYTE*)&Msg;
	lpMsg[0] = 0xC1;
	lpMsg[1] = 16 + Msg.btItemCount * sizeof(ENCHANT_MIX_ITEM);
	lpMsg[2] = C2S_ITEM_MIX_E8;
	lpMsg[3] = 0x01;
	this->Pace();
	this->SendRaw(lpMsg, lpMsg[1], false);

	if (this->Answer(iBefore, 0xE8, 6000, 0x01) == false)
	{
		return -1;
	}

	this->Wait(150);
	return this->Last(0xE8, 0x01)[5];
}

bool CBot::MoveToBox(int iFrom)
{
	bool bUsed[32] = {};
	BAG_ITEM Item = this->m_Bag[iFrom];
	const WORLD_ITEM& Info = g_World.m_Items[Item.iType];

	for (auto& Pair : this->m_Box)
	{
		const WORLD_ITEM& Other = g_World.m_Items[Pair.second.iType];

		for (int n = 0; n < Other.iWidth * Other.iHeight; n++)
		{
			bUsed[min(31, Pair.first + n / Other.iWidth * 8 + n % Other.iWidth)] = true;
		}
	}

	for (int iTo = 0; iTo < 32; iTo++)
	{
		bool bFree = iTo % 8 + Info.iWidth <= 8 && iTo / 8 + Info.iHeight <= 4;

		for (int n = 0; bFree && n < Info.iWidth * Info.iHeight; n++)
		{
			bFree = bUsed[iTo + n / Info.iWidth * 8 + n % Info.iWidth] == false;
		}

		if (bFree == false)
		{
			continue;
		}

		PMSG_INVENTORYITEMMOVE Move{};
		Move.source_item_num = iFrom;
		memcpy(Move.sItemInfo, Item.btInfo, MAX_ITEM_INFO);
		Move.tFlag = 3;
		Move.target_item_num = iTo;
		bool bMoved = false;

		for (int iTry = 0; iTry < 2 && bMoved == false; iTry++)	// too fast for the server: a person drags it again
		{
			this->Pace();
			int iBefore = this->Count(S2C_ITEM_MOVE_RESULT);
			this->Send(Move, C2S_INVENTORY_ITEM_MOVE);
			bMoved = this->Answer(iBefore, S2C_ITEM_MOVE_RESULT, 3000) && this->Last(S2C_ITEM_MOVE_RESULT)[4] == 3;

			if (bMoved == false)
			{
				this->Wait(500);
			}
		}

		if (bMoved == false)
		{
			return false;
		}

		this->m_Bag.erase(iFrom);
		this->m_Box[iTo] = Item;
		return true;
	}

	return false;
}

// bQuiet: the bot is not sure that something is left
void CBot::EmptyBox(bool bQuiet)
{
	std::map<int, BAG_ITEM> Box = this->m_Box;

	for (auto& Pair : Box)
	{
		int iTo = this->FindFreePlace(Pair.second.iType);

		if (iTo < 0)
		{
			break;
		}

		PMSG_INVENTORYITEMMOVE Move{};
		Move.sFlag = 3;
		Move.source_item_num = Pair.first;
		memcpy(Move.sItemInfo, Pair.second.btInfo, MAX_ITEM_INFO);
		Move.target_item_num = iTo;
		bool bOk = false;

		for (int iTry = 0; iTry < (bQuiet ? 1 : 2) && bOk == false; iTry++)
		{
			this->Pace();
			int iBefore = this->Count(S2C_ITEM_MOVE_RESULT);
			this->Send(Move, C2S_INVENTORY_ITEM_MOVE);
			bOk = this->Answer(iBefore, S2C_ITEM_MOVE_RESULT, 3000) && this->Last(S2C_ITEM_MOVE_RESULT)[4] == 0;

			if (bOk == false)
			{
				this->Wait(500);
			}
		}

		if (bQuiet && bOk == false)
		{
			this->m_Box.clear();
			break;
		}

		this->Check("Lấy đồ khỏi hộp Goblin", bOk, g_World.ItemName(Pair.second.iType) + " từ ô " + Text(Pair.first) + " về ô túi " + Text(iTo));

		if (bOk)
		{
			this->m_Box.erase(Pair.first);
			this->m_Bag[iTo] = Pair.second;
		}
	}
}

// Result.iType >= 0: what the answer shows
int CBot::ChaosMix(const WORLD_MIX& Mix, const std::vector<int>& Places, int iTimes, BAG_ITEM& Result)
{
	Result.iType = -1;

	for (int iPos : Places)
	{
		if (this->MoveToBox(iPos) == false)
		{
			this->Check("Bỏ đồ vào hộp Goblin", false, "Ô " + Text(iPos) + ", mã " + Text(this->Count(S2C_ITEM_MOVE_RESULT) ? this->Last(S2C_ITEM_MOVE_RESULT)[4] : -1));
			return -2;
		}
	}

	if (iTimes > 1)
	{
		PMSG_REQ_CHAOS_MULTIMIX_CHECK Ask{};
		Ask.btMixCount = iTimes;
		Ask.wMixID = Mix.iCode;
		int iBefore = this->Count(C2S_CHAOS_MULTIMIX_CHECK);
		this->Pace();
		this->Send(Ask, C2S_CHAOS_MULTIMIX_CHECK);

		if (this->Answer(iBefore, C2S_CHAOS_MULTIMIX_CHECK, 3000) == false || this->Last(C2S_CHAOS_MULTIMIX_CHECK)[3] != 1)
		{
			this->Log("mass mix: the space check answered %d", this->Count(C2S_CHAOS_MULTIMIX_CHECK) == iBefore ? -1 : this->Last(C2S_CHAOS_MULTIMIX_CHECK)[3]);
		}

		this->Wait(200);
	}

	PMSG_CHAOSMIX Msg{};
	Msg.MixID = Mix.iCode;
	Msg.MixCount = iTimes;
	this->m_MixAnswers.clear();
	int iBefore = this->Count(S2C_CHAOS_MIX_RESULT);
	int iMoney = this->m_iMoney;
	int iLists = this->Count(0x31);
	this->Pace();
	this->Send(Msg, C2S_CHAOS_MIX);

	this->WaitFor([&] { return this->Count(S2C_CHAOS_MIX_RESULT) != iBefore || this->Count(0x31) != iLists; }, 6000);

	if (this->Answer(iBefore, S2C_CHAOS_MIX_RESULT, 600) == false)
	{
		// the 380 option mix (36) sends only the list of the box: main 0x0104EDD9 ends the mix with type 3 as a success
		if (this->Count(0x31) != iLists && this->m_iMoney != iMoney && this->m_Box.empty() == false)
		{
			Result = this->m_Box.begin()->second;
			return 1;
		}

		return -1;
	}

	this->Wait(iTimes > 1 ? 1200 : 400);
	std::vector<BYTE> vtAnswer = this->m_MixAnswers[0];

	if (iTimes > 1 && vtAnswer[3] == 16)	// the bits of the mixes that succeeded, then one answer for every item with its place in the box
	{
		this->m_Box.clear();

		for (const std::vector<BYTE>& vtItem : this->m_MixAnswers)
		{
			if (vtItem[3] == 1 && vtItem.size() >= 20)
			{
				BAG_ITEM& Item = this->m_Box[vtItem[19]];
				Item.iType = ItemType(&vtItem[4]);
				Item.iLevel = (vtItem[5] >> 3) & 15;
				Item.iDurability = vtItem[6];
				memcpy(Item.btInfo, &vtItem[4], MAX_ITEM_INFO);
			}
		}

		return 16;
	}

	if (vtAnswer[3] == 1 && vtAnswer.size() >= 19)
	{
		Result.iType = ItemType(&vtAnswer[4]);
		Result.iLevel = (vtAnswer[5] >> 3) & 15;
		Result.iDurability = vtAnswer[6];
		memcpy(Result.btInfo, &vtAnswer[4], MAX_ITEM_INFO);
		this->m_Box.clear();
		this->m_Box[0] = Result;
	}
	else if (vtAnswer[3] == 0 && this->Count(0x31) == iLists)	// failed: the client empties the box by itself
	{
		if (this->m_iMoney != iMoney)
		{
			this->m_Box.clear();
		}
		else
		{
			this->EmptyBox(true);
		}
	}

	return vtAnswer[3];
}

// ---------------------------------------------------------------- one recipe

// everything lies in the bag: 0 made, 1 failed by chance, 2 refused or wrong
static int RunMix(CBot* p, int iMix, int iMain)
{
	const WORLD_MIX& Mix = g_World.m_Mixes[iMix];
	MIX_STATE& State = s_State[iMix];
	std::string strFeature = MixFeature(Mix);
	std::vector<std::pair<int, int>> List;
	std::vector<int> Places;
	std::set<int> Used;
	std::map<int, int> Need;	// pieces that must be gone afterwards
	std::string strWith;

	if (iMain >= 0)
	{
		Used.insert(iMain);
		Places.push_back(iMain);
	}

	for (size_t i = (iMain >= 0) ? 1 : 0; i < Mix.Materials.size(); i++)
	{
		int iCount = WantedCount(Mix, i);
		strWith += (iCount > 0) ? ", " + Text(iCount) + " " : "";
		std::string strName;

		while (iCount > 0)
		{
			int iPos = -1;

			for (auto& Pair : p->m_Bag)	// the chaos box wants the stack of the right size
			{
				if (Pair.first >= 12 && Used.count(Pair.first) == 0 && Fits(Pair.second, Mix.Materials[i]) && (iPos < 0 || (StackSize(Pair.second.iType) && Pair.second.iDurability == iCount)))
				{
					iPos = Pair.first;
				}
			}

			if (iPos < 0)
			{
				p->Log("material %d of recipe %d is missing", (int)i, Mix.iCode);
				return 2;
			}

			int iType = p->m_Bag[iPos].iType;
			int iTake = StackSize(iType) ? min(iCount, p->m_Bag[iPos].iDurability) : 1;
			strName = g_World.ItemName(iType);
			Used.insert(iPos);

			// main 0x00AA0C81: one entry for every material, its first place and the whole count
			if (StackSize(iType) && List.empty() == false && p->m_Bag[List.back().first].iType == iType)
			{
				List.back().second += iTake;
			}
			else
			{
				List.push_back({ iPos, iTake });
			}

			Places.push_back(iPos);
			Need[iType] += iTake;
			iCount -= iTake;
		}

		strWith += strName;
	}

	std::map<int, BAG_ITEM> Before = p->m_Bag;
	std::map<int, int> Types;

	for (auto& Pair : Before)
	{
		Types[Pair.second.iType] += (Pair.first >= 12) ? 1 : 0;
	}

	BAG_ITEM Main{};
	std::string strMain;

	if (iMain >= 0)
	{
		Main = p->m_Bag[iMain];
		strMain = g_World.ItemName(Main.iType) + " +" + Text(Main.iLevel) + " option " + Text(Main.Option());
		int iStack = StackSize(Main.iType);

		if (iStack)
		{
			Need[Main.iType] += WantedCount(Mix, 0);
		}
	}

	std::map<int, int> Had;

	for (auto& Pair : Need)
	{
		Had[Pair.first] = p->CountType(Pair.first);
	}

	int iMoney = p->m_iMoney;
	std::string strText = "Mã " + Text(Mix.iCode) + ": " + strMain + strWith;

	if (iMoney < Mix.iMoney)
	{
		p->Log("recipe %d costs %d zen", Mix.iCode, Mix.iMoney);
		return 2;
	}

	if (p->OpenGoblin(Mix.bInventory) == false)
	{
		return 2;
	}

	BAG_ITEM Result{};
	Result.iType = -1;
	int iCards = p->Count(0x71, 0x02);
	int iResult = Mix.bInventory ? p->EnchantMix(Mix, iMain, List) : p->ChaosMix(Mix, Places, 1, Result);

	if (Mix.iGroup == 19 && iResult < 0 && p->Count(0x71, 0x02) != iCards)	// 1: only for the 5th class
	{
		iResult = 100 + p->Last(0x71, 0x02)[4];
	}

	std::string strLeft;

	if (Mix.bInventory == false)
	{
		for (auto& Pair : p->m_Box)
		{
			strLeft += (Result.iType >= 0) ? "" : " " + g_World.ItemName(Pair.second.iType);
		}
	}

	p->CloseGoblin(Mix.bInventory);
	State.iTries++;
	bool bMade = Mix.bInventory ? iResult == 0 : iResult == 1;
	// 1 and nothing taken: refused
	bool bFailed = Mix.bInventory ? iResult == 1 && (p->m_iMoney != iMoney || Mix.iMoney == 0) : (iResult == 0 && p->m_iMoney != iMoney) || (iResult == 0 && Mix.iMoney == 0);

	if (bMade == false && bFailed == false)
	{
		State.iRefused++;
		State.strNote = "server tra loi " + Text(iResult);
		p->Check(strFeature, false, strText + ". Client cho ép, server trả lời " + (iResult < 0 ? std::string("im lặng") : "mã " + Text(iResult)) + (p->m_iMoney != iMoney ? ", đã trừ zen" : ", chưa trừ zen") + ". " + p->m_strLastNotice);

		for (int iPos : Places)	// nothing may be lost
		{
			if (Mix.bInventory && (p->m_Bag.count(iPos) == 0 || p->m_Bag[iPos].iType != Before[iPos].iType))
			{
				p->Check("Goblin từ chối không mất đồ", false, strText + ": mất " + g_World.ItemName(Before[iPos].iType));
			}
		}

		return 2;
	}

	(bMade ? State.iSuccess : State.iFail)++;
	std::string strWrong;

	for (auto& Pair : Need)
	{
		int iGone = Had[Pair.first] - p->CountType(Pair.first);

		if (iGone != Pair.second)
		{
			strWrong += " " + g_World.ItemName(Pair.first) + " mất " + Text(iGone) + " thay vì " + Text(Pair.second) + ";";
		}
	}

	int iPaid = iMoney - p->m_iMoney;

	if (Mix.iMoney > 0 && (Mix.bMoneyPerRate ? iPaid % Mix.iMoney != 0 || iPaid < Mix.iMoney || iPaid / Mix.iMoney > 100 : iPaid != Mix.iMoney))
	{
		strWrong += " zen mất " + Num(iMoney - p->m_iMoney) + ", client ghi " + Num(Mix.iMoney) + ";";
	}

	std::string strGot;

	if (KeepsMain(Mix))
	{
		bool bThere = p->m_Bag.count(iMain) != 0 && p->m_Bag[iMain].iType == Main.iType;
		strGot = bThere ? "+" + Text(Main.iLevel) + " -> +" + Text(p->m_Bag[iMain].iLevel) + (p->m_Bag[iMain].Option() != Main.Option() ? ", bậc " + Text(Main.Option()) + " -> " + Text(p->m_Bag[iMain].Option()) : "") : "món chính vỡ";

		if (bMade && (bThere == false || (p->m_Bag[iMain].iLevel != Main.iLevel + 1 && p->m_Bag[iMain].Option() != Main.Option() + 1)))
		{
			strWrong += " báo thành công nhưng món chính là " + strGot + ";";
		}
	}
	else if (bMade)
	{
		std::vector<int> New;

		for (auto& Pair : p->m_Bag)
		{
			if (Pair.first >= 12 && StackSize(Pair.second.iType) == 0 && --Types[Pair.second.iType] < 0)
			{
				New.push_back(Pair.first);
			}
		}

		if (New.empty() && Result.iType < 0)	// a stack: tickets, stones
		{
			for (auto& Pair : p->m_Bag)
			{
				if (Pair.first >= 12 && (Before.count(Pair.first) == 0 || Before[Pair.first].iType != Pair.second.iType || Pair.second.iDurability > Before[Pair.first].iDurability))
				{
					New.push_back(Pair.first);
				}
			}
		}

		for (int iPos : New)
		{
			const BAG_ITEM& Item = p->m_Bag[iPos];
			strGot += (strGot.empty() ? "" : " + ") + g_World.ItemName(Item.iType) + " +" + Text(Item.iLevel) + " option " + Text(Item.Option()) + (Item.IsLucky() ? " luck" : "") + (Item.IsExcellent() ? " exc" : "") +
				(Item.IsAncient() ? " thần" : "");
			bool bWanted = Mix.iResult < 0 || Item.iType == Mix.iResult;

			if (bWanted == false)
			{
				strWrong += " ra " + g_World.ItemName(Item.iType) + ", công thức ghi " + g_World.ItemName(Mix.iResult) + ";";
			}
		}

		if (Mix.iGroup == 19 && Mix.iCode != 3010 && p->Count(0x71, 0x02) != iCards && p->Last(0x71, 0x02)[4] == 0)	// into the inventory of the cards
		{
			strGot = "một thẻ vào kho thẻ";
		}
		else if (New.empty() && Result.iType >= 0)
		{
			strGot = g_World.ItemName(Result.iType) + " +" + Text(Result.iLevel) + (StackSize(Result.iType) ? " x" + Text(Result.iDurability) : "");

			if (p->CountType(Result.iType) == 0 && p->FindFreePlace(Result.iType) >= 0)	// no room: it stays in the box
			{
				strWrong += " " + g_World.ItemName(Result.iType) + " không vào túi;";
			}
		}
		else if (New.empty())
		{
			strWrong += " báo thành công nhưng túi không có món mới;";
		}
	}

	State.strNote = strWrong.empty() ? State.strNote : strWrong;
	p->Check(strFeature, strWrong.empty(), strText + (bMade ? ". Thành công: " + strGot : ". Thất bại (tối đa " + Text(Mix.iMaxRate) + " %)" + (strGot.empty() ? "" : ": " + strGot)) + (strLeft.empty() ? "" : ", hộp còn" + strLeft) +
		(strWrong.empty() ? "" : ". SAI:" + strWrong));
	return bMade ? 0 : 1;
}

// ---------------------------------------------------------------- private server: every recipe

// an item that fits the material; false: the bot does not know how to make one
bool CBot::WishFor(const WORLD_MIX& Mix, size_t iMaterial, ITEM_WISH& Wish)
{
	const WORLD_MIX_MATERIAL& Material = Mix.Materials[iMaterial];
	std::vector<int> Types;

	for (std::map<int, WORLD_ITEM>::const_iterator It = g_World.m_Items.lower_bound(Material.iFrom); It != g_World.m_Items.end() && It->first <= Material.iTo; ++It)
	{
		const WORLD_ITEM& Info = It->second;
		bool bOk = (Material.iCategory == 0 || Info.iCategory == Material.iCategory) && (Material.iKindA == 0 || Info.iKindA == Material.iKindA) && (Material.iKindB == 0 || Info.iKindB == Material.iKindB);

		if (Material.iTo - Material.iFrom > 100)	// "any equipment"
		{
			int iGroup = It->first / 512;
			int iIndex = It->first % 512;
			bool bBound = Info.strName.find("[") != std::string::npos || Info.strName.find("Sealed") != std::string::npos || Info.strName.find("Scratched") != std::string::npos;
			bool bPlain = IsPlainGear(It->first);

			switch (Material.iFlags)
			{
				case MIX_FLAG_NORMAL: bOk = bOk && bPlain; break;
				case MIX_FLAG_EXCELLENT: bOk = bOk && bBound == false && (bPlain || Material.iKindA != 0); break;
				case MIX_FLAG_ANCIENT: bOk = bOk && bBound == false && Info.iSetOption != 0 && (iIndex < 40 || Material.iCategory != 0); break;
				case MIX_FLAG_380:
				case MIX_FLAG_TAKES_380: bOk = bOk && Info.b380; break;
				case MIX_FLAG_SOCKET: bOk = bOk && Info.iCategory == 2 && iGroup <= 11 && bBound == false; break;
				case MIX_FLAG_HARMONY: bOk = bOk && bPlain; break;
				case MIX_FLAG_EARRING: bOk = bOk && Info.iKindA == 19; break;
				default: bOk = bOk && (Material.iKindA != 0 || Material.iCategory != 0 || bPlain); break;
			}
		}

		if (Mix.iGroup == 12 && (Info.iKindA == 2 || Info.iKindA == 4) && Material.iFlags != MIX_FLAG_PENTAGRAM)	// no level for pendants and rings
		{
			bOk = false;
		}

		if (Mix.iGroup == 17 && Info.iClass[this->m_iWantedClass] == 0)	// a bound wing is made out of a wing of the own class
		{
			bOk = false;
		}

		if (bOk)
		{
			Types.push_back(It->first);
		}
	}

	if (Types.empty())
	{
		return false;
	}

	Wish.iType = Types[RandomInt(0, (int)Types.size() - 1)];
	const WORLD_ITEM& Info = g_World.m_Items[Wish.iType];
	Wish.iLevel = RandomInt(Material.iLevelMin, min(15, Material.iLevelMax));

	if (Material.iLevelMin == 0 && Material.iLevelMax == 255)
	{
		Wish.iLevel = 0;
	}

	Wish.iCount = Info.iOverlap ? min(Info.iOverlap, max(1, WantedCount(Mix, iMaterial))) : 0;
	Wish.iLuck = (Info.iSlot >= 0 && Info.iSlot <= 7) ? 1 : 0;
	Wish.iOption = (Material.iOptionMin > 0) ? 4 : (Material.iStageMax != 255) ? RandomInt(Material.iStageMin, Material.iStageMax) : (Mix.iCode == 28) ? 1 : 0;	// the Fenrir wants an option, the client does not say so

	if (Material.iFlags == MIX_FLAG_380)
	{
		Wish.iOption = 4;
	}

	if (Material.iFlags == MIX_FLAG_EXCELLENT)
	{
		Wish.strExc = "-3;2";
	}
	else if (Material.iFlags == MIX_FLAG_EARRING)
	{
		Wish.strExc = "-2";
	}
	else if (Material.iFlags == MIX_FLAG_ANCIENT)
	{
		Wish.iSet = Info.iSetOption;
	}
	else if (Material.iFlags == MIX_FLAG_SOCKET)
	{
		Wish.iSockets = 3;
	}

	return true;
}

// /item makes no 380 and no Harmony option: the way of a player, Jewel of Guardian mix (36) and Jewel of Harmony
bool CBot::AddOption(int iFlag, const ITEM_WISH& Wish)
{
	if (iFlag != MIX_FLAG_380 && iFlag != MIX_FLAG_HARMONY)
	{
		return true;
	}

	int iMix36 = 0;

	while (iMix36 < (int)g_World.m_Mixes.size() && g_World.m_Mixes[iMix36].iCode != 36)
	{
		iMix36++;
	}

	for (int iTry = 0; iTry < 8; iTry++)
	{
		int iPos = this->FindBagItem(Wish.iType);

		if (iPos < 0 && this->MakeItem(Wish))
		{
			iPos = this->FindBagItem(Wish.iType);
		}

		if (iPos < 0)
		{
			return false;
		}

		if (iFlag == MIX_FLAG_HARMONY)
		{
			if (this->Ensure(ITEMGET(14, 42), 0, 1, false) == false)
			{
				return false;
			}

			this->UseOn(ITEMGET(14, 42), iPos);
			this->Wait(300);

			if (this->m_Bag[iPos].btInfo[6] != 0 && this->m_Bag[iPos].btInfo[6] != 0xFF)
			{
				return true;
			}

			continue;
		}

		if (iMix36 >= (int)g_World.m_Mixes.size() || Wish.iLevel < 4)	// the recipe wants +4
		{
			return false;
		}

		for (size_t i = 1; i < g_World.m_Mixes[iMix36].Materials.size(); i++)
		{
			if (this->Ensure(g_World.m_Mixes[iMix36].Materials[i].iFrom, 0, 1, true) == false)
			{
				return false;
			}
		}

		RunMix(this, iMix36, iPos);
		iPos = this->FindBagItem(Wish.iType);

		if (iPos >= 0 && this->m_Bag[iPos].Is380())
		{
			return true;
		}
	}

	return false;
}

bool CBot::TestMix(int iMix, int iTries)
{
	const WORLD_MIX& Mix = g_World.m_Mixes[iMix];

	for (int iTry = 0; iTry < iTries; iTry++)
	{
		if (this->m_iMoney < Mix.iMoney + 100000000LL && this->m_iMoney < 1000000000)	// the free command of the test phase, 100 million each time
		{
			for (int n = 0; n < 12 && this->m_iMoney < 1500000000; n++)
			{
				int iHad = this->m_iMoney;
				this->Chat("/zen");
				this->WaitFor([&] { return this->m_iMoney != iHad; }, 1500);
				this->Wait(1100);	// more than 6 lines less than a second apart: the server ends the game (PChatProc m_ChatFloodCount)
			}
		}

		if (this->m_iMoney < Mix.iMoney)
		{
			s_State[iMix].strNote = "bot het zen";
			return false;
		}

		if (this->m_Bag.size() > 45)
		{
			this->ClearBag();
		}

		// main item; the recipes that begin with a jewel have none
		int iMain = -1;
		size_t iFirst = 0;

		if (Mix.bInventory || StackSize(Mix.Materials[0].iFrom) == 0)
		{
			std::set<int> None;
			iMain = this->FindMaterial(Mix.Materials[0], None);

			if (iMain >= 0 && StackSize(this->m_Bag[iMain].iType) && this->m_Bag[iMain].iDurability < WantedCount(Mix, 0))
			{
				iMain = -1;
			}

			if (iMain < 0)
			{
				ITEM_WISH Wish;

				if (this->WishFor(Mix, 0, Wish) == false)
				{
					s_State[iMix].strNote = "bot chua biet tao mon chinh";
					return false;
				}

				if (this->FindFreePlace(Wish.iType) < 0)
				{
					this->ClearBag();
				}

				if (this->MakeItem(Wish) && this->AddOption(Mix.Materials[0].iFlags, Wish))
				{
					iMain = this->FindMaterial(Mix.Materials[0], None);
				}

				if (iMain < 0)
				{
					s_State[iMix].strNote = "khong tao duoc mon chinh " + g_World.ItemName(Wish.iType);
					this->Log("recipe %d: the main item %s does not fit", Mix.iCode, g_World.ItemName(Wish.iType).c_str());
					return false;
				}
			}

			if (Mix.bInventory == false && Mix.Materials[0].iCountMin > 1)	// two rings: both go into the box as they are
			{
				iMain = -1;
			}
			else
			{
				iFirst = 1;
			}
		}

		for (size_t i = iFirst; i < Mix.Materials.size(); i++)
		{
			const WORLD_MIX_MATERIAL& Material = Mix.Materials[i];
			int iCount = WantedCount(Mix, i);

			if (iCount <= 0)
			{
				continue;
			}

			if (Material.iTo != Material.iFrom)	// a second piece of equipment, or one of several bones
			{
				for (int n = 0; n < iCount; n++)
				{
					std::set<int> Used = { iMain };
					int iHave = 0;

					for (auto& Pair : this->m_Bag)
					{
						iHave += (Pair.first >= 12 && Pair.first != iMain && Fits(Pair.second, Material)) ? 1 : 0;
					}

					ITEM_WISH Wish;

					if (iHave < iCount && (this->WishFor(Mix, i, Wish) == false || this->MakeItem(Wish) == false))
					{
						s_State[iMix].strNote = "khong tao duoc nguyen lieu";
						return false;
					}
				}
			}
			else if (this->Ensure(Material.iFrom, max(0, min(15, Material.iLevelMin)), iCount, Mix.bInventory == false) == false)
			{
				s_State[iMix].strNote = "khong tao duoc " + g_World.ItemName(Material.iFrom);
				return false;
			}
		}

		int iResult = RunMix(this, iMix, iMain);

		if (iResult == 0)
		{
			return true;
		}

		if (iResult == 2)
		{
			return false;
		}
	}

	return false;
}

// every kind of recipe that can fail, iTries times over all bots together: ep-do.csv then holds the measured rates
void CBot::RateLab()
{
	static std::vector<int> s_List;
	static std::map<int, int> s_Running;
	static std::map<int, int> s_NoStart;

	if (s_List.empty())
	{
		std::set<std::pair<int, int>> Seen;

		for (size_t i = 0; i < g_World.m_Mixes.size(); i++)
		{
			const WORLD_MIX& Mix = g_World.m_Mixes[i];

			if (Mix.iMaxRate < 100 && Mix.Materials.empty() == false && Mix.Materials[0].iCountMin <= 1000 && MixFeature(Mix) != "Ép ở NPC khác" && (g_Config.Skip.empty() || g_Config.Skip.count(Mix.iCode)) &&
				Seen.insert(std::make_pair(Mix.iGroup, Mix.iCode)).second)
			{
				s_List.push_back((int)i);
			}
		}

		printf("rates: %d recipes, %d tries each\n", (int)s_List.size(), g_Config.iTries);
	}

	this->m_strDoing = "đo tỷ lệ ép";
	const GOBLIN_PLACE& Place = Goblin(*this);
	this->GoToMapPoint(Place.iMap, Place.x + this->m_iNumber % 5 - 2, Place.y + this->m_iNumber / 5 % 3 - 1, 1);

	for (int iDone = 1;; iDone++)
	{
		int iBest = -1;
		int iLeast = g_Config.iTries;

		for (int i : s_List)
		{
			int iTries = s_State[i].iSuccess + s_State[i].iFail + s_Running[i];

			if (iTries < iLeast && s_State[i].iRefused < 6)
			{
				iLeast = iTries;
				iBest = i;
			}
		}

		if (iBest < 0)
		{
			break;
		}

		int iTries = s_State[iBest].iTries;
		s_Running[iBest]++;
		this->TestMix(iBest, 1);
		s_Running[iBest]--;

		if (s_State[iBest].iTries == iTries)	// it could not even begin: mostly a full bag
		{
			s_State[iBest].iRefused += (++s_NoStart[iBest] > 12) ? 1 : 0;
			this->ClearBag();
		}
		else if (iDone % 25 == 0)
		{
			this->ClearBag();
		}
	}

	this->ClearBag();
}

// several at once: the client asks for the space first, then sends the count
void CBot::MassMixLab()
{
	static const int iCodes[] = { 6, 15, 16, 30, 31, 32, 33, 47, 4006, 4007, 607, 502, 2, 8 };

	for (int iCode : iCodes)
	{
		int iMix = -1;

		for (size_t i = 0; i < g_World.m_Mixes.size(); i++)
		{
			iMix = (iMix < 0 && g_World.m_Mixes[i].iCode == iCode) ? (int)i : iMix;
		}

		if (iMix < 0)
		{
			continue;
		}

		const WORLD_MIX& Mix = g_World.m_Mixes[iMix];
		int iTimes = 3;
		std::vector<int> Places;
		std::map<int, int> Need;
		bool bReady = true;
		this->ClearBag();

		for (size_t i = 0; i < Mix.Materials.size() && bReady; i++)
		{
			const WORLD_MIX_MATERIAL& Material = Mix.Materials[i];
			int iType = Material.iFrom;
			int iCount = WantedCount(Mix, i) * iTimes;

			if (Material.iTo != Material.iFrom)
			{
				for (int n = 0; n < iTimes && bReady; n++)
				{
					ITEM_WISH Wish;
					bReady = this->WishFor(Mix, i, Wish) && this->FindFreePlace(Wish.iType) >= 0 && this->MakeItem(Wish);
				}

				for (auto& Pair : this->m_Bag)
				{
					if (Pair.first >= 12 && Fits(Pair.second, Material))
					{
						Places.push_back(Pair.first);
					}
				}

				continue;
			}

			bReady = this->Ensure(iType, 0, iCount, true);
			Need[iType] = iCount;
			int iLeft = iCount;

			for (auto& Pair : this->m_Bag)
			{
				if (iLeft > 0 && Pair.first >= 12 && Pair.second.iType == iType && (StackSize(iType) == 0 || Pair.second.iDurability == iCount))
				{
					Places.push_back(Pair.first);
					iLeft -= StackSize(iType) ? iCount : 1;
				}
			}
		}

		if (bReady == false || this->OpenGoblin(false) == false)
		{
			this->Log("mass mix %d: no materials", iCode);
			continue;
		}

		int iMoney = this->m_iMoney;
		BAG_ITEM Result{};
		std::string strText = "Mã " + Text(iCode) + " (" + g_World.ItemName(Mix.Materials[0].iFrom) + ") ghép " + Text(iTimes) + " lần một lượt";
		int iResult = this->ChaosMix(Mix, Places, iTimes, Result);
		std::string strGot;
		int iGot = 0;

		for (auto& Pair : this->m_Box)
		{
			strGot += " " + g_World.ItemName(Pair.second.iType) + " x" + Text(StackSize(Pair.second.iType) ? Pair.second.iDurability : 1) + ";";
			iGot++;
		}

		int iBits = 0;

		if (iResult == 16)
		{
			const std::vector<BYTE>& vtAnswer = this->m_MixAnswers[0];

			for (int n = 0; n < iTimes; n++)
			{
				iBits += (vtAnswer[4 + n / 8] >> (n % 8)) & 1;
			}
		}

		bool bOk = iResult == 16 && (iGot == iBits || (iGot == 1 && iBits > 1 && StackSize(this->m_Box.begin()->second.iType) > 0));	// potions come as one stack
		this->CloseGoblin(false);
		this->Check("Goblin: ghép nhiều lần một lượt", bOk, strText + ": trả lời " + Text(iResult) + ", thành công " + Text(iBits) + "/" + Text(iTimes) + ", zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + " (một lần " + Num(Mix.iMoney) + ")" +
			(iGot ? ", hộp có" + strGot : ", hộp trống"));
	}

	this->ClearBag();
}

void CBot::CraftLab()
{
	if (g_World.m_Mixes.empty())
	{
		return;
	}

	if (g_Config.iTries > 0)
	{
		this->RateLab();
		return;
	}

	this->m_strDoing = "thử công thức Goblin";
	const GOBLIN_PLACE& Place = Goblin(*this);
	auto Stand = [&] {
		POINT_XY Point;
		int iTry = this->m_iNumber / 5;	// eight bots around one Goblin, two steps apart
		Point.x = Place.x + (iTry % 3 - 1) * 3;
		Point.y = Place.y + (iTry / 3 % 3 - 1) * 3;

		if (g_World.IsWalkable(Place.iMap, Point.x, Point.y) == false)
		{
			g_World.FindFreePoint(Place.iMap, Place.x, Place.y, 4, Point);
		}

		this->GoToMapPoint(Place.iMap, Point.x, Point.y, 0);
	};
	Stand();
	int iDone = 0;
	int iShare = 0;

	for (size_t i = 0; i < g_World.m_Mixes.size(); i++)
	{
		const WORLD_MIX& Mix = g_World.m_Mixes[i];

		if (g_Config.Skip.count((int)i) != 0)
		{
			continue;
		}

		// shared out; the bound wings are made by the class that wears them
		if (Mix.iGroup == 17 ? s_State[(int)i].iSuccess > 0 : iShare++ % g_Config.iBots != (this->m_iNumber - 1) % g_Config.iBots)
		{
			continue;
		}

		if (Mix.Materials.empty() || Mix.Materials[0].iCountMin > 1000)	// crystals that are collected one by one
		{
			s_State[(int)i].strNote = "khong thu: mon gom theo so dem";
			continue;
		}

		this->TestMix((int)i, Mix.iMaxRate >= 100 ? 2 : 5);
		iDone++;

		if (iDone % 25 == 0)	// what the client shows and what the server has must be the same
		{
			this->Relog();
			Stand();
			this->m_strDoing = "thử công thức Goblin";
		}
	}

	this->Say("thử xong " + Text(iDone) + " công thức của Goblin");
	this->Relog();
	this->ClearBag();
}

// ---------------------------------------------------------------- live server: with the things on sale

bool CBot::UseOn(int iJewel, int iTarget)
{
	std::set<int> None;
	int iPos = this->FindBagItem(iJewel);

	if (iPos < 0 || this->m_Bag.count(iTarget) == 0)
	{
		return false;
	}

	BAG_ITEM Old = this->m_Bag[iTarget];
	int iHad = this->CountType(iJewel);
	PMSG_USEITEM Use{};
	Use.inventoryPos = iPos;
	Use.invenrotyTarget = iTarget;
	this->Pace();
	this->Send(Use, C2S_USE_ITEM);
	bool bUsed = this->WaitFor([&] { return this->CountType(iJewel) == iHad - 1; }, 3000);
	this->Wait(400);
	const BAG_ITEM& New = this->m_Bag[iTarget];
	return this->Check("Dùng ngọc lên đồ", bUsed, g_World.ItemName(iJewel) + " lên " + g_World.ItemName(Old.iType) + ": +" + Text(Old.iLevel) + " option " + Text(Old.Option()) + " -> +" + Text(New.iLevel) + " option " + Text(New.Option()));
}

// buys what is missing and runs the recipe with the main item of the bag
bool CBot::TryLiveMix(int iMix)
{
	const WORLD_MIX& Mix = g_World.m_Mixes[iMix];
	std::set<int> None;

	for (size_t i = 0; i < Mix.Materials.size(); i++)
	{
		const WORLD_MIX_MATERIAL& Material = Mix.Materials[i];
		int iCount = WantedCount(Mix, i);

		if (iCount <= 0 || (i == 0 && StackSize(Material.iFrom) == 0))
		{
			continue;
		}

		if (IsSpiritStone(Material.iFrom) && this->CountType(Material.iFrom) < iCount)
		{
			return false;
		}

		if (this->Ensure(Material.iFrom, max(0, min(15, Material.iLevelMin)), iCount, Mix.bInventory == false) == false)
		{
			return false;
		}
	}

	bool bMain = Mix.bInventory || StackSize(Mix.Materials[0].iFrom) == 0;
	int iMain = bMain ? this->FindMaterial(Mix.Materials[0], None) : -1;

	if (iMain >= 0 && Mix.iGroup == 12 && ((Mix.iCode >= 2001 && Mix.iCode <= 2024) || Mix.iCode <= 50) && this->m_Bag[iMain].iType / 512 == 13)	// jewelry takes no Bless and no Soul (IsNotApplyJewelToItems)
	{
		return false;
	}

	return (bMain == false || iMain >= 0) && RunMix(this, iMix, iMain) != 2;
}

// buys a box of the test shop and opens it: the gear comes into the Gremory Case
bool CBot::OpenBox(const WORLD_SHOP& Shop, int iBox)
{
	if (this->m_iMoney >= 1900000000)	// the server opens no box over this sum, code FD
	{
		this->Log("too much zen for a box: %d", this->m_iMoney);
		return false;
	}

	if (this->FindBagItem(iBox) < 0 && this->BuyFrom(Shop, iBox, 0) == false)
	{
		return false;
	}

	int iPos = this->FindBagItem(iBox);

	if (iPos < 0)
	{
		return false;
	}

	std::set<int> Before;

	for (auto& Pair : this->m_Ground)
	{
		Before.insert(Pair.first);
	}

	size_t iBag = this->m_Bag.size();
	size_t iCase = this->m_Case.size();
	PMSG_REQ_USE_ITEMBAG Use{};
	Use.wPos = iPos;
	this->Pace();
	this->SendSub(Use, C2S_NPC_CHECK, 0xF2);
	int iNew = -1;
	this->WaitFor([&] {
		for (auto& Pair : this->m_Ground)
		{
			iNew = (Before.count(Pair.first) == 0 && this->Distance(Pair.second.x, Pair.second.y) <= 3) ? Pair.first : iNew;
		}

		return iNew >= 0 || this->m_Case.size() > iCase;
	}, 4000);
	this->Wait(500);

	if (this->Count(0xD0, 0xF2) && this->Last(0xD0, 0xF2)[4] == 0xFE)	// no free 4 x 4 cells: the rule of the server
	{
		return false;
	}

	bool bGone = this->m_Bag.count(iPos) == 0 || this->m_Bag[iPos].iType != iBox;
	bool bInside = this->m_Bag.size() > iBag || this->m_Case.size() > iCase || (bGone && this->m_Bag.size() == iBag);
	this->Check("Mở hộp đồ thử", bGone && (iNew >= 0 || bInside), g_World.ItemName(iBox) + (this->Count(0xD0, 0xF2) ? " (mã " + Text(this->Last(0xD0, 0xF2)[4]) + ")" : "") + (bGone ? "" : ": hộp vẫn còn trong túi") + (bInside ? ": đồ vào thẳng túi" : iNew >= 0 ? " ra " + g_World.ItemName(this->m_Ground[iNew].iType) + " +" + Text(this->m_Ground[iNew].iLevel) : ", không có gì rơi ra. " + this->m_strLastNotice));
	this->Wait(500);
	this->PickUp();
	return bGone;
}

// boxes of the test shop: gear of every stage
void CBot::OpenTestBoxes()
{
	const WORLD_SHOP* lpShop = this->TestShop();
	int iBox = ITEMGET(20, 72) + RandomInt(1, 4);

	for (int i = 0; i < 3 && lpShop != NULL && this->FreeSpace(); i++)
	{
		if (this->OpenBox(*lpShop, iBox) == false)
		{
			return;
		}
	}
}

// the recipe that brings a piece one level up, the surest one first; -1: there is none for it
static int LevelStep(const BAG_ITEM& Item, int iMoney)
{
	int iMix = -1;

	for (size_t i = 0; i < g_World.m_Mixes.size(); i++)
	{
		const WORLD_MIX& Mix = g_World.m_Mixes[i];
		bool bStep = Mix.iGroup == 12 && ((Mix.iCode >= 2001 && Mix.iCode <= 2024) || Mix.iCode <= 50) && Mix.Materials.size() > 1 && iMoney > Mix.iMoney * 2LL;

		if (bStep && Fits(Item, Mix.Materials[0]) && (iMix < 0 || Mix.iMaxRate > g_World.m_Mixes[iMix].iMaxRate))
		{
			iMix = (int)i;
		}
	}

	return iMix;
}

// takes the weakest piece the bot wears to the Goblin: jewels to +9, the chaos mix from +10 on, and puts it on again
void CBot::UpgradeGear()
{
	int iSlot = -1;

	for (int i : { 0, 2, 3, 4, 5, 6 })
	{
		if (this->m_Bag.count(i) && this->m_Bag[i].iLevel < 13 && this->m_Bag[i].iDurability > 0 && StackSize(this->m_Bag[i].iType) == 0 && g_World.m_Items[this->m_Bag[i].iType].iDropLevel >= 12 && LevelStep(this->m_Bag[i], this->m_iMoney) >= 0 && (iSlot < 0 || this->m_Bag[i].iLevel < this->m_Bag[iSlot].iLevel))
		{
			iSlot = i;
		}
	}

	int iFree = (iSlot >= 0) ? this->FindFreePlace(this->m_Bag[iSlot].iType) : -1;

	if (iFree < 0 || this->m_iLevel < 10 || this->m_iMoney < 5000000 || g_World.m_Mixes.empty() || this->GoToMapPoint(s_Goblins[0].iMap, s_Goblins[0].x, s_Goblins[0].y, 4) == false || this->MoveItem(iSlot, iFree) == false)
	{
		return;
	}

	this->m_strDoing = "nâng cấp đồ đang mặc";
	int iType = this->m_Bag[iFree].iType;
	int iFrom = this->m_Bag[iFree].iLevel;
	int iGoal = (iFrom < 9) ? 9 : iFrom + 1;
	int iTop = iFrom;

	for (int i = 0; i < 16 && this->m_bDead == false && this->m_Bag.count(iFree) && this->m_Bag[iFree].iType == iType && this->m_Bag[iFree].iLevel < iGoal; i++)
	{
		int iMix = LevelStep(this->m_Bag[iFree], this->m_iMoney);
		bool bReady = iMix >= 0;

		for (size_t n = 1; bReady && n < g_World.m_Mixes[iMix].Materials.size(); n++)
		{
			bReady = this->Ensure(g_World.m_Mixes[iMix].Materials[n].iFrom, 0, max(1, WantedCount(g_World.m_Mixes[iMix], n)), false);
		}

		if (bReady == false || RunMix(this, iMix, iFree) == 2)
		{
			break;
		}

		iTop = this->m_Bag.count(iFree) ? max(iTop, this->m_Bag[iFree].iLevel) : iTop;
		this->Wait(RandomInt(400, 1000));
	}

	this->CloseWindow();
	bool bThere = this->m_Bag.count(iFree) && this->m_Bag[iFree].iType == iType;
	int iLevel = bThere ? this->m_Bag[iFree].iLevel : 0;
	this->Say("nâng " + g_World.ItemName(iType) + " từ +" + Text(iFrom) + (bThere ? " thành +" + Text(iLevel) : " tới +" + Text(iTop) + " thì ép hỏng, mất món đó"));

	if (bThere)
	{
		this->Check("Mặc đồ", this->MoveItem(iFree, iSlot), g_World.ItemName(iType) + " +" + Text(iLevel) + " trở lại ô " + Text(iSlot) + " sau khi ép");
	}
	else
	{
		this->m_iBoxStep = -1;	// a new gear box and the smiths, at once: nobody fights without a weapon
		this->m_iGearLevel = 0;
		this->m_dwTestShop = 0;
		this->WearBetter();
	}
}

void CBot::Craft()
{
	if (g_World.m_Mixes.empty() || this->m_iLevel < 10 || this->m_iMoney < 5000000 || this->FreeSpace() == false)
	{
		return;
	}

	this->m_strDoing = "ép đồ ở Goblin";
	int iPlan = RandomInt(0, 3);

	if (this->GoToMapPoint(s_Goblins[0].iMap, s_Goblins[0].x, s_Goblins[0].y, 4) == false)
	{
		return;
	}

	if (iPlan == 0)
	{
		this->OpenTestBoxes();
	}

	auto OnSale = [&](int iType, int iLevel) {
		for (const WORLD_SHOP& Shop : g_World.m_Shops)
		{
			for (const WORLD_SHOP_ITEM& Item : Shop.Items)
			{
				if (Item.iType == iType && (Item.iLevel == iLevel || StackSize(iType)) && (Shop.strFile.find("Tester") != std::string::npos || Shop.iMap == GOBLIN_MAP))
				{
					return true;
				}
			}
		}

		return false;
	};

	int iMade = 0;

	for (int iRound = 0; iRound < 14 && this->m_iMoney > 2000000; iRound++)
	{
		this->StayAlive();
		// a recipe whose main item lies in the bag, the least tried one first; the level steps lead a wing to the next recipe
		int iBest = -1;
		int iBestScore = 1 << 30;
		std::set<int> None;

		for (size_t i = 0; i < g_World.m_Mixes.size(); i++)
		{
			const WORLD_MIX& Mix = g_World.m_Mixes[i];
			bool bOk = Mix.Materials.empty() == false && this->m_iMoney > Mix.iMoney * 2LL && MixFeature(Mix) != "Ép ở NPC khác";
			bool bMain = bOk && (Mix.bInventory || StackSize(Mix.Materials[0].iFrom) == 0);

			for (size_t n = bMain ? 1 : 0; bOk && n < Mix.Materials.size(); n++)
			{
				const WORLD_MIX_MATERIAL& Material = Mix.Materials[n];
				int iCount = WantedCount(Mix, n);
				bOk = iCount <= 0 || this->CountType(Material.iFrom) >= iCount || (Material.iFrom == Material.iTo && OnSale(Material.iFrom, max(0, Material.iLevelMin)) && (iCount <= 30 || this->m_iMoney > 100000000));
			}

			if (bOk == false || (bMain && this->FindMaterial(Mix.Materials[0], None) < 0))
			{
				continue;
			}

			int iScore = s_State[(int)i].iTries * 100 + s_State[(int)i].iRefused * 1000 + RandomInt(0, 99) + (KeepsMain(Mix) ? 150 : 0);

			if (iScore < iBestScore)
			{
				iBestScore = iScore;
				iBest = (int)i;
			}
		}

		if (iBest < 0 || iBestScore > 3000)
		{
			break;
		}

		int iState = s_State[iBest].iTries;
		this->TryLiveMix(iBest);
		iMade += (s_State[iBest].iTries > iState) ? 1 : 0;

		if (s_State[iBest].iTries == iState)	// not possible now: not again at once
		{
			s_State[iBest].iRefused++;
		}

		// a wing, a chaos weapon or a cloak: make it ready for the next stage
		for (auto& Pair : std::map<int, BAG_ITEM>(this->m_Bag))
		{
			int iType = Pair.second.iType;
			int iKind = g_World.m_Items[iType].iKindB;
			bool bWing = iKind == 23 || iKind == 24 || iKind == 26 || iKind == 27 || iType == ITEMGET(2, 6) || iType == ITEMGET(4, 6) || iType == ITEMGET(5, 7);

			if (Pair.first >= 12 && bWing && Pair.second.Option() == 0 && this->Ensure(ITEMGET(14, 16), 0, 1, false) && this->m_Bag.count(Pair.first) && this->m_Bag[Pair.first].iType == iType)
			{
				this->UseOn(ITEMGET(14, 16), Pair.first);
				break;
			}
		}

		this->Wait(RandomInt(500, 1500));
	}

	if (iMade > 0)
	{
		this->Say("ép " + Text(iMade) + " lần ở Goblin, còn " + Num(this->m_iMoney) + " zen");
	}
}
