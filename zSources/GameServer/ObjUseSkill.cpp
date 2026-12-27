//////////////////////////////////////////////////////////////////////
// ObjUseSkill.cpp
#include "stdafx.h"
#include "IceWindValley.h"
#include "ComboSkill.h"
#include "ConfusionStone.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "LuaSkill.h"
#include "ObjUseSkill.h"
#include "ObjCalCharacter.h"
#include "GameMain.h"
#include "ChaosCastle.h"
#include "user.h"
#include "zzzmathlib.h"
#include "SkillHitBox.h"
#include "MoveCommand.h"
#include "SkillAdditionInfo.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "IllusionTempleEvent_Renewal.h"
#include "IllusionTempleLeagueEvent.h"
#include "TLog.h"
#include "Raklion.h"
#include "RaklionBattleUserMng.h"
#include "CastleSiegeSync.h"
#include "CastleSiege.h"
#include "winutil.h"
#include "MasterLevelSkillTreeSystem.h"
#include "GensSystem.h"
#include "configread.h"
#include "NewPVP.h"
#include "DoppelGanger.h"
#include "ObjBaseAttack.h"
#include "ObjAttack.h"
#include "SkillUseTime.h"
#include "IniReader.h"
#include "MineSystem.h"
#include "PentagramSystem.h"
#include "ItemOptionTypeMng.h"
#include "BotSystem.h"
#include "ArcaBattle.h"
#include "AcheronGuardianEvent.h"
#include "MapAttribute.h"
#include "SkillSafeZoneUse.h"
#include "SkillTree4th.h"
#include "AbilityCard.h"
#include "PartyClass.h"
#include "ExpManager.h"
#include "FormulaData.h"
#include "LuaPlugin.h"
#include "CharacterStatInfo.h"
#include "SeasonPass.h"
#include "GodOfDarkness.h"
#include "VipSys.h"

// GS-N 0.99.60T 0x0049AE30
//	GS-N	1.00.18	JPN	0x004B7770 - Completed
// todo: mastering skills for summoner
// Duration master skills not tested
CObjUseSkill gObjUseSkill;

#pragma pack (1)
struct PMSG_DETECTION_LIST	// C2 E7:05, PMSG_DETECTION_ENTRY entries follow
{
	PWMSG_HEAD2 h;
	BYTE btReserved[2];	// 5
	WORD wCount;	// 7
};

struct PMSG_DETECTION_ENTRY	// 5 bytes
{
	BYTE btType;	// 0: OBJ_USER / OBJ_MONSTER
	WORD wX;	// 1
	WORD wY;	// 3
};
#pragma pack ()

CObjUseSkill::CObjUseSkill()
{
	return;
}

CObjUseSkill::~CObjUseSkill()
{
	return;
}

// dump 1402DB0F0 (the bool read of the ini, CSimpleIni GetBoolValue): 0 / F / N / OFF false, 1 / T / Y / ON true, empty or
// anything else the default
static bool SkillSettingsReadBool(CIniReader & Ini, LPSTR szSection, LPSTR szKey, bool bDefault)
{
	std::string szValue = Ini.ReadString(szSection, szKey, "");

	if (szValue.empty() == true)
	{
		return bDefault;
	}

	switch (szValue[0])
	{
		case '0': case 'F': case 'N': case 'f': case 'n':
			return false;
		case '1': case 'T': case 'Y': case 't': case 'y':
			return true;
		case 'O': case 'o':
			if (szValue.size() > 1 && (szValue[1] == 'N' || szValue[1] == 'n'))
			{
				return true;
			}

			if (szValue.size() > 1 && (szValue[1] == 'F' || szValue[1] == 'f'))
			{
				return false;
			}

			return bDefault;
	}

	return bDefault;
}

bool CObjUseSkill::LoadSkillInfo()
{
	CIniReader ReadSkill(g_ConfigRead.GetPath("\\Skills\\SkillSettings.ini"));

	this->m_SkillData.SternTime						= ReadSkill.ReadInt("SkillInfo", "SternTime", 10);
	this->m_SkillData.SwellManaTime					= ReadSkill.ReadInt("SkillInfo", "SwellManaTime", 60);
	this->m_SkillData.CloakingTime					= ReadSkill.ReadInt("SkillInfo", "CloakingTime", 60);
	this->m_SkillData.CloakingImmortal				= ReadSkill.ReadInt("SkillInfo", "CloakingImmortal", 1) != 0;	// dump 14058CD00 (+0x14)
	this->m_SkillData.IceArrowTime					= ReadSkill.ReadInt("SkillInfo", "IceArrowTime", 7);
	this->m_SkillData.CircleShieldDecreaseAG		= ReadSkill.ReadInt("SkillInfo", "CircleShieldDecreaseAG", 10);
	this->m_SkillData.CircleShieldTime				= ReadSkill.ReadInt("SkillInfo", "CircleShieldTime", 30);
	this->m_SkillData.CircleShieldRate				= ReadSkill.ReadInt("SkillInfo", "CircleShieldRate", 40);
	this->m_SkillData.LancerBurstTime				= ReadSkill.ReadInt("SkillInfo", "LancerBurstTime", 10);
	this->m_SkillData.LancerBurstValue				= ReadSkill.ReadInt("SkillInfo", "LancerBurstValue", 500);
	this->m_SkillData.BatFlockDotDamageTime			= ReadSkill.ReadInt("SkillInfo", "BatFlockDotDamageTime", 15);	// dump gObjUseSkill+6824
	this->m_SkillData.CureSuccessRate				= ReadSkill.ReadInt("SkillInfo", "CureSuccessRate", 75);	// dump 14058D141
	this->m_SkillData.SkillDelayReduction			= ReadSkill.ReadInt("SkillInfo", "SkillDelayReduction", 500);	// dump 14058D189
	this->m_SkillData.RushSkillsCheckTargetPosition	= SkillSettingsReadBool(ReadSkill, "SkillInfo", "RushSkillsCheckTargetPosition", false);	// dump 14058D159
	this->m_SkillData.PartySkillRange				= ReadSkill.ReadInt("SkillInfo", "PartySkillRange", 9);
	this->m_SkillData.AdditionalDamageChanceRatePlus	= ReadSkill.ReadInt("SkillInfo", "AdditionalDamageChanceRatePlus", 5);
	this->m_SkillData.SplashDamage4thTreePercent = ReadSkill.ReadInt("SkillInfo", "SplashDamage4thTreePercent", 10);
	this->m_SkillData.ComboSkillIgnoreSD = ReadSkill.ReadInt("SkillInfo", "ComboSkillIgnoreSD", 0) != 0;	// dump 14058D0xx
	this->m_SkillData.ComboSkillNotReflectDamage = ReadSkill.ReadInt("SkillInfo", "ComboSkillNotReflectDamage", 0) != 0;
	this->m_SkillData.RemoveReflectFlinch = ReadSkill.ReadInt("SkillInfo", "RemoveReflectFlinch", 0) != 0;
	this->m_SkillData.RemoveReflectFlinchAllPets = ReadSkill.ReadInt("SkillInfo", "RemoveReflectFlinchAllPets", 0) != 0;
	this->m_SkillData.BleedingDamageRate = ReadSkill.ReadInt("Debuffs", "BleedingDamageRate", 100);
	this->m_SkillData.PoisonDebuffApplyBaseSuccessRate = ReadSkill.ReadInt("Debuffs", "PoisonDebuffApplyBaseSuccessRate", 1000);
	this->m_SkillData.PoisonDebuffMaxTargetCount = ReadSkill.ReadInt("Debuffs", "PoisonDebuffMaxTargetCount", 7);
	this->m_SkillData.UpgradePoisonDebuffMaxTargetCount = ReadSkill.ReadInt("Debuffs", "UpgradePoisonDebuffMaxTargetCount", 7);
	this->m_SkillData.PoisonDebuffCircleRange = ReadSkill.ReadInt("Debuffs", "PoisonDebuffCircleRange", 7);
	this->m_SkillData.PoisonDebuffCircleDuration = ReadSkill.ReadInt("Debuffs", "PoisonDebuffCircleDuration", 10);
	this->m_SkillData.PoisonDebuffDuration = ReadSkill.ReadInt("Debuffs", "PoisonDebuffDuration", 10);
	this->m_SkillData.PoisonDebuffBaseDamage = ReadSkill.ReadInt("Debuffs", "PoisonDebuffBaseDamage", 2000);
	this->m_SkillData.BleedingDebuffApplyBaseSuccessRate = ReadSkill.ReadInt("Debuffs", "BleedingDebuffApplyBaseSuccessRate", 1000);
	this->m_SkillData.BleedingDebuffMaxTargetCount = ReadSkill.ReadInt("Debuffs", "BleedingDebuffMaxTargetCount", 7);
	this->m_SkillData.UpgradeBleedingDebuffMaxTargetCount = ReadSkill.ReadInt("Debuffs", "UpgradeBleedingDebuffMaxTargetCount", 7);
	this->m_SkillData.BleedingDebuffCircleRange = ReadSkill.ReadInt("Debuffs", "BleedingDebuffCircleRange", 7);
	this->m_SkillData.BleedingDebuffCircleDuration = ReadSkill.ReadInt("Debuffs", "BleedingDebuffCircleDuration", 10);
	this->m_SkillData.BleedingDebuffDuration = ReadSkill.ReadInt("Debuffs", "BleedingDebuffDuration", 10);
	this->m_SkillData.FreezeDebuffApplyBaseSuccessRate = ReadSkill.ReadInt("Debuffs", "FreezeDebuffApplyBaseSuccessRate", 1000);
	this->m_SkillData.FreezeDebuffMaxTargetCount = ReadSkill.ReadInt("Debuffs", "FreezeDebuffMaxTargetCount", 7);
	this->m_SkillData.UpgradeFreezeDebuffMaxTargetCount = ReadSkill.ReadInt("Debuffs", "UpgradeFreezeDebuffMaxTargetCount", 7);
	this->m_SkillData.FreezeDebuffCircleRange = ReadSkill.ReadInt("Debuffs", "FreezeDebuffCircleRange", 7);
	this->m_SkillData.FreezeDebuffCircleDuration = ReadSkill.ReadInt("Debuffs", "FreezeDebuffCircleDuration", 10);
	this->m_SkillData.FreezeDebuffDuration = ReadSkill.ReadInt("Debuffs", "FreezeDebuffDuration", 10);
	this->m_SkillData.FreezeDebuffBaseReduceDefense = ReadSkill.ReadInt("Debuffs", "FreezeDebuffBaseReduceDefense", 20);
	this->m_SkillData.FreezeDebuffBaseReduceAttackSpeed = ReadSkill.ReadInt("Debuffs", "FreezeDebuffBaseReduceAttackSpeed", 20);
	this->m_SkillData.EliteMonsterDebuff[0][0] = ReadSkill.ReadInt("EliteMonster", "Fire_Bleeding", 1200);
	this->m_SkillData.EliteMonsterDebuff[0][1] = ReadSkill.ReadInt("EliteMonster", "Fire_DamageReduction", 1000);
	this->m_SkillData.EliteMonsterDebuff[1][0] = ReadSkill.ReadInt("EliteMonster", "Water_Poisoning", 1700);
	this->m_SkillData.EliteMonsterDebuff[1][1] = ReadSkill.ReadInt("EliteMonster", "Water_DamageReduction", 1000);
	this->m_SkillData.EliteMonsterDebuff[2][0] = ReadSkill.ReadInt("EliteMonster", "Earth_Bleeding", 1200);
	this->m_SkillData.EliteMonsterDebuff[2][1] = ReadSkill.ReadInt("EliteMonster", "Earth_AttackSpeedReduction", 20);
	this->m_SkillData.EliteMonsterDebuff[3][0] = ReadSkill.ReadInt("EliteMonster", "Wind_Poisoning", 1700);
	this->m_SkillData.EliteMonsterDebuff[3][1] = ReadSkill.ReadInt("EliteMonster", "Wind_DefenseReduction", 800);
	this->m_SkillData.EliteMonsterDebuff[4][0] = ReadSkill.ReadInt("EliteMonster", "Darkness_Bleeding", 1200);
	this->m_SkillData.EliteMonsterDebuff[4][1] = ReadSkill.ReadInt("EliteMonster", "Darkness_DefenseReduction", 800);
	this->m_SkillData.EliteMonsterDebuffSuccessRate = ReadSkill.ReadInt("EliteMonster", "DebuffSuccessRate", 10000);
	// dump 14058CF4B..14058CFD3: bool reads (1402DB0F0)
	this->m_SkillData.DuelUseUnleashMarvel			= SkillSettingsReadBool(ReadSkill, "SkillInfo", "DuelUseUnleashMarvel", true);	// dump 14058CFB1
	this->m_SkillData.DetectionSkillShowPlayers		= SkillSettingsReadBool(ReadSkill, "SkillInfo", "DetectionSkillShowPlayers", true);	// dump 14058CFD3
	this->m_SkillData.DisableKnightSkillKnockBack	= SkillSettingsReadBool(ReadSkill, "SkillInfo", "DisableKnightSkillKnockBack", false);	// dump 14058CF4B
	this->m_SkillData.BlockDashSkillsWithFenrir		= SkillSettingsReadBool(ReadSkill, "SkillInfo", "BlockDashSkillsWithFenrir", false);	// dump 14058CF6D
	this->m_SkillData.PvPUseInnovationWeaknessOnRegMap	= SkillSettingsReadBool(ReadSkill, "SkillInfo", "PvPUseInnovationWeaknessOnRegMap", false);	// dump 14058CF8F

	this->m_SkillData.PoisonPercent					= ReadSkill.ReadInt("joinmu", "PoisonDamagePercent", 3); // PRIVATE CUSTOM - JOINMU
	this->m_SkillData.DeathPoisonPercent			= ReadSkill.ReadInt("joinmu", "DeathPoisonPercent", 3); // PRIVATE CUSTOM - JOINMU

	this->m_SkillData.PoisonSkillSuccessRate		= ReadSkill.ReadInt("joinmu", "PoisonSkillSuccessRate", 10);
	this->m_SkillData.PoisonSkillTime				= ReadSkill.ReadInt("joinmu", "PoisonSkillTime", 10);

	this->LoadSkillUseTeleport(g_ConfigRead.GetPath("\\Skills\\SkillUseTeleport.xml"));	// dump 14058D710
	// SkillAdjuster.xml is CSkillAdjuster in the dump (loader 140489F50, getters 14048A120 / 14048A150), called by the
	// virtualized start-up code and not by LoadSkillInfo; it is kept here, the values are the same
	this->LoadSkillAdjuster(g_ConfigRead.GetPath("\\Skills\\SkillAdjuster.xml"));
	this->LoadSkillAOETargetting(g_ConfigRead.GetPath("\\Skills\\SkillAOETargetting.xml"));	// dump 14058D890

	return true;
}

// dump 14058D710: Index 1..2199, the table is not cleared first (a reload keeps the skills left out of the file)
void CObjUseSkill::LoadSkillUseTeleport(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail (%s)", szFile, res.description());
		return;
	}

	for (pugi::xml_node skill = file.child("SkillUseTeleport").child("Skill"); skill; skill = skill.next_sibling())
	{
		int iSkill = skill.attribute("Index").as_int(0);

		if (iSkill >= 1 && iSkill < MAX_SKILL)
		{
			this->m_bSkillUseTeleport[iSkill] = skill.attribute("Enable").as_bool(false);
		}
	}
}

void CObjUseSkill::LoadSkillAdjuster(LPSTR szFile)
{
	for (int i = 0; i < MAX_SKILL; i++)
	{
		this->m_iSkillAdjustPvP[i] = 100;
		this->m_iSkillAdjustPvM[i] = 100;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file [%s]", szFile, res.description());
		return;
	}

	for (pugi::xml_node skill = file.child("SkillAdjuster").child("Skill"); skill; skill = skill.next_sibling())
	{
		int iSkill = skill.attribute("ID").as_int(0);

		if (iSkill < 0 || iSkill >= MAX_SKILL)
		{
			g_Log.AddC(TColor::Red, "[SkillAdjuster] Wrong Skill ID [%d]", iSkill);
			continue;
		}

		this->m_iSkillAdjustPvP[iSkill] = skill.attribute("PercentPvP").as_int(100);
		this->m_iSkillAdjustPvM[iSkill] = skill.attribute("PercentPvM").as_int(100);
	}
}



// S22 IGC.GameServer_R_dump.exe sub_14058DA70: the limit is computed for the skill, from the speeds of
// CAttackSpeedData::GetCheckSpeed (1402AC0F0: own speed + tree / card bonus + SpeedHackDataSpeedMargin, at most the class
// maximum; the Dark Wizard twice the magic speed): AttackSpeedTimeLimit - speed x DecTimePerAttackSpeed, at least
// MinimumAttackSpeedTime. The 9.5 used m_DetectSpeedHackTime of CalcCharacter (the speeds without the skill bonuses)
BOOL CObjUseSkill::SpeedHackCheck(int aIndex, int iSkill)
{
	LPOBJ lpObj = &gObj[aIndex];

	int iTimeCalc = GetTickCount() - lpObj->m_LastAttackTime;

	if (lpObj->Type != OBJ_USER)
	{
		return TRUE;
	}

	int iAttackSpeed = 0;
	int iMagicSpeed = 0;

	g_AttackSpeedData.GetCheckSpeed(aIndex, iSkill, iAttackSpeed, iMagicSpeed);

	int iSpeed = (lpObj->Class == CLASS_WIZARD) ? iMagicSpeed * 2 : iAttackSpeed;
	int iDetectTime = (int)((float)(int)gAttackSpeedTimeLimit - (float)iSpeed * gDecTimePerAttackSpeed);

	if (iDetectTime < gMinimumAttackSpeedTime)
	{
		iDetectTime = gMinimumAttackSpeedTime;
	}

	lpObj->m_DetectSpeedHackTime = iDetectTime;

	if ((DWORD)iTimeCalc < (DWORD)iDetectTime)
	{
		lpObj->m_DetectCount++;
		lpObj->m_SumLastAttackTime += iTimeCalc;

		if (lpObj->m_DetectCount > gHackCheckCount)
		{
			lpObj->m_DetectedHackKickCount++;

			if (gIsKickDetecHackCountLimit != 0 && lpObj->m_DetectedHackKickCount > gDetectedHackKickCount)
			{
				g_Log.Add("[%s][%s] Kick DetecHackCountLimit Over User (%d)", lpObj->AccountID, lpObj->Name, lpObj->m_DetectedHackKickCount);
				GSProtocol.GCSendDisableReconnect(aIndex);
				//IOCP.CloseClient(aIndex);
				return false;
			}

			lpObj->m_SpeedHackPenalty = gSpeedHackPenalty;

			if(gIsKickDetecHackCountLimit != 0)
			{
				g_Log.Add("[%s][%s] Attack Speed Is Wrong MagicSkill (%d)(%d) Penalty %d", lpObj->AccountID, lpObj->Name, lpObj->m_DetectSpeedHackTime, lpObj->m_SumLastAttackTime / lpObj->m_DetectCount, lpObj->m_SpeedHackPenalty);
			}
		}
	}
	else
	{
		lpObj->m_SumLastAttackTime = 0;
		lpObj->m_DetectCount = 0;
	}

	lpObj->m_LastAttackTime = GetTickCount();

	if (bIsIgnorePacketSpeedHackDetect != 0 && lpObj->m_SpeedHackPenalty > 0)
	{
		lpObj->m_SpeedHackPenalty--;
		g_Log.Add("[%s][%s] Apply Attack Speed Penalty (%d left)", lpObj->AccountID, lpObj->Name, lpObj->m_SpeedHackPenalty);
		return false;
	}
	return true;
}


// S22 (dump 14058DCA0): the ability card tree skills, the 4th tree skills, the master skills by their base skill and the
// normal skills that can be used. The lists are the dump bit tests.
BOOL CObjUseSkill::EnableSkill(WORD Skill)
{
	if ( g_AbilityCard.IsTreeSkill(Skill) )	// dump 14058DCAF
	{
		switch ( Skill )
		{
		case 2037:
		case 2040:
		case 2043:
		case 2044:
		case 2047:
		case 2049:
		case 2051:
		case 2054:
		case 2058:
		case 2060:
		case 2061:
		case 2063:
		case 2065:
		case 2068:
		case 2071:
		case 2073:
		case 2076:
		case 2080:
		case 2082:
		case 2086:
		case 2087:
		case 2088:
		case 2089:
		case 2094:
		case 2096:
		case 2103:
		case 2109:
			return TRUE;
		}
	}

	if ( g_SkillTree4th.IsTreeSkill(Skill) )	// dump 14058DCFB
	{
		switch ( Skill )
		{
		case 1069:
		case 1071:
		case 1072:
		case 1075:
		case 1076:
		case 1078:
		case 1081:
		case 1083:
		case 1085:
		case 1087:
		case 1088:
		case 1089:
		case 1092:
		case 1094:
		case 1095:
		case 1096:
		case 1098:
		case 1099:
		case 1102:
		case 1103:
		case 1105:
		case 1111:
		case 1112:
		case 1113:
		case 1117:
		case 1118:
		case 1119:
		case 1147:
		case 1148:
		case 1149:
		case 1150:
		case 1155:
		case 1158:
		case 1159:
		case 1160:
		case 1202:
		case 1203:
		case 1211:
		case 1212:
		case 1213:
		case 1214:
		case 1215:
		case 1216:
		case 1217:
		case 1218:
		case 1219:
		case 1220:
		case 1221:
		case 1222:
		case 1223:
		case 1227:
		case 1231:
		case 1232:
		case 1233:
		case 1235:
		case 1236:
		case 1237:
		case 1238:
		case 1239:
		case 1240:
		case 1504:
		case 1505:
		case 1506:
		case 1507:
		case 1508:
			return TRUE;
		}
	}

	if ( g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(Skill) )	// dump 14058DD84
	{
		int iBaseMLS = g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(Skill);

		switch ( iBaseMLS )
		{
		case 326:
		case 327:
		case 328:
		case 329:
		case 330:
		case 331:
		case 332:
		case 333:
		case 336:
		case 337:
		case 339:
		case 340:
		case 342:
		case 343:
		case 344:
		case 346:
		case 356:
		case 360:
		case 363:
		case 378:
		case 379:
		case 380:
		case 381:
		case 382:
		case 383:
		case 384:
		case 385:
		case 386:
		case 387:
		case 388:
		case 389:
		case 391:
		case 392:
		case 393:
		case 403:
		case 404:
		case 406:
		case 411:
		case 413:
		case 414:
		case 415:
		case 416:
		case 417:
		case 418:
		case 419:
		case 420:
		case 424:
		case 425:
		case 426:
		case 427:
		case 428:
		case 429:
		case 430:
		case 431:
		case 432:
		case 433:
		case 441:
		case 454:
		case 455:
		case 456:
		case 458:
		case 459:
		case 460:
		case 461:
		case 462:
		case 463:
		case 466:
		case 468:
		case 469:
		case 470:
		case 472:
		case 479:
		case 480:
		case 481:
		case 482:
		case 483:
		case 484:
		case 486:
		case 487:
		case 488:
		case 489:
		case 490:
		case 491:
		case 492:
		case 493:
		case 494:
		case 495:
		case 496:
		case 497:
		case 508:
		case 509:
		case 510:
		case 511:
		case 512:
		case 514:
		case 516:
		case 518:
		case 519:
		case 520:
		case 521:
		case 523:
		case 524:
		case 539:
		case 551:
		case 552:
		case 554:
		case 555:
		case 556:
		case 558:
		case 559:
		case 560:
		case 561:
		case 562:
		case 563:
		case 564:
		case 565:
		case 566:
		case 567:
		case 575:
		case 577:
		case 632:
		case 633:
		case 642:
		case 661:
		case 662:
		case 687:
		case 688:
		case 690:
		case 691:
		case 692:
		case 693:
		case 695:
		case 696:
		case 697:
		case 698:
		case 699:
		case 700:
		case 701:
		case 703:
		case 706:
		case 744:
		case 745:
		case 748:
		case 749:
		case 750:
		case 751:
		case 772:
		case 773:
		case 774:
		case 775:
		case 776:
		case 777:
		case 778:
		case 779:
		case 780:
		case 781:
		case 782:
		case 787:
		case 788:
		case 794:
		case 801:
		case 802:
		case 807:
		case 809:
		case 811:
		case 812:
		case 820:
		case 821:
		case 822:
		case 823:
		case 824:
		case 825:
		case 826:
		case 835:
		case 836:
		case 843:
		case 844:
		case 846:
		case 847:
		case 848:
		case 849:
		case 855:
		case 856:
		case 876:
		case 877:
		case 878:
		case 879:
		case 880:
		case 881:
		case 882:
		case 894:
		case 896:
		case 900:
		case 901:
		case 903:
		case 904:
		case 905:
		case 906:
		case 911:
		case 916:
		case 919:
		case 920:
		case 921:
		case 923:
		case 928:
		case 929:
		case 930:
			return TRUE;
		}
	}

	switch ( Skill )	// dump 14058DEAA
	{
	case AT_SKILL_FLAME:
	case AT_SKILL_STORM:
	case AT_SKILL_EVIL:
	case AT_SKILL_HELL:
	case AT_SKILL_FLASH:
	case AT_SKILL_BLAST:
	case AT_SKILL_INFERNO:
	case AT_SKILL_MAGICDEFENSE:
	case AT_SKILL_CROSSBOW:
	case AT_SKILL_EXPPOISON:
	case AT_SKILL_EXPICE:
	case AT_SKILL_EXPHELL:
	case AT_SKILL_WHEEL:
	case AT_SKILL_BLOWOFFURY:
	case AT_SKILL_STRIKE:
	case AT_SKILL_KNIGHTSPEAR:
	case AT_SKILL_KNIGHTADDLIFE:
	case AT_SKILL_KNIGHTDINORANT:
	case AT_SKILL_DEVILFIRE:
	case AT_SKILL_ELFHARDEN:
	case AT_SKILL_PENETRATION:
	case AT_SKILL_DEFENSEDOWN:
	case AT_SKILL_SWORD6:
	case AT_SKILL_DARKHORSE_ATTACK:
	case AT_SKILL_ELECTRICSPARK:
	case AT_SKILL_STUN:
	case AT_SKILL_REMOVAL_STUN:
	case AT_SKILL_ADD_MANA:
	case AT_SKILL_INVISIBLE:
	case AT_SKILL_REMOVAL_INVISIBLE:
	case AT_SKILL_REMOVAL_MAGIC:
	case AT_SKILL_BRAND_OF_SKILL:
	case AT_SKILL_FENRIR_ATTACK:
	case AT_SKILL_INFINITY_ARROW:
	case AT_SKILL_FIRESCREAM:
	case AT_SKILL_DRAIN_LIFE:
	case AT_SKILL_CHAIN_LIGHTING:
	case 216:
	case AT_SKILL_DAMAGE_REFLECT:
	case AT_SKILL_SWORD_POWER:
	case AT_SKILL_SLEEP:
	case 220:
	case AT_SKILL_WEAKNESS:
	case AT_SKILL_INNOVATION:
	case AT_SKILL_SAHAMUTT:
	case AT_SKILL_NEIL:
	case AT_SKILL_RAGEUL:
	case AT_SKILL_LIGHTING_SHOCK:
	case AT_SKILL_BLOW_OF_DESTRUCTION:
	case AT_SKILL_MAGIC_CIRCLE:
	case AT_SKILL_SD_RECOVERY:
	case AT_SKILL_FIVE_SHOT:
	case AT_SKILL_FLAME_STRIKE:
	case AT_SKILL_GIGANTIC_STORM:
	case AT_SKILL_BIRDS:
	case AT_SKILL_SUICIDE:
	case 241:
	case 242:
	case 243:
	case 245:
	case 246:
	case 247:
	case AT_SKILL_LARGE_BLOWER:
	case 261:
	case AT_SKILL_CHAIN_DRIVE:
	case AT_SKILL_DARK_SIDE:
	case AT_SKILL_DRAGON_ROAR:
	case AT_SKILL_DRAGON_SLASH:
	case AT_SKILL_REDARMOR_IGNORE:
	case AT_SKILL_FITNESS:
	case AT_SKILL_DSRINCREASE:
	case AT_SKILL_PHOENIX_SHOT:
	case AT_SKILL_SPIN_STEP:
	case AT_SKILL_CIRCLE_SHIELD:
	case AT_SKILL_OBSIDIAN:
	case AT_SKILL_MAGIC_PIN:
	case AT_SKILL_CLASH:
	case AT_SKILL_HARSH_STRIKE:
	case AT_SKILL_SHINING_PEAK:
	case AT_SKILL_BRECHE:
	case 282:
	case 283:
	case 284:
	case 285:
	case 288:
	case 289:
	case 292:
	case 293:
	case 294:
	case 295:
	case 297:
	case AT_SKILL_LORDSILVESTER_SUMMON:
	case 720:
	case 721:
	case 722:
	case 723:
	case 724:
	case 725:
	case 726:
	case 727:
	case 728:
	case 729:
	case 730:
	case 731:
	case 732:
	case 733:
	case 734:
	case 735:
	case 736:
	case 737:
	case 738:
	case 739:
	case 1500:
	case 1501:
	case 1502:
	case 1503:
	case 2001:
	case 2002:
	case 2003:
	case 2004:
	case 2005:
	case 2006:
	case 2012:
	case 2013:
	case 2023:
	case 2025:
	case 2028:
	case 2029:
	case 2030:
	case 2036:
	case 2085:
	case 2090:
	case 2091:
	case 2092:
	case 2093:
	case 2095:
	case 2101:
	case 2102:
	case 2105:
	case 2106:
	case 2107:
	case 2108:
		return TRUE;
	}

	return FALSE;
}



// dump 14058DFC0: a master skill costs SkillGetMana x (1 + 0.5 % per level) rounded (14051FAE0), + the Infinity Arrow cost, + the
// Burst mana increase (effect 108); minus the passive reduction, at least 1. The Season Pass mana mission counts it before the check
int CObjUseSkill::GetUseMana(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	float mana = lpObj->Mana;

	if (lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	if (lpMagic == NULL)
	{
		return 0;
	}

	int iUseMana;

	if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
	{
		iUseMana = (int)floor(MagicDamageC.SkillGetMana(lpMagic->m_Skill) * g_MasterLevelSkillTreeSystem.GetMasterSkillManaIncRate(lpMagic->m_Level) + 0.5);
		iUseMana += this->GetAddUseMana(lpObj, lpMagic);
	}
	else
	{
		iUseMana = this->GetAddUseMana(lpObj, lpMagic) + MagicDamageC.SkillGetMana(lpMagic->m_Skill);
	}

	float DecreaseMana = (float)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_BURST_2) + (float)iUseMana;
	float fDecreaseRate = (lpObj->Class == CLASS_RAGEFIGHTER) ? lpObj->m_PlayerData->m_MPSkillOpt.iMpsDecreaseMana_Monk : lpObj->m_PlayerData->m_MPSkillOpt.iMpsDecreaseMana;

	DecreaseMana = (float)(DecreaseMana - (DecreaseMana * fDecreaseRate) / 100.0);

	if (DecreaseMana < 1.0f)
	{
		DecreaseMana = 1.0f;
	}

	g_SeasonPassMng.MissionProgress(aIndex, SEASONPASS_MISSION_USE_MANA, (int)DecreaseMana);	// dump 14058E0E6: before the mana check

	mana -= DecreaseMana;

	if (mana < 0.0f)
	{
		return -1;
	}

	return (int)mana;
}



// dump 14058E290: in float, a master skill costs SkillGetBP x (1 + 0.5 % per level) rounded like the mana (14051FAE0), + the Haste
// increase % (effect 110), minus the socket AG reduction % (PlayerData+0x428); no set option SetOpDecreaseAG here
int  CObjUseSkill::GetUseBP(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	float bp = (float)lpObj->BP;

	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	if(lpMagic == 0)
	{
		return 0;
	}

	float usingbp = (float)MagicDamageC.SkillGetBP(lpMagic->m_Skill);

	if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
	{
		usingbp = (float)floor(usingbp * g_MasterLevelSkillTreeSystem.GetMasterSkillManaIncRate(lpMagic->m_Level) + 0.5);
	}

	usingbp += (float)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_HASTE_2) * usingbp / 100.0f;

	if (lpObj->m_PlayerData->m_btAGReduceRate != 0)
	{
		usingbp -= (float)lpObj->m_PlayerData->m_btAGReduceRate * usingbp / 100.0f;
	}

	bp -= usingbp;

	if(bp < 0.0f)
	{
		return -1;
	}

	return (int)bp;
}

// S22 (dump CObjUseSkill::UseSkill 14058E3C0 / 14058FBC0): a combo counts once every AntiHack.ini CheckComboDelayTime. With the
// ComboSkill plugin the area UseSkill only marks the next hit (14058E509..14058E573); the target one (bTargetSkill) also returns
// 1 when the CheckComboDelay passes (14058FD91), 0 with the delay check off (14058FDBC), as the dump does
BOOL CObjUseSkill::CheckComboAttack(int aIndex, int iSkill, bool bTargetSkill)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (g_ComboSkill.IsEnable() == true)	// Plugins\\ComboSkill.xml: the combo marks the player for its next hit
	{
		BOOL bCombo = FALSE;

		if (lpObj->Type == OBJ_USER && g_ComboSkill.CheckCombo(aIndex, iSkill) == true)
		{
			if (g_ConfigRead.antihack.EnableCheckComboDelay == true)
			{
				if (GetTickCount64() - lpObj->m_i64ComboTick <= g_ConfigRead.antihack.CheckComboDelayTime)
				{
					return FALSE;
				}

				bCombo = (bTargetSkill == true) ? TRUE : FALSE;
				lpObj->m_i64ComboTick = GetTickCount64();
			}

			lpObj->m_PlayerData->m_bComboSkillHit = true;
		}

		return bCombo;
	}

	if (gComboAttack.CheckCombo(aIndex, iSkill) == 0)
	{
		return FALSE;
	}

	if (g_ConfigRead.antihack.EnableCheckComboDelay == false)
	{
		return TRUE;
	}

	if (GetTickCount64() - lpObj->m_i64ComboTick <= g_ConfigRead.antihack.CheckComboDelayTime)
	{
		return FALSE;
	}

	lpObj->m_i64ComboTick = GetTickCount64();
	return TRUE;
}

// S22 (dump 14058E675..14058E75A in UseSkill 14058E3C0 and 14058FE35..14058FF19 in UseSkill 14058FBC0, the same code inlined
// in both): a skill still in cooldown (CSkillDelay::Check 14063C4E0) only goes on when its ability card / 4th tree enhancement
// 1019 (no cooldown) is above 0, then the SkillList.xml ReqStrength / ReqDexterity against the base stat + master passive
bool CObjUseSkill::CheckSkillUse(LPOBJ lpObj, CMagicInf * lpMagic)
{
	if (lpObj->m_PlayerData->SkillDelay.Check(lpObj->m_Index, lpMagic->m_Skill, lpMagic->m_Level) == FALSE)
	{
		float fNoCooldown = 0.0f;

		if (g_AbilityCard.IsTreeSkill(lpMagic->m_Skill) == true)
		{
			fNoCooldown = g_AbilityCard.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1019);
		}
		else if (g_SkillTree4th.IsTreeSkill(lpMagic->m_Skill) == true)
		{
			fNoCooldown = g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1019);
		}
		else
		{
			return false;
		}

		if (fNoCooldown <= 0.0f)
		{
			return false;
		}
	}

	if (g_CharacterStatInfo.GetAddStat(lpObj, 0, 1) < MagicDamageC.GetRequireStrength(lpMagic->m_Skill))
	{
		return false;
	}

	if (g_CharacterStatInfo.GetAddStat(lpObj, 1, 1) < MagicDamageC.GetRequireDexterity(lpMagic->m_Skill))
	{
		return false;
	}

	return true;
}

void CObjUseSkill::UseSkill(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (LuaPlugin_OnUseDurationSkill(aIndex, aTargetIndex, lpMagic->m_Skill, x, y, dir) != 0)	// Plugins\LuaAPI (dump UseSkill -> 1405A7D80): non-zero blocks
	{
		return;
	}

	if (g_IceWindValley.IsHiddenPlayer(lpObj) == true)	// dump UseSkill
	{
		return;
	}

	if (lpObj->Type == OBJ_USER && this->m_SkillData.BlockDashSkillsWithFenrir == true &&
		lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type == ITEMGET(13,37) && this->IsDashSkill(lpMagic->m_Skill) == true)	// dump 14058E4A0 / 14058FC79
	{
		return;
	}

	int bCombo = this->CheckComboAttack(aIndex, lpMagic->m_Skill);

	if (g_SkillUseTime.CheckSkillTime(lpObj, lpMagic->m_Skill) == false)
	{
		return;
	}

	if (g_ConfigRead.antihack.EnableAttackBlockInSafeZone == TRUE)
	{
		BYTE btAttr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);

		if ((btAttr & 1) == 1)
		{
			if (g_SkillSafeZone.CanUseSkill(lpObj, lpMagic) == false)
			{
				return;
			}
		}
	}

	if (lpObj->Type == OBJ_USER)
	{
		if (this->CheckSkillUse(lpObj, lpMagic) == false)	// dump 14058E675
		{
			return;
		}

		if (lpObj->m_PlayerData->SkillHellFire2State && lpMagic->m_Skill != AT_SKILL_EXPHELL)
		{
			CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, AT_SKILL_EXPHELL);

			if (lpMagic != 0)
			{
				gObjUseSkill.RunningSkill(lpObj->m_Index, 0, lpMagic, 0);
			}

			return;
		}

		else if (lpObj->m_PlayerData->SkillStrengthenHellFire2State && lpMagic->m_Skill != 392)
		{
			CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, 392);

			if (lpMagic != 0)
			{
				gObjUseSkill.RunningSkill(lpObj->m_Index, 0, lpMagic, 0);
			}

			return;
		}
	}

	int usemana = this->GetUseMana(aIndex, lpMagic);

	if (lpMagic->m_Skill == AT_SKILL_DARKHORSE_ATTACK) //season4 add-on
	{
		usemana = gObj[aIndex].Mana;
	}

	if (usemana >= 0)
	{
		int usebp = gObjMagicBPUse(&gObj[aIndex], lpMagic);

		if (usebp >= 0)
		{
			lpObj->UseMagicNumber = lpMagic->m_Skill;
			lpObj->UseMagicTime = GetTickCount();
			lpObj->UseMagicCount = 0;

			lpObj->Mana = usemana;
			lpObj->BP = usebp;

			GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);

			PMSG_DURATION_MAGIC_SEND pMsg;

			PHeadSetBE((PBYTE)&pMsg, S2C_DURATION_MAGIC, sizeof(pMsg));	// S22 - dump 14058E890 (was the 9.5 head 0x1E)
			pMsg.TargetNumberH = SET_NUMBERH(aTargetIndex);
			pMsg.TargetNumberL = SET_NUMBERL(aTargetIndex);

			pMsg.MagicNumberH = SET_NUMBERH(lpMagic->m_Skill);
			pMsg.MagicNumberL = SET_NUMBERL(lpMagic->m_Skill);
			pMsg.X = x;
			pMsg.Y = y;
			pMsg.Dir = dir;
			pMsg.NumberH = SET_NUMBERH(aIndex);
			pMsg.NumberL = SET_NUMBERL(aIndex);

			if (lpObj->Type == OBJ_USER)
			{
				IOCP.DataSend(lpObj->m_Index, (PBYTE)&pMsg, pMsg.h.size);
			}

			if (CC_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
			{
				if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) != FALSE) //Season3 add-on
				{
					int GetSkillID = g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(lpMagic->m_Skill);
					switch (GetSkillID)
					{
					case 356:	//1.01.00
					case 360:
					case 363:
					case 403:
					case 404:
					case 406:
					case 413:
					case 417:
					case 420:
						break;
					default:
						GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
					}
				}
				else
				{
					switch (lpMagic->m_Skill)
					{
					case AT_SKILL_MAGICDEFENSE:
					case AT_SKILL_HEALING:
					case AT_SKILL_DEFENSE:
					case AT_SKILL_ATTACK:
					case AT_SKILL_KNIGHTADDLIFE:
						break;
					default:
						GSProtocol.MsgSendV2(lpObj, (PBYTE)&pMsg, pMsg.h.size);
					}
				}
			}
			else
			{
				GSProtocol.MsgSendV2(lpObj, (PBYTE)&pMsg, pMsg.h.size);
			}
		}

		if (this->RunningSkillInstance(aIndex, lpMagic, x, y, dir, TargetPos, aTargetIndex) == true)	// dump 14058EB45
		{
			return;
		}

		if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == true)
		{
			g_MasterLevelSkillTreeSystem.RunningSkill_MLS(lpObj, aTargetIndex, lpMagic, bCombo, x, y, TargetPos, dir);
			return;
		}

		if (g_SkillTree4th.RunningSkill(aIndex, aTargetIndex, lpMagic, bCombo, x, y, TargetPos, dir) == true)	// dump 140089980
		{
			return;
		}

		if (g_AbilityCard.RunningSkill(aIndex, aTargetIndex, lpMagic, bCombo, x, y, TargetPos, dir) == true)	// dump 140289800
		{
			return;
		}

		if (this->RunningSkillClass(aIndex, lpMagic, x, y, dir, TargetPos, aTargetIndex, bCombo) == true)
		{
			return;
		}

		if (lpMagic->m_Skill == AT_SKILL_SWORD6)
		{
			this->SkillPowerSlash(aIndex, lpMagic, x, y, dir, TargetPos, aTargetIndex);
		}

		if (lpMagic->m_Skill == AT_SKILL_EXPPOISON)
		{
			if (lpObj->Class == 561 || lpObj->Class == 921)	// Medusa (dump 14058EC72)
			{
				this->SkillDeathPoisonForMedusa(aIndex, lpMagic, x, y, aTargetIndex);
			}

			else
			{
				this->SkillDeathPoison(aIndex, lpMagic, x, y, dir, TargetPos, aTargetIndex);
			}
		}
		else if (lpMagic->m_Skill == AT_SKILL_EVIL && (lpObj->Class == 561 || lpObj->Class == 921))	// dump 14058EF13
		{
			this->SkillEvilSpiritForMedusa(aIndex, aTargetIndex, lpMagic);
		}
		else if (lpMagic->m_Skill == AT_SKILL_SAHAMUTT || lpMagic->m_Skill == AT_SKILL_NEIL)
		{
			this->SkillBookExplosion(aIndex, lpMagic, x, y, aTargetIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_EXPICE)
		{
			this->SkillSuddenIce(aIndex, lpMagic, x, y, dir, TargetPos, aTargetIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_BLOWOFFURY)
		{
			this->SkillBlowOfFury(aIndex, lpMagic, x, y, dir, TargetPos, aTargetIndex, bCombo);
		}
		else if (lpMagic->m_Skill == AT_SKILL_WHEEL)
		{
			this->SkillWheel(aIndex, lpMagic, aTargetIndex, bCombo);
		}
		else if (lpMagic->m_Skill == AT_SKILL_ELECTRICSPARK)
		{
			this->SkillElectricSpark(aIndex, lpMagic, x, y, dir, TargetPos, aTargetIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_DARKHORSE_ATTACK)
		{
			this->SkillDarkHorseAttack(lpObj->m_Index, aTargetIndex, lpMagic);
		}
		else if (lpMagic->m_Skill == AT_SKILL_STUN)
		{
			this->SkillStun(aIndex, aTargetIndex, lpMagic, x, y, dir, TargetPos);
		}
		else if (lpMagic->m_Skill == AT_SKILL_FENRIR_ATTACK)
		{
			this->SkillFenrirAttack(aIndex, aTargetIndex, lpMagic);
		}
		else if (lpMagic->m_Skill == AT_SKILL_DRAIN_LIFE)
		{
			this->SkillDrainLife(aIndex, lpMagic, aTargetIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_WEAKNESS || lpMagic->m_Skill == AT_SKILL_INNOVATION)
		{
			this->SkillSummonerField(aIndex, lpMagic);	// dump 140597C90 / 140597FA0
		}
		else if (lpMagic->m_Skill == AT_SKILL_CHAIN_LIGHTING)
		{
			this->SkillChainLighting(aIndex, lpMagic, aTargetIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_BLOW_OF_DESTRUCTION)
		{
			this->SkillBlowOfDestruction(aIndex, lpMagic, x, y, aTargetIndex, bCombo);
		}
		else if (lpMagic->m_Skill == AT_SKILL_RAGEUL)
		{
			this->NewSkillProc(aIndex, lpMagic, x, y, aTargetIndex, 59, 0);
		}
		else if (lpMagic->m_Skill == AT_SKILL_LIGHTING_SHOCK)
		{
			this->SkillLightingShock(aIndex, lpMagic, aTargetIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_GIGANTIC_STORM)
		{
			this->SkillGiganticStorm(aIndex, lpMagic, x, y, aTargetIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_FLAME_STRIKE)
		{
			this->SkillFlameStrike(aIndex, lpMagic, TargetPos, aTargetIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_BIRDS)
		{
			this->SkillBirds(aIndex, lpMagic, TargetPos, aTargetIndex);
		}

		else if (lpMagic->m_Skill == AT_SKILL_FIVE_SHOT)
		{
			this->SkillFiveShot(aIndex, lpMagic, TargetPos, aTargetIndex);
		}

		else if (lpMagic->m_Skill == AT_SKILL_SUICIDE)
		{
			g_DoppelGanger.SelfExplosion(aIndex, lpMagic, aTargetIndex);
		}

		else if (lpMagic->m_Skill == AT_SKILL_LORDSILVESTER_SUMMON)
		{
			this->SkillSummonForLordSilvester(aIndex, aTargetIndex, lpMagic);
		}

		else if (lpMagic->m_Skill == AT_SKILL_DRAGON_ROAR)
		{
			if (ObjectMaxRange(aTargetIndex) == FALSE)
			{
				g_Log.Add("[InvalidTargetIndex][CObjUseSkill.UseSkill][AT_SKILL_DRAGON_ROAR] Index :%d , AccountID : %s ", aIndex, gObj[aIndex].AccountID);
				return;
			}

			this->SkillAreaMonsterAttack(aIndex, lpMagic, gObj[aTargetIndex].X, gObj[aTargetIndex].Y, aTargetIndex, 0, FALSE);
		}

		else if (lpMagic->m_Skill == AT_SKILL_DARK_SIDE)
		{
			this->SkillDarkSide(aIndex, aTargetIndex, lpMagic);
		}

		else if (lpMagic->m_Skill == AT_SKILL_PHOENIX_SHOT)
		{
			if (ObjectMaxRange(aTargetIndex) == FALSE)
			{
				g_Log.Add("[InvalidTargetIndex][CObjUseSkill.UseSkill][AT_SKILL_PHOENIXSHOT] Index :%d , AccountID : %s ", aIndex, gObj[aIndex].AccountID);
				return;
			}

			this->SkillAreaMonsterAttack(aIndex, lpMagic, gObj[aTargetIndex].X, gObj[aTargetIndex].Y, aTargetIndex, 0, FALSE);
		}

	}
}



void CObjUseSkill::UseSkill(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];
	BOOL bCombo = FALSE;

	if (LuaPlugin_OnUseNormalSkill(aIndex, aTargetIndex, lpMagic->m_Skill) != 0)	// Plugins\LuaAPI (dump 14058FBC0 -> 1405A7FC0): non-zero blocks
	{
		return;
	}

	if (g_IceWindValley.IsHiddenPlayer(lpObj) == true)	// dump 14058FBC0
	{
		return;
	}

	if (lpObj->Type == OBJ_USER && this->m_SkillData.BlockDashSkillsWithFenrir == true &&
		lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type == ITEMGET(13,37) && this->IsDashSkill(lpMagic->m_Skill) == true)	// dump 14058E4A0 / 14058FC79
	{
		return;
	}

	if ( g_SkillUseTime.CheckSkillTime(lpObj, lpMagic->m_Skill) == false )
	{
		return;
	}

	if (g_ConfigRead.antihack.EnableAttackBlockInSafeZone == TRUE)
	{
		BYTE btAttr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);

		if ((btAttr & 1) == 1)
		{
			if (g_SkillSafeZone.CanUseSkill(lpObj, lpMagic) == false)
			{
				return;
			}
		}
	}

	bCombo = this->CheckComboAttack(aIndex, lpMagic->m_Skill, true);	// dump 14058FD26

	if (lpObj->Type == OBJ_USER)
	{
		if (this->CheckSkillUse(lpObj, lpMagic) == false)	// dump 14058FE35
		{
			return;
		}

		if (lpObj->m_PlayerData->SkillHellFire2State && lpMagic->m_Skill != AT_SKILL_EXPHELL)
		{
			CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, AT_SKILL_EXPHELL);

			if (lpMagic != 0)
			{
				gObjUseSkill.RunningSkill(lpObj->m_Index, 0, lpMagic, 0);
			}

			return;
		}

		else if (lpObj->m_PlayerData->SkillStrengthenHellFire2State && lpMagic->m_Skill != 392)
		{
			CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, 392);

			if (lpMagic != 0)
			{
				gObjUseSkill.RunningSkill(lpObj->m_Index, 0, lpMagic, 0);
			}

			return;
		}
	}

	if(lpMagic->m_Skill == AT_SKILL_EXPHELL && aTargetIndex != 58)
	{
		this->RunningSkill(aIndex,aTargetIndex,lpMagic,bCombo);
		lpObj->UseMagicNumber = lpMagic->m_Skill;
		lpObj->UseMagicTime = GetTickCount();
		lpObj->UseMagicCount = 0;
		return;
	}

	if (lpMagic->m_Skill == 392 && aTargetIndex != 395)
	{
		this->RunningSkill(aIndex, aTargetIndex, lpMagic, bCombo);
		lpObj->UseMagicNumber = lpMagic->m_Skill;
		lpObj->UseMagicTime = GetTickCount();
		lpObj->UseMagicCount = 0;
		return;
	}

	int usemana = this->GetUseMana(aIndex,lpMagic);

	if(usemana >= 0)
	{
		int usebp = this->GetUseBP(aIndex,lpMagic);

		if(usebp >= 0)
		{
			if(this->RunningSkill(aIndex,aTargetIndex,lpMagic,bCombo)==1)
			{
				lpObj->UseMagicNumber = lpMagic->m_Skill;
				lpObj->UseMagicTime = GetTickCount();
				lpObj->UseMagicCount = 0;

				lpObj->Mana = usemana;
				lpObj->BP = usebp;

				GSProtocol.GCManaSend(aIndex,lpObj->Mana,0xFF,0,lpObj->BP);
			}
		}
	}
}



// S22 - dump 14059C480 / 14059C510 / 14059C6B0: Immune I (720, buff 243: no elemental damage dealt), Immune II (721, removes the
// debuffs and gives buff 244) and Berserker I (722, buff 245: elemental attack and attack rate x1.5), for the Radiance rank 4 / 5
// option value seconds, only while the pentagram still has that option
void CObjUseSkill::SkillRadiance(LPOBJ lpObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PENTAGRAM_ERRTEL_RANK * lpRank4 = &lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_RADIANCE][3];
	PENTAGRAM_ERRTEL_RANK * lpRank5 = &lpObj->m_PlayerData->m_PentagramOptions.m_Errtel[ERRTEL_RADIANCE][4];

	if (iSkill == 720 && lpRank4->iOptionNum == 1)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_IMMUNE_I, 0, 0, 0, 0, lpRank4->iValue);
	}
	else if (iSkill == 721 && lpRank4->iOptionNum == 2)
	{
		// every debuff but 62, 63, 64, 83, 84, 85, 102, 103, 104, 120 and 187
		for (int i = MAX_BUFFEFFECT - 1; i >= 0; i--)
		{
			int iBuff = lpObj->m_BuffEffectList[i].BuffIndex;
			LPBUFF_EFFECT_DATE lpBuffData = g_BuffScript.GetBuffData(iBuff);

			if (lpBuffData == NULL || lpBuffData->BuffType != BUFFEFFECT_TYPE_NEGATIVE || iBuff == 62 || iBuff == 187)
			{
				continue;
			}

			if (iBuff >= 63 && iBuff <= 120 && ((0x200380000700003ULL >> (iBuff - 63)) & 1) != 0)
			{
				continue;
			}

			gObjRemoveBuffEffect(lpObj, iBuff);
		}

		gObjAddBuffEffect(lpObj, BUFFTYPE_IMMUNE_II, 0, 0, 0, 0, lpRank4->iValue);
	}
	else if (iSkill == 722 && lpRank5->iOptionNum == 1)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_WIDENED_I, 0, 0, 0, 0, lpRank5->iValue);
	}
	else
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, iSkill, lpObj->m_Index, TRUE);
}


// dump 140590240: the instance, master (RunningSkill_MLS), 4th tree and ability card skills return their own result; every case
// of the switch returns 1 (single exit 140590C3B), so UseSkill charges the mana / BP even when the skill function fails. The dump
// has no Dark Side target list check (DarkSideTarget / DarkSideCount) here nor in UseSkill 14058FBC0: 263 is one more cast
// S22 IGC.GameServer_R_dump.exe sub_140590240; blocking18 deadline at14059044D..140590466 uses GetTickCount64()+4000.
// Local SDK bindings validate actor/optional target before access; targetless casts still dispatch, and direct attacks require a target. Existing callback/return contract is preserved.
BOOL CObjUseSkill::RunningSkill(int aIndex, int aTargetIndex, CMagicInf* lpMagic, BOOL bCombo)
{
	if (ObjectMaxRange(aIndex) == FALSE || lpMagic == NULL)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData == NULL)
	{
		return FALSE;
	}

	LPOBJ lpTarget = NULL;

	if (ObjectMaxRange(aTargetIndex) != FALSE)
	{
		lpTarget = &gObj[aTargetIndex];
	}

	WORD MagicNumber = lpMagic->m_Skill;

	lpObj->m_SkillNumber = MagicNumber;

	// dump 1405902B4: the Ice Wind Valley hiding stays (PMoveProc 1405F35BF). The dump reads PlayerData without the type check;
	// only users have it here, so a monster with the buff loses it as before
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == TRUE && (lpObj->Authority & 0x20) != 0x20 &&
		(lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bIceWindHidden == false))
	{
		this->RemoveCloakingEffect(lpObj->m_Index);
	}

	// dump 1405902C4 passes x, y = 0: Unleash Marvel / Illusion Avatar sent with a target would check the attribute of (0, 0) and
	// summon there (14048D616, 14048F700); corrected to the caster spot, the area path keeps its x, y
	if (this->RunningSkillInstance(aIndex, lpMagic, (BYTE)lpObj->X, (BYTE)lpObj->Y, 0, 0, aTargetIndex) == true) // dump 1405902F0
	{
		return TRUE;
	}

	if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill))
	{
		return g_MasterLevelSkillTreeSystem.RunningSkill_MLS(lpObj, aTargetIndex, lpMagic, bCombo, 0, 0, 0, 0xFF);
	}

	if (g_SkillTree4th.RunningSkill(aIndex, aTargetIndex, lpMagic, bCombo, 0, 0, 0, 0) == true) // dump 140590240
	{
		return TRUE;
	}

	if (g_AbilityCard.RunningSkill(aIndex, aTargetIndex, lpMagic, bCombo, 0, 0, 0, 0) == true)
	{
		return TRUE;
	}

	if (lpMagic->m_Skill >= 720 && lpMagic->m_Skill <= 722) // skills of the Radiance errtel (dump 14059C480 / 14059C510 / 14059C6B0)
	{
		this->SkillRadiance(lpObj, lpMagic->m_Skill);
		return TRUE;
	}

	switch (MagicNumber)
	{
		case AT_SKILL_BLOCKING: // dump 14059040D: any shield (kind B 15) with the skill option, not the 9.5 ITEMGET(6,4).. range
			if (lpObj->pInventory[1].IsItem() == 1)
			{
				if (GetItemKindB(lpObj->pInventory[1].m_Type) == ITEM_KIND_B_SHIELD)
				{
					if (lpObj->pInventory[1].m_Option1 != 0)
					{
						lpObj->m_SkillTime = GetTickCount64() + 4000;
						GSProtocol.GCActionSend(lpObj, 18, lpObj->m_Index, aTargetIndex);
					}
				}
			}
			break;
		case AT_SKILL_FLAME: // dump 140590240: 5 goes straight to the exit, Flame hits only by its duration / BeAttack handlers
			break;
		case AT_SKILL_POISON:
		case AT_SKILL_METEO:
		case AT_SKILL_THUNDER:
		case AT_SKILL_FIREBALL:
		case AT_SKILL_SLOW:
		case AT_SKILL_ENERGYBALL:
		case AT_SKILL_SWORD1:
		case AT_SKILL_SWORD2:
		case AT_SKILL_SWORD3:
		case AT_SKILL_SWORD4:
		case AT_SKILL_SWORD5:
		case AT_SKILL_CROSSBOW:
		case AT_SKILL_BOW:
		case AT_SKILL_WHEEL:
		case AT_SKILL_BLOWOFFURY:
		case AT_SKILL_KNIGHTSPEAR:
		case AT_SKILL_PENETRATION:
		case AT_SKILL_SWORD6:
			if (lpTarget != NULL)
			{
				gObjAttack(lpObj, lpTarget, lpMagic, 1, 0, 0, 0, 0, 0);
			}
			break;
		case AT_SKILL_HEALING:
			this->SkillHealing(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_MAGICDEFENSE:
			this->WizardMagicDefense(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_KNIGHTADDLIFE:
			this->KnightSkillAddLife(aIndex, lpMagic);
			break;
		case AT_SKILL_DEFENSE:
			this->SkillDefense(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_ATTACK:
			this->SkillAttack(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_SWORD_POWER:
			this->SkillSwordPower(aIndex, lpMagic, aTargetIndex);
			break;

		case AT_SKILL_CALLMON1:
			this->SkillMonsterCall(lpObj->m_Index, 26, lpObj->X - 1, lpObj->Y + 1);
			break;
		case AT_SKILL_CALLMON2:
			this->SkillMonsterCall(lpObj->m_Index, 32, lpObj->X - 1, lpObj->Y + 1);
			break;
		case AT_SKILL_CALLMON3:
			this->SkillMonsterCall(lpObj->m_Index, 21, lpObj->X - 1, lpObj->Y + 1);
			break;
		case AT_SKILL_CALLMON4:
			this->SkillMonsterCall(lpObj->m_Index, 20, lpObj->X - 1, lpObj->Y + 1);
			break;
		case AT_SKILL_CALLMON5:
			this->SkillMonsterCall(lpObj->m_Index, 10, lpObj->X - 1, lpObj->Y + 1);
			break;
		case AT_SKILL_CALLMON6:
			this->SkillMonsterCall(lpObj->m_Index, 150, lpObj->X - 1, lpObj->Y + 1);
			break;
		case AT_SKILL_CALLMON7:
			this->SkillMonsterCall(lpObj->m_Index, 151, lpObj->X - 1, lpObj->Y + 1);
			break;

		case AT_SKILL_EXPHELL:
			this->SkillHellFire2(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_STRIKE:
			this->SkillKnightBlow(lpObj->m_Index, aTargetIndex, lpMagic, bCombo);
			break;

		case AT_SKILL_SPEAR:
			this->SkillSpear(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_FIREBURST:
			this->SkillFireBurst(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_DARKHORSE_ATTACK:
			this->SkillDarkHorseAttack(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_RECALL_PARTY:
			this->SkillRecallParty(aIndex, lpMagic->m_Level);
			break;
		case AT_SKILL_ADD_CRITICALDAMAGE:
			this->SkillAddCriticalDamage(aIndex, lpMagic->m_Level, lpMagic);
			break;

		case AT_SKILL_DEFENSEDOWN:
			this->MaGumSkillDefenseDown(lpObj->m_Index, aTargetIndex, 1);
			break;

		case AT_SKILL_SUMMON:
			this->SkillSummon(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_IMMUNE_TO_MAGIC:
			this->SkillImmuneToMagic(lpObj->m_Index, lpMagic);
			break;
		case AT_SKILL_IMMUNE_TO_HARM:
			this->SkillImmuneToHarm(lpObj->m_Index, lpMagic);
			break;
		case AT_SKILL_RUSH:
			this->SkillKnightRush(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_JAVALIN:
			this->SkillWizardJavalin(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_DEEPIMPACT:
			this->SkillElfRush(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_ONE_FLASH:
			this->SkillMagumOneFlash(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_DEATH_CANNON:
			this->SkillMagumDeathCannon(lpObj->m_Index, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_SPACE_SPLIT:
			this->SkillDarklordSpaceSplit(lpObj->m_Index, aTargetIndex, lpMagic);
			break;

		case AT_SKILL_BRAND_OF_SKILL:
			this->SkillBrandOfSkill(aIndex, aTargetIndex, lpMagic);
			break;

		case AT_SKILL_REMOVAL_STUN:
			this->SkillRemoveStun(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_ADD_MANA:
			this->SkillAddMana(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_INVISIBLE:
			this->SkillCloaking(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_REMOVAL_INVISIBLE:
			this->SkillRemoveCloaking(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_REMOVAL_MAGIC:
			this->SkillRemoveMagic(aIndex, aTargetIndex, lpMagic);
			break;

		case AT_SKILL_INFINITY_ARROW:
			this->SkillInfinityArrow(aIndex, aTargetIndex, lpMagic);
			break;

		case AT_SKILL_SLEEP:
			this->SkillSummonerSleep(aIndex, aTargetIndex, lpMagic);
			break;
		case 220:
			this->SkillBlind(aIndex, aTargetIndex, lpMagic);
			break; // Blind (dump 1405979A0); 220 is not in the S22 SkillList.xml
		case AT_SKILL_DAMAGE_REFLECT:
			this->SkillDamageReflect(aIndex, lpMagic, aTargetIndex);
			break;
		case AT_SKILL_MAGIC_CIRCLE:
			this->SkillMagicCircle(aIndex, aTargetIndex, lpMagic);
			break;
		case AT_SKILL_SD_RECOVERY:
			this->SkillShieldRefill(aIndex, lpMagic, aTargetIndex);
			break;

		case AT_SKILL_LARGE_BLOWER:
		case AT_SKILL_UPPER_BEAST:
		case AT_SKILL_CHAIN_DRIVE:
		case AT_SKILL_DARK_SIDE:
			this->SkillMonkBarrageJustOneTarget(aIndex, lpMagic, aTargetIndex); // dump 14059081E
			break;

		case AT_SKILL_REDARMOR_IGNORE:
			this->SkillMonkBuff(aIndex, lpMagic);
			break;

		case AT_SKILL_FITNESS:
		case AT_SKILL_DSRINCREASE:
			this->SkillMonkBuffApplyParty(aIndex, lpMagic);
			break;

		case AT_SKILL_SPIN_STEP:
			this->SkillSpinStep(aIndex, aTargetIndex, lpMagic);
			break;

		case AT_SKILL_HARSH_STRIKE:
			this->SkillBarrageOneTarget(aIndex, lpMagic, aTargetIndex, FALSE); // dump 1405908F6
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			break;

		case AT_SKILL_MAGIC_PIN:
			this->SkillMagicPin(lpObj, lpMagic, aTargetIndex); // dump 1405908CB
			break;

		case AT_SKILL_CLASH:
			this->SkillClash(aIndex, aTargetIndex, lpMagic); // dump 1405908E1
			break;

		case AT_SKILL_CHARGE:
			this->SkillCharge(aIndex, lpMagic, aTargetIndex); // dump 140590889
			break;

		// dump 1405909FE..140590B68: the errtel skills 723..739 used on a target run their own function here too (the area path goes
		// by RunningSkillClass); the target path has no direction, the dump passes 0xFF
		case 723:
			this->SkillFireBlow(aIndex, lpMagic, aTargetIndex, bCombo);
			break;

		case 724:
		case 734:
			this->SkillMeteorStrike(aIndex, lpMagic, aTargetIndex);
			break;

		case 725:
			this->SkillMeteorStorm(aIndex, lpMagic, aTargetIndex);
			break;

		case 726:
			this->SkillSoulSeeker(aIndex, lpMagic, aTargetIndex, 0xFF);
			break;

		case 727:
			this->SkillFocusShot(aIndex, lpMagic, aTargetIndex);
			break;

		case 728:
			this->SkillAreaCircle6(aIndex, lpMagic, aTargetIndex);
			break;

		case 729:
		case 730:
		case 738:
			this->SkillBeast(aIndex, lpMagic, aTargetIndex);
			break;

		case 731:
			this->SkillBlood(aIndex, lpMagic, aTargetIndex, 0xFF, true);
			break;

		case 732:
			this->SkillBlood(aIndex, lpMagic, aTargetIndex, 0xFF, false);
			break;

		case 733:
			this->SkillDarkBlast(aIndex, lpMagic, aTargetIndex);
			break;

		case 735:
			this->SkillDirectionalLine(aIndex, lpMagic, aTargetIndex, 0xFF);
			break;

		case 736:
			this->SkillAreaCone(aIndex, lpMagic, aTargetIndex);
			break;

		case 737:
			this->SkillWindSoul(aIndex, lpMagic, aTargetIndex);
			break;

		case 739:
			this->SkillDarkPhoenixShot(aIndex, lpMagic, aTargetIndex);
			break;

		case 740:
			this->SkillArchangelWill(aIndex); // Archangel's Will (dump 140590B7D)
			break;

		case 1503:
			this->SkillSolidProtection(aIndex, lpMagic); // dump 140590BC9
			break;

		case AT_SKILL_SHINING_PEAK:
			this->SkillShiningPeak(aIndex, lpMagic, aTargetIndex); // dump 140590240
			break;

		case 282:
			this->SkillSpiritHook(aIndex, lpMagic, aTargetIndex, 0xFF);
			break;

		case 286:
			this->SkillBurst(aIndex, lpMagic);
			break;

		case 287:
			this->SkillHaste(aIndex, lpMagic);
			break;

		case 289:
			this->SkillDarkness(aIndex, lpMagic);
			break;

		case 1500:
			this->SkillSwordsFury(aIndex, lpMagic); // dump 1405A2BD0
			break;

		case 1502:
			this->SkillStrongBelief(aIndex, lpMagic); // dump 1405A2D10
			break;

		case 295:
			this->SkillDetection(aIndex, lpMagic);
			break;

		case AT_SKILL_OBSIDIAN:
			this->SkillObsidian(aIndex, lpMagic);
			break;

		case AT_SKILL_WRATH:
			this->SkillWrath(aIndex, lpMagic);
			break;

		case AT_SKILL_CIRCLE_SHIELD:
			this->SkillCircleShield(aIndex, lpMagic);
			break;

		case 2097: // Crown Force (dump 1405A43D0)
			this->SkillCrownForce(aIndex, lpMagic);
			break;

		case 2098: // Divine Force (dump 1405A4920)
		case 2099: // Divine Aura (dump 1405A4DE0)
			this->SkillDivineBuff(aIndex, lpMagic);
			break;

		case 2100: // Battle Glory (dump 1405A42B0)
			this->SkillBattleGlory(aIndex, lpMagic);
			break;

		default:
			if (lpTarget != NULL)
			{
				gObjAttack(lpObj, lpTarget, lpMagic, 1, 0, 0, bCombo, 0, 0);
			}
			break; // dump 140590C00: the combo flag goes on
	}

	return true;
}



// 55 Fire Slash (dump 140590EE0): within the skill distance, not a friendly target, 45 % chance, target outside the safe zone
void CObjUseSkill::MaGumSkillDefenseDown(int aIndex, int aTargetIndex, int skill_level)
{
	int skillSuccess = 1;
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpObj->Type == OBJ_USER && lpObj->Class != CLASS_MAGUMSA)
	{
		return;
	}

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	if (this->CalDistance(lpObj->X, lpObj->Y, lpTargetObj->X, lpTargetObj->Y) >= MagicDamageC.GetSkillDistance(AT_SKILL_DEFENSEDOWN))
	{
		return;
	}

	if (this->IsFriendlyTarget(lpObj, lpTargetObj) == true)
	{
		return;
	}

	if (retCalcSkillResistance(lpTargetObj, TRUE) == FALSE)
	{
		return;
	}

	if ((MapC[lpTargetObj->MapNumber].GetAttr(lpTargetObj->X, lpTargetObj->Y) & 1) != 0)
	{
		return;
	}

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_DEFENSE_POWER_DEC, EFFECTTYPE_DECREASE_DEFENSE, 10, 0, 0, 10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_DEFENSEDOWN, lpTargetObj->m_Index, skillSuccess);
}



void CObjUseSkill::KnightSkillAddLife(int aIndex, CMagicInf * lpMagic)
{
	int skillSuccess = true;
	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER && lpObj->m_RecallMon == -1)
	{
		return;
	}

	if((lpObj->Type == OBJ_USER) && (lpObj->Class != CLASS_KNIGHT && lpObj->Class != CLASS_MAGUMSA && lpObj->m_PlayerData->ISBOT == false))
	{
		return;
	}

	if(lpObj->Level < MagicDamageC.GetSkillLevel(lpMagic->m_Skill))	// dump 1405910A1: ReqLevel of SkillList.xml
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,503));
		return;
	}

	int number;
	int partynum = 0;
	int totallevel = 0;
	int partycount;
	int dis;
	float skillbonus = 0;

	int ApplyPartyIndex[MAX_USER_IN_PARTY];

	int viewplayer = 0;
	int viewpercent = 0;

	LPOBJ lpPartyObj;

	memset(ApplyPartyIndex,-1,sizeof(ApplyPartyIndex));

	partynum = lpObj->PartyNumber;

	if(partynum != -1)
	{
		partycount = gParty.m_PartyS[partynum].Count;

		for(int n = 0; n < MAX_USER_IN_PARTY; n++)
		{
			number = gParty.m_PartyS[partynum].Number[n];

			if(number >= 0)
			{
				lpPartyObj = &gObj[number];

				if(lpObj->MapNumber == lpPartyObj->MapNumber)
				{
					dis = gObjCalDistance(lpObj,&gObj[number]);

					if(dis < 10)
					{
						ApplyPartyIndex[n] = lpPartyObj->m_Index;
						viewplayer++;
					}
				}
			}
		}
	}

	if(viewplayer > 1)
	{
		if(viewplayer == 2)
		{
			viewpercent = 1;
		}
		else if(viewplayer == 3)
		{
			viewpercent = 2;
		}
		else if(viewplayer == 4)
		{
			viewpercent = 3;
		}
		else
		{
			viewpercent = 4;
		}
	}

	double iaddLifepower = 0.0;
	int iLifeTime = 0;
	int iaddlife = 0;

	// SwellLife(oPlayer, oTarget, PartyBonus) -> SkillEffect, SkillTime
	g_LuaSkill.Call(lpObj->Class, "SwellLife", "uui>di", lpObj, lpObj, viewpercent, &iaddLifepower, &iLifeTime);

	if(lpObj->Type == OBJ_USER && partynum == -1 && lpObj->m_PlayerData->ISBOT == false)
	{
		iaddlife = int(lpObj->MaxLife) * iaddLifepower / 100;

		if(iaddlife > 3000000)
		{
			iaddlife = 3000000;
		}
		
		gObjAddBuffEffect(lpObj, BUFFTYPE_HP_INC, EFFECTTYPE_HP, iaddlife, 0, 0, iLifeTime);
		GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,lpObj->m_Index,skillSuccess);
		gObjCalCharacter.CalcCharacter(lpObj->m_Index);
	}

	else if ( lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == true)
	{
		iaddlife = (gObj[lpObj->BuffPlayerIndex].MaxLife) * (iaddLifepower+100) / 100;

		if(iaddlife > 3000000)
		{
			iaddlife = 3000000;
		}

		iLifeTime = g_BotSystem.GetSkillTime(lpObj->m_Index, lpMagic->m_Skill);

		gObjAddBuffEffect(&gObj[lpObj->BuffPlayerIndex], BUFFTYPE_HP_INC, EFFECTTYPE_HP, iaddlife, 0, 0, iLifeTime);
		GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,lpObj->m_Index,skillSuccess);
		gObjCalCharacter.CalcCharacter(lpObj->BuffPlayerIndex);
	}
	else
	{
		for(int n = 0; n < MAX_USER_IN_PARTY; n++)
		{
			if(ApplyPartyIndex[n]!= -1)
			{
				lpPartyObj = &gObj[ApplyPartyIndex[n]];

				iaddlife = lpPartyObj->MaxLife * iaddLifepower / 100;

				gObjAddBuffEffect(lpPartyObj, BUFFTYPE_HP_INC, EFFECTTYPE_HP, iaddlife, 0, 0, iLifeTime);
				GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,lpPartyObj->m_Index,skillSuccess);
				gObjCalCharacter.CalcCharacter(ApplyPartyIndex[n]);
			}
		}
	}
}



void CObjUseSkill::WizardMagicDefense(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	int skillSuccess = true;
	double skillInc = 0.0;
	int skillTime = 0;
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if(lpObj->Type != OBJ_USER && lpObj->m_RecallMon== -1)
	{
		return;
	}

	if(lpObj->Class != CLASS_WIZARD && lpObj->Class != CLASS_MAGUMSA && lpObj->m_PlayerData->ISBOT == false)
	{
		return;
	}

	if(lpObj->PartyNumber != lpTargetObj->PartyNumber && lpObj->m_PlayerData->ISBOT == false)
	{
		return;
	}

	// SoulBarrier(oPlayer, oTarget) -> SkillEffect, SkillTime
	g_LuaSkill.Call(lpObj->Class, "SoulBarrier", "uu>di", lpObj, &gObj[aTargetIndex], &skillInc, &skillTime);

	if(gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC) == true)
	{
		gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC);
	}

	if(gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC_STR) == true)
	{
		gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC_STR);
	}

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_MELEE_DEFENSE_INC, EFFECTTYPE_IMPROVE_MELEE_DEFENSE, skillInc, EFFECTTYPE_MELEE_DEFENSE_DOWN_MANA, 20, skillTime);

	GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,lpTargetObj->m_Index,skillSuccess);
}

void CObjUseSkill::SkillDefense(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	int skillSuccess = true;
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if(lpTargetObj->Type != OBJ_USER && lpTargetObj->m_RecallMon == -1)
	{
		return;
	}

	if(lpObj->Class != CLASS_ELF && lpObj->m_PlayerData->ISBOT == false)
	{
		return;
	}

	if ((CC_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL) && lpObj->m_Index != lpTargetObj->m_Index)
	{
		return;
	}

	double skill_defense = 0.0;
	double skill_time = 0.0;

	// GreaterDefense(oPlayer, oTarget) -> SkillEffect, SkillTime
	g_LuaSkill.Call(lpObj->Class, "GreaterDefense", "uu>dd", lpObj, lpTargetObj, &skill_defense, &skill_time);

	if(lpTargetObj->Class == CLASS_KNIGHT)
	{
		skill_defense += skill_defense/10.0f;
	}

	if ( lpObj->m_PlayerData->ISBOT == true )
	{
		skill_time = g_BotSystem.GetSkillTime(aIndex, lpMagic->m_Skill);
	}

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_DEFENSE_POWER_INC, EFFECTTYPE_IMPROVE_DEFENSE, skill_defense, 0, 0, skill_time);

	for(int n = 0; n < MAX_VIEWPORT; n++)
	{
		if(lpObj->VpPlayer2[n].type == OBJ_MONSTER && lpObj->VpPlayer2[n].state != 0)
		{
			LPOBJ lpMonster = &gObj[lpObj->VpPlayer2[n].number];
			if(lpMonster->m_iCurrentAI != 0)
			{
				lpMonster->m_Agro->IncAgro(lpObj->m_Index,int(skill_defense)/10);
			}
		}
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_DEFENSE,lpTargetObj->m_Index,skillSuccess);
}

void CObjUseSkill::SkillAttack(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	int skillSuccess = true;
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if(lpTargetObj->Type != OBJ_USER && lpTargetObj->m_RecallMon == -1)
	{
		return;
	}

	if(lpObj->Class != CLASS_ELF && lpObj->m_PlayerData->ISBOT == false)
	{
		return;
	}

	if ((CC_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL) && lpObj->m_Index != lpTargetObj->m_Index)
	{
		return;
	}
	
	double skill_attack = 0.0;
	double skill_time = 0.0;

	// GreaterDamage(oPlayer, oTarget) -> SkillEffect, SkillTime
	g_LuaSkill.Call(lpObj->Class, "GreaterDamage", "uu>dd", lpObj, lpTargetObj, &skill_attack, &skill_time);

	if(lpTargetObj->Class == CLASS_KNIGHT)
	{
		skill_attack += skill_attack/10.0f;
	}

	if ( lpObj->m_PlayerData->ISBOT == true )
	{
		skill_time = g_BotSystem.GetSkillTime(aIndex, lpMagic->m_Skill);
	}

	if ( gObjCheckPowerfulEffect(lpTargetObj, BUFFTYPE_ATTACK_POWER_INC, skill_attack, 0) == TRUE )
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_ATTACK, lpTargetObj->m_Index, FALSE);
		return;
	}

	else if ( gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BERSERKER) == TRUE )
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_ATTACK, lpTargetObj->m_Index, FALSE);
		return;
	}

	else if ( gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BERSERKER_STR) == TRUE )
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_ATTACK, lpTargetObj->m_Index, FALSE);
		return;
	}

	else if ( gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BERSERKER_MAS) == TRUE )
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_ATTACK, lpTargetObj->m_Index, FALSE);
		return;
	}

	else if ( gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BERSERKER_PRO) == TRUE )
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_ATTACK, lpTargetObj->m_Index, FALSE);
		return;
	}

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_ATTACK_POWER_INC, EFFECTTYPE_IMPROVE_DAMAGE, skill_attack, 0, 0, skill_time);

	for(int n = 0; n < MAX_VIEWPORT; n++)
	{
		if(lpObj->VpPlayer2[n].type == OBJ_MONSTER && lpObj->VpPlayer2[n].state != 0)
		{
			LPOBJ lpMonster = &gObj[lpObj->VpPlayer2[n].number];
			if(lpMonster->m_iCurrentAI != 0)
			{
				lpMonster->m_Agro->IncAgro(lpObj->m_Index,int(skill_attack)/10);
			}
		}
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_ATTACK,lpTargetObj->m_Index,skillSuccess);
}



BOOL CObjUseSkill::SkillChangeUse(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	int skill_level = -1;

	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,10))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = lpObj->pInventory[10].m_Level;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && skill_level == -1 && lpObj->pInventory[11].m_Type == ITEMGET(13,10))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = lpObj->pInventory[11].m_Level;
		}
	}

	if(skill_level > 7)
	{
		return false;
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,39))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 372;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && skill_level == -1 && lpObj->pInventory[11].m_Type == ITEMGET(13,39))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 372;
		}
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,40))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 373;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && skill_level == -1 && lpObj->pInventory[11].m_Type == ITEMGET(13,40))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 373;
		}
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,41))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 374;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && skill_level == -1 && lpObj->pInventory[11].m_Type == ITEMGET(13,41))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 374;
		}
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,42))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 378;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && skill_level == -1 && lpObj->pInventory[11].m_Type == ITEMGET(13,42))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 378;
		}
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,68))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 477;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && lpObj->pInventory[11].m_Type == ITEMGET(13,68))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 477;
		}
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,76))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 503;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && lpObj->pInventory[11].m_Type == ITEMGET(13,76))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 503;
		}
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,77))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 616;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && lpObj->pInventory[11].m_Type == ITEMGET(13,77))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 616;
		}
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,78))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 617;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && lpObj->pInventory[11].m_Type == ITEMGET(13,78))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 617;
		}
	}

	if(lpObj->pInventory[10].IsItem()==1 && lpObj->pInventory[10].m_Type == ITEMGET(13,122))
	{
		if(lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 548;
		}
	}

	if(lpObj->pInventory[11].IsItem()==1 && lpObj->pInventory[11].m_Type == ITEMGET(13,122))
	{
		if(lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 548;
		}
	}
	if (lpObj->pInventory[10].IsItem() == 1 && lpObj->pInventory[10].m_Type == ITEMGET(13,163))
	{
		if (lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 625;
		}
	}

	if (lpObj->pInventory[11].IsItem() == 1 && lpObj->pInventory[11].m_Type == ITEMGET(13,163))
	{
		if (lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 625;
		}
	}
	if (lpObj->pInventory[10].IsItem() == 1 && lpObj->pInventory[10].m_Type == ITEMGET(13,164))
	{
		if (lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 626;
		}
	}

	if (lpObj->pInventory[11].IsItem() == 1 && lpObj->pInventory[11].m_Type == ITEMGET(13,164))
	{
		if (lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 626;
		}
	}

	if (lpObj->pInventory[10].IsItem() == 1 && lpObj->pInventory[10].m_Type == ITEMGET(13,165))
	{
		if (lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 642;
		}
	}

	if (lpObj->pInventory[11].IsItem() == 1 && lpObj->pInventory[11].m_Type == ITEMGET(13,165))
	{
		if (lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 642;
		}
	}

	if (lpObj->pInventory[11].IsItem() == 1 && lpObj->pInventory[11].m_Type == ITEMGET(13,166))
	{
		if (lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 646;
		}
	}

	if (lpObj->pInventory[10].IsItem() == 1 && lpObj->pInventory[10].m_Type == ITEMGET(13,268))
	{
		if (lpObj->pInventory[10].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 706;
		}
	}

	if (lpObj->pInventory[11].IsItem() == 1 && lpObj->pInventory[11].m_Type == ITEMGET(13,268))
	{
		if (lpObj->pInventory[11].m_Durability < 1.0f)
		{
			skill_level = -1;
		}
		else
		{
			skill_level = 706;
		}
	}

	if (ITL_MAP_RANGE(lpObj->MapNumber))
	{
		if (g_IllusionTempleLeagueEvent.GetIllusionTempleLeagueState(lpObj->MapNumber))
		{
			BYTE team = g_IllusionTempleLeagueEvent.GetUserTeam(lpObj->MapNumber, lpObj->m_Index);
			
			if (team == 0)
			{
				skill_level = 404;
			}

			else if (team == 1)
			{
				skill_level = 405;
			}
		}
	}

	if (IT_MAP_RANGE(lpObj->MapNumber))
	{
		if (g_IT_Event.GetIllusionTempleState(lpObj->MapNumber))
		{
			BYTE team = g_IT_Event.GetUserTeam(lpObj->MapNumber, lpObj->m_Index);
			
			if (team == 0)
			{
				skill_level = 404;
			}

			else if (team == 1)
			{
				skill_level = 405;
			}
		}
	}

	int change = -1;

	switch(skill_level)
	{
		case 0:		change = 2;				break;
		case 1:		change = 7;				break;
		case 2:		change = 14;			break;
		case 3:		change = 8;				break;
		case 4:		change = 9;				break;
		case 5:		change = 41;			break;
		case 372:	change = skill_level;	break;
		case 373:	change = skill_level;	break;
		case 374:	change = skill_level;	break;
		case 378:	change = skill_level;	break;
		case 404:
		case 405:	change = skill_level;	break;
		case 477:	change = skill_level;	break;
		case 503:	change = skill_level;	break;
		case 548:	change = skill_level;	break;
		case 616:	change = skill_level;	break;
		case 617:	change = skill_level;	break;
		case 642:	change = skill_level;	break;
		case 626:	change = skill_level;	break;
		case 625:	change = skill_level;	break;
		case 646:	change = skill_level;	break;
		case 706:	change = skill_level;	break;
		default:	change = -1;			break;
	}

	if(lpObj->m_Change >= 0 && lpObj->m_Change == change)
	{
		return false;
	}

	if(lpObj->m_Change == 41 && change != 41)
	{
		lpObj->AddLife = 0;

		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife,0xFE,0,lpObj->iAddShield+lpObj->iMaxShield);
	}

	if(lpObj->m_Change == 372 && change != 372)
	{
		lpObj->AddLife = 0;
		gObjCalCharacter.CalcCharacter(lpObj->m_Index);

		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife,0xFE,0,lpObj->iAddShield+lpObj->iMaxShield);
	}

	if(lpObj->m_Change == 503 || lpObj->m_Change == 548 || lpObj->m_Change == 616 || lpObj->m_Change == 617)
	{
		gObjCalCharacter.CalcCharacter(lpObj->m_Index);
	}

	lpObj->m_Change = change;
	gObjViewportListProtocolCreate(lpObj);

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		g_CastleSiege.NotifySelfCsJoinSide(lpObj->m_Index);
	}

	PMSG_KILLCOUNT pMsg = {0};

	PHeadSubSetB((LPBYTE)&pMsg,0xB8,0x01,sizeof(pMsg));

	pMsg.btKillCount = lpObj->m_btKillCount;

	IOCP.DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg));
	return true;
}



// 26 Heal (dump 1405929B0): Heal of the script plus the set heal bonus of a player caster (set option 305), added as a double
void CObjUseSkill::SkillHealing(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	int skillSuccess = true;
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpTargetObj->Type != OBJ_USER && lpTargetObj->m_RecallMon == -1)
	{
		return;
	}

	if (lpObj->Class != CLASS_ELF && lpObj->m_PlayerData->ISBOT == false)
	{
		return;
	}

	if ((CC_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL) && lpObj->m_Index != lpTargetObj->m_Index)
	{
		return;
	}

	double dHeal = 0.0;

	// Heal(oPlayer, oTarget) -> AddLife
	g_LuaSkill.Call(lpObj->Class, "Heal", "uu>d", lpObj, lpTargetObj, &dHeal);

	if (lpObj->Type == OBJ_USER)
	{
		dHeal += lpObj->m_PlayerData->m_wSetHealAdd;
	}

	lpTargetObj->Life += dHeal;
	g_HuntingRecord.AddHealValue(aIndex, (int)dHeal);	// dump 14043BFA0

	if ((lpTargetObj->MaxLife + lpTargetObj->AddLife) < lpTargetObj->Life)
	{
		lpTargetObj->Life = lpTargetObj->MaxLife + lpTargetObj->AddLife;
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		GSProtocol.GCReFillSend(lpTargetObj->m_Index, lpTargetObj->Life, 0xFF, 0, lpTargetObj->iShield);
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_HEALING, lpTargetObj->m_Index, skillSuccess);

		for (int n = 0; n < MAX_VIEWPORT; n++)
		{
			if (lpObj->VpPlayer2[n].type == OBJ_MONSTER && lpObj->VpPlayer2[n].state != 0 && ObjectMaxRange(lpObj->VpPlayer2[n].number) == true)
			{
				LPOBJ lpMonster = &gObj[lpObj->VpPlayer2[n].number];

				if (lpMonster->m_iCurrentAI != 0)
				{
					lpMonster->m_Agro->IncAgro(lpObj->m_Index, (lpObj->m_PlayerData->Energy / 5) / 40);
				}
			}
		}
	}
	else if (lpTargetObj->m_RecallMon >= 0)
	{
		GSProtocol.GCRecallMonLife(lpTargetObj->m_RecallMon, lpTargetObj->MaxLife, lpTargetObj->Life);
	}
}



// 30..36 Summon (dump 140592BD0): not in Icarus, Red Smoke Icarus nor Chaos Castle
int CObjUseSkill::SkillMonsterCall(int aIndex, int MonsterType, int x, int y)
{
	if (gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	if (gObj[aIndex].MapNumber == MAP_INDEX_ICARUS || gObj[aIndex].MapNumber == MAP_INDEX_RED_SMOKE_ICARUS)
	{
		return false;
	}

	if (CC_MAP_RANGE(gObj[aIndex].MapNumber) || gObj[aIndex].MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
	{
		return false;
	}

	if (gObj[aIndex].m_RecallMon >= 0)
	{
		GSProtocol.GCRecallMonLife(aIndex, 60, 0);
		gObjMonsterCallKill(aIndex);
		return false;
	}

	int result = gObjAddCallMon();

	if (result >= 0)
	{
		gObj[result].X = x;
		gObj[result].Y = y;
		gObj[result].MTX = x;
		gObj[result].MTY = y;
		gObj[result].Dir = 2;
		gObj[result].MapNumber = gObj[aIndex].MapNumber;
		gObjSetMonster(result, MonsterType);
		gObj[result].m_RecallMon = aIndex;
		gObj[result].m_Attribute = 100;
		gObj[result].TargetNumber = (WORD)-1;
		gObj[result].m_ActState.Emotion = 0;
		gObj[result].m_ActState.Attack = 0;
		gObj[result].m_ActState.EmotionCount = 0;
		gObj[result].PathCount = 0;

		gObj[aIndex].m_RecallMon = result;
		gObj[result].m_MoveRange = 15;

		if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsCallMonHp > 0.0)
		{
			gObj[result].Life += gObj[result].Life * gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsCallMonHp / 100.0;
			gObj[result].MaxLife += gObj[result].MaxLife * gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsCallMonHp / 100.0;
		}

		if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsCallMonDefense > 0.0)
		{
			gObj[result].m_Defense += gObj[result].m_Defense * gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsCallMonDefense / 100.0;
		}

		if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsCallMonAttack > 0.0)
		{
			gObj[result].m_AttackDamageMin += gObj[result].m_AttackDamageMin * gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsCallMonAttack / 100.0;
			gObj[result].m_AttackDamageMax += gObj[result].m_AttackDamageMax * gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsCallMonAttack / 100.0;
		}

		GSProtocol.GCRecallMonLife(gObj[result].m_RecallMon, gObj[result].MaxLife, gObj[result].Life);
		return true;
	}

	return false;
}



// 42 Blow of Fury (dump 140592EA0): area filter of the S22 skills within the skill distance of the caster, a delayed hit
// (500 ms) each; with a combo the effect 59 goes with every hit target
// S22 IGC.GameServer_R_dump.exe sub_140592EA0; local correction bounds caster and viewport indices before access.
void CObjUseSkill::SkillBlowOfFury(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex, BOOL isCombo)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (lpTarget->Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, lpTarget) > MagicDamageC.GetSkillDistance(lpMagic->m_Skill))
		{
			continue;
		}

		gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 500, lpMagic->m_Skill, isCombo);

		if (isCombo != FALSE)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, aIndex, TRUE);
		}
	}
}



// 41 Twisting Slash (dump 140592FE0): area filter of the S22 skills within the skill distance of the caster, one hit each
// S22 IGC.GameServer_R_dump.exe sub_140592FE0; local correction bounds caster and viewport indices before access.
void CObjUseSkill::SkillWheel(int aIndex, CMagicInf *lpMagic, int aTargetIndex, BOOL isCombo)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (lpTarget->Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, lpTarget) > MagicDamageC.GetSkillDistance(lpMagic->m_Skill))
		{
			continue;
		}

		gObjAttack(lpObj, lpTarget, lpMagic, 0, 1, 0, isCombo, 0, 0);
	}
}



// 56 Power Slash (dump 140593110): frustum of the client angle, area filter of the S22 skills, one hit each; from the fifth
// target in the frustum each one has a 50% chance
void CObjUseSkill::SkillPowerSlash(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE targetangle, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int HitCount = 0;

	::SkillFrustrum(targetangle, aIndex);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) == FALSE)
		{
			continue;
		}

		if (HitCount < 5 || (rand() % 2) != 0)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, 1, 1, 0, 0, 0, 0);
		}

		HitCount++;
	}
}



// 38 Decay (dump 140593270): players only; the client spot must be inside the skill distance + 1 of the caster
// (CheckSkillTargetPosition); area filter of the S22 skills closer than 4 to the spot, a delayed hit (0..499 ms) each
int CObjUseSkill::SkillDeathPoison(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || this->CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, x, y, 0) == false)
	{
		return FALSE;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (this->CalDistance(x, y, gObj[tObjNum].X, gObj[tObjNum].Y) >= 4)
		{
			continue;
		}

		gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, rand() % 500, lpMagic->m_Skill, 0);
	}

	return TRUE;
}

// 38 Death Poison of Medusa 561 / 921 (dump 140599A50): only live targets
int CObjUseSkill::SkillDeathPoisonForMedusa(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int tObjNum;
	int count = 0;
	int EnableAttack;
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	while ( true )
	{
		if (lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if (tObjNum >= 0 && gObj[tObjNum].Live != FALSE)
			{
				EnableAttack = 0;

				if (lpObj->VpPlayer2[count].type == OBJ_USER && gObj[tObjNum].m_RecallMon < 0)
				{
					EnableAttack = 1;
				}

				if (gObj[tObjNum].Class >= 678 && gObj[tObjNum].Class <= 680)
				{
					EnableAttack = TRUE;
				}

				if (EnableAttack == TRUE && this->CalDistance(x, y, gObj[tObjNum].X, gObj[tObjNum].Y) < 8 && aIndex != tObjNum &&
					gObjCalDistance(lpTargetObj, &gObj[tObjNum]) <= 3)
				{
					int delay = rand() % 500;

					gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, delay, lpMagic->m_Skill, 0);

					if (gObjCheckUsedBuffEffect(&gObj[tObjNum], BUFFTYPE_POISON) == FALSE && !retResistance(&gObj[tObjNum], 1))
					{
						gObj[tObjNum].lpAttackObj = lpObj;
						gObjAddBuffEffect(&gObj[tObjNum], BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, 3, 0, 0, 20);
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

	return true;
}

// 39 Ice Storm (dump 140593410): the client spot must be inside the skill distance + 1 of the caster (CheckSkillTargetPosition);
// area filter of the S22 skills within 2 of the spot, one hit each
int CObjUseSkill::SkillSuddenIce(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, x, y, 0) == false)
	{
		return FALSE;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (this->CalDistance(x, y, gObj[tObjNum].X, gObj[tObjNum].Y) > 2)
		{
			continue;
		}

		gObjAttack(lpObj, &gObj[tObjNum], lpMagic, 1, 1, 0, 0, 0, 0);
	}

	return TRUE;
}



BOOL CObjUseSkill::SkillHellFire2(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(aTargetIndex == 58)
	{
		return this->SkillHellFire2Start(aIndex,lpMagic);
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	int tObjNum;

	if(lpObj->m_PlayerData->SkillHellFire2State == 0)
	{
		g_Log.Add("[%s][%s] Nova skill didn't cast",lpObj->AccountID,lpObj->Name); //HermeX Fix
		return false;
	}

	lpObj->m_PlayerData->SkillHellFire2State = 0;
	int count = 0;
	lpObj->m_PlayerData->SkillHellFire2Time = 0;

	LPOBJ lpTargetObj = &gObj[aTargetIndex];
	int DuelIndex = lpObj->m_iDuelUser;
	int EnableAttack;

	while ( true )
	{
		if(lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if(tObjNum >= 0)
			{
				EnableAttack = 0;

				if(lpObj->VpPlayer2[count].type == OBJ_MONSTER && gObj[tObjNum].m_RecallMon < 0)
				{
					EnableAttack = 1;
				}

				else if(aTargetIndex == tObjNum || DuelIndex == tObjNum)
				{
					EnableAttack = 1;
				}

				else if(g_ConfigRead.server.GetServerType() == SERVER_CASTLE && lpObj->VpPlayer2[count].type != OBJ_NPC && gObj[tObjNum].MapNumber == MAP_INDEX_CASTLESIEGE && g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
				{
					EnableAttack = 1;
				}

				else
				{
					int CallMonIndex = gObj[tObjNum].m_Index;

					if(gObj[tObjNum].Type == OBJ_MONSTER && gObj[tObjNum].m_RecallMon >= 0)
					{
						CallMonIndex = gObj[gObj[tObjNum].m_RecallMon].m_Index;
					}

					if(gObjTargetGuildWarCheck(lpObj,&gObj[CallMonIndex])==1)
					{
						EnableAttack = 1;
					}

					if ( gObj[tObjNum].Class >= 678 && gObj[tObjNum].Class <= 680 )
					{
						EnableAttack = 1;
					}
				}

				if(EnableAttack != 0)
				{
					if(gObjCalDistance(lpObj,&gObj[tObjNum]) <= MagicDamageC.GetSkillDistance(lpMagic->m_Skill))
					{
						gObjAddAttackProcMsgSendDelay(lpObj,50,tObjNum,600,lpMagic->m_Skill,0);
					}
				}
			}
		}

		count++;
		if(count > MAX_VIEWPORT -1)
		{
			break;
		}
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_EXPHELL,lpObj->m_Index,1);
	return true;
}



// S22 IGC.GameServer_R_dump.exe sub_140593750: Nova starts its QWORD millisecond clock before state1/count0 and sends58.
// Local SDK validation binds the actor once; no clock is read while the charge state is inactive.
BOOL CObjUseSkill::SkillHellFire2Start(int aIndex, CMagicInf* lpMagic)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return false;
	}

	if (lpObj->m_PlayerData->SkillHellFire2State != 0)
	{
		g_Log.Add("[%s][%s] Nova skill already casted", lpObj->AccountID, lpObj->Name); // HermeX Fix
		return false;
	}

	lpObj->m_PlayerData->SkillHellFire2Time = GetTickCount64();
	lpObj->m_PlayerData->SkillHellFire2State = 1;
	lpObj->m_PlayerData->SkillHellFire2Count = 0;

	GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_EXPHELL_START, aIndex, 1);
	return true;
}



// 43 Death Stab (dump 140593C10): frustum 1.5 wide and as long as the skill distance (+1 / +2 with buffs 324 / 328),
// area-skill targets, 3 passes over the viewport (2nd and 3rd from slot 1, 1 in 3 targets), combo kept
BOOL CObjUseSkill::SkillKnightBlow(int aIndex, int aTargetIndex, CMagicInf* lpMagic, BOOL isCombo)
{
	LPOBJ lpObj = &gObj[aIndex];
	float fDistance = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (gObjCheckUsedBuffEffect(lpObj, 324) == TRUE)
	{
		fDistance += 1.0f;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 328) == TRUE)
	{
		fDistance += 2.0f;
	}

	this->SkillFrustrumDegree(aIndex, (float)this->GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y), 1.5f, fDistance);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int loopcount = 0;

	for (int count = 0; count < MAX_VIEWPORT; count++)
	{
		if (lpObj->VpPlayer2[count].state != 0 && lpObj->VpPlayer2[count].number >= 0)
		{
			int tObjNum = lpObj->VpPlayer2[count].number;

			if (gObj[tObjNum].Live == FALSE)
			{
				continue;	// dump 140593D48: also skips the end of pass check below
			}

			if (this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == true && (loopcount == 0 || rand() % 3 == 0))
			{
				if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != FALSE)
				{
					gObjAttack(lpObj, &gObj[tObjNum], lpMagic, 0, 1, 0, isCombo, 0, 0);
				}
			}
		}

		if (count == MAX_VIEWPORT - 1)	// dump 140593E02: next pass, the loop increment makes it start at slot 1
		{
			loopcount++;
			count = 0;

			if (loopcount >= 3)
			{
				break;
			}
		}
	}

	return TRUE;
}



void CObjUseSkill::SkillFrustrum(int aIndex, float fangle, float tx, float ty)
{
	LPOBJ lpObj = &gObj[aIndex];

	vec3_t p[4];

	Vector(-tx ,ty , 0.f, p[0]);
	Vector( tx ,ty , 0.f, p[1]);
	Vector( 1.0f, 0.f, 0.f, p[2]);
	Vector(-1.0f, 0.f, 0.f, p[3]);

	vec3_t Angle;

	Vector(0.f, 0.f, fangle, Angle);

	float Matrix[3][4];

	vec3_t vFrustrum[4];

	AngleMatrix(Angle,Matrix);

	for(int i = 0; i < 4; i++)
	{
		VectorRotate(p[i],Matrix,vFrustrum[i]);

		lpObj->fSkillFrustrumX[i] = (int)vFrustrum[i][0] + lpObj->X;
		lpObj->fSkillFrustrumY[i] = (int)vFrustrum[i][1] + lpObj->Y;
	}
}





int  CObjUseSkill::GetAngle(int x, int y, int tx, int ty)
{
	double diffX = x - tx;
	double diffY = y - ty;

	double rad = atan2(diffY,diffX);

	
	int angle = rad * 180 / 3.141592741012573 + 90;

	if(angle < 0)
	{
		angle += 360;
	}
	return angle;
}



int  CObjUseSkill::CalDistance(int x, int y, int x1, int y1)
{
	if(x == x1 && y == y1)
	{
		return 0;
	}

	float tx = x - x1;
	float ty = y - y1;

	return sqrt(tx*tx + ty*ty);
}





// 60 AT_SKILL_SPEAR, Dark Lord (dump 140593F60): an invalid target is logged; without the long spear one hit on the target, with it every area-skill
// target of the viewport inside the frustum 1 x 4 towards the target (SkillFrustrum3 with the 0..255 angle, built again for each
// target, 14059414E) is hit once
BOOL CObjUseSkill::SkillSpear(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][SkillSpear][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return FALSE;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	if (lpObj->SkillLongSpearChange == 0)
	{
		gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, FALSE, 1, 0, FALSE, 0, FALSE);
		return TRUE;
	}

	int iAngle = this->GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y);	// dump 140594087 (14008A520)

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)	// dump 1405940FF
		{
			continue;
		}

		this->SkillFrustrum3(aIndex, (float)(BYTE)(iAngle * 255 / 360), 1.0f, 4.0f, 1.0f, 0.0f);

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) == TRUE)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, FALSE, 0, FALSE);
		}
	}

	return TRUE;
}



// 61 Fire Burst (dump 140594200): invalid target logged; the target, then the area-skill targets within 3 of it after 500..799 ms
BOOL CObjUseSkill::SkillFireBurst(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][SkillFireBurst][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return FALSE;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, 0, 1, 0, FALSE, 0, 0);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || tObjNum == aTargetIndex || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (gObjCalDistance(&gObj[aTargetIndex], &gObj[tObjNum]) < 3)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, (rand() * 17) % 300 + 500, lpMagic->m_Skill, 0);
		}
	}

	return TRUE;
}



// 62 Earthshake (dump 140594400): Dark Horse or Divine Horse (20,247), area-skill targets within 5 of the caster, hit after 500 ms
BOOL CObjUseSkill::SkillDarkHorseAttack(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type == OBJ_USER)
	{
		bool bDivineHorse = lpObj->m_btDarkHorsePos != 0 && lpObj->m_wInvenPet != 0xFFFF && lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Type == ITEMGET(20,247) && lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Durability > 0.0f;	// dump 1405778F0

		if (gObjDarkHorse(lpObj) == FALSE && bDivineHorse == false)
		{
			return FALSE;
		}
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, lpObj->m_Index, TRUE);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, &gObj[tObjNum]) < 5)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 500, lpMagic->m_Skill, 0);
		}
	}

	return TRUE;
}



BOOL CObjUseSkill::RecallPartyCheck(int aIndex, int skill_level)
{
	LPOBJ lpObj = &gObj[aIndex];
	int number;
	int partynum = 0;

	partynum = lpObj->PartyNumber;

	int partycount;
	LPOBJ lpPartyObj;
	int recallcount = 0;

	if(partynum != -1)
	{
		partycount = gParty.m_PartyS[partynum].Count;

		for(int n = 0; n < MAX_USER_IN_PARTY;n++)
		{
			number = gParty.m_PartyS[partynum].Number[n];

			if(number >= 0)
			{
				lpPartyObj = &gObj[number];

				if(lpPartyObj->m_Index != lpObj->m_Index)
				{
					if(lpPartyObj->MapNumber == lpObj->MapNumber)
					{
						if(lpPartyObj->m_SkillInfo.LordSummonTime != 0)
						{
							return false;
						}
					}
				}
			}
		}
	}
	return true;
}



// dump 1405945E0: Dark Lord summon of the party; each member needs the MoveLevel.xml level of the place (level plus the
// master level unless NotAddMasterLevelToLevel), moving allowed, the equipment of the map, no store, PK CanSummonByDarkLord
// and the VIP level of the map, with its own text for each failure
void CObjUseSkill::SkillRecallParty(int aIndex, int skill_level)
{
	int skillSuccess = true;
	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER && lpObj->m_RecallMon == -1)
	{
		return;
	}

	if(this->RecallPartyCheck(aIndex, skill_level) == 0)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID, 132), aIndex, 1);
		return;
	}

	if(gMoveCommand.CheckMainToMove(lpObj) == 0)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 141), lpObj->m_Index,1);
		return;
	}

	if(gMoveCommand.CheckInterfaceToMove(lpObj) == 0)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 133), lpObj->m_Index,1);
		return;
	}

	// dump 1405946DD: Raklion boss battle, Ferea boss battle, Nixies Lake boss zone and God of Darkness zone (670)
	char szMsg[256];
	sprintf(szMsg, Lang.GetText(lpObj->m_iLangID, 670), Lang.GetMap(lpObj->m_iLangID, lpObj->MapNumber));

	if ((lpObj->MapNumber == MAP_INDEX_HATCHERY && lpObj->Connected == PLAYER_PLAYING &&
		(g_Raklion.GetRaklionState() == RAKLION_STATE_CLOSE_DOOR || g_Raklion.GetRaklionState() == RAKLION_STATE_ALL_USER_DIE ||
		g_Raklion.GetRaklionState() == RAKLION_STATE_NOTIFY_4 || g_Raklion.GetRaklionState() == RAKLION_STATE_END)) ||
		g_FereaBossZone.IsUserFereaBossBattles(lpObj) == true ||
		(lpObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpObj->X, lpObj->Y) == true) ||
		(lpObj->MapNumber == MAP_INDEX_SWAMP_OF_DARKNESS && lpObj->Connected == PLAYER_PLAYING && g_GodOfDarkness.IsZoneUser(lpObj->m_Index) == TRUE))
	{
		GSProtocol.GCServerMsgStringSend(szMsg, lpObj->m_Index, 1);
		return;
	}

	if(g_ConfigRead.server.GetServerType() == SERVER_INSTANCE)	// dump 140594762
	{
		return;
	}

	if(g_GensSystem.IsMapBattleZone(gObj[aIndex].MapNumber) == TRUE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID, 533), aIndex, 1);
		return;
	}

	if(g_IceWindValley.IsBattleActive() == true && lpObj->MapNumber == MAP_INDEX_DEVIAS)	// dump 1405947B5
	{
		return;
	}

	int partynum = lpObj->PartyNumber;

	GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_RECALL_PARTY, lpObj->m_Index,skillSuccess);

	int recallcount = 0;

	if(partynum == -1)
	{
		return;
	}

	for(int n = 0; n < MAX_USER_IN_PARTY; n ++)
	{
		int number = gParty.m_PartyS[partynum].Number[n];

		if(number < 0)
		{
			continue;
		}

		LPOBJ lpPartyObj = &gObj[number];

		if(g_NewPVP.IsDuel(gObj[number]))
		{
			GSProtocol.GCServerMsgStringSendEx(aIndex, 1, Lang.GetText(gObj[aIndex].m_iLangID,322), lpPartyObj->Name);
			continue;
		}

		if(lpPartyObj->m_Index == lpObj->m_Index)
		{
			continue;
		}

		if(g_ConfigRead.server.GetServerType() == SERVER_CASTLE && g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
		{
			if(lpPartyObj->m_btCsJoinSide != lpObj->m_btCsJoinSide)
			{
				GSProtocol.GCServerMsgStringSendEx(aIndex, 1, Lang.GetText(gObj[aIndex].m_iLangID,511), lpPartyObj->Name);
				continue;
			}
		}

		int movelevel				= gMoveCommand.GetMoveLevel(lpObj->MapNumber,lpObj->X,lpObj->Y);
		int bCheckMainToMove		= gMoveCommand.CheckMainToMove(lpPartyObj);
		int bCheckEquipmentToMove	= gMoveCommand.CheckEquipmentToMove(lpPartyObj,lpObj->MapNumber,false);	// own text 665 below
		int bCheckInterfaceToMove	= gMoveCommand.CheckInterfaceToMove(lpPartyObj);
		bool bCheckPk				= g_ConfigRead.pk.CanSummonByDarkLord(lpPartyObj->m_PK_Level);
		int iVipLevel				= g_MapAttr.CheckVIP(lpObj->MapNumber);
		int iLevel					= lpPartyObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpPartyObj->m_PlayerData->MasterLevel);
		int iText					= -1;

		if(movelevel < 0)
		{
			iText = 686;
		}
		else if(iLevel < movelevel)
		{
			iText = 685;
		}
		else if(bCheckMainToMove == FALSE)
		{
			iText = 686;
		}
		else if(bCheckEquipmentToMove == FALSE)
		{
			iText = 665;
		}
		else if(bCheckInterfaceToMove == FALSE)
		{
			iText = 687;
		}
		else if(bCheckPk == false)
		{
			iText = 688;
		}
		else if(g_VipSystem.GetVipLevel(lpPartyObj->m_PlayerData->VipType) < iVipLevel)
		{
			iText = 415;
		}

		if(iText != -1)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpPartyObj->m_iLangID, iText), lpPartyObj->m_Index, 1);
			continue;
		}

		int addx;
		int addy;
		int count = 50;
		int Find = 0;

		while(count--)
		{
			addx = lpObj->X + rand()%9 - 4;
			addy = lpObj->Y + rand()%9 - 4;

			if(gObjCheckTeleportArea(lpObj->m_Index,addx,addy))
			{
				Find = 1;
				break;
			}
		}

		if(Find == 0)
		{
			addx = lpObj->X;
			addy = lpObj->Y;
		}

		lpPartyObj->m_SkillInfo.LordSummonTime = 7;
		lpPartyObj->m_SkillInfo.LordSummonMapNumber = lpObj->MapNumber;
		lpPartyObj->m_SkillInfo.LordSummonX = addx;
		lpPartyObj->m_SkillInfo.LordSummonY = addy;

		if(lpObj->MapNumber == MAP_INDEX_HATCHERY)
		{
			g_RaklionBattleUserMng.AddUserData(lpPartyObj->m_Index);
		}

		if (lpPartyObj->m_PlayerData->m_bIsMining)
		{
			g_MineSystem.CheckMoveMapWhileMining(lpPartyObj->m_Index);
		}

		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpPartyObj->m_iLangID, 143), lpPartyObj->m_Index,1);
		recallcount++;
	}

	if(recallcount != 0)
	{
		char msg[255];
		wsprintf(msg,Lang.GetText(lpObj->m_iLangID, 136),recallcount);
		GSProtocol.GCServerMsgStringSend(msg,lpObj->m_Index,1);
	}
}



// 64 Dignity (dump 1405A3BE0): party members within PartySkillRange, Dignity of the script as critical and excellent damage
// (effects 55 / 56 with the same value); a bot buffs its owner for the bot time
void CObjUseSkill::SkillAddCriticalDamage(int aIndex, int skill_level, CMagicInf* lpMagic)
{
	int skillSuccess = true;
	LPOBJ lpObj = &gObj[aIndex];
	int number;

	if (lpObj->Type != OBJ_USER && lpObj->m_RecallMon == -1)
	{
		return;
	}

	if (lpObj->Class != CLASS_DARKLORD && lpObj->m_PlayerData->ISBOT == false)
	{
		return;
	}

	if (lpObj->m_PlayerData->ISBOT == true && ObjectMaxRange(lpObj->BuffPlayerIndex) == false)
	{
		return;
	}

	int partynum = lpObj->PartyNumber;
	int ApplyPartyIndex[MAX_USER_IN_PARTY];
	LPOBJ lpPartyObj;

	memset(ApplyPartyIndex, -1, sizeof(ApplyPartyIndex));

	if (partynum != -1)
	{
		for (int n = 0; n < MAX_USER_IN_PARTY; n++)
		{
			number = gParty.m_PartyS[partynum].Number[n];

			if (number >= 0)
			{
				lpPartyObj = &gObj[number];

				if (lpObj->MapNumber == lpPartyObj->MapNumber && gObjCalDistance(lpObj, lpPartyObj) <= this->m_SkillData.PartySkillRange)
				{
					ApplyPartyIndex[n] = lpPartyObj->m_Index;
				}
			}
		}
	}

	double dSkillEffect = 0.0;
	int SkillTime = 0;

	// Dignity(oPlayer) -> SkillEffect, SkillTime
	g_LuaSkill.Call(lpObj->Class, "Dignity", "u>di", lpObj, &dSkillEffect, &SkillTime);

	int iSkillEffect = (int)dSkillEffect;

	if (partynum == -1 && lpObj->m_PlayerData->ISBOT == false)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_CRITICAL_DMG_INC, EFFECTTYPE_CRITICALDAMAGE, iSkillEffect, EFFECTTYPE_EXCELLENTDAMAGE, iSkillEffect, SkillTime);
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,134), SkillTime);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, lpObj->m_Index, skillSuccess);
	}
	else if (lpObj->m_PlayerData->ISBOT == true)
	{
		SkillTime = g_BotSystem.GetSkillTime(lpObj->m_Index, lpMagic->m_Skill);
		gObjAddBuffEffect(&gObj[lpObj->BuffPlayerIndex], BUFFTYPE_CRITICAL_DMG_INC, EFFECTTYPE_CRITICALDAMAGE, iSkillEffect, EFFECTTYPE_EXCELLENTDAMAGE, iSkillEffect, SkillTime);
		MsgOutput(lpObj->BuffPlayerIndex, Lang.GetText(gObj[lpObj->BuffPlayerIndex].m_iLangID,134), SkillTime);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, lpObj->m_Index, skillSuccess);
	}
	else
	{
		for (int n = 0; n < MAX_USER_IN_PARTY; n++)
		{
			if (ApplyPartyIndex[n] != -1)
			{
				lpPartyObj = &gObj[ApplyPartyIndex[n]];
				gObjAddBuffEffect(lpPartyObj, BUFFTYPE_CRITICAL_DMG_INC, EFFECTTYPE_CRITICALDAMAGE, iSkillEffect, EFFECTTYPE_EXCELLENTDAMAGE, iSkillEffect, SkillTime);
				MsgOutput(ApplyPartyIndex[n], Lang.GetText(gObj[ApplyPartyIndex[n]].m_iLangID,134), SkillTime);
				GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, lpPartyObj->m_Index, skillSuccess);
			}
		}
	}
}



// 65 Electric Spike (dump 140594BF0): hit box of the client angle, area filter of the S22 skills, a delayed hit (500 ms) each;
// the party pays HP / MP when something was hit
void CObjUseSkill::SkillElectricSpark(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int TargePosx = lpObj->X - (8 - (TargetPos & 15));
	int TargePosy = lpObj->Y - (8 - ((TargetPos & 240) >> 4));
	int iangle = this->GetAngle(lpObj->X, lpObj->Y, TargePosx, TargePosy);
	int Hit = 0;

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillElectricSparkHitBox.HitCheck(iangle, lpObj->X, lpObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) == FALSE)
		{
			continue;
		}

		gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 500, lpMagic->m_Skill, 0);
		Hit = 1;
	}

	if (Hit != 0)
	{
		DecPartyMemberHPandMP(lpObj);
	}
}



int  DecPartyMemberHPandMP(LPOBJ lpObj)
{
	LPOBJ lpPartyObj;
	int partynum = lpObj->PartyNumber;

	if(ObjectMaxRange(partynum)==false)
	{
		return false;
	}

	int partycount = gParty.m_PartyS[partynum].Count;
	int retcount = 0;

	for(int n = 0; n < MAX_USER_IN_PARTY;n++)
	{
		int number = gParty.m_PartyS[partynum].Number[n];

		if(number >= 0)
		{
			lpPartyObj = &gObj[number];

			if(lpObj->MapNumber == lpPartyObj->MapNumber && lpObj->m_Index != number)
			{
				int dis = gObjCalDistance(lpObj,&gObj[number]);
				if(dis < 10)
				{
					lpPartyObj = &gObj[number];

					int declife = lpPartyObj->Life * 20.0f / 100.0f;
					int decmana = lpPartyObj->Mana * 5.0f / 100.0f;

					lpPartyObj->Life = lpPartyObj->Life - declife;
					lpPartyObj->Mana = lpPartyObj->Mana - decmana;

					GSProtocol.GCReFillSend(lpPartyObj->m_Index, lpPartyObj->Life, 0xFF, 0, lpPartyObj->iShield);
					GSProtocol.GCManaSend(lpPartyObj->m_Index,lpPartyObj->Mana,0xFF,0,lpPartyObj->BP);
					retcount++;
				}
			}
		}
	}

	return retcount;
}



BOOL CObjUseSkill::SkillSummon(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex)==false)
	{
		return false;
	}

	int iSummonCount = 1;
	int iSummonMonterType = 0;
	BYTE bDoSummon = 1;
	BYTE bSummonSuccess = 0;
	BYTE cSummonX = 0;
	BYTE cSummonY = 0;

	LPOBJ lpObj = &gObj[aIndex];

	switch(lpObj->Class)
	{
	case 161:
		iSummonMonterType = rand()%2+ 147;
		bDoSummon = (rand()%15) ? false : true;
		break;
	case 181:
		iSummonMonterType = rand()%2+ 177;
		bDoSummon = (rand()%15) ? false : true;
		break;
	case 189:
		iSummonMonterType = rand()%2+ 185;
		bDoSummon = (rand()%15) ? false : true;
		break;
	case 197:
		iSummonMonterType = rand()%2+ 193;
		bDoSummon = (rand()%15) ? false : true;
		break;
	case 267:
		iSummonMonterType = rand()%2+ 263;
		bDoSummon = (rand()%15) ? false : true;
		break;
	case 275:
		iSummonMonterType = rand()%2+ 271;
		bDoSummon = (rand()%15) ? false : true;
		break;
	}

	if(bDoSummon == false)
	{
		return false;
	}

	for(int iSC = 0; iSC < iSummonCount; iSC++)
	{
		BYTE cSX = lpObj->X;
		BYTE cSY = lpObj->Y;

		if(gObjGetRandomFreeLocation(lpObj->MapNumber,(BYTE &)cSX,(BYTE &)cSY,2,2,30)==1)
		{
			int result = gObjAddMonster(lpObj->MapNumber);

			if(result >= 0)
			{
				gObj[result].m_PosNum = (WORD)-1;
				gObj[result].X = cSX;
				gObj[result].Y = cSY;
				gObj[result].MapNumber = lpObj->MapNumber;
				gObj[result].TX = gObj[result].X;
				gObj[result].TY = gObj[result].Y;
				gObj[result].m_OldX = gObj[result].X;
				gObj[result].m_OldY = gObj[result].Y;
				gObj[result].Dir = 1;
				gObj[result].StartX = gObj[result].X;
				gObj[result].StartY = gObj[result].Y;
				gObjSetMonster(result, iSummonMonterType);
				gObj[result].m_Attribute = 60;
				gObj[result].MaxRegenTime = 0;
				gObj[result].Dir = rand()%8;
				bSummonSuccess = 1;
				cSummonX = gObj[result].StartX;
				cSummonY = gObj[result].StartY;
			}
		}
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_SUMMON,(((cSummonX & 0xFF)&0xFF) | ((cSummonY & 0xFF)&0xFF) << 8) & 0xFFFF,bSummonSuccess);
	return bSummonSuccess;
}



BOOL CObjUseSkill::SkillImmuneToMagic(int aIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE) == 0 && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONSTER_MELEE_IMMUNE) == 0)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE, 0, 0, 0, 0, 10);
		GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_IMMUNE_TO_MAGIC,lpObj->m_Index,1);
		return true;
	}
	return false;
}



BOOL CObjUseSkill::SkillImmuneToHarm(int aIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE) == 0 && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONSTER_MELEE_IMMUNE) == 0)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_MONSTER_MELEE_IMMUNE, 0, 0, 0, 0, 10);
		GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_IMMUNE_TO_HARM,lpObj->m_Index,1);
		return true;
	}
	return false;
}



BOOL CObjUseSkill::RemoveAllCharacterInvalidMagicAndSkillState(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	//BuffEffectC.ClearBuff(lpObj);

	return true;
}



BOOL CObjUseSkill::SkillKnightRush(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,aTargetIndex,1);
	gObjAttack(lpObj,&gObj[aTargetIndex],lpMagic,0,1,0,0,0,0);
	return true;
}



BOOL CObjUseSkill::SkillWizardJavalin(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,aTargetIndex,1);

	int iDelay = 500;

	gObjAddAttackProcMsgSendDelay(lpObj,50,aTargetIndex,iDelay,lpMagic->m_Skill,0);
	gObjAddAttackProcMsgSendDelay(lpObj,50,aTargetIndex,iDelay+200,lpMagic->m_Skill,0);
	return true;
}



BOOL CObjUseSkill::SkillElfRush(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,aTargetIndex,1);
	gObjAddAttackProcMsgSendDelay(lpObj,50,aTargetIndex,800,lpMagic->m_Skill,0);
	return true;
}



BOOL CObjUseSkill::SkillMagumOneFlash(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,aTargetIndex,1);
	gObjAttack(lpObj,&gObj[aTargetIndex],lpMagic,0,1,0,0,0,0);
	gObjAddAttackProcMsgSendDelay(lpObj,50,aTargetIndex,100,lpMagic->m_Skill,0);
	return true;
}



BOOL CObjUseSkill::SkillMagumDeathCannon(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,aTargetIndex,1);
	gObjAttack(lpObj,&gObj[aTargetIndex],lpMagic,0,1,0,0,0,0);
	return true;
}



BOOL CObjUseSkill::SkillDarklordSpaceSplit(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,aTargetIndex,1);
	gObjAddAttackProcMsgSendDelay(lpObj,50,aTargetIndex,500,lpMagic->m_Skill,0);
	return true;
}



BOOL CObjUseSkill::SkillBrandOfSkill(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int tObjNum;

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	int count = 0;

	gObjAddBuffEffect(lpObj, BUFFTYPE_DARKLORD_CASTLE_SKILL, 0, 0, 0, 0, 10);
	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_BRAND_OF_SKILL,lpObj->m_Index,1);

	while( true )
	{
		if(lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if(ObjectMaxRange(tObjNum))
			{
				if(lpObj->VpPlayer2[count].type == OBJ_USER)
				{
					if(gObjCalDistance(lpObj,&gObj[tObjNum]) < 5)
					{
						gObjAddBuffEffect(&gObj[tObjNum], BUFFTYPE_DARKLORD_CASTLE_SKILL, 0, 0, 0, 0, 10);
						GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_BRAND_OF_SKILL,tObjNum,1);
					}
				}
			}
		}

		count++;

		if(count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}
	return true;
}



// 67 Stun (dump 140595D50): castle siege maps (30 / 31) only; viewport players and monsters within 4 of the caster inside the hit
// box of the client angle and not friendly (IsFriendlyTarget): stun buff 61 for 10 s, magic number 67, position resent
BOOL CObjUseSkill::SkillStun(int aIndex, int aTargetIndex, CMagicInf * lpMagic, BYTE btX, BYTE btY, BYTE btDir, BYTE btTargetPos)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int TargePosx = lpObj->X - (8 - (btTargetPos & 15));
	int TargePosy = lpObj->Y - (8 - ((btTargetPos & 240) >> 4));
	int iangle = this->GetAngle(lpObj->X, lpObj->Y, TargePosx, TargePosy);

	if (lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return FALSE;
	}

	gObjSetKillCount(aIndex, 0);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		if (lpObj->VpPlayer2[n].type != OBJ_USER && lpObj->VpPlayer2[n].type != OBJ_MONSTER)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObjCalDistance(lpObj, &gObj[tObjNum]) > 4)
		{
			continue;
		}

		if (SkillElectricSparkHitBox.HitCheck(iangle, lpObj->X, lpObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) == FALSE || this->IsFriendlyTarget(lpObj, &gObj[tObjNum]) == true)
		{
			continue;
		}

		gObjAddBuffEffect(&gObj[tObjNum], BUFFTYPE_STUN, 0, 0, 0, 0, 10);
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_STUN, tObjNum, TRUE);
		gObjSetPosition(tObjNum, gObj[tObjNum].X, gObj[tObjNum].Y);
	}

	return TRUE;
}



BOOL CObjUseSkill::SkillRemoveStun(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{

	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	int tObjNum;
	int count = 0;

	gObjSetKillCount(aIndex,0);
	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_REMOVAL_STUN,lpObj->m_Index,1);

	while( true )
	{
		if(lpObj->VpPlayer2[count].state != 0)
		{

			tObjNum = lpObj->VpPlayer2[count].number;
			if(ObjectMaxRange(tObjNum))
			{
				if(lpObj->VpPlayer2[count].type == OBJ_USER)
				{
					if(gObjCalDistance(lpObj,&gObj[tObjNum]) < 6)
					{
						gObjRemoveBuffEffect(&gObj[tObjNum], BUFFTYPE_STUN);
						GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_REMOVAL_STUN,tObjNum,1);
					}
				}
			}
		}

		count++;

		if(count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}
return true;
}



// 69 Swell Mana (dump 140596060): Castle Siege maps only; the caster and the guild members within 5 get +50 % mana for 60 s
BOOL CObjUseSkill::SkillAddMana(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	int tObjNum;

	gObjSetKillCount(aIndex, 0);

	int iSwelledMana = short(lpObj->MaxMana + lpObj->AddMana) * 50 / 100;

	gObjAddBuffEffect(lpObj, BUFFTYPE_MANA_INC, EFFECTTYPE_MANA, iSwelledMana, 0, 0, 60);
	GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_ADD_MANA, lpObj->m_Index, 1);

	for (int count = 0; count < MAX_VIEWPORT; count++)
	{
		if (lpObj->VpPlayer2[count].state == 0)
		{
			continue;
		}

		tObjNum = lpObj->VpPlayer2[count].number;

		if (ObjectMaxRange(tObjNum) == false || lpObj->VpPlayer2[count].type != OBJ_USER || gObjCalDistance(lpObj, &gObj[tObjNum]) >= 5)
		{
			continue;
		}

		if (lpObj->m_PlayerData->GuildNumber <= 0 || gObj[tObjNum].m_PlayerData->GuildNumber <= 0)
		{
			continue;
		}

		// the dump (1405961C1) also skips the next viewport slot after a player of another guild, so a guild member there lost the buff
		if (lpObj->m_PlayerData->GuildNumber != gObj[tObjNum].m_PlayerData->GuildNumber)
		{
			continue;
		}

		iSwelledMana = short(gObj[tObjNum].MaxMana + gObj[tObjNum].AddMana) * 50 / 100;

		gObjAddBuffEffect(&gObj[tObjNum], BUFFTYPE_MANA_INC, EFFECTTYPE_MANA, iSwelledMana, 0, 0, 60);
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_ADD_MANA, tObjNum, 1);
	}

	return true;
}



BOOL CObjUseSkill::SkillCloaking(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	if(ObjectMaxRange(aTargetIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	if(lpTargetObj->Type != OBJ_USER)
	{
		g_Log.Add("[ANTI-HACK][Cloaking Skill] [%s][%s] Invalid Targeting  TargetType [%d] TargetClass [%d]",
			lpObj->AccountID,lpObj->Name,lpTargetObj->Type,lpTargetObj->Class);
		return false;
	}

	gObjSetKillCount(aIndex,0);

	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_INVISIBLE,lpObj->m_Index,1);
	//lpTargetObj->m_iSkillInvisibleTime = 60;

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_INVISABLE, 0, 0, 0, 0, 60);
	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_INVISIBLE,aTargetIndex,1);
	return true;
}



BOOL CObjUseSkill::SkillRemoveCloaking(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	if((lpObj->Authority & 0x20) == 0x20 && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == TRUE)
	{
		return false;
	}

	int tObjNum;
	int count = 0;

	gObjSetKillCount(aIndex,0);
	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_REMOVAL_INVISIBLE,lpObj->m_Index,1);

	while ( true )
	{
		if(lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if(ObjectMaxRange(tObjNum) && lpObj->VpPlayer2[count].type == OBJ_USER)
			{
				if(gObjCalDistance(lpObj,&gObj[tObjNum]) < 5)
				{
					gObjRemoveBuffEffect(&gObj[tObjNum], BUFFTYPE_INVISABLE);	
					GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_REMOVAL_INVISIBLE,tObjNum,1);
				}
			}
		}

		count++;

		if(count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}
	return true;
}



BOOL CObjUseSkill::SkillRemoveMagic(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return false;
	}

	int tObjNum;
	int count = 0;

	gObjSetKillCount(aIndex,0);
	GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_REMOVAL_MAGIC,lpObj->m_Index,1);

	while ( true )
	{
		if(lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if(ObjectMaxRange(tObjNum) && lpObj->VpPlayer2[count].type == OBJ_USER)
			{
				if(gObjCalDistance(lpObj,&gObj[tObjNum]) < 5)
				{
					this->RemoveAllCharacterInvalidMagicAndSkillState(&gObj[tObjNum]);
					GSProtocol.GCMagicAttackNumberSend(lpObj,AT_SKILL_REMOVAL_MAGIC,tObjNum,1);
				}
			}
		}

		count++;

		if(count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}
	return true;
}

////////////////////////////////////////////////////////////////

BOOL CObjUseSkill::SkillFireScream(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if(g_SkillAdditionInfo.GetFireScreamSkill() == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if(gObjIsConnected(lpObj->m_Index) == false && gObjIsConnected(lpTargetObj->m_Index) == false)
	{
		return false;
	}

	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if(lpObj->Class != CLASS_DARKLORD)
	{
		return false;
	}

	gObjAttack(lpObj,lpTargetObj,lpMagic,0,0,0,0,0,0);
	return true;
}


// S22 IGC.GameServer_R_dump.exe sub_140596910: INT64 explosion and ordinary message 54.
// Restore the native Live filter; reject an invalid viewport index before binding its object.
BOOL CObjUseSkill::FireScreamExplosionAttack(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 iAttackDamage, int iAddDamage)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE && gObjIsConnected(lpTargetObj->m_Index) == FALSE)
	{
		return FALSE;
	}

	if (rand() % 10000 > g_SkillAdditionInfo.GetFireScreamExplosionRate())
	{
		return FALSE;
	}

	INT64 iExplosionDamage = iAttackDamage / 10;

	if (iExplosionDamage < 1)
	{
		return TRUE;
	}

	if (iAddDamage > 0)
	{
		iExplosionDamage += iAddDamage;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int iTargetIndex = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(iTargetIndex) == FALSE)
		{
			continue;
		}

		LPOBJ lpSplash = &gObj[iTargetIndex];

		if (lpSplash->Live == FALSE)
		{
			continue;
		}

		bool bEnableAttack = false;

		if (lpSplash->Type == OBJ_MONSTER && lpSplash->m_RecallMon < 0)
		{
			bEnableAttack = true;
		}
		else if (lpTargetObj->Type == OBJ_USER && lpObj->Type == OBJ_USER && lpSplash->Type != OBJ_NPC)
		{
			bEnableAttack = true;
		}
		else if (lpTargetObj->m_cChaosCastleIndex == lpSplash->m_cChaosCastleIndex && lpTargetObj->m_cChaosCastleIndex != -1)
		{
			bEnableAttack = true;
		}
		else if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && lpObj->VpPlayer2[n].type != OBJ_NPC && lpSplash->MapNumber == MAP_INDEX_CASTLESIEGE && g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
		{
			if (lpObj->m_btCsJoinSide != lpSplash->m_btCsJoinSide && lpSplash->m_btCsJoinSide > 0)
			{
				bEnableAttack = true;
			}
		}

		if (lpSplash->Class >= 678 && lpSplash->Class <= 680)
		{
			bEnableAttack = true;
		}

		if (bEnableAttack == true && lpObj->m_Index != lpSplash->m_Index && gObjCalDistance(lpTargetObj, lpSplash) <= g_SkillAdditionInfo.GetFireScreamExplosionAttackDistance())
		{
			gObjAddMsgSendDelay(lpObj, 54, iTargetIndex, 100, iExplosionDamage);
		}
	}

	return TRUE;
}

BOOL CObjUseSkill::RemoveCloakingEffect(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	gObjRemoveBuffEffect(&gObj[aIndex], BUFFTYPE_INVISABLE);
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140596B00: forward the signed64 hit and signed32 master bonus.
void CObjUseSkill::SpecificSkillAdditionTreat(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf* lpMagic, INT64 iAttackDamage)
{
	WORD bySkillNum = lpMagic->m_Skill;

	if (bySkillNum == AT_SKILL_FIRESCREAM || bySkillNum == 518 || bySkillNum == 520)
	{
		int iAddDamage = 0;

		if (lpMagic->m_Skill == 520)
		{
			iAddDamage = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
		}

		gObjUseSkill.FireScreamExplosionAttack(lpObj, lpTargetObj, iAttackDamage, iAddDamage);
	}
}

int CObjUseSkill::RemoveSpecificSkillState(LPOBJ lpObj, int iSkillNumber)
{
	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	int BuffNum = 0;

	if(iSkillNumber == AT_SKILL_ATTACK)
	{
		BuffNum = 1;
	}
	else if(iSkillNumber == AT_SKILL_DEFENSE)
	{
		BuffNum = 2;
	}

	gObjRemoveBuffEffect(lpObj, BuffNum);
	return true;
}

// 76 Plasma Storm (dump 140596610): the SkillList ReqLevel against the normal level; the living area-skill targets of the viewport
// (1405966BC) within 6 of the caster, the picked target always and the others while under 5 hits: attack proc 53 300 ms later
int CObjUseSkill::SkillFenrirAttack(int aIndex,int aTargetIndex,CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iHitCount = 0;

	if(lpObj->Level < MagicDamageC.GetSkillLevel(lpMagic->m_Skill))	// dump 140596643: ReqLevel of SkillList.xml (110 for Plasma Storm), not 300
	{
		return false;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, &gObj[tObjNum]) < 6 && (tObjNum == aTargetIndex || iHitCount < 5))
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 53, tObjNum, 300, lpMagic->m_Skill, 0);	// dump 140596713
			iHitCount++;
		}
	}

	return true;
}

int CObjUseSkill::SkillInfinityArrow(int aIndex,int aTargetIndex,CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if(lpObj->Class != CLASS_ELF || lpObj->m_PlayerData->ChangeUP == 0)
	{
		return false;
	}

	if(lpObj->m_Index != aTargetIndex)
	{
		return false;
	}

	int Time = g_SkillAdditionInfo.GetInfinityArrowSkillTime();

	gObjAddBuffEffect(lpObj, BUFFTYPE_INFINITY_ARROW, 0, 0, 0, 0, -10);
	GSProtocol.GCMagicAttackNumberSend(lpObj,lpMagic->m_Skill,lpObj->m_Index,1);
	g_Log.Add("[%s][%s] Use Infinity Arrow Skill (Time:%d)(Character Level : %d)(ChangeUp: %d)",
		lpObj->AccountID,lpObj->Name,Time,lpObj->Level,lpObj->m_PlayerData->ChangeUP);

	return true;
}

int CObjUseSkill::GetAddUseMana(LPOBJ lpObj,CMagicInf * lpMagic)
{
	int iRetValue = 0;

	if(lpObj->Class == CLASS_ELF && lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ChangeUP != FALSE && (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INFINITY_ARROW) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INFINITY_ARROW_STR) == TRUE))
	{
		if(lpMagic->m_Skill == AT_SKILL_CROSSBOW
			|| lpMagic->m_Skill == AT_SKILL_BOW
			|| lpMagic->m_Skill == AT_SKILL_ELFHARDEN
			|| lpMagic->m_Skill == AT_SKILL_PENETRATION
			|| lpMagic->m_Skill == AT_SKILL_5CROSSBOW
			|| g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(lpMagic->m_Skill) == 414
			|| lpMagic->m_Skill == 416
			|| lpMagic->m_Skill == 418
			|| lpMagic->m_Skill == 424)
		{
			int iArrowLevel = 0;

			CItem * Right = &lpObj->pInventory[0];
			CItem * Left = &lpObj->pInventory[1];

			if(Right->m_Type >= ITEMGET(4,8) && Right->m_Type <= ITEMGET(4,14)
				|| Right->m_Type == ITEMGET(4,16)
				|| Right->m_Type == ITEMGET(4,18)
				|| Right->m_Type == ITEMGET(4,19)
				|| Right->m_Type == ITEMGET(4,26))
			{
				if(Left->m_Type == ITEMGET(4,7))
				{
					iArrowLevel = Left->m_Level;
				}
			}
			else if(Left->m_Type >= ITEMGET(4,0) && Left->m_Type <= ITEMGET(4,6)
				|| Left->m_Type == ITEMGET(4,17)
				|| Left->m_Type == ITEMGET(4,20)
				|| Left->m_Type == ITEMGET(4,21)
				|| Left->m_Type == ITEMGET(4,22)
				|| Left->m_Type == ITEMGET(4,23)
				|| Left->m_Type == ITEMGET(4,24)
				|| Left->m_Type == ITEMGET(4,25))
			{
				if(Right->m_Type == ITEMGET(4,15))
				{
					iArrowLevel = Right->m_Level;
				}
			}

			if(iArrowLevel == 0)
			{
				iRetValue = g_SkillAdditionInfo.GetInfinityArrowMPConsumptionPlus0();
			}
			else if(iArrowLevel == 1)
			{
				iRetValue = g_SkillAdditionInfo.GetInfinityArrowMPConsumptionPlus1();
			}
			else if(iArrowLevel == 2)
			{
				iRetValue = g_SkillAdditionInfo.GetInfinityArrowMPConsumptionPlus2();
			}
			else if (iArrowLevel == 3)
			{
				iRetValue = g_SkillAdditionInfo.GetInfinityArrowMPConsumptionPlus3();
			}
		}
	}

	return iRetValue;
}
// 223 Explosion / 224 Requiem (dump 140597310) and 774 / 775 Strengtheners (1405224A0), Summoner: (x, y) within the skill distance
// of the caster; the target (or else the first area target that is not a MonsterList trap) within 2 of it is hit 1 s later (attack
// proc 50)
void CObjUseSkill::SkillBookExplosion(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 774 / 775 (dump 1405224A0, 140522579 / 140522659) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	if (this->CalDistance(lpObj->X, lpObj->Y, x, y) > MagicDamageC.GetSkillDistance(lpMagic->m_Skill))
	{
		return;
	}

	int iTarget = -1;

	if (ObjectMaxRange(aTargetIndex) == true && gObj[aTargetIndex].Live == TRUE && gObj[aTargetIndex].MapNumber == lpObj->MapNumber &&
		this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex, bMasterSkill) == true &&
		abs(gObj[aTargetIndex].X - x) <= 2 && abs(gObj[aTargetIndex].Y - y) <= 2)
	{
		iTarget = aTargetIndex;
	}
	else
	{
		for (int n = 0; n < MaxViewportMonster; n++)
		{
			if (lpObj->VpPlayer2[n].state == 0)
			{
				continue;
			}

			int tObjNum = lpObj->VpPlayer2[n].number;

			// the dump skips the MonsterList traps (IsTrap, obj+4215)
			if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObj[tObjNum].m_btIsTrap == 1 ||
				this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false)
			{
				continue;
			}

			if (abs(gObj[tObjNum].X - x) <= 2 && abs(gObj[tObjNum].Y - y) <= 2)
			{
				iTarget = tObjNum;
				break;
			}
		}
	}

	if (iTarget == -1)
	{
		return;
	}

	gObj[iTarget].lpAttackObj = lpObj;
	gObjAddAttackProcMsgSendDelay(lpObj, 50, iTarget, 1000, lpMagic->m_Skill, 0);
}

// 219 Sleep (dump 140597870): magic number; the target the client picked, a living area-skill target of the viewport within the
// skill distance, gets one hit (the sleep comes with the attack); no combo
int CObjUseSkill::SkillSummonerSleep(int aIndex, int aTargetIndex, CMagicInf *lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (tObjNum != aTargetIndex || gCheckSkillDistance(aIndex, aTargetIndex, lpMagic->m_Skill) == FALSE)
		{
			continue;
		}

		gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, 1, 0, 0, FALSE, 0, 0);
		return TRUE;
	}

	return FALSE;
}
// 214 Drain Life (dump 140596E80): invalid target logged; magic number 214, then a delayed hit (700 ms) when the picked target is in
// the viewport, passes the area filter of the S22 skills and gCheckSkillDistance
int CObjUseSkill::SkillDrainLife(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][SkillDrainLife][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return FALSE;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_DRAIN_LIFE, aTargetIndex, TRUE);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false || tObjNum != aTargetIndex)
		{
			continue;
		}

		if (gCheckSkillDistance(aIndex, aTargetIndex, AT_SKILL_DRAIN_LIFE) == FALSE)
		{
			continue;
		}

		gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 700, lpMagic->m_Skill, 0);
		break;
	}

	return TRUE;
}
int CObjUseSkill::SkillDamageReflect(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{	
	if(!ObjectMaxRange(aIndex))
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];

	int Index = aIndex;

	if(ObjectMaxRange(aTargetIndex))
	{
		Index = aTargetIndex;
	}

	int RefDmg = 0;
	int Time = 0;

	if ( gObj[aIndex].m_PlayerData->ISBOT == true )
	{
		Time = g_BotSystem.GetSkillTime(aIndex, lpMagic->m_Skill);
	}

	// DamageReflection(oPlayer, oTarget) -> Reflect, Time
	g_LuaSkill.Call(lpObj->Class, "DamageReflection", "uu>ii", lpObj, &gObj[aTargetIndex], &RefDmg, &Time);

	gObjAddBuffEffect(&gObj[Index], BUFFTYPE_DAMAGE_REFLECT, EFFECTTYPE_DAMAGEREFLECT, RefDmg, 0, 0, Time);
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, Index, 1);

	return TRUE;
}
// S22 Summoner fields (SummonerRenewal, dump CObjUseSkill::SkillWeakness 140597C90 / SkillEnervation 140597FA0 and
// CMasterLevelSkillTreeSystem::MLS_SkillStrengthen* 140519D70 / 14051A0E0, MLS_SkillMastery* 14051A440 / 14051A7E0): Weakness
// 221 / 459 / 772 summons monster 821 and Enervation 222 / 460 / 773 monster 822 on the caster spot (not in a safe zone) for the
// skill Duration seconds, field level 1 / 2 / 3. Its MagicDamageMin is FormulaData Character 7 / 8 of the total energy (+ the
// strengthener value, the mastery adds its parent value and keeps its own in MagicDamageMax), its CurseDamageMin the debuff
// seconds (10, + the master level of the skill for 2 / 3); SummonerFieldProcess gives the debuff around it
int CObjUseSkill::SkillSummonerField(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iSkill = lpMagic->m_Skill;
	bool bEnervation = iSkill == AT_SKILL_INNOVATION || iSkill == 460 || iSkill == 773;
	int iClass = bEnervation ? 822 : 821;
	short sLevel = (iSkill == 459 || iSkill == 460) ? 2 : ((iSkill == 772 || iSkill == 773) ? 3 : 1);
	static const char * s_Tag[2][3] = { { "WEAKNESS", "WEAKNESS_MLS1", "WEAKNESS_MLS2" }, { "ENERVATION", "ENERVATION_MLS1", "ENERVATION_MLS2" } };
	const char * szTag = s_Tag[bEnervation ? 1 : 0][sLevel - 1];

	if ((MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y) & 1) != 0)
	{
		return FALSE;
	}

	// dump 14051A59C / 14051A92F: the mastery fields (772 / 773) need the learned parent 459 / 460, whose level gives the
	// debuff seconds. The dump looks for it after gObjSetMonster and returns without gObjDel, leaving that monster object
	// allocated and never placed; ours checks it before taking the object
	CMagicInf * lpParentMagic = NULL;

	if (sLevel == 3)
	{
		lpParentMagic = gObjGetMagicSearch(lpObj, bEnervation ? 460 : 459);

		if (lpParentMagic == NULL)
		{
			return FALSE;
		}
	}

	int iIndex = gObjAddCallMon();

	if (iIndex < 0)
	{
		return FALSE;
	}

	LPOBJ lpField = &gObj[iIndex];

	if (gObjSetMonster(iIndex, iClass) == FALSE)
	{
		g_Log.Add("[SummonerRenewal][%s][%s][%s] Use Fail!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]", lpObj->AccountID, lpObj->Name, szTag,
			iClass, iIndex, lpField->MapNumber, lpField->X, lpField->Y);
		gObjDel(iIndex);
		return FALSE;
	}

	double dEnergy = lpObj->m_PlayerData->Energy + lpObj->AddEnergy;
	double dValue = 0.0;
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, bEnervation ? 8 : 7, &dEnergy, 1, dValue);
	int iValue2 = 0;

	if (sLevel == 2)
	{
		dValue += g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(iSkill), lpMagic->m_Level);
	}
	else if (sLevel == 3)
	{
		dValue += g_SkillTree4th.GetBrandSkillValue(lpObj, iSkill, 1);	// dump 14051A687: value of the brand (parent) skill
		iValue2 = (int)g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(iSkill), lpMagic->m_Level);
	}

	lpField->X = lpObj->X;
	lpField->Y = lpObj->Y;
	lpField->MTX = lpObj->X;
	lpField->MTY = lpObj->Y;
	lpField->TX = lpObj->X;
	lpField->TY = lpObj->Y;
	lpField->StartX = (BYTE)lpObj->X;
	lpField->StartY = (BYTE)lpObj->Y;
	lpField->MapNumber = lpObj->MapNumber;
	lpField->m_bGMSummon = false;	// dump 140597E0C / 140519F03 (obj+3905)
	lpField->m_PosNum = -1;	// dump 140597E14 / 140519F0B (obj+2320): no MonsterSetBase position (gObjCharZeroSet leaves 0)
	lpField->m_iSkillSummonOwner = aIndex;
	lpField->Level = sLevel;
	lpField->m_iSkillSummonDuration = MagicDamageC.GetSkillKeepTime(iSkill);	// seconds for these skills (the dump keeps the raw value)
	lpField->m_MagicDamageMin = (int)dValue;
	lpField->m_MagicDamageMax = iValue2;
	lpField->m_CurseDamageMin = (sLevel == 1) ? 10 : ((sLevel == 3) ? lpParentMagic->m_Level + 10 : lpMagic->m_Level + 10);	// dump 140519FE6 own level, 14051A6F2 parent level
	lpField->m_Attribute = 65;
	lpField->MaxRegenTime = 0;
	lpField->Dir = rand() % 8;
	lpField->m_dwSkillSummonTime = GetTickCount64();

	g_Log.Add("[SummonerRenewal][%s][%s][%s] Use Success!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]", lpObj->AccountID, lpObj->Name, szTag,
		iClass, iIndex, lpField->MapNumber, lpField->X, lpField->Y);
	return TRUE;
}

bool CObjUseSkill::IsSummonerField(LPOBJ lpObj)
{
	return lpObj->Type == OBJ_MONSTER && (lpObj->Class == 821 || lpObj->Class == 822) && lpObj->m_Attribute == 65;
}

// every second (dump gObjSecondProc_2 for the timeout, 140682F80 for the debuff): after its seconds the field goes away, else the
// characters and monsters at most 3 steps from it the caster may hit (dump 14069FAA0, outside a safe zone) get Weakness 76 /
// 162 / 304 (effect 29, + 113 for the mastery) or Enervation 77 / 163 / 305 (effect 30, + 114) by the field level, unless a
// stronger one is on
// 140682F80 also has a case for the attribute 65 field 708 Paralyze Barrier (buff 209 by level 1, 210 by level 2, removed in
// gObjSecondProc_2 140687460 off 3 steps of a 708) that is not ported: its only creator is MLS_SkillParalyze 14051F380, reached
// by the master skills 661 / 662 (dump 140510460), which are in neither the S22 SkillList nor the skill trees; 1404295BB is in
// gObjMonsterProcess 1404292C0, whose only 708 use (140429734) skips the AI of the classes 708 / 735 / 747: it creates nothing
void CObjUseSkill::SummonerFieldProcess(LPOBJ lpField)
{
	if (lpField->Live == FALSE)
	{
		return;
	}

	bool bEnervation = lpField->Class == 822;

	if (GetTickCount64() - lpField->m_dwSkillSummonTime > (ULONGLONG)(1000LL * lpField->m_iSkillSummonDuration))
	{
		g_Log.Add(bEnervation ? "[SummonerRenewal][EnervationFieldTimeout] FieldClass : [%d], FieldIndex : [%d], Map[%d], X[%d], Y[%d]" :
			"[SummonerRenewal][WeaknessFieldTimeout] FieldClass : [%d], FieldIndex : [%d], Map[%d], X[%d], Y[%d]", lpField->Class, lpField->m_Index,
			lpField->MapNumber, lpField->X, lpField->Y);
		gObjDel(lpField->m_Index);
		return;
	}

	if (ObjectMaxRange(lpField->m_iSkillSummonOwner) == false || lpField->Level < 1 || lpField->Level > 3)
	{
		return;
	}

	static const int s_Buff[2][3] = { { BUFFTYPE_CURSED_ATTACK_DOWN, BUFFTYPE_WEAKEN, BUFFTYPE_WEAKNESS_MASTERY },
		{ BUFFTYPE_CURSED_DEFENSE_DOWN, BUFFTYPE_INNOVATE, BUFFTYPE_INNOVATION_MASTERY } };
	LPOBJ lpOwner = &gObj[lpField->m_iSkillSummonOwner];
	int iBuff = s_Buff[bEnervation ? 1 : 0][lpField->Level - 1];
	bool bMastery = lpField->Level == 3;
	int iSkill = bEnervation ? AT_SKILL_INNOVATION : AT_SKILL_WEAKNESS;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpField->VpPlayer2[n].state == 0 || ObjectMaxRange(lpField->VpPlayer2[n].number) == false || lpField->VpPlayer2[n].number == lpOwner->m_Index)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[lpField->VpPlayer2[n].number];

		if ((lpTargetObj->Type != OBJ_USER && lpTargetObj->Type != OBJ_MONSTER) || lpTargetObj->Live == FALSE || gObjCalDistance(lpField, lpTargetObj) > 3)
		{
			continue;
		}

		if (this->IsSummonerFieldTarget(lpField, lpTargetObj) == false)	// dump 14069FAA0
		{
			continue;
		}

		if (gObjCheckPowerfulEffect(lpTargetObj, iBuff, lpField->m_MagicDamageMin, bMastery ? lpField->m_MagicDamageMax : 0) == TRUE)
		{
			continue;
		}

		gObjAddBuffEffect(lpTargetObj, iBuff, bEnervation ? EFFECTTYPE_CURSED_DEFENSEDOWN : EFFECTTYPE_CURSED_ATTACKDOWN, lpField->m_MagicDamageMin,
			bMastery ? (bEnervation ? 114 : 113) : 0, bMastery ? lpField->m_MagicDamageMax : 0, lpField->m_CurseDamageMin);
	}
}


int CObjUseSkill::SkillChainLighting(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	if (!ObjectMaxRange(aIndex))
	{
		return FALSE;
	}

	if (!ObjectMaxRange(aTargetIndex))
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	BOOL EnableAttack = FALSE;
	int count = 0;
	int DuelIndex = gObj[aIndex].m_iDuelUser;
	int nChainTarget[3];

	nChainTarget[0] = -1;
	nChainTarget[1] = -1;
	nChainTarget[2] = -1;

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, 1);
	
	if(!gCheckSkillDistance(aIndex, aTargetIndex, lpMagic->m_Skill))
	{
		return 0;
	}

	nChainTarget[0] = aTargetIndex;

	while(true)
	{
		if(lpObj->VpPlayer2[count].state != 0)
		{
			int tObjNum = lpObj->VpPlayer2[count].number;

			if(tObjNum >= 0)
			{
				EnableAttack = 0;

				if(lpObj->VpPlayer2[count].type == OBJ_MONSTER && gObj[tObjNum].m_RecallMon < 0)
				{
					EnableAttack = 1;
				}
				else if(tObjNum == aTargetIndex || DuelIndex == tObjNum)
				{
					EnableAttack = 1;
				}

				else if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && gObj[tObjNum].Type != OBJ_NPC &&
				 		gObj[tObjNum].MapNumber == MAP_INDEX_CASTLESIEGE &&
						g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE )
				{
					EnableAttack = 1;
				}

				else
				{
					int CallMonIndex = gObj[tObjNum].m_Index;

					if(gObj[tObjNum].Type == OBJ_MONSTER && gObj[tObjNum].m_RecallMon >= 0)
					{
						CallMonIndex = gObj[gObj[tObjNum].m_RecallMon].m_Index;
					}

					if(gObjTargetGuildWarCheck(lpObj,&gObj[CallMonIndex])==1)
					{
						EnableAttack = 1;
					}

					if ( gObj[tObjNum].Class >= 678 && gObj[tObjNum].Class <= 680 )
					{
						EnableAttack = 1;
					}
				}

				if(EnableAttack == TRUE)
				{
					if(gObj[tObjNum].X >= gObj[aTargetIndex].X-1 && gObj[tObjNum].X <= gObj[aTargetIndex].X+1
						&& gObj[tObjNum].Y >= gObj[aTargetIndex].Y-1 && gObj[tObjNum].Y <= gObj[aTargetIndex].Y+1)
					{
						nChainTarget[1] = tObjNum;

						if (nChainTarget[2] != -1)
							break;

					}
					else if(gObj[tObjNum].X >= gObj[aTargetIndex].X-2 && gObj[tObjNum].X <= gObj[aTargetIndex].X+2
						&& gObj[tObjNum].Y >= gObj[aTargetIndex].Y-2 && gObj[tObjNum].Y <= gObj[aTargetIndex].Y+2)
					{
						nChainTarget[2] = tObjNum;

						if (nChainTarget[1] != -1)
							break;
					}
				}
			}
		}

		count++;
		if(count > MAX_VIEWPORT-1)
			break;
	}

	if ( nChainTarget[2] == -1 )
		nChainTarget[2] = nChainTarget[1];

	if ( nChainTarget[1] == -1 )
	{
		nChainTarget[1] = nChainTarget[0];
		nChainTarget[2] = nChainTarget[0];
	}

	PMSG_CHAIN_MAGIC pMsg;
	pMsg.MagicNumberH = HIBYTE(lpMagic->m_Skill);
	pMsg.MagicNumberL = LOBYTE(lpMagic->m_Skill);
	pMsg.wUserIndex = aIndex;
	pMsg.nCount = 3;

	char SendByte[256];
	int nOffset = sizeof(PMSG_CHAIN_MAGIC);

	PMSG_CHAIN_MAGIC_OBJECT pMagicObj;

	for (int i = 0; i < 3; i++)
	{
		pMagicObj.nTargetIndex = nChainTarget[i];

		memcpy(&SendByte[nOffset], &pMagicObj, sizeof(PMSG_CHAIN_MAGIC_OBJECT));
		nOffset += sizeof(PMSG_CHAIN_MAGIC_OBJECT);
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x0A, nOffset);
	memcpy(&SendByte, &pMsg, sizeof(pMsg));

	if(lpObj->Type == OBJ_USER)
	{
		IOCP.DataSend(aIndex, (LPBYTE)SendByte, nOffset);
	}

	GSProtocol.MsgSendV2(lpObj, (LPBYTE)SendByte, nOffset);

	for (int i = 0; i < 3; i++)
	{
		gObjAddAttackProcMsgSendDelay(lpObj, 50, nChainTarget[i], 200 * i + 200, lpMagic->m_Skill, i + 1);
	}

	return 1;
		
}

// 232 Strike of Destruction (dump 140598A50): the area attack of dump 140598570 around (x, y), 500 ms delay, with the combo
int CObjUseSkill::SkillBlowOfDestruction(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, int aTargetIndex, BOOL bCombo)
{
	return this->SkillAreaMonsterAttack(aIndex, lpMagic, x, y, aTargetIndex, 500, bCombo);
}

// dump 140598570: area attack around (x, y) when the spot is within the skill distance of the caster: area filter of the S22
// skills inside the box of the skill distance, the first 4 targets (8 for 237) always, 50% up to 8 (12), none after. With a delay:
// 237 of Medusa (561 / 921) freezes (buff 56, 3 s) and hits once, 237 of anyone else hits twice by message 64, the rest once by
// message 50, and a combo shows the effect 59 per target. Without delay: one hit, Dragon Roar / Phoenix Shot / 560 four hits (hit
// index 0..3), Phoenix Shot out of safe zones 10% for defense rate -50 on monsters / -20 on players (buff 132, 10 s)
// S22 IGC.GameServer_R_dump.exe sub_140598570; local correction bounds caster and viewport indices before access.
int CObjUseSkill::SkillAreaMonsterAttack(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, int aTargetIndex, int AttackDelay, BOOL bCombo)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	int HitCount = (lpMagic->m_Skill == AT_SKILL_GIGANTIC_STORM) ? 8 : 4;
	int MaxHitCount = (lpMagic->m_Skill == AT_SKILL_GIGANTIC_STORM) ? 12 : 8;
	int CurrHitCount = 0;

	if (this->CalDistance(x, y, lpObj->X, lpObj->Y) > iDistance)
	{
		return TRUE;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (lpTarget->Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (lpTarget->X < x - iDistance || lpTarget->X > x + iDistance || lpTarget->Y < y - iDistance || lpTarget->Y > y + iDistance)
		{
			continue;
		}

		lpTarget->lpAttackObj = lpObj;
		CurrHitCount++;

		BOOL bAttack = (CurrHitCount <= HitCount) ? TRUE : (rand() % 2);

		if (CurrHitCount > MaxHitCount || bAttack == FALSE)
		{
			continue;
		}

		if (AttackDelay != 0)
		{
			if (lpMagic->m_Skill == AT_SKILL_GIGANTIC_STORM && lpObj->Class != 561 && lpObj->Class != 921)
			{
				for (int i = 0; i < 2; i++)
				{
					gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, AttackDelay, lpMagic->m_Skill, bCombo, i, 2);
				}
			}
			else
			{
				if (lpMagic->m_Skill == AT_SKILL_GIGANTIC_STORM && gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_FREEZE) == FALSE)
				{
					lpTarget->DelayActionTime = 800;
					lpTarget->DelayLevel = 1;
					lpTarget->lpAttackObj = lpObj;
					gObjAddBuffEffect(lpTarget, BUFFTYPE_FREEZE, 0, 0, 0, 0, 3);
				}

				gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, AttackDelay, lpMagic->m_Skill, bCombo);
			}

			if (bCombo != FALSE)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, 59, aIndex, TRUE);
			}
		}
		else if (lpMagic->m_Skill != AT_SKILL_DRAGON_ROAR && lpMagic->m_Skill != AT_SKILL_PHOENIX_SHOT && lpMagic->m_Skill != 560)
		{
			gObjAttack(lpObj, lpTarget, lpMagic, 1, 0, 0, 0, 0, 0);
		}
		else
		{
			BYTE btAttr = MapC[lpTarget->MapNumber].GetAttr(lpTarget->X, lpTarget->Y);

			if ((btAttr & 1) == 0 && lpMagic->m_Skill == AT_SKILL_PHOENIX_SHOT && rand() % 100 < 10)
			{
				int Dec = (lpTarget->Type == OBJ_MONSTER) ? 50 : ((lpTarget->Type == OBJ_USER) ? 20 : 0);

				gObjAddBuffEffect(lpTarget, BUFFTYPE_MONK_DECREASE_DEFENSE_RATE, EFFECTTYPE_DECREASE_DEFENSE_RATE, Dec, 0, 0, 10);
			}

			for (int i = 0; i < 4; i++)
			{
				gObjAttack(lpObj, lpTarget, lpMagic, (i == 0) ? 1 : 0, 1, 0, 0, i, 0, TRUE, 4);
			}
		}
	}

	return TRUE;
}

// 225 Rageul (dump 1405984D0, also gObjStateProc message 59 with DefMagicInf[225]): magic number, then one area attack around
// (x, y) (dump 140598570, no delay, no combo); S22 has no follow-up waves
void CObjUseSkill::NewSkillProc(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, int aTargetIndex, int aMsgSubCode, BOOL bCombo)
{
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);

	this->SkillAreaMonsterAttack(aIndex, lpMagic, x, y, aTargetIndex, 0, FALSE);
}

// 230 Lightning Shock (dump 1405982B0): magic number, area filter of the S22 skills closer than 7 to the caster, a delayed hit
// (250 ms) for the first 5 targets, 50% for the 6th..12th, none after
void CObjUseSkill::SkillLightingShock(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int HitCount = 0;

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, &gObj[tObjNum]) >= 7)
		{
			continue;
		}

		HitCount++;

		if (HitCount > 12 || (HitCount > 5 && (rand() % 2) != 1))
		{
			continue;
		}

		gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 250, lpMagic->m_Skill, 0);
	}
}

// 233 Expansion of Wizardry (dump 140599580): players only; a bot gives its owner 20 for the bot time, a player needs the class
// of the skill and gets ExpansionOfWizardry of the script (value, time)
int CObjUseSkill::SkillMagicCircle(int aIndex, int aTargetIndex, CMagicInf *lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	if (lpObj->m_PlayerData->ISBOT == true)
	{
		if (ObjectMaxRange(lpObj->BuffPlayerIndex) == false)
		{
			return 0;
		}

		gObjAddBuffEffect(&gObj[lpObj->BuffPlayerIndex], BUFFTYPE_MAGIC_POWER_INC, EFFECTTYPE_MAGICPOWER_INC, 20, 0, 0, g_BotSystem.GetSkillTime(aIndex, lpMagic->m_Skill));
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, lpObj->BuffPlayerIndex, 1);
		return 1;
	}

	if (MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->m_PlayerData->ChangeUP, lpMagic->m_Skill) != TRUE)
	{
		return 0;
	}

	int iEffect = 0;
	int iTime = 0;

	// ExpansionOfWizardry(oPlayer) -> SkillEffect, SkillTime
	g_LuaSkill.Call(lpObj->Class, "ExpansionOfWizardry", "u>ii", lpObj, &iEffect, &iTime);

	gObjAddBuffEffect(lpObj, BUFFTYPE_MAGIC_POWER_INC, EFFECTTYPE_MAGICPOWER_INC, iEffect, 0, 0, iTime);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, lpObj->m_Index, 1);
	return 1;
}

// 234 Recovery (dump 140599370): SD of the target (the caster itself while the target duels) by Scripts\Skills Recovery,
// aggro of the caster on the AI monsters of its viewport
int CObjUseSkill::SkillShieldRefill(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	int skillSuccess = true;
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];
	int skill_level = lpMagic->m_Level;

	if(lpTargetObj->Type != OBJ_USER && lpTargetObj->m_RecallMon == -1)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, 0);
		return 0;
	}

	if(lpObj->Class != CLASS_ELF)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, 0);
		return 0;
	}

	if ((CC_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL) && lpObj->m_Index != lpTargetObj->m_Index)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, 0);
		return 0;
	}

	if(gObjDuelCheck(lpTargetObj) != 0) //nice trick
	{
		lpTargetObj = lpObj;
	}

	if(lpTargetObj->iShield < lpTargetObj->iAddShield + lpTargetObj->iMaxShield)
	{
		double skill_shield = 0.0; // lpObj->m_PlayerData->Energy / 4 + lpObj->Level;

		// dump 140599477: Recovery(oPlayer, oTarget) -> SD, fixed function name (not the skill map of the script)
		g_LuaSkill.Call(lpObj->Class, "Recovery", "uu>d", lpObj, lpTargetObj, &skill_shield);

		lpTargetObj->iShield += skill_shield;
		if(lpTargetObj->iShield > lpTargetObj->iAddShield + lpTargetObj->iMaxShield)
		{
			lpTargetObj->iShield = lpTargetObj->iAddShield + lpTargetObj->iMaxShield;
		}
		if(lpTargetObj->Type == OBJ_USER)
		{
			GSProtocol.GCReFillSend(lpTargetObj->m_Index, lpTargetObj->Life, 0xFF, 0, lpTargetObj->iShield);
			GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_SD_RECOVERY, lpTargetObj->m_Index, 1);

			for(int n = 0; n < MAX_VIEWPORT; n++)
			{
				// dump 14059951E: the viewport number is checked with ObjectMaxRange before gObj is indexed
				if(lpObj->VpPlayer2[n].type == OBJ_MONSTER && lpObj->VpPlayer2[n].state != 0 && ObjectMaxRange(lpObj->VpPlayer2[n].number) == true)
				{
					LPOBJ lpMonster = &gObj[lpObj->VpPlayer2[n].number];
					if(lpMonster->m_iCurrentAI != 0)
					{
						lpMonster->m_Agro->IncAgro(lpObj->m_Index, lpObj->m_PlayerData->Energy / 5 / 40);
					}
				}
			}
		}
	}
	else
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_SD_RECOVERY, lpTargetObj->m_Index, 0);
	}

	return 1;
}

// 237 Gigantic Storm (dump 140598C40): the area attack of dump 140598570 around (x, y), 400 ms delay, no combo
int CObjUseSkill::SkillGiganticStorm(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	return this->SkillAreaMonsterAttack(aIndex, lpMagic, x, y, aTargetIndex, 400, FALSE);
}

void CObjUseSkill::SkillFrustrum3(int aIndex, float fangle, float tx1, float ty1, float tx2, float ty2)
{
	LPOBJ lpObj = &gObj[aIndex];

	vec3_t p[4];
	Vector(-tx1 , ty1, 0.f,p[0]);
	Vector( tx1 , ty1, 0.f,p[1]);
	Vector( tx2 , ty2, 0.f,p[2]);
	Vector(-tx2 , ty2, 0.f,p[3]);

	vec3_t Angle;
	Vector(0.f,0.f,fangle*360/(BYTE)255,Angle);

	float Matrix[3][4];
	vec3_t vFrustrum[4];
	
	AngleMatrix(Angle,Matrix);

	for(int i = 0; i < 4; i++)
	{
		VectorRotate(p[i],Matrix,vFrustrum[i]);

		lpObj->fSkillFrustrumX[i] = (int)vFrustrum[i][0] + lpObj->X;
		lpObj->fSkillFrustrumY[i] = (int)vFrustrum[i][1] + lpObj->Y;
	}
}

// 235 Five Shot (dump 140598C80): frustum (6, 7, 1, 0) and five lines of the client angle; area filter of the S22 skills, one hit
// per line that passes within 4 of the target
int CObjUseSkill::SkillFiveShot(int aIndex, CMagicInf *lpMagic, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	this->SkillFrustrum3(aIndex, TargetPos, 6.0f, 7.0f, 1.0f, 0);

	vec3_t Angle;
	Vector(0.f, 6.0f, 0.f, Angle);

	vec3_t p[4];
	Vector(0.f, 0.f, 40.0f, p[0]);
	Vector(0.f, 0.f, 20.0f, p[1]);
	Vector(0.f, 0.f, 340.0f, p[2]);
	Vector(0.f, 0.f, 320.0f, p[3]);

	float Matrix[3][4];
	vec3_t vFrustrum[5];

	AngleMatrix(p[0], Matrix);
	VectorRotate(Angle, Matrix, vFrustrum[0]);
	AngleMatrix(p[1], Matrix);
	VectorRotate(Angle, Matrix, vFrustrum[1]);
	Vector(0.f, 6.0f, 0.f, vFrustrum[2]);
	AngleMatrix(p[2], Matrix);
	VectorRotate(Angle, Matrix, vFrustrum[3]);
	AngleMatrix(p[3], Matrix);
	VectorRotate(Angle, Matrix, vFrustrum[4]);

	Vector(0.f, 0.f, (TargetPos * 360 / (BYTE)255), p[0]);
	AngleMatrix((float*)p, Matrix);

	int Value1[5];
	int Value2[5];
	vec3_t vFrustrum2[5];

	for (int i = 0; i < 5; i++)
	{
		VectorRotate(vFrustrum[i], Matrix, vFrustrum2[i]);

		Value1[i] = (int)vFrustrum2[i][0] + lpObj->X;
		Value2[i] = (int)vFrustrum2[i][1] + lpObj->Y;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		for (int j = 0; j < 5; j++)
		{
			int Value3 = ((Value1[j] - lpObj->X) * (gObj[tObjNum].Y - lpObj->Y)) - ((Value2[j] - lpObj->Y) * (gObj[tObjNum].X - lpObj->X));

			if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != FALSE && Value3 > -5 && Value3 < 5)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, 1, 0, 0, 0, 0, 0);
			}
		}
	}

	return 1;
}

// 238 Chaotic Diseier (dump 140599710): frustum (2, 7, 2, 0) of the client angle, area filter of the S22 skills, a delayed hit
// (200 ms) each and a second one (300 ms) on the picked target
int CObjUseSkill::SkillBirds(int aIndex, CMagicInf *lpMagic, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	this->SkillFrustrum3(aIndex, TargetPos, 2.0f, 7.0f, 2.0f, 0.0f);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != TRUE)
		{
			continue;
		}

		gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 200, lpMagic->m_Skill, 0);

		if (ObjectMaxRange(aTargetIndex) == true && tObjNum == aTargetIndex)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 300, lpMagic->m_Skill, 0);
		}
	}

	return 1;
}

// 236 Flame Strike (dump 140598A90): frustum (2, 4, 5, 0) of the client angle, area filter of the S22 skills within the skill
// distance; two delayed hits by message 64 (550 / 1100 ms, hit index 0 / 1 of 2), from the ninth target a 50% chance
int CObjUseSkill::SkillFlameStrike(int aIndex, CMagicInf *lpMagic, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int HitCount = 0;

	this->SkillFrustrum3(aIndex, TargetPos, 2.0f, 4.0f, 5.0f, 0.0f);

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != TRUE || gObjCalDistance(lpObj, &gObj[tObjNum]) > MagicDamageC.GetSkillDistance(lpMagic->m_Skill))
		{
			continue;
		}

		if (HitCount < 8 || (rand() % 2) != 0)
		{
			for (int i = 0; i < 2; i++)
			{
				gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 550 * (i + 1), lpMagic->m_Skill, 0, i, 2);
			}
		}

		HitCount++;
	}

	return TRUE;
}

// 218 Berserker (dump 140598410): a toggle, buff 81 without effects until it is cancelled (a bot puts it on its buffed player);
// CObjCalCharacter::CalcBerserkerDarkness gives its wizardry, attack speed, life and defense
int CObjUseSkill::SkillSwordPower(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	if(!ObjectMaxRange(aIndex))
		return 0;

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = lpObj;

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == true && lpObj->BuffPlayerIndex != -1)
	{
		if (ObjectMaxRange(lpObj->BuffPlayerIndex) == false)
		{
			return 0;
		}

		lpTargetObj = &gObj[lpObj->BuffPlayerIndex];
	}

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BERSERKER, 0, 0, 0, 0, -10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, 218, lpObj->m_Index, TRUE);

	return 1;
}

// 266 Ignore Defense (dump 14059A170): effect and seconds from RageFighter.lua IgnoreDefense
int CObjUseSkill::SkillMonkBuff(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	if (lpObj->Class != CLASS_RAGEFIGHTER)
	{
		return 0;
	}

	if (lpMagic == NULL)
	{
		return 0;
	}

	if (lpMagic->m_Skill != AT_SKILL_REDARMOR_IGNORE)
	{
		return 0;
	}

	int iEffect = 0;
	int iTime = 0;

	// IgnoreDefense(oPlayer) -> SkillEffect, SkillTime
	g_LuaSkill.Call(lpObj->Class, "IgnoreDefense", "u>ii", lpObj, &iEffect, &iTime);

	gObjAddBuffEffect(lpObj, BUFFTYPE_MONK_IGNORE_ENEMY_DEFENSE, EFFECTTYPE_IGNORE_OPPONENT_DEFENSE, iEffect, 0, 0, iTime);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, lpObj->m_Index, TRUE);

	return 1;
}

// 267 Increase Health / 268 Increase Block (dump 14059A260): party members on the map within PartySkillRange, effect and seconds
// from RageFighter.lua IncreaseHealth / IncreaseBlock (caster, member) for each of them
int CObjUseSkill::SkillMonkBuffApplyParty(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER && lpObj->m_RecallMon == -1)
	{
		return FALSE;
	}

	if (lpObj->Class != CLASS_RAGEFIGHTER)
	{
		return FALSE;
	}

	int partynum = lpObj->PartyNumber;
	int partyindex[MAX_USER_IN_PARTY];

	memset(partyindex, -1, sizeof(partyindex));

	if (partynum != -1)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int index = gParty.m_PartyS[partynum].Number[i];

			if (index >= 0 && index < g_ConfigRead.server.GetObjectMax())
			{
				LPOBJ lpPartyObj = &gObj[index];

				if (lpPartyObj->MapNumber == lpObj->MapNumber && gObjCalDistance(lpObj, lpPartyObj) <= this->m_SkillData.PartySkillRange)
				{
					partyindex[i] = index;
				}
			}
		}
	}

	int iEffect = 0;
	int iTime = 0;

	if (partynum == -1)
	{
		if (lpMagic->m_Skill == AT_SKILL_FITNESS)
		{
			// IncreaseHealth(oPlayer, oTarget) -> SkillEffect, SkillTime
			g_LuaSkill.Call(lpObj->Class, "IncreaseHealth", "uu>ii", lpObj, lpObj, &iEffect, &iTime);
			gObjAddBuffEffect(lpObj, BUFFTYPE_MONK_INCREASE_HEALTH, EFFECTTYPE_MONK_VITALITY, iEffect, 0, 0, iTime);
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
			gObjCalCharacter.CalcCharacter(aIndex);
		}
		else if (lpMagic->m_Skill == AT_SKILL_DSRINCREASE)
		{
			// IncreaseBlock(oPlayer, oTarget) -> SkillEffect, SkillTime
			g_LuaSkill.Call(lpObj->Class, "IncreaseBlock", "uu>ii", lpObj, lpObj, &iEffect, &iTime);
			gObjAddBuffEffect(lpObj, BUFFTYPE_MONK_INCREASE_DEFENSE_RATE, EFFECTTYPE_IMPROVE_DEFENSE_RATE, iEffect, 0, 0, iTime);
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
		}

		return TRUE;
	}

	for (int j = 0; j < MAX_USER_IN_PARTY; j++)
	{
		if (ObjectMaxRange(partyindex[j]) == FALSE)
		{
			continue;
		}

		LPOBJ lpPartyObj = &gObj[partyindex[j]];

		if (lpMagic->m_Skill == AT_SKILL_FITNESS)
		{
			g_LuaSkill.Call(lpObj->Class, "IncreaseHealth", "uu>ii", lpObj, lpPartyObj, &iEffect, &iTime);
			gObjAddBuffEffect(lpPartyObj, BUFFTYPE_MONK_INCREASE_HEALTH, EFFECTTYPE_MONK_VITALITY, iEffect, 0, 0, iTime);
			GSProtocol.GCMagicAttackNumberSend(lpPartyObj, lpMagic->m_Skill, partyindex[j], TRUE);
			gObjCalCharacter.CalcCharacter(partyindex[j]);
		}
		else if (lpMagic->m_Skill == AT_SKILL_DSRINCREASE)
		{
			g_LuaSkill.Call(lpObj->Class, "IncreaseBlock", "uu>ii", lpObj, lpPartyObj, &iEffect, &iTime);
			gObjAddBuffEffect(lpPartyObj, BUFFTYPE_MONK_INCREASE_DEFENSE_RATE, EFFECTTYPE_IMPROVE_DEFENSE_RATE, iEffect, 0, 0, iTime);
			GSProtocol.GCMagicAttackNumberSend(lpPartyObj, lpMagic->m_Skill, partyindex[j], TRUE);
		}
	}

	return TRUE;
}

// 260..263 (dump 14059A6D0): Large Blower / Upper Beast / Chain Drive / Dark Side on the target the client picked, validated with
// IsFriendlyTarget, IsAreaSkillTarget (viewport slot -1 = that target) and the skill distance from the caster; 4 / 2 / 4 / 2 hits
// and a 5% debuff of 10 seconds: 260 attack down 5, 261 defense down 10, 262 cold (not in a safe zone, a PvP map or on monsters).
// The dump has no Dark Side target list check here nor in UseSkill / RunningSkill: every target the client sends is one cast
int CObjUseSkill::SkillMonkBarrageJustOneTarget(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if ( ObjectMaxRange(aTargetIndex) == FALSE )
	{
		g_Log.Add("[InvalidTargetIndex][SkillMonkBarrageJustOneTarget] Index :%d , AccountID : %s", aIndex, gObj[aIndex].AccountID);
		return FALSE;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if ( this->IsFriendlyTarget(lpObj, lpTargetObj) == true )
	{
		return FALSE;
	}

	if ( this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == false )
	{
		return FALSE;
	}

	int nDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if ( g_MasterLevelSkillTreeSystem.MLS_CalDistance(lpObj->X, lpObj->Y, lpTargetObj->X, lpTargetObj->Y) > nDistance )
	{
		return FALSE;
	}

	int HitCount = 0;

	switch ( lpMagic->m_Skill )
	{
		case AT_SKILL_LARGE_BLOWER:
			HitCount = 4;
			break;
		case AT_SKILL_UPPER_BEAST:
			HitCount = 2;
			break;
		case AT_SKILL_CHAIN_DRIVE:
			HitCount = 4;
			break;
		case AT_SKILL_DARK_SIDE:
			HitCount = 2;
			break;
	}

	if ( lpMagic->m_Skill == AT_SKILL_CHAIN_DRIVE && rand()%100 < 5 )
	{
		BYTE btAttr = MapC[lpTargetObj->MapNumber].GetAttr(lpTargetObj->X, lpTargetObj->Y);

		if ( (btAttr & 1) != 1 && g_MapAttr.GetPvPState(lpTargetObj->MapNumber) == 0 && lpTargetObj->Type != OBJ_MONSTER )
		{
			lpTargetObj->lpAttackObj = lpObj;
			lpTargetObj->DelayActionTime = 1000;
			lpTargetObj->DelayLevel = 1;

			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_COLD, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, 10, lpObj->m_Index);	// the caster is told (14059A8A6)
		}
	}

	else if ( lpMagic->m_Skill == AT_SKILL_UPPER_BEAST && rand()%100 < 5 )
	{
		gObjAddBuffEffect(lpTargetObj, BUFFTYPE_DEFENSE_POWER_DEC, EFFECTTYPE_DECREASE_DEFENSE, 10, 0, 0, 10);
	}

	else if ( lpMagic->m_Skill == AT_SKILL_LARGE_BLOWER && rand()%100 < 5 )
	{
		gObjAddBuffEffect(lpTargetObj, BUFFTYPE_CURSED_ATTACK_DOWN, EFFECTTYPE_CURSED_ATTACKDOWN, 5, 0, 0, 10);
	}

	if ( g_ComboSkill.IsEnable() == true )	// dump 14059A969: only the plugin combos here
	{
		this->CheckComboAttack(aIndex, lpMagic->m_Skill);
	}

	lpObj->UseMagicNumber = lpMagic->m_Skill;	// dump 14059A9CB
	lpObj->UseMagicTime = GetTickCount();

	for ( int i = 0; i < HitCount; i++ )
	{
		gObjAttack(lpObj, lpTargetObj, lpMagic, i == 0, 1, 0, 0, i, 0, TRUE, HitCount);
	}

	return TRUE;
}

// 269 Charge (dump 14059ADB0): only in Castle Siege (30) or the Land of Trials (31), target on the caster's map
int CObjUseSkill::SkillCharge(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpObj->MapNumber != MAP_INDEX_CASTLESIEGE && lpObj->MapNumber != MAP_INDEX_CASTLEHUNTZONE)
	{
		return FALSE;
	}

	if (lpObj->MapNumber != lpTargetObj->MapNumber)
	{
		return FALSE;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	gObjAttack(lpObj, lpTargetObj, lpMagic, 0, 1, 0, FALSE, 0, 0);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_140596D00: fixed Electric Surge 50-percent splash, ordinary queue.
// Local original-defect correction keeps SDK message 58 because original message 50 has no user consumer.
void CObjUseSkill::SplashDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int nSkill, INT64 nAttackDamage, int nDistance, int nDamageRate)
{
	if (gObjIsConnected(lpObj) == FALSE || ObjectMaxRange(lpTargetObj->m_Index) == FALSE)
	{
		return;
	}

	INT64 iSplashDamage = nAttackDamage * 50 / 100;

	// A zero fixed hit selects ordinary damage generation in the core; never enqueue that as a splash.
	if (iSplashDamage <= 0)
	{
		return;
	}

	// Original 140596D00 ignores the three generic arguments: Electric Surge uses distance 1 and 50 percent.
	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int iTargetIndex = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(iTargetIndex) == FALSE || iTargetIndex == lpObj->m_Index)
		{
			continue;
		}

		LPOBJ lpSplash = &gObj[iTargetIndex];

		if (lpSplash->Live == FALSE)
		{
			continue;
		}

		bool bEnableAttack = lpObj->VpPlayer2[n].type == OBJ_MONSTER && lpSplash->m_RecallMon < 0;

		if (lpTargetObj->m_cChaosCastleIndex != -1 && lpTargetObj->m_cChaosCastleIndex == lpSplash->m_cChaosCastleIndex)
		{
			bEnableAttack = true;
		}

		if (lpSplash->Class >= 678 && lpSplash->Class <= 680)
		{
			bEnableAttack = true;
		}

		if (bEnableAttack == true && iTargetIndex != lpTargetObj->m_Index && gObjCalDistance(lpTargetObj, lpSplash) <= 1)
		{
			// Original queues ordinary message 50, which has no user consumer. Existing SDK 58 invokes skill 216.
			gObjAddMsgSendDelay(lpObj, 58, iTargetIndex, 300, iSplashDamage);
		}
	}
}

void CObjUseSkill::SkillSummonForLordSilvester(int aIndex, int iTargetIndex, CMagicInf *lpMagic)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	int nCallMonster[3];
	nCallMonster[0] = 678;
	nCallMonster[1] = 679;
	nCallMonster[2] = 680;

	LPOBJ lpObj = &gObj[aIndex];

	for (int iSC = 0; iSC < 3; iSC++)
	{
		BYTE cSX = lpObj->X;
		BYTE cSY = lpObj->Y;

		if ( gObjGetRandomFreeLocation(lpObj->MapNumber, cSX, cSY, 5, 5, 30) == TRUE )
		{
			int result = gObjAddMonster(lpObj->MapNumber);
			int nMonsterIndex = nCallMonster[iSC];
			LPMONSTER_ATTRIBUTE lpm = gMAttr.GetAttr(nMonsterIndex);

			if ( result >= 0 )
			{
				gObj[result].m_PosNum = -1;
				gObj[result].X = cSX;
				gObj[result].Y = cSY;
				gObj[result].MapNumber = lpObj->MapNumber;
				gObj[result].TX = gObj[result].X;
				gObj[result].TY = gObj[result].Y;
				gObj[result].m_OldX = gObj[result].X;
				gObj[result].m_OldY = gObj[result].Y;
				gObj[result].Dir = 1;
				gObj[result].StartX = gObj[result].X;
				gObj[result].StartY = gObj[result].Y;
				gObjSetMonster(result, nMonsterIndex);
				gObj[result].m_Attribute = 100;
				gObj[result].MaxRegenTime = 0;
				gObj[result].Dir = rand () % 8;
				gObj[result].m_RecallMon = aIndex;
				lpObj->m_nRecallMonIndex[iSC] = result;

				if ( lpm->m_PentagramMainAttribute == 6 )
				{
					switch ( rand()%5 )
					{
						case 0:
							gObj[result].m_iPentagramMainAttribute = EL_FIRE;
							break;
						case 1:
							gObj[result].m_iPentagramMainAttribute = EL_WATER;
							break;
						case 2:
							gObj[result].m_iPentagramMainAttribute = EL_EARTH;
							break;
						case 3:
							gObj[result].m_iPentagramMainAttribute = EL_WIND;
							break;
						case 4:
							gObj[result].m_iPentagramMainAttribute = EL_DARKNESS;
							break;
					}
				}

				else if ( lpm->m_PentagramMainAttribute > 0 )
				{
					gObj[result].m_iPentagramMainAttribute = lpm->m_PentagramMainAttribute;
				}

				gObj[result].m_iPentagramAttributePattern = lpm->m_PentagramAttributePattern;
				gObj[result].m_iPentagramDefense = lpm->m_PentagramDefense;
				gObj[result].m_iPentagramAttackMin = lpm->m_PentagramAttackMin;
				gObj[result].m_iPentagramAttackMax = lpm->m_PentagramAttackMax;
				gObj[result].m_iPentagramAttackRating = lpm->m_PentagramAttackRating;
				gObj[result].m_iPentagramDefenseRating = lpm->m_PentagramDefenseRating;

				g_Log.Add("[LORDSILVESTER]Create %s MAP(%d)/X(%d)/Y(%d)",
					gObj[result].Name, gObj[result].MapNumber, gObj[result].X, gObj[result].Y);
			}
		}
	}
}

// 271 Spin Step (dump 14059AFF0): the target is hit 400 ms later (attack proc 50); the script splash hits the targets around it
// (SpinStepSplash, from Attack)
void CObjUseSkill::SkillSpinStep(int aIndex, int iTargetIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(iTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	gObjAddAttackProcMsgSendDelay(lpObj, 50, iTargetIndex, 400, lpMagic->m_Skill, 0);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, iTargetIndex, TRUE);
}

// dump 14059B070: iDamage (second output of the Spin Step scripts) on the area targets of skill 280 at most 1 step from the
// target, with the Grow Lancer explosion
// S22 IGC.GameServer_R_dump.exe sub_14059B070: fixed signed64 Spin Step splash to the attack core.
void CObjUseSkill::SpinStepSplash(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 iDamage)
{
	if (lpObj == NULL || lpTargetObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || ObjectMaxRange(lpTargetObj->m_Index) == FALSE)
	{
		return;
	}

	if (gObjIsConnected(lpObj->m_Index) == FALSE || gObjIsConnected(lpTargetObj->m_Index) == FALSE)
	{
		return;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0 || ObjectMaxRange(lpObj->VpPlayer2[n].number) == false)
		{
			continue;
		}

		LPOBJ lpSplashObj = &gObj[lpObj->VpPlayer2[n].number];

		if (lpSplashObj->Live == FALSE || lpSplashObj == lpTargetObj || lpSplashObj == lpObj ||
			this->IsAreaSkillTarget(lpObj, AT_SKILL_GL_EXPLOSION, lpTargetObj->m_Index, lpSplashObj->m_Index) == false || gObjCalDistance(lpTargetObj, lpSplashObj) > 1)
		{
			continue;
		}

		gObjAttack(lpObj, lpSplashObj, &DefMagicInf[AT_SKILL_GL_EXPLOSION], TRUE, 0, iDamage, FALSE, 0, FALSE);
	}
}


// 279 Breche (dump 14059B2D0): targets within the skill distance of the caster, 6 of them, 2 hits 200 ms later (attack proc 64)
void CObjUseSkill::SkillBreche(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false || lpMagic == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 696 / 698 Breche (dump 140520280, 14052034A) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;
	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false ||
			gObjCalDistance(lpObj, &gObj[tObjNum]) > iDistance)
		{
			continue;
		}

		for (int i = 0; i < 2; i++)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 200, lpMagic->m_Skill, 0, i, 2);
		}

		if (++iCount >= 6)
		{
			break;
		}
	}
}

// 277 Shining Peak (dump 14059F6E0): shape 6 of the skill distance around the caster, 3 hits, 8 targets
void CObjUseSkill::SkillShiningPeak(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aIndex, MagicDamageC.GetSkillDistance(lpMagic->m_Skill), 6, 0, 3, 8);
}

// 282 Spirit Hook (dump 14059F490): the line of the caster's direction (or the client angle) through the target, 4 hits
void CObjUseSkill::SkillSpiritHook(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = this->GetSkillDirection(aIndex, aTargetIndex);

	if (btAngle != 0xFF)
	{
		iDir = this->GetSkillDirectionFromAngle(btAngle);
	}

	int iShape = -1;
	int iRange = 0;

	switch (iDir)
	{
		case 1: case 9: iShape = 0; iRange = 1; break;
		case 2: case 8: iShape = 2; iRange = 2; break;
		case 3: case 7: iShape = 1; iRange = 1; break;
		case 4: case 6: iShape = 3; iRange = 2; break;
	}

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (iShape != -1 && this->CheckSkillRange(aTargetIndex, tObjNum, iRange, iShape, 0) != 1)
		{
			continue;
		}

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 4, 0);
	}
}

// 288 Death Scythe (dump 1405A0FA0): buff 306 picks the attack: without it (and adds it for 10 s) shape 6 of 3 around the
// caster, with it shape 8 of 3 in the caster's direction and the buff lasts 1 s more (1405A1137, not removed); 4 hits, 6 targets
void CObjUseSkill::SkillDeathScythe(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEATH_SCYTHE) == TRUE)
	{
		gObjChangeBuffValidTime(lpObj, BUFFTYPE_DEATH_SCYTHE, 1);

		int iDir = this->GetSkillDirection(aIndex, aTargetIndex);

		if (btAngle != 0xFF)
		{
			iDir = this->GetSkillDirectionFromAngle(btAngle);
		}

		this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aIndex, 3, 8, iDir, 4, 6);
	}
	else
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_DEATH_SCYTHE, 0, 0, 0, 0, 10);
		this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aIndex, 3, 6, 0, 4, 6);
	}
}

// 293 Bat Flock (dump 1405A16B0), 781 / 782 Strengthener / Mastery (1405228D0): frustrum of 1.5 x 7 towards the target (else
// TargetPos - 128, signed as dump 140593E40), 2 hits, 5 targets
void CObjUseSkill::SkillBatFlock(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 781 / 782 Bat Flock (dump 1405228D0, 1405229A6) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;
	int iAngle = TargetPos - 128;	// dump 140593E40: int, negative below 128

	if (ObjectMaxRange(aTargetIndex) == true && aTargetIndex != aIndex && gObj[aTargetIndex].MapNumber == lpObj->MapNumber &&
		(gObj[aTargetIndex].X != lpObj->X || gObj[aTargetIndex].Y != lpObj->Y))
	{
		iAngle = 255 * this->GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y) / 360;
	}

	this->SkillFrustrum3(aIndex, (float)iAngle, 1.5f, 7.0f, 1.5f, 0);

	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false ||
			SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != 1)
		{
			continue;
		}

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 2, 0);

		if (++iCount >= 5)
		{
			break;
		}
	}
}

// 294 Pierce Attack (dump 1405A1B20): the target and up to 6 in all within the skill distance of it, 2 hits (4 on a target with
// the debuff 315), 41:35
void CObjUseSkill::SkillPierceAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	WORD wTargets[6];
	int iCount = 0;

	if (this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == true)
	{
		wTargets[iCount++] = aTargetIndex;
	}

	for (int n = 0; n < MaxViewportMonster && iCount < 6; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || tObjNum == aTargetIndex ||
			this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			this->CalDistance(gObj[aTargetIndex].X, gObj[aTargetIndex].Y, gObj[tObjNum].X, gObj[tObjNum].Y) > iDistance)
		{
			continue;
		}

		wTargets[iCount++] = tObjNum;
	}

	for (int i = 0; i < iCount; i++)
	{
		this->SkillMultiHit(lpObj, &gObj[wTargets[i]], lpMagic, (gObjCheckUsedBuffEffect(&gObj[wTargets[i]], BUFFTYPE_BAT_FLOCK) == TRUE) ? 4 : 2, 1);
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
}

// 295 Detection / 794 Detection Strengthener (dump 1405A1860): C2 E7:05 with the type and position of the monsters (and players
// with DetectionSkillShowPlayers) on the map within 50 (80), buff for 60 s
void CObjUseSkill::SkillDetection(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iRange = (lpMagic->m_Skill == 794) ? 80 : 50;
	static BYTE btBuf[sizeof(PMSG_DETECTION_LIST) + sizeof(PMSG_DETECTION_ENTRY) * 13000];
	PMSG_DETECTION_LIST * lpMsg = (PMSG_DETECTION_LIST *)btBuf;
	PMSG_DETECTION_ENTRY * lpEntry = (PMSG_DETECTION_ENTRY *)&btBuf[sizeof(PMSG_DETECTION_LIST)];
	int iSize = sizeof(PMSG_DETECTION_LIST);
	WORD wCount = 0;

	memset(btBuf, 0, sizeof(PMSG_DETECTION_LIST));

	for (int n = 0; n < g_ConfigRead.server.GetObjectMax() && iSize + sizeof(PMSG_DETECTION_ENTRY) <= sizeof(btBuf); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if ((lpTargetObj->Type != OBJ_USER && lpTargetObj->Type != OBJ_MONSTER) || lpTargetObj->Live != TRUE || lpTargetObj->MapNumber != lpObj->MapNumber ||
			lpTargetObj->DieRegen != 0 || lpTargetObj->m_State == 4)	// dump 1405A1860: not dying / regenerating
		{
			continue;
		}

		if (lpTargetObj->Type == OBJ_USER &&
			(n == aIndex || (lpTargetObj->Authority & 0x28) != 0 || this->m_SkillData.DetectionSkillShowPlayers == false))
		{
			continue;
		}

		if (gObjCalDistance(lpObj, lpTargetObj) > iRange)
		{
			continue;
		}

		lpEntry[wCount].btType = (BYTE)lpTargetObj->Type;
		lpEntry[wCount].wX = lpTargetObj->X;
		lpEntry[wCount].wY = lpTargetObj->Y;
		iSize += sizeof(PMSG_DETECTION_ENTRY);
		wCount++;
	}

	PHeadSubSetW(btBuf, 0xE7, 0x05, iSize);
	lpMsg->wCount = wCount;
	gObjAddBuffEffect(lpObj, (lpMagic->m_Skill == 794) ? BUFFTYPE_DETECTION_STRENGTHENER : BUFFTYPE_DETECTION, 0, 0, 0, 0, 60);
	IOCP.DataSend(aIndex, btBuf, iSize);
	g_Log.Add("[%s][%s] Use Detection Skill [%d]. Object count [%d]", lpObj->AccountID, lpObj->Name, lpMagic->m_Skill, wCount);
}

// 297 Demolish (dump 1405A1F20), 787 Strengthener / 788 Mastery (140522A80): Demolish lua (value, time; the master skills get their
// master value): buff 317 / 319 / 320 (ignore defense) on the caster, 317 on the party members on the map within PartySkillRange,
// buff 321 (3) on the caster
void CObjUseSkill::SkillDemolish(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iValue = 0;
	int iTime = 0;
	int iBuff = BUFFTYPE_DEMOLISH;

	if (lpMagic->m_Skill == 787 || lpMagic->m_Skill == 788)
	{
		double dTreeValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
		iBuff = (lpMagic->m_Skill == 787) ? BUFFTYPE_DEMOLISH_STRENGTHENER : BUFFTYPE_DEMOLISH_MASTERY;
		g_LuaSkill.Call(lpObj->Class, (lpMagic->m_Skill == 787) ? "DemolishStrengthener" : "DemolishMastery", "ud>ii", lpObj, dTreeValue, &iValue, &iTime);
	}
	else
	{
		g_LuaSkill.Call(lpObj->Class, "Demolish", "u>ii", lpObj, &iValue, &iTime);
	}

	gObjAddBuffEffect(lpObj, iBuff, EFFECTTYPE_IGNORE_DEFENSE_RATE, iValue, 0, 0, iTime, -1, (WORD)iValue);	// value shown (dump 140522B98)
	gObjAddBuffEffect(lpObj, BUFFTYPE_DEMOLISH_REDUCES_ATTACK_POWER, EFFECTTYPE_DEMOLISH_DECREASE_ATTACK, 3, 0, 0, iTime);

	if (lpObj->PartyNumber != -1)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int number = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

			if (number < 0 || number == aIndex || gObj[number].MapNumber != lpObj->MapNumber ||
				gObjCalDistance(lpObj, &gObj[number]) > this->m_SkillData.PartySkillRange)
			{
				continue;
			}

			gObjAddBuffEffect(&gObj[number], BUFFTYPE_DEMOLISH, EFFECTTYPE_IGNORE_DEFENSE_RATE, iValue, 0, 0, iTime, -1, (WORD)iValue);	// 140522C6E
		}
	}

	g_Log.Add("[%s][%s] Use Demolish Skill.", lpObj->AccountID, lpObj->Name);
}

// 286 Burst (dump 1405A0600), 765 Strengthener (140521090), 766 Mastery (140521220), Rune Wizard: Burst / BurstStrengthener /
// BurstMastery lua (two values; the script time is not used), buff 293 / 295 / 296 on the caster (a bot: on its buffed player);
// 286 for 15 s (a bot: its BotSystem time), the master skills for 60 s + their master value
void CObjUseSkill::SkillBurst(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = lpObj;
	bool bBot = lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == true;

	if (bBot == true && lpObj->BuffPlayerIndex != -1)
	{
		if (ObjectMaxRange(lpObj->BuffPlayerIndex) == false)
		{
			return;
		}

		lpTargetObj = &gObj[lpObj->BuffPlayerIndex];
	}

	int iBuff;
	const char * szFunction;

	switch (lpMagic->m_Skill)
	{
		case 286: iBuff = BUFFTYPE_BURST_293; szFunction = "Burst"; break;
		case 765: iBuff = BUFFTYPE_BURST_STRENGTHENER; szFunction = "BurstStrengthener"; break;
		case 766: iBuff = BUFFTYPE_BURST_MASTERY; szFunction = "BurstMastery"; break;
		default: return;
	}

	int iValue1 = 0;
	int iValue2 = 0;
	int iScriptTime = 0;
	int iTime;

	g_LuaSkill.Call(lpObj->Class, szFunction, "u>iii", lpObj, &iValue1, &iValue2, &iScriptTime);

	if (lpMagic->m_Skill == 286)
	{
		iTime = (bBot == true) ? g_BotSystem.GetSkillTime(aIndex, lpMagic->m_Skill) : 15;
	}
	else if (lpMagic->m_Skill == 766)
	{
		// dump 1405212D5: the Mastery takes the master value of the learned Strengthener (765), not its own
		iTime = 60 + (int)g_MasterLevelSkillTreeSystem.GetLearnedSkillValue(lpObj, 765);
	}
	else
	{
		iTime = 60 + (int)g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
	}

	gObjAddBuffEffect(lpTargetObj, iBuff, EFFECTTYPE_BURST_1, iValue1, EFFECTTYPE_BURST_2, iValue2, iTime);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// 287 Haste (dump 1405A0790), 768 Strengthener (1405213C0), 769 Mastery (140521B50), Rune Wizard: Haste / HasteStrengthener /
// HasteMastery lua (first value only, the script time is not used) per party target, buff 294 / 298 / 299 for 60 s (a bot: its
// BotSystem time); the master skills add their master value to the time once per party member, adding up as the dump does
void CObjUseSkill::SkillHaste(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iBuff;
	const char * szFunction;

	switch (lpMagic->m_Skill)
	{
		case 287: iBuff = BUFFTYPE_HASTE; szFunction = "Haste"; break;
		case 768: iBuff = BUFFTYPE_HASTE_STRENGTHENER; szFunction = "HasteStrengthener"; break;
		case 769: iBuff = BUFFTYPE_HASTE_MASTERY; szFunction = "HasteMastery"; break;
		default: return;
	}

	bool bBot = lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == true;
	int iMasterTime = 0;

	if (lpMagic->m_Skill == 769)
	{
		// dump 140521D7E: the Mastery takes the master value of the learned Strengthener (768), not its own
		iMasterTime = (int)g_MasterLevelSkillTreeSystem.GetLearnedSkillValue(lpObj, 768);
	}
	else if (lpMagic->m_Skill != 287)
	{
		iMasterTime = (int)g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
	}

	int iTargets[MAX_USER_IN_PARTY];
	int iTime = 60;

	this->GetSkillPartyTargets(lpObj, iTargets);

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (iTargets[i] == -1)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[iTargets[i]];
		int iValue1 = 0;
		int iValue2 = 0;
		int iScriptTime = 0;

		g_LuaSkill.Call(lpObj->Class, szFunction, "uu>iii", lpObj, lpTargetObj, &iValue1, &iValue2, &iScriptTime);

		if (lpMagic->m_Skill == 287)
		{
			iTime = 60;
		}

		iTime += iMasterTime;

		if (bBot == true)
		{
			iTime = g_BotSystem.GetSkillTime(aIndex, lpMagic->m_Skill);
		}

		gObjAddBuffEffect(lpTargetObj, iBuff, EFFECTTYPE_HASTE_1, iValue1, EFFECTTYPE_HASTE_2, 0, iTime);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, iTargets[i], TRUE);
	}
}

// 289 Darkness (dump 1405A0EE0), 770 Strengthener (1405222E0), 771 Mastery (1405223B0): toggle buffs 301 / 302 / 303 until they
// are cancelled (a bot puts 289 on its buffed player); the master values go to CObjCalCharacter::CalcBerserkerDarkness
void CObjUseSkill::SkillDarkness(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	switch (lpMagic->m_Skill)
	{
		case 289:
		{
			LPOBJ lpTargetObj = lpObj;

			if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == true && lpObj->BuffPlayerIndex != -1)
			{
				if (ObjectMaxRange(lpObj->BuffPlayerIndex) == false)
				{
					return;
				}

				lpTargetObj = &gObj[lpObj->BuffPlayerIndex];
			}

			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_DARKNESS_301, 0, 0, 0, 0, -10);
			GSProtocol.GCMagicAttackNumberSend(lpObj, 289, aIndex, TRUE);
			return;
		}
		case 770:
			if (lpObj->Type == OBJ_USER)
			{
				lpObj->m_PlayerData->m_fDarknessCurseDamage = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
			}

			gObjAddBuffEffect(lpObj, BUFFTYPE_DARKNESS_302, 0, 0, 0, 0, -10);
			break;
		case 771:
			if (lpObj->Type == OBJ_USER)
			{
				lpObj->m_PlayerData->m_fDarknessCurseDamage = g_SkillTree4th.GetBrandSkillValue(lpObj, lpMagic->m_Skill, 1);
				lpObj->m_PlayerData->m_fDarknessDefense = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
			}

			gObjAddBuffEffect(lpObj, BUFFTYPE_DARKNESS_303, 0, 0, 0, 0, -10);
			break;
		default:
			return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// 1500 Sword's Fury, 801 Strengthener, 802 Mastery (dump 1405A2BD0), Dark Knight not as a bot: drops Strong Belief and Solid
// Protection and puts the toggle buff 324 / 327 / 328
void CObjUseSkill::SkillSwordsFury(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ((lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == true) || lpObj->Class != CLASS_KNIGHT)
	{
		return;
	}

	static const int s_RemoveBuff[] = { BUFFTYPE_STRONG_BELIEF, BUFFTYPE_STRONG_BELIEF_STRENGTHENER_334, BUFFTYPE_STRONG_BELIEF_STRENGTHENER_336,
		BUFFTYPE_SOLID_PROTECTION, BUFFTYPE_SOLID_PROTECTION_STRENGTHENER, BUFFTYPE_SOLID_PROTECTION_MASTERY_331, BUFFTYPE_SOLID_PROTECTION_MASTERY_332,
		BUFFTYPE_SOLID_PROTECTION_ENHANCEMENT };

	for (int i = 0; i < _countof(s_RemoveBuff); i++)
	{
		gObjRemoveBuffEffect(lpObj, s_RemoveBuff[i]);
	}

	int iBuff;

	switch (lpMagic->m_Skill)
	{
		case 1500: iBuff = BUFFTYPE_SWORD_S_FURY; break;
		case 801: iBuff = BUFFTYPE_SWORD_S_FURY_STRENGTHENER; break;
		case 802: iBuff = BUFFTYPE_SWORD_S_FURY_MASTERY; break;
		default: return;
	}

	gObjAddBuffEffect(lpObj, iBuff, 0, 0, 0, 0, -10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// 1502 Strong Belief, 810 Strengthener (dump 1405A2D10), Dark Knight with a shield (ItemKindB 15) on the left hand: drops Sword's
// Fury and puts the toggle buff 325 (also for 810, as the dump does); 810 keeps its master value as defense for the buffs 334 /
// 336. The dump also asks a valid shield when byte_14135D328 is set (0 in the binary)
void CObjUseSkill::SkillStrongBelief(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_KNIGHT || lpObj->pInventory[1].IsItem() == FALSE || GetItemKindB(lpObj->pInventory[1].m_Type) != 15)
	{
		return;
	}

	gObjRemoveBuffEffect(lpObj, BUFFTYPE_SWORD_S_FURY);
	gObjRemoveBuffEffect(lpObj, BUFFTYPE_SWORD_S_FURY_STRENGTHENER);
	gObjRemoveBuffEffect(lpObj, BUFFTYPE_SWORD_S_FURY_MASTERY);

	if (lpMagic->m_Skill == 810)
	{
		lpObj->m_fStrongBeliefDefense = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(810), lpMagic->m_Level);
	}
	else if (lpMagic->m_Skill != 1502)
	{
		return;
	}

	gObjAddBuffEffect(lpObj, BUFFTYPE_STRONG_BELIEF, 0, 0, 0, 0, -10);
	gObjCalCharacter.CalcCharacter(aIndex);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// 2021 Fixed Fire, 828 Strengthener, 829 Mastery (dump 14048B450), Gun Crusher: toggle buff 380 / 381 / 382 with the attack speed of
// the Lua (FixedFire* of GunCrusher.lua, 829 + its master value); 828 / 829 keep a wizardry bonus (828 master value, 829 the 828
// value) that CalcCharacter adds while 381 / 382 is on
void CObjUseSkill::SkillFixedFire(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_GUNCRUSHER)
	{
		return;
	}

	int iBuff = -1;
	int iAttackSpeed = 0;
	int iMagicDamage = 0;

	switch (lpMagic->m_Skill)
	{
		case 2021:
			iBuff = BUFFTYPE_FIXED_FIRE;
			g_LuaSkill.Call(lpObj->Class, "FixedFire", "u>i", lpObj, &iAttackSpeed);
			break;
		case 828:
			iBuff = BUFFTYPE_FIXED_FIRE_STRENGTHENER;
			g_LuaSkill.Call(lpObj->Class, "FixedFireStrengthener", "u>i", lpObj, &iAttackSpeed);
			iMagicDamage = (int)g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(828), lpMagic->m_Level);
			break;
		case 829:
			iBuff = BUFFTYPE_FIXED_FIRE_MASTERY;
			g_LuaSkill.Call(lpObj->Class, "FixedFireMastery", "u>i", lpObj, &iAttackSpeed);
			iMagicDamage = (int)g_SkillTree4th.GetBrandSkillValue(lpObj, 829, 1);
			iAttackSpeed = (int)((float)iAttackSpeed + g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(829), lpMagic->m_Level));
			break;
	}

	lpObj->m_fFixedFireMagicDamage = (float)iMagicDamage;
	gObjAddBuffEffect(lpObj, iBuff, EFFECTTYPE_ATTACKSPEED, iAttackSpeed, 0, 0, -10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// 2028 Charge Slash, 877 Strengthener, 878 Mastery, 1231 Enhancement (dump 14048ECB0), Illusion Knight: wide cone (shape 8) of 1
// in the client direction, up to 8 targets, 2 hits (3 with the enhancement 1002), 41:35 with the hit targets; 1231 also tries
// the extra abilities on the first target (the picked one if it was hit)
void CObjUseSkill::SkillChargeSlash(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = this->GetSkillDirection(aIndex, aTargetIndex);

	if (btAngle != 0xFF)
	{
		iDir = this->GetSkillDirectionFromAngle(btAngle);
	}

	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2;
	WORD wTargets[75];
	int iCount = 0;
	int iFirstTarget = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			this->CheckSkillRange(aIndex, tObjNum, 1, 8, iDir) != 1)
		{
			continue;
		}

		if (tObjNum == aTargetIndex || iFirstTarget == -1)
		{
			iFirstTarget = tObjNum;
		}

		wTargets[iCount++] = tObjNum;
		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, 0);

		if (iCount >= 8)
		{
			break;
		}
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);

	if (lpMagic->m_Skill == 1231 && ObjectMaxRange(iFirstTarget) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirstTarget, lpMagic);
	}
}

// 2108 Lugard's Protection: Punishment (dump CObjUseSkill::SkillLugardProtection 1405A7140) and 928 Strengthen (140527150),
// Crusader: replaces the caster's field by a new one (monster 982, attribute 65, out of safe zones) for the skill Duration; its
// wizardry min is FormulaData Character 58 of the strength and energy (+ the 928 master value), the max formula 59. While the
// caster lives, LugardFieldProcess gives the caster or his party near the field the buff 448 with that value
// S22 IGC.GameServer_R_dump.exe sub_1405A7140 and sub_140527150; local correction preserves unrelated objects when a previous field slot has been recycled.
void CObjUseSkill::SkillLugardProtection(int aIndex, CMagicInf *lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (ObjectMaxRange(lpObj->m_iLugardFieldIndex) == true)
	{
		LPOBJ lpOldField = &gObj[lpObj->m_iLugardFieldIndex];

		// Local correction: a recycled slot is not the caster's previous field.
		if (this->IsLugardField(lpOldField) == true && lpOldField->m_iSkillSummonOwner == aIndex)
		{
			g_Log.Add("[Crusader][LugardProtectionDelete] FieldClass : [%d], FieldIndex : [%d], Map[%d], X[%d], Y[%d]",
					  lpOldField->Class, lpOldField->m_Index, lpOldField->MapNumber, lpOldField->X, lpOldField->Y);
			gObjDel(lpOldField->m_Index); // LugardFieldDelete (dump 14069FD60)
		}
		else
		{
			lpObj->m_iLugardFieldIndex = -1;
			lpObj->m_dwLugardFieldTime = 0;
			lpObj->m_iLugardFieldSkill = 0;
		}
	}

	BYTE btAttr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);

	if ((btAttr & 1) != 0)
	{
		return;
	}

	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(982); // dump 1405A7225 / 140527246

	if (lpAttr == NULL)
	{
		return;
	}

	int iIndex = gObjAddCallMon();

	if (iIndex < 0)
	{
		return;
	}

	LPOBJ lpField = &gObj[iIndex];

	// the dump places the field after gObjSetMonster, so the fail log shows the position of the empty slot
	if (gObjSetMonster(iIndex, lpAttr->m_Index) == FALSE)
	{
		g_Log.Add("[Crusader][%s][%s][LUGARDPROTECTION] Use Fail!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]",
				  lpObj->AccountID, lpObj->Name, 982, iIndex, lpField->MapNumber, lpField->X, lpField->Y);
		gObjDel(iIndex);
		return;
	}

	// dump 1405A7304 / 1405A731E (140527326 / 140527349): strength and energy with their added part (GetAddStat type 3)
	double dArgs[2] = {(double)g_CharacterStatInfo.GetAddStat(lpObj, 0, 3), (double)g_CharacterStatInfo.GetAddStat(lpObj, 3, 3)};
	double dMin = 0.0;
	double dMax = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 58, dArgs, 2, dMin);
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 59, dArgs, 2, dMax);

	if (lpMagic->m_Skill == 928)
	{
		dMin += g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(928), lpMagic->m_Level);
	}

	lpField->X = lpObj->X;
	lpField->Y = lpObj->Y;
	lpField->MTX = lpObj->X;
	lpField->MTY = lpObj->Y;
	lpField->TX = lpObj->X;
	lpField->TY = lpObj->Y;
	lpField->StartX = (BYTE)lpObj->X;
	lpField->StartY = (BYTE)lpObj->Y;
	lpField->MapNumber = lpObj->MapNumber;
	lpField->m_bGMSummon = false; // obj+3905
	lpField->m_PosNum = -1;		  // obj+2320 (the dump does not touch the target number here)
	lpField->m_iSkillSummonOwner = aIndex;
	lpField->Level = 1; // buff 448 (a level 2 field would give 449)
	lpField->m_iSkillSummonDuration = MagicDamageC.GetSkillKeepTime(lpMagic->m_Skill) / 1000;
	lpField->m_MagicDamageMin = (int)dMin;
	lpField->m_MagicDamageMax = (int)dMax;
	lpField->m_Attribute = 65;
	lpField->MaxRegenTime = 0; // obj+2312
	lpField->Dir = rand() % 8;
	lpField->m_dwSkillSummonTime = GetTickCount64();

	lpObj->m_dwLugardFieldTime = GetTickCount64();
	lpObj->m_iLugardFieldSkill = lpMagic->m_Skill;
	lpObj->m_iLugardFieldIndex = iIndex;

	g_Log.Add("[Crusader][%s][%s][LUGARDPROTECTION] Use Success!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]",
			  lpObj->AccountID, lpObj->Name, 982, iIndex, lpField->MapNumber, lpField->X, lpField->Y);
}

bool CObjUseSkill::IsLugardField(LPOBJ lpObj)
{
	return lpObj->Type == OBJ_MONSTER && lpObj->Class == 982;
}

// dump 14069FD60 (gObjBuffFieldRemove, through gObjDel): the caster may summon again
void CObjUseSkill::LugardFieldDelete(LPOBJ lpField)
{
	if (this->IsLugardField(lpField) == false || ObjectMaxRange(lpField->m_iSkillSummonOwner) == false)
	{
		return;
	}

	LPOBJ lpOwner = &gObj[lpField->m_iSkillSummonOwner];

	if (lpOwner->Type == OBJ_USER && lpOwner->m_iLugardFieldIndex == lpField->m_Index)
	{
		lpOwner->m_iLugardFieldIndex = -1;
		lpOwner->m_dwLugardFieldTime = 0;
		lpOwner->m_iLugardFieldSkill = 0;
	}

	lpField->m_Attribute = 0;
	lpField->m_iSkillSummonOwner = -1;
}

// the field buff of one character: kept while in range on the field's map (and not leaving the game), else removed; given when it
// comes in range (value 1 = the field wizardry, value 2 = the field index)
static void LugardFieldApply(LPOBJ lpField, LPOBJ lpTargetObj, int iBuff)
{
	int iValue = 0;
	int iFieldIndex = -1;
	bool bLeaving = lpTargetObj->CloseCount != -1;	// dump obj+12 != 0xFF
	int iRange = g_ExpManager.GetPartyExpGainRange();	// dump dword_1414153A0 (CExpManager), read by the party EXP code too

	if (gObjCheckUsedBuffEffect(lpTargetObj, iBuff) == TRUE)
	{
		gObjGetValueOfBuffIndex(lpTargetObj, iBuff, &iValue, &iFieldIndex);

		if (iFieldIndex == lpField->m_Index && (gObjCalDistance(lpField, lpTargetObj) > iRange || bLeaving == true || lpField->MapNumber != lpTargetObj->MapNumber))
		{
			gObjRemoveBuffEffect(lpTargetObj, iBuff);
		}
	}
	else if (bLeaving == false && lpField->MapNumber == lpTargetObj->MapNumber && gObjCalDistance(lpField, lpTargetObj) <= iRange)
	{
		gObjAddBuffEffect(lpTargetObj, iBuff, 0, lpField->m_MagicDamageMin, 0, lpField->m_Index, -10);
	}
}

// every second (dump gObjSecondProc_2 140687460): the field goes away after its duration or without its caster, else the buff
// 448 (field level 1) / 449 (level 2) follows the caster, or his party members, near the field (dump 1405A7550)
// S22 IGC.GameServer_R_dump.exe sub_1405A7550 plus timeout branch of sub_140687460; local correction validates reciprocal field ownership.
void CObjUseSkill::LugardFieldProcess(LPOBJ lpField)
{
	if (this->IsLugardField(lpField) == false || lpField->Live == FALSE || lpField->m_Attribute != 65)
	{
		return;
	}

	if (GetTickCount64() - lpField->m_dwSkillSummonTime > (ULONGLONG)(1000LL * lpField->m_iSkillSummonDuration))
	{
		g_Log.Add("[Crusader][LugardProtectionTimeout] FieldClass : [%d], FieldIndex : [%d], Map[%d], X[%d], Y[%d]", lpField->Class, lpField->m_Index,
				  lpField->MapNumber, lpField->X, lpField->Y);
		gObjDel(lpField->m_Index);
		return;
	}

	int iOwner = lpField->m_iSkillSummonOwner;

	if (ObjectMaxRange(iOwner) == false)
	{
		g_Log.Add("[Crusader][LugardProtectionDeleteNoOwner] FieldClass : [%d], FieldIndex : [%d], Map[%d], X[%d], Y[%d]", lpField->Class, lpField->m_Index, lpField->MapNumber, lpField->X, lpField->Y);
		gObjDel(lpField->m_Index);
		return;
	}

	LPOBJ lpOwner = &gObj[iOwner];

	// The reciprocal link distinguishes the same caster from a recycled object slot.
	if (gObjIsConnected(iOwner) == FALSE || lpOwner->Type != OBJ_USER || lpOwner->CloseCount != -1 || lpOwner->m_iLugardFieldIndex != lpField->m_Index)
	{
		g_Log.Add("[Crusader][LugardProtectionDeleteNoOwner] FieldClass : [%d], FieldIndex : [%d], Map[%d], X[%d], Y[%d]", lpField->Class, lpField->m_Index,
				  lpField->MapNumber, lpField->X, lpField->Y);
		gObjDel(lpField->m_Index);
		return;
	}

	int iBuff = (lpField->Level == 1) ? BUFFTYPE_LUGARD_S_PROTECTION_PUNISHMENT : ((lpField->Level == 2) ? BUFFTYPE_LUGARD_S_PROTECTION_PUNISHMENT_ENHANCEMENT : -1);
	int iParty = lpOwner->PartyNumber;

	if (iBuff == -1)
	{
		return;
	}

	// characters around the field with its buff that are not (any more) the caster or in his party lose it
	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpField->VpPlayer2[n].state == 0 || ObjectMaxRange(lpField->VpPlayer2[n].number) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[lpField->VpPlayer2[n].number];

		if (lpTarget->Live == FALSE || lpTarget->Type != OBJ_USER || gObjCheckUsedBuffEffect(lpTarget, iBuff) == FALSE)
		{
			continue;
		}

		int iValue = 0;
		int iFieldIndex = -1;
		gObjGetValueOfBuffIndex(lpTarget, iBuff, &iValue, &iFieldIndex);

		bool bMember = (iParty >= 0) ? (lpTarget->PartyNumber == iParty) : (lpTarget->m_Index == iOwner);

		if (iFieldIndex == lpField->m_Index && bMember == false)
		{
			gObjRemoveBuffEffect(lpTarget, iBuff);
		}
	}

	if (iParty < 0)
	{
		LugardFieldApply(lpField, lpOwner, iBuff);
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = gParty.m_PartyS[iParty].Number[i];

		if (ObjectMaxRange(iMember) == true && gObjIsConnected(iMember) == TRUE)
		{
			LPOBJ lpMember = &gObj[iMember];
			LugardFieldApply(lpField, lpMember, iBuff);
		}
	}
}

// every second for a character (dump 1406A8210): the Lugard's Protection buff (448, else 449) whose field (value 2) is gone,
// dying or not of the class 982 goes away
// S22 IGC.GameServer_R_dump.exe sub_1406A8210; restore its user-type check and validate the field index before binding.
void CObjUseSkill::LugardBuffCheck(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj) == FALSE || lpObj->Type != OBJ_USER) // dump 1406A8219
	{
		return;
	}

	int iBuff = BUFFTYPE_LUGARD_S_PROTECTION_PUNISHMENT;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_LUGARD_S_PROTECTION_PUNISHMENT) == FALSE)
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_LUGARD_S_PROTECTION_PUNISHMENT_ENHANCEMENT) == FALSE)
		{
			return;
		}

		iBuff = BUFFTYPE_LUGARD_S_PROTECTION_PUNISHMENT_ENHANCEMENT;
	}

	int iValue = 0;
	int iFieldIndex = -1;
	gObjGetValueOfBuffIndex(lpObj, iBuff, &iValue, &iFieldIndex);

	// the dump reads the object of the field index before its range check (1406A8272): guarded here, out of range removes the buff
	if (ObjectMaxRange(iFieldIndex) == false)
	{
		gObjRemoveBuffEffect(lpObj, iBuff);
		return;
	}

	LPOBJ lpField = &gObj[iFieldIndex];

	if (lpField->Live != TRUE || this->IsLugardField(lpField) == false || lpField->DieRegen != 0)
	{
		gObjRemoveBuffEffect(lpObj, iBuff);
	}
}

// dump 14058AD30: the skill damage a Lugard's Protection field gives (value 1 of the buffs 448 / 449)
int CObjUseSkill::GetLugardSkillDamage(LPOBJ lpObj)
{
	int iDamage = 0;
	int iValue = 0;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_LUGARD_S_PROTECTION_PUNISHMENT, &iValue, NULL) == true)
	{
		iDamage += iValue;
	}

	iValue = 0;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_LUGARD_S_PROTECTION_PUNISHMENT_ENHANCEMENT, &iValue, NULL) == true)
	{
		iDamage += iValue;
	}

	return iDamage;
}

// dump 14048A180 (CSkillInstance, PlayerData+83624): the user skills it runs before the master / 4th tree / class dispatch
// (RunningSkillInstance has its whole list: 240..247, 828 / 829, 843..887, 1214..1234, 2007..2032)
// S22 - dump 14048AB40 / 14048ACF0 / 14048AEA0: Magic Gladiator charges, a permanent stance with a weapon: Spiral (2014, right
// two-handed sword, buff 365 / 368 / 369), Crusher (2015, right one-handed sword, 366 / 370 / 371) and Elemental (2016, staff,
// 367 / 372 / 373). Spiral and Crusher remove each other; the strengthener keeps its master value in fMpsChargeValue and the
// mastery the value of its strengthener
void CObjUseSkill::SkillCharge(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_MAGUMSA || lpObj->pInventory[0].IsItem() == FALSE)
	{
		return;
	}

	CItem * Right = &lpObj->pInventory[0];
	int iSkill = lpMagic->m_Skill;
	int iBuff = 0;
	int iStrengthener = 0;

	if (iSkill == 2014 || iSkill == 865 || iSkill == 866)
	{
		if (Right->m_TwoHand == FALSE)
		{
			return;
		}

		gObjRemoveBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE);
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE_STRENGTHENER);
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE_MASTERY);
		iBuff = (iSkill == 2014) ? BUFFTYPE_SPIRAL_CHARGE : (iSkill == 865 ? BUFFTYPE_SPIRAL_CHARGE_STRENGTHENER : BUFFTYPE_SPIRAL_CHARGE_MASTERY);
		iStrengthener = 865;
	}
	else if (iSkill == 2015 || iSkill == 867 || iSkill == 868)
	{
		if (Right->m_TwoHand == TRUE)
		{
			return;
		}

		gObjRemoveBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE);
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE_STRENGTHENER);
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE_MASTERY);
		iBuff = (iSkill == 2015) ? BUFFTYPE_CRUSHER_CHARGE : (iSkill == 867 ? BUFFTYPE_CRUSHER_CHARGE_STRENGTHENER : BUFFTYPE_CRUSHER_CHARGE_MASTERY);
		iStrengthener = 867;
	}
	else
	{
		int iKindB = GetItemKindB(Right->m_Type);

		if (iKindB != ITEM_KIND_B_STAFF_WIZARD && iKindB != ITEM_KIND_B_MAGIC_STAFF)
		{
			return;
		}

		iBuff = (iSkill == 2016) ? BUFFTYPE_ELEMENTAL_CHARGE : (iSkill == 869 ? BUFFTYPE_ELEMENTAL_CHARGE_STRENGTHENER : BUFFTYPE_ELEMENTAL_CHARGE_MASTERY);
		iStrengthener = 869;
	}

	if (iSkill == iStrengthener)
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsChargeValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(iSkill), lpMagic->m_Level);
	}
	else if (iSkill == iStrengthener + 1)
	{
		g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, iStrengthener, lpObj->m_PlayerData->m_MPSkillOpt.fMpsChargeValue);	// dump 14051C3B0: parent skill
	}

	gObjAddBuffEffect(lpObj, iBuff, 0, 0, 0, 0, -10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, iSkill, aIndex, TRUE);
}


// ---------------------------------------------------------------------------------------------------------------------------
// S22 - skills of the CSkillInstance dispatcher (dump 14048A180) for Light Wizard, Lemuria Mage, Illusion Knight and the new
// Magic Gladiator / Fairy Elf skills. The 4th tree enhancement option 1002 adds one hit, 1012 more targets
// ---------------------------------------------------------------------------------------------------------------------------

// shared loop: viewport targets of the area filter around aCenterIndex (iRange, shape 6 = circle), iHitCount hits each, up to
// iMaxTarget; returns the first hit target (the picked one if it was hit) and fills lpList
int CObjUseSkill::SkillCircleAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iHitCount, int iMaxTarget, WORD * lpList, int & iCount)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iFirst = -1;
	iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			this->CheckSkillRange(aCenterIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		if (tObjNum == aTargetIndex || iFirst == -1)
		{
			iFirst = tObjNum;
		}

		if (lpList != NULL)
		{
			lpList[iCount] = tObjNum;
		}

		iCount++;
		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, 0);

		if (iMaxTarget > 0 && iCount >= iMaxTarget)
		{
			break;
		}
	}

	return iFirst;
}

// C1 41:35 with the index of the picked target instead of the caster (Raining Arrow, Wind Glaive, Blade Storm)
void CObjUseSkill::GCSkillTargetListSendIndex(LPOBJ lpObj, int iSkill, int iIndex, WORD * lpTargets, int iCount)
{
	if (iCount <= 0)
	{
		return;
	}

	BYTE btBuf[sizeof(PMSG_SKILL_TARGET_LIST) + sizeof(WORD) * 75];
	PMSG_SKILL_TARGET_LIST * lpMsg = (PMSG_SKILL_TARGET_LIST *)btBuf;
	int iSize = sizeof(PMSG_SKILL_TARGET_LIST) + sizeof(WORD) * iCount;

	memset(btBuf, 0, sizeof(btBuf));
	PHeadSubSetBE(btBuf, 0x41, 0x35, iSize);
	lpMsg->wSkill = iSkill;
	lpMsg->wIndex = iIndex;
	lpMsg->wCount = iCount;
	memcpy(&btBuf[sizeof(PMSG_SKILL_TARGET_LIST)], lpTargets, sizeof(WORD) * iCount);

	if (lpObj->Type == OBJ_USER)
	{
		IOCP.DataSend(lpObj->m_Index, btBuf, iSize);
	}

	GSProtocol.MsgSendV2(lpObj, btBuf, iSize);
}

// 2012 Chaos Blade / 1214 (dump 14048A6B0) and 2013 Havok Spear / 1215 (14048B010), Magic Gladiator: circle around the caster,
// 3 hits (4 with 1002) on up to 6 targets. With its charge (Spiral / Crusher with their sword for Chaos Blade, +3 range;
// Elemental with a staff for Havok Spear, +1 range) every third cast in a row adds a hit (two with Spiral / Elemental Mastery),
// shows the combo effect 2017 / 2020 and puts buff 378 / 379 on the targets for 2 seconds
void CObjUseSkill::SkillChaosBlade(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	bool bHavok = lpMagic->m_Skill == 2013 || lpMagic->m_Skill == 1215;
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	bool bCharge = false;
	CItem * Right = &lpObj->pInventory[0];
	CItem * Left = &lpObj->pInventory[1];

	if (bHavok == false)
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE_STRENGTHENER) == TRUE ||
			gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE_MASTERY) == TRUE)
		{
			bCharge = Right->IsItem() == TRUE && Right->GetDetailItemType() == ITEM_TWOHAND_SWORD;
		}
		else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE_STRENGTHENER) == TRUE ||
			gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE_MASTERY) == TRUE)
		{
			bCharge = (Right->IsItem() == TRUE && Right->GetDetailItemType() == ITEM_ONEHAND_SWORD) || (Left->IsItem() == TRUE && Left->GetDetailItemType() == ITEM_ONEHAND_SWORD);
		}

		if (bCharge == true)
		{
			iRange += 3;
		}
	}
	else if ((gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ELEMENTAL_CHARGE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ELEMENTAL_CHARGE_STRENGTHENER) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ELEMENTAL_CHARGE_MASTERY) == TRUE) && Right->IsItem() == TRUE &&
		(GetItemKindB(Right->m_Type) == ITEM_KIND_B_STAFF_WIZARD || GetItemKindB(Right->m_Type) == ITEM_KIND_B_MAGIC_STAFF))
	{
		bCharge = true;
		iRange += 1;
	}

	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;
	int iFirst = -1;
	int iCount = 0;
	bool bComboCounted = false;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			this->CheckSkillRange(aIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		if (tObjNum == aTargetIndex || iFirst == -1)
		{
			iFirst = tObjNum;
		}

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, 0);

		if (bCharge == true)
		{
			if (bComboCounted == false)
			{
				// dump 14048A95E: PlayerData+44240 (the last skill, set by CheckSkillTime 14063D883) / +82968 (the count shared
				// with Ice / Fire Blood, the projectile 41:60 sends it - 1)
				if (lpObj->m_PlayerData->m_iLastUseSkill == lpMagic->m_Skill)
				{
					lpObj->m_PlayerData->m_iBloodSkillCount++;
				}
				else
				{
					lpObj->m_PlayerData->m_iBloodSkillCount = 1;
				}
				bComboCounted = true;
			}

			if (lpObj->m_PlayerData->m_iBloodSkillCount >= 3)
			{
				int iHit = (lpObj->m_PlayerData->m_iBloodSkillCount > 3) ? 4 : 3;
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, iHit, FALSE);

				bool bMastery = (bHavok == false) ? (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE_MASTERY) == TRUE && Right->GetDetailItemType() == ITEM_TWOHAND_SWORD) :
					gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ELEMENTAL_CHARGE_MASTERY) == TRUE;

				if (bMastery == true)
				{
					gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, iHit, FALSE);
				}

				GSProtocol.GCMagicAttackNumberSend(lpObj, bHavok ? 2020 : 2017, aTargetIndex, TRUE);
				lpObj->m_PlayerData->m_iBloodSkillCount = 0;
			}

			gObjAddBuffEffect(&gObj[tObjNum], bHavok ? BUFFTYPE_HAVOK_SPEAR : BUFFTYPE_CHAOS_BLADE, 0, 0, 0, 0, 2);
		}

		if (++iCount >= 6)
		{
			break;
		}
	}

	if ((lpMagic->m_Skill == 1214 || lpMagic->m_Skill == 1215) && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// 241 Shining Bird / 843 / 844 / 1220 (dump 14048B690), Light Wizard: frustum of the client angle (6, 7, 1, 0), one hit each;
// 41:35 carries only the count
void CObjUseSkill::SkillShiningBird(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];
	this->SkillFrustrum3(aIndex, btAngle, 6.0f, 7.0f, 1.0f, 0.0f);
	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 2 : 1;
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) == FALSE)
		{
			continue;
		}

		if (tObjNum == aTargetIndex || iFirst == -1)
		{
			iFirst = tObjNum;
		}

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, 0);
	}

	WORD wNone[1] = { 0 };
	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wNone, 1);

	if (lpMagic->m_Skill == 1220 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// 242 Dragon Violent / 846 / 847 / 1221 (dump 14048B930): circle of the skill range (+ enhancement 1009) around the picked
// target, 2 hits (3 with 1002) on up to 6 targets; 245 Marvel Burst is in SkillMarvelBurst
void CObjUseSkill::SkillDragonViolent(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (lpMagic->m_Skill == 1221)
	{
		iRange = (int)(g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)iRange);
	}

	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2;
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	WORD wTargets[75];
	int iCount = 0;
	int iFirst = this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, iRange, iHitCount, 6, wTargets, iCount);
	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);

	if (lpMagic->m_Skill == 1221 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// 243 Spear Storm / 1216 (dump 14048BCA0): circle of the skill range around the caster, 2 hits (3 with 1002) on up to
// 6 targets (+ enhancement 1012), a 41:35 with one entry for each target
void CObjUseSkill::SkillSpearStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	int iMaxTarget = (int)(g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			this->CheckSkillRange(aIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		if (tObjNum == aTargetIndex || iFirst == -1)
		{
			iFirst = tObjNum;
		}

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, 0);
		WORD wTarget = tObjNum;
		this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, &wTarget, 1);

		if (++iCount >= iMaxTarget)
		{
			break;
		}
	}

	if (lpMagic->m_Skill == 1216 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// 244 Reflection Barrier / 861 / 862 / 863 (dump 14048BF70), Light Wizard on a player: buff 343 (345 with the mastery) with
// the reflect chance (effect 123) for the Scripts\Skills duration; the reflected percent goes to the target (obj+0xDF0)
void CObjUseSkill::SkillReflectionBarrier(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_LIGHTWIZARD)
	{
		return;
	}

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][ReflectionBarrier][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpTargetObj->Type != OBJ_USER)
	{
		return;
	}

	int iRate = 0;
	double dPercent = 0.0;
	int iDuration = 0;
	int iBuff = BUFFTYPE_REFLECTION_BARRIER_343;
	double dValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
	float fParent = 0.0f;

	switch (lpMagic->m_Skill)
	{
		case 244:
			g_LuaSkill.Call(lpObj->Class, "ReflectionBarrier", "uu>idi", lpObj, lpTargetObj, &iRate, &dPercent, &iDuration);
			break;
		case 861:
			g_LuaSkill.Call(lpObj->Class, "ReflectionBarrierStrengthener", "uud>idi", lpObj, lpTargetObj, dValue, &iRate, &dPercent, &iDuration);
			break;
		case 862:
			g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, 861, fParent);
			g_LuaSkill.Call(lpObj->Class, "ReflectionBarrierSkills", "uudi>idi", lpObj, lpTargetObj, (double)fParent, (int)dValue, &iRate, &dPercent, &iDuration);
			break;
		case 863:
		{
			float fStrengthener = 0.0f;
			g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, 861, fStrengthener);
			g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, 862, fParent);
			g_LuaSkill.Call(lpObj->Class, "ReflectionBarrierMastery", "uudi>idi", lpObj, lpTargetObj, (double)fStrengthener, (int)fParent, &iRate, &dPercent, &iDuration);
			lpTargetObj->m_PlayerData->m_MPSkillOpt.fMpsReflectionBarrierMastery = (float)dValue;	// PlayerData+0xAC9C
			iBuff = BUFFTYPE_REFLECTION_BARRIER_345;
			break;
		}
	}

	lpTargetObj->m_fReflectionBarrierPercent = (float)dPercent;	// obj+0xDF0
	gObjAddBuffEffect(lpTargetObj, iBuff, 123, iRate, 0, 0, iDuration);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
}

// 240 Magical Shot (dump 14048C330), Rune Wizard / Light Wizard / Alchemist: one hit on the target. Not in the dump: the Lemuria
// Mage, who starts with this skill (dump 14065FFEF) and has it in the skill table of the client, only lost the mana
void CObjUseSkill::SkillMagicalShot(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if ((lpObj->Class != CLASS_RUNEWIZARD && lpObj->Class != CLASS_LIGHTWIZARD && lpObj->Class != CLASS_LEMURIAMAGE && lpObj->Class != CLASS_ALCHEMIST) || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, TRUE, 0, 0, FALSE, 0, FALSE);
}

// 245 Marvel Burst / 848 / 849 / 1217 (dump 14048C3C0), Lemuria Mage: area targets at most 2 steps from the caster, 5 (1217:
// enhancement 1012 + 5); 1217 with 1002 hits the picked target twice instead
void CObjUseSkill::SkillMarvelBurst(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_LEMURIAMAGE || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	int iMaxTarget = (lpMagic->m_Skill == 1217) ? (int)(g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 5.0f) : 5;
	bool bDouble = lpMagic->m_Skill == 1217 && g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjCalDistance(lpObj, &gObj[tObjNum]) > 2)
		{
			continue;
		}

		if (tObjNum == aTargetIndex || iFirst == -1)
		{
			iFirst = tObjNum;
		}

		if (bDouble == true)	// the dump hits the picked target here
		{
			for (int i = 0; i < 2; i++)
			{
				gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, i == 0, 0, 0, FALSE, i, FALSE, TRUE, 2);
			}
		}
		else
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, TRUE, 0, 0, FALSE, 0, FALSE);
		}

		if (++iCount >= iMaxTarget)
		{
			break;
		}
	}

	if (lpMagic->m_Skill == 1217 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// 247 Ultimate Force / 1219 (dump 14048DC70): with the picked target at most 3 steps away, 2 hits (3 with 1002) on the area
// targets, up to 4 (1219: enhancement 1012 + 4)
void CObjUseSkill::SkillUltimateForce(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false || gObjCalDistance(lpObj, &gObj[aTargetIndex]) > 3)
	{
		return;
	}

	int iMaxTarget = (lpMagic->m_Skill == 1219) ? (int)(g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 4.0f) : 4;
	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2;
	WORD wTargets[75];
	int iCount = 0;
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (tObjNum == aTargetIndex || iFirst == -1)
		{
			iFirst = tObjNum;
		}

		wTargets[iCount++] = tObjNum;
		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, 0);

		if (iCount >= iMaxTarget)
		{
			break;
		}
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);

	if (lpMagic->m_Skill == 1219 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// Lemuria Mage support skills on a player or a summon (dump 14048C6C0 / 14048C9A0 / 14048CD50 / 14048D100 / 14048D3D0): not
// inside the event maps 18..23 / 53 / 97 except on the caster, Scripts\Skills values, monsters of the viewport take aggro
static bool IsBeginnerSkillTarget(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (lpTargetObj->Type != OBJ_USER && lpTargetObj->m_RecallMon == -1)
	{
		return false;
	}

	int iMap = lpObj->MapNumber;

	return iMap < 18 || (iMap > 23 && iMap != 53 && iMap != 97) || lpObj->m_Index == lpTargetObj->m_Index;
}

static void BeginnerSkillAgro(LPOBJ lpObj, int iValue)
{
	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].type == OBJ_MONSTER && lpObj->VpPlayer2[n].state != 0 && ObjectMaxRange(lpObj->VpPlayer2[n].number) == true)
		{
			LPOBJ lpMonster = &gObj[lpObj->VpPlayer2[n].number];

			if (lpMonster->m_iCurrentAI != 0)
			{
				lpMonster->m_Agro->IncAgro(lpObj->m_Index, iValue);
			}
		}
	}
}

// 2007 Beginner Healing / 858 Intensive Care Strengthener (dump 14048C6C0)
void CObjUseSkill::SkillBeginnerHealing(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][BeginnerHealing][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if ((lpObj->Class != CLASS_LEMURIAMAGE && lpObj->m_PlayerData->ISBOT == false) || IsBeginnerSkillTarget(lpObj, lpTargetObj) == false)
	{
		return;
	}

	double dHeal = 0.0;

	if (lpMagic->m_Skill == 2007)
	{
		g_LuaSkill.Call(lpObj->Class, "BeginnerHealing", "uu>d", lpObj, lpTargetObj, &dHeal);
	}
	else
	{
		g_LuaSkill.Call(lpObj->Class, "IntensiveCareStrengthener", "uu>d", lpObj, lpTargetObj, &dHeal);
		float fValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);

		if (fValue > 0.0f)
		{
			dHeal += fValue * dHeal / 100.0;
		}
	}

	lpTargetObj->Life += dHeal;
	g_HuntingRecord.AddHealValue(aIndex, (int)dHeal);

	if (lpTargetObj->Life > lpTargetObj->MaxLife + lpTargetObj->AddLife)
	{
		lpTargetObj->Life = lpTargetObj->MaxLife + lpTargetObj->AddLife;
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		GSProtocol.GCReFillSend(lpTargetObj->m_Index, lpTargetObj->Life, 0xFF, 0, lpTargetObj->iShield);
		GSProtocol.GCMagicAttackNumberSend(lpObj, 2007, lpTargetObj->m_Index, TRUE);
		BeginnerSkillAgro(lpObj, lpObj->m_PlayerData->Energy / 200);
	}
	else if (lpTargetObj->m_RecallMon >= 0)
	{
		GSProtocol.GCRecallMonLife(lpTargetObj->m_RecallMon, (int)lpTargetObj->MaxLife, (int)lpTargetObj->Life);
	}
}

// 2008 Beginner Recovery (dump 14048D3D0): SD of the target (or the caster) by Scripts\Skills BeginnerRecovery
void CObjUseSkill::SkillBeginnerRecovery(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpObj->Class != CLASS_LEMURIAMAGE || IsBeginnerSkillTarget(lpObj, lpTargetObj) == false)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, FALSE);
		return;
	}

	if (gObjDuelCheck(lpTargetObj) == TRUE)	// dump 14048D45B: a target in a duel, the caster takes the SD instead
	{
		lpTargetObj = lpObj;
	}

	if (lpTargetObj->iShield >= lpTargetObj->iMaxShield + lpTargetObj->iAddShield)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, 2008, lpTargetObj->m_Index, FALSE);
		return;
	}

	double dValue = 0.0;
	g_LuaSkill.Call(lpObj->Class, "BeginnerRecovery", "uu>d", lpObj, lpTargetObj, &dValue);

	lpTargetObj->iShield = (int)min((double)lpTargetObj->iShield + dValue, (double)(lpTargetObj->iMaxShield + lpTargetObj->iAddShield));

	if (lpTargetObj->Type == OBJ_USER)
	{
		GSProtocol.GCReFillSend(lpTargetObj->m_Index, lpTargetObj->Life, 0xFF, 0, lpTargetObj->iShield);
		GSProtocol.GCMagicAttackNumberSend(lpObj, 2008, lpTargetObj->m_Index, TRUE);
		BeginnerSkillAgro(lpObj, lpObj->m_PlayerData->Energy / 200);
	}
}

// 2009 / 851 / 852 Beginner Defense Improvement (dump 14048C9A0, buff 347 effect 3) and 2010 / 853 / 854 Beginner Attack Power
// Improvement (14048CD50, buff 346 effect 2): Scripts\Skills value and seconds, the strengthener adds its master value percent,
// the mastery its strengthener percent and its own seconds; not when a stronger one is on
void CObjUseSkill::SkillBeginnerImprovement(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpObj->Class != CLASS_LEMURIAMAGE || IsBeginnerSkillTarget(lpObj, lpTargetObj) == false)
	{
		return;
	}

	bool bDefense = lpMagic->m_Skill == 2009 || lpMagic->m_Skill == 851 || lpMagic->m_Skill == 852;
	int iBase = bDefense ? 2009 : 2010;
	int iStrengthener = bDefense ? 851 : 853;
	double dValue = 0.0;
	double dTime = 0.0;
	const char * szFunc = bDefense ? "BeginnerBasicDefenseImprovement" : "BeginnerAttackPowerImprovement";

	if (lpMagic->m_Skill == iStrengthener)
	{
		szFunc = bDefense ? "BeginnerDefenseImprovementStrengthener" : "BeginnerAttackPowerImprovementStrengthener";
	}
	else if (lpMagic->m_Skill == iStrengthener + 1)
	{
		szFunc = bDefense ? "BeginnerDefenseImprovementMastery" : "BeginnerAttackImprovementMastery";
	}

	g_LuaSkill.Call(lpObj->Class, szFunc, "uu>dd", lpObj, lpTargetObj, &dValue, &dTime);

	if (lpMagic->m_Skill == iStrengthener)
	{
		dValue += g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level) * dValue / 100.0;
	}
	else if (lpMagic->m_Skill == iStrengthener + 1)
	{
		float fStrengthener = 0.0f;
		g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, iStrengthener, fStrengthener);
		float fMastery = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
		dValue += fStrengthener * dValue / 100.0;
		dTime += fMastery;
	}

	int iBuff = bDefense ? BUFFTYPE_BEGINNER_S_DEF_INCREASE : BUFFTYPE_BEGINNER_S_ATK_INCREASE;
	int iOther = bDefense ? BUFFTYPE_DEFENSE_POWER_INC : BUFFTYPE_ATTACK_POWER_INC;

	if (gObjCheckPowerfulEffect(lpTargetObj, iBuff, (int)dValue, 0) == true || gObjCheckPowerfulEffect(lpTargetObj, iOther, (int)dValue, 0) == true)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, FALSE);
		return;
	}

	gObjAddBuffEffect(lpTargetObj, iBuff, bDefense ? EFFECTTYPE_IMPROVE_DEFENSE : EFFECTTYPE_IMPROVE_DAMAGE, (int)dValue, 0, 0, (int)dTime);
	BeginnerSkillAgro(lpObj, (int)dValue / 10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	(void)iBase;
}

// 2011 Beginner Bless / 857 Strengthener (dump 14048D100), on a player: buff 348 (effect 77) with the Scripts\Skills stats, only
// while every stat plus that value stays inside CalcCharacter.ini Max*
void CObjUseSkill::SkillBeginnerBless(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpTargetObj->Type != OBJ_USER)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, FALSE);
		return;
	}

	gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_BEGINNER_S_BLESS);
	int iValue = 0;

	if (lpMagic->m_Skill == 2011)
	{
		g_LuaSkill.Call(lpObj->Class, "BeginnerBless", "uu>i", lpObj, lpTargetObj, &iValue);
	}
	else
	{
		g_LuaSkill.Call(lpObj->Class, "BeginnerBlessStrengthener", "uu>i", lpObj, lpTargetObj, &iValue);
		iValue = (int)((float)iValue + g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level));
	}

	if (lpObj->m_PlayerData->Strength + lpObj->AddStrength + iValue > g_MaxStrength || lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity + iValue > g_MaxAgility ||
		lpObj->m_PlayerData->Vitality + lpObj->AddVitality + iValue > g_MaxVitality || lpObj->m_PlayerData->Energy + lpObj->AddEnergy + iValue > g_MaxEnergy ||
		lpObj->Leadership + lpObj->AddLeadership + iValue > g_MaxCommand)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, FALSE);
		return;
	}

	// dump 14048D100: set option 190 (PlayerData+43003, m_btSetSkillBlessAdd) is added to the value after the stat caps
	if (lpObj->m_PlayerData->m_btSetSkillBlessAdd != 0)
	{
		iValue += lpObj->m_PlayerData->m_btSetSkillBlessAdd;
	}

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BEGINNER_S_BLESS, 77, iValue, 0, 0, MagicDamageC.GetSkillKeepTime(lpMagic->m_Skill) / 1000);
	gObjCalCharacter.CalcCharacter(aTargetIndex);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
}

// 2024 Dex Booster (dump 14048E020), Fairy Elf: buff 395 for FormulaData Character 39 minutes
void CObjUseSkill::SkillDexBooster(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_ELF)
	{
		return;
	}

	double dMinutes = 0.0;
	double dArg = 0.0;
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 39, &dArg, 0, dMinutes);
	gObjAddBuffEffect(lpObj, BUFFTYPE_DEX_BOOSTER, 0, 0, 0, 0, (int)(dMinutes * 60.0));
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// 2026 Improve Elemental Attack Power / 1224 and 2027 Improve Elemental Defense / 1225 (dump 14048E0E0 / 14048E470), Fairy Elf:
// FormulaData Character 36 (attack) / 38 (defense) of the total energy, 37 seconds, the enhancement value of 1224 / 1225, the
// Scripts\Skills function; buff 396 / 398 (effect 124) or 397 / 399 (effect 125), then the elemental values are recalculated
void CObjUseSkill::SkillImproveElemental(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if ((lpObj->Class != CLASS_ELF && lpObj->m_PlayerData->ISBOT == false) || IsBeginnerSkillTarget(lpObj, lpTargetObj) == false)
	{
		return;
	}

	bool bDefense = lpMagic->m_Skill == 2027 || lpMagic->m_Skill == 1225;
	bool bEnhance = lpMagic->m_Skill == 1224 || lpMagic->m_Skill == 1225;
	int iBuff = bDefense ? (bEnhance ? BUFFTYPE_ELEMENTAL_DEFENSE_ENHANCEMENT_SKILL : BUFFTYPE_ELEMENTAL_DEFENSE_INCREASE) :
		(bEnhance ? BUFFTYPE_ELEMENTAL_ATTACK_POWER_ENHANCEMENT_SKILL : BUFFTYPE_ELEMENTAL_ATTACK_POWER_INCREASE);
	double dEnergy = lpObj->m_PlayerData->Energy + lpObj->AddEnergy;
	double dValue = 0.0;
	double dTime = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, bDefense ? 38 : 36, &dEnergy, 1, dValue);
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 37, &dEnergy, 1, dTime);

	if (bEnhance == true)
	{
		dValue += g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, lpMagic->m_Skill);
	}

	if (lpObj->Type == OBJ_USER)	// dump 14048E0E0 / 14048E470: set option 303 (PlayerData+43032)
	{
		dValue += lpObj->m_PlayerData->m_wSetElementalBuffAdd;
	}

	const char * szFunc = bDefense ? (bEnhance ? "ElementalDefenseEnhancementSkill" : "ImproveElementalDefense") :
		(bEnhance ? "ElementalAttackPowerEnhancementSkill" : "ImproveElementalAttackPower");
	g_LuaSkill.Call(lpObj->Class, szFunc, "uudd>dd", lpObj, lpTargetObj, dValue, dTime, &dValue, &dTime);

	if (gObjCheckPowerfulEffect(lpTargetObj, iBuff, (int)dValue, 0) == true)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, FALSE);
		return;
	}

	gObjAddBuffEffect(lpTargetObj, iBuff, bDefense ? 125 : 124, (int)dValue, 0, 0, (int)dTime);
	gObjCalCharacter.CalcElemental(lpTargetObj);
	BeginnerSkillAgro(lpObj, (int)dValue / 10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
}

// 2025 Holy Bolt / 876 / 1223 (dump 14048E800), Fairy Elf: 3 hits on the target, 4 with the 4th tree enhancement 1002
void CObjUseSkill::SkillHolyBolt(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	int iHits = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;	// dump 14048E884 / 14048E8A1

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillMultiHit(lpObj, &gObj[aTargetIndex], lpMagic, iHits, 0);

	if (lpMagic->m_Skill == 1223)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, aTargetIndex, lpMagic);
	}
}

// 2023 Raining Arrow / 1222 (dump 14048E970), Fairy Elf: circle of 6 around the caster, 3 hits (5 with enhancement 1003) on up
// to 8 targets, 41:35 with the picked target
void CObjUseSkill::SkillRainingArrow(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) > 0.0f) ? 5 : 3;
	WORD wTargets[75];
	int iCount = 0;
	int iFirst = this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aIndex, 6, iHitCount, 8, wTargets, iCount);
	this->GCSkillTargetListSendIndex(lpObj, lpMagic->m_Skill, aTargetIndex, wTargets, iCount);

	if (lpMagic->m_Skill == 1222 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// 2029 Wind Glaive / 879 / 880 / 1232 (dump 14048F080), Illusion Knight: frustum of the client angle (2, 7, 0, 0), 3 hits
// (4 with 1002) with the MSB flag, 41:35 with the picked target
void CObjUseSkill::SkillWindGlaive(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];
	this->SkillFrustrum3(aIndex, btAngle, 2.0f, 7.0f, 0.0f, 0.0f);
	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;
	WORD wTargets[75];
	int iCount = 0;
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) == FALSE)
		{
			continue;
		}

		if (tObjNum == aTargetIndex || iFirst == -1)
		{
			iFirst = tObjNum;
		}

		wTargets[iCount++] = tObjNum;
		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, 1);
	}

	this->GCSkillTargetListSendIndex(lpObj, lpMagic->m_Skill, aTargetIndex, wTargets, iCount);

	if (lpMagic->m_Skill == 1232 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// 2030 Blade Storm / 881 / 882 / 1233 (dump 14048F3A0), Illusion Knight: circle of the skill range (+1 for 882 / 1233) around the
// caster, 3 hits (5 with enhancement 1003) on up to 8 targets, 41:35 with the picked target
void CObjUseSkill::SkillBladeStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iHitCount = (g_SkillTree4th.GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) > 0.0f) ? 5 : 3;
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill) + ((lpMagic->m_Skill == 882 || lpMagic->m_Skill == 1233) ? 1 : 0);
	WORD wTargets[75];
	int iCount = 0;
	int iFirst = this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aIndex, iRange, iHitCount, 8, wTargets, iCount);
	this->GCSkillTargetListSendIndex(lpObj, lpMagic->m_Skill, aTargetIndex, wTargets, iCount);

	if (lpMagic->m_Skill == 1233 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpObj, iFirst, lpMagic);
	}
}

// 2032 Illusion Blade / 885 / 886 / 887 (dump 14048FAC0), Illusion Knight: permanent buff 405..408 (effect 1) of FormulaData
// Character 62 of the total dexterity, the 886 / 887 add their strengthener values; the master value goes to obj+0xDF4
void CObjUseSkill::SkillIllusionBlade(int aIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_ILLUSIONKNIGHT)
	{
		return;
	}

	double dDexterity = lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity;
	double dValue = 0.0;
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 62, &dDexterity, 1, dValue);
	int iValue = (int)dValue;
	int iBuff = BUFFTYPE_ILLUSION_BLADE;
	float fMaster = 0.0f;

	switch (lpMagic->m_Skill)
	{
		case 885:
			iBuff = BUFFTYPE_ILLUSION_BLADE_STRENGTHENER;
			fMaster = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(885), lpMagic->m_Level);
			break;
		case 886:
		{
			iBuff = BUFFTYPE_ILLUSION_BLADE_MASTERY;
			g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, 885, fMaster);
			float fOwn = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(886), lpMagic->m_Level);
			iValue = (int)(fOwn + (float)iValue);
			break;
		}
		case 887:
		{
			iBuff = BUFFTYPE_ILLUSION_BLADE_GRAND_MASTERY;
			g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, 885, fMaster);
			float fParent = 0.0f;
			g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, 886, fParent);
			iValue = (int)(fParent + (float)iValue);
			break;
		}
	}

	lpObj->m_fIllusionBladeValue = (float)(int)fMaster;	// obj+0xDF4: the dump keeps the master value as an int (14048FB9F / 14048FC6B)
	gObjAddBuffEffect(lpObj, iBuff, EFFECTTYPE_IMPROVE_DAMAGE, iValue, 0, 0, -10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}


// 246 Unleash Marvel / 855 / 856 / 1218 (dump CSkillInstance::SkillUnleashMarvelSummon 14048D5D0), Lemuria Mage: monster 890 on the
// clicked spot (not in a safe zone) with the picked target and the level of the skill (1..4); it explodes every second for 30
// seconds with the caster's skill of that level (UnleashMarvelProcess)
void CObjUseSkill::SkillUnleashMarvelSummon(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if ((MapC[lpObj->MapNumber].GetAttr(x, y) & 1) != 0)
	{
		g_Log.Add("[LemuriaMage][%s][%s][UNLEASH MARVEL] Use Fail!! (SafeZone) MonsterClass : [%d]", lpObj->AccountID, lpObj->Name, 890);
		return;
	}

	if (this->m_SkillData.DuelUseUnleashMarvel == false && gObjDuelCheck(lpObj) == TRUE)	// dump 14048D666: not in a duel by default
	{
		return;
	}

	int iIndex = gObjAddCallMon();

	if (iIndex < 0)
	{
		g_Log.Add("[LemuriaMage][%s][%s][UNLEASH MARVEL] Use Fail!! (AddCallMon) MonsterClass : [%d], MonsterIndex : [%d]", lpObj->AccountID, lpObj->Name, 890, iIndex);
		return;
	}

	LPOBJ lpMarvel = &gObj[iIndex];

	if (gObjSetMonster(iIndex, 890) == FALSE)
	{
		g_Log.Add("[LemuriaMage][%s][%s][UNLEASH MARVEL] Use Fail!! (SetMonster) MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]",
			lpObj->AccountID, lpObj->Name, 890, iIndex, lpMarvel->MapNumber, lpMarvel->X, lpMarvel->Y);
		gObjDel(iIndex);
		return;
	}

	short sLevel = 1;

	switch (lpMagic->m_Skill)
	{
		case 855: sLevel = 2; break;
		case 856: sLevel = 3; break;
		case 1218: sLevel = 4; break;
	}

	lpMarvel->X = x;
	lpMarvel->Y = y;
	lpMarvel->MTX = x;
	lpMarvel->MTY = y;
	lpMarvel->TX = x;
	lpMarvel->TY = y;
	lpMarvel->StartX = x;
	lpMarvel->StartY = y;
	lpMarvel->MapNumber = lpObj->MapNumber;
	lpMarvel->m_iSkillSummonOwner = aIndex;
	lpMarvel->TargetNumber = aTargetIndex;
	lpMarvel->Level = sLevel;
	lpMarvel->m_iSkillSummonDuration = 30;
	lpMarvel->m_Attribute = 65;
	lpMarvel->MaxRegenTime = 0;
	lpMarvel->Dir = rand() % 8;
	lpMarvel->m_dwSkillSummonTime = GetTickCount64();
	lpMarvel->m_dwSkillSummonActTime = GetTickCount64();

	g_Log.Add("[LemuriaMage][%s][%s][UNLEASH MARVEL] Use Success!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]",
		lpObj->AccountID, lpObj->Name, 890, iIndex, lpMarvel->MapNumber, lpMarvel->X, lpMarvel->Y);
}

bool CObjUseSkill::IsUnleashMarvel(LPOBJ lpObj)
{
	return lpObj->Type == OBJ_MONSTER && lpObj->Class == 890 && lpObj->m_Attribute == 65;
}

// every AI pass (dump 140682F80, from the viewport update of the object): with its caster playing, once a second the explosion of
// the caster's skill of its level (246 / 855 / 856 / 1218)
void CObjUseSkill::UnleashMarvelProcess(LPOBJ lpMarvel)
{
	static const WORD s_Skill[4] = { 246, 855, 856, 1218 };

	if (lpMarvel->Live == FALSE || ObjectMaxRange(lpMarvel->m_iSkillSummonOwner) == false || lpMarvel->Level < 1 || lpMarvel->Level > 4)
	{
		return;
	}

	LPOBJ lpOwner = &gObj[lpMarvel->m_iSkillSummonOwner];

	if (lpOwner->Type != OBJ_USER)
	{
		return;
	}

	CMagicInf * lpMagic = gObjGetMagicSearch(lpOwner, s_Skill[lpMarvel->Level - 1]);

	if (lpMagic == NULL || GetTickCount64() - lpMarvel->m_dwSkillSummonActTime < 1000)
	{
		return;
	}

	this->UnleashMarvelAttack(lpOwner, lpMarvel, lpMagic);
	lpMarvel->m_dwSkillSummonActTime = GetTickCount64();
}

// dump 14048D920: viewport targets of the marvel at most 3 steps from it, 2 hits each from the caster, up to 4 (1218: enhancement
// 1012 of the marvel + 4); 41:35 with the marvel index, 1218 gives its extra ability on the first target
void CObjUseSkill::UnleashMarvelAttack(LPOBJ lpOwner, LPOBJ lpMarvel, CMagicInf * lpMagic)
{
	int iMaxTarget = 4;

	if (lpMagic->m_Skill == 1218)
	{
		iMaxTarget = (int)(g_SkillTree4th.GetSkillEnhanceValue(lpMarvel, 1218, 1012) + 4.0f);	// the dump reads it on the marvel
	}

	WORD wTargets[75];
	int iCount = 0;
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpMarvel->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpMarvel->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || tObjNum == lpOwner->m_Index ||
			this->IsAreaSkillTarget(lpMarvel, lpMagic->m_Skill, lpMarvel->TargetNumber, tObjNum) == false || gObjCalDistance(lpMarvel, &gObj[tObjNum]) > 3)
		{
			continue;
		}

		if (tObjNum == lpMarvel->TargetNumber || iFirst == -1)
		{
			iFirst = tObjNum;
		}

		wTargets[iCount++] = tObjNum;

		for (int i = 0; i < 2; i++)
		{
			gObjAttack(lpOwner, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, i, FALSE, TRUE, 2);
		}

		if (iCount >= iMaxTarget)
		{
			break;
		}
	}

	if (iCount > 0)
	{
		BYTE btBuf[sizeof(PMSG_SKILL_TARGET_LIST) + sizeof(WORD) * 75];
		PMSG_SKILL_TARGET_LIST * lpMsg = (PMSG_SKILL_TARGET_LIST *)btBuf;
		int iSize = sizeof(PMSG_SKILL_TARGET_LIST) + sizeof(WORD) * iCount;

		memset(btBuf, 0, sizeof(btBuf));
		PHeadSubSetBE(btBuf, 0x41, 0x35, iSize);
		lpMsg->wSkill = lpMagic->m_Skill;
		lpMsg->wIndex = lpMarvel->m_Index;
		lpMsg->wCount = iCount;
		memcpy(&btBuf[sizeof(PMSG_SKILL_TARGET_LIST)], wTargets, sizeof(WORD) * iCount);
		IOCP.DataSend(lpOwner->m_Index, btBuf, iSize);
		GSProtocol.MsgSendV2(lpOwner, btBuf, iSize);
	}

	if (lpMagic->m_Skill == 1218 && ObjectMaxRange(iFirst) == true)
	{
		g_SkillTree4th.SkillExtraAbility(lpMarvel, iFirst, lpMagic);
	}
}

// dump gObjSecondProc_2: the marvel goes away after its seconds (the dump kills it for the regen code, which deletes a summon)
void CObjUseSkill::UnleashMarvelTimeout(LPOBJ lpMarvel)
{
	if (lpMarvel->Live == FALSE || GetTickCount64() - lpMarvel->m_dwSkillSummonTime <= (ULONGLONG)(1000LL * lpMarvel->m_iSkillSummonDuration))
	{
		return;
	}

	g_Log.Add("[LemuriaMage][UnleashMarvelTimeout] FieldClass : [%d], FieldIndex : [%d], Map[%d], X[%d], Y[%d]", lpMarvel->Class, lpMarvel->m_Index,
		lpMarvel->MapNumber, lpMarvel->X, lpMarvel->Y);
	gObjDel(lpMarvel->m_Index);
}

// 2031 Illusion Avatar / 883 / 884 / 1234 (dump 14048F700), Illusion Knight, not in the event maps 18..23 / 53 / 97: replaces the
// summon of the caster with monster 918 on the clicked spot; Scripts\Skills IllusionAvatar of the right hand damage and the max
// life gives its damage and life, it copies the critical / excellent damage; 883 adds its master value to the attack range, 884
// the 883 value to the range and its own to the damage; permanent buff 409
void CObjUseSkill::SkillIllusionAvatar(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iMap = lpObj->MapNumber;

	if (iMap >= 18 && (iMap <= 23 || iMap == 53 || iMap == 97))
	{
		return;
	}

	if (lpObj->m_RecallMon >= 0)
	{
		GSProtocol.GCRecallMonLife(aIndex, 60, 0);
		gObjMonsterCallKill(aIndex);
	}

	int iIndex = gObjAddCallMon();

	if (iIndex < 0)
	{
		return;
	}

	LPOBJ lpAvatar = &gObj[iIndex];

	lpAvatar->X = x;
	lpAvatar->Y = y;
	lpAvatar->MTX = x;
	lpAvatar->MTY = y;
	lpAvatar->TX = x;
	lpAvatar->TY = y;
	lpAvatar->Dir = 2;
	lpAvatar->MapNumber = lpObj->MapNumber;
	gObjSetMonster(iIndex, 918);
	lpAvatar->m_ActState.Emotion = 0;
	lpAvatar->m_ActState.Attack = 0;
	lpAvatar->m_ActState.EmotionCount = 0;
	lpAvatar->m_RecallMon = aIndex;
	lpAvatar->m_Attribute = 100;
	lpAvatar->TargetNumber = (WORD)-1;
	lpAvatar->PathCount = 0;
	lpObj->m_RecallMon = iIndex;
	lpAvatar->m_MoveRange = 15;

	int iDamageMin = 0;
	int iDamageMax = 0;
	int iLife = 0;
	g_LuaSkill.Call(lpObj->Class, "IllusionAvatar", "uiii>iii", lpObj, lpObj->m_AttackDamageMinRight, lpObj->m_AttackDamageMaxRight, (int)lpObj->MaxLife,
		&iDamageMin, &iDamageMax, &iLife);

	lpAvatar->Life = iLife;
	lpAvatar->MaxLife = iLife;
	lpAvatar->m_AttackDamageMin = iDamageMin;
	lpAvatar->m_AttackDamageMax = iDamageMax;
	lpAvatar->m_CriticalDamage = lpObj->m_CriticalDamage;	// obj+0xA7C / 0xA80
	lpAvatar->m_ExcelentDamage = lpObj->m_ExcelentDamage;
	lpAvatar->MaxRegenTime = 1500;

	int iAddDamage = 0;

	if (lpMagic->m_Skill == 883)
	{
		lpAvatar->m_AttackRange = (short)((float)lpAvatar->m_AttackRange + g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(883), lpMagic->m_Level));
	}
	else if (lpMagic->m_Skill == 884)
	{
		float fParent = 0.0f;
		g_MasterLevelSkillTreeSystem.SetPassiveFromSkill(lpObj, 883, fParent);
		lpAvatar->m_AttackRange = (short)((float)lpAvatar->m_AttackRange + fParent);
		iAddDamage = (int)g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(884), lpMagic->m_Level);
	}

	lpAvatar->m_AttackDamageMax += iAddDamage;
	lpAvatar->m_AttackDamageMin += iAddDamage;

	GSProtocol.GCRecallMonLife(lpAvatar->m_RecallMon, (int)lpAvatar->MaxLife, (int)lpAvatar->Life);
	gObjAddBuffEffect(lpAvatar, BUFFTYPE_ILLUSION_AVATAR, 0, 0, 0, 0, -10);
}


// dump 14048A180, called by UseSkill 14058EB45 (x, y, dir, TargetPos of the packet) and 1405902F0 (all 0): Shining Bird and
// Wind Glaive take TargetPos as their frustum angle (a6), Charge Slash and the Chaos Blade projectile the direction (a5)
bool CObjUseSkill::RunningSkillInstance(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex)
{
	if (gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	switch (lpMagic->m_Skill)
	{
		case 828: case 829: case 2021:
			this->SkillFixedFire(aIndex, lpMagic);	// dump 14048B450
			return true;
		case 2012: case 1214:	// dump 14048A6B0, then the projectile 41:60 (14059FA10)
			this->SkillChaosBlade(aIndex, lpMagic, aTargetIndex);
			this->SkillProjectileSend(aIndex, lpMagic, x, y, dir);
			return true;
		case 2013: case 1215:	// dump 14048B010
			this->SkillChaosBlade(aIndex, lpMagic, aTargetIndex);
			return true;
		case 241: case 843: case 844: case 1220:	// 14048B690
			this->SkillShiningBird(aIndex, lpMagic, aTargetIndex, TargetPos);
			return true;
		case 242: case 846: case 847: case 1221:	// 14048B930
			this->SkillDragonViolent(aIndex, lpMagic, aTargetIndex);
			return true;
		case 243: case 1216:	// 14048BCA0
			this->SkillSpearStorm(aIndex, lpMagic, aTargetIndex);
			return true;
		case 244: case 861: case 862: case 863:	// 14048BF70
			this->SkillReflectionBarrier(aIndex, lpMagic, aTargetIndex);
			return true;
		case 240:	// 14048C330
			this->SkillMagicalShot(aIndex, lpMagic, aTargetIndex);
			return true;
		case 245: case 848: case 849: case 1217:	// 14048C3C0
			this->SkillMarvelBurst(aIndex, lpMagic, aTargetIndex);
			return true;
		case 247: case 1219:	// 14048DC70
			this->SkillUltimateForce(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2007: case 858:	// 14048C6C0
			this->SkillBeginnerHealing(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2008:	// 14048D3D0
			this->SkillBeginnerRecovery(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2009: case 851: case 852: case 2010: case 853: case 854:	// 14048C9A0 / 14048CD50
			this->SkillBeginnerImprovement(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2011: case 857:	// 14048D100
			this->SkillBeginnerBless(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2024:	// 14048E020
			this->SkillDexBooster(aIndex, lpMagic);
			return true;
		case 2026: case 1224: case 2027: case 1225:	// 14048E0E0 / 14048E470
			this->SkillImproveElemental(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2025: case 876: case 1223:	// 14048E800
			this->SkillHolyBolt(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2023: case 1222:	// 14048E970
			this->SkillRainingArrow(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2029: case 879: case 880: case 1232:	// 14048F080
			this->SkillWindGlaive(aIndex, lpMagic, aTargetIndex, TargetPos);
			return true;
		case 2030: case 881: case 882: case 1233:	// 14048F3A0
			this->SkillBladeStorm(aIndex, lpMagic, aTargetIndex);
			return true;
		case 2032: case 885: case 886: case 887:	// 14048FAC0
			this->SkillIllusionBlade(aIndex, lpMagic);
			return true;
		case 246: case 855: case 856: case 1218:	// CSkillInstance::SkillUnleashMarvelSummon 14048D5D0
			this->SkillUnleashMarvelSummon(aIndex, lpMagic, x, y, aTargetIndex);
			return true;
		case 2031: case 883: case 884: case 1234:	// 14048F700
			this->SkillIllusionAvatar(aIndex, lpMagic, x, y);
			return true;
		case 865: case 866: case 2014:	// Spiral Charge (dump 14048AB40)
		case 867: case 868: case 2015:	// Crusher Charge (14048ACF0)
		case 869: case 870: case 2016:	// Elemental Charge (14048AEA0)
			this->SkillCharge(aIndex, lpMagic);
			return true;
		case 877: case 878: case 1231: case 2028:
			this->SkillChargeSlash(aIndex, lpMagic, aTargetIndex, dir);	// dump 14048ECB0
			return true;
	}

	return false;
}

// S22 party skills (dump: the party list of the caster): the members on the caster's map within PartySkillRange, the caster
// alone out of party
void CObjUseSkill::GetSkillPartyTargets(LPOBJ lpObj, int * lpTargets)
{
	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		lpTargets[i] = -1;
	}

	if (lpObj->PartyNumber == -1)
	{
		lpTargets[0] = lpObj->m_Index;
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int number = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

		if (ObjectMaxRange(number) == true && gObj[number].MapNumber == lpObj->MapNumber && gObjCalDistance(lpObj, &gObj[number]) <= this->m_SkillData.PartySkillRange)
		{
			lpTargets[i] = number;
		}
	}
}

// 273 Obsidian (dump 14059B450) / 693 Strengthener (14051FDE0), Grow Lancer: Obsidian / ObsidianStrengthener lua (value, time) per
// party target, 693 adds its master value % to the value; buff 217 / 220 (effect 92), each one removes the other
void CObjUseSkill::SkillObsidian(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_GROWLANCER)
	{
		return;
	}

	bool bStrengthener = lpMagic->m_Skill == 693;
	int iBuff = (bStrengthener == true) ? BUFFTYPE_OBSIDIAN_STR : BUFFTYPE_OBSIDIAN;
	int iOtherBuff = (bStrengthener == true) ? BUFFTYPE_OBSIDIAN : BUFFTYPE_OBSIDIAN_STR;
	int iTargets[MAX_USER_IN_PARTY];

	this->GetSkillPartyTargets(lpObj, iTargets);

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (iTargets[i] == -1)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[iTargets[i]];
		int iValue = 0;
		int iTime = 0;

		g_LuaSkill.Call(lpObj->Class, (bStrengthener == true) ? "ObsidianStrengthener" : "Obsidian", "uu>ii", lpObj, lpTargetObj, &iValue, &iTime);

		if (bStrengthener == true)
		{
			iValue += iValue * (int)g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(693), lpMagic->m_Level) / 100;
		}

		// as the dump: a stronger buff only sends a failure before the buff is replaced
		if (gObjCheckPowerfulEffect(lpTargetObj, iBuff, iValue, 0) == true || gObjCheckPowerfulEffect(lpTargetObj, iOtherBuff, iValue, 0) == true)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, iTargets[i], FALSE);
		}

		gObjRemoveBuffEffect(lpTargetObj, iOtherBuff);
		gObjAddBuffEffect(lpTargetObj, iBuff, EFFECTTYPE_OBSIDIAN, iValue, 0, 0, iTime, -1, (WORD)iValue);	// value shown (dump 14051FF41)
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, iTargets[i], TRUE);
	}
}

// 272 Circle Shield (dump 14059B260) / 703 Strengthener / 706 Mastery (140520630): buff 216 / 221 / 222 for CircleShieldTime, each
// one removes the previous one; the attackers of the caster lose AG (CircleShieldEffect)
void CObjUseSkill::SkillCircleShield(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// the buff shows the AG the attackers lose: CircleShieldDecreaseAG, + the 703 learned master value for 221 / 222
	// (dump 14059B27C / 14052066B)
	WORD wViewAG = (WORD)this->m_SkillData.CircleShieldDecreaseAG;

	if (lpMagic->m_Skill == 703 || lpMagic->m_Skill == 706)
	{
		wViewAG = (WORD)((int)g_MasterLevelSkillTreeSystem.GetLearnedSkillValue(lpObj, 703) + this->m_SkillData.CircleShieldDecreaseAG);
	}

	switch (lpMagic->m_Skill)
	{
		case 272:
			gObjAddBuffEffect(lpObj, BUFFTYPE_CIRCLE_SHIELD, 0, 0, 0, 0, this->m_SkillData.CircleShieldTime, -1, wViewAG);
			break;
		case 703:
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_CIRCLE_SHIELD);
			gObjAddBuffEffect(lpObj, BUFFTYPE_CIRCLE_SHIELD_STR, 0, 0, 0, 0, this->m_SkillData.CircleShieldTime, -1, wViewAG);
			break;
		case 706:
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_CIRCLE_SHIELD_STR);
			gObjAddBuffEffect(lpObj, BUFFTYPE_CIRCLE_SHIELD_MAS, 0, 0, 0, 0, this->m_SkillData.CircleShieldTime, -1, wViewAG);
			break;
		default:
			return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// dump 140561A80 (player against player): the attacker of a player with Circle Shield loses CircleShieldDecreaseAG AG with
// CircleShieldRate %; 221 / 222 add the 703 master value of the defender to the AG, 222 also the 706 one to the rate; 75:01
void CObjUseSkill::CircleShieldEffect(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	static const int s_Buff[3] = { BUFFTYPE_CIRCLE_SHIELD, BUFFTYPE_CIRCLE_SHIELD_STR, BUFFTYPE_CIRCLE_SHIELD_MAS };

	for (int i = 0; i < 3; i++)
	{
		if (gObjCheckUsedBuffEffect(lpTargetObj, s_Buff[i]) == false)
		{
			continue;
		}

		int iRate = this->m_SkillData.CircleShieldRate;
		float fDecrease = (float)this->m_SkillData.CircleShieldDecreaseAG;

		if (i == 2)
		{
			iRate = (int)(g_MasterLevelSkillTreeSystem.GetLearnedSkillValue(lpTargetObj, 706) + (float)iRate);
		}

		if (rand() % 100 >= iRate)
		{
			continue;
		}

		if (i > 0)
		{
			fDecrease += g_MasterLevelSkillTreeSystem.GetLearnedSkillValue(lpTargetObj, 703);
		}

		lpObj->BP = (int)((float)lpObj->BP - fDecrease);

		if (lpObj->BP < 0)
		{
			lpObj->BP = 0;
		}

		GSProtocol.GCDebuffEffectSend(lpObj, lpTargetObj->m_Index, s_Buff[i]);
		GSProtocol.GCManaSend(lpObj->m_Index, (int)lpObj->Mana, 0xFF, 0, lpObj->BP);
	}
}

// 278 Wrath (dump 14059B870) / 895 Strengthener (140520480), Grow Lancer: buff 424 / 425 until cancelled (both removed first) with
// FormulaData Character 46 (Strength, Agility) of attack and 47 (Defense, Strength, Agility, negative) of defense
void CObjUseSkill::SkillWrath(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_GROWLANCER || lpObj->Type != OBJ_USER)
	{
		return;
	}

	gObjRemoveBuffEffect(lpObj, BUFFTYPE_WRATH_424);
	gObjRemoveBuffEffect(lpObj, BUFFTYPE_WRATH_STRENGTHENER);

	double dArgs[3] = { (double)lpObj->m_Defense, (double)(lpObj->m_PlayerData->Strength + lpObj->AddStrength),
		(double)(lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity) };
	double dAttack = 0.0;
	double dDefense = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 46, &dArgs[1], 2, dAttack);
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 47, dArgs, 3, dDefense);

	// 895 keeps its master value for the combat power (PlayerData+0xACA8, CObjCalCharacter::CalcCombatPower)
	if (lpMagic->m_Skill == 895)
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsWrathCombatPower = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
	}

	// effects 93 (+ attack) and 94 (- defense, the formula gives it negative)
	gObjAddBuffEffect(lpObj, (lpMagic->m_Skill == 895) ? BUFFTYPE_WRATH_STRENGTHENER : BUFFTYPE_WRATH_424, EFFECTTYPE_WRATH_ATTACK, (int)(float)dAttack,
		EFFECTTYPE_WRATH_DEFENSE, (int)(-(float)dDefense), -10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// 2097 Crown Force (dump 1405A43D0) / 912 Strengthener (140524030), Dark Lord: removes the caster's buff 427, all stats + FormulaData
// Character 48 (Command without the Bless buffs 142 / 348 / 402, Energy) (+ the 912 master value) for 49 (Command, Energy) seconds
// on each party target that stays within the stat limits (out of party a failure otherwise), buff 427 as the Bless
void CObjUseSkill::SkillCrownForce(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_DARKLORD || lpObj->Type != OBJ_USER)
	{
		return;
	}

	int iTargets[MAX_USER_IN_PARTY];

	this->GetSkillPartyTargets(lpObj, iTargets);
	gObjRemoveBuffEffect(lpObj, BUFFTYPE_CROWN_FORCE);

	int iBless[3] = { 0, 0, 0 };

	gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_BLESS, &iBless[0], NULL);
	gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_BEGINNER_S_BLESS, &iBless[1], NULL);
	gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_BLESS_ENHANCEMENT_SKILL, &iBless[2], NULL);

	int iCommand = lpObj->Leadership + lpObj->AddLeadership;
	double dArgs[2] = { (double)(iCommand - iBless[2] - iBless[1] - iBless[0]), (double)(lpObj->m_PlayerData->Energy + lpObj->AddEnergy) };
	double dValue = 0.0;
	double dTime = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 48, dArgs, 2, dValue);
	dArgs[0] = iCommand;
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 49, dArgs, 2, dTime);

	int iValue = (int)dValue;

	if (lpMagic->m_Skill == 912)
	{
		iValue = (int)(g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(912), lpMagic->m_Level) + (float)iValue);
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (iTargets[i] == -1)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[iTargets[i]];

		// the stat limits as the Bless (dump: word_14135EBDC..E4)
		if (lpTargetObj->Type != OBJ_USER ||
			lpTargetObj->m_PlayerData->Strength + lpTargetObj->AddStrength + iValue > g_MaxStrength ||
			lpTargetObj->m_PlayerData->Dexterity + lpTargetObj->AddDexterity + iValue > g_MaxAgility ||
			lpTargetObj->m_PlayerData->Vitality + lpTargetObj->AddVitality + iValue > g_MaxVitality ||
			lpTargetObj->m_PlayerData->Energy + lpTargetObj->AddEnergy + iValue > g_MaxEnergy ||
			lpTargetObj->Leadership + lpTargetObj->AddLeadership + iValue > g_MaxCommand)
		{
			if (lpObj->PartyNumber == -1)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, FALSE);
			}

			continue;
		}

		gObjAddBuffEffect(lpTargetObj, BUFFTYPE_CROWN_FORCE, EFFECTTYPE_ELF_BLESS, iValue, 0, 0, (int)dTime);
		gObjCalCharacter.CalcCharacter(iTargets[i]);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, iTargets[i], TRUE);
	}
}

// 2098 Divine Force (dump 1405A4920) / 913 Strengthener (1405245B0): needs the Divine Horse (20,247) with durability; wizardry of
// FormulaData Character 50, buff 428. 2099 Divine Aura (1405A4DE0) / 914 Strengthener (140524AA0): needs a divine spirit (20,248..250
// or 20,256) with durability; defense of 51, buff 429. Both of (Strength, Agility, Command) + the master value, 3 s, per party target.
// The two dump functions are the same code but for those item checks (1405778F0 / 140577950), formula, buff and effect
void CObjUseSkill::SkillDivineBuff(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	bool bForce = lpMagic->m_Skill == 2098 || lpMagic->m_Skill == 913;

	if (lpObj->Type == OBJ_USER)
	{
		if (bForce == true)
		{
			if (lpObj->m_btDarkHorsePos == 0 || lpObj->m_wInvenPet == 0xFFFF || lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Type != ITEMGET(20,247) ||
				lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Durability <= 0.0f)
			{
				return;
			}
		}
		else
		{
			int iSpirit = (lpObj->m_btDarkSpiritPos != 0) ? lpObj->pInventory[lpObj->m_btDarkSpiritPos].m_Type : -1;

			if ((iSpirit < ITEMGET(20,248) || iSpirit > ITEMGET(20,250)) && iSpirit != ITEMGET(20,256))
			{
				return;
			}

			if (lpObj->pInventory[lpObj->m_btDarkSpiritPos].m_Durability <= 0.0f)
			{
				return;
			}
		}
	}

	int iTargets[MAX_USER_IN_PARTY];

	this->GetSkillPartyTargets(lpObj, iTargets);

	double dArgs[3] = { 0.0, 0.0, 0.0 };	// the stats of a player only (dump 1405A4B1C: GetAddStat type 3, 0 for the rest)
	double dValue = 0.0;

	if (lpObj->Type == OBJ_USER)
	{
		dArgs[0] = g_CharacterStatInfo.GetAddStat(lpObj, 0, 3);
		dArgs[1] = g_CharacterStatInfo.GetAddStat(lpObj, 1, 3);
		dArgs[2] = g_CharacterStatInfo.GetAddStat(lpObj, 4, 3);
	}

	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, (bForce == true) ? 50 : 51, dArgs, 3, dValue);

	int iValue = (int)dValue;

	if (lpMagic->m_Skill == 913 || lpMagic->m_Skill == 914)
	{
		iValue = (int)(g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level) + (float)iValue);
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (iTargets[i] == -1)
		{
			continue;
		}

		// dump effects 85 (attack as 93 / 107) and 3 (defense)
		gObjAddBuffEffect(&gObj[iTargets[i]], (bForce == true) ? BUFFTYPE_DIVINE_FORCE : BUFFTYPE_DIVINE_AURA,
			(bForce == true) ? EFFECTTYPE_MELEEDAMAGE : EFFECTTYPE_IMPROVE_DEFENSE, iValue, 0, 0, 3);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, iTargets[i], TRUE);
	}
}

// 2100 Battle Glory (dump 1405A42B0) / 915 Strengthener (140523ED0), Dark Lord: buff 436 / 437 until cancelled (both removed first)
// with the attack of FormulaData Character 56 (Command, Agility)
void CObjUseSkill::SkillBattleGlory(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Class != CLASS_DARKLORD || lpObj->Type != OBJ_USER)
	{
		return;
	}

	gObjRemoveBuffEffect(lpObj, BUFFTYPE_BATTLE_GLORY);
	gObjRemoveBuffEffect(lpObj, BUFFTYPE_BATTLE_GLORY_ENHANCEMENT);

	double dArgs[2] = { (double)(lpObj->Leadership + lpObj->AddLeadership), (double)(lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity) };
	double dValue = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 56, dArgs, 2, dValue);

	// 915 keeps its master value for the combat power (PlayerData+0xACAC, CObjCalCharacter::CalcCombatPower)
	if (lpMagic->m_Skill == 915)
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsBattleGloryCombatPower = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
	}

	// dump effect 93 (flat attack)
	gObjAddBuffEffect(lpObj, (lpMagic->m_Skill == 915) ? BUFFTYPE_BATTLE_GLORY_ENHANCEMENT : BUFFTYPE_BATTLE_GLORY, EFFECTTYPE_MELEEDAMAGE, (int)(float)dValue,
		0, 0, -10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

// ---------------------------------------------------------------------------------------------------------------------
// S22 skills of CObjUseSkill::UseSkill (dump 564565): 723..739 and 2001..2108, and the helpers they share
// ---------------------------------------------------------------------------------------------------------------------

// Skills\SkillAOETargetting.xml (dump 14058D890): CastleSiegeDisable / ArcaBattleDisable let the area skill hit players of
// the own side during the castle siege war / Arca Battle
void CObjUseSkill::LoadSkillAOETargetting(LPSTR szFile)
{
	// dump 14058D890: the tables are not cleared first (a reload keeps the skills left out of the file)

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail (%s)", szFile, res.description());
		return;
	}

	for (pugi::xml_node skill = file.child("SkillAOETargetting").child("Skill"); skill; skill = skill.next_sibling())
	{
		int iSkill = skill.attribute("Index").as_int(0);

		if (iSkill >= 1 && iSkill < MAX_SKILL)
		{
			this->m_bAOECastleSiegeDisable[iSkill] = skill.attribute("CastleSiegeDisable").as_int(0) != 0;
			this->m_bAOEArcaBattleDisable[iSkill] = skill.attribute("ArcaBattleDisable").as_int(0) != 0;
		}
	}
}

// dump 14066EA60: castle siege war side, Arca Battle guild or gens family of both players
bool CObjUseSkill::IsFriendlyTarget(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
	{
		return false;
	}

	if (g_CastleSiege.m_bCastleSiegeFriendlyFire == false && g_ConfigRead.server.GetServerType() == SERVER_CASTLE &&
		g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE && lpObj->MapNumber == MAP_INDEX_CASTLESIEGE &&
		lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide)
	{
		return true;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_ARCA)
	{
		// dump 14066EA97 / 14066EAB1: no friends while the Acheron Guardian event plays, nor with ArcaBattle.xml FriendlyFire
		if (g_AcheronGuardianEvent.IsPlayStart() != FALSE || g_ArcaBattle.GetState() != ARCA_STATE_PLAYING || g_ArcaBattle.IsFriendlyFire() == true ||
			lpObj->m_PlayerData->lpGuild == NULL || lpTargetObj->m_PlayerData->lpGuild == NULL)
		{
			return false;
		}

		return lpObj->m_PlayerData->lpGuild->Number == lpTargetObj->m_PlayerData->lpGuild->Number;
	}

	if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber) == FALSE || g_GensSystem.IsFriendlyFire() == true)	// dump 14066EB06
	{
		return false;
	}

	return g_GensSystem.GetGensInfluence(lpObj) == g_GensSystem.GetGensInfluence(lpTargetObj);
}

// dump 14059C120 (bMasterSkill: its copy for the master skills 140514DD0, the only difference is the caster m_State 1 or 2): may
// the area skill iSkill of lpObj hit tObjNum (aTargetIndex = the target the client picked). The dump checks the m_State (obj+0x294)
// and Live (obj+0x5A) of the caster and the Connected of the target; when one fails it does not return but goes on to the gens
// check with bAttack false (14059C1D4..14059C1EC), so a non playing target could be hit in a gens battle zone: returns false here
bool CObjUseSkill::IsAreaSkillTarget(LPOBJ lpObj, int iSkill, int aTargetIndex, int tObjNum, bool bMasterSkill)
{
	if (ObjectMaxRange(tObjNum) == false)
	{
		return false;
	}

	LPOBJ lpOwner = lpObj;

	if (lpObj->Class == 890 && ObjectMaxRange(lpObj->m_iSkillSummonOwner) == true)	// Angel Homunculus attacks for its alchemist
	{
		lpOwner = &gObj[lpObj->m_iSkillSummonOwner];
	}

	LPOBJ lpTargetObj = &gObj[tObjNum];

	if (lpTargetObj->Connected != PLAYER_PLAYING || lpObj->Live == FALSE)
	{
		return false;
	}

	if (lpObj->m_State != 2 && (bMasterSkill == false || lpObj->m_State != 1))
	{
		return false;
	}

	bool bAttack = false;

	if (lpTargetObj->Type != OBJ_MONSTER || lpTargetObj->m_RecallMon >= 0 || (lpTargetObj->Class >= 100 && lpTargetObj->Class <= 110) ||
		lpTargetObj->Class == 689 || lpTargetObj->Class == 890 || lpTargetObj->Class == 962)
	{
		if (gObjDuelCheck(lpOwner, lpTargetObj) != FALSE || tObjNum == aTargetIndex)	// 14059C239
		{
			bAttack = true;
		}
		else if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && lpTargetObj->Type != OBJ_NPC && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE &&
			g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE && this->m_bAOECastleSiegeDisable[iSkill] == false)
		{
			bAttack = !(g_CastleSiege.m_bCastleSiegeFriendlyFire == false && lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide);	// the side of the caster (14059C28F)
		}
		else if (g_ConfigRead.server.GetServerType() == SERVER_ARCA && g_ArcaBattle.GetState() == ARCA_STATE_PLAYING && this->m_bAOEArcaBattleDisable[iSkill] == false)
		{
			if (lpOwner->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && lpOwner->m_PlayerData->lpGuild != NULL && lpTargetObj->m_PlayerData->lpGuild != NULL)
			{
				// same guild: only with ArcaBattle.xml FriendlyFire (14059C307)
				bAttack = lpOwner->m_PlayerData->lpGuild->Number != lpTargetObj->m_PlayerData->lpGuild->Number || g_ArcaBattle.IsFriendlyFire() == true;
			}
		}
		else
		{
			int iCheckIndex = tObjNum;

			if (lpTargetObj->Type == OBJ_MONSTER && lpTargetObj->m_RecallMon >= 0)
			{
				iCheckIndex = lpTargetObj->m_RecallMon;
			}

			bAttack = gObjTargetGuildWarCheck(lpOwner, &gObj[iCheckIndex]) == TRUE || (lpTargetObj->Class >= 678 && lpTargetObj->Class <= 680);
		}
	}
	else
	{
		bAttack = true;
	}

	if (lpTargetObj->Type == OBJ_USER && g_GensSystem.IsMapBattleZone(lpOwner->MapNumber) == TRUE &&
		g_GensSystem.GetGensInfluence(lpOwner) != g_GensSystem.GetGensInfluence(lpTargetObj))
	{
		bAttack = true;
	}

	if (g_MapAttr.IsSkillAOETargetting(lpOwner->MapNumber) == false && tObjNum != aTargetIndex)
	{
		return false;
	}

	return bAttack == true && this->IsFriendlyTarget(lpOwner, lpTargetObj) == false;
}

// dump 140092C90: direction of aTargetIndex from aIndex, as the numeric keypad (8 up = y-, 2 down)
int CObjUseSkill::GetSkillDirection(int aIndex, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return -1;
	}

	int x = gObj[aIndex].X;
	int y = gObj[aIndex].Y;
	int tx = gObj[aTargetIndex].X;
	int ty = gObj[aTargetIndex].Y;

	if (y < ty)
	{
		return (x == tx) ? 9 : ((x < tx) ? 6 : 8);
	}

	if (y == ty)
	{
		return (x < tx) ? 3 : ((x == tx) ? 8 : 7);
	}

	return (x == tx) ? 1 : ((x < tx) ? 2 : 4);
}

// dump 14059C410 + switch of the callers: client angle (0..255) to the keypad direction
int CObjUseSkill::GetSkillDirectionFromAngle(BYTE btAngle)
{
	static const int s_Dir[8] = { 1, 2, 3, 6, 9, 8, 7, 4 };
	int iIndex;

	if ((BYTE)(btAngle - 16) > 0xE0)
	{
		iIndex = 0;
	}
	else if (btAngle < 0x30)
	{
		iIndex = 1;
	}
	else if (btAngle < 0x50)
	{
		iIndex = 2;
	}
	else if (btAngle < 0x70)
	{
		iIndex = 3;
	}
	else if (btAngle < 0x90)
	{
		iIndex = 4;
	}
	else if (btAngle < 0xB0)
	{
		iIndex = 5;
	}
	else if (btAngle >= 0xD0)
	{
		iIndex = 7;
	}
	else
	{
		iIndex = 6;
	}

	return s_Dir[iIndex];
}

static int SkillPosDistance(int x, int y, int tx, int ty)
{
	if (x == tx && y == ty)
	{
		return 0;
	}

	return (int)sqrt((float)((x - tx) * (x - tx) + (y - ty) * (y - ty)));
}

// dump 14059C740: is aTargetIndex inside the shape iShape of size iRange around aIndex, looking at iDir.
// 0 column, 1 row, 2 / 3 diagonals, 4 cross, 5 X, 6 circle, 7 cone, 8 wide cone
int CObjUseSkill::CheckSkillRange(int aIndex, int aTargetIndex, int iRange, int iShape, int iDir)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return -1;
	}

	if (iRange > 10)
	{
		return 0;
	}

	if (aIndex == aTargetIndex)
	{
		return 1;
	}

	int cx = gObj[aIndex].X;
	int cy = gObj[aIndex].Y;
	int tx = gObj[aTargetIndex].X;
	int ty = gObj[aTargetIndex].Y;

	if (iShape == 0)
	{
		if (iDir == 9)
		{
			return cx == tx && cy != ty - iRange && cy != ty;
		}

		if (iDir == 1)
		{
			return cx == tx && cy != ty + iRange && cy != ty;
		}
	}

	if ((iShape == 0 || iShape == 4) && cx == tx && cy != ty)
	{
		return 1;
	}

	if (iShape == 1)
	{
		if (iDir == 3)
		{
			return (cx != tx - iRange || cy != ty) && cx != tx && cy == ty;
		}

		if (iDir == 7)
		{
			return (cx != tx + iRange || cy != ty) && cx != tx && cy == ty;
		}
	}

	if ((iShape == 1 || iShape == 4) && cx != tx && cy == ty)
	{
		return 1;
	}

	if ((iShape == 2 || iShape == 5) && iRange - 1 > 0)
	{
		for (int k = iRange - 1, a = cx + k, b = cy - k; k > 0; k--, a--, b++)
		{
			if ((tx == cx - cy + b && ty == cy - cx + a) || (tx == a && ty == b))
			{
				if (tx + 2 == cx && ty - 2 == cy && iDir == 8)
				{
					return 0;
				}

				if (tx - 2 == cx && ty + 2 == cy)
				{
					return iDir != 2;
				}

				return 1;
			}
		}
	}

	if ((iShape == 3 || iShape == 5) && iRange - 1 > 0)
	{
		for (int k = iRange - 1, a = cy + k, b = cy - k; k > 0; k--, a--, b++)
		{
			if ((tx == b + cx - cy && ty == b) || (tx == a + cx - cy && ty == a))
			{
				if (tx - 2 == cx && ty - 2 == cy && iDir == 6)
				{
					return 0;
				}

				if (tx + 2 != cx || ty + 2 != cy)
				{
					return 1;
				}

				return iDir != 4;
			}
		}
	}

	if (iShape == 6)
	{
		return gObjCalDistance(&gObj[aIndex], &gObj[aTargetIndex]) <= iRange;
	}

	if (iShape == 7)
	{
		int iLine = 0;

		if (iDir == 9 || iDir == 1)
		{
			int iStep = (iDir == 9) ? -1 : 1;
			int iRowY = (iDir == 9) ? (iRange + cy + 1) + iRange - 2 : (-1 - iRange + cy) - iRange + 2;
			int iWidth = iRange + 3;
			int iRowX = cx - iRange;

			if (iRange < 0)
			{
				return 0;
			}

			for (int n = 0, left = iRange; left >= 0; n++, left--)
			{
				for (int w = iWidth, x = iRowX; w > n; w--, x++)
				{
					if (tx == x && ty == iRowY)
					{
						return 1;
					}
				}

				iWidth--;
				iRowX++;
				iRowY += iStep;
			}

			return 0;
		}

		if (iDir == 7 || iDir == 3)
		{
			int iStep = (iDir == 7) ? 1 : -1;
			int iBase = (iDir == 7) ? (-1 - iRange + cx) : (iRange + cx + 1);
			int iColX = iBase + iStep * (2 - iRange);
			int iWidth = iRange + 3;
			int iColY = cy - iRange;

			if (iRange < 0)
			{
				return 0;
			}

			for (int n = 0, left = iRange; left >= 0; n++, left--)
			{
				for (int w = iWidth, y = iColY; w > n; w--, y++)
				{
					if (tx == iColX && ty == y)
					{
						return 1;
					}
				}

				iWidth--;
				iColY++;
				iColX += iStep;
			}

			return 0;
		}

		int v48, v49, v50;

		switch (iDir)
		{
			case 6:
				v48 = cy + 2 * iRange + 1;
				v49 = iRange + 3;
				v50 = cx + 1;
				break;
			case 8:
				v49 = iRange + 3;
				v48 = (iRange + cy + 1) - iRange;
				v50 = cx - iRange - iRange - 1;
				break;
			case 4:
				v49 = iRange + 3;
				v48 = cy - 1;
				v50 = cx - iRange - iRange - 1;
				break;
			case 2:
				v49 = iRange + 3;
				v48 = (-1 - iRange + cy) - iRange;
				v50 = cx + 1;
				break;
			default:
				return 0;
		}

		if (iRange < 0)
		{
			return 0;
		}

		int v52 = -v50;

		while (true)
		{
			if (v49 > 0)
			{
				for (int v53 = v50, v54 = v48; v52 + v53 < v49; v53++, v54--)
				{
					if (((iDir == 8 || iDir == 2) && tx == v53 && ty == v48 - v50 + v53) || ((iDir == 4 || iDir == 6) && tx == v53 && ty == v54))
					{
						return 1;
					}
				}
			}

			if (iDir == 2)
			{
				v48 += 2;
			}
			else if (iDir == 4 || iDir == 8)
			{
				v50 += 2;
				v52 -= 2;
			}
			else
			{
				v48 -= 2;
			}

			v49 -= 2;

			if (++iLine > iRange)
			{
				return 0;
			}
		}
	}

	if (iShape != 8)
	{
		return 0;
	}

	int x1, y1, x2, y2, x3, y3;

	switch (iDir)
	{
		case 8: x1 = cx - 1; y1 = cy + 1; x2 = cx - 3; y2 = cy + 1; x3 = cx - 1; y3 = cy + 3; break;
		case 9: x1 = cx; y1 = cy + 2; x2 = cx - 1; y2 = cy + 3; x3 = cx + 1; y3 = cy + 3; break;
		case 6: x1 = cx + 1; y1 = cy + 1; x2 = cx + 1; y2 = cy + 3; x3 = cx + 3; y3 = cy + 1; break;
		case 3: x1 = cx + 2; y1 = cy; x2 = cx + 3; y2 = cy + 1; x3 = cx + 3; y3 = cy - 1; break;
		case 2: x1 = cx + 1; y1 = cy - 1; x2 = cx + 3; y2 = cy - 1; x3 = cx + 1; y3 = cy - 3; break;
		case 1: x1 = cx; y1 = cy - 2; x2 = cx - 1; y2 = cy - 3; x3 = cx + 1; y3 = cy - 3; break;
		case 4: x1 = cx - 1; y1 = cy - 1; x2 = cx - 3; y2 = cy - 1; x3 = cx - 1; y3 = cy - 3; break;
		case 7: x1 = cx - 2; y1 = cy; x2 = cx - 3; y2 = cy + 1; x3 = cx - 3; y3 = cy - 1; break;
		default: return 0;
	}

	if (SkillPosDistance(x1, y1, tx, ty) <= iRange + 1 || SkillPosDistance(x2, y2, tx, ty) <= iRange || SkillPosDistance(x3, y3, tx, ty) <= iRange)
	{
		return 1;
	}

	return gObjCalDistance(&gObj[aIndex], &gObj[aTargetIndex]) <= iRange;
}

// dump 14008A570: trapezoid from (-1, 0) / (1, 0) at the caster to (-tx, ty) / (tx, ty), turned fAngle degrees
void CObjUseSkill::SkillFrustrumDegree(int aIndex, float fAngle, float tx, float ty)
{
	LPOBJ lpObj = &gObj[aIndex];

	vec3_t p[4];
	Vector(-tx, ty, 0.f, p[0]);
	Vector(tx, ty, 0.f, p[1]);
	Vector(1.0f, 0.f, 0.f, p[2]);
	Vector(-1.0f, 0.f, 0.f, p[3]);

	vec3_t Angle;
	Vector(0.f, 0.f, fAngle, Angle);

	float Matrix[3][4];
	vec3_t vFrustrum[4];

	AngleMatrix(Angle, Matrix);

	for (int i = 0; i < 4; i++)
	{
		VectorRotate(p[i], Matrix, vFrustrum[i]);
		lpObj->fSkillFrustrumX[i] = (int)vFrustrum[i][0] + lpObj->X;
		lpObj->fSkillFrustrumY[i] = (int)vFrustrum[i][1] + lpObj->Y;
	}
}

// hits of the S22 area skills (attack with the hit index 0..iHitCount-1 of iHitCount, as dump 14066E9B0)
void CObjUseSkill::SkillMultiHit(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf * lpMagic, int iHitCount, BYTE MSBFlag)
{
	for (int i = 0; i < iHitCount; i++)
	{
		gObjAttack(lpObj, lpTargetObj, lpMagic, FALSE, MSBFlag, 0, FALSE, i, FALSE, TRUE, iHitCount);
	}
}

// the usual S22 area skill: viewport targets of the area filter inside CheckSkillRange(center, iRange, iShape, iDir),
// iHitCount hits each, up to iMaxTarget targets (0 = no limit)
void CObjUseSkill::SkillAreaShapeAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iShape, int iDir, int iHitCount, int iMaxTarget)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (this->CheckSkillRange(aCenterIndex, tObjNum, iRange, iShape, iDir) != 1)
		{
			continue;
		}

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, 0);

		if (iMaxTarget > 0 && ++iCount >= iMaxTarget)
		{
			break;
		}
	}
}

// 723 Fire Blow (dump 14059CEE0), 929 Strengthener (1405275C0) / 930 Mastery (1405278A0): frustrum of the skill distance (+1 with
// buff 324, +2 with 328) towards the target, 3 hits; combo: 1 hit and the combo animation (59); the master ones log their own name
void CObjUseSkill::SkillFireBlow(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 929 / 930 Fire Blow (dump 1405275C0 / 1405278A0, 14052777F / 140527A5F) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		if (lpMagic->m_Skill == 929)
		{
			g_Log.Add("[InvalidTargetIndex][MLS_SkillFireBlowStrengthener] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		}
		else if (lpMagic->m_Skill == 930)
		{
			g_Log.Add("[InvalidTargetIndex][MLS_SkillFireBlowMastery] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		}
		else
		{
			g_Log.Add("[InvalidTargetIndex][SkillFireBlow] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		}

		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	float fAngle = (float)this->GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y);
	float fDistance = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (gObjCheckUsedBuffEffect(lpObj, 324) == TRUE)
	{
		fDistance += 1.0f;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 328) == TRUE)
	{
		fDistance += 2.0f;
	}

	this->SkillFrustrumDegree(aIndex, fAngle, 1.5f, fDistance);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false)
		{
			continue;
		}

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) == FALSE)
		{
			if (bCombo != FALSE)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
			}

			continue;
		}

		if (bCombo == FALSE)
		{
			this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 3, 1);
		}
		else
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, bCombo, 2, FALSE, TRUE, 0);	// dump 1405277D7: hit 2 of a hit count 0
			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
		}
	}
}

// 724 Meteor Strike (dump 14059D1E0) / 734 the Magic Gladiator one (14059DA30): row around the target, 3 hits, 5 targets
void CObjUseSkill::SkillMeteorStrike(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add((lpMagic->m_Skill == 734) ? "[InvalidTargetIndex][SkillMeteoStrikeForMagumsa] Index :%d , AccountID : %s" : "[InvalidTargetIndex][SkillMeteoStrike] Index :%d , AccountID : %s", aIndex, gObj[aIndex].AccountID);	// 14059DA69 / 14059D219
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, 1, 6, 0, 3, 5);
}

// 725 Meteor Storm (dump 14059DE30): circle of 6 around the caster, 2 hits, 8 targets
void CObjUseSkill::SkillMeteorStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aIndex, 6, 6, 0, 2, 8);
}

// 726 Soul Seeker (dump 14059D3B0): line of the client angle around the target, 3 hits
void CObjUseSkill::SkillSoulSeeker(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = this->GetSkillDirection(aIndex, aTargetIndex);

	if (btAngle != 0xFF)
	{
		iDir = this->GetSkillDirectionFromAngle(btAngle);
	}

	int iRange = -1;
	int iShape = 0;

	switch (iDir)
	{
		case 1: case 9: iShape = 0; iRange = 1; break;
		case 2: case 8: iShape = 2; iRange = 2; break;
		case 3: case 7: iShape = 1; iRange = 1; break;
		case 4: case 6: iShape = 3; iRange = 2; break;
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (iRange == -1 || this->CheckSkillRange(aTargetIndex, tObjNum, iShape == 0 || iShape == 1 ? 1 : 2, iShape, 0) != 0)
		{
			this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 3, 0);
		}
	}
}

// 727 Focus Shot (dump 14059D5E0): up to 4 targets within 3 of the target, 4 hits, and the list of hit targets (41:35)
void CObjUseSkill::SkillFocusShot(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false || lpMagic->m_Skill != 727)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, 727, aTargetIndex, TRUE);

	WORD wTargets[4];
	int iCount = 0;
	int iTargets = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillPosDistance(gObj[aTargetIndex].X, gObj[aTargetIndex].Y, gObj[tObjNum].X, gObj[tObjNum].Y) >= 3)
		{
			continue;
		}

		if (++iCount >= 5)
		{
			break;
		}

		wTargets[iTargets++] = tObjNum;

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 4, 1);
	}

	if (iCount == 0)
	{
		return;
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iTargets);
}

// 728 (dump 14059DFA0): circle of 6 around the caster, 2 hits, 8 targets
void CObjUseSkill::SkillAreaCircle6(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aIndex, 6, 6, 0, 2, 8);
}

// 729 Fire Beast / 730 Aqua Beast / 738 (dump 14059D8B0): row of 1 around the target, 3 hits, 5 targets
void CObjUseSkill::SkillBeast(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, 1, 6, 0, 3, 5);
}

// 731 Ice Blood (dump 14059E3F0) / 732 Fire Blood (14059E700): wide cone of the skill distance towards the target, 3 hits,
// 10 targets. With its buffs (366/370/371, 365/368/369) and the right weapon the cone is 3 longer and every 3rd use in a
// row adds one more hit (two with buff 371 / 369) and the effect 2019 / 2018
void CObjUseSkill::SkillBlood(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle, bool bIce)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = this->GetSkillDirection(aIndex, aTargetIndex);
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	bool bEnhanced = false;
	bool bCounted = false;
	int iBuff1 = bIce ? 366 : 365;
	int iBuff2 = bIce ? 370 : 368;
	int iBuff3 = bIce ? 371 : 369;

	if (gObjCheckUsedBuffEffect(lpObj, iBuff1) == TRUE || gObjCheckUsedBuffEffect(lpObj, iBuff2) == TRUE || gObjCheckUsedBuffEffect(lpObj, iBuff3) == TRUE)
	{
		if (bIce == true)
		{
			bEnhanced = (lpObj->pInventory[0].IsItem() == TRUE && lpObj->pInventory[0].GetDetailItemType() == 1) ||
				(lpObj->pInventory[1].IsItem() == TRUE && lpObj->pInventory[1].GetDetailItemType() == 1);
		}
		else
		{
			bEnhanced = lpObj->pInventory[0].IsItem() == TRUE && lpObj->pInventory[0].GetDetailItemType() == 0;
		}

		if (bEnhanced == true)
		{
			iRange += 3;
		}
	}

	if (bIce == false && btAngle != 0xFF)
	{
		iDir = this->GetSkillDirectionFromAngle(btAngle);
	}

	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			this->CheckSkillRange(aIndex, tObjNum, iRange, 8, iDir) != 1)
		{
			continue;
		}

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 3, 0);
		iCount++;

		if (bEnhanced == true)
		{
			if (bCounted == false)
			{
				if (lpObj->m_PlayerData->m_iLastUseSkill == lpMagic->m_Skill)
				{
					lpObj->m_PlayerData->m_iBloodSkillCount++;
				}
				else
				{
					lpObj->m_PlayerData->m_iBloodSkillCount = 1;
				}

				bCounted = true;
			}

			if (lpObj->m_PlayerData->m_iBloodSkillCount >= 3)
			{
				BYTE btHit = bIce ? 0 : 3;

				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, btHit, FALSE, TRUE, 3);

				if (gObjCheckUsedBuffEffect(lpObj, iBuff3) == TRUE && (bIce == true || (lpObj->pInventory[0].IsItem() == TRUE && lpObj->pInventory[0].GetDetailItemType() == 0)))
				{
					gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, btHit, FALSE, TRUE, 3);
				}

				GSProtocol.GCMagicAttackNumberSend(lpObj, bIce ? 2019 : 2018, aTargetIndex, TRUE);
				lpObj->m_PlayerData->m_iBloodSkillCount = 0;
			}
		}

		if (iCount >= 10)
		{
			break;
		}
	}
}

// 733 Dark Blast (dump 14059E100): row of 1 around the target, 3 hits, no limit
void CObjUseSkill::SkillDarkBlast(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, 1, 6, 0, 3, 0);
}

// 735 (dump 14059EC10): targets on the side of the client angle, inside a line of 2 around the target, 3 hits
void CObjUseSkill::SkillDirectionalLine(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = this->GetSkillDirection(aIndex, aTargetIndex);

	if (btAngle != 0xFF)
	{
		iDir = this->GetSkillDirectionFromAngle(btAngle);
	}

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		int x = lpObj->X, y = lpObj->Y, tx = gObj[tObjNum].X, ty = gObj[tObjNum].Y;
		bool bBehind;
		int iShape;

		switch (iDir)
		{
			case 1: bBehind = ty > y; iShape = 0; break;
			case 9: bBehind = ty < y; iShape = 0; break;
			case 2: bBehind = tx < x || ty > y; iShape = 2; break;
			case 8: bBehind = tx > x || ty < y; iShape = 2; break;
			case 3: bBehind = tx < x; iShape = 1; break;
			case 7: bBehind = tx > x; iShape = 1; break;
			case 4: bBehind = tx > x || ty > y; iShape = 3; break;
			case 6: bBehind = tx < x || ty < y; iShape = 3; break;
			default: bBehind = true; iShape = 0; break;
		}

		if (bBehind == true || this->CheckSkillRange(aTargetIndex, tObjNum, 2, iShape, 0) != 0)
		{
			this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 3, 0);
		}
	}
}

// 736 (dump 14059EA90): cone of 1 from the target looking away from the caster, 3 hits, 9 targets
void CObjUseSkill::SkillAreaCone(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, 1, 7, this->GetSkillDirection(aIndex, aTargetIndex), 3, 9);
}

// 737 Wind Soul (dump 14059E270): circle of 2 around the target, 3 hits, 9 targets
void CObjUseSkill::SkillWindSoul(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillAreaShapeAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, 2, 6, 0, 3, 9);
}

// 739 Dark Phoenix Shot (dump 14059DC00): circle of 1 around the target, 3 hits; 10% to stun (buff 132, 10 s) out of
// the safe zone: -30 / -20 (monster / player)
void CObjUseSkill::SkillDarkPhoenixShot(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			this->CheckSkillRange(aTargetIndex, tObjNum, 1, 6, 0) != 1)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[tObjNum];

		this->SkillMultiHit(lpObj, lpTargetObj, lpMagic, 3, 0);

		if (rand() % 100 < 10 && (MapC[lpTargetObj->MapNumber].GetAttr(lpTargetObj->X, lpTargetObj->Y) & 1) == 0)
		{
			int iValue = (lpTargetObj->Type == OBJ_MONSTER) ? 30 : ((lpTargetObj->Type == OBJ_USER) ? 20 : 0);

			gObjAddBuffEffect(lpTargetObj, 132, 75, iValue, 0, 0, 10);
		}
	}
}

// C3 41:35 (dump: every S22 area skill): the targets hit by a skill
void CObjUseSkill::GCSkillTargetListSend(LPOBJ lpObj, int iSkill, WORD * lpTargets, int iCount)
{
	if (iCount <= 0)
	{
		return;
	}

	BYTE btBuf[sizeof(PMSG_SKILL_TARGET_LIST) + sizeof(WORD) * 75];
	PMSG_SKILL_TARGET_LIST * lpMsg = (PMSG_SKILL_TARGET_LIST *)btBuf;
	int iSize = sizeof(PMSG_SKILL_TARGET_LIST) + sizeof(WORD) * iCount;

	memset(btBuf, 0, sizeof(btBuf));
	PHeadSubSetBE(btBuf, 0x41, 0x35, iSize);
	lpMsg->wSkill = iSkill;
	lpMsg->wIndex = lpObj->m_Index;
	lpMsg->wCount = iCount;
	memcpy(&btBuf[sizeof(PMSG_SKILL_TARGET_LIST)], lpTargets, sizeof(WORD) * iCount);

	if (lpObj->Type == OBJ_USER)
	{
		IOCP.DataSend(lpObj->m_Index, btBuf, iSize);
	}

	GSProtocol.MsgSendV2(lpObj, btBuf, iSize);
}

// as SkillAreaShapeAttack, and the hit targets go in 41:35
void CObjUseSkill::SkillAreaShapeAttackList(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iShape, int iDir, int iHitCount, BYTE MSBFlag, int iMaxTarget)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 911 / 916 and the Death Fire / Ice 825 / 826 / 835 / 836 (dump 140523500 / 140526460 / 1405230B0, 140523604 / 140526570 / 140523235) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;
	WORD wTargets[75];
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false ||
			this->CheckSkillRange(aCenterIndex, tObjNum, iRange, iShape, iDir) != 1)
		{
			continue;
		}

		wTargets[iCount++] = tObjNum;
		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHitCount, MSBFlag);

		if (iMaxTarget > 0 && iCount >= iMaxTarget)
		{
			break;
		}
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
}

// dump 140593EF0: is (x, y) inside the skill distance (+ iAdd + 1) of the caster
bool CObjUseSkill::CheckSkillTargetPosition(LPOBJ lpObj, int iSkill, int x, int y, int iAdd)
{
	if (lpObj->Type != OBJ_USER)
	{
		return true;
	}

	int iDistance = MagicDamageC.GetSkillDistance(iSkill) + iAdd + 1;

	return abs(x - lpObj->X) <= iDistance && abs(y - lpObj->Y) <= iDistance;
}

// 283 Magic Arrow / 284 Plasma Ball / 285 Lightning Storm / 292 Sword Inertia / 2001 Dark Plasma / 2012 / 1214 Chaos Blade (dump 14059FA10), the master skills 748..751 / 779 / 780 / 820..822 (dump 140520910):
// C1 41:60 with the projectile, the hits come by the multi-target attack (Dark Plasma: dump 14059FF70)
void CObjUseSkill::SkillProjectileSend(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir)
{
	LPOBJ lpObj = &gObj[aIndex];
	PMSG_SKILL_PROJECTILE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetBE((LPBYTE)&pMsg, 0x41, 0x60, sizeof(pMsg));
	pMsg.SkillH = SET_NUMBERH(lpMagic->m_Skill);
	pMsg.SkillL = SET_NUMBERL(lpMagic->m_Skill);
	pMsg.NumberH = SET_NUMBERH(aIndex);
	pMsg.NumberL = SET_NUMBERL(aIndex);

	switch (lpMagic->m_Skill)
	{
		case 283:	// Magic Arrow (dump 14059FA10): 3 arrows of 5 steps
			pMsg.btDir = dir;
			pMsg.btDistance = 5;
			pMsg.btSubCount = 3;
			pMsg.btCount = 1;
			break;
		case 284:	// Plasma Ball: from the caster
			pMsg.iX = lpObj->X;
			pMsg.iY = lpObj->Y;
			pMsg.btDir = dir;
			pMsg.btDistance = 4;
			pMsg.fSpeed = 2.0f;
			pMsg.btRange = 8;
			pMsg.btValue1 = 5;
			pMsg.btValue2 = 5;
			break;
		case 285:	// Lightning Storm: on the target spot
			pMsg.iX = x;
			pMsg.iY = y;
			pMsg.btRange = 5;
			break;
		case 292:	// Sword Inertia
			pMsg.btSubCount = 3;
			break;
		case 2001:
			pMsg.iX = x;
			pMsg.iY = y;
			pMsg.btDir = dir;
			pMsg.btDistance = MagicDamageC.GetSkillDistance(2001);
			pMsg.fSpeed = 2.0f;
			pMsg.btRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
			pMsg.btValue1 = 5;
			pMsg.btValue2 = 5;
			break;
		case 748:	// Magic Arrow Strengthener / Mastery
		case 749:
			pMsg.btDir = dir;
			pMsg.btDistance = 5;
			pMsg.btSubCount = (lpMagic->m_Skill == 748) ? 3 : 4;
			pMsg.btCount = 1;
			break;
		case 750:	// Plasma Ball Strengthener / Mastery: from the caster
		case 751:
			pMsg.iX = lpObj->X;
			pMsg.iY = lpObj->Y;
			pMsg.btDir = dir;
			pMsg.btDistance = (lpMagic->m_Skill == 750) ? 4 : 5;
			pMsg.fSpeed = 2.0f;
			pMsg.btRange = 8;
			pMsg.btValue1 = 5;
			pMsg.btValue2 = 5;
			break;
		case 779:	// Sword Inertia Strengthener / Mastery
		case 780:
			pMsg.btSubCount = 3;
			break;
		case 820:	// Dark Plasma Strengthener / Proficiency / Mastery: values + 5 of the master skills of the chain
		case 821:
		case 822:
			pMsg.iX = x;
			pMsg.iY = y;
			pMsg.btDir = dir;
			pMsg.fSpeed = 2.0f;
			pMsg.btDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
			pMsg.btRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

			if (lpMagic->m_Skill == 820)
			{
				pMsg.btValue1 = (BYTE)(int)(g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(820), lpMagic->m_Level) + 5.0f);
				pMsg.btValue2 = 5;
			}
			else if (lpMagic->m_Skill == 821)
			{
				pMsg.btValue1 = (BYTE)(int)(g_SkillTree4th.GetBrandSkillValue(lpObj, 821, 1) + 5.0f);
				pMsg.btValue2 = (BYTE)(int)(g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(821), lpMagic->m_Level) + 5.0f);
			}
			else
			{
				pMsg.btRange++;
				pMsg.btValue1 = (BYTE)(int)(g_SkillTree4th.GetBrandSkillValue(lpObj, 822, 2) + 5.0f);
				pMsg.btValue2 = (BYTE)(int)(g_SkillTree4th.GetBrandSkillValue(lpObj, 822, 1) + 5.0f);
			}
			break;
		default:
			pMsg.btCount = (BYTE)(lpObj->m_PlayerData->m_iBloodSkillCount - 1);
			break;
	}

	if (lpObj->Type == OBJ_USER)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}

	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 2002 Ice Break (dump 1405A22F0) / 2005 Bursting Flare (1405A29A0): frustrum of the skill distance towards the target,
// 3 hits; Bursting Flare one more hit to the targets within 4
void CObjUseSkill::SkillIceBreak(int aIndex, CMagicInf * lpMagic, int aTargetIndex, bool bBurstingFlare)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 823 / 824 Ice Break (dump 140522EE0, 140522FF9) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	float fAngle = (float)this->GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y);
	float fDistance = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (lpMagic->m_Skill == 824)	// Ice Break Mastery (dump 140522EE0)
	{
		fDistance += 1.0f;
	}

	this->SkillFrustrumDegree(aIndex, fAngle, 1.5f, fDistance);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false)
		{
			continue;
		}

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != FALSE)
		{
			this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 3, 1);
		}

		if (bBurstingFlare == true && gObjCalDistance(lpObj, &gObj[tObjNum]) <= 4)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, TRUE, 1, FALSE, TRUE, 3);
		}
	}
}

// 2003 Ice Blast (dump 1405A27F0): targets within the skill distance of (x, y), 2 delayed hits (100 / 200 ms)
void CObjUseSkill::SkillIceBlast(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || this->CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, x, y, 0) == false)
	{
		return;
	}

	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillPosDistance(x, y, gObj[tObjNum].X, gObj[tObjNum].Y) <= iDistance)
		{
			for (int i = 0, delay = 100; delay < 300; i++, delay += 100)
			{
				gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, delay, lpMagic->m_Skill, 0, i, 2);
			}
		}
	}
}

// 2004 Death Fire / 2006 Death Ice (dump 1405A24D0): cross of the skill distance around the target, 2 hits
void CObjUseSkill::SkillDeathFire(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = this->GetSkillDirection(aIndex, aTargetIndex);

	if (btAngle != 0xFF)
	{
		iDir = this->GetSkillDirectionFromAngle(btAngle);
	}

	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (lpMagic->m_Skill == 826 || lpMagic->m_Skill == 836)	// Death Fire / Death Ice Mastery (dump 1405230B0)
	{
		iRange++;
	}

	this->SkillAreaShapeAttackList(aIndex, lpMagic, aTargetIndex, aTargetIndex, iRange, 4, iDir, 2, 1, 0);
}

// 2036 / 894 / 1235 Oversting (dump 14059BAF0 + targets 14059BD10) and 2065 Oversting of Saturation (dump 14028C9C0, same
// collector): up to 6 targets within the skill distance + 1 the caster may hit, a delayed barrage (61) on each and C1 30
// {skill, caster + 9 targets}. The target list (caster first) and its count stay in DarkSideTarget / DarkSideCount (pUserData
// +0xA9F2 / +0xA9F0) for CGRageAttack. Without targets 2036 sends nothing; 2065 still sends the packet and stores the list
void CObjUseSkill::SkillOversting(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->CloseCount >= 0 || lpMagic == NULL || aTargetIndex == 0)	// 14059BB4B / 14059BE6B
	{
		return;
	}

	if (lpMagic->m_Skill != 2036 && lpMagic->m_Skill != 894 && lpMagic->m_Skill != 1235 && lpMagic->m_Skill != 2065)	// dump 14059BE3E
	{
		return;
	}

	WORD wTargets[10];
	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill) + 1;
	int iMax = 6;
	int iCount = 0;

	if (lpMagic->m_Skill == 1235)
	{
		iMax = (int)(g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1235, 1012) + 6.0f);
		iDistance = (int)(g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1235, 1009) + (float)iDistance);
	}

	if (lpMagic->m_Skill == 2065)
	{
		iMax = (int)(g_AbilityCard.GetSkillEnhanceValue(lpObj, 2065, 1012) + (float)iMax);
		iDistance = (int)(g_AbilityCard.GetSkillEnhanceValue(lpObj, 2065, 1009) + (float)iDistance);
	}

	for (int i = 0; i < 10; i++)
	{
		wTargets[i] = 18000;
	}

	wTargets[0] = aIndex;

	for (int n = 0; n < MaxViewportMonster && iCount < iMax && iCount < 9; n++)
	{
		if (lpObj->VpPlayer2[n].state != 1)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObj[tObjNum].m_State != 2 ||
			this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false || gObjAttackQ(&gObj[tObjNum]) == FALSE ||
			SkillPosDistance(lpObj->X, lpObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) > iDistance)
		{
			continue;
		}

		wTargets[1 + iCount++] = tObjNum;
	}

	if (iCount == 0 && lpMagic->m_Skill != 2065)	// 14059BC53
	{
		return;
	}

	PMSG_SKILL_DARKSIDE_TARGET pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetBE((LPBYTE)&pMsg, 0x30, sizeof(pMsg));
	pMsg.wSkill = (lpMagic->m_Skill == 2065) ? 2065 : 2036;
	memcpy(pMsg.wTarget, wTargets, sizeof(pMsg.wTarget));

	lpObj->m_PlayerData->DarkSideCount = iCount;
	memcpy(lpObj->m_PlayerData->DarkSideTarget, wTargets, sizeof(wTargets));	// 14059BC5F / 14028CB2B

	for (int i = 1; i <= iCount; i++)
	{
		if (i == 1 && (lpMagic->m_Skill == 1235 || lpMagic->m_Skill == 2065))
		{
			g_SkillTree4th.SkillExtraAbility(lpObj, wTargets[i], lpMagic);
		}

		gObjAddAttackProcMsgSendDelay(lpObj, 61, aIndex, (lpMagic->m_Skill == 2065) ? 15 : 5, lpMagic->m_Skill, wTargets[i], iCount, 0);
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 14059AE70 (attack proc 61 of 274 / 276 / 2036): 3 hits (2 for 276) if the target is within 3 (6 for Oversting)
void CObjUseSkill::SkillBarrageOneTarget(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][SkillBarrageJustOneTarget] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	if (this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == false)
	{
		return;
	}

	int iHits = (lpMagic->m_Skill == 276) ? 2 : 3;
	int iDistance = (lpMagic->m_Skill == 274 || lpMagic->m_Skill == 276) ? 3 : ((lpMagic->m_Skill == 2036) ? 6 : 0);

	if (gObjCalDistance(lpObj, &gObj[aTargetIndex]) > iDistance)
	{
		return;
	}

	for (int i = 0; i < iHits; i++)
	{
		gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, i == 0, 1, 0, bCombo, i, FALSE, TRUE, iHits);
	}
}

// 2085 Wild Breath (dump 14059BFA0): up to 6 targets within the skill distance, 3 delayed hits (200 ms)
void CObjUseSkill::SkillWildBreath(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 896 Wild Breath (dump 1405207B0, 14052085C) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;
	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false ||
			gObjCalDistance(lpObj, &gObj[tObjNum]) > iDistance)
		{
			continue;
		}

		for (int i = 0; i < 3; i++)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 200, lpMagic->m_Skill, 0, i, 3);
		}

		if (++iCount >= 6)
		{
			break;
		}
	}
}

// 2091 Alchemy: Angel Homunculus (dump 1405A52A0): frustrum of 6 x 6 towards the client angle, 1 hit, 6 targets
void CObjUseSkill::SkillAngelHomunculus(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE TargetPos)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 900 / 901 Angel Homunculus (dump 140524F90 / 140525260, 1405250BB / 14052538B) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;
	WORD wTargets[75];
	int iCount = 0;
	int iMax = (lpMagic->m_Skill == 901) ? 7 : 6;	// Angel Homunculus Mastery (dump 140525260)

	this->SkillFrustrumDegree(aIndex, (float)(TargetPos * 360 / 255), 6.0f, 6.0f);	// dump 140694ED0

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false ||
			SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != 1)
		{
			continue;
		}

		wTargets[iCount++] = tObjNum;
		gObjAttack(lpObj, &gObj[tObjNum], lpMagic, TRUE, 1, 0, FALSE, 0, FALSE);

		if (iCount >= iMax)
		{
			break;
		}
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
}

// 2092 Alchemy: Ignition Bomber (dump 1405A5580): circle of half the skill distance around the target, 1 hit, 6 targets
void CObjUseSkill::SkillIgnitionBomber(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 903 / 904 Ignition Bomber (dump 140525530 / 140525750, 140525612 / 14052583E) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;
	int iCount = 0;
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill) / 2;

	if (lpMagic->m_Skill == 904)	// Ignition Bomber Mastery (dump 140525750)
	{
		iRange++;
	}

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false ||
			this->CheckSkillRange(aTargetIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, 0, FALSE);

		if (++iCount >= 6)
		{
			break;
		}
	}

	WORD wTarget = aTargetIndex;

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, &wTarget, 1);
}

// 2102 Rune Phrase (dump 1405A6590): circle of 7 around the caster, 2 hits, 6 targets; from the 3rd use in a row 30% of
// effect 2104 and the debuff 446 (type 23, 30, 60 s) on each target
void CObjUseSkill::SkillRunePhrase(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type == OBJ_USER)
	{
		if (lpObj->m_PlayerData->m_iLastUseSkill == lpMagic->m_Skill)
		{
			lpObj->m_PlayerData->m_iRunePhraseCount++;
		}
		else
		{
			lpObj->m_PlayerData->m_iRunePhraseCount = 1;
		}
	}

	WORD wTargets[75];
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			this->CheckSkillRange(aIndex, tObjNum, 7, 6, 0) != 1)
		{
			continue;
		}

		wTargets[iCount++] = tObjNum;
		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 2, 0);

		if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iRunePhraseCount >= 3 && rand() % 100 < 30)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, 2104, tObjNum, TRUE);
			gObjAddBuffEffect(&gObj[tObjNum], 446, 23, 30, 0, 0, 60);
		}

		if (iCount >= 6)
		{
			break;
		}
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iRunePhraseCount >= 3)
	{
		lpObj->m_PlayerData->m_iRunePhraseCount = 0;
	}
}

// Crusader skills (dump 1405A6940 / 1405A6B40 / 1405A6E40): only with a weapon of ItemKindB 123 in the right hand
// Local integration of S22 IGC.GameServer_R_dump.exe sub_1405A6940/sub_1405A6B40/sub_1405A6E40 weapon checks; use the existing bounded item-kind owner.
bool CObjUseSkill::IsCrusaderWeapon(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	CItem *lpItem = &lpObj->pInventory[0];

	return lpItem->IsItem() == TRUE && GetItemKindB(lpItem->m_Type) == ITEM_KIND_B_HAMMER;
}

// 2105 Divine Fall (dump 1405A6940): targets within the skill distance of (x, y), 1 hit, 6 targets
// S22 IGC.GameServer_R_dump.exe sub_1405A6940, sub_140526750 and sub_140526940; local correction bounds viewport indices before access.
void CObjUseSkill::SkillDivineFall(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->IsCrusaderWeapon(lpObj) == false || this->CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, x, y, 0) == false)
	{
		return;
	}

	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	int iCount = 0;

	if (lpMagic->m_Skill == 920) // Divine Fall Mastery (dump 140526940)
	{
		iDistance++;
	}

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		// dump 140526878 / 140526A68: the master versions 919 / 920 check the target with the master copy (140514DD0)
		if (lpTarget->Live == FALSE ||
			this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, lpMagic->m_Skill == 919 || lpMagic->m_Skill == 920) == false ||
			SkillPosDistance(x, y, lpTarget->X, lpTarget->Y) > iDistance)
		{
			continue;
		}

		gObjAttack(lpObj, lpTarget, lpMagic, FALSE, 0, 0, FALSE, 0, FALSE);

		if (++iCount >= 6)
		{
			break;
		}
	}
}

// 2106 Holly Sweep (dump 1405A6B40): targets within the skill distance of the caster, 2 hits, 6 targets
// S22 IGC.GameServer_R_dump.exe sub_1405A6B40; local correction bounds viewport indices before access.
void CObjUseSkill::SkillHollySweep(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->IsCrusaderWeapon(lpObj) == false)
	{
		return;
	}

	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	WORD wTargets[75];
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (lpTarget->Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			SkillPosDistance(lpObj->X, lpObj->Y, lpTarget->X, lpTarget->Y) > iDistance)
		{
			continue;
		}

		wTargets[iCount++] = tObjNum;
		this->SkillMultiHit(lpObj, lpTarget, lpMagic, 2, 0);

		if (iCount >= 6)
		{
			break;
		}
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
}

// 2107 Secred Impact (dump 1405A6E40): circle of 7 around the target, 2 hits, 6 targets; C3 41:35 of 50 bytes with the
// picked target first (flag 0) and the hit targets (flag 1)
// S22 IGC.GameServer_R_dump.exe sub_1405A6E40 and sub_140526E50; local correction bounds viewport indices before access.
void CObjUseSkill::SkillSacredImpact(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpCenter = &gObj[aTargetIndex];

	if (this->IsCrusaderWeapon(lpObj) == false ||
		this->CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, lpCenter->X, lpCenter->Y, 0) == false)
	{
		return;
	}

	PMSG_SKILL_TARGET_HIT_LIST pMsg{};
	WORD wCount = 1;
	int iHit = 0;

	PHeadSubSetBE((LPBYTE)&pMsg, 0x41, 0x35, sizeof(pMsg));
	pMsg.wTarget[0] = aTargetIndex;

	for (int n = 0; n < MaxViewportMonster && wCount < 10; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		// dump 140526FF1: the master version 923 checks the target with the master copy (140514DD0)
		if (lpTarget->Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, lpMagic->m_Skill == 923) == false ||
			this->CheckSkillRange(aTargetIndex, tObjNum, 7, 6, 0) != 1)
		{
			continue;
		}

		pMsg.wTarget[wCount] = tObjNum;
		pMsg.wHit[wCount] = 1;
		wCount++;

		this->SkillMultiHit(lpObj, lpTarget, lpMagic, 2, 0);

		if (++iHit >= 6)
		{
			break;
		}
	}

	pMsg.wSkill = lpMagic->m_Skill;
	pMsg.wIndex = aIndex;
	pMsg.wCount = wCount;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 283 Magic Arrow (dump 14059FBC0) / 748 Strengthener / 749 Mastery (140520C80): the reported target and up to 3 more within 1
// of it, 1 hit (2 for 749), 41:35
void CObjUseSkill::SkillMagicArrow(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	// the master skills 748 / 749 Magic Arrow (dump 140520C80, 140520D96) check the targets with the master copy 140514DD0
	bool bMasterSkill = g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE;

	if (ObjectMaxRange(aTargetIndex) == false || (lpMagic->m_Skill != 283 && lpMagic->m_Skill != 748 && lpMagic->m_Skill != 749))
	{
		return;
	}

	WORD wTargets[5];
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum, bMasterSkill) == false ||
			SkillPosDistance(gObj[aTargetIndex].X, gObj[aTargetIndex].Y, gObj[tObjNum].X, gObj[tObjNum].Y) >= 1)
		{
			continue;
		}

		if (iCount + 1 >= 5)
		{
			break;
		}

		wTargets[iCount++] = tObjNum;
		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, (lpMagic->m_Skill == 749) ? 2 : 1, 1);
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
}

// 284 Plasma Ball (Rune Wizard, dump 14059FE50) / 292 Sword Inertia (Slayer, 1405A1590) / 2001 Dark Plasma (14059FF70) and
// their master skills 750 / 751 (140520F70), 779 / 780 (1405227B0), 820..822 (1405233E0): one hit of the projectile and the
// magic timer of the caster restarts
void CObjUseSkill::SkillProjectileHit(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][SkillProjectile][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return;
	}

	if (gObjIsConnected(aIndex) == FALSE && gObjIsConnected(aTargetIndex) == FALSE)
	{
		return;
	}

	bool bRuneWizard = lpMagic->m_Skill == 284 || lpMagic->m_Skill == 750 || lpMagic->m_Skill == 751;
	bool bSlayer = lpMagic->m_Skill == 292 || lpMagic->m_Skill == 779 || lpMagic->m_Skill == 780;

	if (lpObj->Type != OBJ_USER || (bRuneWizard == true && lpObj->Class != CLASS_RUNEWIZARD) || (bSlayer == true && lpObj->Class != CLASS_SLAYER))
	{
		return;
	}

	lpObj->UseMagicNumber = lpMagic->m_Skill;	// dump 14059FF70 / 14059FE50 / 1405233E0 ...: obj+0xA9A, the low byte of the skill
	lpObj->UseMagicTime = GetTickCount();
	lpObj->UseMagicCount = 0;

	gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, FALSE, 1, 0, FALSE, 0, FALSE);
}

// 285 Lightning Storm (dump 1405A0490): targets within 4 of the reported position, 3 hits, 8 targets
void CObjUseSkill::SkillLightningStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE x, BYTE y)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			SkillPosDistance(x, y, gObj[tObjNum].X, gObj[tObjNum].Y) > 4)
		{
			continue;
		}

		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 3, 1);

		if (++iCount >= 8)
		{
			break;
		}
	}
}

// dump 14059AA70: the targets of Dark Side (263 / 559 / 563 / 1113 / 2061), the picked target first, up to 5 within the skill
// distance (1113: 1012 + 5 within distance + 1009)
int CObjUseSkill::SkillMonkDarkSideGetTargetIndex(int aIndex, int aTargetIndex, CMagicInf* lpMagic, WORD *Target)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iMax = 5;
	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (lpMagic->m_Skill == 1113)
	{
		iMax = (int)(g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1113, 1012) + 5.0f);
		iDistance = (int)(g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1113, 1009) + (float)iDistance);
	}

	if (lpMagic->m_Skill == 2061)
	{
		iMax = (int)(g_AbilityCard.GetSkillEnhanceValue(lpObj, 2061, 1012) + (float)iMax);
		iDistance = (int)(g_AbilityCard.GetSkillEnhanceValue(lpObj, 2061, 1009) + (float)iDistance);
	}

	if (Target == NULL)
	{
		return FALSE;
	}

	if (lpMagic->m_Skill != 263 && lpMagic->m_Skill != 559 && lpMagic->m_Skill != 563 && lpMagic->m_Skill != 1113 && lpMagic->m_Skill != 2061)
	{
		return FALSE;
	}

	if (aTargetIndex == 0)
	{
		return FALSE;
	}

	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state != 1 || lpObj->VpPlayer2[n].type != OBJ_USER)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || tObjNum != aTargetIndex || gObj[tObjNum].Live == FALSE || gObj[tObjNum].m_State != 2 ||
			this->CalDistance(lpObj->X, lpObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) > iDistance)
		{
			continue;
		}

		Target[iCount++] = tObjNum;
		break;
	}

	for (int n = 0; n < MaxViewportMonster && iCount < iMax; n++)
	{
		if (lpObj->VpPlayer2[n].state != 1)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObj[tObjNum].m_State != 2 ||
			this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false || gObjAttackQ(&gObj[tObjNum]) == FALSE ||
			this->CalDistance(lpObj->X, lpObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) > iDistance)
		{
			continue;
		}

		bool bListed = false;

		for (int i = 0; i < iCount; i++)
		{
			if (Target[i] == tObjNum)
			{
				bListed = true;
				break;
			}
		}

		if (bListed == false)
		{
			Target[iCount++] = tObjNum;
		}
	}

	return TRUE;
}

// dump 140599FC0 (263 / 559 / 563) / 14008FAB0 (1113): C1 30 {263, 10 targets} and a delayed barrage (attack proc 61) on each
void CObjUseSkill::SkillDarkSide(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	WORD wTargetList[MAX_DARKSIDE_TARGET];

	for (int i = 0; i < MAX_DARKSIDE_TARGET; i++)
	{
		wTargetList[i] = 10000;
	}

	if (lpObj->Type != OBJ_USER || lpObj->CloseCount >= 0 || lpMagic == NULL ||
		this->SkillMonkDarkSideGetTargetIndex(aIndex, aTargetIndex, lpMagic, wTargetList) == FALSE)
	{
		return;
	}

	PMSG_SKILL_DARKSIDE_TARGET pMsg;
	int iCount = 0;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetBE((LPBYTE)&pMsg, 0x30, sizeof(pMsg));
	pMsg.wSkill = (lpMagic->m_Skill == 2061) ? 2061 : 263;
	memcpy(pMsg.wTarget, wTargetList, sizeof(pMsg.wTarget));

	lpObj->m_PlayerData->DarkSideCount = 0;

	for (int i = 0; i < MAX_DARKSIDE_TARGET; i++)
	{
		if (wTargetList[i] == 10000)
		{
			continue;
		}

		lpObj->m_PlayerData->DarkSideCount++;
		gObjAddAttackProcMsgSendDelay(lpObj, 61, aIndex, (lpMagic->m_Skill == 1113 || lpMagic->m_Skill == 2061) ? 15 : 5, lpMagic->m_Skill, wTargetList[i]);

		if (++iCount == 1 && (lpMagic->m_Skill == 1113 || lpMagic->m_Skill == 2061))
		{
			g_SkillTree4th.SkillExtraAbility(lpObj, wTargetList[i], lpMagic);
		}
	}

	memcpy(lpObj->m_PlayerData->DarkSideTarget, wTargetList, sizeof(wTargetList));
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 9 Evil Spirit of Medusa (monster 561 / 921, dump 1405998B0): viewport players closer than 6 that have no target of their own
// (TargetNumber < 0) or are the picked one; a delayed hit (300 ms) on the picked target and on up to 5 targets in all, and the
// poison (buff 55, 3 per tick, 20 s) when they are not poisoned and the poison resistance fails
int CObjUseSkill::SkillEvilSpiritForMedusa(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	int HitCount = 0;

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || lpObj->VpPlayer2[n].type != OBJ_USER)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[tObjNum];

		if (lpTargetObj->TargetNumber >= 0 && tObjNum != aTargetIndex)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, lpTargetObj) >= 6)
		{
			continue;
		}

		if (tObjNum != aTargetIndex && HitCount >= 5)
		{
			continue;
		}

		gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 300, lpMagic->m_Skill, 0);
		HitCount++;

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_POISON) == FALSE && retResistance(lpTargetObj, 1) == 0)
		{
			lpTargetObj->lpAttackObj = lpObj;
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, 3, 0, 0, 20);
		}
	}

	return TRUE;
}

// 2028 Charge Slash of the Illusion Avatar (monster 918, dump 1405A0090; a player's 2028 goes to SkillChargeSlash): the avatar
// jumps onto the target (0..1 tile off), then wide cone (shape 8) of 1 in the target direction on non-player targets of the area
// filter, 2 hits each, up to 8 targets; 41:35 with the target index
void CObjUseSkill::SkillIllusionAvatarChargeSlash(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_MONSTER || lpObj->Class != 918)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	lpObj->MTX = lpTargetObj->X;
	lpObj->MTY = lpTargetObj->Y;

	BYTE btX = (BYTE)(lpTargetObj->X + rand() % 2);
	BYTE btY = (BYTE)(lpTargetObj->Y + rand() % 2);

	PMSG_POSISTION_SET pMove;

	pMove.h.c = 0xC1;
	pMove.h.headcode = C2S_POSITION_SET;
	pMove.h.size = sizeof(pMove);
	pMove.X = btX;
	pMove.Y = btY;

	lpObj->m_ActState.Move = 0;
	lpObj->m_Rest = 0;

	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(btX, btY);

	lpObj->Dir = lpTargetObj->Dir;
	GSProtocol.RecvPositionSetProc(&pMove, lpObj->m_Index);

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = this->GetSkillDirection(aIndex, aTargetIndex);
	WORD wTargets[MAX_VIEWPORT];
	int iCount = 0;

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObj[tObjNum].Type == OBJ_USER)
		{
			continue;
		}

		if (this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false || this->CheckSkillRange(aIndex, tObjNum, 1, 8, iDir) != 1)
		{
			continue;
		}

		wTargets[iCount++] = tObjNum;
		this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 2, 0);

		if (iCount >= 8)
		{
			break;
		}
	}

	this->GCSkillTargetListSendIndex(lpObj, lpMagic->m_Skill, aTargetIndex, wTargets, iCount);
}

// 1501 Sword Blow (dump 140593810): within the skill distance (+ 1 / 2 with the buffs 324 / 328) of the target, shape 8 of range 2
// around the target in the caster's direction, area filter of the S22 skills, 5 targets, 3 hits (combo: one combo hit and the
// effect 59); 41:35 with the hit targets
void CObjUseSkill::SkillSwordBlow(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][SkillSwordBlow] Index : %d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	int iDir = this->GetSkillDirection(aIndex, aTargetIndex);
	float fDistance = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (gObjCheckUsedBuffEffect(lpObj, 324) == TRUE)
	{
		fDistance += 1.0f;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 328) == TRUE)
	{
		fDistance += 2.0f;
	}

	if ((float)gObjCalDistance(lpObj, &gObj[aTargetIndex]) > fDistance)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	WORD wTargets[MAX_VIEWPORT];
	int iCount = 0;

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (this->CheckSkillRange(aTargetIndex, tObjNum, 2, 8, iDir) != 1)
		{
			continue;
		}

		wTargets[iCount++] = tObjNum;

		if (bCombo != FALSE)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, bCombo, 0, FALSE);
			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
		}
		else
		{
			this->SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 3, 0);
		}

		if (iCount >= 5)
		{
			break;
		}
	}

	this->GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
}

// 274 Magic Pin (dump 14059B200): the barrage of SkillBarrageOneTarget without combo, then 274 to the target
void CObjUseSkill::SkillMagicPin(LPOBJ lpObj, CMagicInf * lpMagic, int aTargetIndex)
{
	if (lpObj == NULL)
	{
		return;
	}

	if (ObjectMaxRange(lpObj->m_Index) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	this->SkillBarrageOneTarget(lpObj->m_Index, lpMagic, aTargetIndex, FALSE);
	GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_MAGIC_PIN, aTargetIndex, TRUE);
}

// 275 Clash (dump 14059B9D0): pushes back 3 squares the live area targets at most 3 from the caster (no damage here)
void CObjUseSkill::SkillClash(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false || lpMagic == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE)
		{
			continue;
		}

		if (this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, &gObj[tObjNum]) <= 3)
		{
			gObjBackSpring2(&gObj[tObjNum], lpObj, 3);
		}
	}
}

// 740 Archangel's Will (dump 14059EF90): with a Blessed Archangel weapon (ItemList Type 8) in either hand, the period buff 246 of
// BuffEffectManager.xml <Period> on the caster, or on his party members on his map within PartySkillRange
void CObjUseSkill::SkillArchangelWill(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER && lpObj->m_RecallMon == -1)
	{
		return;
	}

	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpObj->pInventory[0].m_Type);

	if (lpAttr == NULL || lpAttr->ItemCategory != ITEMTYPE_BLESSED_ARCHANGEL)
	{
		lpAttr = GetItemAttr(lpObj->pInventory[1].m_Type);

		if (lpAttr == NULL || lpAttr->ItemCategory != ITEMTYPE_BLESSED_ARCHANGEL)
		{
			return;
		}
	}

	int partynum = lpObj->PartyNumber;
	int partyindex[MAX_USER_IN_PARTY];

	memset(partyindex, -1, sizeof(partyindex));

	if (partynum != -1)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int index = gParty.m_PartyS[partynum].Number[i];

			if (index < 0)
			{
				continue;
			}

			LPOBJ lpPartyObj = &gObj[index];

			if (lpPartyObj->MapNumber == lpObj->MapNumber && gObjCalDistance(lpObj, lpPartyObj) <= this->m_SkillData.PartySkillRange)
			{
				partyindex[i] = lpPartyObj->m_Index;
			}
		}
	}

	LPPERIOD_BUFF_EFFECT_INFO lpPeriBuff = g_BuffEffectSlot.GetPeriodBuffInfo(BUFFTYPE_ARCHANGEL_S_WILL);

	if (lpPeriBuff == NULL)
	{
		return;
	}

	if (partynum == -1)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_ARCHANGEL_S_WILL, lpPeriBuff->btEffectType1, lpPeriBuff->wEffectValue1, lpPeriBuff->btEffectType2,
			lpPeriBuff->wEffectValue2, lpPeriBuff->dwDuration);
		GSProtocol.GCMagicAttackNumberSend(lpObj, 740, lpObj->m_Index, TRUE);
		return;
	}

	for (int j = 0; j < MAX_USER_IN_PARTY; j++)
	{
		if (partyindex[j] == -1)
		{
			continue;
		}

		LPOBJ lpPartyObj = &gObj[partyindex[j]];

		gObjAddBuffEffect(lpPartyObj, BUFFTYPE_ARCHANGEL_S_WILL, lpPeriBuff->btEffectType1, lpPeriBuff->wEffectValue1, lpPeriBuff->btEffectType2,
			lpPeriBuff->wEffectValue2, lpPeriBuff->dwDuration);
		GSProtocol.GCMagicAttackNumberSend(lpObj, 740, lpPartyObj->m_Index, TRUE);
	}
}

// dump 14059F870: dash skills that SkillSettings.ini BlockDashSkillsWithFenrir blocks while riding a Fenrir
bool CObjUseSkill::IsDashSkill(int iSkill)
{
	switch (iSkill)
	{
		case AT_SKILL_SWORD1:	// 19 Falling Slash
		case AT_SKILL_SWORD2:	// 20 Lunge
		case AT_SKILL_SWORD3:	// 21 Uppercut
		case AT_SKILL_SWORD4:	// 22 Cyclone
		case AT_SKILL_SWORD5:	// 23 Slash
		case AT_SKILL_RUSH:	// 44
		case AT_SKILL_LARGE_BLOWER:	// 260 Killing Blow
		case AT_SKILL_UPPER_BEAST:	// 261 Beast Uppercut
		case AT_SKILL_CHAIN_DRIVE:	// 262 Chain Drive
		case AT_SKILL_DRAGON_ROAR:	// 264 Dragon Roar
		case AT_SKILL_DRAGON_SLASH:	// 265 Dragon Slasher
		case 552:	// Beast Uppercut Strengthener
		case 555:	// Beast Uppercut Mastery
		case 558:	// Chain Drive Strengthener
		case 560:	// Dragon Roar Strengthener
		case 561:	// Dragon Roar Mastery
		case 562:	// Chain Drive Mastery
		case 564:	// Dragon Slasher Strengthener
		case 566:	// Dragon Slasher Mastery
		case 631:	// Rush
		case 651:	// Shadow Step
		case 813:	// Rush
		case 1111:	// Dragon Roar Enhancement Skill
		case 1112:	// Chain Drive Enhancement Skill
			return true;
	}

	return false;
}

// dump 1406A2B50: the skills that move the caster with C1:D4 (RecvPositionSetProc), checked by their base skill: the brand chain
// of a master / enhancement skill (at most 6 steps, deeper keeps the skill itself)
bool CObjUseSkill::IsRushSkill(WORD wSkill)
{
	WORD wBase = wSkill;

	if (wSkill != 0)
	{
		WORD wCheck = wSkill;

		for (int i = 0; i <= 5; i++)
		{
			WORD wBrand = MagicDamageC.GetBrandOfSkill(wCheck);

			if (wBrand == 0)
			{
				wBase = wCheck;
				break;
			}

			wCheck = wBrand;
		}
	}

	switch (wBase)
	{
		case AT_SKILL_SWORD1:	// 19 Falling Slash
		case AT_SKILL_SWORD2:	// 20 Lunge
		case AT_SKILL_SWORD3:	// 21 Uppercut
		case AT_SKILL_SWORD4:	// 22 Cyclone
		case AT_SKILL_SWORD5:	// 23 Slash
		case AT_SKILL_RUSH:	// 44
		case AT_SKILL_LARGE_BLOWER:	// 260 Killing Blow
		case AT_SKILL_UPPER_BEAST:	// 261 Beast Uppercut
		case AT_SKILL_CHAIN_DRIVE:	// 262 Chain Drive
		case AT_SKILL_DRAGON_ROAR:	// 264 Dragon Roar
		case AT_SKILL_DRAGON_SLASH:	// 265 Dragon Slasher
		case 631:	// Rush
		case 651:	// Shadow Step
		case 813:	// Rush
		case 2028:	// Charge Slash
			return true;
	}

	return false;
}

// dump 1406A2D10: may a C1:D4 position be applied now: always in the area 166..194 x 54..67 of the maps 123..127, else only within
// 1 second of the use of a rush skill (UseMagicTime, m_SkillNumber of RunningSkill)
bool CObjUseSkill::CheckRushPosition(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->MapNumber >= 123 && lpObj->MapNumber <= 127 && lpObj->X >= 166 && lpObj->X <= 194 && lpObj->Y >= 54 && lpObj->Y <= 67)
	{
		return true;
	}

	if (GetTickCount() - lpObj->UseMagicTime > 1000)
	{
		return false;
	}

	return this->IsRushSkill(lpObj->m_SkillNumber);
}

// dump 14069FAA0: may the Weakness / Enervation field debuff lpTargetObj (character or monster at most 3 from the field)
bool CObjUseSkill::IsSummonerFieldTarget(LPOBJ lpField, LPOBJ lpTargetObj)
{
	if (gObjCalDistance(lpField, lpTargetObj) > 3)
	{
		return false;
	}

	if (ObjectMaxRange(lpField->m_iSkillSummonOwner) == false)
	{
		return false;
	}

	LPOBJ lpOwner = &gObj[lpField->m_iSkillSummonOwner];
	bool bPvPMap = g_GensSystem.IsMapBattleZone(lpField->MapNumber) != FALSE || lpField->MapNumber == MAP_INDEX_VULCANROOM ||
		CC_MAP_RANGE(lpField->MapNumber) != FALSE || lpField->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL;

	if (lpTargetObj->Type == OBJ_USER)
	{
		if (lpOwner->m_Index == lpTargetObj->m_Index)
		{
			return false;
		}

		if (this->IsFriendlyTarget(lpOwner, lpTargetObj) == true)
		{
			return false;
		}

		if (lpField->MapNumber != MAP_INDEX_VULCANROOM)
		{
			if ((g_GensSystem.IsRegGensInfluence(lpOwner) == true || g_GensSystem.IsRegGensInfluence(lpTargetObj) == true) &&
				lpOwner->m_PlayerData->m_GensInfluence == lpTargetObj->m_PlayerData->m_GensInfluence)
			{
				return false;
			}

			if (lpOwner->PartyNumber >= 0 && lpOwner->PartyNumber == lpTargetObj->PartyNumber)
			{
				return false;
			}
		}

		if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && lpField->MapNumber == MAP_INDEX_CASTLESIEGE &&
			g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE && g_CastleSiege.m_bCastleSiegeFriendlyFire == false &&
			lpOwner->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide)
		{
			return false;
		}

		// dump 14069FB9B..14069FBFD (Arca Battle, same guild) tests lpField->Type == OBJ_USER, never true for the field: not ported

		if (bPvPMap == false && this->m_SkillData.PvPUseInnovationWeaknessOnRegMap == false)
		{
			return false;
		}

		if (g_NewPVP.IsDuel(*lpTargetObj) && g_NewPVP.IsSafeState(*lpTargetObj))
		{
			return false;
		}

		if ((MapC[lpTargetObj->MapNumber].GetAttr(lpTargetObj->X, lpTargetObj->Y) & 1) != 0)
		{
			return false;
		}
	}
	else if (lpTargetObj->Type != OBJ_MONSTER)
	{
		return true;
	}

	if (lpTargetObj->m_Attribute == 100 && bPvPMap == false)
	{
		return true;
	}

	return gObjIsFieldSkillTarget(lpTargetObj) == TRUE && gObjAttackQ(lpTargetObj) == TRUE;	// dump 14069FD24 / 14069FD30
}

// 220 Blind (dump 1405979A0): rate 20 + total energy / 50 (dump 140597A1D) scaled by the attack success rate of the caster (PvM / PvP,
// %); a miss sends a 0 damage. The picked target, a living area-skill target of the viewport within the skill distance, gets Blind
// (buff 73, the rate as reduced attack rate) for energy / 70 - level / 15 + 9 s (monster) or energy / 210 + 3 s (player), unless a
// stronger one is on
void CObjUseSkill::SkillBlind(int aIndex, int aTargetIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iEnergy = g_CharacterStatInfo.GetAddStat(lpObj, 3, 3);
	int iRate = iEnergy / 50 + 20;
	int iSuccessRate = (gObj[aTargetIndex].Type == OBJ_MONSTER) ? iRate * lpObj->m_PlayerData->m_AttackRatePvM / 100 : (int)(iRate * lpObj->m_PlayerData->m_AttackRatePvP / 100.0);

	if (rand() % 100 >= iSuccessRate)
	{
		GSProtocol.GCDamageSend(lpObj->m_Index, aTargetIndex, 0, 0, 0, 0);
		return;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || this->IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (tObjNum != aTargetIndex || gCheckSkillDistance(aIndex, aTargetIndex, lpMagic->m_Skill) == FALSE)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[aTargetIndex];
		int iTime = 0;

		if (lpTargetObj->Type == OBJ_MONSTER)
		{
			iTime = iEnergy / 70 - lpTargetObj->Level / 15 + 9;
		}
		else if (lpTargetObj->Type == OBJ_USER)
		{
			iTime = iEnergy / 210 + 3;
		}

		if (gObjCheckPowerfulEffect(lpTargetObj, BUFFTYPE_BLIND, iRate, 0) == true)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, 220, aTargetIndex, FALSE);	// dump 140597C25: 220 fixed
			return;
		}

		gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BLIND, EFFECTTYPE_REDUCE_ATTACK_RATE, iRate, 0, 0, iTime);
		return;
	}
}

// dump 564565: the S22 skills with an own function (723..739, 2001..2108)
bool CObjUseSkill::RunningSkillClass(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex, BOOL bCombo)
{
	switch (lpMagic->m_Skill)
	{
		case 263: this->SkillDarkSide(aIndex, aTargetIndex, lpMagic); return true;	// dump 140599FC0
		case 1501: this->SkillSwordBlow(aIndex, lpMagic, aTargetIndex, bCombo); return true;	// dump 140593810
		case 2028: this->SkillIllusionAvatarChargeSlash(aIndex, lpMagic, aTargetIndex); return true;	// monster 918 (dump 1405A0090); a player's 2028 ends in RunningSkillInstance
		case 277: this->SkillShiningPeak(aIndex, lpMagic, aTargetIndex); return true;	// dump CObjUseSkill::UseSkill
		case 279: this->SkillBreche(aIndex, lpMagic, aTargetIndex); return true;
		case 282: this->SkillSpiritHook(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 288: this->SkillDeathScythe(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 293: this->SkillBatFlock(aIndex, lpMagic, dir, aTargetIndex); return true;
		case 294: this->SkillPierceAttack(aIndex, lpMagic, aTargetIndex); return true;
		case 295: this->SkillDetection(aIndex, lpMagic); return true;
		case 297: this->SkillDemolish(aIndex, lpMagic); return true;
		case 1503: this->SkillSolidProtection(aIndex, lpMagic); return true;
		case 723: this->SkillFireBlow(aIndex, lpMagic, aTargetIndex, bCombo); return true;
		case 724: case 734: this->SkillMeteorStrike(aIndex, lpMagic, aTargetIndex); return true;
		case 725: this->SkillMeteorStorm(aIndex, lpMagic, aTargetIndex); return true;
		case 726: this->SkillSoulSeeker(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 727: this->SkillFocusShot(aIndex, lpMagic, aTargetIndex); return true;
		case 728: this->SkillAreaCircle6(aIndex, lpMagic, aTargetIndex); return true;
		case 729: case 730: case 738: this->SkillBeast(aIndex, lpMagic, aTargetIndex); return true;
		case 731: this->SkillBlood(aIndex, lpMagic, aTargetIndex, dir, true); return true;
		case 732: this->SkillBlood(aIndex, lpMagic, aTargetIndex, dir, false); return true;
		case 733: this->SkillDarkBlast(aIndex, lpMagic, aTargetIndex); return true;
		case 735: this->SkillDirectionalLine(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 736: this->SkillAreaCone(aIndex, lpMagic, aTargetIndex); return true;
		case 737: this->SkillWindSoul(aIndex, lpMagic, aTargetIndex); return true;
		case 739: this->SkillDarkPhoenixShot(aIndex, lpMagic, aTargetIndex); return true;
		case 283: case 284: case 285: case 292:	// dump CObjUseSkill::UseSkill 14058E3C0: only the projectile, the hits come by the multi-target attack
		case 2001: case 2012: this->SkillProjectileSend(aIndex, lpMagic, x, y, dir); return true;
		case 2002: this->SkillIceBreak(aIndex, lpMagic, aTargetIndex, false); return true;
		case 2003: this->SkillIceBlast(aIndex, lpMagic, x, y, aTargetIndex); return true;
		case 2004: case 2006: this->SkillDeathFire(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 2005: this->SkillIceBreak(aIndex, lpMagic, aTargetIndex, true); return true;
		case 2036: this->SkillOversting(aIndex, lpMagic, aTargetIndex); return true;
		case 2085: this->SkillWildBreath(aIndex, lpMagic, aTargetIndex); return true;
		case 2091: this->SkillAngelHomunculus(aIndex, lpMagic, aTargetIndex, TargetPos); return true;
		case 2092: this->SkillIgnitionBomber(aIndex, lpMagic, aTargetIndex); return true;
		case 2093:	// Alchemy: Countless Weapon (dump 1405A5D00): circle of the skill distance around the caster, 3 hits, 8 targets
			GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillAreaShapeAttackList(aIndex, lpMagic, aTargetIndex, aIndex, MagicDamageC.GetSkillDistance(lpMagic->m_Skill), 6, 0, 3, 0, 8);
			return true;
		case 2095:	// Spirit Blast (dump 1405A3930): circle of 6 around the caster, 2 hits, 8 targets
			GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillAreaShapeAttackList(aIndex, lpMagic, aTargetIndex, aIndex, 6, 6, 0, 2, 0, 8);
			return true;
		case 2101:	// Runic Spear (dump 1405A6290): circle of 7 around the target, 2 hits, 6 targets
			if (ObjectMaxRange(aTargetIndex) == true)
			{
				this->SkillAreaShapeAttackList(aIndex, lpMagic, aTargetIndex, aTargetIndex, 7, 6, 0, 2, 0, 6);
			}
			return true;
		case 2102: this->SkillRunePhrase(aIndex, lpMagic, aTargetIndex); return true;
		case 2105: this->SkillDivineFall(aIndex, lpMagic, x, y, aTargetIndex); return true;
		case 2106: this->SkillHollySweep(aIndex, lpMagic, aTargetIndex); return true;
		case 2107: this->SkillSacredImpact(aIndex, lpMagic, aTargetIndex); return true;
		case 2090: g_ConfusionStone.UseSkill(aIndex, lpMagic); return true;	// Confusion Stone (dump 1405A57B0)
		case 2108: this->SkillLugardProtection(aIndex, lpMagic); return true;	// dump 1405A7140
	}

	return false;
}

// 1503 Solid Protection / 803 Strengthener / 804 Proficiency / 806 Mastery / 1204 Enhancement (dump 1405A2E70), Dark Knight:
// the lua gives AbsorbHP, IncAtkPower, ConvertDamage and the duration; each party member on the map within PartySkillRange
// lends AbsorbHP % of its max life to the caster and gets IncAtkPower attack, the caster takes ConvertDamage % of the damage
// they receive (CObjAttack::Attack)
void CObjUseSkill::SkillSolidProtection(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Class != CLASS_KNIGHT)
	{
		return;
	}

	int iMembers[MAX_USER_IN_PARTY] = { -1, -1, -1, -1, -1 };

	if (lpObj->PartyNumber != -1)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int number = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

			if (number >= 0 && gObj[number].MapNumber == lpObj->MapNumber && gObjCalDistance(lpObj, &gObj[number]) <= this->m_SkillData.PartySkillRange)
			{
				iMembers[i] = number;
			}
		}
	}

	int iBuff;
	const char * szFunction;

	switch (lpMagic->m_Skill)
	{
		case 803: iBuff = BUFFTYPE_SOLID_PROTECTION_STRENGTHENER; szFunction = "SolidProtectionStrengthener"; break;
		case 804: iBuff = BUFFTYPE_SOLID_PROTECTION_PROFICIENCY; szFunction = "SolidProtectionProficiency"; break;
		case 806: iBuff = BUFFTYPE_SOLID_PROTECTION_MASTERY_332; szFunction = "SolidProtectionMastery"; break;
		case 1204: iBuff = BUFFTYPE_SOLID_PROTECTION_ENHANCEMENT; szFunction = "SolidProtectionEnhancementSkill"; break;
		case 1503: iBuff = BUFFTYPE_SOLID_PROTECTION; szFunction = "SolidProtection"; break;
		default: return;
	}

	double dAbsorbLife = 0.0;
	double dAttack = 0.0;
	double dConvert = 0.0;
	int iTime = 180;

	g_LuaSkill.Call(lpObj->Class, szFunction, "u>dddi", lpObj, &dAbsorbLife, &dAttack, &dConvert, &iTime);
	gObjRemoveBuffEffect(lpObj, iBuff);
	iTime = 180;	// dump 1405A2E70: the buffs of the members and of the caster last 180 s, the script time is not used

	if (lpObj->m_PlayerData->m_wSetSolidProtectionLife > 0)
	{
		dAbsorbLife += lpObj->m_PlayerData->m_wSetSolidProtectionLife;
	}

	if (lpObj->m_PlayerData->m_wSetSolidProtectionAttack > 0)
	{
		dAttack += lpObj->m_PlayerData->m_wSetSolidProtectionAttack;
	}

	double dMemberDefense = 0.0;
	double dBlock = 0.0;
	double dCasterLife = 0.0;
	double dDefense = 0.0;
	CMagicInf * lpOwn = lpMagic;

	switch (lpMagic->m_Skill)
	{
		case 803:
			dAbsorbLife += g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(803), lpOwn->m_Level);
			break;
		case 804:
			dAbsorbLife += g_SkillTree4th.GetBrandSkillValue(lpObj, 804, 1);
			dConvert += g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(804), lpOwn->m_Level);
			break;
		case 806:
			dAbsorbLife += g_SkillTree4th.GetBrandSkillValue(lpObj, 806, 2);
			dConvert += g_SkillTree4th.GetBrandSkillValue(lpObj, 806, 1);
			dAttack += g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(806), lpOwn->m_Level);
			break;
		case 1204:
			dAbsorbLife += g_SkillTree4th.GetBrandSkillValue(lpObj, 1204, 3);
			dConvert += g_SkillTree4th.GetBrandSkillValue(lpObj, 1204, 2);
			dAttack += g_SkillTree4th.GetBrandSkillValue(lpObj, 1204, 1);
			dAbsorbLife += g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1204, 1207);
			dConvert += g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1204, 1208);
			dAttack += g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1204, 1206);
			dMemberDefense = g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1204, 1209);
			dBlock = g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1204, 1210);
			dCasterLife = g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1204, 1205);
			dDefense = g_SkillTree4th.GetSkillEnhanceValue(lpObj, 1204, 1204);
			break;
	}

	double dLentLife = 0.0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (iMembers[i] == -1 || iMembers[i] == aIndex)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMembers[i]];
		int iLife = (int)(dAbsorbLife * lpMember->MaxLife / 100.0);

		gObjRemoveBuffEffect(lpMember, iBuff);
		lpMember->m_iSolidProtector = aIndex;
		lpMember->m_iSolidProtectionLife = iLife;
		lpMember->m_iSolidProtectionShieldDefense = 0;
		lpMember->m_iSolidProtectionDefense = 0;
		dLentLife += iLife;
		gObjAddBuffEffect(lpMember, iBuff, EFFECTTYPE_POWER_UP, (int)dAttack, EFFECTTYPE_IMPROVE_DEFENSE, (int)dMemberDefense, iTime);
		gObjCalCharacter.CalcCharacter(lpMember->m_Index);
	}

	lpObj->m_iSolidProtectionShieldDefense = (int)dBlock;
	lpObj->m_iSolidProtectionDefense = (int)dDefense;
	lpObj->m_iSolidProtectionLife = 0;
	gObjAddBuffEffect(lpObj, iBuff, EFFECTTYPE_HP, (int)(dLentLife + dCasterLife), EFFECTTYPE_SOLID_PROTECTION_CONVERT, (int)dConvert, iTime);
	gObjCalCharacter.CalcCharacter(aIndex);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);
}

// CObjAttack::Attack (dump 140561A80): the share of the damage a target under Solid Protection passes to its protector
bool CObjUseSkill::IsSolidProtected(LPOBJ lpObj)
{
	return gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION_STRENGTHENER) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION_PROFICIENCY) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION_MASTERY_332) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION_ENHANCEMENT) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION_MASTERY_331) == TRUE;
}

// dump 1405A12F0: every hit of a MonsterList EliteMonster (called from CObjAttack::Attack) shows skill 291 and, with
// SkillSettings.ini [EliteMonster] DebuffSuccessRate (n/10000), puts two 10 s debuffs on the target by the monster element:
// fire bleeding (309) + damage reduction (311), water poison (310) + 311, earth 309 + attack speed reduction (312),
// wind 310 + defense reduction (313), darkness 309 + 313. The elite options of a guardian mount lower each value
// (bleeding / poison resistance, attack / attack speed / defense reduction resistance); a debuff that drops to 0 is not given
void CObjUseSkill::SkillEliteMonster(int aIndex, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][SkillEliteMonster][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, 291, aTargetIndex, 1);

	static const int s_Debuff[5][2] =
	{
		{ BUFFTYPE_ELITE_MONSTER_BLEEDING, BUFFTYPE_ELITE_MONSTER_DAMAGE_DECREASE },
		{ BUFFTYPE_ELITE_MONSTERS_POISON, BUFFTYPE_ELITE_MONSTER_DAMAGE_DECREASE },
		{ BUFFTYPE_ELITE_MONSTER_BLEEDING, BUFFTYPE_ELITE_MONSTER_ATTACK_SPEED_DECREASE },
		{ BUFFTYPE_ELITE_MONSTERS_POISON, BUFFTYPE_ELITE_MONSTER_DEFENSE_DECREASE },
		{ BUFFTYPE_ELITE_MONSTER_BLEEDING, BUFFTYPE_ELITE_MONSTER_DEFENSE_DECREASE },
	};

	static const int s_Resistance[5][2] =
	{
		{ GUARDIAN_ELITE_BLEEDING_RESISTANCE, GUARDIAN_ELITE_ATTACK_REDUCTION_RESISTANCE },
		{ GUARDIAN_ELITE_POISON_RESISTANCE, GUARDIAN_ELITE_ATTACK_REDUCTION_RESISTANCE },
		{ GUARDIAN_ELITE_BLEEDING_RESISTANCE, GUARDIAN_ELITE_ATTACK_SPEED_REDUCTION_RESISTANCE },
		{ GUARDIAN_ELITE_POISON_RESISTANCE, GUARDIAN_ELITE_DEFENSE_REDUCTION_RESISTANCE },
		{ GUARDIAN_ELITE_BLEEDING_RESISTANCE, GUARDIAN_ELITE_DEFENSE_REDUCTION_RESISTANCE },
	};

	int iElement = lpObj->m_iPentagramMainAttribute;

	if (iElement < EL_FIRE || iElement > EL_DARKNESS)
	{
		return;
	}

	int iRow = iElement - EL_FIRE;
	int iDotValue = this->m_SkillData.EliteMonsterDebuff[iRow][0] - g_ItemOptionTypeMng.GetGuardianOptionValue(lpTargetObj, GUARDIAN_VALUE_ELITE, s_Resistance[iRow][0]);
	int iReduceValue = this->m_SkillData.EliteMonsterDebuff[iRow][1] - g_ItemOptionTypeMng.GetGuardianOptionValue(lpTargetObj, GUARDIAN_VALUE_ELITE, s_Resistance[iRow][1]);

	if (rand() % 10000 + 1 > this->m_SkillData.EliteMonsterDebuffSuccessRate)
	{
		return;
	}

	if (iDotValue > 0)
	{
		lpTargetObj->lpAttackObj = lpObj;
		gObjAddBuffEffect(lpTargetObj, s_Debuff[iRow][0], EFFECTTYPE_GIVE_DMG_TICK, iDotValue, 0, 0, 10);
	}

	if (iReduceValue > 0)
	{
		BYTE btEffect = (s_Debuff[iRow][1] == BUFFTYPE_ELITE_MONSTER_ATTACK_SPEED_DECREASE) ? EFFECTTYPE_REDUCE_ATTACK_SPEED : 0;
		gObjAddBuffEffect(lpTargetObj, s_Debuff[iRow][1], btEffect, iReduceValue, 0, 0, 10);
	}
}
