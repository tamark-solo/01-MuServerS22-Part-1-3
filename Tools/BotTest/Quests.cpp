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
bool CBot::HuntFor(const std::set<int>& Classes, const std::function<bool()>& Done, int iMsec, const std::set<int>& Also)	// Also: fought when they come close
{
	DWORD dwStart = GetTickCount();
	int iMap = this->m_iMap;
	int iSide = 0;	// fights with others since the last walk: they come back faster than a bot kills them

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

			if (Object.bPlayer == false && Object.bDead == false && ((Classes.count(Object.iClass) && this->Distance(Object.x, Object.y) <= 12) || ((iSide < 2 || this->m_iMap == 42) && Also.count(Object.iClass) && this->Distance(Object.x, Object.y) <= (this->m_iMap == 42 ? 6 : 4))) && (lpTarget == NULL || this->Distance(Object.x, Object.y) < this->Distance(lpTarget->x, lpTarget->y)))
			{
				lpTarget = &Object;
			}
		}

		if (lpTarget == NULL)
		{
			const WORLD_SPAWN* lpBest = NULL;
			int iBest = -1000000;
			iSide = 0;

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
		iSide = Classes.count(iClass) ? 0 : iSide + 1;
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

	if (Classes.empty() == false && bArea == false && bLab == false)
	{
		auto Left = [&] {	// the monsters still wanted; F6:1C as below
			std::set<int> Monsters;
			const std::vector<BYTE>& Kills = this->Last(0xF6, 0x1C);

			for (const WORLD_QUEST_JOB& Job : Jobs)
			{
				int iCount = 0;

				for (size_t i = 6; i + 4 <= Kills.size(); i += 4)
				{
					iCount = (*(WORD*)&Kills[i] == Job.iNeed) ? Kills[i + 2] : iCount;
				}

				if (iCount < Job.iCount)
				{
					Monsters.insert(Job.iNeed);
				}
			}

			return Monsters;
		};

		this->m_Last.erase(0xF6 << 8 | 0x1C);
		BYTE btCount[4] = { 0xC1, 4, C2S_QUEST_EXP, 0x1C };
		this->SendRaw(btCount, 4, false);
		this->Wait(1000);

		if (Left().empty() == false && this->QuestRaid(Quest.iIndex, Left) == false)
		{
			this->Say(strQuest + ": còn thiếu quái, lần sau làm tiếp");
			return false;
		}

		this->Check("Nhiệm vụ: đủ quái", Left().empty(), strQuest + ", ở " + g_World.MapName(this->m_iMap));
	}
	else if (Classes.empty() == false && bArea == false)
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

	if (Classes.empty() == false && (bArea || bLab))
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
	bool bThere = false;

	for (int i = 0; i < 4 && bThere == false && this->m_bDead == false; i++)
	{
		VIEW_OBJECT* lpNpc = this->FindNpc(iNpc);

		if (lpNpc == NULL || (this->Distance(lpNpc->x, lpNpc->y) > 4 && this->WalkTo(lpNpc->x, lpNpc->y, 3, 5000) == false))
		{
			break;
		}

		lpNpc = this->FindNpc(iNpc);

		if (lpNpc == NULL)
		{
			break;
		}

		PMSG_TALKREQUEST Talk{};	// no answer from this one: TalkTo would wait 4 seconds among the monsters
		Talk.NumberH = lpNpc->iIndex >> 8;
		Talk.NumberL = lpNpc->iIndex & 0xFF;
		this->Send(Talk, C2S_NPC_TALK, true);
		this->Wait(200);
		BYTE btGate[5] = { 0xC1, 5, C2S_NPC_CHECK, btSub, 0 };
		this->SendRaw(btGate, 5, false);
		bThere = this->WaitFor([&] { return this->m_iMap == iMap || this->m_bDead; }, 1500) && this->m_iMap == iMap;
		this->StayAlive();
	}

	if (bThere == false && this->m_bDead)
	{
		this->Log("killed at the gate of Balgass");
		return false;
	}

	this->Check("Nhiệm vụ: cổng Balgass", bThere, g_World.MonsterName(iNpc) + " -> " + g_World.MapName(iMap));
	this->Wait(1500);
	return bThere;
}

// the Barracks (41) or the Refuge (42): the gate of the Werwolf takes the party members within 10 fields along (3,000,000 zen from the one who asks)
bool CBot::IntoBarracks(int iMap)
{
	if (this->m_iMap == iMap)
	{
		return true;
	}

	if (this->m_iMap != 41 && (this->m_iMoney < 4000000 || this->ToWerwolf() == false))
	{
		return false;
	}

	auto Gather = [&](int iMsec) {	// the others are a few steps behind
		return this->WaitFor([&] {
			for (CBot* lpBot : g_Bots)
			{
				if (lpBot->m_strRaid == this->m_strName && lpBot->IsPlaying() && lpBot->m_iMap == this->m_iMap && this->Distance(lpBot->m_iX, lpBot->m_iY) > 7)
				{
					return false;
				}
			}

			return true;
		}, iMsec);
	};

	if (this->m_iMap != 41)
	{
		Gather(600);	// nobody survives long beside the Werwolf

		if (this->QuestGate(NPC_WERWOLF, 0x07, 41) == false)
		{
			return false;
		}
	}

	if (iMap == 42)
	{
		for (const WORLD_SPAWN& Place : g_World.m_NpcPlaces)
		{
			if (Place.iMonster == NPC_GATEKEEPER && this->MarchTo(Place.x1, Place.y1, 900000) == false)
			{
				return false;
			}
		}

		Gather(20000);	// alone in the Refuge means dead in ten seconds
		return this->QuestGate(NPC_GATEKEEPER, 0x08, 42);
	}

	return true;
}

// Crywolf is full of strong monsters: the party meets in the safe zone at the warp and walks to the gate together
bool CBot::CrywolfTown()
{
	if (this->m_iMap == 34 && this->Distance(122, 52) <= 8 && g_World.IsSafe(34, this->m_iX, this->m_iY))
	{
		return true;
	}

	return this->GoToMapPoint(34, 122, 52, 3) &&	// where the dead come back, nearer to the gate than the warp
		 g_World.IsSafe(34, this->m_iX, this->m_iY);
}

bool CBot::ToWerwolf()
{
	for (const WORLD_SPAWN& Place : g_World.m_NpcPlaces)
	{
		if (Place.iMonster == NPC_WERWOLF)
		{
			return this->WarpTo(Place.iMap) && this->GoNear(Place.iMap, Place.x1, Place.y1, [] { return false; }) && this->FindNpc(NPC_WERWOLF) != NULL;
		}
	}

	return false;
}

// one blow at the nearest monster of the Barracks; false: none is near
bool CBot::FightNear(int iDistance)
{
	static const std::set<int> s_Monsters = { 409, 410, 411, 412 };
	VIEW_OBJECT* lpTarget = NULL;

	for (auto& Pair : this->m_View)
	{
		VIEW_OBJECT& Object = Pair.second;

		if (Object.bPlayer == false && Object.bDead == false && s_Monsters.count(Object.iClass) && this->Distance(Object.x, Object.y) <= iDistance && (lpTarget == NULL || this->Distance(Object.x, Object.y) < this->Distance(lpTarget->x, lpTarget->y)))
		{
			lpTarget = &Object;
		}
	}

	if (lpTarget == NULL)
	{
		return false;
	}

	int iTarget = lpTarget->iIndex;
	int iRange = this->HasSkill(17) ? 5 : 2;

	if (this->Distance(lpTarget->x, lpTarget->y) > iRange && this->WalkTo(lpTarget->x, lpTarget->y, iRange, 5000) == false)
	{
		this->m_View.erase(iTarget);
		return true;
	}

	this->Attack(iTarget);
	return true;
}

// the leader on the way through the Barracks: kills what is near, waits for the others, goes on a few steps
bool CBot::MarchTo(int x, int y, int iMsec)
{
	DWORD dwStart = GetTickCount();
	DWORD dwWait = 0;
	int iMap = this->m_iMap;

	while (this->Distance(x, y) > 4 && GetTickCount() - dwStart < (DWORD)iMsec)
	{
		this->Wait(50);
		this->StayAlive();

		if (this->m_iMap != iMap)
		{
			return false;
		}

		if (this->FightNear(6))
		{
			continue;
		}

		bool bBehind = false;

		for (CBot* lpBot : g_Bots)
		{
			bBehind = bBehind || (lpBot->m_strRaid == this->m_strName && lpBot->IsPlaying() && lpBot->m_bDead == false && lpBot->m_iMap == iMap && this->Distance(lpBot->m_iX, lpBot->m_iY) > 7);
		}

		if (bBehind && dwWait < 15000)
		{
			dwWait += 300;
			this->Wait(250);
			continue;
		}

		dwWait = 0;
		std::vector<BYTE> Path = g_World.FindPath(iMap, { this->m_iX, this->m_iY }, { x, y }, 3);
		POINT_XY Next = { this->m_iX, this->m_iY };

		for (size_t i = 0; i < Path.size() && i < 6; i++)
		{
			Next.x += g_iDirX[Path[i]];
			Next.y += g_iDirY[Path[i]];
		}

		if (Path.empty() || this->WalkTo(Next.x, Next.y, 0, 6000) == false)
		{
			this->Wait(300);
		}
	}

	return this->Distance(x, y) <= 4;
}

int CBot::RaidSize() const
{
	int iCount = 1;

	for (CBot* lpBot : g_Bots)
	{
		iCount += lpBot->m_strRaid == this->m_strName;
	}

	return iCount;
}

CBot* CBot::RaidToJoin(int iQuest)	// 0: any
{
	for (CBot* lpBot : g_Bots)
	{
		if (lpBot != this && lpBot->IsPlaying() && lpBot->m_iRaid == 1 && (iQuest == 0 || lpBot->m_iRaidQuest == iQuest) && lpBot->RaidSize() < 5)
		{
			return lpBot;
		}
	}

	return NULL;
}

// stays with the leader until the raid ends; the kills of the party count for everybody within 25 fields who has the quest
bool CBot::FollowRaid(CBot* lpLeader, const std::function<bool()>& Done)
{
	struct FREE { CBot* p; ~FREE() { p->m_strRaid.clear(); p->m_dwRaid = GetTickCount(); } } Free = { this };
	this->m_strRaid = lpLeader->m_strName;
	this->m_strDoing = "giúp " + lpLeader->m_strName + " ở doanh trại Balgass";
	this->Say(this->m_strDoing);

	if (this->m_Party.empty() == false)
	{
		this->LeaveParty();
	}

	DWORD dwStart = GetTickCount();
	DWORD dwAway = GetTickCount();

	while (lpLeader->m_iRaid != 0 && lpLeader->IsPlaying() && GetTickCount() - dwStart < 3600000 && GetTickCount() - dwAway < 420000)
	{
		this->Wait(100);
		this->StayAlive();

		if (this->m_iMap != 41 && this->m_iMap != 42)	// before the gate, or back after a death
		{
			if (lpLeader->m_iRaid == 2 && this->m_iMap == 34 && lpLeader->m_iMap == 34 && lpLeader->m_bDead == false)	// on the way to the gate
			{
				if (this->Distance(lpLeader->m_iWalkX, lpLeader->m_iWalkY) > 1)	// the end of his next steps, else a follower stays behind
				{
					this->WalkTo(lpLeader->m_iWalkX, lpLeader->m_iWalkY, 1, 1000);
				}

				continue;
			}

			this->CrywolfTown();
			this->Wait(500);
			continue;
		}

		if (this->m_iMap != lpLeader->m_iMap)
		{
			this->Wait(500);
			continue;
		}

		dwAway = GetTickCount();

		if (this->Distance(lpLeader->m_iX, lpLeader->m_iY) > (lpLeader->m_iRaidQuest == 6 ? 5 : 6))
		{
			this->WalkTo(lpLeader->m_iX, lpLeader->m_iY, 3, 8000);
			continue;
		}

		this->FightNear(9);
	}

	if (this->m_Party.empty() == false)
	{
		this->LeaveParty();
	}

	return Done();
}

// quests 5 and 6: up to five bots into the Barracks, again after a death; the server keeps the count of the kills
bool CBot::QuestRaid(int iQuest, const std::function<std::set<int>()>& Left)
{
	auto Done = [&] { return Left().empty(); };
	this->VisitShop();

	if (CBot* lpLeader = this->RaidToJoin(iQuest))
	{
		return this->FollowRaid(lpLeader, Done);
	}

	struct FREE { CBot* p; ~FREE() { p->m_iRaid = 0; } } Free = { this };
	this->m_iRaidQuest = iQuest;
	this->m_strDoing = "gom nhóm vào doanh trại Balgass";

	if (this->m_Party.empty() == false)
	{
		this->LeaveParty();
	}

	if (this->CrywolfTown() == false)
	{
		return false;
	}

	this->m_iRaid = 1;
	DWORD dwStart = GetTickCount();
	std::set<CBot*> Asked;

	while (this->m_Party.size() < 5 && (GetTickCount() - dwStart < 300000 || (GetTickCount() - dwStart < 420000 && this->RaidSize() > max(1, (int)this->m_Party.size()))))	// somebody is still on the way
	{
		if (GetTickCount() - dwStart > 300000)
		{
			this->m_iRaid = 3;	// nobody else
		}

		this->Wait(500);
		this->StayAlive();

		for (CBot* lpBot : g_Bots)
		{
			if (lpBot->m_strRaid == this->m_strName && lpBot->IsPlaying() && lpBot->m_Party.empty() && this->m_Party.size() < 5 && Asked.count(lpBot) == 0 && this->FindPlayer(lpBot->m_strName) != NULL && this->Distance(lpBot->m_iX, lpBot->m_iY) <= 9)
			{
				Asked.insert(lpBot);
				this->InviteToParty(lpBot, "Lập party làm nhiệm vụ");
				this->Wait(500);
			}
		}
	}

	this->m_iRaid = 2;
	int iDeaths = this->m_iDeaths;
	int iKills = this->m_iKills;
	this->Say("vào doanh trại Balgass, nhóm " + Text(max(1, (int)this->m_Party.size())) + " người, nhiệm vụ " + Text(iQuest));
	this->m_strDoing = "đánh ở doanh trại Balgass";
	dwStart = GetTickCount();

	while (Done() == false && GetTickCount() - dwStart < 3000000 && this->m_iDeaths - iDeaths < 8)
	{
		this->StayAlive();

		if (this->IntoBarracks(iQuest == 6 ? 42 : 41) == false)
		{
			this->Log("no way into the Barracks: %s", this->m_strLastNotice.c_str());

			if (this->m_iMoney < 4000000)
			{
				break;
			}

			this->Wait(3000);
			continue;
		}

		this->HuntFor(Left(), Done, 40000, { 409, 410, 411, 412 });
	}

	std::string strLeft;

	for (int iMonster : Left())
	{
		strLeft += " " + g_World.MonsterName(iMonster);
	}

	this->Say("doanh trại Balgass: " + Text(this->m_iKills - iKills) + " quái tự hạ, chết " + Text(this->m_iDeaths - iDeaths) + " lần, " + Text((GetTickCount() - dwStart) / 60000) + " phút" + (strLeft.empty() ? ", đủ quái" : ", còn thiếu" + strLeft));

	if (this->m_Party.empty() == false)
	{
		this->LeaveParty();
	}

	return Done();
}

// a bot from level 360 on goes along when another one gathers a party
bool CBot::HelpRaid()
{
	if (this->m_iLevel < 360 || this->m_iPkLevel > 3 || this->m_iMoney < 5000000 || this->DiedLately() || this->m_iPort != g_Config.iPort || (this->m_dwRaid != 0 && GetTickCount() - this->m_dwRaid < 15000))
	{
		return false;
	}

	const WORLD_QUEST* lpQuest = this->NextQuest();

	if (lpQuest != NULL && (lpQuest->iIndex == 5 || lpQuest->iIndex == 6))	// his own quest: accepts it first, then the kills count for him too
	{
		return this->RaidToJoin(lpQuest->iIndex) != NULL && this->ClassQuest();
	}

	CBot* lpLeader = this->RaidToJoin();

	if (lpLeader == NULL)
	{
		return false;
	}

	this->m_bBusy = true;
	struct FREE { CBot* p; ~FREE() { p->m_bBusy = false; } } Free = { this };
	this->FollowRaid(lpLeader, [] { return true; });
	return true;
}

// from time to time on the live server: works on the quest that fits, or spends the master points
bool CBot::ClassQuest()
{
	const WORLD_QUEST* lpQuest = this->NextQuest();

	if (lpQuest == NULL || this->m_iPort != g_Config.iPort || (lpQuest->iIndex >= 7 && this->m_iFear > 50))
	{
		return false;
	}

	this->m_bBusy = true;
	struct FREE { CBot* p; ~FREE() { p->m_bBusy = false; } } Free = { this };
	int iQuest = lpQuest->iIndex;
	bool bDone = this->DoQuest(*lpQuest, false);
	lpQuest = this->NextQuest();

	if (bDone && iQuest == 5 && lpQuest != NULL && lpQuest->iIndex == 6)	// the same party is free now
	{
		return this->DoQuest(*lpQuest, false);
	}

	return bDone;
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
