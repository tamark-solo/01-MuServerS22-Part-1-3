//////////////////////////////////////////////////////////////////////
// GremoryCase.cpp
// S22 Gremory Case: rewards stored by the DataServer (IGC_GremoryCase) in 4 storages (account, character,
// mobile, personal store), picked up into the inventory before RecvExpireDate.
#include "stdafx.h"
#include "GremoryCase.h"
#include "winutil.h"
#include "TLog.h"
#include "GameMain.h"
#include "DSProtocol.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "MuunSystem.h"
#include "configread.h"
#include "user.h"
#include "protocol.h"
#include "HarmonyOptionRenewal.h"
#include "PeriodItemEx.h"
#include "CollectItemCount.h"

CGremoryCase g_GremoryCase;

CGremoryCase::CGremoryCase(void)
{
	// dump 1404331C0
	for (int i = 0; i < MAX_GREMORYCASE_REWARD_TYPES; i++)
	{
		this->m_iRewardExpiryTime[i] = 0;
	}

	for (int i = 0; i < MAX_GREMORYCASE_PSHOP_TYPES; i++)
	{
		this->m_iPersonalShopExpiryTime[i] = 604800;
	}
}

CGremoryCase::~CGremoryCase(void)
{
}

// dump 1404332E0
void CGremoryCase::Load(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node expiry = file.child("GremoryCase").child("RewardExpiryTime");

	for (pugi::xml_node use = expiry.child("General").child("Use"); use; use = use.next_sibling())
	{
		int iType = use.attribute("Type").as_int(0);

		if (iType < 1 || iType >= MAX_GREMORYCASE_REWARD_TYPES)
		{
			g_Log.MsgBox("[GremoryCase] Wrong Type %d", iType);
			continue;
		}

		this->m_iRewardExpiryTime[iType] = use.attribute("Time").as_int(0);
	}

	for (pugi::xml_node use = expiry.child("PersonalShop").child("Use"); use; use = use.next_sibling())
	{
		int iType = use.attribute("Type").as_int(0);

		if (iType < 0 || iType >= MAX_GREMORYCASE_PSHOP_TYPES)
		{
			g_Log.MsgBox("[GremoryCase] Wrong Type %d", iType);
			continue;
		}

		this->m_iPersonalShopExpiryTime[iType] = use.attribute("Time").as_int(0);
	}
}

int CGremoryCase::GetMaxItemCount(int iStorageType)
{
	return (iStorageType == GC_STORAGE_PERSONAL_STORE) ? 150 : 50;
}

bool CGremoryCase::MakeItem(GREMORYCASE_ITEM_DATA & Data, CItem & Item)
{
	int iType = ITEMGET(Data.btItemType, Data.wItemIndex);

	Item.Clear();

	if (IsItem(iType) == false)
	{
		return false;
	}

	Item.m_Level = Data.btLevel;
	Item.m_JewelOfHarmonyOption = Data.btJewelOfHarmony;
	Item.Convert(iType, Data.btSkill, Data.btLuck, Data.btOption, (BYTE)Data.wNewOption, Data.btSetOption, Data.btItemOptionEx,
		Data.btSocketOption, Data.btBonusSocketOption, 0, CURRENT_DB_VERSION);

	for (int i = 0; i < MAX_ITEM_EXTOPTION; i++)
	{
		Item.m_ExtOption[i] = Data.btOptSlot[i];
	}

	Item.m_Durability = (Data.btDurability != 0) ? Data.btDurability : ItemGetDurability(iType, Data.btLevel, Item.IsExtItem(), Item.IsSetItem());
	Item.m_Number = Data.dwSerial;
	return true;
}

void CGremoryCase::MakeClientItem(GREMORYCASE_ITEM_DATA & Data, PMSG_GREMORYCASE_ITEM & Item, DWORD dwNew)
{
	CItem TempItem;

	memset(&Item, 0, sizeof(Item));
	Item.btStorageType = Data.btStorageType;
	Item.btRewardSource = Data.btRewardSource;
	Item.dwSerial = Data.dwSerial;

	this->MakeItem(Data, TempItem);
	ItemByteConvert(Item.btItemInfo, TempItem);

	Item.dwRecvDate = (DWORD)Data.i64RecvDate;
	Item.dwExpireDate = (DWORD)Data.i64RecvExpireDate;
	Item.dwNew = dwNew;
}

// dump 140439C70: only the request, the reward leaves the storage with the DataServer answer (DGAnsExpireItem)
void CGremoryCase::CheckGCPeriodProc(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[GremoryCase][Error][CheckGCPeriodProc] lpObj is NULL [%s, %d]", __FILE__, __LINE__);
		return;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	ULONGLONG ui64Now = GetTickCount64();

	if (ui64Now - lpObj->m_PlayerData->m_ui64GremoryCasePeriodTick < 60000)
	{
		return;
	}

	lpObj->m_PlayerData->m_ui64GremoryCasePeriodTick = ui64Now;

	INT64 i64CurrentDate = time(NULL);	// dump 140439C50 -> 14043A210

	for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
	{
		GREMORYCASE_ITEM_DATA & Data = lpObj->m_PlayerData->m_GremoryCase[i];

		if (Data.i64RecvExpireDate == 0 || i64CurrentDate < Data.i64RecvExpireDate)
		{
			continue;
		}

		this->LogItem("DBReqGCItemExpire", lpObj, Data, false);
		this->GDReqExpireItem(lpObj->m_Index, Data);
	}
}

static void GremoryCaseFormatDate(INT64 i64Date, char * szDate, size_t iSize)
{
	__time64_t tDate = i64Date;
	struct tm tmDate;

	szDate[0] = 0;

	if (_localtime64_s(&tmDate, &tDate) == 0)
	{
		strftime(szDate, iSize, "%Y:%m:%d %H:%M:%S", &tmDate);
	}
}

// szTag: DBReqGCItemInsert (140433560), DBReqGCItemExpire (140439C70 / 140437550) or DBReqGCItemRecv (1404366C0, with the item expire date)
void CGremoryCase::LogItem(const char * szTag, LPOBJ lpObj, GREMORYCASE_ITEM_DATA & Data, bool bItemExpire)
{
	char szRecvDate[32];
	char szExpireDate[32];
	char szItemExpire[48] = { 0 };
	BYTE btExOption[MAX_EXOPTION_SIZE] = { 0 };
	CItem Item;
	int iType = ITEMGET(Data.btItemType, Data.wItemIndex);

	GremoryCaseFormatDate(Data.i64RecvDate, szRecvDate, sizeof(szRecvDate));
	GremoryCaseFormatDate(Data.i64RecvExpireDate, szExpireDate, sizeof(szExpireDate));

	if (bItemExpire == true)
	{
		char szDate[32] = "None";

		if (Data.i64ItemExpireDate > 0)
		{
			GremoryCaseFormatDate(Data.i64ItemExpireDate, szDate, sizeof(szDate));
		}

		sprintf(szItemExpire, " ItemExpire:[%s]", szDate);
	}

	this->MakeItem(Data, Item);
	ItemIsBufExOption(btExOption, &Item);

	g_Log.Add("[GI][%s] [%s][%s] GC GCType[%d,%d] [%s,%d,%d,%d,%d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d] SC[%d,%d,%d,%d,%d] BonusOption[%d] OptSlot[%d,%d,%d] Recv:[%s] Expire:[%s]%s",
		szTag, lpObj->AccountID, lpObj->Name, Data.btStorageType, Data.btRewardSource, (IsItem(iType) == true) ? ItemAttribute[iType].Name : "", Data.btLevel,
		Data.btSkill, Data.btLuck, Data.btOption, Data.btDurability, btExOption[0], btExOption[1], btExOption[2], btExOption[3], btExOption[4],
		btExOption[5], btExOption[6], btExOption[7], btExOption[8], btExOption[9], btExOption[10], Data.btSetOption, Data.btSocketOption[0],
		Data.btSocketOption[1], Data.btSocketOption[2], Data.btSocketOption[3], Data.btSocketOption[4], Data.btBonusSocketOption, Data.btOptSlot[0],
		Data.btOptSlot[1], Data.btOptSlot[2], szRecvDate, szExpireDate, szItemExpire);
}

// dump 1404373A0
void CGremoryCase::GDReqExpireItem(int iIndex, GREMORYCASE_ITEM_DATA & Data)
{
	if (ObjectMaxRange(iIndex) == FALSE || gObjIsConnected(iIndex) == FALSE || gObj[iIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[GremoryCase][DBReqGCItemExpire] #1 MapServerMove User. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[GremoryCase][DBReqGCItemExpire] #2 MapServerMove User. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[GremoryCase][DBReqGCItemExpire] #3 MapServerMove User. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	this->GDReqUseItem(iIndex, Data, 0x01, 2);
}

// dump 1404354A0
void CGremoryCase::GDReqStorageItemList(int iIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	gObj[iIndex].m_PlayerData->m_bGremoryCaseDBInfo = false;

	_stReqGremoryCaseItemList pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF4, 0x10, sizeof(pMsg));
	memcpy(pMsg.szAccountID, gObj[iIndex].AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, gObj[iIndex].Name, MAX_ACCOUNT_LEN);
	pMsg.wIndex = iIndex;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 140435550
void CGremoryCase::DGAnsStorageItemList(LPBYTE lpRecv)
{
	_stAnsGremoryCaseItemList * lpMsg = (_stAnsGremoryCaseItemList *)lpRecv;
	GREMORYCASE_ITEM_DATA * lpItem = (GREMORYCASE_ITEM_DATA *)(lpRecv + sizeof(_stAnsGremoryCaseItemList));

	int iIndex = lpMsg->wIndex;

	if (ObjectMaxRange(iIndex) == FALSE || gObj[iIndex].Type != OBJ_USER || gObjIsConnected(iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemSelect] #1 MapServerMove User. Can't Open Gremory Case [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemSelect] #2 MapServerMove User. Can't Open Gremory Case [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemSelect] #3 MapServerMove User. Can't Open Gremory Case [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (gObjIsAccontConnect(iIndex, lpObj->AccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive GremoryCaseSelect information doesn't match the user. [%s][%d]", lpObj->AccountID, iIndex);
		return;
	}

	if (lpMsg->btResult == 0)
	{
		g_Log.Add("[GremoryCase][Error][DBAnsGCItemSelect] GC Info Load Fail!! [%s][%s] %s %d", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	for (int i = 0; i < MAX_GREMORYCASE_STORAGE_TYPES; i++)
	{
		lpObj->m_PlayerData->m_iGremoryCaseCount[i] = 0;
	}

	if (lpMsg->wCount > MAX_GREMORYCASE_ITEMS)
	{
		g_Log.Add("[GremoryCase][Error][DBAnsGCItemSelect] higher than MAX_GC_ITEM_LIST [%s][%s][%d] %s %d", lpObj->AccountID, lpObj->Name, lpMsg->wCount,
			__FILE__, __LINE__);
		return;
	}

	lpObj->m_PlayerData->m_bGremoryCaseDBInfo = true;

	for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
	{
		lpObj->m_PlayerData->m_GremoryCase[i].Clear();
	}

	// the items keep the order of the DataServer list; a storage over its maximum stops the load (dump 14043581C)
	static const char * szMaxName[MAX_GREMORYCASE_STORAGE_TYPES] = { "MAX_GC_ACCOUNT", "MAX_GC_CHAR", "MAX_GC_MOBILE", "MAX_GC_PSTORE" };

	for (int i = 0; i < lpMsg->wCount; i++)
	{
		int iStorageType = lpItem[i].btStorageType;

		if (iStorageType >= 1 && iStorageType <= MAX_GREMORYCASE_STORAGE_TYPES &&
			++lpObj->m_PlayerData->m_iGremoryCaseCount[iStorageType-1] > this->GetMaxItemCount(iStorageType))
		{
			g_Log.Add("[GremoryCase][Error][DBAnsGCItemSelect] higher than %s [%s][%s] %s %d", szMaxName[iStorageType-1], lpObj->AccountID, lpObj->Name,
				__FILE__, __LINE__);
			lpObj->m_PlayerData->m_bGremoryCaseDBInfo = false;
			return;
		}

		lpObj->m_PlayerData->m_GremoryCase[i] = lpItem[i];
	}

	char szTag[48];

	sprintf(szTag, "DBAnsGCItemSelect][Result:%d", lpMsg->btResult);

	for (int i = 0; i < lpMsg->wCount; i++)
	{
		this->LogItem(szTag, lpObj, lpObj->m_PlayerData->m_GremoryCase[i], false);
	}

	g_Log.Add("[GI][DBAnsGCItemSelect] Gremory Case Count [%d]", lpMsg->wCount);

	this->GCSendStorageItemList(iIndex);
	this->CheckIsInStorageItemAboutToExpire(iIndex);
	this->CheckIsStorageFull(iIndex);
	this->GDReqHarmonyLoad(iIndex);	// dump 1404362C2
}

// dump 1404380F0 / 140433560
void CGremoryCase::GDReqAddItemToGremoryCase(int iIndex, _stGremoryCaseItem stItem, int iDaysToExpire)
{
	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false)
	{
		g_Log.Add("[GremoryCase][Error][InsertItemList_GC] GC Info Not Load. return!! [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (stItem.btStorageType < 1 || stItem.btStorageType > MAX_GREMORYCASE_STORAGE_TYPES)
	{
		return;
	}

	// sockets / pentagram slots / muun evolution stone target, as given by the reward
	CItem Item;
	BYTE SocketOption[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
	BYTE SocketOptionIndex = 0;

	Item.m_Type = stItem.wItemID;
	Item.m_Level = stItem.btItemLevel;

	if (g_SocketOptionSystem.IsEnableSocketItem(&Item) == true)
	{
		g_SocketOptionSystem.MakeSocketSlot(&Item, (stItem.btItemSocketCount == 0) ? (rand() % 5 + 1) : stItem.btItemSocketCount);
		memcpy(SocketOption, Item.m_SocketOption, sizeof(SocketOption));
		SocketOptionIndex = 0xFF;
	}

	else if (g_PentagramSystem.IsKindPentagram(stItem.wItemID) == true)
	{
		SocketOptionIndex = stItem.btItemMainAttribute;

		if (stItem.btItemSocketCount == GC_PENTAGRAM_NO_SLOTS)
		{
			memset(SocketOption, 0xFF, sizeof(SocketOption));
		}

		else if (stItem.btItemSocketCount == 0)
		{
			// the rolled 1 / 0 slot flags (1405BE340) become open 0xFE / closed 0xFF slots, as the dump reward paths that roll a
			// pentagram into the Gremory Case do (LuaCreateItemBagItem 1400C39A0, iSocketCount -2). Only the GM gift (CGMMng 450,
			// 1404164D3) stores the raw flags
			BYTE btEnableSlot[5] = { 0, 0, 0, 0, 0 };

			g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, stItem.wItemID);

			for (int k = 0; k < 5; k++)
			{
				SocketOption[k] = (btEnableSlot[k] == 1) ? 0xFE : 0xFF;
			}
		}

		else
		{
			BYTE Slot[5] = { 0, 0, 0, 0, 0 };

			for (int k = 0; k < stItem.btItemSocketCount && k < 5; k++)
			{
				Slot[k] = 1;
			}

			g_PentagramSystem.MakePentagramSocketSlot(&Item, Slot[0], Slot[1], Slot[2], Slot[3], Slot[4]);
			memcpy(SocketOption, Item.m_SocketOption, sizeof(SocketOption));
		}
	}

	else if (g_CMuunSystem.IsStoneofEvolution(stItem.wItemID) == TRUE)
	{
		int iMuunEvolutionItemID = ITEMGET(stItem.wMuunEvoItemType, stItem.btMuunEvoItemIndex);

		SocketOption[0] = iMuunEvolutionItemID >> 8;
		SocketOption[1] = ITEM_GET_INDEX(iMuunEvolutionItemID);
	}

	else
	{
		memcpy(SocketOption, stItem.btItemExcSlot, sizeof(SocketOption));
	}

	int iRecvDuration = (stItem.btRewardSource < MAX_GREMORYCASE_REWARD_TYPES) ? this->m_iRewardExpiryTime[stItem.btRewardSource] : 0;

	if (iRecvDuration <= 0)
	{
		iRecvDuration = iDaysToExpire * 24 * 60 * 60;
	}

	BYTE OptSlot[3] = { 0xFF, 0xFF, 0xFF };

	this->GDReqInsertItem(iIndex, stItem.btStorageType, stItem.btRewardSource, stItem.wItemID, stItem.btItemLevel, stItem.btItemDurability,
		stItem.btItemSkill, stItem.btItemLuck, stItem.btItemOption, stItem.btItemSetOption, 0, 0, stItem.btItemExcOption, SocketOptionIndex,
		SocketOption, OptSlot, iRecvDuration, 0, 0);
}

// dump 1404380F0
void CGremoryCase::GDReqInsertItem(int iIndex, BYTE btStorageType, BYTE btRewardSource, int iItemCode, BYTE btLevel, BYTE btDurability, BYTE btSkill,
	BYTE btLuck, BYTE btOption, BYTE btSetOption, BYTE btItemOptionEx, BYTE btJewelOfHarmony, WORD wNewOption, BYTE btBonusSocketOption,
	LPBYTE lpSocketOption, LPBYTE lpOptSlot, DWORD dwRecvDuration, DWORD dwItemDuration, INT64 i64ItemSerial)
{
	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false)
	{
		g_Log.Add("[GremoryCase][Error][InsertItemList_GC] GC Info Not Load. return!! [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (btStorageType < 1 || btStorageType > MAX_GREMORYCASE_STORAGE_TYPES)
	{
		return;
	}

	// dump 140433560: the DataServer request itself
	if (lpObj->Connected < PLAYER_LOGGED || lpObj->CloseType != -1)
	{
		return;
	}

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[GremoryCase][DBReqGCItemInsert] #1 MapServerMove User. Can't Open Gremory Case [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[GremoryCase][DBReqGCItemInsert] #2 MapServerMove User. Can't Open Gremory Case [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[GremoryCase][DBReqGCItemInsert] #3 MapServerMove User. Can't Open Gremory Case [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	_stReqAddItemToGremoryCase pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF4, 0x00, sizeof(pMsg));
	pMsg.wIndex = iIndex;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.btStorageType = btStorageType;
	pMsg.btRewardSource = btRewardSource;
	pMsg.btItemType = ITEM_GET_TYPE(iItemCode);
	pMsg.wItemIndex = ITEM_GET_INDEX(iItemCode);
	pMsg.btLevel = btLevel;
	pMsg.btDurability = btDurability;
	pMsg.btSkill = btSkill;
	pMsg.btLuck = btLuck;
	pMsg.btOption = btOption;
	pMsg.btSetOption = btSetOption;
	pMsg.btItemOptionEx = btItemOptionEx;
	pMsg.btJewelOfHarmony = btJewelOfHarmony;
	pMsg.wNewOption = wNewOption;
	pMsg.btBonusSocketOption = btBonusSocketOption;
	memcpy(pMsg.btSocketOption, lpSocketOption, sizeof(pMsg.btSocketOption));
	memcpy(pMsg.btOptSlot, lpOptSlot, sizeof(pMsg.btOptSlot));
	pMsg.dwRecvDuration = dwRecvDuration;
	pMsg.dwItemDuration = dwItemDuration;
	pMsg.i64RecvDate = time(NULL);
	pMsg.i64RecvExpireDate = pMsg.i64RecvDate + dwRecvDuration;
	pMsg.i64ItemExpireDate = (dwItemDuration != 0) ? pMsg.i64RecvDate + dwItemDuration : 0;
	pMsg.i64ItemSerial = i64ItemSerial;

	GREMORYCASE_ITEM_DATA Data;

	Data.Clear();
	Data.btStorageType = btStorageType;
	Data.btRewardSource = btRewardSource;
	Data.btItemType = pMsg.btItemType;
	Data.wItemIndex = pMsg.wItemIndex;
	Data.btLevel = btLevel;
	Data.btDurability = btDurability;
	Data.btSkill = btSkill;
	Data.btLuck = btLuck;
	Data.btOption = btOption;
	Data.btSetOption = btSetOption;
	Data.btItemOptionEx = btItemOptionEx;
	Data.btJewelOfHarmony = btJewelOfHarmony;
	Data.wNewOption = wNewOption;
	Data.btBonusSocketOption = btBonusSocketOption;
	memcpy(Data.btSocketOption, pMsg.btSocketOption, sizeof(Data.btSocketOption));
	memcpy(Data.btOptSlot, pMsg.btOptSlot, sizeof(Data.btOptSlot));
	Data.i64RecvDate = pMsg.i64RecvDate;
	Data.i64RecvExpireDate = pMsg.i64RecvExpireDate;

	this->LogItem("DBReqGCItemInsert", lpObj, Data, false);
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404382B0 / sub_140433B00: the reward of a character that is not connected (Labyrinth league
// winner 140446CE3). The same C1 F4:00 insert with the account and name of the reward and wIndex 0xFFFF (the DataServer stores it
// by account / name, DGAnsAddItemToGremoryCase drops the answer); no sockets, empty option slots, serial 0
void CGremoryCase::GDReqAddItemToGremoryCaseOffline(char * szAccountID, char * szName, _stGremoryCaseItem stItem, int iDaysToExpire)
{
	if (szAccountID == NULL || szName == NULL)
	{
		return;
	}

	if (stItem.btStorageType < 1 || stItem.btStorageType > MAX_GREMORYCASE_STORAGE_TYPES)
	{
		return;
	}

	int iRecvDuration = (stItem.btRewardSource < MAX_GREMORYCASE_REWARD_TYPES) ? this->m_iRewardExpiryTime[stItem.btRewardSource] : 0;

	if (iRecvDuration <= 0)
	{
		iRecvDuration = iDaysToExpire * 24 * 60 * 60;
	}

	_stReqAddItemToGremoryCase pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF4, 0x00, sizeof(pMsg));
	pMsg.wIndex = 0xFFFF;
	memcpy(pMsg.szAccountID, szAccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN);
	pMsg.btStorageType = stItem.btStorageType;
	pMsg.btRewardSource = stItem.btRewardSource;
	pMsg.btItemType = ITEM_GET_TYPE(stItem.wItemID);
	pMsg.wItemIndex = ITEM_GET_INDEX(stItem.wItemID);
	pMsg.btLevel = stItem.btItemLevel;
	pMsg.btDurability = stItem.btItemDurability;
	pMsg.btSkill = stItem.btItemSkill;
	pMsg.btLuck = stItem.btItemLuck;
	pMsg.btOption = stItem.btItemOption;
	pMsg.btSetOption = stItem.btItemSetOption;
	pMsg.wNewOption = stItem.btItemExcOption;
	memset(pMsg.btSocketOption, 0xFF, sizeof(pMsg.btSocketOption));
	memset(pMsg.btOptSlot, 0xFF, sizeof(pMsg.btOptSlot));
	pMsg.dwRecvDuration = iRecvDuration;
	pMsg.i64RecvDate = time(NULL);
	pMsg.i64RecvExpireDate = pMsg.i64RecvDate + iRecvDuration;

	g_Log.Add("[GremoryCase][DBReqGCItemInsert][Offline] [%s][%s] Storage:%d Source:%d Item:%d Level:%d Durability:%d Duration:%d",
		pMsg.szAccountID, pMsg.szName, pMsg.btStorageType, pMsg.btRewardSource, stItem.wItemID, pMsg.btLevel, pMsg.btDurability, iRecvDuration);
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_140433FC0, cache insertion/eviction
// sub_1404386A0 and client receive sub_140438FA0. Local correction rejects SQL
// errors and mismatched account/character before mutating the cache/counts.
// Original72-byte prefix remains; paired SDK reply adds the request identity.
void CGremoryCase::DGAnsAddItemToGremoryCase(_stAnsAddItemToGremoryCase * lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(_stAnsAddItemToGremoryCase) || lpMsg->h.c != 0xC1 || lpMsg->h.headcode != 0xF4 || lpMsg->h.subcode != 0 || lpMsg->h.size != iSize)
	{
		return;
	}

	int iIndex = (short)lpMsg->wIndex;

	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (gObjIsConnected(iIndex) == FALSE || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || strncmp(lpObj->AccountID, lpMsg->szAccountID, MAX_ACCOUNT_LEN) != 0 || strncmp(lpObj->Name, lpMsg->szName, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemInsert] #1 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemInsert] #2 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemInsert] #3 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (gObjIsAccontConnect(iIndex, lpObj->AccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive GremoryCaseInsert information doesn't match the user. [%s][%d]", lpObj->AccountID, iIndex);
		return;
	}

	GREMORYCASE_ITEM_DATA NewData;

	NewData.Clear();
	NewData.btStorageType = lpMsg->btStorageType;
	NewData.btRewardSource = lpMsg->btRewardSource;
	NewData.btItemType = lpMsg->btItemType;
	NewData.wItemIndex = lpMsg->wItemIndex;
	NewData.btLevel = lpMsg->btLevel;
	NewData.btDurability = lpMsg->btDurability;
	NewData.btSkill = lpMsg->btSkill;
	NewData.btLuck = lpMsg->btLuck;
	NewData.btOption = lpMsg->btOption;
	NewData.btSetOption = lpMsg->btSetOption;
	NewData.btItemOptionEx = lpMsg->btItemOptionEx;
	NewData.btJewelOfHarmony = lpMsg->btJewelOfHarmony;
	NewData.wNewOption = lpMsg->wNewOption;
	NewData.btBonusSocketOption = lpMsg->btBonusSocketOption;
	memcpy(NewData.btSocketOption, lpMsg->btSocketOption, sizeof(NewData.btSocketOption));
	memcpy(NewData.btOptSlot, lpMsg->btOptSlot, sizeof(NewData.btOptSlot));
	NewData.dwSerial = lpMsg->dwSerial;
	NewData.i64RecvDate = lpMsg->i64RecvDate;
	NewData.i64RecvExpireDate = lpMsg->i64RecvExpireDate;
	NewData.i64ItemExpireDate = lpMsg->i64ItemExpireDate;
	NewData.i64ItemSerial = lpMsg->i64ItemSerial;

	char szTag[64];

	if (lpMsg->btResult != 0)
	{
		sprintf(szTag, "Error][DBAnsGCItemInsert][Result:%d", lpMsg->btResult);
		this->LogItem(szTag, lpObj, NewData, false);
		return;
	}

	int iStorageType = lpMsg->btStorageType;
	int * lpCount = lpObj->m_PlayerData->m_iGremoryCaseCount;

	// storage full: the oldest reward of the storage (of the first 50 found, dump 1404386A0) leaves it
	if (iStorageType >= 1 && iStorageType <= MAX_GREMORYCASE_STORAGE_TYPES && lpCount[iStorageType-1] >= this->GetMaxItemCount(iStorageType))
	{
		int iOldest = -1;
		int iFound = 0;

		for (int i = 0; i < MAX_GREMORYCASE_ITEMS && iFound < 50; i++)
		{
			GREMORYCASE_ITEM_DATA* lpData = &lpObj->m_PlayerData->m_GremoryCase[i];

			if (lpData->btStorageType != iStorageType || lpData->dwSerial == 0)
			{
				continue;
			}

			iFound++;

			if (iOldest == -1 || lpData->i64RecvDate < lpObj->m_PlayerData->m_GremoryCase[iOldest].i64RecvDate)
			{
				iOldest = i;
			}
		}

		if (iOldest != -1)
		{
			static const char * szCountName[MAX_GREMORYCASE_STORAGE_TYPES] = { "m_iGCAcItemCnt", "m_iGCChItemCnt", "m_iGCMuMobileCnt", "m_iGCPStoreItemCnt" };
			GREMORYCASE_ITEM_DATA* lpData = &lpObj->m_PlayerData->m_GremoryCase[iOldest];

			this->LogItem("DBReqGCItemDel", lpObj, *lpData, false);

			if (--lpCount[iStorageType-1] < 0)
			{
				lpCount[iStorageType-1] = 0;
				g_Log.Add("[GremoryCase][Error][DBAnsGCItemInsert] under 0 %s [%s][%s]", szCountName[iStorageType-1], lpObj->AccountID, lpObj->Name);
			}

			this->GDReqUseItem(iIndex, *lpData, 0x04, 3);	// dump 140437CC0
			this->GCSendRemoveItem(iIndex, *lpData);
			lpData->Clear();
		}
	}

	int iSlot = -1;

	for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
	{
		GREMORYCASE_ITEM_DATA* lpData = &lpObj->m_PlayerData->m_GremoryCase[i];

		if (lpData->btStorageType == 0 && lpData->i64RecvDate == 0)
		{
			iSlot = i;
			break;
		}
	}

	if (iSlot == -1 || iStorageType < 1 || iStorageType > MAX_GREMORYCASE_STORAGE_TYPES)
	{
		return;
	}

	static const char * szMaxName[MAX_GREMORYCASE_STORAGE_TYPES] = { "MAX_GC_ACCOUNT", "MAX_GC_CHAR", "MAX_GC_MOBILE", "MAX_GC_PSTORE" };

	if (++lpCount[iStorageType-1] > this->GetMaxItemCount(iStorageType))
	{
		lpCount[iStorageType-1] = this->GetMaxItemCount(iStorageType);
		g_Log.Add("[GremoryCase][Error][DBAnsGCItemInsert] higher than %s [%s][%s] %s %d", szMaxName[iStorageType-1], lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	GREMORYCASE_ITEM_DATA* lpData = &lpObj->m_PlayerData->m_GremoryCase[iSlot];

	*lpData = NewData;

	PMSG_RECEIVE_GREMORYCASE_ITEM pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0x4F, 0x01, sizeof(pMsg));
	this->MakeClientItem(*lpData, pMsg.m_ReceivedItem, 1);

	IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);	// dump 140438FA0

	if (iStorageType == GC_STORAGE_PERSONAL_STORE)
	{
		this->GDReqHarmonyLoad(iIndex);	// dump 1403CF790
	}

	sprintf(szTag, "DBAnsGCItemInsert][Result:%d", lpMsg->btResult);
	this->LogItem(szTag, lpObj, *lpData, false);
}

// dump 1403CF790
void CGremoryCase::GDReqHarmonyLoad(int iIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || gObj[iIndex].Type != OBJ_USER)
	{
		return;
	}

	SDHP_REQ_GREMORYCASE_HARMONY_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7D, 0x11, sizeof(pMsg));
	pMsg.iUserIndex = iIndex;
	pMsg.btStorageType = GC_STORAGE_PERSONAL_STORE;
	memcpy(pMsg.szAccountID, gObj[iIndex].AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, gObj[iIndex].Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1403CF870: the options of the stored items with an item serial go to the client
void CGremoryCase::DGAnsHarmonyLoad(LPBYTE lpRecv)
{
	SDHP_ANS_GREMORYCASE_HARMONY_LOAD * lpMsg = (SDHP_ANS_GREMORYCASE_HARMONY_LOAD *)lpRecv;
	SDHP_GREMORYCASE_HARMONY_ITEM * lpItem = (SDHP_GREMORYCASE_HARMONY_ITEM *)(lpRecv + sizeof(SDHP_ANS_GREMORYCASE_HARMONY_LOAD));
	int iIndex = lpMsg->iUserIndex;

	if (ObjectMaxRange(iIndex) == FALSE || gObj[iIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];
	BYTE btBuf[4096] = { 0 };
	PMSG_GREMORYCASE_HARMONY_LIST * lpList = (PMSG_GREMORYCASE_HARMONY_LIST *)btBuf;
	PMSG_GREMORYCASE_HARMONY_ENTRY * lpEntry = (PMSG_GREMORYCASE_HARMONY_ENTRY *)(btBuf + sizeof(PMSG_GREMORYCASE_HARMONY_LIST));
	int iCount = 0;

	for (int n = 0; n < lpMsg->iCount; n++)
	{
		for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
		{
			GREMORYCASE_ITEM_DATA & Data = lpObj->m_PlayerData->m_GremoryCase[i];

			if (Data.i64ItemSerial != lpItem[n].i64Serial)
			{
				continue;
			}

			if (sizeof(PMSG_GREMORYCASE_HARMONY_LIST) + (iCount + 1) * sizeof(PMSG_GREMORYCASE_HARMONY_ENTRY) <= sizeof(btBuf))
			{
				PMSG_GREMORYCASE_HARMONY_ENTRY & Entry = lpEntry[iCount++];

				Entry.wItemCode = ITEMGET(Data.btItemType, Data.wItemIndex);
				Entry.wLevel = Data.btLevel;
				Entry.dwSerial = Data.dwSerial;
				Entry.dwRecvDate = (DWORD)Data.i64RecvDate;
				Entry.btOpt1 = lpItem[n].btOpt1;
				Entry.wOpt1Value = lpItem[n].wOpt1Value;
				Entry.btOpt2 = lpItem[n].btOpt2;
				Entry.wOpt2Value = lpItem[n].wOpt2Value;
				Entry.btOpt3 = lpItem[n].btOpt3;
				Entry.wOpt3Value = lpItem[n].wOpt3Value;
			}

			break;
		}
	}

	int iSize = sizeof(PMSG_GREMORYCASE_HARMONY_LIST) + iCount * sizeof(PMSG_GREMORYCASE_HARMONY_ENTRY);

	PHeadSubSetW(btBuf, 0x55, 0x07, iSize);
	lpList->btStorageType = lpMsg->btStorageType;
	lpList->wCount = iCount;

	IOCP.DataSend(iIndex, btBuf, iSize);
}

void CGremoryCase::GDReqUseItem(int iIndex, GREMORYCASE_ITEM_DATA & Data, BYTE btSubCode, BYTE btUsedInfo)
{
	_stReqUseItemGremoryCase pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF4, btSubCode, sizeof(pMsg));
	memcpy(pMsg.szAccountID, gObj[iIndex].AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, gObj[iIndex].Name, MAX_ACCOUNT_LEN);
	pMsg.wIndex = iIndex;
	pMsg.btStorageType = Data.btStorageType;
	pMsg.btItemType = Data.btItemType;
	pMsg.wItemIndex = Data.wItemIndex;
	pMsg.btLevel = Data.btLevel;
	pMsg.i64Serial = Data.dwSerial;
	pMsg.i64RecvDate = Data.i64RecvDate;
	pMsg.btUsedInfo = btUsedInfo;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CGremoryCase::GCSendRemoveItem(int iIndex, GREMORYCASE_ITEM_DATA & Data)
{
	PMSG_REMOVE_ITEM_FROM_GREMORYCASE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4F, 0x03, sizeof(pMsg));
	pMsg.btStorageType = Data.btStorageType;
	pMsg.wItemCode = ITEMGET(Data.btItemType, Data.wItemIndex);
	pMsg.btLevel = Data.btLevel;
	pMsg.dwSerial = Data.dwSerial;
	pMsg.dwRecvDate = (DWORD)Data.i64RecvDate;

	IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CGremoryCase::GCSendGetItemResult(int iIndex, BYTE btResult, GREMORYCASE_ITEM_DATA * lpData)
{
	PMSG_ADD_GREMORYCASE_ITEM_TO_INVENTORY_ANS pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4F, 0x02, sizeof(pMsg));
	pMsg.btResult = btResult;

	if (lpData != NULL)
	{
		pMsg.btStorageType = lpData->btStorageType;
		pMsg.wItemCode = ITEMGET(lpData->btItemType, lpData->wItemIndex);
		pMsg.wLevel = lpData->btLevel;
		pMsg.dwSerial = lpData->dwSerial;
		pMsg.dwRecvDate = (DWORD)lpData->i64RecvDate;
	}

	IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CGremoryCase::GCSendNotice(int iIndex, BYTE btNotice)
{
	PMSG_GREMORYCASE_SENT_NOTICE pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0x4F, 0x04, sizeof(pMsg));
	pMsg.btNoticeIndex = btNotice;

	IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CGremoryCase::GCSendStorageItemList(int iIndex)
{
	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false)
	{
		return;
	}

	BYTE BUFFER[8192];
	PMSG_RECEIVE_GREMORYCASE_ITEMLIST * lpMsg = (PMSG_RECEIVE_GREMORYCASE_ITEMLIST *)BUFFER;
	PMSG_GREMORYCASE_ITEM * lpItem = (PMSG_GREMORYCASE_ITEM *)(BUFFER + sizeof(PMSG_RECEIVE_GREMORYCASE_ITEMLIST));

	lpMsg->btCount = 0;

	for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
	{
		if (lpObj->m_PlayerData->m_GremoryCase[i].IsUsed() == false)
		{
			continue;
		}

		this->MakeClientItem(lpObj->m_PlayerData->m_GremoryCase[i], lpItem[lpMsg->btCount], 0);
		lpMsg->btCount++;

		if (lpMsg->btCount == 150) // dump: at most 150 entries per packet
		{
			int iSize = sizeof(PMSG_RECEIVE_GREMORYCASE_ITEMLIST) + lpMsg->btCount * sizeof(PMSG_GREMORYCASE_ITEM);
			PHeadSubSetW((LPBYTE)lpMsg, 0x4F, 0x00, iSize);
			IOCP.DataSend(iIndex, BUFFER, iSize);
			lpMsg->btCount = 0;
		}
	}

	if (lpMsg->btCount > 0)
	{
		int iSize = sizeof(PMSG_RECEIVE_GREMORYCASE_ITEMLIST) + lpMsg->btCount * sizeof(PMSG_GREMORYCASE_ITEM);
		PHeadSubSetW((LPBYTE)lpMsg, 0x4F, 0x00, iSize);
		IOCP.DataSend(iIndex, BUFFER, iSize);
	}
}

// dump 140439290 (the DataServer request itself, 140436310, is virtualized)
void CGremoryCase::CGReqGetItemFromGremoryCase(PMSG_ADD_GREMORYCASE_ITEM_TO_INVENTORY_REQ * lpMsg, int iIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || gObjIsConnected(iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_State == 32 || lpObj->m_bMapSvrMoveQuit == true)	// dump 140439323
	{
		g_Log.Add("[GremoryCase] MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (gObjIsAccontConnect(iIndex, lpObj->AccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive GremoryCaseRecv information doesn't match the user. [%s][%d]", lpObj->AccountID, iIndex);
		return;
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.AddC(TColor::Red, "[GC](%d)[%s][%s][%s] pTransaction == 1", iIndex, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)
	{
		g_Log.Add("[GremoryCase][DebugLog][%s][%s] Waiting Item Reward(GCReqItemRecv)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,561), iIndex, 1);
		return;
	}

	if (g_PersonalStore.IsTransaction(lpObj) == true)
	{
		g_Log.Add("[PersonalStore][DebugLog][%s][%s] Waiting DB Transaction(GCReqItemRecv)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend("Private Store transaction processing, please wait", iIndex, 1);
		return;
	}

	// dump 1404394FA: the interfaces 1, 3, 6, 12, 20, 22, 23 and 24 block the Gremory Case
	int iIfType = lpObj->m_IfState.type;

	if (lpObj->m_IfState.use == 1 && (iIfType == 1 || iIfType == 3 || iIfType == 6 || iIfType == 12 || iIfType == 20 || iIfType == 22 || iIfType == 23 || iIfType == 24))
	{
		this->GCSendGetItemResult(iIndex, 5, NULL);
		return;
	}

	if (IsItem(lpMsg->wItemCode) == false)
	{
		this->GCSendGetItemResult(iIndex, 1, NULL);
		return;
	}

	GREMORYCASE_ITEM_DATA * lpData = NULL;

	for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
	{
		GREMORYCASE_ITEM_DATA & Data = lpObj->m_PlayerData->m_GremoryCase[i];

		if (Data.IsUsed() == true && ITEMGET(Data.btItemType, Data.wItemIndex) == lpMsg->wItemCode && Data.dwSerial == lpMsg->dwSerial && (DWORD)Data.i64RecvDate == lpMsg->dwRecvDate)
		{
			lpData = &Data;
			break;
		}
	}

	if (lpData == NULL)
	{
		this->GCSendGetItemResult(iIndex, 2, NULL);
		return;
	}

	LPITEM_ATTRIBUTE p = GetItemAttr(lpMsg->wItemCode);

	if (p == NULL)
	{
		g_Log.Add("[GremoryCase][Error][GCReqItemRecv] pItemAttribute is NULL Type:%d, TypeIndex:%d to [%s][%s]", lpMsg->wItemCode / MAX_SUBTYPE_ITEMS,
			lpMsg->wItemCode % MAX_SUBTYPE_ITEMS, lpObj->AccountID, lpObj->Name);	// dump 14043963A
		return;
	}

	// dump 140439675..14043982B: result 4 and a fail log per storage
	if (p->ItemKindA == 11)
	{
		if (CheckEventInventoryEmptySpace(lpObj, 2, 2) == 0)
		{
			this->GCSendGetItemResult(iIndex, 4, NULL);
			g_Log.Add("[GI][Fail][EmptySpace][%s][%s] EventInventory", lpObj->AccountID, lpObj->Name);
			return;
		}
	}

	else if (p->ItemKindA == 12)
	{
		// dump 1404396E3: full only when 14069A1F0 returns 0xFF (the former "!= 0" never failed, the first Muun slot is not 0)
		if (gObjChkMuunInventoryEmpty(lpObj) == (BYTE)-1)
		{
			this->GCSendGetItemResult(iIndex, 4, NULL);
			g_Log.Add("[GI][Fail][EmptySpace][%s][%s] MuunInventory", lpObj->AccountID, lpObj->Name);
			return;
		}
	}

	else if (lpMsg->wItemCode == ITEMGET(14,15))
	{
		if (lpObj->m_PlayerData->Money >= MAX_ZEN)
		{
			this->GCSendGetItemResult(iIndex, 4, NULL);
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 142), iIndex, 1);	// dump 140439789
			g_Log.Add("[GI][Fail][Limit Reach][%s][%s] Money [Have:%d][Recv:%u]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Money, lpData->dwSerial);
			return;
		}
	}

	else
	{
		if (CheckInventoryEmptySpace(lpObj, 4, 4) == 0)
		{
			this->GCSendGetItemResult(iIndex, 4, NULL);
			g_Log.Add("[GI][Fail][EmptySpace][%s][%s] Inventory", lpObj->AccountID, lpObj->Name);
			return;
		}
	}

	this->LogItem("DBReqGCItemRecv", lpObj, *lpData, false);	// dump 140439B28 (CItem::Convert + ItemIsBufExOption only for this log)
	this->SetWaitingItemReward(lpObj, true);	// dump 140439B34: until the DataServer answer
	this->GDReqUseItem(iIndex, *lpData, 0x02, 1);
}

// dump 1404366C0
void CGremoryCase::DGAnsReceiveItem(_stAnsUseItemGremoryCase * lpMsg)
{
	int iIndex = (short)lpMsg->wIndex;

	if (ObjectMaxRange(iIndex) == FALSE || gObjIsConnected(iIndex) == FALSE || gObj[iIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	this->SetWaitingItemReward(lpObj, false);	// dump 140436738

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemRecv] #1 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemRecv] #2 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemRecv] #3 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (gObjIsAccontConnect(iIndex, lpObj->AccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive GremoryCaseRecv information doesn't match the user. [%s][%d]", lpObj->AccountID, iIndex);
		return;
	}

	if (lpMsg->btResult != 0)
	{
		char szRecvDate[32];

		GremoryCaseFormatDate(lpMsg->i64RecvDate, szRecvDate, sizeof(szRecvDate));
		g_Log.Add("[GI][Error][DBAnsGCItemRecv][Result:%d] [%s][%s] [%d,%d,%d,%u] [%s]", lpMsg->btResult, lpObj->AccountID, lpObj->Name, lpMsg->btItemType,
			lpMsg->wItemIndex, lpMsg->btLevel, (DWORD)lpMsg->i64Serial, szRecvDate);
		this->GCSendGetItemResult(iIndex, 3, NULL);
		return;
	}

	GREMORYCASE_ITEM_DATA * lpData = NULL;

	for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
	{
		GREMORYCASE_ITEM_DATA & Data = lpObj->m_PlayerData->m_GremoryCase[i];

		if (Data.IsUsed() == true && Data.i64RecvDate != 0 && Data.btItemType == lpMsg->btItemType && Data.wItemIndex == lpMsg->wItemIndex &&
			Data.btLevel == lpMsg->btLevel && Data.dwSerial == (DWORD)lpMsg->i64Serial && Data.i64RecvDate == lpMsg->i64RecvDate)
		{
			lpData = &Data;
			break;
		}
	}

	if (lpData == NULL)
	{
		return;
	}

	// the dump counts the account, character and personal store storages here (not the mobile one)
	int * lpCount = NULL;
	const char * szCount = NULL;

	if (lpData->btStorageType == GC_STORAGE_SERVER)
	{
		lpCount = &lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_SERVER-1];
		szCount = "m_iGCAcItemCnt";
	}

	else if (lpData->btStorageType == GC_STORAGE_CHARACTER)
	{
		lpCount = &lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_CHARACTER-1];
		szCount = "m_iGCChItemCnt";
	}

	else if (lpData->btStorageType == GC_STORAGE_PERSONAL_STORE)
	{
		lpCount = &lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_PERSONAL_STORE-1];
		szCount = "m_iGCPStoreItemCnt";
	}

	if (lpCount != NULL)
	{
		(*lpCount)--;

		if (*lpCount < 0)
		{
			*lpCount = 0;
			g_Log.Add("[GremoryCase][Error][DBAnsGCItemRecv] under 0 %s [%s][%s] ", szCount, lpObj->AccountID, lpObj->Name);
		}
	}

	int iType = ITEMGET(lpData->btItemType, lpData->wItemIndex);

	if (iType == ITEMGET(14,15))	// zen, the amount is in the serial field; over MAX_ZEN the rest goes back to the storage (dump 140436A4E)
	{
		INT64 i64Money = (INT64)lpObj->m_PlayerData->Money + lpData->dwSerial;
		DWORD dwRest = 0;

		if (i64Money > MAX_ZEN)
		{
			dwRest = (DWORD)(i64Money - MAX_ZEN);
			i64Money = MAX_ZEN;
		}

		lpObj->m_PlayerData->Money = (int)i64Money;
		GSProtocol.GCMoneySend(iIndex, lpObj->m_PlayerData->Money);

		if (dwRest != 0)
		{
			int iDuration = 0;

			if (lpData->i64RecvExpireDate > 0)
			{
				iDuration = (int)(lpData->i64RecvExpireDate - time(NULL));
			}

			if (iDuration <= 0)
			{
				iDuration = (lpData->btStorageType == GC_STORAGE_PERSONAL_STORE) ? this->GetPersonalShopExpiryTime(lpData->btRewardSource) : this->GetRewardExpiryTime(lpData->btRewardSource);

				if (iDuration <= 0)
				{
					iDuration = 604800;
				}
			}

			BYTE SocketOption[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
			BYTE OptSlot[3] = { 0xFF, 0xFF, 0xFF };

			this->GDReqInsertItem(iIndex, lpData->btStorageType, lpData->btRewardSource, ITEMGET(14,15), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, SocketOption, OptSlot,
				iDuration, 0, dwRest);	// dump 1404383A0
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,142), iIndex, 1);
			g_Log.AddC(TColor::Red, "[GI][Limit Reach][%s][%s] Money capped at MAX_ZEN, returned [%u] to the Gremory Case [GCType:%d][GiveType:%d][Expire:%d]",
				lpObj->AccountID, lpObj->Name, dwRest, lpData->btStorageType, lpData->btRewardSource, iDuration);
		}

		this->GCSendGetItemResult(iIndex, 0, lpData);

		char szRecvDate[32];
		char szExpireDate[32];

		GremoryCaseFormatDate(lpData->i64RecvDate, szRecvDate, sizeof(szRecvDate));
		GremoryCaseFormatDate(lpData->i64RecvExpireDate, szExpireDate, sizeof(szExpireDate));
		g_Log.Add("[GI][DBReqGCItemRecv] [%s][%s] GC GCType[%d,%d] Money:[%d] Recv:[%s] Expire:[%s]", lpObj->AccountID, lpObj->Name, lpData->btStorageType,
			lpData->btRewardSource, lpData->dwSerial, szRecvDate, szExpireDate);
		lpData->Clear();
		return;
	}

	// item expire date: a set period muun of the personal store keeps its date, the others count their period again from now (dump 140436CB7)
	time_t lExpireDate = 0;

	if (lpData->i64ItemExpireDate > 0)
	{
		if (lpData->btStorageType == GC_STORAGE_PERSONAL_STORE && g_CMuunSystem.IsSetPeriodMuun(iType) == true)
		{
			lExpireDate = (lpData->i64ItemExpireDate > time(NULL)) ? (time_t)lpData->i64ItemExpireDate : -1;
		}

		else
		{
			lExpireDate = time(NULL) + (time_t)(lpData->i64ItemExpireDate - lpData->i64RecvDate);
			lpData->i64ItemExpireDate = lExpireDate;
		}
	}

	if (lpData->btStorageType == GC_STORAGE_PERSONAL_STORE && lpData->i64ItemSerial != 0)	// dump 140438490
	{
		this->InsertItemToInventory(lpObj, *lpData, lExpireDate);
	}

	else
	{
		this->GDReqItemCreate(lpObj, *lpData, lExpireDate);	// the stored option slots go with the item (dump 140436D03)
	}

	this->GCSendGetItemResult(iIndex, 0, lpData);
	this->LogItem("DBReqGCItemRecv", lpObj, *lpData, true);
	lpData->Clear();
}

// pet item kind of the inventory insertion (dump 1406BE960, inline in the dump callers): 1 dark horse / 20,247, 0 the other pets, -1 not a pet
static int GremoryCaseGetPetItemType(int iType)
{
	if (iType == ITEMGET(13,4) || iType == ITEMGET(20,247))
	{
		return 1;
	}

	if (iType == ITEMGET(13,5) || iType == ITEMGET(20,248) || iType == ITEMGET(20,249) || iType == ITEMGET(20,250) || iType == ITEMGET(20,256))
	{
		return 0;
	}

	return -1;
}

// dump 140438810: the item of the personal store with its own serial (a19 of 140438490), its raw durability and its option slots
void CGremoryCase::InsertItemToInventory(LPOBJ lpObj, GREMORYCASE_ITEM_DATA & Data, time_t lExpireDate)
{
	int iType = ITEMGET(Data.btItemType, Data.wItemIndex);
	CItem Item;

	this->MakeItem(Data, Item);

	if (g_CMuunSystem.IsMuunItem(iType) == true)	// the muun rank goes in the bonus socket option
	{
		Item.Convert(iType, Data.btSkill, Data.btLuck, Data.btOption, (BYTE)Data.wNewOption, Data.btSetOption, 0, Data.btSocketOption,
			(BYTE)g_CMuunSystem.GetMuunRankOfMuunInfo(iType), 0, CURRENT_DB_VERSION);

		// the dump Convert takes the option slots (its ext argument), ours clears them
		for (int i = 0; i < MAX_ITEM_EXTOPTION; i++)
		{
			Item.m_ExtOption[i] = Data.btOptSlot[i];
		}
	}

	Item.m_Durability = Data.btDurability;
	Item.m_Number = Data.i64ItemSerial;
	this->InsertItem(lpObj, Item, lExpireDate, "InsertItemToInventory");
}

// dump 140438490: the reward is created by the DataServer (1403B7980) with map 232 at the character's position and comes back to
// DGAnsItemCreate. The request carries the stored option slots and, as the dump, neither the item option ex nor the harmony option
void CGremoryCase::GDReqItemCreate(LPOBJ lpObj, GREMORYCASE_ITEM_DATA & Data, time_t lExpireDate)
{
	int iType = ITEMGET(Data.btItemType, Data.wItemIndex);

	if (IsItem(iType) == false)
	{
		return;
	}

	SDHP_ITEMCREATE pMsg;

	// defaults of dump 14009AB90
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0x52, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	pMsg.MapNumber = ITEMCREATE_GREMORY_CASE;
	pMsg.x = (BYTE)lpObj->X;
	pMsg.y = (BYTE)lpObj->Y;
	pMsg.Type = iType;
	pMsg.Level = Data.btLevel;
	pMsg.Dur = Data.btDurability;
	pMsg.Op1 = Data.btSkill;
	pMsg.Op2 = Data.btLuck;
	pMsg.Op3 = Data.btOption;
	pMsg.lootindex = -1;
	pMsg.NewOption = (BYTE)Data.wNewOption;
	pMsg.SetOption = Data.btSetOption;
	pMsg.lDuration = lExpireDate;	// item expire date, not a period
	memcpy(pMsg.SocketOption, Data.btSocketOption, sizeof(pMsg.SocketOption));
	pMsg.MainAttribute = Data.btBonusSocketOption;
	memcpy(pMsg.OptSlot, Data.btOptSlot, sizeof(pMsg.OptSlot));
	pMsg.unk31 = 0xFF;
	pMsg.iDropID = -1;
	pMsg.PetItem = (GremoryCaseGetPetItemType(iType) != -1) ? 1 : 0;

	// dump 1403B7980: no durability is the item's own one, a collect item keeps it as its count in the option slots
	if (pMsg.Dur == 0)
	{
		pMsg.Dur = ItemGetDurability(iType, pMsg.Level, pMsg.NewOption, pMsg.SetOption);
	}

	if (CCollectItemCount::IsCollectItem(iType) == true)
	{
		pMsg.OptSlot[1] = HIBYTE(pMsg.Dur);
		pMsg.OptSlot[2] = LOBYTE(pMsg.Dur);
		pMsg.Dur = 0;
	}

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// ItemSerialCreateRecv 232 (dump 1403B8B5E): the withdrawn reward with its new serial, its option slots and its expire date
// (lDuration). No connection check (only the object range of ItemSerialCreateRecv, 1403B8129)
void CGremoryCase::DGAnsItemCreate(SDHP_ITEMCREATERECV * lpMsg)
{
	int iIndex = lpMsg->aIndex;
	CItem Item;

	Item.m_Number = lpMsg->m_Number;
	Item.m_Type = lpMsg->Type;
	Item.m_Level = lpMsg->Level;
	Item.m_Durability = lpMsg->Dur;

	if (g_CMuunSystem.IsMuunItem(lpMsg->Type) == true)	// the muun rank goes in the bonus socket option
	{
		Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption,
			(BYTE)g_CMuunSystem.GetMuunRankOfMuunInfo(lpMsg->Type), 0, CURRENT_DB_VERSION);
	}

	else
	{
		Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, lpMsg->ItemOptionEx,
			lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
	}

	memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));

	// dump 1403B8BDA: the HarmonyOptionRenewal options of the packet (1406BDBC0 marks the harmony data)
	for (int i = 0; i < 3; i++)
	{
		Item.m_btHarmonyOption[i] = lpMsg->btHarmonyType[i];
		Item.m_wHarmonyValue[i] = lpMsg->wHarmonyValue[i];
	}

	Item.m_bHarmonyData = g_HarmonyOptionRenewal.HasOptions(&Item);
	this->InsertItem(&gObj[iIndex], Item, (time_t)lpMsg->lDuration, "ItemSerialCreateRecv");
}

// common insertion of dump 140438810 and of ItemSerialCreateRecv 232: event inventory, muun inventory (with its expire date) or inventory
void CGremoryCase::InsertItem(LPOBJ lpObj, CItem & Item, time_t lExpireDate, const char * szFunc)
{
	int iType = Item.m_Type;
	BYTE btExOption[MAX_EXOPTION_SIZE] = { 0 };

	ItemIsBufExOption(btExOption, &Item);
	this->SetWaitingItemReward(lpObj, false);

	int iKindA = (GetItemAttr(iType) != NULL) ? GetItemAttr(iType)->ItemKindA : 0;
	BYTE btPos;

	if (iKindA == 11)
	{
		btPos = gObjEventInventoryInsertItem(lpObj->m_Index, Item);
	}

	else if (iKindA == 12)
	{
		if (g_CMuunSystem.IsSetPeriodMuun(iType) == false && g_CMuunSystem.IsMuunExpireDate(iType) == true)
		{
			Item.SetMuunItemPeriodExpire();
		}

		btPos = gObjMuunInventoryInsertItem(lpObj->m_Index, Item, lExpireDate);
	}

	else
	{
		btPos = gObjInventoryInsertItem(lpObj->m_Index, Item);
	}

	const char * szResult = "FAIL";

	if (btPos != 0xFF)
	{
		szResult = "SUCCESS";

		if (iKindA == 11)
		{
			GSProtocol.GCEventInvenItemOneSend(lpObj->m_Index, btPos);
		}

		else if (iKindA == 12)
		{
			GSProtocol.GCMuunInventoryItemOneSend(lpObj->m_Index, btPos);
		}

		else
		{
			if (lExpireDate > 0)
			{
				g_PeriodItemEx.SetPeriodItemInfo(lpObj, iType, Item.m_Number, (DWORD)g_PeriodItemEx.GetLeftDate(lExpireDate));
			}

			if (GremoryCaseGetPetItemType(iType) != -1)
			{
				gObjRequestPetItemInfo(lpObj->m_Index, 0);
			}

			if (g_HarmonyOptionRenewal.IsRenewalItem(&Item) == true)
			{
				g_HarmonyOptionRenewal.GDReqLoad(lpObj->m_Index, 0);
			}

			GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btPos);
		}
	}

	// dump 1403B919A / 140438CF0: the item name (1406B98C0) and the sockets as GetSocketSlot (1404E6AC0, the high bits in the set /
	// excellent option)
	g_Log.Add("[%s][%s][GI][%s][%s] Item:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]",
		lpObj->AccountID, lpObj->Name, szFunc, szResult, Item.GetName(), Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_Number,
		(int)Item.m_Durability, btExOption[0], btExOption[1], btExOption[2], btExOption[3], btExOption[4], btExOption[5], btExOption[6], btExOption[7],
		btExOption[8], btExOption[9], btExOption[10], Item.m_SetOption, g_SocketOptionSystem.GetSocketSlot(&Item, 0), g_SocketOptionSystem.GetSocketSlot(&Item, 1),
		g_SocketOptionSystem.GetSocketSlot(&Item, 2), g_SocketOptionSystem.GetSocketSlot(&Item, 3), g_SocketOptionSystem.GetSocketSlot(&Item, 4),
		Item.m_BonusSocketOption);
}

// dump 140437550
void CGremoryCase::DGAnsExpireItem(_stAnsUseItemGremoryCase * lpMsg)
{
	int iIndex = (short)lpMsg->wIndex;

	if (ObjectMaxRange(iIndex) == FALSE || gObjIsConnected(iIndex) == FALSE || gObj[iIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (gObjIsAccontConnect(iIndex, lpObj->AccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive GremoryCaseExpire information doesn't match the user. [%s][%d]", lpObj->AccountID, iIndex);
		return;
	}

	if (lpMsg->btResult != 0)
	{
		g_Log.Add("[GremoryCase][Error][DBAnsGCItemExpire][Result:%d] [%s][%s] %d %d %d %u %u", lpMsg->btResult, lpObj->AccountID, lpObj->Name,
			lpMsg->btItemType, lpMsg->wItemIndex, lpMsg->btLevel, (DWORD)lpMsg->i64Serial, (DWORD)lpMsg->i64RecvDate);
		this->GCSendGetItemResult(iIndex, 3, NULL);
		return;
	}

	GREMORYCASE_ITEM_DATA * lpData = NULL;

	for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
	{
		GREMORYCASE_ITEM_DATA & Data = lpObj->m_PlayerData->m_GremoryCase[i];

		if (Data.IsUsed() == true && Data.i64RecvDate != 0 && Data.btItemType == lpMsg->btItemType && Data.wItemIndex == lpMsg->wItemIndex &&
			Data.btLevel == lpMsg->btLevel && Data.dwSerial == (DWORD)lpMsg->i64Serial && Data.i64RecvDate == lpMsg->i64RecvDate)
		{
			lpData = &Data;
			break;
		}
	}

	if (lpData == NULL)
	{
		return;
	}

	// the dump counts the account, character and personal store storages here (not the mobile one)
	int * lpCount = NULL;
	const char * szCount = NULL;

	if (lpData->btStorageType == GC_STORAGE_SERVER)
	{
		lpCount = &lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_SERVER-1];
		szCount = "m_iGCAcItemCnt";
	}

	else if (lpData->btStorageType == GC_STORAGE_CHARACTER)
	{
		lpCount = &lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_CHARACTER-1];
		szCount = "m_iGCChItemCnt";
	}

	else if (lpData->btStorageType == GC_STORAGE_PERSONAL_STORE)
	{
		lpCount = &lpObj->m_PlayerData->m_iGremoryCaseCount[GC_STORAGE_PERSONAL_STORE-1];
		szCount = "m_iGCPStoreItemCnt";
	}

	if (lpCount != NULL)
	{
		(*lpCount)--;

		if (*lpCount < 0)
		{
			*lpCount = 0;
			g_Log.Add("[GremoryCase][Error][DBAnsGCItemExpire] under 0 %s [%s][%s] ", szCount, lpObj->AccountID, lpObj->Name);
		}
	}

	this->LogItem("DBReqGCItemExpire", lpObj, *lpData, false);
	this->GCSendRemoveItem(iIndex, *lpData);
	lpData->Clear();
}

// dump 140437DD0
void CGremoryCase::DGAnsDeleteItem(_stAnsUseItemGremoryCase * lpMsg)
{
	int iIndex = (short)lpMsg->wIndex;

	if (ObjectMaxRange(iIndex) == FALSE || gObjIsConnected(iIndex) == FALSE || gObj[iIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemDel] #1 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemDel] #2 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[GremoryCase][DBAnsGCItemDel] #3 MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (gObjIsAccontConnect(iIndex, lpObj->AccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive GremoryCaseDel information doesn't match the user. [%s][%d]", lpObj->AccountID, iIndex);
		return;
	}

	char szRecvDate[32];

	GremoryCaseFormatDate(lpMsg->i64RecvDate, szRecvDate, sizeof(szRecvDate));

	if (lpMsg->btResult != 0)
	{
		g_Log.Add("[GI][Error][DBAnsGCItemDel][Result:%d] [%s][%s] [%d,%d,%d,%u] [%s]", lpMsg->btResult, lpObj->AccountID, lpObj->Name, lpMsg->btItemType,
			lpMsg->wItemIndex, lpMsg->btLevel, (DWORD)lpMsg->i64Serial, szRecvDate);
		this->GCSendGetItemResult(iIndex, 3, NULL);
		return;
	}

	g_Log.Add("[GI][DBAnsGCItemDel][Result:%d] [%s][%s] [%d,%d,%d,%u] [%s]", lpMsg->btResult, lpObj->AccountID, lpObj->Name, lpMsg->btItemType,
		lpMsg->wItemIndex, lpMsg->btLevel, (DWORD)lpMsg->i64Serial, szRecvDate);
}

// dump 14043A1D0
bool CGremoryCase::IsWaitingItemReward(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	return lpObj->m_PlayerData->m_bGremoryCaseWaitItem;
}

// dump 14043A1F0
void CGremoryCase::SetWaitingItemReward(LPOBJ lpObj, bool bWaiting)
{
	if (lpObj->Type == OBJ_USER)
	{
		lpObj->m_PlayerData->m_bGremoryCaseWaitItem = bWaiting;
	}
}

// dump 1404390E0
// dump 1404390E0: not while changing the map server, only for the account of the object; result 1 (not open) without the
// storage of the DataServer or with the trade / shop / warehouse and other windows open
void CGremoryCase::CGReqOpenGremoryCase(int iIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || gObjIsConnected(iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_State == 32 || lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[GremoryCase] MapServerMove User. Can't Open Gremory Case. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	char szAccountID[MAX_ACCOUNT_LEN + 1] = { 0 };
	memcpy(szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);

	if (gObjIsAccontConnect(iIndex, szAccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive GremoryCaseOpen information doesn't match the user. [%s][%d]", szAccountID, iIndex);
		return;
	}

	PMSG_GREMORYCASE_OPEN_ANS pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0x4F, 0x05, sizeof(pMsg));
	pMsg.btResult = (lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false) ? 1 : 0;

	if (lpObj->m_IfState.use == 1)
	{
		int iType = lpObj->m_IfState.type;

		if (iType == 6 || (iType <= 25 && ((0x3D0080A >> iType) & 1) != 0))	// 1, 3, 6, 11, 20, 22..25
		{
			g_Log.Add("[GremoryCase][Error] [%s][%s][%d] : not open time", lpObj->AccountID, lpObj->Name, iType);
			pMsg.btResult = 1;
		}
	}

	IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CGremoryCase::CheckIsInStorageItemAboutToExpire(int iIndex)
{
	LPOBJ lpObj = &gObj[iIndex];
	time_t TimeCheck = time(NULL) + 259200; // dump: 3 days

	for (int i = 0; i < MAX_GREMORYCASE_ITEMS; i++)
	{
		GREMORYCASE_ITEM_DATA & Data = lpObj->m_PlayerData->m_GremoryCase[i];

		if (Data.IsUsed() == true && Data.i64RecvExpireDate != 0 && Data.i64RecvExpireDate < TimeCheck)
		{
			this->GCSendNotice(iIndex, GC_NOTICE_ITEM_WILL_EXPIRE_SOON);
			return;
		}
	}
}

void CGremoryCase::CheckIsStorageFull(int iIndex)
{
	LPOBJ lpObj = &gObj[iIndex];
	BYTE btNotice = 0;

	for (int i = 0; i < MAX_GREMORYCASE_STORAGE_TYPES; i++)
	{
		int iMax = this->GetMaxItemCount(i + 1);
		int iCount = lpObj->m_PlayerData->m_iGremoryCaseCount[i];

		if (iCount >= iMax)
		{
			btNotice = GC_NOTICE_STORAGE_FULL;
			break;
		}

		if (iCount >= iMax - 5)
		{
			btNotice = GC_NOTICE_STORAGE_NEARLY_FULL;
		}
	}

	if (btNotice != 0)
	{
		this->GCSendNotice(iIndex, btNotice);
	}
}
