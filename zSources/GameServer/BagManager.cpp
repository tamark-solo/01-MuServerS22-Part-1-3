//////////////////////////////////////////////////////////////////////
// BagManager.cpp
#include "stdafx.h"
#include "LargeRand.h"
#include "PartyClass.h"
#include "GameMain.h"
#include "BagManager.h"
#include "TLog.h"
#include "configread.h"

CBagManager g_BagManager;

CBagManager::CBagManager()
{
	this->m_multimapBags.clear();
	InitializeCriticalSection(&this->m_criti);
}

CBagManager::~CBagManager()
{
	this->DeleteItemBags();
	DeleteCriticalSection(&this->m_criti);
}

void CBagManager::InitBagManager()
{
	this->DeleteItemBags();
	gLuaBag.Init();
	gLuaBag.LoadItemBag();
}

bool CBagManager::AddItemBag(int BagType, int iParam1, int iParam2, const char* lpFileName)
{
	CBag * Bag = nullptr;
	switch (BagType)
	{
		case BAG_COMMON:
			Bag = new CCommonBag;

			if (Bag == nullptr)
			{
				g_Log.AddC(TColor::Red, "Memory allocation failed!");
				return false;
			}

			break;

		case BAG_MONSTER:
			Bag = new CMonsterBag;

			if (Bag == nullptr)
			{
				g_Log.AddC(TColor::Red, "Memory allocation failed!");
				return false;
			}

			break;

		case BAG_EVENT:
			Bag = new CEventBag;

			if (Bag == nullptr)
			{
				g_Log.AddC(TColor::Red, "Memory allocation failed!");
				return false;
			}

			break;

		case BAG_INVENTORY:
			Bag = new CCommonBag;

			if (Bag == nullptr)
			{
				g_Log.AddC(TColor::Red, "Memory allocation failed!");
				return false;
			}

			break;
	}

	if (Bag == nullptr)
	{
		g_Log.AddC(TColor::Red, "[Bag Manager] Unknown bag type %d (%s)", BagType, lpFileName);
		return false;
	}

	Bag->SetBagInfo(iParam1, iParam2);

	char szPath[MAX_PATH];
	sprintf(szPath, "\\ItemBags\\%s.xml", lpFileName);

	if (Bag->LoadBag(g_ConfigRead.GetPath(szPath)) == false)
	{
		delete Bag;
		Bag = nullptr;
		g_Log.AddC(TColor::Red, "Failed to load %s bag", lpFileName);
		return false;
	}

	Bag->SetInventoryBag(BagType == BAG_INVENTORY);

	EnterCriticalSection(&this->m_criti);
	this->m_multimapBags.insert(std::pair<int, CBag *>(BagType, Bag));
	LeaveCriticalSection(&this->m_criti);

	g_Log.Add("[Bag Manager] Add Bag: %s (Type: %d) Current Bag Count: %d", lpFileName, BagType, this->m_multimapBags.size());
	return true;
}

void CBagManager::DeleteItemBags()
{
	EnterCriticalSection(&this->m_criti);

	for (std::multimap<int, CBag *>::iterator It = this->m_multimapBags.begin(); It != this->m_multimapBags.end(); It++)
	{
		delete It->second;
		
		It->second = nullptr;
	}

	this->m_multimapBags.clear();

	LeaveCriticalSection(&this->m_criti);
}

bool CBagManager::IsBag(int aIndex, int BagType, int iParam1, int iParam2)
{
	EnterCriticalSection(&this->m_criti);

	std::pair <std::multimap<int, CBag *>::iterator, std::multimap<int, CBag *>::iterator> ret = this->m_multimapBags.equal_range(BagType);

	for (std::multimap<int, CBag *>::iterator it = ret.first; it != ret.second; it++)
	{
		if (it->second->IsBag(aIndex, iParam1, iParam2) == false)
		{
			LeaveCriticalSection(&this->m_criti);
			return true;
		}
	}
	
	LeaveCriticalSection(&this->m_criti);
	return false;
}

// server addition: the Ruud Box of Boss Battle Together, sent to the Gremory Case (rates by level in Event_Ruud_Box.xml). The events
// with a mastery box pay their Ruud in it
void CBagManager::GiveRuudBox(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	this->SearchAndUseBag(aIndex, BAG_EVENT, EVENTBAG_RUUD_BOX, aIndex);
}

bool CBagManager::SearchAndUseBag(int aIndex, int BagType, int iParam1, int iParam2)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_criti);

	std::pair <std::multimap<int, CBag *>::iterator, std::multimap<int, CBag *>::iterator> ret = this->m_multimapBags.equal_range(BagType);

	for (std::multimap<int, CBag *>::iterator it = ret.first; it != ret.second; it++)
	{
		if (it->second->CheckCondition(aIndex, iParam1, iParam2) == false)
		{
			continue;
		}

		// dump 1402EF9C0: a PartyDropRate draw uses the bag for every member on the map 9 steps around (PartyOneDropOnly: the items
		// once, the coins / Ruud for everyone), else once
		CBag * lpBag = it->second;
		LPOBJ lpObj = &gObj[aIndex];
		int iPartyNumber = (lpObj->Type == OBJ_USER) ? lpObj->PartyNumber : -1;
		bool bResult = false;

		if (lpBag->IsInventoryBag() == true || iPartyNumber < 0 || (DWORD)(1 + GetLargeRand() % 10000) > lpBag->GetPartyDropRate())
		{
			bResult = lpBag->UseBag(aIndex, iParam2, 0);

			if (bResult == true)
			{
				lpBag->AddCoin(aIndex, 0);
				lpBag->AddRuud(aIndex, 0);
			}
		}
		else
		{
			int iPartyCount = gParty.GetCount(iPartyNumber);
			int iDrops = 0;

			for (int i = 0; i < MAX_USER_IN_PARTY; i++)
			{
				int iMember = gParty.m_PartyS[iPartyNumber].Number[i];

				if (ObjectMaxRange(iMember) == false || gObj[iMember].Connected != PLAYER_PLAYING || gObj[iMember].MapNumber != lpObj->MapNumber ||
					gObjCalDistance(lpObj, &gObj[iMember]) > 9)
				{
					continue;
				}

				if (lpBag->IsPartyOneDropOnly() == true)
				{
					if (iDrops == 0 && lpBag->UseBag(iMember, iParam2, iPartyCount) == true)
					{
						iDrops++;
					}

					lpBag->AddRuud(iMember, iPartyCount);
					lpBag->AddCoin(iMember, iPartyCount);
				}
				else if (lpBag->UseBag(iMember, iParam2, iPartyCount) == true)
				{
					iDrops++;
					lpBag->AddCoin(iMember, iPartyCount);
					lpBag->AddRuud(iMember, iPartyCount);
				}
			}

			bResult = iDrops > 0;
		}

		if (bResult == true)
		{
			if (lpBag->IsBagUseEffect() >= 0)
			{
				lpBag->MakeBagEffectUse(aIndex, aIndex);
			}

			lpBag->DropSummonItem(aIndex);
		}

		LeaveCriticalSection(&this->m_criti);
		return bResult;
	}

	LeaveCriticalSection(&this->m_criti);
	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_1402EFF20: the item of the bag into Item (CBag::GetReadyItemToUse 1402ED240), then the bag
// effect, the coin, the Ruud and the summon book. Returns the CBag result: 0 nothing, 1 Item, 2 the Zen of the bag went to the
// player (only with bZenAllowed: the Lord mix, the reset reward and Imperial Guardian take only 1 as an item)
int CBagManager::GetItemFromBag(int aIndex, int BagType, int iParam1, int iParam2, bool bZenAllowed, CItem & Item, time_t & DurationItem)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_criti);

	std::pair <std::multimap<int, CBag *>::iterator, std::multimap<int, CBag *>::iterator> ret = this->m_multimapBags.equal_range(BagType);

	for (std::multimap<int, CBag *>::iterator it = ret.first; it != ret.second; it++)
	{
		if (it->second->CheckCondition(aIndex, iParam1, iParam2) == false)
		{
			continue;
		}

		int iResult = it->second->GetReadyItemToUse(aIndex, bZenAllowed, Item, DurationItem);

		if (iResult == 0)
		{
			LeaveCriticalSection(&this->m_criti);
			return 0;
		}

		else
		{
			if (it->second->IsBagUseEffect() >= 0)
			{
				it->second->MakeBagEffectUse(aIndex, aIndex);
			}

			it->second->AddCoin(aIndex);
			it->second->AddRuud(aIndex);	// dump 1402EFF96
			it->second->DropSummonItem(aIndex);
			LeaveCriticalSection(&this->m_criti);
			return iResult;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return 0;
}

bool CBagManager::UseBag_GremoryCase(int aIndex, int BagType, int iParam1, int iParam2, BYTE btStorageType, BYTE btRewardSource, int iExpireDays)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_criti);

	std::pair <std::multimap<int, CBag *>::iterator, std::multimap<int, CBag *>::iterator> ret = this->m_multimapBags.equal_range(BagType);

	for (std::multimap<int, CBag *>::iterator it = ret.first; it != ret.second; it++)
	{
		if (it->second->CheckCondition(aIndex, iParam1, iParam2) == false)
		{
			continue;
		}

		if (it->second->UseBag_GremoryCase(aIndex, iParam2, btStorageType, btRewardSource, iExpireDays) == false)
		{
			LeaveCriticalSection(&this->m_criti);
			return false;
		}

		else
		{
			if (it->second->IsBagUseEffect() >= 0)
			{
				it->second->MakeBagEffectUse(aIndex, aIndex);
			}

			it->second->AddCoin(aIndex);

			LeaveCriticalSection(&this->m_criti);
			return true;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return false;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

