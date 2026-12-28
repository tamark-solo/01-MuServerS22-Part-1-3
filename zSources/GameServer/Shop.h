//////////////////////////////////////////////////////////////////////
// Shop.h
#ifndef ___SHOP_H
#define ___SHOP_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "zzzitem.h"

#define MAX_ITEM_IN_SHOP 120
#define MAX_SHOP_TAB 5	// S22 Shops\*.xml <Tab> (dump CShop, 82560 bytes of items per tab)
#define MAX_SHOP_TAB_NAME 32

// S22 shop: up to 5 tabs of 8x15 items; the client asks the item list of a tab (C2S_SHOP_OPEN, dump 140620C40)
class CShop
{

public:

	CShop();
	virtual ~CShop();

	void Init();
	BOOL LoadShopItem(char* filename);
	int InsertItem(int tab, int type, int index, int level, int dur, int op1, int op2, int op3, const int * lpExcTokens, int setop, int socketcount, int elemental, int serial);
	int InentoryMapCheck(int tab, int sx, int sy, int width,  int height);
	int GetItemCount();

public:

	BYTE ShopInventoryMap[MAX_SHOP_TAB][MAX_ITEM_IN_SHOP];
	int ItemCount[MAX_SHOP_TAB];
	CItem m_item[MAX_SHOP_TAB][MAX_ITEM_IN_SHOP];
	BYTE SendItemData[MAX_SHOP_TAB][MAX_ITEM_IN_SHOP*(MAX_ITEM_INFO+1)];
	int SendItemDataLen[MAX_SHOP_TAB];
	int TabCount;	// dump CShop +48 (vector of the tab names): the tabs with items
	char TabName[MAX_SHOP_TAB][MAX_SHOP_TAB_NAME];	// <Tab Name>
	int FixedPrice;	// <Shop Price>: zen for each item of the shop, 0 = the price of the item (not in the dump, for the test shop)
};

#pragma pack (1)
#define MAX_SHOP_EXC	9	// Exc tokens of a shop item

// C1:A0 client -> GameServer: item list of a shop tab (dump 140620C40; client main CGFxNpcShop onClickBtnTab 0x94F5A8, 7 bytes)
struct PMSG_REQ_SHOP_ITEM_LIST
{
	PBMSG_HEAD h;
	BYTE btUnk3;	// 3 - the client sends 5, not read
	BYTE btNpcIndexH;	// 4
	BYTE btNpcIndexL;	// 5
	BYTE btTab;	// 6 - 1..5
};

// C2:31 GameServer -> client: items of a shop tab, 7 bytes + btCount x (position + 15 item bytes); the client main (0x1039464) sets the
// current tab when btTab != 0
struct PMSG_SHOP_ITEM_LIST
{
	PWMSG_HEAD h;
	BYTE btType;	// 4 - 0 shop
	BYTE btCount;	// 5
	BYTE btTab;	// 6 - 1..5
};

// C3:A7 GameServer -> client: answer of the talk to a shop NPC (dump 1405DAE50, emulated) or of HuntShopCMD (dump ManagementProc 458),
// 13 bytes + 32 per tab name for the mobile client. The client main opens CGFxNpcShop with btTabCount tabs (SetAvailableTabs)
struct PMSG_COMMAND_SHOP_TALK
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3 - 0 shop
	BYTE btReserved[7];	// 4
	BYTE btTabCount;	// 11
	BYTE btSpeedServer;	// 12: 1 on a SpeedServer (GameServer.ini ServerEventType 2, dump 1405DBA2B..1405DBA53)
};
#pragma pack ()

static_assert(sizeof(PMSG_SHOP_ITEM_LIST) == 7, "PMSG_SHOP_ITEM_LIST size");
static_assert(sizeof(PMSG_COMMAND_SHOP_TALK) == 13, "PMSG_COMMAND_SHOP_TALK size");

#define MAX_SHOP_TEXT			300	// <TextList> IDs 0..299 (dump CShopMng::LoadShopList_2)
#define MAX_SHOP_TEXT_LEN		60
#define MAX_SHOP_SPEAK_TEXT		3	// SpeakTexts of a shop

struct SHOP_SPEAK_TEXT
{
	int		iTextID;
	char	szText[MAX_SHOP_TEXT_LEN+1];
};

struct SHOP_DATA
{
	int		iNpcIndex;
	BYTE	btMapNumber;
	BYTE	btPosX;
	BYTE	btPosY;
	BYTE	btDir;
	BYTE	btOnlyForGameMaster;
	BYTE	btGuildMaster;	// +9: Flags shop of the Guild Master (241), its NPC comes from the monster spawn
	int		iReqVipType;	// -1 = any
	BYTE	btBattleCoreShop;
	int		iSpeakTextCount;
	SHOP_SPEAK_TEXT SpeakText[MAX_SHOP_SPEAK_TEXT];	// +16
	int		iSpeakInterval;	// +32
	int		iLastSpeakText;	// +36
	BYTE	btRandomText;	// +40
	ULONGLONG dwLastSpeakTime;	// +72
	CShop	m_ShopData;
};

class CShopMng
{
	
public:

	CShopMng();
	virtual ~CShopMng();

	void LoadShopList(char* filename);
	SHOP_DATA * GetShop(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpNpc, bool bCommand = false, int iTab = 0);	// dump 14063AD50 (bCommand: HuntShopCMD shop, iTab: the tab that must have items)
	void OpenCommandShop(OBJECTSTRUCT * lpObj);	// dump ManagementProc 458 (HuntShopCMD)
	void GCShopOpenSend(OBJECTSTRUCT * lpObj, SHOP_DATA * lpShopData);	// talk answer with the tabs + item list of tab 1 (dump 1405DAE50 / ManagementProc 458)
	void CGReqShopItemList(PMSG_REQ_SHOP_ITEM_LIST * lpMsg, int aIndex);
	void SetShopNpcs();
	void SendShopPrices(OBJECTSTRUCT * lpObj, SHOP_DATA * lpShopData);	// jewel prices the client shows in a shop with a fixed price
	void NpcSpeakProc(OBJECTSTRUCT * lpNpc);

private:
	
	SHOP_DATA * FindShop(OBJECTSTRUCT * lpNpc);

	std::vector<SHOP_DATA*> m_vecShopData;
	char m_szText[MAX_SHOP_TEXT][MAX_SHOP_TEXT_LEN+1];	// <TextList>
};

extern CShopMng g_ShopMng;

#define MAX_RESTORE_ITEM	5	// S22 CRestoreSoldItem: sold items kept per character (DataServer RestoreInventory, 5 x 46 bytes)

struct PMSG_SHOP_REBUY_LIST_ANS
{
	PWMSG_HEAD2 h;
	BYTE btResult;
	BYTE btCount;
};

#pragma pack (1)
struct SHOP_REBUY_LIST_ITEM
{
	int iLeftTime;
	BYTE btItemInfo[MAX_ITEM_INFO];
	WORD wItemCount;
	DWORD dwItemPrice;
	BYTE btItemNumber;
};
#pragma pack ()

struct PMSG_REQ_REBUY_ITEM
{
	PBMSG_HEAD2 h;
	BYTE btItemIndex;
	DWORD dwLeftTime;
	DWORD dwItemPrice;
	WORD wItemCode;
	BYTE btItemNumber;
};

struct PMSG_ANS_REBUY_ITEM
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

#pragma pack (1)
struct RESTORE_ITEM_DB
{
	BYTE btRemoved;	// 0
	BYTE btExpired;	// 1
	DWORD dwPrice;	// 2
	INT64 i64ExpireTime;	// 6
	BYTE dbItem[MAX_DBITEM_INFO];	// E
};

// C2:6F:00 GameServer -> DataServer (dump 14047EF60, DataServer dump 1400217B0)
struct SDHP_REQ_RESTORE_ITEM_LIST
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int iIndex;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// C
	char szName[MAX_ACCOUNT_LEN+1];	// 17
	BYTE unk22[2];
};

// C2:6F:00 DataServer -> GameServer (dump 14047F0B0)
struct SDHP_ANS_RESTORE_ITEM_LIST
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int iIndex;	// 8
	BYTE btResult;	// C
	RESTORE_ITEM_DB Item[MAX_RESTORE_ITEM];	// D
	BYTE unkF3;
};

// C2:6F:01 GameServer -> DataServer (dump 14047FC50, DataServer dump 140021880)
struct SDHP_REQ_RESTORE_ITEM_SAVE
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int iIndex;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// C
	char szName[MAX_ACCOUNT_LEN+1];	// 17
	RESTORE_ITEM_DB Item[MAX_RESTORE_ITEM];	// 22
};
#pragma pack ()

static_assert(sizeof(RESTORE_ITEM_DB) == 46, "RESTORE_ITEM_DB must be 46 bytes");
static_assert(sizeof(SDHP_REQ_RESTORE_ITEM_LIST) == 36, "SDHP_REQ_RESTORE_ITEM_LIST must be 36 bytes");
static_assert(sizeof(SDHP_ANS_RESTORE_ITEM_LIST) == 244, "SDHP_ANS_RESTORE_ITEM_LIST must be 244 bytes");
static_assert(sizeof(SDHP_REQ_RESTORE_ITEM_SAVE) == 264, "SDHP_REQ_RESTORE_ITEM_SAVE must be 264 bytes");

struct USER_RESTORE_ITEM
{
	USER_RESTORE_ITEM()
	{
		this->Clear();
	}

	void Clear()
	{
		this->btRemoved = 0;
		this->btExpired = 0;
		this->dwPrice = 0;
		this->i64ExpireTime = 0;
		this->Item.Clear();
		this->iTimeKey = 0;
	}

	BYTE btRemoved;
	BYTE btExpired;
	DWORD dwPrice;
	INT64 i64ExpireTime;
	CItem Item;
	int iTimeKey;	// left time sent with the list, checked when the item is restored
};

class CCancelItemSale
{

public:

	CCancelItemSale();
	virtual ~CCancelItemSale();

	// S22 restore of sold items (dump CRestoreSoldItem, [RestoreItem] logs)
	void CGReqSoldItemList(int iIndex);
	void GCSendSoldItemList(int iIndex, BYTE btRefresh);
	void CGReqEndCancelItemSale(int iIndex);
	void CGReqReBuyItem(PMSG_REQ_REBUY_ITEM *lpMsg, int iIndex);

	bool IsRestorableItem(CItem * lpItem);
	bool IsRestorableEventItem(CItem * lpItem);	// dump 14047B8D0
	int GetRestoreItemCount(CItem * lpItem);	// dump 14047C980: item count of the rebuy list (-1 none)
	bool RegisterSoldItem(int iIndex, int iPos, DWORD dwSellPrice, bool bEventInventory = false);	// dump 14047B980 (r9b = event inventory)

	void GDReqSoldItemList(int iIndex);
	void DGAnsSoldItemList(SDHP_ANS_RESTORE_ITEM_LIST * lpMsg);
	void GDReqSaveSoldItemList(struct OBJECTSTRUCT * lpObj);

private:
	void ClearSlot(struct OBJECTSTRUCT * lpObj, int iSlot, bool bDeletePentagramInfo);
	void LogRestoreItemSlot(struct OBJECTSTRUCT * lpObj, int iSlot);	// dump 14047D0DC / 14047D577: RILIST_EX log of a slot the list clears
	void PayReBuyPrice(struct OBJECTSTRUCT * lpObj, int iSlot);	// dump 14047DF46: zen of a restored slot (at least 0) and clear of the slot
};

extern CCancelItemSale g_CancelItemSale;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

