//////////////////////////////////////////////////////////////////////
// BondSkill.cpp
#include "stdafx.h"
#include "BondSkill.h"
#include "user.h"
#include "protocol.h"
#include "GameMain.h"
#include "MapClass.h"
#include "PartyClass.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "ExpManager.h"
#include "LuaSkill.h"
#include "configread.h"
#include "classdef.h"
#include "TLog.h"

CBondSkill g_BondSkill;

CBondSkill::CBondSkill()
{
}

CBondSkill::~CBondSkill()
{
}

void CBondSkill::CGReqBondAttack(BYTE * aRecv, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)	// dump 140620879
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_REQ_BOND_ATTACK * lpMsg = (PMSG_REQ_BOND_ATTACK *)aRecv;

	if (lpObj->Type != OBJ_USER || lpMsg->h.subcode != 0x10)	// dump 1406208AC / 1406208B7
	{
		return;
	}

	if (lpMsg->Count < 1)	// dump 1406208C7
	{
		g_Log.Add("error-L3 %s %d", __FILE__, __LINE__);
		return;
	}

	if (lpMsg->Count > BOND_MAX_TARGET)	// dump 1406208F4
	{
		lpMsg->Count = BOND_MAX_TARGET;
	}

	BYTE attr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);	// dump 14062090B / 140620925

	if ((attr & 1) == 1)	// safe zone
	{
		gObjSetPosition(aIndex, lpObj->X, lpObj->Y);	// dump 140620933
		return;
	}

	// dump 140620945: the dump compares a global (141DFFDAC, written by no visible code: virtualized or unrecovered)
	// with 2022 and logs it as the skill number. TODO(S22): unrecovered; the port takes the skill number of the packet
	// (+4 / +6 as in PMSG_BEATTACK_COUNT) and, as a port addition, only accepts it while the attacker holds buff 340
	// (the cord only exists then) so a client cannot put the damage tick on monsters at will.
	int iSkill = MAKE_NUMBERW(lpMsg->MagicNumberH, lpMsg->MagicNumberL);

	if (iSkill != SKILL_BOND || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BOND) == false)
	{
		return;
	}

	PMSG_BEATTACK * lpTarget = (PMSG_BEATTACK *)&aRecv[sizeof(PMSG_REQ_BOND_ATTACK)];
	int iTargets[BOND_MAX_TARGET] = { 0 };
	int iCount = lpMsg->Count;

	// dump 140620990: target list + distance log between the first target and the others
	for (int i = 0; i < iCount; i++)
	{
		iTargets[i] = MAKE_NUMBERW(lpTarget[i].NumberH, lpTarget[i].NumberL);

		if (ObjectMaxRange(iTargets[i]) == false || i < 1)
		{
			continue;
		}

		int iDistance = ObjectMaxRange(iTargets[0]) ? gObjCalDistanceTX(&gObj[iTargets[0]], &gObj[iTargets[i]]) : 0;	// dump 14069FED0 (TX / TY)

		if (gObj[iTargets[i]].Type == OBJ_MONSTER && iDistance > 10)	// dump 1406209C9
		{
			g_Log.Add("User Hack Detected [%s][%s] Skill: %d, Monster Distance: %d, Cnt:%d",
				lpObj->AccountID, lpObj->Name, iSkill, iDistance, iCount);
		}
	}

	// dump 140620A50
	for (int i = 0; i < iCount; i++)
	{
		// dump bug: the target pointer only moves on when the target is too far (140620A8B), so the dump hits the first
		// near target and then stops on the duplicate check; the port reads each entry
		int iTarget = MAKE_NUMBERW(lpTarget[i].NumberH, lpTarget[i].NumberL);

		if (ObjectMaxRange(iTarget) == false)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[iTarget];

		if (gObjCalDistance(lpObj, lpTargetObj) > BOND_TARGET_DISTANCE)	// dump 140620A81
		{
			continue;
		}

		for (int j = 0; j < iCount; j++)	// dump 140620A94: a target listed twice ends the request
		{
			if (j != i && iTargets[j] == iTarget)
			{
				return;
			}
		}

		if (lpTargetObj->Type == OBJ_USER)	// dump 140620AC7
		{
			continue;
		}

		if (iTarget >= g_ConfigRead.server.GetObjectMax() - 1)	// dump 140620AD3
		{
			continue;
		}

		bool bUsed = gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BOND_MONSTERS);	// dump 140620B04

		lpTargetObj->lpAttackObj = lpObj;	// dump 140620B09 (obj+0x940): owner of the damage tick

		if (bUsed == true)
		{
			gObjChangeBuffValidTime(lpTargetObj, BUFFTYPE_BOND_MONSTERS, 1);	// dump 140620B20
		}
		else
		{
			int iSkillEffect = 0;
			int iDuration = 0;

			// dump 140620B7D: Bond_Dot(oPlayer, oTarget, MagicDamageMin, MagicDamageMax) -> SkillEffect, Duration
			g_LuaSkill.Call(lpObj->Class, "Bond_Dot", "uuii>ii", lpObj, lpTargetObj, lpObj->m_MagicDamageMin, lpObj->m_MagicDamageMax, &iSkillEffect, &iDuration);
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BOND_MONSTERS, EFFECTTYPE_GIVE_DMG_TICK, iSkillEffect, 0, 0, iDuration);	// dump 140620BB9
		}

		GSProtocol.GCMagicAttackNumberSend(lpObj, SKILL_BOND, iTarget, 1);	// dump 140620BD6
	}
}

void CBondSkill::SecondProc(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj) == FALSE)	// dump 1406A2FF9
	{
		return;
	}

	if (lpObj->Class != CLASS_LIGHTWIZARD && lpObj->Class != CLASS_LEMURIAMAGE)	// dump 1406A303B
	{
		this->CheckPartyMember(lpObj);
		return;
	}

	int iPartyNumber = lpObj->PartyNumber;	// dump 1406A3263

	if (iPartyNumber >= 0)
	{
		WORD wPartnerClass = (lpObj->Class == CLASS_LIGHTWIZARD) ? CLASS_LEMURIAMAGE : CLASS_LIGHTWIZARD;

		for (int i = 0; i < MAX_USER_IN_PARTY; i++)	// dump 1406A3290
		{
			int iMember = gParty.m_PartyS[iPartyNumber].Number[i];

			if (ObjectMaxRange(iMember) == false || iMember == lpObj->m_Index)
			{
				continue;
			}

			LPOBJ lpMember = &gObj[iMember];

			if (gObjIsConnected(lpMember) == FALSE || lpMember->CloseCount != -1)
			{
				continue;
			}

			if (lpMember->Class == wPartnerClass && lpMember->MapNumber == lpObj->MapNumber &&
				gObjCalDistance(lpObj, lpMember) <= BOND_PARTNER_DISTANCE)
			{
				this->SetActive(lpObj, iPartyNumber);
				return;
			}
		}
	}

	this->SetInactive(lpObj, iPartyNumber);
}

void CBondSkill::SetActive(LPOBJ lpObj, int iPartyNumber)
{
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BOND_INACTIVE) == true)	// dump 1406A35D8
	{
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_BOND_INACTIVE);
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BOND) == false)	// dump 1406A35F3
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_BOND, 0, 0, 0, 0, -10);
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)	// dump 1406A362A (unrolled)
	{
		int iMember = gParty.m_PartyS[iPartyNumber].Number[i];

		if (ObjectMaxRange(iMember) == false || iMember == lpObj->m_Index)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if (gObjIsConnected(lpMember) == FALSE || lpMember->CloseCount != -1)
		{
			continue;
		}

		// dump bug: no map check here while the member's own check (1406A30A1) needs the same map, so a member of
		// another map got 341 and lost it every second; the map check is added
		if (lpMember->MapNumber != lpObj->MapNumber || gObjCalDistance(lpObj, lpMember) > g_ExpManager.GetPartyExpGainRange())	// dump 1406A3671
		{
			continue;
		}

		if (lpMember->Class == CLASS_LIGHTWIZARD || lpMember->Class == CLASS_LEMURIAMAGE)
		{
			continue;
		}

		if (gObjCheckUsedBuffEffect(lpMember, BUFFTYPE_BOND_PARTY_MEMBER) == false)
		{
			gObjAddBuffEffect(lpMember, BUFFTYPE_BOND_PARTY_MEMBER, 0, 0, 0, 0, -10);	// dump 1406A36C8
		}
	}
}

void CBondSkill::SetInactive(LPOBJ lpObj, int iPartyNumber)
{
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BOND) == true)	// dump 1406A3345
	{
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_BOND);
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BOND_INACTIVE) == false)	// dump 1406A3360
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_BOND_INACTIVE, 0, 0, 0, 0, -10);
	}

	if (iPartyNumber < 0)
	{
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)	// dump 1406A33A0 (unrolled)
	{
		int iMember = gParty.m_PartyS[iPartyNumber].Number[i];

		if (ObjectMaxRange(iMember) == false || iMember == lpObj->m_Index)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if (gObjIsConnected(lpMember) == FALSE || lpMember->CloseCount != -1)
		{
			continue;
		}

		if (lpMember->Class == CLASS_LIGHTWIZARD || lpMember->Class == CLASS_LEMURIAMAGE)
		{
			continue;
		}

		if (gObjCheckUsedBuffEffect(lpMember, BUFFTYPE_BOND_PARTY_MEMBER) == true)
		{
			gObjRemoveBuffEffect(lpMember, BUFFTYPE_BOND_PARTY_MEMBER);	// dump 1406A3401
		}
	}
}

void CBondSkill::CheckPartyMember(LPOBJ lpObj)
{
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BOND_PARTY_MEMBER) == false)	// dump 1406A304A
	{
		return;
	}

	int iPartyNumber = lpObj->PartyNumber;

	if (iPartyNumber < 0)	// dump 1406A3060
	{
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_BOND_PARTY_MEMBER);
		return;
	}

	bool bLightWizard = false;
	bool bLemuriaMage = false;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)	// dump 1406A3083 (unrolled)
	{
		int iMember = gParty.m_PartyS[iPartyNumber].Number[i];

		if (iMember == lpObj->m_Index || iMember < 0)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if (lpMember->Connected != PLAYER_PLAYING || lpMember->MapNumber != lpObj->MapNumber)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, lpMember) > g_ExpManager.GetPartyExpGainRange())	// dump 1406A30B9
		{
			continue;
		}

		if (lpMember->Class == CLASS_LIGHTWIZARD)
		{
			bLightWizard = true;
		}
		else if (lpMember->Class == CLASS_LEMURIAMAGE)
		{
			bLemuriaMage = true;
		}
	}

	if (bLightWizard == false || bLemuriaMage == false)	// dump 1406A324F
	{
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_BOND_PARTY_MEMBER);
	}
}

// Local extraction of S22 IGC.GameServer_R_dump.exe sub_140561A80, 14056BEF4..14056BFB6; script damage stays signed64.
void CBondSkill::ApplyDamageBonus(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 & AttackDamage)
{
	// the dump stores the script output unconditionally (0 when the call fails); the port keeps the damage then
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BOND) == true)	// dump 14056BEF4
	{
		__int64 i64Damage = 0;

		if (g_LuaSkill.Call(lpObj->Class, "Bond_Active", "uul>l", lpObj, lpTargetObj, (__int64)AttackDamage, &i64Damage) == true)	// dump 14056BF42
		{
			AttackDamage = i64Damage;
		}
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BOND_PARTY_MEMBER) == true)	// dump 14056BF55
	{
		__int64 i64Damage = 0;

		if (g_LuaSkill.Call(lpObj->Class, "Bond_PartyMember", "uul>l", lpObj, lpTargetObj, (__int64)AttackDamage, &i64Damage) == true)	// dump 14056BFA3
		{
			AttackDamage = i64Damage;
		}
	}
}
