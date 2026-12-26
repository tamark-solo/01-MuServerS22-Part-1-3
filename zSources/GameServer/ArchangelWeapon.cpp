//////////////////////////////////////////////////////////////////////
// ArchangelWeapon.cpp
#include "stdafx.h"
#include "ItemOptionTypeMng.h"
#include "ArchangelWeapon.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "ChaosBox.h"
#include "CastleSiegeSync.h"
#include "ProtocolCodes.h"
#include "winutil.h"

CArchangelWeapon g_ArchangelWeapon;

#define ARCHANGEL_STEEL_OF_HEAVEN	ITEMGET(14,342)
#define ARCHANGEL_HAMMER			ITEMGET(14,343)

CArchangelWeapon::CArchangelWeapon()
{
	this->m_bLoaded = false;
	this->m_btOptionUpgradeType = 0;
	this->m_iSuccessRate = 0;
	this->m_iUpgradeCount = 0;
}

CArchangelWeapon::~CArchangelWeapon()
{
}

void CArchangelWeapon::Load(LPSTR szFile)
{
	this->m_bLoaded = false;
	this->m_iUpgradeCount = 0;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load fail [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node upgrade = file.child("ArchangelWeapon").child("Upgrade");

	this->m_iSuccessRate = upgrade.attribute("SuccessRate").as_int(0);
	this->m_btOptionUpgradeType = upgrade.attribute("OptionUpgradeType").as_int(0);

	for (pugi::xml_node item = upgrade.child("Item"); item && this->m_iUpgradeCount < MAX_ARCHANGEL_UPGRADE; item = item.next_sibling())
	{
		ARCHANGEL_UPGRADE & Upgrade = this->m_Upgrade[this->m_iUpgradeCount++];

		Upgrade.iNeedItem = ITEMGET(item.attribute("NeedCat").as_int(-1), item.attribute("NeedIndex").as_int(-1));
		Upgrade.iResultItem = ITEMGET(item.attribute("ResultCat").as_int(-1), item.attribute("ResultIndex").as_int(-1));
	}

	this->m_bLoaded = true;
}

void CArchangelWeapon::SendResult(LPOBJ lpObj, BYTE btResult)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = btResult;
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

static bool ArchangelPayMix(LPOBJ lpObj, int iMoney)
{
	int iTax = (int)((__int64)iMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if (iTax < 0)
	{
		iTax = 0;
	}

	if (lpObj->m_PlayerData->Money < iMoney + iTax)
	{
		return false;
	}

	lpObj->m_PlayerData->Money -= iMoney + iTax;
	g_CastleSiegeSync.AddTributeMoney(iTax);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	return true;
}

void CArchangelWeapon::HammerMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;

	int iSteel = 0, iBless = 0, iSoul = 0, iChaos = 0, iCreation = 0, iGuardian = 0, iOther = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		switch (lpItem->m_Type)
		{
			case ARCHANGEL_STEEL_OF_HEAVEN:	iSteel += (int)lpItem->m_Durability; break;
			case ITEMGET(14,13):	iBless += (int)lpItem->m_Durability; break;
			case ITEMGET(14,14):	iSoul += (int)lpItem->m_Durability; break;
			case ITEMGET(12,15):	iChaos += (int)lpItem->m_Durability; break;
			case ITEMGET(14,22):	iCreation += (int)lpItem->m_Durability; break;
			case ITEMGET(14,31):	iGuardian += (int)lpItem->m_Durability; break;	// Mix.bmd 134 always asks for it
			default:	iOther++; break;
		}
	}

	if (iSteel != 10 || iBless != 10 || iSoul != 10 || iChaos != 1 || iCreation != 1 || iGuardian != 1 || iOther != 0)
	{
		this->SendResult(lpObj, CB_INCORRECT_MIX_ITEMS);
		lpObj->ChaosLock = FALSE;
		return;
	}

	if (ArchangelPayMix(lpObj, 10000000) == false)
	{
		this->SendResult(lpObj, CB_NOT_ENOUGH_ZEN);
		lpObj->ChaosLock = FALSE;
		return;
	}

	g_MixSystem.LogChaosItem(lpObj, "Archangel Hammer");
	g_Log.Add("[Archangel Hammer] Chaos Mix Start");

	ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, ARCHANGEL_HAMMER, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
	gObjInventoryCommit(lpObj->m_Index);

	g_Log.Add("[Archangel Hammer] [%s][%s] CBMix Success %d", lpObj->AccountID, lpObj->Name, 100);
}

// the weapon stays at +0, the rest of the box is lost
void CArchangelWeapon::WeaponMixFail(LPOBJ lpObj)
{
	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		if (GetItemGroup(lpItem->m_Type) == ITEMTYPE_ANGEL && lpItem->m_Level >= 15 && lpItem->m_Option3 >= 4)
		{
			lpItem->m_Level = 0;
		}
		else
		{
			lpItem->Clear();
			lpObj->pChaosBoxMap[n] = (BYTE)-1;
		}
	}
}

void CArchangelWeapon::WeaponMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;

	int iBless = 0, iSoul = 0, iLife = 0, iChaos = 0, iHammer = 0, iOther = 0;
	int iWeaponPos = -1;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		if (GetItemGroup(lpItem->m_Type) == ITEMTYPE_ANGEL && lpItem->m_Level >= 15 && lpItem->m_Option3 >= 4)
		{
			iWeaponPos = n;
			continue;
		}

		switch (lpItem->m_Type)
		{
			case ITEMGET(14,13):	iBless += (int)lpItem->m_Durability; break;
			case ITEMGET(14,14):	iSoul += (int)lpItem->m_Durability; break;
			case ITEMGET(14,16):	iLife += (int)lpItem->m_Durability; break;
			case ITEMGET(12,15):	iChaos += (int)lpItem->m_Durability; break;
			case ARCHANGEL_HAMMER:	iHammer++; break;
			default:	iOther++; break;
		}
	}

	if (iBless != 30 || iSoul != 30 || iLife != 30 || iChaos != 1 || iHammer != 1 || iWeaponPos == -1 || iOther != 0)
	{
		this->SendResult(lpObj, CB_INCORRECT_MIX_ITEMS);
		lpObj->ChaosLock = FALSE;
		return;
	}

	if (ArchangelPayMix(lpObj, 100000000) == false)
	{
		this->SendResult(lpObj, CB_NOT_ENOUGH_ZEN);
		lpObj->ChaosLock = FALSE;
		return;
	}

	g_MixSystem.LogChaosItem(lpObj, "Archangel Weapon Mix");
	g_Log.Add("[Archangel Weapon Mix] Chaos Mix Start");

	lpObj->ChaosSuccessRate = this->m_iSuccessRate;

	if (g_MixSystem.RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == false)
	{
		this->WeaponMixFail(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		this->SendResult(lpObj, CB_ERROR);
		lpObj->ChaosLock = FALSE;

		g_Log.Add("[Archangel Weapon Mix] [%s][%s] CBMix Fail %d Money : %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money);
		return;
	}

	CItem * lpWeapon = &lpObj->pChaosBox[iWeaponPos];
	int iResult = -1;

	for (int i = 0; i < this->m_iUpgradeCount; i++)
	{
		if (this->m_Upgrade[i].iNeedItem == lpWeapon->m_Type)
		{
			iResult = this->m_Upgrade[i].iResultItem;
			break;
		}
	}

	if (iResult == -1)
	{
		this->SendResult(lpObj, CB_INCORRECT_MIX_ITEMS);
		lpObj->ChaosLock = FALSE;
		return;
	}

	BYTE btExcOption;
	BYTE btSocket[MAX_SOCKET_OPTION];

	if (this->m_btOptionUpgradeType != 0)	// copy from the source item
	{
		btExcOption = lpWeapon->m_NewOption;
		memcpy(btSocket, lpWeapon->m_SocketOption, sizeof(btSocket));
		CItemOptionTypeMng::ConvertOldExcOption(btExcOption, btSocket);	// dump 14029D730
	}
	else	// full option: as the dump (excellent 39, option slots 6 and 7)
	{
		btExcOption = 39;
		memset(btSocket, 0xFF, sizeof(btSocket));
		btSocket[0] = 6;
		btSocket[1] = 7;
	}

	ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, iResult, 0, 0, lpWeapon->m_Option1, lpWeapon->m_Option2, 0, lpObj->m_Index, btExcOption, 0, 0,
		btSocket, 0);

	g_Log.Add("[Archangel Weapon Mix] [%s][%s] CBMix Success %d Money : %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
		lpObj->m_PlayerData->Money);
}
