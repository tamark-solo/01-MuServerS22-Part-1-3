//////////////////////////////////////////////////////////////////////
// ObjAttack.cpp
#include "stdafx.h"
#include "CustomBuffSystem.h"
#include "IceWindValley.h"
#include "LegendaryItem.h"
#include "ItemOptionTypeMng.h"
#include "FormulaData.h"
#include "ComboSkill.h"
#include "ComboAttack.h"
#include "IllusionTempleLeagueEvent.h"
#include "IllusionTempleEvent_Renewal.h"
#include "ArcaBattle.h"
#include "CoreMagriffi.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "TMonsterSkillElement.h"
#include "MapAttribute.h"
#include "MapPenalty.h"
#include "SkillTree4th.h"
#include "LuaSkill.h"
#include "ObjAttack.h"
#include "BattleSoccerManager.h"
#include "DarkSpirit.h"
#include "ObjUseSkill.h"
#include "gObjMonster.h"
#include "BloodCastle.h"
#include "ChaosCastle.h"
#include "Gamemain.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "PentagramSystem.h"
#include "PentagramMixSystem.h"
#include "configread.h"
#include "GensSystem.h"
#include "NewPVP.h"
#include "ImperialGuardian.h"
#include "MasterLevelSkillTreeSystem.h"
#include "DevilSquareNormal.h"
#include "LuckyItemManager.h"
#include "Crywolf.h"
#include "LastManStanding.h"
#include "MuunSystem.h"
#include "AcheronGuardianEvent.h"
#include "ObjCalCharacter.h"
#include "OfflineLevelling.h"
#include "GameSecurity.h"
#include "MineSystem.h"
#include "SkillSafeZoneUse.h"
#include "AbilityCard.h"
#include "WingCoreSystem.h"
#include "SkillTree4th.h"
#include "LuaPlugin.h"
#include "VipSys.h"
#include "BondSkill.h"
#include "BuffOverride.h"
#include "HarmonyOptionRenewal.h"
#include "CharacterStatInfo.h"

CObjAttack gclassObjAttack;

// dump 14058A720: Level plus the master level (unless CalcCharacter.ini NotAddMasterLevelToLevel) of a playing character, 0 otherwise
int gObjGetTotalLevel(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->Connected < PLAYER_PLAYING)
	{
		return 0;
	}

	return lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);
}

// dump 14056210C (CObjAttack::Attack) / 14057295A (ExtraAbilityAttack): Common.ini [Guilds] BlockAlliedAttack, two players of the
// same guild or of guilds in union can not hit each other, except in Chaos Castle / Illusion Temple maps (18-23, 45-49, 53, 97-99)
// and between two players of a Last Man Standing battle
bool gObjIsAlliedAttackBlocked(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (g_ConfigRead.data.common.BlockAlliedAttack == false || lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
	{
		return false;
	}

	int iMap = lpTargetObj->MapNumber;

	if ((iMap >= 18 && iMap <= 23) || (iMap >= 45 && iMap <= 49) || iMap == 53 || (iMap >= 97 && iMap <= 99))
	{
		return false;
	}

	if (g_LastManStanding.IsRegistered(lpObj->m_Index) == true && g_LastManStanding.IsRegistered(lpTargetObj->m_Index) == true &&
		g_LastManStanding.IsOnEventMap(lpObj->m_Index) == true && g_LastManStanding.GetUserState(lpObj->m_Index) == LMS_STATE_BATTLE)
	{
		return false;
	}

	if (lpObj->m_PlayerData->GuildNumber <= 0 || lpTargetObj->m_PlayerData->GuildNumber <= 0)
	{
		return false;
	}

	return lpObj->m_PlayerData->GuildNumber == lpTargetObj->m_PlayerData->GuildNumber || gObjGetRelationShip(lpObj, lpTargetObj) == 1;	// 140696C80
}

CObjAttack::CObjAttack() : m_Lua(true)
{
	return;
}

CObjAttack::~CObjAttack()
{
	return;
}

void CObjAttack::Init()
{
	this->m_Lua.DoFile(g_ConfigRead.GetPath("\\Scripts\\Character\\CalcCharacter.lua"));
}

// dump 140561A80: RFAttack is the hit index (from 0) of a skill of HitCount hits, both go to the miss checks and the damage view flag
// (14057BE40); iAttackType is the element of a monster skill (TMonsterSkillElement), only for GetAttackDamage
// S22 IGC.GameServer_R_dump.exe sub_140561A80: signed64 core, fixed and generated paths, shared reflect/combo/multihit tail.
// Preserve DWORD fields/flags and explicit wire/companion boundaries; local integration fixes the SDK order against 14056D043/14056D1C4/14056E33B.
// Local SDK clock integration of S22 sub_140697800/sub_140697B90: preserve the shared QWORD recovery clock producers without changing eligibility.
BOOL CObjAttack::Attack(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf* lpMagic, int magicsend, unsigned char MSBFlag, INT64 AttackDamage, BOOL bCombo, BYTE RFAttack, BYTE byReflect, BYTE byPentagramAttack,
						BYTE HitCount, int iAttackType)
{
	/*if(lpObj->Type == OBJ_USER)
	{
		gGameSecurity.DebugInfo(lpObj->m_Index);
	}*/
	int skillSuccess = 0;
	int MsgDamage = 0;
	int ManaChange = 0;
	INT64 iTempShieldDamage = 0;
	INT64 iTotalShieldDamage = 0;
	int LifeChange;
	int iOption = 0;
	BOOL bDragonKickSDAttackSuccess = FALSE;
	int iComboStaminaCost = 0;
	bool bComboPlugin = false;

	// S22 Plugins\\ComboSkill.xml: the hit after a combo adds the combo damage when the player has more AG than the cost
	if (g_ComboSkill.IsEnable() == true && lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_bComboSkillHit == true)
	{
		lpObj->m_PlayerData->m_bComboSkillHit = false;
		bComboPlugin = true;
		iComboStaminaCost = g_ComboSkill.GetStaminaCost(lpObj);
		bCombo = lpObj->BP > iComboStaminaCost;
	}
	BOOL bCommonAttackMiss = FALSE;
	BOOL bHaveWingOption_FullMana = FALSE;
	BOOL bHaveWingOption_FullHP = FALSE;

	// dump 140561B11: Common.ini CanAttackAdmin / CanAttackGM, a player can not hit a player with Authority 2 / 0x20 (replaces the 9.5
	// Authority 2 check of both sides)
	if (g_ConfigRead.data.common.CanAttackAdmin == false && lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && (lpTargetObj->Authority & 2) == 2)
	{
		return FALSE;
	}

	if (g_ConfigRead.data.common.CanAttackGM == false && lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && (lpTargetObj->Authority & 0x20) == 0x20)
	{
		return FALSE;
	}

	// dump 140561B5D: PlayerKillSystem.xml <PKLimit> window (g_ConfigRead+0x321C, set every second by TimerProcQueue)
	if (g_ConfigRead.pk.bPKLimitTime == true && lpTargetObj->Type == OBJ_USER && lpObj->Type == OBJ_USER)
	{
		return FALSE;
	}

	// dump 140561B79: SkillSettings [SkillInfo] CloakingImmortal, no hit from or to a character under cloaking (buff 18), whatever
	// its authority (the 9.5 checked it only for Authority 32)
	if (gObjUseSkill.m_SkillData.CloakingImmortal == true && (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == TRUE || gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INVISABLE) == TRUE))
	{
		return FALSE;
	}

	if (lpTargetObj->m_bOffLevel == true && (lpObj->Type == OBJ_USER ? g_OffLevel.m_General.ImmortalToPlayers == true : g_OffLevel.m_General.Immortal == 1)) // dump CGBeattackRecv: by the attacker type
	{
		return FALSE;
	}

	if (g_ExtendedOptionSystem.IsTotalInvincible(lpTargetObj) == true) // Plugins\ExtendedOptionSystem.xml option 48 (dump 140561E3A)
	{
		return FALSE;
	}

	if (lpTargetObj->Type == OBJ_USER && lpTargetObj->m_PlayerData->ISBOT == true)
	{
		return FALSE;
	}

	if (lpObj->MapNumber != lpTargetObj->MapNumber)
	{
		return FALSE;
	}

	if (lpTargetObj->m_btIsTrap == 1) // dump 140561A80: MonsterList IsTrap (obj+4215) targets are never hit
	{
		return FALSE;
	}

	if (g_MineSystem.IsTwinkle(lpTargetObj->Class))
	{
		g_Log.AddC(TColor::Red, "[Anti-Hack] [%d][%s][%s] Attempt to attack Pandora Twinkle", lpObj->m_Index, lpObj->AccountID, lpObj->Name);
		AntiHackLog->Output("[Anti-Hack] [%d][%s][%s] Attempt to attack Pandora Twinkle", lpObj->m_Index, lpObj->AccountID, lpObj->Name);
		return FALSE;
	}

	if (lpTargetObj->Class == 104 || lpTargetObj->Class == 105 || lpTargetObj->Class == 106 || lpTargetObj->Class == 523 || lpTargetObj->Class == 689)
	{
		return FALSE;
	}

	if (LuaPlugin_OnCheckUserTarget(lpObj->m_Index, lpTargetObj->m_Index) != 0) // Plugins\LuaAPI (dump 140561A80 -> 1405714C0): non-zero cancels the attack
	{
		return FALSE;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		if (g_Crywolf.GetCrywolfState() == 3 || g_Crywolf.GetCrywolfState() == 5)
		{
			if (CRYWOLF_MAP_RANGE(lpTargetObj->MapNumber))
			{
				if (lpTargetObj->Type == OBJ_MONSTER)
				{
					return FALSE;
				}
			}
		}
	}

	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
	{
		if (g_LastManStanding.IsOnEventMap(lpObj->m_Index) == true && g_LastManStanding.GetUserState(lpObj->m_Index) == LMS_STATE_START_NOTICE &&
			g_LastManStanding.IsRegistered(lpObj->m_Index) == true && g_LastManStanding.IsRegistered(lpTargetObj->m_Index) == true) // dump CObjAttack::Attack
		{
			return FALSE;
		}
	}

	if (lpObj->Type == OBJ_USER && !byReflect && g_ConfigRead.antihack.EnabledAntiRefTimeCheck)
	{
		if (GetTickCount() - lpObj->m_PlayerData->m_dwMSBFlagAttackDisable < g_ConfigRead.antihack.AntiRefCheckTime)
		{
			return FALSE;
		}
	}

	if (lpTargetObj->Type == OBJ_USER && lpObj->Type == OBJ_USER)
	{
		if (g_GensSystem.IsPkEnable(lpObj, lpTargetObj) == FALSE)
		{
			return FALSE;
		}

		// Plugins\HuntPointSystem.xml battle (dump CGBeattackRecv 1405xxxxx: 1402CD8A0 and the same guild check, 1405724B0)
		if (g_HuntPointSystem.CanAttack(lpObj, lpTargetObj) == false || g_HuntPointSystem.IsBattleSameGuild(lpObj, lpTargetObj) == true)
		{
			return FALSE;
		}

		if (gObjIsAlliedAttackBlocked(lpObj, lpTargetObj) == true) // Common.ini [Guilds] BlockAlliedAttack (dump 14056210C)
		{
			return FALSE;
		}

		if (lpObj->PartyNumber != -1 && lpTargetObj->PartyNumber != -1)
		{
			if (lpTargetObj->PartyNumber == lpObj->PartyNumber)
			{
				return FALSE;
			}
		}
	}

	if (g_ArcaBattle.IsArcaBattleServer() == TRUE && g_AcheronGuardianEvent.IsPlayStart() == false)
	{
		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && g_ArcaBattle.IsPkEnable(lpObj, lpTargetObj) == FALSE)
		{
			return FALSE;
		}

		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER && g_ArcaBattle.IsEnableAttackObelisk(lpObj, lpTargetObj->Class) == FALSE)
		{
			return FALSE;
		}
	}

	if (lpTargetObj->Type == OBJ_USER && g_NewPVP.IsDuel(*lpTargetObj) && g_NewPVP.IsSafeState(*lpTargetObj))
	{
		return FALSE;
	}

	if (lpObj->Type == OBJ_USER && g_NewPVP.IsDuel(*lpObj) && g_NewPVP.IsSafeState(*lpObj))
	{
		return FALSE;
	}

	if (lpTargetObj->Type == OBJ_USER && g_NewPVP.IsObserver(*lpTargetObj))
	{
		return FALSE;
	}

	if (lpObj->Type == OBJ_USER && g_NewPVP.IsObserver(*lpObj))
	{
		return FALSE;
	}

	if (g_iUseCharacterAutoRecuperationSystem && lpObj->Level <= g_iCharacterRecuperationMaxLevel)
	{
		if (lpObj->Type == OBJ_USER)
		{
			lpObj->m_iAutoRecuperationTime = GetTickCount64();
		}

		if (lpTargetObj->Type == OBJ_USER)
		{
			lpTargetObj->m_iAutoRecuperationTime = GetTickCount64();
		}
	}

	if (lpObj->Type == OBJ_USER)
	{
		lpObj->dwShieldAutoRefillTimer = GetTickCount64();
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		lpTargetObj->dwShieldAutoRefillTimer = GetTickCount64();
	}

	int skill = 0;

	if (lpMagic)
	{
		skill = lpMagic->m_Skill;
	}

	skillSuccess = TRUE;

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->GuildNumber > 0)
	{
		if (lpObj->m_PlayerData->lpGuild)
		{
			if (lpObj->m_PlayerData->lpGuild->WarState)
			{
				if (lpObj->m_PlayerData->lpGuild->WarType == 1)
				{
					if (!GetBattleSoccerGoalMove(0))
					{
						return TRUE;
					}
				}
			}

			if (lpObj->m_PlayerData->lpGuild->WarState)
			{
				if (lpObj->m_PlayerData->lpGuild->WarType == 0)
				{
					if (lpTargetObj->Type == OBJ_MONSTER)
					{
						return TRUE;
					}
				}
			}
		}
	}

	if (lpObj->MapNumber == MAP_INDEX_FEREA && lpObj->Type == OBJ_USER)
	{
		if (g_FereaBossZone.IsUserFereaBossBattles(lpTargetObj->X, lpTargetObj->Y) == true &&
			g_FereaBossZone.IsUserFereaBossBattles(lpObj->X, lpObj->Y) == false)
		{
			return FALSE;
		}
	}

	if (lpObj->MapNumber == MAP_INDEX_NIXIES_LAKE && lpObj->Type == OBJ_USER)
	{
		if (g_NixiesLakeBossZone.IsBossZone(lpTargetObj->X, lpTargetObj->Y) == true &&
			g_NixiesLakeBossZone.IsBossZone(lpObj->X, lpObj->Y) == false)
		{
			return FALSE;
		}
	}

	// S22 Plugins\ExtendedOptionSystem.xml: buffs and on-hit options of the equipped items (dump 140562342)
	if (g_ExtendedOptionSystem.IsAnyEnable() == true && byReflect == 0 && this->CheckAttackArea(lpObj, lpTargetObj) != FALSE &&
		this->PkCheck(lpObj, lpTargetObj) != FALSE)
	{
		if (g_ExtendedOptionSystem.AttackBefore(lpObj, lpTargetObj, MSBFlag) == false)
		{
			return FALSE;
		}
	}

	// Local integration: resolve the owner once after AttackBefore, before its first level/PK consumer.
	LPOBJ lpOwner = lpObj;

	if (lpObj->Type == OBJ_MONSTER)
	{
		if (lpObj->m_RecallMon >= 0 && ObjectMaxRange(lpObj->m_RecallMon) == TRUE)
		{
			lpOwner = &gObj[lpObj->m_RecallMon];
		}
	}

	if (lpTargetObj->Type == OBJ_MONSTER)
	{
		if (lpTargetObj->m_iMonsterBattleDelay > 0)
		{
			return TRUE;
		}

		if (lpTargetObj->Class == CORE_MAGRIFFI_CLASS && lpTargetObj->m_enCoreMagriffiStatus == EN_CORE_MAGRIFFI_STATUS_SUMMONING)
		{
			return TRUE;
		}

		if (lpTargetObj->Class == 200)
		{
			if (skill)
			{
				gObjMonsterStateProc(lpTargetObj, 7, lpObj->m_Index, 0);
			}
			else
			{
				gObjMonsterStateProc(lpTargetObj, 6, lpObj->m_Index, 0);
			}

			if (magicsend)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, skillSuccess);
			}

			return TRUE;
		}

		// dump 140562B46: the Power Chicken (808) takes no skill damage, and only from characters (the owner of a summon) with
		// Common.ini [MiscEvents] MinCharLevelToAttackPowerChicken total level
		if (lpTargetObj->Class == 808)
		{
			if (skill)
			{
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return TRUE;
			}

			LPOBJ lpLevelOwner = lpObj;

			if (lpOwner != lpObj && gObjIsConnected(lpOwner->m_Index) == TRUE)
			{
				lpLevelOwner = lpOwner;
			}

			if (gObjGetTotalLevel(lpLevelOwner) < g_ConfigRead.data.common.MinCharLevelToAttackPowerChicken)
			{
				GSProtocol.GCDamageSend(lpLevelOwner->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return TRUE;
			}
		}

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE) == TRUE)
		{
			BOOL bCheckAttackIsMagicType = gObjCheckAttackTypeMagic(lpObj->Class, skill);

			if (bCheckAttackIsMagicType == TRUE)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, 0);
				return TRUE;
			}

			if (lpTargetObj->Class == 673)
			{
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return TRUE;
			}
		}

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_MONSTER_MELEE_IMMUNE) == TRUE)
		{
			BOOL bCheckAttackIsMagicType = gObjCheckAttackTypeMagic(lpObj->Class, skill);

			if (bCheckAttackIsMagicType == FALSE)
			{
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return TRUE;
			}

			if (lpTargetObj->Class == 673)
			{
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return TRUE;
			}
		}

		if (lpTargetObj->m_MonsterSkillElementInfo.m_iSkillElementImmuneTime > 0)
		{
			if (lpTargetObj->m_MonsterSkillElementInfo.m_iSkillElementImmuneNumber == skill)
			{
				return TRUE;
			}
		}

		if (lpTargetObj->m_MonsterSkillElementInfo.m_iSkillElementImmuneAllTime > 0) // season4
		{
			GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 32, 0);
			return TRUE;
		}

		if (lpTargetObj->Class == 523)
		{
			return TRUE;
		}

		if (lpTargetObj->Class >= 524 && lpTargetObj->Class <= 528 && lpTargetObj->Class != 526)
		{
			if (g_ImperialGuardian.IsAttackAbleMonster(lpTargetObj->m_Index) == false)
			{
				return TRUE;
			}
		}
	}

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == false)
	{
		if (!gObjIsConnected(lpObj))
		{
			return FALSE;
		}

		if (lpObj->m_Change == 8)
		{
			skill = 1;
			lpMagic = &DefMagicInf[1];
			magicsend = 1;
		}

		gDarkSpirit[lpObj->m_Index - g_ConfigRead.server.GetObjectStartUserIndex()].SetTarget(lpTargetObj->m_Index);
		g_CMuunSystem.SetTarget(lpObj, lpTargetObj->m_Index);
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		if (!gObjIsConnected(lpTargetObj))
		{
			return FALSE;
		}
	}

	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER) // PLAYER VS MONSTER
	{
		if (lpObj->m_RecallMon >= 0)
		{
			if (lpObj->m_RecallMon == lpTargetObj->m_Index)
			{
				return FALSE;
			}
		}
	}

	if (!gObjAttackQ(lpTargetObj) && lpObj->m_bOffLevel == false)
	{
		return FALSE;
	}

	if (g_ConfigRead.antihack.EnableAttackBlockInSafeZone == TRUE)
	{
		BYTE btAttr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);

		if ((btAttr & 1) == 1)
		{
			if (lpMagic)
			{
				if (g_SkillSafeZone.CanUseSkill(lpObj, lpMagic) == false)
				{
					return FALSE;
				}
			}

			else
			{
				return FALSE;
			}
		}
	}

	if (lpObj->m_RecallMon >= 0)
	{
		gObjCallMonsterSetEnemy(lpObj, lpTargetObj->m_Index);
	}

	lpObj->m_TotalAttackCount++;

	if (AttackDamage == 0)
	{
		if (skill != 76)
		{
			if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INFINITY_ARROW) == FALSE && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INFINITY_ARROW_STR) == FALSE)
			{
				if (!this->DecreaseArrow(lpObj))
				{
					return FALSE;
				}
			}
		}
	}

	if (this->CheckAttackArea(lpObj, lpTargetObj) == FALSE)
	{
		return FALSE;
	}

	if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber) == FALSE && this->PkCheck(lpOwner, lpTargetObj) == FALSE)
	{
		return FALSE;
	}

	int Strength = 0;
	int Dexterity = 0;
	int Vitality = 0;
	int Energy = 0;

	if (lpObj->Type == OBJ_USER)
	{
		Strength = lpObj->m_PlayerData->Strength + lpObj->AddStrength;
		Dexterity = lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity;
		Vitality = lpObj->m_PlayerData->Vitality + lpObj->AddVitality;
		Energy = lpObj->m_PlayerData->Energy + lpObj->AddEnergy;
	}

	BOOL bIsOnDuel = gObjDuelCheck(lpObj, lpTargetObj);

	if (bIsOnDuel)
	{
		lpObj->m_iDuelTickCount = GetTickCount();
		lpTargetObj->m_iDuelTickCount = GetTickCount();
	}

	if (lpObj->pInventory[0].m_Type == ITEMGET(2, 5) && lpObj->pInventory[0].m_IsValidItem != false) // Crystal Sword
	{
		if ((rand() % 20) == 0)
		{
			skill = 7;
			lpMagic = &DefMagicInf[7];
			magicsend = 1;
		}
	}
	else if (lpObj->pInventory[1].m_Type == ITEMGET(2, 5) && lpObj->pInventory[1].m_IsValidItem != false) // Crystal Sword
	{
		if ((rand() % 20) == 0)
		{
			skill = 7;
			lpMagic = &DefMagicInf[7];
			magicsend = 1;
		}
	}

	MSBFlag = 0;
	MsgDamage = 0;
	skillSuccess = this->ResistanceCheck(lpObj, lpTargetObj, skill);
	BOOL skillIceArrowSuccess = skillSuccess;

	if (skill == 51 || skill == 424)
	{
		skillSuccess = 0;
	}

	BOOL bAllMiss = FALSE;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == TRUE && (lpObj->Authority & 0x20) != 0x20)
	{
		gObjUseSkill.RemoveCloakingEffect(lpObj->m_Index);
	}

	if (lpObj->Type == OBJ_MONSTER && lpObj->m_btEliteMonster == 1) // dump 140561A80: MonsterList EliteMonster debuffs
	{
		gObjUseSkill.SkillEliteMonster(lpObj->m_Index, lpTargetObj->m_Index);
	}

	BOOL bDamageReflect = FALSE;
	int iTargetDefense = 0;
	BOOL bPentagramBossMonster = FALSE;

	if (lpTargetObj->m_iPentagramAttributePattern == 2)
	{
		bPentagramBossMonster = TRUE;
	}

	if (AttackDamage > 0 || bPentagramBossMonster)
	{
		if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
		{
			if (g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
			{
				if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
				{
					if (lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE)
					{
						if (lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide)
						{
							if (g_CastleSiege.m_bCastleSiegeFriendlyFire == false)
							{
								AttackDamage = 0;
							}
							else
							{
								AttackDamage = AttackDamage * g_CastleSiege.CastleSiegeSelfDmgReductionPercent / 100;
							}
						}
						else if (g_ShieldSystemOn == 0)
						{
							AttackDamage = AttackDamage * g_CastleSiege.CastleSiegeDmgReductionPercent / 100;
						}
					}
				}
			}
			if (g_CastleSiege.GetCastleState() != CASTLESIEGE_STATE_STARTSIEGE)
			{
				if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER)
				{
					if (lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE)
					{
						if (lpTargetObj->Class == 277 || lpTargetObj->Class == 283)
						{
							return 0;
						}
					}
				}
			}
		}

		AttackDamage = g_ArcaBattle.GetPvPDamage(lpObj, lpTargetObj, AttackDamage); // dump 140561A80 (after the Castle Siege cut)
		AttackDamage = this->GetRateDamage(lpObj, lpTargetObj, AttackDamage, true); // sub_140561A80 14056D93C..14056DAA2.

		if (skill == 216)
		{
			if (g_ShieldSystemOn == TRUE)
			{
				if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
				{
					if (!this->MissCheckPvP(lpObj, lpTargetObj, skill, skillSuccess, magicsend, bAllMiss, 0))
					{
						return FALSE;
					}
				}

				else
				{
					if (!this->MissCheck(lpObj, lpTargetObj, skill, skillSuccess, magicsend, bAllMiss, 0))
					{
						return FALSE;
					}
				}
			}

			else
			{
				if (!this->MissCheck(lpObj, lpTargetObj, skill, skillSuccess, magicsend, bAllMiss, 0))
				{
					return FALSE;
				}
			}
		}
		if (skill != 79 && skill != 216 && !bPentagramBossMonster)
		{
			bDamageReflect = TRUE;
			MsgDamage = 4;
		}

		if (skill == 215 || skill == 455)
		{
			bCombo = 0;
		}

		if (bPentagramBossMonster)
		{
			AttackDamage = 0;
		}

		if (lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
		{
			lpTargetObj->Life -= AttackDamage;

			if (lpTargetObj->Life <= 0.0)
			{
				lpTargetObj->Life = 0.0;
			}
		}

		else
		{
			if (skill == 265 || skill == 564 || skill == 566)
			{
				int nSuccessRate = 0, nDecreaseSDRate = 0;
				g_LuaSkill.Call(lpObj->Class, "DragonSlasher_DecreaseSD", "uu>ii", lpObj, lpTargetObj, &nSuccessRate, &nDecreaseSDRate);

				if (rand() % 100 < nSuccessRate)
				{
					bDragonKickSDAttackSuccess = TRUE;
					int iDragonKickSDDamage = nDecreaseSDRate * lpTargetObj->iShield / 100;
					lpTargetObj->iShield -= iDragonKickSDDamage;
					lpTargetObj->Life -= AttackDamage;
					iTotalShieldDamage += iDragonKickSDDamage;
				}

				else
				{
					iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, AttackDamage);
					lpTargetObj->iShield -= (int)iTempShieldDamage;
					lpTargetObj->Life -= AttackDamage - iTempShieldDamage;
					iTotalShieldDamage += iTempShieldDamage;
				}
			}

			else
			{
				iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, AttackDamage);
				lpTargetObj->iShield -= (int)iTempShieldDamage;
				lpTargetObj->Life -= AttackDamage - iTempShieldDamage;
				iTotalShieldDamage += iTempShieldDamage;
			}

			if (lpTargetObj->Life <= 0.0)
			{
				lpTargetObj->Life = 0.0;
			}
		}

		if (AttackDamage >= 5 && lpTargetObj->Type == OBJ_USER && (rand() % 100) < g_ConfigRead.calc.DamageStuckRate[lpTargetObj->Class])
		{
			MSBFlag = gObjDamageStuck(lpTargetObj, false);
		}
	}

	else if (AttackDamage == 0)
	{
		if (g_ShieldSystemOn == TRUE)
		{
			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				if (!this->MissCheckPvP(lpObj, lpTargetObj, skill, skillSuccess, magicsend, bAllMiss, RFAttack, HitCount))
				{
					if (lpObj->m_iPentagramMainAttribute > 0 && byPentagramAttack == TRUE)
					{
						MsgDamage |= this->GetHitDamageFlag(RFAttack, HitCount); // dump 1405633A0
						this->PentagramAttack(lpObj, lpTargetObj, lpMagic, 0, MsgDamage, 0, 0);
					}

					return FALSE;
				}
			}
			else
			{
				if ((lpObj->Type != OBJ_MONSTER || !lpObj->m_iPentagramMainAttribute) && !this->MissCheck(lpObj, lpTargetObj, skill, skillSuccess, magicsend, bAllMiss, RFAttack, HitCount)) // ?
				{
					if (lpObj->m_iPentagramMainAttribute > 0 && byPentagramAttack == TRUE)
					{
						MsgDamage |= this->GetHitDamageFlag(RFAttack, HitCount); // dump 1405633A0
						this->PentagramAttack(lpObj, lpTargetObj, lpMagic, 0, MsgDamage, 0, 0);
					}

					return FALSE;
				}
			}
		}
		else
		{
			if (!this->MissCheck(lpObj, lpTargetObj, skill, skillSuccess, magicsend, bAllMiss, RFAttack, HitCount))
			{
				if (lpObj->m_iPentagramMainAttribute > 0 && byPentagramAttack == TRUE)
				{
					MsgDamage |= this->GetHitDamageFlag(RFAttack, HitCount); // dump 1405633A0
					this->PentagramAttack(lpObj, lpTargetObj, lpMagic, 0, MsgDamage, 0, 0);
				}

				return FALSE;
			}
		}

		// 4th tree Absorb Life 628.. / Absorb Shield 629.. of a player on half of its hits (dump 1405633E0)
		if (lpObj->Type == OBJ_USER && (rand() & 1) == 0)
		{
			float fAbsorbLife = 0.0f;
			float fAbsorbShield = 0.0f;

			if (lpObj->Life < lpObj->MaxLife + lpObj->AddLife)
			{
				fAbsorbLife = lpObj->m_PlayerData->m_MPSkillOpt.fMpsAbsorbLife;

				if (fAbsorbLife > 0.0f)
				{
					lpObj->Life += fAbsorbLife;

					if (lpObj->Life > lpObj->MaxLife + lpObj->AddLife)
					{
						lpObj->Life = lpObj->MaxLife + lpObj->AddLife;
					}
				}
			}

			if (lpObj->iShield < lpObj->iMaxShield + lpObj->iAddShield)
			{
				fAbsorbShield = lpObj->m_PlayerData->m_MPSkillOpt.fMpsAbsorbShield;

				if (fAbsorbShield > 0.0f)
				{
					lpObj->iShield = (int)((float)lpObj->iShield + fAbsorbShield);

					if (lpObj->iShield > lpObj->iMaxShield + lpObj->iAddShield)
					{
						lpObj->iShield = lpObj->iMaxShield + lpObj->iAddShield;
					}
				}
			}

			if (fAbsorbLife > 0.0f || fAbsorbShield > 0.0f)
			{
				GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
			}
		}

		if ((skill == 51 || skill == 424) && skillIceArrowSuccess == TRUE)
		{
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STONE, 0, 0, 0, 0, 7);
			lpTargetObj->lpAttackObj = lpObj;
			lpTargetObj->PathCount = 0;
			lpTargetObj->PathStartEnd = 0;
			skillSuccess = TRUE;

			gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
		}

		int iOriginTargetDefense = 0;
		int targetdefense = this->GetTargetDefense(lpObj, lpTargetObj, MsgDamage, iOriginTargetDefense);

		// dump 140561A80: a target under Berserker (81) / Berserker Strengthener (150) loses FormulaData Character 3 of its energy
		// times energy / 3 of defense (not with Berserker Proficiency 152)
		if (lpTargetObj->Type == OBJ_USER && (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BERSERKER) == TRUE || gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BERSERKER_STR) == TRUE))
		{
			int iEnergy = lpTargetObj->m_PlayerData->Energy + lpTargetObj->AddEnergy;
			double dArg = iEnergy;
			double dValue = 0.0;

			g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 3, &dArg, 1, dValue);

			float fDecrease = (float)(dValue * (double)(float)(iEnergy / 3));

			targetdefense = (int)((float)targetdefense - fDecrease);
			iOriginTargetDefense = (int)((float)iOriginTargetDefense - fDecrease);
		}

		// dump 140561A80: Innovation 77 / 163 / 305 subtract their value
		int iCurseValue = 0;
		gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_CURSED_DEFENSE_DOWN, &iCurseValue, 0);
		targetdefense -= iCurseValue;
		iOriginTargetDefense -= iCurseValue;

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INNOVATE) == true)
		{
			iCurseValue = 0;
			gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_INNOVATE, &iCurseValue, NULL);
			targetdefense -= iCurseValue;
			iOriginTargetDefense -= iCurseValue;
		}

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INNOVATION_MASTERY) == true)
		{
			iCurseValue = 0;
			gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_INNOVATION_MASTERY, &iCurseValue, NULL);
			targetdefense -= iCurseValue;
			iOriginTargetDefense -= iCurseValue;
		}

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_ELITE_MONSTER_DEFENSE_DECREASE) == true) // dump 140561A80: elite monster debuff, %
		{
			iCurseValue = 0;
			gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_ELITE_MONSTER_DEFENSE_DECREASE, &iCurseValue, NULL);
			targetdefense -= targetdefense * iCurseValue / 100;
			iOriginTargetDefense -= iOriginTargetDefense * iCurseValue / 100;
		}

		iTargetDefense = iOriginTargetDefense;

		if (skill == 19 || skill == 20 || skill == 21 || skill == 23 || skill == 56 || skill == 41 || skill == 47 || skill == 42 || skill == 49 || skill == 43 || skill == 22 || skill == 55 || skill == 44 || skill == 57 || skill == 74 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill) == 330 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill) == 481 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill) == 336 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill) == 331 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill) == 490 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill) == 482 || skill == 235 || skill == 232 || skill == 236 || skill == 238 || skill == 326 || skill == 327 || skill == 328 || skill == 329 || skill == 479 || skill == 337 || skill == 332 || skill == 333 || skill == 344 || skill == 346 || skill == 411 || skill == 431 || skill == 492 || skill == 494 || skill == 523 || skill == 493)
		{
			AttackDamage = this->GetAttackDamage(lpObj, lpTargetObj, targetdefense, MsgDamage, lpMagic, NULL, iAttackType); // dump 140563E50

			if (AttackDamage > 0)
			{
				gObjWeaponDurDown(lpObj, lpTargetObj, 0);
			}
		}
		else if (skill == 76 && lpObj->Type == OBJ_USER) // pluzzmanton
		{
			int iFenrirAttackDmg = 0;

			if (lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA || lpObj->Class == CLASS_RAGEFIGHTER)
			{
				iFenrirAttackDmg = lpObj->m_PlayerData->Strength / 3 + lpObj->m_PlayerData->Dexterity / 5 + lpObj->m_PlayerData->Vitality / 5 + lpObj->m_PlayerData->Energy / 7; // #formula
			}
			else if (lpObj->Class == CLASS_WIZARD || lpObj->Class == CLASS_SUMMONER)
			{
				iFenrirAttackDmg = lpObj->m_PlayerData->Strength / 5 + lpObj->m_PlayerData->Dexterity / 5 + lpObj->m_PlayerData->Vitality / 7 + lpObj->m_PlayerData->Energy / 3; // #formula
			}
			else if (lpObj->Class == CLASS_ELF)
			{
				iFenrirAttackDmg = lpObj->m_PlayerData->Strength / 5 + lpObj->m_PlayerData->Dexterity / 3 + lpObj->m_PlayerData->Vitality / 7 + lpObj->m_PlayerData->Energy / 5; // #formula
			}
			else // Dark Lord
			{
				iFenrirAttackDmg = lpObj->m_PlayerData->Strength / 5 + lpObj->m_PlayerData->Dexterity / 5 + lpObj->m_PlayerData->Vitality / 7 + lpObj->m_PlayerData->Energy / 3 + lpObj->Leadership / 3; // #formula
			}

			if (iFenrirAttackDmg < 0)
			{
				iFenrirAttackDmg = 0;
			}

			int CritDamage = lpObj->m_CriticalDamage;

			if (lpTargetObj->Type == OBJ_USER)
			{
				CritDamage -= lpTargetObj->m_PlayerData->m_Resistance_Critical;
			}

			if (CritDamage > 0)
			{
				if ((rand() % 100) < CritDamage)
				{
					MsgDamage = 3;
				}
			}

			int ExtDamage = lpObj->m_ExcelentDamage;

			if (lpTargetObj->Type == OBJ_USER)
			{
				ExtDamage -= lpTargetObj->m_PlayerData->m_Resistance_Excellent;
			}

			if (ExtDamage > 0)
			{
				if ((rand() % 100) < ExtDamage)
				{
					MsgDamage = 2;
				}
			}

			if (MsgDamage == 3) // Critical Damage
			{
				AttackDamage = iFenrirAttackDmg + lpMagic->m_DamageMax;
				AttackDamage += lpObj->m_PlayerData->SetOpAddCriticalDamage;
				// dump 140561A80 does not read the buffs 5 / 148 / 149 here (they only raise the critical rate in CalcCharacter)
				AttackDamage += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddCriticalDamage;
				AttackDamage -= targetdefense;
			}
			else if (MsgDamage == 2) // Excellent
			{
				AttackDamage = iFenrirAttackDmg + lpMagic->m_DamageMax;
				AttackDamage += AttackDamage * 20 / 100;
				AttackDamage += lpObj->m_PlayerData->SetOpAddExDamage;
				AttackDamage -= targetdefense;
			}
			else
			{
				AttackDamage = (iFenrirAttackDmg + lpMagic->m_DamageMin) + (rand() % (lpMagic->m_DamageMax - lpMagic->m_DamageMin + 1));
				AttackDamage -= targetdefense;
			}
		}
		else
		{
			// the 9.5 code only knew the Dark Wizard and the Magic Gladiator here: the skills of the newer magic classes took the
			// physical damage. Same class list as GetExtraDamage
			if (this->IsMagicClass(lpObj->Class) == true && skill)
			{
				AttackDamage = this->GetAttackDamageWizard(lpObj, lpTargetObj, targetdefense, lpMagic, MsgDamage);

				if (AttackDamage > 0)
				{
					gObjWeaponDurDown(lpObj, lpTargetObj, 1);
				}
			}

			else if (lpObj->Class == CLASS_SUMMONER && skill)
			{
				AttackDamage = this->GetAttackDamageSummoner(lpObj, lpTargetObj, targetdefense, lpMagic, MsgDamage);

				if (AttackDamage > 0)
				{
					gObjWeaponDurDown(lpObj, lpTargetObj, 1);
				}
			}

			else
			{
				AttackDamage = this->GetAttackDamage(lpObj, lpTargetObj, targetdefense, MsgDamage, lpMagic, NULL, iAttackType); // dump 140563E50

				if (AttackDamage > 0)
				{
					gObjWeaponDurDown(lpObj, lpTargetObj, 0);
				}

				// EvoMon skill element 0x18 raises the next hit
				if (g_EvoMonRenewal.IsAnyEvolutionMonster(lpObj->Class) == true && lpObj->m_nEvoMonSkillPercent >= 0)
				{
					AttackDamage += AttackDamage * lpObj->m_nEvoMonSkillPercent / 100;
					lpObj->m_nEvoMonSkillPercent = 0;
				}
			}
		}

		if (MsgDamage == 3)
		{
			int iOption = 0;

			if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_PCS_SCROLL_CRITICAL, &iOption, 0))
			{
				AttackDamage += iOption * AttackDamage / 100;
			}

			iOption = 0;
			if (gObjGetValueOfBuffIndex(lpObj, 122, &iOption, 0))
			{
				AttackDamage += iOption * AttackDamage / 100;
			}

			iOption = 0;
			if (gObjGetValueOfBuffIndex(lpObj, 202, &iOption, 0))
			{
				AttackDamage += iOption * AttackDamage / 100;
			}

			int iMuunEffectValue = 0; // dump 1405640AB / 1405640DD (3 / 10: 14056423E / 140564270): the attacked object as the Muun target

			if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, MUUN_INC_CRITICAL_DAMAGE, &iMuunEffectValue, 0, lpTargetObj) == TRUE)
			{
				AttackDamage += iMuunEffectValue;
			}

			if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, MUUN_INC_CRITICAL_DAMAGE_NONPVP, &iMuunEffectValue, 0, lpTargetObj) == TRUE)
			{
				AttackDamage += iMuunEffectValue;
			}
		}

		else if (MsgDamage == 2)
		{
			int iOption = 0;

			if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_PCS_SCROLL_EXCELLENT, &iOption, 0))
			{
				AttackDamage += iOption * AttackDamage / 100;
			}

			iOption = 0;
			if (gObjGetValueOfBuffIndex(lpObj, 123, &iOption, 0))
			{
				AttackDamage += iOption * AttackDamage / 100;
			}

			iOption = 0;
			if (gObjGetValueOfBuffIndex(lpObj, 203, &iOption, 0))
			{
				AttackDamage += iOption * AttackDamage / 100;
			}

			int iMuunEffectValue = 0;

			if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, MUUN_INC_EXCELLENT_DAMAGE, &iMuunEffectValue, 0, lpTargetObj) == TRUE)
			{
				AttackDamage += iMuunEffectValue;
			}

			if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, MUUN_INC_EXCELLENT_DAMAGE_NONPVP, &iMuunEffectValue, 0, lpTargetObj) == TRUE)
			{
				AttackDamage += iMuunEffectValue;
			}
		}

		if (bAllMiss)
		{
			AttackDamage = (AttackDamage * 30) / 100;
		}

		int tlevel;

		if (lpObj->Type == OBJ_USER)
		{
			tlevel = (lpObj->Level + lpObj->m_PlayerData->MasterLevel) / 10;
		}

		else
		{
			tlevel = lpObj->Level / 10;
		}

		if (tlevel < 1)
		{
			tlevel = 1;
		}

		if (AttackDamage < tlevel)
		{
			if (g_ConfigRead.calc.EnableLevelBasedDmg == true) // dump 1405642FF: CalcCharacter.ini [General] EnableLevelBasedDmg
			{
				AttackDamage = tlevel;
			}
		}

		if (lpTargetObj->DamageMinus)
		{
			if (lpTargetObj->DamageMinus > g_ConfigRead.calc.MaximumDamageDec)
			{
				lpTargetObj->DamageMinus = g_ConfigRead.calc.MaximumDamageDec;
			}
			AttackDamage -= ((AttackDamage * (int)lpTargetObj->DamageMinus) / 100);
		}

		if (lpTargetObj->m_iDamageDecrease != 0) // S22 flat decrease (dump 140564374)
		{
			AttackDamage -= lpTargetObj->m_iDamageDecrease;
		}

		if (lpTargetObj->m_SkillNumber == 18)
		{
			if (AttackDamage > 1)
			{
				g_LuaSkill.CallDamage(lpTargetObj, lpObj, "Defense", AttackDamage); // Defense(oPlayer = shield user, oTarget = attacker, InDamage) -> OutDamage
			}
		}

		gObjSpriteDamage(lpTargetObj, AttackDamage);

		if (lpTargetObj->m_btInvenPetPos != 0 && lpTargetObj->m_wInvenPet != (WORD)-1)
		{
			gObjInvenPetDamage(lpTargetObj, AttackDamage);
		}

		// dump 14056441C..140564439: a ridden guardian (obj+4070) loses durability too (14069F3A0)
		if (lpTargetObj->m_btGuardianPetPos != 0 && lpTargetObj->m_wInvenPet != (WORD)-1)
		{
			gObjGuardianPetDamage(lpTargetObj, AttackDamage);
		}

		g_CMuunSystem.MuunItemDamage(lpTargetObj, AttackDamage);

		if (gObjSatanSprite(lpObj) == TRUE)
		{
			if (lpObj->Class != CLASS_RAGEFIGHTER)
			{
				lpObj->Life -= 3.0f;
			}

			else
			{
				if (skill == 263 ||
					skill == 559 ||
					skill == 563 ||
					skill == 269 ||
					skill == 262 ||
					skill == 558 ||
					skill == 562)
				{
					lpObj->Life -= 4.0f;
				}

				else if (skill == 265 || skill == 564 || skill == 566)
				{
					lpObj->Life -= 100.0f;
				}

				else if (skill == 260 || skill == 261 || skill == 264 || skill == 551 || skill == 554 || skill == 552 || skill == 555 || skill == 560 || skill == 561 || skill == 270)
				{
					lpObj->Life -= 2.0f;
				}

				else
				{
					lpObj->Life -= 3.0f;
				}
			}

			if (lpObj->Life < 0.0f)
			{
				lpObj->Life = 0.0f;
			}
			else
			{
				AttackDamage = AttackDamage + ((AttackDamage * g_ConfigRead.pet.SatanAddDamage) / 100); //
			}

			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}

		if (lpObj->Type == OBJ_USER && byReflect == 0) // S22 Plugins\ExtendedOptionSystem.xml options 2 / 3 / 46 / 6 / 56 (dump 140564616)
		{
			g_ExtendedOptionSystem.AttackAfterDamage(lpObj, lpTargetObj, AttackDamage);
			g_VipSystem.AttackDamageExt(lpObj, lpTargetObj, AttackDamage); // VIPSystem.xml CharExtRules PvP / PvM damage (dump 140564906)
		}

		if (gObjAngelSprite(lpTargetObj) == TRUE)
		{
			if (AttackDamage > 1)
			{
				AttackDamage = AttackDamage * (100 - g_ConfigRead.pet.AngelAddDefense) / 100; // GuardianAngelDamageAbsorbPercent
			}
		}

		// dump 140564A6C: received damage decrease % of the attacked player (PlayerData+73280: buff effect 52, HuntPoint Damage Reduction)
		if (lpTargetObj->Type == OBJ_USER && AttackDamage > 1 && lpTargetObj->m_PlayerData->m_iDecreaseDamagePercent > 0)
		{
			AttackDamage = AttackDamage * (100 - lpTargetObj->m_PlayerData->m_iDecreaseDamagePercent) / 100;
		}

		// dump 140564AEB / 140564B5D: Muun options 51 and 54 (Damage Absorption, Damage Absorption Non-PvP) of the attacked player
		if (AttackDamage > 1)
		{
			int iEffectValue = 0;

			if (g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_DEC_ENEMY_ATTACK_SKILL, &iEffectValue, NULL) == TRUE)
			{
				AttackDamage = AttackDamage * (100 - iEffectValue) / 100;
			}

			if (AttackDamage > 1 && g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_DEC_ENEMY_ATTACK_SKILL_NONPVP, &iEffectValue, NULL) == TRUE)
			{
				AttackDamage = AttackDamage * (100 - iEffectValue) / 100;
			}
		}

		if (gObjSafeGuardSprite(lpTargetObj) == TRUE)
		{
			if (AttackDamage > 1)
			{
				AttackDamage = AttackDamage * (100 - g_ConfigRead.pet.SafeGuardAddDefense) / 100;
			}
		}

		if (gObjWingSprite(lpObj) == TRUE)
		{
			CItem* lpWing = &lpObj->pInventory[7];

			int LifeDec = 0;

			g_ConfigRead.m_ItemCalcLua.Generic_Call("Wings_DecreaseHP", "iiii>i", lpWing->m_Type, (int)lpWing->m_Durability, lpObj->Class, skill, &LifeDec); // dump 140692260
			lpObj->Life -= LifeDec;

			if (lpObj->Life < 0.0f)
			{
				lpObj->Life = 0.0f;
			}

			else
			{
				this->WingIncreaseDamage(lpWing, AttackDamage);
			}

			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}

		if (lpTargetObj->Type == OBJ_USER && lpTargetObj->m_btGuardianPetPos < INVENTORY_SIZE &&
			ItemAttribute[lpTargetObj->pInventory[lpTargetObj->m_btGuardianPetPos].m_Type].ItemKindB == 79) // dump: HP recovery option of the guardian
		{
			g_ItemOptionTypeMng.GuardianHPRecovery(lpTargetObj);
		}

		if (gObjWingSprite(lpTargetObj) == TRUE)
		{
			CItem* lpWing = &lpTargetObj->pInventory[7];

			if (AttackDamage > 1)
			{
				this->WingAbsorbDamage(lpTargetObj, lpWing, AttackDamage);
			}

			if (lpTargetObj->Type == OBJ_USER)
			{
				float fHPRecoveryRate = 0.0;

				if (lpTargetObj->m_PlayerData->m_WingExcOption.iWingOpRecoveryHP != 0)
				{
					bHaveWingOption_FullHP = TRUE;
					fHPRecoveryRate = lpTargetObj->m_PlayerData->m_WingExcOption.iWingOpRecoveryHP;
				}

				if (lpTargetObj->Class == CLASS_RAGEFIGHTER)
				{
					if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverHPRate_Monk > 0.0)
					{
						fHPRecoveryRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverHPRate_Monk;
					}
				}

				else if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverHPRate > 0.0)
				{
					fHPRecoveryRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverHPRate;
				}

				fHPRecoveryRate += g_AbilityCard.GetOptionValue(lpTargetObj, ABILITY_CARD_OPT_FULL_LIFE_RECOVERY_RATE); // dump 140564D48

				if (rand() % 100 < fHPRecoveryRate)
				{
					gObjAddMsgSendDelay(lpTargetObj, 13, lpTargetObj->m_Index, 100, 0);
				}

				float fManaRecoveryRate = 0.0;

				if (lpTargetObj->m_PlayerData->m_WingExcOption.iWingOpRecoveryMana != 0)
				{
					bHaveWingOption_FullMana = TRUE;
					fManaRecoveryRate = lpTargetObj->m_PlayerData->m_WingExcOption.iWingOpRecoveryMana;
				}

				if (lpTargetObj->Class == CLASS_RAGEFIGHTER)
				{
					if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverManaRate_Monk > 0.0)
					{
						fManaRecoveryRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverManaRate_Monk;
					}
				}

				else if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverManaRate > 0.0)
				{
					fManaRecoveryRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverManaRate;
				}

				fManaRecoveryRate += g_AbilityCard.GetOptionValue(lpTargetObj, ABILITY_CARD_OPT_FULL_MANA_RECOVERY_RATE); // dump 140564DD8

				if (rand() % 100 < fManaRecoveryRate)
				{
					gObjAddMsgSendDelay(lpTargetObj, 14, lpTargetObj->m_Index, 100, 0);
				}
			}
		}

		if (lpTargetObj->Type == OBJ_USER)
		{
			if (bHaveWingOption_FullHP == FALSE)
			{
				float fHPRecoveryRate = 0.0;

				if (lpTargetObj->Class == CLASS_RAGEFIGHTER)
				{
					if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverHPRate_Monk > 0.0)
					{
						fHPRecoveryRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverHPRate_Monk;
					}
				}

				else if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverHPRate > 0.0)
				{
					fHPRecoveryRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverHPRate;
				}

				fHPRecoveryRate += g_AbilityCard.GetOptionValue(lpTargetObj, ABILITY_CARD_OPT_FULL_LIFE_RECOVERY_RATE); // dump 140564D48

				if (rand() % 100 < fHPRecoveryRate)
				{
					gObjAddMsgSendDelay(lpTargetObj, 13, lpTargetObj->m_Index, 100, 0);
				}
			}

			if (bHaveWingOption_FullMana == FALSE)
			{
				float fManaRecoveryRate = 0.0;

				if (lpTargetObj->Class == CLASS_RAGEFIGHTER)
				{
					if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverManaRate_Monk > 0.0)
					{
						fManaRecoveryRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverManaRate_Monk;
					}
				}

				else if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverManaRate > 0.0)
				{
					fManaRecoveryRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverManaRate;
				}

				fManaRecoveryRate += g_AbilityCard.GetOptionValue(lpTargetObj, ABILITY_CARD_OPT_FULL_MANA_RECOVERY_RATE); // dump 140564DD8

				if (rand() % 100 < fManaRecoveryRate)
				{
					gObjAddMsgSendDelay(lpTargetObj, 14, lpTargetObj->m_Index, 100, 0);
				}
			}

			// dump 140564E38: Common.ini [Custom] IsmrDoc, muun option 100 of the attacker adds damage %, 101 of the target
			// takes it off (at most 100). Both calls go to the second build of GetMuunItemValueOfOptType (dump 140551520, from
			// 140564E63 / 140564EC1), which only returns 1 when the summed value is > 0 (140551707)
			if (g_ConfigRead.data.common.IsmrDoc == true)
			{
				int iMuunValue = 0;

				if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, 100, &iMuunValue, NULL, lpTargetObj) == true && iMuunValue > 0)
				{
					AttackDamage += AttackDamage * iMuunValue / 100;
				}

				if (g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, 101, &iMuunValue, NULL, lpTargetObj) == true && iMuunValue > 0)
				{
					if (iMuunValue > 100)
					{
						iMuunValue = 100;
					}

					AttackDamage = AttackDamage * (100 - iMuunValue) / 100;
				}
			}

			if (lpObj->Type == OBJ_USER && lpObj->Class == CLASS_RAGEFIGHTER)
			{
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverSDRate_Monk > 0.0)
				{
					if (rand() % 100 < lpObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverSDRate_Monk)
					{
						gObjAddMsgSendDelay(lpObj, 15, lpTargetObj->m_Index, 100, 0);
					}
				}
			}

			else if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverSDRate > 0.0)
			{
				if (rand() % 100 < lpObj->m_PlayerData->m_MPSkillOpt.iMpsRecoverSDRate)
				{
					gObjAddMsgSendDelay(lpObj, 15, lpTargetObj->m_Index, 100, 0);
				}
			}
		}

		if (gObjDenorantSprite(lpObj))
		{
			lpObj->Life -= 1.0f;

			if (lpObj->Life < 0.0f)
			{
				lpObj->Life = 0.0f;
			}
			else
			{
				AttackDamage = AttackDamage * (100 + g_ConfigRead.pet.DinorantDamageIncrease) / 100; // S22 PetSettings.ini DinorantDamageIncreasePercent (dump 1405650A2, was a fixed 115, audit fix)
			}

			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}

		g_VipSystem.AbsorbDamageExt(lpTargetObj, AttackDamage); // VIPSystem.xml CharExtRules AbsorptionBonus (dump 1405650FD)

		if (lpTargetObj->Type == OBJ_USER) // extended option 25 of the attacked player (dump 14056517D)
		{
			g_ExtendedOptionSystem.ApplyPvPAbsorb(lpObj, lpTargetObj, AttackDamage);
		}

		if (gObjDenorantSprite(lpTargetObj))
		{
			CItem* lpDinorant = &lpTargetObj->pInventory[lpTargetObj->m_btInvenPetPos];
			int dinorantdecdamage = 100 - g_ConfigRead.pet.DinorantDamageAbsorb - lpDinorant->IsDinorantReduceAttackDamaege(); // S22 PetSettings.ini (was 90 - 5)

			if (dinorantdecdamage < 0) // dump 140565216: the rest of the damage stays within 0..100
			{
				dinorantdecdamage = 0;
			}
			else if (dinorantdecdamage > 100)
			{
				dinorantdecdamage = 100;
			}

			lpObj->Life -= 1.0f;

			if (lpObj->Life < 0.0f)
			{
				lpObj->Life = 0.0f;
			}
			else
			{
				AttackDamage = AttackDamage * dinorantdecdamage / 100;
			}

			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}

		if (gObjDarkHorse(lpTargetObj))
		{
			CItem* lpDarkHorse = &lpTargetObj->pInventory[lpTargetObj->m_btDarkHorsePos]; // gObjDarkHorse reads the Dark Horse slot (obj+4069)
			int decdamage = 100 - ((lpDarkHorse->m_PetItem_Level + 30) / 2);

			lpTargetObj->Life -= 1.0f;

			if (lpTargetObj->Life < 0.0f)
			{
				lpTargetObj->Life = 0.0f;
			}
			else
			{
				AttackDamage = AttackDamage * decdamage / 100;
			}

			GSProtocol.GCReFillSend(lpTargetObj->m_Index, lpTargetObj->Life, 0xFF, 0, lpTargetObj->iShield);
		}

		if (lpTargetObj->Type == OBJ_MONSTER && lpTargetObj->m_btDamageAbsorption != 0) // dump 140561A80: MonsterList DamageAbsorption %
		{
			AttackDamage -= AttackDamage * lpTargetObj->m_btDamageAbsorption / 100;

			if (AttackDamage < 0)
			{
				AttackDamage = 0;
			}
		}

		if (lpTargetObj->Live)
		{
			// S22 Scripts\Skills: Name(oPlayer, oTarget, InDamage) -> OutDamage (dump GameProtocol::CGBeattackRecv) replaces the
			// 9.5 per skill bonus; the side effects of the switch stay
			INT64 iSplashDamage = 0;
			int iSkillTreeValue = (lpMagic != NULL && g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(skill) == true) ? (int)g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(skill), lpMagic->m_Level) : 0; // dump xmm6 (LABEL_906)
			bool bScriptDamage = g_LuaSkill.CallSkillDamage(lpObj, lpTargetObj, skill, AttackDamage, RFAttack, bCombo, &iSplashDamage, iSkillTreeValue);

			if ((skill == 274 || skill == 692 || skill == 695 || skill == 1117) && RFAttack + 1 == HitCount) // Magic Pin / Strengthener / Mastery / Enhancement: 281 on the last hit (dump 140566521 / 140568B46, LABEL_1001 shared by 692 / 695 / 1117)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, 281, lpTargetObj->m_Index, TRUE);
			}

			if (skill == 271 || skill == 687 || skill == 690) // Spin Step (dump 539012 / 539607 / 539647)
			{
				if (skill == 690 && lpMagic != NULL) // the mastery adds its master value
				{
					iSplashDamage = (INT64)((double)iSplashDamage + g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(skill), lpMagic->m_Level));
				}

				if (iSplashDamage > 0) // 0 would make the explosion compute its own damage
				{
					gObjUseSkill.SpinStepSplash(lpObj, lpTargetObj, iSplashDamage);
				}
			}

			switch (skill)
			{
				case 214:
				{
					int LifeChange = 0;

					g_LuaSkill.Call(lpObj->Class, "DrainLife", "uul>i", lpObj, lpTargetObj, (__int64)AttackDamage, &LifeChange); // DrainLife(oPlayer, oTarget, InDamage) -> LifeChange

					lpObj->Life += LifeChange;

					if ((lpObj->MaxLife + lpObj->AddLife) < lpObj->Life)
					{
						lpObj->Life = lpObj->MaxLife + lpObj->AddLife;
					}

					GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
				}
				break;
				case 216:
					gObjUseSkill.SplashDamage(lpObj, lpTargetObj, 216, AttackDamage, 1, 50);
					break;
				case 219:
				{
					int SuccessRate = 0;
					int Time = 0;

					g_LuaSkill.Call(lpObj->Class, "Sleep", "uui>ii", lpObj, lpTargetObj, lpObj->m_CurseSpell, &SuccessRate, &Time); // Sleep(oPlayer, oTarget, Curse) -> SuccessRate, Time

					if (SuccessRate >= rand() % 100)
					{
						if (Time >= 0)
						{
							if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE) == false && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE_STR) == false)
							{
								if (gObjCheckPowerfulEffect(lpTargetObj, BUFFTYPE_SLEEP, Time, 0) == TRUE)
								{
									GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_SLEEP, lpTargetObj->m_Index, 0);
								}
								else
								{
									gObjAddBuffEffect(lpTargetObj, BUFFTYPE_SLEEP, EFFECTTYPE_SLEEP, Time, 0, 0, Time);
								}
							}
						}
						else
						{
							GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
						}
					}
					else
					{
						GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
					}
				}
					return 0;
				case AT_SKILL_CHAIN_LIGHTING:
					bCombo = (gComboAttack.CheckCombo(lpObj->m_Index, skill) != FALSE) ? TRUE : FALSE; // dump 140565D0F (1403732A0)
					break;
				case 223:
				{
					lpTargetObj->lpAttackObj = lpObj;
					int DOT = 0, Time = 0;
					g_LuaSkill.Call(lpObj->Class, "Explosion_Dot", "uul>ii", lpObj, lpTargetObj, (__int64)AttackDamage, &DOT, &Time);
					gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FIREDOT, EFFECTTYPE_GIVE_DMG_TICK, DOT, 0, 0, Time);
				}
				break;
				case 224:
				{
					if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE) == false && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE_STR) == false)
					{
						lpTargetObj->lpAttackObj = lpObj;
						int DOT = 0, Time = 0;
						g_LuaSkill.Call(lpObj->Class, "Requiem_Dot", "uul>ii", lpObj, lpTargetObj, (__int64)AttackDamage, &DOT, &Time);
						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BLOODDOT, EFFECTTYPE_GIVE_DMG_TICK, DOT, 0, 0, Time);
					}
				}
				break;
				case 293:  // Bat Flock
				case 781:  // Bat Flock Strengthener
				case 782:  // Bat Flock Mastery
				case 1159: // Bat Flock Enhancement
				case 2071: // Pierce Attack of Saturation
				{
					// dump 140561A80: FormulaData Character 9 of the attacker energy (0 for a monster) goes through Name_Dot(oPlayer,
					// oTarget, InDamage, DOT) and a value over 0 is a damage tick buff 315 for BatFlockDotDamageTime seconds, plus the
					// master value (782) or the 4th tree value one step up its brand chain (1159 / 2071, 14051C3B0)
					lpTargetObj->lpAttackObj = lpObj;

					double dEnergy = (lpObj->Type == OBJ_USER) ? (double)(lpObj->m_PlayerData->Energy + lpObj->AddEnergy) : 0.0;
					double dDot = 0.0;

					g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 9, &dEnergy, 1, dDot);

					__int64 i64Dot = (__int64)dDot;
					int iTime = gObjUseSkill.m_SkillData.BatFlockDotDamageTime;

					if (skill == 782 && lpMagic != NULL)
					{
						iTime = (int)(g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(skill), lpMagic->m_Level) + (float)iTime);
					}

					else if (skill == 1159 || skill == 2071)
					{
						iTime = (int)(g_SkillTree4th.GetBrandSkillValue(lpObj, skill, 1) + (float)iTime);
					}

					const char* szDot = (skill == 293) ? "BatFlock_Dot" : (skill == 781) ? "BatFlockStrengthener_Dot"
																	  : (skill == 782)	 ? "BatFlockMastery_Dot"
																	  : (skill == 1159)	 ? "BatFlockEnhancement_Dot"
																						 : "PierceAttackOfSaturation_Dot";

					g_LuaSkill.Call(lpObj->Class, szDot, "uull>l", lpObj, lpTargetObj, (__int64)AttackDamage, i64Dot, &i64Dot);

					if (i64Dot > 0)
					{
						int iDot = (i64Dot > 2000000000) ? g_ConfigRead.calc.MaxDamageCap : (int)i64Dot;

						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BAT_FLOCK, EFFECTTYPE_GIVE_DMG_TICK, iDot, 0, 0, iTime, lpObj->m_Index);
					}
				}
				break;
				case 225:
					if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_FREEZE) == FALSE)
					{
						lpTargetObj->lpAttackObj = lpObj;
						lpTargetObj->DelayLevel = 1;
						lpTargetObj->DelayActionTime = 1000;
						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FREEZE, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, 2);
					}
					break;
				case 230:
					gObjAddBuffEffect(lpTargetObj, BUFFTYPE_LIGHTNINGSHOCK, 0, 0, 0, 0, 1);
					break;
				case 232:
					lpTargetObj->lpAttackObj = lpObj;
					lpTargetObj->DelayLevel = 1;
					lpTargetObj->DelayActionTime = 1000;
					gObjAddBuffEffect(lpTargetObj, BUFFTYPE_COLD, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, 10); // 20 -> 10, previous was wrong
					break;
				case 236:
					gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FLAMESTRKE, 0, 0, 0, 0, 1);
					break;
				case 237:
					gObjAddBuffEffect(lpTargetObj, BUFFTYPE_GIGANTICSTORM, 0, 0, 0, 0, 1);
					break;
				case 238:
				{

					if (lpMagic->m_Skill == 238 && lpObj->Class == 561 && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_POISON) == FALSE)
					{
						lpTargetObj->DelayActionTime = 800;
						lpTargetObj->DelayLevel = 1;
						lpTargetObj->lpAttackObj = lpObj;

						int iAccessoryEffect = 0;

						if (lpTargetObj->Type == OBJ_USER)
						{
							iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
						}

						int iStunRate = 50 - iAccessoryEffect;

						if (rand() % 100 < (100 - iStunRate))
						{
							gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 5);
						}

						AttackDamage = 1000;
					}
				}
				break;
				case 239:
					gObjBackSpring(lpTargetObj, lpObj);
					break;
				case 250: // selupan
					AttackDamage *= 2;
					break;
				case 251: // selupan
					AttackDamage *= 2.2;
					break;
				case 252: // selupan
					AttackDamage *= 2.3;
					break;
				case 253: // selupan
					AttackDamage *= 2.5;
					break;
				case AT_SKILL_CLASH:
				{
					int iAccessoryEffect = 0;

					if (lpTargetObj->Type == OBJ_USER)
					{
						iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
					}

					int iStunRate = 100 - iAccessoryEffect;

					if (rand() % 100 < (100 - iStunRate))
					{
						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2);
					}
				}
				break;

				default:
				{
					if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(skill) == true)
					{
						double fSkillValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
						double fPrevBase = 0.0;
						int iMLSBase = g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill);

						switch (iMLSBase)
						{
							case 337:
								lpTargetObj->lpAttackObj = lpObj;
								lpTargetObj->DelayActionTime = 1000;
								lpTargetObj->DelayLevel = 1;
								gObjAddBuffEffect(lpTargetObj, BUFFTYPE_COLD, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, 10);
								break;
							case 495:
							{
								int DebuffRate = 0, DebuffTime = 0;
								g_LuaSkill.Call(lpObj->Class, "EarthPrison", "uu>ii", lpObj, lpTargetObj, &DebuffRate, &DebuffTime);

								if (rand() % 100 < DebuffRate)
								{
									gObjAddBuffEffect(lpTargetObj, BUFFTYPE_EARTH_BINDS, 0, 0, 0, 0, DebuffTime);
									lpTargetObj->PathCount = 0;
									lpTargetObj->PathStartEnd = 0;
									gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
								}
							}
							break;
							case 497:
							{
								int DebuffRate = 0, DebuffTime = 0;
								g_LuaSkill.Call(lpObj->Class, "EarthPrisonStrengthener", "uu>ii", lpObj, lpTargetObj, &DebuffRate, &DebuffTime);

								if (rand() % 100 < DebuffRate)
								{
									gObjAddBuffEffect(lpTargetObj, BUFFTYPE_EARTH_BINDS, 0, 0, 0, 0, DebuffTime);
									lpTargetObj->PathCount = 0;
									lpTargetObj->PathStartEnd = 0;
									gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
								}
							}
							break;
							case 427:
								if (skillSuccess == TRUE)
								{
									lpTargetObj->lpAttackObj = lpObj;
									int iDotDamage = 0, iDotTime = 0, iDotRate = 100;
									g_LuaSkill.Call(lpObj->Class, "PoisonArrow_Dot", "uul>iii", lpObj, lpTargetObj, (__int64)AttackDamage, &iDotDamage, &iDotTime, &iDotRate);

									if (rand() % 100 < iDotRate)
									{
										gObjAddBuffEffect(lpTargetObj, BUFFTYPE_DEBUFF_POISON1, EFFECTTYPE_GIVE_DMG_TICK, iDotDamage, 0, 0, iDotTime);
									}
								}
								break;
							case 434:
								if (skillSuccess == TRUE)
								{
									lpTargetObj->lpAttackObj = lpObj;
									int iDotDamage = 0, iDotTime = 0, iDotRate = 100;
									g_LuaSkill.Call(lpObj->Class, "PoisonArrowStrengthener_Dot", "uuli>iii", lpObj, lpTargetObj, (__int64)AttackDamage, (int)fSkillValue, &iDotDamage, &iDotTime, &iDotRate);

									if (rand() % 100 < iDotRate)
									{
										gObjAddBuffEffect(lpTargetObj, BUFFTYPE_DEBUFF_POISON2, EFFECTTYPE_GIVE_DMG_TICK, iDotDamage, 0, 0, iDotTime);
									}
								}
								break;
							case 516:
								if (fSkillValue > 0)
								{
									int iAccessoryEffect = 0;

									if (lpTargetObj->Type == OBJ_USER)
									{
										iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
									}

									if (rand() % 100 < fSkillValue - iAccessoryEffect)
									{
										gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2);
										gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
									}
								}
								break;
							case 514:
								if (fSkillValue > 0)
								{
									int iAccessoryEffect = 0;

									if (lpTargetObj->Type == OBJ_USER)
									{
										iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
									}

									if (rand() % 100 < fSkillValue - iAccessoryEffect)
									{
										gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2);
										gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
									}
								}
								break;
							case 566:
							{
								fPrevBase = g_MasterLevelSkillTreeSystem.GetBrandOfMasterSkillValue(lpObj, skill, 1);

								if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE) == false && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE_STR) == false)
								{
									if (fSkillValue > 0.0)
									{
										int iAccessoryEffect = 0;

										if (lpTargetObj->Type == OBJ_USER)
										{
											iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
										}

										if (rand() % 100 < fSkillValue - iAccessoryEffect)
										{
											gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2);
											gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
										}
									}
								}
							}
							break;
							case 394:
								if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE) == false && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE_STR) == false)
								{
									if (fSkillValue > 0.0)
									{
										int iAccessoryEffect = 0;

										if (lpTargetObj->Type == OBJ_USER)
										{
											iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
										}

										if (rand() % 100 < fSkillValue - iAccessoryEffect)
										{
											gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2);
											gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
										}
									}
								}
								break;
							case 340:
								lpTargetObj->lpAttackObj = lpObj;
								lpTargetObj->DelayActionTime = 1000;
								lpTargetObj->DelayLevel = 1;
								gObjAddBuffEffect(lpTargetObj, BUFFTYPE_COLD, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, 10);
								break;
							case 343:
								lpTargetObj->lpAttackObj = lpObj;
								lpTargetObj->DelayActionTime = 1000;
								lpTargetObj->DelayLevel = 1;
								gObjAddBuffEffect(lpTargetObj, BUFFTYPE_COLD, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, 10);
								break;
							case 431:
								if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE) == false && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE_STR) == false)
								{
									if (fSkillValue > 0.0)
									{
										int iAccessoryEffect = 0;

										if (lpTargetObj->Type == OBJ_USER)
										{
											iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
										}

										if (rand() % 100 < fSkillValue - iAccessoryEffect)
										{
											gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2);
											gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
										}
									}
								}
								break;
							case 461:
								return 0;
							case 463:
								if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE) == false && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE_STR) == false)
								{
									if (fSkillValue > 0.0)
									{
										int iAccessoryEffect = 0;

										if (lpTargetObj->Type == OBJ_USER)
										{
											iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
										}

										if (rand() % 100 < fSkillValue - iAccessoryEffect)
										{
											gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2);
											gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
										}
									}
								}
								return 0;
							case 492:
								gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FLAMESTRKE, 0, 0, 0, 0, 1);
								break;
							case 494:
								gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FLAMESTRKE, 0, 0, 0, 0, 1);
								break;
							case 496:
								gObjAddBuffEffect(lpTargetObj, BUFFTYPE_GIGANTICSTORM, 0, 0, 0, 0, 1);
								break;
							case 454:
							{
								int iSuccessRate = 0;
								int iEffectTime = 0;

								g_LuaSkill.Call(lpObj->Class, "SleepStrengthener", "uui>ii", lpObj, lpTargetObj, lpObj->m_CurseSpell, &iSuccessRate, &iEffectTime);

								if (rand() % 100 > (iSuccessRate + fSkillValue))
								{
									GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
									return FALSE;
								}

								if (iEffectTime < 1)
								{
									GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
									return FALSE;
								}

								if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE) == true || gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE_STR) == true)
								{
									GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
									return FALSE;
								}

								if (gObjCheckPowerfulEffect(lpTargetObj, BUFFTYPE_SLEEP, iEffectTime, 0) == TRUE)
								{
									GSProtocol.GCMagicAttackNumberSend(lpObj, 219, lpTargetObj->m_Index, FALSE);
									return FALSE;
								}

								else
								{
									gObjAddBuffEffect(lpTargetObj, BUFFTYPE_SLEEP, EFFECTTYPE_SLEEP, iEffectTime, 0, 0, iEffectTime);
									return TRUE;
								}
							}
							break;
							case 455:
								bCombo = 0;
								break;
							case 456:
								gObjAddBuffEffect(lpTargetObj, BUFFTYPE_LIGHTNINGSHOCK, 0, 0, 0, 0, 1);
								break;
							case 458:
							{
								int nAddHP = 0;

								g_LuaSkill.Call(lpObj->Class, "DrainLifeStrengthener", "uul>i", lpObj, lpTargetObj, (__int64)AttackDamage, &nAddHP);

								int tmpLife = lpObj->Life + nAddHP;

								if ((lpObj->AddLife + lpObj->MaxLife) >= tmpLife)
								{
									lpObj->Life = tmpLife;
								}

								else
								{
									lpObj->Life = lpObj->AddLife + lpObj->MaxLife;
								}

								GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
							}
							break;
							default:
								break;
						}
					}
				}
			}

			if (lpObj->pInventory[1].GetDetailItemType() == ITEM_SUMMONER_BOOK &&
				lpObj->pInventory[1].m_Special[0] == skill)
			{
				if (MagicDamageC.GetSkillAttr(skill) == R_FIRE)
				{
					if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDamageFireProper > 0.0f)
					{
						AttackDamage += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDamageFireProper;
					}
				}
				else if (MagicDamageC.GetSkillAttr(skill) == R_WIND)
				{
					if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDamageWindProper > 0.0f)
					{
						AttackDamage += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDamageWindProper;
					}

					if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddSturn2 > 0.0f)
					{
						float fPercent = rand() % 100;
						int iAccessoryEffect = 0;

						if (lpTargetObj->Type == OBJ_USER)
						{
							iAccessoryEffect = lpTargetObj->m_PlayerData->m_Resistance_Stun;
						}

						if (fPercent < lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddSturn2 - iAccessoryEffect)
						{
							gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 3);
							gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
						}
					}
				}
				else if (MagicDamageC.GetSkillAttr(skill) == R_LIGHTNING)
				{
					if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDamageThunderProper > 0.0f)
					{
						AttackDamage += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDamageThunderProper;
					}

					if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddSpring > 0.0f)
					{
						float fPercent = rand() % 100;

						if (fPercent < lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddSpring)
						{
							gObjBackSpring2(lpTargetObj, lpObj, 2);
						}
					}
				}
			}

			if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_TEMPLE_PROTECTION) == TRUE)
			{
				AttackDamage = 0;
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return 0;
			}

			if (skill == 0)
			{
				if (lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type == ITEMGET(13, 3))
				{
					AttackDamage = AttackDamage * 130 / 100; // dump 14056BECB: still a fixed 130 % in S22 (DinorantDamageIncreasePercent is the 1405650A2 bonus above)
				}
			}

			g_BondSkill.ApplyDamageBonus(lpObj, lpTargetObj, AttackDamage); // dump 14056BEF4: Bond_Active (buff 340) / Bond_PartyMember (buff 341)

			if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC) == TRUE && AttackDamage > 0)
			{
				int iWizardSkillDefense = 0;
				int iManaRate = 0;

				gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC, &iWizardSkillDefense, &iManaRate);

				int replacemana = 0;

				if (iManaRate > 0)
				{
					replacemana = lpTargetObj->Mana * iManaRate / 1000;
				}
				else
				{
					replacemana = lpTargetObj->Mana * 2 / 100;
				}

				if (replacemana < lpTargetObj->Mana)
				{
					lpTargetObj->Mana -= replacemana;

					INT64 decattackdamage = 0;

					if (iWizardSkillDefense > 0)
					{
						decattackdamage = AttackDamage * iWizardSkillDefense / 100;
					}
					AttackDamage -= decattackdamage;
					ManaChange = 1;
				}
			}

			else if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC_STR) && AttackDamage > 0)
			{
				int iWizardSkillDefense = 0;
				int iManaRate = 0;

				gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC_STR, &iWizardSkillDefense, &iManaRate);

				int replacemana = 0;

				if (iManaRate > 0)
				{
					replacemana = lpTargetObj->Mana * iManaRate / 1000;
				}
				else
				{
					replacemana = lpTargetObj->Mana * 2 / 100;
				}

				if (replacemana < lpTargetObj->Mana)
				{
					lpTargetObj->Mana -= replacemana;

					INT64 decattackdamage = 0;

					if (iWizardSkillDefense > 0)
					{
						decattackdamage = AttackDamage * iWizardSkillDefense / 100;
					}
					AttackDamage -= decattackdamage;
					ManaChange = 1;
				}
			}

			if (lpObj->Type == OBJ_USER)
			{
				AttackDamage += lpObj->m_PlayerData->SetOpAddDamage;
			}
			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				AttackDamage += lpObj->m_PlayerData->m_ItemOptionExFor380.OpAddDamage;
			}

			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				if (CC_MAP_RANGE(lpObj->MapNumber) && CC_MAP_RANGE(lpTargetObj->MapNumber))
				{
					AttackDamage = AttackDamage * 50 / 100;
				}
			}

			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				if (lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL && lpTargetObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
				{
					AttackDamage = AttackDamage * 50 / 100;
				}
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				if (g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
				{
					if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
					{
						if (lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE)
						{
							if (lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide)
							{
								if (g_CastleSiege.m_bCastleSiegeFriendlyFire == false)
								{
									AttackDamage = 0;
								}
								else
								{
									AttackDamage = AttackDamage * g_CastleSiege.CastleSiegeSelfDmgReductionPercent / 100;
								}
							}
							else
							{
								AttackDamage = AttackDamage * g_CastleSiege.CastleSiegeDmgReductionPercent / 100;
							}
						}
					}
				}
			}

			AttackDamage = g_ArcaBattle.GetPvPDamage(lpObj, lpTargetObj, AttackDamage); // dump 140561A80 (after the Castle Siege cut)

			// S22 sub_140561A80 14056C3DE..14056C53D: LMS/map/ITL precede statues, pets, late enhancements and class ratios.
			AttackDamage = this->GetRateDamage(lpObj, lpTargetObj, AttackDamage, true);

			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER)
			{
				if (lpTargetObj->Class == 283)
				{
					if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESS_POTION) != NULL)
					{
						AttackDamage += (AttackDamage * 20) / 100;
					}
					else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOUL_POTION) != NULL)
					{
						AttackDamage = AttackDamage;
					}
					else
					{
						if (lpObj->m_iAccumulatedDamage > 100)
						{
							gObjWeaponDurDownInCastle(lpObj, lpTargetObj, 1);
							lpObj->m_iAccumulatedDamage = 0;
						}
						else
						{
							lpObj->m_iAccumulatedDamage += (int)AttackDamage;
						}

						AttackDamage = AttackDamage * 5 / 100;
					}
				}

				if (lpTargetObj->Class == 277)
				{
					if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESS_POTION) != NULL)
					{
						AttackDamage += (AttackDamage * 20) / 100;
					}
					else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOUL_POTION) != NULL)
					{
						AttackDamage = AttackDamage;
					}
					else
					{
						if (lpObj->m_iAccumulatedDamage > 100)
						{
							gObjWeaponDurDownInCastle(lpObj, lpTargetObj, 1);
							lpObj->m_iAccumulatedDamage = 0;
						}
						else
						{
							lpObj->m_iAccumulatedDamage += (int)AttackDamage;
						}

						AttackDamage = AttackDamage * 5 / 100;
					}
				}
			}

			AttackDamage += AttackDamage * lpObj->m_SkillInfo.fInfinityArrowIncRate / 100;

			if (gObjFenrir(lpObj))
			{
				int iIncPercent = 0;

				iIncPercent += lpObj->pInventory[lpObj->m_btInvenPetPos].IsFenrirIncLastAttackDamage();
				iIncPercent += lpObj->pInventory[lpObj->m_btInvenPetPos].IsFenrirIllusion();

				if (iIncPercent > 0)
				{
					AttackDamage += AttackDamage * iIncPercent / 100;
				}
			}

			if (gObjFenrir(lpTargetObj))
			{
				int iDecPercent = 0;

				iDecPercent += lpTargetObj->pInventory[lpTargetObj->m_btInvenPetPos].IsFenrirDecLastAttackDamage();
				iDecPercent += lpTargetObj->pInventory[lpTargetObj->m_btInvenPetPos].IsFenrirIllusionDecDmg();

				if (iDecPercent > 0)
				{
					AttackDamage -= AttackDamage * iDecPercent / 100;
				}
			}

			if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_ARCA_DARKNESSTOWER) == TRUE)
			{
				int iArcaEffect = 0;
				gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_ARCA_DARKNESSTOWER, &iArcaEffect, NULL);

				AttackDamage = AttackDamage * (100 - iArcaEffect) / 100;
			}

			int nMuunEffectValue = 0; // dump 14056C84C / 14056C87E: damage decrease of the attacked player's Muuns, the attacker as the Muun target

			if (g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_DEC_ENEMY_DAMAGE, &nMuunEffectValue, 0, lpObj) == TRUE)
			{
				AttackDamage -= nMuunEffectValue;
			}

			if (g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_DEC_ENEMY_DAMAGE_NONPVP, &nMuunEffectValue, 0, lpObj) == TRUE)
			{
				AttackDamage -= nMuunEffectValue;
			}

			if (AttackDamage < 0)
			{
				AttackDamage = 0;
			}

			if (bIsOnDuel == TRUE)
			{
				AttackDamage = AttackDamage * g_NewPVP.m_iDuelDamageReduction / 100;
			}

			if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber) && g_GensSystem.IsMapBattleZone(lpTargetObj->MapNumber))
			{
				if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
				{
					if (g_GensSystem.IsPkEnable(lpObj, lpTargetObj) == true)
					{
						AttackDamage = AttackDamage * g_GensSystem.GetDamageReduction() / 100;
					}
				}
			}

			// S22 sub_140561A80 14056C972..14056CA32: enhancement 1001, then side option 1144.
			// The Lua master-tree parameter above is a separate third-tree value, not this flat enhancement.
			if (lpObj->Type == OBJ_USER)
			{
				if (g_SkillTree4th.IsTreeSkill(skill) == true)
				{
					AttackDamage = (INT64)((float)AttackDamage + g_SkillTree4th.GetSkillEnhanceValue(lpObj, skill, 1001));
				}
				else if (g_AbilityCard.IsTreeSkill(skill) == true)
				{
					int iRequiredSkill = g_AbilityCard.GetCardReqSkill(lpObj, skill);

					if (g_SkillTree4th.IsTreeSkill(iRequiredSkill) == true)
					{
						AttackDamage = (INT64)((float)AttackDamage + g_SkillTree4th.GetSkillEnhanceValue(lpObj, iRequiredSkill, 1001));
					}
				}

				AttackDamage = (INT64)((float)AttackDamage + g_SkillTree4th.GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_SKILL_DAMAGE));
			}

			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				AttackDamage = (INT64)((float)AttackDamage * g_ConfigRead.calc.PvPDamageRate[lpObj->Class][lpTargetObj->Class] / 100.0f);
			}

			else if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER)
			{
				AttackDamage = (INT64)((float)AttackDamage * g_ConfigRead.calc.PvMDamageRate[lpObj->Class] / 100.0f);
			}

			if (lpMagic != NULL && lpObj->Type == OBJ_USER) // SkillAdjuster.xml
			{
				AttackDamage = AttackDamage * (lpTargetObj->Type == OBJ_USER ? gObjUseSkill.GetSkillAdjustPvP(lpMagic->m_Skill) : gObjUseSkill.GetSkillAdjustPvM(lpMagic->m_Skill)) / 100;
			}

			if (lpObj->Type == OBJ_USER && lpTargetObj->Type != OBJ_USER) // MapPenalty.xml
			{
				AttackDamage = g_MapPenalty.CalcDamageFromUser(lpObj, lpTargetObj, AttackDamage);
			}
			else if (lpObj->Type != OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				AttackDamage = g_MapPenalty.CalcDamageFromMonster(lpObj, lpTargetObj, AttackDamage);
			}

			if (AttackDamage < 0)
			{
				AttackDamage = 0;
			}

			if (AttackDamage >= 5 && lpTargetObj->Type == OBJ_USER && (rand() % 100) < g_ConfigRead.calc.DamageStuckRate[lpTargetObj->Class])
			{
				MSBFlag = gObjDamageStuck(lpTargetObj, false);
			}

			if (skill == 76)
			{
				if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
				{
					if (AttackDamage > 0)
					{
						if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE || (lpObj->m_btCsJoinSide == FALSE || (lpObj->m_btCsJoinSide != lpTargetObj->m_btCsJoinSide)))
						{
							int iEquipmentPos = rand() % 5 + 2; // Select and Armor
							CItem* lpEquipment = &lpTargetObj->pInventory[iEquipmentPos];

							if (lpEquipment && lpEquipment->IsItem())
							{
								int iDurDecValue = 50;

								if (lpTargetObj->Class == CLASS_RAGEFIGHTER)
								{
									if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk > 0.0)
									{
										iDurDecValue = lpTargetObj->m_PlayerData->m_MPSkillOpt.btMpsDownDur1Level_Monk + 50;
									}
								}

								else if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsDownDur1 > 0.0)
								{
									iDurDecValue = lpTargetObj->m_PlayerData->m_MPSkillOpt.btMpsDownDur1Level + 50;
								}

								if (iDurDecValue < 0)
								{
									iDurDecValue = 1;
								}

								int iDurEquipment = lpEquipment->m_Durability * iDurDecValue / 100.0f;

								for (int iBuffIndex = 0; iBuffIndex < lpTargetObj->m_BuffEffectCount; iBuffIndex++)
								{
									if (lpTargetObj->m_BuffEffectList[iBuffIndex].BuffIndex == BUFFTYPE_CHARM_PROTECTITEM)
									{
										iDurEquipment = lpEquipment->m_Durability;
										break;
									}
								}

								if (g_LuckyItemManager.IsLuckyItemEquipment(lpEquipment->m_Type))
								{
									iDurEquipment = lpEquipment->m_Durability;
								}

								lpEquipment->m_Durability = iDurEquipment;

								if (lpEquipment->m_Durability < 0.0f)
								{
									lpEquipment->m_Durability = 0.0f;
								}

								GSProtocol.GCItemDurSend(lpTargetObj->m_Index, iEquipmentPos, lpEquipment->m_Durability, 0);
							}
						}
					}
				}
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				if (g_CastleSiege.GetCastleState() != CASTLESIEGE_STATE_STARTSIEGE)
				{
					if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER)
					{
						if (lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE)
						{
							if (lpTargetObj->Class == 277 || lpTargetObj->Class == 283)
							{
								return 0;
							}
						}
					}
				}
			}

			if (!byReflect && lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsPvPAttack > 0.0)
				{
					AttackDamage += lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsPvPAttack;
				}
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsStaffManAttack > 0.0)
				{
					AttackDamage += lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsStaffManAttack;
				}
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsBowManAttack > 0.0)
				{
					AttackDamage += lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsBowManAttack;
				}
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddManAttackStick > 0.0)
				{
					AttackDamage += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddManAttackStick;
				}
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCeptorManAttack > 0.0)
				{
					AttackDamage += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCeptorManAttack;
				}
			}

			// Solid Protection (dump 140561A80): the party protector within range takes its ConvertDamage % of the damage
			if (gObjUseSkill.IsSolidProtected(lpTargetObj) == true && ObjectMaxRange(lpTargetObj->m_iSolidProtector) == true)
			{
				LPOBJ lpProtector = &gObj[lpTargetObj->m_iSolidProtector];

				if (lpProtector->PartyNumber == lpTargetObj->PartyNumber && gObjCalDistance(lpProtector, lpTargetObj) <= gObjUseSkill.m_SkillData.PartySkillRange)
				{
					int iConvert = gObjGetTotalValueOfEffect(lpProtector, EFFECTTYPE_SOLID_PROTECTION_CONVERT);

					if (iConvert > 0)
					{
						INT64 iShare = AttackDamage * iConvert / 100;

						if (iShare < 0)
						{
							iShare = 0;
						}

						AttackDamage -= iShare;

						if (AttackDamage < 0)
						{
							AttackDamage = 0;
						}

						if (iShare > 0)
						{
							INT64 iShareShield = 0;

							if (lpObj->Type == OBJ_USER && lpProtector->Type == OBJ_USER)
							{
								iShareShield = this->GetShieldDamage(lpObj, lpProtector, iShare);
								lpProtector->iShield -= (int)iShareShield;
							}

							lpProtector->Life -= iShare - iShareShield;

							if (lpProtector->Life < 0.0)
							{
								lpProtector->Life = 0.0;
							}

							gObjLifeCheck(lpProtector, lpObj, iShare, 0, MSBFlag, MsgDamage, skill, (int)iShareShield, 0);
							GSProtocol.GCDebuffEffectSend(lpTargetObj, lpProtector->m_Index, BUFFTYPE_SOLID_PROTECTION_EFFECT);
							GSProtocol.GCDamageSend(lpObj->m_Index, lpProtector->m_Index, (int)iShare, MSBFlag, MsgDamage, (int)iShareShield);
						}
					}
				}
			}

			// S22 sub_140561A80 14056D043..14056D319: barrier and reset modifiers precede primary SD/life.
			if (MSBFlag == 1 && (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_REFLECTION_BARRIER_343) == TRUE || gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_REFLECTION_BARRIER_345) == TRUE))
			{
				int iRate = min(gObjGetTotalValueOfEffect(lpTargetObj, 123), (int)g_ConfigRead.calc.ReflectDamage);

				if (rand() % 100 < iRate)
				{
					INT64 iReflect = (INT64)((float)AttackDamage * lpTargetObj->m_fReflectionBarrierPercent / 100.0f);

					if (iReflect > 2000000000)
					{
						iReflect = g_ConfigRead.calc.MaxDamageCap; // dump 14056D0E5
					}

					if (iReflect > 0)
					{
						INT64 iReflectShield = 0;

						if (lpObj->Type == OBJ_USER)
						{
							iReflectShield = this->GetShieldDamage(lpObj, lpTargetObj, AttackDamage);
							lpTargetObj->iShield -= (int)iReflectShield;
						}

						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_REFLECTION_BARRIER_383, 0, 0, 0, 0, 3);
						gObjAddMsgSendDelay(lpTargetObj, 12, lpObj->m_Index, 10, iReflect);
						GSProtocol.GCMagicAttackNumberSend(lpTargetObj, 248, lpObj->m_Index, TRUE);
						GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 1, 15, (int)iReflectShield);
						return TRUE;
					}
				}
			}

			g_BuffOverride.CalcDamage(lpObj, lpTargetObj, AttackDamage); // dump 14056D20A: BuffOverride.xml damage by resets

			if (AttackDamage > 2000000000)
			{
				AttackDamage = g_ConfigRead.calc.MaxDamageCap; // dump 14056D302
			}

			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				if ((skill == 265 || skill == 564 || skill == 566) && ((rand() % 100) < (Energy / 100 + 10)))
				{
					int nSuccessRate = 0, nDecreaseSDRate = 0;
					g_LuaSkill.Call(lpObj->Class, "DragonSlasher_DecreaseSD", "uu>ii", lpObj, lpTargetObj, &nSuccessRate, &nDecreaseSDRate);

					if (rand() % 100 < nSuccessRate)
					{
						bDragonKickSDAttackSuccess = TRUE;
						int iDragonKickSDDamage = nDecreaseSDRate * lpTargetObj->iShield / 100;
						lpTargetObj->iShield -= iDragonKickSDDamage;
						lpTargetObj->Life -= AttackDamage;
						iTotalShieldDamage += iDragonKickSDDamage;
					}

					else
					{
						iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, AttackDamage);
						lpTargetObj->iShield -= (int)iTempShieldDamage;
						lpTargetObj->Life -= AttackDamage - iTempShieldDamage;
						iTotalShieldDamage += iTempShieldDamage;
					}
				}

				else if (bCombo == TRUE && gObjUseSkill.m_SkillData.ComboSkillIgnoreSD == true) // SkillSettings.ini (dump 14056F319)
				{
					lpTargetObj->Life -= AttackDamage;
				}

				else
				{
					iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, AttackDamage);
					lpTargetObj->iShield -= (int)iTempShieldDamage;
					lpTargetObj->Life -= AttackDamage - iTempShieldDamage;
					iTotalShieldDamage += iTempShieldDamage;
				}

				if (lpTargetObj->Life < 0.0f)
				{
					lpTargetObj->Life = 0.0f;
				}
			}
			else
			{
				if (g_DevilSquareNormal.IsGoblinMonster(lpTargetObj->Class) == TRUE) // dump gObjAttack: the Chaos Goblin takes 1
				{
					AttackDamage = 1;
				}

				lpTargetObj->Life -= AttackDamage;

				if (lpTargetObj->Life < 0.0f)
				{
					lpTargetObj->Life = 0.0f;
				}
			}
		}
	}

	if (lpTargetObj->Type == OBJ_MONSTER)
	{
		if (lpTargetObj->m_Attribute == EVOMON_ATTRIBUTE_FIELD && g_EvoMonRenewal.IsEvolutionMonster(lpTargetObj->Class) == true &&
			g_EvoMonRenewal.CheckAvailableSetAuthorityCondition(lpObj, lpTargetObj, byReflect) == EVOMON_AUTHORITY_ISSUE)
		{
			g_EvoMonRenewal.SetEvolutionMonsterAuthInfo(lpObj, lpTargetObj, "Attack", __LINE__);
		}

		gObjAddMsgSendDelay(lpTargetObj, 0, lpObj->m_Index, 100, 0);
		lpTargetObj->LastAttackerID = lpObj->m_Index;

		if (lpTargetObj->m_iCurrentAI)
		{
			lpTargetObj->m_Agro->IncAgro(lpObj->m_Index, (int)AttackDamage / 50); // sub_140561A80 14056D54D: low DWORD before signed division.
		}
	}

	BOOL selfdefense = 0;
	LPOBJ lpTargetOwner = lpTargetObj;

	if (lpTargetObj->Type == OBJ_MONSTER)
	{
		if (lpTargetObj->m_RecallMon >= 0 && ObjectMaxRange(lpTargetObj->m_RecallMon) == TRUE)
		{
			lpTargetOwner = &gObj[lpTargetObj->m_RecallMon];
		}
	}

	if (AttackDamage >= 1)
	{
		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
		{
			if (gObjDuelCheck(lpObj, lpTargetObj))
			{
				selfdefense = FALSE;
			}
			else if (lpObj->m_PlayerData->RegisterdLMS == 1 && lpTargetObj->m_PlayerData->RegisterdLMS == 1)
			{
				if (g_LastManStanding.IsOnEventMap(lpObj->m_Index) == true && g_LastManStanding.GetUserState(lpObj->m_Index) == LMS_STATE_BATTLE)
				{
					selfdefense = 0;
				}
			}
			else if (g_IceWindValley.IsBattleEnemy(lpObj, lpTargetObj) == true) // dump CObjAttack::Attack
			{
				selfdefense = 0;
			}
			else if (CC_MAP_RANGE(lpObj->MapNumber) || CC_MAP_RANGE(lpTargetObj->MapNumber))
			{
				selfdefense = 0;
			}
			else if (lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL || lpTargetObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
			{
				selfdefense = 0;
			}
			else if (IT_MAP_RANGE(lpObj->MapNumber) || IT_MAP_RANGE(lpTargetObj->MapNumber))
			{
				selfdefense = 0;
			}
			else if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber) && g_GensSystem.IsMapBattleZone(lpTargetObj->MapNumber))
			{
				selfdefense = 0;

				if (byReflect == false)
				{
					lpObj->m_PlayerData->m_dwGensHitTeleportDelay = GetTickCount();

					// dump 14056DFC9: Common.ini [Custom] GensPvPProtection, the fight starts for both (text 866)
					if (g_ConfigRead.data.common.GensPvPProtection == true && lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
					{
						LPOBJ lpFighters[2] = {lpObj, lpTargetObj};

						for (int i = 0; i < 2; i++)
						{
							if (lpFighters[i]->m_PlayerData->m_ui64GensCombatTime == 0)
							{
								lpFighters[i]->m_PlayerData->m_ui64GensCombatTime = GetTickCount64();
								GSProtocol.GCServerMsgStringSend(Lang.GetText(lpFighters[i]->m_iLangID, 866), lpFighters[i]->m_Index, 1);
							}
						}
					}
				}
			}
			else if (g_ArcaBattle.IsArcaBattleServer() == TRUE)
			{
				selfdefense = 0;
			}
			else
			{
				selfdefense = 1;
			}

			if (gObjGetRelationShip(lpObj, lpTargetObj) == 2)
			{
				selfdefense = FALSE;
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				if (g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
				{
					if (lpObj->m_btCsJoinSide > 0)
					{
						selfdefense = FALSE;
					}
				}
			}
		}
		else if (lpTargetObj->Type == OBJ_MONSTER && lpObj->Type == OBJ_USER)
		{
			if (lpTargetObj->m_RecallMon >= 0)
			{
				if (!IT_MAP_RANGE(lpObj->MapNumber))
				{
					selfdefense = TRUE;
				}
			}

			if (lpTargetObj->Class >= 678 && lpTargetObj->Class <= 680)
			{
				selfdefense = FALSE;
			}
		}

		if (lpTargetObj->Type == OBJ_USER)
		{
			gObjArmorRandomDurDown(lpTargetObj, lpObj);

			if (skill == 333)
			{
				float fDurDownRate = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);

				if (rand() % 100 < fDurDownRate)
				{
					if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE || (lpObj->m_btCsJoinSide == 0 || lpObj->m_btCsJoinSide != lpTargetObj->m_btCsJoinSide))
					{
						int item_num[5];
						item_num[0] = 2;
						item_num[1] = 3;
						item_num[2] = 4;
						item_num[3] = 5;
						item_num[4] = 6;
						int iEquipmentPos = rand() % 5; // Select and Armor
						CItem* lpEquipment = &lpTargetObj->pInventory[item_num[iEquipmentPos]];

						if (lpEquipment && lpEquipment->IsItem())
						{
							float iDurDecValue = 0;

							if (lpTargetObj->Class == CLASS_RAGEFIGHTER && lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk > 0.0)
							{
								iDurDecValue += lpTargetObj->m_PlayerData->m_MPSkillOpt.btMpsDownDur1Level_Monk / 5.0;
							}

							else if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsDownDur1 > 0.0)
							{
								iDurDecValue += lpTargetObj->m_PlayerData->m_MPSkillOpt.btMpsDownDur1Level / 5.0;
							}

							if (iDurDecValue <= 0.0)
							{
								iDurDecValue = 1.0;
							}

							int damagemin = lpEquipment->m_BaseDurability / 100.0 * (10 - iDurDecValue);

							int iDurEquipment = lpEquipment->m_Durability - damagemin;

							for (int iBuffIndex = 0; iBuffIndex < lpTargetObj->m_BuffEffectCount; iBuffIndex++)
							{
								if (lpTargetObj->m_BuffEffectList[iBuffIndex].BuffIndex == BUFFTYPE_CHARM_PROTECTITEM)
								{
									iDurEquipment = lpEquipment->m_Durability;
									break;
								}
							}

							if (g_LuckyItemManager.IsLuckyItemEquipment(lpEquipment->m_Type))
							{
								iDurEquipment = lpEquipment->m_Durability;
							}

							lpEquipment->m_Durability = (float)iDurEquipment;

							if (lpEquipment->m_Durability < 0.0f)
							{
								lpEquipment->m_Durability = 0.0f;
							}

							GSProtocol.GCItemDurSend(lpTargetObj->m_Index, item_num[iEquipmentPos], (BYTE)lpEquipment->m_Durability, 0);
						}
					}
				}
			}
		}

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_STONE) == TRUE)
		{
			gObjChangeBuffValidTime(lpTargetObj, BUFFTYPE_STONE, -1);

			if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_STONE) == FALSE)
			{
				gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_STONE);
				GSProtocol.GCMagicCancelSend(lpTargetObj, 51);
				GSProtocol.GCMagicCancelSend(lpTargetObj, 424);
			}
		}

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_SLEEP) != 0)
		{
			gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_SLEEP);
		}
	}

	if (selfdefense == TRUE && bDamageReflect == FALSE)
	{
		if (!gObjTargetGuildWarCheck(lpObj, lpTargetOwner))
		{
			if (lpTargetOwner->PartyNumber >= 0) // Season 2.5 add-on
			{
				int number = 0;
				int partynum = lpTargetOwner->PartyNumber;

				if ((gParty.GetPKPartyPenalty(partynum)) < 5)
				{
					gObjCheckSelfDefense(lpObj, lpTargetOwner->m_Index);
				}
			}
			else
			{
				gObjCheckSelfDefense(lpObj, lpTargetOwner->m_Index);
			}

			gObjCheckSelfDefense(lpObj, lpTargetOwner->m_Index);
		}
	}

	if (lpTargetObj->Class == 275) // KUNDUN
	{
		if (lpTargetObj->m_iMonsterBattleDelay <= 0)
		{
			if ((rand() % 15) < 1)
			{
				gObjAddMsgSendDelay(lpTargetObj, 4, lpObj->m_Index, 100, 0);
				lpTargetObj->m_iMonsterBattleDelay = 10;
				GSProtocol.GCActionSend(lpTargetObj, 126, lpTargetObj->m_Index, lpObj->m_Index);
			}
		}
	}

	if (lpTargetObj->Class == 131 || BC_STATUE_RANGE(lpTargetObj->Class - 132))
	{
		gObjAddMsgSendDelay(lpTargetObj, 4, lpObj->m_Index, 100, 0);
		gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
	}

	if (AttackDamage >= 5) // To make strong hit
	{
		if (lpTargetObj->Type == OBJ_MONSTER)
		{
			if ((rand() % 26) == 0 && lpTargetObj->Class != 746) // dump 140561A80
			{
				gObjAddMsgSendDelay(lpTargetObj, 4, lpObj->m_Index, 100, 0);
			}
		}
	}

	// S22 sub_140561A80 14056E33B..14056E429: first hit, before reflect/combo and multihit.
	if (skill != 0 && RFAttack == 0)
	{
		if (g_SkillTree4th.IsTreeSkill(skill) == true)
		{
			g_SkillTree4th.MagicCircleAttack(lpObj, lpTargetObj, skill);
			g_SkillTree4th.SkillSplashDamage(lpObj, lpTargetObj, skill, AttackDamage, g_SkillTree4th.GetSkillEnhanceValue(lpObj, skill, 1010));
		}
		if (g_AbilityCard.IsTreeSkill(skill) == true)
		{
			g_SkillTree4th.SkillSplashDamage(lpObj, lpTargetObj, skill, (int)AttackDamage,
											 g_AbilityCard.GetSkillEnhanceValue(lpObj, skill, 1010) + (float)g_AbilityCard.GetCardStaticOption(lpObj, skill, 3));

			int iReqSkill = g_AbilityCard.GetCardReqSkill(lpObj, skill);

			if (g_SkillTree4th.IsTreeSkill(iReqSkill) == true)
			{
				g_SkillTree4th.MagicCircleAttack(lpObj, lpTargetObj, iReqSkill);
			}
		}
	}

	if (lpTargetObj->Class == 746) // dump 140561A80
	{
		MSBFlag = FALSE;
	}

	if (ManaChange)
	{
		GSProtocol.GCManaSend(lpTargetObj->m_Index, lpTargetObj->Mana, 0xFF, 0, lpTargetObj->BP);
	}

	if (magicsend)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, skillSuccess);
	}

	if (bCombo)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_COMBO, lpTargetObj->m_Index, skillSuccess);
	}

	if (lpObj->Type == OBJ_USER)
	{
		if (lpObj->m_Change == 9)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, 3, lpTargetObj->m_Index, 1);
		}
	}

	if (lpObj->Class == CLASS_ELF && lpObj->Level == 1 && AttackDamage > 10)
	{
		g_Log.Add("error-Level1 : [%s][%s] Str:%d %d %d %d %d %d %d",
				  lpObj->AccountID, lpObj->Name, Strength,
				  lpObj->m_AttackDamageMinRight, lpObj->m_AttackDamageMaxRight,
				  lpObj->m_AttackDamageMinLeft, lpObj->m_AttackDamageMaxLeft,
				  lpObj->m_AttackDamageMax, lpObj->m_AttackDamageMin);
	}

	lpObj->m_Rest = 0;

	if (lpObj->Class >= 504 && lpObj->Class <= 511 && gObjCheckUsedBuffEffect(lpObj, 81) == TRUE)
	{
		AttackDamage *= 2;
	}
	if (lpTargetObj->Class >= 504 && lpTargetObj->Class <= 511 && gObjCheckUsedBuffEffect(lpTargetObj, 81) == TRUE)
	{
		AttackDamage /= 2;
	}

	if (AttackDamage > 0)
	{
		int refdmg = lpTargetObj->DamageReflect;

		if (refdmg > g_ConfigRead.calc.ReflectDamage)
		{
			refdmg = g_ConfigRead.calc.ReflectDamage;
		}

		INT64 atd_reflect = AttackDamage * refdmg / 100;

		// S22 extended option 19 of the attacked player: the whole damage comes back (dump 14056E5BE)
		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && byReflect == 0 &&
			(float)(rand() % 10000) < g_ExtendedOptionSystem.GetRate(lpTargetObj, EXTOPT_PVP_FULL_REBOUND))
		{
			atd_reflect = AttackDamage;
		}

		if (bCombo == TRUE && gObjUseSkill.m_SkillData.ComboSkillNotReflectDamage == true) // SkillSettings.ini (dump 14056E623)
		{
			atd_reflect = 0;
		}

		// SkillSettings.ini RemoveReflectFlinch: a reflected hit is not reflected again (dump 14056E62F)
		if (gObjUseSkill.m_SkillData.RemoveReflectFlinch == false || byReflect == 0)
		{
			if (atd_reflect > 0)
			{
				gObjAddMsgSendDelay(lpTargetObj, 10, lpObj->m_Index, 10, atd_reflect);
			}

			if (lpObj->Type == OBJ_USER && (rand() % 100) < lpObj->m_PlayerData->SetOpReflectionDamage)
			{
				gObjAddMsgSendDelay(lpTargetObj, 10, lpObj->m_Index, 10, AttackDamage);
			}
		}

		if (lpTargetObj->Type == OBJ_USER && lpTargetObj->m_PlayerData->m_WingExcOption.iWingOpReturnEnemyDamage != 0)
		{
			if (rand() % 100 < lpTargetObj->m_PlayerData->m_WingExcOption.iWingOpReturnEnemyDamage)
			{
				if (lpObj->Type == OBJ_MONSTER)
				{
					gObjAddMsgSendDelay(lpTargetObj, 12, lpObj->m_Index, 10, lpObj->m_AttackDamageMax);
				}
				else if (lpObj->Type == OBJ_USER)
				{
					gObjAddMsgSendDelay(lpTargetObj, 12, lpObj->m_Index, 10, AttackDamage);
				}
			}
		}

		if (lpTargetObj->Type == OBJ_USER)
		{
			float fRevengeRate = 0.0;

			if (lpTargetObj->Class == CLASS_RAGEFIGHTER)
			{
				fRevengeRate = lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsReturnEnemyAttack_Monk;
			}

			else
			{
				fRevengeRate = lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsReturnEnemyAttack;
			}

			if (fRevengeRate > 0.0 && rand() % 100 <= fRevengeRate)
			{
				if (lpObj->Type == OBJ_MONSTER)
				{
					gObjAddMsgSendDelay(lpTargetObj, 12, lpObj->m_Index, 10, lpObj->m_AttackDamageMax);
				}

				else if (lpObj->Type == OBJ_USER)
				{
					gObjAddMsgSendDelay(lpTargetObj, 12, lpObj->m_Index, 10, AttackDamage);
				}

				return TRUE;
			}
		}

		// S22 extended option 4: automatic combo (dump 14056E7CE)
		if (lpObj->Type == OBJ_USER && byReflect == 0 && g_ExtendedOptionSystem.GetRate(lpObj, EXTOPT_AUTO_COMBO) > 0.0f &&
			(float)(rand() % 10000) < g_ExtendedOptionSystem.GetRate(lpObj, EXTOPT_AUTO_COMBO))
		{
			bCombo = TRUE;
		}

		if (bCombo)
		{
			INT64 iComboDamage = 0;
			__int64 i64ComboDamage = 0;
			g_LuaSkill.Call(lpObj->Class, "Combo", "uul>l", lpObj, lpTargetObj, (__int64)AttackDamage, &i64ComboDamage); // Combo(oPlayer, oTarget, InDamage) -> ComboDamage
			iComboDamage = i64ComboDamage;

			// master skill + extended option 24 (dump 14056E8C4)
			float fComboRate = lpObj->m_PlayerData->m_MPSkillOpt.iMpsComboDamage + lpObj->m_PlayerData->m_fExtOptComboDamage;

			if (fComboRate > 0.0)
			{
				iComboDamage += iComboDamage * fComboRate / 100.0;
			}

			// S22 sub_140561A80 14056E916..14056E9D6: configured float combo rate precedes target combo resistance.
			if (lpObj->Type == OBJ_USER)
			{
				float fConfiguredComboRate = (lpTargetObj->Type == OBJ_USER) ? g_ConfigRead.calc.PvPDamageRate_Combo[lpObj->Class][lpTargetObj->Class] : g_ConfigRead.calc.PvMDamageRate_Combo;

				iComboDamage = (INT64)((float)iComboDamage * fConfiguredComboRate / 100.0f);
			}

			// extended option 40 of the attacked player (dump 14056E968)
			if (lpTargetObj->Type == OBJ_USER && lpTargetObj->m_PlayerData->m_iExtOptComboDamageDecrease > 0)
			{
				iComboDamage = iComboDamage * (100 - lpTargetObj->m_PlayerData->m_iExtOptComboDamageDecrease) / 100;
			}

			// perfect defense of the player target (dump 14056E9DB, without the Solid Protection): its defense comes off the combo
			if (lpTargetObj->Type == OBJ_USER && gObjCalCharacter.GetPerfectDefense(lpTargetObj, false) > 0.0f)
			{
				iComboDamage -= lpTargetObj->m_Defense;

				if (iComboDamage < 0)
				{
					iComboDamage = 0;
				}
			}

			AttackDamage += iComboDamage;
			if (AttackDamage > 2000000000)
			{
				AttackDamage = g_ConfigRead.calc.MaxDamageCap;
			} // S22 14056EA6C..14056EA82.

			if (g_DevilSquareNormal.IsGoblinMonster(lpTargetObj->Class) == TRUE) // S22 14056EA82..14056EAA3.
			{
				AttackDamage = 1;
			}

			if (iComboStaminaCost > 0) // dump: the plugin combo spends its AG
			{
				lpObj->BP -= iComboStaminaCost;
				GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
			}

			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				// dump 140561A80: Castle Siege and Arca Battle DamageReduction on the combo taken from the player (AttackDamage keeps it
				// whole). The OppositeTeam cut is skipped with the shield system on: Castle Siege for the regular combo, Arca Battle for
				// the ComboSkill.xml one
				if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE &&
					lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE)
				{
					if (lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide)
					{
						iComboDamage = (g_CastleSiege.m_bCastleSiegeFriendlyFire == false) ? 0 : iComboDamage * g_CastleSiege.CastleSiegeSelfDmgReductionPercent / 100;
					}
					else if (bComboPlugin == true || g_ShieldSystemOn == FALSE)
					{
						iComboDamage = iComboDamage * g_CastleSiege.CastleSiegeDmgReductionPercent / 100;
					}
				}

				iComboDamage = g_ArcaBattle.GetPvPDamage(lpObj, lpTargetObj, iComboDamage, bComboPlugin == false || g_ShieldSystemOn == FALSE);
				iComboDamage = this->GetRateDamage(lpObj, lpTargetObj, iComboDamage, true); // dump 140561A80 (LABEL_1882 / LABEL_1959)

				if (gObjUseSkill.m_SkillData.ComboSkillIgnoreSD == true) // SkillSettings.ini: the combo goes whole to the life (dump 14056D64C)
				{
					lpTargetObj->Life -= iComboDamage;
				}
				else
				{
					iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, iComboDamage);
					lpTargetObj->iShield -= (int)iTempShieldDamage;
					lpTargetObj->Life -= iComboDamage - iTempShieldDamage;
					iTotalShieldDamage += iTempShieldDamage;
				}

				if (lpTargetObj->Life < 0.0f)
				{
					lpTargetObj->Life = 0.0f;
				}
			}
			else
			{
				iComboDamage = this->GetRateDamage(lpObj, lpTargetObj, iComboDamage, true); // the map PvMDamage
				lpTargetObj->Life -= iComboDamage;

				if (lpTargetObj->Life < 0.0f)
				{
					lpTargetObj->Life = 0.0f;
				}
			}

			MsgDamage |= 0x80;
			skill = 59;
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLOOD_HOWL) == true)
		{
			int SkillEffect = 0;
			int SkillSuccessRate = 0;
			int SkillTime = 0;

			g_LuaSkill.Call(lpObj->Class, "BloodHowling", "uud>iii", lpObj, lpTargetObj, lpTargetObj->Life, &SkillEffect, &SkillSuccessRate, &SkillTime);

			if (rand() % 100 < SkillSuccessRate)
			{
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BLEEDING, EFFECTTYPE_BLEEDING_DMG_TICK, SkillEffect, 0, 0, SkillTime); // S22 effect 90 (dump 14056F4F3): 500 ms ticks
			}
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLOOD_HOWL_STR) == true)
		{
			int SkillEffect = 0;
			int SkillSuccessRate = 0;
			int SkillTime = 0;

			g_LuaSkill.Call(lpObj->Class, "BloodHowlingStrengthener", "uud>iii", lpObj, lpTargetObj, lpTargetObj->Life, &SkillEffect, &SkillSuccessRate, &SkillTime);

			SkillSuccessRate += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDamageBloodHowling;
			SkillEffect += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDamageBloodHowling;

			if (rand() % 100 < SkillSuccessRate)
			{
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BLEEDING, EFFECTTYPE_BLEEDING_DMG_TICK, SkillEffect, 0, 0, SkillTime); // S22 effect 90 (dump 14056F5FB): 500 ms ticks
			}
		}

		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER) // Circle Shield of the target (dump 140561A80)
		{
			gObjUseSkill.CircleShieldEffect(lpObj, lpTargetObj);
		}

		if (lpObj->Type == OBJ_USER)
		{
			float fRate = 0.0;

			fRate = gObjCalCharacter.GetDoubleDamageRate(lpObj); // dump 14058B2C0

			if (gObjWingSprite(lpObj) == TRUE)
			{
				if (lpObj->pInventory[7].m_Type == ITEMGET(12, 267))
				{
					fRate += 4.0;
				}
			}

			if (lpTargetObj->Type == OBJ_USER)
			{
				fRate -= lpTargetObj->m_PlayerData->m_Resistance_Double;
			}

			if (fRate > g_ConfigRead.calc.MaxDoubleDamageRate)
			{
				fRate = g_ConfigRead.calc.MaxDoubleDamageRate;
			}

			if (rand() % 100 < fRate)
			{
				if (skill == 78 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill) == 518 || skill == 520)
				{
					int iAddDamage = 0;

					if (lpMagic->m_Skill == 520)
					{
						iAddDamage = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
					}

					gObjUseSkill.FireScreamExplosionAttack(lpObj, lpTargetObj, AttackDamage, iAddDamage);
				}

				float fDoubleDamage = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_DOUBLE_DAMAGE);

				if (fDoubleDamage > 0.0f)
				{
					AttackDamage = (INT64)((float)AttackDamage + fDoubleDamage);
				}

				if (AttackDamage > 2000000000)
				{
					AttackDamage = g_ConfigRead.calc.MaxDamageCap;
				} // S22 14056FC2B..14056FC87: before the extra hit.

				if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
				{
					if (skill == 265 || skill == 564 || skill == 566)
					{
						int nSuccessRate = 0, nDecreaseSDRate = 0;
						g_LuaSkill.Call(lpObj->Class, "DragonSlasher_DecreaseSD", "uu>ii", lpObj, lpTargetObj, &nSuccessRate, &nDecreaseSDRate);

						if (rand() % 100 < nSuccessRate)
						{
							bDragonKickSDAttackSuccess = TRUE;
							int iDragonKickSDDamage = nDecreaseSDRate * lpTargetObj->iShield / 100;
							lpTargetObj->iShield -= iDragonKickSDDamage;
							lpTargetObj->Life -= AttackDamage;
							iTotalShieldDamage += iDragonKickSDDamage;
						}

						else
						{
							iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, AttackDamage);
							lpTargetObj->iShield -= (int)iTempShieldDamage;
							lpTargetObj->Life -= AttackDamage - iTempShieldDamage;
							iTotalShieldDamage += iTempShieldDamage;
						}
					}

					else
					{
						iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, AttackDamage);
						lpTargetObj->iShield -= (int)iTempShieldDamage;
						lpTargetObj->Life -= AttackDamage - iTempShieldDamage;
						iTotalShieldDamage += iTempShieldDamage;
					}

					AttackDamage *= 2;
					if (AttackDamage > 2000000000)
					{
						AttackDamage = g_ConfigRead.calc.MaxDamageCap;
					} // S22 14056FDEE/14056FE3B.

					if (lpTargetObj->Life < 0.0f)
					{
						lpTargetObj->Life = 0.0f;
					}
				}
				else
				{
					lpTargetObj->Life -= AttackDamage;
					AttackDamage *= 2;
					if (AttackDamage > 2000000000)
					{
						AttackDamage = g_ConfigRead.calc.MaxDamageCap;
					} // S22 14056FDEE/14056FE3B.

					if (lpTargetObj->Life < 0.0f)
					{
						lpTargetObj->Life = 0.0f;
					}
				}

				MsgDamage |= 0x40;
			}

			float fTripleRate = 0.0;

			if (lpObj->Class == CLASS_RAGEFIGHTER)
			{
				fTripleRate = lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncTripleDamageRate_Monk;
			}
			else
			{
				fTripleRate = lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncTripleDamageRate;
			}

			fTripleRate += g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_TRIPLE_DAMAGE_RATE); // dump 14056FEAB
			fTripleRate += lpObj->m_PlayerData->m_btSetOpTripleDamage;

			if (lpTargetObj->Type == OBJ_USER) // extended option 30 of the attacked player (dump 14056FEB5)
			{
				fTripleRate -= g_ExtendedOptionSystem.GetValue(lpTargetObj, EXTOPT_TRIPLE_RESISTANCE);
			}

			if (fTripleRate > g_ConfigRead.calc.MaxTripleDamageRate)
			{
				fTripleRate = g_ConfigRead.calc.MaxTripleDamageRate;
			}

			if (fTripleRate > 0.0 && !(MsgDamage & 0x40) && !(MsgDamage & 1) && (rand() % 100) < fTripleRate)
			{
				INT64 nDoubleDamage = AttackDamage * 2;

				if (nDoubleDamage > 2000000000)
				{
					nDoubleDamage = g_ConfigRead.calc.MaxDamageCap;
				} // S22 14056FF27..14056FF3B.

				if (skill == 78 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skill) == 518 || skill == 520)
				{
					int iAddDamage = 0;

					if (lpMagic->m_Skill == 520)
					{
						iAddDamage = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
					}

					gObjUseSkill.FireScreamExplosionAttack(lpObj, lpTargetObj, AttackDamage, iAddDamage);

					if (skill == 265 || skill == 564 || skill == 566)
					{
						int nSuccessRate = 0, nDecreaseSDRate = 0;
						g_LuaSkill.Call(lpObj->Class, "DragonSlasher_DecreaseSD", "uu>ii", lpObj, lpTargetObj, &nSuccessRate, &nDecreaseSDRate);

						if (rand() % 100 < nSuccessRate)
						{
							bDragonKickSDAttackSuccess = TRUE;
							int iDragonKickSDDamage = nDecreaseSDRate * lpTargetObj->iShield / 100;
							lpTargetObj->iShield -= iDragonKickSDDamage;
							lpTargetObj->Life -= nDoubleDamage;
							iTotalShieldDamage += iDragonKickSDDamage;
						}

						else
						{
							iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, nDoubleDamage);
							lpTargetObj->iShield -= (int)iTempShieldDamage;
							lpTargetObj->Life -= nDoubleDamage - iTempShieldDamage;
							iTotalShieldDamage += iTempShieldDamage;
						}
					}

					else
					{
						iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, nDoubleDamage);
						lpTargetObj->iShield -= (int)iTempShieldDamage;
						lpTargetObj->Life -= nDoubleDamage - iTempShieldDamage;
						iTotalShieldDamage += iTempShieldDamage;
					}

					AttackDamage *= 3;

					if (lpTargetObj->Life < 0.0f)
					{
						lpTargetObj->Life = 0.0f;
					}
				}
				else
				{
					// S22 sub_140561A80 14056FF6C..14056FFA1: the ordinary triple also splits the extra hits into SD and life.
					iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, nDoubleDamage);
					lpTargetObj->iShield -= (int)iTempShieldDamage;
					lpTargetObj->Life -= nDoubleDamage - iTempShieldDamage;
					iTotalShieldDamage += iTempShieldDamage;
					AttackDamage *= 3;

					if (lpTargetObj->Life < 0.0f)
					{
						lpTargetObj->Life = 0.0f;
					}
				}

				if (g_ExtendedOptionSystem.GetValue(lpObj, EXTOPT_TRIPLE_DAMAGE_INCREASE) > 0.0f) // extended option 41 (dump 14056FFB9)
				{
					AttackDamage = (INT64)((float)AttackDamage + g_ExtendedOptionSystem.GetValue(lpObj, EXTOPT_TRIPLE_DAMAGE_INCREASE));
				}

				if (AttackDamage > 2000000000)
				{
					AttackDamage = g_ConfigRead.calc.MaxDamageCap;
				} // S22 14056FFE8/1405701ED.

				MsgDamage |= 0x100;
			}
		}

		if (g_ShieldSystemOn == TRUE && !bDragonKickSDAttackSuccess) // dump 140570227: CalcCharacter.ini [ShieldGage] ShieldSystem
		{
			AttackDamage -= iTotalShieldDamage;

			if (AttackDamage < 0) // dump 140570250
			{
				AttackDamage = 0;
			}
		}

		if (g_ShieldSystemOn == FALSE)
		{
			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				if (CC_MAP_RANGE(lpObj->MapNumber) && CC_MAP_RANGE(lpTargetObj->MapNumber))
				{
					AttackDamage = AttackDamage * 50 / 100;
				}
			}
		}

		MsgDamage |= this->GetHitDamageFlag(RFAttack, HitCount); // dump 14057BE40: by the hit and the hit count of the skill

		// 4th tree blocks of a player target (dump 14057031E), rolled on n/10000 with the passive x 100:
		// Protection Shield 623.. (worn shield with durability) takes 10 x the shield defense off, a full block when nothing is left
		// (flags 0x0A); Weapon Block 624.. (physical skill, right hand item with durability, flags 0x09) and Shield Block 625..
		// (flags 0x08) block the hit; a block sends a 0 damage and ends the attack. As in the dump, the life / SD of the target were
		// already taken above: the blocks only change the reported damage and skip gObjLifeCheck
		if (lpTargetObj->Type == OBJ_USER)
		{
			_MASTERLEVEL_PASSIVE_SKILL_OPTION* lpOpt = &lpTargetObj->m_PlayerData->m_MPSkillOpt;
			CItem* lpRight = &lpTargetObj->pInventory[0];
			CItem* lpShield = &lpTargetObj->pInventory[1];
			int iBlockFlag = 0;

			if (lpOpt->fMpsProtectionShield > 0.0f && lpShield->IsItem() == TRUE && lpShield->GetDetailItemType() == ITEM_SHIELD &&
				lpShield->m_Durability > 0.0f && lpOpt->fMpsProtectionShield * 100.0 > (double)(rand() % 10000))
			{
				int iShieldDefense = 10 * lpShield->m_SuccessfulBlocking; // dump 1405703E9: CItem +0x1A

				if (AttackDamage - iShieldDefense <= 0)
				{
					iBlockFlag = 0x0A;
				}
				else
				{
					AttackDamage -= iShieldDefense;
				}
			}

			if (iBlockFlag == 0 && lpOpt->fMpsWeaponBlock > 0.0f && MagicDamageC.GetSkillType(skill) == 0 && lpRight->IsItem() == TRUE &&
				lpRight->m_Durability > 0.0f && lpOpt->fMpsWeaponBlock * 100.0 > (double)(rand() % 10000))
			{
				iBlockFlag = 0x09;
			}

			if (iBlockFlag == 0 && lpOpt->fMpsShieldBlock > 0.0f && lpOpt->fMpsShieldBlock * 100.0 > (double)(rand() % 10000) &&
				lpShield->IsItem() == TRUE && lpShield->GetDetailItemType() == ITEM_SHIELD && lpShield->m_Durability > 0.0f)
			{
				iBlockFlag = 0x08;
			}

			if (iBlockFlag != 0)
			{
				MsgDamage |= iBlockFlag;
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, MsgDamage, 0);
				return FALSE;
			}
		}

		// dump 140570592: Plugins\CustomBuffSystem.xml damage percent of the user against monsters / users
		if (g_CustomBuffSystem.IsEnabled() == true && lpObj->Type == OBJ_USER && (lpTargetObj->Type == OBJ_MONSTER || lpTargetObj->Type == OBJ_USER))
		{
			int iDmgInc = (lpTargetObj->Type == OBJ_MONSTER) ? lpObj->m_PlayerData->m_iCustomBuffDmgIncPvE : lpObj->m_PlayerData->m_iCustomBuffDmgIncPvP;

			if (iDmgInc > 0)
			{
				INT64 i64Damage = (INT64)AttackDamage + (INT64)AttackDamage * iDmgInc / 100;

				AttackDamage = (i64Damage > 2000000000) ? g_ConfigRead.calc.MaxDamageCap : i64Damage;
			}
		}

		gObjLifeCheck(lpTargetObj, lpObj, AttackDamage, 0, MSBFlag, MsgDamage, skill, (int)iTotalShieldDamage, 0);

		// additional damage (dump 140570651): skills with AddDamage in SkillList.xml, AdditionalDamageChanceRatePlus + the
		// enhancement 1007 of the 4th (or the 5th skill's required) skill + the card option; the damage again on the life
		if (lpMagic != NULL)
		{
			float fAddRate = (MagicDamageC.GetSkillAddDamage(skill) == 1) ? (float)gObjUseSkill.m_SkillData.AdditionalDamageChanceRatePlus : 0.0f;

			if (g_SkillTree4th.IsTreeSkill(skill) == true)
			{
				fAddRate += g_SkillTree4th.GetSkillEnhanceValue(lpObj, skill, 1007);
			}

			fAddRate += g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_ADDITIONAL_DAMAGE_RATE);
			fAddRate += g_AbilityCard.GetSkillEnhanceValue(lpObj, skill, 1007);

			if (rand() % 100 < (int)fAddRate)
			{
				INT64 iAddDamage = (lpTargetObj->Class >= 709 && lpTargetObj->Class <= 712) ? 1 : AttackDamage;

				lpTargetObj->Life -= iAddDamage;

				if (lpTargetObj->Life < 0.0)
				{
					lpTargetObj->Life = 0.0;
				}

				gObjLifeCheck(lpTargetObj, lpObj, iAddDamage, 0, MSBFlag, MsgDamage, skill, 0, 0);
			}
		}

		// bleeding / hemorrhage of the magic circles (dump 536162): BleedingDamageRate % of the damage + the debuff value, twice for
		// hemorrhage
		if (byReflect == FALSE && lpObj->Type == OBJ_USER)
		{
			static const int s_Bleed[2] = {BUFFTYPE_BLEEDING_275, BUFFTYPE_HEMORRHAGE_279};

			for (int i = 0; i < 2; i++)
			{
				int iBleedValue = 0;

				if (gObjGetValueOfBuffIndex(lpTargetObj, s_Bleed[i], &iBleedValue, 0) == TRUE)
				{
					INT64 iBleedDamage = (INT64)(i + 1) * gObjUseSkill.m_SkillData.BleedingDamageRate * (AttackDamage + iBleedValue) / 100;

					lpTargetObj->Life -= iBleedDamage;

					if (lpTargetObj->Life < 0.0)
					{
						lpTargetObj->Life = 0.0;
					}

					gObjLifeCheck(lpTargetObj, lpObj, iBleedDamage, 0, MSBFlag, MsgDamage, skill, 0, 0);
				}
			}
		}

		if (iTotalShieldDamage > 0)
		{
			g_Log.Add("[PvP System] Victim:[%s][%s], Attacker:[%s][%s] - SD[%I64d] HP[%f] -> SD[%d] HP[%f]", lpTargetObj->AccountID, lpTargetObj->Name, lpObj->AccountID, lpObj->Name, (INT64)lpTargetObj->iShield + iTotalShieldDamage, lpTargetObj->Life + AttackDamage, lpTargetObj->iShield, lpTargetObj->Life);
		}
	}
	else
	{
		if (lpObj->Type != OBJ_MONSTER || lpObj->m_iPentagramMainAttribute <= 0)
		{
			GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, MsgDamage, 0);
		}
	}

	if (byPentagramAttack == TRUE)
	{
		this->PentagramAttack(lpObj, lpTargetObj, lpMagic, MSBFlag, MsgDamage, AttackDamage, iTargetDefense);
	}

	this->ExtraAbilityAttack(lpObj, lpTargetObj, lpMagic, -1); // dump 140561A80: MonsterList ExtraDamageMin/Max hit of a monster

	if (lpObj->Life <= 0.0f && lpObj->Type == OBJ_USER)
	{
		if (lpObj->m_CheckLifeTime <= 0)
		{
			lpObj->lpAttackObj = lpTargetObj;

			if (lpTargetObj->Type == OBJ_USER)
			{
				lpObj->m_bAttackerKilled = true;
			}
			else
			{
				lpObj->m_bAttackerKilled = false;
			}

			lpObj->m_CheckLifeTime = 3;
		}
	}

	// dump 140561A80: no mace stun. The master 354 (PlayerData+0xAA88, iMpsAddSturn) is read in S22 only as an ignore defense rate
	// (GetTargetDefense 14057BB29, stat window 14058AF82) and cleared without a mace (CalcCharacter 1405879D9); the 9.5 stun of
	// the mace hits (2 s, Iron Defense 134 / 165 immune, stun resistance) is removed. Note: the block also dereferenced
	// m_PlayerData of a monster attacker holding a mace in its inventory slots

	if (lpMagic)
	{
		if (lpMagic->m_Skill == 332)
		{
			float fSpringValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);

			if (fSpringValue > 0.0f)
			{
				float fPercent = rand() % 100;

				if (fPercent < fSpringValue)
				{
					gObjBackSpring2(lpTargetObj, lpObj, 2);
				}
			}
		}

		else if (lpMagic->m_Skill == 494)
		{
			float fSpringValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);

			if (fSpringValue > 0.0f)
			{
				float fPercent = rand() % 100;

				if (fPercent < fSpringValue)
				{
					gObjBackSpring2(lpTargetObj, lpObj, 2);
				}
			}
		}
	}

	if (lpMagic)
	{
		gObjUseSkill.SpecificSkillAdditionTreat(lpObj, lpTargetObj, lpMagic, AttackDamage);

		if (lpTargetObj->Class == CORE_MAGRIFFI_FAKE_ILLUSION && CCoreMagriffi::IsIllusionDebuffSkill(lpMagic->m_Skill) == true)
		{
			g_CoreMagriffi.ApplyDebuffIllusionBossMonster(lpObj, lpTargetObj, lpMagic);
		}
	}

	if (g_ConfigRead.antihack.EnabledAntiRefTimeCheck && MSBFlag)
	{
		if (lpTargetObj->Type == OBJ_USER)
		{
			lpTargetObj->m_PlayerData->m_dwMSBFlagAttackDisable = GetTickCount();
		}
	}

	return TRUE;
}

// S22 - dump 1405716E0: elemental part of a hit. The damage (GetElementalDamage) is cut to 10 % by the Bastion of the target, the
// Radiance options of the attacker recover its SD / life (rank 2) or put Hemorrhage / Paralysis / Bondage / Punish / Blindness
// on the target (rank 3, CalcCharacter.ini [Elemental] cooldowns, Scripts\Skills chances), and between players 90 % goes to the SD
// S22 IGC.GameServer_R_dump.exe sub_1405716E0: physical input, elemental damage and temporary SD share are QWORD.
// Character SD stays DWORD; preserve the documented local correction of the original partial-SD life subtraction.
BOOL CObjAttack::PentagramAttack(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf* lpMagic, BYTE MSBFlag, int MsgDamage, INT64 AttackDamage, int iTargetDefense)
{
	bool bPentagramEquip = false;
	INT64 PentagramAttackDamage = 0;
	char PentagramDamageType1 = 0;
	char PentagramDamageType2 = 0;

	// dump 140571703: a reflected hit (MsgDamage 4) carries no elemental part
	if ((MsgDamage & 4) != 0)
	{
		return TRUE;
	}

	if (lpObj->Type == OBJ_USER)
	{
		if (g_PentagramSystem.IsPentagramItem(&lpObj->pInventory[236]) == true && lpObj->pInventory[236].m_IsValidItem == true)
		{
			bPentagramEquip = true;
		}
	}
	else if (lpObj->Type == OBJ_MONSTER && lpObj->m_iPentagramMainAttribute > 0)
	{
		bPentagramEquip = true;
	}

	if (bPentagramEquip == true)
	{
		PentagramAttackDamage = this->GetElementalDamage(lpObj, lpTargetObj, &PentagramDamageType1, &PentagramDamageType2, AttackDamage, iTargetDefense);
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE &&
		lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE &&
		lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide && g_CastleSiege.m_bCastleSiegeFriendlyFire == false)
	{
		PentagramAttackDamage = 0;
	}

	// dump 140571841: no elemental damage between members of the same guild while the Arca Battle is played, unless FriendlyFire
	// (the elemental damage is not scaled by DamageReduction)
	if (g_ArcaBattle.IsArcaBattleServer() == TRUE && g_ArcaBattle.GetState() == ARCA_STATE_PLAYING && lpObj->Type == OBJ_USER &&
		lpTargetObj->Type == OBJ_USER && lpObj->m_PlayerData->lpGuild != NULL && lpTargetObj->m_PlayerData->lpGuild != NULL &&
		lpObj->m_PlayerData->lpGuild->Number == lpTargetObj->m_PlayerData->lpGuild->Number && g_ArcaBattle.IsFriendlyFire() == false)
	{
		PentagramAttackDamage = 0;
	}

	// dump 1405716E0: nor on a target of the Illusion Temple (maps 45..49) / League (98, 99) while it is played, under the protection
	// skill (players) or of the same party as the attacker
	if (lpTargetObj->MapNumber >= MAP_INDEX_ILLUSIONTEMPLE1 && lpTargetObj->MapNumber <= MAP_INDEX_ILLUSIONTEMPLE5 &&
		g_IT_Event.GetIllusionTempleState(lpTargetObj->MapNumber) == 2)
	{
		if (lpTargetObj->Type == OBJ_USER && g_IT_Event.CheckSkillProdection(lpTargetObj->m_nITR_Index, lpTargetObj->MapNumber) == TRUE)
		{
			PentagramAttackDamage = 0;
		}

		if (lpObj->PartyNumber == lpTargetObj->PartyNumber)
		{
			PentagramAttackDamage = 0;
		}
	}
	else if (ITL_MAP_RANGE(lpTargetObj->MapNumber) && g_IllusionTempleLeagueEvent.GetIllusionTempleLeagueState(lpTargetObj->MapNumber) == 2)
	{
		if (lpTargetObj->Type == OBJ_USER && g_IllusionTempleLeagueEvent.CheckSkillProdection(lpTargetObj->m_nITLIndex, lpTargetObj->MapNumber) == TRUE)
		{
			PentagramAttackDamage = 0;
		}

		if (lpObj->PartyNumber == lpTargetObj->PartyNumber)
		{
			PentagramAttackDamage = 0;
		}
	}

	if (PentagramAttackDamage > 0)
	{
		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BASTION) == TRUE)
		{
			PentagramAttackDamage = 10 * PentagramAttackDamage / 100;
		}

		if (lpObj->Type == OBJ_USER && bPentagramEquip == true) // Radiance rank 2: option 1 SD / 2 life from the elemental damage, 30 %
		{
			int iOption = lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_RADIANCE][1].iOptionNum;

			if ((iOption == 1 || iOption == 2) && rand() % 100 < 30)
			{
				INT64 iRecover = (INT64)PentagramAttackDamage * lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_RADIANCE][1].iValue / 100;

				if (iOption == 1)
				{
					lpObj->iShield = (int)min((INT64)lpObj->iShield + iRecover, (INT64)(lpObj->iMaxShield + lpObj->iAddShield));
				}
				else
				{
					lpObj->Life = min(lpObj->Life + (double)iRecover, lpObj->MaxLife + lpObj->AddLife);
				}

				GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
			}
		}

		// Bastion (Radiance rank 2 option 3 of the target): below the Scripts\Skills shield percent, buff 238 for the option value
		if (lpTargetObj->Type == OBJ_USER && lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_RADIANCE][1].iOptionNum == 3)
		{
			int iMaxShield = lpTargetObj->iMaxShield + lpTargetObj->iAddShield;

			if (iMaxShield > 0)
			{
				int iShieldPercent = 100 * lpTargetObj->iShield / iMaxShield;
				int iSuccessRate = 0;
				int iMinShieldPercent = 0;

				g_LuaSkill.Call(lpObj->Class, "Bastion", "uu>ii", lpObj, lpTargetObj, &iSuccessRate, &iMinShieldPercent);

				if (iShieldPercent < iMinShieldPercent && rand() % 100 + 1 <= iSuccessRate &&
					GetTickCount64() - lpTargetObj->m_PlayerData->m_dwBastionTime > (ULONGLONG)(1000 * g_ConfigRead.calc.RadianceBastionCooldown))
				{
					gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BASTION, 0, 0, 0, 0, lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_RADIANCE][1].iValue);
					lpTargetObj->m_PlayerData->m_dwBastionTime = GetTickCount64();
				}
			}
		}

		if (lpObj->Type == OBJ_USER)
		{
			this->RadianceAttack(lpObj, lpTargetObj, PentagramDamageType2 != 0, MSBFlag);
		}
	}

	// CalcCharacter.ini [Elemental] <class>ElementalDamageIncByWings: the wing attack increase also on the elemental damage (dump 14057225F)
	if (lpObj->Type == OBJ_USER && g_ConfigRead.calc.ElementalDamageIncByWings[lpObj->Class] == true && gObjWingSprite(lpObj) == TRUE)
	{
		this->WingIncreaseDamage(&lpObj->pInventory[7], PentagramAttackDamage);
	}

	if (bPentagramEquip == false)
	{
		return TRUE;
	}

	char btMsgType = (PentagramDamageType2 != 0) ? PentagramDamageType2 : PentagramDamageType1;

	// dump 140572273: the elemental number carries the multi hit flags (0x10 / 0x20) of the physical hit
	btMsgType |= (MsgDamage & 0x30);

	if (PentagramAttackDamage <= 0)
	{
		// dump 140572298: a first hit (0x10) on a dead target is sent as a following hit (0x20)
		if ((MsgDamage & 0x10) != 0 && lpTargetObj->Life <= 0.0)
		{
			btMsgType = (btMsgType & ~0x10) | 0x20;
		}

		GSProtocol.GCElementalDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, btMsgType);
		return TRUE;
	}

	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
	{
		INT64 iSDDamage = 90 * PentagramAttackDamage / 100;
		PentagramAttackDamage -= iSDDamage;

		if (PentagramAttackDamage < 0)
		{
			PentagramAttackDamage = 0;
		}

		if (iSDDamage > 0)
		{
			if (lpTargetObj->iShield <= 0)
			{
				if (g_ConfigRead.calc.ElementalDamageAffectSDOnly == false)
				{
					lpTargetObj->Life -= iSDDamage + PentagramAttackDamage; // dump 1405723A7: without SD the whole damage goes to the life
				}
			}
			else if (lpTargetObj->iShield >= iSDDamage)
			{
				lpTargetObj->iShield -= (int)iSDDamage;
			}
			else
			{
				INT64 iLeft = iSDDamage - lpTargetObj->iShield;
				lpTargetObj->iShield = 0;

				// dump 140572382 takes Life -= iLeft - (life part), which heals the target when the life part is the bigger one
				// (original defect): the life only loses what the SD could not absorb, as with a full SD (dump 140572393)
				if (g_ConfigRead.calc.ElementalDamageAffectSDOnly == false)
				{
					lpTargetObj->Life -= iLeft;
				}
			}

			PentagramAttackDamage += iSDDamage; // the dump reports SD and life part together
		}
		else
		{
			if (g_DevilSquareNormal.IsGoblinMonster(lpTargetObj->Class) == TRUE) // dump 1405723C8: the Chaos Goblin takes 1
			{
				PentagramAttackDamage = 1;
			}

			lpTargetObj->Life -= PentagramAttackDamage;
		}
	}
	else
	{
		if (g_DevilSquareNormal.IsGoblinMonster(lpTargetObj->Class) == TRUE) // dump 1405723C8: the Chaos Goblin takes 1
		{
			PentagramAttackDamage = 1;
		}

		lpTargetObj->Life -= PentagramAttackDamage;
	}

	if (lpTargetObj->Life < 0.0)
	{
		lpTargetObj->Life = 0.0;
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		GSProtocol.GCReFillSend(lpTargetObj->m_Index, lpTargetObj->Life, 0xFF, 0, lpTargetObj->iShield);
	}

	gObjLifeCheck(lpTargetObj, lpObj, PentagramAttackDamage, 0, MSBFlag, btMsgType, 0, 0, TRUE);

	// dump 140572468: the hit wakes the Core Magriffi fake illusion (718) from the sleep
	if (lpTargetObj->Class == CORE_MAGRIFFI_FAKE_ILLUSION && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_SLEEP) == TRUE)
	{
		gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_SLEEP);
	}

	return TRUE;
}

// S22 - dump 1405716E0: Radiance rank 3 options of the attacker (and the extended options 36 paralysis / punish). Each has its
// CalcCharacter.ini [Elemental] cooldown; Punish needs an excellent / critical elemental hit and PentagramPunishPvP / PvM
void CObjAttack::RadianceAttack(LPOBJ lpObj, LPOBJ lpTargetObj, bool bSpecialHit, BYTE MSBFlag)
{
	int iOption = lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_RADIANCE][2].iOptionNum;
	int iValue = lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_RADIANCE][2].iValue;
	ULONGLONG dwNow = GetTickCount64();

	if (iOption <= 0 && g_ExtendedOptionSystem.IsAnyEnable() == false)
	{
		return;
	}

	if (iOption == 1 && dwNow - lpObj->m_PlayerData->m_dwHemorrhageTime > (ULONGLONG)(1000 * g_ConfigRead.calc.RadianceBleedingCooldown))	// Hemorrhage
	{
		int iRate = 0;
		int iDuration = 0;
		g_LuaSkill.Call(lpObj->Class, "Hemorrhage", "uu>ii", lpObj, lpTargetObj, &iRate, &iDuration);

		if (rand() % 100 + 1 <= iRate)
		{
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_HEMORRHAGE, 18, iValue, 0, 0, iDuration);
			lpObj->m_PlayerData->m_dwHemorrhageTime = dwNow;
		}
	}

	if (iOption == 2 || lpObj->m_PlayerData->m_iExtOptParalyzeTime > 0)	// Paralysis (with the extended option 36)
	{
		this->ElementalParalysis(lpObj, lpTargetObj, iOption == 2 ? iValue : 0);
	}

	if (iOption == 3 && dwNow - lpObj->m_PlayerData->m_dwBondageTime > (ULONGLONG)(1000 * g_ConfigRead.calc.RadianceBindingCooldown))	// Bondage
	{
		int iRate = 0;
		g_LuaSkill.Call(lpObj->Class, "Bondage", "uu>i", lpObj, lpTargetObj, &iRate);

		if (rand() % 100 + 1 <= iRate)
		{
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BONDAGE, 0, 0, 0, 0, iValue);
			lpObj->m_PlayerData->m_dwBondageTime = dwNow;
		}
	}

	// TODO(S22): the dump also punishes with PlayerData+44544 > 0, written only by virtualized code
	if (iOption == 4 && bSpecialHit == true)	// Punish
	{
		bool bAllowed = (lpTargetObj->Type == OBJ_USER) ? g_ConfigRead.calc.PentagramPunishPvP :
			(lpTargetObj->Type == OBJ_MONSTER && g_ConfigRead.calc.PentagramPunishPvM && lpTargetObj->m_btPunishImmune == 0);	// MonsterList PunishImmune

		if (bAllowed == true && (g_ConfigRead.calc.RadiancePunishCooldown == 0 || dwNow - lpObj->m_PlayerData->m_dwPunishTime > (ULONGLONG)(1000 * g_ConfigRead.calc.RadiancePunishCooldown)) &&
			rand() % 100 < 30)
		{
			INT64 iDamage = (INT64)(iValue * (lpTargetObj->MaxLife + lpTargetObj->AddLife) / 100.0);
			INT64 iMax = (lpTargetObj->Type == OBJ_USER) ? g_ConfigRead.calc.PunishMaxDamagePvP : g_ConfigRead.calc.PunishMaxDamagePvM;

			if (iDamage > iMax)
			{
				iDamage = iMax;
			}

			g_Log.Add("[Pentagram PvP System] Attacker(%s)(%s) Victim(%s)(%s) Punish Option Effect : TargetLife %I64d -> %I64d",
				lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID, lpTargetObj->Name, (INT64)lpTargetObj->Life, (INT64)lpTargetObj->Life - iDamage);

			lpTargetObj->Life = (lpTargetObj->Life > (double)iDamage) ? lpTargetObj->Life - (double)iDamage : 0.0;
			gObjLifeCheck(lpTargetObj, lpObj, (int)iDamage, 0, MSBFlag, 0, 0, 0, TRUE);
			GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0, 0);	// dump 14057210B: empty hit packet after the punish
			lpObj->m_PlayerData->m_dwPunishTime = dwNow;
		}
	}

	if (iOption == 5 && dwNow - lpObj->m_PlayerData->m_dwBlindnessTime > (ULONGLONG)(1000 * g_ConfigRead.calc.RadianceBlindCooldown))	// Blindness
	{
		int iRate = 0;
		int iDuration = 0;
		g_LuaSkill.Call(lpObj->Class, "Blindness", "uu>ii", lpObj, lpTargetObj, &iRate, &iDuration);

		if (rand() % 100 + 1 <= iRate)
		{
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BLINDNES, 0, iValue, 0, iValue, iDuration);
			lpObj->m_PlayerData->m_dwBlindnessTime = dwNow;
		}
	}
}


// dump 1405716E0: Paralysis (buff 240, effect 20) from the Radiance rank 3 option 2 and / or the extended option 36, for both
// durations, at most once per CalcCharacter.ini [Elemental] RadianceParalyzeCooldown. The chance is the option 36
// OptionProbability (n/10000) or, without one, the Paralysis(oPlayer) rate of Scripts\Skills (n/100)
void CObjAttack::ElementalParalysis(LPOBJ lpObj, LPOBJ lpTargetObj, int iRadianceDuration)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	int iDuration = iRadianceDuration + lpObj->m_PlayerData->m_iExtOptParalyzeTime;	// +44444 + +44536

	if (iDuration <= 0)
	{
		return;
	}

	ULONGLONG dwNow = GetTickCount64();

	if (dwNow - lpObj->m_PlayerData->m_dwParalyzeTime <= (ULONGLONG)(1000 * g_ConfigRead.calc.RadianceParalyzeCooldown))
	{
		return;
	}

	int iRate = 0;
	int iRange = 100;
	float fRate = g_ExtendedOptionSystem.GetRate(lpObj, EXTOPT_PARALYZE);	// PlayerData+74372

	if (fRate > 0.0f)
	{
		iRate = (int)fRate;
		iRange = 10000;
	}
	else
	{
		g_LuaSkill.Call(lpObj->Class, "Paralysis", "uu>i", lpObj, lpTargetObj, &iRate);
	}

	if (rand() % iRange + 1 > iRate)	// 1406AFB90(1, range)
	{
		return;
	}

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_PARALYSIS, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, iDuration);
	lpObj->m_PlayerData->m_dwParalyzeTime = GetTickCount64();
}

// dump 140692120 (CObjAttack::Attack_2): ItemCalc.lua Wings_CalcIncAttack(WingID, WingLevel, WingKindB) is a percent added to the damage
// S22 IGC.GameServer_R_dump.exe sub_140692120: QWORD damage reference, double Lua percent, signed QWORD truncation.
void CObjAttack::WingIncreaseDamage(CItem* lpWing, INT64& iDamage)
{
	double dRate = 0.0;

	g_ConfigRead.m_ItemCalcLua.Generic_Call("Wings_CalcIncAttack", "iii>d", lpWing->m_Type, lpWing->m_Level, GetItemKindB(lpWing->m_Type), &dRate);
	iDamage = (INT64)((100.0 + dRate) * (double)iDamage / 100.0);
}

// dump 1406921B0: ItemCalc.lua Wings_CalcAbsorb(WingID, WingLevel, WingKindB, MLS_WingOption) is a percent taken off the damage;
// the master option is the wing damage block passive (PlayerData+0xABB4) when positive
// Local extraction of S22 IGC.GameServer_R_dump.exe sub_14054EF90, inline 14054F55A..14054F5D6.
// Muun converts signed DWORD damage to double and truncates back to DWORD; it does not call the QWORD core helper.
void CObjAttack::WingAbsorbDamage(LPOBJ lpObj, CItem * lpWing, int & iDamage)
{
	double dBlock = 0.0;
	double dRate = 0.0;

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamageBlock > 0.0f)
	{
		dBlock = lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamageBlock;
	}

	g_ConfigRead.m_ItemCalcLua.Generic_Call("Wings_CalcAbsorb", "iiid>d", lpWing->m_Type, lpWing->m_Level, GetItemKindB(lpWing->m_Type), dBlock, &dRate);
	iDamage = (int)((100.0 - dRate) * (double)iDamage / 100.0);
}

// S22 IGC.GameServer_R_dump.exe sub_1406921B0: QWORD damage reference, double Lua percent, signed QWORD truncation.
void CObjAttack::WingAbsorbDamage(LPOBJ lpObj, CItem* lpWing, INT64& iDamage)
{
	double dBlock = 0.0;
	double dRate = 0.0;

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamageBlock > 0.0f)
	{
		dBlock = lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamageBlock;
	}

	g_ConfigRead.m_ItemCalcLua.Generic_Call("Wings_CalcAbsorb", "iiid>d", lpWing->m_Type, lpWing->m_Level, GetItemKindB(lpWing->m_Type), dBlock, &dRate);
	iDamage = (INT64)((100.0 - dRate) * (double)iDamage / 100.0);
}

// lpMinMax (dump flag): only the damage range of a player, min and max of both hands with the skill (the extra damage, 1405798F0)
// S22 IGC.GameServer_R_dump.exe sub_140572E90: selected damage and return are signed QWORD.
// Native min/max, random ranges, defense and effect values retain DWORD arithmetic; only the selected hit is widened.
INT64 CObjAttack::GetAttackDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int targetDefense, int& effect, CMagicInf* lpMagic, int* lpMinMax, int iAttackType)
{
	INT64 ad;
	int sub;
	int SkillRightMaxDamage = 0;
	int SkillRightMinDamage = 0;
	int SkillLeftMaxDamage = 0;
	int SkillLeftMinDamage = 0;
	CItem* lpRight = &lpObj->pInventory[0];
	CItem* lpLeft = &lpObj->pInventory[1];
	BOOL bTwoHandWeapon = FALSE;

	if (lpObj->Type == OBJ_MONSTER || lpObj->Type == OBJ_NPC)
	{
		// dump 14057405E..14057408D: the range of a monster is its extra damage range (obj+0x136C / +0x1370)
		if (lpMinMax != NULL)
		{
			lpMinMax[0] = lpObj->m_iExtraDamageMin;
			lpMinMax[1] = lpObj->m_iExtraDamageMax;
			return 1;
		}

		int AttackMin = 0;
		sub = lpObj->m_AttackDamageMax - lpObj->m_AttackDamageMin;

		if (sub < 0)
		{
			g_Log.Add("Monster Class [%d] Damage is 0, check files configuration", lpObj->Class);
			return 0;
		}

		if (iAttackType == MSE_TYPE_MONSTER_EXCELENT_DAMAGE_ATTACK) // 120 % of the max damage (dump 1405740C7, the attack type 28)
		{
			if (lpObj->m_iPentagramMainAttribute > 0)
			{
				AttackMin = 120 * (lpObj->m_iPentagramAttackMax + lpObj->m_AttackDamageMax) / 100;
			}
			else
			{
				AttackMin = 120 * lpObj->m_AttackDamageMax / 100;
			}
		}
		else
		{
			AttackMin = lpObj->m_AttackDamageMin + (rand() % (sub + 1));
		}

		// dump 14057410E..1405741FA: the monster class 918 rolls critical / excellent with its own rates (capped by
		// CalcCharacter.ini [OptionLimit]): the max damage, + 20 % of it for an excellent hit
		if (lpObj->Class == 918)
		{
			BOOL bMonsterCritical = FALSE;

			if (lpObj->m_CriticalDamage > 0)
			{
				int iRate = (lpObj->m_CriticalDamage > g_ConfigRead.calc.MaxCriticalDamageRate) ? g_ConfigRead.calc.MaxCriticalDamageRate : lpObj->m_CriticalDamage;

				if ((rand() % 100) < iRate)
				{
					bMonsterCritical = TRUE;
					effect = 3;
				}
			}

			if (lpObj->m_ExcelentDamage > 0)
			{
				int iRate = (lpObj->m_ExcelentDamage > g_ConfigRead.calc.MaxExcellentDamageRate) ? g_ConfigRead.calc.MaxExcellentDamageRate : lpObj->m_ExcelentDamage;

				if ((rand() % 100) < iRate)
				{
					bMonsterCritical = TRUE;
					effect = 2;
				}
			}

			if (bMonsterCritical == TRUE)
			{
				AttackMin = lpObj->m_AttackDamageMax;

				if (effect == 2)
				{
					AttackMin += lpObj->m_AttackDamageMax * 20 / 100;
				}
			}
		}

		lpObj->m_AttackDamageRight = AttackMin;
		lpObj->m_AttackDamageLeft = AttackMin;
	}
	else
	{
		int cDamage = 0;

		// dump 140572F96: classes 1 / 3 / 4 / 6 / 9 / 10 (bit mask 0x64A), two valid weapons of groups 0..3. The one flag of the dump for
		// the skill left damage, the Muun 65 % rule, the left weapon rise and the two hand damage sum
		if (lpObj->Class == CLASS_DARKLORD ||
			lpObj->Class == CLASS_KNIGHT ||
			lpObj->Class == CLASS_MAGUMSA ||
			lpObj->Class == CLASS_RAGEFIGHTER ||
			lpObj->Class == CLASS_SLAYER ||
			lpObj->Class == CLASS_GUNCRUSHER)
		{
			if (lpRight->m_Type >= ITEMGET(0, 0) && lpRight->m_Type < ITEMGET(4, 0) &&
				lpLeft->m_Type >= ITEMGET(0, 0) && lpLeft->m_Type < ITEMGET(4, 0))
			{
				if (lpRight->m_IsValidItem && lpLeft->m_IsValidItem)
				{
					bTwoHandWeapon = TRUE;
				}
			}
		}

		if (lpMagic)
		{
			if ((lpMagic->m_Skill == 60 || lpMagic->m_Skill == 509) && lpObj->SkillLongSpearChange) // #error 60 and skil from GEt is 66???
			{
				SkillRightMaxDamage = DefMagicInf[66].m_DamageMax; // #error ???
				SkillRightMinDamage = DefMagicInf[66].m_DamageMin; // #error ???
			}
			else
			{
				SkillRightMaxDamage = lpMagic->m_DamageMax;
				SkillRightMinDamage = lpMagic->m_DamageMin;
			}

			if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
			{
				float fDamage = g_MasterLevelSkillTreeSystem.GetSkillAttackDamage(lpObj, lpMagic->m_Skill);
				SkillRightMaxDamage += fDamage;
				SkillRightMinDamage += fDamage;
			}

			g_SkillTree4th.AddSkillAttackDamage(lpObj, lpMagic->m_Skill, SkillRightMinDamage, SkillRightMaxDamage); // dump 140572E90

			// dump 1405731CB..14057320C: the skill card damage of a 5th skill (14028F2D0) is part of the skill damage, like the base,
			// master and 4th tree damage: it goes into the right hand before the copy below, so with a weapon in both hands the
			// left hand gets none of them (the 26/10 change that also gave it to the left hand counted the card twice: reverted)
			if (g_AbilityCard.IsTreeSkill(lpMagic->m_Skill) == true)
			{
				float fCardDamage = (float)g_AbilityCard.GetSkillCardDamage(lpObj, lpMagic->m_Skill);

				SkillRightMaxDamage = (int)((float)SkillRightMaxDamage + fCardDamage);
				SkillRightMinDamage = (int)((float)SkillRightMinDamage + fCardDamage);
			}

			// dump 140573216..140573248: with a weapon in both hands the left skill damage starts at 0
			if (bTwoHandWeapon == FALSE)
			{
				SkillLeftMaxDamage = SkillRightMaxDamage;
				SkillLeftMinDamage = SkillRightMinDamage;
			}

			SkillRightMaxDamage += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
			SkillRightMinDamage += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
			SkillLeftMaxDamage += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
			SkillLeftMinDamage += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];

			if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ARCA_FIRETOWER) == TRUE)
			{
				int nEffectValue = 0;
				gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ARCA_FIRETOWER, &nEffectValue, NULL);

				SkillRightMaxDamage += nEffectValue;
				SkillRightMinDamage += nEffectValue;
				SkillLeftMaxDamage += nEffectValue;
				SkillLeftMinDamage += nEffectValue;
			}

			// Illusion Blade Strengthener / Mastery / Grand Mastery (buffs 406..408, dump 140572E90): the master value kept at obj+0xDF4
			if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ILLUSION_BLADE_STRENGTHENER) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ILLUSION_BLADE_MASTERY) == TRUE ||
				gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ILLUSION_BLADE_GRAND_MASTERY) == TRUE)
			{
				int iIllusionBlade = (int)lpObj->m_fIllusionBladeValue;

				SkillRightMaxDamage += iIllusionBlade;
				SkillRightMinDamage += iIllusionBlade;
				SkillLeftMaxDamage += iIllusionBlade;
				SkillLeftMinDamage += iIllusionBlade;
			}

			// Lugard's Protection field buffs 448 / 449 (dump 14058AD30)
			{
				int nLugardDamage = gObjUseSkill.GetLugardSkillDamage(lpObj);

				SkillRightMaxDamage += nLugardDamage;
				SkillRightMinDamage += nLugardDamage;
				SkillLeftMaxDamage += nLugardDamage;
				SkillLeftMinDamage += nLugardDamage;
			}

			{
				int nObsidianDamage = this->GetObsidianDamage(lpObj);

				SkillRightMaxDamage += nObsidianDamage;
				SkillRightMinDamage += nObsidianDamage;
				SkillLeftMaxDamage += nObsidianDamage;
				SkillLeftMinDamage += nObsidianDamage;
			}

			// dump 1405732EA / 140573322 (5 / 12), the rest after the critical / excellent roll: Muun skill damage options
			{
				int iMuunSkillMin = 0;
				int iMuunSkillMax = 0;

				g_CMuunSystem.AddMuunSkillDamage(lpObj, lpTargetObj, iMuunSkillMin, iMuunSkillMax);

				SkillRightMaxDamage += iMuunSkillMax;
				SkillRightMinDamage += iMuunSkillMin;
				SkillLeftMaxDamage += iMuunSkillMax;
				SkillLeftMinDamage += iMuunSkillMin;
			}

			// dump 14057333C..1405733BB: SkillList StatType / StatValue damage, right after the Muun option 12, both hands
			this->AddSkillStatDamage(lpObj, lpMagic->m_Skill, SkillRightMinDamage, SkillRightMaxDamage);
			this->AddSkillStatDamage(lpObj, lpMagic->m_Skill, SkillLeftMinDamage, SkillLeftMaxDamage);

			// dump 1405733C9..140573438: Marksman (650, PlayerData+0xAC30), only on the skills of an Elf at distance >= 4, before the
			// left hand 80 % of the bow skills
			if (lpObj->Class == CLASS_ELF && lpObj->m_PlayerData->m_MPSkillOpt.fMpsMarksman > 0.0f && gObjCalDistance(lpObj, lpTargetObj) >= 4)
			{
				float fMarksman = lpObj->m_PlayerData->m_MPSkillOpt.fMpsMarksman;

				SkillRightMaxDamage = (int)((float)SkillRightMaxDamage + fMarksman);
				SkillRightMinDamage = (int)((float)SkillRightMinDamage + fMarksman);
				SkillLeftMaxDamage = (int)((float)SkillLeftMaxDamage + fMarksman);
				SkillLeftMinDamage = (int)((float)SkillLeftMinDamage + fMarksman);
			}

			// dump 14057343C..140573525: S22 no longer adds the m_AddResistance of the skill element (9.5 code, removed as in
			// GetAttackDamageWizard)

			// dump 140573525..14057359F: PlayerData+0x116 (Jewel of Harmony HJOpAddSkillAttack), +0x150 (m_wHarmonyRenewalEffect[8])
			// and float +0x14C64 (m_fAbilityCardOption[41]); ours folds the last two into HJOpAddSkillAttack (HarmonyOptionRenewal)
			// and SetOpAddSkillAttack (CAbilityCard::CalcOption), same sum
			SkillRightMaxDamage += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
			SkillRightMinDamage += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
			SkillLeftMaxDamage += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
			SkillLeftMinDamage += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;

			if (lpMagic->m_Skill == 65 || lpMagic->m_Skill == 519)
			{
				int iPartyCount = this->GetPartyMemberCount(lpObj);
				int addskilldamage = g_CharacterStatInfo.GetAddStat(lpObj, 4, 3) / 10 + (iPartyCount * 50); // #formula (dump 1405736E4: command of GetAddStat 140572F5E)

				SkillRightMaxDamage += addskilldamage;
				SkillRightMinDamage += addskilldamage;
				SkillLeftMaxDamage += addskilldamage;
				SkillLeftMinDamage += addskilldamage;
			}
			else if (lpMagic->m_Skill == 62 || g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(lpMagic->m_Skill) == 512) // dump 1405735BD..1405735D0: no 516
			{
				if (lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Type == ITEMGET(13, 4)) // Dark Horse (dump GetAttackDamage 140572E90: obj+4069)
				{
					// dump 140573656..1405736CE: strength and command with their added part (GetAddStat type 3)
					int addskilldamage = g_CharacterStatInfo.GetAddStat(lpObj, 0, 3) / 10 + g_CharacterStatInfo.GetAddStat(lpObj, 4, 3) / 5 + lpObj->pInventory[lpObj->m_btDarkHorsePos].m_PetItem_Level * 10; // #formula

					addskilldamage = addskilldamage * g_ConfigRead.calc.DarkHorseDamageMultiplier / 100.0f;

					SkillRightMaxDamage += addskilldamage;
					SkillRightMinDamage += addskilldamage;
					SkillLeftMaxDamage += addskilldamage;
					SkillLeftMinDamage += addskilldamage;
				}
			}

			else if (lpObj->Class == CLASS_DARKLORD && (lpMagic->m_Skill == 238 || lpMagic->m_Skill == 523 || lpMagic->m_Skill == 1098)) // dump 1405735E8
			{
				int iadddamage = g_CharacterStatInfo.GetAddStat(lpObj, 0, 3) / 30 + g_CharacterStatInfo.GetAddStat(lpObj, 3, 3) / 55; // #formula (GetAddStat type 3)

				SkillRightMaxDamage += iadddamage;
				SkillRightMinDamage += iadddamage;
				SkillLeftMaxDamage += iadddamage;
				SkillLeftMinDamage += iadddamage;
			}

			else if (lpObj->Class == CLASS_DARKLORD)
			{
				int iadddamage = g_CharacterStatInfo.GetAddStat(lpObj, 0, 3) / 25 + g_CharacterStatInfo.GetAddStat(lpObj, 3, 3) / 50; // #formula (dump 140573626, GetAddStat type 3)

				SkillRightMaxDamage += iadddamage;
				SkillRightMinDamage += iadddamage;
				SkillLeftMaxDamage += iadddamage;
				SkillLeftMinDamage += iadddamage;
			}

			// dump 140573728..14057378E: 80 % of the left hand for the Elf skills 235 / 411 / 431 / 1083
			if (lpObj->Class == CLASS_ELF && (lpMagic->m_Skill == 235 || lpMagic->m_Skill == 411 || lpMagic->m_Skill == 431 || lpMagic->m_Skill == 1083))
			{
				SkillLeftMaxDamage = SkillLeftMaxDamage * 80 / 100;
				SkillLeftMinDamage = SkillLeftMinDamage * 80 / 100;
			}

			// dump 140573793..14057383E: the combat power classes (1406A61C0) raise the skill damage by (CombatPower / 2 + 100) % of
			// the valid right hand weapon (CItem+0x28 m_CombatPower, +0xDC m_IsValidItem)
			if (gObjCalCharacter.IsCombatPowerClass(lpObj->Class) == true && lpRight->m_IsValidItem == true && lpRight->m_CombatPower != 0)
			{
				float fRate = (float)(lpRight->m_CombatPower / 2 + 100);

				SkillRightMaxDamage = (int)((float)SkillRightMaxDamage * fRate / 100.0f);
				SkillRightMinDamage = (int)((float)SkillRightMinDamage * fRate / 100.0f);
				SkillLeftMaxDamage = (int)((float)SkillLeftMaxDamage * fRate / 100.0f);
				SkillLeftMinDamage = (int)((float)SkillLeftMinDamage * fRate / 100.0f);
			}

			// dump 1405738EC..140573A91: pentagram imprint damage, the last skill damage of both hands
			{
				int iImprintDamage = this->GetPentagramImprintDamage(lpObj, lpMagic->m_Skill);

				SkillRightMaxDamage += iImprintDamage;
				SkillRightMinDamage += iImprintDamage;
				SkillLeftMaxDamage += iImprintDamage;
				SkillLeftMinDamage += iImprintDamage;
			}
		}

		// dump 14057385B..1405738E7 (with and without a skill, 140573845): Battle Mind (630, PlayerData+0xAC28) of the classes
		// 1 / 9 / 13 at distance <= 2, on the damage range of both hands before the rolls
		if (lpObj->Type == OBJ_USER && (lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_SLAYER || lpObj->Class == CLASS_ILLUSIONKNIGHT) &&
			lpObj->m_PlayerData->m_MPSkillOpt.fMpsBattleMind > 0.0f && gObjCalDistance(lpObj, lpTargetObj) <= 2)
		{
			float fBattleMind = lpObj->m_PlayerData->m_MPSkillOpt.fMpsBattleMind;

			SkillRightMaxDamage = (int)((float)SkillRightMaxDamage + fBattleMind);
			SkillRightMinDamage = (int)((float)SkillRightMinDamage + fBattleMind);
			SkillLeftMaxDamage = (int)((float)SkillLeftMaxDamage + fBattleMind);
			SkillLeftMinDamage = (int)((float)SkillLeftMinDamage + fBattleMind);
		}

		int nCritical = lpObj->m_CriticalDamage;
		int nExcellent = lpObj->m_ExcelentDamage;

		if (lpObj->Class == CLASS_RAGEFIGHTER)
		{
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate_Monk > 0.0)
			{
				nCritical = (nCritical + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate_Monk);
			}
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate_Monk > 0.0)
			{
				nExcellent = (nExcellent + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate_Monk);
			}
		}
		else
		{
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate > 0.0)
			{
				nCritical = (nCritical + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate);
			}
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate > 0.0)
			{
				nExcellent = (nExcellent + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate);
			}
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CRITICAL_DMG_INC_MAS) == true && lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate_Darklord > 0.0)
		{
			nExcellent += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate_Darklord;
		}

		if (lpTargetObj->Type == OBJ_USER)
		{
			nCritical -= lpTargetObj->m_PlayerData->m_Resistance_Critical;
			nExcellent -= lpTargetObj->m_PlayerData->m_Resistance_Excellent;
		}
		else if (lpTargetObj->Type == OBJ_MONSTER)
		{
			nCritical -= lpTargetObj->m_btCriticalDamageRes;
			nExcellent -= lpTargetObj->m_btExcellentDamageRes;
		}

		// dump 140573B2A..140573BCE: the rates are capped by CalcCharacter.ini [OptionLimit] MaxCriticalDamageRate /
		// MaxExcellentDamageRate (g_ConfigRead+0x2DD2 / +0x2DD0) after the target resistances
		if (nCritical > 0)
		{
			if (nCritical > g_ConfigRead.calc.MaxCriticalDamageRate)
			{
				nCritical = g_ConfigRead.calc.MaxCriticalDamageRate;
			}

			if ((rand() % 100) < nCritical)
			{
				cDamage = TRUE;
				effect = 3;
			}
		}

		if (nExcellent > 0)
		{
			if (nExcellent > g_ConfigRead.calc.MaxExcellentDamageRate)
			{
				nExcellent = g_ConfigRead.calc.MaxExcellentDamageRate;
			}

			if ((rand() % 100) < nExcellent)
			{
				cDamage = TRUE;
				effect = 2;
			}
		}

		// dump 140573BFA..140573D98: Muun attack power options (1 / 22 / 7 / 8 / 14) with the attacked object as the Muun target,
		// 65 % of each with a weapon in both hands
		int iMuunOptDamageMin = 0;
		int iMuunOptDamageMax = 0;

		g_CMuunSystem.AddMuunAttackDamage(lpObj, lpTargetObj, iMuunOptDamageMin, iMuunOptDamageMax, bTwoHandWeapon == TRUE);

		// dump 140573DDF: errtel set option 2 (max attack, PlayerData+42976) is not added by CalcCharacter, only the max damage of
		// both hands gets it here when > 0: the range (140573E57 / 140573EC3), the critical / excellent max (140573F34 / 140573F48)
		// and the base of the excellent 20 %
		int iErrtelMaxDamage = 0;

		if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_MAX_ATTACK] > 0)
		{
			iErrtelMaxDamage = lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_MAX_ATTACK];
		}

		// dump 140573DFD: only the damage range of both hands, after the rolls and the Muun options, the errtel max attack once per
		// hand (140573E30)
		if (lpMinMax != NULL && lpObj->Type == OBJ_USER)
		{
			lpMinMax[0] = lpObj->m_AttackDamageMinRight + SkillRightMinDamage + lpObj->m_AttackDamageMinLeft + SkillLeftMinDamage + 2 * iMuunOptDamageMin;
			lpMinMax[1] = lpObj->m_AttackDamageMaxRight + SkillRightMaxDamage + lpObj->m_AttackDamageMaxLeft + SkillLeftMaxDamage + 2 * iMuunOptDamageMax +
						  2 * iErrtelMaxDamage;
			return 1;
		}

		__try
		{
			sub = (lpObj->m_AttackDamageMaxRight + SkillRightMaxDamage + iMuunOptDamageMax + iErrtelMaxDamage) - (lpObj->m_AttackDamageMinRight + SkillRightMinDamage + iMuunOptDamageMin); // #formula
			lpObj->m_AttackDamageRight = (lpObj->m_AttackDamageMinRight + SkillRightMinDamage + iMuunOptDamageMin) + (rand() % (sub + 1));
		}
		__except (sub = 1, 1)
		{
		}

		__try
		{
			sub = (lpObj->m_AttackDamageMaxLeft + SkillLeftMaxDamage + iMuunOptDamageMax + iErrtelMaxDamage) - (lpObj->m_AttackDamageMinLeft + SkillLeftMinDamage + iMuunOptDamageMin); // #formula
			lpObj->m_AttackDamageLeft = (lpObj->m_AttackDamageMinLeft + SkillLeftMinDamage + iMuunOptDamageMin) + (rand() % (sub + 1));
		}
		__except (sub = 1, 1)
		{
		}

		if (cDamage)
		{
			lpObj->m_AttackDamageRight = lpObj->m_AttackDamageMaxRight + SkillRightMaxDamage + iMuunOptDamageMax + iErrtelMaxDamage;
			lpObj->m_AttackDamageLeft = lpObj->m_AttackDamageMaxLeft + SkillLeftMaxDamage + iMuunOptDamageMax + iErrtelMaxDamage;

			lpObj->m_AttackDamageRight += lpObj->m_PlayerData->SetOpAddCriticalDamage;
			lpObj->m_AttackDamageLeft += lpObj->m_PlayerData->SetOpAddCriticalDamage;

			lpObj->m_AttackDamageRight += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddCriticalDamage;
			lpObj->m_AttackDamageLeft += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddCriticalDamage;

			// dump 140573F22..140574059: S22 does not add the values of the buffs 5 / 148 / 149 here (9.5 code removed; their
			// effects 55 / 56 raise the rates in CalcCharacter)

			if (effect == 2)
			{
				lpObj->m_AttackDamageRight += (lpObj->m_AttackDamageMaxRight + SkillRightMaxDamage + iMuunOptDamageMax + iErrtelMaxDamage) * 20 / 100;
				lpObj->m_AttackDamageLeft += (lpObj->m_AttackDamageMaxLeft + SkillLeftMaxDamage + iMuunOptDamageMax + iErrtelMaxDamage) * 20 / 100;

				lpObj->m_AttackDamageRight += lpObj->m_PlayerData->SetOpAddExDamage;
				lpObj->m_AttackDamageLeft += lpObj->m_PlayerData->SetOpAddExDamage;
			}
		}
	}

	// Marksman (650) and Battle Mind (630) are added to the skill damage range above (dump 1405733C9 / 14057385B): PlayerData+0xAC30
	// and +0xAC28 have no other reader in the dump

	if (bTwoHandWeapon)
	{
		ad = (lpObj->m_AttackDamageRight + lpObj->m_AttackDamageLeft) - targetDefense;
		ad -= lpObj->m_PlayerData->SetOpAddCriticalDamage; // season4 add-on
	}

	// dump 140574255..1405742C6 (1406BD760: ItemKindB 8 / 9): S22 bows and crossbows are right hand weapons; the right hand damage
	// with the bow (detail type 7) or crossbow (8) strengthener. The 9.5 checks of the left hand bows (4,0..4,6 / 4,20..4,24)
	// and of the right hand crossbow index ranges are replaced
	else if (GetItemKindB(lpRight->m_Type) == ITEM_KIND_B_BOW || GetItemKindB(lpRight->m_Type) == ITEM_KIND_B_CROSSBOW)
	{
		ad = lpObj->m_AttackDamageRight - targetDefense;

		int iDetailType = lpRight->GetDetailItemType();

		if (iDetailType == ITEM_BOW)
		{
			ad = (INT64)((float)ad + lpObj->m_PlayerData->m_MPSkillOpt.iMpsBowAddDamage);
		}
		else if (iDetailType == ITEM_CROSSBOW)
		{
			ad = (INT64)((float)ad + lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsBowAddDamage);
		}
	}

	else if (lpRight->GetDetailItemType() == ITEM_TWOHAND_SWORD) // dump 1405742CB..14057432B
	{
		ad = lpObj->m_AttackDamageRight - targetDefense;

		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandSwordAddDamage > 0.0)
		{
			ad += lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandSwordAddDamage;
		}

		if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandSword2AddDamage > 0.0) // 871 (dump 140572E90)
		{
			ad += lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandSword2AddDamage;
		}
	}

	else if (lpRight->m_Type >= ITEMGET(0, 0) && lpRight->m_Type < ITEMGET(4, 0))
	{
		ad = lpObj->m_AttackDamageRight - targetDefense;
	}

	else if (lpRight->m_Type >= ITEMGET(5, 0) && lpRight->m_Type < ITEMGET(6, 0))
	{
		ad = lpObj->m_AttackDamageRight - targetDefense;
	}

	else
	{
		ad = lpObj->m_AttackDamageLeft - targetDefense;
	}

	// dump 14057436A..14057437E: the combat power classes add the attack damage of the combat power (obj+0xA6C, CalcCombatPower)
	if (gObjCalCharacter.IsCombatPowerClass(lpObj->Class) == true)
	{
		ad += lpObj->m_iCombatPowerAttackDamage;
	}

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->SetOpTwoHandSwordImproveDamage)
	{
		ad += ad * lpObj->m_PlayerData->SetOpTwoHandSwordImproveDamage / 100;
	}

	if (lpObj->m_SkillInfo.RemedyOfLoveEffect)
	{
		ad += 15;
	}

	if (lpObj->m_MonsterSkillElementInfo.m_iSkillElementAttackTime > 0)
	{
		ad += lpObj->m_MonsterSkillElementInfo.m_iSkillElementAttack;

		if (ad < 0)
		{
			ad = 0;
		}
	}

	// Native 1405743FD..140574427 sums effects 126, 14 and 2 as DWORD before sign extension.
	int iIllusionBladeDamage = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ILLUSION_BLADE_ATTACK);
	int BuffForce = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_MELEEDAMAGE);
	int BuffAtk = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_IMPROVE_DAMAGE);

	ad += iIllusionBladeDamage + BuffForce + BuffAtk;

	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_DAMAGE_INCREASE) == TRUE) // dump 140572E90: a target under buff 410 takes 5 % more
	{
		ad += ad * 5 / 100;
	}

	int iContractDamage = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_CONTRACT_DAMAGE); // dump 140572E90: effect 162, %

	if (iContractDamage > 0)
	{
		ad += ad * iContractDamage / 100;
	}

	// dump 14057445E..140574490: no Arca Wind Tower (buff 182) value in the S22 damage functions (9.5 code removed)

	// dump 140572E90: Weakness 76 / 162 / 304 subtract their value
	int iValue = 0;
	gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_CURSED_ATTACK_DOWN, &iValue, 0);
	ad -= iValue;

	iValue = 0;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_WEAKEN) == true)
	{
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_WEAKEN, &iValue, 0);
		ad -= iValue;
	}

	iValue = 0;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_WEAKNESS_MASTERY) == true)
	{
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_WEAKNESS_MASTERY, &iValue, 0);
		ad -= iValue;
	}

	iValue = 0;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ELITE_MONSTER_DAMAGE_DECREASE, &iValue, 0) == TRUE) // dump 140572E90: elite monster debuff
	{
		ad -= iValue;
	}

	float nAddAttackDamageLeft = 0.0;
	float nAddAttackDamageRight = 0.0;

	if (lpObj->Type == OBJ_USER)
	{
		// dump 140572E90: strengtheners of the weapon kinds (a left short sword / magic gun adds half)
		switch (lpLeft->GetDetailItemType())
		{
			case ITEM_ONEHAND_SWORD:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsSwordAddDamage > 0.0)
				{
					nAddAttackDamageLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsSwordAddDamage;
				}
				if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeAddDamage > 0.0)
				{
					nAddAttackDamageLeft += lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeAddDamage;
				}
				break;
			case ITEM_MACE:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsScultAddDamage > 0.0)
				{
					nAddAttackDamageLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsScultAddDamage;
				}
				break;
			case ITEM_SPEAR:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsSpearAddDamage > 0.0)
				{
					nAddAttackDamageLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsSpearAddDamage;
				}
				break;
			case ITEM_DARKLORD_SCEPTER:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCeptorDamage > 0.0)
				{
					nAddAttackDamageLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCeptorDamage;
				}
				break;
			case ITEM_RAGEFIGHTER_WEAPON:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkWeaponDamage > 0.0)
				{
					nAddAttackDamageLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkWeaponDamage;
				}
				break;
			case ITEM_SHORT_SWORD:
				if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordAddDamage > 0.0)
				{
					nAddAttackDamageLeft += lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordAddDamage * 0.5;
				}
				break;
			case ITEM_MAGIC_GUN:
				if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage > 0.0)
				{
					nAddAttackDamageLeft += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage * 0.5;
				}
				break;
		}

		switch (lpRight->GetDetailItemType())
		{
			case ITEM_ONEHAND_SWORD:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsSwordAddDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsSwordAddDamage;
				}
				if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeAddDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeAddDamage;
				}
				break;
			case ITEM_MACE:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsScultAddDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsScultAddDamage;
				}
				break;
			case ITEM_SPEAR:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsSpearAddDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsSpearAddDamage;
				}
				if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsLanceAddDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.fMpsLanceAddDamage;
				}
				break;
			case ITEM_DARKLORD_SCEPTER:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCeptorDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCeptorDamage;
				}
				break;
			case ITEM_RAGEFIGHTER_WEAPON:
				if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkWeaponDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkWeaponDamage;
				}
				break;
			case ITEM_SHORT_SWORD:
				if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordAddDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordAddDamage;
				}
				break;
			case ITEM_MAGIC_GUN:
				if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage;
				}
				break;
			case ITEM_HAMMER:
				if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsHammerAddDamage > 0.0)
				{
					nAddAttackDamageRight += lpObj->m_PlayerData->m_MPSkillOpt.fMpsHammerAddDamage;
				}
				break;
		}
	}

	if (bTwoHandWeapon)
	{
		ad += nAddAttackDamageRight * 0.5 + nAddAttackDamageLeft * 0.5;
	}
	else
	{
		ad += nAddAttackDamageRight + nAddAttackDamageLeft;
	}

	if (lpObj->Type == OBJ_USER)
	{
		if (lpObj->Class == CLASS_KNIGHT // dump 140572E90: weapon mastery classes
			|| lpObj->Class == CLASS_MAGUMSA || lpObj->Class == CLASS_DARKLORD || lpObj->Class == CLASS_RAGEFIGHTER || lpObj->Class == CLASS_GROWLANCER || lpObj->Class == CLASS_SLAYER || lpObj->Class == CLASS_ILLUSIONKNIGHT)
		{
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddPhysicDamage > 0.0)
			{
				ad += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddPhysicDamage;
			}
		}

		if (lpObj->Class == CLASS_ELF)
		{
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsElfAddPhysicDamage > 0.0)
			{
				ad += lpObj->m_PlayerData->m_MPSkillOpt.iMpsElfAddPhysicDamage;
			}
		}

		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddControlAttack > 0.0)
		{
			if (lpObj->pInventory[0].GetDetailItemType() == ITEM_DARKLORD_SCEPTER || lpObj->pInventory[1].GetDetailItemType() == ITEM_DARKLORD_SCEPTER)
			{
				int nAddAttack = (int)((float)g_CharacterStatInfo.GetAddStat(lpObj, 4, 3) / lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddControlAttack); // dump 1405748A0: command of GetAddStat
				ad += nAddAttack;
			}
		}

		// dump 1405748C9: 3rd wings (140699EE0 type 13) with the wing passive, ItemKindB 76 wings (type 22) with the 4th tree side
		// options (C4thSkillTree::Calc4thWingSideOption), for the physical classes
		if (lpObj->pInventory[7].IsItem() == TRUE && lpObj->pInventory[7].m_IsValidItem == true && GetItemKindA(lpObj->pInventory[7].m_Type) == ITEM_KIND_A_WING)
		{
			switch (lpObj->Class)
			{
				case CLASS_KNIGHT:
				case CLASS_ELF:
				case CLASS_MAGUMSA:
				case CLASS_DARKLORD:
				case CLASS_RAGEFIGHTER:
				case CLASS_GROWLANCER:
				case CLASS_SLAYER:
				case CLASS_ILLUSIONKNIGHT:
				case CLASS_CRUSADER:
					if (GetItemKindB(lpObj->pInventory[7].m_Type) == ITEM_KIND_B_WING_3RD)
					{
						ad += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamage;
					}
					else if (GetItemKindB(lpObj->pInventory[7].m_Type) == ITEM_KIND_B_WING_2_5)
					{
						ad += lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDamage;
					}
					break;
			}
		}
	}

	if (lpMagic != NULL) // dump 140572E90: 1020 + 1021 % of the 4th tree skills
	{
		ad = g_SkillTree4th.ApplySkillDamageRate(lpObj, lpMagic->m_Skill, ad);
	}

	// dump 140574A26: 4th tree side option 1141 (physical damage), with or without skill (only the physical damage function)
	ad = (INT64)((float)ad + g_SkillTree4th.GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_DAMAGE));

	// dump 140574A46: ability card mastery attack (PlayerData +0x14C24) once more on the rolled damage
	float fCardMasteryAttack = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_MASTERY_ATTACK);

	if (fCardMasteryAttack > 0.0f)
	{
		ad = (INT64)((float)ad + fCardMasteryAttack);
	}

	if (lpMagic != NULL && lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iExtOptSkillDamage != 0) // extended option 35 (dump GetAttackDamage 140574A79)
	{
		ad += ad * lpObj->m_PlayerData->m_iExtOptSkillDamage / 100;
	}

	if (ad < 0 && g_ConfigRead.calc.ReduceDefenseFromFullDamage == false) // dump 140574AA3
	{
		ad = 0;
	}

	return ad;
}

// S22 IGC.GameServer_R_dump.exe sub_140574B90: selected damage and return are signed QWORD.
// Native min/max, random ranges, defense and effect values retain DWORD arithmetic; only the selected hit is widened.
INT64 CObjAttack::GetAttackDamageSummoner(LPOBJ lpObj, LPOBJ lpTargetObj, int targetDefense, CMagicInf* lpMagic, int& effect)
{
	double fCurseDamageMin = 0;
	double fCurseDamageMax = 0;
	double fMagicDamageMin = 0;
	double fMagicDamageMax = 0;
	int damagemin;
	int damagemax;
	INT64 ad;
	int iIncreaseDamage = 0;

	ad = lpMagic->GetDamage();

	switch (lpMagic->m_Skill)
	{
		case 219:
		case 220:
		case 221:
		case 222:
		case 223:
		case 224:
		case 225:
		case 288:
		case 459:
		case 460:
		case 772: // dump 140574C0F..140574C7E: the master / 4th / 5th tree curse skills take the curse path too
		case 773:
		case 774:
		case 775:
		case 776:
		case 777:
		case 778:
		case 1155:
		case 2060:
		{
			damagemin = lpObj->m_CurseDamageMin + fCurseDamageMin + lpMagic->m_DamageMin;
			damagemax = lpObj->m_CurseDamageMax + fCurseDamageMax + lpMagic->m_DamageMax;

			if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
			{
				float fDamage = g_MasterLevelSkillTreeSystem.GetSkillAttackDamage(lpObj, lpMagic->m_Skill);
				damagemin += fDamage;
				damagemax += fDamage;
			}

			g_SkillTree4th.AddSkillAttackDamage(lpObj, lpMagic->m_Skill, damagemin, damagemax); // dump 140574B90

			if (g_AbilityCard.IsTreeSkill(lpMagic->m_Skill) == true) // dump 1405752BE: card damage of a 5th skill, before the book %
			{
				int iCardDamage = g_AbilityCard.GetSkillCardDamage(lpObj, lpMagic->m_Skill);

				damagemin += iCardDamage;
				damagemax += iCardDamage;
			}

			this->AddSkillStatDamage(lpObj, lpMagic->m_Skill, damagemin, damagemax); // dump 140575301..14057536B: SkillList stat damage

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMagicPower > 0.0)
			{
				damagemin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMagicPower;
				damagemax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMagicPower;
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMinMagicDamage > 0.0)
			{
				damagemin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMinMagicDamage;
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMaxMagicDamage > 0.0)
			{
				damagemax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMaxMagicDamage;
			}

			if (lpMagic->m_Skill == 777) // dump 1405753F6: the master value of the skill
			{
				float fValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(777), lpMagic->m_Level);

				damagemin = (int)((float)damagemin + fValue);
				damagemax = (int)((float)damagemax + fValue);
			}

			if (lpMagic->m_Skill == 778) // dump 140575466: brand value (depth 1) and the master value of the skill
			{
				float fBrand = g_SkillTree4th.GetBrandSkillValue(lpObj, 778, 1);

				damagemin = (int)((float)damagemin + fBrand);
				damagemax = (int)((float)damagemax + fBrand);

				float fValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(778), lpMagic->m_Level);

				damagemin = (int)((float)damagemin + fValue);
				damagemax = (int)((float)damagemax + fValue);
			}

			// dump 14057552D..1405755F9: Obsidian and Lugard's Protection before the book %
			{
				int nObsidianDamage = this->GetObsidianDamage(lpObj);
				int nLugardDamage = gObjUseSkill.GetLugardSkillDamage(lpObj);

				damagemin += nObsidianDamage + nLugardDamage;
				damagemax += nObsidianDamage + nLugardDamage;
			}

			// dump 1405755F9 adds m_fAbilityCardOption[ABILITY_CARD_OPT_MASTERY_CURSE] (PlayerData+0x14C2C) here again, after
			// CAbilityCard::CalcCharacter (140288120) already added it to m_CurseDamageMin / Max: not repeated (counted once)

			if (lpObj->pInventory[1].IsItem() && (lpObj->pInventory[1].m_Type >= ITEMGET(5, 0) && lpObj->pInventory[1].m_Type < ITEMGET(6, 0)) && lpObj->pInventory[1].m_IsValidItem)
			{
				int damage = lpObj->pInventory[1].m_CurseSpell / 2 + lpObj->pInventory[1].m_Level * 2; // #formula
				damage -= (WORD)(lpObj->pInventory[1].m_CurrentDurabilityState * damage);			   // #formula

				damagemin += damagemin * damage / 100; // #formula
				damagemax += damagemax * damage / 100; // #formula
			}

			g_SkillTree4th.ApplyCurseDamageRate(lpObj, lpMagic->m_Skill, damagemin, damagemax); // dump 140574B90: 1156

			iIncreaseDamage += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_CURSED_DAMAGE);
			break;
		}
		default:
		{
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMagicPower > 0.0)
			{
				fMagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMagicPower;
				fMagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMagicPower;
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMinMagicDamage > 0.0)
			{
				fMagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMinMagicDamage;
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMaxMagicDamage > 0.0)
			{
				fMagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMaxMagicDamage;
			}

			damagemin = (int)((float)(lpMagic->m_DamageMin + lpObj->m_MagicDamageMin) + fMagicDamageMin);
			damagemax = (int)((float)(lpMagic->m_DamageMax + lpObj->m_MagicDamageMax) + fMagicDamageMax);

			if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
			{
				float fDamage = g_MasterLevelSkillTreeSystem.GetSkillAttackDamage(lpObj, lpMagic->m_Skill);
				damagemin += fDamage;
				damagemax += fDamage;
			}

			g_SkillTree4th.AddSkillAttackDamage(lpObj, lpMagic->m_Skill, damagemin, damagemax); // dump 140574B90

			if (g_AbilityCard.IsTreeSkill(lpMagic->m_Skill) == true) // dump 140574E98: card damage of a 5th skill, before the staff %
			{
				int iCardDamage = g_AbilityCard.GetSkillCardDamage(lpObj, lpMagic->m_Skill);

				damagemin += iCardDamage;
				damagemax += iCardDamage;
			}

			this->AddSkillStatDamage(lpObj, lpMagic->m_Skill, damagemin, damagemax); // dump 140574ED7..140574F47: SkillList stat damage

			// dump 140574F49..14057501F: Obsidian and Lugard's Protection before the staff %
			{
				int nObsidianDamage = this->GetObsidianDamage(lpObj);
				int nLugardDamage = gObjUseSkill.GetLugardSkillDamage(lpObj);

				damagemin += nObsidianDamage + nLugardDamage;
				damagemax += nObsidianDamage + nLugardDamage;
			}

			// dump 14057501F: right hand staff of ItemKindB 12 (wizard) / 13 (summoner)
			if (lpObj->pInventory[0].IsItem() && (GetItemKindB(lpObj->pInventory[0].m_Type) == ITEM_KIND_B_STAFF_WIZARD || GetItemKindB(lpObj->pInventory[0].m_Type) == ITEM_KIND_B_STAFF_SUMMONER) &&
				lpObj->pInventory[0].m_IsValidItem)
			{
				int damage = lpObj->pInventory[0].m_Magic / 2 + lpObj->pInventory[0].m_Level * 2; // #formula
				damage -= (WORD)(lpObj->pInventory[0].m_CurrentDurabilityState * damage);		  // #formula

				damagemin += damagemin * damage / 100; // #formula
				damagemax += damagemax * damage / 100; // #formula
			}

			iIncreaseDamage += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_MAGICDAMAGE);
		}
		break;
	}

	damagemin += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
	damagemax += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];

	// dump 14057639E / 1405757DE: only a GM (Authority 0x20) with the ring 13,42 gets + 255; S22 no longer adds the
	// m_AddResistance of the skill element (9.5 code)
	if ((lpObj->Authority & 0x20) == 0x20 && (lpObj->pInventory[10].m_Type == ITEMGET(13, 42) || lpObj->pInventory[11].m_Type == ITEMGET(13, 42)))
	{
		damagemin += 255;
		damagemax += 255;
	}

	// dump 14057580E..14057581F: PlayerData+0x116 (Jewel of Harmony HJOpAddSkillAttack), +0x150 (m_wHarmonyRenewalEffect[8]) and
	// float +0x14C64 (m_fAbilityCardOption[41]); ours folds the last two into HJOpAddSkillAttack (HarmonyOptionRenewal) and
	// SetOpAddSkillAttack (CAbilityCard::CalcOption), same sum
	damagemin += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
	damagemax += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ARCA_FIRETOWER))
	{
		int nEffectValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ARCA_FIRETOWER, &nEffectValue, 0);

		damagemin += nEffectValue;
		damagemax += nEffectValue;
	}

	// Lugard's Protection (448 / 449) and Obsidian (217 / 220) are added in each path before the book / staff % (dump 14057552D /
	// 140574F49)

	// dump 1405758B8..1405759EE: Muun skill and attack damage options, the attacked object as the Muun target
	g_CMuunSystem.AddMuunSkillDamage(lpObj, lpTargetObj, damagemin, damagemax);
	g_CMuunSystem.AddMuunAttackDamage(lpObj, lpTargetObj, damagemin, damagemax, false);

	// Pain of Curse (660) at distance > 4 (dump 140574B90)
	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_MPSkillOpt.fMpsPainOfCurse > 0.0 && gObjCalDistance(lpObj, lpTargetObj) > 4)
	{
		damagemin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsPainOfCurse;
		damagemax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsPainOfCurse;
	}

	// dump 140575A05..140575B8A: pentagram imprint damage, the last addition before the damage roll
	{
		int iImprintDamage = this->GetPentagramImprintDamage(lpObj, lpMagic->m_Skill);

		damagemin += iImprintDamage;
		damagemax += iImprintDamage;
	}

	int subd = damagemax - damagemin;

	__try
	{
		ad = (damagemin + (rand() % (subd + 1))) - targetDefense;
	}

	__except (subd = 1, 1)
	{
	}

	int nCritical = lpObj->m_CriticalDamage;
	int nExcellent = lpObj->m_ExcelentDamage;

	if (lpObj->Type == OBJ_USER)
	{
		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate > 0.0)
		{
			nCritical += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate;
		}

		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate > 0.0)
		{
			nExcellent += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate;
		}

		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate_Darklord > 0.0)
		{
			nExcellent += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate_Darklord;
		}
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		nCritical -= lpTargetObj->m_PlayerData->m_Resistance_Critical;
		nExcellent -= lpTargetObj->m_PlayerData->m_Resistance_Excellent;
	}
	else if (lpTargetObj->Type == OBJ_MONSTER)
	{
		nCritical -= lpTargetObj->m_btCriticalDamageRes;
		nExcellent -= lpTargetObj->m_btExcellentDamageRes;
	}

	int cDamage = FALSE;

	// dump 140575CBE..140575D52: the rates capped by [OptionLimit] MaxCriticalDamageRate / MaxExcellentDamageRate
	if (nCritical > 0)
	{
		if (nCritical > g_ConfigRead.calc.MaxCriticalDamageRate)
		{
			nCritical = g_ConfigRead.calc.MaxCriticalDamageRate;
		}

		if ((rand() % 100) < nCritical)
		{
			effect = 3;
			cDamage = TRUE;
		}
	}

	if (nExcellent > 0)
	{
		if (nExcellent > g_ConfigRead.calc.MaxExcellentDamageRate)
		{
			nExcellent = g_ConfigRead.calc.MaxExcellentDamageRate;
		}

		if ((rand() % 100) < nExcellent)
		{
			effect = 2;
			cDamage = TRUE;
		}
	}

	// dump 140575D5F..140575DC8: no values of the buffs 5 / 148 / 149 (9.5 code removed)
	if (cDamage)
	{
		ad = damagemax - targetDefense;
		ad += lpObj->m_PlayerData->SetOpAddCriticalDamage;
		ad += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddCriticalDamage;

		if (effect == 2)
		{
			ad += damagemax * 20 / 100;
			ad += lpObj->m_PlayerData->SetOpAddExDamage;
		}
	}

	if (lpObj->m_SkillInfo.RemedyOfLoveEffect)
	{
		ad += 10;
	}

	// dump 140575E19..140575E2F: effect 2 with the earlier part; no Arca Wind Tower (buff 182, 9.5 code removed)
	iIncreaseDamage += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_IMPROVE_DAMAGE);

	ad += iIncreaseDamage;

	int iContractDamage = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_CONTRACT_DAMAGE); // dump 140574B90: effect 162, %

	if (iContractDamage > 0)
	{
		ad += ad * iContractDamage / 100;
	}

	int iEliteDecrease = 0;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ELITE_MONSTER_DAMAGE_DECREASE, &iEliteDecrease, 0) == TRUE) // dump 140574B90: elite monster debuff
	{
		ad -= iEliteDecrease;
	}

	ad = g_SkillTree4th.ApplySkillDamageRate(lpObj, lpMagic->m_Skill, ad); // dump 140574B90: 1020 + 1021 %

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iExtOptSkillDamage != 0) // extended option 35 (dump 140575F2A)
	{
		ad += ad * lpObj->m_PlayerData->m_iExtOptSkillDamage / 100;
	}

	return ad;
}

// lpMinMax (dump flag): only the wizardry range with the skill and the staff (the extra damage, 1405798F0)
// S22 IGC.GameServer_R_dump.exe sub_1405760D0: selected damage and return are signed QWORD.
// Native min/max, random ranges, defense and effect values retain DWORD arithmetic; only the selected hit is widened.
INT64 CObjAttack::GetAttackDamageWizard(LPOBJ lpObj, LPOBJ lpTargetObj, int targetDefense, CMagicInf* lpMagic, int& effect, int* lpMinMax)
{
	if (lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	int damagemin;
	int damagemax;
	INT64 ad;

	if (lpMagic->m_Skill == 40)
	{
		if (lpObj->m_PlayerData->SkillHellFire2Count >= 0)
		{
			int SkillHellFire2CountDamageTable[13] =
				{
					0, 20, 50, 99, 160,
					225, 325, 425, 550, 700,
					880, 1090, 1320};
			int CountDamage;

			if (lpObj->m_PlayerData->SkillHellFire2Count > 12)
			{
				CountDamage = 0;
			}
			else
			{
				CountDamage = SkillHellFire2CountDamageTable[lpObj->m_PlayerData->SkillHellFire2Count];
			}

			// dump 140576145..1405761EE: strength with its added part (CCharacterStatInfo::GetAddStat 1406A13C0, type 3) / 2
			ad = g_CharacterStatInfo.GetAddStat(lpObj, 0, 3) / 2 + CountDamage;

			damagemin = ad + lpObj->m_MagicDamageMin;
			damagemax = ad + lpObj->m_MagicDamageMax;

			damagemin += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
			damagemax += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];

			// dump 1405761F1..140576229: master damage of the skill; the dump does not add the card damage (14028F2D0) here
			if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
			{
				float fDamage = g_MasterLevelSkillTreeSystem.GetSkillAttackDamage(lpObj, lpMagic->m_Skill);

				damagemin = (int)((float)damagemin + fDamage);
				damagemax = (int)((float)damagemax + fDamage);
			}

			if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ARCA_FIRETOWER))
			{
				int nEffectValue = 0;
				gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ARCA_FIRETOWER, &nEffectValue, 0);

				damagemin += nEffectValue;
				damagemax += nEffectValue;
			}

			// Lugard's Protection field buffs 448 / 449 (dump 14058AD30)
			{
				int nLugardDamage = gObjUseSkill.GetLugardSkillDamage(lpObj);

				damagemin += nLugardDamage;
				damagemax += nLugardDamage;
			}

			{
				int nObsidianDamage = this->GetObsidianDamage(lpObj);

				damagemin += nObsidianDamage;
				damagemax += nObsidianDamage;
			}

			// dump 140576287..14057638E (skill 40): Muun skill and attack damage options, the attacked object as the Muun target
			g_CMuunSystem.AddMuunSkillDamage(lpObj, lpTargetObj, damagemin, damagemax);
			g_CMuunSystem.AddMuunAttackDamage(lpObj, lpTargetObj, damagemin, damagemax, false);

			// dump 14057639E / 1405757DE: only a GM (Authority 0x20) with the ring 13,42 gets + 255; S22 no longer adds the
			// m_AddResistance of the skill element (9.5 code)
			if ((lpObj->Authority & 0x20) == 0x20 && (lpObj->pInventory[10].m_Type == ITEMGET(13, 42) || lpObj->pInventory[11].m_Type == ITEMGET(13, 42)))
			{
				damagemin += 255;
				damagemax += 255;
			}

			damagemin += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
			damagemax += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
		}
	}

	else if (lpMagic->m_Skill == 392)
	{
		if (lpObj->m_PlayerData->SkillStrengthenHellFire2Count >= 0)
		{
			int SkillHellFire2CountDamageTable[13] =
				{
					0, 20, 50, 99, 160,
					225, 325, 425, 550, 700,
					880, 1090, 1320};

			int CountDamage;

			if (lpObj->m_PlayerData->SkillStrengthenHellFire2Count > 12)
			{
				CountDamage = 0;
			}
			else
			{
				CountDamage = SkillHellFire2CountDamageTable[lpObj->m_PlayerData->SkillStrengthenHellFire2Count];
			}

			// dump 14057644B..140576485: strength with its added part (GetAddStat type 3) / 2
			ad = g_CharacterStatInfo.GetAddStat(lpObj, 0, 3) / 2 + CountDamage;

			damagemin = ad + lpObj->m_MagicDamageMin;
			damagemax = ad + lpObj->m_MagicDamageMax;

			damagemin += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
			damagemax += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];

			// dump 140576488..1405764C2: master damage of 392 (a master skill); no card damage on this path
			if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
			{
				float fDamage = g_MasterLevelSkillTreeSystem.GetSkillAttackDamage(lpObj, lpMagic->m_Skill);

				damagemin = (int)((float)damagemin + fDamage);
				damagemax = (int)((float)damagemax + fDamage);
			}

			// dump 14057639E / 1405757DE: only a GM (Authority 0x20) with the ring 13,42 gets + 255; S22 no longer adds the
			// m_AddResistance of the skill element (9.5 code)
			if ((lpObj->Authority & 0x20) == 0x20 && (lpObj->pInventory[10].m_Type == ITEMGET(13, 42) || lpObj->pInventory[11].m_Type == ITEMGET(13, 42)))
			{
				damagemin += 255;
				damagemax += 255;
			}

			if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ARCA_FIRETOWER))
			{
				int nEffectValue = 0;
				gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ARCA_FIRETOWER, &nEffectValue, 0);

				damagemin += nEffectValue;
				damagemax += nEffectValue;
			}

			// Lugard's Protection field buffs 448 / 449 (dump 14058AD30)
			{
				int nLugardDamage = gObjUseSkill.GetLugardSkillDamage(lpObj);

				damagemin += nLugardDamage;
				damagemax += nLugardDamage;
			}

			{
				int nObsidianDamage = this->GetObsidianDamage(lpObj);

				damagemin += nObsidianDamage;
				damagemax += nObsidianDamage;
			}

			// dump 140576553..14057665A (skill 392): Muun skill and attack damage options, the attacked object as the Muun target
			g_CMuunSystem.AddMuunSkillDamage(lpObj, lpTargetObj, damagemin, damagemax);
			g_CMuunSystem.AddMuunAttackDamage(lpObj, lpTargetObj, damagemin, damagemax, false);

			damagemin += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
			damagemax += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
		}
	}

	else
	{
		ad = lpMagic->GetDamage();

		damagemin = lpMagic->m_DamageMin + lpObj->m_MagicDamageMin;
		damagemax = lpMagic->m_DamageMax + lpObj->m_MagicDamageMax;

		if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
		{
			float fDamage = g_MasterLevelSkillTreeSystem.GetSkillAttackDamage(lpObj, lpMagic->m_Skill);
			damagemin += fDamage;
			damagemax += fDamage;
		}

		g_SkillTree4th.AddSkillAttackDamage(lpObj, lpMagic->m_Skill, damagemin, damagemax); // dump 1405760D0

		// dump 1405768A4..14057690C: Plasma Ball Mastery (751) adds its master value (SkillGet 751, skill level) to min and max
		if (lpMagic->m_Skill == 751)
		{
			float fValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);

			damagemin = (int)(fValue + (float)damagemin);
			damagemax = (int)(fValue + (float)damagemax);
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ARCA_FIRETOWER))
		{
			int nEffectValue = 0;
			gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ARCA_FIRETOWER, &nEffectValue, 0);

			damagemin += nEffectValue;
			damagemax += nEffectValue;
		}

		// Lugard's Protection field buffs 448 / 449 (dump 14058AD30)
		{
			int nLugardDamage = gObjUseSkill.GetLugardSkillDamage(lpObj);

			damagemin += nLugardDamage;
			damagemax += nLugardDamage;
		}

		{
			int nObsidianDamage = this->GetObsidianDamage(lpObj);

			damagemin += nObsidianDamage;
			damagemax += nObsidianDamage;
		}

		// dump 14057696E..140576A7A: Muun skill and attack damage options, the attacked object as the Muun target
		g_CMuunSystem.AddMuunSkillDamage(lpObj, lpTargetObj, damagemin, damagemax);
		g_CMuunSystem.AddMuunAttackDamage(lpObj, lpTargetObj, damagemin, damagemax, false);

		damagemin += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
		damagemax += lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
		if (lpMagic != NULL) // dump 14028F2D0
		{
			damagemin += g_AbilityCard.GetSkillCardDamage(lpObj, lpMagic->m_Skill);
			damagemax += g_AbilityCard.GetSkillCardDamage(lpObj, lpMagic->m_Skill);
		}

		// dump 14057639E / 1405757DE: only a GM (Authority 0x20) with the ring 13,42 gets + 255; S22 no longer adds the
		// m_AddResistance of the skill element (9.5 code)
		if ((lpObj->Authority & 0x20) == 0x20 && (lpObj->pInventory[10].m_Type == ITEMGET(13, 42) || lpObj->pInventory[11].m_Type == ITEMGET(13, 42)))
		{
			damagemin += 255;
			damagemax += 255;
		}

		// dump 140576ADC..140576B16 (common to the three paths): PlayerData+0x116 (HJOpAddSkillAttack), +0x150
		// (m_wHarmonyRenewalEffect[8]) and float +0x14C64 (m_fAbilityCardOption[41]), the last two folded into HJOpAddSkillAttack
		// and SetOpAddSkillAttack
		damagemin += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
		damagemax += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack;
	}

	// dump 140576B1E..140576CD3: pentagram imprint damage, the skills 40 / 392 join here too (1405763F8 / 14057666E -> 140576AFD)
	{
		int iImprintDamage = this->GetPentagramImprintDamage(lpObj, lpMagic->m_Skill);

		damagemin += iImprintDamage;
		damagemax += iImprintDamage;
	}

	this->AddSkillStatDamage(lpObj, lpMagic->m_Skill, damagemin, damagemax); // dump 140576CE1..140576D4C: SkillList stat damage

	// Grand Magic PowUp (641) at distance >= 4 (dump 140576D55: before the weapon magic %)
	if ((lpObj->Class == CLASS_WIZARD || lpObj->Class == CLASS_LIGHTWIZARD) && lpObj->m_PlayerData->m_MPSkillOpt.fMpsGrandMagicPowUp > 0.0 && gObjCalDistance(lpObj, lpTargetObj) >= 4)
	{
		damagemin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsGrandMagicPowUp;
		damagemax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsGrandMagicPowUp;
	}

	// dump 140576EA8..1405772B0: magic % of the equipped magic weapons (ItemKindB)
	{
		int iWeaponRate = this->GetWizardWeaponMagicRate(lpObj);

		damagemin += damagemin * iWeaponRate / 100; // #formula
		damagemax += damagemax * iWeaponRate / 100; // #formula
	}

	if (lpMinMax != NULL)
	{
		lpMinMax[0] = damagemin;
		lpMinMax[1] = damagemax;
		return 1;
	}

	int subd = damagemax - damagemin;

	__try
	{
		ad = (damagemin + (rand() % (subd + 1))) - targetDefense;
	}

	__except (subd = 1, 1)
	{
	}

	int nCritical = lpObj->m_CriticalDamage;
	int nExcellent = lpObj->m_ExcelentDamage;

	if (lpObj->Type == OBJ_USER)
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MAGIC_POWER_INC_MAS) == true)
		{
			nCritical += lpObj->m_PlayerData->m_MPSkillOpt.iMpsCriticalRateInc;
		}

		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate > 0.0)
		{
			nCritical += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate;
		}

		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate > 0.0)
		{
			nExcellent += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate;
		}
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		nCritical -= lpTargetObj->m_PlayerData->m_Resistance_Critical;
		nExcellent -= lpTargetObj->m_PlayerData->m_Resistance_Excellent;
	}
	else if (lpTargetObj->Type == OBJ_MONSTER)
	{
		nCritical -= lpTargetObj->m_btCriticalDamageRes;
		nExcellent -= lpTargetObj->m_btExcellentDamageRes;
	}

	int cDamage = FALSE;

	// dump 140577426..1405774BB: the rates capped by [OptionLimit] MaxCriticalDamageRate / MaxExcellentDamageRate
	if (nCritical > 0)
	{
		if (nCritical > g_ConfigRead.calc.MaxCriticalDamageRate)
		{
			nCritical = g_ConfigRead.calc.MaxCriticalDamageRate;
		}

		if ((rand() % 100) < nCritical)
		{
			effect = 3;
			cDamage = TRUE;
		}
	}

	if (nExcellent > 0)
	{
		if (nExcellent > g_ConfigRead.calc.MaxExcellentDamageRate)
		{
			nExcellent = g_ConfigRead.calc.MaxExcellentDamageRate;
		}

		if ((rand() % 100) < nExcellent)
		{
			effect = 2;
			cDamage = TRUE;
		}
	}

	// dump 1405774C9..140577533: no values of the buffs 5 / 148 / 149 (9.5 code removed)
	if (cDamage)
	{
		ad = damagemax - targetDefense;
		ad += lpObj->m_PlayerData->SetOpAddCriticalDamage;
		ad += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddCriticalDamage;

		if (effect == 2)
		{
			ad += damagemax * 20 / 100;
			ad += lpObj->m_PlayerData->SetOpAddExDamage;
		}
	}

	// dump 140577536..140577594: effects 15 (magic damage) + 2, then effect 162 %; no Arca Wind Tower (buff 182, 9.5 code removed)
	// Native 14057753B..140577558 sums effects 15 and 2 as DWORD before sign extension.
	int BuffForce = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_MAGICDAMAGE);
	int BuffAtk = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_IMPROVE_DAMAGE);

	ad += BuffForce + BuffAtk;

	int iContractDamage = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_CONTRACT_DAMAGE);

	if (iContractDamage > 0)
	{
		ad += ad * iContractDamage / 100;
	}

	if (lpObj->m_SkillInfo.RemedyOfLoveEffect)
	{
		ad += 10;
	}

	int iEliteDecrease = 0;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ELITE_MONSTER_DAMAGE_DECREASE, &iEliteDecrease, 0) == TRUE) // dump 1405760D0: elite monster debuff
	{
		ad -= iEliteDecrease;
	}

	ad = g_SkillTree4th.ApplySkillDamageRate(lpObj, lpMagic->m_Skill, ad); // dump 1405760D0: 1020 + 1021 %

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iExtOptSkillDamage != 0) // extended option 35 (dump 140577677)
	{
		ad += ad * lpObj->m_PlayerData->m_iExtOptSkillDamage / 100;
	}

	return ad;
}

// S22 IGC.GameServer_R_dump.exe sub_1405760D0 (140576EA8..1405772B0, inline): % of the wizardry damage given by the weapons,
// each weapon m_Magic / 2 + m_Level * 2 less (WORD)(value * m_CurrentDurabilityState), only for a valid item:
// - Gun Crusher: magic guns (KindB 84) in both hands add both, else the one valid magic gun
// - two wizard staffs (KindB 12): 65 % of both; staffs 12 / magic staffs 124 in both hands: both, the KindB 12 one at 65 %
// - else the right hand weapon of KindB 2 / 12 / 13 / 78 / 90 / 115 / 124 (+ 20 with buff 384 and the item 5,11) plus the left
//   hand KindB 89 / 114 or KindA 55 / 56 (1406BE080) item
int CObjAttack::GetWizardWeaponMagicRate(LPOBJ lpObj)
{
	CItem * lpRight = &lpObj->pInventory[0];
	CItem * lpLeft = &lpObj->pInventory[1];
	int iKindRight = GetItemKindB(lpRight->m_Type);
	int iKindLeft = GetItemKindB(lpLeft->m_Type);
	int iRight = lpRight->m_Magic / 2 + lpRight->m_Level * 2;
	int iLeft = lpLeft->m_Magic / 2 + lpLeft->m_Level * 2;
	bool bRightValid = (lpRight->m_IsValidItem == true);
	bool bLeftValid = (lpLeft->m_IsValidItem == true);

	if (lpObj->Class == CLASS_GUNCRUSHER)	// dump 140576ECA
	{
		if (iKindRight == ITEM_KIND_B_MAGIC_GUN && iKindLeft == ITEM_KIND_B_MAGIC_GUN && bRightValid == true && bLeftValid == true)
		{
			iLeft -= (WORD)(int)(iLeft * lpLeft->m_CurrentDurabilityState);
			iLeft -= (WORD)(int)(iRight * lpRight->m_CurrentDurabilityState);

			return iRight + iLeft;
		}

		if (iKindRight == ITEM_KIND_B_MAGIC_GUN && bRightValid == true)
		{
			return iRight - (WORD)(int)(iRight * lpRight->m_CurrentDurabilityState);
		}

		if (iKindLeft == ITEM_KIND_B_MAGIC_GUN && bLeftValid == true)
		{
			return iLeft - (WORD)(int)(iLeft * lpLeft->m_CurrentDurabilityState);
		}

		return 0;
	}

	if (iKindRight == ITEM_KIND_B_STAFF_WIZARD && iKindLeft == ITEM_KIND_B_STAFF_WIZARD && bRightValid == true && bLeftValid == true)	// dump 140577020
	{
		iLeft -= (WORD)(int)(iLeft * lpLeft->m_CurrentDurabilityState);
		iLeft -= (WORD)(int)(iRight * lpRight->m_CurrentDurabilityState);

		return (iLeft + iRight) * 65 / 100;
	}

	if ((iKindRight == ITEM_KIND_B_STAFF_WIZARD || iKindRight == ITEM_KIND_B_MAGIC_STAFF) && (iKindLeft == ITEM_KIND_B_STAFF_WIZARD || iKindLeft == ITEM_KIND_B_MAGIC_STAFF) &&
		bRightValid == true && bLeftValid == true)	// dump 1405770D7
	{
		if (iKindRight == ITEM_KIND_B_STAFF_WIZARD)
		{
			iRight = iRight * 65 / 100;
		}

		if (iKindLeft == ITEM_KIND_B_STAFF_WIZARD)
		{
			iLeft = iLeft * 65 / 100;
		}

		iLeft -= (WORD)(int)(iLeft * lpLeft->m_CurrentDurabilityState);
		iLeft -= (WORD)(int)(iRight * lpRight->m_CurrentDurabilityState);

		return iLeft + iRight;
	}

	int iRate = 0;	// dump 1405771A7

	if ((iKindRight == ITEM_KIND_B_STAFF_WIZARD || iKindRight == ITEM_KIND_B_STAFF_SUMMONER || iKindRight == ITEM_KIND_B_SWORD_MAGUMSA || iKindRight == ITEM_KIND_B_RUNE_MACE ||
		iKindRight == ITEM_KIND_B_ORB || iKindRight == ITEM_KIND_B_WAND || iKindRight == ITEM_KIND_B_MAGIC_STAFF) && bRightValid == true)
	{
		iRate = iRight;

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EXCLUSIVE_EQUIPMENT_ADDITIONAL_EFFECT_WEAPON) == true && lpRight->m_Type == ITEMGET(5, 11))	// dump 1405771E9
		{
			iRate += 20;
		}

		iRate -= (WORD)(int)(iRate * lpRight->m_CurrentDurabilityState);
	}

	int iKindALeft = GetItemKindA(lpLeft->m_Type);

	if ((iKindLeft == ITEM_KIND_B_MAGIC_BOOK || iKindLeft == ITEM_KIND_B_ELIXIR_WEAPON || iKindALeft == ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD ||
		iKindALeft == ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD) && bLeftValid == true)	// dump 140577226
	{
		iRate += iLeft - (WORD)(int)(iLeft * lpLeft->m_CurrentDurabilityState);
	}

	return iRate;
}

BOOL gObjDenorantSprite(LPOBJ lpObj)
{
	if ( lpObj->Type != OBJ_USER )
	{
		return FALSE;
	}

	if ( lpObj->m_btInvenPetPos == 0 || lpObj->m_wInvenPet == (WORD)-1 )
	{
		return FALSE;
	}

	CItem * Denorant = & lpObj->pInventory[lpObj->m_btInvenPetPos];

	if ( Denorant->m_Type == ITEMGET(13,3) )
	{
		if ( Denorant->m_Durability > 0.0f )
		{
			return TRUE;
		}
	}

	return FALSE;
}



BOOL gObjDarkHorse(LPOBJ lpObj)
{
	if ( lpObj->Type != OBJ_USER )
	{
		return FALSE;
	}

	if ( lpObj->m_btDarkHorsePos == 0 || lpObj->m_wInvenPet == (WORD)-1 )	// dump 1405777C7: the Dark Horse slot (obj+0xFE5)
	{
		return FALSE;
	}

	CItem * Denorant = & lpObj->pInventory[lpObj->m_btDarkHorsePos];

	if ( Denorant->m_Type == ITEMGET(13,4) )
	{
		if ( Denorant->m_Durability > 0.0f )
		{
			return TRUE;
		}
	}

	return FALSE;
}


BOOL gObjFenrir(LPOBJ lpObj)
{
	if ( lpObj->Type != OBJ_USER )
	{
		return FALSE;
	}

	if ( lpObj->m_btInvenPetPos == 0 || lpObj->m_wInvenPet == (WORD)-1 )
	{
		return FALSE;
	}

	CItem * lpFenrir = & lpObj->pInventory[lpObj->m_btInvenPetPos];

	if ( lpFenrir->m_Type == ITEMGET(13,37) )	// Fenrir
	{
		if ( lpFenrir->m_Durability > 0.0f )
		{
			return TRUE;
		}
	}

	return FALSE;
}

// the cuts the dump applies after the Arca Battle DamageReduction on the combo, extra hit, Dark Spirit and Muun: LastManStanding.xml
// DamageReduction between two players of a room (1404FC570 / 1404FC890), MapAttribute.xml PvPDamage / PvMDamage of the attacking player's
// map (140508600 / 1405085B0) and IllusionTemple_League.xml DamageReduction between two guild players on the ITL maps (dword_140D878A4)
// S22 IGC.GameServer_R_dump.exe sub_1405724B0 inline140572BEA..140572CA2 and sub_140395E40 inline140396BD7..140396D0C.
// Keep the native int32 contract for Dark Spirit, Muun and Extra Ability; do not promote their intermediates.
int CObjAttack::GetRateDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int iDamage, bool bITL)
{
	if (g_LastManStanding.IsBattle(lpObj, lpTargetObj) == true)
	{
		iDamage = iDamage * g_LastManStanding.GetDamageReduction(lpObj->m_Index) / 100;
	}

	if (lpObj->Type == OBJ_USER)
	{
		iDamage = iDamage * (lpTargetObj->Type == OBJ_USER ? g_MapAttr.GetPvPDamage(lpObj->MapNumber) : g_MapAttr.GetPvMDamage(lpObj->MapNumber)) / 100;
	}

	if (bITL == true && ITL_MAP_RANGE(lpObj->MapNumber) && ITL_MAP_RANGE(lpTargetObj->MapNumber) && lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER &&
		lpObj->m_PlayerData->lpGuild != NULL && lpTargetObj->m_PlayerData->lpGuild != NULL)
	{
		iDamage = iDamage * g_IllusionTempleLeagueEvent.GetDamageReduction() / 100;
	}

	return iDamage;
}

// S22 IGC.GameServer_R_dump.exe sub_140561A80, inline 14056D93C..14056DAA2.
// Local extraction: preserve signed 64-bit damage through LMS, map and optional ITL percentages.
INT64 CObjAttack::GetRateDamage(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 iDamage, bool bITL)
{
	if (g_LastManStanding.IsBattle(lpObj, lpTargetObj) == true)
	{
		iDamage = iDamage * g_LastManStanding.GetDamageReduction(lpObj->m_Index) / 100;
	}

	if (lpObj->Type == OBJ_USER)
	{
		iDamage = iDamage * (lpTargetObj->Type == OBJ_USER ? g_MapAttr.GetPvPDamage(lpObj->MapNumber) : g_MapAttr.GetPvMDamage(lpObj->MapNumber)) / 100;
	}

	if (bITL == true && ITL_MAP_RANGE(lpObj->MapNumber) && ITL_MAP_RANGE(lpTargetObj->MapNumber) && lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER &&
		lpObj->m_PlayerData->lpGuild != NULL && lpTargetObj->m_PlayerData->lpGuild != NULL)
	{
		iDamage = iDamage * g_IllusionTempleLeagueEvent.GetDamageReduction() / 100;
	}

	return iDamage;
}

// S22 IGC.GameServer_R_dump.exe sub_1405779B0: signed 64-bit hit/life/SD shares and return.
// OBJECT shield remains int32; the computed SD share is bounded by its current positive shield.
INT64 CObjAttack::GetShieldDamage(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 iAttackDamage)
{
	// CalcCharacter.ini [ShieldGage] ShieldSystem (dump 1405779CF), players only and a target with SD left
	if (g_ShieldSystemOn == FALSE || iAttackDamage <= 0 || lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER || lpTargetObj->iShield <= 0)
	{
		return 0;
	}

	// SD part of the damage: [ShieldGage] DamageDevideToSD of the attacker class, the SD decrease of the attacker and the SD rate
	// of the target, both from the Jewel of Harmony and from HarmonyOptionRenewal.xml (S22 has no ignore SD roll here)
	int iDecreaseSD = lpObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SD_DECREASE];
	int iIncreaseSD = lpTargetObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SD_RATIO];
	int iDamageDevideToSDRate = iIncreaseSD + g_ConfigRead.calc.GetDamageDevideToSD(lpObj->Class) -
		lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpDecreaseSDRate + lpTargetObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSDRate - iDecreaseSD;

	if ( iDamageDevideToSDRate < 0 )
	{
		iDamageDevideToSDRate = 0;
	}

	if ( iDamageDevideToSDRate > 100 )
	{
		iDamageDevideToSDRate = 100;
	}

	if ( iDecreaseSD != 0 || iIncreaseSD != 0 )
	{
		g_Log.Add("[JewelOfHarmony][PvP System] Attacker:[%s][%s]-SD Decrease[%d] Defender:[%s][%s] SD Increase Option[%d] - SD Rate[%d]",
			lpObj->AccountID, lpObj->Name, iDecreaseSD, lpTargetObj->AccountID, lpTargetObj->Name, iIncreaseSD, iDamageDevideToSDRate);
	}

	INT64 iReduceShield = iAttackDamage * iDamageDevideToSDRate / 100;
	INT64 iReduceLife = iAttackDamage - iReduceShield;
	bool bReduceShieldGage = false;

	if ((lpTargetObj->iShield - iReduceShield) < 0)
	{
		iReduceLife += iReduceShield - lpTargetObj->iShield;
		iReduceShield = lpTargetObj->iShield;

		if ( lpTargetObj->iShield > 0 )
		{
			bReduceShieldGage = true;
		}
	}

	// Native 140577BDC truncates the double threshold to DWORD, then sign-extends for the INT64 comparison.
	int iReduceLifeForEffect = (int)((lpTargetObj->MaxLife + lpTargetObj->AddLife) * 20.0 / 100.0);

	// Plugins\LuaAPI onShieldEffectSend (dump 140398210): 1 = send the effect without the threshold
	bool bLuaEffect = LuaPlugin_OnShieldEffectSend(lpObj->m_Index, lpTargetObj->m_Index, iAttackDamage, iReduceLife, iReduceShield, bReduceShieldGage) == 1;

	if ( bLuaEffect == true || (bReduceShieldGage == true && iReduceLife > iReduceLifeForEffect) )
	{
		if ( !CC_MAP_RANGE(lpTargetObj->MapNumber) && lpTargetObj->MapNumber != MAP_INDEX_CHAOSCASTLE_SURVIVAL )
		{
			GSProtocol.GCSendEffectInfo(lpTargetObj->m_Index, 17);
		}
	}

	return iReduceShield;
}

// element 1..5 that the element beats (fire > darkness > wind > earth > water > fire), dump 140577C30 / 1405716E0
static int GetBeatenElement(int iElement)
{
	static const int s_Beaten[6] = { 0, EL_DARKNESS, EL_FIRE, EL_WATER, EL_EARTH, EL_WIND };
	return (iElement >= EL_FIRE && iElement <= EL_DARKNESS) ? s_Beaten[iElement] : 0;
}

// S22 - dump 140577C30: elemental damage of a hit. The elemental attack / defense / rates come from CalcCharacter (1405891D0,
// PvP values when both are players), the element relation and the defense relation from CalcCharacter.ini [Elemental];
// *DamageType1 = element of the attacker, *DamageType2 = 6 excellent / 7 critical elemental damage
// S22 IGC.GameServer_R_dump.exe sub_140577C30: main-hit input and elemental result are signed QWORD.
// Element identifiers, defense values, random ranges and chance flags retain their native DWORD/byte widths.
INT64 CObjAttack::GetElementalDamage(LPOBJ lpObj, LPOBJ lpTargetObj, char* DamageType1, char* DamageType2, INT64 iAttackDamage, int iTargetDefense)
{
	int iAtkElement = lpObj->m_iPentagramMainAttribute;
	int iDefElement = lpTargetObj->m_iPentagramMainAttribute;
	bool bPvP = lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER;
	bool bExcellent = false;
	bool bCritical = false;

	*DamageType1 = (iAtkElement >= EL_FIRE && iAtkElement <= EL_DARKNESS) ? iAtkElement : 0;
	*DamageType2 = 0;

	if (lpObj->Type == OBJ_USER)
	{
		if (rand() % 10000 < lpObj->m_iPentagramExcellentRate)
		{
			bExcellent = true;
		}
		else
		{
			bCritical = rand() % 10000 < lpObj->m_iPentagramCriticalRate;
		}
	}

	int iMax = bPvP ? lpObj->m_iPentagramAttackMaxPvP : lpObj->m_iPentagramAttackMax;
	int iBase = bCritical ? iMax : (bPvP ? lpObj->m_iPentagramAttackMinPvP : lpObj->m_iPentagramAttackMin);
	INT64 iDamage = 0;

	if (lpObj->m_iPentagramDamageOrigin == 1)
	{
		int iSub = (iBase > iMax) ? iBase - iMax : iMax - iBase;
		iDamage = iBase + rand() % (iSub + 1);
	}
	else if (lpObj->m_iPentagramDamageMax == 1)
	{
		iDamage = iMax;
	}
	else if (lpObj->m_iPentagramDamageMin == 1)
	{
		iDamage = iBase;
	}

	if (lpObj->Type == OBJ_USER) // DMG Added to Elemental DMG +1% (options 27 / 43 / 69)
	{
		INT64 iAdd = 0;
		static const int s_Option[3] = {27, 43, 69};

		for (int i = 0; i < 3; i++)
		{
			if (g_PentagramSystem.IsOptionActive(lpObj, s_Option[i]) == true)
			{
				iAdd = (INT64)((double)iAdd + iAttackDamage * 0.01);
			}
		}

		iDamage += iAdd;
	}

	static const int s_Tower[6] = {0, BUFFTYPE_ARCA_FIRETOWER, BUFFTYPE_ARCA_WATERTOWER, BUFFTYPE_ARCA_EARTHTOWER, BUFFTYPE_ARCA_WINDTOWER, BUFFTYPE_ARCA_DARKNESSTOWER};

	if (iDamage > 0 && lpObj->Type == OBJ_USER && iAtkElement >= EL_FIRE && iAtkElement <= EL_DARKNESS && gObjCheckUsedBuffEffect(lpObj, s_Tower[iAtkElement]) == TRUE)
	{
		iDamage += iDamage * 5 / 100;
	}

	// Anger rank 4 (option 1 against players, 2 against monsters) and rank 5, percent; flat in CalcElemental with
	// CalcCharacter.ini [Custom] ErrtelRank45OptionDecimal (dump 140577EFC)
	if (lpObj->Type == OBJ_USER && g_ConfigRead.calc.ErrtelRank45OptionDecimal == false)
	{
		if ((lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_ANGER][3].iOptionNum == 1 && lpTargetObj->Type == OBJ_USER) || (lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_ANGER][3].iOptionNum == 2 && lpTargetObj->Type == OBJ_MONSTER))
		{
			if (lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_ANGER][3].iValue > 0)
			{
				iDamage += iDamage * lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_ANGER][3].iValue / 100;
			}
		}

		if (lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_ANGER][4].iValue > 0)
		{
			iDamage += iDamage * lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_ANGER][4].iValue / 100;
		}
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_WIDENED_I) == TRUE) // Berserker I (skill 722)
	{
		iDamage = (INT64)(iDamage * 1.5);
	}

	// elemental defense of the target
	int iDefense = bPvP ? lpTargetObj->m_iPentagramDefensePvP : lpTargetObj->m_iPentagramDefense;

	if (lpTargetObj->Type == OBJ_USER) // DEF Added to Elemental DEF +5% (options 26 / 42 / 68)
	{
		int iAdd = 0;
		static const int s_Option[3] = {26, 42, 68};

		for (int i = 0; i < 3; i++)
		{
			if (g_PentagramSystem.IsOptionActive(lpTargetObj, s_Option[i]) == true)
			{
				iAdd = (int)((double)(2 * lpTargetObj->m_Defense) * 0.05 + iAdd);
			}
		}

		iDefense += iAdd;
	}

	if (iDefense > 0 && lpTargetObj->Type == OBJ_USER && iDefElement >= EL_FIRE && iDefElement <= EL_DARKNESS && gObjCheckUsedBuffEffect(lpTargetObj, s_Tower[iDefElement]) == TRUE)
	{
		iDefense += 5 * iDefense / 100;
	}

	// element relation of the damage
	int iRelation = 0;

	if (iAtkElement < EL_FIRE || iAtkElement > EL_DARKNESS)
	{
		return 0;
	}

	if (iDefElement >= EL_FIRE && iDefElement <= EL_DARKNESS)
	{
		iRelation = bPvP ? g_ConfigRead.calc.ElementRelationPvP[iAtkElement - 1][iDefElement - 1] : g_ConfigRead.calc.ElementRelationPvM[iAtkElement - 1][iDefElement - 1];
	}
	else if (bPvP)
	{
		iRelation = g_ConfigRead.calc.ElementRelationPvP[iAtkElement - 1][5];
	}
	else if (lpTargetObj->Type == OBJ_USER)
	{
		iRelation = g_ConfigRead.calc.ElementRelationMvP[iAtkElement - 1];
	}
	else if (lpTargetObj->Type == OBJ_MONSTER)
	{
		iRelation = g_ConfigRead.calc.ElementRelationPvM[iAtkElement - 1][5];
	}

	if (lpObj->Type == OBJ_USER)
	{
		CItem* lpPentagram = &lpObj->pInventory[236];

		if (lpPentagram->IsItem() == TRUE)
		{
			if (iDefElement == GetBeatenElement(iAtkElement)) // strong element: pentagram ElementalDamage + 3 per level
			{
				iDamage += ItemAttribute[lpPentagram->m_Type].ElementalDamage + 3 * lpPentagram->m_Level;
			}

			iDamage += g_PentagramSystem.GetEnhancedOptionValue(lpObj, iDefElement, false);
		}

		// Anger rank 2 / Integrity rank 2: option = element of the target
		if (lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_ANGER][1].iOptionNum == iDefElement)
		{
			iDamage += lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_ANGER][1].iValue;
		}
		if (lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_INTEGRITY][1].iOptionNum == iDefElement)
		{
			iDamage += lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_INTEGRITY][1].iValue;
		}

		float fCard = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_PENTAGRAM_ATTACK);

		if (iDefElement >= EL_FIRE && iDefElement <= EL_DARKNESS)
		{
			fCard += g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_FIRE_ATTACK + iDefElement - EL_FIRE);
		}

		iDamage = (INT64)((float)iDamage + fCard);

		if (bPvP)
		{
			iRelation *= 2;
		}
	}

	int iMuun = 0;

	if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, 18, &iMuun, 0) == TRUE)
	{
		iDamage += iMuun; // Muun elemental damage
	}
	iMuun = 0;
	if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, MUUN_INC_PENTAGRAM_DAMAGE_NONPVP, &iMuun, 0, lpTargetObj) == TRUE)
	{
		iDamage += iMuun; // Non-PvP (dump 140578C47)
	}

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iElementalDamagePercent > 0) // PlayerData+73264
	{
		iDamage += iDamage * lpObj->m_PlayerData->m_iElementalDamagePercent / 100;
	}

	int iBuffValue = 0;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_WEAKNESS_MASTERY, &iBuffValue, 0) == TRUE)
	{
		iDamage -= iBuffValue;
	}

	INT64 iTotalDamage = iDamage * iRelation / 100;

	if (lpObj->Type == OBJ_USER && g_PentagramSystem.IsOptionActive(lpObj, 29) == true) // Increase Elemental DMG +30
	{
		iTotalDamage += 30;
	}

	// defense relation
	int iDefRelation = 0;

	if (iDefElement >= EL_FIRE && iDefElement <= EL_DARKNESS)
	{
		iDefRelation = g_ConfigRead.calc.ElementDefenseRelation[iDefElement - 1][iAtkElement - 1];
	}
	else if (bPvP)
	{
		iDefRelation = g_ConfigRead.calc.NoElementDefenseRatePvP;
	}
	else if (lpObj->Type == OBJ_MONSTER && lpTargetObj->Type == OBJ_USER)
	{
		iDefRelation = g_ConfigRead.calc.NoElementDefenseRateMvP;
	}
	else if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER)
	{
		iDefRelation = g_ConfigRead.calc.NoElementDefenseRatePvM;
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		CItem* lpPentagram = &lpTargetObj->pInventory[236];

		if (lpPentagram->IsItem() == TRUE)
		{
			if (iAtkElement == GetBeatenElement(iDefElement)) // strong element: elemental defense of the pentagram
			{
				iDefense += g_PentagramSystem.GetItemElementalDefense(lpPentagram);
			}

			iDefense += g_PentagramSystem.GetEnhancedOptionValue(lpTargetObj, iAtkElement, true);
		}

		// Blessing rank 2 / Divinity rank 2: option = element of the attacker
		if (lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_BLESSING][1].iOptionNum == iAtkElement)
		{
			iDefense += lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_BLESSING][1].iValue;
		}
		if (lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_DIVINITY][1].iOptionNum == iAtkElement)
		{
			iDefense += lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_DIVINITY][1].iValue;
		}

		float fCard = g_AbilityCard.GetOptionValue(lpTargetObj, ABILITY_CARD_OPT_ELEMENTAL_DEFENSE) + g_AbilityCard.GetOptionValue(lpTargetObj, ABILITY_CARD_OPT_FIRE_DEFENSE + iAtkElement - EL_FIRE);
		iDefense = (int)((float)iDefense + fCard);

		bool bPentagram = g_PentagramSystem.IsPentagramItem(lpPentagram) == true && lpPentagram->m_IsValidItem == true;

		iMuun = 0;
		if (bPentagram == true && g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, 19, &iMuun, 0) == TRUE)
		{
			iDefense += iMuun; // Muun elemental defense
		}
		iMuun = 0;
		if (bPentagram == true && g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_INC_PENTAGRAM_DEFENSE_NONPVP, &iMuun, 0, lpObj) == TRUE)
		{
			iDefense += iMuun; // Non-PvP
		}
	}

	iBuffValue = 0;

	if (gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_INNOVATION_MASTERY, &iBuffValue, 0) == TRUE)
	{
		iDefense -= iBuffValue;
	}

	INT64 iTotalDefense = (INT64)iDefense * iDefRelation / 100;

	if (lpTargetObj->Type == OBJ_USER)
	{
		if (g_PentagramSystem.IsOptionActive(lpTargetObj, 30) == true) // Increase Elemental DEF +30
		{
			iTotalDefense += 30;
		}

		if (lpTargetObj->m_PlayerData->m_iExtOptElementalDefense > 0) // extended option 43
		{
			iTotalDefense += lpTargetObj->m_PlayerData->m_iExtOptElementalDefense;
		}
	}

	INT64 iResult = 0;

	if (iTotalDamage - iTotalDefense <= 0 || iTotalDamage <= 10)
	{
		// small damage from the levels
		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
		{
			iResult = (lpObj->Level + lpObj->m_PlayerData->MasterLevel) / (rand() % 31 + 70);
		}
		else if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER && lpObj->Level - lpTargetObj->Level > 10)
		{
			iResult = (lpObj->Level + lpObj->m_PlayerData->MasterLevel - lpTargetObj->Level) / (rand() % 31 + 70);
		}
	}
	else
	{
		iResult = iTotalDamage;

		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
		{
			iResult = (INT64)((float)iResult * g_ConfigRead.calc.ElementalPvPDamageRate[lpObj->Class][lpTargetObj->Class] / 100.0f);
		}
		else if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER)
		{
			iResult = (INT64)((float)iResult * g_ConfigRead.calc.ElementalPvMDamageRate[lpObj->Class] / 100.0f);
		}

		iResult -= iTotalDefense;

		if (bExcellent == true)
		{
			iResult = (INT64)(iResult * 0.5 + iResult);
			*DamageType2 = 6;
		}
		else if (bCritical == true)
		{
			*DamageType2 = 7;
		}

		if (lpTargetObj->Type == OBJ_USER) // Blessing rank 4 (option 1 against players, 2 against monsters) and rank 5 option 1: percent less
		{
			int iReduce = 0;

			if ((lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_BLESSING][3].iOptionNum == 1 && lpObj->Type == OBJ_USER) || (lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_BLESSING][3].iOptionNum == 2 && lpObj->Type == OBJ_MONSTER))
			{
				iReduce = lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_BLESSING][3].iValue;
			}

			if (lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_BLESSING][4].iOptionNum == 1)
			{
				iReduce += lpTargetObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_BLESSING][4].iValue;
			}

			iResult -= iResult * iReduce / 100;
		}
	}

	// "%s, %s Elemental DMG Perfect Dodge Rate +5%" (option 28): the two elements that beat the target
	if (lpTargetObj->Type == OBJ_USER && g_PentagramSystem.IsOptionActive(lpTargetObj, 28) == true && rand() % 100 < 5)
	{
		if (GetBeatenElement(iAtkElement) == iDefElement || GetBeatenElement(GetBeatenElement(iAtkElement)) == iDefElement)
		{
			return 0;
		}
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_IMMUNE_I) == TRUE)
	{
		return 0;
	}

	int iDodge = (g_PentagramSystem.IsOptionActive(lpTargetObj, 41) == true ? 5 : 0) + (g_PentagramSystem.IsOptionActive(lpTargetObj, 67) == true ? 5 : 0);

	if (lpTargetObj->Type == OBJ_USER && iDodge > 0 && rand() % 100 < iDodge) // Elemental DMG Perfect Dodge Rate +5% (41 / 67)
	{
		return 0;
	}

	int iAttackRate = bPvP ? lpObj->m_iPentagramAttackRatingPvP : lpObj->m_iPentagramAttackRating;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_WIDENED_I) == TRUE)
	{
		iAttackRate = (int)(iAttackRate * 1.5);
	}

	iBuffValue = 0;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_BLINDNES, &iBuffValue, 0) == TRUE && iBuffValue > 0)
	{
		iAttackRate -= iAttackRate * iBuffValue / 100;
	}

	int iDefenseRate = bPvP ? lpTargetObj->m_iPentagramDefenseRatingPvP : lpTargetObj->m_iPentagramDefenseRating;

	if (iResult > 2000000000)
	{
		iResult = g_ConfigRead.calc.MaxDamageCap; // dump 140579894
	}

	if (lpObj->PartyNumber >= 0 && lpTargetObj->PartyNumber >= 0 && lpObj->PartyNumber == lpTargetObj->PartyNumber)
	{
		return 0;
	}

	if (iAttackRate < iDefenseRate || iAttackRate == 0)
	{
		return 0;
	}

	if (rand() % iAttackRate >= iDefenseRate)
	{
		return iResult;
	}

	return 0;
}


// classes whose skills use the magic damage: Dark Wizard, Magic Gladiator, Rune Wizard, Gun Crusher, Light Wizard, Lemuria Mage
// and Alchemist (the Summoner has its own function). The client keeps their magic damage in the same classes (vtable +0x10)
bool CObjAttack::IsMagicClass(int iClass)
{
	switch (iClass)
	{
		case CLASS_WIZARD: case CLASS_MAGUMSA: case CLASS_RUNEWIZARD: case CLASS_GUNCRUSHER: case CLASS_LIGHTWIZARD:
		case CLASS_LEMURIAMAGE: case CLASS_ALCHEMIST:
			return true;
	}

	return false;
}

// dump 1405798F0: the range of the player's damage with the skill (wizardry for the magic classes 0 / 3 / 8 / 10 / 11 / 12 / 14),
// CalcCharacter.lua ExtraDamageCalc / ExtraDamageTypeCalc, the extra rates of the cards and sets, minus the extra defense
int CObjAttack::GetExtraDamage(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf * lpMagic, int iType, int & MsgDamage)
{
	int iMin = 0;
	int iMax = 0;

	MsgDamage = 0;

	if (lpObj->Type == OBJ_USER && iType == -1)	// the plain hit of CObjAttack::Attack: only monsters (ExtraDamageMin/Max)
	{
		return 0;
	}

	if (lpObj->Type == OBJ_USER)
	{
		bool bMagic = this->IsMagicClass(lpObj->Class);
		int iMinMax[2] = { 0, 0 };
		int iEffect = 0;

		if (bMagic == true)
		{
			if (lpMagic == NULL || this->GetAttackDamageWizard(lpObj, lpTargetObj, 0, lpMagic, iEffect, iMinMax) == 0)
			{
				return 0;
			}
		}
		else if (this->GetAttackDamage(lpObj, lpTargetObj, 0, iEffect, lpMagic, iMinMax) == 0)
		{
			return 0;
		}

		iMin = iMinMax[0];
		iMax = iMinMax[1];

		// ExtraDamageCalc(UserLevel, UserMasterLevel, MonsterLevel, Class, Strength, Dexterity, Vitality, Energy, InDamageMin, InDamageMax)
		this->m_Lua.Generic_Call("ExtraDamageCalc", "iiiiiiiiii>ii", lpObj->Level, lpObj->m_PlayerData->MasterLevel, lpTargetObj->Level, lpObj->Class,
			lpObj->m_PlayerData->Strength + lpObj->AddStrength, lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity,
			lpObj->m_PlayerData->Vitality + lpObj->AddVitality, lpObj->m_PlayerData->Energy + lpObj->AddEnergy, iMin, iMax, &iMin, &iMax);
	}
	else
	{
		iMin = lpObj->m_iExtraDamageMin;
		iMax = lpObj->m_iExtraDamageMax;
	}

	if (iMin <= 0 || iMax <= 0)
	{
		return 0;
	}

	if (iMin > iMax)
	{
		iMin = iMax;
	}

	int iDamage = iMin + rand() % (iMax - iMin + 1);

	if (lpObj->Type == OBJ_USER)
	{
		this->m_Lua.Generic_Call("ExtraDamageTypeCalc", "ii>i", iDamage, iType, &iDamage);

		int iCritical = (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXTRA_CRITICAL_RATE) + lpObj->m_PlayerData->m_wSetExtraCriticalRate;
		int iExcellent = (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXTRA_EXCELLENT_RATE) + lpObj->m_PlayerData->m_wSetExtraExcellentRate;
		int iDouble = (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXTRA_DOUBLE_DAMAGE_RATE) + lpObj->m_PlayerData->m_wSetExtraDoubleRate;
		int iTriple = 0;

		if (iType >= 0 && iType <= 2)
		{
			iCritical += (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_CRITICAL_RATE + iType);
			iExcellent += (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_EXCELLENT_RATE + iType);
			iDouble += (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_DOUBLE_RATE + iType);
			iTriple = (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_TRIPLE_RATE + iType);
		}

		bool bMaxDamage = false;

		if (iCritical > 0 && rand() % 100 < min(iCritical, 100))
		{
			MsgDamage = 3;
			bMaxDamage = true;
		}

		if (iExcellent > 0 && rand() % 100 < min(iExcellent, 100))
		{
			MsgDamage = 2;
			bMaxDamage = true;
		}

		if (bMaxDamage == true)
		{
			iDamage = (MsgDamage == 2) ? iMax + iMax * 20 / 100 : iMax;
		}

		if (iDouble > 0 && rand() % 100 < min(min(iDouble, 100), (int)g_ConfigRead.calc.MaxDoubleDamageRate))
		{
			MsgDamage |= 0x40;
			iDamage *= 2;
		}

		if (iTriple > 0 && rand() % 100 < min(min(iTriple, 100), (int)g_ConfigRead.calc.MaxTripleDamageRate))
		{
			MsgDamage |= 0x100;
			iDamage *= 3;
		}

		iDamage += (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXTRA_ATTACK) + lpObj->m_PlayerData->m_wSetExtraAttack;

		if (iType >= 0 && iType <= 2)
		{
			// dump 1405798F0: the wing core options 19..21 (PlayerData+84908..84916), the ability card and the legendary bonus
			iDamage += g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_NUKE_DAMAGE + iType);
			iDamage += (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_POWER + iType) + lpObj->m_PlayerData->m_iLegendaryExtraAttack[iType];	// dump 14058C490..
		}
	}

	int iDefense = lpTargetObj->m_iExtraDefense;

	if (lpTargetObj->Type == OBJ_USER)
	{
		iDefense += (int)g_AbilityCard.GetOptionValue(lpTargetObj, ABILITY_CARD_OPT_EXTRA_DEFENSE) + lpTargetObj->m_PlayerData->m_wSetExtraDefense;
	}

	MsgDamage |= 0x200;

	return iDamage - iDefense;
}

// dump 1405724B0: an extra ability hit (iType 0 Nuke, 1 Bolt, 2 Wide Area) on a target, CalcCharacter.lua ExtraDamageAttack
bool CObjAttack::ExtraAbilityAttack(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf * lpMagic, int iType)
{
	// local guard: the dump has no Live check here (gObjAttackQ below covers the dead targets)
	if ((lpObj->Type == OBJ_USER && gObjIsConnected(lpObj->m_Index) == FALSE) || lpTargetObj->Live == FALSE)
	{
		return false;
	}

	// dump 1405724F7: no extra hit from or on an Authority 2 character, nor with an invisible side
	if ((lpObj->Authority & 2) == 2 || (lpTargetObj->Authority & 2) == 2 ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == TRUE || gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INVISABLE) == TRUE)
	{
		return false;
	}

	// dump 14057254D: CalcCharacter.ini [ExtraDamage] UseOnPvM / UseOnPvP for the extra hits of a user
	if (lpObj->Type == OBJ_USER && ((lpTargetObj->Type == OBJ_MONSTER && g_ConfigRead.calc.ExtraDamageUseOnPvM == false) ||
		(lpTargetObj->Type == OBJ_USER && g_ConfigRead.calc.ExtraDamageUseOnPvP == false)))
	{
		return false;
	}

	int skill = (lpMagic != NULL) ? lpMagic->m_Skill : 0;

	// dump 140572578..140572648: the magic / melee immune buffs end the hit as a miss (the magic one sends the skill number);
	// the classes 673 / 734 / 746 under one of them always miss
	bool bImmuneClass = lpTargetObj->Class == 673 || lpTargetObj->Class == 734 || lpTargetObj->Class == 746;

	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE) == TRUE)
	{
		if (gObjCheckAttackTypeMagic(lpObj->Class, skill) == TRUE)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, 0);
			return true;
		}

		if (bImmuneClass == true)
		{
			GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
			return true;
		}
	}

	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_MONSTER_MELEE_IMMUNE) == TRUE)
	{
		if (gObjCheckAttackTypeMagic(lpObj->Class, skill) == FALSE || bImmuneClass == true)
		{
			GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
			return true;
		}
	}

	// dump 14057264D: the Power Chicken (808) takes no extra ability hit from a player
	if (lpObj->Type == OBJ_USER && lpTargetObj->Class == 808)
	{
		if (lpMagic != NULL || gObjGetTotalLevel(lpObj) < g_ConfigRead.data.common.MinCharLevelToAttackPowerChicken)
		{
			GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
			return true;
		}
	}

	// dump 14057267B: the Imperial Guardian monsters 524..528 (not 526) only while attackable
	if (lpTargetObj->Class >= 524 && lpTargetObj->Class <= 528 && lpTargetObj->Class != 526 && g_ImperialGuardian.IsAttackAbleMonster(lpTargetObj->m_Index) == false)
	{
		return false;
	}

	// dump 1405726B0: no extra hit on an elemental monster (pattern 2); a monster with the 0x85 buff ends the hit with no damage
	if (lpTargetObj->Type == OBJ_MONSTER)
	{
		if (lpTargetObj->m_iPentagramAttributePattern == 2)
		{
			return false;
		}

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INVISIBLE2) == TRUE)
		{
			return true;
		}
	}

	if (lpTargetObj->m_btIsTrap == 1)	// dump 1405726D9: no extra hit on a MonsterList trap
	{
		return false;
	}

	if (gObjAttackQ(lpTargetObj) == FALSE)	// dump 1405726E6: for every target
	{
		return false;
	}

	// dump 1405726F6: the Crywolf monsters during the states 3 / 5 of a castle server
	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && (g_Crywolf.GetCrywolfState() == 3 || g_Crywolf.GetCrywolfState() == 5) &&
		CRYWOLF_MAP_RANGE(lpTargetObj->MapNumber) && lpTargetObj->Type == OBJ_MONSTER)
	{
		return false;
	}

	if (g_ExtendedOptionSystem.IsTotalInvincible(lpTargetObj) == true)	// extended option 48 (dump 140572736)
	{
		return false;
	}

	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
	{
		if ((lpObj->PartyNumber != -1 && lpObj->PartyNumber == lpTargetObj->PartyNumber) || gObjUseSkill.IsFriendlyTarget(lpObj, lpTargetObj) == true)
		{
			return false;
		}
	}

	// dump 140572780: Arca Battle (out of the Acheron Guardian event), the PvP rule, the obelisks for a player and for a summon
	if (g_ArcaBattle.IsArcaBattleServer() == TRUE && g_AcheronGuardianEvent.IsPlayStart() == false)
	{
		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && g_ArcaBattle.IsPkEnable(lpObj, lpTargetObj) == FALSE)
		{
			return false;
		}

		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER && g_ArcaBattle.IsEnableAttackObelisk(lpObj, lpTargetObj->Class) == FALSE)
		{
			return false;
		}

		if (lpObj->Type == OBJ_MONSTER && lpTargetObj->Type == OBJ_MONSTER && lpObj->m_Attribute == 100 &&
			g_ArcaBattle.IsEnableAttackObelisk(lpObj, lpTargetObj->Class) == FALSE)
		{
			lpObj->m_ActState.Emotion = 0;
			lpObj->m_ActState.EmotionCount = 0;
			return false;
		}
	}

	// dump 140572812: the duel safe state and the duel observers
	if (lpTargetObj->Type == OBJ_USER && g_NewPVP.IsDuel(*lpTargetObj) && g_NewPVP.IsSafeState(*lpTargetObj))
	{
		return false;
	}

	if (lpObj->Type == OBJ_USER && g_NewPVP.IsDuel(*lpObj) && g_NewPVP.IsSafeState(*lpObj))
	{
		return false;
	}

	if ((lpTargetObj->Type == OBJ_USER && g_NewPVP.IsObserver(*lpTargetObj)) || (lpObj->Type == OBJ_USER && g_NewPVP.IsObserver(*lpObj)))
	{
		return false;
	}

	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
	{
		// dump 1405728B4: Plugins\HuntPointSystem.xml battle, same guild / alliance
		if (g_HuntPointSystem.IsBattleSameGuild(lpObj, lpTargetObj) == true)
		{
			return false;
		}

		if (gObjIsAlliedAttackBlocked(lpObj, lpTargetObj) == true)	// Common.ini [Guilds] BlockAlliedAttack (dump 14057295A)
		{
			return false;
		}
	}

	// dump 140572A23: never the own summon
	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER && lpObj->m_RecallMon >= 0 && lpObj->m_RecallMon == lpTargetObj->m_Index)
	{
		return false;
	}

	if (this->PkCheck(lpObj, lpTargetObj) == FALSE)	// dump 140572A49
	{
		return false;
	}

	int MsgDamage = 0;
	int iDamage = this->GetExtraDamage(lpObj, lpTargetObj, lpMagic, iType, MsgDamage);

	if (iDamage <= 0)
	{
		return false;
	}

	// ExtraDamageAttack(Type, Class, TargetType, TargetClass, InExtraDamage, ExtraDamageType)
	this->m_Lua.Generic_Call("ExtraDamageAttack", "iiiiii>i", lpObj->Type, lpObj->Class, lpTargetObj->Type, lpTargetObj->Class, iDamage, iType, &iDamage);

	if (iDamage <= 0)
	{
		return false;
	}

	// dump 1405724B0: Castle Siege and Arca Battle DamageReduction between players
	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE &&
		lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE)
	{
		if (lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide)
		{
			iDamage = (g_CastleSiege.m_bCastleSiegeFriendlyFire == false) ? 0 : iDamage * g_CastleSiege.CastleSiegeSelfDmgReductionPercent / 100;
		}
		else
		{
			iDamage = iDamage * g_CastleSiege.CastleSiegeDmgReductionPercent / 100;
		}
	}

	iDamage = g_ArcaBattle.GetPvPDamage(lpObj, lpTargetObj, iDamage);
	iDamage = this->GetRateDamage(lpObj, lpTargetObj, iDamage, false);	// dump 1405724B0 LABEL_134: LastManStanding and the map rate, no ITL

	int iShieldDamage = 0;

	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
	{
		iShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, iDamage);
		lpTargetObj->iShield -= iShieldDamage;
		lpTargetObj->Life -= iDamage - iShieldDamage;
	}
	else if (lpTargetObj->Class >= 709 && lpTargetObj->Class <= 712)
	{
		iDamage = 1;
		lpTargetObj->Life -= 1.0;
	}
	else
	{
		lpTargetObj->Life -= iDamage;
	}

	if (lpTargetObj->Life < 0.0)
	{
		lpTargetObj->Life = 0.0;
	}

	if (g_ShieldSystemOn == TRUE)	// dump 140572D54: CalcCharacter.ini [ShieldGage] ShieldSystem, the life part only (also for the legendary hit)
	{
		iDamage -= iShieldDamage;

		if (iDamage < 0)
		{
			iDamage = 0;
		}
	}

	gObjLifeCheck(lpTargetObj, lpObj, iDamage, 0, 0, MsgDamage, 0, iShieldDamage, 0);

	// dump 140572D99: the hit wakes the Core Magriffi fake illusion (718) from the sleep
	if (lpTargetObj->Class == 718 && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_SLEEP) == TRUE)
	{
		gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_SLEEP);
	}

	g_LegendaryItem.ExtraAdditionalAttack(lpObj, lpTargetObj, iDamage, MsgDamage);	// dump 140572DC0: legendary set option 300
	return true;
}

// dump 14058AD30 / 140574B90 / 1405760D0: Obsidian 217 / 220 add effect 92 plus the legendary set Obsidian value each
int CObjAttack::GetObsidianDamage(LPOBJ lpObj)
{
	int iLegendary = (lpObj->Type == OBJ_USER) ? lpObj->m_PlayerData->m_wLegendaryObsidian : 0;
	int iDamage = 0;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_OBSIDIAN) == TRUE)
	{
		iDamage += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_OBSIDIAN) + iLegendary;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_OBSIDIAN_STR) == TRUE)
	{
		iDamage += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_OBSIDIAN) + iLegendary;
	}

	return iDamage;
}

// dump 14049D3C0: SkillList StatType 1 Strength, 2 Dexterity, 3 Energy, 4 Vitality, 5 Command (the dump maps them to the
// CStatSpecialize::GetStatValue 14049D580 types 0 / 1 / 3 / 2 / 4: the stat plus its added part) divided by StatValue (integer
// division); 0 when the type or the value is <= 0 or the type is unknown, and for an object that is not a player (14049D580)
int CObjAttack::GetSkillStatDamage(LPOBJ lpObj, short sStatType, short sStatValue)
{
	if (sStatType <= 0 || sStatValue <= 0 || lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	int iStat = 0;

	switch (sStatType)
	{
		case 1:
		{
			iStat = lpObj->m_PlayerData->Strength + lpObj->AddStrength;
			break;
		}
		case 2:
		{
			iStat = lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity;
			break;
		}
		case 3:
		{
			iStat = lpObj->m_PlayerData->Energy + lpObj->AddEnergy;
			break;
		}
		case 4:
		{
			iStat = lpObj->m_PlayerData->Vitality + lpObj->AddVitality;
			break;
		}
		case 5:
		{
			iStat = lpObj->Leadership + lpObj->AddLeadership;
			break;
		}
		default:
		{
			return 0;
		}
	}

	return iStat / sStatValue;
}

// dump 14057333C..1405733BB (GetAttackDamage, once per hand), 140574ED7..140574F47 / 140575301..14057536B (GetAttackDamageSummoner,
// magic / curse) and 140576CE1..140576D4C (GetAttackDamageWizard): for each of the two SkillList stats of the skill, the max gets
// 1.5 times the stat damage (double, truncated each time) and the min the stat damage
void CObjAttack::AddSkillStatDamage(LPOBJ lpObj, int iSkill, int & iMin, int & iMax)
{
	if (lpObj->Type != OBJ_USER)	// local guard: the dump only reaches it with a player (m_PlayerData)
	{
		return;
	}

	WORD * lpStatType = MagicDamageC.GetSkillStatType(iSkill);
	WORD * lpStatValue = MagicDamageC.GetSkillStatValue(iSkill);

	if (lpStatType == NULL || lpStatValue == NULL)
	{
		return;
	}

	for (int i = 0; i < MAX_SKILL_STAT; i++)
	{
		int iStatDamage = this->GetSkillStatDamage(lpObj, (short)lpStatType[i], (short)lpStatValue[i]);

		iMax = (int)((double)iMax + (double)iStatDamage * 1.5);
		iMin += iStatDamage;
	}
}

// dump 1405738EC..140573A91 (GetAttackDamage), 140575A05..140575B8A (GetAttackDamageSummoner), 140576B1E..140576CD3
// (GetAttackDamageWizard): with a pentagram main element that is the skill element (or a skill of element 6) and a valid
// pentagram in slot 236, ImprintValue % of (base + base x the rates of the errtels), base = (pentagram level + 3) x 3, the rate
// of each errtel kind with ranks = (ranks + 3) x 5 / 100, Radiance (kind 4) (ranks + 6) x 5 / 100; added to min and max
int CObjAttack::GetPentagramImprintDamage(LPOBJ lpObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER)	// local guard: the dump only reaches it with a player (m_PlayerData)
	{
		return 0;
	}

	if (lpObj->m_iPentagramMainAttribute <= 0)
	{
		return 0;
	}

	int iSkillAttr = MagicDamageC.GetSkillAttr(iSkill);

	if (lpObj->m_iPentagramMainAttribute != iSkillAttr && iSkillAttr != 6)
	{
		return 0;
	}

	CItem * lpPentagram = &lpObj->pInventory[236];

	if (g_PentagramSystem.IsKindPentagram(lpPentagram->m_Type) == false || lpPentagram->m_IsValidItem != true)
	{
		return 0;
	}

	float fRate[MAX_ERRTEL_KIND] = { 0.0f };

	for (int iKind = 0; iKind < MAX_ERRTEL_KIND; iKind++)
	{
		int iRankCount = lpObj->m_PlayerData->m_PentagramOptions.m_iRankCount[iKind];

		if (iRankCount > 0)
		{
			int iAdd = (iKind == ERRTEL_RADIANCE) ? 6 : 3;

			fRate[iKind] = (float)((double)((iRankCount + iAdd) * 5) / 100.0);
		}
	}

	float fBase = (float)((lpPentagram->m_Level + 3) * 3);
	float fDamage = fBase * fRate[0] + fBase;

	for (int iKind = 1; iKind < MAX_ERRTEL_KIND; iKind++)
	{
		fDamage += fBase * fRate[iKind];
	}

	int iImprint = MagicDamageC.GetSkillImprintValue(iSkill);

	return (int)((double)(iImprint * (int)fDamage) / 100.0);
}
