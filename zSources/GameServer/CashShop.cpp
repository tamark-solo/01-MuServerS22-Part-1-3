// CashShop.cpp: implementation of the CItemShop class.
// GS-N 1.00.18 JPN	0x00585620	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CashShop.h"
#include "InstanceSystem.h"
#include "VipSys.h"
#include "GameServer.h"
#include "GameMain.h"
#include "TLog.h"
#include "DSProtocol.h"
#include "SProtocol.h"
#include "NoticeSystem.h"
#include "winutil.h"
#include "gObjMonster.h"
#include "LogToFile.h"
#include "configread.h"
#include "GMMng.h"
#include "CastleSiegeSync.h"
#include "PeriodItemEx.h"
#include "PentagramSystem.h"
#include "ItemSocketOptionSystem.h"
#include "BloodCastle.h"
#include "DevilSquare.h"
#include "ChaosCastle.h"
#include "IniReader.h"
#include "LuaPlugin.h"
#include "ItemDropControl.h"
#include "PentagramMixSystem.h"
#include "WingCoreSystem.h"
#include "AbilityCard.h"
#include "BuffEffectSlot.h"
#include "OfflineLevelling.h"

CItemShop g_CashShop;
static CLogToFile * ITEMSHOP_LOG;

// dump 140311213..14031158C (CItemShop::LoadItemInfo): ';' separated stoi values, at most iCount, the rest -1
static void CashShopReadTokens(const char * szValue, int * lpValues, int iCount)
{
	for (int i = 0; i < iCount; i++)
	{
		lpValues[i] = -1;
	}

	char szTemp[256];
	strncpy_s(szTemp, szValue, _TRUNCATE);

	char * lpContext = NULL;
	char * lpToken = strtok_s(szTemp, ";", &lpContext);

	for (int i = 0; lpToken != NULL && i < iCount; i++)
	{
		lpValues[i] = atoi(lpToken);
		lpToken = strtok_s(NULL, ";", &lpContext);
	}
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////


CItemShop::CItemShop()
{
	this->MapItemInfo.clear();
	this->VecItemList.clear();
	this->VecPackageList.clear();
	this->hGoblinThread = NULL;
	InitializeCriticalSection(&this->critPendingPurchase);
	return;
}

CItemShop::~CItemShop()
{
	delete ITEMSHOP_LOG;
	DeleteCriticalSection(&this->critPendingPurchase);
	return;
}


void CItemShop::Initialize()
{
	this->bCashItemListReload = FALSE;

	if(ITEMSHOP_LOG == NULL)
	{
		ITEMSHOP_LOG = new CLogToFile("ITEMSHOP_LOG", g_ConfigRead.server.GetCashShopLogPath(), g_ConfigRead.server.GetLogMaxFileSize(),
		g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_CASHSHOP));
	}

	// dump 140310090: a ManualPlay / SpeedServer server reads CashShop.ini and the CashShop folder from its own data folder
	const char * szFolder = g_ConfigRead.server.GetPlayModeFolder();
	char szTemp[256];

	if (szFolder != NULL)
	{
		sprintf(szTemp, "\\%s\\CashShop.ini", szFolder);
	}

	else
	{
		strcpy(szTemp, "CashShop.ini");
	}

	CIniReader ReadCashShop(g_ConfigRead.GetPath(szTemp));

	this->bIsCashShop = ReadCashShop.ReadInt("CashShop", "CashShopEnable", 1);
	this->bIsGiftSystem = ReadCashShop.ReadInt("CashShop", "GiftSystemEnable", 1);
	
	this->ItemVer1 = ReadCashShop.ReadInt("CashShop", "ItemShopItemVersion1", 512);
	this->ItemVer2 = ReadCashShop.ReadInt("CashShop", "ItemShopItemVersion2", 2011);
	this->ItemVer3 = ReadCashShop.ReadInt("CashShop", "ItemShopItemVersion3", 011);

	this->BannerVer1 = ReadCashShop.ReadInt("CashShop", "ItemShopBannerVersion1", 583);
	this->BannerVer2 = ReadCashShop.ReadInt("CashShop", "ItemShopBannerVersion2", 2011);
	this->BannerVer3 = ReadCashShop.ReadInt("CashShop", "ItemShopBannerVersion3", 001);

	this->GoblinSystem = ReadCashShop.ReadInt("CashShop", "ItemShopGoblinPoint", 1);
	this->GoblinAddCoin = ReadCashShop.ReadInt("CashShop", "ItemShopGoblinAddCoin", 5);
	this->GoblinTime = ReadCashShop.ReadInt("CashShop", "ItemShopGoblinAddTime", 30);
	this->GoblinCoinType = ReadCashShop.ReadInt("CashShop", "ItemShopGoblinCoinType", 1);	// dump default 1 (0 WCoin, 1 Goblin Point)

	this->IsCoinAdder = ReadCashShop.ReadInt("CashShop", "CoinAdder", 0);
	this->CoinAdderType = ReadCashShop.ReadInt("CashShop", "CoinAddType", 0);
	this->CoinAddBC = ReadCashShop.ReadInt("CashShop", "CoinAddBC", 0);
	this->CoinAddDS = ReadCashShop.ReadInt("CashShop", "CoinAddDS", 0);
	this->CoinAddCC = ReadCashShop.ReadInt("CashShop", "CoinAddCC", 0);
	this->CoinAddCW = ReadCashShop.ReadInt("CashShop", "CoinAddCW", 0);
	this->CoinAddNM = ReadCashShop.ReadInt("CashShop", "CoinAddNM", 0);
	this->CoinAddIT = ReadCashShop.ReadInt("CashShop", "CoinAddIT", 0);
	this->CoinAddHatchery = ReadCashShop.ReadInt("CashShop", "CoinAddHatchery", 0);
	this->CoinAddDG = ReadCashShop.ReadInt("CashShop", "CoinAddDG", 0);
	this->CoinAddIF = ReadCashShop.ReadInt("CashShop", "CoinAddIF", 0);
	this->CoinAddKundun = ReadCashShop.ReadInt("CashShop","CoinAddKundun", 0);
	this->CoinAddMedusa = ReadCashShop.ReadInt("CashShop", "CoinAddMedusa", 0);

	g_Log.Add("[ItemShop] Initializing ItemShop with Version: %d/%d/%d (Image Version: %d/%d/%d)", this->ItemVer1, this->ItemVer2, this->ItemVer3,
		this->BannerVer1, this->BannerVer2, this->BannerVer3);

	char szShopFolder[MAX_PATH];

	if (szFolder != NULL)
	{
		sprintf(szShopFolder, "\\%s\\CashShop\\%d.%d.%d", szFolder, this->ItemVer1, this->ItemVer2, this->ItemVer3);
	}

	else
	{
		sprintf(szShopFolder, "\\CashShop\\%d.%d.%d", this->ItemVer1, this->ItemVer2, this->ItemVer3);
	}

	sprintf(szTemp, "%s\\CashItem_Info.xml", szShopFolder);
	this->LoadItemInfo(g_ConfigRead.GetPath(szTemp));

	sprintf(szTemp, "%s\\CashItem_List.xml", szShopFolder);
	this->LoadItemList(g_ConfigRead.GetPath(szTemp));

	sprintf(szTemp, "%s\\CashItem_Package.xml", szShopFolder);
	this->LoadPackages(g_ConfigRead.GetPath(szTemp));

	sprintf(szTemp, "%s\\MonsterGP_Info.xml", szShopFolder);
	this->LoadGPMonsterData(g_ConfigRead.GetPath(szTemp));

	if (this->GoblinSystem)
	{
		g_Log.Add("[ItemShop] Goblin Point System Enabled (AddCoin:%d) (Delay:%d seconds) (CoinType:%d)", this->GoblinAddCoin, this->GoblinTime, this->GoblinCoinType);
	}
}

void CItemShop::Run()
{
	if(!this->GoblinSystem) return;

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE) return;

	for(int i=g_ConfigRead.server.GetObjectStartUserIndex();i<g_ConfigRead.server.GetObjectMax();i++)
	{
		if(gObj[i].Connected > PLAYER_LOGGED && (gObj[i].m_bOff == false || gObj[i].m_bOffLevel == true && g_OffLevel.m_General.AllowGainGoblinPoint == true))
		{
			if((GetTickCount() - gObj[i].m_PlayerData->m_GoblinTime) >= (this->GoblinTime * 1000))
			{
				GDReqInGameShopPointAdd(i, this->GoblinCoinType, this->GoblinAddCoin);
				gObj[i].m_PlayerData->m_GoblinTime = GetTickCount();
			}
		}
	}
}

void CItemShop::CashShopOptioNReload()
{
	this->bCashItemListReload = TRUE;

	g_Log.Add("[ItemShop] Reload Info - START");

	CIniReader ReadCashShop(g_ConfigRead.GetPath("CashShop.ini"));

	this->ItemVer1 = ReadCashShop.ReadInt("CashShop", "ItemShopItemVersion1", 512);
	this->ItemVer2 = ReadCashShop.ReadInt("CashShop", "ItemShopItemVersion2", 2011);
	this->ItemVer3 = ReadCashShop.ReadInt("CashShop", "ItemShopItemVersion3", 011);

	this->BannerVer1 = ReadCashShop.ReadInt("CashShop", "ItemShopBannerVersion1", 583);
	this->BannerVer2 = ReadCashShop.ReadInt("CashShop", "ItemShopBannerVersion2", 2011);
	this->BannerVer3 = ReadCashShop.ReadInt("CashShop", "ItemShopBannerVersion3", 001);

	this->GoblinSystem = ReadCashShop.ReadInt("CashShop", "ItemShopGoblinPoint", 1);
	this->GoblinAddCoin = ReadCashShop.ReadInt("CashShop", "ItemShopGoblinAddCoin", 5);
	this->GoblinTime = ReadCashShop.ReadInt("CashShop", "ItemShopGoblinAddTime", 30);
	this->GoblinCoinType = ReadCashShop.ReadInt("CashShop", "ItemShopGoblinCoinType", 1);	// dump default 1 (0 WCoin, 1 Goblin Point)

	char szTemp[256];

	sprintf(szTemp, "\\CashShop\\%d.%d.%d\\CashItem_Info.xml", this->ItemVer1, this->ItemVer2, this->ItemVer3);
	this->LoadItemInfo(g_ConfigRead.GetPath(szTemp));

	sprintf(szTemp, "\\CashShop\\%d.%d.%d\\CashItem_List.xml", this->ItemVer1, this->ItemVer2, this->ItemVer3);
	this->LoadItemList(g_ConfigRead.GetPath(szTemp));

	sprintf(szTemp, "\\CashShop\\%d.%d.%d\\CashItem_Package.xml", this->ItemVer1, this->ItemVer2, this->ItemVer3);
	this->LoadPackages(g_ConfigRead.GetPath(szTemp));

	sprintf(szTemp, "\\CashShop\\%d.%d.%d\\MonsterGP_Info.xml", this->ItemVer1, this->ItemVer2, this->ItemVer3);
	this->LoadGPMonsterData(g_ConfigRead.GetPath(szTemp));

	g_Log.Add("[ItemShop] Reload Info - END");

	this->bCashItemListReload = FALSE;
}



void CItemShop::LoadItemInfo(LPSTR pchFilename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFilename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemShop][ItemInfo] List load failed. [%s] [%s]", pchFilename, res.description());
		return;
	}

	this->MapItemInfo.clear();

	ITEMSHOP_ITEMINFO ItemInfo;

	pugi::xml_node main = file.child("CashItemInfo");

	for (pugi::xml_node item = main.child("Item"); item; item = item.next_sibling())
	{
		ItemInfo.wGUID = item.attribute("GUID").as_int();
		ItemInfo.wID = item.attribute("ID").as_int();
		ItemInfo.wItemGroup = item.attribute("Cat").as_int();
		ItemInfo.wItemType = item.attribute("Index").as_int();
		ItemInfo.wItemLevel = item.attribute("Level").as_int();
		ItemInfo.wItemDurability = item.attribute("Durability").as_int();
		ItemInfo.btItemSkill = item.attribute("Skill").as_int();
		ItemInfo.btItemLuck = item.attribute("Luck").as_int();
		ItemInfo.btItemOption = item.attribute("Option").as_int();
		CashShopReadTokens(item.attribute("Exc").as_string(""), ItemInfo.iItemExc, MAX_CASHSHOP_EXC);	// 1403111A3
		ItemInfo.btItemSetOption = item.attribute("Set").as_int();
		ItemInfo.btItemSocketCount = item.attribute("SocketCount").as_int();

		if (ItemInfo.btItemSocketCount != 0 && g_SocketOptionSystem.GetSlotCount(ITEMGET(ItemInfo.wItemGroup, ItemInfo.wItemType)) < MAX_SOCKET_OPTION &&
			ItemInfo.btItemSocketCount > 3)	// 1406BE200: the socket necklaces have 3 slots
		{
			ItemInfo.btItemSocketCount = 3;
		}

		int iTokens[MAX_CASHSHOP_EXC];

		CashShopReadTokens(item.attribute("SocketInfo").as_string(""), iTokens, MAX_CASHSHOP_SOCKET);	// 140311664

		for (int i = 0; i < MAX_CASHSHOP_SOCKET; i++)
		{
			ItemInfo.btItemSocketInfo[i] = (BYTE)iTokens[i];
		}

		CashShopReadTokens(item.attribute("OptSlotInfo").as_string("0;0"), iTokens, MAX_CASHSHOP_OPTSLOT);	// 140311AAA

		for (int i = 0; i < MAX_CASHSHOP_OPTSLOT; i++)
		{
			ItemInfo.btItemOptSlotInfo[i] = (BYTE)iTokens[i];
		}

		ItemInfo.btItemAttribute = item.attribute("Element").as_int();
		ItemInfo.btItemType = item.attribute("Type").as_int();
		ItemInfo.dwItemPeriodTime = item.attribute("Duration").as_int();
		ItemInfo.btItemRank = item.attribute("Rank").as_int();	// 140311F7B

		// S22 (dump 140311FA8): Description, "None" with an error box when empty, without the characters . ; ~ % '
		// (1403120C2, they would break the DataServer query), at most 50 characters (140312183)
		std::string strDescription = item.attribute("Description").as_string("");

		if (strDescription.empty() == true)
		{
			g_Log.MsgBox("[ItemShop][ItemInfo] Error - ID:%d -> Description is empty", ItemInfo.wID);
			strDescription = "None";
		}

		const char szForbidden[] = { '.', ';', '~', '%', '\'' };

		for (int i = 0; i < sizeof(szForbidden); i++)
		{
			strDescription.erase(std::remove(strDescription.begin(), strDescription.end(), szForbidden[i]), strDescription.end());
		}

		memset(ItemInfo.szDescription, 0, sizeof(ItemInfo.szDescription));
		strncpy(ItemInfo.szDescription, strDescription.c_str(), sizeof(ItemInfo.szDescription) - 1);

		if (this->MapItemInfo.insert(std::pair<int, ITEMSHOP_ITEMINFO>(ItemInfo.wID, ItemInfo)).second == false)
		{
			g_Log.AddC(TColor::Red, "[ItemShop][LoadItemInfo] ERROR: Duplicated Entry in config file: ID:%d",
				ItemInfo.wID);
		}
	}

	g_Log.Add("[ItemShop][Load ItemInfo] - Complete! - Total:%d",
		this->MapItemInfo.size());
}

void CItemShop::LoadItemList(LPSTR pchFilename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFilename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemShop][ItemList] List load failed. [%s] [%s]", pchFilename, res.description());
		return;
	}

	this->VecItemList.clear();

	ITEMSHOP_ITEMLIST ItemList;

	pugi::xml_node main = file.child("CashItemList");

	for (pugi::xml_node item = main.child("Item"); item; item = item.next_sibling())
	{
		ItemList.btGuid = item.attribute("GUID").as_int();
		ItemList.wItemIndex = item.attribute("iIndex").as_int();
		ItemList.wItemSubIndex = item.attribute("iSubIndex").as_int();
		ItemList.wItemOptionSelect = item.attribute("OptionSelect").as_int();
		ItemList.wPackageID = item.attribute("PackageID").as_int();
		ItemList.btCoinType = item.attribute("CoinType").as_int();
		ItemList.wPrice = item.attribute("CoinValue").as_int();
		ItemList.wItemInfoGUID = item.attribute("UniqueID1").as_int();
		ItemList.wItemInfoID = item.attribute("UniqueID2").as_int();
		ItemList.ItemCategory = item.attribute("ShopCategory").as_int();
		ItemList.ItemGoblinPoint = item.attribute("GPRewardValue").as_int();
		ItemList.btEnableForSale = item.attribute("CanBuy").as_int();
		ItemList.btEnableForGift = item.attribute("CanGift").as_int();
		ItemList.btRandomItemPackage = item.attribute("RandomItemSelect").as_int();

		this->VecItemList.push_back(ItemList);
	}

	g_Log.Add("[ItemShop][Load ItemList] - Complete! - Total:%d",
		this->VecItemList.size());
}

void CItemShop::LoadPackages(LPSTR pchFilename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFilename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemShop][PackageList] File load fail: %s [%s]", pchFilename, res.description());
		return;
	}

	ITEMSHOP_PACKAGELIST PackInfo;

	this->VecPackageList.clear();

	pugi::xml_node main = file.child("CashItemPackage");

	for (pugi::xml_node package = main.child("Package"); package; package = package.next_sibling())
	{
		PackInfo.Guid = package.attribute("GUID").as_int();
		PackInfo.PackageID = package.attribute("ID").as_int();
		PackInfo.ItemSeqNum = package.attribute("ItemSequence").as_int();
		PackInfo.wItemInfoGUID = package.attribute("UniqueID1").as_int();
		PackInfo.wItemInfoID = package.attribute("UniqueID2").as_int();

		if (this->MapItemInfo.find(PackInfo.wItemInfoID) == this->MapItemInfo.end())
		{
			g_Log.AddC(TColor::Red, "[ItemShop][Load ItemList] ERROR: ItemInfo not exist (GUID:%d ID:%d)",
				PackInfo.wItemInfoGUID, PackInfo.wItemInfoID);
		}

		else
		{
			this->VecPackageList.push_back(PackInfo);
		}
	}

	g_Log.Add("[ItemShop][Package Load List] Complete! - Total:%d", this->VecPackageList.size());
}

void CItemShop::LoadGPMonsterData(LPSTR pchFilename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFilename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemShop][GPMonsterList] File load fail: %s [%s]", pchFilename, res.description());
		return;
	}

	GP_PERMONSTER_DATA GPInfo;
	this->VecGpMonster.clear();

	pugi::xml_node main = file.child("MonsterGPInfo");

	for (pugi::xml_node monster = main.child("Monster"); monster; monster = monster.next_sibling())
	{
		if (monster.attribute("Enable").as_bool() == false)
		{
			continue;
		}

		GPInfo.MonsterID = monster.attribute("Index").as_int();
		GPInfo.MapNumber = monster.attribute("MapNumber").as_int();
		GPInfo.Coins = monster.attribute("CoinValue").as_int();
		GPInfo.CoinType = monster.attribute("CoinType").as_int();
		GPInfo.StatGain = monster.attribute("StatGain").as_int(0);
		GPInfo.StatGainProbability = monster.attribute("StatGainProbability").as_int(0);

		this->VecGpMonster.push_back(GPInfo);
	}

	g_Log.Add("[ItemShop][GP Load List] Complete! - Total:%d", this->VecGpMonster.size());
}

BOOL CItemShop::AddUser(LPOBJ lpObj)
{
	PMSG_REQ_INGAMESHOPINIT pInit;
	PHeadSubSetB((LPBYTE)&pInit, 0xD2, 0x00, sizeof(pInit));
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pInit, sizeof(pInit));
	this->GCShopVersion(lpObj);
	lpObj->m_PlayerData->m_GoblinTime = GetTickCount();
	this->CGCashPoint(lpObj);
	return TRUE;
}

#pragma pack (1)
// S22 layout - dump CGCashShopOpen 140312F10 (C1 D2:02, 6 bytes): open type echoed, result 1 for open and close
struct PMSG_ANS_CASHSHOPOPEN
{
	PBMSG_HEAD2 head;	// C1:D2:02
	BYTE btShopOpenType;	// 4
	BYTE btResult;	// 5
};
static_assert(sizeof(PMSG_ANS_CASHSHOPOPEN) == 6, "PMSG_ANS_CASHSHOPOPEN must be 6 bytes");
#pragma pack ()

// D2:10 -> DataServer DD:00 (dump 140313250 / 1403C6990): search text of 1..50 characters, the DataServer rejects ' and space
void CItemShop::CGReqInventorySearch(LPOBJ lpObj, PMSG_REQ_CASHSHOP_INVENTORY_SEARCH * lpMsg)
{
	if (this->bIsCashShop == FALSE)
	{
		return;
	}

	if (!gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return;
	}

	if (lpObj->Connected != PLAYER_PLAYING && lpObj->Type != OBJ_USER)
	{
		return;
	}

	char szSearch[CASHSHOP_SEARCH_TEXT_LEN + 1] = { 0 };
	memcpy(szSearch, lpMsg->szSearch, CASHSHOP_SEARCH_TEXT_LEN);
	int iLen = strlen(szSearch);

	if (iLen < 1 || iLen > CASHSHOP_SEARCH_TEXT_LEN - 1)
	{
		return;
	}

	SDHP_REQ_CASHSHOP_INVENTORY_SEARCH pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xDD, 0x00, sizeof(pMsg));
	pMsg.wIndex = lpObj->m_Index;
	pMsg.btInventoryType = (lpMsg->cStorage == 'S') ? CASHSHOP_SEARCH_STORAGE : CASHSHOP_SEARCH_GIFT;
	pMsg.btPage = lpMsg->btPage;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.szSearch, lpMsg->szSearch, CASHSHOP_SEARCH_TEXT_LEN);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// DataServer DD:00 -> C2 D2:10 (storage, 29 bytes per item) / D2:16 (gifts, 80 bytes per item), the page asked (1-based) of 12
void CItemShop::DGAnsInventorySearch(SDHP_ANS_CASHSHOP_INVENTORY_SEARCH * lpMsg)
{
	int aIndex = lpMsg->wIndex;

	if (ObjectMaxRange(aIndex) == false)	// the dump does not check the index
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (!gObjIsAccontConnect(aIndex, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, aIndex);
		return;
	}

	if (lpMsg->btInventoryType != CASHSHOP_SEARCH_STORAGE && lpMsg->btInventoryType != CASHSHOP_SEARCH_GIFT)
	{
		g_Log.Add("[ItemShop][Bug Tracker] [%s][%s] Invalid Inventory Type [%d]", lpObj->AccountID, lpObj->Name, lpMsg->btInventoryType);
		return;
	}

	BYTE btBuffer[sizeof(PMSG_CASHSHOP_SEARCH_LIST) + sizeof(PMSG_CASHSHOP_SEARCH_GIFT_ITEM) * CASHSHOP_SEARCH_PAGE_SIZE];
	PMSG_CASHSHOP_SEARCH_LIST * lpList = (PMSG_CASHSHOP_SEARCH_LIST *)btBuffer;
	SDHP_CASHSHOP_SEARCH_ITEM * lpItem = (SDHP_CASHSHOP_SEARCH_ITEM *)((LPBYTE)lpMsg + sizeof(SDHP_ANS_CASHSHOP_INVENTORY_SEARCH));
	int iTotal = min(lpMsg->iCount, CASHSHOP_SEARCH_MAX_ITEM);
	int iSize = sizeof(PMSG_CASHSHOP_SEARCH_LIST);
	int iPage = 0;
	int iTotalPage = 0;
	int iCount = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	if (iTotal > 0)
	{
		iPage = lpMsg->btPage;
		iTotalPage = (iTotal + CASHSHOP_SEARCH_PAGE_SIZE - 1) / CASHSHOP_SEARCH_PAGE_SIZE;
		int iFirst = (iPage - 1) * CASHSHOP_SEARCH_PAGE_SIZE;

		// the dump sends at least one entry and reads outside the list with a wrong page
		for (int i = iFirst; i >= 0 && i < iTotal && iCount < CASHSHOP_SEARCH_PAGE_SIZE; i++, iCount++)
		{
			SDHP_CASHSHOP_SEARCH_ITEM * lpSrc = &lpItem[i];

			if (lpMsg->btInventoryType == CASHSHOP_SEARCH_STORAGE)
			{
				PMSG_CASHSHOP_SEARCH_STORAGE_ITEM * lpDst = (PMSG_CASHSHOP_SEARCH_STORAGE_ITEM *)(btBuffer + iSize);

				lpDst->iUniqueCode = lpSrc->iUniqueCode;
				lpDst->iAuthCode = lpSrc->iAuthCode;
				lpDst->iUniqueID1 = lpSrc->iUniqueID1;
				lpDst->iUniqueID2 = lpSrc->iUniqueID2;
				lpDst->iUniqueID3 = lpSrc->iUniqueID3;
				lpDst->btType = 'P';
				iSize += sizeof(PMSG_CASHSHOP_SEARCH_STORAGE_ITEM);
			}
			else
			{
				PMSG_CASHSHOP_SEARCH_GIFT_ITEM * lpDst = (PMSG_CASHSHOP_SEARCH_GIFT_ITEM *)(btBuffer + iSize);

				lpDst->iUniqueCode = lpSrc->iUniqueCode;
				lpDst->iAuthCode = lpSrc->iAuthCode;
				lpDst->iUniqueID1 = lpSrc->iUniqueID1;
				lpDst->iUniqueID2 = lpSrc->iUniqueID2;
				lpDst->iUniqueID3 = lpSrc->iUniqueID3;
				lpDst->btType = 'P';
				memcpy(lpDst->szGiftName, lpSrc->szGiftName, sizeof(lpDst->szGiftName));
				memcpy(lpDst->szMessage, lpSrc->szMessage, sizeof(lpDst->szMessage));
				iSize += sizeof(PMSG_CASHSHOP_SEARCH_GIFT_ITEM);
			}
		}
	}

	PHeadSubSetW((LPBYTE)lpList, 0xD2, (lpMsg->btInventoryType == CASHSHOP_SEARCH_STORAGE) ? 0x10 : 0x16, iSize);
	lpList->iPage = iPage;
	lpList->iTotalPage = iTotalPage;
	lpList->iCount = iCount;

	IOCP.DataSend(aIndex, btBuffer, iSize);
}

BOOL CItemShop::CGCashShopOpen(LPOBJ lpObj, PMSG_REQ_INGAMESHOPOPEN * lpMsg)
{
	PMSG_ANS_CASHSHOPOPEN pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x02, sizeof(PMSG_ANS_CASHSHOPOPEN));

	// dump 140312F45 / 140312F6B: a list reload or a disabled shop answers result 0 (the zeroed packet)
	if ( this->bCashItemListReload == TRUE || this->bIsCashShop == FALSE )
	{
		pMsg.btResult = 0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.head.size);

		return FALSE;
	}

	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return FALSE;
	}

	if ( lpObj->Connected <= PLAYER_LOGGED || lpObj->CloseCount != -1 || lpObj->Type != OBJ_USER )
		return FALSE;

	if ( lpObj->m_PlayerData->m_bSecurityCheck == false || lpObj->m_PlayerData->m_bItemLockCheck == false )	// dump CGCashShopOpen: PD+248 / +256
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,521));	// dump 140312FEA: Lang 521
		pMsg.btResult = 0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.head.size);

		return FALSE;
	}

	// dump 140313035..1403130A5: Devil Square (9, 32), Blood Castle 1..7 (11..17), Chaos Castle 1..7 (18..23, 53), Illusion Temple 1..5
	// (45..49) and 98..99, Doppelganger (82..90), the Imperial Guardian instances (1404DB140), Chaos Castle Survival (97) and map 139
	int iMap = lpObj->MapNumber;

	if ( iMap == 9 || (iMap >= 11 && iMap <= 23) || iMap == 32 || iMap == 53 || (iMap >= 45 && iMap <= 49) || (iMap >= 98 && iMap <= 99) ||
		(iMap >= 82 && iMap <= 90) || IsGaionInstanceMap(iMap) == true || iMap == MAP_INDEX_CHAOSCASTLE_SURVIVAL || iMap == 139 )
	{
		pMsg.btResult = 0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.head.size);

		return FALSE;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		pMsg.btResult = 0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.head.size);

		return FALSE;
	}

	if ( lpMsg->btShopOpenType == 0 && lpObj->m_IfState.use != 0)
	{
		pMsg.btResult = 0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.head.size);

		return FALSE;
	}

	else if ( lpMsg->btShopOpenType == 1 && (lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != 19) )
	{
		pMsg.btResult = 0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.head.size);

		return FALSE;
	}

	BYTE btResult = 0;	// dump 140313189: another open type answers type 0 and result 0

	if ( lpMsg->btShopOpenType == 0 )
	{
		gObjSetIfState(lpObj->m_Index, 1, 1, 19, __FUNCTION__);	// dump 14031311F

		btResult = 1;
		g_Log.Add("[ItemShop] [%s][%s] Opened shop", lpObj->AccountID, lpObj->Name);
	}

	else if ( lpMsg->btShopOpenType == 1 )
	{
		gObjSetIfState(lpObj->m_Index, 0, 0, 0, __FUNCTION__);	// dump 14031314D

		btResult = 1;	// dump 140313152: the close answers 1 too
		g_Log.Add("[ItemShop] [%s][%s] Closed shop", lpObj->AccountID, lpObj->Name);
	}

	pMsg.btShopOpenType = (lpMsg->btShopOpenType == 1) ? 1 : 0;	// dump 140313189: 1 for the close only
	pMsg.btResult = btResult;
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.head.size);

	return TRUE;
}

BOOL CItemShop::CGCashInventoryItemCount(LPOBJ lpObj, PMSG_REQ_INGAMESHOP_INVENTORY *lpMsg)
{
	if (this->bIsCashShop == FALSE)
	{
		return FALSE;
	}

	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID) )
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return FALSE;
	}
	if ( lpObj->Connected !=PLAYER_PLAYING && lpObj->Type != OBJ_USER )
		return FALSE;

	GDReqInGameShopItemList(lpObj->m_Index, lpMsg->InventoryType == 0x53 ? 1 : 2, lpMsg->PageIndex);
	return true;
}

BOOL CItemShop::CGCashPoint(LPOBJ lpObj)
{
	if (this->bIsCashShop == FALSE)
	{
		return FALSE;
	}

	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return FALSE;
	}

	if ( lpObj->Connected !=PLAYER_PLAYING && lpObj->Type != OBJ_USER )
		return FALSE;

	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
	{
		return FALSE;
	}

	GDReqInGameShopPoint(lpObj->m_Index);
	return TRUE;
}

void CItemShop::GCCashPoint(LPOBJ lpObj)
{
	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return;
	}

	PMSG_ANS_INGAMESHOP_POINT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x01, sizeof(PMSG_ANS_INGAMESHOP_POINT));	// dump 1403133A0

	pMsg.btViewType = 0;
	pMsg.dTotalCash = lpObj->m_PlayerData->m_WCoinC;	// PD+0x178
	pMsg.dReserved = 0;
	pMsg.dGoblinPoint = lpObj->m_PlayerData->m_GoblinPoint;	// PD+0x17C

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

// S22 - dump 140313480: one C2 packet per page, D2:0D (storage, 29-byte rows) or D2:0E (gifts, 80-byte rows), 12 rows a page;
// the 9.5 D2:06 count packet and the per-item packets are gone
void CItemShop::GCCashInventoryItemCount(LPOBJ lpObj, LPBYTE lpRecv)
{
	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return;
	}

	ISHOP_ANS_ITEMLIST *lpMsg = (ISHOP_ANS_ITEMLIST *)(lpRecv);

	if ( lpMsg->InvType != 1 && lpMsg->InvType != 2 )
	{
		g_Log.Add("[ItemShop][Bug Tracker] [%s][%s] Invalid Inventory Type [%d]", lpObj->AccountID, lpObj->Name, lpMsg->InvType);
		return;
	}

	BYTE btBuffer[sizeof(PMSG_CASHSHOP_INVENTORY_LIST) + CASHSHOP_INVENTORY_PAGE_ROWS * sizeof(PMSG_CASHSHOP_INVENTORY_GIFT)];
	memset(btBuffer, 0, sizeof(btBuffer));

	PMSG_CASHSHOP_INVENTORY_LIST * lpList = (PMSG_CASHSHOP_INVENTORY_LIST *)btBuffer;
	int iSize = sizeof(PMSG_CASHSHOP_INVENTORY_LIST);

	if ( lpMsg->Count > 0 )
	{
		int iPage = lpMsg->InvNum;
		int iStart = (iPage - 1) * CASHSHOP_INVENTORY_PAGE_ROWS;
		int iRemain = lpMsg->Count - iStart;
		int iRows = 0;

		lpList->iPage = iPage;
		lpList->iTotalPage = lpMsg->Count / CASHSHOP_INVENTORY_PAGE_ROWS + ((lpMsg->Count % CASHSHOP_INVENTORY_PAGE_ROWS) != 0 ? 1 : 0);

		for ( int i = 0; i < CASHSHOP_INVENTORY_PAGE_ROWS && i < iRemain && iStart >= 0; i++ )
		{
			// the dump walks the gift rows up to the total count instead of the rows left on the page: fixed
			ISHOP_ITEMLIST *lpItem = (ISHOP_ITEMLIST *)(lpRecv + sizeof(ISHOP_ANS_ITEMLIST) + (iStart + i) * sizeof(ISHOP_ITEMLIST));

			if ( lpMsg->InvType == 1 )
			{
				PMSG_CASHSHOP_INVENTORY_ITEM * lpRow = (PMSG_CASHSHOP_INVENTORY_ITEM *)(btBuffer + iSize);
				lpRow->UniqueCode = lpItem->UniqueCode;
				lpRow->AuthCode = lpItem->AuthCode;
				lpRow->UniqueID1 = lpItem->UniqueID1;
				lpRow->UniqueID2 = lpItem->UniqueID2;
				lpRow->UniqueID3 = lpItem->UniqueID3;
				lpRow->btType = 0x50;
				iSize += sizeof(PMSG_CASHSHOP_INVENTORY_ITEM);
			}
			else
			{
				PMSG_CASHSHOP_INVENTORY_GIFT * lpRow = (PMSG_CASHSHOP_INVENTORY_GIFT *)(btBuffer + iSize);
				lpRow->UniqueCode = lpItem->UniqueCode;
				lpRow->AuthCode = lpItem->AuthCode;
				lpRow->UniqueID1 = lpItem->UniqueID1;
				lpRow->UniqueID2 = lpItem->UniqueID2;
				lpRow->UniqueID3 = lpItem->UniqueID3;
				lpRow->btType = 0x50;
				memcpy(lpRow->szGiftName, lpItem->GiftName, sizeof(lpRow->szGiftName));
				memcpy(lpRow->szMessage, lpItem->Message, sizeof(lpRow->szMessage));	// 40 of the 41 bytes
				iSize += sizeof(PMSG_CASHSHOP_INVENTORY_GIFT);
			}

			iRows++;
		}

		lpList->iCount = iRows;
	}

	PHeadSubSetW((LPBYTE)lpList, 0xD2, (lpMsg->InvType == 1) ? 0x0D : 0x0E, iSize);
	IOCP.DataSend(lpObj->m_Index, btBuffer, iSize);
}

void CItemShop::CGCashInventoryItemUse(LPOBJ lpObj, PMSG_REQ_INGAMESHOP_ITEMUSE *lpMsg)
{
	PMSG_ANS_INGAMESHOP_ITEMUSE pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x0B, sizeof(pMsg));

	if (this->bIsCashShop == FALSE)
	{
		return;
	}

	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return;
	}

	if ( lpObj->Connected !=PLAYER_PLAYING && lpObj->Type != OBJ_USER )
		return;

	ITEM_ATTRIBUTE * lpItem = GetItemAttr(lpMsg->ItemID);

	if(lpItem == NULL)
	{
		pMsg.result = CS_USE_ITEM_INTERNAL_ERROR;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[ItemShop][Bug Tracker] [%s][%s] Item doesn't exist (%d)", lpObj->AccountID, lpObj->Name, lpMsg->ItemID);
		return;
	}

	if(lpItem->ItemKindA == 11 && CheckEventInventoryEmptySpace(lpObj, lpItem->Height, lpItem->Width) == false)
	{
		g_Log.Add("[ItemShop][Bug Tracker] [%s][%s] Event Inventory space isn't sufficient (%s)(%d)(%d)", lpObj->AccountID, lpObj->Name, lpItem->Name, lpItem->Height, lpItem->Width);
		pMsg.result = CS_USE_ITEM_CANNOT_USE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	else if(lpItem->ItemKindA == 12 && gObjChkMuunInventoryEmpty(lpObj) == false)
	{
		g_Log.Add("[ItemShop][Bug Tracker] [%s][%s] Muun Inventory space isn't sufficient (%s)(%d)(%d)", lpObj->AccountID, lpObj->Name, lpItem->Name, lpItem->Height, lpItem->Width);
		pMsg.result = CS_USE_ITEM_CANNOT_USE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	else if ( ::CheckInventoryEmptySpace(lpObj, lpItem->Height, lpItem->Width ) == 0 )
	{
		pMsg.result = CS_USE_ITEM_CANNOT_USE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[ItemShop][Bug Tracker] [%s][%s] Inventory space isn't sufficient (%s)(%d)(%d)", lpObj->AccountID, lpObj->Name, lpItem->Name, lpItem->Height, lpItem->Width);
		return;
	}

	if(this->CheckBuyCondition(lpObj, lpMsg->ItemID) == false)
	{
		pMsg.result = CS_USE_ITEM_CANNOT_USE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[ItemShop][Bug Tracker] [%s][%s] Cannot use this item: (%s)", lpObj->AccountID, lpObj->Name, lpItem->Name);
		return;
	}

	int iLuaResult = LuaPlugin_OnCashShopItemUse(lpObj->m_Index, lpMsg->UniqueCode, lpMsg->AuthCode, lpMsg->ItemID);	// Plugins\LuaAPI (dump 1403182E0): non-zero is the result code

	if (iLuaResult != 0)
	{
		pMsg.result = iLuaResult;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	GDReqInGameShopItemUse(lpObj->m_Index, lpMsg->UniqueCode, lpMsg->AuthCode);
	g_Log.Add("[ItemShop] [%s][%s] Request to Use Item (Code:%d) (Auth:%d) (Name:%s)", lpObj->AccountID,lpObj->Name, lpMsg->UniqueCode, lpMsg->AuthCode, lpItem->Name);
}

void CItemShop::GCCashInventoryItemUse(LPOBJ lpObj, int Result, int UniqueCode, int AuthCode, int ID1, int ID2, int ID3)
{
	PMSG_ANS_INGAMESHOP_ITEMUSE pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x0B, sizeof(pMsg));

	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return;
	}

	if ( lpObj->Connected !=PLAYER_PLAYING && lpObj->Type != OBJ_USER )
		return;

	std::map<int, ITEMSHOP_ITEMINFO>::iterator Iter = this->MapItemInfo.find(ID3);

	if(Iter == this->MapItemInfo.end())
	{
		g_Log.Add("[ItemShop] [%s][%s] Using Item Failed: Item not found in CashItemList (ItemInfo) (%d/%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, UniqueCode, AuthCode);
		pMsg.result = CS_USE_ITEM_INTERNAL_ERROR;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	ITEM_ATTRIBUTE * lpItemInfo = GetItemAttr(ITEMGET(Iter->second.wItemGroup, Iter->second.wItemType));

	if(lpItemInfo == NULL)
	{
		g_Log.Add("[ItemShop] [%s][%s] Using Item Failed: Item not found in ItemList (%d/%d) (ID:%d/%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, Iter->second.wItemGroup, Iter->second.wItemType, UniqueCode, AuthCode);
		pMsg.result = CS_USE_ITEM_INTERNAL_ERROR;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if(lpItemInfo->ItemKindA == 11 && CheckEventInventoryEmptySpace(lpObj, lpItemInfo->Height, lpItemInfo->Width) == false)
	{
		GDReqInGameShopItemRollbackUse(lpObj->m_Index, UniqueCode, AuthCode);
		g_Log.Add("[ItemShop] [%s][%s] Using Item Failed: Not enough space in Event Inventory (%d/%d) (ID:%d/%d) (W:%d) (H:%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, Iter->second.wItemGroup, Iter->second.wItemType, lpItemInfo->Width, lpItemInfo->Height, UniqueCode, AuthCode);
		pMsg.result = CS_USE_ITEM_CANNOT_USE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	else if(lpItemInfo->ItemKindA == 12 && gObjChkMuunInventoryEmpty(lpObj) == false)
	{
		GDReqInGameShopItemRollbackUse(lpObj->m_Index, UniqueCode, AuthCode);
		g_Log.Add("[ItemShop] [%s][%s] Using Item Failed: Not enough space in Muun Inventory (%d/%d) (ID:%d/%d) (W:%d) (H:%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, Iter->second.wItemGroup, Iter->second.wItemType, lpItemInfo->Width, lpItemInfo->Height, UniqueCode, AuthCode);
		pMsg.result = CS_USE_ITEM_CANNOT_USE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	else if(g_AbilityCard.IsCardItem(ITEMGET(Iter->second.wItemGroup, Iter->second.wItemType)) == true && g_AbilityCard.GetEmptySlot(lpObj) == 0xFFFF)	// dump 14031466C
	{
		GDReqInGameShopItemRollbackUse(lpObj->m_Index, UniqueCode, AuthCode);
		g_Log.Add("[ItemShop] [%s][%s] Using Item Failed: Not enough space in AbilityCard Inventory (%d/%d) (ID:%d/%d) (W:%d) (H:%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, Iter->second.wItemGroup, Iter->second.wItemType, lpItemInfo->Width, lpItemInfo->Height, UniqueCode, AuthCode);
		pMsg.result = CS_USE_ITEM_CANNOT_USE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	else if(CheckInventoryEmptySpace(lpObj, lpItemInfo->Height, lpItemInfo->Width) == false)
	{
		GDReqInGameShopItemRollbackUse(lpObj->m_Index, UniqueCode, AuthCode);
		g_Log.Add("[ItemShop] [%s][%s] Using Item Failed: Not enough space in Inventory (%d/%d) (ID:%d/%d) (W:%d) (H:%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, Iter->second.wItemGroup, Iter->second.wItemType, lpItemInfo->Width, lpItemInfo->Height, UniqueCode, AuthCode);
		pMsg.result = CS_USE_ITEM_CANNOT_USE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if(Result == 0)
	{
		g_Log.Add("[ItemShop] [%s][%s] Using Item Failed. (%d/%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, UniqueCode, AuthCode);
		pMsg.result = CS_USE_ITEM_NOT_EXISTS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if(Iter->second.btItemType == 1)	// seals / scrolls: the buff time left is added, 50 days at most (dump 1403147E9)
	{
		int iItemCode = ITEMGET(Iter->second.wItemGroup, Iter->second.wItemType);
		int iDuration = Iter->second.dwItemPeriodTime * 60;
		int iRemainTime = gObjGetItemBuffRemainTime(lpObj, iItemCode);

		if (iRemainTime > 0)
		{
			iDuration += iRemainTime;

			if (iDuration > 4320000)
			{
				GDReqInGameShopItemRollbackUse(lpObj->m_Index, UniqueCode, AuthCode);
				g_Log.Add("[ItemShop] [%s][%s] Using Item Failed: Sum of Buff over 50 days. (%d/%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, UniqueCode, AuthCode);
				return;	// 14031487B: no answer
			}
		}

		g_PeriodItemEx.SetPeriodItemInfo(lpObj, iItemCode, 0, iDuration);
	}

	else if(Iter->second.btItemType == 2)	// items with an expiry date (dump 1403148A4)
	{
		int iItemCode = ITEMGET(Iter->second.wItemGroup, Iter->second.wItemType);
		BYTE SocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
		BYTE OptSlot[MAX_ITEM_EXTOPTION] = { 0xFF, 0xFF, 0xFF };

		if (lpItemInfo->ItemKindA == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			time_t lExpireDate = (Iter->second.dwItemPeriodTime != 0) ? g_PeriodItemEx.GetExpireDate(Iter->second.dwItemPeriodTime * 60) : 0;	// 140314900: the expiry date

			ItemCreateEx(lpObj->m_Index, 224, 0, 0, iItemCode, Iter->second.wItemLevel, Iter->second.wItemDurability, 0, 0, 0, lpObj->m_Index, 0, 0, lExpireDate, SocketOption, 0, NULL);
		}

		else
		{
			int Option1 = Iter->second.btItemSkill;
			int Option2 = Iter->second.btItemLuck;
			BYTE NewOption = 0;
			BYTE MainAttribute = 0;

			// earrings, 4th / 5th wings, guardians, artifacts and legendary weapons take their tokens (140314980..140314A3D), the others
			// the excellent options (1404E1890). The core wings also get the empty core slot here (the dump does it only for Type 0)
			if (g_ItemDropControl.MakeBagSpecialOption(Iter->second.iItemExc, MAX_CASHSHOP_EXC, iItemCode, SocketOption, OptSlot, &MainAttribute) == false)
			{
				NewOption = g_ItemDropControl.MakeBagExcOption(Iter->second.iItemExc, MAX_CASHSHOP_EXC, iItemCode, Option1, Option2, SocketOption);
			}

			if (g_SocketOptionSystem.GetSlotCount(iItemCode) < MAX_SOCKET_OPTION && Iter->second.btItemSocketCount >= 1 && Iter->second.btItemSocketCount <= MAX_SOCKET_OPTION)	// 140314AC6: socket necklaces
			{
				for (int i = 0; i < MAX_SOCKET_OPTION; i++)
				{
					SocketOption[i] = (i < Iter->second.btItemSocketCount) ? 0xFE : 0xFF;
				}

				MainAttribute = 0xFF;
			}

			ItemCreateEx(lpObj->m_Index, 236, 0, 0, iItemCode, Iter->second.wItemLevel, Iter->second.wItemDurability, Option1, Option2, Iter->second.btItemOption,
				lpObj->m_Index, NewOption, Iter->second.btItemSetOption, Iter->second.dwItemPeriodTime * 60, SocketOption, MainAttribute, OptSlot);
		}
	}

	else if(Iter->second.btItemType == 3)	// character cards (dump 140314BB0), GDCharCardBuy card type
	{
		BYTE btCardType = 0xFF;

		switch (ITEMGET(Iter->second.wItemGroup, Iter->second.wItemType))
		{
			case ITEMGET(14,91):	btCardType = 0;		break;
			case ITEMGET(14,169):	btCardType = 1;		break;
			case ITEMGET(14,281):	btCardType = 2;		break;
			case ITEMGET(13,97):	btCardType = 3;		break;
			case ITEMGET(13,98):	btCardType = 4;		break;
			case ITEMGET(13,99):	btCardType = 5;		break;
			case ITEMGET(13,101):	btCardType = 6;		break;
			case ITEMGET(20,57):	btCardType = 7;		break;
			case ITEMGET(20,66):	btCardType = 8;		break;
			case ITEMGET(20,67):	btCardType = 9;		break;
			case ITEMGET(20,93):	btCardType = 10;	break;
			case ITEMGET(20,244):	btCardType = 11;	break;
			case ITEMGET(20,305):	btCardType = 12;	break;
		}

		if (btCardType == 0xFF)
		{
			pMsg.result = CS_USE_ITEM_CANNOT_USE;
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.AddC(TColor::Red,  "[ItemShop] (%s)(%s) ERROR: Trying to use UNKNOWN character card (%d/%d)", lpObj->AccountID, lpObj->Name, Iter->second.wItemGroup, Iter->second.wItemType);
			return;
		}

		GDCharCardBuy(lpObj->AccountID, btCardType);
	}

	else if(Iter->second.btItemType == 4)
	{
		// dump 140314D44..140314E2A: a VIP user (CVipSystem::IsVipUser 1404B65B0, no VIP on an equality server) may not take a lower
		// VIP type than its own (1404B65F0); a user without VIP may not take type 0
		bool bVipUser = g_VipSystem.IsVipUser(lpObj);

		if (bVipUser == false && Iter->second.wItemLevel == 0)
		{
			GDReqInGameShopItemRollbackUse(lpObj->m_Index, UniqueCode, AuthCode);
			pMsg.result = CS_USE_ITEM_TICKET_ERROR;
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.AddC(TColor::Red, "[ItemShop] (%s)(%s) ERROR: Non-VIP User cannot buy a ticket with Vip Level == 0", lpObj->AccountID, lpObj->Name, Iter->second.wItemGroup, Iter->second.wItemType);
			return;
		}

		if (bVipUser == true && lpObj->m_PlayerData->VipType > Iter->second.wItemLevel)
		{
			GDReqInGameShopItemRollbackUse(lpObj->m_Index, UniqueCode, AuthCode);
			pMsg.result = CS_USE_ITEM_TICKET_ERROR;
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.AddC(TColor::Red,  "[ItemShop] (%s)(%s) ERROR: Trying to use VIP card with lower VIP level while user has higher VIP level (%d/%d)", lpObj->AccountID, lpObj->Name, Iter->second.wItemGroup, Iter->second.wItemType);
			return;
		}

		GJVipBuy(lpObj->AccountID, Iter->second.wItemLevel, Iter->second.dwItemPeriodTime);
	}

	else if (Iter->second.btItemType == 5)	// Season Pass tickets, Durability = count (dump 140314E38 -> 140488730, which checks the user)
	{
		g_SeasonPassMng.AddTickets(lpObj->m_Index, Iter->second.wItemDurability);
	}

	else if (Iter->second.btItemType == 6)	// Gold Pass 20,123 over the MU pass, Premium Pass 20,124 over the Gold pass (dump 140314E4A)
	{
		// dump 140314E52..140314E63: the pass info is a pointer of the player data, never NULL in the dump (embedded in the port), so
		// its "pCSeasonPassInfo is NULL" branch is not reachable; a pass not loaded goes on to SetPassType, which logs "No DB Load"
		int iItemCode = ITEMGET(Iter->second.wItemGroup, Iter->second.wItemType);

		if (iItemCode == ITEMGET(20,123) || iItemCode == ITEMGET(20,124))	// other items: used without effect
		{
			BYTE btNewType = (iItemCode == ITEMGET(20,123)) ? SEASONPASS_TYPE_GOLD : SEASONPASS_TYPE_PREMIUM;

			// dump 140314EBA / 140314EE9: a current pass (not -1, whatever SeasonPass Enable) and the type below the new one, else rollback
			if (g_SeasonPassMng.GetCurrentPassID() == -1 || lpObj->m_PlayerData->m_SeasonPass.btPassType != btNewType - 1)
			{
				GDReqInGameShopItemRollbackUse(lpObj->m_Index, UniqueCode, AuthCode);

				// Local change: the dump answers CS_USE_ITEM_CANNOT_USE, which the client shows as "check available storage space"
				bool bActive = g_SeasonPassMng.GetCurrentPassID() != -1;
				BYTE btPassType = lpObj->m_PlayerData->m_SeasonPass.btPassType;

				if (bActive == true && btPassType == SEASONPASS_TYPE_MU)	// Premium Pass without the Gold Pass
				{
					MsgOutput(lpObj->m_Index, "Use a Gold Pass Voucher first, the Premium Pass is an upgrade of the Gold Pass.");
				}

				pMsg.result = (bActive == true && btPassType >= btNewType && btPassType <= SEASONPASS_TYPE_PREMIUM) ? CS_USE_ITEM_ALREADY_USING : CS_USE_ITEM_CANNOT_USE_SELECTED;
				IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
				g_Log.Add("[ItemShop] [%s][%s] Using Item Failed: Season Pass type %d does not allow it (%d/%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, btPassType, ID2, ID3, UniqueCode, AuthCode);
				return;
			}

			g_SeasonPassMng.SetPassType(lpObj->m_Index, btNewType);
		}
	}

	else	// dump 140314F6A
	{
		int iItemCode = ITEMGET(Iter->second.wItemGroup, Iter->second.wItemType);
		BYTE SocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

		if (lpItemInfo->ItemKindA == ITEM_KIND_A_EVENT_INVENTORY_ITEM)
		{
			ItemCreateEx(lpObj->m_Index, 226, 0, 0, iItemCode, Iter->second.wItemLevel, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, SocketOption, 0, NULL);
		}

		else if (lpItemInfo->ItemKindA == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			ItemCreateEx(lpObj->m_Index, 224, 0, 0, iItemCode, Iter->second.wItemLevel, Iter->second.wItemDurability, 0, 0, 0, lpObj->m_Index, 0, 0, 0, SocketOption, 0, NULL);
		}

		else if (g_AbilityCard.IsCardItem(iItemCode) == true)	// 140315039: card storage, the Durability is the card count
		{
			SocketOption[3] = LOBYTE(Iter->second.wItemDurability);
			SocketOption[4] = HIBYTE(Iter->second.wItemDurability);

			ItemCreateEx(lpObj->m_Index, ITEMCREATE_ABILITY_CARD, 0, 0, iItemCode, Iter->second.wItemLevel, 0, 0, 0, 0, -1, 0, 0, 0, SocketOption, 0, NULL);
		}

		else
		{
			int Option1 = Iter->second.btItemSkill;
			int Option2 = Iter->second.btItemLuck;
			BYTE NewOption = 0;
			BYTE SetOption = Iter->second.btItemSetOption;
			BYTE MainAttribute = 0;
			BYTE OptSlot[MAX_ITEM_EXTOPTION] = { 0xFF, 0xFF, 0xFF };
			int iSocketCount = max(1, min(Iter->second.btItemSocketCount, MAX_SOCKET_OPTION));
			BYTE btElement = (Iter->second.btItemAttribute == 0xFF) ? (rand() % 5 + 1) : Iter->second.btItemAttribute;

			if (g_SocketOptionSystem.IsEnableSocketItem(iItemCode) == true)	// 140315168
			{
				memset(SocketOption, 0xFE, iSocketCount);
				MainAttribute = 0xFF;

				if (g_SocketOptionSystem.GetSlotCount(iItemCode) < MAX_SOCKET_OPTION)	// socket necklaces
				{
					NewOption = g_ItemDropControl.MakeBagExcOption(Iter->second.iItemExc, MAX_CASHSHOP_EXC, iItemCode, Option1, Option2, SocketOption);
				}
			}

			else if (g_PentagramSystem.IsKindPentagram(iItemCode) == true)	// 140315220 (1405BC520)
			{
				memset(SocketOption, 0xFE, iSocketCount);
				MainAttribute = btElement | 0x10;

				if (lpItemInfo->MasteryPentagram == true)	// 1405BC590: option slots, the first in the set option byte
				{
					int iMaxSlot = min(Iter->second.btItemOptSlotInfo[1], 4);

					if (iMaxSlot < Iter->second.btItemOptSlotInfo[0])
					{
						iMaxSlot = Iter->second.btItemOptSlotInfo[0];
					}

					int iSlotCount = (iMaxSlot != 0) ? rand() % (iMaxSlot + 1) : 0;

					for (int i = 0; i < iSlotCount; i++)
					{
						if (i == 0)
						{
							SetOption = 0xFE;
						}
						else if (i - 1 < MAX_ITEM_EXTOPTION)
						{
							OptSlot[i - 1] = 0xFE;
						}
					}
				}
			}

			else if (g_PentagramSystem.IsErrtel(iItemCode) == true)	// 1403152EC (1405BC610): errtels of the SocketCount slots and the Rank
			{
				int iRank = (Iter->second.btItemRank >= 1 && Iter->second.btItemRank <= 5) ? Iter->second.btItemRank : 1;
				int iSlotCount = (Iter->second.btItemSocketCount >= 1 && Iter->second.btItemSocketCount <= MAX_SOCKET_OPTION) ? Iter->second.btItemSocketCount : 1;

				memset(SocketOption, 0xFE, iSlotCount);
				g_PentagramMixSystem.MakeJewelOption(iItemCode, btElement, Iter->second.wItemLevel, SocketOption, MainAttribute, iRank);
			}

			else if (g_PentagramSystem.IsMithril(iItemCode) == true)	// 14031539D (1405BC740)
			{
				MainAttribute = btElement | 0x10;
			}

			else if (g_WingCoreSystem.IsWingCoreItem(iItemCode) == true)	// 140315441
			{
				g_WingCoreSystem.MakeScriptCoreOptions(iItemCode, Iter->second.iItemExc, MAX_CASHSHOP_EXC, OptSlot);
			}

			// earrings, 4th wings, guardians, artifacts, legendary weapons and core wings (14031507D..1403153E4), else the excellent options
			else if (g_ItemDropControl.MakeBagSpecialOption(Iter->second.iItemExc, MAX_CASHSHOP_EXC, iItemCode, SocketOption, OptSlot, &MainAttribute) == false)
			{
				NewOption = g_ItemDropControl.MakeBagExcOption(Iter->second.iItemExc, MAX_CASHSHOP_EXC, iItemCode, Option1, Option2, SocketOption);	// 1404E1890
			}

			// Local addition: ExcellentOptions.xml has no option for the Fenrir (KindA 5), so Exc is the CItem::GetFenrirType bit:
			// 0 black, 1 blue, 2 gold (as the client IBSProduct.txt sells the black and the blue one)
			if (iItemCode == ITEMGET(13,37) && Iter->second.iItemExc[0] >= 0 && Iter->second.iItemExc[0] <= 2)
			{
				NewOption = 1 << Iter->second.iItemExc[0];
			}

			for (int i = 0; i < MAX_CASHSHOP_SOCKET; i++)	// 140315200: SocketInfo replaces the sockets when any is set
			{
				if (Iter->second.btItemSocketInfo[i] != 0xFF)
				{
					memcpy(SocketOption, Iter->second.btItemSocketInfo, sizeof(SocketOption));
					break;
				}
			}

			ItemCreateEx(lpObj->m_Index, 235, 0, 0, iItemCode, Iter->second.wItemLevel, Iter->second.wItemDurability, Option1, Option2, Iter->second.btItemOption,
				lpObj->m_Index, NewOption, SetOption, 0, SocketOption, MainAttribute, OptSlot);
		}
	}

	GDReqInGameShopItemDelete(lpObj->m_Index, UniqueCode, AuthCode);

	pMsg.result = CS_USE_ITEM_SUCCESS;
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

	g_Log.Add("[ItemShop] [%s][%s] Using Item Success: (%d/%d) (ID:%d/%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, Iter->second.wItemGroup, Iter->second.wItemType, UniqueCode, AuthCode);
	ITEMSHOP_LOG->Output("[ItemShop] [%s][%s] Using Item Success: (%d/%d) (ID:%d/%d) (Code:%d) (Auth:%d)", lpObj->AccountID, lpObj->Name, ID2, ID3, Iter->second.wItemGroup, Iter->second.wItemType, UniqueCode, AuthCode);

	if (Iter->second.btItemType == 4)
	{
		GSProtocol.GCJoinBillCheckSend(lpObj->AccountID, lpObj->m_Index);
	}
}

void CItemShop::CGCashItemBuy(LPOBJ lpObj, PMSG_REQ_INGAMESHOP_ITEMBUY *lpMsg)
{
	std::vector<ITEMSHOP_ITEMLIST>::iterator Iter;
	std::map<int, ITEMSHOP_ITEMINFO>::iterator Iter2;
	PMSG_ANS_INGAMESHOP_ITEMBUY pMsg = {0};

	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x03, sizeof(pMsg));

	if ( this->bCashItemListReload == TRUE )
		return;

	if (this->bIsCashShop == FALSE)
		return;

	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return;
	}

	if ( lpObj->Connected !=PLAYER_PLAYING && lpObj->Type != OBJ_USER )
		return;

	Iter = this->FindItemInList(lpMsg->ItemIndex, lpMsg->ItemOpt, lpMsg->Category);

	if(Iter == this->VecItemList.end())
	{
		pMsg.Result = 6;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.AddC(TColor::Red,  "[ItemShop] WARNING: Trying to buy undefined Item (INDEX:%d CATEGORY:%d BUYOPTION:%d)", lpMsg->ItemIndex, lpMsg->Category, lpMsg->ItemOpt);
		return;
	}

	if(Iter->wPackageID == 0)
	{
		Iter2 = this->MapItemInfo.find(Iter->wItemInfoID); //chnaged Iter->wItemInfoGUID to Iter->wItemInfoID
		if(Iter2 == this->MapItemInfo.end())
		{
			pMsg.Result = 6;
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.AddC(TColor::Red,  "[ItemShop] WARNING: Trying to buy undefined Item (ItemInfo) (INDEX:%d CATEGORY:%d BUYOPTION:%d)", lpMsg->ItemIndex, lpMsg->Category, lpMsg->ItemOpt);
			return;
		}
	}

	if(Iter->btEnableForSale == FALSE)
	{
		pMsg.Result = 6;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed - Item (%d/%d) is not for sale", lpObj->AccountID, lpObj->Name, lpMsg->ItemIndex, Iter->wItemSubIndex);
		return;
	}

	if(this->CheckBuyCondition(lpObj, lpMsg->ItemID) == false)
	{
		pMsg.Result = 6;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed - Item (%d/%d): User does not meet all requirements", lpObj->AccountID, lpObj->Name, lpMsg->ItemIndex, Iter->wItemSubIndex);
		return;
	}

	int UserCoin;

	switch ( Iter->btCoinType )
	{
		case 0:
			UserCoin = lpObj->m_PlayerData->m_WCoinC;
			break;
		case 1:
			UserCoin = lpObj->m_PlayerData->m_WCoinP;
			break;
		case 2:
			UserCoin = lpObj->m_PlayerData->m_GoblinPoint;
			break;
		default:
			g_Log.AddC(TColor::Red,  "[ItemShop] ERROR: Unknown Coin Type:%d for Item (%d)(%d)", Iter->btCoinType, lpMsg->ItemIndex, Iter->wItemSubIndex);
			UserCoin = 0;
			break;
	}
	
	if(UserCoin < Iter->wPrice)
	{
		pMsg.Result = 1;
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed - Item (%d/%d): not enough money to purchase (need:%d/have:%d)", lpObj->AccountID, lpObj->Name, lpMsg->ItemIndex, Iter->wItemSubIndex, Iter->wPrice, UserCoin);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	// Plugins\LuaAPI onCashShopPackageBuy / onCashShopItemBuy (dump CGCashItemBuy -> 140318550 / 1403187B0): non-zero is the result code
	int iLuaResult = Iter->wPackageID > 0 ? LuaPlugin_OnCashShopPackageBuy(lpObj->m_Index, &(*Iter)) : LuaPlugin_OnCashShopItemBuy(lpObj->m_Index, &(*Iter), &Iter2->second);

	if (iLuaResult != 0)
	{
		pMsg.Result = iLuaResult;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	// castle tax (CashShopGPTax share of the price), paid with the Goblin Points of the item by FinishPendingPurchase
	int iCastleTax = (int)(Iter->wPrice / 100) * g_ConfigRead.data.cmd.iCashShopGPTax;

	if(Iter->wPackageID > 0)
	{
		if(Iter->btRandomItemPackage == TRUE)
		{
			int GUID = -1, ID = -1;
			bool bResult = this->GetRandomItemFromPackage(Iter->wPackageID, GUID, ID);

			if(GUID == -1 || ID == -1)
			{
				pMsg.Result = 6;
				IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
				g_Log.AddC(TColor::Blue, "[ItemShop] ERROR: [PackageID:%d] Cannot get RandomItem (GUID == -1 || ID == -1)",Iter->wPackageID);
				return;
			}

			this->AddPendingPurchase(lpObj, false, GUID, ID, Iter->ItemGoblinPoint, iCastleTax);
			GDReqInGameShopItemBuy(lpObj->m_Index, 673, GUID, ID,
				Iter->wPrice, Iter->btCoinType);
		}

		else
		{

			std::vector<ITEMSHOP_PACKAGELIST>::iterator It;
			BYTE cBUFF[65535];
			ISHOP_ITEM_BUY_PACKAGE * pMsg = (ISHOP_ITEM_BUY_PACKAGE *)(cBUFF);
			ISHOP_ITEM_PACKAGE * pItem;

			memset(cBUFF, 0, sizeof(ISHOP_ITEM_BUY_PACKAGE));
			pMsg->Count = 0;

			for( It = this->VecPackageList.begin() ; It != this->VecPackageList.end() ; It++ )
			{
				if(It->PackageID == Iter->wPackageID)
				{
					pItem = (ISHOP_ITEM_PACKAGE *)(cBUFF + sizeof(ISHOP_ITEM_BUY_PACKAGE) + (pMsg->Count * sizeof(ISHOP_ITEM_PACKAGE)));

					memset(pItem, 0, sizeof(ISHOP_ITEM_PACKAGE));
					pItem->ID1 = 673;
					pItem->ID2 = It->wItemInfoGUID;
					pItem->ID3 = It->wItemInfoID;

					pMsg->Count++;
				}
			}
		
			WORD PacketSize = sizeof(ISHOP_ITEM_BUY_PACKAGE) + (pMsg->Count * sizeof(ISHOP_ITEM_PACKAGE));

			pMsg->CoinType = Iter->btCoinType;
			pMsg->Price = Iter->wPrice;

			pMsg->aIndex = lpObj->m_Index;
			memcpy(pMsg->AccountID, lpObj->AccountID, 11);

			pMsg->h.c = 0xC2;
			pMsg->h.headcode = 0xD8;
			pMsg->h.subcode = 0x01;
			pMsg->h.sizeH = HIBYTE(PacketSize);
			pMsg->h.sizeL = LOBYTE(PacketSize);

			pItem = (ISHOP_ITEM_PACKAGE *)(cBUFF + sizeof(ISHOP_ITEM_BUY_PACKAGE));
			this->AddPendingPurchase(lpObj, false, pMsg->Count > 0 ? pItem->ID2 : 0, pMsg->Count > 0 ? pItem->ID3 : 0, Iter->ItemGoblinPoint, iCastleTax);
			wsDataCli.DataSend((PCHAR)&cBUFF, PacketSize);

			g_Log.Add("[ItemShop] (%s)(%s) Purchase Request: [Package ID: %d] [Items: %d]", lpObj->AccountID, lpObj->Name, Iter->wPackageID, pMsg->Count);
			ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Request: [Package ID: %d] [Items: %d]", lpObj->AccountID, lpObj->Name, Iter->wPackageID, pMsg->Count);
		}
	}

	else
	{
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Request: (GUID:%d) (ID:%d) (Price:%d) (CoinType:%d)", lpObj->AccountID, lpObj->Name, Iter->wItemInfoGUID, Iter->wItemInfoID, Iter->wPrice, Iter->btCoinType);
		ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Request: (GUID:%d) (ID:%d) (Price:%d) (CoinType:%d)", lpObj->AccountID, lpObj->Name, Iter->wItemInfoGUID, Iter->wItemInfoID, Iter->wPrice, Iter->btCoinType);
	
		this->AddPendingPurchase(lpObj, false, Iter->wItemInfoGUID, Iter->wItemInfoID, Iter->ItemGoblinPoint, iCastleTax);
		GDReqInGameShopItemBuy(lpObj->m_Index, 673, Iter->wItemInfoGUID, Iter->wItemInfoID,
			Iter->wPrice, Iter->btCoinType, Iter2->second.szDescription);	// dump 140315E5E: ItemInfo Description
	}

	// dump 140315E91 gives the Goblin Points and the castle tax here, before the DataServer checks the balance: requests sent
	// before its answer were all rewarded. Local correction: FinishPendingPurchase gives them with the success answer
}

void CItemShop::AddCoin(LPOBJ lpObj, char EventType)
{
	if ( !this->IsCoinAdder )
	{
		return;
	}	
	
	int Coin = 0;

	switch ( EventType )
	{
		case 0:
			Coin = this->CoinAddBC;
			break;
		case 1:
			Coin = this->CoinAddDS;
			break;
		case 2:
			Coin = this->CoinAddCC;
			break;
		case 4:
			Coin = this->CoinAddCW;
			break;
		case 5:
			Coin = this->CoinAddNM;
			break;
		case 6:
			Coin = this->CoinAddIT;
			break;
		case 8:
			Coin = this->CoinAddDG;
			break;
		case 9:
			Coin = this->CoinAddIF;
			break;
	}

	GDReqInGameShopPointAdd(lpObj->m_Index, this->CoinAdderType, Coin);
	g_Log.Add("[ItemShop] (%s)(%s) Add Coin: (Type:%d) (Amount:%d) (Event:%d)", lpObj->AccountID, lpObj->Name, this->CoinAdderType, Coin, EventType);
}

void CItemShop::CGCashItemGift(LPOBJ lpObj, PMSG_REQ_CASHITEM_GIFT *lpMsg)
{
	std::vector<ITEMSHOP_ITEMLIST>::iterator Iter;
	std::map<int, ITEMSHOP_ITEMINFO>::iterator Iter2;
	PMSG_ANS_INGAMESHOP_ITEMGIFT pMsg = {0};

	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x04, sizeof(pMsg));

	if ( this->bCashItemListReload == TRUE )
		return;

	if (this->bIsCashShop == FALSE)
		return;

	if (this->bIsGiftSystem == FALSE)
	{
		pMsg.Result = 7;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if ( !gObjIsAccontConnect(lpObj->m_Index, lpObj->AccountID))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", lpObj->AccountID, lpObj->m_Index);
		return;
	}

	if ( lpObj->Connected !=PLAYER_PLAYING && lpObj->Type != OBJ_USER )
		return;

	lpMsg->szName[MAX_ACCOUNT_LEN] = 0;

	Iter = this->FindItemInList(lpMsg->ItemIndex, lpMsg->ItemOpt, lpMsg->Category);

	if(Iter == this->VecItemList.end()) 
	{
		pMsg.Result = 7;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.AddC(TColor::Red,  "[ItemShop] WARNING: Trying to gift undefined Item (INDEX:%d CATEGORY:%d BUYOPTION:%d)", lpMsg->ItemIndex, lpMsg->Category, lpMsg->ItemOpt);
		return;
	}

	if(Iter->wPackageID == 0)
	{
		Iter2 = this->MapItemInfo.find(Iter->wItemInfoID);

		if(Iter2 == this->MapItemInfo.end())
		{
			pMsg.Result = 7;
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.AddC(TColor::Red,  "[ItemShop] WARNING: Trying to gift undefined Item (ItemInfo) (INDEX:%d CATEGORY:%d BUYOPTION:%d)", lpMsg->ItemIndex, lpMsg->Category, lpMsg->ItemOpt);
			return;
		}
	}

	if(Iter->btEnableForGift == FALSE)
	{
		pMsg.Result = 7;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed (Gift) - Item (%d/%d) cannot be sent as gift", lpObj->AccountID, lpObj->Name, lpMsg->ItemIndex, Iter->wItemSubIndex);
		return;
	}

	double UserCoin;

	switch ( Iter->btCoinType )
	{
		case 0:
			UserCoin = lpObj->m_PlayerData->m_WCoinC;
			break;
		case 1:
			UserCoin = lpObj->m_PlayerData->m_WCoinP;
			break;
		case 2:
			UserCoin = lpObj->m_PlayerData->m_GoblinPoint;
			break;
		default:
			g_Log.AddC(TColor::Red,  "[ItemShop] ERROR: Unknown Coin Type:%d for Item (%d)(%d)", Iter->btCoinType, lpMsg->ItemIndex, Iter->wItemSubIndex);
			UserCoin = 0.0;
			break;
	}
	
	if(UserCoin < Iter->wPrice)
	{
		pMsg.Result = 1;
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed (Gift) - Item (%d/%d): not enough money to purchase (need:%d/have:%d)", lpObj->AccountID, lpObj->Name, lpMsg->ItemIndex, Iter->wItemSubIndex, Iter->wPrice, UserCoin);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	// Plugins\LuaAPI onCashShopPackageGift / onCashShopItemGift (dump CGCashItemGift -> 1403189F0 / 140318C30): non-zero is the result code
	char szGiftTarget[MAX_ACCOUNT_LEN + 1] = { 0 };
	char szGiftText[sizeof(lpMsg->szText) + 1] = { 0 };
	memcpy(szGiftTarget, lpMsg->szName, MAX_ACCOUNT_LEN);
	memcpy(szGiftText, lpMsg->szText, sizeof(lpMsg->szText));

	int iLuaResult = Iter->wPackageID > 0 ? LuaPlugin_OnCashShopPackageGift(lpObj->m_Index, &(*Iter), szGiftTarget, szGiftText) :
		LuaPlugin_OnCashShopItemGift(lpObj->m_Index, &(*Iter), &Iter2->second, szGiftTarget, szGiftText);

	if (iLuaResult != 0)
	{
		pMsg.Result = iLuaResult;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if(Iter->wPackageID > 0)
	{
		if(Iter->btRandomItemPackage == TRUE)
		{
			int GUID = -1, ID = -1;
			bool bResult = this->GetRandomItemFromPackage(Iter->wPackageID, GUID, ID);

			if(GUID == -1 || ID == -1)
			{
				pMsg.Result = 7;
				IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
				g_Log.AddC(TColor::Blue, "[ItemShop] ERROR: [PackageID:%d] Cannot get RandomItem (GUID == -1 || ID == -1)",Iter->wPackageID);
				return;
			}

			this->AddPendingPurchase(lpObj, true, GUID, ID, Iter->ItemGoblinPoint, 0);
			GDReqInGameShopItemGift(lpObj->m_Index, 673, GUID, ID,
				Iter->wPrice, Iter->btCoinType, lpMsg->szName, lpMsg->szText);
		}

		else
		{

			std::vector<ITEMSHOP_PACKAGELIST>::iterator It;
			BYTE cBUFF[65535];
			ISHOP_ITEM_GIFT_PACKAGE * pMsg = (ISHOP_ITEM_GIFT_PACKAGE *)(cBUFF);
			ISHOP_ITEM_PACKAGE * pItem;

			memset(cBUFF, 0, sizeof(ISHOP_ITEM_GIFT_PACKAGE));
			pMsg->Count = 0;

			for( It = this->VecPackageList.begin() ; It != this->VecPackageList.end() ; It++ )
			{
				if(It->PackageID == Iter->wPackageID)
				{
					pItem = (ISHOP_ITEM_PACKAGE *)(cBUFF + sizeof(ISHOP_ITEM_GIFT_PACKAGE) + (pMsg->Count * sizeof(ISHOP_ITEM_PACKAGE)));

					memset(pItem, 0, sizeof(ISHOP_ITEM_PACKAGE));
					pItem->ID1 = 673;
					pItem->ID2 = It->wItemInfoGUID;
					pItem->ID3 = It->wItemInfoID;

					pMsg->Count++;
				}
			}
		
			WORD PacketSize = sizeof(ISHOP_ITEM_GIFT_PACKAGE) + (pMsg->Count * sizeof(ISHOP_ITEM_PACKAGE));

			pMsg->CoinType = Iter->btCoinType;
			pMsg->Price = Iter->wPrice;

			pMsg->aIndex = lpObj->m_Index;
			memcpy(pMsg->AccountID, lpObj->AccountID, 11);
			memcpy(pMsg->Name, lpObj->Name, 11);
			memcpy(pMsg->TargetName, lpMsg->szName, 11);
			memcpy(pMsg->Message, lpMsg->szText, sizeof(pMsg->Message) - 1);	// S22: 41 bytes

			pMsg->h.c = 0xC2;
			pMsg->h.headcode = 0xD8;
			pMsg->h.subcode = 0x02;
			pMsg->h.sizeH = HIBYTE(PacketSize);
			pMsg->h.sizeL = LOBYTE(PacketSize);

			pItem = (ISHOP_ITEM_PACKAGE *)(cBUFF + sizeof(ISHOP_ITEM_GIFT_PACKAGE));
			this->AddPendingPurchase(lpObj, true, pMsg->Count > 0 ? pItem->ID2 : 0, pMsg->Count > 0 ? pItem->ID3 : 0, Iter->ItemGoblinPoint, 0);
			wsDataCli.DataSend((PCHAR)&cBUFF, PacketSize);

			g_Log.Add("[ItemShop] (%s)(%s) Purchase Request (Gift): [Package ID: %d] [Items: %d] [Target:%s]", lpObj->AccountID, lpObj->Name, Iter->wPackageID, pMsg->Count, lpMsg->szName);
			ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Request (Gift): [Package ID: %d] [Items: %d] [Target:%s]", lpObj->AccountID, lpObj->Name, Iter->wPackageID, pMsg->Count, lpMsg->szName);
		}
	}

	else
	{
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Request (Gift): (GUID:%d) (ID:%d) (Price:%d) (CoinType:%d) (Target:%s)", lpObj->AccountID, lpObj->Name, Iter->wItemInfoGUID, Iter->wItemInfoID, Iter->wPrice, Iter->btCoinType, lpMsg->szName);
		ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Request (Gift): (GUID:%d) (ID:%d) (Price:%d) (CoinType:%d) (Target:%s)", lpObj->AccountID, lpObj->Name, Iter->wItemInfoGUID, Iter->wItemInfoID, Iter->wPrice, Iter->btCoinType, lpMsg->szName);
	

		this->AddPendingPurchase(lpObj, true, Iter->wItemInfoGUID, Iter->wItemInfoID, Iter->ItemGoblinPoint, 0);
		GDReqInGameShopItemGift(lpObj->m_Index, 673, Iter->wItemInfoGUID, Iter->wItemInfoID,
			Iter->wPrice, Iter->btCoinType, lpMsg->szName, lpMsg->szText);
	}

	// dump 140316B45 gives the Goblin Points here (no CashShopGPTax for the gifts); see the end of CGCashItemBuy
}

// Local correction: remembers a request until its answer. Call it before sending the request, for every D5 / D6 / D8 request
// (the Lua purchases too, without reward): a failed answer has no item IDs and is matched by order only
void CItemShop::AddPendingPurchase(LPOBJ lpObj, bool bGift, int iID2, int iID3, int iGoblinPoint, int iCastleTax)
{
	ITEMSHOP_PENDING_PURCHASE Pending = {0};

	memcpy(Pending.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	Pending.bGift = bGift;
	Pending.iID2 = iID2;
	Pending.iID3 = iID3;
	Pending.iGoblinPoint = iGoblinPoint;
	Pending.iCastleTax = iCastleTax;
	Pending.ullTick = GetTickCount64();

	EnterCriticalSection(&this->critPendingPurchase);

	// oldest first
	while (this->VecPendingPurchase.empty() == false && Pending.ullTick - this->VecPendingPurchase.front().ullTick > CASHSHOP_PENDING_TIMEOUT)
	{
		this->VecPendingPurchase.erase(this->VecPendingPurchase.begin());
	}

	this->VecPendingPurchase.push_back(Pending);

	LeaveCriticalSection(&this->critPendingPurchase);
}

// Local correction: answer of the DataServer (one queue there, so the answers of an account keep the request order). A success
// gives the reward of its request once, also when the user has left in the meantime; a failure gives nothing
void CItemShop::FinishPendingPurchase(int aIndex, const char * szAccountID, bool bGift, int iID2, int iID3, int iResult)
{
	ITEMSHOP_PENDING_PURCHASE Pending = {0};
	bool bFound = false;

	EnterCriticalSection(&this->critPendingPurchase);

	for (std::vector<ITEMSHOP_PENDING_PURCHASE>::iterator It = this->VecPendingPurchase.begin(); It != this->VecPendingPurchase.end(); ++It)
	{
		if (It->bGift != bGift || strncmp(It->szAccountID, szAccountID, MAX_ACCOUNT_LEN) != 0)
		{
			continue;
		}

		if (iResult == 1 && (It->iID2 != iID2 || It->iID3 != iID3))
		{
			continue;
		}

		Pending = *It;
		bFound = true;
		this->VecPendingPurchase.erase(It);
		break;
	}

	LeaveCriticalSection(&this->critPendingPurchase);

	if (bFound == false || iResult != 1)
	{
		return;
	}

	if (Pending.iGoblinPoint > 0)
	{
		if (gObjIsAccontConnect(aIndex, Pending.szAccountID))
		{
			cManager.CoinAdd(aIndex, 1, Pending.iGoblinPoint, "CItemShop::FinishPendingPurchase", 0);
		}
		else
		{
			GDReqInGameShopPointAddByAccount(Pending.szAccountID, 1, (float)Pending.iGoblinPoint, "CItemShop::FinishPendingPurchase");
		}
	}

	if (Pending.iCastleTax > 0 && g_CastleSiegeSync.GetCastleOwnerMasterAccount()[0] != 0)	// the dump does not check the name
	{
		cManager.CoinAddByName(g_CastleSiegeSync.GetCastleOwnerMasterAccount(), 1, Pending.iCastleTax, "CItemShop::FinishPendingPurchase");
	}
}

void CItemShop::GCCashItemBuy(LPOBJ lpObj, int ID1, int ID2, int ID3, int Result)
{
	PMSG_ANS_INGAMESHOP_ITEMBUY pMsg = {0};
	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x03, sizeof(pMsg));

	std::map<int, ITEMSHOP_ITEMINFO>::iterator Iter = this->MapItemInfo.find(ID3);

	if(Result == 3 || Iter == this->MapItemInfo.end() )
	{
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed (%d) - Item does not found in CashItemList (ItemInfo) (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Failed (%d) - Item does not found in CashItemList (ItemInfo) (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		pMsg.Result = 2;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}

	else if(Result == 2)
	{
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed (%d) -  Not enough money (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Failed (%d) - Not enough money (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		pMsg.Result = 1;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}

	else if(Result == 1)
	{
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Success (%d) (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Success (%d) (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		
		pMsg.Result = 0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		PMSG_REQ_INGAMESHOP_INVENTORY pList = {0};
		pList.InventoryType = 0x53;
		pList.PageIndex = 1;

		this->CGCashPoint(lpObj);
		this->CGCashInventoryItemCount(lpObj, &pList);
	}
}

void CItemShop::GCCashItemGift(LPOBJ lpObj, int ID1, int ID2, int ID3, int Result)
{
	PMSG_ANS_INGAMESHOP_ITEMGIFT pMsg = {0};
	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x04, sizeof(pMsg));

	if(Result == 3)
	{
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed (Gift) (%d) - Item does not found in CashItemList (ItemInfo) (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Failed (Gift) (%d) - Item does not found in CashItemList (ItemInfo) (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		pMsg.Result = 3;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}

	else if(Result == 2)
	{
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Failed (Gift) (%d) -  Not enough money (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Failed (Gift) (%d) - Not enough money (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		pMsg.Result = 1;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}

	else if(Result == 1)
	{
		g_Log.Add("[ItemShop] (%s)(%s) Purchase Success (Gift) (%d) (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		ITEMSHOP_LOG->Output("[ItemShop] (%s)(%s) Purchase Success (Gift) (%d) (GUID:%d)(ID:%d)", lpObj->AccountID, lpObj->Name, Result, ID2, ID3);
		
		pMsg.Result = 0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		this->CGCashPoint(lpObj);
	}
}

void CItemShop::GCShopVersion(LPOBJ lpObj)
{
	PMSG_SHOP_VERSION pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x0C, sizeof(pMsg));
	pMsg.ver.Ver1 = this->ItemVer1;
	pMsg.ver.Ver2 = this->ItemVer2;
	pMsg.ver.Ver3 = this->ItemVer3;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x15, sizeof(pMsg));
	pMsg.ver.Ver1 = this->BannerVer1;
	pMsg.ver.Ver2 = this->BannerVer2;
	pMsg.ver.Ver3 = this->BannerVer3;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

BOOL IsCashItem(int iItemCode)
{
	switch (iItemCode)
	{
	case ITEMGET(13, 43): return TRUE;
	case ITEMGET(13, 44): return TRUE;
	case ITEMGET(13, 45): return TRUE;

	case ITEMGET(13, 46): return TRUE;
	case ITEMGET(13, 47): return TRUE;
	case ITEMGET(13, 48): return TRUE;

	case ITEMGET(14, 53): return TRUE;
	case ITEMGET(14, 54): return TRUE;

	case ITEMGET(14, 58): return TRUE;
	case ITEMGET(14, 59): return TRUE;
	case ITEMGET(14, 60): return TRUE;
	case ITEMGET(14, 61): return TRUE;
	case ITEMGET(14, 62): return TRUE;

	case ITEMGET(13, 54):
	case ITEMGET(13, 55):
	case ITEMGET(13, 56):
	case ITEMGET(13, 57):
	case ITEMGET(13, 58):
	case ITEMGET(13, 59): //Seal of Mobility
	case ITEMGET(13, 60): //Indulgence
	case ITEMGET(13, 61): //Illusion Temple Ticket

	case ITEMGET(14, 70):
	case ITEMGET(14, 71):

	case ITEMGET(14, 72):
	case ITEMGET(14, 73):
	case ITEMGET(14, 74):
	case ITEMGET(14, 75):
	case ITEMGET(14, 76):
	case ITEMGET(14, 77):
	case ITEMGET(14, 78):
	case ITEMGET(14, 79):
	case ITEMGET(14, 80):
	case ITEMGET(14, 81):
	case ITEMGET(14, 82):
	case ITEMGET(14, 83):

	case ITEMGET(14, 94): //Medium Elite Potion
		return TRUE;
	case ITEMGET(13, 93): //Seal of Master Ascension
	case ITEMGET(13, 94): //Seal of Master Wealth

		//Season3 add-on
	case ITEMGET(13, 62): //Seal of Healing
	case ITEMGET(13, 63): //Seal of Divinity
	case ITEMGET(14, 97): //Scroll of Battle
	case ITEMGET(14, 98): //Scroll of Strenghthener
		return TRUE;
	}
	return FALSE;
}

BOOL IsPremiumItem(int iItemCode) //00631460
{
	switch (iItemCode)
	{
	case ITEMGET(14,54): // Chaos Card
	case ITEMGET(13,64): // Demon
	case ITEMGET(13,65): // Spirit of Guardian
	case ITEMGET(14,96): // Talisman of Chaos Assembly
	case ITEMGET(13,76): // Panda Ring
	case ITEMGET(13,77): // Panda Ring
	case ITEMGET(13,78): // Panda Ring
	case ITEMGET(13,80): // Panda Pet
	case ITEMGET(13,106): // Pet Unicorn
	case ITEMGET(13,122): // Skeleton Transformation Ring
	case ITEMGET(13,123): // Pet Skeleton
		return TRUE;
	}
	return FALSE;
}

bool CItemShop::CheckBuyCondition(LPOBJ lpObj, int ItemCode)
{
	if(ItemCode == ITEMGET(14,91) && (lpObj->EnableCharacterCreate & 4) == 4)
		return false;

	if(ItemCode == ITEMGET(14,169) && (lpObj->EnableCharacterCreate & 8) == 8)
		return false;

	if(ItemCode == ITEMGET(14,162) && lpObj->m_PlayerData->m_InventoryExpansion == 2)
		return false;

	if(ItemCode == ITEMGET(14,163) && lpObj->m_PlayerData->m_WarehouseExpansion == 1)
		return false;

	if((ItemCode == ITEMGET(13,93) || ItemCode == ITEMGET(13,94) || ItemCode == ITEMGET(13,181)
		|| ItemCode == ITEMGET(14,225) || ItemCode == ITEMGET(14,226) || ItemCode == ITEMGET(14,227)
		|| ItemCode == ITEMGET(14,228) || ItemCode == ITEMGET(14,229) || ItemCode == ITEMGET(14,230)
		|| ItemCode == ITEMGET(14,231) || ItemCode == ITEMGET(14,232) || ItemCode == ITEMGET(14,235))
		&& lpObj->m_PlayerData->ChangeUP < 2)
		return false;

	return true;
}

bool CItemShop::GetRandomItemFromPackage(int PackageID, int & GUID, int & ID)
{
	std::map<int, ITEMSHOP_PACKAGELIST> m_items;

	for(std::vector<ITEMSHOP_PACKAGELIST>::iterator It = this->VecPackageList.begin(); It != this->VecPackageList.end(); It++)
	{
		if(It->PackageID == PackageID)
		{
			m_items.insert(std::pair<int, ITEMSHOP_PACKAGELIST>(It->ItemSeqNum, *It));
		}
	}

	int count = m_items.size();

	if(count == 0)
	{
		return false;
	}

	int item = rand()%count;

	GUID = m_items[item].wItemInfoGUID;
	ID = m_items[item].wItemInfoID;

	return true;
}

// the client does not send iSubIndex (see PMSG_REQ_INGAMESHOP_ITEMBUY): the package number, price number and category identify the row
std::vector<ITEMSHOP_ITEMLIST>::iterator CItemShop::FindItemInList(int iIndex, int iOption, int iCategory)
{
	std::vector<ITEMSHOP_ITEMLIST>::iterator It;

	for(It = this->VecItemList.begin(); It != this->VecItemList.end(); It++)
	{
		if(It->wItemIndex == iIndex && It->wItemOptionSelect == iOption && It->ItemCategory == iCategory)
		{
			return It;
		}
	}

	return this->VecItemList.end();
}

void CItemShop::AddGPMonster(LPOBJ lpMonsterObj)
{
	int MaxHitUser = gObjMonsterTopHitDamageUser(lpMonsterObj);

	if(ObjectMaxRange(MaxHitUser) == false)	// dump 140318030
	{
		return;
	}

	LPOBJ lpObj = &gObj[MaxHitUser];

	if(lpMonsterObj->Type != OBJ_MONSTER ||
		lpObj->Type != OBJ_USER)
	{
		return;
	}

	for(std::vector<GP_PERMONSTER_DATA>::iterator It = this->VecGpMonster.begin(); It != this->VecGpMonster.end(); It++)
	{
		if(It->MonsterID == lpMonsterObj->Class && (It->MapNumber == lpMonsterObj->MapNumber || It->MapNumber == 0xFFFF))
		{
			if (It->Coins != 0)	// dump 14031810E: CoinMng CoinAdd with the reason text 502
			{
				cManager.CoinAdd(lpObj->m_Index, It->CoinType, It->Coins, "CItemShop::AddGPMonster", 502);
			}

			// dump 140318127: StatGain free points at StatGainProbability %, up to Common.ini [Custom] MaxMonStatGain points in
			// total (PlayerData +75260, kept only in memory by the port), text 773 in the MonStat color and FA:90
			int iMax = g_ConfigRead.data.common.MaxMonStatGain;

			if (It->StatGain > 0 && rand() % 100 <= It->StatGainProbability && lpObj->m_PlayerData->m_iMonsterStatGain < iMax)
			{
				int iGain = It->StatGain;

				if (lpObj->m_PlayerData->m_iMonsterStatGain + iGain > iMax)
				{
					iGain = iMax - lpObj->m_PlayerData->m_iMonsterStatGain;
				}

				lpObj->m_PlayerData->m_iMonsterStatGain += iGain;
				lpObj->m_PlayerData->LevelUpPoint += iGain;

				char szMsg[256] = { 0 };
				sprintf_s(szMsg, sizeof(szMsg), Lang.GetText(lpObj->m_iLangID, 773), iGain, lpObj->m_PlayerData->m_iMonsterStatGain, iMax);
				g_NoticeSystem.SendColorNotice(lpObj->m_Index, szMsg, g_ConfigRead.data.common.btMonStatRGB);
				GSProtocol.GCLevelUpPointSend(lpObj->m_Index, LEVELUP_STAT_STRENGTH);
			}

			return;
		}
	}
}



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

