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
	int iElement = 0;
};

struct HIT { int iTarget; int iDamage; int iType; DWORD dwTick; };
struct BUFF_EVENT { int iTarget; bool bOn; int iEffect; DWORD dwTick; };

struct VIEW_ITEM
{
	int iIndex;
	int x, y;
	int iType;
	int iLevel;
	int iDurability;
	bool bTried;
};

struct BAG_ITEM
{
	int iType;
	int iLevel;
	int iDurability;
	BYTE btInfo[15];	// MAX_ITEM_INFO

	int Option() const { return (this->btInfo[1] & 3) + ((this->btInfo[3] & 0x40) ? 4 : 0); }
	bool IsLucky() const { return (this->btInfo[1] & 4) != 0; }
	bool IsExcellent() const { return (this->btInfo[3] & 0x3F) != 0; }
	bool IsAncient() const { return this->btInfo[4] != 0 && this->btInfo[4] != 0xFF; }
	bool Is380() const { return (this->btInfo[5] & 8) != 0; }
};

struct CASE_ITEM	// Gremory Case
{
	int iStorage;
	int iType;
	DWORD dwSerial;
	DWORD dwDate;
};

struct ITEM_WISH	// /item of a Game Master bot on a private server
{
	int iType = -1;
	int iLevel = 0;
	int iCount = 0;			// durability / pieces, 0: as usual
	int iSkill = 0;
	int iLuck = 0;
	int iOption = 0;
	std::string strExc = "-1";
	int iSet = 0;
	int iSockets = 0;
};

struct BOT_CONFIG
{
	std::string strServer = "127.0.0.1";
	int iPort = 56900;
	std::string strVersion;		// Common.ini ClientVersion / ClientSerial
	std::string strSerial;
	std::string strPassword;
	bool bCheck = false;		// -check 1: the first two bots repeat the errors found so far, then play on
	bool bLab = false;			// -lab 1: private server only, the bots are Game Masters and test everything with items they make
	int iLabStep = -1;			// -step n: only this one
	std::set<int> Skip;			// -skip file: numbers of the recipes that need no test any more
	int iFocus = 0;				// -focus 1 Goblin, 2 Moss, 3 store, 4 bosses: every time this one, 5 only monsters, 6 only from one GameServer to another, 7 Kalima
	int iTries = 0;				// -tries n: step 0 measures the rates, every recipe below 100 % n times
	int iBots = 0;
	int iFirst = 1;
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
	void Pace();				// the server takes one item packet in 300 ms (GameProtocol::PacketCheckTime)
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
	bool WarpTo(int iMap, int iIndex = -1);	// iIndex: this line of the M window, also inside the same map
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
	void PickUp(int iOnly = -1);	// one kind of item: also into a nearly full bag
	void SpendPoints();

	// --- stat points, gear, the test shop (Builds.cpp)
	void GearGoal(int* Goal) const;
	int WeaponFit(int iType) const;
	int GearScore(const BAG_ITEM& Item) const;
	bool KeepForLater(int iPos) const;
	int WearBetter();
	const WORLD_SHOP* TestShop() const;
	bool UseItem(int iType);
	void SortGear(const WORLD_SHOP& Shop, const std::string& strWhat);
	void VisitTestShop();
	bool Kalima();
	void VisitShop();
	std::vector<int> Junk() const;
	int SellJunk();
	void DropJunk();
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

	// --- the Chaos Goblin (Mixes.cpp)
	void Craft();					// what a player can do with the things on sale
	void CraftLab();				// every recipe of the client
	bool OpenGoblin(bool bInventory);
	void CloseGoblin(bool bInventory);
	bool TestMix(int iMix, int iTries);
	bool AddOption(int iFlag, const ITEM_WISH& Wish);
	int EnchantMix(const WORLD_MIX& Mix, int iMain, const std::vector<std::pair<int, int>>& List);	// result of the server, -1 no answer
	int ChaosMix(const WORLD_MIX& Mix, const std::vector<int>& Places, int iTimes, BAG_ITEM& Result);
	bool MoveToBox(int iFrom);
	void EmptyBox(bool bQuiet = false);
	bool MakeItem(const ITEM_WISH& Wish);
	bool Ensure(int iType, int iLevel, int iCount, bool bExact);
	bool WishFor(const WORLD_MIX& Mix, size_t iMaterial, ITEM_WISH& Wish);
	int FindMaterial(const WORLD_MIX_MATERIAL& Material, const std::set<int>& Used) const;
	int CountType(int iType, int iLevel = -1) const;	// in the bag only
	void ClearBag();
	bool SplitStack(int iPos, int iCount);
	bool TryLiveMix(int iMix);
	bool UseOn(int iJewel, int iTarget);
	void MassMixLab();

	// --- Moss, personal store, bosses (Market.cpp)
	void Moss();
	void MossLab();
	bool GambleMoss(const WORLD_MOSS& Section);
	void PersonalStore();
	void StoreLab();
	int CollectCase(const std::string& strWhat);
	void BossHunt();
	void BossLab();
	bool InvasionTime() const;
	bool FightBoss(int iIndex, int iMsec);
	bool OpenBox(const WORLD_SHOP& Shop, int iBox);
	void OpenTestBoxes();
	void UpgradeGear();
	void RateLab();

	// --- skills (Skills.cpp)
	void SkillLab();
	void WingLab(std::vector<int>& Dummies);
	bool HasSkill(int iSkill) const;
	bool Cast(int iSkill, int iTarget, const std::vector<int>& Others, int iTurn = 0);
	bool LearnSkill(int iSkill, std::string& strNote);
	bool HoldWeapon(int iSkill, std::string& strName, int iTwoHand = -1, int iGroup = -1);
	bool HoldShield();
	bool HoldPet(int iSkill);
	bool Ride(int iPos, bool bOn);
	void Dismount();
	bool CanFly() const { return this->m_bRiding || this->m_Bag.count(7) != 0; }
	void MeasurePlain(const std::string& strWeapon, std::vector<int>& Dummies);
	void MasterLab(std::vector<int>& Dummies, const std::string& strWeapon);
	void ComboLab(std::vector<int>& Dummies);
	int SpendTree4();
	int ChooseSkill();
	void LearnSkills(bool bOnlyBag = false);
	bool CallDummies(std::vector<int>& Dummies);
	void TrySkill(int iSkill, const std::string& strWeapon, std::vector<int>& Dummies);

	// --- class quests and the master tree (Quests.cpp)
	void QuestLab();
	bool ClassQuest();
	int Evolution() const;
	int QuestState(int iQuest) const;
	std::vector<WORLD_QUEST_JOB> QuestJobs(const WORLD_QUEST& Quest) const;
	const WORLD_QUEST* NextQuest() const;
	void QuestNeeds(const WORLD_QUEST& Quest, int& iLevel, int& iMoney) const;
	bool DoQuest(const WORLD_QUEST& Quest, bool bLab);
	int AskQuest(int iQuest);
	bool GoToNpc(int iNpc);
	bool GoNear(int iMap, int x, int y, const std::function<bool()>& Seen);
	bool EnterQuestArea(const WORLD_QUEST& Quest);
	bool QuestGate(int iNpc, BYTE btSub, int iMap);
	bool HuntFor(const std::set<int>& Classes, const std::function<bool()>& Done, int iMsec, const std::set<int>& Also = {});
	bool IntoBarracks(int iMap);
	bool CrywolfTown();
	bool ToWerwolf();
	bool FightNear(int iDistance);
	bool MarchTo(int x, int y, int iMsec);
	bool QuestRaid(int iQuest, const std::function<std::set<int>()>& Left);
	bool FollowRaid(CBot* lpLeader, const std::function<bool()>& Done);
	CBot* RaidToJoin(int iQuest = 0);
	int RaidSize() const;
	bool HelpRaid();
	int SpendMaster(int iLimit, int iEach = 10);

	// --- events for parties (Events.cpp)
	void EventLab();
	void SpotLab();
	void Crywolf();
	void Kanturu();
	void Fortress(const std::string& strEvent, int iMsec);
	bool Relic(VIEW_OBJECT* lpStone, int iAct);
	bool Explore(std::set<int>& Seen);
	void GoToTower();
	void Temple(int iMsec);
	void Arca();
	void CastleSiege();
	bool GmMove(int iMap, int x, int y);
	bool FormParty(int iFirst, int iCount, int iMap, int x, int y, std::vector<BYTE> Ask = {});
	bool EnterTogether(const std::string& strEvent, std::vector<BYTE> Ask, int iHead, int iSub, std::vector<BYTE> Accept, bool bLeader, const std::set<int>& Maps, int iMsec);
	void PlayEvent(const std::string& strEvent, const std::set<int>& Maps, bool bPlayers, int iMsec);

	bool VisitEvent();
	void EventHunt(const WORLD_EVENT& Event, int iMsec);
	int m_iHoldX = 0;	// an event with something to guard: stay near this place
	int m_iHoldY = 0;
	void PutOnItems();
	bool OpenTab(int iNpcClass, int iTab);
	bool BuyFrom(const WORLD_SHOP& Shop, int iType, int iLevel);
	bool OpenShop(const WORLD_SHOP& Shop);
	bool BuyItem(const WORLD_SHOP& Shop, int iType, int iLevel, int iTab);
	void GearUp();
	bool MoveItem(int iFrom, int iTo);
	int FindFreePlace(int iType) const;
	void LeaveOldParty();
	int ItemScore(int iType, int iLevel, int iOption = 7) const;
	int FindTicket(int iType) const;
	bool LuaOpen(int iWindow);
	int LuaUse(int iWindow, int iAction, const std::vector<BYTE>& Data);	// result byte of the answer, -1 none
	bool NeedsAmmo() const;
	bool FreeSpace() const { return this->m_Bag.size() < 40 + (size_t)this->m_iBagPages * 20; }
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
	int m_iAG = 0;
	int m_iPositionSets;
	std::set<std::string> m_Friends;	// the own side in a battle of guilds
	bool m_bRiding = false;	// on a Fenrir
	bool m_bReady = false;	// at the meeting place of the event
	int m_iFightSkill = 0;	// used by Attack, 0 the plain attack
	int m_iFightCasts = 0;
	DWORD m_dwNextSkill = 0;
	std::set<int> m_BadSkills;
	std::set<int> m_NoBook;
	int m_iCombo = 0;		// combo blows of this character
	int m_iTree4Point = 0;
	int m_iLabX = 0, m_iLabY = 0;
	int m_iChangeUp = 0;	// 1 second class, 2 third, 4 fourth, 8 fifth
	int m_iMasterLevel = 0;
	int m_iMasterPoint = 0;
	BYTE m_btQuest[50] = {};
	std::string m_strPrizes;
	std::map<int, int> m_Master;	// points in the master tree
	std::set<int> m_MasterRefused;
	std::vector<HIT> m_Hits;		// damage this bot saw on others since the list was emptied
	std::vector<BUFF_EVENT> m_Buffs;
	BYTE m_btMagicKey = 0;
	BYTE m_btMagicSerial = 0;
	bool m_bPlainAttack = false;	// no Energy Ball
	UINT64 m_i64Exp;
	int m_iMoney;
	int m_iPkLevel;
	int m_iStats[5];		// strength, agility, vitality, energy, command
	int m_iBagPages = 0;	// Magic Backpacks used so far
	int m_iBoxStep = -1;	// gear box of the test shop this character has opened
	int m_iBookLevel = 0;
	DWORD m_dwTestShop = 0;
	std::set<int> m_NoWear;	// the server or the place refused it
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
	std::map<int, BAG_ITEM> m_Box;		// chaos box
	std::vector<std::vector<BYTE>> m_MixAnswers;	// S2C_CHAOS_MIX_RESULT since the last mix
	std::vector<CASE_ITEM> m_Case;
	std::vector<int> m_Skills;
	std::vector<std::string> m_Party;
	std::vector<std::string> m_Gifts;	// what came into the Gremory Case
	DWORD m_dwNextPotion;
	int m_iPotionRefused;	// 0x26 with FD: the use was refused
	int m_iGearLevel;		// level of the last visit to the smiths
	int m_iLabStep;
	int m_iKills;
	int m_iRaid = 0;		// leads a party into the Barracks of Balgass: 1 gathers it, 2 fights
	int m_iRaidQuest = 0;
	std::string m_strRaid;	// name of the leader this bot helps
	DWORD m_dwRaid = 0;		// the last help, not one after the other
	DWORD m_dwPkTry = 0;	// /pkclear is refused for 60 seconds after a fight between players
	DWORD m_dwFightOpen = 0;	// Chaos Castle: nobody can be hit before the start
	std::map<int, int> m_FullDay;	// event type -> day on which all entries are used
	int m_iFear = 0;	// levels a bot looks lower after deaths, one less with every kill
	int HuntLevel() const { return max(1, this->m_iLevel - this->m_iFear); }
	bool IsMaster() const { return this->m_iLevel >= 400 && this->Evolution() >= 3; }
	int MinMonster() const { return this->IsMaster() ? 95 : 0; }	// Common.ini MonsterMinLevelFor3rdClassMLExp
	int MaxMonster() const { int h = this->IsMaster() ? max(340, this->HuntLevel()) : this->HuntLevel(); return h < 40 ? 4 + h * 3 / 5 : 28 + (h - 40) * 24 / 100; }	// what shop gear can stand: level 100 against 42, 200 against 66, 300 against 90
	DWORD m_dwDeath = 0;
	DWORD m_dwRepair = 0;
	DWORD m_dwGear = 0;
	bool DiedLately() const { return this->m_dwDeath != 0 && GetTickCount() - this->m_dwDeath < 20000; }	// a death takes 4 % of the zen
	bool NeedsGear() const;
	bool RepairGear();
	void ClearPk();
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
	DWORD m_dwLastSend;
	bool m_bMoving;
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

std::string Num(__int64 iValue);
int ItemType(const BYTE* p);

// two bots in one scene; both are free again when it ends, also after a lost connection
struct SCENE
{
	CBot* a;
	CBot* b;
	bool bReady;

	SCENE(CBot* lpA, CBot* lpB) : a(lpA), b(lpB)
	{
		a->m_bBusy = b->m_bBusy = true;
		b->m_bHold = true;
		bReady = a->WaitFor([&] { return b->m_bHolding; }, 25000);	// it ends its walk or its fight first
	}

	~SCENE()
	{
		a->m_bBusy = b->m_bBusy = false;
		b->m_bHold = false;
	}
};

extern std::vector<CBot*> g_Bots;
extern LPVOID g_lpMainFiber;

#endif
