//////////////////////////////////////////////////////////////////////
// CustomMonster.h
// S22 custom monsters, dump IGC.dll 22.1.1.0 T4: RTTI CCustomMonster, object 10EC6068.
//
// Static constructor 10D14970: vtable 10E85B78, two monster maps (+0x04 the one the hooks read, +0x24 the one the loader
// fills), the sound table +0x44 (2000 entries, index -1) and the Lua random table +0x196C4 / +0x197C4 in zero.
//
// Init (10D2B430) first hooks the level function 0x9ECE23 of the main (jmp -> 10D2AC50), then loads
// Data\Local\CustomMonster.xdc (10D2B460, decrypted by MuCrypto: ReadEncryptedFile 10D6F090) into the map +0x24 and only
// when it loads installs the other hooks (10D2A890). The hooks read the map +0x04, which C3 FA:AA (10D7C810) sets from
// +0x24 with [Lua] LuaCustomMapEnable of the server or clears (SetEnable 10D2A710, recovered by emulation).
// The Game runtime owns the separate Maps/Monsters VM. Its type hook 10D2ACB0 at the 18 calls 0x113A7AD..0x1148CCE (kind, scale, meshes, move
// speed, weapons and Monster.OnCreate 10D51110), 0x115DAA0 -> 10D2AA80 (Monster.OnAttack 10D51050) and 0x111E146 ->
// 10D2ABC0 (glow / render flags, Monster.OnRender10D511A0 / OnRenderPost10D51240). The target sequences of
// C1:41:35 (10D2C0B0) are consumed by10D2A830 from Monster.ShootArrow10D4E9E0.
#ifndef CUSTOMMONSTER_H
#define CUSTOMMONSTER_H

#include <unordered_map>
#include "protocol.h"
#include "MainModel.h"
#include "MainGame.h"

#define MAIN_OBJECT_LEVEL			0x009EF57F	// int __thiscall (object): shown level of an object (kind +0x3297, level +0x160)
#define MAIN_OBJECT_LEVEL_NEXT		0x009EF585	// after the 6 bytes of its prologue (dump 10EDF830)
#define MAIN_CREATE_MONSTER_HOOK	0x0115FE8B	// jmp -> 10D2AAB0, inside the monster creation of the main (frame ebp - 0x175C)
#define MAIN_CREATE_MONSTER_NEXT	0x0115FE9B	// not a custom monster: after mov [ebp - 0x175C], eax / cmp [ebp - 0x175C], 0x22C (dump 10EDF840)
#define MAIN_CREATE_MONSTER_DONE	0x0116DADC	// custom monster created: object in [ebp - 0x1754] (dump 10EDF83C)
#define MAIN_SET_MODEL_SOUNDS		0x01643449	// void __cdecl (model, 10 sound slots)
#define MAIN_ATTACK_ACTION_HOOK		0x01174BA1	// jmp -> 10D2AB50: attack action of an object [ebp + 8]
#define MAIN_ATTACK_ACTION_NEXT		0x01174BA8	// no custom action: after mov eax, [ebp + 8] / movzx eax, byte [eax + 0x30] (dump 10EDF848)
#define MAIN_ATTACK_ACTION_DONE		0x01174BD8	// custom action set (dump 10EDF84C)
#define MAIN_SET_ACTION_HOOK		0x0107EAC7	// jmp -> 10D2AC20: action change of an object [ebp + 8], action [ebp + 0xC]
#define MAIN_SET_ACTION_NEXT		0x0107EAD5	// after mov eax, [ebp + 8] / xorps / movss [eax + 0xD0] (dump 10EDF864)
#define MAIN_CUSTOMMONSTER_BYTE		0x00FEF2D7	// SetByte 15 (dump 10D2AA65)

#define CUSTOMMONSTER_TYPE_EXCLUDE1	625			// dump 10D2AC7F: types the main already handles (+0x160 - this +0x24)
#define CUSTOMMONSTER_TYPE_EXCLUDE2	626			// dump 10D2AC89
#define CUSTOMMONSTER_FILE			".\\Data\\Local\\CustomMonster.xdc"	// dump 10E8595C
#define CUSTOMMONSTER_SOUND_PATH	"Data\\Custom\\Monsters\\Sound\\"	// dump 10E859C8: default of SoundList Path
#define CUSTOMMONSTER_MIN_TYPE		995			// dump 125ED0C1: 0x3E3 (Part 1-1 989; 989..994 are monsters of the main now)
#define CUSTOMMONSTER_MAX_TYPE		2499		// dump 125ED0C1: 995 + 0x5E0
#define CUSTOMMONSTER_MODEL_BASE	17107		// dump 125ED0D1: model index = type + 0x42D3 (Part 1-1 0x42D5)
#define CUSTOMMONSTER_MAX_SOUND		2000		// dump 10D2B693: ID 0..0x7CF
#define CUSTOMMONSTER_SOUND_BASE	3210		// dump 10D2B6A3: sound index of the main = ID + 0xC8A
#define CUSTOMMONSTER_SLOT_BASE		3000		// dump 10D2BD4B: Sound S%d keeps ID + 0xBB8
#define CUSTOMMONSTER_PLAY_BASE		210			// dump 10D2C55C: slot value + 0xD2 = the loaded sound index

#pragma pack(push, 1)
struct CUSTOMMONSTER_INFO	// 0x1F3 bytes: value of the maps +0x04 / +0x24 (dump 10D2B460 local [ebp - 0x2F8])
{
	int ID;						// +0x000 Monster ID
	bool NPC;					// +0x004 Monster NPC
	char ModelPath[0x104];		// +0x005 Model Path (strncpy 0x103)
	char ModelFile[0x30];		// +0x109 Model File (strncpy 0x2F)
	float AnimSpeed[10];		// +0x139 AnimSpeed A1..A10 (0.25)
	float Scale;				// +0x161 Model Scale (1.0)
	int HiddenMesh;				// +0x165 Model HiddenMesh (-1)
	int BlendMesh;				// +0x169 Model BlendMesh (-1)
	int MoveSpeed;				// +0x16D Model MoveSpeed (0)
	float GlowPower;			// +0x171 Glow Power (1.0)
	bool Luminosity;			// +0x175 Glow Luminosity
	float GlowColor[3];			// +0x176 Glow ColorR / G / B (-1..255) / 255
	int RenderFlags;			// +0x182 Render Flags (10D2C6F0)
	int AttackRate[5];			// +0x186 AttackRate A1..A5 (0)
	int Sound[10];				// +0x19A Sound S1..S10: ID + 3000, -1 none
	int SoundAction[10];		// +0x1C2 SoundAction S1..S10 (-1)
	bool UseSoundAction;		// +0x1EA any SoundAction >= 0
	int Weapon[2];				// +0x1EB Weapon Slot 0 / 1: Cat * 512 + Index + 0xAED, -1 none
};

struct CUSTOMMONSTER_SOUND	// 0x34 bytes, CCustomMonster +0x44 (static constructor 10D14970)
{
	int Index;					// +0x00 ID + 3210, -1 empty
	char File[0x30];			// +0x04 SoundList Sound File (strncpy 0x2F)
};
#pragma pack(pop)

struct CUSTOMMONSTER_RENDER_FLAG	// dump 10E85B80: name and RENDER_* flag of the main
{
	const char* Name;
	int Flag;
};

// C1:41:35 GS -> main/DLL: real selected target slots, not random seeds.
// GS gObjMonsterSkillAttack and GCSkillTargetListSendIndex send a10-byte
// prefix followed by wCount little-endian WORD target slots (variable length).
#pragma pack(push, 1)
struct PMSG_SKILL_TARGET_LIST
{
	PBMSG_HEAD2 header;	// C1:41:35
	WORD wSkill;
	WORD wIndex;		// Character key, matched against main CHARACTER+46.
	WORD wCount;
};
#pragma pack(pop)

// Native CCustomMonster+196C4: eight32-byte rotating target sequences.
// Each keeps at most10 targets and cycles its cursor modulo the count.
struct CUSTOMMONSTER_SKILL_TARGETS
{
	WORD wIndex;
	WORD wSkill;
	int iCount;
	int iCursor;
	WORD Target[10];
};

class CCustomMonster
{
public:
	CCustomMonster();	// dump 10D14970

	void SetCharacterType(BYTE* lpCharacter, int iType);	// sub_10D2ACB0
	int GetSkillAttackType(BYTE* lpCharacter);	// sub_10D2C010
	bool RenderMonster(BYTE* lpCharacter, BYTE* lpObject);	// sub_10D2C1A0
	void Init();		// dump 10D2B430
	bool Load();		// dump 10D2B460
	void SetEnable(bool bEnable);	// dump 10D2A710 (VM, by emulation): C3 FA:AA LuaCustomMapEnable
	CUSTOMMONSTER_INFO* GetInfo(int iType);		// dump 10D2A7D0
	void* CreateMonster(int iType, int iKey, int iX, int iY, int iAngle);	// dump 10D2C040
	void LoadModel(int iModel, CUSTOMMONSTER_INFO* lpInfo);	// dump 10D2C5A0
	void LoadSounds(int* lpSound);	// dump 10D2BEF0
	int GetAttackAction(BYTE* lpObj);	// dump 10D2C7F0
	void SetSkillTargets(const PMSG_SKILL_TARGET_LIST* lpMsg, int iSize);	// sub_10D2C0B0
	WORD GetSkillTarget(WORD wIndex, WORD wSkill);	// sub_10D2A830
	void PlayActionSound(BYTE* lpObj, int iAction);	// dump 10D2C3F0

	static int __fastcall GetObjectLevel(void* lpThis, void* lpEdx, BYTE* lpObj);	// dump 10D2AC50
	static int GetModelIndex(int iType);	// dump 10D2A790
	static int GetModelType(int iModel);	// dump 10D2A7B0
	static int ParseRenderFlags(const char* lpszFlags, int iDefault);	// dump 10D2C6F0

private:
	CUSTOMMONSTER_SKILL_TARGETS m_SkillTargets[8];
	int m_iNextSkillTargets;
	std::unordered_map<int, CUSTOMMONSTER_INFO> m_MonsterInfo;	// +0x04: read by the hooks, set by SetEnable
	std::unordered_map<int, CUSTOMMONSTER_INFO> m_LoadedInfo;	// +0x24: filled by Load
	CUSTOMMONSTER_SOUND m_Sound[CUSTOMMONSTER_MAX_SOUND];		// +0x44
	char m_szSoundPath[0x40];									// +0x19684 SoundList Path (strncpy 0x3F)
};

extern CCustomMonster gCustomMonster;	// dump 10EC6068
#endif
