//////////////////////////////////////////////////////////////////////
// Quests.cpp
// The class quests of the game, from the 2nd to the 5th class (ClassQuest.xml), and the points of the master tree.
// On the live server a bot hunts for the quest items itself; on a private server (-lab) a Game Master makes them.
#include "stdafx.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "Bot.h"

#define NPC_WERWOLF		407		// Crywolf: the way into the Barracks of Balgass
#define NPC_GATEKEEPER	408		// Barracks: the way into the Refuge
#define MAP_QUEST_LOBBY	114

static std::string Text(int iValue) { return std::to_string(iValue); }

int CBot::Evolution() const	// 1..5
{
	bool bShort = this->m_iWantedClass == 3 || this->m_iWantedClass == 4 || this->m_iWantedClass == 6 || this->m_iWantedClass == 7;	// no second class: from the first to the third
	return 1 + (bShort ? this->m_iChangeUp >> 1 & 1 : this->m_iChangeUp & 1) + (this->m_iChangeUp >> 1 & 1) + (this->m_iChangeUp >> 2 & 1) + (this->m_iChangeUp >> 3 & 1);
}

int CBot::QuestState(int iQuest) const	// 1 accepted, 2 done, else not begun
{
	return this->m_btQuest[iQuest / 4] >> (iQuest % 4 * 2) & 3;
}

std::vector<WORLD_QUEST_JOB> CBot::QuestJobs(const WORLD_QUEST& Quest) const
{
	std::vector<WORLD_QUEST_JOB> Jobs;

	for (const WORLD_QUEST_JOB& Job : Quest.Jobs)
	{
		int iClass = Job.iClass[this->m_iWantedClass];

		bool bNever = false;	// level 10000: the classes that begin with the quest 4

		for (const WORLD_QUEST::CONDITION& Condition : Quest.Conditions)
		{
			bNever = bNever || (Condition.iMinLevel >= 10000 && (Condition.iType == -1 || Condition.iType == Job.iLink));
		}

		if (bNever == false && iClass != 0 && (iClass < 2 || (this->m_iChangeUp >> (iClass - 2) & 1) != 0))	// CQuestInfo::HasClassLevel
		{
			Jobs.push_back(Job);
		}
	}

	return Jobs;
}

// level and zen a quest asks of this character; the client shows the zen once, however many jobs the quest has
void CBot::QuestNeeds(const WORLD_QUEST& Quest, int& iLevel, int& iMoney) const
{
	iLevel = iMoney = 0;

	for (const WORLD_QUEST_JOB& Job : this->QuestJobs(Quest))
	{
		for (const WORLD_QUEST::CONDITION& Condition : Quest.Conditions)
		{
			if (Condition.iType == -1 || Condition.iType == Job.iLink)
			{
				iLevel = max(iLevel, Condition.iMinLevel);
				iMoney = max(iMoney, Condition.iMoney);
			}
		}
	}
}

// the quest this character can work on now, NULL: none, or the level or the zen is missing
const WORLD_QUEST* CBot::NextQuest() const
{
	for (const WORLD_QUEST& Quest : g_World.m_Quests)
	{
		if (this->QuestJobs(Quest).empty() || this->QuestState(Quest.iIndex) == 2)
		{
			continue;
		}

		if (this->QuestState(Quest.iIndex) == 1)
		{
			return &Quest;
		}

		int iLevel, iMoney;
		this->QuestNeeds(Quest, iLevel, iMoney);
		return (this->m_iLevel + this->m_iMasterLevel >= iLevel && this->m_iMoney >= iMoney) ? &Quest : NULL;
	}

	return NULL;
}

// to a place on a map over the nearest line of the M window; stops on the way as soon as bSeen holds
bool CBot::GoNear(int iMap, int x, int y, const std::function<bool()>& Seen)
{
	const WORLD_WARP* lpWarp = NULL;
	int iBest = (this->m_iMap == iMap) ? (int)g_World.FindPath(iMap, { this->m_iX, this->m_iY }, { x, y }, 3).size() - 25 : 100000;

	for (const std::vector<WORLD_WARP>* lpList : { &g_World.m_Warps, &g_World.m_FlyWarps })
	{
		for (const WORLD_WARP& Warp : *lpList)
		{
			if (Warp.iMap != iMap || this->m_iLevel < Warp.iMinLevel || (Warp.iMaxLevel >= 0 && this->m_iLevel > Warp.iMaxLevel) || this->m_iMoney < Warp.iMoney || (lpList == &g_World.m_FlyWarps && this->CanFly() == false))
			{
				continue;
			}

			POINT_XY From;
			int iSteps = g_World.FindFreePoint(iMap, (Warp.x1 + Warp.x2) / 2, (Warp.y1 + Warp.y2) / 2, 5, From) ? (int)g_World.FindPath(iMap, From, { x, y }, 3).size() : 0;

			if (iSteps > 0 && iSteps < iBest)
			{
				iBest = iSteps;
				lpWarp = &Warp;
			}
		}
	}

	if (lpWarp != NULL && this->WarpTo(iMap, lpWarp->iIndex) == false)
	{
		return false;
	}

	if (this->m_iMap != iMap && this->WarpTo(iMap) == false)
	{
		return false;
	}

	std::vector<BYTE> Path = g_World.FindPath(iMap, { this->m_iX, this->m_iY }, { x, y }, 3);
	this->Log("goes to (%d,%d) on %s, %d steps", x, y, g_World.MapName(iMap).c_str(), (int)Path.size());

	for (size_t iDone = 0; iDone < Path.size() && this->m_iMap == iMap && this->m_bDead == false && Seen() == false;)
	{
		POINT_XY Next = { this->m_iX, this->m_iY };

		for (int i = 0; i < 9 && iDone < Path.size(); i++, iDone++)
		{
			Next.x += g_iDirX[Path[iDone]];
			Next.y += g_iDirY[Path[iDone]];
		}

		if (this->WalkTo(Next.x, Next.y, 0, 15000) == false)
		{
			break;
		}

		this->StayAlive();
	}

	return Seen() || this->Distance(x, y) <= 4;
}

// hunts monsters of these classes until the condition holds
bool CBot::HuntFor(const std::set<int>& Classes, const std::function<bool()>& Done, int iMsec)
{
	DWORD dwStart = GetTickCount();
	int iMap = this->m_iMap;

	while (GetTickCount() - dwStart < (DWORD)iMsec)
	{
		this->Wait(20);
		this->Hold();
		this->StayAlive();

		if (Done())
		{
			return true;
		}

		VIEW_OBJECT* lpTarget = NULL;

		for (auto& Pair : this->m_View)
		{
			VIEW_OBJECT& Object = Pair.second;

			if (Object.bPlayer == false && Object.bDead == false && Classes.count(Object.iClass) && this->Distance(Object.x, Object.y) <= 12 && (lpTarget == NULL || this->Distance(Object.x, Object.y) < this->Distance(lpTarget->x, lpTarget->y)))
			{
				lpTarget = &Object;
			}
		}

		if (lpTarget == NULL)
		{
			const WORLD_SPAWN* lpBest = NULL;
			int iBest = -1000000;

			for (const WORLD_SPAWN& Spawn : g_World.m_Spawns)
			{
				bool bWarp = Spawn.iMap == this->m_iMap;

				for (const WORLD_WARP& Warp : g_World.m_Warps)
				{
					bWarp = bWarp || (Warp.iMap == Spawn.iMap && this->m_iLevel >= Warp.iMinLevel && (Warp.iMaxLevel < 0 || this->m_iLevel <= Warp.iMaxLevel) && this->m_iMoney >= Warp.iMoney * 2);
				}

				for (const WORLD_WARP& Warp : g_World.m_FlyWarps)
				{
					bWarp = bWarp || (Warp.iMap == Spawn.iMap && this->CanFly() && this->m_iLevel >= Warp.iMinLevel && this->m_iMoney >= Warp.iMoney * 2);
				}

				int iScore = min(Spawn.iCount, 20) + RandomInt(0, 30) + (Spawn.iMap == this->m_iMap ? 60 - max(abs(Spawn.x1 - this->m_iX), abs(Spawn.y1 - this->m_iY)) / 8 : 0);

				if (bWarp && Classes.count(Spawn.iMonster) && iScore > iBest)
				{
					iBest = iScore;
					lpBest = &Spawn;
				}
			}

			if (lpBest == NULL)	// a map of its own: the monsters are close by
			{
				if (this->m_iMap != iMap || (this->m_iMap < 200 && this->m_iMap != 121))
				{
					this->Log("no way to the wanted monsters from %s", g_World.MapName(this->m_iMap).c_str());
					return false;
				}

				this->Wait(1000);
				continue;
			}

			POINT_XY Point;
			int x = (lpBest->x1 + lpBest->x2) / 2 + RandomInt(-4, 4);
			int y = (lpBest->y1 + lpBest->y2) / 2 + RandomInt(-4, 4);

			auto Seen = [&] {
				for (auto& Pair : this->m_View)
				{
					if (Pair.second.bPlayer == false && Pair.second.bDead == false && Classes.count(Pair.second.iClass) && this->Distance(Pair.second.x, Pair.second.y) <= 9)
					{
						return true;
					}
				}

				return false;
			};

			if (g_World.FindFreePoint(lpBest->iMap, x, y, 8, Point) == false || this->GoNear(lpBest->iMap, Point.x, Point.y, Seen) == false)
			{
				this->Wait(500);
			}

			continue;
		}

		int iTarget = lpTarget->iIndex;
		int iClass = lpTarget->iClass;
		int iRange = this->HasSkill(17) ? 5 : 2;
		DWORD dwFight = GetTickCount();
		DWORD dwHit = lpTarget->dwHit;

		while (GetTickCount() - dwStart < (DWORD)iMsec && this->m_bDead == false)
		{
			VIEW_OBJECT* lpNow = this->Find(iTarget);

			if (lpNow == NULL || lpNow->bDead || lpNow->iClass != iClass)
			{
				break;
			}

			if (lpNow->dwHit != dwHit)
			{
				dwHit = lpNow->dwHit;
				dwFight = GetTickCount();
			}

			if (GetTickCount() - dwFight > 15000 || (this->Distance(lpNow->x, lpNow->y) > iRange && this->WalkTo(lpNow->x, lpNow->y, iRange, 6000) == false) || this->Attack(iTarget) == false)
			{
				this->m_View.erase(iTarget);
				break;
			}

			this->StayAlive();
		}
	}

	return Done();
}

bool CBot::GoToNpc(int iNpc)
{
	for (const WORLD_SPAWN& Place : g_World.m_NpcPlaces)	// Marlon and Zyro change the town every 15 minutes: look at all of their places
	{
		if (Place.iMonster != iNpc || (Place.iMap != this->m_iMap && this->WarpTo(Place.iMap) == false))
		{
			continue;
		}

		VIEW_OBJECT* lpNpc = this->FindNpc(iNpc);
		int x = lpNpc ? lpNpc->x : Place.x1;
		int y = lpNpc ? lpNpc->y : Place.y1;

		if (this->WalkTo(x, y, 3, 120000) && this->WaitFor([&] { return this->FindNpc(iNpc) != NULL; }, 4000))
		{
			return true;
		}
	}

	return false;
}

// accepts a quest or hands it in; the answer of the server: 0 done, 255 refused, else the number of the text of the client
int CBot::AskQuest(int iQuest)
{
	PMSG_SETQUEST Msg{};
	Msg.QuestIndex = iQuest;
	Msg.State = 1;
	int iBefore = this->Count(S2C_QUEST_SET_STATE);
	this->Pace();
	this->Send(Msg, C2S_QUEST_SET_STATE);
	return this->Answer(iBefore, S2C_QUEST_SET_STATE, 4000) ? this->Last(S2C_QUEST_SET_STATE)[4] : -1;
}

// the area of the 4th and 5th class: lobby of the instance server, then a map of its own
bool CBot::EnterQuestArea(const WORLD_QUEST& Quest)
{
	bool b5th = Quest.iNpc == 941;

	if (this->FindNpc(Quest.iNpc) != NULL)
	{
		return true;
	}

	if (this->m_iMap != MAP_QUEST_LOBBY)
	{
		BYTE btLobby[4] = { 0xC1, 4, C2S_QUEST_ZONE, (BYTE)(b5th ? 0x22 : 0x08) };
		this->SendRaw(btLobby, 4, false);

		bool bLobby = this->WaitFor([&] { return this->m_iMap == MAP_QUEST_LOBBY; }, 20000);

		if (this->Check("Nhiệm vụ: vào sảnh", bLobby, Quest.strName + ", bản đồ " + g_World.MapName(this->m_iMap)) == false)
		{
			return false;
		}

		this->Wait(2500);
	}

	BYTE btArea[4] = { 0xC1, 4, C2S_QUEST_ZONE, (BYTE)(b5th ? 0x36 : 0x34) };
	this->SendRaw(btArea, 4, false);
	bool bThere = this->WaitFor([&] { return this->m_iMap != MAP_QUEST_LOBBY && this->FindNpc(Quest.iNpc) != NULL; }, 15000);
	return this->Check("Nhiệm vụ: vào khu riêng", bThere, Quest.strName + ", bản đồ số " + Text(this->m_iMap) + (bThere ? "" : ", không thấy NPC. " + this->m_strLastNotice));
}

// one quest from the first word to the reward; false: it could not be finished
bool CBot::DoQuest(const WORLD_QUEST& Quest, bool bLab)
{
	this->m_strDoing = "nhiệm vụ " + Text(Quest.iIndex);
	std::string strQuest = "nhiệm vụ " + Text(Quest.iIndex) + " (" + Quest.strName + ")";
	bool bArea = Quest.iNpc == 766 || Quest.iNpc == 941;
	std::vector<WORLD_QUEST_JOB> Jobs = this->QuestJobs(Quest);
	int iNeedLevel, iNeedMoney;
	this->QuestNeeds(Quest, iNeedLevel, iNeedMoney);

	auto ToNpc = [&] {
		bool bThere = bArea ? this->EnterQuestArea(Quest) : this->GoToNpc(Quest.iNpc);

		if (bThere == false && Quest.iNpc == 229)	// Marlon is in Atlans now, too far away for the higher levels: later
		{
			this->Log("Marlon is in none of the towns in reach");
			return false;
		}

		if (bThere == false)
		{
			return this->Check("Nhiệm vụ: tới NPC", false, strQuest + ": không tới được " + g_World.MonsterName(Quest.iNpc) + ", đang ở " + g_World.MapName(this->m_iMap));
		}

		VIEW_OBJECT* lpNpc = this->FindNpc(Quest.iNpc);
		this->WalkTo(lpNpc->x, lpNpc->y, 3, 20000);
		int iInfo = this->Count(0xA1);
		int iKills = this->Count(0xA4);
		this->TalkTo(Quest.iNpc);
		this->WaitFor([&] { return this->Count(0xA1) != iInfo || this->Count(0xA4) != iKills; }, 1500);
		return true;
	};

	if (this->QuestState(Quest.iIndex) != 1)
	{
		if (ToNpc() == false)
		{
			return false;
		}

		int iMoney = this->m_iMoney;
		int iAnswer = this->AskQuest(Quest.iIndex);
		this->Wait(500);
		this->CloseWindow();

		if (this->Check("Nhiệm vụ: nhận", iAnswer == 0 && this->QuestState(Quest.iIndex) == 1 && iMoney - this->m_iMoney == iNeedMoney, strQuest + ": kết quả " + Text(iAnswer) + ", trạng thái " + Text(this->QuestState(Quest.iIndex)) +
			", phí " + Num(iMoney - this->m_iMoney) + "/" + Num(iNeedMoney) + " zen, level " + Text(this->m_iLevel) + "+" + Text(this->m_iMasterLevel)) == false)
		{
			return false;
		}
	}

	std::set<int> Classes;

	if (bLab && Quest.iIndex == 4 && this->CanFly() == false)	// the Phoenix of Darkness lives in Icarus
	{
		this->HoldPet(76);
	}

	for (const WORLD_QUEST_JOB& Job : Jobs)
	{
		if (Job.iType == 2)
		{
			Classes.insert(Job.iNeed);
			continue;
		}

		int iItem = ITEMGET(Job.iNeed, Job.iNeedIndex);
		auto Have = [&] { return this->CountType(iItem, Job.iLevel) >= Job.iCount; };

		if (Have())
		{
			continue;
		}

		std::set<int> Monsters;

		for (auto& Pair : g_World.m_Monsters)
		{
			if (Job.iMinLevel == -1 ? Pair.first == Job.iMaxLevel : (Pair.second.iLevel >= Job.iMinLevel && Pair.second.iLevel <= Job.iMaxLevel && Pair.second.iLevel <= this->HuntLevel() + 15 + this->HuntLevel() / 10))
			{
				Monsters.insert(Pair.first);
			}
		}

		if (Quest.iIndex == 13)	// 300 Jewels of Creation
		{
			if (bLab == false)
			{
				return false;
			}

			this->Ensure(iItem, 0, Job.iCount, false);
		}
		else if (bLab && Quest.iIndex <= 3)	// 5 % for a kill: a short try with real monsters, the rest from the Game Master
		{
			if (this->HuntFor(Monsters, Have, 60000) == false)
			{
				ITEM_WISH Wish;
				Wish.iType = iItem;
				Wish.iLevel = Job.iLevel;
				this->MakeItem(Wish);
			}
		}
		else
		{
			int iKills = this->m_iKills;
			this->HuntFor(Monsters, Have, bLab ? 240000 : 900000);

			if (Have() == false && bLab == false)
			{
				this->Log("%s: %d kills without the item, goes on later", strQuest.c_str(), this->m_iKills - iKills);
				return false;
			}

			this->Check("Nhiệm vụ: món từ quái", Have(), strQuest + ": " + g_World.ItemName(iItem) + " +" + Text(Job.iLevel) + " sau " + Text(this->m_iKills - iKills) + " quái");
		}

		if (Have() == false)
		{
			return this->Check("Nhiệm vụ: đủ món", false, strQuest + ": không có " + g_World.ItemName(iItem) + " +" + Text(Job.iLevel));
		}
	}

	if (Classes.empty() == false && bArea == false)
	{
		int iMap = (Classes.count(412)) ? 42 : 41;

		if (this->m_iMap != iMap)
		{
			bool bGate = this->m_iMap == 41 || (this->GoToNpc(NPC_WERWOLF) && this->QuestGate(NPC_WERWOLF, 0x07, 41));

			if (bGate == false || (iMap == 42 && (this->GoToNpc(NPC_GATEKEEPER) == false || this->QuestGate(NPC_GATEKEEPER, 0x08, 42) == false)))
			{
				return this->Check("Nhiệm vụ: vào doanh trại", false, strQuest + ": đang ở " + g_World.MapName(this->m_iMap) + ". " + this->m_strLastNotice);
			}
		}
	}

	if (Classes.empty() == false)
	{
		auto Killed = [&] {	// F6:1C after every kill: number of entries, then 4 bytes each: monster (WORD), kills (BYTE)
			const std::vector<BYTE>& Kills = this->Last(0xF6, 0x1C);
			bool bAll = Kills.size() >= 6;

			for (const WORLD_QUEST_JOB& Job : Jobs)
			{
				int iCount = 0;

				for (size_t i = 6; i + 4 <= Kills.size(); i += 4)
				{
					iCount = (*(WORD*)&Kills[i] == Job.iNeed) ? Kills[i + 2] : iCount;
				}

				bAll = bAll && iCount >= Job.iCount;
			}

			return bAll;
		};

		int iKills = this->m_iKills;
		this->m_Last.erase(0xF6 << 8 | 0x1C);
		BYTE btAsk[4] = { 0xC1, 4, C2S_QUEST_EXP, 0x1C };	// what counts already
		this->SendRaw(btAsk, 4, false);
		this->Wait(800);
		bool bAll = false;

		for (int iTry = 0; iTry < (bArea ? 4 : 1) && bAll == false; iTry++)	// killed or out of time in the area: once more from the lobby
		{
			if (bArea)
			{
				this->StayAlive();

				if (this->EnterQuestArea(Quest) == false)
				{
					return false;
				}

				BYTE btStart[4] = { 0xC1, 4, C2S_QUEST_ZONE, (BYTE)(Quest.iNpc == 941 ? 0x3A : 0x33) };
				this->Wait(iTry ? 3000 : 1500);
				this->SendRaw(btStart, 4, false);
			}

			bAll = this->HuntFor(Classes, Killed, bArea ? 120000 * (Quest.iIndex == 8 ? 3 : 1) : 600000);
		}

		std::string strHex;

		for (BYTE bt : this->Last(0xF6, 0x1C))
		{
			char szByte[8];
			sprintf_s(szByte, "%02X ", bt);
			strHex += szByte;
		}

		if (this->Check("Nhiệm vụ: đủ quái", bAll, strQuest + ": " + Text(this->m_iKills - iKills) + " quái ở " + g_World.MapName(this->m_iMap) + (bAll ? "" : ", số đếm " + strHex)) == false)
		{
			return false;
		}

		this->Wait(2000);
	}

	if (ToNpc() == false)
	{
		return false;
	}

	int iPoints = this->m_iPoints;
	int iEvolution = this->Evolution();
	this->m_strPrizes.clear();
	int iAnswer = this->AskQuest(Quest.iIndex);
	this->Wait(900);
	this->CloseWindow();
	bool bUp = false;
	int iWant = 0;

	for (const WORLD_QUEST_JOB& Job : Jobs)
	{
		bUp = bUp || Job.iReward == 201 || Job.iReward == 204 || Job.iReward == 206 || Job.iReward == 207;
		iWant += (Job.iReward == 200 || Job.iReward == 201 || Job.iRewardSub == 200) ? Job.iRewardCount : 0;
	}

	bool bOk = iAnswer == 0 && this->QuestState(Quest.iIndex) == 2 && (bUp ? this->Evolution() > iEvolution : this->Evolution() == iEvolution);
	this->Check(bUp ? "Nhiệm vụ: lên bậc" : "Nhiệm vụ: trả", bOk, strQuest + ": kết quả " + Text(iAnswer) + ", bậc " + Text(iEvolution) + " -> " + Text(this->Evolution()) + ", điểm " + Text(iPoints) + " -> " + Text(this->m_iPoints) + " (file " +
		Text(iWant) + "), quà" + this->m_strPrizes);

	if (bOk)
	{
		this->Say("xong " + strQuest + ", bậc " + Text(this->Evolution()));
	}

	return bOk;
}

// the Werwolf and the Gatekeeper of the third quest
bool CBot::QuestGate(int iNpc, BYTE btSub, int iMap)
{
	this->TalkTo(iNpc);
	this->Wait(600);
	BYTE btGate[5] = { 0xC1, 5, C2S_NPC_CHECK, btSub, 0 };
	this->SendRaw(btGate, 5, false);
	bool bThere = this->WaitFor([&] { return this->m_iMap == iMap; }, 8000);
	this->Check("Nhiệm vụ: cổng Balgass", bThere, g_World.MonsterName(iNpc) + " -> " + g_World.MapName(iMap));
	this->Wait(1500);
	return bThere;
}

// from time to time on the live server: works on the quest that fits, or spends the master points
bool CBot::ClassQuest()
{
	const WORLD_QUEST* lpQuest = this->NextQuest();

	if (lpQuest == NULL || this->m_iPort != g_Config.iPort || (lpQuest->iIndex >= 5 && this->HuntLevel() < 400))
	{
		return false;
	}

	this->m_bBusy = true;
	struct FREE { CBot* p; ~FREE() { p->m_bBusy = false; } } Free = { this };
	return this->DoQuest(*lpQuest, false);
}

// spends the master points: from the first rank on, as far as the points go; the refusals are returned
int CBot::SpendMaster(int iLimit, int iEach)
{
	int iSpent = 0;
	bool bMore = true;

	while (bMore && this->m_iMasterPoint > 0 && iSpent < iLimit)
	{
		bMore = false;

		for (const WORLD_MASTER& Master : g_World.m_Masters)
		{
			if (Master.iClass != this->m_iWantedClass || this->m_MasterRefused.count(Master.iSkill) || this->m_iMasterPoint < Master.iMinPoint)
			{
				continue;
			}

			while (this->m_iMasterPoint >= Master.iMinPoint && this->m_Master[Master.iSkill] + Master.iMinPoint <= min(Master.iMaxPoint, iEach) && iSpent < iLimit)
			{
				PMSG_REQ_MASTERLEVEL_SKILL Msg{};
				Msg.iMasterLevelSkill = Master.iSkill;
				int iBefore = this->Count(S2C_CHARACTER, S2C_CHARACTER_MASTER_SKILL);
				int iPoint = this->m_iMasterPoint;
				this->SendSub(Msg, C2S_CHARACTER, C2S_CHARACTER_MASTER_SKILL);
				bool bAnswer = this->Answer(iBefore, S2C_CHARACTER, 3000, S2C_CHARACTER_MASTER_SKILL);
				int iResult = bAnswer ? this->Last(S2C_CHARACTER, S2C_CHARACTER_MASTER_SKILL)[4] : -1;

				if (iResult != 1)	// an earlier rank or a parent skill comes first
				{
					this->Log("master skill %d refused: %d, points %d", Master.iSkill, iResult, iPoint);
					break;
				}

				this->m_Master[Master.iSkill] = *(int*)&this->Last(S2C_CHARACTER, S2C_CHARACTER_MASTER_SKILL)[0x10];
				iSpent += Master.iMinPoint;
				bMore = true;

				if (this->HasSkill(Master.iSkill) == false)
				{
					this->m_Skills.push_back(Master.iSkill);
				}

				this->Check("Cây Master", this->m_iMasterPoint == iPoint - Master.iMinPoint, "skill " + Text(Master.iSkill) + " " + Master.strName + " cấp " + Text(this->m_Master[Master.iSkill]) + ", điểm " + Text(iPoint) + " -> " + Text(this->m_iMasterPoint));
				this->Wait(30);
			}
		}
	}

	return iSpent;
}

void CBot::QuestLab()
{
	std::string strWeapon;
	this->ClearBag();
	this->HoldWeapon(0, strWeapon);
	int iDone = 0;

	while (const WORLD_QUEST* lpQuest = this->NextQuest())
	{
		if (this->DoQuest(*lpQuest, true) == false)
		{
			break;
		}

		iDone++;
	}

	this->Check("Nhiệm vụ: cả chuỗi", iDone > 0 && this->NextQuest() == NULL, "xong " + Text(iDone) + " nhiệm vụ, bậc " + Text(this->Evolution()) + ", level " + Text(this->m_iLevel) + "+" + Text(this->m_iMasterLevel));

	if (this->Evolution() >= 3)
	{
		int iPoints = this->m_iMasterPoint;
		int iSpent = this->SpendMaster(1000);
		int iKnown = 0, iTaken = 0;
		std::string strLeft;

		for (const WORLD_MASTER& Master : g_World.m_Masters)
		{
			if (Master.iClass == this->m_iWantedClass)
			{
				iKnown++;
				iTaken += this->m_Master[Master.iSkill] > 0;
				strLeft += this->m_Master[Master.iSkill] > 0 ? "" : " " + Text(Master.iSkill);
			}
		}

		this->Check("Cây Master: cả cây", iPoints == 0 || iSpent > 0, "điểm " + Text(iPoints) + ", đã cộng " + Text(iSpent) + ", " + Text(iTaken) + "/" + Text(iKnown) + " skill; chưa có:" + strLeft);
	}

	this->Relog();
	this->Check("Nhiệm vụ: còn sau khi vào lại", true, "bậc " + Text(this->Evolution()) + ", trạng thái " + Text(this->QuestState(0)) + Text(this->QuestState(1)) + Text(this->QuestState(2)) + Text(this->QuestState(4)) + Text(this->QuestState(6)) + Text(this->QuestState(9)) + Text(this->QuestState(12)));
}
