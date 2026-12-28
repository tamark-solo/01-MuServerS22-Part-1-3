//////////////////////////////////////////////////////////////////////
// Shop.cpp
#include "stdafx.h"
#include "GameServer.h"
#include "TLog.h"
#include "GameMain.h"
#include "ItemSocketOptionSystem.h"
#include "configread.h"
#include "PentagramSystem.h"
#include "MuunSystem.h"
#include "GensSystem.h"
#include "protocol.h"
#include "Crywolf.h"
#include "winutil.h"
#include "VipSys.h"
#include "CastleSiegeSync.h"
#include "ItemOptionTypeMng.h"
#include "ItemDropControl.h"
#include "PentagramMixSystem.h"
#include "GMMng.h"
#include "MonsterSoul.h"
#include "DSProtocol.h"
#include "PeriodItemEx.h"
// GS-N 0.99.60T 0x004EF0A0
//	GS-N	1.00.18	JPN	0x00518EA0	-	Completed

CShop::CShop()
{
	this->Init();
}

CShop::~CShop()
{
	return;
}

void CShop::Init()
{
	memset(this->SendItemDataLen, 0, sizeof(this->SendItemDataLen));
	memset(this->ItemCount, 0, sizeof(this->ItemCount));
	memset(this->TabName, 0, sizeof(this->TabName));
	this->TabCount = 0;
	this->FixedPrice = 0;
	memset(this->ShopInventoryMap, 0, sizeof(this->ShopInventoryMap));

	for (int i = 0; i < MAX_SHOP_TAB; i++)
	{
		for (int n = 0; n < MAX_ITEM_IN_SHOP; n++)
		{
			this->m_item[i][n].Clear();
		}
	}
}

int CShop::GetItemCount()
{
	int iCount = 0;

	for (int i = 0; i < MAX_SHOP_TAB; i++)
	{
		iCount += this->ItemCount[i];
	}

	return iCount;
}

// dump CShop::InsertItem 140638880: Exc as the bag tokens (excellent options, or the options of the special items)
BOOL CShop::InsertItem(int tab, int type, int index, int level, int dur, int op1, int op2 , int op3, const int * lpExcTokens, int setop, int socketcount, int elemental, int serial)
{
	int itemp;
	int width;
	int height;
	int x;
	int y;
	int blank;

	blank = -1;
	itemp = type * MAX_SUBTYPE_ITEMS + index;
	
	if ( itemp < 0 )
	{
		g_Log.MsgBox("Error in creating item at shop %s %d Item: %d %d", __FILE__, __LINE__, type, index);
		return false;
	}

	LPITEM_ATTRIBUTE p = &ItemAttribute[itemp];

	if (!p)
	{
		g_Log.MsgBox("error-L2: %s %d", __FILE__, __LINE__);
		return FALSE;
	}

	// dump 140638970..1406389AA: from ItemKindA 11/12 only 0x1AEF (13,239) and 0x20EF (16,239) are allowed
	if (p->ItemKindA == 11 || p->ItemKindA == 12)
	{
		if (itemp != ITEMGET(13,239) && itemp != ITEMGET(16,239))
		{
			g_Log.MsgBox("Error - only Muun Energy Converter can be added from items with ItemKindA 11/12");
			return FALSE;
		}
	}
	
	ItemGetSize(itemp, width, height);

	if ( width < 0 || height < 0 )
	{
		// Error in getting item size in shop %s %d
		g_Log.MsgBox("Error in getting item size in shop %s %d", __FILE__, __LINE__);
		return FALSE;
	}

	for ( y=0;y<15;y++)
	{
		for ( x=0;x<8;x++)
		{
			if ( this->ShopInventoryMap[tab][x + y*8] == 0 )
			{
				blank = this->InentoryMapCheck(tab, x, y, width, height);

				if ( blank >= 0 )
				{
					goto skiploop;
				}
			}
		}
	}

	if ( blank < 0 )
	{
		g_Log.MsgBox("error-L2 : %s %d", __FILE__, __LINE__);
		return FALSE;
	}

skiploop:

	int newop = 0;
	CItem * lpItem = &this->m_item[tab][blank];

	lpItem->m_Level = level;

	if (g_SocketOptionSystem.IsEnableSocketItem(itemp) == true)
	{
		g_SocketOptionSystem.MakeSocketSlot(lpItem, socketcount);

		if (g_SocketOptionSystem.GetSlotCount(itemp) < MAX_SOCKET_OPTION)	// 1406BE1D0: the socket necklaces also take excellent options
		{
			newop = g_ItemDropControl.MakeBagExcOption(lpExcTokens, MAX_SHOP_EXC, itemp, op1, op2, lpItem->m_SocketOption);
		}
	}

	else if (g_PentagramSystem.IsKindPentagram(itemp) == true)
	{
		if (socketcount == 0)
		{
			// dump 140638880: the raw 1 (open) / 0 (closed) flags of 1405BE340 go into the shop item, without the 0xFE / 0xFF
			// conversion. Nothing on the way to the buyer converts them: GameProtocol::CGBuyRequestRecv 1405DCA90 copies the
			// shop item into the inventory (140676670) or sends its sockets to GDReqItemCreate 1403B7980 (destination 222), the
			// DataServer echoes them and ItemSerialCreateRecv 1403B80F0 case 222 / CItem::Convert 1406B3270 copy them. The
			// pentagram code reads a byte below 0xFE as the index of an inserted errtel, so the bought pentagram comes with all
			// 5 slots taken by errtels #1 (open) / #0 (closed) and its options / delete / trade code works on the owner's errtels.
			// Port deviation: the flags are converted to 0xFE (open) / 0xFF (closed) as LuaCreateItemBagItem 1400C39A0 does
			g_PentagramSystem.GetMakePentagramSlotCountNKind(this->m_item[tab][blank].m_SocketOption, ITEMGET(type, index));	// 1405BE340

			for (int i = 0; i < MAX_SOCKET_OPTION; i++)
			{
				this->m_item[tab][blank].m_SocketOption[i] = (this->m_item[tab][blank].m_SocketOption[i] == 1) ? 0xFE : 0xFF;
			}
		}

		else
		{
			BYTE Slot[5] = { 0, 0, 0, 0, 0 };

			for (int i = 0; i < socketcount; i++)
			{
				Slot[i] = 1;
			}

			g_PentagramSystem.MakePentagramSocketSlot(&this->m_item[tab][blank], Slot[0], Slot[1], Slot[2], Slot[3], Slot[4]);
		}

		this->m_item[tab][blank].m_BonusSocketOption = elemental;
	}

	else if (g_PentagramSystem.IsPentagramJewel(itemp) == true)	// errtels: rank 1, the option at the item level (1405C30B0)
	{
		memset(lpItem->m_SocketOption, 0xFF, MAX_SOCKET_OPTION);
		memset(lpItem->m_SocketOption, 0xFE, max(0, min(socketcount, MAX_SOCKET_OPTION)));
		lpItem->m_BonusSocketOption = elemental;
		g_PentagramMixSystem.MakeJewelOption(itemp, elemental, level, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 1);
	}

	else if (g_ItemDropControl.MakeBagSpecialOption(lpExcTokens, MAX_SHOP_EXC, itemp, lpItem->m_SocketOption, lpItem->m_ExtOption, &lpItem->m_BonusSocketOption) == false)
	{
		newop = g_ItemDropControl.MakeBagExcOption(lpExcTokens, MAX_SHOP_EXC, itemp, op1, op2, lpItem->m_SocketOption);	// 1404E1890
	}

	if ( dur == 0 )
	{
		dur = ItemGetDurability(ITEMGET(type, index), level, newop, setop);
	}

	lpItem->m_Durability = dur;

	this->m_item[tab][blank].Convert(itemp, op1, op2, op3, newop, setop, 0, this->m_item[tab][blank].m_SocketOption, this->m_item[tab][blank].m_BonusSocketOption, 0, CURRENT_DB_VERSION);
	this->m_item[tab][blank].Value();

	this->m_item[tab][blank].m_serial = serial;

	this->SendItemData[tab][this->SendItemDataLen[tab]] = blank;
	this->SendItemDataLen[tab]++;
	ItemByteConvert((LPBYTE)&this->SendItemData[tab][this->SendItemDataLen[tab]], this->m_item[tab][blank]);
	this->SendItemDataLen[tab] += MAX_ITEM_INFO;
	this->ItemCount[tab]++;

	return TRUE;
}

int CShop::InentoryMapCheck(int tab, int sx, int sy, int width, int height)
{
	int x;
	int y;
	int blank = 0;

	if ( (sx+width) > 8 )
		return -1;

	if ( (sy+height) > 15 )
		return -1;

	for(y=0;y<height;y++)
	{
		for(x=0;x<width;x++)
		{
			if ( this->ShopInventoryMap[tab][( sy + y) * 8 + (sx + x)] )
			{
				blank++;
				break;
			}
		}
	}

	if ( blank == 0 )
	{
		for(y=0;y<height;y++)
		{
			for(x=0;x<width;x++)
			{
				this->ShopInventoryMap[tab][( sy + y) * 8 + (sx + x)] = 1;
			}
		}

		return (sx + sy*8);
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_140639220: <Shop><Tab Name><Item>, the tabs with items in file order (a tab without items takes no
// place); an item that is not in ItemList.xml is skipped (1406BD300); Exc is read as the bag tokens ("1;3;5", -1, or the special item
// format); SocketCount of socket items / pentagrams / errtels and Elemental of pentagrams / errtels / mithril out of 1..5 become 1
// (logged), the socket count of the items of 3 slots is limited to 3 (1406BE200)
BOOL CShop::LoadShopItem(char* filename)
{
	this->Init();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file! (%s", filename, res.description());
		return FALSE;
	}

	this->FixedPrice = max(0, file.child("Shop").attribute("Price").as_int(0));

	int tab = 0;

	for (pugi::xml_node tabnode = file.child("Shop").child("Tab"); tabnode && tab < MAX_SHOP_TAB; tabnode = tabnode.next_sibling())
	{
		int iTabItems = 0;

		for (pugi::xml_node item = tabnode.child("Item"); item; item = item.next_sibling())
		{
			int iCat = item.attribute("Cat").as_int();
			int iIndex = item.attribute("Index").as_int();
			int iItemCode = ITEMGET(iCat, iIndex);

			if (IsItem(iItemCode) == FALSE)
			{
				continue;
			}

			int iExc[MAX_SHOP_EXC];
			char szExc[64];
			int iCount = 0;

			for (int i = 0; i < MAX_SHOP_EXC; i++)
			{
				iExc[i] = -1;
			}

			strncpy(szExc, item.attribute("Exc").as_string("-1"), sizeof(szExc) - 1);
			szExc[sizeof(szExc) - 1] = 0;

			for (char * szToken = strtok(szExc, ";"); szToken != NULL && iCount < MAX_SHOP_EXC; szToken = strtok(NULL, ";"))
			{
				iExc[iCount++] = atoi(szToken);
			}

			int iSocketCount = item.attribute("SocketCount").as_int();

			if (g_SocketOptionSystem.IsEnableSocketItem(iItemCode) == true || g_PentagramSystem.IsKindPentagram(iItemCode) == true || g_PentagramSystem.IsErrtel(iItemCode) == true)
			{
				if (iSocketCount < 1 || iSocketCount > 5)
				{
					iSocketCount = 1;
					g_Log.AddC(TColor::Red, "[Shops] Socket/Pentagram item (%d,%d) invalid socket number in %s, auto-set to 1", iCat, iIndex, filename);
				}

				if (g_SocketOptionSystem.IsEnableSocketItem(iItemCode) == true && iSocketCount > g_SocketOptionSystem.GetSlotCount(iItemCode))
				{
					iSocketCount = g_SocketOptionSystem.GetSlotCount(iItemCode);
				}
			}

			int iElemental = item.attribute("Elemental").as_int();

			if (g_PentagramSystem.IsKindPentagram(iItemCode) == true || g_PentagramSystem.IsErrtel(iItemCode) == true || g_PentagramSystem.IsMithril(iItemCode) == true)
			{
				if (iElemental < 1 || iElemental > 5)
				{
					iElemental = 1;
					g_Log.AddC(TColor::Red, "[Shops] Elemental item (%d,%d) invalid element in %s, auto-set to 1", iCat, iIndex, filename);
				}
			}

			if (this->InsertItem(tab, iCat, iIndex, item.attribute("Level").as_int(),
				item.attribute("Durability").as_int(), item.attribute("Skill").as_int(), item.attribute("Luck").as_int(), item.attribute("Option").as_int(),
				iExc, item.attribute("SetItem").as_int(), iSocketCount, iElemental, item.attribute("Serial").as_int(0)) == FALSE)
			{
				g_Log.MsgBox("error-L3 : %s %s %d", filename, __FILE__, __LINE__);
			}

			else
			{
				iTabItems++;
			}
		}

		if (iTabItems > 0)
		{
			strncpy(this->TabName[tab], tabnode.attribute("Name").as_string(""), MAX_SHOP_TAB_NAME - 1);
			tab++;
		}
	}

	this->TabCount = tab;
	return true;
}

CShopMng g_ShopMng;

CShopMng::CShopMng()
{
	this->m_vecShopData.clear();
}

CShopMng::~CShopMng()
{

}

// dump CShopMng::LoadShopList_2: <Shops><ShopList><Shop>, the shop files in the Shops folder
void CShopMng::LoadShopList(char* filename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file! (%s", filename, res.description());
		return;
	}

	for (std::vector<SHOP_DATA*>::iterator it = this->m_vecShopData.begin(); it != this->m_vecShopData.end(); it++)
	{
		delete *it;
	}

	this->m_vecShopData.clear();
	memset(this->m_szText, 0, sizeof(this->m_szText));

	for (pugi::xml_node text = file.child("Shops").child("TextList").child("Text"); text; text = text.next_sibling())
	{
		int iID = text.attribute("ID").as_int(0);

		if (iID < 0 || iID >= MAX_SHOP_TEXT)
		{
			g_Log.MsgBox("[Shops] Failed to load text, ID out of bound [%d]", iID);
			continue;
		}

		const char * szText = text.attribute("Text").as_string("");

		if (strlen(szText) > MAX_SHOP_TEXT_LEN)
		{
			g_Log.MsgBox("[Shops] Text length max over %d, Text ID: %d", MAX_SHOP_TEXT_LEN, iID);
			continue;
		}

		strcpy(this->m_szText[iID], szText);
	}

	for (pugi::xml_node shop = file.child("Shops").child("ShopList").child("Shop"); shop; shop = shop.next_sibling())
	{
		SHOP_DATA * lpShopData = new SHOP_DATA;

		lpShopData->iNpcIndex = shop.attribute("NPCIndex").as_int();
		lpShopData->btMapNumber = shop.attribute("MapNumber").as_int();
		lpShopData->btPosX = shop.attribute("PosX").as_int();
		lpShopData->btPosY = shop.attribute("PosY").as_int();
		lpShopData->btDir = shop.attribute("Dir").as_int();
		lpShopData->iReqVipType = g_VipSystem.GetVipLevel(shop.attribute("VipType").as_int(-1));	// dump 140639D50: 1404B6630, -1 for a type not in VIPSystem.xml
		lpShopData->btOnlyForGameMaster = shop.attribute("GMShop").as_int(0);
		lpShopData->btGuildMaster = shop.attribute("GuildMaster").as_int(0);
		lpShopData->btBattleCoreShop = shop.attribute("BattleCore").as_int(0);
		lpShopData->iSpeakInterval = shop.attribute("SpeakInterval").as_int(6400);
		lpShopData->btRandomText = shop.attribute("RandomText").as_bool(false);
		lpShopData->iLastSpeakText = -1;
		lpShopData->dwLastSpeakTime = 0;
		lpShopData->iSpeakTextCount = 0;

		// SpeakTexts "X;X;X": text IDs of the TextList, negatives ignored, at most 3
		char szSpeakTexts[256];
		strncpy(szSpeakTexts, shop.attribute("SpeakTexts").as_string(""), sizeof(szSpeakTexts) - 1);
		szSpeakTexts[sizeof(szSpeakTexts) - 1] = 0;

		for (char * szToken = strtok(szSpeakTexts, ";"); szToken != NULL && lpShopData->iSpeakTextCount < MAX_SHOP_SPEAK_TEXT; szToken = strtok(NULL, ";"))
		{
			int iTextID = atoi(szToken);

			if (iTextID < 0)
			{
				continue;
			}

			if (iTextID >= MAX_SHOP_TEXT)
			{
				g_Log.MsgBox("[Shops] Invalid value %d defined for SpeakTexts, NPC Idx: %d", iTextID, lpShopData->iNpcIndex);
				continue;
			}

			SHOP_SPEAK_TEXT & Text = lpShopData->SpeakText[lpShopData->iSpeakTextCount++];
			Text.iTextID = iTextID;
			strcpy(Text.szText, this->m_szText[iTextID]);
		}

		// dump 14063A9CC: a ManualPlay / SpeedServer server reads the shops from its own data folder
		char szFile[512];
		const char * szFolder = g_ConfigRead.server.GetPlayModeFolder();

		if (szFolder != NULL)
		{
			sprintf(szFile, "\\%s\\Shops\\%s", szFolder, shop.attribute("FileName").as_string());
		}

		else
		{
			sprintf(szFile, "\\Shops\\%s", shop.attribute("FileName").as_string());
		}

		lpShopData->m_ShopData.LoadShopItem(g_ConfigRead.GetPath(szFile));

		this->m_vecShopData.push_back(lpShopData);
	}

	g_Log.Add("[Shops] Loaded %d shops", this->m_vecShopData.size());
}

// the messages of the shop go to the NPC chat, or as a notice for the shop without NPC
static void ShopMessage(LPOBJ lpObj, LPOBJ lpNpc, char * szMsg)
{
	if (lpNpc != NULL)
	{
		GSProtocol.ChatTargetSend(lpNpc, szMsg, lpObj->m_Index);
	}

	else
	{
		MsgOutput(lpObj->m_Index, szMsg);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14063AD50: the shop of the NPC (bCommand: the first ShopList.xml shop with a negative NPCIndex,
// HuntShopCMD), its VIP type, GM shop and item checks; the items are those of the tab iTab (the talk passes 0, the list request its
// tab, buy / sell m_btShopTab) and an empty tab of the HuntShopCMD shop gives no message; the PK check is skipped while the shop of
// HuntShopCMD is open. Port guard: a tab out of 0..4 gives no shop (the dump reads past the counters)
SHOP_DATA * CShopMng::GetShop(LPOBJ lpObj, LPOBJ lpNpc, bool bCommand, int iTab)
{
	if (lpObj->Type != OBJ_USER || iTab < 0 || iTab >= MAX_SHOP_TAB)
	{
		return NULL;
	}

	if (bCommand == false && (lpNpc == NULL || lpNpc->Type != OBJ_NPC))
	{
		return NULL;
	}

	SHOP_DATA * ItShopData = NULL;

	for (std::vector<SHOP_DATA*>::iterator it = this->m_vecShopData.begin(); it != this->m_vecShopData.end(); it++)
	{
		if (bCommand == true)
		{
			if ((*it)->iNpcIndex < 0)
			{
				ItShopData = *it;
				break;
			}

			continue;
		}

		if ((*it)->iNpcIndex == lpNpc->Class && (*it)->btMapNumber == lpNpc->MapNumber && (*it)->btPosX == lpNpc->X && (*it)->btPosY == lpNpc->Y)
		{
			ItShopData = *it;
			break;
		}
	}

	if (ItShopData == NULL)
	{
		return NULL;
	}

	// dump 14063AE10..14063AE34: the VIP type of the user (1404B65F0, -1 without a type of the file) against the shop type; the
	// message of a user that is not a VIP user (1404B65B0) is Lang 579
	if (g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType) < ItShopData->iReqVipType && ItShopData->btOnlyForGameMaster == FALSE)
	{
		if (g_VipSystem.IsVipUser(lpObj) == false)
		{
			ShopMessage(lpObj, lpNpc, Lang.GetText(lpObj->m_iLangID,579));
		}

		else
		{
			char szMsg[256];
			sprintf(szMsg, Lang.GetText(lpObj->m_iLangID,605), g_VipSystem.GetVipName(lpObj->m_iLangID, lpObj->m_PlayerData->VipType), g_VipSystem.GetVipName(lpObj->m_iLangID, ItShopData->iReqVipType));
			ShopMessage(lpObj, lpNpc, szMsg);
		}

		return NULL;
	}

	if (ItShopData->btOnlyForGameMaster == TRUE)
	{
		if ((lpObj->Authority & 0x20) != 0x20 || (lpObj->GameMaster & GM_USE_GMSHOP) != GM_USE_GMSHOP)
		{
			ShopMessage(lpObj, lpNpc, Lang.GetText(lpObj->m_iLangID,580));
			return NULL;
		}
	}

	if (ItShopData->m_ShopData.ItemCount[iTab] < 1)
	{
		if (bCommand == true)
		{
			return NULL;
		}

		if ((rand() % 2) != 0)
			ShopMessage(lpObj, lpNpc, Lang.GetText(lpObj->m_iLangID,51));
		else
			ShopMessage(lpObj, lpNpc, Lang.GetText(lpObj->m_iLangID,52));

		return NULL;
	}

	if (g_ConfigRead.pk.bPkPenaltyDisable == FALSE && g_GensSystem.IsMapBattleZone(lpObj->MapNumber) == FALSE && g_ConfigRead.pk.bPkCanUseShops == false)
	{
		BOOL bPlayerKiller = FALSE; //season 2.5 add-on

		if (lpObj->PartyNumber >= 0) //season 2.5 add-on
		{
			if ((gParty.GetPKPartyPenalty(lpObj->PartyNumber)) > 4)
			{
				bPlayerKiller = TRUE;
			}
		}
		else
		{
			if (lpObj->m_PK_Level > 4)
			{
				bPlayerKiller = TRUE;
			}
		}

		if (bPlayerKiller == TRUE && lpObj->m_PlayerData->m_bShopCommand == false) //season 2.5 changed
		{
			ShopMessage(lpObj, (lpNpc != NULL) ? lpNpc : lpObj, Lang.GetText(lpObj->m_iLangID,((rand() % 2) != 0) ? 53 : 54));
			return NULL;
		}
	}

	return ItShopData;
}

// dump ManagementProc 458 (HuntShopCMD): the shop without NPC for ShopOpenCoinType / ShopOpenCoinValue (Lang 811 when free), the
// talk answer with its tabs (and their names for the mobile client) and the items of the first tab
void CShopMng::OpenCommandShop(LPOBJ lpObj)
{
	int aIndex = lpObj->m_Index;

	if (lpObj->m_IfState.use == 1)
	{
		return;
	}

	SHOP_DATA * lpShopData = this->GetShop(lpObj, NULL, true);

	if (lpShopData == NULL)
	{
		return;
	}

	CUSTOM_COMMAND_CONFIG & Cmd = g_ConfigRead.data.cmd;

	if (Cmd.iShopOpenCoinValue <= 0)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,811));
	}

	else
	{
		if (cManager.CoinCheck(aIndex, Cmd.iShopOpenCoinType - 1, Cmd.iShopOpenCoinValue, false) == false)
		{
			return;
		}

		cManager.CoinCharge(aIndex, Cmd.iShopOpenCoinType - 1, Cmd.iShopOpenCoinValue, "CGMMng::ManagementProc", 811);
	}

	lpObj->m_IfState.use = 1;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.type = 3;
	lpObj->m_ShopTime = 0;
	lpObj->m_btShopTab = 0;
	lpObj->m_PlayerData->m_bShopCommand = true;

	this->GCShopOpenSend(lpObj, lpShopData);
}

// S22 IGC.GameServer_R_dump.exe sub_1405DAE50 (GameProtocol::CGTalkRequestRecv, virtualized; emulated: C3 A7 with the tab count at +11,
// then C2 31 with the items of the tab 0 as tab 1) and ManagementProc 458 (HuntShopCMD, same two packets): the talk answer of a shop
// with its tabs (and their names for the mobile client) and the items of the first tab. Local helper shared by both callers
void CShopMng::GCShopOpenSend(LPOBJ lpObj, SHOP_DATA * lpShopData)
{
	int aIndex = lpObj->m_Index;
	CShop * lpShop = &lpShopData->m_ShopData;
	BYTE btTalk[sizeof(PMSG_COMMAND_SHOP_TALK) + MAX_SHOP_TAB * MAX_SHOP_TAB_NAME];
	PMSG_COMMAND_SHOP_TALK * lpTalk = (PMSG_COMMAND_SHOP_TALK *)btTalk;
	int iTalkSize = sizeof(PMSG_COMMAND_SHOP_TALK);

	memset(btTalk, 0, sizeof(btTalk));
	lpTalk->h.c = 0xC3;
	lpTalk->h.headcode = S2C_NPC_TALK;
	lpTalk->btResult = 0;
	lpTalk->btTabCount = lpShop->TabCount;
	lpTalk->btSpeedServer = (g_ConfigRead.server.GetServerEventType() == SERVER_EVENT_SPEEDSERVER) ? 1 : 0;

	if (lpObj->m_iHandshakePlatform == 1)	// mobile
	{
		for (int i = 0; i < lpShop->TabCount && i < MAX_SHOP_TAB; i++)
		{
			memcpy(&btTalk[iTalkSize + MAX_SHOP_TAB_NAME * i], lpShop->TabName[i], MAX_SHOP_TAB_NAME - 1);
		}

		iTalkSize += MAX_SHOP_TAB_NAME * lpShop->TabCount;
	}

	lpTalk->h.size = iTalkSize;
	IOCP.DataSend(aIndex, btTalk, iTalkSize);

	BYTE SendByte[sizeof(PMSG_SHOP_ITEM_LIST) + MAX_ITEM_IN_SHOP * (MAX_ITEM_INFO + 1)];
	PMSG_SHOP_ITEM_LIST pMsg;
	int iSize = sizeof(pMsg) + lpShop->SendItemDataLen[0];

	PHeadSetW((LPBYTE)&pMsg, 0x31, iSize);
	pMsg.btType = 0;
	pMsg.btCount = lpShop->ItemCount[0];
	pMsg.btTab = 1;
	memcpy(SendByte, &pMsg, sizeof(pMsg));
	memcpy(&SendByte[sizeof(pMsg)], lpShop->SendItemData[0], lpShop->SendItemDataLen[0]);

	this->SendShopPrices(lpObj, lpShopData);
	IOCP.DataSend(aIndex, SendByte, iSize);
}

// The client computes the prices it shows and refuses a purchase over the carried zen, but the prices of the jewels come from FA:A4: a
// shop with a fixed price sends them with that price, the first shop without one or the end of the shop window (lpShopData NULL, see
// CGCloseWindow and gObjSecondProc) puts the normal prices back
void CShopMng::SendShopPrices(LPOBJ lpObj, SHOP_DATA * lpShopData)
{
	int iPrice = (lpShopData != NULL) ? lpShopData->m_ShopData.FixedPrice : 0;

	if (iPrice == 0 && lpObj->m_PlayerData->m_bFixedShopPrice == false)
	{
		return;
	}

	lpObj->m_PlayerData->m_bFixedShopPrice = (iPrice > 0);
	GSProtocol.GCSendRareItemPriceInfo(lpObj->m_Index, iPrice);
}

// S22 IGC.GameServer_R_dump.exe sub_140620C40: the item list of a tab of the shop the player talks to (C1:A0 from the client main
// CGFxNpcShop 0x94F5A8), answered with C2:31 and the store tax
void CShopMng::CGReqShopItemList(PMSG_REQ_SHOP_ITEM_LIST * lpMsg, int aIndex)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iNpcIndex = (lpMsg->btNpcIndexH << 8) | lpMsg->btNpcIndexL;
	int iTab = lpMsg->btTab - 1;

	if (lpObj->Type != OBJ_USER || lpObj->CloseType != -1 || lpObj->m_IfState.use == 0 || iTab < 0 || iTab >= MAX_SHOP_TAB)
	{
		return;
	}

	if ((ObjectMaxRange(iNpcIndex) == false || lpObj->TargetNpcNumber != iNpcIndex) && lpObj->m_PlayerData->m_bShopCommand == false)	// or the HuntShopCMD shop
	{
		return;
	}

	SHOP_DATA * lpShopData = this->GetShop(lpObj, (lpObj->TargetNpcNumber != -1) ? &gObj[lpObj->TargetNpcNumber] : NULL, lpObj->m_PlayerData->m_bShopCommand, iTab);

	if (lpShopData == NULL)
	{
		return;
	}

	if (gObjFixInventoryPointer(aIndex) == false)
	{
		g_Log.Add("[Fix Inv.Ptr] False Location - %s, %d", __FILE__, __LINE__);
	}

	if (lpObj->m_ShopTime == 0)
	{
		lpObj->m_ShopTime = 1;
	}

	if (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 3)
	{
		return;
	}

	lpObj->m_btShopTab = iTab;

	BYTE SendByte[sizeof(PMSG_SHOP_ITEM_LIST) + MAX_ITEM_IN_SHOP * (MAX_ITEM_INFO + 1)];
	PMSG_SHOP_ITEM_LIST pMsg;
	int iSize = sizeof(pMsg) + lpShopData->m_ShopData.SendItemDataLen[iTab];

	PHeadSetW((LPBYTE)&pMsg, 0x31, iSize);
	pMsg.btType = 0;
	pMsg.btCount = lpShopData->m_ShopData.ItemCount[iTab];
	pMsg.btTab = lpMsg->btTab;
	memcpy(SendByte, &pMsg, sizeof(pMsg));
	memcpy(&SendByte[sizeof(pMsg)], lpShopData->m_ShopData.SendItemData[iTab], lpShopData->m_ShopData.SendItemDataLen[iTab]);

	IOCP.DataSend(aIndex, SendByte, iSize);
	GSProtocol.GCAnsCsMapSvrTaxInfo(aIndex, 2, g_CastleSiegeSync.GetTaxRateStore(aIndex));
}

// dump 14063B220
SHOP_DATA * CShopMng::FindShop(LPOBJ lpNpc)
{
	for (std::vector<SHOP_DATA*>::iterator it = this->m_vecShopData.begin(); it != this->m_vecShopData.end(); it++)
	{
		if ((*it)->iNpcIndex == lpNpc->Class && (*it)->btMapNumber == lpNpc->MapNumber && (*it)->btPosX == lpNpc->X && (*it)->btPosY == lpNpc->Y)
		{
			return *it;
		}
	}

	return NULL;
}

// dump 14063B280 (gObjMonsterProcess of the shop NPCs): says its SpeakTexts in order, or a random one other than the last
void CShopMng::NpcSpeakProc(LPOBJ lpNpc)
{
	SHOP_DATA * lpShopData = this->FindShop(lpNpc);

	if (lpShopData == NULL || lpShopData->iSpeakTextCount == 0)
	{
		return;
	}

	int iText = 0;

	if (lpShopData->iSpeakTextCount > 1)
	{
		if (lpShopData->btRandomText == TRUE)
		{
			do
			{
				iText = rand() % lpShopData->iSpeakTextCount;
			}
			while (iText == lpShopData->iLastSpeakText);
		}

		else if (lpShopData->iLastSpeakText >= 0)
		{
			iText = (lpShopData->iLastSpeakText + 1) % lpShopData->iSpeakTextCount;
		}
	}

	if (GetTickCount64() - lpShopData->dwLastSpeakTime > (ULONGLONG)lpShopData->iSpeakInterval)
	{
		lpShopData->iLastSpeakText = iText;
		lpShopData->dwLastSpeakTime = GetTickCount64();
		GSProtocol.ChatSend(lpNpc, lpShopData->SpeakText[iText].szText);
	}
}

void CShopMng::SetShopNpcs()
{
	for (std::vector<SHOP_DATA*>::iterator itShop = this->m_vecShopData.begin(); itShop != this->m_vecShopData.end(); itShop++)
	{
		SHOP_DATA * it = *itShop;

		if (it->btBattleCoreShop == TRUE && g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE)
		{
			continue;
		}

		if (it->btBattleCoreShop == FALSE && g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
		{
			continue;
		}

		if (it->btGuildMaster == TRUE || it->iNpcIndex < 0)	// dump 14063B050: the Guild Master NPC is in the monster spawn
		{
			continue;
		}

		int iResult = gObjAddMonster(it->btMapNumber);

		if (iResult == -1)
		{
			continue;
		}

		if (gObjSetMonster(iResult, it->iNpcIndex) == 0)	// dump 14063B050: an NPC that cannot be set is deleted
		{
			gObjDel(iResult);
			continue;
		}

		gObj[iResult].m_MoveRange = 0;
		gObj[iResult].MapNumber = it->btMapNumber;
		gObj[iResult].X = it->btPosX;
		gObj[iResult].Y = it->btPosY;
		gObj[iResult].TX = it->btPosX;
		gObj[iResult].TY = it->btPosY;
		gObj[iResult].m_OldX = it->btPosX;
		gObj[iResult].m_OldY = it->btPosY;
		gObj[iResult].StartX = it->btPosX;
		gObj[iResult].StartY = it->btPosY;
		gObj[iResult].Dir = it->btDir;
		gObj[iResult].Live = TRUE;
		gObj[iResult].DieRegen = FALSE;
		gObj[iResult].m_State = TRUE;
		gObj[iResult].m_btNpcType = NPC_TYPES::NPC_SHOP;

		g_Log.Add("[Shops] Spawn Shop NPC (Index:%d) [MAP:%d][X:%d][Y:%d][NPCID:%d][DIR:%d]",
			iResult, it->btMapNumber, it->btPosX, it->btPosY, it->iNpcIndex, it->btDir);

		if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
		{
			if (CRYWOLF_MAP_RANGE(it->btMapNumber))
			{
				g_Crywolf.m_ObjCommonNPC.AddObj(iResult);
			}
		}
	}
}

CCancelItemSale g_CancelItemSale;

CCancelItemSale::CCancelItemSale()
{

}

CCancelItemSale::~CCancelItemSale()
{

}

void CCancelItemSale::ClearSlot(LPOBJ lpObj, int iSlot, bool bDeletePentagramInfo)
{
	USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[iSlot];

	if (bDeletePentagramInfo == true && Slot.Item.IsItem() == TRUE && g_PentagramSystem.IsPentagramItem(&Slot.Item))
	{
		g_PentagramSystem.DelPentagramJewelInfo(lpObj->m_Index, &Slot.Item);
	}

	Slot.Clear();
}

// S22 dump 14047B790: eligible items of the main inventory
bool CCancelItemSale::IsRestorableItem(CItem * lpItem)
{
	if (lpItem->IsItem() == FALSE || lpItem->IsPeriodItem() == TRUE)
	{
		return false;
	}

	if (g_CMuunSystem.IsMuunItem(lpItem) == TRUE || g_CMuunSystem.IsStoneofEvolution(lpItem) == TRUE)
	{
		return false;
	}

	if (lpItem->m_Level >= 7 || lpItem->IsExtItem() == TRUE || lpItem->IsSetItem() == TRUE)
	{
		return true;
	}

	if (g_PentagramSystem.IsPentagramItem(lpItem) && lpItem->m_Level >= 2)
	{
		return true;
	}

	ITEM_ATTRIBUTE * lpAttr = GetItemAttr(lpItem->m_Type);	// dump 14047B892: ItemList.xml ExpensiveItem (+205)

	return lpAttr != NULL && lpAttr->ExpensiveItem == 1;
}

// S22 dump 14047B8D0: eligible items of the event inventory (+7 or excellent, else ExpensiveItem)
bool CCancelItemSale::IsRestorableEventItem(CItem * lpItem)
{
	if (lpItem->IsItem() == FALSE)
	{
		return false;
	}

	ITEM_ATTRIBUTE * lpAttr = GetItemAttr(lpItem->m_Type);

	if (lpAttr == NULL)
	{
		return false;
	}

	if (lpItem->m_Level >= 7 || lpItem->IsExtItem() == TRUE)
	{
		return true;
	}

	return lpAttr->ExpensiveItem == 1;
}

// S22 dump 14047B980: called by the shop sell before the item is deleted. True when the item went to the restore list.
// Usable check of 14047B720 (feature flag, loaded list): with the list not loaded a connected player gets Lang 623 and 624
// (14047BA4C..14047BAA5). The dump also sends Lang 622 + 624 on every sale while CancelItemSaleEnable is off; that only
// spams the players of a server that disabled the feature, so here the disabled feature stays silent (log only).
// A sale with another window than the shop open (m_IfState use 1, type != 3) is not registered (14047BABE).
bool CCancelItemSale::RegisterSoldItem(int iIndex, int iPos, DWORD dwSellPrice, bool bEventInventory)
{
	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (g_ConfigRead.data.common.CancelItemSaleEnable == false)
	{
		g_Log.Add("[RestoreItem] Restore item feature flag is OFF (%d)", 0);
		return false;
	}

	if (lpObj->m_PlayerData->m_bRestoreItemLoaded == false)
	{
		g_Log.Add("[RestoreItem] [%s][%s] Restore item inventory didn't loaded.", lpObj->AccountID, lpObj->Name);

		if (gObjIsConnected(iIndex) == TRUE)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 623), iIndex, 1);
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 624), iIndex, 1);
		}

		return false;
	}

	if (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 3)
	{
		g_Log.Add("[RestoreItem] [%s][%s](%d:%d/%d) Not used shop interface. (%d)(%d)",
			lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y, 1, lpObj->m_IfState.type);
		return false;
	}

	if (lpObj->m_PlayerData->m_bRestoreItemOpen == true)
	{
		g_Log.Add("[RestoreItem] [%s][%s](%d:%d/%d) Already use restore item interface. wouldn't be register sold item. (%d)",
			lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y, 1);
		return false;
	}

	CItem * lpSoldItem = NULL;

	if (bEventInventory == false)
	{
		if (iPos < 0 || (iPos >= MAIN_INVENTORY_SIZE && iPos != INVENTORY_PENTAGRAM))	// dump 14047BBA6 -> 14047C265
		{
			g_Log.Add("[RestoreItem] [%s][%s] RegisterRestore Sold Item. Invalid item pos.(%d)", lpObj->AccountID, lpObj->Name, iPos);
			return false;
		}

		lpSoldItem = &lpObj->pInventory[iPos];

		// dump 14047BBD5 / 14047BBEE: period items and the Monster Soul converters (140455E60) are never kept
		if (lpSoldItem->IsPeriodItem() == TRUE || g_MonsterSoul.IsConverter(lpSoldItem->m_Type) == true)
		{
			return false;
		}

		if (this->IsRestorableItem(lpSoldItem) == false)
		{
			return false;
		}
	}
	else
	{
		if (iPos < 0 || iPos >= EVENT_INVENTORY_SIZE)	// dump 14047C25F
		{
			g_Log.Add("[RestoreItem] [%s][%s] RegisterRestore Sold Item. Invalid item pos.(%d)", lpObj->AccountID, lpObj->Name, iPos);
			return false;
		}

		lpSoldItem = &lpObj->pEventInventory[iPos];

		if (this->IsRestorableEventItem(lpSoldItem) == false)	// dump 14047C2B2
		{
			return false;
		}
	}

	int iSlot = -1;

	for (int i = 0; i < MAX_RESTORE_ITEM; i++)
	{
		USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[i];

		if (Slot.btRemoved == 1 || Slot.btExpired == 1 || Slot.Item.IsItem() == FALSE)
		{
			iSlot = i;
			break;
		}
	}

	if (iSlot == -1) // dump 14047C910: the oldest one is replaced
	{
		iSlot = 0;

		for (int i = 1; i < MAX_RESTORE_ITEM; i++)
		{
			if (lpObj->m_PlayerData->m_RestoreItem[i].i64ExpireTime <= lpObj->m_PlayerData->m_RestoreItem[iSlot].i64ExpireTime)
			{
				iSlot = i;
			}
		}
	}

	if (lpObj->m_PlayerData->m_RestoreItem[iSlot].Item.IsItem() == TRUE)
	{
		g_Log.Add("[RestoreItem] [%s][%s] Replace restore item (%d)(%s)(%I64d)", lpObj->AccountID, lpObj->Name,
			iSlot, lpObj->m_PlayerData->m_RestoreItem[iSlot].Item.GetName(), lpObj->m_PlayerData->m_RestoreItem[iSlot].Item.m_Number);
	}

	this->ClearSlot(lpObj, iSlot, true);

	USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[iSlot];

	INT64 i64Price = (INT64)dwSellPrice + (INT64)dwSellPrice * g_ConfigRead.data.common.CancelItemSaleMultipler / 100;	// dump 14047B980

	Slot.dwPrice = (i64Price > 2000000000) ? 2000000000 : (DWORD)i64Price;
	Slot.i64ExpireTime = time(NULL) + g_ConfigRead.data.common.CancelItemSaleExpiryTime;
	Slot.Item = *lpSoldItem;

	g_Log.Add("[RestoreItem] [%s][%s] Register sold item (%d)(%s)(%I64d) Price:%d", lpObj->AccountID, lpObj->Name,
		iSlot, Slot.Item.GetName(), Slot.Item.m_Number, Slot.dwPrice);

	return true;
}

// S22 IGC.GameServer_R_dump.exe ProtocolCore 1405CB531: C1:6F:00 calls the list send sub_14047CA30 directly with btRefresh 0. The
// checks of the request (feature flag, loaded list, Lang 622 / 623 / 624) belong to that function (GCSendSoldItemList); the former
// battle core / disabled checks here sent Lang 613, an unrelated level message. On the battle core the list is never loaded
// (GDReqSoldItemList), so the player gets 623 / 624 as in the dump
void CCancelItemSale::CGReqSoldItemList(int iIndex)
{
	this->GCSendSoldItemList(iIndex, 0);
}

// S22 IGC.GameServer_R_dump.exe sub_14047CA30 (14047D0DC / 14047D577): log of a removed or expired slot before the list clears it.
// The expire time goes as CTime::Format("%Y-%m-%d %p%I:%M"). The dump takes the name of an empty slot from ItemAttribute[-1]; here an
// empty slot logs an empty name
void CCancelItemSale::LogRestoreItemSlot(LPOBJ lpObj, int iSlot)
{
	USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[iSlot];
	CItem * lpItem = &Slot.Item;

	char szExpireTime[128] = "";
	time_t tExpireTime = (time_t)Slot.i64ExpireTime;
	tm * lpExpireTime = localtime(&tExpireTime);

	if (lpExpireTime != NULL)
	{
		strftime(szExpireTime, sizeof(szExpireTime), "%Y-%m-%d %p%I:%M", lpExpireTime);
	}

	BYTE NewOption[MAX_EXOPTION_SIZE];

	ItemIsBufExOption(NewOption, lpItem);

	g_Log.Add("[%s][%s]RILIST_EX[%d,%s,%d,%d,%d,%d]serial:[%I64d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d] ET[%s]",
		lpObj->AccountID, lpObj->Name, iSlot, (lpItem->IsItem() == TRUE) ? lpItem->GetName() : "", lpItem->m_Level, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3,
		lpItem->m_Number, (int)lpItem->m_Durability, NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6],
		lpItem->m_SetOption, lpItem->m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemStrengthenOption(lpItem), g_kJewelOfHarmonySystem.GetItemOptionLevel(lpItem),
		lpItem->m_SocketOption[0], lpItem->m_SocketOption[1], lpItem->m_SocketOption[2], lpItem->m_SocketOption[3], lpItem->m_SocketOption[4], lpItem->m_BonusSocketOption, szExpireTime);
}

// S22 IGC.GameServer_R_dump.exe sub_14047C980 (GCSendSoldItemList 14047CF24): count of a rebuy list item. Stackable
// items (overlap > 0) send their durability; the jewel bundles 12,30 / 12,31 / 12,136..143 send 10 / 20 / 30 by level
// 0 / 1 / 2 (-1 for other levels), the rest 1. No item or no item attribute gives -1
int CCancelItemSale::GetRestoreItemCount(CItem * lpItem)
{
	if (lpItem == NULL || lpItem->IsItem() == FALSE)
	{
		return -1;
	}

	if (GetItemAttr(lpItem->m_Type) == NULL)
	{
		return -1;
	}

	if (IsOverlapItem(lpItem->m_Type) > 0)
	{
		return (int)lpItem->m_Durability;
	}

	if ((lpItem->m_Type >= ITEMGET(12, 30) && lpItem->m_Type <= ITEMGET(12, 31)) || (lpItem->m_Type >= ITEMGET(12, 136) && lpItem->m_Type <= ITEMGET(12, 143)))
	{
		switch (lpItem->m_Level)
		{
			case 0:
				return 10;
			case 1:
				return 20;
			case 2:
				return 30;
		}

		return -1;
	}

	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_14047CA30: the rebuy list (C2:6F:00), btRefresh 0 from the request (ProtocolCore 1405CB541) and 1
// from CGReqReBuyItem. Feature flag / loaded list check (14047B720); when it fails a connected player gets Lang 622 (feature off),
// 623 (list not loaded) and 624. Not sent while changing the map server, with another window than the shop or while closing.
// Removed or expired slots are logged (RILIST_EX) and cleared; the others go with their left time
void CCancelItemSale::GCSendSoldItemList(int iIndex, BYTE btRefresh)
{
	if (ObjectMaxRange(iIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	bool bUsable = true;

	if (g_ConfigRead.data.common.CancelItemSaleEnable == false)	// dump 14047B72B
	{
		g_Log.Add("[RestoreItem] Restore item feature flag is OFF (%d)", 0);
		bUsable = false;
	}
	else if (lpObj->m_PlayerData->m_bRestoreItemLoaded == false)	// dump 14047B750
	{
		g_Log.Add("[RestoreItem] [%s][%s] Restore item inventory didn't loaded.", lpObj->AccountID, lpObj->Name);
		bUsable = false;
	}

	if (gObjIsConnected(iIndex) == FALSE)
	{
		return;
	}

	if (bUsable == false)	// dump 14047CAE9
	{
		if (g_ConfigRead.data.common.CancelItemSaleEnable == false)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 622), iIndex, 1);
		}

		if (lpObj->m_PlayerData->m_bRestoreItemLoaded == false)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 623), iIndex, 1);
		}

		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 624), iIndex, 1);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true || lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true)	// dump 14047CB87
	{
		return;
	}

	if (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 3)
	{
		return;
	}

	if (lpObj->CloseCount >= 0)
	{
		return;
	}

	if (btRefresh == 1 && lpObj->m_PlayerData->m_bRestoreItemOpen == false)	// dump 14047CBE7
	{
		g_Log.Add("[RestoreItem][%s][%s](Map:%d)(%d/%d) - Not use 'restore item interface' state.(%d)(%d)", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->m_IfState.use, lpObj->m_IfState.type);
		return;
	}

	if (btRefresh != 1 && lpObj->m_PlayerData->m_bRestoreItemOpen == true)
	{
		g_Log.Add("[RestoreItem][%s][%s](Map:%d)(%d/%d) - Already use restore item interface.(%d)(%d)", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->m_IfState.use, lpObj->m_IfState.type);
		return;
	}

	BYTE Buffer[1024];
	PMSG_SHOP_REBUY_LIST_ANS pMsg;
	SHOP_REBUY_LIST_ITEM pItem;

	int iSize = sizeof(PMSG_SHOP_REBUY_LIST_ANS);
	int iItemCount = 0;
	time_t tCurrent = time(NULL);

	for (int i = 0; i < MAX_RESTORE_ITEM; i++)
	{
		USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[i];

		if (Slot.btRemoved != 0 || Slot.btExpired != 0)	// dump 14047CE09 / 14047D431: logged and cleared
		{
			this->LogRestoreItemSlot(lpObj, i);
			this->ClearSlot(lpObj, i, true);
			continue;
		}

		if (Slot.Item.IsItem() == FALSE)
		{
			continue;
		}

		if (tCurrent >= Slot.i64ExpireTime)	// dump 14047CECE / 14047CF94: logged and cleared
		{
			this->LogRestoreItemSlot(lpObj, i);
			this->ClearSlot(lpObj, i, true);
			continue;
		}

		Slot.iTimeKey = (int)(Slot.i64ExpireTime - tCurrent);

		pItem.iLeftTime = Slot.iTimeKey;
		ItemByteConvert(pItem.btItemInfo, Slot.Item);
		pItem.wItemCount = (WORD)this->GetRestoreItemCount(&Slot.Item);	// dump 14047CF24
		pItem.dwItemPrice = Slot.dwPrice;
		pItem.btItemNumber = i;

		memcpy(&Buffer[iSize], &pItem, sizeof(pItem));
		iSize += sizeof(pItem);
		iItemCount++;
	}

	PHeadSubSetW((LPBYTE)&pMsg, 0x6F, 0x00, iSize);
	pMsg.btResult = btRefresh;
	pMsg.btCount = iItemCount;
	memcpy(Buffer, &pMsg, sizeof(pMsg));

	IOCP.DataSend(iIndex, Buffer, iSize);

	lpObj->m_PlayerData->m_bRestoreItemOpen = true;
}

// S22 dump 14047D970
void CCancelItemSale::CGReqEndCancelItemSale(int iIndex)
{
	if (ObjectMaxRange(iIndex) == false)
	{
		return;
	}

	if (gObjIsConnected(iIndex) == false)
	{
		return;
	}

	if (gObj[iIndex].Type != OBJ_USER)
	{
		return;
	}

	gObj[iIndex].m_PlayerData->m_bRestoreItemOpen = false;
}

// S22 IGC.GameServer_R_dump.exe sub_14047DA10: rebuy of a restore list slot (C1:6F:02 answer). Results: 0 restored, 1 not enough zen,
// 2 no space (main inventory: item / period lists resent; event inventory: event list; muun inventory: muun list), 3 expired (slot
// logged and cleared), 0xFE wrong slot data, 0xFF transaction state. Event items go to the event inventory, Muun items, evolution stones
// and 16,239 / 16,240 to the Muun inventory, the rest to the main inventory; then the list is refreshed and the zen sent.
// The feature flag and the loaded / open list checks are ours (the dump only checks the slot data); they are kept as they only refuse
// requests the client cannot send with a closed or unloaded list
void CCancelItemSale::CGReqReBuyItem(PMSG_REQ_REBUY_ITEM *lpMsg, int iIndex)
{
	if (ObjectMaxRange(iIndex) == false)
	{
		return;
	}

	if (gObjIsConnected(iIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Type != OBJ_USER || g_ConfigRead.data.common.CancelItemSaleEnable == false)
	{
		return;
	}

	// dump 14047DA10: ignored while changing the map server, closing or with another window than the shop open
	if (lpObj->m_bMapSvrMoveQuit == true || lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true ||
		(lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 3) || lpObj->CloseCount >= 0)
	{
		return;
	}

	PMSG_ANS_REBUY_ITEM pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0x6F, 0x02, sizeof(pMsg));
	pMsg.btResult = 0xFF;

	if (gObjFixInventoryPointer(iIndex) == false)
	{
		g_Log.Add("[RestoreItem][%s][%s] Fix.Inv Error state", lpObj->AccountID, lpObj->Name);
	}

	if (gObjFixEventInventoryPointer(iIndex) == false)	// dump 14047DB4E
	{
		g_Log.Add("[RestoreItem][%s][%s] Fix.Event.Inv Error state", lpObj->AccountID, lpObj->Name);
	}

	if (gObjFixMuunInventoryPointer(iIndex) == false)	// dump 14047DB7D
	{
		g_Log.Add("[RestoreItem][%s][%s] Fix.Muun.Inv Error state", lpObj->AccountID, lpObj->Name);
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[RestoreItem][%s][%s] Inventory Transaction State(%d), Use Interface(%d) - Use Value(%d)", lpObj->AccountID, lpObj->Name,
			1, lpObj->m_IfState.type, lpObj->m_IfState.use);
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (lpObj->m_PlayerData->m_bRestoreItemLoaded == false || lpObj->m_PlayerData->m_bRestoreItemOpen == false)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	pMsg.btResult = 0xFE;

	if (lpMsg->btItemNumber >= MAX_RESTORE_ITEM)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[lpMsg->btItemNumber];

	if (Slot.iTimeKey != (int)lpMsg->dwLeftTime)	// dump 14047DC15
	{
		g_Log.Add("[RestoreItem][%s][%s](%d:%d/%d) MissMatch, Restore Item TimeKey Info. (Item:%d)(Client:%d), ItemPos:%d", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber, lpObj->X, lpObj->Y, Slot.iTimeKey, lpMsg->dwLeftTime, lpMsg->btItemNumber);
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (Slot.dwPrice != lpMsg->dwItemPrice)	// dump 14047DCD8
	{
		g_Log.Add("[RestoreItem][%s][%s](%d:%d/%d) MissMatch, Restore Item Require Money. (Item:%d)(Client:%d), ItemPos:%d", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber, lpObj->X, lpObj->Y, Slot.dwPrice, lpMsg->dwItemPrice, lpMsg->btItemNumber);
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (Slot.Item.IsItem() == FALSE)	// dump 14047DD36
	{
		g_Log.Add("[RestoreItem][%s][%s](%d:%d/%d) Restore item, Invalid. ItemPos:%d", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber, lpObj->X, lpObj->Y, lpMsg->btItemNumber);
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (Slot.Item.m_Type != lpMsg->wItemCode)	// dump 14047DD72
	{
		g_Log.Add("[RestoreItem][%s][%s](%d:%d/%d) Restore item, Miss match Item Type. (Item:%d)(Client:%d), ItemPos:%d", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber, lpObj->X, lpObj->Y, Slot.Item.m_Type, lpMsg->wItemCode, lpMsg->btItemNumber);
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if ((DWORD)lpObj->m_PlayerData->Money < Slot.dwPrice)	// dump 14047DDD2: unsigned compare, log only (no message)
	{
		g_Log.Add("[RestoreItem][%s][%s](%d:%d/%d) Not enough Zen. (User Zen:%d)(Require Zen:%d)", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->m_PlayerData->Money, Slot.dwPrice);
		pMsg.btResult = 1;
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (time(NULL) > Slot.i64ExpireTime)	// dump 14047EA9F: the slot is logged and cleared, result 3 (no list refresh)
	{
		this->LogRestoreItemSlot(lpObj, lpMsg->btItemNumber);
		pMsg.btResult = 3;
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		this->ClearSlot(lpObj, lpMsg->btItemNumber, true);
		return;
	}

	int iType = Slot.Item.m_Type;
	BYTE btPos = 0xFF;

	if (IsEventItem(iType) == TRUE)	// dump 14047DE7B: event inventory (14069B470)
	{
		btPos = gObjEventInventoryInsertItem(iIndex, Slot.Item);

		if (btPos == 0xFF)
		{
			GSProtocol.GCEventInventoryItemListSend(iIndex);	// dump 14047DEB2 (1406129C0)
			pMsg.btResult = 2;
			IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}

		g_Log.Add("[RestoreItem] [%s][%s] Restore item (%d)(%s)(%I64d) Price:%d -> [EventInvenPos:%d]", lpObj->AccountID, lpObj->Name,
			lpMsg->btItemNumber, Slot.Item.GetName(), Slot.Item.m_Number, Slot.dwPrice, btPos);

		this->PayReBuyPrice(lpObj, lpMsg->btItemNumber);
		GSProtocol.GCEventInventoryItemListSend(iIndex);	// dump 14047E222
	}
	else if (g_CMuunSystem.IsMuunItem(iType) == true || g_CMuunSystem.IsStoneofEvolution(iType) == true || iType == ITEMGET(16, 239) || iType == ITEMGET(16, 240))	// dump 14047E22C: Muun inventory
	{
		if (gObjChkMuunInventoryEmpty(lpObj) == 0xFF)
		{
			g_Log.Add("[RestoreItem][%s][%s] Not enough Muun inventory storage space", lpObj->AccountID, lpObj->Name);
			pMsg.btResult = 2;
			IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}

		if (g_CMuunSystem.IsMuunExpireDate(iType) == true)	// dump 14047E678
		{
			Slot.Item.SetMuunItemPeriodExpire();
		}

		btPos = gObjChkMuunInventoryEmpty(lpObj);

		if (btPos == 0xFF)
		{
			GCMuunInventoryItemListSend(iIndex);
			pMsg.btResult = 2;
			IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}

		if (g_CMuunSystem.IsStoneofEvolution(iType) == true && GetItemAttr((Slot.Item.m_SocketOption[0] << 8) | Slot.Item.m_SocketOption[1]) == NULL)	// dump 14047E6B9: the Muun of the stone
		{
			g_Log.Add("[MuunSystem][Error] pItemAttribute is NULL : %s %d", __FILE__, __LINE__);
			return;
		}

		g_Log.Add("[RestoreItem] [%s][%s] Restore item (%d)(%s)(%I64d) Price:%d -> [MuunInvenPos:%d]", lpObj->AccountID, lpObj->Name,
			lpMsg->btItemNumber, Slot.Item.GetName(), Slot.Item.m_Number, Slot.dwPrice, btPos);

		lpObj->pMuunInventory[btPos] = Slot.Item;	// dump 14047E7CE: plain copy into the free Muun slot
		this->PayReBuyPrice(lpObj, lpMsg->btItemNumber);
		GCMuunInventoryItemListSend(iIndex);
	}
	else	// dump 14047E25D: main inventory (140676840)
	{
		btPos = gObjInventoryInsertItem(iIndex, Slot.Item);

		if (btPos == 0xFF)
		{
			GCItemListSend(iIndex);	// dump 14047E27F
			g_PeriodItemEx.OnRequestPeriodItemList(lpObj);
			pMsg.btResult = 2;
			IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}

		g_Log.Add("[RestoreItem] [%s][%s] Restore item (%d)(%s)(%I64d) Price:%d -> [InvenPos:%d]", lpObj->AccountID, lpObj->Name,
			lpMsg->btItemNumber, Slot.Item.GetName(), Slot.Item.m_Number, Slot.dwPrice, btPos);

		this->PayReBuyPrice(lpObj, lpMsg->btItemNumber);
		GCItemListSend(iIndex);	// dump 14047E612
		g_PeriodItemEx.OnRequestPeriodItemList(lpObj);
	}

	this->GCSendSoldItemList(iIndex, 1);	// dump 14047EA60
	GSProtocol.GCMoneySend(iIndex, lpObj->m_PlayerData->Money);

	pMsg.btResult = 0;
	IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_14047DA10 (14047DF46 / 14047E336 / 14047E78A): the zen of a restored slot (at least 0) and the clear
// of the slot, without deleting its pentagram jewels (the item keeps them). Integration helper of CGReqReBuyItem
void CCancelItemSale::PayReBuyPrice(LPOBJ lpObj, int iSlot)
{
	USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[iSlot];

	lpObj->m_PlayerData->Money -= Slot.dwPrice;

	if (lpObj->m_PlayerData->Money < 0)
	{
		lpObj->m_PlayerData->Money = 0;
	}

	this->ClearSlot(lpObj, iSlot, false);
}

// S22 dump 14047EF60: requested when the character joins
void CCancelItemSale::GDReqSoldItemList(int iIndex)
{
	if (g_ConfigRead.data.common.CancelItemSaleEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	SDHP_REQ_RESTORE_ITEM_LIST pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x6F, 0x00, sizeof(pMsg));
	pMsg.iIndex = iIndex;
	memcpy(pMsg.szAccountID, gObj[iIndex].AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, gObj[iIndex].Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 dump 14047F0B0
void CCancelItemSale::DGAnsSoldItemList(SDHP_ANS_RESTORE_ITEM_LIST * lpMsg)
{
	int iIndex = lpMsg->iIndex;

	if (g_ConfigRead.data.common.CancelItemSaleEnable == false)	// dump 14047F0F7
	{
		g_Log.Add("[RestoreItem] DGAnsRestoreItemListInfo.  Restore item feature flag is OFF (%d)", 0);
		return;
	}

	if (ObjectMaxRange(iIndex) == false || gObj[iIndex].Type != OBJ_USER)
	{
		g_Log.Add("[RestoreItem] DGAnsRestoreItemListInfo. Recv user index number invalid. (%d)", iIndex);
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Connected < PLAYER_LOGGED)
	{
		g_Log.Add("[RestoreItem] DGAnsRestoreItemListInfo. Only allocated Obj. Can't open restore item list. [%s] IP[%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	// dump 14047F1A9: a character without a name
	if (strlen(lpObj->Name) < 1)
	{
		g_Log.Add("[RestoreItem] DGAnsRestoreItemListInfo. CharName < 1. Can't open restore item list. [%s] IP[%s] (len:%d)", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr, 0);
		return;
	}

	// dump 14047F1E2: also while the map server move is requested (the former check missed m_bMapSvrMoveReq)
	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_State == 32 || lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[RestoreItem] DGAnsRestoreItemListInfo. MapServer move user. Can't open restore item list. [%s][%s] IP[%s]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpMsg->btResult != 0)
	{
		g_Log.Add("[RestoreItem] DGAnsRestoreItemListInfo. Result code error [%s][%s] IP[%s]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	int iCount = 0;

	for (int i = 0; i < MAX_RESTORE_ITEM; i++)
	{
		USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[i];

		Slot.Clear();

		if (DbItemByteToItem(lpMsg->Item[i].dbItem, &Slot.Item) == false)
		{
			continue;
		}

		Slot.btRemoved = lpMsg->Item[i].btRemoved;
		Slot.btExpired = lpMsg->Item[i].btExpired;
		Slot.dwPrice = lpMsg->Item[i].dwPrice;
		Slot.i64ExpireTime = lpMsg->Item[i].i64ExpireTime;

		if (time(NULL) >= Slot.i64ExpireTime)
		{
			Slot.btExpired = 1;
		}

		iCount++;
	}

	g_Log.Add("[RestoreItem] [%s][%s] DB load count: %d", lpObj->AccountID, lpObj->Name, iCount);

	// dump 14047F4F7..14047FBE2: the removed / expired items (RI_EX_L, the others RI_LOAD in the item log) are counted apart
	int iExpiredCount = 0;

	for (int i = 0; i < MAX_RESTORE_ITEM; i++)
	{
		USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[i];

		if (Slot.Item.IsItem() == TRUE && (Slot.btRemoved == 1 || Slot.btExpired == 1))
		{
			iExpiredCount++;
		}
	}

	g_Log.Add("[RestoreItem] [%s][%s] After count that delete expired item : (%d) - (%d) = (%d)", lpObj->AccountID, lpObj->Name, iCount, iExpiredCount,
		iCount - iExpiredCount);

	lpObj->m_PlayerData->m_bRestoreItemLoaded = true;	// dump 14047FBE7
}

// S22 dump 14047FC50: saved with the character. Connected player with the list loaded and the feature on (14047FD87); a
// removed or expired slot that still holds its item is saved as expired (14047FF90 -> 1404803F3, RI_EX_S)
void CCancelItemSale::GDReqSaveSoldItemList(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[RestoreItem] GDReqSaveRestoreItemListInven error. user object is null.");
		return;
	}

	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		g_Log.Add("[RestoreItem] GDReqSaveRestoreItemListInven error. user index is not valid. (%d)", lpObj->m_Index);
		return;
	}

	if (gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		g_Log.Add("[RestoreItem] GDReqSaveRestoreItemListInven error. Not Connected user. (%d)(%d)(Connected: %d)", lpObj->m_Index, lpObj->Type, lpObj->Connected);
		return;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_bRestoreItemLoaded == false)
	{
		g_Log.Add("[RestoreItem] [%s][%s] GDReqSaveRestoreItemListInven - Restore inventory list is not loaded. (%d)", lpObj->AccountID, lpObj->Name, 0);
		return;
	}

	if (g_ConfigRead.data.common.CancelItemSaleEnable == false)
	{
		g_Log.Add("[RestoreItem] Restore item feature flag is OFF (%d)", 0);
		g_Log.Add("[RestoreItem] [%s][%s] GDReqSaveRestoreItemListInven - Not save restoreItem info.", lpObj->AccountID, lpObj->Name);
		return;
	}

	SDHP_REQ_RESTORE_ITEM_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x6F, 0x01, sizeof(pMsg));
	pMsg.iIndex = lpObj->m_Index;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);

	time_t tCurrent = time(NULL);
	int iItemCount = 0;

	for (int i = 0; i < MAX_RESTORE_ITEM; i++)
	{
		USER_RESTORE_ITEM & Slot = lpObj->m_PlayerData->m_RestoreItem[i];

		if (Slot.Item.IsItem() == TRUE)
		{
			if (tCurrent >= Slot.i64ExpireTime || Slot.btRemoved == 1)
			{
				Slot.btExpired = 1;
			}

			iItemCount++;
		}

		pMsg.Item[i].btRemoved = Slot.btRemoved;
		pMsg.Item[i].btExpired = Slot.btExpired;
		pMsg.Item[i].dwPrice = Slot.dwPrice;
		pMsg.Item[i].i64ExpireTime = Slot.i64ExpireTime;
		ItemByteConvert32(pMsg.Item[i].dbItem, &Slot.Item, 1);
	}

	g_Log.Add("[RestoreItem] [%s][%s] Restore item list save complete. (ItemCnt: %d)", lpObj->AccountID, lpObj->Name, iItemCount);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

