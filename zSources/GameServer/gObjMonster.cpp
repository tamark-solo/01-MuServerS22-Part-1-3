//////////////////////////////////////////////////////////////////////
// gObjMonster.cpp
#include "stdafx.h"
#include "RealmItemDrop.h"
#include "CharacterItemDrop.h"
#include "MapMoveNpc.h"
#include "HideAndSeek.h"
#include "ConfusionStone.h"
#include "MonsterSoul.h"
#include "CoreMagriffi.h"
#include "Ferea.h"
#include "GodOfDarkness.h"
#include "NixiesLake.h"
#include "Labyrinth.h"
#include "CustomQuest.h"
#include "ClassQuestZone.h"
#include "InstanceSystem.h"
#include "NoticeSystem.h"
#include "EvoMon.h"
#include "MapServerManager.h"
#include "MonsterDropCondition.h"
#include "GameServer.h"
#include "gObjMonster.h"
#include "PathSystem.h"
#include "MonsterSetBase.h"
#include "GameMain.h"
#include "winutil.h"
#include "BattleSoccerManager.h"
#include "Mercenary.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "BloodCastle.h"
#include "KalimaGate.h"
#include "MonsterHerd.h"
#include "CrywolfSync.h"
#include "TMonsterSkillManager.h"
#include "ChaosCastle.h"
#include "QuestInfo.h"
#include "DevilSquare.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "ImperialGuardian.h"
#include "CastleSiege.h"
#include "LifeStone.h"
#include "Raklion.h"
#include "DoppelGanger.h"
#include "ItemSocketOptionSystem.h"
#include "CashShop.h"
#include "ItemDropControl.h"
#include "configread.h"
#include "PentagramSystem.h"
#include "ObjUseSkill.h"
#include "MapAttribute.h"
#include "GensSystem.h"
#include "NewPVP.h"
#include "MonsterKillCount.h"
#include "MineSystem.h"
#include "BagManager.h"
#include "SendNPCInfo.h"
#include "ChaosCastleFinal.h"
#include "MuRummyMng.h"
#include "LargeRand.h"
#include "VipSys.h"
#include "AcheronGuardianEvent.h"
#include "ItemOptionTypeMng.h"
#include "BonusEvent.h"
#include "Kanturu.h"
#include "EledoradoEvent.h"
#include "EventMonSetBase.h"
#include "MonsterRegenSystem.h"
#include "BlessingBoxEvent.h"
#include "AnniversaryEvent.h"
#include "DevilSquareNormal.h"
#include "EventMapPoint.h"

// GS-N 0.99.60T 0x0040EC50
//	GS-N	1.00.18	JPN	0x004129D0	-	Completed

CQeustNpcTeleport gQeustNpcTeleport("Marlon");	// line : 91
CQeustNpcTeleport gQuestExpNpcTeleport("Zyro");

bool g_bActiveUrukTrap = false;	// dump 0x140D6D7FB

// ---------------------------------------------------------------------------------------------
// S22: Lord Silvester (673) boss room in Uruk Mountain (map 100). When the boss engages
// (gObjMonsterBaseAct 14042BE1F) six rectangles around the room get the block attribute (4),
// the users standing there are pushed out and C1 46 goes to map 100. 60 s after the block, with
// nobody left in the boss viewport, the room is opened again (14042B842); also on the boss
// regen (140425B95) and death (140428B7D). Users entering map 100 get the state (140684268).
// ---------------------------------------------------------------------------------------------
bool g_bUrukBossRoomBlocked = false;	// dump 0x140D6D7FC
ULONGLONG g_ui64UrukBossRoomBlockTime = 0;	// dump 0x140D6E670: GetTickCount64 of the block

// dump 14042CC70 / 14042CF80 loops and the 14042D120 packet constants: x1, y1, x2, y2
static const BYTE s_UrukBossRoomRect[6][4] =
{
	{ 119, 93, 122, 95 },
	{ 131, 95, 134, 97 },
	{ 149, 107, 151, 110 },
	{ 140, 129, 142, 132 },
	{ 122, 128, 124, 131 },
	{ 110, 118, 112, 122 },
};

// dump 0x1409CC258: point every rectangle pushes the users away from
static const BYTE s_UrukBossRoomCenter[6][2] = { { 120, 94 }, { 132, 96 }, { 150, 108 }, { 141, 131 }, { 123, 129 }, { 111, 120 } };

// dump 0x1409CC230: place used when the 8 directions are all blocked
static const BYTE s_UrukBossRoomExit[6][2] = { { 120, 92 }, { 135, 94 }, { 152, 108 }, { 143, 131 }, { 121, 130 }, { 108, 121 } };

#pragma pack(push, 1)
// C1 46, 31 bytes (dump 14042D120 / 14042D230)
struct PMSG_URUK_BOSSROOM_ATTR
{
	PBMSG_HEAD h;
	BYTE btType;	// 3: 0
	BYTE btMapAttr;	// 4: 4 (block)
	BYTE btMapSetType;	// 5: 0 = set, 1 = clear
	BYTE btCount;	// 6: 6 rectangles
	BYTE btRect[6][4];	// 7: x1, y1, x2, y2
};
#pragma pack(pop)
static_assert(sizeof(PMSG_URUK_BOSSROOM_ATTR) == 31, "PMSG_URUK_BOSSROOM_ATTR size");

static void UrukBossRoomMakeAttrMsg(PMSG_URUK_BOSSROOM_ATTR & pMsg, bool bBlocked)
{
	PHeadSetB((LPBYTE)&pMsg, 0x46, sizeof(pMsg));
	pMsg.btType = 0;
	pMsg.btMapAttr = 4;
	pMsg.btMapSetType = (bBlocked == true) ? 0 : 1;
	pMsg.btCount = 6;
	memcpy(pMsg.btRect, s_UrukBossRoomRect, sizeof(pMsg.btRect));
}

// dump 14042D120: state of the room to every user in map 100
void GCUrukBossRoomAttrSend(bool bBlocked)
{
	PMSG_URUK_BOSSROOM_ATTR pMsg;
	UrukBossRoomMakeAttrMsg(pMsg, bBlocked);

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].MapNumber == MAP_INDEX_URUK_MOUNTAIN && gObj[n].Connected > PLAYER_LOGGED)
		{
			IOCP.DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}

// dump 14042D230: current state of the room to one user (arrival in map 100, gObjStateSetCreate 140684268)
void GCUrukBossRoomAttrSendUser(int aIndex)
{
	PMSG_URUK_BOSSROOM_ATTR pMsg;
	UrukBossRoomMakeAttrMsg(pMsg, g_bUrukBossRoomBlocked);

	if (gObj[aIndex].Connected > PLAYER_LOGGED)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

// dump 14042D590: rectangle that contains (x, y), -1 = none
int gObjUrukBossRoomGetRect(int x, int y)
{
	for (int i = 0; i < 6; i++)
	{
		if (x >= s_UrukBossRoomRect[i][0] && x <= s_UrukBossRoomRect[i][2] && y >= s_UrukBossRoomRect[i][1] && y <= s_UrukBossRoomRect[i][3])
		{
			return i;
		}
	}

	return -1;
}

// dump 14042D2F0: moves every object of map 100 standing in a blocked rectangle 2 cells away from it
void gObjUrukBossRoomPushOut()
{
	for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->MapNumber != MAP_INDEX_URUK_MOUNTAIN || lpObj->Connected <= PLAYER_LOGGED)
		{
			continue;
		}

		int iRect = gObjUrukBossRoomGetRect(lpObj->X, lpObj->Y);

		if (iRect <= -1)
		{
			continue;
		}

		BYTE btX = (BYTE)lpObj->X;
		BYTE btY = (BYTE)lpObj->Y;
		BYTE btDir = GetPathPacketDirPos(btX - s_UrukBossRoomCenter[iRect][0], btY - s_UrukBossRoomCenter[iRect][1]) * 2;
		BYTE btNewX = btX + RoadPathTable[btDir] * 2;
		BYTE btNewY = btY + RoadPathTable[btDir + 1] * 2;
		int iTry = 0;

		// 1, 4, 8, 16: safe zone, block, no move, no ground
		while ((MapC[MAP_INDEX_URUK_MOUNTAIN].GetAttr(btNewX, btNewY) & 0x1D) != 0)
		{
			btDir += 2;

			if (btDir >= 16)
			{
				btDir -= 16;
			}

			if (++iTry >= 8)
			{
				btNewX = s_UrukBossRoomExit[iRect][0];
				btNewY = s_UrukBossRoomExit[iRect][1];
				break;
			}

			// the steps add up from the last tried cell, as in the dump
			btNewX += RoadPathTable[btDir] * 2;
			btNewY += RoadPathTable[btDir + 1] * 2;
		}

		// dump bug: 14042D479 sends the cell tried before the free one (the own blocked cell when the
		// first one is free); fixed to the free cell that was found
		PMSG_POSISTION_SET pMove;

		pMove.h.c = 0xC1;
		pMove.h.headcode = C2S_POSITION_SET;
		pMove.h.size = sizeof(pMove);
		pMove.X = btNewX;
		pMove.Y = btNewY;

		lpObj->m_Rest = 0;
		MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
		MapC[lpObj->MapNumber].SetStandAttr(btNewX, btNewY);
		lpObj->m_OldX = btNewX;
		lpObj->m_OldY = btNewY;
		GSProtocol.RecvPositionSetProc(&pMove, lpObj->m_Index);

		if (lpObj->Type == OBJ_USER)
		{
			lpObj->PathCount = 0;
		}
	}
}

// dump 14042CC70: blocks the room
void gObjUrukBossRoomBlock()
{
	bool bObjInside = false;

	if (MapC[MAP_INDEX_URUK_MOUNTAIN].m_attrbuf == NULL)	// terrain .att not loaded
	{
		return;
	}

	for (int i = 0; i < 6; i++)
	{
		for (int x = s_UrukBossRoomRect[i][0]; x <= s_UrukBossRoomRect[i][2]; x++)
		{
			for (int y = s_UrukBossRoomRect[i][1]; y <= s_UrukBossRoomRect[i][3]; y++)
			{
				MapC[MAP_INDEX_URUK_MOUNTAIN].m_attrbuf[(y << 8) + x] |= 4;

				if ((MapC[MAP_INDEX_URUK_MOUNTAIN].GetAttr(x, y) & 2) != 0)
				{
					bObjInside = true;
				}
			}
		}
	}

	if (bObjInside == true)
	{
		gObjUrukBossRoomPushOut();
	}

	GCUrukBossRoomAttrSend(true);
	g_bUrukBossRoomBlocked = true;
	g_ui64UrukBossRoomBlockTime = GetTickCount64();
}

// dump 14042CF80: opens the room
void gObjUrukBossRoomUnblock()
{
	if (MapC[MAP_INDEX_URUK_MOUNTAIN].m_attrbuf == NULL)	// terrain .att not loaded
	{
		return;
	}

	for (int i = 0; i < 6; i++)
	{
		for (int x = s_UrukBossRoomRect[i][0]; x <= s_UrukBossRoomRect[i][2]; x++)
		{
			for (int y = s_UrukBossRoomRect[i][1]; y <= s_UrukBossRoomRect[i][3]; y++)
			{
				// dump bug: "&= 4" wipes the other bits of the cell and keeps the block; fixed to clear the block bit
				MapC[MAP_INDEX_URUK_MOUNTAIN].m_attrbuf[(y << 8) + x] &= ~4;
			}
		}
	}

	GCUrukBossRoomAttrSend(false);
	g_bUrukBossRoomBlocked = false;
}

// S22 IGC.GameServer_R_dump.exe sub_140425AB0: monster respawn and event-owner exclusions.
// S22 IGC.GameServer_R_dump.exe sub_140425AB0, including 140425DA8: regeneration writes its QWORD monotonic clock.
BOOL gObjMonsterRegen(LPOBJ lpObj)
{
	int map[3];

	map[0] = 0;
	map[1] = 2;
	map[2] = 3;

	gObjViewportListProtocolDestroy(lpObj);
	gObjViewportClose(lpObj);

	lpObj->m_ActState.Attack = 0;
	lpObj->m_ActState.EmotionCount = 0;
	lpObj->m_ActState.Escape = 0;
	lpObj->m_ActState.Move = 0;
	lpObj->m_ActState.Rest = 0;
	lpObj->m_ActState.Emotion = 0;
	lpObj->TargetNumber = -1;
	lpObj->NextActionTime = 5000;
	lpObj->PathStartEnd = 0;
	lpObj->PathCur = 0;
	lpObj->PathCount = 0;
	lpObj->m_nPhaseLordSilvester = 0;

	if (lpObj->Class == 673)
	{
		lpObj->m_iPentagramMainAttribute = 6;
		g_bActiveUrukTrap = false;
		g_Log.Add("[LORDSILVESTER] Create LoadSilvester : MAP(%d)/X(%d)/Y(%d)", lpObj->MapNumber, lpObj->X, lpObj->Y);
		gObjUrukBossRoomUnblock(); // dump gObjMonsterRegen 140425B95
	}
	else if (lpObj->Class == CORE_MAGRIFFI_CLASS)
	{
		lpObj->m_iPentagramMainAttribute = 6;
		lpObj->m_nCoreMagriffiRealIllusion = -1;
		lpObj->m_nCoreMagriffiFakeIllusion = -1;
		lpObj->m_bCoreMagriffiFirstBelowLife20Per = false;
		lpObj->m_enCoreMagriffiStatus = EN_CORE_MAGRIFFI_STATUS_NONE;
		g_Log.Add("[COREMAGRIFFI] Core magriffi boss monster, regen.(%d)(%d)", lpObj->m_Index, lpObj->Class);
	}

	if (lpObj->Class == 43)
	{
		lpObj->MapNumber = map[rand() % 3];

		if (gMSetBase.GetBoxPosition(lpObj->MapNumber, 10, 10, 240, 240, lpObj->X, lpObj->Y) == FALSE)
		{
			lpObj->Live = FALSE;
			lpObj->m_State = 4;
			lpObj->RegenTime = GetTickCount64();
			lpObj->DieRegen = TRUE;
			return FALSE;
		}

		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->MTX = lpObj->X;
		lpObj->MTY = lpObj->Y;
		lpObj->StartX = lpObj->X;
		lpObj->StartY = lpObj->Y;
	}

	else if (lpObj->m_bInvasionEventMonster == true && DragonEvent->IsDragonEventMonster(lpObj->Class) == true)
	{
		gObjDel(lpObj->m_Index);
		return FALSE;
	}

	else if (lpObj->m_bInvasionEventMonster == true && AttackEvent->IsAttackEventMonster(lpObj->Class) == true)
	{
		gObjDel(lpObj->m_Index);
		return FALSE;
	}

	else if (lpObj->m_bInvasionEventMonster == true && gEledoradoEvent.IsEledoradoMonster(lpObj->Class) == true)
	{
		gObjDel(lpObj->m_Index);
		return FALSE;
	}

	else if ((lpObj->m_Attribute < 51) ? FALSE : (lpObj->m_Attribute > 58) ? FALSE : TRUE)
	{
		lpObj->Live = TRUE;
		lpObj->DieRegen = FALSE;
		CreateFrustrum(lpObj->X, lpObj->Y, lpObj->m_Index);
		gObjClearViewport(lpObj);
		gObjViewportListCreate(lpObj->m_Index);
		gObjViewportListProtocolCreate(lpObj);
		return FALSE;
	}

	else if (lpObj->Class == 460 || lpObj->Class == 461 || lpObj->Class == 462) // Season 4.5 addon
	{
		if (g_Raklion.GetRaklionState() != RAKLION_STATE_END) // dump 1404264C8: dead until the regen after the end of Raklion
		{
			lpObj->Live = FALSE;
			lpObj->m_State = 4;
			lpObj->RegenTime = GetTickCount64();
			lpObj->DieRegen = TRUE;
			return FALSE;
		}
	}
	else if (lpObj->Class == 459) // Season 4.5 addon
	{
		if (g_Raklion.GetRaklionState() != RAKLION_STATE_STANDBY || g_Raklion.GetRaklionState() != RAKLION_STATE_READY)
		{
			lpObj->Live = FALSE;
			lpObj->m_State = 4;
			lpObj->RegenTime = GetTickCount64();
			lpObj->DieRegen = TRUE;
			return FALSE;
		}
	}
	// S22 140425D2E..140425D54: registered God of Darkness summons are removed by their owner.
	else if (lpObj->Class >= GOD_OF_DARKNESS_SUMMON_BEAST_FIRST && lpObj->Class <= GOD_OF_DARKNESS_SUMMON_BEAST_LAST &&
			 g_GodOfDarkness.IsSummonMonster(lpObj->m_Index) == true)
	{
		if (g_GodOfDarkness.DeleteSummonMonster(lpObj->m_Index) == true)
		{
			return FALSE;
		}
	}
	else if ((lpObj->Class == 457 && lpObj->MapNumber == MAP_INDEX_HATCHERY) || (lpObj->Class == 458 && lpObj->MapNumber == MAP_INDEX_HATCHERY)) // Season 4.5 addon
	{
		lpObj->Live = FALSE;
		lpObj->m_State = 4;
		lpObj->RegenTime = GetTickCount64();
		lpObj->DieRegen = TRUE;
		return FALSE;
	}

	else if (lpObj->Class >= 504 && lpObj->Class <= 521)
	{
		return FALSE;
	}

	else if (lpObj->Class >= 523 && lpObj->Class <= 528)
	{
		return FALSE;
	}

	else if (lpObj->Class >= 586 && lpObj->Class <= 602 && g_ArcaBattle.IsArcaBattleServer())
	{
		return FALSE;
	}

	else if (lpObj->Class >= 627 && lpObj->Class <= 641 && g_ArcaBattle.IsArcaBattleServer())
	{
		return FALSE;
	}

	else if (lpObj->Class >= 658 && lpObj->Class <= 668)
	{
		return FALSE;
	}

	else if (lpObj->Class >= 678 && lpObj->Class <= 680)
	{
		return FALSE;
	}

	else if (lpObj->Class >= 733 && lpObj->Class <= 735) // Ferea crystal ball / dark knight / boss
	{
		return FALSE;
	}

	else if (lpObj->Class >= 730 && lpObj->Class <= 738 && lpObj->MapNumber == MAP_INDEX_FEREA && g_FereaBossZone.IsFereaBossZone(lpObj->X, lpObj->Y) == true)
	{
		return FALSE;
	}

	// S22 140425E93..140425E9B: the Labyrinth owns its Goblin lifetime.
	else if (lpObj->Class == MONSTER_LABYRINTH_GOBLIN)
	{
		return FALSE;
	}

	// S22 140425EA1..140425ECC: these events own their monster lifecycle.
	else if (lpObj->MapNumber == MAP_INDEX_DEVILSQUARE_FINAL ||
			 (lpObj->MapNumber >= MAP_INDEX_TORMENTED_SQUARE_BATTLE1 && lpObj->MapNumber <= MAP_INDEX_TORMENTED_SQUARE_BATTLE4) ||
			 lpObj->MapNumber == MAP_INDEX_BOSS_BATTLE)
	{
		return FALSE;
	}

	else if (g_EvoMonRenewal.IsAnyEvolutionMonster(lpObj->Class) == true) // EvoMon: regens where it died while awakening
	{
		if (lpObj->m_btEvoMonState != EVOMON_STATE_LEVELUP)
		{
			if (lpObj->m_btEvoMonState == EVOMON_STATE_SPECIAL_MONSTER || g_EvoMonRenewal.CheckAvailableRegenTime(lpObj->Class) == false)
			{
				return FALSE;
			}

			if (lpObj->m_btEvoMonState == EVOMON_STATE_KILLED && gMSetBase.GetPosition(lpObj->m_PosNum, lpObj->MapNumber, lpObj->X, lpObj->Y) == FALSE)
			{
				lpObj->Live = FALSE;
				lpObj->m_State = 4;
				lpObj->RegenTime = GetTickCount64();
				lpObj->DieRegen = TRUE;
				return FALSE;
			}
		}

		lpObj->MTX = lpObj->X;
		lpObj->MTY = lpObj->Y;
		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->StartX = lpObj->X;
		lpObj->StartY = lpObj->Y;
		lpObj->PathStartEnd = 0;
		// S22 14042623E..140426443: only an awakening writes the owner/stat logs before entering the field.
		if (lpObj->m_btEvoMonState == EVOMON_STATE_LEVELUP)
		{
			LPOBJ lpAuthUser = g_EvoMonRenewal.GetAuthUserObject(lpObj);

			if (lpAuthUser != NULL)
			{
				g_Log.Add("[EvoMonRenewal][REGEN_EVOMON][%s][%s](%d:%d:%d) - EvoMon(%d)(%d)(%d)(%d:%d:%d)(%s)",
						  lpAuthUser->AccountID, lpAuthUser->Name, lpAuthUser->MapNumber, lpAuthUser->X, lpAuthUser->Y,
						  lpObj->m_Index, lpObj->Class, lpObj->m_wEvoMonLevel, lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->m_szEvoMonAuthUserName);
				g_Log.Add("[EvoMonRenewal][%s][%s] Regen EvolutionMonster Stat Info. (%d)(%d)(%d)[HP:%d, Power:%d, Defense:%d]",
						  lpAuthUser->AccountID, lpAuthUser->Name, lpObj->m_Index, lpObj->Class, lpObj->m_wEvoMonLevel, (int)lpObj->Life, lpObj->m_AttackDamageMax, lpObj->m_Defense);
			}
			else
			{
				g_Log.Add("[EvoMonRenewal][REGEN_EVOMON] EvoMon(%d)(%d)(%d)(%d:%d:%d)(%s)",
						  lpObj->m_Index, lpObj->Class, lpObj->m_wEvoMonLevel, lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->m_szEvoMonAuthUserName);
				g_Log.Add("[EvoMonRenewal] Regen EvolutionMonster Stat Info. (%d)(%d)(%d)[HP:%d, Power:%d, Defense:%d]",
						  lpObj->m_Index, lpObj->Class, lpObj->m_wEvoMonLevel, (int)lpObj->Life, lpObj->m_AttackDamageMax, lpObj->m_Defense);
			}
		}

		lpObj->m_btEvoMonState = EVOMON_STATE_INFIELD;

		if (g_EvoMonRenewal.IsSpecialEvolutionMonster(lpObj->Class) == true) // golden EvoMon emerged
		{
			GS_GDReqMapSvrMsgMultiCastLang(g_MapServerManager.GetMapSvrGroup(), 732, lpObj->m_szEvoMonAuthUserName);
		}
	}

	else if (BC_MAP_RANGE(lpObj->MapNumber))
	{
		int iBridgeIndex = g_BloodCastle.GetBridgeIndex(lpObj->MapNumber);
		BLOODCASTLE_MONSTER_POSITION* lpPos = g_BloodCastle.GetMonsterPosData(lpObj->m_PosNum, iBridgeIndex, lpObj->Class);

		g_Log.Add("[Blood Castle][Bug Tracker] (%d) Regen Monster (Class:%d) (Index:%d) (PosNum:%d) (lpPos:%d)",
				  iBridgeIndex + 1, lpObj->Class, lpObj->m_Index, lpObj->m_PosNum, lpPos != nullptr ? true : false);

		if (lpPos == nullptr)
		{
			g_Log.AddC(TColor::Red, "[Blood Castle][Error] lpPos == nullptr (%d) (%d) (%d)", lpObj->m_PosNum, iBridgeIndex, lpObj->Class);
			return FALSE;
		}

		g_BloodCastle.GetPosition(lpPos, lpObj->MapNumber, lpObj->X, lpObj->Y);
		lpObj->MTX = lpObj->X;
		lpObj->MTY = lpObj->Y;
		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->StartX = lpObj->X;
		lpObj->StartY = lpObj->Y;
	}

	else if (DS_MAP_RANGE(lpObj->MapNumber))
	{
		g_DevilSquare.GetPosition(lpObj->m_PosNum, lpObj->m_bDevilSquareIndex, lpObj->MapNumber, lpObj->X, lpObj->Y);
		lpObj->MTX = lpObj->X;
		lpObj->MTY = lpObj->Y;
		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->StartX = lpObj->X;
		lpObj->StartY = lpObj->Y;
	}

	else if (g_MineSystem.IsTwinkle(lpObj->Class) == TRUE)
	{
		lpObj->MTX = lpObj->X;
		lpObj->MTY = lpObj->Y;
		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->StartX = lpObj->X;
		lpObj->StartY = lpObj->Y;
	}

	// dump 140425F63..140425FBF: the Illusion Temple (League / Renewal) monsters regen where they are (created dead by SetMonster,
	// revived by RegenMonster when a relic is taken)
	else if (IT_MAP_RANGE(lpObj->MapNumber) || ITL_MAP_RANGE(lpObj->MapNumber))
	{
		lpObj->MTX = lpObj->X;
		lpObj->MTY = lpObj->Y;
		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->StartX = lpObj->X;
		lpObj->StartY = lpObj->Y;
	}

	else if (gEventMSetBase.IsEventMonster(lpObj->m_Index) == true)
	{
		gEventMSetBase.RegenMonster(lpObj->m_Index);
	}

	else if (gMSetBase.GetPosition(lpObj->m_PosNum, lpObj->MapNumber, lpObj->X, lpObj->Y) == FALSE)
	{
		if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && lpObj->m_Attribute == 62)
		{
			BYTE cX = lpObj->X;
			BYTE cY = lpObj->Y;

			if (gObjGetRandomFreeLocation(lpObj->MapNumber, (BYTE&)cX, (BYTE&)cY, 5, 5, 30) == 0)
			{
				return FALSE;
			}
			else
			{
				lpObj->X = cX;
				lpObj->Y = cY;
			}
		}
		else
		{
			lpObj->Live = FALSE;
			lpObj->m_State = 4;
			lpObj->RegenTime = GetTickCount64();
			lpObj->DieRegen = TRUE;
			return FALSE;
		}
	}
	else
	{
		lpObj->MTX = lpObj->X;
		lpObj->MTY = lpObj->Y;
		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->StartX = lpObj->X;
		lpObj->StartY = lpObj->Y;
		int iPentagramMainAttribute = 0;

		if (IsLabyrinthInstanceMap(lpObj->MapNumber) == false && Is4thQuestInstanceMap(lpObj->MapNumber) == false) // dump 1404260D7
		{
			gMSetBase.GetPentagramMainAttribute(lpObj->m_PosNum, &iPentagramMainAttribute);
		}

		if (iPentagramMainAttribute)
		{
			lpObj->m_iPentagramMainAttribute = iPentagramMainAttribute;
		}
	}

	gObjMonsterHitDamageInit(lpObj);
	lpObj->MonsterMoneyDrop = 0; // dump 1404264E1: the zen of the last death is not kept

	if (IsLabyrinthInstanceMap(lpObj->MapNumber) == true || Is4thQuestInstanceMap(lpObj->MapNumber) == true) // dump 1404264E7: no Crywolf benefit in these instances
	{
	}

	else if (lpObj->MapNumber == MAP_INDEX_CRYWOLF_FIRSTZONE && g_CrywolfSync.GetCrywolfState() >= 2 && g_CrywolfSync.GetCrywolfState() <= 5) // Crywolf
	{
	}

	// dump 140426531: the Crywolf HP benefit skips the evolution monsters (CEvolutionMonsterRenewal 1403F0C60 / 1403F0C90),
	// their HP comes from the EvoMon level
	else if (g_CrywolfSync.GetOccupationState() == 0 && g_CrywolfSync.GetApplyBenefit() == TRUE &&
			 g_EvoMonRenewal.IsEvolutionMonster(lpObj->Class) == false && g_EvoMonRenewal.IsSpecialEvolutionMonster(lpObj->Class) == false)
	{
		lpObj->Life = (lpObj->m_iScriptMaxLife * g_CrywolfSync.GetMonHPBenefitRate()) / 100;
		lpObj->MaxLife = (lpObj->m_iScriptMaxLife * g_CrywolfSync.GetMonHPBenefitRate()) / 100;
	}

	if (lpObj->m_iPentagramMainAttribute == 6) // dump 14042659C: after the attribute of the set base table
	{
		switch (rand() % 5)
		{
			case 0:
				lpObj->m_iPentagramMainAttribute = EL_FIRE;
				break;
			case 1:
				lpObj->m_iPentagramMainAttribute = EL_WATER;
				break;
			case 2:
				lpObj->m_iPentagramMainAttribute = EL_EARTH;
				break;
			case 3:
				lpObj->m_iPentagramMainAttribute = EL_WIND;
				break;
			case 4:
				lpObj->m_iPentagramMainAttribute = EL_DARKNESS;
				break;
		}
	}

	if (lpObj->Class >= 605 && lpObj->Class <= 607)
	{
		g_MineSystem.SetTwinkleInfo(lpObj->m_Index);
	}

	if (g_NoticeSystem.IsMonsterSpawnNotice(lpObj) == true) // dump 140426635: Plugins\NoticeSystem.xml spawn notice
	{
		g_NoticeSystem.SendMonsterSpawnNotice(lpObj);
	}

	return TRUE;
}







int gObjMonsterViewportIsCharacter(LPOBJ lpObj)
{
	int tObjNum;

	for ( int n = 0; n<MaxViewportMonster ; n++ )
	{
		if ( lpObj->VpPlayer2[n].state  != 0 )
		{
			tObjNum = lpObj->VpPlayer2[n].number;

			if ( tObjNum == lpObj->TargetNumber ) 
			{
				return n;
			}
		}
	}

	return -1;
}






void gObjMonsterHitDamageInit(LPOBJ lpObj)
{
	for ( int i = 0; i< MAX_ST_HIT_DAMAGE ; i++ )
	{
		lpObj->sHD[i].number  = -1;
	}

	lpObj->sHDCount = 0;
}






int gObjMonsterHitDamageUserDel(LPOBJ lpObj)
{
	int delok = 0;
	int delindex = -1;

	for (int n = 0; n < MAX_ST_HIT_DAMAGE; n++)
	{
		if (lpObj->sHD[n].number >= 0)
		{
			delok = FALSE;

			if (gObjIsConnected(lpObj->sHD[n].number) == TRUE)
			{
				if ((GetTickCount64() - lpObj->sHD[n].LastHitTime) > 20000)	// dump 1404269B0
				{
					delok = TRUE;
				}

				if (gObj[lpObj->sHD[n].number].MapNumber != lpObj->MapNumber)
				{
					delok = TRUE;
				}
				else if (gObjCheckTileArea(lpObj->m_Index, gObj[lpObj->sHD[n].number].X, gObj[lpObj->sHD[n].number].Y, 20) == FALSE)
				{
					delok = TRUE;
				}
			}
			else
			{
				delok = TRUE;
			}

			if (delok == TRUE)
			{
				lpObj->sHD[n].number = -1;
				delindex = n;
				lpObj->sHDCount--;
			}

		}
	}

	return delindex;
}





// dump 140426A50: the damage recorded for all the attackers together is capped to MaxLife (a hit only records what is
// left of MaxLife after the recorded damage); i64RecordedDamage returns the damage this hit recorded
void gObjMonsterSetHitDamage(LPOBJ lpObj, int hit_player, INT64 hit_damage, INT64 & i64RecordedDamage)
{
	INT64 i64TotalDamage = 0;

	for (int n = 0; n < MAX_ST_HIT_DAMAGE; n++)
	{
		if ( lpObj->sHD[n].number >= 0 )
		{
			i64TotalDamage += lpObj->sHD[n].HitDamage;
		}
	}

	double dLeftLife = lpObj->MaxLife - (double)i64TotalDamage;
	int blank = -1;

	for (int n = 0; n < MAX_ST_HIT_DAMAGE; n++)
	{
		if ( lpObj->sHD[n].number >= 0 )
		{
			if ( lpObj->sHD[n].number == hit_player )
			{
				if ( (double)hit_damage > dLeftLife )	// dump 140426D21
				{
					hit_damage = (INT64)dLeftLife;

					if ( hit_damage < 0 )
					{
						hit_damage = 0;
					}
				}

				lpObj->sHD[n].HitDamage += hit_damage;
				lpObj->sHD[n].LastHitTime = GetTickCount64();

				if ( (double)lpObj->sHD[n].HitDamage > lpObj->MaxLife )
				{
					lpObj->sHD[n].HitDamage = (INT64)lpObj->MaxLife;
				}

				i64RecordedDamage = hit_damage;
				return;
			}
		}
		else if ( blank < 0 )
		{
			blank = n;
		}
	}

	if ( blank < 0 )
	{
		blank = gObjMonsterHitDamageUserDel(lpObj);
	}

	if ( blank >= 0 )
	{
		lpObj->sHD[blank].number = hit_player;
		lpObj->sHD[blank].HitDamage = hit_damage;

		if ( (double)hit_damage > dLeftLife )	// dump 140426E0A
		{
			lpObj->sHD[blank].HitDamage = (INT64)dLeftLife;

			if ( lpObj->sHD[blank].HitDamage < 0 )
			{
				lpObj->sHD[blank].HitDamage = 0;
			}
		}

		i64RecordedDamage = lpObj->sHD[blank].HitDamage;

		if ( (double)lpObj->sHD[blank].HitDamage > lpObj->MaxLife )
		{
			lpObj->sHD[blank].HitDamage = (INT64)lpObj->MaxLife;
		}

		lpObj->sHD[blank].LastHitTime = GetTickCount64();
		lpObj->sHDCount++;
	}
	else
	{
		g_Log.Add("error-L2 : Hit Damage Set error");
	}
}






// dump 140426EA0: only the attackers still connected
int gObjMonsterTopHitDamageUser(LPOBJ lpMonObj)
{
	INT64 MaxHitDamage = 0;
	int MaxHitDamageUser = -1;

	for ( int n=0;n<MAX_ST_HIT_DAMAGE;n++)
	{
		if ( lpMonObj->sHD[n].number >= 0 && gObjIsConnected(lpMonObj->sHD[n].number) == TRUE )
		{
			if ( lpMonObj->sHD[n].HitDamage > MaxHitDamage )
			{
				MaxHitDamage = lpMonObj->sHD[n].HitDamage;
				MaxHitDamageUser = lpMonObj->sHD[n].number;
			}
		}
	}

	return MaxHitDamageUser;
}







int	 gObjMonsterLastHitDamageUser(LPOBJ lpMonObj, int & hitindex)
{
	ULONGLONG LastHitTime = 0;
	int LastHitUser = -1;

	for ( int n=0;n<MAX_ST_HIT_DAMAGE;n++)
	{
		if ( lpMonObj->sHD[n].number >= 0 )
		{
			if ( lpMonObj->sHD[n].LastHitTime > LastHitTime )
			{
				LastHitTime = lpMonObj->sHD[n].LastHitTime;
				LastHitUser = lpMonObj->sHD[n].number;
				hitindex = n;
			}
		}
	}

	return LastHitUser;
}







// S22 IGC.GameServer_R_dump.exe sub_140427210: movement policies. Local group
// ownership/AllowMove and loaded-position checks avoid the original -1 access.
BOOL gObjMonsterMoveCheck(LPOBJ lpObj, int tx, int ty)
{
	#if(GAMESERVER_UPDATE>=2201)
	if ( lpObj->m_ActState.Emotion  == 1 )
	{
		return TRUE;
	}

	// dump 140427278: a MonsterSpawn_Group monster (group / slot of obj+0x1340 / +0x1344) of a group with AllowMove walks
	// freely (sub_1405496E0); it has no MonsterSetBase position, so the position checks below do not apply to it
	if (lpObj->m_nRegenGroupNumber >= 0 && lpObj->m_nRegenGroupSlot >= 0)
	{
		if (g_MonsterRegenSystem.IsGroupMonster(lpObj) == false)
		{
			return FALSE;
		}

		return (g_MonsterRegenSystem.IsAllowMove(lpObj->m_nRegenGroupNumber) == true) ? TRUE : FALSE;
	}

	if ( g_MapMoveNpc.IsMapMoveNpc(lpObj, false) == true )	// dump gObjMonsterMoveCheck
	{
		return FALSE;
	}

	if (IsNewYearMonster(lpObj->Class) == true && lpObj->m_PosNum < 0)
	{
		return TRUE;
	}

	if ((lpObj->Class >= 653 && lpObj->Class <= 657) && lpObj->m_PosNum < 0)
	{
		return TRUE;
	}

	if ((lpObj->Class >= 674 && lpObj->Class <= 677) && lpObj->m_PosNum < 0)
	{
		return TRUE;
	}

	if (g_DevilSquareNormal.IsGoblinMonster(lpObj->Class) == TRUE && lpObj->m_PosNum < 0)	// dump gObjMonsterMoveCheck: Chaos Goblin
	{
		return TRUE;
	}

	if (lpObj->m_bInvasionEventMonster == true && DragonEvent->IsDragonEventMonster(lpObj->Class) == true)
	{
		DRAGON_EVENT_INFO * lpPos = DragonEvent->GetMonsterPos(lpObj->Class);

		if (lpPos == NULL)
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));

		if (dis < 1 || dis > lpPos->m_Dis)
		{
			return FALSE;
		}

		return TRUE;
	}

	if (lpObj->m_bInvasionEventMonster == true && AttackEvent->IsAttackEventMonster(lpObj->Class) == true)
	{
		ATTACKEVENT_MONSTER_POS * lpPos = AttackEvent->GetMonsterPos(lpObj->Class);

		if (lpPos == NULL)
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));

		if (dis < 1 || dis > lpPos->m_Dis)
		{
			return FALSE;
		}

		return TRUE;
	}

	if (lpObj->m_bInvasionEventMonster == true && gEledoradoEvent.IsEledoradoMonster(lpObj->Class) == true)
	{
		ELEDORARO_MONSTER_POS * lpPos = gEledoradoEvent.GetMonsterPos(lpObj->Class);

		if (lpPos == NULL)
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));

		if (dis < 1 || dis > lpPos->m_Dis)
		{
			return FALSE;
		}

		return TRUE;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE && lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
	{
		if (lpObj->Class == 644 || lpObj->Class == 645)
		{
			if (g_ChaosCastleFinal.m_CCFMP[lpObj->m_PosNum].m_Dis < 1)
			{
				return FALSE;
			}

			tx -= lpObj->StartX;
			ty -= lpObj->StartY;

			int dis = sqrt(static_cast<float>(tx * tx + ty * ty));

			if (dis < 1 || dis > g_ChaosCastleFinal.m_CCFMP[lpObj->m_PosNum].m_Dis)
			{
				return FALSE;
			}

			return TRUE;
		}
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE && lpObj->MapNumber == MAP_INDEX_DEVILSQUARE_FINAL)
	{
		if (lpObj->m_PosNum == -1)
		{
			return FALSE;
		}

		if ( g_DevilSquareFinal.m_DSFMonsterRegenInfo[lpObj->m_PosNum].MonsterDis < 1 )
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));

		if ( dis > g_DevilSquareFinal.m_DSFMonsterRegenInfo[lpObj->m_PosNum].MonsterDis)
		{
			return FALSE;
		}
	}

	if (CC_MAP_RANGE(lpObj->MapNumber) == TRUE)
	{
		CHAOSCASTLE_MONSTER_POSITION * lpPos = g_ChaosCastle.GetMonsterPosData(lpObj->m_PosNum, lpObj->m_cChaosCastleIndex);

		if (lpPos == NULL)
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));
		
		if (dis < 1 || dis > lpPos->m_Dis)
		{
			return FALSE;
		}

		return TRUE;
	}

	if (DS_MAP_RANGE(lpObj->MapNumber) == TRUE)
	{
		DEVILSQUARE_MONSTER_POSITION * lpPos = g_DevilSquare.GetMonsterPosData(lpObj->m_PosNum, lpObj->m_bDevilSquareIndex);

		if (lpPos == NULL)
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));

		if (dis < 1 || dis > lpPos->m_Dis)
		{
			return FALSE;
		}

		return TRUE;
	}

	if (BC_MAP_RANGE(lpObj->MapNumber) == TRUE)
	{
		int iBridgeIndex = g_BloodCastle.GetBridgeIndex(lpObj->MapNumber);
		BLOODCASTLE_MONSTER_POSITION * lpPos = g_BloodCastle.GetMonsterPosData(lpObj->m_PosNum, iBridgeIndex, lpObj->Class);

		if (lpPos == NULL)
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));
		
		if (dis < 1 || dis > lpPos->m_Dis)
		{
			return FALSE;
		}

		return TRUE;
	}

	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE && (lpObj->MapNumber == MAP_INDEX_KANTURU_BOSS || lpObj->MapNumber == MAP_INDEX_HATCHERY) && lpObj->m_PosNum < 0)
	{
		if (lpObj->Class == 459 || lpObj->Class == 460 || lpObj->Class == 461 || lpObj->Class == 462)
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;
		int dis = sqrt(static_cast<float>(tx*tx + ty*ty));

		if (dis > 30)
		{
			g_Log.Add("[ KANTURU/RAKLION ][ Debug - m_PosNum ] Fail %s(Index:%d) X%d-Y%d -> X%d-Y%d(%d)",
				lpObj->Name, lpObj->Class, lpObj->StartX, lpObj->StartY, tx, ty, dis);
			return FALSE;
		}
	}

	if (gEventMSetBase.IsEventMonster(lpObj->m_Index) == true)
	{
		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));

		if (dis > gEventMSetBase.GetDistance(lpObj->m_Index))
		{
			return FALSE;
		}

		return TRUE;
	}

	else
	{
		// 1404277AF indexes the regular position table without checking -1.
		if (lpObj->m_PosNum < 0 || lpObj->m_PosNum >= gMSetBase.m_Count || gMSetBase.m_Mp == NULL)
		{
			return FALSE;
		}

		LPMONSTER_POSITION lpPos = &gMSetBase.m_Mp[lpObj->m_PosNum];

		if ( lpPos->m_Dis < 1 )
		{
			return FALSE;
		}

		tx -= lpObj->StartX;
		ty -= lpObj->StartY;

		int dis = sqrt(static_cast<float>(tx * tx + ty * ty));

		if ( dis > lpPos->m_Dis)
		{
			return FALSE;
		}	
	}

	return TRUE;
	#else
	return FALSE;
	#endif
}






BOOL gObjMonsterGetTargetPos(LPOBJ lpObj)
{
	int tpx;	// Target Player X
	int tpy;
	int mtx;	// Monster Target X
	int mty;
	int searchp = 0;
	int sn = 0;
	int searchcount = MAX_ROAD_PATH_TABLE/2-1;
	BYTE attr;
	BOOL result;
	LPOBJ lpTargetObj;

	if( lpObj->m_MoveRange == 0 && 
		(gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) == true ||
		 gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) == true ||
		 gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) == true ||
		 gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZE_2) == true ||
		 gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EARTH_BINDS) == true))
	{
		return FALSE;
	}

	if (!MAX_MAP_RANGE(lpObj->MapNumber))
	{
		return FALSE;
	}

	int tObjNum = lpObj->TargetNumber;

	if ( ObjectMaxRange(tObjNum) == FALSE )
	{
		return FALSE;
	}

	lpTargetObj = &gObj[tObjNum];

	if ( lpTargetObj->Teleport != 0 )
	{
		return FALSE;
	}

	int vpn = gObjMonsterViewportIsCharacter(lpObj);

	if ( vpn < 0 )
	{
		return FALSE;
	}
	
	tpx = lpTargetObj->X;
	mtx = tpx;
	tpy = lpTargetObj->Y;
	mty = tpy;
	int dis;

	if ( lpObj->m_AttackType >= 100 )
	{
		dis = lpObj->m_AttackRange + 2;
	}
	else
	{
		dis = lpObj->m_AttackRange;
	}

	if ( lpObj->X < mtx )
	{
		tpx -= dis;
	}

	if ( lpObj->X > mtx )
	{
		tpx += dis;
	}

	if ( lpObj->Y < mty )
	{
		tpy -= dis;
	}

	if ( lpObj->Y > mty )
	{
		tpy += dis;
	}

	searchp = GetPathPacketDirPos( (lpTargetObj->X - tpx), (lpTargetObj->Y - tpy) ) * 2;

	if ( MapC[lpObj->MapNumber].GetStandAttr(tpx, tpy) == 0 )
	{
		while ( searchcount-- )
		{
			mtx = lpTargetObj->X + RoadPathTable[searchp];
			mty = lpTargetObj->Y + RoadPathTable[1+searchp];
			attr = MapC[lpObj->MapNumber].GetAttr(mtx, mty);
			result = gObjMonsterMoveCheck(lpObj, mtx, mty);

			if ( lpObj->Class == 249 )
			{
				if ( (attr&2)!=2 && result == TRUE )
				{
					lpObj->MTX = mtx;
					lpObj->MTY = mty;
					return TRUE;
				}
			}
			else if ( (attr&1) != 1 && (attr&2) != 2 && (attr&4) != 4 && (attr&8) != 8 && result == TRUE )
			{
				lpObj->MTX = mtx;
				lpObj->MTY = mty;
				return TRUE;
			}

			searchp += 2;

			if ( searchp > MAX_ROAD_PATH_TABLE-1 )
			{
				searchp = 0;
			}
		}

		return FALSE;
	}

	attr = MapC[lpObj->MapNumber].GetAttr(tpx, tpy);
	result = gObjMonsterMoveCheck(lpObj, mtx, mty);

	if ( lpObj->Class == 249 )
	{
		if ( (attr&2)!=2 && result == TRUE )
		{
			lpObj->MTX = tpx;
			lpObj->MTY = tpy;
			return TRUE;
		}
	}
	else if ( (attr&1) != 1 && (attr&2) != 2 && (attr&4) != 4 && (attr&8) != 8 && result == TRUE )
	{
		lpObj->MTX = tpx;
		lpObj->MTY = tpy;
		return TRUE;
	}

	return FALSE;
}










// S22 IGC.GameServer_R_dump.exe sub_140427B60: native sixth argument selects one-tile owner following.
BOOL gObjGetTargetPos(LPOBJ lpObj, int sx, int sy, int &tx, int &ty, BOOL bNearTarget)
{
	int tpx; // Target Player X
	int tpy;
	int mtx; // Monster Target X
	int mty;
	int searchp = 0;
	int sn = 0;
	int searchcount = MAX_ROAD_PATH_TABLE / 2 - 1;
	BYTE attr;
	int dis;

	tpx = sx;
	mtx = tpx;
	tpy = sy;
	mty = tpy;

	if (!MAX_MAP_RANGE(lpObj->MapNumber))
	{
		return FALSE;
	}

	if (bNearTarget == TRUE)
	{
		dis = 1;
	}
	else if (lpObj->m_AttackType >= 100)
	{
		dis = lpObj->m_AttackRange + 2;
	}
	else
	{
		dis = lpObj->m_AttackRange;
	}

	if (lpObj->X < mtx)
	{
		tpx -= dis;
	}

	if (lpObj->X > mtx)
	{
		tpx += dis;
	}

	if (lpObj->Y < mty)
	{
		tpy -= dis;
	}

	if (lpObj->Y > mty)
	{
		tpy += dis;
	}

	searchp = GetPathPacketDirPos(sx - tpx, sy - tpy) * 2;

	if (MapC[lpObj->MapNumber].GetStandAttr(tpx, tpy) == 0)
	{
		while (searchcount--)
		{
			mtx = sx + RoadPathTable[searchp];
			mty = sy + RoadPathTable[1 + searchp];
			attr = MapC[lpObj->MapNumber].GetAttr(mtx, mty);

			if ((attr & 1) != 1 && (attr & 2) != 2 && (attr & 4) != 4 && (attr & 8) != 8)
			{
				tx = mtx;
				ty = mty;
				return TRUE;
			}

			searchp += 2;

			if (searchp > MAX_ROAD_PATH_TABLE - 1)
			{
				searchp = 0;
			}
		}

		return FALSE;
	}

	attr = MapC[lpObj->MapNumber].GetAttr(tpx, tpy);

	if (lpObj->m_Attribute >= 100)
	{
		if ((attr & 2) != 2 && (attr & 4) != 4 && (attr & 8) != 8)
		{
			tx = tpx;
			ty = tpy;
			return TRUE;
		}
	}
	else if ((attr & 1) != 1 && (attr & 2) != 2 && (attr & 4) != 4 && (attr & 8) != 8)
	{
		tx = tpx;
		ty = tpy;
		return TRUE;
	}

	return FALSE;
}











// S22 IGC.GameServer_R_dump.exe sub_140427D20: valid summon;707/918 may retarget,918 rejects user targets.
// Local correction validates the target index before storing or dereferencing it; the original always returns-1.
int gObjCallMonsterSetEnemy(LPOBJ lpObj, int Target)
{
	if (lpObj->Type != OBJ_USER || ObjectMaxRange(lpObj->m_RecallMon) == FALSE || ObjectMaxRange(Target) == FALSE)
	{
		return -1;
	}

	LPOBJ lpSummon = &gObj[lpObj->m_RecallMon];

	if (lpSummon->TargetNumber >= 0 && lpSummon->Class != 707 && lpSummon->Class != 918)
	{
		return -1;
	}

	if (lpSummon->Class == 918)
	{
		LPOBJ lpTarget = &gObj[Target];

		if (lpTarget->Type == OBJ_USER)
		{
			return -1;
		}
	}

	if (lpSummon->TargetNumber != Target)
	{
		lpSummon->TargetNumber = Target;
		lpSummon->m_ActState.EmotionCount = 30;
		lpSummon->m_ActState.Emotion = 1;
	}

	return -1;
}









// S22 IGC.GameServer_R_dump.exe sub_140427DD0: nearest eligible viewport candidate, strict distance tie, special classes and GM invisibility.
// Local correction validates the full candidate index before its one role binding; native only rejects negative indices.
int gObjMonsterSearchEnemy(LPOBJ lpObj, BYTE objtype)
{
	int iMinimumDistance = lpObj->m_ViewRange;
	int iTargetIndex = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		int iCandidateIndex = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(iCandidateIndex) == FALSE)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[iCandidateIndex];

		if (lpTarget->Type != objtype || lpTarget->Live == FALSE)
		{
			continue;
		}

		if ((lpTarget->Class >= 100 && lpTarget->Class < 110) || lpTarget->Class == 523 || lpTarget->Class == 689 || lpTarget->Class == 890 || lpTarget->Class == 962 || (lpTarget->Type == OBJ_MONSTER && lpTarget->m_RecallMon >= 0))
		{
			continue;
		}

		if (g_NewPVP.IsObserver(*lpTarget) == TRUE)
		{
			continue;
		}

		if ((lpTarget->Authority & 0x22) != 0)
		{
			if ((lpTarget->GameMaster & GM_MONSTERS_INVISIBLE) == GM_MONSTERS_INVISIBLE || gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_INVISABLE) == TRUE)
			{
				continue;
			}
		}

		if (lpTarget->Teleport != 0)
		{
			continue;
		}

		int iDistanceX = lpObj->X - lpTarget->X;
		int iDistanceY = lpObj->Y - lpTarget->Y;
		int iDistance = sqrt(static_cast<float>(iDistanceX * iDistanceX + iDistanceY * iDistanceY));
		lpObj->VpPlayer2[n].dis = iDistance;

		if (iDistance < iMinimumDistance)
		{
			iTargetIndex = iCandidateIndex;
			iMinimumDistance = iDistance;
		}
	}

	return iTargetIndex;
}






// S22 IGC.GameServer_R_dump.exe sub_140427FC0: PK/party penalty, Gens map exclusion, safe-zone exclusion and strict nearest distance.
// Local correction validates candidate indices before the single target binding; preserve the SDK map-range validation.
int gObjGuardSearchEnemy(LPOBJ lpObj)
{
	int n;
	int tx;
	int ty;
	int dis;
	int mindis = lpObj->m_ViewRange;
	int searchtarget = -1;
	int tObjNum;
	BYTE attr;

	if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber))
	{
		return -1;
	}

	for (n = 0; n < MaxViewportMonster; n++)
	{
		tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == TRUE)
		{
			LPOBJ lpTarget = &gObj[tObjNum];

			if (MAX_MAP_RANGE(lpTarget->MapNumber) == FALSE)
			{
				continue;
			}

			BOOL bEnableAttack = FALSE; // Season 2.5 add-on

			if (lpTarget->PartyNumber >= 0) // Season 2.5 add-on
			{
				if (gParty.GetPKPartyPenalty(lpTarget->PartyNumber) > 4)
				{
					bEnableAttack = TRUE;
				}
			}

			else if (lpTarget->m_PK_Level > 4)
			{
				bEnableAttack = TRUE;
			}

			if (lpTarget->Type == OBJ_USER)
			{
				if (bEnableAttack == TRUE) // Season 2.5 add-on
				{
					attr = MapC[lpTarget->MapNumber].GetAttr(lpTarget->X, lpTarget->Y);

					if ((attr & 1) != 1)
					{
						tx = lpObj->X - lpTarget->X;
						ty = lpObj->Y - lpTarget->Y;
						dis = sqrt(static_cast<float>(tx * tx + ty * ty));
						lpObj->VpPlayer2[n].dis = dis;

						if (dis < mindis)
						{
							searchtarget = tObjNum;
							mindis = dis;
						}
					}
				}
			}
		}
	}

	return searchtarget;
}
	




// S22 IGC.GameServer_R_dump.exe sub_140428170; selected debuff branches 140428E2E..140428E9A and 140428FF7..140429060.
// Restore the original Kundun death exception; local bounds bind each target/enemy only once.
void gObjMonsterStateProc(LPOBJ lpObj, int aMsgCode, int aIndex, int aMsgSubCode)
{
	if (lpObj == NULL)
	{
		return;
	}

	if (lpObj->m_iMonsterBattleDelay > 0)
	{
		if (aMsgCode == 1 && (lpObj->Class == MONSTER_BOSS_KUNDUN || lpObj->Class == MONSTER_ILLUSION_OF_GOLDEN_KUNDUN))
		{
			// S22 1404281B9..1404281DD: death still reaches the item-drop path.
			g_Log.Add("The Kundun has BattleDelayTime, but drop item!!!");
		}
		else
		{
			return;
		}
	}

	LPOBJ lpTarget = NULL;

	if (ObjectMaxRange(aIndex) != FALSE)
	{
		lpTarget = &gObj[aIndex];
	}

	if (g_DevilSquareNormal.IsGoblinMonster(lpObj->Class) == TRUE && aMsgCode == 0) // dump gObjMonsterStateProc: Chaos Goblin teleport by life
	{
		g_DevilSquareNormal.ChaosGoblinTeleport(lpObj, aIndex);
	}

	switch (aMsgCode)
	{
		case 0:
			if (lpTarget == NULL)
			{
				return;
			}

			if (lpObj->m_Attribute == 0)
			{
				return;
			}

			if (lpTarget->Live == FALSE || lpTarget->m_State != 2)
			{
				return;
			}

			if (lpObj->m_ActState.Emotion == 0)
			{
				lpObj->m_ActState.Emotion = 1;
				lpObj->m_ActState.EmotionCount = 10;
			}
			else if (lpObj->m_ActState.Emotion == 1)
			{
				lpObj->m_ActState.EmotionCount = 10;
			}

			if (lpObj->Class >= 504 && lpObj->Class <= 511 && lpObj->MaxLife * 0.3 >= lpObj->Life && gObjCheckUsedBuffEffect(lpObj, 81) == false)
			{
				CMagicInf cMagicInf;
				memset(&cMagicInf, 0x00, sizeof(cMagicInf));

				cMagicInf.m_Skill = 218;
				gObjUseSkill.SkillSwordPower(lpObj->m_Index, &cMagicInf, lpObj->m_Index);
				GSProtocol.GCUseMonsterSkillSend(lpObj, lpObj, 59);
				lpObj->m_ActState.Attack = 0;
				lpObj->m_ActState.Move = 0;
				lpObj->m_ActState.Emotion = 0;
				lpObj->NextActionTime = 1000;
			}

			if (lpObj->Class >= 504 && lpObj->Class <= 521)
			{
				g_ImperialGuardian.SetTargetMoveAllMonster(lpObj->m_nIGOwner, lpObj->m_nZoneIndex, aIndex);
			}

			if (lpObj->m_ActState.Attack == 0 && lpObj->PathStartEnd == 0)
			{
				if (ObjectMaxRange(aIndex))
				{
					int map = lpTarget->MapNumber;
					BYTE attr;
					int dis = gObjCalDistance(lpObj, lpTarget);
					int range;

					if (lpObj->m_AttackType >= 100)
					{
						range = lpObj->m_AttackRange + 2;
					}
					else
					{
						range = lpObj->m_AttackRange;
					}

					if (dis <= range)
					{
						if (lpTarget->m_RecallMon >= 0)
						{
							if (lpObj->m_RecallMon >= 0)
							{
								if (lpTarget->Type == OBJ_MONSTER)
								{
									lpObj->TargetNumber = aIndex;
								}
							}
							else
							{
								lpObj->TargetNumber = aIndex;
							}
						}
						else if ((rand() % 100) < 90)
						{
							if (lpObj->m_RecallMon >= 0)
							{
								if (lpTarget->Type == OBJ_MONSTER)
								{
									lpObj->TargetNumber = aIndex;
								}
							}
							else
							{
								lpObj->TargetNumber = aIndex;
							}
						}
					}
					else
					{
						if (IMPERIAL_MAP_RANGE(lpObj->MapNumber) == TRUE &&
							lpObj->Class >= 504 && lpObj->Class <= 521)
						{
							g_ImperialGuardian.SetTargetMoveAllMonster(lpObj->m_nIGOwner, lpObj->m_nZoneIndex, aIndex);
						}

						else
						{
							BYTE wall = 0;

							if (MAX_MAP_RANGE(map) == FALSE)
							{
								g_Log.AddC(TColor::Red, "[ERROR] map is out of range %s %d", __FILE__, __LINE__);
								return;
							}

							wall = MapC[map].CheckWall2(lpObj->X, lpObj->Y, lpTarget->X, lpTarget->Y);

							if (wall == 1)
							{
								attr = MapC[map].GetAttr(lpTarget->X, lpTarget->Y);

								if ((attr & 1) != 1)
								{
									if (lpObj->TargetNumber < 0)
									{
										lpObj->TargetNumber = aIndex;
									}
								}
							}
						}
					}

					if (lpObj->m_bIsInMonsterHerd != false && lpObj->TargetNumber == aIndex)
					{
						if (lpObj->m_lpMonsterHerd)
						{
							lpObj->m_lpMonsterHerd->BeenAttacked(lpObj, lpTarget);
						}
					}
				}
			}
			else
			{
				if ((rand() % 2) == 1 && lpObj->PathStartEnd == 0)
				{
					int IndexEnemy = lpObj->TargetNumber;
					if (ObjectMaxRange(IndexEnemy))
					{
						LPOBJ lpEnemy = &gObj[IndexEnemy];
						int EnemyMap = lpEnemy->MapNumber;

						int enemydis = gObjCalDistance(lpObj, lpTarget);
						int range;

						if (lpObj->m_AttackType >= 100)
						{
							range = lpObj->m_AttackRange + 2;
						}
						else
						{
							range = lpObj->m_AttackRange;
						}

						if (enemydis <= range)
						{
							lpObj->m_ActState.Attack = 1;
							lpObj->TargetNumber = aIndex;
						}
						else
						{
							if (MapC[EnemyMap].CheckWall2(lpObj->X, lpObj->Y, lpEnemy->X, lpEnemy->Y) == 1)
							{
								lpObj->m_ActState.Attack = 1;
								lpObj->TargetNumber = aIndex;
							}
						}
					}
				}
				else
				{
					int MaxLife = lpObj->MaxLife;
					MaxLife >>= 1;

					if (MaxLife > lpObj->Life)
					{
						if (lpObj->m_Attribute != 2)
						{
							lpObj->m_ActState.Emotion = 2;
							lpObj->m_ActState.EmotionCount = 2;
						}
					}
				}
			}
			break;

		case 1:
			if (lpTarget == NULL)
			{
				return;
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				if (lpObj->m_btCsNpcType)
				{
					switch (lpObj->m_btCsNpcType)
					{
						case 1:
							g_CastleSiege.DelNPC(lpObj->m_Index, lpObj->Class, lpObj->m_iCsNpcExistVal, TRUE);
							break;
						case 2:
							g_CastleSiege.DelNPC(lpObj->m_Index, lpObj->Class, lpObj->m_iCsNpcExistVal, FALSE);
							break;
						case 3:
							g_CastleSiege.DelNPC(lpObj->m_Index, lpObj->Class, lpObj->m_iCsNpcExistVal, FALSE);
							break;
					}

					if (lpObj->Class == 287 || lpObj->Class == 286)
					{
						g_CsNPC_Mercenary.DeleteMercenary(lpObj->m_Index);
					}

					if (lpObj->Class == 278)
					{
						g_CsNPC_LifeStone.DeleteLifeStone(lpObj->m_Index);
					}

					gObjDel(lpObj->m_Index);
				}
			}

			if (KALIMA_MAP_RANGE(lpObj->MapNumber))
			{
				if (lpObj->Class == 161 || lpObj->Class == 181 || lpObj->Class == 189 || lpObj->Class == 197 || lpObj->Class == 267)
				{
					g_KalimaGate.CreateKalimaGate2(aIndex, lpObj->MapNumber, lpObj->X, lpObj->Y);
				}
			}

			// dump 1404289B8..140428BB3: the kill effects of every monster, then the drop (MainItemDropControl, which also runs
			// NoDropControl / EventItemBagDrop); the 9.5 gObjMonsterDieGiveItem mixed them, so the hack tool penalty or a quest /
			// bag drop also stopped the quests, the season pass and the hunting record
			{
				LPOBJ lpKiller = lpTarget;

				// 1404289CC: every monster (the 9.5 port only 409..412); the areas of the 4th and 5th class count at the kill (gObjLifeCheck)
				if (IsInstanceSystemServer() == FALSE || (Is4thQuestInstanceMap(lpObj->MapNumber) == false && Is5thQuestInstanceMap(lpObj->MapNumber) == false))
				{
					g_QuestInfo.AddMonsterKillCount(lpObj);
				}

				if (lpKiller->Type == OBJ_USER)
				{
					if (g_MuQuest.MonsterItemDrop(lpKiller, lpObj) == false) // 1404289E5
					{
						g_QuestInfo.MonsterItemDrop(lpObj); // 1404289F1: the drop of the main drop is not stopped
					}

					g_HuntingRecord.AddMonsterKillCount(lpKiller->m_Index, lpObj->m_Index); // 140428A0A
				}

				lpObj->m_ActState.Emotion = 0; // 140428A0F

				g_KillCountMng.CheckMonsterKillCount(lpObj->Class, lpKiller);
				g_CashShop.AddGPMonster(lpObj);
				g_GuideQuest.MonsterKill(lpKiller->m_Index, lpObj->m_Index); // 1402E3F20
				g_MuQuest.Event(lpKiller->m_Index, lpObj->m_Index, MUQUEST_KIND_KILL_MONSTER, 0);
				g_MuQuest.Event(lpKiller->m_Index, lpObj->m_Index, MUQUEST_KIND_KILL_ON_MAP, 0);
				g_AnniversaryEvent.AddProgress(lpKiller->m_Index, lpObj->m_Index, ANNIVERSARY_OBJ_KILL_MONSTER, -1);
				g_CustomQuest.MonsterKill(lpKiller, lpObj);												// 1402D6C10
				g_BlessingBoxEvent.MonsterDie(lpObj, lpKiller);											// 1402C2DA0
				g_SeasonPassMng.MissionProgress(lpKiller->m_Index, SEASONPASS_MISSION_KILL_MONSTER, 1); // 140428AAB

				if (lpKiller->Type == OBJ_USER)
				{
					g_HuntPointSystem.MonsterKill(lpKiller->m_Index); // 1402CB950
				}

				g_MonsterSoul.MonsterDie(lpKiller, lpObj); // 1404555B0
				// the labyrinth kill mission and the 4th / 5th class quest kills are counted in gObjLifeCheck (dump 140671D63..140671E0F)

				if (DG_MAP_RANGE(lpKiller->MapNumber)) // 140428AE3: the Doppelganger kill count and kill points of the killer
				{
					g_DoppelGanger.AddKillCount(lpKiller); // 140428AFA (1403AD910): room / party of the killer (the 9.5 port counted it in gObjLifeCheck with the dead monster)

					if (lpObj->Type == OBJ_MONSTER)
					{
						g_EventMapPoint.AddUserPoint(lpKiller, g_EventMapPoint.GetPoint(EVENTMAP_PNT_DG_MONSTERKILL), "Dopple][MobKill");
					}
				}

				if (lpObj->Class == 673)
				{
					g_bActiveUrukTrap = false;
					gObjUrukBossRoomUnblock(); // dump gObjMonsterStateProc 140428B7D
				}

				g_MonsterDropCondition.MonsterDie(lpObj);				// Monster_DropCondition.xml extra drop (dump 140428B85, the top hitter)
				g_SeasonPassMng.MonsterDie(lpObj);						// dump gObjMonsterStateProc 140428B8D: Mastery Horn Crystal of the top hitter
				g_RealmItemDrop.MonsterDie(lpObj);						// dump gObjMonsterStateProc -> 140282190
				g_CharacterItemDrop.MonsterDie(lpObj);					// dump gObjMonsterStateProc -> 14009BD50
				g_ItemDropControl.MainItemDropControl(lpObj, lpKiller); // 140428BB3

				if (lpObj->Class >= 678 && lpObj->Class <= 680)
				{
					g_Log.Add("[LORDSILVESTER]Kill %s INDEX:%d, X(%d)/Y(%d)", lpObj->Name, lpObj->Class, lpObj->X, lpObj->Y);
				}

				if (lpObj->Class == 735) // crystal ball destroyed: the Lord of Ferea comes
				{
					g_FereaBossZone.SummonBoss();
				}

				if (lpObj->Class == 733)
				{
					g_FereaBoss.DieDarkKnight();
				}

				if (lpObj->Class == 734)
				{
					g_FereaBossZone.DieBoss(lpKiller);
				}

				if (lpObj->Class == NIXIES_RESTRICT_STONE_CLASS)
				{
					g_NixiesLakeBoss.RemoveRestrictStone(lpObj);
				}

				if (lpObj->Class == NIXIES_BOSS_CLASS)
				{
					g_NixiesLakeBoss.DieNixiesBoss();
				}

				lpObj->NextActionTime = 500; // 140428C69

				if (lpObj->m_RecallMon >= 0 && lpObj->Class != 707) // 140428C74: not for 707
				{
					gObjMonsterCallKill(lpObj->m_RecallMon);
				}

				if (BC_MAP_RANGE(lpObj->MapNumber) != FALSE && lpObj->Type >= OBJ_MONSTER)
				{
					int iBridgeIndex = g_BloodCastle.GetBridgeIndex(lpObj->MapNumber); // season3 add-on
					g_BloodCastle.KillMonsterProc(iBridgeIndex, lpObj);
				}
			}

			break;

		case 2:
			if (lpTarget == NULL)
			{
				return;
			}

			if (lpTarget->Live != FALSE)
			{
				if (BC_MAP_RANGE(lpTarget->MapNumber) == FALSE)
				{
					if (lpTarget->Class != 131 || (((lpObj->Class - 132) < 0) ? FALSE : ((lpObj->Class - 132) > 2) ? FALSE
																												   : TRUE) == FALSE)
					{
						gObjBackSpring(lpObj, lpTarget);
					}
				}
			}

			break;

		case 3:
			lpObj->TargetNumber = -1;
			lpObj->LastAttackerID = -1;
			lpObj->m_ActState.Emotion = 0;
			lpObj->m_ActState.Attack = 0;
			lpObj->m_ActState.Move = 0;
			lpObj->NextActionTime = 1000;
			break;

		case 4:
			lpObj->m_ActState.Emotion = 3;
			lpObj->m_ActState.EmotionCount = 1;
			break;

		case 5:
			gObjMemFree(lpObj->m_Index);
			break;

		case 6:
			if (lpTarget == NULL)
			{
				return;
			}

			if (lpTarget->Live != FALSE)
			{
				gObjBackSpring2(lpObj, lpTarget, 2);
			}

			break;

		case 7:
			if (lpTarget == NULL)
			{
				return;
			}

			if (lpTarget->Live != FALSE)
			{
				gObjBackSpring2(lpObj, lpTarget, 3);
			}
			break;

		case 55:
			if (lpTarget == NULL)
			{
				return;
			}

			gObjAttack(lpObj, lpTarget, NULL, FALSE, 0, 0, FALSE, 0, 0);
			break;

		case 56:
			if (lpTarget == NULL)
			{
				return;
			}

			{

				if (gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_POISON) == FALSE)
				{
					if (retResistance(lpTarget, 1) == 0)
					{
						lpTarget->lpAttackObj = lpObj;
						gObjAddBuffEffect(lpTarget, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, 3, 0, 0, aMsgSubCode, lpObj->m_Index, 0);
					}
				}
			}
			break;

		case 57:
			if (lpTarget == NULL)
			{
				return;
			}

			{
				gObjBackSpring2(lpTarget, lpObj, aMsgSubCode);
			}
			break;

		case 50:
			if (lpTarget == NULL)
			{
				return;
			}

			{
				if (lpObj->Class == 533)
				{
					CMagicInf* lpMagic = gObjGetMagicSearch(lpObj, aMsgSubCode);
					gObjAttack(lpObj, lpTarget, lpMagic, 0, 1, 0, 0, 0, 0);
				}

				else
				{
					if (lpObj->Live == TRUE)
					{
						CMagicInf* lpMagic = gObjGetMagicSearch(lpObj, aMsgSubCode);
						gObjAttack(lpObj, lpTarget, lpMagic, 0, 1, 0, 0, 0, 0);
					}
				}
			}
			break;

		case 62:
			if (lpTarget == NULL)
			{
				return;
			}

			{
				int nDamage = 20 * lpTarget->MaxLife / 100;
				gObjAttack(lpObj, lpTarget, 0, 0, 0, nDamage, 0, 0, 0);
			}
			break;

		case 64: // EvoMon disappear action done: leave the viewports
			if (g_EvoMonRenewal.IsAnyEvolutionMonster(lpObj->Class) == true)
			{
				gObjViewportListProtocolDestroy(lpObj);
				gObjViewportClose(lpObj);
			}
			break;

		case 65: // delayed ice dot (MSE 0x17)
			if (lpTarget == NULL)
			{
				return;
			}

			{

				if (gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_FREEZE_2) == FALSE && retResistance(lpTarget, R_ICE) == 0)
				{
					lpTarget->lpAttackObj = lpObj;
					gObjAddBuffEffect(lpTarget, BUFFTYPE_FREEZE_2, EFFECTTYPE_ICE_DMG_TICK, 3, 0, 0, aMsgSubCode, lpObj->m_Index, 0);
				}
			}
			break;

		case 67: // Core Magriffy / illusion comes along
			lpObj->Live = TRUE;
			lpObj->m_State = 1;
			gObjAddBuffEffect(lpObj, BUFFTYPE_NARS_CLONE, 0, 0, 0, 0, 5);
			break;

		case 68: // Core Magriffy disappears while the illusions are out
			lpObj->Live = FALSE;
			lpObj->m_State = 16;
			gObjViewportClose(lpObj);
			gObjViewportListDestroy(lpObj->m_Index);
			break;

		case 69:
			GSProtocol.GCUseMonsterSkillSend(lpObj, lpObj, aMsgSubCode);
			break;

		case 70: // fake illusion killed: berserk
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->m_Index, 32, -1, NULL);
			gObjAddBuffEffect(lpObj, BUFFTYPE_NARS_BERSERKER, 0, 0, 0, 0, -10);
			break;

		case 72: // Roar of Lord
			g_FereaBoss.RoarofLord(lpObj);
			break;

		case 74: // Nix Ice Boom
			g_NixiesLakeBoss.IceBoomAttackDamage(lpObj);
			break;

		case 75: // Nix Devil Ice
			g_NixiesLakeBoss.DevilIceAttackDamage(lpObj);
			break;

		case 66: // EvoMon awakening effect
			if (lpObj->Live == TRUE)
			{
				if (lpObj->Class == 704)
				{
					gObjAddBuffEffect(lpObj, BUFFTYPE_EVOMON_SUCCESS, 0, 0, 0, 0, 10);
				}
				else if (lpObj->Class == 705)
				{
					gObjAddBuffEffect(lpObj, BUFFTYPE_EVOMON_FAILED, 0, 0, 0, 0, 10);
				}
			}
			break;
	}
}




// S22 IGC.GameServer_R_dump.exe sub_1404292C0..140429C64: complete monster action dispatch.
// Local bounds correction; shared action clocks and their producers use the QWORD contract.
// S22 IGC.GameServer_R_dump.exe sub_1404292C0, 14042930E..14042935A: QWORD current clock, action duration and extra delay.
void gObjMonsterProcess(LPOBJ lpObj)
{
	gObjMsgProc(lpObj);

	if (lpObj->Live == FALSE)
	{
		return;
	}

	if (lpObj->m_iMonsterBattleDelay > 0)
	{
		lpObj->m_iMonsterBattleDelay--;
	}

	DWORD dwEarly = (g_ConfigRead.data.common.PathSystem == true) ? 50 : 0; // dump 14042931C: PathSystem acts up to 50 ms early

	if ((GetTickCount64() + dwEarly - lpObj->CurActionTime) < (lpObj->NextActionTime + lpObj->DelayActionTime))
	{
		return;
	}

	lpObj->CurActionTime = GetTickCount64();

	if (g_MapMoveNpc.IsMapMoveNpc(lpObj, true) == true) // dump 1404292C0: shouts its text, no AI
	{
		return;
	}

	if (lpObj->m_btNpcType == NPC_TYPES::NPC_SHOP) // dump 1404292C0 (obj+3904 == 1): SpeakTexts of ShopList.xml
	{
		g_ShopMng.NpcSpeakProc(lpObj);
	}

	if (BC_MAP_RANGE(lpObj->MapNumber) != FALSE)
	{
		if (lpObj->Class == 131 || ((lpObj->Class - 132 < 0) ? FALSE : (lpObj->Class - 132 > 2) ? FALSE : TRUE) != FALSE)
		{
			return;
		}
	}

	if ((lpObj->Class >= 460 && lpObj->Class <= 462) && lpObj->MapNumber == 58)
	{
		return;
	}

	if (((lpObj->m_Attribute < 51) ? FALSE : (lpObj->m_Attribute > 58) ? FALSE : TRUE) != FALSE)
	{
		if (lpObj->m_Attribute == 58)
		{
			g_KalimaGate.KalimaGateAct2(lpObj->m_Index);
			return;
		}

		g_KalimaGate.KalimaGateAct(lpObj->m_Index);
		return;
	}

	if (lpObj->Class == 734)
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE) == TRUE)
		{
			if (lpObj->VPCount2 >= 1 || g_FereaBossZone.ChkBossZonePlayer() == true)
			{
				g_FereaBoss.RefillLife(lpObj);
			}
			else
			{
				gObjRemoveBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE);
				gObjRemoveBuffEffect(lpObj, BUFFTYPE_MONSTER_MELEE_IMMUNE);
				g_FereaBossZone.FailBossBattles();
				gObjDel(lpObj->m_Index);
			}

			return;
		}

		if (g_FereaBoss.FereaBossSkillRun(lpObj) == true)
		{
			return;
		}
	}

	if (lpObj->Class == NIXIES_BOSS_CLASS)
	{
		if (g_NixiesLakeBossZone.GetBossZoneState() == NIX_BOSS_ZONE_STATUS_OPEN)
		{
			if (g_NixiesLakeBossZone.ChkBossZonePlayer() == true)
			{
				g_NixiesLakeBossZone.SetBossZoneState(NIX_BOSS_ZONE_STATUS_PREOCCUPY);
			}

			return;
		}

		if (g_NixiesLakeBossZone.GetBossZoneState() == NIX_BOSS_ZONE_STATUS_NO_REGEN)
		{
			return;
		}

		if (lpObj->VPCount < 1) // nobody around: heal after 4 s, fail without users in the zone
		{
			if (g_NixiesLakeBoss.ChkRefillLifeDelay() == TRUE)
			{
				if (g_NixiesLakeBossZone.ChkBossZonePlayer() == true)
				{
					g_NixiesLakeBoss.RefillLife(lpObj);
					g_NixiesLakeBoss.DisableCountSkill();
				}
				else
				{
					g_NixiesLakeBoss.FailBossBattles(lpObj);
				}
			}

			return;
		}

		g_NixiesLakeBoss.SetRefillLifeDelay();

		if (g_NixiesLakeBoss.NixiesBossSkillRun(lpObj) == true)
		{
			return;
		}
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		if (lpObj->Class == 283)
		{
			return;
		}
		else if (lpObj->Class == 288)
		{
			return;
		}
		else if (lpObj->Class == 278)
		{
			return;
		}
	}

	if (lpObj->Class == 689)
	{
		if (g_bActiveUrukTrap == false)
		{
			return;
		}

		gObjMonsterTrapAct(lpObj);
	}
	else if ((lpObj->Class >= 100 && lpObj->Class <= 110) || lpObj->Class == 523)
	{
		gObjMonsterTrapAct(lpObj);
	}
	else if (lpObj->Class == 200)
	{
		int ground;
		int team = gCheckGoal(lpObj->X, lpObj->Y, ground);

		if (team >= 0)
		{
			gObjMonsterRegen(lpObj);
			gBattleSoccerScoreUpdate(ground, team);
			return;
		}
	}

	else if (lpObj->Class == 523)
	{
		gObjMonsterTrapAct(lpObj);
	}

	else if (lpObj->Class >= 524 && lpObj->Class <= 528)
	{
		return;
	}

	else if (lpObj->Class >= 504 && lpObj->Class <= 521)
	{
		g_ImperialGuardian.MonsterBaseAct(lpObj);
	}

	else if (lpObj->Class >= 598 && lpObj->Class <= 602)
	{
		return;
	}

	else if (lpObj->Class >= 627 && lpObj->Class <= 631)
	{
		return;
	}

	else if (lpObj->Class == MONSTER_PARALYZE_BARRIER || lpObj->Class == MONSTER_FEREA_CRYSTAL_ORB || lpObj->Class == NIXIES_RESTRICT_STONE_CLASS ||
			 lpObj->Class == MONSTER_WEAKNESS_FIELD || lpObj->Class == MONSTER_INNOVATION_FIELD || lpObj->Class == MONSTER_ELITE_ZONE_FLAG ||
			 lpObj->Class == MONSTER_POISON_MAGIC_CIRCLE || lpObj->Class == MONSTER_BLEEDING_MAGIC_CIRCLE || lpObj->Class == MONSTER_CHILLING_MAGIC_CIRCLE ||
			 lpObj->Class == MONSTER_ANGEL_HOMUNCULUS || lpObj->Class == CONFUSION_STONE_CLASS || lpObj->Class == MONSTER_LUGARD_PROTECTION_FIELD)
	{
		return;
	}

	else
	{
		if (lpObj->Class == 287 || lpObj->Class == 286)
		{
			g_CsNPC_Mercenary.MercenaryAct(lpObj->m_Index);
		}

		if (lpObj->Type == OBJ_MONSTER && DG_MAP_RANGE(lpObj->MapNumber))
		{
			g_DoppelGanger.CheckDoppelgangerMonsterPos(lpObj);
		}

		if (lpObj->m_bIsInMonsterHerd != false)
		{
			if (lpObj->m_lpMonsterHerd != NULL)
			{
				lpObj->m_lpMonsterHerd->MonsterBaseAct(lpObj);
			}
		}
		else
		{
			gObjMonsterBaseAct(lpObj);
		}
	}

	if (lpObj->m_Attribute == 100)
	{
		if (ObjectMaxRange(lpObj->m_RecallMon) == TRUE)
		{
			LPOBJ lpOwner = &gObj[lpObj->m_RecallMon];
			BOOL Success = FALSE;

			if (lpObj->MapNumber != lpOwner->MapNumber)
			{
				Success = TRUE;
			}

			if (gObjCalDistance(lpOwner, lpObj) > 14)
			{
				Success = TRUE;
			}

			if (Success == TRUE)
			{
				gObjTeleportMagicUse(lpObj->m_Index, (BYTE)(lpOwner->X + 1), lpOwner->Y);
				lpObj->MapNumber = lpOwner->MapNumber;

				return;
			}
		}
	}

	if (lpObj->m_ActState.Move != 0)
	{
		if (PathFindMoveMsgSend(lpObj) == TRUE)
		{
			lpObj->m_ActState.Move = (DWORD)0;
		}

		lpObj->m_ActState.Move = (DWORD)0;

		return;
	}

	if (lpObj->m_ActState.Attack == 1)
	{
		if (lpObj->Connected == PLAYER_PLAYING && lpObj->Type == OBJ_MONSTER && lpObj->Class == 459)
		{
			return;
		}
		int iTargetNumber = lpObj->TargetNumber;
		LPOBJ lpTarget = NULL;

		if (ObjectMaxRange(iTargetNumber) == TRUE)
		{
			lpTarget = &gObj[iTargetNumber];
		}

		if (TMonsterSkillManager::CheckMonsterSkill(lpObj->Class))
		{
			BOOL bEnableAttack = TRUE;

			if (lpTarget == NULL)
			{
				bEnableAttack = FALSE;
			}

			else if (lpTarget->Live == FALSE || lpTarget->Teleport != 0)
			{
				bEnableAttack = FALSE;
			}

			else if (lpTarget->Connected <= PLAYER_LOGGED || lpTarget->CloseCount != -1)
			{
				bEnableAttack = FALSE;
			}

			if (bEnableAttack == FALSE)
			{
				lpObj->TargetNumber = -1;
				lpObj->m_ActState.Emotion = 0;
				lpObj->m_ActState.Attack = 0;
				lpObj->m_ActState.Move = 0;
				lpObj->NextActionTime = 1000;
				return;
			}

			// dump 1404298E5 / 1403F3540: an EvoMon uses its skill above the base level of the map, a plain attack otherwise
			if (g_EvoMonRenewal.IsEvolutionMonster(lpObj->Class) == true || g_EvoMonRenewal.IsSpecialEvolutionMonster(lpObj->Class) == true)
			{
				if (lpObj->m_wEvoMonLevel > g_EvoMonRenewal.GetEvolutionMonsterBaseLevel(lpObj, lpObj->MapNumber))
				{
					TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTargetNumber, 0, -1, NULL);
				}
				else
				{
					GSProtocol.GCActionSend(lpObj, 120, lpObj->m_Index, iTargetNumber);
					gObjAttack(lpObj, lpTarget, NULL, FALSE, 0, 0, FALSE, 0, 0);
				}

				lpObj->m_ActState.Attack = 0;
				return;
			}

			if (lpObj->Class == CORE_MAGRIFFI_CLASS)
			{
				g_CoreMagriffi.CoreMagriffiAttack(lpObj);
				lpObj->m_ActState.Attack = 0;
				return;
			}

			if (lpObj->Class == 734)
			{
				g_FereaBoss.Attack(lpObj);
				lpObj->m_ActState.Attack = 0;
				return;
			}

			if (lpObj->Class == NIXIES_BOSS_CLASS)
			{
				g_NixiesLakeBoss.NixAttack(lpObj);
				lpObj->m_ActState.Attack = 0;
				return;
			}

			if (lpObj->Class == 763) // Cent of the 4th class quest (dump 140084A00)
			{
				g_4thClassQuest.CentAttack(lpObj);
				lpObj->m_ActState.Attack = 0;
				return;
			}

			if (lpObj->Class == 923) // dump 140429983: one of its first two skills
			{
				TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTargetNumber, 0, rand() % 2, NULL);
				lpObj->m_ActState.Attack = 0;
				return;
			}

			if (lpObj->Class == 937 || lpObj->Class == 938) // dump 1404299D2 / 140099D20: 5th class quest monsters, only in their area
			{
				if (g_5thClassQuest.GetMonsterArea(lpObj->m_Index) != NULL && gObjIsConnected(iTargetNumber) == TRUE)
				{
					TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTargetNumber, 0, -1, NULL);
				}

				lpObj->m_ActState.Attack = 0;
				return;
			}

			if (rand() % 4 == 0 && lpObj->Class != 504)
			{
				GSProtocol.GCActionSend(lpObj, 120, lpObj->m_Index, iTargetNumber);
				gObjAttack(lpObj, lpTarget, NULL, FALSE, 0, 0, FALSE, 0, 0);
			}
			else
			{
				TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTargetNumber, 0, -1, NULL);
			}

			lpObj->m_ActState.Attack = 0;
		}
		else
		{
			if (iTargetNumber >= 0 && lpTarget == NULL)
			{
				lpObj->TargetNumber = -1;
				lpObj->m_ActState.Emotion = 0;
				lpObj->m_ActState.Attack = 0;
				lpObj->m_ActState.Move = 0;
				lpObj->NextActionTime = 1000;
				return;
			}

			int AttackType = lpObj->m_AttackType;
			int lc6 = 0;

			if (AttackType >= 100)
			{
				if ((rand() % 5) == 0)
				{
					AttackType -= 100;
					lc6 = TRUE;
				}
				else
				{
					AttackType = 0;
				}
			}

			if (g_DoppelGanger.IsHerdMonster(lpObj->Class) == true || lpObj->Class == 918) // dump 140429AFD
			{
				lc6 = FALSE;
			}

			if (lc6 != FALSE || lpObj->m_AttackType == 50)
			{

				if (lpTarget != NULL)
				{
					if (lpTarget->Connected > PLAYER_LOGGED && lpTarget->CloseCount == -1)
					{
						if (lpTarget->Live == FALSE)
						{
							lpObj->TargetNumber = -1;
							lpObj->m_ActState.Emotion = 0;
							lpObj->m_ActState.Attack = 0;
							lpObj->m_ActState.Move = 0;
							lpObj->NextActionTime = 1000;
						}
						else if (lpTarget->Teleport == 0) // if is not dead
						{
							gObjMonsterMagicAttack(lpObj, -1);

							if (lpObj->Type == OBJ_MONSTER)
							{
								if (lpObj->m_bIsInMonsterHerd != false)
								{
									if (lpObj->m_lpMonsterHerd != NULL)
									{
										lpObj->m_lpMonsterHerd->MonsterAttackAction(lpObj, lpTarget);
									}
								}
							}
						}
					}
					else
					{
						lpObj->TargetNumber = -1;
						lpObj->m_ActState.Emotion = 0;
						lpObj->m_ActState.Attack = 0;
						lpObj->m_ActState.Move = 0;
						lpObj->NextActionTime = 1000;
					}
				}
			}
			else
			{

				if (lpTarget != NULL)
				{
					if (lpTarget->Connected > PLAYER_LOGGED && lpTarget->CloseCount == -1)
					{
						if (lpTarget->Live == FALSE)
						{
							lpObj->TargetNumber = -1;
							lpObj->m_ActState.Emotion = 0;
							lpObj->m_ActState.Attack = 0;
							lpObj->m_ActState.Move = 0;
							lpObj->NextActionTime = 1000;
						}
						else if (lpTarget->Teleport == 0)
						{
							gObjMonsterAttack(lpObj, lpTarget);

							if (lpObj->Type == OBJ_MONSTER)
							{
								if (lpObj->m_bIsInMonsterHerd != false)
								{
									if (lpObj->m_lpMonsterHerd != NULL)
									{
										lpObj->m_lpMonsterHerd->MonsterAttackAction(lpObj, lpTarget);
									}
								}
							}
						}
					}
					else
					{
						lpObj->TargetNumber = -1;
						lpObj->m_ActState.Emotion = 0;
						lpObj->m_ActState.Attack = 0;
						lpObj->m_ActState.Move = 0;
						lpObj->NextActionTime = 1000;
					}
				}
			}

			lpObj->m_ActState.Attack = 0;
		}
	}
}

// dump 140429C70: the duration magic 0 on the target, then the users of the viewport within 6 (all of them for 77 / 275 / 657 /
// 919) take the attack of the skill 0 (CGBeattackRecv, or gObjMonsterBeattackRecv for the bosses); the S22 monsters (class over
// 988) also show the targets (C1 41:35)
void gObjMonsterMagicAttack(LPOBJ lpObj, int iMonsterClass)
{
	int tObjNum;
	int count = 0;
	PMSG_BEATTACK_COUNT pCount;
	PMSG_BEATTACK pAttack;
	BYTE AttackSendBuff[256];
	int ASBOfs = 0;
	PMSG_DURATION_MAGIC_RECV pDuration;
	WORD wTargets[MAX_VIEWPORT];
	int iTargetCount = 0;

	memset(&pDuration, 0, sizeof(pDuration));
	pDuration.MagicNumberH = 0;
	pDuration.MagicNumberL = 0;
	pDuration.Dir = 0;
	pDuration.X = lpObj->X;
	pDuration.Y = lpObj->Y;
	pDuration.NumberH = SET_NUMBERH(lpObj->TargetNumber);	// 140429CE5
	pDuration.NumberL = SET_NUMBERL(lpObj->TargetNumber);

	GSProtocol.CGDurationMagicRecv((LPBYTE)&pDuration, lpObj->m_Index);

	memset(&pCount, 0, sizeof(pCount));
	memset(&pAttack, 0, sizeof(pAttack));
	pCount.h.c = 0xC1;
	pCount.h.headcode = 0xDF;
	pCount.h.size = 0;
	pCount.MagicNumberH = 0;
	pCount.MagicNumberL = 0;
	pCount.Count = 0;
	pCount.X = lpObj->X;
	pCount.Y = lpObj->Y;
	ASBOfs = sizeof(pCount);

	while ( true )
	{
		if ( lpObj->VpPlayer2[count].state )
		{
			if ( lpObj->VpPlayer2[count].type == OBJ_USER )
			{
				tObjNum = lpObj->VpPlayer2[count].number;

				if ( tObjNum >= 0 )
				{
					// 140429D5A: Phoenix of Darkness 77, Kundun 275, 657 and 919 hit the whole viewport
					if ( lpObj->Class == 77 || lpObj->Class == 275 || lpObj->Class == 657 || lpObj->Class == 919 || gObjCalDistance(lpObj, &gObj[tObjNum]) <= 6 )
					{
						pAttack.NumberH = SET_NUMBERH(tObjNum);
						pAttack.NumberL = SET_NUMBERL(tObjNum);
						memcpy(&AttackSendBuff[ASBOfs], &pAttack, sizeof(pAttack));
						ASBOfs+= sizeof(pAttack);
						pCount.Count++;
						wTargets[iTargetCount++] = tObjNum;
					}
				}
			}
		}

		count++;

		if ( count > MaxViewportMonster-1 )
			break;
	}

	if ( pCount.Count > 0 )
	{
		pCount.h.size = ASBOfs;
		memcpy(AttackSendBuff, &pCount, sizeof(pCount));

		CMagicInf * lpMagic = gObjGetMagic(lpObj, 0);

		if ( lpObj->Class > 988 && lpMagic != NULL )	// 140429E4D: C1 41:35 to the viewport
		{
			BYTE btBuf[sizeof(PMSG_SKILL_TARGET_LIST) + sizeof(WORD) * MAX_VIEWPORT];
			PMSG_SKILL_TARGET_LIST * lpList = (PMSG_SKILL_TARGET_LIST *)btBuf;
			int iSize = sizeof(PMSG_SKILL_TARGET_LIST) + sizeof(WORD) * iTargetCount;

			memset(btBuf, 0, sizeof(btBuf));
			PHeadSubSetBE(btBuf, 0x41, 0x35, iSize);
			lpList->wSkill = lpMagic->m_Skill;
			lpList->wIndex = lpObj->m_Index;
			lpList->wCount = iTargetCount;
			memcpy(&btBuf[sizeof(PMSG_SKILL_TARGET_LIST)], wTargets, sizeof(WORD) * iTargetCount);

			GSProtocol.MsgSendV2(lpObj, btBuf, iSize);
		}

		// 140429EFF: the bosses that hit their targets directly
		if ( lpObj->Class == 161 || lpObj->Class == 181 || lpObj->Class == 189 || lpObj->Class == 197 || lpObj->Class == 267 || lpObj->Class == 275 ||
			lpObj->Class == 657 || lpObj->Class == 919 || lpObj->Class >= 989 )
		{
			gObjMonsterBeattackRecv(AttackSendBuff, lpObj->m_Index);
		}
		else
		{
			GSProtocol.CGBeattackRecv(AttackSendBuff, lpObj->m_Index, TRUE);
		}
	}
}

void gObjUseMonsterSpecialAbillity(LPOBJ lpMonsterObj)
{
	if ( lpMonsterObj->Class == 275 )	// Kundun
	{
		PMSG_MAGICATTACK pAttackMsg;

		pAttackMsg.MagicNumberH = 0;
		pAttackMsg.MagicNumberL = 1;
		pAttackMsg.NumberH = SET_NUMBERH(lpMonsterObj->TargetNumber);
		pAttackMsg.NumberL = SET_NUMBERL(lpMonsterObj->TargetNumber);
		pAttackMsg.Dis = 0;

		if ( (lpMonsterObj->MaxLife / 25.0f) > lpMonsterObj->Life  )
		{
			GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpMonsterObj->m_Index);
			GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpMonsterObj->m_Index);
		}
		else if ( (lpMonsterObj->MaxLife / 5.0f) > lpMonsterObj->Life  )
		{
			GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpMonsterObj->m_Index);
		}
	}
}

void gObjMonsterBeattackRecv(BYTE * lpRecv, int aIndex)
{
	PMSG_BEATTACK_COUNT * lpCount = (PMSG_BEATTACK_COUNT *)lpRecv;
	int lOfs = sizeof(PMSG_BEATTACK_COUNT);
	int tNumber;
	WORD MagicNumber = MAKE_NUMBERW(lpCount->MagicNumberH, lpCount->MagicNumberL);
	CMagicInf * lpMagic = gObjGetMagic(&gObj[aIndex], MagicNumber);

	if ( lpMagic == NULL )
	{
		g_Log.Add("error-L3 %s %d", __FILE__, __LINE__);
		return;
	}

	PMSG_BEATTACK * lpMsg;
	int lOfs2 = lOfs;
	int pTargetNumber[128]={0};

	for (int i=0;i<lpCount->Count;i++)
	{
		lpMsg = (PMSG_BEATTACK *)&lpRecv[lOfs2];
		pTargetNumber[i] = MAKE_NUMBERW(lpMsg->NumberH, lpMsg->NumberL);
		lOfs2+= sizeof(PMSG_BEATTACK);
	}
	
	for (int n=0;n<lpCount->Count;n++)
	{
		lpMsg = (PMSG_BEATTACK *)&lpRecv[lOfs];
		tNumber = MAKE_NUMBERW(lpMsg->NumberH, lpMsg->NumberL);
		gObjAttack(&gObj[aIndex], &gObj[tNumber], lpMagic, 1, 1, 0 ,0, 0, 0);
		lOfs+= sizeof(PMSG_BEATTACK);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14042A150: gObjMonsterAttack, reviewed instruction by instruction (class groups decoded from
// the bit tests 14042A196..14042A3AB): the same groups as the port except the Kundun skills of 657 / 919
void gObjMonsterAttack(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	int AttackType = lpObj->m_AttackType;
	WORD MagicNumber;
	if ( AttackType >= 100 )
		AttackType = 0;

	if ( lpObj->m_iMonsterBattleDelay > 0 )
		return;
	
	if ( lpObj->Class == 144 || lpObj->Class == 174 || lpObj->Class == 182 || lpObj->Class == 190 ||
		lpObj->Class == 260 || lpObj->Class == 268 || lpObj->Class == 334 )
	{
		if ( rand()%2 )
		{
			PMSG_MAGICATTACK pAttackMsg;

			pAttackMsg.MagicNumberH = 0;
			pAttackMsg.MagicNumberL = 0;
			pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
			pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
			pAttackMsg.Dis = 0;

			GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);
			return;
		}

		AttackType = 0;
	}

	// dump 14042A1F6: the Kundun skills also for the Gold Kundun 657 and 919 (14042A241 / 14042A24F)
	if ( lpObj->Class == 161 || lpObj->Class == 181 || lpObj->Class == 189 ||
		lpObj->Class == 197 || lpObj->Class == 267 || lpObj->Class == 275 || lpObj->Class == 657 || lpObj->Class == 919 )
	{
		PMSG_MAGICATTACK pAttackMsg;
		MagicNumber = rand()%6+1;
		pAttackMsg.MagicNumberH = HIBYTE(MagicNumber);
		pAttackMsg.MagicNumberL = LOBYTE(MagicNumber);
		pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
		pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
		pAttackMsg.Dis = 0;

		GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);

		if ( MagicNumber == 1 || MagicNumber == 2 || MagicNumber == 0 )
		{
			gObjUseMonsterSpecialAbillity(lpObj);	// Kundun
		}

		gObjMonsterMagicAttack(lpObj, lpObj->Class);
		return;
	}

	if ( lpObj->Class == 149 || lpObj->Class == 179 || lpObj->Class == 187 ||
		lpObj->Class == 195 || lpObj->Class == 265 || lpObj->Class == 273 || lpObj->Class == 335 )
	{
		PMSG_MAGICATTACK pAttackMsg;
		MagicNumber = rand()%2+1;
		pAttackMsg.MagicNumberH = HIBYTE(MagicNumber);
		pAttackMsg.MagicNumberL = LOBYTE(MagicNumber);
		pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
		pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
		pAttackMsg.Dis = 0;

		GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);
		return;
	}
	
	if (     lpObj->Class == 145
          || lpObj->Class == 175
          || lpObj->Class == 183
          || lpObj->Class == 191
          || lpObj->Class == 261
          || lpObj->Class == 269
          || lpObj->Class == 146
          || lpObj->Class == 176
          || lpObj->Class == 184
          || lpObj->Class == 192
          || lpObj->Class == 262
          || lpObj->Class == 270
          || lpObj->Class == 147
          || lpObj->Class == 177
          || lpObj->Class == 185
          || lpObj->Class == 193
          || lpObj->Class == 263
          || lpObj->Class == 271
          || lpObj->Class == 148
          || lpObj->Class == 178
          || lpObj->Class == 186
          || lpObj->Class == 194
          || lpObj->Class == 264
          || lpObj->Class == 272
          || lpObj->Class == 160
          || lpObj->Class == 180
          || lpObj->Class == 188
          || lpObj->Class == 196
          || lpObj->Class == 266
		  || lpObj->Class == 274
		  || lpObj->Class == 332
		  || lpObj->Class == 333
		  || lpObj->Class == 336
	      || lpObj->Class == 337)
	{
		if ( (rand()%2) )
		{
			PMSG_MAGICATTACK pAttackMsg;
			pAttackMsg.MagicNumberH = 0;
			pAttackMsg.MagicNumberL = 1;
			pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
			pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
			pAttackMsg.Dis = 0;

			GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);
			return;
		}
		AttackType = 0;
	}
	
	if (	 lpObj->Class == 89
          || lpObj->Class == 95
          || lpObj->Class == 112
          || lpObj->Class == 118
          || lpObj->Class == 124
          || lpObj->Class == 130
          || lpObj->Class == 143
		  || lpObj->Class == 433)
	{

		PMSG_MAGICATTACK pAttackMsg;
		MagicNumber = rand()%2+1;
		pAttackMsg.MagicNumberH = HIBYTE(MagicNumber);
		pAttackMsg.MagicNumberL = LOBYTE(MagicNumber);
		pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
		pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
		pAttackMsg.Dis = 0;

		GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);
	}
	else if (	   lpObj->Class == 163
            || lpObj->Class == 165
            || lpObj->Class == 167
            || lpObj->Class == 169
            || lpObj->Class == 171
            || lpObj->Class == 173
			|| lpObj->Class == 427)
	{
		PMSG_MAGICATTACK pAttackMsg;

		pAttackMsg.MagicNumberH = 0;
		pAttackMsg.MagicNumberL = 1;
		pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
		pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
		pAttackMsg.Dis = 0;

		GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);
	}
	else if ( lpObj->Class == 66 || lpObj->Class == 73 || lpObj->Class == 77 )
	{
		PMSG_MAGICATTACK pAttackMsg;

		pAttackMsg.MagicNumberH = 0;
		pAttackMsg.MagicNumberL = 1;
		pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
		pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
		pAttackMsg.Dis = 0;

		GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);
	}

	else if ( g_DoppelGanger.IsHerdMonster(lpObj->Class) == true || lpObj->Class == 918 )	// dump 14042A39A
	{
		PMSG_DURATION_MAGIC_RECV pAttackMsg;

		pAttackMsg.Dir = lpObj->Dir;
		pAttackMsg.MagicNumberH = 0;
		pAttackMsg.MagicNumberL = 0;
		pAttackMsg.X = lpTargetObj->X;
		pAttackMsg.Y = lpTargetObj->Y;
		pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
		pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);

		GSProtocol.CGDurationMagicRecv((LPBYTE)&pAttackMsg, lpObj->m_Index);
	}

	else if ( lpObj->Class == 561 || lpObj->Class == 921 )	// Medusa (dump 14042A3F6)
	{
		int Skill = gObjMonsterSelectSkillForMedusa(lpObj);

		if(Skill == 1)
		{
			PMSG_MAGICATTACK pAttackMsg;

			pAttackMsg.MagicNumberH = SET_NUMBERH(Skill);
			pAttackMsg.MagicNumberL = SET_NUMBERL(Skill);
			pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
			pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);

			GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);
		}

		else
		{
			PMSG_DURATION_MAGIC_RECV pAttackMsg;

			pAttackMsg.MagicNumberH = SET_NUMBERH(Skill);
			pAttackMsg.MagicNumberL = SET_NUMBERL(Skill);
			pAttackMsg.X = lpTargetObj->X;
			pAttackMsg.Y = lpTargetObj->Y;
			pAttackMsg.Dis = 31;
			pAttackMsg.Dir = 31;
			pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
			pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);

			GSProtocol.CGDurationMagicRecv((LPBYTE)&pAttackMsg, lpObj->m_Index);
		}
	}
	
	else
	{
		switch ( AttackType ) 
		{
			case 0:
				{
					PMSG_ATTACK pAttackMsg;

					pAttackMsg.AttackAction = 120;
					pAttackMsg.DirDis = lpObj->Dir;
					pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
					pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);

					GSProtocol.CGAttack(&pAttackMsg, lpObj->m_Index);
				}
				break;
			
			default:
				{
					PMSG_MAGICATTACK pAttackMsg;
					pAttackMsg.MagicNumberH = 0;
					pAttackMsg.MagicNumberL = 0;
					pAttackMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
					pAttackMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
					pAttackMsg.Dis = 0;

					GSProtocol.CGMagicAttack((LPBYTE)&pAttackMsg, lpObj->m_Index);
				}
		}
	}
}

// dump 14042A630
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_140647E20/sub_1406547D0: preserve the QWORD PathTime domain in this existing producer/consumer.
BOOL PathFindMoveMsgSend(LPOBJ lpObj)
{
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) == true ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) == true ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) == true ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZE_2) == true ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EARTH_BINDS) == true ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BONDAGE) == true || // S22 (14042A6AD / 14042A6BF)
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN_280) == true)
	{
		return FALSE;
	}

	if (MAX_MAP_RANGE(lpObj->MapNumber) == FALSE)
	{
		return FALSE;
	}

	bool bPathSystem = g_ConfigRead.data.common.PathSystem; // 14042A6D1

	if (bPathSystem == true)
	{
		gObjPathApplySight(lpObj);

		// 14042A6E9: the steps already due are walked before the new path
		if ((lpObj->Type != OBJ_USER || gObjPathIsServerDriven(lpObj) == true) && lpObj->m_iCurrentAI == 0 && lpObj->m_State == 2 &&
			DG_MAP_RANGE(lpObj->MapNumber) == FALSE)
		{
			for (int i = 0; i < 15 && lpObj->PathCount != 0; i++)
			{
				if (gObjMoveStep(lpObj) == false)
				{
					break;
				}
			}
		}
	}

	bool bClientSearch = bPathSystem == true && gObjPathUseClientSearch(lpObj) == true; // 14042A76B

	PATH_t path;
	PMSG_MOVE pMove;
	unsigned char bPath[8];

	pMove.h.c = 0xC1;
	pMove.h.headcode = 0xD4;
	pMove.h.size = sizeof(pMove);
	pMove.X = lpObj->X;
	pMove.Y = lpObj->Y;

	BOOL bPathFound = FALSE;

	if (lpObj->Type == OBJ_MONSTER && lpObj->m_bIsInMonsterHerd != FALSE)
	{
		bPathFound = MapC[lpObj->MapNumber].PathFinding3(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY, &path, bClientSearch);
	}
	else
	{
		bPathFound = MapC[lpObj->MapNumber].PathFinding2(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY, &path, bClientSearch);
	}

	if (g_PathTrace.IsActive() == true) // 14042A828
	{
		g_PathTrace.Move(lpObj, lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY, bPathFound != FALSE, &path, bPathFound ? path.PathNum : 0);
	}

	if (bPathFound)
	{
		int tx;
		int ty;
		int sx;
		int sy;
		BYTE pos = 0;

		memset(bPath, 0, sizeof(bPath));
		bPath[0] = (lpObj->Dir * 16) + ((path.PathNum - 1) & 0x0F);
		sx = lpObj->X;
		sy = lpObj->Y;
		lpObj->PathX[0] = lpObj->X;
		lpObj->PathY[0] = lpObj->Y;
		lpObj->PathDir[0] = lpObj->Dir;

		for (int n = 1; n < path.PathNum; n++)
		{
			tx = path.PathX[n];
			ty = path.PathY[n];
			pos = GetPathPacketDirPos(tx - sx, ty - sy);
			lpObj->PathX[n] = tx;
			lpObj->PathY[n] = ty;
			lpObj->PathDir[n] = pos;
			sx = tx;
			sy = ty;

			if ((n % 2) == 1)
			{
				bPath[(n + 1) / 2] = (pos * 16);
			}
			else
			{
				bPath[(n + 1) / 2] |= pos;
			}
		}

		lpObj->Dir = bPath[0] >> 4;
		lpObj->PathCount = bPath[0] & 0x0F;
		lpObj->PathCur = 1;
		lpObj->PathTime = GetTickCount64();
		bPath[0] &= 0x0F;
		bPath[0] |= pos * 16;
		memcpy(pMove.Path, bPath, sizeof(pMove.Path));

		if (lpObj->PathCount > 0)
		{
			MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
			MapC[lpObj->MapNumber].SetStandAttr(sx, sy);
			lpObj->m_OldX = sx;
			lpObj->m_OldY = sy;
		}

		GSProtocol.PMoveProc(&pMove, lpObj->m_Index);

		if (bPathSystem == true) // 14042AAD3
		{
			gObjPathBuildWalk(lpObj, bClientSearch);
		}

		return TRUE;
	}

	return FALSE;
}


void gObjMonsterMoveAction(LPOBJ lpObj)
{
	if( gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) == true || 
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) == true  ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) == true ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZE_2) == true ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EARTH_BINDS) == true)
	{
		return;
	}

	if (!MAX_MAP_RANGE(lpObj->MapNumber))
	{
		return;
	}

	int maxmoverange = lpObj->m_MoveRange*2+1;
	int searchc=10;
	lpObj->NextActionTime = 1000;
	BYTE tpx;
	BYTE tpy;

	while ( searchc-- != 0 )
	{
		__try
		{
			tpx = (lpObj->X - lpObj->m_MoveRange) + (rand()%maxmoverange);
			tpy = (lpObj->Y - lpObj->m_MoveRange) + (rand()%maxmoverange);
		}
		__except(maxmoverange=1, 1)
		{

		}

		int mchk = gObjMonsterMoveCheck(lpObj, tpx, tpy);
		BYTE attr = MapC[lpObj->MapNumber].GetAttr(tpx, tpy);

		if ( (lpObj->Class ==249 || lpObj->Class == 247) && mchk )	// Guard
		{
			if ( (attr&2)!=2)
			{
				lpObj->MTX = tpx;
				lpObj->MTY = tpy;
				lpObj->m_ActState.Move = 1;
				lpObj->NextActionTime = 3000;
				return;
			}
		}
		else
		{
			if ( (attr&1)!=1 && (attr&2)!=2 && (attr&4)!=4 && (attr&8)!= 8 && mchk )
			{
				lpObj->TargetNumber = -1;
				lpObj->m_ActState.Attack = 0;
				lpObj->NextActionTime = 500;
				lpObj->m_ActState.Emotion = 0;
				lpObj->MTX = tpx;
				lpObj->MTY = tpy;
				lpObj->m_ActState.Move = 1;
				return;
			}
		}
	}
}



// S22 IGC.GameServer_R_dump.exe sub_14042B660..14042C2B1: selection, owner following, rest and combat actions.
// Local corrections validate indices and preserve event/NPC permission rejections.
// S22 IGC.GameServer_R_dump.exe sub_14042B660, 14042B7A6/14042B7E4: illusion elapsed/regeneration clocks stay QWORD.
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14042B660/sub_140662A70/sub_140670B20/sub_140683D70: preserve their shared QWORD object clocks; unrelated legacy clock fields keep their existing contract.
void gObjMonsterBaseAct(LPOBJ lpObj)
{
	LPOBJ lpTarget = NULL;
	LPOBJ lpOwner = NULL;

	if (ObjectMaxRange(lpObj->TargetNumber) == TRUE)
	{
		lpTarget = &gObj[lpObj->TargetNumber];
	}
	else
	{
		if (lpObj->TargetNumber >= 0)
		{
			lpObj->TargetNumber = -1;
		}

		lpObj->m_ActState.Emotion = 0;
	}

	if (ObjectMaxRange(lpObj->m_RecallMon) == TRUE)
	{
		lpOwner = &gObj[lpObj->m_RecallMon];
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) == TRUE)
	{
		return;
	}

	if (lpObj->m_ActState.Emotion == 0)
	{
		if (lpObj->m_Attribute)
		{
			if (lpObj->m_ActState.Attack)
			{
				lpObj->m_ActState.Attack = 0;
				lpObj->TargetNumber = -1;
				lpObj->NextActionTime = 500;
			}

			int actcode1 = rand() % 2;

			if (lpObj->m_Attribute == 100)
			{
				actcode1 = 1;
			}

			if (actcode1 == 0)
			{
				lpObj->m_ActState.Rest = 1;
				lpObj->NextActionTime = 500;
			}

			if (lpObj->Class == 734 && lpObj->VPCount2 < 1 && GetTickCount64() - lpObj->ConnectCheckTime > 4000) // nobody around: jump to a user of the zone or fail
			{
				if (g_FereaBossZone.ChkBossZonePlayer() == true)
				{
					g_FereaBossZone.FereaBossTeleport(lpObj);
				}
				else
				{
					g_FereaBossZone.FailBossBattles();
					gObjDel(lpObj->m_Index);
					return;
				}
			}

			if (lpObj->Class == CORE_MAGRIFFI_CLASS && lpObj->VPCount2 < 1)
			{
				g_CoreMagriffi.RefillCoreMagriffiLife(lpObj);
			}

			// the real illusion left alone for 30 s ends the summoning phase
			if ((lpObj->Class == CORE_MAGRIFFI_REAL_ILLUSION || lpObj->Class == CORE_MAGRIFFI_FAKE_ILLUSION) && GetTickCount64() - lpObj->RegenTime > 30000 &&
				g_CoreMagriffi.CheckNotFoundEnemy(lpObj) == TRUE && lpObj->Class == CORE_MAGRIFFI_REAL_ILLUSION)
			{
				lpObj->m_State = 4;
				lpObj->RegenTime = GetTickCount64();
				lpObj->DieRegen = TRUE;
				lpObj->PathCount = 0;
				g_CoreMagriffi.DieCoreMagriffiIllusionMonster(lpObj, true); // dump 14042B7D7..14042B7F2: the boss gets its life back
				return;
			}

			if (lpObj->Class != 673 || lpObj->VPCount2 >= 1)
			{
				if (lpObj->m_MoveRange > 0 && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZE_2) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EARTH_BINDS) && !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN_280))
				{
					if (lpObj->m_Attribute != 100)
					{
						gObjMonsterMoveAction(lpObj);
					}

					else
					{
						int tx = 0;
						int ty = 0;

						if (lpOwner != NULL && lpOwner->Connected > PLAYER_LOGGED && lpOwner->m_Rest == FALSE)
						{
							// Native707 waits two seconds from its illusion producer's DWORD timer in the current SDK.
							if (lpObj->Class == MONSTER_ILLUSION_OF_DARK_WIZARD && GetTickCount64() - lpObj->m_Disappear_Monster < 2000)
							{
								return;
							}

							if (gObjCalDistance(lpOwner, lpObj) > 3 && gObjGetTargetPos(lpObj, lpOwner->X, lpOwner->Y, tx, ty, TRUE) == TRUE)
							{
								lpObj->MTX = tx;
								lpObj->MTY = ty;
								lpObj->m_ActState.Move = 1;
								lpObj->NextActionTime = 1000;
							}
						}
					}
				}
			}

			else
			{
				// dump 14042B81D: the trap and the boss room stay active until 60 s after the block
				// (the port reset the trap here on every idle tick)
				if (g_bUrukBossRoomBlocked == true && GetTickCount64() - g_ui64UrukBossRoomBlockTime > 60000)
				{
					g_bActiveUrukTrap = false;
					gObjUrukBossRoomUnblock(); // dump 14042B842

					if (lpObj->MaxLife > lpObj->Life)
					{
						lpObj->Life = lpObj->MaxLife;
						lpObj->m_nPhaseLordSilvester = 0;
					}
				}

				float fMaxHP = lpObj->MaxLife;
				float fCurrentHP = lpObj->Life;
				int nAddLife = 10000;

				if (lpObj->MaxLife > lpObj->Life)
				{
					lpObj->Life += nAddLife;

					if (lpObj->MaxLife * 0.7 >= lpObj->Life)
					{
						if (lpObj->MaxLife * 0.5 >= lpObj->Life)
						{
							if (lpObj->MaxLife * 0.2 < lpObj->Life)
							{
								lpObj->m_nPhaseLordSilvester = 2;
							}
						}

						else
						{
							lpObj->m_nPhaseLordSilvester = 1;
						}
					}

					else
					{
						lpObj->m_nPhaseLordSilvester = 0;
					}

					if (lpObj->MaxLife < lpObj->Life)
					{
						lpObj->Life = lpObj->MaxLife;
					}

					g_Log.Add("[LORDSILVESTER][Status Log] HP:%0.2f RefillHP: %d, MAP:%d, X:%d, Y:%d",
							  lpObj->Life, nAddLife, lpObj->MapNumber, lpObj->X, lpObj->Y);
				}

				if (lpObj->MaxLife == lpObj->Life && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE) == TRUE)
				{
					gObjRemoveBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE);

					for (int i = 0; i < 3; i++)
					{
						if (lpObj->m_nRecallMonIndex[i] != -1)
						{
							gObjDel(lpObj->m_nRecallMonIndex[i]);
							lpObj->m_nRecallMonIndex[i] = -1;
						}
					}
				}
			}

			if (lpObj->Class == 249 || lpObj->Class == 247) // Guard
			{
				if (g_ConfigRead.data.common.GuardTalkChance > 0) // Common.ini GuardSpeak_Chance
				{
					if (!(rand() % g_ConfigRead.data.common.GuardTalkChance))
					{
						if (lpObj->m_PK_Count == 0)
						{
							GSProtocol.ChatSend(lpObj, Lang.GetText(Lang.GetDefaultLangID(), 677)); // dump 14042B660: the default language
						}
					}
				}

				int iTargetNumber = gObjGuardSearchEnemy(lpObj);
				lpObj->TargetNumber = gObjGuardSearchEnemy(lpObj);

				if (ObjectMaxRange(iTargetNumber) == TRUE)
				{
					LPOBJ lpGuardTarget = &gObj[iTargetNumber];

					if (lpGuardTarget->Class >= 248)
					{
						lpObj->TargetNumber = -1;
					}
				}
			}
			else
			{
				if (lpObj->m_Attribute == 100)
				{
					int iTargetNumber = gObjMonsterSearchEnemy(lpObj, OBJ_MONSTER);

					if (lpObj->Class >= 678 && lpObj->Class <= 680)
					{
						iTargetNumber = gObjMonsterSearchEnemy(lpObj, OBJ_USER);
					}

					LPOBJ lpSelectedTarget = NULL;

					if (ObjectMaxRange(iTargetNumber) == TRUE)
					{
						lpSelectedTarget = &gObj[iTargetNumber];
					}
					else
					{
						iTargetNumber = -1;
					}

					// Local correction: publish the selected target once, preserving permission failures overwritten by native14042BC58.
					if (IMPERIAL_MAP_RANGE(lpObj->MapNumber) == TRUE &&
						(lpObj->Live == FALSE || g_ImperialGuardian.IsAttackAbleMonster(iTargetNumber) == false))
					{
						iTargetNumber = -1;
					}

					if (g_HideAndSeek.IsEventNpc(lpObj->m_Index) == true || g_MapMoveNpc.IsMapMoveNpc(lpObj, false) == true)
					{
						iTargetNumber = -1;
					}

					if (g_ArcaBattle.IsArcaBattleServer() == TRUE && g_AcheronGuardianEvent.IsPlayStart() == false && lpObj->m_RecallMon != -1 && lpSelectedTarget != NULL)
					{
						if (lpOwner == NULL || g_ArcaBattle.IsEnableAttackObelisk(lpOwner, lpSelectedTarget->Class) == FALSE)
						{
							iTargetNumber = -1;
						}
					}

					lpObj->TargetNumber = iTargetNumber;
				}
				else
				{
					lpObj->TargetNumber = gObjMonsterSearchEnemy(lpObj, OBJ_USER);
				}
			}

			// S22 14042BD09..14042BDCD: event Goblins follow their connected owner and do not enter combat here.
			if (g_DevilSquareNormal.IsGoblinMonster(lpObj->Class) == TRUE)
			{
				int tx = 0;
				int ty = 0;

				if (lpOwner != NULL && lpOwner->Connected > PLAYER_LOGGED && lpOwner->m_Rest == FALSE &&
					gObjCalDistance(lpOwner, lpObj) > 3 && gObjGetTargetPos(lpObj, lpOwner->X, lpOwner->Y, tx, ty, TRUE) == TRUE)
				{
					lpObj->MTX = tx;
					lpObj->MTY = ty;
					lpObj->m_ActState.Move = 1;
					lpObj->NextActionTime = 1000;
				}

				return;
			}

			if (lpObj->TargetNumber >= 0)
			{
				lpObj->m_ActState.EmotionCount = 30;
				lpObj->m_ActState.Emotion = 1;
			}
		}
	}
	else if (lpObj->m_ActState.Emotion == 1)
	{
		if (lpObj->Class == 673)
		{
			g_bActiveUrukTrap = true;

			if (g_bUrukBossRoomBlocked == false)
			{
				gObjUrukBossRoomBlock(); // dump 14042BE1F
			}
		}

		if (lpObj->m_ActState.EmotionCount > 0)
		{
			lpObj->m_ActState.EmotionCount--;
		}
		else
		{
			lpObj->m_ActState.Emotion = 0;
		}

		if (lpTarget != NULL && lpObj->PathStartEnd == 0)
		{
			if (BC_MAP_RANGE(lpObj->MapNumber))
			{
				int iRAND_CHANGE_TARGET = rand() % 10;

				if (iRAND_CHANGE_TARGET == 3)
				{
					lpObj->LastAttackerID = -1;
				}

				if (iRAND_CHANGE_TARGET == 1)
				{
					if (ObjectMaxRange(lpObj->LastAttackerID) == TRUE && lpObj->LastAttackerID != lpObj->TargetNumber)
					{
						LPOBJ lpLastAttacker = &gObj[lpObj->LastAttackerID];

						if (lpLastAttacker->Connected > PLAYER_LOGGED && lpObj->MapNumber == lpLastAttacker->MapNumber)
						{
							lpObj->TargetNumber = lpObj->LastAttackerID;
							lpTarget = lpLastAttacker;
						}
					}
				}
			}

			int dis = gObjCalDistance(lpObj, lpTarget);
			int attackrange;

			if (lpObj->m_AttackType >= 100) // #warning Change this To Level
			{
				attackrange = lpObj->m_AttackRange + 2;
			}
			else
			{
				attackrange = lpObj->m_AttackRange;
			}

			// S22 14042BF55 /14042C0DE: invisible targets are dropped at either distance.
			if (gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_INVISABLE) == TRUE)
			{
				lpObj->TargetNumber = -1;
				lpObj->m_ActState.EmotionCount = 30;
				lpObj->m_ActState.Emotion = 1;
				return;
			}

			if (dis <= attackrange)
			{
				int tuser = lpObj->TargetNumber;

				if (!ObjectMaxRange(tuser))
				{
					return;
				}

				int map = lpTarget->MapNumber;
				BYTE attr;

				if (MAX_MAP_RANGE(map) == FALSE)
				{
					g_Log.AddC(TColor::Red, "[ERROR] MAX_MAP_RANGE (gObjMonster) == FALSE (%d)", map);
					return;
				}

				if (MapC[map].CheckWall(lpObj->X, lpObj->Y, lpTarget->X, lpTarget->Y) == TRUE)
				{
					attr = MapC[map].GetAttr(lpTarget->X, lpTarget->Y);

					if ((attr & 1) != 1)
					{
						lpObj->m_ActState.Attack = 1;
					}
					else
					{
						lpObj->TargetNumber = -1;
						lpObj->m_ActState.EmotionCount = 30;
						lpObj->m_ActState.Emotion = 1;
					}

					lpObj->Dir = GetPathPacketDirPos(lpTarget->X - lpObj->X, lpTarget->Y - lpObj->Y);
					lpObj->NextActionTime = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_FREEZING_ATTACK_DELAY) + lpObj->m_AttackSpeed; // dump 14042C047
				}
				else
				{
					lpObj->TargetNumber = -1;
					lpObj->m_ActState.Attack = 0;
					lpObj->NextActionTime = 500;
					lpObj->m_ActState.Emotion = 0;
					lpObj->m_ActState.Move = 1;

					if (lpObj->Class == 734)
					{
						g_FereaBossZone.FereaBossTeleport(lpObj);
					}

					if (lpObj->Class == NIXIES_BOSS_CLASS)
					{
						g_NixiesLakeBossZone.NixTeleport(lpObj);
					}
				}
			}
			else
			{
				if (lpObj->Class == 763) // dump gObjMonsterBaseAct: Cent lands next to its target
				{
					g_4thClassQuest.CentJump(lpObj, lpObj->TargetNumber);
				}

				if (gObjMonsterGetTargetPos(lpObj) == TRUE)
				{
					if (MAX_MAP_RANGE(lpObj->MapNumber) == FALSE)
					{
						g_Log.AddC(TColor::Red, "[ERROR] MAX_MAP_RANGE (gObjMonster) == FALSE (%d)", lpObj->MapNumber);
						return;
					}

					if (MapC[lpObj->MapNumber].CheckWall(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY) == TRUE ||
						gObjMonsterChaseAroundWalls(lpObj, lpTarget) == TRUE) // S22 [MonsterMove] ChaseAroundWalls (dump 14042C17E)
					{
						lpObj->m_ActState.Move = 1;
						lpObj->NextActionTime = 400;
						lpObj->Dir = GetPathPacketDirPos(lpTarget->X - lpObj->X, lpTarget->Y - lpObj->Y);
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
					gObjMonsterMoveAction(lpObj);
				}
			}
		}
	}
	else if (lpObj->m_ActState.Emotion == 2)
	{
		if (lpObj->m_ActState.EmotionCount > 0)
		{
			lpObj->m_ActState.EmotionCount--;
		}
		else
		{
			lpObj->m_ActState.Emotion = 0;
		}

		lpObj->m_ActState.Move = 1;
		lpObj->NextActionTime = 800;

		if (lpTarget)
		{
			int tdir = GetPathPacketDirPos(lpTarget->X - lpObj->X, lpTarget->Y - lpObj->Y) * 2;
			lpObj->MTX += RoadPathTable[tdir] * (-3);
			lpObj->MTY += RoadPathTable[tdir + 1] * (-3);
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
}



void gObjTrapAttackEnemySearchX(LPOBJ lpObj, int count)
{
	lpObj->TargetNumber = -1;
	int tObjNum;
	int pos = lpObj->X;
	int y = lpObj->Y;

	for(int n =0;n<count;n++)
	{
		pos++;
		for(int i =0; i< MaxViewportMonster; i++)
		{
			tObjNum = lpObj->VpPlayer2[i].number;

			if(tObjNum >= 0)
			{
				if(gObj[tObjNum].Type==OBJ_USER)
				{
					if(gObj[tObjNum].Live)
					{
						if(y == gObj[tObjNum].Y)
						{
							if(pos == gObj[tObjNum].X)
							{
								if ( (gObj[tObjNum].Authority &2) == 2 || (gObj[tObjNum].Authority & 0x20) == 0x20)
								{
									// S22 IGC.GameServer_R_dump.exe sub_14042C2C0 14042C36F: also skipped while he has the invisibility buff (18)
									if ( (gObj[tObjNum].GameMaster & GM_MONSTERS_INVISIBLE) == GM_MONSTERS_INVISIBLE || gObjCheckUsedBuffEffect(&gObj[tObjNum], BUFFTYPE_INVISABLE) == true )
									{
										continue;
									}
								}

								lpObj->TargetNumber = tObjNum;
								return;
							}
						}
					}
				}
			}
		}
	}
}




void gObjTrapAttackEnemySearchY(LPOBJ lpObj, int count)
{
	lpObj->TargetNumber = -1;
	int tObjNum;
	int pos = lpObj->Y;
	int x = lpObj->X;

	for(int n =0;n<count;n++)
	{
		pos--;
		for(int i =0; i< MaxViewportMonster; i++)
		{
			tObjNum = lpObj->VpPlayer2[i].number;

			if(tObjNum >= 0)
			{
				if(gObj[tObjNum].Type==1)
				{
					if(gObj[tObjNum].Live)
					{
						if(pos == gObj[tObjNum].Y)
						{
							if(x == gObj[tObjNum].X)
							{
								if ( (gObj[tObjNum].Authority &2) == 2 || (gObj[tObjNum].Authority & 0x20) == 0x20)
								{
									// S22 IGC.GameServer_R_dump.exe sub_14042C3C0 14042C46F: also skipped while he has the invisibility buff (18)
									if ( (gObj[tObjNum].GameMaster & GM_MONSTERS_INVISIBLE) == GM_MONSTERS_INVISIBLE || gObjCheckUsedBuffEffect(&gObj[tObjNum], BUFFTYPE_INVISABLE) == true )
									{
										continue;
									}
								}
									
								lpObj->TargetNumber = tObjNum;
								return;
							}
						}
					}
				}
			}
		}
	}
}



void gObjTrapAttackEnemySearch(LPOBJ lpObj)
{
	int tObjNum;
	lpObj->TargetNumber = -1;

	for(int i = 0; i < MaxViewportMonster;i++)
	{
		tObjNum = lpObj->VpPlayer2[i].number;

		if(tObjNum >= 0)
		{
			if(gObj[tObjNum].Type==1)
			{
				if(gObj[tObjNum].Live)
				{
					if(lpObj->Y == gObj[tObjNum].Y)
					{
						if(lpObj->X == gObj[tObjNum].X)
						{
							if ( (gObj[tObjNum].Authority &2) == 2 || (gObj[tObjNum].Authority & 0x20) == 0x20)
							{
								// S22 IGC.GameServer_R_dump.exe sub_14042C4C0 14042C558: also skipped while he has the invisibility buff (18)
								if ( (gObj[tObjNum].GameMaster & GM_MONSTERS_INVISIBLE) == GM_MONSTERS_INVISIBLE || gObjCheckUsedBuffEffect(&gObj[tObjNum], BUFFTYPE_INVISABLE) == true )
								{
									continue;
								}
							}
								
							lpObj->TargetNumber = tObjNum;
							return;
						}
					}
				}
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14042C590: a GM (Authority 2 / 0x20) is skipped with GM_MONSTERS_INVISIBLE or while he has
// the invisibility buff (18, 14042C683)
void gObjTrapAttackEnemySearchRange(LPOBJ lpObj,int iRange)
{
	int tObjNum = -1;
	int iTargetingRate = 0;
	int iSuccessRate = 0;

	lpObj->TargetNumber = -1;

	if(lpObj->VPCount <= 0)
	{
		return;
	}

	iTargetingRate = 100 / lpObj->VPCount;

	for (int i = 0; i < MaxViewportMonster; i++)
	{
		tObjNum = lpObj->VpPlayer2[i].number;

		if(tObjNum < 0)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if(lpTarget->Type != OBJ_USER || lpTarget->Live == FALSE)
		{
			continue;
		}

		if((lpObj->Y - iRange) > lpTarget->Y || (lpObj->Y + iRange) < lpTarget->Y || (lpObj->X - iRange) > lpTarget->X || (lpObj->X + iRange) < lpTarget->X)
		{
			continue;
		}

		if ((lpTarget->Authority & 2) == 2 || (lpTarget->Authority & 0x20) == 0x20)
		{
			if ((lpTarget->GameMaster & GM_MONSTERS_INVISIBLE) == GM_MONSTERS_INVISIBLE || gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_INVISABLE) == true)
			{
				continue;
			}
		}

		lpObj->TargetNumber = tObjNum;
		iSuccessRate = rand()%100;

		if(iSuccessRate < iTargetingRate)
		{
			break;
		}
	}
}

void gObjMonsterTrapAct(LPOBJ lpObj)
{
	if(lpObj->VPCount2 < 1)
	{
		return;
	}

	if(lpObj->m_AttackRange > 0)
	{
		if(lpObj->Dir == 3)
		{
			gObjTrapAttackEnemySearchX(lpObj,lpObj->m_AttackRange+1);
		}

		else if(lpObj->Dir == 1)
		{
			gObjTrapAttackEnemySearchY(lpObj,lpObj->m_AttackRange+1);
		}

		else if(lpObj->Dir == 8)
		{
			gObjTrapAttackEnemySearchRange(lpObj,lpObj->m_AttackRange);
		}

		if (lpObj->Class == 689)
		{
			gObjTrapAttackEnemySearchRange(lpObj, lpObj->m_AttackRange);
		}
	}
	else
	{
		gObjTrapAttackEnemySearch(lpObj);
	}

	if(lpObj->TargetNumber >= 0)
	{
		lpObj->m_ActState.Attack = 1;
		lpObj->NextActionTime = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_FREEZING_ATTACK_DELAY) + lpObj->m_AttackSpeed;	// dump 14042C786
	}
	else
	{
		lpObj->NextActionTime = lpObj->m_MoveSpeed;
	}
}

BYTE NewOptionRand(int level)
{
	BYTE NOption = 0;
	NOption = 1 << (rand() % 6);

	if ( (NOption &2) != 0 )
	{
		if ( (rand()%2) != 0 )
		{
			NOption = 1 << (rand()%6);
		}
	}

	if ( (rand()% 4) == 0 )
	{
		NOption |= 1 << (rand()%6);
	}

	return NOption;
}


void gObjRefillMonsterHP(LPOBJ lpMonsterObj, int iRefillHPSec)
{
	int iMonsterHP = lpMonsterObj->Life;
	int iRefillHP = 0;

	if(lpMonsterObj->Live==0)
	{
		return;
	}

	if(lpMonsterObj->Class == 275 || lpMonsterObj->Class == 657)
	{
	LPOBJ lpObj;
		if(lpMonsterObj->iObjectSecTimer > giKundunRefillHPTime)
		{
			iRefillHP = rand() % ((giKundunRefillHP > 0)? giKundunRefillHP : 1) + giKundunRefillHPAdd;	// Common.ini [Kundun]

			lpMonsterObj->iObjectSecTimer = 0;
		}
		else
		{
			lpMonsterObj->iObjectSecTimer++;
		}

		if(lpMonsterObj->iObjectSecTimer % giKundunHPLogSaveTime == 0)
		{
			g_Log.Add("[KUNDUN][Status Log] HP:%d RefillHP:%d Map:%d X:%d Y:%d",
				iMonsterHP,iRefillHP,lpMonsterObj->MapNumber,lpMonsterObj->X,lpMonsterObj->Y);
			if(gObjIsConnected(lpMonsterObj->LastAttackerID))
			{
				lpObj = &gObj[lpMonsterObj->LastAttackerID];
				g_Log.Add("[KUNDUN][Attacker Info] [%s][%s] HP:%f MP:%f X:%d Y:%d",
					lpObj->AccountID,lpObj->Name,lpObj->Life,lpObj->Mana,lpObj->X,lpObj->Y);
			}
		}

		if(!g_CrywolfSync.GetOccupationState())
		{
			if(g_CrywolfSync.GetKundunHPRefillState()==1)
			{
				if(g_CrywolfSync.GetApplyBenefit() == TRUE)
				{
					iRefillHP = 0;
					iRefillHPSec = 0;
				}
			}
		}
	}

	iMonsterHP = iMonsterHP + iRefillHP + iRefillHPSec;

	if(lpMonsterObj->MaxLife < iMonsterHP)
	{
		lpMonsterObj->Life = lpMonsterObj->MaxLife;
	}
	else
	{
		lpMonsterObj->Life = iMonsterHP;
	}
}

int gObjMonsterSelectSkillForMedusa(LPOBJ lpObj)
{
	int nTargetCnt = 0;
	int nSplashTargetCnt = 0;
	

	for (int i = 0; i < MAX_VIEWPORT; i++ )
	{
		int nObjNum = lpObj->VpPlayer2[i].number;

		if ( nObjNum < 0 )
			break;

		if ( gObj[nObjNum].Type == OBJ_USER && gObj[nObjNum].Live == TRUE )
			nTargetCnt++;

		int iTargetNumber = lpObj->TargetNumber;

		if ( ObjectMaxRange(iTargetNumber) )
		{
			if ( gObjCalDistance(&gObj[iTargetNumber], &gObj[nObjNum]) <= 3 )
			{
				if (iTargetNumber != nObjNum )
					nSplashTargetCnt++;
			}
		}
	}

	int nSkillNumber;

	if ( nTargetCnt >= 2 )
	{
		nSkillNumber = (rand() % 20) + 1;

		if ( nSkillNumber > 4 )
			nSkillNumber = 4;
	}

	else
	{
		nSkillNumber = (rand() % 10) + 1;
		
		if ( nSkillNumber > 4 )
			nSkillNumber = 1;
	}

	if ( nSplashTargetCnt > 0 && nSplashTargetCnt >= nTargetCnt / 2 && ( (rand() % 10) < 7) )
		nSkillNumber = 3;

	return nSkillNumber;
}



// S22 IGC.GameServer_R_dump.exe sub_14042FBE0: gObjMonster_NoDropControl (lpObj monster, lpTargetObj killer), first step of
// MainItemDropControl (14042F398). True ends the drop: the battle core Devil Square maps drop their own rewards, the hack tool
// penalty, the 4th quest map, the Vulcanus monsters with their PvP drop, the castle siege NPCs and the monsters that never drop.
// The kill side effects (quests, season pass, hunting record...) run before in gObjMonsterStateProc and are not blocked here
bool gObjMonster_NoDropControl(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)	// 14042FBF7
	{
		if (lpObj->MapNumber == MAP_INDEX_DEVILSQUARE_FINAL)
		{
			g_DevilSquareFinal.SearchDSFNDropMonsterItem(lpObj->m_Index, lpTargetObj->m_Index);	// 1403A1D70
			return true;
		}

		if (DSN_MAP_RANGE(lpObj->MapNumber))
		{
			g_DevilSquareNormal.SearchDSNDropMonsterItem(lpObj->m_Index, lpTargetObj->m_Index);	// 1403372B0: the Chaos Goblin bag
			return true;
		}
	}

	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_HACKTOOL_PENALTY) == TRUE)	// 14042FC4C
	{
		return true;
	}

	if (lpObj->MapNumber == MAP_INDEX_4TH_QUEST)	// 14042FC55
	{
		return true;
	}

	if (g_NewPVP.IsVulcanusMonster(lpObj->Class) && g_NewPVP.DropItem(lpTargetObj, lpObj))	// 14042FC5F: 481, 483, 485, 488, 491
	{
		return true;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && lpObj->m_btCsNpcType != 0)	// 14042FC9B
	{
		return true;
	}

	if (lpObj->Class == 283 || lpObj->Class == 288 || lpObj->Class == 278)	// 14042FCAE
	{
		return true;
	}

	if (lpObj->Class >= 627 && lpObj->Class <= 631)	// 14042FCDC: Acheron Guardian obelisks
	{
		int nMaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

		if (nMaxHitUser == -1)
		{
			nMaxHitUser = lpTargetObj->m_Index;
		}

		LPOBJ lpMaxHitObj = &gObj[nMaxHitUser];

		g_Log.Add("[AcheronGuardianEvent] BossName: %s, CharacterName: %s", lpObj->Name, lpMaxHitObj->Name);
		g_AcheronGuardianEvent.DestroyObelisk(lpMaxHitObj, lpObj->MapNumber, lpObj->X, lpObj->Y, nMaxHitUser);
		return true;
	}

	if (lpObj->Class == 717 || lpObj->Class == 718 || lpObj->Class == 735 || lpObj->Class == 747)	// 14042FD4D
	{
		return true;
	}

	if (DG_MAP_RANGE(lpObj->MapNumber) && lpObj->Class == 533 && lpObj->m_Index == lpTargetObj->m_Index)	// 14042FD6C
	{
		return true;
	}

	if (lpObj->Class == 249 || lpTargetObj->Class == 249 || lpObj->Class == 247 || lpTargetObj->Class == 247)	// 14042FD93: guards
	{
		return true;
	}

	if (lpObj->Class >= 386 && lpObj->Class <= 403)	// 14042FDC5
	{
		return true;
	}

	if (lpObj->Class == 131 || BC_STATUE_RANGE(lpObj->Class - 132))	// 14042FDDA: castle gate, Blood Castle statues 132..134
	{
		return true;
	}

	if (lpObj->m_RecallMon >= 0)	// 14042FE00
	{
		return true;
	}

	if (lpObj->Class == 460 || lpObj->Class == 461 || lpObj->Class == 462)	// 14042FE0D
	{
		return true;
	}

	if (g_MineSystem.IsTwinkle(lpObj->Class))	// 14042FE33
	{
		return true;
	}

	if (lpObj->Class >= 504 && lpObj->Class <= 511)	// 14042FE40
	{
		return true;
	}

	// 14042FE55: 524..528 except 526, and 598..602 (the 9.5 port also stopped 523 and 526, the dump does not)
	if ((lpObj->Class >= 524 && lpObj->Class <= 528 && lpObj->Class != 526) || (lpObj->Class >= 598 && lpObj->Class <= 602))
	{
		return true;
	}

	if (lpObj->Class >= 790 && lpObj->Class <= 793)	// 14042FE8E
	{
		return true;
	}

	// 14042FEB0 / 14042FEC4: the evolution monsters (CEvolutionMonsterRenewal 1403F0C60 / 1403F0C90) give their own rewards
	if (g_EvoMonRenewal.IsEvolutionMonster(lpObj->Class) == true || g_EvoMonRenewal.IsSpecialEvolutionMonster(lpObj->Class) == true)
	{
		return true;
	}

	// 14042FED1: obj+0x1390, set to 1 by CConfusionStone::SpawnMonster (1405A61C0) for the monster of a Confusion Stone; the port
	// keeps that link in CConfusionStone (the monster of a stone)
	if (g_ConfusionStone.FindByMonster(lpObj->m_Index) != NULL)
	{
		return true;
	}

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_1404301B0: gObjMonster_EventItemBagDrop (lpObj monster, lpTargetObj killer), second step of
// MainItemDropControl (14042F3AB). True ends the drop: the monster regen system kill reward, the monster bag of the class (to the
// top hitter), Kundun, Chaos Castle / Chaos Castle Survival, the monster herds and the event bags of the bosses (ItemBagScript.lua
// BAG_EVENT 26, 40..46, 55..58), all of them to the killer
bool gObjMonster_EventItemBagDrop(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (g_MonsterRegenSystem.MonsterKillCheck(lpTargetObj, lpObj))	// 1404301E7
	{
		return true;
	}

	if (g_BagManager.IsBag(lpTargetObj->m_Index, BAG_MONSTER, lpObj->Class, lpObj->m_Index) == true)	// 140430201
	{
		int iMaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

		if (iMaxHitUser == -1)
		{
			iMaxHitUser = lpTargetObj->m_Index;
		}

		if (g_BagManager.SearchAndUseBag(iMaxHitUser, BAG_MONSTER, lpObj->Class, lpObj->m_Index) == true)
		{
			return true;
		}
	}

	if (lpObj->Class == 275)	// 140430235: Kundun, the event bag 26 to the killer (the 9.5 port gave it to the top hitter)
	{
		g_Log.Add("[Kundun EVENT] Kundun die, Killer [%s][%s]", lpTargetObj->AccountID, lpTargetObj->Name);
		g_BagManager.SearchAndUseBag(lpTargetObj->m_Index, BAG_EVENT, EVENTBAG_KUNDUN, lpObj->m_Index);
		return true;
	}

	if (CC_MAP_RANGE(lpObj->MapNumber))	// 1404302A4: maps 18..23 and 53
	{
		g_ChaosCastle.SearchNDropMonsterItem(g_ChaosCastle.GetChaosCastleIndex(lpObj->MapNumber), lpObj->m_Index, lpTargetObj->m_Index);
		gObjDel(lpObj->m_Index);
		return true;
	}

	if (lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL && g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)	// 1404302BA
	{
		g_ChaosCastleFinal.SearchCCFNDropMonsterItem(lpObj->m_Index, lpTargetObj->m_Index);
		gObjDel(lpObj->m_Index);
		return true;
	}

	if (lpObj->m_bIsInMonsterHerd != false && lpObj->m_lpMonsterHerd != NULL && lpObj->m_lpMonsterHerd->MonsterHerdItemDrop(lpObj))	// 140430309
	{
		return true;
	}

	static const struct
	{
		int iClass;
		int iBagID;
		char * szLog;
	} s_ColossusBags[] =
	{
		{ 652, EVENTBAG_GOLDCOLOSSUS_GOBLIN, "[ColossusEvent][KILL_COLOSSUS_GOLD_GOBLIN] Killer : [%s][%s], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]" },
		{ 653, EVENTBAG_GOLDCOLOSSUS_TITAN, "[ColossusEvent][KILL_COLOSSUS_GOLD_TITAN] Killer : [%s][%s], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]" },
		{ 654, EVENTBAG_GOLDCOLOSSUS_TANTALUS, "[ColossusEvent][KILL_COLOSSUS_GOLD_TANTALUS] Killer : [%s][%s], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]" },
		{ 655, EVENTBAG_GOLDCOLOSSUS_EROHIM, "[ColossusEvent][KILL_COLOSSUS_GOLD_EROHIM] Killer : [%s][%s], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]" },
		{ 656, EVENTBAG_GOLDCOLOSSUS_HELLMAINE, "[ColossusEvent][KILL_COLOSSUS_GOLD_HELLMAINE] Killer : [%s][%s], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]" },
		{ 657, EVENTBAG_GOLDCOLOSSUS_KUNDUN, "[ColossusEvent][KILL_COLOSSUS_GOLD_KUNDUN] Killer : [%s][%s], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]" },
	};

	for (int n = 0; n < _countof(s_ColossusBags); n++)	// 14043032F..1404306E4
	{
		if (lpObj->Class != s_ColossusBags[n].iClass)
		{
			continue;
		}

		g_Log.Add(s_ColossusBags[n].szLog, lpTargetObj->AccountID, lpTargetObj->Name, lpObj->m_Index, lpObj->MapNumber, lpObj->X, lpObj->Y);
		g_BagManager.SearchAndUseBag(lpTargetObj->m_Index, BAG_EVENT, s_ColossusBags[n].iBagID, lpObj->m_Index);

		if (lpObj->Class != 656 && lpObj->Class != 657)
		{
			return true;
		}

		// 140430533 / 1404306E9: the Lua wings (12,267) of the Gold Hell Maine / Gold Kundun at the killer, looted by the player
		// whose DBNumber summoned the monster (obj+0xF58, set by the summon scroll), else the killer
		int iWingCount = 0;
		int iWingExpireTime = 0;

		g_ConfigRead.m_ItemCalcLua.Generic_Call(lpObj->Class == 656 ? "GoldHellMaine_DropWing" : "GoldKundun_DropWing", ">ii", &iWingCount, &iWingExpireTime);

		if (iWingCount == 0)
		{
			return true;
		}

		int iLootIndex = lpTargetObj->m_Index;

		// Original defect fixed: the 9.5 port compared the player m_SummonCharDBNum with the monster DBNumber (never equal); the dump
		// compares the player DBNumber with the monster m_SummonCharDBNum (14043059B)
		for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
		{
			LPOBJ lpUser = &gObj[i];

			if (lpUser->Connected == PLAYER_PLAYING && lpUser->DBNumber == lpObj->m_SummonCharDBNum)
			{
				iLootIndex = i;
				break;
			}
		}

		BYTE btSocket[MAX_SOCKET_OPTION];

		memset(btSocket, 0xFF, sizeof(btSocket));

		BYTE btExc = g_ItemOptionTypeMng.MakeRandomWingExcOption(ITEMGET(12,267), btSocket);	// 1404DFF40

		for (int iNum = 0; iNum < iWingCount; iNum++)	// 140430667: ItemCreateEx at the killer
		{
			ItemSerialCreateSend(lpTargetObj->m_Index, GetItemCreateMapNumber(lpTargetObj->MapNumber), lpTargetObj->X, lpTargetObj->Y, ITEMGET(12,267), 0, 0, 0, 0, 0, iLootIndex, btExc, 0, iWingExpireTime, btSocket, 0);
		}

		return true;
	}

	switch (lpObj->Class)	// 140430829..1404308EA
	{
		case 673:	// Lord Silvester
			g_BagManager.SearchAndUseBag(lpTargetObj->m_Index, BAG_EVENT, EVENTBAG_LORDSILVESTER, lpObj->m_Index);
			return true;
		case 716:	// Core Magriffy
			g_BagManager.SearchAndUseBag(lpTargetObj->m_Index, BAG_EVENT, EVENTBAG_CORE_MAGRIFFY, lpObj->m_Index);
			return true;
		case 734:	// Lord of Ferea
			g_BagManager.SearchAndUseBag(lpTargetObj->m_Index, BAG_EVENT, EVENTBAG_LORD_OF_FEREA, lpObj->m_Index);
			return true;
		case NIXIES_BOSS_CLASS:	// 746 Knicks: RewardMode 1 once, else once per player of the boss zone (140461010)
			if (g_NixiesLakeBossZone.GetRewardMode() == 1)
			{
				g_BagManager.SearchAndUseBag(lpTargetObj->m_Index, BAG_EVENT, EVENTBAG_NIXIES, lpObj->m_Index);
				return true;
			}

			for (int i = g_NixiesLakeBossZone.GetBossZonePlayerCnt(); i > 0; i--)
			{
				g_BagManager.SearchAndUseBag(lpTargetObj->m_Index, BAG_EVENT, EVENTBAG_NIXIES, lpObj->m_Index);
			}

			return true;
		case 794:	// God of Darkness
			g_BagManager.SearchAndUseBag(lpTargetObj->m_Index, BAG_EVENT, EVENTBAG_GOD_OF_DARKNESS, lpObj->m_Index);
			return true;
	}

	return false;
}

void gObjMonsterSummonSkillForLordSilvester(OBJECTSTRUCT *lpObj)
{
	PMSG_DURATION_MAGIC_RECV pDuration;
	
	pDuration.Dir = 31;
	pDuration.X = lpObj->X;
	pDuration.Y = lpObj->Y;
	pDuration.MagicNumberH = 0;
	pDuration.MagicNumberL = 1;
	pDuration.NumberH = HIBYTE(lpObj->TargetNumber);
	pDuration.NumberL = LOBYTE(lpObj->TargetNumber);

	GSProtocol.CGDurationMagicRecv((LPBYTE)&pDuration, lpObj->m_Index);

	lpObj->m_ActState.Attack = 0;
	lpObj->m_ActState.Move = 0;
	lpObj->m_ActState.Rest = 1;
	lpObj->NextActionTime = 3500;
	lpObj->m_nPhaseLordSilvester++;

	gObjAddBuffEffect(lpObj, ::BUFFTYPE_MONSTER_MAGIC_IMMUNE, 0, 0, 0, 0, 1209600000);
}

void KillLordSilvesterRecallMon(int nLordSilvesterIndex, int nRecallMonIndex)
{
	if (!ObjectMaxRange(nLordSilvesterIndex))
	{
		return;
	}

	if (!ObjectMaxRange(nRecallMonIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[nLordSilvesterIndex];

	if (lpObj->Type != OBJ_MONSTER)
	{
		return;
	}

	BOOL bAllKillRecallMon = TRUE;

	for (int i = 0; i < 3; i++)
	{
		if ( lpObj->m_nRecallMonIndex[i] == nRecallMonIndex )
		{
			lpObj->m_nRecallMonIndex[i] = -1;
		}
	}

	for (int i = 0; i < 3; i++)
	{
		if ( lpObj->m_nRecallMonIndex[i] > -1 )
		{
			bAllKillRecallMon = FALSE;
		}
	}

	if ( bAllKillRecallMon == TRUE )
	{
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE);
	}
}

// dump 14046FA10: called twice by the config loader (Marlon 229 / Zyro 568) with \Quests\QuestNPCTeleport.xml
void CQeustNpcTeleport::Load(const char * szNPCName, int iNPCType, LPSTR szFile)
{
	this->m_vtQuestNPCTeleportPos.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[%s] Error loading %s file [%s]", szNPCName, szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("QuestNPCTeleport");

	this->m_iTeleportTime = main.attribute("TeleportTime").as_int(900);

	for (pugi::xml_node npc = main.child("NPC"); npc; npc = npc.next_sibling())
	{
		if (npc.attribute("Type").as_int(0) != iNPCType)
		{
			continue;
		}

		for (pugi::xml_node pos = npc.child("Position"); pos; pos = pos.next_sibling())
		{
			QuestNPCTeleportPos Pos;

			Pos.mapnum = pos.attribute("MapNumber").as_int(0);
			Pos.x = pos.attribute("X").as_int(0);
			Pos.y = pos.attribute("Y").as_int(0);
			Pos.dir = pos.attribute("Dir").as_int(0);

			this->m_vtQuestNPCTeleportPos.push_back(Pos);
		}

		break;	// only the first NPC of the type
	}

	this->m_strNPCName = szNPCName;
}

// dump 14046FFC0: the position whose map is LastMapNumber (the first one before the first teleport); false without positions.
// The dump returns true with the output unset when no position has that map; here it keeps the map -1 the caller set
bool CQeustNpcTeleport::GetCurrentPos(QuestNPCTeleportPos & Pos)
{
	if ( this->m_vtQuestNPCTeleportPos.empty() )
	{
		return false;
	}

	for ( int i = 0; i < (int)this->m_vtQuestNPCTeleportPos.size(); i++ )
	{
		if ( this->LastMapNumber == -1 || this->m_vtQuestNPCTeleportPos[i].mapnum == this->LastMapNumber )
		{
			Pos = this->m_vtQuestNPCTeleportPos[i];
			return true;
		}
	}

	return true;
}

// dump 14046FD90: every second from gObjSecondProc while nobody talks with the NPC
void CQeustNpcTeleport::Run(int aIndex)
{
	if ( this->RefCount > 0 )
	{
		return;
	}

	if ( this->m_vtQuestNPCTeleportPos.empty() )
	{
		return;
	}

	this->TimeCount++;

	if ( this->TimeCount > this->m_iTeleportTime )
	{
		PMSG_MAGICATTACK_RESULT pMsg;

		this->TimeCount = 0;
		WORD MagicNumber = 6;
		PHeadSetBE((LPBYTE)&pMsg, S2C_MAGIC_ATTACK, sizeof(pMsg));
		pMsg.MagicNumberH = SET_NUMBERH(MagicNumber);
		pMsg.MagicNumberL = SET_NUMBERL(MagicNumber);
		pMsg.SourceNumberH = SET_NUMBERH(aIndex);
		pMsg.SourceNumberL = SET_NUMBERL(aIndex);
		pMsg.TargetNumberH = SET_NUMBERH(aIndex);
		pMsg.TargetNumberL = SET_NUMBERL(aIndex);

		GSProtocol.MsgSendV2(&gObj[aIndex], (UCHAR*)&pMsg, pMsg.h.size);

		gObjViewportListProtocolDestroy(&gObj[aIndex]);
		gObjClearViewport(&gObj[aIndex]);

		// random position on a map other than the last one; the dump loops until it finds one, which never ends when
		// every position is on the same map (e.g. a single position): then any position is taken
		std::vector<int> vtCandidate;

		for (int i = 0; i < (int)this->m_vtQuestNPCTeleportPos.size(); i++)
		{
			if (this->m_vtQuestNPCTeleportPos[i].mapnum != this->LastMapNumber)
			{
				vtCandidate.push_back(i);
			}
		}

		int tableindex = vtCandidate.empty() ? (rand() % this->m_vtQuestNPCTeleportPos.size()) : vtCandidate[rand() % vtCandidate.size()];
		QuestNPCTeleportPos * lpPos = &this->m_vtQuestNPCTeleportPos[tableindex];

		this->LastMapNumber = lpPos->mapnum;

		g_SendNPCInfo.SendPortalCoordinateMoveNpc(gObj[aIndex].MapNumber,
			lpPos->mapnum,
			gObj[aIndex].X, gObj[aIndex].Y,
			lpPos->x,
			lpPos->y,
			gObj[aIndex].Class);

		gObj[aIndex].X = lpPos->x;
		gObj[aIndex].Y = lpPos->y;
		gObj[aIndex].TX = gObj[aIndex].X;
		gObj[aIndex].TY = gObj[aIndex].Y;
		gObj[aIndex].MTX = gObj[aIndex].X;
		gObj[aIndex].MTY = gObj[aIndex].Y;
		gObj[aIndex].m_OldX = gObj[aIndex].TX;
		gObj[aIndex].m_OldY = gObj[aIndex].TY;
		gObj[aIndex].MapNumber = lpPos->mapnum;
		// Dir -1 = random per the XML documentation; the dump stores the raw byte (0xFF), fixed here
		gObj[aIndex].Dir = (lpPos->dir < 0) ? (rand() % 8) : lpPos->dir;
		gObj[aIndex].StartX = gObj[aIndex].X;
		gObj[aIndex].StartY = gObj[aIndex].Y;
		gObj[aIndex].m_State = 1;
		gObj[aIndex].PathCount = 0;

		g_Log.Add("[Quest] %s Teleport MAP : %s", this->m_strNPCName.c_str(), Lang.GetMap(0, lpPos->mapnum));
	}
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

