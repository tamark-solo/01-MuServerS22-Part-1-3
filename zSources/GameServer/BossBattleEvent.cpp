//////////////////////////////////////////////////////////////////////
// BossBattleEvent.cpp
#include "stdafx.h"
#include "BossBattleEvent.h"
#include "BagManager.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "ProtocolCodes.h"
#include "EventMapPoint.h"
#include "GremoryCase.h"
#include "MapClass.h"
#include "LargeRand.h"
#include "configread.h"
#include <algorithm>

CBossBattleEvent g_BossBattleEvent;

static_assert(sizeof(PMSG_BOSSBATTLE_RANKING) == 100, "PMSG_BOSSBATTLE_RANKING must be 100 bytes");
static_assert(sizeof(PMSG_BOSSBATTLE_RESULT) == 52, "PMSG_BOSSBATTLE_RESULT must be 52 bytes");

static const int s_BossClass[5] = { 919, 921, 922, 923, 924 };	// dump xmmword_140A74D10 + 924

CBossBattleEvent::CBossBattleEvent()
{
	this->m_bEnable = false;
	this->m_iToOpen = 300;
	this->m_iToStart = 60;
	this->m_iPlayDuration = 300;
	this->m_iToClose = 30;
	this->m_iEnterMoney = 0;
	this->m_iMaxUser = BOSSBATTLE_MAX_USER;
	this->m_iDamageToSuccess = 1000000;
	this->m_iState = BOSSBATTLE_STATE_NONE;
	this->m_i64Remain = 0;
	this->m_dwTick = 0;
	memset(this->m_Reward, 0, sizeof(this->m_Reward));
	this->ClearUsers();

	for (int i = 0; i < BOSSBATTLE_MAX_BOSS; i++)
	{
		this->m_iBossClass[i] = -1;
		this->m_iBossIndex[i] = -1;
	}
}

CBossBattleEvent::~CBossBattleEvent()
{
}

// dump 1402C32E0
void CBossBattleEvent::Load(LPSTR szFile)
{
	this->m_vtSchedule.clear();
	memset(this->m_Reward, 0, sizeof(this->m_Reward));
	this->m_bEnable = false;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Boss Battle] File Load Fail [%s] [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("BossBattleTogether");

	this->m_bEnable = main.attribute("Enable").as_int(0) == 1;
	this->m_iMaxUser = main.attribute("MaxUser").as_int(BOSSBATTLE_MAX_USER);
	this->m_iDamageToSuccess = main.attribute("DamageToSuccess").as_int(0);

	if (this->m_iMaxUser > BOSSBATTLE_MAX_USER)
	{
		this->m_iMaxUser = BOSSBATTLE_MAX_USER;
	}

	pugi::xml_node time = main.child("Time");

	this->m_iToOpen = time.attribute("ToOpen").as_int(0);
	this->m_iToStart = time.attribute("ToStart").as_int(0);
	this->m_iPlayDuration = time.attribute("PlayDuration").as_int(0);
	this->m_iToClose = time.attribute("ToClose").as_int(0);

	for (pugi::xml_node start = main.child("Schedule").child("Start"); start; start = start.next_sibling("Start"))
	{
		BOSSBATTLE_SCHEDULE Schedule;

		Schedule.iYear = start.attribute("Year").as_int(-1);
		Schedule.iMonth = start.attribute("Month").as_int(-1);
		Schedule.iDay = start.attribute("Day").as_int(-1);
		Schedule.iDayOfWeek = start.attribute("DayOfWeek").as_int(-1);
		Schedule.iHour = start.attribute("Hour").as_int(-1);
		Schedule.iMinute = start.attribute("Minute").as_int(-1);
		Schedule.iSecond = start.attribute("Second").as_int(-1);

		this->m_vtSchedule.push_back(Schedule);
	}

	for (pugi::xml_node reward = main.child("RewardList").child("Reward"); reward; reward = reward.next_sibling("Reward"))
	{
		int iMission = reward.attribute("Mission").as_int(-1);

		if (iMission < 0 || iMission >= BOSSBATTLE_MAX_MISSION)
		{
			continue;
		}

		BOSSBATTLE_REWARD * lpReward = &this->m_Reward[iMission];

		lpReward->bLoaded = true;

		for (int i = 0; i < 3; i++)
		{
			char szCat[16], szIndex[16], szCount[16];

			sprintf(szCat, "Cat%d", i + 1);
			sprintf(szIndex, "Index%d", i + 1);
			sprintf(szCount, "Count%d", i + 1);

			int iCat = reward.attribute(szCat).as_int(-1);
			int iIndex = reward.attribute(szIndex).as_int(-1);

			lpReward->iItemCode[i] = (iCat < 0 || iIndex < 0) ? -1 : ITEMGET(iCat, iIndex);
			lpReward->iCount[i] = reward.attribute(szCount).as_int(0);
		}
	}

	g_Log.Add("[Boss Battle] [%s] File Load OK", szFile);
}

void CBossBattleEvent::Init()
{
	this->SetState(this->m_bEnable ? BOSSBATTLE_STATE_CLOSED : BOSSBATTLE_STATE_NONE);
}

// dump 1402C3D70
void CBossBattleEvent::ClearUsers()
{
	for (int i = 0; i < BOSSBATTLE_MAX_USER; i++)
	{
		this->m_User[i].iIndex = -1;
		this->m_User[i].iLevel = 0;
		this->m_User[i].iDamage = 0;
		this->m_User[i].bLastHit = false;
		this->m_User[i].tSuccess = 0;
	}

	this->m_iUserCount = 0;
	this->m_bSuccess = false;

	for (int i = 0; i < BOSSBATTLE_MAX_MISSION; i++)
	{
		this->m_iMissionUser[i] = -1;
	}
}

// dump CBossBattleEvent::ClearMonster
void CBossBattleEvent::ClearMonster()
{
	for (int i = 0; i < BOSSBATTLE_MAX_BOSS; i++)
	{
		if (this->m_iBossIndex[i] != -1)
		{
			gObjDel(this->m_iBossIndex[i]);
			this->m_iBossIndex[i] = -1;
		}

		this->m_iBossClass[i] = -1;
	}
}

// dump 1402C4110: 2 different bosses of 919, 921, 922, 923, 924
void CBossBattleEvent::PickBosses()
{
	int iFirst = rand() % 5;
	int iSecond = rand() % 4;

	if (iSecond >= iFirst)
	{
		iSecond++;
	}

	this->m_iBossClass[0] = s_BossClass[iFirst];
	this->m_iBossClass[1] = s_BossClass[iSecond];
}

// dump 1402C4230 / 1402C3F00: random free cell of x 122..133, y 145..152
bool CBossBattleEvent::SetBossPosition(int iIndex)
{
	LPOBJ lpObj = &gObj[iIndex];

	for (int n = 0; n < 100; n++)
	{
		int x = rand() % 12 + 122;
		int y = rand() % 8 + 145;

		if ((MapC[BOSSBATTLE_MAP].GetAttr(x, y) & 0x0D) == 0)
		{
			lpObj->m_PosNum = -1;
			lpObj->MapNumber = BOSSBATTLE_MAP;
			lpObj->X = x;
			lpObj->Y = y;
			lpObj->TX = x;
			lpObj->TY = y;
			lpObj->m_OldX = x;
			lpObj->m_OldY = y;
			lpObj->StartX = x;
			lpObj->StartY = y;
			lpObj->Dir = rand() % 8;
			return true;
		}
	}

	g_Log.Add("error : %s %d", __FILE__, __LINE__);
	return false;
}

// dump CBossBattleEvent::SetMonster
bool CBossBattleEvent::SetMonster()
{
	for (int i = 0; i < BOSSBATTLE_MAX_BOSS; i++)
	{
		if (this->m_iBossClass[i] == -1)
		{
			return false;
		}

		int iIndex = gObjAddMonster(BOSSBATTLE_MAP);

		if (iIndex < 0)
		{
			return false;
		}

		if (this->SetBossPosition(iIndex) == false || gObjSetMonster(iIndex, this->m_iBossClass[i]) == FALSE)
		{
			gObjDel(iIndex);
			return false;
		}

		this->m_iBossIndex[i] = iIndex;

		g_Log.Add("[Boss Battle] CreateBoss [%d][%d][%d] -> [%d/%d/%d]", i + 1, iIndex, this->m_iBossClass[i], gObj[iIndex].MapNumber,
			gObj[iIndex].X, gObj[iIndex].Y);
	}

	return true;
}

// dump 1402C41C0
bool CBossBattleEvent::IsBossAlive()
{
	for (int i = 0; i < BOSSBATTLE_MAX_BOSS; i++)
	{
		int iIndex = this->m_iBossIndex[i];

		if (iIndex != -1 && ObjectMaxRange(iIndex) == TRUE && gObj[iIndex].Type == OBJ_MONSTER && gObj[iIndex].Live == TRUE)
		{
			return true;
		}
	}

	return false;
}

// next start time of the schedule (dump 1402C3B90, g_BBTSchedule 1402DB1E0..1402DB340, -1 = any): no <Start> row and no next time
// both end the event (SetState 0) with their own red log
void CBossBattleEvent::SyncStartTime()
{
	if (this->m_vtSchedule.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[Boss Battle] No Schedule Time Data - Boss Battle Terminated (m_lstEventTime.empty())");
		this->SetState(BOSSBATTLE_STATE_NONE);
		return;
	}

	time_t tNow = time(NULL);
	time_t tBest = this->GetNextStartTime(tNow);

	if (tBest == 0)
	{
		g_Log.AddC(TColor::Red, "[Boss Battle] No Schedule Time Data - Boss Battle Terminated (g_BBTSchedule.GetSchedule())");
		this->SetState(BOSSBATTLE_STATE_NONE);
		return;
	}

	this->m_i64Remain = tBest - tNow;
	this->m_dwTick = GetTickCount();

	tm Start;
	int iHour = -1;
	int iMinute = -1;

	if (localtime_s(&Start, &tBest) == 0)
	{
		iHour = Start.tm_hour;
		iMinute = Start.tm_min;
	}

	// dump 1402C3CB7..1402C3D30: hour / minute -1 when localtime_s fails
	g_Log.Add("[Boss Battle] Sync Start Time. [%d] min remain (START HOUR:%d, MIN:%d)", (int)(this->m_i64Remain / 60), iHour, iMinute);
}

// the scheduler of the dump (1402DB1E0 / AddSchedule 1402DB340 / GetSchedule 1402DB290) fed with every <Start>
time_t CBossBattleEvent::GetNextStartTime(time_t tNow)
{
	time_t tBest = 0;

	for (std::vector<BOSSBATTLE_SCHEDULE>::iterator It = this->m_vtSchedule.begin(); It != this->m_vtSchedule.end(); It++)
	{
		bool bFound = false;

		// dump 1402DBB70 (next time of one schedule row, called for every row): each row is searched until its own next time,
		// the earliest of all rows wins (the former tBest == 0 stop skipped every row after the first one that matched)
		for (int iDay = 0; iDay <= 400 && bFound == false; iDay++)
		{
			time_t tDay = tNow + iDay * 86400;
			tm Date;

			localtime_s(&Date, &tDay);

			if ((It->iYear != -1 && Date.tm_year + 1900 != It->iYear) || (It->iMonth != -1 && Date.tm_mon + 1 != It->iMonth) ||
				(It->iDay != -1 && Date.tm_mday != It->iDay) || (It->iDayOfWeek != -1 && Date.tm_wday + 1 != It->iDayOfWeek))
			{
				continue;
			}

			for (int h = (It->iHour == -1 ? 0 : It->iHour); h <= (It->iHour == -1 ? 23 : It->iHour); h++)
			{
				for (int m = (It->iMinute == -1 ? 0 : It->iMinute); m <= (It->iMinute == -1 ? 59 : It->iMinute); m++)
				{
					Date.tm_hour = h;
					Date.tm_min = m;
					Date.tm_sec = (It->iSecond == -1) ? 0 : It->iSecond;
					Date.tm_isdst = -1;

					time_t tStart = mktime(&Date);

					if (tStart <= tNow)
					{
						continue;
					}

					bFound = true;

					if (tBest == 0 || tStart < tBest)
					{
						tBest = tStart;
					}
				}
			}
		}
	}

	return tBest;
}

// dump 1402C4330
void CBossBattleEvent::SetState(int iState)
{
	if (iState < BOSSBATTLE_STATE_NONE || iState > BOSSBATTLE_STATE_END)
	{
		return;
	}

	this->m_iState = iState;

	switch (iState)
	{
		case BOSSBATTLE_STATE_CLOSED: this->SetStateClosed(); break;
		case BOSSBATTLE_STATE_READY: this->SetStateReady(); break;
		case BOSSBATTLE_STATE_PLAYING: this->SetStatePlaying(); break;
		case BOSSBATTLE_STATE_END: this->SetStateEnd(); break;
	}
}

// dump 1402C4370
void CBossBattleEvent::SetStateClosed()
{
	this->BroadcastEventState(2);
	this->m_bEntryOpen = false;
	this->ClearUsers();
	this->ClearMonster();

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].MapNumber == BOSSBATTLE_MAP && gObj[n].Connected > PLAYER_LOGGED)
		{
			gObjMoveGate(n, BOSSBATTLE_EXIT_GATE);
		}
	}

	this->SyncStartTime();
	g_Log.Add("[Boss Battle] SetState CLOSED");
}

// dump 1402C4430
void CBossBattleEvent::SetStateReady()
{
	this->BroadcastEventState(2);
	this->m_bEntryOpen = false;
	this->m_bSuccess = false;
	this->PickBosses();
	this->SendNotice(31);
	this->SendNotice(30);
	this->m_i64Remain = this->m_iToStart;
	g_Log.Add("[Boss Battle] SetState READY");
}

// dump 1402C44A0: the entry counts go up for the players in the map
void CBossBattleEvent::SetStatePlaying()
{
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Type == OBJ_USER && gObj[n].MapNumber == BOSSBATTLE_MAP && gObj[n].Connected > PLAYER_LOGGED)
		{
			g_EventMapPoint.AddEnterCount(&gObj[n], EVENTMAP_BOSSBATTLE);
		}
	}

	this->SetMonster();
	this->SendRanking();
	this->SendNotice(32);
	this->SendNotice(35);
	this->m_i64Remain = this->m_iPlayDuration;
	g_Log.Add("[Boss Battle] SetState PLAYING");
}

// dump 1402C4620
void CBossBattleEvent::SetStateEnd()
{
	this->ClearMonster();

	if (this->m_bSuccess == true)
	{
		this->m_iMissionUser[BOSSBATTLE_MISSION_TOP_DAMAGE] = this->GetMissionUser(BOSSBATTLE_MISSION_TOP_DAMAGE);
		this->m_iMissionUser[BOSSBATTLE_MISSION_LAST_HIT] = this->GetMissionUser(BOSSBATTLE_MISSION_LAST_HIT);
		this->SendResult();
		this->GiveRewards();
	}
	else
	{
		this->SendNotice(33);
	}

	this->m_i64Remain = this->m_iToClose;
	g_Log.Add("[Boss Battle] SetState END");
}

// elapsed seconds since the last call
bool CBossBattleEvent::TickSecond(int & iSeconds)
{
	DWORD dwNow = GetTickCount();

	iSeconds = (dwNow - this->m_dwTick) / 1000;

	if (iSeconds == 0)
	{
		return false;
	}

	// only the whole seconds that were counted: with m_dwTick = dwNow every call lost the rest of the second and the event came
	// about 1 % late (20:00:55 .. 20:01:30 after 111 minutes, 26.12.2026, more than 10 minutes after a day)
	this->m_dwTick += iSeconds * 1000;
	return true;
}

// dump 1402C6500: while closed, the minutes until the entry opens (remain - ToOpen, 1402C6524), 0 once it is open; in any
// other state the minutes until the next start of the schedule (1402C6588..1402C65E1), 0 without a schedule
int CBossBattleEvent::GetRemainMinutes()
{
	if (this->m_iState == BOSSBATTLE_STATE_CLOSED)
	{
		if (this->m_bEntryOpen == true)
		{
			return 0;
		}

		return ((int)this->m_i64Remain - this->m_iToOpen) / 60 + 1;
	}

	if (this->m_vtSchedule.empty() == true)
	{
		return 0;
	}

	time_t tNow = time(NULL);
	time_t tStart = this->GetNextStartTime(tNow);

	return (tStart == 0) ? 0 : (int)((tStart - tNow) / 60) + 1;
}

// dump 1402C46A0 (TimerProcQueue timer 1004): state dispatcher of the event
void CBossBattleEvent::Run()
{
	if (this->m_bEnable == false || this->m_iState == BOSSBATTLE_STATE_NONE)
	{
		return;
	}

	int iSeconds = 0;

	switch (this->m_iState)
	{
		case BOSSBATTLE_STATE_CLOSED:	// dump 1402C46E0
			if (this->TickSecond(iSeconds) == true)
			{
				this->m_i64Remain -= iSeconds;

				if (this->m_i64Remain <= this->m_iToOpen && this->m_bEntryOpen == false)
				{
					this->m_bEntryOpen = true;
					this->BroadcastEventState(1);
				}
			}

			if (this->m_i64Remain <= 0)
			{
				if (this->m_iUserCount <= 0)
				{
					g_Log.Add("[Boss Battle] Start time, nobody entered");
				}

				this->SetState(this->m_iUserCount > 0 ? BOSSBATTLE_STATE_READY : BOSSBATTLE_STATE_CLOSED);
			}
			break;

		case BOSSBATTLE_STATE_READY:	// dump 1402C47A0
			if (this->TickSecond(iSeconds) == true)
			{
				if (this->m_i64Remain > 0 && this->m_i64Remain <= this->m_iToStart)
				{
					this->SendNotice(30);
				}

				this->m_i64Remain -= iSeconds;
			}

			if (this->m_i64Remain <= 0)
			{
				this->SetState(this->m_iUserCount > 0 ? BOSSBATTLE_STATE_PLAYING : BOSSBATTLE_STATE_CLOSED);
			}
			break;

		case BOSSBATTLE_STATE_PLAYING:	// dump 1402C4860
			if (this->TickSecond(iSeconds) == true)
			{
				if (this->m_i64Remain > 0 && this->m_i64Remain <= this->m_iPlayDuration)
				{
					this->SendNotice(35);
				}

				this->m_i64Remain -= iSeconds;

				if (this->m_iUserCount <= 0)
				{
					this->SetState(BOSSBATTLE_STATE_END);
					return;
				}

				if (this->IsBossAlive() == false)
				{
					this->m_bSuccess = true;
					this->SetState(BOSSBATTLE_STATE_END);
					return;
				}
			}

			if (this->m_i64Remain <= 0)
			{
				this->SetState(BOSSBATTLE_STATE_END);
			}
			break;

		case BOSSBATTLE_STATE_END:	// dump 1402C4930
			if (this->TickSecond(iSeconds) == true)
			{
				if (this->m_i64Remain > 0 && this->m_i64Remain <= this->m_iToClose)
				{
					this->SendNotice(34);
				}

				this->m_i64Remain--;
			}

			if (this->m_i64Remain <= 0)
			{
				this->SetState(BOSSBATTLE_STATE_CLOSED);
			}
			break;
	}
}

// dump 1402C5120
int CBossBattleEvent::AddUser(int aIndex)
{
	int iSlot = this->GetUserSlot(aIndex);

	if (iSlot != -1)
	{
		return iSlot;
	}

	for (int i = 0; i < BOSSBATTLE_MAX_USER; i++)
	{
		if (this->m_User[i].iIndex == -1)
		{
			this->m_User[i].iIndex = aIndex;
			this->m_User[i].iLevel = gObj[aIndex].Level + gObj[aIndex].m_PlayerData->MasterLevel;
			this->m_User[i].iDamage = 0;
			this->m_User[i].bLastHit = false;
			this->m_User[i].tSuccess = 0;

			if (++this->m_iUserCount > BOSSBATTLE_MAX_USER)
			{
				this->m_iUserCount = BOSSBATTLE_MAX_USER;
			}

			g_Log.Add("[Boss Battle][EnterUser][%s][%s] CurUserCount:[%d]", gObj[aIndex].AccountID, gObj[aIndex].Name, this->m_iUserCount);
			return i;
		}
	}

	return -1;
}

// dump 1402C5200 (gObjGameClose, gObjMoveGate, leaving the map)
int CBossBattleEvent::LeaveUser(int aIndex)
{
	int iSlot = this->GetUserSlot(aIndex);

	if (iSlot == -1)
	{
		return -1;
	}

	this->m_User[iSlot].iIndex = -1;
	this->m_User[iSlot].iLevel = 0;
	this->m_User[iSlot].iDamage = 0;
	this->m_User[iSlot].bLastHit = false;
	this->m_User[iSlot].tSuccess = 0;

	if (--this->m_iUserCount < 0)
	{
		this->m_iUserCount = 0;
	}

	g_Log.Add("[Boss Battle][LeaveUser][%s][%s] CurUserCount:[%d]", gObj[aIndex].AccountID, gObj[aIndex].Name, this->m_iUserCount);
	return iSlot;
}

// dump 1402C52E0
int CBossBattleEvent::GetUserSlot(int aIndex)
{
	for (int i = 0; i < BOSSBATTLE_MAX_USER; i++)
	{
		if (this->m_User[i].iIndex == aIndex)
		{
			return i;
		}
	}

	return -1;
}

// dump 1402C3110: more damage first
static bool SortByDamage(const BOSSBATTLE_USER * lpA, const BOSSBATTLE_USER * lpB)
{
	return lpA->iDamage > lpB->iDamage;
}

void CBossBattleEvent::SortUsers(std::vector<BOSSBATTLE_USER *> & vtUsers)
{
	vtUsers.clear();

	for (int i = 0; i < BOSSBATTLE_MAX_USER; i++)
	{
		int iIndex = this->m_User[i].iIndex;

		if (iIndex != -1 && gObjIsConnected(iIndex) == TRUE && gObj[iIndex].MapNumber == BOSSBATTLE_MAP)
		{
			vtUsers.push_back(&this->m_User[i]);
		}
	}

	std::stable_sort(vtUsers.begin(), vtUsers.end(), SortByDamage);
}

// dump 1402C5310: 1 = highest damage, 2 = last hit on the second boss (both with DamageToSuccess)
int CBossBattleEvent::GetMissionUser(int iMission)
{
	int iIndex = -1;

	if (iMission == BOSSBATTLE_MISSION_TOP_DAMAGE)
	{
		std::vector<BOSSBATTLE_USER *> vtUsers;

		this->SortUsers(vtUsers);

		if (vtUsers.empty() == false && vtUsers[0]->iDamage >= this->m_iDamageToSuccess)
		{
			iIndex = vtUsers[0]->iIndex;
		}
	}
	else if (iMission == BOSSBATTLE_MISSION_LAST_HIT)
	{
		for (int i = 0; i < BOSSBATTLE_MAX_USER; i++)
		{
			if (this->m_User[i].iIndex != -1 && this->m_User[i].iDamage >= this->m_iDamageToSuccess && this->m_User[i].bLastHit == true)
			{
				iIndex = this->m_User[i].iIndex;
				break;
			}
		}
	}

	if (ObjectMaxRange(iIndex) == TRUE)
	{
		g_Log.Add("[Boss Battle] Mission[%d] UserInfo[%d]: [%s][%s]", iMission, iIndex, gObj[iIndex].AccountID, gObj[iIndex].Name);
	}

	return iIndex;
}

// dump 1402C5550 / 1402C49C0
void CBossBattleEvent::SendNotice(BYTE btCode)
{
	PMSG_BOSSBATTLE_NOTICE pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
	pMsg.btCode = btCode;

	for (int i = 0; i < BOSSBATTLE_MAX_USER; i++)
	{
		int iIndex = this->m_User[i].iIndex;

		if (iIndex != -1 && gObjIsConnected(iIndex) == TRUE && gObj[iIndex].Type == OBJ_USER && gObj[iIndex].MapNumber == BOSSBATTLE_MAP)
		{
			IOCP.DataSend(iIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}
}

// dump 1402C5590: boss life and the damage ranking around each player
void CBossBattleEvent::SendRanking()
{
	if (this->m_iBossClass[0] == -1 || this->m_iBossClass[1] == -1 || this->m_iBossIndex[0] == -1 || this->m_iBossIndex[1] == -1)
	{
		return;
	}

	PMSG_BOSSBATTLE_RANKING pMsg;
	std::vector<BOSSBATTLE_USER *> vtUsers;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0x00, sizeof(pMsg));
	pMsg.iBossClass1 = this->m_iBossClass[0];
	pMsg.iBossIndex1 = this->m_iBossIndex[0];
	pMsg.fBossMaxLife1 = gObj[this->m_iBossIndex[0]].MaxLife + gObj[this->m_iBossIndex[0]].AddLife;
	pMsg.fBossLife1 = gObj[this->m_iBossIndex[0]].Life;
	pMsg.iBossClass2 = this->m_iBossClass[1];
	pMsg.iBossIndex2 = this->m_iBossIndex[1];
	pMsg.fBossMaxLife2 = gObj[this->m_iBossIndex[1]].MaxLife + gObj[this->m_iBossIndex[1]].AddLife;
	pMsg.fBossLife2 = gObj[this->m_iBossIndex[1]].Life;

	this->SortUsers(vtUsers);

	if (vtUsers.empty() == true)
	{
		return;
	}

	memcpy(pMsg.szTopName, gObj[vtUsers[0]->iIndex].Name, MAX_ACCOUNT_LEN);
	pMsg.iTopDamage = vtUsers[0]->iDamage;

	for (size_t i = 0; i < vtUsers.size(); i++)
	{
		memset(pMsg.szPrevName, 0, sizeof(pMsg.szPrevName));
		memset(pMsg.szNextName, 0, sizeof(pMsg.szNextName));
		memset(pMsg.szName, 0, sizeof(pMsg.szName));
		pMsg.iPrevDamage = 0;
		pMsg.iNextDamage = 0;

		pMsg.iRank = i + 1;
		memcpy(pMsg.szName, gObj[vtUsers[i]->iIndex].Name, MAX_ACCOUNT_LEN);
		pMsg.iDamage = vtUsers[i]->iDamage;

		if (i > 0)
		{
			memcpy(pMsg.szPrevName, gObj[vtUsers[i - 1]->iIndex].Name, MAX_ACCOUNT_LEN);
			pMsg.iPrevDamage = vtUsers[i - 1]->iDamage;
		}

		if (i + 1 < vtUsers.size())
		{
			memcpy(pMsg.szNextName, gObj[vtUsers[i + 1]->iIndex].Name, MAX_ACCOUNT_LEN);
			pMsg.iNextDamage = vtUsers[i + 1]->iDamage;
		}

		IOCP.DataSend(vtUsers[i]->iIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// dump GCAnsBossBattleEventResult 1402C59B0
void CBossBattleEvent::SendResult()
{
	if (this->m_iUserCount <= 0)
	{
		return;
	}

	PMSG_BOSSBATTLE_RESULT pMsg;
	int iTop = this->m_iMissionUser[BOSSBATTLE_MISSION_TOP_DAMAGE];
	int iLastHit = this->m_iMissionUser[BOSSBATTLE_MISSION_LAST_HIT];

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0x12, sizeof(pMsg));

	if (iTop != -1)
	{
		memcpy(pMsg.szTopDamageName, gObj[iTop].Name, MAX_ACCOUNT_LEN);
	}

	if (iLastHit != -1)
	{
		memcpy(pMsg.szLastHitName, gObj[iLastHit].Name, MAX_ACCOUNT_LEN);
	}

	for (int i = 0; i < BOSSBATTLE_MAX_USER; i++)
	{
		int iIndex = this->m_User[i].iIndex;

		if (iIndex != -1 && gObjIsConnected(iIndex) == TRUE && gObj[iIndex].MapNumber == BOSSBATTLE_MAP)
		{
			memcpy(pMsg.szName, gObj[iIndex].Name, MAX_ACCOUNT_LEN);
			pMsg.iDamage = this->m_User[i].iDamage;
			IOCP.DataSend(iIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}
}

// dump 1402C5D70 / 1404380F0: Gremory Case reward types 22 (main) and 23 (bonus), with the days of those GremoryCase.xml
// Use Types (14043A280 at 1402C5E7C / 1402C60B1 / 1402C62E1)
void CBossBattleEvent::GiveReward(int aIndex, int iMission)
{
	BOSSBATTLE_REWARD * lpReward = &this->m_Reward[iMission];

	if (lpReward->bLoaded == false)
	{
		return;
	}

	int iRewardSource = (iMission == BOSSBATTLE_MISSION_DAMAGE) ? GC_REWARD_BOSS_BATTLE_MAIN : GC_REWARD_BOSS_BATTLE_BONUS;
	int iExpireDays = g_GremoryCase.GetRewardExpiryTime(iRewardSource);

	for (int i = 0; i < 3; i++)
	{
		if (lpReward->iItemCode[i] == -1)
		{
			continue;
		}

		for (int n = 0; n < lpReward->iCount[i]; n++)
		{
			_stGremoryCaseItem stItem;

			stItem.btStorageType = GC_STORAGE_CHARACTER;
			stItem.btRewardSource = iRewardSource;
			stItem.wItemID = lpReward->iItemCode[i];
			stItem.btItemDurability = 1;

			g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, iExpireDays);
		}
	}

	g_Log.Add("[Boss Battle] Reward Mission[%d] [%s][%s]", iMission, gObj[aIndex].AccountID, gObj[aIndex].Name);
}

void CBossBattleEvent::GiveRewards()
{
	for (int i = 0; i < BOSSBATTLE_MAX_USER; i++)
	{
		int iIndex = this->m_User[i].iIndex;

		if (iIndex == -1 || gObjIsConnected(iIndex) == FALSE || gObj[iIndex].MapNumber != BOSSBATTLE_MAP ||
			this->m_User[i].iDamage < this->m_iDamageToSuccess)
		{
			continue;
		}

		g_SeasonPassMng.MissionProgress(iIndex, SEASONPASS_MISSION_BOSS_BATTLE_DAMAGE, 1);	// dump 1402C5E13: one per successful user

		this->GiveReward(iIndex, BOSSBATTLE_MISSION_DAMAGE);
		g_BagManager.GiveRuudBox(iIndex);

		if (iIndex == this->m_iMissionUser[BOSSBATTLE_MISSION_TOP_DAMAGE])
		{
			this->GiveReward(iIndex, BOSSBATTLE_MISSION_TOP_DAMAGE);
		}

		if (iIndex == this->m_iMissionUser[BOSSBATTLE_MISSION_LAST_HIT])
		{
			this->GiveReward(iIndex, BOSSBATTLE_MISSION_LAST_HIT);
		}
	}
}

// dump 1403E93C0
void CBossBattleEvent::SendEventState(int aIndex, BYTE btState)
{
	g_EventMapPoint.SendEventState(aIndex, BOSSBATTLE_EVENT_TYPE, btState);
}

// dump 1403E95D0: kept for the logins and the map moves, to the users that can see it
void CBossBattleEvent::BroadcastEventState(BYTE btState)
{
	g_EventMapPoint.SetLocalEventState(BOSSBATTLE_EVENT_TYPE, btState);
}

// S22 IGC.GameServer_R_dump.exe sub_1402C5B20: signed 64-bit hit, bounded 32-bit event score.
// Local correction: prevent signed overflow before the original 2,000,000,000 score cap.
void CBossBattleEvent::OnDamage(int aIndex, int iTargetIndex, INT64 iDamage)
{
	if (iDamage <= 0 || ObjectMaxRange(aIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (gObjIsConnected(aIndex) == FALSE || lpObj->Type != OBJ_USER || lpObj->MapNumber != BOSSBATTLE_MAP)
	{
		return;
	}

	int iSlot = this->GetUserSlot(aIndex);

	if (iSlot == -1 || gObjIsConnected(iTargetIndex) == FALSE || lpTarget->Type != OBJ_MONSTER || lpTarget->MapNumber != BOSSBATTLE_MAP)
	{
		return;
	}

	if (iTargetIndex != this->m_iBossIndex[0] && iTargetIndex != this->m_iBossIndex[1])
	{
		return;
	}

	BOSSBATTLE_USER* lpUser = &this->m_User[iSlot];
	// The original adds signed QWORD damage, then caps the DWORD score at 2,000,000,000.
	// Compare the remaining allowance first so a positive INT64 input cannot wrap the sum.
	INT64 i64Damage = (iDamage > 2000000000LL - lpUser->iDamage) ? 2000000000LL : (INT64)lpUser->iDamage + iDamage;

	lpUser->iDamage = (int)i64Damage;

	// S22 updates the timestamp on every qualifying hit, not just the first crossing.
	if (lpUser->iDamage >= this->m_iDamageToSuccess)
	{
		lpUser->tSuccess = time(NULL);
	}

	this->SendRanking();
}

// dump 1402C5C70 (gObjLifeCheck): the killer of the second boss gets the last hit
void CBossBattleEvent::OnMonsterDie(int aIndex, int iTargetIndex)
{
	if (this->m_iState != BOSSBATTLE_STATE_PLAYING || ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	int iSlot = this->GetUserSlot(aIndex);
	int iOther = -1;

	if (iTargetIndex == this->m_iBossIndex[0])
	{
		iOther = this->m_iBossIndex[1];
	}
	else if (iTargetIndex == this->m_iBossIndex[1])
	{
		iOther = this->m_iBossIndex[0];
	}

	if (iSlot == -1 || ObjectMaxRange(iOther) == FALSE)
	{
		return;
	}

	if (gObj[iOther].Life <= 0.0f || gObj[iOther].Live != TRUE)
	{
		this->m_User[iSlot].bLastHit = true;
	}
}

// dump CGReqBossBattleEventEnter 1402C4A50 (83:15)
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
void CBossBattleEvent::CGReqEnter(int aIndex) // dump 1402C4A50
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected <= PLAYER_LOGGED || (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 12))
	{
		return;
	}

	PMSG_ANS_BOSSBATTLE_ENTER pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0xFB, sizeof(pMsg));
	pMsg.iResult = 0;

	int iTicketPos = -1;
	int iPassPos = -1;

	for (int i = INVENTORY_BAG_START; i < MAIN_INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && lpObj->pInventory[i].m_Type == BOSSBATTLE_TICKET)
		{
			iTicketPos = i;
			break;
		}
	}

	if (lpObj->m_PlayerData->m_bEventMapEnterLoaded == false)
	{
		g_EventMapPoint.GDReqEnterCount(lpObj);
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: Event Entry Limit not received", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -11;
	}
	// dump 1402C4B97..1402C4C1A: right after the loaded check, the daily entry limit (the VIP one 1404B6790 (2, 6) for a VIP
	// user) over which an entry pass (13,479) is needed; the pass is used only after the move to the event map
	else if (g_EventMapPoint.CheckEnterLimit(lpObj, EVENTMAP_BOSSBATTLE, &iPassPos) != EVENTMAP_ENTER_OK)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: Event Entry Limit reached", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -12;
	}
	else if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: Personal Store is open", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -10;
	}
	else if (iTicketPos == -1 || lpObj->pInventory[iTicketPos].m_Durability <= 0.0f)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: Ticket Item is Durability zero", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -9;
	}
	else if (lpObj->m_PK_Level >= 5)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: Has PK Level", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -8;
	}
	else if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: SelfDefense Active", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -8;
	}
	else if (this->m_iEnterMoney > 0 && lpObj->m_PlayerData->Money < this->m_iEnterMoney)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: No Money", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -7;
	}
	else if (lpObj->m_PlayerData->ChangeUP < 3)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: No 4th ChangeUP", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -6;
	}
	else if (this->m_iUserCount >= this->m_iMaxUser)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: Max User Reached", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -5;
	}
	else if (this->m_iState != BOSSBATTLE_STATE_CLOSED)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: Invalid BossBattle State", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -4;
	}
	else if (this->m_bEntryOpen == false)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: No Entry Time", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -3;
	}
	else if (this->AddUser(aIndex) == -1)
	{
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: EnterCheck == -1", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -2;
	}
	else if (gObjMoveGate(aIndex, BOSSBATTLE_ENTER_GATE) == FALSE)
	{
		// the dump keeps the user it added (no leave)
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Error: MoveGate Fail", lpObj->AccountID, lpObj->Name);
		pMsg.iResult = -1;
	}
	else
	{
		// the dump takes the entry money (0 included) and sends it
		lpObj->m_PlayerData->Money -= this->m_iEnterMoney;
		GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);

		CItem* lpTicket = &lpObj->pInventory[iTicketPos];

		lpTicket->m_Durability -= 1.0f;

		if (lpTicket->m_Durability <= 0.0f)
		{
			gObjInventoryDeleteItem(aIndex, iTicketPos);
			GSProtocol.GCInventoryItemDeleteSend(aIndex, iTicketPos, 0);
		}
		else
		{
			GSProtocol.GCItemDurSend(aIndex, iTicketPos, (BYTE)lpTicket->m_Durability, 0);
		}

		// dump 1402C5051..1402C5099: the entry pass found over the limit loses one durability the same way
		if (iPassPos >= 0)
		{
			CItem* lpPass = &lpObj->pInventory[iPassPos];

			lpPass->m_Durability -= 1.0f;

			if (lpPass->m_Durability <= 0.0f)
			{
				gObjInventoryDeleteItem(aIndex, iPassPos);
				GSProtocol.GCInventoryItemDeleteSend(aIndex, iPassPos, 0);
			}
			else
			{
				GSProtocol.GCItemDurSend(aIndex, iPassPos, (BYTE)lpPass->m_Durability, 0);
			}
		}

		this->SendEventState(aIndex, 2);
		g_Log.Add("[Boss Battle][ReqEnter][%s][%s] Success.", lpObj->AccountID, lpObj->Name);
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
