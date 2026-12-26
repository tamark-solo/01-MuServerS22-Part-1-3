// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
#ifndef SPROTOCOL_H
#define SPROTOCOL_H
#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
#include "protocol.h"
#include "EDSProtocol.h"

// EventControl
//-----------------------------
#define DRAGON_EVENT		0
#define XMAS_EVENT			1
#define FIRECRACKER_EVENT	2
#define HEARTOFLOVE_EVENT	3
#define MEDAL_EVENT			4

// OptionControl
//-----------------------------
#define OPTION_RELOAD		0
#define MONSTER_RELOAD		1
#define SHOP_RELOAD			2
#define ALLOPTION_RELOAD	3
#define EVENTINFO_RELOAD	4
#define ETCINFO_RELOAD		5
#define OPTION_CONTROL		6





/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet User Close by Id
 *	Direction : GameServer -> JoinServer
 *  Code : 0xC1
 *	HeadCode : 0x05
 */
struct SDHP_USERCLOSE_ID
{
	PBMSG_HEAD h;
	char szId[10];
	char szName[10];
	unsigned short Level;
	unsigned char DbClass;

};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Id Pass Result
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x01
 */
struct SDHP_IDPASSRESULT
{
	PBMSG_HEAD h;
	unsigned char result;	// 3
	short Number;	// 4
	char Id[10];	//	6
	int UserNumber;
	int DBNumber;
	char JoominNumber[20];
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Join Fail
 *	Direction : GameServer -> JoinServer
 *  Code : 0xC1
 *	HeadCode : 0x02
 */
struct SDHP_JOINFAIL
{
	PBMSG_HEAD h;
	short Number;
	char Id[11];
	int UserNumber;
	int DBNumber;

};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Join Fail
 *	Direction : GameServer -> JoinServer
 *  Code : 0xC1
 *	HeadCode : 0x04
 */


/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Bill Search Result
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x06
 */
struct SDHP_BILLSEARCH_RESULT	// JG 0x06, 40 bytes (natural alignment; dump 14063E250)
{
	PBMSG_HEAD h;
	char Id[10];	// 3
	short Number;	// 14
	unsigned char cCertifyType;	// 16
	unsigned char PayCode;	// 17
	char EndsDays[12];	// 18
	int EndTime;	// 32
	WORD cVipType;	// 36: WORD in S22 (dump 14063E2A3, JoinServer DS dump)
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Bill Kill User
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x07, 0x09
 */
struct SDHP_BILLKILLUSER	// JG 0x07 / 0x09, 20 bytes (natural alignment; dump 14063E3C0 / 14063E5D0)
{
	struct PBMSG_HEAD h;
	char Id[10];	// 3
	short Number;	// 14
	int iReason;	// 16: 0 disconnect, 1 VIP expired, 2 VIP level too low (read by 0x07 only)
};





/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Other Join Message
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x08
 */
struct SDHP_OTHERJOINMSG
{
	struct PBMSG_HEAD h;
	char AccountID[10];
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Other Join Message
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x20
 */
struct SDHP_EXITMSG
{
	PBMSG_HEAD h;
	unsigned char ExitCode[3];
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Other Join Message
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x30
 */
struct SDHP_EVENTSTART
{
	PBMSG_HEAD h;
	unsigned char Event;
};

// JoinServer -> GameServer C1 0x80, 32 bytes: the answer of GJReqSetOffTrade (IGC.DataServer 14006C7A0, dump GS 14063F9C0)
#pragma pack(1)
struct PMSG_ANS_SET_OFFTRADE
{
	PBMSG_HEAD h;			// +0x00
	char szAccountID[11];	// +0x03
	char szName[11];		// +0x0E
	BYTE m_bState;			// +0x19
	BYTE btPad1A[2];
	int iResult;			// +0x1C: 1 accepted, 0 off player IP / HWID limit of the JoinServer
};
#pragma pack()

// JoinServer -> GameServer C1 0x90, 8 bytes: the average login wait time (IGC.DataServer 14006CEF0, dump GS 1400B4530)
struct PMSG_ANS_CONN_WAIT_TIME
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad3;
	float fAverageMinutes;	// +0x04
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Join Fail
 *	Direction : GameServer -> JoinServer
 *  Code : 0xC1
 *	HeadCode : 0x30
 */




/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Other Join Message
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x61
 */
struct SDHP_LOVEHEARTEVENT_RESULT
{
	PBMSG_HEAD h;
	unsigned char Result;
	char Name[10];
	int Number;
};




/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Join Fail
 *	Direction : GameServer -> JoinServer
 *  Code : 0xC1
 *	HeadCode : 0x31
 */



/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Other Join Message
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x62
 */
struct SDHP_NOTICE	// JG 0x40, 66 bytes (dump 14063E8F0 copies 62 characters; JoinServer DS dump 14006C3C0)
{
	PBMSG_HEAD h;	// 0
	char Notice[63];	// 3
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Other Join Message
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x63
 */
struct SDHP_USER_NOTICE	// JG 0x41 (dump 14063E990: account +3, 62 characters of notice from +0x0D)
{
	PBMSG_HEAD h;	// 0
	char szId[10];	// 3
	char Notice[63];	// 0x0D
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Join Fail
 *	Direction : GameServer -> JoinServer
 *  Code : 0xC1
 *	HeadCode : 0x7A
 */
#pragma pack (1)
struct MAPSVR_SESSION_DATA	// 36 bytes sent along the server moves (dump 1402CD450): the HuntPoint battle, PlayerData+75220..75255
{							// copied as is while the character is in it, zero otherwise (HUNTPOINT_USER from bInBattle)
	BYTE btInBattle;	// 0 (+75220)
	BYTE btPad1[3];
	int iBattleTime;	// 4 (+75224)
	int iSavedHuntPoint;	// 8 (+75228)
	int iSavedInactive;	// 12 (+75232)
	int iConqueredInactive;	// 16 (+75236)
	int iBattleKills;	// 20 (+75240)
	int iSavedPkLevel;	// 24 (+75244)
	int iSavedPkCount;	// 28 (+75248)
	BYTE btSavedMap;	// 32 (+75252)
	BYTE btSavedX;	// 33 (+75253)
	BYTE btSavedY;	// 34 (+75254)
	BYTE btPad35;
};

struct PMSG_REQ_MAPSVRMOVE	// GJ 0x7A, 120 bytes (dump GJReqMapSvrMove 14063EB70)
{
	PBMSG_HEAD h;
	BYTE btPad3;
	int iIndex;	// 4
	char szAccountID[11];	// 8
	char szCharName[11];	// 19
	char szPassword[20];	// 30
	BYTE btSecurityLock;	// 50
	BYTE btPad51;
	DWORD dwSecurityCode;	// 52
	BYTE btItemLockCheck;	// 56
	BYTE btPad57[3];
	DWORD dwItemLockCode;	// 60
	WORD wMapSvrMoveData;	// 64 (obj+3282)
	WORD wCurMapSvrCode;	// 66
	WORD wDstMapSvrCode;	// 68
	WORD wMapNumber;	// 70
	BYTE btX;	// 72
	BYTE btY;	// 73
	BYTE btMoveType;	// 74 - 1 channel change
	BYTE btPad75;
	WORD wChannelMoveArea;	// 76
	BYTE btChannelMoveX;	// 78
	BYTE btChannelMoveY;	// 79
	int iChannelMoveData;	// 80
	MAPSVR_SESSION_DATA SessionData;	// 84
};

/* * * * * * * * * * * * * * * * * * * * *
 *	Packet Map Server Move Answer
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x7A
 */
struct PMSG_ANS_MAPSVRMOVE	// JG 0x7A, 96 bytes (DS dump 14006B790)
{
	PBMSG_HEAD h;
	BYTE btPad3;
	int iIndex;	// 4
	char szAccountID[11];	// 8
	char szCharName[11];	// 19
	WORD wMapSvrMoveData;	// 30
	WORD wCurMapSvrCode;	// 32
	WORD wDstMapSvrCode;	// 34
	WORD wMapNumber;	// 36
	BYTE btX;	// 38
	BYTE btY;	// 39
	BYTE btMoveType;	// 40
	BYTE btPad41[3];
	int iResult;	// 44
	int iJoinAuthCode1;	// 48
	int iJoinAuthCode2;	// 52
	int iJoinAuthCode3;	// 56
	int iJoinAuthCode4;	// 60
	BYTE btSessionData[32];	// 64 - first 32 bytes of the 0x7A session block echoed by the JoinServer (DS dump 14006B790), unused (dump 14063EEA0)
};




/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Map Server Auth Answer
 *	Direction : JoinServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x7A ?????????????????????????????? #error
 */
struct PMSG_ANS_MAPSVRAUTH	// JG 0x7B, 168 bytes (DS dump 14006BD10, GS dump JGAnsMapSvrAuth 14063F330)
{
	PBMSG_HEAD h;
	BYTE btPad3;
	int iIndex;	// 4
	char szAccountID[11];	// 8
	char szCharName[11];	// 19
	char szPassword[20];	// 30
	char szHWID[40];	// 50
	BYTE btSecurityLock;	// 90
	BYTE btPad91;
	DWORD dwSecurityCode;	// 92
	BYTE btItemLockCheck;	// 96
	BYTE btPad97[3];
	DWORD dwItemLockCode;	// 100
	WORD wPrevMapSvrCode;	// 104
	WORD wMapSvrMoveData;	// 106
	WORD wMapNumber;	// 108
	BYTE btX;	// 110
	BYTE btY;	// 111
	int iResult;	// 112
	int iUserNumber;	// 116
	int iDBNumber;	// 120
	BYTE btBlockCode;	// 124
	BYTE btPad125;
	WORD wChannelMoveArea;	// 126
	BYTE btChannelMoveX;	// 128
	BYTE btChannelMoveY;	// 129
	BYTE btPad130[2];
	int iChannelMoveData;	// 132
	BYTE btSessionData[32];	// 136 - first 32 bytes of the 0x7B request session block echoed by the JoinServer (DS dump 14006BD10), unused (dump 14063F330)
};

struct SDHP_JOINSERVER_LOGIN	// GJ 0x00, 232 bytes (dump 14063DC40, JoinServer DS dump 140069210)
{
	PBMSG_HEAD h;
	BYTE Type;	// 3
	WORD Port;	// 4
	char ServerName[50];	// 6
	WORD ServerCode;	// 56
	WORD ServerVIP;	// 58
	BYTE btUnk60;
	BYTE btPad61;
	// dump 14063DCD3..14063DD02 (config reader 140374E1A..140374ED9):
	WORD IPLimitGeneral;	// 62 IPConnectionLimit_General_Local
	WORD IPLimitOffPlayer;	// 64 IPConnectionLimit_OffPlayer_Local
	WORD HWIDLimitGeneral;	// 66 HWIDConnectionLimit_General_Local
	WORD HWIDLimitOffPlayer;	// 68 HWIDConnectionLimit_OffPlayer_Local
	BYTE btPad70[2];
	int ServerType;	// 72
	int PlayMode;	// 76
	BYTE btUnk80[152];
};

struct PMSG_REQ_CHANNEL_LIST	// GJ EC:00, 20 bytes (dump 14032F050)
{
	PBMSG_HEAD2 h;
	char szAccountID[11];	// 4
	BYTE btPad15;
	int iIndex;	// 16
};

struct PMSG_CHANNEL_LIST_ENTRY	// 10 bytes (DS dump 1400676A0 builds it; GS dump 14032F2BE copies +0/+2/+4/+6 as is into C5:25)
{
	WORD wServerCode;	// 0, 0xFFFF = none
	WORD wMaxUserCount;	// 2 (DS dump 14006775C: server max users)
	WORD wUserCount;	// 4 (DS dump 140067754: server current users)
	BYTE btType;	// 6
	BYTE btPad7;
	WORD wVipType;	// 8: VIP type needed to enter, 0xFFFF any
};

struct PMSG_ANS_CHANNEL_LIST	// JG EC:00, 216 bytes (DS dump 14006CBD0)
{
	PWMSG_HEAD2 h;
	BYTE btPad5[3];
	int iIndex;	// 8
	BYTE btCount;	// 12
	BYTE btPad13;
	PMSG_CHANNEL_LIST_ENTRY Channel[20];	// 14
	BYTE btPad214[2];
};

struct PMSG_REQ_CHANNEL_CHANGE	// GJ EC:01, 28 bytes (dump 14032F380)
{
	PBMSG_HEAD2 h;
	char szAccountID[11];	// 4
	BYTE btPad15;
	int iIndex;	// 16
	WORD wServerCode;	// 20
	WORD wChannelMoveArea;	// 22
	BYTE btChannelMoveX;	// 24
	BYTE btChannelMoveY;	// 25
	BYTE btPad26[2];
};

struct PMSG_ANS_CHANNEL_CHANGE	// JG EC:01, 32 bytes (DS dump 14006CCB0)
{
	PBMSG_HEAD2 h;
	BYTE btPad4[12];
	int iIndex;	// 16
	BYTE btResult;	// 20 - 1 ok, 0 not found / other group, 2 VIP server, 3 full
	BYTE btPad21;
	WORD wServerCode;	// 22
	BYTE btServerType;	// 24
	BYTE btPad25;
	WORD wChannelMoveArea;	// 26
	BYTE btChannelMoveX;	// 28
	BYTE btChannelMoveY;	// 29
	BYTE btPad30[2];
};

struct PMSG_REQ_ACCOUNT_BAN_UPDATE	// GJ 0xFD, 20 bytes (dump 14063DE50, JoinServer DS dump 14006CE80): EXEC IGC_AccountBanUpdate + disconnect
{
	PBMSG_HEAD h;	// 0
	char szAccountID[MAX_ACCOUNT_LEN];	// 3
	BYTE btBanType;	// 13: 1 ban, 0 unban
	BYTE btBanReason;	// 14
	BYTE btPad15;
	int iBanSeconds;	// 16: added to the current time by the DS
};
#pragma pack ()
static_assert(sizeof(PMSG_REQ_ACCOUNT_BAN_UPDATE) == 20, "PMSG_REQ_ACCOUNT_BAN_UPDATE must be 20 bytes");
static_assert(sizeof(MAPSVR_SESSION_DATA) == 36, "MAPSVR_SESSION_DATA must be 36 bytes");
static_assert(sizeof(PMSG_REQ_MAPSVRMOVE) == 120, "PMSG_REQ_MAPSVRMOVE must be 120 bytes");
static_assert(sizeof(PMSG_ANS_MAPSVRMOVE) == 96, "PMSG_ANS_MAPSVRMOVE must be 96 bytes");
static_assert(sizeof(PMSG_ANS_MAPSVRAUTH) == 168, "PMSG_ANS_MAPSVRAUTH must be 168 bytes");

struct PMSG_SET_OFFTRADE
{
	PBMSG_HEAD h;
	char szAccountID[11];
	char szName[11];
	BYTE m_bState;	// +0x19: 1 personal store off-trade, 2 offline levelling (dump 14063F920 callers)
};





/* * * * * * * * * * * * * * * * * * * * * 
 *	Packet Join Fail
 *	Direction : GameServer -> 
 *  Code : 0xC1
 *	HeadCode : 0x60
 */
/*struct PMSG_JG_MEMO_SEND
{
	PWMSG_HEAD h;
	char Name[10];
	char TargetName[10];
	char Subject[32];
	short MemoSize;
	char Memo[1000];
};*/



void SProtocolCore(BYTE protoNum, LPBYTE aRecv, int aLen);
void GJServerLogin();
void JGServerLoginResult( SDHP_RESULT * lpMsg);
void GJPUserClose(char* szAccountID);
void GJPUserClose(LPOBJ lpObj);
void JGPAccountRequest(SDHP_IDPASSRESULT * lpMsg);
void GJPAccountFail(short number, char* Id, int DBNumber, int UserNumber);
void GJPLoginKeep(int aIndex, const void * lpMsg, int iSize);	// local: SDHP_IDPASS kept until its answer, see JGPAccountRequest
void GJPBillCeckRecv(SDHP_BILLSEARCH_RESULT * lpMsg);
void GJPUserKillRecv(SDHP_BILLKILLUSER * lpMsg);
void JGOtherJoin(SDHP_OTHERJOINMSG * lpMsg);
void GJPUserDisconnectRecv( SDHP_BILLKILLUSER * lpMsg);
void GJPUserDisconnectRecv( SDHP_BILLKILLUSER * lpMsg);
void JGPExitCodeRecv( SDHP_EXITMSG * lpMsg );
void JGPEventStart( SDHP_EVENTSTART * lpMsg );
void LoveHeartEventRecv( SDHP_LOVEHEARTEVENT_RESULT * lpMsg );
void AllNoticeRecv( SDHP_NOTICE * lpMsg);
void UserNoticeRecv( SDHP_USER_NOTICE * lpMsg);
void GJReqMapSvrMove(int iIndex, WORD wDesMapSvrCode, WORD wMapNumber, BYTE btX, BYTE btY, BYTE btMoveType = 0, WORD wChannelMoveArea = 0xFFFF, BYTE btChannelMoveX = 0xFF, BYTE btChannelMoveY = 0xFF, int iChannelMoveData = -1);
void GJReqChannelList(int aIndex);
void JGAnsChannelList(PMSG_ANS_CHANNEL_LIST * lpMsg);
void GJReqChannelChange(int aIndex, WORD wServerCode, WORD wChannelMoveArea, BYTE btChannelMoveX, BYTE btChannelMoveY);
void JGAnsChannelChange(PMSG_ANS_CHANNEL_CHANGE * lpMsg);
void JGAnsMapSvrMove(PMSG_ANS_MAPSVRMOVE * lpMsg);
void GJReqMapSvrAuth(int iIndex, LPSTR lpszAccountID, LPSTR lpszCharName, int iJA1, int iJA2, int iJA3, int iJA4);
void JGAnsMapSvrAuth(PMSG_ANS_MAPSVRAUTH * lpMsg);
void JGAnsMapSvrAuthJoin(int iIndex, PMSG_ANS_MAPSVRAUTH * lpMsg, bool bQueued);
void GJNotifyMaxUserCount();
void JGPSendMail(PMSG_JG_MEMO_SEND * lpMsg);
void GJUpdateMatchDBUserCharacters(LPOBJ lpObj);
void GJReqSetOffTrade(LPOBJ lpObj, BYTE btState);
void JGAnsSetOffPlayer(PMSG_ANS_SET_OFFTRADE * lpMsg);
void GJVipBuy(char AccountID[11], BYTE Type, int Days);
void GJReqAccountBanUpdate(char * szAccountID, BYTE btBanType, BYTE btBanReason, int iBanSeconds);
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

