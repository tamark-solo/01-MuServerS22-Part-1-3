//////////////////////////////////////////////////////////////////////
// FlagSystem.cpp
#include "stdafx.h"
#include "FlagSystem.h"
#include "ViewportExt.h"
#include "HookManager.h"
#include "ProtocolParse.h"
#include "CharacterSelect.h"
#include "Language.h"

CFlagSystem gFlagSystem;

typedef bool (__thiscall* tFlagItemCheck)(BYTE* lpItem, int iCheck);
typedef void (__cdecl* tFlagLoadModel)(int iModel, const char* lpszDir, const char* lpszFile, int iValue);
typedef void (__cdecl* tFlagLoadTexture)(int iModel, const char* lpszDir, int iValue1, int iValue2);
typedef BYTE* (__thiscall* tFlagEffectCreate)(BYTE* lpEffect, int iModel, int iType, int iValue1, int iValue2, int iValue3, int iValue4, int iValue5, int iValue6, int iValue7);
typedef void (__thiscall* tFlagEffectRender)(BYTE* lpEffect, BYTE* lpCharacter);
typedef void (__cdecl* tFlagCharacter)(BYTE* lpCharacter);
typedef BYTE* (__cdecl* tFlagGetObject)();
typedef BYTE* (__thiscall* tFlagGetScript)(BYTE* lpObject);
typedef bool (__thiscall* tFlagScriptCheck)(BYTE* lpScript);
typedef void (__thiscall* tFlagScriptCall)(BYTE* lpScript);
typedef void (__cdecl* tFlagUseItem)(int iData, int iValue);

static DWORD g_dwLuaCallNext = 0x008DCBF6;		// dump 10EDF8CC
static DWORD g_dwItemModelSame = 0x014C4133;	// dump 10EDF8D0
static DWORD g_dwItemModelNext = 0x014C416B;	// dump 10EDF8D4
static DWORD g_dwFlagReleaseNext = 0x0072E475;	// dump 10EDF8E0
static DWORD g_dwFlagUseDone = 0x008072FD;		// dump 10EDF8E8
static DWORD g_dwFlagUseNext = 0x00806188;		// dump 10EDF8EC
static DWORD g_dwFlagCheck1Yes = 0x00823DEB;	// dump 10EDF8F4
static DWORD g_dwFlagCheck1Next = 0x00823CAF;	// dump 10EDF8F8
static DWORD g_dwFlagCheck2Yes = 0x00823FFF;	// dump 10EDF8FC
static DWORD g_dwFlagCheck2Next = 0x00823FE7;	// dump 10EDF900
static DWORD g_dwHeroFlagDone = 0x01005331;		// dump 10EDF904
static DWORD g_dwHeroFlagNext = 0x010050C2;		// dump 10EDF908
static DWORD g_dwFlagCheck3No = 0x00FEB65B;		// dump 10EDF914
static DWORD g_dwFlagCheck3Yes = 0x00FEB669;	// dump 10EDF918
static DWORD g_dwFlagLoadCall = 0x01643542;		// call replaced at 0x16054DC

static DWORD g_dwOnLuaCall = (DWORD)&CFlagSystem::OnLuaCall;
static DWORD g_dwGetFlagModel = (DWORD)&CFlagSystem::GetFlagModel;
static DWORD g_dwReleaseFlagEffect = (DWORD)&CFlagSystem::ReleaseFlagEffect;
static DWORD g_dwLoadModels = (DWORD)&CFlagSystem::LoadModels;

// local part of 10D34320: the use of a flag item (check 0x16) toggles 0xFE / 0xFF when no window blocks it and the
// main accepts it; 1 = flag item (the main goes on at 0x804F13)
static int __cdecl UseFlagItem(BYTE* lpItem, int iData)
{
	typedef BYTE (__thiscall* tFlagItemCheckByte)(BYTE* lpItem, int iCheck);
	typedef BYTE (__thiscall* tFlagScriptCheckByte)(BYTE* lpScript);

	if (((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK)(lpItem, 0x16) != 1)
	{
		return 0;
	}

	if (*(BYTE*)0x0C2800D6 != 0 || *(BYTE*)0x0C2800F0 != 0 || *(BYTE*)0x0C2800F1 != 0)
	{
		return 1;
	}

	if (((tFlagScriptCheckByte)0x00A404E3)(lpItem) != 1)
	{
		return 1;
	}

	int iValue = (lpItem[0x38] == FLAG_DURABILITY_LOWERED) ? FLAG_DURABILITY_RAISED : FLAG_DURABILITY_LOWERED;

	if (((tFlagScriptCheckByte)0x00E1566C)(((tFlagGetObject)0x007019AD)()) == 1)
	{
		((tFlagUseItem)0x008096E7)(iData + 0x0C, iValue);
	}

	return 1;
}

// local part of 10D34030: durability of the flag item (check 0x16) and the flag of the hero in CViewportExt; 1 = flag
// item (the main goes on at 0xFEFA0A)
static int __cdecl SetHeroFlag(BYTE* lpItem, int iValue)
{
	typedef BYTE (__thiscall* tFlagItemCheckByte)(BYTE* lpItem, int iCheck);

	BYTE* lpHero = *(BYTE**)MAIN_HERO;
	WORD wIndex = *(WORD*)(lpHero + 0x46);

	if (((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK)(lpItem, 0x16) != 1)
	{
		return 0;
	}

	lpItem[0x38] = (BYTE)iValue;

	if (iValue == FLAG_DURABILITY_RAISED)
	{
		gViewportExt.SetFlag(wIndex, *(DWORD*)(lpItem + 0x10));
	}
	else
	{
		gViewportExt.SetFlag(wIndex, VIEWPORT_EXT_NO_FLAG);
		((tFlagCharacter)0x0072E465)(*(BYTE**)MAIN_HERO);
	}

	return 1;
}

static DWORD g_dwUseFlagItem = (DWORD)&UseFlagItem;
static DWORD g_dwSetHeroFlag = (DWORD)&SetHeroFlag;

// dump 10D342F0 (jmp at 0x8DA60C): name of the Lua callback [ebp + 0xC], then the SEH frame of the main is restored
static void __declspec(naked) LuaCallHook()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP + 0xC];
		PUSH EDX;
		CALL DWORD PTR DS:[g_dwOnLuaCall];
		MOV ECX, DWORD PTR SS:[EBP - 0xC];
		MOV DWORD PTR FS:[0], ECX;
		JMP DWORD PTR DS:[g_dwLuaCallNext];
	}
}

// dump 10D34420 (call at 0x16054DC): the replaced call (registers of the main kept), then the flag models
static void __declspec(naked) LoadModelsHook()
{
	__asm
	{
		MOV EAX, g_dwFlagLoadCall;
		CALL EAX;
		JMP DWORD PTR DS:[g_dwLoadModels];
	}
}

// dump 10D34550 (jmp at 0x149B580): model [ebp + 8]; 0x26F9 (dump 125F958C) keeps the main path, the flag items take their model
static void __declspec(naked) ItemModelHook()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP + 8];
		SUB EDX, FLAG_ITEM_MODEL;
		CMP DWORD PTR SS:[EBP + 8], 0x26F9;
		JNE CHECK;
		JMP DWORD PTR DS:[g_dwItemModelSame];
	CHECK:
		PUSH EDX;
		CALL DWORD PTR DS:[g_dwGetFlagModel];
		ADD ESP, 4;
		CMP EAX, -1;
		JE NEXT;
		MOV DWORD PTR SS:[EBP + 8], EAX;
	NEXT:
		JMP DWORD PTR DS:[g_dwItemModelNext];
	}
}

// dump 10D34280 (jmp at 0x72CCCD): character eax; the freed effect goes to [ebp - 4] like the dump, then the replaced
// cmp dword [character + 0x31E0], 0
static void __declspec(naked) FlagReleaseHook()
{
	__asm
	{
		MOVZX EAX, WORD PTR DS:[EAX + 0x46];
		PUSH EAX;
		CALL DWORD PTR DS:[g_dwReleaseFlagEffect];
		ADD ESP, 4;
		TEST EAX, EAX;
		JE NEXT;
		MOV DWORD PTR SS:[EBP - 4], EAX;
	NEXT:
		MOV EAX, DWORD PTR SS:[EBP + 8];
		CMP DWORD PTR DS:[EAX + 0x31E0], 0;
		JMP DWORD PTR DS:[g_dwFlagReleaseNext];
	}
}

// dump 10D34320 (jmp at 0x803D94): item [ebp - 0x1E38], data [ebp - 0x1E4C]; other items: the replaced
// cmp dword [item + 0x10], 0x1CA3
static void __declspec(naked) FlagUseHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP - 0x1E4C];
		PUSH DWORD PTR SS:[EBP - 0x1E38];
		CALL DWORD PTR DS:[g_dwUseFlagItem];
		ADD ESP, 8;
		TEST EAX, EAX;
		JE NEXT;
		JMP DWORD PTR DS:[g_dwFlagUseDone];
	NEXT:
		MOV EAX, DWORD PTR SS:[EBP - 0x1E38];
		CMP DWORD PTR DS:[EAX + 0x10], 0x1CA3;
		JMP DWORD PTR DS:[g_dwFlagUseNext];
	}
}

// dump 10D34180 (jmp at 0x8218B7): item [ebp + 8] with the check 0x16 or 0x15 -> al = 1 at 0x821A04, else the
// replaced push 0x37 / mov ecx, item
static void __declspec(naked) FlagCheck1Hook()
{
	__asm
	{
		PUSH 0x16;
		MOV EAX, MAIN_ITEM_HAS_CHECK;
		MOV ECX, DWORD PTR SS:[EBP + 8];
		CALL EAX;
		MOVZX ECX, AL;
		CMP ECX, 1;
		JNE CHECK15;
		MOV AL, 1;
		JMP DWORD PTR DS:[g_dwFlagCheck1Yes];
	CHECK15:
		PUSH 0x15;
		MOV EDX, MAIN_ITEM_HAS_CHECK;
		MOV ECX, DWORD PTR SS:[EBP + 8];
		CALL EDX;
		MOVZX EAX, AL;
		CMP EAX, 1;
		JNE NEXT;
		MOV AL, 1;
		JMP DWORD PTR DS:[g_dwFlagCheck1Yes];
	NEXT:
		PUSH 0x37;
		MOV ECX, DWORD PTR SS:[EBP + 8];
		JMP DWORD PTR DS:[g_dwFlagCheck1Next];
	}
}

// dump 10D344C0 (jmp at 0x821BFB): raised flag item [ebp - 0x5C] -> 0x821C18, else the replaced push 0x4F / mov ecx
static void __declspec(naked) FlagCheck2Hook()
{
	__asm
	{
		PUSH 0x16;
		MOV EAX, MAIN_ITEM_HAS_CHECK;
		MOV ECX, DWORD PTR SS:[EBP - 0x5C];
		CALL EAX;
		MOVZX ECX, AL;
		CMP ECX, 1;
		JNE NEXT;
		MOV EDX, DWORD PTR SS:[EBP - 0x5C];
		MOVZX EAX, BYTE PTR DS:[EDX + 0x38];
		CMP EAX, FLAG_DURABILITY_RAISED;
		JNE NEXT;
		JMP DWORD PTR DS:[g_dwFlagCheck2Yes];
	NEXT:
		PUSH 0x4F;
		MOV ECX, DWORD PTR SS:[EBP - 0x5C];
		JMP DWORD PTR DS:[g_dwFlagCheck2Next];
	}
}

// dump 10D34030 (jmp at 0xFEF791): item [ebp - 0x28CC], durability [ebp - 0x28D4]; other items: the replaced
// cmp dword [item + 0x10], 0
static void __declspec(naked) HeroFlagHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP - 0x28D4];
		PUSH DWORD PTR SS:[EBP - 0x28CC];
		CALL DWORD PTR DS:[g_dwSetHeroFlag];
		ADD ESP, 8;
		TEST EAX, EAX;
		JE NEXT;
		JMP DWORD PTR DS:[g_dwHeroFlagDone];
	NEXT:
		MOV EAX, DWORD PTR SS:[EBP - 0x28CC];
		CMP DWORD PTR DS:[EAX + 0x10], 0;
		JMP DWORD PTR DS:[g_dwHeroFlagNext];
	}
}

// dump 10D33FF0 (jmp at 0xFD5D29): item [ebp - 0x1C] without the check 0x16 -> eax = 1 at 0xFD5D2F, else 0xFD5D3D
static void __declspec(naked) FlagCheck3Hook()
{
	__asm
	{
		PUSH 0x16;
		MOV EAX, MAIN_ITEM_HAS_CHECK;
		MOV ECX, DWORD PTR SS:[EBP - 0x1C];
		CALL EAX;
		MOVZX ECX, AL;
		TEST ECX, ECX;
		JNE FLAG;
		MOV EAX, 1;
		JMP DWORD PTR DS:[g_dwFlagCheck3No];
	FLAG:
		JMP DWORD PTR DS:[g_dwFlagCheck3Yes];
	}
}

// dump 10D33F90
CFlagSystem::CFlagSystem()
{
	this->m_bTradeEnable = false;
}

// dump 10D33F60
CFlagSystem::~CFlagSystem()
{
}

// dump 10D345B0
void CFlagSystem::Init()
{
	SetOp(0x008DCBEC, ASM_JMP, (DWORD)&LuaCallHook);
	SetOp(0x01638458, ASM_CALL, (DWORD)&LoadModelsHook);
	SetOp(0x014C4129, ASM_JMP, (DWORD)&ItemModelHook);
	SetOp(0x011801D8, ASM_CALL, (DWORD)&CFlagSystem::CreateFlagEffect);
	SetOp(0x011801E1, ASM_CALL, (DWORD)&CFlagSystem::RenderFlagEffect);
	SetOp(0x0072E46E, ASM_JMP, (DWORD)&FlagReleaseHook);
	SetOp(0x00802DF6, ASM_CALL, (DWORD)&CFlagSystem::IsFlagRaised);
	SetOp(0x00820D31, ASM_CALL, (DWORD)&CFlagSystem::IsFlagRaised);
	SetOp(0x00806181, ASM_JMP, (DWORD)&FlagUseHook);
	SetOp(0x00823C9E, ASM_JMP, (DWORD)&FlagCheck1Hook);
	SetOp(0x00823FE2, ASM_JMP, (DWORD)&FlagCheck2Hook);
	SetOp(0x010050B8, ASM_JMP, (DWORD)&HeroFlagHook);
	SetOp(0x00FEB655, ASM_JMP, (DWORD)&FlagCheck3Hook);
}

// dump 10D34790: C3 FA:AA FlagItemOption
void CFlagSystem::SetTradeEnable(bool bEnable)
{
	this->m_bTradeEnable = bEnable;

	this->UpdateTradeButton();
}

// dump 10D347A0: the flag trade button of the main Lua UI, labelled with the main text 0x15E0 (UTF-8, 10D76F50) and
// visible when the flag items are on; off: the label of the dump and hidden
void CFlagSystem::UpdateTradeButton()
{
	BYTE* lpScript = ((tFlagGetScript)0x0081853F)(((tFlagGetObject)0x0080E58C)());

	if (this->m_bTradeEnable != false)
	{
		char szLabel[0x100] = { 0 };
		_snprintf_s(szLabel, sizeof(szLabel), _TRUNCATE, "%s", CLanguage::GetMainTextUtf8(0x15E0).c_str());

		((int(__cdecl*)(BYTE*, const char*, const char*, ...))MAIN_LUA_CALL)(lpScript, "SetBtnFlagTradeLabel", "%s", szLabel);
		((int(__cdecl*)(BYTE*, const char*, const char*, ...))MAIN_LUA_CALL)(((tFlagGetScript)0x0081853F)(((tFlagGetObject)0x0080E58C)()), "SetBtnFlagTradeVisible", "%d", 1);
	}
	else
	{
		((int(__cdecl*)(BYTE*, const char*, const char*, ...))MAIN_LUA_CALL)(lpScript, "SetBtnFlagTradeLabel", "%s", "ADMIN IS THIEF");
		((int(__cdecl*)(BYTE*, const char*, const char*, ...))MAIN_LUA_CALL)(((tFlagGetScript)0x0081853F)(((tFlagGetObject)0x0080E58C)()), "SetBtnFlagTradeVisible", "%d", 0);
	}
}

// dump 10D346C0: "requestFlagTradeWindow" -> C1 BD:00 {2}, and the window opens when the two checks of the main
// window say none is open (Lua SetVisible 0, then 0x7F5EBD)
void __stdcall CFlagSystem::OnLuaCall(const char* lpszName)
{
	if (strcmp(lpszName, "requestFlagTradeWindow") != 0)
	{
		return;
	}

	BYTE btSend[8] = { 0xC1, 0x05, 0x19, 0x00, 0x02 };

	gProtocolParse.DataSend(btSend, 5, 1, 0);

	if (((tFlagScriptCheck)0x008F437B)(((tFlagGetScript)0x0081853F)(((tFlagGetObject)0x0080E58C)())) != false)
	{
		return;
	}

	if (((tFlagScriptCheck)0x007F8236)(((tFlagGetScript)0x0081853F)(((tFlagGetObject)0x0080E58C)())) != false)
	{
		return;
	}

	((int(__cdecl*)(BYTE*, const char*, const char*, ...))MAIN_LUA_CALL)(((tFlagGetScript)0x0081853F)(((tFlagGetObject)0x0080E58C)()), "SetVisible", "%d", 0);

	((tFlagScriptCall)0x007F82A4)(((tFlagGetScript)0x0081853F)(((tFlagGetObject)0x0080E58C)()));
}

// integration helper (no dump address): 0xA422A1 (attribute object of 0xA40DCD, item, attribute) of 10D33FA0, called
// like the dump: item / attribute pushed before 0xA40DCD and removed by 0xA422A1
static bool HasItemAttribute(int iItem, int iAttribute)
{
	BYTE btResult;

	__asm
	{
		PUSH iAttribute;
		PUSH iItem;
		MOV EAX, MAIN_ITEM_ATTRIBUTE;
		CALL EAX;
		MOV ECX, EAX;
		MOV EAX, MAIN_ITEM_ATTRIBUTE_IS;
		CALL EAX;
		MOV btResult, AL;
	}

	return btResult == 1;
}

// dump 10D33FA0: model of the flag items (item attribute 0x52 class, 0x53 nation), -1 for the others
int CFlagSystem::GetFlagModel(int iItem)
{
	if (HasItemAttribute(iItem, 0x52) == true)
	{
		return FLAG_MODEL_CLASS;
	}

	return (HasItemAttribute(iItem, 0x53) == true) ? FLAG_MODEL_NATION : -1;
}

// dump 10D340F0: flag items (checks 0x2F / 0x2E of 0x6C5743, 0x14 / 0x16 of 0x69C323) raised: durability 0xFE for the
// checks 0 / 0x16, +0x70 == 1 for the checks 5 / 0x14
bool __stdcall CFlagSystem::IsFlagRaised(BYTE* lpItem)
{
	typedef BYTE (__thiscall* tFlagItemCheckByte)(BYTE* lpItem, int iCheck);

	if (lpItem == NULL)
	{
		return false;
	}

	if (((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK3)(lpItem, 0x2F) == 0 && ((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK3)(lpItem, 0x2E) == 0 && ((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK)(lpItem, 0x14) == 0 && ((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK)(lpItem, 0x16) == 0)
	{
		return false;
	}

	if (((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK)(lpItem, 0) == 1)
	{
		return lpItem[0x38] == FLAG_DURABILITY_RAISED;
	}

	if (((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK)(lpItem, 5) == 1)
	{
		return *(WORD*)(lpItem + 0x70) == 1;
	}

	if (((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK)(lpItem, 0x14) == 1)
	{
		return *(WORD*)(lpItem + 0x70) == 1;
	}

	if (((tFlagItemCheckByte)MAIN_ITEM_HAS_CHECK)(lpItem, 0x16) == 1)
	{
		return lpItem[0x38] == FLAG_DURABILITY_RAISED;
	}

	return false;
}

// dump 10D341E0 (call at 0x115B3A6): the replaced 0x72C8EF, then in the main scene the effect of the flag of the
// character (CViewportExt) when it has none
void __cdecl CFlagSystem::CreateFlagEffect(BYTE* lpCharacter)
{
	((tFlagCharacter)0x0072E090)(lpCharacter);

	if (*(int*)MAIN_SCENE_FLAG != 6)
	{
		return;
	}

	VIEWPORT_EXT_INFO* lpInfo = gViewportExt.Get(*(WORD*)(lpCharacter + 0x46));

	if (lpInfo == NULL || lpInfo->lpEffect != NULL || lpInfo->dwFlag == VIEWPORT_EXT_NO_FLAG)
	{
		return;
	}

	BYTE* lpEffect = (BYTE*)malloc(0x3EC);

	if (lpEffect == NULL)
	{
		return;
	}

	lpInfo->lpEffect = ((tFlagEffectCreate)MAIN_FLAG_EFFECT_CREATE)(lpEffect, lpInfo->dwFlag + FLAG_ITEM_MODEL, 2, 0, 0, 0, 0, 0, 0, 0);
}

// dump 10D34510 (call at 0x115B3AF): the replaced 0x72CBEF, then the flag effect of the character
void __cdecl CFlagSystem::RenderFlagEffect(BYTE* lpCharacter)
{
	((tFlagCharacter)0x0072E390)(lpCharacter);

	VIEWPORT_EXT_INFO* lpInfo = gViewportExt.Get(*(WORD*)(lpCharacter + 0x46));

	if (lpInfo == NULL || lpInfo->lpEffect == NULL)
	{
		return;
	}

	((tFlagEffectRender)MAIN_FLAG_EFFECT_RENDER)(lpInfo->lpEffect, lpCharacter);
}

// dump 10D34420: models and textures of the flags (after the replaced 0x1610076, see LoadModelsHook)
void __cdecl CFlagSystem::LoadModels()
{
	((tFlagLoadModel)MAIN_LOAD_ITEM_MODEL)(FLAG_MODEL_PANDA, "Data\\Item\\", "panda_pink", -1);
	((tFlagLoadTexture)MAIN_LOAD_ITEM_TEXTURE)(FLAG_MODEL_PANDA, "Data\\Item\\", 0x2901, 0x2600);
	((tFlagLoadModel)MAIN_LOAD_ITEM_MODEL)(FLAG_MODEL_CLASS, "Data\\Item\\", "flag_class_inven", -1);
	((tFlagLoadTexture)MAIN_LOAD_ITEM_TEXTURE)(FLAG_MODEL_CLASS, "Data\\Item\\texture\\", 0x2901, 0x2600);
	((tFlagLoadModel)MAIN_LOAD_ITEM_MODEL)(FLAG_MODEL_NATION, "Data\\Item\\", "flag_nation_inven", -1);
	((tFlagLoadTexture)MAIN_LOAD_ITEM_TEXTURE)(FLAG_MODEL_NATION, "Data\\Item\\texture\\", 0x2901, 0x2600);
}

// local part of 10D34280: frees the flag effect of the index, returns it (NULL: none)
BYTE* __cdecl CFlagSystem::ReleaseFlagEffect(WORD wIndex)
{
	VIEWPORT_EXT_INFO* lpInfo = gViewportExt.Get(wIndex);

	if (lpInfo == NULL || lpInfo->lpEffect == NULL)
	{
		return NULL;
	}

	BYTE* lpEffect = lpInfo->lpEffect;

	free(lpEffect);

	lpInfo->lpEffect = NULL;

	return lpEffect;
}
