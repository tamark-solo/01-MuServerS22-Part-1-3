//////////////////////////////////////////////////////////////////////
// GodOfDarkness.cpp
#include "stdafx.h"
#include "GodOfDarkness.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "gObjMonster.h"
#include "TMonsterAIGroup.h"
#include "TMonsterSkillManager.h"
#include "TNotice.h"
#include "protocol.h"
#include "GameMain.h"
#include "giocp.h"
#include "winutil.h"
#include <vector>

CGodOfDarkness g_GodOfDarkness;

#pragma pack (1)
struct PMSG_REQ_GOD_OF_DARKNESS_ENTER	// C1 76:21
{
	PBMSG_HEAD2 h;
	int iGate;	// 4
};

struct PMSG_GOD_OF_DARKNESS_STAGE	// C1 76:23, 8 bytes
{
	PBMSG_HEAD2 h;
	int iMonster;	// 4: monster of the stage
};

struct PMSG_GOD_OF_DARKNESS_BOSS_TIME	// C3 76:24, 8 bytes
{
	PBMSG_HEAD2 h;
	int iRemainTime;	// 4: ms
};

struct PMSG_GOD_OF_DARKNESS_STATE	// C3 76:25, 8 bytes
{
	PBMSG_HEAD2 h;
	int iState;	// 4: 2 open, 3 closed, 4 opens in 5 minutes
};

struct PMSG_GOD_OF_DARKNESS_SKILL_EFFECT	// C3 76:22, 12 bytes
{
	PBMSG_HEAD2 h;
	int iIndex;	// 4: monster
	int iType;	// 8: 1 summon, 3/4 water monster skills, 5 heal, 6/7 boss skills
};
#pragma pack ()

// S22 IGC.GameServer_R_dump.exe sub_140430FF0: separate user and summon registry critical sections.
CGodOfDarkness::CGodOfDarkness()
{
	this->m_bLoaded = false;
	this->m_bEnable = false;
	this->m_iState = GOD_OF_DARKNESS_STANDBY;
	this->m_bEnterable = false;
	this->m_iWaterMonsterTime = 600;
	this->m_iMainBossTime = 600;
	this->m_iMoveTownTime = 300;
	this->m_iRegenMinTime = 64800;
	this->m_iRegenMaxTime = 86400;
	this->m_iWaterGroup = 30;
	this->m_iSwampGroup = 31;
	this->m_iBossGroup = 32;
	this->m_dwStage1Tick = 0;
	this->m_dwBossTick = 0;
	this->m_iBossRemainTime = 0;
	this->m_dwEndTick = 0;
	this->m_dwMoveTownTick = 0;
	this->m_iRegenRemainTime = 0;
	this->m_bRegenNoticeSent = false;
	this->m_dwKillAllTick = 0;
	this->m_iWaterAIOrder = 0;
	this->m_iSpawnCount = 0;
	InitializeCriticalSection(&this->m_criUser);
	InitializeCriticalSection(&this->m_criSummon);
	this->ClearUsers();
}

// S22 IGC.GameServer_R_dump.exe sub_1404310F0: destroy both owner critical sections.
CGodOfDarkness::~CGodOfDarkness()
{
	DeleteCriticalSection(&this->m_criUser);
	DeleteCriticalSection(&this->m_criSummon);
}

// dump 140431140
void CGodOfDarkness::Load(LPSTR szFile)
{
	this->m_bLoaded = false;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[God Of Darkness] %s file failed to load (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("GodOfDarkness");
	bool bEnable = main.attribute("Enable").as_bool(false);

	pugi::xml_node time = main.child("Time");
	this->m_iWaterMonsterTime = time.attribute("WaterMonsterTime").as_int(0);
	this->m_iMainBossTime = time.attribute("MainBossTime").as_int(0);
	this->m_iMoveTownTime = time.attribute("MoveTown").as_int(0);
	this->m_iRegenMinTime = time.attribute("RegenMinTime").as_int(0);
	this->m_iRegenMaxTime = time.attribute("RegenMaxTime").as_int(0);

	pugi::xml_node ai = main.child("AISettings");
	this->m_iWaterGroup = ai.child("WaterMonster").attribute("AIGroup").as_int(0);
	this->m_iSwampGroup = ai.child("SwampMonster").attribute("AIGroup").as_int(0);
	this->m_iBossGroup = ai.child("GodOfDarkness").attribute("AIGroup").as_int(0);

	this->m_iSpawnCount = 0;

	for (pugi::xml_node monster = main.child("Spawn").child("Monster"); monster && this->m_iSpawnCount < GOD_OF_DARKNESS_MAX_SPAWN; monster = monster.next_sibling())
	{
		GOD_OF_DARKNESS_SPAWN & Spawn = this->m_Spawn[this->m_iSpawnCount++];
		Spawn.wMonster = monster.attribute("Index").as_int(0);
		Spawn.wMapNumber = monster.attribute("MapNumber").as_int(0);
		Spawn.btX = monster.attribute("StartX").as_int(0);
		Spawn.btY = monster.attribute("StartY").as_int(0);
		Spawn.btDir = monster.attribute("Dir").as_int(0);
	}

	this->m_bLoaded = true;
	this->m_bEnable = bEnable;
	this->SetState(GOD_OF_DARKNESS_STANDBY);
}

void CGodOfDarkness::ClearUsers()
{
	for (int i = 0; i < GOD_OF_DARKNESS_MAX_USER; i++)
	{
		this->m_User[i].bUsed = false;
		this->m_User[i].iIndex = -1;
		this->m_User[i].iClass = -1;
	}
}

int CGodOfDarkness::GetUserCount()
{
	int iCount = 0;
	EnterCriticalSection(&this->m_criUser);

	for (int i = 0; i < GOD_OF_DARKNESS_MAX_USER; i++)
	{
		if (this->m_User[i].bUsed == true && ObjectMaxRange(this->m_User[i].iIndex))
		{
			iCount++;
		}
	}

	LeaveCriticalSection(&this->m_criUser);
	return iCount;
}

bool CGodOfDarkness::IsZoneUser(int aIndex)
{
	for (int i = 0; i < GOD_OF_DARKNESS_MAX_USER; i++)
	{
		if (this->m_User[i].bUsed == true && this->m_User[i].iIndex == aIndex)
		{
			return true;
		}
	}

	return false;
}

bool CGodOfDarkness::AddUser(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	if (this->m_bEnable == false || this->m_bEnterable == false || this->IsZoneUser(aIndex) == true)
	{
		return false;
	}

	for (int i = 0; i < GOD_OF_DARKNESS_MAX_USER; i++)
	{
		if (this->m_User[i].bUsed == false && this->m_User[i].iIndex == -1)
		{
			this->m_User[i].bUsed = true;
			this->m_User[i].iIndex = aIndex;
			this->m_User[i].iClass = gObj[aIndex].Class;

			g_Log.Add("[God Of Darkness] Add User (%s)(%s) (%d) (Index:%d) (Class:%d)", gObj[aIndex].AccountID, gObj[aIndex].Name, i, aIndex, gObj[aIndex].Class);
			return true;
		}
	}

	return false;
}

void CGodOfDarkness::UserLeave(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || this->IsZoneUser(aIndex) == false)
	{
		return;
	}

	for (int i = 0; i < GOD_OF_DARKNESS_MAX_USER; i++)
	{
		if (this->m_User[i].bUsed == true && this->m_User[i].iIndex == aIndex)
		{
			g_Log.Add("[God of Darkness] Delete User (%s)(%s) (%d) (Index:%d) (Class:%d)", gObj[aIndex].AccountID, gObj[aIndex].Name, i, aIndex, gObj[aIndex].Class);
			this->m_User[i].bUsed = false;
			this->m_User[i].iIndex = -1;
			this->m_User[i].iClass = -1;
			return;
		}
	}
}

void CGodOfDarkness::KickUsers()
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_criUser);

	for (int i = 0; i < GOD_OF_DARKNESS_MAX_USER; i++)
	{
		int aIndex = this->m_User[i].iIndex;

		if (this->m_User[i].bUsed == true && ObjectMaxRange(aIndex) && gObj[aIndex].Connected > PLAYER_LOGGED)
		{
			gObjMoveGate(aIndex, GOD_OF_DARKNESS_EXIT_GATE);
			gObj[aIndex].m_Change = -1;
			gObjViewportListProtocolCreate(&gObj[aIndex]);
		}
	}

	LeaveCriticalSection(&this->m_criUser);
}

void CGodOfDarkness::SetState(int iState)
{
	switch (iState)
	{
		case GOD_OF_DARKNESS_STANDBY:
			this->SetStateStandby();
			break;
		case GOD_OF_DARKNESS_STAGE1:
			this->SetStateStage1();
			break;
		case GOD_OF_DARKNESS_STAGE2:
			this->SetStateStage2();
			break;
		case GOD_OF_DARKNESS_END:
			this->SetStateEnd();
			break;
	}
}

void CGodOfDarkness::SetStateStandby()
{
	TMonsterAIGroup::DelGroupInstance(this->m_iWaterGroup);
	TMonsterAIGroup::DelGroupInstance(this->m_iSwampGroup);
	TMonsterAIGroup::DelGroupInstance(this->m_iBossGroup);
	this->KickUsers();
	this->ClearUsers();
	this->DeleteAllSummonMonster();
	this->m_bEnterable = true;
	this->m_dwKillAllTick = 0;
	g_Log.Add("[God of Darkness] State(%d) -> STANDBY", this->m_iState);
	this->m_iState = GOD_OF_DARKNESS_STANDBY;
	this->SendState(-1);
}

void CGodOfDarkness::SetStateStage1()
{
	TMonsterAIGroup::Init(this->m_iWaterGroup);
	TMonsterAIGroup::Init(this->m_iSwampGroup);
	this->SendStageNotice(GOD_OF_DARKNESS_WATER_MONSTER);
	this->m_iWaterAIOrder = 0;
	this->m_dwStage1Tick = GetTickCount();
	g_Log.Add("[God of Darkness] State(%d) -> STAGE1", this->m_iState);
	this->m_iState = GOD_OF_DARKNESS_STAGE1;
}

void CGodOfDarkness::SetStateStage2()
{
	TMonsterAIGroup::DelGroupInstance(this->m_iWaterGroup);
	TMonsterAIGroup::Init(this->m_iBossGroup);
	this->SendStageNotice(GOD_OF_DARKNESS_BOSS);
	this->m_iBossRemainTime = 1000 * this->m_iMainBossTime;
	this->m_dwBossTick = GetTickCount();
	this->m_dwKillAllTick = 0;
	g_Log.Add("[God of Darkness] State(%d) -> STAGE2", this->m_iState);
	this->m_iState = GOD_OF_DARKNESS_STAGE2;
	this->SendBossTime(-1);
}

void CGodOfDarkness::SetStateEnd()
{
	this->DeleteAllSummonMonster();
	this->m_bEnterable = false;
	this->m_iBossRemainTime = 0;
	this->SendBossTime(-1);

	int iRegen = this->m_iRegenMinTime;

	if (this->m_iRegenMaxTime > this->m_iRegenMinTime)
	{
		iRegen += rand() % (this->m_iRegenMaxTime - this->m_iRegenMinTime);
	}

	this->m_iRegenRemainTime = 1000 * iRegen;
	this->m_dwEndTick = GetTickCount();
	this->m_dwMoveTownTick = GetTickCount();
	this->m_bRegenNoticeSent = false;
	g_Log.Add("[God of Darkness] State(%d) -> END", this->m_iState);
	this->m_iState = GOD_OF_DARKNESS_END;
	this->SendState(-1);
}

void CGodOfDarkness::Run()
{
	if (this->m_bLoaded == false || this->m_bEnable == false)
	{
		return;
	}

	this->CheckUsers();

	switch (this->m_iState)
	{
		case GOD_OF_DARKNESS_STAGE1:
			this->ProcStage1();
			break;
		case GOD_OF_DARKNESS_STAGE2:
			this->ProcStage2();
			break;
		case GOD_OF_DARKNESS_END:
			this->ProcEnd();
			break;
	}
}

void CGodOfDarkness::ProcStage1()
{
	if (this->GetUserCount() <= 0 && GetTickCount() - this->m_dwStage1Tick >= (DWORD)(1000 * this->m_iWaterMonsterTime))
	{
		this->SetState(GOD_OF_DARKNESS_STANDBY);
		return;
	}

	int iLeader = TMonsterAIGroup::FindGroupLeader(this->m_iWaterGroup);

	if (ObjectMaxRange(iLeader) == false)
	{
		this->SetState(GOD_OF_DARKNESS_END);
		return;
	}

	LPOBJ lpLeader = &gObj[iLeader];
	int iLifeRate = (int)(lpLeader->Life * 100.0 / (lpLeader->MaxLife + lpLeader->AddLife));

	if (iLifeRate <= 8)
	{
		this->SetState(GOD_OF_DARKNESS_STAGE2);
	}
}

void CGodOfDarkness::ProcStage2()
{
	int iLeader = TMonsterAIGroup::FindGroupLeader(this->m_iBossGroup);

	if (ObjectMaxRange(iLeader) == false || gObj[iLeader].Live == FALSE)
	{
		int iTopHit = ObjectMaxRange(iLeader) ? gObjMonsterTopHitDamageUser(&gObj[iLeader]) : -1;

		if (ObjectMaxRange(iTopHit) && gObj[iTopHit].Type == OBJ_USER)
		{
			this->SendNoticeAll(721, gObj[iTopHit].Name);
		}
		else
		{
			this->SendNoticeAll(722, NULL);
		}

		this->SetState(GOD_OF_DARKNESS_END);
		return;
	}

	LPOBJ lpBoss = &gObj[iLeader];

	// area skill of the God of Darkness: 2 s after the cast every user near the boss dies
	if (this->m_dwKillAllTick != 0 && GetTickCount() - this->m_dwKillAllTick >= 2000)
	{
		this->m_dwKillAllTick = 0;

		for (int n = 0; n < MAX_VIEWPORT; n++)
		{
			if (lpBoss->VpPlayer2[n].state == 0 || lpBoss->VpPlayer2[n].type != OBJ_USER)
			{
				continue;
			}

			int iTarget = lpBoss->VpPlayer2[n].number;

			if (ObjectMaxRange(iTarget) && gObj[iTarget].Live == TRUE && gObjCalDistance(lpBoss, &gObj[iTarget]) < 6)
			{
				gObj[iTarget].Life = 0;
				gObjLifeCheck(&gObj[iTarget], lpBoss, 0, 0, 0, 0, 0, 0, 0);
			}
		}
	}

	DWORD dwNow = GetTickCount();

	if (dwNow - this->m_dwBossTick >= 1000)
	{
		this->m_iBossRemainTime -= dwNow - this->m_dwBossTick;
		this->m_dwBossTick = dwNow;

		if (this->m_iBossRemainTime <= 0)
		{
			this->SendNoticeAll(723, NULL);
			this->SetState(GOD_OF_DARKNESS_END);
		}
	}
}

void CGodOfDarkness::ProcEnd()
{
	if (this->m_dwMoveTownTick != 0 && GetTickCount() - this->m_dwMoveTownTick >= (DWORD)(1000 * this->m_iMoveTownTime))
	{
		this->KickUsers();
		this->m_dwMoveTownTick = 0;
	}

	DWORD dwNow = GetTickCount();

	if (dwNow - this->m_dwEndTick >= 1000)
	{
		this->m_iRegenRemainTime -= dwNow - this->m_dwEndTick;
		this->m_dwEndTick = dwNow;

		if (this->m_iRegenRemainTime <= 300000 && this->m_bRegenNoticeSent == false)
		{
			this->m_bRegenNoticeSent = true;
			this->SendState(-1);
		}

		if (this->m_iRegenRemainTime <= 0)
		{
			this->SetState(GOD_OF_DARKNESS_STANDBY);
		}
	}
}

// users inside the boss area must be registered, registered users that leave it are removed
void CGodOfDarkness::CheckUsers()
{
	for (int i = 0; i < GOD_OF_DARKNESS_MAX_USER; i++)
	{
		int aIndex = this->m_User[i].iIndex;

		if (this->m_User[i].bUsed == true && (ObjectMaxRange(aIndex) == false || gObj[aIndex].Connected != PLAYER_PLAYING || gObj[aIndex].MapNumber != GOD_OF_DARKNESS_MAP))
		{
			this->m_User[i].bUsed = false;
			this->m_User[i].iIndex = -1;
			this->m_User[i].iClass = -1;
		}
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->MapNumber != GOD_OF_DARKNESS_MAP)
		{
			continue;
		}

		if (this->IsZoneUser(n) == true)
		{
			if (this->IsInZone(lpObj->X, lpObj->Y) == false)
			{
				this->UserLeave(n);
			}
		}
		else if (this->IsInZone(lpObj->X, lpObj->Y) == true)
		{
			gObjMoveGate(n, GOD_OF_DARKNESS_EXIT_GATE);
			lpObj->m_Change = -1;
			gObjViewportListProtocolCreate(lpObj);
		}
	}
}

// 76:21 -> 76:21 [4] 0 closed / failed, 1 ok, 2 full
void CGodOfDarkness::CGReqEnter(BYTE * aRecv, int aIndex)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING)
	{
		return;
	}

	PMSG_REQ_GOD_OF_DARKNESS_ENTER * lpMsg = (PMSG_REQ_GOD_OF_DARKNESS_ENTER *)aRecv;
	PMSG_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x76, 0x21, sizeof(pMsg));

	if (this->m_bEnterable == false)
	{
		pMsg.result = 0;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	if (this->GetUserCount() >= GOD_OF_DARKNESS_MAX_USER)
	{
		pMsg.result = 2;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	EnterCriticalSection(&this->m_criUser);
	bool bAdded = this->AddUser(aIndex);
	LeaveCriticalSection(&this->m_criUser);

	if (bAdded == false)
	{
		pMsg.result = 0;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	pMsg.result = 1;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	gObjMoveGate(aIndex, lpMsg->iGate);
	g_Log.Add("[God of Darkness] Enter to Boss Zone (%s)(%s)", lpObj->AccountID, lpObj->Name);

	if (this->m_iState == GOD_OF_DARKNESS_STANDBY)
	{
		this->SetState(GOD_OF_DARKNESS_STAGE1);
	}
	else if (this->m_iState == GOD_OF_DARKNESS_STAGE2)
	{
		this->SendBossTime(aIndex);
	}
}

// dump 140432140: the monster skills use the skill unit 0 of the monster (UseMonsterSkill 14064BDC0 with unit 0, r9d = 0 at
// every call); a normal attack goes through CGAttack (1405F3AF0) and then the action and gObjAttack, as TMonsterAIElement does
void CGodOfDarkness::MonsterAttack(LPOBJ lpObj, int iTarget)
{
	if (lpObj->Type != OBJ_MONSTER || lpObj->Live == FALSE || ObjectMaxRange(iTarget) == false)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[iTarget];
	lpObj->Dir = GetPathPacketDirPos(lpTargetObj->X - lpObj->X, lpTargetObj->Y - lpObj->Y);
	bool bNormalAttack = false;

	if (lpObj->Class == GOD_OF_DARKNESS_SWAMP_MONSTER)
	{
		if (rand() % 100 < 20)
		{
			this->SendSkillEffect(lpObj, 1);
			this->SummonMonster();
		}
		else if (rand() % 100 >= 50)
		{
			bNormalAttack = true;
		}
		else
		{
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTarget, 0, 0, NULL);
		}
	}
	else if (lpObj->Class == GOD_OF_DARKNESS_WATER_MONSTER)
	{
		if (rand() % 100 < 30)
		{
			bNormalAttack = true;
		}
		else if ((rand() & 1) != 0)
		{
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTarget, 1, 0, NULL);
			this->SendSkillEffect(lpObj, 4);
		}
		else
		{
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTarget, 0, 0, NULL);
			this->SendSkillEffect(lpObj, 3);
		}
	}
	else if (lpObj->Class == GOD_OF_DARKNESS_BOSS)
	{
		if (rand() % 100 < 20)
		{
			this->m_dwKillAllTick = GetTickCount();
			this->SendSkillEffect(lpObj, 7);
		}
		else if ((rand() & 1) != 0)
		{
			bNormalAttack = true;
		}
		else
		{
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTarget, 0, 0, NULL);
			this->SendSkillEffect(lpObj, 6);
		}
	}

	if (bNormalAttack == true)
	{
		PMSG_ATTACK pAttackMsg;

		memset(&pAttackMsg, 0, sizeof(pAttackMsg));
		pAttackMsg.NumberH = SET_NUMBERH(iTarget);
		pAttackMsg.NumberL = SET_NUMBERL(iTarget);
		pAttackMsg.AttackAction = 0x78;
		pAttackMsg.DirDis = lpObj->Dir;

		GSProtocol.CGAttack(&pAttackMsg, lpObj->m_Index);	// dump 140432248 / 140432379 / 140432497
		GSProtocol.GCActionSend(lpObj, 0x78, lpObj->m_Index, iTarget);
		gObjAttack(lpObj, lpTargetObj, 0, 0, 0, 0, 0, 0, 0);
	}

	lpObj->m_ActState.Attack = 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1406456E0 (TMonsterAIElement::ApplyElementHealWaterMonster) + sub_140432550 (water monster 793: next AI order of the water group)
// heal = iHealRate (element X, 1406456E0 [this+0x54]) percent of MaxLife, capped at MaxLife; the new life goes to the users of the viewport
void CGodOfDarkness::WaterMonsterHeal(LPOBJ lpObj, int iHealRate)
{
	lpObj->Dir = 2;

	if (lpObj->Class == GOD_OF_DARKNESS_WATER_MONSTER)
	{
		TMonsterAIGroup::ChangeAIOrder(this->m_iWaterGroup, ++this->m_iWaterAIOrder);
	}

	this->SendSkillEffect(lpObj, 5);

	lpObj->Life += iHealRate * lpObj->MaxLife / 100.0;

	if (lpObj->Life >= lpObj->MaxLife)
	{
		lpObj->Life = lpObj->MaxLife;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer[n].type == OBJ_USER)
		{
			GSProtocol.GCObjectLifeInfo(lpObj->VpPlayer[n].number, lpObj->m_Index, (int)(lpObj->AddLife + lpObj->MaxLife), (int)lpObj->Life);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140432BB0: lock registry size, slot lookup and insertion.
// Existing SDK spawn selection, limits and object setup remain unchanged.
void CGodOfDarkness::SummonMonster()
{
	if (this->m_iSpawnCount <= 0)
	{
		return;
	}

	int iMax = (this->m_iSpawnCount < 8) ? this->m_iSpawnCount : 8;
	EnterCriticalSection(&this->m_criSummon);
	int iCount = iMax - (int)this->m_mapSummon.size();
	LeaveCriticalSection(&this->m_criSummon);

	for (int i = 0; i < iCount; i++)
	{
		int iSlot = -1;

		for (int n = 0; n < 100; n++)
		{
			int iTry = rand() % iMax;
			bool bUsed = false;

			EnterCriticalSection(&this->m_criSummon);

			for (std::map<int, int>::iterator it = this->m_mapSummon.begin(); it != this->m_mapSummon.end(); it++)
			{
				if (it->second == iTry)
				{
					bUsed = true;
					break;
				}
			}

			LeaveCriticalSection(&this->m_criSummon);

			if (bUsed == false)
			{
				iSlot = iTry;
				break;
			}
		}

		if (iSlot == -1)
		{
			return;
		}

		GOD_OF_DARKNESS_SPAWN * lpSpawn = &this->m_Spawn[iSlot];
		int iIndex = gObjAddMonster(lpSpawn->wMapNumber);

		if (ObjectMaxRange(iIndex) == false)
		{
			g_Log.AddC(TColor::Red, "[God of Darkness][Error] Cannot Summon Monster (State:%d) (iIndex:%d)", this->m_iState, iIndex);
			return;
		}

		LPOBJ lpSummon = &gObj[iIndex];
		lpSummon->m_PosNum = -1;
		lpSummon->MapNumber = lpSpawn->wMapNumber;
		lpSummon->X = lpSpawn->btX;
		lpSummon->Y = lpSpawn->btY;
		lpSummon->TX = lpSummon->X;
		lpSummon->TY = lpSummon->Y;
		lpSummon->m_OldX = lpSummon->X;
		lpSummon->m_OldY = lpSummon->Y;
		lpSummon->StartX = lpSpawn->btX;
		lpSummon->StartY = lpSpawn->btY;
		gObjSetMonster(iIndex, lpSpawn->wMonster);
		lpSummon->MaxRegenTime = 3000;
		lpSummon->Dir = (lpSpawn->btDir == -1) ? rand() % 8 : lpSpawn->btDir;

		EnterCriticalSection(&this->m_criSummon);
		this->m_mapSummon[iIndex] = iSlot;
		LeaveCriticalSection(&this->m_criSummon);

		g_Log.Add("[God of Darkness] Summoned Monster : %d => X-(%d) Y-(%d)", iIndex, lpSummon->X, lpSummon->Y);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140432ED0: registry membership by object index.
// IsSummonMonster is the local descriptive name; no original method-name string was recovered.
bool CGodOfDarkness::IsSummonMonster(int iIndex)
{
	EnterCriticalSection(&this->m_criSummon);
	bool bFound = this->m_mapSummon.find(iIndex) != this->m_mapSummon.end();
	LeaveCriticalSection(&this->m_criSummon);

	return bFound;
}

// S22 IGC.GameServer_R_dump.exe sub_140432F90: erase under lock, delete after unlocking, mark death lifecycle.
// The original name is confirmed by the diagnostic at 140A29AE0; the SDK registry uses index -> slot.
bool CGodOfDarkness::DeleteSummonMonster(int iIndex)
{
	if (ObjectMaxRange(iIndex) == false)
	{
		return false;
	}

	EnterCriticalSection(&this->m_criSummon);
	std::map<int, int>::iterator it = this->m_mapSummon.find(iIndex);

	if (it == this->m_mapSummon.end())
	{
		LeaveCriticalSection(&this->m_criSummon);
		return false;
	}

	this->m_mapSummon.erase(it);
	LeaveCriticalSection(&this->m_criSummon);

	LPOBJ lpSummon = &gObj[iIndex];
	gObjDel(iIndex);
	lpSummon->Live = FALSE;
	lpSummon->DieRegen = 1;

	return true;
}

// Local integration for the S22 registry family 140432BB0/140432ED0/140432F90.
// Preserve SDK bulk cleanup order; detach records under their lock before calling world deletion.
void CGodOfDarkness::DeleteAllSummonMonster()
{
	std::vector<int> vtSummon;
	EnterCriticalSection(&this->m_criSummon);

	for (std::map<int, int>::iterator it = this->m_mapSummon.begin(); it != this->m_mapSummon.end(); it++)
	{
		vtSummon.push_back(it->first);
	}

	this->m_mapSummon.clear();
	LeaveCriticalSection(&this->m_criSummon);

	for (std::vector<int>::iterator it = vtSummon.begin(); it != vtSummon.end(); it++)
	{
		if (ObjectMaxRange(*it) == true)
		{
			gObjDel(*it);
		}
	}
}

// 76:23 to the users of the map
void CGodOfDarkness::SendStageNotice(int iMonster)
{
	PMSG_GOD_OF_DARKNESS_STAGE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x76, 0x23, sizeof(pMsg));
	pMsg.iMonster = iMonster;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && gObj[n].MapNumber == GOD_OF_DARKNESS_MAP)
		{
			IOCP.DataSend(n, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}
}

// 76:25
void CGodOfDarkness::SendState(int aIndex)
{
	PMSG_GOD_OF_DARKNESS_STATE pMsg;

	PHeadSubSetBE((LPBYTE)&pMsg, 0x76, 0x25, sizeof(pMsg));
	pMsg.iState = (this->m_iState != GOD_OF_DARKNESS_END) ? 2 : ((this->m_bRegenNoticeSent == true) ? 4 : 3);

	if (aIndex != -1)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && gObj[n].MapNumber == GOD_OF_DARKNESS_MAP)
		{
			IOCP.DataSend(n, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}
}

// 76:24 remaining time of the boss
void CGodOfDarkness::SendBossTime(int aIndex)
{
	PMSG_GOD_OF_DARKNESS_BOSS_TIME pMsg;

	PHeadSubSetBE((LPBYTE)&pMsg, 0x76, 0x24, sizeof(pMsg));
	pMsg.iRemainTime = this->m_iBossRemainTime;

	if (aIndex != -1)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && gObj[n].MapNumber == GOD_OF_DARKNESS_MAP &&
			this->IsZoneUser(n) == true && this->IsInZone(gObj[n].X, gObj[n].Y) == true)
		{
			IOCP.DataSend(n, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}
}

// 76:22
void CGodOfDarkness::SendSkillEffect(LPOBJ lpObj, int iType)
{
	PMSG_GOD_OF_DARKNESS_SKILL_EFFECT pMsg;

	PHeadSubSetBE((LPBYTE)&pMsg, 0x76, 0x22, sizeof(pMsg));
	pMsg.iIndex = lpObj->m_Index;
	pMsg.iType = iType;
	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CGodOfDarkness::SendNoticeAll(int iText, const char * szName)
{
	if (szName != NULL)
	{
		TNotice::AllSendNoticeLang(0, iText, szName);
	}
	else
	{
		TNotice::AllSendNoticeLang(0, iText);
	}
}
