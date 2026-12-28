//////////////////////////////////////////////////////////////////////
// EnchantItemMix.cpp
#include "stdafx.h"
#include "ItemUpgradeRestriction.h"
#include "AbilityCard.h"
#include "ItemRestriction.h"
#include "EnchantItemMix.h"
#include "AnniversaryEvent.h"
#include "WingCoreSystem.h"
#include "LuckyItemManager.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "DSProtocol.h"
#include "MapServerManager.h"
#include "CastleSiegeSync.h"
#include "configread.h"
#include "WingGradedOption.h"
#include "EarringAttribute.h"
#include "ItemSocketOptionSystem.h"
#include "ItemOptionTypeMng.h"
#include "VipSys.h"
#include "MasteryItem.h"
#include "LegendaryItem.h"
#include "PentagramSystem.h"
#include "SetItemOption.h"
#include "ObjCalCharacter.h"
#include "ItemSystemFor380.h"
#include "JewelOfHarmonySystem.h"
#include "CollectItemCount.h"

CEnchantItemMix g_EnchantItemMix;

// dump CEnchantItemMix constructor 1404A05xx (ymmword_140A752A0..)
static const int s_WingTable[92] =
{
	-1, -1,
	6566, 6567, 6568, 6569, 6570, 6571, 6572, 6573, 6566, 6567, 6566, 6301, 6566, 6319, 6566, 6319,	// 2: bound 2nd wings by class
	6574, 6575, 6576, 6577, 6578, 6579, 6580, 6581, 6612, 6617, 6640, 6303, 6172, 6321, 6339, 10754,	// 18: bound 3rd wings by class
	6181, 6180, 6182, 6183, 6184, 6187, 6194, 6414, 6611, 6616, 6633, 6302, 6171, 6320, 6338, 10753,	// 34: 3rd wings
	6558, 6559, 6560, 6561, 6562, 6563, 6564, 6565, 6613, 6618, 6634, 6304, 6296, 6322, 6340, 10755,	// 50: 4th wings
	6324, 6325, 6326, 6327, 6328, 6329, 6330, 6331, 6332, 6333, 6334, 6335, 6336, 6337, 6342, 10757,	// 66: 5th wings
	6838, 6839, 6840, 6841, 6842, 6843, 6844, 6845, 6846, 6847	// 82: wing cores
};

CEnchantItemMix::CEnchantItemMix()
{
	memcpy(this->m_iWingTable, s_WingTable, sizeof(this->m_iWingTable));
	memset(this->m_bWingForClass, 0, sizeof(this->m_bWingForClass));
	this->m_iWing2MaxRate = 100;
	this->m_iWing2LuckRate = 20;
	this->m_iWing25MaxRate = 60;
	this->m_iWing25LuckRate = 20;
	this->m_iFeatherWing3MaxRate = 40;
	this->m_iRelicWing3MaxRate = 24;
	this->m_iWing3LuckRate = 10;
	this->m_iFeatherWing4MaxRate = 40;
	this->m_iRelicWing4MaxRate = 24;
	this->m_iWing4LuckRate = 5;
	this->m_iRelicWing5MaxRate = 24;
	this->m_iWing5LuckRate = 0;
	this->m_iConquerorWingMinExc = 1;
	this->m_iConquerorWingMaxExc = 2;
	this->m_iTalismanMaxPercent = 10;
	this->m_iDevilSquareInvitationRate = 85;
	this->m_iBloodCastleInvitationRate = 85;
	this->m_iIllusionTempleInvitationRate = 85;
}

void CEnchantItemMix::LoadConfig()
{
	char * szFile = g_ConfigRead.GetPath("ChaosBox.ini");

	for (int i = 2; i <= 5; i++)
	{
		char szKey[64];

		sprintf(szKey, "Wing%dCreateWingForClass", i);
		this->m_bWingForClass[i] = GetPrivateProfileInt("Wings", szKey, 0, szFile) == 1;
	}

	this->m_iWing2MaxRate = GetPrivateProfileInt("Wings", "Wing2MixMaxRate", 100, szFile);	// defaults of the emulated ReadConfig
	this->m_iWing2LuckRate = GetPrivateProfileInt("Wings", "Wing2MixLuckRate", 20, szFile);
	this->m_iWing25MaxRate = GetPrivateProfileInt("Wings", "Wing25MixMaxRate", 60, szFile);
	this->m_iWing25LuckRate = GetPrivateProfileInt("Wings", "Wing25MixLuckRate", 20, szFile);
	this->m_iFeatherWing3MaxRate = GetPrivateProfileInt("Wings", "FeatherWing3MixMaxRate", 40, szFile);
	this->m_iRelicWing3MaxRate = GetPrivateProfileInt("Wings", "RelicWing3MixMaxRate", 24, szFile);
	this->m_iWing3LuckRate = GetPrivateProfileInt("Wings", "Wing3MixLuckRate", 10, szFile);
	this->m_iFeatherWing4MaxRate = GetPrivateProfileInt("Wings", "FeatherWing4MixMaxRate", 40, szFile);
	this->m_iRelicWing4MaxRate = GetPrivateProfileInt("Wings", "RelicWing4MixMaxRate", 24, szFile);
	this->m_iWing4LuckRate = GetPrivateProfileInt("Wings", "Wing4MixLuckRate", 5, szFile);
	this->m_iRelicWing5MaxRate = GetPrivateProfileInt("Wings", "RelicWing5MixMaxRate", 24, szFile);
	this->m_iWing5LuckRate = GetPrivateProfileInt("Wings", "Wing5MixLuckRate", 0, szFile);
	this->m_iConquerorWingMinExc = GetPrivateProfileInt("Wings", "ConquerorWingMinExcOption", 1, szFile);
	this->m_iConquerorWingMaxExc = GetPrivateProfileInt("Wings", "ConquerorWingMaxExcOption", 2, szFile);

	// dump 1403822A5..1403822C1 (ReadGameEtcInfo, the two values as bytes): a min over the max stops the server
	if ((BYTE)this->m_iConquerorWingMinExc > (BYTE)this->m_iConquerorWingMaxExc)
	{
		g_Log.MsgBox("ConquerorWingMinExcOption and ConquerorWingMaxExcOption are improperly configured.");
		ExitProcess(1);
	}
	this->m_iTalismanMaxPercent = GetPrivateProfileInt("Common", "TOLMaxPercent", 10, szFile);
	// the reader is virtualized: suite defaults
	this->m_iDevilSquareInvitationRate = (BYTE)GetPrivateProfileInt("EventMixes", "DevilSquareInvitation", 85, szFile);
	this->m_iBloodCastleInvitationRate = (BYTE)GetPrivateProfileInt("EventMixes", "BloodCastleInvitation", 85, szFile);
	this->m_iIllusionTempleInvitationRate = (BYTE)GetPrivateProfileInt("EventMixes", "IllusionTempleInvitation", 85, szFile);

	static const char * s_Category[4] = { "Normal", "Enhanced", "Socket", "Pentagram" };

	for (int c = 0; c < 4; c++)
	{
		char szKey[64];

		for (int l = 0; l < 6; l++)
		{
			sprintf(szKey, "Mix%dRate_%s", 10 + l, s_Category[c]);
			this->m_iPlusItemRate[c][l] = GetPrivateProfileInt("PlusItemLevel", szKey, 50, szFile);
		}

		sprintf(szKey, "MixAddLuckRate_%s", s_Category[c]);
		this->m_iPlusItemLuckRate[c] = GetPrivateProfileInt("PlusItemLevel", szKey, 25, szFile);

		// mix.bmd 1.21.28.0 (2002..2024): 60% normal, 50% excellent / ancient / 380 / socket, +25% luck; 60% pentagram without luck
		sprintf(szKey, "SoulRate_%s", s_Category[c]);
		this->m_iSoulRate[c] = GetPrivateProfileInt("PlusItemLevel", szKey, (c == 0 || c == 3) ? 60 : 50, szFile);

		sprintf(szKey, "SoulAddLuckRate_%s", s_Category[c]);
		this->m_iSoulLuckRate[c] = GetPrivateProfileInt("PlusItemLevel", szKey, (c == 3) ? 0 : 25, szFile);

		sprintf(szKey, "PlusItemMix15ResultNotice_%s", s_Category[c]);
		this->m_bPlusItem15Notice[c] = GetPrivateProfileInt("Common", szKey, 1, szFile) == 1;	// emulated ReadConfig: default 1 (+0x1A09..0x1A0C)
	}

	this->m_iLegendaryStageUpRate = GetPrivateProfileInt("LegendaryItem", "StageUpMixRate", 50, szFile);
	this->m_iLegendaryLevelUpRate = GetPrivateProfileInt("LegendaryItem", "LevelUpMixRate", 50, szFile);
	this->m_iLegendaryStageUpEliteRate = GetPrivateProfileInt("LegendaryItem", "StageUpEliteMixRate", 60, szFile);
	this->m_iLegendaryLevelUpEliteRate = GetPrivateProfileInt("LegendaryItem", "LevelUpEliteMixRate", 60, szFile);
}

// S22 IGC.GameServer_R_dump.exe sub_14049F100: MasteryItemMixInventory.xml; the dump keeps 4500 materials and 4500 mixes in file order
// (an overflow stops that list with a message box), ours by ID
void CEnchantItemMix::LoadMasteryMix(LPSTR szFile)
{
	this->m_mapMasteryMaterial.clear();
	this->m_mapMasteryMix.clear();
	this->m_mapMasteryRandom.clear();
	this->m_iAncientHeroSoulLuckRate = 50;
	this->m_iNoAncientHeroSoulLuckRate = 5;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[MixMasteryInventory] MixMasteryItemInventory Script file Load failed. (%s) (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("MasteryItemMixInventory");
	int iCount = 0;

	for (pugi::xml_node node = main.child("CombinationMaterials").child("Material"); node; node = node.next_sibling())
	{
		if (iCount > 4499)	// dump 14049F347
		{
			g_Log.MsgBox("[ERROR] MAX MixMasteryItemInventory Meterial Info Data Overflow! [%d]", iCount);
			break;
		}

		iCount++;

		MASTERY_MIX_MATERIAL Material;

		Material.iItemCode = ITEMGET(node.attribute("Cat").as_int(0), node.attribute("Index").as_int(0));
		Material.iMinLevel = node.attribute("MinLevel").as_int(0);
		Material.iMaxLevel = node.attribute("MaxLevel").as_int(15);
		Material.iOption = node.attribute("Option").as_int(0);
		Material.iDurability = node.attribute("Durability").as_int(0);
		Material.iType = node.attribute("Type").as_int(0);

		this->m_mapMasteryMaterial[node.attribute("ID").as_int(-1)] = Material;
	}

	pugi::xml_node result = main.child("CombinationResult");

	this->m_iAncientHeroSoulLuckRate = result.attribute("AncientHeroSoulLuckRate").as_int(50);
	this->m_iNoAncientHeroSoulLuckRate = result.attribute("NoAncientHeroSoulLuckRate").as_int(5);

	iCount = 0;

	for (pugi::xml_node node = result.child("Mix"); node; node = node.next_sibling())
	{
		if (iCount > 4499)	// dump 14049F8A1
		{
			g_Log.MsgBox("[ERROR] MAX MixMasteryItemInventory_Result_Success Info Data Overflow! [%d]", iCount);
			break;
		}

		iCount++;

		MASTERY_MIX_DATA Mix;

		Mix.iID = node.attribute("ID").as_int(-1);
		Mix.iRandomID = node.attribute("RandomID").as_int(-1);
		Mix.iItemCode = ITEMGET(node.attribute("Cat").as_int(0), node.attribute("Index").as_int(0));
		Mix.iLevel = node.attribute("Level").as_int(0);
		Mix.iOptKeepType = node.attribute("OptKeepType").as_int(0);
		Mix.iUpgradeOptMaxCnt = 0;

		// dump 14049F54C: only an earring result reads UpgradeOptMaxCnt (default 3, outside 1..5 and not -1 it is 3)
		if (g_EarringAttribute.IsEarring(Mix.iItemCode) == true)
		{
			Mix.iUpgradeOptMaxCnt = node.attribute("UpgradeOptMaxCnt").as_int(3);

			if ((Mix.iUpgradeOptMaxCnt < 1 || Mix.iUpgradeOptMaxCnt > 5) && Mix.iUpgradeOptMaxCnt != -1)
			{
				Mix.iUpgradeOptMaxCnt = 3;
			}
		}
		Mix.iSuccessRate = node.attribute("SuccessRate").as_int(0);
		Mix.iMoney = node.attribute("Money").as_int(0);

		for (int i = 0; i < MAX_MASTERY_MIX_MATERIAL; i++)
		{
			char szAttr[32];

			sprintf(szAttr, "MaterialID%d", i + 1);
			Mix.iMaterialID[i] = node.attribute(szAttr).as_int(-1);
			sprintf(szAttr, "MaterialCnt%d", i + 1);
			Mix.iMaterialCnt[i] = node.attribute(szAttr).as_int(0);
		}

		this->m_mapMasteryMix[Mix.iID] = Mix;
	}

	for (pugi::xml_node node = main.child("RandomCombinationResult").child("Result"); node; node = node.next_sibling())
	{
		std::vector<MASTERY_MIX_RANDOM_ITEM> & vtItem = this->m_mapMasteryRandom[node.attribute("ID").as_int(-1)];

		for (pugi::xml_node item = node.child("Item"); item; item = item.next_sibling())
		{
			MASTERY_MIX_RANDOM_ITEM Item;

			Item.iItemCode = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
			Item.iRate = item.attribute("Rate").as_int(1);
			vtItem.push_back(Item);
		}
	}

	g_Log.Add("[EnchantItemMix] %s loaded (Materials:%d Mixes:%d)", szFile, this->m_mapMasteryMaterial.size(), this->m_mapMasteryMix.size());
}

CEnchantItemMix::~CEnchantItemMix()
{
}

// E8:03 dump 1404A0890: from the Chaos Machine window
void CEnchantItemMix::CGReqEnchantItemMixOpen(int aIndex)
{
	if (gObjIsConnectedGP(aIndex) == FALSE)
	{
		g_Log.AddC(TColor::Red, "error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != 7)
	{
		return;
	}

	GSProtocol.CGChaosBoxUseEnd(aIndex);

	lpObj->m_IfState.use = 1;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.type = ENCHANT_MIX_IFSTATE;

	g_Log.Add("[%s][%s] Open Enchant Item Mix", lpObj->AccountID, lpObj->Name);

	GSProtocol.GCAnsCsMapSvrTaxInfo(aIndex, 1, g_CastleSiegeSync.GetTaxRateChaos(aIndex));
}

// E8:04 dump 1404A0990
void CEnchantItemMix::CGReqEnchantItemMixClose(int aIndex)
{
	if (gObjIsConnectedGP(aIndex) == FALSE)
	{
		g_Log.AddC(TColor::Red, "error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != ENCHANT_MIX_IFSTATE)
	{
		return;
	}

	lpObj->m_IfState.use = 0;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.type = 0;

	g_Log.Add("[%s][%s] Close Enchant Item Mix", lpObj->AccountID, lpObj->Name);
}

void CEnchantItemMix::GCSendResult(int aIndex, BYTE btResult)
{
	PMSG_ANS_ENCHANT_ITEM_MIX pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xE8, 0x01, sizeof(pMsg));
	pMsg.btResult = btResult;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if (btResult != ENCHANT_MIX_SUCCESS)	// a refused mix left no trace in the log
	{
		g_Log.Add("[EnchantItemMix] [%s][%s] Result:[%d]", gObj[aIndex].AccountID, gObj[aIndex].Name, btResult);
	}
}

// E8:01 dump CGReqEnchantItemMixButtonClick 14049FDF0
void CEnchantItemMix::CGReqEnchantItemMixButtonClick(PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || GSProtocol.PacketCheckTime(aIndex) == FALSE)
	{
		return;
	}

	if (gObjIsConnectedGP(aIndex) == FALSE)
	{
		g_Log.AddC(TColor::Red, "error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->ChaosLock == TRUE)
	{
		g_Log.Add("[%s][%s] Already Used Chaos", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,11), aIndex, 1);
		return;
	}

	if (lpObj->m_PlayerData->m_bSecurityCheck == false)
	{
		g_Log.AddC(TColor::Red, "[SECURITY LOCK] WARNING: (%s)(%s) ILLEGAL USE ENCHANTITEMMIX WITH SECURITY LOCK ON", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[%s][%s] is Already Opening PShop, EnchantItemMix Failed", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,112), aIndex, 1);
		return;
	}

	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		g_Log.Add("[CGReqEnchantItemMixButtonClick] MapServerMove User. Can't EnchantItemMix. return!! [%s]", lpObj->AccountID);
		return;
	}

	if (lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != ENCHANT_MIX_IFSTATE)
	{
		g_Log.Add("[CGReqEnchantItemMixButtonClick] Not in EnchantItemMix IfState. Can't EnchantItemMix. return!! [%s]", lpObj->AccountID);
		return;
	}

	// dump 14049FF84: restricted main item, mixes 2001..2003 follow [Allow] UseJewel, the others ChaosMachine
	if (lpMsg->btMainPos < INVENTORY_SIZE)
	{
		bool bAllow = (lpMsg->iMixID >= 2001 && lpMsg->iMixID <= 2003) ? g_ItemRestriction.m_bAllowUseJewel : g_ItemRestriction.m_bAllowChaosMachine;

		if (g_ItemRestriction.IsBlocked(lpObj, &lpObj->pInventory[lpMsg->btMainPos], bAllow) == true)
		{
			return;
		}
	}

	g_Log.Add("[EnchantItemMix] [%s][%s] Request MixType:[%d] Pos:[%d] Materials:[%d]", lpObj->AccountID, lpObj->Name, lpMsg->iMixID,
		lpMsg->btMainPos, lpMsg->btItemCount);

	// not in the dump: its mix functions return without an answer for a worn out item (durability 0), the player only sees that
	// the button does nothing. A pentagram may be at 0, and feathers, wing cores and their patterns have no durability at all (ItemList 0)
	if (lpMsg->btMainPos < MAIN_INVENTORY_SIZE && lpObj->pInventory[lpMsg->btMainPos].IsItem() == TRUE &&
		(ItemAttribute[lpObj->pInventory[lpMsg->btMainPos].m_Type].Durability > 0 || ItemAttribute[lpObj->pInventory[lpMsg->btMainPos].m_Type].MagicDurability > 0) &&
		lpObj->pInventory[lpMsg->btMainPos].m_Durability < 1.0f && g_PentagramSystem.IsPentagramItem(&lpObj->pInventory[lpMsg->btMainPos]) == false)
	{
		GSProtocol.GCServerMsgStringSend("This item is worn out, repair it first.", aIndex, 1);
		this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	MASTERY_MIX_DATA * lpMasteryMix = this->GetMasteryMix(lpMsg->iMixID);

	// dump: each mix function bounds the WORD at +13 as its first check (silent return): 2500 the mastery mixes (1404ACE13), 6 the
	// 4th / 5th wing material mixes 2009 / 2011 (1404A6CA0 / 1404A9EE0), 25 the elite card mixes (1404ABD16), 50 the skill card mix
	// (1404AC256), 5 the others (mix 77 wants 1, checked by MasterySetIngredientMix)
	int iMaxUnkD = 5;

	if (lpMasteryMix != NULL)
	{
		iMaxUnkD = 2500;
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_FOURTH_WING_MATERIAL || lpMsg->iMixID == ENCHANT_MIX_FIFTH_WING_MATERIAL)
	{
		iMaxUnkD = 6;
	}
	else if (lpMsg->iMixID >= 3006 && lpMsg->iMixID <= 3008)
	{
		iMaxUnkD = 25;
	}
	else if (lpMsg->iMixID == 3009)
	{
		iMaxUnkD = 50;
	}

	// the material list count is not bounded by the dump; guard: the list holds MAX_ENCHANT_MIX_ITEM entries
	if (lpMsg->btItemCount > MAX_ENCHANT_MIX_ITEM || lpMsg->wUnkD > iMaxUnkD)
	{
		return;
	}

	// dump 1404B0480: the mixes of MasteryItemMixInventory.xml come first
	if (lpMasteryMix != NULL)
	{
		this->MasteryItemMix(lpObj, lpMsg, lpMasteryMix);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_WINGCORE)
	{
		this->WingCoreMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_MASTERY_SET_INGREDIENT)
	{
		this->MasterySetIngredientMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == 3138 || lpMsg->iMixID == 4004 || lpMsg->iMixID == 4279)	// 4277..4280: Dominion, new in the 1.21.28.0 client
	{
		this->LegendaryItemMix(lpObj, lpMsg, false, false);	// dump 1404AE540
	}
	else if (lpMsg->iMixID == 3139 || lpMsg->iMixID == 4005 || lpMsg->iMixID == 4280)
	{
		this->LegendaryItemMix(lpObj, lpMsg, false, true);	// dump 1404AF5E0
	}
	else if (lpMsg->iMixID == 4000 || lpMsg->iMixID == 4002 || lpMsg->iMixID == 4277)
	{
		this->LegendaryItemMix(lpObj, lpMsg, true, false);	// dump 1404AED20
	}
	else if (lpMsg->iMixID == 4001 || lpMsg->iMixID == 4003 || lpMsg->iMixID == 4278)
	{
		this->LegendaryItemMix(lpObj, lpMsg, true, true);	// dump 1404AFCA0
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_CHAOS_WEAPON)
	{
		this->ChaosWeaponMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_FIRST_WING)
	{
		this->FirstWingMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_SECOND_WING)
	{
		this->SecondWingMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_FIRST_WING_MATERIAL || lpMsg->iMixID == ENCHANT_MIX_SECOND_WING_MATERIAL ||
		lpMsg->iMixID == ENCHANT_MIX_THIRD_WING_MATERIAL || lpMsg->iMixID == ENCHANT_MIX_FOURTH_WING_MATERIAL ||
		lpMsg->iMixID == ENCHANT_MIX_FIFTH_WING_MATERIAL)
	{
		this->WingMaterialMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_THIRD_WING || lpMsg->iMixID == ENCHANT_MIX_FEATHER_THIRD_WING ||
		lpMsg->iMixID == ENCHANT_MIX_FOURTH_WING || lpMsg->iMixID == ENCHANT_MIX_FEATHER_FOURTH_WING || lpMsg->iMixID == ENCHANT_MIX_FIFTH_WING)
	{
		this->UpperWingMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_BOUND_SECOND_WING || lpMsg->iMixID == ENCHANT_MIX_BOUND_THIRD_WING)
	{
		this->BoundWingMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_EVENT_WING)
	{
		this->EventWingMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_MONSTER_WING)
	{
		this->MonsterWingMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID == 2001 || lpMsg->iMixID == 2013 || lpMsg->iMixID == 2015 || lpMsg->iMixID == 2017 || lpMsg->iMixID == 2019 ||
		lpMsg->iMixID == 2021)
	{
		this->JewelLevelMix(lpObj, lpMsg, false);	// dump 1404A2B60
	}
	else if (lpMsg->iMixID == 2002 || lpMsg->iMixID == 2003 || lpMsg->iMixID == 2014 || lpMsg->iMixID == 2016 || lpMsg->iMixID == 2018 ||
		lpMsg->iMixID == 2020 || lpMsg->iMixID == 2022 || lpMsg->iMixID == 2023 || lpMsg->iMixID == 2024)
	{
		this->JewelLevelMix(lpObj, lpMsg, true);	// dump 1404A30A0
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_10 || lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_11 || lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_12 ||
		lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_13 || lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_14 || lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_15)
	{
		this->PlusItemLevelMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID >= ENCHANT_MIX_WINGCORE_LEVELUP && lpMsg->iMixID < ENCHANT_MIX_WINGCORE_LEVELUP + MAX_WINGCORE_LEVEL)
	{
		this->WingCoreLevelUpMix(lpObj, lpMsg);
	}
	else if (lpMsg->iMixID >= 3001 && lpMsg->iMixID <= 3010)
	{
		this->AbilityCardMix(lpObj, lpMsg);
	}
	// dump 14049FDF0: an unknown mix id returns without an answer
}

// zen with the castle siege tax (dump 14032D790 / 14032D860)
bool CEnchantItemMix::PayMixMoney(LPOBJ lpObj, int iMoney)
{
	int iTax;

	if (this->CheckMixMoney(lpObj, iMoney, iTax) == false)
	{
		return false;
	}

	this->TakeMixMoney(lpObj, iTax);
	return true;
}

// ChaosMoney = zen + castle siege tax (dump 14032D790); false = not enough zen
bool CEnchantItemMix::CheckMixMoney(LPOBJ lpObj, int iMoney, int & iTax)
{
	iTax = (int)((__int64)iMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100);

	if (iTax < 0)
	{
		iTax = 0;
	}

	lpObj->ChaosMoney = iMoney + iTax;

	if (lpObj->ChaosMoney < 0)
	{
		lpObj->ChaosMoney = 0;
	}

	return lpObj->m_PlayerData->Money >= lpObj->ChaosMoney;
}

// pays ChaosMoney, the tax goes to the castle (dump 14032D860)
void CEnchantItemMix::TakeMixMoney(LPOBJ lpObj, int iTax)
{
	lpObj->m_PlayerData->Money -= lpObj->ChaosMoney;
	g_CastleSiegeSync.AddTributeMoney(iTax);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
}

// dump 1404A1010
bool CEnchantItemMix::RollMix(LPOBJ lpObj)
{
	lpObj->ChaosSuccessRate = g_ExtendedOptionSystem.GetMixSuccessRate(lpObj, lpObj->ChaosSuccessRate);	// extended option 49

	if (lpObj->ChaosSuccessRate > 100)
	{
		lpObj->ChaosSuccessRate = 100;
	}
	else if (lpObj->ChaosSuccessRate < 0)
	{
		lpObj->ChaosSuccessRate = 0;
	}

	return (rand() % 100 + 1) <= lpObj->ChaosSuccessRate;
}

// every mix of the dump counts its materials with 1406925F0(aIndex, item, -1, 0) (calls 1404A18EF..1404AFDDC): any level, slots 0..203,
// the stacks by their durability and the Horn Crystals by their collect count
int CEnchantItemMix::GetItemCount(LPOBJ lpObj, int iItemCode)
{
	return gObjGetItemCountInIventory(lpObj->m_Index, iItemCode / MAX_SUBTYPE_ITEMS, iItemCode % MAX_SUBTYPE_ITEMS, -1);
}

// the client lists the materials it put in the window
bool CEnchantItemMix::IsListed(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int iItemCode)
{
	for (int i = 0; i < lpMsg->btItemCount; i++)
	{
		int iPos = lpMsg->Item[i].btPos;

		if (iPos < MAIN_INVENTORY_SIZE && lpObj->pInventory[iPos].IsItem() == TRUE && lpObj->pInventory[iPos].m_Type == iItemCode)
		{
			return true;
		}
	}

	return false;
}

// amount of a material the player put in the window (entry +5)
// every listed slot (0..203) holding the item adds the count of the whole inventory (dump 1404AB8B0, 1404AAC40, 1404AB2E0): a material
// listed twice counts twice
int CEnchantItemMix::GetListedInventoryCount(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int iItemCode)
{
	int iCount = 0;

	for (int i = 0; i < lpMsg->btItemCount; i++)
	{
		int iPos = lpMsg->Item[i].btPos;

		if (iPos < MAIN_INVENTORY_SIZE && lpObj->pInventory[iPos].m_Type == iItemCode)
		{
			iCount += this->GetItemCount(lpObj, iItemCode);
		}
	}

	return iCount;
}

// the count of the whole inventory when a listed slot holds the item, else 0 (dump 1404A3FE0..1404A9EE0, 1404A9900)
int CEnchantItemMix::GetItemCountIfListed(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int iItemCode)
{
	return this->IsListed(lpObj, lpMsg, iItemCode) ? this->GetItemCount(lpObj, iItemCode) : 0;
}

int CEnchantItemMix::GetListedCount(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, int iItemCode)
{
	for (int i = 0; i < lpMsg->btItemCount; i++)
	{
		if (lpMsg->Item[i].btPos < MAIN_INVENTORY_SIZE && lpMsg->Item[i].iItemCode == iItemCode)
		{
			return lpMsg->Item[i].btCount;
		}
	}

	return 0;
}

// Talismans of Luck (14,53): more than owned fails, more than TOLMaxPercent is cut (text 820)
int CEnchantItemMix::GetTalismanCount(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, BYTE & btResult)
{
	int iCount = this->GetListedCount(lpObj, lpMsg, ITEMGET(14,53));

	btResult = ENCHANT_MIX_SUCCESS;

	if (iCount > this->GetItemCount(lpObj, ITEMGET(14,53)))
	{
		btResult = ENCHANT_MIX_TALISMAN_OVER;
		return 0;
	}

	if (iCount > this->m_iTalismanMaxPercent)
	{
		iCount = this->m_iTalismanMaxPercent;
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,820), iCount);
	}

	return iCount;
}

int CEnchantItemMix::GetWingFromTable(LPOBJ lpObj, int iTable, bool bForClass)
{
	int iIndex = bForClass ? lpObj->Class : rand() % WING_TABLE_SIZE;

	if (iIndex < 0 || iIndex >= WING_TABLE_SIZE)
	{
		return -1;
	}

	return this->m_iWingTable[iTable + iIndex];
}

// option +4 / +8 / +12 chances of the wing mixes (dump: rand % 4, then rand % iRange)
BYTE CEnchantItemMix::RollWingOption(int iChance1, int iChance2, int iChance3, int iRange)
{
	int iKind = rand() % 4;
	int iRoll = rand() % iRange;

	switch (iKind)
	{
		case 1: return (iRoll < iChance1) ? 1 : 0;
		case 2: return (iRoll < iChance2) ? 2 : 0;
		case 3: return (iRoll < iChance3) ? 3 : 0;
	}

	return 0;
}

// result created by the DataServer straight into the inventory (map 205, dump sub_1403B7980)
void CEnchantItemMix::CreateMixItem(LPOBJ lpObj, int iItemCode, int iLevel, BYTE btSkill, BYTE btLuck, BYTE btOption, BYTE btExcOption)
{
	SDHP_ITEMCREATE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0x52, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	pMsg.MapNumber = ITEMCREATE_ENCHANT_MIX;
	pMsg.Type = iItemCode;
	pMsg.Level = iLevel;
	pMsg.Dur = ItemGetDurability(iItemCode, iLevel, btExcOption, 0);
	pMsg.Op1 = btSkill;
	pMsg.Op2 = btLuck;
	pMsg.Op3 = btOption;
	pMsg.NewOption = btExcOption;
	pMsg.lootindex = lpObj->m_Index;
	memset(pMsg.SocketOption, 0xFF, sizeof(pMsg.SocketOption));

	if (g_WingCoreSystem.IsCoreWing(iItemCode) == true)
	{
		pMsg.SocketOption[0] = 0xFE;	// empty core slot
	}

	memset(pMsg.OptSlot, 0xFF, sizeof(pMsg.OptSlot));
	pMsg.unk31 = 0xFF;
	pMsg.iDropID = -1;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1404A0A50: log of the main item and of each listed material (PlusItemLevel, ChaosWeaponMix, First / Second wing and
// wing material mixes), before the mix starts
void CEnchantItemMix::LogMixItems(LPOBJ lpObj, const char * szMix, BYTE btMainPos, BYTE btItemCount, ENCHANT_MIX_ITEM * lpItems)
{
	for (int n = -1; n < (int)btItemCount; n++)
	{
		BYTE btPos = (n == -1) ? btMainPos : lpItems[n].btPos;

		if ((n == -1 && btPos >= MAIN_INVENTORY_SIZE) || (n != -1 && (lpItems == NULL || btPos >= INVENTORY_SIZE)))	// the dump checks only the main slot
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[btPos];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		BYTE ExOption[MAX_EXOPTION_SIZE];
		ItemIsBufExOption(ExOption, lpItem);

		g_Log.Add("[EnchantItemMix][%s] [%s][%s][%s] [%d,%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d] 380:[%d] HO:[%d,%d] Socket[%d,%d,%d,%d,%d]",
			szMix, lpObj->AccountID, lpObj->Name, (n == -1) ? "SourceItem" : "MaterialItem", btPos, lpItem->GetName(), lpItem->m_Level, lpItem->m_Option1, lpItem->m_Option2,
			lpItem->m_Option3, lpItem->m_Number, (int)lpItem->m_Durability, ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5],
			ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10], lpItem->m_SetOption, lpItem->m_ItemOptionEx >> 7,
			g_kJewelOfHarmonySystem.GetItemOptionLevel(lpItem), g_kJewelOfHarmonySystem.GetItemStrengthenOption(lpItem),
			g_SocketOptionSystem.GetSocketSlot(lpItem, 0), g_SocketOptionSystem.GetSocketSlot(lpItem, 1), g_SocketOptionSystem.GetSocketSlot(lpItem, 2),
			g_SocketOptionSystem.GetSocketSlot(lpItem, 3), g_SocketOptionSystem.GetSocketSlot(lpItem, 4));
	}
}

// rate + zen with tax, logs; false = not enough zen (result already sent)
bool CEnchantItemMix::StartMix(LPOBJ lpObj, int iMoney, int iRate, const char * szMix)
{
	lpObj->ChaosSuccessRate = (iRate > 100) ? 100 : iRate;

	g_Log.Add("[EnchantItemMix][%s] [%s][%s] EnchantItemMix need Zen : %d SuccessRate : %d", szMix, lpObj->AccountID, lpObj->Name, iMoney,
		lpObj->ChaosSuccessRate);

	if (this->PayMixMoney(lpObj, iMoney) == false)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_NOT_ENOUGH_ZEN);
		return false;
	}

	g_Log.Add("[EnchantItemMix][%s] Enchant Item Mix Start", szMix);
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404A36E0 (mix 1): +4 item with option and jewels -> Chaos Dragon Axe / Nature Bow / Lightning Staff.
// The main item needs 1 durability (1404A376B) and is refused when lucky (1404A3960) or bound (1404A3970 / 1404A3980, IsSetDropExcluded).
// Kept from ours: the set and socket items are refused too (the dump would turn them into a chaos weapon)
void CEnchantItemMix::ChaosWeaponMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE || lpObj->pInventory[iMainPos].m_Durability < 1.0f)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iMainPos];
	int iChaos = this->GetListedCount(lpObj, lpMsg, ITEMGET(12,15));
	int iBless = this->GetListedCount(lpObj, lpMsg, ITEMGET(14,13));
	int iSoul = this->GetListedCount(lpObj, lpMsg, ITEMGET(14,14));

	lpObj->ChaosLock = TRUE;

	if (this->GetItemCount(lpObj, ITEMGET(14,13)) < iBless || this->GetItemCount(lpObj, ITEMGET(14,14)) < iSoul ||
		this->GetItemCount(lpObj, ITEMGET(12,15)) < iChaos || lpItem->m_Level < 4 || lpItem->m_Option3 == 0 ||
		lpItem->IsSetItem() == TRUE || g_SocketOptionSystem.IsEnableSocketItem(lpItem) == true ||
		g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type) != FALSE || IsSetDropExcluded(lpItem->m_Type) == true)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	int iValue = (int)lpItem->m_BuyMoney + 100000 * iBless + 70000 * iSoul + 40000 * iChaos;
	int iRate = iValue / 20000;

	if (iRate > 100)
	{
		iRate = 100;
	}

	if (iRate == 0)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	this->LogMixItems(lpObj, "ChaosWeaponMix", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// 1404A3AB8

	if (this->StartMix(lpObj, iRate * 10000, iRate, "ChaosWeaponMix") == false)
	{
		return;
	}

	gObjDeleteItemCount(lpObj, ITEMGET(12,15), iChaos, "ChaosWeaponMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,13), iBless, "ChaosWeaponMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,14), iSoul, "ChaosWeaponMix");

	if (this->RollMix(lpObj) == true)
	{
		gObjInventoryDeleteItem(lpObj->m_Index, iMainPos);
		GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iMainPos, 1);

		int iChance = lpObj->ChaosSuccessRate / 5;
		int iLevel = rand() % 5;
		BYTE btSkill = (rand() % 100 + 1) <= iChance + 6;
		BYTE btLuck = (rand() % 100 + 1) <= iChance + 4;
		BYTE btOption = 0;

		switch (rand() % 3)
		{
			case 0: btOption = ((rand() % 100 + 1) <= iChance + 4) ? 3 : 0; break;
			case 1: btOption = ((rand() % 100 + 1) <= iChance + 8) ? 2 : 0; break;
			case 2: btOption = ((rand() % 100 + 1) <= iChance + 12) ? 1 : 0; break;
		}

		int iResult[3] = { ITEMGET(2,6), ITEMGET(4,6), ITEMGET(5,7) };

		this->CreateMixItem(lpObj, iResult[rand() % 3], iLevel, btSkill, btLuck, btOption, 0);

		g_Log.Add("[EnchantItemMix][ChaosWeaponMix][%s][%s] Mix Success %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
		return;
	}

	// failure: the item loses part of its skill / option / level
	if (lpItem->m_Option1 != 0 && (rand() & 1) == 0)
	{
		lpItem->m_Option1--;
	}

	if (lpItem->m_Option3 != 0 && (rand() & 1) == 0)
	{
		lpItem->m_Option3--;
	}

	if (lpItem->m_Level > 0)
	{
		lpItem->m_Level = rand() % lpItem->m_Level;
	}

	lpItem->m_Durability = ItemGetDurability(lpItem->m_Type, lpItem->m_Level, lpItem->IsExtItem(), lpItem->IsSetItem());
	lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
		lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMainPos);
	this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);

	g_Log.Add("[EnchantItemMix][ChaosWeaponMix][%s][%s] Mix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
		lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
	lpObj->ChaosLock = FALSE;
}

// mixes 2004 / 2005 / 2007 / 2009 / 2011 dump 1404A3FE0 / 1404A4B40 / 1404A5700 / 1404A6CA0 / 1404A9EE0: wing materials, always succeed
void CEnchantItemMix::WingMaterialMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iMainPos];
	int iKindB = ItemAttribute[lpItem->m_Type].ItemKindB;
	int iJewels = 0;	// chaos / bless / soul / creation
	int iMoney = 0;
	int iResult = -1;
	bool bOk = false;
	const char * szMix = "";

	lpObj->ChaosLock = TRUE;

	// dump 1404A4C40: every material counts (whole inventory) only when the client lists it
	switch (lpMsg->iMixID)
	{
		case ENCHANT_MIX_FIRST_WING_MATERIAL:
			szMix = "FirstWingMaterialMix";
			// dump 1404A3FE0: 1 durability (1404A4063), no lucky (1404A41E7) or bound (1404A41F7 / 1404A4207) chaos weapon
			bOk = (lpItem->m_Type == ITEMGET(2,6) || lpItem->m_Type == ITEMGET(4,6) || lpItem->m_Type == ITEMGET(5,7)) && lpItem->m_Level >= 4 &&
				lpItem->m_Option3 != 0 && lpItem->IsSetItem() == FALSE && g_SocketOptionSystem.IsSocketItem(lpItem) == false &&
				lpItem->m_Durability >= 1.0f && g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type) == FALSE && IsSetDropExcluded(lpItem->m_Type) == false &&
				this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(14,13)) >= 1 && this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(14,14)) >= 1 &&
				this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(12,15)) >= 1;
			iMoney = 10000;
			iResult = ITEMGET(20,114);
			break;

		case ENCHANT_MIX_SECOND_WING_MATERIAL:
			szMix = "SecondWingMaterialMix";
			bOk = iKindB == 23 && lpItem->m_Level >= 9 && lpItem->m_Option3 != 0 &&
				this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(13,14)) >= 1 && this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(12,15)) >= 1;
			iMoney = 5000000;
			iResult = ITEMGET(20,115);
			break;

		case ENCHANT_MIX_THIRD_WING_MATERIAL:
			szMix = "ThirdWingMaterialMix";
			bOk = (iKindB == 24 || iKindB == 26 || iKindB == 27) && lpItem->m_Level >= 9 && lpItem->m_Option3 != 0 &&
				this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(13,52)) >= 1;
			iJewels = 50;
			iMoney = 10000000;
			iResult = ITEMGET(20,116);
			break;

		case ENCHANT_MIX_FOURTH_WING_MATERIAL:
			szMix = "FourthWingMaterialMix";
			bOk = iKindB == 25 && lpItem->m_Level >= 13 && lpItem->m_Option3 != 0 &&
				this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(13,466)) >= 1 && this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(13,468)) >= 50;
			iJewels = 60;
			iMoney = 15000000;
			iResult = ITEMGET(20,117);
			break;

		case ENCHANT_MIX_FIFTH_WING_MATERIAL:
			szMix = "FifthWingMaterialMix";
			bOk = iKindB == 76 && lpItem->m_Level >= 13 && lpItem->m_Option3 != 0 &&
				this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(20,158)) >= 100 && this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(13,468)) >= 100;
			iJewels = 100;
			iMoney = 15000000;
			iResult = ITEMGET(20,118);
			break;
	}

	if (iJewels > 0 && (this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(12,15)) < iJewels || this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(14,13)) < iJewels ||
		this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(14,14)) < iJewels || this->GetItemCountIfListed(lpObj, lpMsg, ITEMGET(14,22)) < iJewels))
	{
		bOk = false;
	}

	if (bOk == false)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	if (lpMsg->iMixID == ENCHANT_MIX_FIRST_WING_MATERIAL || lpMsg->iMixID == ENCHANT_MIX_SECOND_WING_MATERIAL)	// 1404A4320 / 1404A4DEA, not in the third..fifth
	{
		this->LogMixItems(lpObj, szMix, lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);
	}

	if (this->StartMix(lpObj, iMoney, 100, szMix) == false)
	{
		return;
	}

	gObjInventoryDeleteItem(lpObj->m_Index, iMainPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iMainPos, 1);

	switch (lpMsg->iMixID)
	{
		case ENCHANT_MIX_FIRST_WING_MATERIAL:
			gObjDeleteItemCount(lpObj, ITEMGET(12,15), 1, szMix);
			gObjDeleteItemCount(lpObj, ITEMGET(14,13), 1, szMix);
			gObjDeleteItemCount(lpObj, ITEMGET(14,14), 1, szMix);
			break;
		case ENCHANT_MIX_SECOND_WING_MATERIAL:
			gObjDeleteItemCount(lpObj, ITEMGET(12,15), 1, szMix);
			gObjDeleteItemCount(lpObj, ITEMGET(13,14), 1, szMix);
			break;
		case ENCHANT_MIX_THIRD_WING_MATERIAL:
			gObjDeleteItemCount(lpObj, ITEMGET(13,52), 1, szMix);
			break;
		case ENCHANT_MIX_FOURTH_WING_MATERIAL:
			gObjDeleteItemCount(lpObj, ITEMGET(13,466), 1, szMix);
			gObjDeleteItemCount(lpObj, ITEMGET(13,468), 50, szMix);
			break;
		case ENCHANT_MIX_FIFTH_WING_MATERIAL:
			gObjDeleteItemCount(lpObj, ITEMGET(20,158), 100, szMix);
			gObjDeleteItemCount(lpObj, ITEMGET(13,468), 100, szMix);
			break;
	}

	if (iJewels > 0)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(12,15), iJewels, szMix);
		gObjDeleteItemCount(lpObj, ITEMGET(14,13), iJewels, szMix);
		gObjDeleteItemCount(lpObj, ITEMGET(14,14), iJewels, szMix);
		gObjDeleteItemCount(lpObj, ITEMGET(14,22), iJewels, szMix);
	}

	this->CreateMixItemEx(lpObj, iResult, 0, 1, 0, 0, 0, 0, 0, NULL, 0, NULL);	// dump 1404A4E58 / 1404A5B7A / 1404A7138: level 0, durability 1
	g_Log.Add("[EnchantItemMix][%s] [%s][%s] Mix Success Money : %d-%d", szMix, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
}

// mix 11 dump 1404A4490: material (20,114) + Chaos (12,404) -> 1st wings
void CEnchantItemMix::FirstWingMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	lpObj->ChaosLock = TRUE;

	int iChaos = this->GetListedCount(lpObj, lpMsg, ITEMGET(12,404));
	BYTE btTalisman = 0;
	int iTalisman = this->GetTalismanCount(lpObj, lpMsg, btTalisman);

	if (btTalisman != ENCHANT_MIX_SUCCESS)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, btTalisman);
		return;
	}

	if (this->GetItemCount(lpObj, ITEMGET(12,404)) < iChaos || lpObj->pInventory[iMainPos].m_Type != ITEMGET(20,114))
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	this->LogMixItems(lpObj, "FirstWingMix", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// 1404A4798

	if (this->StartMix(lpObj, 1000000, 5 * (iChaos + 4) + iTalisman, "FirstWingMix") == false)
	{
		return;
	}

	bool bSuccess = this->RollMix(lpObj);

	gObjDeleteItemCount(lpObj, ITEMGET(20,114), 1, "FirstWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(12,404), iChaos, "FirstWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,53), iTalisman, "FirstWingMix");

	if (bSuccess == false)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[EnchantItemMix][FirstWingMix] [%s][%s] Mix Fail %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate);
		return;
	}

	int iChance = lpObj->ChaosSuccessRate / 5;
	BYTE btSkill = (rand() % 100 + 1) <= iChance + 6;
	BYTE btLuck = (rand() % 100 + 1) <= iChance + 4;
	BYTE btOption = 0;

	switch (rand() % 3)
	{
		case 0: btOption = ((rand() % 100 + 1) <= iChance + 4) ? 3 : 0; break;
		case 1: btOption = ((rand() % 100 + 1) <= iChance + 8) ? 2 : 0; break;
		case 2: btOption = ((rand() % 100 + 1) <= iChance + 12) ? 1 : 0; break;
	}

	int iResult[7] = { ITEMGET(12,0), ITEMGET(12,1), ITEMGET(12,2), ITEMGET(12,41), ITEMGET(12,155), ITEMGET(12,173), ITEMGET(21,0) };

	this->CreateMixItem(lpObj, iResult[rand() % 7], 0, btSkill, btLuck, btOption, 0);
	g_Log.Add("[EnchantItemMix][FirstWingMix] [%s][%s] Mix Success %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate);
}

// mix 2006 dump 1404A4F80: material (20,115) + Chaos (12,405) -> 2nd wings
void CEnchantItemMix::SecondWingMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	lpObj->ChaosLock = TRUE;

	int iChaos = this->GetListedCount(lpObj, lpMsg, ITEMGET(12,405));
	BYTE btTalisman = 0;
	int iTalisman = this->GetTalismanCount(lpObj, lpMsg, btTalisman);

	if (btTalisman != ENCHANT_MIX_SUCCESS)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, btTalisman);
		return;
	}

	if (this->GetItemCount(lpObj, ITEMGET(12,405)) < iChaos || lpObj->pInventory[iMainPos].m_Type != ITEMGET(20,115))
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	int iRate = 5 * iChaos + 53;
	int iMaxRate = (g_VipSystem.GetWing2ndRate(lpObj) > 0) ? g_VipSystem.GetWing2ndRate(lpObj) : this->m_iWing2MaxRate;	// VIPSystem.xml Wing Second

	if (iRate > iMaxRate)
	{
		iRate = iMaxRate;
	}

	this->LogMixItems(lpObj, "SecondWingMix", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// 1404A52A1

	if (this->StartMix(lpObj, 10000000, iRate + iTalisman, "SecondWingMix") == false)
	{
		return;
	}

	bool bSuccess = this->RollMix(lpObj);

	gObjDeleteItemCount(lpObj, ITEMGET(20,115), 1, "SecondWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(12,405), iChaos, "SecondWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,53), iTalisman, "SecondWingMix");

	if (bSuccess == false)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[EnchantItemMix][SecondWingMix] [%s][%s] Mix Fail %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate);
		return;
	}

	static const int s_SecondWing[10] = { 6147, 6148, 6149, 6150, 6686, 6186, 6193, 6300, 6318, 6413 };
	int iWing = s_SecondWing[rand() % 10];

	if (this->m_bWingForClass[2] == true)
	{
		switch (lpObj->Class)
		{
			case 0: case 8: case 10: case 12: case 14: iWing = 6148; break;
			case 1: case 9: iWing = 6149; break;
			case 2: iWing = 6147; break;
			case 3: iWing = 6150; break;
			case 4: iWing = 6686; break;
			case 5: iWing = 6186; break;
			case 6: iWing = 6193; break;
			case 7: iWing = 6413; break;
			case 11: iWing = 6300; break;
			case 13: case 15: iWing = 6318; break;
		}
	}

	BYTE btLuck = (rand() % 100 + 1) <= this->m_iWing2LuckRate;
	int iRoll = rand() % 100;
	BYTE btOption = 0;

	switch (rand() % 3)
	{
		case 0: btOption = (iRoll < 4) ? 3 : 0; break;
		case 1: btOption = (iRoll < 10) ? 2 : 0; break;
		case 2: btOption = (iRoll < 20) ? 1 : 0; break;
	}

	BYTE btExc = 0;
	BYTE btSocket[MAX_SOCKET_OPTION];

	memset(btSocket, 0xFF, sizeof(btSocket));	// dump 1404A54AA

	if (rand() % 5 == 0)
	{
		g_ItemOptionTypeMng.MakeWingExcOptionCount(iWing, 1, btExc, btSocket);	// ExcellentOptions.xml Wings

		if ((rand() & 1) != 0)
		{
			btExc |= 0x20;
		}
	}

	// dump 1404A5538: the socket bytes of the excellent options go with the request
	this->CreateMixItemEx(lpObj, iWing, 0, 0, 0, btLuck, btOption, btExc, 0, btSocket, 0, NULL);
	g_Log.Add("[EnchantItemMix][SecondWingMix] [%s][%s] Mix Success %d Wing:%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, iWing);
}

// mixes 2008 / 39 / 2010 / 507 / 2012 dump 1404A5C60 / 1404A63A0 / 1404A7250 / 1404A7B80 / 1404AA490: 3rd / 4th / 5th wings
void CEnchantItemMix::UpperWingMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	int iMainItem = -1;
	int iChaosItem = ITEMGET(12,406);
	int iMaxRate = 0;
	int iLuckRate = 0;
	int iMoney = 15000000;	// 3rd wings (2008, 39): mix.bmd of the client 1.21.28.0, the dump takes 10000000
	int iJewels = 0;
	int iTable = WING_TABLE_THIRD;
	bool bForClass = false;
	const char * szMix = "";

	switch (lpMsg->iMixID)
	{
		case ENCHANT_MIX_THIRD_WING:
			szMix = "ThirdWingMix";
			iMainItem = ITEMGET(20,116);
			iMaxRate = (g_VipSystem.GetWing3rdRate(lpObj) > 0) ? g_VipSystem.GetWing3rdRate(lpObj) : this->m_iRelicWing3MaxRate;
			iLuckRate = this->m_iWing3LuckRate;
			bForClass = this->m_bWingForClass[3];
			break;
		case ENCHANT_MIX_FEATHER_THIRD_WING:
			szMix = "FeatherThirdWingMix";
			iMainItem = ITEMGET(13,53);
			iMaxRate = (g_VipSystem.GetFeatherOfCondorRate(lpObj) > 0) ? g_VipSystem.GetFeatherOfCondorRate(lpObj) : this->m_iFeatherWing3MaxRate;	// dump 1404A63A0 -> 1404B6790(3, 6)
			iLuckRate = this->m_iWing3LuckRate;
			iJewels = 30;
			bForClass = this->m_bWingForClass[3];
			break;
		case ENCHANT_MIX_FOURTH_WING:
			szMix = "FourthWingMix";
			iMainItem = ITEMGET(20,117);
			iMaxRate = (g_VipSystem.GetWing4Rate(lpObj) > 0) ? g_VipSystem.GetWing4Rate(lpObj) : this->m_iRelicWing4MaxRate;
			iLuckRate = this->m_iWing4LuckRate;
			iMoney = 20000000;
			iTable = WING_TABLE_FOURTH;
			bForClass = this->m_bWingForClass[4];
			break;
		case ENCHANT_MIX_FEATHER_FOURTH_WING:
			szMix = "FeatherFourthWingMix";
			iMainItem = ITEMGET(13,467);
			iMaxRate = (g_VipSystem.GetWing4FeatherRate(lpObj) > 0) ? g_VipSystem.GetWing4FeatherRate(lpObj) : this->m_iFeatherWing4MaxRate;	// dump 1404A7B80 -> 1404B6790(3, 8)
			iLuckRate = this->m_iWing4LuckRate;
			iMoney = 20000000;
			iJewels = 30;
			iTable = WING_TABLE_FOURTH;
			bForClass = this->m_bWingForClass[4];
			break;
		case ENCHANT_MIX_FIFTH_WING:
			szMix = "FifthWingMix";
			iMainItem = ITEMGET(20,118);
			iChaosItem = ITEMGET(12,99);
			iMaxRate = (g_VipSystem.GetWing5Rate(lpObj) > 0) ? g_VipSystem.GetWing5Rate(lpObj) : this->m_iRelicWing5MaxRate;
			iLuckRate = this->m_iWing5LuckRate;
			iMoney = 20000000;
			iTable = WING_TABLE_FIFTH;
			bForClass = this->m_bWingForClass[5];
			break;
	}

	lpObj->ChaosLock = TRUE;

	int iChaos = this->GetListedCount(lpObj, lpMsg, iChaosItem);
	BYTE btTalisman = 0;
	int iTalisman = this->GetTalismanCount(lpObj, lpMsg, btTalisman);

	if (btTalisman != ENCHANT_MIX_SUCCESS)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, btTalisman);
		return;
	}

	bool bOk = lpObj->pInventory[iMainPos].m_Type == iMainItem && this->GetItemCount(lpObj, iChaosItem) >= iChaos;

	if (iJewels > 0 && (this->GetItemCount(lpObj, ITEMGET(12,15)) < iJewels || this->GetItemCount(lpObj, ITEMGET(14,13)) < iJewels ||
		this->GetItemCount(lpObj, ITEMGET(14,14)) < iJewels || this->GetItemCount(lpObj, ITEMGET(14,22)) < iJewels))
	{
		bOk = false;
	}

	if (lpMsg->iMixID == ENCHANT_MIX_FEATHER_THIRD_WING && this->GetItemCount(lpObj, ITEMGET(13,52)) < 1)
	{
		bOk = false;
	}

	if (lpMsg->iMixID == ENCHANT_MIX_FEATHER_FOURTH_WING && (this->GetItemCount(lpObj, ITEMGET(13,466)) < 1 || this->GetItemCount(lpObj, ITEMGET(13,468)) < 50))
	{
		bOk = false;
	}

	if (bOk == false)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	// 4th wings: a wing selection item (ItemKindA 31, (21,...) 10603..10618) picks the wing
	int iSelectPos = -1;
	int iSelectWing = -1;

	if (iTable == WING_TABLE_FOURTH)
	{
		static const int s_SelectIndex[16] = { 1, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

		for (int i = 0; i < lpMsg->btItemCount; i++)
		{
			int iPos = lpMsg->Item[i].btPos;

			if (iPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iPos].IsItem() == FALSE || ItemAttribute[lpObj->pInventory[iPos].m_Type].ItemKindA != 31)
			{
				continue;
			}

			int iCode = lpObj->pInventory[iPos].m_Type;

			if (iCode >= 10603 && iCode <= 10618)
			{
				iSelectPos = iPos;
				iSelectWing = this->m_iWingTable[WING_TABLE_FOURTH + s_SelectIndex[iCode - 10603]];
			}
		}
	}

	int iRate = 5 * iChaos;

	if (iRate > iMaxRate)
	{
		iRate = iMaxRate;
	}

	// dump 1404A5F57 / 1404A6804 / 1404A7598 / 1404A8062 / 1404AA78D: a 0% rate answers result 7 and keeps the materials
	if (iRate + iTalisman <= 0)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	this->LogMixItems(lpObj, szMix, lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// dump 1404A5FA9 / 1404A6837 / 1404A8096

	if (this->StartMix(lpObj, iMoney, iRate + iTalisman, szMix) == false)
	{
		return;
	}

	bool bSuccess = this->RollMix(lpObj);

	gObjDeleteItemCount(lpObj, iMainItem, 1, szMix);
	gObjDeleteItemCount(lpObj, iChaosItem, iChaos, szMix);
	gObjDeleteItemCount(lpObj, ITEMGET(14,53), iTalisman, szMix);

	if (lpMsg->iMixID == ENCHANT_MIX_FEATHER_THIRD_WING)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(13,52), 1, szMix);
	}
	else if (lpMsg->iMixID == ENCHANT_MIX_FEATHER_FOURTH_WING)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(13,466), 1, szMix);
		gObjDeleteItemCount(lpObj, ITEMGET(13,468), 50, szMix);
	}

	if (iJewels > 0)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(12,15), iJewels, szMix);
		gObjDeleteItemCount(lpObj, ITEMGET(14,13), iJewels, szMix);
		gObjDeleteItemCount(lpObj, ITEMGET(14,14), iJewels, szMix);
		gObjDeleteItemCount(lpObj, ITEMGET(14,22), iJewels, szMix);
	}

	if (iSelectPos != -1)
	{
		gObjInventoryDeleteItem(lpObj->m_Index, iSelectPos);
		GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iSelectPos, 1);
	}

	if (bSuccess == false)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[EnchantItemMix][%s] [%s][%s] Mix Fail %d", szMix, lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate);
		return;
	}

	int iWing = (iSelectWing != -1) ? iSelectWing : this->GetWingFromTable(lpObj, iTable, bForClass);

	if (iWing == -1)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		lpObj->ChaosLock = FALSE;
		return;
	}

	BYTE btLuck = (rand() % 100 + 1) <= iLuckRate;
	BYTE btExc = 0;
	BYTE btWingSocket[MAX_SOCKET_OPTION];	// dump [rbp-0x80]: starts empty, carries the extra excellent options into ItemCreateEx (1404A6226)

	memset(btWingSocket, 0xFF, sizeof(btWingSocket));

	if (iTable == WING_TABLE_THIRD)
	{
		btExc = g_ItemOptionTypeMng.MakeRandomWingExcOption(iWing, btWingSocket);	// dump 1404A63A0 -> 1404DFF40 (OptionDropRate Wing)
	}

	if ((rand() & 1) != 0)
	{
		if (rand() % 1000 < 300)
		{
			btExc |= 0x20;
		}
	}
	else if (rand() % 1000 < 400)
	{
		btExc |= 0x10;
	}

	BYTE btOption = this->RollWingOption(120, 60, 30, 1000);

	if (g_WingGradedOption.IsGradedWing(iWing) == true)	// dump 1404A7B80: OptionMixCount graded options
	{
		BYTE btSocket[5];
		BYTE btOptSlot[3];

		memset(btSocket, 0xFF, sizeof(btSocket));
		memset(btOptSlot, 0xFF, sizeof(btOptSlot));

		if (g_WingCoreSystem.IsCoreWing(iWing) == true)
		{
			btSocket[0] = 0xFE;	// empty core slot
		}

		g_WingGradedOption.MakeMixOptions(iWing, btSocket, btOptSlot);
		this->CreateMixItemEx(lpObj, iWing, 0, 0, 0, btLuck, btOption, btExc, 0, btSocket, 0xFF, btOptSlot);
	}
	else
	{
		if (g_WingCoreSystem.IsCoreWing(iWing) == true)
		{
			btWingSocket[0] = 0xFE;	// empty core slot
		}

		this->CreateMixItemEx(lpObj, iWing, 0, 0, 0, btLuck, btOption, btExc, 0, btWingSocket, 0xFF, NULL);
	}
	g_Log.Add("[EnchantItemMix][%s] [%s][%s] Mix Success %d Wing:%d", szMix, lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, iWing);

	// Plugins\StatsSystem.xml wings created (dump 1404A6290 mix 2008, 1404A7A0A mix 2010, 1404AAB3A mix 2012; not the feather mixes 39 / 507)
	if (g_StatsSystem.IsEnable() == true)
	{
		if (lpMsg->iMixID == ENCHANT_MIX_THIRD_WING)
		{
			g_StatsSystem.AddCount(lpObj->m_Index, STATS_SECTION_WING3_MIX, 0);
		}
		else if (lpMsg->iMixID == ENCHANT_MIX_FOURTH_WING)
		{
			g_StatsSystem.AddCount(lpObj->m_Index, STATS_SECTION_WING4_MIX, 0);
		}
		else if (lpMsg->iMixID == ENCHANT_MIX_FIFTH_WING)
		{
			g_StatsSystem.AddCount(lpObj->m_Index, STATS_SECTION_WING5_MIX, 0);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404A85A0 / sub_1404A8AF0 (mixes 503 / 504): a wing + Bound scroll -> the bound wing of the class.
// The wing needs 1 durability (1404A862C / 1404A8B78) and must be usable by the class (CItem::IsClass, 1404A8721 / 1404A8C85); the
// excellent options come from OptionDropRate Wing (1404DFF40) with their extra socket bytes. Kept from ours: a class without a bound
// wing is refused before paying (the dump 1404A8E4C consumes the wing and the scroll and answers 0xFF)
void CEnchantItemMix::BoundWingMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE || lpObj->pInventory[iMainPos].m_Durability < 1.0f)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iMainPos];
	int iKindB = ItemAttribute[lpItem->m_Type].ItemKindB;
	bool bSecond = lpMsg->iMixID == ENCHANT_MIX_BOUND_SECOND_WING;
	int iScroll = bSecond ? ITEMGET(12,408) : ITEMGET(12,410);
	bool bKind = bSecond ? (iKindB == 23) : (iKindB == 24 || iKindB == 26 || iKindB == 27);
	const char * szMix = bSecond ? "BoundSecondWingMix" : "BoundThirdWingMix";

	lpObj->ChaosLock = TRUE;

	if (bKind == false || lpItem->IsClass(lpObj->Class, lpObj->m_PlayerData->DbClass) == FALSE || lpItem->m_Level < 9 || lpItem->m_Option3 == 0 ||
		this->GetItemCount(lpObj, iScroll) < 1)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	int iWing = this->GetWingFromTable(lpObj, bSecond ? WING_TABLE_BOUND_SECOND : WING_TABLE_BOUND_THIRD, true);

	if (iWing == -1)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	this->LogMixItems(lpObj, szMix, lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// dump 1404A8846 / 1404A8DB0

	// mix.bmd of the client 1.21.28.0: 100000 for the 2nd wings, 250000 for the 3rd wings and 1000000 when they are made out of a [Bound]
	// 2nd wing (the bound 2nd wings of the table); the dump takes 1000000 for every 3rd wing
	int iMoney = bSecond ? 100000 : 250000;

	for (int i = 0; bSecond == false && i < WING_TABLE_SIZE; i++)
	{
		if (this->m_iWingTable[WING_TABLE_BOUND_SECOND + i] == lpItem->m_Type)
		{
			iMoney = 1000000;
		}
	}

	if (this->StartMix(lpObj, iMoney, 100, szMix) == false)
	{
		return;
	}

	gObjInventoryDeleteItem(lpObj->m_Index, iMainPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iMainPos, 1);
	gObjDeleteItemCount(lpObj, iScroll, 1, szMix);

	BYTE btSkill = 0;
	BYTE btLuck = 0;
	BYTE btOption = 0;
	BYTE btExc = 0;
	BYTE btSocket[MAX_SOCKET_OPTION];	// dump [rsp+0x50]: starts empty, passed to ItemCreateEx (1404A8A1A / 1404A904B)

	memset(btSocket, 0xFF, sizeof(btSocket));

	if (bSecond == true)
	{
		btLuck = (rand() % 20) == 0;
		int iRoll = rand() % 100;

		switch (rand() % 3)
		{
			case 0: btOption = (iRoll < 50) ? 3 : 0; break;
			case 1: btOption = (iRoll < 70) ? 2 : 0; break;
			case 2: btOption = (iRoll < 85) ? 1 : 0; break;
		}

		if (rand() % 80 == 0)
		{
			btExc = g_ItemOptionTypeMng.MakeRandomWingExcOption(iWing, btSocket);	// dump 1404A89DE

			if ((rand() & 1) != 0)
			{
				btExc |= 0x20;
			}
		}
	}
	else
	{
		btSkill = (rand() % 85) == 0;
		btLuck = (rand() % 100 + 1) <= this->m_iWing3LuckRate;

		if (rand() % 10000 < 5)
		{
			btExc = g_ItemOptionTypeMng.MakeRandomWingExcOption(iWing, btSocket);	// dump 1404A8F06
		}

		if ((rand() & 1) != 0)
		{
			if (rand() % 1000 < 50)
			{
				btExc |= 0x20;
			}
		}
		else if (rand() % 10000 < 100)
		{
			btExc |= 0x10;
		}

		btOption = this->RollWingOption(20, 10, 15, 10000);
	}

	this->CreateMixItemEx(lpObj, iWing, 0, 0, btSkill, btLuck, btOption, btExc, 0, btSocket, 0xFF, NULL);
	g_Log.Add("[EnchantItemMix][%s] [%s][%s] Mix Success Wing:%d", szMix, lpObj->AccountID, lpObj->Name, iWing);
}

// mix 75 dump 1404A9900: (13,276) + jewels -> Conqueror Wings (12,268)
void CEnchantItemMix::EventWingMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	lpObj->ChaosLock = TRUE;

	// dump 1404A9900: a material counts (whole inventory) only when the client lists it
	int iChaos = this->IsListed(lpObj, lpMsg, ITEMGET(12,15)) ? this->GetItemCount(lpObj, ITEMGET(12,15)) : 0;
	int iBless = this->IsListed(lpObj, lpMsg, ITEMGET(14,13)) ? this->GetItemCount(lpObj, ITEMGET(14,13)) : 0;
	int iSoul = this->IsListed(lpObj, lpMsg, ITEMGET(14,14)) ? this->GetItemCount(lpObj, ITEMGET(14,14)) : 0;
	int iLife = this->IsListed(lpObj, lpMsg, ITEMGET(14,16)) ? this->GetItemCount(lpObj, ITEMGET(14,16)) : 0;

	if (iChaos < 1 || iBless < 10 || iSoul < 10 || iLife < 10 || lpObj->pInventory[iMainPos].m_Type != ITEMGET(13,276))
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	this->LogMixItems(lpObj, "EventWingMix", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// dump 1404A9900

	if (this->StartMix(lpObj, 10000000, 100, "EventWingMix") == false)
	{
		return;
	}

	// the dump names the deletes after the 2.5 wing mix
	gObjInventoryDeleteItem(lpObj->m_Index, iMainPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iMainPos, 1);
	gObjDeleteItemCount(lpObj, ITEMGET(12,15), 1, "EnchantItemMix][MonsterWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,13), 10, "EnchantItemMix][MonsterWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,14), 10, "EnchantItemMix][MonsterWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,16), 10, "EnchantItemMix][MonsterWingMix");

	int iWing = ITEMGET(12,268);
	BYTE btSocket[MAX_SOCKET_OPTION];

	memset(btSocket, 0xFF, sizeof(btSocket));

	BYTE btExc= g_ItemOptionTypeMng.MakeWingExcOptionRange(iWing, this->m_iConquerorWingMinExc, this->m_iConquerorWingMaxExc, btSocket);	// 1404E0520

	if ((rand() & 1) != 0)
	{
		if (rand() % 1000 < 300)
		{
			btExc |= 0x20;
		}
	}
	else if (rand() % 1000 < 400)
	{
		btExc |= 0x10;
	}

	// the socket bytes of the excellent options go with the request (dump 1404A9900, map 205)
	this->CreateMixItemEx(lpObj, iWing, 0, 0, 0, 0, this->RollWingOption(120, 60, 30, 1000), btExc, 0, btSocket, 0, NULL);
	g_Log.Add("[EnchantItemMix][MonsterWingMix] [%s][%s] EnchantItemMix Success Money : %d-%d", lpObj->AccountID, lpObj->Name,
		lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
}

// mix 56 dump CMixSystem::MonsterWingMix 1404A9110: a 2nd wing (KindB 24) or a cape (KindB 26 / 27) +9 with option, Jewel of Chaos,
// Jewel of Creation and a feather (14,176..179) -> a random 2.5 wing (12,262..265). Rate = buy price / 9 000 000 (wings) or
// / 500 000 (capes), capped by VIPSystem.xml Wing Monster (or ChaosBox.ini Wing25MixMaxRate), plus the Talismans of Luck (their
// durability, no TOLMaxPercent cut); zen = 100 000 per rate point
void CEnchantItemMix::MonsterWingMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE || lpObj->pInventory[iMainPos].m_Durability < 1.0f)
	{
		return;
	}

	lpObj->ChaosLock = TRUE;

	int iChaos = 0, iCreation = 0, iFeather = 0, iTalisman = 0;
	int iFeatherPos = 0xFF;

	for (int i = 0; i < lpMsg->btItemCount; i++)
	{
		int iPos = lpMsg->Item[i].btPos;

		if (iPos >= MAIN_INVENTORY_SIZE)
		{
			continue;
		}

		int iType = lpObj->pInventory[iPos].m_Type;

		if (iType == ITEMGET(12,15))
		{
			iChaos = this->GetItemCount(lpObj, iType);
		}
		else if (iType == ITEMGET(14,22))
		{
			iCreation = this->GetItemCount(lpObj, iType);
		}
		else if (iType >= ITEMGET(14,176) && iType <= ITEMGET(14,179))
		{
			iFeatherPos = iPos;
			iFeather = this->GetItemCount(lpObj, iType);
		}

		if (iType == ITEMGET(14,53))
		{
			iTalisman = (int)((float)iTalisman + lpObj->pInventory[iPos].m_Durability);
		}
	}

	CItem * lpWing = &lpObj->pInventory[iMainPos];
	int iKindB = GetItemKindB(lpWing->m_Type);

	if (iChaos < 1 || iCreation < 1 || iFeather < 1 || iFeatherPos == 0xFF ||
		(iKindB != ITEM_KIND_B_WING_2ND && iKindB != ITEM_KIND_B_LORD_CAPE && iKindB != ITEM_KIND_B_RAGEFIGHTER_CAPE) ||
		lpWing->m_Level < 9 || lpWing->m_Option3 < 1)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	int iRate = (iKindB == ITEM_KIND_B_WING_2ND) ? (int)(lpWing->m_BuyMoney / 9000000) : (int)(lpWing->m_BuyMoney / 500000);

	if (iRate < 0)
	{
		iRate = 0;
	}

	int iMaxRate = (g_VipSystem.GetWing25Rate(lpObj) > 0) ? g_VipSystem.GetWing25Rate(lpObj) : this->m_iWing25MaxRate;	// 1404B6790(3, 5)

	if (iRate > iMaxRate)
	{
		iRate = iMaxRate;
	}

	iRate += iTalisman;

	this->LogMixItems(lpObj, "MonsterWingMix", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);

	if (this->StartMix(lpObj, iRate * 100000, iRate, "MonsterWingMix") == false)
	{
		return;
	}

	bool bSuccess = this->RollMix(lpObj);

	gObjInventoryDeleteItem(lpObj->m_Index, iMainPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iMainPos, 1);
	gObjInventoryDeleteItem(lpObj->m_Index, iFeatherPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iFeatherPos, 1);
	gObjDeleteItemCount(lpObj, ITEMGET(12,15), 1, "MonsterWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,22), 1, "MonsterWingMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,53), iTalisman, "MonsterWingMix");

	if (bSuccess == false)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[EnchantItemMix][MonsterWingMix] [%s][%s] EnchantItemMix Fail %d / %d Money : %d-%d", lpObj->AccountID, lpObj->Name,
			iTalisman, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
		return;
	}

	int iWing = ITEMGET(12,262) + rand() % 4;
	BYTE btLuck = (rand() % 100 + 1) <= this->m_iWing25LuckRate;
	int iRoll = rand() % 1000;
	BYTE btOption = (iRoll < 120) ? 1 : ((iRoll < 180) ? 2 : ((iRoll < 210) ? 3 : 0));
	BYTE btSocket[MAX_SOCKET_OPTION];

	memset(btSocket, 0xFF, sizeof(btSocket));	// dump 1404A96DD

	BYTE btExc = g_ItemOptionTypeMng.MakeRandomWingExcOption(iWing, btSocket);	// 1404DFF40 (KindA / KindB of the wing)

	if ((rand() & 1) == 0)
	{
		btExc |= 0x10;
	}

	// dump 1404A9755: the socket bytes of the excellent options go with the request
	this->CreateMixItemEx(lpObj, iWing, 0, 0, 0, btLuck, btOption, btExc, 0, btSocket, 0, NULL);
	g_Log.Add("[EnchantItemMix][MonsterWingMix] [%s][%s] EnchantItemMix Success %d / %d Money : %d-%d", lpObj->AccountID, lpObj->Name,
		iTalisman, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
}

// mix 616 dump 1404AAC40: a new wing core (WingCoreList, random type) with random options (OptionRandCount / WingCoreOption)
void CEnchantItemMix::WingCoreMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int aIndex = lpObj->m_Index;
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	lpObj->ChaosLock = TRUE;

	// dump 1404AAC40: every listed slot of a material adds the count of the whole inventory
	int iChaos = this->GetListedInventoryCount(lpObj, lpMsg, ITEMGET(12,15));
	int iBless = this->GetListedInventoryCount(lpObj, lpMsg, ITEMGET(14,13));
	int iSoul = this->GetListedInventoryCount(lpObj, lpMsg, ITEMGET(14,14));
	int iCreation = this->GetListedInventoryCount(lpObj, lpMsg, ITEMGET(14,22));
	int iPiece = this->GetListedInventoryCount(lpObj, lpMsg, ITEMGET(20,158));

	if (iChaos < 100|| iBless < 100 || iSoul < 100 || iCreation < 100 || iPiece < 50 || lpObj->pInventory[iMainPos].m_Type != ITEMGET(20,159))
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	lpObj->ChaosSuccessRate = g_WingCoreSystem.GetMixRate();

	g_Log.Add("[EnchantItemMix][WingCoreMix] [%s][%s] EnchantItemMix need Zen : %d SuccessRate : %d", lpObj->AccountID, lpObj->Name,
		g_WingCoreSystem.GetMixMoney(), lpObj->ChaosSuccessRate);

	if (this->PayMixMoney(lpObj, g_WingCoreSystem.GetMixMoney()) == false)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(aIndex, ENCHANT_MIX_NOT_ENOUGH_ZEN);
		return;
	}

	this->LogMixItems(lpObj, "WingCoreMix", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// dump 1404AAC40
	g_Log.Add("[EnchantItemMix][WingCoreMix] Enchant Item Mix Start");

	bool bSuccess = this->RollMix(lpObj);

	gObjDeleteItemCount(lpObj, ITEMGET(20,159), 1, "EnchantItemMix][WingCoreMix");
	gObjDeleteItemCount(lpObj, ITEMGET(20,158), 50, "EnchantItemMix][WingCoreMix");
	gObjDeleteItemCount(lpObj, ITEMGET(12,15), 100, "EnchantItemMix][WingCoreMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,13), 100, "EnchantItemMix][WingCoreMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,14), 100, "EnchantItemMix][WingCoreMix");
	gObjDeleteItemCount(lpObj, ITEMGET(14,22), 100, "EnchantItemMix][WingCoreMix");

	// dump 1404AAC40: one of the 10 cores of the mix table (dword 82..91 of the object), not the WingCoreList
	int iCoreCode = bSuccess ? this->m_iWingTable[WING_TABLE_CORE + rand() % WING_TABLE_CORE_SIZE] : -1;

	if (iCoreCode == -1)
	{
		this->GCSendResult(aIndex, ENCHANT_MIX_FAIL);
		lpObj->ChaosLock = FALSE;

		g_Log.Add(bSuccess ? "[EnchantItemMix][WingCoreMix] [%s][%s] EnchantItemMix [Unknown WingCoreItemType] %d Money : %d-%d" :
			"[EnchantItemMix][WingCoreMix] [%s][%s] EnchantItemMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name,
			lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
		return;
	}

	BYTE btOption[3];

	g_WingCoreSystem.RollCoreOptions(btOption);

	// the result goes to the inventory when the DataServer gives the serial (ItemSerialCreateRecv, map 205)
	SDHP_ITEMCREATE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0x52, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.MapNumber = ITEMCREATE_ENCHANT_MIX;
	pMsg.Type = iCoreCode;
	pMsg.Level = 0;
	pMsg.Dur = 1;
	pMsg.lootindex = -1;
	memset(pMsg.SocketOption, 0xFF, sizeof(pMsg.SocketOption));
	memcpy(pMsg.OptSlot, btOption, sizeof(pMsg.OptSlot));
	pMsg.unk31 = 0xFF;
	pMsg.iDropID = -1;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));

	g_Log.Add("[EnchantItemMix][WingCoreMix] [%s][%s] EnchantItemMix Success Money : %d-%d Core:(%d,%d) Option:%d,%d", lpObj->AccountID,
		lpObj->Name, lpObj->m_PlayerData->Money, lpObj->ChaosMoney, iCoreCode >> 9, iCoreCode & 0x1FF, btOption[0], btOption[1]);
}

// mixes 618..632 dump 1404AB2E0: core level +1 (WingCoreLevelUp), on failure -1 below level 8 or back to 0
void CEnchantItemMix::WingCoreLevelUpMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int aIndex = lpObj->m_Index;
	int iMainPos = lpMsg->btMainPos;
	int iLevel = lpMsg->iMixID - ENCHANT_MIX_WINGCORE_LEVELUP;

	if (iMainPos >= MAIN_INVENTORY_SIZE)
	{
		return;
	}

	CItem * lpCore = &lpObj->pInventory[iMainPos];

	if (lpCore->IsItem() == FALSE || lpCore->m_Level != iLevel)
	{
		return;
	}

	WINGCORE_LEVELUP_DATA * lpData = g_WingCoreSystem.GetLevelUpData(iLevel);

	if (lpData == NULL)
	{
		return;
	}

	lpObj->ChaosLock = TRUE;

	int iReqCount = this->GetListedInventoryCount(lpObj, lpMsg, lpData->iReqItemCode);	// dump 1404AB2E0

	if (iReqCount < lpData->iReqItemCount || g_WingCoreSystem.IsWingCoreItem(lpCore->m_Type) == false || lpCore->IsPeriodItemExpire() == TRUE)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	lpObj->ChaosSuccessRate = lpData->iSuccessRate;

	g_Log.Add("[EnchantItemMix][WingCoreLevelUpMix] [%s][%s] EnchantItemMix need Zen : %d SuccessRate : %d", lpObj->AccountID, lpObj->Name,
		lpData->iReqMoney, lpData->iSuccessRate);

	if (this->PayMixMoney(lpObj, lpData->iReqMoney) == false)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(aIndex, ENCHANT_MIX_NOT_ENOUGH_ZEN);
		return;
	}

	this->LogMixItems(lpObj, "WingCoreLevelUpMix", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// dump 1404AB2E0
	g_Log.Add("[EnchantItemMix][WingCoreLevelUpMix] Enchant Item Mix Start");

	bool bSuccess = this->RollMix(lpObj);
	int iNewLevel = 0;

	if (bSuccess == true)
	{
		iNewLevel = iLevel + 1;
	}
	else if (iLevel < 8)
	{
		iNewLevel = (iLevel > 0) ? iLevel - 1 : 0;
	}

	gObjDeleteItemCount(lpObj, lpData->iReqItemCode, lpData->iReqItemCount, "EnchantItemMix][WingCoreLevelUpMix");

	lpCore->m_Level = iNewLevel;
	GSProtocol.GCInventoryItemOneSend(aIndex, iMainPos);
	this->GCSendResult(aIndex, bSuccess ? ENCHANT_MIX_SUCCESS : ENCHANT_MIX_FAIL);

	g_Log.Add(bSuccess ? "[EnchantItemMix][WingCoreLevelUpMix] [%s][%s] Mix Success %d [%d -> %d] Money : %d-%d" :
		"[EnchantItemMix][WingCoreLevelUpMix] [%s][%s] Mix Fail %d [%d -> %d] Money : %d-%d", lpObj->AccountID, lpObj->Name,
		lpObj->ChaosSuccessRate, iLevel, iNewLevel, lpObj->m_PlayerData->Money, lpObj->ChaosMoney);

	lpObj->ChaosLock = FALSE;
}

// dump 1404A1590: 0 normal, 1 excellent / ancient / 380, 2 socket, 3 pentagram
int CEnchantItemMix::GetPlusItemCategory(CItem * lpItem)
{
	if (ItemAttribute[lpItem->m_Type].ItemKindA == 6)
	{
		return 0;
	}

	// dump 1404A1590: the archangel / blessed archangel weapons (ItemCategory 6 / 8, 1406BDF30 / 1406BDF50) are of the excellent group too
	if (lpItem->IsExtItem() != FALSE || lpItem->IsSetItem() != FALSE || g_kItemSystemFor380.Is380Item(lpItem) == TRUE ||
		ItemAttribute[lpItem->m_Type].ItemCategory == ITEMTYPE_ANGEL || ItemAttribute[lpItem->m_Type].ItemCategory == ITEMTYPE_BLESSED_ARCHANGEL)
	{
		return 1;
	}

	if (g_SocketOptionSystem.IsSocketItem(lpItem) == true)
	{
		return 2;
	}

	if (g_PentagramSystem.IsPentagramItem(lpItem) == true)
	{
		return 3;
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404A1240: the item that keeps the mixed item when the mix fails (pentagram / wing
// talismans, wing talismans by IsTransactionItem, mastery talismans by MasteryGrade sub_1406BE1A0)
bool CEnchantItemMix::IsPlusItemProtection(CItem * lpItem, int iProtectionCode)
{
	bool bPentagram = g_PentagramSystem.IsKindPentagram(lpItem->m_Type) == true;	// dump 1404A1240: by the item code (1405BC520)

	if (iProtectionCode == ITEMGET(14,96) || iProtectionCode == ITEMGET(20,157))	// 7264 / 10397
	{
		return bPentagram == false;
	}

	if (iProtectionCode == ITEMGET(14,190) || iProtectionCode == ITEMGET(19,16))	// 7358 / 9744
	{
		return bPentagram == true;
	}

	int iKindA = GetItemKindA(lpItem->m_Type);
	int iKindB = GetItemKindB(lpItem->m_Type);
	int iProtectionKindA = GetItemKindA(iProtectionCode);

	// wings: the 2nd / 3rd wings, capes and monster wings take the tradeable (IsTransactionItem) or the bound talisman
	if (iKindA == ITEM_KIND_A_WING)
	{
		BOOL bTransaction = IsTransactionItem(lpItem->m_Type);

		switch (iKindB)
		{
			case 23:
			{
				if (iProtectionCode == ITEMGET(20,148))
				{
					return true;
				}

				break;
			}
			case 24:
			case 26:
			case 27:
			{
				if (iProtectionCode == ((bTransaction == TRUE) ? ITEMGET(20,149) : ITEMGET(20,154)))
				{
					return true;
				}

				break;
			}
			case 25:
			{
				if (iProtectionCode == ((bTransaction == TRUE) ? ITEMGET(20,150) : ITEMGET(20,155)))
				{
					return true;
				}

				break;
			}
			case 76:
			{
				if (iProtectionCode == ITEMGET(20,151))
				{
					return true;
				}

				break;
			}
			case 28:
			{
				if (iProtectionCode == ((bTransaction == TRUE) ? ITEMGET(20,152) : ITEMGET(20,156)))
				{
					return true;
				}

				break;
			}
		}

		if (lpItem->m_Type == ITEMGET(12,268) && iProtectionCode == ITEMGET(20,153))
		{
			return true;
		}
	}

	// mastery items: the talisman matches the MasteryGrade of the item (dump sub_1406BE1A0, -1 without attribute). An out of
	// range grade makes the dump compare against a clobbered register; here it never matches
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpItem->m_Type);
	int iGrade = (lpAttr != NULL) ? lpAttr->MasteryGrade : -1;
	int iExpectedCode = -1;

	if (iProtectionKindA == 23)
	{
		// dump 1404A1240: KindA bit mask 0x8000020804C000 (14, 15, 18, 27, 33, 55)
		if (iKindA != ITEM_KIND_A_MASTERY_WEAPON && iKindA != ITEM_KIND_A_MASTERY_ARMOR && iKindA != ITEM_KIND_A_MASTERY_SHIELD &&
			iKindA != ITEM_KIND_A_MASTERY_FAIRY_SHIELD && iKindA != ITEM_KIND_A_MASTERY_LANCER_SHIELD && iKindA != ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD)
		{
			return false;
		}

		static const int iGradeCode[10] = { ITEMGET(20,50), ITEMGET(20,51), ITEMGET(20,52), ITEMGET(20,53), ITEMGET(20,54),
			ITEMGET(20,55), ITEMGET(20,56), ITEMGET(20,82), ITEMGET(20,88), ITEMGET(20,163) };

		if (iGrade >= 1 && iGrade <= 10)
		{
			iExpectedCode = iGradeCode[iGrade - 1];
		}
	}

	else if (iProtectionKindA == ITEM_KIND_A_CHAOS_TALISMAN_ARMOR)
	{
		if (iKindA != ITEM_KIND_A_MASTERY_ARMOR && iKindA != ITEM_KIND_A_MASTERY_SHIELD)
		{
			return false;
		}

		if (iGrade >= 1 && iGrade <= 6)
		{
			iExpectedCode = ITEMGET(20,311) + (iGrade - 1);
		}
	}

	else if (iProtectionKindA == ITEM_KIND_A_CHAOS_TALISMAN_WEAPON)
	{
		// dump 1404A1240: KindA bit mask 0x80000208004000 (14, 27, 33, 55)
		if (iKindA != ITEM_KIND_A_MASTERY_WEAPON && iKindA != ITEM_KIND_A_MASTERY_FAIRY_SHIELD && iKindA != ITEM_KIND_A_MASTERY_LANCER_SHIELD &&
			iKindA != ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD)
		{
			return false;
		}

		if (iGrade >= 1 && iGrade <= 6)
		{
			iExpectedCode = ITEMGET(20,321) + (iGrade - 1);
		}
	}

	else
	{
		return false;
	}

	return iExpectedCode != -1 && iProtectionCode == iExpectedCode;
}

// mixes 3 / 4 / 22 / 23 / 49 / 50 dump 1404A16B0 (CConfigread::ReadConfig_6 in the dump names): item +9..+14 -> +10..+15
void CEnchantItemMix::PlusItemLevelMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iMainPos];

	// items below 1 durability only for pentagrams (dump 1404A173B)
	if (lpItem->m_Durability < 1.0f && g_PentagramSystem.IsPentagramItem(lpItem) == false)
	{
		return;
	}

	static const int s_MixID[6] = { ENCHANT_MIX_PLUS_ITEM_10, ENCHANT_MIX_PLUS_ITEM_11, ENCHANT_MIX_PLUS_ITEM_12, ENCHANT_MIX_PLUS_ITEM_13,
		ENCHANT_MIX_PLUS_ITEM_14, ENCHANT_MIX_PLUS_ITEM_15 };
	static const int s_Money[6] = { 2000000, 2500000, 3000000, 3500000, 4000000, 4500000 };

	int iStep = lpItem->m_Level - 9;

	lpObj->ChaosLock = TRUE;

	if (iStep < 0 || iStep > 5 || s_MixID[iStep] != lpMsg->iMixID)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	int iJewels = iStep + 1;
	bool bEliteCharm = false;
	int iProtectionCode = -1;

	for (int i = 0; i < lpMsg->btItemCount; i++)
	{
		int iPos = lpMsg->Item[i].btPos;

		if (iPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iPos].IsItem() == FALSE || iPos == iMainPos)
		{
			continue;
		}

		int iCode = lpObj->pInventory[iPos].m_Type;

		if (iCode == ITEMGET(14,189))
		{
			bEliteCharm = true;
		}
		else if (iProtectionCode == -1 && this->IsPlusItemProtection(lpItem, iCode) == true)
		{
			iProtectionCode = iCode;
		}
	}

	BYTE btTalisman = 0;
	int iTalisman = this->GetTalismanCount(lpObj, lpMsg, btTalisman);

	if (btTalisman != ENCHANT_MIX_SUCCESS)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, btTalisman);
		return;
	}

	if (this->GetItemCount(lpObj, ITEMGET(14,13)) < iJewels || this->GetItemCount(lpObj, ITEMGET(14,14)) < iJewels ||
		this->GetItemCount(lpObj, ITEMGET(12,15)) < 1)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	// dump 1404A19C9: no pendant / ring (ItemKindA 2 / 4)
	if (ItemAttribute[lpItem->m_Type].ItemKindA == ITEM_KIND_A_PENDANT || ItemAttribute[lpItem->m_Type].ItemKindA == ITEM_KIND_A_RING)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	if (g_ItemUpgradeRestriction.IsAllowed(lpItem->m_Type, ITEM_UPGRADE_PLUS_ITEM_MIX) == false)	// dump 1404A16B0
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,863));
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	// dump 1404A1A90: no lucky item, no ancient legendary armor / weapon / shield
	if (g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type) != FALSE ||
		((g_LegendaryItem.IsLegendaryArmor(lpItem->m_Type) == true || g_LegendaryItem.IsLegendaryWeapon(lpItem->m_Type) == true) && lpItem->IsSetItem() != FALSE))
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	// dump 1404A1B3D: the Jewel of Chaos Assembly charm (14,53) is not for pentagrams, the Elite charm (14,189) only for them;
	// the dump closes the mix without answering ("CBMix Wrong Charm of luck/Assembly")
	if (g_PentagramSystem.IsPentagramItem(lpItem) == true ? (iTalisman != 0) : (bEliteCharm == true))
	{
		g_Log.Add("[EnchantItemMix][PlusItemLevel] [%s][%s] CBMix Wrong Charm of luck/Assembly", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return;
	}

	// dump 1404A16B0 -> 1404B6790(3, category): the VIPSystem.xml MixRules rates replace the ChaosBox.ini ones when set
	int iCategory = this->GetPlusItemCategory(lpItem);
	int iVipRate = g_VipSystem.GetPlusItemMixRate(lpObj, lpMsg->iMixID, iCategory);
	int iRate = (iVipRate > 0) ? iVipRate : this->m_iPlusItemRate[iCategory][iStep];

	if (lpItem->m_Option2 != 0)
	{
		int iVipLuckRate = g_VipSystem.GetPlusItemAddLuckRate(lpObj, iCategory);
		iRate += (iVipLuckRate > 0) ? iVipLuckRate : this->m_iPlusItemLuckRate[iCategory];
	}

	iRate += iTalisman + (bEliteCharm ? 10 : 0);

	if (iProtectionCode != -1)
	{
		int iKindA = ItemAttribute[iProtectionCode].ItemKindA;

		if (iKindA == 23 || iKindA == 57 || iKindA == 58)
		{
			iRate -= 5;
		}
	}

	// dump 1404A1EDB: ChaosBox.ini [Event] MasteryUpgradeEvent (mastery KindA 14,15,18,27,33,55) / PentagramUpgradeEvent (mastery pentagrams, KindA 25):
	// below +11 a failed mix keeps the item at +0 and the protection item
	int iItemKindA = ItemAttribute[lpItem->m_Type].ItemKindA;
	bool bUpgradeEvent = lpItem->m_Level < 11 &&
		((g_ConfigRead.mix.MasteryUpgradeEvent == true && (iItemKindA == ITEM_KIND_A_MASTERY_WEAPON || iItemKindA == ITEM_KIND_A_MASTERY_ARMOR ||
		iItemKindA == ITEM_KIND_A_MASTERY_SHIELD || iItemKindA == ITEM_KIND_A_MASTERY_FAIRY_SHIELD || iItemKindA == ITEM_KIND_A_MASTERY_LANCER_SHIELD ||
		iItemKindA == ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD)) ||
		(g_ConfigRead.mix.PentagramUpgradeEvent == true && iItemKindA == ITEM_KIND_A_PENTAGRAM_MASTERY));

	this->LogMixItems(lpObj, "PlusItemLevel", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// 1404A1B8A

	if (this->StartMix(lpObj, s_Money[iStep], iRate, "PlusItemLevel") == false)
	{
		return;
	}

	bool bSuccess = this->RollMix(lpObj);
	int iOldLevel = lpItem->m_Level;

	gObjDeleteItemCount(lpObj, ITEMGET(12,15), 1, "PlusItemLevel");
	gObjDeleteItemCount(lpObj, ITEMGET(14,13), iJewels, "PlusItemLevel");
	gObjDeleteItemCount(lpObj, ITEMGET(14,14), iJewels, "PlusItemLevel");
	gObjDeleteItemCount(lpObj, ITEMGET(14,53), iTalisman, "PlusItemLevel");

	if (bEliteCharm == true)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(14,189), 1, "PlusItemLevel");
	}

	// dump 1404A1FBC / 1404A2796: the upgrade event (below +11) keeps the protection item also on success
	if (iProtectionCode != -1 && bUpgradeEvent == false)
	{
		gObjDeleteItemCount(lpObj, iProtectionCode, 1, "PlusItemLevel");
	}

	if (bSuccess == true)
	{
		lpItem->m_Level++;
		gObjMakePreviewCharSet(lpObj->m_Index);	// dump 1404A2013

		// dump 1404A2062: the new maximum durability keeps the current / base durability ratio (no free repair)
		if (g_PentagramSystem.IsPentagramItem(lpItem) == false)
		{
			int iMaxDurability = ItemGetDurability(lpItem->m_Type, lpItem->m_Level, lpItem->IsExtItem(), lpItem->IsSetItem());

			if (lpItem->m_BaseDurability > 0.0f)
			{
				lpItem->m_Durability = (float)iMaxDurability * lpItem->m_Durability / lpItem->m_BaseDurability;
			}
			else
			{
				lpItem->m_Durability = (float)iMaxDurability;
			}
		}

		lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
			lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 0, CURRENT_DB_VERSION);

		// dump 1404A2144 / 1404A218D
		int iKindA = ItemAttribute[lpItem->m_Type].ItemKindA;

		if (g_PentagramSystem.IsPentagramItem(lpItem) == true)
		{
			g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_PENTAGRAM, -1);
		}

		if (iKindA == ITEM_KIND_A_MASTERY_WEAPON || iKindA == ITEM_KIND_A_MASTERY_ARMOR || iKindA == ITEM_KIND_A_MASTERY_SHIELD)
		{
			g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_MASTERY_ITEM, -1);
		}

		gObjCalCharacter.CalcCharacter(lpObj->m_Index);
		GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMainPos);
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_SUCCESS);

		// +15 notice (text 611) to this server; Common.ini [Custom] IsKimgyeson: +13 / +14 / +15 with text 744 to the whole map
		// server group through the DataServer (dump 1404A21B4 -> GS_GDReqMapSvrMsgMultiCastNotice 1403C4770)
		if (this->m_bPlusItem15Notice[iCategory] == true)
		{
			if (g_ConfigRead.data.common.IsKimgyeson == 1)
			{
				if (lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_13 || lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_14 || lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_15)
				{
					GS_GDReqMapSvrMsgMultiCastLang(g_MapServerManager.GetMapSvrGroup(), 744, lpObj->Name, ItemAttribute[lpItem->m_Type].Name, lpItem->m_Level);
				}
			}
			else if (lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_15)
			{
				GSProtocol.GCServerMsgStringSendAllLang(0, 611, lpObj->Name, ItemAttribute[lpItem->m_Type].Name);
			}
		}

		g_Log.Add("[EnchantItemMix][PlusItemLevel] [%s][%s] Mix Success %d [%d -> %d] Money : %d-%d Talisman:%d", lpObj->AccountID, lpObj->Name,
			lpObj->ChaosSuccessRate, iOldLevel, lpItem->m_Level, lpObj->m_PlayerData->Money, lpObj->ChaosMoney, iTalisman);

		if (g_StatsSystem.IsEnable() == true && lpMsg->iMixID == ENCHANT_MIX_PLUS_ITEM_15)	// Plugins\StatsSystem.xml +15 items (dump 1404A2761)
		{
			g_StatsSystem.AddCount(lpObj->m_Index, STATS_SECTION_PLUS15_MIX, 0);
		}
	}
	else if (bUpgradeEvent == true)
	{
		lpItem->m_Level = 0;
		lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
			lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
		GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMainPos);
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		g_Log.Add("[EnchantItemMix][PlusItemLevel] [%s][%s] CBMix Fail, Upgrade Event Ongoing, %d [%d]", lpObj->AccountID, lpObj->Name,
			lpObj->ChaosSuccessRate, iOldLevel);
	}
	else if (iProtectionCode != -1)
	{
		if (iProtectionCode != ITEMGET(19,16))
		{
			lpItem->m_Level = 0;
			lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
				lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
			GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMainPos);
		}

		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		g_Log.Add("[EnchantItemMix][PlusItemLevel] [%s][%s] Mix Fail (protected by %d) %d [%d]", lpObj->AccountID, lpObj->Name, iProtectionCode,
			lpObj->ChaosSuccessRate, iOldLevel);
	}
	else
	{
		// the item is lost, with its errtels / core
		if (g_PentagramSystem.IsPentagramItem(lpItem) == true)
		{
			g_PentagramSystem.DelPentagramJewelInfo(lpObj->m_Index, lpItem);
		}

		if (g_WingCoreSystem.IsCoreWing(lpItem) == true && lpItem->m_SocketOption[0] < 0xFE)
		{
			g_WingCoreSystem.DelWingCoreInfo(lpObj->m_Index, WINGCORE_POS_INVENTORY, lpItem->m_SocketOption[0]);
		}

		gObjInventoryDeleteItem(lpObj->m_Index, iMainPos);
		GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iMainPos, 1);
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		g_Log.Add("[EnchantItemMix][PlusItemLevel] [%s][%s] Mix Fail, item lost %d [%d]", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, iOldLevel);
	}

	lpObj->ChaosLock = FALSE;
}

// mixes 2001.. (Jewel of Bless, +0..+5 -> +1..+6, always) and 2002.. (Jewel of Soul, +0..+8, luck rate) dump 1404A2B60 / 1404A30A0
void CEnchantItemMix::JewelLevelMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, bool bSoul)
{
	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iMainPos];
	int iJewel = bSoul ? ITEMGET(14,14) : ITEMGET(14,13);
	int iMaxLevel = bSoul ? 9 : 6;
	const char * szMix = bSoul ? "JewelOfSoul" : "JewelOfBless";

	// items below 1 durability only for pentagrams (dump 1404A2BB9)
	if (lpItem->m_Durability < 1.0f && g_PentagramSystem.IsPentagramItem(lpItem) == false)
	{
		return;
	}

	// dump 1404A2C2E / 1404A316E: the items a jewel does not apply to (14069D720), ItemUpgradeRestriction.xml (1400ACCE0, Bless type 0
	// before the lucky item check, Soul type 1 after it), the lucky items without Common LuckyItemAllowUseJewels (140502BD0 /
	// 14135D290) and the bound items (1406BE0A0 / 1406BE0C0); every refusal answers E8:01 with result 1
	if (IsNotApplyJewelToItems(lpItem->m_Type, lpItem->IsSetItem(), -1, false) == TRUE)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		return;
	}

	bool bLuckyBlocked = g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type) != FALSE && g_ConfigRead.data.common.LuckyItemAllowUseJewels == false;

	if (bSoul == true && bLuckyBlocked == true)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		return;
	}

	if (g_ItemUpgradeRestriction.IsAllowed(lpItem->m_Type, bSoul ? ITEM_UPGRADE_SOUL : ITEM_UPGRADE_BLESS) == false)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,863));
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		return;
	}

	if (bLuckyBlocked == true || IsSetDropExcluded(lpItem->m_Type) == true)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		return;
	}

	// the period check is ours (an expired item is no longer usable); the dump answers result 1 here too (1404A3208 / 1404A323B)
	if (lpItem->m_Level < 0 || lpItem->m_Level >= iMaxLevel || lpItem->IsPeriodItemExpire() == TRUE || this->GetItemCount(lpObj, iJewel) < 1)
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		return;
	}

	static const int s_Money[9] = { 300000, 400000, 500000, 600000, 700000, 800000, 900000, 1000000, 1500000 };

	lpObj->ChaosLock = TRUE;

	if (this->PayMixMoney(lpObj, s_Money[lpItem->m_Level]) == false)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_NOT_ENOUGH_ZEN);
		return;
	}

	gObjDeleteItemCount(lpObj, iJewel, 1, szMix);

	int iOldLevel = lpItem->m_Level;
	bool bSuccess = true;

	if (bSoul == true)
	{
		// the dump uses Common.ini UseSoulRate / UseSoulWithLuckRate here too; the 1.21.28.0 client shows a rate by item category
		int iCategory = this->GetPlusItemCategory(lpItem);
		int iRate = this->m_iSoulRate[iCategory] + ((lpItem->m_Option2 != 0) ? this->m_iSoulLuckRate[iCategory] : 0);

		bSuccess = (rand() % 100 + 1) <= iRate;
	}

	if (bSuccess == true)
	{
		lpItem->m_Level++;
	}
	else if (lpItem->m_Level < 7)
	{
		lpItem->m_Level = (lpItem->m_Level > 0) ? lpItem->m_Level - 1 : 0;
	}
	else
	{
		lpItem->m_Level = 0;
	}

	if (lpItem->m_Level > 9)
	{
		lpItem->m_Level = 9;
	}
	else
	{
		gObjMakePreviewCharSet(lpObj->m_Index);	// dump 1404A2EF0 / 1404A34E2
	}

	// dump 1404A2F37 / 1404A3529: the durability keeps its ratio to the base durability of the new level
	if (g_PentagramSystem.IsPentagramItem(lpItem) == false && lpItem->m_BaseDurability > 0.0f)
	{
		float fLevelDurability = (float)ItemGetDurability(lpItem->m_Type, lpItem->m_Level, lpItem->IsExtItem(), lpItem->IsSetItem());

		lpItem->m_Durability = fLevelDurability * lpItem->m_Durability / lpItem->m_BaseDurability;
	}

	lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
		lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
	gObjCalCharacter.CalcCharacter(lpObj->m_Index);

	// dump 1404A3626: a Jewel of Soul failure can leave the harmony option above the item level
	if (bSoul == true && g_kJewelOfHarmonySystem.IsStrengthenByJewelOfHarmony(lpItem) == 1 && g_kJewelOfHarmonySystem.IsActive(lpItem) == 0)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,271), lpObj->m_Index, 1);
	}

	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMainPos);
	this->GCSendResult(lpObj->m_Index, bSuccess ? ENCHANT_MIX_SUCCESS : ENCHANT_MIX_FAIL);

	g_Log.Add("[EnchantItemMix][%s] [%s][%s] %s [%d -> %d] Serial:%I64d", szMix, lpObj->AccountID, lpObj->Name, bSuccess ? "Success" : "Fail",
		iOldLevel, lpItem->m_Level, lpItem->m_Number);

	lpObj->ChaosLock = FALSE;
}

MASTERY_MIX_DATA * CEnchantItemMix::GetMasteryMix(int iMixID)
{
	std::map<int, MASTERY_MIX_DATA>::iterator It = this->m_mapMasteryMix.find(iMixID);

	return (It == this->m_mapMasteryMix.end()) ? NULL : &It->second;
}

// result with every option given (map 205)
void CEnchantItemMix::CreateMixItemEx(LPOBJ lpObj, int iItemCode, int iLevel, int iDur, BYTE btSkill, BYTE btLuck, BYTE btOption, BYTE btExcOption,
	BYTE btSetOption, LPBYTE lpSocketOption, BYTE btMainAttribute, LPBYTE lpOptSlot, CItem * lpExtItem)
{
	SDHP_ITEMCREATE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0x52, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	pMsg.MapNumber = ITEMCREATE_ENCHANT_MIX;
	pMsg.Type = iItemCode;
	pMsg.Level = iLevel;
	pMsg.Dur = (iDur > 0) ? iDur : ItemGetDurability(iItemCode, iLevel, btExcOption, btSetOption);
	pMsg.Op1 = btSkill;
	pMsg.Op2 = btLuck;
	pMsg.Op3 = btOption;
	pMsg.NewOption = btExcOption;
	pMsg.SetOption = btSetOption;
	pMsg.lootindex = lpObj->m_Index;

	if (lpSocketOption != NULL)
	{
		memcpy(pMsg.SocketOption, lpSocketOption, sizeof(pMsg.SocketOption));
	}
	else
	{
		memset(pMsg.SocketOption, 0xFF, sizeof(pMsg.SocketOption));
	}

	pMsg.MainAttribute = btMainAttribute;

	if (lpOptSlot != NULL)
	{
		memcpy(pMsg.OptSlot, lpOptSlot, sizeof(pMsg.OptSlot));
	}
	else
	{
		memset(pMsg.OptSlot, 0xFF, sizeof(pMsg.OptSlot));
	}

	pMsg.unk31 = 0xFF;
	pMsg.iDropID = -1;

	// dump 1404ADE64..1404ADF12 / 1404AE34E (MasteryItemMix OptKeepType 64): when the source item has extended options, the 364 bytes
	// of CItem+320 (10 x 36 bytes of options, then their count) and its serial; the DataServer links the ExtendedItemOption of
	// ExtSerial to the new serial
	static_assert(sizeof(lpExtItem->m_ExtendedOption) == sizeof(pMsg.ExtData), "ExtData is CItem::m_ExtendedOption");

	if (lpExtItem != NULL && lpExtItem->m_btExtendedOptionCount > 0)
	{
		memcpy(pMsg.ExtData, lpExtItem->m_ExtendedOption, sizeof(pMsg.ExtData));
		pMsg.btExtOptionCount = lpExtItem->m_btExtendedOptionCount;	// request +0x1AC: the option count after the 10 options
		pMsg.ExtFlag = 1;
		pMsg.ExtSerial = lpExtItem->m_Number;
	}

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// a material counted by its amount: stacks and Horn Crystals (dump 1404AD0ED / 1404AD0FE, 1404AD91C / 1404AD944)
static bool MasteryMaterialIsStack(int iItemCode)
{
	if (iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return false;
	}

	return ItemAttribute[iItemCode].ItemOverlap != 0 || ItemAttribute[iItemCode].ItemKindA == ITEM_KIND_A_HORN_CRYSTAL;
}

// the kind of a material (1 excellent, 2 ancient, 3 earring) against what the items seen so far are (dump 1404AD28B / 1404AD80F)
static bool MasteryMaterialKindOk(int iKind, bool bExcItem, bool bSetItem, bool bEarring)
{
	switch (iKind)
	{
		case 1: return bExcItem;
		case 2: return bSetItem;
		case 3: return bEarring;
	}

	return true;
}

// the durability (Horn Crystal: its count) and the option a material asks for (dump 1404AD5B5..1404AD617 main, 1404AD885..1404AD906 listed)
static bool MasteryMaterialDurOptionOk(CItem * lpItem, MASTERY_MIX_MATERIAL * lpMaterial)
{
	if (lpMaterial->iDurability > 0)
	{
		if (ItemAttribute[lpItem->m_Type].ItemKindA == ITEM_KIND_A_HORN_CRYSTAL ? CCollectItemCount::GetCount(lpItem) == 0 : lpItem->m_Durability == 0.0f)
		{
			return false;
		}
	}

	return lpMaterial->iOption <= 0 || lpMaterial->iOption <= lpItem->m_Option3;
}

// S22 IGC.GameServer_R_dump.exe sub_1404ACDC0: MasteryItemMixInventory.xml. The main item (slot <= 203) is material 0 by its code and
// minimum level; every listed item must be one of the materials 1..5 (code and level range) or, with a main item 14,472..476, the
// stack of Talismans of Luck. Each material checks its kind against the items seen so far (1 excellent, 2 ancient, 3 earring), its
// durability and option; the stacks count the whole inventory once per listed slot and every count must reach the mix. The
// materials 1..5 go before the roll; a failure keeps the main item at level 0 when an earring was among the items and loses it
// otherwise. The success answer and the end of the chaos lock come with the DataServer answer (ItemSerialCreateRecv map 205)
void CEnchantItemMix::MasteryItemMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, MASTERY_MIX_DATA * lpMix)
{
	int aIndex = lpObj->m_Index;
	int iMainPos = lpMsg->btMainPos;
	int iKeep = lpMix->iOptKeepType;
	MASTERY_MIX_MATERIAL * lpMaterial[MAX_MASTERY_MIX_MATERIAL] = { NULL };
	int iNeed[MAX_MASTERY_MIX_MATERIAL] = { 0 };
	int iHave[MAX_MASTERY_MIX_MATERIAL] = { 0 };
	std::vector<int> vtSlot[MAX_MASTERY_MIX_MATERIAL];

	lpObj->ChaosLock = TRUE;

	// dump 1404AD030: the zen is taken here, before the materials are checked
	if (lpMix->iMoney > 0 && lpObj->m_PlayerData->Money < lpMix->iMoney)
	{
		g_Log.Add("[EnchantItemMix][MasteryItemMixInventory] [%s][%s] CBMix Not Enough Money [%d] need zen [%d]", lpObj->AccountID, lpObj->Name,
			lpObj->m_PlayerData->Money, lpMix->iMoney);
		this->GCSendResult(aIndex, ENCHANT_MIX_NOT_ENOUGH_ZEN);
		lpObj->ChaosLock = FALSE;
		return;
	}

	for (int m = 0; m < MAX_MASTERY_MIX_MATERIAL; m++)
	{
		std::map<int, MASTERY_MIX_MATERIAL>::iterator It = this->m_mapMasteryMaterial.find(lpMix->iMaterialID[m]);

		if (It == this->m_mapMasteryMaterial.end())
		{
			continue;
		}

		lpMaterial[m] = &It->second;
		iNeed[m] = (MasteryMaterialIsStack(It->second.iItemCode) == true) ? It->second.iDurability : lpMix->iMaterialCnt[m];
	}

	CItem MainItem;	// the main item as it was checked (OptKeepType 128 copy, 64 extended options)
	CItem * lpExtItem = NULL;
	bool bMainCopy = false;
	bool bSetItem = false;
	bool bExcItem = false;
	bool bEarring = false;
	bool bKeepLuck = false;
	bool bAncientHeroSoul = false;
	BYTE btExc = 0;
	BYTE btLuck = 0;
	BYTE btSet = 0;
	BYTE btSocket[5];
	BYTE btLegendaryExc = 0xFF;
	BYTE btLegendarySocket[4];
	int iTalisman = 0;

	memset(btSocket, 0xFF, sizeof(btSocket));
	memset(btLegendarySocket, 0xFF, sizeof(btLegendarySocket));

	// dump 1404AD16A: a main slot above 203 or an empty one skips the main checks (its count stays 0)
	if (iMainPos < MAIN_INVENTORY_SIZE && lpObj->pInventory[iMainPos].IsItem() == TRUE)
	{
		CItem * lpMain = &lpObj->pInventory[iMainPos];

		// dump 1404AD1B2 / 1404AD1E1: the code and the minimum level only
		if (lpMaterial[0] == NULL || lpMain->m_Type != lpMaterial[0]->iItemCode || lpMain->m_Level < lpMaterial[0]->iMinLevel)
		{
			lpObj->ChaosLock = FALSE;
			this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
			return;
		}

		bSetItem = lpMain->IsSetItem() != FALSE;
		bExcItem = lpMain->IsExtItem() != FALSE;

		if (g_EarringAttribute.IsEarring(lpMain->m_Type) == true)
		{
			memcpy(btSocket, lpMain->m_SocketOption, sizeof(btSocket));
			bEarring = true;
		}

		if (MasteryMaterialKindOk(lpMaterial[0]->iType, bExcItem, bSetItem, bEarring) == false)
		{
			lpObj->ChaosLock = FALSE;
			this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
			return;
		}

		if ((iKeep & MASTERY_KEEP_EXC) != 0)
		{
			btExc = lpMain->m_NewOption;
			memcpy(btSocket, lpMain->m_SocketOption, 4);
		}

		if ((iKeep & MASTERY_KEEP_LUCK) != 0)
		{
			btLuck = lpMain->m_Option2;
			bKeepLuck = true;
		}

		if ((iKeep & MASTERY_KEEP_SET) != 0)
		{
			btSet = lpMain->m_SetOption;
		}

		if ((iKeep & MASTERY_KEEP_BONUS) != 0)
		{
			btSocket[4] = lpMain->m_SocketOption[4];
		}

		MainItem = *lpMain;
		bMainCopy = (iKeep & MASTERY_COPY_ALL) != 0;

		if ((iKeep & MASTERY_KEEP_EXT_OPTION) != 0)	// dump 1404AD442: the extended options and the serial of the main item
		{
			lpExtItem = &MainItem;
		}

		if ((iKeep & MASTERY_TO_LEGENDARY) != 0)	// dump 1404AD523
		{
			btLegendaryExc = lpMain->m_NewOption;
			memcpy(btLegendarySocket, lpMain->m_SocketOption, sizeof(btLegendarySocket));
		}

		bAncientHeroSoul = lpMain->m_Type == ITEMGET(13,407);

		if (MasteryMaterialDurOptionOk(lpMain, lpMaterial[0]) == false)
		{
			lpObj->ChaosLock = FALSE;
			this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
			return;
		}

		if (ItemAttribute[lpMain->m_Type].ItemKindA == ITEM_KIND_A_HORN_CRYSTAL)
		{
			iHave[0] = CCollectItemCount::GetCount(lpMain);
		}
		else
		{
			iHave[0] = (ItemAttribute[lpMain->m_Type].ItemOverlap != 0) ? (int)lpMain->m_Durability : 1;
		}
	}

	// dump 1404AD98B: the talismans count only for the main items 14,472..476
	bool bTalismanMain = iMainPos < INVENTORY_SIZE && (WORD)(lpObj->pInventory[iMainPos].m_Type - ITEMGET(14,472)) <= 4;

	for (int i = 0; i < lpMsg->btItemCount; i++)
	{
		int iPos = lpMsg->Item[i].btPos;

		if (iPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iPos].IsItem() == FALSE)
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[iPos];
		bool bCounted = false;
		bool bError = false;
		int m = 1;

		for (; m < MAX_MASTERY_MIX_MATERIAL; m++)
		{
			if (lpMaterial[m] != NULL && lpItem->m_Type == lpMaterial[m]->iItemCode && lpItem->m_Level >= lpMaterial[m]->iMinLevel &&
				lpItem->m_Level <= lpMaterial[m]->iMaxLevel)
			{
				break;
			}
		}

		if (m < MAX_MASTERY_MIX_MATERIAL)
		{
			if (lpItem->IsSetItem() != FALSE)
			{
				bSetItem = true;
			}

			if (lpItem->IsExtItem() != FALSE)
			{
				bExcItem = true;
			}

			if (g_EarringAttribute.IsEarring(lpItem->m_Type) == true)
			{
				memcpy(btSocket, lpItem->m_SocketOption, sizeof(btSocket));
				bEarring = true;
			}

			if (MasteryMaterialKindOk(lpMaterial[m]->iType, bExcItem, bSetItem, bEarring) == false)
			{
				bError = true;
			}
			else
			{
				if (lpItem->m_Type == ITEMGET(13,407))
				{
					bAncientHeroSoul = true;
				}

				if (MasteryMaterialDurOptionOk(lpItem, lpMaterial[m]) == false)
				{
					bError = true;
				}
				else if (MasteryMaterialIsStack(lpItem->m_Type) == true)
				{
					iHave[m] += this->GetItemCount(lpObj, lpItem->m_Type);	// dump 1404AD931: the whole inventory, once per listed slot
					bCounted = true;
				}
				else
				{
					iHave[m]++;
					vtSlot[m].push_back(iPos);
					bCounted = true;
				}
			}
		}

		bool bTalisman = lpItem->m_Type == ITEMGET(14,53) && bTalismanMain == true;

		if (bTalisman == true)
		{
			iTalisman = (int)lpItem->m_Durability;	// dump 1404AD9A5
		}

		if (bError == true || (bCounted == false && bTalisman == false))
		{
			lpObj->ChaosLock = FALSE;
			this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
			return;
		}
	}

	for (int m = 0; m < MAX_MASTERY_MIX_MATERIAL; m++)
	{
		if (iNeed[m] > iHave[m])	// dump 1404ADA1C: more than the mix asks for is fine
		{
			lpObj->ChaosLock = FALSE;
			this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
			return;
		}
	}

	int iRate = lpMix->iSuccessRate;

	if (iTalisman > 0)
	{
		if (iTalisman > ItemAttribute[ITEMGET(14,53)].ItemOverlap)	// dump 1404ADA4F
		{
			lpObj->ChaosLock = FALSE;
			this->GCSendResult(aIndex, ENCHANT_MIX_TALISMAN_OVER);
			return;
		}

		if (iTalisman > this->m_iTalismanMaxPercent)
		{
			iTalisman = this->m_iTalismanMaxPercent;
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 820), iTalisman);	// dump 1404ADA97
		}

		iRate += iTalisman;
	}

	if (iRate > 100)
	{
		iRate = 100;
	}

	// original defect: the dump took the zen before the checks above (1404AD030), so a refused mix lost it; it is taken here
	if (lpMix->iMoney > 0)
	{
		lpObj->m_PlayerData->Money -= lpMix->iMoney;
		GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	}

	this->LogMixItems(lpObj, "MasteryItemMixInventory", lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// dump 1404ADADF
	g_Log.Add("[EnchantItemMix][MasteryItemMixInventory] EnchantItemMix Start [%s][%s] MixType:[%d]", lpObj->AccountID, lpObj->Name, lpMix->iID);	// 1404ADB08

	// dump 1404ADB20..1404ADB47: the materials 1..5 by code and count anywhere in slots 0..203 (1406927E0), before the roll.
	// Original defect: that can take another copy of the item than the checked one (other level / options, or the main item
	// itself), so the single items go from the checked slots; the stacks and any copy short of the listed ones by code as the dump
	for (int m = 1; m < MAX_MASTERY_MIX_MATERIAL; m++)
	{
		if (lpMaterial[m] == NULL || iNeed[m] <= 0)
		{
			continue;
		}

		int iLeft = iNeed[m];

		for (size_t k = 0; k < vtSlot[m].size() && iLeft > 0; k++)
		{
			int iPos = vtSlot[m][k];

			if (lpObj->pInventory[iPos].IsItem() == TRUE && lpObj->pInventory[iPos].m_Type == lpMaterial[m]->iItemCode)
			{
				gObjInventoryDeleteItem(aIndex, iPos);
				GSProtocol.GCInventoryItemDeleteSend(aIndex, iPos, 1);
				iLeft--;
			}
		}

		if (iLeft > 0)
		{
			gObjDeleteItemCount(lpObj, lpMaterial[m]->iItemCode, iLeft, "EnchantItemMix][MasteryItemMixInventory");
		}
	}

	if (iTalisman > 0)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(14,53), iTalisman, "EnchantItemMix][MasteryItemMixInventory");	// dump 1404ADB86
	}

	lpObj->ChaosSuccessRate = iRate;

	if (this->RollMix(lpObj) == false)	// dump 1404ADB9D
	{
		g_Log.Add("[EnchantItemMix][MasteryItemMixInventory] [%s][%s] EnchantItemMix Fail Rate:%d", lpObj->AccountID, lpObj->Name, lpMix->iSuccessRate);	// 1404ADBD9

		// original defect: the dump uses the main slot unchecked here; a slot above 203 (main checks skipped, possible only for a mix
		// without material 0) is a slot the mix never checked (up to the pentagram / earring slots), so only 0..203
		if (iMainPos < MAIN_INVENTORY_SIZE)
		{
			if (bEarring == true)
			{
				CItem * lpMain = &lpObj->pInventory[iMainPos];

				// dump 1404ADBF6..1404ADC7A: an earring among the items keeps the main item, level 0 and converted again
				lpMain->m_Level = 0;
				lpMain->Convert(lpMain->m_Type, lpMain->m_Option1, lpMain->m_Option2, lpMain->m_Option3, lpMain->m_NewOption, lpMain->m_SetOption,
					lpMain->m_ItemOptionEx, lpMain->m_SocketOption, lpMain->m_BonusSocketOption, lpMain->m_PeriodItemOption, CURRENT_DB_VERSION);
				GSProtocol.GCInventoryItemOneSend(aIndex, iMainPos);
			}
			else
			{
				gObjInventoryDeleteItem(aIndex, iMainPos);
				GSProtocol.GCInventoryItemDeleteSend(aIndex, iMainPos, 1);
			}
		}

		this->GCSendResult(aIndex, ENCHANT_MIX_FAIL);
		lpObj->ChaosLock = FALSE;
		return;
	}

	if (iMainPos < MAIN_INVENTORY_SIZE)	// dump 1404ADCBE (the same guard as the failure)
	{
		gObjInventoryDeleteItem(aIndex, iMainPos);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, iMainPos, 1);
	}

	int iResult = lpMix->iItemCode;

	if (lpMix->iRandomID != -1)	// dump 1404ADD07
	{
		std::vector<MASTERY_MIX_RANDOM_ITEM> & vtItem = this->m_mapMasteryRandom[lpMix->iRandomID];
		int iTotal = 0;

		for (size_t i = 0; i < vtItem.size(); i++)
		{
			iTotal += vtItem[i].iRate;
		}

		if (iTotal > 0)
		{
			int iRoll = rand() % iTotal;

			for (size_t i = 0; i < vtItem.size(); i++)
			{
				if (iRoll < vtItem[i].iRate)
				{
					iResult = vtItem[i].iItemCode;
					break;
				}

				iRoll -= vtItem[i].iRate;
			}
		}
	}

	// dump 1404ADD10..1404ADD6C: an invalid result (ItemList) is logged and answered as wrong items, the materials stay used
	if (IsItem(iResult) == FALSE)
	{
		g_Log.Add("[EnchantItemMix][MasteryItemMixInventory][Error] [%s][%s] Result itemnum is invalid [%d] %s %d", lpObj->AccountID, lpObj->Name,
			iResult, __FILE__, __LINE__);
		this->GCSendResult(aIndex, ENCHANT_MIX_WRONG_ITEMS);
		lpObj->ChaosLock = FALSE;
		return;
	}

	// dump 1404ADD71: OptKeepType 128 sends the checked main item with the result code; no answer here and the chaos lock stays
	// until the DataServer answers (1404ADF38). Main attribute 0 and empty option slots as the dump
	if ((iKeep & MASTERY_COPY_ALL) != 0)
	{
		if (bMainCopy == false)
		{
			g_Log.Add("[EnchantItemMix][MasteryItemMixInventory][Error] [%s][%s] copyItem not found %s %d", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
			lpObj->ChaosLock = FALSE;
			return;
		}

		this->CreateMixItemEx(lpObj, iResult, MainItem.m_Level, (int)MainItem.m_Durability, MainItem.m_Option1, MainItem.m_Option2, MainItem.m_Option3,
			MainItem.m_NewOption, MainItem.m_SetOption, MainItem.m_SocketOption, 0, NULL, lpExtItem);
		return;
	}

	// dump 1404ADF7F: an ancient material gives the kept set option or a new one
	BYTE btSetOption = 0;

	if (bSetItem == true)
	{
		btSetOption = (btSet != 0) ? btSet : gSetItemOption.GenSetOption(iResult);
	}

	int iOptionRoll = rand() % 100;
	int iOptionKind = rand() % 3;

	// dump 1404AE007: OptKeepType 2 keeps the luck of the main item, a main item without it gets one by AncientHeroSoulLuckRate
	// when an Ancient Hero's Soul was among the items; without OptKeepType 2 by NoAncientHeroSoulLuckRate
	if (bKeepLuck == true)
	{
		if (bAncientHeroSoul == true && btLuck == 0)
		{
			btLuck = (rand() % 100 < this->m_iAncientHeroSoulLuckRate) ? 1 : 0;
		}
	}
	else
	{
		btLuck = (rand() % 100 < this->m_iNoAncientHeroSoulLuckRate) ? 1 : 0;
	}

	// dump 1404AE08F: OptKeepType 8 a new set option and, for a result that is not a legendary item, the option (16: a random
	// +4 / +8 / +12, else +16)
	BYTE btOption = 0;

	if ((iKeep & MASTERY_NEW_SET) != 0)
	{
		btSetOption = gSetItemOption.GenSetOption(iResult);

		if (g_LegendaryItem.IsLegendaryArmor(iResult) == false && g_LegendaryItem.IsLegendaryWeapon(iResult) == false)
		{
			if ((iKeep & MASTERY_NEW_OPTION) != 0)
			{
				switch (iOptionKind)
				{
					case 0: btOption = (iOptionRoll < 4) ? 3 : 0; break;
					case 1: btOption = (iOptionRoll < 8) ? 2 : 0; break;
					case 2: btOption = (iOptionRoll < 12) ? 1 : 0; break;
				}
			}
			else
			{
				btOption = 4;
			}
		}
	}

	// dump 1404AE138: with an earring among the items new earring options, by the edition while the options (of the last earring,
	// or the kept excellent ones) are less than 3 or the mix has no UpgradeOptMaxCnt, else up to it
	if (bEarring == true)
	{
		if (g_EarringAttribute.GetOptionCount(btSocket) < 3 || lpMix->iUpgradeOptMaxCnt <= 0)
		{
			g_EarringAttribute.MakeRandomOptions(iResult, btSocket);
		}
		else
		{
			g_EarringAttribute.MakeOptions(iResult, btSocket, lpMix->iUpgradeOptMaxCnt, true);
		}
	}

	// dump 1404AE1A4: OptKeepType 256, the excellent options of the main item become the weapon options of a legendary weapon /
	// shield result (sub_1400B2B90)
	if ((iKeep & MASTERY_TO_LEGENDARY) != 0 && g_LegendaryItem.IsLegendaryWeapon(iResult) == true)
	{
		btSocket[LEGENDARY_SOCKET_WEAPON_OPTION] = g_LegendaryItem.ConvertExcToWeaponOption(btLegendaryExc, btLegendarySocket, ItemAttribute[iResult].ItemKindA);
	}

	if ((iKeep & MASTERY_KEEP_BONUS) == 0)
	{
		MakeItemBonusOption(iResult, btSocket[4]);	// dump 1404AE1DA: a new legendary / mastery bonus
	}

	// dump 1404AE31D: the skill byte is always 1, the main attribute 0 and the option slots empty; OptKeepType 64 adds the extended
	// options of the main item (1404AE34E)
	BYTE btSkill = 1;

	this->CreateMixItemEx(lpObj, iResult, lpMix->iLevel, 0, btSkill, btLuck, btOption, btExc, btSetOption, btSocket, 0, NULL, lpExtItem);

	// dump 1404AE415..1404AE4D6: the ancient tier of the name is 1 for set bit 1, 2 for set bit 2
	g_Log.Add("[EnchantItemMix][MasteryItemMixInventory] EnchantItemMix Success [%s][%s] : Itemnum:[%d(%s), %d] skill:[%d] luck:[%d] option:[%d] Set:[%d(%s)], SC:[%d,%d,%d,%d,%d]",
		lpObj->AccountID, lpObj->Name, iResult, ItemAttribute[iResult].Name, lpMix->iLevel, btSkill, btLuck, btOption, btSetOption,
		gSetItemOption.GetSetOptionName(iResult, ((btSetOption & 1) != 0) ? 1 : ((btSetOption & 2) != 0) ? 2 : 0), btSocket[0], btSocket[1], btSocket[2],
		btSocket[3], btSocket[4]);
	lpObj->ChaosLock = FALSE;
}

// mix 77 dump 1404ACB20: an ancient armor (not a lucky item) becomes an Ancient Hero's Soul (13,407), 80%
void CEnchantItemMix::MasterySetIngredientMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;

	if (lpMsg->wUnkD != 1 || iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iMainPos];
	int iKindA = ItemAttribute[lpItem->m_Type].ItemKindA;

	lpObj->ChaosLock = TRUE;

	if (iKindA != 3 || lpItem->IsSetItem() == FALSE || g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type) != FALSE)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	lpObj->ChaosSuccessRate = 80;
	lpObj->ChaosMoney = 0;	// dump 1404ACC6D: no zen for this mix

	this->LogMixItems(lpObj, "MasterySetItemMix][Ingredient", iMainPos, 0, NULL);	// dump 1404ACC97: the main item only
	g_Log.Add("[EnchantItemMix][MasterySetItemMixInventory][Ingredient] Enchant Item Mix Start");	// dump 1404ACCAC

	bool bSuccess = this->RollMix(lpObj);

	gObjInventoryDeleteItem(lpObj->m_Index, iMainPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iMainPos, 1);

	if (bSuccess == true)
	{
		this->CreateMixItem(lpObj, ITEMGET(13,407), 0, 0, 0, 0, 0);
	}
	else
	{
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_FAIL);
		lpObj->ChaosLock = FALSE;
	}

	g_Log.Add("[EnchantItemMix][MasterySetItemMixInventory][Ingredient] [%s][%s] EnchantItemMix %s %d", lpObj->AccountID, lpObj->Name,
		bSuccess ? "Success" : "Fail", lpObj->ChaosSuccessRate);
}

// dump 1404AE540 / 1404AF5E0 (stage = option 0..4) and 1404AED20 / 1404AFCA0 (level up at stage 4, the stage restarts)
void CEnchantItemMix::LegendaryItemMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg, bool bLevelUp, bool bElite)
{
	int iMainPos = lpMsg->btMainPos;

	if (lpMsg->wUnkD > 5 || iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iMainPos];
	int iKindA = ItemAttribute[lpItem->m_Type].ItemKindA;

	if (iKindA != 45 && iKindA != 46 && iKindA != 47 && iKindA != 48 && iKindA != 49 && iKindA != 56)
	{
		return;
	}

	// dump 1404A1640: stone of the item kind
	int iStone = -1;

	switch (ItemAttribute[lpItem->m_Type].ItemCategory)
	{
		case 11: iStone = bElite ? ITEMGET(20,278) : ITEMGET(20,277); break;
		case 12: iStone = bElite ? ITEMGET(20,309) : ITEMGET(20,308); break;
		case 13: iStone = bElite ? ITEMGET(20,418) : ITEMGET(20,417); break;	// Dominion (Mix.bmd 4277..4280)
	}

	const char * szMix = bLevelUp ? (bElite ? "LegendaryItemLevelUpElite" : "LegendaryItemLevelUp") : (bElite ? "LegendaryItemStageUpElite" : "LegendaryItemStageUp");

	lpObj->ChaosLock = TRUE;

	bool bOk = iStone != -1 && this->IsListed(lpObj, lpMsg, iStone) && this->GetItemCount(lpObj, iStone) >= 12;

	// dump 1404AE540: the jewels count (whole inventory) only when the client lists them
	if (bElite == false && ((this->IsListed(lpObj, lpMsg, ITEMGET(14,13)) ? this->GetItemCount(lpObj, ITEMGET(14,13)) : 0) < 1 ||
		(this->IsListed(lpObj, lpMsg, ITEMGET(14,14)) ? this->GetItemCount(lpObj, ITEMGET(14,14)) : 0) < 1 ||
		(this->IsListed(lpObj, lpMsg, ITEMGET(14,16)) ? this->GetItemCount(lpObj, ITEMGET(14,16)) : 0) < 2))
	{
		bOk = false;
	}

	if (bLevelUp == true ? (lpItem->m_Level >= 15 || lpItem->m_Option3 < 4) : (lpItem->m_Option3 >= 4))
	{
		bOk = false;
	}

	if (bOk == false)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	BYTE btTalisman = 0;
	int iTalisman = this->GetTalismanCount(lpObj, lpMsg, btTalisman);

	if (btTalisman != ENCHANT_MIX_SUCCESS)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, btTalisman);
		return;
	}

	int iRate = bLevelUp ? (bElite ? this->m_iLegendaryLevelUpEliteRate : this->m_iLegendaryLevelUpRate) :
		(bElite ? this->m_iLegendaryStageUpEliteRate : this->m_iLegendaryStageUpRate);

	if (lpItem->m_Option2 != 0)
	{
		iRate += 10;
	}

	this->LogMixItems(lpObj, szMix, lpMsg->btMainPos, lpMsg->btItemCount, lpMsg->Item);	// dump 1404AE540 / 1404AED20 / 1404AF5E0 / 1404AFCA0

	if (this->StartMix(lpObj, 10000000, iRate + iTalisman, szMix) == false)
	{
		return;
	}

	char szDelete[64];

	sprintf(szDelete, "EnchantItemMix][%s", szMix);

	bool bSuccess = this->RollMix(lpObj);
	int iOldLevel = lpItem->m_Level;
	int iOldStage = lpItem->m_Option3;

	if (bElite == false)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(14,13), 1, szDelete);
		gObjDeleteItemCount(lpObj, ITEMGET(14,14), 1, szDelete);
		gObjDeleteItemCount(lpObj, ITEMGET(14,16), 2, szDelete);
	}

	gObjDeleteItemCount(lpObj, ITEMGET(14,53), iTalisman, szDelete);
	gObjDeleteItemCount(lpObj, iStone, 12, szDelete);

	if (bSuccess == true)
	{
		if (bLevelUp == true)
		{
			lpItem->m_Level = (lpItem->m_Level < 15) ? lpItem->m_Level + 1 : 15;
			lpItem->m_Option3 = 0;

			// dump 1404AED20: the durability keeps its share of the maximum of the new level
			lpItem->m_Durability = ItemGetDurability(lpItem->m_Type, lpItem->m_Level, lpItem->IsExtItem(), lpItem->IsSetItem()) *
				lpItem->m_Durability / lpItem->m_BaseDurability;
		}
		else
		{
			lpItem->m_Option3 = (lpItem->m_Option3 < 4) ? lpItem->m_Option3 + 1 : 4;
		}
	}
	else if (bLevelUp == true)
	{
		// dump 1404AED20: a failed level up restarts the stage, an item of level 0 only loses one stage
		lpItem->m_Option3 = (lpItem->m_Level <= 0 && lpItem->m_Option3 > 0) ? lpItem->m_Option3 - 1 : 0;
	}
	else if (lpItem->m_Option3 > 0)
	{
		lpItem->m_Option3--;
	}

	// the durability stays (but for a level up) and the character is not recalculated (dump 1404AE540)
	lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
		lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMainPos);
	this->GCSendResult(lpObj->m_Index, bSuccess ? ENCHANT_MIX_SUCCESS : ENCHANT_MIX_FAIL);

	g_Log.Add("[EnchantItemMix][%s] [%s][%s] Mix %s %d Level[%d -> %d] Stage[%d -> %d] Money : %d-%d", szMix, lpObj->AccountID, lpObj->Name,
		bSuccess ? "Success" : "Fail", lpObj->ChaosSuccessRate, iOldLevel, lpItem->m_Level, iOldStage, lpItem->m_Option3,
		lpObj->m_PlayerData->Money, lpObj->ChaosMoney);

	lpObj->ChaosLock = FALSE;
}

// mixes 3001..3010: option card of level 1..5 (dump AbilityCardOptionMix 1404AB760), elite card blue / green / purple
// (AbilityCardEliteMix 1404ABCF0), skill card (AbilityCardSkillMix 1404AC230), ability enhancement stone (AbilityMaterialMix 1404AC6D0).
// The material is the item code the client sends at +8 (card piece 20,164 or 20,238, the stone only from 20,164) counted in the whole
// inventory; the main slot only needs an item with durability. 5th class only.
void CEnchantItemMix::AbilityCardMix(LPOBJ lpObj, PMSG_REQ_ENCHANT_ITEM_MIX * lpMsg)
{
	static const char * s_Level[5] = { "Level 1", "Level 2", "Level 3", "Level 4", "Level 5" };	// dump 1404AB9C8..1404AB935
	static const char * s_Color[3] = { "Blue", "Green", "Purple" };	// dump 1404ABEFF / 1404ABEDB / 1404ABEB7

	ABILITY_CARD_MIX_CONFIG * lpConfig = g_AbilityCard.GetMixConfig(lpMsg->iMixID);
	int iMainPos = lpMsg->btMainPos;

	// dump 1404AB7B7: main slot 0..203 with an item of 1 durability or more, else a silent return
	if (lpConfig == NULL || iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE ||
		lpObj->pInventory[iMainPos].m_Durability < 1.0f)
	{
		return;
	}

	// dump 1404AB80A: not a 5th class character (PlayerData+152) -> C1 71:02 result 1
	if (lpObj->m_PlayerData->ChangeUP < 4)
	{
		g_AbilityCard.GCMixResultSend(lpObj->m_Index, 1, 0, 0, 0, 0);
		return;
	}

	bool bOption = lpMsg->iMixID <= 3005;
	bool bElite = lpMsg->iMixID >= 3006 && lpMsg->iMixID <= 3008;
	bool bMaterial = lpMsg->iMixID == 3010;
	const char * szMix = bOption ? "AbilityCardOptionMix" : bElite ? "AbilityCardEliteMix" : bMaterial ? "AbilityMaterialMix" : "AbilityCardSkillMix";
	const char * szStep = bOption ? s_Level[lpMsg->iMixID - 3001] : bElite ? s_Color[lpMsg->iMixID - 3006] : NULL;
	char szLog[64];
	char szDelete[64];

	// the option / elite logs carry the level / color as their own [%s] (dump 1404ABA12 / 1404ABF4A)
	if (szStep != NULL)
	{
		sprintf(szLog, "%s][%s", szMix, szStep);
	}
	else
	{
		strcpy(szLog, szMix);
	}

	sprintf(szDelete, "EnchantItemMix][%s", szMix);	// dump 1404ABB9D

	lpObj->ChaosLock = TRUE;

	int iPiece = lpMsg->iItemCode;
	int iCount = this->GetItemCount(lpObj, iPiece);
	int iBless = this->GetListedInventoryCount(lpObj, lpMsg, ITEMGET(14,13));	// dump 1404AB8B0

	if ((iPiece != ABILITY_CARD_PIECE_OLD && (bMaterial == true || iPiece != ABILITY_CARD_PIECE)) || iCount < lpConfig->iCrystalCount ||
		iBless < lpConfig->iBlessCount)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	lpObj->ChaosSuccessRate = 100;

	g_Log.Add("[EnchantItemMix][%s] [%s][%s] EnchantItemMix need Zen : %d SuccessRate : %d", szLog, lpObj->AccountID, lpObj->Name,
		lpConfig->iReqMoney, lpObj->ChaosSuccessRate);

	int iTax;

	if (this->CheckMixMoney(lpObj, lpConfig->iReqMoney, iTax) == false)
	{
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_NOT_ENOUGH_ZEN);
		return;
	}

	BYTE SocketOption[5];
	int iItemCode = ABILITY_CARD_CRYSTAL;

	memset(SocketOption, 0xFF, sizeof(SocketOption));

	// dump 1404ABADA / 1404AC012 / 1404AC4B8: the card is rolled after the zen check, before the zen is taken
	if (bOption == true)
	{
		iItemCode = g_AbilityCard.RollCardByKindB(lpObj->Class, 109 + lpMsg->iMixID - 3001, SocketOption);
	}
	else if (bElite == true)
	{
		iItemCode = g_AbilityCard.RollCardByKindA(lpObj->Class, 40 + lpMsg->iMixID - 3006, SocketOption);
	}
	else if (bMaterial == false)
	{
		iItemCode = g_AbilityCard.RollSkillCard(lpObj->Class, SocketOption);
	}

	if (iItemCode == -1)
	{
		g_Log.Add("[EnchantItemMix][%s] [%s][%s] EnchantItemMix Fail [Unknown CardNum]", szLog, lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		this->GCSendResult(lpObj->m_Index, ENCHANT_MIX_WRONG_ITEMS);
		return;
	}

	this->LogMixItems(lpObj, szMix, iMainPos, lpMsg->btItemCount, lpMsg->Item);	// dump 1404ABB4B

	if (szStep != NULL)
	{
		g_Log.Add("[EnchantItemMix][%s][%s] Enchant Item Mix Start", szMix, szStep);
	}
	else
	{
		g_Log.Add("[EnchantItemMix][%s] Enchant Item Mix Start", szMix);
	}

	this->TakeMixMoney(lpObj, iTax);

	// dump 1404ABBCD / 1404AC9D5 (the stone mix always deletes 20,164) and the Bless by 1404A10A0
	gObjDeleteItemCount(lpObj, bMaterial ? ABILITY_CARD_PIECE_OLD : iPiece, lpConfig->iCrystalCount, szDelete);

	if (lpConfig->iBlessCount > 0)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(14,13), lpConfig->iBlessCount, szDelete);
	}

	// no E8:01 answer and the chaos lock stays until the DataServer answers (dump 1404ABC90)
	if (bMaterial == true)
	{
		this->CreateMixItemEx(lpObj, ABILITY_CARD_CRYSTAL, 0, 1, 0, 0, 0, 0, 0, NULL, 0, NULL);	// dump 1404ACA4A: map 205
		g_AbilityCard.GCMixResultSend(lpObj->m_Index, 0, ABILITY_CARD_CRYSTAL, 0, 0, 1);	// dump 1404ACA78
	}
	else
	{
		g_AbilityCard.CreateCard(lpObj->m_Index, ITEMCREATE_ABILITY_CARD_MIX, iItemCode, SocketOption[0], SocketOption[1], 0);	// dump 1404ABC4D: map 202
	}

	g_Log.Add("[EnchantItemMix][%s] [%s][%s] %s Success Money : %d-%d", szLog, lpObj->AccountID, lpObj->Name,
		(bOption || bElite) ? "UpgradeMix" : "EnchantItemMix", lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
}
