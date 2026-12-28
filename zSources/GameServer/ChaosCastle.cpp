//////////////////////////////////////////////////////////////////////
// ChaosCastle.cpp
#include "stdafx.h"
#include "MuunSystem.h"
#include "MuQuest.h"
#include "EventMapPoint.h"
#include "ChaosCastle.h"
#include "BloodCastle.h"
#include "GameMain.h"
#include "giocp.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "TNotice.h"
#include "CrywolfSync.h"
#include "BuffEffectSlot.h"
#include "DevilSquareGround.h"
#include "CashShop.h"
#include "configread.h"
#include "winutil.h"
#include "MasterLevelSkillTreeSystem.h"
#include "BagManager.h"
#include "ResetCommand.h"
#include "UnityBattleField.h"
#include "AnniversaryEvent.h"
#include "LevelUpCompensation.h"
#include "PersonalStore.h"
#include "protocol.h"
#include "PartyClass.h"

CChaosCastle g_ChaosCastle;

CChaosCastle::CChaosCastle()
{
	this->m_bCC_EVENT_ENABLE = FALSE;
	this->m_iCC_TIME_MIN_OPEN = 10;
	this->m_iCC_MIN_USER_START = 2;

	for ( int i=0;i<MAX_CHAOSCASTLE_LEVEL;i++)
	{
		InitializeCriticalSection(&this->m_stChaosCastleData[i].m_TrapCriti);
		InitializeCriticalSection(&this->m_stChaosCastleData[i].m_critUserData);
		this->m_stChaosCastleData[i].m_iCC_STATE = CC_STATE_NONE;
		this->m_stChaosCastleData[i].m_iMapNumber = this->GetChaosCastleMapNumber(i);
		this->m_stChaosCastleData[i].m_iChaosCastleIndex = i;
		this->m_stChaosCastleData[i].m_iCC_REMAIN_MSEC = -1;
		this->m_stChaosCastleData[i].m_iCC_TICK_COUNT = -1;
		this->m_iCC_MOB_CNT_SCRIPT[i] = 0;
		this->ClearChaosCastleData(i);
	}

	srand(time(NULL));
}

CChaosCastle::~CChaosCastle()
{
	for ( int i=0;i<MAX_CHAOSCASTLE_LEVEL;i++)
	{
		DeleteCriticalSection(&this->m_stChaosCastleData[i].m_TrapCriti);
		DeleteCriticalSection(&this->m_stChaosCastleData[i].m_critUserData);
	}
}

// Local split of S22 IGC.GameServer_R_dump.exe sub_1405FFA60,
// preparation140600010..1406001AB. Share store/party/summon cleanup between
// local entry and the remote FD:04 success path, which omitted it originally.
void CChaosCastle::PrepareUserForEnter(LPOBJ lpObj)
{
	if(lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}
	int iIndex = lpObj->m_Index;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.type = 0;
	lpObj->m_IfState.use = 0;
	g_PersonalStore.CloseStore(iIndex);

	if(lpObj->PartyNumber >= 0)
	{
		PMSG_PARTYDELUSER pMsg{};
		int pindex = gParty.GetIndex(lpObj->PartyNumber, iIndex, lpObj->DBNumber);

		if(pindex >= 0)
		{
			pMsg.Number = pindex;
			memcpy(pMsg.szTargetName, lpObj->Name, MAX_ACCOUNT_LEN + 1);

			if(lpObj->m_PlayerData->m_bUsePartyMatching == true) // dump CGRequestEnterChaosCastle
			{
				GSProtocol.CGPartyDelUser(&pMsg, iIndex, 1, 2);
			}
			else
			{
				GSProtocol.CGPartyDelUser(&pMsg, iIndex, 0, 0);
			}
		}
	}

	// dump 140600120..1406001AB: the summon of a Wizard, an Elf or an Illusion Knight is killed
	if((lpObj->Class == CLASS_WIZARD || lpObj->Class == CLASS_ELF || lpObj->Class == CLASS_ILLUSIONKNIGHT) && lpObj->m_RecallMon >= 0)
	{
		GSProtocol.GCRecallMonLife(iIndex, 60, 0);
		gObjMonsterCallKill(iIndex);
	}
}


void CChaosCastle::Run()
{
	if ( this->m_bCC_EVENT_ENABLE != FALSE )
	{

		for ( int i=0;i<MAX_CHAOSCASTLE_LEVEL;i++)
		{
			switch ( this->m_stChaosCastleData[i].m_iCC_STATE )
			{
				case CC_STATE_NONE:
					this->ProcState_None(i);
					break;

				case CC_STATE_CLOSED:
					this->ProcState_Closed(i);
					break;

				case CC_STATE_PLAYING:
					this->ProcState_Playing(i);
					break;

				case CC_STATE_PLAYEND:
					this->ProcState_PlayEnd(i);
					break;
			}
		}
	}
}

void CChaosCastle::Init()
{
	if (g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_CC) == false)
	{
		return;
	}

	for ( int i=0;i<MAX_CHAOSCASTLE_LEVEL;i++)
	{
		if ( this->IsEventEnabled() == FALSE )
		{
			this->SetState(i, CC_STATE_NONE);
		}

		else
		{
			this->SetState(i, CC_STATE_CLOSED);
		}
	}

	for ( int iTRAP_STEP = 0; iTRAP_STEP<MAX_CC_TRAP_STEP;iTRAP_STEP++)
	{
		g_rtPOINT_FRAME[0].left = (::g_iChaosCastle_GroundAxis[2] + ::g_iChaosCastle_GroundAxis[0]) / 2 + 1;
		g_rtPOINT_FRAME[0].top = g_iChaosCastle_GroundAxis[1];
		g_rtPOINT_FRAME[0].right = ::g_iChaosCastle_GroundAxis[2];
		g_rtPOINT_FRAME[0].bottom = (::g_iChaosCastle_GroundAxis[3] + ::g_iChaosCastle_GroundAxis[1] ) / 2 ;

		g_rtPOINT_FRAME[1].left = (::g_iChaosCastle_GroundAxis[2] + ::g_iChaosCastle_GroundAxis[0]) / 2 + 1;
		g_rtPOINT_FRAME[1].top = (::g_iChaosCastle_GroundAxis[3] + ::g_iChaosCastle_GroundAxis[1] ) / 2 + 1;
		g_rtPOINT_FRAME[1].right = g_iChaosCastle_GroundAxis[2];
		g_rtPOINT_FRAME[1].bottom = ::g_iChaosCastle_GroundAxis[3];
		
		g_rtPOINT_FRAME[2].left = ::g_iChaosCastle_GroundAxis[0];
		g_rtPOINT_FRAME[2].top = (::g_iChaosCastle_GroundAxis[3] + ::g_iChaosCastle_GroundAxis[1] ) / 2 + 1;
		g_rtPOINT_FRAME[2].right = (::g_iChaosCastle_GroundAxis[2] + ::g_iChaosCastle_GroundAxis[0] ) / 2 ;
		g_rtPOINT_FRAME[2].bottom = ::g_iChaosCastle_GroundAxis[3];

		g_rtPOINT_FRAME[3].left = ::g_iChaosCastle_GroundAxis[0];
		g_rtPOINT_FRAME[3].top = ::g_iChaosCastle_GroundAxis[1];
		g_rtPOINT_FRAME[3].right = (::g_iChaosCastle_GroundAxis[2] + ::g_iChaosCastle_GroundAxis[0] ) / 2;
		g_rtPOINT_FRAME[3].bottom = (::g_iChaosCastle_GroundAxis[3] + ::g_iChaosCastle_GroundAxis[1] ) / 2;



		g_rtPOINT_TRAP[0].left = (::g_iChaosCastle_DamageAxis[iTRAP_STEP][2] + ::g_iChaosCastle_DamageAxis[iTRAP_STEP][0]) / 2 + 1;
		g_rtPOINT_TRAP[0].top = ::g_iChaosCastle_DamageAxis[iTRAP_STEP][1];
		g_rtPOINT_TRAP[0].right = ::g_iChaosCastle_DamageAxis[iTRAP_STEP][2];
		g_rtPOINT_TRAP[0].bottom = (::g_iChaosCastle_DamageAxis[iTRAP_STEP][3] + ::g_iChaosCastle_DamageAxis[iTRAP_STEP][1]) / 2;

		g_rtPOINT_TRAP[1].left = (::g_iChaosCastle_DamageAxis[iTRAP_STEP][2] + ::g_iChaosCastle_DamageAxis[iTRAP_STEP][0]) / 2 + 1;
		g_rtPOINT_TRAP[1].top = (::g_iChaosCastle_DamageAxis[iTRAP_STEP][3] + ::g_iChaosCastle_DamageAxis[iTRAP_STEP][1] ) / 2 + 1;
		g_rtPOINT_TRAP[1].right = g_iChaosCastle_DamageAxis[iTRAP_STEP][2];
		g_rtPOINT_TRAP[1].bottom = ::g_iChaosCastle_DamageAxis[iTRAP_STEP][3];

		g_rtPOINT_TRAP[2].left = ::g_iChaosCastle_DamageAxis[iTRAP_STEP][0];
		g_rtPOINT_TRAP[2].top = (::g_iChaosCastle_DamageAxis[iTRAP_STEP][3] + ::g_iChaosCastle_DamageAxis[iTRAP_STEP][1] ) / 2 + 1;
		g_rtPOINT_TRAP[2].right = (::g_iChaosCastle_DamageAxis[iTRAP_STEP][2] + ::g_iChaosCastle_DamageAxis[iTRAP_STEP][0] ) / 2;
		g_rtPOINT_TRAP[2].bottom = ::g_iChaosCastle_DamageAxis[iTRAP_STEP][3];

		g_rtPOINT_TRAP[3].left = ::g_iChaosCastle_DamageAxis[iTRAP_STEP][0];
		g_rtPOINT_TRAP[3].top = ::g_iChaosCastle_DamageAxis[iTRAP_STEP][1];
		g_rtPOINT_TRAP[3].right = (::g_iChaosCastle_DamageAxis[iTRAP_STEP][2] + ::g_iChaosCastle_DamageAxis[iTRAP_STEP][0] ) / 2;
		g_rtPOINT_TRAP[3].bottom = (::g_iChaosCastle_DamageAxis[iTRAP_STEP][3] + ::g_iChaosCastle_DamageAxis[iTRAP_STEP][1] ) / 2;
	}
}


void CChaosCastle::Load(LPSTR filename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if ( res.status != pugi::status_ok )
	{
		g_Log.MsgBox("[Chaos Castle] Info file Load Fail [%s] [%s]", filename, res.description());
		return;
	}

	int Token;
	int type = -1;
	int iChaosCastleCount = -1;

	this->m_vtChaosCastleOpenTime.erase( this->m_vtChaosCastleOpenTime.begin(), this->m_vtChaosCastleOpenTime.end());

	pugi::xml_node main = file.child("ChaosCastle");

	this->m_bCC_EVENT_ENABLE = g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_CC) == true ? main.attribute("Enable").as_int() : false;
	this->m_iCC_MIN_USER_START = main.attribute("MinPlayer").as_int();
	this->m_bCC_ALLOW_DARKLORD_SPIRIT = main.attribute("AllowDarkLordSpirit").as_bool(true);

	pugi::xml_node time = main.child("Time");

	this->m_iCC_TIME_MIN_OPEN = time.attribute("StartIn").as_int();
	this->m_iCC_TIME_MIN_PLAY = time.attribute("Duration").as_int();
	this->m_iCC_TIME_MIN_REST = time.attribute("TownSpawn").as_int();

	pugi::xml_node schedule = main.child("Schedule"); // S22 (9.5: EventSchedule)

	if (schedule.empty())
	{
		schedule = main.child("EventSchedule");
	}

	for (pugi::xml_node start = schedule.child("Start"); start; start = start.next_sibling())
	{			
		CHAOSCASTLE_START_TIME Schedule;

		Schedule.m_iHour = start.attribute("Hour").as_int();
		Schedule.m_iMinute = start.attribute("Minute").as_int();
		EventScheduleReadDate(start, Schedule.Date);

		this->m_vtChaosCastleOpenTime.push_back(Schedule);
	}

	pugi::xml_node expmultiplier = main.child("RewardExpSettings");

	for (pugi::xml_node castle = expmultiplier.child("Castle"); castle; castle = castle.next_sibling())
	{
		int CastleNum = castle.attribute("Level").as_int();

		if(CC_FLOOR_RANGE(CastleNum))
		{
			this->m_stChaosCastleData[CastleNum].m_iCastleExperience = castle.attribute("Multiplier").as_float();
		}
	}

	// S22: entry levels (total level, every class)
	pugi::xml_node entry_level = main.child("EntryLevel");

	for (pugi::xml_node castle = entry_level.child("Castle"); castle; castle = castle.next_sibling("Castle"))
	{
		int CastleNum = castle.attribute("Level").as_int();

		if (CastleNum >= 0 && CastleNum < MAX_CHAOSCASTLE_LEVEL)
		{
			g_sttCHAOSCASTLE_LEVEL[CastleNum].iLOWER_BOUND = g_sttCHAOSCASTLE_LEVEL[CastleNum].iLOWER_BOUND_MAGUMSA = EventReadEntryLevel(castle, "MinLevel", 0);
			g_sttCHAOSCASTLE_LEVEL[CastleNum].iUPPER_BOUND = g_sttCHAOSCASTLE_LEVEL[CastleNum].iUPPER_BOUND_MAGUMSA = EventReadEntryLevel(castle, "MaxLevel", 0);	// S22 defaults of the dump loader (as_int 0, 140362E15)
		}
	}

	g_Log.Add("%s file load!", filename);
}

void CChaosCastle::LoadMonster(char* filename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ChaosCastle] SetBase File Load Fail %s (%s)", filename, res.description());
		return;
	}

	pugi::xml_node main_section = file.child("ChaosCastle");
	int nCount = 0;

	for (pugi::xml_node castle = main_section.child("Castle"); castle; castle = castle.next_sibling())
	{
		int iCastleLevel = castle.attribute("Level").as_int();
		nCount = 0;

		if (CC_FLOOR_RANGE(iCastleLevel) == FALSE)
		{
			continue;
		}

		for (pugi::xml_node monster = castle.child("Monster"); monster; monster = monster.next_sibling())
		{
			this->m_CCMP[iCastleLevel][nCount].m_Type = monster.attribute("Index").as_int();
			this->m_CCMP[iCastleLevel][nCount].m_MapNumber = monster.attribute("MapNumber").as_int();
			this->m_CCMP[iCastleLevel][nCount].m_Dis = monster.attribute("Distance").as_int();
			this->m_CCMP[iCastleLevel][nCount].m_X = monster.attribute("StartX").as_int();
			this->m_CCMP[iCastleLevel][nCount].m_Y = monster.attribute("StartY").as_int();
			this->m_CCMP[iCastleLevel][nCount].m_Dir = monster.attribute("Dir").as_int();
			nCount++;
		}

		if (nCount == 100 || nCount < 0)
		{
			g_Log.Add("[ChaosCastle][LoadMonster] Monster Count Invalid");
			nCount = 100;
		}

		this->m_iCC_MOB_CNT_SCRIPT[iCastleLevel] = nCount;
	}

	g_Log.Add("%s file load!", filename);
}

void CChaosCastle::CheckSync(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( this->m_vtChaosCastleOpenTime.empty() != false )
	{
		g_Log.AddC(TColor::Red,  "[Chaos Castle] (%d) No Schedule Time Data - Chaos Castle Terminated (m_vtChaosCastleOpenTime.empty())", iChaosCastleIndex);
		this->SetState(iChaosCastleIndex, CC_STATE_NONE);
		
		return;
	}

	// S22 Year/Month/Day/DayOfWeek filters
	if (EventScheduleHasDates(this->m_vtChaosCastleOpenTime))
	{
		int iRemainSec = 0, iStartHour = 0, iStartMinute = 0;
		SYSTEMTIME StartDay;

		if (EventScheduleFindNext(this->m_vtChaosCastleOpenTime, &CHAOSCASTLE_START_TIME::m_iHour, &CHAOSCASTLE_START_TIME::m_iMinute,
			0, iRemainSec, iStartHour, iStartMinute, &StartDay) == false || iRemainSec > EVENT_SCHEDULE_MSEC_MAX_SEC)
		{
			g_Log.Add("[Chaos Castle] (%d) No start in the next %d days, resync every hour", iChaosCastleIndex + 1, EVENT_SCHEDULE_MSEC_MAX_SEC / (24 * 60 * 60));
			this->SetState(iChaosCastleIndex, CC_STATE_NONE);
			this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT = GetTickCount();
			return;
		}

		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC = iRemainSec * 1000;
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT = GetTickCount();
		g_Log.Add("[Chaos Castle] (%d) Sync Start Time. [%d] min remain (START %04d-%02d-%02d %02d:%02d)", iChaosCastleIndex + 1,
			this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC / 60000, StartDay.wYear, StartDay.wMonth, StartDay.wDay, iStartHour, iStartMinute);
		return;
	}

	SYSTEMTIME sysTime;
	GetLocalTime(&sysTime);
	int iMIN_HOUR = 24;
	int iMIN_MINUTE = 60;
	BOOL bTIME_CHANGED = FALSE;
	std::vector<CHAOSCASTLE_START_TIME>::iterator it;

	for (it = this->m_vtChaosCastleOpenTime.begin() ; it != this->m_vtChaosCastleOpenTime.end() ; it++ ) // like this? YES
	{
		CHAOSCASTLE_START_TIME & stCCTime = *it;

		if ( (sysTime.wHour * 60 + sysTime.wMinute) < (stCCTime.m_iHour * 60 + stCCTime.m_iMinute) )
		{
			if ( ( iMIN_HOUR * 60 + iMIN_MINUTE ) > ( stCCTime.m_iHour * 60 + stCCTime.m_iMinute ) )
			{
				bTIME_CHANGED = TRUE;
				iMIN_HOUR = stCCTime.m_iHour;
				iMIN_MINUTE = stCCTime.m_iMinute;
			}
		}
	}

	if ( bTIME_CHANGED == FALSE )
	{
		it = this->m_vtChaosCastleOpenTime.begin();
		iMIN_HOUR = 24;
		iMIN_MINUTE = 60;

		for ( ; it != this->m_vtChaosCastleOpenTime.end() ; it++ )
		{
			CHAOSCASTLE_START_TIME & stCCTime = *it;

			if ( ( iMIN_HOUR * 60 + iMIN_MINUTE ) > ( stCCTime.m_iHour * 60 + stCCTime.m_iMinute ) )
			{
				bTIME_CHANGED = 2;
				iMIN_HOUR = stCCTime.m_iHour;
				iMIN_MINUTE = stCCTime.m_iMinute;
			}
		}
	}

	switch ( bTIME_CHANGED )
	{
		case TRUE:
			this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC = (((iMIN_HOUR * 60 * 60) + (iMIN_MINUTE * 60)) - ((sysTime.wHour * 60 * 60) + (sysTime.wMinute * 60) + (sysTime.wSecond))) * 1000;
			break;

		case 2:
			this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC = ((((iMIN_HOUR+24) * 60 * 60) + (iMIN_MINUTE * 60)) - ((sysTime.wHour * 60 * 60) + (sysTime.wMinute * 60) + (sysTime.wSecond))) * 1000;
			break;

		default:
			g_Log.AddC(TColor::Red,  "[Chaos Castle] (%d) No Schedule Time Data - Chaos Castle Terminated (bTIME_CHANGED=%d)",
				iChaosCastleIndex + 1, bTIME_CHANGED);
			this->SetState(iChaosCastleIndex, CC_STATE_NONE);
			return;

	}

	this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT = GetTickCount();

	g_Log.Add("[Chaos Castle] (%d) Sync Start Time. [%d] min remain (START HOUR:%d, MIN:%d)",
		iChaosCastleIndex+1, this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC / 60000,
		iMIN_HOUR, iMIN_MINUTE);

}



void CChaosCastle::ProcState_None(int iChaosCastleIndex)
{
	// S22 date filters: next start was too far away for the msec counter
	if (EventScheduleHasDates(this->m_vtChaosCastleOpenTime) &&
		(GetTickCount() - this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT) >= EVENT_SCHEDULE_RESYNC_MSEC)
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT = GetTickCount();
		this->SetState(iChaosCastleIndex, CC_STATE_CLOSED);
	}
}



void CChaosCastle::ProcState_Closed(int iChaosCastleIndex)
{
	int iTICK_MSEC = GetTickCount() - this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT;

	if ( iTICK_MSEC >= 1000 )
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC -= iTICK_MSEC;
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT = GetTickCount();

		if ( this->IsEventEnabled() != FALSE )
		{
			if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= ( this->m_iCC_TIME_MIN_OPEN * 60 * 1000 ) && this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_CAN_ENTER == false)
			{
				this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_CAN_ENTER = true;
				this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_CAN_PARTY = true;

				if ( iChaosCastleIndex == 0 )	// dump 1403634BB
				{
					g_EventMapPoint.GDSendEventMapInfo(EVENTMAP_STATE_CHAOSCASTLE, EVENTMAP_STATE_OPEN);
				}
			}

			if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= ( this->m_iCC_TIME_MIN_OPEN * 60 * 1000 ) && this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC > 0 && (this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC/60000) !=this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_NOTIFY_COUNT)
			{
				this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_NOTIFY_COUNT = this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC / 60000;

				if ( iChaosCastleIndex == 0 )
				{
					NOTICE_LANG pNoticeLang;
					TNotice::MakeNoticeLangID(&pNoticeLang, 0, 126, this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_NOTIFY_COUNT+1);
					g_EventMapPoint.GDSendEventMapNotice(EVENTMAP_STATE_CHAOSCASTLE, &pNoticeLang, 0);	// dump 14036368A: the group shows it
				}
			}

			if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= 30000 && this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC > 0 && this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_MSG_BEFORE_ENTER == false )
			{
				this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_MSG_BEFORE_ENTER = true;

				if ( iChaosCastleIndex == 0 )	// dump 1403636E1: the group shows the countdown (C1 92 type 10), the entry closes
				{
					g_EventMapPoint.GDSendEventMapNotice(EVENTMAP_STATE_CHAOSCASTLE, NULL, 2);
					g_EventMapPoint.GDSendEventMapInfo(EVENTMAP_STATE_CHAOSCASTLE, EVENTMAP_STATE_CLOSED);
				}
			}
		}
	}

	if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= 0 )
	{
		if ( this->IsEventEnabled() != FALSE )
		{
			this->SetState(iChaosCastleIndex, CC_STATE_PLAYING);
		}
		else
		{
			this->SetState(iChaosCastleIndex, CC_STATE_CLOSED);
		}
	}
}



void CChaosCastle::ProcState_Playing(int iChaosCastleIndex)
{
	int iTICK_MSEC = GetTickCount() - this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT;

	if ( iTICK_MSEC >= 1000 )
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC -= iTICK_MSEC;
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT = GetTickCount();

		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= ((this->m_iCC_TIME_MIN_PLAY*60-30)*1000) &&
			 this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_MSG_BEFORE_PLAY == false )
		{
			this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_MSG_BEFORE_PLAY = true;
			
			PMSG_SET_DEVILSQUARE pMsg;
			PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
			pMsg.Type = 11;
			this->SendChaosCastleAnyMsg((BYTE*)&pMsg, sizeof(pMsg), iChaosCastleIndex);
		}

		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= 30000 &&
			 this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC > 0  &&
			 this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_MSG_BEFORE_END == false )
		{
			this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_MSG_BEFORE_END = true;
			PMSG_SET_DEVILSQUARE pMsg;
			PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
			pMsg.Type = 12;
			this->SendChaosCastleAnyMsg((BYTE*)&pMsg, sizeof(pMsg), iChaosCastleIndex);
		}

		// Set Play Quest
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= ((this->m_iCC_TIME_MIN_PLAY*60-60)*1000) &&
			this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_PLAY_START == false )
		{
			this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC = (this->m_iCC_TIME_MIN_PLAY*60)*1000;
			this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_CAN_PARTY = false;
			NOTICE_LANG pNoticeLang;
			TNotice::MakeNoticeLangID(&pNoticeLang, 0, 127, iChaosCastleIndex+1);
			this->SendChaosCastleNoticeLang(&pNoticeLang, iChaosCastleIndex);
			g_EventMapPoint.AddEnterCountOnMap(this->GetChaosCastleMapNumber(iChaosCastleIndex), EVENTMAP_CHAOSCASTLE);	// dump 14036391B..140363A15: the users in it count the entry (season pass mission 16)
			this->UnSafetyCastleZone(iChaosCastleIndex);
			this->SendCastleZoneSafetyInfo(iChaosCastleIndex, 0);
			this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_PLAY_START = true;
			this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_FIRST_USER_COUNT = this->ReCalcUserCount(iChaosCastleIndex);
			this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT = this->SetMonster(iChaosCastleIndex);
			this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_FIRST_MONSTER_COUNT = this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT; 
			this->SetItemsToMonster(iChaosCastleIndex);
			this->SendNoticeState(iChaosCastleIndex, 5);
			
			g_Log.Add("[Chaos Castle] (%d) Chaos Castle Quest Start (UserCount:%d)",
				iChaosCastleIndex+1, this->GetCurPlayUser(iChaosCastleIndex));
		}

		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_PLAY_START == false &&
			 this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_CAN_ENTER == false )
		{
			int iCurPlayUser = this->GetCurPlayUser(iChaosCastleIndex);

			if (iCurPlayUser == 0 )
			{
				this->SetState(iChaosCastleIndex, CC_STATE_CLOSED);
				g_Log.Add("[Chaos Castle] (%d) Chaos Castle Quest Closed - No User",
					iChaosCastleIndex+1);

				return;
			}
		}

		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_PLAY_START == true )
		{
			this->ProcessFallUser(iChaosCastleIndex);
			this->CheckUserInDieTile(iChaosCastleIndex);
			this->CheckMonsterInDieTile(iChaosCastleIndex);

			EnterCriticalSection(&this->m_stChaosCastleData[iChaosCastleIndex].m_TrapCriti);

			this->ProcessTrapStatus(iChaosCastleIndex);

			if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_STATUS != this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_OLD_STATUS )
			{
				this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_OLD_STATUS = this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_STATUS;
				this->SetMapAttrHollow(iChaosCastleIndex, this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_STATUS);
				this->PullObjInnerPlace(iChaosCastleIndex, this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_STATUS);
			}

			LeaveCriticalSection(&this->m_stChaosCastleData[iChaosCastleIndex].m_TrapCriti);

			BOOL bPlayEnded = this->CheckPlayEnded(iChaosCastleIndex);

			if ( bPlayEnded == TRUE )
			{
				int iWinnerIndex = -1;
				int iMonsterCount = this->GetMonsterListCount(iChaosCastleIndex);

				if ( iMonsterCount <= 0 )
				{
					iWinnerIndex = this->GetCurrentWinUser(iChaosCastleIndex);

					if ( iWinnerIndex != -1 )
					{
						g_Log.Add("[Chaos Castle] (%d) [%s][%s] is Winner. [CharInfoSave : Class=%d, Level=%d, LvPoint=%d, Exp=%d, Str=%d, Dex=%d, Vit=%d, Energy=%d, LeaderShip=%d, Map=%d, Pk=%d]",
							iChaosCastleIndex+1, gObj[iWinnerIndex].AccountID, gObj[iWinnerIndex].Name,
							gObj[iWinnerIndex].Class, gObj[iWinnerIndex].Level, gObj[iWinnerIndex].m_PlayerData->LevelUpPoint,
							gObj[iWinnerIndex].m_PlayerData->Experience, gObj[iWinnerIndex].m_PlayerData->Strength,
							gObj[iWinnerIndex].m_PlayerData->Dexterity, gObj[iWinnerIndex].m_PlayerData->Vitality, gObj[iWinnerIndex].m_PlayerData->Energy,
							gObj[iWinnerIndex].Leadership, gObj[iWinnerIndex].MapNumber, gObj[iWinnerIndex].m_PK_Level);

						this->SendWinMessage(iChaosCastleIndex, iWinnerIndex);
						this->GiveWinnerItem(iChaosCastleIndex, iWinnerIndex);
					}
					else
					{
						g_Log.Add("[Chaos Castle] (%d) Has No Winner.", iChaosCastleIndex+1);
					}
				}
				else
				{
					g_Log.Add("[Chaos Castle] (%d) Has No Winner : Monster Left (%d)",
						iChaosCastleIndex+1, this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT);
				}

				this->SendAllLoserFailMessage(iChaosCastleIndex, iWinnerIndex);
				this->SetState(iChaosCastleIndex, CC_STATE_PLAYEND);

				return;
			}
		
			if ( bPlayEnded == 2 )
			{
				int iWinnerIndex = -1;
				int iMonsterCount = this->GetMonsterListCount(iChaosCastleIndex);

				if ( iMonsterCount <= 0 )
				{
					iWinnerIndex = this->GetCurrentWinUser(iChaosCastleIndex);

					if ( iWinnerIndex != -1 )
					{
						g_Log.Add("[Chaos Castle] (%d) [%s][%s] is Winner. [CharInfoSave : Class=%d, Level=%d, LvPoint=%d, Exp=%d, Str=%d, Dex=%d, Vit=%d, Energy=%d, LeaderShip=%d, Map=%d, Pk=%d]",
							iChaosCastleIndex+1, gObj[iWinnerIndex].AccountID, gObj[iWinnerIndex].Name,
							gObj[iWinnerIndex].Class, gObj[iWinnerIndex].Level, gObj[iWinnerIndex].m_PlayerData->LevelUpPoint,
							gObj[iWinnerIndex].m_PlayerData->Experience, gObj[iWinnerIndex].m_PlayerData->Strength,
							gObj[iWinnerIndex].m_PlayerData->Dexterity, gObj[iWinnerIndex].m_PlayerData->Vitality, gObj[iWinnerIndex].m_PlayerData->Energy,
							gObj[iWinnerIndex].Leadership, gObj[iWinnerIndex].MapNumber, gObj[iWinnerIndex].m_PK_Level);

						this->SendWinMessage(iChaosCastleIndex, iWinnerIndex);
						this->GiveWinnerItem(iChaosCastleIndex, iWinnerIndex);
					}
					else
					{
						g_Log.Add("[Chaos Castle] (%d) Has No Winner.", iChaosCastleIndex+1);
					}
				}
				else
				{
					g_Log.Add("[Chaos Castle] (%d) Has No Winner : Monster Left (%d)",
						iChaosCastleIndex+1, this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT);
				}

				this->SendAllLoserFailMessage(iChaosCastleIndex, iWinnerIndex);
				this->SetState(iChaosCastleIndex, CC_STATE_PLAYEND);

				return;
			}
		
			if ( bPlayEnded == FALSE )
			{
				this->SendNoticeState(iChaosCastleIndex, 6);
			}
		}
	}

	if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= 0 )
	{
		g_Log.Add("[Chaos Castle] (%d) is Over : TIME-OUT (Left User:%d, Monster:%d)",
			iChaosCastleIndex+1, this->GetCurPlayUser(iChaosCastleIndex), this->GetMonsterListCount(iChaosCastleIndex));

		int iWinnerIndex = -1;
		int iMonsterCount = this->GetMonsterListCount(iChaosCastleIndex);

		if ( iMonsterCount <= 0 )
		{
			iWinnerIndex = this->GetCurrentWinUser(iChaosCastleIndex);

			if ( iWinnerIndex != -1 )
			{
				g_Log.Add("[Chaos Castle] (%d) [%s][%s] is Winner. [CharInfoSave : Class=%d, Level=%d, LvPoint=%d, Exp=%d, Str=%d, Dex=%d, Vit=%d, Energy=%d, LeaderShip=%d, Map=%d, Pk=%d]",
					iChaosCastleIndex+1, gObj[iWinnerIndex].AccountID, gObj[iWinnerIndex].Name,
					gObj[iWinnerIndex].Class, gObj[iWinnerIndex].Level, gObj[iWinnerIndex].m_PlayerData->LevelUpPoint,
					gObj[iWinnerIndex].m_PlayerData->Experience, gObj[iWinnerIndex].m_PlayerData->Strength,
					gObj[iWinnerIndex].m_PlayerData->Dexterity, gObj[iWinnerIndex].m_PlayerData->Vitality, gObj[iWinnerIndex].m_PlayerData->Energy,
					gObj[iWinnerIndex].Leadership, gObj[iWinnerIndex].MapNumber, gObj[iWinnerIndex].m_PK_Level);

				this->SendWinMessage(iChaosCastleIndex, iWinnerIndex);
				this->GiveWinnerItem(iChaosCastleIndex, iWinnerIndex);
			}
			else
			{
				g_Log.Add("[Chaos Castle] (%d) Has No Winner.", iChaosCastleIndex+1);
			}
		}
		else
		{
			if( this->GetCurrentState(iChaosCastleIndex) == 1) //season 2.5 add-on
			{
				for ( int i=0;i<MAX_CHAOSCASTLE_MONSTER;i++)
				{
					if(this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[i] == -1)
					{
						continue;
					}

					int CC_MONSTER_COUNT = this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[i];
					
					if ( ((CC_MONSTER_COUNT<0)?FALSE:(CC_MONSTER_COUNT>g_ConfigRead.server.GetObjectMaxMonster()-1)?FALSE:TRUE) == FALSE )
					{
						this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[i] = -1;
						continue;
					}

					if(gObj[CC_MONSTER_COUNT].Life > 0.0f)
					{
						if(CC_MAP_RANGE(gObj[CC_MONSTER_COUNT].MapNumber) != FALSE)
						{
							if(gObj[CC_MONSTER_COUNT].Connected > 0)
							{
								g_Log.Add("[Chaos Castle][Bug Tracer] (%d) Left Monster AttrInfo %d/%d", iChaosCastleIndex+1, gObj[CC_MONSTER_COUNT].X, gObj[CC_MONSTER_COUNT].Y);
							}
						}
					}
				}
			}

			else
			{
				g_Log.Add("[Chaos Castle] (%d) Has No Winner : Monster Left (%d)",
					iChaosCastleIndex+1, this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT);
			}
		}

		this->SendAllLoserFailMessage(iChaosCastleIndex, iWinnerIndex);
		this->SetState(iChaosCastleIndex, CC_STATE_PLAYEND);
	}
}



void CChaosCastle::PullObjInnerPlace(int iChaosCastleIndex, int iTRAP_STEP)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return;

	if ( CC_TRAP_STEP_RANGE(iTRAP_STEP) == FALSE )
		return;

	if ( iTRAP_STEP == 0 )
		return;

	int iUSER_AXIS = 0;
	std::vector<POINT> vtMAP_UNTRAP[MAX_CC_TRAP_STEP];

	for ( int iAXIS = 0; iAXIS < MAX_CC_TRAP_STEP ; iAXIS++)
	{
		for ( int iMAPX = g_rtPOINT_TRAP[iAXIS].left ; iMAPX <= g_rtPOINT_TRAP[iAXIS].right ; iMAPX ++ )
		{
			for ( int iMAPY = g_rtPOINT_TRAP[iAXIS].top ; iMAPY <= g_rtPOINT_TRAP[iAXIS].bottom ; iMAPY++ )
			{
				int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

				if (MAX_MAP_RANGE(iMapNumber) == FALSE)
				{
					g_Log.AddC(TColor::Red, "[ERROR] iMapNumber is out of range %s %d", __FILE__, __LINE__);
					return;
				}

				BYTE btMapAttr = MapC[iMapNumber].GetAttr(iMAPX, iMAPY);

				if ( (btMapAttr&2) != 2 && (btMapAttr&4) != 4 && (btMapAttr&8) != 8 ) 
				{
					POINT iPT = {iMAPX, iMAPY};
					vtMAP_UNTRAP[iAXIS].push_back(iPT);
				}
			}
		}
	}

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			if ( gObjIsConnected(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex) ==TRUE && gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].MapNumber == (this->GetChaosCastleMapNumber(iChaosCastleIndex)) )
			{
				int iSX = gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].X;
				int iSY = gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].Y;

				int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

				BYTE btMapAttr = MapC[iMapNumber].GetAttr(iSX, iSY) & 0x08;

				if ( btMapAttr == 8 )
				{
					int n;
					for ( n=0;n<MAX_CC_TRAP_STEP;n++)
					{
						if ( iSX >= g_rtPOINT_FRAME[n].left && iSX <= g_rtPOINT_FRAME[n].right &&
							 iSY >= g_rtPOINT_FRAME[n].top && iSY <= g_rtPOINT_FRAME[n].bottom )
						{
							iUSER_AXIS = n;
							break;
						}
					}

					if (n == MAX_CC_TRAP_STEP )
						continue;

					if ( vtMAP_UNTRAP[iUSER_AXIS].empty() == false )
					{
						POINT ptEMPTY = vtMAP_UNTRAP[iUSER_AXIS].back();
						vtMAP_UNTRAP[iUSER_AXIS].pop_back();

						if ( this->ObjSetPosition(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, ptEMPTY.x, ptEMPTY.y) == TRUE )
						{
							gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_iChaosCastleBlowTime = GetTickCount();
						}
					}
				}
			}
		}
	}

	for ( int iMON = 0; iMON < MAX_CHAOSCASTLE_MONSTER ; iMON++ )
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON] == -1 )
			continue;

		int iMON_INDEX = this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON];

		if ( !CHECK_LIMIT(iMON_INDEX, g_ConfigRead.server.GetObjectMaxMonster()))
		{
			this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON] = -1;
			continue;
		}

		if ( gObj[iMON_INDEX].Life > 0.0f && CC_MAP_RANGE(gObj[iMON_INDEX].MapNumber) != FALSE && gObj[iMON_INDEX].Connected > PLAYER_EMPTY )
		{
			int iSX = gObj[iMON_INDEX].X;
			int iSY = gObj[iMON_INDEX].Y;
			int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

			BYTE btMapAttr = MapC[iMapNumber].GetAttr(iSX, iSY) & 0x08;

			if ( btMapAttr == 8 )
			{
				int n;
				for ( n=0;n<MAX_CC_TRAP_STEP;n++)
				{
					if ( iSX >= g_rtPOINT_FRAME[n].left && iSX <= g_rtPOINT_FRAME[n].right &&
						 iSY >= g_rtPOINT_FRAME[n].top && iSY <= g_rtPOINT_FRAME[n].bottom )
					{
						iUSER_AXIS = n;
						break;
					}
				}

				if ( n == MAX_CC_TRAP_STEP )
					continue;

				if ( vtMAP_UNTRAP[iUSER_AXIS].empty() == false )
				{
					POINT ptEMPTY = vtMAP_UNTRAP[iUSER_AXIS].back();
					vtMAP_UNTRAP[iUSER_AXIS].pop_back();

					if ( this->ObjSetPosition(iMON_INDEX, ptEMPTY.x, ptEMPTY.y) == TRUE )
					{
						gObj[iMON_INDEX].m_iChaosCastleBlowTime = GetTickCount();
					}
				}
			}
		}
	}

	for ( int iMAP_ITEM =0;iMAP_ITEM<g_ConfigRead.server.GetObjectMaxItem();iMAP_ITEM++)
	{
		int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

		if ( MapC[iMapNumber].m_cItem[iMAP_ITEM].IsItem() )
		{
			int x = MapC[this->m_stChaosCastleData[iChaosCastleIndex].m_iMapNumber].m_cItem[iMAP_ITEM].px;
			int y = MapC[this->m_stChaosCastleData[iChaosCastleIndex].m_iMapNumber].m_cItem[iMAP_ITEM].py;

			if ( x < ::g_iChaosCastle_DamageAxis[iTRAP_STEP][0] || x > ::g_iChaosCastle_DamageAxis[iTRAP_STEP][2] ||
				 y < ::g_iChaosCastle_DamageAxis[iTRAP_STEP][1] || y > ::g_iChaosCastle_DamageAxis[iTRAP_STEP][3] )
			{
				MapC[this->m_stChaosCastleData[iChaosCastleIndex].m_iMapNumber].m_cItem[iMAP_ITEM].m_State = 8;
				MapC[this->m_stChaosCastleData[iChaosCastleIndex].m_iMapNumber].m_cItem[iMAP_ITEM].Give = true;
				MapC[this->m_stChaosCastleData[iChaosCastleIndex].m_iMapNumber].m_cItem[iMAP_ITEM].live = false;

				// S22 IGC.GameServer_R_dump.exe sub_140364200 (PullObjInnerPlace) 140364958
				g_Log.Add("[Chaos Castle] (%d) Item Delete (%s) (%d, %d, %d)", iChaosCastleIndex + 1,
					ItemAttribute[MapC[iMapNumber].m_cItem[iMAP_ITEM].m_Type].Name, iMapNumber, x, y);
			}
		}
	}
}



void CChaosCastle::SetMapAttrHollow(int iChaosCastleIndex, int iTRAP_STEP)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( CC_TRAP_STEP_RANGE(iTRAP_STEP) == FALSE )
	{
		return;
	}

	if ( iTRAP_STEP == 0 )
	{
		return;
	}

	if ( MapC[this->GetChaosCastleMapNumber(iChaosCastleIndex)].m_attrbuf == NULL )	// terrain .att not loaded
	{
		return;
	}

	for ( int a=0;a<MAX_CC_HOLLOW_ZONE;a++)
	{
		for ( int b=::g_iChaosCastle_MapHollowZone[iTRAP_STEP][a][0] ; b<=::g_iChaosCastle_MapHollowZone[iTRAP_STEP][a][2] ; b++)
		{
			for ( int c=::g_iChaosCastle_MapHollowZone[iTRAP_STEP][a][1] ; c<=::g_iChaosCastle_MapHollowZone[iTRAP_STEP][a][3] ; c++)
			{
				int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);
				MapC[iMapNumber].m_attrbuf[ c * 256 + b] |= 8;
			}
		}
	}
	
}



void CChaosCastle::SetMapAttrFill(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( MapC[this->GetChaosCastleMapNumber(iChaosCastleIndex)].m_attrbuf == NULL )	// terrain .att not loaded
	{
		return;
	}

	for ( int iTRAP_STEP=1;iTRAP_STEP<MAX_CC_TRAP_STEP;iTRAP_STEP++)
	{
		for ( int a=0;a<MAX_CC_HOLLOW_ZONE;a++)
		{
			for ( int b=::g_iChaosCastle_MapHollowZone[iTRAP_STEP][a][0] ; b<=::g_iChaosCastle_MapHollowZone[iTRAP_STEP][a][2] ; b++)
			{
				for ( int c=::g_iChaosCastle_MapHollowZone[iTRAP_STEP][a][1] ; c<=::g_iChaosCastle_MapHollowZone[iTRAP_STEP][a][3] ; c++)
				{
					int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);
					MapC[iMapNumber].m_attrbuf[ c * 256 + b] &= ~8;
				}
			}
		}
	}
}



void CChaosCastle::ProcState_PlayEnd(int iChaosCastleIndex)
{
	int iTICK_MSEC = GetTickCount() - this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT;

	if ( iTICK_MSEC >= 1000 )
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC -= iTICK_MSEC;
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TICK_COUNT = GetTickCount();
		this->CheckUserInDieTile(iChaosCastleIndex);

		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= 30000 && this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC > 0 && this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_MSG_BEFORE_QUIT == false)
		{
			this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_MSG_BEFORE_QUIT = true;

			PMSG_SET_DEVILSQUARE pMsg;

			PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
			pMsg.Type = 13;

			this->SendChaosCastleAnyMsg((BYTE *)&pMsg, sizeof(pMsg), iChaosCastleIndex);
		}

	}

	if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC <= 0 )
	{
		this->SetState(iChaosCastleIndex, CC_STATE_CLOSED);
	}
}



void CChaosCastle::SetState(int iChaosCastleIndex, int iCC_STATE)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( iCC_STATE < CC_STATE_NONE || iCC_STATE > CC_STATE_PLAYEND )
	{
		return;
	}

	this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_STATE = iCC_STATE;

	switch ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_STATE )
	{
		case CC_STATE_NONE:
			this->SetState_None(iChaosCastleIndex);
			break;

		case CC_STATE_CLOSED:
			this->SetState_Closed(iChaosCastleIndex);
			break;

		case CC_STATE_PLAYING:
			this->SetState_Playing(iChaosCastleIndex);
			break;

		case CC_STATE_PLAYEND:
			this->SetState_PlayEnd(iChaosCastleIndex);
	}
	
}



void CChaosCastle::SetState_None(int iChaosCastleIndex)
{
	return;
}



void CChaosCastle::SetState_Closed(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	this->SendNoticeState(iChaosCastleIndex, 7);
	this->ClearChaosCastleData(iChaosCastleIndex);
	this->ClearMonster(iChaosCastleIndex);

	for ( int n=g_ConfigRead.server.GetObjectStartUserIndex();n<g_ConfigRead.server.GetObjectMax();n++)
	{
		if ( gObj[n].MapNumber == this->GetChaosCastleMapNumber(iChaosCastleIndex) )
		{
			if ( gObj[n].Connected > PLAYER_LOGGED )
			{
				if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
				{
					this->GD_CountAndDeleteRewardItem(n);	// dump 14036501A
					gObjMoveGate(n, 333);
				}

				else
				{
					gObjMoveGate(n, 22);
					g_EventMapPoint.ResetPoint(&gObj[n]);	// dump SetState_Closed
				}
			}
		}
	}

	this->SafetyCastleZone(iChaosCastleIndex);
	this->SetMapAttrFill(iChaosCastleIndex);
	this->CheckSync(iChaosCastleIndex);

	g_Log.Add("[Chaos Castle] (%d) SetState CLOSED", iChaosCastleIndex+1);
}



void CChaosCastle::SetState_Playing(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( iChaosCastleIndex == 0 )	// dump 140365133: the Chaos Castle of the group began
	{
		g_EventMapPoint.GDSendEventMapNotice(EVENTMAP_STATE_CHAOSCASTLE, NULL, 0xFF);
	}

	this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_CAN_ENTER = false;
	this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC = this->m_iCC_TIME_MIN_PLAY * 60 * 1000;
	this->SendCastleZoneSafetyInfo(iChaosCastleIndex, true);

	if ( this->CheckCanStartPlay(iChaosCastleIndex) == false )
	{
		this->PlayFailedRollBack(iChaosCastleIndex);
		g_Log.Add("[Chaos Castle] (%d) Failed to Start Chaos Castle : Lack of User", iChaosCastleIndex +1 );
		this->SetState_Closed(iChaosCastleIndex);
	}
	else
	{
		// dump: the entry count goes up at the quest start (ProcState_Playing 14036391B), not here
		g_Log.Add("[Chaos Castle] (%d) SetState PLAYING", iChaosCastleIndex + 1 );
	}
}



void CChaosCastle::SetState_PlayEnd(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	this->SendNoticeState(iChaosCastleIndex, 7);
	this->ClearMonster(iChaosCastleIndex);
	this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_CAN_ENTER = false;
	this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC = this->m_iCC_TIME_MIN_REST * 60 * 1000;

	g_Log.Add("[Chaos Castle] (%d) SetState PLAYEND", iChaosCastleIndex+1);

}



void CChaosCastle::ClearChaosCastleData(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	this->m_stChaosCastleData[iChaosCastleIndex].Clear();

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++ )
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleIndex = -1;
			gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleSubIndex = -1;
			gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_iChaosCastleBlowTime = 0;
			gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cKillUserCount = 0;
			gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cKillMonsterCount = 0;
		}

		this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].Clear();
	}
}



void CChaosCastle::ClearMonster(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	for ( int n=0;n<g_ConfigRead.server.GetObjectMaxMonster();n++)
	{
		if ( gObj[n].MapNumber == this->GetChaosCastleMapNumber(iChaosCastleIndex))
		{
			gObjDel(n);
		}
	}
}



int  CChaosCastle::SetMonster(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return -1;
	}

	int iNOW_ADDED_MONSTER_COUNT = 0;
	int iMAX_ADDABLE_MONSTER_COUNT = MAX_CC_MONSTERS - this->GetCurPlayUser(iChaosCastleIndex);
	int result;

	if ( iMAX_ADDABLE_MONSTER_COUNT < 0 )
	{
		iMAX_ADDABLE_MONSTER_COUNT = 0;
	}

	for (int n = 0; n < this->m_iCC_MOB_CNT_SCRIPT[iChaosCastleIndex] && iNOW_ADDED_MONSTER_COUNT < iMAX_ADDABLE_MONSTER_COUNT; n++)
	{
		if ( CC_MAP_RANGE(this->m_CCMP[iChaosCastleIndex][n].m_MapNumber) != FALSE )
		{
			int iMonsterIndex = this->m_CCMP[iChaosCastleIndex][n].m_Type;
			BYTE btMapNumber = this->m_CCMP[iChaosCastleIndex][n].m_MapNumber;
			BYTE btChaosCastleIndex = this->GetChaosCastleIndex(btMapNumber);

			if ( btChaosCastleIndex != iChaosCastleIndex )
			{
				continue;
			}

			result = gObjAddMonster(btMapNumber);

			if ( result >= 0 )
			{
				gObj[result].m_PosNum = n;
				gObj[result].X = this->m_CCMP[iChaosCastleIndex][n].m_X;
				gObj[result].Y = this->m_CCMP[iChaosCastleIndex][n].m_Y;
				gObj[result].MapNumber = this->m_CCMP[iChaosCastleIndex][n].m_MapNumber;
				gObj[result].TX = gObj[result].X;
				gObj[result].TY = gObj[result].Y;
				gObj[result].m_OldX = gObj[result].X;
				gObj[result].m_OldY = gObj[result].Y;
				gObj[result].Dir = this->m_CCMP[iChaosCastleIndex][n].m_Dir;
				gObj[result].StartX = gObj[result].X;
				gObj[result].StartY = gObj[result].Y;
				gObjSetMonster(result, iMonsterIndex);
				gObj[result].MaxRegenTime = 0;
				gObj[result].m_cChaosCastleIndex = btChaosCastleIndex;
				gObj[result].Dir = rand() % 8;
				iNOW_ADDED_MONSTER_COUNT++;
				this->AddMonsterList(iChaosCastleIndex, result);
			}
		}
	}

	return iNOW_ADDED_MONSTER_COUNT;
}



void CChaosCastle::AddMonsterList(int iChaosCastleIndex, int iMonsterIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	for ( int iMON =0;iMON<MAX_CC_MONSTERS;iMON++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON] == -1 )
		{
			InterlockedExchange((LPLONG)&this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON], iMonsterIndex);
			break;
		}
	}
}



void CChaosCastle::DelMonsterList(int iChaosCastleIndex, int iMonsterIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	g_Log.Add("[Chaos Castle][Bug Tracer] MONSTER DEL (%d) Count(%d) : ENTER - Index(%d)",
		iChaosCastleIndex+1, this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT, iMonsterIndex);

	for ( int iMON =0;iMON<MAX_CC_MONSTERS;iMON++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON] == iMonsterIndex )
		{
			InterlockedExchange(&this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON], -1);
			break;
		}
	}

	InterlockedDecrement(&this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT);

	if ( this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT < 0 )
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT = 0;
	}

	g_Log.Add("[Chaos Castle][Bug Tracer] MONSTER DEL (%d) Count(%d) : OUT - Index(%d)",
		iChaosCastleIndex+1, this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT, iMonsterIndex);
}



int  CChaosCastle::GetMonsterListCount(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return -1;
	}

	int iAliveMonsterCount = 0;

	for ( int i=0;i<MAX_CHAOSCASTLE_MONSTER;i++) //loc3
	{
		if(this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[i] == -1)
		{
			continue;
		}

		int CC_MONSTER_COUNT = this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[i]; //loc4
					
		if ( ((CC_MONSTER_COUNT<0)?FALSE:(CC_MONSTER_COUNT>g_ConfigRead.server.GetObjectMaxMonster()-1)?FALSE:TRUE) == FALSE )
		{
			this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[i] = -1;
			continue;
		}

		if(gObj[CC_MONSTER_COUNT].Life > 0.0f)
		{
			if(CC_MAP_RANGE(gObj[CC_MONSTER_COUNT].MapNumber) != FALSE)
			{
				if(gObj[CC_MONSTER_COUNT].Connected > 0)
				{
					iAliveMonsterCount++;
				}
			}
		}
	}
	
	return iAliveMonsterCount;
}



void CChaosCastle::SetItemsToMonster(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	int iMAX_MONSTER = this->GetMonsterListCount(iChaosCastleIndex);

	if ( iMAX_MONSTER <= 0 )
	{
		return;
	}

	std::map<int, _MONSTER_ITEM_DROP>::iterator it;
	_MONSTER_ITEM_DROP MID;

	if (g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE)
	{
		for ( int iA = 0;iA < MAX_CC_MONSTER_DROP_ITEM ; iA++)
		{
			for ( int iB=0; iB< ::g_iChaosCastle_MonsterItems[iChaosCastleIndex][iA][1] ; iB++)
			{
				for ( int iC=0;iC<200;iC++)	// Try 200 times
				{
					int iMONSTER_INDEX = this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[rand() % iMAX_MONSTER];
					it = this->m_stChaosCastleData[iChaosCastleIndex].m_mapMonsterItemList.find(iMONSTER_INDEX);

					if ( it == this->m_stChaosCastleData[iChaosCastleIndex].m_mapMonsterItemList.end() )
					{
						MID.m_iIndex = iMONSTER_INDEX;
						MID.m_iItemKind = ::g_iChaosCastle_MonsterItems[iChaosCastleIndex][iA][0];
						this->m_stChaosCastleData[iChaosCastleIndex].m_mapMonsterItemList.insert( std::pair<int,_MONSTER_ITEM_DROP>(iMONSTER_INDEX, MID) );
						break;
					}
				}
			}
		}
	}

	else
	{
		for ( int iB=0; iB < g_iChaosCastle_MonsterItems_UBF[iChaosCastleIndex][1] ; iB++)
		{
			for ( int iC=0;iC<200;iC++)	// Try 200 times
			{
				int iMONSTER_INDEX = this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[rand() % iMAX_MONSTER];
				it = this->m_stChaosCastleData[iChaosCastleIndex].m_mapMonsterItemList.find(iMONSTER_INDEX);

				if ( it == this->m_stChaosCastleData[iChaosCastleIndex].m_mapMonsterItemList.end() )
				{
					MID.m_iIndex = iMONSTER_INDEX;
					MID.m_iItemKind = ::g_iChaosCastle_MonsterItems_UBF[iChaosCastleIndex][0];
					this->m_stChaosCastleData[iChaosCastleIndex].m_mapMonsterItemList.insert( std::pair<int,_MONSTER_ITEM_DROP>(iMONSTER_INDEX, MID) );
					break;
				}
			}
		}
	}
}



void CChaosCastle::SearchNDropMonsterItem(int iChaosCastleIndex, int iMonsterIndex, int iMaxHitUserIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( ObjectMaxRange(iMonsterIndex) == FALSE )
	{
		return;
	}

	if ( ObjectMaxRange(iMaxHitUserIndex) == FALSE )
	{
		return;
	}

	std::map<int, _MONSTER_ITEM_DROP>::iterator it = this->m_stChaosCastleData[iChaosCastleIndex].m_mapMonsterItemList.find(iMonsterIndex);

	if ( it == this->m_stChaosCastleData[iChaosCastleIndex].m_mapMonsterItemList.end() )
	{
		return;
	}

	_MONSTER_ITEM_DROP MID = it->second;
	int iType = MID.m_iItemKind;
	int iLevel = 0;
	
	if ( iType == ITEMGET(13,15) ) // Fruit
	{
		iLevel = rand()%4;
	}

	::ItemSerialCreateSend(gObj[iMaxHitUserIndex].m_Index, gObj[iMaxHitUserIndex].MapNumber, gObj[iMaxHitUserIndex].X,
		gObj[iMaxHitUserIndex].Y, iType, iLevel, 0, 0, 0, 0, iMaxHitUserIndex, 0, 0, 0, 0, 0);

	if ( ObjectMaxRange(iMaxHitUserIndex) != FALSE )
	{
		g_Log.Add("[Chaos Castle] (%d) Monster Dropped ChaosCastle Item To [%s][%s] (Item:%s)",
			iChaosCastleIndex+1, gObj[iMaxHitUserIndex].AccountID, gObj[iMaxHitUserIndex].Name,
			ItemAttribute[iType].Name);
	}
}



void CChaosCastle::SendAllUserAnyMsg(LPBYTE lpMsg, int iSize)
{
	for ( int i=g_ConfigRead.server.GetObjectStartUserIndex();i<g_ConfigRead.server.GetObjectMax();i++)
	{
		if ( gObj[i].Connected == PLAYER_PLAYING )
		{
			if ( gObj[i].Type == OBJ_USER )
			{
				if ( DG_MAP_RANGE(gObj[i].MapNumber) == FALSE )
				{
					IOCP.DataSend(i, lpMsg, iSize);
				}
			}
		}
	}
}



void CChaosCastle::SendAllUserNoticeLang(NOTICE_LANG * lpNotice)
{
	for ( int i=g_ConfigRead.server.GetObjectStartUserIndex();i<g_ConfigRead.server.GetObjectMax();i++)
	{
		if ( gObj[i].Connected == PLAYER_PLAYING && gObj[i].Type == OBJ_USER && DG_MAP_RANGE(gObj[i].MapNumber) == FALSE )
		{
			TNotice::SendNoticeLangToUser(i, lpNotice);
		}
	}
}

void CChaosCastle::SendChaosCastleNoticeLang(NOTICE_LANG * lpNotice, int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		int iIndex = this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex;

		if ( iIndex != -1 && gObjIsConnected(iIndex) != FALSE && gObj[iIndex].m_cChaosCastleIndex != -1 && gObj[iIndex].m_cChaosCastleSubIndex != -1 )
		{
			TNotice::SendNoticeLangToUser(iIndex, lpNotice);
		}
	}
}

void CChaosCastle::SendChaosCastleAnyMsg(LPBYTE lpMsg, int iSize, int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			if ( gObjIsConnected(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex) != FALSE )
			{
				if ( gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleIndex != -1 && gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleSubIndex != -1 )
				{
					IOCP.DataSend(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, lpMsg, iSize);
				}
			}
		}
	}
}



void CChaosCastle::SendNoticeMessage(int iChaosCastleIndex, LPSTR lpszMSG)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	PMSG_NOTICE pNotice;
	TNotice::MakeNoticeMsgEx((TNotice *)&pNotice, 0, lpszMSG);

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			if ( gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].Connected > PLAYER_LOGGED )
			{
				if ( gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleIndex != -1 && gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleSubIndex != -1 )
				{
					IOCP.DataSend(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, (UCHAR*)&pNotice, pNotice.h.size);
				}
			}
		}
	}

}



void CChaosCastle::SendNoticeState(int iChaosCastleIndex, int iPlayState)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	PMSG_STATEBLOODCASTLE pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x9B, sizeof(PMSG_STATEBLOODCASTLE));
	pMsg.btPlayState = iPlayState;
	pMsg.wRemainSec = this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC / 1000;
	pMsg.wMaxKillMonster = this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_FIRST_USER_COUNT + this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_FIRST_MONSTER_COUNT;
	pMsg.wCurKillMonster = this->GetCurPlayUser(iChaosCastleIndex) + this->GetMonsterListCount(iChaosCastleIndex);
	pMsg.wUserHaveWeapon = -1;
	pMsg.btWeaponNum = -1;

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			if ( gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].Connected > PLAYER_LOGGED )
			{
				if ( gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleIndex != -1 && gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleSubIndex != -1 )
				{
					IOCP.DataSend(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, (UCHAR*)&pMsg, pMsg.h.size);

					if (iPlayState == 7)
					{
						if (m_stChaosCastleData[iChaosCastleIndex].m_lCC_CURRENT_MONSTER_COUNT == 0)
						{
						}
					}
				}
			}
		}
	}
}



void CChaosCastle::SendWinMessage(int iChaosCastleIndex, int iWinnerIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( ObjectMaxRange(iWinnerIndex) == FALSE )
	{
		return;
	}

	g_MuQuest.Event(iWinnerIndex, -1, MUQUEST_KIND_CC_CLEAR, 0);

	int iChaosCastleSubIndex = gObj[iWinnerIndex].m_cChaosCastleSubIndex;

	if ( CC_SUB_FLOOR_RANGE(iChaosCastleSubIndex) == FALSE )
	{
		return;
	}

	if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_bSendQuitMsg == true )
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		this->GD_Req_Save_KillPoint_UBF(iWinnerIndex, gObj[iWinnerIndex].Name, 
			3 * gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cKillUserCount + 2 * gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cKillMonsterCount + 50,
			iChaosCastleIndex);
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		this->RewardUserKillPointUBF(iChaosCastleIndex, iChaosCastleSubIndex, 1);
		this->GD_CountAndDeleteRewardItem(iWinnerIndex);	// dump 140366B39
	}

	else
	{
		this->RewardUserEXP(iChaosCastleIndex, gObj[iWinnerIndex].m_cChaosCastleSubIndex, true );
	}

	GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[iWinnerIndex].m_iLangID,128), iWinnerIndex, 1);
	this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_bSendQuitMsg = true;
}



void CChaosCastle::SendFailMessage(int iChaosCastleIndex, int iLoserIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( ObjectMaxRange(iLoserIndex) == FALSE )
	{
		return;
	}

	int iChaosCastleSubIndex = gObj[iLoserIndex].m_cChaosCastleSubIndex;

	if ( CC_SUB_FLOOR_RANGE(iChaosCastleSubIndex) == FALSE )
	{
		return;
	}

	if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_bSendQuitMsg == true )
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		this->GD_Req_Save_KillPoint_UBF(iLoserIndex, gObj[iLoserIndex].Name, 
			3 * gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cKillUserCount + 2 * gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cKillMonsterCount + 50,
			iChaosCastleIndex);
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		this->RewardUserKillPointUBF(iChaosCastleIndex, iChaosCastleSubIndex, 0);
		this->GD_CountAndDeleteRewardItem(iLoserIndex);	// dump 140366CB9
	}

	else
	{
		this->RewardUserEXP(iChaosCastleIndex, gObj[iLoserIndex].m_cChaosCastleSubIndex, false );
	}

	this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_bSendQuitMsg = true;
}



void CChaosCastle::SendAllLoserFailMessage(int iChaosCastleIndex, int iWinnerIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	if ( ObjectMaxRange(iWinnerIndex) == FALSE && iWinnerIndex != -1)	
	{
		return;
	}

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != iWinnerIndex )
			{
				if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_bSendQuitMsg == false )
				{
					if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
					{
						int iChaosCastleSubIndex = gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleSubIndex;

						this->GD_Req_Save_KillPoint_UBF(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex, gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].Name, 
							3 * gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cKillUserCount + 2 * gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cKillMonsterCount + 50,
							iChaosCastleIndex);

						this->GD_CountAndDeleteRewardItem(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex);	// dump 140366DEA
					}

					if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
					{
						this->RewardUserKillPointUBF(iChaosCastleIndex, gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleSubIndex, 0);
					}

					else
					{
						this->RewardUserEXP(iChaosCastleIndex, gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_cChaosCastleSubIndex, false);
					}

					// S22 IGC.GameServer_R_dump.exe sub_140366D10 (140366E2E..140366E41): the MuQuest Chaos Castle objective (kind 10)
					// goes on for the losers too (sub_14045C9C0)
					g_MuQuest.Event(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, -1, MUQUEST_KIND_CC_CLEAR, 0);

					GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_iLangID,129), this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, 1);
					this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_bSendQuitMsg = true;
				}
			}
		}
	}
}



// S22 IGC.GameServer_R_dump.exe sub_140366EB0: take an existing
// reservation, retaining its original reset behavior. A recycled object index
// is not an already-admitted user unless the stored account/name also match.
int CChaosCastle::EnterUserChaosCastle(int iChaosCastleIndex, int iUserIndex)
{
	if(CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE || ObjectMaxRange(iUserIndex) == false)
	{
		return -1;
	}

	LPOBJ lpObj = &gObj[iUserIndex];
	_CHAOSCASTLE_DATA* lpData = &this->m_stChaosCastleData[iChaosCastleIndex];
	int iRET_VAL = -1;

	EnterCriticalSection(&lpData->m_critUserData);

	for(int i = 0; i < MAX_CHAOSCASTLE_USER; i++)
	{
		_CHAOSCASTLE_USER* lpUser = &lpData->m_UserData[i];

		if(lpUser->m_iIndex != -1)
		{
			if(lpUser->m_iIndex == iUserIndex && memcmp(lpUser->m_szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN) == 0 && memcmp(lpUser->m_szName, lpObj->Name, MAX_ACCOUNT_LEN) == 0)
			{
				iRET_VAL = i;
				break;
			}

			continue;
		}

		if(lpUser->m_iReserveState == CC_RESERVE_WAITING && strcmp(lpUser->m_szAccountID, lpObj->AccountID) == 0 && strcmp(lpUser->m_szName, lpObj->Name) == 0)
		{
			lpUser->m_iReserveState = CC_RESERVE_TAKEN;
			lpUser->m_i64ReserveTick = 0;
			lpUser->m_iIndex = iUserIndex;
			lpUser->m_iEXP = 0;
			lpUser->m_iScore = 0;
			lpUser->m_iUserState = 0;
			lpUser->m_bSendQuitMsg = false;

			lpData->m_iCC_ENTERED_USER++;

			if(lpData->m_iCC_ENTERED_USER > MAX_CHAOSCASTLE_USER)
			{
				lpData->m_iCC_ENTERED_USER = MAX_CHAOSCASTLE_USER;
			}

			iRET_VAL = i;
			break;
		}
	}

	LeaveCriticalSection(&lpData->m_critUserData);

	return iRET_VAL;
}

// S22 IGC.GameServer_R_dump.exe sub_14036A940: retain the two-pass
// reservation. Recognize both waiting and entered account/name to avoid
// allocating another place for an identity already admitted.
bool CChaosCastle::ReserveEnter(int iChaosCastleIndex, char* szAccountID, char* szName)
{
	if(CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE)
	{
		return false;
	}

	_CHAOSCASTLE_DATA* lpData = &this->m_stChaosCastleData[iChaosCastleIndex];
	bool bResult = false;

	EnterCriticalSection(&lpData->m_critUserData);

	for(int i = 0; i < MAX_CHAOSCASTLE_USER; i++)
	{
		_CHAOSCASTLE_USER* lpUser = &lpData->m_UserData[i];

		if(strcmp(lpUser->m_szAccountID, szAccountID) == 0 && strcmp(lpUser->m_szName, szName) == 0)
		{
			bResult = true;
			break;
		}
	}

	for(int i = 0; i < MAX_CHAOSCASTLE_USER && bResult == false; i++)
	{
		_CHAOSCASTLE_USER* lpUser = &lpData->m_UserData[i];

		if(lpUser->m_iReserveState != CC_RESERVE_FREE || lpUser->m_iIndex != -1)
		{
			continue;
		}

		lpUser->m_iReserveState = CC_RESERVE_WAITING;
		lpUser->m_i64ReserveTick = GetTickCount64();
		memcpy(lpUser->m_szAccountID, szAccountID, MAX_ACCOUNT_LEN);
		lpUser->m_szAccountID[MAX_ACCOUNT_LEN] = 0;
		memcpy(lpUser->m_szName, szName, MAX_ACCOUNT_LEN);
		lpUser->m_szName[MAX_ACCOUNT_LEN] = 0;
		bResult = true;
	}

	LeaveCriticalSection(&lpData->m_critUserData);

	return bResult;
}

// S22 IGC.GameServer_R_dump.exe sub_140367060: retain the owner
// slot cleanup and30-second reservation expiry. Validate the current index and
// stored account/name; an unrelated user on the same map cannot keep its slot.
void CChaosCastle::CheckUsersOnConnect(int iChaosCastleIndex)
{
	if(CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE)
	{
		return;
	}

	_CHAOSCASTLE_DATA* lpData = &this->m_stChaosCastleData[iChaosCastleIndex];
	int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

	EnterCriticalSection(&lpData->m_critUserData);

	for(int i = 0; i < MAX_CHAOSCASTLE_USER; i++)
	{
		_CHAOSCASTLE_USER* lpUser = &lpData->m_UserData[i];

		if(lpUser->m_iIndex != -1)
		{
			bool bCurrent = false;
			if(ObjectMaxRange(lpUser->m_iIndex) != FALSE && gObjIsConnected(lpUser->m_iIndex) != FALSE)
			{
				LPOBJ lpUserObj = &gObj[lpUser->m_iIndex];
				bCurrent = lpUserObj->Type == OBJ_USER && lpUserObj->MapNumber == iMapNumber && memcmp(lpUserObj->AccountID, lpUser->m_szAccountID, MAX_ACCOUNT_LEN) == 0 && memcmp(lpUserObj->Name, lpUser->m_szName, MAX_ACCOUNT_LEN) == 0;
			}
			if(bCurrent == false)
			{
				lpUser->Clear();
				lpData->m_iCC_ENTERED_USER--;

				if(lpData->m_iCC_ENTERED_USER < 0)
				{
					lpData->m_iCC_ENTERED_USER = 0;
				}
			}
		}
		else if(lpUser->m_iReserveState == CC_RESERVE_WAITING && GetTickCount64() - lpUser->m_i64ReserveTick >= 30000)
		{
			lpUser->ClearReserve();
		}
	}

	LeaveCriticalSection(&lpData->m_critUserData);
}



int  CChaosCastle::LeaveUserChaosCastle(int iChaosCastleIndex, int iUserIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return -1;
	}

	int iRET_VAL = -1;

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex == iUserIndex )
		{
			iRET_VAL = iUserIndex;	// #error Instead of iUserIndex put i
			this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex = -1;
			this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iEXP = 0;
			this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iScore = 0;
			this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iUserState = 0;
			this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_bSendQuitMsg = false;
			this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].ClearReserve();	// S22: the place is free again (dump 140367110)
			this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_ENTERED_USER--;
	
			if ( this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_ENTERED_USER < 0)
			{
				this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_ENTERED_USER = 0;
			}

			break;
		}
	}

	return iRET_VAL;
}



void CChaosCastle::AddFallUser(int iChaosCastleIndex, int iUserIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return;
	}

	for ( int iFALL=0;iFALL<MAX_CHAOSCASTLE_USER;iFALL++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_lFallUser[iFALL] == -1 )
		{
			InterlockedExchange(&this->m_stChaosCastleData[iChaosCastleIndex].m_lFallUser[iFALL], iUserIndex);
			break;
		}
	}
}



// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_140670B20/sub_140683D70: event deaths write the QWORD regen clock consumed by the common lifecycle.
void CChaosCastle::ProcessFallUser(int iChaosCastleIndex)
{
	if (CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE)
	{
		return;
	}

	for (int iFALL = 0; iFALL < MAX_CHAOSCASTLE_USER; iFALL++)
	{
		if (this->m_stChaosCastleData[iChaosCastleIndex].m_lFallUser[iFALL] != -1)
		{
			int iFALL_INDEX = this->m_stChaosCastleData[iChaosCastleIndex].m_lFallUser[iFALL];
			InterlockedExchange(&this->m_stChaosCastleData[iChaosCastleIndex].m_lFallUser[iFALL], -1);

			if (ObjectMaxRange(iFALL_INDEX) == FALSE)
			{
				continue;
			}

			LPOBJ lpUser = &gObj[iFALL_INDEX];

			if ((lpUser->MapNumber) == this->GetChaosCastleMapNumber(iChaosCastleIndex) && gObjIsConnected(iFALL_INDEX) && lpUser->Life > 0)
			{
				lpUser->Life = 0;
				lpUser->m_State = 4;
				lpUser->KillerType = 1;
				lpUser->RegenTime = GetTickCount64();
				lpUser->DieRegen = 1;
				lpUser->PathCount = 0;

				GSProtocol.GCDiePlayerSend(lpUser, lpUser->m_Index, 0, 0);

				// dump 140367351..14036736D: the fallen user gets the fail message (and its reward) at once
				this->SendFailMessage(this->GetChaosCastleIndex(lpUser->MapNumber), iFALL_INDEX);
			}
		}
	}
}



void CChaosCastle::SetUserState(int iUserIndex, int iState)
{
	if ( !ObjectMaxRange(iUserIndex))
		return;

	int iChaosCastleIndex = gObj[iUserIndex].m_cChaosCastleIndex;
	int iChaosCastleSubIndex = gObj[iUserIndex].m_cChaosCastleSubIndex;

	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return;

	if ( CC_SUB_FLOOR_RANGE(iChaosCastleSubIndex) == FALSE )
		return;

	switch ( iState )
	{
		case 0:
			this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iUserState = 0;
			break;
		case 1:
			this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iUserState = 1;
	}
}



// S22 IGC.GameServer_R_dump.exe sub_140367420: signed64 input, native
// pre-bonus clamp and INT32 result. Apply rates once, retain the internal64
// remainder and send EXP after normal completion instead of the skipped tail.
int CChaosCastle::CalcSendRewardEXP(int iUserIndex, INT64 iEXP, int iKILLCOUNT_USER, int iKILLCOUNT_MONSTER)
{
	if(iEXP <= 0 || ObjectMaxRange(iUserIndex) == FALSE || gObjIsConnected(iUserIndex) == FALSE)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[iUserIndex];
	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || CC_FLOOR_RANGE(lpObj->m_cChaosCastleIndex) == FALSE)
	{
		return 0;
	}
	UINT64 ui64Experience = iEXP;
	if(g_CrywolfSync.GetOccupationState() == 1 && g_CrywolfSync.GetApplyPenalty() == TRUE)
	{
		ui64Experience = ui64Experience * g_CrywolfSync.GetGettingExpPenaltyRate() / 100;
	}
	bool bMaster = g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true;
	UINT64 ui64Current = bMaster ? lpObj->m_PlayerData->MasterExperience : lpObj->m_PlayerData->Experience;
	UINT64 ui64Next = bMaster ? lpObj->m_PlayerData->MasterNextExp : lpObj->m_PlayerData->NextExp;
	// Preserve native pre-bonus clamp, expressing the sum without UINT64 wrap.
	if(ui64Experience > ui64Current && ui64Experience - ui64Current > ui64Next)
	{
		ui64Experience = ui64Next;
	}
	CheckItemOptForGetExpExRenewal(lpObj, NULL, ui64Experience, 0, true);
	ui64Experience = (UINT64)((float)ui64Experience * this->GetExperienceBonus(lpObj->m_cChaosCastleIndex));
	UINT64 ui64Reward = ui64Experience;
	while(ui64Experience > 0)
	{
		UINT64 ui64Remaining = this->LevelUp(iUserIndex, ui64Experience);
		if(ui64Remaining >= ui64Experience)
		{
			break;
		}
		ui64Experience = ui64Remaining;
	}
	// Native early return skipped this notification when the remainder became0.
	GSProtocol.GCKillPlayerExpSend(iUserIndex, (WORD)-1, ui64Reward, 0, 0);
	return (int)ui64Reward;
}



// main 1.21.28.0: the castle goes by the total level alone (Text(kor) 2448..2454 "7    1700 ~", 6474 "You will be automatically entered at a
// level appropriate for your level", EventMapLevel.txt). The 9.5 rule that sent every 3rd class to castle 7 left the castles 2..6 empty
int  CChaosCastle::GetUserLevelToEnter(int iUserIndex)
{
	if (!gObjIsConnected(iUserIndex))
		return -1;

	int iENTER_LEVEL = -1;

	for (int i = 0; i < MAX_CHAOSCASTLE_LEVEL; i++)
	{
		if (gObj[iUserIndex].Class == CLASS_DARKLORD ||
			gObj[iUserIndex].Class == CLASS_MAGUMSA ||
			gObj[iUserIndex].Class == CLASS_RAGEFIGHTER)
		{
			if (EventGetEntryLevel(&gObj[iUserIndex]) >= g_sttCHAOSCASTLE_LEVEL[i].iLOWER_BOUND_MAGUMSA &&
				EventGetEntryLevel(&gObj[iUserIndex]) <= g_sttCHAOSCASTLE_LEVEL[i].iUPPER_BOUND_MAGUMSA)
			{
				iENTER_LEVEL = i;
				break;
			}
		}
		else
		{
			if (EventGetEntryLevel(&gObj[iUserIndex]) >= g_sttCHAOSCASTLE_LEVEL[i].iLOWER_BOUND &&
				EventGetEntryLevel(&gObj[iUserIndex]) <= g_sttCHAOSCASTLE_LEVEL[i].iUPPER_BOUND)
			{
				iENTER_LEVEL = i;
				break;
			}
		}
	}

	return iENTER_LEVEL;
}



BOOL CChaosCastle::CheckUserEnterMoney(int iUserIndex, int iEnterLevel)
{
	if ( ObjectMaxRange(iUserIndex) == FALSE )
	{
		return FALSE;
	}

	if ( CC_FLOOR_RANGE(iEnterLevel) == FALSE )
	{
		return FALSE;
	}

	if ( gObj[iUserIndex].m_PlayerData->Money >= ::g_iChaosCastle_EnterCost[iEnterLevel] )
	{
		return TRUE;
	}

	return FALSE;
}



BOOL CChaosCastle::PayUserEnterMoney(int iUserIndex, int iEnterLevel)
{
	if ( ObjectMaxRange(iUserIndex) == FALSE )
	{
		return FALSE;
	}

	if ( CC_FLOOR_RANGE(iEnterLevel) == FALSE )
	{
		return FALSE;
	}

	if ( gObj[iUserIndex].m_PlayerData->Money >= ::g_iChaosCastle_EnterCost[iEnterLevel] )
	{
		gObj[iUserIndex].m_PlayerData->Money -= ::g_iChaosCastle_EnterCost[iEnterLevel];
		GSProtocol.GCMoneySend(iUserIndex, gObj[iUserIndex].m_PlayerData->Money);

		return TRUE;
	}

	return FALSE;
}



// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_140670B20/sub_140683D70: event deaths write the QWORD regen clock consumed by the common lifecycle.
void CChaosCastle::GiveUserDamage(int iUserIndex, int iDamage)
{
	if (ObjectMaxRange(iUserIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpUser = &gObj[iUserIndex];

	if (!gObjIsConnected(iUserIndex))
	{
		return;
	}

	if (lpUser->Life <= 0.0)
	{
		return;
	}

	PMSG_ATTACKRESULT pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, S2C_DAMAGE, sizeof(pResult)); // S22 28-byte layout (dump 1403677E0)
	pResult.NumberH = SET_NUMBERH(iUserIndex);
	pResult.NumberL = SET_NUMBERL(iUserIndex);
	pResult.Damage = iDamage;

	if (lpUser->Type == OBJ_USER)
	{
		IOCP.DataSend(iUserIndex, (LPBYTE)&pResult, pResult.h.size);
	}

	lpUser->Life -= iDamage;

	if (lpUser->Life <= 0.0)
	{
		lpUser->Life = 0;
		lpUser->m_State = 4;
		lpUser->KillerType = 1;
		lpUser->RegenTime = GetTickCount64();
		lpUser->DieRegen = 1;
		lpUser->PathCount = 0;

		GSProtocol.GCDiePlayerSend(lpUser, lpUser->m_Index, 0, 0);
	}
}



// S22 IGC.GameServer_R_dump.exe sub_140367930: level-up hooks and accounting.
// Original 140367C83 returns zero after a level and discards the remainder.
// Return the internal64 remainder to CalcSendRewardEXP; no wire format change.
UINT64 CChaosCastle::LevelUp(int iUserIndex, UINT64 iAddExp)
{
	if(ObjectMaxRange(iUserIndex) == FALSE)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[iUserIndex];
	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return 0;
	}

	if(g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj))
	{
		g_MasterLevelSkillTreeSystem.MasterLevelUp(lpObj, iAddExp, 0, "Chaos Castle");
		return 0;
	}

	UINT64 iLEFT_EXP = 0;

	g_Log.Add("[Chaos Castle] Experience : [%s][%s](%d) Experience: %I64u + %I64u",
			  lpObj->AccountID, lpObj->Name,
			  lpObj->Level, lpObj->m_PlayerData->Experience,
			  iAddExp);

	::gObjSetExpPetItem(iUserIndex, iAddExp);

	if(lpObj->Level >= g_ConfigRead.data.common.UserMaxLevel)
	{
		if(g_ConfigRead.data.common.MaxLevelReachedText == true) // Common.ini MaxLevelReachedText (dump CChaosCastle::LevelUp 140367A02)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 45), lpObj->m_Index, 1);
		}

		return 0;
	}

	if(iAddExp < (lpObj->m_PlayerData->NextExp > lpObj->m_PlayerData->Experience ? lpObj->m_PlayerData->NextExp - lpObj->m_PlayerData->Experience : 0))
	{
		lpObj->m_PlayerData->Experience += iAddExp;
	}
	else
	{
		iLEFT_EXP = iAddExp - (lpObj->m_PlayerData->NextExp > lpObj->m_PlayerData->Experience ? lpObj->m_PlayerData->NextExp - lpObj->m_PlayerData->Experience : 0);
		lpObj->m_PlayerData->Experience = lpObj->m_PlayerData->NextExp;
		lpObj->Level++;

		// dump 140367A84..140367AE0: the level up hooks of gObjLevelUp
		g_MuQuest.StartLevelQuests(lpObj);
		g_AnniversaryEvent.AddProgress(iUserIndex, -1, ANNIVERSARY_OBJ_NONE, -1);
		g_AnniversaryEvent.AddProgress(iUserIndex, -1, ANNIVERSARY_OBJ_LEVEL, -1);
		g_LevelUpCompensation.LevelUp(iUserIndex);
		g_SeasonPassMng.MissionProgress(iUserIndex, SEASONPASS_MISSION_LEVEL_UP, 1);

		if(g_ResetCommand.IsLevelUpPointBlocked(lpObj->m_PlayerData->m_iResets) == false) // dump 140367AE5: Common.ini [ResetCMD] BlockLevelUpPointAfterResetCount
		{
			lpObj->m_PlayerData->LevelUpPoint += g_ConfigRead.calc.LevelUpPoint[lpObj->Class]; // CalcCharacter.ini <class>LevelUpPoint

			if(lpObj->m_PlayerData->PlusStatQuestClear != false)
			{
				lpObj->m_PlayerData->LevelUpPoint++;

				g_Log.Add("[%s][%s] LevelUp PlusStatQuest Clear AddStat %d",
						  lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->LevelUpPoint);
			}
		}

		g_CMuunSystem.CheckMuunItemPlayerLevelRange(lpObj);		// dump 140367B7B (140559070)
		g_CMuunSystem.CheckMuunItemConditionLevelUp(lpObj);		// dump 140367B8A (140554940)
		g_MuQuest.Event(iUserIndex, -1, MUQUEST_KIND_LEVEL, 0); // dump 140367BA5 (14045C9C0)

		lpObj->MaxLife += DCInfo.DefClass[lpObj->Class].LevelLife;
		lpObj->MaxMana += DCInfo.DefClass[lpObj->Class].LevelMana;
		lpObj->Life = lpObj->MaxLife;
		lpObj->Mana = lpObj->MaxMana;
		gObjNextExpCal(lpObj);
		gObjSetBP(iUserIndex);
		GSProtocol.GCLevelUpMsgSend(lpObj->m_Index, 1);
		gObjCalcMaxLifePower(lpObj->m_Index);

		if(lpObj->m_PlayerData->ChangeUP >= 2) // dump 140367C41: C1 41:23 for a 3rd class character
		{
			g_MasterLevelSkillTreeSystem.SendMLData(lpObj);
		}
		g_Log.Add("Level Up [%s][%s][%d]", lpObj->AccountID, lpObj->Name, lpObj->Level);
	}

	return iLEFT_EXP;
}



int  CChaosCastle::GetCurrentWinUser(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return -1;
	}

	int iCC_SCORE = -1;
	int iCC_WINNER_INDEX = -1;

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			if ( gObjIsConnected(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex) == TRUE &&
				 gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].MapNumber == this->GetChaosCastleMapNumber(iChaosCastleIndex) &&	
				this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iUserState == 0 )
			{
				LPOBJ lpObj = &gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex];

				int iUSER_SCORE = lpObj->m_cKillUserCount + lpObj->m_cKillMonsterCount * 2;

				if ( iCC_SCORE < iUSER_SCORE )
				{
					iCC_SCORE = iUSER_SCORE;
					iCC_WINNER_INDEX = lpObj->m_Index;
				}
			}
		}
	}

	if ( iCC_WINNER_INDEX != -1 )
	{
		if ( gObj[iCC_WINNER_INDEX].m_cKillUserCount == 0 &&
			 gObj[iCC_WINNER_INDEX].m_cKillMonsterCount == 0 )
		{
			int iUSER_COUNT = this->GetCurPlayUser(iChaosCastleIndex);
			int iMONSTER_COUNT = this->GetMonsterListCount(iChaosCastleIndex);

			if ( iUSER_COUNT != 1 || iMONSTER_COUNT != 0 )
			{
				iCC_WINNER_INDEX = -1;
			}
		}
	}

	return iCC_WINNER_INDEX;
}

float CChaosCastle::GetExperienceBonus(int iChaosCastleIndex)
{
	return this->m_stChaosCastleData[iChaosCastleIndex].m_iCastleExperience;
}

int  CChaosCastle::CheckEnterLevel(int iIndex, int iLevel)
{
	if ( ObjectMaxRange(iIndex) == FALSE )
	{
		return 2;
	}

	if ( gObj[iIndex].Type != OBJ_USER || gObj[iIndex].Connected <= PLAYER_LOGGED )
	{
		return 2;
	}

	if ( gObj[iIndex].Class == CLASS_DARKLORD || gObj[iIndex].Class == CLASS_MAGUMSA || gObj[iIndex].Class == CLASS_RAGEFIGHTER )
	{
		if ( EventGetEntryLevel(&gObj[iIndex]) >= g_sttCHAOSCASTLE_LEVEL[iLevel-1].iLOWER_BOUND_MAGUMSA && EventGetEntryLevel(&gObj[iIndex]) <= g_sttCHAOSCASTLE_LEVEL[iLevel-1].iUPPER_BOUND_MAGUMSA )
		{
			return 0;
		}

		if ( EventGetEntryLevel(&gObj[iIndex]) < g_sttCHAOSCASTLE_LEVEL[iLevel-1].iLOWER_BOUND_MAGUMSA )
		{
			return -1;
		}

		if ( EventGetEntryLevel(&gObj[iIndex]) > g_sttCHAOSCASTLE_LEVEL[iLevel-1].iUPPER_BOUND_MAGUMSA )
		{
			return 1;
		}
	}
	else
	{
		if ( EventGetEntryLevel(&gObj[iIndex]) >= g_sttCHAOSCASTLE_LEVEL[iLevel-1].iLOWER_BOUND && EventGetEntryLevel(&gObj[iIndex]) <= g_sttCHAOSCASTLE_LEVEL[iLevel-1].iUPPER_BOUND )
		{
			return 0;
		}

		if ( EventGetEntryLevel(&gObj[iIndex]) < g_sttCHAOSCASTLE_LEVEL[iLevel-1].iLOWER_BOUND )
		{
			return -1;
		}

		if ( EventGetEntryLevel(&gObj[iIndex]) > g_sttCHAOSCASTLE_LEVEL[iLevel-1].iUPPER_BOUND )
		{
			return 1;
		}
	}

	return 2;
}




int  CChaosCastle::CheckEnterItem(int iIndex)
{
	int iITEM_LEVEL = 0;

	if ( ObjectMaxRange(iIndex) == FALSE )
	{
		return 0;
	}

	if ( gObj[iIndex].Type != OBJ_USER || gObj[iIndex].Connected <= PLAYER_LOGGED )
	{
		return 0;
	}

	for ( int x=0;x<MAIN_INVENTORY_SIZE;x++)
	{
		if ( gObj[iIndex].pInventory[x].IsItem() == TRUE )
		{
			if ( gObj[iIndex].pInventory[x].m_Type == ITEMGET(13,29) )
			{
				iITEM_LEVEL = gObj[iIndex].pInventory[x].m_Level;

				if ( CHECK_LIMIT(iITEM_LEVEL, MAX_CHAOSCASTLE_LEVEL+2) == FALSE )	// #error Change 2 to 1
				{
					iITEM_LEVEL = 0;

				}

				if ( iITEM_LEVEL != 0 )
				{
					return iITEM_LEVEL;
				}
			}
		}
	}

	return iITEM_LEVEL;
}



int  CChaosCastle::CheckPlayEnded(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return FALSE;
	}

	int iCUR_USER_COUNT = this->GetCurPlayUser(iChaosCastleIndex);
	int iCUR_MONSTER_COUNT = this->GetMonsterListCount(iChaosCastleIndex);

	if ( iCUR_USER_COUNT <= 0 )
	{
		return 2;
	}

	if ( iCUR_USER_COUNT == 1 && iCUR_MONSTER_COUNT <= 0)
	{
		return 1;
	}

	return 0;
}



bool CChaosCastle::CheckCanEnter(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return false;
	}

	return this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_CAN_ENTER;
}



bool CChaosCastle::CheckPlayStart(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return false;
	}

	return this->m_stChaosCastleData[iChaosCastleIndex].m_bCC_PLAY_START;
}



bool CChaosCastle::CheckCanStartPlay(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return false;
	}

	int iEnteredUser = this->GetCurPlayUser(iChaosCastleIndex);

	if ( iEnteredUser < this->m_iCC_MIN_USER_START )
	{
		g_Log.Add("[Chaos Castle] (%d) GetCurPlayUser() FAILED (UserCount:%d)", iChaosCastleIndex+1, iEnteredUser);

		return false;
	}

	return true;
}



int  CChaosCastle::GetCurrentState(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return -1;
	}

	return this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_STATE;
}



int  CChaosCastle::GetCurEnteredUser(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return -1;
	}

	return this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_ENTERED_USER;
}



int  CChaosCastle::GetCurPlayUser(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
	{
		return -1;
	}

	int iPlayUser = 0;

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			if ( gObjIsConnected(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex) == TRUE &&
				 gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].MapNumber == this->GetChaosCastleMapNumber(iChaosCastleIndex) )
			{
				iPlayUser++;
			}
		}
	}

	return iPlayUser;
}



/*typedef struct _SYSTEMTIME {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
}*/

int  CChaosCastle::GetRemainTime(int iChaosCastleIndex)
{
	int iREMAIN_MINUTE = 0;

	if ( this->GetCurrentState(iChaosCastleIndex) == 1 )
	{
		iREMAIN_MINUTE = this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC / 60000 - this->m_iCC_TIME_MIN_OPEN + 1;
	}
	else
	{
		if (EventScheduleHasDates(this->m_vtChaosCastleOpenTime))
		{
			int iRemainSec = 0, iStartHour = 0, iStartMinute = 0;

			if (EventScheduleFindNext(this->m_vtChaosCastleOpenTime, &CHAOSCASTLE_START_TIME::m_iHour, &CHAOSCASTLE_START_TIME::m_iMinute,
				0, iRemainSec, iStartHour, iStartMinute) == false)
			{
				return 0;
			}

			return iRemainSec / 60 + 1;
		}

		SYSTEMTIME sysTime;
		GetLocalTime(&sysTime);
		int iMIN_HOUR = 24;
		int iMIN_MINUTE = 60;
		BOOL bTIME_CHANGED = FALSE;
		std::vector<CHAOSCASTLE_START_TIME>::iterator it;

		for( it = this->m_vtChaosCastleOpenTime.begin();  it != this->m_vtChaosCastleOpenTime.end(); it++)
		{
			CHAOSCASTLE_START_TIME & pRET = *it;
			
			if ( (sysTime.wHour * 60 + sysTime.wMinute) < (pRET.m_iHour * 60 + pRET.m_iMinute))
			{
				if ( (iMIN_HOUR * 60 + iMIN_MINUTE) > (pRET.m_iHour * 60 + pRET.m_iMinute))
				{
					bTIME_CHANGED = 1;
					iMIN_HOUR = pRET.m_iHour;
					iMIN_MINUTE = pRET.m_iMinute;
				}
			}
		}

		
					
		if ( bTIME_CHANGED == 0 )
		{
			it = this->m_vtChaosCastleOpenTime.begin();
			iMIN_HOUR = 24;
			iMIN_MINUTE = 60;

			for( ;  it != this->m_vtChaosCastleOpenTime.end(); it++)
			{
				CHAOSCASTLE_START_TIME & pRET = *it;
			
				if ( (iMIN_HOUR * 60 + iMIN_MINUTE) > (pRET.m_iHour * 60 + pRET.m_iMinute))
				{
					bTIME_CHANGED = 2;
					iMIN_HOUR = pRET.m_iHour;
					iMIN_MINUTE = pRET.m_iMinute;
				}
			}
		}

		switch ( bTIME_CHANGED )
		{
			case 1:
				iREMAIN_MINUTE = (((iMIN_HOUR * 60 * 60 + iMIN_MINUTE * 60) - (sysTime.wHour * 60 * 60 + sysTime.wMinute * 60 + sysTime.wSecond))) /60 + 1;
				break;
			case 2:
				iREMAIN_MINUTE = ((((iMIN_HOUR + 24) * 60 * 60 + iMIN_MINUTE * 60) - (sysTime.wHour * 60 * 60 + sysTime.wMinute * 60 + sysTime.wSecond)) ) / 60 + 1;
				break;
			default:
				iREMAIN_MINUTE = -1;
				break;
		}
	}

	if ( iREMAIN_MINUTE < 0 )
		iREMAIN_MINUTE = 0;

	return iREMAIN_MINUTE;
}



int  CChaosCastle::GetCurrentRemainSec(int iChaosCastleIndex)
{
	return this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_REMAIN_MSEC / 1000;
}



BOOL CChaosCastle::ObjSetPosition(int iIndex, int iX, int iY)
{
	if ( !ObjectMaxRange(iIndex))
		return TRUE;

	LPOBJ lpObj = &gObj[iIndex];

	if (!MAX_MAP_RANGE(lpObj->MapNumber))
		return FALSE;

	if ( !CC_MAP_RANGE(lpObj->MapNumber))
		return FALSE;

	if ( lpObj->Teleport )
		return TRUE;

	BYTE btMapAttr = MapC[lpObj->MapNumber].GetAttr(iX, iY);

	if ( (btMapAttr&2) == 2 || (btMapAttr&4) == 4 )
		return FALSE;

	PMSG_POSISTION_SET pMove;

	pMove.h.c = 0xC1;
	pMove.h.headcode = S2C_POSITION_SET;
	pMove.h.size = sizeof(pMove);
	pMove.X = iX;
	pMove.Y = iY;

	lpObj->m_Rest = 0;

	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX,lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(iX,iY);

	lpObj->m_OldX = iX;
	lpObj->m_OldY = iY;

	lpObj->X = pMove.X;
	lpObj->Y = pMove.Y;

	PMSG_RECV_POSISTION_SET pMove2;

	PHeadSetB((LPBYTE)&pMove2, S2C_POSITION_SET, sizeof(pMove2));
	pMove2.NumberH = SET_NUMBERH(iIndex);
	pMove2.NumberL = SET_NUMBERL(iIndex);
	pMove2.X = pMove.X;
	pMove2.Y = pMove.Y;
	lpObj->TX = pMove.X;
	lpObj->TY = pMove.Y;

	CreateFrustrum(lpObj->X, lpObj->Y, iIndex);

	if ( lpObj->Type == OBJ_USER )
	{
		IOCP.DataSend(iIndex, (UCHAR *)&pMove2, pMove2.h.size);
	}

	GSProtocol.MsgSendV2(&gObj[iIndex], (UCHAR *)&pMove2, pMove2.h.size);

	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(lpObj->TX, lpObj->TY);

	lpObj->m_OldX = lpObj->TX;
	lpObj->m_OldY = lpObj->TY;

	return TRUE;
}




void CChaosCastle::SearchNBlowObjs(int iMapNumber, int iX, int iY)
{
	if ( !CC_MAP_RANGE(iMapNumber))
		return;

	if ( !CHECK_LIMIT(iX, 256) || !CHECK_LIMIT(iY, 256))
		return;

	int iMIN_X = iX-3;
	int iMAX_X = iX+3;
	int iMIN_Y = iY-3;
	int iMAX_Y = iY+3;

	if ( iMIN_X < 0 ) iMIN_X = 0;
	if ( iMIN_Y < 0 ) iMIN_Y = 0;
	if ( iMIN_X > 255 ) iMIN_X = 255;
	if ( iMIN_Y > 255 ) iMIN_Y = 255;
	
	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		int iChaosCastleIndex = this->GetChaosCastleIndex(iMapNumber);

		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex == -1 )
		{
			continue;
		}

		int iIndex = this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex;

		if ( gObj[iIndex].MapNumber == iMapNumber && gObj[iIndex].Connected > PLAYER_LOGGED )
		{
			if ( gObj[iIndex].X >= iMIN_X && gObj[iIndex].X <= iMAX_X &&
				 gObj[iIndex].Y >= iMIN_Y && gObj[iIndex].Y <= iMAX_Y )
			{
				this->BlowObjsFromPoint(gObj[iIndex].m_Index, iMapNumber, iX, iY);

				BYTE btMapAttr = MapC[iMapNumber].GetAttr(iX, iY)&0x08;

				if ( btMapAttr == 8 )
				{
					this->AddFallUser(iChaosCastleIndex, iIndex);

					g_Log.Add("[Chaos Castle] (%d) [%s][%s] User Dead In Chaos Castle : Fall from Castle (X:%d, Y:%d)",
						iChaosCastleIndex+1, gObj[iIndex].AccountID, gObj[iIndex].Name, iX, iY);
				}
			}
		}
	}
}



BOOL CChaosCastle::BlowObjsFromPoint(int iIndex, int iMapNumber, int& iX, int& iY)
{
	if ( !gObjIsConnected(iIndex))
		return FALSE;

	if ( !CHECK_LIMIT(iX, 256) || !CHECK_LIMIT(iY, 256))
		return FALSE;

	LPOBJ lpObj = &gObj[iIndex];

	if ( lpObj->DieRegen )
		return FALSE;

	if ( lpObj->Teleport )
		return FALSE;

	if ( lpObj->MapNumber != iMapNumber )
		return FALSE;

	int iOBJ_DIST = this->CalDistance(lpObj->X, lpObj->Y, iX, iY);

	if ( !CHECK_LIMIT(iOBJ_DIST, 4))
		return FALSE;

	int iSIGN_X = 1;
	int iSIGN_Y = 1;
	int iUX = lpObj->X;
	int iUY = lpObj->Y;

	if ( iUX > iX )
		iSIGN_X = 1;
	else if ( iUX < iX )
		iSIGN_X = -1;
	else
	{
		int iRND = rand() % 2;
		(!iRND)?iSIGN_X = 1:iSIGN_X = -1;
	}
		
	if ( iUY > iY )
		iSIGN_Y = 1;
	else if ( iUY < iY )
		iSIGN_Y = -1;
	else
	{
		int iRND = rand() % 2;
		(!iRND)?iSIGN_Y = 1:iSIGN_Y = -1;
	}

	BOOL bSuccessBlowOut = FALSE;

	for ( int iBLOWOUT_COUNT = 0;iBLOWOUT_COUNT < 5 ;iBLOWOUT_COUNT++)
	{
		int iBLOW_MIN = g_iChaosCastle_BlowOutDistance[iOBJ_DIST][0];
		int iBLOW_MAX = g_iChaosCastle_BlowOutDistance[iOBJ_DIST][1];
		int iBLOW_X = rand() % (iBLOW_MAX - iBLOW_MIN + 1) + iBLOW_MIN;
		int iBLOW_Y = rand() % (iBLOW_MAX - iBLOW_MIN + 1) + iBLOW_MIN;
		int iRND = rand() % 2;

		if ( iRND )
		{
			if ( iBLOW_X >= iBLOW_MAX )
			{
				iBLOW_X = iBLOW_MAX;
				iBLOW_Y = iBLOW_MIN + (rand() % 2 -1);

				if ( iBLOW_Y < 0 )
					iBLOW_Y = 0;
			}
		}
		else if ( iBLOW_Y >= iBLOW_MAX )
		{
			iBLOW_Y = iBLOW_MAX;
			iBLOW_X = iBLOW_MIN + (rand() % 2 -1);

			if ( iBLOW_X < 0 )
				iBLOW_X = 0;
		}

		int iTX = lpObj->X  + iBLOW_X * iSIGN_X;
		int iTY = lpObj->Y  + iBLOW_Y * iSIGN_Y;

		if ( iTX < 0 ) iTX = 0;
		if ( iTY < 0 ) iTY = 0;
		if ( iTX > 255 ) iTX = 255;
		if ( iTY > 255 ) iTY = 255;

		bSuccessBlowOut = this->ObjSetPosition(iIndex, iTX, iTY);
		
		if ( bSuccessBlowOut )
		{
			lpObj->m_iChaosCastleBlowTime = GetTickCount();
			iX = iTX;
			iY = iTY;

			this->GiveUserDamage(lpObj->m_Index, g_iChaosCastle_BlowOutDamage[iOBJ_DIST % 4]);
			break;
		}
	}

	return TRUE;
}





int  CChaosCastle::CalDistance(int iX1, int iY1, int iX2, int iY2)
{
	if ( iX1 == iX2 && iY1 == iY2 )
	{
		return 0;
	}

	float fTX = (float)(iX1 - iX2);
	float fTY = (float)(iY1 - iY2);

	return sqrt( (fTX * fTX) + (fTY * fTY) );
}


static const BYTE g_btCastleSafetyZoneMapXY[MAX_CHAOSCASTLE_LEVEL][4] =
{
	{23, 75, 44, 108},
	{23, 75, 44, 108},
	{23, 75, 44, 108},
	{23, 75, 44, 108},
	{23, 75, 44, 108},
	{23, 75, 44, 108},
	{23, 75, 44, 108}
};

static const BYTE g_btCastleCenterHollowZoneMapXY[MAX_CHAOSCASTLE_LEVEL][2][4] =
{
	{32, 84, 35, 87, 32, 96, 35, 99},
	{32, 84, 35, 87, 32, 96, 35, 99},
	{32, 84, 35, 87, 32, 96, 35, 99},
	{32, 84, 35, 87, 32, 96, 35, 99},
	{32, 84, 35, 87, 32, 96, 35, 99},
	{32, 84, 35, 87, 32, 96, 35, 99},
	{32, 84, 35, 87, 32, 96, 35, 99}
};

void CChaosCastle::SafetyCastleZone(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return ;

	int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

	if ( MapC[iMapNumber].m_attrbuf == NULL )	// terrain .att not loaded
	{
		return;
	}

	for ( int i=g_btCastleSafetyZoneMapXY[iChaosCastleIndex][0] ; i <= g_btCastleSafetyZoneMapXY[iChaosCastleIndex][2] ; i++ )
	{
		for(int j=g_btCastleSafetyZoneMapXY[iChaosCastleIndex][1] ; j <= g_btCastleSafetyZoneMapXY[iChaosCastleIndex][3] ; j++ )
		{
			MapC[iMapNumber].m_attrbuf[ j * 256 + i] |= 1;
		}
	}

	for ( int iHOLE_NUM = 0; iHOLE_NUM <2;iHOLE_NUM++)
	{
		for(int i=g_btCastleCenterHollowZoneMapXY[iChaosCastleIndex][iHOLE_NUM][0] ; i<= g_btCastleCenterHollowZoneMapXY[iChaosCastleIndex][iHOLE_NUM][2] ; i++ )
		{
			for (int j=g_btCastleCenterHollowZoneMapXY[iChaosCastleIndex][iHOLE_NUM][1] ; j<= g_btCastleCenterHollowZoneMapXY[iChaosCastleIndex][iHOLE_NUM][3] ; j++ )
			{
				MapC[iMapNumber].m_attrbuf[ j * 256 + i] |= 8;
			}
		}
	}
}



void CChaosCastle::UnSafetyCastleZone(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return ;

	int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

	if ( MapC[iMapNumber].m_attrbuf == NULL )	// terrain .att not loaded
	{
		return;
	}

	for ( int i=g_btCastleSafetyZoneMapXY[iChaosCastleIndex][0] ; i <= g_btCastleSafetyZoneMapXY[iChaosCastleIndex][2] ; i++ )
	{
		for(int j=g_btCastleSafetyZoneMapXY[iChaosCastleIndex][1] ; j <= g_btCastleSafetyZoneMapXY[iChaosCastleIndex][3] ; j++ )
		{
			MapC[iMapNumber].m_attrbuf[ j * 256 + i] &= ~1;
		}
	}

	for ( int iHOLE_NUM = 0; iHOLE_NUM <2;iHOLE_NUM++)
	{
		for(int i=g_btCastleCenterHollowZoneMapXY[iChaosCastleIndex][iHOLE_NUM][0] ; i<= g_btCastleCenterHollowZoneMapXY[iChaosCastleIndex][iHOLE_NUM][2] ; i++ )
		{
			for (int j=g_btCastleCenterHollowZoneMapXY[iChaosCastleIndex][iHOLE_NUM][1] ; j<= g_btCastleCenterHollowZoneMapXY[iChaosCastleIndex][iHOLE_NUM][3] ; j++ )
			{
				MapC[iMapNumber].m_attrbuf[ j * 256 + i] |= 8;
			}
		}
	}
}



void CChaosCastle::SendCastleZoneSafetyInfo(int iChaosCastleIndex, bool bDoSet)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return ;

	char cTEMP_BUF[256];
	PMSG_SETMAPATTR_COUNT * lpMsg = (PMSG_SETMAPATTR_COUNT *)cTEMP_BUF;

	PHeadSetB((LPBYTE)lpMsg, 0x46, sizeof(PMSG_SETMAPATTR_COUNT)+sizeof(PMSG_SETMAPATTR)*6);
	PMSG_SETMAPATTR * lpMsgBody = (PMSG_SETMAPATTR *)&cTEMP_BUF[7];
	lpMsg->btType = 0;
	lpMsg->btCount = 1;
	lpMsg->btMapAttr = 1;
	(bDoSet)?(lpMsg->btMapSetType=0) :( lpMsg->btMapSetType=1);

	lpMsgBody[0].btX = ::g_btCastleSafetyZoneMapXY[iChaosCastleIndex][0];
	lpMsgBody[0].btY = ::g_btCastleSafetyZoneMapXY[iChaosCastleIndex][1];
	lpMsgBody[1].btX   = ::g_btCastleSafetyZoneMapXY[iChaosCastleIndex][2];
	lpMsgBody[1].btY   = ::g_btCastleSafetyZoneMapXY[iChaosCastleIndex][3];

	for (int i=g_ConfigRead.server.GetObjectStartUserIndex();i<g_ConfigRead.server.GetObjectMax();i++)
	{
		if ( gObj[i].MapNumber == this->GetChaosCastleMapNumber(iChaosCastleIndex) )
		{
			if ( gObj[i].Connected > PLAYER_LOGGED )
			{
				IOCP.DataSend(i, (LPBYTE)lpMsg, lpMsg->h.size);
			}
		}
	}
}



void CChaosCastle::CheckMonsterInDieTile(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return ;

	int iUSER_AXIS = 0;
	std::vector<POINT> vtMAP_UNTRAP[4];

	for ( int iAXIS =0;iAXIS <	4 ; iAXIS++)
	{
		for(int iMAPX = g_rtPOINT_TRAP[iAXIS].left; iMAPX <= g_rtPOINT_TRAP[iAXIS].right ; iMAPX++)
		{
			for(int iMAPY = g_rtPOINT_TRAP[iAXIS].top; iMAPY <= g_rtPOINT_TRAP[iAXIS].bottom ; iMAPY++)
			{
				int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

				if (!MAX_MAP_RANGE(iMapNumber))
				{
					g_Log.AddC(TColor::Red, "[ERROR] iMapNumber is out of range %s %d", __FILE__, __LINE__);
					return;
				}

				BYTE btMapAttr = MapC[iMapNumber].GetAttr(iMAPX, iMAPY);

				if ( (btMapAttr&2)!= 2 && (btMapAttr&4)!= 4 && (btMapAttr&8)!= 8 )
				{
					POINT iPT = {iMAPX, iMAPY};
					vtMAP_UNTRAP[iAXIS].push_back(iPT);
				}
			}
		}
	}

	for(int iMON = 0;iMON < MAX_CHAOSCASTLE_MONSTER ; iMON ++ )
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON] == -1 )
			continue;

		int iMON_INDEX = this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON];

		if ( !CHECK_LIMIT(iMON_INDEX, g_ConfigRead.server.GetObjectMaxMonster()))
		{
			this->m_stChaosCastleData[iChaosCastleIndex].m_lCC_MONSTER_COUNT[iMON] = -1;
			continue;
		}

		if ( gObj[iMON_INDEX].Life > 0.0f && CC_MAP_RANGE(gObj[iMON_INDEX].MapNumber) != FALSE && gObj[iMON_INDEX].Connected > PLAYER_EMPTY )
		{
			int iSX = gObj[iMON_INDEX].X;
			int iSY = gObj[iMON_INDEX].Y;

			int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

			BYTE btMapAttr = MapC[iMapNumber].GetAttr(iSX, iSY) & 0x08;

			if ( btMapAttr == 8 )
			{
				int n;
				for ( n=0;n<MAX_CC_TRAP_STEP;n++)
				{
					if ( iSX >= g_rtPOINT_FRAME[n].left && iSX <= g_rtPOINT_FRAME[n].right &&
						 iSY >= g_rtPOINT_FRAME[n].top && iSY <= g_rtPOINT_FRAME[n].bottom )
					{
						iUSER_AXIS = n;
						break;
					}
				}

				if ( n == MAX_CC_TRAP_STEP )
					continue;

				if ( vtMAP_UNTRAP[iUSER_AXIS].empty() == false )
				{
					POINT ptEMPTY = vtMAP_UNTRAP[iUSER_AXIS].back();
					vtMAP_UNTRAP[iUSER_AXIS].pop_back();

					if ( this->ObjSetPosition(iMON_INDEX, ptEMPTY.x, ptEMPTY.y) == TRUE )
					{
						gObj[iMON_INDEX].m_iChaosCastleBlowTime = GetTickCount();
					}
				}
			}
		}
	}
}



// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_140670B20/sub_140683D70: event deaths write the QWORD regen clock consumed by the common lifecycle.
void CChaosCastle::CheckUserInDieTile(int iChaosCastleIndex)
{
	if (CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE)
	{
		return;
	}

	for (int i = 0; i < MAX_CHAOSCASTLE_USER; i++)
	{
		if (this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1)
		{
			int iUserIndex = this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex;

			if (ObjectMaxRange(iUserIndex) == FALSE)
			{
				continue;
			}

			LPOBJ lpUser = &gObj[iUserIndex];

			if (gObjIsConnected(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex) == TRUE &&
				lpUser->MapNumber == this->GetChaosCastleMapNumber(iChaosCastleIndex))
			{
				if (lpUser->Life > 0.0)
				{
					int iSX = lpUser->X;
					int iSY = lpUser->Y;
					int iMapNumber = this->GetChaosCastleMapNumber(iChaosCastleIndex);

					BYTE btMapAttr = MapC[iMapNumber].GetAttr(iSX, iSY) & 0x08;

					if (btMapAttr == 8)
					{
						lpUser->Life = 0;
						lpUser->m_State = 4;
						lpUser->KillerType = 1;
						lpUser->RegenTime = GetTickCount64();
						lpUser->DieRegen = 1;
						lpUser->PathCount = 0;

						GSProtocol.GCDiePlayerSend(lpUser,
												   this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, 0, 0);

						g_Log.Add("[Chaos Castle] (%d) [%s][%s] User Dead In Chaos Castle : Fall from Castle (X:%d, Y:%d)",
								  iChaosCastleIndex + 1, lpUser->AccountID,
								  lpUser->Name,
								  iSX, iSY);

						this->SendFailMessage(iChaosCastleIndex, this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex);
					}
				}
			}
		}
	}
}



void CChaosCastle::PlayFailedRollBack(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return;

	for ( int i=0;i<MAX_CHAOSCASTLE_USER;i++)
	{
		if ( this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex != -1 )
		{
			if ( gObjIsConnected(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex) ==TRUE &&
				 gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].MapNumber == this->GetChaosCastleMapNumber(iChaosCastleIndex) )
			{
				int iFIRST_MONEY = gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_PlayerData->Money;
				int iPAYBACK_MONEY = g_iChaosCastle_EnterCost[iChaosCastleIndex] + g_iChaosCastle_GuardSetValue[iChaosCastleIndex];
				gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_PlayerData->Money += g_iChaosCastle_EnterCost[iChaosCastleIndex] + g_iChaosCastle_GuardSetValue[iChaosCastleIndex];
				int iNOW_MONEY = gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_PlayerData->Money;

				GSProtocol.GCMoneySend(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_PlayerData->Money);
				
				if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
					gObjMoveGate(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, 333);
				else
				{
					gObjMoveGate(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, 22);
					g_EventMapPoint.ResetPoint(&gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex]);	// dump PlayFailedRollBack
				}

				PMSG_NOTICE Notice;

				TNotice::MakeNoticeMsgEx(&Notice, 1, Lang.GetText(gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].m_iLangID, 130));

				IOCP.DataSend(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex, (LPBYTE)&Notice, Notice.h.size);

				g_Log.Add("[Chaos Castle] (%d) [%s][%s] Payback to User ChaosCastle Money (FIRST:%d, PAYBACK:%d, FINAL:%d)",
					iChaosCastleIndex+1, gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].AccountID,
					gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[i].m_iIndex].Name,
					iFIRST_MONEY, iPAYBACK_MONEY, iNOW_MONEY);

			}
		}
	}
}

static const int g_iChaosCastle_ExpTable[MAX_CHAOSCASTLE_LEVEL][2] =
{
	0x1F4, 0x3E8,
	0x3E8, 0x5DC,
	0x5DC, 0x7D0,
	0x7D0, 0x9C4,
	0x9C4, 0xBB8,
	0xBB8, 0xDAC,
	0xFA0, 0x1194
};

// S22 IGC.GameServer_R_dump.exe sub_1403699C0: complete result/ranking/
// mastery reward path. Bind the registered participant once and verify both
// castle indices before mutating its reward; clear unused result bytes.
void CChaosCastle::RewardUserEXP(int iChaosCastleIndex, int iChaosCastleSubIndex, BOOL bWinner)
{
	if(CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE)
	{
		return;
	}

	if(CC_SUB_FLOOR_RANGE(iChaosCastleSubIndex) == FALSE)
	{
		return;
	}

	int iUserIndex = this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex;
	if(ObjectMaxRange(iUserIndex) == FALSE || gObjIsConnected(iUserIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpObj = &gObj[iUserIndex];
	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->m_cChaosCastleIndex != iChaosCastleIndex || lpObj->m_cChaosCastleSubIndex != iChaosCastleSubIndex)
	{
		return;
	}

	if(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex != -1)
	{
		if(gObjIsConnected(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex) == TRUE)
		{
			if(lpObj->m_cChaosCastleIndex == -1 ||
			   lpObj->m_cChaosCastleSubIndex == -1)
			{
				return;
			}

			int iKILLCOUNT_USER = lpObj->m_cKillUserCount;
			int iKILLCOUNT_MONSTER = lpObj->m_cKillMonsterCount;
			int iTOT_EXP = iKILLCOUNT_USER * g_iChaosCastle_ExpTable[iChaosCastleIndex][0] + iKILLCOUNT_MONSTER * g_iChaosCastle_ExpTable[iChaosCastleIndex][1];

			int iREWARD_EXP = this->CalcSendRewardEXP(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex,
													  iTOT_EXP, iKILLCOUNT_USER, iKILLCOUNT_MONSTER);

			PMSG_DEVILSQUARERESULT pMsg{};

			pMsg.MyRank = bWinner;
			pMsg.Count = 0xFE;
			memcpy(pMsg.Score[0].Name, lpObj->Name, 10);
			pMsg.Score[0].BonusExp = iTOT_EXP;
			pMsg.Score[0].BonusZen = iKILLCOUNT_USER;
			pMsg.Score[0].TotalScore = iKILLCOUNT_MONSTER;
			PHeadSetB((LPBYTE)&pMsg, 0x93, 0x35);

			IOCP.DataSend(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex, (LPBYTE)&pMsg, pMsg.h.size);

			this->ChaosCastleRank(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex, iKILLCOUNT_USER,
								  iKILLCOUNT_MONSTER, iTOT_EXP, bWinner);

			g_Log.Add("[Chaos Castle] (%d) [%s][%s] Reward User EXP (USER_KILL:%d, MON_KILL:%d, TOT_EXP:%d, TOT_REWARD_EXP:%d)",
					  iChaosCastleIndex + 1, lpObj->AccountID,
					  lpObj->Name,
					  iKILLCOUNT_USER, iKILLCOUNT_MONSTER, iTOT_EXP, iREWARD_EXP);

			// dump RewardUserEXP: from 100 points (the winner adds Winning) the mastery boxes of the floor

			if(g_EventMapPoint.IsPointUser(lpObj) == true && lpObj->m_PlayerData->m_iEventMapPoint > 99)
			{
				if(bWinner == TRUE)
				{
					lpObj->m_PlayerData->m_iEventMapPoint += g_EventMapPoint.GetPoint(EVENTMAP_PNT_CC_WINNING);
				}

				g_EventMapPoint.GiveReward(lpObj, EVENTMAP_POINT_CHAOSCASTLE, iChaosCastleIndex, GC_REWARD_CHAOS_CASTLE, "CC");
			}
		}
	}
}




void CChaosCastle::ProcessTrapStatus(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return;

	int iCUR_LIVES = this->GetCurPlayUser(iChaosCastleIndex) + this->GetMonsterListCount(iChaosCastleIndex);

	if ( iCUR_LIVES > 40 )
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_STATUS = 0;
	}
	else if ( iCUR_LIVES > 30 )
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_STATUS = 1;
		this->SendNoticeState(iChaosCastleIndex, 8);
	}
	else if ( iCUR_LIVES > 20 )
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_STATUS = 2;	

		this->SendNoticeState(iChaosCastleIndex, 9);
	}
	else
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_TRAP_STATUS = 3;
		this->SendNoticeState(iChaosCastleIndex, 10);
	}

}





BOOL CChaosCastle::CheckWearingMOPH(int iUserIndex)
{
	if (  gObjIsConnected(iUserIndex) == FALSE )
	{
		return FALSE;
	}

	if ( gObj[iUserIndex].pInventory[10].IsItem()  )
	{
		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,10) ) // Tranformation Ring
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,39) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,40) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,41) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,42) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,68) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,76) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,77) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,78) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13,122) ) 
		{
			return TRUE;
		}
		if (gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13, 163))
		{
			return TRUE;
		}
		if (gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13, 164))
		{
			return TRUE;
		}
		if (gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13, 165))
		{
			return TRUE;
		}
		if (gObj[iUserIndex].pInventory[10].m_Type == ITEMGET(13, 166))
		{
			return TRUE;
		}
	}

	if ( gObj[iUserIndex].pInventory[11].IsItem() )
	{
		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,10) ) // Tranformation Ring
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,39) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,40) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,41) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,42) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,68) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,76) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,77) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,78) ) 
		{
			return TRUE;
		}

		if ( gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13,122) ) 
		{
			return TRUE;
		}
		if (gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13, 163))
		{
			return TRUE;
		}
		if (gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13, 164))
		{
			return TRUE;
		}
		if (gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13, 165))
		{
			return TRUE;
		}
		if (gObj[iUserIndex].pInventory[11].m_Type == ITEMGET(13, 166))
		{
			return TRUE;
		}
	}

	return FALSE;
}

void CChaosCastle::GiveWinnerItem(int iChaosCastleIndex, int iWinnerIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return;

	if ( !gObjIsConnected(iWinnerIndex))
		return;

	// S22 IGC.GameServer_R_dump.exe sub_140369E90 (140369EE4..140369F41): on BattleCore the winner gets item (14,262) at his
	// position with durability 1 and no loot owner (ItemCreateInit -1). The 9.5 F9:02 to the DataServer is not in the dump
	// and the IGC.DataServer F9 dispatcher has no 02 case
	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
	{
		LPOBJ lpWinner = &gObj[iWinnerIndex];

		ItemCreate(iWinnerIndex, lpWinner->MapNumber, lpWinner->X, lpWinner->Y, ITEMGET(14, 262), 0, 1, 0, 0, 0, -1, 0, 0, 0, NULL, 0);	// dump 1403B7980
		return;
	}

	g_CashShop.AddCoin(&gObj[iWinnerIndex], EVENT_CC);

	// dump 140369FA3..140369FAF: the event bag of the floor (14, 49..54) through SearchAndUseBag (1402EF9C0, dump bag type 3 = the
	// ItemBagScript event bags, BAG_EVENT here), not the Gremory Case
	switch (iChaosCastleIndex)
	{
		case 0:
			g_BagManager.SearchAndUseBag(iWinnerIndex, BAG_EVENT, EVENTBAG_CC1, iWinnerIndex);
			break;
		case 1:
			g_BagManager.SearchAndUseBag(iWinnerIndex, BAG_EVENT, EVENTBAG_CC2, iWinnerIndex);
			break;
		case 2:
			g_BagManager.SearchAndUseBag(iWinnerIndex, BAG_EVENT, EVENTBAG_CC3, iWinnerIndex);
			break;
		case 3:
			g_BagManager.SearchAndUseBag(iWinnerIndex, BAG_EVENT, EVENTBAG_CC4, iWinnerIndex);
			break;
		case 4:
			g_BagManager.SearchAndUseBag(iWinnerIndex, BAG_EVENT, EVENTBAG_CC5, iWinnerIndex);
			break;
		case 5:
			g_BagManager.SearchAndUseBag(iWinnerIndex, BAG_EVENT, EVENTBAG_CC6, iWinnerIndex);
			break;
		case 6:
			g_BagManager.SearchAndUseBag(iWinnerIndex, BAG_EVENT, EVENTBAG_CC7, iWinnerIndex);
			break;
	}
}


int  CChaosCastle::ReCalcUserCount(int iChaosCastleIndex)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return -1;

	int iRET_VAL = 0;
	int iPlayUser = this->GetCurPlayUser(iChaosCastleIndex);

	if ( iPlayUser > 0 )
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_ENTERED_USER = iPlayUser;
		iRET_VAL = iPlayUser;
	}
	else
	{
		this->m_stChaosCastleData[iChaosCastleIndex].m_iCC_ENTERED_USER = 0;
		iRET_VAL = 0;
	}
	return iRET_VAL;
}

int CChaosCastle::GetChaosCastleMapNumber(int iChaosCastleIndex)
{
	int iMapNumber = 0;

	switch(iChaosCastleIndex)
	{
	case 0:
		iMapNumber = MAP_INDEX_CHAOSCASTLE1;
		break;
	case 1:
		iMapNumber = MAP_INDEX_CHAOSCASTLE2;
		break;
	case 2:
		iMapNumber = MAP_INDEX_CHAOSCASTLE3;
		break;
	case 3:
		iMapNumber = MAP_INDEX_CHAOSCASTLE4;
		break;
	case 4:
		iMapNumber = MAP_INDEX_CHAOSCASTLE5;
		break;
	case 5:
		iMapNumber = MAP_INDEX_CHAOSCASTLE6;
		break;
	case 6:
		iMapNumber = MAP_INDEX_CHAOSCASTLE7;
		break;
	}

	return iMapNumber;
}

int CChaosCastle::GetChaosCastleIndex(int iMAP_NUM)
{
	int iChaosCastleIndex = -1;

	switch(iMAP_NUM)
	{
	case MAP_INDEX_CHAOSCASTLE1:
		iChaosCastleIndex = 0;
		break;
	case MAP_INDEX_CHAOSCASTLE2:
		iChaosCastleIndex = 1;
		break;
	case MAP_INDEX_CHAOSCASTLE3:
		iChaosCastleIndex = 2;
		break;
	case MAP_INDEX_CHAOSCASTLE4:
		iChaosCastleIndex = 3;
		break;
	case MAP_INDEX_CHAOSCASTLE5:
		iChaosCastleIndex = 4;
		break;
	case MAP_INDEX_CHAOSCASTLE6:
		iChaosCastleIndex = 5;
		break;
	case MAP_INDEX_CHAOSCASTLE7:
		iChaosCastleIndex = 6;
		break;
	}

	return iChaosCastleIndex;
}

CHAOSCASTLE_MONSTER_POSITION * CChaosCastle::GetMonsterPosData(int iPosNum, int iChaosCastleIndex)
{
	if (CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE)
	{
		return NULL;
	}

	if (iPosNum < 0 || iPosNum >= 100)
	{
		return NULL;
	}

	return &this->m_CCMP[iChaosCastleIndex][iPosNum];
}

// C1:BD:02 GameServer -> ExDataServer, Ranking (IGC_SaveChaosCastleRanking)
#pragma pack (1)
struct PMSG_ANS_CHAOSCASTLE_RANKING {
	struct PBMSG_HEAD2 h;	// C1:BD:02
	char AccountID[11];	// 4
	char GameID[11];	// F
	BYTE unk1A[2];
	int ServerCode;	// 1C
	int Class;	// 20 - class << 4
	int Castle;	// 24 - castle + 1
	int PlayerKill;	// 28
	int MonsterKill;	// 2C
	__int64 Experience;	// 30
	int IsWinner;	// 38
	BYTE unk3C[4];
};
#pragma pack ()

void CChaosCastle::ChaosCastleRank(int iUserIndex, int iPlayer, int iMonster, __int64 iExp, bool bWinner)
{
	PMSG_ANS_CHAOSCASTLE_RANKING pMsg = {0};

	PHeadSubSetB((LPBYTE)&pMsg, 0xBD, 0x02, sizeof(pMsg));

	pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode();
	pMsg.Castle = gObj[iUserIndex].m_cChaosCastleIndex + 1;
	pMsg.Class = gObj[iUserIndex].Class << 4;
	pMsg.PlayerKill = iPlayer;
	pMsg.MonsterKill = iMonster;
	pMsg.Experience = iExp;
	pMsg.IsWinner = bWinner;
	memcpy(pMsg.AccountID, gObj[iUserIndex].AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.GameID, gObj[iUserIndex].Name, MAX_ACCOUNT_LEN);

	wsExDbCli.DataSend(reinterpret_cast<char *>(&pMsg), pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_14036A2D0: C1 F9:01 of 0x1C bytes (name 10 + 0, point +0x10, index +0x14, castle +0x18).
// Kept as the dump: the IGC.DataServer F9 dispatcher only handles A1..A6, so no F9:01 answer (DGAns_ChaosCastle_KillPoint_Result)
// ever comes back from the original DataServer either
void CChaosCastle::GD_Req_Save_KillPoint_UBF(int index, char *Name, int KillPoint, int CastleIndex)
{
	if (!ObjectMaxRange(index))
	{
		return;
	}

	if (!gObjIsConnected(index))
	{
		return;
	}

	if ( KillPoint <= 0 )
	{
		return;
	}

	_tagPMSG_REQ_SAVE_CHAOSCASTLE_KILLPOINT_UBF pMsg;

	memcpy(pMsg.szCharName, Name, MAX_ACCOUNT_LEN);
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF9;
	pMsg.h.subcode = 0x01;
	pMsg.nPoint = KillPoint;
	pMsg.nIndex = index;
	pMsg.nCastleIndex = CastleIndex;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
	g_Log.Add("[CChaosCastle][GD_Req_Save_KillPoint][%s][%s][%s] Save Requested To DB, KillPoint:%d Castle Index:%d",
		gObj[index].AccountID, gObj[index].m_PlayerData->m_RealNameOfUBF, gObj[index].Name, KillPoint, CastleIndex);
}

struct PMSG_UBFCHAOSCASTLERESULT
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN];
	BYTE btWinner;
	int nTotalScore;
	int nKillCounterUser;
	int nKillCounterMonster;
};

void CChaosCastle::RewardUserKillPointUBF(int iChaosCastleIndex, int iChaosCastleSubIndex, bool bWinner)
{
	if ( CC_FLOOR_RANGE(iChaosCastleIndex) == FALSE )
		return;

	if ( CC_SUB_FLOOR_RANGE(iChaosCastleSubIndex) == FALSE )
		return;

	if (this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex == -1)
	{
		return;
	}

	if (gObjIsConnected(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex) == FALSE)
	{
		return;
	}

	if (gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cChaosCastleIndex == -1)
	{
		return;
	}

	if (gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cChaosCastleSubIndex == -1)
	{
		return;
	}

	int iKILLCOUNT_USER = gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cKillUserCount;
	int iKILLCOUNT_MONSTER = gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_cKillMonsterCount;
	int iTOT_EXP = (g_iChaosCastle_ExpTable[iChaosCastleIndex][1] * iKILLCOUNT_MONSTER) + (g_iChaosCastle_ExpTable[iChaosCastleIndex][0] * iKILLCOUNT_USER);
	int iREWARD_EXP = g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? 0 : this->CalcSendRewardEXP(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex,
		iTOT_EXP, iKILLCOUNT_USER, iKILLCOUNT_MONSTER);

	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
	{
		PMSG_UBFCHAOSCASTLERESULT pUBFMsg;

		pUBFMsg.btWinner = bWinner;
		memcpy(pUBFMsg.szName, gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].Name, MAX_ACCOUNT_LEN);
		pUBFMsg.nKillCounterMonster = iKILLCOUNT_MONSTER;
		pUBFMsg.nKillCounterUser = iKILLCOUNT_USER;
		int Tot_Point = 0;

		if (bWinner)
		{
			Tot_Point = 50;
		}

		Tot_Point += 3 * iKILLCOUNT_USER + 2 * iKILLCOUNT_MONSTER;
		pUBFMsg.nTotalScore = Tot_Point;

		PHeadSubSetB((LPBYTE)&pUBFMsg, 0x93, 0x01, sizeof(pUBFMsg));
		IOCP.DataSend(this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex, (LPBYTE)&pUBFMsg, pUBFMsg.h.size);

		g_Log.Add("[UBF][Chaos Castle] (%d) [%s][%s][%s] GameResult (USER_KILL:%d, MON_KILL:%d, TOT_KILLPOINT:%d, TOT_REWARD_EXP:%d)",
			iChaosCastleIndex + 1, gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].AccountID,
			gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].Name,
			gObj[this->m_stChaosCastleData[iChaosCastleIndex].m_UserData[iChaosCastleSubIndex].m_iIndex].m_PlayerData->m_RealNameOfUBF,
			iKILLCOUNT_USER, iKILLCOUNT_MONSTER, Tot_Point, iREWARD_EXP);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14036A640: takes the Chaos Castle Battle rewards (UBF reward kind 3, types 1 General and
// 2 LastWinner) out of the inventory and saves them as UBF rewards (Lang 720 per type with items).
// The dump indexes ItemAttribute with the reward code without range check; the name is only read for a valid code here.
void CChaosCastle::GD_CountAndDeleteRewardItem(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int nRewardCount[2] = { 0, 0 };

	for (int x = 0; x < INVENTORY_SIZE; x++)
	{
		if (lpObj->pInventory[x].IsItem() != TRUE)
		{
			continue;
		}

		for (int nType = 0; nType < 2; nType++)
		{
			if (lpObj->pInventory[x].m_Type == g_UnityBattleField.GetRewardItemCode(UBF_REWARD_KIND_CC, nType + 1))
			{
				gObjInventoryItemSet(aIndex, x, 0xFF);
				gObjInventoryDeleteItem(aIndex, x);
				GSProtocol.GCInventoryItemDeleteSend(aIndex, x, 1);
				nRewardCount[nType]++;
			}
		}
	}

	g_Log.Add("[ChaosCastle][GD_CountAndDeleteRewardItem][%s][%s][%s] Save Requested Reward ItemCount To DB, CC_Reward_General:%d CC_Reward_LastWinner:%d",
		lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, nRewardCount[0], nRewardCount[1]);

	for (int nType = 0; nType < 2; nType++)
	{
		if (nRewardCount[nType] <= 0)
		{
			continue;
		}

		int iItemCode = g_UnityBattleField.GetRewardItemCode(UBF_REWARD_KIND_CC, nType + 1);
		char szText[256];

		sprintf(szText, Lang.GetText(lpObj->m_iLangID, 720), nRewardCount[nType], (iItemCode >= 0 && iItemCode < MAX_ITEMS) ? ItemAttribute[iItemCode].Name : "");
		GSProtocol.GCServerMsgStringSend(szText, aIndex, 1);
		g_UnityBattleField.GDReqSaveRewardInfoOfUnityBattleField(TRUE, aIndex, UBF_REWARD_KIND_CC, nType + 1, nRewardCount[nType]);
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

