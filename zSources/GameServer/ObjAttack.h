//////////////////////////////////////////////////////////////////////
// ObjAttack.h
#ifndef OBJATTACK_H
#define OBJATTACK_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "MagicInf.h"
#include "ObjBaseAttack.h"

class CObjAttack : public CObjBaseAttack
{

public:

	CObjAttack();
	virtual ~CObjAttack();

	void Init();

	// S22 core hit and aggregate SD are signed64; object SD, defense, flags and packet amounts keep their native widths.
	BOOL Attack(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf* lpMagic,  int magicsend, unsigned char MSBFlag, INT64 AttackDamage, BOOL bCombo, BYTE RFAttack, BYTE byReflect, BYTE byPentagramAttack,
		BYTE HitCount = 0, int iAttackType = 0);	// dump 140561A80 (RFAttack = hit index, HitCount, attack type = monster skill element)
	void ElementalParalysis(LPOBJ lpObj, LPOBJ lpTargetObj, int iRadianceDuration);	// dump 1405716E0 (paralysis part)
	void RadianceAttack(LPOBJ lpObj, LPOBJ lpTargetObj, bool bSpecialHit, BYTE MSBFlag);	// dump 1405716E0 (Radiance rank 3)
	BOOL PentagramAttack(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf* lpMagic, BYTE MSBFlag, int MsgDamage, INT64 AttackDamage, int iTargetDefense);
	INT64 GetAttackDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int targetDefense, int& effect, CMagicInf* lpMagic, int * lpMinMax = NULL, int iAttackType = 0);	// dump 140572E90
	INT64 GetAttackDamageWizard(LPOBJ lpObj, LPOBJ lpTargetObj, int targetDefense, CMagicInf* lpMagic, int& effect, int * lpMinMax = NULL);	// dump 1405760D0
	static bool IsMagicClass(int iClass);
	int GetWizardWeaponMagicRate(LPOBJ lpObj);	// dump 1405760D0 (140576EA8): % of the wizardry damage of the equipped magic weapons
	INT64 GetAttackDamageSummoner(LPOBJ lpObj, LPOBJ lpTargetObj, int targetDefense, CMagicInf* lpMagic, int& effect);
	// Signed 64-bit hit/shares; returned SD share is bounded by the target's positive int32 shield.
	INT64 GetShieldDamage(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 iAttackDamage);
	// Native caller widths differ: preserve DWORD products for ordinary auxiliary hits, QWORD products for core hits.
	int GetRateDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int iDamage, bool bITL);
	INT64 GetRateDamage(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 iDamage, bool bITL);	// LMS / map PvP-PvM / ITL cuts after the Arca Battle one
	INT64 GetElementalDamage(LPOBJ lpObj, LPOBJ lpTargetObj, char* DamageType1, char* DamageType2, INT64 iAttackDamage, int iTargetDefense);
	int GetExtraDamage(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf * lpMagic, int iType, int & MsgDamage);	// dump 1405798F0
	bool ExtraAbilityAttack(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf * lpMagic, int iType);	// dump 1405724B0
	int GetObsidianDamage(LPOBJ lpObj);	// dump 14058AD30
	void WingIncreaseDamage(CItem * lpWing, INT64 & iDamage);	// dump 140692120
	// Muun preserves native signed DWORD input/output; core absorption uses the QWORD overload.
	void WingAbsorbDamage(LPOBJ lpObj, CItem * lpWing, int & iDamage);
	void WingAbsorbDamage(LPOBJ lpObj, CItem * lpWing, INT64 & iDamage);	// dump 1406921B0
	int GetSkillStatDamage(LPOBJ lpObj, short sStatType, short sStatValue);	// dump 14049D3C0
	void AddSkillStatDamage(LPOBJ lpObj, int iSkill, int & iMin, int & iMax);	// dump 14057333C / 140574ED7 / 140575301 / 140576CE1
	int GetPentagramImprintDamage(LPOBJ lpObj, int iSkill);	// dump 1405738EC / 140575A05 / 140576B1E

private:
	MULua m_Lua;

};

BOOL gObjDenorantSprite(LPOBJ lpObj);
BOOL gObjDarkHorse(LPOBJ lpObj);
BOOL gObjFenrir(LPOBJ lpObj);
int gObjGetTotalLevel(LPOBJ lpObj);	// dump 14058A720
bool gObjIsAlliedAttackBlocked(LPOBJ lpObj, LPOBJ lpTargetObj);	// dump 14056210C / 14057295A

extern CObjAttack gclassObjAttack;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

