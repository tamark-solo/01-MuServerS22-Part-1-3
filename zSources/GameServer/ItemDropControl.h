//////////////////////////////////////////////////////////////////////
// ItemDropControl.h
// S22 monster drop system (Data\Items\Drop): names from the Webzen source (ItemDropControl / gObjMonster_*ItemDrop),
// behaviour from the S22 dump (main control 14042F2C0, loaders 140440050..140441680, ReadConfig_7 14043FA40)
#ifndef ITEMDROPCONTROL_H
#define ITEMDROPCONTROL_H

#if _MSC_VER > 1000
#pragma once
#endif

#include <vector>
#include <string>
#include <map>

struct OBJECTSTRUCT;

#define ITEMDROP_MAX_RATE			1000000	// every *.xml Rate is n/1000000
#define ITEMDROP_MAX_EXC_OPTIONS	9
#define MAX_ITEMDROP_EVENT_TYPE		22

// EventItemMonsterBag.xml EventType (enabled by Items\Drop\EventItemDrop.ini)
enum ItemDropEventType
{
	_ItemDropEventType_RibbonBoxEvent = 0,
	_ItemDropEventType_ChocolateBoxEvent = 1,
	_ItemDropEventType_CandyBoxEvent = 2,
	_ItemDropEventType_XMasEvent = 3,
	_ItemDropEventType_FireCrackerEvent = 4,
	_ItemDropEventType_HeartOfLoveEvent = 5,
	_ItemDropEventType_MedalEvent = 6,
	_ItemDropEventType_HallowinDayEventOn = 7,
	_ItemDropEventType_CherryBlossomEventOn = 8,
	_ItemDropEventType_LuckyCoinEventOn = 9,
	_ItemDropEventType_XMasAttackEvent = 10,
	_ItemDropEventType_DropGoldNSilverBox = 11,
	_ItemDropEventType_CardGameEventOn = 12,	// MuRummy, Bomb game, Jewel bingo, Numeric baseball
	_ItemDropEventType_NewYearEvent = 13,
	_ItemDropEventType_EvoMonEventOnOff = 14,
	_ItemDropEventType_RemedyOfLove = 15,
	_ItemDropEventType_GemOfSecret = 16,
	_ItemDropEventType_BoxOfLuck = 17,
	_ItemDropEventType_ElementalSymbol = 18,
	_ItemDropEventType_MagicSolution = 19,
	_ItemDropEventType_BoxOfHeaven = 20,
	_ItemDropEventType_AutumnEvent = 21,
	_ItemDropEventType_NoEvent = 0xFF,
};

// Exc="..." attribute
enum ItemDropExcMode
{
	ITEMDROP_EXC_NONE = -1,			// -1
	ITEMDROP_EXC_RANDOM = -2,		// -2: random count of random options (ExcellentOptions.xml rates)
	ITEMDROP_EXC_RANDOM_COUNT = -3,	// -3;X: X random options
	ITEMDROP_EXC_MASTERY = -10,		// -10: MasteryWeaponExcellentOption.xml draw (falls back to -2)
	ITEMDROP_EXC_DEFINED = 0,		// X;X;X: defined option IDs
};

struct _tagItemDropExcOption
{
	_tagItemDropExcOption() { nMode = ITEMDROP_EXC_NONE; nCount = 0; for (int i = 0; i < ITEMDROP_MAX_EXC_OPTIONS; i++) nOptionID[i] = -1; }

	int nMode;
	int nCount;
	int nOptionID[ITEMDROP_MAX_EXC_OPTIONS];
};

// player / monster ranges shared by every list, -1 = any
struct _tagItemDropCondition
{
	_tagItemDropCondition() { nPlayerMinLevel = nPlayerMaxLevel = nPlayerMinReset = nPlayerMaxReset = nMonsterMinLevel = nMonsterMaxLevel = -1; }

	int nPlayerMinLevel;
	int nPlayerMaxLevel;
	int nPlayerMinReset;
	int nPlayerMaxReset;
	int nMonsterMinLevel;
	int nMonsterMaxLevel;
};

// AllMonsterBag.xml - AllMonsterItemDrop::DropItem
struct _tagAllMobDropItemList
{
	_tagItemDropCondition Condition;
	int nItemType;
	int nItemIndex;
	int nMinLevel;
	int nMaxLevel;
	int nDurability;
	int nElement;
	int nDuration;
	int nProbability;
};

// EachMonsterMapDrop\MonsterMap_(X)_Bag.xml - MonsterMapItemDrop::DropItem
struct _tagEachMonsterDropItemList
{
	int nMapNumber;
	int nMonsterIndex;
	int nPentagramMainAttribute;	// MonsterElement, -1 = any
	_tagItemDropCondition Condition;
	int nItemType;
	int nItemIndex;
	int nMinLevel;
	int nMaxLevel;
	int nDurability;
	int nSkill;
	int nLucky;
	int nAddOption;
	_tagItemDropExcOption Excellent;
	int nPentaAttribute;	// Element
	int nSocketMin;
	int nSocketMax;
	int nDuration;
	int nProbability;
};

// EventItemMonsterBag.xml - EventItemDrop::DropItem
struct _tagEventDropItemList
{
	int nEventTypeIndex;
	int nMonsterIndex;	// -1 = any
	_tagItemDropCondition Condition;
	int nItemType;
	int nItemIndex;
	int nMinLevel;
	int nMaxLevel;
	int nDurability;
	int nProbability;
};

// SetItemMonsterBag.xml - SetItemDrop::Map::DropItem
enum ItemDropSetFlag
{
	ITEMDROP_SETFLAG_NORMAL = 0,
	ITEMDROP_SETFLAG_CASTLE_OWNER = 1,	// Land of Trials, castle owner guild
	ITEMDROP_SETFLAG_ARCA_WINNER = 2,	// Acheron, Arca Battle winners
};

struct _tagSetDropItemList
{
	int nMapNumber;
	int nDropFlag;
	_tagItemDropCondition Condition;
	int nItemType;
	int nItemIndex;
	int nMinItemLevel;
	int nMaxItemLevel;
	int nSkill;
	int nLucky;
	int nAddOption;
	_tagItemDropExcOption Excellent;
	int nSetType;
	int nDuration;
	int nProbability;
};

// MasteryWeaponExcellentOption.xml (Exc="-10")
struct _tagMasteryExcOption
{
	int nKindA;	// S22 KindA (dump 1404DE643): the set is used only when it equals the ItemList KindA of the item (1404E2360)
	int nExcOptionID[ITEMDROP_MAX_EXC_OPTIONS];
	int nBonusOption;	// -1 none, 1..3 (MasteryItemBonusOption.xml index, m_SocketOption[4])
	int nRate;	// n/1000000
	int nLuckRate;
	int nSkillRate;
};

// ItemDrop_Character.xml / ItemDrop_Realm.xml - DropLimit::Item
struct _tagLimitDropItem
{
	int nDropID;
	int nMaxCount;
	int nItemType;
	int nItemIndex;
	int nMinLevel;
	int nMaxLevel;
	int nDurability;
	int nSkill;
	int nLucky;
	int nAddOption;
	_tagItemDropExcOption Excellent;
	int nElement;	// stored with the Each bag meaning (-1 PentagramItemDropRate, -2 random)
	int nSocketMin;
	int nSocketMax;
};

enum CharacterItemDropCheckType
{
	CHARDROP_CHECK_DROP_FOR = 0,			// counts to the player the item dropped for
	CHARDROP_CHECK_OBTAIN = 1,				// counts to the player that obtains the item
	CHARDROP_CHECK_DROP_FOR_STRICT = 2,
	CHARDROP_CHECK_OBTAIN_STRICT = 3,
};

// CCharacterItemDrop / CRealmItemDrop
struct _tagLimitDropSystem
{
	_tagLimitDropSystem() { bEnable = false; nCheckType = 0; }

	bool bEnable;
	int nCheckType;	// CharacterItemDrop only
	std::map<int, _tagLimitDropItem> mapItems;	// DropID
	std::map<int, std::map<int, int> > mapMonsters;	// DropID (ascending, as the dump) -> monster class -> rate n/1000000
};

class ItemDropControl
{
public:
	ItemDropControl();
	virtual ~ItemDropControl();

	void Load_ItemDropControl(char* chFileName);	// ItemDropRateControl.ini
	void Load_EventItemDropConfig(char* chFileName);	// EventItemDrop.ini
	void Load_EachMobMapList(char* chFileName, char* chBagFolder);
	void Load_EachMobDropList(char* chFileName, int nMapNumber);
	void ApplyExcItemDropMultipler();
	void Load_AllMobDropList(char* chFileName);
	void Load_EventDropList(char* chFileName);
	void Load_SetDropList(char* chFileName);
	void Load_MasteryExcOption(char* chFileName);	// Items\\Mastery\\MasteryWeaponExcellentOption.xml
	void Load_ZenDrop(char* chFileName);	// Items\\Drop\\ZenDrop.xml
	void LoadAll();	// every Items\\Drop file (startup and reload)
	bool IsZenDropActive(BYTE btMapNumber);
	DWORD GetZenAmount(BYTE btMapNumber, WORD wMonsterLevel);
	void ParseExcOption(const char* szExc, _tagItemDropExcOption& Excellent) { this->ReadExcOption(szExc, Excellent); }
	// ItemBag BagItemResult Exc tokens (-1 / -2 / -3;X / -10 / IDs) -> 9.5 NewOption, -10 also draws Skill/Luck
	BYTE MakeBagExcOption(const int* lpExcTokens, int iTokenCount, int iItemType, int& Option1, int& Option2, BYTE* lpSocketOption = NULL);
	bool MakeBagSpecialOption(const int* lpExcTokens, int iTokenCount, int iItemType, BYTE* btSocketOption, BYTE* btExtOption, BYTE* btBonusOption = NULL);
	void MakeBagGuardianOption(const int* lpExcTokens, int iTokenCount, int iItemType, BYTE* btSocketOption);
	int Get_ItemDisappearTime() { return this->m_nItemDisappearTime; }
	int Get_ItemLootingTime() { return this->m_nItemLootingTime; }
	int Get_ZenDisappearTime() { return this->m_nZenDisappearTime; }

	bool IsLoaded() { return this->m_bLoaded; }
	bool Check_SetItemMap(int MapNumber);

	int Get_MaxRatio_NoItems() { return this->m_nDropProbabilityMax_NoItems; }
	int Get_AllMonsterProbability() { return this->m_nDropProbabilityAllMonster; }
	int Get_EachMonsterProbability() { return this->m_nDropProbabilityEachMonster; }
	int Get_EventMaterialProbability() { return this->m_nDropProbabilityEventMaterialItem; }
	int Get_SetItemProbability() { return this->m_nDropProbabilitySetItem; }
	int Get_ZenProbability() { return this->m_nDropProbabilityZen; }
	int Get_ZenMultiSpotDropRate() { return this->m_nZenMultiSpotDropRate; }
	int Get_AncItemLuckRate() { return this->m_nAncItemLuckRate; }
	bool IsMasteryEquipmentDrop(int iMapNumber) { return iMapNumber == 31 ? this->m_bMasteryEquipmentInLOTDrop : this->m_bMasteryEquipmentInGeneralDrop; }	// map 31 = Land of Trials
	bool Get_CommonServerEvent();	// dump 1404300A0
	void DayChange() { this->m_nHeartDropCount = 0; }	// dump TimerProcQueue 1003
	bool IsEventEnable(int iEventType);	// dump 14042FEF0
	int GetWingSolutionAddValue(int iIndex) { return this->m_iWingSolutionAddValue[iIndex]; }
	bool IsFireCrackerUseEffectOnly() { return this->m_bFireCrackerUseEffectOnly; }

	// ItemDrop_Character.xml / ItemDrop_Realm.xml (CCharacterItemDrop / CRealmItemDrop)
	void ReadLimitDropSystem(void* lpNode, _tagLimitDropSystem& System, const char* szSystem);
	void CreateLimitDropItem(OBJECTSTRUCT* lpObj, const _tagLimitDropSystem& System, int iDropID, const char* szSystem, bool bMapDropID = true);	// dump 14009C6D0 / 1402826F0

	// gObjMonster_MainItemDropControl (dump 14042F2C0)
	void MainItemDropControl(OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj);

	std::vector<int> m_vtEachMobDropMap;
	std::vector<_tagEachMonsterDropItemList> m_vtEachMobDropList;
	std::map<DWORD, std::vector<size_t> > m_mapEachMobDropIndex;	// (map << 16) | monster -> m_vtEachMobDropList entries (96k entries in S22)
	std::vector<_tagSetDropItemList> m_vtSetDropList;
	std::vector<_tagEventDropItemList> m_vtEventDropList;
	std::vector<_tagAllMobDropItemList> m_vtAllMobDropList;

private:
	void AllMobItemDrop(OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj, int iItemDropBuffRate);	// dump 14042E260
	void EachMobItemDrop(OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj, int iItemDropBuffRate);	// dump 14042E750
	void EventItemDrop(OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj, int iItemDropBuffRate);	// dump 14042DD80
	void SetItemDrop(OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj, int iItemDropBuffRate);	// dump 14042D670
	void MoneyZenDrop(OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj);	// dump 140430900
	bool DrawMasteryExcOption(int iItemType, BYTE& NOption, int& Option1, int& Option2, BYTE* lpSocketOption);

	bool CheckCondition(const _tagItemDropCondition& Condition, OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj);
	void GetUserLevelReset(OBJECTSTRUCT* lpTargetObj, int& iLevel, int& iReset);
	int GetItemDropBonusRate(OBJECTSTRUCT* lpTargetObj, OBJECTSTRUCT* lpObj);
	int MakeItemLevel(int nMinLevel, int nMaxLevel);
	int MakeAddOption(int nAddOption);
	BYTE MakeExcOption(const _tagItemDropExcOption& Excellent, int iItemType, BYTE* lpSocketOption);
	int MakeElement(int nElement, int iItemType);
	bool MakeSocketOption(int iItemType, int nSocketMin, int nSocketMax, BYTE* btSocketOption, BYTE& btMainAttribute);
	bool IsCrywolfJewelPenalty(int iItemType);
	void ReadCondition(void* lpNode, _tagItemDropCondition& Condition, bool bMonster);
	void ReadExcOption(const char* szExc, _tagItemDropExcOption& Excellent);

	bool m_bLoaded;
	bool m_bDebugMode;	// dump g_ItemDropControl +0x1370
	CRITICAL_SECTION m_csDrop;	// dump g_ItemDropControl +0x1388: MainItemDropControl runs the whole drop under it (14042F2EA / 14042FB99)

	int m_nDropProbabilityZen;
	int m_nDropProbabilityAllMonster;
	int m_nDropProbabilityEachMonster;
	int m_nDropProbabilityEventMaterialItem;
	int m_nDropProbabilitySetItem;
	int m_nDropProbabilityMax_NoItems;

	int m_nAppleDropRate;
	int m_nAppleDropMonsterMaxLevel;
	int m_iWingSolutionAddValue[3];	// [MagicSolution] 2nd / 3rd / 4thWingSolutionAddValue (g_ConfigRead+0x327C..0x3284)
	bool m_bFireCrackerUseEffectOnly;	// EventItemDrop.ini FireCrackerUseEffectOnly (g_ConfigRead+0x3254, default 0): a dropped Firecracker (14,11 +2) only shows the fireworks
	bool m_bHeartEvent;	// EventItemDrop.ini HeartEvent: Heart (14,12) +1
	int m_nHeartDropRate;	// n/10000
	int m_nHeartMaxDropCountPerDay;
	int m_nHeartDropCount;	// today, the whole server (dump 1413601E0)
	int m_nItemLuckRate;
	int m_nItemSkillRate;
	int m_nExcItemLuckRate;
	int m_nExcItemSkillRate;
	int m_nAncItemLuckRate;
	int m_nAncItemSkillRate;
	int m_nOptionDropMode;
	bool m_bMasteryEquipmentInGeneralDrop;	// dump reads them from [General], the S22 file keeps them in [ItemDropControl]
	bool m_bMasteryEquipmentInLOTDrop;
	int m_nZenDisappearTime;
	int m_nItemDisappearTime;
	int m_nItemLootingTime;
	float m_fZenDropMultipler;
	float m_fQuestZenMultipler;
	int m_nZenMultiSpotDropRate;
	int m_nZenExtraDropRate;	// n/10000
	float m_fExcItemDropMultipler;	// excellent entries of EachMonsterMapDrop
	int m_nExcItemDropMaxRate;	// n/1000000 for one monster

	bool m_bEventEnable[MAX_ITEMDROP_EVENT_TYPE];

	std::map<int, std::vector<_tagMasteryExcOption> > m_mapMasteryExcOption;

	// ZenDrop.xml
	struct ZEN_DROP_MAP
	{
		DWORD dwMinMoney;
		DWORD dwMaxMoney;
	};

	bool m_bZenDropEnable;
	bool m_bMultiplyZenDropByMonLevel;
	DWORD m_dwMultiplyZenChanceRate;
	std::map<int, ZEN_DROP_MAP> m_mapZenDrop;
};

extern ItemDropControl g_ItemDropControl;

bool ItemDropIsElementalItem(int iItemNumber);	// dump 1405C3420, also used by CBotSystem::MakeCraftReward (140302A50 / 140303200)

#endif
