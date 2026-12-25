//////////////////////////////////////////////////////////////////////
// ProtocolCodes.h
// Season 22 Part 1-1 client -> GameServer opcodes
// Source: dump GameProtocol::ProtocolCore 1405CA8B0 (IGC.GameServer_R.exe S22)
// "was" = the 9.5 opcode that carried the same request
//////////////////////////////////////////////////////////////////////
#ifndef PROTOCOLCODES_H
#define PROTOCOLCODES_H

#if _MSC_VER > 1000
#pragma once
#endif

// ---------------------------------------------------------------
// Headcodes
// ---------------------------------------------------------------
enum C2S_HEADCODE
{
	C2S_EVENT_INVENTORY				= 0x02,	// was 0x4D (+ BaseBall / BombGame / JewelBingo / BlessingBox)
	C2S_FRIEND_ADD					= 0x0E,	// was 0xC1
	C2S_ATTACK						= 0x10,	// was 0x11
	C2S_USE_ITEM					= 0x18,	// was 0x26
	C2S_WAREHOUSE_MONEY				= 0x19,	// was 0x81
	C2S_DURATION_MAGIC				= 0x1B,	// was 0x1E
	C2S_WAREHOUSE_CLOSE				= 0x1C,	// was 0x82
	C2S_TELEPORT					= 0x1E,	// was 0x1C
	C2S_FRIEND_ROOM_INVITATION		= 0x22,	// was 0xCB
	C2S_CHAOSBOX_CLOSE				= 0x24,	// was 0x87
	C2S_CLOSE_WINDOW				= 0x26,	// was 0x31
	C2S_NPC_DB_LIST					= 0x30,	// was 0xB3
	C2S_IMPERIAL_GUARDIAN			= 0x31,	// new (dump 14060BBF0 / 14060BCD0 / 14060BC60)
	C2S_LOTTO_REGISTER				= 0x32,	// was 0x9D
	C2S_MAGIC_CANCEL				= 0x33,	// was 0x1B
	C2S_FRIEND_ADD_WAIT				= 0x34,	// was 0xC2
	C2S_TRADE_CANCEL				= 0x35,	// was 0x3D
	C2S_FRIEND_DEL					= 0x36,	// was 0xC3
	C2S_ITEM_REPAIR					= 0x37,	// was 0x34 - CGModifyRequestItem 1405E20A0 (c2s audit; the port had the pet command here)
	C2S_SIEGE_WEAPON				= 0x3A,	// was B7/01 weapon use, B7/04 damage (dump 140604D90 / 140604F50)
	C2S_FRIEND_LIST					= 0x3C,	// was 0xC0
	C2S_ACTION						= 0x3D,	// was 0x18
	C2S_CHAT_WHISPER				= 0x3F,	// was 0x02
	C2S_BEATTACK					= 0x40,	// was 0xDF
	C2S_EVENTCHIP_END				= 0x41,	// was 0x97
	C2S_FRIEND_ROOM_CREATE			= 0x42,	// was 0xCA
	C2S_CASTLESIEGE					= 0x43,	// was 0xB2
	C2S_SELL						= 0x4A,	// was 0x33
	C2S_QUEST_INFO					= 0x4B,	// was 0xA0
	C2S_GUILD_INFO_SAVE				= 0x4C,	// was 0x55
	C2S_MUUN						= 0x4E,	// same
	C2S_GREMORY_CASE				= 0x4F,	// same head, subcodes remapped
	C2S_RAGE_ATTACK					= 0x50,	// was 0x4A
	C2S_DEVILSQUARE_MOVE			= 0x51,	// was 0x90
	C2S_CRYWOLF						= 0x52,	// was 0xBD
	C2S_CHAT						= 0x53,	// was 0x00
	C2S_TRADE_OK					= 0x54,	// was 0x3C
	C2S_MOVE						= 0x55,	// was 0xD4
	C2S_QUEST_SET_STATE				= 0x57,	// was 0xA2
	C2S_MAGIC_ACTION				= 0x59,	// new (CGMagicAttackAction 1405F5170)
	C2S_GUILD_REQUEST				= 0x5A,	// was 0x50
	C2S_PENTAGRAM					= 0x61,	// was 0xEC (+ mastery pentagram / wing / earring / channel change)
	C2S_WAREHOUSE_PASSWORD			= 0x66,	// was 0x83
	C2S_CHAT_BLOCK					= 0x6E,	// new, chat block list (dump 140619A00 / 14061A110)
	C2S_RESTORE_ITEM				= 0x6F,	// same head (Cancel Item Sale -> Restore Item)
	C2S_ITEM_EXCHANGE				= 0x70,	// new (MiracleBoxShop / smelt / lucky ticket)
	C2S_CHAOS_MIX					= 0x71,	// was 0x86
	C2S_PET_ITEM_COMMAND			= 0x72,	// was 0xA7 - CGRequestPetItemCommand 1406009E0 (S22 has no packet checksum request, was 0x72)
	C2S_FRIEND_MEMO_DEL				= 0x73,	// was 0xC8
	C2S_BOSS_ZONE					= 0x76,	// new (NixiesLake / God of Darkness)
	C2S_LABYRINTH					= 0x77,	// new (Labyrinth of Dimensions)
	C2S_SOCKET_ITEM					= 0x78,	// new (socket / seed sphere inventory mixes)
	C2S_PLAY_TIME					= 0x79,	// new, PlayTime event (dump 14046F6A0 / 14046F770)
	C2S_PERSONAL_STORE				= 0x7C,	// was 0x3F (new personal store / off-trade)
	C2S_SKILLTREE_4TH				= 0x7E,	// new (4th skill tree, C3/C4 encrypted)
	C2S_ITEM_DECOMPOSITION				= 0x81,	// new (CItemDecomposition), dump 14061CCC0. The S22 repair head is 0x37 (was 0x34)
	C2S_PET_ITEM_INFO				= 0x82,	// was 0xA9
	C2S_ARTIFACT					= 0x83,	// new (Artifact / Ability Card / Boss Battle)
	C2S_GUILD_REQUEST_RESULT		= 0x87,	// was 0x51
	C2S_CHAOS_MULTIMIX_CHECK		= 0x88,	// same
	C2S_ENCHANT_MIX_89				= 0x89,	// new - sub 01 = E8:01 CEnchantItemMix::CGReqEnchantItemMixButtonClick 14049FDF0 (ProtocolCore 1405CBD9D)
	C2S_MAP_MOVE					= 0x8E,	// same
	C2S_INVENTORY_ITEM_MOVE			= 0x90,	// was 0x24
	C2S_TRADE_REQUEST				= 0x95,	// was 0x36
	C2S_PARTY_REQUEST_RESULT		= 0x96,	// was 0x41
	C2S_MISC_97						= 0x97,	// new (SeasonPass / DeathExpPotion / Mine was 0x4C / WingVoucher / PetTrainer)
	C2S_RENA_CHANGE_ZEN				= 0x98,	// same
	C2S_TRADE_MONEY					= 0x9A,	// was 0x3A
	C2S_PARTY_DEL_USER				= 0x9D,	// was 0x43
	C2S_RELATIONSHIP_JOIN_BREAKOFF	= 0x9F,	// was 0xE5
	C2S_SHOP_OPEN					= 0xA0,	// new (dump 140620C40)
	C2S_ITEM_DROP					= 0xA2,	// was 0x23
	C2S_BLOODCASTLE_ENTER			= 0xA7,	// was 0x9A
	C2S_FRIEND_MEMO_SEND			= 0xA9,	// was 0xC5
	C2S_DUEL						= 0xAA,	// same
	C2S_AUTO_STAT					= 0xAB,	// new, mobile auto stats (dump 14009A710)
	C2S_MUBOT_SAVE					= 0xAE,	// same
	C2S_CHAOSCASTLE					= 0xAF,	// same
	C2S_LIVE_CLIENT					= 0xB0,	// was 0x0E
	C2S_QUEST_ZONE					= 0xB1,	// new (4th/5th class quest, EvoMon renewal, Harmony renewal)
	C2S_GUILD_MASTER_ANSWER			= 0xB2,	// was 0x54
	C2S_CS_REG_GUILD_LIST			= 0xB4,	// same
	C2S_CS_ATTK_GUILD_LIST			= 0xB5,	// same
	C2S_CHARACTER					= 0xB7,	// was 0xF3
	C2S_CASTLE_OWNER				= 0xB9,	// same
	C2S_ELEMENTAL_BOX_MIX			= 0xBC,	// new (was JewelMix in 9.5)
	C2S_NPC_TALK					= 0xBD,	// was 0x30
	C2S_MUHELPER_PLUS				= 0xBE,	// new, MuHelperPlus settings (dump 140458D70)
	C2S_EVENT_BF					= 0xBF,	// same (+ MuHelperPlus / ITL)
	C2S_MAGIC_ATTACK				= 0xC1,	// was 0x19
	C2S_FRIEND_MEMO_READ			= 0xC2,	// was 0xC7
	C2S_POSITION_SET				= 0xC3,	// was 0x15
	C2S_TARGET_TELEPORT				= 0xC4,	// was 0xB0
	C2S_BUY							= 0xC5,	// was 0x32
	C2S_FRIEND_STATE				= 0xC8,	// was 0xC4 - FriendStateClientRecv 1403D9440 (c2s audit; S22 has no memo list request, was 0xC9)
	C2S_GUILD_DEL_USER				= 0xC9,	// was 0x53
	C2S_ITEM_GET					= 0xCA,	// was 0x22
	C2S_TRADE_RESPONSE				= 0xCB,	// was 0x37
	C2S_UBF							= 0xCD,	// same
	C2S_NPC_CHECK					= 0xD0,	// same (+ RuudStore)
	C2S_KANTURU						= 0xD1,	// same
	C2S_CASHSHOP					= 0xD2,	// same
	C2S_GUILD_LIST_ALL				= 0xD3,	// was 0x52
	C2S_D7							= 0xD7,	// new (dump 1403E91B0)
	C2S_DSF							= 0xDB,	// same
	C2S_DSN							= 0xDD,	// new (dump 140617D70 / 140618240)
	C2S_PARTY_REQUEST				= 0xDF,	// was 0x40
	C2S_GUILD_ASSIGN_STATUS			= 0xE1,	// same
	C2S_GUILD_WAR_RESULT			= 0xE2,	// was 0x61
	C2S_GUILD_VIEWPORT				= 0xE5,	// was 0x66
	C2S_RELATIONSHIP_ANS			= 0xE6,	// same
	C2S_MEMBER_POS					= 0xE7,	// same
	C2S_ITEM_MIX_E8					= 0xE8,	// new (EnchantItemMix / bundle / overlap split)
	C2S_UNION_LIST					= 0xE9,	// same
	C2S_UNION_KICKOUT				= 0xEB,	// same
	C2S_GUILD_MATCHING				= 0xED,	// same
	C2S_PARTY_MATCHING				= 0xEF,	// same
	C2S_ACCOUNT						= 0xF3,	// was 0xF1
	C2S_QUEST_EXP					= 0xF6,	// same head, subcodes reworked
	C2S_MAPSERVER_AUTH				= 0xF7,	// was B1/01
	C2S_GENS_ARCA					= 0xF8,	// same
	C2S_CUSTOM_FA					= 0xFA,	// same (+ new IGC custom subcodes)
	C2S_PLATFORM_HANDSHAKE			= 0xFB,	// new (dump 14027FCC0)

	// sent by the client main but without a feature in this server: ProtocolCore ignores them (its default disconnects)
	C2S_EVENT_MU_MOBILE				= 0x7F,	// client 7F:02, alarm icon of the window winEventMUMobile (main 1.21.28.0 0x009C44EE)
	C2S_GAMEGUARD_DATA				= 0xC7,	// client C2:CB, data of the GameGuard callback (0x007F5414, message 0x3FB)
	C2S_EVENTCHIP_MUTONUM_ACK		= 0xEC,	// client C5, automatic answer to the S2C 0x96 of EGRecvRegMutoNum (0x01043943)
	C2S_RESET_CHARACTER_POINT		= 0xF2,	// client F2:00, CResetCharacterPointMsgBox (0x00C7DC6E), opened by the talk result 0x19 (never sent here)
	C2S_CLIENT_DATA_SAVE			= 0xFD,	// client C2:FD:00, 255 bytes, only after a S2C FD loaded them (0x009F76BF)
};

// ---------------------------------------------------------------
// Subcodes
// ---------------------------------------------------------------
enum C2S_ACCOUNT_SUB // C2S_ACCOUNT (0xF3)
{
	C2S_ACCOUNT_CLIENT_CLOSE			= 0x01,	// was F1/02
	C2S_ACCOUNT_CLIENT_MSG				= 0x02,	// was F1/03
	C2S_ACCOUNT_LOGIN					= 0x03,	// was F1/01 (dump 1405D02C0)
};

enum C2S_CHARACTER_SUB // C2S_CHARACTER (0xB7)
{
	C2S_CHARACTER_SWITCH_SCROLL_STATE	= 0x01,	// new (dump 14061EE60)
	C2S_CHARACTER_DELETE				= 0x03,	// was F3/02
	C2S_CHARACTER_SKILL_KEY				= 0x06,	// was F3/30
	C2S_CHARACTER_VIEW_OPTION			= 0x12,	// new (dump 14060B220)
	C2S_CHARACTER_MAP_JOIN				= 0x15,	// was F3/03
	C2S_CHARACTER_LIST					= 0x16,	// was F3/00
	C2S_CHARACTER_NAME_CHANGE			= 0x21,	// new (dump 140622970)
	C2S_CHARACTER_NAME_CHECK			= 0x26,	// new (dump 140622880)
	C2S_CHARACTER_MASTER_SKILL			= 0x30,	// was F3/52
	C2S_CHARACTER_MOVE_DATA_LOADING_OK	= 0x31,	// was F3/12
	C2S_CHARACTER_POPUP_TYPE			= 0x32,	// was F3/26 (dump 140619400)
	C2S_CHARACTER_CREATE				= 0x52,	// was F3/01
	C2S_CHARACTER_LEVELUP_POINT			= 0x60,	// was F3/06
};

enum C2S_EVENTINV_SUB // C2S_EVENT_INVENTORY (0x02)
{
	C2S_EVENTINV_MURUMMY_CARD_MOVE			= 0x00,	// was 4D/12
	C2S_EVENTINV_BASEBALL_CLICK				= 0x01,	// new
	C2S_EVENTINV_JEWELBINGO_REWARD			= 0x0F,	// new
	C2S_EVENTINV_BOMBGAME_REWARD			= 0x10,	// new
	C2S_EVENTINV_JEWELBINGO_START			= 0x11,	// new
	C2S_EVENTINV_JEWELBINGO_INFO			= 0x12,	// new
	C2S_EVENTINV_ITEM_DROP					= 0x13,	// was 4D/01
	C2S_EVENTINV_BLESSINGBOX_SKILL			= 0x14,	// new
	C2S_EVENTINV_MURUMMY_CARD_REVEAL		= 0x15,	// was 4D/11
	C2S_EVENTINV_ITEM_GET					= 0x19,	// was 4D/00
	C2S_EVENTINV_MURUMMY_END				= 0x23,	// was 4D/15
	C2S_EVENTINV_BOMBGAME_MARK_CELL			= 0x24,	// new
	C2S_EVENTINV_OPEN						= 0x25,	// was 4D/0F
	C2S_EVENTINV_JEWELBINGO_SELECT			= 0x27,	// new
	C2S_EVENTINV_MURUMMY_CARD_REMOVE		= 0x28,	// was 4D/13
	C2S_EVENTINV_MURUMMY_CARD_MATCH_4SLOT	= 0x2A,	// new
	C2S_EVENTINV_BLESSINGBOX_2B				= 0x2B,	// new
	C2S_EVENTINV_BOMBGAME_OPEN				= 0x2C,	// new
	C2S_EVENTINV_BASEBALL_START				= 0x2D,	// new
	C2S_EVENTINV_2E							= 0x2E,	// new
	C2S_EVENTINV_MURUMMY_START				= 0x30,	// was 4D/10
	C2S_EVENTINV_BOMBGAME_START				= 0x31,	// new
	C2S_EVENTINV_BOMBGAME_OPEN_CELL			= 0x38,	// new
	C2S_EVENTINV_JEWELBINGO_PLACE			= 0x39,	// new
	C2S_EVENTINV_3A							= 0x3A,	// new
	C2S_EVENTINV_MURUMMY_CARD_MATCH			= 0x3B,	// was 4D/14
};

enum C2S_CASTLESIEGE_SUB // C2S_CASTLESIEGE (0x43)
{
	C2S_CS_NPC_BUY				= 0x01,	// was B2/05
	C2S_CS_GUILD_REG_INFO		= 0x03,	// was B2/03
	C2S_CS_TAX_MONEY_INFO		= 0x04,	// was B2/08
	C2S_CS_STATE				= 0x05,	// was B2/00
	C2S_CS_REG_CASTLESIEGE		= 0x06,	// was B2/01
	C2S_CS_REG_GUILD_MARK		= 0x07,	// was B2/04
	C2S_CS_TAX_RATE_CHANGE		= 0x08,	// was B2/09
	C2S_CS_GATE_OPERATE			= 0x09,	// was B2/12
	C2S_CS_NPC_REPAIR			= 0x10,	// was B2/06
	C2S_CS_NPC_UPGRADE			= 0x12,	// was B2/07
	C2S_CS_GIVEUP				= 0x1B,	// was B2/02
	C2S_CS_MONEY_DRAW_OUT		= 0x1C,	// was B2/10
	C2S_CS_HUNTZONE_ENTER_SET	= 0x1F,	// was B2/1F
};

enum C2S_GREMORYCASE_SUB // C2S_GREMORY_CASE (0x4F)
{
	C2S_GREMORYCASE_GET_ITEM	= 0x02,	// was 4F/02 (any other subcode opens the case, was 4F/05)
};

enum C2S_CRYWOLF_SUB // C2S_CRYWOLF (0x52), dump ProtocolCore 1405CB736: 00 / 03 / 09, the other subcodes are logged
{
	C2S_CRYWOLF_PLUS_CHAOSRATE	= 0x00,	// was BD/09, dump 140605C80
	C2S_CRYWOLF_INFO			= 0x03,	// was BD/00, dump 140605A50
	C2S_CRYWOLF_ALTAR_CONTRACT	= 0x09,	// was BD/03, dump 140605B10
};

enum C2S_MUUN_SUB // C2S_MUUN (0x4E)
{
	C2S_MUUN_23					= 0x23,	// new (dump 140558E80)
};

// ---------------------------------------------------------------
// GameServer -> client (S2C)
// ---------------------------------------------------------------
enum S2C_HEADCODE
{
	S2C_PLATFORM_HANDSHAKE				= 0xFB,	// new, C1 size 35 on accept (dump 1402E0490)
	S2C_PLATFORM_HANDSHAKE_RESULT		= 0xFA,	// new, C3 FA/01 size 20 (dump 1405D0210)
	S2C_CUSTOM_FA						= 0xFA,	// IGC custom group (same head as 9.5)
	S2C_ABILITY_CARD					= 0x71,	// new ability card inventory / level up / mix (dump CSkillTree5th)
	S2C_PERSONAL_STORE					= 0x7C,	// new personal store (dump CPersonalStore)
	S2C_SKILLTREE_4TH					= 0x7E,	// new 4th skill tree (dump C4thSkillTree, C3/C4)
	S2C_PERSONAL_STORE_VIEWPORT			= 0x4A,	// store titles in the viewport (dump 14046E320 / 14046DA20 / 14046D950)
	S2C_PLATFORM_HANDSHAKE_RESULT_SUB	= 0x01,
};

enum S2C_HEADCODE_REMAP // 9.5 headcode -> S22 headcode (GameServer -> client)
{
	S2C_ACTION                               = 0xC8,	// was 0x18 - GCActionSend / PMoveProc 1405F29B0
	S2C_BUY_RESULT                           = 0xCA,	// was 0x32 - CGBuyRequestRecv
	S2C_CHAOS_MIX_RESULT                     = 0x1C,	// was 0x86 - CGChaosBoxItemMixButtonClick
	S2C_DAMAGE                               = 0xA2,	// was 0x11 - GCDamageSend
	S2C_DEVILSQUARE_MOVE                     = 0x1E,	// was 0x90 - GCReqmoveDevilSquare
	S2C_DURATION_MAGIC                       = 0x52,	// was 0x1E - CannonTowerAct
	S2C_FRIEND_MEMO_LIST                     = 0x3E,	// was 0xC6 - FriendMemoList
	S2C_GUILD_DEL_USER                       = 0xBD,	// was 0x53 - CGGuildDelUser
	S2C_GUILD_LIST_ALL                       = 0x91,	// was 0x52 - CGGuildListAll
	S2C_GUILD_REQUEST                        = 0xEC,	// was 0x50 - CGGuildRequestRecv
	S2C_ITEM_DROP_RESULT                     = 0x9A,	// was 0x23 - CGItemDropRequest 1405D5600
	S2C_MAGIC_ATTACK                         = 0xE5,	// was 0x19 - GCMagicAttackNumberSend
	S2C_MOVE                                 = 0xF7,	// was 0xD4 - PMoveProc 1405F29B0
	S2C_NPC_TALK                             = 0xA7,	// was 0x30 - CGTalkRequestRecv
	S2C_POSITION_SET                         = 0x86,	// was 0x15 - RecvPositionSetProc 1405F3680
	S2C_TELEPORT                             = 0x4C,	// was 0x1C - GCTeleportSend 1405F6EB0 (C3, 11 bytes)
	S2C_ITEM_MOVE_RESULT                     = 0xD3,	// was 0x24 - GCItemMoveResultSend 1405D6EE0 (C3, 28 bytes, WORD pos)
	S2C_BLOODCASTLE_ENTER_RESULT             = 0x54,	// was 0x9A - CGRequestEnterBloodCastle 1405FF2E0 (4 bytes)
	S2C_MAGIC_CANCEL                         = 0xE2,	// was 0x1B - GCMagicCancelSend 1405F5C00 (7 bytes; misaligned as GCUseEffectItem). Note: the dump also sends E2 for the guild assign type result (1403D7C40, 5 bytes)
	S2C_GUILD_MASTER_QUESTION                = 0x32,	// was 0x54 - NpcGuildMasterTalk 14055EEC0 -> 1405ED770 (3 bytes)
	S2C_FRIEND_LIST                          = 0xC6,	// was 0xC0 - FriendListResult 1403D9120 (C2)
	S2C_FRIEND_ADD_RESULT                    = 0x3C,	// was 0xC1 - FriendAddResult 1403D9860 / WaitFriendAddResult 1403D9B00 (15 bytes)
	S2C_FRIEND_WAIT_LIST                     = 0x50,	// was 0xC2 - WaitFriendListResult 1403D92F0 (13 bytes)
	S2C_FRIEND_DEL_RESULT                    = 0x3D,	// was 0xC3 - FriendDelResult 1403D9D80 (14 bytes)
	S2C_FRIEND_STATE                         = 0xD7,	// was 0xC4 - FriendStateRecv 1403D9510 (14 bytes)
	S2C_FRIEND_MEMO_SEND_RESULT              = 0xC2,	// was 0xC5 - FriendMemoSendResult 1403DA650 (8 bytes)
	S2C_FRIEND_MEMO_READ                     = 0x53,	// was 0xC7 - FriendMemoRead 1403DAAB0 (C4)
	S2C_FRIEND_MEMO_DEL_RESULT               = 0x5A,	// was 0xC8 - FriendMemoDelResult 1403DAD40 (6 bytes)
	S2C_FRIEND_ROOM_CREATE_RESULT            = 0xB2,	// was 0xCA - FriendChatRoomCreateResult 1403DA010 (40 bytes)
	S2C_FRIEND_ROOM_INVITATION               = 0x19,	// was 0xCB - FriendRoomInvitationRecv 1403DAF90 (8 bytes)
	S2C_TRADE_REQUEST                        = 0x33,	// was 0x36 - CGTradeRequestSend 1405E3010 (C3, 13 bytes)
	S2C_TRADE_RESPONSE                       = 0xC7,	// was 0x37 - GCTradeResponseSend 1405E6990 (C1, 20 bytes)
	S2C_ITEM_GET_RESULT                      = 0xB7,	// was 0x22 - CGItemGetRequest 1405D2B30 / GCMoneySend 1405D2AC0 (C3, 26 bytes)
	S2C_NOTICE                               = 0x0D,	// unchanged - 14064D2B0 (size = 13 + len + 4)
	S2C_PARTY_LIST                           = 0x42,	// unchanged - CGPartyList 1405E9DE0 (42-byte entries)
	S2C_PARTY_DEL_USER                       = 0x43,	// unchanged - 1405EB770
	S2C_PARTY_REQUEST_RESULT                 = 0x3F,	// was 0x41 - CGPartyRequestRecv 1405E7F20 (4 bytes)
	S2C_QUEST_INFO                           = 0x51,	// was 0xA0 - CGRequestQuestInfo
	S2C_QUEST_SET_STATE                      = 0xF1,	// was 0xA2 - CGSetQuestState
	S2C_RAGE_ATTACK                          = 0x24,	// was 0x4A - GCMonkMagicAttack
	S2C_REFILL                               = 0xDF,	// was 0x26 - GCReFillSend
	S2C_RELATIONSHIP_JOIN_BREAKOFF           = 0xA9,	// was 0xE5 - CGRelationShipReqJoinBreakOff
	S2C_SELL_RESULT                          = 0xA0,	// was 0x33 - CGSellRequestRecv
	S2C_TRADE_MONEY                          = 0xC0,	// was 0x3A - CGTradeMoneyRecv
	S2C_TRADE_OK_BUTTON                      = 0x37,	// was 0x3C - GCTradeOkButtonSend
	S2C_TRADE_RESULT                         = 0x1B,	// was 0x3D - CGTradeResult
	S2C_USE_BUFF_EFFECT                      = 0x2D,	// unchanged - GCUseBuffEffect 140309FA0 (36 bytes, WORD buff index)
	S2C_WAREHOUSE_MONEY                      = 0x35,	// was 0x81 - GCWarehouseInventoryMoneySend
	S2C_GUILD_RESULT                         = 0x81,	// was 0x51 - GCResultSend 1405CE800 (C1 04, guild join / relationship / union results)
	S2C_WAREHOUSE_STATE                      = 0x9F,	// was 0x83 - GCWarehouseStateSend
	S2C_PET_ITEM_INFO                        = 0xC4,	// was 0xA9 - GameProtocol::CGRequestPetItemInfo 140600A70 / CPersonalStore 14046A8E0 (16 bytes)
	S2C_ACCOUNT                              = 0x90,	// was 0xF1
	S2C_CHARACTER                            = 0x41,	// was 0xF3
	S2C_CRYWOLF                              = 0x10,	// was 0xBD
	S2C_EVENT_INVENTORY                      = 0xC3,	// was 0x4D
	S2C_IMPERIAL_GUARDIAN                    = 0x3A,	// was 0xF7
	S2C_MAPSERVER                            = 0x26,	// was 0xB1
	S2C_MINE                                 = 0x34,	// was 0x4C
	S2C_PENTAGRAM                            = 0xC5,	// was 0xEC
	S2C_SIEGE_WEAPON                         = 0x18,	// was 0xB7
	S2C_CASTLESIEGE                          = 0x95,	// was 0xB2 (dump GCAnsCastleSiegeState 140602453 ...)
	S2C_CS_NPC_DB_LIST                       = 0xCB,	// was 0xB3 - CGReqNpcDbList 140604C55 / SendNpcStateList 140324D30 (C2)
};

enum S2C_ACCOUNT_SUB
{
	S2C_ACCOUNT_CLOSE_MSG                    = 0x01,	// was F1/02 - GCCloseMsgSend
	S2C_ACCOUNT_LOGIN_RESULT                 = 0xFE,	// was F1/01 - GCJoinResult 1405D0990
	S2C_ACCOUNT_EVENTMAP_ENTERCOUNT          = 0xFD,	// new - event map daily entry limits / counts 1403E9ED0
};

enum S2C_CHARACTER_SUB
{
	S2C_CHARACTER_INVENTORY_ITEM_ONE         = 0x00,	// was F3/14 - GCInventoryItemOneSend
	S2C_CHARACTER_CREATE_RESULT              = 0x02,	// was F3/01 - JGCharacterCreateRequest 1403B4290 (46 bytes)
	S2C_CHARACTER_RECALL_MON_LIFE            = 0x03,	// was F3/20 - GCRecallMonLife
	S2C_CHARACTER_LIST                       = 0x04,	// was F3/00 - JGPGetCharList 1403B32F0 (C2)
	S2C_CHARACTER_TIME_VIEW                  = 0x05,	// was F3/22 - GCTimeViewSend
	S2C_CHARACTER_GOAL                       = 0x06,	// was F3/23 - GCGoalSend
	S2C_CHARACTER_MASTER_SKILL               = 0x07,	// was F3/52 - CGReqGetMasterLevelSkill
	S2C_CHARACTER_MAP_JOIN                   = 0x08,	// was F3/03 - JGGetCharacterInfo 1403B44D0 (C3, 160 bytes)
	S2C_CHARACTER_EQUIPMENT                  = 0x11,	// was F3/13 - GCEquipmentSend
	S2C_CHARACTER_SKILL_KEY                  = 0x13,	// was F3/30 - GCSkillKeySend
	S2C_CHARACTER_PK_LEVEL                   = 0x15,	// was F3/08 - GCPkLevelSend
	S2C_CHARACTER_LEVEL_UP                   = 0x20,	// was F3/05 - GCLevelUpMsgSend
	S2C_CHARACTER_MASTER_LEVEL_UP            = 0x24,	// was F3/51 - GCMasterLevelUpMsgSend
	S2C_CHARACTER_POPUP_TYPE                 = 0x01,	// was F3/26 - CGReqDoUsePopupType 140619400 (8 bytes)
	S2C_CHARACTER_SWITCH_SCROLL_STATE        = 0x26,	// new - CGReqSwitchScrollState 14061EEC0 (5 bytes)
	S2C_CHARACTER_DELETE_RESULT              = 0x30,	// was F3/02 - CGPCharDel / JGCharDelRequest 1403B4410
	S2C_CHARACTER_MASTER_SKILL_TREE          = 0x32,	// was F3/53 - CGReqGetMasterLevelSkillTree
	S2C_CHARACTER_MAGIC_LIST                 = 0x40,	// was F3/11 - GCMagicListOneSend
	S2C_CHARACTER_LEVELUP_POINT              = 0x50,	// was F3/06 - CGLevelUpPointAdd
	S2C_CHARACTER_REGEN                      = 0x51,	// was F3/04 - gObjSetState 1406842B0 (C3, 48 bytes)
	S2C_CHARACTER_INVENTORY_LIST             = 0x52,	// was F3/10 - GCItemListSend 1403B5A90 (C4)
	S2C_CHARACTER_SERVER_CMD                 = 0x53,	// was F3/40 - GCServerCmd
};

enum S2C_CRYWOLF_SUB
{
	S2C_CRYWOLF_CURRENT_STATE                = 0x00,	// was BD/00 - NotifyCrywolfCurrentState
	S2C_CRYWOLF_STATUE_ALTAR_INFO            = 0x03,	// was BD/02 - NotifyCrywolfStatueAndAltarInfo
	S2C_CRYWOLF_HERO_LIST                    = 0x05,	// was BD/08 - NotifyCrywolfHeroList
	S2C_CRYWOLF_BOSS_MONSTER_INFO            = 0x06,	// was BD/05 - NotifyCrywolfBossMonsterInfo
	S2C_CRYWOLF_PERSONAL_RANK                = 0x07,	// was BD/07 - NotifyCrywolfPersonalRank
	S2C_CRYWOLF_STATE_LEFT_TIME              = 0x0C,	// was BD/04 - NotifyCrywolfStateLeftTime
	S2C_CRYWOLF_PLUS_CHAOS_RATE              = 0x02,	// was BD/09 - CGReqPlusChaosRate (dump 140605C80, 5 bytes)
	S2C_CRYWOLF_ELEMENT_ATTACK_AREA          = 0x08,	// was BD/0C - TMonsterAIElement::ApplyElementAttackArea (dump 140644E40, 10 bytes)
	S2C_CRYWOLF_ALTAR_CONTRACT               = 0x09,	// was BD/03 - CGReqAlatrContract (dump 140605B10, 8 bytes)
};

enum S2C_EVENT_BF_SUB
{
	S2C_EVENT_ITL_SCHEDULE                   = 0x5C,	// Send_ITL_Schedule (dump 1404C41B0)
	S2C_EVENT_ITL_SKILL_USE                  = 0x67,	// was BF/02 - SendSkillUse
};

enum S2C_EVENT_INVENTORY_SUB
{
	S2C_EVENTINV_ITEM_GET                    = 0x01,	// was 4D/00 - CGEventItemGetRequest 140610DB0 (C3)
	S2C_EVENTINV_OPEN                        = 0x04,	// was 4D/0F - CGReqEventInvenOpen
	S2C_EVENTINV_MURUMMY_CARD_MATCH          = 0x11,	// was 4D/14 - CGReqCardMatch
	S2C_EVENTINV_ITEM_DROP                   = 0x13,	// was 4D/01 - CGEventItemDropRequest
	S2C_EVENTINV_ITEM_DUR                    = 0x14,	// was 4D/03 - GCEventItemDurSend
	S2C_EVENTINV_MURUMMY_MSG                 = 0x26,	// was 4D/17 - GCSendMsg
	S2C_EVENTINV_MURUMMY_CARD_LIST           = 0x27,	// was 4D/16 - GCSendCardList
	S2C_EVENTINV_MURUMMY_CARD_MOVE           = 0x33,	// was 4D/12 - CGReqCardMove
	S2C_EVENTINV_MURUMMY_END                 = 0x32,	// was 4D/15 - DSProtocol ItemSerialCreateRecv 225 (MuRummy end reward)
	S2C_EVENTINV_ITEM_DELETE                 = 0x37,	// was 4D/04 - GCEventInventoryItemDeleteSend
	S2C_EVENTINV_MURUMMY_CARD_REVEAL         = 0x38,	// was 4D/11 - CGReqCardReveal
	S2C_EVENTINV_MURUMMY_START               = 0x42,	// was 4D/10 - CGReqMuRummyStart
	S2C_EVENTINV_ITEM_LIST                   = 0x45,	// was 4D/02 - GCEventInventoryItemListSend 1406129C0 (C4)
	S2C_EVENTINV_MURUMMY_CARD_REMOVE         = 0x48,	// was 4D/13 - CGReqCardReMove
};

enum S2C_IMPERIAL_GUARDIAN_SUB
{
	S2C_IMPERIAL_GUARDIAN_INFO               = 0x00,	// new - week element / event levels (dump 1404D9AE0)
	S2C_IMPERIAL_GUARDIAN_ZONE_CLEAR         = 0x02,	// was F7/06 - clear / fail with the reward item
	S2C_IMPERIAL_GUARDIAN_REMAIN_TICK        = 0x04,	// was F7/04 - NotifyRemainTickCount
	S2C_IMPERIAL_GUARDIAN_ENTER_RESULT       = 0x06,	// was F7/02
	S2C_IMPERIAL_GUARDIAN_TALK_RESULT        = 0x08,	// new - NPC talk failure (1 no invitation, 3 too soon, 4 PK)
};

enum S2C_MAPSERVER_SUB
{
	S2C_MAPSERVER_MOVE                       = 0x00,	// was B1/00 - JGAnsMapSvrMove
	S2C_MAPSERVER_AUTH                       = 0x01,	// was B1/01 - GCAnsMapSvrAuth
};

enum S2C_MINE_SUB
{
	S2C_MINE_TWINKLE                         = 0x02,	// was 4C/00 - MineTwinkle
	S2C_MINE_TWINKLE_REWARD                  = 0x08,	// was 4C/01 - RewardMineTwinkle
	S2C_MINE_MOVE_MAP_CHECK                  = 0x0A,	// was 4C/02 - CheckMoveMapWhileMining
};

enum S2C_PENTAGRAM_SUB
{
	S2C_PENTAGRAM_JEWEL_IN                   = 0x06,	// was EC/00 - GCAnsInJewelPentagramItem
	S2C_PENTAGRAM_JEWEL_OUT                  = 0x11,	// was EC/01 - GCAnsOutJewelPentagramItem
	S2C_PENTAGRAM_JEWEL_INOUT                = 0x56,	// was EC/04 - GCAnsPentagramJewelInOut
	S2C_PENTAGRAM_ATTACK_SPEED               = 0x30,	// was EC/30 - GCSendAttackSpeed 14060B320 (12 bytes)
	S2C_PENTAGRAM_OBJECT_LIFE                = 0x01,	// was EC/10 - GCObjectLifeInfo 140606C70 (14 bytes)
	S2C_PENTAGRAM_STAT_INFO                  = 0x05,	// new - character stat window 14061AF80 (247 bytes)
	S2C_PENTAGRAM_ELEMENTAL_STAT_INFO        = 0x58,	// new - character elemental stat window 14061B4D0 (140 bytes)
	S2C_PENTAGRAM_COMBAT_POWER               = 0x10,	// new - combat power 14060B3E0 (20 bytes)
};

enum S2C_SIEGE_WEAPON_SUB
{
	S2C_SIEGE_WEAPON_NOTIFY_USE              = 0x00,	// was B7/02 - gObjNotifyUseWeaponV1
	S2C_SIEGE_WEAPON_USE                     = 0x02,	// was B7/01 - CGReqWeaponUse
	S2C_SIEGE_WEAPON_INTERFACE               = 0x01,	// was B7/00 - NpcSiegeMachine_Attack / _Defense (dump 14055FBC0 / 14055FC90, 8 bytes)
};

enum S2C_CASTLESIEGE_SUB // S2C_CASTLESIEGE (0x95), C1 (was 0xB2, subcodes remapped; dump inline headers)
{
	S2C_CS_STATE                       = 0x17,	// was B2/00 - dump 140602453
	S2C_CS_REG_CASTLESIEGE             = 0x1F,	// was B2/01 - dump 140602691
	S2C_CS_GIVEUP                      = 0x18,	// was B2/02 - dump 140602818
	S2C_CS_GUILD_REG_INFO              = 0x01,	// was B2/03 - dump 1406029E0
	S2C_CS_REG_GUILD_MARK              = 0x06,	// was B2/04 - dump 140602C9F
	S2C_CS_NPC_BUY                     = 0x1D,	// was B2/05 - dump 140602EE4
	S2C_CS_NPC_REPAIR                  = 0x20,	// was B2/06 - dump 140603370
	S2C_CS_NPC_UPGRADE                 = 0x03,	// was B2/07 - dump 140603B80
	S2C_CS_TAX_MONEY_INFO              = 0x05,	// was B2/08 - dump 140603D67
	S2C_CS_TAX_RATE_CHANGE             = 0x10,	// was B2/09 - dump 140603FF7
	S2C_CS_MONEY_DRAW_OUT              = 0x19,	// was B2/10 - dump 14060430F
	S2C_CS_GATE_STATE                  = 0x15,	// was B2/11 - dump 140604370
	S2C_CS_GATE_OPERATE                = 0x08,	// was B2/12 - dump 1406046AE
	S2C_CS_GATE_CUR_STATE              = 0x07,	// was B2/13 - dump 1406046F0
	S2C_CS_ACCESS_SWITCH_STATE         = 0x1C,	// was B2/14 - dump 140604759
	S2C_CS_ACCESS_CROWN_STATE          = 0x1B,	// was B2/15 - dump 1406047B3
	S2C_CS_CROWN_STATE                 = 0x13,	// was B2/16 - dump 140329AD9
	S2C_CS_NOTIFY_START                = 0x09,	// was B2/17 - dump 140329000
	S2C_CS_NOTIFY_PROGRESS             = 0x11,	// was B2/18 - dump 1403290A4
	S2C_CS_JOIN_SIDE                   = 0x1E,	// was B2/19 - dump 1403274EB
	S2C_CS_MAPSVR_TAX_INFO             = 0x1A,	// was B2/1A - dump 1406049C6
	S2C_CS_LEFT_TIME_ALARM             = 0x04,	// was B2/1E - dump 140604A03
	S2C_CS_HUNTZONE_ENTER_SET          = 0x12,	// was B2/1F - dump 140604B46
	S2C_CS_CROWN_SWITCH_INFO           = 0x16,	// was B2/20 - dump 140329C4C
};

enum S2C_CUSTOM_FA_SUB // S2C_CUSTOM_FA (0xFA)
{
	S2C_CUSTOM_FA_CHARLIST_ENABLE_CREATION	= 0xDE,	// was DE/00 - JGPGetCharList 1403B32F0
	S2C_CUSTOM_FA_EXTENDED_OPTION			= 0xC2,	// new, C2 - ExtendedOptionSystem GCSendExtendedOptions 1400A6BD0 / 1400A6EE0
};

#endif
