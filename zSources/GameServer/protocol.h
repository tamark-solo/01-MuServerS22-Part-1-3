// ------------------------------
// Decompiled by Deathway
// Date : 2007-05-09
// ------------------------------
#ifndef PROTOCOL_H
#define PROTOCOL_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "prodef.h"
#include "GuildClass.h"
#include "user.h"
#include "MapClass.h"
#include "GensSystemProtocol.h"
#include "Shop.h"

// GS -> S22 client, C2:41:40 (sub_1405D23A0/1405D2450/1405D2500 -> main sub_101519E).
// Count 0..253 replaces the list; FE adds one row, FF removes one row. All messages use the seven-byte header.
// btListType is zero for an individual operation; bulk keeps its caller's value. Skill is a little-endian WORD.
// Local output bounds: sub_101519E has 150 active slots; FE/FF are reserved operations, leaving FD as the highest full count.
enum eMagicListLimit
{
	MAGIC_LIST_MAX_ACTIVE = 150,
	MAGIC_LIST_MAX_COUNT = 0xFD
};

#pragma pack(push, 1)
struct PMSG_MAGICLISTCOUNT
{
	PWMSG_HEAD2 h; // C2:41:40
	BYTE Count;
	BYTE btListType;
};

// Four-byte row. The original client compacts active entries and does not use Pos as an array index.
// btSkillLevel is level<<3 in an individual operation; bulk also carries skill&7, matching the original sender.
struct PMSG_MAGICLIST
{
	BYTE Pos;
	WORD wSkillNum;
	BYTE btSkillLevel;
};
#pragma pack(pop)

struct PWMSG_COUNT 
{
	PWMSG_HEAD h;
	BYTE count;
};

struct PBMSG_COUNT 
{
	PBMSG_HEAD h;
	BYTE count;
};

struct PBMSG_COUNT2 
{
	PBMSG_HEAD2 h;
	BYTE count;
};

struct PMSG_ITEMVIEWPORTCREATE 
{
	BYTE NumberH;
	BYTE NumberL;
	BYTE px;
	BYTE py;
	BYTE ItemInfo[MAX_ITEM_INFO];
};

// S22 layout - dump gObjViewportListProtocol 14068A220 (C2 12 entry, 72 + 8 * buffs)
#pragma pack (1)
typedef struct 
{
	BYTE	NumberH;	// 0
	BYTE	NumberL;
	BYTE	X;	// 2
	BYTE	Y;
	BYTE	CharSet[MAX_CHARSET_SIZE];	// 4
	char	Id[MAX_ACCOUNT_LEN];	// 27
	BYTE	TX;	// 37
	BYTE	TY;
	BYTE	DirAndPkLevel;	// 39
	BYTE	PentagramMainAttribute;	// 40
	BYTE	MuunItemH;	// 41
	BYTE	MuunItemL;
	BYTE	MuunItemLevel;	// 43 (obj+4046)
	BYTE	MuunSubItemH;	// 44
	BYTE	MuunSubItemL;
	BYTE	MuunSubItemLevel;	// 46
	BYTE	MuunRideItemH;	// 47
	BYTE	MuunRideItemL;
	BYTE	MuunRideItemLevel;	// 49
	BYTE	MuunDisplayOption;	// 50 (obj+4064)
	BYTE	DisplayPetItemH;	// 51 (obj+4050, -1 on Chaos Castle maps)
	BYTE	DisplayPetItemL;
	BYTE	DarkSpiritViewType;	// 53
	BYTE	LevelH;	// 54
	BYTE	LevelL;
	BYTE	MaxLifeHH;	// 56
	BYTE	MaxLifeHL;
	BYTE	MaxLifeLH;
	BYTE	MaxLifeLL;
	BYTE	CurLifeHH;	// 60
	BYTE	CurLifeHL;
	BYTE	CurLifeLH;
	BYTE	CurLifeLL;
	WORD	nServerCodeOfHomeWorld;	// 64
	BYTE	Flags;	// 66
	WORD	wGrowthWingValue;	// 67 - PlayerData+84924 when the wing is ItemKindA 6 / ItemKindB 106, else -1
	BYTE	BuffEffectCount;	// 69
	BYTE	Pad70[2];
	PMSG_VIEWPORT_BUFF	BuffEffectList[MAX_BUFFEFFECT];	// 72
} PMSG_VIEWPORTCREATE, * LPPMSG_VIEWPORTCREATE;
#pragma pack ()

// S22 layout - dump gObjViewportListProtocol 14068A220 (C2 45 entry, 72 + 8 * buffs)
#pragma pack (1)
typedef struct 
{
	BYTE	NumberH;	// 0
	BYTE	NumberL;
	BYTE	X;	// 2
	BYTE	Y;
	BYTE	SkinH;	// 4
	BYTE	SkinL;
	char	Id[MAX_ACCOUNT_LEN];	// 6
	BYTE	TX;	// 16
	BYTE	TY;
	BYTE	DirAndPkLevel;	// 18
	BYTE	CharSet[MAX_CHARSET_SIZE-1];	// 19 - CharSet[0] + CharSet[2..22] (CharSet[1] is skipped)
	BYTE	PentagramMainAttribute;	// 41
	BYTE	MuunItemH;	// 42
	BYTE	MuunItemL;
	BYTE	MuunItemLevel;	// 44
	BYTE	MuunSubItemH;	// 45
	BYTE	MuunSubItemL;
	BYTE	MuunSubItemLevel;	// 47
	BYTE	MuunRideItemH;	// 48
	BYTE	MuunRideItemL;
	BYTE	MuunRideItemLevel;	// 50
	BYTE	MuunDisplayOption;	// 51
	BYTE	DisplayPetItemH;	// 52
	BYTE	DisplayPetItemL;
	BYTE	DarkSpiritViewType;	// 54
	BYTE	LevelH;	// 55
	BYTE	LevelL;
	BYTE	MaxLifeHH;	// 57
	BYTE	MaxLifeHL;
	BYTE	MaxLifeLH;
	BYTE	MaxLifeLL;
	BYTE	CurLifeHH;	// 61
	BYTE	CurLifeHL;
	BYTE	CurLifeLH;
	BYTE	CurLifeLL;
	BYTE	Pad65;
	WORD	nServerCodeOfHomeWorld;	// 66
	BYTE	Flags;	// 68
	BYTE	BuffEffectCount;	// 69
	BYTE	Pad70[2];
	PMSG_VIEWPORT_BUFF	BuffEffectList[MAX_BUFFEFFECT];	// 72
} PMSG_VIEWPORTCREATE_CHANGE, * LPPMSG_VIEWPORTCREATE_CHANGE;
#pragma pack ()

typedef struct 
{
	BYTE	NumberH;
	BYTE	NumberL;	
} PMSG_VIEWPORTDESTROY, *LPPMSG_VIEWPORTDESTROY;

// S22 layout - dump gObjViewportListProtocol 14068A220 (C2 13 entry, 28 + 8 * buffs)
#pragma pack (1)
struct PMSG_MONSTER_VIEWPORTCREATE
{
	BYTE	NumberH;	// 0
	BYTE	NumberL;
	BYTE	Type_HI;	// 2
	BYTE	Type_LO;
	BYTE	X;	// 4
	BYTE	Y;
	BYTE	TX;
	BYTE	TY;
	BYTE	Path;	// 8
	BYTE	PentagramMainAttribute;	// 9
	BYTE	CriticalDamageRes;	// 10 - obj+4208, MonsterList CriticalDamageRes
	BYTE	ExcellentDamageRes;	// 11 - obj+4209, MonsterList ExcellentDamageRes
	BYTE	DebuffApplyResH;	// 12 - obj+4210 (WORD), MonsterList DebuffApplyRes
	BYTE	DebuffApplyResL;
	BYTE	DamageAbsorption;	// 14 - obj+4212, MonsterList DamageAbsorption
	BYTE	EliteMark;	// 15 - 1 when MonsterList EliteMonster (obj+4213) or MonsterSpawn_Group EliteMark (obj+4936)
	BYTE	LevelH;	// 16
	BYTE	LevelL;
	BYTE	MaxLifeHH;	// 18
	BYTE	MaxLifeHL;
	BYTE	MaxLifeLH;
	BYTE	MaxLifeLL;
	BYTE	CurLifeHH;	// 22
	BYTE	CurLifeHL;
	BYTE	CurLifeLH;
	BYTE	CurLifeLL;
	BYTE	BuffEffectCount;	// 26
	BYTE	Pad27;
	PMSG_VIEWPORT_BUFF	BuffEffectList[MAX_BUFFEFFECT];	// 28
};
#pragma pack ()

// S22 layout - dump gObjViewportListProtocol 14068A220 (C2 1F entry, 56 + 8 * buffs)
#pragma pack (1)
struct PMSG_CALLMONSTER_VIEWPORTCREATE
{
	BYTE	NumberH;	// 0
	BYTE	NumberL;
	BYTE	Type_HI;	// 2
	BYTE	Type_LO;
	BYTE	X;	// 4
	BYTE	Y;
	BYTE	TX;
	BYTE	TY;
	BYTE	Path;	// 8
	BYTE	Id[MAX_ACCOUNT_LEN];	// 9 - summoner name
	BYTE	PentagramMainAttribute;	// 19
	BYTE	LevelH;	// 20
	BYTE	LevelL;
	BYTE	MaxLifeHH;	// 22
	BYTE	MaxLifeHL;
	BYTE	MaxLifeLH;
	BYTE	MaxLifeLL;
	BYTE	CurLifeHH;	// 26
	BYTE	CurLifeHL;
	BYTE	CurLifeLH;
	BYTE	CurLifeLL;
	BYTE	CharSet[MAX_CHARSET_SIZE];	// 30 - only for monster class 707
	BYTE	SummonType;	// 53 - 1 normal, 2 special summon (level/name from the owner)
	BYTE	BuffEffectCount;	// 54
	BYTE	Pad55;
	PMSG_VIEWPORT_BUFF	BuffEffectList[MAX_BUFFEFFECT];	// 56
};
#pragma pack ()

static_assert(offsetof(PMSG_VIEWPORTCREATE, BuffEffectList) == 72, "S22 player viewport entry fixed part must be 72 bytes");
static_assert(offsetof(PMSG_VIEWPORTCREATE, BuffEffectCount) == 69, "S22 player viewport buff count at 69");
static_assert(offsetof(PMSG_VIEWPORTCREATE_CHANGE, BuffEffectList) == 72, "S22 transformed viewport entry fixed part must be 72 bytes");
static_assert(offsetof(PMSG_VIEWPORTCREATE_CHANGE, PentagramMainAttribute) == 41, "S22 transformed viewport pentagram at 41");
static_assert(offsetof(PMSG_MONSTER_VIEWPORTCREATE, BuffEffectList) == 28, "S22 monster viewport entry fixed part must be 28 bytes");
static_assert(offsetof(PMSG_CALLMONSTER_VIEWPORTCREATE, BuffEffectList) == 56, "S22 summon viewport entry fixed part must be 56 bytes");


struct PMSG_GUILDVIEWPORT_USER 
{
	BYTE NumberH;
	BYTE NumberL;
	BYTE GNumberH;
	BYTE GNumberL;
};

struct PMSG_GUILDVIEWPORT 
{
	BYTE NumberH;
	BYTE NumberL;
	char GuildName[8];
	BYTE Mark[32];
};

struct PMSG_DISABLE_RECONNECT // can use 1 for both
{
	PBMSG_HEAD h;
	BYTE subcode;
	BYTE Trash[100];
};

struct PMSG_ANTIHACK_BREACH
{
	PBMSG_HEAD h;
	BYTE subcode;
	DWORD dwErrorCode;
};

struct PMSG_ANTIHACK_CHECK
{
	PBMSG_HEAD h;
	BYTE subcode;
	BYTE checkdata[5];
};

struct PMSG_ATTACKSPEEDSEND
{
	PBMSG_HEAD2		h;
	DWORD			AttackSpeed;
	DWORD			MagicSpeed;
};

struct PMSG_PROPERTYITEMCOUNT
{
	PBMSG_HEAD2		h;
	BYTE			btCount;
};

struct PMSG_REQ_USETRANSFORMATIONRING
{
	PBMSG_HEAD2		h;
	BYTE			btState;
};

struct PMSG_PROPERTYITEMINFO
{
	PBMSG_HEAD2		h;
	short			ItemID;
	short			Pos;
	int				Time;
};

struct PMSG_AGILITYSEND
{
	PBMSG_HEAD h;
	BYTE subcode;
	WORD Agility;
};

struct PMSG_ANS_MAPSVRTAXINFO
{
	PBMSG_HEAD2 h;	// C1:B2:1A
	BYTE btTaxType;	// 4
	BYTE btTaxRate;	// 5
};
// GS -> client C1:90:02 after the verified handshake, 21 bytes (sub_1405CFFE0).
// The connection index is split around its 32-bit join key. PacketObfuscation masks bytes4..16 and writes salt17..20.
#pragma pack(push, 1)
struct PMSG_JOINRESULT
{
	PBMSG_HEAD2 h; // C1:90:02
	BYTE result;
	BYTE Reserved; // Native byte5 is initialized to zero.
	BYTE NumberH;
	DWORD dwJoinKey;
	BYTE NumberL;
	BYTE CliVersion[5];
	DWORD dwPacketSalt; // Initialized to zero; CIOCP::DataSend supplies the actual mask salt.
};
#pragma pack(pop)

// GS -> DataServer account service C1:06 billing lookup, 16 bytes (sub_1405D0920).
// Natural alignment retains the native padding byte13 and Number at14.
struct SDHP_BILLSEARCH
{
	PBMSG_HEAD h; // C1:06
	char Id[10];
	short Number;
};

#pragma pack (1)
struct SDHP_IDPASS	// GJ 0x01, 94 bytes (dump 1405D0662, JoinServer DS dump 140069400)
{
	PBMSG_HEAD h;	// C1:01
	char Id[10];	// 3
	char Pass[20];	// 0x0D
	BYTE btPad33;
	short Number;	// 0x22
	char HWID[40];	// 0x24
	char IpAddress[17];	// 0x4C
	BYTE btConnectMemberCheck;	// 0x5D: DS checks ConnectMemberDB when != 0 (the dump copies the byte global 141360520, 0 in the dump)
};
#pragma pack ()
static_assert(sizeof(SDHP_IDPASS) == 94, "SDHP_IDPASS must be 94 bytes");
#pragma pack (1)

struct PMSG_IDPASS
{
	PBMSG_HEAD h;
	BYTE subcode;	// 0x03
	char Id[10];	// 0x04
	char Pass[20];	// 0x0E
	char HWID[40];	// 0x22
	DWORD TickCount;	// 0x4A
	BYTE CliVersion[5];	// 0x4E
	BYTE CliSerial[16];	// 0x53
	int iLanguage;	// 0x63 -> obj+0x28 when enabled in LangBase.xml (1404F9190), else the default language
	int iPlatform;	// 0x67 -> obj+0x1428 (m_iHandshakePlatform)
	BYTE btHwidSignature[4];	// 0x6B HMAC-SHA256(IGC.dll key 10D357C0, plain HWID[40] + FA:01 SessionData[16]) bytes 0..3 (client 10D77D60
								// sends 111 bytes); checked by CSPJoinIdPassRequest when g_iLoginHwidSignatureCheck != 0
};
#pragma pack ()
static_assert(sizeof(PMSG_IDPASS) == 111, "PMSG_IDPASS must be 111 bytes");

struct PMSG_MONEY
{
	PBMSG_HEAD h;	// C1:81
	BYTE Result;	// 3
	int wMoney;	// 4
	int iMoney;	// 8
};

#pragma pack(push, 1)
struct PMSG_ATTACK	// C2S attack (dump GameProtocol::CGAttack 1405F3AF0)
{
	PBMSG_HEAD h;	// 0
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	BYTE AttackAction;	// 5
	BYTE DirDis;	// 6
	BYTE btUnk7;	// 7
	DWORD dwAttackKey;	// 8 - gObjCheckAttackKey
};
#pragma pack(pop)
static_assert(sizeof(PMSG_ATTACK) == 12, "PMSG_ATTACK");

struct PMSG_MAGICATTACK
{
	PBMSG_HEAD h;
	BYTE NumberH;
	BYTE MagicNumberH;
	BYTE NumberL;
	BYTE MagicNumberL;
	BYTE Dis;
};

#pragma pack (push, 1)
struct PMSG_DURATION_MAGIC_RECV	// C1 1B (was 1E), S22 19 bytes - dump CGDurationMagicRecv 1405F8390
{
	PBMSG_HEAD h;
	int X;	// 3: S22 int, values over 255 come multiplied by 100
	BYTE MagicNumberH;	// 7
	int Y;	// 8: like X
	BYTE MagicNumberL;	// 0x0C
	BYTE Dir;	// 0x0D
	BYTE NumberH;	// 0x0E
	BYTE Dis;	// 0x0F: not read by the S22 GS
	BYTE NumberL;	// 0x10
	BYTE TargetPos;	// 0x11
	BYTE MagicKey;	// 0x12
};
#pragma pack (pop)
static_assert(sizeof(PMSG_DURATION_MAGIC_RECV) == 19, "PMSG_DURATION_MAGIC_RECV");

// C1 40 (was DF), S22 13 bytes before the targets: dump CGBeattackRecv 1405F7040 reads +3..+8 and the PMSG_BEATTACK list from +0x0D
// (1405F79A2); gObjMonsterMagicAttack 140429C70 builds it the same way
struct PMSG_BEATTACK_COUNT
{
	PBMSG_HEAD h;
	BYTE MagicNumberH;	// 3
	BYTE Count;	// 4
	BYTE MagicNumberL;	// 5
	BYTE X;	// 6
	BYTE Serial;	// 7
	BYTE Y;	// 8
	BYTE Reserved[4];	// 9..0x0C: not read by the S22 GS, 0 in the monster packets
};
static_assert(sizeof(PMSG_BEATTACK_COUNT) == 13, "PMSG_BEATTACK_COUNT");

struct PMSG_BEATTACK
{
	BYTE NumberH;	// 0
	BYTE MagicKey;	// 1
	BYTE NumberL;	// 2
};

struct PMSG_ACTIONRESULT
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	BYTE Dir;	// 5
	BYTE ActionNumber;	// 6
	BYTE TargetNumberH;	// 7
	BYTE TargetNumberL;	// 8
};

#pragma pack (1)

struct PMSG_RAGEATTACK_REQ
{
	PBMSG_HEAD h;
	BYTE NumberH;
	BYTE MagicNumberH;
	BYTE NumberL;
	BYTE MagicNumberL;
	BYTE Empty;
};
#pragma pack ()

// S22 layout - dump GCKillPlayerExpSend 1405F4280 (C3 9C, 15 bytes, 64-bit exp big endian)
#pragma pack (1)
struct PMSG_KILLPLAYER_EXT
{
	PBMSG_HEAD h;	// C3:9C
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	BYTE Exp[8];	// 5 - big endian
	BYTE DamageH;	// D
	BYTE DamageL;	// E
};
#pragma pack ()

static_assert(sizeof(PMSG_KILLPLAYER_EXT) == 15, "S22 PMSG_KILLPLAYER_EXT must be 15 bytes");

inline void KillExpSet(PMSG_KILLPLAYER_EXT& pMsg, UINT64 exp)
{
	for ( int i = 0; i < 8; i++ )
	{
		pMsg.Exp[i] = (BYTE)(exp >> (8 * (7 - i)));
	}
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Send Warehouse Info Packet
 *	Direction : GameServer -> Client
 *  Code      : 0xC3
 *	HeadCode  : 0x30
 */
struct PMSG_TALKRESULT	// S22 C3 A7, 13 bytes (dump: every NPC talk answer is C3 0D A7)
{
	PMSG_TALKRESULT() { memset(this, 0, sizeof(*this)); }

	PBMSG_HEAD h;
	unsigned char result;	// 3
	BYTE level1;	// 4
	BYTE level2;	// 5
	BYTE level3;	// 6
	BYTE level4;	// 7
	BYTE level5;	// 8
	BYTE level6;	// 9
	BYTE level7;	// A
	BYTE btTabCount;	// B - result 0 (shop): tabs of the shop, read by the client main (0x1037FAD -> CGFxNpcShop SetAvailableTabs)
	BYTE btUnkC;	// C
};

static_assert(sizeof(PMSG_TALKRESULT) == 13, "PMSG_TALKRESULT must be 13 bytes");

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Result Packet
 *	Direction : GameServer -> Client
 *  Code     : 0xC1
 *	HeadCode : 0xF3
 *	SubCode  : 0x02
 */
struct PMSG_RESULT
{
	PBMSG_HEAD h;
	unsigned char subcode;	// 3
	unsigned char result;	// 4
};

/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet to Send Blod Castle State
 *	Direction : GameServer -> Client
 *	Code      : 0xC1
 *	HeadCode  : 0x9B
 */
struct PMSG_STATEBLOODCASTLE
{
	PBMSG_HEAD h;	// C1:9B
	BYTE btPlayState;		// 3
	WORD wRemainSec;	// 4
	WORD wMaxKillMonster;	// 6
	WORD wCurKillMonster;	// 8
	WORD wUserHaveWeapon;	// A
	BYTE btWeaponNum;	// C
};

struct PMSG_KILLCOUNT
{
	PBMSG_HEAD2 h;
	BYTE btKillCount;
};



#pragma pack (1)
// S22 layout - dump GCDamageSend 1405F3FB0 / CChaosCastle::GiveUserDamage 1403677E0 (C1 A2, 28 bytes)
struct PMSG_ATTACKRESULT
{
	PBMSG_HEAD h;	// C1:A2
	BYTE NumberH;	// 3 (0x80 = MSB flag)
	BYTE NumberL;	// 4
	BYTE Pad5[3];	// 5
	int Damage;	// 8
	BYTE DamageTypeH;	// C
	BYTE DamageTypeL;	// D
	BYTE btShieldDamageH;	// E
	BYTE btShieldDamageL;	// F
	BYTE btFlag;	// 10 (8th argument of GCDamageSend)
	BYTE Pad11[3];	// 11
	int ShieldDamage;	// 14
	WORD wAttackerIndex;	// 18 (only to a mobile client, obj+5160 == 1)
	BYTE Pad1A[2];	// 1A
};
static_assert(sizeof(PMSG_ATTACKRESULT) == 28, "PMSG_ATTACKRESULT must be 28 bytes");
#pragma pack ()

// S22 layout - dump GCElementalDamageSend 140606AE0 (C1 D8, 24 bytes): attacker index dropped, target life/SD added
struct PMSG_ELEMENTALDAMAGE
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	BYTE btElement;	// 5
	BYTE Pad6[2];
	DWORD Damage;	// 8
	BYTE btDamageType;	// C
	BYTE PadD[3];
	int iTargetLife;	// 10
	int iTargetShield;	// 14
};

static_assert(sizeof(PMSG_ELEMENTALDAMAGE) == 24, "S22 PMSG_ELEMENTALDAMAGE must be 24 bytes");
#pragma pack (1)
struct PMSG_PENTAGRAMJEWEL_INFO
{
	PWMSG_HEAD2 h;
	BYTE btResult;
	BYTE btJewelCnt;
	BYTE btJewelPos;
};

struct PMSG_REQ_IN_PENTAGRAM_JEWEL
{
	PBMSG_HEAD2 h;
	int iPentagramPos;
	int iJewelPos;
};

#pragma pack (1)
// S22 layout - dump GCAnsInJewelPentagramItem 14060C0D0 (C1 C5:06, 23 bytes): the jewel position is sent as 0,
// the errtel set option was added at the end
struct PMSG_ANS_IN_PENTAGRAM_JEWEL
{
	PBMSG_HEAD2 h;	// C1:C5:06
	BYTE btResult;	// 4
	BYTE btJewelPos;	// 5 (always 0)
	BYTE btJewelIndex;	// 6
	BYTE btMainAttribute;	// 7
	BYTE btItemType;	// 8
	WORD wItemIndex;	// 9
	BYTE btLevel;	// B
	BYTE btRank1OptionNum;	// C
	BYTE btRank1Level;	// D
	BYTE btRank2OptionNum;	// E
	BYTE btRank2Level;	// F
	BYTE btRank3OptionNum;	// 10
	BYTE btRank3Level;	// 11
	BYTE btRank4OptionNum;	// 12
	BYTE btRank4Level;	// 13
	BYTE btRank5OptionNum;	// 14
	BYTE btRank5Level;	// 15
	BYTE btSetOption;	// 16
};
static_assert(sizeof(PMSG_ANS_IN_PENTAGRAM_JEWEL) == 23, "PMSG_ANS_IN_PENTAGRAM_JEWEL must be 23 bytes");
#pragma pack ()

struct PMSG_PENTAGRAM_JEWEL_INOUT
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

#pragma pack (push, 1)
struct PMSG_REQ_OUT_PENTAGRAM_JEWEL	// C1 61:56 (was EC:01) - dump CGReqOutJewelPentagramItem 14060C1F0
{
	PBMSG_HEAD2 h;
	int iPentagramPos;	// 4
	BYTE btSocketIndex;	// 8
	int iBlessItemPos;	// 9: S22, inventory position of a Blessing of Spirit (14,320) or -1
};
#pragma pack (pop)
static_assert(sizeof(PMSG_REQ_OUT_PENTAGRAM_JEWEL) == 13, "PMSG_REQ_OUT_PENTAGRAM_JEWEL");

struct PMSG_ANS_OUT_PENTAGRAM_JEWEL
{
	PBMSG_HEAD2 h;
	BYTE Result;
	BYTE btJewelPos;
	BYTE btJewelDBIndex;
};

#pragma pack ()

struct PMSG_RECV_POSISTION_SET
{
	PBMSG_HEAD h;	// C1:D6
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	BYTE X;	// 5
	BYTE Y;	// 6
};

#pragma pack (1)
// S22 layout - dump GCEquipmentChange 1405DACD0 / CGInventoryItemMove 1405D5F14 / CBloodCastle::DropItemDirectly (C1 25, 24 bytes)
struct PMSG_USEREQUIPMENTCHANGED
{
	PBMSG_HEAD h;	// C1:25
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	BYTE ItemInfo[MAX_ITEM_INFO];	// 5
	BYTE Element;	// 14
	BYTE Pad21;	// 15
	BYTE WingCoreType;	// 16 (dump 1404BBE80)
	BYTE WingCoreLevel;	// 17
};
static_assert(sizeof(PMSG_USEREQUIPMENTCHANGED) == 24, "PMSG_USEREQUIPMENTCHANGED must be 24 bytes");
#pragma pack ()

void GCFillEquipmentWingCore(int aIndex, BYTE & btType, BYTE & btLevel);	// dump 1404BBE80

struct PMSG_SERVERCMD
{
	PBMSG_HEAD h;
	BYTE subcode;	// 3
	BYTE CmdType;	// 4
	BYTE X;	// 5
	BYTE Y;	// 6
};

struct PMSG_ITEMTHROW_RESULT
{
	PBMSG_HEAD h;	// C1:23
	unsigned char Result;	// 3
	BYTE Ipos;	// 4
};

struct PMSG_INVENTORYLISTCOUNT
{
	PWMSG_HEAD h;	// C4:F3:10
	BYTE subcode;	// 4
	BYTE Count;	// 5
};

struct PMSG_INVENTORYLIST
{
	BYTE Pos;	// 0
	BYTE ItemInfo[MAX_ITEM_INFO];	// 1
};

struct PMSG_GUILDCREATED_RESULT
{
	PBMSG_HEAD h;	// C1:56
	BYTE Result;	// 3
	BYTE btGuildType;	// 4
};

struct PMSG_SIMPLE_GUILDVIEWPORT_COUNT
{
	PWMSG_HEAD h;	// C2:65
	BYTE Count;	// 4
};

struct PMSG_SIMPLE_GUILDVIEWPORT
{
	int GuildNumber;	// 0
	BYTE btGuildStatus;	// 4
	BYTE btGuildType;	// 5
	BYTE btGuildRelationShip;	// 6
	BYTE NumberH;	// 7
	BYTE NumberL;	// 8
	BYTE btOwnerStatus; //9 season4 add-on
};

struct PMSG_RECVMOVE
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	BYTE X;	// 5
	BYTE Y;	// 6
	BYTE Path;	// 7
};

struct PMSG_MAGICATTACK_RESULT
{
	PBMSG_HEAD h;
	BYTE SourceNumberH;
	BYTE SourceNumberL;
	BYTE MagicNumberH;
	BYTE MagicNumberL;
	BYTE TargetNumberH;
	BYTE TargetNumberL;
};

struct PMSG_SET_DEVILSQUARE
{
	PBMSG_HEAD h;	// C1:92
	BYTE Type;	// 3
};

struct PMSG_GUILD_ASSIGN_STATUS_RESULT
{
	PBMSG_HEAD h;	// C1:E1
	BYTE btType;	// 3
	BYTE btResult;	// 4
	char szTagetName[10];	// 5
};

struct PMSG_GUILD_ASSIGN_TYPE_RESULT
{
	PBMSG_HEAD h;	// C1:E2
	BYTE btGuildType;	// 3
	BYTE btResult;	// 4
};

//////////////////////////////////////////////////////////////////////////////
//::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
//////////////////////////////////////////////////////////////////////////////

#pragma pack (1)
struct PMSG_CLIENTTIME	// C1 B0 (was 0x0E), S22 41 bytes - dump CGLiveClient 1405CE430
{
	PBMSG_HEAD h;
	BYTE btUnk3[12];	// 3: not read by the S22 GS (the 9.5 tick was here)
	WORD AttackSpeed;	// 0x0F
	WORD Agility;	// 0x11: not read by the S22 GS
	WORD MagicSpeed;	// 0x13
	char Version[16];	// 0x15: "22.1.1.0 T4"
	DWORD dwHWIDCrc;	// 0x25: CRC of the login HWID (TODO(S22), see CGLiveClient)
};
#pragma pack ()
static_assert(sizeof(PMSG_CLIENTTIME) == 41, "PMSG_CLIENTTIME");

#pragma pack(1)
#pragma pack()



struct PMSG_CHATDATA
{
	PBMSG_HEAD h;	//	
	char chatid[10];	//	3
	char chatmsg[90];	//	D
};


struct PMSG_CHATDATA_NUMBER
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	char chatmsg[90];	// 5
};

// C1:02 whisper, client <-> GameServer: S22 75-byte packet (dump CGChatWhisperRecv 1405CFD30, DGServerGroupWhisperRecv 1403D7800)
struct PMSG_CHATDATA_WHISPER
{
	PBMSG_HEAD h;	// C1:02
	char id[10];	// 3
	char chatmsg[62];	// D
};
static_assert(sizeof(PMSG_CHATDATA_WHISPER) == 75, "PMSG_CHATDATA_WHISPER size");

struct PMSG_CLIENTCLOSE
{
	PBMSG_HEAD h;
	BYTE SubCode;	// 3
	BYTE Flag;	// 4
};


struct PMSG_CLIENTMSG
{
	PBMSG_HEAD h;
	BYTE SubCode;	// 3
	BYTE Flag;	// 4
	BYTE subFlag;	// 5
};


struct PMSG_CHARCREATE
{
	PBMSG_HEAD h;
	BYTE subcode;	// 3
	char Name[10];	// 4
	BYTE ClassSkin;	// E
};


struct PMSG_CHARDELETE
{
	PBMSG_HEAD h;
	BYTE subcode;	// 3
	char Name[10];	// 4
	char LastJoominNumber[20];	// E
};


// Client -> GS C1:B7:15: 10-byte name and the BattleCore selection slot.
struct PMSG_CHARMAPJOIN
{
	PBMSG_HEAD2 h; // C1:B7:15
	char Name[10];	// 4
	BYTE btSlotIndex;
};


// GS -> original S22 client/DLL resource updates; IPos FE=max, FF=current.
// HP/SD duplicate the 32-bit values read by the DLL at 10h/14h; Pad8 is reserved.
// Mana/AG retain the main's legacy byte pairs and the DLL's complete values at 8h/Ch.
#pragma pack(push, 1)
struct PMSG_REFILL
{
	PBMSG_HEAD h;	// C1:DF
	BYTE IPos;	// 3
	int Life;	// 4
	BYTE Pad8[4];	// 8
	int Shield;	// C
	int Life2;	// 10
	int Shield2;	// 14
};

struct PMSG_MANASEND
{
	PBMSG_HEAD h;	// C1:27
	BYTE IPos;	// 3
	BYTE ManaH;	// 4
	BYTE ManaL;	// 5
	BYTE BPH;	// 6
	BYTE BPL;	// 7
	int IGCMana;	// 8
	int IGCBP;	// C
};
#pragma pack(pop)

struct PMSG_LVPOINTADD
{
	PBMSG_HEAD h;
	BYTE subcode;	// 3
	BYTE Type;	// 4
};

#pragma pack (1)
// S22 layout - dump CGLevelUpPointAdd 1405D1F80 (C1 41:50, 24 bytes)
struct PMSG_LVPOINTADDRESULT
{
	PBMSG_HEAD2 h;	// C1:41:50
	BYTE ResultType;	// 4
	BYTE Pad5;	// 5
	WORD MaxLifeAndMana;	// 6
	WORD wMaxShield;	// 8
	WORD MaxBP;	// A
	int IGCMaxLifeAndMana;	// C
	int IGCMaxShield;	// 10
	int IGCMaxBP;	// 14
};
static_assert(sizeof(PMSG_LVPOINTADDRESULT) == 24, "PMSG_LVPOINTADDRESULT must be 24 bytes");
#pragma pack ()

#pragma pack (1)
// S22 main_dump.exe sub_1023D1D/sub_160D2C3: packed41 bytes, including seven existing main preferences.
// Local original-defect correction: GS sub_1405D2A00 emitted40 and read/write offsets disagreed with the paired original main; original DLL is transparent.
struct PMSG_SKILLKEY
{
	PBMSG_HEAD2 h;	// S2C C1:41:13; C2S C1:B7:06
	BYTE SkillKey[20];	// 04..17
	BYTE GameOption;	// 18
	BYTE SwitchModeTime;	// 19: minutes, main preference
	BYTE ScreenRefreshTime;	// 1A: main AS value, no inferred time unit
	BYTE QkeyDefine;	// 1B
	BYTE WkeyDefine;	// 1C
	BYTE EkeyDefine;	// 1D
	BYTE RkeyDefine;	// 1E
	BYTE ChatWindow;	// 1F
	int QWERLevel;	// 20..23: existing32-bit conversion contract
	BYTE MenuOrder[5];	// 24..28: main menu indices; no PlayGuide level/flag here
};
#pragma pack ()

// S22 GS sub_1406540C0, instructions140654291/1406544E3 -> main: C1:BA, ten bytes with native alignment.
// Self and viewport update for Nova charge; padding5/9 is zeroed by the sender, not additional fields.
struct PMSG_EX_SKILL_COUNT
{
	PBMSG_HEAD h;	// C1:BA
	BYTE NumberH;	// 3: high byte of the caster index.
	BYTE NumberL;	// 4: low byte of the caster index.
	WORD Type;	// 6: skill40 or392 for charging updates.
	BYTE Count;	// 8: lowBYTE(elapsed milliseconds/500), then clamped to12.
};

struct PMSG_ITEMGETREQUEST
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
};


struct PMSG_ITEMTHROW
{
	PBMSG_HEAD h;
	BYTE px;	// 3
	BYTE py;	// 4
	BYTE Ipos;	// 5
};


struct PMSG_INVENTORYITEMMOVE	// S22 (dump CGInventoryItemMove): WORD positions, 15 byte item
{
	PBMSG_HEAD h;
	BYTE sFlag;	// 3
	WORD source_item_num;	// 4
	BYTE sItemInfo[MAX_ITEM_INFO];	// 6
	BYTE tFlag;	// 15
	WORD target_item_num;	// 16
};


struct PMSG_TALKREQUEST
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
};


#pragma pack (1)
struct PMSG_REQ_USE_ITEMBAG	// C1 D0:F2
{
	PBMSG_HEAD2 h;
	WORD wPos;	// 4
	BYTE btSource;	// 6 - 21 event inventory, else inventory
};

struct PMSG_ANS_USE_ITEMBAG	// C1 D0:F2, 12 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 0 ok, FF not a bag, FE no space, FD too much zen, FC event inventory closed, 2 item created (with the type)
	BYTE btPad[3];	// 5 - 0xFF with the FF of a failed 214 insert (the dump writes a dword -1)
	int iItemType;	// 8 - created item (ItemSerialCreateRecv 214, dump 1403BD823)
};

struct PMSG_RUUD_UPDATE	// C1 D0:F1, 16 bytes (dump 140619520)
{
	PBMSG_HEAD2 h;
	int iTotalRuud;	// 4
	int iObtainRuud;	// 8
	BYTE btObtainNotiSend;	// C
	BYTE unkD[3];
};
#pragma pack ()

struct PMSG_BUYREQUEST	// S22 (dump GameProtocol::CGBuyRequestRecv)
{
	PBMSG_HEAD h;
	BYTE Pos;	// 3
	BYTE Tab;	// 4 - 1..5, the open tab
	BYTE Count;	// 5 - stack count (items of KindB 51, up to 8)
};


#pragma pack (push, 1)
struct PMSG_SELLREQUEST	// C1 4A (was 0x33) - dump CGSellRequestRecv 1405DF070
{
	PBMSG_HEAD h;
	BYTE Pos;	// 3
	BYTE btInventoryType;	// 4: S22, != 0 sells from the event inventory (1405E115F)
};
#pragma pack (pop)
static_assert(sizeof(PMSG_SELLREQUEST) == 5, "PMSG_SELLREQUEST");


struct PMSG_ITEMDURREPAIR
{
	PBMSG_HEAD h;
	BYTE Position;	// [0xFF:Repair ALL] 3
	BYTE Requestpos;	// 4
};


struct PMSG_TRADE_REQUEST
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
};

struct PMSG_USE_STAT_FRUIT 
{
	PBMSG_HEAD h;
	BYTE result;
	WORD btStatValue;
	BYTE btFruitType;
};

struct PMSG_TRADE_RESPONSE
{
	PBMSG_HEAD h;	// C1:37
	BYTE Response;	// 3
	BYTE Id[10];	// 4
	WORD Level;	// E
	int GuildNumber;	// 10
};


struct PMSG_TRADE_GOLD
{
	PBMSG_HEAD h;
	DWORD Money;	// 4
};


struct PMSG_TRADE_OKBUTTON
{
	PBMSG_HEAD h;	// C1:3C
	BYTE Flag;	// 3
};

struct PMSG_PARTYREQUEST
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
};


struct PMSG_PARTYREQUESTRESULT
{
	PBMSG_HEAD h;
	BYTE Result;	// 3
	BYTE NumberH;	// 4
	BYTE NumberL;	// 5
};


struct PMSG_PARTYDELUSER
{
	PBMSG_HEAD h;
	BYTE Number;	// 3
	char szTargetName[MAX_ACCOUNT_LEN + 1];
};

// S22 layout - dump CGPartyList 1405E9DE0 / CGPartyListAll 1405EA160 (42 bytes, packed)
#pragma pack (1)
struct PMSG_PARTYLIST
{
	char szId[10];	// 0
	BYTE Number;	// A
	short wMasterLevel;	// B - PlayerData+96 (only filled by CGPartyListAll in the dump)
	WORD MapNumber;	// D
	BYTE X;	// F
	BYTE Y;	// 10
	int Life;	// 11
	int MaxLife;	// 15
	int nServerChannel;	// 19
	int nMana;	// 1D
	int nMaxMana;	// 21
	BYTE btUnk37;	// 25 - always 0
	BYTE btMemberFlag;	// 26 - assists the MuHelper of the leader (party +152+slot)
	BYTE Pad39[3];
};
#pragma pack ()

static_assert(sizeof(PMSG_PARTYLIST) == 42, "S22 PMSG_PARTYLIST must be 42 bytes");

struct PMSG_PARTYLISTCOUNT
{
	PBMSG_HEAD h;	// C1:42
	BYTE Result;	// 3
	BYTE Count;	// 4
};


struct PMSG_GUILDJOINQ
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
};


struct PMSG_GUILDQRESULT
{
	PBMSG_HEAD h;
	BYTE Result;	// 3
	BYTE NumberH;	// 4
	BYTE NumberL;	// 5
};


struct PMSG_GUILDDELUSER
{
	PBMSG_HEAD h;
	char Name[10];	// 3
	char Password[20];	// D
};


struct PMSG_GUILDMASTERANSWER
{
	PBMSG_HEAD h;
	BYTE Result;	// 3
};


struct PMSG_GUILDINFOSAVE
{
	PBMSG_HEAD h;
	BYTE btGuildType;	// 3
	char GuildName[8];	// 4
	BYTE Mark[32];	// C
};


struct PMSG_GUILDWARSEND_RESULT
{
	PBMSG_HEAD h;
	BYTE Result;	// 3
};


struct PMSG_WAREHOUSEMONEYINOUT
{
	PBMSG_HEAD h;
	BYTE Type;	// [0x01:Deposit] [0x02:Withdraw] 3
	int Money;	// 4
};


struct PMSG_WAREHOUSEPASSSEND
{
	PBMSG_HEAD h;
	BYTE Type;	// [0x00:Open Warehouse] [0x01:Set Pass] [0x02:Delete Pass] 3
	short Pass;	// 4
	char LastJoominNumber[20];	// 6
};

#pragma pack (push, 1)
struct PMSG_CHAOSMIX	// C1 71 (dump GameProtocol::CGChaosBoxItemMixButtonClick 1405F1460)
{
	PBMSG_HEAD h;
	WORD MixID;	// 3 - CHAOS_TYPE (mix.bmd HeadCode)
	BYTE SubType;	// 5 - not read
	BYTE MixCount;	// 6 - 1, or the count of a mass mix
};
#pragma pack (pop)
static_assert(sizeof(PMSG_CHAOSMIX) == 7, "S22 chaos mix request is 7 bytes");

struct PMSG_MOVE
{
	PBMSG_HEAD h;	// C1:1D
	BYTE X;	// 3
	BYTE Y;	// 4
	BYTE Path[8];	// 5
};


struct PMSG_POSISTION_SET
{
	PBMSG_HEAD h;
	BYTE X;	// 3
	BYTE Y;	// 4
};

struct PMSG_ACTION
{
	PBMSG_HEAD h;
	BYTE Dir;	// 3
	BYTE ActionNumber;	// 4
	BYTE iTargetIndexH;	// 5
	BYTE iTargetIndexL;	// 6
};

struct PMSG_MAGICCANCEL 
{
	PBMSG_HEAD h;
	BYTE MagicNumberL;
	BYTE MagicNumberH;	// 3
	BYTE NumberH;	// 4
	BYTE NumberL;	// 5
};


struct PMSG_TELEPORT
{
	PBMSG_HEAD h;
	WORD MoveNumber;	// 3
	BYTE MapX;	// 4
	BYTE MapY;	// 5
};

struct PMSG_MAPMOVE_CHECKSUM
{
	PBMSG_HEAD2 h;
	DWORD dwKeyValue;
};

#pragma pack (1)
struct PMSG_REQ_MAPMOVE	// C1 8E:02 - dump CGReqMapMove 1405F6560
{
	PBMSG_HEAD2 h;
	DWORD dwBlockKey;	// 4
	WORD wMapIndex;	// 8
	BYTE btEventType;	// 10: S22, != 0xFF = warp to the event square of that event (CMoveCommand::MoveEventSquare 14054CF90)
};
#pragma pack ()
static_assert(sizeof(PMSG_REQ_MAPMOVE) == 11, "PMSG_REQ_MAPMOVE");

struct PMSG_ANS_MAPMOVE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

struct PMSG_TARGET_TELEPORT
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	BYTE MapX;	// 5
	BYTE MapY;	// 6
};

#pragma pack (1)
// S22 layout - dump CObjUseSkill::UseSkill 14058E290 / CannonTowerAct 14030D660 (C3 52, 12 bytes): target index added
struct PMSG_DURATION_MAGIC_SEND
{
	PBMSG_HEAD h;	// C3:52
	BYTE X;	// 3
	BYTE Y;	// 4
	BYTE Dir;	// 5
	BYTE MagicNumberH;	// 6
	BYTE NumberH;	// 7
	BYTE MagicNumberL;	// 8
	BYTE NumberL;	// 9
	BYTE TargetNumberH;	// A
	BYTE TargetNumberL;	// B
};
static_assert(sizeof(PMSG_DURATION_MAGIC_SEND) == 12, "PMSG_DURATION_MAGIC_SEND must be 12 bytes");
#pragma pack ()

struct PMSG_USEITEM
{
	PBMSG_HEAD h;
	BYTE inventoryPos;	// 3
	BYTE invenrotyTarget;	// 4
	BYTE btItemUseType;	// 5
};

struct PMSG_USEEXPANSIONITEM
{
	PBMSG_HEAD h;
	BYTE Result;
};

// S22 entry result, GS -> client; header/body retained from the existing owner.
#pragma pack(push, 1)
struct PMSG_RESULT_MOVEDEVILSQUARE
{
	PBMSG_HEAD h;	// C1:90
	BYTE Result;	// 3
};
#pragma pack(pop)

// S22 entry result, GS -> client; header/body retained from the existing owner.
#pragma pack(push, 1)
struct PMSG_RESULT_MOVEBLOODCASTLE
{
	PBMSG_HEAD h;	// C1:54 GS -> client, four-byte Blood Castle entry result
	BYTE Result;	// 3
};
#pragma pack(pop)

// S22 entry result, GS -> client; header/body retained from the existing owner.
#pragma pack(push, 1)
struct PMSG_RESULT_MOVECHAOSCASTLE
{
	PBMSG_HEAD2 h;	// C1:AF:01
	BYTE Result;	// 4
};
#pragma pack(pop)

struct PMSG_REQ_MOVEDEVILSQUARE
{
	PBMSG_HEAD h;
	BYTE SquareNumber;	// 3
	BYTE InvitationItemPos;	// 4
};






struct PMSG_EXCHANGE_EVENTCHIP
{
	PBMSG_HEAD h;
	BYTE btType;	// [0x00:Change Renas] [0x01:Change Stones]	3
};

struct PMSG_SETQUEST 
{
	PBMSG_HEAD h;	// C1:A1
	BYTE QuestIndex;	// 3
	BYTE State;	// 4
};

struct PMSG_REQ_MOVEBLOODCASTLE
{
	PBMSG_HEAD h;
	BYTE iBridgeNumber;	// 3
	BYTE iItemPos;	// 4
};

struct PMSG_ANS_ENTER_ON_QUESTNPC
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

struct PMSG_REQ_MOVECHAOSCASTLE
{
	PBMSG_HEAD2 h;
	BYTE iChaosCastleNumber;	// 4
	BYTE iItemPos;	// 5
};
struct PMSG_REQ_USEILLUSIONTEMPLESKILL
{
	PBMSG_HEAD2 h;
	BYTE MagicNumberH;
	BYTE MagicNumberL;
	BYTE btTargetObjIndexH;
	BYTE btTargetObjIndexL;
	BYTE btDis;
};

struct PMSG_REQ_REPOSUSER_IN_CC
{
	PBMSG_HEAD2 h;
	BYTE btPX;	// 4
	BYTE btPY;	// 5
};



struct PMSG_REQ_2ANV_LOTTO_EVENT
{
	PBMSG_HEAD h;
	char SERIAL1[5];	// 3
	char SERIAL2[5];	// 8
	char SERIAL3[5];	// D
};



struct PMSG_REQ_START_DUEL
{
	PBMSG_HEAD h;
	BYTE NumberH;	// 3
	BYTE NumberL;	// 4
	char szName[10];	// 5
};


struct PMSG_REQ_END_DUEL
{
	PBMSG_HEAD h;
};



struct PMSG_ANS_DUEL_OK
{
	PBMSG_HEAD h;
	bool bDuelOK;	// 3
	BYTE NumberH;	// 4
	BYTE NumberL;	// 5
	char szName[10];	// 6
};


struct PMSG_REQUEST_PET_ITEM_COMMAND
{
	PBMSG_HEAD h;
	BYTE PetType;	// 3
	BYTE Command;	// 4
	BYTE NumberH;	// 5
	BYTE NumberL;	// 6
};


struct PMSG_REQUEST_PET_ITEMINFO
{
	PBMSG_HEAD h;
	BYTE PetType;	// 3
	BYTE InvenType;	// 4
	BYTE nPos;	// 5
};

#define MAX_SHOP_BUY_COUNT	8	// dump CGBuyRequestRecv: stack count of the items of KindB 51

#pragma pack (1)
struct PMSG_BUYRESULT_ITEM
{
	BYTE Pos;
	BYTE ItemInfo[MAX_ITEM_INFO];
};

struct PMSG_BUYRESULT	// C1 CA (was 32): 5 bytes + Count entries (dump CGBuyRequestRecv / ItemSerialCreateRecv 222)
{
	PBMSG_HEAD h;
	BYTE Result;	// 3: 0 bought, 0xFF failed
	BYTE Count;	// 4
	PMSG_BUYRESULT_ITEM Item[MAX_SHOP_BUY_COUNT];	// 5
};
#pragma pack ()

struct PMSG_REQ_GUILDVIEWPORT
{
	PBMSG_HEAD h;
	int GuildNumber;	// 4
};

struct PMSG_SHOPITEMCOUNT
{
	PWMSG_HEAD h;	// C2:31
	BYTE Type;	// 4
	BYTE count;	// 5
};

struct PMSG_GUILD_ASSIGN_STATUS_REQ
{
	PBMSG_HEAD h;
	BYTE btType;	// 3
	BYTE btGuildStatus;	// 4
	char szTagetName[10];	// 5
};



#pragma pack (push, 1)
struct PMSG_RELATIONSHIP_JOIN_BREAKOFF_REQ	// C1 9F (was E5), S22 16 bytes - dump CGRelationShipReqJoinBreakOff 140601410
{
	PBMSG_HEAD h;	// C1:9F
	BYTE btRelationShipType;	// 3
	BYTE btRequestType;	// 4
	BYTE btTargetUserIndexH;	// 5
	BYTE btTargetUserIndexL;	// 6
	BYTE btByGuildName;	// 7: S22, 1 = hostility request to the guild named in szGuildName (its connected master)
	char szGuildName[8];	// 8
};
#pragma pack (pop)
static_assert(sizeof(PMSG_RELATIONSHIP_JOIN_BREAKOFF_REQ) == 16, "PMSG_RELATIONSHIP_JOIN_BREAKOFF_REQ");


#pragma pack (1)
// S22 layout - dump CGRelationShipReqJoinBreakOff 140601A5F (C1 A9, 17 bytes; bytes 7..16 are zero)
struct PMSG_RELATIONSHIP_JOIN_BREAKOFF_SEND
{
	PBMSG_HEAD h;	// C1:A9
	BYTE btRelationShipType;	// 3
	BYTE btRequestType;	// 4
	BYTE btTargetUserIndexH;	// 5
	BYTE btTargetUserIndexL;	// 6
	BYTE Pad7[10];	// 7
};
static_assert(sizeof(PMSG_RELATIONSHIP_JOIN_BREAKOFF_SEND) == 17, "PMSG_RELATIONSHIP_JOIN_BREAKOFF_SEND must be 17 bytes");
#pragma pack ()

struct PMSG_RELATIONSHIP_JOIN_BREAKOFF_ANS
{
	PBMSG_HEAD h;	// C1:E6
	BYTE btRelationShipType;	// 3
	BYTE btRequestType;	// 4
	BYTE btResult;	// 5
	BYTE btTargetUserIndexH;	// 6
	BYTE btTargetUserIndexL;	// 7
};


struct PMSG_UNIONLIST_REQ {

  

  
  PBMSG_HEAD h;

  

  

  

  

  
};

struct PMSG_KICKOUT_UNIONMEMBER_REQ
{
	PBMSG_HEAD2 h;
	char szTargetGuildName[8];	// 4
};


#pragma pack (push, 1)
struct PMSG_REQ_MAPSERVERAUTH	// C1 F7:01 (was B1:01), S22 80 bytes - dump CGReqMapSvrAuth
{
	PBMSG_HEAD2 h;
	char szAccountID[12];	// 4
	char szCharName[12];	// 0x10: copied to obj+0xEDC
	int iLanguage;	// 0x1C: S22, obj+0x28 language when valid (1404F9190)
	int iJoinAuthCode1;	// 0x20
	int iJoinAuthCode2;	// 0x24
	int iJoinAuthCode3;	// 0x28
	int iJoinAuthCode4;	// 0x2C
	int iTickCount;	// 0x30: TODO(S22) not read by native code (9.5 order kept)
	BYTE btCliVersion[5];	// 0x34
	BYTE btCliSerial[16];	// 0x39
	BYTE btPad49[3];	// 0x49
	int iPlatform;	// 0x4C: S22, 0 PC / 1 mobile, copied to obj+0x1428 (m_iHandshakePlatform)
};
#pragma pack (pop)
static_assert(sizeof(PMSG_REQ_MAPSERVERAUTH) == 80, "PMSG_REQ_MAPSERVERAUTH");

struct PMSG_REQ_CASTLESIEGESTATE
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_REGCASTLESIEGE
{
	PBMSG_HEAD2 h;  
};

struct PMSG_REQ_GIVEUPCASTLESIEGE
{
	PBMSG_HEAD2 h;
	BYTE btGiveUp;
};

struct PMSG_REQ_GUILDREGINFO
{
	PBMSG_HEAD2 h;
};

struct CSP_ANS_GUILDREGINFO
{
	PBMSG_HEAD2 h;
	int iResult;	// 4
	WORD wMapSvrNum;	// 8
	int iIndex;	// C
	char szGuildName[8];	// 10
	int iRegMarkCount;	// 18
	BYTE bIsGiveUp;	// 1C
	BYTE btRegRank;	// 1D
};

struct PMSG_REQ_REGGUILDMARK
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;
};

struct CSP_ANS_GUILDREGMARK
{
	struct PBMSG_HEAD2 h;
	int iResult;
	WORD wMapSvrNum;
	int iIndex;
	char szGuildName[8];
	int iItemPos;
	int iRegMarkCount;
};

struct PMSG_REQ_NPCBUY
{
	PBMSG_HEAD2 h;
	int iNpcNumber;
	int iNpcIndex;
};

struct PMSG_REQ_NPCREPAIR
{
	PBMSG_HEAD2 h;
	int iNpcNumber;
	int iNpcIndex;
};

struct PMSG_REQ_NPCUPGRADE
{
	PBMSG_HEAD2 h;
	int iNpcNumber;
	int iNpcIndex;
	int iNpcUpType;
	int iNpcUpValue;
};

struct PMSG_REQ_TAXMONEYINFO
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_TAXRATECHANGE
{
	PBMSG_HEAD2 h;
	BYTE btTaxType;
	BYTE btTaxRate1;
	BYTE btTaxRate2;
	BYTE btTaxRate3;
	BYTE btTaxRate4;
};

struct PMSG_REQ_MONEYDRAWOUT
{
	PBMSG_HEAD2 h;
	BYTE btMoney1;
	BYTE btMoney2;
	BYTE btMoney3;
	BYTE btMoney4;
};

struct PMSG_REQ_CSGATEOPERATE
{
	PBMSG_HEAD2 h;
	BYTE btOperate;
	BYTE btIndex1;
	BYTE btIndex2;
};

struct PMSG_REQ_CSHUNTZONEENTER
{
	PBMSG_HEAD2 h;
	BYTE btHuntZoneEnter;
};

struct PMSG_REQ_NPCDBLIST
{
	PBMSG_HEAD h;
	BYTE btMonsterCode;
};

struct PMSG_REQ_CSREGGUILDLIST
{
	PBMSG_HEAD h;
};

struct PMSG_REQ_CSATTKGUILDLIST
{
	PBMSG_HEAD h;
};

struct PMSG_REQ_USEWEAPON
{
	PBMSG_HEAD2 h;
	BYTE btObjIndexH;
	BYTE btObjIndexL;
	BYTE btTargetIndex;
};

struct PMSG_REQ_WEAPON_DAMAGE_VALUE
{
	PBMSG_HEAD2 h;
	BYTE btObjIndexH;
	BYTE btObjIndexL;
};

struct PMSG_REQ_GUILDMARK_OF_CASTLEOWNER
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_CRYWOLF_INFO
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_CRYWOLF_ALTAR_CONTRACT
{
	PBMSG_HEAD2 h;
	BYTE btObjIndexH;
	BYTE btObjIndexL;
};

struct PMSG_REQ_CRYWOLF_BENEFIT_PLUS_CHAOSRATE
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_KANTURU_STATE_INFO
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_ENTER_KANTURU_BOSS_MAP
{
	PBMSG_HEAD2 h;
};

struct CSP_ANS_CSINITDATA
{
	PWMSG_HEAD h;	// 0
	int iResult;		// 4
	WORD wMapSvrNum;	// 8
	WORD wStartYear;	// a
	BYTE btStartMonth;	// c
	BYTE btStartDay;	// d
	WORD wEndYear; // e
	BYTE btEndMonth; // 10
	BYTE btEndDay;	// 11
	BYTE btIsSiegeGuildList;	// 12
	BYTE btIsSiegeEnded;	// 13
	BYTE btIsCastleOccupied;	// 14
	char szCastleOwnGuild[8]; // 15
	__int64 i64CastleMoney; // 20
	int iTaxRateChaos; // 28
	int iTaxRateStore; // 2c
	int iTaxHuntZone; // 30
	int iFirstCreate; // 34
	int iCount; // 38
};

struct CSP_CSINITDATA
{
	int iNpcNumber; // 0
	int iNpcIndex; // 4
	int iNpcDfLevel; // 8
	int iNpcRgLevel; // c
	int iNpcMaxHp; // 10
	int iNpcHp; // 14
	BYTE btNpcX; // 18
	BYTE btNpcY; // 19
	BYTE btNpcDIR; // 1a
};

struct CSP_CALCREGGUILDLIST
{
	char szGuildName[8]; // 0
	int iRegMarkCount; // 8
	int iGuildMemberCount; // c
	int iGuildMasterLevel; // 10
	int iSeqNum; // 14
};

struct CSP_CSGUILDUNIONINFO
{
	char szGuildName[8]; // 0
	int iCsGuildID; // 8
};

struct CSP_CSLOADTOTALGUILDINFO
{
	char szGuildName[8]; // 0
	int iCsGuildID; // 8
	int iGuildInvolved; // c
	int iGuildScore; //10 season 2.5 add-on
};

struct PMSG_CSATTKGUILDLIST
{
	BYTE btCsJoinSide; // 0
	BYTE btGuildInvolved; // 1
	char szGuildName[8]; // 2
	int iGuildScore; //A season 2.5 add-on
};

struct CSP_ANS_NPCDATA
{
	PWMSG_HEAD h; // 0
	int iResult; // 4
	WORD wMapSvrNum; // 8
	int iIndex; // c
	int iCount; // 10
};

struct PMSG_ANS_NOTIFYCSSTART
{
	PBMSG_HEAD2 h; // 0
	BYTE btStartState; // 4
};

struct PMSG_REQ_MOVE_TO_CASTLE_HUNTZONE
{
    PBMSG_HEAD2 h;
    int iPrice;
};

struct PMSG_ANS_CASTLESIEGESTATE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	char cCastleSiegeState;
	BYTE btStartYearH;
	BYTE btStartYearL;
	BYTE btStartMonth;
	BYTE btStartDay;
	BYTE btStartHour;
	BYTE btStartMinute;
	BYTE btEndYearH;
	BYTE btEndYearL;
	BYTE btEndMonth;
	BYTE btEndDay;
	BYTE btEndHour;
	BYTE btEndMinute;
	BYTE btSiegeStartYearH;
	BYTE btSiegeStartYearL;
	BYTE btSiegeStartMonth;
	BYTE btSiegeStartDay;
	BYTE btSiegeStartHour;
	BYTE btSiegeStartMinute;
	char cOwnerGuild[8];
	char cOwnerGuildMaster[10];
	BYTE btStateLeftSec1;
	BYTE btStateLeftSec2;
	BYTE btStateLeftSec3;
	BYTE btStateLeftSec4;
};

struct PMSG_ANS_REGCASTLESIEGE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	char szGuildName[8];
};

struct PMSG_ANS_GIVEUPCASTLESIEGE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE btIsGiveUp;
	char szGuildName[8];
};

struct PMSG_ANS_GUILDREGINFO
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	char szGuildName[8];
	BYTE btGuildMark1;
	BYTE btGuildMark2;
	BYTE btGuildMark3;
	BYTE btGuildMark4;
	BYTE btIsGiveUp;
	BYTE btRegRank;
};

struct PMSG_ANS_REGGUILDMARK
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	char szGuildName[8];
	BYTE btGuildMark1;
	BYTE btGuildMark2;
	BYTE btGuildMark3;
	BYTE btGuildMark4;
};

struct PMSG_ANS_NPCBUY
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	int iNpcNumber;
	int iNpcIndex;
};

struct PMSG_ANS_NPCREPAIR
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	int iNpcNumber;
	int iNpcIndex;
	int iNpcHP;
	int iNpcMaxHP;
};

struct PMSG_ANS_NPCUPGRADE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	int iNpcNumber;
	int iNpcIndex;
	int iNpcUpType;
	int iNpcUpValue;
};

struct PMSG_ANS_TAXMONEYINFO
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE btTaxRateChaos;
	BYTE btTaxRateStore;
	BYTE btMoney1;
	BYTE btMoney2;
	BYTE btMoney3;
	BYTE btMoney4;
	BYTE btMoney5;
	BYTE btMoney6;
	BYTE btMoney7;
	BYTE btMoney8;
};

struct PMSG_ANS_TAXRATECHANGE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE btTaxType;
	BYTE btTaxRate1;
	BYTE btTaxRate2;
	BYTE btTaxRate3;
	BYTE btTaxRate4;
};

struct PMSG_ANS_MONEYDRAWOUT
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE btMoney1;
	BYTE btMoney2;
	BYTE btMoney3;
	BYTE btMoney4;
	BYTE btMoney5;
	BYTE btMoney6;
	BYTE btMoney7;
	BYTE btMoney8;
};

struct PMSG_ANS_CSGATESTATE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE btIndex1;
	BYTE btIndex2;
};

struct PMSG_ANS_CSGATEOPERATE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE btOperate;
	BYTE btIndex1;
	BYTE btIndex2;
};

struct PMSG_ANS_CSGATECURSTATE
{
	PBMSG_HEAD2 h;
	BYTE btOperate;
	BYTE btIndex1;
	BYTE btIndex2;
};

struct PMSG_ANS_NOTIFYSWITCHPROC
{
	PBMSG_HEAD2 h;
	BYTE btIndex1;
	BYTE btIndex2;
	BYTE btUserIndex1;
	BYTE btUserIndex2;
	BYTE btSwitchState;
};

struct PMSG_ANS_NOTIFYCROWNPROC
{
	PBMSG_HEAD2 h;
	BYTE btCrownState;
	DWORD dwAccumulatedCrownAccessTime;
};

struct PMSG_ANS_NPCDBLIST
{
	PWMSG_HEAD h;
	BYTE btResult;
	int iCount;
};

struct PMSG_ANS_CSATTKGUILDLIST
{
	PWMSG_HEAD h;
	BYTE btResult;
	int iCount;
};

struct PMSG_NOTIFY_OBJECT_CREATION_STATE
{
	struct PBMSG_HEAD2 h;
	BYTE btObjIndexH;
	BYTE btObjIndexL;
	BYTE btCreationState;
};

struct PMSG_ANS_MOVE_TO_CASTLE_HUNTZONE
{
    PBMSG_HEAD2 h; // +0x0(0x4)
    BYTE btResult; // +0x4(0x1)
};

struct PMSG_ANS_GUILDMARK_OF_CASTLEOWNER
{
	PBMSG_HEAD2 h;	// C1:B9:02
	BYTE GuildMarkOfCastleOwner[32];	// 4
};

struct PMSG_ANS_USEWEAPON
{
	PBMSG_HEAD2 h;	// C1:B7:01
	BYTE btResult;	// [1:Attacker] [2:Targets]	4
	BYTE btObjIndexH;	// 5
	BYTE btObjIndexL;	// 6
	BYTE btWeaponType;	// [1:Slingshot attack] [2:Slingshot defense]	7
	BYTE btPointX;	// 8
	BYTE btPointY;	// 9
};

struct PMSG_ANS_CSHUNTZONEENTER
{
	PBMSG_HEAD2 h;	// C1:B2:1F
	BYTE btResult;	// 4
	BYTE btHuntZoneEnter;	// 5
};

struct PMSG_ANS_NOTIFYCSPROGRESS
{
	PBMSG_HEAD2 h;	// C1:B2:18
	BYTE btCastleSiegeState;	// 4
	BYTE szGuildName[8];	// 5
};

struct PMSG_ANS_CSLEFTTIMEALARM
{
	PBMSG_HEAD2 h;	// C1:B2:1E
	BYTE btHour;	// 4
	BYTE btMinute;	// 5
};

struct PMSG_REQ_LUCKYCOIN_REGISTER
{
	PBMSG_HEAD2 h;
};

struct PMSG_ANS_LUCKYCOIN_REGISTER
{
	PBMSG_HEAD2 h;
	unsigned char btResult;
	int iLuckyCoin;
};

struct PMSG_ANS_LUCKYCOININFO
{
	PBMSG_HEAD2 h;
	int iLuckyCoin;
};

struct PMSG_REQ_LUCKYCOIN_TRADE
{
	PBMSG_HEAD2 h;
	int iLuckyCoinTradeCount;
};

struct PMSG_MUBOT_SWITCH
{
	PBMSG_HEAD2 h;
	BYTE Status;
};

struct _tagPMSG_REQ_INVENTORY_EQUIPMENT_ITEM
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;
	BYTE btValue;
};

struct _tagPMSG_ANS_INVENTORY_EQUIPMENT_ITEM
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;
	BYTE btResult;
};

struct PMSG_MUBOT_USE	// C1 BF:51, 16 bytes
{
	PBMSG_HEAD2 h;
	WORD Time;	// 4 used minutes
	DWORD Money;	// 8
	BYTE Status;	// C 0 running, 1 stopped, 2 out of money
};

#pragma pack (1)
struct PMSG_ANS_LUCKYCOIN_TRADE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

// C2:AE, 517 bytes in S22 (dump 140531260)
struct PMSG_MUBOT_DATASAVE
{
	PWMSG_HEAD h;
	BYTE btUnk;	// 4
	BYTE MuBotData[MUBOT_DATA_SIZE];	// 5
};

#pragma pack ()



#pragma pack (1)

// S22 layout - dump GCTeleportSend 1405F6EB0 (C3 4C, 11 bytes)
#pragma pack (1)
struct PMSG_TELEPORT_RESULT
{
	PBMSG_HEAD h;	// C3:4C
	BYTE Unk;	// 3
	WORD Type;	// 4 - S22: 1 = warp (move number), 0 = teleport
	WORD MapNumber;	// 6
	BYTE MapX;	// 8
	BYTE MapY;	// 9
	BYTE Dir;	// A
};
#pragma pack ()

static_assert(sizeof(PMSG_TELEPORT_RESULT) == 11, "S22 PMSG_TELEPORT_RESULT must be 11 bytes");

struct PMSG_REQ_ENTER_DOPPELGANGER
{
	PBMSG_HEAD2 h; // C1:BF:0E client -> GS, five bytes
	BYTE btPos; // bag-relative position; add INVENTORY_BAG_START in int
};

struct PMSG_NOTIFY_ZONE_TIME
{
	PBMSG_HEAD2 h;
	BYTE m_btMsgType;
	BYTE m_btDayOfWeek;
	WORD m_wZoneIndex;
	DWORD m_dwRemainTime;
	DWORD m_dwRemainMonster;
};

//BYTE Packet[13] = {0xC1, 0x0D, 0xF7, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
struct PMSG_NOTIFY_ZONE_CLEAR	// C1 3A:02, 20 bytes (dump 1404D94E0)
{
	PBMSG_HEAD2 h;
	DWORD m_nType;	// 4 - 2 clear, 0 fail
	DWORD m_nRewardExp;	// 8
	int m_iRewardItem;	// C - Gremory Case reward, -1 none
	int m_iRewardCount;	// 10
};
struct PMSG_ENTER_ZONE_RESULT
{
	PBMSG_HEAD2 h;
	BYTE m_btResult;
	BYTE m_btDayOfWeek;
	BYTE m_btZoneIndex;
	BYTE m_btWeather;
	DWORD m_dwRemainTime;
};

struct PMSG_RAGEATTACK
{
	PBMSG_HEAD h;
	BYTE SourceNumberH;
	BYTE SourceNumberL;
	BYTE MagicNumberH;
	BYTE MagicNumberL;
	BYTE TargetNumberH;
	BYTE TargetNumberL;
};

#pragma pack (1)

struct PMSG_REQ_CRCDATA
{
	PBMSG_HEAD2 h;
	DWORD MainExe;
	DWORD IGCDLL;
	DWORD PlayerBMD;
	DWORD HackDB;
	DWORD SkillCRC;
};

#pragma pack ()

struct PMSG_OBJECT_LIFE_INFO
{
	PBMSG_HEAD2 h;
	BYTE ObjNumberH;
	BYTE ObjNumberL;
	BYTE MaxLifeHH;
	BYTE MaxLifeHL;
	BYTE MaxLifeLH;
	BYTE MaxLifeLL;
	BYTE CurLifeHH;
	BYTE CurLifeHL;
	BYTE CurLifeLH;
	BYTE CurLifeLL;
};

#pragma pack (1)
struct PMSG_PRICE_INFO
{
	PWMSG_HEAD h;	// C2:95
	BYTE subc;
	BYTE Type;	// 4
	BYTE count;	// 5
};

struct PMSG_PRICE_ITEM_LIST
{
	BYTE Pos;
	UINT64 SellPrice;
	UINT64 BuyPrice;
};

#pragma pack ()
// NewPVP Protocol
/************************************************************************/
/* STRUCTS BELOW FOR PROTOCOL CLIENT ONLY                               */
/************************************************************************/
typedef struct _tagPMSG_REQ_DUEL_INVITE
{
	PBMSG_HEAD2 h;
	BYTE NumberH;
	BYTE NumberL;
	char szName[MAX_ACCOUNT_LEN];
} PMSG_REQ_DUEL_INVITE, *LPPMSG_REQ_DUEL_INVITE;

typedef struct _tagPMSG_ANS_DUEL_ANSWER
{
	PBMSG_HEAD2 h;
	BYTE bDuelOK;
	BYTE NumberH;
	BYTE NumberL;
} PMSG_ANS_DUEL_ANSWER, *LPPMSG_ANS_DUEL_ANSWER;

typedef struct _tagPMSG_REQ_DUEL_EXIT
{
	PBMSG_HEAD2 h;
} PMSG_REQ_DUEL_EXIT, *LPPMSG_REQ_DUEL_EXIT;

typedef struct _tagPMSG_REQ_DUEL_JOINCNANNEL
{
	PBMSG_HEAD2 h;
	BYTE nChannelId;
} PMSG_REQ_DUEL_JOINCNANNEL, *LPPMSG_REQ_DUEL_JOINCNANNEL;

typedef struct _tagPMSG_REQ_DUEL_LEAVECNANNEL
{
	PBMSG_HEAD2 h;
	BYTE nChannelId;
} PMSG_REQ_DUEL_LEAVECNANNEL, *LPPMSG_REQ_DUEL_LEAVECNANNEL;

struct _tagPMSG_REQ_ARCA_BATTLE_JOIN
{
  PBMSG_HEAD2 h;
};

struct _tagPMSG_REQ_ARCA_BATTLE_ENTER
{
  PBMSG_HEAD2 h;
  char btEnterSeq;
};

struct _tagPMSG_REQ_ACHERON_ENTER
{
  PBMSG_HEAD2 h;
};

struct _tagPMSG_ANS_ACHERON_ENTER
{
  PBMSG_HEAD2 h;
  char btResult;
};

struct PMSG_REQ_MASTERLEVEL_SKILL
{
    PBMSG_HEAD2 h; //C1:F3:52
	int iMasterLevelSkill;
};

struct PMSG_SETAGILITYBUG
{
	PBMSG_HEAD h;
	BYTE subcode;
	BYTE value;
};

struct PMSG_CHAIN_MAGIC
{
	PBMSG_HEAD2 h;
	BYTE MagicNumberH;
	BYTE MagicNumberL;
	WORD wUserIndex;
	BYTE nCount;
};

struct PMSG_CHAIN_MAGIC_OBJECT
{
	WORD nTargetIndex;
};

struct PMSG_RECV_TRAP // it must similar to any "correct" packet
{
	PBMSG_HEAD2 h;
	WORD wUserIndex;
	time_t CurrTime;
};

// Season 8 Matching System
// Guild Matching Packets

#pragma pack (1)
// S22 guild matching board entry, 0xE3 bytes (dump CGReqRegGuildMatchingList 14060CF50, GDReqRegGuildMatchingList
// 1403DC030 A3:02, DGAnsGuildMatchingList 1403DBD30 stride 0xE3 copied as is to the client ED:00). The ExDB side
// (DataServer GuildDB.h) uses the same layout. The S22 DataServer dump still reads the older 0xDB layout (no 8 bytes
// at +0x43): the port keeps the GameServer / client layout on both sides.
struct _stGuildMatchingList
{
	char szMemo[41];				// +0x00
	char szRegistrant[MAX_ACCOUNT_LEN + 1];	// +0x29
	char szGuildName[MAX_GUILD_LEN + 1];	// +0x34
	BYTE btGuildMemberCnt;			// +0x3D
	BYTE btUnk3E[13];				// +0x3E: not filled by the S22 GameServer nor the DataServer (9.5 class / interest / level range / class type)
	int nGuildMasterLevel;			// +0x4B: Level + MasterLevel
	int nBoardNumber;				// +0x4F: identNo (DataServer list)
	int nGuildNumber;				// +0x53
	BYTE btGensType;				// +0x57
	char szDescription[101];		// +0x58: S22 client text
	WORD wReqMinLevel;				// +0xBD
	WORD wReqMaxLevel;				// +0xBF
	WORD wGuildAverageLevel;		// +0xC1: DataServer (IGC_GetGuildAverageLevel)
	BYTE btGuildMark[32];			// +0xC3: DataServer (Guild.G_Mark)
};
#pragma pack ()
static_assert(sizeof(_stGuildMatchingList) == 0xE3, "_stGuildMatchingList size");

struct PMSG_REQ_GUILDMATCHINGLIST
{
	PBMSG_HEAD2 h;
	int nPage;
};

struct PMSG_REQ_GUILDMATCHINGLISTSEARCHWORD
{
	PBMSG_HEAD2 h;
	int nPage;
	char szSearchWord[11];
};

#pragma pack (1)
struct PMSG_REQ_REGGUILDMATCHINGDATA	// S22 C1 ED:02, 150 bytes (dump CGReqRegGuildMatchingList 14060CF50)
{
	PBMSG_HEAD2 h;					// +0x00
	char szMemo[41];				// +0x04
	char szDescription[101];		// +0x2D
	WORD wReqMinLevel;				// +0x92
	WORD wReqMaxLevel;				// +0x94
};
#pragma pack ()
static_assert(sizeof(PMSG_REQ_REGGUILDMATCHINGDATA) == 0x96, "PMSG_REQ_REGGUILDMATCHINGDATA size");

struct PMSG_REQ_CANCEL_GUILDMATCHINGLIST
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_JOIN_GUILDMATCHING
{
	PBMSG_HEAD2 h;
	int nGuildNumber;
};

struct PMSG_REQ_ALLOW_JOIN_GUILDMATCHING
{
	PBMSG_HEAD2 h;
	int nAllowType;
	char szName[11];
};

struct PMSG_REQ_ALLOWLIST_GUILDMATCHING
{
	PBMSG_HEAD2 h;
};

#pragma pack (1)
struct PMSG_ANS_GUILDMATCHINGLIST	// S22 C2 ED:00: 21 byte header + nListCount x 0xE3 (dump DGAnsGuildMatchingList 1403DBD30)
{
	PWMSG_HEAD2 h;
	int nPage;
	int nTotalPage;
	int nListCount;
	int nResult;
	_stGuildMatchingList stGuildMatchingList;
};
#pragma pack ()

struct PMSG_ANS_REGGUILDMATCHINGDATA
{
	PBMSG_HEAD2 h;
	int nResult;
};

struct PMSG_ANS_CANCEL_JOIN_GUILDMATCHING
{
	PBMSG_HEAD2 h;
	int nResult;
};

struct PMSG_ANS_CANCEL_GUILDMATCHINGLIST
{
	PBMSG_HEAD2 h;
	int nResult;
};

struct PMSG_ANS_JOIN_GUILDMATCHING
{
	PBMSG_HEAD2 h;
	int nResult;
};

struct PMSG_ANS_ALLOW_JOIN_GUILDMATCHING
{
	PBMSG_HEAD2 h;
	char szMemberName[MAX_ACCOUNT_LEN + 1];
	int nAllowType;
	int nResult;
};

struct PMSG_ANS_WAIT_GUILDMATCHING
{
	PWMSG_HEAD2 h;
	int nListCount;
	int nResult;
};

struct PMSG_ANS_ALLOWLIST_STATE_GUILDMATCHING
{
	PBMSG_HEAD2 h;
	char szGuildMasterName[MAX_ACCOUNT_LEN + 1];
	char szGuildName[MAX_GUILD_LEN + 1];
	int nResult;
};

struct PMSG_ANS_NOTI_GUILDMATCHING
{
	PBMSG_HEAD2 h;
	int nResult;
};

struct PMSG_ANS_NOTI_GUILDMATCHING_FORGUILDMASTER
{
	PBMSG_HEAD2 h;
	int nResult;
};

// Party Matching

struct PMSG_ANS_CANCEL_JOIN_PARTYMATCHING
{
	PBMSG_HEAD2 h;
	BYTE btType;
	int nResult;
};

struct PMSG_ANS_ACCEPTMEMBER_PARTYMATCHING
{
	PBMSG_HEAD2 h;
	char szMemberName[MAX_ACCOUNT_LEN + 1];
	BYTE btType;
	BYTE btFlag;
	int nResult;
};

struct PMSG_ANS_NOTI_JOINPARTYMATCHING
{
	PBMSG_HEAD2 h;
};

#pragma pack (1)
// GS-side data of a party matching registration (dump CGReqRegWantedPartyMember 14060D6C0 -> GDReqRegWantedPartyMember 1403DD160)
struct _PARTY_INFO_LISTDB
{
	char szLeaderName[MAX_ACCOUNT_LEN + 1];
	char szTitle[41];
	char szPassword[5];
	WORD nMinLevel;
	WORD nMaxLevel;
	WORD nLeaderLevel;
	BYTE btUsePassword;
	BYTE btCurPartyMemberCnt;
	BYTE btAcceptType;
	BYTE btGensType;
	BYTE btEnergyElfRequire;
	BYTE btLeaderClass;	// class | 0x10/0x20/0x40/0x80 per change up
	BYTE btIsEnergyElfInParty;	// leader is an energy elf
};

struct PMSG_ANS_REG_WANTED_PARTYMEMBER	// C1 EF:00 GS -> client, 8 bytes
{
	PBMSG_HEAD2 h;
	int nResult;	// 4
};
static_assert(sizeof(PMSG_ANS_REG_WANTED_PARTYMEMBER) == 8, "PMSG_ANS_REG_WANTED_PARTYMEMBER must be 8 bytes");

#define PARTY_MATCHING_LIST_ENTRY_SIZE	133	// client party list entry (dump 1403DD8A0 copies 133 bytes per party)
#define PARTY_MATCHING_WAIT_ENTRY_SIZE	24	// client wait list entry (dump DGAnsMemberJoinStateListLeader 1403DE040)

struct PMSG_ANS_GET_PARTYMATCHINGLIST	// C2 EF:01 GS -> client, 21 + 133 * count (dump 1403DD8A0)
{
	PWMSG_HEAD2 h;
	int nListCount;	// 5
	int nPage;	// 9
	int nTotalPage;	// 13
	int nResult;	// 17
};
static_assert(sizeof(PMSG_ANS_GET_PARTYMATCHINGLIST) == 21, "PMSG_ANS_GET_PARTYMATCHINGLIST must be 21 bytes");

struct PMSG_ANS_MEMBERJOIN_PARTYMATCHINGLIST	// C1 EF:02 GS -> client, 64 bytes (dump 1403DDBA0)
{
	PBMSG_HEAD2 h;
	int nResult;	// 4
	BYTE btUsePassword;	// 8
	BYTE btGensType;	// 9
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 10
	char szTitle[41];	// 21
	BYTE btUnk62[2];	// 62
};
static_assert(sizeof(PMSG_ANS_MEMBERJOIN_PARTYMATCHINGLIST) == 64, "PMSG_ANS_MEMBERJOIN_PARTYMATCHINGLIST must be 64 bytes");

struct PMSG_ANS_MEMBERJOIN_STATELIST_PARTYMATCHING	// C1 EF:03 GS -> client, 68 bytes (dump DGAnsMemberJoinStateList 1403DDE00)
{
	PBMSG_HEAD2 h;
	int nResult;	// 4
	int nLeaderChannel;	// 8
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 12
	BYTE btUsePassword;	// 23
	BYTE btGensType;	// 24
	char szTitle[41];	// 25
	BYTE btUnk66;	// 66
	BYTE btUnk67;	// 67
};
static_assert(sizeof(PMSG_ANS_MEMBERJOIN_STATELIST_PARTYMATCHING) == 68, "PMSG_ANS_MEMBERJOIN_STATELIST_PARTYMATCHING must be 68 bytes");

struct PMSG_ANS_WAITLIST_PARTYMATCHING	// C2 EF:04 GS -> client, 16 + 24 * count (dump 1403DE040)
{
	PWMSG_HEAD2 h;
	BYTE btUnk5[3];	// 5
	int nListCnt;	// 8
	int nResult;	// 12
};
static_assert(sizeof(PMSG_ANS_WAITLIST_PARTYMATCHING) == 16, "PMSG_ANS_WAITLIST_PARTYMATCHING must be 16 bytes");

struct PMSG_REQ_REG_WANTED_PARTYMEMBER	// C1 EF:00 client -> GS (dump CGReqRegWantedPartyMember 14060D6C0)
{
	PBMSG_HEAD2 h;
	char szTitle[41];	// 4
	char szPassword[5];	// 45 - empty: no password
	WORD nMinLevel;	// 50
	WORD nMaxLevel;	// 52
	BYTE btUnk54;	// 54
	BYTE btAcceptType;	// 55 - 1: leader approves the requests
	BYTE btEnergyElfRequire;	// 56
};

struct PMSG_REQ_MEMBERJOIN_PARTYMATCHINGLIST	// C1 EF:02 client -> GS (dump CGReqJoinMemberPartyMatching 14060DAB0)
{
	PBMSG_HEAD2 h;
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 4
	char szPassword[5];	// 15
	BYTE btUsePassword;	// 20
	BYTE btUseRandomParty;	// 21
	BYTE btMuHelperAssist;	// 22
};

struct PMSG_REQ_MUHELPER_PARTY_INVITE	// C1 EF:25 client -> GS (dump 14060E230)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
};

struct PMSG_REQ_MUHELPER_PARTY_INVITE_ANSWER	// C1 EF:26 client -> GS (dump 14060E2D0)
{
	PBMSG_HEAD2 h;
	int iAccept;	// 4 - 1 accept
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 8
};

struct PMSG_MUHELPER_PARTY_ASSIST	// C1 EF:10 GS -> client, 16 bytes (dump 1403DF930)
{
	PBMSG_HEAD2 h;
	BYTE btAssist;	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 5
};
static_assert(sizeof(PMSG_MUHELPER_PARTY_ASSIST) == 16, "PMSG_MUHELPER_PARTY_ASSIST must be 16 bytes");

struct PMSG_MUHELPER_PARTY_SETTINGS	// C1 EF:18 GS -> client, 64 bytes (dump 1403DFB70)
{
	PBMSG_HEAD2 h;
	int iResult;	// 4 - 1 saved settings
	char szTitle[41];	// 8
	char szPassword[5];	// 49
	WORD wMinLevel;	// 54
	WORD wMaxLevel;	// 56
	BYTE btUsePassword;	// 58
	BYTE btAcceptType;	// 59
	BYTE btEnergyElfRequire;	// 60
	BYTE btUnk61[3];	// 61
};
static_assert(sizeof(PMSG_MUHELPER_PARTY_SETTINGS) == 64, "PMSG_MUHELPER_PARTY_SETTINGS must be 64 bytes");

struct PMSG_REQ_MUHELPER_PARTY_ASSIST	// C1 BF:52 client -> GS (dump 14061EC00)
{
	PBMSG_HEAD2 h;
	BYTE btAssist;	// 4
};

struct PMSG_REQ_PARTY_SUMMON	// C1 BF:54 client -> GS, leader calls the party to (x, y) (dump CGPartyHelperMoveRequest 14061EC60)
{
	PBMSG_HEAD2 h;
	BYTE btX;	// 4
	BYTE btUnk5;	// 5
	BYTE btY;	// 6
	BYTE btUnk7;	// 7
};

struct PMSG_REQ_PARTY_MEMBER_MOVE	// C1 BF:56 client -> GS, move to a party member (dump 14061ED10)
{
	PBMSG_HEAD2 h;
	BYTE btSlot;	// 4 - party slot 0..4
};

struct PMSG_ANS_PARTY_SUMMON	// C1 BF:54 GS -> client, 12 bytes (dump 1406A5C00)
{
	PBMSG_HEAD2 h;
	WORD wX;	// 4
	WORD wY;	// 6
	BYTE btMapNumber;	// 8
	BYTE btUnk9;	// 9
	BYTE btResult;	// 10 - 1 ok, 4 zen, 5 / 6 can't move
	BYTE btUnk11;	// 11
};
static_assert(sizeof(PMSG_ANS_PARTY_SUMMON) == 12, "PMSG_ANS_PARTY_SUMMON must be 12 bytes");

struct PMSG_ANS_PARTY_MEMBER_MOVE	// C1 BF:56 GS -> client, 10 bytes (dump 1406A5660)
{
	PBMSG_HEAD2 h;
	WORD wX;	// 4
	WORD wY;	// 6
	BYTE btMapNumber;	// 8
	BYTE btResult;	// 9 - 0 ok, 3 zen, 5 can't move
};
static_assert(sizeof(PMSG_ANS_PARTY_MEMBER_MOVE) == 10, "PMSG_ANS_PARTY_MEMBER_MOVE must be 10 bytes");
#pragma pack ()

struct PMSG_REQ_GET_PARTYMATCHINGLIST
{
	PBMSG_HEAD2 h;
	int nPage;
	char szSearchWord[11];
	BYTE btUseSearchWord;
};

struct PMSG_REQ_MEMBERJOIN_STATELIST_PARTYMATCHING
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_WAITLIST_PARTYMATCHING
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_ACCEPTMEMBER_PARTYMATCHING
{
	PBMSG_HEAD2 h;
	char szMemberName[MAX_ACCOUNT_LEN + 1];
	BYTE btType;
};

struct PMSG_REQ_CANCEL_JOIN_PARTYMATCHING
{
	PBMSG_HEAD2 h;
	BYTE btType;
};

struct PMSG_ANS_PARTYMATCHING_ERROR
{
	PBMSG_HEAD2 h;
	int iResult;
};

// Chaos Castle Survival of the Fittest
struct PMSG_CCF_UI_ONOFF
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_REPOSUSER_IN_CCF
{
	PBMSG_HEAD2 h;
	BYTE btPX;	// 4
	BYTE btPY;	// 5
};

struct PMSG_REQ_CCF_RANKING
{
	PBMSG_HEAD2 h;
	BYTE byRankingType;
};

#pragma pack (1)
struct PMSG_RESULT_CCF_ENTERCHECK
{
	PBMSG_HEAD2 h;
	BYTE byResult;
	BYTE byRemainTime;
	BYTE byRemainTime_LOW;
};
#pragma pack()

// Muun
struct PMSG_MUUNITEM_DUR
{
	PBMSG_HEAD2 h;
	BYTE IPos;
	BYTE Dur;
};

struct PMSG_MUUNITEM_CONDITION_STATUS
{
	PBMSG_HEAD2 h;
	BYTE btIPos;
	BYTE btStatus;
};

#pragma pack (1)
// C2:4E:20 GS->C, header of wCount PMSG_MUUN_PERIOD_SET_INFO (dump 140558190)
struct PMSG_MUUN_PERIOD_SET_INFO_LIST
{
	PWMSG_HEAD2 h;
	BYTE btPad;	// 5
	WORD wCount;	// 6
};

struct PMSG_MUUN_PERIOD_SET_INFO
{
	DWORD dwItemType;	// 0
	DWORD dwExpireDate;	// 4: time_t
	int iItemSlotIndex;	// 8: Muun inventory position, -1 not found
};

// C1:4E:21 GS->C (dump 140558300)
struct PMSG_MUUN_PERIOD_SET_INFO_ONCE
{
	PBMSG_HEAD2 h;
	WORD wItemCode;	// 4
	WORD wItemSlotIndex;	// 6
	DWORD dwExpireDate;	// 8: time_t
};

// C1:4E:22 GS->C, conditions 5..7 (dump 140558C50)
struct PMSG_MUUN_CONDITION_VALUE
{
	PBMSG_HEAD2 h;
	BYTE btPos;	// 4
	BYTE btPad;	// 5
	WORD wConditionType;	// 6
	WORD wValue;	// 8: kill count, or play time minutes
};
#pragma pack ()

static_assert(sizeof(PMSG_MUUN_PERIOD_SET_INFO_LIST) == 8, "PMSG_MUUN_PERIOD_SET_INFO_LIST must be 8 bytes");
static_assert(sizeof(PMSG_MUUN_PERIOD_SET_INFO) == 12, "PMSG_MUUN_PERIOD_SET_INFO must be 12 bytes");
static_assert(sizeof(PMSG_MUUN_PERIOD_SET_INFO_ONCE) == 12, "PMSG_MUUN_PERIOD_SET_INFO_ONCE must be 12 bytes");
static_assert(sizeof(PMSG_MUUN_CONDITION_VALUE) == 10, "PMSG_MUUN_CONDITION_VALUE must be 10 bytes");

struct PMSG_USEITEM_MUUN_INVEN
{
	PBMSG_HEAD2 h;
	BYTE inventoryPos;
	BYTE invenrotyTarget;
	BYTE btItemUseType;
};
struct PMSG_USEITEM_MUUN_INVEN_RESULT
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE btItemUseType;
};

struct PMSG_USER_MUUN_EQUIPMENT_CHANGED
{
	PBMSG_HEAD2 h;
	BYTE NumberH;
	BYTE NumberL;
	BYTE ItemInfo[MAX_ITEM_INFO];
};

struct PMSG_PETINVENTORY_DELETE
{
	PBMSG_HEAD2 h;
	BYTE IPos;
	BYTE Flag;
};

#pragma pack (1)
// S22 layout - dump GCMuunInventoryItemOneSend 14060F8B0 (C1 4E:05, 27 bytes)
struct PMSG_MUUN_INVEN_ITEM_MOD
{
	PBMSG_HEAD2 h;	// C1:4E:05
	BYTE Pad4[2];	// 4
	BYTE Pos;	// 6
	BYTE Pad7;	// 7
	BYTE ItemInfo[MAX_ITEM_INFO];	// 8
	BYTE Pad23[4];	// 17
};
static_assert(sizeof(PMSG_MUUN_INVEN_ITEM_MOD) == 27, "PMSG_MUUN_INVEN_ITEM_MOD must be 27 bytes");
#pragma pack ()

struct PMSG_MUUNITEM_GETREQUEST
{
	PBMSG_HEAD2 h;
	BYTE NumberH;
	BYTE NumberL;
};

#pragma pack (1)
// S22 layout - dump CGMuunItemGetRequest 14060FA9C (C3 4E:00, always 26 bytes)
struct PMSG_MUUNITEM_GETRESULT
{
	PBMSG_HEAD2 h;	// C3:4E:00
	BYTE Pad4;	// 4
	BYTE result;	// 5
	BYTE Pad6;	// 6
	BYTE Data[MAX_ITEM_INFO];	// 7
	BYTE Pad22[4];	// 16
};
static_assert(sizeof(PMSG_MUUNITEM_GETRESULT) == 26, "PMSG_MUUNITEM_GETRESULT must be 26 bytes");
#pragma pack ()

struct PMSG_MUUN_ITEM_SELLRESULT
{
	PBMSG_HEAD2 h;
	BYTE Result;
	DWORD Money;
};

struct PMSG_MUUN_ITEM_SELLREQUEST
{
	PBMSG_HEAD2 h;
	BYTE Pos;
};

// Minimap Party member pos

#pragma pack (1)
// S22 layout - dump GCPartyMemberPosition 14060E5A0 (C1 E7:01, 80 bytes): the map number is a WORD
struct stMemberPosInfo
{
	char szName[MAX_ACCOUNT_LEN + 1];	// 0
	WORD wMapNumber;	// B
	BYTE btPosX;	// D
	BYTE btPosY;	// E
};

struct PMSG_MEMBER_POS_INFO_SEND
{
	PBMSG_HEAD2 h;	// C1:E7:01
	BYTE btCount;	// 4
	stMemberPosInfo stPosInfo[5];	// 5
};
static_assert(sizeof(stMemberPosInfo) == 15, "stMemberPosInfo must be 15 bytes");
static_assert(sizeof(PMSG_MEMBER_POS_INFO_SEND) == 80, "PMSG_MEMBER_POS_INFO_SEND must be 80 bytes");
#pragma pack ()

struct PMSG_REQ_NPC_POSITION
{
	PBMSG_HEAD2 h;
	BYTE btType;
};

// Event Inventory
struct PMSG_EVENTITEM_GETREQUEST
{
	PBMSG_HEAD2 h;
	BYTE NumberH;
	BYTE NumberL;
};

#pragma pack (1)
// S22 layout - dump 140610DE0 (C3 C3:01, always 28 bytes)
struct PMSG_EVENTITEM_GETRESULT
{
	PBMSG_HEAD2 h;	// C3:C3:01
	BYTE Pad4;	// 4
	BYTE result;	// 5
	BYTE NumberH;	// 6 - echo of the map item number
	BYTE Pad7;	// 7
	BYTE NumberL;	// 8
	BYTE Data[MAX_ITEM_INFO];	// 9
	BYTE Pad24[4];	// 18
};
static_assert(sizeof(PMSG_EVENTITEM_GETRESULT) == 28, "PMSG_EVENTITEM_GETRESULT must be 28 bytes");
#pragma pack ()

struct PMSG_EVENTITEM_THROW
{
	PBMSG_HEAD2 h;
	BYTE px;
	BYTE py;
	BYTE Ipos;
};

struct PMSG_EVENTITEM_THROW_RESULT
{
	PBMSG_HEAD2 h;
	unsigned char Result;
	BYTE Ipos;
};

struct PMSG_EVENTINVENTORY_DELETE
{
	PBMSG_HEAD2 h;
	BYTE IPos;
	BYTE Flag;
};

struct PMSG_EVENTITEM_DUR
{
	PBMSG_HEAD2 h;
	BYTE IPos;
	BYTE Dur;
};

#pragma pack (1)
// S22 layout - dump 140612B90 (C1 C3:44) / 140612CC0 (C1 C3:47), 26 bytes: same rows as C1 41:00
struct PMSG_EVENT_INVEN_ITEM_MOD
{
	PBMSG_HEAD2 h;	// C1:C3:44 / C1:C3:47
	BYTE Pad4;	// 4
	BYTE Pos;	// 5
	BYTE Pad6;	// 6
	BYTE ItemInfo[MAX_ITEM_INFO];	// 7
	BYTE Pad22[4];	// 16
};
static_assert(sizeof(PMSG_EVENT_INVEN_ITEM_MOD) == 26, "PMSG_EVENT_INVEN_ITEM_MOD must be 26 bytes");
#pragma pack ()

// Exp info
#pragma pack (1)
// S22 layout - dump GCResSendExpEventInfo 140612E40 (C1 BF:52, 10 bytes): VIP experience rate added
struct PMSG_RES_EXPEVENTINFO
{
	PBMSG_HEAD2 h;	// C1:BF:52
	WORD wPCBangRate;	// 4
	WORD wExpRate;	// 6
	WORD wVipExpRate;	// 8
};
static_assert(sizeof(PMSG_RES_EXPEVENTINFO) == 10, "PMSG_RES_EXPEVENTINFO must be 10 bytes");
#pragma pack ()

void GCSendPlayTimeInit(int aIndex);	// dump 14061F390
void GCQuestMoveArrived(int aIndex);	// dump 1402E3E90
void GCSendServerTime(int aIndex);	// dump 14061F4E0
void GCSendPersonalStoreState(int aIndex, BYTE btEnable);	// dump 1406194D0

// Mining System

struct PMSG_REQ_MINETWINKLE
{
	PBMSG_HEAD2 h;
	WORD wUserIndex;
	WORD wTwinkleIndex;
	WORD wTwinkleType;
	BYTE byMapNumber;
};

struct PMSG_ANS_MINETWINKLE
{
	PBMSG_HEAD2 h;
	WORD wUserIndex;
	WORD wTwinkleIndex;
	WORD wTwinkleType;
	BYTE byMapNumber;
	BYTE byCurrentStage;
	int iRewardJewelNumber;
	int iResult;
};

struct PMSG_REQ_MINETWINKLE_REWARD
{
	PBMSG_HEAD2 h;
	WORD wUserIndex;
	WORD wTwinkleIndex;
	WORD wTwinkleType;
	BYTE byMapNumber;
	BYTE byIsStopMine;
};

struct PMSG_ANS_MINETWINKLE_REWARD
{
	PBMSG_HEAD2 h;
	WORD wUserIndex;
	WORD wTwinkleIndex;
	WORD wTwinkleType;
	BYTE byMapNumber;
	BYTE byCurrentStage;
	int iResult;
};

struct PMSG_ANS_MINETWINKLE_END_ANIMATION
{
	PBMSG_HEAD2 h;
	WORD wUserIndex;
	WORD wTwinkleIndex;
	BYTE byMapNumber;
};

struct PMSG_ANS_MINETWINKLE_CANCEL
{
	PBMSG_HEAD2 h;
	WORD wUserIndex;
	WORD wTwinkleIndex;
	WORD wTwinkleType;
	BYTE byMapNumber;
	BYTE byCurrentStage;
};

// Illusion Temple Renewal
struct PMSG_ITL_RELICS_GET_USER
{
	PBMSG_HEAD2 h;
	WORD wUserIndex;
	char Name[MAX_ACCOUNT_LEN];
	BYTE byGet;
};

struct PMSG_ANS_ITL_RELATE_RELICS
{
	PBMSG_HEAD2 h;
	BYTE byError;
	BYTE byNumberH;
	BYTE byNumberL;
	WORD wNpcType;
	BYTE byAct;
};

struct PMSG_ITL_STONEINFO
{
	PBMSG_HEAD2 h;
	BYTE byMapTagIndex;
	WORD wOccupiedStoneType;
	BYTE byOccupiedStoneState;
	int nNpcIndex;
};

struct PMSG_ITL_PLAY_STATE
{
	PBMSG_HEAD2 h;
	WORD wRemainSec;
	BYTE byAlliedPoint;
	BYTE btIllusionPoint;
	BYTE btMyTeam;
};

struct PMSG_ITL_STATE
{
	PBMSG_HEAD2 h;
	BYTE btTempleNumber;
	BYTE btITLState;
};

struct PMSG_ITL_SKILL_END
{
	PBMSG_HEAD2 h;
	BYTE MagicNumberH;
	BYTE MagicNumberL;
	WORD wObjIndex;
};

struct PMSG_ILLUSION_TEMPLE_USE_MAGIC_RESULT
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE MagicNumberH;
	BYTE MagicNumberL;
	WORD wSourceObjIndex;
	WORD wTargetObjIndex;
};

struct PMSG_ITR_USER_ADD_EXP
{
	char GameID[MAX_ACCOUNT_LEN];
	BYTE btMapNumber;
	BYTE btTeam;
	BYTE btClass;
	BYTE btUserKillCount;
};

struct PMSG_ITR_RESULT
{
	PBMSG_HEAD2 h;
	BYTE btAlliedPoint;
	BYTE btIllusionPoint;
	BYTE btUserCount;
	BYTE byWinTeamIndex;
};

struct PMSG_MANUAL_PLAY_TIME	// C1 BF:53, 12 bytes (dump 140623B70)
{
	PBMSG_HEAD2 h;
	DWORD dwRemainTime;	// 4 - seconds left this week
	DWORD dwReserved;	// 8 - 0
};

struct _ITL_AnswerEnter
{
	PBMSG_HEAD2 h;
	BYTE bReason;
	char Name[MAX_ACCOUNT_LEN + 1];
};

struct _ITR_AcceptEnter
{
	PBMSG_HEAD2 h;
	BYTE byError;
	char Name[MAX_ACCOUNT_LEN + 1];
};

struct PMSG_REQ_ENTER_ITR
{
	PBMSG_HEAD2 h;
};

struct PMSG_REQ_ACCEPTENTER_ITR
{
	PBMSG_HEAD2 h;
	BYTE byEnterOK;
};

struct PMSG_REQ_ITL_RELATE_RELICS
{
	PBMSG_HEAD2 h;
	BYTE NumberH;
	BYTE NumberL;
	WORD wNpcType;
	BYTE byPrePacket;
	BYTE byAct;
};

struct PMSG_ITL_USE_MAGIC_RESULT
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE MagicNumberH;
	BYTE MagicNumberL;
	WORD wSourceObjIndex;
	WORD wTargetObjIndex;
};

struct PMSG_ITL_RESULT
{
	PBMSG_HEAD2 h;
	BYTE btUserCount;
	char szAlliedGuildName[MAX_GUILD_LEN + 1];
	char szIllusionGuildName[MAX_GUILD_LEN + 1];
	BYTE byWin;
};

struct PMSG_ITL_USER_ADD_EXP
{
	char GameID[MAX_ACCOUNT_LEN];
	BYTE btMapNumber;
	BYTE btTeam;
	BYTE btClass;
	BYTE btUserKillCount;
};

struct PMSG_ANS_ITL_SCHEDULE
{
	PWMSG_HEAD2 h;
	BYTE byCount;
	BYTE LeagueDay1;
	BYTE LeagueDay2;
	BYTE LeagueDay3;
	BYTE LeagueDay4;
	BYTE LeagueDay5;
	BYTE LeagueDay6;
	BYTE LeagueDay7;
	BYTE SemiFinal;
	BYTE Final;
	BYTE ITL_STATE;
};

struct __ITL_GUILD_RANK
{
	char szGuildName[MAX_GUILD_LEN + 1];
	BYTE byRank;
	BYTE byITLType;
	BYTE byWin;
	BYTE byLose;
};

struct PMSG_ITL_GUILD_RANKINFO
{
	PWMSG_HEAD2 h;
	BYTE byResult;
	BYTE byCnt;
};

struct PMSG_ANS_REWARDLIST
{
	PWMSG_HEAD2 h;
	BYTE byResult;
	BYTE byCount;
};

struct _tagITL_REWARDLIST
{
	BYTE byRank;
	BYTE byEnteredCnt;
	BYTE byPoint;
	bool bGotReward;
	char szCharName[MAX_ACCOUNT_LEN + 1];
	char szGuildName[MAX_GUILD_LEN + 1];
};

struct _tagPMSG_REQ_ACHERON_EVENT_ENTER
{
	PBMSG_HEAD2 h;
};

struct _tagPMSG_ANS_ACHERON_EVENT_ENTER
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

struct _tagPMSG_SEND_WINDOW_CLOSE
{
	PBMSG_HEAD2 h;
};

#pragma pack (1)
// S22 layout - dump GCSendRareItemPriceInfo 140615A90 (C2 FA:A4, 84 bytes): the prices of g_ConfigRead +0x2FB4..+0x2FD8,
// then +0x3000 / +0x3004 (buy / sell price per durability of item 12,288, zzzitem 1406B8005) and 32 bytes of +0x3008
struct PMSG_RAREITEMPIRCESEND
{
	PWMSG_HEAD2 h;	// C2:FA:A4
	BYTE btItemSellPriceDivisor;	// 5
	BYTE btPad6[2];	// 6
	int iJewelOfBlessPrice;	// 8
	int	iJewelOfSoulPrice;	// C
	int iJewelOfChaosPrice;	// 10
	int iJewelOfLifePrice;	// 14
	int iJewelOfCreationPrice;	// 18
	int iCrestOfMonarchPrice;	// 1C
	int iLochFeatherPrice;	// 20
	int iJewelOfGuardianPrice;	// 24
	int iWereRabbitEggPrice;	// 28
	int iElementalRuneBuyPrice;	// 2C (g_ConfigRead +0x3000, PriceSettings.ini ElementalRuneBuyPrice)
	int iElementalRuneSellPrice;	// 30 (+0x3004, ElementalRuneSellPrice)
	float fValueMultiplier[8];	// 34 (+0x3008..+0x3027, [ItemOption] ValueMultiplier_0..7)
};
static_assert(sizeof(PMSG_RAREITEMPIRCESEND) == 84, "S22 FA:A4 must be 84 bytes");
#pragma pack ()

#pragma pack(push, 1)
struct PMSG_MUUN_RIDE_SELECT	// C2S 4E:11 (dump 140556EA0)
{
	PBMSG_HEAD2 h;	// 0
	WORD wItemNum;	// 4 - muun or inventory pet to show, -1 none
	BYTE btRide;	// 6 - giant mount ride (CTRL+Z)
};
#pragma pack(pop)
static_assert(sizeof(PMSG_MUUN_RIDE_SELECT) == 7, "PMSG_MUUN_RIDE_SELECT");

struct PMSG_REQ_MUUN_EXCHANGE
{
	PBMSG_HEAD2 h;
	BYTE btSelect;
};

#pragma pack(push, 1)
struct PMSG_SEND_MUUN_RIDE_VIEWPORT_INFO	// S2C C2 4E:14, header of _tagMuunRideViewPortInfo entries
{
	PWMSG_HEAD2 h;	// 0
	BYTE Count;	// 5
};
static_assert(sizeof(PMSG_SEND_MUUN_RIDE_VIEWPORT_INFO) == 6, "PMSG_SEND_MUUN_RIDE_VIEWPORT_INFO");

struct _tagMuunRideViewPortInfo	// 6 bytes
{
	BYTE NumberH;	// 0
	BYTE NumberL;	// 1
	BYTE MuunRideItemH;	// 2
	BYTE MuunRideItemL;	// 3
	BYTE btPetOption;	// 4 - Fenrir 1 inc / 2 dec / 4 illusion, 10 = guardian pet (ItemKindB 79) level 10+
	BYTE btGiantMountGrade;	// 5 - when riding the giant mount
};
static_assert(sizeof(_tagMuunRideViewPortInfo) == 6, "_tagMuunRideViewPortInfo");
#pragma pack(pop)

struct PMSG_ANS_MUUN_EXCHANGE
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

struct PMSG_MUUN_ATTACK_COMMAND
{
	PBMSG_HEAD2 h;
	BYTE Slot;
	BYTE SkillType;
	BYTE NumberH;
	BYTE NumberL;
	BYTE TargetNumberH;
	BYTE TargetNumberL;
};

// UBF

struct PMSG_REQ_UBF_INFO
{
	PBMSG_HEAD2 h;
	BYTE btUBFKind;
};

struct PMSG_REQ_UBF_JOIN
{
	PBMSG_HEAD2 h;
	BYTE btUBFKind;
};

struct PMSG_REQ_UBF_CANCEL
{
	PBMSG_HEAD2 h;
	BYTE btCanceled;
};

struct PMSG_REQ_UBF_REAL_NAME
{
	PBMSG_HEAD2 h;
	BYTE btRequest;
};

struct PMSG_REQ_GET_REWARD
{
	PBMSG_HEAD2 h;
	BYTE btBattleKind;
};

struct PMSG_ANS_UBF_JOIN
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	WORD nLeftSec;
};

struct PMSG_ANS_UBF_INFO
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

struct PMSG_ANS_UBF_CANCEL
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

struct PMSG_ANS_GET_REWARD
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

// DSF

struct PMSG_REQ_DSF_ACCEPTENTER
{
	PBMSG_HEAD2 h;
	BYTE btEnterOK;
};

struct PMSG_REQ_DSF_GO_FINAL_PARTY_INFO
{
	PBMSG_HEAD2 h;
	BYTE btDSFType;
};

struct PMSG_ANS_DSF_ENTER
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	char Name[MAX_ACCOUNT_LEN+1];
	BYTE btDSFType;
};

struct PMSG_ANS_DSF_ACCEPTENTER
{
	PBMSG_HEAD2 h;
	BYTE btError;
	char Name[MAX_ACCOUNT_LEN+1];
};

struct PMSG_ANS_DSF_GO_FINAL_PARTY_INFO
{
	PWMSG_HEAD2 h;
	BYTE btResult;
	BYTE btCnt;
	BYTE btDSFType;
};

struct DSF_GO_FINAL_PARTY
{
	DSF_GO_FINAL_PARTY()
	{
		this->Clear();
	}

	void Clear()
	{
		memset(szUserName1, 0x00, sizeof(szUserName1));
		memset(szUserName2, 0x00, sizeof(szUserName2));
		this->wServerCode1 = -1;
		this->wServerCode2 = -1;
		this->btRank = 0;
		this->btDSFType = 0;
		this->iPoint = 0;
		this->iEnterYear = 0;
		this->btEnterMonth = 0;
		this->btEnterDay = 0;
	}

	char szUserName1[MAX_ACCOUNT_LEN+1];
	char szUserName2[MAX_ACCOUNT_LEN+1];
	WORD wServerCode1;
	WORD wServerCode2;
	BYTE btRank;
	BYTE btDSFType;
	int iPoint;
	int iEnterYear;
	BYTE btEnterMonth;
	BYTE btEnterDay;
};

struct PMSG_ANS_DSF_SCHEDULE
{
	PBMSG_HEAD2 h;
	BYTE LeagueDay1;
	BYTE LeagueDay2;
	BYTE LeagueDay3;
	BYTE LeagueDay4;
	BYTE SemiFinalDay1;
	BYTE SemiFinalDay2;
	BYTE Final;
	BYTE CurDay;
	BYTE LeagueHour[10];
	BYTE LeagueMin[10];
	BYTE SemiFinalHour[10];
	BYTE SemiFinalMin[10];
	BYTE FinalHour;
	BYTE FinalMin;
	BYTE RewardStartDay;
	BYTE RewardEndDay;
};

struct PMSG_DSF_TEAM_USERNAME
{
	PWMSG_HEAD2 h;
	int nPartyCount;
	BYTE btResult;
};

struct DSF_TEAM_PARTY_USER_NAME
{
	int iTeamIndex;
	char szUserName1[MAX_ACCOUNT_LEN+1];
	char szUserName2[MAX_ACCOUNT_LEN+1];
	int iTeamLevel;
};

struct PMSG_DSF_STATE
{
	PBMSG_HEAD2 h;
	BYTE btDSFState;
};

struct PMSG_DSF_PLAY_STATE
{
	PBMSG_HEAD2 h;
	WORD wRemainSec;
	int iTeamPoint[20];
	BYTE btMyTeam;
};

struct PMSG_DSF_RESULT
{
	PBMSG_HEAD2 h;
	int iTeamPoint[20];
};

// Rest of S9
struct PMSG_ANS_USE_POPUP	// C1 41:01, 8 bytes (dump 140619400)
{
	PBMSG_HEAD2 h;
	int nPopupType;	// 4 - BattleCore.xml popup type
};

#pragma pack (1)
struct PMSG_ANS_SWITCH_SCROLL_STATE	// C1 41:26, 5 bytes (dump 14061EEC0)
{
	PBMSG_HEAD2 h;
	BYTE btState;	// 4 - 0 with the buff 292 (Switch Scroll), 1 without
};
#pragma pack ()

static_assert(sizeof(PMSG_ANS_USE_POPUP) == 8, "PMSG_ANS_USE_POPUP must be 8 bytes");
static_assert(sizeof(PMSG_ANS_SWITCH_SCROLL_STATE) == 5, "PMSG_ANS_SWITCH_SCROLL_STATE must be 5 bytes");

struct PMSG_SEND_EVENT_BANNER
{
	PBMSG_HEAD2 h;
	int iBannerType;
};

enum LEVELUP_POINT_STAT	// stat of FA:90 / FA:91 and of the AB auto stats (PlayerData +116..+124)
{
	LEVELUP_STAT_STRENGTH = 0,
	LEVELUP_STAT_DEXTERITY = 1,
	LEVELUP_STAT_VITALITY = 2,
	LEVELUP_STAT_ENERGY = 3,
	LEVELUP_STAT_LEADERSHIP = 4,
	MAX_LEVELUP_STAT = 5,
};

#pragma pack (1)
struct PMSG_LEVELUP_POINT	// C1 FA:90, 15 bytes (dump 140621330 / 140620F40 mass stats, 14009A880 auto stats, 14032F850 ConsumeItem, 1400A1C90 DailyReward)
{
	PBMSG_HEAD2 h;
	BYTE btStatType;	// 4 - LEVELUP_POINT_STAT
	WORD wStatValue;	// 5 - new value of the stat
	int iLevelUpPoint;	// 7
	BYTE btReserved[4];	// B - not filled by the dump
};

struct PMSG_REQ_MASS_STATS	// C1 FA:90 add / FA:91 remove (dump 140621330 / 140620F40)
{
	PBMSG_HEAD2 h;
	BYTE btStatType;	// 4 - LEVELUP_POINT_STAT
	WORD wCount;	// 5
};

struct PMSG_REQ_CUSTOM_MENU	// C1 FA:20 (dump 140622BD0)
{
	PBMSG_HEAD2 h;
	BYTE btType;	// 4 - 0 reset, 1 / 2 / 4 / 6 chat commands of CGMMng, 5 event times (LimitedUseCommand)
};

struct PMSG_REQ_EVENT_RANKING	// C1 FA:23 (dump 1400A39E0)
{
	PBMSG_HEAD2 h;
	BYTE btType;	// 4 - 0..7
	BYTE btLevel;	// 5
};

struct SDHP_REQ_EVENT_RANKING	// C1 BD:10 to the ExDataServer, 16 bytes (dump 1400A39E0, EDS 14003A9B0)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iServerCode;	// 8 - the ExDataServer reads the ranking of the server group (code / 20)
	BYTE btType;	// C
	BYTE btLevel;	// D
	BYTE btPad[2];	// E
};

struct SDHP_ANS_EVENT_RANKING	// C2 BD:10 from the ExDataServer, 20 + count * entry (EDS 14003A9B0, GS 1400A3A90)
{
	PWMSG_HEAD2 h;
	BYTE btPad[3];	// 5
	int aIndex;	// 8
	BYTE btType;	// C
	BYTE btLevel;	// D
	BYTE btPad2[2];	// E
	int iCount;	// 10
};

struct PMSG_ANS_EVENT_RANKING	// C2 FA:23, 12 + count * entry (dump 1400A3BA0..1400A4260)
{
	PWMSG_HEAD2 h;
	BYTE btType;	// 5
	BYTE btLevel;	// 6 - 0xFF for the types 5..7
	BYTE btPad;	// 7
	int iCount;	// 8
};

struct PMSG_REQ_CLIENT_PAUSE	// C1 FA:40 (dump 1406239D0)
{
	PBMSG_HEAD2 h;
	BYTE btPause;	// 4
};

struct PMSG_REQ_RECONNECT_FORCE	// C1 FA:E3 (dump 14061CB60)
{
	PBMSG_HEAD2 h;
	char szAccountID[MAX_ACCOUNT_LEN];	// 4 - BuxConvert
	char szPassword[20];	// E - BuxConvert
};

struct PMSG_REQ_FPS_CHECK	// C1 FA:F0 (dump 14061AE60)
{
	PBMSG_HEAD2 h;
	BYTE btFPS;	// 4
};

struct PMSG_REQ_AUTOSTAT_SAVE	// C1 AB:00, 49 bytes (dump 14009A710)
{
	PBMSG_HEAD2 h;
	BYTE btEnable;	// 4
	BYTE btPercent;	// 5 - the values are % of the free points
	BYTE btStopAtTarget;	// 6
	WORD wFreePointsMin;	// 7 - free points kept
	int iValue[MAX_LEVELUP_STAT];	// 9
	int iTarget[MAX_LEVELUP_STAT];	// 1D
};

struct PMSG_ANS_AUTOSTAT_SAVE	// C1 AB:01, 8 bytes (dump 14009A710)
{
	PBMSG_HEAD2 h;
	int iResult;	// 4 - always 0
};

struct PMSG_AUTOSTAT_INFO	// C1 AB:02, 53 bytes (dump 14009A7D0)
{
	PBMSG_HEAD2 h;
	BOOL bLoaded;	// 4
	BYTE btEnable;	// 8
	BYTE btPercent;	// 9
	BYTE btStopAtTarget;	// A
	WORD wFreePointsMin;	// B
	int iValue[MAX_LEVELUP_STAT];	// D
	int iTarget[MAX_LEVELUP_STAT];	// 21
};

struct SDHP_REQ_AUTOSTAT_LOAD	// C1 C3:B0 to the DataServer, 12 bytes (dump 14009A490, DS 14002CB10 IGC_LoadAutoStat)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCharacterDbNumber;	// 8
};

struct SDHP_ANS_AUTOSTAT_LOAD	// C1 C3:B0 from the DataServer, 60 bytes (DS 14002CB10, GS 14009A540)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iResult;	// 8 - 1 found
	BYTE btEnable;	// C
	BYTE btPercent;	// D
	BYTE btStopAtTarget;	// E
	BYTE btPad;	// F
	WORD wFreePointsMin;	// 10
	BYTE btPad2[2];	// 12
	int iValue[MAX_LEVELUP_STAT];	// 14
	int iTarget[MAX_LEVELUP_STAT];	// 28
};

struct SDHP_REQ_AUTOSTAT_SAVE	// C1 C3:B1 to the DataServer, 56 bytes (dump 14009A5F0, DS 14002CD00 IGC_SaveAutoStat)
{
	PBMSG_HEAD2 h;
	int iCharacterDbNumber;	// 4
	BYTE btEnable;	// 8
	BYTE btPercent;	// 9
	BYTE btStopAtTarget;	// A
	BYTE btPad;	// B
	WORD wFreePointsMin;	// C
	BYTE btPad2[2];	// E
	int iValue[MAX_LEVELUP_STAT];	// 10
	int iTarget[MAX_LEVELUP_STAT];	// 24
};

struct PMSG_REQ_CHARACTER_LIST_ORDER	// C1 97:32 (dump 140620E70)
{
	PBMSG_HEAD2 h;
	BYTE btSlot[10];	// 4 - old slot of each position, 0xFF ends the list
};

struct SDHP_REQ_CHARACTER_LIST_ORDER	// C1 10 to the DataServer, 24 bytes (dump 140620E70, DS 140015DD0 AccountCharacter GameID1..10)
{
	PBMSG_HEAD h;
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 3
	BYTE btSlot[10];	// E
};
#pragma pack ()

static_assert(sizeof(PMSG_LEVELUP_POINT) == 15, "PMSG_LEVELUP_POINT must be 15 bytes");
static_assert(sizeof(PMSG_REQ_MASS_STATS) == 7, "PMSG_REQ_MASS_STATS must be 7 bytes");
static_assert(sizeof(SDHP_REQ_EVENT_RANKING) == 16, "SDHP_REQ_EVENT_RANKING must be 16 bytes");
static_assert(sizeof(SDHP_ANS_EVENT_RANKING) == 20, "SDHP_ANS_EVENT_RANKING must be 20 bytes");
static_assert(sizeof(PMSG_ANS_EVENT_RANKING) == 12, "PMSG_ANS_EVENT_RANKING must be 12 bytes");
static_assert(sizeof(PMSG_REQ_RECONNECT_FORCE) == 34, "PMSG_REQ_RECONNECT_FORCE must be 34 bytes");
static_assert(sizeof(PMSG_REQ_AUTOSTAT_SAVE) == 49, "PMSG_REQ_AUTOSTAT_SAVE must be 49 bytes");
static_assert(sizeof(PMSG_ANS_AUTOSTAT_SAVE) == 8, "PMSG_ANS_AUTOSTAT_SAVE must be 8 bytes");
static_assert(sizeof(PMSG_AUTOSTAT_INFO) == 53, "PMSG_AUTOSTAT_INFO must be 53 bytes");
static_assert(sizeof(SDHP_REQ_AUTOSTAT_LOAD) == 12, "SDHP_REQ_AUTOSTAT_LOAD must be 12 bytes");
static_assert(sizeof(SDHP_ANS_AUTOSTAT_LOAD) == 60, "SDHP_ANS_AUTOSTAT_LOAD must be 60 bytes");
static_assert(sizeof(SDHP_REQ_AUTOSTAT_SAVE) == 56, "SDHP_REQ_AUTOSTAT_SAVE must be 56 bytes");
static_assert(sizeof(SDHP_REQ_CHARACTER_LIST_ORDER) == 24, "SDHP_REQ_CHARACTER_LIST_ORDER must be 24 bytes");

struct PMSG_POST_DATA	// C1 FA:10, 188 bytes (dump 140409C10 post, 140409DB0 global post, 140482A00 scramble words)
{
	PBMSG_HEAD2 h;
	BYTE btType;	// 4: 0 post, 2 notice, 3 scramble words
	BYTE btColorRGB[3];	// 5
	char szServerName[50];	// 8
	char szTag[20];	// 3A
	char szName[MAX_ACCOUNT_LEN];	// 4E
	char szMessage[100];	// 58
};

struct PMSG_SET_CHAT_COLOR
{
	PBMSG_HEAD2 h;
	BYTE btInfoMsg[3];
	BYTE btErrorMsg[3];
	BYTE btChatMsg[3];
	BYTE btWhisperMsg[3];
	BYTE btPartyMsg[3];
	BYTE btGuildMsg[3];
	BYTE btGensMsg[3];
	BYTE btAllianceMsg[3];
	BYTE btGMChatMsg[3];
};

struct PMSG_SEND_HITHACK_INFO // C1:FA:14
{
	PBMSG_HEAD2 h;
	DWORD dwHitHackVal1;
	DWORD dwHitHackVal2;
};

#pragma pack (push, 1)
struct PMSG_REQ_CHAOS_MULTIMIX_CHECK	// C1 88 (dump 1405F24C0)
{
	PBMSG_HEAD h;
	BYTE btMixCount;	// 3
	WORD wMixID;	// 4 - CHAOS_TYPE
};
#pragma pack (pop)
static_assert(sizeof(PMSG_REQ_CHAOS_MULTIMIX_CHECK) == 6, "S22 mass mix space check is 6 bytes");

struct PMSG_ANS_CHAOS_MULTIMIX_CHECK
{
	PBMSG_HEAD h;
	BYTE btResult;
};

#pragma pack (push, 1)
// C1 75:01, 10 bytes: debuff effect shown on an object (to it and its viewport)
struct PMSG_DEBUFF_EFFECT
{
	PBMSG_HEAD2 h;
	BYTE NumberH;	// 4: object
	BYTE NumberL;	// 5
	BYTE SourceH;	// 6: who cast it
	BYTE SourceL;	// 7
	BYTE EffectH;	// 8
	BYTE EffectL;	// 9
};

// C1 61:31, 34 bytes (dump 14060C310)
struct PMSG_REQ_REFINE_PENTAGRAM_JEWEL
{
	PBMSG_HEAD2 h;
	BYTE btRefineType;	// 4
	BYTE btSourcePos;	// 5
	BYTE btMaterialPos[3][9];	// 6, 15, 24: material groups
	BYTE btElement;	// 33: new element of the element change
};

// C1 C5:71, 7 bytes: answer of the 61:31 refine (GCAnsRefinePentagramJewel 14060C3D0, place 0) and of every refined item the
// DataServer created (ItemSerialCreateRecv 230, 1403B9932: result 1, place 1 inventory / 2 Gremory Case, inventory position)
struct PMSG_ANS_REFINE_PENTAGRAM_JEWEL
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btPlace;	// 5: 0 none, 1 inventory, 2 Gremory Case (inventory full)
	BYTE btPos;	// 6: inventory position with btPlace 1
};

// C1 61:61, 47 bytes (dump 14060C420)
struct PMSG_REQ_UPGRADE_PENTAGRAM_JEWEL
{
	PBMSG_HEAD2 h;
	BYTE btUpgradeType;	// 4: 0 option level, 1 rank
	BYTE btTargetLevel;	// 5
	BYTE btRankSlot;	// 6
	BYTE btSpecialMode;	// 7
	BYTE btJewelPos;	// 8: errtel
	BYTE btLuckyCharmPos;	// 9
	BYTE btChaosCharmPos;	// 10
	BYTE btMaterialPos[4][9];	// 11, 20, 29, 38: material groups
};

// C1 C5:92, 7 bytes
struct PMSG_ANS_UPGRADE_PENTAGRAM_JEWEL
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btType;	// 5: always 1
	BYTE btJewelPos;	// 6
};

// C1 61:73, 33 bytes (dump 14060CDE0)
struct PMSG_REQ_EARRING_UPGRADE
{
	PBMSG_HEAD2 h;
	BYTE btEarringPos;	// 4
	BYTE btMaterialPos[28];	// 5: EARRING_MIX_MATERIAL_SLOTS
};

// C1 C5:54, 6 bytes (dump 14060CE60: +4 = earring position of the request, +5 = result)
struct PMSG_ANS_EARRING_UPGRADE
{
	PBMSG_HEAD2 h;
	BYTE btEarringPos;	// 4
	BYTE btResult;	// 5: 0 success
};

// C1 61:00, 19 bytes (dump 14060C680)
struct PMSG_REQ_PENTAGRAM_WING_ADD_OPTION
{
	PBMSG_HEAD2 h;
	BYTE btWingPos;	// 4
	BYTE btErrtelPos;	// 5: level 10 at most
	BYTE btMaterial3Pos[9];	// 6
	BYTE btMaterial4Pos[3];	// 15
	BYTE btCharmPos;	// 18: lucky charm (+10)
};

// C1 61:50, 15 bytes (dump 14060C750)
struct PMSG_REQ_PENTAGRAM_WING_OPTION_LEVELUP
{
	PBMSG_HEAD2 h;
	BYTE btWingPos;	// 4
	BYTE btMaterial2Pos[9];	// 5
	BYTE btCharmPos;	// 14: lucky charm (+10%)
};

// C1 C5:90, 6 bytes
struct PMSG_ANS_PENTAGRAM_WING_OPTION_LEVELUP
{
	PBMSG_HEAD2 h;
	BYTE btReserved;	// 4
	BYTE btResult;	// 5
};

// C1 61:08 / 57 / 54 / 02 / 01 / 27, 42 bytes: mastery pentagram / errtel mixes of the Adniel window (dump 14060C820..14060CD10)
struct PMSG_REQ_PENTAGRAM_MASTERY_MIX
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4: pentagram / errtel
	union	// 5
	{
		BYTE btEmblemPos;	// 61:08, 61:57: material 1
		BYTE btCharmPos;	// 61:54: lucky charm
		BYTE btErrtelPos;	// 61:02
		BYTE btOptionSlot;	// 61:01, 61:27
	};
	BYTE btMaterialPos[4][9];	// 6, 15, 24, 33: material groups
};

// C1 C5:02 / C5:74, 6 bytes: errtel level / option level of the mastery items
struct PMSG_ANS_PENTAGRAM_MASTERY_LEVEL
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btResult;	// 5
};

// C1 61:71, 12 bytes (dump 14060C590)
struct PMSG_REQ_PENTAGRAM_SLOT_OPEN
{
	PBMSG_HEAD2 h;
	int iPentagramPos;	// 4
	int iSlotItemPos;	// 8: Slot of Radiance
};

// C1 61:06 / 61:52, 5 bytes: boss / event panel entry
struct PMSG_REQ_EVENT_PANEL
{
	PBMSG_HEAD2 h;
	BYTE btEntry;	// 4
};

// C1 C5:94, 28 bytes
struct PMSG_ANS_EVENT_PANEL_INFO
{
	PBMSG_HEAD2 h;
	BYTE btEntry;	// 4
	BYTE btOpen;	// 5: 1 = the boss is alive
	WORD wX;	// 6
	WORD wY;	// 8
	BYTE btReserved[4];	// 10
	int iRegenSeconds;	// 14: seconds to the respawn
	int iState;	// 18: Kanturu state (dump 1406222B8, entry 2)
	int iDetailState;	// 22: Kanturu detail state (1404F1300)
	BYTE btUserCount;	// 26: users of the Kanturu battle (1404F4CF0)
	BYTE btBattle;	// 27: 1 = boss battle in progress (Lord Silvester room blocked, dump 140622350)
};

// C1 C5:55, 6 bytes
struct PMSG_ANS_EVENT_PANEL_MOVE
{
	PBMSG_HEAD2 h;
	BYTE btEntry;	// 4
	BYTE btResult;	// 5: 0 moved, 1 zen, 2 level, 3 ticket, 4 can not move
};

// C1 61:58, 5 bytes
struct PMSG_REQ_AUTO_MOVE
{
	PBMSG_HEAD2 h;
	BYTE btState;	// 4
};

// C1 61:72, 6 bytes (dump 14032E980)
struct PMSG_REQ_CHANNEL_CHANGE_CG
{
	PBMSG_HEAD2 h;
	short sServerCode;	// 4
};

// C1 4E:23, 5 bytes: muun display option (0..2)
struct PMSG_REQ_MUUN_DISPLAY_OPTION
{
	PBMSG_HEAD2 h;
	BYTE btOption;	// 4
};

// C1 4E:23, 7 bytes: to the user and its viewport
struct PMSG_MUUN_DISPLAY_OPTION
{
	PBMSG_HEAD2 h;
	BYTE NumberH;	// 4
	BYTE NumberL;	// 5
	BYTE btOption;	// 6
};

// C1 59:01, 10 bytes: skill animation without damage; the client mixes the bytes of target and skill (dump 1405F5170)
struct PMSG_REQ_MAGIC_ATTACK_ACTION
{
	PBMSG_HEAD2 h;
	BYTE TargetH;	// 4
	BYTE SkillH;	// 5
	BYTE TargetL;	// 6
	BYTE SkillL;	// 7
	BYTE X;	// 8
	BYTE Y;	// 9
};

// C1 59:01, 12 bytes (dump 1405F5B40)
struct PMSG_MAGIC_ATTACK_ACTION
{
	PBMSG_HEAD2 h;
	BYTE NumberH;	// 4
	BYTE NumberL;	// 5
	BYTE SkillH;	// 6
	BYTE SkillL;	// 7
	BYTE TargetH;	// 8: | 0x80
	BYTE TargetL;	// 9
	BYTE X;	// 10
	BYTE Y;	// 11
};

// C1 6E:01, 14 bytes: add a name to the chat block list
struct PMSG_REQ_CHAT_BLOCK_ADD
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN];	// 4
};

// C1 6E:02, 15 bytes: remove a name of the chat block list
struct PMSG_REQ_CHAT_BLOCK_DEL
{
	PBMSG_HEAD2 h;
	BYTE btIndex;	// 4
	char szName[MAX_ACCOUNT_LEN];	// 5
};

// C2 6E:00, 268 bytes: the whole chat block list
struct PMSG_CHAT_BLOCK_LIST
{
	PWMSG_HEAD2 h;
	BYTE btType;	// 5: 1 load, 2 add, 3 remove
	BYTE btResult;	// 6
	BYTE btCount;	// 7
	CHAT_BLOCK_ENTRY Entry[MAX_CHAT_BLOCK];	// 8
};

// C1 70:00 lucky ticket exchange / 70:01 lucky item smelting, 5 bytes
struct PMSG_REQ_LUCKY_ITEM_USE
{
	PBMSG_HEAD2 h;
	BYTE btPos;	// 4: inventory position
};

// C1 BC:00, 5 bytes
struct PMSG_REQ_ELEMENTAL_BOX_MIX
{
	PBMSG_HEAD2 h;
	BYTE btMixType;	// 4: 11
};

// C2 BE, 517 bytes: MuHelperPlus settings, from the client to save them and to the client when loaded
struct PMSG_MUHELPERPLUS_DATA
{
	PWMSG_HEAD h;
	BYTE btState;	// 4
	BYTE btData[512];	// 5: MUHELPERPLUS_DATA_SIZE
};

// C1 D2:0F, 6 bytes: kind of a cash shop item
struct PMSG_REQ_CASHSHOP_ITEM_KIND
{
	PBMSG_HEAD2 h;
	WORD wItemNum;	// 4
};

// C1 D2:0F, 7 bytes
struct PMSG_ANS_CASHSHOP_ITEM_KIND
{
	PBMSG_HEAD2 h;
	WORD wItemNum;	// 4
	BYTE btKind;	// 6: 0 unknown, 2 ItemKindA 7, 3 listed event items, 4 the rest
};

// C1 E8:00, 7 bytes
struct PMSG_REQ_OVERLAP_ITEM_SPLIT
{
	PBMSG_HEAD2 h;
	BYTE btSourcePos;	// 4: inventory 12..203, event inventory 0..31
	BYTE btInventoryType;	// 5: 0 inventory, 1 event inventory (dump CGOverlapItemSplitRequest 14061DE74)
	BYTE btCount;	// 6: count moved to the new stack (0 = hack attempt)
};

// C1 E8:02, 5 bytes: one per inventory stack the bundle went through
struct PMSG_ANS_BUNDLE_ITEM_INVENTORY
{
	PBMSG_HEAD2 h;
	BYTE btPos;	// 4
};

// C1 02:3A, 5 bytes
struct PMSG_REQ_ANNIVERSARY_REWARD
{
	PBMSG_HEAD2 h;
	BYTE btLevel;	// 4
};

// C1 31:01, 5 bytes
struct PMSG_ACCOUNT_UNLOCKED	// C2 55:21, 9 bytes (dump 14061F650): answer to B1:35 when the account has no security lock
{
	PWMSG_HEAD2 h;
	BYTE btState[4];	// 5: all 1
};

struct PMSG_EVENT_TIMER	// C1 A5:01, 16 bytes (dump 14061CC40)
{
	PBMSG_HEAD2 h;
	BYTE btType;	// 4: 5 class quest area
	BYTE btSubType;	// 5
	BYTE btReserved[2];	// 6
	int iTime;	// 8: ms
	BYTE btStop;	// 12
	BYTE btReserved2[3];	// 13
};

struct PMSG_REQ_IMPERIAL_GUARDIAN_ENTER
{
	PBMSG_HEAD2 h;
	BYTE btEventLevel;	// 4
};

// C3 41:60, 32 bytes: projectile of an enhanced skill (4th / 5th tree, S22 skills)
struct PMSG_SKILL_PROJECTILE
{
	PBMSG_HEAD2 h;
	BYTE SkillH;	// 4
	BYTE SkillL;	// 5
	BYTE NumberH;	// 6
	BYTE NumberL;	// 7
	BYTE btReserved[4];	// 8
	int iX;	// 12
	int iY;	// 16
	BYTE btDir;	// 20
	BYTE btDistance;	// 21
	BYTE btSubCount;	// 22: 1148 Magic Arrow 4, 1158 Sword Inertia 3
	BYTE btReserved2;	// 23
	float fSpeed;	// 24
	BYTE btRange;	// 28
	BYTE btCount;	// 29: blood count - 1 of 2049, 1 for 1148
	BYTE btValue1;	// 30: 1149 / 1211 enhance 1012 + 5, 2001 5
	BYTE btValue2;	// 31: 1149 5 - enhance 1151, 1211 / 2001 5
};

// C3 41:35: the targets hit by an area skill, WORD targets follow
struct PMSG_SKILL_TARGET_LIST
{
	PBMSG_HEAD2 h;
	WORD wSkill;	// 4
	WORD wIndex;	// 6: caster
	WORD wCount;	// 8
};

// C3 41:35, 50 bytes: up to 10 targets with their hit count
struct PMSG_SKILL_TARGET_HIT_LIST
{
	PBMSG_HEAD2 h;
	WORD wSkill;	// 4
	WORD wIndex;	// 6: caster
	WORD wCount;	// 8
	WORD wTarget[10];	// 10: the first is the main target
	WORD wHit[10];	// 30
};

// C3 30, 26 bytes: targets of Dark Side / Oversting (10000 = none)
struct PMSG_SKILL_DARKSIDE_TARGET
{
	PBMSG_HEAD h;
	WORD wSkill;	// 3
	WORD wTarget[MAX_DARKSIDE_TARGET];	// 5
	BYTE btReserved;	// 25
};
#pragma pack (pop)

class GameProtocol
{
public:

	GameProtocol();
	~GameProtocol();

	void ProtocolCore(BYTE protoNum, LPBYTE aRecv, int aLen, int aIndex, BOOL Encrypt, BOOL bMobileFrame, int iSerial);	// dump 1405CA8B0; iSerial -1 = C1/C2

	// S22 platform handshake (ProtocolS22.cpp)
	void GCSendPlatformHandshake(int aIndex);
	bool CGPlatformHandshake(BYTE* aRecv, int aLen, int aIndex);
	void GCSendMobileCryptoKey(int aIndex);	// dump 14027FF10
	void GCPlatformHandshakeResult(int aIndex);	// dump 1405D0210 (SessionData 1400A9080: VM, generated locally)
	bool CheckLoginHwidSignature(PMSG_IDPASS* lpMsg, const char* lpHWID, int aIndex);	// local integration: F3:03 +0x6B (client 10D357C0)

	// S22 requests (ProtocolS22.cpp)
	void CGPendingRequest(const char* szHandler, DWORD64 dwDumpVA, BYTE* aRecv, int aIndex);
	void CGReqCharacterNameChange(BYTE* aRecv, int aIndex);
	void CGReqCharacterNameCheck(BYTE* aRecv, int aIndex);
	void CGReqSwitchScrollState(int aIndex);	// B7:01, dump 14061EE60
	void CGReqBaseBallClick(BYTE* aRecv, int aIndex);
	void CGReqBaseBallStart(BYTE* aRecv, int aIndex);
	void CGReqJewelBingoGetReward(BYTE* aRecv, int aIndex);
	void CGReqJewelBingoStart(BYTE* aRecv, int aIndex);
	void CGReqJewelBingoInfo(BYTE* aRecv, int aIndex);
	void CGReqJewelBingoSelectJewel(BYTE* aRecv, int aIndex);
	void CGReqJewelBingoPlaceJewel(BYTE* aRecv, int aIndex);
	void CGReqBombGameGetReward(BYTE* aRecv, int aIndex);
	void CGReqBombGameMarkCell(BYTE* aRecv, int aIndex);
	void CGReqBombGameOpen(BYTE* aRecv, int aIndex);
	void CGReqBombGameStart(BYTE* aRecv, int aIndex);
	void CGReqBombGameOpenCell(BYTE* aRecv, int aIndex);
	void CGReqBlessingBoxUseSkill(BYTE* aRecv, int aIndex);
	void CGReqBlessingBoxRanking(BYTE* aRecv, int aIndex);
	void CGReqAnniversaryRewardList(BYTE* aRecv, int aIndex);
	void CGReqAnniversaryGetReward(PMSG_REQ_ANNIVERSARY_REWARD *lpMsg, int aIndex);
	void CGReqImperialGuardianEnter(BYTE* aRecv, int aIndex);
	void CGReqImperialGuardianInfo(BYTE* aRecv, int aIndex);
	void CGReqMuun23(PMSG_REQ_MUUN_DISPLAY_OPTION *lpMsg, int aIndex);
	void CGMagicAttackAction(PMSG_REQ_MAGIC_ATTACK_ACTION *lpMsg, int aIndex);
	void CGReq59_Other(BYTE* aRecv, int aIndex);
	void CGReqChatBlock(BYTE* aRecv, int aIndex);
	void GCChatBlockList(int aIndex, BYTE btType, BYTE btResult);
	void CGReqItemExchange70(BYTE* aRecv, int aIndex);
	void CGReqLuckyItemUse(PMSG_REQ_LUCKY_ITEM_USE *lpMsg, int aIndex);
	void CGReqPlayTime(BYTE* aRecv, int aIndex);
	void CGReqShopItemList(BYTE* aRecv, int aIndex);
	void CGReqAutoStatSave(PMSG_REQ_AUTOSTAT_SAVE *lpMsg, int aIndex);	// AB:00, dump 14009A710
	void GDReqAutoStatLoad(int aIndex);	// C3:B0, dump 14009A490
	void DGAnsAutoStatLoad(SDHP_ANS_AUTOSTAT_LOAD *lpMsg);	// dump 14009A540
	void GDReqAutoStatSave(int aIndex);	// C3:B1, dump 14009A5F0
	void GCAutoStatInfoSend(int aIndex);	// AB:02, dump 14009A7D0
	void CGReqElementalBoxMix(PMSG_REQ_ELEMENTAL_BOX_MIX *lpMsg, int aIndex);
	void CGReqMuHelperPlusSave(PMSG_MUHELPERPLUS_DATA *lpMsg, int aIndex);
	void CGReqD7(BYTE* aRecv, int aIndex);
	void CGReqDSN(BYTE* aRecv, int aIndex);
	void CGReqCashShop(BYTE* aRecv, int aIndex);
	void CGReqPartyMatching(BYTE* aRecv, int aIndex);
	void CGReqBossZone(BYTE* aRecv, int aIndex);
	void CGReqLabyrinth(BYTE* aRecv, int aIndex);
	void CGReqSocketItem(BYTE* aRecv, int aIndex);
	void CGReqPersonalStore(BYTE* aRecv, int aIndex);
	void CGReqSkillTree4th(BYTE* aRecv, int aIndex);
	void CGReqArtifact(BYTE* aRecv, int aIndex);
	void CGReqMisc97(BYTE* aRecv, int aIndex, int iSize);
	void CGReqQuestZoneB1(BYTE* aRecv, int aIndex);
	void CGReqAccountUnlocked(int aIndex);
	void CGReqItemMixE8(BYTE* aRecv, int aIndex);
	void CGOverlapItemSplitRequest(PMSG_REQ_OVERLAP_ITEM_SPLIT *lpMsg, int aIndex);	// E8:00, dump 14061CEE0
	void CGBundleItemInventory(int aIndex);	// E8:02, dump 14061E4C0
	void CG_Req_Enter_ITR_Alone(int iIndex);	// ITR AlternativeMode
	void CGReqChannelList(int aIndex);	// 61:75
	void CGReqChannelChange(PMSG_REQ_CHANNEL_CHANGE_CG *lpMsg, int aIndex);	// 61:72
	void ReqChannelChange(int aIndex, short sServerCode, WORD wMapNumber, BYTE btX, BYTE btY);	// dump 14032EC80
	void CGReqPentagram(BYTE* aRecv, int aIndex);
	void CGReqEventBF(BYTE* aRecv, int aIndex, int iSize);
	void CGReqNpcCheckD0(BYTE* aRecv, int aIndex);
	void CGReqQuestGroup(BYTE* aRecv, int aIndex);
	void CGReqCustomFA(BYTE* aRecv, int aIndex);
	void CGReqCustomMenu(PMSG_REQ_CUSTOM_MENU *lpMsg, int aIndex);	// FA:20, dump 140622BD0
	void CGReqEventRanking(PMSG_REQ_EVENT_RANKING *lpMsg, int aIndex);	// FA:23, dump 1400A39E0
	void DGAnsEventRanking(SDHP_ANS_EVENT_RANKING *lpMsg);	// ExDataServer BD:10, dump 1400A3A90
	void CGReqClientPause(PMSG_REQ_CLIENT_PAUSE *lpMsg, int aIndex);	// FA:40, dump 1406239D0
	void CGReqMassAddStats(PMSG_REQ_MASS_STATS *lpMsg, int aIndex);	// FA:90, dump 140621330
	void CGReqMassDecStats(PMSG_REQ_MASS_STATS *lpMsg, int aIndex);	// FA:91, dump 140620F40
	void CGReconnectForce(PMSG_REQ_RECONNECT_FORCE *lpMsg, int aIndex);	// FA:E3, dump 14061CB60
	void CGReqFPSCheck(PMSG_REQ_FPS_CHECK *lpMsg, int aIndex);	// FA:F0, dump 14061AE60
	void CGReqCharacterListOrder(PMSG_REQ_CHARACTER_LIST_ORDER *lpMsg, int aIndex);	// 97:32, dump 140620E70
	void LogUnknownSubcode(BYTE* aRecv, int aIndex);	// dump ProtocolCore LABEL_596
	void CGDuelProtocol(BYTE* aRecv, int aIndex);
	void MsgSendV2(LPOBJ lpObj, unsigned char* Msg, int size);
	void ChatSendV2(LPOBJ lpObj, unsigned char* Msg, int size);
	void CGLiveClient(PMSG_CLIENTTIME* lpClientTime, short aIndex);
	void GCResultSend(int aIndex, unsigned char headcode, unsigned char result);
	void ChatSend(LPOBJ lpObj, char* szChat);
	void AllSendServerMsg(char* chatmsg);
	void DataSendAll(unsigned char* lpMsg, int iMsgSize);
	void ChatTargetSend(LPOBJ lpObj, char* szChat, int senduser);
	void PChatProc(PMSG_CHATDATA* lpChat, short aIndex);
	void GCServerMsgSend(unsigned char msg, int aIndex);
	void GCServerMsgStringSend(char* szMsg, int aIndex, BYTE type);
	void GCServerMsgStringSendEx(int aIndex, BYTE type, LPSTR szMsg, ...);
	void GCServerMsgStringSendAll(LPSTR  szMsg, BYTE type);
	void GCServerMsgStringSendGuild(_GUILD_INFO_STRUCT* lpNode, char* szMsg, unsigned char type);
	void GCServerMsgStringSendGuildLang(_GUILD_INFO_STRUCT* lpNode, BYTE type, int iTextID, ...);	// Lang text in the language of each member
	void GCServerMsgStringSendAllLang(BYTE type, int iTextID, ...);	// Lang text in the language of each user
	void GCMapEventStateSend(int map, unsigned char state, unsigned char event);
	void CGChatWhisperRecv(PMSG_CHATDATA_WHISPER* lpMsg, int aIndex);
	void SCPJoinResultSend(int aIndex, unsigned char result);
	void CSPJoinIdPassRequest(PMSG_IDPASS* lpMsg, int aIndex);
	void GCJoinBillCheckSend(char* AccountId, int aIndex);
	void GCJoinResult(unsigned char result, int aIndex);
	void GCManualPlayTimeSend(int aIndex);	// dump 140623B70: BF:53 ManualPlay play time left
	void GCJoinSocketResult(unsigned char result, SOCKET Socket);
	void CGClientCloseMsg(PMSG_CLIENTCLOSE* lpMsg, int aIndex);
	void GCCloseMsgSend(int aIndex, unsigned char result);
	void CGClientMsg(PMSG_CLIENTMSG* lpMsg, int aIndex);
	void CGPCharacterCreate(PMSG_CHARCREATE* lpMsg, int aIndex);
	void CGPCharDel(PMSG_CHARDELETE* lpMsg, int aIndex);
	void CGPCharacterMapJoinRequest(PMSG_CHARMAPJOIN* lpMsg, int aIndex);
	void GCLevelUpMsgSend(int aIndex, int iSendEffect);
	void GCLevelUpPointSend(int aIndex, BYTE btStatType = LEVELUP_STAT_STRENGTH);	// FA:90, value of a stat and free points
	void CGLevelUpPointAdd(PMSG_LVPOINTADD* lpMsg, int aIndex);
	void GCInventoryItemOneSend(int aIndex, int pos);
	void GCSendRuud(int aIndex, int iTotalRuud, int iObtainRuud, bool bNotify);
	void CGReqUseInventoryItemBag(struct PMSG_REQ_USE_ITEMBAG * lpMsg, int aIndex);
	void ConsumeInventoryItemBag(int aIndex, int iPos, bool bEvent);
	int GetEventInventoryFreeCount(LPOBJ lpObj);
	void GCPkLevelSend(int aIndex, unsigned char pklevel);
	void GCMagicListOneSend(int aIndex, char Pos, unsigned short type, unsigned char level, unsigned short skill, BYTE btListType);
	void GCMagicListOneDelSend(int aIndex, char Pos, unsigned short type, BYTE level, unsigned short skill, BYTE btListType);
	void GCMagicListMultiSend(LPOBJ lpObj, BYTE btListType);
	void GCEquipmentSend(int aIndex);
	void GCRecallMonLife(int aIndex, int maxlife, int life);
	void GCTimeViewSend(int aIndex, int second);
	void GCGoalSend(int aIndex, char* Name1, unsigned char score1, char* Name2, unsigned char score2);
	void GCSkillKeyRecv(PMSG_SKILLKEY* lpMsg, int aIndex);
	void GCSkillKeySend(int aIndex, LPBYTE keybuffer, BYTE GO, BYTE Qk, BYTE Wk, BYTE Ek, BYTE ChatWnd, BYTE Rk, int QWER, BYTE SwitchModeTime, BYTE ScreenRefreshTime, const BYTE* MenuOrder);
	void GCMoneySend(int aIndex, unsigned long money);
	void CGItemGetRequest(PMSG_ITEMGETREQUEST* lpMsg, int aIndex);
	bool CGItemDropRequest(PMSG_ITEMTHROW* lpMsg, int aIndex, int drop_type);
	void GCItemMoveResultSend(int aIndex, unsigned char result, WORD pos, unsigned char* const ItemInfo);
	void CGInventoryItemMove(PMSG_INVENTORYITEMMOVE* lpMsg, int aIndex);
	void GCEquipmentChange(int aIndex, int pos);
	void CGTalkRequestRecv(PMSG_TALKREQUEST* lpMsg, int aIndex);
	void GCUserWarehouseSend(LPOBJ lpObj);
	void CGBuyRequestRecv(PMSG_BUYREQUEST* lpMsg, int aIndex);
	void CGSellRequestRecv(PMSG_SELLREQUEST* lpMsg, int aIndex);
	void CGSellEventItem(PMSG_SELLREQUEST* lpMsg, int aIndex, SHOP_DATA * lpShopData);	// S22 event inventory sale (dump 1405E115F)
	int  GetNeedMoneyItemDurRepaire(/*int aIndex, */class CItem* DurItem, int RequestPos);
	void ItemDurRepaire(LPOBJ lpObj, /*int aIndex, */class CItem* DurItem, int pos, int RequestPos);
	void CGModifyRequestItem(PMSG_ITEMDURREPAIR* lpMsg, int aIndex);
	void CGTradeRequestSend(PMSG_TRADE_REQUEST* lpMsg, int aIndex);
	void CGTradeResponseRecv(PMSG_TRADE_RESPONSE* lpMsg, int aIndex);
	bool GCTradeResponseSend(BYTE response, int aIndex, LPSTR id, WORD level, int GuildNumber);
	int GCTradeOtherDel(int aIndex, BYTE tradeindex);
	int GCTradeOtherAdd(int aIndex, BYTE tradeindex, LPBYTE iteminfo);
	void CGTradeMoneyRecv(PMSG_TRADE_GOLD* lpMsg, int aIndex);
	bool GCTradeMoneyOther(int aIndex, DWORD money);
	bool GCTradeOkButtonSend(int aIndex, unsigned char flag);
	void CGTradeOkButtonRecv(PMSG_TRADE_OKBUTTON* lpMsg, int aIndex);
	void CGTradeCancelButtonRecv(int aIndex);
	void CGTradeResult(int aIndex, unsigned char result);
	void CGPartyRequestRecv(PMSG_PARTYREQUEST* lpMsg, int aIndex);
	void CGPartyRequestResultRecv(PMSG_PARTYREQUESTRESULT* lpMsg, int aIndex);
	void CGPartyList(int aIndex);
	void CGPartyListAll(int pnumber);
	void CGPartyDelUser(PMSG_PARTYDELUSER* lpMsg, int aIndex, int nType, BYTE btDelType = 0);
	void GCPartyDelUserSend(int aIndex);
	void GCPartyDelUserSendNoMessage(int aIndex);
	void CGGuildRequestRecv(PMSG_GUILDJOINQ* lpMsg, int aIndex);
	void CGGuildRequestResultRecv(PMSG_GUILDQRESULT* lpMsg, int aIndex);
	void CGGuildListAll(int pnumber);
	void CGGuildDelUser(PMSG_GUILDDELUSER* lpMsg, int aIndex);
	void GCGuildMasterQuestionSend(int aIndex);
	void CGGuildMasterAnswerRecv(PMSG_GUILDMASTERANSWER* lpMsg, int aIndex);
	void CGGuildMasterInfoSave(int aIndex,PMSG_GUILDINFOSAVE* lpMsg);
	void GCGuildViewportNowPaint(int aIndex, char* guildname, unsigned char* Mark, int isGuildMaster);
	void GCGuildViewportDelNow(int aIndex, int isGuildMaster);
	void GCManagerGuildWarEnd(char* GuildName);
	void GCManagerGuildWarSet(char* GuildName1, char* GuildName2, int type);
	void GCGuildWarRequestResult(char* GuildName, int aIndex, int type);
	void GCGuildWarRequestSend(char* GuildName, int aIndex, int type);
	void GCGuildWarRequestSendRecv(PMSG_GUILDWARSEND_RESULT* lpMsg, int aIndex);
	void GCGuildWarDeclare(int aIndex, char* _guildname);
	void GCGuildWarEnd(int aIndex, unsigned char result, char* _guildname);
	void GCGuildWarScore(int aIndex);
	void CGWarehouseMoneyInOut(int aIndex,PMSG_WAREHOUSEMONEYINOUT* lpMsg);
	void GCWarehouseInventoryMoneySend(int aIndex, unsigned char result, int money, int wmoney);
	void CGWarehouseUseEnd(int aIndex);
	void GCWarehouseStateSend(int aIndex, unsigned char state);
	void GCWarehouseRecivePassword(int aIndex,PMSG_WAREHOUSEPASSSEND* lpMsg);
	void GCUserChaosBoxSend(LPOBJ lpObj, int iChaosBoxType);
	void CGChaosBoxItemMixButtonClick(PMSG_CHAOSMIX* aRecv, int aIndex);
	void CGChaosBoxUseEnd(int aIndex);
	void PMoveProc(PMSG_MOVE* lpMove, int aIndex);
	void RecvPositionSetProc(PMSG_POSISTION_SET* lpMove, int aIndex, bool bFromClient = false);	// dump 1405F3680
	void CGAttack(PMSG_ATTACK* lpMsg, int aIndex);
	void GCDamageSendPoison(int aIndex, int damage, int iShieldDamage);
	void GCDamageSend(int aIndex, int TargetIndex, int AttackDamage, int MSBFlag, int MSBDamage, int iShieldDamage, BYTE btFlag = 0);
	void GCDebuffEffectSend(LPOBJ lpObj, int aSourceIndex, WORD wEffect);	// dump 14061A8C0
	void GCKillPlayerExpSend(int aIndex, int TargetIndex, UINT64 exp, int AttackDamage, int MSBFlag, INT64 i64BonusExp = 0, INT64 i64BaseExp = 0, int iMonsterClass = -1);	// dump 1405F4280
	void GCKillPlayerMasterExpSend(int aIndex, int TargetIndex, UINT64 exp, int AttackDamage, BOOL MSBFlag, INT64 i64BonusExp = 0, INT64 i64BaseExp = 0, int iMonsterClass = -1);
	void GCDiePlayerSend(LPOBJ lpObj, int TargetIndex, WORD skill, int KillerIndex);
	void GCActionSend(LPOBJ lpObj, BYTE ActionNumber, int aIndex, int aTargetIndex);
	void CGActionRecv(PMSG_ACTION* lpMsg, int aIndex);
	void CGMagicAttack(LPBYTE lpRecv, int aIndex);
	void CGRageAttack(LPBYTE lpRecv, int aIndex);
	void GCMagicAttackNumberSend(LPOBJ lpObj, WORD MagicNumber, int usernumber, unsigned char skillsuccess);
	void GCMonkMagicAttack(LPOBJ lpObj, WORD MagicNumber, int usernumber,  unsigned char skillsuccess);
	void GCMagicCancelSend(LPOBJ lpObj, WORD MagicNumber);
	void GCMagicCancel(PMSG_MAGICCANCEL * lpMsg, int aIndex);
	void GCUseEffectItem2(LPOBJ lpObj, int iEffectUseOption, int iOptionType, int iEffectType, int iLeftTime);
	void CGMagicCancel(PMSG_MAGICCANCEL* lpMsg, int aIndex);
	void GCUseMonsterSkillSend(LPOBJ lpObj, LPOBJ lpTargetObj, int iSkillNumber);
	void GCStateInfoSend(LPOBJ lpObj, unsigned char state, int BuffViewport);
	void CGTeleportRecv(PMSG_TELEPORT* lpMsg, int aIndex);
	void CGReqMapMove(PMSG_REQ_MAPMOVE *lpMsg, int iIndex);
	void GCSendMapMoveCheckSum(LPOBJ lpObj);
	void CGTargetTeleportRecv(PMSG_TARGET_TELEPORT* lpMsg, int aIndex);
	void GCTeleportSend(LPOBJ lpObj, unsigned short MoveNumber, BYTE MapNumber, BYTE MapX, BYTE MapY, BYTE Dir);
	void CGBeattackRecv(unsigned char* lpRecv, int aIndex, int magic_send);
	void CGDurationMagicRecv(LPBYTE lpRecv, int aIndex);
	void ObjectMapJoinPositionSend(short aIndex);
	void CGUseItemRecv(PMSG_USEITEM* lpMsg, int aIndex);
	void GCReFillSend(int aIndex, int Life, BYTE Ipos, unsigned char flag,  int wShield);
	void GCManaSend(int aIndex, int Mana, BYTE Ipos, unsigned char flag,  int BP);
	void GCInventoryItemDeleteSend(int aIndex, BYTE pos, unsigned char flag);
	void GCItemUseSpecialTimeSend(int aIndex, unsigned char number, int time);
	void GCItemDurSend(int aIndex, BYTE pos, unsigned char dur, unsigned char flag, WORD wCount = 0);
	void GCItemDurSend2(int aIndex, BYTE pos, unsigned char dur, unsigned char flag);
	void CGWeatherSend(int aIndex, BYTE weather);
	void GCServerCmd(int aIndex, BYTE type, unsigned char Cmd1, unsigned char Cmd2);
	void GCReqmoveDevilSquare(PMSG_REQ_MOVEDEVILSQUARE* lpMsg, int aIndex, int iSize);
	void AllSendSameMapMsg(unsigned char* Msg, int size, unsigned char mapnumber);
	void GCUseEndEventChipRescv(int aIndex);
	void GCUseRenaChangeZenRecv(PMSG_EXCHANGE_EVENTCHIP* lpMsg, int aIndex);
	void CGRequestQuestInfo(int aIndex);
	void GCSendQuestInfo(int aIndex, int QuestIndex);
	void CGSetQuestState(PMSG_SETQUEST* lpMsg, int aIndex);
	void GCSetQuestStateResult(int aIndex, BYTE btQuestIndex);
	void GCEventTimerSend(int aIndex, int iTime, BYTE btSubType, BYTE btType, BYTE btStop);
	void GCSendQuestPrize(int aIndex, unsigned char Type, unsigned char Count);
	void CGCloseWindow(int aIndex);
	void CGRequestEnterBloodCastle(PMSG_REQ_MOVEBLOODCASTLE* lpMsg, int iIndex, int iSize);
	void CGRequestEnterChaosCastle(PMSG_REQ_MOVECHAOSCASTLE* lpMsg, int iIndex, int iSize);
	void CGRequestRepositionUserInChaosCastle(PMSG_REQ_REPOSUSER_IN_CC* lpMsg, int aIndex);
	void CGRequestLottoRegister(PMSG_REQ_2ANV_LOTTO_EVENT* lpMsg, int aIndex);
	void CGDuelStartRequestRecv(PMSG_REQ_START_DUEL* lpMsg, int aIndex);
	void CGDuelEndRequestRecv(PMSG_REQ_END_DUEL* lpMsg, int aIndex);
	void CGDuelOkRequestRecv(PMSG_ANS_DUEL_OK* lpMsg, int aIndex);
	void GCSendDuelScore(int aIndex1, int aIndex2);
	void GCSendGetItemInfoForParty(int aIndex, class CMapItem* lpItem);
	void GCSendEffectInfo(int aIndex, BYTE btType);
	void CGRequestPetItemCommand(PMSG_REQUEST_PET_ITEM_COMMAND* lpMsg, int aIndex);
	void CGRequestPetItemInfo(PMSG_REQUEST_PET_ITEMINFO* lpMsg, int aIndex);
	void GCGuildViewportInfo(PMSG_REQ_GUILDVIEWPORT* aRecv, int aIndex);
	void CGGuildAssignStatus(PMSG_GUILD_ASSIGN_STATUS_REQ* aRecv, int aIndex);
	void CGRelationShipReqJoinBreakOff(PMSG_RELATIONSHIP_JOIN_BREAKOFF_REQ* aRecv, int aIndex);
	void CGRelationShipAnsJoinBreakOff(PMSG_RELATIONSHIP_JOIN_BREAKOFF_ANS* aRecv, int aIndex);
	void CGUnionList(PMSG_UNIONLIST_REQ* aRecv, int aIndex);
	void CGRelationShipReqKickOutUnionMember(PMSG_KICKOUT_UNIONMEMBER_REQ* aRecv, int aIndex);
	void CGReqMapSvrAuth(PMSG_REQ_MAPSERVERAUTH* lpMsg, int iIndex);
	void GCAnsMapSvrAuth(int iIndex, int iResult);
	void CGReqCastleSiegeState(PMSG_REQ_CASTLESIEGESTATE* lpMsg, int iIndex);
	void GCAnsCastleSiegeState(int iIndex, int iResult, char* lpszGuildName, char* lpszGuildMaster);
	void CGReqRegCastleSiege(PMSG_REQ_REGCASTLESIEGE* lpMsg, int iIndex);
	void GCAnsRegCastleSiege(int iIndex, int iResult, char* lpszGuildName);
	void CGReqGiveUpCastleSiege(PMSG_REQ_GIVEUPCASTLESIEGE* lpMsg, int iIndex);
	void GCAnsGiveUpCastleSiege(int iIndex, int iResult, int bGiveUp, int iMarkCount, char* lpszGuildName);
	void CGReqGuildRegInfo(PMSG_REQ_GUILDREGINFO* lpMsg, int iIndex);
	void GCAnsGuildRegInfo(int iIndex, int iResult,CSP_ANS_GUILDREGINFO* lpMsgResult);
	void CGReqRegGuildMark(PMSG_REQ_REGGUILDMARK* lpMsg, int iIndex);
	void GCAnsRegGuildMark(int iIndex, int iResult,CSP_ANS_GUILDREGMARK* lpMsgResult);
	void CGReqNpcBuy(PMSG_REQ_NPCBUY* lpMsg, int iIndex);
	void GCAnsNpcBuy(int iIndex, int iResult, int iNpcNumber, int iNpcIndex);
	void CGReqNpcRepair(PMSG_REQ_NPCREPAIR* lpMsg, int iIndex);
	void GCAnsNpcRepair(int iIndex, int iResult, int iNpcNumber, int iNpcIndex, int iNpcHP, int iNpcMaxHP);
	void CGReqNpcUpgrade(PMSG_REQ_NPCUPGRADE* lpMsg, int iIndex);
	void GCAnsNpcUpgrade(int iIndex, int iResult, int iNpcNumber, int iNpcIndex, int iNpcUpType, int iNpcUpValue);
	void CGReqTaxMoneyInfo(PMSG_REQ_TAXMONEYINFO* lpMsg, int iIndex);
	void GCAnsTaxMoneyInfo(int iIndex, int iResult, BYTE btTaxRateChaos, BYTE btTaxRateStore, __int64 i64Money);
	void CGReqTaxRateChange(PMSG_REQ_TAXRATECHANGE* lpMsg, int iIndex);
	void GCAnsTaxRateChange(int iIndex, int iResult, BYTE btTaxType, int iTaxRate);
	void CGReqMoneyDrawOut(PMSG_REQ_MONEYDRAWOUT* lpMsg, int iIndex);
	void GCAnsMoneyDrawOut(int iIndex, int iResult, __int64 i64Money);
	void GCAnsCsGateState(int iIndex, int iResult, int iGateIndex);
	void CGReqCsGateOperate(PMSG_REQ_CSGATEOPERATE* lpMsg, int iIndex);
	void GCAnsCsGateOperate(int iIndex, int iResult, int iGateIndex, int iGateOperate);
	void GCAnsCsGateCurState(int iIndex, int iGateIndex, int iGateOperate);
	void GCAnsCsAccessSwitchState(int iIndex, int iSwitchIndex, int iSwitchUserIndex, BYTE btSwitchState);
	void GCAnsCsAccessCrownState(int iIndex, BYTE btCrownState);
	void GCAnsCsNotifyStart(int iIndex, BYTE btStartState);
	void GCAnsCsMapSvrTaxInfo(int iIndex, BYTE btTaxType, BYTE btTaxRate);
	void GCAnsCsLeftTimeAlarm(BYTE btHour, BYTE btMinute);
	void GCAnsSelfCsLeftTimeAlarm(int iIndex, BYTE btHour, BYTE btMinute);
	void CGReqCsSetEnterHuntZone(PMSG_REQ_CSHUNTZONEENTER* lpMsg, int iIndex);
	void GCAnsCsSetEnterHuntZone(int iIndex, BYTE btResult, BYTE btEnterHuntZone);
	void CGReqNpcDbList(PMSG_REQ_NPCDBLIST* lpMsg, int iIndex);
	void CGReqCsRegGuildList(PMSG_REQ_CSREGGUILDLIST* lpMsg, int iIndex);
	void CGReqCsAttkGuildList(PMSG_REQ_CSATTKGUILDLIST* lpMsg, int iIndex);
	void CGReqWeaponUse(PMSG_REQ_USEWEAPON* aRecv, int iIndex);
	void CGReqWeaponDamageValue(PMSG_REQ_WEAPON_DAMAGE_VALUE* aRecv, int iIndex);
	void CGReqGuildMarkOfCastleOwner(PMSG_REQ_GUILDMARK_OF_CASTLEOWNER* aRecv, int iIndex);
	void CGReqCrywolfInfo(PMSG_REQ_CRYWOLF_INFO* lpMsg, int iIndex);
	void GCAnsCrywolfInfo(int iIndex, BYTE btOccupationState, BYTE btCrywolfState);
	void CGReqAlatrContract(PMSG_REQ_CRYWOLF_ALTAR_CONTRACT* lpMsg, int iIndex);
	void CGReqPlusChaosRate(PMSG_REQ_CRYWOLF_BENEFIT_PLUS_CHAOSRATE* lpMsg, int iIndex);
	void CGReqKanturuStateInfo(PMSG_REQ_KANTURU_STATE_INFO* lpMsg, int iIndex);
	void GCReqEnterKanturuBossMap(PMSG_REQ_ENTER_KANTURU_BOSS_MAP* lpMsg, int iIndex);
	void GCIllusionTempleSendReward(int aIndex);
	void WereWolfQuarrelCheck(int aIndex);
	void GateKeeperCheck(int aIndex);
	void GCMasterLevelUpMsgSend(int aIndex);
	void CGReqIllusionTempleUseSkill(PMSG_REQ_USEILLUSIONTEMPLESKILL * aRecv, int aIndex, int iSize);
	void CGReqLuckyCoinRegister(PMSG_REQ_LUCKYCOIN_REGISTER * aRecv, int aIndex);
	void CGReqLuckyCoinInfo(int aIndex);
	void CGReqLuckyCoinTrade(PMSG_REQ_LUCKYCOIN_TRADE * aRecv, int aIndex);
	void GCAnsLuckyCoinTrade(int aIndex, BYTE Result);
	void CGReqMuBotUse(int aIndex, PMSG_MUBOT_SWITCH *aRecv);
	void GCAnsMuBotUse(int aIndex, BYTE Status, DWORD Time, DWORD Money);
	void CGReqMuBotSaveData(int aIndex, PMSG_MUBOT_DATASAVE *aRecv);
	void GCAnsMuBotData(int aIndex, BYTE btUnk, BYTE * MuBotData);
	void CGReqCastleHuntZoneEntrance(PMSG_REQ_MOVE_TO_CASTLE_HUNTZONE* aRecv, int aIndex);
	void GCSendObjectCreationState(int iObjectIndex);
	void CGReqFileCrcRecv(int aIndex, PMSG_REQ_CRCDATA * aRecv);
	void GCElementalDamageSend(int aIndex, int TargetIndex, int Damage, int Elemental, BYTE btDamageType = 0);
	void GCSendErtelInfo(int aIndex);
	void GCObjectLifeInfo(int iIndex, short sObjNum, int iMaxLife, int iCurLife);
	void CGAgilityRecv(int aIndex, PMSG_AGILITYSEND * aRecv);
	void GCPriceSend(int aIndex, BYTE type, SHOP_DATA *lpShopData);
	int OnCGInviteDuel(LPPMSG_REQ_DUEL_INVITE lpMsg, int aIndex);
	int OnCGAnswerDuel(LPPMSG_ANS_DUEL_ANSWER lpMsg, int aIndex);
	int OnCGLeaveDuel(LPPMSG_REQ_DUEL_EXIT lpMsg, int aIndex);
	int OnDuelChannelJoin(LPPMSG_REQ_DUEL_JOINCNANNEL lpMsg, int aIndex);
	int OnDuelChannelLeave(LPPMSG_REQ_DUEL_LEAVECNANNEL lpMsg, int aIndex);
	void CGReqRegGensMember(_tagPMSG_REQ_REG_GENS_MEMBER *lpMsg, int iIndex);
	void CGReqSecedeGensMember(_tagPMSG_REQ_SEGEDE_GENS_MEMBER *lpMsg, int iIndex);
	void CGReqGensReward(_tagPMSG_GENS_REWARD_CODE *lpMsg, int iIndex);
	void CGReqGensMemberInfo(_tagPMSG_REQ_GENS_INFO *lpMsg, int iIndex);
	void CGInventoryEquipment(_tagPMSG_REQ_INVENTORY_EQUIPMENT_ITEM *lpMsg, int aIndex);
	void CGInventoryEquipmentGuardian(_tagPMSG_REQ_INVENTORY_EQUIPMENT_ITEM * lpMsg, _tagPMSG_ANS_INVENTORY_EQUIPMENT_ITEM & pMsg, LPOBJ lpObj);
	void CGInventoryEquipmentDarkSpirit(_tagPMSG_REQ_INVENTORY_EQUIPMENT_ITEM * lpMsg, _tagPMSG_ANS_INVENTORY_EQUIPMENT_ITEM & pMsg, LPOBJ lpObj);
	void CGInventoryEquipmentFlag(_tagPMSG_REQ_INVENTORY_EQUIPMENT_ITEM * lpMsg, _tagPMSG_ANS_INVENTORY_EQUIPMENT_ITEM & pMsg, LPOBJ lpObj);
	void CGReqUseTransformationRing(PMSG_REQ_USETRANSFORMATIONRING *lpMsg, int iIndex);
	void GCSendAttackSpeed(int iIndex);
	void GCChaosMachinePriceSend(int aIndex);
	void CGReqEnterDoppelGanger(PMSG_REQ_ENTER_DOPPELGANGER *lpMsg, int iIndex, int iSize);
	void CGReqInJewelPentagramItem(PMSG_REQ_IN_PENTAGRAM_JEWEL *lpMsg, int aIndex);
	void GCAnsInJewelPentagramItem(int aIndex, int iResult, BYTE btJewelPos, BYTE btJewelIndex, BYTE btItemType, WORD wItemIndex, BYTE btMainAttribute, BYTE btLevel, BYTE btRank1OptionNum, BYTE btRank1Level, BYTE btRank2OptionNum, BYTE btRank2Level, BYTE btRank3OptionNum, BYTE btRank3Level, BYTE btRank4OptionNum, BYTE btRank4Level, BYTE btRank5OptionNum, BYTE btRank5Level, BYTE btSetOption = 0);
	void CGReqOutJewelPentagramItem(PMSG_REQ_OUT_PENTAGRAM_JEWEL *lpMsg, int aIndex);
	void GCAnsOutJewelPentagramItem(int iIndex, int iResult, BYTE btJewelPos, BYTE btJewelDBIndex);
	void CGReqRefinePentagramJewel(PMSG_REQ_REFINE_PENTAGRAM_JEWEL *lpMsg, int aIndex);
	void GCAnsRefinePentagramJewel(int iIndex, BYTE btResult);
	void CGReqUpgradePentagramJewel(PMSG_REQ_UPGRADE_PENTAGRAM_JEWEL *lpMsg, int aIndex);
	void GCAnsUpgradePentagramJewel(int iIndex, BYTE btResult, BYTE btJewelPos);
	void GCAnsPentagramJewelInOut(int iIndex, BYTE btResult);
	void CGReqEarringUpgrade(PMSG_REQ_EARRING_UPGRADE *lpMsg, int aIndex);	// 61:73
	void CGReqPentagramWingAddOption(PMSG_REQ_PENTAGRAM_WING_ADD_OPTION *lpMsg, int aIndex);	// 61:00
	void CGReqMasteryPentagramMix(PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg, int aIndex);	// 61:08 / 57 / 54 / 02 / 01 / 27
	void CGReqPentagramSlotOpen(PMSG_REQ_PENTAGRAM_SLOT_OPEN *lpMsg, int aIndex);	// 61:71
	void CGReqEventPanelInfo(PMSG_REQ_EVENT_PANEL *lpMsg, int aIndex);	// 61:06
	void CGReqEventPanelMove(PMSG_REQ_EVENT_PANEL *lpMsg, int aIndex);	// 61:52
	void CGReqPentagramWingOptionLevelUp(PMSG_REQ_PENTAGRAM_WING_OPTION_LEVELUP *lpMsg, int aIndex);	// 61:50
	void CGReqArcaBattleGuildMasterJoin(_tagPMSG_REQ_ARCA_BATTLE_JOIN *lpMsg, int iIndex);
	void CGReqArcaBattleGuildMemberJoin(_tagPMSG_REQ_ARCA_BATTLE_JOIN *lpMsg, int iIndex);
	void CGReqArcaBattleEnter(_tagPMSG_REQ_ARCA_BATTLE_ENTER *lpMsg, int iIndex);
	void CGReqAcheronEnter(_tagPMSG_REQ_ACHERON_ENTER *lpMsg, int iIndex);
	void CGReqArcaBattleBootyExchange(int iIndex);
	void CGReqRegisteredMemberCnt(int iIndex);
	void GCSendRecvCheck(int aIndex);
	void CGReqAntihackBreach(int aIndex, PMSG_ANTIHACK_BREACH *lpMsg);
	void CGReqAntihackCheck(int aIndex, PMSG_ANTIHACK_CHECK *lpMsg);
	void GCMuunItemDurSend(int aIndex, BYTE pos, BYTE dur);
	void GCMuunEquipmentChange(int aIndex, int pos);
	void GCMuunInventoryItemDeleteSend(int aIndex, BYTE pos, BYTE flag);
	void GCMuunInventoryItemOneSend(int aIndex, int pos); 
	void CGMuunItemGetRequest(PMSG_MUUNITEM_GETREQUEST *lpMsg, int aIndex);
	void CGMuunItemSellRequestRecv(PMSG_MUUN_ITEM_SELLREQUEST *lpMsg, int aIndex);
	void CGReqGuildMatchingList(PMSG_REQ_GUILDMATCHINGLIST *lpMsg, int nUserIndex);
	void CGReqGuildMatchingListSearchWord(PMSG_REQ_GUILDMATCHINGLISTSEARCHWORD *lpMsg, int nUserIndex);
	void CGReqRegGuildMatchingList(PMSG_REQ_REGGUILDMATCHINGDATA *lpMsg, int nUserIndex);
	void CGReqCancelGuildMatchingList(PMSG_REQ_CANCEL_GUILDMATCHINGLIST *lpMsg, int nUserIndex);
	void CGReqJoinGuildMatching(PMSG_REQ_JOIN_GUILDMATCHING *lpMsg, int nUserIndex);
	void CGReqCancelJoinGuildMatching(int nUserIndex);
	void CGReqAllowJoinGuildMatching(PMSG_REQ_ALLOW_JOIN_GUILDMATCHING *lpMsg, int nUserIndex);
	void CGReqGetAllowListJoinGuildMatching(PMSG_REQ_ALLOWLIST_GUILDMATCHING *lpMsg, int nUserIndex);
	void CGReqGetWaitStateListGuildMatching(int nUserIndex);

	void CGReqRegWantedPartyMember(PMSG_REQ_REG_WANTED_PARTYMEMBER *lpMsg, int nUserIndex);
	void CGReqGetPartyMatchingList(PMSG_REQ_GET_PARTYMATCHINGLIST *lpMsg, int nUserIndex);
	void CGReqJoinMemberPartyMatching(PMSG_REQ_MEMBERJOIN_PARTYMATCHINGLIST *lpMsg, int nUserIndex);
	void CGReqMemberJoinStateList(PMSG_REQ_MEMBERJOIN_STATELIST_PARTYMATCHING *lpMsg, int nUserIndex);
	void CGReqMemberJoinStateListLeader(PMSG_REQ_WAITLIST_PARTYMATCHING *lpMsg, int nUserIndex);
	void CGReqAcceptJoinMemberPartyMatching(PMSG_REQ_ACCEPTMEMBER_PARTYMATCHING *lpMsg, int nUserIndex);
	void CGReqCancelPartyMatching(PMSG_REQ_CANCEL_JOIN_PARTYMATCHING *lpMsg, int nUserIndex);

	void GCDisplayBuffeffectPartyMember(int aIndex);
	void GCPartyMemberPosition(int nIndex);
	void CGReqSendMemberPosInfoStart(int nIndex);
	void GCReqSendNpcPosInfo(PMSG_REQ_NPC_POSITION *lpMsg, int nIndex);

	void CGReqCCF_DayTime(int iIndex);
	void CGReqCCF_EnterCheck(int iIndex);
	void CG_CCF_UI_OnOff(PMSG_CCF_UI_ONOFF *lpMsg, int nUserIndex);
	int	 CGReqEnterChaosCastleFinal(int iIndex);
	void CGRequestRepositionUserInCCF(PMSG_REQ_REPOSUSER_IN_CCF *lpMsg, int aIndex);
	void CGReq_CCF_Ranking(PMSG_REQ_CCF_RANKING *lpMsg, int aIndex);

	void CGReqEventInvenOpen(LPBYTE lpRecv, int aIndex);
	void CGEventItemGetRequest(PMSG_EVENTITEM_GETREQUEST *lpMsg, int aIndex);
	bool CGEventItemDropRequest(PMSG_EVENTITEM_THROW *lpMsg, int aIndex);
	void GCEventInventoryItemListSend(int aIndex);
	void GCEventItemDurSend(int aIndex, BYTE pos, BYTE dur);
	void GCEventInvenItemOneSend(int aIndex, int pos, BYTE btSubCode = 0x44);	// S22: C3:44 (dump 140612B90), C3:47 (140612CC0)
	void GCEventInventoryItemDeleteSend(int aIndex, BYTE pos, unsigned char flag);

	void GCResSendExpEventInfo(int aIndex);

	void CGReq_ITL_Relics(PMSG_REQ_ITL_RELATE_RELICS *lpMsg, int iIndex, int iSize);
	void CG_Req_Enter_ITR(PMSG_REQ_ENTER_ITR *lpMsg, int iIndex, int iSize);
	void CG_ReqAcceptEnterITR(PMSG_REQ_ACCEPTENTER_ITR *lpMsg, int iIndex, int iSize);
	BYTE EnterITRCheckUser(int iIndex, int &TroubleUserIndex);

	void CGReqUBFMyCharacterInfo(PMSG_REQ_UBF_INFO *lpMsg, int iIndex);
	void CGReqUBFJoin(PMSG_REQ_UBF_JOIN *lpMsg, int iIndex);
	void CGReqUBFCancel(PMSG_REQ_UBF_CANCEL *lpMsg, int iIndex);
	void CGReqUBFGetRealName(PMSG_REQ_UBF_REAL_NAME *lpMsg, int iIndex);
	void CGReqUBFGetReward(PMSG_REQ_GET_REWARD *lpMsg, int iIndex);

	void CGReqDSFSchedule(int iIndex);
	void CGReqDSFEnter(int iIndex);
	int EnterDSFCheckUser(int iIndex, int & TroubleUserIndex);
	void CGReqAcceptEnterDSF(PMSG_REQ_DSF_ACCEPTENTER *lpMsg, int iIndex);
	void CGReqDSFGoFinalParty(PMSG_REQ_DSF_GO_FINAL_PARTY_INFO *lpMsg, int iIndex);

	void CGReqDoUsePopupType(int aIndex);
	void GCSendEventBanner(int aIndex, int iBannerType);

	void GCSendRareItemPriceInfo(int aIndex, int iFixedPrice = 0);	// iFixedPrice: price of the jewels in a shop with a fixed price (Shop.cpp)
	void GCSendDisableReconnect(int aIndex);
	bool PacketCheckTime(int aIndex);
	void GCSendDisableReconnectSystem(int aIndex);

	void GCSetCharColors(int aIndex);

	void CGRecvHitHackValues(int aIndex, PMSG_SEND_HITHACK_INFO * lpMsg);
private:
	bool DataEncryptCheck(int aIndex, BYTE protoNum, BOOL Encrypt);
};

extern GameProtocol GSProtocol;
extern int g_iLoginHwidSignatureCheck;	// F3:03 +0x6B check: 0 = off (default), 1 = log mismatches, 2 = log and refuse the login


#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

