//////////////////////////////////////////////////////////////////////
// EventMapPoint.h
// S22 event map integration (dump EventMapPointIntegration 1403E8530..1403EB300): daily entry limits of the
// event maps (EventMapPoint.xml EntryDailyLimit, ExDataServer FD/FB-FC, IGC_EventMapEnterCount_Get/Set) and the
// integration (contribution) points of the master level players in the event (PlayerData+71740, RewardCondition /
// RewardItemCount / PointsReward): at the end of the event the points buy mastery boxes in the Gremory Case
#ifndef EVENTMAPPOINT_H
#define EVENTMAPPOINT_H

#include "prodef.h"
#include <vector>
#include <map>
#include <mutex>
#include <string>

// order of the ExDataServer / client packets
enum EVENTMAP_TYPE
{
	EVENTMAP_BLOODCASTLE = 0,
	EVENTMAP_CHAOSCASTLE = 1,
	EVENTMAP_DEVILSQUARE = 2,
	EVENTMAP_DOPPELGANGER = 3,
	EVENTMAP_IMPERIALGUARDIAN = 4,
	EVENTMAP_ILLUSIONTEMPLE = 5,
	EVENTMAP_BOSSBATTLE = 6,
	EVENTMAP_LABYRINTH = 7,
	MAX_EVENTMAP_TYPE = 8
};

enum EVENTMAP_ENTER_CHECK
{
	EVENTMAP_ENTER_OK = 0,
	EVENTMAP_ENTER_NOT_LOADED = 1,	// count requested from the ExDataServer, retry
	EVENTMAP_ENTER_LIMIT = 2
};

enum EVENTMAP_POINT_EVENT	// event of the integration points (dump 1403E9710 byEventType, 1403E90F0 RewardItemCount column)
{
	EVENTMAP_POINT_CHAOSCASTLE = 1,
	EVENTMAP_POINT_BLOODCASTLE = 2,
	EVENTMAP_POINT_DEVILSQUARE = 3,
	EVENTMAP_POINT_ILLUSIONTEMPLE = 6,
	EVENTMAP_POINT_DOPPELGANGER = 7,
};

enum EVENTMAP_POINT_KIND	// EventMapPoint.xml PointsReward attributes, dump CEventMapPoint +56..+128
{
	EVENTMAP_PNT_CC_MONSTERKILL = 0,	// +56
	EVENTMAP_PNT_CC_PLAYERKILL,
	EVENTMAP_PNT_CC_WINNING,
	EVENTMAP_PNT_BC_COMMONMONSTERKILL,	// +68
	EVENTMAP_PNT_BC_BOSSMONSTERKILL,
	EVENTMAP_PNT_BC_GATEDESTROY,
	EVENTMAP_PNT_BC_STONEDESTROY,
	EVENTMAP_PNT_DS_MONSTERKILL,	// +84
	EVENTMAP_PNT_DS_RANKINGPLACE1,
	EVENTMAP_PNT_DS_RANKINGPLACE2,
	EVENTMAP_PNT_DS_RANKINGPLACE3,
	EVENTMAP_PNT_IT_STATUEDESTROY,	// +100
	EVENTMAP_PNT_IT_STATUENEUTRALIZE,
	EVENTMAP_PNT_IT_PLAYERKILL,
	EVENTMAP_PNT_IT_WINNING,
	EVENTMAP_PNT_DG_MONSTERKILL,	// +116
	EVENTMAP_PNT_DG_PLAYERKILL,
	EVENTMAP_PNT_DG_ICEWALKERKILL,
	EVENTMAP_PNT_DG_WINNING,
	MAX_EVENTMAP_PNT
};

// event of the state / notices given through the ExDataServer and of the C1 90:00 state of the client (dump 1403E9330 / 1403E9460,
// the state of each one at 141415224..14141522A)
enum EVENTMAP_STATE_TYPE
{
	EVENTMAP_STATE_CHAOSCASTLE = 1,
	EVENTMAP_STATE_BLOODCASTLE = 2,
	EVENTMAP_STATE_DEVILSQUARE = 3,
	EVENTMAP_STATE_ILLUSIONTEMPLE = 6,
	EVENTMAP_STATE_DOPPELGANGER = 7,
	EVENTMAP_STATE_BOSSBATTLE = 8,	// kept by the boss battle server itself (dump 1403E95D0)
	EVENTMAP_STATE_CRYWOLF = 9,
	MAX_EVENTMAP_STATE_TYPE = 10
};

enum EVENTMAP_STATE	// btState of FD:FE / 90:00
{
	EVENTMAP_STATE_NONE = 0,
	EVENTMAP_STATE_OPEN = 1,	// the notices began, the entry is open
	EVENTMAP_STATE_CLOSED = 2,	// the entry closed
};

enum EVENTMAP_ENTER_EVENT	// events of the event (market) server entered from another server, FD:03 / FD:04 (dump 1403EB090)
{
	EVENTMAP_ENTER_CHAOSCASTLE = 1,
	EVENTMAP_ENTER_BLOODCASTLE = 2,
	EVENTMAP_ENTER_DEVILSQUARE = 3,
};

#pragma pack (1)
struct SDHP_REQ_EVENTMAP_ENTER	// C1 FD:03 GameServer -> ExDataServer, 36 bytes (dump 1403EB090)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// 19
	BYTE btEvent;	// 30 - EVENTMAP_ENTER_EVENT
	BYTE btLevel;	// 31
	BYTE btTicketPos;	// 32
	BYTE btPassPos;	// 33 - 0xFF none
	BYTE btUnk34[2];	// 34
};

struct SDHP_EVENTMAP_ENTER	// C1 FD:03 ExDataServer -> event server and FD:04 answer, 40 bytes (dump 1403EB180)
{
	PBMSG_HEAD2 h;
	int iServerCode;	// 4 - server of the user
	int aIndex;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 12
	char szName[MAX_ACCOUNT_LEN+1];	// 23
	BYTE btEvent;	// 34
	BYTE btLevel;	// 35
	BYTE btTicketPos;	// 36
	BYTE btPassPos;	// 37
	BYTE btResult;	// 38 - 0 ok, 2 closed, 5 full
	BYTE btUnk39;	// 39
};

struct SDHP_ANS_EVENTMAP_ENTER	// C1 FD:04 ExDataServer -> GameServer of the user (dump 1403EB370)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// 19
	BYTE btEvent;	// 30
	BYTE btLevel;	// 31
	BYTE btTicketPos;	// 32
	BYTE btPassPos;	// 33
	BYTE btResult;	// 34
	BYTE btPad35; // +35 native DS reply padding, total36
};

struct PMSG_EVENTMAP_ENTER_RESULT	// C1 AF:01 Chaos Castle entry result, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
};

struct PMSG_REQ_EVENTMAP_ENTERCOUNT	// C1 FD:FB GameServer -> ExDataServer, 20 bytes (dump 1403E9B70)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szName[MAX_ACCOUNT_LEN+1];	// 8
	BYTE unk13;
};

struct PMSG_EVENTMAP_ENTERCOUNT	// C1 FD:FB answer / FD:FC save, 28 bytes (ExDataServer dump 14003C8A0 / 14003C990)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN+1];	// 4
	BYTE unkF;
	int aIndex;	// 10
	BYTE btCount[MAX_EVENTMAP_TYPE];	// 14
};

struct PMSG_EVENTMAP_ENTERCOUNT_INFO	// C1 90:FD GameServer -> client, 13 bytes (dump 1403E9ED0)
{
	PBMSG_HEAD2 h;
	BYTE btType;	// 4 - 0 limits, 1 counts
	BYTE btCount[MAX_EVENTMAP_TYPE];	// 5
};

struct PMSG_EVENT_STATE	// C1 90:00 GameServer -> client, 6 bytes (dump 1403E93C0): the state of an event
{
	PBMSG_HEAD2 h;
	BYTE btType;	// 4 - EVENTMAP_STATE_TYPE
	BYTE btState;	// 5 - EVENTMAP_STATE
};

struct SDHP_EVENTMAP_INFO	// C1 FD:FE GameServer <-> ExDataServer, 8 bytes (dump 1403E9330 send, 1403E9460 answer to every server)
{
	PBMSG_HEAD2 h;
	BYTE btType;	// 4 - EVENTMAP_STATE_TYPE
	BYTE btState;	// 5 - EVENTMAP_STATE
	WORD wServerGroup;	// 6 - map server group of the event server, 0xFFFF none
};

struct EVENTMAP_NOTICE_DATA	// 0x610 bytes: the dump notice of every language, the PMSG_NOTICE header and 6 texts (dump 14064CE80)
{
	BYTE btHead[3];	// 0
	BYTE btType;	// 3
	BYTE btCount;	// 4
	BYTE btPad5;	// 5
	WORD wDelay;	// 6
	int dwColor;	// 8
	BYTE btSpeed;	// C
	char szNotice[6][256];	// D - MAX_NOTICE_LANG texts, the one of the user language goes to it
	BYTE btPad60D[3];	// 60D
};

struct SDHP_EVENTMAP_NOTICE	// C2 FD:00 GameServer <-> ExDataServer, 1560 bytes (dump 1403EA4B0 send, 1403EA560 answer to every server)
{
	PWMSG_HEAD2 h;	// 0
	BYTE btType;	// 5 - EVENTMAP_STATE_TYPE
	BYTE btAction;	// 6 - notice or countdown (DGAnsEventMapNotice)
	BYTE btPad7;	// 7
	EVENTMAP_NOTICE_DATA Notice;	// 8
};
#pragma pack ()

// Local SDK state for one in-flight FD:03 entry. Never transmitted.
// Bind the existing connection key, original request and inventory serials;
// no new packet nonce, timeout or durable debit journal is implied.
struct EVENTMAP_ENTRY_REQUEST_CONTEXT
{
	DWORD dwJoinKey;
	SDHP_REQ_EVENTMAP_ENTER Request;
	UINT64 ui64TicketSerial;
	UINT64 ui64PassSerial;
	int iTicketType;
	short sTicketLevel; // same signed16 item level as CItem::m_Level
};

class CEventMapPoint
{
public:
	CEventMapPoint();
	virtual ~CEventMapPoint();

	void Load(LPSTR szFile);

	int CheckEnterLimit(struct OBJECTSTRUCT * lpObj, int iType, int * lpPassPos = NULL);	// lpPassPos: entry pass found, not used yet
	int GetEnterLimit(struct OBJECTSTRUCT * lpObj, int iType);	// EventMapPoint.xml limit, or the VIP EntryDailyLimit above 0
	void UseEventItem(struct OBJECTSTRUCT * lpObj, int iPos);	// one use of a ticket / entry pass

	void GDReqEventMapEnter(struct OBJECTSTRUCT * lpObj, BYTE btEvent, BYTE btLevel, BYTE btTicketPos, int iPassPos);	// FD:03, dump 1403EB090
	void DGReqEventMapEnter(SDHP_EVENTMAP_ENTER* lpMsg, int iSize);	// event server, dump 1403EB180
	void DGAnsEventMapEnter(SDHP_ANS_EVENTMAP_ENTER* lpMsg, int iSize); // source reply, S22 sub_1403EB370
	void ClearEnterRequest(int aIndex);
	void ClearEnterRequests(); // discard pending requests on a new EX connection
	void EnterReservedEvent(int aIndex);	// event server: the user arrived by the map server move (dump 1402F5AF0 / 14036AB00 / 14039B750)
	void AddEnterCount(struct OBJECTSTRUCT * lpObj, int iType);
	void AddEnterCountOnMap(int iMapNumber, int iType);

	// event states / notices of the group (dump 1403E9330 / 1403E9460 / 1403E9690 / 1403E93C0 / 1403EA4B0 / 1403EA560)
	void GDSendEventMapInfo(BYTE btType, BYTE btState);	// FD:FE
	void GDSendEventMapNotice(BYTE btType, struct NOTICE_LANG * lpNotice, BYTE btAction);	// FD:00
	void DGAnsEventMapInfo(SDHP_EVENTMAP_INFO * lpMsg);
	void DGAnsEventMapNotice(SDHP_EVENTMAP_NOTICE * lpMsg);
	bool CanSeeEventState(int iMapNumber, BYTE btType);
	void SendEventState(int aIndex, BYTE btType, BYTE btState);
	void SetLocalEventState(BYTE btType, BYTE btState);	// the event of this server, every user that can see it (dump 1403E95D0)
	void SendEventStates(int aIndex);	// the open events at login and after a map move (dump 1403B513F / 14068E8DA)
	bool IsChaosCastleOpen() { return this->m_bChaosCastleOpen; }
	bool IsEventStateOpen(BYTE btType) { return btType < MAX_EVENTMAP_STATE_TYPE && this->m_btEventState[btType] == EVENTMAP_STATE_OPEN; }	// not in the dump: the event of the market server, for the NPCs of the other servers

	void GDReqEnterCount(struct OBJECTSTRUCT * lpObj);
	void DGAnsEnterCount(PMSG_EVENTMAP_ENTERCOUNT* lpMsg, int iSize);
	void GDSaveEnterCount(struct OBJECTSTRUCT * lpObj);
	void GCSendEnterCount(struct OBJECTSTRUCT * lpObj, BYTE btType);
	void DayChange();	// log date change: daily entry counts of the logged users back to 0 (dump TimerProcQueue 1405396FB)

	// integration points
	bool IsPointUser(struct OBJECTSTRUCT * lpObj);	// dump 140528280: master level players only
	bool IsEnergyElf(int aIndex);	// dump 1403E9150: the party gets the average points of its members
	int GetPoint(int iKind) { return (iKind >= 0 && iKind < MAX_EVENTMAP_PNT) ? this->m_iPoint[iKind] : 0; }
	int GetRewardItem(int iPoint);	// dump 1403E90C0
	int GetRewardItemCount(int iEvent, int iLevel);	// dump 1403E90F0
	void AddPoint(int aIndex, BYTE btEvent, BYTE btFlag);	// dump 1403E9710
	void AddBloodCastleKillPoint(int aIndex, int iClass);
	void AddUserPoint(struct OBJECTSTRUCT * lpObj, int iPoint, const char * szTag);
	void GetPartyPoint(struct OBJECTSTRUCT * lpObj, int & iSum, int & iCount);
	void GiveReward(struct OBJECTSTRUCT * lpObj, int iEvent, int iLevel, BYTE btRewardSource, const char * szTag);
	void ResetPoint(struct OBJECTSTRUCT * lpObj);
	int GetUserPoint(struct OBJECTSTRUCT * lpObj);	// the points of a master level player, else -1
	bool TakeReward(struct OBJECTSTRUCT * lpObj, int iEvent, int iPoint, bool bPlayed, bool bSurvivor = false);	// server addition: EventMapPoint.xml RewardLimit

private:
	void SendEnterResult(int aIndex, BYTE btEvent, BYTE btResult);
	bool ValidateEnterItems(struct OBJECTSTRUCT* lpObj, BYTE btEvent, int iTicketPos, int iPassPos);
	std::recursive_mutex m_CountLock; // count mutations and nested save/client notifications
	std::mutex m_EntryLock; // protects only this owner's pending-request map
	std::map<int, EVENTMAP_ENTRY_REQUEST_CONTEXT> m_EntryRequests;

	struct EVENTMAP_REWARD_CONDITION	// RewardCondition/Point, 12 bytes (dump 1403E8770)
	{
		int iMin;
		int iMax;	// "MAX" = 0x7FFFFFFF
		int iItemCode;
	};

	struct EVENTMAP_REWARD_COUNT	// RewardItemCount/Event, 24 bytes
	{
		int iLevel;
		int iCC;
		int iBC;
		int iDS;
		int iDG;
		int iIT;
	};

	// the reservations of the users of another server are kept by each event in its places (CChaosCastle / CBloodCastle
	// ReserveEnter, CDevilSquareGround user list), as in the dump

	// server addition: rounds with rewards of a day, counted for the PC (HWID) and the account, so that a second character or
	// account on the same PC brings nothing more. The file keeps the counts over a restart of the server
	struct EVENTMAP_REWARD_LIMIT	// RewardLimit/Event
	{
		int iDailyCount;	// 0 no limit
		int iMinPoint;	// 0 no condition
		int iWeekendBox;	// mastery boxes on Saturday and Sunday, 1 no bonus
	};

	static std::string MakeRewardKey(int iEvent, char cKind, const char * szValue);
	void LoadRewardCount(DWORD dwDay);

	std::map<int, EVENTMAP_REWARD_LIMIT> m_mapRewardLimit;	// EVENTMAP_POINT_EVENT
	std::map<std::string, int> m_mapRewardCount;	// MakeRewardKey
	DWORD m_dwRewardDay;	// yyyymmdd of m_mapRewardCount, 0 not loaded
	std::mutex m_RewardLock;

	std::vector<EVENTMAP_REWARD_CONDITION> m_vtRewardCondition;	// +8
	std::vector<EVENTMAP_REWARD_COUNT> m_vtRewardCount;	// +32
	int m_iPoint[MAX_EVENTMAP_PNT];	// +56
	int m_iEnterLimit[MAX_EVENTMAP_TYPE];
	BYTE m_btEventState[MAX_EVENTMAP_STATE_TYPE];	// dump 141415224..14141522A
	bool m_bChaosCastleOpen;	// dump 14135190D: the Chaos Castle notices began (entry), the start closes it
};

extern CEventMapPoint g_EventMapPoint;

#endif
