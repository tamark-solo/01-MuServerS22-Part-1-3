//////////////////////////////////////////////////////////////////////
// ObjCalCharacter.cpp
#include "stdafx.h"
#include "CustomBuffSystem.h"
#include "ExtendedOptionSystem.h"
#include "PentagramMixSystem.h"
#include "WingCoreSystem.h"
#include "HarmonyOptionRenewal.h"
#include "WingGradedOption.h"
#include "EGSetBonus.h"
#include "EarringAttribute.h"
#include "SkillTree4th.h"
#include "ObjUseSkill.h"
#include "MasteryItem.h"
#include "GrowthArmor.h"
#include "LegendaryItem.h"
#include "FormulaData.h"
#include "ObjCalCharacter.h"
#include "Gamemain.h"
#include "DarkSpirit.h"
#include "SetItemOption.h"
#include "TLog.h"
#include "ItemSocketOptionSystem.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "PentagramSystem.h"
#include "ArtifactSystem.h"
#include "configread.h"
#include "MasterLevelSkillTreeSystem.h"
#include "ItemOptionTypeMng.h"
#include "StatSpecialize.h"
#include "AbilityCard.h"
#include "StaticOptionSystem.h"
#include "LuaSkill.h"
#include "CharacterStatInfo.h"
#include "giocp.h"
#include "winutil.h"
#include "VipSys.h"

// GS-N 0.99.60T 0x004A4740
//	GS-N	1.00.18	JPN	0x004C2650	-	Completed
// ADDONS by Dudi (FROM 1.00.90 CS + S5 ITEMS)

CObjCalCharacter gObjCalCharacter;

CObjCalCharacter::CObjCalCharacter() : m_Lua(true)
{

}

CObjCalCharacter::~CObjCalCharacter()
{

}

void CObjCalCharacter::Init()
{
	this->m_Lua.DoFile(g_ConfigRead.GetPath("\\Scripts\\Character\\CalcCharacter.lua"));
}

// S22 dump 14065AFC0 (gObjSetBP): MaxBP (AG) = CalcCharacter.lua CalcAbilityGauge(Class, Strength, Dexterity, Vitality, Energy,
// Leadership, NormalLevel, MasterLevel), the stats are the totals (1406A13C0 type 3). The output starts at 0 (14065B0AC) and is
// stored in any case (14065B0DF), so a failed Lua call leaves MaxBP 0; false then.
bool CObjCalCharacter::CalcAbilityGauge(LPOBJ lpObj, int Strength, int Dexterity, int Vitality, int Energy, int Leadership)
{
	int iAbilityGauge = 0;

	bool bResult = this->m_Lua.Generic_Call("CalcAbilityGauge", "iiiiiiii>i", (int)lpObj->Class, Strength, Dexterity, Vitality, Energy, Leadership,
		(int)lpObj->Level, (int)lpObj->m_PlayerData->MasterLevel, &iAbilityGauge);

	lpObj->MaxBP = iAbilityGauge;
	return bResult;
}

// Local extraction of S22 IGC.GameServer_R_dump.exe sub_14057C120, instructions 14057D02C..14057D12F.
// This is not a separately named native function: rebuild both bases before applying the current options once.
void CObjCalCharacter::CalcLifeAndMana(LPOBJ lpObj, int Vitality, int Energy)
{
	DEFAULTCLASSTYPE* lpClass = &DCInfo.DefClass[lpObj->Class];
	int Level = lpObj->Level + lpObj->m_PlayerData->MasterLevel - 1;

	lpObj->MaxLife = lpClass->Life + Level * lpClass->LevelLife + (Vitality - lpClass->Vitality) * lpClass->VitalityToLife;
	lpObj->MaxMana = lpClass->Mana + Level * lpClass->LevelMana + (Energy - lpClass->Energy) * lpClass->EnergyToMana;

	if (lpObj->m_PlayerData->m_iCustomBuffHPInc > 0)
	{
		lpObj->MaxLife += lpObj->MaxLife * lpObj->m_PlayerData->m_iCustomBuffHPInc / 100.0;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14057C120; restores 14057D02C..14057D12F after the final stat totals.
// Local integration validates the object before its single binding; modifiers must never reuse a previous computed base.
void CObjCalCharacter::CalcCharacter(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->Class >= MAX_TYPE_PLAYER)
	{
		return;
	}
	int Strength = 0;
	int Dexterity = 0;
	int Vitality = 0;
	int Energy = 0;
	int Leadership = 0;
	CItem* lpRight = &lpObj->pInventory[0];
	CItem* lpLeft = &lpObj->pInventory[1];
	CItem* lpHelmet = &lpObj->pInventory[2];
	CItem* lpArmor = &lpObj->pInventory[3];
	CItem* lpPants = &lpObj->pInventory[4];
	CItem* lpGloves = &lpObj->pInventory[5];
	CItem* lpBoots = &lpObj->pInventory[6];
	CItem* lpAmulet = &lpObj->pInventory[9];
	CItem* lpHelper = &lpObj->pInventory[8];
	CItem* lpWing = &lpObj->pInventory[7];
	CItem* lpRightRing = &lpObj->pInventory[10];
	CItem* lpLeftRing = &lpObj->pInventory[11];
	CItem* lpPentagram = &lpObj->pInventory[236];
	lpObj->HaveWeaponInHand = true;

	if (lpRight->IsItem() == FALSE && lpLeft->IsItem() == FALSE)
	{
		lpObj->HaveWeaponInHand = false;
	}
	else if (lpLeft->IsItem() == FALSE && lpRight->m_Type == ITEMGET(4, 15)) // Arrow
	{
		lpObj->HaveWeaponInHand = false;
	}
	else if (lpRight->IsItem() == FALSE)
	{
		int iType = lpLeft->m_Type / MAX_SUBTYPE_ITEMS;

		if (lpLeft->m_Type == ITEMGET(4, 7)) // Bolt
		{
			lpObj->HaveWeaponInHand = false;
		}
		else if (iType == 6)
		{
			lpObj->HaveWeaponInHand = false;
		}
	}

	lpObj->AddLife = 0;
	lpObj->AddMana = 0;
	lpObj->AddBP = 0;
	lpObj->iAddShield = 0;
	lpObj->MonsterDieGetMoney = 0;
	lpObj->MonsterDieGetLife = 0;
	lpObj->MonsterDieGetMana = 0;
	lpObj->AutoHPRecovery = 0;
	lpObj->DamageReflect = 0;
	lpObj->DamageMinus = 0;
	lpObj->m_iDamageDecrease = 0;
	lpObj->m_iDamageCorrection = 0; // dump 14057C120: obj+4980, set again by the growth wings below
	lpObj->SkillLongSpearChange = false;

	int iItemIndex;
	BOOL bIsChangeItem; // lc34

	for (iItemIndex = 0; iItemIndex < MAX_PLAYER_EQUIPMENT; iItemIndex++)
	{
		if (lpObj->pInventory[iItemIndex].IsItem() != FALSE)
		{
			lpObj->pInventory[iItemIndex].m_IsValidItem = true;
		}
	}

	if (lpObj->pInventory[236].IsItem() != FALSE)
	{
		lpObj->pInventory[236].m_IsValidItem = true;
	}

	do
	{
		lpObj->m_PlayerData->SetOpAddMaxAttackDamage = 0;
		lpObj->m_PlayerData->SetOpAddMinAttackDamage = 0;
		lpObj->m_PlayerData->SetOpAddDamage = 0;
		lpObj->m_PlayerData->SetOpIncAGValue = 0;
		lpObj->m_PlayerData->SetOpAddCriticalDamageSuccessRate = 0;
		lpObj->m_PlayerData->SetOpAddCriticalDamage = 0;
		lpObj->m_PlayerData->SetOpAddExDamageSuccessRate = 0;
		lpObj->m_PlayerData->SetOpAddExDamage = 0;
		lpObj->m_PlayerData->SetOpAddSkillAttack = 0;
		lpObj->AddStrength = 0;
		lpObj->AddDexterity = 0;
		lpObj->AddVitality = 0;
		lpObj->AddEnergy = 0;
		lpObj->AddLeadership = 0;
		lpObj->m_PlayerData->SetOpAddAttackDamage = 0;
		lpObj->m_PlayerData->SetOpAddDefence = 0;
		lpObj->m_PlayerData->m_btSetSkillAttackAdd = 0;
		lpObj->m_PlayerData->m_btSetSkillDefenseAdd = 0;
		lpObj->m_PlayerData->m_btSetSkillBlessAdd = 0;
		lpObj->m_PlayerData->m_wSetSolidProtectionAttack = 0;
		lpObj->m_PlayerData->m_wSetSolidProtectionLife = 0;
		lpObj->m_PlayerData->m_wSetHealAdd = 0;
		lpObj->m_PlayerData->m_wSetPartyHealAdd = 0;
		lpObj->m_PlayerData->m_wSetOpAddDefense2 = 0;
		lpObj->m_PlayerData->m_wSetOpAddMagic = 0;
		lpObj->m_PlayerData->m_wSetOpAddMagicCurse = 0;
		lpObj->m_PlayerData->m_btSetOpTripleDamage = 0;
		lpObj->m_PlayerData->m_wSetSolidProtectionDefense = 0;
		lpObj->m_PlayerData->m_wSetExtraCriticalRate = 0;
		lpObj->m_PlayerData->m_wSetExtraExcellentRate = 0;
		lpObj->m_PlayerData->m_wSetExtraDoubleRate = 0;
		lpObj->m_PlayerData->m_wSetExtraAdditionalRate = 0;
		lpObj->m_PlayerData->m_wSetExtraAttack = 0;
		lpObj->m_PlayerData->m_wSetExtraDefense = 0;
		lpObj->m_PlayerData->m_wSet4thSkillDamage = 0; // dump 14057C120
		lpObj->m_PlayerData->m_wSet5thSkillDamage = 0;
		lpObj->m_PlayerData->m_wSetElementalBuffAdd = 0;
		memset(lpObj->m_PlayerData->m_iLegendaryExtraAttack, 0, sizeof(lpObj->m_PlayerData->m_iLegendaryExtraAttack));
		lpObj->m_PlayerData->m_wLegendaryElementalDefense = 0;
		lpObj->m_PlayerData->m_wLegendaryObsidian = 0;
		lpObj->m_PlayerData->SetOpAddMagicPower = 0;
		lpObj->m_PlayerData->SetOpAddDefenceRate = 0;
		lpObj->m_PlayerData->SetOpIgnoreDefense = 0;
		lpObj->m_PlayerData->SetOpDoubleDamage = 0;
		lpObj->m_PlayerData->SetOpTwoHandSwordImproveDamage = 0;
		lpObj->m_PlayerData->SetOpImproveSuccessAttackRate = 0;
		lpObj->m_PlayerData->SetOpReflectionDamage = 0;
		lpObj->m_PlayerData->SetOpImproveSheldDefence = 0;
		lpObj->m_PlayerData->SetOpDecreaseAG = 0;
		lpObj->m_PlayerData->SetOpImproveItemDropRate = 0;
		lpObj->m_PlayerData->m_dAddDamagePercent = 0.0; // dump 14057C70E..14057C736 resets PlayerData+73272 / 73280 / 73264, then 43006
		lpObj->m_PlayerData->m_iElementalDamagePercent = 0;
		lpObj->m_PlayerData->m_iDecreaseDamagePercent = 0;
		lpObj->m_PlayerData->m_wSetOpAddElementalDefense = 0;
		lpObj->m_PlayerData->IsFullSetItem = false;
		lpObj->m_PlayerData->m_WingExcOption.Clear();
		memset(lpObj->m_AddResistance, 0, sizeof(lpObj->m_AddResistance));
		memset(&lpObj->m_PlayerData->m_PentagramOptions, 0, sizeof(lpObj->m_PlayerData->m_PentagramOptions));
		bIsChangeItem = 0;
		g_BuffEffect.SetPrevEffect(lpObj);
		g_WingGradedOption.CalcStatOption(lpObj);	  // dump 1404BD370: stat options of the 4th / 5th wings
		g_AbilityCard.CalcOption(lpObj);			  // dump 140287460: options of the ability cards
		g_StaticOptionSystem.CalcStatOption(lpObj);	  // dump 140340220: ItemOptionSystem_Exc option 33
		g_ExtendedOptionSystem.CalcStatOption(lpObj); // dump 1400A7510: extended option 33

		if (lpObj->m_PlayerData->ISBOT == false) // dump 14057CF6C: Plugins\CustomBuffSystem.xml range
		{
			g_CustomBuffSystem.Apply(lpObj->m_Index);
		}

		g_MasteryItem.CalcBonusOption(lpObj, true);		   // dump 14044C010: all stats bonus option
		g_LegendaryItem.CalcBonusOption(lpObj, true);	   // dump 1400AE0B0: all stats bonus option
		g_HarmonyOptionRenewal.CalcCharacter(lpObj, true); // dump 140343450: stat options of the harmony
		this->CalcSetItemStat(lpObj);
		this->CalcSetItemOption(lpObj);
		g_GrowthArmor.CalcOption(lpObj);	// not in the dump: the values of the 1.21.28.0 client
		g_SocketOptionSystem.SetApplySocketEffect(lpObj, true); // dump 14057C863: stat phase, earth seeds (sub_1404E5860)
		g_MasterLevelSkillTreeSystem.SetItemMLPassiveSkill(lpObj, lpRight->GetDetailItemType());
		g_MasterLevelSkillTreeSystem.SetItemMLPassiveSkill(lpObj, lpLeft->GetDetailItemType());
		g_MasterLevelSkillTreeSystem.SetWingMLPassiveSkill(lpObj, lpWing->m_Type);
		g_SkillTree4th.Calc4thWingSideOption(lpObj, lpWing->m_Type); // dump 1400972A0
		g_MasterLevelSkillTreeSystem.SetPetItemMLPassiveSkill(lpObj, lpHelper->m_Type);

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONK_INCREASE_HEALTH) == TRUE)
		{
			int iOption;
			gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_MONK_INCREASE_HEALTH, &iOption, 0);
			lpObj->AddVitality += iOption;
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONK_INCREASE_HEALTH_STR) == TRUE)
		{
			int iOption;
			gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_MONK_INCREASE_HEALTH_STR, &iOption, 0);
			lpObj->AddVitality += iOption;
		}

		if (lpObj->Class == CLASS_RAGEFIGHTER && lpObj->m_PlayerData->ISBOT == false)
		{
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncEnergyStat_Monk > 0.0)
			{
				lpObj->AddEnergy += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncEnergyStat_Monk;
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncVitalStat_Monk > 0.0)
			{
				lpObj->AddVitality += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncVitalStat_Monk;
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDexStat_Monk > 0.0)
			{
				EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
				lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
				lpObj->AddDexterity += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDexStat_Monk;
				LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncPowerStat_Monk > 0.0)
			{
				lpObj->AddStrength += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncPowerStat_Monk;
			}
		}

		else
		{
			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncEnergyStat > 0.0)
			{
				lpObj->AddEnergy += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncEnergyStat;
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncVitalStat > 0.0)
			{
				lpObj->AddVitality += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncVitalStat;
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDexStat > 0.0)
			{
				EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
				lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
				lpObj->AddDexterity += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDexStat;
				LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			}

			if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncPowerStat > 0.0)
			{
				lpObj->AddStrength += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncPowerStat;
			}
		}

		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncLeadershipStat > 0.0)
		{
			lpObj->AddLeadership += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncLeadershipStat;
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESS) == TRUE)
		{
			int iOption;
			gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_BLESS, &iOption, 0);

			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->AddVitality += iOption;
			lpObj->AddStrength += iOption;
			lpObj->AddDexterity += iOption;
			lpObj->AddEnergy += iOption;

			if (lpObj->Class == CLASS_DARKLORD)
			{
				lpObj->AddLeadership += iOption;
			}

			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CROWN_FORCE) == TRUE) // as the Bless (dump 14057C120)
		{
			int iOption = 0;
			gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_CROWN_FORCE, &iOption, 0);

			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->AddVitality += iOption;
			lpObj->AddStrength += iOption;
			lpObj->AddDexterity += iOption;
			lpObj->AddEnergy += iOption;

			if (lpObj->Class == CLASS_DARKLORD)
			{
				lpObj->AddLeadership += iOption;
			}

			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		}

		for (iItemIndex = 0; iItemIndex < MAX_PLAYER_EQUIPMENT; iItemIndex++)
		{
			if (lpObj->pInventory[iItemIndex].IsItem() != FALSE && lpObj->pInventory[iItemIndex].m_IsValidItem != false)
			{
				if (this->ValidItem(lpObj, &lpObj->pInventory[iItemIndex], iItemIndex) != FALSE)
				{
					lpObj->pInventory[iItemIndex].m_IsValidItem = true;
				}
				else
				{
					lpObj->pInventory[iItemIndex].m_IsValidItem = false;
					g_BuffEffect.ClearPrevEffect(lpObj);
					bIsChangeItem = TRUE;
				}
			}
		}
	} while (bIsChangeItem != FALSE);

	if (lpObj->pInventory[236].IsItem() == TRUE)
	{
		if (this->ValidItem(lpObj, &lpObj->pInventory[236], 236))
		{
			lpObj->pInventory[236].m_IsValidItem = true;
			g_PentagramSystem.CalcPentagramItem(aIndex, &lpObj->pInventory[236]);
		}

		else
		{
			lpObj->pInventory[236].m_IsValidItem = false;
		}
	}

	else
	{
		g_PentagramSystem.ClearPentagramItem(aIndex);
	}

	// dump 14057C8BD: only the stat phase here (r8d = 1); the element phase runs at the end of CalcElemental (dump 14058A6D9),
	// after the m_iPentagram* totals are rebuilt (here they were overwritten by CalcElemental and the options were lost)
	g_ArtifactSystem.CalcArtifact(lpObj, ARTIFACT_CALC_STAT);
	g_EarringAttribute.CalcOption(lpObj, EARRING_CALC_STAT); // dump 1403D3910

	// dump 14057CFCA..14057D027: the totals of 1406A13C0 type 3 (base + master passive, then added + ability card), used by the
	// rest of CalcCharacter and by the combat power formulas
	Strength = g_CharacterStatInfo.GetAddStat(lpObj, 0, 3);
	Dexterity = g_CharacterStatInfo.GetAddStat(lpObj, 1, 3);
	Vitality = g_CharacterStatInfo.GetAddStat(lpObj, 2, 3);
	Energy = g_CharacterStatInfo.GetAddStat(lpObj, 3, 3);
	Leadership = g_CharacterStatInfo.GetAddStat(lpObj, 4, 3);

	this->CalcLifeAndMana(lpObj, Vitality, Energy);

	if (lpObj->Class == CLASS_ELF) // Elf
	{
		if ((lpRight->m_Type >= ITEMGET(4, 8) && lpRight->m_Type < ITEMGET(4, 15)) ||
			(lpLeft->m_Type >= ITEMGET(4, 0) && lpLeft->m_Type < ITEMGET(4, 7)) ||
			lpRight->m_Type == ITEMGET(4, 16) ||
			lpLeft->m_Type == ITEMGET(4, 20) ||
			lpLeft->m_Type == ITEMGET(4, 21) ||
			lpLeft->m_Type == ITEMGET(4, 22) ||
			lpLeft->m_Type == ITEMGET(4, 23) ||
			lpLeft->m_Type == ITEMGET(4, 24) ||
			lpLeft->m_Type == ITEMGET(4, 25) ||
			lpRight->m_Type == ITEMGET(4, 26) ||
			lpLeft->m_Type == ITEMGET(4, 27) ||
			lpRight->m_Type == ITEMGET(4, 18) ||
			lpRight->m_Type == ITEMGET(4, 19) ||
			lpLeft->m_Type == ITEMGET(4, 17))
		{
			if ((lpRight->IsItem() != FALSE && lpRight->m_IsValidItem == false) || (lpLeft->IsItem() != FALSE && lpLeft->m_IsValidItem == false))
			{
				this->m_Lua.Generic_Call("ElfWithoutBowDamageCalc", "iiii>iiii", Strength, Dexterity, Vitality, Energy,
										 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
			}
			else
			{
				this->m_Lua.Generic_Call("ElfWithBowDamageCalc", "iiii>iiii", Strength, Dexterity, Vitality, Energy,
										 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
			}
		}
		else
		{
			this->m_Lua.Generic_Call("ElfWithoutBowDamageCalc", "iiii>iiii", Strength, Dexterity, Vitality, Energy,
									 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
		}
	}

	else if (lpObj->Class == CLASS_KNIGHT) // Dark Knight
	{
		this->m_Lua.Generic_Call("KnightDamageCalc", "iiiii>iiii", Strength, Dexterity, Vitality, Energy, this->IsSpecialBuff(lpObj, false), // IsSpecialBuff: Strong Belief
								 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
	}

	else if (lpObj->Class == CLASS_MAGUMSA) // MAgic Gladiator
	{
		this->m_Lua.Generic_Call("GladiatorDamageCalc", "iiii>iiii", Strength, Dexterity, Vitality, Energy,
								 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
	}

	else if (lpObj->Class == CLASS_DARKLORD) // Dark Lord
	{
		this->m_Lua.Generic_Call("LordDamageCalc", "iiiii>iiii", Strength, Dexterity, Vitality, Energy, Leadership,
								 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
	}

	else if (lpObj->Class == CLASS_SUMMONER) // Summoner
	{
		this->m_Lua.Generic_Call("SummonerDamageCalc", "iiii>iiii", Strength, Dexterity, Vitality, Energy,
								 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
	}

	else if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		this->m_Lua.Generic_Call("RageFighterDamageCalc", "iiii>iiii", Strength, Dexterity, Vitality, Energy,
								 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
	}

	else if (lpObj->Class == CLASS_WIZARD)
	{
		this->m_Lua.Generic_Call("WizardDamageCalc", "iiii>iiii", Strength, Dexterity, Vitality, Energy,
								 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
	}

	else if (lpObj->Class == CLASS_GROWLANCER)
	{
		this->m_Lua.Generic_Call("GrowLancerDamageCalc", "iiii>iiii", Strength, Dexterity, Vitality, Energy,
								 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
	}

	else if (lpObj->Class >= CLASS_RUNEWIZARD && lpObj->Class < MAX_TYPE_PLAYER)
	{
		// S22 classes: CalcCharacter.lua <ClassName>DamageCalc(Strength, Dexterity, Vitality, Energy)
		char szFunction[64];
		sprintf_s(szFunction, "%sDamageCalc", GetCharacterClassName(lpObj->Class, false));

		this->m_Lua.Generic_Call(szFunction, "iiii>iiii", Strength, Dexterity, Vitality, Energy,
								 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight, &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
	}

	if (lpObj->Class == CLASS_ELF)
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMinAttack;
		lpObj->m_AttackDamageMaxRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMaxAttack;
		lpObj->m_AttackDamageMinLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMinAttack;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMaxAttack;
	}

	else if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMinAttack_Monk;
		lpObj->m_AttackDamageMaxRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMaxAttack_Monk;
		lpObj->m_AttackDamageMinLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMinAttack_Monk;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMaxAttack_Monk;
	}

	else if (lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA || lpObj->Class == CLASS_DARKLORD)
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMinAttackDamage;
		lpObj->m_AttackDamageMaxRight += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxAttackDamage;
		lpObj->m_AttackDamageMinLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMinAttackDamage;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxAttackDamage;
	}

	lpObj->pInventory[7].PlusSpecial(&lpObj->m_AttackDamageMinRight, 80);
	lpObj->pInventory[7].PlusSpecial(&lpObj->m_AttackDamageMaxRight, 80);
	lpObj->pInventory[7].PlusSpecial(&lpObj->m_AttackDamageMinLeft, 80);
	lpObj->pInventory[7].PlusSpecial(&lpObj->m_AttackDamageMaxLeft, 80);

	// dump 14057D828..14057D958: the legendary set attack bonus (1406BA5C0 type 0) of both hands goes to the damage of both hands
	for (int i = 0; i < 2; i++)
	{
		int iLegendarySet = lpObj->pInventory[i].GetLegendarySetValue(LEGENDARY_SET_BONUS_ATTACK);

		lpObj->m_AttackDamageMinLeft += iLegendarySet;
		lpObj->m_AttackDamageMaxLeft += iLegendarySet;
		lpObj->m_AttackDamageMinRight += iLegendarySet;
		lpObj->m_AttackDamageMaxRight += iLegendarySet;
	}

	int AddLeadership = 0;

	if (lpObj->pInventory[7].IsItem() != FALSE && lpObj->pInventory[7].m_IsValidItem != false)
	{
		AddLeadership += lpObj->pInventory[7].m_Leadership;
	}

	if (lpRight->m_Type != -1)
	{
		if (lpRight->m_IsValidItem != false)
		{
			if (lpRight->m_Type >= ITEMGET(5, 0) && lpRight->m_Type <= ITEMGET(6, 0))
			{
				lpObj->m_AttackDamageMinRight += lpRight->m_DamageMin / 2;
				lpObj->m_AttackDamageMaxRight += lpRight->m_DamageMax / 2;
			}
			else
			{
				lpObj->m_AttackDamageMinRight += lpRight->m_DamageMin;
				lpObj->m_AttackDamageMaxRight += lpRight->m_DamageMax;
			}
		}

		if (lpObj->pInventory[0].m_SkillChange != FALSE)
		{
			lpObj->SkillLongSpearChange = true;
		}

		lpObj->pInventory[0].PlusSpecial(&lpObj->m_AttackDamageMinRight, 80);
		lpObj->pInventory[0].PlusSpecial(&lpObj->m_AttackDamageMaxRight, 80);
	}

	if (lpLeft->m_Type != -1)
	{
		if (lpLeft->m_IsValidItem != false)
		{
			lpObj->m_AttackDamageMinLeft += lpLeft->m_DamageMin;
			lpObj->m_AttackDamageMaxLeft += lpLeft->m_DamageMax;
		}

		lpObj->pInventory[1].PlusSpecial(&lpObj->m_AttackDamageMinLeft, 80);
		lpObj->pInventory[1].PlusSpecial(&lpObj->m_AttackDamageMaxLeft, 80);
	}

	lpObj->m_CriticalDamage = 0;
	lpObj->m_ExcelentDamage = 0;

	lpObj->pInventory[0].PlusSpecial(&lpObj->m_CriticalDamage, 84);
	lpObj->pInventory[1].PlusSpecial(&lpObj->m_CriticalDamage, 84);
	lpObj->pInventory[2].PlusSpecial(&lpObj->m_CriticalDamage, 84);
	lpObj->pInventory[3].PlusSpecial(&lpObj->m_CriticalDamage, 84);
	lpObj->pInventory[4].PlusSpecial(&lpObj->m_CriticalDamage, 84);
	lpObj->pInventory[5].PlusSpecial(&lpObj->m_CriticalDamage, 84);
	lpObj->pInventory[6].PlusSpecial(&lpObj->m_CriticalDamage, 84);
	lpObj->pInventory[7].PlusSpecial(&lpObj->m_CriticalDamage, 84);

	lpObj->m_CriticalDamage += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_CRITICALDAMAGE);
	lpObj->m_ExcelentDamage += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_EXCELLENTDAMAGE);

	switch (lpObj->Class)
	{
		case CLASS_ELF:
			this->m_Lua.Generic_Call("ElfMagicDamageCalc", "i>ii", Energy,
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			break;
		case CLASS_KNIGHT:
			this->m_Lua.Generic_Call("KnightMagicDamageCalc", "i>ii", Energy,
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			break;
		case CLASS_MAGUMSA:
			this->m_Lua.Generic_Call("GladiatorMagicDamageCalc", "i>ii", Energy,
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			break;
		case CLASS_DARKLORD:
			this->m_Lua.Generic_Call("LordMagicDamageCalc", "i>ii", Energy,
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			break;
		case CLASS_RAGEFIGHTER:
			this->m_Lua.Generic_Call("RageFighterMagicDamageCalc", "i>ii", Energy,
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			break;
		case CLASS_SUMMONER:
			this->m_Lua.Generic_Call("SummonerMagicDamageCalc", "ii>iiii", Energy, this->IsSpecialBuff(lpObj, false), // IsSpecialBuff: Darkness
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax, &lpObj->m_CurseDamageMin, &lpObj->m_CurseDamageMax);
			break;
		case CLASS_WIZARD:
			this->m_Lua.Generic_Call("WizardMagicDamageCalc", "i>ii", Energy,
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			break;
		case CLASS_GROWLANCER:
			this->m_Lua.Generic_Call("GrowLancerMagicDamageCalc", "i>ii", Energy,
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			break;
		case CLASS_GUNCRUSHER:
			this->m_Lua.Generic_Call("GunCrusherMagicDamageCalc", "ii>ii", Energy, this->IsSpecialBuff(lpObj, false), // IsSpecialBuff: Fixed Fire
									 &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			break;
		default:
			if (lpObj->Class >= CLASS_RUNEWIZARD && lpObj->Class < MAX_TYPE_PLAYER)
			{
				// S22 classes: CalcCharacter.lua <ClassName>MagicDamageCalc(Energy)
				char szFunction[64];
				sprintf_s(szFunction, "%sMagicDamageCalc", GetCharacterClassName(lpObj->Class, false));

				this->m_Lua.Generic_Call(szFunction, "i>ii", Energy, &lpObj->m_MagicDamageMin, &lpObj->m_MagicDamageMax);
			}
			break;
	}

	g_StatSpec.CalcStatOption(lpObj); // dump 14058108F: the stat options of the class, applied after gObjNextExpCal

	if (lpObj->Class == CLASS_SUMMONER)
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMinMagicDamage;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxMagicDamage;
	}

	if (lpObj->Class == CLASS_MAGUMSA)
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMinAttackMagicDamage;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxAttackMagicDamage;
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMinMagicDamage;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxMagicDamage;
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMagicDamage;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMagicDamage;
	}

	if (lpObj->Class == CLASS_WIZARD)
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMinMagicDamage;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxMagicDamage;
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMagicDamage;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMagicDamage;
	}

	// dump 14057C120: Fixed Fire Strengthener / Mastery wizardry (set by 828 / 829)
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FIXED_FIRE_STRENGTHENER) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FIXED_FIRE_MASTERY) == TRUE)
	{
		lpObj->m_MagicDamageMin = (int)((float)lpObj->m_MagicDamageMin + lpObj->m_fFixedFireMagicDamage);
		lpObj->m_MagicDamageMax = (int)((float)lpObj->m_MagicDamageMax + lpObj->m_fFixedFireMagicDamage);
	}
	this->CalcChargeBuff(lpObj, 0); // Spiral / Elemental Charge damage (dump 14057C120, after Fixed Fire)

	lpObj->pInventory[7].PlusSpecial(&lpObj->m_MagicDamageMin, 81);
	lpObj->pInventory[7].PlusSpecial(&lpObj->m_MagicDamageMax, 81);
	lpObj->pInventory[7].PlusSpecial(&lpObj->m_CurseDamageMin, 113);
	lpObj->pInventory[7].PlusSpecial(&lpObj->m_CurseDamageMax, 113);

	g_SkillTree4th.CalcSideOption(lpObj, SKILLTREE4TH_CALC_DAMAGE);

	// wings with a core slot: Wing5thDamage formula of the wing level plus the core option 23
	g_WingCoreSystem.CalcWingCore(lpObj);

	if (lpObj->pInventory[7].IsItem() == TRUE && lpObj->pInventory[7].m_IsValidItem == true && g_WingCoreSystem.IsCoreWing(lpObj->pInventory[7].m_Type) == true)
	{
		double dArg = lpObj->pInventory[7].m_Level;
		double dWingDamage = 0.0;

		// dump 14057C120 (ItemKindB 106): WingCore formula 1 of the wing level added to the damage correction (obj+4980, sent in the
		// character stats 14058C770)
		double dCorrection = 0.0;
		g_FormulaData.GetValue(FORMULA_TYPE_WINGCORE, 1, &dArg, 1, dCorrection);
		lpObj->m_iDamageCorrection = (int)(lpObj->m_iDamageCorrection + dCorrection);

		g_FormulaData.GetValue(FORMULA_TYPE_WING5TH_DAMAGE, (lpObj->pInventory[7].m_Type == ITEMGET(12, 185)) ? 1 : 0, &dArg, 1, dWingDamage);

		// the 4th tree side option 1145 is for the ItemKindB 76 wings only (C4thSkillTree::Calc4thWingSideOption, dump 1400972A0)
		int iWingDamage = (int)dWingDamage + g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_WING_DAMAGE);

		lpObj->m_AttackDamageMinRight += iWingDamage;
		lpObj->m_AttackDamageMaxRight += iWingDamage;
		lpObj->m_AttackDamageMinLeft += iWingDamage;
		lpObj->m_AttackDamageMaxLeft += iWingDamage;
		lpObj->m_MagicDamageMin += iWingDamage;
		lpObj->m_MagicDamageMax += iWingDamage;
		lpObj->m_CurseDamageMin += iWingDamage;
		lpObj->m_CurseDamageMax += iWingDamage;
	}

	if (lpRight->m_Type != -1)
	{
		if (lpObj->pInventory[0].m_Type == ITEMGET(0, 31) ||
			lpObj->pInventory[0].m_Type == ITEMGET(0, 21) ||
			lpObj->pInventory[0].m_Type == ITEMGET(0, 23) ||
			lpObj->pInventory[0].m_Type == ITEMGET(0, 25) ||
			lpObj->pInventory[0].m_Type == ITEMGET(0, 28) ||
			lpObj->pInventory[0].m_Type == ITEMGET(0, 30))
		{
			lpObj->pInventory[0].PlusSpecial(&lpObj->m_MagicDamageMin, 80);
			lpObj->pInventory[0].PlusSpecial(&lpObj->m_MagicDamageMax, 80);
		}
		else
		{
			lpObj->pInventory[0].PlusSpecial(&lpObj->m_MagicDamageMin, 81);
			lpObj->pInventory[0].PlusSpecial(&lpObj->m_MagicDamageMax, 81);
		}
	}

	if (lpLeft->m_Type != -1)
	{
		lpLeft->PlusSpecial(&lpObj->m_CurseDamageMin, 113);
		lpLeft->PlusSpecial(&lpObj->m_CurseDamageMax, 113);
	}

	// dump 14057E549..14057E6B2: the legendary set wizardry (type 1) and curse (type 2) bonuses of both hands
	for (int i = 0; i < 2; i++)
	{
		int iLegendaryMagic = lpObj->pInventory[i].GetLegendarySetValue(LEGENDARY_SET_BONUS_MAGIC);
		int iLegendaryCurse = lpObj->pInventory[i].GetLegendarySetValue(LEGENDARY_SET_BONUS_CURSE);

		lpObj->m_MagicDamageMin += iLegendaryMagic;
		lpObj->m_MagicDamageMax += iLegendaryMagic;
		lpObj->m_CurseDamageMin += iLegendaryCurse;
		lpObj->m_CurseDamageMax += iLegendaryCurse;
	}

	lpObj->m_AttackRating = (Strength + Dexterity) / 2;
	lpObj->m_AttackRating += lpObj->pInventory[5].ItemDefense();

	// dump 14057DBB7: plus the attack rate of the weapons in both hands (legendary weapons, CItem+24)
	if (lpObj->pInventory[0].m_IsValidItem == true)
	{
		lpObj->m_AttackRating += lpObj->pInventory[0].m_AttackRate;
	}

	if (lpObj->pInventory[1].m_IsValidItem == true)
	{
		lpObj->m_AttackRating += lpObj->pInventory[1].m_AttackRate;
	}

	this->m_Lua.Generic_Call("CalcAttackSpeed", "ii>ii", lpObj->Class, Dexterity,
							 &lpObj->m_AttackSpeed, &lpObj->m_MagicSpeed);

	bool bRight = false;
	bool bLeft = false;

	if (lpRight->m_Type != ITEMGET(4, 7) && lpRight->m_Type != ITEMGET(4, 15) && lpRight->m_Type >= ITEMGET(0, 0) && lpRight->m_Type < ITEMGET(6, 0))
	{
		if (lpRight->m_IsValidItem != false)
		{
			bRight = true;
		}
	}

	if (lpLeft->m_Type != ITEMGET(4, 7) && lpLeft->m_Type != ITEMGET(4, 15) && lpLeft->m_Type >= ITEMGET(0, 0) && lpLeft->m_Type < ITEMGET(6, 0))
	{
		if (lpLeft->m_IsValidItem != false)
		{
			bLeft = true;
		}
	}

	if (bRight != false && bLeft != false)
	{
		if (lpLeft->m_IsValidItem != false && lpRight->m_IsValidItem != false)
		{
			lpObj->m_AttackSpeed += (lpRight->m_AttackSpeed + lpLeft->m_AttackSpeed) / 2;
			lpObj->m_MagicSpeed += (lpRight->m_AttackSpeed + lpLeft->m_AttackSpeed) / 2;
		}
	}

	else if (bRight != false)
	{
		if (lpRight->m_IsValidItem != false)
		{
			lpObj->m_AttackSpeed += lpRight->m_AttackSpeed;
			lpObj->m_MagicSpeed += lpRight->m_AttackSpeed;
		}
	}

	else if (bLeft != false)
	{
		if (lpLeft->m_IsValidItem != false)
		{
			lpObj->m_AttackSpeed += lpLeft->m_AttackSpeed;
			lpObj->m_MagicSpeed += lpLeft->m_AttackSpeed;
		}
	}

	if (lpGloves->m_Type != -1)
	{
		if (lpGloves->m_IsValidItem != false)
		{
			lpObj->m_AttackSpeed += lpGloves->m_AttackSpeed;
			lpObj->m_MagicSpeed += lpGloves->m_AttackSpeed;
		}
	}

	if (lpHelper->m_Type != -1)
	{
		if (lpHelper->m_IsValidItem != false)
		{
			lpObj->m_AttackSpeed += lpHelper->m_AttackSpeed;
			lpObj->m_MagicSpeed += lpHelper->m_AttackSpeed;
		}
	}

	if (lpAmulet->m_Type != -1)
	{
		if (lpAmulet->m_IsValidItem != false)
		{
			lpObj->m_AttackSpeed += lpAmulet->m_AttackSpeed;
			lpObj->m_MagicSpeed += lpAmulet->m_AttackSpeed;
		}
	}

	// S22 14057E949..14057EAFE: charge speeds feed the attack interval immediately after equipment speed.
	this->CalcChargeBuff(lpObj, 1);

	if (lpObj->Class)
	{
		lpObj->m_DetectSpeedHackTime = (gAttackSpeedTimeLimit - lpObj->m_AttackSpeed * gDecTimePerAttackSpeed);
	}

	else
	{
		lpObj->m_DetectSpeedHackTime = (gAttackSpeedTimeLimit - (2 * lpObj->m_MagicSpeed) * gDecTimePerAttackSpeed);
	}

	if (lpObj->m_DetectSpeedHackTime < gMinimumAttackSpeedTime)
	{
		lpObj->m_DetectSpeedHackTime = gMinimumAttackSpeedTime;
	}

	if (lpWing->IsItem() == TRUE && lpWing->m_IsValidItem == true && lpWing->m_Type == ITEMGET(12, 268)) // additional bonus of s9 wings
	{
		lpObj->m_AttackDamageMinRight += 100 + (lpWing->m_Level * 5);
		lpObj->m_AttackDamageMaxRight += 100 + (lpWing->m_Level * 5);
		lpObj->m_AttackDamageMinLeft += 100 + (lpWing->m_Level * 5);
		lpObj->m_AttackDamageMaxLeft += 100 + (lpWing->m_Level * 5);
		lpObj->m_MagicDamageMin += 100 + (lpWing->m_Level * 5);
		lpObj->m_MagicDamageMax += 100 + (lpWing->m_Level * 5);
		lpObj->m_CurseDamageMin += 100 + (lpWing->m_Level * 5);
		lpObj->m_CurseDamageMax += 100 + (lpWing->m_Level * 5);
	}

	// dump 1405838C5: a valid (12,480) adds 300 to every damage; dump 14058393D: the ItemKindB 76 wings add FormulaData Wing4thDamage
	// of the class (wing level) to every damage
	int iWingAddDamage = 0;

	if (lpWing->IsItem() == TRUE && lpWing->m_IsValidItem == true && lpWing->m_Type == ITEMGET(12, 480))
	{
		iWingAddDamage += 300;
	}

	if (lpWing->IsItem() == TRUE && GetItemKindB(lpWing->m_Type) == ITEM_KIND_B_WING_2_5)
	{
		double dWingLevel = lpWing->m_Level;
		double dWing4thDamage = 0.0;

		g_FormulaData.GetValue(FORMULA_TYPE_WING4TH_DAMAGE, lpObj->Class, &dWingLevel, 1, dWing4thDamage);
		iWingAddDamage += (int)dWing4thDamage;
	}

	if (iWingAddDamage != 0)
	{
		lpObj->m_AttackDamageMinRight += iWingAddDamage;
		lpObj->m_AttackDamageMaxRight += iWingAddDamage;
		lpObj->m_AttackDamageMinLeft += iWingAddDamage;
		lpObj->m_AttackDamageMaxLeft += iWingAddDamage;
		lpObj->m_MagicDamageMin += iWingAddDamage;
		lpObj->m_MagicDamageMax += iWingAddDamage;
		lpObj->m_CurseDamageMin += iWingAddDamage;
		lpObj->m_CurseDamageMax += iWingAddDamage;
	}

	// Wizard Ring effect
	if ((lpObj->pInventory[10].IsItem() == TRUE && lpObj->pInventory[10].m_Type == ITEMGET(13, 20) && lpObj->pInventory[10].m_Level == 0 && lpObj->pInventory[10].m_Durability > 0.0f) || (lpObj->pInventory[11].IsItem() == TRUE && lpObj->pInventory[11].m_Type == ITEMGET(13, 20) && lpObj->pInventory[11].m_Level == 0 && lpObj->pInventory[11].m_Durability > 0.0f))
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * g_ConfigRead.pet.WizardRingAddDamage / 100;
		lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * g_ConfigRead.pet.WizardRingAddDamage / 100;
		lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * g_ConfigRead.pet.WizardRingAddDamage / 100;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * g_ConfigRead.pet.WizardRingAddDamage / 100;
		lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * g_ConfigRead.pet.WizardRingAddMagicDamage / 100;
		lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * g_ConfigRead.pet.WizardRingAddMagicDamage / 100;
		lpObj->m_AttackSpeed += g_ConfigRead.pet.WizardRingAddAttackSpeed;
		lpObj->m_MagicSpeed += g_ConfigRead.pet.WizardRingAddAttackSpeed;
	}

	// S22 Glory Ring (13,20 +3), dump 140583C34: same bonus layout as the Wizard Ring with PetSettings.ini [Ring] GloryRing*
	if ((lpObj->pInventory[10].IsItem() == TRUE && lpObj->pInventory[10].m_Type == ITEMGET(13, 20) && lpObj->pInventory[10].m_Level == 3 && lpObj->pInventory[10].m_Durability > 0.0f) || (lpObj->pInventory[11].IsItem() == TRUE && lpObj->pInventory[11].m_Type == ITEMGET(13, 20) && lpObj->pInventory[11].m_Level == 3 && lpObj->pInventory[11].m_Durability > 0.0f))
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * g_ConfigRead.pet.GloryRingAddDamage / 100;
		lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * g_ConfigRead.pet.GloryRingAddDamage / 100;
		lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * g_ConfigRead.pet.GloryRingAddDamage / 100;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * g_ConfigRead.pet.GloryRingAddDamage / 100;
		lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * g_ConfigRead.pet.GloryRingAddMagicDamage / 100;
		lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * g_ConfigRead.pet.GloryRingAddMagicDamage / 100;
		lpObj->m_AttackSpeed += g_ConfigRead.pet.GloryRingAddAttackSpeed;
		lpObj->m_MagicSpeed += g_ConfigRead.pet.GloryRingAddAttackSpeed;
	}

	if ((lpObj->pInventory[10].IsItem() == TRUE && lpObj->pInventory[10].m_Type == ITEMGET(13, 107) && lpObj->pInventory[10].m_Level == 0 && lpObj->pInventory[10].m_Durability > 0.0f) || (lpObj->pInventory[11].IsItem() == TRUE && lpObj->pInventory[11].m_Type == ITEMGET(13, 107) && lpObj->pInventory[11].m_Level == 0 && lpObj->pInventory[11].m_Durability > 0.0f))
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * g_ConfigRead.pet.LethalRingAddDamage / 100;
		lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * g_ConfigRead.pet.LethalRingAddDamage / 100;
		lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * g_ConfigRead.pet.LethalRingAddDamage / 100;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * g_ConfigRead.pet.LethalRingAddDamage / 100;
		lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * g_ConfigRead.pet.LethalRingAddMagicDamage / 100;
		lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * g_ConfigRead.pet.LethalRingAddMagicDamage / 100;
		lpObj->m_AttackSpeed += g_ConfigRead.pet.LethalRingAddAttackSpeed;
		lpObj->m_MagicSpeed += g_ConfigRead.pet.LethalRingAddAttackSpeed;
	}

	if (lpHelper->m_Type == ITEMGET(13, 106) && lpHelper->IsPeriodItemExpire() == FALSE)
	{
		lpObj->m_Defense += g_ConfigRead.pet.UnicornAddDefense;
	}

	if (lpHelper->m_Type == ITEMGET(13, 123) && lpHelper->IsPeriodItemExpire() == FALSE)
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * g_ConfigRead.pet.EliteSkeletonPetAddDamage / 100;
		lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * g_ConfigRead.pet.EliteSkeletonPetAddDamage / 100;
		lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * g_ConfigRead.pet.EliteSkeletonPetAddDamage / 100;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * g_ConfigRead.pet.EliteSkeletonPetAddDamage / 100;
		lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * g_ConfigRead.pet.EliteSkeletonPetAddDamage / 100;
		lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * g_ConfigRead.pet.EliteSkeletonPetAddDamage / 100;
		lpObj->m_AttackSpeed += g_ConfigRead.pet.EliteSkeletonPetAddAttackSpeed;
		lpObj->m_MagicSpeed += g_ConfigRead.pet.EliteSkeletonPetAddAttackSpeed;
	}


	// S22 CalcCharacter.lua: (Class, Strength, Dexterity, Vitality, Energy, [Command,] NormalLevel, MasterLevel)
	this->m_Lua.Generic_Call("CalcAttackSuccessRate_PvM", "iiiiiiii>i", lpObj->Class, Strength, Dexterity, Vitality, Energy,
							 Leadership, lpObj->Level, lpObj->m_PlayerData->MasterLevel, &lpObj->m_PlayerData->m_AttackRatePvM);

	this->m_Lua.Generic_Call("CalcDefenseSuccessRate_PvM", "iiiiiii>i", lpObj->Class, Strength, Dexterity, Vitality, Energy,
							 lpObj->Level, lpObj->m_PlayerData->MasterLevel, &lpObj->m_SuccessfulBlocking);

	this->m_Lua.Generic_Call("CalcAttackSuccessRate_PvP", "iiiiiiii>d", lpObj->Class, Strength, Dexterity, Vitality, Energy,
							 Leadership, lpObj->Level, lpObj->m_PlayerData->MasterLevel, &lpObj->m_PlayerData->m_AttackRatePvP);
	this->m_Lua.Generic_Call("CalcDefenseSuccessRate_PvP", "iiiiiii>d", lpObj->Class, Strength, Dexterity, Vitality, Energy,
							 lpObj->Level, lpObj->m_PlayerData->MasterLevel, &lpObj->m_PlayerData->m_DefenseRatePvP);

	if (lpLeft->m_Type != -1)
	{
		if (lpLeft->m_IsValidItem != false)
		{
			lpObj->m_SuccessfulBlocking += lpLeft->m_SuccessfulBlocking;
			lpObj->pInventory[1].PlusSpecial(&lpObj->m_SuccessfulBlocking, 82);
		}
	}

	bool Success = true;

	if (lpObj->Class == CLASS_MAGUMSA)
	{
		for (int j = 3; j <= 6; j++)
		{
			if (lpObj->pInventory[j].m_Type == -1)
			{
				Success = false;
				break;
			}

			if (lpObj->pInventory[j].m_IsValidItem == false)
			{
				Success = false;
				break;
			}
		}
	}
	else if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		for (int l = 2; l <= 6; l++)
		{
			if (l == 5)
			{
				continue;
			}

			if (lpObj->pInventory[l].m_Type == -1)
			{
				Success = false;
				break;
			}

			if (lpObj->pInventory[l].m_IsValidItem == false)
			{
				Success = false;
				break;
			}
		}
	}

	else
	{
		for (int k = 2; k <= 6; k++)
		{
			if (lpObj->pInventory[k].m_Type == -1)
			{
				Success = false;
				break;
			}

			if (lpObj->pInventory[k].m_IsValidItem == false)
			{
				Success = false;
				break;
			}
		}
	}

	int Level11Count = 0;
	int Level10Count = 0;
	int Level12Count = 0;
	int Level13Count = 0;
	int Level14Count = 0;
	int Level15Count = 0;

	if (Success != false)
	{
		int in;

		if (lpObj->Class == CLASS_MAGUMSA)
		{
			in = lpObj->pInventory[3].m_Type % MAX_SUBTYPE_ITEMS;

			if (in != ITEMGET(0, 15) &&
				in != ITEMGET(0, 20) &&
				in != ITEMGET(0, 23) &&
				in != ITEMGET(0, 33) &&
				in != ITEMGET(0, 32) &&
				in != ITEMGET(0, 37))
			{
				Success = false;
			}
			else
			{
				Level13Count++;

				for (int m = 3; m <= 6; m++)
				{
					if (in != (lpObj->pInventory[m].m_Type % MAX_SUBTYPE_ITEMS))
					{
						Success = false;
					}
					if (lpObj->pInventory[m].m_Level > 14)
					{
						Level15Count++;
					}
					else if (lpObj->pInventory[m].m_Level > 13)
					{
						Level14Count++;
					}
					else if (lpObj->pInventory[m].m_Level > 12)
					{
						Level13Count++;
					}
					else if (lpObj->pInventory[m].m_Level > 11)
					{
						Level12Count++;
					}
					else if (lpObj->pInventory[m].m_Level > 10)
					{
						Level11Count++;
					}
					else if (lpObj->pInventory[m].m_Level > 9)
					{
						Level10Count++;
					}
				}
			}
		}
		else
		{
			in = lpObj->pInventory[2].m_Type % MAX_SUBTYPE_ITEMS;

			for (int m = 2; m <= 6; m++)
			{
				if (in != (lpObj->pInventory[m].m_Type % MAX_SUBTYPE_ITEMS))
				{
					Success = false;
				}
				if (lpObj->pInventory[m].m_Level > 14)
				{
					Level15Count++;
				}
				else if (lpObj->pInventory[m].m_Level > 13)
				{
					Level14Count++;
				}
				else if (lpObj->pInventory[m].m_Level > 12)
				{
					Level13Count++;
				}
				else if (lpObj->pInventory[m].m_Level > 11)
				{
					Level12Count++;
				}
				else if (lpObj->pInventory[m].m_Level > 10)
				{
					Level11Count++;
				}
				else if (lpObj->pInventory[m].m_Level > 9)
				{
					Level10Count++;
				}
			}
		}

		if (Success != false) // #warning unuseful if
		{
			lpObj->m_SuccessfulBlocking += lpObj->m_SuccessfulBlocking / 10;
		}
	}

	if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsBlockingSuccessRate_Monk > 0.0)
		{
			lpObj->m_SuccessfulBlocking += lpObj->m_PlayerData->m_MPSkillOpt.iMpsBlockingSuccessRate_Monk;
		}
	}

	else if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsBlockingSuccessRate > 0.0)
	{
		lpObj->m_SuccessfulBlocking += lpObj->m_PlayerData->m_MPSkillOpt.iMpsBlockingSuccessRate;
	}

	lpObj->m_SuccessfulBlocking += lpObj->m_PlayerData->m_MPSkillOpt.iMpsShieldBlockRate;
	lpObj->m_SuccessfulBlocking += lpObj->m_PlayerData->m_MPSkillOpt.iMpsElfShieldBlockRate;
	lpObj->m_SuccessfulBlocking += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddShieldBlockingRage;
	lpObj->m_SuccessfulBlocking += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddBlockingRate_Monk;

	this->m_Lua.Generic_Call("CalcDefense", "iiii>i", lpObj->Class, Strength, Dexterity, this->IsSpecialBuff(lpObj, true), &lpObj->m_Defense); // IsSpecialBuff: Strong Belief / Fixed Fire

	// dump 14057C120: Strong Belief Strengthener defense (set by 810)
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STRONG_BELIEF_STRENGTHENER_334) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STRONG_BELIEF_STRENGTHENER_336) == TRUE)
	{
		lpObj->m_Defense = (int)((float)lpObj->m_Defense + lpObj->m_fStrongBeliefDefense);
	}
	this->CalcChargeBuff(lpObj, 2); // Spiral / Crusher / Elemental Charge defense (dump 14057C120)

	lpObj->m_Defense += lpObj->pInventory[2].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[3].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[4].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[5].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[6].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[1].ItemDefense();
	lpObj->m_Defense += lpObj->pInventory[7].ItemDefense();

	// dump 14057FCED..14057FDF3: the legendary set defense bonus (type 3) of the armors (slots 2..6) and the shield (slot 1)
	static const int s_iLegendaryDefensePos[6] = {2, 3, 4, 5, 6, 1};

	for (int i = 0; i < 6; i++)
	{
		lpObj->m_Defense += lpObj->pInventory[s_iLegendaryDefensePos[i]].GetLegendarySetValue(LEGENDARY_SET_BONUS_DEFENSE);
	}

	if (lpObj->m_btDarkHorsePos != FALSE && lpObj->pInventory[lpObj->m_btDarkHorsePos].m_JewelOfHarmonyOption == TRUE) // dump CalcCharacter 14057C120: obj+4069
	{
		if (lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Type == ITEMGET(13, 4) && lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Durability > 0.0f) // Dark Horse
		{
			int addDefense = 0;
			this->m_Lua.Generic_Call("CalcDarkHorseDefenseBonus", "ii>i", Dexterity, lpObj->pInventory[lpObj->m_btDarkHorsePos].m_PetItem_Level, &addDefense);

			// int addDefense = Dexterity / 20 + 5 + lpObj->pInventory[lpObj->m_btInvenPetPos].m_PetItem_Level * 2;
			// addDefense = addDefense * g_ConfigRead.calc.DarkHorseDefenseMultiplier / 100.0f;

			lpObj->m_Defense += addDefense;
		}

		// dump 14057FE93: a ridden Divine Horse (20,247) with durability: FormulaData PetItem 5 (pet level) percent, plus Character 52
		// (shield level, level, drop level) with a mastery / legendary shield (KindA 18 / 47, KindB 15), of the defense, at most
		// PetItem 24 (the elemental defense takes PetItem 6 / Character 53 / PetItem 25, CalcElemental 14058A154)
		CItem* lpHorse = &lpObj->pInventory[lpObj->m_btDarkHorsePos];

		if (lpHorse->m_Type == ITEMGET(20, 247) && lpHorse->m_Durability > 0.0f)
		{
			double dArgs[3] = {(double)lpHorse->m_PetItem_Level, (double)lpHorse->m_PetItem_Level, 0.0};
			double dValue = 0.0;

			g_FormulaData.GetValue(FORMULA_TYPE_PET_ITEM, 5, dArgs, 2, dValue);

			int iPercent = (int)dValue;
			CItem* lpShield = &lpObj->pInventory[1];
			int iKindA = GetItemKindA(lpShield->m_Type);

			if ((iKindA == ITEM_KIND_A_MASTERY_SHIELD || iKindA == ITEM_KIND_A_LEGENDARY_SHIELD) && GetItemKindB(lpShield->m_Type) == ITEM_KIND_B_SHIELD)
			{
				dArgs[0] = lpShield->m_Level;
				dArgs[1] = lpShield->m_Level;
				dArgs[2] = ItemAttribute[lpShield->m_Type].Level;
				dValue = 0.0;

				g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 52, dArgs, 3, dValue);
				iPercent = (int)(dValue + (double)iPercent);
			}

			int iBonus = lpObj->m_Defense * iPercent / 100;

			dValue = 0.0;
			g_FormulaData.GetValue(FORMULA_TYPE_PET_ITEM, 24, dArgs, 0, dValue);

			if (iBonus > (int)dValue)
			{
				iBonus = (int)dValue;
			}

			lpObj->m_Defense += iBonus;
		}
	}

	// dump 14057FFDB: a ridden guardian mount (KindB 79) with durability adds its own defense
	if (lpObj->m_btGuardianPetPos != 0)
	{
		CItem* lpGuardian = &lpObj->pInventory[lpObj->m_btGuardianPetPos];

		if (lpGuardian->m_JewelOfHarmonyOption == 1 && GetItemKindB(lpGuardian->m_Type) == ITEM_KIND_B_RIDE_PET && lpGuardian->m_Durability > 0.0f)
		{
			lpObj->m_Defense += lpGuardian->m_Defense;
		}
	}

	// dump 14057F0ED / 14057F427 / 14057F740: a full set whose first armor (slot 3 for the Magic Gladiator and the Rage Fighter, slot 2
	// for the others) is a legendary set item takes FormulaData ExcellentOption 56 (all +15) .. 51 (all +10) as a fixed defense
	// (1405801E5) instead of the percent
	int iSetArmorPos = (lpObj->Class == CLASS_MAGUMSA || lpObj->Class == CLASS_RAGEFIGHTER) ? 3 : 2;
	bool bLegendarySet = Success != false && lpObj->pInventory[iSetArmorPos].IsSetItem() != FALSE && g_LegendaryItem.IsLegendaryArmor(lpObj->pInventory[iSetArmorPos].m_Type) == true;

	if (bLegendarySet == true && (Level15Count + Level14Count + Level13Count + Level12Count + Level11Count + Level10Count) >= 5)
	{
		int iFormula = -1;

		if (Level15Count == 5)
		{
			iFormula = 56;
		}
		else if (Level14Count == 5 || (Level14Count + Level15Count) == 5)
		{
			iFormula = 55;
		}
		else if (Level13Count == 5 || (Level13Count + Level14Count + Level15Count) == 5)
		{
			iFormula = 54;
		}
		else if (Level12Count == 5 || (Level12Count + Level13Count + Level14Count + Level15Count) == 5)
		{
			iFormula = 53;
		}
		else if (Level11Count == 5 || (Level11Count + Level12Count + Level13Count + Level14Count + Level15Count) == 5)
		{
			iFormula = 52;
		}
		else if (Level10Count == 5 || (Level10Count + Level11Count + Level12Count + Level13Count + Level14Count + Level15Count) == 5)
		{
			iFormula = 51;
		}

		if (iFormula != -1)
		{
			double dSetDefense = 0.0;

			g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, iFormula, NULL, 0, dSetDefense);
			lpObj->m_Defense = (int)((double)lpObj->m_Defense + dSetDefense);
		}
	}
	else if ((Level15Count + Level14Count + Level13Count + Level12Count + Level11Count + Level10Count) >= 5)
	{
		if (Success != false)
		{
			if (Level15Count == 5)
			{
				lpObj->m_Defense += lpObj->m_Defense * 30 / 100;
			}
			else if (Level14Count == 5 || (Level14Count + Level15Count) == 5)
			{
				lpObj->m_Defense += lpObj->m_Defense * 25 / 100;
			}
			else if (Level13Count == 5 || (Level13Count + Level14Count + Level15Count) == 5)
			{
				lpObj->m_Defense += lpObj->m_Defense * 20 / 100;
			}
			else if (Level12Count == 5 || (Level12Count + Level13Count + Level14Count + Level15Count) == 5)
			{
				lpObj->m_Defense += lpObj->m_Defense * 15 / 100;
			}
			else if (Level11Count == 5 || (Level11Count + Level12Count + Level13Count + Level14Count + Level15Count) == 5)
			{
				lpObj->m_Defense += lpObj->m_Defense * 10 / 100;
			}
			else if (Level10Count == 5 || (Level10Count + Level11Count + Level12Count + Level13Count + Level14Count + Level15Count) == 5)
			{
				lpObj->m_Defense += lpObj->m_Defense * 5 / 100;
			}
		}
	}

	float fValue = lpObj->m_Defense;

	if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		fValue += lpObj->m_PlayerData->m_MPSkillOpt.iMpsDefence_Monk;
	}

	else
	{
		fValue += lpObj->m_PlayerData->m_MPSkillOpt.iMpsDefence;
	}

	if (lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkAddVitalToDefense > 0.0)
	{
		fValue += Vitality / lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkAddVitalToDefense;
	}

	// dump 14057C120 (LABEL_740): wing defense master passive (+0xABB8) with a 3rd wing (ItemKindB 25, dump 140699EE0 type 13) and
	// 4th tree side option 1140 (+0xABBC) with an ItemKindB 76 wing (type 22)
	if (lpWing->IsItem() == TRUE && lpWing->m_IsValidItem == true && GetItemKindA(lpWing->m_Type) == ITEM_KIND_A_WING)
	{
		if (GetItemKindB(lpWing->m_Type) == ITEM_KIND_B_WING_3RD && lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDefense > 0.0f)
		{
			fValue += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDefense;
		}
		else if (GetItemKindB(lpWing->m_Type) == ITEM_KIND_B_WING_2_5 && lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDefense > 0.0f)
		{
			fValue += lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDefense;
		}
	}

	BOOL nFullSet = TRUE;

	if (lpObj->Class == CLASS_MAGUMSA)
	{
		if (lpArmor->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpGloves->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpPants->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpBoots->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
	}

	if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		if (lpHelmet->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpArmor->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpPants->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpBoots->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
	}

	else
	{
		if (lpHelmet->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpArmor->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpGloves->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpPants->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
		if (lpBoots->IsItem() == FALSE)
		{
			nFullSet = FALSE;
		}
	}

	if (nFullSet == TRUE)
	{
		if (lpObj->Class == CLASS_RAGEFIGHTER)
		{
			fValue += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncSetItemDefense_Monk;
		}

		else
		{
			fValue += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncSetItemDefense;
		}
	}

	// dump 140580439: errtel set option 3 (defense, PlayerData+42978, CPentagramSystem::CalcErrtelSetOption) joins the float sum
	// before the truncation and the * 10 / 20
	lpObj->m_Defense = (int)((float)lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_DEFENSE] + fValue);
	lpObj->m_Defense = lpObj->m_Defense * 10 / 20;

	if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 10) && lpLeftRing->m_Level == 5) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 10) && lpRightRing->m_Level == 5))
	{
		lpObj->AddLife = ((int)(lpObj->MaxLife * 20.0f)) / 100;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 39)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 39)))
	{
		lpObj->m_Defense += (lpObj->m_Defense * g_ConfigRead.pet.EliteSkeletonRingAddDefense / 100);
		lpObj->AddLife += lpObj->Level + lpObj->m_PlayerData->MasterLevel;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 41)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 41)))
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * g_ConfigRead.pet.ChristmasRingAddDamage / 100;
		lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * g_ConfigRead.pet.ChristmasRingAddDamage / 100;
		lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * g_ConfigRead.pet.ChristmasRingAddDamage / 100;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * g_ConfigRead.pet.ChristmasRingAddDamage / 100;
		lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * g_ConfigRead.pet.ChristmasRingAddMagicDamage / 100;
		lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * g_ConfigRead.pet.ChristmasRingAddMagicDamage / 100;
	}
	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 42)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 42)))
	{
		lpObj->m_AddResistance[R_ICE] += (char)255;
		lpObj->m_AddResistance[R_POISON] += (char)255;
		lpObj->m_AddResistance[R_LIGHTNING] += (char)255;
		lpObj->m_AddResistance[R_FIRE] += (char)255;
		lpObj->m_AddResistance[R_EARTH] += (char)255;
		lpObj->m_AddResistance[R_WIND] += (char)255;
		lpObj->m_AddResistance[R_WATER] += (char)255;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 76)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 76)))
	{
		lpObj->m_AttackDamageMinRight += g_ConfigRead.pet.PandaRingAddDamage;
		lpObj->m_AttackDamageMaxRight += g_ConfigRead.pet.PandaRingAddDamage;
		lpObj->m_AttackDamageMinLeft += g_ConfigRead.pet.PandaRingAddDamage;
		lpObj->m_AttackDamageMaxLeft += g_ConfigRead.pet.PandaRingAddDamage;
		lpObj->m_MagicDamageMin += g_ConfigRead.pet.PandaRingAddDamage;
		lpObj->m_MagicDamageMax += g_ConfigRead.pet.PandaRingAddDamage;
		lpObj->m_CurseDamageMin += g_ConfigRead.pet.PandaRingAddDamage;
		lpObj->m_CurseDamageMax += g_ConfigRead.pet.PandaRingAddDamage;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 77)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 77)))
	{
		lpObj->m_AttackDamageMinRight += g_ConfigRead.pet.BrownPandaRingAddDamage;
		lpObj->m_AttackDamageMaxRight += g_ConfigRead.pet.BrownPandaRingAddDamage;
		lpObj->m_AttackDamageMinLeft += g_ConfigRead.pet.BrownPandaRingAddDamage;
		lpObj->m_AttackDamageMaxLeft += g_ConfigRead.pet.BrownPandaRingAddDamage;
		lpObj->m_MagicDamageMin += g_ConfigRead.pet.BrownPandaRingAddDamage;
		lpObj->m_MagicDamageMax += g_ConfigRead.pet.BrownPandaRingAddDamage;
		lpObj->m_CurseDamageMin += g_ConfigRead.pet.BrownPandaRingAddDamage;
		lpObj->m_CurseDamageMax += g_ConfigRead.pet.BrownPandaRingAddDamage;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 78)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 78)))
	{
		lpObj->m_AttackDamageMinRight += g_ConfigRead.pet.PinkPandaRingAddDamage;
		lpObj->m_AttackDamageMaxRight += g_ConfigRead.pet.PinkPandaRingAddDamage;
		lpObj->m_AttackDamageMinLeft += g_ConfigRead.pet.PinkPandaRingAddDamage;
		lpObj->m_AttackDamageMaxLeft += g_ConfigRead.pet.PinkPandaRingAddDamage;
		lpObj->m_MagicDamageMin += g_ConfigRead.pet.PinkPandaRingAddDamage;
		lpObj->m_MagicDamageMax += g_ConfigRead.pet.PinkPandaRingAddDamage;
		lpObj->m_CurseDamageMin += g_ConfigRead.pet.PinkPandaRingAddDamage;
		lpObj->m_CurseDamageMax += g_ConfigRead.pet.PinkPandaRingAddDamage;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 122)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 122)))
	{
		lpObj->m_AttackDamageMinRight += g_ConfigRead.pet.SkeletonRingAddDamage;
		lpObj->m_AttackDamageMaxRight += g_ConfigRead.pet.SkeletonRingAddDamage;
		lpObj->m_AttackDamageMinLeft += g_ConfigRead.pet.SkeletonRingAddDamage;
		lpObj->m_AttackDamageMaxLeft += g_ConfigRead.pet.SkeletonRingAddDamage;
		lpObj->m_MagicDamageMin += g_ConfigRead.pet.SkeletonRingAddDamage;
		lpObj->m_MagicDamageMax += g_ConfigRead.pet.SkeletonRingAddDamage;
		lpObj->m_CurseDamageMin += g_ConfigRead.pet.SkeletonRingAddDamage;
		lpObj->m_CurseDamageMax += g_ConfigRead.pet.SkeletonRingAddDamage;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 163)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 163)))
	{
		lpObj->m_Defense += g_ConfigRead.pet.RobotKnightRingAddDefense;
		lpObj->m_AttackDamageMinRight += g_ConfigRead.pet.RobotKnightRingAddDamage;
		lpObj->m_AttackDamageMaxRight += g_ConfigRead.pet.RobotKnightRingAddDamage;
		lpObj->m_AttackDamageMinLeft += g_ConfigRead.pet.RobotKnightRingAddDamage;
		lpObj->m_AttackDamageMaxLeft += g_ConfigRead.pet.RobotKnightRingAddDamage;
		lpObj->m_MagicDamageMin += g_ConfigRead.pet.RobotKnightRingAddDamage;
		lpObj->m_MagicDamageMax += g_ConfigRead.pet.RobotKnightRingAddDamage;
		lpObj->m_CurseDamageMin += g_ConfigRead.pet.RobotKnightRingAddDamage;
		lpObj->m_CurseDamageMax += g_ConfigRead.pet.RobotKnightRingAddDamage;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 164)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 164)))
	{
		lpObj->m_AttackSpeed += g_ConfigRead.pet.MiniRobotRingAddAttackSpeed;
		lpObj->m_AttackDamageMinRight += g_ConfigRead.pet.MiniRobotRingAddDamage;
		lpObj->m_AttackDamageMaxRight += g_ConfigRead.pet.MiniRobotRingAddDamage;
		lpObj->m_AttackDamageMinLeft += g_ConfigRead.pet.MiniRobotRingAddDamage;
		lpObj->m_AttackDamageMaxLeft += g_ConfigRead.pet.MiniRobotRingAddDamage;
		lpObj->m_MagicDamageMin += g_ConfigRead.pet.MiniRobotRingAddDamage;
		lpObj->m_MagicDamageMax += g_ConfigRead.pet.MiniRobotRingAddDamage;
		lpObj->m_CurseDamageMin += g_ConfigRead.pet.MiniRobotRingAddDamage;
		lpObj->m_CurseDamageMax += g_ConfigRead.pet.MiniRobotRingAddDamage;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 165)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 165)))
	{
		lpObj->m_AttackDamageMinRight += g_ConfigRead.pet.MageRingAddDamage;
		lpObj->m_AttackDamageMaxRight += g_ConfigRead.pet.MageRingAddDamage;
		lpObj->m_AttackDamageMinLeft += g_ConfigRead.pet.MageRingAddDamage;
		lpObj->m_AttackDamageMaxLeft += g_ConfigRead.pet.MageRingAddDamage;
		lpObj->m_MagicDamageMin += g_ConfigRead.pet.MageRingAddDamage;
		lpObj->m_MagicDamageMax += g_ConfigRead.pet.MageRingAddDamage;
		lpObj->m_CurseDamageMin += g_ConfigRead.pet.MageRingAddDamage;
		lpObj->m_CurseDamageMax += g_ConfigRead.pet.MageRingAddDamage;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 169) && lpLeftRing->m_Durability > 0.0) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 169) && lpRightRing->m_Durability > 0.0))
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * g_ConfigRead.pet.DecorationRingAddDamage / 100;
		lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * g_ConfigRead.pet.DecorationRingAddDamage / 100;
		lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * g_ConfigRead.pet.DecorationRingAddDamage / 100;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * g_ConfigRead.pet.DecorationRingAddDamage / 100;
		lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * g_ConfigRead.pet.DecorationRingAddDamage / 100;
		lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * g_ConfigRead.pet.DecorationRingAddDamage / 100;
		lpObj->m_AttackSpeed += g_ConfigRead.pet.DecorationRingAddAttackSpeed;
		lpObj->m_MagicSpeed += g_ConfigRead.pet.DecorationRingAddAttackSpeed;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 170) && lpLeftRing->m_Durability > 0.0) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 170) && lpRightRing->m_Durability > 0.0))
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * g_ConfigRead.pet.BlessedDecorationRingAddDamage / 100;
		lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * g_ConfigRead.pet.BlessedDecorationRingAddDamage / 100;
		lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * g_ConfigRead.pet.BlessedDecorationRingAddDamage / 100;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * g_ConfigRead.pet.BlessedDecorationRingAddDamage / 100;
		lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * g_ConfigRead.pet.BlessedDecorationRingAddDamage / 100;
		lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * g_ConfigRead.pet.BlessedDecorationRingAddDamage / 100;
		lpObj->m_AttackSpeed += g_ConfigRead.pet.BlessedDecorationRingAddAttackSpeed;
		lpObj->m_MagicSpeed += g_ConfigRead.pet.BlessedDecorationRingAddAttackSpeed;
	}

	else if ((lpLeftRing->IsItem() == TRUE && lpLeftRing->m_Type == ITEMGET(13, 268)) || (lpRightRing->IsItem() == TRUE && lpRightRing->m_Type == ITEMGET(13, 268)))
	{
		lpObj->m_AttackDamageMinRight += g_ConfigRead.pet.DSFRingAddDamage;
		lpObj->m_AttackDamageMaxRight += g_ConfigRead.pet.DSFRingAddDamage;
		lpObj->m_AttackDamageMinLeft += g_ConfigRead.pet.DSFRingAddDamage;
		lpObj->m_AttackDamageMaxLeft += g_ConfigRead.pet.DSFRingAddDamage;
		lpObj->m_MagicDamageMin += g_ConfigRead.pet.DSFRingAddDamage;
		lpObj->m_MagicDamageMax += g_ConfigRead.pet.DSFRingAddDamage;
		lpObj->m_CurseDamageMin += g_ConfigRead.pet.DSFRingAddDamage;
		lpObj->m_CurseDamageMax += g_ConfigRead.pet.DSFRingAddDamage;
		lpObj->m_AttackSpeed += g_ConfigRead.pet.DSFRingAddAttackSpeed;
		lpObj->m_MagicSpeed += g_ConfigRead.pet.DSFRingAddAttackSpeed;
		lpObj->m_Defense += g_ConfigRead.pet.DSFRingAddDefense;
		lpObj->AddLife += g_ConfigRead.pet.DSFRingAddHP;
	}

	if (lpObj->pInventory[8].m_Type == ITEMGET(13, 0))
	{
		lpObj->AddLife += g_ConfigRead.pet.AngelAddHP;
	}

	// dump 140580E5E: a ridden Golden Fenrir (CItem::IsGoldFenrir, type 3) with durability: of the total level (level + master
	// level), half to the life and the mana, a twelfth to the attack power and a 25th to the wizardry (the S22 dump has no fixed
	// +200 nor the 16% wizardry)
	CItem* lpFenrir = &lpObj->pInventory[lpObj->m_btInvenPetPos];

	if (lpFenrir->m_Type == ITEMGET(13, 37) && lpFenrir->IsGoldFenrir() == true && lpFenrir->m_Durability > 0.0f && lpFenrir->m_JewelOfHarmonyOption == TRUE)
	{
		int iTotalLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

		lpObj->AddLife += iTotalLevel / 2;
		lpObj->AddMana += iTotalLevel / 2;

		lpObj->m_AttackDamageMinRight += iTotalLevel / 12;
		lpObj->m_AttackDamageMaxRight += iTotalLevel / 12;
		lpObj->m_AttackDamageMinLeft += iTotalLevel / 12;
		lpObj->m_AttackDamageMaxLeft += iTotalLevel / 12;

		lpObj->m_MagicDamageMin += iTotalLevel / 25;
		lpObj->m_MagicDamageMax += iTotalLevel / 25;
	}

	// dump 140580F38..140580FAD: the Dinorant in the pet slot with the CItem+248 flag also adds its special 103 (a fixed 50 AG) and the
	// item attack speed of its option 0x04 to both speeds
	if (lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type == ITEMGET(13, 3) && lpObj->pInventory[lpObj->m_btInvenPetPos].m_Durability > 0.0 && lpObj->pInventory[lpObj->m_btInvenPetPos].m_JewelOfHarmonyOption == TRUE)
	{
		lpObj->pInventory[lpObj->m_btInvenPetPos].PlusSpecial(&lpObj->AddBP, 103);

		lpObj->m_AttackSpeed += lpObj->pInventory[lpObj->m_btInvenPetPos].m_AttackSpeed;
		lpObj->m_MagicSpeed += lpObj->pInventory[lpObj->m_btInvenPetPos].m_AttackSpeed;
	}

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == false)
	{
		int iRavenPos = gObjGetDarkRavenPos(lpObj);

		gDarkSpirit[lpObj->m_Index - g_ConfigRead.server.GetObjectStartUserIndex()].Set(lpObj->m_Index, &lpObj->pInventory[iRavenPos != -1 ? iRavenPos : 1]);
	}

	if (lpObj->Class == CLASS_SUMMONER && lpLeft->IsItem())
	{
		lpObj->m_CurseSpell = lpLeft->IsCurseSpell();
	}

	// the Muun attack power options (1 / 7 / 8 / 14 / 22) are not part of the character: the dump adds them in the damage functions with
	// the attacked object (CObjAttack::GetAttackDamage 140572E90, 140574B90, 1405760D0)

	lpObj->pInventory[9].PlusSpecialPercentEx(&lpObj->AddBP, lpObj->MaxBP, 173);
	lpObj->pInventory[10].PlusSpecialPercentEx(&lpObj->AddMana, lpObj->MaxMana, 172);
	lpObj->pInventory[11].PlusSpecialPercentEx(&lpObj->AddMana, lpObj->MaxMana, 172);

	CItem* rItem[3];
	int comparecount = 0;

	rItem[0] = &lpObj->pInventory[10];
	rItem[1] = &lpObj->pInventory[11];
	rItem[2] = &lpObj->pInventory[9];

#define GET_MAX_RESISTANCE(x, y, z) (((((x) > (y)) ? (x) : (y)) > (z)) ? (((x) > (y)) ? (x) : (y)) : (z))

	lpObj->m_Resistance[1] = GET_MAX_RESISTANCE(rItem[0]->m_Resistance[1], rItem[1]->m_Resistance[1], rItem[2]->m_Resistance[1]);
	lpObj->m_Resistance[0] = GET_MAX_RESISTANCE(rItem[0]->m_Resistance[0], rItem[1]->m_Resistance[0], rItem[2]->m_Resistance[0]);
	lpObj->m_Resistance[2] = GET_MAX_RESISTANCE(rItem[0]->m_Resistance[2], rItem[1]->m_Resistance[2], rItem[2]->m_Resistance[2]);
	lpObj->m_Resistance[3] = GET_MAX_RESISTANCE(rItem[0]->m_Resistance[3], rItem[1]->m_Resistance[3], rItem[2]->m_Resistance[3]);
	lpObj->m_Resistance[4] = GET_MAX_RESISTANCE(rItem[0]->m_Resistance[4], rItem[1]->m_Resistance[4], rItem[2]->m_Resistance[4]);
	lpObj->m_Resistance[5] = GET_MAX_RESISTANCE(rItem[0]->m_Resistance[5], rItem[1]->m_Resistance[5], rItem[2]->m_Resistance[5]);
	lpObj->m_Resistance[6] = GET_MAX_RESISTANCE(rItem[0]->m_Resistance[6], rItem[1]->m_Resistance[6], rItem[2]->m_Resistance[6]);

	if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		lpObj->m_Resistance[R_POISON] += lpObj->m_PlayerData->m_MPSkillOpt.iMpsResistancePoison_Monk;
		lpObj->m_Resistance[R_LIGHTNING] += lpObj->m_PlayerData->m_MPSkillOpt.iMpsResistanceThunder_Monk;
		lpObj->m_Resistance[R_ICE] += lpObj->m_PlayerData->m_MPSkillOpt.iMpsResistanceIce_Monk;
	}

	else
	{
		lpObj->m_Resistance[R_POISON] += lpObj->m_PlayerData->m_MPSkillOpt.iMpsResistancePoison;
		lpObj->m_Resistance[R_LIGHTNING] += lpObj->m_PlayerData->m_MPSkillOpt.iMpsResistanceThunder;
		lpObj->m_Resistance[R_ICE] += lpObj->m_PlayerData->m_MPSkillOpt.iMpsResistanceIce;
	}

	lpObj->m_PlayerData->m_Resistance_Stun = 0;
	lpObj->m_PlayerData->m_Resistance_Double = 0;
	lpObj->m_PlayerData->m_Resistance_Perfect = 0;
	lpObj->m_PlayerData->m_Resistance_SD = 0;
	lpObj->m_PlayerData->m_Resistance_Excellent = 0;
	lpObj->m_PlayerData->m_Resistance_Critical = 0;

	for (int i = 0; i < 3; i++)
	{
		switch (rItem[i]->m_Type)
		{
			case ITEMGET(13, 171):
				for (int j = 0; j < MAX_ACCESSORY_ITEM_OPTION; j++)
				{
					if (rItem[i]->m_Type == ITEMGET(g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemType, g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemIndex))
					{
						lpObj->m_PlayerData->m_Resistance_Perfect += g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].LevelValue[rItem[i]->m_Level];

						if (rItem[i]->IsExtItem() == TRUE)
						{
							lpObj->m_PlayerData->m_Resistance_Perfect += 2;
						}
					}
				}
				break;
			case ITEMGET(13, 172):
				for (int j = 0; j < MAX_ACCESSORY_ITEM_OPTION; j++)
				{
					if (rItem[i]->m_Type == ITEMGET(g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemType, g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemIndex))
					{
						lpObj->m_PlayerData->m_Resistance_SD += g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].LevelValue[rItem[i]->m_Level];

						if (rItem[i]->IsExtItem() == TRUE)
						{
							lpObj->m_PlayerData->m_Resistance_SD += 2;
						}
					}
				}
				break;
			case ITEMGET(13, 173):
				for (int j = 0; j < MAX_ACCESSORY_ITEM_OPTION; j++)
				{
					if (rItem[i]->m_Type == ITEMGET(g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemType, g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemIndex))
					{
						lpObj->m_PlayerData->m_Resistance_Double += g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].LevelValue[rItem[i]->m_Level];

						if (rItem[i]->IsExtItem() == TRUE)
						{
							lpObj->m_PlayerData->m_Resistance_Double += 2;
						}
					}
				}
				break;
			case ITEMGET(13, 174):
				for (int j = 0; j < MAX_ACCESSORY_ITEM_OPTION; j++)
				{
					if (rItem[i]->m_Type == ITEMGET(g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemType, g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemIndex))
					{
						lpObj->m_PlayerData->m_Resistance_Stun += g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].LevelValue[rItem[i]->m_Level];

						if (rItem[i]->IsExtItem() == TRUE)
						{
							if (rItem[i]->m_Level)
							{
								lpObj->m_PlayerData->m_Resistance_Stun += 2;
							}
							else
							{
								lpObj->m_PlayerData->m_Resistance_Stun++;
							}
						}
					}
				}
				break;
			case ITEMGET(13, 175):
				for (int j = 0; j < MAX_ACCESSORY_ITEM_OPTION; j++)
				{
					if (rItem[i]->m_Type == ITEMGET(g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemType, g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemIndex))
					{
						lpObj->m_PlayerData->m_Resistance_Excellent += g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].LevelValue[rItem[i]->m_Level];

						if (rItem[i]->IsExtItem() == TRUE)
						{
							lpObj->m_PlayerData->m_Resistance_Excellent += 2;
						}
					}
				}
				break;
			case ITEMGET(13, 176):
				for (int j = 0; j < MAX_ACCESSORY_ITEM_OPTION; j++)
				{
					if (rItem[i]->m_Type == ITEMGET(g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemType, g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].ItemIndex))
					{
						lpObj->m_PlayerData->m_Resistance_Critical += g_ItemOptionTypeMng.m_AccessoryItemOptionValue[j].LevelValue[rItem[i]->m_Level];

						if (rItem[i]->IsExtItem() == TRUE)
						{
							lpObj->m_PlayerData->m_Resistance_Critical += 2;
						}
					}
				}
				break;
		}
	}

	g_kItemSystemFor380.ApplyFor380Option(lpObj);
	g_kJewelOfHarmonySystem.SetApplyStrengthenItem(lpObj);
	g_HarmonyOptionRenewal.CalcCharacter(lpObj, false);		 // dump 140343450
	g_SocketOptionSystem.SetApplySocketEffect(lpObj, false); // dump 140581E20
	gObjInventoryEquipment(lpObj);

	if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		lpObj->AddLife += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxHP_Monk;
		lpObj->AddBP += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxBP_Monk;
		lpObj->iAddShield += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxSD_Monk;
		lpObj->AddMana += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxMana_Monk;
	}

	else
	{
		lpObj->AddLife += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxHP;
		lpObj->AddBP += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxBP;
		lpObj->iAddShield += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxSD;
		lpObj->AddMana += lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxMana;
	}

	lpObj->AddLife += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMaxHPBoost; // Max HP Boost 743, every class (dump 14057C120: +0xAC50 with +0xAB54)

	lpObj->AddMana += lpObj->MaxMana * lpObj->m_PlayerData->m_MPSkillOpt.iMpsMaxManaRate / 100.0;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_HP_INC_MAS) == true)
	{
		lpObj->AddBP += lpObj->MaxBP * lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncMaxBP / 100.0;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MELEE_DEFENSE_INC_STR) == true)
	{
		lpObj->AddMana += lpObj->MaxMana * lpObj->m_PlayerData->m_MPSkillOpt.iMpsMasManaRate_Wizard / 100.0;
	}

	g_ItemOptionTypeMng.CalcGuardianOption(lpObj);
	g_ItemOptionTypeMng.CalcExcOptionEffect(lpObj);
	g_MasteryItem.CalcBonusOption(lpObj, false);									// dump 14044C010
	lpObj->m_iDamageDecrease += g_CharacterStatInfo.GetShieldDamageDecrease(lpObj); // dump 140581E85: 14058B140 through 14044C240 (CMasteryItem bonus type 1)
	g_LegendaryItem.CalcBonusOption(lpObj, false);									// dump 1400AE0B0
	g_ItemOptionTypeMng.CalcWingOptionEffect(lpObj);
	this->SetItemApply(lpObj);
	this->PremiumItemApply(lpObj);
	gObjNextExpCal(lpObj);

	// dump 140583288..14058355C: the stat options (StatSpecialize.xml) add their part of the base values; the defense gets half of
	// it with the bonus of the excellent set level on that half. The attack / defense success rates of the options are added in
	// MissCheck / MissCheckPvP and the pet damage in CDarkSpirit::Set
	int iStatValue1 = 0;
	int iStatValue2 = 0;

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_DEFENSE_RATE, &iStatValue1, NULL) == true)
	{
		lpObj->m_SuccessfulBlocking += iStatValue1;
	}

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_ATTACK_POWER, &iStatValue1, &iStatValue2) == true)
	{
		lpObj->m_AttackDamageMinRight += iStatValue1;
		lpObj->m_AttackDamageMaxRight += iStatValue2;
		lpObj->m_AttackDamageMinLeft += iStatValue1;
		lpObj->m_AttackDamageMaxLeft += iStatValue2;
	}

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_DEFENSE, &iStatValue1, NULL) == true)
	{
		int iHalf = iStatValue1 / 2;
		int iSetRate = 0;

		lpObj->m_Defense += iHalf;

		if (Level15Count == 5)
		{
			iSetRate = 30;
		}
		else if (Level14Count == 5 || (Level14Count + Level15Count) == 5)
		{
			iSetRate = 25;
		}
		else if (Level13Count == 5 || (Level13Count + Level14Count + Level15Count) == 5)
		{
			iSetRate = 20;
		}
		else if (Level12Count == 5 || (Level12Count + Level13Count + Level14Count + Level15Count) == 5)
		{
			iSetRate = 15;
		}
		else if (Level11Count == 5 || (Level11Count + Level12Count + Level13Count + Level14Count + Level15Count) == 5)
		{
			iSetRate = 10;
		}
		else if (Level10Count == 5 || (Level10Count + Level11Count + Level12Count + Level13Count + Level14Count + Level15Count) == 5)
		{
			iSetRate = 5;
		}

		lpObj->m_Defense += iHalf * iSetRate / 100;
	}

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_ATTACK_SPEED, &iStatValue1, &iStatValue2) == true)
	{
		lpObj->m_AttackSpeed += iStatValue1;
		lpObj->m_MagicSpeed += iStatValue2;
	}

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_LIFE, &iStatValue1, NULL) == true)
	{
		lpObj->AddLife += iStatValue1;
	}

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_MANA, &iStatValue1, NULL) == true)
	{
		lpObj->AddMana += iStatValue1;
	}

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_MAGIC_DAMAGE, &iStatValue1, &iStatValue2) == true)
	{
		lpObj->m_MagicDamageMin += iStatValue1;
		lpObj->m_MagicDamageMax += iStatValue2;
	}

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_CURSE_DAMAGE, &iStatValue1, &iStatValue2) == true)
	{
		lpObj->m_CurseDamageMin += iStatValue1;
		lpObj->m_CurseDamageMax += iStatValue2;
	}

	this->CalcBerserkerDarkness(lpObj, Dexterity, Energy);

	if ((lpLeft->m_Type >= ITEMGET(4, 0) && lpLeft->m_Type < ITEMGET(4, 7)) ||
		lpLeft->m_Type == ITEMGET(4, 17) ||
		lpLeft->m_Type == ITEMGET(4, 20) ||
		lpLeft->m_Type == ITEMGET(4, 21) ||
		lpLeft->m_Type == ITEMGET(4, 22) ||
		lpLeft->m_Type == ITEMGET(4, 23) ||
		lpLeft->m_Type == ITEMGET(4, 24) ||
		lpLeft->m_Type == ITEMGET(4, 25) ||
		lpLeft->m_Type == ITEMGET(4, 27))
	{
		if (lpRight->m_Type == ITEMGET(4, 15) && lpRight->m_Level == 1)
		{
			lpObj->m_AttackDamageMinLeft += (WORD)(lpObj->m_AttackDamageMinLeft * 0.03f + 1.0f);
			lpObj->m_AttackDamageMaxLeft += (WORD)(lpObj->m_AttackDamageMaxLeft * 0.03f + 1.0f);
		}

		else if (lpRight->m_Type == ITEMGET(4, 15) && lpRight->m_Level == 2)
		{
			lpObj->m_AttackDamageMinLeft += (WORD)(lpObj->m_AttackDamageMinLeft * 0.05f + 1.0f);
			lpObj->m_AttackDamageMaxLeft += (WORD)(lpObj->m_AttackDamageMaxLeft * 0.05f + 1.0f);
		}

		else if (lpRight->m_Type == ITEMGET(4, 15) && lpRight->m_Level == 3)
		{
			lpObj->m_AttackDamageMinLeft += (WORD)(lpObj->m_AttackDamageMinLeft * 0.07f + 1.0f);
			lpObj->m_AttackDamageMaxLeft += (WORD)(lpObj->m_AttackDamageMaxLeft * 0.07f + 1.0f);
		}
	}
	else if ((lpRight->m_Type >= ITEMGET(4, 8) && lpRight->m_Type < ITEMGET(4, 16)) ||
			 lpRight->m_Type == ITEMGET(4, 18) ||
			 lpRight->m_Type == ITEMGET(4, 19) ||
			 lpRight->m_Type == ITEMGET(4, 26))
	{
		if (lpLeft->m_Type == ITEMGET(4, 7) && lpLeft->m_Level == 1)
		{
			lpObj->m_AttackDamageMinRight += (WORD)(lpObj->m_AttackDamageMinRight * 0.03f + 1.0f);
			lpObj->m_AttackDamageMaxRight += (WORD)(lpObj->m_AttackDamageMaxRight * 0.03f + 1.0f);
		}

		else if (lpLeft->m_Type == ITEMGET(4, 7) && lpLeft->m_Level == 2)
		{
			lpObj->m_AttackDamageMinRight += (WORD)(lpObj->m_AttackDamageMinRight * 0.05f + 1.0f);
			lpObj->m_AttackDamageMaxRight += (WORD)(lpObj->m_AttackDamageMaxRight * 0.05f + 1.0f);
		}

		else if (lpLeft->m_Type == ITEMGET(4, 7) && lpLeft->m_Level == 3)
		{
			lpObj->m_AttackDamageMinRight += (WORD)(lpObj->m_AttackDamageMinRight * 0.07f + 1.0f);
			lpObj->m_AttackDamageMaxRight += (WORD)(lpObj->m_AttackDamageMaxRight * 0.07f + 1.0f);
		}
	}

	if (lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA || lpObj->Class == CLASS_DARKLORD)
	{
		if (lpRight->m_Type != -1 && lpLeft->m_Type != -1)
		{
			if (lpRight->m_Type >= ITEMGET(0, 0) && lpRight->m_Type < ITEMGET(4, 0) && lpLeft->m_Type >= ITEMGET(0, 0) && lpLeft->m_Type < ITEMGET(4, 0))
			{
				if (lpRight->m_Type == lpLeft->m_Type && (lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA || lpObj->Class == CLASS_SLAYER))
				{
					this->m_Lua.Generic_Call("CalcTwoSameWeaponBonus", "iiiii>iiii", lpObj->m_AttackDamageMinLeft, lpObj->m_AttackDamageMaxLeft,
											 lpObj->m_AttackDamageMinRight, lpObj->m_AttackDamageMaxRight, lpObj->Class,
											 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight,
											 &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
				}

				else
				{
					this->m_Lua.Generic_Call("CalcTwoDifferentWeaponBonus", "iiiii>iiii", lpObj->m_AttackDamageMinLeft, lpObj->m_AttackDamageMaxLeft,
											 lpObj->m_AttackDamageMinRight, lpObj->m_AttackDamageMaxRight, lpObj->Class,
											 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight,
											 &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
				}
			}
		}
	}

	if (lpObj->Class == CLASS_RAGEFIGHTER)
	{
		if (lpRight->m_Type != -1 && lpLeft->m_Type != -1)
		{
			if (lpRight->m_Type >= ITEMGET(0, 0) && lpRight->m_Type < ITEMGET(4, 0) && lpLeft->m_Type >= ITEMGET(0, 0) && lpLeft->m_Type < ITEMGET(4, 0))
			{
				this->m_Lua.Generic_Call("CalcRageFighterTwoWeaponBonus", "iiii>iiii", lpObj->m_AttackDamageMinLeft, lpObj->m_AttackDamageMaxLeft,
										 lpObj->m_AttackDamageMinRight, lpObj->m_AttackDamageMaxRight,
										 &lpObj->m_AttackDamageMinLeft, &lpObj->m_AttackDamageMinRight,
										 &lpObj->m_AttackDamageMaxLeft, &lpObj->m_AttackDamageMaxRight);
			}
		}
	}

	// dump 14058412D..1405841B9: riding a Dinorant (gObjIsRidingCCFMount 140577760), its options 0x02 / 0x04 add the PetSettings.ini
	// max AG to MaxBP and the attack speed to the magic speed only
	if (gObjRidePetAlive(lpObj, ITEMGET(13, 3)) == true)
	{
		CItem* lpDinorant = &lpObj->pInventory[lpObj->m_btInvenPetPos];
		int iDinorantMaxAG = lpDinorant->IsDinorantAddMaxAG();
		int iDinorantSpeed = lpDinorant->IsDinorantAddAttackSpeed();

		if (iDinorantMaxAG > 0)
		{
			lpObj->MaxBP += iDinorantMaxAG;
		}

		if (iDinorantSpeed > 0)
		{
			lpObj->m_MagicSpeed += iDinorantSpeed;
		}
	}

	if (gObjDemonSprite(lpObj) == TRUE)
	{
		lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * g_ConfigRead.pet.DemonAddDamage / 100;
		lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * g_ConfigRead.pet.DemonAddDamage / 100;
		lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * g_ConfigRead.pet.DemonAddDamage / 100;
		lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * g_ConfigRead.pet.DemonAddDamage / 100;
		lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * g_ConfigRead.pet.DemonAddDamage / 100;
		lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * g_ConfigRead.pet.DemonAddDamage / 100;
		lpObj->m_CurseDamageMin += lpObj->m_CurseDamageMin * g_ConfigRead.pet.DemonAddDamage / 100;
		lpObj->m_CurseDamageMax += lpObj->m_CurseDamageMax * g_ConfigRead.pet.DemonAddDamage / 100;
		lpObj->m_AttackSpeed += g_ConfigRead.pet.DemonAddAttackSpeed;
		lpObj->m_MagicSpeed += g_ConfigRead.pet.DemonAddAttackSpeed;
	}

	else if (gObjSafeGuardSprite(lpObj) == TRUE)
	{
		lpObj->AddLife += g_ConfigRead.pet.SafeGuardAddHP;
	}

	else if (lpObj->pInventory[8].IsItem() == TRUE && lpObj->pInventory[8].m_Type == ITEMGET(13, 80) &&
			 lpObj->pInventory[8].m_Durability > 0.0)
	{
		lpObj->m_Defense += g_ConfigRead.pet.PandaPetAddDefense;
		lpObj->m_MagicDefense += g_ConfigRead.pet.PandaPetAddDefense;
	}

	g_ArtifactSystem.CalcArtifact(lpObj, ARTIFACT_CALC_COMMON);
	g_EarringAttribute.CalcOption(lpObj, EARRING_CALC_COMMON);
	g_LegendaryItem.CalcWeaponOption(lpObj);	   // dump 1400B3340
	g_PentagramSystem.ApplyErrtelSetOption(lpObj); // errtel sets of the equipped pentagram
	g_SkillTree4th.CalcSideOption(lpObj, SKILLTREE4TH_CALC_COMMON);
	g_AbilityCard.CalcCharacter(lpObj); // dump 140288120

	// Solid Protection (dump 14057C120 / 1405868C0 / 14058B220): the life a member lends, the 1204 caster's defense with a shield
	// and defense
	if (gObjUseSkill.IsSolidProtected(lpObj) == true)
	{
		lpObj->AddLife -= lpObj->m_iSolidProtectionLife;

		if (lpObj->Life > lpObj->MaxLife + lpObj->AddLife)
		{
			lpObj->Life = lpObj->MaxLife + lpObj->AddLife;
		}
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION_ENHANCEMENT) == TRUE)
	{
		if (lpObj->pInventory[1].IsItem() == TRUE && lpObj->pInventory[1].m_Type >= ITEMGET(6, 0) && lpObj->pInventory[1].m_Type < ITEMGET(7, 0) &&
			lpObj->m_iSolidProtectionShieldDefense > 0)
		{
			lpObj->m_Defense += lpObj->m_iSolidProtectionShieldDefense;
		}

		if (lpObj->pInventory[1].IsItem() == TRUE && lpObj->pInventory[1].m_Type >= ITEMGET(6, 0) && lpObj->pInventory[1].m_Type < ITEMGET(7, 0) &&
			lpObj->m_PlayerData->m_wSetSolidProtectionDefense > 0)
		{
			lpObj->m_Defense += lpObj->m_PlayerData->m_wSetSolidProtectionDefense;
		}
	}

	g_BuffEffect.SetNextEffect(lpObj);			 // dump 140307A30
	g_WingGradedOption.CalcOption(lpObj);		 // dump 140584581 (1404BD490): combat options of the 4th / 5th wings
	g_ExtendedOptionSystem.CalcCharacter(lpObj); // dump 140584590..1405845AE: Plugins\ExtendedOptionSystem.xml options of the equipped items
	g_HuntPointSystem.CalcCharacter(lpObj);		 // dump 1405845C4 (1402CE3F0), Plugins\HuntPointSystem.xml buffs

	if (lpObj->m_PlayerData->ISBOT == false) // dump 1405845C9
	{
		g_EGSetBonus.CalcSetBonus(lpObj); // dump 1405845E3 (1402DAA50), Plugins\EGSetBonus.ini [SetBonus]
		g_EGSetBonus.CalcLvlBonus(lpObj); // dump 1405845F2 (1402DA760), Plugins\EGSetBonus.ini [LvlBonus]
		this->CalcGuildBuff(lpObj);		  // dump 1405845FD
	}

	g_ExtendedOptionSystem.CalcCharacterOption(lpObj); // dump 140584609: extended options 7 / 53 / 54

	g_VipSystem.CalcCharacterExt(lpObj); // VIPSystem.xml CharExtRules defense / rates / magic damage / damage decrease (dump 1405846BE)

	if (lpObj->m_PlayerData->m_iCustomBuffDefInc > 0) // dump 140584A1C: Plugins\CustomBuffSystem.xml defense percent
	{
		lpObj->m_Defense += lpObj->m_Defense * lpObj->m_PlayerData->m_iCustomBuffDefInc / 100;
	}

	// dump 140584A4A..140584A77: the Season Pass buff 411 adds its value to the max life (AddLife, obj+0xE0)
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SEASON_PASS_INCREASE_MAX_HP) == TRUE)
	{
		int iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_SEASON_PASS_INCREASE_MAX_HP, &iValue, NULL);
		lpObj->AddLife += iValue;
	}

	this->CalcMLSkillItemOption(lpObj);
	this->CalcShieldPoint(lpObj); // S22 140584A8F: before combat power and rate caps.
	this->CalcCombatPower(lpObj, Strength, Dexterity, Vitality, Leadership);

	// dump 14057C120 (after the combat power): CalcCharacter.ini [OptionLimit] caps of the rates
	if (lpObj->m_CriticalDamage > g_ConfigRead.calc.MaxCriticalDamageRate) // obj+2684
	{
		lpObj->m_CriticalDamage = g_ConfigRead.calc.MaxCriticalDamageRate;
	}

	if (lpObj->m_ExcelentDamage > g_ConfigRead.calc.MaxExcellentDamageRate) // obj+2688
	{
		lpObj->m_ExcelentDamage = g_ConfigRead.calc.MaxExcellentDamageRate;
	}

	if (lpObj->DamageReflect > g_ConfigRead.calc.ReflectDamage) // byte obj+272
	{
		lpObj->DamageReflect = (BYTE)g_ConfigRead.calc.ReflectDamage;
	}

	if (lpObj->DamageMinus > g_ConfigRead.calc.MaxDamageDecreaseRate) // byte obj+264
	{
		lpObj->DamageMinus = (BYTE)g_ConfigRead.calc.MaxDamageDecreaseRate;
	}

	if (lpObj->iShield > (lpObj->iMaxShield + lpObj->iAddShield))
	{
		lpObj->iShield = lpObj->iMaxShield + lpObj->iAddShield;
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
	}

	// S22 140584C4B..140584C94: clamp current HP after the complete option phase.
	if (lpObj->Life > (lpObj->MaxLife + lpObj->AddLife))
	{
		lpObj->Life = lpObj->MaxLife + lpObj->AddLife;
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
	}

	gObjSetBP(lpObj->m_Index); // S22 140584C99..140584C9C: rebuild AG after the current stat/options phase.

	g_VipSystem.CalcCharacterExtGauge(lpObj); // VIPSystem.xml CharExtRules life / mana / SD / AG (dump 140584CA1)
	g_BuffEffect.SetRateEffect(lpObj);		  // dump 140584F02 (140307D50): max life / attack speed reductions of the buffs (EffectType 81 / 84)

	int nEffectValue = 0;
	int iTotalMaxShield = lpObj->iMaxShield + lpObj->iAddShield;
	int iTotalMaxMana = lpObj->MaxMana + lpObj->AddMana;
	int iTotalMaxLife = lpObj->MaxLife + lpObj->AddLife;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ACHERON_FIRE, &nEffectValue, 0))
	{
		iTotalMaxShield /= 2.0;
		lpObj->iAddShield -= iTotalMaxShield;

		if (lpObj->iShield > (lpObj->iMaxShield + lpObj->iAddShield))
		{
			lpObj->iShield = lpObj->iMaxShield + lpObj->iAddShield;
			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}
	}

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ACHERON_FROST, &nEffectValue, 0))
	{
		iTotalMaxMana /= 2.0;
		lpObj->AddMana -= iTotalMaxMana;

		if ((lpObj->MaxMana + lpObj->AddMana) < lpObj->Mana)
		{
			lpObj->Mana = lpObj->MaxMana + lpObj->AddMana;
			GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		}
	}

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ACHERON_BIND, &nEffectValue, 0))
	{
		iTotalMaxLife /= 2.0;
		lpObj->AddLife -= iTotalMaxLife;

		if ((lpObj->MaxLife + lpObj->AddLife) < lpObj->Life)
		{
			lpObj->Life = lpObj->MaxLife + lpObj->AddLife;
			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}
	}

	g_StatSpec.SendOptionList(lpObj); // dump 140584F53, before the max life
	GSProtocol.GCReFillSend(lpObj->m_Index, iTotalMaxLife, 0xFE, 0, iTotalMaxShield);
	GSProtocol.GCManaSend(lpObj->m_Index, iTotalMaxMana, 0xFE, 0, lpObj->MaxBP + lpObj->AddBP);

	// not in the dump: life and SD are cut to a lower maximum above, mana and AG stayed over it until they were spent
	if (lpObj->Mana > (lpObj->MaxMana + lpObj->AddMana) || lpObj->BP > (lpObj->MaxBP + lpObj->AddBP))
	{
		lpObj->Mana = min(lpObj->Mana, lpObj->MaxMana + lpObj->AddMana);
		lpObj->BP = min(lpObj->BP, lpObj->MaxBP + lpObj->AddBP);
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
	}

	GSProtocol.GCSendAttackSpeed(lpObj->m_Index);
	g_CharacterStatInfo.GCStatInfoSend(lpObj->m_Index);	   // dump 14061AF80
	g_CharacterStatInfo.GCCombatPowerSend(lpObj->m_Index); // dump 14060B3E0

	this->CalcElemental(lpObj); // dump 14057C120 tail -> 1405891D0
}

void CObjCalCharacter::CalcSetItemStat(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for ( int i=0;i<INVETORY_WEAR_SIZE;i++)
	{
		if ( lpObj->pInventory[i].IsSetItem() && lpObj->pInventory[i].m_IsValidItem && lpObj->pInventory[i].m_Durability != 0.0f )
		{
			int AddStatType = lpObj->pInventory[i].GetAddStatType();

			// dump 1405850B0: the ancient stats 170..174 (5 command, 6 all of them)
			int iAddLeadership = 0;

			if ( AddStatType == 1 || AddStatType == 6 )
			{
				lpObj->pInventory[i].SetItemPlusSpecialStat(&lpObj->AddStrength, 170);
			}

			if ( AddStatType == 2 || AddStatType == 6 )
			{
				EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
				lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
				lpObj->pInventory[i].SetItemPlusSpecialStat(&lpObj->AddDexterity, 171);
				LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			}

			if ( AddStatType == 3 || AddStatType == 6 )
			{
				lpObj->pInventory[i].SetItemPlusSpecialStat(&lpObj->AddEnergy, 172);
			}

			if ( AddStatType == 4 || AddStatType == 6 )
			{
				lpObj->pInventory[i].SetItemPlusSpecialStat(&lpObj->AddVitality, 173);
			}

			if ( AddStatType == 5 || AddStatType == 6 )
			{
				lpObj->pInventory[i].SetItemPlusSpecialStat(&iAddLeadership, 174);
				lpObj->AddLeadership += iAddLeadership;
			}
		}
	}
}



// dump 140585350: set index / item count tables; legendary items set bLegendary and the legendary weapons in the hands do not count
void CObjCalCharacter::GetSetItemOption(LPOBJ lpObj, LPWORD pSetOptionTable, LPWORD pSetOptionCountTable, int * pSetOptionCount, bool * pbLegendary)
{
	*pSetOptionCount = 0;
	*pbLegendary = false;
	int RightSetOptionIndex = -1;
	int RightRingSetOptionIndex = -1;

	for ( int i=0;i<INVETORY_WEAR_SIZE;i++)
	{
		//1.01.00 fix
		if (lpObj->pInventory[i].m_Durability <= 0.0)
		{
			continue;
		}

		int iSetItemType = lpObj->pInventory[i].IsSetItem();

		if ( iSetItemType )
		{
			if ( lpObj->pInventory[i].m_IsValidItem )
			{
				int iSetItemOption = gSetItemOption.GetOptionTableIndex(lpObj->pInventory[i].m_Type, iSetItemType );

				if ( iSetItemOption != -1 )
				{
					if ( i == 0 )
					{
						RightSetOptionIndex = iSetItemOption;
					}
					else if ( i == 1  )
					{
						if (  RightSetOptionIndex == iSetItemOption )
						{
							if ( lpObj->pInventory[0].GetWeaponType() == lpObj->pInventory[1].GetWeaponType() && lpObj->pInventory[0].IsSetItem() )
							{
								continue;
							}
						}
					}

					if ( i == 10 )
					{
						RightRingSetOptionIndex = iSetItemOption;
					}
					else if ( i == 11   )
					{
						if ( lpObj->pInventory[10].m_Type == lpObj->pInventory[11].m_Type && lpObj->pInventory[10].IsSetItem() )
						{
							continue;
						}
					}

					if (g_LegendaryItem.IsLegendaryItem(lpObj->pInventory[i].m_Type) == true)
					{
						*pbLegendary = true;

						if (i < 2)
						{
							continue;
						}
					}

					BOOL bFound = FALSE;

					for ( int n=0;n<*pSetOptionCount;n++)
					{
						if ( pSetOptionTable[n] == iSetItemOption )
						{
							pSetOptionCountTable[n]++;
							bFound = TRUE;

							break;
						}
					}

					if ( bFound == FALSE )
					{
						pSetOptionTable[*pSetOptionCount] = iSetItemOption;
						pSetOptionCountTable[*pSetOptionCount]++;

						*pSetOptionCount += 1;
					}
				}
			}
		}
	}
}
void CObjCalCharacter::CalcSetItemOption(LPOBJ lpObj)
{
	WORD SetOptionTable[INVETORY_WEAR_SIZE];
	WORD SetOptionCountTable[INVETORY_WEAR_SIZE];
	int SetOptionCount = 0;
	bool bLegendary = false;
	int op1;
	int op2;
	int opvalue1;
	int opvalue2;
	int op[FULL_OPTION_TABLE_SIZE];
	int opvalue[FULL_OPTION_TABLE_SIZE];

	memset(SetOptionTable, 0, sizeof(SetOptionTable));
	memset(SetOptionCountTable, 0, sizeof(SetOptionCountTable));
	this->GetSetItemOption(lpObj, SetOptionTable, SetOptionCountTable, &SetOptionCount, &bLegendary);

	for (int pass = 0; pass < 2; pass++)	// stat options first (dump 140585530), then the others
	{
		for ( int optioncount=0;optioncount<SetOptionCount;optioncount++)
		{
			int OptionTableIndex = SetOptionTable[optioncount];
			int OptionTableCount = SetOptionCountTable[optioncount];

			if ( OptionTableCount < 2 )
			{
				continue;
			}

			for ( int tablecnt=0;tablecnt<(OptionTableCount-1);tablecnt++)
			{
				if ( gSetItemOption.GetSetOption(lpObj->m_Index, OptionTableIndex, tablecnt,
					op1, op2, opvalue1, opvalue2, lpObj->Class, lpObj->m_PlayerData->ChangeUP) )
				{
					this->ApplySetItemOption(lpObj, pass, op1, opvalue1);
					this->ApplySetItemOption(lpObj, pass, op2, opvalue2);
				}
			}

			if ( gSetItemOption.GetMaxSetOptionCount(OptionTableIndex) < OptionTableCount )
			{
				lpObj->m_PlayerData->IsFullSetItem = true;

				gSetItemOption.GetFullSetOption(lpObj->m_Index, OptionTableIndex, op, opvalue, lpObj->Class, lpObj->m_PlayerData->ChangeUP);

				for (int n = 0; n < FULL_OPTION_TABLE_SIZE; n++)
				{
					this->ApplySetItemOption(lpObj, pass, op[n], opvalue[n]);
				}
			}
		}

		// full set with the legendary weapons of LegendaryItemSetType.xml in the hands: LegendaryOptIdx options
		if (bLegendary == false || lpObj->m_PlayerData->IsFullSetItem == false)
		{
			continue;
		}

		for ( int optioncount=0;optioncount<SetOptionCount;optioncount++)
		{
			int OptionTableIndex = SetOptionTable[optioncount];

			if ( SetOptionCountTable[optioncount] < 2 || g_LegendaryItem.IsSetWeaponEquipped(lpObj, OptionTableIndex) == false )
			{
				continue;
			}

			gSetItemOption.GetLegendarySetOption(lpObj->m_Index, OptionTableIndex, op, opvalue, lpObj->Class, lpObj->m_PlayerData->ChangeUP);

			for (int n = 0; n < LEGENDARY_OPTION_TABLE_SIZE; n++)
			{
				this->ApplySetItemOption(lpObj, pass, op[n], opvalue[n]);
			}
		}
	}
}

void CObjCalCharacter::ApplySetItemOption(LPOBJ lpObj, int iPass, int option, int ivalue)
{
	if (iPass == 0)
	{
		this->SetItemStatPlusSpecial(lpObj, option, ivalue);
	}
	else
	{
		this->SetItemPlusSpecial(lpObj, option, ivalue);
	}
}

// dump 140586030: the stat set options
void CObjCalCharacter::SetItemStatPlusSpecial(LPOBJ lpObj, int option, int ivalue)
{
	if (lpObj->Type != OBJ_USER || option == -1)
	{
		return;
	}

	switch (option)
	{
		case AT_SET_OPTION_STRENGTH:
		case 287:
			lpObj->AddStrength += ivalue;
			break;
		case AT_SET_OPTION_DEXTERITY:
		case 288:
			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->AddDexterity += ivalue;
			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			break;
		case AT_SET_OPTION_ENERGY:
		case 289:
			lpObj->AddEnergy += ivalue;
			break;
		case AT_SET_OPTION_VITALITY:
			lpObj->AddVitality += ivalue;
			break;
		case AT_SET_OPTION_LEADERSHIP:
			lpObj->AddLeadership += ivalue;
			break;
		case AT_SET_OPTION_ALL_STATS:	// set in SetItemPlusSpecial by the dump, here before the stats are used
		case 290:
			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->AddDexterity += ivalue;
			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->AddStrength += ivalue;
			lpObj->AddEnergy += ivalue;
			lpObj->AddVitality += ivalue;
			lpObj->AddLeadership += ivalue;
			break;
	}
}

// CObjCalCharacter::SetItemPlusSpecial (dump 1405861E0)
void CObjCalCharacter::SetItemPlusSpecial(LPOBJ lpObj, int option, int ivalue)
{
	if (option == -1)
	{
		return;
	}

	if (ivalue == 0)
	{
		g_Log.Add("Error iValue == 0, option %d", option);
		return;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;

	switch (option)
	{
		case AT_SET_OPTION_MIN_ATTACK: lpData->SetOpAddMinAttackDamage += ivalue; break;
		case AT_SET_OPTION_MAX_ATTACK: lpData->SetOpAddMaxAttackDamage += ivalue; break;
		case AT_SET_OPTION_MAGIC_RATE: lpData->SetOpAddMagicPower += ivalue; break;
		case AT_SET_OPTION_DAMAGE: case 280: lpData->SetOpAddDamage += ivalue; break;
		case AT_SET_OPTION_ATTACK_RATE: lpData->SetOpImproveSuccessAttackRate += ivalue; break;
		case AT_SET_OPTION_DEFENSE: lpData->SetOpAddDefence += ivalue; break;
		case AT_SET_OPTION_MAX_LIFE: case 285: lpObj->AddLife += ivalue; break;
		case AT_SET_OPTION_MAX_MANA: lpObj->AddMana += ivalue; break;
		case AT_SET_OPTION_MAX_AG: lpObj->AddBP += ivalue; break;
		case AT_SET_OPTION_AG_VALUE: lpData->SetOpIncAGValue += ivalue; break;
		case AT_SET_OPTION_CRITICAL_RATE: lpData->SetOpAddCriticalDamageSuccessRate += ivalue; break;
		case AT_SET_OPTION_CRITICAL_DAMAGE: case 284: lpData->SetOpAddCriticalDamage += ivalue; break;
		case AT_SET_OPTION_EXCELLENT_RATE: lpData->SetOpAddExDamageSuccessRate += ivalue; break;
		case AT_SET_OPTION_EXCELLENT_DAMAGE: case 283: lpData->SetOpAddExDamage += ivalue; break;
		case AT_SET_OPTION_SKILL_DAMAGE: case 286: lpData->SetOpAddSkillAttack += ivalue; break;
		case AT_SET_OPTION_4TH_SKILL_DAMAGE: lpData->m_wSet4thSkillDamage += ivalue; break;	// dump 1405861E0 (PlayerData+43014)
		case AT_SET_OPTION_5TH_SKILL_DAMAGE: lpData->m_wSet5thSkillDamage += ivalue; break;	// PlayerData+43016
		case AT_SET_OPTION_DOUBLE_DAMAGE: lpData->SetOpDoubleDamage += ivalue; break;
		case AT_SET_OPTION_IGNORE_DEFENSE: lpData->SetOpIgnoreDefense += ivalue; break;
		case AT_SET_OPTION_SHIELD_DEFENSE: lpData->SetOpImproveSheldDefence += ivalue; break;
		case AT_SET_OPTION_TWO_HAND_SWORD_DAMAGE: lpData->SetOpTwoHandSwordImproveDamage += ivalue; break;
		case AT_SET_OPTION_DEFENSE_2: case 282: lpData->m_wSetOpAddDefense2 += ivalue; break;
		case AT_SET_OPTION_ATTACK: lpData->SetOpAddAttackDamage += ivalue; break;
		case AT_SET_OPTION_MAGIC: case 281: lpData->m_wSetOpAddMagic += ivalue; break;
		case AT_SET_OPTION_SKILL_ATTACK_BUFF: lpData->m_btSetSkillAttackAdd += ivalue; break;
		case AT_SET_OPTION_SKILL_DEFENSE_BUFF: lpData->m_btSetSkillDefenseAdd += ivalue; break;
		case AT_SET_OPTION_SKILL_BLESS_BUFF: lpData->m_btSetSkillBlessAdd += ivalue; break;
		case AT_SET_OPTION_TRIPLE_DAMAGE: lpData->m_btSetOpTripleDamage += ivalue; break;
		case AT_SET_OPTION_MAGIC_CURSE: case 291: lpData->m_wSetOpAddMagicCurse += ivalue; break;
		case AT_SET_OPTION_DAMAGE_DECREASE: lpObj->m_iDamageDecrease += ivalue; break;	// dump 1405861E0 case 292
		case 293: lpData->m_wSetOpAddElementalDefense += ivalue; break;	// dump 1405861E0: elemental defense (PlayerData+43006)
		case AT_SET_OPTION_SOLID_PROTECTION_ATTACK: case 302: lpData->m_wSetSolidProtectionAttack += ivalue; break;
		case AT_SET_OPTION_SOLID_PROTECTION_LIFE: lpData->m_wSetSolidProtectionLife += ivalue; break;
		case AT_SET_OPTION_SOLID_PROTECTION_DEFENSE: lpData->m_wSetSolidProtectionDefense += ivalue; break;
		case AT_SET_OPTION_EXTRA_CRITICAL_RATE: lpData->m_wSetExtraCriticalRate += ivalue / 100; break;
		case AT_SET_OPTION_EXTRA_EXCELLENT_RATE: lpData->m_wSetExtraExcellentRate += ivalue / 100; break;
		case AT_SET_OPTION_EXTRA_DOUBLE_RATE: lpData->m_wSetExtraDoubleRate += ivalue / 100; break;
		case AT_SET_OPTION_EXTRA_ADDITIONAL_RATE: lpData->m_wSetExtraAdditionalRate += ivalue / 100; break;
		case AT_SET_OPTION_HEAL: lpData->m_wSetHealAdd = ivalue; break;
		case AT_SET_OPTION_PARTY_HEAL: lpData->m_wSetPartyHealAdd += ivalue; break;
		case AT_SET_OPTION_EXTRA_ATTACK: lpData->m_wSetExtraAttack += ivalue; break;
		case AT_SET_OPTION_EXTRA_DEFENSE: lpData->m_wSetExtraDefense += ivalue; break;
		case AT_SET_OPTION_ELEMENTAL_BUFF: lpData->m_wSetElementalBuffAdd += ivalue; break;	// dump 1405861E0 (PlayerData+43032)
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1405868C0: set item option totals applied after the items of CalcCharacter
// S22 IGC.GameServer_R_dump.exe sub_1405868C0; the base already includes the final vitality/energy (14057D02C..14057D0FD).
// Do not add the legacy stat-to-gauge contribution again.
void CObjCalCharacter::SetItemApply(LPOBJ lpObj)
{
	lpObj->m_AttackDamageMinLeft += lpObj->m_PlayerData->SetOpAddAttackDamage;
	lpObj->m_AttackDamageMaxLeft += lpObj->m_PlayerData->SetOpAddAttackDamage;
	lpObj->m_AttackDamageMinRight += lpObj->m_PlayerData->SetOpAddAttackDamage;
	lpObj->m_AttackDamageMaxRight += lpObj->m_PlayerData->SetOpAddAttackDamage;

	lpObj->m_AttackDamageMinLeft += lpObj->m_PlayerData->SetOpAddMinAttackDamage;
	lpObj->m_AttackDamageMinRight += lpObj->m_PlayerData->SetOpAddMinAttackDamage;

	lpObj->m_AttackDamageMaxLeft += lpObj->m_PlayerData->SetOpAddMaxAttackDamage;
	lpObj->m_AttackDamageMaxRight += lpObj->m_PlayerData->SetOpAddMaxAttackDamage;

	lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * lpObj->m_PlayerData->SetOpAddMagicPower / 100;
	lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * lpObj->m_PlayerData->SetOpAddMagicPower / 100;

	// S22 (dump 1405868C0): wizardry, wizardry and curse
	lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_wSetOpAddMagic + lpObj->m_PlayerData->m_wSetOpAddMagicCurse;
	lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_wSetOpAddMagic + lpObj->m_PlayerData->m_wSetOpAddMagicCurse;
	lpObj->m_CurseDamageMin += lpObj->m_PlayerData->m_wSetOpAddMagicCurse;
	lpObj->m_CurseDamageMax += lpObj->m_PlayerData->m_wSetOpAddMagicCurse;

	lpObj->m_CriticalDamage += lpObj->m_PlayerData->SetOpAddCriticalDamageSuccessRate;
	lpObj->m_ExcelentDamage += lpObj->m_PlayerData->SetOpAddExDamageSuccessRate;

	if (lpObj->pInventory[10].IsSetItem())
	{
		lpObj->pInventory[10].PlusSpecialSetRing((LPBYTE)lpObj->m_AddResistance);
	}

	if (lpObj->pInventory[11].IsSetItem())
	{
		lpObj->pInventory[11].PlusSpecialSetRing((LPBYTE)lpObj->m_AddResistance);
	}

	if (lpObj->pInventory[9].IsSetItem())
	{
		lpObj->pInventory[9].PlusSpecialSetRing((LPBYTE)lpObj->m_AddResistance);
	}

	if (lpObj->m_PlayerData->SetOpTwoHandSwordImproveDamage)
	{
		if (!lpObj->pInventory[1].IsItem() && !lpObj->pInventory[0].IsItem())
		{
			lpObj->m_PlayerData->SetOpTwoHandSwordImproveDamage = 0;
		}

		if (lpObj->pInventory[1].IsItem() && lpObj->pInventory[1].m_TwoHand == FALSE)
		{
			lpObj->m_PlayerData->SetOpTwoHandSwordImproveDamage = 0;
		}

		if (lpObj->pInventory[0].IsItem() && lpObj->pInventory[0].m_TwoHand == FALSE)
		{
			lpObj->m_PlayerData->SetOpTwoHandSwordImproveDamage = 0;
		}
	}

	if ((lpObj->MaxMana + lpObj->AddMana) < lpObj->Mana)
	{
		lpObj->Mana = lpObj->MaxMana + lpObj->AddMana;
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
	}

	lpObj->m_Defense += lpObj->m_PlayerData->SetOpAddDefence * 10 / 20;
	lpObj->m_Defense += lpObj->m_Defense * lpObj->m_PlayerData->SetOpAddDefenceRate / 100;

	// dump 140586C48: the shield protection rate (PlayerData+42998, set options and socket options) is capped by CalcCharacter.ini
	// [OptionLimit] MaxShieldProtectionIncreaseRate and adds that percent of the shield defense (CItem+0x1C, 140586CDB), not of the
	// whole defense
	if (lpObj->m_PlayerData->SetOpImproveSheldDefence > g_ConfigRead.calc.MaxShieldProtectionIncreaseRate) // unsigned compare, 140586C57 jbe
	{
		lpObj->m_PlayerData->SetOpImproveSheldDefence = g_ConfigRead.calc.MaxShieldProtectionIncreaseRate;
	}

	if (lpObj->pInventory[1].m_Type >= ITEMGET(6, 0) && lpObj->pInventory[1].m_Type < ITEMGET(7, 0))
	{
		lpObj->m_Defense += lpObj->m_PlayerData->SetOpImproveSheldDefence * lpObj->pInventory[1].m_Defense / 100;
	}
}

// S22 - dump 1405891D0 (end of CalcCharacter): elemental attack / defense / attack rate / defense rate of a player, PvM in the
// m_iPentagram* fields shared with the monsters and PvP in the *PvP ones, plus the elemental critical rate (n/10000)
void CObjCalCharacter::CalcElemental(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PENTAGRAM_OPTION * lpOpt = &lpObj->m_PlayerData->m_PentagramOptions;
	CItem * lpPentagram = &lpObj->pInventory[236];
	bool bPentagram = lpPentagram->IsItem() == TRUE && lpPentagram->m_IsValidItem == true && g_PentagramSystem.IsPentagramItem(lpPentagram) == true;
	int iValue = 0;

	// pentagram attack (buff 376 x1.1, buffs 396 / 398) and the "pentagram damage" options
	int iItemMin = 0;
	int iItemMax = 0;

	if (bPentagram == true)
	{
		iItemMin = lpPentagram->m_DamageMin;
		iItemMax = lpPentagram->m_DamageMax;

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EXCLUSIVE_EQUIPMENT_ADDITIONAL_EFFECT_PENTAGRAM) == TRUE)
		{
			iItemMin = (int)(iItemMin * 0.1 + iItemMin);
			iItemMax = (int)(iItemMax * 0.1 + iItemMax);
		}

		// dump 1405892AA..1405892DE: with each of the buffs 396 / 398 it adds gObjGetTotalValueOfEffect(124), the sum of both, so with
		// both active it counted them twice (defect of the original); the value of each buff is added once here (same for 397 / 399)
		if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ELEMENTAL_ATTACK_POWER_INCREASE, &iValue, 0) == TRUE) { iItemMin += iValue; iItemMax += iValue; }
		iValue = 0;
		if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ELEMENTAL_ATTACK_POWER_ENHANCEMENT_SKILL, &iValue, 0) == TRUE) { iItemMin += iValue; iItemMax += iValue; }
	}

	static const int s_DamagePlus10[3] = { 2, 21, 62 };	// Increase Pentagram DMG +10%
	static const int s_DamagePlus5[3] = { 1, 34, 61 };	// Pentagram DMG and DEF +5%

	for (int i = 0; i < 3; i++)
	{
		if (g_PentagramSystem.IsOptionActive(lpObj, s_DamagePlus10[i]) == true) { iItemMin = (int)(iItemMin * 0.1 + iItemMin); iItemMax = (int)(iItemMax * 0.1 + iItemMax); }
	}

	for (int i = 0; i < 3; i++)
	{
		if (g_PentagramSystem.IsOptionActive(lpObj, s_DamagePlus5[i]) == true) { iItemMin = (int)(iItemMin * 0.05 + iItemMin); iItemMax = (int)(iItemMax * 0.05 + iItemMax); }
	}

	// elemental critical rate: options 23 / 64 (+5 %), 4 / 24 / 65 (+10 %), 25 / 66 (+25 %), extended option 55
	static const int s_CriticalOption[7] = { 23, 64, 4, 24, 65, 25, 66 };
	static const int s_CriticalRate[7] = { 500, 500, 1000, 1000, 1000, 2500, 2500 };
	lpObj->m_iPentagramCriticalRate = 0;
	lpObj->m_iPentagramExcellentRate = 0;

	for (int i = 0; i < 7; i++)
	{
		if (g_PentagramSystem.IsOptionActive(lpObj, s_CriticalOption[i]) == true)
		{
			lpObj->m_iPentagramCriticalRate += s_CriticalRate[i];
		}
	}

	lpObj->m_iPentagramCriticalRate = (int)((float)lpObj->m_iPentagramCriticalRate + g_ExtendedOptionSystem.GetValue(lpObj, EXTOPT_ELEMENTAL_CRITICAL_RATE));

	// dump 14058956C..1405895C9: the stats of 1406A13C0 type 3 (base + master passive, then added), as in CalcCharacter
	int iStrength = g_CharacterStatInfo.GetAddStat(lpObj, 0, 3);
	int iDexterity = g_CharacterStatInfo.GetAddStat(lpObj, 1, 3);
	int iVitality = g_CharacterStatInfo.GetAddStat(lpObj, 2, 3);
	int iEnergy = g_CharacterStatInfo.GetAddStat(lpObj, 3, 3);
	int iCommand = g_CharacterStatInfo.GetAddStat(lpObj, 4, 3);
	int iMin = 0;
	int iMax = 0;

	this->m_Lua.Generic_Call("ElementalDamageCalc", "iiiiiiii>ii", lpObj->Class, iStrength, iDexterity, iVitality, iEnergy, iCommand, iItemMin, iItemMax, &iMin, &iMax);

	int iMinPvM = iMin + lpOpt->m_Errtel[ERRTEL_ANGER][0].iValue;
	int iMaxPvM = iMax + lpOpt->m_Errtel[ERRTEL_ANGER][0].iValue;
	int iMinPvP = iMinPvM;
	int iMaxPvP = iMaxPvM;

	// Anger rank 3 / Integrity rank 3: option 1 PvP, option 2 PvM
	for (int n = 0; n < 2; n++)
	{
		PENTAGRAM_ERRTEL_RANK * lpRank = (n == 0) ? &lpOpt->m_Errtel[ERRTEL_ANGER][2] : &lpOpt->m_Errtel[ERRTEL_INTEGRITY][2];

		if (lpRank->iOptionNum == 1) { iMinPvP += lpRank->iValue; iMaxPvP += lpRank->iValue; }
		else if (lpRank->iOptionNum == 2) { iMinPvM += lpRank->iValue; iMaxPvM += lpRank->iValue; }
	}

	if (lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iOptionNum == 1 || lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iOptionNum == 5)
	{
		iValue = lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iValue;
		iMinPvM += iValue; iMaxPvM += iValue; iMinPvP += iValue; iMaxPvP += iValue;
	}

	// CalcCharacter.ini [Custom] ErrtelRank45OptionDecimal (dump 140589791): Anger rank 4 (option 1 PvP, 2 PvM) and rank 5 option 1
	// as flat values here; without it they are percents of GetElementalDamage
	if (g_ConfigRead.calc.ErrtelRank45OptionDecimal == true)
	{
		PENTAGRAM_ERRTEL_RANK * lpRank = &lpOpt->m_Errtel[ERRTEL_ANGER][3];

		if (lpRank->iOptionNum == 1) { iMinPvP += lpRank->iValue; iMaxPvP += lpRank->iValue; }
		else if (lpRank->iOptionNum == 2) { iMinPvM += lpRank->iValue; iMaxPvM += lpRank->iValue; }

		lpRank = &lpOpt->m_Errtel[ERRTEL_ANGER][4];

		if (lpRank->iOptionNum == 1)
		{
			iMinPvM += lpRank->iValue; iMaxPvM += lpRank->iValue; iMinPvP += lpRank->iValue; iMaxPvP += lpRank->iValue;
		}
	}

	// 4th wing elemental options 0 / 3, guardian, errtel sets 0 / 5, ability card 48, wing core options 11 / 15
	iValue = g_PentagramMixSystem.GetWingOptionValue(lpObj, PENTAGRAM_WING_OPT_DAMAGE) + g_PentagramMixSystem.GetWingOptionValue(lpObj, PENTAGRAM_WING_OPT_DAMAGE_2) +
		g_ItemOptionTypeMng.GetGuardianOptionValue(lpObj, GUARDIAN_VALUE_OPTION, GUARDIAN_OPT_ELEMENTAL_DAMAGE) +
		lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ELEMENTAL_ATTACK] + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ELEMENTAL_DAMAGE];
	iMinPvM += iValue; iMaxPvM += iValue; iMinPvP += iValue; iMaxPvP += iValue;

	float fCard = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_ELEMENTAL_ATTACK);
	iMinPvM = (int)((float)iMinPvM + fCard); iMaxPvM = (int)((float)iMaxPvM + fCard); iMinPvP = (int)((float)iMinPvP + fCard); iMaxPvP = (int)((float)iMaxPvP + fCard);

	iValue = g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_ELEMENTAL_ATTACK) + g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_ELEMENTAL_ATTACK_2);
	lpObj->m_iPentagramAttackMin = iMinPvM + iValue;
	lpObj->m_iPentagramAttackMax = iMaxPvM + iValue;
	lpObj->m_iPentagramAttackMinPvP = iMinPvP + iValue;
	lpObj->m_iPentagramAttackMaxPvP = iMaxPvP + iValue;

	// elemental defense
	int iItemDefense = 0;

	if (bPentagram == true)
	{
		iItemDefense = lpPentagram->m_Defense;

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EXCLUSIVE_EQUIPMENT_ADDITIONAL_EFFECT_PENTAGRAM) == TRUE)
		{
			iItemDefense = (int)(iItemDefense * 0.1 + iItemDefense);
		}

		iValue = 0;
		if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ELEMENTAL_DEFENSE_INCREASE, &iValue, 0) == TRUE) iItemDefense += iValue;
		iValue = 0;
		if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ELEMENTAL_DEFENSE_ENHANCEMENT_SKILL, &iValue, 0) == TRUE) iItemDefense += iValue;
	}

	static const int s_DefensePlus10[3] = { 3, 22, 63 };	// Increase Pentagram DEF +10%

	for (int i = 0; i < 3; i++)
	{
		if (g_PentagramSystem.IsOptionActive(lpObj, s_DefensePlus10[i]) == true) iItemDefense = (int)(iItemDefense * 0.1 + iItemDefense);
	}

	for (int i = 0; i < 3; i++)
	{
		if (g_PentagramSystem.IsOptionActive(lpObj, s_DamagePlus5[i]) == true) iItemDefense = (int)(iItemDefense * 0.05 + iItemDefense);
	}

	int iDefense = 0;
	this->m_Lua.Generic_Call("ElementalDefenseCalc", "iiiiii>i", lpObj->Class, iStrength, iDexterity, iVitality, iEnergy, this->IsSpecialBuff(lpObj, true), &iDefense);

	iDefense += iItemDefense + lpObj->m_PlayerData->m_wSetOpAddElementalDefense +
		lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ELEMENTAL_DEFENSE] + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ELEMENTAL_BASE_DEFENSE];
	iDefense = (int)((float)iDefense + lpObj->m_PlayerData->m_MPSkillOpt.fMpsElementalDefense);	// Elemental DEF Increase 746
	iDefense += lpOpt->m_Errtel[ERRTEL_BLESSING][0].iValue;
	iDefense = (int)((float)iDefense + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_PENTAGRAM_DEFENSE));
	iDefense += g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_ELEMENTAL_DEFENSE) + g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_ELEMENTAL_DEFENSE_2);

	if (g_PentagramSystem.IsOptionActive(lpObj, 5) == true && lpOpt->m_Errtel[ERRTEL_BLESSING][0].iValue > 0)	// Blessing rank 1 option +35
	{
		iDefense += 35;
	}

	int iDefensePvM = iDefense;
	int iDefensePvP = iDefense;

	// Blessing rank 3 / Divinity rank 3: option 1 PvP, option 2 PvM
	for (int n = 0; n < 2; n++)
	{
		PENTAGRAM_ERRTEL_RANK * lpRank = (n == 0) ? &lpOpt->m_Errtel[ERRTEL_BLESSING][2] : &lpOpt->m_Errtel[ERRTEL_DIVINITY][2];

		if (lpRank->iOptionNum == 1) iDefensePvP += lpRank->iValue;
		else if (lpRank->iOptionNum == 2) iDefensePvM += lpRank->iValue;
	}

	if (lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iOptionNum == 2 || lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iOptionNum == 6)
	{
		iDefensePvM += lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iValue;
		iDefensePvP += lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iValue;
	}

	// 4th wing elemental options 16 / 4, earrings (special option 83), guardian
	iValue = g_PentagramMixSystem.GetWingOptionValue(lpObj, PENTAGRAM_WING_OPT_MAIN) + g_PentagramMixSystem.GetWingOptionValue(lpObj, PENTAGRAM_WING_OPT_DEFENSE_2) +
		g_ItemOptionTypeMng.GetGuardianOptionValue(lpObj, GUARDIAN_VALUE_OPTION, GUARDIAN_OPT_ELEMENTAL_DEFENSE);

	for (int iSlot = 237; iSlot <= 238; iSlot++)	// dump 1406B9770
	{
		CItem * lpEarring = &lpObj->pInventory[iSlot];

		if (lpEarring->IsItem() == TRUE && lpEarring->m_IsValidItem == true)
		{
			int iEarring = lpEarring->m_Defense;
			lpEarring->PlusSpecial(&iEarring, 83);
			iValue += iEarring;
		}
	}

	iDefensePvM += iValue;
	iDefensePvP += iValue;

	// legendary fairy shield: its elemental defense and the base option percent
	CItem * lpShield = &lpObj->pInventory[1];

	if (lpShield->IsItem() == TRUE && (GetItemKindA(lpShield->m_Type) == 27 || GetItemKindA(lpShield->m_Type) == 48))
	{
		int iShield = lpShield->m_IsValidItem == true ? g_PentagramSystem.GetItemElementalDefense(lpShield) : 0;

		iDefensePvM += iShield;
		iDefensePvP += iShield;

		if (lpObj->m_PlayerData->m_wLegendaryElementalDefense > 0)
		{
			iDefensePvM += iDefensePvM * lpObj->m_PlayerData->m_wLegendaryElementalDefense / 100;
			iDefensePvP += iDefensePvP * lpObj->m_PlayerData->m_wLegendaryElementalDefense / 100;
		}
	}

	// ridden Divine Horse (20,247) with durability (dump 14058A154): FormulaData PetItem 6 (pet level) percent, plus Character 53
	// (shield level, level, drop level) with a mastery / legendary shield (KindA 18 / 47, KindB 15), of the defense, at most PetItem 25, to both
	if (lpObj->m_btDarkHorsePos != 0)
	{
		CItem * lpHorse = &lpObj->pInventory[lpObj->m_btDarkHorsePos];

		if (lpHorse->m_JewelOfHarmonyOption == 1 && lpHorse->m_Type == ITEMGET(20,247) && lpHorse->m_Durability > 0.0f)
		{
			double dArgs[3] = { (double)lpHorse->m_PetItem_Level, (double)lpHorse->m_PetItem_Level, 0.0 };
			double dValue = 0.0;

			g_FormulaData.GetValue(FORMULA_TYPE_PET_ITEM, 6, dArgs, 2, dValue);

			int iPercent = (int)dValue;
			CItem * lpShield = &lpObj->pInventory[1];
			int iKindA = GetItemKindA(lpShield->m_Type);

			if ((iKindA == ITEM_KIND_A_MASTERY_SHIELD || iKindA == ITEM_KIND_A_LEGENDARY_SHIELD) && GetItemKindB(lpShield->m_Type) == ITEM_KIND_B_SHIELD)
			{
				dArgs[0] = lpShield->m_Level;
				dArgs[1] = lpShield->m_Level;
				dArgs[2] = ItemAttribute[lpShield->m_Type].Level;
				dValue = 0.0;

				g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 53, dArgs, 3, dValue);
				iPercent = (int)(dValue + (double)iPercent);
			}

			int iBonus = lpObj->m_Defense * iPercent / 100;

			dValue = 0.0;
			g_FormulaData.GetValue(FORMULA_TYPE_PET_ITEM, 25, dArgs, 0, dValue);

			if (iBonus > (int)dValue)
			{
				iBonus = (int)dValue;
			}

			iDefensePvM += iBonus;
			iDefensePvP += iBonus;
		}
	}

	lpObj->m_iPentagramDefense = iDefensePvM;
	lpObj->m_iPentagramDefensePvP = iDefensePvP;

	// elemental attack rate
	int iRateMvP = 0;
	int iRatePvP = 0;
	this->m_Lua.Generic_Call("ElementalAttackRateCalc_MvP", "iiiiiiii>i", lpObj->Class, lpObj->Level, lpObj->m_PlayerData->MasterLevel, iStrength, iDexterity, iVitality, iEnergy, iCommand, &iRateMvP);
	this->m_Lua.Generic_Call("ElementalAttackRateCalc_PvP", "iiiiiiii>i", lpObj->Class, lpObj->Level, lpObj->m_PlayerData->MasterLevel, iStrength, iDexterity, iVitality, iEnergy, iCommand, &iRatePvP);

	iRateMvP += lpOpt->m_Errtel[ERRTEL_INTEGRITY][0].iValue;
	iRatePvP += lpOpt->m_Errtel[ERRTEL_INTEGRITY][0].iValue;

	if (lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iOptionNum == 3) { iRateMvP += lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iValue; iRatePvP += lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iValue; }

	// Integrity rank 4 / Divinity rank 4: option 1 PvM, option 2 PvP; Integrity rank 5 / Divinity rank 5 option 1: both
	for (int n = 0; n < 2; n++)
	{
		int iKind = (n == 0) ? ERRTEL_INTEGRITY : ERRTEL_DIVINITY;

		if (lpOpt->m_Errtel[iKind][3].iOptionNum == 1) iRateMvP += lpOpt->m_Errtel[iKind][3].iValue;
		else if (lpOpt->m_Errtel[iKind][3].iOptionNum == 2) iRatePvP += lpOpt->m_Errtel[iKind][3].iValue;

		if (lpOpt->m_Errtel[iKind][4].iOptionNum == 1) { iRateMvP += lpOpt->m_Errtel[iKind][4].iValue; iRatePvP += lpOpt->m_Errtel[iKind][4].iValue; }
	}

	iValue = g_PentagramMixSystem.GetWingOptionValue(lpObj, PENTAGRAM_WING_OPT_ATTACK_RATE) + g_PentagramMixSystem.GetWingOptionValue(lpObj, PENTAGRAM_WING_OPT_ATTACK_RATE_2);
	iRateMvP += iValue;
	iRatePvP += iValue;
	fCard = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_ELEMENTAL_ATTACK_RATE);
	iValue = g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_ELEMENTAL_ATTACK_RATE) + g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_ELEMENTAL_ATTACK_RATE_2);
	lpObj->m_iPentagramAttackRating = (int)((float)iRateMvP + fCard) + iValue;
	lpObj->m_iPentagramAttackRatingPvP = (int)((float)iRatePvP + fCard) + iValue;

	// elemental defense rate
	int iDefenseRate = 0;
	this->m_Lua.Generic_Call("ElementalDefenseRateCalc", "iiiiii>i", lpObj->Class, iStrength, iDexterity, iEnergy, iVitality, iCommand, &iDefenseRate);

	iDefenseRate += lpOpt->m_Errtel[ERRTEL_DIVINITY][0].iValue;

	if (lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iOptionNum == 4) iDefenseRate += lpOpt->m_Errtel[ERRTEL_RADIANCE][0].iValue;

	iDefenseRate += g_PentagramMixSystem.GetWingOptionValue(lpObj, PENTAGRAM_WING_OPT_DEFENSE_RATE) + g_PentagramMixSystem.GetWingOptionValue(lpObj, PENTAGRAM_WING_OPT_DEFENSE_RATE_2);
	iDefenseRate = (int)((float)iDefenseRate + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_ELEMENTAL_DEFENSE_RATE));
	iDefenseRate += g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_ELEMENTAL_DEFENSE_RATE) + g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_ELEMENTAL_DEFENSE_RATE_2);

	lpObj->m_iPentagramDefenseRating = iDefenseRate;
	lpObj->m_iPentagramDefenseRatingPvP = iDefenseRate;

	g_ArtifactSystem.CalcArtifact(lpObj, ARTIFACT_CALC_ELEMENT);	// dump 14058A6D9 (1402A3800 phase 2)

	g_CharacterStatInfo.GCElementalStatInfoSend(lpObj->m_Index);	// dump 14061B4D0
}

// S22 - dump 14057C120: Magic Gladiator charges (skills 2014..2016 / 865..870, buffs 365..373), FormulaData Character formulas of
// the total level, only with the weapon of the charge: Spiral (right two-handed sword) attack 30 / defense 31, Crusher (a
// one-handed sword) attack speed 32 / defense 33, Elemental (staff) wizardry 34 / defense 35. iPhase 0 damage, 1 speed, 2 defense
// Local extraction of S22 IGC.GameServer_R_dump.exe sub_14057C120; phase 1 reproduces 14057E949..14057EA9C.
// The speed phase is consumed at 14057EAA3..14057EAFE, before later ring/pet and skill-option speed bonuses.
void CObjCalCharacter::CalcChargeBuff(LPOBJ lpObj, int iPhase)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	CItem* lpRight = &lpObj->pInventory[0];
	CItem* lpLeft = &lpObj->pInventory[1];
	bool bSpiral = (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE_STRENGTHENER) == TRUE ||
					gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SPIRAL_CHARGE_MASTERY) == TRUE) &&
				   lpRight->IsItem() == TRUE && lpRight->GetDetailItemType() == ITEM_TWOHAND_SWORD;
	bool bCrusher = (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE_STRENGTHENER) == TRUE ||
					 gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CRUSHER_CHARGE_MASTERY) == TRUE) &&
					((lpRight->IsItem() == TRUE && lpRight->GetDetailItemType() == ITEM_ONEHAND_SWORD) || (lpLeft->IsItem() == TRUE && lpLeft->GetDetailItemType() == ITEM_ONEHAND_SWORD));
	bool bElemental = (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ELEMENTAL_CHARGE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ELEMENTAL_CHARGE_STRENGTHENER) == TRUE ||
					   gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ELEMENTAL_CHARGE_MASTERY) == TRUE) &&
					  lpRight->IsItem() == TRUE &&
					  (GetItemKindB(lpRight->m_Type) == ITEM_KIND_B_STAFF_WIZARD || GetItemKindB(lpRight->m_Type) == ITEM_KIND_B_MAGIC_STAFF);

	double dLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
	double dValue = 0.0;

	if (iPhase == 0)
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FIXED_FIRE_STRENGTHENER) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FIXED_FIRE_MASTERY) == TRUE)
		{
			return; // the dump checks Fixed Fire first
		}

		if (bSpiral == true && g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 30, &dLevel, 1, dValue) == true)
		{
			lpObj->m_AttackDamageMinRight = (int)((float)lpObj->m_AttackDamageMinRight + (float)dValue);
			lpObj->m_AttackDamageMaxRight = (int)((float)lpObj->m_AttackDamageMaxRight + (float)dValue);
			lpObj->m_AttackDamageMinLeft = (int)((float)lpObj->m_AttackDamageMinLeft + (float)dValue);
			lpObj->m_AttackDamageMaxLeft = (int)((float)lpObj->m_AttackDamageMaxLeft + (float)dValue);
		}
		else if (bSpiral == false && bElemental == true && g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 34, &dLevel, 1, dValue) == true)
		{
			lpObj->m_MagicDamageMin = (int)((float)lpObj->m_MagicDamageMin + (float)dValue);
			lpObj->m_MagicDamageMax = (int)((float)lpObj->m_MagicDamageMax + (float)dValue);
		}
	}
	else if (iPhase == 1)
	{
		if (bCrusher == true)
		{
			// S22 14057E9E7..14057E9FE: Character32 receives total level and total dexterity.
			double dSpeedArgs[2] = { dLevel, (double)g_CharacterStatInfo.GetAddStat(lpObj, 1, 3) };

			if (g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 32, dSpeedArgs, 2, dValue) == true)
			{
				lpObj->m_AttackSpeed = (int)((float)lpObj->m_AttackSpeed + (float)dValue);
				lpObj->m_MagicSpeed = (int)((float)lpObj->m_MagicSpeed + (float)dValue);
			}
		}

		// dump 14057EA3F: Dex Booster (395) adds FormulaData Character 40 (no argument) to both speeds
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEX_BOOSTER) == TRUE)
		{
			double dBoost = 0.0;

			g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 40, NULL, 0, dBoost);
			lpObj->m_AttackSpeed = (int)((float)lpObj->m_AttackSpeed + (float)dBoost);
			lpObj->m_MagicSpeed = (int)((float)lpObj->m_MagicSpeed + (float)dBoost);
		}
	}
	else
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STRONG_BELIEF_STRENGTHENER_334) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STRONG_BELIEF_STRENGTHENER_336) == TRUE)
		{
			return; // the dump checks Strong Belief first
		}

		int iFormula = bSpiral == true ? 31 : (bCrusher == true ? 33 : (bElemental == true ? 35 : 0));

		if (iFormula != 0 && g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, iFormula, &dLevel, 1, dValue) == true)
		{
			lpObj->m_Defense = (int)((float)lpObj->m_Defense + (float)dValue);
		}
	}
}


// S22 - dump 14058B2C0: double damage rate of the character (set option, weapon masteries, wing excellent option, guardian,
// ability card); the masteries of the new weapons only with that weapon
float CObjCalCharacter::GetDoubleDamageRate(LPOBJ lpObj)
{
	int Right = lpObj->pInventory[0].GetDetailItemType();
	int Left = lpObj->pInventory[1].GetDetailItemType();

	float fRate = (float)lpObj->m_PlayerData->SetOpDoubleDamage + lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddDoubleDamage + lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkDoubleDamage +
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDoubleDamageRate + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDoubleDamageRate_Monk + lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeMastery +
		(float)lpObj->m_PlayerData->m_WingExcOption.iWingOpAddDoubleDamage + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_DOUBLE_DAMAGE_RATE);

	if ( Right == ITEM_SPEAR )							fRate += lpObj->m_PlayerData->m_MPSkillOpt.fMpsLanceMastery;
	if ( Right == ITEM_RUNE_MACE || Left == ITEM_RUNE_MACE )	fRate += lpObj->m_PlayerData->m_MPSkillOpt.fMpsRuneMaceMastery;
	if ( Right == ITEM_MAGIC_GUN || Left == ITEM_MAGIC_GUN )	fRate += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunMastery;
	if ( Right == ITEM_MAGIC_BOOK || Left == ITEM_MAGIC_BOOK )	fRate += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicBookMastery;
	if ( Right == ITEM_TWOHAND_SWORD )					fRate += lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandSword2Mastery;
	if ( Right == ITEM_TWOHAND_STAFF )					fRate += lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandStaff2Mastery;
	if ( Left == ITEM_ELIXIR )							fRate += lpObj->m_PlayerData->m_MPSkillOpt.fMpsElixirMastery;
	if ( Right == ITEM_HAMMER )							fRate += lpObj->m_PlayerData->m_MPSkillOpt.fMpsHammerMastery;

	return fRate;
}

// S22 - dump 140586EA0: weapon passives of the equipped kinds (CItem::GetDetailItemType, dump 1406BD4B0): the ones that are
// not used by the equipped weapons are reset, the others add to the character
void CObjCalCharacter::CalcMLSkillItemOption(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
		return;

	int Right = lpObj->pInventory[0].GetDetailItemType();
	int Left = lpObj->pInventory[1].GetDetailItemType();

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandSwordAddDamage > 0.0 && Right != ITEM_TWOHAND_SWORD && Left != ITEM_TWOHAND_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandSwordAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandSword2AddDamage > 0.0 && Right != ITEM_TWOHAND_SWORD && Left != ITEM_TWOHAND_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandSword2AddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsPvPAttack > 0.0 && Right != ITEM_TWOHAND_SWORD && Left != ITEM_TWOHAND_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsPvPAttack = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandSword2Mastery > 0.0 && Right != ITEM_TWOHAND_SWORD && Left != ITEM_TWOHAND_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandSword2Mastery = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsMagicPower > 0.0 && ( Right == ITEM_TWOHAND_STAFF || Left == ITEM_TWOHAND_STAFF ) )
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsMagicPower;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsMagicPower;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandStaff2MagicPower > 0.0 && ( Right == ITEM_TWOHAND_STAFF || Left == ITEM_TWOHAND_STAFF ) )
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandStaff2MagicPower;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandStaff2MagicPower;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsStaffMagicPower > 0.0 && ( Right == ITEM_ONEHAND_STAFF || Left == ITEM_ONEHAND_STAFF ) )
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsStaffMagicPower;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsStaffMagicPower;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMagicPowerStick > 0.0 && ( Right == ITEM_SUMMONER_STAFF || Left == ITEM_SUMMONER_STAFF ) )
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMagicPowerStick;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddMagicPowerStick;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsRuneMaceMagicPower > 0.0 && ( Right == ITEM_RUNE_MACE || Left == ITEM_RUNE_MACE ) )
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsRuneMaceMagicPower;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsRuneMaceMagicPower;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage > 0.0 && ( Right == ITEM_MAGIC_GUN || Left == ITEM_MAGIC_GUN ) )
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncShield > 0.0 && ( Right == ITEM_SHIELD || Left == ITEM_SHIELD ) )
	{
		lpObj->m_Defense += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncShield;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsElfAddShield > 0.0 && ( Right == ITEM_SHIELD || Left == ITEM_SHIELD ) )
	{
		lpObj->m_Defense += lpObj->m_PlayerData->m_MPSkillOpt.iMpsElfAddShield;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddShieldDefense > 0.0 && ( Right == ITEM_SHIELD || Left == ITEM_SHIELD ) )
	{
		lpObj->m_Defense += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddShieldDefense;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsStaffAttackSpeed > 0.0 && ( Right == ITEM_ONEHAND_STAFF || Left == ITEM_ONEHAND_STAFF ) )
	{
		lpObj->m_AttackSpeed += lpObj->m_PlayerData->m_MPSkillOpt.iMpsStaffAttackSpeed;
		lpObj->m_MagicSpeed += lpObj->m_PlayerData->m_MPSkillOpt.iMpsStaffAttackSpeed;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddAttackSpeedMagicBook > 0.0 && ( Right == ITEM_SUMMONER_BOOK || Left == ITEM_SUMMONER_BOOK ) )
	{
		lpObj->m_AttackSpeed += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddAttackSpeedMagicBook;
		lpObj->m_MagicSpeed += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddAttackSpeedMagicBook;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicBookAttackSpeed > 0.0 && ( Right == ITEM_MAGIC_BOOK || Left == ITEM_MAGIC_BOOK ) )
	{
		lpObj->m_AttackSpeed += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicBookAttackSpeed;
		lpObj->m_MagicSpeed += lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicBookAttackSpeed;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsOrbMagicPower > 0.0 && ( Right == ITEM_ORB || Left == ITEM_ORB ) )
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsOrbMagicPower;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsOrbMagicPower;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsOrbMastery > 0.0 && ( Right == ITEM_ORB || Left == ITEM_ORB ) )
	{
		lpObj->m_AttackSpeed += lpObj->m_PlayerData->m_MPSkillOpt.fMpsOrbMastery;
		lpObj->m_MagicSpeed += lpObj->m_PlayerData->m_MPSkillOpt.fMpsOrbMastery;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCurseMagicBook > 0.0 && ( Right == ITEM_SUMMONER_BOOK || Left == ITEM_SUMMONER_BOOK ) )
	{
		lpObj->m_CurseDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCurseMagicBook;
		lpObj->m_CurseDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCurseMagicBook;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsWandMagicPower > 0.0 && ( Right == ITEM_WAND ) )
	{
		lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsWandMagicPower;
		lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsWandMagicPower;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsElixirAttackSpeed > 0.0 && ( Right == ITEM_ELIXIR ) )
	{
		lpObj->m_AttackSpeed += lpObj->m_PlayerData->m_MPSkillOpt.fMpsElixirAttackSpeed;
		lpObj->m_MagicSpeed += lpObj->m_PlayerData->m_MPSkillOpt.fMpsElixirAttackSpeed;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsStaffManAttack > 0.0 && Right != ITEM_TWOHAND_STAFF && Left != ITEM_TWOHAND_STAFF )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsStaffManAttack = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandStaff2Mastery > 0.0 && Right != ITEM_TWOHAND_STAFF && Left != ITEM_TWOHAND_STAFF )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsTwoHandStaff2Mastery = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsBowManAttack > 0.0 && Right != ITEM_CROSSBOW && Left != ITEM_CROSSBOW )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsBowManAttack = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddManAttackStick > 0.0 && Right != ITEM_SUMMONER_STAFF && Left != ITEM_SUMMONER_STAFF )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddManAttackStick = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCeptorManAttack > 0.0 && Right != ITEM_DARKLORD_SCEPTER && Left != ITEM_DARKLORD_SCEPTER )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCeptorManAttack = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsShieldBlockRate > 0.0 && Right != ITEM_SHIELD && Left != ITEM_SHIELD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsShieldBlockRate = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsElfShieldBlockRate > 0.0 && Right != ITEM_SHIELD && Left != ITEM_SHIELD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsElfShieldBlockRate = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddShieldBlockingRage > 0.0 && Right != ITEM_SHIELD && Left != ITEM_SHIELD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddShieldBlockingRage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddAttackSpeed > 0.0 && ( Right == ITEM_ONEHAND_SWORD ) )
	{
		lpObj->m_AttackSpeed += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddAttackSpeed;
		lpObj->m_MagicSpeed += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddAttackSpeed;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsSwordAddDamage > 0.0 && Right != ITEM_ONEHAND_SWORD && Left != ITEM_ONEHAND_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsSwordAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsScultAddDamage > 0.0 && Right != ITEM_MACE && Left != ITEM_MACE )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsScultAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddSturn > 0.0 && Right != ITEM_MACE && Left != ITEM_MACE )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddSturn = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsSpearAddDamage > 0.0 && Right != ITEM_SPEAR && Left != ITEM_SPEAR )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsSpearAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddDoubleDamage > 0.0 && Right != ITEM_SPEAR && Left != ITEM_SPEAR )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddDoubleDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsBowAddDamage > 0.0 && Right != ITEM_BOW && Left != ITEM_BOW )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsBowAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCeptorDamage > 0.0 && Right != ITEM_DARKLORD_SCEPTER && Left != ITEM_DARKLORD_SCEPTER )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddCeptorDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddPetAttack > 0.0 && Right != ITEM_DARKLORD_SCEPTER && Left != ITEM_DARKLORD_SCEPTER )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddPetAttack = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddControlAttack > 0.0 && Right != ITEM_DARKLORD_SCEPTER && Left != ITEM_DARKLORD_SCEPTER )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddControlAttack = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsBowAddAttackSpeed > 0.0 && ( Right == ITEM_BOW || Left == ITEM_BOW ) )
	{
		lpObj->m_AttackSpeed += lpObj->m_PlayerData->m_MPSkillOpt.iMpsBowAddAttackSpeed;
		lpObj->m_MagicSpeed += lpObj->m_PlayerData->m_MPSkillOpt.iMpsBowAddAttackSpeed;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsBowAddDamage > 0.0 && Right != ITEM_CROSSBOW && Left != ITEM_CROSSBOW )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsTwoHandsBowAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDarkHorseDefense > 0.0 && lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Type == ITEMGET(13,4) )
	{
		lpObj->m_Defense += lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncDarkHorseDefense;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkWeaponDamage > 0.0 && Right != ITEM_RAGEFIGHTER_WEAPON && Left != ITEM_RAGEFIGHTER_WEAPON )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonkWeaponDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsRuneMaceMagicPower > 0.0 && Right != ITEM_RUNE_MACE && Left != ITEM_RUNE_MACE )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsRuneMaceMagicPower = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsRuneMaceMastery > 0.0 && Right != ITEM_RUNE_MACE && Left != ITEM_RUNE_MACE )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsRuneMaceMastery = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordAddDamage > 0.0 && Right != ITEM_SHORT_SWORD && Left != ITEM_SHORT_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordMastery > 0.0 && Right != ITEM_SHORT_SWORD && Left != ITEM_SHORT_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordMastery = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordMastery > 0.0 && ( Right == ITEM_SHORT_SWORD || Left == ITEM_SHORT_SWORD ) )
	{
		lpObj->m_AttackSpeed += lpObj->m_PlayerData->m_MPSkillOpt.fMpsShortSwordMastery;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage > 0.0 && Right != ITEM_MAGIC_GUN && Left != ITEM_MAGIC_GUN )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunMastery > 0.0 && Right != ITEM_MAGIC_GUN && Left != ITEM_MAGIC_GUN )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicGunMastery = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicBookMastery > 0.0 && Right != ITEM_MAGIC_BOOK && Left != ITEM_MAGIC_BOOK )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsMagicBookMastery = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeAddDamage > 0.0 && Right != ITEM_ONEHAND_SWORD && Left != ITEM_ONEHAND_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeMastery > 0.0 && Right != ITEM_ONEHAND_SWORD && Left != ITEM_ONEHAND_SWORD )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsBladeMastery = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsElixirMastery > 0.0 && Right != ITEM_ELIXIR )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsElixirMastery = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsHammerAddDamage > 0.0 && Right != ITEM_HAMMER )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsHammerAddDamage = 0.0;
	}

	if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsHammerMastery > 0.0 && Right != ITEM_HAMMER )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsHammerMastery = 0.0;
	}

	// 3rd wings (dump 140699EE0 type 13 = ItemKindB 25): wizardry (and curse for the Summoner) of the wing passives
	bool b3rdWing = lpObj->pInventory[7].IsItem() == TRUE && lpObj->pInventory[7].m_IsValidItem == true &&
		GetItemKindA(lpObj->pInventory[7].m_Type) == ITEM_KIND_A_WING && GetItemKindB(lpObj->pInventory[7].m_Type) == ITEM_KIND_B_WING_3RD;

	if ( b3rdWing == true )
	{
		switch ( lpObj->Class )
		{
			case CLASS_WIZARD: case CLASS_MAGUMSA: case CLASS_SUMMONER: case CLASS_RUNEWIZARD: case CLASS_GUNCRUSHER:
			case CLASS_LIGHTWIZARD: case CLASS_LEMURIAMAGE: case CLASS_ALCHEMIST:
				lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamage;
				lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamage;
				break;
		}

		if ( lpObj->Class == CLASS_SUMMONER )
		{
			lpObj->m_CurseDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamage;
			lpObj->m_CurseDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamage;
		}
	}

	// ItemKindB 76 wings (dump 140699EE0 type 22, 140588109): the 4th tree side options of Calc4thWingSideOption, same classes
	bool b4thWing = lpObj->pInventory[7].IsItem() == TRUE && lpObj->pInventory[7].m_IsValidItem == true &&
		GetItemKindA(lpObj->pInventory[7].m_Type) == ITEM_KIND_A_WING && GetItemKindB(lpObj->pInventory[7].m_Type) == ITEM_KIND_B_WING_2_5;

	if ( b4thWing == true )
	{
		switch ( lpObj->Class )
		{
			case CLASS_WIZARD: case CLASS_MAGUMSA: case CLASS_SUMMONER: case CLASS_RUNEWIZARD: case CLASS_GUNCRUSHER:
			case CLASS_LIGHTWIZARD: case CLASS_LEMURIAMAGE: case CLASS_ALCHEMIST:
				lpObj->m_MagicDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDamage;
				lpObj->m_MagicDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDamage;
				break;
		}

		if ( lpObj->Class == CLASS_SUMMONER )
		{
			lpObj->m_CurseDamageMin += lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDamage;
			lpObj->m_CurseDamageMax += lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDamage;
		}
	}

	// dump 1405881C8: the 4th wing value is only looked at when there is no 3rd wing one
	if ( lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamage > 0.0 )
	{
		if ( b3rdWing == false )
		{
			lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddWingDamage = 0.0;
		}
	}
	else if ( lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDamage > 0.0 && b4thWing == false )
	{
		lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDamage = 0.0;
	}
}

// dump 14058B220 (also the end of 14057B820): perfect defense, the 4th tree Steel Armor, the set options 185 / 282, the side
// option 1139 and the 1204 caster defense with buff 335 (not for the combo, 14056E9DB); added to the defense even when it is ignored
float CObjCalCharacter::GetPerfectDefense(LPOBJ lpObj, bool bSolidProtection)
{
	if (lpObj->Type != OBJ_USER)
	{
		return 0.0f;
	}

	float fValue = lpObj->m_PlayerData->m_MPSkillOpt.fMpsSteelArmor + (float)lpObj->m_PlayerData->m_wSetOpAddDefense2 +
		g_SkillTree4th.GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_BASE_DEFENSE);

	if (bSolidProtection == true && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION_ENHANCEMENT) == TRUE)
	{
		fValue += (float)lpObj->m_iSolidProtectionDefense;
	}

	return fValue;
}

// dump 1406A61C0: the classes with a combat power (all but the magic classes)
bool CObjCalCharacter::IsCombatPowerClass(int iClass)
{
	switch (iClass)
	{
		case CLASS_KNIGHT: case CLASS_ELF: case CLASS_MAGUMSA: case CLASS_DARKLORD: case CLASS_RAGEFIGHTER:
		case CLASS_GROWLANCER: case CLASS_SLAYER: case CLASS_ILLUSIONKNIGHT: case CLASS_CRUSADER:
			return true;
	}

	return false;
}

// dump 14057C120: combat power (obj+2664) = FormulaData CombatPower of the class (9..14 / 17 / 18 / 21 with the stats of the start
// of CalcCharacter) + the combat power of both hands (CItem+40) + Wrath (Grow Lancer, buff 424 / 425: Character 44 (Strength,
// Agility) + 895 value) / Battle Glory (Dark Lord, buff 436 / 437: Character 55 (Command, Agility) + 915 value); the attack damage
// one (obj+2668) = CombatPower 7 (both hands with combat power) or 8 x (max damage of the hand(s) x combat power / 100) / 100
void CObjCalCharacter::CalcCombatPower(LPOBJ lpObj, int Strength, int Dexterity, int Vitality, int Leadership)
{
	lpObj->m_iCombatPower = 0;
	lpObj->m_iCombatPowerAttackDamage = 0;

	if (this->IsCombatPowerClass(lpObj->Class) == false)
	{
		return;
	}

	CItem * Right = &lpObj->pInventory[0];
	CItem * Left = &lpObj->pInventory[1];
	int iFormula = -1;
	double dArgs[2] = { (double)Strength, (double)Dexterity };
	int iArgCount = 2;
	double dValue = 0.0;

	switch (lpObj->Class)
	{
		case CLASS_KNIGHT:			iFormula = 9; break;
		case CLASS_MAGUMSA:			iFormula = 10; break;
		case CLASS_RAGEFIGHTER:		iFormula = 11; dArgs[0] = Dexterity; dArgs[1] = Vitality; break;
		case CLASS_SLAYER:			iFormula = 12; break;
		case CLASS_GROWLANCER:		iFormula = 13; break;
		case CLASS_DARKLORD:		iFormula = 14; dArgs[1] = Leadership; break;
		case CLASS_CRUSADER:		iFormula = 17; dArgs[1] = Leadership; break;
		case CLASS_ELF:				iFormula = 18; dArgs[0] = Dexterity; iArgCount = 1; break;
		case CLASS_ILLUSIONKNIGHT:	iFormula = 21; break;
	}

	if (iFormula != -1 && g_FormulaData.GetValue(FORMULA_TYPE_COMBATPOWER, iFormula, dArgs, iArgCount, dValue) == true)
	{
		lpObj->m_iCombatPower = (int)dValue;
	}

	int iRightPower = (Right->IsItem() == TRUE && Right->m_IsValidItem == true) ? Right->m_CombatPower : 0;	// dump 1406BA5A0
	int iLeftPower = (Left->IsItem() == TRUE && Left->m_IsValidItem == true) ? Left->m_CombatPower : 0;

	lpObj->m_iCombatPower += iRightPower + iLeftPower;

	if (lpObj->Class == CLASS_GROWLANCER && (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_WRATH_424) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_WRATH_STRENGTHENER) == TRUE))
	{
		double dWrathArgs[2] = { (double)Strength, (double)Dexterity };

		dValue = 0.0;
		g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 44, dWrathArgs, 2, dValue);

		int iMaster = (lpObj->m_PlayerData->m_MPSkillOpt.fMpsWrathCombatPower > 0.0f) ? (int)lpObj->m_PlayerData->m_MPSkillOpt.fMpsWrathCombatPower : 0;

		lpObj->m_iCombatPower += iMaster + (int)dValue;
	}

	if (lpObj->Class == CLASS_DARKLORD && (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BATTLE_GLORY) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BATTLE_GLORY_ENHANCEMENT) == TRUE))
	{
		double dGloryArgs[2] = { (double)Leadership, (double)Dexterity };

		dValue = 0.0;
		g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 55, dGloryArgs, 2, dValue);

		int iMaster = (lpObj->m_PlayerData->m_MPSkillOpt.fMpsBattleGloryCombatPower > 0.0f) ? (int)lpObj->m_PlayerData->m_MPSkillOpt.fMpsBattleGloryCombatPower : 0;

		lpObj->m_iCombatPower += iMaster + (int)dValue;
	}

	// dump 140584A94: after the weapon passives (140586EA0)
	int iDamage = 0;

	if (iRightPower > 0 && iLeftPower > 0)
	{
		iFormula = 7;
		iDamage = (lpObj->m_AttackDamageMaxRight + lpObj->m_AttackDamageMaxLeft) * lpObj->m_iCombatPower / 100;
	}
	else
	{
		iFormula = 8;

		if (iRightPower <= 0 && iLeftPower > 0)
		{
			iDamage = lpObj->m_iCombatPower * lpObj->m_AttackDamageMaxLeft / 100;
		}
		else
		{
			iDamage = lpObj->m_iCombatPower * lpObj->m_AttackDamageMaxRight / 100;
		}
	}

	dValue = 0.0;
	g_FormulaData.GetValue(FORMULA_TYPE_COMBATPOWER, iFormula, dArgs, 0, dValue);
	lpObj->m_iCombatPowerAttackDamage = (int)(dValue * iDamage / 100.0);
}

// S22 IGC.GameServer_R_dump.exe sub_140588290: the stats are the base points plus the master passive (CCharacterStatInfo::GetAddStat
// type 1, 1406A13C0), not the item / set / buff stats. The mastery and legendary knight swords (ItemKindB 1) and shields
// (ItemKindB 15) need the strength OR the energy. Every item ends with the period check (1406BA8B0)
BOOL CObjCalCharacter::ValidItem(LPOBJ lpObj, CItem * lpItem, int pos)
{
	if (g_ConfigRead.data.common.CheckValidItem == false)
	{
		return TRUE;
	}

	LPITEM_ATTRIBUTE p = &ItemAttribute[lpItem->m_Type];
	int iKindA = GetItemKindA(lpItem->m_Type);
	int iKindB = GetItemKindB(lpItem->m_Type);
	bool bStrengthOrEnergy = ((iKindA == ITEM_KIND_A_MASTERY_WEAPON || iKindA == ITEM_KIND_A_LEGENDARY_WEAPON) && iKindB == ITEM_KIND_B_SWORD_KNIGHT) ||
		((iKindA == ITEM_KIND_A_MASTERY_SHIELD || iKindA == ITEM_KIND_A_MASTERY_FAIRY_SHIELD || iKindA == ITEM_KIND_A_MASTERY_LANCER_SHIELD ||
		iKindA == ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD || iKindA == ITEM_KIND_A_LEGENDARY_SHIELD || iKindA == ITEM_KIND_A_LEGENDARY_FAIRY_SHIELD ||
		iKindA == ITEM_KIND_A_LEGENDARY_LANCER_SHIELD || iKindA == ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD) && iKindB == ITEM_KIND_B_SHIELD);

	if (bStrengthOrEnergy == true)
	{
		// 1405883DB: the strength, else the energy (the energy is compared even when the item has no energy requirement)
		if (p->RequireStrength != 0 || p->RequireEnergy != 0)
		{
			if (g_CharacterStatInfo.GetAddStat(lpObj, 0, 1) < (lpItem->m_RequireStrength - lpItem->m_HJOpStrength) &&
				g_CharacterStatInfo.GetAddStat(lpObj, 3, 1) < lpItem->m_RequireEnergy)
			{
				return FALSE;
			}
		}
	}
	else
	{
		if ( p->RequireStrength != 0 )
		{
			if ( g_CharacterStatInfo.GetAddStat(lpObj, 0, 1) < ( lpItem->m_RequireStrength - lpItem->m_HJOpStrength ) )
			{
				return FALSE;
			}
		}

		if ( p->RequireEnergy != 0 )
		{
			if ( g_CharacterStatInfo.GetAddStat(lpObj, 3, 1) < lpItem->m_RequireEnergy )
			{
				return FALSE;
			}
		}
	}

	if ( p->RequireDexterity != 0 )
	{
		if ( g_CharacterStatInfo.GetAddStat(lpObj, 1, 1) < ( lpItem->m_RequireDexterity - lpItem->m_HJOpDexterity ) )
		{
			return FALSE;
		}
	}

	if ( p->RequireLevel != 0 )
	{
		if ( lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel) < lpItem->m_RequireLevel )	// dump 1405884B8
		{
			return FALSE;
		}
	}

	// 1405884DA: the vitality and the command only for groups 0..11 (type <= 0x17FF)
	if ( lpItem->m_Type >= ITEMGET(0,0) && lpItem->m_Type < ITEMGET(12, 0) )
	{
		if ( p->RequireVitality )
		{
			if ( g_CharacterStatInfo.GetAddStat(lpObj, 2, 1) < lpItem->m_RequireVitality )
			{
				return FALSE;
			}
		}

		if ( p->RequireLeadership )
		{
			if ( g_CharacterStatInfo.GetAddStat(lpObj, 4, 1) < lpItem->m_RequireLeaderShip )
			{
				return FALSE;
			}
		}
	}

	if ( lpItem->IsPeriodItemExpire() == TRUE )	// 140588547
	{
		return FALSE;
	}

	return TRUE;
}
	

// S22 IGC.GameServer_R_dump.exe sub_140588580: existing owner; local proven-defect correction.
// One local tail call after the unchanged native SD base. This source parent is not claimed newly fully ported; only the connected HuntPoint SD correction is new.
void CObjCalCharacter::CalcShieldPoint(LPOBJ lpObj)
{
	int iMaxShieldPoint = 0;
	int iExpressionA = g_CharacterStatInfo.GetAddStat(lpObj, 1, 3) + g_CharacterStatInfo.GetAddStat(lpObj, 2, 3) + g_CharacterStatInfo.GetAddStat(lpObj, 3, 3) + g_CharacterStatInfo.GetAddStat(lpObj, 0, 3);

	if (lpObj->Class == CLASS_DARKLORD)
	{
		iExpressionA += g_CharacterStatInfo.GetAddStat(lpObj, 4, 3);
	}

	// S22: constants per class from CalcCharacter.ini [ShieldGage]
	int Level = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	int iExpressionB = (Level * Level) / g_ConfigRead.calc.GetShieldGageConstB(lpObj->Class);

	iMaxShieldPoint = (iExpressionA * g_ConfigRead.calc.GetShieldGageConstA(lpObj->Class)) / 10 + iExpressionB + lpObj->m_Defense;
	lpObj->iMaxShield = iMaxShieldPoint;

	g_HuntPointSystem.CalcShieldPoint(lpObj);
}

void CObjCalCharacter::PremiumItemApply(LPOBJ lpObj)
{
	for (int i=9;i<12;++i)
	{
		if(lpObj->pInventory[i].m_Durability <= 0.0 || lpObj->pInventory[i].IsPeriodItemExpire() == TRUE)
			continue;

		switch ( lpObj->pInventory[i].m_Type ) 
		{
			case ITEMGET(13,109):
				lpObj->AutoHPRecovery += 3;
				lpObj->AddMana += (short)(lpObj->MaxMana * 4 / 100.0f);
				break;
			case ITEMGET(13,110):
				lpObj->AutoHPRecovery += 3;
				lpObj->AddLife += (short)(lpObj->MaxLife * 4 / 100.0f);
				break;
			case ITEMGET(13,111):
				lpObj->AutoHPRecovery += 3;
				lpObj->MonsterDieGetMoney += 30;
				break;
			case ITEMGET(13,112):
				lpObj->AutoHPRecovery += 3;
				lpObj->DamageMinus += 4;
				break;
			case ITEMGET(13,113):
				lpObj->AutoHPRecovery += 3;
				lpObj->m_ExcelentDamage += 10;
				break;
			case ITEMGET(13,114):
				lpObj->AutoHPRecovery += 3;
				lpObj->m_AttackSpeed += 7;
				lpObj->m_MagicSpeed += 7;
				break;
			case ITEMGET(13,115):
				lpObj->AutoHPRecovery += 3;
				lpObj->MonsterDieGetMana += 1;
				break;
			case ITEMGET(13,128):
				lpObj->m_CriticalDamage += 10;
				break;
			case ITEMGET(13,129):
				lpObj->m_ExcelentDamage += 10;
				break;
			case ITEMGET(13,130):
				lpObj->AddLife += 50;
				break;
			case ITEMGET(13,131):
				lpObj->AddMana += 50;
				break;
			case ITEMGET(13,132):
				lpObj->AddLife += 100;
				lpObj->iAddShield += 500;
				break;
			case ITEMGET(13,133):
				lpObj->AddMana += 100;
				lpObj->AddBP += 500;
				break;
			case ITEMGET(13,134):
				break;
		}
	}
}

// dump 14057C120 (and CObjAttack::GetElementalDamage 1405891D0): the class switch buffs passed to CalcCharacter.lua as IsSpecialBuff.
// Dark Knight: Strong Belief 325 / 334 / 336; Summoner: Darkness 301..303 (not for the defense); Gun Crusher: Fixed Fire 380..382
int CObjCalCharacter::IsSpecialBuff(LPOBJ lpObj, bool bDefense)
{
	switch (lpObj->Class)
	{
		case CLASS_KNIGHT:
			return gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STRONG_BELIEF) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STRONG_BELIEF_STRENGTHENER_334) == TRUE ||
				gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STRONG_BELIEF_STRENGTHENER_336) == TRUE;
		case CLASS_SUMMONER:
			if (bDefense == true)
			{
				return 0;
			}

			return gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DARKNESS_301) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DARKNESS_302) == TRUE ||
				gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DARKNESS_303) == TRUE;
		case CLASS_GUNCRUSHER:
			return gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FIXED_FIRE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FIXED_FIRE_STRENGTHENER) == TRUE ||
				gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FIXED_FIRE_MASTERY) == TRUE;
	}

	return 0;
}

// staff / book wizardry percent of an equipped item, as the magic damage functions (level * 2 + power / 2, minus the wear)
static int GetItemMagicPercent(CItem * lpItem, int iPower)
{
	int iPercent = iPower / 2 + lpItem->m_Level * 2;
	return iPercent - (WORD)(lpItem->m_CurrentDurabilityState * iPercent);
}

// a toggled Summoner buff that costs life: the Lua gives the max life it takes (Berserker_DecreaseLife / Darkness_DecreaseLife)
static void DecreaseLifeByBuff(LPOBJ lpObj, const char * szFunction, double dMultiplier)
{
	int iDecrease = 0;

	g_LuaSkill.Call(lpObj->Class, szFunction, "udd>i", lpObj, lpObj->MaxLife, dMultiplier, &iDecrease);
	lpObj->AddLife -= iDecrease;

	double dMaxLife = lpObj->AddLife + lpObj->MaxLife;

	if (lpObj->Life > dMaxLife)
	{
		lpObj->Life = dMaxLife;
	}

	if (lpObj->Life < 0.0)
	{
		lpObj->Life = 0.0;
	}

	GSProtocol.GCReFillSend(lpObj->m_Index, (int)dMaxLife, 0xFE, 0, lpObj->iMaxShield + lpObj->iAddShield);
	GSProtocol.GCReFillSend(lpObj->m_Index, (int)lpObj->Life, 0xFF, 0, lpObj->iShield);
}

// dump 14057C120 (1405820..1405826): the toggled Summoner buffs, FormulaData Character 0..6 of the total energy.
// Berserker (81 / 469 Strengthener 150 / 470 Proficiency 152): wizardry + formula 0 (energy, book curse add) + m_fBerserkerMagicDamage,
// attack speed + formula 1 + m_fBerserkerAttackSpeed, max life - Berserker_DecreaseLife(formula 2) (not with 152), defense
// - agility / 3 * formula 3. Darkness (289 / 770 Strengthener 302 / 771 Mastery 303): curse + formula 4 (energy, stick wizardry add)
// + m_fDarknessCurseDamage, defense + formula 5 + m_fDarknessDefense, max life - Darkness_DecreaseLife(formula 6) (not with 303)
void CObjCalCharacter::CalcBerserkerDarkness(LPOBJ lpObj, int Dexterity, int Energy)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	double dArgs[4];
	double dValue[4];

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BERSERKER) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BERSERKER_STR) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BERSERKER_PRO) == TRUE)
	{
		int iMagicAdd = (lpObj->m_PlayerData->m_fBerserkerMagicDamage > 0.0f) ? (int)lpObj->m_PlayerData->m_fBerserkerMagicDamage : 0;
		int iSpeedAdd = (lpObj->m_PlayerData->m_fBerserkerAttackSpeed > 0.0f) ? (int)lpObj->m_PlayerData->m_fBerserkerAttackSpeed : 0;
		int iCurseAdd = 0;
		CItem * lpBook = &lpObj->pInventory[1];

		if (lpBook->IsItem() == TRUE && lpBook->m_Type >= ITEMGET(5,0) && lpBook->m_Type < ITEMGET(6,0) && lpBook->m_IsValidItem == true)
		{
			iCurseAdd = GetItemMagicPercent(lpBook, lpBook->m_CurseSpell) * lpObj->m_CurseDamageMax / 100;
		}

		dArgs[0] = Energy;
		dArgs[1] = iCurseAdd;
		dArgs[2] = iCurseAdd;
		dArgs[3] = iCurseAdd;

		for (int i = 0; i < 4; i++)
		{
			dValue[i] = 0.0;
			g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, i, dArgs, 4, dValue[i]);
		}

		float fMagic = (float)dValue[0] + (float)iMagicAdd;
		lpObj->m_MagicDamageMin = (int)((float)lpObj->m_MagicDamageMin + fMagic);
		lpObj->m_MagicDamageMax = (int)((float)lpObj->m_MagicDamageMax + fMagic);

		float fSpeed = (float)dValue[1] + (float)iSpeedAdd;
		lpObj->m_AttackSpeed = (int)((float)lpObj->m_AttackSpeed + fSpeed);
		lpObj->m_MagicSpeed = (int)((float)lpObj->m_MagicSpeed + fSpeed);

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BERSERKER_PRO) == FALSE && dValue[2] > 0.0)
		{
			DecreaseLifeByBuff(lpObj, "Berserker_DecreaseLife", (float)dValue[2]);
		}

		if ((float)dValue[3] > 0.0f)
		{
			lpObj->m_Defense = (int)((float)lpObj->m_Defense - (float)(Dexterity / 3) * (float)dValue[3]);
		}
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DARKNESS_301) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DARKNESS_302) == TRUE ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DARKNESS_303) == TRUE)
	{
		int iCurseAdd = (lpObj->m_PlayerData->m_fDarknessCurseDamage > 0.0f) ? (int)lpObj->m_PlayerData->m_fDarknessCurseDamage : 0;
		int iDefenseAdd = (lpObj->m_PlayerData->m_fDarknessDefense > 0.0f) ? (int)lpObj->m_PlayerData->m_fDarknessDefense : 0;
		int iMagicAdd = 0;
		CItem * lpStick = &lpObj->pInventory[0];

		if (lpStick->IsItem() == TRUE && GetItemKindB(lpStick->m_Type) == 13 && lpStick->m_IsValidItem == true)	// sticks
		{
			iMagicAdd = GetItemMagicPercent(lpStick, lpStick->m_Magic) * lpObj->m_MagicDamageMax / 100;
		}

		dArgs[0] = Energy;
		dArgs[1] = iMagicAdd;
		dArgs[2] = iMagicAdd;
		dArgs[3] = iMagicAdd;

		for (int i = 0; i < 3; i++)
		{
			dValue[i] = 0.0;
			g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 4 + i, dArgs, 4, dValue[i]);
		}

		float fCurse = (float)dValue[0] + (float)iCurseAdd;
		lpObj->m_CurseDamageMin = (int)((float)lpObj->m_CurseDamageMin + fCurse);
		lpObj->m_CurseDamageMax = (int)((float)lpObj->m_CurseDamageMax + fCurse);
		lpObj->m_Defense = (int)((float)iDefenseAdd + (float)dValue[1] + (float)lpObj->m_Defense);

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DARKNESS_303) == FALSE && (float)dValue[2] > 0.0f)
		{
			DecreaseLifeByBuff(lpObj, "Darkness_DecreaseLife", (float)dValue[2]);
		}
	}
}

#pragma pack (1)
struct PMSG_GUILD_BUFF_INFO	// C1 FA:B8, 36 bytes (dump 14058AAD3): values of the guild buff
{
	PBMSG_HEAD2 h;
	int iLevel;	// 4, Guild.G_Buff
	int iDefense;	// 8
	int iPvPDamage;	// C
	int iPvPDamage2;	// 10, the dump sends the PvP damage twice
	int iExcellentDamage;	// 14
	int iCriticalDamage;	// 18
	int iExp;	// 1C
	int iMaxLife;	// 20
};
#pragma pack ()

static_assert(sizeof(PMSG_GUILD_BUFF_INFO) == 36, "PMSG_GUILD_BUFF_INFO must be 36 bytes");

// dump 14058A750 (names_aligned: CObjAttack::GetElementalDamage; called by CalcCharacter for the non bot players): the guild buff
// of the Guild.G_Buff level of the guild (DGAnsGuildBuffInfo). Each Common.ini [GuildBuff] value is a % of the level (the exp a
// per mille, 20 at most); the guild assistant gets 80 %, the battle master 75 % and the members 70 % of it; buff 107 marks it
void CObjCalCharacter::CalcGuildBuff(LPOBJ lpObj)
{
	GUILD_BUFF_CONFIG * lpConfig = &g_ConfigRead.data.common.guildbuff;

	if (lpConfig->bEnable == false)
	{
		return;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;
	int iLevel = lpData->m_sGuildBuffLevel;

	if (iLevel <= 0)
	{
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_GUILD_BUFF);	// 14058A794
		lpData->m_btGuildBuffExp = 0;	// the dump leaves the exp of the old level (a level 0 from the ExDataServer); fixed
		return;
	}

	int iDefense = iLevel * lpConfig->iAddDefense / 100;
	int iCriticalDamage = iLevel * lpConfig->iAddCriticalDamage / 100;
	int iExcellentDamage = iLevel * lpConfig->iAddExcellentDamage / 100;
	int iPvPDamage = iLevel * lpConfig->iAddPvPDamage / 100;
	int iMaxLife = iLevel * lpConfig->iAddMaxLife / 100;
	int iExp = iLevel * lpConfig->iAddExp / 1000;
	int iRate = 0;

	switch (lpData->GuildStatus)	// 14058A88C
	{
		case G_MASTER:
			break;
		case G_SUB_MASTER:
			iRate = -20;
			break;
		case G_BATTLE_MASTER:
			iRate = -25;
			break;
		case G_PERSON:
			iRate = -30;
			break;
		default:	// 14058AB52: no values, the buff is still added
			iDefense = iCriticalDamage = iExcellentDamage = iPvPDamage = iMaxLife = iExp = 0;
			break;
	}

	if (iRate != 0)
	{
		iDefense += iDefense * iRate / 100;
		iCriticalDamage += iCriticalDamage * iRate / 100;
		iExcellentDamage += iExcellentDamage * iRate / 100;
		iMaxLife += iMaxLife * iRate / 100;
		iPvPDamage += iPvPDamage * iRate / 100;
		iExp += iExp * iRate / 100;
	}

	if (iExp > 20)	// 14058AA2F
	{
		iExp = 20;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_GUILD_BUFF) == FALSE)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_GUILD_BUFF, 0, 0, 0, 0, -10);	// 14058AA75
	}

	lpObj->m_Defense += iDefense;	// 14058AA86
	lpData->SetOpAddCriticalDamage += iCriticalDamage;	// PlayerData+0xA7C0
	lpData->SetOpAddExDamage += iExcellentDamage;	// PlayerData+0xA7BC
	lpData->m_ItemOptionExFor380.OpAddDamage += iPvPDamage;	// PlayerData+0x132, PvP attack damage
	lpObj->AddLife += iMaxLife;	// obj+0xE0
	lpData->m_btGuildBuffExp = iExp;	// 14058AAC5, CheckItemOptForGetExpExRenewal

	PMSG_GUILD_BUFF_INFO pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0xB8, sizeof(pMsg));
	pMsg.iLevel = lpData->m_sGuildBuffLevel;
	pMsg.iDefense = iDefense;
	pMsg.iPvPDamage = iPvPDamage;
	pMsg.iPvPDamage2 = iPvPDamage;
	pMsg.iExcellentDamage = iExcellentDamage;
	pMsg.iCriticalDamage = iCriticalDamage;
	pMsg.iExp = iExp;
	pMsg.iMaxLife = iMaxLife;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));	// 14058AB07
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

