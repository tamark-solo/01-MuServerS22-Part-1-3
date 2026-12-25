#include "stdafx.h"
#include "LuaGameScript.h"
#include "MainGame.h"
#include "MainModel.h"
#include "CustomMonster.h"

// S22 IGC_dump.dll sub_10D4E8D0: write the borrowed BMD's three body-light
// floats, with Lua conversion and no invented clamping or ownership.
int CLuaGameScript::MonsterSetBodyLight(lua_State* lpLua)
{
	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);

	if (lpMonster != NULL && lpMonster->lpModel != NULL)
	{
		*(float*)(lpMonster->lpModel + 0x54) = static_cast<float>(lua_tonumber(lpLua, 2));
		*(float*)(lpMonster->lpModel + 0x58) = static_cast<float>(lua_tonumber(lpLua, 3));
		*(float*)(lpMonster->lpModel + 0x5C) = static_cast<float>(lua_tonumber(lpLua, 4));
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4E5D0: finish billboard batching before entering
// the existing BMD renderer, with optional alpha1.
int CLuaGameScript::MonsterBeginRender(lua_State* lpLua)
{
	CLuaGameScript* lpOwner = CLuaGameScript::GetOwner(lpLua);

	lpOwner->FinishBillboards();

	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);

	if (lpMonster != NULL && lpMonster->lpModel != NULL)
	{
		float fAlpha = CLuaGameScript::OptionalNumber(lpLua, 2, 1.0f);

		lpOwner->m_RenderModels.push_back(lpMonster->lpModel);
		((void(__thiscall*)(BYTE*, float))MAIN_BEGIN_MODEL_RENDER)(lpMonster->lpModel, fAlpha);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4E640: close the borrowed main BMD draw.
int CLuaGameScript::MonsterEndRender(lua_State* lpLua)
{
	CLuaGameScript* lpOwner = CLuaGameScript::GetOwner(lpLua);

	lpOwner->FinishBillboards();

	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);

	if (lpMonster != NULL && lpMonster->lpModel != NULL)
	{
		if (lpOwner->m_RenderModels.empty())
		{
			return luaL_error(lpLua, "Monster.EndRender without matching BeginRender");
		}

		lpOwner->m_RenderModels.pop_back();
		((void(__thiscall*)(BYTE*))MAIN_END_MODEL_RENDER)(lpMonster->lpModel);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4E7B0: signed mesh bound against BMD.NumMeshs,
// then the original eight RenderMesh arguments and their Lua default order.
int CLuaGameScript::MonsterRenderMesh(lua_State* lpLua)
{
	CLuaGameScript::GetOwner(lpLua)->FinishBillboards();

	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);

	if (lpMonster == NULL || lpMonster->lpModel == NULL)
	{
		return 0;
	}

	int iMesh = static_cast<int>(luaL_checkinteger(lpLua, 2));

	if (iMesh < 0 || iMesh >= *(short*)(lpMonster->lpModel + 0x24))
	{
		return 0;
	}

	int iTexture = CLuaGameScript::OptionalInteger(lpLua, 9, -1);
	float fV = CLuaGameScript::OptionalNumber(lpLua, 8, 0.0f);
	float fU = CLuaGameScript::OptionalNumber(lpLua, 7, 0.0f);
	float fBlendLight = CLuaGameScript::OptionalNumber(lpLua, 6, 1.0f);
	int iBlendMesh = CLuaGameScript::OptionalInteger(lpLua, 5, -1);
	float fAlpha = CLuaGameScript::OptionalNumber(lpLua, 4, 1.0f);
	int iRenderFlags = static_cast<int>(luaL_checkinteger(lpLua, 3));

	((void(__thiscall*)(BYTE*, int, int, float, int, float, float, float, int))MAIN_RENDER_MODEL_MESH)(lpMonster->lpModel, iMesh, iRenderFlags, fAlpha, iBlendMesh, fBlendLight, fU, fV, iTexture);
	return 0;
}

// S22 IGC_dump.dll sub_10D4EE50: main mesh texture-index table, not bitmap
// allocation or the model's mesh pointer. Missing model/table returns no value.
int CLuaGameScript::MonsterTextureIndex(lua_State* lpLua)
{
	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);

	if (lpMonster == NULL || lpMonster->lpModel == NULL || *(int**)(lpMonster->lpModel + 0x38) == NULL)
	{
		return 0;
	}

	int iMesh = static_cast<int>(luaL_checkinteger(lpLua, 2));

	if (iMesh < 0 || iMesh >= *(short*)(lpMonster->lpModel + 0x24))
	{
		return 0;
	}

	lua_pushinteger(lpLua, (*(int**)(lpMonster->lpModel + 0x38))[iMesh]);
	return 1;
}

// S22 IGC_dump.dll sub_10D4E950: hand0/1, optional category/index pair.
// The existing main weapon field stores category*512+index+2797 or WORD(-1).
int CLuaGameScript::MonsterSetWeapon(lua_State* lpLua)
{
	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);
	int iHand = static_cast<int>(luaL_checkinteger(lpLua, 2));

	if (lpMonster == NULL || lpMonster->lpCharacter == NULL || static_cast<unsigned int>(iHand) > 1)
	{
		return 0;
	}

	WORD wWeapon = static_cast<WORD>(-1);

	if (lua_type(lpLua, 3) > LUA_TNIL)
	{
		int iCategory = static_cast<int>(luaL_checkinteger(lpLua, 3));
		int iIndex = static_cast<int>(luaL_checkinteger(lpLua, 4));

		if (iCategory < 0 || iCategory >= 21 || iIndex < 0 || iIndex >= 512)
		{
			return 0;
		}

		wWeapon = static_cast<WORD>(iCategory * 512 + iIndex + MODEL_SWORD);
	}

	*(WORD*)(lpMonster->lpCharacter + 0x19B4 + iHand * 0x3FC) = wWeapon;
	return 0;
}

// S22 IGC_dump.dll sub_10D4EDB0: signed target slot from the real CHARACTER,
// resolved through its existing main owner. Return the target's world XYZ.
int CLuaGameScript::MonsterTargetPosition(lua_State* lpLua)
{
	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);

	if (lpMonster == NULL || lpMonster->lpCharacter == NULL)
	{
		return 0;
	}

	int iTarget = *(short*)(lpMonster->lpCharacter + 0x48);

	if (iTarget < 0)
	{
		return 0;
	}

	void* lpMachine = ((void*(__cdecl*)())MAIN_GET_CHARACTER_MACHINE)();
	BYTE* lpTarget = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_CHARACTER)(lpMachine, iTarget);

	if (lpTarget == NULL)
	{
		return 0;
	}

	lua_pushnumber(lpLua, *(float*)(lpTarget + 0x33B4));
	lua_pushnumber(lpLua, *(float*)(lpTarget + 0x33B8));
	lua_pushnumber(lpLua, *(float*)(lpTarget + 0x33BC));
	return 3;
}

// S22 IGC_dump.dll sub_10D4ECB0: bind effect Owner and OwnerKey to the
// actual character, preserving subtype, optional position/scale and main ABI.
int CLuaGameScript::MonsterSpawnSkillEffect(lua_State* lpLua)
{
	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);

	if (lpMonster == NULL || lpMonster->lpCharacter == NULL)
	{
		return 0;
	}

	BYTE* lpObject = lpMonster->lpCharacter + 0x325C;
	float Position[3]{};

	CLuaGameScript::ReadObjectPosition(lpLua, lpObject, 5, Position);

	float fScale = CLuaGameScript::OptionalNumber(lpLua, 4, 1.0f);
	WORD wOwner = *(WORD*)(lpMonster->lpCharacter + 0x46);
	int iSubType = CLuaGameScript::OptionalInteger(lpLua, 3, 0);
	int iType = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float* lpAngle = reinterpret_cast<float*>(lpObject + 0x164);
	float* lpLight = reinterpret_cast<float*>(lpObject + 0xEC);

	((tMainCreateEffect)MAIN_CREATE_EFFECT)(iType, Position, lpAngle, lpLight, iSubType, lpObject, static_cast<short>(wOwner), 0, 0, 0, fScale, -1, NULL, 0);
	return 0;
}

// S22 IGC_dump.dll sub_10D4E9E0: read the original arrow position, color
// and angles, then consume the GS target sequence via sub_10D2A830. The
// native32-slot scratch OBJECT ring is used only for these primitive inputs;
// the main receives the real Owner, and copies the supplied components.
int CLuaGameScript::MonsterShootArrow(lua_State* lpLua)
{
	LUA_GAME_MONSTER_VIEW* lpMonster = CLuaGameScript::CheckMonster(lpLua, 1);

	if (lpMonster == NULL || lpMonster->lpCharacter == NULL)
	{
		return 0;
	}

	int iType = static_cast<int>(luaL_checkinteger(lpLua, 2));
	WORD wSkill = static_cast<WORD>(luaL_checkinteger(lpLua, 3));
	BYTE* lpObject = lpMonster->lpCharacter + 0x325C;
	WORD wOwner = *(WORD*)(lpMonster->lpCharacter + 0x46);
	float Position[3]{};
	float Light[3]{};
	float Angle[3]{};

	for (int i = 0; i < 3; i++)
	{
		Position[i] = static_cast<float>(luaL_checknumber(lpLua, 4 + i));
	}

	for (int i = 0; i < 3; i++)
	{
		Light[i] = CLuaGameScript::OptionalNumber(lpLua, 7 + i, *(float*)(lpObject + 0xEC + i * sizeof(float)));
	}

	Angle[0] = CLuaGameScript::OptionalNumber(lpLua, 10, 90.0f);

	int iRandomAngle = rand() % 21 - 10;

	Angle[1] = CLuaGameScript::OptionalNumber(lpLua, 11, static_cast<float>(iRandomAngle));
	Angle[2] = CLuaGameScript::OptionalNumber(lpLua, 12, 180.0f);

	WORD wTarget = gCustomMonster.GetSkillTarget(wOwner, wSkill);

	((tMainCreateEffect)MAIN_CREATE_EFFECT)(iType, Position, Angle, Light, 0, lpObject, static_cast<short>(wOwner), wSkill, wSkill, 0, 1.0f, static_cast<short>(wTarget), NULL, 0);
	return 0;
}
