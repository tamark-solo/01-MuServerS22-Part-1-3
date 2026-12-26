// BuffEffect.cpp: implementation of the CBuffEffect class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "User.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "Prodef.H"
#include "Winutil.h"
#include "Protocol.h"
#include "GameMain.h"
#include "PeriodItemEx.h"
#include "TLog.h"
#include "BuffOverride.h"
#include "ArcaBattle.h"
#include "configread.h"
#include "ObjUseSkill.h"
#include "DevilSquareNormal.h"
#include "HarmonyOptionRenewal.h"
#include <climits>

CBuffEffect	g_BuffEffect;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CBuffEffect::CBuffEffect()
{

}

CBuffEffect::~CBuffEffect()
{

}

void CBuffEffect::SetBuffEffect(LPOBJECTSTRUCT lpObj, BYTE EffectType, int EffectValue)
{
	if(lpObj == NULL || EffectType < EFFECTTYPE_NONE)	return;

	if(lpObj->Connected < PLAYER_PLAYING)	return;

	switch(EffectType)
	{
	case EFFECTTYPE_ATTACKSPEED:
		lpObj->m_AttackSpeed += EffectValue;
		lpObj->m_MagicSpeed += EffectValue;
		break;
	case EFFECTTYPE_IMPROVE_DEFENSE:
		lpObj->m_Defense += EffectValue;
		lpObj->m_MagicDefense += EffectValue;
		break;
	case EFFECTTYPE_HP:
		lpObj->AddLife += EffectValue;	
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield+lpObj->iMaxShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		break;
	case EFFECTTYPE_MANA:
		lpObj->AddMana += EffectValue;	
		GSProtocol.GCManaSend(lpObj->m_Index, (lpObj->MaxMana + lpObj->AddMana), 0xFE, 0, (lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_STRENGTH:
		lpObj->AddStrength += EffectValue;
		break;
	case EFFECTTYPE_DEXTERITY:
		EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
		lpObj->AddDexterity += EffectValue;
		LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		break;
	case EFFECTTYPE_VITALITY:
		lpObj->AddVitality += EffectValue;
		break;
	case EFFECTTYPE_ENERGY:
		lpObj->AddEnergy += EffectValue;
		break;
	case EFFECTTYPE_LEADERSHIP:
		lpObj->AddLeadership += EffectValue;
		break;
	case EFFECTTYPE_MELEEDAMAGE:
		lpObj->m_AttackDamageMaxLeft += EffectValue;
		lpObj->m_AttackDamageMinLeft += EffectValue;
		lpObj->m_AttackDamageMaxRight += EffectValue;
		lpObj->m_AttackDamageMinRight += EffectValue;
		break;
	case EFFECTTYPE_MAGICDAMAGE:
		lpObj->m_MagicDamageMin += EffectValue;
		lpObj->m_MagicDamageMax += EffectValue;
		break;
	case EFFECTTYPE_IMPROVE_MELEE_DEFENSE:
		lpObj->m_SkillInfo.SoulBarrierDefence = EffectValue;
		break;
	case EFFECTTYPE_IMPROVE_MAGIC_DEFENSE:
		lpObj->m_MagicDefense += EffectValue;
		break;
	case EFFECTTYPE_DAMAGEREFLECT:
		lpObj->DamageReflect += EffectValue;
		break;
	case EFFECTTYPE_REDUCE_ATTACK_RATE:
		lpObj->m_AttackRating -= EffectValue;
		break;
	case EFFECTTYPE_MELEE_DEFENSE_DOWN_MANA:
		lpObj->m_SkillInfo.SoulBarrierManaRate = EffectValue;
		break;
	case EFFECTTYPE_BERSERKER_UP:
		lpObj->AddMana += (int)( (((float)(EffectValue) * (float)(lpObj->MaxMana))) / 100.0f);		
		GSProtocol.GCManaSend(lpObj->m_Index, (lpObj->MaxMana + lpObj->AddMana), 0xFE, 0, (lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_BERSERKER_DOWN:
		{
			float fAddLife = 0;
			float fPer = (((float)(40.0f) - (float)(EffectValue))/100.0f);

			fPer = (fPer > 0.1f)?fPer:0.1f;
			fAddLife = fPer * lpObj->MaxLife;

			lpObj->AddLife -= (int)((float)(fAddLife));
			lpObj->Life = ( (float)(lpObj->Life) < ( (float)(lpObj->AddLife) + (float)(lpObj->MaxLife) ) )?( (float)(lpObj->Life) ):( ( (float)(lpObj->AddLife) + (float)(lpObj->MaxLife) ) );

			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield+lpObj->iMaxShield);
			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}
		break;
	case EFFECTTYPE_MAGICPOWER_INC:
		lpObj->m_MagicDamageMin += EffectValue;
		break;
	case EFFECTTYPE_MAGICPOWERMAX_INC:
		lpObj->m_MagicDamageMax += EffectValue;
		break;
	case EFFECTTYPE_POWER_UP:
		lpObj->m_AttackDamageMaxLeft += EffectValue;
		lpObj->m_AttackDamageMinLeft += EffectValue;
		lpObj->m_AttackDamageMaxRight += EffectValue;
		lpObj->m_AttackDamageMinRight += EffectValue;

		lpObj->m_MagicDamageMin += EffectValue;
		lpObj->m_MagicDamageMax += EffectValue;

		lpObj->m_CurseDamageMin += EffectValue;
		lpObj->m_CurseDamageMax += EffectValue;
		break;
	case EFFECTTYPE_GUARD_UP:
		lpObj->m_Defense += EffectValue;
		break;
	case EFFECTTYPE_AG_UP:
		lpObj->AddBP += EffectValue * (lpObj->Level + lpObj->m_PlayerData->MasterLevel);
		GSProtocol.GCManaSend(lpObj->m_Index, (lpObj->MaxMana + lpObj->AddMana), 0xFE, 0, (lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_SD_UP:
		lpObj->iAddShield += EffectValue * (lpObj->Level + lpObj->m_PlayerData->MasterLevel);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield+lpObj->iMaxShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		break;
	case EFFECTTYPE_SD_UP_VALUE:
		lpObj->iAddShield += EffectValue;
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield+lpObj->iMaxShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		break;
	case EFFECTTYPE_AG_UP_VALUE:
		lpObj->AddBP += EffectValue;
		GSProtocol.GCManaSend(lpObj->m_Index, (lpObj->MaxMana + lpObj->AddMana), 0xFE, 0, (lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_IMPROVE_DEFENSE_RATE:
		lpObj->m_SuccessfulBlocking += EffectValue;
		break;
	case EFFECTTYPE_DECREASE_DEFENSE_RATE:
		lpObj->m_SuccessfulBlocking -= EffectValue;
		if(lpObj->m_SuccessfulBlocking < 0)
			lpObj->m_SuccessfulBlocking = 0;
		break;
	case EFFECTTYPE_BLIND:
		lpObj->m_bBlind = true;
		break;
	case EFFECTTYPE_REDUCE_HP_HALF:	// S22 EffectType 81 (dump 140305DC8): max life -n % (ExtendedOptionSystem option 0, buff 177)
		{
			double dRate = (EffectValue >= 0 && EffectValue < 100) ? EffectValue : 0.0;	// 140305660

			lpObj->MaxLife = (100.0 - dRate) * lpObj->MaxLife / 100.0;
			lpObj->AddLife = (int)(lpObj->AddLife * (100.0 - dRate) / 100.0);

			if (lpObj->Life > lpObj->MaxLife + lpObj->AddLife)
			{
				lpObj->Life = lpObj->MaxLife + lpObj->AddLife;
			}

			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->MaxLife + lpObj->AddLife, 0xFE, 0, lpObj->iMaxShield + lpObj->iAddShield);
			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}
		break;
	case EFFECTTYPE_REDUCE_MP_HALF:	// S22 EffectType 82 (dump 140305E44): half of the max mana, the mana keeps within it
		lpObj->MaxMana = lpObj->MaxMana * 0.5;
		lpObj->AddMana = (int)(lpObj->AddMana * 0.5);

		if (lpObj->Mana > lpObj->AddMana + lpObj->MaxMana)
		{
			lpObj->Mana = lpObj->AddMana + lpObj->MaxMana;
		}

		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->AddMana + lpObj->MaxMana, 0xFE, 0, lpObj->MaxBP + lpObj->AddBP);
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_REDUCE_SD_HALF:	// S22 EffectType 83 (dump 140305EB1): half of the max SD, the SD keeps within it
		lpObj->iMaxShield = (int)(lpObj->iMaxShield * 0.5);
		lpObj->iAddShield = (int)(lpObj->iAddShield * 0.5);

		if (lpObj->iShield > lpObj->iMaxShield + lpObj->iAddShield)
		{
			lpObj->iShield = lpObj->iMaxShield + lpObj->iAddShield;
		}

		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife + lpObj->MaxLife, 0xFE, 0, lpObj->iMaxShield + lpObj->iAddShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		break;
	case EFFECTTYPE_REDUCE_ATTACK_SPEED_RATE:	// S22 EffectType 84 (dump 140306206)
		{
			double dRate = (EffectValue >= 0 && EffectValue < 100) ? EffectValue : 0.0;

			if (lpObj->Type == OBJ_USER)
			{
				lpObj->m_AttackSpeed = (int)((100.0 - dRate) * lpObj->m_AttackSpeed / 100.0);
				GSProtocol.GCSendAttackSpeed(lpObj->m_Index);
			}
			else
			{
				lpObj->m_AttackSpeed = (int)(lpObj->m_AttackSpeed * 100.0 / (100.0 - dRate) + 0.5);
			}
		}
		break;
	case EFFECTTYPE_HARMONY_SKILL_ATTACK:	// S22 effect 102 (dump 1403061CA..1403061F3): PlayerData+0x150 += value, players only
		if (lpObj->Type == OBJ_USER)
		{
			lpObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SKILL_ATTACK] = (WORD)(int)(lpObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SKILL_ATTACK] + (double)EffectValue);

			// the port folds m_wHarmonyRenewalEffect[8] into HJOpAddSkillAttack (HarmonyOptionRenewal::CalcCharacter, before SetNextEffect),
			// and its damage functions read that one where the dump reads PlayerData+0x150: the buff goes there too
			lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack += EffectValue;
		}
		break;
	case EFFECTTYPE_WRATH_ATTACK:	// S22 effect 93 (dump 140305690)
		lpObj->m_AttackDamageLeft += EffectValue;
		lpObj->m_AttackDamageRight += EffectValue;
		lpObj->m_AttackDamageMin += EffectValue;
		lpObj->m_AttackDamageMax += EffectValue;
		lpObj->m_AttackDamageMaxLeft += EffectValue;
		lpObj->m_AttackDamageMinLeft += EffectValue;
		lpObj->m_AttackDamageMaxRight += EffectValue;
		lpObj->m_AttackDamageMinRight += EffectValue;
		break;
	case EFFECTTYPE_WRATH_DEFENSE:	// S22 effect 94 (dump 140305690)
		lpObj->m_Defense -= EffectValue;
		break;
	case EFFECTTYPE_DEFENSE_RATE_UP:	// S22 effect 253 (dump 140305D83): saves the defense, then defense + defense * value / 100
		if (lpObj->m_PlayerData != NULL)	// PlayerData+0x11ABC (the port has no PlayerData for monsters)
		{
			lpObj->m_PlayerData->m_iBuffSavedDefense = lpObj->m_Defense;
		}
		lpObj->m_Defense = (int)((double)lpObj->m_Defense * EffectValue / 100.0 + (double)lpObj->m_Defense);
		break;
	}
}

void CBuffEffect::ClearBuffEffect(LPOBJECTSTRUCT lpObj, BYTE EffectType, int EffectValue)
{
	if(lpObj == NULL || EffectType < EFFECTTYPE_NONE)	return;

	if(lpObj->Connected < PLAYER_PLAYING)	return;

	switch(EffectType)
	{
	case EFFECTTYPE_ATTACKSPEED:
		lpObj->m_AttackSpeed -= EffectValue;
		lpObj->m_MagicSpeed -= EffectValue;
		break;
	case EFFECTTYPE_IMPROVE_DEFENSE:
		lpObj->m_Defense -= EffectValue;
		lpObj->m_MagicDefense -= EffectValue;
		break;
	case EFFECTTYPE_HP:
		lpObj->AddLife -= EffectValue;
		if(lpObj->AddLife <= 0.0)
			lpObj->AddLife = 0.0;
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield+lpObj->iMaxShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		break;
	case EFFECTTYPE_MANA:
		lpObj->AddMana -= EffectValue;
		if(lpObj->AddMana <= 0.0)
			lpObj->AddMana = 0.0;
		GSProtocol.GCManaSend(lpObj->m_Index, (lpObj->MaxMana + lpObj->AddMana), 0xFE, 0, (lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_STRENGTH:
		lpObj->AddStrength -= EffectValue;
		break;
	case EFFECTTYPE_DEXTERITY:
		EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
		lpObj->AddDexterity -= EffectValue;
		LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		break;
	case EFFECTTYPE_VITALITY:
		lpObj->AddVitality -= EffectValue;
		break;
	case EFFECTTYPE_ENERGY:
		lpObj->AddEnergy -= EffectValue;
		break;
	case EFFECTTYPE_LEADERSHIP:
		lpObj->AddLeadership -= EffectValue;
		break;
	case EFFECTTYPE_MELEEDAMAGE:
		lpObj->m_AttackDamageMaxLeft -= EffectValue;
		lpObj->m_AttackDamageMinLeft -= EffectValue;
		lpObj->m_AttackDamageMaxRight -= EffectValue;
		lpObj->m_AttackDamageMinRight -= EffectValue;
		break;
	case EFFECTTYPE_MAGICDAMAGE:
		lpObj->m_MagicDamageMin -= EffectValue;
		lpObj->m_MagicDamageMax -= EffectValue;
		break;
	case EFFECTTYPE_IMPROVE_MELEE_DEFENSE:
		lpObj->m_SkillInfo.SoulBarrierDefence -= EffectValue;
		break;
	case EFFECTTYPE_IMPROVE_MAGIC_DEFENSE:
		lpObj->m_MagicDefense -= EffectValue;
		break;
	case EFFECTTYPE_DAMAGEREFLECT:
		lpObj->DamageReflect -= EffectValue;
		break;
	case EFFECTTYPE_REDUCE_ATTACK_RATE:
		lpObj->m_AttackRating += EffectValue;
		break;
	case EFFECTTYPE_MELEE_DEFENSE_DOWN_MANA:
		lpObj->m_SkillInfo.SoulBarrierManaRate = 0;
		break;
	case EFFECTTYPE_BERSERKER_UP:
		lpObj->AddMana -= (int)( (((float)(EffectValue) * (float)(lpObj->MaxMana))) / 100.0f);
		if(lpObj->AddMana <= 0.0)
			lpObj->AddMana = 0.0;
		lpObj->Mana = ( (float)(lpObj->Mana) < ( (float)(lpObj->AddMana) + (float)(lpObj->MaxMana) ) )?( (float)(lpObj->Mana) ):( ( (float)(lpObj->AddMana) + (float)(lpObj->MaxMana) ) );
		
		GSProtocol.GCManaSend(lpObj->m_Index, (lpObj->MaxMana + lpObj->AddMana), 0xFE, 0, (lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_BERSERKER_DOWN:
		{
			float fAddLife = 0;
			float fPer = (((float)(40.0f) - (float)(EffectValue))/100.0f);

			fPer = (fPer > 0.1f)?fPer:0.1f;
			fAddLife = fPer * lpObj->MaxLife;

			lpObj->AddLife += (int)(fAddLife);

			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield+lpObj->iMaxShield);
			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}
		break;
	case EFFECTTYPE_MAGICPOWER_INC:
		lpObj->m_MagicDamageMin -= EffectValue;
		break;
	case EFFECTTYPE_MAGICPOWERMAX_INC:
		lpObj->m_MagicDamageMax -= EffectValue;
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsCriticalRateInc = 0.0;
		break;
	case EFFECTTYPE_POWER_UP:
		lpObj->m_AttackDamageMaxLeft -= EffectValue;
		lpObj->m_AttackDamageMinLeft -= EffectValue;
		lpObj->m_AttackDamageMaxRight -= EffectValue;
		lpObj->m_AttackDamageMinRight -= EffectValue;

		lpObj->m_MagicDamageMin -= EffectValue;
		lpObj->m_MagicDamageMax -= EffectValue;

		lpObj->m_CurseDamageMin -= EffectValue;
		lpObj->m_CurseDamageMax -= EffectValue;
		break;
	case EFFECTTYPE_GUARD_UP:
		lpObj->m_Defense -= EffectValue;
		break;
	case EFFECTTYPE_AG_UP:
		lpObj->AddBP -= EffectValue * (lpObj->Level + lpObj->m_PlayerData->MasterLevel);
		GSProtocol.GCManaSend(lpObj->m_Index, (lpObj->MaxMana + lpObj->AddMana), 0xFE, 0, (lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_SD_UP:
		lpObj->iAddShield -= EffectValue * (lpObj->Level + lpObj->m_PlayerData->MasterLevel);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield+lpObj->iMaxShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		break;
	case EFFECTTYPE_SD_UP_VALUE:
		lpObj->iAddShield -= EffectValue;
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife+lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield+lpObj->iMaxShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		break;
	case EFFECTTYPE_AG_UP_VALUE:
		lpObj->AddBP -= EffectValue;
		GSProtocol.GCManaSend(lpObj->m_Index, (lpObj->MaxMana + lpObj->AddMana), 0xFE, 0, (lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_IMPROVE_DEFENSE_RATE:
		lpObj->m_SuccessfulBlocking -= EffectValue;
		break;
	case EFFECTTYPE_DECREASE_DEFENSE_RATE:
		lpObj->m_SuccessfulBlocking += EffectValue;
		break;
	case EFFECTTYPE_ELF_BLESS:
		{
			PMSG_USE_STAT_FRUIT pMsg;
			PHeadSetB((LPBYTE)&pMsg, 0x2C, sizeof(pMsg));
			pMsg.result = 0x12;
			pMsg.btStatValue = EffectValue;
			pMsg.btFruitType = 0x07;
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		}
		break;
	case EFFECTTYPE_BLIND:
		lpObj->m_bBlind = false;
		break;
	case EFFECTTYPE_REDUCE_HP_HALF:	// S22 EffectType 81 (dump 140306C62)
		{
			double dRate = (EffectValue >= 0 && EffectValue < 100) ? EffectValue : 0.0;

			lpObj->AddLife = (int)(lpObj->AddLife * 100.0 / (100.0 - dRate) + 0.5);
			lpObj->MaxLife = lpObj->MaxLife * 100.0 / (100.0 - dRate);

			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->MaxLife + lpObj->AddLife, 0xFE, 0, lpObj->iMaxShield + lpObj->iAddShield);
			GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		}
		break;
	case EFFECTTYPE_REDUCE_MP_HALF:	// S22 EffectType 82 (dump 140306CC6): only resends the max mana (CalcCharacter rebuilds it)
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->AddMana + lpObj->MaxMana, 0xFE, 0, lpObj->MaxBP + lpObj->AddBP);
		GSProtocol.GCManaSend(lpObj->m_Index, lpObj->Mana, 0xFF, 0, lpObj->BP);
		break;
	case EFFECTTYPE_REDUCE_SD_HALF:	// S22 EffectType 83 (dump 140306CE3): only resends the max life / SD
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->AddLife + lpObj->MaxLife, 0xFE, 0, lpObj->iMaxShield + lpObj->iAddShield);
		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
		break;
	case EFFECTTYPE_REDUCE_ATTACK_SPEED_RATE:	// S22 EffectType 84 (dump 140307030)
		{
			double dRate = (EffectValue >= 0 && EffectValue < 100) ? EffectValue : 0.0;

			if (lpObj->Type == OBJ_USER)
			{
				lpObj->m_AttackSpeed = (int)(lpObj->m_AttackSpeed * 100.0 / (100.0 - dRate) + 0.5);
				GSProtocol.GCSendAttackSpeed(lpObj->m_Index);
			}
			else
			{
				lpObj->m_AttackSpeed = (int)((100.0 - dRate) * lpObj->m_AttackSpeed / 100.0 + 0.5);
			}
		}
		break;
	case EFFECTTYPE_HARMONY_SKILL_ATTACK:	// S22 effect 102 (dump 140306FAB..140306FD4): PlayerData+0x150 -= value, players only
		if (lpObj->Type == OBJ_USER)
		{
			lpObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SKILL_ATTACK] = (WORD)(int)(lpObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SKILL_ATTACK] - (double)EffectValue);
			lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack -= EffectValue;	// the port fold (see SetBuffEffect)
		}
		break;
	case EFFECTTYPE_DEATH_ON_CLEAR:	// S22 effect 104 (dump 140306FE7..14030701F): life 0, then the kill by the last attacker
		lpObj->Life = 0.0;

		if (lpObj->lpAttackObj != NULL)
		{
			gObjLifeCheck(lpObj, lpObj->lpAttackObj, 100, 0, 0, 0, 0, 0, 0);
		}
		break;
	case EFFECTTYPE_WRATH_ATTACK:	// S22 effect 93 (dump 1403064A0)
		lpObj->m_AttackDamageLeft -= EffectValue;
		lpObj->m_AttackDamageRight -= EffectValue;
		lpObj->m_AttackDamageMin -= EffectValue;
		lpObj->m_AttackDamageMax -= EffectValue;
		lpObj->m_AttackDamageMaxLeft -= EffectValue;
		lpObj->m_AttackDamageMinLeft -= EffectValue;
		lpObj->m_AttackDamageMaxRight -= EffectValue;
		lpObj->m_AttackDamageMinRight -= EffectValue;
		break;
	case EFFECTTYPE_WRATH_DEFENSE:	// S22 effect 94 (dump 1403064A0)
		lpObj->m_Defense += EffectValue;
		break;
	case EFFECTTYPE_DEFENSE_RATE_UP:	// S22 effect 253 (dump 1403070AA): the saved defense comes back
		if (lpObj->m_PlayerData != NULL)
		{
			lpObj->m_Defense = lpObj->m_PlayerData->m_iBuffSavedDefense;
		}
		break;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140307280: per-tick effect dispatch (called twice per buff by gObjCheckBuffEffectList 140308950): 0x12 -> 140307330, 0x13 -> 1403074C0, 0x50 -> 1403075F0, 0x59 -> 1403077A0
// S22 IGC.GameServer_R_dump.exe sub_140307280: DOUBLE source value; explicit INT32/Poison BYTE truncation, but full DOUBLE for IceDot89.
// Current48slot callers provide signed32 values converted to DOUBLE; this restores their full IceDot range without changing the other effects.
void CBuffEffect::SetActiveBuffEffect(LPOBJECTSTRUCT lpObj, BYTE EffectType, double EffectValue)
{
	if (EffectType <= EFFECTTYPE_NONE)
	{
		return;
	}

	switch (EffectType)
	{
		case EFFECTTYPE_GIVE_DMG_TICK:
		{
			this->GiveDamageEffect(lpObj, (int)EffectValue);
			break;
		}
		case EFFECTTYPE_POISON_DMG_TICK:
		{
			this->PoisonEffect(lpObj, (BYTE)(int)EffectValue);
			break;
		}
		case EFFECTTYPE_ICE_DMG_TICK:
		{
			this->IceDotEffect(lpObj, EffectValue);
			break;
		}
		case EFFECTTYPE_FILLHP:
		{
			this->GiveDamageFillHPEffect(lpObj, (int)EffectValue);
			break;
		}
	}
}

void CBuffEffect::GiveDamageEffect(class OBJECTSTRUCT* lpObj, int Damage)
{
	if (g_DevilSquareNormal.IsGoblinMonster(lpObj->Class) == TRUE)	// dump 140307330: the Chaos Goblin takes 1
	{
		Damage = 1;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISIBLE2) == true)	// dump 140307349: no tick damage while immune (buff 133)
	{
		return;
	}

	int DecreaseHealthPoint = 0;
	int DecreaseShiledPoint = 0;

	DecreaseHealthPoint = Damage;
	DecreaseShiledPoint = DecreaseHealthPoint;

	if(lpObj->Live == 0)	return;

	if( lpObj->lpAttackObj != NULL &&
		lpObj->Type == OBJ_USER && lpObj->m_bOffLevel == FALSE && lpObj->lpAttackObj->Type == OBJ_USER)
	{
		DecreaseShiledPoint = 90 * DecreaseHealthPoint / 100;
		DecreaseHealthPoint -= DecreaseShiledPoint;

		if(lpObj->iShield-DecreaseShiledPoint > 0)
		{
			lpObj->iShield -= DecreaseShiledPoint;
			lpObj->Life -= DecreaseHealthPoint;
		}
		else
		{
			DecreaseHealthPoint += DecreaseShiledPoint - lpObj->iShield;
			DecreaseShiledPoint = lpObj->iShield;
			lpObj->Life -= DecreaseHealthPoint;
			lpObj->iShield = 0;
		}
	}
	else
	{
		DecreaseShiledPoint = 0;
		lpObj->Life -= DecreaseHealthPoint;
	}

	if(lpObj->Life < 0.0f)
	{
		lpObj->Life = 0.0f;
	}

	if(lpObj->lpAttackObj != NULL)
	{
		gObjLifeCheck(lpObj, lpObj->lpAttackObj, DecreaseHealthPoint, 3, 0, 0, 0, DecreaseShiledPoint, 0);
	}
}

void CBuffEffect::PoisonEffect(LPOBJECTSTRUCT lpObj, BYTE PoisonRate)
{
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISIBLE2) == true)	// dump 1403074CE: no tick damage while immune (buff 133)
	{
		return;
	}

	int DecreaseHealthPoint = 0;
	int DecreaseShiledPoint = 0;

	DecreaseHealthPoint = (((int)(PoisonRate)* lpObj->Life) / 100);

	if (g_DevilSquareNormal.IsGoblinMonster(lpObj->Class) == TRUE)	// dump 1403074C0
	{
		DecreaseHealthPoint = 1;
	}

	DecreaseShiledPoint = DecreaseHealthPoint;

	if(lpObj->lpAttackObj != NULL && 
		lpObj->Type == OBJ_USER && lpObj->m_bOffLevel == FALSE && lpObj->lpAttackObj->Type == OBJ_USER)
	{
		if(lpObj->iShield-DecreaseShiledPoint > 0)
		{
			lpObj->iShield -= DecreaseShiledPoint;
			DecreaseHealthPoint = 0;
		}
		else
		{
			DecreaseHealthPoint = DecreaseShiledPoint - lpObj->iShield;
			DecreaseShiledPoint = lpObj->iShield;
			lpObj->Life -= DecreaseHealthPoint;
			lpObj->iShield = 0;
		}
	}
	else
	{
		lpObj->Life -= DecreaseHealthPoint;
		DecreaseShiledPoint = 0;
	}
	
	if(lpObj->Life < 0.0f)
	{
		lpObj->Life = 0.0f;
	}

	if(lpObj->lpAttackObj != NULL)
	{
		gObjLifeCheck(lpObj, lpObj->lpAttackObj, DecreaseHealthPoint, 2, 0, 0, 1, DecreaseShiledPoint, 0);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403077A0: EffectType 0x59 tick, IceRate % of the current life.
// Original defect not reproduced: in PvP the dump subtracts the full damage from the shield AND from the life
// (life loses 2 * damage - shield when the shield runs out) because it never removes the shield part from the
// life damage; we keep the poison rule (1403074C0): the shield absorbs first and only the excess reaches the life.
// S22 IGC.GameServer_R_dump.exe sub_1403077A0: DOUBLE percentage of current life at1403077B1..1403077C4.
// Preserve the existing authorized SDK PvP correction: shield absorbs first; the original double-subtracted damage is not restored.
void CBuffEffect::IceDotEffect(LPOBJECTSTRUCT lpObj, double IceRate)
{
	int DecreaseHealthPoint = (int)((lpObj->Life * IceRate) / 100.0);

	if (g_DevilSquareNormal.IsGoblinMonster(lpObj->Class) == TRUE) // dump 1403077C8: the Chaos Goblin takes 1
	{
		DecreaseHealthPoint = 1;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISIBLE2) == true) // dump 1403077D7: no tick damage while immune (buff 133)
	{
		return;
	}

	int DecreaseShiledPoint = DecreaseHealthPoint;

	if (lpObj->lpAttackObj != NULL && lpObj->Type == OBJ_USER && lpObj->lpAttackObj->Type == OBJ_USER)
	{
		if (lpObj->iShield - DecreaseShiledPoint > 0)
		{
			lpObj->iShield -= DecreaseShiledPoint;
			DecreaseHealthPoint = 0;
		}
		else
		{
			DecreaseHealthPoint = DecreaseShiledPoint - lpObj->iShield;
			DecreaseShiledPoint = lpObj->iShield;
			lpObj->Life -= DecreaseHealthPoint;
			lpObj->iShield = 0;
		}
	}
	else
	{
		lpObj->Life -= DecreaseHealthPoint;
		DecreaseShiledPoint = 0;
	}

	if (lpObj->Life < 0.0f)
	{
		lpObj->Life = 0.0f;
	}

	if (lpObj->lpAttackObj != NULL)
	{
		gObjLifeCheck(lpObj, lpObj->lpAttackObj, DecreaseHealthPoint, 3, 0, 0, 0, DecreaseShiledPoint, 0); // dump 140307863: DamageSendType 3
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403075F0: EffectType 0x50 tick (90 % to the shield in PvP); with the Vampiric buff 145 the target refills the dealt life
void CBuffEffect::GiveDamageFillHPEffect(LPOBJECTSTRUCT lpObj, int Damage)
{
	if (g_DevilSquareNormal.IsGoblinMonster(lpObj->Class) == TRUE)	// dump 140307601
	{
		Damage = 1;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISIBLE2) == true)	// dump 14030761A: no tick damage while immune (buff 133)
	{
		return;
	}

	int DecreaseHealthPoint = 0;
	int DecreaseShiledPoint = 0;

	DecreaseHealthPoint = Damage;
	DecreaseShiledPoint = DecreaseHealthPoint;

	if (lpObj->Live == 0)	return;

	if (lpObj->lpAttackObj != NULL &&
		lpObj->Type == OBJ_USER && lpObj->lpAttackObj->Type == OBJ_USER)
	{
		DecreaseShiledPoint = 90 * DecreaseHealthPoint / 100;
		DecreaseHealthPoint -= DecreaseShiledPoint;

		if (lpObj->iShield - DecreaseShiledPoint > 0)
		{
			lpObj->iShield -= DecreaseShiledPoint;
			lpObj->Life -= DecreaseHealthPoint;
		}
		else
		{
			DecreaseHealthPoint += DecreaseShiledPoint - lpObj->iShield;
			DecreaseShiledPoint = lpObj->iShield;
			lpObj->Life -= DecreaseHealthPoint;
			lpObj->iShield = 0;
		}
	}
	else
	{
		DecreaseShiledPoint = 0;
		lpObj->Life -= DecreaseHealthPoint;
	}

	if (lpObj->Life < 0.0f)
	{
		lpObj->Life = 0.0f;
	}

	if (lpObj->lpAttackObj != NULL)
	{
		gObjLifeCheck(lpObj, lpObj->lpAttackObj, DecreaseHealthPoint, 3, 0, 0, 0, DecreaseShiledPoint, 0);
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_VAMPIRIC) == true)	// dump 140307702: buff 0x91, not Bleeding 0x89
	{
		int value1 = 0, value2 = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_VAMPIRIC, &value1, &value2);

		if (ObjectMaxRange(value2) == false)	return;

		LPOBJ lpTarget = &gObj[value2];

		if ((lpObj->AddLife + lpObj->MaxLife) >= (lpObj->Life+DecreaseHealthPoint))
		{
			lpObj->Life += DecreaseHealthPoint;
		}

		else
		{
			lpObj->Life = lpObj->AddLife + lpObj->MaxLife;
		}

		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
	}
}

void CBuffEffect::SetPrevEffect(LPOBJECTSTRUCT lpObj)
{
	if(lpObj == NULL)	return;

	int BuffCount = 0;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex == BUFFTYPE_NONE) continue;

		switch(lpObj->m_BuffEffectList[i].EffectType1)
		{
		case EFFECTTYPE_HP:
		case EFFECTTYPE_MANA:
		case EFFECTTYPE_STRENGTH:
		case EFFECTTYPE_DEXTERITY:
		case EFFECTTYPE_VITALITY:
		case EFFECTTYPE_ENERGY:
		case EFFECTTYPE_LEADERSHIP:
		case EFFECTTYPE_DAMAGEREFLECT:
		case EFFECTTYPE_SD_UP:
		case EFFECTTYPE_AG_UP:
		case EFFECTTYPE_SD_UP_VALUE:
		case EFFECTTYPE_AG_UP_VALUE:
		case EFFECTTYPE_REDUCE_MP_HALF:	// S22 (dump 1403078A0 / 140307BC0)
		case EFFECTTYPE_REDUCE_SD_HALF:
			BuffCount++;
			SetBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType1, lpObj->m_BuffEffectList[i].EffectValue1);
			break;
		default:
			break;
		}

		switch(lpObj->m_BuffEffectList[i].EffectType2)
		{
		case EFFECTTYPE_HP:
		case EFFECTTYPE_MANA:
		case EFFECTTYPE_STRENGTH:
		case EFFECTTYPE_DEXTERITY:
		case EFFECTTYPE_VITALITY:
		case EFFECTTYPE_ENERGY:
		case EFFECTTYPE_LEADERSHIP:
		case EFFECTTYPE_DAMAGEREFLECT:
		case EFFECTTYPE_SD_UP:
		case EFFECTTYPE_AG_UP:
		case EFFECTTYPE_SD_UP_VALUE:
		case EFFECTTYPE_AG_UP_VALUE:
		case EFFECTTYPE_REDUCE_MP_HALF:	// S22 (dump 1403078A0 / 140307BC0)
		case EFFECTTYPE_REDUCE_SD_HALF:
			BuffCount++;
			SetBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType2, lpObj->m_BuffEffectList[i].EffectValue2);
			break;
		default:
			break;
		}
	}
}

void CBuffEffect::SetNextEffect(LPOBJECTSTRUCT lpObj)
{
	if(lpObj == NULL)	return;

	int BuffCount = 0;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex == BUFFTYPE_NONE) continue;

		switch(lpObj->m_BuffEffectList[i].EffectType1)
		{
		case EFFECTTYPE_HP:
		case EFFECTTYPE_MANA:
		case EFFECTTYPE_STRENGTH:
		case EFFECTTYPE_DEXTERITY:
		case EFFECTTYPE_VITALITY:
		case EFFECTTYPE_ENERGY:
		case EFFECTTYPE_LEADERSHIP:
		case EFFECTTYPE_DAMAGEREFLECT:
		case EFFECTTYPE_SD_UP:
		case EFFECTTYPE_AG_UP:
		case EFFECTTYPE_SD_UP_VALUE:
		case EFFECTTYPE_AG_UP_VALUE:
		case EFFECTTYPE_REDUCE_HP_HALF:	// S22: only when the buff is added and by SetRateEffect (dump 140307A30)
		case EFFECTTYPE_REDUCE_MP_HALF:	// S22: SetPrevEffect (dump 140307A30 skips 81..84)
		case EFFECTTYPE_REDUCE_SD_HALF:
		case EFFECTTYPE_REDUCE_ATTACK_SPEED_RATE:
			break;
		default:
			BuffCount++;
			SetBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType1, lpObj->m_BuffEffectList[i].EffectValue1);
			break;
		}

		switch(lpObj->m_BuffEffectList[i].EffectType2)
		{
		case EFFECTTYPE_HP:
		case EFFECTTYPE_MANA:
		case EFFECTTYPE_STRENGTH:
		case EFFECTTYPE_DEXTERITY:
		case EFFECTTYPE_VITALITY:
		case EFFECTTYPE_ENERGY:
		case EFFECTTYPE_LEADERSHIP:
		case EFFECTTYPE_DAMAGEREFLECT:
		case EFFECTTYPE_SD_UP:
		case EFFECTTYPE_AG_UP:
		case EFFECTTYPE_SD_UP_VALUE:
		case EFFECTTYPE_AG_UP_VALUE:
		case EFFECTTYPE_REDUCE_HP_HALF:	// S22: only when the buff is added and by SetRateEffect (dump 140307A30)
		case EFFECTTYPE_REDUCE_MP_HALF:	// S22: SetPrevEffect (dump 140307A30 skips 81..84)
		case EFFECTTYPE_REDUCE_SD_HALF:
		case EFFECTTYPE_REDUCE_ATTACK_SPEED_RATE:
			break;
		default:
			BuffCount++;
			SetBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType2, lpObj->m_BuffEffectList[i].EffectValue2);
			break;
		}
	}
}

void CBuffEffect::ClearPrevEffect(LPOBJECTSTRUCT lpObj)
{
	if(lpObj == NULL)	return;

	int BuffCount = 0;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex == BUFFTYPE_NONE) continue;

		switch(lpObj->m_BuffEffectList[i].EffectType1)
		{
		case EFFECTTYPE_HP:
		case EFFECTTYPE_MANA:
		case EFFECTTYPE_STRENGTH:
		case EFFECTTYPE_DEXTERITY:
		case EFFECTTYPE_VITALITY:
		case EFFECTTYPE_ENERGY:
		case EFFECTTYPE_LEADERSHIP:
		case EFFECTTYPE_DAMAGEREFLECT:
		case EFFECTTYPE_SD_UP:
		case EFFECTTYPE_AG_UP:
		case EFFECTTYPE_SD_UP_VALUE:
		case EFFECTTYPE_AG_UP_VALUE:
		case EFFECTTYPE_REDUCE_MP_HALF:	// S22 (dump 1403078A0 / 140307BC0)
		case EFFECTTYPE_REDUCE_SD_HALF:
			BuffCount++;
			ClearBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType1, lpObj->m_BuffEffectList[i].EffectValue1);
			break;
		default:
			break;
		}

		switch(lpObj->m_BuffEffectList[i].EffectType2)
		{
		case EFFECTTYPE_HP:
		case EFFECTTYPE_MANA:
		case EFFECTTYPE_STRENGTH:
		case EFFECTTYPE_DEXTERITY:
		case EFFECTTYPE_VITALITY:
		case EFFECTTYPE_ENERGY:
		case EFFECTTYPE_LEADERSHIP:
		case EFFECTTYPE_DAMAGEREFLECT:
		case EFFECTTYPE_SD_UP:
		case EFFECTTYPE_AG_UP:
		case EFFECTTYPE_SD_UP_VALUE:
		case EFFECTTYPE_AG_UP_VALUE:
		case EFFECTTYPE_REDUCE_MP_HALF:	// S22 (dump 1403078A0 / 140307BC0)
		case EFFECTTYPE_REDUCE_SD_HALF:
			BuffCount++;
			ClearBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType2, lpObj->m_BuffEffectList[i].EffectValue2);
			break;
		default:
			break;
		}
	}
}

// dump 140307D50 (called once by CalcCharacter 140584F02, after the VIP gauge block): applies again the max life / attack speed
// reductions (EffectType 81 / 84) of the active buffs, which SetNextEffect skips
void CBuffEffect::SetRateEffect(LPOBJECTSTRUCT lpObj)
{
	if (lpObj == NULL)
	{
		return;
	}

	for (int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if (lpObj->m_BuffEffectList[i].BuffIndex == BUFFTYPE_NONE)
		{
			continue;
		}

		if (lpObj->m_BuffEffectList[i].EffectType1 == EFFECTTYPE_REDUCE_HP_HALF || lpObj->m_BuffEffectList[i].EffectType1 == EFFECTTYPE_REDUCE_ATTACK_SPEED_RATE)
		{
			this->SetBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType1, lpObj->m_BuffEffectList[i].EffectValue1);
		}

		if (lpObj->m_BuffEffectList[i].EffectType2 == EFFECTTYPE_REDUCE_HP_HALF || lpObj->m_BuffEffectList[i].EffectType2 == EFFECTTYPE_REDUCE_ATTACK_SPEED_RATE)
		{
			this->SetBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType2, lpObj->m_BuffEffectList[i].EffectValue2);
		}
	}
}

struct PMSG_REQ_GUILD_PERIODBUFF_INSERT
{
	PBMSG_HEAD2 head;
	char szGuildName[MAX_GUILD_LEN+1];
	WORD wBuffIndex;
	char btEffectType1;
	char btEffectType2;
	DWORD dwDuration;
	time_t lExpireDate;
};

void CBuffEffect::RequestGuildPeriodBuffInsert(char *szGuildName, _tagPeriodBuffInfo *lpBuffInfo)
{
	PMSG_REQ_GUILD_PERIODBUFF_INSERT pMsg;

	memcpy(pMsg.szGuildName, szGuildName, MAX_GUILD_LEN+1);
	pMsg.wBuffIndex = lpBuffInfo->wBuffIndex;
	pMsg.btEffectType1 = lpBuffInfo->btEffectType1;
	pMsg.btEffectType2 = lpBuffInfo->btEffectType2;
	pMsg.dwDuration = lpBuffInfo->lDuration;
	pMsg.lExpireDate = g_PeriodItemEx.GetExpireDate(lpBuffInfo->lDuration);
	PHeadSubSetB((LPBYTE)&pMsg, 0x54, 0x01, sizeof(pMsg));	// dump 140307E5E (0x53 is the server group whisper of the ExDataServer)
 
	wsExDbCli.DataSend((char*)&pMsg, pMsg.head.size);
  
	g_Log.Add("[PeriodBuff][Insert] Request Insert Guild PeriodBuff. GuildName : %s, BuffIndex : %d, Duration : %d, lExpireDate : %d",
		szGuildName, lpBuffInfo->wBuffIndex, lpBuffInfo->lDuration, pMsg.lExpireDate);
}

struct PMSG_REQ_GUILD_PERIODBUFF_DELETE
{
	PBMSG_HEAD2 head;
	char btGuildCnt;
	WORD wBuffIndex[5];
};

void CBuffEffect::RequestGuildPeriodBuffDelete(WORD *wBuffIndex, char btGuildCnt)
{
	PMSG_REQ_GUILD_PERIODBUFF_DELETE pMsg;

	for ( int i = 0; i < btGuildCnt; ++i )
		pMsg.wBuffIndex[i] = wBuffIndex[i];

	pMsg.btGuildCnt = btGuildCnt;
	PHeadSubSetB((LPBYTE)&pMsg, 0x54, 0x02, sizeof(pMsg));	// the ExDataServer 54:02; the GS dump (140307F54) still sends 53:02, its whisper head

	wsExDbCli.DataSend((char*)&pMsg, pMsg.head.size);
	g_Log.Add("[PeriodBuff][Delete] Request All Delete Guild PeriodBuff");
}

struct PMSG_REQ_PERIODBUFF_DELETE
{
	PBMSG_HEAD2 head;
	WORD wUserIndex;
	WORD wBuffIndex;
	char szCharacterName[11];
};

void CBuffEffect::RequestPeriodBuffDelete(OBJECTSTRUCT *lpObj, WORD wBuffIndex)
{
	PMSG_REQ_PERIODBUFF_DELETE pMsg;

	pMsg.wUserIndex = lpObj->m_Index;
	pMsg.wBuffIndex = wBuffIndex;
	memcpy(pMsg.szCharacterName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	PHeadSubSetB((LPBYTE)&pMsg, 0xE4, 2, sizeof(pMsg));
  
	wsDataCli.DataSend((char*)&pMsg, pMsg.head.size);
	g_Log.Add("[PeriodBuff][Delete] Request Delete PeriodBuff. User Id : %s(%d), Name : %s, BuffIndex : %d", lpObj->AccountID, lpObj->DBNumber, lpObj->Name, wBuffIndex);
}

void CBuffEffect::RequestPeriodBuffDelete(char *szName, WORD wBuffIndex)
{
	PMSG_REQ_PERIODBUFF_DELETE pMsg;

	pMsg.wUserIndex = 0;
	pMsg.wBuffIndex = wBuffIndex;
	memcpy(pMsg.szCharacterName, szName, MAX_ACCOUNT_LEN + 1);
	PHeadSubSetB((LPBYTE)&pMsg, 0xE4, 2, sizeof(pMsg));

	wsDataCli.DataSend((char*)&pMsg, pMsg.head.size);
	g_Log.Add("[PeriodBuff][Delete] Request Delete PeriodBuff.Name : %s, BuffIndex : %d", szName, wBuffIndex);
}

struct PMSG_REQ_PERIODBUFF_INSERT
{
	PBMSG_HEAD2 head;
	WORD wUserIndex;
	char szCharacterName[MAX_ACCOUNT_LEN+1];
	WORD wBuffIndex;
	char btEffectType1;
	char btEffectType2;
	DWORD dwDuration;
	time_t lExpireDate;
};

void CBuffEffect::RequestPeriodBuffInsert(OBJECTSTRUCT *lpObj, _tagPeriodBuffInfo *lpBuffInfo)
{
	PMSG_REQ_PERIODBUFF_INSERT pMsg; 

	pMsg.wUserIndex = lpObj->m_Index;
	memcpy(pMsg.szCharacterName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	pMsg.wBuffIndex = lpBuffInfo->wBuffIndex;
	pMsg.btEffectType1 = lpBuffInfo->btEffectType1;
	pMsg.btEffectType2 = lpBuffInfo->btEffectType2;
	pMsg.dwDuration = lpBuffInfo->lDuration;
	pMsg.lExpireDate = g_PeriodItemEx.GetExpireDate(lpBuffInfo->lDuration);
	PHeadSubSetB((LPBYTE)&pMsg, 0xE4, 1, sizeof(pMsg));

	wsDataCli.DataSend((char*)&pMsg, pMsg.head.size);
	g_Log.Add("[PeriodBuff][Insert] Request Insert PeriodBuff. User Id : %s(%d), Name : %s, BuffIndex : %d, Duration %d, lExpireDate%d",
	lpObj->AccountID, lpObj->DBNumber, lpObj->Name, lpBuffInfo->wBuffIndex, lpBuffInfo->lDuration, pMsg.lExpireDate);
}

struct PMSG_REQ_PERIODBUFF_SELECT
{
	PBMSG_HEAD2 head;
	WORD wUserIndex;
	char szCharacterName[MAX_ACCOUNT_LEN+1];
};

void CBuffEffect::RequestPeriodBuffSelect(OBJECTSTRUCT *lpObj)
{
	PMSG_REQ_PERIODBUFF_SELECT pMsg;

	pMsg.wUserIndex = lpObj->m_Index;
	memcpy(pMsg.szCharacterName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	PHeadSubSetB((LPBYTE)&pMsg, 0xE4, 3, sizeof(pMsg));

	wsDataCli.DataSend((char*)&pMsg, pMsg.head.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1403082C0; DS sub_14001EEF0 copies the requested11-byte name at1EF34..1EF51.
// Local identity correction compares the existing10-byte character identity before applying an asynchronous response to a reusable player index.
// Existing range/framing/expiry guards remain; a different character retains its active buff unchanged.
void CBuffEffect::DGPeriodItemExSelect(PMSG_ANS_PERIODBUFF_SELECT* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(PMSG_ANS_PERIODBUFF_SELECT))
	{
		return;
	}

	if (lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xE4 || lpMsg->h.subcode != 0x03)
	{
		return;
	}

	if (ObjectMaxRange(lpMsg->wUserIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->wUserIndex];

	if (lpObj->Connected < PLAYER_LOGGED)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (memcmp(lpObj->Name, lpMsg->szCharacterName, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	if (g_ArcaBattle.IsArcaBattleServer() == FALSE && lpMsg->wBuffIndex == 184)
	{
		return;
	}

	if (lpMsg->lExpireDate <= 0)
	{
		return;
	}

	LPPERIOD_BUFF_EFFECT_INFO lpPeriBuff = g_BuffEffectSlot.GetPeriodBuffInfo(lpMsg->wBuffIndex);
	time_t lLeftDate = g_PeriodItemEx.GetLeftDate(lpMsg->lExpireDate);

	if (lLeftDate <= 0 || lLeftDate > INT_MAX)
	{
		return;
	}

	if (lpPeriBuff == NULL)
	{
		if (g_BuffOverride.IsEnable() == true)	// dump 1403082C0: the BuffOverride.xml buffs of the resets
		{
			g_BuffOverride.RestoreBuff(lpObj, lpMsg->wBuffIndex, (int)lLeftDate);
		}

		return;
	}

	if (gObjAddPeriodBuffEffect(lpObj, lpPeriBuff, lLeftDate) == FALSE)
	{
		g_Log.Add("[PeriodBuff][Error][Select] Answer Select PeriodBuff. User Id : %s(%d), Name : %s, BuffIndex : %d Type1 : %d Type2 : %d ExpireDate : %I64d ResultCode : %d",
			lpObj->AccountID, lpObj->DBNumber, lpObj->Name, lpMsg->wBuffIndex, lpMsg->btEffectType1, lpMsg->btEffectType2, lpMsg->lExpireDate, lpMsg->btResultCode);
	}

	else
	{
		g_Log.Add("[PeriodBuff][Select] Answer Select PeriodBuff. User Id : %s(%d), Name : %s, BuffIndex : %d Type1 : %d Type2 : %d ExpireDate : %I64d ResultCode : %d",
			lpObj->AccountID, lpObj->DBNumber, lpObj->Name, lpMsg->wBuffIndex, lpMsg->btEffectType1, lpMsg->btEffectType2, lpMsg->lExpireDate, lpMsg->btResultCode);
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

