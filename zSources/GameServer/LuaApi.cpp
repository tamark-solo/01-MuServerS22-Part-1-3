//////////////////////////////////////////////////////////////////////
// LuaApi.cpp
// S22 Lua API registered in every Lua context (dump: CLuaWrapper / LuaManager, sol2 usertypes). The registration
// itself is virtualized in the dump (no reference to the names table at 1409CF830..1409D0620), the handlers are
// CLuaWrapper::Lua* (log names "[LuaAddMonster]", "CLuaWrapper::LuaCoinCharge"...). Names, argument orders and
// fields follow Data\Plugins\LuaAPI\Defines (GlobalFunctions.lua, Structs.lua).
#include "stdafx.h"
#include "LuaApi.h"
#include "LuaBag.h"
#include "TLog.h"
#include "configread.h"
#include "LargeRand.h"
#include "zzzitem.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "user.h"
#include "GameMain.h"
#include "BuffEffectSlot.h"
#include "FormulaData.h"
#include "MonsterAttr.h"
#include "MoveCommand.h"
#include "CashShop.h"
#include "DSProtocol.h"
#include "protocol.h"
#include "ObjCalCharacter.h"
#include "ObjUseSkill.h"
#include "MagicInf.h"
#include "PartyClass.h"
#include "gObjMonster.h"
#include "ResetSystem.h"
#include "MasterLevelSkillTreeSystem.h"
#include "SkillTree4th.h"
#include "VipSys.h"
#include "NpcTalk.h"
#include "TNotice.h"
#include "GremoryCase.h"
#include "PersonalStore.h"
#include "NewPVP.h"
#include "MonsterRegenSystem.h"
#include "winutil.h"
#include "GMMng.h"
#include <type_traits>

// ---------------------------------------------------------------- helpers

int LuaApi_ToInt(lua_State * L, int iArg)
{
	if (lua_isboolean(L, iArg))
	{
		return lua_toboolean(L, iArg);
	}

	return (int)lua_tointeger(L, iArg);
}

static __int64 LuaApi_ToInt64(lua_State * L, int iArg)
{
	if (lua_isboolean(L, iArg))
	{
		return lua_toboolean(L, iArg);
	}

	return (__int64)lua_tonumber(L, iArg);
}

static int LuaApi_ObjectArg(lua_State * L, int iArg)	// object userdata or index number
{
	if (lua_isnumber(L, iArg))
	{
		int aIndex = (int)lua_tointeger(L, iArg);
		return ObjectMaxRange(aIndex) ? aIndex : -1;
	}

	return LuaApi_ToObjectIndex(L, iArg);
}

static LPOBJ LuaApi_UserArg(lua_State * L, int iArg)	// connected player or NULL
{
	int aIndex = LuaApi_ObjectArg(L, iArg);

	if (aIndex == -1 || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].m_PlayerData == NULL || gObj[aIndex].Connected < PLAYER_LOGGED)
	{
		return NULL;
	}

	return &gObj[aIndex];
}

// ---------------------------------------------------------------- int field userdata (BagItem, BagItemResult)

static const LUA_API_FIELD * LuaApi_GetFields(lua_State * L, int iUserData)
{
	const LUA_API_FIELD * lpFields = NULL;

	if (lua_getmetatable(L, iUserData) != 0)
	{
		lua_getfield(L, -1, "__apifields");
		lpFields = (const LUA_API_FIELD *)lua_touserdata(L, -1);
		lua_pop(L, 2);
	}

	return lpFields;
}

static const LUA_API_FIELD * LuaApi_FindField(const LUA_API_FIELD * lpFields, const char * szName)
{
	if (lpFields == NULL || szName == NULL)
	{
		return NULL;
	}

	for (int i = 0; lpFields[i].szName != NULL; i++)
	{
		if (strcmp(lpFields[i].szName, szName) == 0)
		{
			return &lpFields[i];
		}
	}

	return NULL;
}

static int LuaApi_PushMethod(lua_State * L, int iUserData, const char * szKey)
{
	if (szKey != NULL && lua_getmetatable(L, iUserData) != 0)
	{
		lua_getfield(L, -1, "__apimethods");

		if (lua_istable(L, -1))
		{
			lua_getfield(L, -1, szKey);
			return 1;
		}

		lua_pop(L, 2);
	}

	lua_pushnil(L);
	return 1;
}

static int LuaApi_Index(lua_State * L)
{
	BYTE * lpData = (BYTE *)lua_touserdata(L, 1);
	const char * szKey = lua_tostring(L, 2);
	const LUA_API_FIELD * lpField = LuaApi_FindField(LuaApi_GetFields(L, 1), szKey);

	if (lpData != NULL && lpField != NULL)
	{
		lua_pushinteger(L, *(int *)(lpData + lpField->iOffset));
		return 1;
	}

	return LuaApi_PushMethod(L, 1, szKey);
}

static int LuaApi_NewIndex(lua_State * L)
{
	BYTE * lpData = (BYTE *)lua_touserdata(L, 1);
	const char * szKey = lua_tostring(L, 2);
	const LUA_API_FIELD * lpField = LuaApi_FindField(LuaApi_GetFields(L, 1), szKey);

	if (lpData == NULL || lpField == NULL)
	{
		return luaL_error(L, "unknown field '%s'", szKey != NULL ? szKey : "?");
	}

	*(int *)(lpData + lpField->iOffset) = LuaApi_ToInt(L, 3);
	return 0;
}

void LuaApi_RegisterUserType(lua_State * L, const char * szType, const LUA_API_FIELD * lpFields, const luaL_Reg * lpMethods)
{
	luaL_newmetatable(L, szType);

	lua_pushlightuserdata(L, (void *)lpFields);
	lua_setfield(L, -2, "__apifields");

	lua_newtable(L);

	if (lpMethods != NULL)
	{
		luaL_setfuncs(L, lpMethods, 0);
	}

	lua_setfield(L, -2, "__apimethods");

	lua_pushcfunction(L, LuaApi_Index);
	lua_setfield(L, -2, "__index");

	lua_pushcfunction(L, LuaApi_NewIndex);
	lua_setfield(L, -2, "__newindex");

	lua_pop(L, 1);
}

void * LuaApi_PushUserData(lua_State * L, const char * szType, const void * lpData, size_t iSize)
{
	void * lpUserData = lua_newuserdata(L, iSize);
	memcpy(lpUserData, lpData, iSize);
	luaL_setmetatable(L, szType);
	return lpUserData;
}

int LuaApi_GetArray(lua_State * L, const char * szType, size_t iOffset, int iCount)
{
	BYTE * lpData = (BYTE *)luaL_checkudata(L, 1, szType);
	int iIndex = (int)luaL_checkinteger(L, 2);

	if (iIndex < 1 || iIndex > iCount)
	{
		lua_pushinteger(L, -1);
		return 1;
	}

	lua_pushinteger(L, ((int *)(lpData + iOffset))[iIndex - 1]);
	return 1;
}

int LuaApi_SetArray(lua_State * L, const char * szType, size_t iOffset, int iCount)
{
	BYTE * lpData = (BYTE *)luaL_checkudata(L, 1, szType);
	int iIndex = (int)luaL_checkinteger(L, 2);

	if (iIndex >= 1 && iIndex <= iCount)
	{
		((int *)(lpData + iOffset))[iIndex - 1] = (int)lua_tointeger(L, 3);
	}

	return 0;
}

// ---------------------------------------------------------------- property userdata

#define LP_DATA(T)	T * d = (T *)lpData; (void)d
#define LP_INT(T, N, E)		{ N, [](lua_State * L, void * lpData) { LP_DATA(T); lua_pushinteger(L, (lua_Integer)(E)); }, \
							[](lua_State * L, void * lpData, int i) { LP_DATA(T); (E) = (std::remove_reference<decltype(E)>::type)LuaApi_ToInt64(L, i); } }
#define LP_INT_RO(T, N, E)	{ N, [](lua_State * L, void * lpData) { LP_DATA(T); lua_pushinteger(L, (lua_Integer)(E)); }, NULL }
#define LP_NUM(T, N, E)		{ N, [](lua_State * L, void * lpData) { LP_DATA(T); lua_pushnumber(L, (lua_Number)(E)); }, \
							[](lua_State * L, void * lpData, int i) { LP_DATA(T); (E) = (std::remove_reference<decltype(E)>::type)lua_tonumber(L, i); } }
#define LP_BOOL(T, N, E)	{ N, [](lua_State * L, void * lpData) { LP_DATA(T); lua_pushboolean(L, (E) != 0); }, \
							[](lua_State * L, void * lpData, int i) { LP_DATA(T); (E) = (std::remove_reference<decltype(E)>::type)(LuaApi_ToInt(L, i) != 0); } }
#define LP_BOOL_RO(T, N, E)	{ N, [](lua_State * L, void * lpData) { LP_DATA(T); lua_pushboolean(L, (E) != 0); }, NULL }
#define LP_STR_RO(T, N, E)	{ N, [](lua_State * L, void * lpData) { LP_DATA(T); lua_pushstring(L, (E)); }, NULL }
#define LP_END				{ NULL, NULL, NULL }

static void * LuaApi_Resolve(lua_State * L, int iUserData)
{
	void * lpUserData = lua_touserdata(L, iUserData);

	if (lpUserData == NULL || lua_getmetatable(L, iUserData) == 0)
	{
		return NULL;
	}

	lua_getfield(L, -1, "__apiresolve");
	LUA_API_RESOLVE lpResolve = (LUA_API_RESOLVE)lua_touserdata(L, -1);
	lua_pop(L, 2);

	return lpResolve != NULL ? lpResolve(lpUserData) : lpUserData;
}

static const LUA_API_PROPERTY * LuaApi_FindProperty(lua_State * L, int iUserData, const char * szKey)
{
	if (szKey == NULL || lua_getmetatable(L, iUserData) == 0)
	{
		return NULL;
	}

	lua_getfield(L, -1, "__apiprops");
	const LUA_API_PROPERTY * lpProps = (const LUA_API_PROPERTY *)lua_touserdata(L, -1);
	lua_pop(L, 2);

	for (int i = 0; lpProps != NULL && lpProps[i].szName != NULL; i++)
	{
		if (strcmp(lpProps[i].szName, szKey) == 0)
		{
			return &lpProps[i];
		}
	}

	return NULL;
}

static int LuaApi_PropIndex(lua_State * L)
{
	const char * szKey = lua_tostring(L, 2);
	const LUA_API_PROPERTY * lpProp = LuaApi_FindProperty(L, 1, szKey);

	if (lpProp != NULL)
	{
		void * lpData = LuaApi_Resolve(L, 1);

		if (lpData == NULL)
		{
			lua_pushnil(L);
			return 1;
		}

		lpProp->Get(L, lpData);
		return 1;
	}

	return LuaApi_PushMethod(L, 1, szKey);
}

static int LuaApi_PropNewIndex(lua_State * L)
{
	const char * szKey = lua_tostring(L, 2);
	const LUA_API_PROPERTY * lpProp = LuaApi_FindProperty(L, 1, szKey);

	if (lpProp == NULL || lpProp->Set == NULL)
	{
		// sol2: "cannot set (new_index) into this object"
		return luaL_error(L, "field '%s' is read-only or unknown", szKey != NULL ? szKey : "?");
	}

	void * lpData = LuaApi_Resolve(L, 1);

	if (lpData != NULL)
	{
		lpProp->Set(L, lpData, 3);
	}

	return 0;
}

void LuaApi_RegisterPropertyType(lua_State * L, const char * szType, const LUA_API_PROPERTY * lpProps, const luaL_Reg * lpMethods, LUA_API_RESOLVE lpResolve)
{
	luaL_newmetatable(L, szType);

	lua_pushlightuserdata(L, (void *)lpProps);
	lua_setfield(L, -2, "__apiprops");

	lua_pushlightuserdata(L, (void *)lpResolve);
	lua_setfield(L, -2, "__apiresolve");

	lua_newtable(L);

	if (lpMethods != NULL)
	{
		luaL_setfuncs(L, lpMethods, 0);
	}

	lua_setfield(L, -2, "__apimethods");

	lua_pushcfunction(L, LuaApi_PropIndex);
	lua_setfield(L, -2, "__index");

	lua_pushcfunction(L, LuaApi_PropNewIndex);
	lua_setfield(L, -2, "__newindex");

	lua_pop(L, 1);
}

static void LuaApi_PushPointer(lua_State * L, const char * szType, const void * lpData)
{
	if (lpData == NULL)
	{
		lua_pushnil(L);
		return;
	}

	const void ** lpBox = (const void **)lua_newuserdata(L, sizeof(void *));
	*lpBox = lpData;
	luaL_setmetatable(L, szType);
}

static void * LuaApi_ResolvePointer(void * lpUserData)
{
	return *(void **)lpUserData;
}

static void * LuaApi_ToPointer(lua_State * L, int iArg, const char * szType)
{
	void ** lpBox = (void **)luaL_testudata(L, iArg, szType);
	return lpBox != NULL ? *lpBox : NULL;
}

// ---------------------------------------------------------------- ActionTick storage

static std::vector<LUA_ACTION_TICK> g_LuaActionTicks;

LUA_ACTION_TICK * LuaApi_GetActionTick(int aIndex, int iTimer)
{
	if (ObjectMaxRange(aIndex) == false || iTimer < 0 || iTimer >= LUA_ACTION_TICK_COUNT)
	{
		return NULL;
	}

	if (g_LuaActionTicks.size() < (size_t)g_ConfigRead.server.GetObjectMax() * LUA_ACTION_TICK_COUNT)
	{
		LUA_ACTION_TICK Empty;
		memset(&Empty, 0, sizeof(Empty));
		g_LuaActionTicks.resize((size_t)g_ConfigRead.server.GetObjectMax() * LUA_ACTION_TICK_COUNT, Empty);
	}

	return &g_LuaActionTicks[(size_t)aIndex * LUA_ACTION_TICK_COUNT + iTimer];
}

void LuaApi_ClearActionTicks(int aIndex)
{
	for (int i = 0; i < LUA_ACTION_TICK_COUNT; i++)
	{
		LUA_ACTION_TICK * lpTick = LuaApi_GetActionTick(aIndex, i);

		if (lpTick != NULL)
		{
			memset(lpTick, 0, sizeof(LUA_ACTION_TICK));
		}
	}
}

static void LuaApi_PushActionTicks(lua_State * L, int aIndex)	// Object.ActionTickCount: { [1..3] = { name, tick } }
{
	lua_createtable(L, LUA_ACTION_TICK_COUNT, 0);

	for (int i = 0; i < LUA_ACTION_TICK_COUNT; i++)
	{
		LUA_ACTION_TICK * lpTick = LuaApi_GetActionTick(aIndex, i);

		lua_createtable(L, 0, 2);
		lua_pushstring(L, lpTick != NULL ? lpTick->szName : "");
		lua_setfield(L, -2, "name");
		lua_pushnumber(L, lpTick != NULL ? (lua_Number)lpTick->dwTick : 0);
		lua_setfield(L, -2, "tick");
		lua_rawseti(L, -2, i + 1);
	}
}

// ---------------------------------------------------------------- Object ("Player Structure")

static void * LuaApi_ResolveObject(void * lpUserData)
{
	int aIndex = *(int *)lpUserData;
	return ObjectMaxRange(aIndex) ? &gObj[aIndex] : NULL;
}

static void * LuaApi_ResolveUserData(void * lpUserData)
{
	int aIndex = *(int *)lpUserData;
	return (ObjectMaxRange(aIndex) && gObj[aIndex].Type == OBJ_USER && gObj[aIndex].m_PlayerData != NULL) ? &gObj[aIndex] : NULL;
}

int LuaApi_ToObjectIndex(lua_State * L, int iArg)
{
	int * lpIndex = (int *)luaL_testudata(L, iArg, LUA_API_OBJECT_TYPE);

	if (lpIndex == NULL || ObjectMaxRange(*lpIndex) == false)
	{
		return -1;
	}

	return *lpIndex;
}

static void LuaApi_PushIndexUserData(lua_State * L, const char * szType, int aIndex)
{
	int * lpIndex = (int *)lua_newuserdata(L, sizeof(int));
	*lpIndex = aIndex;
	luaL_setmetatable(L, szType);
}

void LuaApi_PushObject(lua_State * L, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		lua_pushnil(L);
		return;
	}

	LuaApi_PushIndexUserData(L, LUA_API_OBJECT_TYPE, aIndex);
}

// Structs.lua Object. Read-only: Index, Type, NPCType, UserNumber, DBNumber, AccountId, Name (sol2 readonly)
static const LUA_API_PROPERTY LuaObjectProps[] =
{
	{ "userData", [](lua_State * L, void * lpData) { LP_DATA(OBJECTSTRUCT);
		if (d->Type == OBJ_USER && d->m_PlayerData != NULL) LuaApi_PushIndexUserData(L, LUA_API_USERDATA_TYPE, d->m_Index); else lua_pushnil(L); }, NULL },
	{ "ActionTickCount", [](lua_State * L, void * lpData) { LP_DATA(OBJECTSTRUCT); LuaApi_PushActionTicks(L, d->m_Index); }, NULL },
	{ "LuaTickCount", [](lua_State * L, void * lpData) { LP_DATA(OBJECTSTRUCT); LuaApi_PushActionTicks(L, d->m_Index); }, NULL },
	LP_INT_RO(OBJECTSTRUCT, "Index", d->m_Index),
	LP_INT_RO(OBJECTSTRUCT, "Type", d->Type),
	LP_INT_RO(OBJECTSTRUCT, "NPCType", d->m_btNpcType),
	LP_INT(OBJECTSTRUCT, "Connected", d->Connected),
	LP_INT_RO(OBJECTSTRUCT, "UserNumber", d->UserNumber),
	LP_INT_RO(OBJECTSTRUCT, "DBNumber", d->DBNumber),
	LP_INT_RO(OBJECTSTRUCT, "LangCode", 0),	// the port has a single text language
	LP_INT(OBJECTSTRUCT, "Class", d->Class),
	LP_INT(OBJECTSTRUCT, "Level", d->Level),
	LP_STR_RO(OBJECTSTRUCT, "AccountId", d->AccountID),
	LP_STR_RO(OBJECTSTRUCT, "Name", d->Name),
	LP_NUM(OBJECTSTRUCT, "Life", d->Life),
	LP_NUM(OBJECTSTRUCT, "MaxLife", d->MaxLife),
	LP_INT(OBJECTSTRUCT, "AddLife", d->AddLife),
	LP_INT(OBJECTSTRUCT, "Shield", d->iShield),
	LP_INT(OBJECTSTRUCT, "AddShield", d->iAddShield),
	LP_INT(OBJECTSTRUCT, "MaxShield", d->iMaxShield),
	LP_NUM(OBJECTSTRUCT, "Mana", d->Mana),
	LP_NUM(OBJECTSTRUCT, "MaxMana", d->MaxMana),
	LP_INT(OBJECTSTRUCT, "AddMana", d->AddMana),
	LP_INT(OBJECTSTRUCT, "BP", d->BP),
	LP_INT(OBJECTSTRUCT, "AddBP", d->AddBP),
	LP_INT(OBJECTSTRUCT, "MaxBP", d->MaxBP),
	LP_INT(OBJECTSTRUCT, "PKCount", d->m_PK_Count),
	LP_INT(OBJECTSTRUCT, "PKLevel", d->m_PK_Level),
	LP_INT(OBJECTSTRUCT, "PKTime", d->m_PK_Time),
	LP_INT(OBJECTSTRUCT, "PKTotalCount", d->m_PK_TotalCount),
	LP_INT(OBJECTSTRUCT, "X", d->X),
	LP_INT(OBJECTSTRUCT, "Y", d->Y),
	LP_INT(OBJECTSTRUCT, "Dir", d->Dir),
	LP_INT(OBJECTSTRUCT, "MapNumber", d->MapNumber),
	LP_INT(OBJECTSTRUCT, "Authority", d->Authority),
	LP_INT(OBJECTSTRUCT, "AuthorityCode", d->AuthorityCode),
	LP_INT(OBJECTSTRUCT, "Penalty", d->Penalty),
	LP_INT(OBJECTSTRUCT, "GameMaster", d->GameMaster),
	LP_INT(OBJECTSTRUCT, "PenaltyMask", d->PenaltyMask),
	LP_INT(OBJECTSTRUCT, "AttackDamageMin", d->m_AttackDamageMin),
	LP_INT(OBJECTSTRUCT, "AttackDamageMax", d->m_AttackDamageMax),
	LP_INT(OBJECTSTRUCT, "AttackDamageMinLeft", d->m_AttackDamageMinLeft),
	LP_INT(OBJECTSTRUCT, "AttackDamageMinRight", d->m_AttackDamageMinRight),
	LP_INT(OBJECTSTRUCT, "AttackDamageMaxLeft", d->m_AttackDamageMaxLeft),
	LP_INT(OBJECTSTRUCT, "AttackDamageMaxRight", d->m_AttackDamageMaxRight),
	LP_INT(OBJECTSTRUCT, "MagicDamageMin", d->m_MagicDamageMin),
	LP_INT(OBJECTSTRUCT, "MagicDamageMax", d->m_MagicDamageMax),
	LP_INT(OBJECTSTRUCT, "CurseDamageMin", d->m_CurseDamageMin),
	LP_INT(OBJECTSTRUCT, "CurseDamageMax", d->m_CurseDamageMax),
	LP_INT(OBJECTSTRUCT, "CurseSpell", d->m_CurseSpell),
	LP_INT(OBJECTSTRUCT, "CombatPower", d->m_iCombatPower),
	LP_INT(OBJECTSTRUCT, "CombatPowerAttackDamage", d->m_iCombatPowerAttackDamage),
	LP_INT(OBJECTSTRUCT, "Defense", d->m_Defense),
	LP_INT(OBJECTSTRUCT, "AttackRating", d->m_AttackRating),
	LP_INT(OBJECTSTRUCT, "DefenseRating", d->m_SuccessfulBlocking),
	LP_INT(OBJECTSTRUCT, "AttackSpeed", d->m_AttackSpeed),
	LP_INT(OBJECTSTRUCT, "MagicSpeed", d->m_MagicSpeed),
	LP_INT(OBJECTSTRUCT, "PentagramMainAttribute", d->m_iPentagramMainAttribute),
	LP_INT(OBJECTSTRUCT, "PentagramAttributePattern", d->m_iPentagramAttributePattern),
	LP_INT(OBJECTSTRUCT, "PentagramDefense", d->m_iPentagramDefense),
	LP_INT_RO(OBJECTSTRUCT, "PentagramDefensePvP", d->m_iPentagramDefense),	// the port keeps one value for PvM and PvP
	LP_INT(OBJECTSTRUCT, "PentagramDefenseRating", d->m_iPentagramDefenseRating),
	LP_INT_RO(OBJECTSTRUCT, "PentagramDefenseRatingPvP", d->m_iPentagramDefenseRating),
	LP_INT(OBJECTSTRUCT, "PentagramAttackMin", d->m_iPentagramAttackMin),
	LP_INT(OBJECTSTRUCT, "PentagramAttackMax", d->m_iPentagramAttackMax),
	LP_INT_RO(OBJECTSTRUCT, "PentagramAttackMinPvP", d->m_iPentagramAttackMin),
	LP_INT_RO(OBJECTSTRUCT, "PentagramAttackMaxPvP", d->m_iPentagramAttackMax),
	LP_INT(OBJECTSTRUCT, "PentagramAttackRating", d->m_iPentagramAttackRating),
	LP_INT_RO(OBJECTSTRUCT, "PentagramAttackRatingPvP", d->m_iPentagramAttackRating),
	LP_INT(OBJECTSTRUCT, "PentagramDamageMin", d->m_iPentagramDamageMin),
	LP_INT(OBJECTSTRUCT, "PentagramDamageMax", d->m_iPentagramDamageMax),
	LP_INT(OBJECTSTRUCT, "PentagramDamageOrigin", d->m_iPentagramDamageOrigin),
	LP_INT_RO(OBJECTSTRUCT, "PentagramCriticalDamageRate", d->m_iPentagramCriticalRate),
	LP_INT_RO(OBJECTSTRUCT, "PentagramExcellentDamageRate", d->m_iPentagramExcellentRate),
	LP_INT(OBJECTSTRUCT, "PartyNumber", d->PartyNumber),
	LP_INT(OBJECTSTRUCT, "WinDuels", d->WinDuels),
	LP_INT(OBJECTSTRUCT, "LoseDuels", d->LoseDuels),
	LP_INT(OBJECTSTRUCT, "Live", d->Live),
	LP_INT(OBJECTSTRUCT, "TradeMoney", d->TradeMoney),
	LP_INT(OBJECTSTRUCT, "TradeOk", d->TradeOk),
	LP_INT(OBJECTSTRUCT, "CsJoinSide", d->m_btCsJoinSide),
	LP_BOOL(OBJECTSTRUCT, "CsGuildInvolved", d->m_bCsGuildInvolved),
	LP_INT(OBJECTSTRUCT, "AccumulatedCrownAccessTime", d->m_iAccumulatedCrownAccessTime),
	LP_INT(OBJECTSTRUCT, "LifeStoneCount", d->m_btLifeStoneCount),
	LP_INT(OBJECTSTRUCT, "CsNpcType", d->m_btCsNpcType),
	LP_INT(OBJECTSTRUCT, "CsGateOpen", d->m_btCsGateOpen),
	LP_INT(OBJECTSTRUCT, "CsGateLeverLinkIndex", d->m_iCsGateLeverLinkIndex),
	LP_INT(OBJECTSTRUCT, "CsNpcDfLevel", d->m_btCsNpcDfLevel),
	LP_INT(OBJECTSTRUCT, "CsNpcRgLevel", d->m_btCsNpcRgLevel),
	LP_INT(OBJECTSTRUCT, "CreationState", d->m_btCreationState),
	LP_INT(OBJECTSTRUCT, "CreatedActivationTime", d->m_iCreatedActivationTime),
	LP_INT(OBJECTSTRUCT, "AccumulatedDamage", d->m_iAccumulatedDamage),
	LP_INT(OBJECTSTRUCT, "TargetNumber", d->TargetNumber),
	LP_INT(OBJECTSTRUCT, "TargetNpcNumber", d->TargetNpcNumber),
	LP_END,
};

// Structs.lua userData (USER_DATA, dump strings 1409D02A8..1409D03F8)
static const LUA_API_PROPERTY LuaUserDataProps[] =
{
	LP_INT(OBJECTSTRUCT, "Strength", d->m_PlayerData->Strength),
	LP_INT(OBJECTSTRUCT, "Agility", d->m_PlayerData->Dexterity),
	LP_INT(OBJECTSTRUCT, "Vitality", d->m_PlayerData->Vitality),
	LP_INT(OBJECTSTRUCT, "Energy", d->m_PlayerData->Energy),
	LP_INT(OBJECTSTRUCT, "Command", d->Leadership),
	LP_INT(OBJECTSTRUCT, "AddStrength", d->AddStrength),
	LP_INT(OBJECTSTRUCT, "AddAgility", d->AddDexterity),
	LP_INT(OBJECTSTRUCT, "AddVitality", d->AddVitality),
	LP_INT(OBJECTSTRUCT, "AddEnergy", d->AddEnergy),
	LP_INT(OBJECTSTRUCT, "AddCommand", d->AddLeadership),
	LP_INT(OBJECTSTRUCT, "LevelUpPoint", d->m_PlayerData->LevelUpPoint),
	LP_INT(OBJECTSTRUCT, "DBClass", d->m_PlayerData->DbClass),
	LP_INT(OBJECTSTRUCT, "MasterLevel", d->m_PlayerData->MasterLevel),
	LP_INT(OBJECTSTRUCT, "MasterExp", d->m_PlayerData->MasterExperience),
	LP_INT(OBJECTSTRUCT, "MasterNextExp", d->m_PlayerData->MasterNextExp),
	LP_INT(OBJECTSTRUCT, "ThirdTreePoint", d->m_PlayerData->MasterPoint),
	LP_INT(OBJECTSTRUCT, "UsedThirdTreePoint", d->m_PlayerData->MasterPointUsed),
	LP_INT(OBJECTSTRUCT, "FourthTreePoint", d->m_PlayerData->m_i4thSkillPoint),
	LP_INT_RO(OBJECTSTRUCT, "UsedFourthTreePoint", g_SkillTree4th.GetUsedPoint(d)),	// sum of the 4th tree skill levels (no stored counter in the port)
	LP_INT(OBJECTSTRUCT, "Money", d->m_PlayerData->Money),
	LP_INT(OBJECTSTRUCT, "Ruud", d->m_PlayerData->Ruud),
	LP_INT_RO(OBJECTSTRUCT, "CharacterId", d->m_PlayerData->m_iCharacterDbNumber),
	LP_INT(OBJECTSTRUCT, "Resets", d->m_PlayerData->m_iResets),
	LP_INT(OBJECTSTRUCT, "ResetsToday", d->m_PlayerData->m_iDailyResets),
	{ "VipType", [](lua_State * L, void * lpData) { LP_DATA(OBJECTSTRUCT); lua_pushinteger(L, (char)d->m_PlayerData->VipType); },	// -1 = none
		[](lua_State * L, void * lpData, int i) { LP_DATA(OBJECTSTRUCT); d->m_PlayerData->VipType = (BYTE)LuaApi_ToInt(L, i); } },
	LP_INT(OBJECTSTRUCT, "VipMode", d->m_PlayerData->VipEffect),
	LP_END,
};

// oPlayer:GetInventoryItem(pos) / GetWarehouseItem / GetTradeItem: item pointer or nil
static int LuaObject_GetInventoryItem(lua_State * L)
{
	int aIndex = LuaApi_ToObjectIndex(L, 1);
	int iPos = (int)luaL_checkinteger(L, 2);

	if (aIndex == -1 || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].pInventory == NULL || iPos < 0 || iPos >= INVENTORY_SIZE)
	{
		lua_pushnil(L);
		return 1;
	}

	LuaApi_PushItem(L, &gObj[aIndex].pInventory[iPos]);
	return 1;
}

static int LuaObject_GetWarehouseItem(lua_State * L)
{
	int aIndex = LuaApi_ToObjectIndex(L, 1);
	int iPos = (int)luaL_checkinteger(L, 2);

	if (aIndex == -1 || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].pWarehouse == NULL || iPos < 0 || iPos >= WAREHOUSE_SIZE)
	{
		lua_pushnil(L);
		return 1;
	}

	LuaApi_PushItem(L, &gObj[aIndex].pWarehouse[iPos]);
	return 1;
}

static int LuaObject_GetTradeItem(lua_State * L)
{
	int aIndex = LuaApi_ToObjectIndex(L, 1);
	int iPos = (int)luaL_checkinteger(L, 2);

	if (aIndex == -1 || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].Trade == NULL || iPos < 0 || iPos >= TRADE_BOX_SIZE)
	{
		lua_pushnil(L);
		return 1;
	}

	LuaApi_PushItem(L, &gObj[aIndex].Trade[iPos]);
	return 1;
}

static int LuaObject_SetIfState(lua_State * L)
{
	int aIndex = LuaApi_ToObjectIndex(L, 1);

	if (aIndex != -1)
	{
		gObj[aIndex].m_IfState.use = LuaApi_ToInt(L, 2) & 3;
		gObj[aIndex].m_IfState.state = LuaApi_ToInt(L, 3) & 0x0F;
		gObj[aIndex].m_IfState.type = LuaApi_ToInt(L, 4) & 0x3FF;
	}

	return 0;
}

static int LuaObject_GetIfStateUse(lua_State * L)
{
	int aIndex = LuaApi_ToObjectIndex(L, 1);
	lua_pushinteger(L, aIndex != -1 ? gObj[aIndex].m_IfState.use : 0);
	return 1;
}

static int LuaObject_GetIfStateState(lua_State * L)
{
	int aIndex = LuaApi_ToObjectIndex(L, 1);
	lua_pushinteger(L, aIndex != -1 ? gObj[aIndex].m_IfState.state : 0);
	return 1;
}

static int LuaObject_GetIfStateType(lua_State * L)
{
	int aIndex = LuaApi_ToObjectIndex(L, 1);
	lua_pushinteger(L, aIndex != -1 ? gObj[aIndex].m_IfState.type : 0);
	return 1;
}

static const luaL_Reg LuaObjectMethods[] =
{
	{ "GetInventoryItem",	LuaObject_GetInventoryItem },
	{ "GetWarehouseItem",	LuaObject_GetWarehouseItem },
	{ "GetTradeItem",		LuaObject_GetTradeItem },
	{ "SetIfState",			LuaObject_SetIfState },
	{ "GetIfStateUse",		LuaObject_GetIfStateUse },
	{ "GetIfStateState",	LuaObject_GetIfStateState },
	{ "GetIfStateType",		LuaObject_GetIfStateType },
	{ NULL,					NULL },
};

static int LuaApi_ObjectEq(lua_State * L)
{
	int * a = (int *)lua_touserdata(L, 1);
	int * b = (int *)lua_touserdata(L, 2);
	lua_pushboolean(L, a != NULL && b != NULL && *a == *b);
	return 1;
}

// ---------------------------------------------------------------- ItemInfo (CItem)

// Local ownership integration for S22 ItemInfo pointer properties.
void LuaApi_PushItem(lua_State* lpLua, CItem* lpItem)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (lpItem == NULL)
	{
		lua_pushnil(lpLua);
		return;
	}

	LUA_API_ITEM_HANDLE Handle{};

	Handle.lpItem = lpItem;
	LuaApi_PushUserData(lpLua, LUA_API_ITEM_TYPE, &Handle, sizeof(Handle));
	#endif
}

// Local lifetime fix for native1405E1C20's item-by-value callback capture:
// scripts may retain ItemInfo after that task is destroyed. Keep its copy
// in the existing userdata owner instead of exposing a dead task pointer.
void LuaApi_PushItemCopy(lua_State* lpLua, const CItem* lpItem)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (lpItem == NULL)
	{
		lua_pushnil(lpLua);
		return;
	}

	LUA_API_ITEM_HANDLE Handle{};

	Handle.lpOwnedItem = new CItem(*lpItem);
	Handle.lpItem = Handle.lpOwnedItem;
	LuaApi_PushUserData(lpLua, LUA_API_ITEM_TYPE, &Handle, sizeof(Handle));
	#endif
}

// Local ItemInfo collection: borrowed inventory items remain main-owned.
static int LuaItem_Collect(lua_State* lpLua)
{
	#if(GAMESERVER_UPDATE>=2201)
	LUA_API_ITEM_HANDLE* lpHandle = static_cast<LUA_API_ITEM_HANDLE*>(lua_touserdata(lpLua, 1));

	if (lpHandle != NULL)
	{
		delete lpHandle->lpOwnedItem;
		lpHandle->lpOwnedItem = NULL;
		lpHandle->lpItem = NULL;
	}
	#endif
	return 0;
}

CItem * LuaApi_ToItem(lua_State * L, int iArg)
{
	return (CItem *)LuaApi_ToPointer(L, iArg, LUA_API_ITEM_TYPE);
}

static int LuaApi_ItemAttrInt(int iType, size_t iOffset, int iSize)
{
	if (IsItem(iType) == FALSE)
	{
		return 0;
	}

	BYTE * lpAttr = (BYTE *)&ItemAttribute[iType] + iOffset;
	return iSize == 1 ? *lpAttr : (iSize == 2 ? *(WORD *)lpAttr : *(int *)lpAttr);
}

#define ITEM_ATTR_INT(t, F)	LuaApi_ItemAttrInt(t, offsetof(ITEM_ATTRIBUTE, F), sizeof(((ITEM_ATTRIBUTE *)0)->F))

static const LUA_API_PROPERTY LuaItemProps[] =
{
	LP_INT(CItem, "SerialNumber", d->m_Number),
	LP_INT(CItem, "HasSerial", d->m_serial),
	LP_INT(CItem, "Type", d->m_Type),
	LP_INT(CItem, "Level", d->m_Level),
	LP_INT(CItem, "Slot", d->m_Part),
	LP_INT(CItem, "TwoHands", d->m_TwoHand),
	LP_INT(CItem, "AttackSpeed", d->m_AttackSpeed),
	LP_INT(CItem, "WalkSpeed", d->m_WalkSpeed),
	LP_INT(CItem, "DamageMin", d->m_DamageMin),
	LP_INT(CItem, "DamageMax", d->m_DamageMax),
	LP_INT(CItem, "Defense", d->m_Defense),
	LP_INT(CItem, "DefenseRate", d->m_SuccessfulBlocking),
	LP_INT_RO(CItem, "AttackRate", ITEM_ATTR_INT(d->m_Type, AttackRate)),	// CItem has no attack rate in the port
	LP_INT(CItem, "MagicPower", d->m_Magic),
	LP_INT(CItem, "CurseSpell", d->m_CurseSpell),
	LP_INT(CItem, "CombatPower", d->m_CombatPower),
	LP_NUM(CItem, "Durability", d->m_Durability),
	LP_INT(CItem, "DurabilitySmall", d->m_DurabilitySmall),
	LP_NUM(CItem, "BaseDurability", d->m_BaseDurability),
	LP_INT(CItem, "ReqLevel", d->m_RequireLevel),
	LP_INT(CItem, "ReqStrength", d->m_RequireStrength),
	LP_INT(CItem, "ReqAgility", d->m_RequireDexterity),
	LP_INT(CItem, "ReqEnergy", d->m_RequireEnergy),
	LP_INT(CItem, "ReqVitality", d->m_RequireVitality),
	LP_INT(CItem, "ReqCommand", d->m_RequireLeaderShip),
	LP_INT(CItem, "Value", d->m_Value),
	LP_INT(CItem, "SellMoney", d->m_SellMoney),
	LP_INT(CItem, "BuyMoney", d->m_BuyMoney),
	LP_BOOL(CItem, "IsItemExist", d->m_bItemExist),
	LP_BOOL(CItem, "IsValidItem", d->m_IsValidItem),
	LP_BOOL(CItem, "SkillChange", d->m_SkillChange),
	LP_BOOL(CItem, "QuestItem", d->m_QuestItem),
	LP_INT(CItem, "Option1", d->m_Option1),
	LP_INT(CItem, "Option2", d->m_Option2),
	LP_INT(CItem, "Option3", d->m_Option3),
	LP_INT(CItem, "NewOption", d->m_NewOption),
	LP_INT(CItem, "SetOption", d->m_SetOption),
	LP_INT(CItem, "SetAddStat", d->m_SetAddStat),
	LP_INT(CItem, "ItemOptionEx", d->m_ItemOptionEx),
	LP_INT(CItem, "BonusSocketOption", d->m_BonusSocketOption),
	LP_BOOL(CItem, "IsLoadPetItemInfo", d->m_IsLoadPetItemInfo),
	LP_INT(CItem, "PetItemLevel", d->m_PetItem_Level),
	LP_INT(CItem, "PetItemExp", d->m_PetItem_Exp),
	LP_INT(CItem, "ImproveDurabilityRate", d->m_ImproveDurabilityRate),
	LP_INT(CItem, "PeriodItemOption", d->m_PeriodItemOption),
	LP_INT_RO(CItem, "ElementalDefense", ITEM_ATTR_INT(d->m_Type, ElementalDefense)),
	// the legendary set option of the item (CItem+308 / +310, set by CItem::Convert 1406B6BCE..1406B6DDA from the ExcellentOption
	// formulas 25..30 of the level and additional option, read by GetLegendarySetValue 1406BA5C0): the only type / value pair of a
	// legendary item kept in the S22 CItem. The getters are sol2 member bindings of the virtualized registration (not located)
	LP_INT_RO(CItem, "LegendaryAddOptionType", d->m_btLegendarySetType),
	LP_INT_RO(CItem, "LegendaryAddOptionValue", d->m_wLegendarySetValue),
	LP_INT(CItem, "IsLoadHarmonyOptionInfo", d->m_bHarmonyData),
	LP_END,
};

static CItem * LuaItem_Self(lua_State * L)
{
	CItem * lpItem = LuaApi_ToItem(L, 1);

	if (lpItem == NULL)
	{
		luaL_error(L, "ItemInfo expected");
	}

	return lpItem;
}

static int LuaItem_ByteArray(lua_State * L, BYTE * lpArray, int iCount, int iBase, bool bSet)
{
	int iIndex = (int)luaL_checkinteger(L, 2) - iBase;

	if (iIndex < 0 || iIndex >= iCount)
	{
		if (bSet == false)
		{
			lua_pushinteger(L, -1);
			return 1;
		}

		return 0;
	}

	if (bSet == true)
	{
		lpArray[iIndex] = (BYTE)LuaApi_ToInt(L, 3);
		return 0;
	}

	lua_pushinteger(L, lpArray[iIndex]);
	return 1;
}

static int LuaItem_GetRequireClass(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_RequireClass, MAX_TYPE_PLAYER, 0, false); }
static int LuaItem_SetRequireClass(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_RequireClass, MAX_TYPE_PLAYER, 0, true); }
static int LuaItem_GetResistance(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_Resistance, MAX_ITEM_SPECIAL_ATTRIBUTE, 0, false); }
static int LuaItem_SetResistance(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_Resistance, MAX_ITEM_SPECIAL_ATTRIBUTE, 0, true); }
static int LuaItem_GetSocket(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_SocketOption, MAX_SOCKET_OPTION, 1, false); }
static int LuaItem_SetSocket(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_SocketOption, MAX_SOCKET_OPTION, 1, true); }
static int LuaItem_GetHarmonyOptionType(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_btHarmonyOption, 3, 1, false); }
static int LuaItem_SetHarmonyOptionType(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_btHarmonyOption, 3, 1, true); }
static int LuaItem_GetOptSlot(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_ExtOption, MAX_ITEM_EXTOPTION, 1, false); }
static int LuaItem_SetOptSlot(lua_State * L) { return LuaItem_ByteArray(L, LuaItem_Self(L)->m_ExtOption, MAX_ITEM_EXTOPTION, 1, true); }

static int LuaItem_GetHarmonyOptionValue(lua_State * L)
{
	CItem * lpItem = LuaItem_Self(L);
	int iIndex = (int)luaL_checkinteger(L, 2) - 1;
	lua_pushinteger(L, (iIndex >= 0 && iIndex < 3) ? lpItem->m_wHarmonyValue[iIndex] : -1);
	return 1;
}

static int LuaItem_SetHarmonyOptionValue(lua_State * L)
{
	CItem * lpItem = LuaItem_Self(L);
	int iIndex = (int)luaL_checkinteger(L, 2) - 1;

	if (iIndex >= 0 && iIndex < 3)
	{
		lpItem->m_wHarmonyValue[iIndex] = (WORD)LuaApi_ToInt(L, 3);
	}

	return 0;
}

static int LuaItem_Convert(lua_State * L)
{
	CItem * lpItem = LuaItem_Self(L);

	lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
		lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, lpItem->m_PeriodItemOption, CURRENT_DB_VERSION);
	return 0;
}

static int LuaItem_Clear(lua_State * L)
{
	LuaItem_Self(L)->Clear();
	return 0;
}

static const luaL_Reg LuaItemMethods[] =
{
	{ "GetRequireClass",		LuaItem_GetRequireClass },
	{ "SetRequireClass",		LuaItem_SetRequireClass },
	{ "GetResistance",			LuaItem_GetResistance },
	{ "SetResistance",			LuaItem_SetResistance },
	{ "GetSocket",				LuaItem_GetSocket },
	{ "SetSocket",				LuaItem_SetSocket },
	{ "GetHarmonyOptionType",	LuaItem_GetHarmonyOptionType },
	{ "SetHarmonyOptionType",	LuaItem_SetHarmonyOptionType },
	{ "GetHarmonyOptionValue",	LuaItem_GetHarmonyOptionValue },
	{ "SetHarmonyOptionValue",	LuaItem_SetHarmonyOptionValue },
	{ "GetOptSlot",				LuaItem_GetOptSlot },
	{ "SetOptSlot",				LuaItem_SetOptSlot },
	{ "Convert",				LuaItem_Convert },
	{ "Clear",					LuaItem_Clear },
	{ NULL,						NULL },
};

// ---------------------------------------------------------------- ItemAttr (ITEM_ATTRIBUTE, read-only)

static const LUA_API_PROPERTY LuaItemAttrProps[] =
{
	LP_INT_RO(ITEM_ATTRIBUTE, "HasItemInfo", d->HaveItemInfo),
	LP_INT_RO(ITEM_ATTRIBUTE, "Level", d->Level),
	LP_INT_RO(ITEM_ATTRIBUTE, "Serial", d->Serial),
	LP_INT_RO(ITEM_ATTRIBUTE, "Width", d->Width),
	LP_INT_RO(ITEM_ATTRIBUTE, "Height", d->Height),
	LP_INT_RO(ITEM_ATTRIBUTE, "TwoHands", d->TwoHand),
	LP_INT_RO(ITEM_ATTRIBUTE, "Option", d->OptionFlag),
	LP_BOOL_RO(ITEM_ATTRIBUTE, "QuestItem", d->QuestItem),
	LP_INT_RO(ITEM_ATTRIBUTE, "SetAttribute", d->SetAttr),
	LP_INT_RO(ITEM_ATTRIBUTE, "DamageMin", d->DamageMin),
	LP_INT_RO(ITEM_ATTRIBUTE, "DamageMax", d->DamageMax),
	LP_INT_RO(ITEM_ATTRIBUTE, "AttackRate", d->AttackRate),
	LP_INT_RO(ITEM_ATTRIBUTE, "DefenseRate", d->SuccessfulBlocking),
	LP_INT_RO(ITEM_ATTRIBUTE, "Defense", d->Defense),
	LP_INT_RO(ITEM_ATTRIBUTE, "CombatPower", d->CombatPower),
	LP_INT_RO(ITEM_ATTRIBUTE, "MagicPower", d->MagicPW),
	LP_INT_RO(ITEM_ATTRIBUTE, "AttackSpeed", d->AttackSpeed),
	LP_INT_RO(ITEM_ATTRIBUTE, "WalkSpeed", d->WalkSpeed),
	LP_INT_RO(ITEM_ATTRIBUTE, "Durability", d->Durability),
	LP_INT_RO(ITEM_ATTRIBUTE, "MagicDurability", d->MagicDurability),
	LP_INT_RO(ITEM_ATTRIBUTE, "AttackDur", d->AttackDur),
	LP_INT_RO(ITEM_ATTRIBUTE, "DefenseDur", d->DefenceDur),
	LP_INT_RO(ITEM_ATTRIBUTE, "ReqLevel", d->RequireLevel),
	LP_INT_RO(ITEM_ATTRIBUTE, "ReqStrength", d->RequireStrength),
	LP_INT_RO(ITEM_ATTRIBUTE, "ReqAgility", d->RequireDexterity),
	LP_INT_RO(ITEM_ATTRIBUTE, "ReqEnergy", d->RequireEnergy),
	LP_INT_RO(ITEM_ATTRIBUTE, "ReqVitality", d->RequireVitality),
	LP_INT_RO(ITEM_ATTRIBUTE, "ReqCommand", d->RequireLeadership),
	LP_INT_RO(ITEM_ATTRIBUTE, "Value", d->Value),
	LP_INT_RO(ITEM_ATTRIBUTE, "BuyMoney", d->BuyMoney),
	LP_INT_RO(ITEM_ATTRIBUTE, "ItemKindA", d->ItemKindA),
	LP_INT_RO(ITEM_ATTRIBUTE, "ItemKindB", d->ItemKindB),
	LP_INT_RO(ITEM_ATTRIBUTE, "ItemCategory", d->ItemCategory),
	LP_INT_RO(ITEM_ATTRIBUTE, "ItemSlot", d->ItemSlot),
	LP_INT_RO(ITEM_ATTRIBUTE, "ResistanceType", d->ResistanceType),
	LP_INT_RO(ITEM_ATTRIBUTE, "SkillType", d->SkillType),
	LP_INT_RO(ITEM_ATTRIBUTE, "MasteryGrade", d->MasteryGrade),
	LP_INT_RO(ITEM_ATTRIBUTE, "LegendaryGrade", d->LegendaryGrade),
	LP_INT_RO(ITEM_ATTRIBUTE, "PentagramType", d->PentagramType),
	LP_BOOL_RO(ITEM_ATTRIBUTE, "MasteryPentagram", d->MasteryPentagram),
	LP_INT_RO(ITEM_ATTRIBUTE, "ElementalDamage", d->ElementalDamage),
	LP_INT_RO(ITEM_ATTRIBUTE, "ElementalDefense", d->ElementalDefense),
	LP_INT_RO(ITEM_ATTRIBUTE, "Dump", d->Dump),
	LP_INT_RO(ITEM_ATTRIBUTE, "Transaction", d->Transaction),
	LP_INT_RO(ITEM_ATTRIBUTE, "PersonalStore", d->PersonalStore),
	LP_INT_RO(ITEM_ATTRIBUTE, "StoreWarehouse", d->StoreWarehouse),
	LP_INT_RO(ITEM_ATTRIBUTE, "SellToNPC", d->SellToNPC),
	LP_INT_RO(ITEM_ATTRIBUTE, "ExpensiveItem", d->ExpensiveItem),
	LP_INT_RO(ITEM_ATTRIBUTE, "Repair", d->Repair),
	LP_INT_RO(ITEM_ATTRIBUTE, "ItemOverlap", d->ItemOverlap),
	LP_INT_RO(ITEM_ATTRIBUTE, "NonValue", d->NonValue),
	LP_END,
};

static ITEM_ATTRIBUTE * LuaItemAttr_Self(lua_State * L)
{
	ITEM_ATTRIBUTE * lpAttr = (ITEM_ATTRIBUTE *)LuaApi_ToPointer(L, 1, LUA_API_ITEMATTR_TYPE);

	if (lpAttr == NULL)
	{
		luaL_error(L, "ItemAttr expected");
	}

	return lpAttr;
}

static int LuaItemAttr_GetName(lua_State * L)
{
	lua_pushstring(L, LuaItemAttr_Self(L)->Name);
	return 1;
}

static int LuaItemAttr_GetRequireClass(lua_State * L)
{
	ITEM_ATTRIBUTE * lpAttr = LuaItemAttr_Self(L);
	int iClass = (int)luaL_checkinteger(L, 2);
	lua_pushinteger(L, (iClass >= 0 && iClass < MAX_TYPE_PLAYER) ? lpAttr->RequireClass[iClass] : -1);
	return 1;
}

static int LuaItemAttr_GetResistance(lua_State * L)
{
	ITEM_ATTRIBUTE * lpAttr = LuaItemAttr_Self(L);
	int iType = (int)luaL_checkinteger(L, 2);
	lua_pushinteger(L, (iType >= 0 && iType < MAX_ITEM_SPECIAL_ATTRIBUTE) ? lpAttr->Resistance[iType] : -1);
	return 1;
}

static const luaL_Reg LuaItemAttrMethods[] =
{
	{ "GetName",			LuaItemAttr_GetName },
	{ "GetRequireClass",	LuaItemAttr_GetRequireClass },
	{ "GetResistance",		LuaItemAttr_GetResistance },
	{ NULL,					NULL },
};

// ---------------------------------------------------------------- MonsterAttr (MONSTER_ATTRIBUTE)

static const LUA_API_PROPERTY LuaMonsterAttrProps[] =
{
	LP_INT_RO(MONSTER_ATTRIBUTE, "Index", d->m_Index),
	LP_INT(MONSTER_ATTRIBUTE, "Level", d->m_Level),
	// S22 MonsterAttr sub_1405444B7/C0 and 140544CDC/CE1: both fields are double.
	LP_NUM(MONSTER_ATTRIBUTE, "ScriptHP", d->m_iScriptHP),
	LP_NUM(MONSTER_ATTRIBUTE, "HP", d->m_Hp),
	LP_INT(MONSTER_ATTRIBUTE, "MP", d->m_Mp),
	LP_INT(MONSTER_ATTRIBUTE, "DamageMin", d->m_DamageMin),
	LP_INT(MONSTER_ATTRIBUTE, "DamageMax", d->m_DamageMax),
	LP_INT(MONSTER_ATTRIBUTE, "Defense", d->m_Defense),
	LP_INT(MONSTER_ATTRIBUTE, "MagicDefense", d->m_MagicDefense),
	LP_INT(MONSTER_ATTRIBUTE, "AttackRating", d->m_AttackRating),
	LP_INT(MONSTER_ATTRIBUTE, "DefenseRating", d->m_Successfulblocking),
	LP_INT(MONSTER_ATTRIBUTE, "MoveRange", d->m_MoveRange),
	LP_INT(MONSTER_ATTRIBUTE, "AttackRange", d->m_AttackRange),
	LP_INT_RO(MONSTER_ATTRIBUTE, "AttackType", d->m_AttackType),
	LP_INT(MONSTER_ATTRIBUTE, "ViewRange", d->m_ViewRange),
	LP_INT(MONSTER_ATTRIBUTE, "MoveSpeed", d->m_MoveSpeed),
	LP_INT(MONSTER_ATTRIBUTE, "AttackSpeed", d->m_AttackSpeed),
	LP_INT(MONSTER_ATTRIBUTE, "RegenTime", d->m_RegenTime),
	LP_INT_RO(MONSTER_ATTRIBUTE, "Attribute", d->m_Attribute),
	LP_INT(MONSTER_ATTRIBUTE, "PentagramMainAttribute", d->m_PentagramMainAttribute),
	LP_INT(MONSTER_ATTRIBUTE, "PentagramAttributePattern", d->m_PentagramAttributePattern),
	LP_INT(MONSTER_ATTRIBUTE, "PentagramDefense", d->m_PentagramDefense),
	LP_INT(MONSTER_ATTRIBUTE, "PentagramAttackMin", d->m_PentagramAttackMin),
	LP_INT(MONSTER_ATTRIBUTE, "PentagramAttackMax", d->m_PentagramAttackMax),
	LP_INT(MONSTER_ATTRIBUTE, "PentagramAttackRate", d->m_PentagramAttackRating),
	LP_INT(MONSTER_ATTRIBUTE, "PentagramDefenseRate", d->m_PentagramDefenseRating),
	LP_INT(MONSTER_ATTRIBUTE, "MonsterExpLevel", d->m_iExpLevel),
	LP_INT(MONSTER_ATTRIBUTE, "CriticalDamageResistance", d->m_btCriticalDamageRes),
	LP_INT(MONSTER_ATTRIBUTE, "ExcellentDamageResistance", d->m_btExcellentDamageRes),
	LP_INT(MONSTER_ATTRIBUTE, "DebuffApplyResistance", d->m_wDebuffApplyRes),
	LP_INT(MONSTER_ATTRIBUTE, "DamageAbsorb", d->m_btDamageAbsorption),
	LP_BOOL(MONSTER_ATTRIBUTE, "IsEliteMonster", d->m_btEliteMonster),
	LP_BOOL(MONSTER_ATTRIBUTE, "IsRadiancePunishImmune", d->m_btPunishImmune),
	LP_INT(MONSTER_ATTRIBUTE, "ExtraDefense", d->m_iExtraDefense),
	LP_INT(MONSTER_ATTRIBUTE, "ExtraDamageMin", d->m_iExtraDamageMin),
	LP_INT(MONSTER_ATTRIBUTE, "ExtraDamageMax", d->m_iExtraDamageMax),
	LP_INT(MONSTER_ATTRIBUTE, "DamageCorrection", d->m_iDamageCorrection),
	LP_BOOL_RO(MONSTER_ATTRIBUTE, "IsTrap", d->m_btIsTrap),
	LP_END,
};

static int LuaMonsterAttr_GetName(lua_State * L)
{
	MONSTER_ATTRIBUTE * lpAttr = (MONSTER_ATTRIBUTE *)LuaApi_ToPointer(L, 1, LUA_API_MONATTR_TYPE);
	lua_pushstring(L, lpAttr != NULL ? lpAttr->m_Name : "");
	return 1;
}

static int LuaMonsterAttr_GetResistance(lua_State * L)
{
	MONSTER_ATTRIBUTE * lpAttr = (MONSTER_ATTRIBUTE *)LuaApi_ToPointer(L, 1, LUA_API_MONATTR_TYPE);
	int iType = (int)luaL_checkinteger(L, 2);
	lua_pushinteger(L, (lpAttr != NULL && iType >= 0 && iType < MAX_RESISTENCE_TYPE) ? lpAttr->m_Resistance[iType] : -1);
	return 1;
}

static const luaL_Reg LuaMonsterAttrMethods[] =
{
	{ "GetName",		LuaMonsterAttr_GetName },
	{ "GetResistance",	LuaMonsterAttr_GetResistance },
	{ NULL,				NULL },
};

// ---------------------------------------------------------------- CreateItemInfo (_stITEMSERIAL_CREATE)

struct LUA_CREATE_ITEM_INFO
{
	int MapNumber;
	int X;
	int Y;
	int ItemId;
	int ItemLevel;
	int Durability;
	int Option1;
	int Option2;
	int Option3;
	int LootIndex;
	int NewOption;
	int SetOption;
	int ItemOptionEx;
	__int64 Duration;
	int MainAttribute;
	int TargetInvenPos;
	bool PetCreate;
	BYTE Socket[MAX_SOCKET_OPTION];
	BYTE HarmonyType[3];
	WORD HarmonyValue[3];
	BYTE OptSlot[MAX_ITEM_EXTOPTION];
};

static const LUA_API_PROPERTY LuaCreateItemProps[] =
{
	LP_INT(LUA_CREATE_ITEM_INFO, "MapNumber", d->MapNumber),
	LP_INT(LUA_CREATE_ITEM_INFO, "X", d->X),
	LP_INT(LUA_CREATE_ITEM_INFO, "Y", d->Y),
	LP_INT(LUA_CREATE_ITEM_INFO, "ItemId", d->ItemId),
	LP_INT(LUA_CREATE_ITEM_INFO, "ItemLevel", d->ItemLevel),
	LP_INT(LUA_CREATE_ITEM_INFO, "Durability", d->Durability),
	LP_INT(LUA_CREATE_ITEM_INFO, "Option1", d->Option1),
	LP_INT(LUA_CREATE_ITEM_INFO, "Option2", d->Option2),
	LP_INT(LUA_CREATE_ITEM_INFO, "Option3", d->Option3),
	LP_INT(LUA_CREATE_ITEM_INFO, "LootIndex", d->LootIndex),
	LP_INT(LUA_CREATE_ITEM_INFO, "NewOption", d->NewOption),
	LP_INT(LUA_CREATE_ITEM_INFO, "SetOption", d->SetOption),
	LP_INT(LUA_CREATE_ITEM_INFO, "ItemOptionEx", d->ItemOptionEx),
	LP_INT(LUA_CREATE_ITEM_INFO, "Duration", d->Duration),
	LP_INT(LUA_CREATE_ITEM_INFO, "MainAttribute", d->MainAttribute),
	LP_INT(LUA_CREATE_ITEM_INFO, "TargetInvenPos", d->TargetInvenPos),
	LP_BOOL(LUA_CREATE_ITEM_INFO, "PetCreate", d->PetCreate),
	LP_END,
};

static LUA_CREATE_ITEM_INFO * LuaCreateItem_Self(lua_State * L)
{
	return (LUA_CREATE_ITEM_INFO *)luaL_checkudata(L, 1, LUA_API_CREATEITEM_TYPE);
}

static int LuaCreateItem_GetSocket(lua_State * L) { return LuaItem_ByteArray(L, LuaCreateItem_Self(L)->Socket, MAX_SOCKET_OPTION, 1, false); }
static int LuaCreateItem_SetSocket(lua_State * L) { return LuaItem_ByteArray(L, LuaCreateItem_Self(L)->Socket, MAX_SOCKET_OPTION, 1, true); }
static int LuaCreateItem_GetHarmonyOptionType(lua_State * L) { return LuaItem_ByteArray(L, LuaCreateItem_Self(L)->HarmonyType, 3, 1, false); }
static int LuaCreateItem_SetHarmonyOptionType(lua_State * L) { return LuaItem_ByteArray(L, LuaCreateItem_Self(L)->HarmonyType, 3, 1, true); }
static int LuaCreateItem_GetOptSlot(lua_State * L) { return LuaItem_ByteArray(L, LuaCreateItem_Self(L)->OptSlot, MAX_ITEM_EXTOPTION, 1, false); }
static int LuaCreateItem_SetOptSlot(lua_State * L) { return LuaItem_ByteArray(L, LuaCreateItem_Self(L)->OptSlot, MAX_ITEM_EXTOPTION, 1, true); }

static int LuaCreateItem_GetHarmonyOptionValue(lua_State * L)
{
	LUA_CREATE_ITEM_INFO * lpInfo = LuaCreateItem_Self(L);
	int iIndex = (int)luaL_checkinteger(L, 2) - 1;
	lua_pushinteger(L, (iIndex >= 0 && iIndex < 3) ? lpInfo->HarmonyValue[iIndex] : -1);
	return 1;
}

static int LuaCreateItem_SetHarmonyOptionValue(lua_State * L)
{
	LUA_CREATE_ITEM_INFO * lpInfo = LuaCreateItem_Self(L);
	int iIndex = (int)luaL_checkinteger(L, 2) - 1;

	if (iIndex >= 0 && iIndex < 3)
	{
		lpInfo->HarmonyValue[iIndex] = (WORD)LuaApi_ToInt(L, 3);
	}

	return 0;
}

static const luaL_Reg LuaCreateItemMethods[] =
{
	{ "GetSocket",				LuaCreateItem_GetSocket },
	{ "SetSocket",				LuaCreateItem_SetSocket },
	{ "GetHarmonyOptionType",	LuaCreateItem_GetHarmonyOptionType },
	{ "SetHarmonyOptionType",	LuaCreateItem_SetHarmonyOptionType },
	{ "GetHarmonyOptionValue",	LuaCreateItem_GetHarmonyOptionValue },
	{ "SetHarmonyOptionValue",	LuaCreateItem_SetHarmonyOptionValue },
	{ "GetOptSlot",				LuaCreateItem_GetOptSlot },
	{ "SetOptSlot",				LuaCreateItem_SetOptSlot },
	{ NULL,						NULL },
};

// CreateItemInfo.new(): defaults of a fresh _stITEMSERIAL_CREATE (no loot owner, empty sockets / options)
static int LuaCreateItem_New(lua_State * L)
{
	LUA_CREATE_ITEM_INFO Info;
	memset(&Info, 0, sizeof(Info));
	Info.LootIndex = -1;
	Info.TargetInvenPos = -1;
	memset(Info.Socket, 0xFF, sizeof(Info.Socket));
	memset(Info.HarmonyType, 0xFF, sizeof(Info.HarmonyType));
	memset(Info.OptSlot, 0xFF, sizeof(Info.OptSlot));

	LuaApi_PushUserData(L, LUA_API_CREATEITEM_TYPE, &Info, sizeof(Info));
	return 1;
}

static const luaL_Reg LuaCreateItemFuncs[] =
{
	{ "new",	LuaCreateItem_New },
	{ NULL,		NULL },
};

// ---------------------------------------------------------------- WarpData (MoveReq.xml entry), CashShop items

static const LUA_API_PROPERTY LuaWarpDataProps[] =
{
	LP_INT_RO(MOVE_COMMAND_DATA, "Index", d->Index),
	LP_INT_RO(MOVE_COMMAND_DATA, "NeedZen", d->NeedZen),
	LP_INT_RO(MOVE_COMMAND_DATA, "NeedLevel", d->NeedLevel),
	LP_INT_RO(MOVE_COMMAND_DATA, "MaxLevel", d->MaxLevel),
	LP_INT_RO(MOVE_COMMAND_DATA, "GateNumber", d->GateNumber),
	// dump WarpData names 1409D0ED0..1409D0F30 (MonsterClass, AlphabetOrder, DifficultyOrder, GateNumber, NeedVipLevel...)
	LP_INT_RO(MOVE_COMMAND_DATA, "NeedVipLevel", d->ReqVipLevel),	// MoveReq.xml ReqVipLevel (record +0x210)
	LP_INT_RO(MOVE_COMMAND_DATA, "AlphabetOrder", d->AlphabetOrder),	// record +0x21C
	LP_INT_RO(MOVE_COMMAND_DATA, "DifficultyOrder", d->DifficultyOrder),	// record +0x218
	LP_INT_RO(MOVE_COMMAND_DATA, "MonsterClass", d->MonsterClassification),	// record +0x220
	LP_END,
};

static int LuaWarpData_GetName(lua_State * L)
{
	MOVE_COMMAND_DATA * lpData = (MOVE_COMMAND_DATA *)LuaApi_ToPointer(L, 1, LUA_API_WARPDATA_TYPE);
	lua_pushstring(L, lpData != NULL ? lpData->Name : "");
	return 1;
}

static int LuaWarpData_GetEngName(lua_State * L)
{
	MOVE_COMMAND_DATA * lpData = (MOVE_COMMAND_DATA *)LuaApi_ToPointer(L, 1, LUA_API_WARPDATA_TYPE);
	lua_pushstring(L, lpData != NULL ? lpData->EngName : "");
	return 1;
}

static const luaL_Reg LuaWarpDataMethods[] =
{
	{ "GetName",	LuaWarpData_GetName },
	{ "GetEngName",	LuaWarpData_GetEngName },
	{ NULL,			NULL },
};

void LuaApi_PushWarpData(lua_State * L, void * lpMoveData)
{
	LuaApi_PushPointer(L, LUA_API_WARPDATA_TYPE, lpMoveData);
}

static const LUA_API_PROPERTY LuaCashShopItemInfoProps[] =
{
	LP_INT_RO(ITEMSHOP_ITEMINFO, "GUID", d->wGUID),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "ID", d->wID),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "ItemGroup", d->wItemGroup),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "ItemIndex", d->wItemType),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "ItemLevel", d->wItemLevel),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "Durability", d->wItemDurability),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "Skill", d->btItemSkill),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "Luck", d->btItemLuck),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "Option", d->btItemOption),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "SetOption", d->btItemSetOption),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "SocketCount", d->btItemSocketCount),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "Attribute", d->btItemAttribute),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "Type", d->btItemType),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "Duration", d->dwItemPeriodTime),
	LP_INT_RO(ITEMSHOP_ITEMINFO, "Rank", d->btItemRank),
	LP_END,
};

static ITEMSHOP_ITEMINFO * LuaCashShopItemInfo_Self(lua_State * L)
{
	return (ITEMSHOP_ITEMINFO *)luaL_checkudata(L, 1, LUA_API_CSITEMINFO_TYPE);
}

static int LuaCashShopItemInfo_GetItemCode(lua_State * L)
{
	ITEMSHOP_ITEMINFO * lpInfo = LuaCashShopItemInfo_Self(L);
	lua_pushinteger(L, ITEMGET(lpInfo->wItemGroup, lpInfo->wItemType));
	return 1;
}

static int LuaCashShopItemInfo_GetDescription(lua_State * L)
{
	ITEMSHOP_ITEMINFO * lpInfo = LuaCashShopItemInfo_Self(L);
	lua_pushstring(L, lpInfo->szDescription);
	return 1;
}

static int LuaCashShopItemInfo_GetExc(lua_State * L)	// Exc token (1-based), -1 out of range
{
	ITEMSHOP_ITEMINFO * lpInfo = LuaCashShopItemInfo_Self(L);
	int iIndex = (int)luaL_checkinteger(L, 2) - 1;

	lua_pushinteger(L, (iIndex >= 0 && iIndex < MAX_CASHSHOP_EXC) ? lpInfo->iItemExc[iIndex] : -1);
	return 1;
}

static int LuaCashShopItemInfo_GetSocket(lua_State * L)	// SocketInfo byte (1-based), -1 out of range
{
	ITEMSHOP_ITEMINFO * lpInfo = LuaCashShopItemInfo_Self(L);
	int iIndex = (int)luaL_checkinteger(L, 2) - 1;

	lua_pushinteger(L, (iIndex >= 0 && iIndex < MAX_CASHSHOP_SOCKET) ? lpInfo->btItemSocketInfo[iIndex] : -1);
	return 1;
}

static int LuaCashShopItemInfo_GetOptSlot(lua_State * L)	// OptSlotInfo byte (1-based), -1 out of range
{
	ITEMSHOP_ITEMINFO * lpInfo = LuaCashShopItemInfo_Self(L);
	int iIndex = (int)luaL_checkinteger(L, 2) - 1;

	lua_pushinteger(L, (iIndex >= 0 && iIndex < MAX_CASHSHOP_OPTSLOT) ? lpInfo->btItemOptSlotInfo[iIndex] : -1);
	return 1;
}

static const luaL_Reg LuaCashShopItemInfoMethods[] =
{
	{ "GetItemCode",	LuaCashShopItemInfo_GetItemCode },
	{ "GetDescription",	LuaCashShopItemInfo_GetDescription },
	{ "GetExc",			LuaCashShopItemInfo_GetExc },
	{ "GetSocket",		LuaCashShopItemInfo_GetSocket },
	{ "GetOptSlot",		LuaCashShopItemInfo_GetOptSlot },
	{ NULL,				NULL },
};

static const LUA_API_PROPERTY LuaCashShopItemListProps[] =
{
	LP_INT_RO(ITEMSHOP_ITEMLIST, "Guid", d->btGuid),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "ItemIndex", d->wItemIndex),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "ItemSubIndex", d->wItemSubIndex),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "ItemOptionSelect", d->wItemOptionSelect),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "PackageID", d->wPackageID),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "CoinType", d->btCoinType),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "Price", d->wPrice),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "ItemInfoGUID", d->wItemInfoGUID),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "ItemInfoID", d->wItemInfoID),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "Category", d->ItemCategory),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "GoblinPoint", d->ItemGoblinPoint),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "EnableForSale", d->btEnableForSale),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "EnableForGift", d->btEnableForGift),
	LP_INT_RO(ITEMSHOP_ITEMLIST, "RandomItemPackage", d->btRandomItemPackage),
	LP_END,
};

static int LuaCashShopItemList_IsPackage(lua_State * L)
{
	ITEMSHOP_ITEMLIST * lpList = (ITEMSHOP_ITEMLIST *)luaL_checkudata(L, 1, LUA_API_CSITEMLIST_TYPE);
	lua_pushboolean(L, lpList->wPackageID > 0);
	return 1;
}

static const luaL_Reg LuaCashShopItemListMethods[] =
{
	{ "IsPackage",	LuaCashShopItemList_IsPackage },
	{ NULL,			NULL },
};

void LuaApi_PushCashShopItemList(lua_State * L, void * lpItemList)
{
	if (lpItemList == NULL)
	{
		lua_pushnil(L);
		return;
	}

	LuaApi_PushUserData(L, LUA_API_CSITEMLIST_TYPE, lpItemList, sizeof(ITEMSHOP_ITEMLIST));
}

void LuaApi_PushCashShopItemInfo(lua_State * L, void * lpItemInfo)
{
	if (lpItemInfo == NULL)
	{
		lua_pushnil(L);
		return;
	}

	LuaApi_PushUserData(L, LUA_API_CSITEMINFO_TYPE, lpItemInfo, sizeof(ITEMSHOP_ITEMINFO));
}

// ---------------------------------------------------------------- Server

int LuaApi_GetClassPointsPerLevel(int iClass)
{
	if (iClass < 0 || iClass >= MAX_TYPE_PLAYER)
	{
		return 0;
	}

	return g_ConfigRead.calc.LevelUpPoint[iClass];	// CalcCharacter.ini <class>LevelUpPoint
}

static int LuaServer_GetCode(lua_State * L)
{
	lua_pushinteger(L, g_ConfigRead.server.GetGameServerCode());
	return 1;
}

static int LuaServer_GetName(lua_State * L)
{
	lua_pushstring(L, g_ConfigRead.server.GetServerName());
	return 1;
}

static int LuaServer_GetVIPLevel(lua_State * L)	// VIPSystem.xml server access type, -1 = open server
{
	lua_pushinteger(L, g_VipSystem.GetServerAccessType());
	return 1;
}

static int LuaServer_IsNonPvP(lua_State * L)
{
	lua_pushboolean(L, g_ConfigRead.server.IsNonPvP());
	return 1;
}

static int LuaServer_Is28Option(lua_State * L)
{
	lua_pushboolean(L, g_ConfigRead.data.common.Is28Opt != 0);
	return 1;
}

static int LuaServer_GetClassPointsPerLevel(lua_State * L)
{
	lua_pushinteger(L, LuaApi_GetClassPointsPerLevel((int)luaL_checkinteger(L, 1)));
	return 1;
}

static const luaL_Reg LuaServerFuncs[] =
{
	{ "GetCode",				LuaServer_GetCode },
	{ "GetName",				LuaServer_GetName },
	{ "GetVIPLevel",			LuaServer_GetVIPLevel },
	{ "IsNonPvP",				LuaServer_IsNonPvP },
	{ "Is28Option",				LuaServer_Is28Option },
	{ "GetClassPointsPerLevel",	LuaServer_GetClassPointsPerLevel },
	{ NULL,						NULL },
};

// ---------------------------------------------------------------- Object table

static int LuaObject_GetMax(lua_State * L) { lua_pushinteger(L, g_ConfigRead.server.GetObjectMax()); return 1; }
static int LuaObject_GetMaxMonster(lua_State * L) { lua_pushinteger(L, g_ConfigRead.server.GetObjectMaxMonster()); return 1; }
static int LuaObject_GetMaxUser(lua_State * L) { lua_pushinteger(L, g_ConfigRead.server.GetObjectMaxUser()); return 1; }
static int LuaObject_GetMaxOnlineUser(lua_State * L) { lua_pushinteger(L, g_ConfigRead.server.GetObjectMaxOnlineUser()); return 1; }
static int LuaObject_GetMaxQueueUser(lua_State * L) { lua_pushinteger(L, 0); return 1; }	// the port has no login queue
static int LuaObject_GetMaxItem(lua_State * L) { lua_pushinteger(L, g_ConfigRead.server.GetObjectMaxItem()); return 1; }
static int LuaObject_GetMaxSummonMonster(lua_State * L) { lua_pushinteger(L, g_ConfigRead.server.GetObjectMaxCallMonster()); return 1; }
static int LuaObject_GetStartUserIndex(lua_State * L) { lua_pushinteger(L, g_ConfigRead.server.GetObjectStartUserIndex()); return 1; }

// calls the function at iFunc with the object (and extra value); false = stop. Errors are logged with szName
// ("[Lua Error] ForEachPlayer: %s", dump strings 1409CF220..)
static bool LuaApi_ForEachCall(lua_State * L, int iFunc, const char * szName, int aIndex, int iExtra, bool bExtra, bool & bStop)
{
	lua_pushvalue(L, iFunc);
	LuaApi_PushObject(L, aIndex);

	if (bExtra == true)
	{
		lua_pushinteger(L, iExtra);
	}

	if (lua_pcall(L, bExtra ? 2 : 1, 1, 0) != LUA_OK)
	{
		g_Log.AddC(TColor::Red, "[Lua Error] %s: %s", szName, lua_tostring(L, -1));
		lua_pop(L, 1);
		bStop = true;
		return false;
	}

	bool bResult = !(lua_isboolean(L, -1) && lua_toboolean(L, -1) == 0);
	lua_pop(L, 1);
	bStop = !bResult;
	return bResult;
}

enum LUA_FOREACH_FILTER
{
	LUA_FOREACH_ALL,
	LUA_FOREACH_PLAYER,
	LUA_FOREACH_MONSTER,
};

static bool LuaApi_ForEachMatch(int n, int iFilter)
{
	LPOBJ lpObj = &gObj[n];

	switch (iFilter)
	{
		case LUA_FOREACH_PLAYER:	return lpObj->Type == OBJ_USER && lpObj->Connected >= PLAYER_PLAYING;
		case LUA_FOREACH_MONSTER:	return lpObj->Type == OBJ_MONSTER && lpObj->Connected == PLAYER_PLAYING && lpObj->Live == TRUE;
	}

	return lpObj->Connected > PLAYER_EMPTY;
}

static int LuaObject_ForEachGeneric(lua_State * L, int iFunc, const char * szName, int iFilter, int iMap, int iClass)
{
	luaL_checktype(L, iFunc, LUA_TFUNCTION);

	if (gDisconnect == 1)	// dump 1400C11E0 / 1400C13F2 / 1400C1619 / 1400C1850 / 1400C1A79 / 1400C1CB9: not while the server closes
	{
		return 0;
	}

	int iStart = iFilter == LUA_FOREACH_PLAYER ? g_ConfigRead.server.GetObjectStartUserIndex() : 0;
	int iEnd = iFilter == LUA_FOREACH_MONSTER ? g_ConfigRead.server.GetObjectMaxMonster() : g_ConfigRead.server.GetObjectMax();

	for (int n = iStart; n < iEnd; n++)
	{
		if (LuaApi_ForEachMatch(n, iFilter) == false)
		{
			continue;
		}

		if (iMap != -1 && gObj[n].MapNumber != iMap)
		{
			continue;
		}

		if (iClass != -1 && gObj[n].Class != iClass)
		{
			continue;
		}

		bool bStop = false;
		LuaApi_ForEachCall(L, iFunc, szName, n, 0, false, bStop);

		if (bStop == true)
		{
			break;
		}
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C11C0: Object.ForEach (sol2 binding; ForEach* identified by the order of the dump name table, 1400C1ED0 = ForEachPartyMember confirms it)
static int LuaObject_ForEach(lua_State * L) { return LuaObject_ForEachGeneric(L, 1, "ForEach", LUA_FOREACH_ALL, -1, -1); }
// S22 IGC.GameServer_R_dump.exe sub_1400C13D0: Object.ForEachPlayer (order of the dump name table)
static int LuaObject_ForEachPlayer(lua_State * L) { return LuaObject_ForEachGeneric(L, 1, "ForEachPlayer", LUA_FOREACH_PLAYER, -1, -1); }
// S22 IGC.GameServer_R_dump.exe sub_1400C15F0: Object.ForEachPlayerOnMap (order of the dump name table)
static int LuaObject_ForEachPlayerOnMap(lua_State * L) { return LuaObject_ForEachGeneric(L, 2, "ForEachPlayerOnMap", LUA_FOREACH_PLAYER, (int)luaL_checkinteger(L, 1), -1); }
// S22 IGC.GameServer_R_dump.exe sub_1400C1830: Object.ForEachMonster (order of the dump name table)
static int LuaObject_ForEachMonster(lua_State * L) { return LuaObject_ForEachGeneric(L, 1, "ForEachMonster", LUA_FOREACH_MONSTER, -1, -1); }
// S22 IGC.GameServer_R_dump.exe sub_1400C1A50: Object.ForEachMonsterOnMap (order of the dump name table)
static int LuaObject_ForEachMonsterOnMap(lua_State * L) { return LuaObject_ForEachGeneric(L, 2, "ForEachMonsterOnMap", LUA_FOREACH_MONSTER, (int)luaL_checkinteger(L, 1), -1); }
// S22 IGC.GameServer_R_dump.exe sub_1400C1C90: Object.ForEachMonsterByClass (order of the dump name table)
static int LuaObject_ForEachMonsterByClass(lua_State * L) { return LuaObject_ForEachGeneric(L, 2, "ForEachMonsterByClass", LUA_FOREACH_MONSTER, -1, (int)luaL_checkinteger(L, 1)); }

// S22 IGC.GameServer_R_dump.exe sub_1400C1ED0: Object.ForEachPartyMember (PartyClass::GetPartyCount / GetIndexUser). Nothing while
// the server closes (1400C1EF9) nor for a party number over 4 (1400C1F06, unsigned compare, as the dump); the first Count slots of
// the party (1405A98F0, -1 without party), the members in range (1405AB7C0) that are playing (1400C1F5E)
static int LuaObject_ForEachPartyMember(lua_State * L)
{
	int iPartyNumber = (int)luaL_checkinteger(L, 1);
	luaL_checktype(L, 2, LUA_TFUNCTION);

	if (gDisconnect == 1 || (unsigned int)iPartyNumber > 4)
	{
		return 0;
	}

	int iCount = gParty.GetPartyCount(iPartyNumber);

	for (int i = 0; i < iCount; i++)
	{
		int aIndex = gParty.m_PartyS[iPartyNumber].Number[i];

		if (aIndex < 0 || ObjectMaxRange(aIndex) == false || gObj[aIndex].Connected != PLAYER_PLAYING)
		{
			continue;
		}

		bool bStop = false;
		LuaApi_ForEachCall(L, 2, "ForEachPartyMember", aIndex, 0, false, bStop);

		if (bStop == true)
		{
			break;
		}
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C23F0: Object.ForEachGuildMember (order of the dump name table)
static int LuaObject_ForEachGuildMember(lua_State * L)
{
	const char * szGuildName = luaL_checkstring(L, 1);
	luaL_checktype(L, 2, LUA_TFUNCTION);

	if (gDisconnect == 1)	// dump 1400C2422: not while the server closes
	{
		return 0;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Type != OBJ_USER || gObj[n].Connected < PLAYER_PLAYING || gObj[n].m_PlayerData == NULL ||
			gObj[n].m_PlayerData->GuildNumber <= 0 || strcmp(gObj[n].m_PlayerData->GuildName, szGuildName) != 0)
		{
			continue;
		}

		bool bStop = false;
		LuaApi_ForEachCall(L, 2, "ForEachGuildMember", n, 0, false, bStop);

		if (bStop == true)
		{
			break;
		}
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C2120: Object.ForEachNearby (order of the dump name table)
static int LuaObject_ForEachNearby(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);
	int iRange = (int)luaL_checkinteger(L, 2);
	luaL_checktype(L, 3, LUA_TFUNCTION);

	if (aIndex == -1 || gDisconnect == 1)	// dump 1400C2156: not while the server closes
	{
		return 0;
	}

	LPOBJ lpCenter = &gObj[aIndex];

	for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (n == aIndex || gObj[n].Connected < PLAYER_PLAYING || gObj[n].MapNumber != lpCenter->MapNumber)
		{
			continue;
		}

		int iDistance = gObjCalDistance(lpCenter, &gObj[n]);

		if (iDistance > iRange)
		{
			continue;
		}

		bool bStop = false;
		LuaApi_ForEachCall(L, 3, "ForEachNearby", n, iDistance, true, bStop);

		if (bStop == true)
		{
			break;
		}
	}

	return 0;
}

static int LuaObject_CountOnMap(lua_State * L, int iFilter, const char * szName)
{
	int iMap = (int)luaL_checkinteger(L, 1);
	bool bFilter = lua_isfunction(L, 2) != 0;
	int iStart = iFilter == LUA_FOREACH_PLAYER ? g_ConfigRead.server.GetObjectStartUserIndex() : 0;
	int iEnd = iFilter == LUA_FOREACH_MONSTER ? g_ConfigRead.server.GetObjectMaxMonster() : g_ConfigRead.server.GetObjectMax();
	int iCount = 0;

	for (int n = iStart; n < iEnd; n++)
	{
		if (LuaApi_ForEachMatch(n, iFilter) == false || gObj[n].MapNumber != iMap)
		{
			continue;
		}

		if (bFilter == true)
		{
			lua_pushvalue(L, 2);
			LuaApi_PushObject(L, n);

			if (lua_pcall(L, 1, 1, 0) != LUA_OK)
			{
				g_Log.AddC(TColor::Red, "[Lua Error] %s filter: %s", szName, lua_tostring(L, -1));
				lua_pop(L, 1);
				break;
			}

			bool bMatch = lua_toboolean(L, -1) != 0;
			lua_pop(L, 1);

			if (bMatch == false)
			{
				continue;
			}
		}

		iCount++;
	}

	lua_pushinteger(L, iCount);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C2690: Object.CountPlayersOnMap (order of the dump name table, filter function)
static int LuaObject_CountPlayersOnMap(lua_State * L) { return LuaObject_CountOnMap(L, LUA_FOREACH_PLAYER, "CountPlayersOnMap"); }
// S22 IGC.GameServer_R_dump.exe sub_1400C2900: Object.CountMonstersOnMap (order of the dump name table, filter function)
static int LuaObject_CountMonstersOnMap(lua_State * L) { return LuaObject_CountOnMap(L, LUA_FOREACH_MONSTER, "CountMonstersOnMap"); }

static bool LuaApi_GetBoxPosition(int iMap, int iBeginX, int iBeginY, int iEndX, int iEndY, short & X, short & Y)
{
	if (MAX_MAP_RANGE(iMap) == FALSE)
	{
		return false;
	}

	if (iEndX < iBeginX) std::swap(iBeginX, iEndX);
	if (iEndY < iBeginY) std::swap(iBeginY, iEndY);

	for (int i = 0; i < 100; i++)
	{
		int tx = iBeginX + (iEndX > iBeginX ? rand() % (iEndX - iBeginX + 1) : 0);
		int ty = iBeginY + (iEndY > iBeginY ? rand() % (iEndY - iBeginY + 1) : 0);
		BYTE btAttr = MapC[iMap].GetAttr(tx, ty);

		if ((btAttr & 1) != 1 && (btAttr & 4) != 4 && (btAttr & 8) != 8)
		{
			X = tx;
			Y = ty;
			return true;
		}
	}

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C2B70 (CLuaWrapper::LuaAddMonster): Object.AddMonster(class, map, x1, y1, x2, y2[, element]).
// The position starts at x1 / y1 and takes a walkable cell of the box when one is found (the dump does not check the box result);
// a failed gObjSetMonster deletes the object. iDir -1 = random (the dump always draws it; the tracker spawns pass their dir)
int LuaApi_AddMonster(int iClass, int iMap, int iBeginX, int iBeginY, int iEndX, int iEndY, int iElement, int iDir)
{
	int iIndex = gObjAddMonster(iMap);

	if (iIndex < 0)
	{
		g_Log.Add("[LuaAddMonster] AddMonster fail!! [INDEX]:%d", iClass);
		return -1;
	}

	LPOBJ lpObj = &gObj[iIndex];
	lpObj->m_PosNum = -1;
	lpObj->MapNumber = iMap;
	lpObj->X = iBeginX;
	lpObj->Y = iBeginY;

	LuaApi_GetBoxPosition(iMap, iBeginX, iBeginY, iEndX, iEndY, lpObj->X, lpObj->Y);

	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;
	lpObj->Dir = (iDir >= 0 && iDir < 8) ? iDir : rand() % 8;
	lpObj->StartX = (BYTE)lpObj->X;
	lpObj->StartY = (BYTE)lpObj->Y;
	lpObj->DieRegen = FALSE;
	lpObj->MaxRegenTime = 0;

	if (gObjSetMonster(iIndex, iClass) == FALSE)
	{
		gObjDel(iIndex);
		g_Log.Add("[LuaAddMonster][Error] error : %s %d", __FILE__, __LINE__);
		return -1;
	}

	if (iElement > 0)
	{
		lpObj->m_iPentagramMainAttribute = iElement;
	}

	return iIndex;
}

static int LuaObject_AddMonster(lua_State * L)
{
	lua_pushinteger(L, LuaApi_AddMonster((int)luaL_checkinteger(L, 1), (int)luaL_checkinteger(L, 2), (int)luaL_checkinteger(L, 3),
		(int)luaL_checkinteger(L, 4), (int)luaL_checkinteger(L, 5), (int)luaL_checkinteger(L, 6), (int)luaL_optinteger(L, 7, 0), -1));
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C2EB0 (CLuaWrapper::LuaDelMonster): Object.DelMonster(index), the gObjDel result. The dump
// deletes any index; out of range indexes and players are refused here (gObjDel of a connected player)
static int LuaObject_DelMonster(lua_State * L)
{
	int aIndex = (int)luaL_checkinteger(L, 1);

	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type == OBJ_USER)
	{
		lua_pushinteger(L, 0);
		return 1;
	}

	lua_pushinteger(L, gObjDel(aIndex));
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C2D40 (CLuaWrapper::LuaAddNPC): Object.AddNPC(class, map, x, y[, npcType]): random direction,
// the NPC type byte and the object type NPC after gObjSetMonster
static int LuaObject_AddNPC(lua_State * L)
{
	int iClass = (int)luaL_checkinteger(L, 1);
	int iMap = (int)luaL_checkinteger(L, 2);
	int iX = (int)luaL_checkinteger(L, 3);
	int iY = (int)luaL_checkinteger(L, 4);
	int iNpcType = (int)luaL_optinteger(L, 5, 0);
	int iIndex = gObjAddMonster(iMap);

	if (iIndex < 0)
	{
		g_Log.Add("[LuaAddNPC] AddNPC fail!! [INDEX]:%d", iClass);
		lua_pushinteger(L, -1);
		return 1;
	}

	LPOBJ lpObj = &gObj[iIndex];
	lpObj->m_PosNum = -1;
	lpObj->MapNumber = iMap;
	lpObj->X = iX;
	lpObj->Y = iY;
	lpObj->TX = iX;
	lpObj->TY = iY;
	lpObj->m_OldX = iX;
	lpObj->m_OldY = iY;
	lpObj->StartX = (BYTE)iX;
	lpObj->StartY = (BYTE)iY;
	lpObj->Dir = rand() % 8;
	lpObj->DieRegen = FALSE;
	lpObj->MaxRegenTime = 0;

	if (gObjSetMonster(iIndex, iClass) == FALSE)
	{
		gObjDel(iIndex);
		g_Log.Add("[LuaAddNPC][Error] error : %s %d", __FILE__, __LINE__);
		lua_pushinteger(L, -1);
		return 1;
	}

	lpObj->m_btNpcType = iNpcType;
	lpObj->Type = OBJ_NPC;	// dump 1400C2E82
	lua_pushinteger(L, iIndex);
	return 1;
}

static const luaL_Reg LuaObjectFuncs[] =
{
	{ "GetMax",					LuaObject_GetMax },
	{ "GetMaxMonster",			LuaObject_GetMaxMonster },
	{ "GetMaxUser",				LuaObject_GetMaxUser },
	{ "GetMaxOnlineUser",		LuaObject_GetMaxOnlineUser },
	{ "GetMaxQueueUser",		LuaObject_GetMaxQueueUser },
	{ "GetMaxItem",				LuaObject_GetMaxItem },
	{ "GetMaxSummonMonster",	LuaObject_GetMaxSummonMonster },
	{ "GetStartUserIndex",		LuaObject_GetStartUserIndex },
	{ "ForEach",				LuaObject_ForEach },
	{ "ForEachPlayer",			LuaObject_ForEachPlayer },
	{ "ForEachPlayerOnMap",		LuaObject_ForEachPlayerOnMap },
	{ "ForEachMonster",			LuaObject_ForEachMonster },
	{ "ForEachMonsterOnMap",	LuaObject_ForEachMonsterOnMap },
	{ "ForEachMonsterByClass",	LuaObject_ForEachMonsterByClass },
	{ "ForEachPartyMember",		LuaObject_ForEachPartyMember },
	{ "ForEachNearby",			LuaObject_ForEachNearby },
	{ "ForEachGuildMember",		LuaObject_ForEachGuildMember },
	{ "CountPlayersOnMap",		LuaObject_CountPlayersOnMap },
	{ "CountMonstersOnMap",		LuaObject_CountMonstersOnMap },
	{ "AddMonster",				LuaObject_AddMonster },
	{ "AddNPC",					LuaObject_AddNPC },
	{ "DelMonster",				LuaObject_DelMonster },
	{ NULL,						NULL },
};

// ---------------------------------------------------------------- Player

// dump 1400C5360 (CLuaWrapper, LuaWrapper.h): the guard chain of the item handlers (Enums.ItemActionBlock); the same chain
// is inlined in DailyRewards (1400A11C0) and ItemBank (1400AACD0 / 1400AB5A0). No native caller: the dump binds it from the
// virtualized Lua registration.
int LuaApi_CheckItemAction(LPOBJ lpObj)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return LUA_ITEM_ACTION_BAD_INDEX;
	}

	if (lpObj->m_PlayerData->m_bSecurityCheck == false || lpObj->m_PlayerData->m_bItemLockCheck == false)	// PD+248 / PD+256
	{
		return LUA_ITEM_ACTION_SECURITY;
	}

	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true)
	{
		return LUA_ITEM_ACTION_MAP_MOVE;
	}

	if (lpObj->CloseType >= 0)
	{
		return LUA_ITEM_ACTION_LOGOUT;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)	// PD+0x12688
	{
		return LUA_ITEM_ACTION_PERSONAL_SHOP;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)	// 14043A1D0
	{
		return LUA_ITEM_ACTION_GREMORY_WAIT;
	}

	if (g_PersonalStore.IsTransaction(lpObj) == true)	// 14046DA90
	{
		return LUA_ITEM_ACTION_STORE_WAIT;
	}

	if (lpObj->m_PlayerData->m_JoinUnityBattle == 1 && g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)	// PD+0xD24C
	{
		return LUA_ITEM_ACTION_BATTLE_CORE;
	}

	if (lpObj->m_IfState.use == 1)
	{
		return LUA_ITEM_ACTION_IF_STATE;
	}

	if (lpObj->m_PlayerData->m_bIsMining == true)	// PD+0xD204
	{
		return LUA_ITEM_ACTION_MINING;
	}

	if (ObjectMaxRange(lpObj->m_iDuelUser) == true || ObjectMaxRange(lpObj->m_iDuelUserReserved) == true ||
		ObjectMaxRange(lpObj->m_iDuelUserRequested) == true || g_NewPVP.IsObserver(*lpObj) != FALSE)
	{
		return LUA_ITEM_ACTION_DUEL;
	}

	if (gObjFixInventoryPointer(lpObj->m_Index) == false)
	{
		g_Log.Add("[Fix Inv.Ptr] False Location - %s, %d", __FILE__, __LINE__);
	}

	if (lpObj->pTransaction == 1)
	{
		return LUA_ITEM_ACTION_TRANSACTION;
	}

	return LUA_ITEM_ACTION_OK;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C2FA0: Player.IsConnected
static int LuaPlayer_IsConnected(lua_State * L)
{
	int aIndex = (int)luaL_checkinteger(L, 1);
	lua_pushboolean(L, ObjectMaxRange(aIndex) && gObjIsConnected(aIndex) == TRUE);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C46F0: Player.GetObjByIndex (gObjIsConnected)
static int LuaPlayer_GetObjByIndex(lua_State * L)
{
	int aIndex = (int)luaL_checkinteger(L, 1);

	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Connected == PLAYER_EMPTY)
	{
		lua_pushnil(L);
		return 1;
	}

	LuaApi_PushObject(L, aIndex);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C4740: Player.GetObjByName (gObjIsConnected)
static int LuaPlayer_GetObjByName(lua_State * L)
{
	LPOBJ lpObj = gObjFind((char *)luaL_checkstring(L, 1));
	LuaApi_PushObject(L, lpObj != NULL ? lpObj->m_Index : -1);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C2FD0: Player.GetIndexByName, gObjGetIndex (140666780 from 1400C2FE7): a playing user of
// that name, -1 if none
static int LuaPlayer_GetIndexByName(lua_State * L)
{
	lua_pushinteger(L, gObjGetIndex((char *)luaL_checkstring(L, 1)));
	return 1;
}

static int LuaPlayer_SetMoney(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	__int64 i64Amount = LuaApi_ToInt64(L, 2);
	bool bReset = LuaApi_ToInt(L, 3) != 0;

	if (lpObj == NULL)
	{
		return 0;
	}

	__int64 i64Money = (bReset ? 0 : (__int64)lpObj->m_PlayerData->Money) + i64Amount;
	i64Money = max(0, min(i64Money, (__int64)MAX_ZEN));
	lpObj->m_PlayerData->Money = (int)i64Money;
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C31B0: Player.SetRuud
static int LuaPlayer_SetRuud(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iRuud = LuaApi_ToInt(L, 2);
	int iObtained = LuaApi_ToInt(L, 3);
	bool bNotify = LuaApi_ToInt(L, 4) != 0;

	if (lpObj == NULL)
	{
		return 0;
	}

	lpObj->m_PlayerData->Ruud = max(0, iRuud + iObtained);
	GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, iObtained, bNotify);
	return 0;
}

static int LuaPlayer_DoReset(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj != NULL)
	{
		g_ResetSystem.Reset(lpObj->m_Index);
	}

	return 0;
}

static int LuaPlayer_GetEvo(lua_State * L)	// 1..5, -1 when not a player
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	lua_pushinteger(L, lpObj != NULL ? lpObj->m_PlayerData->ChangeUP + 1 : -1);
	return 1;
}

static int LuaPlayer_ReCalc(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj != NULL)
	{
		gObjCalCharacter.CalcCharacter(lpObj->m_Index);
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C3280: Player.SendLife
static int LuaPlayer_SendLife(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		GSProtocol.GCReFillSend(aIndex, LuaApi_ToInt(L, 2), (BYTE)LuaApi_ToInt(L, 3), 0, (WORD)LuaApi_ToInt(L, 4));
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C32A0: Player.SendMana
static int LuaPlayer_SendMana(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		GSProtocol.GCManaSend(aIndex, LuaApi_ToInt(L, 2), (BYTE)LuaApi_ToInt(L, 3), 0, (WORD)LuaApi_ToInt(L, 4));
	}

	return 0;
}

static int LuaPlayer_SendPKLevel(lua_State * L)	// undocumented, dump name table "SendPKLevel"
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj != NULL)
	{
		GSProtocol.GCPkLevelSend(lpObj->m_Index, lpObj->m_PK_Level);
	}

	return 0;
}

static int LuaPlayer_SaveCharacter(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj != NULL && lpObj->Connected == PLAYER_PLAYING)
	{
		GJSetCharacterInfo(lpObj, lpObj->m_Index, FALSE);
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C3230: Player.SetExp
static int LuaPlayer_SetExp(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj == NULL)
	{
		return 0;
	}

	int iTarget = LuaApi_ToInt(L, 2);
	UINT64 i64Exp = (UINT64)LuaApi_ToInt64(L, 3);
	int iDamage = LuaApi_ToInt(L, 4);
	int iMSBFlag = LuaApi_ToInt(L, 5);
	int iMonsterType = LuaApi_ToInt(L, 6);

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)
	{
		GSProtocol.GCKillPlayerMasterExpSend(lpObj->m_Index, iTarget, i64Exp, iDamage, iMSBFlag, 0, 0, iMonsterType);
	}
	else
	{
		GSProtocol.GCKillPlayerExpSend(lpObj->m_Index, iTarget, i64Exp, iDamage, iMSBFlag, 0, 0, iMonsterType);
	}

	return 0;
}

static int LuaPlayer_SendTradeOkButton(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		GSProtocol.GCTradeOkButtonSend(aIndex, (BYTE)LuaApi_ToInt(L, 2));
	}

	return 0;
}

static int LuaPlayer_SendTradeCancel(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		GSProtocol.CGTradeResult(aIndex, (BYTE)LuaApi_ToInt(L, 2));
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C3300: Player.SendTradeResponse
static int LuaPlayer_SendTradeResponse(lua_State * L)
{
	bool bResponse = LuaApi_ToInt(L, 1) != 0;
	int aIndex = LuaApi_ObjectArg(L, 2);
	const char * szName = luaL_optstring(L, 3, "");

	if (aIndex != -1)
	{
		GSProtocol.GCTradeResponseSend(bResponse, aIndex, (char *)szName, LuaApi_ToInt(L, 4), LuaApi_ToInt(L, 5));
	}

	return 0;
}

static int LuaPlayer_TradeOkButton(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjTradeOkButton(aIndex);
	}

	return 0;
}

static int LuaPlayer_TradeCancel(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjTradeCancel(aIndex);
	}

	return 0;
}

static int LuaPlayer_CheckItemAction(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);
	lua_pushinteger(L, LuaApi_CheckItemAction(aIndex != -1 ? &gObj[aIndex] : NULL));
	return 1;
}

static int LuaPlayer_CloseSet(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj != NULL)
	{
		gObjCloseSet(lpObj->m_Index, LuaApi_ToInt(L, 2));
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C5530 (gObjSetViewSkin): Player.SetShopSkin(oPlayer, skin), the skin shown when not transformed
// (PlayerData m_iViewSkin, -1 none, up to 65534; gObjGetViewSkin). A change is shown at once (viewport created again) to a
// connected player without a transformation. The binding name is the one of the dump name table between CloseSet and the cash
// shop table; its registration is virtualized
static int LuaPlayer_SetShopSkin(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iSkin = LuaApi_ToInt(L, 2);

	if (lpObj == NULL || lpObj->m_PlayerData == NULL || (unsigned int)(iSkin + 1) > 0xFFFF)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	if (lpObj->m_PlayerData->m_iViewSkin != iSkin)
	{
		lpObj->m_PlayerData->m_iViewSkin = iSkin;

		if (lpObj->m_Change < 0 && gObjIsConnectedGP(lpObj->m_Index) == 1)
		{
			gObjViewportListProtocolCreate(lpObj);
		}
	}

	lua_pushboolean(L, true);
	return 1;
}

static const luaL_Reg LuaPlayerFuncs[] =
{
	{ "IsConnected",		LuaPlayer_IsConnected },
	{ "GetObjByIndex",		LuaPlayer_GetObjByIndex },
	{ "GetObjByName",		LuaPlayer_GetObjByName },
	{ "GetIndexByName",		LuaPlayer_GetIndexByName },
	{ "GetEvo",				LuaPlayer_GetEvo },
	{ "ReCalc",				LuaPlayer_ReCalc },
	{ "DoReset",			LuaPlayer_DoReset },
	{ "SendPKLevel",		LuaPlayer_SendPKLevel },
	{ "SetMoney",			LuaPlayer_SetMoney },
	{ "SetRuud",			LuaPlayer_SetRuud },
	{ "SetExp",				LuaPlayer_SetExp },
	{ "SaveCharacter",		LuaPlayer_SaveCharacter },
	{ "SendLife",			LuaPlayer_SendLife },
	{ "SendMana",			LuaPlayer_SendMana },
	{ "SendTradeOkButton",	LuaPlayer_SendTradeOkButton },
	{ "SendTradeCancel",	LuaPlayer_SendTradeCancel },
	{ "SendTradeResponse",	LuaPlayer_SendTradeResponse },
	{ "TradeOkButton",		LuaPlayer_TradeOkButton },
	{ "TradeCancel",		LuaPlayer_TradeCancel },
	{ "CheckItemAction",	LuaPlayer_CheckItemAction },
	{ "CloseSet",			LuaPlayer_CloseSet },
	{ "SetShopSkin",		LuaPlayer_SetShopSkin },
	{ NULL,					NULL },
};

// ---------------------------------------------------------------- Coin (0 Zen, 1 WCoin, 2 Goblin Point, 3 Ruud)

enum LUA_COIN_TYPE
{
	LUA_COIN_ZEN = 0,
	LUA_COIN_WCOIN = 1,
	LUA_COIN_GOBLIN = 2,
	LUA_COIN_RUUD = 3,
};

static __int64 LuaCoin_GetBalance(LPOBJ lpObj, int iType)
{
	switch (iType)
	{
		case LUA_COIN_ZEN:		return lpObj->m_PlayerData->Money;
		case LUA_COIN_WCOIN:	return lpObj->m_PlayerData->m_WCoinC;
		case LUA_COIN_GOBLIN:	return lpObj->m_PlayerData->m_GoblinPoint;
		case LUA_COIN_RUUD:		return lpObj->m_PlayerData->Ruud;
	}

	return 0;
}

static int LuaCoin_IsValidType(lua_State * L)
{
	int iType = LuaApi_ToInt(L, 1);
	lua_pushboolean(L, iType >= LUA_COIN_ZEN && iType <= LUA_COIN_RUUD);
	return 1;
}

static int LuaCoin_Get(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	lua_pushnumber(L, lpObj != NULL ? (lua_Number)LuaCoin_GetBalance(lpObj, LuaApi_ToInt(L, 2)) : 0);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C5620: Coin.Check (CGMMng::CoinCheck 1402D3610 for WCoin / Goblin Point). A player object
// first (1400C5627..1400C563D, false), an amount of 0 or less is true, then the user must be playing (1400C5651); Zen unsigned
// (1400C5694), WCoin / Goblin Point by CoinCheck without message (1400C568A), Ruud (1400C566F); another type is false
static int LuaCoin_Check(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iType = LuaApi_ToInt(L, 2);
	int iAmount = LuaApi_ToInt(L, 3);

	if (lpObj == NULL)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	if (iAmount <= 0)
	{
		lua_pushboolean(L, true);
		return 1;
	}

	if (gObjIsConnectedGP(lpObj->m_Index) == FALSE)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	bool bResult = false;

	switch (iType)
	{
		case LUA_COIN_ZEN:		bResult = (unsigned int)lpObj->m_PlayerData->Money >= (unsigned int)iAmount;	break;
		case LUA_COIN_WCOIN:
		case LUA_COIN_GOBLIN:	bResult = cManager.CoinCheck(lpObj->m_Index, iType - 1, iAmount, true);	break;
		case LUA_COIN_RUUD:		bResult = lpObj->m_PlayerData->Ruud >= iAmount;	break;
	}

	lua_pushboolean(L, bResult);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C56B0 (CLuaWrapper::LuaCoinCharge): Coin.Charge(oPlayer, type, amount). An amount of 0 or less
// changes nothing and succeeds; the player must be connected; the balance is checked first (WCoin / Goblin Point by
// CGMMng::CoinCheck without message) and the coin is charged: Zen + GCMoneySend, WCoin / Goblin Point by CGMMng::CoinCharge (DS
// D7:01), Ruud + GCSendRuud
static int LuaCoin_Charge(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iType = LuaApi_ToInt(L, 2);
	int iAmount = (int)LuaApi_ToInt64(L, 3);

	if (lpObj == NULL || lpObj->m_PlayerData == NULL)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	if (iAmount <= 0)
	{
		lua_pushboolean(L, true);
		return 1;
	}

	if (gObjIsConnectedGP(lpObj->m_Index) == FALSE)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	bool bResult = false;

	switch (iType)
	{
		case LUA_COIN_ZEN:
			if ((DWORD)lpObj->m_PlayerData->Money >= (DWORD)iAmount)
			{
				lpObj->m_PlayerData->Money -= iAmount;
				GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
				bResult = true;
			}
			break;

		case LUA_COIN_WCOIN:
		case LUA_COIN_GOBLIN:
			if (cManager.CoinCheck(lpObj->m_Index, iType - 1, iAmount, true) == true)
			{
				bResult = cManager.CoinCharge(lpObj->m_Index, iType - 1, iAmount, "CLuaWrapper::LuaCoinCharge", 0);
			}
			break;

		case LUA_COIN_RUUD:
			if (lpObj->m_PlayerData->Ruud >= iAmount)
			{
				lpObj->m_PlayerData->Ruud -= iAmount;
				GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, 0, 0);
				bResult = true;
			}
			break;
	}

	lua_pushboolean(L, bResult);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C5820 (CLuaWrapper::LuaCoinAdd): Coin.Add(oPlayer, type, amount). An amount of 0 or less changes
// nothing and succeeds; Zen + GCMoneySend, WCoin / Goblin Point by CGMMng::CoinAdd, Ruud + GCSendRuud with the amount. The dump adds
// the Zen without a limit: over MAX_ZEN it fails here (the client and the save keep the limit)
static int LuaCoin_Add(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iType = LuaApi_ToInt(L, 2);
	int iAmount = (int)LuaApi_ToInt64(L, 3);

	if (lpObj == NULL || lpObj->m_PlayerData == NULL)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	if (iAmount <= 0)
	{
		lua_pushboolean(L, true);
		return 1;
	}

	bool bResult = false;

	switch (iType)
	{
		case LUA_COIN_ZEN:
			if ((__int64)lpObj->m_PlayerData->Money + iAmount <= MAX_ZEN)
			{
				lpObj->m_PlayerData->Money += iAmount;
				GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
				bResult = true;
			}
			break;

		case LUA_COIN_WCOIN:
		case LUA_COIN_GOBLIN:
			bResult = cManager.CoinAdd(lpObj->m_Index, iType - 1, iAmount, "CLuaWrapper::LuaCoinAdd", 0);
			break;

		case LUA_COIN_RUUD:
			lpObj->m_PlayerData->Ruud += iAmount;
			GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, iAmount, 0);
			bResult = true;
			break;
	}

	lua_pushboolean(L, bResult);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C58E0: Coin.GetName, the Lang text in the language of the object (default language without
// one): Zen 645 (1400C5940), WCoin / Goblin Point 646 / 647 (CGMMng 1402D3C10, 1400C5939), Ruud 888 (1400C592E); "" for another type
static int LuaCoin_GetName(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);
	int iType = LuaApi_ToInt(L, 2);
	int iLangID = (aIndex != -1) ? gObj[aIndex].m_iLangID : 0;
	int iTextID = -1;

	switch (iType)
	{
		case LUA_COIN_ZEN:		iTextID = 645;	break;
		case LUA_COIN_WCOIN:	iTextID = 646;	break;
		case LUA_COIN_GOBLIN:	iTextID = 647;	break;
		case LUA_COIN_RUUD:		iTextID = 888;	break;
	}

	lua_pushstring(L, (iTextID != -1) ? Lang.GetText(iLangID, iTextID) : "");
	return 1;
}

static const luaL_Reg LuaCoinFuncs[] =
{
	{ "IsValidType",	LuaCoin_IsValidType },
	{ "Get",			LuaCoin_Get },
	{ "Check",			LuaCoin_Check },
	{ "Charge",			LuaCoin_Charge },
	{ "Add",			LuaCoin_Add },
	{ "GetName",		LuaCoin_GetName },
	{ NULL,				NULL },
};

// ---------------------------------------------------------------- Combat

static int LuaCombat_GetTopDamageDealer(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);
	lua_pushinteger(L, aIndex != -1 ? gObjMonsterTopHitDamageUser(&gObj[aIndex]) : -1);
	return 1;
}

static const luaL_Reg LuaCombatFuncs[] =
{
	{ "GetTopDamageDealer",	LuaCombat_GetTopDamageDealer },
	{ NULL,					NULL },
};

// ---------------------------------------------------------------- Stats

enum LUA_API_STAT
{
	LUA_STAT_STRENGTH = 0,
	LUA_STAT_AGILITY = 1,
	LUA_STAT_VITALITY = 2,
	LUA_STAT_ENERGY = 3,
	LUA_STAT_COMMAND = 4,
};

enum LUA_API_STAT_GET
{
	LUA_STAT_PERMANENT = 1,
	LUA_STAT_VARIABLE = 2,
	LUA_STAT_BOTHTYPE = 3,
};

// Stats.Get(Object, STAT_*, STAT_PERMANENT / STAT_VARIABLE / STAT_BOTHTYPE), 0 for monsters.
// The variable part (AddStrength..) already holds the master tree (ObjCalCharacter, m_MPSkillOpt) and ability card
// (CAbilityCard::CalcCharacter) stat bonuses, as in the dump.
static int LuaStats_Get(lua_State * L)
{
	int aIndex = LuaApi_ToObjectIndex(L, 1);
	int iStat = (int)luaL_checkinteger(L, 2);
	int iGetType = (int)luaL_optinteger(L, 3, LUA_STAT_BOTHTYPE);

	if (aIndex == -1 || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].m_PlayerData == NULL)
	{
		lua_pushinteger(L, 0);
		return 1;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iPermanent = 0;
	int iVariable = 0;

	switch (iStat)
	{
		case LUA_STAT_STRENGTH:	iPermanent = lpObj->m_PlayerData->Strength;		iVariable = lpObj->AddStrength;		break;
		case LUA_STAT_AGILITY:	iPermanent = lpObj->m_PlayerData->Dexterity;	iVariable = lpObj->AddDexterity;	break;
		case LUA_STAT_VITALITY:	iPermanent = lpObj->m_PlayerData->Vitality;		iVariable = lpObj->AddVitality;		break;
		case LUA_STAT_ENERGY:	iPermanent = lpObj->m_PlayerData->Energy;		iVariable = lpObj->AddEnergy;		break;
		case LUA_STAT_COMMAND:	iPermanent = lpObj->Leadership;					iVariable = lpObj->AddLeadership;	break;
	}

	int iValue = 0;

	if ((iGetType & LUA_STAT_PERMANENT) != 0)
	{
		iValue += iPermanent;
	}

	if ((iGetType & LUA_STAT_VARIABLE) != 0)
	{
		iValue += iVariable;
	}

	lua_pushinteger(L, iValue);
	return 1;
}

// FA:90 with the changed stat (dump 14032F850 ConsumeItem: btResult = stat type, WORD value, int LevelUpPoint)
static void LuaStats_SendUpdate(int aIndex, int iStatType, int iStatValue, int iLevelUpPoint)
{
	PMSG_LEVELUP_POINT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x90, sizeof(pMsg));
	pMsg.btStatType = (BYTE)iStatType;
	pMsg.wStatValue = (WORD)iStatValue;
	pMsg.iLevelUpPoint = iLevelUpPoint;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

static WORD * LuaStats_GetStat(LPOBJ lpObj, int iStat, bool bAdditional)
{
	switch (iStat)
	{
		case LUA_STAT_STRENGTH:	return bAdditional ? &lpObj->m_PlayerData->m_wAddStrength : &lpObj->m_PlayerData->Strength;
		case LUA_STAT_AGILITY:	return bAdditional ? &lpObj->m_PlayerData->m_wAddDexterity : &lpObj->m_PlayerData->Dexterity;
		case LUA_STAT_VITALITY:	return bAdditional ? &lpObj->m_PlayerData->m_wAddVitality : &lpObj->m_PlayerData->Vitality;
		case LUA_STAT_ENERGY:	return bAdditional ? &lpObj->m_PlayerData->m_wAddEnergy : &lpObj->m_PlayerData->Energy;
		case LUA_STAT_COMMAND:	return bAdditional ? &lpObj->m_PlayerData->m_wAddLeadership : &lpObj->Leadership;
	}

	return NULL;
}

// Stats.Set(iPlayerIndex, iStatType, iStatValue, iStatAddType 0 base / 1 additional, iLevelUpPoint used)
static int LuaStats_Set(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iStat = LuaApi_ToInt(L, 2);
	int iValue = LuaApi_ToInt(L, 3);
	int iAddType = LuaApi_ToInt(L, 4);
	int iLevelUpPoint = LuaApi_ToInt(L, 5);

	if (lpObj == NULL)
	{
		return 0;
	}

	WORD * lpStat = LuaStats_GetStat(lpObj, iStat, iAddType == 1);

	if (lpStat == NULL)
	{
		return 0;
	}

	*lpStat = (WORD)max(0, min((int)*lpStat + iValue, 0xFFFF));
	lpObj->m_PlayerData->LevelUpPoint = max(0, lpObj->m_PlayerData->LevelUpPoint - iLevelUpPoint);

	gObjCalCharacter.CalcCharacter(lpObj->m_Index);
	LuaStats_SendUpdate(lpObj->m_Index, iStat, *LuaStats_GetStat(lpObj, iStat, false), lpObj->m_PlayerData->LevelUpPoint);
	return 0;
}

static int LuaStats_SendUpdateLua(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		LuaStats_SendUpdate(aIndex, LuaApi_ToInt(L, 2), LuaApi_ToInt(L, 3), LuaApi_ToInt(L, 4));
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C35B0: Stats.LevelUp
static int LuaStats_LevelUp(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj == NULL)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	lua_pushboolean(L, gObjLevelUp(lpObj, (UINT64)LuaApi_ToInt64(L, 2), LuaApi_ToInt(L, 3), luaL_optstring(L, 4, "Lua")));
	return 1;
}

static const luaL_Reg LuaStatsFuncs[] =
{
	{ "Get",			LuaStats_Get },
	{ "Set",			LuaStats_Set },
	{ "SendUpdate",		LuaStats_SendUpdateLua },
	{ "LevelUp",		LuaStats_LevelUp },
	{ NULL,				NULL },
};

// ---------------------------------------------------------------- Inventory

// S22 IGC.GameServer_R_dump.exe sub_1400C2ED0: Inventory.SendUpdate (gObjIsConnected + DataSend; before SendDelete in the dump)
static int LuaInventory_SendUpdate(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iPos = LuaApi_ToInt(L, 2);

	if (lpObj != NULL && iPos >= 0 && iPos < INVENTORY_SIZE)
	{
		GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iPos);
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C2F30: Inventory.SendDelete (gObjIsConnected + DataSend)
static int LuaInventory_SendDelete(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iPos = LuaApi_ToInt(L, 2);

	if (lpObj != NULL && iPos >= 0 && iPos < INVENTORY_SIZE)
	{
		GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
	}

	return 0;
}

static int LuaInventory_SendList(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj != NULL)
	{
		GCItemListSend(lpObj->m_Index);
	}

	return 0;
}

static int LuaInventory_HasSpace(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	lua_pushboolean(L, lpObj != NULL && CheckInventoryEmptySpace(lpObj, LuaApi_ToInt(L, 2), LuaApi_ToInt(L, 3)) != 0);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C3650: Inventory.Insert
static int LuaInventory_Insert(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	CItem * lpItem = LuaApi_ToItem(L, 2);

	if (lpObj == NULL || lpItem == NULL)
	{
		lua_pushinteger(L, 0xFF);
		return 1;
	}

	// dump 1400C36CF: gObjInventoryInsertItem (140675DE0) only, the script sends the item (Inventory.SendUpdate)
	lua_pushinteger(L, gObjInventoryInsertItem(lpObj->m_Index, *lpItem));
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C3700: Inventory.InsertAt
static int LuaInventory_InsertAt(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	CItem * lpItem = LuaApi_ToItem(L, 2);
	int iPos = LuaApi_ToInt(L, 3);

	if (lpObj == NULL || lpItem == NULL || iPos < 0 || iPos >= INVENTORY_SIZE)
	{
		lua_pushinteger(L, 0xFF);
		return 1;
	}

	// dump 1400C377F: gObjInventoryInsertItemAtPos (140676070) only, the script sends the item (Inventory.SendUpdate)
	lua_pushinteger(L, gObjInventoryInsertItemAtPos(lpObj->m_Index, *lpItem, (BYTE)iPos));
	return 1;
}

static int LuaInventory_Delete(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iPos = LuaApi_ToInt(L, 2);

	if (lpObj != NULL && iPos >= 0 && iPos < INVENTORY_SIZE)
	{
		gObjInventoryDeleteItem(lpObj->m_Index, iPos);
	}

	return 0;
}

static int LuaInventory_SetSlot(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iPos = LuaApi_ToInt(L, 2);

	if (lpObj != NULL && iPos >= 0 && iPos < INVENTORY_SIZE)
	{
		gObjInventoryItemSet(lpObj->m_Index, iPos, (BYTE)LuaApi_ToInt(L, 3));
	}

	return 0;
}

static int LuaInventory_ReduceDur(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);
	int iPos = LuaApi_ToInt(L, 2);
	int iMinus = LuaApi_ToInt(L, 3);

	if (lpObj == NULL || iPos < 0 || iPos >= INVENTORY_SIZE || lpObj->pInventory[iPos].IsItem() == FALSE)
	{
		lua_pushinteger(L, 0);
		return 1;
	}

	CItem * lpItem = &lpObj->pInventory[iPos];
	lpItem->m_Durability = max(0.0f, lpItem->m_Durability - (float)iMinus);

	if (lpItem->m_Durability <= 0.0f)
	{
		gObjInventoryItemSet(lpObj->m_Index, iPos, 0xFF);
		lpItem->Clear();
		GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
		lua_pushinteger(L, 0);
		return 1;
	}

	GSProtocol.GCItemDurSend(lpObj->m_Index, iPos, (BYTE)lpItem->m_Durability, 0);
	lua_pushinteger(L, (int)lpItem->m_Durability);
	return 1;
}

static int LuaInventory_RectCheck(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj == NULL)
	{
		lua_pushinteger(L, 0xFF);
		return 1;
	}

	lua_pushinteger(L, gObjInventoryRectCheck(lpObj->m_Index, LuaApi_ToInt(L, 2), LuaApi_ToInt(L, 3), LuaApi_ToInt(L, 4), LuaApi_ToInt(L, 5)));
	return 1;
}

static const luaL_Reg LuaInventoryFuncs[] =
{
	{ "SendUpdate",		LuaInventory_SendUpdate },
	{ "SendDelete",		LuaInventory_SendDelete },
	{ "SendList",		LuaInventory_SendList },
	{ "HasSpace",		LuaInventory_HasSpace },
	{ "Insert",			LuaInventory_Insert },
	{ "InsertAt",		LuaInventory_InsertAt },
	{ "Delete",			LuaInventory_Delete },
	{ "SetSlot",		LuaInventory_SetSlot },
	{ "ReduceDur",		LuaInventory_ReduceDur },
	{ "RectCheck",		LuaInventory_RectCheck },
	{ NULL,				NULL },
};

// ---------------------------------------------------------------- Item

static int LuaItem_IsValid(lua_State * L)
{
	lua_pushinteger(L, IsItem((int)luaL_checkinteger(L, 1)) ? 1 : 0);
	return 1;
}

static int LuaItem_GetKindA(lua_State * L)
{
	int iItemNum = (int)luaL_checkinteger(L, 1);
	lua_pushinteger(L, IsItem(iItemNum) ? ItemAttribute[iItemNum].ItemKindA : 0);
	return 1;
}

static int LuaItem_GetKindB(lua_State * L)
{
	int iItemNum = (int)luaL_checkinteger(L, 1);
	lua_pushinteger(L, IsItem(iItemNum) ? ItemAttribute[iItemNum].ItemKindB : 0);
	return 1;
}

static int LuaItem_GetAttr(lua_State * L)
{
	int iItemNum = (int)luaL_checkinteger(L, 1);
	LuaApi_PushPointer(L, LUA_API_ITEMATTR_TYPE, IsItem(iItemNum) ? &ItemAttribute[iItemNum] : NULL);
	return 1;
}

static int LuaItem_GetSetOption(lua_State * L)
{
	lua_pushinteger(L, gSetItemOption.GenSetOption((int)luaL_checkinteger(L, 1)));
	return 1;
}

static int LuaItem_IsSocket(lua_State * L)
{
	lua_pushboolean(L, g_SocketOptionSystem.IsEnableSocketItem((int)luaL_checkinteger(L, 1)));
	return 1;
}

// socket accessories (pendants / rings of the socket group, excellent options in the sockets)
static int LuaItem_IsExcSocketAccessory(lua_State * L)
{
	int iItemNum = (int)luaL_checkinteger(L, 1);
	bool bResult = IsItem(iItemNum) && g_SocketOptionSystem.IsEnableSocketItem(iItemNum) == true &&
		(ItemAttribute[iItemNum].ItemSlot == 9 || ItemAttribute[iItemNum].ItemSlot == 10 || ItemAttribute[iItemNum].ItemSlot == 11);
	lua_pushboolean(L, bResult);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C3830: Item.IsElemental (1405BC520 / 1405BC610 / 1405BC740)
static int LuaItem_IsElemental(lua_State * L)
{
	int iItemNum = (int)luaL_checkinteger(L, 1);
	lua_pushboolean(L, g_PentagramSystem.IsKindPentagram(iItemNum) == true || g_PentagramSystem.IsErrtel(iItemNum) == true ||
		g_PentagramSystem.IsMithril(iItemNum) == true);	// dump 1400C3839 / 1400C3842 / 1400C384E
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C3870: Item.IsPentagram (1405BC520)
static int LuaItem_IsPentagram(lua_State * L)
{
	lua_pushboolean(L, g_PentagramSystem.IsKindPentagram((int)luaL_checkinteger(L, 1)) == true);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C38B0: Item.IsMasterPentagram (1405BC590)
static int LuaItem_IsMasterPentagram(lua_State * L)
{
	lua_pushboolean(L, g_PentagramSystem.IsMasteryPentagram((int)luaL_checkinteger(L, 1)) == true);
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C3890: Item.IsPentagramJewel (1405BC610)
static int LuaItem_IsPentagramJewel(lua_State * L)
{
	lua_pushboolean(L, g_PentagramSystem.IsErrtel((int)luaL_checkinteger(L, 1)) == true);	// dump 1400C3896: the errtels (no mithril)
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C38D0: Item.IsMasterPentagramJewel
static int LuaItem_IsMasterPentagramJewel(lua_State * L)
{
	lua_pushboolean(L, g_PentagramSystem.IsMasteryErrtel((int)luaL_checkinteger(L, 1)) == true);
	return 1;
}

static int LuaItem_GetRandomLevel(lua_State * L)
{
	int iMin = (int)luaL_checkinteger(L, 1);
	int iMax = (int)luaL_checkinteger(L, 2);

	if (iMax < iMin)
	{
		std::swap(iMin, iMax);
	}

	lua_pushinteger(L, iMin + (int)(GetLargeRand() % (DWORD)(iMax - iMin + 1)));
	return 1;
}

static int LuaItem_Create(lua_State * L)
{
	int aIndex = (int)luaL_checkinteger(L, 1);
	LUA_CREATE_ITEM_INFO * lpInfo = (LUA_CREATE_ITEM_INFO *)luaL_checkudata(L, 2, LUA_API_CREATEITEM_TYPE);

	if (ObjectMaxRange(aIndex) == false || IsItem(lpInfo->ItemId) == FALSE)
	{
		return 0;
	}

	// the whole _stITEMSERIAL_CREATE goes to the DataServer (dump 1403B7980); TargetInvenPos has no reader in the native code.
	// The scripts read the port map slot of the player: a drop on its own instance map goes with the S22 instance number
	WORD wMapNumber = (lpInfo->MapNumber == gObj[aIndex].MapNumber) ? GetItemCreateMapNumber(lpInfo->MapNumber) : (WORD)lpInfo->MapNumber;

	if (lpInfo->PetCreate == true)
	{
		PetItemSerialCreateSend(aIndex, wMapNumber, lpInfo->X, lpInfo->Y, lpInfo->ItemId, lpInfo->ItemLevel, lpInfo->Durability,
			lpInfo->Option1, lpInfo->Option2, lpInfo->Option3, lpInfo->LootIndex, lpInfo->NewOption, lpInfo->SetOption);
	}
	else
	{
		ItemCreateEx(aIndex, wMapNumber, lpInfo->X, lpInfo->Y, lpInfo->ItemId, lpInfo->ItemLevel, lpInfo->Durability,
			lpInfo->Option1, lpInfo->Option2, lpInfo->Option3, lpInfo->LootIndex, lpInfo->NewOption, lpInfo->SetOption,
			(time_t)lpInfo->Duration, lpInfo->Socket, lpInfo->MainAttribute, lpInfo->OptSlot, -1, lpInfo->ItemOptionEx,
			lpInfo->HarmonyType, lpInfo->HarmonyValue);
	}

	return 0;
}

// Item.MakeRandomSet(iPlayerIndex, bGremoryCase, bDropMasterySet) (Plugins\LuaAPI\Defines\GlobalFunctions.lua)
static int LuaItem_MakeRandomSet(lua_State * L)
{
	int aIndex = (int)luaL_checkinteger(L, 1);
	bool bGremoryCase = LuaApi_ToInt(L, 2) != 0;
	bool bDropMasterySet = LuaApi_ToInt(L, 3) != 0;	// the set may be a mastery set (as the bag MasterySetItemInclude)

	if (ObjectMaxRange(aIndex) == false)
	{
		return 0;
	}

	if (bGremoryCase == true)
	{
		_stGremoryCaseItem stItem;
		MakeRandomSetItem(aIndex, stItem, bDropMasterySet);
	}
	else
	{
		MakeRandomSetItem(aIndex, bDropMasterySet);
	}

	return 0;
}

static int LuaItem_GetOverlapLimit(lua_State * L)
{
	int iItemNum = (int)luaL_checkinteger(L, 1);
	lua_pushinteger(L, IsItem(iItemNum) ? ItemAttribute[iItemNum].ItemOverlap : 0);
	return 1;
}

static const luaL_Reg LuaItemFuncs[] =
{
	{ "IsValid",				LuaItem_IsValid },
	{ "GetKindA",				LuaItem_GetKindA },
	{ "GetKindB",				LuaItem_GetKindB },
	{ "GetAttr",				LuaItem_GetAttr },
	{ "GetRandomLevel",			LuaItem_GetRandomLevel },
	{ "MakeRandomSet",			LuaItem_MakeRandomSet },
	{ "GetSetOption",			LuaItem_GetSetOption },
	{ "IsSocket",				LuaItem_IsSocket },
	{ "IsExcSocketAccessory",	LuaItem_IsExcSocketAccessory },
	{ "IsElemental",			LuaItem_IsElemental },
	{ "IsPentagram",			LuaItem_IsPentagram },
	{ "IsMasterPentagram",		LuaItem_IsMasterPentagram },
	{ "IsPentagramJewel",		LuaItem_IsPentagramJewel },
	{ "IsMasterPentagramJewel",	LuaItem_IsMasterPentagramJewel },
	{ "Create",					LuaItem_Create },
	{ "GetOverlapLimit",		LuaItem_GetOverlapLimit },
	{ NULL,						NULL },
};

// ---------------------------------------------------------------- Monster / NPC

static int LuaMonster_GetAttr(lua_State * L)
{
	LuaApi_PushPointer(L, LUA_API_MONATTR_TYPE, gMAttr.GetAttr((int)luaL_checkinteger(L, 1)));
	return 1;
}

// Monster.IsGroupRegenLiveBossState(group): the boss of a MonsterGroupRegen group is alive (dump name table, bound to
// CMonsterRegenSystem::IsLiveBossState 140548E50)
static int LuaMonster_IsGroupRegenLiveBossState(lua_State * L)
{
	lua_pushboolean(L, g_MonsterRegenSystem.IsLiveBossState((int)luaL_checkinteger(L, 1)) == true);
	return 1;
}

static const luaL_Reg LuaMonsterFuncs[] =
{
	{ "GetAttr",	LuaMonster_GetAttr },
	{ "IsGroupRegenLiveBossState",	LuaMonster_IsGroupRegenLiveBossState },
	{ NULL,			NULL },
};

static int LuaNPC_SendTalkResult(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex == -1)
	{
		return 0;
	}

	PMSG_TALKRESULT pResult;

	memset(&pResult, 0, sizeof(pResult));
	pResult.h.c = 0xC3;
	pResult.h.headcode = S2C_NPC_TALK;
	pResult.h.size = sizeof(pResult);
	pResult.result = (BYTE)LuaApi_ToInt(L, 2);

	IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
	return 0;
}

static int LuaNPC_SendDialog(lua_State * L)	// the NPC dialog answer of Npc_Dialog (F9:01)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex == -1)
	{
		return 0;
	}

	PMSG_ANS_DIG_NPC_CLICK pResult;

	memset(&pResult, 0, sizeof(pResult));
	pResult.h.c = 0xC3;
	pResult.h.headcode = 0xF9;
	pResult.h.subcode = 1;
	pResult.h.size = sizeof(pResult);
	pResult.wNPCIndex = (WORD)LuaApi_ToInt(L, 2);

	IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
	return 0;
}

static const luaL_Reg LuaNPCFuncs[] =
{
	{ "SendTalkResult",	LuaNPC_SendTalkResult },
	{ "SendDialog",		LuaNPC_SendDialog },
	{ NULL,				NULL },
};

// ---------------------------------------------------------------- Buff / Skill

static int LuaBuff_Add(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex == -1)
	{
		return 0;
	}

	int iBuffIndex = LuaApi_ToInt(L, 2);
	int iDuration = LuaApi_ToInt(L, 7);
	// BuffSendValue (8) and nAttackerIndex (9): the port gObjAddBuffEffect has no such arguments
	gObjAddBuffEffect(&gObj[aIndex], iBuffIndex, (BYTE)LuaApi_ToInt(L, 3), LuaApi_ToInt(L, 4), (BYTE)LuaApi_ToInt(L, 5), LuaApi_ToInt(L, 6), iDuration);
	return 0;
}

static int LuaBuff_AddCashShop(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjAddBuffEffectForInGameShop(&gObj[aIndex], (WORD)LuaApi_ToInt(L, 2), LuaApi_ToInt(L, 3));
	}

	return 0;
}

static int LuaBuff_AddItem(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjAddBuffEffect(&gObj[aIndex], LuaApi_ToInt(L, 2));
	}

	return 0;
}

static int LuaBuff_Remove(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjRemoveBuffEffect(&gObj[aIndex], LuaApi_ToInt(L, 2));
	}

	return 0;
}

static int LuaBuff_CheckUsed(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);
	int iBuffIndex = (int)luaL_checkinteger(L, 2);

	lua_pushboolean(L, aIndex != -1 && gObjCheckUsedBuffEffect(&gObj[aIndex], iBuffIndex) == true);
	return 1;
}

static const luaL_Reg LuaBuffFuncs[] =
{
	{ "Add",			LuaBuff_Add },
	{ "AddCashShop",	LuaBuff_AddCashShop },
	{ "AddItem",		LuaBuff_AddItem },
	{ "Remove",			LuaBuff_Remove },
	{ "CheckUsed",		LuaBuff_CheckUsed },
	{ NULL,				NULL },
};

// Skill.UseDuration(oPlayer, oTarget, X, Y, Dir, iMagicNumber) / Skill.UseNormal(oPlayer, oTarget, iMagicNumber)
// S22 IGC.GameServer_R_dump.exe sub_1400C4460: Skill.UseDuration, the client 1B packet given to CGDurationMagicRecv (1400C44E8) for
// oPlayer: X / Y 0 take the position of oTarget, Dir 0 the direction of oPlayer, the target is the TargetNumber of oPlayer
// (obj+0xA10); the bytes the dump leaves unset (header, Dis, TargetPos, MagicKey) are 0 here. A missing oTarget keeps X / Y (the
// dump reads the null object)
static int LuaSkill_UseDuration(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);
	int aTargetIndex = LuaApi_ObjectArg(L, 2);

	if (aIndex == -1)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iX = LuaApi_ToInt(L, 3);
	int iY = LuaApi_ToInt(L, 4);
	BYTE btDir = (BYTE)LuaApi_ToInt(L, 5);
	WORD wMagicNumber = (WORD)LuaApi_ToInt(L, 6);
	PMSG_DURATION_MAGIC_RECV pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.X = (iX == 0 && aTargetIndex != -1) ? gObj[aTargetIndex].X : iX;
	pMsg.Y = (iY == 0 && aTargetIndex != -1) ? gObj[aTargetIndex].Y : iY;
	pMsg.Dir = (btDir == 0) ? lpObj->Dir : btDir;
	pMsg.MagicNumberH = SET_NUMBERH(wMagicNumber);
	pMsg.MagicNumberL = SET_NUMBERL(wMagicNumber);
	pMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
	pMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);

	GSProtocol.CGDurationMagicRecv((LPBYTE)&pMsg, aIndex);
	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C4500: Skill.UseNormal, the client magic attack packet given to CGMagicAttack (1400C4534) for
// oPlayer with its TargetNumber (obj+0xA10) as the target and Dis 0; oTarget is not read
static int LuaSkill_UseNormal(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex == -1)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];
	WORD wMagicNumber = (WORD)LuaApi_ToInt(L, 3);
	PMSG_MAGICATTACK pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.NumberH = SET_NUMBERH(lpObj->TargetNumber);
	pMsg.NumberL = SET_NUMBERL(lpObj->TargetNumber);
	pMsg.MagicNumberH = SET_NUMBERH(wMagicNumber);
	pMsg.MagicNumberL = SET_NUMBERL(wMagicNumber);
	pMsg.Dis = 0;

	GSProtocol.CGMagicAttack((LPBYTE)&pMsg, aIndex);
	return 0;
}

static const luaL_Reg LuaSkillFuncs[] =
{
	{ "UseDuration",	LuaSkill_UseDuration },
	{ "UseNormal",		LuaSkill_UseNormal },
	{ NULL,				NULL },
};

// ---------------------------------------------------------------- Viewport / Move / Party

static int LuaViewport_Create(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjViewportListProtocolCreate(&gObj[aIndex]);
	}

	return 0;
}

static int LuaViewport_Destroy(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjViewportListProtocolDestroy(&gObj[aIndex]);
	}

	return 0;
}

static const luaL_Reg LuaViewportFuncs[] =
{
	{ "Create",		LuaViewport_Create },
	{ "Destroy",	LuaViewport_Destroy },
	{ NULL,			NULL },
};

static int LuaMove_Gate(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);
	lua_pushboolean(L, aIndex != -1 && gObjMoveGate(aIndex, LuaApi_ToInt(L, 2)) != FALSE);
	return 1;
}

static int LuaMove_ToMap(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjTeleport(aIndex, LuaApi_ToInt(L, 2), LuaApi_ToInt(L, 3), LuaApi_ToInt(L, 4));
	}

	return 0;
}

static int LuaMove_Warp(lua_State * L)	// same map
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1)
	{
		gObjTeleport(aIndex, gObj[aIndex].MapNumber, LuaApi_ToInt(L, 2), LuaApi_ToInt(L, 3));
	}

	return 0;
}

static const luaL_Reg LuaMoveFuncs[] =
{
	{ "Gate",	LuaMove_Gate },
	{ "ToMap",	LuaMove_ToMap },
	{ "Warp",	LuaMove_Warp },
	{ NULL,		NULL },
};

static int LuaParty_GetCount(lua_State * L)
{
	int iParty = LuaApi_ToInt(L, 1);
	lua_pushinteger(L, (iParty >= 0 && iParty < g_ConfigRead.server.GetObjectMaxUser()) ? gParty.GetCount(iParty) : 0);
	return 1;
}

static int LuaParty_GetMember(lua_State * L)	// 1 = leader, 2..5 = members
{
	int iParty = LuaApi_ToInt(L, 1);
	int iSlot = LuaApi_ToInt(L, 2) - 1;

	if (iParty < 0 || iParty >= g_ConfigRead.server.GetObjectMaxUser() || iSlot < 0 || iSlot >= MAX_USER_IN_PARTY)
	{
		lua_pushinteger(L, -1);
		return 1;
	}

	lua_pushinteger(L, gParty.m_PartyS[iParty].Number[iSlot]);
	return 1;
}

static const luaL_Reg LuaPartyFuncs[] =
{
	{ "GetCount",	LuaParty_GetCount },
	{ "GetMember",	LuaParty_GetMember },
	{ NULL,			NULL },
};

// ---------------------------------------------------------------- Message / Log / Lang / Utility / Formula

// Message.Send(iPlayerIndex, aTargetIndex (-1 all), btType 0 gold center / 1 blue left / 2 green guild / 3 red left, szMessage)
// S22 IGC.GameServer_R_dump.exe sub_1400C4660: Message.Send, a 0D notice of btType (1400C46A2) to every playing user when the target
// is -1 (1400C46B1), else to the target (1400C46BF); the first argument is not read
static int LuaMessage_Send(lua_State * L)
{
	int iTarget = LuaApi_ToInt(L, 2);
	BYTE btType = (BYTE)LuaApi_ToInt(L, 3);
	const char * szMessage = luaL_checkstring(L, 4);
	PMSG_NOTICE pNotice;

	TNotice::MakeNoticeMsg(&pNotice, btType, (char *)szMessage);

	if (iTarget == -1)
	{
		TNotice::SendNoticeToAllUser(&pNotice);
	}
	else if (ObjectMaxRange(iTarget) == true)
	{
		TNotice::SendNoticeToUser(iTarget, &pNotice);
	}

	return 0;
}

static const luaL_Reg LuaMessageFuncs[] =
{
	{ "Send",	LuaMessage_Send },
	{ NULL,		NULL },
};

// S22 IGC.GameServer_R_dump.exe sub_1400C4B80: Log.Add
static int LuaLog_Add(lua_State * L)
{
	g_Log.Add("[Lua] %s", luaL_optstring(L, 1, ""));
	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C4BE0: Log.AddC
static int LuaLog_AddC(lua_State * L)
{
	if (lua_gettop(L) >= 2)
	{
		g_Log.AddC((TColor::T)lua_tointeger(L, 1), "[Lua] %s", luaL_optstring(L, 2, ""));
	}
	else
	{
		g_Log.AddC(TColor::Red, "[Lua] %s", luaL_optstring(L, 1, ""));
	}

	return 0;
}

static const luaL_Reg LuaLogFuncs[] =
{
	{ "Add",			LuaLog_Add },
	{ "AddC",			LuaLog_AddC },
	{ NULL,				NULL },
};

// Lang.GetText(iLangID, iTextType (eLANGUAGE_TEXT_TYPE), iTextID): the port has the common and map text types
// S22 IGC.GameServer_R_dump.exe sub_1400C33D0: Lang.GetText
static int LuaLang_GetText(lua_State * L)
{
	int iLang = LuaApi_ToInt(L, 1);
	int iType = LuaApi_ToInt(L, 2);
	int iText = LuaApi_ToInt(L, 3);
	const char * szText = iType == 1 ? Lang.GetMap(iLang, iText) : Lang.GetText(iLang, iText);

	lua_pushstring(L, szText != NULL ? szText : "");
	return 1;
}

static const luaL_Reg LuaLangFuncs[] =
{
	{ "GetText",	LuaLang_GetText },
	{ NULL,			NULL },
};

static int LuaUtility_GetRandomRangedInt(lua_State * L)
{
	int iMin = (int)luaL_checkinteger(L, 1);
	int iMax = (int)luaL_checkinteger(L, 2);

	if (iMax < iMin)
	{
		std::swap(iMin, iMax);
	}

	lua_pushinteger(L, iMin + (int)(GetLargeRand() % (DWORD)(iMax - iMin + 1)));
	return 1;
}

static int LuaUtility_GetLargeRand(lua_State * L)
{
	lua_pushinteger(L, GetLargeRand());
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C4AD0: Utility.FireCracker, one GCServerCmd type 0 (41:53) at the position of the object
// (1400C4AF4..1400C4B1C) to its viewport (MsgSendV2 1400C4B27) and to itself (1400C4B39); any object in range
static int LuaUtility_FireCracker(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex == -1)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_SERVERCMD pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_CHARACTER, S2C_CHARACTER_SERVER_CMD, sizeof(pMsg));
	pMsg.CmdType = 0;
	pMsg.X = (BYTE)lpObj->X;
	pMsg.Y = (BYTE)lpObj->Y;

	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	return 0;
}

// Utility.SendEventTimer(playerIndex, ms, countUp, displayType, deleteTimer): A5:01 (dump 14061CC40)
// S22 IGC.GameServer_R_dump.exe sub_1400C4B50: Utility.SendEventTimer (GCEventTimerSend 14061CC40)
static int LuaUtility_SendEventTimer(lua_State * L)
{
	int aIndex = LuaApi_ObjectArg(L, 1);

	if (aIndex != -1 && gObj[aIndex].Type == OBJ_USER)
	{
		GSProtocol.GCEventTimerSend(aIndex, LuaApi_ToInt(L, 2), (BYTE)LuaApi_ToInt(L, 3), (BYTE)LuaApi_ToInt(L, 4), (BYTE)LuaApi_ToInt(L, 5));
	}

	return 0;
}

static const luaL_Reg LuaUtilityFuncs[] =
{
	{ "GetRandomRangedInt",	LuaUtility_GetRandomRangedInt },
	{ "GetLargeRand",		LuaUtility_GetLargeRand },
	{ "FireCracker",		LuaUtility_FireCracker },
	{ "SendEventTimer",		LuaUtility_SendEventTimer },
	{ NULL,					NULL },
};

// Formula.GetValue(FORMULA_TYPE_*, ID, arguments...) : FormulaData.xml, nil when the formula is missing
// S22 IGC.GameServer_R_dump.exe sub_1400C4CC0 / sub_1403FCCB0: Formula.GetValue (binding / FormulaData)
static int LuaFormula_GetValue(lua_State * L)
{
	int iType = (int)luaL_checkinteger(L, 1);
	int iID = (int)luaL_checkinteger(L, 2);
	double dArgs[FORMULA_MAX_ARGS];
	int iArgCount = min(lua_gettop(L) - 2, FORMULA_MAX_ARGS);

	for (int i = 0; i < iArgCount; i++)
	{
		dArgs[i] = lua_tonumber(L, 3 + i);
	}

	double dResult = 0.0;

	if (g_FormulaData.GetValue(iType, iID, dArgs, max(iArgCount, 0), dResult) == false)
	{
		lua_pushnil(L);
		return 1;
	}

	lua_pushnumber(L, dResult);
	return 1;
}

static const luaL_Reg LuaFormulaFuncs[] =
{
	{ "GetValue",		LuaFormula_GetValue },
	{ NULL,				NULL },
};

// ---------------------------------------------------------------- CashShop / ActionTick

// CashShop.ItemBuy(iPlayerIndex, ItemInfoGUID, ItemInfoID, iPrice, btCoinType, szDescription): DataServer buy request
// S22 IGC.GameServer_R_dump.exe sub_1400C4C50: CashShop.ItemBuy
static int LuaCashShop_ItemBuy(lua_State * L)
{
	LPOBJ lpObj = LuaApi_UserArg(L, 1);

	if (lpObj == NULL)
	{
		return 0;
	}

	int iGUID = LuaApi_ToInt(L, 2);
	int iID = LuaApi_ToInt(L, 3);
	int iPrice = LuaApi_ToInt(L, 4);
	BYTE btCoinType = (BYTE)LuaApi_ToInt(L, 5);

	g_Log.Add("[ItemShop][Lua] (%s)(%s) Purchase Request: (GUID:%d) (ID:%d) (Price:%d) (CoinType:%d) %s",
		lpObj->AccountID, lpObj->Name, iGUID, iID, iPrice, btCoinType, luaL_optstring(L, 6, ""));
	g_CashShop.AddPendingPurchase(lpObj, false, iGUID, iID, 0, 0);
	GDReqInGameShopItemBuy(lpObj->m_Index, 673, iGUID, iID, iPrice, btCoinType);
	return 0;
}

static const luaL_Reg LuaCashShopFuncs[] =
{
	{ "ItemBuy",	LuaCashShop_ItemBuy },
	{ NULL,			NULL },
};

static int LuaActionTick_Get(lua_State * L)
{
	LUA_ACTION_TICK * lpTick = LuaApi_GetActionTick(LuaApi_ToInt(L, 1), LuaApi_ToInt(L, 2));
	lua_pushnumber(L, lpTick != NULL ? (lua_Number)lpTick->dwTick : 0);
	return 1;
}

static int LuaActionTick_Set(lua_State * L)
{
	LUA_ACTION_TICK * lpTick = LuaApi_GetActionTick(LuaApi_ToInt(L, 1), LuaApi_ToInt(L, 2));

	if (lpTick == NULL)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	lpTick->dwTick = (DWORD64)LuaApi_ToInt64(L, 3);

	if (lua_isstring(L, 4))
	{
		strncpy(lpTick->szName, lua_tostring(L, 4), sizeof(lpTick->szName) - 1);
		lpTick->szName[sizeof(lpTick->szName) - 1] = 0;
	}

	lua_pushboolean(L, true);
	return 1;
}

static int LuaActionTick_GetName(lua_State * L)
{
	LUA_ACTION_TICK * lpTick = LuaApi_GetActionTick(LuaApi_ToInt(L, 1), LuaApi_ToInt(L, 2));
	lua_pushstring(L, lpTick != NULL ? lpTick->szName : "");
	return 1;
}

static int LuaActionTick_Clear(lua_State * L)
{
	LUA_ACTION_TICK * lpTick = LuaApi_GetActionTick(LuaApi_ToInt(L, 1), LuaApi_ToInt(L, 2));

	if (lpTick == NULL)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	memset(lpTick, 0, sizeof(LUA_ACTION_TICK));
	lua_pushboolean(L, true);
	return 1;
}

static const luaL_Reg LuaActionTickFuncs[] =
{
	{ "Get",		LuaActionTick_Get },
	{ "Set",		LuaActionTick_Set },
	{ "GetName",	LuaActionTick_GetName },
	{ "Clear",		LuaActionTick_Clear },
	{ NULL,			NULL },
};

// ---------------------------------------------------------------- registration

static void LuaApi_RegisterTable(lua_State * L, const char * szName, const luaL_Reg * lpFuncs)
{
	lua_getglobal(L, szName);

	if (lua_istable(L, -1) == 0)
	{
		lua_pop(L, 1);
		lua_newtable(L);
	}

	luaL_setfuncs(L, lpFuncs, 0);
	lua_setglobal(L, szName);
}

static void LuaApi_RegisterObjectTypes(lua_State * L)
{
	LuaApi_RegisterPropertyType(L, LUA_API_OBJECT_TYPE, LuaObjectProps, LuaObjectMethods, LuaApi_ResolveObject);
	LuaApi_RegisterPropertyType(L, LUA_API_USERDATA_TYPE, LuaUserDataProps, NULL, LuaApi_ResolveUserData);

	luaL_getmetatable(L, LUA_API_OBJECT_TYPE);
	lua_pushcfunction(L, LuaApi_ObjectEq);
	lua_setfield(L, -2, "__eq");
	lua_pop(L, 1);

	LuaApi_RegisterPropertyType(L, LUA_API_ITEM_TYPE, LuaItemProps, LuaItemMethods, LuaApi_ResolvePointer);
	#if(GAMESERVER_UPDATE>=2201)
	luaL_getmetatable(L, LUA_API_ITEM_TYPE);
	lua_pushcfunction(L, LuaItem_Collect);
	lua_setfield(L, -2, "__gc");
	lua_pop(L, 1);
	#endif
	LuaApi_RegisterPropertyType(L, LUA_API_ITEMATTR_TYPE, LuaItemAttrProps, LuaItemAttrMethods, LuaApi_ResolvePointer);
	LuaApi_RegisterPropertyType(L, LUA_API_MONATTR_TYPE, LuaMonsterAttrProps, LuaMonsterAttrMethods, LuaApi_ResolvePointer);
	LuaApi_RegisterPropertyType(L, LUA_API_WARPDATA_TYPE, LuaWarpDataProps, LuaWarpDataMethods, LuaApi_ResolvePointer);
	LuaApi_RegisterPropertyType(L, LUA_API_CREATEITEM_TYPE, LuaCreateItemProps, LuaCreateItemMethods, NULL);
	LuaApi_RegisterPropertyType(L, LUA_API_CSITEMINFO_TYPE, LuaCashShopItemInfoProps, LuaCashShopItemInfoMethods, NULL);
	LuaApi_RegisterPropertyType(L, LUA_API_CSITEMLIST_TYPE, LuaCashShopItemListProps, LuaCashShopItemListMethods, NULL);

	LuaApi_RegisterTable(L, LUA_API_CREATEITEM_TYPE, LuaCreateItemFuncs);
}

void LuaApi_RegisterCommon(lua_State * L)
{
	LuaApi_RegisterTable(L, "Server", LuaServerFuncs);
	LuaApi_RegisterTable(L, "Object", LuaObjectFuncs);
	LuaApi_RegisterTable(L, "Player", LuaPlayerFuncs);
	LuaApi_RegisterTable(L, "Coin", LuaCoinFuncs);
	LuaApi_RegisterTable(L, "Combat", LuaCombatFuncs);
	LuaApi_RegisterTable(L, "Stats", LuaStatsFuncs);
	LuaApi_RegisterTable(L, "Inventory", LuaInventoryFuncs);
	LuaApi_RegisterTable(L, "Item", LuaItemFuncs);
	LuaApi_RegisterTable(L, "Monster", LuaMonsterFuncs);
	LuaApi_RegisterTable(L, "NPC", LuaNPCFuncs);
	LuaApi_RegisterTable(L, "Buff", LuaBuffFuncs);
	LuaApi_RegisterTable(L, "Skill", LuaSkillFuncs);
	LuaApi_RegisterTable(L, "Viewport", LuaViewportFuncs);
	LuaApi_RegisterTable(L, "Move", LuaMoveFuncs);
	LuaApi_RegisterTable(L, "Party", LuaPartyFuncs);
	LuaApi_RegisterTable(L, "Message", LuaMessageFuncs);
	LuaApi_RegisterTable(L, "Log", LuaLogFuncs);
	LuaApi_RegisterTable(L, "Lang", LuaLangFuncs);
	LuaApi_RegisterTable(L, "Utility", LuaUtilityFuncs);
	LuaApi_RegisterTable(L, "Formula", LuaFormulaFuncs);
	LuaApi_RegisterTable(L, "CashShop", LuaCashShopFuncs);
	LuaApi_RegisterTable(L, "ActionTick", LuaActionTickFuncs);
	LuaApi_RegisterObjectTypes(L);
	LuaBag_RegisterApi(L);	// BagItem / BagItemResult / ItemBag
}
