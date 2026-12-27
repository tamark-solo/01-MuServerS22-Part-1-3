//////////////////////////////////////////////////////////////////////
// ImperialGuardian.cpp
#include "StdAfx.h"
#include "ImperialGuardian.h"
#include "EventMapPoint.h"
#include "InstanceSystem.h"
#include "TLog.h"
#include "user.h"
#include "GameMain.h"
#include "prodef.h"
#include "winutil.h"
#include "BuffEffectSlot.h"
#include "MonsterStatCalc.h"
#include "gObjMonster.h"
#include "MapClass.h"
#include "DSProtocol.h"
#include "configread.h"
#include "PathSystem.h"
#include "CashShop.h"
#include "BagManager.h"
#include "GremoryCase.h"
#include "SeasonPass.h"
#include "EventSchedule.h"
#include "Gate.h"
#include "BloodCastle.h"

CImperialGuardian g_ImperialGuardian;

#pragma pack (1)
struct PMSG_IMPERIAL_GUARDIAN_INFO	// C1 3A:00, 12 bytes (dump 1404D9AE0)
{
	PBMSG_HEAD2 h;
	int iWeekElement;	// 4
	int iEventLevelCount;	// 8
};
#pragma pack ()

// the base maps 69..72 and the instances of the types 3..6 (S22 maps 7000..10999)
BOOL IsImperialGuardianMap(int iMapNumber)
{
	if (iMapNumber >= MAP_INDEX_IMPERIAL1 && iMapNumber <= MAP_INDEX_IMPERIAL4)
	{
		return TRUE;
	}

	if (IS_INSTANCE_MAP(iMapNumber) == false)
	{
		return FALSE;
	}

	int iContentsType = GetInstanceContentsType(iMapNumber);

	return (iContentsType >= EN_INSTANCE_CONTENTS_TYPE_GAION_1 && iContentsType <= EN_INSTANCE_CONTENTS_TYPE_GAION_4) ? TRUE : FALSE;
}

// ---------------------------------------------------------------- CImperialGuardianInfo

void CImperialGuardianInfo::Clear()
{
	this->m_iInstanceIndex = -1;

	for (int i = 0; i < IG_MAX_ZONE; i++)
	{
		this->ClearZone(i);
	}
}

void CImperialGuardianInfo::ClearZone(int iZone)
{
	if (iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		g_Log.MsgBox("[IMPERIALGUARDIAN] invalid zone index (%d)", iZone);
		return;
	}

	IG_ZONE_INFO & Zone = this->m_Zone[iZone];

	Zone.iState = IG_STATE_READY;
	Zone.iMapNumber = -1;
	Zone.bGoTimeAttack = false;
	Zone.bGoLooting = false;
	Zone.bGoWaitPlayer = false;
	Zone.bAblePortal = false;
	Zone.bStartRegenMonster = false;
	Zone.sDayOfWeek = -1;
	Zone.iEventLevel = 0;
	Zone.iUserIndex = -1;
	Zone.iRemainWaitPlayerTime = 1000 * g_ImperialGuardian.GetDefaultWaitPlayerTime();
	Zone.iRemainLootTime = 1000 * g_ImperialGuardian.GetDefaultLootTime();
	Zone.iRemainTimeAttack = 1000 * g_ImperialGuardian.GetDefaultTimeAttackTime();
	Zone.i64WaitPlayerTick = 0;
	Zone.i64LootTick = 0;
	Zone.i64TimeAttackTick = 0;

	for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
	{
		Zone.Monster[i].bUsed = false;
		Zone.Monster[i].iIndex = -1;
		Zone.Monster[i].bLive = false;
		Zone.Monster[i].bAttackAble = true;
	}

	Zone.vtOpenedGate.clear();
}

// ---------------------------------------------------------------- CImperialGuardian

CImperialGuardian::CImperialGuardian()
{
	this->m_bLoadScript = false;
	this->m_bEnableEvent = false;
	this->m_nCheatMode = 0;
	this->m_nDayOfWeeksForCheat = -1;
	this->m_iWeather = 0;
	this->m_iWeatherDay = -1;
	this->m_dwDefaultLootTime = 20;
	this->m_dwDefaultWaitPlayerTime = 10;
	this->m_dwDefaultTimeAttackTime = 600;
	this->m_nMixNeedZen = 1000000;

	// dump 1404D5AE2: ReqLevel 1000 and element 1 by default; AdditionalRewardBagID is 0 there (never set), -1 (off) here
	for (int i = 0; i <= IG_MAX_EVENT_LEVEL; i++)
	{
		this->m_iEventReqLevel[i] = 1000;
		this->m_iAdditionalRewardBag[i] = -1;
	}

	for (int i = 0; i <= IG_MAX_WEEK; i++)
	{
		this->m_iWeekElement[i] = 1;
	}

	this->m_iCurrentWeekOfYear = 1;

	InitializeCriticalSection(&this->m_criUserIndex);
}

CImperialGuardian::~CImperialGuardian()
{
	DeleteCriticalSection(&this->m_criUserIndex);
}

CImperialGuardianInfo * CImperialGuardian::GetInfo(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].m_PlayerData == NULL)
	{
		return NULL;
	}

	return gObj[aIndex].m_PlayerData->m_lpImperialGuardian;
}

// dump CImperialGuardian::LoadScript 1404D5B80: Events\\ImperialGuardian\\ImperialGuardian.xml (+ _Monster_Spawn.xml, _Reward_Info.xml)
// S22 format:
//	<ImperialGuardian Enable LootTime CompleteSecromiconMixReqMoney>
//		<Time StandBy RoundDuration />
//		<EventEntry><Event Level ReqLevel AdditionalRewardBagID /></EventEntry>	Level 1..50, ReqLevel = level + master level or MAX
//		<ElementInfo><Week Number Element /></ElementInfo>	Number 1..52, Element 1..5 or -1 (drawn at load)
// The tables are not reset before a reload (as the dump): a level / week removed from the file keeps its old value.
void CImperialGuardian::LoadScript(LPSTR szFileName)
{
	this->m_bLoadScript = false;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("File load error: %s (%s)", szFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("ImperialGuardian");

	// dump 1404D5C16: Enable only on a server type with the event in the event table (else off)
	if (g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_IF) == false)
	{
		this->m_bEnableEvent = false;
	}
	else
	{
		this->m_bEnableEvent = main.attribute("Enable").as_bool(true);
	}

	this->m_dwDefaultLootTime = main.attribute("LootTime").as_int(20);	// dump 1404D5C5A
	this->m_nMixNeedZen = main.attribute("CompleteSecromiconMixReqMoney").as_int(1000000);	// dump 1404D5C80
	this->m_dwDefaultWaitPlayerTime = main.child("Time").attribute("StandBy").as_int(10);	// dump 1404D5CBC
	this->m_dwDefaultTimeAttackTime = main.child("Time").attribute("RoundDuration").as_int(600);	// dump 1404D5CE2

	// dump 1404D5D08: EventEntry, a Level out of 1..50 is skipped
	for (pugi::xml_node event = main.child("EventEntry").child("Event"); event; event = event.next_sibling())
	{
		int iLevel = event.attribute("Level").as_int(1);

		if (iLevel < 1 || iLevel > IG_MAX_EVENT_LEVEL)
		{
			continue;
		}

		// dump 1404D5DA4: "MAX" = MaxNormalLevel + MaxMasterLevel of Common.ini
		if (strcmp(event.attribute("ReqLevel").as_string(""), "MAX") == 0)
		{
			this->m_iEventReqLevel[iLevel] = g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel;
		}
		else
		{
			this->m_iEventReqLevel[iLevel] = event.attribute("ReqLevel").as_int(1000);
		}

		this->m_iAdditionalRewardBag[iLevel] = event.attribute("AdditionalRewardBagID").as_int(-1);	// dump 1404D5E08
	}

	// dump 1404D5E5C: ElementInfo, a Number out of 1..52 is skipped; -1 is drawn once here (1..5), out of 1..5 -> 1 (fire)
	for (pugi::xml_node week = main.child("ElementInfo").child("Week"); week; week = week.next_sibling())
	{
		int iWeek = week.attribute("Number").as_int(1);

		if (iWeek < 1 || iWeek > IG_MAX_WEEK)
		{
			continue;
		}

		int iElement = week.attribute("Element").as_int(0);

		if (iElement < 0)
		{
			iElement = 1 + rand() % 5;	// dump 1404D5F02: random 1..5
		}

		if (iElement < 1 || iElement > 5)
		{
			iElement = 1;
		}

		this->m_iWeekElement[iWeek] = iElement;
	}

	this->LoadMonsterScript(g_ConfigRead.GetPath("\\Events\\ImperialGuardian\\ImperialGuardian_Monster_Spawn.xml"));	// dump 1404D5F59
	this->LoadRewardScript(g_ConfigRead.GetPath("\\Events\\ImperialGuardian\\ImperialGuardian_Reward_Info.xml"));	// dump 1404D5F73

	this->m_bLoadScript = true;
}

// dump CImperialGuardian::LoadMonsterScript 1404D5FB0: <ImperialGuardian><Map Day Description><Spawn Index StartX StartY Dir Zone />
// Day 0..6 is the monster table of the day drawn at the entrance; the map of the spawn is the instance of the zone.
void CImperialGuardian::LoadMonsterScript(LPSTR szFileName)
{
	this->m_vtMonsterPosInfo.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("File load error: %s (%s)", szFileName, res.description());
		return;
	}

	for (pugi::xml_node map = file.child("ImperialGuardian").child("Map"); map; map = map.next_sibling())
	{
		WORD wMap = map.attribute("Number").as_int(0);	// dump 1404D6090: still read, not in the S22 file (0) and not used by RegenMonster
		BYTE btDay = map.attribute("Day").as_int(0);

		for (pugi::xml_node spawn = map.child("Spawn"); spawn; spawn = spawn.next_sibling())
		{
			_stIFMonsterPos Pos;

			Pos.m_Type = spawn.attribute("Index").as_int(0);
			Pos.m_Dis = spawn.attribute("Distance").as_int(0);
			Pos.m_X = spawn.attribute("StartX").as_int(0);
			Pos.m_Y = spawn.attribute("StartY").as_int(0);
			Pos.m_Dir = spawn.attribute("Dir").as_int(0);
			Pos.m_Zone = spawn.attribute("Zone").as_int(0);
			Pos.m_MapNumber = wMap;
			Pos.m_Day = btDay;

			this->m_vtMonsterPosInfo.push_back(Pos);
		}
	}
}

// dump CImperialGuardian::LoadRewardScript 1404D62B0: <ImperialGuardian><Reward EventLevel ItemBagID /> (event bag of the clear)
void CImperialGuardian::LoadRewardScript(LPSTR szFileName)
{
	this->m_mapRewardBag.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("File load error: %s (%s)", szFileName, res.description());
		return;
	}

	for (pugi::xml_node reward = file.child("ImperialGuardian").child("Reward"); reward; reward = reward.next_sibling())
	{
		// dump 1404D63D7: map insert, the first line of an event level wins
		this->m_mapRewardBag.insert(std::pair<int, int>(reward.attribute("EventLevel").as_int(0), reward.attribute("ItemBagID").as_int(0)));
	}
}

void CImperialGuardian::ImperialGuardianProcessInit()
{
	if (g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_IF) == false)
	{
		this->m_bEnableEvent = false;
	}
}

// the zones of every player in the event, instance server only
void CImperialGuardian::Run()
{
	if (g_ConfigRead.server.GetServerType() != SERVER_INSTANCE || this->m_bEnableEvent == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected != PLAYER_PLAYING || gObj[n].Type != OBJ_USER)
		{
			continue;
		}

		CImperialGuardianInfo * lpInfo = this->GetInfo(n);

		if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1)
		{
			continue;
		}

		for (int i = 0; i < IG_MAX_ZONE; i++)
		{
			switch (lpInfo->m_Zone[i].iState)
			{
				case IG_STATE_READY:		this->ProcReady(n, i);				break;
				case IG_STATE_TIMEATTACK:	this->ProcBeginTimeAttack(n, i);	break;
				case IG_STATE_WAITPLAYER:	this->ProcBeginWaitPlayer(n, i);	break;
				case IG_STATE_LOOTTIME:		this->ProcBeginLootTime(n, i);		break;
				case IG_STATE_WARPNEXTZONE:	this->ProcAllWarpNextZone(n, i);	break;
				case IG_STATE_MISSIONFAIL:	this->ProcMissionFail(n, i);		break;
				case IG_STATE_ALLKICK:		this->ProcAllKick(n, i);			break;
				case IG_STATE_MISSIONCLEAR:	this->ProcMissionClear(n, i);		break;
			}

			this->ProcCheckDungeon(n, i);
		}
	}

	this->KickInvalidUser();
}

bool CImperialGuardian::SetZoneState(int aIndex, int iZone, int iState)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		return false;
	}

	lpInfo->m_Zone[iZone].iState = iState;
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404DA800: zone of the owner's guardian data (PlayerData +0x14918, zone stride 0x2B0),
// "error : %s %d" and NULL without data. The dump does not check the zone number; the range check is kept here
IG_ZONE_INFO * CImperialGuardian::GetZoneInfo(int iOwner, int iZone)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(iOwner);

	if (lpInfo == NULL || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return NULL;
	}

	return &lpInfo->m_Zone[iZone];
}

// S22 IGC.GameServer_R_dump.exe sub_1404D6600 (GetZoneInfo inlined)
// a zone in READY with a player is a left over: out
void CImperialGuardian::ProcReady(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone != NULL && ObjectMaxRange(lpZone->iUserIndex) == true)
	{
		this->SetZoneState(aIndex, iZone, IG_STATE_ALLKICK);
	}
}

void CImperialGuardian::ProcBeginTimeAttack(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL)
	{
		return;
	}

	if (lpZone->bGoTimeAttack == false)
	{
		lpZone->i64TimeAttackTick = GetTickCount64();
		lpZone->bGoTimeAttack = true;
		this->SetAttackAbleState(aIndex, iZone, 525);
		this->SetAttackAbleState(aIndex, iZone, 528);
		this->RegenMonster(aIndex, iZone, lpZone->sDayOfWeek, lpZone->iEventLevel, false);
		this->GCNotifyRemainTickCount(aIndex, iZone, 2);
		g_Log.Add("[IMPERIALGUARDIAN] BEGIN TIMEATTACK -> [USER]:%d [ZONE]:%d", aIndex, iZone + 1);
		g_Log.Add("[IMPERIALGUARDIAN] OBJECT COUNT -> [USER]:%d [ZONE]:%d [COUNT]:%d", aIndex, iZone + 1, this->GetMonsterCount(aIndex, iZone));
		return;
	}

	ULONGLONG i64Elapsed = GetTickCount64() - lpZone->i64TimeAttackTick;

	if (i64Elapsed >= 1000)
	{
		lpZone->iRemainTimeAttack = (lpZone->iRemainTimeAttack > (int)i64Elapsed) ? lpZone->iRemainTimeAttack - (int)i64Elapsed : 0;
		lpZone->i64TimeAttackTick = GetTickCount64();
		this->GCNotifyRemainTickCount(aIndex, iZone, 2);
	}

	if (this->GetLiveMonsterCount(aIndex, iZone) < 1)
	{
		lpZone->iRemainTimeAttack = 0;
	}

	if (lpZone->iRemainTimeAttack != 0)
	{
		return;
	}

	lpZone->bGoTimeAttack = false;

	if (this->GetLiveMonsterCount(aIndex, iZone) < 1)
	{
		this->SetZoneState(aIndex, iZone, this->IsLastZone(aIndex, iZone) == true ? IG_STATE_MISSIONCLEAR : IG_STATE_LOOTTIME);
		lpZone->bAblePortal = true;
	}
	else
	{
		this->DeleteMonster(aIndex, iZone);
		this->SetZoneState(aIndex, iZone, IG_STATE_MISSIONFAIL);
	}

	g_Log.Add("[IMPERIALGUARDIAN] END TIMEATTACK -> [USER]:%d [ZONE]:%d", aIndex, iZone + 1);
}

void CImperialGuardian::ProcBeginWaitPlayer(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL)
	{
		return;
	}

	if (lpZone->bGoWaitPlayer == false)
	{
		lpZone->i64WaitPlayerTick = GetTickCount64();
		lpZone->bGoWaitPlayer = true;
		g_Log.Add("[IMPERIALGUARDIAN] BEGIN WAITPLAYER -> [USER]:%d [ZONE]:%d", aIndex, iZone + 1);
		this->GCNotifyRemainTickCount(aIndex, iZone, 1);
		return;
	}

	ULONGLONG i64Elapsed = GetTickCount64() - lpZone->i64WaitPlayerTick;

	if (i64Elapsed >= 1000)
	{
		lpZone->iRemainWaitPlayerTime = (lpZone->iRemainWaitPlayerTime > (int)i64Elapsed) ? lpZone->iRemainWaitPlayerTime - (int)i64Elapsed : 0;
		lpZone->i64WaitPlayerTick = GetTickCount64();
		this->GCNotifyRemainTickCount(aIndex, iZone, 1);
	}

	if (lpZone->iRemainWaitPlayerTime == 0)
	{
		this->SetZoneState(aIndex, iZone, IG_STATE_TIMEATTACK);
	}
}

void CImperialGuardian::ProcBeginLootTime(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL)
	{
		return;
	}

	if (lpZone->bGoLooting == false)
	{
		lpZone->i64LootTick = GetTickCount64();
		lpZone->bGoLooting = true;
		this->GCNotifyRemainTickCount(aIndex, iZone, 0);
		g_Log.Add("[IMPERIALGUARDIAN] BEGIN LOOTTIME -> [USER]:%d [ZONE]:%d", aIndex, iZone + 1);
		this->GCNotifyRemainTickCount(aIndex, iZone, 0);

		// S22 IGC.GameServer_R_dump.exe sub_1404DAB90 (1404D6B2A / 1404D6B6A): the portal to the next zone is open; notices 343 / 344
		// go to the user of the zone (+0x24) while he is connected
		if (this->IsLastZone(aIndex, iZone) == false)
		{
			int iUser = lpZone->iUserIndex;

			if (ObjectMaxRange(iUser) == true && gObj[iUser].Connected > PLAYER_EMPTY)
			{
				LPOBJ lpUser = &gObj[iUser];

				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpUser->m_iLangID, 343), iUser, 0);
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpUser->m_iLangID, 344), iUser, 0);
			}
		}

		return;
	}

	ULONGLONG i64Elapsed = GetTickCount64() - lpZone->i64LootTick;

	if (i64Elapsed >= 1000)
	{
		lpZone->iRemainLootTime = (lpZone->iRemainLootTime > (int)i64Elapsed) ? lpZone->iRemainLootTime - (int)i64Elapsed : 0;
		lpZone->i64LootTick = GetTickCount64();
		this->GCNotifyRemainTickCount(aIndex, iZone, 0);
	}

	if (lpZone->iRemainLootTime == 0)
	{
		lpZone->bGoLooting = false;
		g_Log.Add("[IMPERIALGUARDIAN] END LOOTTIME -> [USER]:%d [ZONE]:%d", aIndex, iZone + 1);
		this->DeleteMonster(aIndex, iZone);
		this->SetZoneState(aIndex, iZone, this->IsLastZone(aIndex, iZone) == true ? IG_STATE_ALLKICK : IG_STATE_MISSIONFAIL);
	}
}

void CImperialGuardian::ProcAllWarpNextZone(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL)
	{
		return;
	}

	int iUser = lpZone->iUserIndex;

	if (iZone + 1 >= IG_MAX_ZONE || (ObjectMaxRange(iUser) == true && gObj[iUser].Connected > PLAYER_EMPTY))
	{
		gObjMoveGate(iUser, IG_ENTRANCE_GATE);

		if (ObjectMaxRange(iUser) == true)
		{
			g_EventMapPoint.ResetPoint(&gObj[iUser]);	// dump 1404D6D00
		}
	}
}

void CImperialGuardian::ProcMissionFail(int aIndex, int iZone)
{
	if (this->GetInfo(aIndex) == NULL || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		return;
	}

	this->GCMissionFail(aIndex, iZone);
	g_Log.Add("[IMPERIALGUARDIAN] MISSION FAIL -> [USER]:%d [ZONE]:%d", aIndex, iZone + 1);
	this->SetZoneState(aIndex, iZone, IG_STATE_ALLKICK);
}

// the player back to the entrance (leaving the map frees the instance), the zone is cleared
void CImperialGuardian::ProcAllKick(int aIndex, int iZone)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		return;
	}

	int iUser = lpInfo->m_Zone[iZone].iUserIndex;

	if (ObjectMaxRange(iUser) == true && gObj[iUser].Connected > PLAYER_EMPTY)
	{
		gObjMoveGate(iUser, IG_ENTRANCE_GATE);
		g_EventMapPoint.ResetPoint(&gObj[iUser]);	// dump 1404D6DC0
		g_Log.Add("[IMPERIALGUARDIAN] Leave Player Zone -> [USER]:%d [ZONE]:%d [AccountID]:%s [Name]:%s", aIndex, iZone + 1, gObj[iUser].AccountID, gObj[iUser].Name);
	}

	g_Log.Add("[IMPERIALGUARDIAN] ALL KICK USER -> [USER]:%d [ZONE]:%d", aIndex, iZone + 1);
	lpInfo->ClearZone(iZone);
}

void CImperialGuardian::ProcMissionClear(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL)
	{
		return;
	}

	this->GCNotifyAllZoneClear(aIndex, iZone);
	g_Log.Add("[IMPERIALGUARDIAN] SUCCESS MISSION CLEAR -> [USER]:%d [ZONE]:%d", aIndex, iZone + 1);

	int iUser = lpZone->iUserIndex;

	if (ObjectMaxRange(iUser) == true && gObj[iUser].Connected > PLAYER_EMPTY && IMPERIAL_MAP_RANGE(gObj[iUser].MapNumber) == TRUE)
	{
		g_Log.Add("[IMPERIALGUARDIAN] MISSION CLEAR USER -> [AccountID]:%s [Name]:%s [Class]:%d", gObj[iUser].AccountID, gObj[iUser].Name, gObj[iUser].m_PlayerData->DbClass);
		g_SeasonPassMng.MissionProgress(iUser, SEASONPASS_MISSION_IMPERIAL_GUARDIAN, 1);
	}

	this->SetZoneState(aIndex, iZone, IG_STATE_LOOTTIME);
}

// a new day draws the weather; the gates open when every monster of the time attack is dead
void CImperialGuardian::ProcCheckDungeon(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL)
	{
		return;
	}

	SYSTEMTIME st;
	GetLocalTime(&st);

	if (this->m_iWeatherDay != st.wDay)
	{
		this->m_iWeatherDay = st.wDay;
		this->m_iWeather = rand() % 4;
	}

	this->CheckLiveMonster(aIndex, iZone);

	if (lpZone->iState == IG_STATE_TIMEATTACK && lpZone->bStartRegenMonster == true && this->GetLiveMonsterCount(aIndex, iZone) < 1)
	{
		this->SetAttackAbleState(aIndex, iZone, 524);
		this->SetAttackAbleState(aIndex, iZone, 526);
		this->SetAttackAbleState(aIndex, iZone, 527);
	}
}

// players on the event maps without an instance go back to the entrance
void CImperialGuardian::KickInvalidUser()
{
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || IMPERIAL_MAP_RANGE(lpObj->MapNumber) == FALSE ||
			lpObj->Teleport != 0 || lpObj->RegenOk != 0 || lpObj->m_State != 2 || lpObj->Live == FALSE)
		{
			continue;
		}

		CImperialGuardianInfo * lpInfo = this->GetInfo(n);

		if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1)
		{
			gObjMoveGate(n, IG_ENTRANCE_GATE);
			g_EventMapPoint.ResetPoint(lpObj);	// dump KickInvalidUser
			g_Log.Add("[IMPERIALGUARDIAN][ Invalid User ] [%s][%s]", lpObj->AccountID, lpObj->Name);
		}
	}
}

int CImperialGuardian::GetCurrentZoneIndex(int aIndex)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1)
	{
		return -1;
	}

	for (int i = 0; i < IG_MAX_ZONE; i++)
	{
		if (lpInfo->m_Zone[i].iUserIndex == aIndex)
		{
			return i;
		}
	}

	return -1;
}

// the last zone is the 3rd, the 4th on Sunday
bool CImperialGuardian::IsLastZone(int aIndex, int iZone)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1 || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		return false;
	}

	return (lpInfo->m_Zone[iZone].sDayOfWeek != 0) ? (iZone == 2) : (iZone == 3);
}

void CImperialGuardian::RegenMonster(int aIndex, int iZone, int iDayOfWeek, int iEventLevel, bool bOnlyCreateGate)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[IMPERIALGUARDIAN][RegenMonsterFunc] Invalid user info => %d", aIndex);
		return;
	}

	if (lpInfo->m_iInstanceIndex == -1)
	{
		g_Log.Add("[IMPERIALGUARDIAN][RegenMonsterFunc] Invalid instance index => %d", -1);
		return;
	}

	if (iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		g_Log.Add("[IMPERIALGUARDIAN][RegenMonsterFunc] Invalid zone index => %d", iZone + 1);
		return;
	}

	if (iDayOfWeek < 0 || iDayOfWeek > 6)
	{
		g_Log.Add("[IMPERIALGUARDIAN][RegenMonsterFunc] Invalid MonsterRegenTable Index => %d", iDayOfWeek);
		return;
	}

	IG_ZONE_INFO & Zone = lpInfo->m_Zone[iZone];

	for (std::vector<_stIFMonsterPos>::iterator It = this->m_vtMonsterPosInfo.begin(); It != this->m_vtMonsterPosInfo.end(); It++)
	{
		if (It->m_Zone != iZone || It->m_Day != iDayOfWeek)
		{
			continue;
		}

		bool bGate = It->m_Type >= 524 && It->m_Type <= 528;

		if (bGate != bOnlyCreateGate)
		{
			continue;
		}

		int iSlot = -1;

		for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
		{
			if (Zone.Monster[i].bUsed == false)
			{
				iSlot = i;
				break;
			}
		}

		if (iSlot == -1)
		{
			g_Log.Add("[IMPERIALGUARDIAN][RegenMonsterFunc] Max MonsterInfoIndex Overflow");
			return;
		}

		int iIndex = gObjAddMonster(Zone.iMapNumber);

		if (iIndex < 0)
		{
			g_Log.Add("[IMPERIALGUARDIAN][RegenMonsterFunc] gObjAddMonster fail (ErrorCode: %d, MonsterClass: %d)", iIndex, It->m_Type);
			return;
		}

		if (this->SetPosMonster(iIndex, *It, Zone.iMapNumber) == false || this->SetMonster(iIndex, It->m_Type, iEventLevel) == false)
		{
			gObjDel(iIndex);
			g_Log.Add("error : %s %d", __FILE__, __LINE__);
			return;
		}

		LPOBJ lpMonster = &gObj[iIndex];
		lpMonster->m_nIGOwner = aIndex;
		lpMonster->m_nZoneIndex = iZone;

		Zone.Monster[iSlot].bUsed = true;
		Zone.Monster[iSlot].iIndex = iIndex;

		if (It->m_Type < 523 || It->m_Type > 528)	// the monsters of the time attack
		{
			Zone.Monster[iSlot].bLive = true;
			Zone.Monster[iSlot].bAttackAble = true;
			Zone.bStartRegenMonster = true;

			g_Log.Add("[IMPERIALGUARDIAN] AddMonster => %s, MapNumber => %d, Owner => %d, Zone => %d, PosX => %d, PosY => %d, Connected => %d, STATE => %d",
				lpMonster->Name, lpMonster->MapNumber, aIndex, iZone, lpMonster->X, lpMonster->Y, lpMonster->Connected, lpMonster->m_State);
		}
		else	// trap 523, gates 524..528 (526 is the statue)
		{
			Zone.Monster[iSlot].bLive = false;
			Zone.Monster[iSlot].bAttackAble = false;

			if (bGate == true && It->m_Type != 526)
			{
				g_Log.Add("[IMPERIALGUARDIAN] AddGate => %s, MapNumber => %d, Owner => %d, Zone => %d, PosX => %d, PosY => %d",
					lpMonster->Name, lpMonster->MapNumber, aIndex, iZone, lpMonster->X, lpMonster->Y);
			}
		}

		g_InstanceSystemMgr->AddInstanceMonster(lpInfo->m_iInstanceIndex, iIndex);

		if (bGate == true && It->m_Type != 526)
		{
			this->SetGateBlockState(Zone.iMapNumber, It->m_X, It->m_Y, true, It->m_Dir);
		}
	}
}

void CImperialGuardian::DeleteMonster(int aIndex, int iZone)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1 || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		return;
	}

	int iCount = 0;

	for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
	{
		IG_ZONE_MONSTER & Monster = lpInfo->m_Zone[iZone].Monster[i];

		if (Monster.bUsed == true && ObjectMaxRange(Monster.iIndex) == true && gObjDel(Monster.iIndex) != FALSE)
		{
			iCount++;
			gObj[Monster.iIndex].m_nIGOwner = -1;
			gObj[Monster.iIndex].m_nZoneIndex = -1;
		}
	}

	g_Log.Add("[IMPERIALGUARDIAN] DELETE ALL MONSTER -> [USER]:%d [ZONE]:%d [COUNT]:%d", aIndex, iZone + 1, iCount);
}

bool CImperialGuardian::SetPosMonster(int iIndex, const _stIFMonsterPos & Pos, int iMapNumber)
{
	if (ObjectMaxRange(iIndex) == false)
	{
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return false;
	}

	LPOBJ lpObj = &gObj[iIndex];

	lpObj->m_PosNum = -1;
	lpObj->X = Pos.m_X;
	lpObj->Y = Pos.m_Y;
	lpObj->MapNumber = iMapNumber;
	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->MTX = lpObj->X;
	lpObj->MTY = lpObj->Y;
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;
	lpObj->Dir = Pos.m_Dir;
	lpObj->StartX = lpObj->X;
	lpObj->StartY = lpObj->Y;

	return true;
}

// stats of the event level and the element of the week (MonsterStatCalc)
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14042B660/sub_140662A70/sub_140670B20/sub_140683D70: shared QWORD object-clock producer; native DWORD duration arithmetic is sign-extended only at its QWORD store.
bool CImperialGuardian::SetMonster(int iIndex, int iMonsterClass, int iEventLevel)
{
	if (ObjectMaxRange(iIndex) == false)
	{
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return false;
	}

	LPOBJ lpObj = &gObj[iIndex];

	lpObj->ConnectCheckTime = GetTickCount64();
	lpObj->TargetNumber = -1;
	lpObj->m_RecallMon = -1;
	lpObj->Connected = PLAYER_PLAYING;
	lpObj->Live = TRUE;
	lpObj->m_State = 1;
	lpObj->DieRegen = FALSE;
	lpObj->Type = OBJ_MONSTER;
	lpObj->Class = iMonsterClass;
	lpObj->LastAttackerID = -1;

	if (g_MonsterStatCalc.ConvertMonsterStat(lpObj, iEventLevel, this->GetWeekElement()) == FALSE)
	{
		g_Log.Add("[IMPERIALGUARDIAN][SetMonster] ConvertMonsterStat fail (MonsterClass: %d, EventLevel: %d)", iMonsterClass, iEventLevel);
		return false;
	}

	lpObj->pInventoryCount[0] = 0;

	if (lpObj->m_AttackType)
	{
		gObjMonsterMagicAdd(lpObj, lpObj->m_AttackType, 1);
	}

	gObjMonsterHitDamageInit(lpObj);
	gObjSetInventory1Pointer(lpObj);
	CreateFrustrum(lpObj->X, lpObj->Y, iIndex);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->X, lpObj->Y);
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;

	return true;
}

int CImperialGuardian::GetGateNumber(int iZone, int iDayOfWeek)
{
	switch (iZone)
	{
		case 0:
			switch (iDayOfWeek)
			{
				case 0: return 322;
				case 1: case 4: return 307;
				case 2: case 5: return 312;
				case 3: case 6: return 317;
			}
			return -1;
		case 1:
			switch (iDayOfWeek)
			{
				case 0: return 324;
				case 1: case 4: return 309;
				case 2: case 5: return 314;
				case 3: case 6: return 319;
			}
			return -1;
		case 2:
			switch (iDayOfWeek)
			{
				case 0: return 326;
				case 1: case 4: return 311;
				case 2: case 5: return 316;
				case 3: case 6: return 321;
			}
			return -1;
		case 3:
			return (iDayOfWeek == 0) ? 328 : -1;
	}

	g_Log.Add("[IMPERIALGUARDIAN][GetGateNumberFunc] Invalid zoneIndex : %d", iZone + 1);
	return -1;
}

int CImperialGuardian::GetMapNumber(int iDayOfWeek)
{
	switch (iDayOfWeek)
	{
		case 0: return MAP_INDEX_IMPERIAL4;
		case 1: case 4: return MAP_INDEX_IMPERIAL1;
		case 2: case 5: return MAP_INDEX_IMPERIAL2;
		case 3: case 6: return MAP_INDEX_IMPERIAL3;
	}

	return 0;
}

int CImperialGuardian::GetLiveMonsterCount(int aIndex, int iZone)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1 || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		return 0;
	}

	int iCount = 0;

	for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
	{
		const IG_ZONE_MONSTER & Monster = lpInfo->m_Zone[iZone].Monster[i];

		if (Monster.bUsed == true && ObjectMaxRange(Monster.iIndex) == true && Monster.bLive == true)
		{
			iCount++;
		}
	}

	return iCount;
}

int CImperialGuardian::GetMonsterCount(int aIndex, int iZone)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1 || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		return 0;
	}

	int iCount = 0;

	for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
	{
		if (lpInfo->m_Zone[iZone].Monster[i].bUsed == true && ObjectMaxRange(lpInfo->m_Zone[iZone].Monster[i].iIndex) == true)
		{
			iCount++;
		}
	}

	return iCount;
}

// dead monsters leave the count; a monster stuck in another state goes back to normal
void CImperialGuardian::CheckLiveMonster(int aIndex, int iZone)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1 || iZone < 0 || iZone >= IG_MAX_ZONE)
	{
		return;
	}

	for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
	{
		IG_ZONE_MONSTER & Monster = lpInfo->m_Zone[iZone].Monster[i];

		if (Monster.bUsed == false || ObjectMaxRange(Monster.iIndex) == false)
		{
			continue;
		}

		LPOBJ lpMonster = &gObj[Monster.iIndex];

		if (Monster.bLive == true && (lpMonster->Live == FALSE || lpMonster->Connected != PLAYER_PLAYING))
		{
			Monster.bLive = false;
		}

		if (lpMonster->Live == TRUE && lpMonster->m_State != 1 && lpMonster->m_State != 2)
		{
			g_Log.Add("[IMPERIALGUARDIAN][RESTORE] [NAME]:%s [INDEX]:%d [TYPE]:%d [STATE]:%d", lpMonster->Name, Monster.iIndex, lpMonster->Class, lpMonster->m_State);
			lpMonster->m_State = 1;
		}
	}
}

bool CImperialGuardian::IsAttackAbleMonster(int iMonsterIndex)
{
	if (ObjectMaxRange(iMonsterIndex) == false)
	{
		return false;
	}

	CImperialGuardianInfo * lpInfo = this->GetInfo(gObj[iMonsterIndex].m_nIGOwner);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1)
	{
		return false;
	}

	for (int iZone = 0; iZone < IG_MAX_ZONE; iZone++)
	{
		for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
		{
			const IG_ZONE_MONSTER & Monster = lpInfo->m_Zone[iZone].Monster[i];

			if (Monster.bUsed == true && Monster.iIndex == iMonsterIndex)
			{
				return Monster.bAttackAble;
			}
		}
	}

	return false;
}

void CImperialGuardian::SetAttackAbleState(int aIndex, int iZone, int iMonsterClass)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1 || iZone < 0 || iZone >= IG_MAX_ZONE || this->GetMonsterCount(aIndex, iZone) <= 0)
	{
		return;
	}

	for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
	{
		IG_ZONE_MONSTER & Monster = lpInfo->m_Zone[iZone].Monster[i];

		if (Monster.bUsed == true && ObjectMaxRange(Monster.iIndex) == true && gObj[Monster.iIndex].Class == iMonsterClass)
		{
			Monster.bAttackAble = true;
		}
	}
}

// the monsters of the zone go for the target (30% if they already have another one)
void CImperialGuardian::SetTargetMoveAllMonster(int iOwner, int iZone, int iTargetIndex)
{
	CImperialGuardianInfo * lpInfo = this->GetInfo(iOwner);

	if (lpInfo == NULL || lpInfo->m_iInstanceIndex == -1 || iZone < 0 || iZone >= IG_MAX_ZONE || ObjectMaxRange(iTargetIndex) == false ||
		gObj[iTargetIndex].Connected < PLAYER_CONNECTED)
	{
		return;
	}

	for (int i = 0; i < IG_MAX_ZONE_MONSTER; i++)
	{
		IG_ZONE_MONSTER & Monster = lpInfo->m_Zone[iZone].Monster[i];

		if (Monster.bUsed == false || ObjectMaxRange(Monster.iIndex) == false || Monster.bLive == false)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[Monster.iIndex];

		if (lpObj->TargetNumber != -1 || lpObj->m_ActState.Emotion != 0)
		{
			if (lpObj->TargetNumber == iTargetIndex || rand() % 100 >= 30)
			{
				continue;
			}
		}

		lpObj->TargetNumber = iTargetIndex;
		lpObj->m_ActState.Emotion = 1;
		lpObj->m_ActState.EmotionCount = 50;
	}
}

void CImperialGuardian::DestroyGate(int iOwner, int iZone, int iGateIndex, int iAttacker)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(iOwner, iZone);

	if (lpZone == NULL || ObjectMaxRange(iGateIndex) == false || ObjectMaxRange(iAttacker) == false)
	{
		return;
	}

	this->SetGateBlockState(gObj[iGateIndex].MapNumber, gObj[iGateIndex].X, gObj[iGateIndex].Y, false, gObj[iGateIndex].Dir);
	this->GCSendCastleGateInfo(iGateIndex, iZone, iOwner);
	lpZone->vtOpenedGate.push_back(iGateIndex);

	g_Log.Add("[IMPERIALGUARDIAN] DestroyGate -> [USER]:%d [ZONE]:%d, [AccountID]:%s, [NAME]:%s, [GATE INDEX]:%d", iOwner, iZone + 1,
		gObj[iAttacker].AccountID, gObj[iAttacker].Name, iGateIndex);
}

void CImperialGuardian::GCSendDataToUser(int aIndex, LPBYTE lpMsg, int iSize)
{
	if (ObjectMaxRange(aIndex) == true && gObj[aIndex].Connected == PLAYER_PLAYING && gObj[aIndex].Type == OBJ_USER)
	{
		IOCP.DataSend(aIndex, lpMsg, iSize);
	}
}

void CImperialGuardian::GCNotifyRemainTickCount(int aIndex, int iZone, BYTE btMsgType)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL)
	{
		return;
	}

	PMSG_NOTIFY_ZONE_TIME pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_IMPERIAL_GUARDIAN, S2C_IMPERIAL_GUARDIAN_REMAIN_TICK, sizeof(pMsg));
	pMsg.m_btMsgType = btMsgType;
	pMsg.m_wZoneIndex = iZone;
	pMsg.m_dwRemainMonster = this->GetLiveMonsterCount(aIndex, iZone);
	pMsg.m_btDayOfWeek = (lpZone->sDayOfWeek == 0) ? 7 : (BYTE)lpZone->sDayOfWeek;

	switch (btMsgType)
	{
		case 0:	pMsg.m_dwRemainTime = lpZone->iRemainLootTime;			break;
		case 1:	pMsg.m_dwRemainTime = lpZone->iRemainWaitPlayerTime;	break;
		case 2:	pMsg.m_dwRemainTime = lpZone->iRemainTimeAttack;		break;
		default:
			g_Log.Add("[IMPERIALGUARDIAN][GCNotifyRemainTickCountFunc] Invalid MsgType : %d", btMsgType);
			return;
	}

	if (ObjectMaxRange(lpZone->iUserIndex) == true && IMPERIAL_MAP_RANGE(gObj[lpZone->iUserIndex].MapNumber) == TRUE)
	{
		this->GCSendDataToUser(lpZone->iUserIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

// reward bag of the event level to the Gremory Case, AdditionalRewardBagID and the clear result
void CImperialGuardian::GCNotifyAllZoneClear(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL || ObjectMaxRange(lpZone->iUserIndex) == false || IMPERIAL_MAP_RANGE(gObj[lpZone->iUserIndex].MapNumber) == FALSE)
	{
		return;
	}

	int iUser = lpZone->iUserIndex;

	PMSG_NOTIFY_ZONE_CLEAR pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_IMPERIAL_GUARDIAN, S2C_IMPERIAL_GUARDIAN_ZONE_CLEAR, sizeof(pMsg));
	pMsg.m_nType = 2;
	pMsg.m_nRewardExp = 0;

	this->GiveClearReward(iUser, lpZone->iEventLevel, pMsg.m_iRewardItem, pMsg.m_iRewardCount);
	g_Log.Add("[IMPERIALGUARDIAN] [ACCOUNTID]:%s, [NAME]:%s, [Reward Item] : %d/%d", gObj[iUser].AccountID, gObj[iUser].Name, pMsg.m_iRewardItem, pMsg.m_iRewardCount);

	this->GCSendDataToUser(iUser, (LPBYTE)&pMsg, pMsg.h.size);
	g_CashShop.AddCoin(&gObj[iUser], EVENT_IF);
}

void CImperialGuardian::GiveClearReward(int aIndex, int iEventLevel, int & iRewardItem, int & iRewardCount)
{
	iRewardItem = -1;
	iRewardCount = 0;

	std::map<int, int>::iterator it = this->m_mapRewardBag.find(iEventLevel);

	if (it == this->m_mapRewardBag.end())
	{
		return;
	}

	CItem Item;
	time_t Duration = 0;

	if (g_BagManager.GetItemFromBag(aIndex, BAG_EVENT, it->second, aIndex, true, Item, Duration) == 1)	// dump 1404D963A: Zen allowed, only an item goes on
	{
		_stGremoryCaseItem stItem;
		stItem.btStorageType = GC_STORAGE_CHARACTER;
		stItem.btRewardSource = GC_REWARD_IMPERIAL_GUARDIAN;
		stItem.wItemID = Item.m_Type;
		stItem.btItemLevel = Item.m_Level;
		stItem.btItemDurability = Item.m_Durability;
		stItem.btItemSkill = Item.m_Option1;
		stItem.btItemLuck = Item.m_Option2;
		stItem.btItemOption = Item.m_Option3;
		stItem.btItemExcOption = Item.m_NewOption;
		stItem.btItemSetOption = Item.m_SetOption;
		stItem.btItemMainAttribute = Item.m_BonusSocketOption;
		g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_IMPERIAL_GUARDIAN));

		// dump 1404D9648: the count is the durability of an overlap item (ItemList Overlap, dump 1406BD490), else 1
		iRewardItem = Item.m_Type;
		iRewardCount = (IsOverlapItem(Item.m_Type) > 0) ? (int)((Item.m_Durability > 0.0f) ? Item.m_Durability : 1.0f) : 1;
	}

	// dump 1404D9756: EventEntry AdditionalRewardBagID, only with a Reward_Info line for the level (as the dump), -1 off
	if (iEventLevel >= 1 && iEventLevel <= IG_MAX_EVENT_LEVEL && this->m_iAdditionalRewardBag[iEventLevel] != -1)
	{
		g_BagManager.SearchAndUseBag(aIndex, BAG_EVENT, this->m_iAdditionalRewardBag[iEventLevel], aIndex);
	}
}

void CImperialGuardian::GCMissionFail(int aIndex, int iZone)
{
	IG_ZONE_INFO * lpZone = this->GetZoneInfo(aIndex, iZone);

	if (lpZone == NULL || ObjectMaxRange(lpZone->iUserIndex) == false || IMPERIAL_MAP_RANGE(gObj[lpZone->iUserIndex].MapNumber) == FALSE)
	{
		return;
	}

	PMSG_NOTIFY_ZONE_CLEAR pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_IMPERIAL_GUARDIAN, S2C_IMPERIAL_GUARDIAN_ZONE_CLEAR, sizeof(pMsg));
	pMsg.m_nType = 0;
	pMsg.m_nRewardExp = 0;
	pMsg.m_iRewardItem = -1;
	pMsg.m_iRewardCount = 0;

	this->GCSendDataToUser(lpZone->iUserIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CImperialGuardian::SendTalkResult(int aIndex, BYTE btResult)
{
	PMSG_RESULT pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_IMPERIAL_GUARDIAN, S2C_IMPERIAL_GUARDIAN_TALK_RESULT, sizeof(pMsg));
	pMsg.result = btResult;
	this->GCSendDataToUser(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 3A:06: result (0 ok, 1 not ready, 2 no invitation, 4 used invitation, 5 entry limit, 6 level, 7 personal store, 0xFF error)
void CImperialGuardian::SendEnterResult(int aIndex, BYTE btResult, IG_ZONE_INFO * lpZone, int iZone)
{
	PMSG_ENTER_ZONE_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_IMPERIAL_GUARDIAN, S2C_IMPERIAL_GUARDIAN_ENTER_RESULT, sizeof(pMsg));
	pMsg.m_btResult = btResult;

	if (lpZone != NULL)
	{
		pMsg.m_btDayOfWeek = (lpZone->sDayOfWeek == 0) ? 7 : (BYTE)lpZone->sDayOfWeek;
		pMsg.m_btZoneIndex = iZone + 1;
		pMsg.m_btWeather = this->m_iWeather;
		pMsg.m_dwRemainTime = lpZone->iRemainTimeAttack + lpZone->iRemainLootTime + lpZone->iRemainWaitPlayerTime;
	}

	this->GCSendDataToUser(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// gate area of the instance map blocked / opened (attribute 0x10)
void CImperialGuardian::SetGateBlockState(int iMapNumber, int iX, int iY, bool bBlock, int iDir)
{
	if (iX < 0 || iX > 255 || iY < 0 || iY > 255 || MAX_MAP_RANGE(iMapNumber) == FALSE || MapC[iMapNumber].m_attrbuf == NULL)
	{
		return;
	}

	int iX1 = iX, iX2 = iX, iY1 = iY, iY2 = iY;

	switch (iDir)
	{
		case 1:	iX1 = iX - 2; iX2 = iX + 2; iY1 = iY;		iY2 = iY + 3;	break;
		case 3:	iX1 = iX - 3; iX2 = iX;		iY1 = iY - 2;	iY2 = iY + 2;	break;
		case 5:	iX1 = iX - 2; iX2 = iX + 2; iY1 = iY;		iY2 = iY - 3;	break;	// empty in the dump too (y goes down)
		case 7:	iX1 = iX;	  iX2 = iX + 3; iY1 = iY - 2;	iY2 = iY + 2;	break;
		default: return;
	}

	for (int i = iX1; i <= iX2; i++)
	{
		for (int j = iY1; j <= iY2; j++)
		{
			if ((i == iX && j == iY) || i < 0 || i > 255 || j < 0 || j > 255)
			{
				continue;
			}

			if (bBlock == true)
			{
				MapC[iMapNumber].m_attrbuf[j * 256 + i] |= 0x10;
			}
			else
			{
				MapC[iMapNumber].m_attrbuf[j * 256 + i] &= ~0x10;
			}
		}
	}
}

void CImperialGuardian::GCSendCastleGateInfo(int iGateIndex, int iZone, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(iGateIndex) == false)
	{
		return;
	}

	char cTEMP_BUF[256];
	PMSG_SETMAPATTR_COUNT * lpMsg = (PMSG_SETMAPATTR_COUNT *)(cTEMP_BUF);
	PMSG_SETMAPATTR * lpMsgBody = (PMSG_SETMAPATTR *)(cTEMP_BUF + sizeof(PMSG_SETMAPATTR_COUNT));

	memset(cTEMP_BUF, 0, sizeof(cTEMP_BUF));
	PHeadSetB((LPBYTE)lpMsg, 0x46, sizeof(PMSG_SETMAPATTR_COUNT) + sizeof(PMSG_SETMAPATTR) * 6);

	lpMsg->btType = 0;
	lpMsg->btMapAttr = 16;
	lpMsg->btCount = 1;

	bool bGateLive = gObj[iGateIndex].Live == TRUE;
	int iX = gObj[iGateIndex].X;
	int iY = gObj[iGateIndex].Y;

	switch (gObj[iGateIndex].Dir)
	{
		case 1:	lpMsgBody[0].btX = iX - 2; lpMsgBody[0].btY = iY;		lpMsgBody[1].btX = iX + 2; lpMsgBody[1].btY = iY + 3;	break;
		case 3:	lpMsgBody[0].btX = iX - 3; lpMsgBody[0].btY = iY - 2;	lpMsgBody[1].btX = iX;	   lpMsgBody[1].btY = iY + 2;	break;
		case 5:	lpMsgBody[0].btX = iX - 2; lpMsgBody[0].btY = iY - 3;	lpMsgBody[1].btX = iX + 2; lpMsgBody[1].btY = iY;		break;
		case 7:	lpMsgBody[0].btX = iX;	   lpMsgBody[0].btY = iY - 2;	lpMsgBody[1].btX = iX + 3; lpMsgBody[1].btY = iY + 2;	break;
	}

	lpMsg->btMapSetType = (bGateLive == true) ? 0 : 1;

	if (gObj[aIndex].Connected == PLAYER_PLAYING)
	{
		IOCP.DataSend(aIndex, (LPBYTE)cTEMP_BUF, sizeof(PMSG_SETMAPATTR_COUNT) + 6 * sizeof(PMSG_SETMAPATTR));

		g_Log.Add("[IMPERIALGUARDIAN] SEND GATE STATE -> [ZONE]:%d [AccountID]:%s, [NAME]:%s [STATE]:%d", iZone + 1, gObj[aIndex].AccountID, gObj[aIndex].Name, bGateLive);
		g_Log.Add("[IMPERIALGUARDIAN] beginX : %d, beginY : %d , endX :%d , endY : %d", lpMsgBody[0].btX, lpMsgBody[0].btY, lpMsgBody[1].btX, lpMsgBody[1].btY);
	}
}

// the player stays where he is (portal refused)
void CImperialGuardian::RollBackUserPos(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected <= PLAYER_LOGGED)
	{
		return;
	}

	lpObj->RegenMapNumber = lpObj->MapNumber;
	lpObj->RegenMapX = lpObj->X;
	lpObj->RegenMapY = lpObj->Y;

	gObjClearViewport(lpObj);
	GSProtocol.GCTeleportSend(lpObj, -1, lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->Dir);

	if (lpObj->m_Change >= 0)
	{
		gObjViewportListProtocolCreate(lpObj);
	}

	lpObj->RegenOk = TRUE;
}

// Varka Entrance Ticket first, then Gaion's Order / its period version
int CImperialGuardian::CheckGaionOrderPaper(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return -2;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected <= PLAYER_LOGGED)
	{
		return -2;
	}

	for (int i = INVETORY_WEAR_SIZE; i < MAIN_INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && lpObj->pInventory[i].m_Type == IG_ENTRANCE_TICKET)
		{
			return i;
		}
	}

	for (int i = INVETORY_WEAR_SIZE; i < MAIN_INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && (lpObj->pInventory[i].m_Type == ITEMGET(14,102) || lpObj->pInventory[i].m_Type == ITEMGET(13,126)))
		{
			return i;
		}
	}

	return -1;
}

// dump 1404D7470: week of the year of strftime "%W" (weeks start on Monday, 00 before the first Monday of January)
int CImperialGuardian::GetWeekOfYear()
{
	time_t tNow = time(NULL);
	struct tm tmNow;
	char szWeek[128];

	if (localtime_s(&tmNow, &tNow) != 0 || strftime(szWeek, sizeof(szWeek), "%W", &tmNow) == 0)
	{
		szWeek[0] = 0;
	}

	char * lpEnd = NULL;
	int iWeek = strtol(szWeek, &lpEnd, 10);

	if (lpEnd == NULL || lpEnd == szWeek || *lpEnd != 0)
	{
		g_Log.MsgBox("[ImperialGuardian] Error setting valid m_iCurrentWeekOfYear, set to 1");
		return 1;
	}

	this->m_iCurrentWeekOfYear = iWeek;
	return iWeek;
}

// dump 1404D7420: the ElementInfo element of the week; week 0 / 53 (not in 1..52) -> 1 (fire) with the log, as the dump
int CImperialGuardian::GetWeekElement()
{
	int iWeek = this->GetWeekOfYear();

	if (iWeek < 1 || iWeek > IG_MAX_WEEK)
	{
		g_Log.AddC(TColor::Red, "[ImperialGuardian] Invalid m_iCurrentWeekOfYear [%d], set to 1", iWeek);
		return 1;
	}

	return this->m_iWeekElement[iWeek];
}

// 31:00 -> 3A:00 element of the week and count of event levels
void CImperialGuardian::CGReqEventInfo(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	if (gObj[aIndex].m_IfState.use == 1 && gObj[aIndex].m_IfState.type != 12)	// dump 1404D73DA: another interface open
	{
		return;
	}

	PMSG_IMPERIAL_GUARDIAN_INFO pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_IMPERIAL_GUARDIAN, S2C_IMPERIAL_GUARDIAN_INFO, sizeof(pMsg));
	pMsg.iWeekElement = this->GetWeekElement();
	pMsg.iEventLevelCount = g_MonsterStatCalc.GetEventLevelCount();
	this->GCSendDataToUser(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 31:07 NPC talk: invitation, 60 s between entries, PK -> the entrance of the instance server
void CImperialGuardian::CGReqNpcTalk(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (IMPERIAL_MAP_RANGE(lpObj->MapNumber) == TRUE)
	{
		gObjMoveGate(aIndex, IG_ENTRANCE_GATE);
		return;
	}

	if (this->CheckGaionOrderPaper(aIndex) < 0)
	{
		this->SendTalkResult(aIndex, 1);
		return;
	}

	if (GetTickCount64() - lpObj->m_PlayerData->m_i64ImperialGuardianTalkTick < 60000)
	{
		this->SendTalkResult(aIndex, 3);
		return;
	}

	if (g_ConfigRead.data.common.PKEnterEventAllow == false && lpObj->m_PK_Level >= 4)
	{
		this->SendTalkResult(aIndex, 4);
		return;
	}

	lpObj->m_PlayerData->m_i64ImperialGuardianTalkTick = GetTickCount64();
	gObjMoveGate(aIndex, IG_ENTRANCE_GATE);
}

// 31:01 enter with the event level: a private instance of the map of the day (types 3..6), zone 1 waits for the player
void CImperialGuardian::CGReqEnterEvent(int aIndex, int iEventLevel)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (this->m_bEnableEvent == false || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 12)	// dump 1404D765E: another interface open
	{
		return;
	}

	g_EventMapPoint.ResetPoint(lpObj);	// dump 14060BCD0

	if (g_ConfigRead.server.GetServerType() != SERVER_INSTANCE)
	{
		gObjMoveGate(aIndex, IG_ENTRANCE_GATE);
		return;
	}

	int iTicketPos = -1;
	int iPassPos = -1;
	bool bLimitOver = false;

	if (this->m_nCheatMode != 1)
	{
		int iEnter = g_EventMapPoint.CheckEnterLimit(lpObj, EVENTMAP_IMPERIALGUARDIAN, &iPassPos);

		if (iEnter == EVENTMAP_ENTER_NOT_LOADED)
		{
			this->SendEnterResult(aIndex, 1, NULL, 0);
			g_Log.Add("[ImperialGuardian][Error] EnterCountLimit Info NOT received ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
			return;
		}

		if (g_MonsterStatCalc.IsEventLevel(iEventLevel) == false)
		{
			this->SendEnterResult(aIndex, 1, NULL, 0);
			g_Log.Add("[ImperialGuardian][Error] MonsterStatInfo Not Found EventLevel:%d, ACC:%s, Name:%s", iEventLevel, lpObj->AccountID, lpObj->Name);
			return;
		}

		iTicketPos = this->CheckGaionOrderPaper(aIndex);

		if (iTicketPos < 0)
		{
			this->SendEnterResult(aIndex, 2, NULL, 0);
			g_Log.Add("[ImperialGuardian][Error] No Invitation ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
			return;
		}

		if (lpObj->pInventory[iTicketPos].m_Durability <= 0.0f)
		{
			this->SendEnterResult(aIndex, 4, NULL, 0);
			g_Log.Add("[ImperialGuardian][Error] Invitation Durability = 0 ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
			return;
		}

		if (iEnter == EVENTMAP_ENTER_LIMIT)
		{
			this->SendEnterResult(aIndex, 5, NULL, 0);
			g_Log.Add("[ImperialGuardian][Error] EnterCountLimit Over ACC:%s, Name:%s, Count:%d", lpObj->AccountID, lpObj->Name,
				lpObj->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_IMPERIALGUARDIAN]);
			return;
		}

		bLimitOver = iPassPos >= 0;
	}

	if (iEventLevel < 1 || iEventLevel > IG_MAX_EVENT_LEVEL || EventGetEntryLevel(lpObj) < this->m_iEventReqLevel[iEventLevel])
	{
		this->SendEnterResult(aIndex, 6, NULL, 0);
		g_Log.Add("[ImperialGuardian][Error] CheckEventCanEntry false EventLevel:%d, ACC:%s, Name:%s", iEventLevel, lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		this->SendEnterResult(aIndex, 7, NULL, 0);
		g_Log.Add("[ImperialGuardian][Error] Personal Store open ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
		return;
	}

	EnterCriticalSection(&this->m_criUserIndex);

	int iInstanceIndex = -1;

	for (int iType = EN_INSTANCE_CONTENTS_TYPE_GAION_1; iType <= EN_INSTANCE_CONTENTS_TYPE_GAION_4; iType++)
	{
		if (g_InstanceSystemMgr->FindRegistUser(lpObj->Name, iInstanceIndex, iType) == EN_INSTANCE_REGIST_USER_FIND)
		{
			LeaveCriticalSection(&this->m_criUserIndex);
			this->SendEnterResult(aIndex, 0xFF, NULL, 0);
			g_Log.Add("[ImperialGuardian][Error] Instance User already registered ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
			return;
		}
	}

	int iDayOfWeek = (this->m_nDayOfWeeksForCheat >= 0 && this->m_nDayOfWeeksForCheat <= 6) ? this->m_nDayOfWeeksForCheat : rand() % 7;
	int iGate = this->GetGateNumber(0, iDayOfWeek);

	if (iGate == -1)
	{
		LeaveCriticalSection(&this->m_criUserIndex);
		this->SendEnterResult(aIndex, 0xFF, NULL, 0);
		g_Log.Add("[ImperialGuardian][Error] GateNumber is wrong ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
		return;
	}

	short sX = 0, sY = 0, sLevel = 0;
	BYTE btGateMap = 0, btDir = 0;

	if (gGateC.GetGate(iGate, sX, sY, btGateMap, btDir, sLevel) < 0 || btGateMap < MAP_INDEX_IMPERIAL1 || btGateMap > MAP_INDEX_IMPERIAL4)
	{
		LeaveCriticalSection(&this->m_criUserIndex);
		this->SendEnterResult(aIndex, 0xFF, NULL, 0);
		g_Log.Add("[ImperialGuardian][Error] MapNumber is wrong ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
		return;
	}

	int iContentsType = EN_INSTANCE_CONTENTS_TYPE_GAION_1 + (btGateMap - MAP_INDEX_IMPERIAL1);
	int iRet = g_InstanceSystemMgr->RequestAllocInstanceResource(aIndex, iContentsType);

	if (iRet != EN_INSTANCE_ERROR_NONE)
	{
		LeaveCriticalSection(&this->m_criUserIndex);
		this->SendEnterResult(aIndex, 0xFF, NULL, 0);
		g_Log.Add("[ImperialGuardian][Error] Cannot allocate Instance Resource ReturnValue:%d, ACC:%s, Name:%s", iRet, lpObj->AccountID, lpObj->Name);
		return;
	}

	if (g_InstanceSystemMgr->FindRegistUser(lpObj->Name, iInstanceIndex, iContentsType) != EN_INSTANCE_REGIST_USER_FIND)
	{
		LeaveCriticalSection(&this->m_criUserIndex);
		this->SendEnterResult(aIndex, 0xFF, NULL, 0);
		g_Log.Add("[ImperialGuardian][Error] Instance User not found ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
		return;
	}

	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL)
	{
		LeaveCriticalSection(&this->m_criUserIndex);
		this->SendEnterResult(aIndex, 0xFF, NULL, 0);
		g_Log.Add("[ImperialGuardian][Error] ImperialGuardianInfo is NULL ACC:%s, Name:%s", lpObj->AccountID, lpObj->Name);
		return;
	}

	for (int i = 0; i < IG_MAX_ZONE; i++)
	{
		lpInfo->ClearZone(i);
	}

	IG_ZONE_INFO & Zone = lpInfo->m_Zone[0];

	lpInfo->m_iInstanceIndex = iInstanceIndex;
	Zone.iMapNumber = GetInstanceMapNumber(iInstanceIndex);
	Zone.iEventLevel = iEventLevel;
	Zone.sDayOfWeek = iDayOfWeek;
	Zone.iUserIndex = aIndex;

	g_InstanceSystemMgr->SetInstanceState(iInstanceIndex, EN_INSTANCE_STATE_PLAYING);
	LeaveCriticalSection(&this->m_criUserIndex);

	this->RegenMonster(aIndex, 0, iDayOfWeek, iEventLevel, true);
	this->SetZoneState(aIndex, 0, IG_STATE_WAITPLAYER);
	this->SendEnterResult(aIndex, 0, &Zone, 0);

	gObjRemoveBuffEffect(lpObj, BUFFTYPE_ATTDEF_POWER_INC);	// dump: buff 3 off at the entrance

	// dump 1404D7E29..1404D7F29: one durability of the invitation (any of the three tickets, stacked or not) and of the entry pass
	// over the daily limit; at 0 the item is deleted, otherwise its durability is sent (UseEventItem would delete a whole stack)
	if (this->m_nCheatMode != 1)
	{
		int iUsePos[2] = { iTicketPos, (bLimitOver == true) ? iPassPos : -1 };

		for (int n = 0; n < 2; n++)
		{
			if (iUsePos[n] < 0 || iUsePos[n] >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iUsePos[n]].IsItem() == FALSE)
			{
				continue;
			}

			CItem * lpItem = &lpObj->pInventory[iUsePos[n]];

			lpItem->m_Durability -= 1.0f;

			if (lpItem->m_Durability <= 0.0f)
			{
				gObjInventoryDeleteItem(aIndex, iUsePos[n]);
				GSProtocol.GCInventoryItemDeleteSend(aIndex, iUsePos[n], 0);
			}
			else
			{
				GSProtocol.GCItemDurSend(aIndex, iUsePos[n], (BYTE)lpItem->m_Durability, 0);
			}
		}
	}

	lpObj->MapNumber = Zone.iMapNumber;
	gObjTeleport(aIndex, Zone.iMapNumber, sX, sY);

	g_EventMapPoint.AddEnterCount(lpObj, EVENTMAP_IMPERIALGUARDIAN);
	g_Log.Add("[ImperialGuardian][EnterCountLimit] ACC:%s, Name:%s, Class:%d, Count:%d ", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->DbClass,
		lpObj->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_IMPERIALGUARDIAN]);
}

// the portal of a cleared zone (CGTeleportRecv): the next zone of the same instance waits for the player
void CImperialGuardian::CGEnterPortal(int aIndex, int iDestZone)
{
	if (this->m_bEnableEvent == false || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[IMPERIALGUARDIAN][MoveToNextZone] Invalid user info => User:%d", aIndex);
		return;
	}

	if (iDestZone < 1 || iDestZone >= IG_MAX_ZONE || this->GetCurrentZoneIndex(aIndex) != iDestZone - 1)
	{
		return;
	}

	IG_ZONE_INFO & Prev = lpInfo->m_Zone[iDestZone - 1];
	IG_ZONE_INFO & Zone = lpInfo->m_Zone[iDestZone];

	if (Prev.bAblePortal == false)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID, 351), aIndex, 1);
		g_Log.Add("[IMPERIALGUARDIAN][CGEnterPortal] Error AblePortal [%s][%s]", lpObj->AccountID, lpObj->Name);
		g_Log.Add("[IMPERIALGUARDIAN][CGEnterPortal] Regenok [%s][%s], %d", lpObj->AccountID, lpObj->Name, lpObj->RegenOk);
		this->RollBackUserPos(aIndex);
		return;
	}

	g_InstanceSystemMgr->DeleteAllInstanceMonster(lpInfo->m_iInstanceIndex);
	g_InstanceSystemMgr->DeleteAllInstanceMapItem(lpInfo->m_iInstanceIndex);

	Zone.iMapNumber = Prev.iMapNumber;
	Zone.sDayOfWeek = Prev.sDayOfWeek;
	Zone.iEventLevel = Prev.iEventLevel;
	Zone.iUserIndex = aIndex;

	this->RegenMonster(aIndex, iDestZone, Zone.sDayOfWeek, Zone.iEventLevel, true);
	this->SetZoneState(aIndex, iDestZone, IG_STATE_WAITPLAYER);
	Prev.iUserIndex = -1;

	int iGate = this->GetGateNumber(iDestZone, Zone.sDayOfWeek);

	if (iGate == -1)
	{
		this->SendEnterResult(aIndex, 0xFF, &Zone, iDestZone);
		return;
	}

	this->SendEnterResult(aIndex, 0, &Zone, iDestZone);
	gObjRemoveBuffEffect(lpObj, BUFFTYPE_ATTDEF_POWER_INC);

	short sX = 0, sY = 0, sLevel = 0;
	BYTE btMap = this->GetMapNumber(Zone.sDayOfWeek), btDir = 0;

	if (gGateC.GetGate(iGate, sX, sY, btMap, btDir, sLevel) >= 0)
	{
		gObjTeleport(aIndex, lpObj->MapNumber, sX, sY);
	}
}

// the player left the instance (map move, death, logout): the instance is freed
void CImperialGuardian::LeaveUser(int aIndex)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	EnterCriticalSection(&this->m_criUserIndex);

	CImperialGuardianInfo * lpInfo = this->GetInfo(aIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[IMPERIALGUARDIAN][LeaveUser] Invalid user info => User:%d", aIndex);
		LeaveCriticalSection(&this->m_criUserIndex);
		return;
	}

	if (lpInfo->m_iInstanceIndex == -1)
	{
		g_Log.Add("[IMPERIALGUARDIAN][LeaveUser] Invalid instance index => %d", -1);
		LeaveCriticalSection(&this->m_criUserIndex);
		return;
	}

	int iContentsType = GetInstanceContentsType(gObj[aIndex].MapNumber);

	if (iContentsType < EN_INSTANCE_CONTENTS_TYPE_GAION_1 || iContentsType > EN_INSTANCE_CONTENTS_TYPE_GAION_4)
	{
		g_Log.Add("[IMPERIALGUARDIAN][LeaveUser] Invalid contents type => %d", -1);
		LeaveCriticalSection(&this->m_criUserIndex);
		return;
	}

	g_InstanceSystemMgr->DeleteAllInstanceMonster(lpInfo->m_iInstanceIndex);
	g_InstanceSystemMgr->DeleteAllInstanceMapItem(lpInfo->m_iInstanceIndex);

	if (g_InstanceSystemMgr->RequestFreeInstanceResource(lpInfo->m_iInstanceIndex, aIndex, iContentsType) == EN_INSTANCE_ERROR_NONE)
	{
		lpInfo->Clear();
		g_Log.Add("[IMPERIALGUARDIAN][LeaveUser] [%s][%s]", gObj[aIndex].AccountID, gObj[aIndex].Name);
	}

	LeaveCriticalSection(&this->m_criUserIndex);
}

void CImperialGuardian::WarpZoneGM(int aIndex, int iZone)
{
	if (this->m_nCheatMode != 0)
	{
		this->CGEnterPortal(aIndex, iZone);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404DABF0: event monster actions and the original sixth GetTargetPos argument0.
// Local bounds validation precedes the target binding; the attackers call the rest of the zone.
void CImperialGuardian::MonsterBaseAct(LPOBJ lpObj)
{
	LPOBJ lpTargetObj = NULL;

	if (ObjectMaxRange(lpObj->TargetNumber) == TRUE)
	{
		lpTargetObj = &gObj[lpObj->TargetNumber];
	}
	else
	{
		lpObj->m_ActState.Emotion = 0;
	}

	if (lpObj->m_ActState.Emotion == 1)
	{
		if (lpObj->m_ActState.EmotionCount > 0)
		{
			lpObj->m_ActState.EmotionCount--;
		}
		else
		{
			lpObj->m_ActState.Emotion = 0;
		}

		if (lpTargetObj != NULL && lpObj->PathStartEnd == 0)
		{
			int dis = gObjCalDistance(lpObj, lpTargetObj);
			int attackrange = (lpObj->m_AttackType >= 100) ? lpObj->m_AttackRange + 2 : lpObj->m_AttackRange;

			if (dis <= attackrange)
			{
				int tuser = lpObj->TargetNumber;

				if (ObjectMaxRange(tuser) == false)
				{
					return;
				}

				int map = lpTargetObj->MapNumber;

				if (MAX_MAP_RANGE(map) == FALSE)
				{
					g_Log.AddC(TColor::Red, "[ERROR] MAX_MAP_RANGE (gObjMonster) == FALSE (%d)", map);
					return;
				}

				if (MapC[map].CheckWall(lpObj->X, lpObj->Y, lpTargetObj->X, lpTargetObj->Y) == TRUE)
				{
					BYTE attr = MapC[map].GetAttr(lpTargetObj->X, lpTargetObj->Y);

					if ((attr & 1) != 1)
					{
						lpObj->m_ActState.Attack = 1;
						lpObj->m_ActState.EmotionCount = rand() % 30;
					}
					else
					{
						lpObj->TargetNumber = -1;
						lpObj->m_ActState.EmotionCount = 30;
						lpObj->m_ActState.Emotion = 1;
					}

					lpObj->Dir = GetPathPacketDirPos(lpTargetObj->X - lpObj->X, lpTargetObj->Y - lpObj->Y);
					lpObj->NextActionTime = lpObj->m_AttackSpeed;
				}
			}
			else
			{
				if (gObjMonsterGetTargetPos(lpObj) == TRUE)
				{
					if (MAX_MAP_RANGE(lpObj->MapNumber) == FALSE)
					{
						g_Log.AddC(TColor::Red, "[ERROR] MAX_MAP_RANGE (gObjMonster) == FALSE (%d)", lpObj->MapNumber);
						return;
					}

					if (MapC[lpObj->MapNumber].CheckWall(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY) == TRUE ||
						gObjMonsterChaseAroundWalls(lpObj, lpTargetObj) == TRUE) // S22 [MonsterMove] ChaseAroundWalls (dump 1404DAE35)
					{
						lpObj->m_ActState.Move = 1;
						lpObj->NextActionTime = 400;
						lpObj->Dir = GetPathPacketDirPos(lpTargetObj->X - lpObj->X, lpTargetObj->Y - lpObj->Y);
					}
					else
					{
						gObjMonsterMoveAction(lpObj);
						lpObj->m_ActState.Emotion = 3;
						lpObj->m_ActState.EmotionCount = 10;
					}
				}
				else
				{
					int tx = 0;
					int ty = 0;

					if (lpTargetObj->Connected > PLAYER_LOGGED && gObjGetTargetPos(lpObj, lpTargetObj->X, lpTargetObj->Y, tx, ty, FALSE) == TRUE)
					{
						if (MAX_MAP_RANGE(lpObj->MapNumber) == FALSE)
						{
							g_Log.AddC(TColor::Red, "[ERROR] MAX_MAP_RANGE (gObjMonster) == FALSE (%d)", lpObj->MapNumber);
							return;
						}

						lpObj->MTX = tx; // dump 1404DAECE: the new target before the wall checks
						lpObj->MTY = ty;

						if (MapC[lpObj->MapNumber].CheckWall(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY) == TRUE ||
							gObjMonsterChaseAroundWalls(lpObj, lpTargetObj) == TRUE) // S22 [MonsterMove] ChaseAroundWalls (dump 1404DAF1B)
						{
							lpObj->m_ActState.Move = 1;
							lpObj->NextActionTime = 400;
							lpObj->Dir = GetPathPacketDirPos(lpTargetObj->X - lpObj->X, lpTargetObj->Y - lpObj->Y);
						}
						else
						{
							gObjMonsterMoveAction(lpObj);
							lpObj->m_ActState.Emotion = 3;
							lpObj->m_ActState.EmotionCount = 10;
						}
					}
				}
			}
		}
	}
	else if (lpObj->m_ActState.Emotion == 3)
	{
		if (lpObj->m_ActState.EmotionCount > 0)
		{
			lpObj->m_ActState.EmotionCount--;
		}
		else
		{
			lpObj->m_ActState.Emotion = 0;
		}

		lpObj->m_ActState.Move = 0;
		lpObj->m_ActState.Attack = 0;
		lpObj->NextActionTime = 400;
	}
	else if (lpObj->m_ActState.Emotion == 0)
	{
		if (lpObj->m_ActState.Attack)
		{
			lpObj->m_ActState.Attack = 0;
			lpObj->TargetNumber = -1;
			lpObj->NextActionTime = 500;
		}

		if (lpObj->m_MoveRange > 0 && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) &&
			!gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZE_2) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EARTH_BINDS))
		{
			gObjMonsterMoveAction(lpObj);
		}

		if (lpObj->m_bIsMonsterAttackFirst == true)
		{
			lpObj->TargetNumber = gObjMonsterSearchEnemy(lpObj, OBJ_USER);

			if (lpObj->TargetNumber >= 0)
			{
				lpObj->m_ActState.Emotion = 1;
				lpObj->m_ActState.EmotionCount = 100;
				this->SetTargetMoveAllMonster(lpObj->m_nIGOwner, lpObj->m_nZoneIndex, lpObj->TargetNumber);
			}
		}
	}
}
