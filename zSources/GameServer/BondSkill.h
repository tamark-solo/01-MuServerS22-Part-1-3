//////////////////////////////////////////////////////////////////////
// BondSkill.h
// S22 "Bond" skill (SkillList 2022, buffs 339..342 of BuffEffectManager.xml, Scripts\Skills\Common.lua Bond_*):
// a Light Wizard and a Lemuria Mage of the same party, on the same map and at most 9 cells apart, get buff 340
// (Bond) instead of 339 (Bond - Inactive); their other party members inside the party EXP range get buff 341
// (Bond - Party Member). The attacks of 340 / 341 holders go through Lua Bond_Active / Bond_PartyMember. The client
// draws a cord between the pair and reports the monsters touching it with C1:83:10; those get buff 342
// (Bond - Monsters, EffectType 18 damage tick of Lua Bond_Dot).
// Dump: per second check 1406A2FF0 (gObjSecondProc 14068754A), C1:83:10 140620850 (ProtocolCore 1405CAE7C,
// after DataEncryptCheck), damage bonus in CObjAttack::Attack 14056BEF4..14056BFB6.
// No DataServer persistence: the buffs are permanent (-10) and rebuilt every second.
#ifndef BONDSKILL_H
#define BONDSKILL_H

#pragma once

#include "prodef.h"

class OBJECTSTRUCT;

#define SKILL_BOND				2022
#define BOND_PARTNER_DISTANCE	9	// dump 1406A32F1 / 1406A3323
#define BOND_TARGET_DISTANCE	13	// dump 140620A86
#define BOND_MAX_TARGET			5	// dump 1406208F4

#pragma pack(push, 1)
// C1:83:10 - same body as PMSG_BEATTACK_COUNT one byte later; followed by Count PMSG_BEATTACK (NumberH, MagicKey, NumberL)
struct PMSG_REQ_BOND_ATTACK
{
	PBMSG_HEAD2 h;		// 0
	BYTE MagicNumberH;	// 4 (not read by the dump, see CGReqBondAttack)
	BYTE Count;			// 5
	BYTE MagicNumberL;	// 6
	BYTE X;				// 7
	BYTE Serial;		// 8
	BYTE Y;				// 9
};						// targets at +0x0A
#pragma pack(pop)

static_assert(sizeof(PMSG_REQ_BOND_ATTACK) == 10, "PMSG_REQ_BOND_ATTACK must be 10 bytes");

class CBondSkill
{
public:
	CBondSkill();
	virtual ~CBondSkill();

	// dump 140620850 (GameProtocol, C1:83:10): buff 342 on the monsters touching the cord
	void CGReqBondAttack(BYTE * aRecv, int aIndex);
	// dump 1406A2FF0: every second from gObjSecondProc
	void SecondProc(OBJECTSTRUCT * lpObj);
	// dump 14056BEF4..14056BFB6 (CObjAttack::Attack): Bond_Active (buff 340) / Bond_PartyMember (buff 341)
	void ApplyDamageBonus(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, INT64 & AttackDamage);

private:
	void SetActive(OBJECTSTRUCT * lpObj, int iPartyNumber);		// dump 1406A35D0
	void SetInactive(OBJECTSTRUCT * lpObj, int iPartyNumber);	// dump 1406A333D
	void CheckPartyMember(OBJECTSTRUCT * lpObj);				// dump 1406A3045
};

extern CBondSkill g_BondSkill;

#endif
