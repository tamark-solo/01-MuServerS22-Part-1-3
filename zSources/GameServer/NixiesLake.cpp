#include "stdafx.h"
#include "winutil.h"
#include "NixiesLake.h"
#include "GameMain.h"
#include "LargeRand.h"
#include "TMonsterSkillManager.h"
#include "ObjUseSkill.h"
#include "user.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "TLog.h"
#include "configread.h"
#include "protocol.h"
#include "PartyClass.h"
#include "MapClass.h"
#include "ArcaBattle.h"
#include "Lang.h"
#include "Ferea.h"
#include "PentagramSystem.h"
#include "pugixml.hpp"

static int NixCalDistance(int x1, int y1, int x2, int y2)
{
	if (x1 == x2 && y1 == y2)
	{
		return 0;
	}

	float tx = (float)(x1 - x2);
	float ty = (float)(y1 - y2);

	return (int)sqrt((tx * tx) + (ty * ty));
}

const BYTE g_btBossZoneMapXY[4] = {
	14, 202, 47, 236,
};

const BYTE g_btBossZoneMonSummonMapXY[4] = {
	21, 208, 36, 230
};

const BYTE g_btBossZoneDevilIceSquareMapXY[3][4] = {
	21, 208, 39, 212,
	18, 217, 44, 221,
	23, 225, 36, 230,
};

const float g_fNixIceBoomDamagePer = 80;

CNixiesLakeBossZone g_NixiesLakeBossZone;
CNixiesLakeBoss g_NixiesLakeBoss;

CNixiesLakeBossZone::CNixiesLakeBossZone()
{
	m_btBossZoneState = NIX_BOSS_ZONE_STATUS_NO_REGEN;
	m_bIsBossLive = false;
	m_dwBossRegenTimer = 0;
	m_dwBossDieTimer = 0;
	m_bEnable = false;
	m_iMaxBossZoneEnterTime = 0;
	m_iRewardMode = 0;
	m_iBossZoneKickAwayTime = 15;
	m_iStartBaseHour = 0;
	m_iStartAddHour = 0;
	InitializeCriticalSection(&m_criNixiesBossZone);
}

// dump 140460650
void CNixiesLakeBossZone::Load(const char *lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[NixiesLake] Error load %s file -> %s", lpszFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("NixiesBossZone");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iBossZoneKickAwayTime = main.attribute("BossZoneKickAwayTime").as_int(15);
	this->m_iMaxBossZoneEnterTime = main.attribute("MaxBossZoneEnterTime").as_int(0);
	this->m_iRewardMode = main.attribute("RewardMode").as_int(0);

	pugi::xml_node regen = main.child("RegenTime");
	this->m_iStartBaseHour = regen.attribute("StartBaseHour").as_int(0);
	this->m_iStartAddHour = regen.attribute("StartAddHour").as_int(0);
}

// dump 1404620F0 (AI timer): users longer than MaxBossZoneEnterTime minutes in the zone go to the gate 522 (Lang 775)
void CNixiesLakeBossZone::ChkMaxBossZoneEnterTime()
{
	if (this->m_iMaxBossZoneEnterTime <= 0)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (gObjIsConnected(n) == FALSE || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->ISBOT == true || lpObj->MapNumber != MAP_INDEX_NIXIES_LAKE)
		{
			continue;
		}

		if (IsBossZone(lpObj->X, lpObj->Y) == false)
		{
			continue;
		}

		if ((int)((GetTickCount64() - lpObj->m_PlayerData->m_dwNixBossZoneEnterTime) / 60000) >= this->m_iMaxBossZoneEnterTime)
		{
			GSProtocol.GCServerMsgStringSendEx(n, 1, Lang.GetText(gObj[n].m_iLangID,775), this->m_iMaxBossZoneEnterTime);
			gObjMoveGate(n, 522);
		}
	}
}

// dump 140463E60: no saved position of the Talisman of Mobility inside the boss zone
bool CNixiesLakeBossZone::ChkTalismanofMobilityUse(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return false;
	}

	if (lpObj->SaveMapNumber == MAP_INDEX_NIXIES_LAKE && lpObj->MapNumber == MAP_INDEX_NIXIES_LAKE)
	{
		return IsBossZone(lpObj->X, lpObj->Y) == false;
	}

	return true;
}

// dump 140463EB0 (Charm of Raise): the die position must be outside the boss zone; the dump compares the map of the saved
// Charm of Move position (+586), not the die map (+580), and so does the port
bool CNixiesLakeBossZone::ChkTalismanofResurrectionUse(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return false;
	}

	if (lpObj->SaveMapNumber == MAP_INDEX_NIXIES_LAKE && lpObj->MapNumber == MAP_INDEX_NIXIES_LAKE)
	{
		return IsBossZone(lpObj->DieX, lpObj->DieY) == false;
	}

	return true;
}

// dump 140461B90: target lost behind a wall, Nix teleports next to a random user of the zone
void CNixiesLakeBossZone::NixTeleport(LPOBJ lpObj)
{
	if (lpObj->m_State != 2 || lpObj->Teleport != 0)
	{
		return;
	}

	int ArrIndex[MAX_NIX_BOSS_ZONE_USER];
	int nUserCnt = 0;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax() && nUserCnt < MAX_NIX_BOSS_ZONE_USER; n++)
	{
		if (gObj[n].MapNumber == MAP_INDEX_NIXIES_LAKE && gObjIsConnected(n) == TRUE && IsBossZone(gObj[n].X, gObj[n].Y) == true)
		{
			ArrIndex[nUserCnt++] = n;
		}
	}

	if (nUserCnt <= 0)
	{
		return;
	}

	int nUserIndex = ArrIndex[GetLargeRand() % nUserCnt];
	short nMapX = 0;
	short nMapY = 0;

	if (GetBoxPosition(MAP_INDEX_NIXIES_LAKE, gObj[nUserIndex].X - 4, gObj[nUserIndex].Y - 4, gObj[nUserIndex].X + 4, gObj[nUserIndex].Y + 4, nMapX, nMapY) == true)
	{
		g_FereaBoss.Teleport(lpObj->m_Index, (BYTE)nMapX, (BYTE)nMapY);
	}
}

CNixiesLakeBossZone::~CNixiesLakeBossZone()
{
	DeleteCriticalSection(&m_criNixiesBossZone);
	m_dwBossDieTimer = 0;
}

void CNixiesLakeBossZone::Clear()
{
	ClearMonster();
	g_NixiesLakeBoss.InitNixStatus();
}

void CNixiesLakeBossZone::InitNixiesBossZone(int nAttribute)
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() != SERVER_NORMAL || g_ArcaBattle.IsArcaBattleServer() == TRUE)
	{
		return;
	}

	Clear();
	int nAttr = 0;

	if (nAttribute == 0)
	{
		int iRand = (rand() / 32767.0 * 9999.0);

		if ((iRand % 5) == 0)
		{
			nAttr = EL_FIRE;
		}

		else if ((iRand % 5) == 1)
		{
			nAttr = EL_WATER;
		}

		else if ((iRand % 5) == 2)
		{
			nAttr = EL_EARTH;
		}

		else if ((iRand % 5) == 3)
		{
			nAttr = EL_WIND;
		}

		else if ((iRand % 5) == 4)
		{
			nAttr = EL_DARKNESS;
		}
	}

	else
	{
		nAttr = nAttribute;
	}

	int nIndex = AddMonster(746, 30, 218, 31, 219, nAttr);
	g_Log.Add("[NixiesBoss][Regen] Regen Boss Nix. [%d], Attr:[%d]", nIndex, nAttr);

	if (ChkBossZonePlayer() == false)
	{
		SetBossZoneState(NIX_BOSS_ZONE_STATUS_OPEN);
	}

	else
	{
		SetBossZoneState(NIX_BOSS_ZONE_STATUS_PREOCCUPY);
	}

	m_bIsBossLive = true;
	m_dwBossRegenTimer = 0;
	m_dwBossDieTimer = 0;
}

void CNixiesLakeBossZone::ChkBossNixRegenTimer()
{
	if (g_ConfigRead.server.GetServerType() != SERVER_NORMAL)
	{
		return;
	}

	if (m_bIsBossLive == true)
	{
		return;
	}

	if (m_dwBossRegenTimer == 0)
	{
		return;
	}

	if (m_dwBossRegenTimer >= GetTickCount64())
	{
		return;
	}

	InitNixiesBossZone(0);
}

// dump 140460A20: StartBaseHour + rand(StartAddHour) hours, 24 when not set; nothing without Nix (746) in the monster list
void CNixiesLakeBossZone::SetBossNixRegenTimer()
{
	if (gMAttr.GetAttr(746) == NULL)
	{
		return;
	}

	int iHour = this->m_iStartBaseHour;

	if (this->m_iStartAddHour > 0)
	{
		iHour += rand() % this->m_iStartAddHour;
	}

	if (iHour <= 0)
	{
		iHour = 24;
	}

	m_dwBossRegenTimer = GetTickCount64() + 3600000ULL * iHour;
}

void CNixiesLakeBossZone::SetBossZoneState(BYTE state)
{
	m_btBossZoneState = state;
}

BYTE CNixiesLakeBossZone::GetBossZoneState()
{
	return m_btBossZoneState;
}

int CNixiesLakeBossZone::AddMonster(int iMonIndex, int iBeginX, int iBeginY, int iEndX, int iEndY, int iMonAttr)
{
	int nMapNumber = MAP_INDEX_NIXIES_LAKE;
	int nResult = gObjAddMonster(nMapNumber);

	int nMonsterIndex = iMonIndex;
	int nBeginX = iBeginX;
	int nBeginY = iBeginY;
	int nEndX = iEndX;
	int nEndY = iEndY;

	if (nResult < 0)
	{
		g_Log.Add("[NixiesBoss][SummonMon] AddMonster fail!! [INDEX]:%d", iMonIndex);
		return -1;
	}

	if (SetPosMonster(nResult, nMapNumber, nBeginX, nBeginY, nEndX, nEndY) == FALSE)
	{
		gObjDel(nResult);
		g_Log.Add("[BossZone][Error] error : %s %d", __FILE__, __LINE__);
		return -1;
	}

	if (gObjSetMonster(nResult, nMonsterIndex) == FALSE)
	{
		gObjDel(nResult);
		g_Log.Add("[BossZone][Error] error : %s %d", __FILE__, __LINE__);
		return -1;
	}

	if (iMonAttr > 0)
	{
		gObj[nResult].m_iPentagramMainAttribute = iMonAttr;
	}

	gObj[nResult].m_Attribute = 60;
	g_Log.Add("[NixiesBoss][SummonMonster] MonsterIndex: %d/%s, MapNumber: %d, X: %d, Y: %d, Attr : %d ",gObj[nResult].Class, gObj[nResult].Name, nMapNumber, gObj[nResult].X, gObj[nResult].Y, gObj[nResult].m_iPentagramMainAttribute);
	return nResult;
}

void CNixiesLakeBossZone::ClearMonster()
{
	for (int i = 0; i < g_ConfigRead.server.GetObjectMaxMonster(); i++)
	{
		LPOBJ lpTargetObj = &gObj[i];

		if (gObj[i].MapNumber == MAP_INDEX_NIXIES_LAKE && gObj[i].Connected == PLAYER_PLAYING && gObj[i].Type == OBJ_MONSTER)
		{
			if (lpTargetObj->Class != 746)
			{
				if (IsBossZone(lpTargetObj->X, lpTargetObj->Y) == true)
				{
					gObjDel(lpTargetObj->m_Index);
				}
			}
		}
	}
}

bool CNixiesLakeBossZone::IsBossZone(int X, int Y)
{
	return X >= g_btBossZoneMapXY[0] && X <= g_btBossZoneMapXY[2] && Y >= g_btBossZoneMapXY[1] && Y <= g_btBossZoneMapXY[3];
}

bool CNixiesLakeBossZone::SetPosMonster(int aIndex, int nMapNumber, int nBeginX, int nBeginY, int nEndX, int nEndY)
{
	if (!ObjectMaxRange(aIndex))
	{
		g_Log.Add("[BossZone][Error] error : %s %d", __FILE__, __LINE__);
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	lpObj->m_PosNum = -1;
	lpObj->MapNumber = nMapNumber;

	if (GetBoxPosition(nMapNumber, nBeginX, nBeginY, nEndX, nEndY, lpObj->X, lpObj->Y) == false)
	{
		return FALSE;
	}

	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;
	lpObj->Dir = rand() % 8;
	lpObj->StartX = lpObj->X;
	lpObj->StartY = lpObj->Y;
	lpObj->DieRegen = FALSE;
	lpObj->MaxRegenTime = 0;

	return TRUE;
}

bool CNixiesLakeBossZone::GetBoxPosition(int mapnumber, int bx, int by, int ex, int ey, short &mx, short &my)
{
	int count = 100;
	int w;
	int h;
	int tx;
	int ty;
	BYTE attr;

	while (count-- != 0)
	{
		w = ex - bx;
		h = ey - by;

		tx = (w > 0) ? (bx + GetLargeRand() % w) : bx;
		ty = (h > 0) ? (by + GetLargeRand() % h) : by;

		attr = MapC[mapnumber].GetAttr(tx, ty);

		if (IsBossZone(tx, ty) == true)
		{
			if ((attr & 0x01) != 0x01 && (attr & 0x04) != 0x04 && (attr & 0x08) != 0x08)
			{
				mx = tx;
				my = ty;
				return TRUE;
			}
		}
	}

	return FALSE;
}

bool CNixiesLakeBossZone::ChkBossZonePlayer()
{
	for (int nIndex = g_ConfigRead.server.GetObjectStartUserIndex(); nIndex < g_ConfigRead.server.GetObjectMax(); nIndex++)
	{
		if (gObj[nIndex].MapNumber == MAP_INDEX_NIXIES_LAKE &&
			gObjIsConnected(nIndex) == TRUE &&
			IsBossZone(gObj[nIndex].X, gObj[nIndex].Y) == true)
		{
			g_Log.Add("[NixiesBoss] [%s][%d] User in Nix Boss Zone at [X]:%d [Y]:%d, [%s]", gObj[nIndex].Name, gObj[nIndex].Class, gObj[nIndex].X, gObj[nIndex].Y, __FUNCTION__);
			return true;
		}
	}

	return false;
}

int CNixiesLakeBossZone::GetBossZonePlayerCnt()
{
	int UserCnt = 0;

	for (int nIndex = g_ConfigRead.server.GetObjectStartUserIndex(); nIndex < g_ConfigRead.server.GetObjectMax(); nIndex++)
	{
		if (gObj[nIndex].MapNumber == MAP_INDEX_NIXIES_LAKE &&
			gObjIsConnected(nIndex) == TRUE &&
			IsBossZone(gObj[nIndex].X, gObj[nIndex].Y) == true)
		{
			UserCnt++;
		}
	}

	return UserCnt;
}

BYTE CNixiesLakeBossZone::ChkEnterBossZone(int aIndex)
{
	if (gObj[aIndex].MapNumber != MAP_INDEX_NIXIES_LAKE)
	{
		g_Log.Add("[NixiesLake][EnterBossZone] Fail. No NIXIES LAKE MAP [%d][%s][%d]", aIndex, gObj[aIndex].Name, gObj[aIndex].MapNumber);
		return NIX_BOSS_ZONE_CHK_ENTER_FAIL_ETC;
	}

	bool isPartyPlayer = false;

	if (m_stPartyPlayers.nPlayersIdx[0] > -1)
	{
		for (int n = 0; n < m_stPartyPlayers.nPlayerCount; n++)
		{
			if (m_stPartyPlayers.nPlayersIdx[n] == aIndex)
			{
				isPartyPlayer = true;
			}
		}

		if (isPartyPlayer == false)
		{
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Other Character Applies for Nixies Boss Zone already [%d][%s]", m_stPartyPlayers.nPlayersIdx[0], gObj[m_stPartyPlayers.nPlayersIdx[0]].Name);
			return NIX_BOSS_ZONE_CHK_ENTER_FAIL_PREOCCUPY;
		}
	}

	BYTE btResult;
	BYTE btCurrentState = GetBossZoneState();

	if (btCurrentState == NIX_BOSS_ZONE_STATUS_NO_REGEN)
	{
		g_Log.Add("[NixiesLake][EnterBossZone] Fail. Don't Regen Nixies Boss yet");
		btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_NO_REGEN;
	}

	else if (btCurrentState == NIX_BOSS_ZONE_STATUS_PREOCCUPY)
	{
		btResult = NIX_BOSS_ZONE_CHK_ENTER_SUCCESS;	// dump 140461090: free again once nobody is inside, the item is not checked

		if (ChkBossZonePlayer() == true)
		{
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Preoccupy Nixies Boss Zone");
			btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_PREOCCUPY;
		}
	}

	else if (HavePieceOfNixi(aIndex) == -1)
	{
		btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_HAVE_NOT_ITEM;

		if (gObj[aIndex].PartyNumber > -1 && gParty.Isleader(gObj[aIndex].PartyNumber, aIndex, gObj[aIndex].DBNumber) == FALSE)
		{
			btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_PARTYMEMBER_HAVE_NOT_ITEM;
		}

		if (btResult == NIX_BOSS_ZONE_CHK_ENTER_FAIL_HAVE_NOT_ITEM)
		{
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Applicant has no Item . [%d][%s]", aIndex, gObj[aIndex].Name);
		}

		else if (btResult == NIX_BOSS_ZONE_CHK_ENTER_FAIL_PARTYMEMBER_HAVE_NOT_ITEM)
		{
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Party member has no Item . [%d][%s]", aIndex, gObj[aIndex].Name);
		}
	}

	else
	{
		btResult = NIX_BOSS_ZONE_CHK_ENTER_SUCCESS;
	}

	return btResult;
}

void CNixiesLakeBossZone::EnterBossZone(int aIndex)
{
	BYTE btResult = 0;
	int itemPos = HavePieceOfNixi(aIndex);

	if (itemPos == -1)
	{
		SendAnsEnterBossZone(aIndex, NIX_BOSS_ZONE_ENTER_FAIL_ETC);
		return;
	}

	if (gObjMoveGate(aIndex, 531) == FALSE)
	{
		g_Log.Add("[NixiesLake][EnterBossZone] Fail. Error gObjMoveGate [%d][%s]", aIndex, gObj[aIndex].Name);
		SendAnsEnterBossZone(aIndex, NIX_BOSS_ZONE_ENTER_FAIL_ETC);
		return;
	}

	UsePieceOfNixi(aIndex, itemPos);
	gObj[aIndex].m_PlayerData->m_dwNixBossZoneEnterTime = GetTickCount64();

	g_Log.Add("[NixiesLake][EnterBossZone] Success [%d][%s][%d]", aIndex, gObj[aIndex].Name, gObj[aIndex].Class);
	SendAnsEnterBossZone(aIndex, btResult);
}

void CNixiesLakeBossZone::PartyEnterBossZone()
{
	int nLeaderIdx = m_stPartyPlayers.nPlayersIdx[0];

	if (!ObjectMaxRange(nLeaderIdx))
	{
		return;
	}

	BYTE btResult = ChkEnterBossZone(nLeaderIdx);

	if (gObj[nLeaderIdx].PartyNumber > -1)
	{
		if (gParty.Isleader(gObj[nLeaderIdx].PartyNumber, nLeaderIdx, gObj[nLeaderIdx].DBNumber) == FALSE)
		{
			btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_NOT_PARTY_LEADER;
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Applicant is Party Member . [%d][%s]", nLeaderIdx, gObj[nLeaderIdx].Name);
		}

		if (btResult == 0 && ChkEnterInviteMemberToBossZone(nLeaderIdx) == false)
		{
			btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_ETC;
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Etc . [%d][%s]", nLeaderIdx, gObj[nLeaderIdx].Name);
		}
	}

	if (btResult == 0)
	{
		for (int n = 0; n < m_stPartyPlayers.nPlayerCount; n++)
		{
			EnterBossZone(m_stPartyPlayers.nPlayersIdx[n]);
		}

		SetBossZoneState(NIX_BOSS_ZONE_STATUS_PREOCCUPY);
	}
}

int CNixiesLakeBossZone::HavePieceOfNixi(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	for (int n = 0; n < MAIN_INVENTORY_SIZE; n++)
	{
		if (lpObj->pInventory[n].IsItem() == TRUE && lpObj->pInventory[n].m_Type == ITEMGET(14, 390))
		{
			return n;
		}
	}

	return -1;
}

void CNixiesLakeBossZone::UsePieceOfNixi(int aIndex, int nPos)
{
	LPOBJ lpObj = &gObj[aIndex];
	lpObj->pInventory[nPos].m_Durability -= 1.0;

	if (lpObj->pInventory[nPos].m_Durability <= 0.0)
	{
		gObjInventoryDeleteItem(aIndex, nPos);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, nPos, 1);
	}

	else
	{
		GSProtocol.GCItemDurSend2(aIndex, nPos, (BYTE)lpObj->pInventory[nPos].m_Durability, 0);
	}
}

// dump 1404615B0: walks the invited members (m_stPartyPlayers), not the party, so it only checks something while an
// invitation is pending; the party itself is checked when everybody accepted (ChkEnterInviteMemberToBossZone)
BYTE CNixiesLakeBossZone::ChkEnterPartyMemberToBossZone(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	for (int n = 1; n < m_stPartyPlayers.nPlayerCount; n++)
	{
		int nPartyUserIndex = m_stPartyPlayers.nPlayersIdx[n];

		if (!ObjectMaxRange(nPartyUserIndex))
		{
			continue;
		}

		LPOBJ lpPartyObj = &gObj[nPartyUserIndex];
		BYTE btResult = ChkEnterBossZone(nPartyUserIndex);

		if (lpObj->MapNumber != lpPartyObj->MapNumber)
		{
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Party member don't exist nearby. [%d][%s][%d]", lpPartyObj->m_Index, lpPartyObj->Name, lpPartyObj->MapNumber);
			return NIX_BOSS_ZONE_CHK_ENTER_FAIL_NO_PARTY_MEMBER;
		}

		if (gObjCalDistance(lpObj, lpPartyObj) > 12)
		{
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Party member don't exist nearby. [%d][%s]", lpPartyObj->m_Index, lpPartyObj->Name);
			return NIX_BOSS_ZONE_CHK_ENTER_FAIL_NO_PARTY_MEMBER;
		}

		if (btResult != NIX_BOSS_ZONE_CHK_ENTER_SUCCESS)
		{
			return btResult;
		}
	}

	return NIX_BOSS_ZONE_CHK_ENTER_SUCCESS;
}

bool CNixiesLakeBossZone::ChkEnterInviteMemberToBossZone(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpPartyObj;
	int nPartyUserIndex;
	int nPartyNum = gObj[aIndex].PartyNumber;

	if (gParty.m_PartyS[nPartyNum].Count != m_stPartyPlayers.nPlayerCount)
	{
		g_Log.Add("[NixiesLake][EnterBossZone] Fail. Change Party Info. ");
		return false;
	}

	for (int n = 1; n < MAX_USER_IN_PARTY; n++)
	{
		nPartyUserIndex = gParty.m_PartyS[nPartyNum].Number[n];

		if (nPartyUserIndex != -1)
		{
			bool bMatching = false;

			for (int i = 0; i < m_stPartyPlayers.nPlayerCount; ++i)
			{
				if (nPartyUserIndex == m_stPartyPlayers.nPlayersIdx[i])
				{
					bMatching = true;
					break;
				}
			}

			if (bMatching == false)
			{
				g_Log.Add("[NixiesLake][EnterBossZone] Fail. Change Party Info. ");
				return false;
			}
		}
	}

	for (int i = 1; i < m_stPartyPlayers.nPlayerCount; i++)
	{
		if (ObjectMaxRange(m_stPartyPlayers.nPlayersIdx[i]))
		{
			lpPartyObj = &gObj[m_stPartyPlayers.nPlayersIdx[i]];
			BYTE btResult = ChkEnterBossZone(lpPartyObj->m_Index);

			if (lpObj->MapNumber != lpPartyObj->MapNumber)
			{
				btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_NO_PARTY_MEMBER;
				g_Log.Add("[NixiesLake][EnterBossZone] Fail. Party member don't exist nearby. [%d][%s][%d]", lpPartyObj->m_Index, lpPartyObj->Name, lpPartyObj->MapNumber);
			}

			if (gObjCalDistance(lpObj, lpPartyObj) > 12)
			{
				btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_NO_PARTY_MEMBER;
				g_Log.Add("[NixiesLake][EnterBossZone] Fail. Party member don't exist nearby. [%d][%s]", lpPartyObj->m_Index, lpPartyObj->Name);
			}

			if (btResult != 0)
			{
				g_Log.Add("[NixiesLake][EnterBossZone] Fail. Etc. [%d][%s][%d]", lpPartyObj->m_Index, lpPartyObj->Name, btResult);
				return false;
			}
		}
	}

	return true;
}

void CNixiesLakeBossZone::InvitePartyMemberToBossZone(int aIndex)
{
	int nPartyUserIndex;
	int nPartyNum = gObj[aIndex].PartyNumber;

	m_stPartyPlayers.nPlayersIdx[0] = aIndex;
	int PartySlot = 1;

	m_stPartyPlayers.nPlayerCount = gParty.m_PartyS[nPartyNum].Count;
	m_stPartyPlayers.nAcceptCount = 1;
	m_stPartyPlayers.dwAnsWaitTimer = GetTickCount64() + 60000;

	for (int n = 1; n < MAX_USER_IN_PARTY; n++)
	{
		nPartyUserIndex = gParty.m_PartyS[nPartyNum].Number[n];

		if (ObjectMaxRange(nPartyUserIndex))
		{
			m_stPartyPlayers.nPlayersIdx[PartySlot] = nPartyUserIndex;
			PartySlot++;
			SendInvitePartyMemberToBossZone(gObj[nPartyUserIndex].m_Index);
		}
	}
}

void CNixiesLakeBossZone::ChkPartyWaitTime()
{
	if (m_stPartyPlayers.dwAnsWaitTimer == 0)
	{
		return;
	}

	if (m_stPartyPlayers.dwAnsWaitTimer >= GetTickCount64())
	{
		return;
	}

	NotifyInviteResultPartyMemberToBossZone(NIX_BOSS_ZONE_INVITE_TIMEOVER);
}

// dump 1404619D0: the users are kicked BossZoneKickAwayTime seconds after the boss died
void CNixiesLakeBossZone::SetBossDieTimer()
{
	m_dwBossDieTimer = GetTickCount64() + 1000 * this->m_iBossZoneKickAwayTime;
	m_bIsBossLive = false;
}

// S22 IGC.GameServer_R_dump.exe sub_140461A10 (TimerProcQueue): kick the users before the boss regen.
// Original defect not reproduced: the dump clamps against the regen timer even when it is 0, turning the die timer into
// 0 - 1000 (unsigned) so the users are never kicked; the clamp only applies while a regen is scheduled.
void CNixiesLakeBossZone::ChkBossDieTime()
{
	if (m_dwBossDieTimer == 0)
	{
		return;
	}

	if (m_dwBossRegenTimer != 0 && m_dwBossDieTimer >= m_dwBossRegenTimer)
	{
		m_dwBossDieTimer = m_dwBossRegenTimer - 1000;
	}

	if (m_dwBossDieTimer >= GetTickCount64())
	{
		return;
	}

	LeaveBossZone();
	m_dwBossDieTimer = 0;
}

void CNixiesLakeBossZone::LeaveBossZone()
{
	if (ChkBossZonePlayer() == false)
	{
		return;
	}

	for (int nIndex = g_ConfigRead.server.GetObjectStartUserIndex(); nIndex < g_ConfigRead.server.GetObjectMax(); nIndex++)
	{
		if (gObj[nIndex].MapNumber == MAP_INDEX_NIXIES_LAKE &&
			gObjIsConnected(nIndex) == TRUE &&
			IsBossZone(gObj[nIndex].X, gObj[nIndex].Y) == true)
		{
			g_Log.Add("[NixiesLake][LeaveBossZone] %d second(s) over boss die time, kick out user %s", this->m_iBossZoneKickAwayTime, gObj[nIndex].Name);
			gObjMoveGate(nIndex, 522);
			SendKickOutUserPopupInBossZone(nIndex);
		}
	}
}

bool CNixiesLakeBossZone::IsAbleNixiesBossViewPort(LPOBJ lpObj)
{
	if (m_bIsBossLive == false)
	{
		return false;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (lpObj->MapNumber != MAP_INDEX_NIXIES_LAKE)
	{
		return false;
	}

	return IsBossZone(lpObj->X, lpObj->Y) != false;
}

void CNixiesLakeBossZone::RecvReqChkEnterBossZone(LPPMSG_REQ_CHK_ENTER_ON_NIXIES_NIX_BOSS_ZONE lpMsg, int aIndex)
{
	if (lpMsg == NULL)
	{
		return;
	}

	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	BYTE btResult = ChkEnterBossZone(aIndex);
	int partyNum = gObj[aIndex].PartyNumber;

	if (partyNum > -1 && gParty.m_PartyS[partyNum].Count > 1)
	{
		if (gParty.Isleader(gObj[aIndex].PartyNumber, aIndex, gObj[aIndex].DBNumber) == FALSE)
		{
			btResult = NIX_BOSS_ZONE_CHK_ENTER_FAIL_NOT_PARTY_LEADER;
			g_Log.Add("[NixiesLake][EnterBossZone] Fail. Applicant is Party Member . [%d][%s]", aIndex, gObj[aIndex].Name);
		}

		if (btResult == NIX_BOSS_ZONE_CHK_ENTER_SUCCESS)
		{
			btResult = ChkEnterPartyMemberToBossZone(aIndex);
		}
	}

	SendAnsChkEnterBossZone(aIndex, btResult);
}

void CNixiesLakeBossZone::SendAnsChkEnterBossZone(int aIndex, BYTE btResult)
{
	_tagPMSG_ANS_CHK_ENTER_ON_NIXIES_NIX_BOSS_ZONE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x01;
	pMsg.btResult = btResult;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CNixiesLakeBossZone::RecvReqEnterBossZone(LPPMSG_REQ_ENTER_ON_NIXIES_NIX_BOSS_ZONE lpMsg, int aIndex)
{
	if (lpMsg == NULL)
	{
		return;
	}

	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	BYTE btResult = ChkEnterBossZone(aIndex);

	if (btResult != NIX_BOSS_ZONE_CHK_ENTER_SUCCESS)
	{
		return;
	}

	int partyNum = gObj[aIndex].PartyNumber;

	if (partyNum > -1 && gParty.m_PartyS[partyNum].Count > 1)
	{
		btResult = ChkEnterPartyMemberToBossZone(aIndex);

		if (btResult == NIX_BOSS_ZONE_CHK_ENTER_SUCCESS)
		{
			InvitePartyMemberToBossZone(aIndex);
			SendAnsEnterBossZone(aIndex, NIX_BOSS_ZONE_ENTER_WAIT_PARTY_MEMBER);
		}

		else
		{
			SendAnsEnterBossZone(aIndex, NIX_BOSS_ZONE_ENTER_FAIL_ETC);
		}
	}

	else
	{
		EnterBossZone(aIndex);
		SetBossZoneState(NIX_BOSS_ZONE_STATUS_PREOCCUPY);
		g_Log.Add("[NixiesBoss] Set State: NIX_BOSS_ZONE_STATUS_PREOCCUPY [%s],", __FUNCTION__);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140461EF0: C1:76:02, 5 bytes
void CNixiesLakeBossZone::SendAnsEnterBossZone(int aIndex, BYTE btResult)
{
	_tagPMSG_ANS_ENTER_ON_NIXIES_NIX_BOSS_ZONE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x02;
	pMsg.btResult = btResult;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CNixiesLakeBossZone::SendInvitePartyMemberToBossZone(int aIndex)
{
	_tagPMSG_REQ_INVITE_ON_NIXIES_NIX_BOSS_ZONE_TO_PARTYMEMBER pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x03;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CNixiesLakeBossZone::RecvReqEnterBossZoneByInvite(LPPMSG_ANS_INVITE_ON_NIXIES_NIX_BOSS_ZONE_WITH_PARTYMEMBER lpMsg, int aIndex)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (lpMsg == NULL)
	{
		return;
	}

	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	BYTE btResponse = lpMsg->btResponse;
	EnterCriticalSection(&m_criNixiesBossZone);

	if (m_stPartyPlayers.nPlayerCount < 1)
	{
		LeaveCriticalSection(&m_criNixiesBossZone);
		return;
	}

	if (btResponse == 1)
	{
		m_stPartyPlayers.nAcceptCount++;

		if (m_stPartyPlayers.nAcceptCount >= m_stPartyPlayers.nPlayerCount)
		{
			PartyEnterBossZone();
			NotifyInviteResultPartyMemberToBossZone(NIX_BOSS_ZONE_INVITE_ACCEPT);
		}
	}
	else
	{
		NotifyInviteResultPartyMemberToBossZone(NIX_BOSS_ZONE_INVITE_REJECT);
		g_Log.Add("[NixiesLake][EnterBossZone] Fail. Reject Invite. %s", gObj[aIndex].Name);
	}

	LeaveCriticalSection(&m_criNixiesBossZone);
}

void CNixiesLakeBossZone::NotifyInviteResultPartyMemberToBossZone(BYTE btResult)
{
	for (int i = 0; i < MAX_NIX_BOSS_ZONE_USER; i++)
	{
		if (gObjIsConnected(m_stPartyPlayers.nPlayersIdx[i]) == TRUE)
		{
			SendInviteResultPartyMemberToBossZone(m_stPartyPlayers.nPlayersIdx[i], btResult);
		}
	}

	m_stPartyPlayers.Clear();
}

void CNixiesLakeBossZone::SendInviteResultPartyMemberToBossZone(int aIndex, BYTE btResult)
{
	_tagPMSG_REQ_RESULT_ON_NIXIES_NIX_BOSS_ZONE_TO_PARTYMEMBER pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x04;
	pMsg.btResult = btResult;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CNixiesLakeBossZone::SendKickOutUserPopupInBossZone(int aIndex)
{
	_tagPMSG_SEND_KICK_OUT_USER_IN_BOSSZONE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x09;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

CNixiesLakeBoss::CNixiesLakeBoss()
{
	m_dwNixAttackDelay = 0;
	m_bNixFirstBelowLife90Per = false;
	m_bNixFirstBelowLife30Per = false;
	m_bNixFirstBelowLife10Per = false;
	m_bUsedDevilIceLife80Per = false;
	m_bUsedDevilIceLife50Per = false;
	m_bUsedDevilIceLife5Per = false;
	m_bNixImmune = false;
	m_dwIceRainDelay = 0;
	m_dwRefillLifeDelay = 0;
}

CNixiesLakeBoss::~CNixiesLakeBoss()
{
}

void CNixiesLakeBoss::InitNixStatus()
{
	m_bNixFirstBelowLife90Per = false;
	m_bNixFirstBelowLife30Per = false;
	m_bNixFirstBelowLife10Per = false;
	m_bUsedDevilIceLife80Per = false;
	m_bUsedDevilIceLife50Per = false;
	m_bUsedDevilIceLife5Per = false;
	m_bNixImmune = false;
	m_dwIceRainDelay = 0;
	m_dwNixAttackDelay = 0;
	m_dwRefillLifeDelay = 0;

	m_stIceBreathInfo.Clear();
	m_stIceBoomInfo.Clear();
	m_stKnowAbsorbInfo.Clear();
	m_stDevilIceInfo.Clear();
}

bool CNixiesLakeBoss::NixiesBossSkillRun(LPOBJ lpObj)
{
	if (m_bNixImmune == true && GetTickCount64() >= m_stKnowAbsorbInfo.m_dwKnowledgeAbsorbTimer)
	{
		FailRemoveRestrictStone(lpObj);
	}

	else if (m_stKnowAbsorbInfo.m_dwKnowledgeAbsorbTimer != 0 && m_stKnowAbsorbInfo.m_nRestrictStoneCount <= 0)
	{
		SuccessRemoveRestrictStone(lpObj);
	}

	if (m_stIceBreathInfo.m_bAttack == true)
	{
		IceBreathAttack(lpObj);
		return true;
	}

	if (m_stIceBoomInfo.m_bAttack == true)
	{
		if (m_stIceBoomInfo.m_bAttacking == false)
		{
			IceBoomAttackReady(lpObj);
		}

		return true;
	}

	if (m_bNixImmune == true)
	{
		if (m_dwIceRainDelay < GetTickCount64())
		{
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->TargetNumber, 0, NIX_SKILL_UNIT3_ICE_RAIN, 0);
			m_dwIceRainDelay = GetTickCount64() + 2000;
		}

		return true;
	}

	return false;
}

void CNixiesLakeBoss::NixAttack(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj->TargetNumber) == FALSE)
	{
		return;
	}

	if (lpObj->TargetNumber < 0)
	{
		return;
	}

	int	nLifePercentageValue = CheckNixLifeStatus(lpObj);
	bool bDevilice = false;

	if (m_stDevilIceInfo.m_bAttacking == false)
	{
		if (m_bUsedDevilIceLife80Per == false && nLifePercentageValue <= 80)
		{
			bDevilice = true;
			m_bUsedDevilIceLife80Per = true;
		}

		else if (m_bUsedDevilIceLife50Per == false && nLifePercentageValue <= 50)
		{
			bDevilice = true;
			m_bUsedDevilIceLife50Per = true;
		}

		else if (m_bUsedDevilIceLife5Per == false && nLifePercentageValue <= 5)
		{
			bDevilice = true;
			m_bUsedDevilIceLife5Per = true;
		}
	}

	if (bDevilice == true)
	{
		SetDevilIceMagicSquare();
		NotifyDevilIceMagicSquarePos();

		TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->TargetNumber, 0, NIX_SKILL_UNIT6_DEVIL_ICE, 0);
		return;
	}

	bool bImmune = false;

	if (m_bNixFirstBelowLife90Per == false && nLifePercentageValue <= 90)
	{
		bImmune = true;
		m_bNixFirstBelowLife90Per = true;
	}

	else if (m_bNixFirstBelowLife30Per == false && nLifePercentageValue <= 30)
	{
		bImmune = true;
		m_bNixFirstBelowLife30Per = true;
	}

	else if (m_bNixFirstBelowLife10Per == false && nLifePercentageValue <= 10)
	{
		bImmune = true;
		m_bNixFirstBelowLife10Per = true;
	}

	if (bImmune == true)
	{
		if (SetKnowledgeAbsorb(lpObj) == true)
		{
			return;
		}
	}

	if (m_dwNixAttackDelay <= GetTickCount64())
	{
		m_dwNixAttackDelay = GetTickCount64() + 2000;
		TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->TargetNumber, 0, -1, 0);
	}
}

int CNixiesLakeBoss::CheckNixLifeStatus(LPOBJ lpObj)
{
	return (int)(lpObj->Life / lpObj->MaxLife * 100);
}

bool CNixiesLakeBoss::SummonRestrictStone(LPOBJ lpObj)
{
	int aIndex = lpObj->m_Index;
	int nRestrictStone1 = -1;
	int nRestrictStone2 = -1;

	if (aIndex < 0 || lpObj->Class != 746)
	{
		g_Log.Add("[NixiesBoss][SummonRestrictStrone] AddMonster fail!! [INDEX]:%d", aIndex);
		return false;
	}

	int StonePos[4][4] = { -2, 0, 2, 0, -1, 1, 1, -1, 0, 2, 0, -2, 1, 1, -1, -1 };

	bool bIsSuccess = false;

	for (int i = 0; i < 4; i++)
	{
		int Dir = rand() % 4;
		int tx1 = StonePos[Dir][0];
		int ty1 = StonePos[Dir][1];
		int tx2 = StonePos[Dir][2];
		int ty2 = StonePos[Dir][3];

		nRestrictStone1 = g_NixiesLakeBossZone.AddMonster(747, tx1 + gObj[aIndex].X - 3, ty1 + gObj[aIndex].Y - 3, tx1 + gObj[aIndex].X + 3, ty1 + gObj[aIndex].Y + 3, 0);

		if (nRestrictStone1 >= 0)
		{
			nRestrictStone2 = g_NixiesLakeBossZone.AddMonster(747, tx2 + gObj[aIndex].X - 3, ty2 + gObj[aIndex].Y - 3, tx2 + gObj[aIndex].X + 3, ty2 + gObj[aIndex].Y + 3, 0);

			if (nRestrictStone2 >= 0)
			{
				bIsSuccess = true;
				break;
			}

			gObjDel(nRestrictStone1);
		}
	}

	if (bIsSuccess == false)
	{
		nRestrictStone1 = g_NixiesLakeBossZone.AddMonster(747, gObj[aIndex].X - 3, gObj[aIndex].Y - 3, gObj[aIndex].X + 3, gObj[aIndex].Y + 3, 0);

		if (nRestrictStone1 < 0)
		{
			g_Log.Add("[NixiesBoss][SummonRestrictStone] error : %s %d", __FILE__, __LINE__);
			return false;
		}

		nRestrictStone2 = g_NixiesLakeBossZone.AddMonster(747, gObj[aIndex].X - 3, gObj[aIndex].Y - 3, gObj[aIndex].X + 3, gObj[aIndex].Y + 3, 0);

		if (nRestrictStone2 < 0)
		{
			gObjDel(nRestrictStone1);
			g_Log.Add("[NixiesBoss][SummonRestrictStone] error : %s %d", __FILE__, __LINE__);
			return false;
		}

		bIsSuccess = true;
	}

	if (bIsSuccess == false)
	{
		return false;
	}

	m_stKnowAbsorbInfo.m_nRestrictStoneIndex1 = nRestrictStone1;
	m_stKnowAbsorbInfo.m_nRestrictStoneIndex2 = nRestrictStone2;
	m_stKnowAbsorbInfo.m_nRestrictStoneCount = 2;

	GSProtocol.GCUseMonsterSkillSend(lpObj, lpObj, 123);
	g_Log.Add("[NixiesBoss][SummonRestrictStone] Create. Index1 : %d, Index2  : %d)", nRestrictStone1, nRestrictStone2);
	return true;
}

bool CNixiesLakeBoss::SetDevilIceMagicSquare()
{
	m_stDevilIceInfo.m_bAttacking = true;

	for (int i = 0; i < MAX_NIX_BOSS_DEVIL_ICE_SQUARE_POS; i++)
	{
		int nRangeX = g_btBossZoneDevilIceSquareMapXY[i][2] - g_btBossZoneDevilIceSquareMapXY[i][0];
		int nRangeY = g_btBossZoneDevilIceSquareMapXY[i][3] - g_btBossZoneDevilIceSquareMapXY[i][1];
		m_stDevilIceInfo.m_DevilIceMagicSquare[i].m_btPosX = rand() % nRangeX + g_btBossZoneDevilIceSquareMapXY[i][0];
		m_stDevilIceInfo.m_DevilIceMagicSquare[i].m_btPosY = rand() % nRangeY + g_btBossZoneDevilIceSquareMapXY[i][1];
	}

	return true;
}

int CNixiesLakeBoss::GetAvailableAttackSkillCount(LPOBJ lpObj)
{
	int nCountOfAvailableAttackSkill;

	if (CheckNixLifeStatus(lpObj) <= 90 && m_stDevilIceInfo.m_bAttacking == false)
	{
		nCountOfAvailableAttackSkill = 4;
	}

	else
	{
		nCountOfAvailableAttackSkill = 3;
	}

	return nCountOfAvailableAttackSkill;
}

void CNixiesLakeBoss::InitIceBreathAttack(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	int iAngle = gObjUseSkill.GetAngle(lpTargetObj->X, lpTargetObj->Y, lpObj->X, lpObj->Y);

	m_stIceBreathInfo.m_bAttack = true;
	m_stIceBreathInfo.m_nAttackStartAngle = (iAngle + 90) % 360;
	m_stIceBreathInfo.m_nAttackCount = 0;

	NotifyIceBreathDir(ICE_BREATH_BEGIN, lpTargetObj);
	IceBreathAttack(lpObj);
	g_Log.Add("[NixiesBoss][UseSkill] IceBreath. Start.  Target : [%d][%s]", lpTargetObj->m_Index, lpTargetObj->Name);
}

void CNixiesLakeBoss::IceBreathAttack(LPOBJ lpObj)
{
	m_stIceBreathInfo.m_nAttackCount++;

	if (m_stIceBreathInfo.m_nAttackCount >= 12)
	{
		m_stIceBreathInfo.Clear();
		NotifyIceBreathDir(ICE_BREATH_END, 0);
		InitIceBoom();
	}
}

void CNixiesLakeBoss::InitIceBoom()
{
	m_stIceBoomInfo.m_bAttack = true;
	m_stIceBreathInfo.m_nAttackCount = 0;
}

void CNixiesLakeBoss::IceBoomAttackReady(LPOBJ lpObj)
{
	if (lpObj->TargetNumber < 0)
	{
		m_stIceBoomInfo.m_bAttack = false;
		return;
	}

	m_stIceBoomInfo.m_bAttacking = true;

	SetIceBoomMagicSquare(lpObj);
	NotifyIceBoomMagicSquarePos();
	TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->TargetNumber, 0, NIX_SKILL_UNIT5_ICE_BOOM, 0);
}

void CNixiesLakeBoss::SetIceBoomMagicSquare(LPOBJ lpObj)
{
	int tObjNum;
	int count = 0;
	int nTarIndex[5] = { 0, 0, 0, 0, 0 };
	int nTarUserCnt = 0;

	while (true)
	{
		if (lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if (ObjectMaxRange(tObjNum) != FALSE)
			{
				if (lpObj->VpPlayer2[count].type == OBJ_USER)
				{
					if (gObjCalDistance(lpObj, &gObj[tObjNum]) <= 9)
					{
						nTarIndex[nTarUserCnt] = tObjNum;
						nTarUserCnt++;

						if (nTarUserCnt >= 5)
						{
							break;
						}
					}
				}
			}
		}

		count++;

		if (count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}

	short nPosX = 0;
	short nPosY = 0;

	if (nTarUserCnt >= 5)
	{
		nTarUserCnt = 5;
	}

	if (nTarUserCnt <= 0)
	{
		return;
	}

	int nTarUserIndex;

	for (int i = 0; i < nTarUserCnt; i++)
	{
		nTarUserIndex = nTarIndex[i];

		if (gObjIsConnected(nTarUserIndex) != FALSE)
		{
			nPosX = gObj[nTarUserIndex].X;
			nPosY = gObj[nTarUserIndex].Y;

			if (g_NixiesLakeBossZone.IsBossZone(nPosX, nPosY) == false)
			{
				if (g_NixiesLakeBossZone.GetBoxPosition(MAP_INDEX_NIXIES_LAKE, lpObj->X - 4, lpObj->Y - 4, lpObj->X + 4, lpObj->Y + 4, nPosX, nPosY) == false)
				{
					nPosX = lpObj->X;
					nPosY = lpObj->Y;
					g_Log.Add("[NixiesBoss][SetIceBoomSquare] GetBoxPosition #1 FAIL!!! %s %d", __FILE__, __LINE__);
				}

				g_Log.Add("[NixiesBoss][Error][SetIceBoomSquare] Error!!! %s/%d Pos: %d/%d ", gObj[nTarUserIndex].Name, nTarUserIndex, nPosX, nPosY);
			}

			m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btIndex = i;
			m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btPosX = nPosX;
			m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btPosY = nPosY;
			m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_wTarget = nTarUserIndex;
			m_stIceBoomInfo.m_nMagicSquareCnt++;
		}
	}
}

void CNixiesLakeBoss::IceBoomAttackDamage(LPOBJ lpObj)
{
	if (m_stIceBoomInfo.m_bAttacking == false)
	{
		return;
	}

	int Index;
	int PosX;
	int PosY;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpTargetObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpTargetObj->X, lpTargetObj->Y) == true)
		{
			for (int i = 0; i < m_stIceBoomInfo.m_nMagicSquareCnt; i++)
			{
				Index = m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btIndex;
				PosX = m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btPosX;
				PosY = m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btPosY;

				if (gObjCheckViewport(n, PosX, PosY) == TRUE)
				{
					SendIceBoomMagicSquarePos(n, ICE_BOOM_ICE_ATTACK, Index, PosX, PosY);
				}

				if (NixCalDistance(lpTargetObj->X, lpTargetObj->Y, PosX, PosY) <= 2)
				{
					int nDamage = (int)(g_fNixIceBoomDamagePer / 100.0 * lpTargetObj->Life);
					gObjAttack(lpObj, lpTargetObj, NULL, 0, 0, nDamage, 0, 0, 0);
				}
			}
		}
	}

	m_stIceBoomInfo.m_nAttackCount++;
	m_stIceBoomInfo.m_bAttacking = false;
	m_stIceBoomInfo.m_nMagicSquareCnt = 0;

	for (int i = 0; i < MAX_NIX_BOSS_ICE_BOOM_SQUARE_POS; i++)
	{
		m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].Clear();
	}

	if (m_stIceBoomInfo.m_nAttackCount >= 3)
	{
		m_stIceBoomInfo.Clear();
	}
}

bool CNixiesLakeBoss::SetKnowledgeAbsorb(LPOBJ lpObj)
{
	if (SummonRestrictStone(lpObj) == false)
	{
		return false;
	}

	g_Log.Add("[NixiesBoss][UseSkill] KnowledgeAbsorb");

	StartImmune(lpObj);
	NotifyKnowledgeAbsorbInfo(KNOWLEDGEABSORB_CREATE);
	return true;
}

void CNixiesLakeBoss::FailRemoveRestrictStone(LPOBJ lpObj)
{
	ClearRestrictStone();
	EndImmune(lpObj);
	SummonMonster();
	NotifyKnowledgeAbsorbInfo(KNOWLEDGEABSORB_DESTROY);
}

void CNixiesLakeBoss::SuccessRemoveRestrictStone(LPOBJ lpObj)
{
	ClearRestrictStone();
	EndImmune(lpObj);
	NotifyKnowledgeAbsorbInfo(KNOWLEDGEABSORB_DESTROY);
}

void CNixiesLakeBoss::RemoveRestrictStone(LPOBJ lpObj)
{
	m_stKnowAbsorbInfo.m_nRestrictStoneCount--;

	if (m_stKnowAbsorbInfo.m_nRestrictStoneIndex1 == lpObj->m_Index)
	{
		m_stKnowAbsorbInfo.m_nRestrictStoneIndex1 = -1;
	}

	else if (m_stKnowAbsorbInfo.m_nRestrictStoneIndex2 == lpObj->m_Index)
	{
		m_stKnowAbsorbInfo.m_nRestrictStoneIndex2 = -1;
	}
}

void CNixiesLakeBoss::ClearRestrictStone()
{
	if (m_stKnowAbsorbInfo.m_nRestrictStoneIndex1 != -1)
	{
		gObjDel(m_stKnowAbsorbInfo.m_nRestrictStoneIndex1);
	}

	if (m_stKnowAbsorbInfo.m_nRestrictStoneIndex2 != -1)
	{
		gObjDel(m_stKnowAbsorbInfo.m_nRestrictStoneIndex2);
	}

	m_stKnowAbsorbInfo.Clear();
}

void CNixiesLakeBoss::SummonMonster()
{
	BYTE nBeginX = g_btBossZoneMonSummonMapXY[0];
	BYTE nBeginY = g_btBossZoneMonSummonMapXY[1];
	BYTE nEndX = g_btBossZoneMonSummonMapXY[2];
	BYTE nEndY = g_btBossZoneMonSummonMapXY[3];
	int nMonsterIdx = -1;

	for (int i = 0; i < MAX_NIX_BOSS_SUMMON_MONSTER; i++)
	{
		int iMonIndex = rand() % 3 + 743;
		int nIndex = g_NixiesLakeBossZone.AddMonster(iMonIndex, nBeginX, nBeginY, nEndX, nEndY, rand() % 6);

		if (nIndex < 0)
		{
			g_Log.Add("[BossZone][SummonMon] AddMonster fail!! [nIndex]:%d", nIndex);
			return;
		}
	}
}

void CNixiesLakeBoss::StartImmune(LPOBJ lpObj)
{
	m_stKnowAbsorbInfo.m_dwKnowledgeAbsorbTimer = GetTickCount64() + 180000;
	m_bNixImmune = true;

	gObjAddBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE, 0, 0, 0, 0, -10);
	gObjAddBuffEffect(lpObj, BUFFTYPE_MONSTER_MELEE_IMMUNE, 0, 0, 0, 0, -10);
}

void CNixiesLakeBoss::EndImmune(LPOBJ lpObj)
{
	m_bNixImmune = false;

	gObjRemoveBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE);
	gObjRemoveBuffEffect(lpObj, BUFFTYPE_MONSTER_MELEE_IMMUNE);
	m_stKnowAbsorbInfo.Clear();
	g_Log.Add("[NixiesBoss][Immune] Start End Immune");
}

void CNixiesLakeBoss::NotifyIceBoomMagicSquarePos()
{
	if (m_stIceBoomInfo.m_bAttack == false)
	{
		return;
	}

	int Index;
	int PosX;
	int PosY;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpTargetObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpTargetObj->X, lpTargetObj->Y) == true)
		{
			for (int i = 0; i < m_stIceBoomInfo.m_nMagicSquareCnt; i++)
			{
				Index = m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btIndex;
				PosX = m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btPosX;
				PosY = m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btPosY;

				if (gObjCheckViewport(n, m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btPosX, m_stIceBoomInfo.m_stIceBoomMagicSquarePos[i].m_btPosY) == TRUE)
				{
					SendIceBoomMagicSquarePos(n, ICE_BOOM_MAGIC_SQUARE_CREATE, Index, PosX, PosY);
				}
			}
		}
	}
}

void CNixiesLakeBoss::NotifyDevilIceMagicSquarePos()
{
	if (m_stDevilIceInfo.m_bAttacking == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpTargetObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpTargetObj->X, lpTargetObj->Y) == true)
		{
			SendDevilIceMagicSquarePos(n, DEVIL_ICE_MAGIC_SQUARE_CREATE, m_stDevilIceInfo.m_DevilIceMagicSquare);
		}
	}
}

void CNixiesLakeBoss::NotifyIceBreathDir(BYTE status, LPOBJ lpTargetObj)
{
	if (m_stIceBreathInfo.m_bAttack == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTempObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpTempObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpTempObj->X, lpTempObj->Y) == true)
		{
			if (status == ICE_BREATH_END)
			{
				SendIceBreathDir(n, 0, 0, 0, 0);
			}

			else
			{
				SendIceBreathDir(n, status, lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
			}
		}
	}
}

void CNixiesLakeBoss::DevilIceAttackDamage(LPOBJ lpObj)
{
	if (m_stDevilIceInfo.m_bAttacking == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpTargetObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpTargetObj->X, lpTargetObj->Y) == true)
		{
			SendDevilIceMagicSquarePos(n, DEVIL_ICE_BLACK_ICE_ATTACK, m_stDevilIceInfo.m_DevilIceMagicSquare);

			if (NixCalDistance(lpTargetObj->X, lpTargetObj->Y, m_stDevilIceInfo.m_DevilIceMagicSquare[0].m_btPosX, m_stDevilIceInfo.m_DevilIceMagicSquare[0].m_btPosY) > 2 &&
				NixCalDistance(lpTargetObj->X, lpTargetObj->Y, m_stDevilIceInfo.m_DevilIceMagicSquare[1].m_btPosX, m_stDevilIceInfo.m_DevilIceMagicSquare[1].m_btPosY) > 2 &&
				NixCalDistance(lpTargetObj->X, lpTargetObj->Y, m_stDevilIceInfo.m_DevilIceMagicSquare[2].m_btPosX, m_stDevilIceInfo.m_DevilIceMagicSquare[2].m_btPosY) > 2)
			{
				lpTargetObj->Life = 0;
				gObjLifeCheck(lpTargetObj, lpObj, 100, 0, 0, 0, 0, 0, 0);
				g_Log.Add("[NixiesBoss][ApplyDebuff] Instance Death. Target : [%d][%s]", lpTargetObj->m_Index, lpTargetObj->Name);
			}
		}
	}

	m_stDevilIceInfo.m_bAttacking = false;
}

// S22 IGC.GameServer_R_dump.exe sub_1404637F0: the boss gets half of its current life back (Life * 0.5, capped at MaxLife); only a
// life above MaxLife skips it (vcomisd / ja: Life > MaxLife), then the life goes to the viewport (+0xB00 = VpPlayer, state 1).
// Original defects not reproduced: the log printed the added amount as "Before Life" (r9 = Life * 0.5) and is fixed to print the
// life before the cure; the dump sends GCObjectLifeInfo to every viewport entry, the user type check is kept so no packet is
// addressed to a monster index. The previous port also mixed VpPlayer2 (state) with VpPlayer (type / number).
void CNixiesLakeBoss::RefillLife(LPOBJ lpObj)
{
	int nAddLife = (int)(lpObj->Life * 0.5);

	if (lpObj->Life > lpObj->MaxLife)
	{
		return;
	}

	int nBeforeLife = (int)lpObj->Life;

	if (lpObj->MaxLife < lpObj->Life + nAddLife)
	{
		lpObj->Life = lpObj->MaxLife;
	}

	else
	{
		lpObj->Life += nAddLife;
	}

	g_Log.Add("[NixiesBoss][UseSkill] Cure. Before Life: %d -> After Life: %d", nBeforeLife, (int)lpObj->Life);

	if (lpObj->Type == OBJ_MONSTER)
	{
		for (int n = 0; n < MAX_VIEWPORT; n++)
		{
			if (lpObj->VpPlayer[n].state != 1)
			{
				continue;
			}

			if (lpObj->VpPlayer[n].type == OBJ_USER)
			{
				GSProtocol.GCObjectLifeInfo(lpObj->VpPlayer[n].number, lpObj->m_Index, (int)(lpObj->AddLife + lpObj->MaxLife), (int)lpObj->Life);
			}
		}
	}
}

void CNixiesLakeBoss::FailBossBattles(LPOBJ lpObj)
{
	g_NixiesLakeBossZone.Clear();
	EndImmune(lpObj);
	lpObj->Life = lpObj->MaxLife;
	g_NixiesLakeBossZone.SetBossZoneState(NIX_BOSS_ZONE_STATUS_OPEN);
	g_Log.Add("[NixiesBoss] Set State: NIX_BOSS_ZONE_STATUS_OPEN [%s],", "CNixiesLakeBoss::FailBossBatles");
}

void CNixiesLakeBoss::DieNixiesBoss()
{
	g_NixiesLakeBossZone.Clear();
	g_NixiesLakeBossZone.SetBossDieTimer();
	g_NixiesLakeBossZone.SetBossNixRegenTimer();
	g_NixiesLakeBossZone.SetBossZoneState(NIX_BOSS_ZONE_STATUS_NO_REGEN);
	g_Log.Add("[NixiesBoss] Set State: NIX_BOSS_ZONE_STATUS_NO_REGEN [%s],", __FUNCTION__);
}

void CNixiesLakeBoss::NotifyKnowledgeAbsorbInfo(BYTE status)
{
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpTargetObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpTargetObj->X, lpTargetObj->Y) == true)
		{
			SendKnowledgeAbsorb(lpTargetObj->m_Index, status);
		}
	}
}

void CNixiesLakeBoss::DisableCountSkill()
{
	if (m_stIceBreathInfo.m_bAttack == false)
	{
		return;
	}

	m_stIceBreathInfo.Clear();
}

int CNixiesLakeBoss::SearchTarget(LPOBJ lpObj, int Distance)
{
	int tObjNum;
	int count = 0;

	while (true)
	{
		if (lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if (ObjectMaxRange(tObjNum) != FALSE)
			{
				if (lpObj->VpPlayer2[count].type == OBJ_USER)
				{
					if (gObjCalDistance(lpObj, &gObj[tObjNum]) <= Distance)	// dump 140463A30: no Live check
					{
						return tObjNum;
					}
				}
			}
		}

		count++;

		if (count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}

	return -1;
}

void CNixiesLakeBoss::SetRefillLifeDelay()
{
	m_dwRefillLifeDelay = GetTickCount64() + 4000;
}

BOOL CNixiesLakeBoss::ChkRefillLifeDelay()
{
	if (m_dwRefillLifeDelay == 0)
	{
		return FALSE;
	}

	if (m_dwRefillLifeDelay > GetTickCount64())
	{
		return FALSE;
	}

	return TRUE;
}

void CNixiesLakeBoss::SendIceBoomMagicSquarePos(int aIndex, BYTE status, BYTE index, BYTE x, BYTE y)
{
	_tagPMSG_SEND_ICE_BOOM_POS pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x05;
	pMsg.btStatus = status;
	pMsg.btIndex = index;
	pMsg.btPosX = x;
	pMsg.btPosY = y;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CNixiesLakeBoss::SendDevilIceMagicSquarePos(int aIndex, BYTE status, _stMagicSquarePos *squarePos)
{
	_tagPMSG_SEND_DEVILICE_MAGIC_SQUARE_POS pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x06;
	pMsg.btStatus = status;
	pMsg.btPosX1 = squarePos[0].m_btPosX;
	pMsg.btPosY1 = squarePos[0].m_btPosY;
	pMsg.btPosX2 = squarePos[1].m_btPosX;
	pMsg.btPosY2 = squarePos[1].m_btPosY;
	pMsg.btPosX3 = squarePos[2].m_btPosX;
	pMsg.btPosY3 = squarePos[2].m_btPosY;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CNixiesLakeBoss::SendIceBreathDir(int aIndex, BYTE status, WORD TargetIndex, BYTE x, BYTE y)
{
	_tagPMSG_SEND_ICE_BREATH_DIR pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x07;
	pMsg.btState = status;
	pMsg.wTargetIndex = TargetIndex;
	pMsg.btTargetX = x;
	pMsg.btTargetY = y;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CNixiesLakeBoss::SendKnowledgeAbsorb(int aIndex, BYTE status)
{
	_tagPMSG_SEND_KNOWLEDGEABSORBINFO pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x76;
	pMsg.h.subcode = 0x08;
	pMsg.btStatus = status;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CNixiesLakeBoss::RecvSendIceBreathAttack(LPPMSG_ICE_BREATH_ATTACK lpMsg, int nTargetIndex)
{
	if (m_stIceBreathInfo.m_bAttack == false)
	{
		return;
	}

	if (ObjectMaxRange(nTargetIndex) == FALSE)
	{
		return;
	}

	if (ObjectMaxRange(lpMsg->wAttackerIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpBossObj = &gObj[lpMsg->wAttackerIndex];
	LPOBJ lpTargetObj = &gObj[nTargetIndex];

	if (lpBossObj->Class != 746)
	{
		return;
	}

	if (lpTargetObj->MapNumber != MAP_INDEX_NIXIES_LAKE)
	{
		return;
	}

	if (g_NixiesLakeBossZone.IsBossZone(lpTargetObj->X, lpTargetObj->Y) == false)
	{
		return;
	}

	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_FREEZE) == FALSE)
	{
		gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FREEZE, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, 60);
		g_Log.Add("[NixiesBoss][ApplyDebuff] Moving Speed Down. Target : [%d][%s]", lpTargetObj->m_Index, lpTargetObj->Name);
	}

	gObjAttack(lpBossObj, lpTargetObj, NULL, 0, 0, 0, 0, 0, 0);

	IOCP.DataSend(nTargetIndex, (LPBYTE)lpMsg, lpMsg->h.size);
	GSProtocol.MsgSendV2(lpTargetObj, (LPBYTE)lpMsg, lpMsg->h.size);

	if (lpTargetObj->Life <= 0 || lpTargetObj->Live == FALSE)
	{
		int NewTarget = SearchTarget(lpBossObj, 15);

		if (NewTarget > -1)
		{
			NotifyIceBreathDir(ICE_BREATH_CHANGE_TARGET, &gObj[NewTarget]);
		}

		else
		{
			NotifyIceBreathDir(ICE_BREATH_END, 0);
			m_stIceBreathInfo.Clear();
		}
	}
}
