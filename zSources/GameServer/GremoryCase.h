//////////////////////////////////////////////////////////////////////
// GremoryCase.h
// S22 Gremory Case (dump CGremoryCaseMng 1404331C0..140439C70, DataServer F4, client 4F)
#ifndef GREMORYCASE_H
#define GREMORYCASE_H

#include "prodef.h"
#include "zzzitem.h"

class OBJECTSTRUCT;
struct SDHP_ITEMCREATERECV;

#define MAX_GREMORYCASE_STORAGE_TYPES	4
#define MAX_GREMORYCASE_ITEMS			300	// 50 account + 50 character + 50 mobile + 150 personal store
#define MAX_GREMORYCASE_REWARD_TYPES	101
#define MAX_GREMORYCASE_PSHOP_TYPES		3

enum GREMORYCASE_STORAGE_TYPE
{
	GC_STORAGE_SERVER = 1,	// account
	GC_STORAGE_CHARACTER = 2,
	GC_STORAGE_MOBILE = 3,
	GC_STORAGE_PERSONAL_STORE = 4
};

enum GREMORYCASE_REWARD_SOURCES
{
	GC_REWARD_CHAOS_CASTLE = 1,
	GC_REWARD_BLOOD_CASTLE = 2,
	GC_REWARD_ILLUSION_TEMPLE = 3,
	GC_REWARD_DOPPELGANGER = 4,
	GC_REWARD_CHAOS_CASTLE_SURVIVAL = 5,
	GC_REWARD_TORMENTED_SQUARE = 6,
	GC_REWARD_ILLUSION_TEMPLE_LEAGUE = 7,
	GC_REWARD_CHAOS_CASTLE_SURVIVAL_2 = 8,
	GC_REWARD_TORMENTED_SQUARE_LEAGUE = 9,
	GC_REWARD_CHAOS_CASTLE_UBF = 10,
	GC_REWARD_TORMENTED_SQUARE_BATTLE = 11,	// dump 140650920
	GC_REWARD_EVOMON = 12,	// GremoryCase.xml Use Type 12
	GC_REWARD_DEVIL_SQUARE = 13,	// GremoryCase.xml Use Type 13 (event map integration mastery boxes)
	GC_REWARD_IMPERIAL_GUARDIAN = 14,	// GremoryCase.xml Use Type 14
	GC_REWARD_INVENTORY_MIX = 16,	// Use Type 16: an inventory mix result with the inventory full (ItemSerialCreateRecv 230, 1403B99E0)
	GC_REWARD_EVENT_ITEMS = 17,	// GremoryCase.xml Use Type 17 (Bomb Game, Jewel Bingo, Numeric BaseBall)
	GC_REWARD_LABYRINTH = 18,	// Use Type 18 (Labyrinth floor boxes and league winners)
	GC_REWARD_BOSS_BATTLE_MAIN = 22,	// GremoryCase.xml Use Type 22 (Boss Battle mission 0)
	GC_REWARD_BOSS_BATTLE_BONUS = 23,	// Use Type 23 (Boss Battle missions 1, 2)
	GC_REWARD_SEASON_PASS = 24,	// Use Type 24 (Season Pass rewards and special shop)
	GC_REWARD_GM_REWARD = 100
};

enum GREMORYCASE_NOTICE
{
	GC_NOTICE_ITEM_WILL_EXPIRE_SOON = 1,
	GC_NOTICE_STORAGE_NEARLY_FULL = 2,
	GC_NOTICE_STORAGE_FULL = 3
};

#pragma pack (1)
// One stored reward, same layout as the DataServer list entry (DataServer dump 1400231D0, IGC_GremoryCase columns)
struct GREMORYCASE_ITEM_DATA
{
	void Clear()
	{
		memset(this, 0, sizeof(*this));
		memset(this->btSocketOption, 0xFF, sizeof(this->btSocketOption));
		memset(this->btOptSlot, 0xFF, sizeof(this->btOptSlot));
	}

	bool IsUsed() const
	{
		return this->btStorageType != 0;
	}

	BYTE btStorageType;	// 0 GCType
	BYTE btRewardSource;	// 1 GiveType
	BYTE btItemType;	// 2
	BYTE unk3;
	WORD wItemIndex;	// 4
	BYTE btLevel;	// 6
	BYTE btDurability;	// 7
	BYTE btSkill;	// 8
	BYTE btLuck;	// 9
	BYTE btOption;	// A
	BYTE btSetOption;	// B
	BYTE btItemOptionEx;	// C
	BYTE btJewelOfHarmony;	// D
	WORD wNewOption;	// E
	BYTE btBonusSocketOption;	// 10
	BYTE btSocketOption[5];	// 11
	BYTE btOptSlot[3];	// 16
	BYTE unk19[3];
	DWORD dwSerial;	// 1C
	INT64 i64RecvDate;	// 20
	INT64 i64RecvExpireDate;	// 28
	INT64 i64ItemExpireDate;	// 30
	INT64 i64ItemSerial;	// 38
};

// CLIENT <-> GS (C1/C2 4F)

struct PMSG_GREMORYCASE_ITEM	// 48 bytes (dump 140435550 / 140438FA0)
{
	BYTE btStorageType;	// 0
	BYTE btRewardSource;	// 1
	BYTE unk2[2];
	DWORD dwSerial;	// 4
	BYTE btItemInfo[MAX_ITEM_INFO];	// 8
	BYTE unk17;
	DWORD dwRecvDate;	// 18
	DWORD dwExpireDate;	// 1C - receive expire date
	DWORD dwNew;	// 20 - 1 when sent by 4F:01
	char szName[12];	// 24
};

struct PMSG_RECEIVE_GREMORYCASE_ITEMLIST // C2 4F:00 GS->CL, at most 150 entries per packet
{
	PWMSG_HEAD2 h;
	BYTE btCount;
};

struct PMSG_RECEIVE_GREMORYCASE_ITEM // C1 4F:01 GS->CL, 52 bytes
{
	PBMSG_HEAD2 h;
	PMSG_GREMORYCASE_ITEM m_ReceivedItem;
};

struct PMSG_ADD_GREMORYCASE_ITEM_TO_INVENTORY_REQ // C1 4F:02 CL->GS (dump 140439290)
{
	PBMSG_HEAD2 h;
	WORD wItemCode;	// 4
	BYTE unk6[2];
	DWORD dwSerial;	// 8
	DWORD dwRecvDate;	// C
};

struct PMSG_ADD_GREMORYCASE_ITEM_TO_INVENTORY_ANS // C1 4F:02 GS->CL, 20 bytes (dump 140439BD0)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 0 ok, 1 invalid item, 2 not found, 3 DataServer error, 4 no space, 5 interface in use
	BYTE btStorageType;	// 5
	WORD wItemCode;	// 6
	WORD wLevel;	// 8
	BYTE unkA[2];
	DWORD dwSerial;	// C
	DWORD dwRecvDate;	// 10
};

struct PMSG_REMOVE_ITEM_FROM_GREMORYCASE // C1 4F:03 GS->CL, 20 bytes
{
	PBMSG_HEAD2 h;
	BYTE btStorageType;	// 4
	BYTE unk5;
	WORD wItemCode;	// 6
	BYTE btLevel;	// 8
	BYTE unk9[3];
	DWORD dwSerial;	// C
	DWORD dwRecvDate;	// 10
};

struct PMSG_GREMORYCASE_SENT_NOTICE // C1 4F:04 GS->CL
{
	PBMSG_HEAD2 h;
	BYTE btNoticeIndex;
};

struct PMSG_GREMORYCASE_OPEN_ANS // C1 4F:05 GS->CL
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

// DATASERVER (F4)

struct _stReqGremoryCaseItemList	// C1 F4:10, 30 bytes
{
	PBMSG_HEAD2 h;
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 4
	char szName[MAX_ACCOUNT_LEN+1];	// F
	WORD wIndex;	// 1A
	BYTE unk1C[2];
};

struct _stAnsGremoryCaseItemList	// C2 F4:10, 10 + Count * 64
{
	PWMSG_HEAD2 h;
	BYTE btResult;	// 5
	WORD wIndex;	// 6
	WORD wCount;	// 8
};

struct _stReqAddItemToGremoryCase	// C1 F4:00, 96 bytes (dump 140433560, IGC_GremoryCaseInsert)
{
	PBMSG_HEAD2 h;
	WORD wIndex;	// 4
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 6
	char szName[MAX_ACCOUNT_LEN+1];	// 11
	BYTE btStorageType;	// 1C
	BYTE btRewardSource;	// 1D
	BYTE btItemType;	// 1E
	BYTE unk1F;
	WORD wItemIndex;	// 20
	BYTE btLevel;	// 22
	BYTE btDurability;	// 23
	BYTE btSkill;	// 24
	BYTE btLuck;	// 25
	BYTE btOption;	// 26
	BYTE btSetOption;	// 27
	BYTE btItemOptionEx;	// 28
	BYTE btJewelOfHarmony;	// 29
	WORD wNewOption;	// 2A
	BYTE btBonusSocketOption;	// 2C
	BYTE btSocketOption[5];	// 2D
	BYTE btOptSlot[3];	// 32
	BYTE unk35[3];
	DWORD dwRecvDuration;	// 38 - seconds
	DWORD dwItemDuration;	// 3C - seconds
	INT64 i64RecvDate;	// 40
	INT64 i64RecvExpireDate;	// 48
	INT64 i64ItemExpireDate;	// 50
	INT64 i64ItemSerial;	// 58
};

struct _stAnsAddItemToGremoryCase	// C1 F4:00, 72 bytes (DataServer dump 140022AE0)
{
	PBMSG_HEAD2 h;
	WORD wIndex;	// 4
	BYTE btResult;	// 6
	BYTE btStorageType;	// 7
	BYTE btRewardSource;	// 8
	BYTE btItemType;	// 9
	WORD wItemIndex;	// A
	BYTE btLevel;	// C
	BYTE btDurability;	// D
	BYTE btSkill;	// E
	BYTE btLuck;	// F
	BYTE btOption;	// 10
	BYTE btSetOption;	// 11
	BYTE btItemOptionEx;	// 12
	BYTE btJewelOfHarmony;	// 13
	WORD wNewOption;	// 14
	BYTE btBonusSocketOption;	// 16
	BYTE btSocketOption[5];	// 17
	BYTE btOptSlot[3];	// 1C
	BYTE unk1F;
	DWORD dwSerial;	// 20
	BYTE unk24[4];
	INT64 i64RecvDate;	// 28
	INT64 i64RecvExpireDate;	// 30
	INT64 i64ItemExpireDate;	// 38
	INT64 i64ItemSerial;	// 40
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// SDK +0x48: request account echo
	char szName[MAX_ACCOUNT_LEN + 1];		// SDK +0x53: request character echo; reply94 bytes
};

// C2 7D:11 GS -> DS, 36 bytes (dump 1403CF790): harmony options of the personal store items of the Gremory Case
struct SDHP_REQ_GREMORYCASE_HARMONY_LOAD
{
	PWMSG_HEAD2 h;
	BYTE btPad05[3];
	int iUserIndex;	// 8
	BYTE btStorageType;	// C - 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// D
	char szName[MAX_ACCOUNT_LEN + 1];	// 18
	BYTE btPad23;
};

// C2 7D:11 DS -> GS, 44 bytes + 32 per item (DataServer DSExt_GremoryCaseHarmonyLoad)
struct SDHP_ANS_GREMORYCASE_HARMONY_LOAD
{
	PWMSG_HEAD2 h;
	BYTE btPad05[3];
	int iUserIndex;	// 8
	BYTE btStorageType;	// C
	BYTE btPad0D[3];
	int iCount;	// 10
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 14
	char szName[MAX_ACCOUNT_LEN + 1];	// 1F
	BYTE btPad2A[2];
};

struct SDHP_GREMORYCASE_HARMONY_ITEM	// 32 bytes
{
	BYTE btPos;	// 0 - GremoryCaseIndex
	BYTE btPad01[7];
	INT64 i64Serial;	// 8 - item serial
	BYTE btOpt1;	// 10
	BYTE btPad11;
	WORD wOpt1Value;	// 12
	BYTE btOpt2;	// 14
	BYTE btPad15;
	WORD wOpt2Value;	// 16
	BYTE btOpt3;	// 18
	BYTE btPad19;
	WORD wOpt3Value;	// 1A
	BYTE btPad1C[4];
};

// C2 55:07 GS -> CL (dump 1403CF870): harmony options of the Gremory Case items, PMSG_GREMORYCASE_HARMONY_ENTRY entries follow
struct PMSG_GREMORYCASE_HARMONY_LIST
{
	PWMSG_HEAD2 h;
	BYTE btStorageType;	// 5
	WORD wCount;	// 6
};

struct PMSG_GREMORYCASE_HARMONY_ENTRY	// 21 bytes
{
	WORD wItemCode;	// 0
	WORD wLevel;	// 2
	DWORD dwSerial;	// 4 - Gremory Case serial
	DWORD dwRecvDate;	// 8
	BYTE btOpt1;	// C
	WORD wOpt1Value;	// D
	BYTE btOpt2;	// F
	WORD wOpt2Value;	// 10
	BYTE btOpt3;	// 12
	WORD wOpt3Value;	// 13
};

// C1 F4:01 expire (UsedInfo 2), F4:02 receive, F4:04 delete (UsedInfo 3); 72 bytes (dump 1404373A0 / 140437CC0, IGC_GremoryCaseDelete)
struct _stReqUseItemGremoryCase
{
	PBMSG_HEAD2 h;
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 4
	char szName[MAX_ACCOUNT_LEN+1];	// F
	WORD wIndex;	// 1A
	BYTE btStorageType;	// 1C
	BYTE btItemType;	// 1D
	WORD wItemIndex;	// 1E
	BYTE btLevel;	// 20
	BYTE unk21[7];
	INT64 i64Serial;	// 28
	INT64 i64RecvDate;	// 30
	BYTE btUsedInfo;	// 38
	BYTE unk39[7];
	INT64 i64Param;	// 40 - returned in the answer
};

struct _stAnsUseItemGremoryCase	// C1 F4:01/02/04, 40 bytes (DataServer dump 140022E10)
{
	PBMSG_HEAD2 h;
	WORD wIndex;	// 4
	BYTE btResult;	// 6 - 0 ok
	BYTE btItemType;	// 7
	WORD wItemIndex;	// 8
	BYTE btLevel;	// A
	BYTE unkB[5];
	INT64 i64Serial;	// 10
	INT64 i64RecvDate;	// 18
	INT64 i64Param;	// 20
};
#pragma pack ()

static_assert(sizeof(GREMORYCASE_ITEM_DATA) == 64, "GREMORYCASE_ITEM_DATA must be 64 bytes");
static_assert(sizeof(SDHP_REQ_GREMORYCASE_HARMONY_LOAD) == 36, "SDHP_REQ_GREMORYCASE_HARMONY_LOAD must be 36 bytes");
static_assert(sizeof(SDHP_ANS_GREMORYCASE_HARMONY_LOAD) == 44, "SDHP_ANS_GREMORYCASE_HARMONY_LOAD must be 44 bytes");
static_assert(sizeof(SDHP_GREMORYCASE_HARMONY_ITEM) == 32, "SDHP_GREMORYCASE_HARMONY_ITEM must be 32 bytes");
static_assert(sizeof(PMSG_GREMORYCASE_HARMONY_LIST) == 8, "PMSG_GREMORYCASE_HARMONY_LIST must be 8 bytes");
static_assert(sizeof(PMSG_GREMORYCASE_HARMONY_ENTRY) == 21, "PMSG_GREMORYCASE_HARMONY_ENTRY must be 21 bytes");
static_assert(sizeof(PMSG_GREMORYCASE_ITEM) == 48, "PMSG_GREMORYCASE_ITEM must be 48 bytes");
static_assert(sizeof(PMSG_RECEIVE_GREMORYCASE_ITEM) == 52, "PMSG_RECEIVE_GREMORYCASE_ITEM must be 52 bytes");
static_assert(sizeof(_stReqGremoryCaseItemList) == 30, "_stReqGremoryCaseItemList must be 30 bytes");
static_assert(sizeof(_stReqAddItemToGremoryCase) == 96, "_stReqAddItemToGremoryCase must be 96 bytes");
static_assert(sizeof(_stReqUseItemGremoryCase) == 72, "_stReqUseItemGremoryCase must be 72 bytes");
static_assert(sizeof(_stAnsUseItemGremoryCase) == 40, "_stAnsUseItemGremoryCase must be 40 bytes");

// Reward to give (filled by events / bags / GM command)
struct _stGremoryCaseItem
{
	_stGremoryCaseItem()
	{
		this->btStorageType = 0;
		this->btRewardSource = 0;
		this->wItemID = 0;
		this->btItemLevel = 0;
		this->btItemDurability = 0;
		this->btItemSkill = 0;
		this->btItemLuck = 0;
		this->btItemOption = 0;
		this->btItemExcOption = 0;
		this->btItemSetOption = 0;
		this->btItemSocketCount = 0;
		this->btItemMainAttribute = 0;
		this->wMuunEvoItemType = 0;
		this->btMuunEvoItemIndex = 0;
		memset(this->btItemExcSlot, 0xFF, sizeof(this->btItemExcSlot));
	}

	BYTE btStorageType;
	BYTE btRewardSource;
	WORD wItemID;
	BYTE btItemLevel;
	BYTE btItemDurability;
	BYTE btItemSkill;
	BYTE btItemLuck;
	BYTE btItemOption;
	BYTE btItemExcOption;
	BYTE btItemSetOption;
	BYTE btItemSocketCount;	// pentagrams: 0 rolls the slots, 1..5 opens that many, GC_PENTAGRAM_NO_SLOTS none
	BYTE btItemMainAttribute;
	WORD wMuunEvoItemType;
	BYTE btMuunEvoItemIndex;
	BYTE btItemExcSlot[5];	// excellent options 6.. of the mastery gear (CItemOptionTypeMng::AddExcOption keeps them in the socket bytes), 0xFF empty
};

#define GC_PENTAGRAM_NO_SLOTS	0xFF	// _stGremoryCaseItem::btItemSocketCount: a pentagram without slots (LuaCreateItemBagItem 1400C39A0 count 0)

class CGremoryCase
{
public:
	CGremoryCase(void);
	virtual ~CGremoryCase(void);

	void Load(LPSTR szFile);
	void CheckGCPeriodProc(OBJECTSTRUCT * lpObj);	// dump 140439C70: every 60 s (gObjSecondProc) the expired rewards are asked to the DataServer

	void GDReqStorageItemList(int iIndex);
	void DGAnsStorageItemList(LPBYTE lpRecv);
	void GDReqAddItemToGremoryCase(int iIndex, _stGremoryCaseItem stItem, int iDaysToExpire);
	void GDReqAddItemToGremoryCaseOffline(char * szAccountID, char * szName, _stGremoryCaseItem stItem, int iDaysToExpire);	// dump 1404382B0 / 140433B00
	void GDReqInsertItem(int iIndex, BYTE btStorageType, BYTE btRewardSource, int iItemCode, BYTE btLevel, BYTE btDurability, BYTE btSkill,
		BYTE btLuck, BYTE btOption, BYTE btSetOption, BYTE btItemOptionEx, BYTE btJewelOfHarmony, WORD wNewOption, BYTE btBonusSocketOption,
		LPBYTE lpSocketOption, LPBYTE lpOptSlot, DWORD dwRecvDuration, DWORD dwItemDuration, INT64 i64ItemSerial);
	int GetRewardExpiryTime(int iType) { return (iType >= 0 && iType < MAX_GREMORYCASE_REWARD_TYPES) ? this->m_iRewardExpiryTime[iType] : 0; }
	int GetPersonalShopExpiryTime(int iType) { return (iType >= 0 && iType < MAX_GREMORYCASE_PSHOP_TYPES) ? this->m_iPersonalShopExpiryTime[iType] : 0; }
	void DGAnsAddItemToGremoryCase(_stAnsAddItemToGremoryCase * lpMsg, int iSize);
	void DGAnsReceiveItem(_stAnsUseItemGremoryCase * lpMsg);
	void DGAnsItemCreate(SDHP_ITEMCREATERECV * lpMsg);	// ItemSerialCreateRecv 232, dump 1403B80F0 case 0xE8
	void DGAnsExpireItem(_stAnsUseItemGremoryCase * lpMsg);	// F4:01, dump 140437550: the expired reward leaves the storage
	void GDReqHarmonyLoad(int iIndex);	// 7D:11, dump 1403CF790
	void DGAnsHarmonyLoad(LPBYTE lpRecv);	// 7D:11, dump 1403CF870 -> client 55:07
	void DGAnsDeleteItem(_stAnsUseItemGremoryCase * lpMsg);	// F4:04, dump 140437DD0: only logs

	void GCSendStorageItemList(int iIndex);
	void CGReqGetItemFromGremoryCase(PMSG_ADD_GREMORYCASE_ITEM_TO_INVENTORY_REQ * lpMsg, int iIndex);
	void CGReqOpenGremoryCase(int iIndex);

	bool IsWaitingItemReward(OBJECTSTRUCT * lpObj);	// dump 14043A1D0: other item interfaces wait for the Gremory Case item
	void SetWaitingItemReward(OBJECTSTRUCT * lpObj, bool bWaiting);	// dump 14043A1F0

private:
	int GetMaxItemCount(int iStorageType);
	bool MakeItem(GREMORYCASE_ITEM_DATA & Data, CItem & Item);
	void MakeClientItem(GREMORYCASE_ITEM_DATA & Data, PMSG_GREMORYCASE_ITEM & Item, DWORD dwNew);
	void GDReqUseItem(int iIndex, GREMORYCASE_ITEM_DATA & Data, BYTE btSubCode, BYTE btUsedInfo);
	void GDReqExpireItem(int iIndex, GREMORYCASE_ITEM_DATA & Data);	// dump 1404373A0: F4:01, used info 2
	void LogItem(const char * szTag, OBJECTSTRUCT * lpObj, GREMORYCASE_ITEM_DATA & Data, bool bItemExpire);	// "[GI][DBReqGCItem...]" of dump 140433560 / 140439C70 / 140437550 / 1404366C0
	void InsertItemToInventory(OBJECTSTRUCT * lpObj, GREMORYCASE_ITEM_DATA & Data, time_t lExpireDate);	// dump 140438810: personal store item with its own serial
	void GDReqItemCreate(OBJECTSTRUCT * lpObj, GREMORYCASE_ITEM_DATA & Data, time_t lExpireDate);	// dump 140438490: any other reward, created by the DataServer
	void InsertItem(OBJECTSTRUCT * lpObj, CItem & Item, time_t lExpireDate, const char * szFunc);	// insertion of 140438810 and of ItemSerialCreateRecv 232
	void GCSendRemoveItem(int iIndex, GREMORYCASE_ITEM_DATA & Data);
	void GCSendGetItemResult(int iIndex, BYTE btResult, GREMORYCASE_ITEM_DATA * lpData);
	void GCSendNotice(int iIndex, BYTE btNotice);
	void CheckIsInStorageItemAboutToExpire(int iIndex);
	void CheckIsStorageFull(int iIndex);

	int m_iRewardExpiryTime[MAX_GREMORYCASE_REWARD_TYPES];	// GremoryCase.xml RewardExpiryTime/General, seconds
	int m_iPersonalShopExpiryTime[MAX_GREMORYCASE_PSHOP_TYPES];	// RewardExpiryTime/PersonalShop
};

extern CGremoryCase g_GremoryCase;

#endif
