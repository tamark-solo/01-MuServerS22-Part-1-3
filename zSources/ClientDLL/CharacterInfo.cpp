//////////////////////////////////////////////////////////////////////
// CharacterInfo.cpp
#include "stdafx.h"
#include "protocol.h"
#include "CharacterInfo.h"
#include "HookManager.h"
#include "WindowProc.h"
#include "NewUIManager.h"
#include "UIAddStats.h"

CCharacterInfo gCharacterInfo;

// main.exe Lua table helpers (main_dump_SCY.exe): the table object is 0x200 bytes on the stack of the callers
#define MAIN_LUA_TABLE_SIZE		0x200
typedef void (__thiscall * tLuaTableCreate)(void* lpTable);								// 0x7F484A
typedef void (__thiscall * tLuaTableDestroy)(void* lpTable);							// 0x7F4878
typedef void (__stdcall * tLuaTableInit)(void* lpTable);								// 0x9F79D3
typedef void (__stdcall * tLuaTableSetInt)(void* lpTable, const char* lpszKey, int iValue);			// 0x833372
typedef void (__stdcall * tLuaTableSetString)(void* lpTable, const char* lpszKey, const char* lpszValue);	// 0x8332A4
typedef void (__stdcall * tLuaTableSetBool)(void* lpTable, const char* lpszKey, bool bValue);		// 0x837082
typedef void (__thiscall * tLuaCall)(void* lpObject, const char* lpszFunction, void* lpTable);		// 0x9F7F31
typedef void (__thiscall * tGetUIRoot)(void* lpManager, DWORD* lpRoot);					// 0x698ABD
typedef BYTE (__thiscall * tIsBuff)(void* lpBuffList, int iBuff);						// 0x9B95FA
typedef BOOL (__cdecl * tClassCheck)(int iClass);										// 0x115A1DC / 0x115976A / 0x1159744
typedef void* (__cdecl * tGetFormulaManager)();											// 0x6A3745
typedef double (__cdecl * tGetFormula)(void* lpManager, int iGroup, int iIndex, ...);	// 0xF1D628
typedef int (__cdecl * tGetSkillClass)(int iClass);									// 0x69BC5E
typedef DWORD* (__thiscall * tGetSkillData)(void* lpSkillManager, int iClass, int iSkill);	// 0xE57204 (this 0x732FD30)
typedef void (__thiscall * tAttributeSetInt)(void* lpAttribute, int iValue);			// 0x742235 / 0x742258 / 0x74227B / 0x74229E
typedef void (__thiscall * tAttributeSetExp)(void* lpAttribute, DWORD dwLow, DWORD dwHigh);	// 0x742151 / 0x74217D
typedef void* (__cdecl * tGetUIInterface)();											// 0x80C1A5
typedef void* (__thiscall * tGetUIScript)(void* lpInterface);							// 0x8071CA
typedef void (__cdecl * tLuaCallFormat)(void* lpScript, const char* lpszFunction, const char* lpszFormat, ...);	// 0x7F5F36

#define MAIN_CLASS_IS_MASTER	0x0117EFFE	// with the class: the attribute uses +0x40.. (else +0x70..)
#define MAIN_CLASS_CHECK_5		0x0117E578	// ClassLevel 5 of "setExpData"
#define MAIN_CLASS_CHECK_4		0x0117E552	// ClassLevel 4 of "setExpData" (else 3)

// dump 10E83D80: skills whose value in the table is 0 (the others keep CHARACTERINFO_SKILL_DEFAULT)
static const WORD g_wCharacterInfoSkill[CHARACTERINFO_SKILL_LIST] =
{
	0x0001, 0x0002, 0x0004, 0x0005, 0x0007, 0x0008, 0x0009, 0x000A, 0x000B, 0x000C, 0x000D, 0x000E, 0x0010, 0x0011, 0x0026,
	0x0027, 0x002D, 0x01EF, 0x02D4, 0x0049, 0x02DD, 0x02DE, 0x0804, 0x0029, 0x002A, 0x0031, 0x07F8, 0x07FA, 0x0018, 0x001A,
	0x001B, 0x001C, 0x001E, 0x001F, 0x0020, 0x0021, 0x0022, 0x0023, 0x0024, 0x002E, 0x0033, 0x01B0, 0x07EA, 0x07EB, 0x003C,
	0x003D, 0x003F, 0x0040, 0x0041, 0x0048, 0x004A, 0x004E, 0x0807, 0x0831, 0x0832, 0x0833, 0x0834, 0x00D6, 0x00D7, 0x00D9,
	0x00DA, 0x00DB, 0x00DD, 0x00DE, 0x0121, 0x01CD, 0x0043, 0x0045, 0x004C, 0x0104, 0x07D7, 0x07D9, 0x07DA,
};

// dump 10D1AA10: movzx byte -> word (0x0F 0xB6 -> 0x0F 0xB7)
static const DWORD g_dwCharacterInfoWordRead1[30] =
{
	0x0089849B, 0x008984A5, 0x008984B3, 0x008984BD, 0x008984CF, 0x008984EC, 0x00898531, 0x0089853B, 0x00898549, 0x00898553,
	0x00898565, 0x00898582, 0x008985C7, 0x008985D1, 0x008985DF, 0x008985E9, 0x008985FB, 0x00898618, 0x0089865D, 0x00898667,
	0x00898675, 0x0089867F, 0x00898691, 0x008986AE, 0x008986F3, 0x008986FD, 0x0089870B, 0x00898715, 0x00898727, 0x00898744,
};

// dump 10D1A800: the same
static const DWORD g_dwCharacterInfoWordRead2[30] =
{
	0x008927B1, 0x008927C8, 0x008927D3, 0x008927DD, 0x008927E8, 0x008927F2, 0x0089289E, 0x008928B5, 0x008928C0, 0x008928CA,
	0x008928D5, 0x008928DF, 0x0089298B, 0x008929A2, 0x008929AD, 0x008929B7, 0x008929C2, 0x008929CC, 0x00892A78, 0x00892A8F,
	0x00892A9A, 0x00892AA4, 0x00892AAF, 0x00892AB9, 0x00892B65, 0x00892B7C, 0x00892B87, 0x00892B91, 0x00892B9C, 0x00892BA6,
};

// dump 10EC6008..10EC603C: where the stubs go back in the main
static DWORD g_dwSkillValueReturn = 0x01177E9F;		// 10EC6008
static DWORD g_dwStatValueReturn = 0x0100DD23;		// 10EC600C
static DWORD g_dwFormula895846 = 0x00897DF3;		// 10EC6010
static DWORD g_dwFormula8958DA = 0x00897E87;		// 10EC6014
static DWORD g_dwFormula8957B0 = 0x00897D5D;		// 10EC6018
static DWORD g_dwFormula895698 = 0x00897C45;		// 10EC601C
static DWORD g_dwFormula895303 = 0x008978B0;		// 10EC6020
static DWORD g_dwFormula89531F = 0x008978CC;		// 10EC6024
static DWORD g_dwPointTextChanged = 0x0089AAF0;		// 10EC6028
static DWORD g_dwPointTextSame = 0x0089AB3C;		// 10EC602C
static DWORD g_dwPointButtonShow = 0x0089BDA2;		// 10EC6030
static DWORD g_dwPointButtonHide = 0x0089C1AB;		// 10EC6034
static DWORD g_dwAddPointReturn1 = 0x01044A1D;		// 10EC6038
static DWORD g_dwAddPointReturn2 = 0x01044DF3;		// 10EC603C
static DWORD g_dwPacket50Original = 0x00AB2D2D;		// 10D1AF8F: function called by the main at 0xAA2988
static DWORD g_dwLuaCallFormat = 0x007F831D;

static DWORD g_dwPointTextObject = 0;	// 10EFB648 [ebp - 0x44] of the main at 0x89847A
static int g_iPointTextShown = 0;		// 10EFB64C points shown by that window
static int g_iAddPoint1 = 0;			// 10EFB650
static int g_iAddPoint2 = 0;			// 10EFB654
static const char g_szSetPointText[] = "SetPointText";	// 10E83D48
static const char g_szPointFormat[] = "%d";			// 10E83D44

// dump 10D1ADB0: jmp from 0xFF8404 (8 bytes): the main writes up to 3 WORD values at [edx + ecx * 2 + 0x1AE]
static void __declspec(naked) StatValueHook()
{
	__asm
	{
		CMP ECX, 3;
		JAE SKIP;
		MOV WORD PTR DS:[EDX + ECX * 2 + 0x1AE], AX;
	SKIP:
		JMP DWORD PTR DS:[g_dwStatValueReturn];
	}
}

// dump 10D1AE50: jmp from 0x1153081 (16 bytes): value of 0x205E030 by skill (table) and by the item of [ebp + 0xC]
static void __declspec(naked) SkillValueHook()
{
	__asm
	{
		MOVZX ECX, AX;
		MOVZX ECX, BYTE PTR gCharacterInfo.m_btSkillTable[ECX];
		CMP ECX, 0;
		JNE STORE;
		MOV ECX, 2;
		MOV EDX, DWORD PTR SS:[EBP + 0x0C];
		CMP DWORD PTR DS:[EDX + 0x5C], 0xA96;	// player model (dump 125E4C4B, Part 1-1 0xA94)
		JNE STORE;
		MOVZX EAX, WORD PTR DS:[EDX + 0x2A];
		CMP EAX, 0x6F;
		JB STORE;
		CMP EAX, 0x14E;
		JAE STORE;
		MOV ECX, 0x0F;
		MOVSS XMM0, DWORD PTR DS:[EDX + 0xD0];
		MOV EDX, DWORD PTR SS:[EBP];
		MOV EDX, DWORD PTR SS:[EDX - 0x320];
		CMP AX, WORD PTR DS:[EDX + 0x26];
		JGE STORE;
		SHL EAX, 4;
		ADD EAX, DWORD PTR DS:[EDX + 0x30];
		MOVSX EDX, WORD PTR DS:[EAX + 8];
		CMP EDX, 1;
		JLE STORE;
		CMP BYTE PTR DS:[EAX], 0;
		JNE CONVERT;
		CMP BYTE PTR DS:[EAX + 0x0A], 0;
		JE CONVERT;
		DEC EDX;
	CONVERT:
		CVTSI2SS XMM1, EDX;
		ADDSS XMM0, DWORD PTR DS:[EAX + 4];
		COMISS XMM0, XMM1;
		JB STORE;
		MOV ECX, 2;
	STORE:
		MOV DWORD PTR DS:[MAIN_SKILL_VALUE], ECX;
		MOV EAX, DWORD PTR SS:[EBP - 0x2DC];
		JMP DWORD PTR DS:[g_dwSkillValueReturn];
	}
}

// dump 10D1AE30 / 10D1AF20 / 10D1AF40 / 10D1AF60 / 10D1AFA0 / 10D1AFC0: jmp from the skill tooltip code of the main, the
// formula value of the skill [ebp - 0x1D0] with the attribute [ebp - 0x1C8] is left in eax
#define CHARACTERINFO_FORMULA_HOOK(name, flag, back) \
	static void __declspec(naked) name() \
	{ \
		__asm push flag \
		__asm push DWORD PTR SS:[EBP - 0x1D0] \
		__asm push DWORD PTR SS:[EBP - 0x1C8] \
		__asm call CCharacterInfo::GetSkillFormula \
		__asm add esp, 0x0C \
		__asm jmp DWORD PTR DS:[back] \
	}

CHARACTERINFO_FORMULA_HOOK(FormulaHook8958C2, 0, g_dwFormula8958DA)	// dump 10D1AE30
CHARACTERINFO_FORMULA_HOOK(FormulaHook895817, 0, g_dwFormula895846)	// dump 10D1AF20
CHARACTERINFO_FORMULA_HOOK(FormulaHook895680, 0, g_dwFormula895698)	// dump 10D1AF40
CHARACTERINFO_FORMULA_HOOK(FormulaHook895309, 1, g_dwFormula89531F)	// dump 10D1AF60
CHARACTERINFO_FORMULA_HOOK(FormulaHook8952ED, 0, g_dwFormula895303)	// dump 10D1AFA0
CHARACTERINFO_FORMULA_HOOK(FormulaHook895798, 0, g_dwFormula8957B0)	// dump 10D1AFC0

// dump 10D1AF80: call from 0xAA2988, the WORD of the last C1 50 sent replaces the result of 0xAA9AB2 when set
static void __declspec(naked) Packet50ValueHook()
{
	__asm
	{
		MOV AX, WORD PTR gCharacterInfo.m_wPacket50Value;
		TEST AX, AX;
		JE ORIGINAL;
		MOVZX EAX, AX;
		RETN;
	ORIGINAL:
		JMP DWORD PTR DS:[g_dwPacket50Original];
	}
}

// dump 10D1B4F0: jmp from 0x89847A: "SetPointText" of the stat window with the 32 bit level up points
static void __declspec(naked) PointTextHook()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP - 0x44];
		MOV g_dwPointTextObject, EDX;
		MOV EAX, DWORD PTR SS:[EBP - 0x44];
		MOV EDX, DWORD PTR DS:[EAX + 0x8C];
		MOV g_iPointTextShown, EDX;
		CMP g_iPointTextShown, 0;
		JNE CHECK2;
		CMP gCharacterInfo.m_iLevelUpPoint, 0;
		JLE CHECK2;
		PUSH 1;
		PUSH OFFSET g_szPointFormat;
		PUSH OFFSET g_szSetPointText;
		MOV EAX, g_dwPointTextObject;
		PUSH EAX;
		MOV ECX, g_dwLuaCallFormat;
		CALL ECX;
		ADD ESP, 0x10;
		JMP COMPARE;
	CHECK2:
		CMP g_iPointTextShown, 0;
		JLE CHECK3;
		CMP gCharacterInfo.m_iLevelUpPoint, 0;
		JG CHECK3;
		PUSH 0;
		PUSH OFFSET g_szPointFormat;
		PUSH OFFSET g_szSetPointText;
		MOV EDX, g_dwPointTextObject;
		PUSH EDX;
		MOV EAX, g_dwLuaCallFormat;
		CALL EAX;
		ADD ESP, 0x10;
		JMP COMPARE;
	CHECK3:
		CMP g_iPointTextShown, 0;
		JNE COMPARE;
		CMP gCharacterInfo.m_iLevelUpPoint, 0;
		JG COMPARE;
		PUSH 0;
		PUSH OFFSET g_szPointFormat;
		PUSH OFFSET g_szSetPointText;
		MOV ECX, g_dwPointTextObject;
		PUSH ECX;
		MOV EDX, g_dwLuaCallFormat;
		CALL EDX;
		ADD ESP, 0x10;
	COMPARE:
		MOV EAX, g_iPointTextShown;
		CMP EAX, gCharacterInfo.m_iLevelUpPoint;
		JE SAME;
		MOV ECX, DWORD PTR SS:[EBP - 0x44];
		MOV EAX, gCharacterInfo.m_iLevelUpPoint;
		MOV DWORD PTR DS:[ECX + 0x8C], EAX;
		JMP DWORD PTR DS:[g_dwPointTextChanged];
	SAME:
		JMP DWORD PTR DS:[g_dwPointTextSame];
	}
}

// dump 10D1B5D0: jmp from 0x8997E0: the "+" buttons of the stat window with the 32 bit level up points
static void __declspec(naked) PointButtonHook()
{
	__asm
	{
		CMP gCharacterInfo.m_iLevelUpPoint, 0;
		JLE HIDE;
		JMP DWORD PTR DS:[g_dwPointButtonShow];
	HIDE:
		JMP DWORD PTR DS:[g_dwPointButtonHide];
	}
}

// dump 10D1B5F0: jmp from 0x102F0EC: the main adds eax level up points
static void __declspec(naked) AddPointHook1()
{
	__asm
	{
		MOV g_iAddPoint1, EAX;
		MOV EAX, gCharacterInfo.m_iLevelUpPoint;
		ADD EAX, g_iAddPoint1;
		MOV gCharacterInfo.m_iLevelUpPoint, EAX;
		JMP DWORD PTR DS:[g_dwAddPointReturn1];
	}
}

// dump 10D1B610: jmp from 0x102F4C2: the same
static void __declspec(naked) AddPointHook2()
{
	__asm
	{
		MOV g_iAddPoint2, EAX;
		MOV EAX, gCharacterInfo.m_iLevelUpPoint;
		ADD EAX, g_iAddPoint2;
		MOV gCharacterInfo.m_iLevelUpPoint, EAX;
		JMP DWORD PTR DS:[g_dwAddPointReturn2];
	}
}

// dump 10D1AF10 (mov ecx, 10EEB5D0 / jmp 10D1B630): replaces the function of the main at 0x9B4EFC
static void __cdecl ExpDataHook()
{
	gCharacterInfo.UpdateExpData();
}

// dump 10D1A760
CCharacterInfo::CCharacterInfo()
{
	this->m_iMouseX = 0;
	this->m_iMouseY = 0;
	this->m_bInit = false;
	this->m_bNotAddMasterLevel = false;
	memset(this->m_szName, 0, sizeof(this->m_szName));
	this->m_iLife = 0;
	this->m_iMaxLife = 0;
	this->m_iMana = 0;
	this->m_iMaxMana = 0;
	this->m_iShield = 0;
	this->m_iMaxShield = 0;
	this->m_iBP = 0;
	this->m_iMaxBP = 0;
	this->m_iC505Value = 0;
	this->m_iLevel = 0;
	this->m_iMasterLevel = 0;
	this->m_iResets = 0;
	this->m_iLevelUpPoint = 0;
	this->m_ui64Exp = 0;
	this->m_ui64NextExp = 0;
	this->m_ui64PrevExp = 0;
	this->m_wMaxLevel = 400;
	this->m_wMaxMasterLevel = 1400;
	this->m_wPacket50Value = 0;
	memset(this->m_btSkillTable, 0, sizeof(this->m_btSkillTable));
}

// dump 10D1A780
CCharacterInfo::~CCharacterInfo()
{
}

// dump 10D1B3C0: MaxAttackSpeed of the 16 classes into the main (a dword every 7 bytes from 0x6D238D)
void CCharacterInfo::SetMaxAttackSpeed(int* lpValue)
{
	for (int i = 0; i < 16; i++)
	{
		SetMemory(0x006D2560 + i * 7, &lpValue[i], sizeof(int));
	}
}

// dump 10D1B240: C1 FA:A1 btOverrideDefense
void CCharacterInfo::PatchOverrideDefense()
{
	SetOp(0x006D1BE1, ASM_CALL, (DWORD)&CCharacterInfo::SetDefenseValue);
	SetOp(0x006D1D94, ASM_CALL, (DWORD)&CCharacterInfo::SetDefenseValue);
	MemSet(0x006CE445, ASM_NOP, 3);
	MemSet(0x006CF899, ASM_NOP, 3);
	MemSet(0x006D0629, ASM_NOP, 3);
	MemSet(0x006D1131, ASM_NOP, 3);
	MemSet(0x006D81F0, ASM_NOP, 3);
}

// dump 10D1AEF0 (call at 0x6D1A0E / 0x6D1BC1): the WORD of S2C C5:05 +0xF5 (+0x3C) at <argument> + 0x1C
int __cdecl CCharacterInfo::SetDefenseValue(BYTE* lpTarget)
{
	SetWord((DWORD)(lpTarget + 0x1C), (WORD)gCharacterInfo.m_iC505Value);

	return gCharacterInfo.m_iC505Value;
}

// dump 10D1B2D0 (base 0x10CF0000: 10CFB300): C1 FA:A1 btNotAddMasterLevelToLevel
void CCharacterInfo::PatchNotAddMasterLevel()
{
	gCharacterInfo.m_bNotAddMasterLevel = true;
	MemSet(0x00743BA1, ASM_NOP, 10);
	SetOp(0x0090CADB, ASM_CALL, (DWORD)&CCharacterInfo::GetShownLevel);
	SetOp(0x00986A90, ASM_CALL, (DWORD)&CCharacterInfo::GetShownLevel);
	SetOp(0x00998037, ASM_CALL, (DWORD)&CCharacterInfo::GetShownLevel);
	SetOp(0x00998EB0, ASM_CALL, (DWORD)&CCharacterInfo::GetShownLevel);
}

// dump 10D1AD80 (base 0x10CF0000: 10CFADB0, call at 0x90A4E1 / 0x9844AC / 0x995A53 / 0x996877):
// with 0x115A1DC(+0x188) == 1 returns hero level (+0x18), else returns 0
int __cdecl CCharacterInfo::GetShownLevel()
{
	BYTE* lpAttribute = *(BYTE**)MAIN_CHARACTER_ATTRIBUTE;
	BYTE btResult = static_cast<BYTE>(((int(__cdecl*)(int))0x0117EFFE)(*(int*)(lpAttribute + 0x188)));

	if (btResult == 1)
	{
		return *(int*)((*(BYTE**)MAIN_CHARACTER_ATTRIBUTE) + 0x18);
	}

	return 0;
}

// dump 10CFAC30 (base 0x10CF0000)
int CCharacterInfo::GetEffectiveLevel() const
{
	if (this->m_bNotAddMasterLevel)
	{
		return CCharacterInfo::GetShownLevel();
	}

	return ((int(__thiscall*)(void*))0x00743B8F)(*(void**)MAIN_CHARACTER_ATTRIBUTE);
}

// dump 10D1A7E0: C1 FA:A1 with btNotAddMasterLevelToLevel, wMaxNormalLevel off the int of the main 0x22362B4
void CCharacterInfo::SubtractShownLevel(WORD wValue)
{
	DWORD dwLevel = static_cast<DWORD>(*(int*)0x022725DC) - static_cast<DWORD>(wValue);
	int iLevel;
	memcpy(&iLevel, &dwLevel, sizeof(iLevel));
	*(int*)0x022725DC = iLevel;
}

// dump 10D1B090
void CCharacterInfo::Init()
{
	if (this->m_bInit != false)
	{
		return;
	}

	// dump 10D1A7B0
	BYTE btCode[3] = { 0x8B, 0x40, 0x14 };	// mov eax, [eax + 0x14]

	SetCode(0x00FE65EB, btCode, sizeof(btCode), 16);

	// dump 10D1AA10 / 10D1A800
	for (int n = 0; n < 30; n++)
	{
		MemSet(g_dwCharacterInfoWordRead1[n], 0xB7, 1);
	}

	for (int n = 0; n < 30; n++)
	{
		MemSet(g_dwCharacterInfoWordRead2[n], 0xB7, 1);
	}

	// dump 10D1AFE0
	memset(this->m_btSkillTable, CHARACTERINFO_SKILL_DEFAULT, sizeof(this->m_btSkillTable));

	for (int n = 0; n < CHARACTERINFO_SKILL_LIST; n++)
	{
		this->m_btSkillTable[g_wCharacterInfoSkill[n]] = 0;
	}

	SetJump(0x01177E8F, (DWORD)&SkillValueHook, 16);

	BYTE btLevel[2] = { 0xB1, 0x0F };	// mov cl, 0x0F
	BYTE btPush[2] = { 0x6A, 0x0F };	// push 0x0F

	SetCode(0x00BCEE4A, btLevel, sizeof(btLevel), 6);
	SetCode(0x00C33D3F, btLevel, sizeof(btLevel), 6);
	SetCode(0x00C355F4, btLevel, sizeof(btLevel), 6);
	SetCode(0x0118E23E, btPush, sizeof(btPush), 6);

	SetJump(0x0100DD1B, (DWORD)&StatValueHook, 8);
	SetOp(0x00AABC03, ASM_CALL, (DWORD)&Packet50ValueHook);
	SetOp(0x0116E752, ASM_CALL, (DWORD)&CCharacterInfo::GetSkillLevelValue);

	MemSet(0x01052ADE, ASM_NOP, 0x58);
	MemSet(0x0105322E, ASM_NOP, 0x4C);
	MemSet(0x01018E55, ASM_NOP, 0x22);
	MemSet(0x0102B32C, ASM_NOP, 0x59);

	SetOp(0x009DA388, ASM_JMP, (DWORD)&CCharacterInfo::UpdateHPMP);
	SetOp(0x009B7513, ASM_JMP, (DWORD)&ExpDataHook);
	SetOp(0x0089AA27, ASM_JMP, (DWORD)&PointTextHook);
	SetOp(0x0089BD8D, ASM_JMP, (DWORD)&PointButtonHook);
	SetOp(0x01044A02, ASM_JMP, (DWORD)&AddPointHook1);
	SetOp(0x01044DD8, ASM_JMP, (DWORD)&AddPointHook2);
	SetOp(0x00897DC4, ASM_JMP, (DWORD)&FormulaHook895817);
	SetOp(0x00897E6F, ASM_JMP, (DWORD)&FormulaHook8958C2);
	SetOp(0x00897D45, ASM_JMP, (DWORD)&FormulaHook895798);
	SetOp(0x00897C2D, ASM_JMP, (DWORD)&FormulaHook895680);
	SetOp(0x0089789A, ASM_JMP, (DWORD)&FormulaHook8952ED);
	SetOp(0x008978B6, ASM_JMP, (DWORD)&FormulaHook895309);

	this->m_bInit = true;
}

// dump 10D1B380 (C1 B7:15 sent by the main, lpMsg + 4)
void CCharacterInfo::SetName(const char* lpszName)
{
	// Native copies all eleven bytes and does not append a terminator.
	strncpy(this->m_szName, lpszName, sizeof(this->m_szName));
}

// dump 10D1B3A0
void CCharacterInfo::SetLevelUpPoint(int iLevelUpPoint)
{
	this->m_iLevelUpPoint = iLevelUpPoint;

	if (gNewUIManager.m_AddStats != NULL)
	{
		gNewUIManager.m_AddStats->UpdatePoints();	// dump 10D8DE10 (the points as its unread argument)
	}
}

// dump 10D1B4D0 (frame tick)
void CCharacterInfo::FrameTick()
{
	if (*(int*)(MAIN_SCENE) == 6)
	{
		this->m_iMouseX = *(int*)(MAIN_MOUSE_X);
		this->m_iMouseY = *(int*)(MAIN_MOUSE_Y);
	}
}

// dump 10D1AC30: formula (formuladata.bmd of the main) of a skill tooltip with the stats of the attribute
int __cdecl CCharacterInfo::GetSkillFormula(BYTE* lpAttribute, int iType, int iFlag)
{
	int iStrength = *(WORD*)(lpAttribute + 0xAC);
	int iDexterity = *(WORD*)(lpAttribute + 0xAE);
	int iEnergy = *(WORD*)(lpAttribute + 0xB2);

	tGetFormula lpGetFormula = (tGetFormula)0x00F335B1;
	volatile double dResult = 0.0;

	switch (iType)
	{
		case 7:
		{
			void* lpManager = ((tGetFormulaManager)0x006A3916)();

			dResult = (iFlag == 0) ? lpGetFormula(lpManager, 7, 0x3F, iStrength) : lpGetFormula(lpManager, 7, 0x40, iDexterity);
			break;
		}

		case 8:
		{
			void* lpManager = ((tGetFormulaManager)0x006A3916)();

			dResult = lpGetFormula(lpManager, 0x0C, 0xC9, iEnergy);
			break;
		}

		case 11:
		{
			void* lpManager = ((tGetFormulaManager)0x006A3916)();

			dResult = lpGetFormula(lpManager, 0x0C, 0xCA, iEnergy);
			break;
		}

		case 13:
		{
			void* lpManager = ((tGetFormulaManager)0x006A3916)();

			dResult = lpGetFormula(lpManager, 7, 0xC8, iStrength, iDexterity);
			break;
		}

		case 14:
		{
			void* lpManager = ((tGetFormulaManager)0x006A3916)();

			dResult = lpGetFormula(lpManager, 0x0C, 0xC8, iEnergy);
			break;
		}
	}

	// Native stores binary64, then CVTTSD2SI returns INT_MIN on an invalid conversion.
	if (dResult >= -2147483648.0 && dResult < 2147483648.0)
	{
		return static_cast<int>(dResult);
	}

	return (-2147483647 - 1);
}

// dump 10D1ADD0: call from 0x1149944: value of the current skill of the hero when it is iSkill
int __stdcall CCharacterInfo::GetSkillLevelValue(int iSkill)
{
	BYTE* lpHero = *(BYTE**)(MAIN_HERO_OBJECT);
	BYTE* lpAttribute = *(BYTE**)(MAIN_CHARACTER_ATTRIBUTE);

	if (lpHero == NULL || lpAttribute == NULL)
	{
		return 0;
	}

	int iSkillIndex = *(WORD*)(lpAttribute + *(BYTE*)(lpHero + 0x3A) * 2 + 0x1EC);
	int iClass = ((tGetSkillClass)0x0069BE2F)(*(int*)(lpHero + 0x14));
	DWORD* lpSkill = ((tGetSkillData)0x00E6ADFE)((void*)0x07476F50, iClass, iSkillIndex);

	if (iSkillIndex == 0 || lpSkill[4] != (DWORD)iSkillIndex || lpSkill[6] != (DWORD)iSkill)
	{
		return 0;
	}

	return lpSkill[7];
}

// dump 10D1B940: jmp from 0x9D7C23 (ecx = Lua UI object): 32 bit HP / MP / SD / BP to the attribute and "setHPMP"
void __fastcall CCharacterInfo::UpdateHPMP(void* lpUI)
{
	bool bToxic = ((tIsBuff)0x009BBC9A)((void*)MAIN_BUFF_LIST, 55) != 0 || ((tIsBuff)0x009BBC9A)((void*)MAIN_BUFF_LIST, 310) != 0;

	*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x68) = gCharacterInfo.m_iLife;
	*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x6C) = gCharacterInfo.m_iMana;
	*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x78) = gCharacterInfo.m_iShield;
	*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x80) = gCharacterInfo.m_iBP;
	*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE))) = gCharacterInfo.m_iLevel;

	bool bMaster = static_cast<BYTE>(((tClassCheck)MAIN_CLASS_IS_MASTER)(*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x188))) == 1;

	if (bMaster == true)
	{
		*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x40) = gCharacterInfo.m_iMaxLife;
		*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x44) = gCharacterInfo.m_iMaxMana;
		*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x48) = gCharacterInfo.m_iMaxShield;
		*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x4C) = gCharacterInfo.m_iMaxBP;
	}
	else
	{
		*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x70) = gCharacterInfo.m_iMaxLife;
		*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x74) = gCharacterInfo.m_iMaxMana;
		*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x7C) = gCharacterInfo.m_iMaxShield;
		*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x84) = gCharacterInfo.m_iMaxBP;
	}

	BYTE btTable[MAIN_LUA_TABLE_SIZE];

	((tLuaTableCreate)0x007F6C2F)(btTable);
	((tLuaTableInit)0x009FA12F)(btTable);

	tLuaTableSetInt lpSetInt = (tLuaTableSetInt)0x00835753;

	((tLuaTableSetBool)0x0083964B)(btTable, "isToxic", bToxic);
	lpSetInt(btTable, "hp", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x68));
	lpSetInt(btTable, "mp", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x6C));
	lpSetInt(btTable, "Shield", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x78));
	lpSetInt(btTable, "SkillMana", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x80));

	if (static_cast<BYTE>(((tClassCheck)MAIN_CLASS_IS_MASTER)(*(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x188))) == 1)
	{
		lpSetInt(btTable, "maxHp", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x40));
		lpSetInt(btTable, "maxMp", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x44));
		lpSetInt(btTable, "ShieldMax", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x48));
		lpSetInt(btTable, "SkillManaMax", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x4C));
	}
	else
	{
		lpSetInt(btTable, "maxHp", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x70));
		lpSetInt(btTable, "maxMp", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x74));
		lpSetInt(btTable, "ShieldMax", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x7C));
		lpSetInt(btTable, "SkillManaMax", *(int*)((*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)) + 0x84));
	}

	((tLuaCall)0x009FA68D)(lpUI, "setHPMP", btTable);
	((tLuaTableDestroy)0x007F6C5D)(btTable);
}

// dump 10D1B630: "setExpData" of the Lua UI: class level, experience (64 bit), page (0..10) and rate (%) of the page
void CCharacterInfo::UpdateExpData()
{
	BYTE btTable[MAIN_LUA_TABLE_SIZE];

	((tLuaTableCreate)0x007F6C2F)(btTable);
	((tLuaTableInit)0x009FA12F)(btTable);

	int iClassLevel = 3;

	if (this->m_wMaxLevel > this->m_iLevel)
	{
		iClassLevel = 1;
	}
	else if (this->m_wMaxMasterLevel > this->m_iMasterLevel)
	{
		iClassLevel = 3;
	}
	else
	{
		int iClass = *(int*)(*(BYTE**)(MAIN_HERO_OBJECT) + 0x14);

		if (static_cast<BYTE>(((tClassCheck)MAIN_CLASS_CHECK_5)(iClass)) == 1)
		{
			iClassLevel = 5;
		}
		else
		{
			iClass = *(int*)(*(BYTE**)(MAIN_HERO_OBJECT) + 0x14);
			iClassLevel = (static_cast<BYTE>(((tClassCheck)MAIN_CLASS_CHECK_4)(iClass)) == 1) ? 4 : 3;
		}
	}

	tLuaTableSetInt lpSetInt = (tLuaTableSetInt)0x00835753;
	tLuaTableSetString lpSetString = (tLuaTableSetString)0x00835685;

	lpSetInt(btTable, "ClassLevel", iClassLevel);

	if (this->m_ui64NextExp == 0)
	{
		lpSetString(btTable, "curExp", "0");
		lpSetString(btTable, "maxExp", "0");
		lpSetInt(btTable, "page", 0);
		lpSetInt(btTable, "rate", 0);
	}
	else
	{
		UINT64 ui64Range = this->m_ui64NextExp - this->m_ui64PrevExp;
		UINT64 ui64Current = this->m_ui64Exp - this->m_ui64PrevExp;
		int iPage = 0;
		int iRate = 0;

		if (ui64Current != 0 && ui64Range != 0)
		{
			UINT64 ui64Step = ui64Range / 10;

			if (ui64Step != 0)
			{
				iPage = (int)(ui64Current / ui64Step);

				double dStep = (double)ui64Step;
				double dCurrent = (double)(INT64)ui64Current;

				iRate = (int)((dCurrent - (double)(ui64Current / ui64Step) * dStep) / dStep * 100.0);
			}
		}

		char szValue[32];

		sprintf_s(szValue, sizeof(szValue), "%I64d", this->m_ui64Exp);
		lpSetString(btTable, "curExp", szValue);

		sprintf_s(szValue, sizeof(szValue), "%I64d", this->m_ui64NextExp);
		lpSetString(btTable, "maxExp", szValue);

		lpSetInt(btTable, "page", iPage);
		lpSetInt(btTable, "rate", iRate);
	}

	DWORD dwRoot = 0;

	((tGetUIRoot)0x00698C8E)((void*)MAIN_UI_MANAGER, &dwRoot);
	((tLuaCall)0x009FA68D)((void*)(dwRoot + 0xF0), "setExpData", btTable);
	((tLuaTableDestroy)0x007F6C5D)(btTable);
}

// dump 10D795E0 (C1 41:08): values of the character
void CCharacterInfo::GCCharacterInfoRecv(BYTE* lpMsg)
{
	this->m_iLife = *(int*)(lpMsg + 0x50);
	this->m_iMaxLife = *(int*)(lpMsg + 0x54);
	this->m_iMana = *(int*)(lpMsg + 0x58);
	this->m_iMaxMana = *(int*)(lpMsg + 0x5C);
	this->m_iShield = *(int*)(lpMsg + 0x60);
	this->m_iMaxShield = *(int*)(lpMsg + 0x64);
	this->m_iBP = *(int*)(lpMsg + 0x68);
	this->m_iMaxBP = *(int*)(lpMsg + 0x6C);
	this->m_ui64Exp = *(UINT64*)(lpMsg + 0x78);
	this->m_ui64NextExp = *(UINT64*)(lpMsg + 0x80);
	this->m_iLevel = *(WORD*)(lpMsg + 0x88);
	this->m_ui64PrevExp = *(UINT64*)(lpMsg + 0x90);

	this->SetLevelUpPoint(*(int*)(lpMsg + 0x98));

	*(DWORD*)(*(DWORD*)(MAIN_CHARACTER_ATTRIBUTE)) = *(WORD*)(lpMsg + 0x88);
}

// dump 10D7A050 (C1 41:20)
void CCharacterInfo::GCLevelUpRecv(PMSG_LEVEL_UP_RECV* lpMsg)
{
	if (this->m_ui64NextExp == lpMsg->ui64NextExp)
	{
		return;
	}

	this->m_iLife = lpMsg->iMaxLife;
	this->m_iMaxLife = lpMsg->iMaxLife;
	this->m_iMana = lpMsg->iMaxMana;
	this->m_iMaxMana = lpMsg->iMaxMana;
	this->m_iMaxShield = lpMsg->iMaxShield;
	this->m_iMaxBP = lpMsg->iMaxBP;
	this->m_ui64PrevExp = this->m_ui64NextExp;
	this->m_ui64Exp = lpMsg->ui64Exp;
	this->m_ui64NextExp = lpMsg->ui64NextExp;
	this->m_iLevel = lpMsg->wLevel;

	this->SetLevelUpPoint(lpMsg->iLevelUpPoint);

	*(DWORD*)(*(DWORD*)(MAIN_CHARACTER_ATTRIBUTE)) = lpMsg->wLevel;

	gWindowProc.UpdateTitle(lpMsg->wLevel, this->m_iMasterLevel, this->m_iResets, 0, true);
}

// dump 10D7A1D0 (C1 41:23)
void CCharacterInfo::GCMasterInfoRecv(PMSG_MASTER_INFO_RECV* lpMsg)
{
	void* lpAttribute = *(void**)(MAIN_CHARACTER_ATTRIBUTE);

	((tAttributeSetInt)0x00743A23)(lpAttribute, lpMsg->iMaxLife);
	((tAttributeSetInt)0x00743A46)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iMaxMana);
	((tAttributeSetInt)0x00743A69)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iMaxShield);
	((tAttributeSetInt)0x00743A8C)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iMaxBP);

	this->m_iMasterLevel = lpMsg->sMasterLevel;

	gWindowProc.UpdateTitle(*(int*)(*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)), this->m_iMasterLevel, this->m_iResets, 0, true);

	UINT64 ui64Exp;
	memcpy(&ui64Exp, lpMsg->btMasterExp, sizeof(ui64Exp));
	ui64Exp = _byteswap_uint64(ui64Exp);
	((tAttributeSetExp)0x0074393F)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), static_cast<DWORD>(ui64Exp), static_cast<DWORD>(ui64Exp >> 32));

	UINT64 ui64NextExp;
	memcpy(&ui64NextExp, lpMsg->btMasterNextExp, sizeof(ui64NextExp));
	ui64NextExp = _byteswap_uint64(ui64NextExp);
	((tAttributeSetExp)0x0074396B)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), static_cast<DWORD>(ui64NextExp), static_cast<DWORD>(ui64NextExp >> 32));

	memcpy(&ui64Exp, lpMsg->btMasterExp, sizeof(ui64Exp));
	this->m_ui64Exp = _byteswap_uint64(ui64Exp);
	memcpy(&ui64NextExp, lpMsg->btMasterNextExp, sizeof(ui64NextExp));
	this->m_ui64NextExp = _byteswap_uint64(ui64NextExp);
}

// dump 10D7A2A0 (C1 41:24)
void CCharacterInfo::GCMasterLevelUpRecv(PMSG_MASTER_LEVEL_UP_RECV* lpMsg)
{
	this->m_iLife = lpMsg->iMaxLife;
	this->m_iMaxLife = lpMsg->iMaxLife;
	this->m_iMana = lpMsg->iMaxMana;
	this->m_iMaxMana = lpMsg->iMaxMana;
	this->m_iMaxShield = lpMsg->iMaxShield;
	this->m_iMaxBP = lpMsg->iMaxBP;

	((tAttributeSetInt)0x00743A23)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iMaxLife);
	((tAttributeSetInt)0x00743A46)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iMaxMana);
	((tAttributeSetInt)0x00743A69)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iMaxShield);
	((tAttributeSetInt)0x00743A8C)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iMaxBP);

	this->m_iMasterLevel = lpMsg->sMasterLevel;

	gWindowProc.UpdateTitle(*(int*)(*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)), this->m_iMasterLevel, this->m_iResets, 0, true);
}

// dump 10D79DC0 (C1 FA:90)
void CCharacterInfo::GCLevelUpPointRecv(PMSG_LEVEL_UP_POINT_RECV* lpMsg)
{
	BYTE* lpAttribute = *(BYTE**)(MAIN_CHARACTER_ATTRIBUTE);

	switch (lpMsg->btStatType)
	{
		case 0:
		{
			*(WORD*)(lpAttribute + 400) = lpMsg->wStatValue;
		}
		break;

		case 1:
		{
			*(WORD*)(lpAttribute + 402) = lpMsg->wStatValue;
		}
		break;

		case 2:
		{
			*(WORD*)(lpAttribute + 404) = lpMsg->wStatValue;
			this->m_iMaxLife = lpMsg->iMaxValue;
		}
		break;

		case 3:
		{
			*(WORD*)(lpAttribute + 406) = lpMsg->wStatValue;
			this->m_iMaxMana = lpMsg->iMaxValue;
		}
		break;

		case 4:
		{
			*(WORD*)(lpAttribute + 408) = lpMsg->wStatValue;
		}
		break;
	}

	*(WORD*)(*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE) + 488) = (WORD)lpMsg->iLevelUpPoint;

	this->SetLevelUpPoint(lpMsg->iLevelUpPoint);
}

// dump 10D79E70 (C1 FA:91)
void CCharacterInfo::GCStatsRecv(PMSG_STATS_RECV* lpMsg)
{
	BYTE* lpAttribute = *(BYTE**)(MAIN_CHARACTER_ATTRIBUTE);

	if (lpMsg->btType == 1)
	{
		*(WORD*)(lpAttribute + 414) = lpMsg->wStat[0];
		*(WORD*)(lpAttribute + 416) = lpMsg->wStat[1];
		*(WORD*)(lpAttribute + 418) = lpMsg->wStat[2];
		*(WORD*)(lpAttribute + 420) = lpMsg->wStat[3];
		*(WORD*)(lpAttribute + 426) = lpMsg->wStat[4];
	}
	else
	{
		*(WORD*)(lpAttribute + 400) = lpMsg->wStat[0];
		*(WORD*)(lpAttribute + 402) = lpMsg->wStat[1];
		*(WORD*)(lpAttribute + 404) = lpMsg->wStat[2];
		*(WORD*)(lpAttribute + 406) = lpMsg->wStat[3];
		*(WORD*)(lpAttribute + 408) = lpMsg->wStat[4];
	}

	*(WORD*)(lpAttribute + 488) = (WORD)lpMsg->iLevelUpPoint;

	this->SetLevelUpPoint(lpMsg->iLevelUpPoint);
}

// dump 10D7C9B0 (C1 FA:0B): "SetResetValue" of the Lua UI and the window title
void CCharacterInfo::GCResetCountRecv(PMSG_RESET_COUNT_RECV* lpMsg)
{
	char szResets[12];

	memset(szResets, 0, sizeof(szResets));
	_itoa_s(lpMsg->iResets, szResets, sizeof(szResets), 10);

	void* lpScript = ((tGetUIScript)0x008095B4)(((tGetUIInterface)0x0080E58C)());

	((tLuaCallFormat)g_dwLuaCallFormat)(lpScript, "SetResetValue", "%s", szResets);

	this->m_iResets = lpMsg->iResets;

	gWindowProc.UpdateTitle(*(int*)(*(BYTE**)(MAIN_CHARACTER_ATTRIBUTE)), this->m_iMasterLevel, this->m_iResets, 0, true);
}

// dump 10D77EE0 (C1 2C)
void CCharacterInfo::GCFruitResultRecv(PMSG_FRUIT_RESULT_RECV* lpMsg)
{
	if ((lpMsg->btResult == 3 || lpMsg->btResult == 6) && lpMsg->btFruitType <= 4)
	{
		DWORD dwPoint = static_cast<DWORD>(this->m_iLevelUpPoint) + static_cast<DWORD>(lpMsg->wStatValue);
		int iPoint;
		memcpy(&iPoint, &dwPoint, sizeof(iPoint));
		this->SetLevelUpPoint(iPoint);
	}
}

// dump 10D77980 (C1 50 sent by the main)
void CCharacterInfo::SetPacket50Value(BYTE* lpMsg)
{
	this->m_wPacket50Value = (WORD)((lpMsg[4] << 8) | lpMsg[6]);
}

// dump 10D79D10 (C1 17): the hero is dead
void CCharacterInfo::GCObjectDieRecv(PMSG_OBJECT_DIE_RECV* lpMsg)
{
	if (((lpMsg->btIndexH << 8) | lpMsg->btIndexL) == *(int*)MAIN_HERO_KEY)
	{
		this->m_iLife = 0;
	}
}

// dump 10D79590 (C1 A2): damage of the hero (life / shield not below 0)
void CCharacterInfo::GCDamageRecv(PMSG_DAMAGE_RECV* lpMsg)
{
	if ((((lpMsg->btIndexH & 0x7F) << 8) | lpMsg->btIndexL) != *(int*)MAIN_HERO_KEY)
	{
		return;
	}

	DWORD dwLife = static_cast<DWORD>(this->m_iLife) - static_cast<DWORD>(lpMsg->iDamage);
	this->m_iLife = (dwLife & 0x80000000u) ? 0 : static_cast<int>(dwLife);

	DWORD dwShield = static_cast<DWORD>(this->m_iShield) - static_cast<DWORD>(lpMsg->iShieldDamage);
	this->m_iShield = (dwShield & 0x80000000u) ? 0 : static_cast<int>(dwShield);
}

// dump 10D7A120 (C1 27): max mana / BP (also to the attribute of the main) or current mana / BP
void CCharacterInfo::GCManaRecv(PMSG_MANA_RECV* lpMsg)
{
	if (lpMsg->btType == 0xFE)
	{
		BYTE* lpAttribute = *(BYTE**)MAIN_CHARACTER_ATTRIBUTE;

		BYTE btMaster = static_cast<BYTE>(((tClassCheck)MAIN_CLASS_IS_MASTER)(*(int*)(lpAttribute + 0x188)));
		lpAttribute = *(BYTE**)(MAIN_CHARACTER_ATTRIBUTE);

		if (btMaster == 1)
		{
			((tAttributeSetInt)0x00743A46)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iMana);
			((tAttributeSetInt)0x00743A8C)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iBP);
		}
		else
		{
			*(int*)(lpAttribute + 0x74) = lpMsg->iMana;
			*(int*)(*(BYTE**)MAIN_CHARACTER_ATTRIBUTE + 0x84) = lpMsg->iBP;
		}

		this->m_iMaxMana = lpMsg->iMana;
		this->m_iMaxBP = lpMsg->iBP;
		return;
	}

	if (lpMsg->btType == 0xFF)
	{
		this->m_iMana = lpMsg->iMana;
		this->m_iBP = lpMsg->iBP;
	}
}

// dump 10D7A4A0 (C1 DF): max life / shield (also to the attribute of the main) or current life / shield
void CCharacterInfo::GCLifeRecv(PMSG_LIFE_RECV* lpMsg)
{
	if (lpMsg->btType == 0xFE)
	{
		BYTE* lpAttribute = *(BYTE**)MAIN_CHARACTER_ATTRIBUTE;

		BYTE btMaster = static_cast<BYTE>(((tClassCheck)MAIN_CLASS_IS_MASTER)(*(int*)(lpAttribute + 0x188)));
		lpAttribute = *(BYTE**)(MAIN_CHARACTER_ATTRIBUTE);

		if (btMaster == 1)
		{
			((tAttributeSetInt)0x00743A23)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iLife);
			((tAttributeSetInt)0x00743A69)(*(void**)(MAIN_CHARACTER_ATTRIBUTE), lpMsg->iShield);
		}
		else
		{
			*(int*)(lpAttribute + 0x70) = lpMsg->iLife;
			*(int*)(*(BYTE**)MAIN_CHARACTER_ATTRIBUTE + 0x7C) = lpMsg->iShield;
		}

		this->m_iMaxLife = lpMsg->iLife;
		this->m_iMaxShield = lpMsg->iShield;
		return;
	}

	if (lpMsg->btType == 0xFF)
	{
		this->m_iLife = lpMsg->iLife;
		this->m_iShield = lpMsg->iShield;
	}
}

// dump 10D79FC0 (C1 41:50): one level up point used, the new max values (at least 1)
void CCharacterInfo::GCStatPointResultRecv(PMSG_STAT_POINT_RESULT_RECV* lpMsg)
{
	if ((lpMsg->btResult & 0x10) == 0)
	{
		return;
	}

	DWORD dwPoint = static_cast<DWORD>(this->m_iLevelUpPoint) - 1u;
	int iPoint;
	memcpy(&iPoint, &dwPoint, sizeof(iPoint));
	this->SetLevelUpPoint(iPoint);

	if (this->m_iLevelUpPoint < 0)
	{
		this->SetLevelUpPoint(0);
	}

	if ((lpMsg->btResult & 0x0F) == 2)
	{
		this->m_iMaxLife = (lpMsg->iMaxValue < 1) ? 1 : lpMsg->iMaxValue;
	}
	else if ((lpMsg->btResult & 0x0F) == 3)
	{
		this->m_iMaxMana = (lpMsg->iMaxValue < 1) ? 1 : lpMsg->iMaxValue;
	}

	this->m_iMaxShield = (lpMsg->iMaxShield < 1) ? 1 : lpMsg->iMaxShield;
	this->m_iMaxBP = (lpMsg->iMaxBP < 1) ? 1 : lpMsg->iMaxBP;
}

// dump 10D796C0 (C1 41:51): values of the regen
void CCharacterInfo::GCRegenRecv(PMSG_REGEN_RECV* lpMsg)
{
	this->m_iLife = lpMsg->iLife;
	this->m_iMana = lpMsg->iMana;
	this->m_iShield = lpMsg->iShield;
	this->m_iBP = lpMsg->iBP;
	UINT64 ui64Exp;
	memcpy(&ui64Exp, lpMsg->btExp, sizeof(ui64Exp));
	this->m_ui64Exp = _byteswap_uint64(ui64Exp);
}

// dump 10D1B330 (C1 FA:A2 10D7C0C0, byte +4): value of the listed skills in the table (0, or 2..15)
void CCharacterInfo::SetSkillListValue(BYTE btValue)
{
	if (btValue > 0x0F)
	{
		btValue = 0x0F;
	}
	else if (btValue != 0 && btValue < 2)
	{
		btValue = 2;
	}

	for (int n = 0; n < CHARACTERINFO_SKILL_LIST; n++)
	{
		this->m_btSkillTable[g_wCharacterInfoSkill[n]] = btValue;
	}
}

// dump 10D79F70 (C1 9C): experience gained (4 bytes big endian)
void CCharacterInfo::GCExpRecv(PMSG_EXP_RECV* lpMsg)
{
	DWORD dwExp;
	memcpy(&dwExp, lpMsg->btExp, sizeof(dwExp));
	this->m_ui64Exp += _byteswap_ulong(dwExp);
}
