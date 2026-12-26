//////////////////////////////////////////////////////////////////////
// CommonBag.cpp
#include "stdafx.h"
#include "GMMng.h"
#include "CommonBag.h"
#include "TLog.h"
#include "user.h"
#include "LuaBag.h"
#include "MapClass.h"
#include "GameMain.h"
#include "GremoryCase.h"

CCommonBag::CCommonBag()
{
}

CCommonBag::~CCommonBag()
{
}

void CCommonBag::SetBagInfo(int ItemID, int ItemLevel)
{
	this->m_BagItemID = ItemID;
	this->m_BagItemLevel = ItemLevel;
}

bool CCommonBag::CheckCondition(int aIndex, int ItemID, int ItemLevel)
{
	if (rand() % 10000 >= this->m_BagData.dwBagUseRate)
	{
		return false;
	}

	if (this->m_BagItemID == ItemID && this->m_BagItemLevel == ItemLevel)
	{
		return true;
	}

	return false;
}

bool CCommonBag::IsBag(int aIndex, int ItemID, int ItemLevel)
{
	if (this->m_BagItemID == ItemID && this->m_BagItemLevel == ItemLevel)
	{
		return true;
	}

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_140373720 (CCommonBag::UseBag) / sub_1404DB7B0 (CInventoryBag::UseBag, the same flow into the
// inventory): pentagram for beginners / set items / Zen (1), else the drop sections (1 with a drop); with nothing dropped the bag
// still counts when it gives Ruud (3, 1404DC0D3 / 1403740CF: CBagManager adds the Ruud). Lang 539 goes per DropSection without a
// qualified DropAllow (CBag::DropBagSections), not once at the end as the 9.5 port
bool CCommonBag::UseBag(int aIndex, int iParam2, int iPartyCount)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// server addition: BagUseType 2 also for the boxes used from the inventory, a whole set of gear does not fit into the bag
	BAG_GREMORY_INFO Gremory;
	BAG_GREMORY_INFO * lpGremory = NULL;

	if (this->m_bInventoryBag == true && this->m_BagData.iBagUseType == 2)
	{
		Gremory.btStorageType = (BYTE)((this->m_BagData.iGCStorageType == 1) ? 1 : 2);
		Gremory.btRewardSource = (BYTE)((this->m_BagData.iGCRewardType >= 1 && this->m_BagData.iGCRewardType <= 100) ? this->m_BagData.iGCRewardType : 17);
		Gremory.iExpireDays = g_GremoryCase.GetRewardExpiryTime(Gremory.btRewardSource);
		lpGremory = &Gremory;
	}

	int iResult = this->DropBagPreItems(aIndex, lpObj->X, lpObj->Y, iPartyCount, lpGremory);

	if (iResult == 0)
	{
		if (this->DropBagSections(aIndex, aIndex, iPartyCount, lpGremory, true, true) > 0)
		{
			iResult = 1;
		}
		else if (this->m_BagData.dwRuudGainRate != 0)
		{
			iResult = 3;
		}
	}

	if (iResult == 0)
	{
		return false;
	}

	// dump 1403740D5 / 1404DC0D9: <VipOtherDrop> CoinValue of CoinType for the VIP player after a drop
	if (this->IsVipOtherDrop(aIndex) == true && this->m_BagData.iVipOtherDropCoinValue > 0)
	{
		if (this->m_bInventoryBag == true)
		{
			cManager.CoinAdd(aIndex, this->m_BagData.btVipOtherDropCoinType, this->m_BagData.iVipOtherDropCoinValue, "CInventoryBag::UseBag", 0);
		}
		else
		{
			cManager.CoinAdd(aIndex, this->m_BagData.btVipOtherDropCoinType, this->m_BagData.iVipOtherDropCoinValue, "CCommonBag::UseBag", 0);
		}
	}

	return true;
}

bool CCommonBag::UseBag_GremoryCase(int aIndex, int iMonsterIndex, BYTE btStorageType, BYTE btRewardSource, int iExpireDays)
{
	return false;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

