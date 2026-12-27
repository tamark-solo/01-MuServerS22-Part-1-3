//////////////////////////////////////////////////////////////////////
// ChaosBox.cpp
#include "stdafx.h"
#include "ChaosBox.h"
#include "TLog.h"
#include "GameMain.h"
#include "winutil.h"
#include "DSProtocol.h"
#include "CastleSiegeSync.h"
#include "SetItemOption.h"
#include "JewelOfHarmonySystem.h"
#include "giocp.h"
#include "CrywolfSync.h"
#include "CashLotterySystem.h"
#include "configread.h"
#include "ImperialGuardian.h"
#include "BagManager.h"
#include "LuckyItemManager.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "VipSys.h"
#include "ExtendedOptionSystem.h"
#include "AnniversaryEvent.h"
#include "ArtifactSystem.h"
#include "EarringAttribute.h"
#include "MasteryItem.h"
#include "CollectItemCount.h"
#include "TRandomPoolMgr.h"
#include "EnchantItemMix.h"

CMixSystem g_MixSystem;

CMixSystem::CMixSystem()
{
	this->m_iAncientHeroSoulLuckRate = 0;
	this->m_iNoAncientHeroSoulLuckRate = 0;
}

CMixSystem::~CMixSystem()
{

}

// dump 140361B90: extended option 49 (ExtendedOptionSystem.xml / ItemOptionSystem_Exc.xml) is added to the rate, kept in
// 0..100, then the mix succeeds on 1..100 <= rate (1406AFB90)
bool CMixSystem::RollMixSuccess(LPOBJ lpObj, int & iSuccessRate)
{
	iSuccessRate = g_ExtendedOptionSystem.GetMixSuccessRate(lpObj, iSuccessRate);
	return rand() % 100 + 1 <= iSuccessRate;
}

// the LQ mixes of the dump clear their result list like this: no items, options 0, sockets 0xFF, main attribute 0
MASS_MIX_RESULT::MASS_MIX_RESULT()
{
	this->btCount = 0;
	memset(this->btPad, 0, sizeof(this->btPad));
	memset(this->Item, 0, sizeof(this->Item));

	for (int i = 0; i < MAX_MASS_MIX_COUNT; i++)
	{
		memset(this->Item[i].btSocketOption, 0xFF, sizeof(this->Item[i].btSocketOption));
	}
}

MASS_MIX_RESULT_ITEM * MASS_MIX_RESULT::Add(int iType, BYTE btLevel, BYTE btDur)
{
	if (this->btCount >= MAX_MASS_MIX_COUNT)
	{
		return NULL;
	}

	MASS_MIX_RESULT_ITEM * lpItem = &this->Item[this->btCount++];

	lpItem->iType = iType;
	lpItem->btLevel = btLevel;
	lpItem->btDur = btDur;

	return lpItem;
}

// dump 140360570: every item of the list is created with the destination 211; the loot index tells the step: 1 the first (the
// answer clears the chaos box), 2 the next ones, 3 the last (the answer commits the inventory), 4 a list of one item
void CMixSystem::MassMixItemCreate(LPOBJ lpObj, MASS_MIX_RESULT & Result)
{
	for (int i = 0; i < Result.btCount; i++)
	{
		int iStep;

		if (Result.btCount == 1)
		{
			iStep = MASS_MIX_CREATE_ONLY;
		}
		else if (i == 0)
		{
			iStep = MASS_MIX_CREATE_FIRST;
		}
		else
		{
			iStep = (i == Result.btCount - 1) ? MASS_MIX_CREATE_LAST : MASS_MIX_CREATE_NEXT;
		}

		MASS_MIX_RESULT_ITEM & Item = Result.Item[i];

		ItemSerialCreateSend(lpObj->m_Index, ITEMCREATE_MASS_MIX, 0, 0, Item.iType, Item.btLevel, Item.btDur, Item.btOption1, Item.btOption2,
			Item.btOption3, iStep, 0, 0, 0, Item.btSocketOption, Item.btMainAttribute);
	}
}

// dump 1403606B0: C1 1C result 16 with the bit of every mix that succeeded in ItemInfo and the mix count in Pos
void CMixSystem::MassMixResultSend(LPOBJ lpObj, BYTE btMixCount, const BYTE * lpSuccess)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_MULTIMIX_RESULT;
	memcpy(pMsg.ItemInfo, lpSuccess, sizeof(pMsg.ItemInfo));
	pMsg.Pos = btMixCount;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

BOOL CMixSystem::ChaosBoxInit(LPOBJ lpObj)
{
	if ( lpObj->pChaosBox == NULL )
	{
		return false;
	}

	if ( lpObj->pChaosBoxMap == NULL )
	{
		return false;
	}

	for (int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		lpObj->pChaosBox[n].Clear();
	}

	memset(lpObj->pChaosBoxMap, (BYTE)-1, CHAOS_BOX_MAP_SIZE);

	return true;
}


void CMixSystem::LogChaosItem(LPOBJ lpObj, LPSTR sLogType)
{
	BYTE ExOption[MAX_EXOPTION_SIZE];

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			::ItemIsBufExOption(ExOption, &lpObj->pChaosBox[n]);

			g_Log.Add("[%s] [%s][%s] CBMix [%d,%s,%d,%d,%d,%d]serial:[%I64d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set:[%d] 380:[%d] HO:[%d,%d]",
				sLogType, lpObj->AccountID, lpObj->Name, n, lpObj->pChaosBox[n].GetName(), lpObj->pChaosBox[n].m_Level,
				lpObj->pChaosBox[n].m_Option1, lpObj->pChaosBox[n].m_Option2, lpObj->pChaosBox[n].m_Option3, 
				lpObj->pChaosBox[n].m_Number, (int)lpObj->pChaosBox[n].m_Durability, 
				ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], lpObj->pChaosBox[n].m_SetOption,
				lpObj->pChaosBox[n].m_ItemOptionEx >> 7,
				g_kJewelOfHarmonySystem.GetItemStrengthenOption(&lpObj->pChaosBox[n]),
				g_kJewelOfHarmonySystem.GetItemOptionLevel(&lpObj->pChaosBox[n]));
		}
	}
}

BOOL CMixSystem::PegasiaChaosMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int UniriaCount = 0;
	int ChoasGemCount = 0;
	int iCharmOfLuckCount = 0;
	bool bInvalidItem = false;

	// dump 140356230: the Jewels of Chaos count by durability; a Uniria that is not of full durability or any other item fails the mix
	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,2) && lpObj->pChaosBox[n].m_Durability == 255.0f )	// Uniria
			{
				UniriaCount++;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) ) // Chaos Gem
			{
				ChoasGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				bInvalidItem = true;
			}
		}
	}

	if ( UniriaCount != 10 || ChoasGemCount != 1 || bInvalidItem == true )
	{
		lpObj->ChaosLock = FALSE;
		return FALSE;
	}

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	if ( iCharmOfLuckCount > g_EnchantItemMix.GetTalismanMaxPercent() )	// dump 140356356: ChaosBox.ini [Common] TOLMaxPercent
	{
		lpObj->ChaosLock = FALSE;
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		return 0;
	}

	int nChaosNeedMoney = 500000;
	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		lpObj->ChaosLock = FALSE;
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return TRUE;
	}

	LogChaosItem(lpObj, "DinorantMix");
	g_Log.Add("[DinorantMix] Chaos Mix Start");
	lpObj->ChaosSuccessRate = 70;	// Succes Rate for Dinorant
	lpObj->ChaosSuccessRate += iCharmOfLuckCount;
	lpObj->m_PlayerData->Money -= nChaosNeedMoney;

	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140356230
	{
		int Dinorant = ITEMGET(13,3);
		int Option3 = 0;

		if ( (rand()% 100) < 30 )
		{
			Option3 = 1 <<  ((rand()%3)) ;

			if ( (rand()%5) == 0 )
			{
				Option3 |= 1 << (rand()%3);
			}
		}

		::ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, Dinorant, 0, 255, 1, 0, Option3, -1, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[DinorantMix] [%s][%s] CBMix Success %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney, iCharmOfLuckCount);

		return TRUE;
	}
	else
	{
		ChaosBoxInit(lpObj);	// Errase Chaos Box
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);

		g_Log.Add("[DinorantMix] [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney, iCharmOfLuckCount);

		lpObj->ChaosLock = FALSE;
		return FALSE;
	}
}

BOOL CMixSystem::CircleChaosMix(LPOBJ lpObj)	// Fruits
{
	lpObj->ChaosLock = TRUE;

	int CreatureGemCount = 0;
	int ChoasGemCount = 0;
	int iCharmOfLuckCount = 0;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,22) )	// Jewel of Creation
			{
				CreatureGemCount += lpObj->pChaosBox[n].m_Durability;	// dump 140356610: the jewels count by durability
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) ) // Chaos Gem
			{
				ChoasGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
		}
	}

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	if ( CreatureGemCount != 1 || ChoasGemCount != 1 )
	{
		lpObj->ChaosLock = FALSE;	// left locked before: every later mix was refused
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return FALSE;
	}

	if ( iCharmOfLuckCount > g_EnchantItemMix.GetTalismanMaxPercent() )	// dump 14035670F: ChaosBox.ini [Common] TOLMaxPercent
	{
		lpObj->ChaosLock = FALSE;
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		return 1;
	}

	if ( lpObj->Level < 10 )
	{
		pMsg.Result = CB_LOW_LEVEL_USER;

		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return TRUE;
	}

	int nChaosNeedMoney = 3000000;
	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		lpObj->ChaosLock = FALSE;
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return TRUE;
	}

	LogChaosItem(lpObj, "CircleMix");
	g_Log.Add("[CircleMix] Chaos Mix Start");
	lpObj->ChaosSuccessRate = 90;	// Succes Rate for Fruit
	lpObj->ChaosSuccessRate += iCharmOfLuckCount;
	lpObj->m_PlayerData->Money -= nChaosNeedMoney;

	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140356610
	{
		int Fruit = ITEMGET(13,15);	// Fruit
		int FruitType;
		int RandonValue = rand() % 100;

		if ( RandonValue < 30 )
		{
			FruitType = 0;
		}
		else if ( RandonValue < 55 )
		{
			FruitType = 1;
		}
		else if ( RandonValue < 75 )
		{
			FruitType = 2;
		}
		else if ( RandonValue < 95 )
		{
			FruitType = 3;
		}
		else
		{
			FruitType = 4;
		}

		::ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, Fruit, FruitType, 255, 1, 0, 0, -1, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);
		g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_FRUIT, -1);	// dump 1403568AA

		g_Log.Add("[CircleMix] [%s][%s] CBMix Success %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney, iCharmOfLuckCount);

		return TRUE;
	}
	else
	{
		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);

		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		g_Log.Add("[CircleMix] [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney, iCharmOfLuckCount);
		lpObj->ChaosLock = FALSE;

		return FALSE;
	}
}

// minimum character level of the ticket mixes: the dump compares Level with dword_142B24398 (Blood Castle and both mass mixes),
// dword_142B243D0 (single Devil Square) and dword_142B24408 (Illusion Temple). The event level tables are `static` arrays defined
// in the event headers (9.5 g_sttBLOODCASTLE_LEVEL), so every .cpp gets its own copy: the Blood Castle loader (BloodCastle.xml
// <EntryLevel>) fills only the BloodCastle.cpp copy (142B24360, 7 {min, max} pairs) and Chaos Castle its own (142B24430), while
// these are the ChaosBox.cpp copies (BC 7 pairs, DS 7 pairs, IT 5 pairs) that nothing writes: 0 in the image and at run time
static const int s_iBloodCastleTicketMixMinLevel = 0;	// dump dword_142B24398
static const int s_iDevilSquareTicketMixMinLevel = 0;	// dump dword_142B243D0
static const int s_iIllusionTempleTicketMixMinLevel = 0;	// dump dword_142B24408

enum TICKET_MIX_EVENT
{
	TICKET_MIX_BLOOD_CASTLE = 0,
	TICKET_MIX_DEVIL_SQUARE = 1,
	TICKET_MIX_ILLUSION_TEMPLE = 2,
};

// dump 1403569B0 (CMixSystem::InvisibilityCloakMix) / 140356DB0 (CMixSystem::DevilsInvitationMix) / 1403571B0
// (CMixSystem::ScrollOfBloodMix) and the mass mixes 14035DC20 (CMixSystem::LQInvisibilityCloakMix) / 14035E050
// (CMixSystem::LQDevilSquareTicketMix); Illusion Temple has no mass mix. Level-less tickets: a Scroll of Archangel (13,16) + Blood
// Bone (13,17), a Devil's Eye (14,17) + Devil's Key (14,18), or an Old Scroll (13,49) + Illusion Sorcerer Covenant (13,50), of
// level 0 (any other level counts as another item) and a Jewel of Chaos (12,15, by durability) per mix; Talismans of Luck (14,53,
// by durability) add to the rate up to ChaosBox.ini [Common] TOLMaxPercent (more: 0xF0); anything else is error 10. The single mix
// wants exactly one of each (missing 10, less 6, more 3), the mass mix the mix count of each (else 10). Level below the minimum: 9.
// Rate ChaosBox.ini [EventMixes] BloodCastleInvitation / DevilSquareInvitation / IllusionTempleInvitation + talismans; 500000 zen
// + tax per mix (11 without it, the tax of one mix goes to the castle). Result an Invisibility Cloak (13,18) / Devil's Invitation
// (14,19) / Scroll of Blood (13,51) of level 0, durability 1 (single) or 255 (mass)
static void TicketChaosMix(CMixSystem * lpMix, LPOBJ lpObj, int iMixCount, int iEvent, bool bMass)
{
	if (iMixCount < 1)
	{
		return;
	}

	int iScrollType = ITEMGET(13,16);
	int iBoneType = ITEMGET(13,17);
	int iResultType = ITEMGET(13,18);
	int iRate = g_EnchantItemMix.GetBloodCastleInvitationRate();	// dump byte_14135E9B0
	int iMinLevel = s_iBloodCastleTicketMixMinLevel;
	const char * szEvent = "BloodCastle";
	int iPrice = 500000;	// mix.bmd of the client 1.21.28.0: 500000 / 900000 / 1000000 zen; the dump takes 500000 for all three

	if (iEvent == TICKET_MIX_DEVIL_SQUARE)
	{
		iScrollType = ITEMGET(14,17);
		iBoneType = ITEMGET(14,18);
		iResultType = ITEMGET(14,19);
		iPrice = 900000;
		iRate = g_EnchantItemMix.GetDevilSquareInvitationRate();	// dump byte_14135E9AF

		if (bMass == false)
		{
			iMinLevel = s_iDevilSquareTicketMixMinLevel;	// the mass mix checks the Blood Castle one
		}

		szEvent = "DevilSquare";
	}
	else if (iEvent == TICKET_MIX_ILLUSION_TEMPLE)
	{
		iScrollType = ITEMGET(13,49);
		iBoneType = ITEMGET(13,50);
		iResultType = ITEMGET(13,51);
		iPrice = 1000000;
		iRate = g_EnchantItemMix.GetIllusionTempleInvitationRate();	// dump byte_14135E9B1
		iMinLevel = s_iIllusionTempleTicketMixMinLevel;
		szEvent = "IllusionTemple";
	}

	lpObj->ChaosLock = TRUE;

	int iChaosCount = 0;
	int iScrollCount = 0;
	int iBoneCount = 0;
	int iTalismanCount = 0;
	bool bChaos = false;
	bool bOther = false;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		if (lpItem->m_Type == ITEMGET(12,15))
		{
			iChaosCount = (int)((float)iChaosCount + lpItem->m_Durability);
			bChaos = true;
		}
		else if (lpItem->m_Type == iScrollType && lpItem->m_Level == 0)
		{
			iScrollCount++;
		}
		else if (lpItem->m_Type == iBoneType && lpItem->m_Level == 0)
		{
			iBoneCount++;
		}
		else if (lpItem->m_Type == ITEMGET(14,53))
		{
			iTalismanCount = (int)((float)iTalismanCount + lpItem->m_Durability);
		}
		else
		{
			bOther = true;
		}
	}

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	if (bMass == true)
	{
		if (bOther == true || iScrollCount != iMixCount || iBoneCount != iMixCount || iChaosCount != iMixCount)
		{
			pMsg.Result = CB_NO_BC_CORRECT_ITEMS;
		}
	}
	else if (bOther == true || iScrollCount == 0 || iBoneCount == 0 || bChaos == false)
	{
		pMsg.Result = CB_NO_BC_CORRECT_ITEMS;
	}
	else if (iScrollCount < 1 || iBoneCount < 1 || iChaosCount < 1)
	{
		pMsg.Result = CB_LACKING_MIX_ITEMS;
	}
	else if (iScrollCount > 1 || iBoneCount > 1 || iChaosCount > 1)
	{
		pMsg.Result = CB_TOO_MANY_ITEMS;
	}

	if (pMsg.Result == CB_ERROR)
	{
		if (iTalismanCount > g_EnchantItemMix.GetTalismanMaxPercent())
		{
			pMsg.Result = 0xF0;
		}
		else if (lpObj->Level < iMinLevel)
		{
			pMsg.Result = CB_USER_CLASS_LOW_LEVEL;
		}
	}

	if (pMsg.Result != CB_ERROR)
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	pMsg.Result = CB_ERROR;

	char szLog[64];

	if (bMass == true)
	{
		g_Log.Add("[LQMix][%s][%s][%s] Ticket Mix Chaos Mix Start, Count:[%d]", szEvent, lpObj->AccountID, lpObj->Name, iMixCount);
		sprintf(szLog, "[LQMix] %s", szEvent);
	}
	else
	{
		g_Log.Add("[%s][%s][%s] %s Ticket Mix Chaos Mix Start", szEvent, lpObj->AccountID, lpObj->Name, szEvent);
		sprintf(szLog, "%s Ticket Mix", szEvent);
	}

	lpMix->LogChaosItem(lpObj, szLog);

	lpObj->ChaosSuccessRate = iTalismanCount + iRate;

	int iTaxMoney = iPrice / 100 * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index);

	if (iTaxMoney < 0)
	{
		iTaxMoney = 0;
	}

	int iNeedMoney = iPrice + iTaxMoney;

	if (iNeedMoney < 0)
	{
		iNeedMoney = 0;
	}

	iNeedMoney *= iMixCount;

	if (lpObj->m_PlayerData->Money < iNeedMoney)
	{
		pMsg.Result = CB_BC_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[%s%s][%s][%s] Ticket Mix Chaos Mix Failed - Not Enough Money", (bMass == true) ? "LQMix][" : "", szEvent, lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= iNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if (bMass == false)
	{
		if (lpMix->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true)
		{
			ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, iResultType, 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0);
			gObjInventoryCommit(lpObj->m_Index);
			g_Log.Add("[%s][%s][%s] Ticket Mix Success, Rate: [%d], Money: [%d][%d]", szEvent, lpObj->AccountID, lpObj->Name,
				lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, iNeedMoney);
			lpObj->ChaosLock = FALSE;	// dump 1403569B0 LABEL_44 (+760): released at once, not at the DataServer answer (its 255 answer only clears it again)
			return;
		}

		lpMix->ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[%s][%s][%s] Ticket Mix Fail, Rate: [%d], Money: [%d][%d]", szEvent, lpObj->AccountID, lpObj->Name,
			lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, iNeedMoney);
		lpObj->ChaosLock = FALSE;
		return;
	}

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		int iRollRate = lpObj->ChaosSuccessRate;	// the dump rolls ChaosSuccessRate itself (option 49 added again on every mix)

		if (lpMix->RollMixSuccess(lpObj, iRollRate) == true)
		{
			Result.Add(iResultType, 0, 255);
			btSuccess[i / 8] |= 1 << (i % 8);
			g_Log.Add("[LQMix][%s][%s][%s] Ticket Mix Success: [%d], Try:[%d], Money:[%d][%d]", szEvent, lpObj->AccountID, lpObj->Name,
				iRollRate, i, lpObj->m_PlayerData->Money, iNeedMoney);
		}
		else
		{
			g_Log.Add("[LQMix][%s][%s][%s] Ticket Mix Fail: [%d], Try:[%d], Money:[%d][%d]", szEvent, lpObj->AccountID, lpObj->Name,
				iRollRate, i, lpObj->m_PlayerData->Money, iNeedMoney);
		}
	}

	lpMix->MassMixResultSend(lpObj, iMixCount, btSuccess);

	if (Result.btCount != 0)
	{
		lpMix->MassMixItemCreate(lpObj, Result);
		gObjInventoryCommit(lpObj->m_Index);
	}
	else
	{
		lpMix->ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}

	lpObj->ChaosLock = FALSE;	// the dump releases it on every path
}

void CMixSystem::DevilSquareItemChaosMix(LPOBJ lpObj)	// dump 140356DB0
{
	TicketChaosMix(this, lpObj, 1, TICKET_MIX_DEVIL_SQUARE, false);
}

void CMixSystem::BloodCastleItemChaosMix(LPOBJ lpObj)	// dump 1403569B0
{
	TicketChaosMix(this, lpObj, 1, TICKET_MIX_BLOOD_CASTLE, false);
}

void CMixSystem::IllusionTempleItemChaosMix(LPOBJ lpObj)	// dump 1403571B0
{
	TicketChaosMix(this, lpObj, 1, TICKET_MIX_ILLUSION_TEMPLE, false);
}

void CMixSystem::SetItemChaosMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;

	int ChoasGemCount = 0;
	int BlessGemCount = 0;
	int SoulGemCount = 0;
	int MetalOfAncientCount = 0;
	int MixItemCount = 0;
	int MixSetItemIndex = 0;
	int iMixItemChaosMoney = 0;
	DWORD iChaosMoney = 0;
	int iMetalOfAncientItemLevel = -1;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,13) )
			{
				BlessGemCount++;

				if ( BlessGemCount > 3 )
				{
					iChaosMoney += lpObj->pChaosBox[n].m_BuyMoney;
				}
			}

			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,14) )
			{
				SoulGemCount++;

				if ( SoulGemCount > 3 )
				{
					iChaosMoney += lpObj->pChaosBox[n].m_BuyMoney;
				}
			}

			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,16) )
			{
				iChaosMoney += lpObj->pChaosBox[n].m_BuyMoney;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) )
			{
				ChoasGemCount++;
			}
			else if ( lpObj->pChaosBox[n].m_Level >= 6 && lpObj->pChaosBox[n].IsExtItem() != FALSE)
			{
				if ( lpObj->pChaosBox[n].IsSetItem() != FALSE )
				{
					MixItemCount++;
					MixSetItemIndex = n;
					iMixItemChaosMoney += lpObj->pChaosBox[n].m_BuyMoney;
				}
			}
			else if ( ((lpObj->pChaosBox[n].m_Type >= ITEMGET(13,8) && lpObj->pChaosBox[n].m_Type < ITEMGET(13,14)) || (lpObj->pChaosBox[n].m_Type >= ITEMGET(13,20) && lpObj->pChaosBox[n].m_Type < ITEMGET(13,28) ) ) && ( lpObj->pChaosBox[n].m_Option3 >= 2  && lpObj->pChaosBox[n].m_Level >= 3 ) )	
			{
				if ( lpObj->pChaosBox[n].IsSetItem() != FALSE )
				{
					MixItemCount++;
					MixSetItemIndex = n;
					iMixItemChaosMoney += lpObj->pChaosBox[n].m_BuyMoney;
				}
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,27) ) // Ancien Metal, Apply Deathway Fix here
			{
				MetalOfAncientCount++;
				iMetalOfAncientItemLevel = lpObj->pChaosBox[n].m_Level;
			}
			else
			{
				IOCP.DataSend(lpObj->m_Index, (BYTE*)&pMsg, pMsg.h.size);
				lpObj->ChaosLock = FALSE;
			}
		}
	}

	if ( ChoasGemCount < 1 || BlessGemCount < 3 || SoulGemCount < 3 || MetalOfAncientCount != 1 || MixItemCount != 1 )
	{
		IOCP.DataSend(lpObj->m_Index, (BYTE*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	LogChaosItem(lpObj, "SetItemMix");
	g_Log.Add("[SetItemMix] Chaos Mix Start");

	if ( gSetItemOption.CheckMixContition(lpObj->pChaosBox[MixSetItemIndex].m_Type, iMetalOfAncientItemLevel ) == FALSE )
	{
		IOCP.DataSend(lpObj->m_Index, (BYTE*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->ChaosSuccessRate = iMixItemChaosMoney / 40000;
	lpObj->ChaosSuccessRate = iChaosMoney / 400000;

	if ( lpObj->ChaosSuccessRate > 80 )
	{
		lpObj->ChaosSuccessRate = 80;
	}

	int nChaosNeedMoney = (lpObj->ChaosSuccessRate - 50 ) * 1000000;

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (BYTE*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	int setoption = gSetItemOption.MakeSetOption(lpObj->pChaosBox[MixSetItemIndex].m_Type, iMetalOfAncientItemLevel);

	if ( setoption == 0 )
	{
		pMsg.Result = CB_ERROR;
		IOCP.DataSend(lpObj->m_Index, (BYTE*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 1403575B0
	{
		lpObj->pChaosBox[MixSetItemIndex].m_SetOption = setoption;

		if ( (rand()%100 ) < 80 )
		{
			lpObj->pChaosBox[MixSetItemIndex].m_SetOption |= 4;
		}
		else
		{
			lpObj->pChaosBox[MixSetItemIndex].m_SetOption |= 8;
		}

		pMsg.Result = CB_SUCCESS;
		CItem Item;

		float Dur = ItemGetDurability(lpObj->pChaosBox[MixSetItemIndex].m_Type, lpObj->pChaosBox[MixSetItemIndex].m_Level,
			lpObj->pChaosBox[MixSetItemIndex].IsExtItem(), gSetItemOption.IsSetItem(lpObj->pChaosBox[MixSetItemIndex].m_Type));

		Item.m_Level = lpObj->pChaosBox[MixSetItemIndex].m_Level;
		Item.m_Durability = Dur * lpObj->pChaosBox[MixSetItemIndex].m_Durability / lpObj->pChaosBox[MixSetItemIndex].m_BaseDurability;
		Item.m_JewelOfHarmonyOption = lpObj->pChaosBox[MixSetItemIndex].m_JewelOfHarmonyOption;

		Item.Convert(lpObj->pChaosBox[MixSetItemIndex].m_Type, lpObj->pChaosBox[MixSetItemIndex].m_Option1, lpObj->pChaosBox[MixSetItemIndex].m_Option2,
			lpObj->pChaosBox[MixSetItemIndex].m_Option3, lpObj->pChaosBox[MixSetItemIndex].m_NewOption,
			lpObj->pChaosBox[MixSetItemIndex].m_SetOption, lpObj->pChaosBox[MixSetItemIndex].m_ItemOptionEx, lpObj->pChaosBox[MixSetItemIndex].m_SocketOption, lpObj->pChaosBox[MixSetItemIndex].m_BonusSocketOption, 0, CURRENT_DB_VERSION);

		Item.m_Number = lpObj->pChaosBox[MixSetItemIndex].m_Number;

		ItemByteConvert(pMsg.ItemInfo, Item);
		ChaosBoxInit(lpObj);
		::gObjChaosBoxInsertItemPos(lpObj->m_Index, Item, 0, -1);
		gObjChaosItemSet(lpObj->m_Index, 0, 1);

		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);

		g_Log.Add("[SetItemMix] [%s][%s] CBMix Success %d Money : %d-%d (SetName:%s)", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, lpObj->ChaosMoney, gSetItemOption.GetSetOptionName(lpObj->pChaosBox[MixSetItemIndex].m_Type, setoption));
	}
	else
	{
		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);

		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);

		g_Log.Add("[SetItemMix] [%s][%s] CBMix Fail %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money,
			nChaosNeedMoney);

		lpObj->ChaosLock = FALSE;
	}
}


void CMixSystem::DarkHorseChaosMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int ChoasGemCount = 0;
	int BlessGemCount = 0;
	int SoulGemCount = 0;
	int CreatureGemCount = 0;
	int SoulOfDarkHorse = 0;
	DWORD iChaosMoney = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;
	int iCharmOfLuckCount = 0;
	int iInvalidItemCount = 0;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,13) )	// dump 140357D60: the jewels count by durability
			{
				BlessGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,14) )
			{
				SoulGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,22) )	// Creation
			{
				CreatureGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) )	// SUPE CHOAS HAHAHA
			{
				ChoasGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,31) && lpObj->pChaosBox[n].m_Level == 0 )	// Spirit
			{
				SoulOfDarkHorse++;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
			

		}
	}

	if ( ChoasGemCount != 1 || BlessGemCount != 5 || SoulGemCount != 5 || CreatureGemCount != 1 || SoulOfDarkHorse != 1 || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	if ( iCharmOfLuckCount > 10 )
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return ;
	}

	LogChaosItem(lpObj, "DarkHorseMix");
	g_Log.Add("[DarkHorseMix] Chaos Mix Start");
	lpObj->ChaosSuccessRate = 60;
	lpObj->ChaosSuccessRate += iCharmOfLuckCount;

	int nChaosNeedMoney = 5000000;

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140357D60
	{
		int Level = 0;
		int ItemType = 13;
		int ItemSubType = 4;
		int ItemNum = ITEMGET(ItemType, ItemSubType);
		int Option1 = 0;
		int Option2 = 0;
		int Option3 = 0;

		int Add = 0;

		if ( (rand()%100) < (lpObj->ChaosSuccessRate/5+6) )
		{
			Add = 1;
		}

		if ( (rand()%5) == 0 )
		{
			Option1 = 1;
		}

		int lc23 = rand()%3;	// dump 140357D60: the option kind is drawn before its chance
		int lc22 = rand()%100;

		switch ( lc23 )
		{
			case 0:
				if ( lc22 <  4 )
				{
					Option2 = 3;
				}
				break;

			case 1:
				if ( lc22 <  10 )
				{
					Option2 = 2;
				}
				break;

			case 2:
				if ( lc22 <  20 )
				{
					Option2 = 1;
				}
				break;
		}

		::PetItemSerialCreateSend(lpObj->m_Index, -2, 0, 0, ItemNum, Level, 0,Add,  Option1, Option2, -1, 0, 0); 
		::gObjInventoryCommit(lpObj->m_Index);
		lpObj->ChaosLock = FALSE;	// dump 140357D60 releases it on every path (the 254 answer has no case)
		g_Log.Add("[DarkHorseMix] [%s][%s] CBMix Success %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, nChaosNeedMoney, iCharmOfLuckCount);
	}
	else
	{
		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 1);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[DarkHorseMix] [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, nChaosNeedMoney, iCharmOfLuckCount);
		lpObj->ChaosLock = FALSE;
	}
}

void CMixSystem::DarkSpiritChaosMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int ChoasGemCount = 0;
	int BlessGemCount = 0;
	int SoulGemCount = 0;
	int CreatureGemCount = 0;
	int SoulOfSpirit = 0;
	DWORD iChaosMoney = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;
	int iCharmOfLuckCount = 0;
	int iInvalidItemCount = 0;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,13) )	// dump 1403581E0: the jewels count by durability
			{
				BlessGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,14) )
			{
				SoulGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,22) )	// Creation
			{
				CreatureGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) )	// SUPE CHOAS HAHAHA
			{
				ChoasGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,31) && lpObj->pChaosBox[n].m_Level == 1 )	// Spirit
			{
				SoulOfSpirit++;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( ChoasGemCount != 1 || BlessGemCount != 2 || SoulGemCount != 2 || CreatureGemCount != 1 || SoulOfSpirit != 1 || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	if ( iCharmOfLuckCount > 10 )
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return ;
	}

	LogChaosItem(lpObj, "DarkSpiritMix");
	g_Log.Add("[DarkSpiritMix] Chaos Mix Start");
	lpObj->ChaosSuccessRate = 60;
	lpObj->ChaosSuccessRate += iCharmOfLuckCount;

	int nChaosNeedMoney = 1000000;

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 1403581E0
	{
		int Level = 0;
		int ItemType = 13;
		int ItemSubType = 5;
		int ItemNum = ITEMGET(ItemType, ItemSubType);
		int Option1 = 0;
		int Option2 = 0;
		int Option3 = 0;

		int Add = 0;

		if ( (rand()%100) < (lpObj->ChaosSuccessRate/5+6) )
		{
			Add = 1;
		}

		if ( (rand()%5) == 0 )
		{
			Option1 = 1;
		}

		int lc23 = rand()%3;	// dump 1403581E0: the option kind is drawn before its chance
		int lc22 = rand()%100;

		switch ( lc23 )
		{
			case 0:
				if ( lc22 <  4 )
				{
					Option2 = 3;
				}
				break;

			case 1:
				if ( lc22 <  10 )
				{
					Option2 = 2;
				}
				break;

			case 2:
				if ( lc22 <  20 )
				{
					Option2 = 1;
				}
				break;
		}

		::PetItemSerialCreateSend(lpObj->m_Index, -2, 0, 0, ItemNum, Level, 0, Add, Option1, Option2, -1, 0, 0); 
		::gObjInventoryCommit(lpObj->m_Index);
		lpObj->ChaosLock = FALSE;	// dump 1403581E0 releases it on every path (the 254 answer has no case)
		g_Log.Add("[DarkSpiritMix] [%s][%s] CBMix Success %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, nChaosNeedMoney, iCharmOfLuckCount);
	}
	else
	{
		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 1);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[DarkSpiritMix] [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, nChaosNeedMoney, iCharmOfLuckCount);
		lpObj->ChaosLock = FALSE;
	}
}

void CMixSystem::BlessPotionChaosMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int iBlessGemCount = 0;
	DWORD iChaosMoney = 0;
	int iInvalidItemCount = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,13) )
			{
				iBlessGemCount += lpObj->pChaosBox[n].m_Durability;	// dump 140358660: by durability
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iBlessGemCount == 0 || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;	// left locked before: every later mix was refused

		return;
	}

	if ( iBlessGemCount > 25 )
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 841));	// dump 140358660 / 140358930
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	LogChaosItem(lpObj, "BlessPotionMix");
	g_Log.Add("[BlessPotionMix] Chaos Mix Start");
	lpObj->ChaosSuccessRate = 100;

	int nChaosNeedMoney = 100000;

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140358660
	{
		int ItemNum = ITEMGET(14,7);
		int Level = 0;
		int Dur = iBlessGemCount * 10;

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ItemNum, Level, Dur, 0, 0, 0, -1, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[BlessPotionMix] [%s][%s] CBMix Success %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, nChaosNeedMoney);
		lpObj->ChaosLock = FALSE;	// dump 140358660 releases it on every path (the Soul Potion mix only on failure)
	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 1);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[BlessPotionMix] [%s][%s] CBMix Fail %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, 
			lpObj->m_PlayerData->Money, nChaosNeedMoney);

		lpObj->ChaosLock = FALSE;
	}
}

void CMixSystem::SoulPotionChaosMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int iSoulGemCount = 0;
	DWORD iChaosMoney = 0;
	int iInvalidItemCount = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,14) )
			{
				iSoulGemCount += lpObj->pChaosBox[n].m_Durability;	// dump 140358930: by durability
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iSoulGemCount == 0 || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;	// left locked before: every later mix was refused

		return;
	}

	if ( iSoulGemCount > 25 )
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 841));	// dump 140358660 / 140358930
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	LogChaosItem(lpObj, "SoulPotionMix");
	g_Log.Add("[SoulPotionMix] Chaos Mix Start");
	lpObj->ChaosSuccessRate = 100;

	int nChaosNeedMoney = 50000;

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140358930
	{
		int ItemNum = ITEMGET(14,7);
		int Level = 1;
		int Dur = iSoulGemCount * 10;

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ItemNum, Level, Dur, 0, 0, 0, -1, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[SoulPotionMix] [%s][%s] CBMix Success %d Money : %d-%d",	// #error Change to SoulPotionMix
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, 
			lpObj->m_PlayerData->Money, nChaosNeedMoney);
		g_SeasonPassMng.MissionProgress(lpObj->m_Index, SEASONPASS_MISSION_SOUL_POTION, 1);
	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 1);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[SoulPotionMix] [%s][%s] CBMix Fail %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, 
			lpObj->m_PlayerData->Money, nChaosNeedMoney);

		lpObj->ChaosLock = FALSE;
	}
}



void CMixSystem::LifeStoneChaosMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int iChoasGemCount = 0;
	int iBlessGemCount = 0;
	int iSoulGemCount = 0;
	int iProtectionGemCount = 0;
	int iInvalidItemCount = 0;
	DWORD iChaosMoney = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,13) )	// dump 140358C60: the jewels count by durability
			{
				iBlessGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,14) )
			{
				iSoulGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,31) )	// Guardian Jewel
			{
				iProtectionGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) )	// Habla pe super CHOAS
			{
				iChoasGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else 
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iChoasGemCount != 1 || iBlessGemCount != 5 || iSoulGemCount != 5 || iProtectionGemCount != 1 || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	LogChaosItem(lpObj, "LifeStoneMix");
	g_Log.Add("[LifeStoneMix] Chaos Mix Start");
	lpObj->ChaosSuccessRate = 100;

	int nChaosNeedMoney = 5000000;

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140358C60
	{
		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ITEMGET(13,11) , 1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[LifeStoneMix] [%s][%s] CBMix Success %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, nChaosNeedMoney);
		lpObj->ChaosLock = FALSE;	// dump 140358C60 releases it on every path
	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 1);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[LifeStoneMix] [%s][%s] CBMix Fail %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, 
			lpObj->m_PlayerData->Money, nChaosNeedMoney);

		lpObj->ChaosLock = FALSE;
	}
}

void CMixSystem::CastleSpecialItemMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;

	int iDefendGemCount = 0;
	int iBlessGemCount = 0;
	int iSoulGemCount = 0;
	int iInvalidItemCount = 0;
	DWORD iChaosMoney = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	if( g_CastleSiegeSync.CheckCastleOwnerMember(lpObj->m_Index)  )
	{
		if( lpObj->m_PlayerData->GuildStatus < g_CastleSiege.GetLordMixMinGuildStatus() )	// S22 CastleSiege.xml LordMixMinGuildPosition (dump 140358FCC), 9.5: guild master only
		{
			g_Log.Add("[CastleSpecialMix] [%s][%s] Item Mix Failed - No required guild position to use the mix",
				lpObj->AccountID, lpObj->Name);

			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

			lpObj->ChaosLock = FALSE;

			return;
		}
	}
	else
	{
		g_Log.Add("[CastleSpecialMix] [%s][%s] Item Mix Failed - Not Castle Owner guild member",
			lpObj->AccountID, lpObj->Name);

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		lpObj->ChaosLock = FALSE;

		return;	
	}

	if( g_ConfigRead.server.GetServerType() != SERVER_CASTLE )
	{
		g_Log.Add("[CastleSpecialMix] [%s][%s] Item Mix Failed - Wrong Server",
			lpObj->AccountID, lpObj->Name);

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		lpObj->ChaosLock = FALSE;

		return;
	}

	if( g_CastleSiege.GetLordMixLimit() <= 0 )
	{
		g_Log.Add("[CastleSpecialMix] [%s][%s] Item Mix Failed - Mix Count Limit Over",
			lpObj->AccountID, lpObj->Name);

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		lpObj->ChaosLock = FALSE;

		return;		
	}

	// dump 140359071: 30 Jewels of Bless, 30 Jewels of Soul and 30 Jewels of Guardian, by durability (the 9.5 jewel bundles 12,30 / 12,31
	// are other items)
	for( int n = 0; n < CHAOS_BOX_SIZE; n++ )
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,13) )
			{
				iBlessGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if( lpObj->pChaosBox[n].m_Type == ITEMGET(14,14) )
			{
				iSoulGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if( lpObj->pChaosBox[n].m_Type == ITEMGET(14,31) )
			{
				iDefendGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if( iBlessGemCount != 30 || iSoulGemCount != 30 || iDefendGemCount != 30 || iInvalidItemCount > 0 )
	{
		g_Log.Add("[CastleSpecialMix] [%s][%s] Item Mix Failed - Item Error (DG:%d, BG:%d, SG:%d, Other:%d)",
			lpObj->AccountID, lpObj->Name, iBlessGemCount, iSoulGemCount, iDefendGemCount, iInvalidItemCount);

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		lpObj->ChaosLock = FALSE;

		return;	
	}

	LogChaosItem(lpObj, "Castle Special Mix");
	g_Log.Add("[CastleSpecialMix] [%s][%s] Chaos Mix Start", lpObj->AccountID, lpObj->Name);

	lpObj->ChaosSuccessRate = 100;

	int nChaosNeedMoney = 1000000000;

	if( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		g_Log.Add("[CastleSpecialMix] [%s][%s] Item Mix Failed - Lack of Money (%d/%d)",
			lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Money, nChaosNeedMoney);

		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		lpObj->ChaosLock = FALSE;

		return;	
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;

	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140358F50
	{
		CItem Item;
		time_t Duration;

		if (g_BagManager.GetItemFromBag(lpObj->m_Index, BAG_EVENT, EVENTBAG_LORDMIX, lpObj->m_Index, true, Item, Duration) != 1)	// dump 140359200: Zen allowed, only an item is created
		{
			ChaosBoxInit(lpObj);
			GSProtocol.GCUserChaosBoxSend(lpObj, 1);

			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

			lpObj->ChaosLock = FALSE;
			return;
		}

		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, Item.m_Type, Item.m_Level, Item.m_Durability, Item.m_Option1, Item.m_Option2, Item.m_Option3, lpObj->m_Index, Item.m_NewOption, Item.m_SetOption, Duration, Item.m_SocketOption, Item.m_BonusSocketOption);
		gObjInventoryCommit(lpObj->m_Index);
		
		g_Log.Add("[CastleSpecialMix] [%s][%s] CBMix Success %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney);

		g_CastleSiege.DecreaseLordMixLimit();

	}
	else
	{
		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 1);

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		g_Log.Add("[CastleSpecialMix] [%s][%s] CBMix Fail %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney);
	}

	lpObj->ChaosLock = FALSE;
}

void CMixSystem::HiddenTreasureBoxItemMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int iBlueCrystal = 0;
	int iRedCrystal = 0;
	int iBlackCrystal = 0;
	int iInvalidItemCount = 0;
	DWORD iChaosMoney = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,26) )
			{
				switch ( lpObj->pChaosBox[n].m_Level )
				{
					case 1:
						iRedCrystal++;
						break;
					case 2:
						iBlueCrystal++;
						break;
					case 3:
						iBlackCrystal++;
						break;
				}
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	int iCrystalMixType = -1;
	bool bStart = false;

	// dump 140359420: 7 blue / 5 red / 3 black crystals start the mix even with other crystals, then with type -1 and the rate of the
	// last mix (a level 4 crystal on success); one of each is type 3; nothing else matches
	if ( iInvalidItemCount == 0 )
	{
		if ( iBlueCrystal == 7 )
		{
			bStart = true;

			if ( iRedCrystal == 0 && iBlackCrystal == 0 )
			{
				iCrystalMixType = 0;
				lpObj->ChaosSuccessRate = 100;
			}
		}
		else if ( iRedCrystal == 5 )
		{
			bStart = true;

			if ( iBlueCrystal == 0 && iBlackCrystal == 0 )
			{
				iCrystalMixType = 1;
				lpObj->ChaosSuccessRate = 100;
			}
		}
		else if ( iBlackCrystal == 3 )
		{
			bStart = true;

			if ( iRedCrystal == 0 && iBlueCrystal == 0 )
			{
				iCrystalMixType = 2;
				lpObj->ChaosSuccessRate = 100;
			}
		}
		else if ( iBlueCrystal == 1 && iRedCrystal == 1 && iBlackCrystal == 1 )
		{
			bStart = true;
			iCrystalMixType = 3;
			lpObj->ChaosSuccessRate = 100;
		}
	}

	if ( bStart == false )
	{
		g_Log.Add("[Hidden TreasureBox Event] [%s][%s] Item Mix Failed",
			lpObj->AccountID, lpObj->Name);

		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	LogChaosItem(lpObj, "Hidden TreasureBox Mix");
	g_Log.Add("[Hidden TreasureBox Event] [%s][%s] Chaos Mix Start",
		lpObj->AccountID, lpObj->Name);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140359420
	{
		// dump 140359420: a type up to 2 (the -1 of a partial recipe too) gives level 4, type 3 level 5
		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ITEMGET(12,26) , (iCrystalMixType <= 2) ? 4 : 5, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0);

		::gObjInventoryCommit(lpObj->m_Index);
		g_Log.Add("[Hidden TreasureBox Event] [%s][%s] CBMix Success:%d Type:%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, iCrystalMixType);
	}
	else
	{
		g_Log.Add("[Hidden TreasureBox Event] [%s][%s] CBMix Fail Rate:%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate);

		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 1);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		lpObj->ChaosLock = FALSE;
	}

	lpObj->ChaosLock = FALSE;
}



void CMixSystem::Fenrir_01Level_Mix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int iStuffCount_01 = 0;
	int iStuffCount_02 = 0;
	int iChaosGemCount = 0;
	int iInvalidItemCount = 0;
	DWORD iChaosMoney = 0;
	int iCharmOfLuckCount = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,32) )
			{
				iStuffCount_01 += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,33) )
			{
				iStuffCount_02 += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) )
			{
				iChaosGemCount += lpObj->pChaosBox[n].m_Durability;	// dump 140359730: by durability
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iStuffCount_01 != 20 || iStuffCount_02 != 20 || iChaosGemCount != 1 || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}
	
	if ( iCharmOfLuckCount > 10 )
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	LogChaosItem(lpObj, "Fenrir_01Level_Mix");
	g_Log.Add("[Fenrir Mix][Level 01] Chaos Mix Start");

	lpObj->ChaosSuccessRate = g_iFenrir_01Level_MixRate;
	lpObj->ChaosSuccessRate += iCharmOfLuckCount;
	int nChaosNeedMoney = 0;	// #error Set the Correct price before call the CstleSyegeTributes

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140359730
	{
		int type = ITEMGET(13,35);
		int level = 0;
		int dur = 1;

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, type , level, dur, 0, 0, 0, -1, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[Fenrir Mix][Level 01] [%s][%s] CBMix Success %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney,
			iCharmOfLuckCount);
		lpObj->ChaosLock = FALSE;	// dump 140359730 releases it on every path

	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[Fenrir Mix][Level 01] [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney,
			iCharmOfLuckCount);

		lpObj->ChaosLock = FALSE;
	}
}

void CMixSystem::Fenrir_02Level_Mix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int iStuffCount_01 = 0;
	int iStuffCount_02 = 0;
	int iChaosGemCount = 0;
	int iInvalidItemCount = 0;
	DWORD iChaosMoney = 0;
	int iCharmOfLuckCount = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,34) )
			{
				iStuffCount_01 += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,35) )
			{
				iStuffCount_02 ++;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) )
			{
				iChaosGemCount += lpObj->pChaosBox[n].m_Durability;	// dump 140359A10: by durability
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iStuffCount_01 != 10 || iStuffCount_02 != 5 || iChaosGemCount != 1 || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}
	
	if ( iCharmOfLuckCount > 10 )
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	LogChaosItem(lpObj, "Fenrir_02Level_Mix");
	g_Log.Add("[Fenrir Mix][Level 02] Chaos Mix Start");

	lpObj->ChaosSuccessRate = g_iFenrir_02Level_MixRate;
	lpObj->ChaosSuccessRate += iCharmOfLuckCount;
	int nChaosNeedMoney = 0;	// #error Set the Correct price before call the CstleSyegeTributes

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140359A10
	{
		int type = ITEMGET(13,36);
		int level = 0;
		int dur = 1;

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, type , level, dur, 0, 0, 0, -1, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[Fenrir Mix][Level 02] [%s][%s] CBMix Success %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney,
			iCharmOfLuckCount);
		lpObj->ChaosLock = FALSE;	// dump 140359A10 releases it on every path

	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[Fenrir Mix][Level 02] [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney,
			iCharmOfLuckCount);

		lpObj->ChaosLock = FALSE;
	}
}



void CMixSystem::Fenrir_03Level_Mix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int iStuffCount_01 = 0;
	int iLifeGemCount = 0;
	int iChaosGemCount = 0;
	int iInvalidItemCount = 0;
	DWORD iChaosMoney = 0;
	int iCharmOfLuckCount = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,36) )
			{
				iStuffCount_01 ++;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,16) )
			{
				iLifeGemCount += lpObj->pChaosBox[n].m_Durability;	// dump 140359CE0: the jewels by durability
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) )
			{
				iChaosGemCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iStuffCount_01 != 1 || iLifeGemCount != 3 || iChaosGemCount != 1 || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}
	
	if ( iCharmOfLuckCount > 10 )
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	LogChaosItem(lpObj, "Fenrir_03Level_Mix");
	g_Log.Add("[Fenrir Mix][Level 03] Chaos Mix Start");

	lpObj->ChaosSuccessRate = g_iFenrir_03Level_MixRate;
	lpObj->ChaosSuccessRate += iCharmOfLuckCount;
	int nChaosNeedMoney = 10000000;

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 140359CE0
	{
		int type = ITEMGET(13,37);
		int level = 0;
		int dur = 0;	// dump 140359F09: byte_140F0D8AC, 0 (nothing writes it), the durability of the kind
		int op1 = 1;

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, type , level, dur, op1, 0, 0, -1, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[Fenrir Mix][Level 03] [%s][%s] CBMix Success %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney,
			iCharmOfLuckCount);
		lpObj->ChaosLock = FALSE;	// dump 140359CE0 releases it on every path

	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[Fenrir Mix][Level 03] [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney,
			iCharmOfLuckCount);

		lpObj->ChaosLock = FALSE;
	}
}

void CMixSystem::Fenrir_04Upgrade_Mix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;
	int iStuffCount_01 = 0;
	int iLifeGemCount = 0;
	int iChaosGemCount = 0;
	int iAttackStuffCount = 0;
	int iDefendStuffCount = 0;
	int iAttackStuffPrice = 0;
	int iDefendStuffPrice = 0;
	int iInvalidItemCount = 0;
	DWORD iChaosMoney = 0;
	BOOL bFenrirDamageInc = FALSE;
	BOOL bFenrirDamageDec = FALSE;
	int iCharmOfLuckCount = 0;
	int iSpellStoneCount = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	// S22 IGC.GameServer_R_dump.exe sub_14035A000: the Jewels of Life and Chaos count by their stack (durability), the weapon /
	// armor only needs an additional option (no level) and no Lucky item, the Spell Stones ITEMGET(12,404..406) add 5% each
	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(13,37) && lpObj->pChaosBox[n].IsPeriodItem() == FALSE )
			{
				iStuffCount_01 ++;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,16) )
			{
				iLifeGemCount = (int)((float)iLifeGemCount + lpObj->pChaosBox[n].m_Durability);	// dump 14035A101
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(12,15) )
			{
				iChaosGemCount = (int)((float)iChaosGemCount + lpObj->pChaosBox[n].m_Durability);	// dump 14035A132
			}
			else if ( g_LuckyItemManager.IsLuckyItemEquipment(lpObj->pChaosBox[n].m_Type) == FALSE &&
					  lpObj->pChaosBox[n].m_Type >= ITEMGET(0,0) &&
					  lpObj->pChaosBox[n].m_Type < ITEMGET(6,0) &&
					  lpObj->pChaosBox[n].m_Option3 >= 1)
			{
				iAttackStuffCount++;
				iAttackStuffPrice += lpObj->pChaosBox[n].m_BuyMoney;
			}
			else if ( g_LuckyItemManager.IsLuckyItemEquipment(lpObj->pChaosBox[n].m_Type) == FALSE &&
					  lpObj->pChaosBox[n].m_Type >= ITEMGET(6,0) &&
					  lpObj->pChaosBox[n].m_Type < ITEMGET(12,0) &&
					  lpObj->pChaosBox[n].m_Option3 >= 1)
			{
				iDefendStuffCount++;
				iDefendStuffPrice += lpObj->pChaosBox[n].m_BuyMoney;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type >= ITEMGET(12,404) && lpObj->pChaosBox[n].m_Type <= ITEMGET(12,406) )	// dump 14035A2C5
			{
				iSpellStoneCount = (int)((float)iSpellStoneCount + lpObj->pChaosBox[n].m_Durability);
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iStuffCount_01 != 1 || iLifeGemCount != 5 || iChaosGemCount != 1 || ( iAttackStuffCount == 0 && iDefendStuffCount == 0 ) || iInvalidItemCount > 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}
	
	if ( iCharmOfLuckCount > 10 )
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	if ( iAttackStuffCount > 0 )
	{
		bFenrirDamageInc = TRUE;
		iChaosMoney = iAttackStuffPrice;
	}

	if ( iDefendStuffCount > 0 )
	{
		bFenrirDamageDec = TRUE;
		iChaosMoney = iDefendStuffPrice;
	}

	if ( bFenrirDamageInc && bFenrirDamageDec )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	if ( !bFenrirDamageInc && !bFenrirDamageDec )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	LogChaosItem(lpObj, "Fenrir_04Level_Mix");
	g_Log.Add("[Fenrir Mix][Level 04] Chaos Mix Start");

	int nChaosNeedMoney = 10000000;

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if ( iChaosMoney > 1000000 )
		iChaosMoney = 1000000;

	lpObj->ChaosSuccessRate = iChaosMoney * 100 / 1000000 + iSpellStoneCount * 5;	// dump 14035A3F9

	if ( lpObj->ChaosSuccessRate > 79 )
		lpObj->ChaosSuccessRate = 79;

	lpObj->ChaosSuccessRate += iCharmOfLuckCount;

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 14035A000
	{
		int type = ITEMGET(13,37);
		int level = 0;
		int dur = 255;
		int op1 = 1;
		int nop = 0;

		if ( bFenrirDamageInc )
		{
			nop |= 1;
		}

		if ( bFenrirDamageDec )
		{
			nop |= 2;
		}

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, type , level, dur, op1, 0, 0, -1, nop, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[Fenrir Mix][Level 04] [%s][%s] CBMix Success %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney,
			iCharmOfLuckCount);

	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[Fenrir Mix][Level 04] [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney,
			iCharmOfLuckCount);

		lpObj->ChaosLock = FALSE;
	}
}



void CMixSystem::ShieldPotionLv1_Mix(LPOBJ lpObj)
{
	int iHealthPotionCount = 0;
	int iInvalidItemCount = 0;
	int iChaosMixPrice = 0;
	int iCharmOfLuckCount = 0;

	if ( g_ShieldSystemOn == FALSE )
		return;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,3) )
			{
				iHealthPotionCount+=lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iInvalidItemCount > 0 || iHealthPotionCount != 3 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	if ( iCharmOfLuckCount > 10 )
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	iChaosMixPrice = g_iShieldPotionLv1MixMoney;
	int iChaosTaxMoney = iChaosMixPrice * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	iChaosMixPrice += iChaosTaxMoney;

	if ( iChaosMixPrice < 0 )
	{
		iChaosMixPrice = 0;
	}

	if ( lpObj->m_PlayerData->Money < iChaosMixPrice )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= iChaosMixPrice;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	LogChaosItem(lpObj, "PotionMix][ShieldPotion Lv1 Mix");
	g_Log.Add("[PotionMix][ShieldPotion Lv1 Mix] - Mix Start");
	
	int iRate = rand() % 100;
	iRate -= iCharmOfLuckCount;

	if ( iRate < g_iShieldPotionLv1MixSuccessRate )
	{
		int ItemNum = ITEMGET(14,35);

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ItemNum, 0, 1, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[ChaosMix][Shield Potion] Lv1 Potion Mix Success [%s][%s], Money(%d-%d), CharmRate : %d",
			lpObj->AccountID, lpObj->Name, 	lpObj->m_PlayerData->Money, iChaosMixPrice, iCharmOfLuckCount);
	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[ChaosMix][Shield Potion] Lv1 Potion Mix [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, 	g_iShieldPotionLv1MixSuccessRate,
			lpObj->m_PlayerData->Money, iChaosMixPrice, iCharmOfLuckCount);
	}

	lpObj->ChaosLock = FALSE;
}



void CMixSystem::ShieldPotionLv2_Mix(LPOBJ lpObj)
{
	int iHealthPotionCount = 0;
	int iInvalidItemCount = 0;
	int iChaosMixPrice = 0;
	int iCharmOfLuckCount = 0;

	if ( g_ShieldSystemOn == FALSE )	// dump 14035A875: CalcCharacter.ini [ShieldGage] ShieldSystem, as the Lv1 mix
		return;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,38) )
			{
				iHealthPotionCount+=lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iInvalidItemCount > 0 || iHealthPotionCount != 3 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	if ( iCharmOfLuckCount > g_EnchantItemMix.GetTalismanMaxPercent() )	// dump 14035A915: ChaosBox.ini [Common] TOLMaxPercent (Lv1 / Lv3: 10)
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	iChaosMixPrice = g_iShieldPotionLv2MixMoney;
	int iChaosTaxMoney = iChaosMixPrice * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	iChaosMixPrice += iChaosTaxMoney;

	if ( iChaosMixPrice < 0 )
	{
		iChaosMixPrice = 0;
	}

	if ( lpObj->m_PlayerData->Money < iChaosMixPrice )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= iChaosMixPrice;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	
	LogChaosItem(lpObj, "PotionMix][ShieldPotion Lv2 Mix");
	g_Log.Add("[PotionMix][ShieldPotion Lv2 Mix] - Mix Start");

	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	int iRate = rand() % 100;
	iRate -= iCharmOfLuckCount;

	if ( iRate < g_iShieldPotionLv2MixSuccessRate )
	{
		int ItemNum = ITEMGET(14,36);

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ItemNum, 0, 1, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[ChaosMix][Shield Potion] Lv2 Potion Mix Success [%s][%s], Money(%d-%d), CharmRate : %d",
			lpObj->AccountID, lpObj->Name, 	lpObj->m_PlayerData->Money, iChaosMixPrice, iCharmOfLuckCount);
	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[ChaosMix][Shield Potion] Lv2 Potion Mix [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, 	g_iShieldPotionLv2MixSuccessRate,
			lpObj->m_PlayerData->Money, iChaosMixPrice, iCharmOfLuckCount);
	}

	lpObj->ChaosLock = FALSE;
}

void CMixSystem::ShieldPotionLv3_Mix(LPOBJ lpObj)
{
	int iHealthPotionCount = 0;
	int iInvalidItemCount = 0;
	int iChaosMixPrice = 0;
	int iCharmOfLuckCount = 0;

	if ( g_ShieldSystemOn == FALSE )	// dump 14035AB85: CalcCharacter.ini [ShieldGage] ShieldSystem, as the Lv1 mix
		return;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,39) )
			{
				iHealthPotionCount+=lpObj->pChaosBox[n].m_Durability;
			}
			else if ( lpObj->pChaosBox[n].m_Type == ITEMGET(14,53) )	// Charm Of Luck
			{
				iCharmOfLuckCount += lpObj->pChaosBox[n].m_Durability;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iInvalidItemCount > 0 || iHealthPotionCount != 3 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	if ( iCharmOfLuckCount > 10 )
	{
		pMsg.Result = 0xF0;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	iChaosMixPrice = g_iShieldPotionLv3MixMoney;
	int iChaosTaxMoney = iChaosMixPrice * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	iChaosMixPrice += iChaosTaxMoney;

	if ( iChaosMixPrice < 0 )
	{
		iChaosMixPrice = 0;
	}

	if ( lpObj->m_PlayerData->Money < iChaosMixPrice )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= iChaosMixPrice;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	
	LogChaosItem(lpObj, "PotionMix][ShieldPotion Lv3 Mix");
	g_Log.Add("[PotionMix][ShieldPotion Lv3 Mix] - Mix Start");

	int iRate = rand() % 100;
	iRate -= iCharmOfLuckCount;

	if ( iRate < g_iShieldPotionLv3MixSuccessRate )
	{
		int ItemNum = ITEMGET(14,37);

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ItemNum, 0, 1, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		::gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[ChaosMix][Shield Potion] Lv3 Potion Mix Success [%s][%s], Money(%d-%d), CharmRate : %d",
			lpObj->AccountID, lpObj->Name, 	lpObj->m_PlayerData->Money, iChaosMixPrice, iCharmOfLuckCount);
	}
	else
	{
		ChaosBoxInit(lpObj);
		::GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);

		g_Log.Add("[ChaosMix][Shield Potion] Lv3 Potion Mix [%s][%s] CBMix Fail %d Money : %d-%d, CharmRate : %d",
			lpObj->AccountID, lpObj->Name, 	g_iShieldPotionLv3MixSuccessRate,
			lpObj->m_PlayerData->Money, iChaosMixPrice, iCharmOfLuckCount);
	}

	lpObj->ChaosLock = FALSE;
}



void CMixSystem::LotteryItemMix(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	int iLotteryItemCount = 0;
	int iCardID = 0;
	int iInvalidItemCount = 0;
	int iItemHeight = 0;
	int iItemWidth = 0;

	lpObj->ChaosLock = TRUE;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( g_ChaosCardManager.GetCard(lpObj->pChaosBox[n].m_Type) != NULL )
			{
				iLotteryItemCount++;
				iCardID = lpObj->pChaosBox[n].m_Type;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iInvalidItemCount > 0 || iLotteryItemCount != 1 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		if ( iLotteryItemCount != 1 )
		{
			g_Log.AddC(TColor::Red, "[ChaosCardMix] User Try do Mix without having Chaos Card - User(ID:%s,Name:%s)", lpObj->AccountID, lpObj->Name);
		}

		return;
	}

	CItem LotteryItem;
	CHAOS_CARD_INFO * lpCard = g_ChaosCardManager.GetCard(iCardID);	// S22 IGC.GameServer_R_dump.exe sub_1402C7840 (14035AF0D)

	if ( lpCard == NULL )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[ChaosCardMix] Lottery Item Mix Failed. Can't Get Chaos Card Info");	// dump 140A06520

		return;
	}

	if ( lpCard->lpLottery->GetItem(&LotteryItem) == -1 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[ChaosCardMix] Lottery Item Mix Failed. Can't Get Item from List.");	// dump 140A06470

		return;
	}

	// dump 14035AE40: the chaos box is logged once the item is drawn, and the inventory needs the place of that item
	LogChaosItem(lpObj, "ChaosCardMix");
	iItemHeight = ItemAttribute[LotteryItem.m_Type].Height;
	iItemWidth = ItemAttribute[LotteryItem.m_Type].Width;

	if ( !CheckInventoryEmptySpace(lpObj, iItemHeight, iItemWidth))
	{
		pMsg.Result = 0xF1;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, LotteryItem.m_Type,
		LotteryItem.m_Level, LotteryItem.m_Durability,
		LotteryItem.m_Option1, LotteryItem.m_Option2, LotteryItem.m_Option3,
		lpObj->m_Index, LotteryItem.m_NewOption, LotteryItem.m_SetOption, 0, LotteryItem.m_SocketOption, LotteryItem.m_BonusSocketOption);	// dump 14035B020: set, sockets and bonus option too

	gObjInventoryCommit(lpObj->m_Index);

	g_Log.Add("[ChaosCardMix] Chaos Card Item Mix Success [%s][%s]",
		lpObj->AccountID, lpObj->Name);

	BYTE btExOption[MAX_EXOPTION_SIZE];

	ItemIsBufExOption(btExOption, &LotteryItem);
	
	g_Log.Add("[ChaosCardMix] - User(ID:%s,Name:%s) Item(Name:%s,Type:%d,Level:%d,Dur:%d,Skill:%d,Luck:%d,AddOption:%d,Ex:(%d,%d,%d,%d,%d,%d))",
		lpObj->AccountID, lpObj->Name, ItemAttribute[LotteryItem.m_Type].Name,
		LotteryItem.m_Type, LotteryItem.m_Level, (int)LotteryItem.m_Durability,
		LotteryItem.m_Option1, LotteryItem.m_Option2, LotteryItem.m_Option3,
		btExOption[0], btExOption[1], btExOption[2], btExOption[3], btExOption[4], btExOption[5]);

	lpObj->ChaosLock = FALSE;	// dump 14035AE40 releases it after the success
}

void CMixSystem::SecromiconMix(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg;
	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	int first = 0;
	int second = 0;
	int third = 0;
	int fourth = 0;
	int fifth = 0;
	int sixth = 0;
	int invalid = 0;

	lpObj->ChaosLock = TRUE;

	for(int n=0;n<CHAOS_BOX_SIZE;++n)
	{
		if(lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,103))
				first++;
			else if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,104))
				second++;
			else if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,105))
				third++;
			else if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,106))
				fourth++;
			else if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,107))
				fifth++;
			else if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,108))
				sixth++;
			else
				invalid++;
		}
	}

	if(invalid)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	if(first == 1 && second == 1 && third == 1 && fourth == 1 && fifth == 1 && sixth == 1)
	{
		int iMixCost = g_ImperialGuardian.GetMixNeedZen();	
		int iMixTax = iMixCost * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;
		if(iMixTax < 0)
		iMixTax = 0;
		iMixCost += iMixTax;
		if(lpObj->m_PlayerData->Money < iMixCost)
		{
			pMsg.Result = CB_NOT_ENOUGH_ZEN;
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			lpObj->ChaosLock = FALSE;
			return;
		}
		LogChaosItem(lpObj, "SecromiconMix");
		lpObj->m_PlayerData->Money -= iMixCost;
		g_CastleSiegeSync.AddTributeMoney(iMixTax);
		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0,ITEMGET(14,109), 0, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[SecromiconMix] (%s)(%s) Success ItemID: %d", lpObj->AccountID, lpObj->Name, ITEMGET(14,109));
	}
	lpObj->ChaosLock = FALSE;
}

void CMixSystem::PremiumBoxMix(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg = {0};
	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	char SealedSilver = 0;
	char SealedGold = 0;
	char SilverKey = 0;
	char GoldKey = 0;
	char Invalid = 0;
	lpObj->ChaosLock = TRUE;

	for(int n=0;n<CHAOS_BOX_SIZE;++n)
	{
		if(lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,112))
				SilverKey++;
			else if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,113))
				GoldKey++;
			else if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,121))
				SealedGold++;
			else if(lpObj->pChaosBox[n].m_Type == ITEMGET(14,122))
				SealedSilver++;
			else
				Invalid++;
		}
	}

	if(Invalid)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}
	LogChaosItem(lpObj, "PremiumBoxMix");
	if(SealedSilver == 1 && SilverKey == 1)
	{
		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0,ITEMGET(14,124), 0, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[PremiumBoxMix] (%s)(%s) Success: Silver Box", lpObj->AccountID, lpObj->Name);

		lpObj->ChaosLock = FALSE;
		return;
	}
	else if(SealedGold == 1 && GoldKey == 1)
	{
		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0,ITEMGET(14,123), 0, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[PremiumBoxMix] (%s)(%s) Success: Golden Box", lpObj->AccountID, lpObj->Name);

		lpObj->ChaosLock = FALSE;
		return;
	}
	else
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}
}

// dump 14035B6F0: only White / Red / Gold Cherry Blossoms (14,88..90) in the box, their durability added up; the CherryBlossomMix.xml mix
// of the last blossom type with that total gives the event bag. No item clears the box with result 0, a bag result 2 / 3 (no
// item to create) with result 1 and no item; the item goes to the chaos box (255) and the DataServer answer sends the result
void CMixSystem::CherryBlossomMix(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	int iItemType = -1;
	int iItemCount = 0;
	int iInvalidItemCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == FALSE)
		{
			continue;
		}

		if (lpObj->pChaosBox[n].m_Type >= ITEMGET(14, 88) && lpObj->pChaosBox[n].m_Type <= ITEMGET(14, 90))
		{
			iItemCount = (int)((float)iItemCount + lpObj->pChaosBox[n].m_Durability);
			iItemType = lpObj->pChaosBox[n].m_Type;
		}
		else
		{
			iInvalidItemCount++;
		}
	}

	int iMixID = -1;

	if (iInvalidItemCount == 0)
	{
		for (std::map<int, CHERRYBLOSSOM_MIX>::iterator It = this->m_mapCherryBlossomMix.begin(); It != this->m_mapCherryBlossomMix.end(); It++)
		{
			if (It->second.iItemCode == iItemType && It->second.iItemCount == iItemCount)
			{
				iMixID = It->first;
				break;
			}
		}
	}

	if (iMixID == -1 || this->m_mapCherryBlossomMix[iMixID].iEventBagID == -1)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	LogChaosItem(lpObj, "CherryBlosssomMix");

	CItem Item;
	time_t Duration;

	int iBagResult = g_BagManager.GetItemFromBag(lpObj->m_Index, BAG_EVENT, this->m_mapCherryBlossomMix[iMixID].iEventBagID, lpObj->m_Index, false, Item, Duration);

	if (iBagResult == 0 || iBagResult == 2 || iBagResult == 3)
	{
		if (iBagResult != 0)
		{
			pMsg.Result = CB_SUCCESS;
			memset(pMsg.ItemInfo, 0xFF, 4);
		}

		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, Item.m_Type, Item.m_Level, Item.m_Durability, Item.m_Option1, Item.m_Option2, Item.m_Option3, lpObj->m_Index, Item.m_NewOption, Item.m_SetOption, Duration, Item.m_SocketOption, Item.m_BonusSocketOption);
	gObjInventoryCommit(lpObj->m_Index);

	g_Log.Add("[CherryBlossomMix] Item Mix Success [%s][%s]", lpObj->AccountID, lpObj->Name);

	lpObj->ChaosLock = FALSE;
}

// dump 140354C50 (no native caller): CherryBlossomMix.xml <Mix ID ItemCat ItemIndex ItemCount EventBagID>, the first Mix of an ID kept
void CMixSystem::LoadCherryBlossomMix(LPSTR szFile)
{
	this->m_mapCherryBlossomMix.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error - cannot load %s file (%s)", szFile, res.description());
		return;
	}

	for (pugi::xml_node node = file.child("CherryBlossomMix").child("Mix"); node; node = node.next_sibling())
	{
		CHERRYBLOSSOM_MIX Mix;

		Mix.iItemCode = (node.attribute("ItemCat").as_int(0) << 9) + node.attribute("ItemIndex").as_int(0);
		Mix.iItemCount = node.attribute("ItemCount").as_int(0);
		Mix.iEventBagID = node.attribute("EventBagID").as_int(-1);

		this->m_mapCherryBlossomMix.insert(std::pair<int, CHERRYBLOSSOM_MIX>(node.attribute("ID").as_int(0), Mix));
	}
}

// dump 14035BA40: 50 Maple Leaves (14,504) by durability and nothing else, reward from the event bag 82 (Mix_Maple_Leaf_Reward)
void CMixSystem::MapleLeafMix(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg;
	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	int iLeafCount = 0;
	int iInvalidItemCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == FALSE)
		{
			continue;
		}

		if (lpObj->pChaosBox[n].m_Type == ITEMGET(14,504))
		{
			iLeafCount += (int)lpObj->pChaosBox[n].m_Durability;
		}
		else
		{
			iInvalidItemCount++;
		}
	}

	if (iLeafCount != 50 || iInvalidItemCount != 0)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	LogChaosItem(lpObj, "MapleLeafMix");

	CItem Item;
	time_t Duration;

	int iBagResult = g_BagManager.GetItemFromBag(lpObj->m_Index, BAG_EVENT, EVENTBAG_MAPLELEAF, lpObj->m_Index, false, Item, Duration);

	// dump 14035BA40: no item clears the chaos box with result 0, a bag result 2 / 3 (no item to create) with result 1 and no item
	if (iBagResult == 0 || iBagResult == 2 || iBagResult == 3)
	{
		if (iBagResult != 0)
		{
			pMsg.Result = CB_SUCCESS;
			memset(pMsg.ItemInfo, 0xFF, 4);
		}

		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_AUTUMN, -1);	// dump 14035BB83

	ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, Item.m_Type, Item.m_Level, Item.m_Durability, Item.m_Option1, Item.m_Option2, Item.m_Option3, lpObj->m_Index, Item.m_NewOption, Item.m_SetOption, Duration, Item.m_SocketOption, Item.m_BonusSocketOption);
	gObjInventoryCommit(lpObj->m_Index);	// dump 14035BA40: no answer here, the DataServer answer of the item sends it

	g_Log.Add("[MapleLeafMix] Item Mix Success [%s][%s]", lpObj->AccountID, lpObj->Name);

	lpObj->ChaosLock = FALSE;
}

void CMixSystem::ItemRefineMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;

	// dump 14035BCF0: the seed sphere in the box gives the weapon (the last one found), the 14,180..14,188 materials are accepted without
	// being counted, a socket item of level 7 or more with an option adds its price to the rate and every Talisman of Luck 10; the dump
	// checks no recipe count (without a seed sphere the request carries the unknown item 0xFFFF)
	static const WORD s_SeedSphereWeapon[12][2] =
	{
		{ ITEMGET(14,191), ITEMGET(0,29) }, { ITEMGET(14,192), ITEMGET(0,36) }, { ITEMGET(14,193), ITEMGET(0,37) },
		{ ITEMGET(14,194), ITEMGET(3,12) }, { ITEMGET(14,195), ITEMGET(2,20) }, { ITEMGET(14,196), ITEMGET(4,25) },
		{ ITEMGET(14,197), ITEMGET(4,26) }, { ITEMGET(14,198), ITEMGET(5,35) }, { ITEMGET(14,199), ITEMGET(5,37) },
		{ ITEMGET(14,200), ITEMGET(0,30) }, { ITEMGET(14,202), ITEMGET(5,32) }, { ITEMGET(14,201), ITEMGET(2,19) },
	};

	WORD ItemType = 0xFFFF;
	int SocketValue = 0;
	BYTE Invalid = 0;
	int iCharmOfLuckCount = 0;

	PMSG_CHAOSMIXRESULT pMsg;
	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	for(int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if(lpItem->IsItem() == FALSE)
		{
			continue;
		}

		bool bSeedSphere = false;

		for (int i = 0; i < 12; i++)
		{
			if (lpItem->m_Type == s_SeedSphereWeapon[i][0])
			{
				ItemType = s_SeedSphereWeapon[i][1];
				bSeedSphere = true;
				break;
			}
		}

		if (bSeedSphere == true || (lpItem->m_Type >= ITEMGET(14,180) && lpItem->m_Type <= ITEMGET(14,188)))
		{
			continue;
		}

		if(g_SocketOptionSystem.IsSocketItem(lpItem) && lpItem->m_Level >= 7 && lpItem->m_Option3 >= 1)
		{
			SocketValue += lpItem->m_BuyMoney;
		}
		else if(lpItem->m_Type == ITEMGET(14,53))
		{
			iCharmOfLuckCount += 10;
		}
		else
		{
			Invalid++;
		}
	}

	if(Invalid)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	LogChaosItem(lpObj, "SocketWeaponMix");
	g_Log.Add("[SocketWeaponMix] Chaos Mix Start");

	int nChaosNeedMoney = g_ConfigRead.mix.SocketWeaponRequireMoney;

	int iChaosTaxMoney = (int)((__int64)nChaosNeedMoney * (__int64)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / (__int64)100);

	if ( iChaosTaxMoney < 0 )
	{
		iChaosTaxMoney = 0;
	}

	nChaosNeedMoney += iChaosTaxMoney;

	if ( nChaosNeedMoney < 0 )
	{
		nChaosNeedMoney = 0;
	}

	if ( lpObj->m_PlayerData->Money < nChaosNeedMoney )
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		
		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	lpObj->ChaosSuccessRate = SocketValue / 360000;
	lpObj->ChaosSuccessRate += iCharmOfLuckCount;

	if (lpObj->ChaosSuccessRate > g_ConfigRead.mix.SocketWeaponMaxRate)
	{
		lpObj->ChaosSuccessRate = g_ConfigRead.mix.SocketWeaponMaxRate;
	}

	lpObj->ChaosMoney = g_ConfigRead.mix.SocketWeaponRequireMoney;

	if ( this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true )	// dump 14035BCF0
	{
		CItem Item;
		Item.m_Type = ItemType;

		Item.m_Level = 0;
		Item.m_Option2 = (rand()%10000) < 2000 ? TRUE : FALSE;
		Item.m_Option1 = TRUE;
		Item.m_Option3 = 0;

		BYTE SocketOption[5];

		for (int i = 0; i < 5; i++)
		{
			SocketOption[i] = -1;
		}

		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0,Item.m_Type, Item.m_Level, 0, Item.m_Option1, Item.m_Option2, Item.m_Option3, lpObj->m_Index, Item.m_NewOption, 0, 0, SocketOption, 0);
		gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[SocketWeaponMix] [%s][%s] Mix Success.", lpObj->AccountID, lpObj->Name);
	}
	else
	{
		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, pMsg.h.size);
		g_Log.Add("[SocketWeaponMix] [%s][%s] Mix Failed.", lpObj->AccountID, lpObj->Name);
	}

	lpObj->ChaosLock = FALSE;
}

void CMixSystem::SummonsMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = true;

	int Summons1Count = 0;
	int Summons2Count = 0;
	int Summons3Count = 0;
	int nChaosNeedMoney = 0;
	int MixGrade = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			switch (lpObj->pChaosBox[n].m_Type)
			{
				case ITEMGET(14,210):
					Summons1Count++;
					break;
				case ITEMGET(14,211):
					Summons2Count++;
					break;
				case ITEMGET(14,212):
					Summons3Count++;
					break;
			}
		}
	}

	PMSG_CHAOSMIXRESULT pMsg;
	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));

	pMsg.Result = CB_ERROR;

	if (lpObj->Level < 10)
	{
		pMsg.Result = CB_LOW_LEVEL_USER;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));

		lpObj->ChaosLock = FALSE;
		return;
	}

	if (Summons1Count == 2)
	{
		MixGrade = 1;
		nChaosNeedMoney = 100000;
		lpObj->ChaosSuccessRate = 50;
	}

	else if(Summons1Count == 1 && Summons2Count == 1)
	{
		MixGrade = 2;
		nChaosNeedMoney = 200000;
		lpObj->ChaosSuccessRate = 50;
	}

	else if (Summons1Count == 1 && Summons3Count == 1)
	{
		MixGrade = 3;
		nChaosNeedMoney = 300000;
		lpObj->ChaosSuccessRate = 40;
	}

	else
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));	// dump 14035C1B0: result 0 and the lock released
		lpObj->ChaosLock = FALSE;
		return;
	}

	int iChaosTaxMoney = nChaosNeedMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;
	
	if (iChaosTaxMoney < 0)
		iChaosTaxMoney = 0;

	nChaosNeedMoney += iChaosTaxMoney;

	if (nChaosNeedMoney < 0)
		nChaosNeedMoney = 0;

	if (lpObj->m_PlayerData->Money < nChaosNeedMoney)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));

		lpObj->ChaosLock = FALSE;
		return;
	}

	this->LogChaosItem(lpObj, "SummonsMix");
	g_Log.Add("[SummonsMix] Chaos Mix Start");

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if (this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true)	// dump 14035C1B0
	{
		int itemtype;

		if (MixGrade == 1)
		{
			itemtype = ITEMGET(14, 211);
		}

		else if (MixGrade == 2)
		{
			itemtype = ITEMGET(14, 212);
		}

		else if (MixGrade == 3)
		{
			itemtype = ITEMGET(14, 213);
		}

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, itemtype, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);	// dump 14035C1B0: only the type, durability of the kind
		gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[SummonsMix][%s][%s] CBMix Success %d Money : %d - %d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney);
	}

	else
	{
		this->ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		g_Log.Add("[SummonsMix] [%s][%s] CBMix Fail %d Money : %d-%d",
			lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney);
	}

	lpObj->ChaosLock = FALSE;
}

void CMixSystem::DSFRewardMix(LPOBJ lpObj)
{
	lpObj->ChaosLock = TRUE;

	int BadgeItemCount = 0;
	int ChaosItemCount = 0;
	int JewelOfSoul10BundleCount = 0;
	int JewelOfBless10BundleCount = 0;
	int JewelOfLife10BundleCount = 0;
	int InvalidItemCount = 0;

	// Mix.bmd 76: 10 Jewels of Bless, Soul and Life as stacks; the bundles 12,30 / 12,31 / 12,136 of older clients count as 10

	for (int i = 0; i < CHAOS_BOX_SIZE; i++)
	{
		if (lpObj->pChaosBox[i].IsItem() == TRUE)
		{
			if (lpObj->pChaosBox[i].m_Type == ITEMGET(12,15))
			{
				ChaosItemCount += (int)lpObj->pChaosBox[i].m_Durability;
			}

			else if (lpObj->pChaosBox[i].m_Type == ITEMGET(14,16))
			{
				JewelOfLife10BundleCount += (int)lpObj->pChaosBox[i].m_Durability;
			}

			else if (lpObj->pChaosBox[i].m_Type == ITEMGET(14,13))
			{
				JewelOfBless10BundleCount += (int)lpObj->pChaosBox[i].m_Durability;
			}

			else if (lpObj->pChaosBox[i].m_Type == ITEMGET(14,14))
			{
				JewelOfSoul10BundleCount += (int)lpObj->pChaosBox[i].m_Durability;
			}

			else if (lpObj->pChaosBox[i].m_Type == ITEMGET(12,136))
			{
				JewelOfLife10BundleCount += 10;
			}

			else if (lpObj->pChaosBox[i].m_Type == ITEMGET(12,30))
			{
				JewelOfBless10BundleCount += 10;
			}

			else if (lpObj->pChaosBox[i].m_Type == ITEMGET(12,31))
			{
				JewelOfSoul10BundleCount += 10;
			}

			else if (lpObj->pChaosBox[i].m_Type == ITEMGET(13,277))
			{
				BadgeItemCount++;
			}

			else
			{
				InvalidItemCount++;
			}
		}
	}

	PMSG_CHAOSMIXRESULT pMsg;
	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	if (ChaosItemCount != 1 || JewelOfLife10BundleCount != 10 || JewelOfBless10BundleCount != 10 || JewelOfSoul10BundleCount != 10 || BadgeItemCount != 1 || InvalidItemCount != 0)
	{
		lpObj->ChaosLock = FALSE;
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	int nChaosNeedMoney = 10000000;
	int iChaosTaxMoney = nChaosNeedMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;
	
	if (iChaosTaxMoney < 0)
		iChaosTaxMoney = 0;

	nChaosNeedMoney += iChaosTaxMoney;
	lpObj->ChaosSuccessRate = 100;

	if (lpObj->m_PlayerData->Money < nChaosNeedMoney)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));

		lpObj->ChaosLock = FALSE;
		return;
	}

	this->LogChaosItem(lpObj, "DSF Reward Mix");
	g_Log.Add("[DSF Reward Mix] Chaos Mix Start");

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	int iItemNum = ITEMGET(13,268);

	::ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, iItemNum, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
	::gObjInventoryCommit(lpObj->m_Index);
	::g_Log.Add("[DSF Reward Mix] [%s][%s] CBMix Success Money : %d-%d",
		lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Money, nChaosNeedMoney);

	lpObj->ChaosLock = FALSE;
}

// dump 14035CB70 (CMixSystem::EarringItemMix): Lapidary Stones (13,510) from 2 excellent rings (2 stones), 2 excellent pendants
// (3), 2 earrings (4) or 10 of one jewel (1: Soul, Life, Creation, Guardian, Harmony or Chaos), 50000 zen. The kind of the last
// item in the box decides the mix; the stone count is the durability of the created stack (ItemCreate +10)
void CMixSystem::EarringItemMix(LPOBJ lpObj)
{
	enum { EARRING_MIX_RING = 0, EARRING_MIX_PENDANT = 1, EARRING_MIX_EARRING = 2, EARRING_MIX_JEWEL = 3 };

	static const int iJewel[6] = { ITEMGET(14,14), ITEMGET(14,16), ITEMGET(14,22), ITEMGET(14,31), ITEMGET(14,42), ITEMGET(12,15) };
	int iJewelCount[6] = { 0, 0, 0, 0, 0, 0 };
	int iKindCount[3] = { 0, 0, 0 };
	int iMixKind = -1;
	int iInvalid = 0;

	lpObj->ChaosLock = TRUE;

	for (int i = 0; i < CHAOS_BOX_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pChaosBox[i];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		int iKindA = GetItemKindA(lpItem->m_Type);

		if (iKindA == ITEM_KIND_A_RING && lpItem->IsExtItem() == TRUE)
		{
			iMixKind = EARRING_MIX_RING;
			iKindCount[EARRING_MIX_RING]++;
		}
		else if (iKindA == ITEM_KIND_A_PENDANT && lpItem->IsExtItem() == TRUE)
		{
			iMixKind = EARRING_MIX_PENDANT;
			iKindCount[EARRING_MIX_PENDANT]++;
		}
		else if (iKindA == ITEM_KIND_A_EARRING)
		{
			iMixKind = EARRING_MIX_EARRING;
			iKindCount[EARRING_MIX_EARRING]++;
		}
		else if (GetItemKindB(lpItem->m_Type) == ITEM_KIND_B_COMMON_JEWEL)
		{
			iMixKind = EARRING_MIX_JEWEL;

			for (int n = 0; n < 6; n++)
			{
				if (lpItem->m_Type == iJewel[n])
				{
					iJewelCount[n] += (int)lpItem->m_Durability;
				}
			}
		}
		else
		{
			iInvalid++;
		}
	}

	bool bValid = false;

	if (iInvalid == 0 && iMixKind != -1)
	{
		if (iMixKind == EARRING_MIX_JEWEL)
		{
			for (int n = 0; n < 6; n++)
			{
				bValid |= (iJewelCount[n] == 10);
			}
		}
		else
		{
			bValid = (iKindCount[iMixKind] == 2);
		}
	}

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_INCORRECT_MIX_ITEMS;

	if (bValid == false)
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	if (lpObj->m_PlayerData->Money < 50000)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	static const BYTE btStoneCount[4] = { 2, 3, 4, 1 };

	this->LogChaosItem(lpObj, "EarringItemMix");

	lpObj->m_PlayerData->Money -= 50000;
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	::ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ITEMGET(13,510), 0, btStoneCount[iMixKind], 0, 0, 0, -1, 0, 0, 0, 0, 0);
	::gObjInventoryCommit(lpObj->m_Index);
	g_Log.Add("[EarringItemMix] [%s][%s] CBMix Success, Lapidary Stone x%d", lpObj->AccountID, lpObj->Name, btStoneCount[iMixKind]);

	lpObj->ChaosLock = FALSE;
}

// dump 14035F840 (CMixSystem::LQEarringItemMix): mass mix of 2 excellent rings (KindB 31), 2 excellent pendants (KindB 29/30) or 2
// earrings (KindB 77) per mix, the kind of the last item decides and only its count is checked (jewels are not accepted); 50000 zen
// per mix without tax, every mix succeeds with 2 / 3 / 4 Lapidary Stones (13,510)
void CMixSystem::EarringItemMix_Multi(LPOBJ lpObj, int iMixCount)
{
	enum { EARRING_MIX_RING = 0, EARRING_MIX_PENDANT = 1, EARRING_MIX_EARRING = 2 };

	int iKindCount[3] = { 0, 0, 0 };
	int iMixKind = -1;
	int iInvalid = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	for (int i = 0; i < CHAOS_BOX_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pChaosBox[i];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		int iKindB = GetItemKindB(lpItem->m_Type);

		if (iKindB == ITEM_KIND_B_RING && lpItem->IsExtItem() == TRUE)
		{
			iMixKind = EARRING_MIX_RING;
			iKindCount[EARRING_MIX_RING]++;
		}
		else if ((iKindB == ITEM_KIND_B_PENDANT_PHYSICAL_ATTACK || iKindB == ITEM_KIND_B_PENDANT_MAGIC_ATTACK) && lpItem->IsExtItem() == TRUE)
		{
			iMixKind = EARRING_MIX_PENDANT;
			iKindCount[EARRING_MIX_PENDANT]++;
		}
		else if (iKindB == ITEM_KIND_B_EARRING)
		{
			iMixKind = EARRING_MIX_EARRING;
			iKindCount[EARRING_MIX_EARRING]++;
		}
		else
		{
			iInvalid++;
		}
	}

	if (iInvalid != 0 || iMixKind == -1 || iKindCount[iMixKind] != 2 * iMixCount)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->LogChaosItem(lpObj, "[LQMIX] EarringItemMix");
	g_Log.Add("[LQMIX][EarringItemMix] Chaos Mix Start [%s][%s] Cnt:[%d]", lpObj->AccountID, lpObj->Name, iMixCount);

	int iNeedMoney = 50000 * iMixCount;

	if (lpObj->m_PlayerData->Money < iNeedMoney)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= iNeedMoney;
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	static const BYTE btStoneCount[3] = { 2, 3, 4 };

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		Result.Add(ITEMGET(13,510), 0, btStoneCount[iMixKind]);
		btSuccess[i / 8] |= 1 << (i % 8);
		g_Log.Add("[LQMix][EarringItemMix] [%s][%s] CBMix Success %d Try : %d TotalMoney : %d-%d", lpObj->AccountID, lpObj->Name,
			lpObj->ChaosSuccessRate, i, lpObj->m_PlayerData->Money, iNeedMoney);
	}

	this->MassMixResultSend(lpObj, iMixCount, btSuccess);
	this->MassMixItemCreate(lpObj, Result);
	::gObjInventoryCommit(lpObj->m_Index);
	lpObj->ChaosLock = FALSE;
}

// dump 14035C7A0 / 14035F380: the Spirit Stones an item of the box gives, ChaosBox.ini [SpellStone] (g_ConfigRead+6798..6808): a
// mastery item (ItemKindA 15/18) that is ancient gives Top Grade Spirit Stones (12,99), another ancient item Greater (12,406), an
// excellent item that is not an archangel weapon Intermediate (12,405), any other Lesser (12,404). false when the item is below
// StoneCreateItemMinLevel or its additional option is below StoneCreateItemMinOption
static bool GetSpellStoneOfItem(CItem * lpItem, int & iStoneCode, int & iStoneCount)
{
	int iCategory = ItemAttribute[lpItem->m_Type].ItemCategory;
	int iKindA = GetItemKindA(lpItem->m_Type);

	if ((iKindA == 15 || iKindA == 18) && lpItem->IsSetItem() != FALSE)
	{
		iStoneCode = ITEMGET(12,99);
		iStoneCount = g_ConfigRead.mix.SpellStoneCreateCount[3];
	}
	else if (lpItem->IsSetItem() != FALSE)
	{
		iStoneCode = ITEMGET(12,406);
		iStoneCount = g_ConfigRead.mix.SpellStoneCreateCount[2];
	}
	else if (lpItem->IsExtItem() != FALSE && iCategory != ITEMTYPE_ANGEL && iCategory != ITEMTYPE_BLESSED_ARCHANGEL)
	{
		iStoneCode = ITEMGET(12,405);
		iStoneCount = g_ConfigRead.mix.SpellStoneCreateCount[1];
	}
	else
	{
		iStoneCode = ITEMGET(12,404);
		iStoneCount = g_ConfigRead.mix.SpellStoneCreateCount[0];
	}

	return lpItem->m_Level >= g_ConfigRead.mix.SpellStoneCreateItemMinLevel && lpItem->m_Option3 >= g_ConfigRead.mix.SpellStoneCreateItemMinOption;
}

// an item that can be exchanged: ItemList Type 1 (normal items) or any with AllowMixAllItem
static bool IsSpellStoneMixItem(CItem * lpItem)
{
	return ItemAttribute[lpItem->m_Type].ItemCategory == ITEMTYPE_NORMAL || g_ConfigRead.mix.SpellStoneAllowMixAllItem == true;
}

// dump 14035C7A0 (CMixSystem::SpellStoneMix): one item of the box becomes its Spirit Stones (GetSpellStoneOfItem) for MixRequireMoney +
// tax; items that cannot be exchanged are ignored (and lost), a low item before a valid one fails with 7. A stone count of 0 in the
// ini makes the mix fail and lose the box
void CMixSystem::SpellStoneMix(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	int iItemCount = 0;
	int iStoneCode = -1;
	int iStoneCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if (lpItem->IsItem() == FALSE || IsSpellStoneMixItem(lpItem) == false)
		{
			continue;
		}

		int iCode = -1;
		int iCount = 0;

		if (GetSpellStoneOfItem(lpItem, iCode, iCount) == true)
		{
			iStoneCode = iCode;
			iStoneCount = iCount;
			iItemCount++;
		}
		else if (iStoneCode == -1)
		{
			iItemCount = 0;
			break;
		}
	}

	if (iItemCount != 1)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	int iNeedMoney = g_ConfigRead.mix.SpellStoneMixRequireMoney;
	int iTaxMoney = iNeedMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if (iTaxMoney < 0)
	{
		iTaxMoney = 0;
	}

	iNeedMoney += iTaxMoney;

	if (lpObj->m_PlayerData->Money < iNeedMoney)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= iNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if (iStoneCount == 0)
	{
		this->ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[SpellStone] [%s][%s] CBMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate,
			lpObj->m_PlayerData->Money, iNeedMoney);
		lpObj->ChaosLock = FALSE;
		return;
	}

	ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, iStoneCode, 0, iStoneCount, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
	gObjInventoryCommit(lpObj->m_Index);
}

// dump 14035F380 (CMixSystem::LQSpellStoneMix): one exchangeable item per mix (the count must be the mix count), MixRequireMoney x
// count + tax; each try takes the next item and succeeds when it is high enough and its stone count is not 0
void CMixSystem::SpellStoneMix_Multi(LPOBJ lpObj, int iMixCount)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	std::vector<int> vtPos;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE && IsSpellStoneMixItem(&lpObj->pChaosBox[n]) == true)
		{
			vtPos.push_back(n);
		}
	}

	if ((int)vtPos.size() != iMixCount)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->LogChaosItem(lpObj, "[LQMIX] SpellStoneMix");
	g_Log.Add("[LQMIX][SpellStoneMix] Chaos Mix Start [%s][%s] Cnt:[%d]", lpObj->AccountID, lpObj->Name, iMixCount);

	int iNeedMoney = g_ConfigRead.mix.SpellStoneMixRequireMoney * iMixCount;
	int iTaxMoney = iNeedMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if (iTaxMoney < 0)
	{
		iTaxMoney = 0;
	}

	iNeedMoney += iTaxMoney;

	if (iNeedMoney < 0)
	{
		iNeedMoney = 0;
	}

	if (lpObj->m_PlayerData->Money < iNeedMoney)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= iNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		int iStoneCode = -1;
		int iStoneCount = 0;

		if (GetSpellStoneOfItem(&lpObj->pChaosBox[vtPos[i]], iStoneCode, iStoneCount) == true && iStoneCount != 0)
		{
			Result.Add(iStoneCode, 0, iStoneCount);
			btSuccess[i / 8] |= 1 << (i % 8);
			g_Log.Add("[LQMix][SpellStoneMix] [%s][%s] CBMix Success %d Try : %d TotalMoney : %d-%d", lpObj->AccountID, lpObj->Name,
				lpObj->ChaosSuccessRate, i, lpObj->m_PlayerData->Money, iNeedMoney);
		}
		else
		{
			g_Log.Add("[LQMix][SpellStoneMix] [%s][%s] CBMix Fail %d Try : %d TotalMoney : %d-%d", lpObj->AccountID, lpObj->Name,
				lpObj->ChaosSuccessRate, i, lpObj->m_PlayerData->Money, iNeedMoney);
		}
	}

	this->MassMixResultSend(lpObj, iMixCount, btSuccess);

	if (Result.btCount == 0)
	{
		this->ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->MassMixItemCreate(lpObj, Result);
	gObjInventoryCommit(lpObj->m_Index);
	lpObj->ChaosLock = FALSE;
}

// dump 14035D400 (GoldGloryBoxMix) / 14035D580 (SilverGloryBoxMix) / 140360010 (LQGoldGloryBoxMix) / 1403602C0 (LQSilverGloryBoxMix):
// a Gold Key (14,113) and a Sealed Golden Box of Glory (20,397) per mix (counted by items, nothing else) open a Golden Box of Glory
// (20,395); a Silver Key (14,112) and a Sealed Silver Box of Glory (20,398) a Silver Box of Glory (20,396). The single silver mix of
// the dump creates a Silver Box (14,124) instead (as here). No money, always succeeds
void CMixSystem::GloryBoxMix(LPOBJ lpObj, int iMixCount, bool bGold)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	int iKey = (bGold == true) ? ITEMGET(14,113) : ITEMGET(14,112);
	int iSealedBox = (bGold == true) ? ITEMGET(20,397) : ITEMGET(20,398);
	const char * szMix = (bGold == true) ? "GoldGloryBoxMix" : "SilverGloryBoxMix";
	int iKeyCount = 0;
	int iBoxCount = 0;
	int iInvalidCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == FALSE)
		{
			continue;
		}

		if (lpObj->pChaosBox[n].m_Type == iKey)
		{
			iKeyCount++;
		}
		else if (lpObj->pChaosBox[n].m_Type == iSealedBox)
		{
			iBoxCount++;
		}
		else
		{
			iInvalidCount++;
		}
	}

	if (iMixCount == 1 && iInvalidCount == 0)
	{
		this->LogChaosItem(lpObj, (LPSTR)szMix);	// dump 14035D400 / 14035D580: logged before the key / box counts are checked
	}

	if (iInvalidCount != 0 || iKeyCount != iMixCount || iBoxCount != iMixCount || iMixCount < 1)
	{
		if (iMixCount == 1)
		{
			pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		}

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	if (iMixCount == 1)
	{
		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, (bGold == true) ? ITEMGET(20,395) : ITEMGET(14,124), 0, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);
		g_Log.Add("[%s] (%s)(%s) Success: %s Box of Glory", szMix, lpObj->AccountID, lpObj->Name, (bGold == true) ? "Golden" : "Silver");
		lpObj->ChaosLock = FALSE;	// dump 14035D400 / 14035D580 release it on every path
		return;
	}

	int iResult = (bGold == true) ? ITEMGET(20,395) : ITEMGET(20,396);

	g_Log.Add("[LQMix][%s] Chaos Mix Start [%s][%s] Cnt:[%d] ResultItem:[%d]", szMix, lpObj->AccountID, lpObj->Name, iMixCount, iResult);

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		Result.Add(iResult, 0, 1);
		btSuccess[i / 8] |= 1 << (i % 8);
		g_Log.Add("[LQMix][%s] [%s][%s] CBMix Success Try: %d", szMix, lpObj->AccountID, lpObj->Name, i);
	}

	this->MassMixResultSend(lpObj, iMixCount, btSuccess);
	this->MassMixItemCreate(lpObj, Result);
	gObjInventoryCommit(lpObj->m_Index);
	lpObj->ChaosLock = FALSE;
}


// dump 1405F24C0 (C1 88, mix count at +3, WORD mix ID at +4): 2..32 mixes of a mix with a mass mix (else 2); its result item fits
// count times in an empty chaos box and then in the inventory (1) or not (0). The Jewel of Harmony restore makes no item (1)
void CMixSystem::CheckEmptySpace_MultiMix(PMSG_REQ_CHAOS_MULTIMIX_CHECK * aRecv, int aIndex)	// dump 1405F24C0
{
	if (!gObjIsConnectedGP(aIndex))
	{
		return;
	}

	PMSG_ANS_CHAOS_MULTIMIX_CHECK pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0x88, sizeof(pMsg));
	pMsg.btResult = 0;

	int iItemCode = -1;

	if (aRecv->btMixCount >= 2 && aRecv->btMixCount <= 32)
	{
		switch (aRecv->wMixID)
		{
			case CHAOS_TYPE_DEVILSQUARE:			iItemCode = ITEMGET(14,19); break;
			case CHAOS_TYPE_DINORANT:				iItemCode = ITEMGET(13,3); break;
			case CHAOS_TYPE_FRUIT:					iItemCode = ITEMGET(13,15); break;
			case CHAOS_TYPE_BLOODCASTLE:			iItemCode = ITEMGET(13,18); break;
			case CHAOS_TYPE_BLESS_POTION:
			case CHAOS_TYPE_SOUL_POTION:			iItemCode = ITEMGET(14,7); break;
			case CHAOS_TYPE_LIFE_STONE:				iItemCode = ITEMGET(13,11); break;
			case CHAOS_TYPE_SHIELD_POTION_LV1:		iItemCode = ITEMGET(14,35); break;
			case CHAOS_TYPE_SHIELD_POTION_LV2:		iItemCode = ITEMGET(14,36); break;
			case CHAOS_TYPE_SHIELD_POTION_LV3:		iItemCode = ITEMGET(14,37); break;
			case CHAOS_TYPE_JEWELOFHARMONY_PURITY:	iItemCode = ITEMGET(14,42); break;
			case CHAOS_TYPE_JEWELOFHARMONY_MIX_SMELTINGITEM:	iItemCode = ITEMGET(14,43); break;
			case CHAOS_TYPE_PREMIUM_BOX:			iItemCode = ITEMGET(14,124); break;
			case CHAOS_TYPE_SPELL_STONE:			iItemCode = ITEMGET(12,404); break;
			case CHAOS_TYPE_EARRING:				iItemCode = ITEMGET(13,510); break;
			case CHAOS_TYPE_ARTIFACT:				iItemCode = ITEMGET(20,96); break;
			case CHAOS_TYPE_GOLD_GLORY_BOX:			iItemCode = ITEMGET(20,397); break;
			case CHAOS_TYPE_SILVER_GLORY_BOX:		iItemCode = ITEMGET(20,398); break;
			case CHAOS_TYPE_JEWELOFHARMONY_RESTORE_ITEM:
				pMsg.btResult = 1;
				IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
				return;
		}
	}

	if (iItemCode == -1)
	{
		pMsg.btResult = 2;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	CItem MixItem;
	MixItem.m_Type = iItemCode;

	int iWidth = 0;
	int iHeight = 0;
	MixItem.GetSize(iWidth, iHeight);

	// dump 140677D40 / 140677E60. Defect of the original, fixed: 140677E60 writes only TempMap[0] (no cell index) for every cell
	// of the item, so the next items can overlap and the space test passes when the results do not fit; here the whole
	// rectangle of each placed result is marked
	BYTE TempChaosBoxMap[CHAOS_BOX_MAP_SIZE];
	memset(TempChaosBoxMap, 0xFF, sizeof(TempChaosBoxMap));

	for (int n = 0; n < aRecv->btMixCount; n++)
	{
		bool bPlaced = false;

		for (int y = 0; y < 4 && bPlaced == false; y++)
		{
			for (int x = 0; x < 8 && bPlaced == false; x++)
			{
				if (TempChaosBoxMap[y * 8 + x] != 0xFF || gObjMapRectCheck(TempChaosBoxMap, x, y, 8, 4, iWidth, iHeight) == 0xFF)
				{
					continue;
				}

				for (int h = 0; h < iHeight; h++)
				{
					memset(&TempChaosBoxMap[(y + h) * 8 + x], 1, iWidth);
				}

				bPlaced = true;
			}
		}

		if (bPlaced == false)
		{
			IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}
	}

	pMsg.btResult = (gObjChaosBoxPutItemTest(aIndex, MixItem, aRecv->btMixCount) == true) ? 1 : 0;	// dump 14067F9E0
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 14035E8E0 (CMixSystem::LQBlessPotionMix) / 14035EC90 (CMixSystem::LQSoulPotionMix): only Jewels of Bless (14,13) / Soul (14,14),
// counted by durability (stacks), exactly the mix count and 25 at most; 100000 / 50000 zen per jewel + tax, one roll of rate 100 for
// the whole box and one stack of 10 Siege Potions (14,7) per jewel (level 0 / 1). The soul mix counts the SeasonPass mission 13
static void PotionChaosMix_Multi(CMixSystem * lpMix, LPOBJ lpObj, int iMixCount, bool bSoul)
{
	if (iMixCount == 0)
	{
		return;
	}

	const char * szMix = (bSoul == true) ? "SoulPotionMix" : "BlessPotionMix";
	int iJewel = (bSoul == true) ? ITEMGET(14,14) : ITEMGET(14,13);

	lpObj->ChaosLock = TRUE;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	int iJewelCount = 0;
	int iInvalidItemCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if (lpObj->pChaosBox[n].m_Type == iJewel)
			{
				iJewelCount = (int)((float)iJewelCount + lpObj->pChaosBox[n].m_Durability);
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if (iJewelCount != iMixCount || iInvalidItemCount > 0)
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	if (iJewelCount > 25)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 841));	// dump 14035E8E0 / 14035EC90
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	char szLog[64];
	sprintf(szLog, "[LQMIX] %s", szMix);
	lpMix->LogChaosItem(lpObj, szLog);
	g_Log.Add("[LQMIX][%s] Chaos Mix Start [%s][%s] Cnt:[%d]", szMix, lpObj->AccountID, lpObj->Name, iMixCount);
	lpObj->ChaosSuccessRate = 100;

	// dump 14035E8E0 / 14035EC90: the zen and tax of one mix times the mix count, the castle gets the tax of one mix
	int iChaosTaxMoney = ((bSoul == true) ? 500 : 1000) * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index);

	if (iChaosTaxMoney < 0)
	{
		iChaosTaxMoney = 0;
	}

	int nChaosNeedMoney = ((bSoul == true) ? 50000 : 100000) + iChaosTaxMoney;

	if (nChaosNeedMoney < 0)
	{
		nChaosNeedMoney = 0;
	}

	nChaosNeedMoney *= iMixCount;

	if (lpObj->m_PlayerData->Money < nChaosNeedMoney)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if (lpMix->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true)
	{
		MASS_MIX_RESULT Result;
		BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

		Result.Add(ITEMGET(14,7), (bSoul == true) ? 1 : 0, 10 * iJewelCount);

		for (int i = 0; i < iMixCount; i++)
		{
			btSuccess[i / 8] |= 1 << (i % 8);
		}

		lpMix->MassMixResultSend(lpObj, iMixCount, btSuccess);
		lpMix->MassMixItemCreate(lpObj, Result);
		gObjInventoryCommit(lpObj->m_Index);
		g_Log.Add("[LQMIX][%s] [%s][%s] CBMix Success %d TotalMoney : %d-%d", szMix, lpObj->AccountID, lpObj->Name,
			lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney);

		if (bSoul == true)
		{
			g_SeasonPassMng.MissionProgress(lpObj->m_Index, SEASONPASS_MISSION_SOUL_POTION, 1);	// dump 14035EC90
		}
	}
	else
	{
		lpMix->ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 1);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		g_Log.Add("[LQMIX][%s] [%s][%s] CBMix Fail %d TotalMoney : %d-%d", szMix, lpObj->AccountID, lpObj->Name,
			lpObj->ChaosSuccessRate, lpObj->m_PlayerData->Money, nChaosNeedMoney);
	}

	lpObj->ChaosLock = FALSE;
}

void CMixSystem::BlessPotionChaosMix_Multi(LPOBJ lpObj, int iMixCount)	// dump 14035E8E0
{
	PotionChaosMix_Multi(this, lpObj, iMixCount, false);
}

void CMixSystem::SoulPotionChaosMix_Multi(LPOBJ lpObj, int iMixCount)	// dump 14035EC90
{
	PotionChaosMix_Multi(this, lpObj, iMixCount, true);
}

// dump 14035D700 (CMixSystem::LQCircleMix): Jewels of Creation (14,22) and Chaos (12,15) counted by durability (stacks), the mix count
// of each (else only logged), nothing else (else nothing is sent); level 10, 3000000 zen per mix + tax, rate 90 on every mix and a
// fruit (13,15) of a random stat per success, one anniversary fruit objective per success. Nothing made: no failure packet
void CMixSystem::CircleChaosMix_Multi(LPOBJ lpObj, int iMixCount)	// Fruits Mass Mix
{
	lpObj->ChaosLock = TRUE;

	int CreatureGemCount = 0;
	int ChoasGemCount = 0;
	bool bInvalidItem = false;

	for (int n = 0; n<CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if (lpObj->pChaosBox[n].m_Type == ITEMGET(14, 22))	// Jewel of Creation
			{
				CreatureGemCount = (int)((float)CreatureGemCount + lpObj->pChaosBox[n].m_Durability);
			}
			else if (lpObj->pChaosBox[n].m_Type == ITEMGET(12, 15)) // Chaos Gem
			{
				ChoasGemCount = (int)((float)ChoasGemCount + lpObj->pChaosBox[n].m_Durability);
			}
			else
			{
				bInvalidItem = true;
			}
		}
	}

	if (CreatureGemCount != iMixCount || ChoasGemCount != iMixCount)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[LQMix][CircleMix] Mix Fail. Not Match Mix Count [%s][%s] MixCount:[%d]", lpObj->AccountID, lpObj->Name, iMixCount);
		return;
	}

	if (bInvalidItem == true)
	{
		lpObj->ChaosLock = FALSE;
		return;
	}

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	if (lpObj->Level < 10)
	{
		pMsg.Result = CB_LOW_LEVEL_USER;

		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	// dump 14035D700: the zen and tax of one mix times the mix count, the castle gets the tax of one mix
	int iChaosTaxMoney = 30000 * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index);

	if (iChaosTaxMoney < 0)
	{
		iChaosTaxMoney = 0;
	}

	int nChaosNeedMoney = 3000000 + iChaosTaxMoney;

	if (nChaosNeedMoney < 0)
	{
		nChaosNeedMoney = 0;
	}

	nChaosNeedMoney *= iMixCount;

	if (lpObj->m_PlayerData->Money < nChaosNeedMoney)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;

		IOCP.DataSend(lpObj->m_Index, (BYTE *)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return;
	}

	lpObj->m_PlayerData->Money -= nChaosNeedMoney;

	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	LogChaosItem(lpObj, "[LQMix] CircleMix");
	g_Log.Add("[LQMix] [CircleMix] Chaos Mix Start");

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		lpObj->ChaosSuccessRate = 90;	// dump 14035D700 sets the rate again before every roll

		if (this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true)
		{
			int RandonValue = rand() % 100;
			int FruitType;

			if (RandonValue < 30)
			{
				FruitType = 0;
			}
			else if (RandonValue < 55)
			{
				FruitType = 1;
			}
			else if (RandonValue < 75)
			{
				FruitType = 2;
			}
			else if (RandonValue < 95)
			{
				FruitType = 3;
			}
			else
			{
				FruitType = 4;
			}

			MASS_MIX_RESULT_ITEM * lpItem = Result.Add(ITEMGET(13, 15), FruitType, 255);

			if (lpItem != NULL)
			{
				lpItem->btOption1 = 1;
			}

			btSuccess[i / 8] |= 1 << (i % 8);
			g_Log.Add("[LQMix][CircleMix] [%s][%s] CBMix Success %d Try : %d TotalMoney : %d-%d",
				lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, i, lpObj->m_PlayerData->Money, nChaosNeedMoney);
			g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_FRUIT, -1);	// dump LQCircleMix 14035DA20, one per success
		}
		else
		{
			g_Log.Add("[LQMix][CircleMix] [%s][%s] CBMix Fail %d Try : %d TotalMoney : %d-%d",
				lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate, i, lpObj->m_PlayerData->Money, nChaosNeedMoney);
		}
	}

	this->MassMixResultSend(lpObj, iMixCount, btSuccess);

	if (Result.btCount != 0)
	{
		this->MassMixItemCreate(lpObj, Result);
		gObjInventoryCommit(lpObj->m_Index);
	}
	else
	{
		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
	}

	lpObj->ChaosLock = FALSE;
}

// dump 14035DB30: the mass Dinorant mix only checks the box (10 Uniria (13,2) of durability 255 and a Jewel of Chaos (12,15), counted
// by durability, per mix and nothing else) and makes nothing: no money, no packet. The dump leaves ChaosLock set when the box matches;
// here it is released either way
void CMixSystem::PegasiaChaosMix_Multi(LPOBJ lpObj, int iMixCount)
{
	lpObj->ChaosLock = TRUE;

	int UniriaCount = 0;
	int ChoasGemCount = 0;
	bool bInvalidItem = false;

	for (int n = 0; n<CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if (lpObj->pChaosBox[n].m_Type == ITEMGET(13, 2) && lpObj->pChaosBox[n].m_Durability == 255.0f)	// Uniria
			{
				UniriaCount++;
			}
			else if (lpObj->pChaosBox[n].m_Type == ITEMGET(12, 15)) // Chaos Gem
			{
				ChoasGemCount = (int)((float)ChoasGemCount + lpObj->pChaosBox[n].m_Durability);
			}
			else
			{
				bInvalidItem = true;
			}
		}
	}

	if (UniriaCount == 10 * iMixCount && ChoasGemCount == iMixCount && bInvalidItem == false)
	{
		g_Log.Add("[LQMix][DinorantMix] [%s][%s] Cnt:[%d] the mass mix makes nothing", lpObj->AccountID, lpObj->Name, iMixCount);
	}

	lpObj->ChaosLock = FALSE;
}

void CMixSystem::BloodCastleItemChaosMix_Multi(LPOBJ lpObj, int iMixCount)	// dump 14035DC20
{
	TicketChaosMix(this, lpObj, iMixCount, TICKET_MIX_BLOOD_CASTLE, true);
}

void CMixSystem::DevilSquareItemChaosMix_Multi(LPOBJ lpObj, int iMixCount)	// dump 14035E050
{
	TicketChaosMix(this, lpObj, iMixCount, TICKET_MIX_DEVIL_SQUARE, true);
}

// dump 14035E480 (CMixSystem::LQSDPotionMix): mass mix of the SD potions, the mix ID (30..32) picks the potion: 3 Healing Potions
// (14,3), Complex Potions (14,38) or Large Complex Potions (14,39) per mix (by durability, nothing else) into a Small / Medium / Large
// SD potion (14,35..37) at [ShieldGagePotions] rate; the price + tax of one mix times the mix count
void CMixSystem::ShieldPotion_Mix_Multi(LPOBJ lpObj, int iMixCount, int iMixType)
{
	lpObj->ChaosLock = TRUE;	// dump 14035E480: locked before the ShieldSystem check

	if (g_ShieldSystemOn == FALSE)
	{
		lpObj->ChaosLock = FALSE;	// original defect: the dump returns with the chaos box locked until the character leaves
		return;
	}

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));
	pMsg.Result = CB_ERROR;

	int iSourceItem = 0;
	int iResultItem = 0;
	int iMixMoney = 0;
	int iSuccessRate = 0;
	const char * szLevel = NULL;

	switch (iMixType)
	{
		case CHAOS_TYPE_SHIELD_POTION_LV1:
			iSourceItem = ITEMGET(14,3);
			iResultItem = ITEMGET(14,35);
			iMixMoney = g_iShieldPotionLv1MixMoney;
			iSuccessRate = g_iShieldPotionLv1MixSuccessRate;
			szLevel = "Lv1";
			break;
		case CHAOS_TYPE_SHIELD_POTION_LV2:
			iSourceItem = ITEMGET(14,38);
			iResultItem = ITEMGET(14,36);
			iMixMoney = g_iShieldPotionLv2MixMoney;
			iSuccessRate = g_iShieldPotionLv2MixSuccessRate;
			szLevel = "Lv2";
			break;
		case CHAOS_TYPE_SHIELD_POTION_LV3:
			iSourceItem = ITEMGET(14,39);
			iResultItem = ITEMGET(14,37);
			iMixMoney = g_iShieldPotionLv3MixMoney;
			iSuccessRate = g_iShieldPotionLv3MixSuccessRate;
			szLevel = "Lv3";
			break;
		default:
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			lpObj->ChaosLock = FALSE;
			return;
	}

	int iPotionCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == FALSE)
		{
			continue;
		}

		if (lpObj->pChaosBox[n].m_Type != iSourceItem)
		{
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			lpObj->ChaosLock = FALSE;
			return;
		}

		iPotionCount += (int)lpObj->pChaosBox[n].m_Durability;
	}

	if (iPotionCount != 3 * iMixCount)
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	int iChaosTaxMoney = iMixMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if (iChaosTaxMoney < 0)
	{
		iChaosTaxMoney = 0;
	}

	int iChaosMixPrice = iMixMoney + iChaosTaxMoney;

	if (iChaosMixPrice < 0)
	{
		iChaosMixPrice = 0;
	}

	iChaosMixPrice *= iMixCount;

	if (lpObj->m_PlayerData->Money < iChaosMixPrice)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= iChaosMixPrice;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	char szLog[128];
	sprintf(szLog, "[LQMix][SDPotionMix %s] Chaos Mix Start [%s][%s] Cnt:[%d]", szLevel, lpObj->AccountID, lpObj->Name, iMixCount);
	this->LogChaosItem(lpObj, szLog);
	g_Log.Add(szLog);

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		if ((rand() % 100) < iSuccessRate)
		{
			Result.Add(iResultItem, 0, 1);
			btSuccess[i / 8] |= 1 << (i % 8);
			g_Log.Add("[LQMix][SDPotionMix %s] [%s][%s] CBMix Success %d Try : %d TotalMoney : %d-%d", szLevel, lpObj->AccountID, lpObj->Name,
				iSuccessRate, i, lpObj->m_PlayerData->Money, iMixMoney);
		}
		else
		{
			g_Log.Add("[LQMix][SDPotionMix %s] [%s][%s] CBMix Fail %d Try : %d TotalMoney : %d-%d", szLevel, lpObj->AccountID, lpObj->Name,
				iSuccessRate, i, lpObj->m_PlayerData->Money, iMixMoney);
		}
	}

	this->MassMixResultSend(lpObj, iMixCount, btSuccess);

	if (Result.btCount == 0)
	{
		this->ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->MassMixItemCreate(lpObj, Result);
	gObjInventoryCommit(lpObj->m_Index);
	lpObj->ChaosLock = FALSE;
}

// dump 14035F090 (CMixSystem::LQPremiumBoxMix): a Silver Key (14,112) and a Sealed Silver Box (14,122) per mix open a Silver Box
// (14,124), a Gold Key (14,113) and a Sealed Golden Box (14,121) a Golden Box (14,123); nothing else, a key and a box present, the
// other kind absent. Every mix succeeds, no money; any mismatch answers result 0
void CMixSystem::PremiumBoxMix_Multi(LPOBJ lpObj, int iMixCount)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	int SealedSilver = 0;
	int SealedGold = 0;
	int SilverKey = 0;
	int GoldKey = 0;
	bool bInvalid = false;

	lpObj->ChaosLock = TRUE;

	for (int n = 0; n<CHAOS_BOX_SIZE; ++n)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if (lpObj->pChaosBox[n].m_Type == ITEMGET(14, 112))
				SilverKey++;
			else if (lpObj->pChaosBox[n].m_Type == ITEMGET(14, 113))
				GoldKey++;
			else if (lpObj->pChaosBox[n].m_Type == ITEMGET(14, 121))
				SealedGold++;
			else if (lpObj->pChaosBox[n].m_Type == ITEMGET(14, 122))
				SealedSilver++;
			else
				bInvalid = true;
		}
	}

	int iBoxType = -1;

	if (bInvalid == false && (GoldKey > 0 || SilverKey > 0) && (SealedGold > 0 || SealedSilver > 0))
	{
		if (SilverKey == iMixCount && SealedSilver == iMixCount && GoldKey == 0 && SealedGold == 0)
		{
			iBoxType = ITEMGET(14, 124);
		}
		else if (GoldKey == iMixCount && SealedGold == iMixCount && SilverKey == 0 && SealedSilver == 0)
		{
			iBoxType = ITEMGET(14, 123);
		}
	}

	if (iBoxType == -1)
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	g_Log.Add("[LQMix][GoldNSilverBoxMix] Chaos Mix Start [%s][%s] Cnt:[%d] ResultItem:[%d]", lpObj->AccountID, lpObj->Name, iMixCount, iBoxType);

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		Result.Add(iBoxType, 0, 1);
		btSuccess[i / 8] |= 1 << (i % 8);
		g_Log.Add("[LQMix][GoldNSilverBoxMix] [%s][%s] CBMix Success Try: %d", lpObj->AccountID, lpObj->Name, i);
	}

	if (Result.btCount != 0)
	{
		this->MassMixResultSend(lpObj, iMixCount, btSuccess);
		this->MassMixItemCreate(lpObj, Result);
		gObjInventoryCommit(lpObj->m_Index);
	}
	else
	{
		this->MassMixResultSend(lpObj, 0, btSuccess);
		ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}

	lpObj->ChaosLock = FALSE;
}

// dump 14035CFB0 (ArtifactItemMix) / 14035FC00 (LQArtifactItemMix, iMixCount > 1): ChaosBox.ini [Artifact] SpiderFragmentCount
// fragments of an artifact map and SpiderJoCCount Jewels of Creation (stack durability) per mix, SpiderReqMoney per mix + tax and
// SpiderSuccessRate. The result is a random ArtifactItem of any map by its Rate, its options roll by OptionSelect (ItemCreate; the
// mass mix rolls them into its result list)
void CMixSystem::ArtifactItemMix(LPOBJ lpObj, int iMixCount)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	if (iMixCount < 1)
	{
		iMixCount = 1;
	}

	int iFragmentCount = 0;
	int iJewelCount = 0;
	int iInvalidCount = 0;
	bool bNoMap = false;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		if (ItemAttribute[lpItem->m_Type].ItemKindB == ARTIFACT_FRAGMENT_KIND_B)
		{
			iFragmentCount += (int)lpItem->m_Durability;

			if (g_ArtifactSystem.GetFragmentMapID(lpItem->m_Type) == -1)
			{
				bNoMap = true;
			}
		}
		else if (lpItem->m_Type == ITEMGET(14,22))
		{
			iJewelCount += (int)lpItem->m_Durability;
		}
		else
		{
			iInvalidCount++;
		}
	}

	if (iInvalidCount > 0 || bNoMap == true || iFragmentCount != g_ConfigRead.mix.ArtifactFragmentCount * iMixCount ||
		iJewelCount != g_ConfigRead.mix.ArtifactJoCCount * iMixCount)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->LogChaosItem(lpObj, (iMixCount > 1) ? "[LQMIX] ArtifactItemMix" : "ArtifactItemMix");
	g_Log.Add("[ArtifactItemMix] [%s][%s] Chaos Mix Start Cnt:[%d]", lpObj->AccountID, lpObj->Name, iMixCount);

	int iNeedMoney = g_ConfigRead.mix.ArtifactReqMoney * iMixCount;
	int iTaxMoney = (int)((INT64)iNeedMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100);

	if (iTaxMoney < 0)
	{
		iTaxMoney = 0;
	}

	iNeedMoney += iTaxMoney;

	if (iNeedMoney < 0)
	{
		iNeedMoney = 0;
	}

	if (lpObj->m_PlayerData->Money < iNeedMoney)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= iNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	if (iMixCount == 1)
	{
		int iSuccessRate = g_ConfigRead.mix.ArtifactSuccessRate;

		if (this->RollMixSuccess(lpObj, iSuccessRate) == false)
		{
			this->ChaosBoxInit(lpObj);
			GSProtocol.GCUserChaosBoxSend(lpObj, 0);
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.Add("[ArtifactItemMix] [%s][%s] CBMix Fail %d Money : %d-%d", lpObj->AccountID, lpObj->Name, iSuccessRate,
				lpObj->m_PlayerData->Money, iNeedMoney);
			lpObj->ChaosLock = FALSE;
			return;
		}

		int iItemCode = g_ArtifactSystem.GetMixResultItem();

		if (iItemCode == -1)
		{
			this->ChaosBoxInit(lpObj);
			GSProtocol.GCUserChaosBoxSend(lpObj, 1);
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.Add("[ArtifactItemMix] [%s][%s] CBMix Fail [Error ItemNum] %d Money : %d-%d", lpObj->AccountID, lpObj->Name, iSuccessRate,
				lpObj->m_PlayerData->Money, iNeedMoney);
			lpObj->ChaosLock = FALSE;
			return;
		}

		if (g_ArtifactSystem.GetItemInfo(iItemCode) == NULL)	// dump 14035D231 (1402A2840): the result must be an ArtifactItem of the list
		{
			this->ChaosBoxInit(lpObj);
			GSProtocol.GCUserChaosBoxSend(lpObj, 1);
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.Add("[ArtifactItemMix] [%s][%s] CBMix Fail [Error ArtifactType] %d Money : %d-%d", lpObj->AccountID, lpObj->Name, iSuccessRate,
				lpObj->m_PlayerData->Money, iNeedMoney);
			lpObj->ChaosLock = FALSE;
			return;
		}

		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, iItemCode, 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);
		g_Log.Add("[ArtifactItemMix] [%s][%s] CBMix Success %d Money : %d-%d", lpObj->AccountID, lpObj->Name, iSuccessRate,
			lpObj->m_PlayerData->Money, iNeedMoney);
		return;
	}

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		int iSuccessRate = g_ConfigRead.mix.ArtifactSuccessRate;	// the dump rolls ChaosSuccessRate itself (option 49 added on every mix)

		if (this->RollMixSuccess(lpObj, iSuccessRate) == false)
		{
			g_Log.Add("[LQMix][ArtifactItemMix] [%s][%s] CBMix Fail %d Try : %d TotalMoney : %d-%d", lpObj->AccountID, lpObj->Name,
				iSuccessRate, i, lpObj->m_PlayerData->Money, iNeedMoney);
			continue;
		}

		int iItemCode = g_ArtifactSystem.GetMixResultItem();

		if (iItemCode == -1 || g_ArtifactSystem.GetItemInfo(iItemCode) == NULL)	// dump 14035FEA1 / 14035FEB6 (1402A2840): skipped, no log
		{
			continue;
		}

		MASS_MIX_RESULT_ITEM * lpItem = Result.Add(iItemCode, 0, 1);

		if (lpItem != NULL)
		{
			g_ArtifactSystem.RollItemOption(iItemCode, lpItem->btSocketOption, lpItem->btMainAttribute);	// dump 1402A2BD0
		}

		btSuccess[i / 8] |= 1 << (i % 8);
		g_Log.Add("[LQMix][ArtifactItemMix] [%s][%s] CBMix Success %d Try : %d TotalMoney : %d-%d", lpObj->AccountID, lpObj->Name,
			iSuccessRate, i, lpObj->m_PlayerData->Money, iNeedMoney);
	}

	this->MassMixResultSend(lpObj, iMixCount, btSuccess);

	if (Result.btCount == 0)
	{
		this->ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->MassMixItemCreate(lpObj, Result);
	gObjInventoryCommit(lpObj->m_Index);
	lpObj->ChaosLock = FALSE;
}

// dump 140360730: the ancient armor becomes an Ancient Hero's Soul (13,407), 80%
void CMixSystem::MasterySetIngredientMix(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	int iArmorCount = 0;
	int iInvalidCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)	// one ancient armor (ItemKindA 3) that is not a lucky item
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		if (ItemAttribute[lpItem->m_Type].ItemKindA != 3 || lpItem->IsSetItem() == FALSE || g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type) != FALSE)
		{
			iInvalidCount++;
			continue;
		}

		iArmorCount++;
	}

	if (iArmorCount != 1 || iInvalidCount != 0)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->LogChaosItem(lpObj, "Mastery SetItem Mix][Ingredient");
	g_Log.Add("[Mastery SetItem Mix][Ingredient] Chaos Mix Start");

	lpObj->ChaosSuccessRate = 80;	// dump 140360730

	if (this->RollMixSuccess(lpObj, lpObj->ChaosSuccessRate) == true)
	{
		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, ITEMGET(13,407), 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);
		g_Log.Add("[Mastery SetItem Mix][Ingredient] [%s][%s] CBMix Success %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate);
		lpObj->ChaosLock = FALSE;	// dump 140360730 releases it on every path
		return;
	}

	this->ChaosBoxInit(lpObj);
	GSProtocol.GCUserChaosBoxSend(lpObj, 0);
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	g_Log.Add("[Mastery SetItem Mix][Ingredient] [%s][%s] CBMix Fail %d", lpObj->AccountID, lpObj->Name, lpObj->ChaosSuccessRate);
	lpObj->ChaosLock = FALSE;
}

// dump 140354FB0: MasteryItemMix.xml, mastery / earring mixes of the Chaos Goblin (the mix ID is the mix.bmd HeadCode)
void CMixSystem::LoadMasteryItemMix(LPSTR szFile)
{
	this->m_mapMasteryMaterial.clear();
	this->m_vtMasteryMix.clear();
	this->m_mapMasteryRandom.clear();
	this->m_iAncientHeroSoulLuckRate = 0;
	this->m_iNoAncientHeroSoulLuckRate = 0;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[MixMastery] MixMasteryItem Script file Load failed. (%s) (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("MasteryItemMix");

	for (pugi::xml_node node = main.child("CombinationMaterials").child("Material"); node; node = node.next_sibling())
	{
		MASTERY_MIX_MATERIAL Material;

		Material.iItemCode = ITEMGET(node.attribute("Cat").as_int(0), node.attribute("Index").as_int(0));
		Material.iMinLevel = node.attribute("MinLevel").as_int(0);
		Material.iMaxLevel = node.attribute("MaxLevel").as_int(0);
		Material.iOption = node.attribute("Option").as_int(0);
		Material.iDurability = node.attribute("Durability").as_int(0);
		Material.iType = node.attribute("Type").as_int(0);

		this->m_mapMasteryMaterial[node.attribute("ID").as_int(0)] = Material;
	}

	pugi::xml_node result = main.child("CombinationResult");

	this->m_iAncientHeroSoulLuckRate = result.attribute("AncientHeroSoulLuckRate").as_int(0);
	this->m_iNoAncientHeroSoulLuckRate = result.attribute("NoAncientHeroSoulLuckRate").as_int(0);

	for (pugi::xml_node node = result.child("Mix"); node; node = node.next_sibling())
	{
		MASTERY_BOX_MIX_DATA Mix;
		int iCat = node.attribute("Cat").as_int(-1);

		Mix.iID = node.attribute("ID").as_int(0);
		Mix.iRandomID = node.attribute("RandomID").as_int(-1);
		Mix.iItemCode = (iCat == -1) ? -1 : ITEMGET(iCat, node.attribute("Index").as_int(-1));
		Mix.iLevel = node.attribute("Level").as_int(0);
		Mix.iOptKeepType = node.attribute("OptKeepType").as_int(0);
		Mix.iUpgradeOptMaxCnt = 0;

		if (g_EarringAttribute.IsEarring(Mix.iItemCode) == true)	// 1..5 or -1 (count by EditionSettings), else 3
		{
			Mix.iUpgradeOptMaxCnt = node.attribute("UpgradeOptMaxCnt").as_int(3);

			if ((Mix.iUpgradeOptMaxCnt < 1 || Mix.iUpgradeOptMaxCnt > 5) && Mix.iUpgradeOptMaxCnt != -1)
			{
				Mix.iUpgradeOptMaxCnt = 3;
			}
		}

		Mix.iSuccessRate = node.attribute("SuccessRate").as_int(0);
		Mix.iMoney = node.attribute("Money").as_int(0);

		for (int i = 0; i < MAX_MASTERY_BOX_MIX_MATERIAL; i++)
		{
			char szAttr[32];

			sprintf(szAttr, "MaterialID%d", i + 1);
			Mix.iMaterialID[i] = node.attribute(szAttr).as_int(-1);
			sprintf(szAttr, "MaterialCnt%d", i + 1);
			Mix.iMaterialCnt[i] = node.attribute(szAttr).as_int(0);
		}

		this->m_vtMasteryMix.push_back(Mix);
	}

	for (pugi::xml_node node = main.child("RandomCombinationResult").child("Result"); node; node = node.next_sibling())
	{
		std::vector<MASTERY_MIX_RANDOM_ITEM> & vtItem = this->m_mapMasteryRandom[node.attribute("ID").as_int(0)];

		for (pugi::xml_node item = node.child("Item"); item; item = item.next_sibling())
		{
			MASTERY_MIX_RANDOM_ITEM Item;

			Item.iItemCode = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
			Item.iRate = item.attribute("Rate").as_int(0);
			vtItem.push_back(Item);
		}
	}

	g_Log.Add("[MixMastery] %s loaded (Materials:%d Mixes:%d)", szFile, this->m_mapMasteryMaterial.size(), this->m_vtMasteryMix.size());
}

// dump 140360A70 (material part): every item of the box is one of the 8 materials of the mix (code and level range), the kind of the
// material (1 excellent, 2 ancient, 3 earring) is checked against the items seen so far, stacks count by durability (Horn Crystal by
// its count) and the counts must be exactly the ones of the mix
bool CMixSystem::CheckMasteryItemMix(LPOBJ lpObj, MASTERY_BOX_MIX_DATA * lpMix, MASTERY_BOX_MIX_STATE & State)
{
	MASTERY_MIX_MATERIAL * lpMaterial[MAX_MASTERY_BOX_MIX_MATERIAL] = { NULL };
	int iNeed[MAX_MASTERY_BOX_MIX_MATERIAL] = { 0 };
	int iHave[MAX_MASTERY_BOX_MIX_MATERIAL] = { 0 };

	memset(&State, 0, sizeof(State));
	memset(State.btSocket, 0xFF, sizeof(State.btSocket));

	for (int m = 0; m < MAX_MASTERY_BOX_MIX_MATERIAL; m++)
	{
		std::map<int, MASTERY_MIX_MATERIAL>::iterator It = this->m_mapMasteryMaterial.find(lpMix->iMaterialID[m]);

		if (It == this->m_mapMasteryMaterial.end() || It->second.iItemCode < 0 || It->second.iItemCode >= MAX_ITEMS)
		{
			continue;
		}

		lpMaterial[m] = &It->second;
		iNeed[m] = (ItemAttribute[It->second.iItemCode].ItemOverlap != 0 || ItemAttribute[It->second.iItemCode].ItemKindA == ITEM_KIND_A_HORN_CRYSTAL) ?
			It->second.iDurability : lpMix->iMaterialCnt[m];
	}

	int iMainItemCode = (lpMaterial[0] != NULL) ? lpMaterial[0]->iItemCode : -1;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pChaosBox[n];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		int m = 0;

		for (; m < MAX_MASTERY_BOX_MIX_MATERIAL; m++)
		{
			if (lpMaterial[m] != NULL && lpItem->m_Type == lpMaterial[m]->iItemCode && lpItem->m_Level >= lpMaterial[m]->iMinLevel &&
				lpItem->m_Level <= lpMaterial[m]->iMaxLevel)
			{
				break;
			}
		}

		if (m >= MAX_MASTERY_BOX_MIX_MATERIAL)
		{
			return false;
		}

		MASTERY_MIX_MATERIAL * lpMat = lpMaterial[m];
		bool bCollect = ItemAttribute[lpItem->m_Type].ItemKindA == ITEM_KIND_A_HORN_CRYSTAL;

		if (lpItem->IsSetItem() != FALSE)
		{
			State.bAncient = true;
		}

		if (lpItem->IsExtItem() != FALSE)
		{
			State.bExcellent = true;
		}

		if (g_EarringAttribute.IsEarring(lpItem->m_Type) == true)
		{
			memcpy(State.btSocket, lpItem->m_SocketOption, 5);
			State.bEarring = true;
		}

		if ((lpMat->iType == 1 && State.bExcellent == false) || (lpMat->iType == 2 && State.bAncient == false) ||
			(lpMat->iType == 3 && State.bEarring == false))
		{
			return false;
		}

		if (lpItem->m_Type == iMainItemCode)
		{
			int iKeep = lpMix->iOptKeepType;

			if ((iKeep & MASTERY_KEEP_EXC) != 0)
			{
				State.btExcOption = lpItem->m_NewOption;
				memcpy(State.btSocket, lpItem->m_SocketOption, 4);
			}

			if ((iKeep & MASTERY_KEEP_LUCK) != 0)
			{
				State.btLuck = lpItem->m_Option2;
				State.bKeepLuck = true;
			}

			if ((iKeep & MASTERY_KEEP_SET) != 0)
			{
				State.btSetOption = lpItem->m_SetOption;
			}

			if ((iKeep & MASTERY_KEEP_BONUS) != 0)
			{
				State.btSocket[4] = lpItem->m_SocketOption[4];
			}

			if ((iKeep & MASTERY_COPY_ALL) != 0)
			{
				State.lpMainItem = lpItem;
			}
		}

		if (lpItem->m_Type == ITEMGET(13,407))
		{
			State.bAncientHeroSoul = true;
		}

		if (lpMat->iDurability > 0 && (bCollect ? CCollectItemCount::GetCount(lpItem) == 0 : lpItem->m_Durability == 0.0f))
		{
			return false;
		}

		if (lpMat->iOption > 0 && lpMat->iOption > lpItem->m_Option3)
		{
			return false;
		}

		if (bCollect == true)
		{
			iHave[m] += CCollectItemCount::GetCount(lpItem);
		}
		else
		{
			iHave[m] += (ItemAttribute[lpItem->m_Type].ItemOverlap != 0) ? (int)lpItem->m_Durability : 1;
		}
	}

	for (int m = 0; m < MAX_MASTERY_BOX_MIX_MATERIAL; m++)
	{
		if (iNeed[m] != iHave[m])
		{
			return false;
		}
	}

	return true;
}


// dump 140360A10: the mix of MasteryItemMix.xml with this ID (the mix.bmd HeadCode)
MASTERY_BOX_MIX_DATA * CMixSystem::FindMasteryItemMix(int iMixID)
{
	for (std::vector<MASTERY_BOX_MIX_DATA>::iterator It = this->m_vtMasteryMix.begin(); It != this->m_vtMasteryMix.end(); It++)
	{
		if (It->iID == iMixID)
		{
			return &(*It);
		}
	}

	return NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_140360A40 (gObjInventoryMoveItem 14067A16C): the item (Cat * 512 + Index) is one of the
// CombinationMaterials of MasteryItemMix.xml, so it may go into the Chaos Goblin box
bool CMixSystem::IsMasteryItemMixMaterial(int iItemType)
{
	for (std::map<int, MASTERY_MIX_MATERIAL>::iterator It = this->m_mapMasteryMaterial.begin(); It != this->m_mapMasteryMaterial.end(); It++)
	{
		if (It->second.iItemCode == iItemType)
		{
			return true;
		}
	}

	return false;
}

// dump 140360A70 (CMixSystem::Mix_MasteryItem): the mix of the ID (else nothing is sent), Money (taken before the box is checked, as
// the dump), the materials of the mix must be exactly the box (CheckMasteryItemMix), SuccessRate; a failure keeps
// the earrings at level 0 and loses the rest (140361A70). OptKeepType 128 copies the main material; otherwise the result (or one of
// RandomCombinationResult by Rate) comes at the mix level with skill, the kept excellent options / luck / set option (a new one from an
// ancient material without a kept one, 8 always a new one with +16, or with 16 a random +4..+12), luck from the Ancient Hero's Soul
// / NoAncientHeroSoulLuckRate, earring options (by EditionSettings below 3 options or without UpgradeOptMaxCnt, else up to it) and a
// new mastery / legendary bonus unless 32 keeps it. The ExtendedOptionSystem options of OptKeepType 64 (ExtData, ExtFlag and the
// serial of the main material in the request, 140361960) are not carried: ItemSerialCreateSend has no fields for them
void CMixSystem::MasteryItemMix(LPOBJ lpObj, int iMixID)
{
	PMSG_CHAOSMIXRESULT pMsg;
	MASTERY_BOX_MIX_STATE State;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	MASTERY_BOX_MIX_DATA * lpMix = this->FindMasteryItemMix(iMixID);

	if (lpMix == NULL)
	{
		g_Log.Add("[MasteryItemMix] ACC:%s, NAME :%s, wrong type :%d ", lpObj->AccountID, lpObj->Name, iMixID);
		return;
	}

	lpObj->ChaosLock = TRUE;

	if (lpMix->iMoney > 0)
	{
		if (lpObj->m_PlayerData->Money < lpMix->iMoney)
		{
			g_Log.Add("[MasteryItemMix] [%s][%s] CBMix Not Enough Money [%d] need zen [%d]", lpObj->AccountID, lpObj->Name,
				lpObj->m_PlayerData->Money, lpMix->iMoney);
			pMsg.Result = CB_NOT_ENOUGH_ZEN;
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			lpObj->ChaosLock = FALSE;
			return;
		}

		lpObj->m_PlayerData->Money -= lpMix->iMoney;
		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	}

	if (this->CheckMasteryItemMix(lpObj, lpMix, State) == false)
	{
		pMsg.Result = CB_INCORRECT_MIX_ITEMS;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->LogChaosItem(lpObj, "MasteryItemMix");
	g_Log.Add("[MasteryItemMix] Mastery Item CBMix Start [%s][%s] MixType:[%d]", lpObj->AccountID, lpObj->Name, lpMix->iID);

	int iSuccessRate = lpMix->iSuccessRate;	// the dump rolls the rate of the mix table itself (option 49 accumulates), here a copy

	if (this->RollMixSuccess(lpObj, iSuccessRate) == false)
	{
		g_Log.Add("[MasteryItemMix] [%s][%s] CBMix Fail Rate:%d", lpObj->AccountID, lpObj->Name, iSuccessRate);

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			CItem * lpItem = &lpObj->pChaosBox[n];

			if (lpItem->IsItem() == FALSE)
			{
				continue;
			}

			if (g_EarringAttribute.IsEarring(lpItem->m_Type) == true)
			{
				lpItem->m_Level = 0;
				lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
					lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
			}
			else
			{
				lpItem->Clear();
			}
		}

		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	int iResult = lpMix->iItemCode;

	if (lpMix->iRandomID != -1)	// dump 140360960
	{
		std::map<int, std::vector<MASTERY_MIX_RANDOM_ITEM> >::iterator It = this->m_mapMasteryRandom.find(lpMix->iRandomID);

		if (It != this->m_mapMasteryRandom.end())
		{
			TRandomPoolMgr Pool;

			Pool.InitPool();

			for (size_t i = 0; i < It->second.size(); i++)
			{
				Pool.AddValue(It->second[i].iItemCode, It->second[i].iRate);
			}

			iResult = Pool.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);
		}
	}

	if ((lpMix->iOptKeepType & MASTERY_COPY_ALL) != 0)
	{
		CItem * lpItem = State.lpMainItem;

		if (lpItem == NULL)
		{
			g_Log.Add("[MasteryItemMix][Error] [%s][%s] pItem is NULL", lpObj->AccountID, lpObj->Name);
			lpObj->ChaosLock = FALSE;
			return;
		}

		// dump 140361400..140361466: the box item gets the extended options OptKeepType 64 took from the main material (the same
		// item), none without it
		if ((lpMix->iOptKeepType & MASTERY_KEEP_EXT_OPTION) == 0)
		{
			memset(lpItem->m_ExtendedOption, 0, sizeof(lpItem->m_ExtendedOption));
			lpItem->m_btExtendedOptionCount = 0;
		}

		// dump 140360A70: the copy keeps the main attribute of the request init (0) and puts those extended options with their count in
		// the request (1403614AA, ExtData only: no ExtFlag / ExtSerial)
		ItemCreateEx(lpObj->m_Index, -1, 0, 0, iResult, lpItem->m_Level, (BYTE)lpItem->m_Durability, lpItem->m_Option1, lpItem->m_Option2,
			lpItem->m_Option3, lpObj->m_Index, lpItem->m_NewOption, lpItem->m_SetOption, 0, lpItem->m_SocketOption, 0, NULL, -1, 0, NULL, NULL, lpItem);
		lpItem->m_Type = iResult;	// dump 14036153F: the box item takes the result code until the DataServer answer replaces the box
		gObjInventoryCommit(lpObj->m_Index);
		g_Log.Add("[MasteryItemMix] Mastery Item CBMix Success [%s][%s] Mix:%d Itemnum:[%d] (copy)", lpObj->AccountID, lpObj->Name, lpMix->iID, iResult);
		return;
	}

	BYTE btSetOption = 0;

	if (State.bAncient == true)
	{
		btSetOption = (State.btSetOption > 0) ? State.btSetOption : gSetItemOption.GenSetOption(iResult);
	}

	// dump 140360A70: the option chance and kind are drawn on every mix, before the luck
	int iOptionRoll = rand() % 100;
	int iOptionKind = rand() % 3;

	if (State.bKeepLuck == true)
	{
		if (State.bAncientHeroSoul == true && State.btLuck == 0)
		{
			State.btLuck = (rand() % 100 < this->m_iAncientHeroSoulLuckRate) ? 1 : 0;
		}
	}
	else
	{
		State.btLuck = (rand() % 100 < this->m_iNoAncientHeroSoulLuckRate) ? 1 : 0;
	}

	BYTE btOption = 0;

	if ((lpMix->iOptKeepType & MASTERY_NEW_SET) != 0)
	{
		btSetOption = gSetItemOption.GenSetOption(iResult);

		if ((lpMix->iOptKeepType & MASTERY_NEW_OPTION) != 0)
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

	if (State.bEarring == true)
	{
		if (g_EarringAttribute.GetOptionCount(State.btSocket) < 3 || lpMix->iUpgradeOptMaxCnt <= 0)
		{
			g_EarringAttribute.MakeRandomOptions(iResult, State.btSocket);
		}
		else
		{
			g_EarringAttribute.MakeOptions(iResult, State.btSocket, lpMix->iUpgradeOptMaxCnt, true);
		}
	}

	if ((lpMix->iOptKeepType & MASTERY_KEEP_BONUS) == 0)
	{
		MakeItemBonusOption(iResult, State.btSocket[4]);
	}

	ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, iResult, lpMix->iLevel, 0, 1, State.btLuck, btOption, lpObj->m_Index, State.btExcOption, btSetOption, 0,
		State.btSocket, 0);	// dump 140360A70: main attribute of the request init (0)
	gObjInventoryCommit(lpObj->m_Index);
	lpObj->ChaosLock = FALSE;	// dump 140360A70 releases it after the success
	g_Log.Add("[MasteryItemMix] Mastery Item CBMix Success [%s][%s] Mix:%d Itemnum:[%d] level:[%d] luck:[%d] option:[%d] Set:[%d], SC:[%d,%d,%d,%d,%d]",
		lpObj->AccountID, lpObj->Name, lpMix->iID, iResult, lpMix->iLevel, State.btLuck, btOption, btSetOption, State.btSocket[0], State.btSocket[1],
		State.btSocket[2], State.btSocket[3], State.btSocket[4]);
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

