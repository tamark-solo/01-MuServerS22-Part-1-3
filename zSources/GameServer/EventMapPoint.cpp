//////////////////////////////////////////////////////////////////////
// EventMapPoint.cpp
#include "stdafx.h"
#include "MapServerManager.h"
#include "TNotice.h"
#include "EventMapPoint.h"
#include "user.h"
#include "TLog.h"
#include "GameMain.h"
#include "winutil.h"
#include "configread.h"
#include "ProtocolCodes.h"
#include "DSProtocol.h"
#include "Lang.h"
#include "DevilSquare.h"
#include "ChaosCastle.h"
#include "BloodCastle.h"
#include "protocol.h"
#include "LuaPlugin.h"
#include "GremoryCase.h"
#include "MasterLevelSkillTreeSystem.h"
#include "VipSys.h"
#include "InstanceSystem.h"

CEventMapPoint g_EventMapPoint;

CEventMapPoint::CEventMapPoint()
{
	memset(this->m_btEventState, 0, sizeof(this->m_btEventState));
	this->m_bChaosCastleOpen = false;
	for (int i = 0; i < MAX_EVENTMAP_TYPE; i++)
	{
		this->m_iEnterLimit[i] = 0;	// 0 = no limit
	}

	memset(this->m_iPoint, 0, sizeof(this->m_iPoint));
	this->m_dwRewardDay = 0;
}

CEventMapPoint::~CEventMapPoint()
{
}

// Local SDK integration of S22 sub_1403EB090/sub_1403EB370: retire only
// this owner's pending request when the existing character close path runs.
void CEventMapPoint::ClearEnterRequest(int aIndex)
{
	std::lock_guard<std::mutex> lock(this->m_EntryLock);
	this->m_EntryRequests.erase(aIndex);
}

// Local SDK reconnect integration of S22 EX login sub_1403D5640.
// No item or Zen has been consumed by a still-pending entry request; discard
// its old-stream context so a dropped EX connection cannot block later retries.
void CEventMapPoint::ClearEnterRequests()
{
	std::lock_guard<std::mutex> lock(this->m_EntryLock);
	this->m_EntryRequests.clear();
}

// Local extraction of the original result branches in sub_1403EB370.
// Reuse the client result codes/headers for transport and item rejections.
void CEventMapPoint::SendEnterResult(int aIndex, BYTE btEvent, BYTE btResult)
{
	if(btEvent == EVENTMAP_ENTER_CHAOSCASTLE)
	{
		PMSG_EVENTMAP_ENTER_RESULT pMsg{};
		PHeadSubSetB((LPBYTE)&pMsg, 0xAF, 0x01, sizeof(pMsg));
		pMsg.btResult = btResult;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
	else if(btEvent == EVENTMAP_ENTER_BLOODCASTLE || btEvent == EVENTMAP_ENTER_DEVILSQUARE)
	{
		PMSG_DEFRESULT pMsg{};
		PHeadSetB((LPBYTE)&pMsg, btEvent == EVENTMAP_ENTER_BLOODCASTLE ? S2C_BLOODCASTLE_ENTER_RESULT : S2C_DEVILSQUARE_MOVE, sizeof(pMsg));
		pMsg.result = btResult;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// Local validation for sub_1403EB370's original ticket types. Check every
// required item before the first mutation; an entry pass must remain13:479.
bool CEventMapPoint::ValidateEnterItems(LPOBJ lpObj, BYTE btEvent, int iTicketPos, int iPassPos)
{
	if(lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || MAIN_INVENTORY_RANGE(iTicketPos) == FALSE)
	{
		return false;
	}
	CItem* lpTicket = &lpObj->pInventory[iTicketPos];
	if(lpTicket->IsItem() == FALSE)
	{
		return false;
	}
	bool bTicket = false;
	switch(btEvent)
	{
	case EVENTMAP_ENTER_BLOODCASTLE:
		bTicket = (lpTicket->m_Type == ITEMGET(13, 18) && lpTicket->m_Level == 0) || (lpTicket->m_Type == ITEMGET(13, 47) && lpTicket->m_Durability > 0.0f);
		break;
	case EVENTMAP_ENTER_DEVILSQUARE:
		bTicket = (lpTicket->m_Type == ITEMGET(14, 19) && lpTicket->m_Level == 0) || (lpTicket->m_Type == ITEMGET(13, 46) && lpTicket->m_Durability > 0.0f);
		break;
	case EVENTMAP_ENTER_CHAOSCASTLE:
		bTicket = lpTicket->m_Type == ITEMGET(13, 29) || (lpTicket->m_Type == ITEMGET(13, 121) && lpTicket->m_Durability > 0.0f);
		break;
	default:
		return false;
	}
	if(bTicket == false)
	{
		return false;
	}
	if(iPassPos < 0 || iPassPos == 0xFF)
	{
		return true;
	}
	if(MAIN_INVENTORY_RANGE(iPassPos) == FALSE || iPassPos == iTicketPos)
	{
		return false;
	}
	CItem* lpPass = &lpObj->pInventory[iPassPos];
	return lpPass->IsItem() == TRUE && lpPass->m_Type == ITEMGET(13, 479) && lpPass->m_Durability > 0.0f;
}


// dump 1403E8770
void CEventMapPoint::Load(LPSTR szFile)
{
	for (int i = 0; i < MAX_EVENTMAP_TYPE; i++)
	{
		this->m_iEnterLimit[i] = 0;
	}

	this->m_vtRewardCondition.clear();
	this->m_vtRewardCount.clear();
	this->m_mapRewardLimit.clear();
	memset(this->m_iPoint, 0, sizeof(this->m_iPoint));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[EventMapPointIntegration] Load File Error (%s)(%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("EventMapPoint");

	for (pugi::xml_node point = main.child("RewardCondition").child("Point"); point; point = point.next_sibling())
	{
		EVENTMAP_REWARD_CONDITION Condition;

		Condition.iMin = point.attribute("Min").as_int(0);
		Condition.iMax = strcmp(point.attribute("Max").as_string(""), "MAX") == 0 ? 0x7FFFFFFF : point.attribute("Max").as_int(0);
		Condition.iItemCode = ITEMGET(point.attribute("ItemCat").as_int(0), point.attribute("ItemIndex").as_int(0));

		this->m_vtRewardCondition.push_back(Condition);
	}

	for (pugi::xml_node event = main.child("RewardItemCount").child("Event"); event; event = event.next_sibling())
	{
		EVENTMAP_REWARD_COUNT Count;

		Count.iLevel = event.attribute("Level").as_int(0);
		Count.iCC = event.attribute("CC").as_int(0);
		Count.iBC = event.attribute("BC").as_int(0);
		Count.iDS = event.attribute("DS").as_int(0);
		Count.iDG = event.attribute("DG").as_int(0);
		Count.iIT = event.attribute("IT").as_int(0);

		this->m_vtRewardCount.push_back(Count);
	}

	for (pugi::xml_node event = main.child("RewardLimit").child("Event"); event; event = event.next_sibling())
	{
		EVENTMAP_REWARD_LIMIT Limit;

		Limit.iDailyCount = event.attribute("DailyCount").as_int(0);
		Limit.iMinPoint = event.attribute("MinPoint").as_int(0);
		Limit.iWeekendBox = max(event.attribute("WeekendBox").as_int(1), 1);

		this->m_mapRewardLimit[event.attribute("Type").as_int(-1) + 1] = Limit;	// XML Type 0.. = EVENTMAP_POINT_EVENT 1..
	}

	for (pugi::xml_node event = main.child("PointsReward").child("Event"); event; event = event.next_sibling())
	{
		switch (event.attribute("Type").as_int(0))
		{
			case 0:
				this->m_iPoint[EVENTMAP_PNT_CC_MONSTERKILL] = event.attribute("MonsterKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_CC_PLAYERKILL] = event.attribute("PlayerKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_CC_WINNING] = event.attribute("Winning").as_int(0);
				break;
			case 1:
				this->m_iPoint[EVENTMAP_PNT_BC_COMMONMONSTERKILL] = event.attribute("CommonMonsterKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_BC_BOSSMONSTERKILL] = event.attribute("BossMonsterKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_BC_GATEDESTROY] = event.attribute("GateDestroy").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_BC_STONEDESTROY] = event.attribute("StoneDestroy").as_int(0);
				break;
			case 2:
				this->m_iPoint[EVENTMAP_PNT_DS_MONSTERKILL] = event.attribute("MonsterKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_DS_RANKINGPLACE1] = event.attribute("RankingPlace1").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_DS_RANKINGPLACE2] = event.attribute("RankingPlace2").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_DS_RANKINGPLACE3] = event.attribute("RankingPlace3").as_int(0);
				break;
			case 5:
				this->m_iPoint[EVENTMAP_PNT_IT_STATUEDESTROY] = event.attribute("StatueDestroy").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_IT_STATUENEUTRALIZE] = event.attribute("StatueNeutralize").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_IT_PLAYERKILL] = event.attribute("PlayerKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_IT_WINNING] = event.attribute("Winning").as_int(0);
				break;
			case 6:
				this->m_iPoint[EVENTMAP_PNT_DG_MONSTERKILL] = event.attribute("MonsterKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_DG_PLAYERKILL] = event.attribute("PlayerKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_DG_ICEWALKERKILL] = event.attribute("IceWalkerKill").as_int(0);
				this->m_iPoint[EVENTMAP_PNT_DG_WINNING] = event.attribute("Winning").as_int(0);
				break;
		}
	}

	for (pugi::xml_node event = main.child("EntryDailyLimit").child("Event"); event; event = event.next_sibling())
	{
		int iCount = event.attribute("Count").as_int(0);

		switch (event.attribute("Type").as_int(-1))
		{
			case 0: this->m_iEnterLimit[EVENTMAP_CHAOSCASTLE] = iCount; break;
			case 1: this->m_iEnterLimit[EVENTMAP_BLOODCASTLE] = iCount; break;
			case 2: this->m_iEnterLimit[EVENTMAP_DEVILSQUARE] = iCount; break;
			case 3: this->m_iEnterLimit[EVENTMAP_IMPERIALGUARDIAN] = iCount; break;
			case 5: this->m_iEnterLimit[EVENTMAP_ILLUSIONTEMPLE] = iCount; break;
			case 6: this->m_iEnterLimit[EVENTMAP_DOPPELGANGER] = iCount; break;
			case 7: this->m_iEnterLimit[EVENTMAP_BOSSBATTLE] = iCount; break;
			case 9: this->m_iEnterLimit[EVENTMAP_LABYRINTH] = iCount; break;
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140528280: same master-level predicate.
// The shared SDK owner also rejects actors without player storage.
bool CEventMapPoint::IsPointUser(LPOBJ lpObj)
{
	return lpObj != NULL && lpObj->Type == OBJ_USER && lpObj->m_PlayerData != NULL && g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true;
}

// S22 IGC.GameServer_R_dump.exe sub_1403E9150: energy elf threshold1500.
// One validated actor binding; no new class, distance or stat policy.
bool CEventMapPoint::IsEnergyElf(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return false;
	}

	return lpObj->Class == CLASS_ELF && lpObj->m_PlayerData->Energy >= 1500;
}

// dump 1403E90C0: the mastery box of the points range, -1 below the first range
int CEventMapPoint::GetRewardItem(int iPoint)
{
	for (std::vector<EVENTMAP_REWARD_CONDITION>::iterator it = this->m_vtRewardCondition.begin(); it != this->m_vtRewardCondition.end(); it++)
	{
		if (iPoint >= it->iMin && iPoint <= it->iMax)
		{
			return it->iItemCode;
		}
	}

	return -1;
}

// dump 1403E90F0: number of boxes of the event level
int CEventMapPoint::GetRewardItemCount(int iEvent, int iLevel)
{
	int iCount = 0;

	for (std::vector<EVENTMAP_REWARD_COUNT>::iterator it = this->m_vtRewardCount.begin(); it != this->m_vtRewardCount.end(); it++)
	{
		if (it->iLevel != iLevel)
		{
			continue;
		}

		switch (iEvent)
		{
			case EVENTMAP_POINT_CHAOSCASTLE: iCount = it->iCC; break;
			case EVENTMAP_POINT_BLOODCASTLE: iCount = it->iBC; break;
			case EVENTMAP_POINT_DEVILSQUARE: iCount = it->iDS; break;
			case EVENTMAP_POINT_ILLUSIONTEMPLE: iCount = it->iIT; break;
			case EVENTMAP_POINT_DOPPELGANGER: iCount = it->iDG; break;
		}
	}

	return iCount;
}

// S22 IGC.GameServer_R_dump.exe sub_1403E9710: existing action/party
// point distribution. Validate each returned member index before its binding.
void CEventMapPoint::AddPoint(int aIndex, BYTE btEvent, BYTE btFlag)
{
	int iPoint = 0;

	switch(btEvent)
	{
	case EVENTMAP_POINT_BLOODCASTLE:
		if(btFlag == 1)
		{
			iPoint = this->m_iPoint[EVENTMAP_PNT_BC_COMMONMONSTERKILL];
		}
		else if(btFlag == 2)
		{
			iPoint = this->m_iPoint[EVENTMAP_PNT_BC_BOSSMONSTERKILL];
		}
		else
		{
			return;
		}
		break;
	case EVENTMAP_POINT_DEVILSQUARE:
		if(btFlag != 1)
		{
			return;
		}
		iPoint = this->m_iPoint[EVENTMAP_PNT_DS_MONSTERKILL];
		break;
	case EVENTMAP_POINT_ILLUSIONTEMPLE:
		if(btFlag != 1)
		{
			return;
		}
		iPoint = this->m_iPoint[EVENTMAP_PNT_IT_WINNING];
		break;
	case EVENTMAP_POINT_DOPPELGANGER:
		if(btFlag == 1)
		{
			iPoint = this->m_iPoint[EVENTMAP_PNT_DG_ICEWALKERKILL];
		}
		else if(btFlag == 2)
		{
			iPoint = this->m_iPoint[EVENTMAP_PNT_DG_WINNING];
		}
		else
		{
			return;
		}
		break;
	default:
		return;
	}

	if(ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(this->IsPointUser(lpObj) == false)
	{
		return;
	}

	if(gParty.GetCount(lpObj->PartyNumber) <= 1)
	{
		lpObj->m_PlayerData->m_iEventMapPoint += iPoint;
		g_Log.Add("[EventMap_INTGRTN][AddSoloPoint] byEventType :[%d], FLAG:[%d] ACC:%s, NAME:%s, Point:%d, dwAddPoint:%d",
				  btEvent, btFlag, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_iEventMapPoint, iPoint);
		return;
	}

	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = -1;
		int iDBNumber = -1;

		if(gParty.GetIndexUser(lpObj->PartyNumber, i, iMember, iDBNumber) == FALSE || ObjectMaxRange(iMember) == FALSE || gObjIsConnected(iMember) == FALSE)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if(this->IsPointUser(lpMember) == false || lpMember->MapNumber != lpObj->MapNumber)
		{
			continue;
		}

		lpMember->m_PlayerData->m_iEventMapPoint += iPoint;
		g_Log.Add("[EventMap_INTGRTN][AddPartyPoint] byEventType :[%d], FLAG:[%d] ACC:%s, NAME:%s, Point:%d, dwAddPoint:%d",
				  btEvent, btFlag, lpMember->AccountID, lpMember->Name, lpMember->m_PlayerData->m_iEventMapPoint, iPoint);
	}
}

// dump gObjLifeCheck: a monster of Blood Castle killed (boss / common classes of the castle)
void CEventMapPoint::AddBloodCastleKillPoint(int aIndex, int iClass)
{
	if (iClass == 95 || iClass == 112 || iClass == 118 || iClass == 124 || iClass == 130 || iClass == 143)
	{
		this->AddPoint(aIndex, EVENTMAP_POINT_BLOODCASTLE, 2);
	}

	if (iClass == 111 || (iClass >= 90 && iClass <= 129 && iClass != 95 && iClass != 112 && iClass != 118 && iClass != 124 &&
		(iClass < 100 || iClass > 111)) || (iClass >= 138 && iClass <= 142))
	{
		this->AddPoint(aIndex, EVENTMAP_POINT_BLOODCASTLE, 1);
	}
}

// points of one action of a master level player ("[EventMap_INTGRTN][BC][DoorKill]", ...)
void CEventMapPoint::AddUserPoint(LPOBJ lpObj, int iPoint, const char * szTag)
{
	if (this->IsPointUser(lpObj) == false)
	{
		return;
	}

	lpObj->m_PlayerData->m_iEventMapPoint += iPoint;
	g_Log.Add("[EventMap_INTGRTN][%s] ACC:%s, NAME:%s, AllPnt:%d, AddPnt:%d", szTag, lpObj->AccountID, lpObj->Name,
		lpObj->m_PlayerData->m_iEventMapPoint, iPoint);
}

// Local shared extraction of the party point scan in S22 sub_1403A6F70
// and IllusionTemple rewards. Preserve map/master filters and average inputs.
void CEventMapPoint::GetPartyPoint(LPOBJ lpObj, int& iSum, int& iCount)
{
	iSum = 0;
	iCount = 0;

	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = -1;
		int iDBNumber = -1;

		if(gParty.GetIndexUser(lpObj->PartyNumber, i, iMember, iDBNumber) == FALSE || ObjectMaxRange(iMember) == false || gObjIsConnected(iMember) == FALSE)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if(this->IsPointUser(lpMember) == false || lpMember->MapNumber != lpObj->MapNumber)
		{
			continue;
		}

		iSum += lpMember->m_PlayerData->m_iEventMapPoint;
		iCount++;
	}
}

// Local shared extraction of S22 sub_1402F78A0/sub_14039B2C0/
// sub_1403699C0 mastery grants: preserve configured item/count/expiry and
// original point reset. This is queue submission, not a durable Gremory ACK.
void CEventMapPoint::GiveReward(LPOBJ lpObj, int iEvent, int iLevel, BYTE btRewardSource, const char* szTag)
{
	if(lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	int iItemCode = this->GetRewardItem(lpObj->m_PlayerData->m_iEventMapPoint);
	int iCount = this->GetRewardItemCount(iEvent, iLevel);
	std::map<int, EVENTMAP_REWARD_LIMIT>::iterator Limit = this->m_mapRewardLimit.find(iEvent);

	if(Limit != this->m_mapRewardLimit.end())
	{
		SYSTEMTIME Now;
		GetLocalTime(&Now);

		if(Now.wDayOfWeek == 0 || Now.wDayOfWeek == 6)
		{
			iCount *= Limit->second.iWeekendBox;
		}
	}

	if(iItemCode != -1 && iCount > 0)
	{
		for(int i = 0; i < iCount; i++)
		{
			_stGremoryCaseItem stItem{};

			stItem.btStorageType = GC_STORAGE_CHARACTER;
			stItem.btRewardSource = btRewardSource;
			stItem.wItemID = iItemCode;
			stItem.btItemDurability = 1;

			// dump 14039B2C0 (Devil Square) / 1403A6F70 (Doppelganger): the GremoryCase.xml time of the reward source
			g_GremoryCase.GDReqAddItemToGremoryCase(lpObj->m_Index, stItem, g_GremoryCase.GetRewardExpiryTime(btRewardSource));
		}
	}

	g_Log.Add("[integrationPNT][%s] ACC:%s, Name:%s, Point:%d", szTag, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_iEventMapPoint);
	lpObj->m_PlayerData->m_iEventMapPoint = 0;
}

// entry / leave of the event maps
void CEventMapPoint::ResetPoint(LPOBJ lpObj)
{
	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData != NULL)
	{
		lpObj->m_PlayerData->m_iEventMapPoint = 0;
	}
}

#define EVENTMAP_REWARD_COUNT_FILE	"EventRewardCount.txt"	// day, event, H (HWID) or A (account), value: one row per rewarded round

std::string CEventMapPoint::MakeRewardKey(int iEvent, char cKind, const char * szValue)
{
	std::string szKey = std::to_string(iEvent) + "\t" + cKind + "\t";

	for (const char * p = szValue; *p != 0; p++)
	{
		szKey += (*p == '\t' || *p == '\r' || *p == '\n') ? '_' : (char)tolower((BYTE)*p);
	}

	return szKey;
}

// the rows of the day; a file of another day starts again
void CEventMapPoint::LoadRewardCount(DWORD dwDay)
{
	this->m_mapRewardCount.clear();
	this->m_dwRewardDay = dwDay;

	std::string szDay = std::to_string(dwDay) + "\t";
	FILE * fp = NULL;
	bool bToday = false;

	if (fopen_s(&fp, EVENTMAP_REWARD_COUNT_FILE, "r") == 0 && fp != NULL)
	{
		char szLine[256];

		while (fgets(szLine, sizeof(szLine), fp) != NULL)
		{
			szLine[strcspn(szLine, "\r\n")] = 0;

			if (strncmp(szLine, szDay.c_str(), szDay.size()) == 0)
			{
				this->m_mapRewardCount[szLine + szDay.size()]++;
				bToday = true;
			}
		}

		fclose(fp);
	}

	if (bToday == false && fopen_s(&fp, EVENTMAP_REWARD_COUNT_FILE, "w") == 0 && fp != NULL)
	{
		fclose(fp);
	}
}

int CEventMapPoint::GetUserPoint(LPOBJ lpObj)
{
	return this->IsPointUser(lpObj) == true ? lpObj->m_PlayerData->m_iEventMapPoint : -1;
}

// asked once per player when the round pays out: false = experience and Zen only. iPoint: GetUserPoint before the experience of the
// round, which can make a master of a player who had no points to earn. bPlayed: hit a monster or was in the party of a kill, the only
// condition below master level where the game gives no contribution points. A round with rewards counts for the PC and for the
// account; the small reward of a survivor (Blood Castle) has a count of its own and leaves the rounds of a winner alone
bool CEventMapPoint::TakeReward(LPOBJ lpObj, int iEvent, int iPoint, bool bPlayed, bool bSurvivor)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	std::map<int, EVENTMAP_REWARD_LIMIT>::iterator Limit = this->m_mapRewardLimit.find(iEvent);

	if (Limit == this->m_mapRewardLimit.end() || lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return true;
	}

	if (Limit->second.iMinPoint > 0 && (bPlayed == false || (iPoint >= 0 && iPoint < Limit->second.iMinPoint)))
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 892), lpObj->m_Index, 1);
		g_Log.Add("[EventMap_INTGRTN][RewardLimit] [%s][%s] Event:%d no reward, Point:%d", lpObj->AccountID, lpObj->Name, iEvent,
			iPoint);
		return false;
	}

	if (Limit->second.iDailyCount <= 0)
	{
		return true;
	}

	SYSTEMTIME Now;
	GetLocalTime(&Now);
	DWORD dwDay = Now.wYear * 10000 + Now.wMonth * 100 + Now.wDay;

	std::vector<std::string> vtKey;
	int iKeyEvent = bSurvivor == true ? iEvent + 100 : iEvent;

	vtKey.push_back(MakeRewardKey(iKeyEvent, 'A', lpObj->AccountID));

	if (lpObj->m_PlayerData->HWID[0] != 0)
	{
		vtKey.push_back(MakeRewardKey(iKeyEvent, 'H', lpObj->m_PlayerData->HWID));
	}

	std::lock_guard<std::mutex> lock(this->m_RewardLock);

	if (this->m_dwRewardDay != dwDay)
	{
		this->LoadRewardCount(dwDay);
	}

	for (size_t i = 0; i < vtKey.size(); i++)
	{
		if (this->m_mapRewardCount[vtKey[i]] >= Limit->second.iDailyCount)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 891), lpObj->m_Index, 1);
			g_Log.Add("[EventMap_INTGRTN][RewardLimit] [%s][%s] Event:%d no reward, %s has its %d rounds", lpObj->AccountID, lpObj->Name, iKeyEvent,
				i == 0 ? "the account" : "the PC", Limit->second.iDailyCount);
			return false;
		}
	}

	FILE * fp = NULL;

	if (fopen_s(&fp, EVENTMAP_REWARD_COUNT_FILE, "a") != 0)
	{
		fp = NULL;
		g_Log.AddC(TColor::Red, "[EventMap_INTGRTN][RewardLimit] %s can not be written", EVENTMAP_REWARD_COUNT_FILE);
	}

	for (size_t i = 0; i < vtKey.size(); i++)
	{
		this->m_mapRewardCount[vtKey[i]]++;

		if (fp != NULL)
		{
			fprintf(fp, "%u\t%s\n", dwDay, vtKey[i].c_str());
		}
	}

	if (fp != NULL)
	{
		fclose(fp);
	}

	g_Log.Add("[EventMap_INTGRTN][RewardLimit] [%s][%s] Event:%d reward, account %d, PC %d of %d", lpObj->AccountID, lpObj->Name, iKeyEvent,
		this->m_mapRewardCount[vtKey[0]], vtKey.size() > 1 ? this->m_mapRewardCount[vtKey[1]] : 0, Limit->second.iDailyCount);
	return true;
}

// the VIP Event Type (VIPSystem.xml EntryDailyLimit) of each entry count: BC 1, CC 0, DS 2, DG 5, IG 3, IT 4, 6, 7
static const int s_iEventMapVipEventType[MAX_EVENTMAP_TYPE] = { 1, 0, 2, 5, 3, 4, 6, 7 };

// S22 IGC.GameServer_R_dump.exe sub_1405FFA60 (1405FFE5C..1405FFEC9): the daily limit of the event, replaced for a VIP user by the
// EntryDailyLimit of its VIP Event Type above 0 (GCSendEnterCount sends the VIP value unless it is 0xFF)
int CEventMapPoint::GetEnterLimit(LPOBJ lpObj, int iType)
{
	if (iType < 0 || iType >= MAX_EVENTMAP_TYPE)
	{
		return 0;
	}

	int iVipLimit = g_VipSystem.GetEntryDailyLimit(lpObj, s_iEventMapVipEventType[iType]);

	if (iVipLimit > 0)
	{
		return iVipLimit;
	}

	return this->m_iEnterLimit[iType];
}

// Local serialized SDK count operation for S22 sub_1403E9C30/
// sub_1403E9ED0/sub_1403EA300 and the daily reset1405396FB..1405397FF.
// Recursive ownership permits the existing nested save/send calls; no actor
// lifetime guarantee or new persistence protocol is implied.
int CEventMapPoint::CheckEnterLimit(LPOBJ lpObj, int iType, int* lpPassPos)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	std::lock_guard<std::recursive_mutex> lock(this->m_CountLock);

	if(lpObj == NULL || iType < 0 || iType >= MAX_EVENTMAP_TYPE || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return EVENTMAP_ENTER_OK;
	}

	if(lpObj->m_PlayerData->m_bEventMapEnterLoaded == false)
	{
		this->GDReqEnterCount(lpObj);
		return EVENTMAP_ENTER_NOT_LOADED;
	}

	int iEnterLimit = this->GetEnterLimit(lpObj, iType);

	if(iEnterLimit <= 0 || lpObj->m_PlayerData->m_btEventMapEnterCount[iType] < iEnterLimit)
	{
		return EVENTMAP_ENTER_OK;
	}

	for(int i = INVENTORY_BAG_START; i < MAIN_INVENTORY_SIZE; i++)
	{
		if(lpObj->pInventory[i].IsItem() == TRUE && lpObj->pInventory[i].m_Type == ITEMGET(13, 479) && lpObj->pInventory[i].m_Durability > 0.0f)
		{
			if(lpPassPos != NULL)
			{
				*lpPassPos = i;
				return EVENTMAP_ENTER_OK;
			}

			g_Log.Add("[EventMap_INTGRTN][EnterCountLimit] [%s][%s] Type:%d entry pass used (Count:%d)",
					  lpObj->AccountID, lpObj->Name, iType, lpObj->m_PlayerData->m_btEventMapEnterCount[iType]);

			gObjInventoryItemSet(lpObj->m_Index, i, -1);
			lpObj->pInventory[i].Clear();
			GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, i, 1);
			return EVENTMAP_ENTER_OK;
		}
	}

	g_Log.Add("[EventMap_INTGRTN][EnterCountLimit] [%s][%s] Type:%d limit over (Count:%d/%d)",
			  lpObj->AccountID, lpObj->Name, iType, lpObj->m_PlayerData->m_btEventMapEnterCount[iType], iEnterLimit);

	return EVENTMAP_ENTER_LIMIT;
}

// Local serialized SDK count operation for S22 sub_1403E9C30/
// sub_1403E9ED0/sub_1403EA300 and the daily reset1405396FB..1405397FF.
// Recursive ownership permits the existing nested save/send calls; no actor
// lifetime guarantee or new persistence protocol is implied.
void CEventMapPoint::AddEnterCount(LPOBJ lpObj, int iType)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	std::lock_guard<std::recursive_mutex> lock(this->m_CountLock);

	if(iType < 0 || iType >= MAX_EVENTMAP_TYPE || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bEventMapEnterLoaded == false)
	{
		return;
	}

	if(lpObj->m_PlayerData->m_btEventMapEnterCount[iType] < 0xFF)
	{
		lpObj->m_PlayerData->m_btEventMapEnterCount[iType]++;
	}

	this->GDSaveEnterCount(lpObj);
	this->GCSendEnterCount(lpObj, 1);

	g_Log.Add("[EventMap_INTGRTN][EnterCountLimit] [%s][%s] Type:%d Count:%d", lpObj->AccountID, lpObj->Name, iType,
			  lpObj->m_PlayerData->m_btEventMapEnterCount[iType]);
}

// Local SDK event-start producer for the S22 count contract consumed by
// sub_1405FDFC0/sub_1405FF2E0/sub_1405FFA60. Existing event owners keep
// their start timing; count and SeasonPass progress are not moved to entry.
void CEventMapPoint::AddEnterCountOnMap(int iMapNumber, int iType)
{
	for(int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if(lpObj->Connected == PLAYER_PLAYING && lpObj->Type == OBJ_USER && lpObj->MapNumber == iMapNumber)
		{
			this->AddEnterCount(lpObj, iType);

			switch(iType)
			{
			case EVENTMAP_BLOODCASTLE:
				g_SeasonPassMng.MissionProgress(n, SEASONPASS_MISSION_BLOOD_CASTLE, 1);
				break;
			case EVENTMAP_CHAOSCASTLE:
				g_SeasonPassMng.MissionProgress(n, SEASONPASS_MISSION_CHAOS_CASTLE, 1);
				break;
			case EVENTMAP_DEVILSQUARE:
				g_SeasonPassMng.MissionProgress(n, SEASONPASS_MISSION_DEVIL_SQUARE, 1);
				break;
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403E9B70: existing count
// request/save/client notification. Retain the native packet and validate its actor.
void CEventMapPoint::GDReqEnterCount(LPOBJ lpObj)
{
	if(lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	PMSG_REQ_EVENTMAP_ENTERCOUNT pMsg{};

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFD, 0xFB, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);

	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// Local serialized SDK count operation for S22 sub_1403E9C30/
// sub_1403E9ED0/sub_1403EA300 and the daily reset1405396FB..1405397FF.
// Recursive ownership permits the existing nested save/send calls; no actor
// lifetime guarantee or new persistence protocol is implied.
void CEventMapPoint::DGAnsEnterCount(PMSG_EVENTMAP_ENTERCOUNT* lpMsg, int iSize)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	std::lock_guard<std::recursive_mutex> lock(this->m_CountLock);

	if(lpMsg == NULL || iSize != sizeof(*lpMsg) || lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xFD || lpMsg->h.subcode != 0xFB || ObjectMaxRange(lpMsg->aIndex) == FALSE || gObjIsConnected(lpMsg->aIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpObj = &gObj[lpMsg->aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || memcmp(lpObj->Name, lpMsg->szName, MAX_ACCOUNT_LEN) != 0 || lpObj->m_PlayerData->m_bEventMapEnterLoaded == true)
	{
		return;
	}
	lpObj->m_PlayerData->m_bEventMapEnterLoaded = true;
	memcpy(lpObj->m_PlayerData->m_btEventMapEnterCount, lpMsg->btCount, MAX_EVENTMAP_TYPE);
	this->GCSendEnterCount(lpObj, 0);
	this->GCSendEnterCount(lpObj, 1);
}

// Local serialized SDK count operation for S22 sub_1403E9C30/
// sub_1403E9ED0/sub_1403EA300 and the daily reset1405396FB..1405397FF.
// Recursive ownership permits the existing nested save/send calls; no actor
// lifetime guarantee or new persistence protocol is implied.
void CEventMapPoint::GDSaveEnterCount(LPOBJ lpObj)
{
	std::lock_guard<std::recursive_mutex> lock(this->m_CountLock);

	if(lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if(lpObj->m_PlayerData->m_bEventMapEnterLoaded == false)
	{
		return;
	}

	PMSG_EVENTMAP_ENTERCOUNT pMsg{};

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFD, 0xFC, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;
	memcpy(pMsg.btCount, lpObj->m_PlayerData->m_btEventMapEnterCount, MAX_EVENTMAP_TYPE);

	wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// Local serialized SDK count operation for S22 sub_1403E9C30/
// sub_1403E9ED0/sub_1403EA300 and the daily reset1405396FB..1405397FF.
// Recursive ownership permits the existing nested save/send calls; no actor
// lifetime guarantee or new persistence protocol is implied.
void CEventMapPoint::GCSendEnterCount(LPOBJ lpObj, BYTE btType)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	std::lock_guard<std::recursive_mutex> lock(this->m_CountLock);

	if(lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if(btType != 0 && btType != 1)
	{
		return;
	}

	PMSG_EVENTMAP_ENTERCOUNT_INFO pMsg{};

	PHeadSubSetB((LPBYTE)&pMsg, S2C_ACCOUNT, S2C_ACCOUNT_EVENTMAP_ENTERCOUNT, sizeof(pMsg));
	pMsg.btType = btType;

	bool bVip = (btType == 0) && g_VipSystem.IsVipUser(lpObj) == true;

	for(int i = 0; i < MAX_EVENTMAP_TYPE; i++)
	{
		if(btType == 1)
		{
			pMsg.btCount[i] = lpObj->m_PlayerData->m_btEventMapEnterCount[i];
			continue;
		}

		BYTE btLimit = bVip ? (BYTE)g_VipSystem.GetEntryDailyLimit(lpObj, s_iEventMapVipEventType[i]) : 0xFF;

		pMsg.btCount[i] = (btLimit == 0xFF) ? (BYTE)this->m_iEnterLimit[i] : btLimit;
	}

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

// Local serialized SDK count operation for S22 sub_1403E9C30/
// sub_1403E9ED0/sub_1403EA300 and the daily reset1405396FB..1405397FF.
// Recursive ownership permits the existing nested save/send calls; no actor
// lifetime guarantee or new persistence protocol is implied.
void CEventMapPoint::DayChange()
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	std::lock_guard<std::recursive_mutex> lock(this->m_CountLock);

	for(int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if(lpObj->Connected < PLAYER_LOGGED || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
		{
			continue;
		}

		lpObj->m_PlayerData->m_bEventMapEnterLoaded = true;
		memset(lpObj->m_PlayerData->m_btEventMapEnterCount, 0, sizeof(lpObj->m_PlayerData->m_btEventMapEnterCount));

		this->GDSaveEnterCount(lpObj);
		this->GCSendEnterCount(lpObj, 1);
	}
}

void CEventMapPoint::UseEventItem(LPOBJ lpObj, int iPos)
{
	if (iPos < 0 || iPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iPos].IsItem() == FALSE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iPos];
	bool bCount = lpItem->m_Type == ITEMGET(13,46) || lpItem->m_Type == ITEMGET(13,51) || lpItem->m_Type == ITEMGET(13,47) || lpItem->m_Type == ITEMGET(13,121) || lpItem->m_Type == ITEMGET(13,479);

	if (bCount == true && lpItem->m_Durability > 1.0f)
	{
		lpItem->m_Durability -= 1.0f;
		GSProtocol.GCItemDurSend2(lpObj->m_Index, iPos, lpItem->m_Durability, 0);
		return;
	}

	gObjInventoryDeleteItem(lpObj->m_Index, iPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
}

// S22 IGC.GameServer_R_dump.exe sub_1403EB090, unchanged36-byte FD:03.
// Local ownership retains the request/connection/items until its reply; duplicate
// requests cannot create multiple debits, and a rejected send clears ownership.
void CEventMapPoint::GDReqEventMapEnter(LPOBJ lpObj, BYTE btEvent, BYTE btLevel, BYTE btTicketPos, int iPassPos)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if(lpObj == NULL || btLevel >= 7 || this->ValidateEnterItems(lpObj, btEvent, btTicketPos, iPassPos) == false)
	{
		return;
	}
	EVENTMAP_ENTRY_REQUEST_CONTEXT Context{};
	Context.dwJoinKey = lpObj->m_dwJoinKey;
	Context.Request.aIndex = lpObj->m_Index;
	memcpy(Context.Request.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(Context.Request.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	Context.Request.btEvent = btEvent;
	Context.Request.btLevel = btLevel;
	Context.Request.btTicketPos = btTicketPos;
	Context.Request.btPassPos = iPassPos < 0 ? 0xFF : (BYTE)iPassPos;
	PHeadSubSetB((LPBYTE)&Context.Request, 0xFD, 0x03, sizeof(Context.Request));
	Context.ui64TicketSerial = lpObj->pInventory[btTicketPos].m_Number;
	Context.iTicketType = lpObj->pInventory[btTicketPos].m_Type;
	Context.sTicketLevel = lpObj->pInventory[btTicketPos].m_Level;
	if(Context.Request.btPassPos != 0xFF)
	{
		Context.ui64PassSerial = lpObj->pInventory[Context.Request.btPassPos].m_Number;
	}
	std::lock_guard<std::mutex> lock(this->m_EntryLock);
	if(this->m_EntryRequests.find(lpObj->m_Index) != this->m_EntryRequests.end())
	{
		return;
	}
	this->m_EntryRequests.emplace(lpObj->m_Index, Context);
	if(wsExDbCli.DataSend((char*)&Context.Request, sizeof(Context.Request)) == FALSE)
	{
		this->m_EntryRequests.erase(lpObj->m_Index);
		this->SendEnterResult(lpObj->m_Index, btEvent, 2);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403EB180: reserve in the existing
// owner after physical40-byte validation. Only the market server accepts FD:03.
void CEventMapPoint::DGReqEventMapEnter(SDHP_EVENTMAP_ENTER* lpMsg, int iSize)
{
	if(lpMsg == NULL || iSize != sizeof(*lpMsg) || lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xFD || lpMsg->h.subcode != 0x03 || g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}

	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];
	memset(szAccountID, 0x00, sizeof(szAccountID));
	memset(szName, 0x00, sizeof(szName));
	memcpy(szAccountID, lpMsg->szAccountID, MAX_ACCOUNT_LEN);
	memcpy(szName, lpMsg->szName, MAX_ACCOUNT_LEN);

	BYTE btResult = 2;

	switch(lpMsg->btEvent)
	{
	case EVENTMAP_ENTER_CHAOSCASTLE:
		if(g_ChaosCastle.CheckCanEnter(lpMsg->btLevel) == true)
		{
			g_ChaosCastle.CheckUsersOnConnect(lpMsg->btLevel);
			btResult = (g_ChaosCastle.ReserveEnter(lpMsg->btLevel, szAccountID, szName) == true) ? 0 : 5;
		}
		break;

	case EVENTMAP_ENTER_BLOODCASTLE:
		if(g_BloodCastle.CheckCanEnter(lpMsg->btLevel) == true)
		{
			g_BloodCastle.CheckUsersOnConnect(lpMsg->btLevel);
			btResult = (g_BloodCastle.ReserveEnter(lpMsg->btLevel, szAccountID, szName) == true) ? 0 : 5;
		}
		break;

	case EVENTMAP_ENTER_DEVILSQUARE:
		if(g_DevilSquare.GetState() == DevilSquare_OPEN)
		{
			g_DevilSquare.CheckUsersOnConnect(lpMsg->btLevel);

			if(g_DevilSquare.GetObjCount(lpMsg->btLevel) >= g_DevilSquare.GetMaxUserInSquare())
			{
				btResult = 5;
			}

			else
			{
				btResult = (g_DevilSquare.ReserveEnter(lpMsg->btLevel, szAccountID, szName) == TRUE) ? 0 : 5;
			}
		}
		break;
	}

	g_Log.Add("[EventMap_INTGRTN][Enter] [%s][%s] Event:%d Level:%d from server %d -> result %d",
			  szAccountID, szName, lpMsg->btEvent, lpMsg->btLevel + 1, lpMsg->iServerCode, btResult);

	lpMsg->btResult = btResult;
	PHeadSubSetB((LPBYTE)lpMsg, 0xFD, 0x04, sizeof(SDHP_EVENTMAP_ENTER));
	wsExDbCli.DataSend((char*)lpMsg, sizeof(SDHP_EVENTMAP_ENTER));
}

// Local extraction of S22 sub_1403EB370 ticket/pass mutations. Validate
// both items before mutation; never decrement an arbitrary replacement item.
// Retain native durability arithmetic and the distinct ticket/pass delete flags.
static void EventMapEnterUseItems(int aIndex, BYTE btTicketPos, BYTE btPassPos, int iDeleteType, int iCountType)
{
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];

	if(btTicketPos >= MAIN_INVENTORY_SIZE)
	{
		return;
	}
	CItem* lpRequiredTicket = &lpObj->pInventory[btTicketPos];
	if(lpRequiredTicket->IsItem() == FALSE || (lpRequiredTicket->m_Type != iDeleteType && (lpRequiredTicket->m_Type != iCountType || lpRequiredTicket->m_Durability <= 0.0f)))
	{
		return;
	}
	if(btPassPos != 0xFF && (btPassPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPassPos].IsItem() == FALSE || lpObj->pInventory[btPassPos].m_Type != ITEMGET(13, 479) || lpObj->pInventory[btPassPos].m_Durability <= 0.0f))
	{
		return;
	}

	if(btTicketPos < INVENTORY_SIZE) // port guard: the dump reads the inventory at any byte position
	{
		CItem* lpTicket = &lpObj->pInventory[btTicketPos];

		if(lpTicket->m_Type == iDeleteType || (lpTicket->m_Type == iCountType && lpTicket->m_Durability == 1.0f))
		{
			gObjInventoryDeleteItem(aIndex, btTicketPos);
			GSProtocol.GCInventoryItemDeleteSend(aIndex, btTicketPos, 1);
		}
		else if(lpTicket->m_Type == iCountType && lpTicket->m_Durability > 1.0f)
		{
			lpTicket->m_Durability -= 1.0f;
			GSProtocol.GCItemDurSend2(aIndex, btTicketPos, (BYTE)lpTicket->m_Durability, 0);
		}
	}

	if(btPassPos < MAIN_INVENTORY_SIZE)
	{
		CItem* lpPass = &lpObj->pInventory[btPassPos];

		lpPass->m_Durability = (float)((double)lpPass->m_Durability - 1.0);

		if(lpPass->m_Durability <= 0.0f)
		{
			gObjInventoryDeleteItem(aIndex, btPassPos);
			GSProtocol.GCInventoryItemDeleteSend(aIndex, btPassPos, 0);
		}
		else
		{
			GSProtocol.GCItemDurSend(aIndex, btPassPos, (BYTE)lpPass->m_Durability, 0, 0);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403EB370, native36-byte reply.
// Claim the matching local request once, then release its map lock before
// inventory, party, Lua and map-move callbacks can call the close owner.
void CEventMapPoint::DGAnsEventMapEnter(SDHP_ANS_EVENTMAP_ENTER* lpMsg, int iSize)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if(lpMsg == NULL || iSize != sizeof(*lpMsg) || lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xFD || lpMsg->h.subcode != 0x04 || ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	int aIndex = lpMsg->aIndex;

	if(gObjIsConnected(aIndex) == FALSE)
	{
		g_Log.Add("DG_AnsEventMapEnter gObjIsConnected error");
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(strncmp(lpObj->AccountID, lpMsg->szAccountID, MAX_ACCOUNT_LEN) != 0)
	{
		g_Log.Add("DG_AnsEventMapEnter AccountID error");
		return;
	}

	if(strncmp(lpObj->Name, lpMsg->szName, MAX_ACCOUNT_LEN) != 0)
	{
		g_Log.Add("DG_AnsEventMapEnter Name error");
		return;
	}

	EVENTMAP_ENTRY_REQUEST_CONTEXT Context{};
	{
		std::lock_guard<std::mutex> lock(this->m_EntryLock);
		std::map<int, EVENTMAP_ENTRY_REQUEST_CONTEXT>::iterator it = this->m_EntryRequests.find(aIndex);
		if(it == this->m_EntryRequests.end() || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
		{
			return;
		}
		EVENTMAP_ENTRY_REQUEST_CONTEXT* lpContext = &it->second;
		if(lpContext->dwJoinKey != lpObj->m_dwJoinKey || memcmp(lpContext->Request.szAccountID, lpMsg->szAccountID, MAX_ACCOUNT_LEN) != 0 || memcmp(lpContext->Request.szName, lpMsg->szName, MAX_ACCOUNT_LEN) != 0 || lpContext->Request.btEvent != lpMsg->btEvent || lpContext->Request.btLevel != lpMsg->btLevel || lpContext->Request.btTicketPos != lpMsg->btTicketPos || lpContext->Request.btPassPos != lpMsg->btPassPos)
		{
			return;
		}
		Context = *lpContext;
		this->m_EntryRequests.erase(it);
	}
	if(lpMsg->btResult == 0 && (lpMsg->btLevel >= 7 || this->ValidateEnterItems(lpObj, lpMsg->btEvent, lpMsg->btTicketPos, lpMsg->btPassPos) == false || lpObj->pInventory[lpMsg->btTicketPos].m_Number != Context.ui64TicketSerial || lpObj->pInventory[lpMsg->btTicketPos].m_Type != Context.iTicketType || lpObj->pInventory[lpMsg->btTicketPos].m_Level != Context.sTicketLevel || (lpMsg->btPassPos != 0xFF && lpObj->pInventory[lpMsg->btPassPos].m_Number != Context.ui64PassSerial)))
	{
		this->SendEnterResult(aIndex, lpMsg->btEvent, 1);
		return;
	}

	// not in the dump: gObjMoveGate refuses a player with an open window, and at this point the ticket would be gone. The entry without
	// a server change closes the window of the event NPC (type 12) itself; here only the close packet of the client did it, if it came
	// before the answer of the market server
	if(lpMsg->btResult == 0 && lpObj->m_IfState.use != 0)
	{
		if(lpObj->m_IfState.type != 12)
		{
			this->SendEnterResult(aIndex, lpMsg->btEvent, 1);
			return;
		}

		lpObj->m_IfState.state = 0;
		lpObj->m_IfState.type = 0;
		lpObj->m_IfState.use = 0;
	}

	BYTE btLevel = lpMsg->btLevel;

	if(lpMsg->btResult != 0)
	{
		if(lpMsg->btEvent == EVENTMAP_ENTER_CHAOSCASTLE)
		{
			PMSG_EVENTMAP_ENTER_RESULT pResult{};
			PHeadSubSetB((LPBYTE)&pResult, 0xAF, 0x01, sizeof(pResult));
			pResult.btResult = lpMsg->btResult;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		}

		else
		{
			PMSG_DEFRESULT pResult{};
			PHeadSetB((LPBYTE)&pResult, lpMsg->btEvent == EVENTMAP_ENTER_BLOODCASTLE ? S2C_BLOODCASTLE_ENTER_RESULT : S2C_DEVILSQUARE_MOVE, sizeof(pResult));
			pResult.result = lpMsg->btResult;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		}

		return;
	}

	static const int s_BloodCastleGate[7] = {66, 67, 68, 69, 70, 71, 80};
	static const int s_ChaosCastleGate[7] = {82, 83, 84, 85, 86, 87, 272};

	switch(lpMsg->btEvent)
	{
	case EVENTMAP_ENTER_BLOODCASTLE:
		EventMapEnterUseItems(aIndex, lpMsg->btTicketPos, lpMsg->btPassPos, ITEMGET(13, 18), ITEMGET(13, 47)); // 1403EB4C8

		if(btLevel < 7)
		{
			gObjMoveGate(aIndex, s_BloodCastleGate[btLevel]);
		}

		g_Log.Add("[Blood Castle] (%d) (Account:%s, Name:%s) Entered Blood Castle", btLevel + 1, lpObj->AccountID, lpObj->Name);
		LuaPlugin_OnBloodCastleEnter(aIndex, btLevel); // Plugins\LuaAPI (dump 1403EB370, 0-based level here)
		break;

	case EVENTMAP_ENTER_DEVILSQUARE:
	{
		int iMoveGate = CDevilSquare::GetMoveGate(btLevel); // 14039B950

		if(iMoveGate == -1)
		{
			g_Log.Add("[DevilSquare] [%s][%s] GetDevilSquareMoveGate() failed", lpObj->AccountID, lpObj->Name);
			return;
		}

		g_Log.Add("[DevilSquare] [%s][%s] Move DevilSquare success [%d][%d] RemoveItem[%s][%d]", lpObj->AccountID, lpObj->Name,
				  lpObj->Level, btLevel, (lpMsg->btTicketPos < INVENTORY_SIZE) ? lpObj->pInventory[lpMsg->btTicketPos].GetName() : "", lpMsg->btTicketPos);

		EventMapEnterUseItems(aIndex, lpMsg->btTicketPos, lpMsg->btPassPos, ITEMGET(14, 19), ITEMGET(13, 46));
		lpObj->m_bDevilSquareAuth = true;
		gObjMoveGate(aIndex, iMoveGate);
		LuaPlugin_OnDevilSquareEnter(aIndex, btLevel); // Plugins\LuaAPI (dump 1403EB370)
	}
	break;

	case EVENTMAP_ENTER_CHAOSCASTLE:
	{
		if(g_ChaosCastle.PayUserEnterMoney(aIndex, btLevel) == FALSE)
		{
			this->SendEnterResult(aIndex, lpMsg->btEvent, 7);
			return;
		}
		EventMapEnterUseItems(aIndex, lpMsg->btTicketPos, lpMsg->btPassPos, ITEMGET(13, 29), ITEMGET(13, 121));
		g_ChaosCastle.PrepareUserForEnter(lpObj);

		char szTemp[256];
		wsprintf(szTemp, Lang.GetText(lpObj->m_iLangID, 124), btLevel + 1);
		GSProtocol.GCServerMsgStringSend(szTemp, aIndex, 1);

		if(btLevel < 7)
		{
			gObjMoveGate(aIndex, s_ChaosCastleGate[btLevel]);
		}

		g_Log.Add("[Chaos Castle] (%d) (Account:%s, Name:%s) Entered Chaos Castle", btLevel + 1, lpObj->AccountID, lpObj->Name);
		LuaPlugin_OnChaosCastleEnter(aIndex, btLevel); // Plugins\LuaAPI (dump 1403EB370)
	}
	break;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1402F5AF0/sub_14036AB00/sub_14039B750:
// retain complete market arrival/state/reservation/result/fallback paths.
// Validate the actor before binding; no reservation or entry counter is invented.
void CEventMapPoint::EnterReservedEvent(int aIndex)
{
	if(g_ConfigRead.server.GetServerType() != SERVER_MARKET || ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if(BC_MAP_RANGE(lpObj->MapNumber)) // dump 1402F5AF0
	{
		PMSG_DEFRESULT pResult{};
		PHeadSetB((LPBYTE)&pResult, S2C_BLOODCASTLE_ENTER_RESULT, sizeof(pResult));
		pResult.result = 0;

		int iBridgeIndex = g_BloodCastle.GetBridgeIndex(lpObj->MapNumber);

		if(g_BloodCastle.CheckCanEnter(iBridgeIndex) == false)
		{
			pResult.result = 2;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[Blood Castle] Enter fail not enter state [%s], [%s]", lpObj->AccountID, lpObj->Name);
			gObjMoveGate(aIndex, 333);
			return;
		}

		int iSub = g_BloodCastle.EnterUserBridge(iBridgeIndex, aIndex);

		if(iSub == -1)
		{
			pResult.result = 5;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[Blood Castle] Enter fail Max user Count [%s], [%s]", lpObj->AccountID, lpObj->Name);
			gObjMoveGate(aIndex, 333);
			return;
		}

		lpObj->m_cBloodCastleIndex = iBridgeIndex;
		lpObj->m_cBloodCastleSubIndex = iSub;
		lpObj->m_iBloodCastleEXP = 0;
		g_BloodCastle.SearchUserDeleteQuestItem(aIndex);

		char szTemp[256];
		wsprintf(szTemp, Lang.GetText(lpObj->m_iLangID, 74), iBridgeIndex + 1);
		GSProtocol.GCServerMsgStringSend(szTemp, aIndex, 1);
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[Blood Castle] (%d) (Account:%s, Name:%s) Entered Blood Castle by MapMove", iBridgeIndex + 1, lpObj->AccountID, lpObj->Name);
		return;
	}

	if(CC_MAP_RANGE(lpObj->MapNumber)) // dump 14036AB00
	{
		PMSG_EVENTMAP_ENTER_RESULT pResult{};
		PHeadSubSetB((LPBYTE)&pResult, 0xAF, 0x01, sizeof(pResult));
		pResult.btResult = 0;

		int iChaosCastleIndex = g_ChaosCastle.GetChaosCastleIndex(lpObj->MapNumber);

		if(g_ChaosCastle.CheckCanEnter(iChaosCastleIndex) == false)
		{
			pResult.btResult = 2;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[Chaos Castle] Enter fail not enter state [%s], [%s]", lpObj->AccountID, lpObj->Name);
			gObjMoveGate(aIndex, 333);
			return;
		}

		int iSub = g_ChaosCastle.EnterUserChaosCastle(iChaosCastleIndex, aIndex);

		if(iSub == -1)
		{
			pResult.btResult = 5;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[Chaos Castle] Enter fail Max user Count [%s], [%s]", lpObj->AccountID, lpObj->Name);
			gObjMoveGate(aIndex, 333);
			return;
		}

		lpObj->m_cChaosCastleIndex = iChaosCastleIndex;
		lpObj->m_cChaosCastleSubIndex = iSub;
		this->ResetPoint(lpObj);
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[Chaos Castle] (%d) (Account:%s, Name:%s) Chaos Castle by MapMove", iChaosCastleIndex + 1, lpObj->AccountID, lpObj->Name);
		return;
	}

	if(DS_MAP_RANGE(lpObj->MapNumber)) // dump 14039B750
	{
		PMSG_DEFRESULT pResult{};
		PHeadSetB((LPBYTE)&pResult, S2C_DEVILSQUARE_MOVE, sizeof(pResult));
		pResult.result = 0;

		if(g_DevilSquare.GetState() != DevilSquare_OPEN)
		{
			pResult.result = 2;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[Devil Square] Enter fail not enter state [%s], [%s]", lpObj->AccountID, lpObj->Name);
			gObjMoveGate(aIndex, 333);
			return;
		}

		int iSquareNumber = g_DevilSquare.GetUserLevelToEnter(aIndex);

		if(DS_LEVEL_RANGE(iSquareNumber) == FALSE || g_DevilSquare.EnterReservedUser(iSquareNumber, aIndex) == FALSE)
		{
			pResult.result = 5;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[Devil Square] Enter fail Max user Count [%s], [%s]", lpObj->AccountID, lpObj->Name);
			gObjMoveGate(aIndex, 333);
			return;
		}

		lpObj->m_nEventExp = 0;
		lpObj->m_nEventScore = 0;
		lpObj->m_nEventMoney = 0;
		lpObj->m_bDevilSquareIndex = iSquareNumber;
		lpObj->m_bDevilSquareAuth = true;
		this->ResetPoint(lpObj);
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[Devil Square] (%d) (Account:%s, Name:%s) Entered Devil Square by MapMove", iSquareNumber + 1, lpObj->AccountID, lpObj->Name);
	}
}

// dump 1403E9690: the 90:00 state is not for the event maps nor some servers (2, 4, 5)
bool CEventMapPoint::CanSeeEventState(int iMapNumber, BYTE btType)
{
	int iServerType = g_ConfigRead.server.GetServerType();

	if (iServerType >= 2 && iServerType <= 5 && iServerType != 3)
	{
		return false;
	}

	if ((iMapNumber >= 18 && iMapNumber <= 23) || iMapNumber == 53)
	{
		return false;
	}

	if (iMapNumber < 11)
	{
		return iMapNumber != 9 && !(iMapNumber == 34 && btType == EVENTMAP_STATE_CRYWOLF);
	}

	if (iMapNumber <= 17 || iMapNumber == 32)
	{
		return false;
	}

	if (iMapNumber < 45)
	{
		return !(iMapNumber == 34 && btType == EVENTMAP_STATE_CRYWOLF);
	}

	if (iMapNumber <= 49 || iMapNumber == 98 || iMapNumber == 99 || (iMapNumber >= 82 && iMapNumber <= 90))
	{
		return false;
	}

	if (iMapNumber < 82)
	{
		return true;
	}

	int iBit = iMapNumber - 92;

	if (iBit < 0 || iBit > 47)
	{
		return true;
	}

	return ((0x800000080211ULL >> iBit) & 1) == 0;	// 92, 96, 101, 111, 139
}

// dump 1403E93C0: C1 06 90:00
void CEventMapPoint::SendEventState(int aIndex, BYTE btType, BYTE btState)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	PMSG_EVENT_STATE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x90, 0x00, sizeof(pMsg));
	pMsg.btType = btType;
	pMsg.btState = btState;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1403E95D0
void CEventMapPoint::SetLocalEventState(BYTE btType, BYTE btState)
{
	if (btType < MAX_EVENTMAP_STATE_TYPE)
	{
		this->m_btEventState[btType] = btState;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObjIsConnected(n) == TRUE && gObj[n].Type == OBJ_USER && this->CanSeeEventState(gObj[n].MapNumber, btType) == true)
		{
			this->SendEventState(n, btType, btState);
		}
	}

	g_Log.Add("[EventMap_Intgrtn][SetEventMapInfoLocal][CHANGE] BattleType:%d,BattleStatus:%d", btType, btState);
}

// dump 1403B513F (JGGetCharacterInfo) / 14068E8DA (gObjMoveDataLoadingOK): the open events of the group
void CEventMapPoint::SendEventStates(int aIndex)
{
	static const BYTE s_btType[] = { EVENTMAP_STATE_CHAOSCASTLE, EVENTMAP_STATE_BLOODCASTLE, EVENTMAP_STATE_DEVILSQUARE, EVENTMAP_STATE_ILLUSIONTEMPLE,
		EVENTMAP_STATE_DOPPELGANGER, EVENTMAP_STATE_BOSSBATTLE, EVENTMAP_STATE_CRYWOLF };

	for (int i = 0; i < sizeof(s_btType); i++)
	{
		if (this->m_btEventState[s_btType[i]] == EVENTMAP_STATE_OPEN && this->CanSeeEventState(gObj[aIndex].MapNumber, s_btType[i]) == true)
		{
			this->SendEventState(aIndex, s_btType[i], EVENTMAP_STATE_OPEN);
		}
	}
}

// dump 1403E9330: C1 08 FD:FE to the ExDataServer
void CEventMapPoint::GDSendEventMapInfo(BYTE btType, BYTE btState)
{
	SDHP_EVENTMAP_INFO pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFD, 0xFE, sizeof(pMsg));
	pMsg.btType = btType;
	pMsg.btState = btState;
	pMsg.wServerGroup = (WORD)g_MapServerManager.GetMapSvrGroup();	// -1 (0xFFFF) without map server data

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
	g_Log.Add("[EventMapPointIntegration][GS_SendEventMapInfo] Send Notify To DATA svr TYPE:%d, SVR_GRP %d, Status:%d ", btType, pMsg.wServerGroup, btState);
}

// dump 1403E9460: the state of an event of the group, to the users that can see it
void CEventMapPoint::DGAnsEventMapInfo(SDHP_EVENTMAP_INFO * lpMsg)
{
	switch (lpMsg->btType)
	{
		case EVENTMAP_STATE_CHAOSCASTLE:
		case EVENTMAP_STATE_BLOODCASTLE:
		case EVENTMAP_STATE_DEVILSQUARE:
		case EVENTMAP_STATE_ILLUSIONTEMPLE:
		case EVENTMAP_STATE_DOPPELGANGER:
		case EVENTMAP_STATE_CRYWOLF:
			this->m_btEventState[lpMsg->btType] = lpMsg->btState;
			break;
		default:
			g_Log.Add("[EventMap_Intgrtn][DG_Ans_EventMapInfo] [ERROR] BattleType:%d,BattleStatus:%d", lpMsg->btType, lpMsg->btState);
			return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObjIsConnected(n) == TRUE && gObj[n].Type == OBJ_USER && this->CanSeeEventState(gObj[n].MapNumber, lpMsg->btType) == true)
		{
			this->SendEventState(n, lpMsg->btType, lpMsg->btState);
		}
	}

	g_Log.Add("[EventMap_Intgrtn][DG_Ans_EventMapInfo][CHANGE] BattleType:%d,BattleStatus:%d", lpMsg->btType, lpMsg->btState);
}

// dump 1403EA4B0: C2 FD:00 with the notice of every language to the ExDataServer
void CEventMapPoint::GDSendEventMapNotice(BYTE btType, NOTICE_LANG * lpNotice, BYTE btAction)
{
	SDHP_EVENTMAP_NOTICE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0xFD, 0x00, sizeof(pMsg));
	pMsg.btType = btType;
	pMsg.btAction = btAction;

	if (lpNotice != NULL)
	{
		pMsg.Notice.btType = lpNotice->btType;

		for (int i = 0; i < MAX_NOTICE_LANG; i++)
		{
			memcpy(pMsg.Notice.szNotice[i], lpNotice->szNotice[i], sizeof(pMsg.Notice.szNotice[i]));
		}
	}

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// the notice of the user language as a type 0 notice (dump 1403EA6BA: 14064CD60 with the text at +0x15 + LangID * 256)
static void EventMapNoticeSend(int aIndex, SDHP_EVENTMAP_NOTICE * lpMsg)
{
	int iLang = (gObj[aIndex].m_iLangID >= 0 && gObj[aIndex].m_iLangID < MAX_NOTICE_LANG) ? gObj[aIndex].m_iLangID : 0;
	PMSG_NOTICE pNotice;

	TNotice::MakeNoticeMsg(&pNotice, 0, lpMsg->Notice.szNotice[iLang]);
	TNotice::SendNoticeToUser(aIndex, &pNotice);
}

// the countdown of the event (C1 92) to the playing users out of the event maps; bAllEvents also skips Illusion Temple 45..49,
// 98..99 and the Imperial Guardian instances (dump 1403EA7B4 / 1403EA9D4: IsGaionInstanceMap 1404DB140, not maps 69..72)
static void EventMapCountdownSend(BYTE btType, bool bAllEvents)
{
	PMSG_SET_DEVILSQUARE pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
	pMsg.Type = btType;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected != PLAYER_PLAYING || gObj[n].Type != OBJ_USER)
		{
			continue;
		}

		int iMap = gObj[n].MapNumber;

		if ((iMap >= 11 && iMap <= 23) || iMap == 53 || (iMap >= 82 && iMap <= 90))
		{
			continue;
		}

		if (bAllEvents == true && ((iMap >= 45 && iMap <= 49) || iMap == 98 || iMap == 99 || IsGaionInstanceMap(iMap) == true))
		{
			continue;
		}

		IOCP.DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

// dump 1403EA560: the notice / countdown of an event of the group, to the users of this server
void CEventMapPoint::DGAnsEventMapNotice(SDHP_EVENTMAP_NOTICE * lpMsg)
{
	switch (lpMsg->btType)
	{
		case EVENTMAP_STATE_CHAOSCASTLE:
			if (lpMsg->btAction == 0xFF)	// the event began: closed
			{
				this->m_bChaosCastleOpen = false;
			}
			else if (lpMsg->btAction == 2)
			{
				EventMapCountdownSend(10, false);
			}
			else
			{
				this->m_bChaosCastleOpen = true;

				for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
				{
					if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && DG_MAP_RANGE(gObj[n].MapNumber) == FALSE)
					{
						EventMapNoticeSend(n, lpMsg);
					}
				}
			}
			break;

		case EVENTMAP_STATE_BLOODCASTLE:
			if (lpMsg->btAction == 1)
			{
				EventMapCountdownSend(3, true);
			}
			else if (lpMsg->btAction == 0)
			{
				for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
				{
					if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && DG_MAP_RANGE(gObj[n].MapNumber) == FALSE)
					{
						EventMapNoticeSend(n, lpMsg);
					}
				}
			}
			break;

		case EVENTMAP_STATE_DEVILSQUARE:
			if (lpMsg->btAction == 0xFF)
			{
				for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
				{
					int iMap = gObj[n].MapNumber;

					if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && !((iMap >= 11 && iMap <= 23) || iMap == 53 || (iMap >= 82 && iMap <= 90)))
					{
						EventMapNoticeSend(n, lpMsg);
					}
				}
			}
			else
			{
				EventMapCountdownSend(lpMsg->btAction, true);
			}
			break;

		case EVENTMAP_STATE_ILLUSIONTEMPLE:
			if (lpMsg->btAction == 1)
			{
				PMSG_SET_DEVILSQUARE pMsg;

				PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
				pMsg.Type = 14;

				for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
				{
					if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && gObj[n].MapNumber == MAP_INDEX_LORENMARKET)
					{
						IOCP.DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
					}
				}
			}
			else if (lpMsg->btAction == 0)
			{
				for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
				{
					if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER)
					{
						EventMapNoticeSend(n, lpMsg);
					}
				}
			}
			break;
	}
}
