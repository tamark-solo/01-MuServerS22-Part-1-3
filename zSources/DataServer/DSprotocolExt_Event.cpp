//////////////////////////////////////////////////////////////////////
// DSprotocolExt_Event.cpp
// S22: DataServer heads 79 (play time event), 7A (anniversary), 7B (blessing box), BC (hunting record),
// EE (ManualPlayServer play time), F0 (Illusion Temple League, answers with head 7E), FF (EG quest system).
#include "stdafx.h"
#include "DSprotocolExt.h"
#include "DSprotocolExt_Internal.h"
#include "giocp.h"
#include "TLog.h"
#include "winutil.h"
#include "ServerEngine.h"
#include "DSprotocol2_Util.h"

// ---------------------------------------------------------------------------------------------
// 0x79 play time event

// 14002A7E0
void DSExt_PlayTimeEventLoad(int aIndex, SDHP_PLAYTIME_EVENT_INFO * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_PlayTimeDB;
	SDHP_PLAYTIME_EVENT_INFO pMsg;
	SQLRETURN Result;

	if ( Query.ExecQuery("EXEC IGC_PlayTimeEventLoad '%s'", SQL_ESCAPE(aRecv->szName)) == FALSE ||
		(Result = Query.Fetch()) == SQL_ERROR )
	{
		Query.Close();
		return;
	}

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x79, 0x01, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;
	memcpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN + 1);

	if ( Result != SQL_NO_DATA )	// no row yet: zeros, the GameServer waits for an answer before it counts and saves
	{
		pMsg.btCompleteGrade = Query.GetAsInteger("CompleteGrade");
		pMsg.btItemRecvGrade = Query.GetAsInteger("ItemRecvGrade");
		pMsg.iPlayTime = Query.GetAsInteger("PlayTime");
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14002A920
void DSExt_PlayTimeEventSave(SDHP_PLAYTIME_EVENT_INFO * aRecv)
{
	g_DSProtocolExtDB.m_PlayTimeDB.ExecQuery("EXEC IGC_PlayTimeEventSave '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szName),
		aRecv->btCompleteGrade, aRecv->btItemRecvGrade, aRecv->iPlayTime);
}

// ---------------------------------------------------------------------------------------------
// 0x7A anniversary quest / reward

// Answer C2:7A:<sub> of 14002A960 / 14002ABD0
static void DSExt_AnniversarySendList(int aIndex, SDHP_REQ_ANNIVERSARY_INFO_LOAD * aRecv, BYTE btSubCode, LPBYTE btBuffer, int iSize, BYTE btCount)
{
	SDHP_ANS_ANNIVERSARY_INFO_LOAD * lpMsg = (SDHP_ANS_ANNIVERSARY_INFO_LOAD *)btBuffer;

	PHeadSubSetW((LPBYTE)lpMsg, 0x7A, btSubCode, iSize);
	lpMsg->btPad05[0] = 0;
	lpMsg->btPad05[1] = 0;
	lpMsg->btPad05[2] = 0;
	lpMsg->iUserIndex = aRecv->iUserIndex;
	memcpy(lpMsg->szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN + 1);
	lpMsg->btCount = btCount;

	DataSend(aIndex, btBuffer, iSize);
}

// 14002A960
void DSExt_AnniversaryQuestLoad(int aIndex, SDHP_REQ_ANNIVERSARY_INFO_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_AnniversaryDB;
	BYTE btBuffer[0x1000];
	ANNIVERSARY_QUEST_DATA Data;
	int iSize = sizeof(SDHP_ANS_ANNIVERSARY_INFO_LOAD);
	BYTE btCount = 0;
	SQLRETURN Result;

	memset(btBuffer, 0, sizeof(btBuffer));

	if ( Query.ExecQuery("SELECT QuestIndex, ObjectiveCount FROM IGC_AnniversaryQuestInfo WHERE AccountID = '%s'", SQL_ESCAPE(aRecv->szAccountID)) == FALSE )
	{
		Query.Close();
		return;
	}

	Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		if ( iSize + sizeof(Data) > sizeof(btBuffer) )	// not in the dump (no bound check)
		{
			break;
		}

		memset(&Data, 0, sizeof(Data));
		Data.btQuestIndex = Query.GetAsInteger("QuestIndex");
		Data.iObjectiveCount = Query.GetAsInteger("ObjectiveCount");

		memcpy(&btBuffer[iSize], &Data, sizeof(Data));
		iSize += sizeof(Data);
		btCount++;

		Result = Query.Fetch();
	}

	Query.Close();

	DSExt_AnniversarySendList(aIndex, aRecv, 0x00, btBuffer, iSize, btCount);
}

// 14002AAD0
void DSExt_AnniversaryQuestSave(SDHP_REQ_ANNIVERSARY_INFO_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_AnniversaryDB;
	ANNIVERSARY_QUEST_DATA * lpData = (ANNIVERSARY_QUEST_DATA *)((LPBYTE)aRecv + sizeof(SDHP_REQ_ANNIVERSARY_INFO_SAVE));
	SQLRETURN Result;

	for ( int i = 0; i < aRecv->btCount; i++ )
	{
		if ( lpData[i].btQuestIndex == 0xFF )
		{
			continue;
		}

		Query.ExecQuery("SELECT AccountID FROM IGC_AnniversaryQuestInfo WHERE AccountID = '%s' AND QuestIndex = %d", SQL_ESCAPE(aRecv->szAccountID), lpData[i].btQuestIndex);

		if ( (Result = Query.Fetch()) != SQL_NO_DATA && Result != SQL_ERROR )
		{
			Query.Close();
			Query.ExecQuery("UPDATE IGC_AnniversaryQuestInfo SET ObjectiveCount = %d WHERE AccountID = '%s' AND QuestIndex = %d", lpData[i].iObjectiveCount, SQL_ESCAPE(aRecv->szAccountID), lpData[i].btQuestIndex);
		}
		else
		{
			Query.Close();
			Query.ExecQuery("INSERT INTO IGC_AnniversaryQuestInfo (AccountID, QuestIndex, ObjectiveCount) VALUES ('%s', %d, %d)", SQL_ESCAPE(aRecv->szAccountID), lpData[i].btQuestIndex, lpData[i].iObjectiveCount);
		}
	}
}

// 14002ABD0
void DSExt_AnniversaryRewardLoad(int aIndex, SDHP_REQ_ANNIVERSARY_INFO_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_AnniversaryDB;
	BYTE btBuffer[0x1000];
	ANNIVERSARY_REWARD_DATA Data;
	int iSize = sizeof(SDHP_ANS_ANNIVERSARY_INFO_LOAD);
	BYTE btCount = 0;
	SQLRETURN Result;

	memset(btBuffer, 0, sizeof(btBuffer));

	if ( Query.ExecQuery("SELECT EventLevel, RewardStatus FROM IGC_AnniversaryRewardInfo WHERE AccountID = '%s'", SQL_ESCAPE(aRecv->szAccountID)) == FALSE )
	{
		Query.Close();
		return;
	}

	Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		if ( iSize + sizeof(Data) > sizeof(btBuffer) )	// not in the dump (no bound check)
		{
			break;
		}

		memset(&Data, 0, sizeof(Data));
		Data.iEventLevel = Query.GetAsInteger("EventLevel");
		Data.btRewardStatus = Query.GetAsInteger("RewardStatus");

		memcpy(&btBuffer[iSize], &Data, sizeof(Data));
		iSize += sizeof(Data);
		btCount++;

		Result = Query.Fetch();
	}

	Query.Close();

	DSExt_AnniversarySendList(aIndex, aRecv, 0x02, btBuffer, iSize, btCount);
}

// 14002AD40
void DSExt_AnniversaryRewardSave(SDHP_REQ_ANNIVERSARY_INFO_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_AnniversaryDB;
	ANNIVERSARY_REWARD_DATA * lpData = (ANNIVERSARY_REWARD_DATA *)((LPBYTE)aRecv + sizeof(SDHP_REQ_ANNIVERSARY_INFO_SAVE));
	SQLRETURN Result;

	for ( int i = 0; i < aRecv->btCount; i++ )
	{
		if ( lpData[i].iEventLevel == -1 )
		{
			continue;
		}

		Query.ExecQuery("SELECT AccountID FROM IGC_AnniversaryRewardInfo WHERE AccountID = '%s' AND EventLevel = %d", SQL_ESCAPE(aRecv->szAccountID), lpData[i].iEventLevel);

		if ( (Result = Query.Fetch()) != SQL_NO_DATA && Result != SQL_ERROR )
		{
			Query.Close();
			Query.ExecQuery("UPDATE IGC_AnniversaryRewardInfo SET RewardStatus = %d WHERE AccountID = '%s' AND EventLevel = %d", lpData[i].btRewardStatus, SQL_ESCAPE(aRecv->szAccountID), lpData[i].iEventLevel);
		}
		else
		{
			Query.Close();
			Query.ExecQuery("INSERT INTO IGC_AnniversaryRewardInfo (AccountID, EventLevel, RewardStatus) VALUES ('%s', %d, %d)", SQL_ESCAPE(aRecv->szAccountID), lpData[i].iEventLevel, lpData[i].btRewardStatus);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// 0x7B blessing box

// 14002AE40
void DSExt_BlessingBoxLoadRegen(int aIndex, SDHP_BLESSINGBOX_REGEN * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_BlessingBoxDB;
	SDHP_BLESSINGBOX_REGEN pMsg;
	SQLRETURN Result;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x00, sizeof(pMsg));

	pMsg.iValue = aRecv->iValue;
	pMsg.btRegenMonster = 0;

	Query.ExecQuery("EXEC IGC_BlessingBoxLoadRegen %d", aRecv->iValue);

	if ( (Result = Query.Fetch()) != SQL_NO_DATA && Result != SQL_ERROR )
	{
		pMsg.btRegenMonster = Query.GetAsInteger("RegenMonster");
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14002AEF0
void DSExt_BlessingBoxSaveRegen(SDHP_BLESSINGBOX_REGEN * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_BlessingBoxDB;

	Query.ExecQuery("EXEC IGC_BlessingBoxSaveRegen %d, %d", aRecv->iValue, aRecv->btRegenMonster);
	Query.Close();
}

// 14002AF20
void DSExt_BlessingBoxGetUser(int aIndex, SDHP_BLESSINGBOX_USER * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_BlessingBoxDB;
	SDHP_BLESSINGBOX_USER pMsg;
	SQLRETURN Result;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x02, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;
	memcpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN + 1);

	Query.ExecQuery("EXEC IGC_BlessingBoxGetUser '%s'", SQL_ESCAPE(pMsg.szName));

	if ( (Result = Query.Fetch()) == SQL_NO_DATA || Result == SQL_ERROR )
	{
		pMsg.btResult = 0;
	}
	else
	{
		pMsg.btResult = 1;
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14002AFF0
void DSExt_BlessingBoxAddUser(SDHP_REQ_BLESSINGBOX_ADD_USER * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_BlessingBoxDB;

	Query.ExecQuery("EXEC IGC_BlessingBoxAddUser '%s', %d", SQL_ESCAPE(aRecv->szName), aRecv->btSkillGetType);
	Query.Close();
}

// 14002B020
void DSExt_BlessingBoxIncSpread(SDHP_REQ_BLESSINGBOX_ADD_USER * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_BlessingBoxDB;

	Query.ExecQuery("EXEC IGC_BlessingBoxIncSpread '%s'", SQL_ESCAPE(aRecv->szName));
	Query.Close();
}

// 14002B050
void DSExt_BlessingBoxRanking(int aIndex, SDHP_REQ_BLESSINGBOX_RANKING * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_BlessingBoxDB;
	SDHP_ANS_BLESSINGBOX_RANKING pMsg;
	SQLRETURN Result;
	int iCount;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x05, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;

	Query.ExecQuery("SELECT TOP 5 Name FROM IGC_BlessingBox_Character WHERE SkillGetType = 0 ORDER BY AcquireDate ASC");

	iCount = 0;
	Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		Query.GetAsString("Name", pMsg.szWaitName[iCount], MAX_ACCOUNT_LEN + 1);
		iCount++;

		if ( iCount >= 5 )
		{
			break;
		}

		Result = Query.Fetch();
	}

	Query.Close();

	Query.ExecQuery("SELECT TOP 3 Name, SpreadCount FROM IGC_BlessingBox_Character ORDER BY SpreadCount DESC");

	iCount = 0;
	Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		Query.GetAsString("Name", pMsg.szSpreadName[iCount], MAX_ACCOUNT_LEN + 1);
		pMsg.iSpreadCount[iCount] = Query.GetAsInteger("SpreadCount");
		iCount++;

		if ( iCount >= 3 )
		{
			break;
		}

		Result = Query.Fetch();
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// ---------------------------------------------------------------------------------------------
// 0xBC hunting record

// Reads the columns of a hunting record row (140023DA0 / 140024480)
static void DSExt_GetHuntingRecord(CQuery & Query, HUNTING_RECORD_DATA * lpData)
{
	lpData->btMapIndex = Query.GetAsInteger("MapIndex");
	lpData->iYear = Query.GetAsInteger("mYear");
	lpData->btMonth = Query.GetAsInteger("mMonth");
	lpData->btDay = Query.GetAsInteger("mDay");
	lpData->iCurrentLevel = Query.GetAsInteger("CurrentLevel");
	lpData->iHuntingAccrueSecond = Query.GetAsInteger("HuntingAccrueSecond");
	lpData->i64NormalAccrueDamage = Query.GetAsInteger64("NormalAccrueDamage");
	lpData->i64PentagramAccrueDamage = Query.GetAsInteger64("PentagramAccrueDamage");
	lpData->iHealAccrueValue = Query.GetAsInteger("HealAccrueValue");
	lpData->iMonsterKillCount = Query.GetAsInteger("MonsterKillCount");
	lpData->i64AccrueExp = Query.GetAsInteger64("AccrueExp");
	lpData->i64BaseExp = Query.GetAsInteger64("BaseExp");
	lpData->i64BonusExp = Query.GetAsInteger64("BonusExp");
	lpData->iClass = Query.GetAsInteger("Class");
	lpData->iMaxNormalDamage = Query.GetAsInteger("MaxNormalDamage");
	lpData->iMinNormalDamage = Query.GetAsInteger("MinNormalDamage");
	lpData->iMaxPentagramDamage = Query.GetAsInteger("MaxPentagramDamage");
	lpData->iMinPentagramDamage = Query.GetAsInteger("MinPentagramDamage");
	lpData->iGetNormalAccrueDamage = Query.GetAsInteger("GetNormalAccrueDamage");
	lpData->iGetPentagramAccrueDamage = Query.GetAsInteger("GetPentagramAccrueDamage");
}

// 140023DA0
void DSExt_HuntingRecordLoad(int aIndex, SDHP_REQ_HUNTING_RECORD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HuntingDB;
	BYTE btBuffer[0x6000];
	SDHP_ANS_HUNTING_RECORD_LOAD * lpMsg = (SDHP_ANS_HUNTING_RECORD_LOAD *)btBuffer;
	HUNTING_RECORD_DATA Data;
	int iSize = sizeof(SDHP_ANS_HUNTING_RECORD_LOAD);
	int iCount = 0;
	SQLRETURN Result;

	if ( aRecv == NULL )
	{
		return;
	}

	memset(btBuffer, 0, sizeof(btBuffer));

	if ( Query.ExecQuery("EXEC IGC_HuntingRecordLoad '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->btMapIndex) == FALSE )
	{
		Query.Close();
		return;
	}

	Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		DSExt_GetHuntingRecord(Query, &Data);

		memcpy(&btBuffer[iSize], &Data, sizeof(Data));
		iSize += sizeof(Data);
		iCount++;

		if ( iCount >= 200 )
		{
			break;
		}

		Result = Query.Fetch();
	}

	Query.Close();

	PHeadSubSetW((LPBYTE)lpMsg, 0xBC, 0x10, iSize);
	lpMsg->btCount = iCount;
	lpMsg->btMapIndex = aRecv->btMapIndex;
	lpMsg->btValue21 = aRecv->btValue21;
	lpMsg->btValue22 = aRecv->btValue22;
	lpMsg->iUserIndex = aRecv->iUserIndex;

	DataSend(aIndex, btBuffer, iSize);
}

// 1400241F0
void DSExt_HuntingRecordSave(SDHP_REQ_HUNTING_RECORD_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HuntingDB;
	HUNTING_RECORD_DATA * lpData = (HUNTING_RECORD_DATA *)((LPBYTE)aRecv + sizeof(SDHP_REQ_HUNTING_RECORD_SAVE));

	if ( aRecv == NULL )
	{
		return;
	}

	for ( int i = 0; i < aRecv->btCount; i++ )
	{
		if ( Query.ExecQuery("EXEC IGC_HuntingRecordInfoSave '%s', '%s', %d, %d, %d, %d, %d, %d, %I64d, %I64d, %d, %d, %I64d, %I64d, %I64d, %d, %d, %d, %d, %d, %d, %d",
			SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), lpData[i].btMapIndex, lpData[i].iYear, (char)lpData[i].btMonth, (char)lpData[i].btDay,
			lpData[i].iCurrentLevel, lpData[i].iHuntingAccrueSecond, lpData[i].i64NormalAccrueDamage, lpData[i].i64PentagramAccrueDamage,
			lpData[i].iHealAccrueValue, lpData[i].iMonsterKillCount, lpData[i].i64AccrueExp, lpData[i].i64BaseExp, lpData[i].i64BonusExp,
			lpData[i].iClass, lpData[i].iMaxNormalDamage, lpData[i].iMinNormalDamage, lpData[i].iMaxPentagramDamage, lpData[i].iMinPentagramDamage,
			lpData[i].iGetNormalAccrueDamage, lpData[i].iGetPentagramAccrueDamage) == FALSE )
		{
			Query.Close();
			break;
		}
	}

	Query.Close();
}

// 140024360
void DSExt_HuntingRecordUserOpenLoad(int aIndex, SDHP_REQ_HUNTING_RECORD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HuntingDB;
	SDHP_ANS_HUNTING_RECORD_USER_OPEN pMsg;

	if ( aRecv == NULL )
	{
		return;
	}

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBC, 0x12, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;

	if ( Query.ExecQuery("EXEC IGC_HuntingRecordInfoUserOpenLoad '%s', '%s'", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName)) == FALSE ||
		Query.Fetch() == SQL_NO_DATA )
	{
		Query.Close();
		return;
	}

	pMsg.btUserOpen = Query.GetAsInteger("UserOpen");
	pMsg.btResult = 1;

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140024440
void DSExt_HuntingRecordUserOpenSave(SDHP_REQ_HUNTING_RECORD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HuntingDB;

	Query.ExecQuery("EXEC IGC_HuntingRecordInfoUserOpenSave '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->btMapIndex);
	Query.Close();
}

// 140024480
void DSExt_HuntingRecordLoadCurrent(int aIndex, SDHP_REQ_HUNTING_RECORD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HuntingDB;
	SDHP_ANS_HUNTING_RECORD_CURRENT pMsg;
	int iCount = 0;
	SQLRETURN Result;

	if ( aRecv == NULL )
	{
		return;
	}

	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.btValue2A = aRecv->btValue2A;
	pMsg.m_Data.btMapIndex = aRecv->btMapIndex;

	if ( Query.ExecQuery("EXEC IGC_HuntingRecordLoad_Current '%s', '%s', %d, %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
		aRecv->btMapIndex, aRecv->iYear, aRecv->btMonth, aRecv->btDay) == FALSE )
	{
		Query.Close();
		return;
	}

	Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		DSExt_GetHuntingRecord(Query, &pMsg.m_Data);	// only the last row is sent
		iCount++;

		if ( iCount >= 200 )
		{
			break;
		}

		Result = Query.Fetch();
	}

	pMsg.btCount = iCount;

	Query.Close();

	PHeadSubSetW((LPBYTE)&pMsg, 0xBC, 0x14, sizeof(pMsg));

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140024790
void DSExt_HuntingRecordDelete(SDHP_REQ_HUNTING_RECORD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HuntingDB;

	if ( aRecv == NULL )
	{
		return;
	}

	if ( aRecv->iYear != 0 )
	{
		Query.ExecQuery("EXEC IGC_HuntingRecordDelete '%s', '%s', %d, %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
			aRecv->btMapIndex, aRecv->iYear, aRecv->btMonth, aRecv->btDay);
		Query.Close();
	}
	else
	{
		Query.ExecQuery("EXEC IGC_HuntingRecordDeleteMapAll '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->btMapIndex);
		Query.Close();
	}
}

// ---------------------------------------------------------------------------------------------
// 0xEE ManualPlayServer play time

// 14002C9C0
void DSExt_ManualPlayTimeLoad(int aIndex, SDHP_REQ_MANUAL_PLAY_TIME_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_ManualPlayDB;
	SDHP_ANS_MANUAL_PLAY_TIME_LOAD pMsg;

	if ( aRecv == NULL )
	{
		return;
	}

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xEE, 0x00, sizeof(pMsg));

	if ( Query.ExecQuery("EXEC IGC_Get_ManualPlayServer_PlayTime '%s'", SQL_ESCAPE(aRecv->szName)) == FALSE )
	{
		return;
	}

	if ( Query.Fetch() == SQL_NO_DATA )
	{
		Query.Close();
		return;
	}

	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.btValue = aRecv->btValue;
	memcpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN + 1);
	pMsg.i64Value1 = Query.GetAsInteger64(0);
	pMsg.i64Value2 = Query.GetAsInteger64(1);

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14002CAD0
void DSExt_ManualPlayTimeSave(SDHP_REQ_MANUAL_PLAY_TIME_SAVE * aRecv)
{
	if ( aRecv == NULL )
	{
		return;
	}

	g_DSProtocolExtDB.m_ManualPlayDB.ExecQuery("EXEC IGC_Set_ManualPlayServer_PlayTime '%s', %I64d, %I64d", SQL_ESCAPE(aRecv->szName), aRecv->i64Value1, aRecv->i64Value2);
}

// ---------------------------------------------------------------------------------------------
// 0xF0 Illusion Temple League

// S22 IGC.DataServer_dump.exe sub_140027420: original procedure/argument order; bounded names, checked execution and cursor close. No new ACK or durable claim transaction.
void DSExt_ITLSaveGuildPoint(SDHP_REQ_ITL_SAVE_GUILD_POINT* lpMsg)
{
	if(lpMsg == NULL || memchr(lpMsg->szGuildName, 0, sizeof(lpMsg->szGuildName)) == NULL)
	{
		return;
	}
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	if(lpQuery->ExecQuery("EXEC IGC_ITL_UpdateGuildPoint '%s', %d, %d, %d, %d, %d", SQL_ESCAPE(lpMsg->szGuildName), lpMsg->iITLType, lpMsg->btWin, lpMsg->btLose, lpMsg->btOccupiedCount, lpMsg->btEnterCount) == FALSE)
	{
		lpQuery->Close();
		return;
	}
	lpQuery->Close();
}

// S22 IGC.DataServer_dump.exe sub_140027480: original procedure/argument order; bounded names, checked execution and cursor close. No new ACK or durable claim transaction.
void DSExt_ITLSaveUserPoint(SDHP_REQ_ITL_SAVE_USER_POINT* lpMsg)
{
	if(lpMsg == NULL || memchr(lpMsg->szName, 0, sizeof(lpMsg->szName)) == NULL || memchr(lpMsg->szGuildName, 0, sizeof(lpMsg->szGuildName)) == NULL)
	{
		return;
	}
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	if(lpQuery->ExecQuery("EXEC IGC_ITL_UpdateUserPoint '%s', '%s', %d, %d, %d, %d, %d, %d", SQL_ESCAPE(lpMsg->szName), SQL_ESCAPE(lpMsg->szGuildName), lpMsg->iITLType, lpMsg->iOccupiedCount, lpMsg->iKillPoint, lpMsg->iInvalidationCount, lpMsg->iEnterCount, lpMsg->iWin) == FALSE)
	{
		lpQuery->Close();
		return;
	}
	lpQuery->Close();
}

// S22 IGC.DataServer_dump.exe sub_1400273F0: original procedure/argument order; bounded names, checked execution and cursor close. No new ACK or durable claim transaction.
void DSExt_ITLRenewGuildRank(SDHP_REQ_ITL_BYTE* lpMsg)
{
	if(lpMsg == NULL || lpMsg->btValue < 1 || lpMsg->btValue > 3)
	{
		return;
	}
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	if(lpQuery->ExecQuery("EXEC IGC_ITL_RenewGuildRank %d", lpMsg->btValue) == FALSE)
	{
		lpQuery->Close();
		return;
	}
	lpQuery->Close();
}

// SDK shared serialization of S22 DS sub_140027260 and sub_1400270B0:
// preserve13-byte rows/caps56/6. Query errors never publish an empty or
// partially fetched successful replacement; SQL_NO_DATA is a valid empty list.
static void DSExt_ITLSendGuildRank(int aIndex, BYTE btSubCode, int iMaxCount)
{
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	BYTE btBuffer[0x400]{};
	SDHP_ANS_ITL_RANK* lpMsg = (SDHP_ANS_ITL_RANK*)btBuffer;
	int iSize = sizeof(SDHP_ANS_ITL_RANK);
	BYTE btCount = 0;
	SQLRETURN result = lpQuery->Fetch();
	while(result == SQL_SUCCESS || result == SQL_SUCCESS_WITH_INFO)
	{
		ITL_GUILD_RANK pInfo{};
		pInfo.btRank = lpQuery->GetAsInteger("mRank");
		lpQuery->GetAsString("mGuildName", pInfo.szGuildName, sizeof(pInfo.szGuildName));
		pInfo.szGuildName[MAX_GUILD_LEN] = 0;
		if(btSubCode == 0x02)
		{
			pInfo.btITLType = lpQuery->GetAsInteger("mITLType");
		}
		pInfo.btWin = lpQuery->GetAsInteger("mWin");
		pInfo.btLose = lpQuery->GetAsInteger("mLose");
		memcpy(&btBuffer[iSize], &pInfo, sizeof(pInfo));
		iSize += sizeof(pInfo);
		btCount++;
		if(btCount >= iMaxCount)
		{
			break;
		}
		result = lpQuery->Fetch();
	}
	lpQuery->Close();
	if(result != SQL_SUCCESS && result != SQL_SUCCESS_WITH_INFO && result != SQL_NO_DATA)
	{
		return;
	}
	PHeadSubSetW((LPBYTE)lpMsg, 0x7E, btSubCode, iSize);
	lpMsg->btCount = btCount;
	DataSend(aIndex, btBuffer, iSize);
}

// S22 IGC.DataServer_dump.exe sub_140027260: original query/cap; no successful rank response on failed execution.
void DSExt_ITLGetGuildRank(int aIndex)
{
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	if(lpQuery->ExecQuery("EXEC IGC_ITL_GetGuildRank") == FALSE)
	{
		lpQuery->Close();
		return;
	}
	DSExt_ITLSendGuildRank(aIndex, 0x01, MAX_ITL_GUILD_RANK);
}

// S22 IGC.DataServer_dump.exe sub_1400270B0: original query/cap; no successful rank response on failed execution.
void DSExt_ITLGetTournament(int aIndex, SDHP_REQ_ITL_BYTE* lpMsg)
{
	if(lpMsg == NULL || lpMsg->btValue < 2 || lpMsg->btValue > 3)
	{
		return;
	}
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	if(lpQuery->ExecQuery("EXEC IGC_ITL_GetTournament %d", lpMsg->btValue) == FALSE)
	{
		lpQuery->Close();
		return;
	}
	DSExt_ITLSendGuildRank(aIndex, 0x02, MAX_ITL_TOURNAMENT_RANK);
}

// S22 IGC.DataServer_dump.exe sub_1400275B0: same existing reward renewal procedure and cursor lifetime; schema/calendar unchanged.
void DSExt_ITLUserRewardRenew()
{
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;

	lpQuery->ExecQuery("EXEC IGC_ITL_UserRewardRenew");
	lpQuery->Close();
}

// S22 IGC.DataServer_dump.exe sub_140027610: original24-byte rows, at most6. Names terminated and query errors do not publish partial/empty successful reward replacements.
void DSExt_ITLGetUserRewardList(int aIndex)
{
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	BYTE btBuffer[0x400]{};
	SDHP_ANS_ITL_RANK* lpMsg = (SDHP_ANS_ITL_RANK*)btBuffer;
	ITL_USER_REWARD Data{};
	int iSize = sizeof(SDHP_ANS_ITL_RANK);
	BYTE btCount = 0;
	SQLRETURN Result;

	memset(btBuffer, 0, sizeof(btBuffer));
	memset(&Data, 0, sizeof(Data));

	if(lpQuery->ExecQuery("EXEC IGC_ITL_GetUserRewardList") == FALSE)
	{
		lpQuery->Close();
		return;
	}

	Result = lpQuery->Fetch();

	while(Result == SQL_SUCCESS || Result == SQL_SUCCESS_WITH_INFO)
	{
		Data.btRank = lpQuery->GetAsInteger("mRank");
		lpQuery->GetAsString("mUserName", Data.szName, sizeof(Data.szName));
		lpQuery->GetAsString("mGuildName", Data.szGuildName, sizeof(Data.szGuildName));
		Data.btEnterCount = lpQuery->GetAsInteger("mEnterCount");
		Data.btPoint = lpQuery->GetAsInteger("mPoint");
		Data.btGotReward = lpQuery->GetAsInteger("mGotReward");
		Data.szName[MAX_ACCOUNT_LEN] = 0;
		Data.szGuildName[MAX_GUILD_LEN] = 0;

		memcpy(&btBuffer[iSize], &Data, sizeof(Data));
		iSize += sizeof(Data);
		btCount++;

		if(btCount >= MAX_ITL_USER_REWARD)
		{
			break;
		}

		Result = lpQuery->Fetch();
	}

	lpQuery->Close();
	if(Result != SQL_SUCCESS && Result != SQL_SUCCESS_WITH_INFO && Result != SQL_NO_DATA)
	{
		return;
	}

	PHeadSubSetW((LPBYTE)lpMsg, 0x7E, 0x09, iSize);
	lpMsg->btCount = btCount;

	DataSend(aIndex, btBuffer, iSize);
}

// S22 IGC.DataServer_dump.exe sub_1400275E0: original procedure/argument order; bounded names, checked execution and cursor close. No new ACK or durable claim transaction.
void DSExt_ITLGiveReward(SDHP_REQ_ITL_REWARD* lpMsg)
{
	if(lpMsg == NULL || memchr(lpMsg->szName, 0, sizeof(lpMsg->szName)) == NULL)
	{
		return;
	}
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	if(lpQuery->ExecQuery("EXEC IGC_ITL_GiveReward '%s'", SQL_ESCAPE(lpMsg->szName)) == FALSE)
	{
		lpQuery->Close();
		return;
	}
	lpQuery->Close();
}

// S22 IGC.DataServer_dump.exe sub_1400274F0: original procedure/column and12-byte response. A missing row means0; execution/fetch errors do not masquerade as0 admissions.
void DSExt_ITLGetGuildCount(int aIndex, SDHP_REQ_ITL_GUILD_COUNT* lpMsg)
{
	if(lpMsg == NULL || memchr(lpMsg->szGuildName, 0, sizeof(lpMsg->szGuildName)) == NULL)
	{
		return;
	}
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	if(lpQuery->ExecQuery("EXEC IGC_ITL_GetGuildCnt '%s'", SQL_ESCAPE(lpMsg->szGuildName)) == FALSE)
	{
		lpQuery->Close();
		return;
	}
	SDHP_ANS_ITL_ENTER_COUNT pMsg{};
	SQLRETURN result = lpQuery->Fetch();
	if(result == SQL_SUCCESS || result == SQL_SUCCESS_WITH_INFO)
	{
		pMsg.btCount = lpQuery->GetAsInteger("mEnterCount");
	}
	lpQuery->Close();
	if(result != SQL_SUCCESS && result != SQL_SUCCESS_WITH_INFO && result != SQL_NO_DATA)
	{
		return;
	}
	PHeadSubSetB((LPBYTE)&pMsg, 0x7E, 0x04, sizeof(pMsg));
	pMsg.iUserIndex = lpMsg->iUserIndex;
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22 IGC.DataServer_dump.exe sub_1400277F0: original procedure/column and12-byte response. A missing row means0; execution/fetch errors do not masquerade as0 admissions.
void DSExt_ITLGetUserEnterCount(int aIndex, SDHP_REQ_ITL_NAME* lpMsg)
{
	if(lpMsg == NULL || memchr(lpMsg->szName, 0, sizeof(lpMsg->szName)) == NULL)
	{
		return;
	}
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ITLDB;
	if(lpQuery->ExecQuery("EXEC IGC_ITL_GetUserEnterCnt '%s'", SQL_ESCAPE(lpMsg->szName)) == FALSE)
	{
		lpQuery->Close();
		return;
	}
	SDHP_ANS_ITL_ENTER_COUNT pMsg{};
	SQLRETURN result = lpQuery->Fetch();
	if(result == SQL_SUCCESS || result == SQL_SUCCESS_WITH_INFO)
	{
		pMsg.btCount = lpQuery->GetAsInteger(0);
	}
	lpQuery->Close();
	if(result != SQL_SUCCESS && result != SQL_SUCCESS_WITH_INFO && result != SQL_NO_DATA)
	{
		return;
	}
	PHeadSubSetB((LPBYTE)&pMsg, 0x7E, 0x05, sizeof(pMsg));
	pMsg.iUserIndex = lpMsg->iUserIndex;
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22 IGC.DataServer_dump.exe sub_1400278A0: same sender-inclusive type/group fanout through existing retained SDK DS2SendToSameGroup; original8-byte relay prefix validated by dispatcher.
void DSExt_ITLRelay(int aIndex, LPBYTE aRecv)
{
	if(aRecv == NULL)
	{
		return;
	}
	aRecv[0] = 0xC1;
	aRecv[2] = 0x7E;
	aRecv[3] = 0x0A;
	DS2SendToSameGroup(aIndex, aRecv, aRecv[1], false);
}

// ---------------------------------------------------------------------------------------------
// 0xFF EG quest system (only with g_Config.IsEGQuestSystem)

// 140027950
void EGQuestSystemLoad(int aIndex, int iUserIndex, int iCharacterID)
{
	CQuery & Query = g_DSProtocolExtDB.m_EGQuestDB;
	SDHP_ANS_EGQUEST_LOAD pMsg;

	if ( g_Config.IsEGQuestSystem == false )
	{
		return;
	}

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFF, 0x00, sizeof(pMsg));

	pMsg.iUserIndex = iUserIndex;
	pMsg.iCharacterID = iCharacterID;

	EnterCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);

	Query.ExecQuery("SELECT QuestIndex, QuestState, QuestVar, QuestStat FROM EG_QuestSystem WHERE character_id = %d", iCharacterID);

	if ( Query.Fetch() == SQL_NO_DATA )
	{
		Query.Close();
		Query.ExecQuery("INSERT INTO EG_QuestSystem (character_id, QuestIndex, QuestState, QuestVar, QuestStat ) VALUES (%d, 0, 0, 0, 0)", iCharacterID);
		Query.Close();

		pMsg.iQuestIndex = 0;
		pMsg.iQuestState = 0;
		pMsg.iQuestVar = 0;
		pMsg.iQuestStat = 0;
	}
	else
	{
		pMsg.iQuestIndex = Query.GetAsInteger("QuestIndex");
		pMsg.iQuestState = Query.GetAsInteger("QuestState");
		pMsg.iQuestVar = Query.GetAsInteger("QuestVar");
		pMsg.iQuestStat = Query.GetAsInteger("QuestStat");
		Query.Close();
	}

	LeaveCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140027AB0
void DSExt_EGQuestSave(SDHP_REQ_EGQUEST_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_EGQuestDB;

	if ( g_Config.IsEGQuestSystem == false )
	{
		return;
	}

	EnterCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);

	BOOL bResult = Query.ExecQuery("UPDATE EG_QuestSystem SET QuestIndex=%d, QuestState=%d, QuestVar=%d where character_id=%d",
		aRecv->iQuestIndex, aRecv->btQuestState, aRecv->iQuestVar, aRecv->iCharacterID);
	Query.Close();

	LeaveCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);

	g_Log.AddC(LOG_MAIN, RGB(0xFF, 0xFF, 0x00), (bResult != FALSE) ? (char *)"[QUESTSYSTEM] Save Info %d, %d, %d, %d - TRUE" : (char *)"[QUESTSYSTEM] Save Info %d, %d, %d, %d - FALSE",
		aRecv->iCharacterID, aRecv->iQuestIndex, aRecv->btQuestState, aRecv->iQuestVar);
}

// 140027B90
void DSExt_EGQuestIndexInfo(SDHP_REQ_EGQUEST_INDEX_INFO * aRecv, int aIndex)
{
	CQuery & Query = g_DSProtocolExtDB.m_EGQuestDB;
	SDHP_ANS_EGQUEST_INDEX_INFO pMsg;

	if ( g_Config.IsEGQuestSystem == false )
	{
		return;
	}

	EnterCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);

	BOOL bResult = Query.ExecQuery("SELECT SUM([QuestIndex]) AS qIndex FROM (SELECT TOP %d [QuestIndex] FROM [EG_QuestSystem] ORDER BY [QuestIndex] DESC) AS [A]", aRecv->iTopCount);

	if ( bResult == FALSE || Query.Fetch() == SQL_NO_DATA )
	{
		Query.Close();
		LeaveCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);
		return;
	}

	int iQuestIndexSum = Query.GetAsInteger("qIndex");

	Query.Close();

	LeaveCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFF, 0x01, sizeof(pMsg));
	pMsg.iQuestIndexSum = iQuestIndexSum;
	pMsg.iResult = bResult;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	g_Log.AddC(LOG_MAIN, RGB(0xFF, 0xFF, 0x00), "[GET INFO] Request QuestIndex Info btResult: %d, iCount: [%d]", pMsg.iResult, pMsg.iQuestIndexSum);
}

// 140027CC0
void DSExt_EGQuestAddStat(SDHP_REQ_EGQUEST_ADD_STAT * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_EGQuestDB;

	if ( g_Config.IsEGQuestSystem == false )
	{
		return;
	}

	EnterCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);

	BOOL bResult = Query.ExecQuery("UPDATE EG_QuestSystem SET QuestStat=QuestStat+%d where character_id=%d", aRecv->iStat, aRecv->iCharacterID);
	Query.Close();

	LeaveCriticalSection(&g_DSProtocolExtDB.m_EGQuestCriti);

	g_Log.AddC(LOG_MAIN, RGB(0xFF, 0xFF, 0x00), (bResult != FALSE) ? (char *)"[QUESTSYSTEM] Add Stats %d, %d - TRUE" : (char *)"[QUESTSYSTEM] Add Stats %d, %d - FALSE",
		aRecv->iCharacterID, aRecv->iStat);
}
