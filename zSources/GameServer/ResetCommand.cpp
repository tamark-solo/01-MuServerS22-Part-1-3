//////////////////////////////////////////////////////////////////////
// ResetCommand.cpp
#include "stdafx.h"
#include "ResetCommand.h"
#include "IniReader.h"
#include "user.h"
#include "TLog.h"
#include "winutil.h"
#include "GameMain.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "configread.h"
#include "GMMng.h"
#include "Gate.h"
#include "PartyClass.h"
#include "BuffEffectSlot.h"
#include "GensSystem.h"
#include "VipSys.h"
#include "CustomRankSystem.h"
#include "ObjCalCharacter.h"
#include "MasterLevelSkillTreeSystem.h"
#include "SkillTree4th.h"
#include "BuffOverride.h"

CResetCommand g_ResetCommand;

CResetCommand::CResetCommand()
{
	memset(&this->m_Config, 0, sizeof(this->m_Config));
}

CResetCommand::~CResetCommand()
{
}

// Common.ini keys, sections and defaults as the emulated ReadConfig_5 reads them; the keys the dump reads as text (bools) are false
// when missing
void CResetCommand::LoadConfig(CIniReader & ReadCommon)
{
	RESET_COMMAND_CONFIG & Cfg = this->m_Config;

	Cfg.bEnable = ReadCommon.ReadInt("ResetCMD", "Enable", 0) != 0;
	Cfg.i64Cost = ReadCommon.ReadInt("ResetCMD", "Cost", 4000000);
	Cfg.bMultiplyCostPerResets = ReadCommon.ReadInt("ResetCMD", "MultiplyCostPerResets", 0) != 0;
	Cfg.iMaxCost = ReadCommon.ReadInt("ResetCMD", "MaxCost", 200000000);
	Cfg.wMinLevel = ReadCommon.ReadInt("ResetCMD", "MinLevel", 400);
	Cfg.iMaxReset = ReadCommon.ReadInt("ResetCMD", "MaxReset", 100);
	Cfg.bResetMasterLevel = ReadCommon.ReadInt("ResetCMD", "IsResetMasterLevel", 0) != 0;
	Cfg.bResetStats = ReadCommon.ReadInt("ResetCMD", "IsResetStats", 0) != 0;
	Cfg.iPointPerReset = ReadCommon.ReadInt("ResetCMD", "PointPerReset", 200);
	Cfg.iSaveOldStatPoint = ReadCommon.ReadInt("ResetCMD", "SaveOldStatPoint", 0);
	Cfg.bRemoveEquipment = ReadCommon.ReadInt("ResetCMD", "RemoveEquipment", 0) != 0;
	Cfg.bMoveToCharSelectWindow = ReadCommon.ReadInt("ResetCMD", "MoveToCharSelectWindow", 0) != 0;
	Cfg.iBlockLevelUpPointAfterResetCount = ReadCommon.ReadInt("ResetCMD", "BlockLevelUpPointAfterResetCount", -1);
	Cfg.iBlockMLPointAfterResetCount = ReadCommon.ReadInt("ResetCMD", "BlockMLPointAfterResetCount", -1);
	Cfg.bClearBuffs = ReadCommon.ReadInt("ResetCMD", "ClearBuffs", 1) != 0;
	Cfg.bDisableMuHelper = ReadCommon.ReadInt("ResetCMD", "DisableMuHelper", 1) != 0;
	Cfg.bRemoveFromParty = ReadCommon.ReadInt("ResetCMD", "RemoveFromParty", 1) != 0;
	Cfg.bStayOnPosition = ReadCommon.ReadInt("ResetCMD", "StayOnPosition", 0) != 0;
	Cfg.iMaxGrandReset = ReadCommon.ReadInt("ResetCMD", "MaxGrandReset", 0);
	Cfg.iGrandResetCost = ReadCommon.ReadInt("ResetCMD", "GrandResetCost", 0);
	Cfg.iGrandResetPoints = ReadCommon.ReadInt("ResetCMD", "GrandResetPoints", 0);
	Cfg.iMinResetsForGrandReset = ReadCommon.ReadInt("ResetCMD", "MinResetsForGrandReset", 0);
	Cfg.iGrandResetRequireItemCat = ReadCommon.ReadInt("ResetCMD", "GrandResetRequireItemCat", 0);
	Cfg.iGrandResetRequireItemType = ReadCommon.ReadInt("ResetCMD", "GrandResetRequireItemType", 0);
	Cfg.iGrandResetRequireItemLevel = ReadCommon.ReadInt("ResetCMD", "GrandResetRequireItemLevel", 0);
	Cfg.iGrandResetRequireItemCnt = ReadCommon.ReadInt("ResetCMD", "GrandResetRequireItemCnt", 0);
	Cfg.iGrandResetRewardCoinType = ReadCommon.ReadInt("ResetCMD", "GrandResetRewardCoinType", 0);
	Cfg.iGrandResetRewardCoinValue = ReadCommon.ReadInt("ResetCMD", "GrandResetRewardCoinValue", 0);
	Cfg.iGrandResetRewardRuud = ReadCommon.ReadInt("ResetCMD", "GrandResetRewardRuud", 0);
	Cfg.iMaxResetPoints = ReadCommon.ReadInt("ResetCMD", "MaxResetPoints", 0);
	Cfg.bShowLackingLevels = ReadCommon.ReadInt("ResetCMD", "ShowLackingLevels", 0) != 0;
	Cfg.bAddExtraStats = ReadCommon.ReadInt("ResetCMD", "AddExtraStats", 0) != 0;
	Cfg.wExtraStats = ReadCommon.ReadInt("ResetCMD", "ExtraStats", 0);

	Cfg.bAutoResetEnable = ReadCommon.ReadInt("AutoReset", "Enable", 0) != 0;
	Cfg.sAutoResetMinVipLevel = ReadCommon.ReadInt("AutoReset", "MinVipLevel", -1);
	Cfg.iAutoResetMaxResets = ReadCommon.ReadInt("AutoReset", "MaxResets", -1);
	Cfg.iAutoResetMaxGrandResets = ReadCommon.ReadInt("AutoReset", "MaxGrandResets", -1);
	Cfg.iAutoResetMaxTimeHour = ReadCommon.ReadInt("AutoReset", "MaxTimeHour", -1);

	Cfg.bResetMasterPoints = ReadCommon.ReadInt("ResetCMD", "IsResetMasterPoints", 0) != 0;
	Cfg.bKeepCommand = ReadCommon.ReadInt("ResetCMD", "KeepCommand", 0) != 0;
	Cfg.bKeepStatsIfGR = ReadCommon.ReadInt("ResetCMD", "KeepStatsIfGR", 0) != 0;
	Cfg.bRewardGP = ReadCommon.ReadInt("ResetCMD", "RewardGP", 0) != 0;
	Cfg.iRewardGPAmount = ReadCommon.ReadInt("ResetCMD", "RewardGPAmount", 0);
	Cfg.bRewardWC = ReadCommon.ReadInt("ResetCMD", "RewardWC", 0) != 0;
	Cfg.iRewardWCAmount = ReadCommon.ReadInt("ResetCMD", "RewardWCAmount", 0);
	Cfg.bRewardRuud = ReadCommon.ReadInt("ResetCMD", "RewardRuud", 0) != 0;
	Cfg.iRewardRuudAmount = ReadCommon.ReadInt("ResetCMD", "RewardRuudAmount", 0);
	Cfg.wMinLevelSilver = ReadCommon.ReadInt("ResetCMD", "MinLevelSilver", 0);
	Cfg.iRewardGPAmountSilver = ReadCommon.ReadInt("ResetCMD", "RewardGPAmountSilver", 0);
	Cfg.iRewardRuudAmountSilver = ReadCommon.ReadInt("ResetCMD", "RewardRuudAmountSilver", 0);

	Cfg.bNexusGRRewards = ReadCommon.ReadInt("ResetCMD", "NexusGRRewards", 0) != 0;
	Cfg.iNexusLimit[NEXUS_REWARD_ALLSTATS] = ReadCommon.ReadInt("ResetCMD", "NexusGRAllStatsLimit", 0);
	Cfg.iNexusLimit[NEXUS_REWARD_STRENGTH] = ReadCommon.ReadInt("ResetCMD", "NexusGRStrengthLimit", 0);
	Cfg.iNexusLimit[NEXUS_REWARD_DEXTERITY] = ReadCommon.ReadInt("ResetCMD", "NexusGRDexterityLimit", 0);
	Cfg.iNexusLimit[NEXUS_REWARD_VITALITY] = ReadCommon.ReadInt("ResetCMD", "NexusGRVitalityLimit", 0);
	Cfg.iNexusLimit[NEXUS_REWARD_ENERGY] = ReadCommon.ReadInt("ResetCMD", "NexusGREnergyLimit", 0);
	Cfg.iNexusLimit[NEXUS_REWARD_BONUSCOIN] = ReadCommon.ReadInt("ResetCMD", "NexusBonusCoinLimit", 0);
	Cfg.iNexusChance[NEXUS_REWARD_ALLSTATS] = ReadCommon.ReadInt("ResetCMD", "NexuGRAllStatsChance", 0);
	Cfg.iNexusChance[NEXUS_REWARD_STRENGTH] = ReadCommon.ReadInt("ResetCMD", "NexusGRStrengthChance", 0);
	Cfg.iNexusChance[NEXUS_REWARD_DEXTERITY] = ReadCommon.ReadInt("ResetCMD", "NexusGRDexterityChance", 0);
	Cfg.iNexusChance[NEXUS_REWARD_VITALITY] = ReadCommon.ReadInt("ResetCMD", "NexusGRVitalityChance", 0);
	Cfg.iNexusChance[NEXUS_REWARD_ENERGY] = ReadCommon.ReadInt("ResetCMD", "NexusGREnergyChance", 0);
	Cfg.iNexusChance[NEXUS_REWARD_BONUSCOIN] = ReadCommon.ReadInt("ResetCMD", "NexusCoinChance", 0);
	Cfg.iNexusChance[NEXUS_REWARD_NOTHING] = ReadCommon.ReadInt("ResetCMD", "NexusNothingChance", 0);
	Cfg.iNexusReward[NEXUS_REWARD_ALLSTATS] = ReadCommon.ReadInt("ResetCMD", "NexusGRAllStatsReward", 0);
	Cfg.iNexusReward[NEXUS_REWARD_STRENGTH] = ReadCommon.ReadInt("ResetCMD", "NexusGRStrengthReward", 0);
	Cfg.iNexusReward[NEXUS_REWARD_DEXTERITY] = ReadCommon.ReadInt("ResetCMD", "NexusGRDexterityReward", 0);
	Cfg.iNexusReward[NEXUS_REWARD_VITALITY] = ReadCommon.ReadInt("ResetCMD", "NexusGRVitalityReward", 0);
	Cfg.iNexusReward[NEXUS_REWARD_ENERGY] = ReadCommon.ReadInt("ResetCMD", "NexusGREnergyReward", 0);
	Cfg.iNexusReward[NEXUS_REWARD_BONUSCOIN] = ReadCommon.ReadInt("ResetCMD", "NexusBonusCoinReward", 0);

	Cfg.bCustomReset = ReadCommon.ReadInt("Custom", "Isxxcaozxx", 0) != 0;
}

// ManagementProc 412 without ResetSystem.xml: [Custom] Isxxcaozxx or NexusGRRewards pick DoResetCustom
void CResetCommand::ResetCommand(int aIndex)
{
	if (this->m_Config.bCustomReset == true || this->m_Config.bNexusGRRewards == true)
	{
		this->DoResetCustom(aIndex);
	}

	else
	{
		this->DoReset(aIndex);
	}
}

// ManagementProc 532 (GrandResetCMD)
void CResetCommand::GrandResetCommand(int aIndex)
{
	if (this->m_Config.bNexusGRRewards == true)
	{
		this->DoGrandResetNexus(aIndex);
	}

	else if (this->m_Config.iMaxGrandReset > 0)
	{
		this->DoGrandReset(aIndex);
	}
}

// dump gObjLevelUp / 1406687C0: without ResetSystem.xml, with Isxxcaozxx or NexusGRRewards, while /reset auto is on
void CResetCommand::AutoReset(int aIndex)
{
	if ((this->m_Config.bCustomReset == true || this->m_Config.bNexusGRRewards == true) && gObj[aIndex].m_PlayerData->m_bAutoReset == true)
	{
		this->DoAutoReset(aIndex);
	}
}

// Lang 42 inside 60 seconds of self defense
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
bool CResetCommand::CheckSelfDefense(LPOBJ lpObj)
{
	if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 42), lpObj->m_Index, 1);
		return false;
	}

	return true;
}

// Lang 510: the maps of the dump list (Devil Square 9 / 32, Blood Castle 11..17, Chaos Castle 18..23 / 53, Kalima 24..29 / 36,
// Castle Siege 30 / 31, Crywolf 34, Kanturu boss 39, Illusion Temple 45..49, 82..90, Arca War 92 / 96 / 97, 98 / 99, 139), the
// instance maps (dump 1404DB140), the Gens battle zones and the instance server
bool CResetCommand::IsResetBlockedMap(LPOBJ lpObj)
{
	int iMap = lpObj->MapNumber;

	if (iMap == 9 || (iMap >= 11 && iMap <= 23) || (iMap >= 24 && iMap <= 32) || iMap == 34 || iMap == 36 || iMap == 39 ||
		(iMap >= 45 && iMap <= 49) || iMap == 53 || (iMap >= 82 && iMap <= 90) || iMap == 92 || (iMap >= 96 && iMap <= 99) || iMap == 139 ||
		IsImperialGuardianMap(iMap) == TRUE || g_GensSystem.IsMapBattleZone(iMap) ||
		g_ConfigRead.server.GetServerType() == SERVER_INSTANCE)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,510));
		return true;
	}

	return false;
}

// RemoveEquipment: nothing equipped (Lang 461)
bool CResetCommand::CheckEquipment(LPOBJ lpObj)
{
	if (this->m_Config.bRemoveEquipment == false)
	{
		return true;
	}

	for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE)
		{
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,461));
			return false;
		}
	}

	return true;
}

__int64 CResetCommand::GetResetCost(LPOBJ lpObj)
{
	__int64 i64Cost = this->m_Config.i64Cost;

	if (this->m_Config.bMultiplyCostPerResets == true)
	{
		i64Cost = (lpObj->m_PlayerData->m_iResets + 1) * this->m_Config.i64Cost;
	}

	return (i64Cost > this->m_Config.iMaxCost) ? this->m_Config.iMaxCost : i64Cost;
}

// MinLevelSilver for the VIP type 1
int CResetCommand::GetMinLevel(LPOBJ lpObj)
{
	if (lpObj->m_PlayerData->VipType == 1 && this->m_Config.wMinLevelSilver != 0)
	{
		return this->m_Config.wMinLevelSilver;
	}

	return this->m_Config.wMinLevel;
}

// party, Lemuria marvel, Dark Lord summon, MU Helper and buffs before the reset
void CResetCommand::LeaveCharacterState(LPOBJ lpObj)
{
	int aIndex = lpObj->m_Index;

	if (lpObj->PartyNumber >= 0 && this->m_Config.bRemoveFromParty == true)
	{
		int iPartyIndex = gParty.GetIndex(lpObj->PartyNumber, aIndex, lpObj->DBNumber);

		if (iPartyIndex >= 0)
		{
			PMSG_PARTYDELUSER pMsg;
			pMsg.Number = iPartyIndex;
			memcpy(pMsg.szTargetName, lpObj->Name, MAX_ACCOUNT_LEN + 1);
			GSProtocol.CGPartyDelUser(&pMsg, aIndex, 1, 0);
		}
	}

	if (lpObj->Class == CLASS_LEMURIAMAGE)	// dump 1406A3B60 (gObjLemuriaUnleashMarvelDelete): the summoned marvels go
	{
		for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_MONSTER && gObj[n].Class == 890 && gObj[n].m_iSkillSummonOwner == aIndex)
			{
				gObjDel(n);
			}
		}
	}

	if (lpObj->m_SkillInfo.LordSummonTime != 0)
	{
		lpObj->m_SkillInfo.LordSummonTime = 0;
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,146), aIndex, 1);
	}

	if (lpObj->m_PlayerData->m_MuBotEnable == true && this->m_Config.bDisableMuHelper == true)
	{
		lpObj->m_PlayerData->m_MuBotEnable = false;
		GSProtocol.GCAnsMuBotUse(aIndex, 1, lpObj->m_PlayerData->m_MuBotTotalTime, 0);
	}

	if (this->m_Config.bClearBuffs == true)
	{
		gObjClearBuffEffect(lpObj, CLEAR_TYPE_NON_PCS_ITEM_EFFECT);
	}
}

// base stats of the class (the leadership kept with KeepCommand on DoResetCustom)
void CResetCommand::ResetStatsToBase(LPOBJ lpObj, bool bKeepLeadership)
{
	DEFAULTCLASSTYPE & DefClass = DCInfo.DefClass[lpObj->Class];

	EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
	lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
	lpObj->m_PlayerData->Strength = DefClass.Strength;
	lpObj->m_PlayerData->Dexterity = DefClass.Dexterity;
	lpObj->m_PlayerData->Vitality = DefClass.Vitality;
	lpObj->m_PlayerData->Energy = DefClass.Energy;

	if (bKeepLeadership == false)
	{
		lpObj->Leadership = DefClass.Leadership;
	}

	LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
}

// dump 14047ADC0: the points of the consumable stat items above the free points before the reset come back
void CResetCommand::RefundConsumePoints(LPOBJ lpObj, int iOldPoints)
{
	if (lpObj->m_PlayerData->m_iCJL - iOldPoints > 0)
	{
		lpObj->m_PlayerData->LevelUpPoint += lpObj->m_PlayerData->m_iCJL - iOldPoints;
	}
}

void CResetCommand::CalcMaxLifeMana(LPOBJ lpObj)
{
	DEFAULTCLASSTYPE & DefClass = DCInfo.DefClass[lpObj->Class];

	lpObj->MaxLife = DefClass.Life + ((lpObj->Level + lpObj->m_PlayerData->MasterLevel) - 1) * DefClass.LevelLife +
		((lpObj->m_PlayerData->Vitality - DefClass.Vitality) * DefClass.VitalityToLife);
	lpObj->MaxMana = DefClass.Mana + ((lpObj->Level + lpObj->m_PlayerData->MasterLevel) - 1) * DefClass.LevelMana +
		((lpObj->m_PlayerData->Energy - DefClass.Energy) * DefClass.EnergyToMana);
}

void CResetCommand::ResetMasterLevel(LPOBJ lpObj)
{
	if (this->m_Config.bResetMasterLevel == true)
	{
		lpObj->m_PlayerData->MasterLevel = 0;
		lpObj->m_PlayerData->MasterExperience = 0;
		lpObj->m_PlayerData->MasterNextExp = g_MasterLevelSkillTreeSystem.gObjNextMLExpCal(lpObj);
	}
}

// start gate of the class (DefaultClassType.GateNumber, dump 140405170 / 140404FB0)
bool CResetCommand::GetStartPosition(LPOBJ lpObj, BYTE & btMap, short & sX, short & sY)
{
	BYTE btDir = 0;
	short sLevel = 0;

	return gGateC.GetGate(DCInfo.DefClass[lpObj->Class].GateNumber, sX, sY, btMap, btDir, sLevel) >= 0;
}

// RewardGP / RewardWC / RewardRuud of DoResetCustom and DoAutoReset, the Silver amounts for the VIP type 1 (Lang 794)
void CResetCommand::GiveResetRewards(LPOBJ lpObj, LPSTR szFunction)
{
	bool bSilver = lpObj->m_PlayerData->VipType == 1;

	if (this->m_Config.bRewardGP == true)
	{
		cManager.CoinAdd(lpObj->m_Index, 1, (bSilver == true) ? this->m_Config.iRewardGPAmountSilver : this->m_Config.iRewardGPAmount, szFunction, 794);
	}

	if (this->m_Config.bRewardWC == true)
	{
		cManager.CoinAdd(lpObj->m_Index, 0, this->m_Config.iRewardWCAmount, szFunction, 794);
	}

	if (this->m_Config.bRewardRuud == true)
	{
		int iRuud = (bSilver == true) ? this->m_Config.iRewardRuudAmountSilver : this->m_Config.iRewardRuudAmount;

		lpObj->m_PlayerData->Ruud += iRuud;
		GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, iRuud, true);
	}
}

// dump 14061F560: the resets of the character (character info, legacy resets and ResetSystem.xml)
void GCResetCountSend(int aIndex, int iResets)
{
	PMSG_RESET_COUNT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x0B, sizeof(pMsg));
	pMsg.iResets = iResets;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

#pragma pack (1)
struct PMSG_RESET_STAT_ALL	// C1 FA:91, 19 bytes (dump DoGrandReset, same layout as ManagementProc 552)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	WORD wStrength;	// 5
	WORD wDexterity;	// 7
	WORD wVitality;	// 9
	WORD wEnergy;	// 11
	WORD wLeadership;	// 13
	int iLevelUpPoint;	// 15
};

struct PMSG_RESET_DISCONNECT	// C1 FA:A5, 104 bytes of random data (dump 140615B70): the client drops the connection
{
	PBMSG_HEAD2 h;
	BYTE btData[100];
};
#pragma pack ()

static_assert(sizeof(PMSG_RESET_STAT_ALL) == 19, "PMSG_RESET_STAT_ALL size");
static_assert(sizeof(PMSG_RESET_DISCONNECT) == 104, "PMSG_RESET_DISCONNECT size");

void CResetCommand::GCStatSend(LPOBJ lpObj)
{
	PMSG_RESET_STAT_ALL pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x91, sizeof(pMsg));
	pMsg.btResult = 0;
	pMsg.wStrength = lpObj->m_PlayerData->Strength;
	pMsg.wDexterity = lpObj->m_PlayerData->Dexterity;
	pMsg.wVitality = lpObj->m_PlayerData->Vitality;
	pMsg.wEnergy = lpObj->m_PlayerData->Energy;
	pMsg.wLeadership = lpObj->Leadership;
	pMsg.iLevelUpPoint = lpObj->m_PlayerData->LevelUpPoint;
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CResetCommand::GCAutoResetDisconnect(int aIndex)
{
	PMSG_RESET_DISCONNECT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0xA5, sizeof(pMsg));

	for (int i = 0; i < sizeof(pMsg.btData); i++)
	{
		pMsg.btData[i] = rand() % 255;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 140421990: level 1 for Cost (multiplied by the resets, up to MaxCost); the stats reset gives PointPerReset (or the VIP points)
// per reset plus GrandResetPoints per grand reset up to MaxResetPoints and moves to the character select
bool CResetCommand::DoReset(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	RESET_COMMAND_CONFIG & Cfg = this->m_Config;

	if (Cfg.bEnable == false)
	{
		return false;
	}

	if (lpObj->Level < Cfg.wMinLevel)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,458), Cfg.wMinLevel);
		return false;
	}

	__int64 i64Cost = this->GetResetCost(lpObj);

	if (lpObj->m_PlayerData->Money < i64Cost)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,459), (int)i64Cost);
		return false;
	}

	if (lpObj->m_PlayerData->m_iResets >= Cfg.iMaxReset)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,460));
		return false;
	}

	if (this->CheckSelfDefense(lpObj) == false || this->IsResetBlockedMap(lpObj) == true || this->CheckEquipment(lpObj) == false)
	{
		return false;
	}

	this->LeaveCharacterState(lpObj);

	lpObj->Level = 1;
	lpObj->m_PlayerData->Experience = 0;
	lpObj->m_PlayerData->NextExp = 0;
	this->ResetMasterLevel(lpObj);

	bool bCloseSet = false;

	if (Cfg.bResetStats == true)
	{
		if (Cfg.iSaveOldStatPoint == 0)
		{
			lpObj->m_PlayerData->LevelUpPoint = 0;
		}

		int iOldPoints = lpObj->m_PlayerData->LevelUpPoint;

		this->ResetStatsToBase(lpObj, false);

		if (g_VipSystem.IsVipUser(lpObj) == true)	// dump 140421EE6 / 1404228CA: IsVipUser
		{
			lpObj->m_PlayerData->LevelUpPoint += g_VipSystem.GetPointPerReset(lpObj) * (lpObj->m_PlayerData->m_iResets + 1);
		}

		else
		{
			lpObj->m_PlayerData->LevelUpPoint += Cfg.iPointPerReset * (lpObj->m_PlayerData->m_iResets + 1);
		}

		lpObj->m_PlayerData->LevelUpPoint += Cfg.iGrandResetPoints * lpObj->m_PlayerData->m_iGrandResets;

		if (Cfg.iMaxResetPoints > 0 && lpObj->m_PlayerData->LevelUpPoint > Cfg.iMaxResetPoints)
		{
			lpObj->m_PlayerData->LevelUpPoint = Cfg.iMaxResetPoints;
		}

		this->RefundConsumePoints(lpObj, iOldPoints);
		bCloseSet = true;
	}

	this->CalcMaxLifeMana(lpObj);
	lpObj->m_PlayerData->m_iResets++;
	g_CustomRankSystem.SetRank(lpObj);	// dump 1402D84D0 with Plugins\CustomRank.xml ranks
	GCResetCountSend(aIndex, lpObj->m_PlayerData->m_iResets);
	gObjNextExpCal(lpObj);

	lpObj->m_PlayerData->Money -= (int)i64Cost;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	gObjCalCharacter.CalcCharacter(aIndex);
	GJSetCharacterInfo(lpObj, aIndex, 0);
	GSProtocol.GCLevelUpMsgSend(aIndex, 1);

	if (Cfg.bResetMasterLevel == true)
	{
		GSProtocol.GCMasterLevelUpMsgSend(aIndex);
	}

	BYTE btMap = 0;
	short sX = 0, sY = 0;

	if (Cfg.bStayOnPosition == false && this->GetStartPosition(lpObj, btMap, sX, sY) == true)
	{
		gObjTeleport(aIndex, btMap, sX, sY);
	}

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,462), lpObj->m_PlayerData->m_iResets);

	if (bCloseSet == true || Cfg.bMoveToCharSelectWindow == true)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,463));
		gObjCloseSet(aIndex, 1);
	}

	g_BuffOverride.ApplyResetBuffs(lpObj);	// dump 140422255: BuffOverride.xml buffs of the reset
	return true;
}

// dump 140422280: DoReset with MinLevelSilver (or the levels still missing with ShowLackingLevels), the skill trees with
// IsResetMasterPoints, AddExtraStats, KeepCommand, KeepStatsIfGR, the GP / WCoin / Ruud rewards and the start position set
// without a teleport
bool CResetCommand::DoResetCustom(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	RESET_COMMAND_CONFIG & Cfg = this->m_Config;

	if (Cfg.bEnable == false)
	{
		return false;
	}

	if (Cfg.bShowLackingLevels == true)
	{
		if (lpObj->Level < Cfg.wMinLevel)
		{
			MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,458), Cfg.wMinLevel - lpObj->Level);
			return false;
		}
	}

	else if (lpObj->Level < this->GetMinLevel(lpObj))
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,458), this->GetMinLevel(lpObj));
		return false;
	}

	__int64 i64Cost = this->GetResetCost(lpObj);

	if (lpObj->m_PlayerData->Money < i64Cost)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,459), (int)i64Cost);
		return false;
	}

	if (lpObj->m_PlayerData->m_iResets >= Cfg.iMaxReset)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,460));
		return false;
	}

	if (this->CheckSelfDefense(lpObj) == false || this->IsResetBlockedMap(lpObj) == true || this->CheckEquipment(lpObj) == false)
	{
		return false;
	}

	this->LeaveCharacterState(lpObj);

	lpObj->Level = 1;
	lpObj->m_PlayerData->Experience = 0;
	lpObj->m_PlayerData->NextExp = 0;

	if (Cfg.bResetMasterLevel == true)
	{
		this->ResetMasterLevel(lpObj);

		if (Cfg.bResetMasterPoints == true)
		{
			g_SkillTree4th.ResetTree(aIndex);	// dump 140088F30
			g_MasterLevelSkillTreeSystem.ResetMasterSkill(aIndex, 0);
		}
	}

	bool bCloseSet = false;

	if (Cfg.bResetStats == true && (lpObj->m_PlayerData->m_iGrandResets <= 0 || Cfg.bKeepStatsIfGR == false))
	{
		if (Cfg.iSaveOldStatPoint == 0)
		{
			lpObj->m_PlayerData->LevelUpPoint = 0;
		}

		int iOldPoints = lpObj->m_PlayerData->LevelUpPoint;

		this->ResetStatsToBase(lpObj, Cfg.bKeepCommand);

		if (Cfg.bAddExtraStats == true)
		{
			lpObj->m_PlayerData->Strength += Cfg.wExtraStats;
			lpObj->m_PlayerData->Dexterity += Cfg.wExtraStats;
			lpObj->m_PlayerData->Vitality += Cfg.wExtraStats;
			lpObj->m_PlayerData->Energy += Cfg.wExtraStats;
		}

		if (g_VipSystem.IsVipUser(lpObj) == true)	// dump 1404228CA: IsVipUser
		{
			lpObj->m_PlayerData->LevelUpPoint += g_VipSystem.GetPointPerReset(lpObj) * (lpObj->m_PlayerData->m_iResets + 1);
		}

		else
		{
			lpObj->m_PlayerData->LevelUpPoint += Cfg.iPointPerReset * (lpObj->m_PlayerData->m_iResets + 1);
		}

		lpObj->m_PlayerData->LevelUpPoint += Cfg.iGrandResetPoints * lpObj->m_PlayerData->m_iGrandResets;

		if (Cfg.iMaxResetPoints > 0 && lpObj->m_PlayerData->LevelUpPoint > Cfg.iMaxResetPoints)
		{
			lpObj->m_PlayerData->LevelUpPoint = Cfg.iMaxResetPoints;
		}

		this->RefundConsumePoints(lpObj, iOldPoints);
		bCloseSet = true;
	}

	this->CalcMaxLifeMana(lpObj);
	lpObj->m_PlayerData->m_iResets++;
	GCResetCountSend(aIndex, lpObj->m_PlayerData->m_iResets);
	gObjNextExpCal(lpObj);

	lpObj->m_PlayerData->Money -= (int)i64Cost;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	gObjCalCharacter.CalcCharacter(aIndex);
	GJSetCharacterInfo(lpObj, aIndex, 0);
	GSProtocol.GCLevelUpMsgSend(aIndex, 1);

	if (Cfg.bResetMasterLevel == true)
	{
		GSProtocol.GCMasterLevelUpMsgSend(aIndex);
	}

	BYTE btMap = 0;
	short sX = 0, sY = 0;

	if (Cfg.bStayOnPosition == false && this->GetStartPosition(lpObj, btMap, sX, sY) == true)
	{
		lpObj->MapNumber = btMap;
		lpObj->X = sX;
		lpObj->Y = sY;
	}

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,462), lpObj->m_PlayerData->m_iResets);
	this->GiveResetRewards(lpObj, "CGMMng::DoResetCustom");

	if (bCloseSet == true || Cfg.bMoveToCharSelectWindow == true)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,463));
		gObjCloseSet(aIndex, 1);
	}

	g_BuffOverride.ApplyResetBuffs(lpObj);	// dump 140422D1B: BuffOverride.xml buffs of the reset
	return true;
}

// dump 140421450 (gObjLevelUp with /reset auto on): level 1 at MinLevel (MinLevelSilver), no stats, master level nor position change;
// [AutoReset] MaxResets / MaxGrandResets drop the client (FA:A5)
bool CResetCommand::DoAutoReset(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	RESET_COMMAND_CONFIG & Cfg = this->m_Config;

	if (Cfg.bEnable == false || Cfg.bAutoResetEnable == false)
	{
		return false;
	}

	if (lpObj->Level < this->GetMinLevel(lpObj))
	{
		return false;
	}

	__int64 i64Cost = this->GetResetCost(lpObj);

	if (lpObj->m_PlayerData->Money < i64Cost || lpObj->m_PlayerData->m_iResets >= Cfg.iMaxReset)
	{
		return false;
	}

	if ((Cfg.iAutoResetMaxResets != -1 && lpObj->m_PlayerData->m_iResets >= Cfg.iAutoResetMaxResets) ||
		(Cfg.iAutoResetMaxGrandResets != -1 && lpObj->m_PlayerData->m_iGrandResets >= Cfg.iAutoResetMaxGrandResets))
	{
		this->GCAutoResetDisconnect(aIndex);
		return false;
	}

	if (this->CheckSelfDefense(lpObj) == false || this->IsResetBlockedMap(lpObj) == true)
	{
		return false;
	}

	if (lpObj->Class == CLASS_LEMURIAMAGE)	// dump 1406A3B60
	{
		for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_MONSTER && gObj[n].Class == 890 && gObj[n].m_iSkillSummonOwner == aIndex)
			{
				gObjDel(n);
			}
		}
	}

	if (lpObj->m_SkillInfo.LordSummonTime != 0)
	{
		lpObj->m_SkillInfo.LordSummonTime = 0;
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,146), aIndex, 1);
	}

	lpObj->Level = 1;
	lpObj->m_PlayerData->Experience = 0;
	lpObj->m_PlayerData->NextExp = 0;
	this->CalcMaxLifeMana(lpObj);
	lpObj->m_PlayerData->m_iResets++;
	GCResetCountSend(aIndex, lpObj->m_PlayerData->m_iResets);
	gObjNextExpCal(lpObj);

	lpObj->m_PlayerData->Money -= (int)i64Cost;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	gObjCalCharacter.CalcCharacter(aIndex);
	GJSetCharacterInfo(lpObj, aIndex, 0);
	GSProtocol.GCLevelUpMsgSend(aIndex, 1);

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,462), lpObj->m_PlayerData->m_iResets);
	this->GiveResetRewards(lpObj, "CGMMng::DoAutoReset");

	g_BuffOverride.ApplyResetBuffs(lpObj);	// dump 14042195F: BuffOverride.xml buffs of the reset
	return true;
}

// dump 140422D40 (GrandResetCMD with MaxGrandReset > 0): MinLevel, GrandResetCost (Lang 747), MaxGrandReset (746),
// MinResetsForGrandReset (745), GrandResetRequireItemCnt items of Cat / Type / Level (822, taken); the resets go back to 0, the stat
// reset gives GrandResetPoints per grand reset, GrandResetRewardCoinType / Value and GrandResetRewardRuud
bool CResetCommand::DoGrandReset(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	RESET_COMMAND_CONFIG & Cfg = this->m_Config;

	if (Cfg.bEnable == false)
	{
		return false;
	}

	if (lpObj->Level < Cfg.wMinLevel)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,458), Cfg.wMinLevel);
		return false;
	}

	if (lpObj->m_PlayerData->Money < Cfg.iGrandResetCost)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,747), Cfg.iGrandResetCost);
		return false;
	}

	if (lpObj->m_PlayerData->m_iGrandResets >= Cfg.iMaxGrandReset)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,746));
		return false;
	}

	if (lpObj->m_PlayerData->m_iResets < Cfg.iMinResetsForGrandReset)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,745), Cfg.iMinResetsForGrandReset);
		return false;
	}

	int iRequireItem = ITEMGET(Cfg.iGrandResetRequireItemCat, Cfg.iGrandResetRequireItemType);

	// dump 1406925F0: the stacks count their durability; 822 shows the count, the name and the level of the item
	if (Cfg.iGrandResetRequireItemCnt > 0 &&
		gObjGetItemCountInIventory(aIndex, Cfg.iGrandResetRequireItemCat, Cfg.iGrandResetRequireItemType, Cfg.iGrandResetRequireItemLevel) < Cfg.iGrandResetRequireItemCnt)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,822), Cfg.iGrandResetRequireItemCnt, ItemAttribute[iRequireItem].Name, Cfg.iGrandResetRequireItemLevel);
		return false;
	}

	if (this->CheckSelfDefense(lpObj) == false || this->IsResetBlockedMap(lpObj) == true || this->CheckEquipment(lpObj) == false)
	{
		return false;
	}

	this->LeaveCharacterState(lpObj);

	lpObj->Level = 1;
	lpObj->m_PlayerData->Experience = 0;
	lpObj->m_PlayerData->NextExp = 0;
	this->ResetMasterLevel(lpObj);

	if (Cfg.bResetStats == true)
	{
		if (Cfg.iSaveOldStatPoint == 0)
		{
			lpObj->m_PlayerData->LevelUpPoint = 0;
		}

		int iOldPoints = lpObj->m_PlayerData->LevelUpPoint;

		this->ResetStatsToBase(lpObj, false);
		lpObj->m_PlayerData->LevelUpPoint += Cfg.iGrandResetPoints * (lpObj->m_PlayerData->m_iGrandResets + 1);
		this->RefundConsumePoints(lpObj, iOldPoints);
		this->GCStatSend(lpObj);
	}

	this->CalcMaxLifeMana(lpObj);
	lpObj->m_PlayerData->m_iResets = 0;
	lpObj->m_PlayerData->m_iGrandResets++;
	GCResetCountSend(aIndex, lpObj->m_PlayerData->m_iResets);
	gObjNextExpCal(lpObj);

	lpObj->m_PlayerData->Money -= Cfg.iGrandResetCost;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	gObjCalCharacter.CalcCharacter(aIndex);
	GJSetCharacterInfo(lpObj, aIndex, 0);
	GSProtocol.GCLevelUpMsgSend(aIndex, 1);

	if (Cfg.iGrandResetRequireItemCnt > 0)
	{
		gObjDeleteItemCountLevelRange(aIndex, iRequireItem, Cfg.iGrandResetRequireItemLevel, Cfg.iGrandResetRequireItemLevel, Cfg.iGrandResetRequireItemCnt);	// dump 140692B40
	}

	if (Cfg.bResetMasterLevel == true)
	{
		GSProtocol.GCMasterLevelUpMsgSend(aIndex);
	}

	if (Cfg.iGrandResetRewardCoinValue > 0)
	{
		cManager.CoinAdd(aIndex, Cfg.iGrandResetRewardCoinType, Cfg.iGrandResetRewardCoinValue, "CGMMng::DoGrandReset", 0);
	}

	if (Cfg.iGrandResetRewardRuud > 0)
	{
		lpObj->m_PlayerData->Ruud += Cfg.iGrandResetRewardRuud;
		GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, Cfg.iGrandResetRewardRuud, true);
	}

	BYTE btMap = 0;
	short sX = 0, sY = 0;

	if (Cfg.bStayOnPosition == false && this->GetStartPosition(lpObj, btMap, sX, sY) == true)
	{
		lpObj->MapNumber = btMap;
		lpObj->X = sX;
		lpObj->Y = sY;
		gObjSetWalkCheckPosition(lpObj, lpObj->X, lpObj->Y, lpObj->MapNumber);	// no walk speed check on the new position (dump 14042359E)
	}

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,462), lpObj->m_PlayerData->m_iResets);

	if (Cfg.bMoveToCharSelectWindow == true)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,463));
		gObjCloseSet(aIndex, 1);
	}

	g_BuffOverride.ApplyResetBuffs(lpObj);	// dump 140423633: BuffOverride.xml buffs of the reset
	return true;
}

// dump 1404236C0 (GrandResetCMD with NexusGRRewards): DoGrandReset without the item and coin rewards (KeepStatsIfGR keeps the stats),
// then a random reward: all stats / strength / dexterity / vitality / energy (NexusGR*Reward, counted in IGC_GrandResetReward), the
// bonus coin (Goblin Point and Ruud) or nothing; a stat at its NexusGR*Limit gives its chance to nothing, which keeps at most 50 and
// passes the rest to the coin
bool CResetCommand::DoGrandResetNexus(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	RESET_COMMAND_CONFIG & Cfg = this->m_Config;

	if (Cfg.bEnable == false)
	{
		return false;
	}

	if (lpObj->Level < Cfg.wMinLevel)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,458), Cfg.wMinLevel);
		return false;
	}

	if (lpObj->m_PlayerData->Money < Cfg.iGrandResetCost)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,747), Cfg.iGrandResetCost);
		return false;
	}

	if (lpObj->m_PlayerData->m_iGrandResets >= Cfg.iMaxGrandReset)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,746));
		return false;
	}

	if (lpObj->m_PlayerData->m_iResets < Cfg.iMinResetsForGrandReset)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,745), Cfg.iMinResetsForGrandReset);
		return false;
	}

	if (this->CheckSelfDefense(lpObj) == false || this->IsResetBlockedMap(lpObj) == true || this->CheckEquipment(lpObj) == false)
	{
		return false;
	}

	this->LeaveCharacterState(lpObj);

	lpObj->Level = 1;
	lpObj->m_PlayerData->Experience = 0;
	lpObj->m_PlayerData->NextExp = 0;
	this->ResetMasterLevel(lpObj);

	if (Cfg.bResetStats == true && Cfg.bKeepStatsIfGR == false)
	{
		if (Cfg.iSaveOldStatPoint == 0)
		{
			lpObj->m_PlayerData->LevelUpPoint = 0;
		}

		int iOldPoints = lpObj->m_PlayerData->LevelUpPoint;

		this->ResetStatsToBase(lpObj, false);
		lpObj->m_PlayerData->LevelUpPoint += Cfg.iGrandResetPoints * (lpObj->m_PlayerData->m_iGrandResets + 1);
		this->RefundConsumePoints(lpObj, iOldPoints);
		this->GCStatSend(lpObj);
	}

	this->CalcMaxLifeMana(lpObj);
	lpObj->m_PlayerData->m_iResets = 0;
	lpObj->m_PlayerData->m_iGrandResets++;
	GCResetCountSend(aIndex, lpObj->m_PlayerData->m_iResets);
	gObjNextExpCal(lpObj);

	lpObj->m_PlayerData->Money -= Cfg.iGrandResetCost;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);

	BYTE btMap = 0;
	short sX = 0, sY = 0;

	if (Cfg.bStayOnPosition == false && this->GetStartPosition(lpObj, btMap, sX, sY) == true)
	{
		lpObj->MapNumber = btMap;
		lpObj->X = sX;
		lpObj->Y = sY;
	}

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,462), lpObj->m_PlayerData->m_iResets);

	// random reward

	int iRandom = rand() % 100;
	int iChance[NEXUS_REWARD_NOTHING + 1];

	memcpy(iChance, Cfg.iNexusChance, sizeof(iChance));

	for (int i = NEXUS_REWARD_ALLSTATS; i <= NEXUS_REWARD_ENERGY; i++)
	{
		if (lpObj->m_PlayerData->m_iGrandResetReward[i] < Cfg.iNexusLimit[i])
		{
			continue;
		}

		if (iChance[NEXUS_REWARD_NOTHING] + iChance[i] > 50)
		{
			iChance[NEXUS_REWARD_BONUSCOIN] += iChance[NEXUS_REWARD_NOTHING] + iChance[i] - 50;
			iChance[NEXUS_REWARD_NOTHING] = 50;
		}

		else
		{
			iChance[NEXUS_REWARD_NOTHING] += iChance[i];
		}

		iChance[i] = 0;
	}

	int iReward = NEXUS_REWARD_NOTHING;
	int iSum = 0;

	for (int i = 0; i <= NEXUS_REWARD_NOTHING; i++)
	{
		iSum += iChance[i];

		if (iRandom < iSum)
		{
			iReward = i;
			break;
		}
	}

	int iValue = (iReward < NEXUS_REWARD_NOTHING) ? Cfg.iNexusReward[iReward] : 0;

	switch (iReward)
	{
		case NEXUS_REWARD_ALLSTATS:
			lpObj->m_PlayerData->Strength += iValue;
			lpObj->m_PlayerData->Dexterity += iValue;
			lpObj->m_PlayerData->Vitality += iValue;
			lpObj->m_PlayerData->Energy += iValue;
			break;
		case NEXUS_REWARD_STRENGTH:		lpObj->m_PlayerData->Strength += iValue;	break;
		case NEXUS_REWARD_DEXTERITY:	lpObj->m_PlayerData->Dexterity += iValue;	break;
		case NEXUS_REWARD_VITALITY:		lpObj->m_PlayerData->Vitality += iValue;	break;
		case NEXUS_REWARD_ENERGY:		lpObj->m_PlayerData->Energy += iValue;	break;
		case NEXUS_REWARD_BONUSCOIN:
			cManager.CoinAdd(aIndex, 1, iValue, "CGMMng::DoGrandResetNexus", 794);
			lpObj->m_PlayerData->Ruud += iValue;
			GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, iValue, true);
			break;
	}

	if (iReward < NEXUS_REWARD_NOTHING)
	{
		lpObj->m_PlayerData->m_iGrandResetReward[iReward] += iValue;
	}

	gObjCalCharacter.CalcCharacter(aIndex);
	GJSetCharacterInfo(lpObj, aIndex, 0);
	GSProtocol.GCLevelUpMsgSend(aIndex, 1);

	if (Cfg.bResetMasterLevel == true)
	{
		GSProtocol.GCMasterLevelUpMsgSend(aIndex);
	}

	if (Cfg.bMoveToCharSelectWindow == true)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,463));
		gObjCloseSet(aIndex, 1);
	}

	g_BuffOverride.ApplyResetBuffs(lpObj);	// dump 1404241CC: BuffOverride.xml buffs of the reset
	return true;
}

// dump 1403CD6F0 (GJSetCharacterInfo): UPDATE IGC_GrandResetReward of the character
void CResetCommand::GDGrandResetRewardSave(int aIndex)
{
	SDHP_GRANDRESET_REWARD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x12, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.iCharacterDbNumber = gObj[aIndex].m_PlayerData->m_iCharacterDbNumber;
	memcpy(pMsg.iReward, gObj[aIndex].m_PlayerData->m_iGrandResetReward, sizeof(pMsg.iReward));

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 1403CD630: the DataServer sends the IGC_GrandResetReward row after the character info (inserted with zeros when missing)
void CResetCommand::DGGrandResetRewardInfo(SDHP_GRANDRESET_REWARD * lpMsg)
{
	if (ObjectMaxRange(lpMsg->aIndex) == false || gObj[lpMsg->aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	memcpy(lpObj->m_PlayerData->m_iGrandResetReward, lpMsg->iReward, sizeof(lpObj->m_PlayerData->m_iGrandResetReward));
	g_Log.Add("[%s][%s] Receive Grand Reset Reward Info!", lpObj->AccountID, lpObj->Name);
}
