//////////////////////////////////////////////////////////////////////
// Bot.h
// One simulated player. The packets update its picture of the game (OnPacket); its own fiber runs Play(), which reads like a
// list of things a player does: walk, hunt, buy, invite, fight. Wait() gives the time back to the other bots.
#ifndef BOT_BOT_H
#define BOT_BOT_H

#include "Connection.h"
#include "World.h"
#include "Report.h"

struct BOT_OFFLINE {};	// thrown inside the fiber when the connection is gone

enum BOT_PHASE
{
	BOT_PHASE_OFF,
	BOT_PHASE_HANDSHAKE,
	BOT_PHASE_LOGIN,
	BOT_PHASE_CHARACTERS,
	BOT_PHASE_PLAYING,
};

struct VIEW_OBJECT
{
	int iIndex;
	bool bPlayer;
	bool bNpc;
	int iClass;		// MonsterList index
	std::string strName;
	int x, y;
	int iLevel;
	int iLife;
	int iMaxLife;
	bool bDead;
	DWORD dwHit;	// tick of the last damage this bot saw on it
};

struct VIEW_ITEM
{
	int iIndex;
	int x, y;
	int iType;
	int iLevel;
	bool bTried;
};

struct BAG_ITEM
{
	int iType;
	int iLevel;
	int iDurability;
	BYTE btInfo[15];	// MAX_ITEM_INFO
};

struct BOT_CONFIG
{
	std::string strServer = "127.0.0.1";
	int iPort = 56900;
	std::string strVersion;		// Common.ini ClientVersion / ClientSerial
	std::string strSerial;
	std::string strPassword;
	bool bCheck = false;		// -check 1: the first two bots repeat the errors found so far, then play on
};

extern BOT_CONFIG g_Config;

class CBot
{
public:
	CBot(int iNumber, int iClass);
	~CBot();

	void Tick();					// main loop: socket, timers, fiber
	std::string StatusRow() const;
	int Port() const { return this->m_iPort; }
	bool IsPlaying() const { return this->m_Phase == BOT_PHASE_PLAYING && this->m_Con.IsOpen(); }

	// --- fiber side
	void Wait(int iMsec);
	template <class T> bool WaitFor(T Condition, int iMsec)
	{
		DWORD dwStart = GetTickCount();

		while (Condition() == false)
		{
			if (GetTickCount() - dwStart >= (DWORD)iMsec)
			{
				return false;
			}

			this->Wait(30);
		}

		return true;
	}

	void Play();
	void Log(const char* lpszFormat, ...);
	void Say(const std::string& strText);		// report timeline
	bool Check(const std::string& strFeature, bool bOk, const std::string& strText);
	std::string Recent() const;

	template <class T> bool Send(T& Msg, BYTE btHead, bool bEncrypt = false)
	{
		BYTE* lpMsg = (BYTE*)&Msg;
		lpMsg[0] = 0xC1;
		lpMsg[1] = sizeof(Msg);
		lpMsg[2] = btHead;
		return this->SendRaw(lpMsg, sizeof(Msg), bEncrypt);
	}

	template <class T> bool SendSub(T& Msg, BYTE btHead, BYTE btSub, bool bEncrypt = false)
	{
		((BYTE*)&Msg)[3] = btSub;
		return this->Send(Msg, btHead, bEncrypt);
	}

	bool SendRaw(BYTE* lpMsg, int iSize, bool bEncrypt);

	// --- basics
	bool WalkTo(int x, int y, int iRange, int iMsec = 90000);
	bool WarpTo(int iMap);
	bool GoToMapPoint(int iMap, int x, int y, int iRange);
	void Chat(const std::string& strText);
	void Whisper(const std::string& strName, const std::string& strText);
	bool Attack(int iTarget);
	bool AttackNow(int iTarget);
	void Hold();
	int Distance(int x, int y) const { return max(abs(this->m_iX - x), abs(this->m_iY - y)); }
	VIEW_OBJECT* Find(int iIndex);
	VIEW_OBJECT* FindPlayer(const std::string& strName);
	VIEW_OBJECT* FindNpc(int iClass);
	int CountItem(int iType) const;
	int FindBagItem(int iType) const;			// inventory position or -1
	bool TalkTo(int iNpcClass);
	void CloseWindow();
	void StayAlive();
	void React();				// answers the real players: party, trade, duel, chat

	// --- things to do (Actions.cpp)
	bool Login();
	void Hunt(int iMsec);
	void PickUp();
	void SpendPoints();
	void VisitShop();
	int SellJunk();
	void VisitWarehouse();
	void Travel();
	void MakeParty();
	void FightPlayer();
	void Trade();
	void TalkAround();
	void UseCommands();
	void Relog();
	void RepeatOldErrors();
	bool InviteToParty(CBot* lpOther, const std::string& strFeature);
	bool LeaveParty();
	void SkinShop();
	void Duel();
	bool VisitEvent();
	void EventHunt(const WORLD_EVENT& Event, int iMsec);
	void PutOnItems();
	bool OpenTab(int iNpcClass, int iTab);
	bool BuyFrom(const WORLD_SHOP& Shop, int iType, int iLevel);
	bool OpenShop(const WORLD_SHOP& Shop);
	bool BuyItem(const WORLD_SHOP& Shop, int iType, int iLevel, int iTab);
	void GearUp();
	bool MoveItem(int iFrom, int iTo);
	int FindFreePlace(int iType) const;
	int ItemScore(int iType, int iLevel) const;
	int FindTicket(int iType) const;
	bool LuaOpen(int iWindow);
	int LuaUse(int iWindow, int iAction, const std::vector<BYTE>& Data);	// result byte of the answer, -1 none
	bool NeedsAmmo() const;
	bool FreeSpace() const { return this->m_Bag.size() < 40; }
	CBot* Partner(bool bSameMap, int iMaxLevelGap = 1000);	// another bot in the game
	bool Meet(CBot* lpOther);

	// --- state
	int m_iNumber;
	int m_iWantedClass;
	std::string m_strAccount;
	std::string m_strName;
	BOT_PHASE m_Phase;
	CConnection m_Con;
	int m_iIndex;
	int m_iMap, m_iX, m_iY;
	int m_iLevel;
	int m_iPoints;
	int m_iLife, m_iMaxLife;
	int m_iMana;
	UINT64 m_i64Exp;
	int m_iMoney;
	int m_iPkLevel;
	int m_iStats[4];		// strength, agility, vitality, energy
	std::map<int, std::vector<BYTE>> m_ShopTabs;
	std::map<int, std::vector<BYTE>> m_LuaUse;	// last answer of a Lua window by action
	std::map<int, int> m_LuaCount;
	__int64 m_i64Coin[4];	// zen, WCoin, Goblin Point, Ruud as the SkinShop window shows them
	int m_iActiveSkin;
	std::map<int, int> m_Skins;	// owned: 1 for good, 0 for a time
	bool m_bDead;
	std::map<int, VIEW_OBJECT> m_View;
	std::map<int, VIEW_ITEM> m_Ground;
	std::map<int, BAG_ITEM> m_Bag;
	std::vector<int> m_Skills;
	std::vector<std::string> m_Party;
	std::vector<std::string> m_Gifts;	// what came into the Gremory Case
	DWORD m_dwNextPotion;
	int m_iPotionRefused;	// 0x26 with FD: the use was refused
	int m_iGearLevel;		// level of the last visit to the smiths
	int m_iKills;
	int m_iDeaths;
	int m_iDisconnects;
	std::string m_strDoing;
	std::string m_strLastNotice;

	// answers that the fiber waits for: number of packets of a kind received so far, and the last one
	int m_iCount[0x10000];
	std::map<int, std::vector<BYTE>> m_Last;
	int Count(int iHead, int iSub = 0) const { return this->m_iCount[iHead << 8 | iSub]; }
	bool Answer(int iCountBefore, int iHead, int iMsec, int iSub = 0)
	{
		return this->WaitFor([&] { return this->Count(iHead, iSub) != iCountBefore; }, iMsec);
	}
	const std::vector<BYTE>& Last(int iHead, int iSub = 0) { return this->m_Last[iHead << 8 | iSub]; }

	bool m_bBusy;			// in a scene with another bot: no invitations now
	bool m_bHold;			// stands still for the other bot of the scene
	bool m_bHolding;		// and does so now
	bool m_bHunting;		// nothing else to do: may be called into a scene
	int m_iPartyFrom;		// index of the player that invited, -1 none
	std::string m_strTradeFrom;
	int m_iDuelFrom;
	std::string m_strWhisperFrom;
	bool m_bReacting;
	bool m_bAcceptParty;
	bool m_bAcceptTrade;
	int m_iLastAttacker;
	DWORD m_dwMapKey;
	int m_iWatch;			// object whose packets go into the log

private:
	void OnPacket(BYTE* p, int iSize);
	void OnView(BYTE btHead, BYTE* p, int iSize);
	void SetMap(int iMap, int x, int y);
	void SendHandshake(const BYTE* lpNonce);
	void SendLogin();
	void SendMapServerAuth();
	bool OpenConnection();
	static void WINAPI FiberMain(void* lpParam);

	LPVOID m_lpFiber;
	DWORD m_dwWake;
	DWORD m_dwNextLive;
	bool m_bMoving;
	int m_iPositionSets;
	bool m_bLoading;		// a map was just loaded: the answer goes out some 100 ms later, as from a client
	DWORD m_dwLoaded;
	int m_iWalkX, m_iWalkY;	// end of the last walk sent
	DWORD m_dwAttackKey;
	DWORD m_dwNextAttack;
	BYTE m_btSession[16];
	char m_szHWID[41];
	std::string m_strOwnIP;
	int m_iPort;
	BYTE m_btAuth[16];		// map server move
	bool m_bServerMove;
	bool m_bLoginSent;
	std::deque<std::string> m_Recent;
	FILE* m_lpLog;
};

extern std::vector<CBot*> g_Bots;
extern LPVOID g_lpMainFiber;

#endif
