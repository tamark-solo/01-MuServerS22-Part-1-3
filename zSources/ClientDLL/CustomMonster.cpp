//////////////////////////////////////////////////////////////////////
// CustomMonster.cpp
#include "stdafx.h"
#include "CustomMonster.h"
#include "LuaGameScript.h"
#include "HookManager.h"
#include "MuCrypto.h"
#include "..\Library\Pugixml\src\pugixml.hpp"

CCustomMonster gCustomMonster;

static DWORD g_dwObjectLevelNext = MAIN_OBJECT_LEVEL_NEXT;
static DWORD g_dwCreateMonsterNext = MAIN_CREATE_MONSTER_NEXT;
static DWORD g_dwCreateMonsterDone = MAIN_CREATE_MONSTER_DONE;
static DWORD g_dwCreateMonsterEax = 0xFFFFFFFF;	// dump 10EDF844
static DWORD g_dwAttackActionNext = MAIN_ATTACK_ACTION_NEXT;
static DWORD g_dwAttackActionDone = MAIN_ATTACK_ACTION_DONE;
static DWORD g_dwAttackActionObj = 0;			// dump 10F92B8C
static int g_iAttackAction = -1;				// dump 10EDF850
static DWORD g_dwSetActionNext = MAIN_SET_ACTION_NEXT;
static DWORD g_dwSkillAttackNext = 0x011828DC;
static DWORD g_dwMonsterRenderNext = 0x01143060;
static DWORD g_dwMonsterRenderDone = 0x0115859C;
static int g_iSkillAttackType = -1;
static int g_iMonsterRendered = 0;


// dump 10E85B80: render flags of the main by name (Render Flags of CustomMonster.xdc)
static const CUSTOMMONSTER_RENDER_FLAG g_RenderFlag[] =
{
	{ "COLOR", 0x01 }, { "TEXTURE", 0x02 }, { "CHROME", 0x04 }, { "METAL", 0x08 }, { "LIGHTMAP", 0x10 }, { "SHADOWMAP", 0x20 },
	{ "BRIGHT", 0x40 }, { "DARK", 0x80 }, { "EXTRA", 0x100 }, { "CHROME2", 0x200 }, { "WAVE", 0x400 }, { "CHROME3", 0x800 },
	{ "CHROME4", 0x1000 }, { "NODEPTH", 0x2000 }, { "CHROME5", 0x4000 }, { "OIL", 0x8000 }, { "CHROME6", 0x10000 },
	{ "CHROME7", 0x20000 }, { "DOPPELGANGER", 0x40000 }, { "CHROME8", 0x80000 }, { "CHROME9", 0x100000 },
	{ "HEIGHT_CLIP", 0x200000 }, { "MULTIPLY", 0x400000 }, { NULL, 0 },
};

static const int g_AttackAction[5] = { 3, 4, 8, 9, 11 };	// dump 10E85B60: Attack1..Attack5 of AttackRate A1..A5

// dump 10D2C870: the original 0x9ECE23 (its prologue, then jmp to 0x9ECE29)
static int __declspec(naked) __fastcall CallObjectLevel(void* lpThis, void* lpEdx, BYTE* lpObj)
{
	__asm
	{
		PUSH EBP;
		MOV EBP, ESP;
		SUB ESP, 0x18;
		JMP DWORD PTR DS:[g_dwObjectLevelNext];
	}
}

static void* __stdcall CreateMonsterProc(int iType, int iKey, int iX, int iY, int iAngle)
{
	return gCustomMonster.CreateMonster(iType, iKey, iX, iY, iAngle);
}

static int __stdcall GetAttackActionProc(BYTE* lpObj)
{
	return gCustomMonster.GetAttackAction(lpObj);
}

// dump 10D2C580
static void __cdecl PlayActionSoundProc(BYTE* lpObj, int iAction)
{
	gCustomMonster.PlayActionSound(lpObj, iAction);
}

// dump 10D2AAB0 (jmp at 0x113ADC3): type [ebp + 8], x / y bytes [ebp + 0xC] / [ebp + 0x10], key [ebp + 0x14]; a custom
// monster goes to the end of the creation with its object in [ebp - 0x1754], the others repeat the replaced
// mov [ebp - 0x175C], eax / cmp [ebp - 0x175C], 0x22C
static void __declspec(naked) CreateMonsterHook()
{
	__asm
	{
		MOV g_dwCreateMonsterEax, EAX;
		PUSH 0;
		MOVZX EDX, BYTE PTR SS:[EBP + 0x10];
		PUSH EDX;
		MOVZX EDX, BYTE PTR SS:[EBP + 0xC];
		PUSH EDX;
		PUSH DWORD PTR SS:[EBP + 0x14];
		PUSH DWORD PTR SS:[EBP + 8];
		CALL CreateMonsterProc;
		TEST EAX, EAX;
		JNE CUSTOM;
		MOV EDX, g_dwCreateMonsterEax;
		MOV DWORD PTR SS:[EBP - 0x1714], EDX;
		CMP DWORD PTR SS:[EBP - 0x1714], 0x22C;
		JMP DWORD PTR DS:[g_dwCreateMonsterNext];
	CUSTOM:
		MOV DWORD PTR SS:[EBP - 0x170C], EAX;
		JMP DWORD PTR DS:[g_dwCreateMonsterDone];
	}
}

// dump 10D2AB50 (jmp at 0x114FD93): object [ebp + 8]; a custom attack action goes through 0x106911D, the others repeat
// the replaced mov eax, [ebp + 8] / movzx eax, byte [eax + 0x30]
static void __declspec(naked) AttackActionHook()
{
	__asm
	{
		PUSHAD;
		MOV EDX, DWORD PTR SS:[EBP + 8];
		MOV g_dwAttackActionObj, EDX;
		PUSH EDX;
		CALL GetAttackActionProc;
		MOV g_iAttackAction, EAX;
		CMP g_iAttackAction, 0;
		JL RESTORE;
		PUSH g_iAttackAction;
		MOV EDX, g_dwAttackActionObj;
		ADD EDX, 0x325C;
		PUSH EDX;
		MOV EAX, MAIN_SET_ACTION;
		CALL EAX;
		ADD ESP, 8;
	RESTORE:
		POPAD;
		CMP g_iAttackAction, 0;
		JL ORIGINAL;
		JMP DWORD PTR DS:[g_dwAttackActionDone];
	ORIGINAL:
		MOV EAX, DWORD PTR SS:[EBP + 8];
		MOVZX EAX, BYTE PTR DS:[EAX + 0x30];
		JMP DWORD PTR DS:[g_dwAttackActionNext];
	}
}

// dump 10D2AC20 (jmp at 0x1069183): the replaced mov eax, [ebp + 8] / xorps xmm0, xmm0 / movss [eax + 0xD0], xmm0, then
// the sound of the action [ebp + 0xC]
static void __declspec(naked) SetActionHook()
{
	__asm
	{
		MOV EAX, DWORD PTR SS:[EBP + 8];
		XORPS XMM0, XMM0;
		MOVSS DWORD PTR DS:[EAX + 0xD0], XMM0;
		PUSH DWORD PTR SS:[EBP + 0xC];
		PUSH EAX;
		CALL PlayActionSoundProc;
		ADD ESP, 8;
		JMP DWORD PTR DS:[g_dwSetActionNext];
	}
}

// Local C++ adapter for native sub_10D2ACB0's two-argument cdecl hook.
static void __cdecl SetCharacterTypeProc(BYTE* lpCharacter, int iType)
{
	gCustomMonster.SetCharacterType(lpCharacter, iType);
}

// Local stdcall adapter for native sub_10D2C010, called by2AA80.
static int __stdcall GetSkillAttackTypeProc(BYTE* lpCharacter)
{
	return gCustomMonster.GetSkillAttackType(lpCharacter);
}

// S22 IGC_dump.dll sub_10D2AA80: preserve original registers, replace only
// EAX's selected attack type, and resume the main at115DAAA.
static void __declspec(naked) MonsterSkillAttackHook()
{
	__asm
	{
		PUSHAD;
		PUSH DWORD PTR SS:[EBP + 8];
		CALL GetSkillAttackTypeProc;
		MOV g_iSkillAttackType, EAX;
		POPAD;
		MOV EAX, g_iSkillAttackType;
		JMP DWORD PTR DS:[g_dwSkillAttackNext];
	}
}

// Local bridge for native sub_10D2C1A0; return a full int for the naked
// original CMP EAX,1, rather than an indeterminate high part of a bool.
static int __stdcall RenderMonsterProc(BYTE* lpCharacter, BYTE* lpObject)
{
	return gCustomMonster.RenderMonster(lpCharacter, lpObject) ? 1 : 0;
}

// S22 IGC_dump.dll sub_10D2ABC0: custom renderer owns the draw on true;
// otherwise restore the displaced signed monster-type read and normal path.
static void __declspec(naked) MonsterRenderHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP + 0xC];
		PUSH DWORD PTR SS:[EBP + 8];
		CALL RenderMonsterProc;
		MOV g_iMonsterRendered, EAX;
		CMP g_iMonsterRendered, 1;
		JNE ORIGINAL;
		JMP DWORD PTR DS:[g_dwMonsterRenderDone];
	ORIGINAL:
		MOV EAX, DWORD PTR SS:[EBP + 8];
		MOVSX EAX, WORD PTR DS:[EAX + 0x14E];
		JMP DWORD PTR DS:[g_dwMonsterRenderNext];
	}
}

// dump 10D14970
CCustomMonster::CCustomMonster()
{
	memset(this->m_SkillTargets, 0, sizeof(this->m_SkillTargets));
	this->m_iNextSkillTargets = 0;

	for (int i = 0; i < CUSTOMMONSTER_MAX_SOUND; i++)
	{
		this->m_Sound[i].Index = -1;
		memset(this->m_Sound[i].File, 0, sizeof(this->m_Sound[i].File));
	}

	memset(this->m_szSoundPath, 0, sizeof(this->m_szSoundPath));
}

// dump 10D2B430
void CCustomMonster::Init()
{
	SetOp(MAIN_OBJECT_LEVEL, ASM_JMP, (DWORD)&CCustomMonster::GetObjectLevel);

	if (this->Load() == false)
	{
		return;
	}

	// dump 10D2A890 (tail jmp of 10D2B430)
	SetOp(MAIN_CREATE_MONSTER_HOOK, ASM_JMP, (DWORD)&CreateMonsterHook);
	const DWORD TypeCalls[18] =
	{
		0x0115F86B, 0x0115F8B0, 0x0115F8F5, 0x0115F93A, 0x0115F97F, 0x0115F9C4,
		0x0115FA09, 0x0115FA4E, 0x0115FA93, 0x0115FADC, 0x0115FB27, 0x0115FB70,
		0x0115FBB5, 0x0115FBFA, 0x0115FC43, 0x0115FC8C, 0x0115FE00, 0x0116DAEB,
	};

	for (int i = 0; i < 18; i++)
	{
		SetOp(TypeCalls[i], ASM_CALL, reinterpret_cast<DWORD>(&SetCharacterTypeProc));
	}

	SetOp(0x011828D2, ASM_JMP, reinterpret_cast<DWORD>(&MonsterSkillAttackHook));
	SetOp(0x01143056, ASM_JMP, reinterpret_cast<DWORD>(&MonsterRenderHook));
	SetOp(MAIN_ATTACK_ACTION_HOOK, ASM_JMP, (DWORD)&AttackActionHook);
	SetOp(MAIN_SET_ACTION_HOOK, ASM_JMP, (DWORD)&SetActionHook);
	SetByte(MAIN_CUSTOMMONSTER_BYTE, 15);
}

// dump 10D2B460: .\Data\Local\CustomMonster.xdc through ReadEncryptedFile (10D6F090); a file that does not open turns the
// custom monsters off (false), one that pugixml does not load (parse_default, encoding_auto) ends the client
bool CCustomMonster::Load()
{
	std::vector<BYTE> vtData;

	if (ReadEncryptedFile(CUSTOMMONSTER_FILE, vtData) == false)
	{
		return false;
	}

	pugi::xml_document Document;
	pugi::xml_parse_result Result = Document.load_buffer(vtData.data(), vtData.size(), pugi::parse_default, pugi::encoding_auto);

	if (Result.status != pugi::status_ok)
	{
		MessageBoxA(NULL, "CustomMonster.xdc file corrupted", "Error", MB_ICONERROR);	// dump 10D2B5CA
		ExitProcess(0);
	}

	pugi::xml_node Monsters = Document.child("Monsters");
	pugi::xml_node SoundList = Monsters.child("SoundList");

	strncpy(this->m_szSoundPath, SoundList.attribute("Path").as_string(CUSTOMMONSTER_SOUND_PATH), sizeof(this->m_szSoundPath) - 1);

	for (pugi::xml_node Sound = SoundList.child("Sound"); Sound; Sound = Sound.next_sibling("Sound"))
	{
		unsigned int iID = Sound.attribute("ID").as_int(0);

		if (iID < CUSTOMMONSTER_MAX_SOUND)
		{
			this->m_Sound[iID].Index = iID + CUSTOMMONSTER_SOUND_BASE;
			strncpy(this->m_Sound[iID].File, Sound.attribute("File").as_string(""), sizeof(this->m_Sound[iID].File) - 1);
		}
	}

	pugi::xml_node Setting = Monsters.child("Setting");

	for (pugi::xml_node Monster = Setting.child("Monster"); Monster; Monster = Monster.next_sibling("Monster"))
	{
		// dump 10D2B750: the defaults of the entry
		CUSTOMMONSTER_INFO Info;
		memset(&Info, 0, sizeof(Info));

		for (int i = 0; i < 10; i++)
		{
			Info.Sound[i] = -1;
			Info.SoundAction[i] = -1;
		}

		Info.Weapon[0] = -1;
		Info.Weapon[1] = -1;

		Info.ID = Monster.attribute("ID").as_int(0);
		Info.NPC = Monster.attribute("NPC").as_bool(false);

		pugi::xml_node Model = Monster.child("Model");

		strncpy(Info.ModelPath, Model.attribute("Path").as_string(""), sizeof(Info.ModelPath) - 1);
		strncpy(Info.ModelFile, Model.attribute("File").as_string(""), sizeof(Info.ModelFile) - 1);
		Info.Scale = Model.attribute("Scale").as_float(1.0f);
		Info.HiddenMesh = Model.attribute("HiddenMesh").as_int(-1);
		Info.BlendMesh = Model.attribute("BlendMesh").as_int(-1);
		Info.MoveSpeed = Model.attribute("MoveSpeed").as_int(0);

		// dump 10D2B990: Slot 0 / 1, item Cat 0..20 and Index 0..511 or -1
		for (pugi::xml_node Weapon = Monster.child("Weapon"); Weapon; Weapon = Weapon.next_sibling("Weapon"))
		{
			unsigned int iSlot = Weapon.attribute("Slot").as_int(-1);

			if (iSlot > 1)
			{
				continue;
			}

			unsigned int iCat = Weapon.attribute("Cat").as_int(-1);
			unsigned int iIndex = Weapon.attribute("Index").as_int(-1);

			Info.Weapon[iSlot] = (iCat <= 20 && iIndex <= 0x1FF) ? (int)(iCat * 512 + iIndex + 0xAED) : -1;
		}

		char szName[32];
		pugi::xml_node AnimSpeed = Monster.child("AnimSpeed");

		for (int i = 0; i < 10; i++)
		{
			sprintf_s(szName, "A%d", i + 1);
			Info.AnimSpeed[i] = AnimSpeed.attribute(szName).as_float(0.25f);
		}

		pugi::xml_node AttackRate = Monster.child("AttackRate");

		for (int i = 0; i < 5; i++)
		{
			sprintf_s(szName, "A%d", i + 1);
			Info.AttackRate[i] = AttackRate.attribute(szName).as_int(0);
		}

		pugi::xml_node Glow = Monster.child("Glow");

		Info.GlowPower = Glow.attribute("Power").as_float(1.0f);
		Info.Luminosity = Glow.attribute("Luminosity").as_bool(false);

		int iColor[3];
		iColor[0] = Glow.attribute("ColorR").as_int(-1);
		iColor[1] = Glow.attribute("ColorG").as_int(-1);
		iColor[2] = Glow.attribute("ColorB").as_int(-1);

		for (int i = 0; i < 3; i++)
		{
			if ((static_cast<unsigned int>(iColor[i]) + 1u) > 0x100u)
			{
				// dump 10D2BE6A
				char szText[0x80] = { 0 };
				sprintf_s(szText, "Invalid color (%d) setting for monster id: %d. Valid color range is 0-255", iColor[i], Info.ID);
				MessageBoxA(NULL, szText, "Setting Error", MB_ICONERROR);
				ExitProcess(0);
			}
		}

		Info.GlowColor[0] = (float)iColor[0] / 255.0f;
		Info.GlowColor[1] = (float)iColor[1] / 255.0f;
		Info.GlowColor[2] = (float)iColor[2] / 255.0f;

		// dump 10D2BCA5: CHROME | BRIGHT with a glow colour, TEXTURE without one
		Info.RenderFlags = CCustomMonster::ParseRenderFlags(Monster.child("Render").attribute("Flags").as_string(""), (Info.GlowColor[0] >= 0.0f) ? 0x44 : 0x02);

		pugi::xml_node Sound = Monster.child("Sound");
		pugi::xml_node SoundAction = Monster.child("SoundAction");

		for (int i = 0; i < 10; i++)
		{
			sprintf_s(szName, "S%d", i + 1);

			int iSound = Sound.attribute(szName).as_int(-1);

			Info.Sound[i] = -1;

			if (iSound > -1)
			{
				DWORD dwSound = static_cast<DWORD>(iSound) + CUSTOMMONSTER_SLOT_BASE;

				memcpy(&Info.Sound[i], &dwSound, sizeof(Info.Sound[i]));
			}
			Info.SoundAction[i] = SoundAction.attribute(szName).as_int(-1);

			if (Info.SoundAction[i] >= 0)
			{
				Info.UseSoundAction = true;
			}
		}

		this->m_LoadedInfo[Info.ID] = Info;	// dump 10D2BDDD
	}

	return true;
}

// dump 10D2A710 (VM): C3 FA:AA with [Lua] LuaCustomMapEnable copies the loaded monsters to the map the hooks read
// (10D2A6F0 -> list assign 10D2C880), without it clears that map (10D2CB00)
void CCustomMonster::SetEnable(bool bEnable)
{
	if (bEnable != false)
	{
		this->m_MonsterInfo = this->m_LoadedInfo;
	}
	else
	{
		this->m_MonsterInfo.clear();
	}
}

// dump 10D2A7D0: the entry of a type > 988 in the map +0x04
CUSTOMMONSTER_INFO* CCustomMonster::GetInfo(int iType)
{
	if (iType < CUSTOMMONSTER_MIN_TYPE)
	{
		return NULL;
	}

	std::unordered_map<int, CUSTOMMONSTER_INFO>::iterator it = this->m_MonsterInfo.find(iType);

	if (it == this->m_MonsterInfo.end())
	{
		return NULL;
	}

	return &it->second;
}

// dump 10D2A790
int CCustomMonster::GetModelIndex(int iType)
{
	if ((static_cast<unsigned int>(iType) - CUSTOMMONSTER_MIN_TYPE) > (unsigned int)(CUSTOMMONSTER_MAX_TYPE - CUSTOMMONSTER_MIN_TYPE))
	{
		return -1;
	}

	return iType + CUSTOMMONSTER_MODEL_BASE;
}

// dump 10D2A7B0
int CCustomMonster::GetModelType(int iModel)
{
	if ((static_cast<unsigned int>(iModel) - CUSTOMMONSTER_MIN_TYPE - CUSTOMMONSTER_MODEL_BASE) > (unsigned int)(CUSTOMMONSTER_MAX_TYPE - CUSTOMMONSTER_MIN_TYPE))
	{
		return -1;
	}

	return iModel - CUSTOMMONSTER_MODEL_BASE;
}

// dump 10D2C6F0: names separated by "| \t\r\n" (strtok, 255 characters), compared without case; nothing recognised or no
// text gives the default
int CCustomMonster::ParseRenderFlags(const char* lpszFlags, int iDefault)
{
	if (lpszFlags == NULL || lpszFlags[0] == 0)
	{
		return iDefault;
	}

	char szText[0x100] = { 0 };
	strncpy(szText, lpszFlags, sizeof(szText) - 1);

	int iFlags = 0;

	for (char* lpToken = strtok(szText, "| \t\r\n"); lpToken != NULL; lpToken = strtok(NULL, "| \t\r\n"))
	{
		for (int i = 0; g_RenderFlag[i].Name != NULL; i++)
		{
			if (_stricmp(lpToken, g_RenderFlag[i].Name) == 0)
			{
				iFlags |= g_RenderFlag[i].Flag;
				break;
			}
		}
	}

	return (iFlags != 0) ? iFlags : iDefault;
}

// dump 10D2C040: a custom monster type takes its model (10D2C5A0) and is created by the main as a character of that model
void* CCustomMonster::CreateMonster(int iType, int iKey, int iX, int iY, int iAngle)
{
	if (iType < CUSTOMMONSTER_MIN_TYPE)
	{
		return NULL;
	}

	CUSTOMMONSTER_INFO* lpInfo = this->GetInfo(iType);

	if (lpInfo == NULL)
	{
		return NULL;
	}

	int iModel = CCustomMonster::GetModelIndex(iType);

	if (iModel < 0)
	{
		return NULL;
	}

	this->LoadModel(iModel, lpInfo);

	return ((void*(__cdecl*)(int, int, int, int, float))MAIN_CREATE_CHARACTER)(iKey, iModel, iX, iY, (float)iAngle);
}

// dump 10D2C5A0: a model not loaded yet (no action, no mesh) is loaded from Model Path / File, its textures from the path
// after "Data\" (Path + 5, as the dump), then its sounds and the play speed of its actions
void CCustomMonster::LoadModel(int iModel, CUSTOMMONSTER_INFO* lpInfo)
{
	void* lpModels = ((void*(__cdecl*)())MAIN_GET_MODELS)();
	BYTE* lpModel = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_MODEL)(lpModels, iModel);

	if (lpModel == NULL || *(short*)(lpModel + 0x26) > 0 || *(short*)(lpModel + 0x24) > 0)
	{
		return;
	}

	((void(__cdecl*)(int, char*, char*, int))MAIN_ACCESS_MODEL)(iModel, lpInfo->ModelPath, lpInfo->ModelFile, -1);

	if (*(short*)(lpModel + 0x24) == 0)
	{
		return;
	}

	((void(__cdecl*)(int, char*, int, int))MAIN_OPEN_TEXTURE)(iModel, lpInfo->ModelPath + 5, GL_REPEAT, GL_NEAREST);

	this->LoadSounds(lpInfo->Sound);

	typedef void(__cdecl* SET_MODEL_SOUNDS)(int, int, int, int, int, int, int, int, int, int, int);

	if (lpInfo->UseSoundAction != false)
	{
		((SET_MODEL_SOUNDS)MAIN_SET_MODEL_SOUNDS)(iModel, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1);
	}
	else
	{
		// dump 10D2C649: an empty slot of the pairs S1 / S2 and S3 / S4 repeats the other one
		int* lpSound = lpInfo->Sound;

		((SET_MODEL_SOUNDS)MAIN_SET_MODEL_SOUNDS)(iModel, (lpSound[0] < 0) ? lpSound[1] : lpSound[0], (lpSound[1] < 0) ? lpSound[0] : lpSound[1],
			(lpSound[2] < 0) ? lpSound[3] : lpSound[2], (lpSound[3] < 0) ? lpSound[2] : lpSound[3], lpSound[4], lpSound[5], lpSound[6],
			lpSound[7], lpSound[8], lpSound[9]);
	}

	for (int i = 0; i < *(short*)(lpModel + 0x26); i++)
	{
		BYTE* lpAction = *(BYTE**)(lpModel + 0x30);
		*(float*)(lpAction + i * 0x10 + 4) = (i < 10) ? lpInfo->AnimSpeed[i] : 0.25f;
	}
}

// dump 10D2BEF0: the wave of each slot with a SoundList entry, SoundList Path + File
void CCustomMonster::LoadSounds(int* lpSound)
{
	for (int i = 0; i < 10; i++)
	{
		if ((DWORD)lpSound[i] > 0x7FFFFFFE)
		{
			continue;
		}

		unsigned int iID = lpSound[i] - CUSTOMMONSTER_SLOT_BASE;

		if (iID >= CUSTOMMONSTER_MAX_SOUND)
		{
			continue;
		}

		std::string File(this->m_szSoundPath);
		File.append(this->m_Sound[iID].File, strlen(this->m_Sound[iID].File));

		((void(__cdecl*)(int, const std::string&))MAIN_LOAD_WAVE)(this->m_Sound[iID].Index, File);
	}
}

// dump 10D2C7F0: an attack action by the weights AttackRate A1..A5 (sum up to 0x7FFF), -1 without weights
int CCustomMonster::GetAttackAction(BYTE* lpObj)
{
	if (lpObj == NULL)
	{
		return -1;
	}

	CUSTOMMONSTER_INFO* lpInfo = this->GetInfo(*(short*)(lpObj + 0x14E));

	if (lpInfo == NULL)
	{
		return -1;
	}

	// Native ADD/SUB32 wrap; JS tests the sign bit even when overflow is set.
	DWORD dwTotal = static_cast<DWORD>(lpInfo->AttackRate[4])
		+ static_cast<DWORD>(lpInfo->AttackRate[3])
		+ static_cast<DWORD>(lpInfo->AttackRate[2])
		+ static_cast<DWORD>(lpInfo->AttackRate[1])
		+ static_cast<DWORD>(lpInfo->AttackRate[0]);

	if (dwTotal == 0 || (dwTotal & 0x80000000u) != 0)
	{
		return -1;
	}

	int iTotal = (dwTotal > 0x7FFFu) ? 0x7FFF : static_cast<int>(dwTotal);
	DWORD dwRate = static_cast<DWORD>(rand() % iTotal);

	for (int i = 0; i < 5; i++)
	{
		dwRate -= static_cast<DWORD>(lpInfo->AttackRate[i]);

		if ((dwRate & 0x80000000u) != 0)
		{
			return g_AttackAction[i];
		}
	}

	return -1;
}

// dump 10D2C3F0: with SoundAction a random slot of the action (and with a sound) plays on the object
void CCustomMonster::PlayActionSound(BYTE* lpObj, int iAction)
{
	int iType = CCustomMonster::GetModelType(*(int*)(lpObj + 0x5C));

	if (iType < 0)
	{
		return;
	}

	CUSTOMMONSTER_INFO* lpInfo = this->GetInfo(iType);

	if (lpInfo == NULL || lpInfo->UseSoundAction == false)
	{
		return;
	}

	int iSlot[10];
	int iCount = 0;

	for (int i = 0; i < 10; i++)
	{
		if (lpInfo->SoundAction[i] == iAction && lpInfo->Sound[i] >= 0)
		{
			iSlot[iCount++] = i;
		}
	}

	if (iCount == 0)
	{
		return;
	}

	DWORD dwSound = static_cast<DWORD>(lpInfo->Sound[iSlot[rand() % iCount]]) + CUSTOMMONSTER_PLAY_BASE;
	int iSound;

	memcpy(&iSound, &dwSound, sizeof(iSound));

	((void(__cdecl*)(int, BYTE*, int))MAIN_PLAY_SOUND)(iSound, lpObj, 0);
}

// dump 10D2AC50: kind 1 objects with a type (not 625 / 626, which the main handles) and a level at +0x160 add
// +0x160 - this +0x24 to the level of the main
int __fastcall CCustomMonster::GetObjectLevel(void* lpThis, void* lpEdx, BYTE* lpObj)
{
	int iLevel = CallObjectLevel(lpThis, lpEdx, lpObj);

	if (lpObj == NULL || lpObj[0x0E] == 0 || lpObj[0x3297] != 1)
	{
		return iLevel;
	}

	short sType = *(short*)(lpObj + 0x14E);

	if (sType < 0 || sType == CUSTOMMONSTER_TYPE_EXCLUDE1 || sType == CUSTOMMONSTER_TYPE_EXCLUDE2)
	{
		return iLevel;
	}

	WORD wLevel = *(WORD*)(lpObj + 0x160);

	if (wLevel == 0)
	{
		return iLevel;
	}

	DWORD dwLevel = static_cast<DWORD>(iLevel) + static_cast<DWORD>(wLevel) - static_cast<DWORD>(*(int*)((BYTE*)lpThis + 0x24));
	int iResult;
	memcpy(&iResult, &dwLevel, sizeof(iResult));
	return iResult;
}

// S22 IGC_dump.dll sub_10D2C0B0, lookup sub_10D2A750: retain up to10
// actual target slots for an active custom monster's character key. Local
// correction: reject a truncated prefix/list before accessing packet memory.
void CCustomMonster::SetSkillTargets(const PMSG_SKILL_TARGET_LIST* lpMsg, int iSize)
{
	if (iSize < sizeof(PMSG_SKILL_TARGET_LIST))
	{
		return;
	}

	BYTE* lpCharacter = NULL;

	for (int i = 0; i < 400; i++)
	{
		void* lpMachine = ((void*(__cdecl*)())MAIN_GET_CHARACTER_MACHINE)();
		BYTE* lpCandidate = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_CHARACTER)(lpMachine, i);

		if (lpCandidate != NULL && *(WORD*)(lpCandidate + 0x46) == lpMsg->wIndex)
		{
			lpCharacter = lpCandidate;
			break;
		}
	}

	if (lpCharacter == NULL || this->GetInfo(*(short*)(lpCharacter + 0x14E)) == NULL || lpMsg->wCount == 0)
	{
		return;
	}

	int iCount = (lpMsg->wCount > 10) ? 10 : lpMsg->wCount;

	if (iSize < static_cast<int>(sizeof(PMSG_SKILL_TARGET_LIST)) + iCount * static_cast<int>(sizeof(WORD)))
	{
		return;
	}

	CUSTOMMONSTER_SKILL_TARGETS* lpTargets = NULL;

	for (int i = 0; i < 8; i++)
	{
		if (this->m_SkillTargets[i].iCount > 0 && this->m_SkillTargets[i].wIndex == lpMsg->wIndex)
		{
			lpTargets = &this->m_SkillTargets[i];
			break;
		}
	}

	if (lpTargets == NULL)
	{
		lpTargets = &this->m_SkillTargets[this->m_iNextSkillTargets];
		this->m_iNextSkillTargets = (this->m_iNextSkillTargets + 1) % 8;
	}

	lpTargets->wIndex = lpMsg->wIndex;
	lpTargets->wSkill = lpMsg->wSkill;
	lpTargets->iCount = iCount;
	lpTargets->iCursor = 0;

	memcpy(lpTargets->Target, reinterpret_cast<const BYTE*>(lpMsg) + sizeof(PMSG_SKILL_TARGET_LIST), iCount * sizeof(WORD));
}

// S22 IGC_dump.dll sub_10D2A830: consume only a sequence matching both
// character key and skill, cycle in reception order; WORD(-1) means none.
WORD CCustomMonster::GetSkillTarget(WORD wIndex, WORD wSkill)
{
	for (int i = 0; i < 8; i++)
	{
		CUSTOMMONSTER_SKILL_TARGETS* lpTargets = &this->m_SkillTargets[i];

		if (lpTargets->iCount > 0 && lpTargets->wIndex == wIndex && lpTargets->wSkill == wSkill)
		{
			WORD wTarget = lpTargets->Target[lpTargets->iCursor % lpTargets->iCount];

			lpTargets->iCursor = (lpTargets->iCursor + 1) % lpTargets->iCount;
			return wTarget;
		}
	}

	return static_cast<WORD>(-1);
}

// S22 IGC_dump.dll sub_10D2ACB0: original types retain main1176D09's
// complete kind/name initialization. The custom branch reproduces its common
// prefix through the same main metadata owner, then applies only configured
// custom fields and Monster.OnCreate; it skips the original-type switch.
void CCustomMonster::SetCharacterType(BYTE* lpCharacter, int iType)
{
	if (lpCharacter == NULL)
	{
		return;
	}

	CUSTOMMONSTER_INFO* lpInfo = this->GetInfo(iType);

	if (lpInfo == NULL)
	{
		((void(__cdecl*)(BYTE*, int))MAIN_SET_MONSTER_TYPE)(lpCharacter, iType);
		return;
	}

	void* lpData = reinterpret_cast<void*>(MAIN_MONSTER_DATA);
	const char* lpszName = ((const char*(__thiscall*)(void*, int))MAIN_MONSTER_NAME)(lpData, iType);

	if (lpszName != NULL)
	{
		((void(__thiscall*)(BYTE*, const char*))MAIN_SET_CHARACTER_NAME)(lpCharacter, lpszName);
	}

	*(WORD*)(lpCharacter + 0x160) = ((WORD(__thiscall*)(void*, int))MAIN_MONSTER_NAME_HEIGHT)(lpData, iType);
	*(int*)(lpCharacter + 0x164) = ((int(__thiscall*)(void*, int))MAIN_MONSTER_NAME_MARK)(lpData, iType);
	*(BYTE*)(lpCharacter + 0x326C) = ((BYTE(__thiscall*)(void*, int))MAIN_MONSTER_LIGHT_FLAG)(lpData, iType);
	*(WORD*)(lpCharacter + 0x14E) = static_cast<WORD>(iType);
	*(BYTE*)(lpCharacter + 0x3295) = 0;
	*(WORD*)(lpCharacter + 0x48) = *(WORD*)MAIN_SELECTED_CHARACTER;
	*(BYTE*)(lpCharacter + 0x3297) = lpInfo->NPC ? KIND_NPC : KIND_MONSTER;
	*(float*)(lpCharacter + 0x32FC) = lpInfo->Scale;
	*(int*)(lpCharacter + 0x32C4) = lpInfo->HiddenMesh;
	*(int*)(lpCharacter + 0x32D0) = lpInfo->BlendMesh;

	if (lpInfo->MoveSpeed > 0)
	{
		*(WORD*)(lpCharacter + 0x154) = static_cast<WORD>(4000 / lpInfo->MoveSpeed);
	}

	if (lpInfo->Weapon[0] >= 0)
	{
		*(WORD*)(lpCharacter + 0x19B4) = static_cast<WORD>(lpInfo->Weapon[0]);
	}

	if (lpInfo->Weapon[1] >= 0)
	{
		*(WORD*)(lpCharacter + 0x1DB0) = static_cast<WORD>(lpInfo->Weapon[1]);
	}

	gLuaGameScript.OnMonsterCreate(iType, lpCharacter);
}

// S22 IGC_dump.dll sub_10D2C010: custom types may replace the main's
// attack-type dispatch through Lua; original types pass through unchanged.
int CCustomMonster::GetSkillAttackType(BYTE* lpCharacter)
{
	if (lpCharacter == NULL)
	{
		return -1;
	}

	int iType = *(short*)(lpCharacter + 0x14E);

	return (iType >= CUSTOMMONSTER_MIN_TYPE) ? gLuaGameScript.OnMonsterAttack(lpCharacter, iType) : iType;
}

// S22 IGC_dump.dll sub_10D2C1A0: configured glow and mutable flags/bright,
// optional Lua pre/post draws around the main body renderer. BMD.BodyLight is
// restored after both callbacks, including their caught Lua errors.
bool CCustomMonster::RenderMonster(BYTE* lpCharacter, BYTE* lpObject)
{
	int iType = *(short*)(lpCharacter + 0x14E);
	CUSTOMMONSTER_INFO* lpInfo = this->GetInfo(iType);

	if (lpInfo == NULL)
	{
		return false;
	}

	int iModel = *(int*)(lpObject + 0x5C);
	void* lpModels = ((void*(__cdecl*)())MAIN_GET_MODELS)();
	BYTE* lpModel = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_MODEL)(lpModels, iModel);

	if (lpModel == NULL)
	{
		return false;
	}

	float fBright = lpInfo->GlowPower;
	int iRenderFlags = lpInfo->RenderFlags;
	float OldLight[3]{};

	memcpy(OldLight, lpModel + 0x54, sizeof(OldLight));

	LUA_MONSTER_HANDLERS Handlers = gLuaGameScript.GetMonsterHandlers(iType);

	if (Handlers.iRender != LUA_NOREF)
	{
		gLuaGameScript.OnMonsterRender(Handlers.iRender, lpCharacter, lpObject, lpModel, &iRenderFlags, &fBright);
	}
	else if (lpInfo->GlowColor[0] >= 0.0f)
	{
		if (lpInfo->Luminosity != false)
		{
			float fLight = static_cast<float>(rand() % 30 + 70) * 0.01f;

			for (int i = 0; i < 3; i++)
			{
				*(float*)(lpModel + 0x54 + i * sizeof(float)) = fLight * lpInfo->GlowColor[i];
			}

			float fTime = *(float*)MAIN_WORLD_TIME;
			int iTime = (-2147483647 - 1);

			if (fTime >= -2147483648.0f && fTime < 2147483648.0f)
			{
				iTime = static_cast<int>(fTime);
			}

			// Native CVTTSS2SI yields INT_MIN for NaN/infinity/out-of-range.
			float fPhase = static_cast<float>(iTime % 10000) * 0.001f;
			float fSine = static_cast<float>(sin(static_cast<double>(fPhase)));
			float fBlend = (1.0f - (fSine + 1.0f) * 0.5f) * 0.3f + 0.3f;

			*(int*)(lpObject + 0x74) = 0;
			*(float*)(lpObject + 0xA8) = fBlend;
		}
		else
		{
			memcpy(lpModel + 0x54, lpInfo->GlowColor, sizeof(lpInfo->GlowColor));
		}
	}

	((void(__cdecl*)(BYTE*, BYTE*, int, float, int, float, int))MAIN_RENDER_MONSTER_BODY)(lpModel, lpObject, iModel, *(float*)(lpObject + 0xDC), iRenderFlags, fBright, -1);

	if (Handlers.iRenderPost != LUA_NOREF)
	{
		gLuaGameScript.OnMonsterRenderPost(Handlers.iRenderPost, lpCharacter, lpObject, lpModel);
	}

	memcpy(lpModel + 0x54, OldLight, sizeof(OldLight));
	return true;
}
