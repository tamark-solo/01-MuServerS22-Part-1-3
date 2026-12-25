//////////////////////////////////////////////////////////////////////
// LuaSkill.h
// S22 skill scripts: Scripts\Skills\Common.lua + Scripts\Skills\<Class>.lua (16 classes) in one state.
// Dump: loader 14034E3E0, class-aware call 14034E380 -> 1400C65E0: "<Name>_<ClassName>" first, then "<Name>".
// Signature chars: u = object (LPOBJ), i = int, l = QWORD (native unsigned input codec; number output), d = double, b = bool; outputs after '>' are pointers.
#ifndef LUASKILL_H
#define LUASKILL_H

#pragma once

#include "MuLua.h"
#include <map>
#include <string>
#include "LuaSkillTable.h"

struct OBJECTSTRUCT;

#define LUA_SKILL_COMMON_FILE	"\\Scripts\\Skills\\Common.lua"
#define LUA_SKILL_CLASS_FILE	"\\Scripts\\Skills\\%s.lua"

class CLuaSkill
{
public:
	CLuaSkill();
	virtual ~CLuaSkill();

	void Load();
	bool IsLoaded() { return this->m_bLoaded; }

	// true when "<szName>_<class>" or "<szName>" exists
	bool HasFunction(int iClass, const char * szName);

	// Call(class, "DeathStab", "uul>l", lpObj, lpTargetObj, (__int64)Damage, &Damage)
	bool Call(int iClass, const char * szName, const char * szSig, ...);
	// same, false without a log when the script has no such function
	// function of a skill: SkillList.xml name in CamelCase ("Soul Barrier Strengthener" -> SoulBarrierStrengthener)
	bool CallSkill(int iClass, int iSkill, const char * szSig, ...);
	const char * GetSkillFunction(int iSkill);

	// Signed QWORD damage references, matching the native core stack locals.
	// common case of the attack switch: Name(oPlayer, oTarget, InDamage) -> OutDamage (S22 Part 1-3 scripts, see Common.lua)
	bool CallDamage(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, const char * szName, INT64 & iDamage);

	// LuaSkillS22Table.h: damage functions of the dump attack switch ("uul>l", "uuli>l" with BarrageCount / TargetNumber)
	const LUA_SKILL_DAMAGE * GetDamageFunction(int iSkill);
	// lpSplashDamage: second output of the Spin Step scripts (dump 14059B070), 0 for the other skills
	bool CallSkillDamage(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, int iSkill, INT64 & iDamage, int iRFAttack, int iCombo, INT64 * lpSplashDamage = NULL, int iSkillTreeValue = 0);
	// Grow Lancer scripts with the skill tree bonus of the Retaliation / Rage passives (PlayerData+0xAC48 / +0xAC4C)
	bool CallGrowLancerDamage(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, int iSkill, INT64 & iDamage, int iRFAttack, int iCombo, INT64 * lpSplashDamage);

	MULua m_Lua;

private:
	bool PushFunction(int iClass, const char * szName);
	bool CallV(int iClass, const char * szName, const char * szSig, va_list va);

	bool m_bLoaded;
	std::map<int, const LUA_SKILL_DAMAGE *> m_mapDamageFunction;
	std::map<int, std::string> m_mapSkillFunction;
};

extern CLuaSkill g_LuaSkill;

#endif
