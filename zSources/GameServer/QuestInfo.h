//////////////////////////////////////////////////////////////////////
// QuestInfo.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-05-09
// ------------------------------
#ifndef QUESTINFO_H
#define QUESTINFO_H

#if _MSC_VER > 1000
#pragma once

#include <map>
#endif // _MSC_VER > 1000

#include "classdef.h"
#include "prodef.h"
#include "user.h"

#define MAX_QUEST_INFO 200
#define MAX_SUBINFO_QUEST 16	// S22 ClassQuest.xml: quest 1 has 12 Job rows (9.5: 10)
#define MAX_CONDITION_QUEST 16
#define ITEM_QUEST_DROP_PROBABILITY 1000
#define QUEST_COMPENSATION_CHANGEUP 201
#define QUEST_COMPENSATION_STATUP 200
#define QUEST_COMPENSATION_PLUSSSTAT 202
#define QUEST_COMPENSATION_COMBOSKILL 203
#define QUEST_COMPENSATION_CHANGEUP2 204
#define QUEST_COMPENSATION_CIRCLESHIELD 205	// S22: skill 272
#define QUEST_COMPENSATION_CHANGEUP3 206	// S22: 4th class
#define QUEST_COMPENSATION_CHANGEUP4 207	// S22: 5th class
#define QUEST_COMPENSATION_GIANTMOUNT 208	// S22
#define QUEST_MINLEVEL_PLUSSTAT 220
#define QUEST_STATE_SIZE 50

// Quest load/save wire and client notifications. The load reply echoes Name and five signed monster/count pairs.
#pragma pack (1)
struct SDHP_REQ_QUEST_MONSTER_KILL_LOAD	// C1 14:00, 20 bytes (dump 1403C62E0)
{
	PBMSG_HEAD2 h;	// C1:14:00 GS -> DS
	int aIndex;	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btReserved;	// 19
};

struct SDHP_QUEST_MONSTER_KILL	// 4 bytes
{
	short sMonster;
	short sCount;
};

struct SDHP_ANS_QUEST_MONSTER_KILL_LOAD	// C1 14:00, 44 bytes (DataServer IGC_ClassQuest_MonsterKillLoad, only when the row exists)
{
	PBMSG_HEAD2 h;	// C1:14:00 DS -> GS
	int aIndex;	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btReserved;	// 19
	short sQuestIndex;	// 20
	SDHP_QUEST_MONSTER_KILL Kill[MAX_QUEST_MONSTER_KILL];	// 22
	BYTE btReserved2[2];	// 42
};

struct SDHP_REQ_QUEST_MONSTER_KILL_SAVE	// C1 14:01, 38 bytes (dump 1403C6620, DataServer IGC_ClassQuest_MonsterKillSave)
{
	PBMSG_HEAD2 h;	// C1:14:01 GS -> DS
	char Name[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btReserved;	// 15
	short sQuestIndex;	// 16
	SDHP_QUEST_MONSTER_KILL Kill[MAX_QUEST_MONSTER_KILL];	// 18
};

struct PMSG_QUEST_MONSTER_KILL_INFO	// C1 A4:00, 48 bytes (dump 14062F630)
{
	PBMSG_HEAD2 h;	// C1:A4:00 GS -> client
	BYTE btResult;	// 4
	BYTE btQuestIndex;	// 5
	BYTE btReserved[2];	// 6
	int iKillInfo[MAX_QUEST_MONSTER_KILL * 2];	// 8: monster, kills
};

struct PMSG_QUEST_MONSTER_KILL_ENTRY	// 4 bytes
{
	WORD wMonster;	// 0
	BYTE btCount;	// 2
	BYTE btReserved;	// 3
};

struct PMSG_QUEST_MONSTER_KILL_UPDATE	// C1 F6:1C, 26 bytes (dump 14062F3C0)
{
	PBMSG_HEAD2 h;	// C1:F6:1C GS -> client
	BYTE btQuestIndex;	// 4
	BYTE btCount;	// 5
	PMSG_QUEST_MONSTER_KILL_ENTRY Kill[MAX_QUEST_MONSTER_KILL];	// 6
};
#pragma pack ()


enum QuestStat
{
	QS_NONE = 0x0,
	QS_ACCEPT = 0x1,
	QS_CLEAR = 0x2,
	QS_NOTHING = 0x3,
};

typedef struct QUEST_SUB_INFO
{
	int QuestType;	// 0
	int NeedType;	// 4
	int NeedSubType;	// 8
	int ItemLevel;	// C
	int NeedNumber;	// 10
	int NeedTargetMinLevel;	// 14
	int NeedTargetMaxLevel;	// 18
	int NeedDropRate;	// 1C
	int RewardType;	// 20
	int RewardSubType;	// 24
	int RewardCount;	// 28
	int LinkConditionIndex;	// 2C
	BYTE RequireClass[MAX_TYPE_PLAYER];	// 40

} QUEST_SUB_INFO, * LPQUEST_SUB_INFO;

typedef struct QUEST_CONDITION
{
	int Index;	// 0
	int NeedQuestIndex;	// 4
	int MinLevel;	// 8
	int MaxLevel;	// C
	int ReqStr;	// 10
	int NeedZen;	// 14
	int StartContext;	// 18

/*	int iConditionalIndex;
	int iQuestIndex;
	int iLevelMin;
	int iLevelMax;
	int iReqStrength;
	int iReqZen;
	int iStartContextTextNumber;*/

} QUEST_CONDITION, * LPQUEST_CONDITION;

typedef struct QUEST_INFO	
{
	char Name[50];	// 0
	int QuestIndex;	// 34
	int QuestStartType;	// 38
	int QuestStartSubType;	// 3C
	int QuestSubInfoCount;	// 40
	QUEST_SUB_INFO QuestSubInfo[MAX_SUBINFO_QUEST];	// 44
	int QuestConditionCount;	// 314
	QUEST_CONDITION QuestCondition[MAX_CONDITION_QUEST];	// 318

} QUEST_INFO, * LPQUEST_INFO;

class CQuestInfo
{
public:

	CQuestInfo();
	virtual ~CQuestInfo();

	void Init();
	int IsQuest(int QuestIndex);
	int GetQeustCount(){return m_QuestCount;}
	int LoadQuestInfo(char* filename);
	void InitQuestItem();
	LPQUEST_INFO GetQuestInfo(int QuestIndex);
	LPQUEST_SUB_INFO GetSubquestInfo(LPOBJ lpObj, LPQUEST_INFO lpQuestInfo, int subquestindex);
	LPQUEST_CONDITION GetQuestCondition(LPQUEST_INFO lpQuestInfo, int conditionindex);
	int GetQuestState(LPOBJ lpObj, int QuestIndex);
	int GetQuestRewardStatPoint(LPOBJ lpObj, int QuestIndex);	// dump 14062FF50
	BYTE GetQuestStateBYTE(LPOBJ lpObj, int QuestIndex);
	unsigned char SetQuestState(LPOBJ lpObj, int QuestIndex, int State, bool bForceClear = false);	// dump 14062D540 (bForceClear: ClassUPCMD)
	unsigned char SetQuestStateRaw(LPOBJ lpObj, int QuestIndex, int State);	// dump 14062D6B0: state written as is (starter quests)
	unsigned char ReSetQuestState(LPOBJ lpObj, int QuestIndex);
	unsigned char QuestClearConditionCheck(LPOBJ lpObj, int QuestIndex);
	unsigned char QuestRunConditionCheck(LPOBJ lpObj, int QuestIndex);
	int CompareCondition(LPOBJ lpObj, LPQUEST_CONDITION lpCondition);
	int NpcTalk(LPOBJ lpNpc, LPOBJ lpObj);
	int MonsterItemDrop(LPOBJ lpObj);
	int MonsterItemDropParty(LPOBJ lpObj, LPOBJ lpMonsterObj);
	int AddMonsterKillCount(LPOBJ lpObj, int iKiller = -1);
	int QuestAccept(LPOBJ lpObj, int QuestIndex);
	int QuestClear(LPOBJ lpObj, int QuestIndex, bool bKeepMasterData = false);
	void QuestInfoSave(LPOBJ lpObj);
	int GetQuestKillCount(LPOBJ lpObj, int iQuestIndex, int iMonster);
	int GetQuestItem(int iIndex, short nType, short nLevel);
	int SendQuestMonsterKill(LPOBJ lpObj, int iQuestIndex);
	void SendQuestMonsterKillUpdate(int aIndex);
	void AddQuestMonsterKill(LPOBJ lpObj, int iMonster);
	bool HasClassLevel(LPOBJ lpObj, int iRequire);
	int GetQuestStatPoint(LPOBJ lpObj, int iQuestIndex);
	void GDReqQuestMonsterKillLoad(int aIndex);
	void GDReqQuestMonsterKillSave(int aIndex);
	void DGAnsQuestMonsterKillLoad(LPBYTE aRecv);
	void CheckQuestMapEnterOnWerwolf(int iIndex);
	void CheckQuestMapEnterOnGateKeeper(int iIndex);

private:

	int m_QuestCount;	// 4
	bool m_bItemToInventory;	// ClassQuest.xml ItemToInventory (local, not in the dump)
	std::map<DWORD, ULONGLONG> m_mapItemGiven;	// user and item of the last item sent to an inventory

	void GiveQuestItem(LPOBJ lpMonster, LPOBJ lpUser, int iType, int iLevel);
	QUEST_INFO QuestInfo[MAX_QUEST_INFO];	// 8

};

extern CQuestInfo g_QuestInfo;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

