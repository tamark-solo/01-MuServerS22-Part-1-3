//////////////////////////////////////////////////////////////////////
// DoppelGanger.cpp
#include "stdafx.h"
#include "MapServerManager.h"
#include "TNotice.h"
#include "DoppelGanger.h"
#include "TLog.h"
#include "gObjMonster.h"
#include "MonsterAttr.h"
#include "GameMain.h"
#include "BuffEffectSlot.h"
#include "winutil.h"
#include "configread.h"
#include "PartyClass.h"
#include "PersonalStore.h"
#include "GensSystem.h"
#include "BagManager.h"
#include "EventMapPoint.h"
#include "MasterLevelSkillTreeSystem.h"
#include "LargeRand.h"
#include "DSProtocol.h"
#include "IniReader.h"
#include "ObjUseSkill.h"
#include "MuunSystem.h"
#include "MuQuest.h"
#include "GremoryCase.h"
#include "AnniversaryEvent.h"
#include "LevelUpCompensation.h"
#include "ResetCommand.h"

CDoppelGanger g_DoppelGanger;

// herd monsters of the event (dump 1403B08E0) and its bosses / larva / ice worker (dump 1403B0930)
static const int g_DoppelGangerHerdClass[] = { 533, 534, 535, 536, 537, 538, 539, 841, 842, 843, 844, 881, 882, 883, 961, 981 };
static const int g_DoppelGangerBossClass[] = { 529, 530, 531, 532 };

// monsters whose MonsterList.xml values the room multipliers scale (dump 1403B0960)
static const int g_DoppelGangerAttrClass[MAX_DOPPELGANGER_MONSTER_ATTR] =
{
	529, 530, 531, 532, 533, 534, 535, 536, 537, 538, 539, 841, 842, 843, 844, 881, 882, 883, 961, 981
};

// spots of the 2nd / 3rd middle chest around a dead boss (dump 1403AE740)
static const int g_DoppelGangerBoxOffsetX[8] = { -2, 0, 2, 2, 2, 0, -2, -2 };
static const int g_DoppelGangerBoxOffsetY[8] = { -2, -2, -2, 0, 2, 2, 2, 0 };

static bool IsDoppelGangerClass(const int * lpList, int iCount, int iClass)
{
	for (int i = 0; i < iCount; i++)
	{
		if (lpList[i] == iClass)
		{
			return true;
		}
	}

	return false;
}

// Local SDK actor predicate for S22 sub_1403A8150/sub_1403AF5B0.
// Check storage before any admission/reward consumer reads player data.
static bool IsDoppelGangerUser(int aIndex)
{
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return false;
	}
	LPOBJ lpUser = &gObj[aIndex];
	return lpUser->Connected == PLAYER_PLAYING && lpUser->Type == OBJ_USER && lpUser->m_PlayerData != NULL;
}

// ---------------------------------------------------------------- CDoppelGangerMonsterHerd

CDoppelGangerMonsterHerd::CDoppelGangerMonsterHerd(void)
{
	this->m_iRoom = -1;
	this->m_iParty = -1;
	this->m_nPosIndex = 0;
	this->m_nStartPosInfo = 0;
	this->m_nEndPosInfo = 0;
	this->m_bMove = TRUE;
}

CDoppelGangerMonsterHerd::~CDoppelGangerMonsterHerd(void)
{
}

BOOL CDoppelGangerMonsterHerd::Start()
{
	return this->MonsterHerd::Start();
}

// Local SDK ownership correction for S22 sub_1403AEBD0/sub_1403A9C90
// inherited Stop calls. Stale herd entries must not delete a recycled object
// belonging to another owner; release the list lock before object callbacks.
void CDoppelGangerMonsterHerd::Stop()
{
	std::vector<int> indices;
	EnterCriticalSection(&this->m_critMonsterHerd);
	this->m_bHerdActive = FALSE;
	for(std::map<int, _MONSTER_HERD_DATA>::iterator it = this->m_mapMonsterHerd.begin(); it != this->m_mapMonsterHerd.end(); it++)
	{
		int iMonster = it->second.m_iIndex;
		if(ObjectMaxRange(iMonster) == FALSE)
		{
			continue;
		}
		LPOBJ lpMonster = &gObj[iMonster];
		if(lpMonster->Type == OBJ_MONSTER && lpMonster->m_lpMonsterHerd == this && lpMonster->m_iDoppelGangerRoom == this->m_iRoom && lpMonster->m_iDoppelGangerParty == this->m_iParty)
		{
			indices.push_back(iMonster);
		}
	}
	this->m_mapMonsterHerd.clear();
	LeaveCriticalSection(&this->m_critMonsterHerd);
	for(std::vector<int>::iterator it = indices.begin(); it != indices.end(); it++)
	{
		gObjDel(*it);
	}
}

BOOL CDoppelGangerMonsterHerd::MonsterHerdItemDrop(OBJECTSTRUCT* lpObj)
{
	return FALSE;
}

// dump vfunc18 1403A5170: a herd monster hit by a playing character waits a second
void CDoppelGangerMonsterHerd::MonsterAttackAction(OBJECTSTRUCT *lpObj, OBJECTSTRUCT *lpTargetObj)
{
	if (lpObj == NULL || lpTargetObj == NULL || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) == TRUE)
	{
		return;
	}

	if (lpObj->Connected >= PLAYER_PLAYING && lpObj->Type == OBJ_USER && lpTargetObj->Connected >= PLAYER_PLAYING)
	{
		lpObj->NextActionTime = 1000;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403A51C0: original spawn data.
// SDK gObjSetMonster resets room/party; restore these owner links AFTER that
// initialization so monsters/chests retain their event AI and reward routing.
int CDoppelGangerMonsterHerd::AddMonsterEX(int iMonsterType, int bAttackFirst, int nMonsterLevel, int nMonsterHp, int nMonsterAttMin, int nMonsterAttMax, int nMonsterDef)
{
	if(this->m_bHasInfo == FALSE)
	{
		return -1;
	}

	BYTE cX;
	BYTE cY;

	if(this->GetRandomLocation(cX, cY) == FALSE)
	{
		return -1;
	}

	int iIndex = gObjAddMonster(this->m_iMapNumber);

	if(iIndex < 0)
	{
		g_Log.Add("[DoppelGanger] AddMonsterEx Fail(%d) [Class: %d][%d][%d, %d]", iIndex, iMonsterType, this->m_iMapNumber, cX, cY);
		return -1;
	}

	LPOBJ lpObj = &gObj[iIndex];

	lpObj->m_PosNum = -1;
	lpObj->X = cX;
	lpObj->Y = cY;
	lpObj->MTX = cX;
	lpObj->MTY = cY;
	lpObj->TX = cX;
	lpObj->TY = cY;
	lpObj->m_OldX = cX;
	lpObj->m_OldY = cY;
	lpObj->StartX = cX;
	lpObj->StartY = cY;
	lpObj->MapNumber = this->m_iMapNumber;

	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(iMonsterType);

	if(lpAttr == NULL)
	{
		gObjDel(iIndex);
		return -1;
	}

	lpObj->Level = lpAttr->m_Level;
	gObjSetMonster(iIndex, iMonsterType);
	lpObj->m_iDoppelGangerRoom = this->m_iRoom;
	lpObj->m_iDoppelGangerParty = this->m_iParty;

	lpObj->Level = nMonsterLevel;
	lpObj->m_AttackDamageMin = nMonsterAttMin;
	lpObj->m_AttackDamageMax = nMonsterAttMax;
	lpObj->Life = nMonsterHp;
	lpObj->MaxLife = nMonsterHp;
	lpObj->m_Defense = nMonsterDef;
	lpObj->m_MagicDefense = nMonsterDef;
	lpObj->MaxRegenTime = 1000;
	lpObj->Dir = rand() % 8;
	lpObj->m_bIsMonsterAttackFirst = bAttackFirst != FALSE;
	lpObj->m_bIsInMonsterHerd = true;
	lpObj->m_lpMonsterHerd = this;

	EnterCriticalSection(&this->m_critMonsterHerd);

	_MONSTER_HERD_DATA pMonsterData;
	pMonsterData.m_iIndex = iIndex;
	pMonsterData.m_iType = iMonsterType;
	pMonsterData.m_iX = cX;
	pMonsterData.m_iY = cY;
	pMonsterData.m_bRegen = FALSE;

	this->m_mapMonsterHerd.insert(std::pair<int, _MONSTER_HERD_DATA>(iIndex, pMonsterData));

	LeaveCriticalSection(&this->m_critMonsterHerd);

	return iIndex;
}

// dump vfunc9 1403A5470
BOOL CDoppelGangerMonsterHerd::GetRandomLocation(BYTE &cX, BYTE &cY)
{
	if (this->m_bHasInfo == FALSE || MAX_MAP_RANGE(this->m_iMapNumber) == FALSE)
	{
		return FALSE;
	}

	int iCount = 100;

	while (iCount-- != 0)
	{
		cX = this->m_iCUR_X + ((rand() % 2 == 0) ? -1 : 1) * (rand() % (this->m_iRADIUS + 1));
		cY = this->m_iCUR_Y + ((rand() % 2 == 0) ? -1 : 1) * (rand() % (this->m_iRADIUS + 1));

		if ((MapC[this->m_iMapNumber].GetAttr(cX, cY) & 0xFD) == 0)
		{
			return TRUE;
		}
	}

	return FALSE;
}

BOOL CDoppelGangerMonsterHerd::SetTotalInfo(int iRoom, int iParty, int nPosInfo, int bMove)
{
	BYTE btX = 0;
	BYTE btY = 0;

	g_DoppelGanger.m_PosInfo.GetCenterPosition(iParty, nPosInfo, &btX, &btY);

	this->m_iRoom = iRoom;
	this->m_iParty = iParty;
	this->m_iMapNumber = DOPPELGANGER_FIRST_MAP + iRoom;
	this->m_iCUR_X = btX;
	this->m_iCUR_Y = btY;
	this->m_iRADIUS = 4;
	this->m_nStartPosInfo = nPosInfo;
	this->m_nPosIndex = nPosInfo;
	this->m_bMove = bMove;
	this->m_bHasInfo = TRUE;

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1403A55E0: original herd AI states.
// Validate the target index before one binding and use that same target for
// distance, wall and attack decisions; no skill/chase policy is changed.
void CDoppelGangerMonsterHerd::MonsterBaseAct(LPOBJ lpObj)
{
	LPOBJ lpTargetObj = NULL;

	if(ObjectMaxRange(lpObj->TargetNumber) != FALSE)
	{
		lpTargetObj = &gObj[lpObj->TargetNumber];
	}
	else
	{
		lpObj->m_ActState.Emotion = 0;
	}

	switch(lpObj->m_ActState.Emotion)
	{
	case 0:
	{
		if(lpObj->m_ActState.Attack != 0)
		{
			lpObj->m_ActState.Attack = 0;
			lpObj->TargetNumber = -1;
			lpObj->NextActionTime = 100;
		}

		if(lpObj->m_MoveRange > 0 &&
		   !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZE_2) &&
		   !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EARTH_BINDS) &&
		   !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE))
		{
			this->MonsterMoveAction(lpObj);
		}

		if(lpObj->Class == 529 || lpObj->Class == 530)
		{
			g_DoppelGanger.AngerKillerAttack(lpObj);
		}

		if(lpObj->m_bIsMonsterAttackFirst)
		{
			lpObj->TargetNumber = gObjMonsterSearchEnemy(lpObj, OBJ_USER);

			if(lpObj->TargetNumber >= 0)
			{
				if(lpObj->Class == 533)
				{
					lpObj->m_ActState.EmotionCount = 30;
					lpObj->NextActionTime = 1000;
					lpObj->m_ActState.Move = 0;
					lpObj->PathStartEnd = 0;
				}

				else
				{
					lpObj->m_ActState.EmotionCount = 10;
				}

				lpObj->m_ActState.Emotion = 1;
			}
		}
	}
	break;

	case 1:
		if(lpObj->Class == 529 || lpObj->Class == 530)
		{
			lpObj->m_ActState.Emotion = 0;
			lpObj->m_ActState.EmotionCount = 0;
		}

		if(lpObj->m_ActState.EmotionCount > 0)
		{
			lpObj->m_ActState.EmotionCount--;
		}

		else
		{
			lpObj->m_ActState.Emotion = 0;
		}

		if(lpTargetObj != NULL && lpObj->PathStartEnd == 0)
		{
			int dis = gObjCalDistance(lpObj, lpTargetObj);
			int attackRange = (lpObj->m_AttackType >= 100) ? lpObj->m_AttackRange + 2 : lpObj->m_AttackRange;

			if(dis > attackRange)
			{
				if(gObjMonsterGetTargetPos(lpObj) == TRUE)
				{
					if(MAX_MAP_RANGE(lpObj->MapNumber) == FALSE)
					{
						break;
					}

					if(MapC[lpObj->MapNumber].CheckWall(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY) == TRUE)
					{
						lpObj->m_ActState.Move = 1;
						lpObj->NextActionTime = 100;
						lpObj->Dir = GetPathPacketDirPos(lpTargetObj->X - lpObj->X, lpTargetObj->Y - lpObj->Y);
					}

					else
					{
						this->MonsterMoveAction(lpObj);
						lpObj->m_ActState.Emotion = 0;
						lpObj->m_ActState.EmotionCount = 10;
					}
				}

				else
				{
					this->MonsterMoveAction(lpObj);
					lpObj->m_ActState.Emotion = 3;
					lpObj->m_ActState.EmotionCount = 10;
				}
			}

			else
			{
				if(MAX_MAP_RANGE(lpTargetObj->MapNumber) == FALSE)
				{
					break;
				}

				int map = lpTargetObj->MapNumber;

				if(MapC[map].CheckWall(lpObj->X, lpObj->Y, lpTargetObj->X, lpTargetObj->Y) == TRUE)
				{
					if((MapC[map].GetAttr(lpTargetObj->X, lpTargetObj->Y) & 1) != 1)
					{
						lpObj->m_ActState.Attack = 1;
					}
					else
					{
						lpObj->TargetNumber = -1;
						lpObj->m_ActState.Emotion = 1;
					}

					lpObj->Dir = GetPathPacketDirPos(lpTargetObj->X - lpObj->X, lpTargetObj->Y - lpObj->Y);
					lpObj->NextActionTime = 100;
				}
			}
		}
		break;

	case 3:
		if(lpObj->m_ActState.EmotionCount > 0)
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
		break;
	}
}

// dump 1403A59F0: the herd heads to the center of its next lane rectangle (stays for a still herd)
BOOL CDoppelGangerMonsterHerd::MoveHerd()
{
	if (this->m_bHasInfo == FALSE || MAX_MAP_RANGE(this->m_iMapNumber) == FALSE)
	{
		return FALSE;
	}

	int nNextPosIndex = this->m_nPosIndex;

	if (this->m_bMove == TRUE)
	{
		nNextPosIndex = min(this->m_nPosIndex + 1, MAX_DOPPELGANGER_POS_INFO - 1);
	}

	BYTE X = 0;
	BYTE Y = 0;

	g_DoppelGanger.m_PosInfo.GetCenterPosition(this->m_iParty, nNextPosIndex, &X, &Y);

	if ((MapC[this->m_iMapNumber].GetAttr(X, Y) & 0x0D) != 0)
	{
		return FALSE;
	}

	this->m_iCUR_X = X;
	this->m_iCUR_Y = Y;
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1403A5A80: end an empty/dead herd.
// Scan under its existing lock and count only monsters still linked to it.
void CDoppelGangerMonsterHerd::ArrangeMonsterHerd()
{
	if(this->IsActive() == FALSE)
	{
		return;
	}

	EnterCriticalSection(&this->m_critMonsterHerd);
	bool bLiving = false;
	for(std::map<int, _MONSTER_HERD_DATA>::iterator it = this->m_mapMonsterHerd.begin(); it != this->m_mapMonsterHerd.end(); it++)
	{
		int iMonster = it->second.m_iIndex;
		if(ObjectMaxRange(iMonster) == FALSE)
		{
			continue;
		}
		LPOBJ lpMonster = &gObj[iMonster];
		if(lpMonster->Live == TRUE && lpMonster->m_lpMonsterHerd == this && lpMonster->m_iDoppelGangerRoom == this->m_iRoom && lpMonster->m_iDoppelGangerParty == this->m_iParty)
		{
			bLiving = true;
			break;
		}
	}
	if(bLiving == false)
	{
		this->SetActive(FALSE);
	}
	LeaveCriticalSection(&this->m_critMonsterHerd);
}

BOOL CDoppelGangerMonsterHerd::IsActive()
{
	return this->m_bHerdActive;
}

void CDoppelGangerMonsterHerd::SetActive(BOOL bActive)
{
	this->m_bHerdActive = bActive;
}

void CDoppelGangerMonsterHerd::SetPosIndex(int nPosIndex)
{
	this->m_nPosIndex = nPosIndex;
}

int CDoppelGangerMonsterHerd::GetMonsterSize()
{
	return this->m_mapMonsterHerd.size();
}

void CDoppelGangerMonsterHerd::SetEndPosition(int nPosIndex)
{
	this->m_nEndPosInfo = nPosIndex;
}

int CDoppelGangerMonsterHerd::GetPosIndex()
{
	return this->m_nPosIndex;
}

int CDoppelGangerMonsterHerd::GetEndPosIndex()
{
	return this->m_nEndPosInfo;
}

int CDoppelGangerMonsterHerd::IsMove()
{
	return this->m_bMove;
}

// Local SDK construction for S22 IGC.GameServer_R_dump.exe
// sub_1403A6390/sub_1403A6360. Seed roster/chest indices before the SDK
// ClearRoomInfo integration; construction must not inspect live-world actors.
CDoppelGanger::CDoppelGanger(void)
{
	this->m_bDoppelGangerEnable = false;
	this->m_fDPExpRate = 1.0f;
	this->m_fDPMasterLevelExpRate = 1.0f;
	this->m_fDPMajesticExpRate = 1.0f;
	this->m_iBaseContributionReward = 50;
	this->m_iContributionRewardLevelCalcValue = 10;
	this->m_bNotifyStarted = false;
	this->m_i64NotifyTick = 0;
	memset(this->m_pDoppelGangerAttr, 0, sizeof(this->m_pDoppelGangerAttr));
	InitializeCriticalSection(&this->m_critUserData);

	for(int r = 0; r < MAX_DOPPELGANGER_ROOM; r++)
	{
		for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
		{
			DOPPELGANGER_PARTY* lpParty = &this->m_Room[r].Party[p];

			InitializeCriticalSection(&lpParty->critBox);
			lpParty->iLastBoxIndex = -1;

			for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
			{
				lpParty->iUser[i] = -1;
			}

			for(int i = 0; i < MAX_DOPPELGANGER_TREASURE_BOX; i++)
			{
				lpParty->iMiddleBoxIndex[i] = -1;
			}
		}

		this->ClearRoomInfo(r);
		this->m_Room[r].btState = DOPPELGANGER_STATE_NONE;
		this->m_Room[r].i64StateTick = 0;
	}
}

CDoppelGanger::~CDoppelGanger(void)
{
	for (int r = 0; r < MAX_DOPPELGANGER_ROOM; r++)
	{
		for (int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
		{
			DeleteCriticalSection(&this->m_Room[r].Party[p].critBox);
		}
	}

	DeleteCriticalSection(&this->m_critUserData);
}

DOPPELGANGER_PARTY * CDoppelGanger::GetParty(int iRoom, int iParty)
{
	if (iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM || iParty < 0 || iParty >= MAX_DOPPELGANGER_PARTY)
	{
		return NULL;
	}

	return &this->m_Room[iRoom].Party[iParty];
}

// Local SDK roster integration of S22 sub_1403A8E60/sub_1403AAE60.
// Register writes both object links; character reset removes them. Validate
// those links before a delayed operation can act on a reused object slot.
LPOBJ CDoppelGanger::GetPartyUser(int iRoom, int iParty, int aIndex)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);
	if(lpParty == NULL || IsDoppelGangerUser(aIndex) == false)
	{
		return NULL;
	}
	LPOBJ lpUser = &gObj[aIndex];
	if(lpUser->m_iDoppelGangerRoom != iRoom || lpUser->m_iDoppelGangerParty != iParty)
	{
		return NULL;
	}
	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(lpParty->iUser[i] == aIndex)
		{
			return lpUser;
		}
	}
	return NULL;
}

// Local SDK ownership integration of S22 sub_1403A9F50/sub_1403AA350/
// sub_1403AA9D0/sub_1403AEEB0: a saved object index may already be reused.
// Check the original class, room/lane and map before deleting that object.
void CDoppelGanger::DeleteRoomMonster(int iRoom, int iParty, int iMonster, int iClass)
{
	if(ObjectMaxRange(iMonster) == FALSE)
	{
		return;
	}
	LPOBJ lpEventObject = &gObj[iMonster];
	if(lpEventObject->Class == iClass && lpEventObject->MapNumber == DOPPELGANGER_FIRST_MAP + iRoom && lpEventObject->m_iDoppelGangerRoom == iRoom && lpEventObject->m_iDoppelGangerParty == iParty)
	{
		gObjDel(iMonster);
	}
}

// Local extraction of ticket validation in S22 sub_1403A8150/sub_1403A8B20.
// Add the wire BYTE relative slot in int; 244..255 must not wrap into wear.
CItem* CDoppelGanger::GetEnterTicket(LPOBJ lpObj, BYTE btItemPos)
{
	int iPosition = (int)btItemPos + INVENTORY_BAG_START;
	if(lpObj == NULL || lpObj->pInventory == NULL || iPosition >= MAIN_INVENTORY_SIZE)
	{
		return NULL;
	}
	CItem* lpTicket = &lpObj->pInventory[iPosition];
	if(lpTicket->IsItem() == FALSE || (lpTicket->m_Type != ITEMGET(14, 111) && (lpTicket->m_Type != ITEMGET(13, 125) || lpTicket->m_Durability < 1.0f)))
	{
		return NULL;
	}
	return lpTicket;
}

// dump 1403ACDA0
void CDoppelGanger::DoppelgangerInfoLoad()
{
	CIniReader ReadDG(g_ConfigRead.GetPath("\\Events\\DoppelGanger\\DoppelGanger.ini"));

	bool bEnable = ReadDG.ReadInt("DoppelGanger", "Enable", 1) != 0;

	if (g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_DG) == false)
	{
		bEnable = false;
	}

	this->m_bDoppelGangerEnable = bEnable;
	this->m_fDPExpRate = ReadDG.ReadFloat("DoppelGanger", "ExpMultiplier", 1.0f);
	this->m_fDPMasterLevelExpRate = ReadDG.ReadFloat("DoppelGanger", "MasterExpMultiplier", 1.0f);
	this->m_fDPMajesticExpRate = ReadDG.ReadFloat("DoppelGanger", "MajesticExpMultiplier", 1.0f);	// majestic party exp (CExpManager::GetDoppelGangerExpRate)
	this->m_iBaseContributionReward = ReadDG.ReadInt("DoppelGanger", "BaseContributionReward", 50);
	this->m_iContributionRewardLevelCalcValue = ReadDG.ReadInt("DoppelGanger", "ContributionRewardLevelCalcValue", 10);

	if (this->m_iContributionRewardLevelCalcValue <= 0)
	{
		this->m_iContributionRewardLevelCalcValue = 10;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403ACCB0: SpeedServer exclusion,
// positions/config/attributes. Keep the already-tested20-class correction;
// a failed SDK loader must not enable a room with missing/stale data.
void CDoppelGanger::DoppelgangerProcessInit()
{
	if(g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_DG) == false ||
	   g_ConfigRead.server.GetServerEventType() == SERVER_EVENT_SPEEDSERVER)
	{
		for(int r = 0; r < MAX_DOPPELGANGER_ROOM; r++)
		{
			this->SetState(r, DOPPELGANGER_STATE_NONE);
		}
		this->m_bDoppelGangerEnable = false;
		return;
	}

	this->m_PosInfo.LoadDoppelgangerPosInfo(g_ConfigRead.GetPath("\\Events\\DoppelGanger\\DoppelGanger_PositionInfo.xml"));
	this->m_DPEventInfo.LoadDoppelgangerEventInfo(g_ConfigRead.GetPath("\\Events\\DoppelGanger\\DoppelGanger_EventInfo.xml"));

	if(this->m_PosInfo.IsLoaded() == false || this->m_DPEventInfo.IsLoaded() == false)
	{
		for(int r = 0; r < MAX_DOPPELGANGER_ROOM; r++)
		{
			this->SetState(r, DOPPELGANGER_STATE_NONE);
		}
		this->m_bDoppelGangerEnable = false;
		return;
	}

	for(int i = 0; i < MAX_DOPPELGANGER_MONSTER_ATTR; i++)
	{
		this->m_pDoppelGangerAttr[i] = gMAttr.GetAttr(g_DoppelGangerAttrClass[i]);

		if(this->m_pDoppelGangerAttr[i] == NULL)
		{
			g_Log.MsgBox("Warning! : Can't find monster attribute. %d (%s %d)", g_DoppelGangerAttrClass[i], __FILE__, __LINE__);
		}
	}

	for(int r = 0; r < MAX_DOPPELGANGER_ROOM; r++)
	{
		this->SetState(r, DOPPELGANGER_STATE_NONE);
	}
}

BYTE CDoppelGanger::GetState(int iRoom)
{
	if (iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return 0xFF;
	}

	return this->m_Room[iRoom].btState;
}

void CDoppelGanger::SetState(int iRoom, BYTE btState)
{
	if (iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return;
	}

	switch (btState)
	{
		case DOPPELGANGER_STATE_NONE:			this->SetState_None(iRoom);			break;
		case DOPPELGANGER_STATE_READY:			this->SetState_Ready(iRoom);		break;
		case DOPPELGANGER_STATE_PLAY:			this->SetState_Playing(iRoom);		break;
		case DOPPELGANGER_STATE_END:			this->SetState_End(iRoom);			break;
		case DOPPELGANGER_STATE_TEAM_BATTLE:	this->SetState_TeamBattle(iRoom);	break;
	}

	this->m_Room[iRoom].btState = btState;
	this->m_Room[iRoom].i64StateTick = GetTickCount64();
}

// dump 1403A6570 (TimerProcQueue)
void CDoppelGanger::ProcDoppelganger()
{
	if (this->m_bDoppelGangerEnable == false)
	{
		return;
	}

	for (int r = 0; r < MAX_DOPPELGANGER_ROOM; r++)
	{
		switch (this->GetState(r))
		{
			case DOPPELGANGER_STATE_NONE:			this->ProcState_None(r);		break;
			case DOPPELGANGER_STATE_READY:			this->ProcState_Ready(r);		break;
			case DOPPELGANGER_STATE_PLAY:			this->ProcState_Playing(r);		break;
			case DOPPELGANGER_STATE_END:			this->ProcState_End(r);			break;
			case DOPPELGANGER_STATE_TEAM_BATTLE:	this->ProcState_TeamBattle(r);	break;
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403A9F50: reset room data.
// Delete only matching room-owned chests before clearing their saved indices;
// a recycled index must not remove another event's object.
void CDoppelGanger::ClearRoomInfo(int iRoom)
{
	if(iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return;
	}

	DOPPELGANGER_ROOM* lpRoom = &this->m_Room[iRoom];

	lpRoom->iUserCount = 0;
	lpRoom->iPartyCount = 0;
	lpRoom->iWinner = -1;
	lpRoom->bResult = false;
	lpRoom->bEndNotice = false;
	lpRoom->bReadyNotice = false;
	lpRoom->i64ResultTick = 0;
	lpRoom->iCloseStep = 0;
	lpRoom->i64HerdTick = 0;
	lpRoom->i64PosTick = 0;
	lpRoom->i64ReadyTick = 0;

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &lpRoom->Party[p];

		lpParty->iPartyNumber = -1;
		lpParty->iUserCount = 0;
		lpParty->bActive = false;
		lpParty->bEntered = false;
		lpParty->iKillCount = 0;
		lpParty->iLeader = -1;
		lpParty->i64CountdownTick = 0;
		lpParty->iCountdown = 5;
		lpParty->btTicketPos = 0xFF;
		lpParty->iTotalLevel = 0;
		lpParty->i64IceWorkerTick = 0;
		lpParty->btIceWorkerState = 1;
		lpParty->btKillerState = 0;
		lpParty->iKillerHp = 0;
		lpParty->btAngerKillerState = 0;
		lpParty->iAngerKillerHp = 0;
		lpParty->bMiddleBoxOpen = false;
		lpParty->i64MiddleBoxTick = 0;
		lpParty->bMiddleBoxRegen = false;
		lpParty->bLastBoxOpen = false;
		lpParty->iGoalCount = 0;
		lpParty->iFirstMonsterIndex = -1;
		lpParty->btFirstMonsterPos = 0;
		lpParty->bMissionFail = false;
		lpParty->i64FailTick = 0;
		lpParty->bIceWorkerMission = true;
		lpParty->bIceWorkerNotice = false;
		lpParty->iHerdStage = 0;
		lpParty->i64HerdTick = 0;

		for(int i = 0; i < MAX_DOPPELGANGER_ICEWORKER; i++)
		{
			lpParty->iIceWorkerIndex[i] = -1;
		}

		for(int i = 0; i < MAX_DOPPELGANGER_LARVA; i++)
		{
			lpParty->iLarvaIndex[i] = -1;
		}

		for(int i = 0; i < MAX_DOPPELGANGER_KILLER; i++)
		{
			lpParty->iKillerIndex[i] = -1;
			lpParty->bMiddleBossKill[i] = false;
		}

		for(int i = 0; i < MAX_DOPPELGANGER_TREASURE_BOX; i++)
		{
			if(lpParty->iMiddleBoxIndex[i] != -1 && ObjectMaxRange(lpParty->iMiddleBoxIndex[i]) == true)
			{
				this->DeleteRoomMonster(iRoom, p, lpParty->iMiddleBoxIndex[i], 541);
			}

			lpParty->iMiddleBoxIndex[i] = -1;
		}

		if(lpParty->iLastBoxIndex != -1 && ObjectMaxRange(lpParty->iLastBoxIndex) == true)
		{
			this->DeleteRoomMonster(iRoom, p, lpParty->iLastBoxIndex, 542);
		}

		lpParty->iLastBoxIndex = -1;

		for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
		{
			LPOBJ lpUser = this->GetPartyUser(iRoom, p, lpParty->iUser[i]);
			if(lpUser != NULL)
			{
				lpUser->m_iDoppelGangerRoom = -1;
				lpUser->m_iDoppelGangerParty = -1;
			}
			lpParty->iUser[i] = -1;
		}
	}
}

// ---------------------------------------------------------------- states

// dump 1403A9670: boxes deleted, users out, room cleared
void CDoppelGanger::SetState_None(int iRoom)
{
	g_Log.Add("[DoppelGanger] State NONE [ROOM_INDEX]:%d", iRoom);

	this->KickRoom(iRoom);
	this->ClearRoomInfo(iRoom);
}

// dump 1403A9820
void CDoppelGanger::SetState_Ready(int iRoom)
{
	g_Log.Add("[DoppelGanger] State READY [ROOM_INDEX]:%d", iRoom);

	DOPPELGANGER_ROOM * lpRoom = &this->m_Room[iRoom];

	lpRoom->bEndNotice = false;
	lpRoom->iCloseStep = 0;
	lpRoom->bReadyNotice = false;

	for (int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY * lpParty = &lpRoom->Party[p];

		lpParty->iFirstMonsterIndex = -1;
		lpParty->btFirstMonsterPos = 0;
		lpParty->iGoalCount = 0;
		lpParty->bMissionFail = false;
		lpParty->bIceWorkerMission = true;
		lpParty->bIceWorkerNotice = false;
		lpParty->iHerdStage = 0;
		lpParty->i64HerdTick = 0;
		lpParty->btIceWorkerState = 1;
		lpParty->btKillerState = 0;
		lpParty->btAngerKillerState = 0;
		lpParty->bMiddleBoxRegen = false;

		for (int i = 0; i < MAX_DOPPELGANGER_ICEWORKER; i++)
		{
			lpParty->iIceWorkerIndex[i] = -1;
		}

		for (int i = 0; i < MAX_DOPPELGANGER_KILLER; i++)
		{
			lpParty->iKillerIndex[i] = -1;
		}

		EnterCriticalSection(&lpParty->critBox);
		lpParty->bMiddleBoxOpen = true;
		lpParty->bLastBoxOpen = true;
		LeaveCriticalSection(&lpParty->critBox);
	}

	lpRoom->i64ReadyTick = GetTickCount64();
	this->SendState(iRoom, 1);
}

// S22 IGC.GameServer_R_dump.exe sub_1403A99F0: start clocks, increment
// counts at PLAY and remove waiting walls. Only the room's present registered
// users receive the daily count; the shared75 persistence path is unchanged.
void CDoppelGanger::SetState_Playing(int iRoom)
{
	DOPPELGANGER_ROOM* lpRoom = &this->m_Room[iRoom];
	ULONGLONG i64Now = GetTickCount64();

	g_Log.Add("[DoppelGanger] State PLAY [ROOM_INDEX]:%d", iRoom);
	g_Log.Add("[DoppelGanger] (%d) Doppelganger Quest Start (UserCount:%d)", iRoom, lpRoom->iUserCount);

	lpRoom->i64HerdTick = i64Now;
	lpRoom->i64PosTick = i64Now;

	char szLog[1024];
	sprintf(szLog, "[DoppelGanger] PlayUser [%d][%d] ", iRoom, lpRoom->iPartyCount);

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &lpRoom->Party[p];

		if(lpParty->bActive == false)
		{
			continue;
		}

		lpParty->i64HerdTick = i64Now;

		for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
		{
			int aIndex = lpParty->iUser[i];

			LPOBJ lpObj = this->GetPartyUser(iRoom, p, aIndex);

			if(lpObj == NULL || lpObj->MapNumber != DOPPELGANGER_FIRST_MAP + iRoom)
			{
				continue;
			}

			int iLen = strlen(szLog);

			if(iLen < sizeof(szLog) - 32)
			{
				sprintf(&szLog[iLen], "(%s)(%s)", lpObj->AccountID, lpObj->Name);
			}

			g_EventMapPoint.AddEnterCount(lpObj, EVENTMAP_DOPPELGANGER);

			g_Log.Add("[DoppelGanger][EnterCountLimit] ACC:%s, Name:%s, Class:%d, Zone:%d, Count:%d, PartyNum:%d", lpObj->AccountID, lpObj->Name,
					  lpObj->Class, iRoom + 1, lpObj->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_DOPPELGANGER], lpObj->PartyNumber);
		}

		this->SendWaitingZone(iRoom, p, 1);
		this->SendGoalCount(iRoom, p);
	}

	g_Log.Add(szLog);
	this->SendState(iRoom, 2);
}

// S22 IGC.GameServer_R_dump.exe sub_1403A9C90: stop herds/larvas and
// reset result, winner, final notice and result timer before END state packet.
void CDoppelGanger::SetState_End(int iRoom)
{
	g_Log.Add("[DoppelGanger] State END [ROOM_INDEX]:%d", iRoom);

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		this->StopAllHerds(iRoom, p);
	}

	this->m_Room[iRoom].bResult = false;
	this->m_Room[iRoom].iWinner = -1;
	this->m_Room[iRoom].bEndNotice = false;
	this->m_Room[iRoom].i64ResultTick = 0;
	this->SendState(iRoom, 3);
}

// S22 IGC.GameServer_R_dump.exe sub_1403A9DF0: stop waves and move
// active parties to gates381+4*room+lane. A stale roster index cannot move
// another registration; retain the original map and state notification order.
void CDoppelGanger::SetState_TeamBattle(int iRoom)
{
	g_Log.Add("[DoppelGanger] State TEAM_BATTLE [ROOM_INDEX]:%d", iRoom);

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		this->StopAllHerds(iRoom, p);
	}

	this->m_Room[iRoom].i64PosTick = GetTickCount64();

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &this->m_Room[iRoom].Party[p];

		if(lpParty->bActive == false)
		{
			continue;
		}

		for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
		{
			int aIndex = lpParty->iUser[i];

			LPOBJ lpUser = this->GetPartyUser(iRoom, p, aIndex);

			if(lpUser != NULL && lpUser->MapNumber == DOPPELGANGER_FIRST_MAP + iRoom)
			{
				gObjMoveGate(aIndex, DOPPELGANGER_GATE_BATTLE + 4 * iRoom + p);
			}
		}
	}

	this->SendState(iRoom, 3);
}

// dump 1403A65E0: from the notify time a notice each minute, at the ready time the registration opens
void CDoppelGanger::ProcState_None(int iRoom)
{
	SYSTEMTIME st;
	GetLocalTime(&st);

	bool bReady = false;
	bool bFirst = false;

	for (int i = 0; i < MAX_DOPPELGANGER_SCHEDULE; i++)
	{
		DOPPELGANGER_SCHEDULE * lpTime = &this->m_DPEventInfo.m_Schedule[i];

		if (lpTime->bUsed == false)
		{
			break;
		}

		if (lpTime->iReadyHour == st.wHour && lpTime->iReadyMin == st.wMinute)
		{
			bReady = true;
			continue;
		}

		if (lpTime->iNotifyHour == st.wHour && lpTime->iNotifyMin == st.wMinute && this->m_bNotifyStarted == false)
		{
			this->m_bNotifyStarted = true;
			this->m_i64NotifyTick = GetTickCount64();
			bFirst = true;
		}

		if (this->m_bNotifyStarted == false || iRoom != 0)
		{
			continue;
		}

		if (GetTickCount64() - this->m_i64NotifyTick < 60000 && bFirst == false)
		{
			continue;
		}

		if (lpTime->iReadyHour < st.wHour || (lpTime->iReadyHour == st.wHour && lpTime->iReadyMin < st.wMinute))
		{
			continue;
		}

		int iMinutes = lpTime->iReadyMin + 60 * (lpTime->iReadyHour - st.wHour) - st.wMinute;

		bFirst = false;
		this->m_i64NotifyTick = GetTickCount64();

		if (iMinutes > 0)
		{
			GS_GDReqMapSvrMsgMultiCastLang(g_MapServerManager.GetMapSvrGroup(), 655, iMinutes);	// dump 1403A6797: to the map server group
		}

		g_EventMapPoint.GDSendEventMapInfo(EVENTMAP_STATE_DOPPELGANGER, EVENTMAP_STATE_OPEN);	// dump 1403A67A5 (room 0)
	}

	if (this->m_Room[iRoom].iUserCount > 0)
	{
		this->KickRoom(iRoom);
	}

	if (bReady == true)
	{
		this->m_bNotifyStarted = false;
		this->SetState(iRoom, DOPPELGANGER_STATE_READY);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403A6850: countdown and2:30 cutoff.
// Normalize the original cutoff through hour/day rollover; notify only the
// current registered members when the minimum-party check cancels the event.
void CDoppelGanger::ProcState_Ready(int iRoom)
{
	DOPPELGANGER_ROOM* lpRoom = &this->m_Room[iRoom];
	SYSTEMTIME st;
	GetLocalTime(&st);

	bool bStart = false;

	for(int i = 0; i < MAX_DOPPELGANGER_SCHEDULE; i++)
	{
		DOPPELGANGER_SCHEDULE* lpTime = &this->m_DPEventInfo.m_Schedule[i];

		if(lpTime->bUsed == false)
		{
			break;
		}

		if(lpTime->iStartHour == st.wHour && lpTime->iStartMin == st.wMinute)
		{
			bStart = true;
			continue;
		}

		int iCutoffMinute = (lpTime->iReadyHour * 60 + lpTime->iReadyMin + 2) % (24 * 60);

		if(iCutoffMinute != st.wHour * 60 + st.wMinute || st.wSecond < 30)
		{
			continue;
		}

		if(lpRoom->iPartyCount < this->m_DPEventInfo.GetMinParty())
		{
			for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
			{
				DOPPELGANGER_PARTY* lpParty = &lpRoom->Party[p];

				if(lpParty->bActive == true && lpParty->bEntered == true && this->GetPartyUser(iRoom, p, lpParty->iLeader) != NULL)
				{
					this->RestoreTicket(lpParty->iLeader);
					g_Log.Add("[DoppelGanger] RestoreTicket [USERINDEX]:%d", lpParty->iLeader);
				}

				for(int n = 0; n < MAX_DOPPELGANGER_USER_INFO; n++)
				{
					LPOBJ lpUser = this->GetPartyUser(iRoom, p, lpParty->iUser[n]);
					if(lpUser != NULL)
					{
						char szMsg[256];
						sprintf(szMsg, Lang.GetText(lpUser->m_iLangID, 683), this->m_DPEventInfo.GetMinParty());
						GSProtocol.GCServerMsgStringSend(szMsg, lpParty->iUser[n], 1);
						this->SendResultToUser(lpUser, DOPPELGANGER_RESULT_NOT_STARTED);
					}
				}
			}

			this->SetState(iRoom, DOPPELGANGER_STATE_END);

			if(iRoom == 0) // dump 1403A6A49
			{
				g_EventMapPoint.GDSendEventMapInfo(EVENTMAP_STATE_DOPPELGANGER, EVENTMAP_STATE_CLOSED);
			}

			return;
		}

		if(lpRoom->bReadyNotice == false)
		{
			lpRoom->bReadyNotice = true;
			this->SendNotice(iRoom, 17);
		}
	}

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &lpRoom->Party[p];

		if(lpParty->bActive == false || lpParty->bEntered == true)
		{
			continue;
		}

		if(lpParty->iCountdown <= 0)
		{
			if(ObjectMaxRange(lpParty->iLeader) == false || this->EnterParty(iRoom, lpParty->iLeader, lpParty->btTicketPos) == FALSE)
			{
				this->UnregisterParty(iRoom, p);
			}

			continue;
		}

		if(GetTickCount64() - lpParty->i64CountdownTick >= 1000)
		{
			lpParty->iCountdown--;
			lpParty->i64CountdownTick = GetTickCount64();

			if(lpParty->iCountdown != 0)
			{
				this->SendPartyMsgLang(iRoom, p, 656, lpParty->iCountdown);
			}
		}
	}

	if(bStart == true)
	{
		this->SetState(iRoom, DOPPELGANGER_STATE_PLAY);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403A6CC0: original clocks, herds,
// timeout/failure and transition. Retire only the expiring chest's own object;
// keep the native3s/1min/5s/10min cadence and existing movement integration.
void CDoppelGanger::ProcState_Playing(int iRoom)
{
	DOPPELGANGER_ROOM* lpRoom = &this->m_Room[iRoom];
	ULONGLONG i64Now = GetTickCount64();

	if(lpRoom->iPartyCount == 0)
	{
		this->SetState(iRoom, DOPPELGANGER_STATE_END);
		return;
	}

	if(i64Now - lpRoom->i64PosTick >= 1000)
	{
		for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
		{
			this->SendMonsterPos(iRoom, p);
			this->SendUserPos(iRoom, p);
		}

		lpRoom->i64PosTick = i64Now;
	}

	if(i64Now - lpRoom->i64HerdTick >= 1000)
	{
		for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
		{
			this->ArrangeMonsterHerd(iRoom, p);
		}

		this->ProcMonsterHerd(iRoom, i64Now);
		lpRoom->i64HerdTick = GetTickCount64();
	}

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &lpRoom->Party[p];

		for(int h = 0; h < MAX_DOPPELGANGER_HERD; h++)
		{
			if(lpParty->bActive == true && lpParty->Herd[h].IsActive() == TRUE)
			{
				lpParty->Herd[h].MoveHerd();
			}
		}

		// the middle chests not opened go away after a minute
		if(lpParty->bMiddleBoxRegen == true && GetTickCount64() - lpParty->i64MiddleBoxTick >= 60000)
		{
			EnterCriticalSection(&lpParty->critBox);
			lpParty->bMiddleBoxOpen = true;
			LeaveCriticalSection(&lpParty->critBox);

			for(int i = 0; i < MAX_DOPPELGANGER_TREASURE_BOX; i++)
			{
				if(lpParty->iMiddleBoxIndex[i] != -1)
				{
					this->DeleteRoomMonster(iRoom, p, lpParty->iMiddleBoxIndex[i], 541);
					lpParty->iMiddleBoxIndex[i] = -1;
				}
			}

			lpParty->bMiddleBoxRegen = false;
		}

		if(lpParty->bIceWorkerNotice == false && lpParty->btIceWorkerState == 0 && GetTickCount64() - lpParty->i64IceWorkerTick >= 30000)
		{
			lpParty->bIceWorkerNotice = true;
			this->SendNotice(iRoom, 18);
		}

		if(lpParty->bMissionFail == true && lpParty->bActive == true && i64Now - lpParty->i64FailTick >= 5000)
		{
			for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
			{
				if(IsDoppelGangerUser(lpParty->iUser[i]) == true)
				{
					LPOBJ lpObj = &gObj[lpParty->iUser[i]];
					g_Log.Add("[DoppelGanger] DoppelGanger Result [%s][%s][%d](Result:%d) RoomIndex:%d/PartyArrIndex:%d/PNum:%d", lpObj->AccountID, lpObj->Name,
							  lpObj->Class, 0, iRoom, p, lpObj->PartyNumber);
				}
			}

			this->KickParty(iRoom, p);
		}
	}

	if(i64Now - lpRoom->i64StateTick > 600000)
	{
		this->SetState(iRoom, DOPPELGANGER_STATE_TEAM_BATTLE);
	}
}

// dump 1403A7900
void CDoppelGanger::ProcState_End(int iRoom)
{
	if (GetTickCount64() - this->m_Room[iRoom].i64StateTick > 5000)
	{
		this->SetState(iRoom, DOPPELGANGER_STATE_NONE);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403A6F70: winner, rewards and
// sixty-second close. Claim the existing result flag before reward callbacks;
// loser logging must also respect the current roster links.
void CDoppelGanger::ProcState_TeamBattle(int iRoom)
{
	DOPPELGANGER_ROOM* lpRoom = &this->m_Room[iRoom];

	if(lpRoom->iPartyCount == 0)
	{
		this->SetState(iRoom, DOPPELGANGER_STATE_END);
		return;
	}

	ULONGLONG i64Now = GetTickCount64();

	if(i64Now - lpRoom->i64StateTick >= 180000 || lpRoom->iPartyCount <= 1)
	{
		if(lpRoom->bResult == false)
		{
			lpRoom->bResult = true;
			int iWinner = this->GetWinner(iRoom);
			lpRoom->iWinner = iWinner;

			for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
			{
				if(p != iWinner)
				{
					this->SendResult(iRoom, p, DOPPELGANGER_RESULT_LOSE);

					// dump 1403A70A8 (sub_1403B0620): result 0 log of every logged member of the losing party
					DOPPELGANGER_PARTY* lpLoser = this->GetParty(iRoom, p);

					for(int i = 0; lpLoser != NULL && i < MAX_DOPPELGANGER_USER_INFO; i++)
					{
						LPOBJ lpLoserObj = this->GetPartyUser(iRoom, p, lpLoser->iUser[i]);

						if(lpLoserObj == NULL)
						{
							continue;
						}

						g_Log.Add("[DoppelGanger] DoppelGanger Result [%s][%s][%d](Result:%d) RoomIndex:%d/PartyArrIndex:%d/PNum:%d", lpLoserObj->AccountID,
								  lpLoserObj->Name, lpLoserObj->Class, 0, iRoom, p, lpLoserObj->PartyNumber);
					}

					this->KickParty(iRoom, p);
				}
			}

			if(iWinner < 0)
			{
				this->KickRoom(iRoom);
				this->SetState(iRoom, DOPPELGANGER_STATE_END);
				return;
			}

			this->SendResult(iRoom, iWinner, DOPPELGANGER_RESULT_WIN);
			lpRoom->bResult = true;
			this->GiveWinnerReward(iRoom, iWinner);
			this->AddLastTreasureBox(iRoom, iWinner);
			lpRoom->i64ResultTick = GetTickCount64();

			this->SendPartyMsgLang(iRoom, iWinner, 663, 60);
		}
	}
	else if(i64Now - lpRoom->i64PosTick >= 1000)
	{
		for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
		{
			this->SendMonsterPos(iRoom, p);
			this->SendUserPos(iRoom, p);
		}

		lpRoom->i64PosTick = GetTickCount64();
	}

	if(lpRoom->bResult == false)
	{
		return;
	}

	ULONGLONG i64Elapsed = GetTickCount64() - lpRoom->i64ResultTick;

	if(i64Elapsed >= 60000)
	{
		this->KickRoom(iRoom);
		this->SetState(iRoom, DOPPELGANGER_STATE_END);
		return;
	}

	static const int s_CloseStep[3][2] = {{30000, 30}, {40000, 20}, {50000, 10}};

	if(lpRoom->iCloseStep < 3 && i64Elapsed >= (ULONGLONG)s_CloseStep[lpRoom->iCloseStep][0])
	{
		this->SendPartyMsgLang(iRoom, lpRoom->iWinner, 663, s_CloseStep[lpRoom->iCloseStep][1]);
		lpRoom->iCloseStep++;
	}
}

// ---------------------------------------------------------------- entry

// S22 IGC.GameServer_R_dump.exe sub_1403A8150: registration and original
// rejection codes. Validate the current party/storage before the first read,
// prevent BYTE inventory wrap, and keep SDK nonpositive-limit semantics.
BOOL CDoppelGanger::EnterDoppelgangerEvent(int aIndex, BYTE btItemPos)
{
	if(this->m_bDoppelGangerEnable == false || IsDoppelGangerUser(aIndex) == false)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER)
	{
		return FALSE;
	}

	PMSG_DOPPELGANGER_ENTER_RESULT pResult{};
	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xBF, 0x0E, sizeof(pResult));

	// dump 1403A81F7..1403A82D8: the daily entry count(the VIP limit 1404B6790 (2, 5) for a VIP user); the Doppelganger has no
	// entry pass over the limit
	if(lpObj->m_PlayerData->m_bEventMapEnterLoaded == false)
	{
		g_EventMapPoint.GDReqEnterCount(lpObj);
		pResult.btResult = DOPPELGANGER_ENTER_NOT_LOADED;
		memcpy(pResult.szName, lpObj->Name, MAX_ACCOUNT_LEN);
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] EnterCountLimit DB Info Not Received [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
		return FALSE;
	}

	int iEnterLimit = g_EventMapPoint.GetEnterLimit(lpObj, EVENTMAP_DOPPELGANGER);

	if(iEnterLimit > 0 && lpObj->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_DOPPELGANGER] >= iEnterLimit)
	{
		pResult.btResult = DOPPELGANGER_ENTER_COUNT_OVER;
		memcpy(pResult.szName, lpObj->Name, MAX_ACCOUNT_LEN);
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] EnterCountLimit Over Name:[%s],result:[%d], Count:[%d]", lpObj->Name, pResult.btResult,
				  lpObj->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_DOPPELGANGER]);
		return FALSE;
	}

	int iPartyNumber = lpObj->PartyNumber;

	if(gParty.IsParty(iPartyNumber) == FALSE)
	{
		pResult.btResult = DOPPELGANGER_ENTER_PARTY;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] Enter fail (PartyNubmer is %d)[Name]:%s,[result]:%d", iPartyNumber, lpObj->Name, pResult.btResult);
		return FALSE;
	}

	int iPartyCount = gParty.GetCount(iPartyNumber);

	if(iPartyCount < this->m_DPEventInfo.GetMinUserInParty())
	{
		pResult.btResult = DOPPELGANGER_ENTER_PARTY;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] Enter fail [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
		return FALSE;
	}

	int iRoom = -1;
	LPOBJ lpMembers[MAX_USER_IN_PARTY]{};

	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = -1;
		int iDBNumber = -1;

		if(gParty.GetIndexUser(iPartyNumber, i, iMember, iDBNumber) == FALSE)
		{
			return FALSE;
		}

		if(ObjectMaxRange(iMember) == false)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];
		lpMembers[i] = lpMember;

		if(IsDoppelGangerUser(iMember) == false || lpMember->PartyNumber != iPartyNumber || lpMember->DBNumber != iDBNumber)
		{
			return FALSE;
		}
		int iMemberRoom = this->m_DPEventInfo.GetRoomByLevel(lpMember->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpMember->m_PlayerData->MasterLevel), lpMember->m_PlayerData->m_iCJL); // dump 1403A8424

		if(iRoom != -1 && iMemberRoom != iRoom)
		{
			pResult.btResult = DOPPELGANGER_ENTER_LEVEL;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[DoppelGanger] Enter fail [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
			return FALSE;
		}

		iRoom = iMemberRoom;
	}

	if(iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM)
	{
		g_Log.Add("[DoppelGanger] Invalid Room Index [Name]:%s, [RoomIndex]:%d", lpObj->Name, iRoom);
		return FALSE;
	}

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		if(this->m_Room[iRoom].Party[p].bActive == true && this->m_Room[iRoom].Party[p].iPartyNumber == iPartyNumber)
		{
			pResult.btResult = DOPPELGANGER_ENTER_REGISTERED;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[DoppelGanger] Enter fail [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
			return FALSE;
		}
	}

	if(this->GetState(iRoom) != DOPPELGANGER_STATE_READY)
	{
		pResult.btResult = DOPPELGANGER_ENTER_CLOSED;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] Enter fail [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
		return FALSE;
	}

	// dump 1403A850F: the PK penalty of the party (1405AA3E0), not of each member
	if(gParty.GetPKPartyPenalty(iPartyNumber) >= 5)
	{
		pResult.btResult = DOPPELGANGER_ENTER_PK;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] Enter fail [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
		return FALSE;
	}

	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = -1;
		int iDBNumber = -1;

		if(gParty.GetIndexUser(iPartyNumber, i, iMember, iDBNumber) == FALSE)
		{
			return FALSE;
		}

		if(ObjectMaxRange(iMember) == false)
		{
			continue;
		}

		LPOBJ lpMember = lpMembers[i];

		if(lpMember == NULL || lpMember->m_Index != iMember)
		{
			return FALSE;
		}

		if(IsDoppelGangerUser(iMember) == false || lpMember->PartyNumber != iPartyNumber || lpMember->DBNumber != iDBNumber)
		{
			return FALSE;
		}

		if(lpMember->Type != OBJ_USER || lpMember->Connected <= PLAYER_LOGGED)
		{
			g_Log.Add("[DoppelGanger] Internal Error Index:%d,nUserIndex:%d,acc:%s,Name:%s", iMember, aIndex, lpObj->AccountID, lpObj->Name);
			return FALSE;
		}

		// each member: entry count loaded and under the limit (the member and the leader get the answer)
		if(lpMember->m_PlayerData->m_bEventMapEnterLoaded == false)
		{
			g_EventMapPoint.GDReqEnterCount(lpMember);
			pResult.btResult = DOPPELGANGER_ENTER_NOT_LOADED;
			memcpy(pResult.szName, lpMember->Name, MAX_ACCOUNT_LEN);
			IOCP.DataSend(iMember, (LPBYTE)&pResult, pResult.h.size);
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[DoppelGanger] EnterCountLimit DB Info Not Received [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
			return FALSE;
		}

		int iMemberLimit = g_EventMapPoint.GetEnterLimit(lpMember, EVENTMAP_DOPPELGANGER);

		if(iMemberLimit > 0 && lpMember->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_DOPPELGANGER] >= iMemberLimit)
		{
			pResult.btResult = DOPPELGANGER_ENTER_COUNT_OVER;
			memcpy(pResult.szName, lpMember->Name, MAX_ACCOUNT_LEN);
			IOCP.DataSend(iMember, (LPBYTE)&pResult, pResult.h.size);
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			g_Log.Add("[DoppelGanger] EnterCountLimit Over [Name]:%s,[result]:%d, Count:[%d]", lpObj->Name, pResult.btResult,
					  lpMember->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_DOPPELGANGER]);
			return FALSE;
		}
	}

	// dump 1403A868C..1403A86A2: nothing whilea member is in a window other than type 12
	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = -1;
		int iDBNumber = -1;

		if(gParty.GetIndexUser(iPartyNumber, i, iMember, iDBNumber) == FALSE)
		{
			return FALSE;
		}

		if(ObjectMaxRange(iMember) == false)
		{
			continue;
		}

		LPOBJ lpMember = lpMembers[i];

		if(lpMember == NULL || lpMember->m_Index != iMember)
		{
			return FALSE;
		}

		if(IsDoppelGangerUser(iMember) == false || lpMember->PartyNumber != iPartyNumber || lpMember->DBNumber != iDBNumber)
		{
			return FALSE;
		}

		if(lpMember->Type != OBJ_USER || lpMember->Connected <= PLAYER_LOGGED || (lpMember->m_IfState.use == 1 && lpMember->m_IfState.type != 12))
		{
			return FALSE;
		}
	}

	if(this->GetEnterTicket(lpObj, btItemPos) == NULL)
	{
		pResult.btResult = DOPPELGANGER_ENTER_NO_TICKET;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] Enter fail [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
		return FALSE;
	}

	if(this->RegisterParty(iRoom, iPartyNumber) == -1)
	{
		pResult.btResult = DOPPELGANGER_ENTER_ROOM_FULL;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] Enter fail [Name]:%s, [result]:%d", lpObj->Name, pResult.btResult);
		return FALSE;
	}

	int iParty = -1;

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		if(this->m_Room[iRoom].Party[p].bActive == true && this->m_Room[iRoom].Party[p].iPartyNumber == iPartyNumber)
		{
			iParty = p;
			break;
		}
	}

	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return FALSE;
	}

	lpParty->iCountdown = 5;
	lpParty->i64CountdownTick = GetTickCount64();
	lpParty->bEntered = false;
	lpParty->iLeader = aIndex;
	lpParty->btTicketPos = btItemPos;

	this->SendPartyMsgLang(iRoom, iParty, 656, lpParty->iCountdown);

	pResult.btResult = DOPPELGANGER_ENTER_REGISTERED;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(ObjectMaxRange(lpParty->iUser[i]) == true)
		{
			IOCP.DataSend(lpParty->iUser[i], (LPBYTE)&pResult, pResult.h.size);
		}
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1403A8E60 / free-slot1403A8DB0.
// Keep the existing full-room correction. Validate all members before publishing
// links, and perform duplicate/capacity/state checks under the SDK owner lock.
int CDoppelGanger::RegisterParty(int iRoom, int iPartyNumber)
{
	if(iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM || gParty.IsParty(iPartyNumber) == FALSE)
	{
		return -1;
	}
	EnterCriticalSection(&this->m_critUserData);
	DOPPELGANGER_ROOM* lpRoom = &this->m_Room[iRoom];
	if(lpRoom->btState != DOPPELGANGER_STATE_READY || lpRoom->iPartyCount >= MAX_DOPPELGANGER_PARTY)
	{
		LeaveCriticalSection(&this->m_critUserData);
		return -1;
	}
	int iParty = -1;
	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		if(lpRoom->Party[p].bActive && lpRoom->Party[p].iPartyNumber == iPartyNumber)
		{
			LeaveCriticalSection(&this->m_critUserData);
			return -1;
		}
		if(lpRoom->Party[p].bActive == false && lpRoom->Party[p].iUserCount == 0 && iParty < 0)
		{
			iParty = p;
		}
	}
	LPOBJ lpMembers[MAX_DOPPELGANGER_USER_INFO]{};
	int iMemberCount = 0;
	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = -1;
		int iDBNumber = -1;
		if(gParty.GetIndexUser(iPartyNumber, i, iMember, iDBNumber) == FALSE || ObjectMaxRange(iMember) == FALSE)
		{
			continue;
		}
		LPOBJ lpMember = &gObj[iMember];
		if(IsDoppelGangerUser(iMember) == false || lpMember->PartyNumber != iPartyNumber || lpMember->DBNumber != iDBNumber || lpMember->m_iDoppelGangerRoom >= 0)
		{
			LeaveCriticalSection(&this->m_critUserData);
			return -1;
		}
		lpMembers[iMemberCount++] = lpMember;
	}
	if(iParty < 0 || iMemberCount < this->m_DPEventInfo.GetMinUserInParty())
	{
		LeaveCriticalSection(&this->m_critUserData);
		return -1;
	}
	DOPPELGANGER_PARTY* lpParty = &lpRoom->Party[iParty];
	lpParty->iPartyNumber = iPartyNumber;
	lpParty->iUserCount = iMemberCount;
	lpParty->bEntered = false;
	lpParty->iKillCount = 0;
	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		lpParty->iUser[i] = -1;
		if(i >= iMemberCount)
		{
			continue;
		}
		LPOBJ lpMember = lpMembers[i];
		lpParty->iUser[i] = lpMember->m_Index;
		lpMember->m_iDoppelGangerRoom = iRoom;
		lpMember->m_iDoppelGangerParty = iParty;
		g_Log.Add("[DoppelGanger] add user (%s/%s) RoomIndex:%d PartyIndex:%d", lpMember->AccountID, lpMember->Name, iRoom, iParty);
	}
	lpParty->bActive = true;
	lpRoom->iPartyCount++;
	this->UpdateRoomUserCount(iRoom);
	LeaveCriticalSection(&this->m_critUserData);
	return iParty;
}

// S22 IGC.GameServer_R_dump.exe sub_1403AF330/sub_1403A9090: remove the
// lane once and update totals. Clear only object links still owned by this lane;
// a reused character slot must not lose a newer registration.
void CDoppelGanger::UnregisterParty(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	EnterCriticalSection(&this->m_critUserData);

	bool bCounted = lpParty->bActive;

	if(bCounted == false && lpParty->iUserCount == 0)
	{
		LeaveCriticalSection(&this->m_critUserData);
		return;
	}

	lpParty->bActive = false;
	lpParty->bEntered = false;
	lpParty->iPartyNumber = -1;
	lpParty->iKillCount = 0;
	lpParty->iLeader = -1;
	lpParty->iCountdown = 5;
	lpParty->i64CountdownTick = 0;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		LPOBJ lpUser = this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]);
		if(lpUser != NULL)
		{
			lpUser->m_iDoppelGangerRoom = -1;
			lpUser->m_iDoppelGangerParty = -1;
		}

		lpParty->iUser[i] = -1;
	}

	lpParty->iUserCount = 0;

	if(bCounted && --this->m_Room[iRoom].iPartyCount < 0)
	{
		this->m_Room[iRoom].iPartyCount = 0;
	}

	this->UpdateRoomUserCount(iRoom);
	LeaveCriticalSection(&this->m_critUserData);

	g_Log.Add("[DoppelGanger] Delete partyInfo (RoomIndex:%d, PartyIndex:%d)", iRoom, iParty);
}

// S22 IGC.GameServer_R_dump.exe sub_1403A8B20: ticket use and lane move.
// Revalidate the registered players after the five-second countdown, and claim
// bEntered before callbacks so a repeated invocation cannot charge twice.
BOOL CDoppelGanger::EnterParty(int iRoom, int aIndex, BYTE btItemPos)
{
	if(IsDoppelGangerUser(aIndex) == false)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iParty = lpObj->m_iDoppelGangerParty;
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	PMSG_DOPPELGANGER_ENTER_RESULT pResult{};
	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xBF, 0x0E, sizeof(pResult));

	if(lpParty == NULL || this->GetPartyUser(iRoom, iParty, aIndex) != lpObj || lpParty->bActive == false || lpParty->iLeader != aIndex)
	{
		return FALSE;
	}
	if(lpParty->bEntered)
	{
		return TRUE;
	}
	if(this->GetState(iRoom) != DOPPELGANGER_STATE_READY || gParty.IsParty(lpParty->iPartyNumber) == FALSE || gParty.GetCount(lpParty->iPartyNumber) < this->m_DPEventInfo.GetMinUserInParty())
	{
		return FALSE;
	}
	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(lpParty->iUser[i] < 0)
		{
			continue;
		}
		LPOBJ lpMember = this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]);
		if(lpMember == NULL || lpMember->PartyNumber != lpParty->iPartyNumber || (lpMember->m_IfState.use == 1 && lpMember->m_IfState.type != 12))
		{
			return FALSE;
		}
		int iMemberRoom = this->m_DPEventInfo.GetRoomByLevel(lpMember->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel ? 0 : lpMember->m_PlayerData->MasterLevel), lpMember->m_PlayerData->m_iCJL);
		int iLimit = g_EventMapPoint.GetEnterLimit(lpMember, EVENTMAP_DOPPELGANGER);
		if(iMemberRoom != iRoom || lpMember->m_PlayerData->m_bEventMapEnterLoaded == false || (iLimit > 0 && lpMember->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_DOPPELGANGER] >= iLimit))
		{
			return FALSE;
		}
	}
	if(gParty.GetPKPartyPenalty(lpParty->iPartyNumber) >= 5)
	{
		return FALSE;
	}
	int btPos = (int)btItemPos + INVENTORY_BAG_START;
	CItem* lpItem = this->GetEnterTicket(lpObj, btItemPos);
	if(lpItem == NULL)
	{
		pResult.btResult = DOPPELGANGER_ENTER_NO_TICKET;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DoppelGanger] Enter fail [Name]:%s,[result]:%d", lpObj->Name, pResult.btResult);
		return FALSE;
	}

	lpParty->bEntered = true;
	this->MovePartyToLane(iRoom, iParty);

	if(lpItem->m_Type == ITEMGET(13, 125))
	{
		lpItem->m_Durability -= 1.0f;

		if(lpItem->m_Durability > 0.0f)
		{
			GSProtocol.GCItemDurSend2(aIndex, btPos, (BYTE)lpItem->m_Durability, 0);
		}
		else
		{
			gObjInventoryItemSet(aIndex, btPos, -1);
			lpItem->Clear();
			GSProtocol.GCInventoryItemDeleteSend(aIndex, btPos, 1);
		}
	}
	else
	{
		gObjInventoryItemSet(aIndex, btPos, -1);
		lpItem->Clear();
		GSProtocol.GCInventoryItemDeleteSend(aIndex, btPos, 0);
	}

	lpParty->iCountdown = 0;
	lpParty->i64CountdownTick = 0;
	lpParty->bEntered = true;
	this->SendWaitingZone(iRoom, iParty, 4);

	pResult.btResult = DOPPELGANGER_ENTER_OK;
	IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
	g_Log.Add("[DoppelGanger] Enter success [Name]:%s,[Group]:%d,[ROOM]:%d", lpObj->Name, iParty, iRoom);
	g_EventMapPoint.ResetPoint(lpObj); // dump 1403A8B20
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1403A9460: original total-level sum
// and gates345+4*room+lane, applied only to this registration's live members.
void CDoppelGanger::MovePartyToLane(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	lpParty->iTotalLevel = 0;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		int aIndex = lpParty->iUser[i];

		LPOBJ lpUser = this->GetPartyUser(iRoom, iParty, aIndex);

		if(lpUser == NULL)
		{
			continue;
		}

		lpParty->iTotalLevel += lpUser->Level + lpUser->m_PlayerData->MasterLevel;
		gObjMoveGate(aIndex, DOPPELGANGER_GATE_START + 4 * iRoom + iParty);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403A7EA0: gate503 and point reset.
// Retire competition once, but retain a failed-move roster for KickRoom retry
// during END. Waiting users already outside DG leave without a second move;
// successful move callbacks and unregister must not decrement totals twice.
void CDoppelGanger::KickParty(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		int aIndex = lpParty->iUser[i];

		LPOBJ lpUser = this->GetPartyUser(iRoom, iParty, aIndex);

		if(lpUser != NULL)
		{
			g_Log.Add("[DoppelGanger] Leave DoppelGanger %s (RoomIndex:%d/PartyArrIndex:%d)", lpUser->Name, iRoom, iParty);

			if(DG_MAP_RANGE(lpUser->MapNumber))
			{
				gObjMoveGate(aIndex, DOPPELGANGER_GATE_EXIT);
			}
			else
			{
				this->UserLeave(lpUser, false);
			}

			g_EventMapPoint.ResetPoint(lpUser); // dump 1403A7EA0
		}
	}

	this->StopAllHerds(iRoom, iParty);
	EnterCriticalSection(&this->m_critUserData);
	if(lpParty->bActive)
	{
		lpParty->bActive = false;
		if(--this->m_Room[iRoom].iPartyCount < 0)
		{
			this->m_Room[iRoom].iPartyCount = 0;
		}
	}
	LeaveCriticalSection(&this->m_critUserData);
}

// S22 IGC.GameServer_R_dump.exe sub_1403A7C40: exit all room members.
// Local split through the same gate/reset/owned-roster cleanup as KickParty.
void CDoppelGanger::KickRoom(int iRoom)
{
	if(iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return;
	}
	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		this->KickParty(iRoom, p);
	}
}

// dump 1403ADB50: the event did not start, the leader gets a ticket back
void CDoppelGanger::RestoreTicket(int aIndex)
{
	if (IsDoppelGangerUser(aIndex) == false)
	{
		return;
	}

	CItem Item;
	Item.Convert(ITEMGET(14,111), 0, 0, 0, 0, 0, 0, NULL, 0xFF, 0, CURRENT_DB_VERSION);

	BYTE btPos = gObjInventoryInsertItem(aIndex, Item);

	if (btPos == 0xFF)
	{
		g_Log.Add("[DoppelGanger] Restore Ticket Fail [%s]", gObj[aIndex].Name);
		return;
	}

	GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
	g_Log.Add("[DoppelGanger] Restore Ticket Success [%s]", gObj[aIndex].Name);
}

void CDoppelGanger::UpdateRoomUserCount(int iRoom)
{
	int iCount = 0;

	for (int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		iCount += this->m_Room[iRoom].Party[p].iUserCount;
	}

	this->m_Room[iRoom].iUserCount = iCount;
}

// Local close/move/death integration of S22 sub_1403AAE60 and failure
// notification1403AD440. Clear a matching member once; keep counts nonnegative
// when successful exit callbacks and explicit roster cleanup meet.
void CDoppelGanger::UserLeave(LPOBJ lpObj, bool bFailMsg)
{
	if(lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	int iRoom = lpObj->m_iDoppelGangerRoom;
	int iParty = lpObj->m_iDoppelGangerParty;
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	EnterCriticalSection(&this->m_critUserData);

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(lpParty->iUser[i] == lpObj->m_Index)
		{
			lpParty->iUser[i] = -1;
			if(lpParty->iUserCount > 0)
			{
				lpParty->iUserCount--;
			}
			g_Log.Add("[DoppelGanger] Leaved Player [%s][%s]", lpObj->AccountID, lpObj->Name);
		}
	}

	lpObj->m_iDoppelGangerRoom = -1;
	lpObj->m_iDoppelGangerParty = -1;
	this->UpdateRoomUserCount(iRoom);

	LeaveCriticalSection(&this->m_critUserData);

	if(lpParty->iUserCount < 1)
	{
		this->UnregisterParty(iRoom, iParty);
	}

	if(bFailMsg == true && this->GetState(iRoom) == DOPPELGANGER_STATE_PLAY && lpParty->bMissionFail == false)
	{
		this->SendResultToUser(lpObj, DOPPELGANGER_RESULT_FAIL);
	}
}

// dump 1403B08E0: a herd monster of the event (gObjMonsterProcess / gObjMonsterAttack: no random magic attack, duration magic)
bool CDoppelGanger::IsHerdMonster(int iClass)
{
	return IsDoppelGangerClass(g_DoppelGangerHerdClass, _countof(g_DoppelGangerHerdClass), iClass);
}

// gObjPlayerKiller (dump 699035): fights of the team battle are not PK
bool CDoppelGanger::IsTeamBattle(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	return DG_MAP_RANGE(lpObj->MapNumber) && DG_MAP_RANGE(lpTargetObj->MapNumber) &&
		this->GetState(lpObj->m_iDoppelGangerRoom) == DOPPELGANGER_STATE_TEAM_BATTLE && this->GetState(lpTargetObj->m_iDoppelGangerRoom) == DOPPELGANGER_STATE_TEAM_BATTLE;
}

bool CDoppelGanger::CanTeleport(LPOBJ lpObj)
{
	return this->GetState(lpObj->m_iDoppelGangerRoom) == DOPPELGANGER_STATE_PLAY;
}

// S22 IGC.GameServer_R_dump.exe sub_1403AD6B0: members, kills, level.
// Original1403AD84A changes the selected lane without updating best metrics,
// allowing a later weaker tie to replace it. Update all metrics together.
int CDoppelGanger::GetWinner(int iRoom)
{
	if(iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return -1;
	}

	int iWinner = -1;
	int iBestCount = -1;
	int iBestKill = -1;
	int iBestLevel = -1;

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &this->m_Room[iRoom].Party[p];

		if(lpParty->bActive == false)
		{
			continue;
		}
		int iCount = 0;

		for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
		{
			int aIndex = lpParty->iUser[i];

			LPOBJ lpUser = this->GetPartyUser(iRoom, p, aIndex);
			if(lpUser != NULL && lpUser->MapNumber == DOPPELGANGER_FIRST_MAP + iRoom)
			{
				iCount++;
			}
		}

		if(iCount == 0)
		{
			continue;
		}

		if(iCount > iBestCount)
		{
			iWinner = p;
			iBestCount = iCount;
			iBestKill = lpParty->iKillCount;
			iBestLevel = lpParty->iTotalLevel;
		}
		else if(iCount == iBestCount && (lpParty->iKillCount > iBestKill || (lpParty->iKillCount == iBestKill && lpParty->iTotalLevel > iBestLevel)))
		{
			iWinner = p;
			iBestCount = iCount;
			iBestKill = lpParty->iKillCount;
			iBestLevel = lpParty->iTotalLevel;
		}

		g_Log.Add("[DoppelGanger] partyIndex:%d MemberCount:%d KillCount:%d ToTalLevel:%d", p, iCount, lpParty->iKillCount, lpParty->iTotalLevel);
	}

	g_Log.Add("[DoppelGanger] Winner PartyArrIndex %d", iWinner);
	return iWinner;
}

// Local split of S22 IGC.GameServer_R_dump.exe sub_1403A6F70 plus
// sub_1403AFE60: Jewel of Life, Gens and mastery boxes. Preserve amounts,
// source4 and configured expiry; only reward registered winners on their map.
void CDoppelGanger::GiveWinnerReward(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL || lpParty->bActive == false)
	{
		return;
	}

	bool bPartyPoint = false;
	int iPartyPointSum = 0;
	int iPartyPointCount = 0;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		int aIndex = lpParty->iUser[i];

		LPOBJ lpObj = this->GetPartyUser(iRoom, iParty, aIndex);
		if(lpObj == NULL || lpObj->MapNumber != DOPPELGANGER_FIRST_MAP + iRoom)
		{
			continue;
		}

		g_Log.Add("[DoppelGanger] DoppelGanger Result [%s][%s][%d](Result:%d) RoomIndex:%d/PartyArrIndex:%d/PNum:%d", lpObj->AccountID, lpObj->Name,
				  lpObj->Class, 1, iRoom, iParty, lpObj->PartyNumber);

		// dump 1403AFE60: the Jewel of Life goes to the Gremory Case (storage 2, source 4, durability 1, days of GremoryCase.xml
		// Use Type 4: 14043A280 at 1403AFE83, 1404380F0 at 1403AFF0A)
		_stGremoryCaseItem stItem{};

		stItem.btStorageType = GC_STORAGE_CHARACTER;
		stItem.btRewardSource = GC_REWARD_DOPPELGANGER;
		stItem.wItemID = ITEMGET(14, 16);
		stItem.btItemDurability = 1;

		g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_DOPPELGANGER));

		if(g_GensSystem.IsRegGensInfluence(lpObj) == true)
		{
			int iPoint = this->m_iBaseContributionReward + (lpObj->Level + lpObj->m_PlayerData->MasterLevel) / this->m_iContributionRewardLevelCalcValue;

			g_GensSystem.AddContributePoint(lpObj, iPoint);
			g_Log.Add("[DoppelGanger] Reward Contirbute Point [%s][%s] Point[%d]", lpObj->AccountID, lpObj->Name, iPoint);

			// dump 1403B002E..1403B005B: text 564 with the points given and the contribution total (1402DDB10)
			char szMsg[256];
			sprintf(szMsg, Lang.GetText(lpObj->m_iLangID, 564), iPoint, g_GensSystem.GetContributePoint(lpObj));
			GSProtocol.GCServerMsgStringSend(szMsg, aIndex, 1);
		}

		// dump 1403A6F70: integration points of the master level winners (the energy elf gets the average points of the
		// party, counted once before the winner points), then the mastery boxes of the room
		if(g_EventMapPoint.IsPointUser(lpObj) == true)
		{
			if(bPartyPoint == false)
			{
				g_EventMapPoint.GetPartyPoint(lpObj, iPartyPointSum, iPartyPointCount);
				bPartyPoint = true;
			}

			if(g_EventMapPoint.IsEnergyElf(aIndex) == true && iPartyPointCount > 0)
			{
				g_EventMapPoint.AddUserPoint(lpObj, iPartyPointSum / iPartyPointCount, "Dopple][EnergyElf");
			}

			g_EventMapPoint.AddUserPoint(lpObj, g_EventMapPoint.GetPoint(EVENTMAP_PNT_DG_WINNING), "Dopple][Winner");
			g_EventMapPoint.GiveReward(lpObj, EVENTMAP_POINT_DOPPELGANGER, iRoom, GC_REWARD_DOPPELGANGER, "DG");
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AF5B0: BF:13 twelve-byte result.
// Original shares EBX reward across members and zeros later eligible rewards.
// Calculate each member independently and apply every internal EXP remainder;
// retain DWORD result and the original sustenance-seal exclusions.
void CDoppelGanger::SendResult(int iRoom, int iParty, BYTE btResult)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);
	const DOPPELGANGER_ROOM_INFO* lpInfo = this->m_DPEventInfo.GetRoomInfo(iRoom);

	if(lpParty == NULL)
	{
		return;
	}

	int iRoomExp = (lpInfo != NULL) ? lpInfo->iRewardExp : 0;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		int aIndex = lpParty->iUser[i];

		LPOBJ lpObj = this->GetPartyUser(iRoom, iParty, aIndex);
		if(lpObj == NULL)
		{
			continue;
		}
		int iExp = iRoomExp > 0 ? iRoomExp : 0;

		if(lpObj->MapNumber != DOPPELGANGER_FIRST_MAP + iRoom || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK3) == TRUE ||
		   gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCBANG_POINT_MARK3) == TRUE || btResult != DOPPELGANGER_RESULT_WIN)
		{
			iExp = 0;
		}
		else
		{
			UINT64 ui64Remaining = iExp;
			while(ui64Remaining > 0)
			{
				UINT64 ui64Next = this->LevelUp(aIndex, ui64Remaining);
				if(ui64Next >= ui64Remaining)
				{
					break;
				}
				ui64Remaining = ui64Next;
			}
		}

		PMSG_DOPPELGANGER_MISSION_RESULT pMsg{};
		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x13, sizeof(pMsg));
		pMsg.btMissionResult = btResult;
		pMsg.dwRewardExp = iExp;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AF930: preserve original hooks.
// Original1403AFC83 returns zero after a level and loses remaining EXP. SDK
// internal UINT64 remainder avoids that loss; no client/backend wire is widened.
UINT64 CDoppelGanger::LevelUp(int iUserIndex, UINT64 iAddExp)
{
	if(ObjectMaxRange(iUserIndex) == FALSE)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[iUserIndex];

	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->Connected != PLAYER_PLAYING)
	{
		return 0;
	}

	UINT64 ui64Remaining = 0;

	if(g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)
	{
		g_MasterLevelSkillTreeSystem.MasterLevelUp(lpObj, iAddExp, 0, "DoppelGanger");
		return 0;
	}

	g_Log.Add("[DoppelGanger] Experience : [%s][%s](%d) Experience: %I64u + %I64u", lpObj->AccountID, lpObj->Name, lpObj->Level,
			  lpObj->m_PlayerData->Experience, iAddExp);

	gObjSetExpPetItem(iUserIndex, iAddExp);

	if(lpObj->Level >= g_ConfigRead.data.common.UserMaxLevel)
	{
		if(g_ConfigRead.data.common.MaxLevelReachedText == true)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 45), lpObj->m_Index, 1);
		}

		return 0;
	}

	if(iAddExp < (lpObj->m_PlayerData->NextExp > lpObj->m_PlayerData->Experience ? lpObj->m_PlayerData->NextExp - lpObj->m_PlayerData->Experience : 0))
	{
		lpObj->m_PlayerData->Experience += iAddExp;
		return 0;
	}

	ui64Remaining = iAddExp - (lpObj->m_PlayerData->NextExp > lpObj->m_PlayerData->Experience ? lpObj->m_PlayerData->NextExp - lpObj->m_PlayerData->Experience : 0);
	lpObj->m_PlayerData->Experience = lpObj->m_PlayerData->NextExp;
	lpObj->Level++;

	// dump 1403AFA84..1403AFAE0: the level up hooks of gObjLevelUp
	g_MuQuest.StartLevelQuests(lpObj);
	g_AnniversaryEvent.AddProgress(iUserIndex, -1, ANNIVERSARY_OBJ_NONE, -1);
	g_AnniversaryEvent.AddProgress(iUserIndex, -1, ANNIVERSARY_OBJ_LEVEL, -1);
	g_LevelUpCompensation.LevelUp(iUserIndex);
	g_SeasonPassMng.MissionProgress(iUserIndex, SEASONPASS_MISSION_LEVEL_UP, 1);

	if(g_ResetCommand.IsLevelUpPointBlocked(lpObj->m_PlayerData->m_iResets) == false) // Common.ini [ResetCMD] BlockLevelUpPointAfterResetCount
	{
		lpObj->m_PlayerData->LevelUpPoint += g_ConfigRead.calc.LevelUpPoint[lpObj->Class];

		if(lpObj->m_PlayerData->PlusStatQuestClear != false)
		{
			lpObj->m_PlayerData->LevelUpPoint++;
			g_Log.Add("[%s][%s] LevelUp PlusStatQuest Clear AddStat %d", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->LevelUpPoint);
		}
	}

	g_CMuunSystem.CheckMuunItemPlayerLevelRange(lpObj);		// 140559070
	g_CMuunSystem.CheckMuunItemConditionLevelUp(lpObj);		// 140554940
	g_MuQuest.Event(iUserIndex, -1, MUQUEST_KIND_LEVEL, 0); // 14045C9C0

	lpObj->MaxLife += DCInfo.DefClass[lpObj->Class].LevelLife;
	lpObj->MaxMana += DCInfo.DefClass[lpObj->Class].LevelMana;
	lpObj->Life = lpObj->MaxLife;
	lpObj->Mana = lpObj->MaxMana;
	gObjNextExpCal(lpObj);
	gObjSetBP(iUserIndex);
	GSProtocol.GCLevelUpMsgSend(lpObj->m_Index, 1);

	if(lpObj->m_PlayerData->ChangeUP >= 2) // C1 41:23 for a 3rd class character
	{
		g_MasterLevelSkillTreeSystem.SendMLData(lpObj);
	}

	g_Log.Add("Level Up [%s][%s][%d]", lpObj->AccountID, lpObj->Name, lpObj->Level);
	return ui64Remaining;
}

void CDoppelGanger::SendResultToUser(LPOBJ lpObj, BYTE btResult)
{
	PMSG_DOPPELGANGER_MISSION_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x13, sizeof(pMsg));
	pMsg.btMissionResult = btResult;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	g_Log.Add("[DoppelGanger] Event fail (%d) [%s][%s]", btResult, lpObj->AccountID, lpObj->Name);
}

// ---------------------------------------------------------------- monsters

// S22 IGC.GameServer_R_dump.exe sub_1403AA9D0: ice-worker timeout and
// herd reset. Retire only owned ice workers, with no redundant pre-delete
// write through a possibly reused object index; original mission/rates remain.
void CDoppelGanger::ArrangeMonsterHerd(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL || lpParty->bActive == false)
	{
		return;
	}

	if(lpParty->btIceWorkerState == 0 && GetTickCount64() - lpParty->i64IceWorkerTick > 60000)
	{
		lpParty->bIceWorkerMission = false;
		this->SendPartyMsgLang(iRoom, iParty, 339);

		for(int i = 0; i < MAX_DOPPELGANGER_ICEWORKER; i++)
		{
			if(lpParty->iIceWorkerIndex[i] != -1)
			{
				this->DeleteRoomMonster(iRoom, iParty, lpParty->iIceWorkerIndex[i], 531);
				lpParty->iIceWorkerIndex[i] = -1;
			}
		}

		lpParty->btIceWorkerState = 1;
		this->SendIceWorkerInfo(iRoom, iParty, 1, 0);
		g_Log.Add("[DoppelGanger] Iceworker Disappear Mission Fail");
	}

	for(int h = 0; h < MAX_DOPPELGANGER_HERD; h++)
	{
		if(lpParty->Herd[h].IsActive() == FALSE)
		{
			lpParty->Herd[h].Stop();
			lpParty->Herd[h].SetPosIndex(0);
		}

		lpParty->Herd[h].ArrangeMonsterHerd();
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AB130: original3s waves and
// boss/ice-worker thresholds. An exhausted lane must not stop other lanes;
// advance the ice-worker stage only after its extra herd is available.
void CDoppelGanger::ProcMonsterHerd(int iRoom, ULONGLONG i64CurTime)
{
	ULONGLONG i64Elapsed = i64CurTime - this->m_Room[iRoom].i64StateTick;

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &this->m_Room[iRoom].Party[p];

		if(lpParty->bActive == false || lpParty->bMissionFail == true || i64CurTime - lpParty->i64HerdTick < 3000)
		{
			continue;
		}

		int iHerd = this->GetFreeHerdIndex(iRoom, p);

		if(iHerd == -1)
		{
			continue;
		}

		lpParty->Herd[iHerd].SetTotalInfo(iRoom, p, 0, TRUE);
		lpParty->Herd[iHerd].SetEndPosition(0);
		this->AddRandomHerdMonsters(iRoom, p, iHerd);

		if(lpParty->btKillerState == 3)
		{
			this->AddMonsterHerd(iRoom, p, iHerd, 530, FALSE);
		}

		if(lpParty->btAngerKillerState == 3)
		{
			this->AddMonsterHerd(iRoom, p, iHerd, 529, FALSE);
		}

		lpParty->i64HerdTick = i64CurTime;

		switch(lpParty->iHerdStage)
		{
		case 0:
		case 1:
			if(i64Elapsed >= ((lpParty->iHerdStage == 0) ? 60000ULL : 240000ULL))
			{
				lpParty->btKillerState = 1;
				this->AddMonsterHerd(iRoom, p, iHerd, 530, FALSE);
				lpParty->iHerdStage++;
			}
			break;
		case 2:
			if(i64Elapsed >= 360000)
			{
				lpParty->Herd[iHerd].Start();

				int iIceHerd = this->GetFreeHerdIndex(iRoom, p);

				if(iIceHerd == -1)
				{
					continue;
				}

				lpParty->iHerdStage++;

				int iPos = (GetLargeRand() % 15) + 3;

				lpParty->Herd[iIceHerd].SetTotalInfo(iRoom, p, iPos, FALSE);
				lpParty->Herd[iIceHerd].SetEndPosition(iPos);
				this->SetIceWorkerRegen(iRoom, p, iPos);

				for(int i = 0; i < 4; i++)
				{
					this->AddMonsterHerd(iRoom, p, iIceHerd, 531, TRUE);
				}

				iHerd = iIceHerd;
			}
			break;
		case 3:
			if(i64Elapsed >= 420000)
			{
				lpParty->btAngerKillerState = 1;
				this->AddMonsterHerd(iRoom, p, iHerd, 529, FALSE);
				lpParty->iHerdStage++;
			}
			break;
		}

		lpParty->Herd[iHerd].Start();
	}
}

// dump 1403AB380
int CDoppelGanger::GetFreeHerdIndex(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY * lpParty = this->GetParty(iRoom, iParty);

	if (lpParty == NULL)
	{
		return -1;
	}

	for (int h = 0; h < MAX_DOPPELGANGER_HERD; h++)
	{
		if (lpParty->Herd[h].GetMonsterSize() == 0)
		{
			return h;
		}
	}

	g_Log.Add("[DoppelGanger] Error Not Enought HerdIndex");
	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1403AB4D0: three spawns, room 0..6,
// party 0..3 and inclusive random range 0..15. Original leaves slot 15 unset;
// the SDK table includes its missing Crusader 981. Local signature keeps the
// used room/party/herd values; native's unused R9 argument is not reproduced.
void CDoppelGanger::AddRandomHerdMonsters(int iRoom, int iParty, int iHerd)
{
	if(iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM || iParty < 0 || iParty >= MAX_DOPPELGANGER_PARTY)
	{
		return;
	}

	for(int i = 0; i < 3; i++)
	{
		int iClass = g_DoppelGangerHerdClass[GetLargeRand() % _countof(g_DoppelGangerHerdClass)];
		BOOL bAttackFirst = this->m_DPEventInfo.IsAttackFirst(iClass);

		if((int)(1 + GetLargeRand() % 10000) <= this->m_DPEventInfo.GetAttackFirstRate())
		{
			bAttackFirst = TRUE;
		}

		if(iClass == 538)
		{
			iClass = 539;
		}

		this->AddMonsterHerd(iRoom, iParty, iHerd, iClass, bAttackFirst);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403ABAF0 with class helper1403B0960.
// Original stops at 19 despite the 20-entry helper; Crusader 981 must use its
// MonsterList attributes instead of the fallback value 1.
int CDoppelGanger::GetMonsterAttr(int iClass, int iType)
{
	for(int i = 0; i < MAX_DOPPELGANGER_MONSTER_ATTR; i++)
	{
		if(g_DoppelGangerAttrClass[i] != iClass)
		{
			continue;
		}

		LPMONSTER_ATTRIBUTE lpAttr = this->m_pDoppelGangerAttr[i];

		if(lpAttr == NULL)
		{
			return 1;
		}

		switch(iType)
		{
		case 0:
			return lpAttr->m_Level;
		case 1:
			return (int)lpAttr->m_Hp;
		case 2:
			return lpAttr->m_DamageMin;
		case 3:
			return lpAttr->m_DamageMax;
		case 4:
			return lpAttr->m_Defense;
		}

		return 1;
	}
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1403AB640 with registration1403AC200:
// preserve room multipliers, failurex2 and saved killer HP. Original registers
// the same killer in every free slot; reserve one so later killers can be tracked.
void CDoppelGanger::AddMonsterHerd(int iRoom, int iParty, int iHerd, int iClass, BOOL bAttackFirst)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);
	const DOPPELGANGER_ROOM_INFO* lpInfo = this->m_DPEventInfo.GetRoomInfo(iRoom);

	if(lpParty == NULL || lpInfo == NULL || iHerd < 0 || iHerd >= MAX_DOPPELGANGER_HERD ||
	   (IsDoppelGangerClass(g_DoppelGangerHerdClass, _countof(g_DoppelGangerHerdClass), iClass) == false &&
		IsDoppelGangerClass(g_DoppelGangerBossClass, _countof(g_DoppelGangerBossClass), iClass) == false))
	{
		return;
	}

	float fMul = (lpParty->bIceWorkerMission == false) ? 2.0f : 1.0f;
	int iLevel = (int)((float)this->GetMonsterAttr(iClass, 0) * lpInfo->fLevel);
	int iHp = (int)((float)this->GetMonsterAttr(iClass, 1) * lpInfo->fHp * fMul);
	int iAttMin = (int)((float)this->GetMonsterAttr(iClass, 2) * lpInfo->fDamage * fMul);
	int iAttMax = (int)((float)this->GetMonsterAttr(iClass, 3) * lpInfo->fDamage * fMul);
	int iDef = (int)((float)this->GetMonsterAttr(iClass, 4) * lpInfo->fDefense * fMul);

	if(iClass == 530 && lpParty->btKillerState == 3)
	{
		iHp = lpParty->iKillerHp;
	}
	else if(iClass == 529 && lpParty->btAngerKillerState == 3)
	{
		iHp = lpParty->iAngerKillerHp;
	}

	int iIndex = lpParty->Herd[iHerd].AddMonsterEX(iClass, bAttackFirst, iLevel, iHp, iAttMin, iAttMax, iDef);

	if(iIndex < 0)
	{
		g_Log.Add("Error AddMonsterEx Index is %d", iIndex);
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	switch(iClass)
	{
	case 530:
		for(int i = 0; i < MAX_DOPPELGANGER_KILLER; i++) // original1403AC200 fills every free entry; reserve one distinct slot
		{
			if(lpParty->iKillerIndex[i] == -1)
			{
				lpParty->iKillerIndex[i] = iIndex;
				break;
			}
		}

		lpParty->iKillerHp = iHp;
		lpParty->btKillerState = 2;
		g_Log.Add("[DoppelGanger] Killer monster Regen [%d][%d, %d] (%d)", lpObj->MapNumber, lpObj->X, lpObj->Y, iIndex);
		break;
	case 529:
		lpParty->iAngerKillerHp = iHp;
		lpParty->btAngerKillerState = 2;
		g_Log.Add("[DoppelGanger] AngerKiller monster Regen [%d][%d, %d] (%d)", lpObj->MapNumber, lpObj->X, lpObj->Y, iIndex);
		break;
	case 531:
		for(int i = 0; i < MAX_DOPPELGANGER_ICEWORKER; i++) // dump 1403ABC20
		{
			if(lpParty->iIceWorkerIndex[i] == -1)
			{
				lpParty->iIceWorkerIndex[i] = iIndex;
				break;
			}
		}

		g_Log.Add("[DoppelGanger] Iceworker monster Regen [%d][%d, %d] (%d)", lpObj->MapNumber, lpObj->X, lpObj->Y, iIndex);
		break;
	}
}

// dump 1403AEBD0
void CDoppelGanger::StopAllHerds(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY * lpParty = this->GetParty(iRoom, iParty);

	if (lpParty == NULL)
	{
		return;
	}

	for (int h = 0; h < MAX_DOPPELGANGER_HERD; h++)
	{
		lpParty->Herd[h].Stop();
		lpParty->Herd[h].SetPosIndex(0);
	}

	this->DelLarvaAll(iRoom, iParty);
}

// dump 1403AC630: the ice workers appear (message 337, BF:11)
void CDoppelGanger::SetIceWorkerRegen(int iRoom, int iParty, BYTE btPos)
{
	DOPPELGANGER_PARTY * lpParty = this->GetParty(iRoom, iParty);

	if (lpParty == NULL)
	{
		return;
	}

	this->SendPartyMsgLang(iRoom, iParty, 337);

	lpParty->i64IceWorkerTick = GetTickCount64();
	lpParty->btIceWorkerState = 0;
	this->SendIceWorkerInfo(iRoom, iParty, 0, btPos);
}

// S22 IGC.GameServer_R_dump.exe sub_1403ABCC0/sub_1403ABD70: all ice
// workers dead completes the mission once. Ignore a duplicate death after
// completion/expiry, so it cannot re-award points or undo the failure penalty.
void CDoppelGanger::DelIceWorkerIndex(int iRoom, int iParty, int iIndex)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL || lpParty->btIceWorkerState != 0)
	{
		return;
	}

	bool bFound = false;

	for(int i = 0; i < MAX_DOPPELGANGER_ICEWORKER; i++)
	{
		if(lpParty->iIceWorkerIndex[i] == iIndex)
		{
			lpParty->iIceWorkerIndex[i] = -1;
			bFound = true;
			break;
		}
	}

	if(bFound == false)
	{
		return;
	}

	for(int i = 0; i < MAX_DOPPELGANGER_ICEWORKER; i++)
	{
		if(lpParty->iIceWorkerIndex[i] != -1)
		{
			return;
		}
	}

	lpParty->btIceWorkerState = 1;
	lpParty->bIceWorkerMission = true;
	this->SendPartyMsgLang(iRoom, iParty, 338);
	this->SendIceWorkerInfo(iRoom, iParty, 1, 0);

	PMSG_DOPPELGANGER_NOTICE pMsg{};
	PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
	pMsg.btMsg = 0xFF;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		LPOBJ lpUser = this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]);

		if(lpUser != NULL)
		{
			IOCP.DataSend(lpParty->iUser[i], (LPBYTE)&pMsg, pMsg.h.size);
			g_EventMapPoint.AddUserPoint(lpUser, g_EventMapPoint.GetPoint(EVENTMAP_PNT_DG_ICEWALKERKILL), "Dopple][IceWalkerKill"); // dump 1403ABD70
		}
	}

	g_Log.Add("[DoppelGanger] Iceworker Die - Mission Clear");
}

// S22 IGC.GameServer_R_dump.exe sub_1403ACF40: portal count and leader
// position. A recycled leading-monster index is no longer this lane's leader;
// failure packets also require the current registration.
void CDoppelGanger::CheckDoppelgangerMonsterPos(LPOBJ lpObj)
{
	int iRoom = lpObj->m_iDoppelGangerRoom;
	int iParty = lpObj->m_iDoppelGangerParty;
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL || lpObj->m_bIsInMonsterHerd == false)
	{
		return;
	}

	int nPosNum = this->m_PosInfo.GetPosIndex(iParty, lpObj->X, lpObj->Y);
	int nLastPos = (lpObj->Class == 531) ? -1 : MAX_DOPPELGANGER_POS_INFO - 1;

	if(nPosNum == nLastPos)
	{
		lpObj->Live = FALSE;
		lpParty->iGoalCount++;

		g_Log.Add("[DoppelGanger] Monster MagicCircle in: %d, MonsterType(%d) [ROOM_INDEX]:%d, [PARTY_INDEX]:%d", lpParty->iGoalCount, lpObj->Class, iRoom, iParty);
		gObjAddBuffEffect(lpObj, BUFFTYPE_DOPPELGANGER_PORTAL, 0, 0, 0, 0, 10);
		this->SendGoalCount(iRoom, iParty);

		if(lpObj->Class == 530)
		{
			lpParty->iKillerHp = (int)lpObj->Life;
			lpParty->btKillerState = 3;
		}

		if(lpObj->Class == 529)
		{
			lpParty->iAngerKillerHp = (int)lpObj->Life;
			lpParty->btAngerKillerState = 3;
		}

		if(lpParty->iGoalCount >= MAX_DOPPELGANGER_MONSTER_IN_PORTAL)
		{
			lpParty->bMissionFail = true;
			lpParty->i64FailTick = GetTickCount64();
			this->StopAllHerds(iRoom, iParty);

			for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
			{
				if(ObjectMaxRange(lpParty->iUser[i]) == true)
				{
					LPOBJ lpUser = this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]);
					if(lpUser != NULL)
					{
						this->SendResultToUser(lpUser, DOPPELGANGER_RESULT_FAIL);
					}
				}
			}
		}

		return;
	}

	MonsterHerd* lpMH = lpObj->m_lpMonsterHerd;

	if(lpMH == NULL)
	{
		return;
	}

	if(nPosNum > lpMH->GetPosIndex())
	{
		lpMH->SetPosIndex((lpMH->IsMove() == TRUE) ? nPosNum : lpMH->GetEndPosIndex());
	}

	if(lpObj->Class != 531)
	{
		int iFirst = lpParty->iFirstMonsterIndex;

		bool bReplace = ObjectMaxRange(iFirst) == FALSE;
		if(bReplace == false)
		{
			LPOBJ lpFirst = &gObj[iFirst];
			bReplace = lpFirst->Live != TRUE || lpFirst->m_iDoppelGangerRoom != iRoom || lpFirst->m_iDoppelGangerParty != iParty;
		}
		if(bReplace || nPosNum > lpParty->btFirstMonsterPos)
		{
			lpParty->iFirstMonsterIndex = lpObj->m_Index;
			lpParty->btFirstMonsterPos = nPosNum;
		}
	}
}

// gObjLifeCheck (dump 704940): the ice workers and the killers of a room
void CDoppelGanger::MonsterDie(LPOBJ lpObj)
{
	int iRoom = lpObj->m_iDoppelGangerRoom;
	int iParty = lpObj->m_iDoppelGangerParty;
	DOPPELGANGER_PARTY * lpParty = this->GetParty(iRoom, iParty);

	if (lpParty == NULL)
	{
		return;
	}

	if (lpObj->Class == 531)
	{
		g_Log.Add("[DoppelGanger] Iceworker Die");
		this->DelIceWorkerIndex(iRoom, iParty, lpObj->m_Index);
	}

	if (lpObj->Class == 530 || lpObj->Class == 529)
	{
		g_Log.Add((lpObj->Class == 530) ? "[DoppelGanger] Killer Monster Die MiddleTreasureBox Create" : "[DoppelGanger] AngerKiller Monster Die MiddleTreasureBox Create");

		if (lpObj->Class == 530)
		{
			lpParty->btKillerState = 4;

			for (int i = 0; i < MAX_DOPPELGANGER_KILLER; i++)	// dump 1403AEE50
			{
				if (lpParty->iKillerIndex[i] == lpObj->m_Index)
				{
					lpParty->bMiddleBossKill[i] = true;
					break;
				}
			}
		}
		else
		{
			lpParty->btAngerKillerState = 4;
		}

		this->AddMiddleTreasureBoxAll(iRoom, iParty, lpObj->X, lpObj->Y);
	}
}

// dump 1403AD910 (gObjMonsterStateProc): kills of the lane monsters for the winner tie
void CDoppelGanger::AddKillCount(LPOBJ lpObj)
{
	DOPPELGANGER_PARTY * lpParty = this->GetParty(lpObj->m_iDoppelGangerRoom, lpObj->m_iDoppelGangerParty);

	if (lpParty != NULL)
	{
		lpParty->iKillCount++;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403B00A0: death/effect then a
// delayed500ms skill239 hit on the first nearby user. Validate roster/map;
// gObjStateAttackProc supplies the narrow already-dead-caster correction.
void CDoppelGanger::SelfExplosion(int aIndex, CMagicInf* lpMagic, int aTargetIndex)
{
	if(ObjectMaxRange(aIndex) == FALSE || lpMagic == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->X < 0 || lpObj->X > 255 || lpObj->Y < 0 || lpObj->Y > 255)
	{
		return;
	}

	int iMinX = max(lpObj->X - 2, 0);
	int iMaxX = lpObj->X + 2;
	int iMinY = max(lpObj->Y - 2, 0);
	int iMaxY = lpObj->Y + 2;

	lpObj->Life = 0.0;
	gObjLifeCheck(lpObj, lpObj, 0, 1, 0, 0, 0, 0, 0);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	if(lpObj->m_iDoppelGangerRoom < 0 || lpObj->m_iDoppelGangerRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return;
	}

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &this->m_Room[lpObj->m_iDoppelGangerRoom].Party[p];

		for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
		{
			int iUser = lpParty->iUser[i];

			LPOBJ lpUser = this->GetPartyUser(lpObj->m_iDoppelGangerRoom, p, iUser);

			if(lpUser != NULL && lpUser->MapNumber == lpObj->MapNumber && lpUser->Live != FALSE && lpUser->X >= iMinX && lpUser->X <= iMaxX && lpUser->Y >= iMinY && lpUser->Y <= iMaxY)
			{
				gObjAddAttackProcMsgSendDelay(lpObj, 50, iUser, 500, lpMagic->m_Skill, 0);
				return;
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403B0280: nearby2-tile attack
// and knockback. Keep its area/policy, applying it only to current room users
// on the caster's map; one validated target binding.
void CDoppelGanger::AngerKillerAttack(LPOBJ lpObj)
{
	if(lpObj == NULL || lpObj->X < 0 || lpObj->X > 255 || lpObj->Y < 0 || lpObj->Y > 255 ||
	   lpObj->m_iDoppelGangerRoom < 0 || lpObj->m_iDoppelGangerRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return;
	}

	int iMinX = max(lpObj->X - 2, 0);
	int iMaxX = min(lpObj->X + 2, 255);
	int iMinY = max(lpObj->Y - 2, 0);
	int iMaxY = min(lpObj->Y + 2, 255);

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		DOPPELGANGER_PARTY* lpParty = &this->m_Room[lpObj->m_iDoppelGangerRoom].Party[p];

		for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
		{
			int iUser = lpParty->iUser[i];

			LPOBJ lpUser = this->GetPartyUser(lpObj->m_iDoppelGangerRoom, p, iUser);

			if(lpUser != NULL && lpUser->MapNumber == lpObj->MapNumber && lpUser->Live != FALSE && lpUser->X >= iMinX && lpUser->X <= iMaxX && lpUser->Y >= iMinY && lpUser->Y <= iMaxY)
			{
				gObjAttack(lpObj, lpUser, 0, 0, 0, 0, 0, 0, 0);
				gObjBackSpring(lpUser, lpObj);
			}
		}
	}
}

// dump 1403AC880 (TimerProcQueue): walking of the monsters of the event maps
// S22 IGC.GameServer_R_dump.exe sub_1403AC880: event monster stepping, seven immobilizing buffs and QWORD clocks/duration.
// Blocked-terrain correction is player-only in1403ACAA5; this monster-only loop must not discard a valid path on that branch.
void CDoppelGanger::MoveDoppelgangerMonsterProc()
{
	for (int i = 0; i < g_ConfigRead.server.GetObjectMaxMonster(); i++)
	{
		LPOBJ lpObj = &gObj[i];

		if (lpObj->Connected != PLAYER_PLAYING || lpObj->m_State != 2 || lpObj->Type != OBJ_MONSTER || DG_MAP_RANGE(lpObj->MapNumber) == FALSE)
		{
			continue;
		}

		if (lpObj->PathCount != 0 && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) &&
			!gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZE_2) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EARTH_BINDS) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) &&
			!gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BONDAGE) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN_280))
		{
			int DelayTime = (lpObj->DelayLevel != 0) ? 300 : 0;

			if (lpObj->m_bIsInMonsterHerd == true)
			{
				lpObj->m_MoveSpeed = 250;
			}

			ULONGLONG qwMoveTime = (ULONGLONG)(lpObj->m_MoveSpeed + DelayTime);

			if ((lpObj->PathDir[lpObj->PathCur] & 1) == 0)
			{
				qwMoveTime = (ULONGLONG)((double)qwMoveTime * 1.3);
			}

			if ((GetTickCount64() - lpObj->PathTime) > qwMoveTime && lpObj->PathCur < 14)
			{
				if (lpObj->PathCur == 1)
				{
					lpObj->PathTime = GetTickCount64();
				}

				int nextX = lpObj->PathX[lpObj->PathCur];
				int nextY = lpObj->PathY[lpObj->PathCur];
				BYTE attr = MapC[lpObj->MapNumber].GetAttr(nextX, nextY);

				if (lpObj->Type == OBJ_USER && (attr & 0x0C) != 0)
				{
					for (int n = 0; n < 15; n++)
					{
						lpObj->PathX[n] = 0;
						lpObj->PathY[n] = 0;
						lpObj->PathOri[n] = 0;
					}

					lpObj->PathCount = 0;
					lpObj->PathCur = 0;
					lpObj->PathTime = GetTickCount64();
					lpObj->PathStartEnd = 0;
				}
				else
				{
					lpObj->X = lpObj->PathX[lpObj->PathCur];
					lpObj->Y = lpObj->PathY[lpObj->PathCur];
					lpObj->Dir = lpObj->PathDir[lpObj->PathCur];
					lpObj->PathTime = GetTickCount64();
					lpObj->PathCur++;

					if (lpObj->PathCur >= lpObj->PathCount)
					{
						lpObj->PathCur = 0;
						lpObj->PathCount = 0;
						lpObj->PathStartEnd = 0;
					}
				}
			}
		}

		CreateFrustrum(lpObj->X, lpObj->Y, i);
	}
}

// ---------------------------------------------------------------- chests and larvas

// dump 1403AD4E0 (NPC Lugard 540): the time to the next event
void CDoppelGanger::PlatformLugardAct(LPOBJ lpNpc, LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	g_PersonalStore.CloseStore(lpObj->m_Index);
	g_Log.Add("CDoppelGangerRenewal::PlatformLugardAct %s", lpObj->Name);

	if (lpObj->m_PK_Level >= 4)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,336), lpObj->m_Index, 1);
		return;
	}

	PMSG_DOPPELGANGER_LUGARD_TALK pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetBE((LPBYTE)&pMsg, S2C_NPC_TALK, sizeof(pMsg));
	pMsg.btResult = 0x23;
	this->GetNextEventTime(&pMsg.btHour, &pMsg.btMinute);

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1403B09A0: next scheduled start,
// with entry cutoff at ready+2min30s. Original fallback uses tomorrow's READY
// instead of START and cannot wrap ready+2 through midnight. Compare each
// configured START with that same cutoff, preserving minute output units.
void CDoppelGanger::GetNextEventTime(BYTE* lpHour, BYTE* lpMinute)
{
	SYSTEMTIME st{};
	GetLocalTime(&st);
	*lpHour = 0;
	*lpMinute = 0;
	int iNowSeconds = (st.wHour * 60 + st.wMinute) * 60 + st.wSecond;
	int iBestMinutes = 24 * 60;
	for(int i = 0; i < MAX_DOPPELGANGER_SCHEDULE; i++)
	{
		DOPPELGANGER_SCHEDULE* lpTime = &this->m_DPEventInfo.m_Schedule[i];
		if(lpTime->bUsed == false)
		{
			break;
		}
		int iStartSeconds = (lpTime->iStartHour * 60 + lpTime->iStartMin) * 60;
		int iReadySeconds = (lpTime->iReadyHour * 60 + lpTime->iReadyMin) * 60;
		if(iReadySeconds > iStartSeconds)
		{
			iReadySeconds -= 24 * 60 * 60;
		}
		if(iNowSeconds > iReadySeconds + 150)
		{
			iStartSeconds += 24 * 60 * 60;
		}
		int iMinutes = iStartSeconds / 60 - (st.wHour * 60 + st.wMinute);
		if(iMinutes >= 0 && iMinutes < iBestMinutes)
		{
			iBestMinutes = iMinutes;
		}
	}
	if(iBestMinutes < 24 * 60)
	{
		*lpHour = iBestMinutes / 60;
		*lpMinute = iBestMinutes % 60;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403ADD70: original chest RNG,
// rates, bag count and atomic open flag. Require the NPC's registered lane
// and actual map before the flag or reward can be consumed by another party.
void CDoppelGanger::MiddleTreasureAct(LPOBJ lpNpc, LPOBJ lpObj)
{
	if(lpNpc == NULL || lpObj == NULL || IsDoppelGangerUser(lpObj->m_Index) == false || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}

	if(lpNpc->m_State == 0 || abs(lpNpc->X - lpObj->X) > 3 || abs(lpNpc->Y - lpObj->Y) > 3)
	{
		return;
	}

	int iRoom = lpNpc->m_iDoppelGangerRoom;
	int iParty = lpNpc->m_iDoppelGangerParty;
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);
	const DOPPELGANGER_ROOM_INFO* lpInfo = this->m_DPEventInfo.GetRoomInfo(iRoom);

	if(lpParty == NULL || lpParty->bActive == false || lpInfo == NULL || this->GetPartyUser(iRoom, lpNpc->m_iDoppelGangerParty, lpObj->m_Index) != lpObj)
	{
		return;
	}

	EnterCriticalSection(&lpParty->critBox);

	if(lpParty->bMiddleBoxOpen == true)
	{
		LeaveCriticalSection(&lpParty->critBox);
		g_Log.Add("[DoppelGanger] MiddleTreasureBox Open Fail! already another box open[%d][%d, %d][%s][%s]", lpNpc->MapNumber, lpNpc->X, lpNpc->Y, lpObj->AccountID, lpObj->Name);
		return;
	}

	lpParty->bMiddleBoxOpen = true;
	LeaveCriticalSection(&lpParty->critBox);

	lpNpc->Life = 0.0;
	gObjLifeCheck(lpNpc, lpObj, 0, 1, 0, 0, 0, 0, 0);

	for(int i = 0; i < MAX_DOPPELGANGER_TREASURE_BOX; i++)
	{
		if(lpParty->iMiddleBoxIndex[i] != -1 && lpParty->iMiddleBoxIndex[i] != lpNpc->m_Index)
		{
			this->DeleteRoomMonster(iRoom, iParty, lpParty->iMiddleBoxIndex[i], 541);
			lpParty->iMiddleBoxIndex[i] = -1;
		}
	}

	g_Log.Add("[DoppelGanger] MiddleTreasureBox Open [%d][%d, %d][%s][%s]", lpNpc->MapNumber, lpNpc->X, lpNpc->Y, lpObj->AccountID, lpObj->Name);

	if((int)(1 + GetLargeRand() % 10000) <= lpInfo->iInterimSuccessRate)
	{
		g_Log.Add("[DoppelGanger] MiddleTreasureBox ItemDrop [%d][%d, %d]", lpNpc->MapNumber, lpNpc->X, lpNpc->Y);

		const DOPPELGANGER_CHEST* lpChest = &lpInfo->Interim[this->m_DPEventInfo.GetInterimChest(iRoom)];

		for(int i = 0; i < lpChest->iUseCount; i++)
		{
			g_BagManager.SearchAndUseBag(lpObj->m_Index, BAG_EVENT, lpChest->iBagID, lpObj->m_Index);
		}

		return;
	}

	int iLevel = (int)((float)this->GetMonsterAttr(532, 0) * lpInfo->fLevel);
	int iHp = (int)((float)this->GetMonsterAttr(532, 1) * lpInfo->fHp);
	int iAttMin = (int)((float)this->GetMonsterAttr(532, 2) * lpInfo->fDamage);
	int iAttMax = (int)((float)this->GetMonsterAttr(532, 3) * lpInfo->fDamage);
	int iDef = (int)((float)this->GetMonsterAttr(532, 4) * lpInfo->fDefense);

	for(int n = 0; n < 5; n++)
	{
		BYTE btX = (BYTE)lpNpc->X;
		BYTE btY = (BYTE)lpNpc->Y;

		// dump 1403AE650: 50 steps of a random walk from the box (each step 0..2 tiles, added to the previous one) until a tile of
		// attribute 0 or 2; when none is found the caller 1403AE08D keeps the box position
		BYTE btTryX = btX;
		BYTE btTryY = btY;

		for(int i = 0; i < 50; i++)
		{
			btTryX += ((rand() % 2 == 0) ? -1 : 1) * (rand() % 3);
			btTryY += ((rand() % 2 == 0) ? -1 : 1) * (rand() % 3);
			BYTE btAttr = MapC[lpNpc->MapNumber].GetAttr(btTryX, btTryY);

			if(btAttr == 0 || btAttr == 2)
			{
				btX = btTryX;
				btY = btTryY;
				break;
			}
		}

		int iLarva = this->AddMonsterLarva(iRoom, iParty, btX, btY, iLevel, iHp, iAttMin, iAttMax, iDef);

		if(iLarva != -1)
		{
			for(int i = 0; i < MAX_DOPPELGANGER_LARVA; i++) // dump 1403AA2B0
			{
				if(lpParty->iLarvaIndex[i] == -1)
				{
					lpParty->iLarvaIndex[i] = iLarva;
					break;
				}
			}
		}

		g_Log.Add("[DoppelGanger] Create Larva (%d)[%d][%d, %d]", iLarva, DOPPELGANGER_FIRST_MAP + iRoom, btX, btY);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AE4C0: original chest RNG,
// rates, bag count and atomic open flag. Require the NPC's registered lane
// and actual map before the flag or reward can be consumed by another party.
void CDoppelGanger::LastTreasureAct(LPOBJ lpNpc, LPOBJ lpObj)
{
	if(lpNpc == NULL || lpObj == NULL || IsDoppelGangerUser(lpObj->m_Index) == false || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}

	if(lpNpc->m_State == 0 || abs(lpNpc->X - lpObj->X) > 3 || abs(lpNpc->Y - lpObj->Y) > 3)
	{
		return;
	}

	int iRoom = lpNpc->m_iDoppelGangerRoom;
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, lpNpc->m_iDoppelGangerParty);
	const DOPPELGANGER_ROOM_INFO* lpInfo = this->m_DPEventInfo.GetRoomInfo(iRoom);

	if(lpParty == NULL || lpParty->bActive == false || lpInfo == NULL || this->GetPartyUser(iRoom, lpNpc->m_iDoppelGangerParty, lpObj->m_Index) != lpObj)
	{
		return;
	}

	EnterCriticalSection(&lpParty->critBox);

	if(lpParty->bLastBoxOpen == true)
	{
		LeaveCriticalSection(&lpParty->critBox);
		g_Log.Add("[DoppelGanger][%d][%d] OpenLastTreasureBox == FALSE", lpNpc->m_Index, lpNpc->MapNumber);
		return;
	}

	lpParty->bLastBoxOpen = true;
	LeaveCriticalSection(&lpParty->critBox);

	lpNpc->Life = 0.0;
	gObjLifeCheck(lpNpc, lpObj, 0, 1, 0, 0, 0, 0, 0);

	g_Log.Add("[DoppelGanger] LastTreasureBox Open [%d][%d, %d][%s][%s]", lpNpc->MapNumber, lpNpc->X, lpNpc->Y, lpObj->AccountID, lpObj->Name);

	const DOPPELGANGER_CHEST* lpChest = &lpInfo->Final[this->m_DPEventInfo.GetFinalChest(iRoom)];

	for(int i = 0; i < lpChest->iUseCount; i++)
	{
		g_BagManager.SearchAndUseBag(lpObj->m_Index, BAG_EVENT, lpChest->iBagID, lpObj->m_Index);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AEEB0: three middle chests
// around the dead killer. Local owned-object deletion replaces only this
// lane's preceding set; preserve positions, RNG and sixty-second lifetime.
BOOL CDoppelGanger::AddMiddleTreasureBoxAll(int iRoom, int iParty, BYTE btX, BYTE btY)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return FALSE;
	}

	EnterCriticalSection(&lpParty->critBox);
	lpParty->bMiddleBoxOpen = true;
	LeaveCriticalSection(&lpParty->critBox);

	int iMap = DOPPELGANGER_FIRST_MAP + iRoom;
	int iOffset = 0;

	for(int n = 0; n < MAX_DOPPELGANGER_TREASURE_BOX; n++)
	{
		BYTE btBoxX = btX;
		BYTE btBoxY = btY;

		if(n > 0)
		{
			bool bFound = false;

			for(; iOffset < 8; iOffset++)
			{
				BYTE btTryX = btX + g_DoppelGangerBoxOffsetX[iOffset];
				BYTE btTryY = btY + g_DoppelGangerBoxOffsetY[iOffset];
				BYTE btAttr = MapC[iMap].GetAttr(btTryX, btTryY);

				if(btAttr == 0 || btAttr == 2)
				{
					btBoxX = btTryX;
					btBoxY = btTryY;
					bFound = true;
					iOffset++;
					break;
				}
			}

			if(bFound == false)
			{
				g_Log.Add("MiddleTreasureBox RandLocation Error [%d, %d]", btX, btY);
			}
		}

		if(lpParty->iMiddleBoxIndex[n] != -1)
		{
			this->DeleteRoomMonster(iRoom, iParty, lpParty->iMiddleBoxIndex[n], 541);
			lpParty->iMiddleBoxIndex[n] = -1;
		}

		lpParty->iMiddleBoxIndex[n] = this->AddMiddleTreasureBox(iRoom, iParty, btBoxX, btBoxY);
	}

	lpParty->bMiddleBoxRegen = true;
	lpParty->i64MiddleBoxTick = GetTickCount64();

	EnterCriticalSection(&lpParty->critBox);
	lpParty->bMiddleBoxOpen = false;
	LeaveCriticalSection(&lpParty->critBox);

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1403AF140/sub_1403AD960: original spawn data.
// SDK gObjSetMonster resets room/party; restore these owner links AFTER that
// initialization so monsters/chests retain their event AI and reward routing.
static int AddDoppelGangerBox(int iRoom, int iParty, int iClass, BYTE btX, BYTE btY, const char* szName)
{
	int iMap = DOPPELGANGER_FIRST_MAP + iRoom;
	int iIndex = gObjAddMonster(iMap);

	if(iIndex < 0)
	{
		g_Log.Add("[DoppelGanger] Create %s Fail [%d][%d, %d] (%d)", szName, iMap, btX, btY, iIndex);
		return -1;
	}

	LPOBJ lpObj = &gObj[iIndex];

	lpObj->m_PosNum = -1;
	lpObj->X = btX;
	lpObj->Y = btY;
	lpObj->MTX = btX;
	lpObj->MTY = btY;
	lpObj->TX = btX;
	lpObj->TY = btY;
	lpObj->StartX = btX;
	lpObj->StartY = btY;
	lpObj->MapNumber = iMap;

	if(gMAttr.GetAttr(iClass) == NULL)
	{
		gObjDel(iIndex);
		return -1;
	}

	gObjSetMonster(iIndex, iClass);
	lpObj->m_iDoppelGangerRoom = iRoom;
	lpObj->m_iDoppelGangerParty = iParty;

	lpObj->m_State = 1;
	lpObj->Life = 100.0;
	lpObj->MaxLife = 100.0;
	lpObj->m_Defense = 100;
	lpObj->m_AttackDamageMin = 100;
	lpObj->m_AttackDamageMax = 100;
	lpObj->MaxRegenTime = 1000;
	lpObj->Dir = 1;

	g_Log.Add("[DoppelGanger] Create %s Success [%d][%d, %d] (%d)", szName, iMap, btX, btY, iIndex);
	return iIndex;
}

// dump 1403AF140 (monster 541)
int CDoppelGanger::AddMiddleTreasureBox(int iRoom, int iParty, BYTE btX, BYTE btY)
{
	return AddDoppelGangerBox(iRoom, iParty, 541, btX, btY, "MiddleTreasureBox");
}

// dump 1403AD960 (monster 542 at 128, 128)
BOOL CDoppelGanger::AddLastTreasureBox(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY * lpParty = this->GetParty(iRoom, iParty);

	if (lpParty == NULL)
	{
		return FALSE;
	}

	lpParty->iLastBoxIndex = AddDoppelGangerBox(iRoom, iParty, 542, 128, 128, "LastTreasureBox");

	if (lpParty->iLastBoxIndex == -1)
	{
		return FALSE;
	}

	EnterCriticalSection(&lpParty->critBox);
	lpParty->bLastBoxOpen = false;
	LeaveCriticalSection(&lpParty->critBox);

	return TRUE;
}

// dump 1403AE7F0 (monster 532)
int CDoppelGanger::AddMonsterLarva(int iRoom, int iParty, BYTE btX, BYTE btY, int nLevel, int nHp, int nAttMin, int nAttMax, int nDef)
{
	int iMap = DOPPELGANGER_FIRST_MAP + iRoom;
	int iIndex = gObjAddMonster(iMap);

	if (iIndex < 0)
	{
		g_Log.Add("[DoppelGanger] Create Larva Fail [%d][%d, %d] (%d)", iMap, btX, btY, iIndex);
		return -1;
	}

	LPOBJ lpObj = &gObj[iIndex];

	lpObj->m_PosNum = -1;
	lpObj->X = btX;
	lpObj->Y = btY;
	lpObj->MTX = btX;
	lpObj->MTY = btY;
	lpObj->TX = btX;
	lpObj->TY = btY;
	lpObj->StartX = btX;
	lpObj->StartY = btY;
	lpObj->MapNumber = iMap;

	if (gMAttr.GetAttr(532) == NULL)
	{
		gObjDel(iIndex);
		return -1;
	}

	gObjSetMonster(iIndex, 532);

	lpObj->Level = nLevel;
	lpObj->m_AttackDamageMin = nAttMin;
	lpObj->m_AttackDamageMax = nAttMax;
	lpObj->Life = nHp;
	lpObj->MaxLife = nHp;
	lpObj->m_Defense = nDef;
	lpObj->m_MagicDefense = nDef;
	lpObj->m_iDoppelGangerRoom = iRoom;
	lpObj->m_iDoppelGangerParty = iParty;
	lpObj->MaxRegenTime = 1000;
	lpObj->Dir = rand() % 8;

	return iIndex;
}

// S22 IGC.GameServer_R_dump.exe sub_1403AA350: retire all stored larvae.
// Preserve index clearing while deleting only this lane's class532 objects.
void CDoppelGanger::DelLarvaAll(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	for(int i = 0; i < MAX_DOPPELGANGER_LARVA; i++)
	{
		if(lpParty->iLarvaIndex[i] != -1)
		{
			this->DeleteRoomMonster(iRoom, iParty, lpParty->iLarvaIndex[i], 532);
			lpParty->iLarvaIndex[i] = -1;
		}
	}
}

// Local SDK death-state integration of S22 chest paths sub_1403ADD70/
// sub_1403AE4C0 and room cleanup1403A9F50. An older opened chest may finish
// dying after a new set spawned: do not cancel that newer set's timeout.
void CDoppelGanger::DelTreasureBox(int nIndex, int nMonsterClass)
{
	if(ObjectMaxRange(nIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpNpc = &gObj[nIndex];

	DOPPELGANGER_PARTY* lpParty = this->GetParty(lpNpc->m_iDoppelGangerRoom, lpNpc->m_iDoppelGangerParty);

	bool bCurrentMiddle = false;

	if(lpParty != NULL)
	{
		for(int i = 0; i < MAX_DOPPELGANGER_TREASURE_BOX; i++)
		{
			if(lpParty->iMiddleBoxIndex[i] == nIndex)
			{
				lpParty->iMiddleBoxIndex[i] = -1;
				bCurrentMiddle = true;
			}
		}

		if(nMonsterClass == 541 && bCurrentMiddle)
		{
			lpParty->bMiddleBoxRegen = false;
		}

		if(lpParty->iLastBoxIndex == nIndex)
		{
			lpParty->iLastBoxIndex = -1;
		}
	}

	g_Log.Add("[DoppelGanger] Delete TreasureBox Success [%d][%d][%d]", lpNpc->MapNumber, nIndex, nMonsterClass);
	this->DeleteRoomMonster(lpNpc->m_iDoppelGangerRoom, lpNpc->m_iDoppelGangerParty, nIndex, nMonsterClass);
}

// ---------------------------------------------------------------- packets

// S22 IGC.GameServer_R_dump.exe sub_1403AA130: original event
// frame and values. Local integration filters recipients by current room/lane
// ownership; packed lengths/headers and existing notification order are kept.
void CDoppelGanger::SendState(int iRoom, BYTE btState)
{
	if(iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return;
	}

	PMSG_DOPPELGANGER_STATE pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x10, sizeof(pMsg));
	pMsg.btState = btState;

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
		{
			if(this->GetPartyUser(iRoom, p, this->m_Room[iRoom].Party[p].iUser[i]) != NULL)
			{
				IOCP.DataSend(this->m_Room[iRoom].Party[p].iUser[i], (LPBYTE)&pMsg, pMsg.h.size);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AEA70: original event
// frame and values. Local integration filters recipients by current room/lane
// ownership; packed lengths/headers and existing notification order are kept.
void CDoppelGanger::SendNotice(int iRoom, BYTE btMsg)
{
	if(iRoom < 0 || iRoom >= MAX_DOPPELGANGER_ROOM)
	{
		return;
	}

	PMSG_DOPPELGANGER_NOTICE pMsg{};
	PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
	pMsg.btMsg = btMsg;

	for(int p = 0; p < MAX_DOPPELGANGER_PARTY; p++)
	{
		for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
		{
			if(this->GetPartyUser(iRoom, p, this->m_Room[iRoom].Party[p].iUser[i]) != NULL)
			{
				IOCP.DataSend(this->m_Room[iRoom].Party[p].iUser[i], (LPBYTE)&pMsg, pMsg.h.size);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AC2A0: original event
// frame and values. Local integration filters recipients by current room/lane
// ownership; packed lengths/headers and existing notification order are kept.
void CDoppelGanger::SendPartyMsgLang(int iRoom, int iParty, int iTextID, ...)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	NOTICE_LANG Notice;

	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(&Notice, 0, iTextID, pArguments);
	va_end(pArguments);

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]) != NULL)
		{
			GSProtocol.GCServerMsgStringSend((char*)TNotice::GetNoticeLangText(&Notice, lpParty->iUser[i]), lpParty->iUser[i], 0);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AA3E0: original event
// frame and values. Local integration filters recipients by current room/lane
// ownership; packed lengths/headers and existing notification order are kept.
void CDoppelGanger::SendMonsterPos(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL || lpParty->bActive == false)
	{
		return;
	}

	PMSG_DOPPELGANGER_MONSTER_POS pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x0F, sizeof(pMsg));
	pMsg.btPos = lpParty->btFirstMonsterPos;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]) != NULL)
		{
			IOCP.DataSend(lpParty->iUser[i], (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AA590: original event
// frame and values. Local integration filters recipients by current room/lane
// ownership; packed lengths/headers and existing notification order are kept.
void CDoppelGanger::SendUserPos(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL || lpParty->bActive == false)
	{
		return;
	}

	BYTE btBuf[sizeof(PMSG_DOPPELGANGER_USER_POS) + sizeof(DOPPELGANGER_USER_POS) * MAX_DOPPELGANGER_USER_INFO];
	PMSG_DOPPELGANGER_USER_POS* lpMsg = (PMSG_DOPPELGANGER_USER_POS*)btBuf;
	DOPPELGANGER_USER_POS* lpPos = (DOPPELGANGER_USER_POS*)&btBuf[sizeof(PMSG_DOPPELGANGER_USER_POS)];
	int iTotal = (this->GetState(iRoom) == DOPPELGANGER_STATE_TEAM_BATTLE) ? 180 : 600;
	int iElapsed = (int)((GetTickCount64() - this->m_Room[iRoom].i64StateTick) / 1000);

	memset(btBuf, 0, sizeof(btBuf));
	lpMsg->wLeftTime = max(iTotal - iElapsed, 0);
	lpMsg->btCount = 0;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		int aIndex = lpParty->iUser[i];

		LPOBJ lpUser = this->GetPartyUser(iRoom, iParty, aIndex);

		if(lpUser == NULL)
		{
			continue;
		}

		lpPos[lpMsg->btCount].wIndex = aIndex;
		lpPos[lpMsg->btCount].btMapNumber = DOPPELGANGER_FIRST_MAP + iRoom;
		lpPos[lpMsg->btCount].btPosIndex = this->m_PosInfo.GetPosIndex(iParty, lpUser->X, lpUser->Y);
		lpMsg->btCount++;
	}

	int iSize = sizeof(PMSG_DOPPELGANGER_USER_POS) + sizeof(DOPPELGANGER_USER_POS) * lpMsg->btCount;
	PHeadSubSetB(btBuf, 0xBF, 0x12, iSize);

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]) != NULL)
		{
			IOCP.DataSend(lpParty->iUser[i], btBuf, iSize);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AD230: original event
// frame and values. Local integration filters recipients by current room/lane
// ownership; packed lengths/headers and existing notification order are kept.
void CDoppelGanger::SendGoalCount(int iRoom, int iParty)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	PMSG_DOPPELGANGER_GOAL_COUNT pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x14, sizeof(pMsg));
	pMsg.btMaxGoalCount = MAX_DOPPELGANGER_MONSTER_IN_PORTAL;
	pMsg.btCurGoalCount = lpParty->iGoalCount;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		int aIndex = lpParty->iUser[i];

		LPOBJ lpUser = this->GetPartyUser(iRoom, iParty, aIndex);

		if(lpUser != NULL && lpUser->MapNumber == DOPPELGANGER_FIRST_MAP + iRoom)
		{
			IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AC630 (BF:11 slice): original event
// frame and values. Local integration filters recipients by current room/lane
// ownership; packed lengths/headers and existing notification order are kept.
void CDoppelGanger::SendIceWorkerInfo(int iRoom, int iParty, BYTE btState, BYTE btPos)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	PMSG_DOPPELGANGER_ICEWORKER_INFO pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x11, sizeof(pMsg));
	pMsg.btIceWorkerState = btState;
	pMsg.btIceWorkerPos = btPos;

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]) != NULL)
		{
			IOCP.DataSend(lpParty->iUser[i], (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403AED10/sub_1403AEC70: original event
// frame and values. Local integration filters recipients by current room/lane
// ownership; packed lengths/headers and existing notification order are kept.
void CDoppelGanger::SendWaitingZone(int iRoom, int iParty, BYTE btMapSetType)
{
	DOPPELGANGER_PARTY* lpParty = this->GetParty(iRoom, iParty);

	if(lpParty == NULL)
	{
		return;
	}

	PMSG_DOPPELGANGER_MAP_ATTR pMsg{};
	PHeadSetB((LPBYTE)&pMsg, 0x46, sizeof(pMsg));
	pMsg.btType = 0;
	pMsg.btMapAttr = 4;
	pMsg.btMapSetType = btMapSetType;
	pMsg.btCount = 1;
	this->m_PosInfo.GetWaitingZone(iParty, &pMsg.btX1, &pMsg.btY1, &pMsg.btX2, &pMsg.btY2);

	for(int i = 0; i < MAX_DOPPELGANGER_USER_INFO; i++)
	{
		if(this->GetPartyUser(iRoom, iParty, lpParty->iUser[i]) != NULL)
		{
			IOCP.DataSend(lpParty->iUser[i], (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}
