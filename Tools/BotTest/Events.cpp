//////////////////////////////////////////////////////////////////////
// Events.cpp
// The events for parties and the instance server on a private server (-lab step 7): Doppelganger, Illusion Temple, Tormented Square Battle,
// Imperial Guardian, Labyrinth of Dimensions, Kanturu. The bots 1..10 are two parties of five, 11..13 and 14..20 go alone.
#include "stdafx.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "Bot.h"

#define MAP_LOREN	79
#define MAP_LOBBY	114

static std::string Text(int iValue) { return std::to_string(iValue); }

static std::string Hex(const std::vector<BYTE>& vtData, size_t iMax = 24)
{
	std::string strHex;

	for (size_t i = 0; i < vtData.size() && i < iMax; i++)
	{
		char szByte[8];
		sprintf_s(szByte, "%02X ", vtData[i]);
		strHex += szByte;
	}

	return strHex;
}

static CBot* BotByNumber(int iNumber)
{
	for (CBot* lpBot : g_Bots)
	{
		if (lpBot->m_iNumber == iNumber)
		{
			return lpBot;
		}
	}

	return NULL;
}

// the bots iFirst .. iFirst + iCount - 1 meet at a place; the first one invites the others
bool CBot::FormParty(int iFirst, int iCount, int iMap, int x, int y, std::vector<BYTE> Ask)
{
	if (Ask.empty() == false)	// the button of the event brings a player to its platform first (gates 697, 698)
	{
		this->SendRaw(Ask.data(), (int)Ask.size(), false);
		this->WaitFor([&] { return this->m_iMap == iMap && this->Distance(x, y) < 14; }, 20000);
		this->Wait(1500);
	}

	int iPlace = this->m_iNumber - iFirst;

	if (this->GoToMapPoint(iMap, x + iPlace % 3, y + iPlace / 3, 1) == false)
	{
		return this->Check("Event: tới điểm hẹn", false, g_World.MapName(iMap) + " (" + Text(x) + "," + Text(y) + "), đang ở " + g_World.MapName(this->m_iMap) + " (" + Text(this->m_iX) + "," + Text(this->m_iY) + ")");
	}

	this->m_bReady = true;

	if (iPlace != 0)
	{
		CBot* lpLeader = BotByNumber(iFirst);
		return this->WaitFor([&] { return (int)this->m_Party.size() >= iCount && lpLeader != NULL && (int)lpLeader->m_Party.size() >= iCount; }, 150000);
	}

	for (int i = 1; i < iCount; i++)
	{
		CBot* lpOther = BotByNumber(iFirst + i);

		if (lpOther == NULL || this->WaitFor([&] { return lpOther->m_bReady && this->FindPlayer(lpOther->m_strName) != NULL; }, 90000) == false)
		{
			return this->Check("Event: lập tổ đội", false, "không thấy bot số " + Text(iFirst + i));
		}

		if (std::find(this->m_Party.begin(), this->m_Party.end(), lpOther->m_strName) == this->m_Party.end())
		{
			this->InviteToParty(lpOther, "Event: lập tổ đội");
			this->Wait(500);
		}
	}

	return this->Check("Event: tổ đội đủ người", (int)this->m_Party.size() >= iCount, Text((int)this->m_Party.size()) + "/" + Text(iCount) + " người");
}

// asks the server again and again until the door is open; every member answers the question that follows
bool CBot::EnterTogether(const std::string& strEvent, std::vector<BYTE> Ask, int iHead, int iSub, std::vector<BYTE> Accept, bool bLeader, const std::set<int>& Maps, int iMsec)
{
	DWORD dwStart = GetTickCount();
	DWORD dwAsk = 0;
	int iSeen = this->Count(iHead, iSub);
	int iCode = -1;

	while (GetTickCount() - dwStart < (DWORD)iMsec && Maps.count(this->m_iMap) == 0)
	{
		if (this->m_bDead)
		{
			this->StayAlive();
		}

		if (bLeader && iCode != 0 && GetTickCount() - dwAsk > 6000)
		{
			dwAsk = GetTickCount();
			this->SendRaw(Ask.data(), (int)Ask.size(), false);
		}

		if (this->Count(iHead, iSub) != iSeen)
		{
			iSeen = this->Count(iHead, iSub);
			int iNew = this->Last(iHead, iSub).size() > 4 ? this->Last(iHead, iSub)[4] : -1;

			if (iNew != iCode)
			{
				this->Log("%s answers %d", strEvent.c_str(), iNew);
			}

			iCode = iNew;

			if (iCode == 0 && Accept.empty() == false)
			{
				this->Wait(RandomInt(500, 1500));
				this->SendRaw(Accept.data(), (int)Accept.size(), false);
			}
		}

		this->Wait(100);
	}

	bool bIn = Maps.count(this->m_iMap) != 0;
	return this->Check("Event " + strEvent + ": vào", bIn, (bIn ? "vào " + g_World.MapName(this->m_iMap) : "không vào được, mã cuối " + Text(iCode)) + " sau " + Text((GetTickCount() - dwStart) / 1000) + " giây. " + this->m_strLastNotice);
}

// one stretch towards the nearest part of the map that the bot has not seen yet; false = everything seen
bool CBot::Explore(std::set<int>& Seen)
{
	for (int i = -1; i <= 1; i++)
	{
		for (int j = -1; j <= 1; j++)
		{
			Seen.insert(((this->m_iY + i * 8) / 8) * 32 + (this->m_iX + j * 8) / 8);
		}
	}

	std::vector<bool> Reached(65536, false);
	std::vector<POINT_XY> List = { { this->m_iX, this->m_iY } };
	Reached[this->m_iY * 256 + this->m_iX] = true;

	for (size_t n = 0; n < List.size(); n++)
	{
		POINT_XY Now = List[n];

		if (Seen.count((Now.y / 8) * 32 + Now.x / 8) == 0)
		{
			std::vector<BYTE> Path = g_World.FindPath(this->m_iMap, { this->m_iX, this->m_iY }, Now, 1);
			POINT_XY Next = { this->m_iX, this->m_iY };

			for (int i = 0; i < 8 && i < (int)Path.size(); i++)
			{
				Next.x += g_iDirX[Path[i]];
				Next.y += g_iDirY[Path[i]];
			}

			if (Path.empty() || this->WalkTo(Next.x, Next.y, 0, 5000) == false)
			{
				Seen.insert((Now.y / 8) * 32 + Now.x / 8);
			}

			return true;
		}

		for (int i = 0; i < 8; i++)
		{
			POINT_XY Next = { Now.x + g_iDirX[i], Now.y + g_iDirY[i] };

			if (Next.x > 0 && Next.y > 0 && Next.x < 255 && Next.y < 255 && Reached[Next.y * 256 + Next.x] == false && g_World.IsWalkable(this->m_iMap, Next.x, Next.y))
			{
				Reached[Next.y * 256 + Next.x] = true;
				List.push_back(Next);
			}
		}
	}

	return false;
}

// Imperial Guardian: everything near, the gates of the fortress too (monsters 524..528), then on to the portal of the next zone. A minute
// after the last monster the server ends the event.
void CBot::Fortress(const std::string& strEvent, int iMsec)
{
	DWORD dwStart = GetTickCount();
	int iMap = this->m_iMap;
	std::set<int> Gates;	// already behind the bot
	std::set<int> Seen;	// fields of 8 x 8 tiles
	std::map<int, DWORD> Ignore;

	while (GetTickCount() - dwStart < (DWORD)iMsec && this->m_iMap == iMap)
	{
		this->Wait(20);
		this->StayAlive();
		VIEW_OBJECT* lpTarget = NULL;

		for (auto& Pair : this->m_View)
		{
			VIEW_OBJECT& Object = Pair.second;

			if (Object.bPlayer || Object.bNpc || Object.bDead || Object.iClass == 526 || Object.iClass == 523 || this->Distance(Object.x, Object.y) > 13 || (Ignore.count(Pair.first) && GetTickCount() - Ignore[Pair.first] < 6000))
			{
				continue;
			}

			lpTarget = (lpTarget == NULL || this->Distance(Object.x, Object.y) < this->Distance(lpTarget->x, lpTarget->y)) ? &Object : lpTarget;
		}

		if (lpTarget != NULL)
		{
			int iTarget = lpTarget->iIndex;

			if (this->WalkTo(lpTarget->x, lpTarget->y, 2, 5000) == false)
			{
				Ignore[iTarget] = GetTickCount();
				continue;
			}

			for (int i = 0; i < 60 && this->m_iMap == iMap && this->Find(iTarget) != NULL && this->Find(iTarget)->bDead == false; i++)
			{
				if (this->Distance(this->Find(iTarget)->x, this->Find(iTarget)->y) > 3 || this->Attack(iTarget) == false)
				{
					break;
				}

				this->StayAlive();
			}

			continue;
		}

		const WORLD_GATE* lpGate = NULL;

		for (const WORLD_GATE& Gate : g_World.m_Gates)
		{
			lpGate = (lpGate == NULL && Gate.iMap == iMap && Gates.count(Gate.iIndex) == 0) ? &Gate : lpGate;
		}

		if (lpGate == NULL)	// the last zone: look for the monsters that are left
		{
			if (this->Explore(Seen) == false)
			{
				Seen.clear();
				this->Wait(1000);
			}

			continue;
		}

		POINT_XY Goal = { (lpGate->x1 + lpGate->x2) / 2, (lpGate->y1 + lpGate->y2) / 2 };
		std::vector<BYTE> Path = g_World.FindPath(iMap, { this->m_iX, this->m_iY }, Goal, 1);

		if (Path.empty() == false)
		{
			POINT_XY Next = { this->m_iX, this->m_iY };

			for (int i = 0; i < 7 && i < (int)Path.size(); i++)
			{
				Next.x += g_iDirX[Path[i]];
				Next.y += g_iDirY[Path[i]];
			}

			this->WalkTo(Next.x, Next.y, 0, 5000);
			continue;
		}

		PMSG_TELEPORT Move{};
		Move.MoveNumber = lpGate->iIndex;
		Move.MapX = this->m_iX;
		Move.MapY = this->m_iY;
		int iSets = this->m_iPositionSets;
		int iFromX = this->m_iX, iFromY = this->m_iY;
		this->Send(Move, C2S_TELEPORT, true);	// not encrypted: the server ends the connection
		bool bNext = this->WaitFor([&] { return this->m_iPositionSets != iSets && this->Distance(iFromX, iFromY) > 5; }, 5000);

		if (bNext)
		{
			this->Check("Event " + strEvent + ": sang khu", true, "cổng " + Text(lpGate->iIndex) + ", từ (" + Text(iFromX) + "," + Text(iFromY) + ") tới (" + Text(this->m_iX) + "," + Text(this->m_iY) + ")");
			Gates.insert(lpGate->iIndex);
		}
		else
		{
			this->Log("the portal %d is not open yet: %s", lpGate->iIndex, this->m_strLastNotice.c_str());
			this->Wait(1500);
		}
	}
}

// takes the relic out of a statue of the Illusion Temple (0) or gives it to one (1): ten seconds without a step in between
bool CBot::Relic(VIEW_OBJECT* lpStone, int iAct)
{
	int iClass = lpStone->iClass;
	BYTE btAsk[10] = { 0xC1, 10, 0xBF, 0x6A, (BYTE)(lpStone->iIndex >> 8), (BYTE)lpStone->iIndex, (BYTE)iClass, (BYTE)(iClass >> 8), 0, (BYTE)iAct };

	for (int i = 0; i < 2; i++)
	{
		int iCount = this->Count(0xBF, 0x6A);
		btAsk[8] = (BYTE)i;
		this->SendRaw(btAsk, 10, false);
		bool bAnswer = this->WaitFor([&] { return this->Count(0xBF, 0x6A) != iCount; }, 3000);
		const std::vector<BYTE>& Answer = this->Last(0xBF, 0x6A);

		if (bAnswer == false || Answer.size() < 5 || Answer[4] != 0)
		{
			this->Log("statue %d, act %d, part %d: %s", iClass, iAct, i, bAnswer ? Hex(Answer).c_str() : "no answer");
			return false;
		}

		if (i == 0)
		{
			this->Wait(10400);
		}
	}

	return true;
}

// the leader carries the relics from the Cursed Statue to a free statue, the others fight
void CBot::Temple(int iMsec)
{
	static const int s_iStone[][2] = { { 136, 101 }, { 151, 119 }, { 150, 88 }, { 165, 102 }, { 173, 67 }, { 187, 81 }, { 187, 51 }, { 203, 67 }, { 133, 121 }, { 206, 48 } };
	DWORD dwStart = GetTickCount();
	bool bRunner = (this->m_iNumber - g_Config.iFirst) % 5 == 0;
	std::map<int, DWORD> Tried;
	WORLD_EVENT Event;
	Event.Type = EVENT_TEAMS;
	Event.strName = "Illusion Temple";
	Event.iNpc = Event.iTicket = Event.iOpen = Event.iDuration = 0;

	while (GetTickCount() - dwStart < (DWORD)iMsec && this->m_iMap >= 45 && this->m_iMap <= 49)
	{
		if (bRunner == false || this->m_bDead)
		{
			this->EventHunt(Event, 6000);
			continue;
		}

		this->Wait(100);
		this->StayAlive();
		VIEW_ITEM* lpGround = NULL;

		for (auto& Pair : this->m_Ground)
		{
			lpGround = (Pair.second.iType == ITEMGET(14, 223)) ? &Pair.second : lpGround;
		}

		bool bRelic = this->FindBagItem(ITEMGET(14, 223)) >= 0;

		if (bRelic == false && lpGround != NULL)
		{
			this->WalkTo(lpGround->x, lpGround->y, 1, 8000);
			lpGround->bTried = false;
			this->PickUp();
			this->Wait(500);
			continue;
		}

		int iTo = -1;

		for (int i = 0; i < 10 && bRelic; i++)
		{
			if ((Tried.count(i) == 0 || GetTickCount() - Tried[i] > 30000) && (iTo < 0 || this->Distance(s_iStone[i][0], s_iStone[i][1]) < this->Distance(s_iStone[iTo][0], s_iStone[iTo][1])))
			{
				iTo = i;
			}
		}

		int iX = (iTo < 0) ? 169 : s_iStone[iTo][0];
		int iY = (iTo < 0) ? 85 : s_iStone[iTo][1];

		if (this->WalkTo(iX, iY, 2, 25000) == false)
		{
			this->Wait(1000);
			continue;
		}

		VIEW_OBJECT* lpStone = this->FindNpc(iTo < 0 ? 658 : 659 + iTo);

		if (lpStone == NULL)
		{
			this->Log("no statue %d near (%d,%d)", iTo < 0 ? 658 : 659 + iTo, iX, iY);
			Tried[iTo] = GetTickCount();
			this->EventHunt(Event, 3000);
			continue;
		}

		bool bDone = this->Relic(lpStone, bRelic ? 1 : 0);

		if (bDone || this->m_bDead == false)
		{
			this->Check(bRelic ? "Event Illusion Temple: đặt thánh vật" : "Event Illusion Temple: lấy thánh vật", bDone, "tượng (" + Text(iX) + "," + Text(iY) + "), trả lời " + Hex(this->Last(0xBF, 0x6A)));
		}

		if (bDone == false)
		{
			Tried[iTo] = GetTickCount();
			this->EventHunt(Event, 5000);
		}
	}
}

// plays until the server takes everybody out of the maps of the event
void CBot::PlayEvent(const std::string& strEvent, const std::set<int>& Maps, bool bPlayers, int iMsec)
{
	DWORD dwStart = GetTickCount();
	int iKills = this->m_iKills;
	int iDeaths = this->m_iDeaths;
	int iGifts = (int)this->m_Gifts.size();
	UINT64 i64Exp = this->m_i64Exp;
	WORLD_EVENT Event;
	Event.Type = bPlayers ? EVENT_TEAMS : EVENT_MONSTERS;
	Event.strName = strEvent;
	Event.iNpc = Event.iTicket = Event.iOpen = Event.iDuration = 0;

	if (strEvent == "Doppelganger")	// the third monster in the magic circle ends the event: wait for them six places before it
	{
		int iBest = 999;

		for (auto& Pair : g_World.m_Lanes)
		{
			int iWay = this->Distance(Pair.second.back().x, Pair.second.back().y);

			if (Pair.second.size() > 6 && iWay < iBest)
			{
				iBest = iWay;
				this->m_iHoldX = Pair.second[Pair.second.size() - 7].x;
				this->m_iHoldY = Pair.second[Pair.second.size() - 7].y;
			}
		}
	}

	while (GetTickCount() - dwStart < (DWORD)iMsec && Maps.count(this->m_iMap))
	{
		if (this->m_iMap >= 69 && this->m_iMap <= 72)
		{
			this->Fortress(strEvent, iMsec - (int)(GetTickCount() - dwStart));
		}
		else if (this->m_iMap >= 45 && this->m_iMap <= 49)
		{
			this->Temple(iMsec - (int)(GetTickCount() - dwStart));
		}
		else
		{
			this->EventHunt(Event, 15000);
		}
	}

	bool bOut = Maps.count(this->m_iMap) == 0;
	std::string strGifts;
	this->m_iHoldX = 0;

	this->Wait(3000);

	for (size_t i = iGifts; i < this->m_Gifts.size(); i++)
	{
		strGifts += " " + this->m_Gifts[i] + ";";
	}

	this->Check("Event " + strEvent + ": hết trận", bOut, (bOut ? "được đưa ra " : "vẫn còn trong ") + g_World.MapName(this->m_iMap) + " sau " + Text((GetTickCount() - dwStart) / 1000) + " giây, " + Text(this->m_iKills - iKills) + " quái, chết " +
		Text(this->m_iDeaths - iDeaths) + " lần, exp +" + Num(this->m_i64Exp - i64Exp) + ", quà:" + (strGifts.empty() ? " không" : strGifts));
}

// the elves take the altars of the wolf statue, the others keep the troops of Balgass away
void CBot::Crywolf()
{
	bool bElf = this->m_iWantedClass == 2;

	if (this->GoToMapPoint(34, 121 + this->m_iNumber % 5 - 2, bElf ? 34 : 44, 2) == false)
	{
		this->Check("Event Crywolf: tới thành", false, g_World.MapName(this->m_iMap) + " (" + Text(this->m_iX) + "," + Text(this->m_iY) + ")");
		return;
	}

	DWORD dwStart = GetTickCount();
	int iState = -1;
	int iAltar = 0;
	int iKills = this->m_iKills;
	int iDeaths = this->m_iDeaths;
	std::string strStates;
	WORLD_EVENT Event;
	Event.Type = EVENT_MONSTERS;
	Event.strName = "Crywolf";
	Event.iNpc = Event.iTicket = Event.iOpen = Event.iDuration = 0;

	while (GetTickCount() - dwStart < 900000)
	{
		this->Wait(100);

		if (this->m_bDead)
		{
			this->StayAlive();
		}

		int iNow = this->Last(0x10, 0x00).size() > 5 ? this->Last(0x10, 0x00)[5] : -1;

		if (iNow != iState)
		{
			iState = iNow;
			strStates += " " + Text(iState);
			this->Log("crywolf state %d, 10:00 %s", iState, Hex(this->Last(0x10, 0x00)).c_str());
		}

		if (iState >= 5 || (iState <= 1 && strStates.size() > 5))
		{
			break;
		}

		if (this->m_iMap != 34 || this->Distance(121, 40) > 30)
		{
			this->GoToMapPoint(34, 121 + this->m_iNumber % 5 - 2, bElf ? 34 : 44, 2);
		}

		if (iState != 4 && (bElf == false || iState != 3))	// the contracts are made in stage 3: without one the wolf is lost at once
		{
			continue;
		}

		if (bElf && iAltar == 0)
		{
			for (int iClass = 205; iClass <= 209 && iAltar == 0; iClass++)
			{
				VIEW_OBJECT* lpAltar = this->FindNpc(iClass);

				if (lpAltar == NULL || this->WalkTo(lpAltar->x, lpAltar->y, 0, 12000) == false)
				{
					continue;
				}

				BYTE btAsk[6] = { 0xC1, 6, C2S_CRYWOLF, C2S_CRYWOLF_ALTAR_CONTRACT, (BYTE)(lpAltar->iIndex >> 8), (BYTE)lpAltar->iIndex };
				this->Wait(2500);	// the server wants the elf exactly on the place of the altar
				int iBefore = this->Count(0x10, 0x04);
				this->SendRaw(btAsk, 6, false);
				bool bAnswer = this->Answer(iBefore, 0x10, 4000, 0x04);
				bool bMine = bAnswer && this->Last(0x10, 0x04)[4] == 1;
				iAltar = bMine ? iClass : 0;
				this->Log("altar %d: %s", iClass, Hex(this->Last(0x10, 0x04)).c_str());
			}

			this->Check("Event Crywolf: nhận bàn thờ", iAltar != 0, "bàn thờ " + Text(iAltar) + ", level " + Text(this->m_iLevel));
			iAltar = iAltar ? iAltar : -1;
		}
		else if (bElf == false)
		{
			this->EventHunt(Event, 8000);
		}
	}

	this->Wait(8000);
	this->Check("Event Crywolf: hết trận", iState >= 5 || strStates.size() > 8, "các bước" + strStates + ", " + Text(this->m_iKills - iKills) + " quái, chết " + Text(this->m_iDeaths - iDeaths) + " lần, tượng 10:03 " + Hex(this->Last(0x10, 0x03)) + ", hạng 10:07 " +
		Hex(this->Last(0x10, 0x07)));
}

// Arca Battle and Acheron: one of the three towers has the monsters, the first with something to fight is the place to stay
void CBot::GoToTower()
{
	static const int s_iTower[3][3] = { { 92, 89, 41 }, { 92, 188, 101 }, { 96, 162, 54 } };

	DWORD dwStart = GetTickCount();
	int iMap = this->m_iMap;

	for (int i = 0; GetTickCount() - dwStart < 150000; i++)	// the towers stand when the fight begins
	{
		const int* lpTower = s_iTower[i % 3];

		if (this->m_iMap != iMap && this->m_iMap != 92 && this->m_iMap != 96)
		{
			return;
		}

		if (this->GmMove(lpTower[0], lpTower[1] - 2 + this->m_iNumber % 5, lpTower[2] + 3 + this->m_iNumber % 2) == false)
		{
			continue;
		}

		this->Wait(2500);
		this->m_iHoldX = lpTower[1];
		this->m_iHoldY = lpTower[2] + 2;

		for (auto& Pair : this->m_View)
		{
			if (Pair.second.bPlayer == false && Pair.second.bNpc == false && Pair.second.bDead == false)
			{
				this->Log("tower at (%d,%d) of map %d", lpTower[1], lpTower[2], lpTower[0]);
				return;
			}
		}
	}
}

// two guilds of ten (made in the database of the private server): the masters enter their guild, then every member, then the battle
void CBot::Arca()
{
	int iFirst = g_Config.iFirst + (this->m_iNumber - g_Config.iFirst < 10 ? 0 : 10);
	bool bMaster = this->m_iNumber == iFirst;
	static const std::set<int> s_Maps = { 92, 96 };

	for (int i = iFirst; i < iFirst + 10; i++)
	{
		CBot* lpOther = BotByNumber(i);

		if (lpOther != NULL)
		{
			this->m_Friends.insert(lpOther->m_strName);
		}
	}

	if (this->GoToMapPoint(0, 130 + this->m_iNumber % 10, 125 + this->m_iNumber / 10, 2) == false)
	{
		return;
	}

	if (bMaster)	// the guild needs a place among the six with the most Signs of Lord, before the registration opens
	{
		int iBefore = this->Count(0xF8, 0x44);
		BYTE btAsk[4] = { 0xC1, 4, C2S_GENS_ARCA, 0x43 };
		this->ClearBag();
		ITEM_WISH Wish;
		Wish.iType = ITEMGET(14, 21);
		Wish.iLevel = 3;
		Wish.iCount = 20;
		bool bItem = this->MakeItem(Wish);
		this->SendRaw(btAsk, 4, false);
		bool bWindow = this->Answer(iBefore, 0xF8, 20000, 0x44);
		int iResult = -1;

		if (bItem && bWindow && this->MoveToBox(this->FindBagItem(Wish.iType)))
		{
			PMSG_CHAOSMIX Msg{};
			Msg.MixID = 55;
			Msg.MixCount = 1;
			iBefore = this->Count(S2C_CHAOS_MIX_RESULT);
			this->Send(Msg, C2S_CHAOS_MIX);
			iResult = this->Answer(iBefore, S2C_CHAOS_MIX_RESULT, 6000) ? this->Last(S2C_CHAOS_MIX_RESULT)[3] : -1;
			this->m_Box.clear();
		}

		this->CloseGoblin(false);
		iBefore = this->Count(0xF8, 0x46);
		btAsk[3] = 0x45;
		this->SendRaw(btAsk, 4, false);
		bool bRank = this->Answer(iBefore, 0xF8, 20000, 0x46);
		this->Check("Event Arca: đăng ký dấu", iResult >= 0 && bRank, std::string(bItem ? "" : "không tạo được dấu, ") + "cửa sổ " + (bWindow ? "mở" : "không mở") + ", kết quả " + Text(iResult) + ", hạng " + (bRank ? Hex(this->Last(0xF8, 0x46), 24) : "không có") + ". " + this->m_strLastNotice);
	}

	int iSub = bMaster ? 0x30 : 0x32;
	DWORD dwStart = GetTickCount();
	int iCode = -1;

	while (iCode != 0 && GetTickCount() - dwStart < 420000)
	{
		BYTE btJoin[4] = { 0xC1, 4, C2S_GENS_ARCA, (BYTE)iSub };
		int iBefore = this->Count(0xF8, iSub + 1);
		this->SendRaw(btJoin, 4, false);
		int iNew = this->Answer(iBefore, 0xF8, 4000, iSub + 1) ? this->Last(0xF8, iSub + 1)[4] : -1;

		if (iNew != iCode)
		{
			this->Log("arca: registration answers %d", iNew);
			iCode = (bMaster ? iNew == 4 : iNew == 8) ? 0 : iNew;	// registered already
		}

		if (iCode != 0)
		{
			this->Wait(6000);
		}
	}

	if (this->Check(bMaster ? "Event Arca: guild đăng ký" : "Event Arca: thành viên đăng ký", iCode == 0, "mã " + Text(iCode) + " sau " + Text((GetTickCount() - dwStart) / 1000) + " giây. " + this->m_strLastNotice) == false)
	{
		return;
	}

	if (this->EnterTogether("Arca", { 0xC1, 5, C2S_GENS_ARCA, 0x34, 0 }, 0xF8, 0x35, { 0xC1, 5, C2S_GENS_ARCA, 0x34, 1 }, true, s_Maps, 600000))
	{
		this->GoToTower();
		this->PlayEvent("Arca", s_Maps, true, 600000);
	}
}

// "/move <name> <map> <x> <y>" of a Game Master
bool CBot::GmMove(int iMap, int x, int y)
{
	for (int i = 0; i < 3; i++)
	{
		this->Chat("/move " + this->m_strName + " " + Text(iMap) + " " + Text(x) + " " + Text(y));

		if (this->WaitFor([&] { return this->m_iMap == iMap && this->Distance(x, y) <= 4; }, 6000))
		{
			this->Wait(1200);
			return true;
		}
	}

	return false;
}

// the farm spots of MonsterSpawn.xml: each bot takes a share, moves there and counts what the client would see
void CBot::SpotLab()
{
	std::vector<WORLD_SPAWN> Spots = g_World.m_FarmSpots;
	std::stable_sort(Spots.begin(), Spots.end(), [](const WORLD_SPAWN& a, const WORLD_SPAWN& b) { return a.iMap < b.iMap; });
	int iBots = (int)g_Bots.size();
	int iMe = this->m_iNumber - g_Config.iFirst;
	bool bHere = this->m_iMap == 147;	// "/move" refuses this map: the test puts the characters on its spots, each counts where it stands

	for (int i = (int)Spots.size() * iMe / iBots; i < (int)Spots.size() * (iMe + 1) / iBots || bHere; i++)
	{
		if (bHere)
		{
			i = 0;

			for (int n = 1; n < (int)Spots.size(); n++)
			{
				auto Way = [&](const WORLD_SPAWN& Place) { return Place.iMap == 147 ? this->Distance(Place.x1 + 3, Place.y1 + 3) : 1000; };
				i = (Way(Spots[n]) < Way(Spots[i])) ? n : i;
			}
		}

		const WORLD_SPAWN& Spot = Spots[i];
		int x = (Spot.iGroup == 1) ? Spot.x1 : Spot.x1 + 3;
		int y = (Spot.iGroup == 1) ? Spot.y1 : Spot.y1 + 3;
		int iSame = 0, iAll = 0;
		bool bThere = false;

		for (int n = 0; n < 4 && iSame < Spot.iGroup; n++)	// some may be dead or on their way, and the bot dies on the high maps
		{
			this->StayAlive();
			bThere = (bHere ? this->m_iMap == 147 && this->Distance(x, y) <= 4 : this->GmMove(Spot.iMap, x, y)) || bThere;
			this->WaitFor([&] { return this->m_bDead; }, 1500);
			int iNow = 0, iNear = 0;

			for (auto& Pair : this->m_View)
			{
				VIEW_OBJECT& Object = Pair.second;

				if (Object.bPlayer || Object.bNpc || Object.bDead || max(abs(Object.x - x), abs(Object.y - y)) > 9)
				{
					continue;
				}

				iNear++;
				iNow += (Object.iClass == Spot.iMonster && (Spot.iElement == 0 || Object.iElement == Spot.iElement)) ? 1 : 0;
			}

			iSame = max(iSame, iNow);
			iAll = max(iAll, iNear);
		}

		this->Check(Spot.iGroup == 1 ? "Spot: quái lẻ Kardamahal" : "Spot: đủ quái", bThere && iSame >= Spot.iGroup, g_World.MapName(Spot.iMap) + " (" + Text(Spot.iMap) + "): " + g_World.MonsterName(Spot.iMonster) +
			" (" + Text(x) + "," + Text(y) + ") nguyên tố " + Text(Spot.iElement) + ": thấy " + Text(iSame) + "/" + Text(Spot.iGroup) + ", mọi loại " + Text(iAll) + (bThere ? "" : ", không tới được"));

		if (bHere)
		{
			break;
		}
	}
}

// the siege of a castle without a lord: registration, marks, the four Guardian Statues, both switches, the crown, then the work of the lord.
// The cycle of the private server runs in minutes; the masters are the first bot of each ten.
void CBot::CastleSiege()
{
	int iMe = this->m_iNumber - g_Config.iFirst + 1;
	int iFirst = g_Config.iFirst + (iMe <= 10 ? 0 : 10);
	int iPlace = this->m_iNumber - iFirst;	// 0 is the master
	bool bMaster = iPlace == 0;
	DWORD dwStart = GetTickCount();

	for (int i = iFirst; i < iFirst + 10; i++)
	{
		CBot* lpOther = BotByNumber(i);

		if (lpOther != NULL)
		{
			this->m_Friends.insert(lpOther->m_strName);
		}
	}

	if (this->WarpTo(34) == false)	// Crywolf: the siege server
	{
		this->Check("Event Công thành: tới server Siege", false, g_World.MapName(this->m_iMap));
		return;
	}

	int iState = -1;

	auto State = [&] {	// 43:05 asks, 95:17 has the stage at 5
		int iBefore = this->Count(0x95, S2C_CS_STATE);
		BYTE btAsk[4] = { 0xC1, 4, C2S_CASTLESIEGE, C2S_CS_STATE };
		this->SendRaw(btAsk, 4, false);
		int iNew = this->Answer(iBefore, 0x95, 3000, S2C_CS_STATE) && this->Last(0x95, S2C_CS_STATE).size() > 5 ? this->Last(0x95, S2C_CS_STATE)[5] : -1;

		if (iNew != iState)
		{
			this->Log("siege stage %d: %s", iNew, Hex(this->Last(0x95, S2C_CS_STATE), 60).c_str());
			iState = iNew;
		}

		return iNew;
	};

	bool bReg = false, bMark = false;

	while (GetTickCount() - dwStart < 900000 && State() < 7)
	{
		if (bMaster && iState == 1 && bReg == false)
		{
			BYTE btReg[4] = { 0xC1, 4, C2S_CASTLESIEGE, C2S_CS_REG_CASTLESIEGE };
			int iBefore = this->Count(0x95, S2C_CS_REG_CASTLESIEGE);
			this->SendRaw(btReg, 4, false);
			this->WaitFor([&] { return this->Count(0x95, S2C_CS_REG_CASTLESIEGE) != iBefore; }, 5000);
			bReg = true;
			this->Check("Event Công thành: guild đăng ký", this->Last(0x95, S2C_CS_REG_CASTLESIEGE).size() > 4 && this->Last(0x95, S2C_CS_REG_CASTLESIEGE)[4] == 1, "trả lời " + Hex(this->Last(0x95, S2C_CS_REG_CASTLESIEGE)));
		}

		if (bMaster && iState == 3 && bMark == false)
		{
			ITEM_WISH Wish;
			Wish.iType = ITEMGET(14, 21);
			Wish.iLevel = 3;
			Wish.iCount = iMe <= 10 ? 5 : 3;
			this->MakeItem(Wish);
			int iPos = this->FindBagItem(ITEMGET(14, 21));
			BYTE btMark[5] = { 0xC1, 5, C2S_CASTLESIEGE, C2S_CS_REG_GUILD_MARK, (BYTE)(iPos - 12) };
			int iBefore = this->Count(0x95, S2C_CS_REG_GUILD_MARK);
			this->Pace();
			this->SendRaw(btMark, 5, false);
			this->WaitFor([&] { return this->Count(0x95, S2C_CS_REG_GUILD_MARK) != iBefore; }, 5000);
			bMark = true;
			this->Check("Event Công thành: nộp ấn", this->Last(0x95, S2C_CS_REG_GUILD_MARK).size() > 4 && this->Last(0x95, S2C_CS_REG_GUILD_MARK)[4] == 1, "trả lời " + Hex(this->Last(0x95, S2C_CS_REG_GUILD_MARK)));
		}

		this->Wait(5000);
	}

	if (this->Check("Event Công thành: khai chiến", iState == 7, "giai đoạn " + Text(iState) + " sau " + Text((GetTickCount() - dwStart) / 1000) + " giây") == false)
	{
		return;
	}

	this->Wait(5000);

	if (iMe <= 10)	// the first guild takes the castle
	{
		static const int s_iStatue[4][2] = { { 94, 225 }, { 94, 180 }, { 82, 128 }, { 107, 128 } };

		if (iPlace >= 3)
		{
			const int* lpStatue = s_iStatue[iPlace % 4];
			bool bThere = this->GmMove(30, lpStatue[0], lpStatue[1]);
			VIEW_OBJECT* lpGoal = NULL;
			bThere = bThere && this->WaitFor([&] { lpGoal = this->FindNpc(283); return lpGoal != NULL; }, 6000);
			int iStatue = lpGoal ? lpGoal->iIndex : -1;

			if (bThere)
			{
				this->WalkTo(lpGoal->x, lpGoal->y, 2, 15000);
			}

			for (int i = 0; i < 200 && iStatue >= 0; i++)
			{
				VIEW_OBJECT* lpNow = this->Find(iStatue);

				if (lpNow == NULL || lpNow->bDead || this->Attack(iStatue) == false)
				{
					break;
				}
			}

			this->Check("Event Công thành: phá tượng", bThere && (this->Find(iStatue) == NULL || this->Find(iStatue)->bDead), "tượng (" + Text(lpStatue[0]) + "," + Text(lpStatue[1]) + ") từ (" + Text(this->m_iX) + "," + Text(this->m_iY) + "). " + this->m_strLastNotice);
		}
		else
		{
			this->Wait(60000);	// the statues first
			static const int s_iGoal[3][3] = { { 216, 176, 209 }, { 217, 167, 197 }, { 218, 184, 197 } };
			const int* lpGoal = s_iGoal[iPlace];
			bool bThere = this->GmMove(30, lpGoal[1], lpGoal[2]) && this->WaitFor([&] { return this->FindNpc(lpGoal[0]) != NULL; }, 6000);
			this->Check("Event Công thành: tới công tắc và vương miện", bThere, g_World.MonsterName(lpGoal[0]) + ", đang ở (" + Text(this->m_iX) + "," + Text(this->m_iY) + ")");

			if (bThere)
			{
				VIEW_OBJECT* lpNpc = this->FindNpc(lpGoal[0]);
				this->WalkTo(lpNpc->x, lpNpc->y, 2, 15000);
				this->Wait(bMaster ? 8000 : 500);

				for (int i = 0; i < 30 && State() == 7; i++)
				{
					this->TalkTo(lpGoal[0]);
					this->Wait(1500);
					std::string strAnswer = "vương miện " + Hex(this->Last(0x95, S2C_CS_ACCESS_CROWN_STATE)) + "công tắc " + Hex(this->Last(0x95, S2C_CS_ACCESS_SWITCH_STATE));

					if (i % 5 == 0)
					{
						this->Log("%s: %s", g_World.MonsterName(lpGoal[0]).c_str(), strAnswer.c_str());
					}

					this->Wait(3000);
				}
			}
		}
	}

	this->WaitFor([&] { this->Wait(4000); return State() != 7; }, 600000);
	this->Wait(6000);
	State();
	this->Check("Event Công thành: hết trận", iState != 7, "giai đoạn " + Text(iState) + ", 95:17 " + Hex(this->Last(0x95, S2C_CS_STATE), 60));

	if (iMe == 1)	// the lord: the tax of the Chaos Goblin, then a gate
	{
		static const struct { const char* szWhat; int iAnswer; BYTE btMsg[24]; } s_Work[] = {
			{ "đổi thuế Goblin 1 %", S2C_CS_TAX_RATE_CHANGE, { 0xC1, 9, C2S_CASTLESIEGE, C2S_CS_TAX_RATE_CHANGE, 1, 0, 0, 0, 1 } },
			{ "xem thuế và ngân khố", S2C_CS_TAX_MONEY_INFO, { 0xC1, 4, C2S_CASTLESIEGE, C2S_CS_TAX_MONEY_INFO } },
		};

		if (this->GoToNpc(223) || this->GmMove(30, 179, 211))
		{
			this->TalkTo(223);
			this->Wait(1000);
		}

		for (auto& Work : s_Work)
		{
			int iBefore = this->Count(0x95, Work.iAnswer);
			this->SendRaw((BYTE*)Work.btMsg, Work.btMsg[1], false);
			this->WaitFor([&] { return this->Count(0x95, Work.iAnswer) != iBefore; }, 4000);
			this->Check("Event Công thành: việc của chủ thành", this->Last(0x95, Work.iAnswer).size() > 4 && this->Last(0x95, Work.iAnswer)[4] == 1, std::string(Work.szWhat) + ": " + Hex(this->Last(0x95, Work.iAnswer), 40));
		}
	}
}

// Kanturu: Moonstone Pendant, the gate of the Relics, Maya and the Nightmare
void CBot::Kanturu()
{
	ITEM_WISH Wish;
	Wish.iType = ITEMGET(13, 38);
	this->MakeItem(Wish);
	this->MoveItem(this->FindBagItem(ITEMGET(13, 38)), 10);

	this->GmMove(38, 141, 188);	// the way on foot is closed for the bots

	if (this->GoToNpc(367) == false)
	{
		this->Check("Event Kanturu: tới cổng", false, "đang ở " + g_World.MapName(this->m_iMap));
		return;
	}

	static const std::set<int> s_Maps = { 39 };
	this->TalkTo(367);
	this->Wait(1500);
	this->Check("Event Kanturu: cổng trả lời", this->Count(0xD1, 0x00) > 0, "D1:00 " + Hex(this->Last(0xD1, 0x00)));

	if (this->EnterTogether("Kanturu", { 0xC1, 4, 0xD1, 0x01 }, 0xD1, 0x01, {}, true, s_Maps, 420000))
	{
		this->PlayEvent("Kanturu", s_Maps, false, 1500000);
	}
}

void CBot::EventLab()
{
	std::string strWeapon;
	this->m_strDoing = "thử event";
	this->ClearBag();
	this->HoldWeapon(0, strWeapon);
	this->m_bReady = false;
	int iMe = this->m_iNumber - g_Config.iFirst + 1;	// place among the bots of this run
	auto Want = [&](int iEvent) { return g_Config.Skip.empty() || g_Config.Skip.count(iEvent) != 0; };	// -skip file: here the only events to try

	if (g_Config.Skip.size() == 1 && g_Config.Skip.count(6) != 0)
	{
		this->Kanturu();
		return;
	}

	if (g_Config.Skip.count(7) != 0)	// all bots together, only when it is asked for
	{
		this->Crywolf();
		return;
	}

	if (g_Config.Skip.count(8) != 0)	// Raklion: the eggs, then Selupan
	{
		static const std::set<int> s_Maps = { 58 };
		bool bIn = this->WarpTo(57) && this->WalkTo(171, 24, 1, 300000);	// 200 tiles from the warp
		PMSG_TELEPORT Move{};
		Move.MoveNumber = 290;
		Move.MapX = this->m_iX;
		Move.MapY = this->m_iY;
		this->Send(Move, C2S_TELEPORT, true);	// not encrypted: the server ends the connection
		bIn = bIn && this->WaitFor([&] { return this->m_iMap == 58; }, 8000);

		if (this->Check("Event Raklion: vào hang", bIn, g_World.MapName(this->m_iMap) + " (" + Text(this->m_iX) + "," + Text(this->m_iY) + "). " + this->m_strLastNotice))
		{
			this->PlayEvent("Raklion", s_Maps, false, 420000);
		}

		return;
	}

	if (g_Config.Skip.count(11) != 0)
	{
		this->CastleSiege();
		return;
	}

	if (g_Config.Skip.count(10) != 0)
	{
		this->Arca();
		return;
	}

	if (g_Config.Skip.count(9) != 0)	// Acheron Guardian, on the Arca server
	{
		static const std::set<int> s_Maps = { 91, 92, 95, 96 };

		if (this->GoToMapPoint(0, 135 + this->m_iNumber % 5, 125, 2) && this->EnterTogether("Acheron", { 0xC1, 4, C2S_GENS_ARCA, 0x4B }, 0xF8, 0x4C, {}, true, s_Maps, 600000))
		{
			this->GoToTower();
			this->PlayEvent("Acheron", s_Maps, false, 420000);
		}

		return;
	}

	if (iMe <= 10)
	{
		int iFirst = g_Config.iFirst + (iMe <= 5 ? 0 : 5);
		bool bLeader = this->m_iNumber == iFirst;

		if (Want(1))	// two parties, the platform of Lugard in Loren Market
		{
			static const std::set<int> s_Maps = { 65, 66, 67, 68, 82, 83, 84, 85 };
			std::vector<BYTE> Ask = { 0xC1, 5, 0xBF, 0x0E, 0 };
			this->FormParty(iFirst, 5, MAP_LOREN, iFirst == g_Config.iFirst ? 58 : 64, 234, Ask);
			ITEM_WISH Wish;	// everybody needs the Mirror of Dimensions
			Wish.iType = ITEMGET(14, 111);
			this->MakeItem(Wish);
			Ask[4] = (BYTE)(max(12, this->FindBagItem(Wish.iType)) - 12);

			if (this->EnterTogether("Doppelganger", Ask, 0xBF, 0x0E, {}, bLeader, s_Maps, 400000))
			{
				this->PlayEvent("Doppelganger", s_Maps, false, 900000);
				this->Check("Event Doppelganger: kết quả", this->Count(0xBF, 0x13) > 0, "BF:13 " + Hex(this->Last(0xBF, 0x13)));
			}
		}

		if (Want(2))
		{
			static const std::set<int> s_Maps = { 45, 46, 47, 48, 49 };
			this->m_bReady = false;
			std::vector<BYTE> Ask = { 0xC1, 4, 0xBF, 0x70 };
			this->FormParty(iFirst, 5, MAP_LOREN, iFirst == g_Config.iFirst ? 22 : 27, 235, Ask);
			std::vector<BYTE> Accept = { 0xC1, 5, 0xBF, 0x71, 0 };

			for (int iType : { ITEMGET(13, 2), ITEMGET(13, 3), ITEMGET(13, 37) })	// nobody rides in the temple (answer 17)
			{
				if (this->FindBagItem(iType) >= 0)
				{
					this->Ride(this->FindBagItem(iType), false);
				}
			}


			if (this->EnterTogether("Illusion Temple", Ask, 0xBF, 0x70, Accept, bLeader, s_Maps, 500000))
			{
				this->PlayEvent("Illusion Temple", s_Maps, true, 900000);
				this->Check("Event Illusion Temple: kết quả", this->Count(0xBF, 0x04) > 0, "BF:04 " + Hex(this->Last(0xBF, 0x04), 40));
			}
		}

		if (Want(3))
		{
			static const std::set<int> s_Maps = { 103, 104, 105, 106 };
			this->m_bReady = false;
			this->FormParty(iFirst, 5, MAP_LOREN, iFirst == g_Config.iFirst ? 58 : 64, 234, { 0xC1, 5, 0xBF, 0x0E, 0 });
			int iLevel = this->m_iLevel + this->m_iMasterLevel;
			std::vector<BYTE> Ask = { 0xC1, 8, C2S_DSN, 0x01, (BYTE)(iLevel <= 400 ? 0 : iLevel <= 500 ? 1 : iLevel <= 650 ? 2 : 3), 0, 0, 0 };
			std::vector<BYTE> Accept = { 0xC1, 5, C2S_DSN, 0x02, 0 };

			if (this->EnterTogether("Tormented Square Battle", Ask, 0xDD, 0x01, Accept, bLeader, s_Maps, 500000))
			{
				this->PlayEvent("Tormented Square Battle", s_Maps, false, 1200000);
			}
		}

		return;
	}

	if (iMe <= 13 && Want(4))	// alone: Gaion's Order
	{
		static const std::set<int> s_Maps = { 69, 70, 71, 72 };
		BYTE btEnter[5] = { 0xC1, 5, C2S_IMPERIAL_GUARDIAN, 0x01, 1 };
		ITEM_WISH Wish;
		Wish.iType = ITEMGET(14, 102);
		this->MakeItem(Wish);
		this->SendRaw(btEnter, 5, false);	// first to the lobby of the instance server

		if (this->Check("Event Imperial Guardian: tới sảnh", this->WaitFor([&] { return this->m_iMap == MAP_LOBBY; }, 20000), g_World.MapName(this->m_iMap)))
		{
			this->Wait(4000);

			if (this->EnterTogether("Imperial Guardian", std::vector<BYTE>(btEnter, btEnter + 5), 0x3A, 0x06, {}, true, s_Maps, 60000))
			{
				this->PlayEvent("Imperial Guardian", s_Maps, false, 1500000);
			}
			else
			{
				this->Log("last 3A:06 %s", Hex(this->Last(0x3A, 0x06)).c_str());
			}
		}
	}
	else if (iMe >= 14 && iMe <= 16 && Want(5))	// alone: Elena's Letter
	{
		ITEM_WISH Wish;
		Wish.iType = ITEMGET(14, 430);
		this->MakeItem(Wish);
		BYTE btAsk[6] = { 0xC1, 6, C2S_LABYRINTH, 0x00, 1, 0 };
		this->SendRaw(btAsk, 6, false);

		if (this->Check("Event Labyrinth: tới sảnh", this->WaitFor([&] { return this->m_iMap == MAP_LOBBY; }, 20000), g_World.MapName(this->m_iMap)) == false)
		{
			return;
		}

		this->Wait(4000);
		int iBefore = this->Count(0x77, 0x00);
		this->SendRaw(btAsk, 6, false);
		bool bAnswer = this->Answer(iBefore, 0x77, 8000, 0x00);
		bool bOpen = bAnswer && this->Last(0x77, 0x00).size() > 5 && this->Last(0x77, 0x00)[4] == 1;

		if (this->Check("Event Labyrinth: hỏi vào", bOpen, "trả lời " + Hex(this->Last(0x77, 0x00))) == false)
		{
			return;
		}

		btAsk[3] = 0x01;
		this->SendRaw(btAsk, 6, false);
		bool bIn = this->WaitFor([&] { return this->m_iMap != MAP_LOBBY; }, 15000);
		this->Check("Event Labyrinth: vào", bIn, "bản đồ số " + Text(this->m_iMap) + ", 77:01 " + Hex(this->Last(0x77, 0x01)));
		int iMap = this->m_iMap;
		int iZones = 1;

		for (int i = 0; i < 24 && bIn && this->m_iMap == iMap; i++)
		{
			WORLD_EVENT Event;
			Event.Type = EVENT_MONSTERS;
			Event.strName = "Labyrinth";
			Event.iNpc = Event.iTicket = Event.iOpen = Event.iDuration = 0;
			this->EventHunt(Event, 25000);
			int iSets = this->m_iPositionSets;
			BYTE btGate[5] = { 0xC1, 5, C2S_LABYRINTH, 0x05, (BYTE)(i % 4) };
			this->SendRaw(btGate, 5, false);
			iZones += this->WaitFor([&] { return this->m_iPositionSets != iSets; }, 2500) ? 1 : 0;
		}

		if (bIn && this->m_iMap == iMap)
		{
			BYTE btLeave[4] = { 0xC1, 4, C2S_LABYRINTH, 0x20 };
			this->SendRaw(btLeave, 4, false);
			bool bButton = this->WaitFor([&] { return this->m_iMap != iMap; }, 10000);	// only after the main missions, before that by warp
			this->Check("Event Labyrinth: rời", bButton || this->WarpTo(0), std::string(bButton ? "bằng nút rời, " : "bằng dịch chuyển, ") + "qua " + Text(iZones) + " khu, ra " + g_World.MapName(this->m_iMap));
		}
		else if (bIn)
		{
			this->Check("Event Labyrinth: rời", true, "đã ra " + g_World.MapName(this->m_iMap) + " sau " + Text(iZones) + " khu");
		}
	}
	else if ((iMe >= 17 || (iMe <= 13 && Want(4) == false)) && Want(6))
	{
		this->Kanturu();
	}
}
