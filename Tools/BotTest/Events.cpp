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
bool CBot::FormParty(int iFirst, int iCount, int iMap, int x, int y)
{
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

	std::set<int> Gates;	// already behind the bot
	int iZones = 1;

	while (GetTickCount() - dwStart < (DWORD)iMsec && Maps.count(this->m_iMap))
	{
		int iBefore = this->m_iKills;
		this->EventHunt(Event, 15000);

		if (this->m_iMap < 69 || this->m_iMap > 72 || this->m_iKills != iBefore)
		{
			continue;
		}

		const WORLD_GATE* lpGate = NULL;	// Imperial Guardian: nothing left here, on to the next zone

		for (const WORLD_GATE& Gate : g_World.m_Gates)
		{
			lpGate = (lpGate == NULL && Gate.iMap == this->m_iMap && Gates.count(Gate.iIndex) == 0) ? &Gate : lpGate;
		}

		if (lpGate == NULL)
		{
			continue;
		}

		int iFromX = this->m_iX, iFromY = this->m_iY;

		if (this->WalkTo((lpGate->x1 + lpGate->x2) / 2, (lpGate->y1 + lpGate->y2) / 2, 1, 40000) == false)
		{
			this->Log("the way to the gate %d is closed at (%d,%d)", lpGate->iIndex, this->m_iX, this->m_iY);
			continue;
		}

		PMSG_TELEPORT Move{};
		Move.MoveNumber = lpGate->iIndex;
		Move.MapX = this->m_iX;
		Move.MapY = this->m_iY;
		int iSets = this->m_iPositionSets;
		this->Send(Move, C2S_TELEPORT);
		bool bNext = this->WaitFor([&] { return this->m_iPositionSets != iSets; }, 6000);
		this->Check("Event " + strEvent + ": sang khu", bNext, "cổng " + Text(lpGate->iIndex) + ", từ (" + Text(iFromX) + "," + Text(iFromY) + ") tới (" + Text(this->m_iX) + "," + Text(this->m_iY) + "). " + this->m_strLastNotice);

		if (bNext)
		{
			Gates.insert(lpGate->iIndex);
			iZones++;
		}
	}

	bool bOut = Maps.count(this->m_iMap) == 0;
	std::string strGifts;

	this->Wait(3000);

	for (size_t i = iGifts; i < this->m_Gifts.size(); i++)
	{
		strGifts += " " + this->m_Gifts[i] + ";";
	}

	this->Check("Event " + strEvent + ": hết trận", bOut, (bOut ? "được đưa ra " : "vẫn còn trong ") + g_World.MapName(this->m_iMap) + " sau " + Text((GetTickCount() - dwStart) / 1000) + " giây, " + Text(this->m_iKills - iKills) + " quái, chết " +
		Text(this->m_iDeaths - iDeaths) + " lần, exp +" + Num(this->m_i64Exp - i64Exp) + ", quà:" + (strGifts.empty() ? " không" : strGifts));
}

void CBot::EventLab()
{
	std::string strWeapon;
	this->m_strDoing = "thử event";
	this->ClearBag();
	this->HoldWeapon(0, strWeapon);
	this->m_bReady = false;
	auto Want = [&](int iEvent) { return g_Config.Skip.empty() || g_Config.Skip.count(iEvent) != 0; };	// -skip file: here the only events to try

	if (this->m_iNumber <= 10)
	{
		int iFirst = (this->m_iNumber <= 5) ? 1 : 6;
		bool bLeader = this->m_iNumber == iFirst;

		if (Want(1))	// two parties, the platform of Lugard in Loren Market
		{
			static const std::set<int> s_Maps = { 65, 66, 67, 68 };
			this->FormParty(iFirst, 5, MAP_LOREN, iFirst == 1 ? 58 : 64, 238);
			std::vector<BYTE> Ask = { 0xC1, 5, 0xBF, 0x0E, 0 };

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
			this->FormParty(iFirst, 5, MAP_LOREN, iFirst == 1 ? 22 : 28, 236);
			std::vector<BYTE> Ask = { 0xC1, 4, 0xBF, 0x70 };
			std::vector<BYTE> Accept = { 0xC1, 5, 0xBF, 0x71, 0 };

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
			this->FormParty(iFirst, 5, MAP_LOREN, iFirst == 1 ? 58 : 64, 238);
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

	if (this->m_iNumber <= 13 && Want(4))	// alone: Gaion's Order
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
	else if (this->m_iNumber >= 14 && this->m_iNumber <= 16 && Want(5))	// alone: Elena's Letter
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
			this->Check("Event Labyrinth: rời", this->WaitFor([&] { return this->m_iMap != iMap; }, 10000), "qua " + Text(iZones) + " khu, ra " + g_World.MapName(this->m_iMap));
		}
		else if (bIn)
		{
			this->Check("Event Labyrinth: rời", true, "đã ra " + g_World.MapName(this->m_iMap) + " sau " + Text(iZones) + " khu");
		}
	}
	else if (this->m_iNumber >= 17 && this->m_iNumber <= 26 && Want(6))	// Kanturu: Moonstone Pendant, the gate of the Relics
	{
		ITEM_WISH Wish;
		Wish.iType = ITEMGET(13, 38);
		this->MakeItem(Wish);
		this->MoveItem(this->FindBagItem(ITEMGET(13, 38)), 10);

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
}
