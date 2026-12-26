//////////////////////////////////////////////////////////////////////
// CharacterInfo.h
// S22 character values of the client, dump IGC.dll 22.1.1.0 T4: RTTI CCharacterInfo (vftable 10E83E18), object 10EEB5D0.
//
// The S22 GS sends life / mana / shield / BP and the experience as 32 / 64 bit values (41:08, 41:20, 41:23, 41:24, FA:90,
// FA:91, FA:0B); CCharacterInfo keeps them and Init (10D1B090) patches the main so that its UI reads them:
//  - movzx byte -> word (0x0F 0xB6 -> 0x0F 0xB7) at 60 places of 0x890204.. / 0x895EEE.. (10D1A800 / 10D1AA10),
//  - 0xFD0D39: mov eax, [eax + 0x14] (10D1A7B0), NOP blocks at 0x103D1BA / 0x103D90A / 0x100353E / 0x1015A06,
//  - hooks to the stubs of CharacterInfo.cpp (formula values of the skill tooltips, level up points, HP / MP / EXP of the Lua
//    UI "setHPMP" / "setExpData").
// C1 FA:A1 (10D7C430, VM, emulated with _port\tools\emu\t_fa_a1_map.py) sets +0x70 / +0x72 and patches the main: 10D1B3C0
// (MaxAttackSpeed of the 16 classes at 0x6D238D..), with OverrideDefense 10D1B240 (call 0x6D1A0E / 0x6D1BC1 -> 10D1AEF0,
// NOPs) and with NotAddMasterLevelToLevel 10D1B2D0 (NOPs at 0x7423B3, call 0x90A4E1 / 0x9844AC / 0x995A53 / 0x996877 -> 10D1AD80) and
// 10D1A7E0 (MaxNormalLevel off 0x22362B4).
#ifndef CHARACTERINFO_H
#define CHARACTERINFO_H

#include "protocol.h"

#define MAIN_CHARACTER_ATTRIBUTE	0x020CD674	// CHARACTER_ATTRIBUTE* of the hero (+0x00 level)
#define MAIN_HERO_OBJECT			0x0A857CD4	// hero (+0x14 class, +0x3A current skill slot)
#define MAIN_SCENE					0x020CD6C8	// 6 = main scene (in game)
#define MAIN_MOUSE_X				0x0C280250
#define MAIN_MOUSE_Y				0x0C280254
#define MAIN_SKILL_VALUE			0x0209A030	// written by the stub 10D1AE50 (2 / 15)
#define MAIN_BUFF_LIST				0x020CD6AC	// this of IsBuff 0x9B95FA

#define CHARACTERINFO_SKILL_TABLE	0x10000	// dump 10EEB648: one byte per skill number
#define CHARACTERINFO_SKILL_DEFAULT	0x0F	// dump 10D1AFE8
#define CHARACTERINFO_SKILL_LIST	73		// dump 10E83D80: skills with value 0 in the table

#pragma pack(push, 1)

// C1 41:20 GS -> client: level up (dump 10D7A050); GS GCLevelUpMsgSend
struct PMSG_LEVEL_UP_RECV
{
	PBMSG_HEAD2 h;			// C1:41:20
	WORD wLevel;			// 0x04
	BYTE btUnused[18];		// 0x06 (WORD values of the old main, not read)
	int iMaxLife;			// 0x18
	int iMaxMana;			// 0x1C
	int iMaxShield;			// 0x20
	int iMaxBP;				// 0x24
	UINT64 ui64Exp;			// 0x28
	UINT64 ui64NextExp;		// 0x30
	int iLevelUpPoint;		// 0x38
};
static_assert(sizeof(PMSG_LEVEL_UP_RECV) == 60, "PMSG_LEVEL_UP_RECV");

// C1 41:23 GS -> client: master level info (dump 10D7A1D0); GS PMSG_MASTER_INFO_SEND (48 bytes)
struct PMSG_MASTER_INFO_RECV
{
	PBMSG_HEAD2 h;			// C1:41:23
	short sMasterLevel;		// 0x04
	BYTE btMasterExp[8];	// 0x06 big endian
	BYTE btMasterNextExp[8];	// 0x0E big endian
	WORD wMasterPoint;		// 0x16
	WORD wMaxLife;			// 0x18
	WORD wMaxMana;			// 0x1A
	WORD wMaxShield;		// 0x1C
	WORD wMaxBP;			// 0x1E
	int iMaxLife;			// 0x20
	int iMaxMana;			// 0x24
	int iMaxShield;			// 0x28
	int iMaxBP;				// 0x2C
};
static_assert(sizeof(PMSG_MASTER_INFO_RECV) == 48, "PMSG_MASTER_INFO_RECV");

// C1 41:24 GS -> client: master level up (dump 10D7A2A0); GS PMSG_MASTER_LEVEL_UP_SEND (52 bytes)
struct PMSG_MASTER_LEVEL_UP_RECV
{
	PBMSG_HEAD2 h;			// C1:41:24
	short sMasterLevel;		// 0x04
	WORD wGainPoint;		// 0x06
	WORD wMasterPoint;		// 0x08
	WORD wMaxPoint;			// 0x0A
	WORD wMaxLife;			// 0x0C
	WORD wMaxMana;			// 0x0E
	WORD wMaxShield;		// 0x10
	WORD wMaxBP;			// 0x12
	int iMaxLife;			// 0x14
	int iMaxMana;			// 0x18
	int iMaxShield;			// 0x1C
	int iMaxBP;				// 0x20
	BYTE btMasterExp[8];	// 0x24 big endian
	BYTE btMasterNextExp[8];	// 0x2C big endian
};
static_assert(sizeof(PMSG_MASTER_LEVEL_UP_RECV) == 52, "PMSG_MASTER_LEVEL_UP_RECV");

// C1 FA:90 GS -> client: stat added (dump 10D79DC0); GS PMSG_LEVELUP_POINT (15 bytes)
struct PMSG_LEVEL_UP_POINT_RECV
{
	PBMSG_HEAD2 h;			// C1:FA:90
	BYTE btStatType;		// 0x04 0 strength, 1 dexterity, 2 vitality, 3 energy, 4 command
	WORD wStatValue;		// 0x05
	int iLevelUpPoint;		// 0x07
	int iMaxValue;			// 0x0B vitality: max life, energy: max mana (the GS port leaves it 0, see its PMSG_LEVELUP_POINT)
};
static_assert(sizeof(PMSG_LEVEL_UP_POINT_RECV) == 15, "PMSG_LEVEL_UP_POINT_RECV");

// C1 FA:91 GS -> client: all stats (dump 10D79E70)
struct PMSG_STATS_RECV
{
	PBMSG_HEAD2 h;			// C1:FA:91
	BYTE btType;			// 0x04 1 = the second stat set of the main (+414..+426), else the first one (+400..+408)
	WORD wStat[5];			// 0x05
	int iLevelUpPoint;		// 0x0F
};
static_assert(sizeof(PMSG_STATS_RECV) == 19, "PMSG_STATS_RECV");

// C1 FA:0B GS -> client: resets (dump 10D7C9B0); GS PMSG_RESET_COUNT (8 bytes)
struct PMSG_RESET_COUNT_RECV
{
	PBMSG_HEAD2 h;			// C1:FA:0B
	int iResets;			// 0x04
};
static_assert(sizeof(PMSG_RESET_COUNT_RECV) == 8, "PMSG_RESET_COUNT_RECV");

// C1 2C GS -> client: fruit result (dump 10D77EE0)
struct PMSG_FRUIT_RESULT_RECV
{
	PBMSG_HEAD h;			// C1:2C
	BYTE btResult;			// 0x03 3 / 6 = points given back
	WORD wStatValue;		// 0x04
	BYTE btFruitType;		// 0x06 0..4
};
static_assert(sizeof(PMSG_FRUIT_RESULT_RECV) == 7, "PMSG_FRUIT_RESULT_RECV");

#define MAIN_HERO_KEY				0x074847D0	// int: object index of the hero

#pragma pack(1)
// C1 17 GS -> client: object killed (dump 10D79D10); only the index is read
struct PMSG_OBJECT_DIE_RECV
{
	PBMSG_HEAD h;			// C1:17
	BYTE btIndexH;			// 0x03
	BYTE btIndexL;			// 0x04
};

// C1 A2 GS -> client: damage (dump 10D79590); only these fields are read
struct PMSG_DAMAGE_RECV
{
	PBMSG_HEAD h;			// C1:A2
	BYTE btIndexH;			// 0x03 bit 7 cleared
	BYTE btIndexL;			// 0x04
	BYTE btUnknown05[3];
	int iDamage;			// 0x08 life
	BYTE btUnknown0C[8];
	int iShieldDamage;		// 0x14
};

// C1 27 GS -> client: mana / BP (dump 10D7A120), type 0xFE max, 0xFF current
struct PMSG_MANA_RECV
{
	PBMSG_HEAD h;			// C1:27
	BYTE btType;			// 0x03
	BYTE btUnknown04[4];
	int iMana;				// 0x08
	int iBP;				// 0x0C
};

// C1 DF GS -> client: life / shield (dump 10D7A4A0), type 0xFE max, 0xFF current
struct PMSG_LIFE_RECV
{
	PBMSG_HEAD h;			// C1:DF
	BYTE btType;			// 0x03
	BYTE btUnknown04[12];
	int iLife;				// 0x10
	int iShield;			// 0x14
};

// C1 41:50 GS -> client: stat point result (dump 10D79FC0); bit 0x10 of btResult = point used, low nibble = stat
struct PMSG_STAT_POINT_RESULT_RECV
{
	PBMSG_HEAD2 h;			// C1:41:50
	BYTE btResult;			// 0x04
	BYTE btUnknown05[7];
	int iMaxValue;			// 0x0C stat 2: max life, stat 3: max mana
	int iMaxShield;			// 0x10
	int iMaxBP;				// 0x14
};

// C1 41:51 GS -> client: regen (dump 10D796C0); only these fields are read
struct PMSG_REGEN_RECV
{
	PBMSG_HEAD2 h;			// C1:41:51
	BYTE btUnknown04[14];
	BYTE btExp[8];			// 0x12 big endian
	BYTE btUnknown1A[6];
	int iLife;				// 0x20
	int iMana;				// 0x24
	int iShield;			// 0x28
	int iBP;				// 0x2C
};

// C1 9C GS -> client: experience gained (dump 10D79F70); only the value is read
struct PMSG_EXP_RECV
{
	PBMSG_HEAD h;			// C1:9C
	BYTE btUnknown03[6];
	BYTE btExp[4];			// 0x09 big endian
};
#pragma pack()

static_assert(sizeof(PMSG_OBJECT_DIE_RECV) == 5, "PMSG_OBJECT_DIE_RECV");
static_assert(sizeof(PMSG_DAMAGE_RECV) == 0x18, "PMSG_DAMAGE_RECV");
static_assert(sizeof(PMSG_MANA_RECV) == 0x10, "PMSG_MANA_RECV");
static_assert(sizeof(PMSG_LIFE_RECV) == 0x18, "PMSG_LIFE_RECV");
static_assert(sizeof(PMSG_STAT_POINT_RESULT_RECV) == 0x18, "PMSG_STAT_POINT_RESULT_RECV");
static_assert(sizeof(PMSG_REGEN_RECV) == 0x30, "PMSG_REGEN_RECV");
static_assert(sizeof(PMSG_EXP_RECV) == 0x0D, "PMSG_EXP_RECV");

#pragma pack(pop)

class CCharacterInfo
{
public:
	CCharacterInfo();			// dump 10D1A760
	virtual ~CCharacterInfo();	// dump 10D1A780

	void Init();				// dump 10D1B090
	void SetMaxLevel(WORD wValue) { this->m_wMaxLevel = wValue; }				// dump 10D7D1C0 (+0x70)
	void SetMaxMasterLevel(WORD wValue) { this->m_wMaxMasterLevel = wValue; }	// dump 10D7D1B0 (+0x72)
	static void SetMaxAttackSpeed(int* lpValue);		// dump 10D1B3C0
	static void PatchOverrideDefense();					// dump 10D1B240
	static void PatchNotAddMasterLevel();				// dump 10D1B2D0
	static void SubtractShownLevel(WORD wValue);		// dump 10D1A7E0
	static int __cdecl SetDefenseValue(BYTE* lpTarget);	// dump 10D1AEF0
	static int __cdecl GetShownLevel();					// dump 10D1AD80 (base 0x10CF0000: 10CFADB0)
	int GetEffectiveLevel() const;						// dump 10CFAC30 (base 0x10CF0000)
	void SetName(const char* lpszName);		// dump 10D1B380
	char* GetName() { return this->m_szName; }	// dump 10D1AC20
	void SetLevelUpPoint(int iLevelUpPoint);	// dump 10D1B3A0
	void FrameTick();			// dump 10D1B4D0
	void UpdateExpData();		// dump 10D1B630

	void GCCharacterInfoRecv(BYTE* lpMsg);					// dump 10D795E0 (values part)
	void GCLevelUpRecv(PMSG_LEVEL_UP_RECV* lpMsg);			// dump 10D7A050
	void GCMasterInfoRecv(PMSG_MASTER_INFO_RECV* lpMsg);	// dump 10D7A1D0
	void GCMasterLevelUpRecv(PMSG_MASTER_LEVEL_UP_RECV* lpMsg);	// dump 10D7A2A0
	void GCLevelUpPointRecv(PMSG_LEVEL_UP_POINT_RECV* lpMsg);	// dump 10D79DC0
	void GCStatsRecv(PMSG_STATS_RECV* lpMsg);				// dump 10D79E70
	void GCResetCountRecv(PMSG_RESET_COUNT_RECV* lpMsg);	// dump 10D7C9B0
	void GCFruitResultRecv(PMSG_FRUIT_RESULT_RECV* lpMsg);	// dump 10D77EE0
	void GCObjectDieRecv(PMSG_OBJECT_DIE_RECV* lpMsg);		// dump 10D79D10
	void GCDamageRecv(PMSG_DAMAGE_RECV* lpMsg);				// dump 10D79590
	void GCManaRecv(PMSG_MANA_RECV* lpMsg);					// dump 10D7A120
	void GCLifeRecv(PMSG_LIFE_RECV* lpMsg);					// dump 10D7A4A0
	void GCStatPointResultRecv(PMSG_STAT_POINT_RESULT_RECV* lpMsg);	// dump 10D79FC0
	void GCRegenRecv(PMSG_REGEN_RECV* lpMsg);				// dump 10D796C0
	void GCExpRecv(PMSG_EXP_RECV* lpMsg);					// dump 10D79F70
	void SetSkillListValue(BYTE btValue);					// dump 10D1B330 (C1 FA:A2)
	void SetPacket50Value(BYTE* lpMsg);						// dump 10D77980 (C1 50 sent by the main)
	void SetC505Value(WORD wValue) { this->m_iC505Value = wValue; }	// dump 10D7C3E1 (end of the C5:05 handler)

	static int __cdecl GetSkillFormula(BYTE* lpAttribute, int iType, int iFlag);	// dump 10D1AC30
	static int __stdcall GetSkillLevelValue(int iSkill);							// dump 10D1ADD0
	static void __fastcall UpdateHPMP(void* lpUI);									// dump 10D1B940

	// public for the stubs of CharacterInfo.cpp
	int m_iMouseX;				// +0x08 (10EEB5D8) mouse of the main in the main scene (WndProc / FrameTick)
	int m_iMouseY;				// +0x0C (10EEB5DC)
	bool m_bInit;				// +0x10 (10EEB5E0)
	bool m_bNotAddMasterLevel;	// +0x11 (base 0x10CF0000: 10ECC681)
	char m_szName[11];			// +0x12 name of the last C1 B7:15
	int m_iLife;				// +0x1C (10EEB5EC)
	int m_iMaxLife;				// +0x20 (10EEB5F0)
	int m_iMana;				// +0x24 (10EEB5F4)
	int m_iMaxMana;				// +0x28 (10EEB5F8)
	int m_iShield;				// +0x2C (10EEB5FC)
	int m_iMaxShield;			// +0x30 (10EEB600)
	int m_iBP;					// +0x34 (10EEB604)
	int m_iMaxBP;				// +0x38 (10EEB608)
	int m_iC505Value;			// +0x3C (10EEB60C) WORD at +0xF5 of S2C C5:05 (read by 10D1AEF0)
	int m_iLevel;				// +0x40 (10EEB610)
	int m_iMasterLevel;			// +0x44 (10EEB614)
	int m_iResets;				// +0x48 (10EEB618)
	int m_iLevelUpPoint;		// +0x50 (10EEB620)
	UINT64 m_ui64Exp;			// +0x58 (10EEB628) normal or master experience
	UINT64 m_ui64NextExp;		// +0x60 (10EEB630)
	UINT64 m_ui64PrevExp;		// +0x68 (10EEB638) experience of the start of the level
	WORD m_wMaxLevel;			// +0x70 (10EEB640) 400, ClassLevel of "setExpData" (constructor 10D1A760)
	WORD m_wMaxMasterLevel;		// +0x72 (10EEB642) 1400
	WORD m_wPacket50Value;		// +0x74 (10EEB644) (lpMsg[4] << 8) | lpMsg[6] of the last C1 50 sent
	BYTE m_btSkillTable[CHARACTERINFO_SKILL_TABLE];	// +0x78 (10EEB648) value for 0x205E030 per skill (10D1AE50)
};

extern CCharacterInfo gCharacterInfo;	// dump 10EEB5D0

#endif
