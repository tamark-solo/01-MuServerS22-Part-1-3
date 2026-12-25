//////////////////////////////////////////////////////////////////////
// LuaSkill.cpp
#include "stdafx.h"
#include "LuaSkill.h"
#include "LuaApi.h"
#include "configread.h"
#include "user.h"
#include "zzzitem.h"
#include "TLog.h"
#include "MagicDamage.h"
#include "FormulaData.h"

CLuaSkill g_LuaSkill;

CLuaSkill::CLuaSkill() : m_Lua(true)
{
	this->m_bLoaded = false;
}

CLuaSkill::~CLuaSkill()
{
}

void CLuaSkill::Load()
{
	this->m_mapDamageFunction.clear();
	this->m_mapSkillFunction.clear();

	for (int i = 0; i < MAX_SKILL; i++)
	{
		std::string strFunction;
		bool bUpper = true;

		for (const char * p = MagicDamageC.m_Name[i]; *p != 0; p++)
		{
			if (isalnum((BYTE)*p) == 0)
			{
				bUpper = true;
				continue;
			}

			strFunction += bUpper ? (char)toupper((BYTE)*p) : *p;
			bUpper = false;
		}

		if (strFunction.empty() == false)
		{
			this->m_mapSkillFunction[i] = strFunction;
		}
	}

	for (int i = 0; g_LuaSkillDamage[i].iSkill != -1; i++)
	{
		this->m_mapDamageFunction[g_LuaSkillDamage[i].iSkill] = &g_LuaSkillDamage[i];
	}

	this->m_bLoaded = this->m_Lua.DoFile(g_ConfigRead.GetPath(LUA_SKILL_COMMON_FILE));

	for (int i = 0; i < MAX_TYPE_PLAYER; i++)
	{
		char szFile[MAX_PATH];
		sprintf(szFile, LUA_SKILL_CLASS_FILE, GetCharacterClassName(i, false));

		if (this->m_Lua.DoFile(g_ConfigRead.GetPath(szFile)) == false)
		{
			this->m_bLoaded = false;
		}
	}

	g_Log.Add("[LuaSkill] Common.lua + %d class scripts loaded (%s)", MAX_TYPE_PLAYER, this->m_bLoaded ? "ok" : "with errors");
}

bool CLuaSkill::PushFunction(int iClass, const char * szName)
{
	lua_State * L = this->m_Lua.GetLua();

	if (iClass >= 0 && iClass < MAX_TYPE_PLAYER)
	{
		char szClassFunc[128];
		sprintf_s(szClassFunc, "%s_%s", szName, GetCharacterClassName(iClass, false));
		lua_getglobal(L, szClassFunc);

		if (lua_isfunction(L, -1))
		{
			return true;
		}

		lua_pop(L, 1);
	}

	lua_getglobal(L, szName);

	if (lua_isfunction(L, -1))
	{
		return true;
	}

	lua_pop(L, 1);
	return false;
}

bool CLuaSkill::HasFunction(int iClass, const char * szName)
{
	if (this->m_bLoaded == false || szName == NULL)
	{
		return false;
	}

	lua_State * L = this->m_Lua.GetLua();

	this->m_Lua.Lock();
	bool bResult = this->PushFunction(iClass, szName);

	if (bResult == true)
	{
		lua_pop(L, 1);
	}

	this->m_Lua.Unlock();
	return bResult;
}

bool CLuaSkill::Call(int iClass, const char * szName, const char * szSig, ...)
{
	va_list va;
	va_start(va, szSig);
	bool bResult = this->CallV(iClass, szName, szSig, va);
	va_end(va);
	return bResult;
}

const char * CLuaSkill::GetSkillFunction(int iSkill)
{
	std::map<int, std::string>::iterator It = this->m_mapSkillFunction.find(iSkill);
	return It != this->m_mapSkillFunction.end() ? It->second.c_str() : NULL;
}

bool CLuaSkill::CallSkill(int iClass, int iSkill, const char * szSig, ...)
{
	const char * szName = this->GetSkillFunction(iSkill);

	if (szName == NULL || this->HasFunction(iClass, szName) == false)
	{
		return false;
	}

	va_list va;
	va_start(va, szSig);
	bool bResult = this->CallV(iClass, szName, szSig, va);
	va_end(va);
	return bResult;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C65E0 input l at1400C6B76 -> sub_1400DF6C0; output1400C74DA..1400C7531.
// Legacy l is unsigned QWORD: integer through INT64_MAX, otherwise number; output keeps the native double-to-unsigned conversion.
bool CLuaSkill::CallV(int iClass, const char* szName, const char* szSig, va_list va)
{
	if (this->m_bLoaded == false || szName == NULL || szSig == NULL)
	{
		return false;
	}

	lua_State* lpLua = this->m_Lua.GetLua();

	this->m_Lua.Lock();
	int iTop = lua_gettop(lpLua);
	bool bResult = false;

	if (this->PushFunction(iClass, szName) == false)
	{
		g_Log.AddC(TColor::Red, "[Lua] Function %s not found", szName);
	}
	else
	{
		const char* p = szSig;
		int iArgs = 0;

		for (; *p != 0 && *p != '>'; p++, iArgs++)
		{
			switch (*p)
			{
				case 'u':
				{
					LPOBJ lpObj = va_arg(va, LPOBJ);
					LuaApi_PushObject(lpLua, lpObj != NULL ? lpObj->m_Index : -1);
					break;
				}
				case 'i':
					lua_pushinteger(lpLua, va_arg(va, int));
					break;
				case 'b':
					lua_pushboolean(lpLua, va_arg(va, int));
					break;
				case 'l':
				{
					unsigned long long ullValue = (unsigned long long)va_arg(va, __int64);

					if (ullValue <= 0x7FFFFFFFFFFFFFFFULL)
					{
						lua_pushinteger(lpLua, (lua_Integer)ullValue);
					}
					else
					{
						lua_pushnumber(lpLua, (lua_Number)ullValue);
					}
					break;
				}
				case 'd':
					lua_pushnumber(lpLua, va_arg(va, double));
					break;
				default:
					g_Log.AddC(TColor::Red, "[Lua] Invalid signature character (%s %s)", szName, szSig);
					lua_pushnil(lpLua);
					break;
			}
		}

		const char* pOut = (*p == '>') ? p + 1 : p;
		int iResults = (int)strlen(pOut);

		if (lua_pcall(lpLua, iArgs, iResults, 0) != 0)
		{
			g_Log.AddC(TColor::Red, "[Lua] Error calling %s : %s", szName, lua_tostring(lpLua, -1));
		}
		else
		{
			bResult = true;

			for (int i = 0; i < iResults; i++)
			{
				int iStack = -iResults + i;

				switch (pOut[i])
				{
					case 'i':
						*va_arg(va, int*) = (int)lua_tonumber(lpLua, iStack);
						break;
					case 'b':
						*va_arg(va, int*) = lua_toboolean(lpLua, iStack);
						break;
					case 'l':
						*va_arg(va, __int64*) = (__int64)(unsigned long long)lua_tonumber(lpLua, iStack);
						break;
					case 'd':
						*va_arg(va, double*) = lua_tonumber(lpLua, iStack);
						break;
					default:
						va_arg(va, void*);
						break;
				}
			}
		}
	}

	lua_settop(lpLua, iTop);
	this->m_Lua.Unlock();

	return bResult;
}

// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_140561A80 and class-aware sub_14034E380.
// Damage and Spin Step second output remain QWORD; script percentages retain their original float/double conversions.
bool CLuaSkill::CallDamage(LPOBJ lpObj, LPOBJ lpTargetObj, const char* szName, INT64& iDamage)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return false;
	}

	__int64 i64Damage = iDamage;

	if (this->Call(lpObj->Class, szName, "uul>l", lpObj, lpTargetObj, (__int64)iDamage, &i64Damage) == false)
	{
		return false;
	}

	iDamage = i64Damage;
	return true;
}

const LUA_SKILL_DAMAGE * CLuaSkill::GetDamageFunction(int iSkill)
{
	std::map<int, const LUA_SKILL_DAMAGE *>::iterator It = this->m_mapDamageFunction.find(iSkill);
	return It != this->m_mapDamageFunction.end() ? It->second : NULL;
}

// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_140561A80 and class-aware sub_14034E380.
// Damage and Spin Step second output remain QWORD; script percentages retain their original float/double conversions.
bool CLuaSkill::CallSkillDamage(OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj, int iSkill, INT64& iDamage, int iRFAttack, int iCombo, INT64* lpSplashDamage, int iSkillTreeValue)
{
	if (lpSplashDamage != NULL)
	{
		*lpSplashDamage = 0;
	}

	if (this->m_bLoaded == false || lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (this->CallGrowLancerDamage(lpObj, lpTargetObj, iSkill, iDamage, iRFAttack, iCombo, lpSplashDamage) == true)
	{
		return true;
	}

	// "uulii>l" Name(oPlayer, oTarget, InDamage, BarrageCount, SkillTreeValue = master value of the skill) (dump 540006 / 540138..540180)
	static const struct
	{
		int iSkill;
		const char* szFunction;
	} s_TreeValueDamage[] =
		{
			{809, "StrikeOfDestructionMastery"},
			{843, "ShiningBirdStrengthener"},
			{844, "ShiningBirdMastery"},
			{846, "DragonViolentStrengthener"},
			{847, "DragonViolentMastery"},
		};

	for (int i = 0; i < _countof(s_TreeValueDamage); i++)
	{
		if (s_TreeValueDamage[i].iSkill != iSkill)
		{
			continue;
		}

		if (this->HasFunction(lpObj->Class, s_TreeValueDamage[i].szFunction) == false)
		{
			return false;
		}

		__int64 i64TreeDamage = iDamage;

		if (this->Call(lpObj->Class, s_TreeValueDamage[i].szFunction, "uulii>l", lpObj, lpTargetObj, (__int64)iDamage, iRFAttack + 1, iSkillTreeValue, &i64TreeDamage) == false)
		{
			return false;
		}

		iDamage = i64TreeDamage;
		return true;
	}

	const LUA_SKILL_DAMAGE* lpFunction = this->GetDamageFunction(iSkill);

	if (lpFunction == NULL || this->HasFunction(lpObj->Class, lpFunction->szFunction) == false)
	{
		return false;
	}

	if (lpFunction->iExtraArg == LUA_SKILL_EXTRA_NONE)
	{
		return this->CallDamage(lpObj, lpTargetObj, lpFunction->szFunction, iDamage);
	}

	int iExtra = lpFunction->iExtraArg == LUA_SKILL_EXTRA_BARRAGE ? iRFAttack + 1 : iCombo;
	__int64 i64Damage = iDamage;

	if (this->Call(lpObj->Class, lpFunction->szFunction, "uuli>l", lpObj, lpTargetObj, (__int64)iDamage, iExtra, &i64Damage) == false)
	{
		return false;
	}

	iDamage = i64Damage;
	return true;
}

enum GROW_LANCER_LUA_ARG
{
	GL_ARG_RAGE,			// "uuli>l" Name(oPlayer, oTarget, InDamage, Rage)
	GL_ARG_RETALIATION,		// "uuli>l" Name(oPlayer, oTarget, InDamage, Retaliation)
	GL_ARG_SPIN_STEP,		// "uuli>ll" Name(oPlayer, oTarget, InDamage, Rage) -> OutDamage, SplashDamage
	GL_ARG_RAGE_BARRAGE,	// "uulii>l" Name(oPlayer, oTarget, InDamage, Rage, BarrageCount)
	GL_ARG_RETALIATION_BARRAGE,	// "uulii>l" Name(oPlayer, oTarget, InDamage, Retaliation, BarrageCount)
	GL_ARG_RETALIATION_RAGE,	// "uulii>l" Name(oPlayer, oTarget, InDamage, Retaliation, Rage)
	GL_ARG_OVERSTING,		// "uuli>l" Name(oPlayer, oTarget, InDamage, Rage), then less damage on each next target
};

struct GROW_LANCER_LUA_DAMAGE
{
	int iSkill;
	const char * szFunction;
	int iArg;
};

// dump GameProtocol::CGBeattackRecv 140561A80: the Grow Lancer cases read the skill tree bonus inline, (int) of the float
// Retaliation PD+0xAC48 / Rage PD+0xAC4C when the attacker is a user, else 0 (28 reads, 1405663D6..14056B8F3); same arguments here
static const GROW_LANCER_LUA_DAMAGE g_GrowLancerLuaDamage[] =
{
	{ 271, "SpinStep", GL_ARG_SPIN_STEP },
	{ 687, "SpinStepStrengthener", GL_ARG_SPIN_STEP },
	{ 690, "SpinStepMastery", GL_ARG_SPIN_STEP },
	{ 274, "MagicPin", GL_ARG_RAGE_BARRAGE },
	{ 692, "MagicPinStrengthener", GL_ARG_RAGE_BARRAGE },
	{ 695, "MagicPinMastery", GL_ARG_RAGE_BARRAGE },
	{ 1117, "MagicPinEnhancementSkill", GL_ARG_RAGE_BARRAGE },
	{ 276, "HarshStrike", GL_ARG_RETALIATION_BARRAGE },
	{ 688, "HarshStrikeStrengthener", GL_ARG_RETALIATION_BARRAGE },
	{ 691, "HarshStrikeMastery", GL_ARG_RETALIATION_BARRAGE },
	{ 277, "ShiningPeak", GL_ARG_RETALIATION_RAGE },
	{ 699, "ShiningPeakStrengthener", GL_ARG_RETALIATION_RAGE },
	{ 1119, "ShiningPeakEnhancementSkill", GL_ARG_RETALIATION_RAGE },
	{ 279, "Breche", GL_ARG_RETALIATION },
	{ 696, "BrecheStrengthener", GL_ARG_RETALIATION },
	{ 698, "BrecheMastery", GL_ARG_RETALIATION },
	{ 1118, "BrecheEnhancementSkill", GL_ARG_RETALIATION },
	{ 2036, "Oversting", GL_ARG_OVERSTING },
	{ 894, "OverstingStrengthener", GL_ARG_OVERSTING },
	{ 1235, "OverstingEnhancementSkill", GL_ARG_OVERSTING },
	{ 2065, "OverstingOfSaturation", GL_ARG_OVERSTING },
	{ 2085, "WildBreath", GL_ARG_RETALIATION },
	{ 896, "WildBreathStrengthener", GL_ARG_RETALIATION },
	{ 1236, "WildBreathEnhancementSkill", GL_ARG_RETALIATION },
	{ 2089, "WildBreathOfGale", GL_ARG_RETALIATION },
	{ -1, NULL, 0 },
};

// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_140561A80 and class-aware sub_14034E380.
// Damage and Spin Step second output remain QWORD; script percentages retain their original float/double conversions.
bool CLuaSkill::CallGrowLancerDamage(OBJECTSTRUCT* lpObj, OBJECTSTRUCT* lpTargetObj, int iSkill, INT64& iDamage, int iRFAttack, int iCombo, INT64* lpSplashDamage)
{
	const GROW_LANCER_LUA_DAMAGE* lpFunction = NULL;

	for (int i = 0; g_GrowLancerLuaDamage[i].iSkill != -1; i++)
	{
		if (g_GrowLancerLuaDamage[i].iSkill == iSkill)
		{
			lpFunction = &g_GrowLancerLuaDamage[i];
			break;
		}
	}

	if (lpFunction == NULL || this->HasFunction(lpObj->Class, lpFunction->szFunction) == false)
	{
		return false;
	}

	int iRetaliation = (int)lpObj->m_PlayerData->m_MPSkillOpt.fMpsRetaliationDamage;
	int iRage = (int)lpObj->m_PlayerData->m_MPSkillOpt.fMpsRageDamage;
	__int64 i64Damage = iDamage;
	__int64 i64Splash = 0;
	bool bResult = false;

	switch (lpFunction->iArg)
	{
		case GL_ARG_RAGE:
		case GL_ARG_OVERSTING:
			bResult = this->Call(lpObj->Class, lpFunction->szFunction, "uuli>l", lpObj, lpTargetObj, (__int64)iDamage, iRage, &i64Damage);
			break;
		case GL_ARG_RETALIATION:
			bResult = this->Call(lpObj->Class, lpFunction->szFunction, "uuli>l", lpObj, lpTargetObj, (__int64)iDamage, iRetaliation, &i64Damage);
			break;
		case GL_ARG_SPIN_STEP:
			bResult = this->Call(lpObj->Class, lpFunction->szFunction, "uuli>ll", lpObj, lpTargetObj, (__int64)iDamage, iRage, &i64Damage, &i64Splash);
			break;
		case GL_ARG_RAGE_BARRAGE:
			bResult = this->Call(lpObj->Class, lpFunction->szFunction, "uulii>l", lpObj, lpTargetObj, (__int64)iDamage, iRage, iRFAttack + 1, &i64Damage);
			break;
		case GL_ARG_RETALIATION_BARRAGE:
			bResult = this->Call(lpObj->Class, lpFunction->szFunction, "uulii>l", lpObj, lpTargetObj, (__int64)iDamage, iRetaliation, iRFAttack + 1, &i64Damage);
			break;
		case GL_ARG_RETALIATION_RAGE:
			bResult = this->Call(lpObj->Class, lpFunction->szFunction, "uulii>l", lpObj, lpTargetObj, (__int64)iDamage, iRetaliation, iRage, &i64Damage);
			break;
	}

	if (bResult == false)
	{
		return false;
	}

	// Oversting: from the second target the damage drops FormulaData Character 45 % for each target before it
	if (lpFunction->iArg == GL_ARG_OVERSTING && iCombo > 1)
	{
		double dArgs[2] = {(double)(lpObj->m_PlayerData->Strength + lpObj->AddStrength), (double)(lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity)};
		double dPercent = 0.0;
		g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 45, dArgs, 2, dPercent);
		float fPercent = (float)(dPercent * (double)(iCombo - 1));
		i64Damage = (__int64)((float)i64Damage - (float)i64Damage * fPercent / 100.0f);

		if (i64Damage < 0)
		{
			i64Damage = 0;
		}
	}

	iDamage = i64Damage;

	if (lpSplashDamage != NULL)
	{
		*lpSplashDamage = i64Splash;
	}

	return true;
}
