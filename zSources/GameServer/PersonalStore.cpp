//////////////////////////////////////////////////////////////////////
// PersonalStore.cpp
#include "stdafx.h"
#include "MapAttribute.h"
#include "ItemRestriction.h"
#include "PersonalStore.h"

static_assert(sizeof(SDHP_REQ_PSTORE_HARMONY_INFO) == 28, "SDHP_REQ_PSTORE_HARMONY_INFO");
static_assert(sizeof(SDHP_ANS_PSTORE_HARMONY_INFO) == 32, "SDHP_ANS_PSTORE_HARMONY_INFO");
static_assert(sizeof(PSTORE_HARMONY_INFO) == 32, "PSTORE_HARMONY_INFO");
static_assert(sizeof(PMSG_REQ_PSTORE_HARMONY_INFO) == 16, "PMSG_REQ_PSTORE_HARMONY_INFO");
static_assert(sizeof(PMSG_PSTORE_HARMONY_LIST) == 17, "PMSG_PSTORE_HARMONY_LIST");
static_assert(sizeof(PMSG_PSTORE_HARMONY_ENTRY) == 11, "PMSG_PSTORE_HARMONY_ENTRY");
static_assert(sizeof(PMSG_PSTORE_HARMONY_OFFER) == 26, "PMSG_PSTORE_HARMONY_OFFER");
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "configread.h"
#include "DSProtocol.h"
#include "SProtocol.h"
#include "CashShop.h"
#include "GremoryCase.h"
#include "MuunSystem.h"
#include "PentagramSystem.h"
#include "DarkSpirit.h"
#include "IniReader.h"
#include "ProtocolCodes.h"
#include "ItemSocketOptionSystem.h"
#include "StaticOptionSystem.h"
#include "ItemOptionTypeMng.h"
#include "GMMng.h"
#include "OfflineLevelling.h"

CPersonalStore g_PersonalStore;

CPersonalStore::CPersonalStore()
{
	this->m_bEnable = false;
	this->m_btCoinType = PSTORE_COIN_ZEN;

	for (int i = 0; i < 3; i++)
	{
		this->m_fTaxRate[i] = 0.0f;
		this->m_iMaxTaxValue[i] = 0;
	}

	this->m_bOnlineNonSafeZoneTrading = false;
	this->m_bOffTradeNonSafeZoneTrading = false;
	this->m_bAllowMuunItems = false;
}

CPersonalStore::~CPersonalStore()
{
}

// Common.ini [PersonalStore]
void CPersonalStore::LoadConfig(LPSTR szFile)
{
	CIniReader ReadCommon(szFile);

	this->m_bEnable = ReadCommon.ReadInt("PersonalStore", "Enable", 1) != 0;	// dump byte 14135D21A, tested != 0 (140539B16)
	this->m_fTaxRate[0] = ReadCommon.ReadFloat("PersonalStore", "ZenTaxRate", 0.01f);
	this->m_fTaxRate[1] = ReadCommon.ReadFloat("PersonalStore", "BlessTaxRate", 0.03f);
	this->m_fTaxRate[2] = ReadCommon.ReadFloat("PersonalStore", "SoulTaxRate", 0.03f);
	this->m_iMaxTaxValue[0] = ReadCommon.ReadInt("PersonalStore", "ZenMaxTaxValue", 1999999999);
	this->m_iMaxTaxValue[1] = ReadCommon.ReadInt("PersonalStore", "BlessMaxTaxValue", 50);
	this->m_iMaxTaxValue[2] = ReadCommon.ReadInt("PersonalStore", "SoulMaxTaxValue", 50);
	this->m_bOnlineNonSafeZoneTrading = ReadCommon.ReadInt("PersonalStore", "OnlineNonSafeZoneTrading", 0) == 1;
	this->m_bOffTradeNonSafeZoneTrading = ReadCommon.ReadInt("PersonalStore", "OffTradeNonSafeZoneTrading", 0) == 1;
	this->m_bAllowMuunItems = ReadCommon.ReadInt("PersonalStore", "AllowMuunItems", 0) == 1;

	for (int i = 0; i < 3; i++)
	{
		if (this->m_fTaxRate[i] < 0.0f || this->m_fTaxRate[i] >= 1.0f)
		{
			this->m_fTaxRate[i] = 0.0f;
		}
	}
}

// ExDataServer login answer (dump 14046DB70)
void CPersonalStore::SetCoinType(BYTE btCoinType)
{
	this->m_btCoinType = (btCoinType <= PSTORE_COIN_RUUD) ? btCoinType : PSTORE_COIN_ZEN;
}

// S22 IGC.GameServer_R_dump.exe sub_14046C000 / sub_14046C930 / sub_140468A40.
// Local integration validates the object before binding and waits for Gremory
// data used by store operations; no incomplete PlayerData is dereferenced.
bool CPersonalStore::CheckUser(int aIndex, bool bCheckTransaction)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || gObjIsConnectedGP(aIndex) == FALSE || lpObj->m_PlayerData->m_bPStoreLoaded == false || lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false)
	{
		return false;
	}

	if (bCheckTransaction == true && lpObj->m_PlayerData->m_bPStoreTransaction == true)
	{
		return false;
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_14046DAB0. Local index/PlayerData
// boundary; retain the existing transaction flag and true/false semantics.
void CPersonalStore::SetTransaction(int aIndex, bool bState)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData != NULL)
	{
		lpObj->m_PlayerData->m_bPStoreTransaction = bState;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14046DA90. Local missing-object
// boundary, without changing the stored transaction flag contract.
bool CPersonalStore::IsTransaction(LPOBJ lpObj)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return false;
	}

	return lpObj->m_PlayerData->m_bPStoreTransaction;
}

// dump 14046DAD0
bool CPersonalStore::CheckOffTradeZone(int aIndex, BYTE btOffTrade)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (MAX_MAP_RANGE(lpObj->MapNumber) == FALSE || g_MapAttr.IsPShopOpenAllowed(lpObj->MapNumber) == false)
	{
		return false;
	}

	if (btOffTrade == 1 && (lpObj->MapNumber >= MAX_NUMBER_MAP || g_ConfigRead.offtrade.Maps[lpObj->MapNumber] == FALSE))
	{
		return false;
	}

	if ((btOffTrade == 1) ? this->m_bOffTradeNonSafeZoneTrading : this->m_bOnlineNonSafeZoneTrading)
	{
		return true;
	}

	return (MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y) & 1) == 1;
}

// dump 14046DE60: asked price minus the tax
int CPersonalStore::GetTaxedPrice(int iPrice, int iType)
{
	if (iType < 0 || iType > 2 || iPrice <= 0)
	{
		return iPrice;
	}

	int iTax = (int)floor(iPrice * this->m_fTaxRate[iType] + 0.5f);

	if (iTax > this->m_iMaxTaxValue[iType])
	{
		iTax = this->m_iMaxTaxValue[iType];
	}

	return iPrice - iTax;
}

// dump 14046DE20: Gremory Case slots needed for a jewel amount
int CPersonalStore::GetStackSlots(int iItemCode, int iCount)
{
	if (iCount <= 0)
	{
		return 0;
	}

	int iStack = ItemAttribute[iItemCode].ItemOverlap;

	if (iStack <= 0)
	{
		iStack = 1;
	}

	return (iCount + iStack - 1) / iStack;
}

// dump 1406925F0
int CPersonalStore::GetItemStackCount(int aIndex, int iItemCode)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iCount = 0;

	for (int i = INVENTORY_BAG_START; i < MAIN_INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && lpObj->pInventory[i].m_Type == iItemCode)
		{
			iCount += (ItemAttribute[iItemCode].ItemOverlap > 1) ? (int)lpObj->pInventory[i].m_Durability : 1;
		}
	}

	return iCount;
}

// S22 IGC.GameServer_R_dump.exe sub_14046DB90. Local correction rejects
// negative costs instead of turning the subsequent debit into a credit.
bool CPersonalStore::CheckBuyerPrice(int aIndex, int iZen, int iBless, int iSoul)
{
	if (iZen < 0 || iBless < 0 || iSoul < 0)
	{
		return false;
	}

	if (iZen > 0 && this->AddCurrency(aIndex, this->m_btCoinType, -iZen, true) == false)
	{
		return false;
	}

	if (this->GetItemStackCount(aIndex, ITEMGET(14,13)) < iBless)
	{
		return false;
	}

	return this->GetItemStackCount(aIndex, ITEMGET(14,14)) >= iSoul;
}

// currency of the store: zen and ruud are kept on the character, wcoin / goblin points through the cash shop
// (dump 1402D3610 / 1402D3700 / 1402D3860 / 140619520)
bool CPersonalStore::AddCurrency(int aIndex, BYTE btCoinType, int iAmount, bool bCheckOnly)
{
	LPOBJ lpObj = &gObj[aIndex];
	INT64 i64Value = 0;
	INT64 i64Max = 0x7FFFFFFF;

	switch (btCoinType)
	{
		case PSTORE_COIN_ZEN:		i64Value = lpObj->m_PlayerData->Money; i64Max = MAX_ZEN; break;
		case PSTORE_COIN_WCOIN:		i64Value = lpObj->m_PlayerData->m_WCoinC; break;
		case PSTORE_COIN_GOBLINPOINT:	i64Value = lpObj->m_PlayerData->m_GoblinPoint; break;
		case PSTORE_COIN_RUUD:		i64Value = lpObj->m_PlayerData->Ruud; i64Max = 2000000000; break;
		default: return false;
	}

	if (i64Value + iAmount < 0 || i64Value + iAmount > i64Max)
	{
		return false;
	}

	if (bCheckOnly == true)
	{
		return true;
	}

	switch (btCoinType)
	{
		case PSTORE_COIN_ZEN:
			lpObj->m_PlayerData->Money += iAmount;
			GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
			break;

		case PSTORE_COIN_WCOIN:
			lpObj->m_PlayerData->m_WCoinC += iAmount;
			GDReqInGameShopPointAdd(aIndex, 0, (float)iAmount);
			break;

		case PSTORE_COIN_GOBLINPOINT:
			lpObj->m_PlayerData->m_GoblinPoint += iAmount;
			GDReqInGameShopPointAdd(aIndex, 1, (float)iAmount);
			break;

		case PSTORE_COIN_RUUD:
			{
				lpObj->m_PlayerData->Ruud += iAmount;
				GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, (iAmount > 0) ? iAmount : 0, iAmount > 0);
			}
			break;
	}

	return true;
}

void CPersonalStore::ItemToStoreItem(CItem & Item, PSTORE_ITEM & StoreItem)
{
	memset(&StoreItem, 0, sizeof(StoreItem));

	StoreItem.btType = Item.m_Type / MAX_SUBTYPE_ITEMS;
	StoreItem.wIndex = Item.m_Type % MAX_SUBTYPE_ITEMS;
	StoreItem.btLevel = (BYTE)Item.m_Level;
	StoreItem.btDurability = (BYTE)Item.m_Durability;
	StoreItem.btSkill = Item.m_Option1;
	StoreItem.btLuck = Item.m_Option2;
	StoreItem.btOption = Item.m_Option3;
	StoreItem.btExcOption = Item.m_NewOption;
	StoreItem.btSetOption = Item.m_SetOption;
	StoreItem.btOptionEx = Item.m_ItemOptionEx;
	StoreItem.btJewelOfHarmony = Item.m_JewelOfHarmonyOption;
	memcpy(StoreItem.btSocketOption, Item.m_SocketOption, sizeof(StoreItem.btSocketOption));
	StoreItem.btSocketBonus = Item.m_BonusSocketOption;
	memcpy(StoreItem.btOptSlot, Item.m_ExtOption, sizeof(StoreItem.btOptSlot));
	StoreItem.i64Serial = Item.m_Number;
	StoreItem.i64MuunExpireDate = 0;
}

void CPersonalStore::StoreItemToItem(PSTORE_ITEM_BASE & StoreItem, CItem & Item)
{
	int iType = ITEMGET(StoreItem.btType, StoreItem.wIndex);

	Item.Clear();
	Item.m_Level = StoreItem.btLevel;
	Item.m_Durability = StoreItem.btDurability;
	Item.m_JewelOfHarmonyOption = StoreItem.btJewelOfHarmony;
	Item.Convert(iType, StoreItem.btSkill, StoreItem.btLuck, StoreItem.btOption, StoreItem.btExcOption, StoreItem.btSetOption,
		StoreItem.btOptionEx, StoreItem.btSocketOption, StoreItem.btSocketBonus, 0, CURRENT_DB_VERSION);
	memcpy(Item.m_ExtOption, StoreItem.btOptSlot, sizeof(StoreItem.btOptSlot));
}

// dump 1406BB650
void CPersonalStore::StoreItemToByte(PSTORE_ITEM_BASE & StoreItem, LPBYTE lpBuf)
{
	CItem Item;

	this->StoreItemToItem(StoreItem, Item);
	ItemByteConvert(lpBuf, Item);
}

// dump 14046DC50: bought / withdrawn item to the Gremory Case personal store storage
void CPersonalStore::GiveItemToGremory(int aIndex, BYTE btPayType, PSTORE_ITEM & Item)
{
	DWORD dwItemDuration = 0;

	if (Item.i64MuunExpireDate != 0)
	{
		INT64 i64Left = Item.i64MuunExpireDate - time(NULL);
		dwItemDuration = (i64Left > 1) ? (DWORD)i64Left : 1;
	}

	g_GremoryCase.GDReqInsertItem(aIndex, GC_STORAGE_PERSONAL_STORE, btPayType, ITEMGET(Item.btType, Item.wIndex), Item.btLevel,
		Item.btDurability, Item.btSkill, Item.btLuck, Item.btOption, Item.btSetOption, Item.btOptionEx, Item.btJewelOfHarmony,
		Item.btExcOption, Item.btSocketBonus, Item.btSocketOption, Item.btOptSlot, g_GremoryCase.GetPersonalShopExpiryTime(btPayType),
		dwItemDuration, Item.i64Serial);

	g_Log.Add("[Personal Store][%s][%s] Item to Gremory Case (%d) Item:(%d,%d) Level:%d Serial:%I64d", gObj[aIndex].AccountID,
		gObj[aIndex].Name, btPayType, Item.btType, Item.wIndex, Item.btLevel, Item.i64Serial);
}

// seller payment in jewel bundles, inlined twice in DGAnsPersonalStoreBuyConfirmNotifySeller (dump 140467EE0, 140468186 /
// 1404682D4): full stacks with the overlap count as durability, then the rest. With an overlap of 1 the dump writes the byte of
// the whole jewel count as durability of every single jewel (140468366 / 140468511); we keep durability 0 for a non-stack item
void CPersonalStore::GiveStackToGremory(int aIndex, int iItemCode, int iCount)
{
	int iStack = ItemAttribute[iItemCode].ItemOverlap;

	if (iStack <= 1)
	{
		iStack = 1;
	}

	BYTE btSocket[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
	BYTE btOptSlot[3] = { 0xFF, 0xFF, 0xFF };

	while (iCount > 0)
	{
		int iBundle = (iCount > iStack) ? iStack : iCount;

		g_GremoryCase.GDReqInsertItem(aIndex, GC_STORAGE_PERSONAL_STORE, PSTORE_PAY_SELLER, iItemCode, 0, (iStack > 1) ? iBundle : 0,
			0, 0, 0, 0, 0, 0, 0, 0, btSocket, btOptSlot, g_GremoryCase.GetPersonalShopExpiryTime(PSTORE_PAY_SELLER), 0, 0);

		iCount -= (iStack > 1) ? iBundle : 1;
	}
}

// dump 14046DED0: the offer was refused, the items go back to their places
void CPersonalStore::RollbackOfferItems(int aIndex, int iCount, PSTORE_ITEM * lpItem, int * lpItemPos)
{
	LPOBJ lpObj = &gObj[aIndex];

	for (int i = 0; i < iCount && i < MAX_PSTORE_OFFER_ITEM; i++)
	{
		CItem Item;

		this->StoreItemToItem(lpItem[i], Item);
		Item.m_Number = lpItem[i].i64Serial;

		int iPos = lpItemPos[i];
		bool bResult = false;

		if (iPos > 0 && (iPos & 0x10000) != 0)
		{
			iPos &= ~0x10000;

			if (gObjMuunInventoryInsertItemPos(aIndex, Item, iPos) == iPos)
			{
				// dump 14046E0E3: the muun gets its period back, a set period muun with the date it was offered with
				INT64 i64MuunExpireDate = lpItem[i].i64MuunExpireDate;

				if (i64MuunExpireDate == 0)
				{
					if (g_CMuunSystem.IsMuunItem(Item.m_Type) == true && g_CMuunSystem.IsMuunExpireDate(Item.m_Type) == FALSE)
					{
						g_CMuunSystem.SetMuunItemAddPeriodData(lpObj, Item.m_Type, Item.m_Number);
					}
				}

				else if (i64MuunExpireDate > 0 && g_CMuunSystem.CheckMuunPeriodExpireDate((time_t)i64MuunExpireDate) == false)
				{
					g_CMuunSystem.SetMuunItemAddSetPeriodData(lpObj, Item.m_Type, Item.m_Number, (time_t)i64MuunExpireDate);
					g_CMuunSystem.GDReqMuunPeriodItemInfoInsert(lpObj, Item.m_Type, Item.m_Number,
						(DWORD)g_CMuunSystem.GetLeftDate((time_t)i64MuunExpireDate), (time_t)i64MuunExpireDate);
				}

				else
				{
					lpObj->pMuunInventory[iPos].SetMuunItemPeriodExpire();
				}

				GSProtocol.GCMuunInventoryItemOneSend(aIndex, iPos);
				bResult = true;
			}
		}
		else if (gObjInventoryInsertItemAtPos(aIndex, Item, (BYTE)iPos) == (BYTE)iPos)	// dump 140676070
		{
			GSProtocol.GCInventoryItemOneSend(aIndex, (BYTE)iPos);
			bResult = true;
		}

		if (bResult == false)
		{
			// no room left at its place: the item is kept in the Gremory Case
			this->GiveItemToGremory(aIndex, PSTORE_PAY_WITHDRAWN_ITEM, lpItem[i]);
		}

		g_Log.Add(bResult ? "[Personal Store][%s][%s] Rollback Offer Item: (%d,%d) Serial:%I64d" :
			"[Personal Store][%s][%s] Rollback Offer Item Error: (%d,%d) Serial:%I64d", lpObj->AccountID, lpObj->Name,
			lpItem[i].btType, lpItem[i].wIndex, lpItem[i].i64Serial);
	}
}

//////////////////////////////////////////////////////////////////////
// client -> GameServer

void CPersonalStore::CGReqPersonalStore(LPBYTE aRecv, int aIndex)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	BYTE btSubCode = 0x00;	// dump ProtocolCore 1405CD099: a C3 / C4 frame is dispatched as sub 00

	if (aRecv[0] == 0xC1)
	{
		btSubCode = aRecv[3];
	}
	else if (aRecv[0] == 0xC2)
	{
		btSubCode = aRecv[4];
	}

	switch (btSubCode)
	{
		case 0x00: this->CGReqStoreList(aIndex); break;	// dump 14046C000
		case 0x01: this->CGReqSaleList(aIndex); break;	// dump 14046C050
		case 0x02: this->CGReqSellerOffers((PMSG_REQ_PSTORE_SELLER *)aRecv, aIndex); break;	// dump 14046C270
		case 0x03: this->CGReqSearch((PMSG_REQ_PSTORE_SEARCH *)aRecv, aIndex); break;	// dump 14046C0A0
		case 0x04: this->CGReqOffer((PMSG_REQ_PSTORE_SELLER *)aRecv, aIndex); break;	// dump 14046C2D0
		case 0x05: this->CGReqBuy((PMSG_REQ_PSTORE_BUY *)aRecv, aIndex); break;	// dump 14046C340
		case 0x06: this->CGReqOwnOffers(aIndex); break;	// dump 14046C930
		case 0x07: this->CGReqOwnOffer((PMSG_REQ_PSTORE_OWN_OFFER *)aRecv, aIndex); break;	// dump 14046C990
		case 0x08: this->CGReqAddOffer((PMSG_REQ_PSTORE_ADD_OFFER *)aRecv, aIndex); break;	// dump 14046CA00
		case 0x09: this->CGReqWithdraw((PMSG_REQ_PSTORE_WITHDRAW *)aRecv, aIndex); break;	// dump 14046D5A0
		case 0x0A: this->CGReqState((PMSG_REQ_PSTORE_STATE *)aRecv, aIndex, 0); break;	// dump 14046C100
	}
}

// 7C:00 dump 14046C000 / 140465FD0
void CPersonalStore::CGReqStoreList(int aIndex)
{
	if (this->CheckUser(aIndex, false) == true)
	{
		this->GDReqList(aIndex, 0x04);
	}
}

// 7C:01 dump 14046C050 / 140466330
void CPersonalStore::CGReqSaleList(int aIndex)
{
	if (this->CheckUser(aIndex, false) == true)
	{
		this->GDReqList(aIndex, 0x05);
	}
}

// 7C:02 dump 14046C270 / 140466900
void CPersonalStore::CGReqSellerOffers(PMSG_REQ_PSTORE_SELLER * lpMsg, int aIndex)
{
	if (this->CheckUser(aIndex, true) == true)
	{
		this->GDReqSeller(aIndex, 0x07, lpMsg->szSeller, 0);
	}
}

// 7C:03 dump 14046C0A0 / 140466720
void CPersonalStore::CGReqSearch(PMSG_REQ_PSTORE_SEARCH * lpMsg, int aIndex)
{
	if (this->CheckUser(aIndex, false) == false)
	{
		return;
	}

	int iCount = lpMsg->iCount;

	if (iCount < 0 || iCount > MAX_PSTORE_SEARCH_ITEM)
	{
		return;
	}

	SDHP_REQ_PSTORE_SEARCH pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szSearch, lpMsg->szSearch, sizeof(pMsg.szSearch));
	pMsg.szSearch[MAX_PSTORE_SEARCH_NAME-1] = 0;
	pMsg.iCount = iCount;

	for (int i = 0; i < iCount; i++)
	{
		pMsg.wItemCode[i] = lpMsg->wItemCode[i];
	}

	int iSize = sizeof(pMsg) - sizeof(pMsg.wItemCode) + iCount * sizeof(WORD);

	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x06, iSize);
	wsExDbCli.DataSend((char *)&pMsg, iSize);
}

// 7C:04 dump 14046C2D0 / 140466D50
void CPersonalStore::CGReqOffer(PMSG_REQ_PSTORE_SELLER * lpMsg, int aIndex)
{
	if (this->CheckUser(aIndex, true) == true)
	{
		this->GDReqSeller(aIndex, 0x08, lpMsg->szSeller, lpMsg->btOfferIndex);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14046C340 (guards) and
// sub_1404672B0 (request). Local SDK ownership retains the exact request
// before send and releases it on queue rejection.
void CPersonalStore::CGReqBuy(PMSG_REQ_PSTORE_BUY * lpMsg, int aIndex)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (this->CheckUser(aIndex, false) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	char szSeller[MAX_ACCOUNT_LEN+1];

	memset(szSeller, 0, sizeof(szSeller));
	memcpy(szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);

	if (strcmp(lpObj->Name, szSeller) == 0)
	{
		g_Log.Add("[Personal Store][%s][%s] szSellerName == lpObj->Name [%s]", lpObj->AccountID, lpObj->Name, szSeller);
		return;
	}

	if (lpObj->m_PlayerData->m_bSecurityCheck == false || lpObj->m_PlayerData->m_bItemLockCheck == false)	// dump 14046C340
	{
		g_Log.Add("[Personal Store] [%s][%s] Item Buy Request Failed : Account is locked", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false)
	{
		GSProtocol.GCServerMsgStringSend("Gremory Case is not available, restart GameClient", aIndex, 1);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true || lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true)
	{
		g_Log.Add("[Personal Store][SuspectCheating] Map Of Move request was trying to Deal. Buyer ID[%s]Name[%s] Seller Name[%s]",
			lpObj->AccountID, lpObj->Name, szSeller);
		return;
	}

	if (lpObj->m_IfState.use != 0)
	{
		g_Log.Add("[Personal Store][SuspectCheating] Buyer Has Active Other interface while trying to buy from PStore Buyer ID[%s]Name[%s] Seller Name[%s]",
			lpObj->AccountID, lpObj->Name, szSeller);
		return;
	}

	if (gObjFixInventoryPointer(aIndex) == false || lpObj->pTransaction == 1)
	{
		return;
	}

	if (this->IsTransaction(lpObj) == true)	// dump 14046C3E0
	{
		g_Log.Add("[Personal Store][DebugLog][%s][%s] Waiting DB Transaction(CGReqPersonalStoreBuyConfirm)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend("Private Store transaction processing, please wait", aIndex, 1);
		return;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)
	{
		g_Log.Add("[GremoryCase][DebugLog][%s][%s] Waiting Item Reward(CGReqPersonalStoreBuyConfirm)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,561), aIndex, 1);
		return;
	}

	PMSG_PSTORE_BUY_RESULT pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetWE((LPBYTE)&pResult, S2C_PERSONAL_STORE, 0x05, sizeof(pResult));
	pResult.unk5 = -1;
	pResult.btResult = PSTORE_BUY_FAIL;
	memcpy(pResult.szSeller, szSeller, MAX_ACCOUNT_LEN);
	pResult.btOfferIndex = lpMsg->btOfferIndex;

	if (lpObj->m_PlayerData->m_bIsMining == true)
	{
		pResult.btResult = PSTORE_BUY_MINING;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if (lpMsg->iPriceZen == 0 && lpMsg->iPriceBless == 0 && lpMsg->iPriceSoul == 0)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if (lpMsg->iItemCount < 1 || lpMsg->iItemCount > MAX_PSTORE_OFFER_ITEM)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if (lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_PERSONAL_STORE-1] + lpMsg->iItemCount > MAX_PSTORE_GREMORY_ITEMS)
	{
		pResult.btResult = PSTORE_BUY_GREMORY_FULL;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	int iSellerZen = 0;
	int iNeedSlots = 0;

	if (lpMsg->iPriceZen != 0)
	{
		iSellerZen = this->GetTaxedPrice(lpMsg->iPriceZen, 0);
		iNeedSlots++;
	}

	if (lpMsg->iPriceBless != 0)
	{
		iNeedSlots += this->GetStackSlots(ITEMGET(14,13), this->GetTaxedPrice(lpMsg->iPriceBless, 1));
	}

	if (lpMsg->iPriceSoul != 0)
	{
		iNeedSlots += this->GetStackSlots(ITEMGET(14,14), this->GetTaxedPrice(lpMsg->iPriceSoul, 2));
	}

	SDHP_REQ_PSTORE_BUY pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x0C, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szSeller, szSeller, MAX_ACCOUNT_LEN);
	pMsg.btOfferIndex = lpMsg->btOfferIndex;
	pMsg.iItemCount = lpMsg->iItemCount;
	memcpy(pMsg.btItemInfo, lpMsg->btItemInfo, sizeof(pMsg.btItemInfo));
	pMsg.iPriceZen = lpMsg->iPriceZen;
	pMsg.iPriceBless = lpMsg->iPriceBless;
	pMsg.iPriceSoul = lpMsg->iPriceSoul;
	pMsg.iSellerNeedSlots = iNeedSlots;
	pMsg.iCoinType = this->m_btCoinType;
	pMsg.iSellerZen = iSellerZen;

	PSTORE_BUY_REQUEST_CONTEXT Context{};
	Context.dwJoinKey = lpObj->m_dwJoinKey;
	memcpy(Context.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	Context.Request = pMsg;

	{
		std::lock_guard<std::mutex> lock(this->m_BuyRequestLock);
		this->m_BuyRequests[aIndex] = Context;
		this->SetTransaction(aIndex, true);
	}

	if (wsExDbCli.DataSend((char*)&pMsg, sizeof(pMsg)) == FALSE)
	{
		this->ClearBuyRequest(aIndex);
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
	}
}

// 7C:06 dump 14046C930 / 140468A40
void CPersonalStore::CGReqOwnOffers(int aIndex)
{
	if (this->CheckUser(aIndex, true) == false)
	{
		return;
	}

	this->SetTransaction(aIndex, true);
	this->GDReqList(aIndex, 0x01);
}

// 7C:07 dump 14046C990 / 140468F00
void CPersonalStore::CGReqOwnOffer(PMSG_REQ_PSTORE_OWN_OFFER * lpMsg, int aIndex)
{
	if (this->CheckUser(aIndex, true) == true)
	{
		this->GDReqSeller(aIndex, 0x09, gObj[aIndex].Name, lpMsg->btOfferIndex);
	}
}

// 7C:08 dump 14046CA00
void CPersonalStore::CGReqAddOffer(PMSG_REQ_PSTORE_ADD_OFFER * lpMsg, int aIndex)
{
	if (this->CheckUser(aIndex, false) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use == 1)
	{
		g_Log.Add("[Personal Store](%d)[%s][%s] DUPE ATTEMPT REQ PLACE ITEM WHILE USING NPC", aIndex, lpObj->AccountID, lpObj->Name);
		IOCP.CloseClient(aIndex);
		return;
	}

	if (lpObj->m_PlayerData->m_bSecurityCheck == false || lpObj->m_PlayerData->m_bItemLockCheck == false)	// dump 14046CA00
	{
		g_Log.Add("[Personal Store] [%s][%s] Item Put Request Failed : Account is locked", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bIsMining == true)
	{
		g_Log.Add("[Personal Store](%d)[%s][%s] DUPE ATTEMPT REQ PLACE ITEM WHILE Mining", aIndex, lpObj->AccountID, lpObj->Name);
		IOCP.CloseClient(aIndex);
		return;
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[Personal Store](%d)[%s][%s] pTransaction == 1", aIndex, lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpMsg->btOfferIndex >= MAX_PSTORE_OFFER)
	{
		g_Log.Add("[Personal Store](%d)[%s][%s] lpMsg->btPos %d", aIndex, lpObj->AccountID, lpObj->Name, lpMsg->btOfferIndex);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true || lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true)
	{
		g_Log.Add("[Personal Store][SuspectCheating] Map Of Move request was trying to Add Offer. ID[%s]Name[%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (this->IsTransaction(lpObj) == true)	// dump 14046CC40
	{
		g_Log.Add("[PersonalStore][DebugLog][%s][%s] Waiting DB Transaction(AddOffer)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend("Private Store transaction processing, please wait", aIndex, 1);
		return;
	}

	if (lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false)
	{
		GSProtocol.GCServerMsgStringSend("Gremory Case is not available, restart GameClient", aIndex, 1);
		return;
	}

	SDHP_REQ_PSTORE_ADD_OFFER pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x02, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.btOfferIndex = lpMsg->btOfferIndex;
	pMsg.btMode = lpMsg->btMode;
	pMsg.btOfferType = 1;
	pMsg.iPriceZen = lpMsg->iPriceZen;
	pMsg.iPriceBless = lpMsg->iPriceBless;
	pMsg.iPriceSoul = lpMsg->iPriceSoul;

	if (pMsg.iPriceZen < 0 || pMsg.iPriceBless < 0 || pMsg.iPriceSoul < 0)
	{
		return;
	}

	if (lpMsg->btMode == 0)
	{
		int iCount = 0;

		for (int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++)
		{
			int iPos = lpMsg->iItemPos[i];
			bool bMuun = false;
			CItem * lpItem = NULL;

			if (iPos > 0 && (iPos & 0x10000) != 0)
			{
				iPos &= ~0x10000;

				if (this->m_bAllowMuunItems == false || iPos < 3 || iPos >= MUUN_INVENTORY_SIZE)
				{
					continue;
				}

				bMuun = true;
				lpItem = &lpObj->pMuunInventory[iPos];
			}
			else
			{
				iPos &= 0xFF;

				if (iPos < INVENTORY_BAG_START || iPos >= MAIN_INVENTORY_SIZE)
				{
					continue;
				}

				lpItem = &lpObj->pInventory[iPos];
			}

			if (lpItem->IsItem() == FALSE)
			{
				continue;
			}

			// the same item can not be placed twice
			bool bDupe = false;

			for (int n = 0; n < iCount; n++)
			{
				if ((pMsg.iItemPos[n] & 0x10000) == (bMuun ? 0x10000 : 0) && (pMsg.iItemPos[n] & 0xFFFF) == iPos)
				{
					bDupe = true;
				}
			}

			if (bDupe == true || (bMuun == false && gObjInventorySearchSerialNumber(lpObj, lpItem->m_Number) == 0) ||
				(bMuun == true && gObjMuunInventorySearchSerialNumber(lpObj, lpItem->m_Number) == 0))	// dump: the offered Muuns by serial too
			{
				g_Log.Add("[Personal Store](%d)[%s][%s] DUPE ITEM FOUND -> ABORT ADD OFFER", aIndex, lpObj->AccountID, lpObj->Name);
				this->RollbackOfferItems(aIndex, iCount, pMsg.Item, pMsg.iItemPos);
				return;
			}

			if (IsPersonalStoreItem(lpItem->m_Type) == FALSE)
			{
				continue;
			}

			if (g_ItemRestriction.IsBlocked(lpObj, lpItem, g_ItemRestriction.m_bAllowPersonalStore) == true)	// dump 14046CE2A: lang 846, the item is skipped
			{
				continue;
			}

			// dump 14046CE63: Common.ini CanSellInStoreFullExcItem 0, an item with as many excellent options as its kind can get is
			// skipped (lang 805); the wings take GetWingExcOptionMaxCount, the rest GetExcOptionMaxCount, 0 = no limit
			if (g_ConfigRead.data.common.StoreExcItemLimit == 0)
			{
				int iExcCount = GetItemExcellentOptionCount(lpItem);
				int iExcMaxCount = (ItemAttribute[lpItem->m_Type].ItemKindA == ITEM_KIND_A_WING) ? g_ItemOptionTypeMng.GetWingExcOptionMaxCount(lpItem->m_Type) : g_ItemOptionTypeMng.GetExcOptionMaxCount(lpItem->m_Type);

				if (iExcMaxCount != 0 && iExcCount >= iExcMaxCount)
				{
					MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 805));
					continue;
				}
			}

			// dump 14046CFBA: a pentagram with no durability left is skipped
			if (g_PentagramSystem.IsKindPentagram(lpItem->m_Type) == true && lpItem->m_Durability < 1.0f)
			{
				continue;
			}

			// dump 14046CFD1: period items (PeriodItemEx) are never offered; earrings / 4th / 5th wings over CanSellTradeMaxOpt*
			if (lpItem->IsPeriodItem() == TRUE || gObjItemOptionLimitCheck(lpItem, 1) != 0)
			{
				continue;
			}

			// dump 14046CF91: Common.ini SocketOptionLimitStore, a socket item with at least that many sockets is skipped
			if (g_ConfigRead.data.common.SocketOptionLimit[2] > 0 && g_SocketOptionSystem.IsSocketItem(lpItem) == true &&
				GetItemSocketSlotCount(lpItem) >= g_ConfigRead.data.common.SocketOptionLimit[2])
			{
				continue;
			}

			// dump 14046CFE2..14046D00C: an activated ride pet (m_JewelOfHarmonyOption 1) or activatable item (durability 254) is skipped
			if ((IsRideablePetItem(lpItem->m_Type) == true && lpItem->m_JewelOfHarmonyOption == 1) ||
				(IsActivatableItem(lpItem->m_Type) == true && lpItem->m_Durability == 254.0f))
			{
				continue;
			}

			// dump 14046D024: a set period muun travels with its expire date (its period data ends when it leaves the muun inventory),
			// an expired one or one without period data goes as -1; the other items 0
			INT64 i64MuunExpireDate = 0;

			if (bMuun == true && g_CMuunSystem.IsSetPeriodMuun(lpItem->m_Type) == true)
			{
				if (lpObj->bMuunInfoLoad == false)
				{
					continue;
				}

				i64MuunExpireDate = g_CMuunSystem.GetMuunPeriodExpireDate(lpObj, lpItem->m_Type, lpItem->m_Number);

				if (i64MuunExpireDate <= 0 || g_CMuunSystem.CheckMuunPeriodExpireDate((time_t)i64MuunExpireDate) == true)
				{
					i64MuunExpireDate = -1;
				}
			}

			this->ItemToStoreItem(*lpItem, pMsg.Item[iCount]);
			pMsg.Item[iCount].i64MuunExpireDate = i64MuunExpireDate;
			pMsg.iItemPos[iCount] = bMuun ? (iPos | 0x10000) : iPos;
			iCount++;

			if (bMuun == true)
			{
				gObjMuunInventoryDeleteItem(aIndex, iPos);
				GSProtocol.GCMuunInventoryItemDeleteSend(aIndex, iPos, 1);
			}
			else
			{
				gObjInventoryDeleteItem(aIndex, iPos);
				GSProtocol.GCInventoryItemDeleteSend(aIndex, iPos, 1);
			}
		}

		if (iCount == 0)
		{
			PMSG_PSTORE_ADD_OFFER_RESULT pResult;

			memset(&pResult, 0, sizeof(pResult));
			PHeadSubSetWE((LPBYTE)&pResult, S2C_PERSONAL_STORE, 0x08, sizeof(pResult));
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
			return;
		}

		pMsg.btItemCount = iCount;
		pMsg.btOfferType = (iCount > 1) ? 2 : 1;
	}
	else if (lpMsg->btMode != 1)
	{
		return;
	}

	this->SetTransaction(aIndex, true);
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// 7C:09 dump 14046D5A0 / 1404695F0
void CPersonalStore::CGReqWithdraw(PMSG_REQ_PSTORE_WITHDRAW * lpMsg, int aIndex)
{
	if (this->CheckUser(aIndex, false) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use == 1)
	{
		g_Log.Add("[Personal Store](%d)[%s][%s] DUPE ATTEMPT REQ WITHDRAW ITEM WHILE USING NPC", aIndex, lpObj->AccountID, lpObj->Name);
		IOCP.CloseClient(aIndex);
		return;
	}

	if (lpObj->m_PlayerData->m_bIsMining == true)
	{
		g_Log.Add("[Personal Store](%d)[%s][%s] DUPE ATTEMPT REQ WITHDRAW ITEM WHILE Mining", aIndex, lpObj->AccountID, lpObj->Name);
		IOCP.CloseClient(aIndex);
		return;
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[Personal Store](%d)[%s][%s] pTransaction == 1", aIndex, lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false)
	{
		GSProtocol.GCServerMsgStringSend("Gremory Case is not available, restart GameClient", aIndex, 1);
		return;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)
	{
		g_Log.Add("[GremoryCase][DebugLog][%s][%s] Waiting Item Reward(CGReqPersonalStoreDelOffer)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,561), aIndex, 1);
		return;
	}

	if (lpMsg->btOfferIndex >= MAX_PSTORE_OFFER)
	{
		g_Log.Add("[Personal Store](%d)[%s][%s] lpMsg->btPos %d", aIndex, lpObj->AccountID, lpObj->Name, lpMsg->btOfferIndex);
		return;
	}

	// offers can not be changed while the store is open
	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		this->GCSendResult(aIndex, 0x09, 0, lpMsg->btOfferIndex);
		return;
	}

	if (lpMsg->iItemCount < 0 || lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_PERSONAL_STORE-1] + lpMsg->iItemCount > MAX_PSTORE_GREMORY_ITEMS)
	{
		this->GCSendResult(aIndex, 0x09, 3, lpMsg->btOfferIndex);
		return;
	}

	if (lpObj->m_PlayerData->m_bPStoreTransaction == true)
	{
		return;
	}

	SDHP_REQ_PSTORE_WITHDRAW pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x0A, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.btOfferIndex = lpMsg->btOfferIndex;
	pMsg.iItemCount = lpMsg->iItemCount;
	memcpy(pMsg.btItemInfo, lpMsg->btItemInfo, sizeof(pMsg.btItemInfo));
	pMsg.iPriceZen = lpMsg->iPriceZen;
	pMsg.iPriceBless = lpMsg->iPriceBless;
	pMsg.iPriceSoul = lpMsg->iPriceSoul;

	this->SetTransaction(aIndex, true);
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// 7C:0A dump 14046C100 (btOffTrade = 1 from the off-trade command)
void CPersonalStore::CGReqState(PMSG_REQ_PSTORE_STATE * lpMsg, int aIndex, BYTE btOffTrade)
{
	if (this->CheckUser(aIndex, true) == false)
	{
		return;
	}

	char szTitle[MAX_PSTORE_TITLE];

	memcpy(szTitle, lpMsg->szTitle, sizeof(szTitle));
	szTitle[MAX_PSTORE_TITLE-1] = 0;

	// dump 14046C19C (sub_1406AF2F0): a title with . ; ~ % ' is ignored without answer. The dump runs strchr on the packet
	// title, which is not 0-terminated; the port checks the terminated copy that goes to the ExDataServer
	if (SQLSyntexCheck(szTitle) == FALSE)
	{
		return;
	}

	if (lpMsg->btType == PSTORE_STATE_OPEN)
	{
		if (this->CheckOffTradeZone(aIndex, btOffTrade) == false)
		{
			this->GCSendResult(aIndex, 0x0A, 6, 0);
			return;
		}

		if (gObj[aIndex].m_PlayerData->m_bIsMining == true)
		{
			this->GCSendResult(aIndex, 0x0A, 8, 0);
			return;
		}
	}

	if (btOffTrade == 1)	// dump 14046C20E
	{
		g_Log.Add("[Off-Trade][%s][%s] Request to enter off-trading mode", gObj[aIndex].AccountID, gObj[aIndex].Name);
	}

	this->GDReqStoreState(aIndex, lpMsg->btType, szTitle, btOffTrade);
}

//////////////////////////////////////////////////////////////////////
// GameServer -> ExDataServer

// dump 14046A3B0 (JGGetCharacterInfo)
void CPersonalStore::GDReqStoreInfo(int aIndex, int iCharacterDbNumber)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bEnable == false || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bPStoreLoaded == true)
	{
		return;
	}

	SDHP_REQ_PSTORE_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x00, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.iCharacterDbNumber = iCharacterDbNumber;

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 14046BF90 (CGPCharDel)
void CPersonalStore::GDReqDeleteStore(char * szName)
{
	SDHP_REQ_PSTORE_DELETE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x15, sizeof(pMsg));
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN);

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140465FD0 / 140466330 / 140468A40
void CPersonalStore::GDReqList(int aIndex, BYTE btSubCode)
{
	SDHP_REQ_PSTORE_LIST pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, btSubCode, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140466900 / 140466D50 / 140468F00
// S22 IGC.GameServer_R_dump.exe sub_140466900 (subcode 7, also from DGAnsBuy 140467410): the user check with the transaction
// (CheckUser) inside the request and the "Request Buy List" log; the dump also writes it to its log file 11, which the port
// has no CLogToFile for
void CPersonalStore::GDReqSeller(int aIndex, BYTE btSubCode, char * szSeller, BYTE btOfferIndex)
{
	if (btSubCode == 0x07 && this->CheckUser(aIndex, true) == false)
	{
		return;
	}

	SDHP_REQ_PSTORE_SELLER pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, btSubCode, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szSeller, szSeller, MAX_ACCOUNT_LEN);
	pMsg.btOfferIndex = btOfferIndex;

	this->SetTransaction(aIndex, true);
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));

	if (btSubCode == 0x07)
	{
		g_Log.Add("[Personal Store][%s][%s] Request Buy List", gObj[aIndex].AccountID, gObj[aIndex].Name);
	}
}

// dump 140469C10
void CPersonalStore::GDReqStoreState(int aIndex, BYTE btType, char * szTitle, BYTE btOffTrade)
{
	SDHP_REQ_PSTORE_STATE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x03, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	pMsg.btType = btType;
	memcpy(pMsg.szTitle, szTitle, MAX_PSTORE_TITLE);
	pMsg.szTitle[MAX_PSTORE_TITLE-1] = 0;
	pMsg.btOffTrade = btOffTrade;
	pMsg.iCoinType = this->m_btCoinType;

	this->SetTransaction(aIndex, true);
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140469AD0 / 140469B80
void CPersonalStore::GDReqWithdrawConfirm(int aIndex, char * szName, BYTE btOfferIndex, BYTE btRollback)
{
	SDHP_PSTORE_WITHDRAW_CONFIRM pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x0B, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN);
	pMsg.btOfferIndex = btOfferIndex;
	pMsg.btRollback = btRollback;

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140468600 / 1404686F0
void CPersonalStore::GDReqBuyResult(char * szName, char * szSeller, BYTE btOfferIndex, int iZen, int iBless, int iSoul, BYTE btRollback)
{
	SDHP_PSTORE_BUY_RESULT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x0D, sizeof(pMsg));
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szSeller, szSeller, MAX_ACCOUNT_LEN);
	pMsg.iPriceZen = iZen;
	pMsg.iPriceBless = iBless;
	pMsg.iPriceSoul = iSoul;
	pMsg.btOfferIndex = btOfferIndex;
	pMsg.btRollback = btRollback;

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 14046C8C0: map move, event entry, logout
void CPersonalStore::CloseStore(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].m_PlayerData == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bPStoreLoaded == false || lpObj->m_PlayerData->m_bPStoreOpen == false)
	{
		return;
	}

	this->GDReqStoreState(aIndex, PSTORE_STATE_CLOSE, lpObj->m_PlayerData->m_szPStoreTitle, lpObj->m_bOff ? 1 : 0);
}

// off-trade command: the store is opened again in off-trade mode (dump 14063F9C0)
void CPersonalStore::ReqOffTrade(int aIndex)
{
	if (this->CheckUser(aIndex, true) == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,481));
		return;
	}

	if (this->CheckOffTradeZone(aIndex, 1) == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,479));
		return;
	}

	this->GDReqStoreState(aIndex, PSTORE_STATE_OPEN, gObj[aIndex].m_PlayerData->m_szPStoreTitle, 1);
}

// dump 140469D10: ExDataServer reconnected, the open stores are registered again
// Local SDK cleanup for the request ownership of sub_1404672B0 / sub_140467410.
// Called at character retirement and before reopening stores on a new EX stream.
// No reservation is reopened here: a sent success may already have been paid.
void CPersonalStore::ClearBuyRequest(int aIndex)
{
	std::lock_guard<std::mutex> lock(this->m_BuyRequestLock);
	std::map<int, PSTORE_BUY_REQUEST_CONTEXT>::iterator it = this->m_BuyRequests.find(aIndex);

	if (it == this->m_BuyRequests.end())
	{
		return;
	}

	if (ObjectMaxRange(aIndex) != FALSE)
	{
		LPOBJ lpObj = &gObj[aIndex];

		if (lpObj->m_PlayerData != NULL && lpObj->m_dwJoinKey == it->second.dwJoinKey && memcmp(lpObj->AccountID, it->second.szAccountID, MAX_ACCOUNT_LEN) == 0)
		{
			this->SetTransaction(aIndex, false);
		}
	}

	this->m_BuyRequests.erase(it);
}

// S22 IGC.GameServer_R_dump.exe sub_140469D10, called at 1403D56E5
// by the EX reconnect result sub_1403D5640.
// Local cleanup retires buy contexts from the previous EX stream before re-open.
void CPersonalStore::ReopenStores()
{
	int iCount = 0;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		this->ClearBuyRequest(n);
		LPOBJ lpObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpObj->Type == OBJ_USER && lpObj->m_PlayerData != NULL && lpObj->m_PlayerData->m_bPStoreOpen == true)
		{
			this->GDReqStoreState(n, PSTORE_STATE_OPEN, lpObj->m_PlayerData->m_szPStoreTitle, 0);
			iCount++;
		}
	}

	if (iCount > 0)
	{
		g_Log.Add("[Personal Store] %d stores registered again in ExDataServer", iCount);
	}
}

// Local SDK split of S22 IGC.GameServer_R_dump.exe sub_1403D48D0.
// Preserve67 family framing and pass physical Buy/seller-payment sizes to owners.
void CPersonalStore::DGPersonalStoreProtocol(LPBYTE aRecv, int iSize)
{

	if (aRecv == NULL || iSize < sizeof(PWMSG_HEAD2))
	{
		return;
	}

	PWMSG_HEAD2* lpHeader = (PWMSG_HEAD2*)aRecv;

	if (lpHeader->c != 0xC2 || lpHeader->headcode != 0x7C || ((lpHeader->sizeH << 8) | lpHeader->sizeL) != iSize)
	{
		return;
	}
	switch (aRecv[4])
	{
		case 0x00:
			this->DGAnsStoreInfo((SDHP_ANS_PSTORE_INFO *)aRecv);
			break;
		case 0x01:
			this->DGAnsOwnOffers((SDHP_ANS_PSTORE_OFFER_LIST *)aRecv);
			break;
		case 0x02:
			this->DGAnsAddOffer((SDHP_ANS_PSTORE_ADD_OFFER *)aRecv);
			break;
		case 0x03:
			this->DGAnsStoreState((SDHP_ANS_PSTORE_STATE *)aRecv);
			break;
		case 0x04:
			this->DGAnsStoreList((SDHP_ANS_PSTORE_LIST *)aRecv);
			break;
		case 0x05:
			this->DGAnsSaleList((SDHP_ANS_PSTORE_LIST *)aRecv);
			break;
		case 0x07:
			this->DGAnsSellerOffers((SDHP_ANS_PSTORE_SELLER_OFFERS *)aRecv);
			break;
		case 0x08:
			this->DGAnsOffer((SDHP_ANS_PSTORE_OFFER *)aRecv);
			break;
		case 0x09:
			this->DGAnsOwnOffer((SDHP_ANS_PSTORE_OFFER *)aRecv);
			break;
		case 0x0A:
			this->DGAnsWithdraw((SDHP_ANS_PSTORE_WITHDRAW *)aRecv);
			break;
		case 0x0C:
			this->DGAnsBuy((SDHP_ANS_PSTORE_BUY *)aRecv, iSize);
			break;
		case 0x0E:
			this->DGAnsNotifySeller((SDHP_PSTORE_NOTIFY_SELLER *)aRecv, iSize);
			break;
		case 0x0F:
			this->DGAnsPetInfo((SDHP_ANS_PSTORE_PET_INFO *)aRecv);
			break;
		case 0x11:
			this->DGAnsPentagramInfo((SDHP_ANS_PSTORE_PENTAGRAM_INFO *)aRecv);
			break;
		case 0x12:
			this->DGAnsPentagramTrans((SDHP_ANS_PSTORE_PENTAGRAM_TRANS *)aRecv);
			break;
		case 0x13:
			this->DGAnsWingCoreInfo((SDHP_ANS_PSTORE_WINGCORE_INFO *)aRecv);
			break;
		case 0x14:
			this->DGAnsWingCoreTrans((SDHP_ANS_PSTORE_PENTAGRAM_TRANS *)aRecv);
			break;
		case 0x15:
			this->DGReqCurrencyCheck((SDHP_PSTORE_CURRENCY_CHECK *)aRecv, iSize);
			break;
		case 0x10:
			this->DGAnsHarmonyInfo((SDHP_ANS_PSTORE_HARMONY_INFO *)aRecv);
			break;
	}
}

// dump 14046A500
void CPersonalStore::DGAnsStoreInfo(SDHP_ANS_PSTORE_INFO * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (strncmp(lpObj->Name, lpMsg->szName, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	if (lpMsg->btResult != 0)
	{
		lpObj->m_PlayerData->m_bPStoreLoaded = true;
		memcpy(lpObj->m_PlayerData->m_szPStoreTitle, lpMsg->szTitle, MAX_PSTORE_TITLE);
		lpObj->m_PlayerData->m_szPStoreTitle[MAX_PSTORE_TITLE-1] = 0;
		lpObj->m_PlayerData->m_bPStoreOpen = false;

		this->GCSendStoreState(aIndex, 1);

		g_Log.Add("[Personal Store][%s][%s] Store Info Loaded (Offers:%d)", lpObj->AccountID, lpObj->Name, lpMsg->iOfferCount);
	}

	this->SetTransaction(aIndex, false);
}

// dump 140468B80
void CPersonalStore::DGAnsOwnOffers(SDHP_ANS_PSTORE_OFFER_LIST * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (this->CheckUser(aIndex, false) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	BYTE SendBuff[8192];
	PMSG_PSTORE_OWN_OFFERS pMsg;
	int iSize = sizeof(pMsg);
	int iCount = 0;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.unk5 = -1;
	pMsg.btResult = lpMsg->btResult;
	memcpy(pMsg.szTitle, lpObj->m_PlayerData->m_szPStoreTitle, MAX_PSTORE_TITLE);
	pMsg.btOpen = lpObj->m_PlayerData->m_bPStoreOpen;

	PSTORE_OFFER * lpOffer = (PSTORE_OFFER *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_OFFER_LIST));

	for (int i = 0; i < lpMsg->iCount && i < MAX_PSTORE_OFFER; i++)
	{
		PMSG_PSTORE_OFFER_ENTRY Entry;

		Entry.btOfferIndex = lpOffer[i].btOfferIndex;
		Entry.btOfferType = lpOffer[i].btOfferType;
		this->StoreItemToByte(lpOffer[i].Item[0], Entry.btItemInfo);
		Entry.iPriceZen = lpOffer[i].iPriceZen;
		Entry.iPriceBless = lpOffer[i].iPriceBless;
		Entry.iPriceSoul = lpOffer[i].iPriceSoul;

		memcpy(&SendBuff[iSize], &Entry, sizeof(Entry));
		iSize += sizeof(Entry);
		iCount++;
	}

	pMsg.iCount = iCount;
	PHeadSubSetWE((LPBYTE)&pMsg, S2C_PERSONAL_STORE, 0x06, iSize);
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, SendBuff, iSize);
	this->SetTransaction(aIndex, false);
}

// dump 140469430
void CPersonalStore::DGAnsAddOffer(SDHP_ANS_PSTORE_ADD_OFFER * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnectedGP(aIndex, lpMsg->szName) == FALSE)
	{
		return;
	}

	if (lpMsg->btResult != 0)
	{
		PMSG_PSTORE_ADD_OFFER_RESULT pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetWE((LPBYTE)&pMsg, S2C_PERSONAL_STORE, 0x08, sizeof(pMsg));
		pMsg.btResult = lpMsg->btResult;
		pMsg.btMode = lpMsg->btMode;
		pMsg.btOfferIndex = lpMsg->btOfferIndex;
		pMsg.btOfferType = lpMsg->btOfferType;
		this->StoreItemToByte(lpMsg->Item[0], pMsg.btItemInfo);
		pMsg.iPriceZen = lpMsg->iPriceZen;
		pMsg.iPriceBless = lpMsg->iPriceBless;
		pMsg.iPriceSoul = lpMsg->iPriceSoul;

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

		g_Log.Add("[Personal Store][%s][%s] Offer %d placed (Mode:%d Items:%d Zen:%d Bless:%d Soul:%d)", gObj[aIndex].AccountID,
			gObj[aIndex].Name, lpMsg->btOfferIndex, lpMsg->btMode, lpMsg->btItemCount, lpMsg->iPriceZen, lpMsg->iPriceBless, lpMsg->iPriceSoul);
	}
	else if (lpMsg->btMode == 0)
	{
		this->RollbackOfferItems(aIndex, lpMsg->btItemCount, lpMsg->Item, lpMsg->iItemPos);
	}

	this->SetTransaction(aIndex, false);
}

// dump CPersonalStore::DGAnsPersonalStoreState 140469DF0
void CPersonalStore::DGAnsStoreState(SDHP_ANS_PSTORE_STATE * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpMsg->btResult == 0)
	{
		if (lpMsg->btOffTrade == 1)
		{
			MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,840));
		}

		this->SetTransaction(aIndex, false);
		return;
	}

	switch (lpMsg->btType)
	{
		case PSTORE_STATE_CLOSE:
			lpObj->m_PlayerData->m_bPStoreOpen = false;
			this->GCSendViewportClose(aIndex);
			g_Log.Add("[Personal Store][%s][%s] Store Close", lpObj->AccountID, lpObj->Name);
			break;

		case PSTORE_STATE_OPEN:
			lpObj->m_PlayerData->m_bPStoreOpen = true;
			memcpy(lpObj->m_PlayerData->m_szPStoreTitle, lpMsg->szTitle, MAX_PSTORE_TITLE);
			lpObj->m_PlayerData->m_szPStoreTitle[MAX_PSTORE_TITLE-1] = 0;
			g_Log.Add("[Personal Store][%s][%s] Store Open (%s)", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_szPStoreTitle);
			break;

		case PSTORE_STATE_TITLE:
			memcpy(lpObj->m_PlayerData->m_szPStoreTitle, lpMsg->szTitle, MAX_PSTORE_TITLE);
			lpObj->m_PlayerData->m_szPStoreTitle[MAX_PSTORE_TITLE-1] = 0;
			break;
	}

	this->GCSendStoreState(aIndex, 1);
	this->SetTransaction(aIndex, false);

	if (lpMsg->btType != PSTORE_STATE_CLOSE && lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		this->GCSendViewportOpen(aIndex);
	}

	if (lpMsg->btOffTrade != 1)
	{
		return;
	}

	if (lpMsg->btType == PSTORE_STATE_OPEN)
	{
		// off-trade: the character stays in the world with the store open. m_bOff is set by the JoinServer answer (JGAnsSetOffPlayer
		// 14063F9C0), so a refused off-trade closes the store of a player that is still online without deleting him
		GJReqSetOffTrade(lpObj, 1);
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,480));

		if (g_ConfigRead.offtrade.MaxTime != -1)	// dump 140469DF0: the OffTrade MaxTime counts from 3 s later
		{
			lpObj->m_dwOffTime = GetTickCount64() + 3000;
		}

		BYTE p[4] = { 0xC1, 0x04, 0xFA, 0x0D };
		IOCP.DataSend(aIndex, p, sizeof(p));
	}
	else if (lpMsg->btType == PSTORE_STATE_CLOSE && lpObj->m_bOff == true)
	{
		lpObj->m_bOff = false;
		GJSetCharacterInfo(lpObj, aIndex, FALSE);
		gObjDel(aIndex);
	}
}

// dump 1404660D0
void CPersonalStore::DGAnsStoreList(SDHP_ANS_PSTORE_LIST * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	BYTE SendBuff[8192];
	PMSG_PSTORE_LIST pMsg;
	int iSize = sizeof(pMsg);
	int iCount = (lpMsg->iCount > 100) ? 100 : lpMsg->iCount;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.iCount = iCount;
	pMsg.btPage = lpMsg->btPage;
	pMsg.btMore = lpMsg->btMore;

	PSTORE_STORE_ENTRY * lpEntry = (PSTORE_STORE_ENTRY *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_LIST));

	for (int i = 0; i < iCount; i++)
	{
		memcpy(&SendBuff[iSize], &lpEntry[i], sizeof(PSTORE_STORE_ENTRY));
		iSize += sizeof(PSTORE_STORE_ENTRY);
	}

	PHeadSubSetW((LPBYTE)&pMsg, S2C_PERSONAL_STORE, 0x00, iSize);
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, SendBuff, iSize);
}

// dump 140466430 (7C:05 answers the sales list and the search)
void CPersonalStore::DGAnsSaleList(SDHP_ANS_PSTORE_LIST * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	BYTE SendBuff[8192];
	PMSG_PSTORE_LIST pMsg;
	int iSize = sizeof(pMsg);
	int iCount = (lpMsg->iCount > 100) ? 100 : lpMsg->iCount;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.iCount = iCount;
	pMsg.btPage = lpMsg->btPage;
	pMsg.btMore = lpMsg->btMore;

	PSTORE_SALE_ENTRY * lpEntry = (PSTORE_SALE_ENTRY *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_LIST));

	for (int i = 0; i < iCount; i++)
	{
		PMSG_PSTORE_SALE_ENTRY Entry;

		memcpy(Entry.szName, lpEntry[i].szName, sizeof(Entry.szName));
		Entry.btOfferIndex = lpEntry[i].btOfferIndex;
		Entry.btOfferType = lpEntry[i].btOfferType;
		this->StoreItemToByte(lpEntry[i].Item, Entry.btItemInfo);
		Entry.iPriceZen = lpEntry[i].iPriceZen;
		Entry.iPriceBless = lpEntry[i].iPriceBless;
		Entry.iPriceSoul = lpEntry[i].iPriceSoul;

		memcpy(&SendBuff[iSize], &Entry, sizeof(Entry));
		iSize += sizeof(Entry);
	}

	PHeadSubSetW((LPBYTE)&pMsg, S2C_PERSONAL_STORE, 0x01, iSize);
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, SendBuff, iSize);
}

// dump 140466A60
void CPersonalStore::DGAnsSellerOffers(SDHP_ANS_PSTORE_SELLER_OFFERS * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	BYTE SendBuff[8192];
	PMSG_PSTORE_SELLER_OFFERS pMsg;
	int iSize = sizeof(pMsg);
	int iCount = (lpMsg->iCount > MAX_PSTORE_OFFER) ? MAX_PSTORE_OFFER : lpMsg->iCount;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szSeller, lpMsg->szSeller, sizeof(pMsg.szSeller));
	memcpy(pMsg.szTitle, lpMsg->szTitle, sizeof(pMsg.szTitle));
	pMsg.btResult = lpMsg->btResult;
	pMsg.iCount = iCount;

	PSTORE_OFFER * lpOffer = (PSTORE_OFFER *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_SELLER_OFFERS));

	for (int i = 0; i < iCount; i++)
	{
		PMSG_PSTORE_OFFER_ENTRY Entry;

		Entry.btOfferIndex = lpOffer[i].btOfferIndex;
		Entry.btOfferType = lpOffer[i].btOfferType;
		this->StoreItemToByte(lpOffer[i].Item[0], Entry.btItemInfo);
		Entry.iPriceZen = lpOffer[i].iPriceZen;
		Entry.iPriceBless = lpOffer[i].iPriceBless;
		Entry.iPriceSoul = lpOffer[i].iPriceSoul;

		memcpy(&SendBuff[iSize], &Entry, sizeof(Entry));
		iSize += sizeof(Entry);
	}

	PHeadSubSetWE((LPBYTE)&pMsg, S2C_PERSONAL_STORE, 0x02, iSize);
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, SendBuff, iSize);
	this->SetTransaction(aIndex, false);
}

// dump 140466E60
void CPersonalStore::DGAnsOffer(SDHP_ANS_PSTORE_OFFER * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	PMSG_PSTORE_OFFER pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetWE((LPBYTE)&pMsg, S2C_PERSONAL_STORE, 0x04, sizeof(pMsg));
	pMsg.unk5 = -1;
	memcpy(pMsg.szSeller, lpMsg->szSeller, sizeof(pMsg.szSeller));
	pMsg.btResult = lpMsg->btResult;
	pMsg.btOfferIndex = lpMsg->btOfferIndex;
	pMsg.iPriceZen = lpMsg->iPriceZen;
	pMsg.iPriceBless = lpMsg->iPriceBless;
	pMsg.iPriceSoul = lpMsg->iPriceSoul;
	pMsg.iCount = (lpMsg->btItemCount > MAX_PSTORE_OFFER_ITEM) ? MAX_PSTORE_OFFER_ITEM : lpMsg->btItemCount;

	for (int i = 0; i < pMsg.iCount; i++)
	{
		this->StoreItemToByte(lpMsg->Item[i], pMsg.btItemInfo[i]);
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	this->SetTransaction(aIndex, false);

	if (lpMsg->btResult == 1)
	{
		this->GDReqOfferExtraInfo(aIndex, lpMsg->szSeller, lpMsg->btOfferIndex, pMsg.iCount, lpMsg->Item);
	}
}

// dump 140469010
void CPersonalStore::DGAnsOwnOffer(SDHP_ANS_PSTORE_OFFER * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	PMSG_PSTORE_OWN_OFFER pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetWE((LPBYTE)&pMsg, S2C_PERSONAL_STORE, 0x07, sizeof(pMsg));
	pMsg.btResult = lpMsg->btResult;
	pMsg.btOfferIndex = lpMsg->btOfferIndex;
	pMsg.iPriceZen = lpMsg->iPriceZen;
	pMsg.iPriceBless = lpMsg->iPriceBless;
	pMsg.iPriceSoul = lpMsg->iPriceSoul;
	pMsg.iCount = (lpMsg->btItemCount > MAX_PSTORE_OFFER_ITEM) ? MAX_PSTORE_OFFER_ITEM : lpMsg->btItemCount;

	for (int i = 0; i < pMsg.iCount; i++)
	{
		this->StoreItemToByte(lpMsg->Item[i], pMsg.btItemInfo[i]);
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	this->SetTransaction(aIndex, false);

	if (lpMsg->btResult == 1)
	{
		this->GDReqOfferExtraInfo(aIndex, gObj[aIndex].Name, lpMsg->btOfferIndex, pMsg.iCount, lpMsg->Item);
	}
}

// dump 1404697B0
void CPersonalStore::DGAnsWithdraw(SDHP_ANS_PSTORE_WITHDRAW * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnectedGP(aIndex, lpMsg->szName) == FALSE)
	{
		// the seller left: the offer stays in the store
		if (lpMsg->btResult == 1)
		{
			this->GDReqWithdrawConfirm(-1, lpMsg->szName, lpMsg->btOfferIndex, 1);
		}

		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	char szName[MAX_ACCOUNT_LEN+1];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, lpObj->Name, MAX_ACCOUNT_LEN);
	this->SetTransaction(aIndex, false);

	if (lpMsg->btResult != 1)
	{
		this->GCSendResult(aIndex, 0x09, lpMsg->btResult, lpMsg->btOfferIndex);
		return;
	}

	if (lpMsg->btItemCount > MAX_PSTORE_OFFER_ITEM ||
		lpMsg->btItemCount + lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_PERSONAL_STORE-1] > MAX_PSTORE_GREMORY_ITEMS)
	{
		this->GCSendResult(aIndex, 0x09, 3, lpMsg->btOfferIndex);
		this->GDReqWithdrawConfirm(aIndex, szName, lpMsg->btOfferIndex, 1);
		return;
	}

	// the items asked by the client must be the ones kept by the ExDataServer
	for (int i = 0; i < lpMsg->btItemCount; i++)
	{
		BYTE btItemInfo[MAX_ITEM_INFO];

		this->StoreItemToByte(lpMsg->Item[i], btItemInfo);

		if (memcmp(btItemInfo, lpMsg->btItemInfo[i], MAX_PSTORE_ITEM_INFO) != 0)
		{
			this->GCSendResult(aIndex, 0x09, 0, lpMsg->btOfferIndex);
			this->GDReqWithdrawConfirm(aIndex, szName, lpMsg->btOfferIndex, 1);
			return;
		}
	}

	for (int i = 0; i < lpMsg->btItemCount; i++)
	{
		this->GiveItemToGremory(aIndex, PSTORE_PAY_WITHDRAWN_ITEM, lpMsg->Item[i]);
	}

	this->GCSendResult(aIndex, 0x09, 1, lpMsg->btOfferIndex);
	this->GDReqWithdrawConfirm(aIndex, szName, lpMsg->btOfferIndex, 0);
}

// S22 IGC.GameServer_R_dump.exe sub_140467410, response preamble.
// Local SDK correlation requires the actual pending buy, not another store
// operation using the same transaction flag. Keep that flag until processing ends.
void CPersonalStore::DGAnsBuy(SDHP_ANS_PSTORE_BUY* lpMsg, int iSize)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (lpMsg == NULL || iSize != sizeof(SDHP_ANS_PSTORE_BUY) || lpMsg->h.c != 0xC2 || lpMsg->h.headcode != 0x7C || lpMsg->h.subcode != 0x0C || ((lpMsg->h.sizeH << 8) | lpMsg->h.sizeL) != iSize)
	{
		return;
	}

	int aIndex = lpMsg->aIndex;
	LPOBJ lpObj = NULL;

	if (ObjectMaxRange(aIndex) != FALSE)
	{
		lpObj = &gObj[aIndex];
	}

	PSTORE_BUY_REQUEST_CONTEXT Context{};
	bool bMatches = false;

	{
		std::lock_guard<std::mutex> lock(this->m_BuyRequestLock);
		std::map<int, PSTORE_BUY_REQUEST_CONTEXT>::iterator it = this->m_BuyRequests.find(aIndex);

		if (lpObj != NULL && lpObj->Type == OBJ_USER && lpObj->m_PlayerData != NULL && gObjIsConnectedGP(aIndex, lpMsg->szName) != FALSE && it != this->m_BuyRequests.end())
		{
			const PSTORE_BUY_REQUEST_CONTEXT* lpPending = &it->second;
			bMatches = lpPending->dwJoinKey == lpObj->m_dwJoinKey && memcmp(lpPending->szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN) == 0 && memcmp(lpPending->Request.szName, lpMsg->szName, MAX_ACCOUNT_LEN) == 0 && memcmp(lpPending->Request.szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN) == 0 && lpPending->Request.btOfferIndex == lpMsg->btOfferIndex && this->IsTransaction(lpObj);

			if (bMatches)
			{
				Context = *lpPending;
				this->m_BuyRequests.erase(it);
			}
		}
	}

	if (bMatches == false)
	{
		if (lpMsg->btResult == PSTORE_BUY_SUCCESS)
		{
			this->GDReqBuyResult(lpMsg->szName, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
		}

		return;
	}

	bool bRequestMatches = lpMsg->btResult != PSTORE_BUY_SUCCESS || (Context.Request.iPriceZen == lpMsg->iPriceZen && Context.Request.iPriceBless == lpMsg->iPriceBless && Context.Request.iPriceSoul == lpMsg->iPriceSoul && Context.Request.iItemCount == lpMsg->btItemCount && memcmp(Context.Request.btItemInfo, lpMsg->btItemInfo, sizeof(Context.Request.btItemInfo)) == 0);

	if (bRequestMatches == false)
	{
		this->GDReqBuyResult(lpMsg->szName, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
		this->SetTransaction(aIndex, false);
		PMSG_PSTORE_BUY_RESULT pResult{};
		PHeadSubSetWE((LPBYTE)&pResult, S2C_PERSONAL_STORE, 0x05, sizeof(pResult));
		pResult.unk5 = -1;
		pResult.btResult = PSTORE_BUY_FAIL;
		memcpy(pResult.szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);
		pResult.btOfferIndex = lpMsg->btOfferIndex;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	bool bSuccess = this->ProcessBuy(lpMsg, lpObj);
	this->SetTransaction(aIndex, false);

	if (bSuccess)
	{
		this->GDReqSeller(aIndex, 0x07, lpMsg->szSeller, 0);
	}
}

// Local SDK split of S22 IGC.GameServer_R_dump.exe sub_140467410,
// result/item/payment tail. Caller owns the matched pending transaction.
bool CPersonalStore::ProcessBuy(SDHP_ANS_PSTORE_BUY* lpMsg, OBJECTSTRUCT* lpObj)
{
	int aIndex = lpObj->m_Index;

	PMSG_PSTORE_BUY_RESULT pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetWE((LPBYTE)&pResult, S2C_PERSONAL_STORE, 0x05, sizeof(pResult));
	pResult.unk5 = -1;
	pResult.btResult = lpMsg->btResult;
	memcpy(pResult.szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);
	pResult.btOfferIndex = lpMsg->btOfferIndex;

	if (lpMsg->btResult != PSTORE_BUY_SUCCESS)
	{
		if (lpMsg->btResult == PSTORE_BUY_CURRENCY_MISMATCH)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID,807), lpMsg->szSeller, lpMsg->iChannel, cManager.GetCoinTypeName(lpMsg->iCoinType));	// dump 140467543
			g_Log.Add("[Personal Store][%s][%s] Item Buy Request Fail: Currency mismatch [%s][%d]", lpObj->AccountID, lpObj->Name,
				lpMsg->szSeller, lpMsg->iCoinType);
		}
		else if (lpMsg->btResult == PSTORE_BUY_SELLER_CURRENCY_LIMIT)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID,886), lpMsg->szSeller, cManager.GetCoinTypeName(lpMsg->iCoinType));	// dump 14046759E
			g_Log.Add("[Personal Store][%s][%s] Item Buy Request Fail: Seller currency limit reached [%s][%d]", lpObj->AccountID, lpObj->Name,
				lpMsg->szSeller, lpMsg->iCoinType);
		}
		else
		{
			g_Log.Add("[Personal Store][%s][%s] Item Buy Request Fail: Result FALSE [%s][%d]", lpObj->AccountID, lpObj->Name,
				lpMsg->szSeller, lpMsg->btResult);
		}

		pResult.btResult = PSTORE_BUY_FAIL;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return false;
	}

	int iItemCount = lpMsg->btItemCount;

	if (iItemCount < 1 || iItemCount > MAX_PSTORE_OFFER_ITEM)
	{
		pResult.btResult = PSTORE_BUY_FAIL;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		this->GDReqBuyResult(lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
		return false;
	}

	if (lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_PERSONAL_STORE-1] + iItemCount > MAX_PSTORE_GREMORY_ITEMS)
	{
		g_Log.Add("[Personal Store][%s][%s] Item Buy Request Fail: Buyer Gremory Case is Full [%s][%d]", lpObj->AccountID, lpObj->Name, lpMsg->szSeller,
			lpMsg->btOfferIndex);	// dump 14046767E
		pResult.btResult = PSTORE_BUY_GREMORY_FULL;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		this->GDReqBuyResult(lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
		return false;
	}

	if (this->CheckBuyerPrice(aIndex, lpMsg->iPriceZen, lpMsg->iPriceBless, lpMsg->iPriceSoul) == false)
	{
		g_Log.Add("[Personal Store][%s][%s] Item Buy Request Fail: Insufficient Buyer Money/Jewels [%s][%d][%d][%d][%d]", lpObj->AccountID, lpObj->Name,
			lpMsg->szSeller, lpMsg->btOfferIndex, lpMsg->iPriceZen, lpMsg->iPriceBless, lpMsg->iPriceSoul);	// dump 140467717
		pResult.btResult = PSTORE_BUY_NOT_ENOUGH_PRICE;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		this->GDReqBuyResult(lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
		return false;
	}

	for (int i = 0; i < iItemCount; i++)
	{
		BYTE btItemInfo[MAX_ITEM_INFO];

		this->StoreItemToByte(lpMsg->Item[i], btItemInfo);

		if (memcmp(btItemInfo, lpMsg->btItemInfo[i], MAX_PSTORE_ITEM_INFO) != 0)
		{
			g_Log.Add("[Personal Store][%s][%s] Item Buy Request Fail: ItemInfo Mismatch [%s][%d][%d]", lpObj->AccountID, lpObj->Name, lpMsg->szSeller,
				lpMsg->btOfferIndex, i);	// dump 140467B19
			pResult.btResult = PSTORE_BUY_ITEM_MISMATCH;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
			this->GDReqBuyResult(lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
			return false;
		}
	}

	// errtels of the pentagrams: free jewel indexes of the buyer (dump 140699220)
	BYTE btOldIndex[MAX_PSTORE_OFFER_ITEM][5];
	BYTE btNewIndex[MAX_PSTORE_OFFER_ITEM][5];
	BYTE btUsedIndex[MAX_PSTORE_OFFER_ITEM*5];
	int iJewelCount[MAX_PSTORE_OFFER_ITEM];
	BYTE btCoreOld[MAX_PSTORE_OFFER_ITEM];
	BYTE btCoreNew[MAX_PSTORE_OFFER_ITEM];
	int iCoreCount = 0;

	memset(btUsedIndex, 0xFF, sizeof(btUsedIndex));
	memset(btCoreOld, 0xFF, sizeof(btCoreOld));
	memset(btCoreNew, 0xFF, sizeof(btCoreNew));

	for (int i = 0; i < iItemCount; i++)
	{
		iJewelCount[i] = 0;

		if (g_WingCoreSystem.IsCoreWing(ITEMGET(lpMsg->Item[i].btType, lpMsg->Item[i].wIndex)) == true && lpMsg->Item[i].btSocketOption[0] < 0xFE)
		{
			int iFree = g_WingCoreSystem.GetFreeCoreIndex(aIndex, WINGCORE_POS_INVENTORY, btCoreNew, MAX_PSTORE_OFFER_ITEM);

			if (iFree == -1)
			{
				g_Log.Add("[Personal Store][%s][%s] WingCore Free DB Not Exist!!", lpObj->AccountID, lpObj->Name);
				pResult.btResult = PSTORE_BUY_FAIL;
				IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
				this->GDReqBuyResult(lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
				return false;
			}

			btCoreOld[i] = lpMsg->Item[i].btSocketOption[0];
			btCoreNew[i] = iFree;
			iCoreCount++;
		}

		if (this->RemapPentagramJewels(aIndex, lpMsg->Item[i], btOldIndex[i], btNewIndex[i], btUsedIndex, iJewelCount[i]) == false)
		{
			g_Log.Add("[TransPentagramJewelInfoPShop][%s][%s] PentagramJewelIndex Area Not Exist!!", lpObj->AccountID, lpObj->Name);
			pResult.btResult = PSTORE_BUY_FAIL;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
			this->GDReqBuyResult(lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
			return false;
		}
	}

	if (lpMsg->iPriceZen != 0)
	{
		if (this->AddCurrency(aIndex, this->m_btCoinType, -lpMsg->iPriceZen, false) == false)
		{
			pResult.btResult = PSTORE_BUY_NOT_ENOUGH_PRICE;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
			this->GDReqBuyResult(lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, 0, 0, 0, 1);
			return false;
		}
	}

	if (lpMsg->iPriceBless != 0)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(14,13), lpMsg->iPriceBless, "Personal Store");	// 1406927E0
	}

	if (lpMsg->iPriceSoul != 0)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(14,14), lpMsg->iPriceSoul, "Personal Store");	// 1406927E0
	}

	for (int i = 0; i < iItemCount; i++)
	{
		if (iJewelCount[i] > 0)
		{
			SDHP_REQ_PSTORE_PENTAGRAM_TRANS pTrans;

			memset(&pTrans, 0, sizeof(pTrans));
			PHeadSubSetW((LPBYTE)&pTrans, 0x7C, 0x12, sizeof(pTrans));
			memcpy(pTrans.szName, lpObj->Name, MAX_ACCOUNT_LEN);
			memcpy(pTrans.szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);
			pTrans.iCount = iJewelCount[i];
			memcpy(pTrans.btOldIndex, btOldIndex[i], sizeof(pTrans.btOldIndex));
			memcpy(pTrans.btNewIndex, btNewIndex[i], sizeof(pTrans.btNewIndex));

			wsExDbCli.DataSend((char *)&pTrans, sizeof(pTrans));

			// the item keeps the jewel indexes of the buyer
			memcpy(lpMsg->Item[i].btSocketOption, btNewIndex[i], sizeof(lpMsg->Item[i].btSocketOption));
		}

		if (btCoreOld[i] != 0xFF)
		{
			// dump 14046BBF0
			SDHP_REQ_PSTORE_PENTAGRAM_TRANS pTrans;

			memset(&pTrans, 0, sizeof(pTrans));
			memset(pTrans.btOldIndex, 0xFF, sizeof(pTrans.btOldIndex));
			memset(pTrans.btNewIndex, 0xFF, sizeof(pTrans.btNewIndex));
			PHeadSubSetW((LPBYTE)&pTrans, 0x7C, 0x14, sizeof(pTrans));
			memcpy(pTrans.szName, lpObj->Name, MAX_ACCOUNT_LEN);
			memcpy(pTrans.szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);
			pTrans.iCount = 1;
			pTrans.btOldIndex[0] = btCoreOld[i];
			pTrans.btNewIndex[0] = btCoreNew[i];

			wsExDbCli.DataSend((char *)&pTrans, sizeof(pTrans));

			lpMsg->Item[i].btSocketOption[0] = btCoreNew[i];
		}

		this->GiveItemToGremory(aIndex, PSTORE_PAY_BOUGHT_ITEM, lpMsg->Item[i]);
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
	this->GDReqBuyResult(lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, lpMsg->iPriceZen, lpMsg->iPriceBless, lpMsg->iPriceSoul, 0);

	g_Log.Add("[Personal Store][%s][%s] Item Buy Success: Seller[%s] Offer:%d Items:%d Price(%d,%d,%d) Currency:%d", lpObj->AccountID,
		lpObj->Name, lpMsg->szSeller, lpMsg->btOfferIndex, iItemCount, lpMsg->iPriceZen, lpMsg->iPriceBless, lpMsg->iPriceSoul, this->m_btCoinType);
	g_SeasonPassMng.MissionProgress(aIndex, SEASONPASS_MISSION_PSHOP_BUY, iItemCount);	// dump DGAnsPersonalStoreBuyConfirmCheck
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140467EE0. Local physical-frame and
// PlayerData boundary; preserve original currency, tax, stack and expiry behavior.
void CPersonalStore::DGAnsNotifySeller(SDHP_PSTORE_NOTIFY_SELLER * lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(SDHP_PSTORE_NOTIFY_SELLER) || lpMsg->h.c != 0xC2 || lpMsg->h.headcode != 0x7C || lpMsg->h.subcode != 0x0E || ((lpMsg->h.sizeH << 8) | lpMsg->h.sizeL) != iSize)
	{
		return;
	}

	char szSeller[MAX_ACCOUNT_LEN+1];

	memset(szSeller, 0, sizeof(szSeller));
	memcpy(szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);

	LPOBJ lpObj = gObjFind(szSeller);

	if (lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return;
	}

	int aIndex = lpObj->m_Index;

	PMSG_PSTORE_SOLD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetWE((LPBYTE)&pMsg, S2C_PERSONAL_STORE, 0x0C, sizeof(pMsg));
	pMsg.unk5 = -1;
	memcpy(pMsg.szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);
	pMsg.btResult = lpMsg->btResult;
	pMsg.btOfferIndex = lpMsg->btOfferIndex;
	pMsg.btUnk16 = 1;
	memcpy(pMsg.szBuyer, lpMsg->szBuyer, MAX_ACCOUNT_LEN);

	if (lpMsg->btResult == 1)
	{
		int iZen = (lpMsg->iPriceZen != 0) ? this->GetTaxedPrice(lpMsg->iPriceZen, 0) : 0;
		int iBless = (lpMsg->iPriceBless != 0) ? this->GetTaxedPrice(lpMsg->iPriceBless, 1) : 0;
		int iSoul = (lpMsg->iPriceSoul != 0) ? this->GetTaxedPrice(lpMsg->iPriceSoul, 2) : 0;

		if (iZen > 0)
		{
			if (this->m_btCoinType == PSTORE_COIN_ZEN)
			{
				BYTE btSocket[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
				BYTE btOptSlot[3] = { 0xFF, 0xFF, 0xFF };

				// zen is delivered as a Gremory Case zen item, the amount is in the serial
				g_GremoryCase.GDReqInsertItem(aIndex, GC_STORAGE_PERSONAL_STORE, PSTORE_PAY_SELLER, ITEMGET(14,15), 0, 0, 0, 0, 0, 0, 0, 0,
					0, 0, btSocket, btOptSlot, g_GremoryCase.GetPersonalShopExpiryTime(PSTORE_PAY_SELLER), 0, iZen);
			}
			else
			{
				this->AddCurrency(aIndex, this->m_btCoinType, iZen, false);
			}
		}

		if (iBless > 0)
		{
			this->GiveStackToGremory(aIndex, ITEMGET(14,13), iBless);
		}

		if (iSoul > 0)
		{
			this->GiveStackToGremory(aIndex, ITEMGET(14,14), iSoul);
		}

		g_Log.Add("[Personal Store][%s][%s] Offer %d sold to [%s] Paid(%d,%d,%d) Currency:%d", lpObj->AccountID, lpObj->Name,
			lpMsg->btOfferIndex, pMsg.szBuyer, iZen, iBless, iSoul, this->m_btCoinType);
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if (lpMsg->iRemainOffers == 0)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,113), aIndex, 1);
		this->CloseStore(aIndex);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404687A0: request152 expands to reply156, inserting Result before the exact Buy payload.
// Local framing integration receives the physical length; currency behavior is unchanged for valid inputs.
void CPersonalStore::DGReqCurrencyCheck(SDHP_PSTORE_CURRENCY_CHECK * lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(SDHP_PSTORE_CURRENCY_CHECK) || lpMsg->h.c != 0xC2 || lpMsg->h.headcode != 0x7C || lpMsg->h.subcode != 0x15 || ((lpMsg->h.sizeH << 8) | lpMsg->h.sizeL) != iSize)
	{
		return;
	}

	SDHP_PSTORE_CURRENCY_CHECK_RESULT pMsg{};
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x16, sizeof(pMsg));
	pMsg.iServerIndex = lpMsg->iServerIndex;
	memcpy(&pMsg.Buy, &lpMsg->Buy, sizeof(pMsg.Buy));

	char szSeller[MAX_ACCOUNT_LEN+1]{};
	memcpy(szSeller, lpMsg->Buy.szSeller, MAX_ACCOUNT_LEN);

	LPOBJ lpSeller = gObjFind(szSeller);

	if (lpSeller != NULL && lpSeller->Type == OBJ_USER && lpSeller->m_PlayerData != nullptr && gObjIsConnected(lpSeller->m_Index) == TRUE)
	{
		if (lpMsg->Buy.iSellerZen == 0 || this->m_btCoinType == PSTORE_COIN_ZEN || this->AddCurrency(lpSeller->m_Index, this->m_btCoinType, lpMsg->Buy.iSellerZen, true) == true)
		{
			pMsg.btResult = 1;
		}
		else
		{
			MsgOutput(lpSeller->m_Index, Lang.GetText(lpSeller->m_iLangID,887), cManager.GetCoinTypeName(this->m_btCoinType));
		}
	}

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140699220: a free jewel index of the buyer for every errtel of the pentagram; lpOldIndex / lpNewIndex keep the
// item socket order (0xFE / 0xFF untouched)
bool CPersonalStore::RemapPentagramJewels(int aIndex, PSTORE_ITEM & Item, BYTE * lpOldIndex, BYTE * lpNewIndex, BYTE * lpUsedIndex, int & iCount)
{
	LPOBJ lpObj = &gObj[aIndex];

	iCount = 0;
	memcpy(lpOldIndex, Item.btSocketOption, 5);
	memcpy(lpNewIndex, Item.btSocketOption, 5);

	if (g_PentagramSystem.IsKindPentagram(ITEMGET(Item.btType, Item.wIndex)) == false)
	{
		return true;
	}

	for (int k = 0; k < 5; k++)
	{
		if (lpOldIndex[k] >= 0xFE)
		{
			continue;
		}

		int iFree = -1;

		for (int idx = 0; idx < 250 && iFree == -1; idx++)
		{
			bool bUsed = false;

			for (int n = 0; n < 250; n++)
			{
				if (lpObj->m_PlayerData->m_PentagramJewelInfo_Inven[n].btJewelIndex == idx)
				{
					bUsed = true;
					break;
				}
			}

			for (int n = 0; n < MAX_PSTORE_OFFER_ITEM*5 && bUsed == false; n++)
			{
				if (lpUsedIndex[n] == idx)
				{
					bUsed = true;
				}
			}

			if (bUsed == false)
			{
				iFree = idx;
			}
		}

		if (iFree == -1)
		{
			return false;
		}

		lpNewIndex[k] = iFree;

		for (int n = 0; n < MAX_PSTORE_OFFER_ITEM*5; n++)
		{
			if (lpUsedIndex[n] == 0xFF)
			{
				lpUsedIndex[n] = iFree;
				break;
			}
		}

		iCount++;
	}

	return true;
}

// dump 14046A7F0 / 14046AE70: pet level and errtels of the items of an offer
void CPersonalStore::GDReqOfferExtraInfo(int aIndex, char * szSeller, BYTE btOfferIndex, int iItemCount, PSTORE_ITEM * lpItem)
{
	bool bPet = false;
	SDHP_REQ_PSTORE_PENTAGRAM_INFO pJewel;
	SDHP_REQ_PSTORE_PENTAGRAM_INFO pCore;

	memset(&pJewel, 0, sizeof(pJewel));
	memset(&pCore, 0, sizeof(pCore));

	for (int i = 0; i < iItemCount && i < MAX_PSTORE_OFFER_ITEM; i++)
	{
		int iItemCode = ITEMGET(lpItem[i].btType, lpItem[i].wIndex);

		if (iItemCode == ITEMGET(13,4) || iItemCode == ITEMGET(13,5))
		{
			bPet = true;
		}

		if (g_PentagramSystem.IsKindPentagram(iItemCode) == true)
		{
			for (int k = 0; k < 5; k++)
			{
				if (lpItem[i].btSocketOption[k] < 0xFE)
				{
					pJewel.btJewelIndex[pJewel.iCount++] = lpItem[i].btSocketOption[k];
				}
			}
		}

		if (g_WingCoreSystem.IsCoreWing(iItemCode) == true && lpItem[i].btSocketOption[0] < 0xFE)
		{
			pCore.btJewelIndex[pCore.iCount++] = lpItem[i].btSocketOption[0];
		}
	}

	// dump 14046B970
	if (pCore.iCount > 0)
	{
		PHeadSubSetW((LPBYTE)&pCore, 0x7C, 0x13, sizeof(pCore));
		pCore.aIndex = aIndex;
		memcpy(pCore.szSeller, szSeller, MAX_ACCOUNT_LEN);

		wsExDbCli.DataSend((char *)&pCore, sizeof(pCore));
	}

	if (bPet == true)
	{
		SDHP_REQ_PSTORE_PET_INFO pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x0F, sizeof(pMsg));
		pMsg.aIndex = aIndex;
		memcpy(pMsg.szSeller, szSeller, MAX_ACCOUNT_LEN);
		pMsg.iInvenType = 5;
		pMsg.btOfferIndex = btOfferIndex;

		wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
	}

	if (pJewel.iCount > 0)
	{
		PHeadSubSetW((LPBYTE)&pJewel, 0x7C, 0x11, sizeof(pJewel));
		pJewel.aIndex = aIndex;
		memcpy(pJewel.szSeller, szSeller, MAX_ACCOUNT_LEN);

		wsExDbCli.DataSend((char *)&pJewel, sizeof(pJewel));
	}
}

// client B1:20 / B1:31 / B1:39 (dump 14061F6D0 / 14061F7D0 / 14061F750 -> 14046AA00): HarmonyOptionRenewal options of the offered items
void CPersonalStore::CGReqHarmonyInfo(PMSG_REQ_PSTORE_HARMONY_INFO * lpMsg, int aIndex, BYTE btMode)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnectedGP(aIndex) == FALSE)
	{
		return;
	}

	if (gObj[aIndex].m_PlayerData->m_bPStoreLoaded == false)
	{
		return;
	}

	char szSeller[MAX_ACCOUNT_LEN+1];

	memcpy(szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);
	szSeller[MAX_ACCOUNT_LEN] = 0;

	if (strlen(szSeller) == 0)
	{
		return;
	}

	BYTE btOfferIndex = lpMsg->btOfferIndex;

	if (btMode == PSTORE_HARMONY_ALL_OFFERS)
	{
		btOfferIndex = 0xFF;
	}
	else if (btMode == PSTORE_HARMONY_OFFER && btOfferIndex >= MAX_PSTORE_OFFER)
	{
		return;
	}

	SDHP_REQ_PSTORE_HARMONY_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x10, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.btMode = btMode;
	memcpy(pMsg.szSeller, szSeller, MAX_ACCOUNT_LEN);
	pMsg.btOfferIndex = btOfferIndex;

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 14046AAF0
void CPersonalStore::DGAnsHarmonyInfo(SDHP_ANS_PSTORE_HARMONY_INFO * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	PSTORE_HARMONY_INFO * lpInfo = (PSTORE_HARMONY_INFO *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_HARMONY_INFO));

	if (lpMsg->btMode == PSTORE_HARMONY_OFFER)
	{
		if (lpMsg->iCount != 1)
		{
			return;
		}

		PMSG_PSTORE_HARMONY_OFFER pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetW((LPBYTE)&pMsg, 0x55, 0x10, sizeof(pMsg));
		memcpy(pMsg.szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);
		pMsg.btOfferIndex = lpMsg->btOfferIndex;
		pMsg.btOption1 = lpInfo->btOption1;
		pMsg.wValue1 = lpInfo->wValue1;
		pMsg.btOption2 = lpInfo->btOption2;
		pMsg.wValue2 = lpInfo->wValue2;
		pMsg.btOption3 = lpInfo->btOption3;
		pMsg.wValue3 = lpInfo->wValue3;

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	if (lpMsg->btMode != PSTORE_HARMONY_ALL_OFFERS && lpMsg->btMode != PSTORE_HARMONY_OFFER_ITEMS)
	{
		return;
	}

	int iCount = lpMsg->iCount;
	int iMaxCount = (lpMsg->btMode == PSTORE_HARMONY_ALL_OFFERS) ? MAX_PSTORE_OFFER : MAX_PSTORE_OFFER_ITEM;

	if (iCount < 0)
	{
		iCount = 0;
	}

	if (iCount > iMaxCount)
	{
		iCount = iMaxCount;
	}

	BYTE SendBuff[sizeof(PMSG_PSTORE_HARMONY_LIST) + MAX_PSTORE_OFFER*sizeof(PMSG_PSTORE_HARMONY_ENTRY)];
	PMSG_PSTORE_HARMONY_LIST pMsg;
	int iSize = sizeof(pMsg);

	for (int i = 0; i < iCount; i++)
	{
		PMSG_PSTORE_HARMONY_ENTRY Entry;

		if (lpMsg->btMode == PSTORE_HARMONY_ALL_OFFERS)
		{
			Entry.btOfferIndex = lpInfo[i].btIndex;
			Entry.btItemIndex = 0;
		}
		else
		{
			Entry.btOfferIndex = lpMsg->btOfferIndex;
			Entry.btItemIndex = lpInfo[i].btIndex;
		}

		Entry.btOption1 = lpInfo[i].btOption1;
		Entry.wValue1 = lpInfo[i].wValue1;
		Entry.btOption2 = lpInfo[i].btOption2;
		Entry.wValue2 = lpInfo[i].wValue2;
		Entry.btOption3 = lpInfo[i].btOption3;
		Entry.wValue3 = lpInfo[i].wValue3;

		memcpy(&SendBuff[iSize], &Entry, sizeof(Entry));
		iSize += sizeof(Entry);
	}

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x55, (lpMsg->btMode == PSTORE_HARMONY_ALL_OFFERS) ? 0x3A : 0x03, iSize);
	memcpy(pMsg.szSeller, lpMsg->szSeller, MAX_ACCOUNT_LEN);
	pMsg.btCount = iCount;
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, SendBuff, iSize);
}

// dump 14046A8E0
void CPersonalStore::DGAnsPetInfo(SDHP_ANS_PSTORE_PET_INFO * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	PSTORE_PET_INFO * lpInfo = (PSTORE_PET_INFO *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_PET_INFO));

	for (int i = 0; i < lpMsg->iCount && i < MAX_PSTORE_OFFER_ITEM; i++)
	{
		PMSG_SEND_PET_ITEMINFO pMsg;
		int iLevel = lpInfo[i].btLevel;

		if (iLevel > MAX_PET_LEVEL)
		{
			iLevel = MAX_PET_LEVEL;
		}

		memset(&pMsg, 0, sizeof(pMsg));
		pMsg.h.set((LPBYTE)&pMsg, S2C_PET_ITEM_INFO, sizeof(pMsg));
		pMsg.PetType = (lpInfo[i].wItemCode == ITEMGET(13,4)) ? 1 : 0;
		pMsg.InvenType = lpMsg->iInvenType;
		pMsg.nPos = lpInfo[i].btPos;
		pMsg.Level = iLevel;
		pMsg.Exp = (int)(lpInfo[i].i64Exp - ((pMsg.PetType == 1) ? gPetItemExp.m_DarkHorseExpTable[iLevel] : gPetItemExp.m_DarkSpiritExpTable[iLevel]));
		pMsg.Dur = lpInfo[i].btDurability;

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// dump 14046AF50
void CPersonalStore::DGAnsPentagramInfo(SDHP_ANS_PSTORE_PENTAGRAM_INFO * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || lpMsg->btCount == 0 ||
		lpMsg->btCount > MAX_PSTORE_OFFER_ITEM*5)
	{
		return;
	}

	BYTE SendBuff[sizeof(PMSG_PSTORE_PENTAGRAM_INFO) + MAX_PSTORE_OFFER_ITEM*5*sizeof(PSTORE_PENTAGRAM_JEWEL)];
	PMSG_PSTORE_PENTAGRAM_INFO pMsg;
	int iSize = sizeof(pMsg);
	PSTORE_PENTAGRAM_JEWEL * lpJewel = (PSTORE_PENTAGRAM_JEWEL *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_PENTAGRAM_INFO));

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		PSTORE_PENTAGRAM_JEWEL Jewel = lpJewel[i];

		Jewel.btJewelPos = 3;
		memcpy(&SendBuff[iSize], &Jewel, sizeof(Jewel));
		iSize += sizeof(Jewel);
	}

	PHeadSubSetW((LPBYTE)&pMsg, 0xEE, 0x01, iSize);
	pMsg.btResult = 1;
	pMsg.btCount = lpMsg->btCount;
	pMsg.btJewelPos = 3;
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, SendBuff, iSize);
}

// dump 14046B290: the ExDataServer moved the errtel rows, the jewel lists in memory follow
void CPersonalStore::DGAnsPentagramTrans(SDHP_ANS_PSTORE_PENTAGRAM_TRANS * lpMsg)
{
	char szName[MAX_ACCOUNT_LEN+1];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, lpMsg->szName, MAX_ACCOUNT_LEN);

	LPOBJ lpObj = gObjFind(szName);

	if (lpObj == NULL || lpObj->Type != OBJ_USER || gObjIsConnected(lpObj->m_Index) == FALSE || lpMsg->btCount > 5)
	{
		return;
	}

	int aIndex = lpObj->m_Index;
	bool bChanged = false;
	PSTORE_PENTAGRAM_JEWEL * lpJewel = (PSTORE_PENTAGRAM_JEWEL *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_PENTAGRAM_TRANS));

	for (int k = 0; k < 5; k++)
	{
		if (lpMsg->btOldIndex[k] >= 0xFE)
		{
			continue;
		}

		if (lpMsg->btMode == 1)
		{
			bChanged |= g_PentagramSystem.DelPentagramJewelInfo(aIndex, 0, lpMsg->btOldIndex[k]);
			continue;
		}

		for (int i = 0; i < lpMsg->btCount; i++)
		{
			if (lpJewel[i].btJewelIndex != lpMsg->btOldIndex[k])
			{
				continue;
			}

			PSTORE_PENTAGRAM_JEWEL & Jewel = lpJewel[i];

			bChanged |= g_PentagramSystem.AddPentagramJewelInfo(aIndex, 0, lpMsg->btNewIndex[k], Jewel.btItemType, Jewel.wItemIndex,
				Jewel.btMainAttribute, Jewel.btLevel, Jewel.btRankOption[0], Jewel.btRankOption[1], Jewel.btRankOption[2], Jewel.btRankOption[3],
				Jewel.btRankOption[4], Jewel.btRankOption[5], Jewel.btRankOption[6], Jewel.btRankOption[7], Jewel.btRankOption[8], Jewel.btRankOption[9], Jewel.btSetOption);
			break;
		}
	}

	if (bChanged == true)
	{
		g_PentagramSystem.GCPentagramJewelInfo(aIndex, 0);
	}

	g_Log.Add("[Personal Store][%s][%s] Pentagram jewels %s (%d)", lpObj->AccountID, lpObj->Name, (lpMsg->btMode == 1) ? "sold" : "bought", lpMsg->btCount);
}

// dump 14046BA50: cores of the wings of an offer (client C5:96, position 3)
void CPersonalStore::DGAnsWingCoreInfo(SDHP_ANS_PSTORE_WINGCORE_INFO * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || lpMsg->btCount == 0 ||
		lpMsg->btCount > MAX_PSTORE_OFFER_ITEM*5)
	{
		return;
	}

	BYTE SendBuff[sizeof(PMSG_WINGCORE_INFO) + MAX_PSTORE_OFFER_ITEM*5*sizeof(WINGCORE_INFO)];
	PMSG_WINGCORE_INFO pMsg;
	int iSize = sizeof(pMsg);
	WINGCORE_INFO * lpInfo = (WINGCORE_INFO *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_WINGCORE_INFO));

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		WINGCORE_INFO Info = lpInfo[i];

		Info.btPos = WINGCORE_POS_PERSONAL_STORE;
		memcpy(&SendBuff[iSize], &Info, sizeof(Info));
		iSize += sizeof(Info);
	}

	PHeadSubSetW((LPBYTE)&pMsg, 0xC5, 0x96, iSize);
	pMsg.btCount = lpMsg->btCount;
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, SendBuff, iSize);
}

// dump 14046BCB0: the ExDataServer moved the core row, the list in memory and the DataServer follow
void CPersonalStore::DGAnsWingCoreTrans(SDHP_ANS_PSTORE_PENTAGRAM_TRANS * lpMsg)
{
	char szName[MAX_ACCOUNT_LEN+1];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, lpMsg->szName, MAX_ACCOUNT_LEN);

	LPOBJ lpObj = gObjFind(szName);

	if (lpObj == NULL || lpObj->Type != OBJ_USER || gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return;
	}

	if (lpMsg->btCount > 5)
	{
		g_Log.Add("[Personal Store][WingCore][%s][%s] ERROR - Invalid iCoreCnt: %d, %s %d", lpObj->AccountID, lpObj->Name, lpMsg->btCount,
			__FILE__, __LINE__);
		return;
	}

	int aIndex = lpObj->m_Index;
	BYTE btOldIndex = lpMsg->btOldIndex[0];

	if (btOldIndex >= 0xFE)
	{
		return;
	}

	// the seller: the entry is cleared in place with no log and the DataServer delete goes even when it is missing
	if (lpMsg->btMode == 1)
	{
		WINGCORE_INFO * lpEntry = g_WingCoreSystem.GetWingCoreInfo(aIndex, WINGCORE_POS_INVENTORY, btOldIndex);

		if (lpEntry != NULL)
		{
			lpEntry->Clear();
		}

		g_WingCoreSystem.GDReqDelWingCoreInfo(lpObj, WINGCORE_POS_INVENTORY, btOldIndex);
		g_WingCoreSystem.GCWingCoreInfo(aIndex);
		return;
	}

	if (lpMsg->btMode != 0)
	{
		return;
	}

	// the buyer: the row of the old index takes the new one, written in place (a full list gets no entry) and saved all the same
	WINGCORE_INFO * lpInfo = (WINGCORE_INFO *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_PSTORE_PENTAGRAM_TRANS));
	BYTE btNewIndex = lpMsg->btNewIndex[0];

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		if (lpInfo[i].btCoreIndex != btOldIndex)
		{
			continue;
		}

		g_WingCoreSystem.InsertWingCoreInfo(lpObj, WINGCORE_POS_INVENTORY, btNewIndex, lpInfo[i].wItemCode, lpInfo[i].btLevel,
			lpInfo[i].btOption1, lpInfo[i].btOption2);
		g_WingCoreSystem.GDReqAddWingCoreInfo(lpObj, WINGCORE_POS_INVENTORY, btNewIndex, lpInfo[i].wItemCode, lpInfo[i].btLevel,
			lpInfo[i].btOption1, lpInfo[i].btOption2);
		g_Log.Add("[Personal Store][TransWingCoreInfo][%s][%s] WingCore DB Save : DBIndex = %d, ItemType = %d, ItemIndex = %d, 1N = %d, 2N = %d",
			lpObj->AccountID, lpObj->Name, btNewIndex, lpInfo[i].wItemCode >> 9, lpInfo[i].wItemCode & 0x1FF, lpInfo[i].btOption1,
			lpInfo[i].btOption2);
		break;
	}

	g_WingCoreSystem.GCWingCoreInfo(aIndex);
}

//////////////////////////////////////////////////////////////////////
// GameServer -> client

void CPersonalStore::GCSendStoreState(int aIndex, BYTE btResult)
{
	this->GCSendResult(aIndex, 0x0A, btResult, gObj[aIndex].m_PlayerData->m_bPStoreOpen);
}

void CPersonalStore::GCSendResult(int aIndex, BYTE btSubCode, BYTE btResult, BYTE btValue)
{
	PMSG_PSTORE_RESULT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetWE((LPBYTE)&pMsg, S2C_PERSONAL_STORE, btSubCode, sizeof(pMsg));
	pMsg.unk5 = (btSubCode == 0x0A) ? 0 : -1;
	pMsg.btResult = btResult;
	pMsg.btValue = btValue;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 14046D950
void CPersonalStore::GCSendViewportOpen(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	PMSG_PSTORE_VIEWPORT_OPEN pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_PERSONAL_STORE_VIEWPORT, 0x14, sizeof(pMsg));
	pMsg.btIndexH = SET_NUMBERH(aIndex);
	pMsg.btIndexL = SET_NUMBERL(aIndex);
	memcpy(pMsg.szTitle, lpObj->m_PlayerData->m_szPStoreTitle, MAX_PSTORE_TITLE);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 14046DA20
void CPersonalStore::GCSendViewportClose(int aIndex)
{
	PMSG_PSTORE_VIEWPORT_CLOSE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_PERSONAL_STORE_VIEWPORT, 0x12, sizeof(pMsg));
	pMsg.btResult = 1;
	pMsg.btIndexH = SET_NUMBERH(aIndex);
	pMsg.btIndexL = SET_NUMBERL(aIndex);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	GSProtocol.MsgSendV2(&gObj[aIndex], (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 14046E320 (every second): titles of the new stores in the viewport
void CPersonalStore::SendViewportStores(int aIndex)
{
	if (this->m_bEnable == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// dump 14046E380 / 14046E38D: not while waiting the regen (RegenOk <= 0) nor while leaving (CloseCount <= -1)
	if (lpObj->Connected != PLAYER_PLAYING || lpObj->VpPlayer2 == NULL || lpObj->RegenOk > 0 || lpObj->CloseCount >= 0)
	{
		return;
	}

	// dump 14046E3C7: after a warpthe known stores are forgotten, so all of them are sent again
	if (lpObj->m_PlayerData->m_bPStoreViewportReset == true)
	{
		memset(lpObj->m_PlayerData->m_iPStoreViewport, 0, sizeof(lpObj->m_PlayerData->m_iPStoreViewport));
		lpObj->m_PlayerData->m_wPStoreViewportCount = 0;
		lpObj->m_PlayerData->m_bPStoreViewportReset = false;
	}

	BYTE SendBuff[sizeof(PMSG_PSTORE_VIEWPORT) + MAX_PSTORE_VIEWPORT * sizeof(PMSG_PSTORE_VIEWPORT_ENTRY)];
	int iStores[MAX_PSTORE_VIEWPORT];
	int iStoreCount = 0;
	int iNewCount = 0;
	int iSize = sizeof(PMSG_PSTORE_VIEWPORT);

	for (int i = 0; i < MAX_VIEWPORT && iStoreCount < MAX_PSTORE_VIEWPORT; i++)
	{
		if (lpObj->VpPlayer2[i].state != 2 || lpObj->VpPlayer2[i].type != OBJ_USER)
		{
			continue;
		}

		int tIndex = lpObj->VpPlayer2[i].number;

		// open stores, and the off-level characters (obj+0xE0D == 2, their title is the off-level text 610) only while
		// OffLevel.xml DisableInfoAbovePlayer is 0 (dump 14046E47F, byte 141E7C02D)
		if (ObjectMaxRange(tIndex) == FALSE || gObj[tIndex].Type != OBJ_USER ||
			(gObj[tIndex].m_PlayerData->m_bPStoreOpen == false && (gObj[tIndex].m_bOffLevel == false || g_OffLevel.m_General.DisableInfoAbovePlayer == true)))
		{
			continue;
		}

		iStores[iStoreCount++] = tIndex;

		bool bKnown = false;

		for (int n = 0; n < lpObj->m_PlayerData->m_wPStoreViewportCount; n++)
		{
			if (lpObj->m_PlayerData->m_iPStoreViewport[n] == tIndex)
			{
				bKnown = true;
				break;
			}
		}

		if (bKnown == true)
		{
			continue;
		}

		PMSG_PSTORE_VIEWPORT_ENTRY Entry;

		Entry.btIndexH = SET_NUMBERH(tIndex);
		Entry.btIndexL = SET_NUMBERL(tIndex);
		memcpy(Entry.szTitle, gObj[tIndex].m_PlayerData->m_szPStoreTitle, MAX_PSTORE_TITLE);

		memcpy(&SendBuff[iSize], &Entry, sizeof(Entry));
		iSize += sizeof(Entry);
		iNewCount++;
	}

	memcpy(lpObj->m_PlayerData->m_iPStoreViewport, iStores, iStoreCount * sizeof(int));
	lpObj->m_PlayerData->m_wPStoreViewportCount = iStoreCount;

	if (iNewCount > 0)
	{
		PMSG_PSTORE_VIEWPORT pMsg;

		PHeadSubSetW((LPBYTE)&pMsg, S2C_PERSONAL_STORE_VIEWPORT, 0x10, iSize);
		pMsg.btCount = iNewCount;
		memcpy(SendBuff, &pMsg, sizeof(pMsg));

		IOCP.DataSend(aIndex, SendBuff, iSize);
	}
}
