// CashShop.h: interface for the CItemShop class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_CASHSHOP_H__B57A9271_3D21_40E0_B132_82F87B122CB4__INCLUDED_)
#define AFX_CASHSHOP_H__B57A9271_3D21_40E0_B132_82F87B122CB4__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "protocol.h"

#pragma pack(1)

#define MAX_CASHSHOP_EXC		9	// Exc tokens of a CashItem_Info.xml item (dump BYTE[9], 140311555)
#define MAX_CASHSHOP_SOCKET		5	// SocketInfo tokens (140311A15)
#define MAX_CASHSHOP_OPTSLOT	3	// OptSlotInfo tokens (140311E68)

// S22 CashItem_Info.xml Item (dump CItemShop::LoadItemInfo 140310EE0, ItemInfo of 0x5C bytes). The port keeps the Exc tokens
// as int, as the shop and Ruud store tokens of ItemDropControl::MakeBagExcOption / MakeBagSpecialOption
struct ITEMSHOP_ITEMINFO
{
	WORD	wGUID;
	WORD	wID;
	WORD	wItemGroup;
	WORD	wItemType;
	WORD	wItemLevel;	// VIP type of the VIP cards (Type 4)
	WORD	wItemDurability;	// ticket count of the Season Pass tickets (Type 5), the Ability Card count
	BYTE	btItemSkill;
	BYTE	btItemLuck;
	BYTE	btItemOption;
	int		iItemExc[MAX_CASHSHOP_EXC];	// -1 none, -2 random, -3;X X random options, else option IDs (special items: grade / guardian / artifact tokens)
	BYTE	btItemSetOption;
	BYTE	btItemSocketCount;	// 3 at most for the socket necklaces 20,39..42 (1406BE200)
	BYTE	btItemSocketInfo[MAX_CASHSHOP_SOCKET];	// final socket bytes, 0xFF none; any of them replaces the made sockets (140315200)
	BYTE	btItemOptSlotInfo[MAX_CASHSHOP_OPTSLOT];	// [0] min / [1] max option slots of the mastery pentagrams (default "0;0"), 0xFF none
	BYTE	btItemAttribute;	// Element, 0xFF random 1..5
	BYTE	btItemType;
	DWORD	dwItemPeriodTime;
	BYTE	btItemRank;	// errtel rank 1..5 (others: 1)
	char	szDescription[51];	// S22 Description (dump ItemInfo +0x29, 50 characters), sent to the DS with the purchase
};

struct ITEMSHOP_ITEMLIST
{
	BYTE	btGuid;
	WORD	wItemIndex;
	WORD	wItemSubIndex;
	WORD	wItemOptionSelect;
	WORD	wPackageID;
	BYTE	btCoinType;
	DWORD	wPrice;
	WORD	wItemInfoGUID;
	WORD	wItemInfoID;
	DWORD	ItemCategory;
	DWORD	ItemGoblinPoint;
	BYTE	btEnableForSale;
	BYTE	btEnableForGift;
	BYTE	btRandomItemPackage;
};

// Local correction: a purchase / gift sent to the DataServer and not answered yet. The dump gives the Goblin Points of the item
// and the castle tax with the request; they wait here for the success answer
#define CASHSHOP_PENDING_TIMEOUT	300000	// ms, only drops requests that never got an answer

struct ITEMSHOP_PENDING_PURCHASE
{
	char	szAccountID[11];
	bool	bGift;
	int		iID2;	// ItemInfo GUID / ID sent to the DataServer (first item of a package): a success answer returns them
	int		iID3;
	int		iGoblinPoint;
	int		iCastleTax;
	ULONGLONG	ullTick;
};

struct ITEMSHOP_PACKAGELIST
{
	BYTE	Guid;
	BYTE	PackageID;
	BYTE	ItemSeqNum;
	WORD	wItemInfoGUID;
	WORD	wItemInfoID;
};

struct PMSG_REQ_INGAMESHOPINIT
{
	PBMSG_HEAD2 h;
};

#pragma pack (1)
// S22 layout - dump 1403133A0 (C1 D2:01, 29 bytes)
struct PMSG_ANS_INGAMESHOP_POINT
{
	PBMSG_HEAD2 h;	// C1:D2:01
	BYTE btViewType;	// 4
	double dTotalCash;	// 5 (WCoin)
	double dReserved;	// D (always 0)
	double dGoblinPoint;	// 15
};
static_assert(sizeof(PMSG_ANS_INGAMESHOP_POINT) == 29, "PMSG_ANS_INGAMESHOP_POINT must be 29 bytes");

// S22 layout - dump 140313480 (C2 D2:0D / D2:0E): page header + up to 12 rows
#define CASHSHOP_INVENTORY_PAGE_ROWS	12

struct PMSG_CASHSHOP_INVENTORY_LIST
{
	PWMSG_HEAD2 h;	// C2:D2:0D (storage) / C2:D2:0E (gifts)
	int iPage;	// 5
	int iTotalPage;	// 9
	int iCount;	// D: rows in this packet
};

struct PMSG_CASHSHOP_INVENTORY_ITEM	// D2:0D row
{
	int UniqueCode;	// 0
	int AuthCode;	// 4
	int UniqueID1;	// 8
	int UniqueID2;	// C
	int UniqueID3;	// 10
	BYTE btReserved[8];	// 14
	BYTE btType;	// 1C (0x50)
};

struct PMSG_CASHSHOP_INVENTORY_GIFT	// D2:0E row
{
	int UniqueCode;	// 0
	int AuthCode;	// 4
	int UniqueID1;	// 8
	int UniqueID2;	// C
	int UniqueID3;	// 10
	BYTE btReserved[8];	// 14
	BYTE btType;	// 1C (0x50)
	char szGiftName[11];	// 1D
	char szMessage[40];	// 28
};
static_assert(sizeof(PMSG_CASHSHOP_INVENTORY_LIST) == 17, "PMSG_CASHSHOP_INVENTORY_LIST must be 17 bytes");
static_assert(sizeof(PMSG_CASHSHOP_INVENTORY_ITEM) == 29, "PMSG_CASHSHOP_INVENTORY_ITEM must be 29 bytes");
static_assert(sizeof(PMSG_CASHSHOP_INVENTORY_GIFT) == 80, "PMSG_CASHSHOP_INVENTORY_GIFT must be 80 bytes");
#pragma pack ()

#pragma pack (1)

struct PMSG_REQ_INGAMESHOPOPEN
{
	PBMSG_HEAD2 head;
	BYTE btShopOpenType;	// 4
};

struct PMSG_REQ_INGAMESHOP_INVENTORY
{
	PBMSG_HEAD2	h;
	int	PageIndex;
	BYTE InventoryType;
};

// main.exe 1.21.28.0 0x00ABCF10: no coin type (iSubIndex of CashItem_List.xml) in the request
struct PMSG_REQ_INGAMESHOP_ITEMBUY
{
	PBMSG_HEAD2	h;
	int ItemIndex;	// 4
	int Category;	// 8
	int ItemOpt;	// C: price number, 0 when the package has one price
	short ItemID;	// 10
};
static_assert(sizeof(PMSG_REQ_INGAMESHOP_ITEMBUY) == 18, "PMSG_REQ_INGAMESHOP_ITEMBUY must be 18 bytes");

struct PMSG_ANS_INGAMESHOP_ITEMBUY
{
	PBMSG_HEAD2 h;
	BYTE Result;
	int Unknown;
};

struct PMSG_ANS_INGAMESHOP_ITEMGIFT
{
	PBMSG_HEAD2 h;
	BYTE Result;
	int Unknown;
};

struct PMSG_REQ_INGAMESHOP_ITEMUSE
{
	PBMSG_HEAD2	h;
	int UniqueCode;
	int AuthCode;
	WORD ItemID;
	BYTE Unk;
};

struct PMSG_ANS_INGAMESHOP_ITEMUSE
{
	PBMSG_HEAD2	h;
	BYTE result;
};


#pragma pack ()

#pragma pack (1)
// main.exe 1.21.28.0 0x00AC467E: no item code and no coin type, the fourth value is always 0
struct PMSG_REQ_CASHITEM_GIFT
{
	PBMSG_HEAD2 h;
	int ItemIndex;	// 4
	int Category;	// 8
	int ItemOpt;	// C
	int UNK;	// 10
	char szName[11];	// 14
	char szText[40];	// 1F
};
static_assert(sizeof(PMSG_REQ_CASHITEM_GIFT) == 71, "PMSG_REQ_CASHITEM_GIFT must be 71 bytes");
#pragma pack ()
#pragma pack ()

// D2:10 search of the cash shop storage (S) or gift list by item name, pages of 12 (dump 140313250 / 1403C6990 / 140313810)
#define CASHSHOP_SEARCH_PAGE_SIZE	12
#define CASHSHOP_SEARCH_MAX_ITEM	100	// DS dump 14001BC50
#define CASHSHOP_SEARCH_TEXT_LEN	51

enum CASHSHOP_SEARCH_TYPE
{
	CASHSHOP_SEARCH_STORAGE = 1,
	CASHSHOP_SEARCH_GIFT = 2,
};

#pragma pack (1)
struct PMSG_REQ_CASHSHOP_INVENTORY_SEARCH	// C1 D2:10, 60 bytes (dump 140313250)
{
	PBMSG_HEAD2 h;
	BYTE btPage;	// 4 - 1..
	BYTE btPad[3];	// 5
	char cStorage;	// 8 - 'S' storage, any other gifts
	char szSearch[CASHSHOP_SEARCH_TEXT_LEN];	// 9
};

struct SDHP_REQ_CASHSHOP_INVENTORY_SEARCH	// C1 DD:00 to the DataServer, 70 bytes (dump 1403C6990, DS 14001BC50 WZ_IBS_GetItemsListSearch)
{
	PBMSG_HEAD2 h;
	WORD wIndex;	// 4
	BYTE btInventoryType;	// 6 - CASHSHOP_SEARCH_TYPE
	BYTE btPage;	// 7
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char szSearch[CASHSHOP_SEARCH_TEXT_LEN];	// 13
};

struct SDHP_CASHSHOP_SEARCH_ITEM	// 76 bytes (DS 14001BC50)
{
	int iUniqueCode;	// 0
	int iAuthCode;	// 4
	int iUniqueID1;	// 8
	int iUniqueID2;	// C
	int iUniqueID3;	// 10
	BYTE btInventoryType;	// 14
	char szGiftName[11];	// 15
	char szMessage[41];	// 20
	BYTE btPad[3];	// 49
};

struct SDHP_ANS_CASHSHOP_INVENTORY_SEARCH	// C2 DD:00 from the DataServer, 80 + 76 * count (DS 14001BC50, GS 1403C6A80)
{
	PWMSG_HEAD2 h;
	BYTE btPad;	// 5
	WORD wIndex;	// 6
	BYTE btInventoryType;	// 8
	BYTE btPage;	// 9
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// A
	char szSearch[CASHSHOP_SEARCH_TEXT_LEN];	// 15
	int iResult;	// 48
	int iCount;	// 4C
};

struct PMSG_CASHSHOP_SEARCH_LIST	// C2 D2:10 storage / D2:16 gifts, 68 + count * entry (dump 140313810)
{
	PWMSG_HEAD2 h;
	BYTE btReserved[51];	// 5 - not filled by the dump
	int iPage;	// 38
	int iTotalPage;	// 3C
	int iCount;	// 40
};

struct PMSG_CASHSHOP_SEARCH_STORAGE_ITEM	// 29 bytes
{
	int iUniqueCode;	// 0
	int iAuthCode;	// 4
	int iUniqueID1;	// 8
	int iUniqueID2;	// C
	int iUniqueID3;	// 10
	BYTE btReserved[8];	// 14 - the dump leaves +18 unset
	BYTE btType;	// 1C - 'P'
};

struct PMSG_CASHSHOP_SEARCH_GIFT_ITEM	// 80 bytes
{
	int iUniqueCode;	// 0
	int iAuthCode;	// 4
	int iUniqueID1;	// 8
	int iUniqueID2;	// C
	int iUniqueID3;	// 10
	BYTE btReserved[8];	// 14
	BYTE btType;	// 1C - 'P'
	char szGiftName[11];	// 1D
	char szMessage[40];	// 28
};
#pragma pack ()

static_assert(sizeof(PMSG_REQ_CASHSHOP_INVENTORY_SEARCH) == 60, "PMSG_REQ_CASHSHOP_INVENTORY_SEARCH must be 60 bytes");
static_assert(sizeof(SDHP_REQ_CASHSHOP_INVENTORY_SEARCH) == 70, "SDHP_REQ_CASHSHOP_INVENTORY_SEARCH must be 70 bytes");
static_assert(sizeof(SDHP_CASHSHOP_SEARCH_ITEM) == 76, "SDHP_CASHSHOP_SEARCH_ITEM must be 76 bytes");
static_assert(sizeof(SDHP_ANS_CASHSHOP_INVENTORY_SEARCH) == 80, "SDHP_ANS_CASHSHOP_INVENTORY_SEARCH must be 80 bytes");
static_assert(sizeof(PMSG_CASHSHOP_SEARCH_LIST) == 68, "PMSG_CASHSHOP_SEARCH_LIST must be 68 bytes");
static_assert(sizeof(PMSG_CASHSHOP_SEARCH_STORAGE_ITEM) == 29, "PMSG_CASHSHOP_SEARCH_STORAGE_ITEM must be 29 bytes");
static_assert(sizeof(PMSG_CASHSHOP_SEARCH_GIFT_ITEM) == 80, "PMSG_CASHSHOP_SEARCH_GIFT_ITEM must be 80 bytes");

struct _VER_STRUCT
{
	WORD Ver1;
	WORD Ver2;
	WORD Ver3;
};

struct PMSG_SHOP_VERSION
{
	PBMSG_HEAD2 h;
	_VER_STRUCT ver;
};

struct GP_PERMONSTER_DATA
{
	WORD MonsterID;
	WORD MapNumber;
	WORD Coins;
	WORD CoinType;
	int StatGain;	// +8 free stat points of the kill (dump loader 140312C6C)
	int StatGainProbability;	// +12, %
};

enum CASH_SHOP_ITEM_USE_RESULT
{
	CS_USE_ITEM_SUCCESS = 0x00,
	CS_USE_ITEM_NOT_EXISTS = 0x01,
	CS_USE_ITEM_CANNOT_USE = 0x02,
	CS_USE_ITEM_TICKET_ERROR = 0x03,
	CS_USE_ITEM_INTERNAL_ERROR = 0x04,
	CS_USE_ITEM_ALREADY_USING = 0x07,	// main.exe 1.21.28.0: "You are already using the item."
	CS_USE_ITEM_CANNOT_USE_SELECTED = 0x16	// main.exe 1.21.28.0: "Cannot use the selected item."
};

class CItemShop
{

public:

  	CItemShop();
	virtual ~CItemShop();

	void Initialize();
	void LoadItemInfo(LPSTR pchFilename);
	void LoadItemList(LPSTR pchFilename);
	void LoadPackages(LPSTR pchFilename);
	void LoadGPMonsterData(LPSTR pchFilename);
	void LoadShopOption(LPSTR pchFilename);
	void CashShopOptioNReload();
	BOOL AddUser(LPOBJ lpObj);
	BOOL CGCashShopOpen(LPOBJ lpObj, PMSG_REQ_INGAMESHOPOPEN* lpMsg);
	BOOL CGCashPoint(LPOBJ lpObj);
	void CGCashItemBuy(LPOBJ lpObj, PMSG_REQ_INGAMESHOP_ITEMBUY* lpMsg);
	void GCCashItemBuy(LPOBJ lpObj, int ID1, int ID2, int ID3, int Result);
	void GCCashPoint(LPOBJ lpObj);
	void CGCashItemGift(LPOBJ lpObj, PMSG_REQ_CASHITEM_GIFT* lpMsg);
	void GCCashItemGift(LPOBJ lpObj, int ID1, int ID2, int ID3, int Result);
	void GCCashItemBuyResult(LPOBJ lpObj, BYTE btResult);
	void AddPendingPurchase(LPOBJ lpObj, bool bGift, int iID2, int iID3, int iGoblinPoint, int iCastleTax);
	void FinishPendingPurchase(int aIndex, const char * szAccountID, bool bGift, int iID2, int iID3, int iResult);
	BOOL CGCashInventoryItemCount(LPOBJ lpObj, PMSG_REQ_INGAMESHOP_INVENTORY* lpMsg);
	void GCCashInventoryItemCount(LPOBJ lpObj, LPBYTE lpRecv);
	void CGCashInventoryItemUse(LPOBJ lpObj, PMSG_REQ_INGAMESHOP_ITEMUSE* lpMsg);
	void GCCashInventoryItemUse(LPOBJ lpObj, int Result, int UniqueCode, int AuthCode, int ID1, int ID2, int ID3);
	void GCShopVersion(LPOBJ lpObj);
	void CGReqInventorySearch(LPOBJ lpObj, PMSG_REQ_CASHSHOP_INVENTORY_SEARCH * lpMsg);	// D2:10, dump 140313250
	void DGAnsInventorySearch(SDHP_ANS_CASHSHOP_INVENTORY_SEARCH * lpMsg);	// DataServer DD:00, dump 140313810
	BOOL CheckPeriodItemUsed(LPOBJ lpObj, int iItemCode);
	BOOL CheckPeriodItem(int iItemCode);
	bool UsePackage(LPOBJ lpObj, int PackageID);
	LPBYTE GetItemList(int iCategory, int iPageCount);
	void AddCoin(LPOBJ lpObj, char EventType);
	void AddGPMonster(LPOBJ lpMonsterObj);
	void Run();
	bool GetRandomItemFromPackage(int PackageID, int & GUID, int & ID);
	std::vector<ITEMSHOP_ITEMLIST>::iterator FindItemInList(int iIndex, int iOption, int iCategory);

private:

	bool bIsCashShop;
	bool bIsGiftSystem;

	int iCashItemCount;	// 4
	int iPackItemCount;
	BOOL bCashItemListReload;	// C
	std::map<int, ITEMSHOP_ITEMINFO> MapItemInfo;
	std::vector<ITEMSHOP_ITEMLIST> VecItemList;	// 20
	std::vector<ITEMSHOP_PACKAGELIST> VecPackageList;
	std::vector<GP_PERMONSTER_DATA> VecGpMonster;
	std::vector<ITEMSHOP_PENDING_PURCHASE> VecPendingPurchase;	// in request order
	CRITICAL_SECTION critPendingPurchase;	// requests come from the IOCP workers, answers from the DataServer socket

	int	ItemVer1;
	int ItemVer2;
	int ItemVer3;

	int BannerVer1;
	int BannerVer2;
	int BannerVer3;

	int GoblinSystem;
	int GoblinAddCoin;
	int GoblinTime;
	BYTE GoblinCoinType;

	bool IsCoinAdder;
	BYTE CoinAdderType;
	int CoinAddBC;
	int CoinAddDS;
	int CoinAddCC;
	int CoinAddCW;
	int CoinAddNM;
	int CoinAddIT;
	int CoinAddHatchery;
	int CoinAddDG;
	int CoinAddIF;
	int CoinAddKundun;
	int CoinAddMedusa;

	HANDLE hGoblinThread;

	bool CheckBuyCondition(LPOBJ lpObj, int ItemCode);
};

extern CItemShop g_CashShop;

BOOL IsCashItem(int iItemCode);
BOOL IsPremiumItem(int iItemCode);

#endif // !defined(AFX_CASHSHOP_H__B57A9271_3D21_40E0_B132_82F87B122CB4__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

