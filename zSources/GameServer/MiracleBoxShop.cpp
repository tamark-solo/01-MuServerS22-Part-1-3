//////////////////////////////////////////////////////////////////////
// MiracleBoxShop.cpp
#include "stdafx.h"
#include "NewPVP.h"
#include "PersonalStore.h"
#include "GremoryCase.h"
#include "MiracleBoxShop.h"
#include "ItemRestriction.h"
#include "user.h"
#include "zzzitem.h"
#include "DSProtocol.h"
#include "protocol.h"
#include "TLog.h"
#include "configread.h"
#include "LargeRand.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "GameMain.h"
#include "PentagramMixSystem.h"
#include "ItemDropControl.h"
#include "TNotice.h"
#include "giocp.h"
#include "winutil.h"
#include "LuaPlugin.h"
#include "MuunSystem.h"
#include "PeriodItemEx.h"

CMiracleBoxShop g_MiracleBoxShop;

#define MIRACLEBOX_HEAD			0x70
#define MIRACLEBOX_SUB_GET		0x10
#define MIRACLEBOX_SUB_LIST		0x11
#define MIRACLEBOX_SUB_ITEM		0x12

CMiracleBoxShop::CMiracleBoxShop()
{
	this->m_bEnable = false;
	memset(this->m_Rate, 0, sizeof(this->m_Rate));
}

CMiracleBoxShop::~CMiracleBoxShop()
{
}

static void MiracleBoxReadTokens(const char * szValue, int * lpValues, int iCount)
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

void CMiracleBoxShop::Load(const char * lpszFileName)
{
	this->m_bEnable = false;
	memset(this->m_Rate, 0, sizeof(this->m_Rate));
	this->m_mapNotifyItem.clear();

	for (int i = 0; i < MIRACLEBOX_MAX_SECTION; i++)
	{
		this->m_Section[i].Clear();
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", lpszFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("MiracleBoxShop");
	this->m_bEnable = main.attribute("Enable").as_bool();

	for (pugi::xml_node section = main.child("RewardSettings").child("Section"); section; section = section.next_sibling("Section"))
	{
		int iID = section.attribute("ID").as_int();

		if (iID < 0 || iID >= MIRACLEBOX_MAX_SECTION)
		{
			g_Log.MsgBox("Error - SectionID is wrong(%d) (%s)", iID, lpszFileName);
			return;
		}

		this->m_Rate[iID].iSkillRate = section.attribute("SkillRate").as_int();
		this->m_Rate[iID].iLuckRate = section.attribute("LuckRate").as_int();
		this->m_Rate[iID].iOptionRate = section.attribute("OptionRate").as_int();
		this->m_Rate[iID].iExcRate = section.attribute("ExcRate").as_int();
	}

	int iRewardCount = 0;

	for (pugi::xml_node section = main.child("ItemRewardList").child("Section"); section; section = section.next_sibling("Section"))
	{
		int iID = section.attribute("ID").as_int();

		if (iID < 0 || iID >= MIRACLEBOX_MAX_SECTION)
		{
			g_Log.MsgBox("Error - SectionID is wrong(%d) (%s)", iID, lpszFileName);
			return;
		}

		MIRACLEBOX_SECTION & Section = this->m_Section[iID];
		Section.Clear();
		Section.iID = iID;
		Section.bActive = section.attribute("Active").as_bool();
		Section.strName = section.attribute("Name").as_string();

		int iInput = 0;

		for (pugi::xml_node item = section.child("Input").child("Item"); item && iInput < MIRACLEBOX_MAX_INPUT; item = item.next_sibling("Item"), iInput++)
		{
			Section.iItemCat[iInput] = item.attribute("ItemCat").as_int(-1);
			Section.iItemIndex[iInput] = item.attribute("ItemIndex").as_int(-1);
			Section.iCost[iInput] = item.attribute("Cost").as_int();
			Section.iWCoinCost[iInput] = item.attribute("WCoinCost").as_int();
			Section.iGoblinPointCost[iInput] = item.attribute("GoblinPointCost").as_int();
		}

		for (pugi::xml_node item = section.child("Reward").child("Item"); item; item = item.next_sibling("Item"))
		{
			MIRACLEBOX_REWARD Reward;

			Reward.iItemNum = ITEMGET(item.attribute("Cat").as_int(), item.attribute("Index").as_int());
			Reward.btMinLevel = item.attribute("MinLevel").as_int();
			Reward.btMaxLevel = item.attribute("MaxLevel").as_int();
			Reward.btDurability = item.attribute("Durability").as_int();
			Reward.btSkill = item.attribute("Skill").as_int();
			Reward.btLuck = item.attribute("Luck").as_int();
			Reward.btOption = item.attribute("Option").as_int();
			Reward.iRate = item.attribute("Rate").as_int();
			Reward.btSetItem = item.attribute("SetItem").as_int();
			Reward.btSocketCount = item.attribute("SocketCount").as_int();

			// dump 14052DC20: a socket item (1404E4A00) through 1406BE200, the socket necklaces (20,39..42) 3 sockets at most
			if (g_SocketOptionSystem.IsEnableSocketItem(Reward.iItemNum) == true && Reward.iItemNum >= ITEMGET(20,39) && Reward.iItemNum <= ITEMGET(20,42) &&
				Reward.btSocketCount > 3)
			{
				Reward.btSocketCount = 3;
			}

			Reward.btElement = item.attribute("ElementalItem").as_int();
			MiracleBoxReadTokens(item.attribute("Exc").as_string("-1"), Reward.iExc, MIRACLEBOX_MAX_EXC);

			if (IsItem(Reward.iItemNum) == FALSE)
			{
				g_Log.MsgBox("[MiracleBoxShop] Wrong reward item (%d) in section %d (%s)", Reward.iItemNum, iID, lpszFileName);
				continue;
			}

			if (Reward.iRate > 0)
			{
				Section.vtReward.push_back(Reward);
				iRewardCount++;
			}
		}
	}

	for (pugi::xml_node item = main.child("RewardNotificationItems").child("Item"); item; item = item.next_sibling("Item"))
	{
		this->m_mapNotifyItem[ITEMGET(item.attribute("Cat").as_int(), item.attribute("Index").as_int())] = item.attribute("Name").as_string();
	}

	g_Log.Add("[MiracleBoxShop] %s loaded (Enable:%d, Rewards:%d, Notification items:%d)", lpszFileName, this->m_bEnable, iRewardCount, this->m_mapNotifyItem.size());
}

void CMiracleBoxShop::NpcTalk(int aIndex, int iNpcIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	PMSG_MIRACLEBOX_LIST pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, MIRACLEBOX_HEAD, MIRACLEBOX_SUB_LIST, sizeof(pMsg));
	pMsg.btCount = 0;
	memset(pMsg.btActive, 0, sizeof(pMsg.btActive));

	for (int i = 0; i < MIRACLEBOX_MAX_SECTION; i++)
	{
		if (this->m_Section[i].iID != -1)
		{
			pMsg.btActive[pMsg.btCount++] = this->m_Section[i].bActive;
		}
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	lpObj->TargetNpcNumber = iNpcIndex;
	lpObj->m_IfState.use = 1;
	lpObj->m_IfState.type = MIRACLEBOX_IFSTATE_TYPE;
}

void CMiracleBoxShop::SendFail(int aIndex)
{
	PMSG_MIRACLEBOX_LIST pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, MIRACLEBOX_HEAD, MIRACLEBOX_SUB_LIST, sizeof(pMsg));
	pMsg.btCount = 0;
	memset(pMsg.btActive, 0, sizeof(pMsg.btActive));
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

bool CMiracleBoxShop::PayCost(int aIndex, MIRACLEBOX_SECTION & Section)
{
	LPOBJ lpObj = &gObj[aIndex];
	bool bItemCost = false;

	// dump 14052F221: with [Allow] MossMerchantExchange = 0 the restricted items do not count as payment
	bool bSkipRestricted = g_ItemRestriction.IsEnable() == true && g_ItemRestriction.m_bAllowMossMerchantExchange == false;

	INT64 i64TotalWCoin = 0;
	INT64 i64TotalGP = 0;

	for (int i = 0; i < MIRACLEBOX_MAX_INPUT; i++)
	{
		if (Section.iWCoinCost[i] > 0)
		{
			i64TotalWCoin += Section.iWCoinCost[i];
		}

		if (Section.iGoblinPointCost[i] > 0)
		{
			i64TotalGP += Section.iGoblinPointCost[i];
		}

		if (Section.iItemCat[i] >= 0 && Section.iItemIndex[i] >= 0)
		{
			bItemCost = true;

			if (gObjGetItemCountInIventory(aIndex, Section.iItemCat[i], Section.iItemIndex[i], -1, bSkipRestricted) < Section.iCost[i])
			{
				return false;
			}
		}
	}

	if (lpObj->m_PlayerData->m_WCoinC < i64TotalWCoin || lpObj->m_PlayerData->m_GoblinPoint < i64TotalGP)
	{
		return false;
	}

	if (bItemCost == true)
	{
		for (int i = 0; i < MIRACLEBOX_MAX_INPUT; i++)
		{
			if (Section.iItemCat[i] >= 0 && Section.iItemIndex[i] >= 0)
			{
				gObjDeleteItemCount(&gObj[aIndex], ITEMGET(Section.iItemCat[i], Section.iItemIndex[i]), Section.iCost[i], "Miracle Box Shop", bSkipRestricted);	// dump 14052F284
			}
		}
	}
	else	// zen: the first input
	{
		if (Section.iCost[0] < 0 || lpObj->m_PlayerData->Money < Section.iCost[0])
		{
			return false;
		}

		lpObj->m_PlayerData->Money -= Section.iCost[0];
		GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	}

	// dump CMiracleBoxShop::CGReqGetItem: WCoinCost / GoblinPointCost of each input (PlayerData +376 / +380, CoinMng 1402D3700)
	for (int i = 0; i < MIRACLEBOX_MAX_INPUT; i++)
	{
		if (Section.iWCoinCost[i] > 0)
		{
			lpObj->m_PlayerData->m_WCoinC -= Section.iWCoinCost[i];
			GDReqInGameShopPointAdd(aIndex, 0, (float)-Section.iWCoinCost[i]);
		}

		if (Section.iGoblinPointCost[i] > 0)
		{
			lpObj->m_PlayerData->m_GoblinPoint -= Section.iGoblinPointCost[i];
			GDReqInGameShopPointAdd(aIndex, 1, (float)-Section.iGoblinPointCost[i]);
		}
	}

	return true;
}

const MIRACLEBOX_REWARD * CMiracleBoxShop::DrawReward(MIRACLEBOX_SECTION & Section)
{
	int iTotal = 0;

	for (size_t i = 0; i < Section.vtReward.size(); i++)
	{
		iTotal += Section.vtReward[i].iRate;
	}

	if (iTotal < 1)
	{
		return NULL;
	}

	int iRand = GetLargeRand() % iTotal;

	for (size_t i = 0; i < Section.vtReward.size(); i++)
	{
		if (iRand < Section.vtReward[i].iRate)
		{
			return &Section.vtReward[i];
		}

		iRand -= Section.vtReward[i].iRate;
	}

	return NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_14052ED70: draw of a Moss Merchant section (C1:70:11 failure answer). The request flood check
// (GameProtocol::PacketCheckTime 1405CA7F0) goes first, as in the dump
void CMiracleBoxShop::CGReqGetItem(PMSG_REQ_MIRACLEBOX_GET * lpMsg, int aIndex)
{
	if (GSProtocol.PacketCheckTime(aIndex) == false)	// dump 14052ED9C
	{
		return;
	}

	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || ObjectMaxRange(lpObj->TargetNpcNumber) == false)
	{
		return;
	}

	LPOBJ lpNpc = &gObj[lpObj->TargetNpcNumber];

	if (lpNpc->Type != OBJ_NPC || lpNpc->Class != MIRACLEBOX_NPC)
	{
		return;
	}

	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[CGReqGetItem] MapServerMove User. Can't use MossMerchant. return!! [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != MIRACLEBOX_IFSTATE_TYPE)
	{
		this->SendFail(aIndex);
		return;
	}

	if (gObjFixInventoryPointer(aIndex) == false)
	{
		g_Log.Add("[Fix Inv.Ptr] False Location - %s, %d", __FILE__, __LINE__);
	}

	if (lpObj->pTransaction == 1)
	{
		this->SendFail(aIndex);
		g_Log.Add("[%s][%s] CGReqGetItem() Failed : Transaction == 1, IF_TYPE : %d", lpObj->AccountID, lpObj->Name, lpObj->m_IfState.type);
		return;
	}

	if (g_NewPVP.IsObserver(*lpObj) == TRUE)	// dump 14052EFC0
	{
		this->SendFail(aIndex);
		return;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)
	{
		this->SendFail(aIndex);
		g_Log.Add("[GremoryCase][DebugLog][%s][%s] Waiting Item Reward(CGReqGetItem)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,561), aIndex, 1);
		return;
	}

	if (g_PersonalStore.IsTransaction(lpObj) == true)
	{
		this->SendFail(aIndex);
		g_Log.Add("[PersonalStore][DebugLog][%s][%s] Waiting DB Transaction(CGReqGetItem)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend("Private Store transaction processing, please wait", aIndex, 1);
		return;
	}

	if (CheckInventoryEmptySpace(lpObj, 4, 2) == FALSE)
	{
		this->SendFail(aIndex);
		// text 319 is "You are not allowed to use any item as observer" in the shipped Langs files: it told nothing about the bag
		GSProtocol.GCServerMsgStringSend("You need a free 2x4 space in your inventory.", aIndex, 1);
		return;
	}

	DWORD dwNow = GetTickCount();
	std::map<int, DWORD>::iterator ItUse = this->m_mapLastUse.find(aIndex);

	if (ItUse != this->m_mapLastUse.end() && dwNow - ItUse->second < MIRACLEBOX_USE_DELAY)
	{
		g_Log.AddC(TColor::Red, "[MossMerchant][%s][%s] HACK ATTEMPT, use without NPC interaction", lpObj->AccountID, lpObj->Name);
		this->SendFail(aIndex);
		return;
	}

	MIRACLEBOX_SECTION * lpSection = NULL;

	for (int i = 0; i < MIRACLEBOX_MAX_SECTION; i++)
	{
		if (this->m_Section[i].iID == lpMsg->btSection && this->m_Section[i].bActive == true)
		{
			lpSection = &this->m_Section[i];
			break;
		}
	}

	if (lpSection == NULL || lpSection->vtReward.empty() == true)
	{
		this->SendFail(aIndex);
		return;
	}

	if (LuaPlugin_OnMossMerchantUse(aIndex, lpMsg->btSection) != 0)	// Plugins\LuaAPI (dump CGReqGetItem -> 14052FDE0): non-zero blocks
	{
		return;
	}

	if (this->PayCost(aIndex, *lpSection) == false)
	{
		this->SendFail(aIndex);
		return;
	}

	const MIRACLEBOX_REWARD * lpReward = this->DrawReward(*lpSection);

	if (lpReward == NULL)
	{
		this->SendFail(aIndex);
		return;
	}

	MIRACLEBOX_RATE & Rate = this->m_Rate[lpSection->iID];
	int iType = lpReward->iItemNum;
	int iLevel = lpReward->btMinLevel;

	if (lpReward->btMaxLevel > lpReward->btMinLevel)
	{
		iLevel += rand() % (lpReward->btMaxLevel - lpReward->btMinLevel + 1);
	}

	int Option1 = (lpReward->btSkill != 0 && (int)(GetLargeRand() % 1000000) < Rate.iSkillRate) ? 1 : 0;
	int Option2 = (lpReward->btLuck != 0 && (int)(GetLargeRand() % 1000000) < Rate.iLuckRate) ? 1 : 0;
	int Option3 = 0;

	if (lpReward->btOption != 0 && (int)(GetLargeRand() % 1000000) < Rate.iOptionRate)
	{
		Option3 = rand() % (g_ConfigRead.data.common.Is28Opt == true ? 8 : 5);
	}

	BYTE btNewOption = 0;
	BYTE btSocketOption[MAX_SOCKET_OPTION];
	BYTE btExtOption[MAX_ITEM_EXTOPTION];
	memset(btSocketOption, 0xFF, sizeof(btSocketOption));
	memset(btExtOption, 0xFF, sizeof(btExtOption));

	if (lpReward->iExc[0] != -1 && (int)(GetLargeRand() % 1000000) < Rate.iExcRate)
	{
		btNewOption = g_ItemDropControl.MakeBagExcOption(lpReward->iExc, MIRACLEBOX_MAX_EXC, iType, Option1, Option2, btSocketOption);
	}

	BYTE btSetOption = 0;

	if (lpReward->btSetItem != 0 && gSetItemOption.IsSetItem(iType) != FALSE)
	{
		btSetOption = gSetItemOption.GenSetOption(iType);
	}

	BYTE btMainAttribute = 0;

	CItem TempItem;
	TempItem.m_Type = iType;

	if (g_SocketOptionSystem.IsEnableSocketItem(&TempItem) == true)
	{
		// dump CMiracleBoxShop::CGReqGetItem 14052ED70: SocketCount 0 takes the random count of SocketSystem.xml (1404E65C0)
		int iSocketCount = lpReward->btSocketCount > 0 ? 1 + rand() % lpReward->btSocketCount : g_SocketOptionSystem.GetMakeSocketSlotCount(iType);

		for (int i = 0; i < iSocketCount && i < MAX_SOCKET_OPTION; i++)
		{
			btSocketOption[i] = 0xFE;
		}
	}
	else if (g_PentagramSystem.IsKindPentagram(iType) == true || g_PentagramSystem.IsErrtel(iType) == true)	// dump 14052F81D / 14052F955
	{
		btMainAttribute = (lpReward->btElement > 0 && lpReward->btElement <= 5) ? lpReward->btElement : 1 + rand() % 5;

		if (g_PentagramSystem.IsKindPentagram(iType) == true)	// slots by SocketProbabilityRate of PentagramOption.xml, element | 0x10 (dump 14052FA0D)
		{
			BYTE btEnableSlot[MAX_SOCKET_OPTION] = { 0 };
			g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iType);

			for (int i = 0; i < MAX_SOCKET_OPTION; i++)
			{
				btSocketOption[i] = (btEnableSlot[i] == 1) ? 0xFE : 0xFF;
			}

			btMainAttribute |= 0x10;
		}

		if (g_PentagramSystem.IsErrtel(iType) == true)	// dump 14052FA1A: an option of rank 1 with the item level in the high nibble
		{
			btSocketOption[0] = g_PentagramMixSystem.GetRandomJewelOption(iType, 1) | (iLevel << 4);
			btMainAttribute |= 0x10;
		}
	}
	else if (g_PentagramSystem.IsMithril(iType) == true)	// dump 14052F837: only the element (| 0x10), no socket option
	{
		btMainAttribute = ((lpReward->btElement > 0 && lpReward->btElement <= 5) ? lpReward->btElement : 1 + rand() % 5) | 0x10;
	}
	else
	{
		g_ItemDropControl.MakeBagSpecialOption(lpReward->iExc, MIRACLEBOX_MAX_EXC, iType, btSocketOption, btExtOption, &btMainAttribute);
	}

	ItemCreateEx(aIndex, MIRACLEBOX_ITEM_CREATE_MAP, 0, 0, iType, iLevel, lpReward->btDurability, Option1, Option2, Option3,
		aIndex, btNewOption, btSetOption, 0, btSocketOption, btMainAttribute, btExtOption, lpSection->iID);	// the section goes back in the answer (+0x40)

	this->m_mapLastUse[aIndex] = dwNow;

	g_Log.Add("[MiracleBoxShop][%s][%s] Section %d (%s) -> Item %d Level %d Op %d/%d/%d Exc %d Set %d", lpObj->AccountID, lpObj->Name,
		lpSection->iID, lpSection->strName.c_str(), iType, iLevel, Option1, Option2, Option3, btNewOption, btSetOption);

	std::map<int, std::string>::iterator ItNotify = this->m_mapNotifyItem.find(iType);

	if (ItNotify != this->m_mapNotifyItem.end())
	{
		TNotice::AllSendServerMsgLang(537, lpObj->Name, ItNotify->second.c_str());	// "%s luckily got %s item from Moss Merchant!"
	}
}

// dump ItemSerialCreateRecv 213 (1403BD9DE..1403BDDE3): by the KindA of the item (1406BE140) the event inventory, the Muun inventory (a
// Muun without a set period gets its expire date first, 1403BDABD, and the insert takes the period of the request, 1403BDB48) or the
// inventory; the 70:12 answer carries the item only when it was inserted, the inserted item is sent by its inventory (C3:44 1403BDD35,
// Muun 1403BDD50, inventory 1403BDD8D with the period info of a period item first, 1403BDD7A); the use time, the answer and the
// DataServer log (14052FCE0) follow either way
void CMiracleBoxShop::ItemCreateResult(int aIndex, CItem & Item, time_t lDuration, int iSection)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iKindA = GetItemKindA(Item.m_Type);
	BYTE btPos;

	if (iKindA == ITEM_KIND_A_EVENT_INVENTORY_ITEM)
	{
		btPos = gObjEventInventoryInsertItem(aIndex, Item);
	}
	else if (iKindA == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
	{
		if (g_CMuunSystem.IsSetPeriodMuun(Item.m_Type) == false && g_CMuunSystem.IsMuunExpireDate(Item.m_Type) == true)
		{
			Item.SetMuunItemPeriodExpire();
		}

		btPos = gObjMuunInventoryInsertItem(aIndex, Item, lDuration);
	}
	else
	{
		btPos = gObjInventoryInsertItem(aIndex, Item);
	}

	PMSG_MIRACLEBOX_ITEM pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, MIRACLEBOX_HEAD, MIRACLEBOX_SUB_ITEM, sizeof(pMsg));
	memset(pMsg.ItemInfo, 0, sizeof(pMsg.ItemInfo));

	if (btPos == 0xFF)
	{
		g_Log.Add("[MiracleBoxShop][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", Item.m_Type >> 9, Item.m_Type & 0x1FF,
			Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
	}
	else
	{
		ItemByteConvert(pMsg.ItemInfo, Item);
		g_Log.Add("[MiracleBoxShop][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", Item.m_Type >> 9, Item.m_Type & 0x1FF,
			Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);

		if (iKindA == ITEM_KIND_A_EVENT_INVENTORY_ITEM)
		{
			GSProtocol.GCEventInvenItemOneSend(aIndex, btPos);
		}
		else if (iKindA == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			GSProtocol.GCMuunInventoryItemOneSend(aIndex, btPos);
		}
		else
		{
			if (lDuration > 0)
			{
				g_PeriodItemEx.SetPeriodItemInfo(lpObj, Item.m_Type, Item.m_Number, lDuration);
			}

			GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
		}
	}

	this->m_mapLastUse[aIndex] = GetTickCount();
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	this->GDReqItemLog(aIndex, iSection, &Item);
}

// dump 14052FCE0: C1 C1 to the DataServer, IGC_MossLottery_Log (DataServer 140029550)
void CMiracleBoxShop::GDReqItemLog(int aIndex, int iSection, CItem * lpItem)
{
	SDHP_REQ_MOSSLOTTERY_LOG pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0xC1, sizeof(pMsg));
	pMsg.iCharacterId = gObj[aIndex].m_PlayerData->m_iCharacterDbNumber;
	pMsg.iSection = iSection;
	pMsg.btItemType = ITEM_GET_TYPE(lpItem->m_Type);
	pMsg.wItemIndex = ITEM_GET_INDEX(lpItem->m_Type);
	pMsg.btDurability = (BYTE)lpItem->m_Durability;
	pMsg.btSkill = lpItem->m_Option1;
	pMsg.btLuck = lpItem->m_Option2;
	pMsg.btOption = lpItem->m_Option3;
	ItemIsBufExOption(pMsg.btExcOption, lpItem);
	pMsg.btSetOption = lpItem->m_SetOption;
	memcpy(pMsg.btSocketOption, lpItem->m_SocketOption, sizeof(pMsg.btSocketOption));
	pMsg.btMainAttribute = lpItem->m_BonusSocketOption;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}
