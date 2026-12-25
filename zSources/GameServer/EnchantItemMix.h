//////////////////////////////////////////////////////////////////////
// EnchantItemMix.h
// S22 mix window opened from the Chaos Machine (dump CEnchantItemMix, EnchantItemMix.cpp): the client asks a mix by its
// number (E8:01) and the materials are taken from the inventory
#ifndef ENCHANTITEMMIX_H
#define ENCHANTITEMMIX_H

#include "prodef.h"

#define ENCHANT_MIX_IFSTATE			23	// m_IfState.type (dump 0x5C0 >> 6)
#define ENCHANT_MIX_WINGCORE		616
#define ENCHANT_MIX_WINGCORE_LEVELUP	618	// 618..632 = core level 0..14
#define MAX_ENCHANT_MIX_ITEM		32

enum ENCHANT_MIX_ID	// dump CGReqEnchantItemMixButtonClick switch
{
	ENCHANT_MIX_CHAOS_WEAPON = 1,
	ENCHANT_MIX_PLUS_ITEM_10 = 3,	// +10..+15: 3, 4, 22, 23, 49, 50
	ENCHANT_MIX_PLUS_ITEM_11 = 4,
	ENCHANT_MIX_PLUS_ITEM_12 = 22,
	ENCHANT_MIX_PLUS_ITEM_13 = 23,
	ENCHANT_MIX_PLUS_ITEM_14 = 49,
	ENCHANT_MIX_PLUS_ITEM_15 = 50,
	ENCHANT_MIX_FIRST_WING = 11,
	ENCHANT_MIX_FEATHER_THIRD_WING = 39,
	ENCHANT_MIX_MONSTER_WING = 56,	// 2.5 wings (CMixSystem::MonsterWingMix 1404A9110)
	ENCHANT_MIX_EVENT_WING = 75,
	ENCHANT_MIX_BOUND_SECOND_WING = 503,
	ENCHANT_MIX_BOUND_THIRD_WING = 504,
	ENCHANT_MIX_FEATHER_FOURTH_WING = 507,
	ENCHANT_MIX_FIRST_WING_MATERIAL = 2004,
	ENCHANT_MIX_SECOND_WING_MATERIAL = 2005,
	ENCHANT_MIX_SECOND_WING = 2006,
	ENCHANT_MIX_THIRD_WING_MATERIAL = 2007,
	ENCHANT_MIX_THIRD_WING = 2008,
	ENCHANT_MIX_FOURTH_WING_MATERIAL = 2009,
	ENCHANT_MIX_FOURTH_WING = 2010,
	ENCHANT_MIX_FIFTH_WING_MATERIAL = 2011,
	ENCHANT_MIX_FIFTH_WING = 2012,
};

enum ENCHANT_MIX_WING_TABLE	// dump CEnchantItemMix constructor (dword index of the object)
{
	WING_TABLE_BOUND_SECOND = 2,
	WING_TABLE_BOUND_THIRD = 18,
	WING_TABLE_THIRD = 34,
	WING_TABLE_FOURTH = 50,
	WING_TABLE_FIFTH = 66,
	WING_TABLE_SIZE = 16,
	WING_TABLE_CORE = 82,	// 10 wing cores, WingCoreMix draws one (dump 1404AAC40)
	WING_TABLE_CORE_SIZE = 10,
};

#define ENCHANT_MIX_TALISMAN_OVER	0xF0	// more Talismans of Luck than owned

#define ENCHANT_MIX_MASTERY_SET_INGREDIENT	77
#define MAX_MASTERY_MIX_MATERIAL	6

enum MASTERY_MIX_KEEP	// MasteryItemMixInventory.xml OptKeepType
{
	MASTERY_KEEP_EXC = 1,
	MASTERY_KEEP_LUCK = 2,
	MASTERY_KEEP_SET = 4,
	MASTERY_NEW_SET = 8,
	MASTERY_NEW_OPTION = 16,
	MASTERY_KEEP_BONUS = 32,
	MASTERY_KEEP_EXT_OPTION = 64,
	MASTERY_COPY_ALL = 128,
	MASTERY_TO_LEGENDARY = 256,
};

struct MASTERY_MIX_MATERIAL	// CombinationMaterials
{
	int iItemCode;
	int iMinLevel;
	int iMaxLevel;
	int iOption;
	int iDurability;
	int iType;	// 0 normal, 1 excellent, 2 set, 3 earring
};

struct MASTERY_MIX_DATA	// CombinationResult, 84 bytes in the dump (CEnchantItemMix +0x23460)
{
	int iID;
	int iRandomID;
	int iItemCode;
	int iLevel;
	int iOptKeepType;
	int iUpgradeOptMaxCnt;
	int iSuccessRate;
	int iMaterialID[MAX_MASTERY_MIX_MATERIAL];
	int iMaterialCnt[MAX_MASTERY_MIX_MATERIAL];
	int iMoney;
};

struct MASTERY_MIX_RANDOM_ITEM	// RandomCombinationResult
{
	int iItemCode;
	int iRate;
};

enum ENCHANT_MIX_RESULT
{
	ENCHANT_MIX_SUCCESS = 0,
	ENCHANT_MIX_FAIL = 1,
	ENCHANT_MIX_NOT_ENOUGH_ZEN = 2,
	ENCHANT_MIX_WRONG_ITEMS = 7,
};

#pragma pack (1)
struct ENCHANT_MIX_ITEM	// 7 bytes
{
	int iItemCode;	// 0
	BYTE btPos;	// 4 - inventory slot
	BYTE btCount;	// 5 - amount the player puts in the mix (jewels, chaos, talismans)
	BYTE unk6;
};

struct PMSG_REQ_ENCHANT_ITEM_MIX	// C1 E8:01 (dump 14049FDF0)
{
	PBMSG_HEAD2 h;
	int iMixID;	// 4
	int iItemCode;	// 8 - material item code (ability card mixes: the card piece, dump 1404AB8F3 / 1404AC3AF / 1404AC853)
	BYTE btMainPos;	// C - main item slot
	WORD wUnkD;	// D - bounded by each mix (CGReqEnchantItemMixButtonClick)
	BYTE btItemCount;	// F
	ENCHANT_MIX_ITEM Item[MAX_ENCHANT_MIX_ITEM];	// 10
};

struct PMSG_ANS_ENCHANT_ITEM_MIX	// C1 E8:01, 6 bytes
{
	PBMSG_HEAD2 h;
	BYTE unk4;
	BYTE btResult;	// 5 - ENCHANT_MIX_RESULT
};
#pragma pack ()

class CItem;

class CEnchantItemMix
{
public:
	CEnchantItemMix();
	virtual ~CEnchantItemMix();

	void LoadConfig();
	void LoadMasteryMix(LPSTR szFile);
	void CGReqEnchantItemMixOpen(int aIndex);
	void CGReqEnchantItemMixClose(int aIndex);
	void CGReqEnchantItemMixButtonClick(PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int aIndex);
	void GCSendResult(int aIndex, BYTE btResult);
	int GetItemCount(struct OBJECTSTRUCT * lpObj, int iItemCode);	// dump 1406925F0 (gObjGetItemCountInIventory), any level
	int GetTalismanMaxPercent() { return this->m_iTalismanMaxPercent; }
	int GetDevilSquareInvitationRate() { return this->m_iDevilSquareInvitationRate; }
	int GetBloodCastleInvitationRate() { return this->m_iBloodCastleInvitationRate; }
	int GetIllusionTempleInvitationRate() { return this->m_iIllusionTempleInvitationRate; }

private:
	void AbilityCardMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void WingCoreMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void ChaosWeaponMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void WingMaterialMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void FirstWingMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void SecondWingMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void UpperWingMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void BoundWingMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void EventWingMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void MonsterWingMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void PlusItemLevelMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void JewelLevelMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, bool bSoul);
	void MasteryItemMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, MASTERY_MIX_DATA * lpMix);
	void MasterySetIngredientMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);
	void LegendaryItemMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, bool bLevelUp, bool bElite);
	MASTERY_MIX_DATA * GetMasteryMix(int iMixID);
	void CreateMixItemEx(struct OBJECTSTRUCT * lpObj, int iItemCode, int iLevel, int iDur, BYTE btSkill, BYTE btLuck, BYTE btOption, BYTE btExcOption,
		BYTE btSetOption, LPBYTE lpSocketOption, BYTE btMainAttribute, LPBYTE lpOptSlot, CItem * lpExtItem = NULL);	// lpExtItem: OptKeepType 64 ExtData
	int GetPlusItemCategory(CItem * lpItem);
	bool IsPlusItemProtection(CItem * lpItem, int iProtectionCode);

	int GetListedCount(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int iItemCode);
	int GetTalismanCount(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, BYTE & btResult);
	int GetWingFromTable(struct OBJECTSTRUCT * lpObj, int iTable, bool bForClass);
	BYTE RollWingOption(int iChance1, int iChance2, int iChance3, int iRange);
	void CreateMixItem(struct OBJECTSTRUCT * lpObj, int iItemCode, int iLevel, BYTE btSkill, BYTE btLuck, BYTE btOption, BYTE btExcOption);
	bool StartMix(struct OBJECTSTRUCT * lpObj, int iMoney, int iRate, const char * szMix);
	void LogMixItems(struct OBJECTSTRUCT * lpObj, const char * szMix, BYTE btMainPos, BYTE btItemCount, ENCHANT_MIX_ITEM * lpItems);	// dump 1404A0A50

	void WingCoreLevelUpMix(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg);

	bool PayMixMoney(struct OBJECTSTRUCT * lpObj, int iMoney);
	bool CheckMixMoney(struct OBJECTSTRUCT * lpObj, int iMoney, int & iTax);
	void TakeMixMoney(struct OBJECTSTRUCT * lpObj, int iTax);
	bool RollMix(struct OBJECTSTRUCT * lpObj);
	bool IsListed(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int iItemCode);
	int GetListedInventoryCount(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int iItemCode);
	int GetItemCountIfListed(struct OBJECTSTRUCT * lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int iItemCode);

	int m_iWingTable[92];	// dump CEnchantItemMix +8 (indexes as ENCHANT_MIX_WING_TABLE)
	// ChaosBox.ini [Wings]
	bool m_bWingForClass[6];	// 2..5
	int m_iWing2MaxRate, m_iWing2LuckRate;
	int m_iWing25MaxRate, m_iWing25LuckRate;	// Wing25MixMaxRate / Wing25MixLuckRate (g_ConfigRead +0x1A3B / +0x1A49)
	int m_iFeatherWing3MaxRate, m_iRelicWing3MaxRate, m_iWing3LuckRate;
	int m_iFeatherWing4MaxRate, m_iRelicWing4MaxRate, m_iWing4LuckRate;
	int m_iRelicWing5MaxRate, m_iWing5LuckRate;
	int m_iConquerorWingMinExc, m_iConquerorWingMaxExc;
	int m_iTalismanMaxPercent;	// [Common] TOLMaxPercent
	int m_iDevilSquareInvitationRate;	// [EventMixes] DevilSquareInvitation (dump byte_14135E9AF, Devil's Invitation mixes)
	int m_iBloodCastleInvitationRate;	// [EventMixes] BloodCastleInvitation (dump byte_14135E9B0, Invisibility Cloak mixes)
	int m_iIllusionTempleInvitationRate;	// [EventMixes] IllusionTempleInvitation (dump byte_14135E9B1, Scroll of Blood mix)
	// ChaosBox.ini [PlusItemLevel] / [Common] PlusItemMix15ResultNotice_*: normal, enhanced, socket, pentagram
	int m_iPlusItemRate[4][6];
	int m_iPlusItemLuckRate[4];
	int m_iSoulRate[4];	// SoulRate_* / SoulAddLuckRate_*: Jewel of Soul in the mix window, +0..+8
	int m_iSoulLuckRate[4];
	bool m_bPlusItem15Notice[4];
	// ChaosBox.ini [LegendaryItem]
	int m_iLegendaryStageUpRate, m_iLegendaryLevelUpRate, m_iLegendaryStageUpEliteRate, m_iLegendaryLevelUpEliteRate;
	// MasteryItemMixInventory.xml
	std::map<int, MASTERY_MIX_MATERIAL> m_mapMasteryMaterial;
	std::map<int, MASTERY_MIX_DATA> m_mapMasteryMix;
	std::map<int, std::vector<MASTERY_MIX_RANDOM_ITEM> > m_mapMasteryRandom;
	int m_iAncientHeroSoulLuckRate;
	int m_iNoAncientHeroSoulLuckRate;
};

extern CEnchantItemMix g_EnchantItemMix;

#endif
