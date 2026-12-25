//////////////////////////////////////////////////////////////////////
// Bag.cpp
#include "stdafx.h"
#include "Bag.h"
#include "TLog.h"
#include "user.h"
#include "LuaBag.h"
#include "winutil.h"
#include "GameMain.h"
#include "DSProtocol.h"
#include "LargeRand.h"
#include "configread.h"
#include "TRandomPoolMgr.h"
#include "GremoryCase.h"
#include "MapClass.h"
#include "PentagramMixSystem.h"
#include "VipSys.h"
#include "ResetSystem.h"
#include "GMMng.h"

// S22: DropAllow class columns use the short class names (DW, DK, ELF, ... CR), see GetCharacterClassName(i, true)

CBag::CBag()
{
	this->m_bDropUnderUser = false;
	this->InitBag();
}

CBag::~CBag()
{
	this->m_BagData.m_vtSectionDrop.clear();
}

// S22 MAX = MaxNormalLevel + MaxMasterLevel
static int BagMaxLevel()
{
	return g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel;
}

static int BagReadLevel(pugi::xml_node node, const char * szName, int iDefault)
{
	if (strcmp("MAX", node.attribute(szName).as_string()) == 0)
	{
		return BagMaxLevel();
	}

	return node.attribute(szName).as_int(iDefault);
}

// S22 MAX = MaxResets of ResetSystem.xml (dump 14047B0D0(1); no limit with the system off)
static int BagMaxReset()
{
	return g_ResetSystem.GetMaxResets();
}

static int BagReadReset(pugi::xml_node node, const char * szName, int iDefault)
{
	if (strcmp("MAX", node.attribute(szName).as_string()) == 0)
	{
		return BagMaxReset();
	}

	return node.attribute(szName).as_int(iDefault);
}

// dump 1402ECD43 / 1402ED6D2: Level plus the master level unless CalcCharacter.ini NotAddMasterLevelToLevel (g_ConfigRead +0x2F04)
static int BagUserLevel(LPOBJ lpObj)
{
	return lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);
}

// "a;b;c" -> int array, -1 for the rest
void BagReadTokens(const char * szValue, int * lpValues, int iCount)
{
	for (int i = 0; i < iCount; i++)
	{
		lpValues[i] = -1;
	}

	char szTemp[128];
	strncpy(szTemp, szValue != NULL ? szValue : "", sizeof(szTemp) - 1);
	szTemp[sizeof(szTemp) - 1] = 0;

	int n = 0;

	for (char * tok = strtok(szTemp, ";"); tok != NULL && n < iCount; tok = strtok(NULL, ";"))
	{
		lpValues[n++] = atoi(tok);
	}
}

bool CBag::LoadBag(const char* lpFileName)
{
	this->InitBag();

	pugi::xml_document file;
	pugi::xml_parse_result result = file.load_file(lpFileName);

	if (result.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file! (%s)", lpFileName, result.description());	// dump 1402EA860
		g_Log.AddC(TColor::Red, "[ERROR] ItemBag load failed: %s (%s)", lpFileName, result.description());

		return false;
	}

	pugi::xml_node main_section = file.child("ItemBag");
	pugi::xml_node config_section = main_section.child("BagConfig");
	pugi::xml_node coin_section = main_section.child("AddCoin");
	pugi::xml_node summon_section = main_section.child("SummonBook");

	strcpy(this->m_BagData.szBagName, config_section.attribute("Name").as_string());
	this->m_BagData.dwItemDropRate = config_section.attribute("ItemRate").as_int(0);
	this->m_BagData.dwRandomSetItemDropRate = config_section.attribute("SetItemRate").as_int(0);
	this->m_BagData.dwDropMoney = config_section.attribute("MoneyDrop").as_int(0);
	this->m_BagData.iBagUseEffect = config_section.attribute("BagUseEffect").as_int(-1);
	this->m_BagData.dwBagUseRate = config_section.attribute("BagUseRate").as_int(0);
	this->m_BagData.dwSetItemCount = config_section.attribute("SetItemCount").as_int(1);
	this->m_BagData.bMasterySetItemInclude = config_section.attribute("MasterySetItemInclude").as_bool(false);
	this->m_BagData.bPentagramForBeginnersDrop = config_section.attribute("IsPentagramForBeginnersDrop").as_bool(false);
	this->m_BagData.dwPartyDropRate = config_section.attribute("PartyDropRate").as_int(0);
	this->m_BagData.bPartyOneDropOnly = config_section.attribute("PartyOneDropOnly").as_bool(false);
	this->m_BagData.btPartyShareType = config_section.attribute("PartyShareType").as_int(0);
	this->m_BagData.iBagUseType = config_section.attribute("BagUseType").as_int(0);
	this->m_BagData.iGCStorageType = config_section.attribute("GCStorageType").as_int(0);
	this->m_BagData.iGCRewardType = config_section.attribute("GCRewardType").as_int(0);

	this->m_BagData.bAddCoinEnable = coin_section.attribute("Enable").as_bool(false);
	this->m_BagData.btAddCoinType = coin_section.attribute("CoinType").as_int(0);
	this->m_BagData.dwAddCoinValue = coin_section.attribute("CoinValue").as_int(0);
	this->m_BagData.iAddCoinMinLevel = BagReadLevel(coin_section, "PlayerMinLevel", 0);
	this->m_BagData.iAddCoinMaxLevel = BagReadLevel(coin_section, "PlayerMaxLevel", BagMaxLevel());
	this->m_BagData.iAddCoinMinReset = BagReadReset(coin_section, "PlayerMinReset", 0);
	this->m_BagData.iAddCoinMaxReset = BagReadReset(coin_section, "PlayerMaxReset", BagMaxReset());

	pugi::xml_node ruud_section = main_section.child("Ruud");
	this->m_BagData.dwRuudGainRate = ruud_section.attribute("GainRate").as_int(0);
	this->m_BagData.dwRuudMinValue = ruud_section.attribute("MinValue").as_int(0);
	this->m_BagData.dwRuudMaxValue = ruud_section.attribute("MaxValue").as_int(0);
	this->m_BagData.iRuudMinLevel = BagReadLevel(ruud_section, "PlayerMinLevel", 0);
	this->m_BagData.iRuudMaxLevel = BagReadLevel(ruud_section, "PlayerMaxLevel", BagMaxLevel());
	this->m_BagData.iRuudMinReset = BagReadReset(ruud_section, "PlayerMinReset", 0);
	this->m_BagData.iRuudMaxReset = BagReadReset(ruud_section, "PlayerMaxReset", BagMaxReset());

	pugi::xml_node vip_section = main_section.child("VipOtherDrop");	// emulated loader (1402EA860), no default in the dump
	this->m_BagData.bVipOtherDropEnable = vip_section.attribute("Enable").as_bool(false);
	this->m_BagData.sVipOtherDropMinVipLevel = g_VipSystem.GetVipLevel(vip_section.attribute("PlayerMinVipLevel").as_int(-1));
	this->m_BagData.btVipOtherDropCoinType = vip_section.attribute("CoinType").as_int(0);
	this->m_BagData.iVipOtherDropCoinValue = vip_section.attribute("CoinValue").as_int(0);
	this->m_BagData.btVipOtherDropItemCount = vip_section.attribute("ItemCount").as_int(0);

	this->m_BagData.bSummonBookEnable = summon_section.attribute("Enable").as_bool(false);
	this->m_BagData.dwSummonBookDropRate = summon_section.attribute("DropRate").as_int(0);
	this->m_BagData.btSummonBookItemType = summon_section.attribute("ItemCat").as_int(0);
	this->m_BagData.wSummonBookItemIndex = summon_section.attribute("ItemIndex").as_int(0);

	if(this->m_BagData.dwItemDropRate < 10000 && this->m_BagData.dwDropMoney == 0)
	{
		g_Log.MsgBox("Error - %s bag has ItemDropRate lower than maximum and DropMoney is zero", lpFileName);
	}

	int SectionNumber;
	BAG_SECTION_DROP m_DropSection;
	BAG_SECTION_ITEMS m_ItemSection;
	BAG_ITEM m_Item;

	// S22: ItemBag > DropSection (UseMode, DisplayName) > DropAllow; 9.5 bags have DropAllow directly under ItemBag
	std::vector<pugi::xml_node> vtDropAllow;
	std::vector<int> vtUseMode;
	std::vector<int> vtDropSection;
	int iDropSectionCount = 0;

	for (pugi::xml_node dropsection = main_section.child("DropSection"); dropsection; dropsection = dropsection.next_sibling("DropSection"))
	{
		for (pugi::xml_node allow = dropsection.child("DropAllow"); allow; allow = allow.next_sibling("DropAllow"))
		{
			vtDropAllow.push_back(allow);
			vtUseMode.push_back(dropsection.attribute("UseMode").as_int(BAG_SECTION_USE_ALL));
			vtDropSection.push_back(iDropSectionCount);
		}

		iDropSectionCount++;
	}

	for (pugi::xml_node allow = main_section.child("DropAllow"); allow; allow = allow.next_sibling("DropAllow"))
	{
		vtDropAllow.push_back(allow);
		vtUseMode.push_back(BAG_SECTION_USE_ALL);
		vtDropSection.push_back(iDropSectionCount);
	}

	this->m_BagData.iDropSectionCount = iDropSectionCount + (main_section.child("DropAllow") ? 1 : 0);

	for (size_t iAllow = 0; iAllow < vtDropAllow.size(); iAllow++)
	{
		pugi::xml_node section = vtDropAllow[iAllow];
		SectionNumber = 1;
		m_DropSection.m_mapSectionItems.clear();
		m_DropSection.iUseMode = vtUseMode[iAllow];
		m_DropSection.iDropSection = vtDropSection[iAllow];
		m_DropSection.iUseSectionMinReset = BagReadReset(section, "PlayerMinReset", 0);
		m_DropSection.iUseSectionMaxReset = min(BagReadReset(section, "PlayerMaxReset", BagMaxReset()), BagMaxReset());	// dump 1402EBB82: never over the MAX

		for (int i = 0; i < MAX_TYPE_PLAYER; i++)
		{
			m_DropSection.btUseSectionAllowedClass[i] = section.attribute(GetCharacterClassName(i, true)).as_int();
		}

		m_DropSection.wUseSectionMinLevel = BagReadLevel(section, "PlayerMinLevel", 1);
		m_DropSection.wUseSectionMaxLevel = min(BagReadLevel(section, "PlayerMaxLevel", BagMaxLevel()), BagMaxLevel());	// dump 1402EBA92: never over the MAX

		m_DropSection.btUseSectionAllowedMapNum = section.attribute("MapNumber").as_int(-1);

		if ( m_DropSection.btUseSectionAllowedMapNum != 0xFF && MAX_MAP_RANGE(m_DropSection.btUseSectionAllowedMapNum) == FALSE )
		{
			g_Log.MsgBox("Error: Bag (%s), DropAllow Section:%d, btUseSectionAllowedMapNum value is wrong", lpFileName, m_DropSection.btUseSectionAllowedMapNum);
			continue;
		}

		for (pugi::xml_node dropsec = section.child("Drop"); dropsec; dropsec = dropsec.next_sibling())
		{
			m_ItemSection.btSectionID = SectionNumber;
			m_ItemSection.dwSectionUseRate = dropsec.attribute("Rate").as_int();
			m_ItemSection.btItemDropCount = dropsec.attribute("Count").as_int();
			m_ItemSection.btDropType = dropsec.attribute("Type").as_int(BAG_DROP_TYPE_RANDOM);
			m_ItemSection.iNextItem = 0;
			m_ItemSection.m_vtItems.clear();

			for (pugi::xml_node item = dropsec.child("Item"); item; item = item.next_sibling())
			{
				m_Item.btItemType = item.attribute("Cat").as_int(-1);
				m_Item.wItemIndex = item.attribute("Index").as_int(-1);
				m_Item.btItemMinLevel = item.attribute("ItemMinLevel").as_int(0);
				m_Item.btItemMaxLevel = item.attribute("ItemMaxLevel").as_int(0);
				m_Item.btItemDur = item.attribute("Durability").as_int(0);

				// dump 1402EBF0E: stackable items (1406BD490) and KindA 29 get at least 1
				int iBagItemType = ItemGetNumberMake(m_Item.btItemType, m_Item.wItemIndex);

				if (iBagItemType != -1 && m_Item.btItemDur < 1 && (IsOverlapItem(iBagItemType) > 0 || GetItemKindA(iBagItemType) == ITEM_KIND_A_HORN_CRYSTAL))
				{
					m_Item.btItemDur = 1;
				}
				m_Item.btIsSkill = item.attribute("Skill").as_int(0);
				m_Item.btIsLuck = item.attribute("Luck").as_int(0);
				m_Item.btIsOption = item.attribute("Option").as_int(0);
				BagReadTokens(item.attribute("Exc").as_string("-1"), m_Item.iExc, MAX_BAG_ITEM_EXC);
				m_Item.btIsExItem = m_Item.iExc[0];
				// dump 1402EC286 reads "SocketInfo" (5 ';' tokens); "SocketOption" kept for the old port bags
				BagReadTokens(item.attribute("SocketInfo") ? item.attribute("SocketInfo").as_string("") : item.attribute("SocketOption").as_string(""), m_Item.iSocketOption, MAX_BAG_ITEM_SOCKET);
				BagReadTokens(item.attribute("OptSlotInfo").as_string(""), m_Item.iOptSlot, MAX_BAG_ITEM_OPTSLOT);
				m_Item.iErrtelRank = item.attribute("ErrtelRank").as_int(1);
				m_Item.btIsSetItem = item.attribute("SetItem").as_int(0);
				m_Item.btIsSocketItem = item.attribute("SocketCount").as_int(0);
				m_Item.btIsElementalItem = item.attribute("ElementalItem").as_int(0);
				m_Item.btMuunEvolutionItemType = item.attribute("MuunEvolutionItemCat").as_int(-1);
				m_Item.wMuunEvolutionItemIndex = item.attribute("MuunEvolutionItemIndex").as_int(-1);
				m_Item.dwDuration = item.attribute("Duration").as_int(0);
				m_Item.iMinMoney = item.attribute("MinMoney").as_int(0);
				m_Item.iMaxMoney = item.attribute("MaxMoney").as_int(0);

				// dump 1402EC82B (unsigned): Min over Max takes Max; only one of them 0 clears both
				if ((DWORD)m_Item.iMinMoney > (DWORD)m_Item.iMaxMoney)
				{
					m_Item.iMinMoney = m_Item.iMaxMoney;
				}

				if ((m_Item.iMinMoney == 0 && m_Item.iMaxMoney != 0) || (m_Item.iMaxMoney == 0 && m_Item.iMinMoney != 0))
				{
					m_Item.iMinMoney = 0;
					m_Item.iMaxMoney = 0;
				}

				if (ItemGetNumberMake(m_Item.btItemType, m_Item.wItemIndex) == -1)
				{
					g_Log.MsgBox("Error: Wrong Item in %s bag (Cat: %d Index: %d)", this->m_BagData.szBagName, m_Item.btItemType, m_Item.wItemIndex);
					continue;
				}

				m_ItemSection.m_vtItems.push_back(m_Item);
			}

			if (m_ItemSection.btDropType == BAG_DROP_TYPE_ALL)
			{
				m_ItemSection.btItemDropCount = (BYTE)min(m_ItemSection.m_vtItems.size(), 255);
			}

			m_DropSection.m_mapSectionItems.insert(std::pair<int, BAG_SECTION_ITEMS>(SectionNumber, m_ItemSection));
			SectionNumber++;
		}

		// the DropAllow weight (dump +0x24): sum of the Drop Rates / Drop count
		DWORD dwRateSum = 0;

		for (std::map<int, BAG_SECTION_ITEMS>::iterator ItItems = m_DropSection.m_mapSectionItems.begin(); ItItems != m_DropSection.m_mapSectionItems.end(); ItItems++)
		{
			dwRateSum += ItItems->second.dwSectionUseRate;
		}

		m_DropSection.dwDropAllowRate = m_DropSection.m_mapSectionItems.empty() ? 0 : dwRateSum / (DWORD)m_DropSection.m_mapSectionItems.size();

		this->m_BagData.m_vtSectionDrop.push_back(m_DropSection);
	}

	this->m_BagData.m_bLoadBag = true;
	return true;
}

void CBag::InitBag()
{
	memset(this->m_BagData.szBagName, 0x00, sizeof(this->m_BagData.szBagName));
	this->m_BagData.dwDropMoney = 0;
	this->m_BagData.dwItemDropRate = 0;
	this->m_BagData.iBagUseEffect = -1;
	this->m_BagData.m_vtSectionDrop.clear();
	this->m_BagData.m_bLoadBag = false;
	this->m_BagData.iDropSectionCount = 0;
	this->m_BagData.dwPartyDropRate = 0;
	this->m_BagData.dwRuudGainRate = 0;
	this->m_BagData.bVipOtherDropEnable = false;	// dump 140386350
	this->m_BagData.sVipOtherDropMinVipLevel = -1;
	this->m_BagData.btVipOtherDropCoinType = 0;
	this->m_BagData.iVipOtherDropCoinValue = 0;
	this->m_BagData.btVipOtherDropItemCount = 0;
	this->m_bInventoryBag = false;
}

// dump 140373720: VIP level of the player (1404B65F0, -1 without VIP) against PlayerMinVipLevel
bool CBag::IsVipOtherDrop(int aIndex)
{
	if (this->m_BagData.bVipOtherDropEnable == false)
	{
		return false;
	}

	return g_VipSystem.GetVipLevel(gObj[aIndex].m_PlayerData->VipType) >= this->m_BagData.sVipOtherDropMinVipLevel;
}

// S22 IGC.GameServer_R_dump.exe sub_1402ECC70: a qualified DropAllow of the DropSection drawn by its own weight (DropAllow +0x24,
// dwDropAllowRate), keyed 1.. in the order of the DropAllows, TRandomPoolMgr by weight (14064D590, same weights drawn at random). The
// dump receives the DropSection (bag +0x170, 0x40 bytes) and its caller checks UseMode; the port keeps the DropAllows of all the
// sections in one list tagged with their section (iDropSection, iUseMode), which draws the same set
int CBag::GetDropSection(int aIndex, int iSection, int iPartyCount, BAG_SECTION_DROP &pRetDrop)
{
	if (this->m_BagData.m_bLoadBag == false)
	{
		return FALSE;
	}	
	
	if (ObjectMaxRange(aIndex) == false)
	{
		return FALSE;
	}

	if (gObj[aIndex].Type != OBJ_USER)
	{
		return FALSE;
	}

	if (this->m_BagData.m_vtSectionDrop.size() <= 0)
	{
		g_Log.AddC(TColor::Red, "[ERROR] Bag %s has no DropAllow sections in XML file", this->m_BagData.szBagName);	// dump 1402ECCEF
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];
	TRandomPoolMgr m_RandomPoolSection;

	m_RandomPoolSection.InitPool();
	int SectionID = 1;
	int iResets = lpObj->m_PlayerData->m_iResets;
	bool bParty = iPartyCount > 0;

	for (std::vector<BAG_SECTION_DROP>::iterator It = this->m_BagData.m_vtSectionDrop.begin(); It != this->m_BagData.m_vtSectionDrop.end(); It++, SectionID++)
	{
		if (iSection != -1 && It->iDropSection != iSection)
		{
			continue;
		}

		if (lpObj->MapNumber != It->btUseSectionAllowedMapNum && It->btUseSectionAllowedMapNum != 0xFF)
		{
			continue;
		}

		if (It->btUseSectionAllowedClass[lpObj->Class] == 0)
		{
			continue;
		}

		// dump 1402ECD98: 2..5 need that class evolution (PlayerData +0x95..+0x98 = ChangeUP 1..4), other values pass
		if (It->btUseSectionAllowedClass[lpObj->Class] > 1 && It->btUseSectionAllowedClass[lpObj->Class] <= 5)
		{
			if (It->btUseSectionAllowedClass[lpObj->Class] > (lpObj->m_PlayerData->ChangeUP + 1))
			{
				continue;
			}
		}

		if (BagUserLevel(lpObj) < It->wUseSectionMinLevel)
		{
			continue;
		}

		if (BagUserLevel(lpObj) > It->wUseSectionMaxLevel)
		{
			continue;
		}

		if (iResets < It->iUseSectionMinReset || iResets > It->iUseSectionMaxReset)
		{
			continue;
		}

		if ((It->iUseMode == BAG_SECTION_USE_SOLO && bParty == true) || (It->iUseMode == BAG_SECTION_USE_PARTY && bParty == false))
		{
			continue;
		}

		m_RandomPoolSection.AddValue(SectionID, (int)It->dwDropAllowRate);	// 1402ECE23
	}

	int RetSection = m_RandomPoolSection.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);	// 1402ECE42 (weights 0: TRandomPoolMgr draws at random)

	if (RetSection == 0)
	{
		return FALSE;
	}

	pRetDrop = this->m_BagData.m_vtSectionDrop[RetSection-1];

	return TRUE;
}

int CBag::GetItemsSection(BAG_SECTION_DROP &pDropSec, BAG_SECTION_ITEMS &pRetItems)
{
	TRandomPoolMgr m_RandomPoolSection;

	m_RandomPoolSection.InitPool();

	for (std::map<int, BAG_SECTION_ITEMS>::iterator It = pDropSec.m_mapSectionItems.begin(); It != pDropSec.m_mapSectionItems.end(); It++)
	{
		m_RandomPoolSection.AddValue(It->second.btSectionID, It->second.dwSectionUseRate);
	}

	int SectionID = m_RandomPoolSection.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);

	if (SectionID == 0)
	{
		g_Log.AddC(TColor::Red, "[ERROR] Bag %s has no Drop sections in XML file", this->m_BagData.szBagName);	// dump 1402ED042
		return FALSE;
	}

	pRetItems = pDropSec.m_mapSectionItems[SectionID];

	return TRUE;
}

int CBag::GetItem(BAG_SECTION_ITEMS &pItemsSec, BAG_ITEM & pRetItem)
{
	if (pItemsSec.m_vtItems.size() == 0)
	{
		g_Log.AddC(TColor::Red, "[ERROR] CBag::GetItem() -> Item Container is EMPTY - check XML File (%s)", this->m_BagData.szBagName);
		return FALSE;
	}

	int BagSize = pItemsSec.m_vtItems.size();
	int ItemNum = rand() % BagSize;

	if (pItemsSec.btDropType == BAG_DROP_TYPE_ALL)
	{
		ItemNum = pItemsSec.iNextItem++ % BagSize;
	}

	pRetItem = pItemsSec.m_vtItems[ItemNum];

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1402ED240: 2 the Zen of the bag went to the player (no item), 1 pItem is ready (the set item or
// an item of the first DropSection), 0 nothing. The Zen flag comes from CBagManager::GetItemFromBag (1402EFF52)
int CBag::GetReadyItemToUse(int aIndex, bool bZenAllowed, CItem &pItem, time_t & DurationItem)
{
	LPOBJ lpObj = &gObj[aIndex];

	BAG_ITEM m_Item;
	BAG_SECTION_ITEMS m_ItemSection;
	BAG_SECTION_DROP m_DropSection;

	// dump 1402ED291: DropMoney when the ItemRate draw fails, straight to the player with Lang 694
	if (bZenAllowed == true && this->m_BagData.dwDropMoney > 0 && (DWORD)(1 + GetLargeRand() % 10000) > this->m_BagData.dwItemDropRate)
	{
		// the dump adds it without the Zen limit (1402ED2CD); the port keeps the 2 000 000 000 limit of CBag::DropBagItem
		if ((INT64)lpObj->m_PlayerData->Money + this->m_BagData.dwDropMoney < 2000000000)
		{
			lpObj->m_PlayerData->Money += this->m_BagData.dwDropMoney;
			GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 694), this->m_BagData.dwDropMoney);
		}

		g_Log.Add("[%s] Drop Zen [%s][%s] [%d Zen]", this->m_BagData.szBagName, lpObj->AccountID, lpObj->Name, this->m_BagData.dwDropMoney);
		return 2;
	}

	// dump 1402ED34E: SetItemRate draw, the random set item into pItem (1406955F0)
	if ((DWORD)(1 + GetLargeRand() % 10000) <= this->m_BagData.dwRandomSetItemDropRate)
	{
		MakeRandomSetItem(aIndex, pItem, this->m_BagData.bMasterySetItemInclude);
		g_Log.Add("[%s] Drop SetItem", this->m_BagData.szBagName);
		return 1;
	}

	// dump 1402ED39D: only the first DropSection (bag +0x170 begin)
	int iResult = this->GetDropSection(aIndex, 0, 0, m_DropSection);

	if (iResult == FALSE)
	{
		return 0;
	}

	iResult = this->GetItemsSection(m_DropSection, m_ItemSection);

	if (iResult == FALSE)
	{
		return 0;
	}

	if (this->GetItem(m_ItemSection, m_Item) == FALSE)
	{
		g_Log.AddC(TColor::Red, "[ERROR] Bag %s -> GetItem() == FALSE -> probably no item in %d section", this->m_BagData.szBagName, m_ItemSection.btSectionID);
		return 0;
	}

	bool bResult = gLuaBag.MakeItemFromBag(aIndex, &m_Item, pItem, DurationItem);

	if (bResult == false)
	{
		g_Log.Add("[%s] Create Item Fail [%s][%s]", this->m_BagData.szBagName, lpObj->AccountID, lpObj->Name);
		return 0;
	}

	g_Log.Add("[%s] Create Item [%s][%s] : (%d)(%d/%d) Item:(%s)%d", this->m_BagData.szBagName,
		lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y, ItemAttribute[ITEMGET(m_Item.btItemType, m_Item.wItemIndex)].Name, ITEMGET(m_Item.btItemType, m_Item.wItemIndex));

	return true;
}

int CBag::GetItemLevel(int MinLevel, int MaxLevel)
{
	if (MinLevel == MaxLevel)	return MinLevel;

	int sub, level = 0;

	__try
	{
		sub = (MaxLevel - MinLevel) + 1;
		level = MinLevel + (rand() % sub);
	}

	__except (sub = 1, 1)
	{
		return 0;
	}

	return level;
}

void CBag::MakeBagEffectUse(int aIndex, int iMonsterIndex)
{
	PMSG_SERVERCMD ServerCmd;

	PHeadSubSetB((LPBYTE)&ServerCmd, S2C_CHARACTER, S2C_CHARACTER_SERVER_CMD, sizeof(ServerCmd));
	ServerCmd.CmdType = this->m_BagData.iBagUseEffect;

	switch (this->m_BagData.iBagUseEffect)
	{
		case 0:
			ServerCmd.X = gObj[iMonsterIndex].X;
			ServerCmd.Y = gObj[iMonsterIndex].Y;
			break;
		case 2:
			ServerCmd.X = gObj[iMonsterIndex].X;
			ServerCmd.Y = gObj[iMonsterIndex].Y;
			break;
		case 58:
			ServerCmd.X = SET_NUMBERH(aIndex);
			ServerCmd.Y = SET_NUMBERL(aIndex);
			break;
	}

	GSProtocol.MsgSendV2(&gObj[aIndex], (LPBYTE)&ServerCmd, ServerCmd.h.size);
	IOCP.DataSend(aIndex, (LPBYTE)&ServerCmd, ServerCmd.h.size);
}

// dump CBag::AddCoin 1402ED690
void CBag::AddCoin(int aIndex, int iPartyCount)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (this->m_BagData.bAddCoinEnable == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// S22 AddCoin PlayerMin/MaxLevel, PlayerMin/MaxReset
	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData != NULL)
	{
		int iLevel = BagUserLevel(lpObj);	// dump 1402ED6D2
		int iResets = lpObj->m_PlayerData->m_iResets;

		if (iLevel < this->m_BagData.iAddCoinMinLevel || iLevel > this->m_BagData.iAddCoinMaxLevel ||
			iResets < this->m_BagData.iAddCoinMinReset || iResets > this->m_BagData.iAddCoinMaxReset)
		{
			return;
		}
	}

	int iValue = this->GetPartyShare(iPartyCount, this->m_BagData.dwAddCoinValue);

	// dump AddCoin: VipSystem ItemExtRules WCoinBonus (type 0) / GPBonus (type 1), percent
	if (this->m_BagData.btAddCoinType == 0)
	{
		iValue += iValue * g_VipSystem.GetWCoinBonus(lpObj) / 100;
	}
	else if (this->m_BagData.btAddCoinType == 1)
	{
		iValue += iValue * g_VipSystem.GetGPBonus(lpObj) / 100;
	}

	// dump 1402ED7EB: CoinMng CoinAdd with the reason text 502 (the 9.5 port sent only the DataServer request, without the coin
	// of the player, the maximum check or the CoinMng message)
	cManager.CoinAdd(aIndex, this->m_BagData.btAddCoinType, iValue, "CBag::AddCoin", 502);
	g_Log.Add("[Bag Manager] (%s)(%s) Add Coin: (Type:%d) (Amount:%d) (Bag:%s)(Party: %d)", lpObj->AccountID, lpObj->Name, this->m_BagData.btAddCoinType, iValue,
		this->m_BagData.szBagName, iPartyCount);
}

// dump 1402ED850: GainRate draw, MinValue..MaxValue (the party share except inventory bags)
void CBag::AddRuud(int aIndex, int iPartyCount)
{
	if (ObjectMaxRange(aIndex) == false || this->m_BagData.dwRuudGainRate == 0 || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// Ruud PlayerMin/MaxLevel, PlayerMin/MaxReset: the dump loads them (virtualized loader) but 1402ED850 never checks them; kept
	if (1 + GetLargeRand() % 10000 > this->m_BagData.dwRuudGainRate)
	{
		g_Log.Add("[Bag Manager] (%s)(%s) Add Ruud GainRuudRate failed (%s).", lpObj->AccountID, lpObj->Name, this->m_BagData.szBagName);
		return;
	}

	int iMin = this->m_BagData.dwRuudMinValue;
	int iMax = max((int)this->m_BagData.dwRuudMaxValue, iMin);
	int iValue = iMin + GetLargeRand() % (iMax - iMin + 1);

	if (this->m_bInventoryBag == false)
	{
		iValue = this->GetPartyShare(iPartyCount, iValue);
	}

	iValue += iValue * g_VipSystem.GetRuudBonus(lpObj) / 100;	// VipSystem ItemExtRules RuudBonus, percent
	lpObj->m_PlayerData->Ruud += iValue;
	GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, iValue, true);
	g_Log.Add("[Bag Manager] (%s)(%s) Add Ruud: (Amount:%d) (Bag:%s)(Party: %d)", lpObj->AccountID, lpObj->Name, iValue, this->m_BagData.szBagName, iPartyCount);
}

// dump 1402EDDD0: PartyShareType 0 divides between the members
int CBag::GetPartyShare(int iPartyCount, int iValue)
{
	if (iPartyCount <= 0 || iValue <= 0 || this->m_BagData.btPartyShareType != 0)
	{
		return iValue;
	}

	return max(iValue / iPartyCount, 1);
}

// S22 drop hierarchy 1..3 (dump CEventBag / CMonsterBag / CCommonBag UseBag): pentagram for beginners, or SetItemCount draws of
// SetItemRate, or the Zen when the ItemRate draw fails; 0 goes on with the drop sections
int CBag::DropBagPreItems(int aIndex, BYTE btX, BYTE btY, int iPartyCount, BAG_GREMORY_INFO * lpGremory)
{
	LPOBJ lpObj = &gObj[aIndex];

	// dump 1402EDB30: the pentagram for beginners (4 open slots) and its 4 errtels (one rank 1 option, level 0), all of one
	// random element, around the player
	if (this->m_BagData.bPentagramForBeginnersDrop == true)
	{
		static const int s_Item[5] = { ITEMGET(12,215), ITEMGET(12,222), ITEMGET(12,232), ITEMGET(12,242), ITEMGET(12,252) };
		BYTE btElement = 1 + rand() % 5;

		for (int i = 0; i < 5; i++)
		{
			BYTE cDropX = lpObj->X;
			BYTE cDropY = lpObj->Y;

			if (gObjGetRandomItemDropLocation(lpObj->MapNumber, cDropX, cDropY, 3, 3, 10) == FALSE)
			{
				cDropX = lpObj->X;
				cDropY = lpObj->Y;
			}

			BYTE SocketOption[5];
			BYTE btMainAttribute = btElement | 0x10;
			memset(SocketOption, 0xFF, sizeof(SocketOption));

			if (i == 0)
			{
				memset(SocketOption, 0xFE, 4);
			}
			else
			{
				g_PentagramMixSystem.MakeJewelOption(s_Item[i], btElement, 0, SocketOption, btMainAttribute, 1);	// 1402EDC9A: rank 1, level 0
			}

			ItemSerialCreateSend(aIndex, GetItemCreateMapNumber(lpObj->MapNumber), cDropX, cDropY, s_Item[i], 0, ItemGetDurability(s_Item[i], 0, 0, 0), 0, 0, 0, aIndex, 0, 0, 0,
				SocketOption, btMainAttribute);
		}

		g_Log.Add("[%s] Drop Pentagram for beginners [%s][%s] Element:%d", this->m_BagData.szBagName, lpObj->AccountID, lpObj->Name, btElement);
		return 1;
	}

	if (this->m_BagData.dwRandomSetItemDropRate > 0)
	{
		bool bDrop = false;

		for (DWORD i = 0; i < max(this->m_BagData.dwSetItemCount, 1); i++)
		{
			if (1 + GetLargeRand() % 10000 > this->m_BagData.dwRandomSetItemDropRate)
			{
				continue;
			}

			if (lpGremory != NULL)
			{
				_stGremoryCaseItem stItem;
				MakeRewardSetItem(aIndex, btX, btY, 1, GetItemCreateMapNumber(lpObj->MapNumber), stItem, this->m_BagData.bMasterySetItemInclude);
				stItem.btStorageType = lpGremory->btStorageType;
				stItem.btRewardSource = lpGremory->btRewardSource;
				g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, lpGremory->iExpireDays);
			}
			else if (this->m_bInventoryBag == true)
			{
				// dump CInventoryBag::UseBag 1404DB8B0: MakeRewardSetItem 1406953F0 with its last argument 1 creates it with the map 214
				// (140695528), the inventory bag item that ItemSerialCreateRecv inserts and answers with D0:F2 (the 9.5 port used 235,
				// so CGReqUseInventoryItemBag answered before the item arrived)
				CLuaBag::m_iInventoryBagCreated++;
				MakeRewardSetItem(aIndex, btX, btY, 1, BAG_RESULT_MAP_INVENTORY_BAG, this->m_BagData.bMasterySetItemInclude);
			}
			else
			{
				MakeRewardSetItem(aIndex, btX, btY, 1, GetItemCreateMapNumber(lpObj->MapNumber), this->m_BagData.bMasterySetItemInclude);
			}

			g_Log.Add("[%s] Drop SetItem, Party:(%d)", this->m_BagData.szBagName, iPartyCount);
			bDrop = true;
		}

		return bDrop ? 1 : 0;
	}

	if (this->m_BagData.dwDropMoney > 0 && 1 + GetLargeRand() % 10000 > this->m_BagData.dwItemDropRate)
	{
		int iMoney = this->GetPartyShare(iPartyCount, this->m_BagData.dwDropMoney);

		MapC[lpObj->MapNumber].MoneyItemDrop(iMoney, lpObj->X, lpObj->Y);
		g_Log.Add("[%s][Party: %d] Drop Zen [%s][%s] [%d Zen]", this->m_BagData.szBagName, iPartyCount, lpObj->AccountID, lpObj->Name, iMoney);
		return 2;
	}

	return 0;
}

// every DropSection drops its own items (Type 1: all the items of the chosen Drop). bCommonBag: the rules of CCommonBag::UseBag
// 140373720 / CInventoryBag::UseBag 1404DB7B0 (1403738A0 / 1404DB930): the UseMode of the section is checked first without a
// message, a section without a qualified DropAllow sends Lang 539 (1403739B0 / 1404DBA41) and the next section goes on, and a
// failed create stops that section (1404DC048 / 140374068)
int CBag::DropBagSections(int aIndex, int iMonsterIndex, int iPartyCount, BAG_GREMORY_INFO * lpGremory, bool bVipOtherDrop, bool bCommonBag)
{
	LPOBJ lpMonsterObj = &gObj[iMonsterIndex];
	int iDropped = 0;

	// local correction: a bag without items that gives Ruud, coins, Zen or a summon book (the Ruud Boxes) is complete as it is; the
	// dump logs the error of 1402ECCEF and tells the player "You cannot use this bag" (Lang 539) although the Ruud is given
	if (this->m_BagData.m_vtSectionDrop.empty() == true && (this->m_BagData.dwRuudGainRate != 0 || this->m_BagData.bAddCoinEnable == true ||
		this->m_BagData.dwDropMoney != 0 || this->m_BagData.bSummonBookEnable == true))
	{
		return 0;
	}

	for (int iSection = 0; iSection < this->m_BagData.iDropSectionCount; iSection++)
	{
		BAG_SECTION_DROP DropSection;
		BAG_SECTION_ITEMS ItemSection;

		if (bCommonBag == true)
		{
			if (this->IsDropSectionUseMode(iSection, iPartyCount) == false)
			{
				continue;
			}

			if (this->GetDropSection(aIndex, iSection, iPartyCount, DropSection) == FALSE)
			{
				MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID, 539));
				continue;
			}
		}
		else if (this->GetDropSection(aIndex, iSection, iPartyCount, DropSection) == FALSE)
		{
			continue;
		}

		if (this->GetItemsSection(DropSection, ItemSection) == FALSE)
		{
			continue;
		}

		if (ItemSection.btItemDropCount <= 0)
		{
			g_Log.AddC(TColor::Red, "[ERROR] Bag %s/%d has ItemDropCount <= 0 - check XML file)", this->m_BagData.szBagName, iSection);
			continue;
		}

		int iCount = ItemSection.btItemDropCount;

		// <VipOtherDrop> ItemCount (CCommonBag::UseBag 140373720, CEventBag::UseBag 1403E6F7D); Type 1 drops each item of the
		// section once whatever the count (dump 1403E73FA iterates the item vector), so the extra count does not repeat items there
		if (bVipOtherDrop == true && ItemSection.btDropType != BAG_DROP_TYPE_ALL && this->IsVipOtherDrop(aIndex) == true)
		{
			iCount += this->m_BagData.btVipOtherDropItemCount;
		}

		for (int i = 0; i < iCount; i++)
		{
			BYTE cDropX = lpMonsterObj->X;
			BYTE cDropY = lpMonsterObj->Y;

			if (iCount > 1 && gObjGetRandomItemDropLocation(lpMonsterObj->MapNumber, cDropX, cDropY, 4, 4, 10) == FALSE)
			{
				cDropX = lpMonsterObj->X;
				cDropY = lpMonsterObj->Y;
			}

			if (this->m_bDropUnderUser == true)	// dump CMonsterBag 14054523B: Common.ini [Custom] DropMonsterBagUnderChar
			{
				cDropX = (BYTE)gObj[aIndex].X;
				cDropY = (BYTE)gObj[aIndex].Y;
			}

			BAG_ITEM Item;

			if (this->GetItem(ItemSection, Item) == FALSE)
			{
				g_Log.AddC(TColor::Red, "[ERROR] Bag %s/%d -> GetItem() == FALSE -> probably no item in %d section", this->m_BagData.szBagName, iSection, ItemSection.btSectionID);
				break;
			}

			if (this->DropBagItem(aIndex, iMonsterIndex, Item, cDropX, cDropY, iCount > 1, lpGremory) == true)
			{
				iDropped++;
			}
			else if (bCommonBag == true && ITEMGET(Item.btItemType, Item.wItemIndex) != ITEMGET(14,15))	// the Zen of the item 14,15 is not a create
			{
				break;
			}
		}
	}

	return iDropped;
}

// dump 1403738A0 / 1404DB930 (integration of CBag::DropBagSections): UseMode of the DropSection, 0 only alone and 1 only in a party
// (the DropAllows of the port carry the UseMode of their section; a section without DropAllow passes and gets Lang 539)
bool CBag::IsDropSectionUseMode(int iSection, int iPartyCount)
{
	for (std::vector<BAG_SECTION_DROP>::iterator It = this->m_BagData.m_vtSectionDrop.begin(); It != this->m_BagData.m_vtSectionDrop.end(); It++)
	{
		if (It->iDropSection != iSection)
		{
			continue;
		}

		if (iPartyCount > 0)
		{
			return It->iUseMode != BAG_SECTION_USE_SOLO;
		}

		return It->iUseMode != BAG_SECTION_USE_PARTY;
	}

	return true;
}

// the item 14,15 with MinMoney / MaxMoney gives that Zen to the player and is not a drop (dump item 7183)
bool CBag::DropBagItem(int aIndex, int iMonsterIndex, BAG_ITEM & Item, BYTE btX, BYTE btY, bool bMulti, BAG_GREMORY_INFO * lpGremory)
{
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpMonsterObj = &gObj[iMonsterIndex];
	int iType = ITEMGET(Item.btItemType, Item.wItemIndex);

	if (iType == ITEMGET(14,15))
	{
		if (Item.iMinMoney > 0 && Item.iMaxMoney > 0)
		{
			int iMoney = Item.iMinMoney + GetLargeRand() % (max(Item.iMaxMoney, Item.iMinMoney) - Item.iMinMoney + 1);

			if ((INT64)lpObj->m_PlayerData->Money + iMoney < 2000000000)
			{
				lpObj->m_PlayerData->Money += iMoney;
				GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
			}
		}

		return false;
	}

	bool bResult;

	if (lpGremory != NULL)
	{
		_stGremoryCaseItem stItem;
		bResult = gLuaBag.MakeItemFromBagForGremoryCase(aIndex, &Item, stItem);

		if (bResult == true)
		{
			stItem.btStorageType = lpGremory->btStorageType;
			stItem.btRewardSource = lpGremory->btRewardSource;
			g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, lpGremory->iExpireDays);
		}
	}
	else if (this->m_bInventoryBag == true)
	{
		bResult = gLuaBag.CreateInventoryBagItem(aIndex, &Item);
	}
	else if (bMulti == true && iMonsterIndex != aIndex)
	{
		bResult = gLuaBag.DropMonsterBag(aIndex, iMonsterIndex, lpMonsterObj->MapNumber, btX, btY, &Item);
	}
	else
	{
		bResult = gLuaBag.DropCommonBag(aIndex, lpMonsterObj->MapNumber, btX, btY, &Item);
	}

	if (bResult == false)
	{
		g_Log.Add("[%s] Drop Fail [%s][%s]", this->m_BagData.szBagName, lpObj->AccountID, lpObj->Name);
		return false;
	}

	g_Log.Add("[%s] Drop Item [%s][%s] : (%d)(%d/%d) Item:(%s)%d", this->m_BagData.szBagName, lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y,
		ItemAttribute[iType].Name, iType);
	return true;
}

void CBag::DropSummonItem(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (this->m_BagData.bSummonBookEnable == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_bIsHelpMon == true)
	{
		return;
	}

	if (GetLargeRand() % 1000000 <= this->m_BagData.dwSummonBookDropRate)
	{
		int iType = ItemGetNumberMake(this->m_BagData.btSummonBookItemType, this->m_BagData.wSummonBookItemIndex);

		if (iType == -1)
		{
			return;
		}

		ItemSerialCreateSend(aIndex, GetItemCreateMapNumber(gObj[aIndex].MapNumber), gObj[aIndex].X, gObj[aIndex].Y, iType, 0, -1, 0, 0, 0, aIndex, 0, 0, 0, 0, 0);
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

