//////////////////////////////////////////////////////////////////////
// ItemDropControl.cpp
// S22 monster drop system (Data\Items\Drop). See ItemDropControl.h
#include "stdafx.h"
#include "ItemDropControl.h"
#include "MasteryItem.h"
#include "LegendaryItem.h"
#include "user.h"
#include "gObjMonster.h"
#include "GameMain.h"
#include "DSProtocol.h"
#include "MapClass.h"
#include "TLog.h"
#include "IniReader.h"
#include "configread.h"
#include "LargeRand.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "ItemOptionTypeMng.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "PentagramMixSystem.h"
#include "WingGradedOption.h"
#include "EarringAttribute.h"
#include "ItemOptionTypeMng.h"
#include "SetItemOption.h"
#include "InstanceSystem.h"
#include "RealmItemDrop.h"
#include "CharacterItemDrop.h"
#include "WingCoreSystem.h"
#include "ArtifactSystem.h"
#include "CastleSiegeSync.h"
#include "CrywolfSync.h"
#include "DevilSquare.h"
#include "VipSys.h"
#include "MuunSystem.h"
#include "BonusEvent.h"
#include "GensSystem.h"
#include "MapAttribute.h"
#include "EvoMon.h"
#include "BaseBallMng.h"
#include "JewelBingoMng.h"
#include "BombGameMng.h"
#include "MuRummyMng.h"

ItemDropControl g_ItemDropControl;

static int ReadIntAttr(pugi::xml_node& node, const char* szName, int iDefault)
{
	return node.attribute(szName).as_int(iDefault);
}

ItemDropControl::ItemDropControl()
{
	this->m_bLoaded = false;
	this->m_bDebugMode = false;
	this->m_nDropProbabilityZen = 0;
	this->m_nDropProbabilityAllMonster = 0;
	this->m_nDropProbabilityEachMonster = 0;
	this->m_nDropProbabilityEventMaterialItem = 0;
	this->m_nDropProbabilitySetItem = 0;
	this->m_nDropProbabilityMax_NoItems = 0;
	this->m_nAppleDropRate = 2000;
	this->m_nAppleDropMonsterMaxLevel = 20;
	this->m_bFireCrackerUseEffectOnly = false;
	this->m_bHeartEvent = false;
	this->m_nHeartDropRate = 0;
	this->m_nHeartMaxDropCountPerDay = 0;
	this->m_nHeartDropCount = 0;
	this->m_nItemLuckRate = 4;
	this->m_nItemSkillRate = 6;
	this->m_nExcItemLuckRate = 1;
	this->m_nExcItemSkillRate = 1;
	this->m_nAncItemLuckRate = 4;
	this->m_nAncItemSkillRate = 6;
	this->m_nOptionDropMode = 0;
	this->m_bMasteryEquipmentInGeneralDrop = false;
	this->m_bMasteryEquipmentInLOTDrop = false;
	this->m_nZenDisappearTime = 15;
	this->m_nItemDisappearTime = 20;
	this->m_nItemLootingTime = 10;
	this->m_fZenDropMultipler = 1.0f;
	this->m_fQuestZenMultipler = 1.0f;
	this->m_nZenMultiSpotDropRate = 25;
	this->m_nZenExtraDropRate = 0;
	this->m_fExcItemDropMultipler = 1.0f;
	this->m_nExcItemDropMaxRate = 20000;
	memset(this->m_bEventEnable, 0, sizeof(this->m_bEventEnable));
	InitializeCriticalSection(&this->m_csDrop);
}

ItemDropControl::~ItemDropControl()
{
	DeleteCriticalSection(&this->m_csDrop);
}

// dump CConfigread::ReadConfig_7 14043FA40
void ItemDropControl::Load_ItemDropControl(char* chFileName)
{
	CIniReader Ini(chFileName);

	this->m_bDebugMode = Ini.ReadInt("ItemDropControl", "DebugMode", 0) != 0;
	this->m_nDropProbabilityAllMonster = Ini.ReadInt("ItemDropControl", "AllMonsterItemDropRate", 0);
	this->m_nDropProbabilityEachMonster = Ini.ReadInt("ItemDropControl", "EachMonsterItemDropRate", 0);
	this->m_nDropProbabilityEventMaterialItem = Ini.ReadInt("ItemDropControl", "EventItemDropRate", 0);
	this->m_nDropProbabilitySetItem = Ini.ReadInt("ItemDropControl", "SetItemDropRate", 0);
	this->m_nDropProbabilityZen = Ini.ReadInt("ItemDropControl", "ZenDropRate", 0);
	this->m_nDropProbabilityMax_NoItems = Ini.ReadInt("ItemDropControl", "NoItemRate", 0);
	this->m_nAppleDropRate = Ini.ReadInt("ItemDropControl", "AppleDropRate", 2000);
	this->m_nAppleDropMonsterMaxLevel = Ini.ReadInt("ItemDropControl", "AppleDropMonsterMaxLevel", 20);
	this->m_nItemLuckRate = Ini.ReadInt("ItemDropControl", "ItemLuckRate", 4);
	this->m_nItemSkillRate = Ini.ReadInt("ItemDropControl", "ItemSkillRate", 6);
	this->m_nExcItemLuckRate = Ini.ReadInt("ItemDropControl", "ExcItemLuckRate", 1);
	this->m_nExcItemSkillRate = Ini.ReadInt("ItemDropControl", "ExcItemSkillRate", 100);	// dump 14043FC35: default 100
	this->m_nAncItemLuckRate = Ini.ReadInt("ItemDropControl", "AncItemLuckRate", 4);
	this->m_nAncItemSkillRate = Ini.ReadInt("ItemDropControl", "AncItemSkillRate", 6);
	this->m_nOptionDropMode = Ini.ReadInt("ItemDropControl", "OptionDropMode", 0);

	// Original defect (dump 14043FCAD): both keys are read from a [General] section the shipped file does not have, so the dump
	// always takes 0; they are read here from [ItemDropControl], where the file defines them
	this->m_bMasteryEquipmentInGeneralDrop = Ini.ReadInt("ItemDropControl", "MasteryEquipmentInGeneralDrop", 0) != 0;
	this->m_bMasteryEquipmentInLOTDrop = Ini.ReadInt("ItemDropControl", "MasteryEquipmentInLOTDrop", 0) != 0;

	// dump 14043FCFA..14043FDCB: defaults 15 / 20 / 10 seconds and 3
	this->m_nZenDisappearTime = Ini.ReadInt("ItemDropControl", "ZenDisappearTime", 10);
	this->m_nItemDisappearTime = Ini.ReadInt("ItemDropControl", "ItemDisappearTime", 20);
	this->m_nItemLootingTime = Ini.ReadInt("ItemDropControl", "ItemLootingTime", 15);
	this->m_fZenDropMultipler = Ini.ReadFloat("ItemDropControl", "ZenDropMultipler", 1.0f);
	this->m_fQuestZenMultipler = Ini.ReadFloat("ItemDropControl", "QuestZenMultipler", 1.0f);
	this->m_nZenMultiSpotDropRate = Ini.ReadInt("ItemDropControl", "ZenMultiSpotDropRate", 3);
	this->m_nZenExtraDropRate = Ini.ReadInt("ItemDropControl", "ZenExtraDropRate", 0);	// not in the dump
	this->m_fExcItemDropMultipler = Ini.ReadFloat("ItemDropControl", "ExcItemDropMultipler", 1.0f);	// not in the dump
	this->m_nExcItemDropMaxRate = Ini.ReadInt("ItemDropControl", "ExcItemDropMaxRate", 20000);	// not in the dump

	if (this->m_nItemLootingTime != 0)	// dump 14043FE60
	{
		g_Log.Add("[Option] Looting Time Set : %d seconds", this->m_nItemLootingTime);
	}

	// local guard: the dump has no NoItemRate check
	if (this->m_nDropProbabilityMax_NoItems <= 0)
	{
		g_Log.MsgBox("[ItemDropControl] %s: NoItemRate must be greater than 0", chFileName);
		return;
	}

	this->m_bLoaded = true;
	g_Log.Add("[ItemDropControl] Load %s file OK (All:%d Each:%d Event:%d Set:%d Zen:%d NoItem:%d)", chFileName,
		this->m_nDropProbabilityAllMonster, this->m_nDropProbabilityEachMonster, this->m_nDropProbabilityEventMaterialItem,
		this->m_nDropProbabilitySetItem, this->m_nDropProbabilityZen, this->m_nDropProbabilityMax_NoItems);
}

void ItemDropControl::Load_EventItemDropConfig(char* chFileName)
{
	CIniReader Ini(chFileName);

	static const struct { int iType; const char* szSection; const char* szKey; } s_EventKeys[] =
	{
		{ _ItemDropEventType_RibbonBoxEvent, "EventItemDrop", "RibbonBoxEvent" },
		{ _ItemDropEventType_ChocolateBoxEvent, "EventItemDrop", "ChocolateBoxEvent" },
		{ _ItemDropEventType_CandyBoxEvent, "EventItemDrop", "CandyBoxEvent" },
		{ _ItemDropEventType_XMasEvent, "EventItemDrop", "XMasStartEvent" },
		{ _ItemDropEventType_FireCrackerEvent, "EventItemDrop", "FireCrackerEvent" },
		{ _ItemDropEventType_HeartOfLoveEvent, "EventItemDrop", "HeartOfLoveEvent" },
		{ _ItemDropEventType_MedalEvent, "EventItemDrop", "MedalEvent" },
		{ _ItemDropEventType_HallowinDayEventOn, "EventItemDrop", "HalloweenEvent" },
		{ _ItemDropEventType_CherryBlossomEventOn, "EventItemDrop", "CherryBlossomEvent" },
		{ _ItemDropEventType_LuckyCoinEventOn, "EventItemDrop", "LuckyCoinEvent" },
		{ _ItemDropEventType_XMasAttackEvent, "EventItemDrop", "StarOfChristmasEvent" },
		{ _ItemDropEventType_DropGoldNSilverBox, "EventItemDrop", "SealedBoxDrop" },
		{ _ItemDropEventType_RemedyOfLove, "EventItemDrop", "RemedyOfLoveEvent" },
		{ _ItemDropEventType_GemOfSecret, "EventItemDrop", "GemOfSecretEvent" },
		{ _ItemDropEventType_BoxOfLuck, "EventItemDrop", "BoxOfLuckEvent" },
		{ _ItemDropEventType_ElementalSymbol, "ElementalSymbol", "ElementalSymbolDrop" },
		{ _ItemDropEventType_MagicSolution, "MagicSolution", "WingSolutionDrop" },
		{ _ItemDropEventType_NewYearEvent, "EventItemDrop", "NewYearEvent" },
		{ _ItemDropEventType_BoxOfHeaven, "EventItemDrop", "BoxOfHeavenEvent" },
		{ _ItemDropEventType_AutumnEvent, "EventItemDrop", "AutumnEvent" },
	};
	// 12 (card games) and 14 (evolution monster) follow their own systems, IsEventEnable

	memset(this->m_bEventEnable, 0, sizeof(this->m_bEventEnable));

	this->m_bFireCrackerUseEffectOnly = Ini.ReadInt("EventItemDrop", "FireCrackerUseEffectOnly", 0) != 0;	// read by CGItemDropRequest 1405D60A9
	this->m_bHeartEvent = Ini.ReadInt("EventItemDrop", "HeartEvent", 0) != 0;
	this->m_nHeartMaxDropCountPerDay = Ini.ReadInt("EventItemDrop", "HeartMaxDropCountPerDay", 10);	// emulated ReadConfig defaults
	this->m_nHeartDropRate = Ini.ReadInt("EventItemDrop", "HeartDropRate", 100);

	// emulated ReadConfig: the durability a magic bell gives is its durability times these (gObjUseMagicSolution)
	this->m_iWingSolutionAddValue[0] = Ini.ReadInt("MagicSolution", "2ndWingSolutionAddValue", 1);
	this->m_iWingSolutionAddValue[1] = Ini.ReadInt("MagicSolution", "3rdWingSolutionAddValue", 1);
	this->m_iWingSolutionAddValue[2] = Ini.ReadInt("MagicSolution", "4thWingSolutionAddValue", 1);

	for (int i = 0; i < _countof(s_EventKeys); i++)
	{
		this->m_bEventEnable[s_EventKeys[i].iType] = Ini.ReadInt((LPSTR)s_EventKeys[i].szSection, (LPSTR)s_EventKeys[i].szKey, 0) != 0;
	}
}

bool ItemDropControl::Get_CommonServerEvent()
{
	for (int i = 0; i < MAX_ITEMDROP_EVENT_TYPE; i++)
	{
		if (this->IsEventEnable(i) == true)
		{
			return true;
		}
	}

	return false;
}

bool ItemDropControl::IsEventEnable(int iEventType)
{
	if (iEventType < 0 || iEventType >= MAX_ITEMDROP_EVENT_TYPE)
	{
		return false;
	}

	if (iEventType == _ItemDropEventType_CardGameEventOn)
	{
		return g_CMuRummyMng.IsMuRummyEventOn() == true || g_BombGameMng.IsEnable() == true || g_JewelBingoMng.IsEnable() == true ||
			g_BaseBallMng.IsEnable() == true;
	}

	if (iEventType == _ItemDropEventType_EvoMonEventOnOff)
	{
		return g_EvoMonRenewal.IsEnable() == true;
	}

	return this->m_bEventEnable[iEventType];
}

// dump 140440350 (EventItemDrop) / AllMonster / SetItem / EachMonsterMap loaders: Player* default -1, Monster* default 0; the
// consumers (e.g. 14042DE65) skip a bound of -1. A missing MonsterMaxLevel (0) would block every monster: -1 is kept as its
// default (dump default fixed, the shipped files always define both)
void ItemDropControl::ReadCondition(void* lpNode, _tagItemDropCondition& Condition, bool bMonster)
{
	pugi::xml_node& node = *(pugi::xml_node*)lpNode;

	Condition.nPlayerMinLevel = ReadIntAttr(node, "PlayerMinLevel", -1);
	Condition.nPlayerMaxLevel = ReadIntAttr(node, "PlayerMaxLevel", -1);
	Condition.nPlayerMinReset = ReadIntAttr(node, "PlayerMinReset", -1);
	Condition.nPlayerMaxReset = ReadIntAttr(node, "PlayerMaxReset", -1);
	Condition.nMonsterMinLevel = bMonster ? ReadIntAttr(node, "MonsterMinLevel", -1) : -1;
	Condition.nMonsterMaxLevel = bMonster ? ReadIntAttr(node, "MonsterMaxLevel", -1) : -1;
}

// Exc: -1 / -2 / -3;X / -10 / X;X;X
void ItemDropControl::ReadExcOption(const char* szExc, _tagItemDropExcOption& Excellent)
{
	Excellent = _tagItemDropExcOption();

	if (szExc == NULL || szExc[0] == 0)
	{
		return;
	}

	int iValues[ITEMDROP_MAX_EXC_OPTIONS + 1];
	int iCount = 0;
	char szTemp[128];
	strncpy(szTemp, szExc, sizeof(szTemp) - 1);
	szTemp[sizeof(szTemp) - 1] = 0;

	for (char* tok = strtok(szTemp, ";"); tok != NULL && iCount < ITEMDROP_MAX_EXC_OPTIONS + 1; tok = strtok(NULL, ";"))
	{
		iValues[iCount++] = atoi(tok);
	}

	if (iCount == 0 || iValues[0] == -1)
	{
		Excellent.nMode = ITEMDROP_EXC_NONE;
	}
	else if (iValues[0] == -2 || iValues[0] == -10)
	{
		Excellent.nMode = iValues[0];
	}
	else if (iValues[0] == -3)
	{
		Excellent.nMode = ITEMDROP_EXC_RANDOM_COUNT;
		Excellent.nCount = iCount > 1 ? iValues[1] : 1;
	}
	else
	{
		Excellent.nMode = ITEMDROP_EXC_DEFINED;
		Excellent.nCount = min(iCount, ITEMDROP_MAX_EXC_OPTIONS);

		for (int i = 0; i < Excellent.nCount; i++)
		{
			Excellent.nOptionID[i] = iValues[i];
		}
	}
}

// dump 140440050
void ItemDropControl::Load_EachMobMapList(char* chFileName, char* chBagFolder)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(chFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemDropControl] Error loading %s file (%s)", chFileName, res.description());
		return;
	}

	this->m_vtEachMobDropMap.clear();
	this->m_vtEachMobDropList.clear();
	this->m_mapEachMobDropIndex.clear();

	pugi::xml_node main = file.child("EachMonsterMapList");

	for (pugi::xml_node map = main.child("Map"); map; map = map.next_sibling("Map"))
	{
		int iMapNumber = map.attribute("Number").as_int(-1);

		if (MAX_MAP_RANGE(iMapNumber) == FALSE)
		{
			g_Log.MsgBox("[ItemDropControl] %s: wrong map number %d", chFileName, iMapNumber);
			continue;
		}

		// dump 14043FF76 (sub_140440320): Load_ItemDropControl loads, per map 0..199, only the first list entry of that map
		bool bLoaded = false;

		for (size_t i = 0; i < this->m_vtEachMobDropMap.size(); i++)
		{
			if (this->m_vtEachMobDropMap[i] == iMapNumber)
			{
				bLoaded = true;
				break;
			}
		}

		if (bLoaded == true)
		{
			continue;
		}

		char szBag[MAX_PATH];
		sprintf(szBag, "%s%s", chBagFolder, map.attribute("FileName").as_string());

		this->m_vtEachMobDropMap.push_back(iMapNumber);
		this->Load_EachMobDropList(szBag, iMapNumber);
	}

	this->ApplyExcItemDropMultipler();

	g_Log.Add("[ItemDropControl] Load %s file OK (%d maps, %d items)", chFileName, this->m_vtEachMobDropMap.size(), this->m_vtEachMobDropList.size());
}

// not in the dump: ExcItemDropMultipler of ItemDropRateControl.ini raises the excellent entries of every monster of
// EachMonsterMapDrop, up to ExcItemDropMaxRate (n/1000000) for all the excellent entries of one monster. A monster that is
// already over it (bosses, 100 % excellent bags) keeps its rates. When the entries of the monster would pass ITEMDROP_MAX_RATE,
// the normal ones give the room, otherwise the last entries of the list could never drop
void ItemDropControl::ApplyExcItemDropMultipler()
{
	if (this->m_fExcItemDropMultipler <= 1.0f)
	{
		return;
	}

	int nMonsters = 0;

	for (std::map<DWORD, std::vector<size_t> >::iterator it = this->m_mapEachMobDropIndex.begin(); it != this->m_mapEachMobDropIndex.end(); ++it)
	{
		INT64 i64Exc = 0;
		INT64 i64Normal = 0;

		for (size_t n = 0; n < it->second.size(); n++)
		{
			const _tagEachMonsterDropItemList& Entry = this->m_vtEachMobDropList[it->second[n]];
			(Entry.Excellent.nMode != ITEMDROP_EXC_NONE ? i64Exc : i64Normal) += Entry.nProbability;
		}

		double dRate = this->m_fExcItemDropMultipler;

		if (i64Exc <= 0 || i64Exc >= this->m_nExcItemDropMaxRate)
		{
			continue;
		}

		if (i64Exc * dRate > this->m_nExcItemDropMaxRate)
		{
			dRate = (double)this->m_nExcItemDropMaxRate / i64Exc;
		}

		double dNormal = 1.0;
		double dRoom = ITEMDROP_MAX_RATE - i64Exc * dRate;

		if (i64Normal > dRoom)
		{
			dNormal = dRoom / i64Normal;
		}

		for (size_t n = 0; n < it->second.size(); n++)
		{
			_tagEachMonsterDropItemList& Entry = this->m_vtEachMobDropList[it->second[n]];
			Entry.nProbability = (int)(Entry.nProbability * (Entry.Excellent.nMode != ITEMDROP_EXC_NONE ? dRate : dNormal));
		}

		nMonsters++;
	}

	g_Log.Add("[ItemDropControl] ExcItemDropMultipler %.1f (max %d/%d): %d monsters", this->m_fExcItemDropMultipler, this->m_nExcItemDropMaxRate,
		ITEMDROP_MAX_RATE, nMonsters);
}

// dump 140441680
void ItemDropControl::Load_EachMobDropList(char* chFileName, int nMapNumber)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(chFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemDropControl] Error loading %s file (%s)", chFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("MonsterMapItemDrop");

	for (pugi::xml_node item = main.child("DropItem"); item; item = item.next_sibling("DropItem"))
	{
		_tagEachMonsterDropItemList temp;

		temp.nMapNumber = nMapNumber;
		temp.nMonsterIndex = item.attribute("MonsterID").as_int(-1);
		temp.nPentagramMainAttribute = item.attribute("MonsterElement").as_int(-1);
		this->ReadCondition(&item, temp.Condition, false);
		temp.nItemType = item.attribute("Cat").as_int(-1);
		temp.nItemIndex = item.attribute("Index").as_int(-1);
		temp.nMinLevel = item.attribute("MinLevel").as_int(0);
		temp.nMaxLevel = item.attribute("MaxLevel").as_int(0);
		temp.nDurability = item.attribute("Durability").as_int(0);
		temp.nSkill = item.attribute("Skill").as_int(0);
		temp.nLucky = item.attribute("Luck").as_int(0);
		temp.nAddOption = item.attribute("Option").as_int(0);
		this->ReadExcOption(item.attribute("Exc").as_string("-1"), temp.Excellent);
		temp.nPentaAttribute = item.attribute("Element").as_int(0);

		// dump 140441F1F..140441F76: elemental items (1405C3420) need -2..5 except 0 (error log, then -1), the other items get 0
		if (ItemDropIsElementalItem(ItemGetNumberMake(temp.nItemType, temp.nItemIndex)) == true)
		{
			if (temp.nPentaAttribute == 0 || temp.nPentaAttribute < -2 || temp.nPentaAttribute > 5)
			{
				temp.nPentaAttribute = -1;
				g_Log.AddC(TColor::Red, "[ERROR] Invalid Element configuration in %s, Item: %d,%d", chFileName, temp.nItemType, temp.nItemIndex);
			}
		}
		else
		{
			temp.nPentaAttribute = 0;
		}

		temp.nSocketMin = 0;
		temp.nSocketMax = 0;
		sscanf(item.attribute("SocketCount").as_string("0;0"), "%d;%d", &temp.nSocketMin, &temp.nSocketMax);

		// dump 140442017..140442055: socket necklaces (1406BE200) keep 3 slots at most; with Min >= 0 a negative Max takes Min,
		// otherwise Min is at most Max
		if (g_SocketOptionSystem.IsEnableSocketItem(ItemGetNumberMake(temp.nItemType, temp.nItemIndex)) == true &&
			g_SocketOptionSystem.GetSlotCount(ItemGetNumberMake(temp.nItemType, temp.nItemIndex)) == 3 && temp.nSocketMax > 3)
		{
			temp.nSocketMax = 3;
		}

		if (temp.nSocketMin >= 0)
		{
			if (temp.nSocketMax < 0)
			{
				temp.nSocketMax = temp.nSocketMin;
			}
			else if (temp.nSocketMin > temp.nSocketMax)
			{
				temp.nSocketMin = temp.nSocketMax;
			}
		}

		temp.nDuration = item.attribute("Duration").as_int(0);
		temp.nProbability = item.attribute("Rate").as_int(0);

		if (ItemGetNumberMake(temp.nItemType, temp.nItemIndex) == -1)
		{
			g_Log.MsgBox("[ERROR] in '%s' Wrong Item Index Found Type:%d, Index:%d", chFileName, temp.nItemType, temp.nItemIndex);
			continue;
		}

		this->m_mapEachMobDropIndex[((DWORD)nMapNumber << 16) | (WORD)temp.nMonsterIndex].push_back(this->m_vtEachMobDropList.size());
		this->m_vtEachMobDropList.push_back(temp);
	}

	g_Log.Add("[ItemDropControl] Load %s file OK", chFileName);	// dump 14044224A
}

// dump 140440770
void ItemDropControl::Load_AllMobDropList(char* chFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(chFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemDropControl] Error loading %s file (%s)", chFileName, res.description());
		return;
	}

	this->m_vtAllMobDropList.clear();

	pugi::xml_node main = file.child("AllMonsterItemDrop");

	for (pugi::xml_node item = main.child("DropItem"); item; item = item.next_sibling("DropItem"))
	{
		_tagAllMobDropItemList temp;

		this->ReadCondition(&item, temp.Condition, true);
		temp.nItemType = item.attribute("Cat").as_int(0);
		temp.nItemIndex = item.attribute("Index").as_int(0);
		temp.nMinLevel = item.attribute("MinLevel").as_int(0);
		temp.nMaxLevel = item.attribute("MaxLevel").as_int(0);
		temp.nDurability = item.attribute("Durability").as_int(0);
		temp.nElement = item.attribute("Element").as_int(0);
		temp.nDuration = item.attribute("Duration").as_int(0);
		temp.nProbability = item.attribute("Rate").as_int(0);

		int iItemNumber = ItemGetNumberMake(temp.nItemType, temp.nItemIndex);

		if (iItemNumber == -1)
		{
			g_Log.MsgBox("[ERROR] in '%s' Wrong Item Index Found Type:%d, Index:%d", chFileName, temp.nItemType, temp.nItemIndex);
			continue;
		}

		// dump 140440770 -> 1405C3420: the element only applies to the elemental items (pentagrams, errtels, mastery errtels,
		// mithril), otherwise it is forced to 0
		if (ItemDropIsElementalItem(iItemNumber) == false)
		{
			temp.nElement = 0;
		}
		else if (temp.nElement == 0 || temp.nElement < -2 || temp.nElement > 5)
		{
			g_Log.AddC(TColor::Red, "[ERROR] Invalid Element configuration in %s, Item: %d,%d", chFileName, temp.nItemType, temp.nItemIndex);
			temp.nElement = -1;
		}

		this->m_vtAllMobDropList.push_back(temp);
	}

	g_Log.Add("[ItemDropControl] Load %s file OK (%d items)", chFileName, this->m_vtAllMobDropList.size());
}

// dump 140440350
void ItemDropControl::Load_EventDropList(char* chFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(chFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemDropControl] Error loading %s file (%s)", chFileName, res.description());
		return;
	}

	this->m_vtEventDropList.clear();

	pugi::xml_node main = file.child("EventItemDrop");

	for (pugi::xml_node item = main.child("DropItem"); item; item = item.next_sibling("DropItem"))
	{
		_tagEventDropItemList temp;

		temp.nEventTypeIndex = item.attribute("EventType").as_int(-1);
		temp.nMonsterIndex = item.attribute("MonsterID").as_int(-1);
		this->ReadCondition(&item, temp.Condition, true);
		temp.nItemType = item.attribute("Cat").as_int(0);
		temp.nItemIndex = item.attribute("Index").as_int(0);
		temp.nMinLevel = item.attribute("MinLevel").as_int(0);
		temp.nMaxLevel = item.attribute("MaxLevel").as_int(0);
		temp.nDurability = item.attribute("Durability").as_int(0);
		temp.nProbability = item.attribute("Rate").as_int(0);

		if (ItemGetNumberMake(temp.nItemType, temp.nItemIndex) == -1)
		{
			g_Log.MsgBox("[ERROR] in '%s' Wrong Item Index Found Type:%d, Index:%d", chFileName, temp.nItemType, temp.nItemIndex);
			continue;
		}

		this->m_vtEventDropList.push_back(temp);
	}

	g_Log.Add("[ItemDropControl] Load %s file OK (%d items)", chFileName, this->m_vtEventDropList.size());
}

// dump 140440BF0
void ItemDropControl::Load_SetDropList(char* chFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(chFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemDropControl] Error loading %s file (%s)", chFileName, res.description());
		return;
	}

	this->m_vtSetDropList.clear();

	pugi::xml_node main = file.child("SetItemDrop");

	for (pugi::xml_node map = main.child("Map"); map; map = map.next_sibling("Map"))
	{
		int iMapNumber = map.attribute("Number").as_int(-1);
		int iDropFlag = map.attribute("DropFlag").as_int(ITEMDROP_SETFLAG_NORMAL);

		for (pugi::xml_node item = map.child("DropItem"); item; item = item.next_sibling("DropItem"))
		{
			_tagSetDropItemList temp;

			temp.nMapNumber = iMapNumber;
			temp.nDropFlag = iDropFlag;
			this->ReadCondition(&item, temp.Condition, true);
			temp.nItemType = item.attribute("Cat").as_int(0);
			temp.nItemIndex = item.attribute("Index").as_int(0);
			temp.nMinItemLevel = item.attribute("MinLevel").as_int(0);
			temp.nMaxItemLevel = item.attribute("MaxLevel").as_int(0);
			temp.nSkill = item.attribute("Skill").as_int(0);
			temp.nLucky = item.attribute("Luck").as_int(0);
			temp.nAddOption = item.attribute("Option").as_int(0);
			this->ReadExcOption(item.attribute("Exc").as_string("-1"), temp.Excellent);
			temp.nSetType = item.attribute("SetOption").as_int(1);
			temp.nDuration = item.attribute("Duration").as_int(0);
			temp.nProbability = item.attribute("Rate").as_int(0);

			if (ItemGetNumberMake(temp.nItemType, temp.nItemIndex) == -1)
			{
				g_Log.MsgBox("[ERROR] in '%s' Wrong Item Index Found Type:%d, Index:%d", chFileName, temp.nItemType, temp.nItemIndex);
				continue;
			}

			this->m_vtSetDropList.push_back(temp);
		}
	}

	g_Log.Add("[ItemDropControl] Load %s file OK (%d items)", chFileName, this->m_vtSetDropList.size());
}

// S22 IGC.GameServer_R_dump.exe sub_140442310 (MainItemDropControl 14042F934): any set drop entry of the map, whatever its DropFlag (SetItemDrop filters the flag)
bool ItemDropControl::Check_SetItemMap(int MapNumber)
{
	for (size_t i = 0; i < this->m_vtSetDropList.size(); i++)
	{
		if (this->m_vtSetDropList[i].nMapNumber == MapNumber)
		{
			return true;
		}
	}

	return false;
}

// dump: player level = Level + MasterLevel, resets from PlayerData; summons use their owner
void ItemDropControl::GetUserLevelReset(LPOBJ lpTargetObj, int& iLevel, int& iReset)
{
	iLevel = lpTargetObj->Level;
	iReset = 0;

	LPOBJ lpUser = lpTargetObj;

	if (lpTargetObj->Type == OBJ_MONSTER && lpTargetObj->m_RecallMon >= 0 && ObjectMaxRange(lpTargetObj->m_RecallMon))
	{
		lpUser = &gObj[lpTargetObj->m_RecallMon];
		iLevel = lpUser->Level;
	}

	if (lpUser->Type == OBJ_USER && lpUser->m_PlayerData != NULL)
	{
		iLevel += lpUser->m_PlayerData->MasterLevel;
		iReset = lpUser->m_PlayerData->m_iResets;
	}
}

bool ItemDropControl::CheckCondition(const _tagItemDropCondition& Condition, LPOBJ lpObj, LPOBJ lpTargetObj)
{
	int iLevel, iReset;
	this->GetUserLevelReset(lpTargetObj, iLevel, iReset);

	if (Condition.nMonsterMinLevel != -1 && lpObj->Level < Condition.nMonsterMinLevel) return false;
	if (Condition.nMonsterMaxLevel != -1 && lpObj->Level > Condition.nMonsterMaxLevel) return false;
	if (Condition.nPlayerMinLevel != -1 && iLevel < Condition.nPlayerMinLevel) return false;
	if (Condition.nPlayerMaxLevel != -1 && iLevel > Condition.nPlayerMaxLevel) return false;
	if (Condition.nPlayerMinReset != -1 && iReset < Condition.nPlayerMinReset) return false;
	if (Condition.nPlayerMaxReset != -1 && iReset > Condition.nPlayerMaxReset) return false;

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_14042F2C0 (14042F66F..14042F750): drop bonus percent of the top hitter, added on top of 100.
// The buff value (effect 7) plus (int)(Gens battle zone + map + bonus event + VIP of the class tier (1404B6790 type 0: majestic /
// master / normal)), then the extended option 51 for a player. The 9.5 SetOpImproveItemDropRate is not in the dump (nothing sets it).
// Local guard: only players have m_PlayerData for the VIP / extended option readers
int ItemDropControl::GetItemDropBonusRate(LPOBJ lpTargetObj, LPOBJ lpObj)
{
	if (lpTargetObj->Type != OBJ_USER)
	{
		return 0;
	}

	int iBuffBonus = gObjGetTotalValueOfEffect(lpTargetObj, EFFECTTYPE_ITEMDROPRATE);
	int iBonus = g_GensSystem.GetBattleZoneDropBonus(lpTargetObj) + g_MapAttr.GetItemDropBonus(lpTargetObj->MapNumber) + g_BonusEvent.GetAddDrop();

	iBonus += g_VipSystem.GetDropBonus(lpTargetObj);
	iBonus = g_ExtendedOptionSystem.GetDropBonus(lpTargetObj, iBonus);	// 14042F72C: extended option 51

	return iBuffBonus + iBonus;
}

int ItemDropControl::MakeItemLevel(int nMinLevel, int nMaxLevel)
{
	if (nMaxLevel <= 0)
	{
		return 0;
	}

	if (nMaxLevel <= nMinLevel)
	{
		return nMinLevel;
	}

	return nMinLevel + rand() % (nMaxLevel - nMinLevel + 1);
}

// Option: -1 random, -2 official (max +12), 0 none, 1..7 exact (OptionDropMode 1: up to)
int ItemDropControl::MakeAddOption(int nAddOption)
{
	if (nAddOption == -1)
	{
		return rand() % (g_ConfigRead.data.common.Is28Opt == true ? 8 : 5);
	}

	if (nAddOption == -2)
	{
		int option3rand = rand() % 100;

		switch (rand() % 3)
		{
			case 0: if (option3rand < 4) return 3; break;
			case 1: if (option3rand < 8) return 2; break;
			case 2: if (option3rand < 12) return 1; break;
		}

		return 0;
	}

	if (nAddOption <= 0)
	{
		return 0;
	}

	if (this->m_nOptionDropMode == 1)
	{
		return rand() % (nAddOption + 1);
	}

	return nAddOption;
}

// dump 1404E1890: numbers 0..5 to the m_NewOption bits, 6.. to lpSocketOption[0..2] (NULL: not drawn); the wings (KindA 6)
// draw the Wings options of their KindA / KindB (1404DFF40 by OptionDropRate Wing, 1404E0300 for a count)
BYTE ItemDropControl::MakeExcOption(const _tagItemDropExcOption& Excellent, int iItemType, BYTE* lpSocketOption)
{
	BYTE btExcOption = 0;
	BYTE btSocket[MAX_SOCKET_OPTION] = { 0xFE, 0xFE, 0xFE, 0xFF, 0xFF };
	bool bWing = g_ItemOptionTypeMng.IsWingExcOptionItem(iItemType);

	if (lpSocketOption == NULL)
	{
		lpSocketOption = btSocket;
	}

	// dump 1404E18B4..1404E18D6: the socket items (ItemList Type 2) get no excellent option, except the pendants (KindA 2, the
	// socket necklaces 20,39..42); shared by every caller of 1404E1890 (drops, bags, shops, Ruud store, starter inventory...)
	if (GetItemGroup(iItemType) == ITEMTYPE_SOCKET && GetItemKindA(iItemType) != ITEM_KIND_A_PENDANT)
	{
		return 0;
	}

	switch (Excellent.nMode)
	{
		case ITEMDROP_EXC_NONE:
			return 0;
		case ITEMDROP_EXC_RANDOM:
		case ITEMDROP_EXC_MASTERY:	// fallback when the item has no MasteryWeaponExcellentOption.xml set
			if (bWing == true)
			{
				btExcOption = g_ItemOptionTypeMng.MakeRandomWingExcOption(iItemType, lpSocketOption);
				break;
			}

			g_ItemOptionTypeMng.MakeRandomExcOption(iItemType, btExcOption, lpSocketOption);
			break;
		case ITEMDROP_EXC_RANDOM_COUNT:
			if (bWing == true)
			{
				g_ItemOptionTypeMng.MakeWingExcOptionCount(iItemType, Excellent.nCount, btExcOption, lpSocketOption);
				break;
			}

			g_ItemOptionTypeMng.MakeExcOptionCount(iItemType, Excellent.nCount, btExcOption, lpSocketOption);
			break;
		case ITEMDROP_EXC_DEFINED:
			for (int i = 0; i < Excellent.nCount; i++)
			{
				COMMON_EXT_OPTION_TYPE* lpOption = g_ItemOptionTypeMng.GetCommonExcOption(Excellent.nOptionID[i]);

				if (lpOption != NULL && g_ItemOptionTypeMng.IsExcOptionKind(lpOption, iItemType) == true)
				{
					g_ItemOptionTypeMng.AddExcOption(iItemType, btExcOption, lpSocketOption, lpOption->OptionNumber);
				}
			}
			break;
	}

	return btExcOption;
}

BYTE ItemDropControl::MakeBagExcOption(const int* lpExcTokens, int iTokenCount, int iItemType, int& Option1, int& Option2, BYTE* lpSocketOption)
{
	_tagItemDropExcOption Excellent;

	if (iTokenCount <= 0 || lpExcTokens[0] == -1)
	{
		return 0;
	}

	if (g_WingGradedOption.IsGradedWing(iItemType) == true || g_EarringAttribute.IsEarring(iItemType) == true || g_ItemOptionTypeMng.GetGuardianNumber(iItemType) != -1 ||
		g_LegendaryItem.IsLegendaryWeapon(iItemType) == true || g_ArtifactSystem.IsArtifactItem(iItemType) == true || g_WingCoreSystem.IsWingCoreItem(iItemType) == true)
	{
		return 0;	// the tokens are the grade / earring / legendary weapon options (MakeBagSpecialOption), artifacts and wing cores roll their own
	}

	if (lpExcTokens[0] == ITEMDROP_EXC_MASTERY)
	{
		BYTE NOption = 0;

		if (this->DrawMasteryExcOption(iItemType, NOption, Option1, Option2, lpSocketOption) == true)
		{
			return NOption;
		}

		Excellent.nMode = ITEMDROP_EXC_MASTERY;
	}
	else if (lpExcTokens[0] == ITEMDROP_EXC_RANDOM)
	{
		Excellent.nMode = ITEMDROP_EXC_RANDOM;
	}
	else if (lpExcTokens[0] == ITEMDROP_EXC_RANDOM_COUNT)
	{
		Excellent.nMode = ITEMDROP_EXC_RANDOM_COUNT;
		Excellent.nCount = (iTokenCount > 1 && lpExcTokens[1] > 0) ? lpExcTokens[1] : 1;
	}
	else
	{
		Excellent.nMode = ITEMDROP_EXC_DEFINED;

		for (int i = 0; i < iTokenCount && i < ITEMDROP_MAX_EXC_OPTIONS; i++)
		{
			if (lpExcTokens[i] >= 0)
			{
				Excellent.nOptionID[Excellent.nCount++] = lpExcTokens[i];
			}
		}
	}

	return this->MakeExcOption(Excellent, iItemType, lpSocketOption);
}

// Exc tokens of the special items, as CShop::InsertItem (dump 140638880), CRuudStore (140541290), StarterInventory (140498D20) and
// the lottery items (14030F530): earrings (1403D4770: -2 / -3;X), 4th / 5th wings (1404BD740: -2 / -3;X / ID;LV pairs),
// guardians (1404E29D0), artifacts (1402A29B0) and legendary weapons (1400B37E0). The 4th / 5th wings and artifacts get the bonus
// byte 0xFF, the 5th wings come with the core slot empty (socket 0 = 0xFE, options in btExtOption). btExtOption / btBonusOption
// may be NULL. False when the item is none of them.
bool ItemDropControl::MakeBagSpecialOption(const int* lpExcTokens, int iTokenCount, int iItemType, BYTE* btSocketOption, BYTE* btExtOption, BYTE* btBonusOption)
{
	BYTE btExt[MAX_ITEM_EXTOPTION];
	BYTE btBonus = 0xFF;

	if (btSocketOption == NULL || IsItem(iItemType) == FALSE)
	{
		return false;
	}

	if (btExtOption == NULL)
	{
		memset(btExt, 0xFF, sizeof(btExt));
		btExtOption = btExt;
	}

	if (btBonusOption == NULL)
	{
		btBonusOption = &btBonus;
	}

	bool bNone = (iTokenCount <= 0 || lpExcTokens[0] == -1);

	if (g_EarringAttribute.IsEarring(iItemType) == true)
	{
		if (bNone == false && lpExcTokens[0] == ITEMDROP_EXC_RANDOM)
		{
			g_EarringAttribute.MakeRandomOptions(iItemType, btSocketOption);
		}
		else if (bNone == false && lpExcTokens[0] == ITEMDROP_EXC_RANDOM_COUNT)
		{
			g_EarringAttribute.MakeOptions(iItemType, btSocketOption, (iTokenCount > 1 && lpExcTokens[1] > 0) ? lpExcTokens[1] : 1, false);
		}

		return true;
	}

	if (g_WingGradedOption.IsGradedWing(iItemType) == true)
	{
		BYTE btSpec[8];

		memset(btSpec, 0xFF, sizeof(btSpec));

		for (int i = 0; i < 8 && i < iTokenCount && bNone == false; i++)
		{
			btSpec[i] = (BYTE)lpExcTokens[i];	// -2 -> 0xFE, -3 -> 0xFD
		}

		if (g_WingCoreSystem.IsCoreWing(iItemType) == true)	// dump 1404B7D20 / 1404B7FA0
		{
			memset(btSocketOption, 0xFF, 5);
		}

		g_WingGradedOption.ApplyScriptOptions(iItemType, btSpec, btSocketOption, btExtOption);

		if (g_WingCoreSystem.IsCoreWing(iItemType) == true)
		{
			btSocketOption[0] = 0xFE;
		}

		*btBonusOption = 0xFF;
		return true;
	}

	if (g_ItemOptionTypeMng.GetGuardianNumber(iItemType) != -1)
	{
		if (bNone == false)
		{
			this->MakeBagGuardianOption(lpExcTokens, iTokenCount, iItemType, btSocketOption);
		}

		return true;
	}

	if (g_ArtifactSystem.IsArtifactItem(iItemType) == true)
	{
		*btBonusOption = 0xFF;
		g_ArtifactSystem.MakeScriptOption(iItemType, lpExcTokens, iTokenCount, btSocketOption, *btBonusOption);
		return true;
	}

	if (g_LegendaryItem.IsLegendaryWeapon(iItemType) == true)	// dump 1400B37E0
	{
		if (bNone == false)
		{
			g_LegendaryItem.MakeWeaponOption(iItemType, lpExcTokens, iTokenCount, btSocketOption);
		}

		return true;
	}

	return false;
}

// dump 1404E29D0: guardians, -2;X random count (X elite 0/1), -3;X;Y X options (Y elite), else X;X;X;X;Y option numbers and elite set
void ItemDropControl::MakeBagGuardianOption(const int* lpExcTokens, int iTokenCount, int iItemType, BYTE* btSocketOption)
{
	if (lpExcTokens[0] == ITEMDROP_EXC_RANDOM)
	{
		g_ItemOptionTypeMng.MakeGuardianOption(iItemType, btSocketOption, 0, (iTokenCount > 1 && lpExcTokens[1] > 0) ? 1 : 0);
		return;
	}

	if (lpExcTokens[0] == ITEMDROP_EXC_RANDOM_COUNT)
	{
		g_ItemOptionTypeMng.MakeGuardianOption(iItemType, btSocketOption, (iTokenCount > 1) ? lpExcTokens[1] : 0, (iTokenCount > 2 && lpExcTokens[2] > 0) ? 1 : 0);
		return;
	}

	int iNumber = g_ItemOptionTypeMng.GetGuardianNumber(iItemType);

	memset(btSocketOption, 0xFF, 5);

	for (int i = 0; i < MAX_GUARDIAN_OPTION && i < iTokenCount; i++)
	{
		if (lpExcTokens[i] >= 0 && g_ItemOptionTypeMng.GetGuardianOption(iNumber, lpExcTokens[i]) != NULL)
		{
			btSocketOption[i] = lpExcTokens[i];
		}
	}

	if (iTokenCount > 4 && lpExcTokens[4] >= 0 && g_ItemOptionTypeMng.GetGuardianEliteOption(iNumber, lpExcTokens[4]) != NULL)
	{
		btSocketOption[4] = lpExcTokens[4] & 0x0F;
	}
}

// Element: 0 none, 1..5, -1 PentagramItemDropRate.xml, -2 random 1..5
int ItemDropControl::MakeElement(int nElement, int iItemType)
{
	if (g_PentagramSystem.IsKindPentagram(iItemType) == false && g_PentagramSystem.IsPentagramJewel(iItemType) == false)
	{
		return 0;
	}

	if (nElement >= 1 && nElement <= 5)
	{
		return nElement;
	}

	if (nElement == -1)
	{
		return g_PentagramSystem.GetServerDropElement();	// PentagramItemDropRate.xml ServerElementRate
	}

	return (rand() % 5) + 1;
}

bool ItemDropControl::MakeSocketOption(int iItemType, int nSocketMin, int nSocketMax, BYTE* btSocketOption, BYTE& btMainAttribute)
{
	for (int i = 0; i < 5; i++)
	{
		btSocketOption[i] = 0xFF;
	}

	if (g_PentagramSystem.IsKindPentagram(iItemType) == true)
	{
		BYTE btEnableSlot[5];
		g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iItemType);

		for (int i = 0; i < 5; i++)
		{
			btSocketOption[i] = (btEnableSlot[i] == TRUE) ? 0xFE : 0xFF;
		}

		return true;
	}

	// dump 14042E5D7 (AllMob), 14042EE7A (EachMob): an errtel with an element gets its rank 1 option in socket 0 (sub_1405BA6F0, 0
	// when nothing rolls), the other sockets empty. The dump only does it when the drop has an element (nElement != 0); MakeElement
	// gives pentagram items and errtels an element always, so every dropped errtel gets it. LimitDrop / RealmDrop (14009CA56 /
	// 140282A6F) return right after it without creating the item (14009CA6B -> 14009CC11), see CreateLimitDropItem.
	if (g_PentagramSystem.IsErrtel(iItemType) == true)
	{
		if (btMainAttribute != 0)
		{
			btSocketOption[0] = g_PentagramMixSystem.GetDropJewelOption(iItemType);
		}

		return true;
	}

	if (g_SocketOptionSystem.IsEnableSocketItem(iItemType) == false)
	{
		return false;
	}

	int iCount = 0;

	if (nSocketMax <= 0)
	{
		iCount = g_SocketOptionSystem.GetMakeSocketSlotCount(iItemType);
	}
	else
	{
		if (nSocketMin < 1) nSocketMin = 1;
		if (nSocketMax > 5) nSocketMax = 5;
		iCount = (nSocketMax > nSocketMin) ? nSocketMin + rand() % (nSocketMax - nSocketMin + 1) : nSocketMax;
	}

	for (int i = 0; i < iCount && i < 5; i++)
	{
		btSocketOption[i] = 0xFE;
	}

	return true;
}

// dump: Crywolf occupation penalty on jewels (ItemKindA 9)
bool ItemDropControl::IsCrywolfJewelPenalty(int iItemType)
{
	if (g_CrywolfSync.GetOccupationState() != 1 || g_CrywolfSync.GetApplyPenalty() != TRUE)
	{
		return false;
	}

	if (ItemAttribute[iItemType].ItemKindA != ITEM_KIND_A_JEWEL)
	{
		return false;
	}

	return (rand() % 100) > g_CrywolfSync.GetGemDropPenaltiyRate();
}

// S22 IGC.GameServer_R_dump.exe sub_14042F2C0: gObjMonster_MainItemDropControl (lpObj monster, lpTargetObj killer), from
// gObjMonsterStateProc (140428BB3) and TMonsterAI::ProcessStateMsg (140641F5E). The whole drop runs under m_csDrop. The golden
// monsters log their top hitter, then gObjMonster_NoDropControl (14042FBE0) and gObjMonster_EventItemBagDrop (1404301B0) end the
// drop when they return true; then Apple / Heart, the top hitter bonus on the rates and the draw 0..NoItemRate (LegendaryRand)
void ItemDropControl::MainItemDropControl(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_csDrop);

	int iMaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

	// dump 14042F2F8: the golden monsters (53, 54, 78..83, 151, 493..502) log their top hitter
	if (((lpObj->Class >= 493 && lpObj->Class <= 502) || lpObj->Class == 53 || lpObj->Class == 54 || (lpObj->Class >= 78 && lpObj->Class <= 83) ||
		lpObj->Class == 151) && ObjectMaxRange(iMaxHitUser) == true)
	{
		LPOBJ lpMaxHitObj = &gObj[iMaxHitUser];

		g_Log.Add("[GOLDENMONSTER_KILLLOG] MonsterIndex: %d, CharacterName: %s", lpObj->Class, lpMaxHitObj->Name);
	}

	// dump 14042F398 / 14042F3AB
	if (gObjMonster_NoDropControl(lpObj, lpTargetObj) == true || gObjMonster_EventItemBagDrop(lpObj, lpTargetObj) == true)
	{
		if (this->m_bDebugMode == true)
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] NoDropControl or EventItemBagDrop == true");
		}

		LeaveCriticalSection(&this->m_csDrop);
		return;
	}

	int nAllMonsterRate = this->Get_AllMonsterProbability();
	int nEachMonsterRate = this->Get_EachMonsterProbability();
	int nEvetnMatrlRate = this->Get_EventMaterialProbability();
	int nSetItemRate = this->Get_SetItemProbability();
	int nZenRatio = this->Get_ZenProbability();
	int nItemDropRatioMax = this->Get_MaxRatio_NoItems();
	BYTE btSocketOption[MAX_SOCKET_OPTION];

	memset(btSocketOption, 0xFF, sizeof(btSocketOption));	// the ItemCreateInit default of the Apple / Heart (14009AB90)

	// Apple for low level monsters (dump 14042F421: the level of lpTargetObj)
	if (lpTargetObj->Level <= this->m_nAppleDropMonsterMaxLevel && rand() % 10000 < this->m_nAppleDropRate)
	{
		if (this->m_bDebugMode == true)	// dump 14042F46C
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] Drop Apple from %d monster (LV:%d) (%d/%d/%d",
				lpTargetObj->Type, lpTargetObj->Level, lpTargetObj->MapNumber, lpTargetObj->X, lpTargetObj->Y);
		}

		ItemSerialCreateSend(lpObj->m_Index, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, ItemGetNumberMake(14, 0), 0, 1, 0, 0, 0, iMaxHitUser, 0, 0, 0, btSocketOption, 0);
	}

	// Heart +1 of the Heart event, HeartMaxDropCountPerDay for the whole server
	if (this->m_bHeartEvent == true && rand() % 10000 < this->m_nHeartDropRate && this->m_nHeartDropCount < this->m_nHeartMaxDropCountPerDay)
	{
		if (this->m_bDebugMode == true)
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] Drop Heart (%d today) from %d monster (LV:%d) (%d/%d/%d",
				this->m_nHeartDropCount, lpTargetObj->Type, lpTargetObj->Level, lpTargetObj->MapNumber, lpTargetObj->X, lpTargetObj->Y);	// dump 14042F575: the killer
		}

		this->m_nHeartDropCount++;
		ItemSerialCreateSend(lpObj->m_Index, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, ItemGetNumberMake(14, 12), 1, 0, 0, 0, 0, iMaxHitUser, 0, 0, 0, btSocketOption, 0);
	}

	int tempAllItemDropPer = nAllMonsterRate;
	int tempEachItemDropPer = nEachMonsterRate - nAllMonsterRate;
	int iItemDropBuffRate = 0;

	// dump 14042F63E: the bonus is the one of the top hitter, none on a Gens battle zone or the Vulcanus room
	if (iMaxHitUser >= 0 && g_GensSystem.IsMapBattleZone(lpObj->MapNumber) == FALSE && lpObj->MapNumber != MAP_INDEX_VULCANROOM)
	{
		LPOBJ lpMaxHitObj = &gObj[iMaxHitUser];

		iItemDropBuffRate = this->GetItemDropBonusRate(lpMaxHitObj, lpObj);

		if (iItemDropBuffRate > 0)
		{
			iItemDropBuffRate += 100;
			tempEachItemDropPer = tempEachItemDropPer * iItemDropBuffRate / 100;
			tempAllItemDropPer = nAllMonsterRate * iItemDropBuffRate / 100;
		}

		if (this->m_bDebugMode == true)	// dump 14042F79A
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] iItemDropBuffRate: %d, tempEachItemDropPer: %d, tempAllItemDropPer: %d",
				iItemDropBuffRate, tempEachItemDropPer, tempAllItemDropPer);
		}
	}

	if (tempAllItemDropPer != nAllMonsterRate)
	{
		int nEvetnMatrlValue = this->Get_EventMaterialProbability() - this->Get_EachMonsterProbability();
		int nSetItemValue = this->Get_SetItemProbability() - this->Get_EventMaterialProbability();
		int nZenValue = this->Get_ZenProbability() - this->Get_SetItemProbability();

		nAllMonsterRate = tempAllItemDropPer;
		nEachMonsterRate = tempAllItemDropPer + tempEachItemDropPer;
		nEvetnMatrlRate = nEachMonsterRate + nEvetnMatrlValue;
		nSetItemRate = nEvetnMatrlRate + nSetItemValue;
		nZenRatio = nSetItemRate + nZenValue;

		if (nZenRatio >= nItemDropRatioMax)
		{
			nItemDropRatioMax = nZenRatio;
		}

		if (this->m_bDebugMode == true)	// dump 14042F850
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] Rates Apply Bonus: nAllMonsterRate:%d nEachMonsterRate:%d nEventMatrlRate:%d nSetItemRate:%d nZenRatio:%d nItemDropRatioMax:%d",
				nAllMonsterRate, nEachMonsterRate, nEvetnMatrlRate, nSetItemRate, nZenRatio, nItemDropRatioMax);
		}
	}
	else if (this->m_bDebugMode == true)	// dump 14042F898
	{
		g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] Rates (no modify): nAllMonsterRate:%d nEachMonsterRate:%d nEventMatrlRate:%d nSetItemRate:%d nZenRatio:%d nItemDropRatioMax:%d",
			nAllMonsterRate, nEachMonsterRate, nEvetnMatrlRate, nSetItemRate, nZenRatio, nItemDropRatioMax);
	}

	bool bEventItemDrop = this->Get_CommonServerEvent();
	bool bSetItemDrop = false;

	if (lpObj->MapNumber == MAP_INDEX_ACHERON)	// dump 14042F903: the Arca Battle winner buff (187) on Acheron
	{
		bSetItemDrop = gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_EXP_REWARDS) == TRUE || this->Check_SetItemMap(lpObj->MapNumber);
	}
	else if (lpObj->MapNumber == MAP_INDEX_CASTLEHUNTZONE)
	{
		bSetItemDrop = true;
	}
	else
	{
		bSetItemDrop = this->Check_SetItemMap(lpObj->MapNumber);
	}

	if (this->m_bDebugMode == true)	// dump 14042F947
	{
		g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] SetItemDrop:%d", bSetItemDrop);
	}

	int nItemDropRatio = (int)(GetLargeRand() % (DWORD)(nItemDropRatioMax + 1));	// dump 14042F97F: LegendaryRand(0, nItemDropRatioMax)

	if (this->m_bDebugMode == true)
	{
		g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] RAND nItemDropRatio (0, %d) ===> %d", nItemDropRatioMax, nItemDropRatio);
	}

	// dump 14042F9BD: on the instance server the 4th quest maps drop nothing and the Labyrinth of Dimensions nothing below the set
	// item part
	if (g_ConfigRead.server.GetServerType() == SERVER_INSTANCE)
	{
		if (Is4thQuestInstanceMap(lpObj->MapNumber) == true)
		{
			if (this->m_bDebugMode == true)
			{
				g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] NO DROP -> 4thquest");
			}

			LeaveCriticalSection(&this->m_csDrop);
			return;
		}

		if (IsLabyrinthInstanceMap(lpObj->MapNumber) == true && nItemDropRatio < nSetItemRate)
		{
			if (this->m_bDebugMode == true)
			{
				g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] NO DROP -> labyrinth");
			}

			LeaveCriticalSection(&this->m_csDrop);
			return;
		}
	}

	bool bZenDrop = false;

	if (nItemDropRatio < nAllMonsterRate)
	{
		if (this->m_bDebugMode == true)
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] RUN DROP -> All");
		}

		this->AllMobItemDrop(lpObj, lpTargetObj, iItemDropBuffRate);
	}
	else if (nItemDropRatio < nEachMonsterRate)
	{
		if (this->m_bDebugMode == true)
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] RUN DROP -> Each");
		}

		this->EachMobItemDrop(lpObj, lpTargetObj, iItemDropBuffRate);
	}
	else if (nItemDropRatio < nEvetnMatrlRate && bEventItemDrop == true)
	{
		if (this->m_bDebugMode == true)
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] RUN DROP -> EventItem");
		}

		this->EventItemDrop(lpObj, lpTargetObj, iItemDropBuffRate);
	}
	else if (nItemDropRatio < nSetItemRate && bSetItemDrop == true)
	{
		if (this->m_bDebugMode == true)
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] RUN DROP -> SetItem");
		}

		this->SetItemDrop(lpObj, lpTargetObj, iItemDropBuffRate);
	}
	else if (nItemDropRatio < nZenRatio && g_MapAttr.IsZenDropEnabled(lpObj->MapNumber) == true)	// dump 14042FB1F
	{
		if (this->m_bDebugMode == true)
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] RUN DROP -> Zen");
		}

		this->MoneyZenDrop(lpObj, lpTargetObj);
		bZenDrop = true;
	}
	else if (this->m_bDebugMode == true)
	{
		g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker] NO DROP -> NoItem");
	}

	// not in the dump: ZenExtraDropRate n/10000 of ItemDropRateControl.ini, a second chance of zen for a kill that did not draw it.
	// A higher ZenDropRate would take its share from the items
	if (bZenDrop == false && rand() % 10000 < this->m_nZenExtraDropRate)
	{
		this->MoneyZenDrop(lpObj, lpTargetObj);
	}

	LeaveCriticalSection(&this->m_csDrop);
}

// S22 IGC.GameServer_R_dump.exe sub_14042E260: a roll 1..1000000 over the AllMobItem entries whose conditions pass; a jewel
// under the Crywolf penalty takes its probability back when the roll 1..100 is not below GemDropPenaltiyRate (the next entries
// can still drop); a durability 0 takes the item list durability; debug logs of ItemDropControl.xml DebugMode
void ItemDropControl::AllMobItemDrop(LPOBJ lpObj, LPOBJ lpTargetObj, int iItemDropBuffRate)
{
	int nItemRandomDropProbaility = 1 + GetLargeRand() % ITEMDROP_MAX_RATE;
	int nProbability = 0;
	const _tagAllMobDropItemList* lpDrop = NULL;

	if (this->m_bDebugMode)
	{
		g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker][All] nItemRandomDropProbability(0, 1000000) ===> %d", nItemRandomDropProbaility);
	}

	for (size_t i = 0; i < this->m_vtAllMobDropList.size(); i++)
	{
		const _tagAllMobDropItemList& temp = this->m_vtAllMobDropList[i];

		if (this->CheckCondition(temp.Condition, lpObj, lpTargetObj) == false)
		{
			continue;
		}

		if (this->m_bDebugMode)
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker][All] Item %d/%d passed conditions -> nProbability %d->%d (before/after)",
				temp.nItemType, temp.nItemIndex, nProbability, nProbability + temp.nProbability);
		}

		nProbability += temp.nProbability;

		if (g_CrywolfSync.GetOccupationState() == 1 && g_CrywolfSync.GetApplyPenalty() == TRUE &&
			GetItemKindA(ItemGetNumberMake(temp.nItemType, temp.nItemIndex)) == ITEM_KIND_A_JEWEL &&
			(int)(1 + GetLargeRand() % 100) >= g_CrywolfSync.GetGemDropPenaltiyRate())	// dump 14042E4A5..14042E4F1
		{
			nProbability -= temp.nProbability;
		}

		if (nItemRandomDropProbaility <= nProbability)
		{
			lpDrop = &temp;
			break;
		}
	}

	if (lpDrop == NULL)
	{
		return;
	}

	if (this->m_bDebugMode)
	{
		g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker][All] Item %d/%d selected to drop (end loop) -> nProbability %d",
			lpDrop->nItemType, lpDrop->nItemIndex, nProbability);
	}

	int type = ItemGetNumberMake(lpDrop->nItemType, lpDrop->nItemIndex);

	if (type == -1)
	{
		return;
	}

	int level = this->MakeItemLevel(lpDrop->nMinLevel, lpDrop->nMaxLevel);
	int dur = (lpDrop->nDurability != 0) ? lpDrop->nDurability : ItemAttribute[type].Durability;	// dump 14042E637
	int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
	BYTE btSocketOption[5];
	BYTE btMainAttribute = this->MakeElement(lpDrop->nElement, type);
	this->MakeSocketOption(type, 0, 0, btSocketOption, btMainAttribute);

	ItemSerialCreateSend(lpObj->m_Index, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, type, level, dur, 0, 0, 0, MaxHitUser, 0, 0, lpDrop->nDuration, btSocketOption, btMainAttribute);

	g_Log.Add("Monster Item Drop [All] Acc[%s],Name[%s],mapnumber[%d],monster[%d],ItemName[%s],itemlevel[%d],buff[%d],attr[%d]",
		lpTargetObj->AccountID, lpTargetObj->Name, lpObj->MapNumber, lpObj->Class, ItemAttribute[type].Name, level, iItemDropBuffRate, btMainAttribute);
}

// S22 IGC.GameServer_R_dump.exe sub_14042E750: ItemDropControl::EachMobItemDrop (lpObj monster, lpTargetObj killer). A roll 1..1000000
// over the entries of the monster on its map whose conditions pass; the excellent options are drawn first into an empty socket
// buffer (MakeExcOption 1404E1890) and give the excellent flag, which picks the luck / skill rates (ExcItem* / Item*) and the
// draws of the official option (-2: excellent items, rings and pendants). Excellent items always get the skill (14042EF88).
// Elemental entries (Element != 0) drop with their element and slots only (no skill, luck, option or excellent, durability by
// ItemCreate, 14042ED0E..14042EF83). SocketCount Min > 0 and Max <= 5 opens Min..Max slots; an item that is not a socket necklace
// (20,39..42, 1406BE1D0) then loses its excellent options (14042F099). No Crywolf jewel penalty here (only AllMobItemDrop has it)
void ItemDropControl::EachMobItemDrop(LPOBJ lpObj, LPOBJ lpTargetObj, int iItemDropBuffRate)
{
	int nItemRandomDropProbaility = 1 + GetLargeRand() % ITEMDROP_MAX_RATE;	// 14042E85B: LegendaryRand(1, 1000000)
	int nProbability = 0;
	const _tagEachMonsterDropItemList* lpDrop = NULL;

	if (this->m_bDebugMode == true)
	{
		g_Log.AddC(TColor::LightGreen, "[ItemDropControl][Bug Tracker][Each] nItemRandomDropProbability(0, 1000000) ===> %d", nItemRandomDropProbaility);
	}

	if (lpObj->MapNumber != lpTargetObj->MapNumber)
	{
		return;
	}

	std::map<DWORD, std::vector<size_t> >::iterator itIndex = this->m_mapEachMobDropIndex.find(((DWORD)lpObj->MapNumber << 16) | (WORD)lpObj->Class);

	if (itIndex == this->m_mapEachMobDropIndex.end())
	{
		return;
	}

	for (size_t n = 0; n < itIndex->second.size(); n++)
	{
		const _tagEachMonsterDropItemList& temp = this->m_vtEachMobDropList[itIndex->second[n]];

		if (temp.nMapNumber != lpObj->MapNumber || temp.nMapNumber != lpTargetObj->MapNumber || temp.nMonsterIndex != lpObj->Class)
		{
			continue;
		}

		if (temp.nPentagramMainAttribute != -1 && temp.nPentagramMainAttribute != lpObj->m_iPentagramMainAttribute)
		{
			continue;
		}

		if (this->CheckCondition(temp.Condition, lpObj, lpTargetObj) == false)
		{
			continue;
		}

		if (this->m_bDebugMode == true)
		{
			g_Log.AddC(TColor::LightGreen, "[ItemDropControl][Bug Tracker][Each] Item %d/%d passed conditions -> nProbability %d->%d (before/after)",
				temp.nItemType, temp.nItemIndex, nProbability, nProbability + temp.nProbability);
		}

		nProbability += temp.nProbability;

		if (nItemRandomDropProbaility <= nProbability)
		{
			lpDrop = &temp;
			break;
		}
	}

	if (lpDrop == NULL)
	{
		return;
	}

	if (this->m_bDebugMode == true)
	{
		g_Log.AddC(TColor::LightGreen, "[ItemDropControl][Bug Tracker][Each] Item %d/%d selected to drop (end loop) -> nProbability %d",
			lpDrop->nItemType, lpDrop->nItemIndex, nProbability);
	}

	int type = ItemGetNumberMake(lpDrop->nItemType, lpDrop->nItemIndex);

	if (type == -1)
	{
		g_Log.Add("[EachMobItemDrop] No Item %d,%d", lpDrop->nItemType, lpDrop->nItemIndex);
		return;
	}

	int level = this->MakeItemLevel(lpDrop->nMinLevel, lpDrop->nMaxLevel);
	BYTE NOption = 0;
	int iMasterySkill = 0;
	int iMasteryLuck = 0;
	BYTE btSocketOption[MAX_SOCKET_OPTION];
	BYTE btEmptySocket[MAX_SOCKET_OPTION];

	memset(btSocketOption, 0xFF, sizeof(btSocketOption));
	memset(btEmptySocket, 0xFF, sizeof(btEmptySocket));

	// 14042EB6B: Exc -10 draws a MasteryWeaponExcellentOption.xml set, which also gives the skill / luck
	if (lpDrop->Excellent.nMode != ITEMDROP_EXC_MASTERY || this->DrawMasteryExcOption(type, NOption, iMasterySkill, iMasteryLuck, btSocketOption) == false)
	{
		NOption = this->MakeExcOption(lpDrop->Excellent, type, btSocketOption);
	}

	// 1404E1A0A: excellent when an option bit is set or, out of the socket items, an option went to the first three slots
	bool bExcellent = NOption != 0 || (GetItemGroup(type) != ITEMTYPE_SOCKET && (btSocketOption[0] != 0xFF || btSocketOption[1] != 0xFF || btSocketOption[2] != 0xFF));
	int iLuckRate = this->m_nItemLuckRate;
	int iSkillRate = this->m_nItemSkillRate;
	int iOptionRand = 0;
	int iOptionSelect = 0xFF;

	if (bExcellent == true)	// 14042EB7B
	{
		iLuckRate = this->m_nExcItemLuckRate;
		iSkillRate = this->m_nExcItemSkillRate;
		iOptionRand = rand() % 100;
		iOptionSelect = rand() % 3;
	}
	else	// 14042EBDA: the official option of a normal item only for pendants and rings
	{
		if (ItemAttribute[type].ItemKindA == ITEM_KIND_A_PENDANT || ItemAttribute[type].ItemKindA == ITEM_KIND_A_RING)
		{
			iOptionRand = rand() % 100;
			iOptionSelect = rand() % 3;
		}

		NOption = 0;
	}

	int iSkill = lpDrop->nSkill;
	int iLuck = lpDrop->nLucky;

	if (iSkill == -1 && rand() % 100 < iSkillRate)
	{
		iSkill = 1;
	}

	if (iLuck == -1 && rand() % 100 < iLuckRate)
	{
		iLuck = 1;
	}

	int iDurability = ItemGetDurability(type, level, bExcellent == true ? 1 : 0, 0);	// 14042ECEC

	if (lpDrop->nDurability > 0)
	{
		iDurability = lpDrop->nDurability;
	}

	if (lpDrop->nPentaAttribute != 0)	// 14042ED0E: elemental item
	{
		int iElement = lpDrop->nPentaAttribute;

		if (iElement == -2)
		{
			iElement = 1 + GetLargeRand() % 5;	// 14042ED36: LegendaryRand(1, 5)
		}
		else if (iElement == -1)
		{
			iElement = g_PentagramSystem.GetServerDropElement();	// 14042ED45
		}

		if (g_PentagramSystem.IsKindPentagram(type) == true)	// 14042ED52
		{
			if (lpDrop->nSocketMin > 0 && lpDrop->nSocketMax <= 5)
			{
				int iCount = (lpDrop->nSocketMax - lpDrop->nSocketMin + 1 > 0) ? lpDrop->nSocketMin + GetLargeRand() % (lpDrop->nSocketMax - lpDrop->nSocketMin + 1) : lpDrop->nSocketMin;

				for (int i = 0; i < MAX_SOCKET_OPTION; i++)
				{
					btSocketOption[i] = (i < iCount) ? 0xFE : 0xFF;
				}
			}
			else if (lpDrop->nSocketMin == 0 || lpDrop->nSocketMin == -2)	// 14042EDEF: the PentagramOption rates (1405BE340)
			{
				BYTE btEnableSlot[MAX_SOCKET_OPTION] = { 0, 0, 0, 0, 0 };

				g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, type);

				for (int i = 0; i < MAX_SOCKET_OPTION; i++)
				{
					btSocketOption[i] = (btEnableSlot[i] == 1) ? 0xFE : 0xFF;
				}
			}
		}
		else if (g_PentagramSystem.IsErrtel(type) == true)	// 14042EE7A: the rank 1 option of the errtel
		{
			memset(btSocketOption, 0xFF, sizeof(btSocketOption));
			btSocketOption[0] = g_PentagramMixSystem.GetDropJewelOption(type);
		}

		int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

		ItemSerialCreateSend(lpObj->m_Index, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, type, level, 0, 0, 0, 0, MaxHitUser, 0, 0, lpDrop->nDuration, btSocketOption, iElement);

		g_Log.Add("Monster Item Drop [Each_Attribute] UserAcc[%s] UserName[%s] map[%d] MobClass[%d] ItemName[%s] itemlevel[%d] op1[%d] op2[%d] op3[%d] buff[%d] Attr[%d]",
			lpTargetObj->AccountID, lpTargetObj->Name, lpObj->MapNumber, lpObj->Class, ItemAttribute[type].Name, level, 0, 0, 0, iItemDropBuffRate, iElement);
		return;
	}

	int Option1 = (iSkill == 1 || bExcellent == true || iMasterySkill == 1) ? 1 : 0;	// 14042EF88
	int Option2 = (iLuck == 1 || iMasteryLuck == 1) ? 1 : 0;
	int Option3 = 0;

	if (lpDrop->nAddOption == -1)	// 14042EFCE
	{
		Option3 = rand() % (g_ConfigRead.data.common.Is28Opt == true ? 8 : 5);
	}
	else if (lpDrop->nAddOption == -2)	// 14042EFFC
	{
		if (iOptionSelect == 0 && iOptionRand < 4)
		{
			Option3 = 3;
		}
		else if (iOptionSelect == 1 && iOptionRand < 8)
		{
			Option3 = 2;
		}
		else if (iOptionSelect == 2 && iOptionRand < 12)
		{
			Option3 = 1;
		}
	}
	else if (lpDrop->nAddOption >= 0 && lpDrop->nAddOption <= 7)	// 14042F04B: above 7 none
	{
		Option3 = (this->m_nOptionDropMode != 0) ? (int)(GetLargeRand() % (DWORD)(lpDrop->nAddOption + 1)) : lpDrop->nAddOption;
	}

	bool bSocket = false;

	if (lpDrop->nSocketMin > 0 && lpDrop->nSocketMax <= 5)	// 14042F074
	{
		if (g_SocketOptionSystem.IsEnableSocketItem(type) == false || g_SocketOptionSystem.GetSlotCount(type) >= MAX_SOCKET_OPTION)	// 1406BE1D0
		{
			NOption = 0;
			bExcellent = false;
		}

		bSocket = true;

		int iCount = (lpDrop->nSocketMax - lpDrop->nSocketMin + 1 > 0) ? lpDrop->nSocketMin + GetLargeRand() % (lpDrop->nSocketMax - lpDrop->nSocketMin + 1) : lpDrop->nSocketMin;

		for (int i = 0; i < MAX_SOCKET_OPTION; i++)
		{
			btSocketOption[i] = (i < iCount) ? 0xFE : 0xFF;
		}
	}

	int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

	// 14042F12E: an excellent item takes its option slots, a normal one only the opened sockets (else the ItemCreateInit default)
	ItemSerialCreateSend(lpObj->m_Index, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, type, level, iDurability, Option1, Option2, Option3, MaxHitUser,
		bExcellent == true ? NOption : 0, 0, lpDrop->nDuration, (bExcellent == true || bSocket == true) ? btSocketOption : btEmptySocket, 0);

	g_Log.Add("Monster Item Drop [Each_%s] Acc[%s],Name[%s],mapnumber[%d],monster[%d],ItemName[%s],itemlevel[%d],op1[%d],op2[%d],op3[%d] buff[%d]",
		bExcellent == true ? "Excellent" : "Normal", lpTargetObj->AccountID, lpTargetObj->Name, lpObj->MapNumber, lpObj->Class, ItemAttribute[type].Name, level,
		Option1, Option2, Option3, iItemDropBuffRate);
}

// S22 IGC.GameServer_R_dump.exe sub_14042DD80: ItemDropControl::EventItemDrop (lpObj monster, lpTargetObj killer)
void ItemDropControl::EventItemDrop(LPOBJ lpObj, LPOBJ lpTargetObj, int iItemDropBuffRate)
{
	int nItemRandomDropProbaility = 1 + GetLargeRand() % ITEMDROP_MAX_RATE;
	int nProbability = 0;
	const _tagEventDropItemList* lpDrop = NULL;

	if (this->m_bDebugMode == true)	// 14042DDD2
	{
		g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker][Event] nItemRandomDropProbability(0, 1000000) ===> %d", nItemRandomDropProbaility);
	}

	for (size_t i = 0; i < this->m_vtEventDropList.size(); i++)
	{
		const _tagEventDropItemList& temp = this->m_vtEventDropList[i];

		if (this->IsEventEnable(temp.nEventTypeIndex) == false)
		{
			continue;
		}

		if (temp.nMonsterIndex != -1 && temp.nMonsterIndex != lpObj->Class)
		{
			continue;
		}

		if (this->CheckCondition(temp.Condition, lpObj, lpTargetObj) == false)
		{
			continue;
		}

		if (this->m_bDebugMode == true)	// 14042DF89
		{
			g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker][Event] Item %d/%d passed conditions -> nProbability %d->%d (before/after)",
				temp.nItemType, temp.nItemIndex, nProbability, nProbability + temp.nProbability);
		}

		nProbability += temp.nProbability;

		// 14042DFD7: Elemental Symbol (event 18) needs an elemental monster, its rate is taken back otherwise. The dump logs it on
		// every such kill (14042DFEA, outside DebugMode); kept under DebugMode like the other Bug Tracker lines (log flood)
		if (temp.nEventTypeIndex == _ItemDropEventType_ElementalSymbol && lpObj->m_iPentagramMainAttribute == 0)
		{
			if (this->m_bDebugMode == true)
			{
				g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker][Event] (Event Type 18) Item %d/%d excluded (elemental symbol check FAIL) -> nProbability %d->%d (before/after)",
					temp.nItemType, temp.nItemIndex, nProbability, nProbability - temp.nProbability);
			}

			nProbability -= temp.nProbability;
		}

		if (nItemRandomDropProbaility <= nProbability)
		{
			lpDrop = &temp;
			break;
		}
	}

	if (lpDrop == NULL)
	{
		return;
	}

	if (this->m_bDebugMode == true)	// 14042E042
	{
		g_Log.AddC(TColor::Red, "[ItemDropControl][Bug Tracker][Event] Item %d/%d selected to drop (end loop) -> nProbability %d",
			lpDrop->nItemType, lpDrop->nItemIndex, nProbability);
	}

	int type = ItemGetNumberMake(lpDrop->nItemType, lpDrop->nItemIndex);

	// 14042E0E9: the Elemental Symbol index follows the monster element (Index + element - 1)
	if (lpDrop->nEventTypeIndex == _ItemDropEventType_ElementalSymbol)
	{
		type = ItemGetNumberMake(lpDrop->nItemType, lpDrop->nItemIndex + lpObj->m_iPentagramMainAttribute - 1);
	}

	if (type == -1)
	{
		return;
	}

	int level = this->MakeItemLevel(lpDrop->nMinLevel, lpDrop->nMaxLevel);
	int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
	int iDurability = lpDrop->nDurability != 0 ? lpDrop->nDurability : ItemAttribute[type].Durability;	// 14042E11C: Durability 0 = item default

	BYTE btSocketOption[MAX_SOCKET_OPTION];

	memset(btSocketOption, 0xFF, sizeof(btSocketOption));	// the ItemCreateInit default (14009AB90); NULL would send zeros
	ItemSerialCreateSend(lpObj->m_Index, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, type, level, iDurability, 0, 0, 0, MaxHitUser, 0, 0, 0, btSocketOption, 0);

	g_Log.Add("Monster Item Drop [Event] [%s][%s] : (%d)(%d/%d) Itemnum:[%d] skill:[%d] luck:[%d] option:[%d] Buff:[%d]",
		lpTargetObj->AccountID, lpTargetObj->Name, lpTargetObj->MapNumber, lpTargetObj->X, lpTargetObj->Y, type, 0, 0, 0, iItemDropBuffRate);
}

void ItemDropControl::SetItemDrop(LPOBJ lpObj, LPOBJ lpTargetObj, int iItemDropBuffRate)
{
	bool bCastleOwner = lpTargetObj->Type == OBJ_USER && (g_CastleSiegeSync.CheckCastleOwnerMember(lpTargetObj->m_Index) == TRUE || g_CastleSiegeSync.CheckCastleOwnerUnionMember(lpTargetObj->m_Index) == TRUE);	// dump 14042D800 / 14042D814: owner guild or its union
	bool bArcaWinner = gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_EXP_REWARDS) == TRUE;
	int nItemRandomDropProbaility = 1 + GetLargeRand() % ITEMDROP_MAX_RATE;
	int nProbability = 0;
	const _tagSetDropItemList* lpDrop = NULL;

	for (size_t i = 0; i < this->m_vtSetDropList.size(); i++)
	{
		const _tagSetDropItemList& temp = this->m_vtSetDropList[i];

		if (temp.nMapNumber != lpObj->MapNumber)
		{
			continue;
		}

		if ((temp.nDropFlag == ITEMDROP_SETFLAG_CASTLE_OWNER && bCastleOwner == false) ||
			(temp.nDropFlag == ITEMDROP_SETFLAG_ARCA_WINNER && bArcaWinner == false))
		{
			continue;
		}

		if (this->CheckCondition(temp.Condition, lpObj, lpTargetObj) == false)
		{
			continue;
		}

		nProbability += temp.nProbability;

		if (nItemRandomDropProbaility <= nProbability)
		{
			lpDrop = &temp;
			break;
		}
	}

	if (lpDrop == NULL)
	{
		return;
	}

	int type = ItemGetNumberMake(lpDrop->nItemType, lpDrop->nItemIndex);

	if (type == -1 || gSetItemOption.IsSetItem(type) == FALSE)
	{
		return;
	}

	// dump 14042D670 -> 1406381F0: SetOption tier 1..4 -> set option bits (1, 2, 16, 32) and the stat bit (+5 80 %, 95 % for the
	// mastery / legendary items; the port drew 80 % for every item); other values: a random tier (GenSetOption) and the stat bit
	int SetOption = 0;

	if (lpDrop->nSetType >= 1 && lpDrop->nSetType <= 4)
	{
		SetOption = gSetItemOption.GenSetOptionByTier(type, lpDrop->nSetType);
	}
	else
	{
		SetOption = gSetItemOption.GenSetOption(type) | ((rand() % 100 < 80) ? 4 : 8);
	}

	int level = this->MakeItemLevel(lpDrop->nMinItemLevel, lpDrop->nMaxItemLevel);
	BYTE NOption = 0;
	int Option1 = 0, Option2 = 0;

	BYTE btSocketOption[5];
	memset(btSocketOption, 0xFF, sizeof(btSocketOption));

	if (lpDrop->Excellent.nMode != ITEMDROP_EXC_MASTERY || this->DrawMasteryExcOption(type, NOption, Option1, Option2, btSocketOption) == false)
	{
		NOption = this->MakeExcOption(lpDrop->Excellent, type, btSocketOption);
		int iSkillRate = NOption != 0 ? this->m_nExcItemSkillRate : this->m_nAncItemSkillRate;
		int iLuckRate = NOption != 0 ? this->m_nExcItemLuckRate : this->m_nAncItemLuckRate;
		Option1 = lpDrop->nSkill == -1 ? ((rand() % 100) < iSkillRate) : lpDrop->nSkill;
		Option2 = lpDrop->nLucky == -1 ? ((rand() % 100) < iLuckRate) : lpDrop->nLucky;
	}
	int Option3 = this->MakeAddOption(lpDrop->nAddOption);
	int dur = ItemGetDurability(type, level, NOption, SetOption);
	int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

	ItemSerialCreateSend(lpObj->m_Index, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, type, level, dur, Option1, Option2, Option3, MaxHitUser, NOption, SetOption, lpDrop->nDuration, btSocketOption, 0);

	g_Log.Add("Monster Item Drop [Set] Acc[%s],Name[%s],mapnumber[%d],monster[%d],ItemName[%s],itemlevel[%d],set[%d],buff[%d]",
		lpTargetObj->AccountID, lpTargetObj->Name, lpObj->MapNumber, lpObj->Class, ItemAttribute[type].Name, level, SetOption, iItemDropBuffRate);
}

// S22 IGC.GameServer_R_dump.exe sub_140430900: zen from MonsterMoneyDrop (set by the exp functions, ZenDrop.xml aware), ZenDropMultipler
void ItemDropControl::MoneyZenDrop(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (lpObj->MonsterMoneyDrop <= 1 || g_MapAttr.IsZenDropEnabled(lpObj->MapNumber) == false)
	{
		return;
	}

	if (lpObj->MonsterMoneyDrop >= MAX_ZEN)
	{
		lpObj->MonsterMoneyDrop = MAX_ZEN;
	}

	// dump 140430980..140430A8D: the rate is 100 + the zen of the monster options + the Muun option 17 (1405512C0) of the killer;
	// the base is half of MonsterMoneyDrop (140430994) times ZenDropMultipler of ItemDropRateControl.ini (the 9.5 port took the
	// whole value and also the Common.ini [General] ZenDropMultipler, a key the S22 files no longer have). The master skill zen
	// and the VIP ZenBonus (ItemExtRules field 3, 1404B6790 type 5, only for a VIP player 1404B65B0) are added to the base
	int iMuunZen = 0;
	int iMuunZen2 = 0;

	g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_INC_ZEN_FROM_MONSTER, &iMuunZen, &iMuunZen2, NULL);

	float fRate = (float)(lpTargetObj->MonsterDieGetMoney + iMuunZen) + 100.0f;
	double money = (double)(lpObj->MonsterMoneyDrop >> 1) * this->m_fZenDropMultipler;

	if (lpTargetObj->Type == OBJ_USER)
	{
		if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsPlusZen > 0.0)
		{
			money += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsPlusZen * money / 100.0;
		}

		if (g_VipSystem.IsVipUser(lpTargetObj) == true)
		{
			int iVipZen = g_VipSystem.GetZenBonus(lpTargetObj);

			if (iVipZen > 0)
			{
				money += iVipZen * money / 100.0;
			}
		}
	}

	money = min((double)MAX_ZEN, fRate * money / 100.0);	// 140430A8D

	// dump 140430A91 / 140430B3D: on the maps 9 and 32 (Devil Square) the zen goes to the top hitter (event money) and no zen drops
	if (lpObj->MapNumber == MAP_INDEX_DEVILSQUARE || lpObj->MapNumber == MAP_INDEX_DEVILSQUARE2)
	{
		int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

		if (MaxHitUser != -1)
		{
			gObj[MaxHitUser].m_nEventMoney += (int)money;
		}

		return;
	}

	if (money >= 1.0)	// 140430A9D
	{
		MapC[lpObj->MapNumber].MoneyItemDrop((int)money, lpObj->X, lpObj->Y);
		g_Log.Add("Monster Item Drop [Zen] UserAcc:[%s], UserName:[%s], UserLevel:[%d], map:[%d], monster:[%d], money:[%d]",
			lpTargetObj->AccountID, lpTargetObj->Name, lpTargetObj->Level, lpObj->MapNumber, lpObj->Class, (int)money);
	}

	// dump 140430B59: zen in 4 more spots around the monster, ZenMultiSpotDropRate n/10000, each one logged
	if (rand() % 10000 < this->m_nZenMultiSpotDropRate)
	{
		for (int n = 0; n < 4; n++)
		{
			int x = lpObj->X - 2 + rand() % 3;
			int y = lpObj->Y - 2 + rand() % 3;

			MapC[lpObj->MapNumber].MoneyItemDrop((int)money, x, y);
			g_Log.Add("Monster Item Drop [Zen] UserAcc:[%s], UserName:[%s], UserLevel:[%d], map:[%d], monster:[%d], money:[%d]",
				lpTargetObj->AccountID, lpTargetObj->Name, lpTargetObj->Level, lpObj->MapNumber, lpObj->Class, (int)money);
		}
	}
}

// Items\Mastery\MasteryWeaponExcellentOption.xml - option sets drawn by Exc="-10"
void ItemDropControl::Load_MasteryExcOption(char* chFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(chFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemDropControl] Error loading %s file (%s)", chFileName, res.description());
		return;
	}

	this->m_mapMasteryExcOption.clear();
	int iCount = 0;

	for (pugi::xml_node item = file.child("MasteryWeaponExcellentOption").child("Item"); item; item = item.next_sibling("Item"))
	{
		int iItemType = ItemGetNumberMake(item.attribute("Cat").as_int(-1), item.attribute("Index").as_int(-1));

		if (iItemType == -1)
		{
			continue;
		}

		_tagMasteryExcOption temp;
		temp.nKindA = item.attribute("KindA").as_int(0);	// dump 1404DE643

		for (int i = 0; i < ITEMDROP_MAX_EXC_OPTIONS; i++)
		{
			temp.nExcOptionID[i] = -1;
		}

		char szTemp[128];
		strncpy(szTemp, item.attribute("ExcOption").as_string("-1"), sizeof(szTemp) - 1);
		szTemp[sizeof(szTemp) - 1] = 0;

		int n = 0;

		for (char* tok = strtok(szTemp, ";"); tok != NULL && n < ITEMDROP_MAX_EXC_OPTIONS; tok = strtok(NULL, ";"))
		{
			temp.nExcOptionID[n++] = atoi(tok);
		}

		temp.nBonusOption = item.attribute("BonusOption").as_int(-1);
		temp.nRate = item.attribute("Rate").as_int(0);
		temp.nLuckRate = item.attribute("LuckRate").as_int(0);
		temp.nSkillRate = item.attribute("SkillRate").as_int(0);

		this->m_mapMasteryExcOption[iItemType].push_back(temp);
		iCount++;
	}

	g_Log.Add("[ItemDropControl] Load %s file OK (%d option sets)", chFileName, iCount);
}

// Exc="-10": draw an option set for the item; skill and luck come from the set rates (the drop file values are ignored)
bool ItemDropControl::DrawMasteryExcOption(int iItemType, BYTE& NOption, int& Option1, int& Option2, BYTE* lpSocketOption)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);

	// dump 1404E22B0 (and its caller 1404E1890): no option for a socket item (ItemList Type 2) that is not a pendant, nor for an item
	// out of ItemList; false leaves the caller to MakeExcOption, which gives them none either
	if (lpAttr == NULL || (lpAttr->ItemCategory == ITEMTYPE_SOCKET && lpAttr->ItemKindA != ITEM_KIND_A_PENDANT))
	{
		return false;
	}

	std::map<int, std::vector<_tagMasteryExcOption> >::iterator it = this->m_mapMasteryExcOption.find(iItemType);

	if (it == this->m_mapMasteryExcOption.end() || it->second.empty())
	{
		return false;
	}

	int iRand = 1 + GetLargeRand() % ITEMDROP_MAX_RATE;
	int iSum = 0;
	const _tagMasteryExcOption* lpSet = NULL;

	for (size_t i = 0; i < it->second.size(); i++)
	{
		// dump 1404E2360: only the sets whose KindA is the ItemList KindA of the item (1404DF1F0 passes ItemAttribute +0xCF)
		if (it->second[i].nKindA != ItemAttribute[iItemType].ItemKindA)
		{
			continue;
		}

		iSum += it->second[i].nRate;

		if (iRand <= iSum)
		{
			lpSet = &it->second[i];
			break;
		}
	}

	NOption = 0;

	if (lpSet == NULL)	// dump 1404E23C7: no set drawn, the item keeps no option, no skill and no luck
	{
		Option1 = 0;
		Option2 = 0;
		return true;
	}

	for (int i = 0; i < ITEMDROP_MAX_EXC_OPTIONS; i++)
	{
		if (lpSet->nExcOptionID[i] < 0)
		{
			continue;
		}

		COMMON_EXT_OPTION_TYPE* lpOption = g_ItemOptionTypeMng.GetCommonExcOption(lpSet->nExcOptionID[i]);

		if (lpOption != NULL)
		{
			g_ItemOptionTypeMng.AddExcOption(iItemType, NOption, lpSocketOption, lpOption->OptionNumber);
		}
	}

	if (lpSet->nBonusOption > 0 && lpSocketOption != NULL)	// MasteryItemBonusOption.xml index
	{
		lpSocketOption[MASTERY_SOCKET_BONUS_OPTION] = lpSet->nBonusOption;
	}

	Option1 = (int)(GetLargeRand() % ITEMDROP_MAX_RATE) < lpSet->nSkillRate;
	Option2 = (int)(GetLargeRand() % ITEMDROP_MAX_RATE) < lpSet->nLuckRate;
	return true;
}

// ItemDrop_Character.xml / ItemDrop_Realm.xml (dump CCharacterItemDrop::LoadFile / CRealmItemDrop::LoadFile)
// S22 dump 1405C3420: items that carry an element (KindA 25 / KindB 43 pentagrams 1405BC520 (1405BC590 is a subset),
// pentagram jewels / errtels 1405BC610, mastery errtels 12,505..508 1405BC6C0, mithril 12,144/145/148 1405BC740)
bool ItemDropIsElementalItem(int iItemNumber)
{
	if (GetItemKindA(iItemNumber) == ITEM_KIND_A_PENTAGRAM_MASTERY && GetItemKindB(iItemNumber) == ITEM_KIND_B_PENTAGRAM_ITEM)
	{
		return true;
	}

	if (iItemNumber == ITEMGET(12,144) || iItemNumber == ITEMGET(12,145) || iItemNumber == ITEMGET(12,148))	// 1405BC740 (audit: was missing)
	{
		return true;
	}

	return g_PentagramSystem.IsPentagramJewel(iItemNumber) == true || g_PentagramSystem.IsMasteryErrtel(iItemNumber) == true;
}

void ItemDropControl::ReadLimitDropSystem(void* lpNode, _tagLimitDropSystem& System, const char* szSystem)
{
	pugi::xml_node main = *(pugi::xml_node*)lpNode;

	System.mapItems.clear();
	System.mapMonsters.clear();
	System.bEnable = main.attribute("Enable").as_bool(false);
	System.nCheckType = main.attribute("CheckType").as_int(0);

	for (pugi::xml_node item = main.child("DropLimit").child("Item"); item; item = item.next_sibling("Item"))
	{
		_tagLimitDropItem temp;

		temp.nDropID = item.attribute("DropID").as_int(-1);
		temp.nMaxCount = item.attribute("MaxCount").as_int(0);
		temp.nItemType = item.attribute("Cat").as_int(-1);
		temp.nItemIndex = item.attribute("Index").as_int(-1);
		temp.nMinLevel = item.attribute("MinLevel").as_int(0);
		temp.nMaxLevel = item.attribute("MaxLevel").as_int(0);
		temp.nDurability = item.attribute("Durability").as_int(0);
		temp.nSkill = item.attribute("Skill").as_int(0);
		temp.nLucky = item.attribute("Luck").as_int(0);
		temp.nAddOption = item.attribute("Option").as_int(0);
		this->ParseExcOption(item.attribute("Exc").as_string("-1"), temp.Excellent);

		// these files use -1 random / -2 PentagramItemDropRate.xml, the Each bags the opposite
		int iElement = item.attribute("Element").as_int(0);

		// dump 14009B516 (CharacterItemDrop) / 1402819C3 (RealmItemDrop): elemental items need -2..5 except 0 (error
		// log, then -1), the other items get 0
		if (ItemDropIsElementalItem(ItemGetNumberMake(temp.nItemType, temp.nItemIndex)) == true)
		{
			if (iElement == 0 || iElement < -2 || iElement > 5)
			{
				g_Log.AddC(TColor::Red, "[ERROR] Invalid Element configuration in %s, Item: %d,%d", szSystem, temp.nItemType, temp.nItemIndex);
				iElement = -1;
			}
		}
		else
		{
			iElement = 0;
		}

		temp.nElement = (iElement == -1) ? -2 : (iElement == -2) ? -1 : iElement;

		temp.nSocketMin = 0;
		temp.nSocketMax = 0;
		sscanf(item.attribute("SocketCount").as_string("0;0"), "%d;%d", &temp.nSocketMin, &temp.nSocketMax);

		// dump 14009B606 / 140281A19: with Min >= 0 a negative Max takes Min, otherwise Min is at most Max
		if (temp.nSocketMin >= 0)
		{
			if (temp.nSocketMax < 0)
			{
				temp.nSocketMax = temp.nSocketMin;
			}
			else if (temp.nSocketMin > temp.nSocketMax)
			{
				temp.nSocketMin = temp.nSocketMax;
			}
		}

		if (ItemGetNumberMake(temp.nItemType, temp.nItemIndex) == -1)
		{
			g_Log.MsgBox("[%s] Wrong Item Index Found Type:%d, Index:%d", szSystem, temp.nItemType, temp.nItemIndex);
			continue;
		}

		if (temp.nDropID < 0)	// dump 14009B6CE / 140281BA4
		{
			g_Log.MsgBox("[ERROR] in '%s' Wrong DropID %d, must be greater or equal 0", szSystem, temp.nDropID);
			continue;
		}

		System.mapItems[temp.nDropID] = temp;
	}

	for (pugi::xml_node item = main.child("DropItem").child("Item"); item; item = item.next_sibling("Item"))
	{
		int iDropID = item.attribute("DropID").as_int(-1);

		if (System.mapItems.find(iDropID) == System.mapItems.end())
		{
			g_Log.MsgBox("[%s] Unknown DropID: %d", szSystem, iDropID);
			continue;
		}

		for (pugi::xml_node monster = item.child("Monster"); monster; monster = monster.next_sibling("Monster"))
		{
			System.mapMonsters[iDropID][monster.attribute("Index").as_int(-1)] = monster.attribute("Rate").as_int(0);
		}
	}
}

// the item at the player position; the CharacterItemDrop items keep their DropID on the map (pick up checks)
void ItemDropControl::CreateLimitDropItem(LPOBJ lpObj, const _tagLimitDropSystem& System, int iDropID, const char* szSystem, bool bMapDropID)
{
	std::map<int, _tagLimitDropItem>::const_iterator itItem = System.mapItems.find(iDropID);

	if (itItem == System.mapItems.end())
	{
		g_Log.AddC(TColor::Red, "[%s] [%s][%s] Create Item Error: Unknown DropID (%d)", szSystem, lpObj->AccountID, lpObj->Name, iDropID);
		return;
	}

	const _tagLimitDropItem* lpItem = &itItem->second;

	int type = ItemGetNumberMake(lpItem->nItemType, lpItem->nItemIndex);

	// dump 14009C6D0 / 1402826F0: an item that is not in ItemList is not created
	if (GetItemAttr(type) == NULL)
	{
		g_Log.AddC(TColor::Red, "[%s] [%s][%s] Create Item Error: pItemAttribute is NULL (%d/%d)", szSystem, lpObj->AccountID, lpObj->Name, lpItem->nItemType, lpItem->nItemIndex);
		return;
	}

	// dump 14009C9B5 / 1402829CE: a drop with an Element (!= 0) only rolls the element and the pentagram slots / errtel option and
	// returns (14009CC11 / 140282C14) without creating the item
	if (lpItem->nElement != 0)
	{
		return;
	}

	int level = this->MakeItemLevel(lpItem->nMinLevel, lpItem->nMaxLevel);
	BYTE NOption = 0;
	int iMasterySkill = 0;
	int iMasteryLuck = 0;
	BYTE btSocketOption[MAX_SOCKET_OPTION];

	memset(btSocketOption, 0xFF, sizeof(btSocketOption));	// 14009C893 / 14009C89D

	// 14009C8B2: Exc -10 draws a MasteryWeaponExcellentOption.xml set, which also gives the skill / luck
	if (lpItem->Excellent.nMode != ITEMDROP_EXC_MASTERY || this->DrawMasteryExcOption(type, NOption, iMasterySkill, iMasteryLuck, btSocketOption) == false)
	{
		NOption = this->MakeExcOption(lpItem->Excellent, type, btSocketOption);
	}

	// 1404E1A0A: excellent when an option bit is set or, out of the socket items, an option went to the first three slots; the
	// skill / luck rates of the excellent items (14009C8C3) or of the normal ones, whose excellent option is dropped (14009C91A)
	bool bExcellent = NOption != 0 || (GetItemGroup(type) != ITEMTYPE_SOCKET && (btSocketOption[0] != 0xFF || btSocketOption[1] != 0xFF || btSocketOption[2] != 0xFF));
	int iSkillRate = this->m_nItemSkillRate;
	int iLuckRate = this->m_nItemLuckRate;

	if (bExcellent == true)
	{
		iSkillRate = this->m_nExcItemSkillRate;
		iLuckRate = this->m_nExcItemLuckRate;
	}
	else
	{
		NOption = 0;
	}

	int iSkill = lpItem->nSkill;
	int iLuck = lpItem->nLucky;

	if (iSkill == -1 && rand() % 100 < iSkillRate)	// 14009C91F
	{
		iSkill = 1;
	}

	if (iLuck == -1 && rand() % 100 < iLuckRate)	// 14009C956
	{
		iLuck = 1;
	}

	int dur = ItemGetDurability(type, level, bExcellent == true ? 1 : 0, 0);	// 14009C999

	if (lpItem->nDurability > 0)
	{
		dur = lpItem->nDurability;
	}

	int Option1 = (iSkill == 1 || bExcellent == true || iMasterySkill == 1) ? 1 : 0;	// 14009CA70
	int Option2 = (iLuck == 1 || iMasteryLuck == 1) ? 1 : 0;
	int Option3 = 0;

	if (lpItem->nAddOption == -1)	// 14009CAA4: random, above 7 (or another negative value) none
	{
		Option3 = rand() % (g_ConfigRead.data.common.Is28Opt == true ? 8 : 5);
	}
	else if ((unsigned int)lpItem->nAddOption <= 7)
	{
		Option3 = lpItem->nAddOption;
	}

	// 14009CAE1: SocketCount Min 1.. with Max up to 5 opens Min..Max empty slots on any item (the others none) and drops the
	// excellent option of an item that is not a socket necklace (1406BE1D0); otherwise the slots stay as the options left them
	if (lpItem->nSocketMin > 0 && lpItem->nSocketMax <= 5)
	{
		if (g_SocketOptionSystem.IsEnableSocketItem(type) == false || type < ITEMGET(20,39) || type > ITEMGET(20,42))
		{
			NOption = 0;
		}

		int iCount = (lpItem->nSocketMax - lpItem->nSocketMin + 1 > 0) ? lpItem->nSocketMin + GetLargeRand() % (lpItem->nSocketMax - lpItem->nSocketMin + 1) : lpItem->nSocketMin;

		for (int i = 0; i < MAX_SOCKET_OPTION; i++)
		{
			btSocketOption[i] = (i < iCount) ? 0xFE : 0xFF;
		}
	}

	// 14009CB83: no element; the loot owner is the top damage user of the player (dump), nobody in practice; the CharacterItemDrop
	// items keep their DropID on the map (the RealmItemDrop ones keep the ItemCreateInit default)
	ItemCreateEx(lpObj->m_Index, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, type, level, dur, Option1, Option2, Option3, -1, NOption, 0, 0,
		btSocketOption, 0, NULL, bMapDropID == true ? iDropID : -1);
}

void ItemDropControl::Load_ZenDrop(char* chFileName)
{
	this->m_bZenDropEnable = false;
	this->m_mapZenDrop.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(chFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file (%s)", chFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("ZenDropSystem");

	this->m_bZenDropEnable = main.attribute("Enable").as_bool();
	this->m_bMultiplyZenDropByMonLevel = main.attribute("MultiplyByMonsterLevel").as_bool();
	this->m_dwMultiplyZenChanceRate = main.attribute("MultiplyChanceRate").as_int();

	for (pugi::xml_node map = main.child("Map"); map; map = map.next_sibling("Map"))
	{
		if (map.attribute("Disable").as_bool() == true || map.attribute("Number").as_int() > 199)	// S22 (dump 1404426FA: a disabled map gives no zen; the loader skips maps above 199)
		{
			continue;
		}

		ZEN_DROP_MAP ZenDrop;
		ZenDrop.dwMinMoney = map.attribute("MinMoneyCount").as_int();
		ZenDrop.dwMaxMoney = map.attribute("MaxMoneyCount").as_int();

		this->m_mapZenDrop[map.attribute("Number").as_int()] = ZenDrop;
	}
}

bool ItemDropControl::IsZenDropActive(BYTE btMapNumber)
{
	return this->m_bZenDropEnable == true && this->m_mapZenDrop.find(btMapNumber) != this->m_mapZenDrop.end();
}

DWORD ItemDropControl::GetZenAmount(BYTE btMapNumber, WORD wMonsterLevel)
{
	if (this->m_bZenDropEnable == false)
	{
		return 0;
	}

	std::map<int, ZEN_DROP_MAP>::iterator It = this->m_mapZenDrop.find(btMapNumber);

	if (It == this->m_mapZenDrop.end() || It->second.dwMaxMoney < It->second.dwMinMoney)
	{
		return 0;
	}

	DWORD dwMoney = It->second.dwMinMoney + rand() % (It->second.dwMaxMoney - It->second.dwMinMoney + 1);

	if (this->m_bMultiplyZenDropByMonLevel == true && (DWORD)(rand() % 10000) < this->m_dwMultiplyZenChanceRate)
	{
		dwMoney *= wMonsterLevel;
	}

	return dwMoney * 2;
}

void ItemDropControl::LoadAll()
{
	char szBagFolder[MAX_PATH];
	strcpy(szBagFolder, g_ConfigRead.GetPath("\\Items\\Drop\\EachMonsterMapDrop\\"));

	this->Load_ItemDropControl(g_ConfigRead.GetPath("\\Items\\Drop\\ItemDropRateControl.ini"));
	this->Load_EventItemDropConfig(g_ConfigRead.GetPath("\\Items\\Drop\\EventItemDrop.ini"));
	this->Load_AllMobDropList(g_ConfigRead.GetPath("\\Items\\Drop\\AllMonsterBag.xml"));
	this->Load_EachMobMapList(g_ConfigRead.GetPath("\\Items\\Drop\\EachMonsterMapList.xml"), szBagFolder);
	this->Load_EventDropList(g_ConfigRead.GetPath("\\Items\\Drop\\EventItemMonsterBag.xml"));
	this->Load_SetDropList(g_ConfigRead.GetPath("\\Items\\Drop\\SetItemMonsterBag.xml"));
	this->Load_ZenDrop(g_ConfigRead.GetPath("\\Items\\Drop\\ZenDrop.xml"));
	this->Load_MasteryExcOption(g_ConfigRead.GetPath("\\Items\\Mastery\\MasteryWeaponExcellentOption.xml"));
	g_CharacterItemDrop.LoadFile(g_ConfigRead.GetPath("\\Items\\Drop\\ItemDrop_Character.xml"));
	g_RealmItemDrop.LoadFile(g_ConfigRead.GetPath("\\Items\\Drop\\ItemDrop_Realm.xml"));
}

