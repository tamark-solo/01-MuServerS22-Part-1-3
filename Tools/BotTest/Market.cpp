//////////////////////////////////////////////////////////////////////
// Market.cpp
// Moss the gambler, the personal store with its Gremory Case, and the bosses.
#include "stdafx.h"
#include <deque>
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "PersonalStore.h"
#include "Bot.h"

#define MOSS_NPC			492
#define S2C_MOSS			0x70
#define S2C_MOSS_REFUSED	0x11	// also the list of the open sections
#define S2C_MOSS_ITEM		0x12
#define S2C_CASE			0x4F
#define STORE_COIN_ZEN		ITEMGET(14, 15)

static std::string Text(int iValue) { return std::to_string(iValue); }

// ---------------------------------------------------------------- Moss

// the window is open
bool CBot::GambleMoss(const WORLD_MOSS& Section)
{
	std::string strText = Section.strName + " (rương " + Text(Section.iId) + ")";
	std::map<int, int> Had;

	for (auto& Cost : Section.Cost)
	{
		Had[Cost.first] = this->CountItem(Cost.first);
	}

	int iMoney = this->m_iMoney;
	int iItems = this->Count(S2C_MOSS, S2C_MOSS_ITEM);
	int iRefused = this->Count(S2C_MOSS, S2C_MOSS_REFUSED);
	size_t iBag = this->m_Bag.size();
	BYTE btGet[5] = { 0xC1, 5, C2S_ITEM_EXCHANGE, 0x10, (BYTE)Section.iId };
	this->SendRaw(btGet, 5, false);
	bool bAnswer = this->WaitFor([&] { return this->Count(S2C_MOSS, S2C_MOSS_ITEM) != iItems || this->Count(S2C_MOSS, S2C_MOSS_REFUSED) != iRefused; }, 5000);
	this->Wait(650);	// 500 ms between two draws

	if (bAnswer == false || this->Count(S2C_MOSS, S2C_MOSS_ITEM) == iItems)
	{
		return this->Check("Quay Moss", false, strText + (bAnswer ? ": bị từ chối" : ": server im lặng") + ", zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + ". " + this->m_strLastNotice);
	}

	const std::vector<BYTE>& vtItem = this->Last(S2C_MOSS, S2C_MOSS_ITEM);
	int iType = ItemType(&vtItem[4]);
	std::string strWrong;

	if (iType == 0 && vtItem[6] == 0)
	{
		strWrong += " món quay được không vào túi;";
	}
	else if (Section.Rewards.count(iType) == 0)
	{
		strWrong += " món này không có trong MiracleBoxShop.xml;";
	}
	else if (this->m_Bag.size() <= iBag && this->CountItem(iType) == 0 && g_World.m_Items[iType].iKindA != 7 && g_World.m_Items[iType].iKindA != 12)	// other inventories for events and muuns
	{
		strWrong += " báo có món nhưng túi không thấy;";
	}

	if (iMoney - this->m_iMoney != Section.iZen)
	{
		strWrong += " zen mất " + Num(iMoney - this->m_iMoney) + ", giá là " + Num(Section.iZen) + ";";
	}

	for (auto& Cost : Section.Cost)
	{
		int iGone = Had[Cost.first] - this->CountItem(Cost.first);

		if (iGone != Cost.second && iType != Cost.first)
		{
			strWrong += " " + g_World.ItemName(Cost.first) + " mất " + Text(iGone) + ", giá là " + Text(Cost.second) + ";";
		}
	}

	return this->Check("Quay Moss", strWrong.empty(), strText + " ra " + g_World.ItemName(iType) + " +" + Text((vtItem[5] >> 3) & 15) + ((vtItem[7] & 0x3F) ? " exc" : "") + (strWrong.empty() ? "" : ". SAI:" + strWrong));
}

static bool OpenMoss(CBot* p)
{
	const WORLD_SPAWN* lpPlace = NULL;

	for (const WORLD_SPAWN& Place : g_World.m_NpcPlaces)
	{
		lpPlace = (Place.iMonster == MOSS_NPC) ? &Place : lpPlace;
	}

	if (lpPlace == NULL || p->GoToMapPoint(lpPlace->iMap, lpPlace->x1, lpPlace->y1, 3) == false)
	{
		return false;
	}

	p->Wait(1000);
	VIEW_OBJECT* lpNpc = p->FindNpc(MOSS_NPC);

	if (lpNpc == NULL)
	{
		return p->Check("Mở Moss", false, "Không thấy Moss ở " + g_World.MapName(lpPlace->iMap) + " (" + Text(lpPlace->x1) + "," + Text(lpPlace->y1) + ")");
	}

	PMSG_TALKREQUEST Msg{};
	Msg.NumberH = lpNpc->iIndex >> 8;
	Msg.NumberL = lpNpc->iIndex & 0xFF;
	int iLists = p->Count(S2C_MOSS, S2C_MOSS_REFUSED);
	p->Send(Msg, C2S_NPC_TALK, true);
	bool bOpen = p->Answer(iLists, S2C_MOSS, 4000, S2C_MOSS_REFUSED);
	int iOpen = 0;

	if (bOpen)
	{
		const std::vector<BYTE>& vtList = p->Last(S2C_MOSS, S2C_MOSS_REFUSED);
		iOpen = vtList[4];
	}

	p->Check("Mở Moss", bOpen && iOpen == (int)g_World.m_Moss.size(), bOpen ? Text(iOpen) + " rương mở, file có " + Text((int)g_World.m_Moss.size()) : "Moss không trả lời");
	p->Wait(600);
	return bOpen;
}

// a player with money: three boxes for zen, or for the jewels in the bag
void CBot::Moss()
{
	if (this->m_iLevel < 10 || this->m_iMoney < 60000000 || this->m_Bag.size() > 40 || g_World.m_Moss.empty())
	{
		return;
	}

	this->m_strDoing = "quay Moss";

	if (OpenMoss(this) == false)
	{
		return;
	}

	int iDone = 0;
	int iLarge = 0;	// something of 2 x 4 cells: the server wants that much room for every box

	for (auto& Pair : g_World.m_Items)
	{
		iLarge = (Pair.second.iWidth == 2 && Pair.second.iHeight == 4) ? Pair.first : iLarge;
	}

	for (int i = 0; i < 12 && iDone < 3 && this->m_iMoney > 40000000 && this->FindFreePlace(iLarge) >= 0; i++)
	{
		const WORLD_MOSS& Section = g_World.m_Moss[RandomInt(0, (int)g_World.m_Moss.size() - 1)];
		bool bPay = true;

		for (auto& Cost : Section.Cost)
		{
			bPay = bPay && this->CountItem(Cost.first) >= Cost.second;
		}

		if (bPay)
		{
			this->GambleMoss(Section);
			iDone++;
			this->Wait(RandomInt(800, 2500));
		}
	}

	this->CloseWindow();
	this->Say("quay Moss " + Text(iDone) + " lần, còn " + Num(this->m_iMoney) + " zen");
}

// every box, thirty times by all bots together, and what must be refused
void CBot::MossLab()
{
	this->m_strDoing = "thử mọi rương Moss";
	this->ClearBag();

	for (const WORLD_MOSS& Section : g_World.m_Moss)
	{
		for (auto& Cost : Section.Cost)
		{
			this->Ensure(Cost.first, 0, max(6, Cost.second * 2), false);
		}
	}

	if (OpenMoss(this) == false)
	{
		return;
	}

	// a box that is not in the list, and one that cannot be paid
	int iMoney = this->m_iMoney;
	int iItems = this->Count(S2C_MOSS, S2C_MOSS_ITEM);
	BYTE btGet[5] = { 0xC1, 5, C2S_ITEM_EXCHANGE, 0x10, 24 };
	this->SendRaw(btGet, 5, false);
	this->Wait(1500);
	this->Check("Moss chặn rương không mở", this->m_iMoney == iMoney && this->Count(S2C_MOSS, S2C_MOSS_ITEM) == iItems, "Xin rương 24: zen " + Num(iMoney) + " -> " + Num(this->m_iMoney));

	for (const WORLD_MOSS& Section : g_World.m_Moss)
	{
		for (int i = 0; i < 2; i++)
		{
			bool bPay = this->m_iMoney >= Section.iZen;

			for (auto& Cost : Section.Cost)
			{
				bPay = bPay && this->CountItem(Cost.first) >= Cost.second;
			}

			if (bPay && this->m_Bag.size() < 48)
			{
				this->GambleMoss(Section);
			}
		}
	}

	this->CloseWindow();
	this->Relog();
	this->ClearBag();
}

// ---------------------------------------------------------------- Gremory Case

// takes everything out; the number of things that came into the bag
int CBot::CollectCase(const std::string& strWhat)
{
	std::vector<CASE_ITEM> Case = this->m_Case;
	int iTaken = 0;

	for (const CASE_ITEM& Item : Case)
	{
		if (iTaken >= 12 || (Item.iType != STORE_COIN_ZEN && this->FindFreePlace(Item.iType) < 0))
		{
			break;
		}

		struct { PBMSG_HEAD2 h; WORD wItemCode; BYTE btPad[2]; DWORD dwSerial; DWORD dwRecvDate; } Msg{};
		static_assert(sizeof(Msg) == 16, "Gremory Case request size");
		Msg.wItemCode = Item.iType;
		Msg.dwSerial = Item.dwSerial;
		Msg.dwRecvDate = Item.dwDate;
		int iBefore = this->Count(S2C_CASE, 0x02);
		int iMoney = this->m_iMoney;
		int iHad = this->CountItem(Item.iType);
		this->SendSub(Msg, C2S_GREMORY_CASE, C2S_GREMORYCASE_GET_ITEM);
		bool bAnswer = this->Answer(iBefore, S2C_CASE, 6000, 0x02);
		int iResult = bAnswer ? this->Last(S2C_CASE, 0x02)[4] : -1;
		this->Wait(400);
		bool bGot = (Item.iType == STORE_COIN_ZEN) ? this->m_iMoney > iMoney : this->CountItem(Item.iType) > iHad;

		if (iResult == 4)	// the server wants more room than the piece itself needs
		{
			this->Log("no room in the bag for %s", g_World.ItemName(Item.iType).c_str());
			break;
		}

		if (this->Check("Lấy đồ trong Gremory Case", iResult == 0 && bGot, strWhat + ": " + (Item.iType == STORE_COIN_ZEN ? "zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) : g_World.ItemName(Item.iType)) + ", kết quả " + Text(iResult) +
			(bGot ? "" : ", túi không có thêm")))
		{
			iTaken++;

			for (size_t i = 0; i < this->m_Case.size(); i++)
			{
				if (this->m_Case[i].dwSerial == Item.dwSerial && this->m_Case[i].dwDate == Item.dwDate && this->m_Case[i].iType == Item.iType)
				{
					this->m_Case.erase(this->m_Case.begin() + i);
					break;
				}
			}
		}
		else
		{
			break;
		}

		this->Wait(RandomInt(300, 800));
	}

	return iTaken;
}

// ---------------------------------------------------------------- personal store

template <class T> static void SendStore(CBot* p, T& Msg, BYTE btSub)
{
	BYTE* lpMsg = (BYTE*)&Msg;
	lpMsg[0] = 0xC1;
	lpMsg[1] = sizeof(Msg);
	lpMsg[2] = C2S_PERSONAL_STORE;
	lpMsg[3] = btSub;
	p->SendRaw(lpMsg, sizeof(Msg), false);
}

static bool AskStore(CBot* p, BYTE btSub, int iAnswer)
{
	BYTE btMsg[4] = { 0xC1, 4, C2S_PERSONAL_STORE, btSub };
	int iBefore = p->Count(S2C_PERSONAL_STORE, iAnswer);
	p->SendRaw(btMsg, 4, false);
	return p->Answer(iBefore, S2C_PERSONAL_STORE, 6000, iAnswer);
}

static bool SetStore(CBot* p, int iType, const std::string& strTitle)
{
	PMSG_REQ_PSTORE_STATE Msg{};
	Msg.btType = iType;
	strncpy(Msg.szTitle, strTitle.c_str(), MAX_PSTORE_TITLE - 1);
	int iBefore = p->Count(S2C_PERSONAL_STORE, 0x0A);
	SendStore(p, Msg, 0x0A);
	return p->Answer(iBefore, S2C_PERSONAL_STORE, 6000, 0x0A) && p->Last(S2C_PERSONAL_STORE, 0x0A)[9] == 1;
}

// everything that still lies in the own store comes back; the number of offers that did
static int TakeBackOffers(CBot* p, const std::string& strFeature)
{
	if (AskStore(p, 0x06, 0x06) == false)
	{
		return 0;
	}

	std::vector<BYTE> vtList = p->Last(S2C_PERSONAL_STORE, 0x06);
	int iCount = vtList.size() >= 0x3C ? *(int*)&vtList[0x38] : 0;
	int iBack = 0;

	for (int i = 0; i < iCount && 0x3C + i * 29 + 29 <= (int)vtList.size(); i++)
	{
		BYTE btIndex = vtList[0x3C + i * 29];
		PMSG_REQ_PSTORE_OWN_OFFER Own{};
		Own.btOfferIndex = btIndex;
		int iBefore = p->Count(S2C_PERSONAL_STORE, 0x07);
		p->Pace();
		SendStore(p, Own, 0x07);

		if (p->Answer(iBefore, S2C_PERSONAL_STORE, 6000, 0x07) == false)
		{
			p->Check(strFeature, false, "Server không gửi món hàng ở ô " + Text(btIndex));
			continue;
		}

		PMSG_PSTORE_OWN_OFFER Offer;
		std::vector<BYTE> vtOffer = p->Last(S2C_PERSONAL_STORE, 0x07);
		memcpy(&Offer, &vtOffer[0], min(sizeof(Offer), vtOffer.size()));
		PMSG_REQ_PSTORE_WITHDRAW Back{};
		Back.btOfferIndex = btIndex;
		Back.iItemCount = Offer.iCount;
		memcpy(Back.btItemInfo, Offer.btItemInfo, sizeof(Back.btItemInfo));
		Back.iPriceZen = Offer.iPriceZen;
		Back.iPriceBless = Offer.iPriceBless;
		Back.iPriceSoul = Offer.iPriceSoul;
		size_t iCase = p->m_Case.size();
		iBefore = p->Count(S2C_PERSONAL_STORE, 0x09);
		p->Pace();
		SendStore(p, Back, 0x09);
		bool bAnswer = p->Answer(iBefore, S2C_PERSONAL_STORE, 6000, 0x09);
		int iResult = bAnswer ? p->Last(S2C_PERSONAL_STORE, 0x09)[9] : -1;
		bool bCase = p->WaitFor([&] { return p->m_Case.size() > iCase; }, 5000);
		iBack += p->Check(strFeature, iResult == 1 && bCase, g_World.ItemName(ItemType(Offer.btItemInfo[0])) + " ở ô " + Text(btIndex) + ", kết quả " + Text(iResult) + (bCase ? ", về Gremory Case" : ", Gremory Case không có đồ mới")) ? 1 : 0;
		p->Wait(500);
	}

	return iBack;
}

// one bot sells two things, the other one finds the store, buys one and both look into their Gremory Case
void CBot::PersonalStore()
{
	this->m_strDoing = "chợ cá nhân";
	CBot* lpOther = this->Partner(false);

	if (lpOther == NULL || this->m_iLevel < 10 || lpOther->m_iLevel < 10 || lpOther->m_iMoney < 2000000)
	{
		return;
	}

	// something that may be sold: not the box materials of the shop, one piece each
	std::vector<int> Sell;

	for (int iRound = 0; iRound < 2 && Sell.size() < 2; iRound++)
	{
		Sell.clear();

		for (auto& Pair : this->m_Bag)
		{
			std::map<int, WORLD_ITEM>::const_iterator It = g_World.m_Items.find(Pair.second.iType);

			if (Pair.first >= 12 && Pair.first < 76 && It != g_World.m_Items.end() && It->second.bPersonalStore && Pair.second.iType / 512 != 14 && Sell.size() < 2)
			{
				Sell.push_back(Pair.first);
			}
		}

		if (Sell.size() >= 2 || iRound == 1)
		{
			break;
		}

		if (g_Config.bLab)
		{
			for (int i = 0; i < 2; i++)
			{
				ITEM_WISH Wish;
				Wish.iType = ITEMGET(0, 3 + i);
				Wish.iLevel = 5 + i;
				Wish.iLuck = 1;
				Wish.iOption = 2;
				this->MakeItem(Wish);
			}
		}
		else
		{
			this->GoToMapPoint(3, 180, 103, 5);

			for (const WORLD_SHOP& Shop : g_World.m_Shops)
			{
				if (Shop.strFile.find("Tester") != std::string::npos)
				{
					this->BuyFrom(Shop, ITEMGET(12, 15), 0);
					this->BuyFrom(Shop, ITEMGET(13, 14), 0);
				}
			}
		}
	}

	if (Sell.empty())
	{
		return;
	}

	lpOther = this->Partner(false);	// the first choice may be busy by now

	if (lpOther == NULL || lpOther->m_iLevel < 10 || lpOther->m_iMoney < 2000000)
	{
		return;
	}

	SCENE Scene(this, lpOther);

	if (Scene.bReady == false)
	{
		return;
	}

	// the store opens only on the safe tiles
	if (g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY) == false)
	{
		this->GoToMapPoint(3, 178, 106, 4);
	}

	this->CloseWindow();
	this->Wait(600);

	if (TakeBackOffers(this, "Chợ cá nhân: rút hàng") > 0)	// left from another day
	{
		this->CollectCase("hàng cũ");
	}

	int iPrice = RandomInt(3, 12) * 100000;
	int iOffers = 0;

	for (int i = 0; i < (int)Sell.size(); i++)
	{
		int iPos = Sell[i];
		int iType = this->m_Bag[iPos].iType;
		PMSG_REQ_PSTORE_ADD_OFFER Add{};
		Add.btOfferIndex = i;
		Add.iPriceZen = iPrice;
		memset(Add.iItemPos, -1, sizeof(Add.iItemPos));
		Add.iItemPos[0] = iPos;
		int iBefore = this->Count(S2C_PERSONAL_STORE, 0x08);
		SendStore(this, Add, 0x08);
		bool bAnswer = this->Answer(iBefore, S2C_PERSONAL_STORE, 6000, 0x08);
		int iResult = bAnswer ? this->Last(S2C_PERSONAL_STORE, 0x08)[5] : -1;
		this->Wait(500);
		bool bGone = this->m_Bag.count(iPos) == 0;

		if (this->Check("Chợ cá nhân: bày hàng", iResult == 1 && bGone, g_World.ItemName(iType) + " giá " + Num(iPrice) + " zen ở ô " + Text(i) + ", kết quả " + Text(iResult) + (bGone ? "" : ", món đồ vẫn còn trong túi") + (iResult == 1 ? "" : ". " + this->m_strLastNotice)))
		{
			iOffers++;
		}

		this->Wait(400);
	}

	if (iOffers == 0)
	{
		return;
	}

	bool bOpen = SetStore(this, PSTORE_STATE_OPEN, "Shop " + this->m_strName);
	this->Check("Chợ cá nhân: mở cửa hàng", bOpen, "Ở " + g_World.MapName(this->m_iMap) + " (" + Text(this->m_iX) + "," + Text(this->m_iY) + ")" + (bOpen ? "" : ", kết quả " + Text(this->Count(S2C_PERSONAL_STORE, 0x0A) ? this->Last(S2C_PERSONAL_STORE, 0x0A)[9] : -1)));

	if (bOpen)
	{
		// the buyer: list of the stores, the offers of this one, one offer, the purchase
		bool bList = false;

		if (AskStore(lpOther, 0x00, 0x00))
		{
			const std::vector<BYTE>& vtList = lpOther->Last(S2C_PERSONAL_STORE, 0x00);
			std::string strList((const char*)&vtList[0], vtList.size());
			bList = strList.find(this->m_strName) != std::string::npos;
		}

		lpOther->Check("Chợ cá nhân: danh sách cửa hàng", bList, bList ? "Thấy cửa hàng của " + this->m_strName : "Không thấy cửa hàng của " + this->m_strName);
		this->Wait(700);

		PMSG_REQ_PSTORE_SELLER Ask{};
		strncpy(Ask.szSeller, this->m_strName.c_str(), 10);
		int iBefore = lpOther->Count(S2C_PERSONAL_STORE, 0x02);
		SendStore(lpOther, Ask, 0x02);
		bool bOffers = this->WaitFor([&] { return lpOther->Count(S2C_PERSONAL_STORE, 0x02) != iBefore; }, 6000);
		int iCount = bOffers ? ((PMSG_PSTORE_SELLER_OFFERS*)&lpOther->Last(S2C_PERSONAL_STORE, 0x02)[0])->iCount : -1;
		lpOther->Check("Chợ cá nhân: xem hàng", iCount == iOffers, Text(iCount) + " món, người bán bày " + Text(iOffers));
		this->Wait(700);

		Ask.btOfferIndex = 0;
		iBefore = lpOther->Count(S2C_PERSONAL_STORE, 0x04);
		SendStore(lpOther, Ask, 0x04);

		if (this->WaitFor([&] { return lpOther->Count(S2C_PERSONAL_STORE, 0x04) != iBefore; }, 6000))
		{
			PMSG_PSTORE_OFFER Offer;
			std::vector<BYTE> vtOffer = lpOther->Last(S2C_PERSONAL_STORE, 0x04);
			memcpy(&Offer, &vtOffer[0], min(sizeof(Offer), vtOffer.size()));
			int iType = ItemType(Offer.btItemInfo[0]);
			lpOther->Check("Chợ cá nhân: giá hiện đúng", Offer.iPriceZen == iPrice, g_World.ItemName(iType) + " giá " + Num(Offer.iPriceZen) + ", người bán đặt " + Num(iPrice));
			this->Wait(900);

			// first with a wrong price: must not go through
			PMSG_REQ_PSTORE_BUY Buy{};
			strncpy(Buy.szSeller, this->m_strName.c_str(), 10);
			Buy.btOfferIndex = 0;
			Buy.iItemCount = Offer.iCount;
			memcpy(Buy.btItemInfo, Offer.btItemInfo, sizeof(Buy.btItemInfo));
			Buy.iPriceZen = 1;
			int iTheirs = lpOther->m_iMoney;
			size_t iCase = lpOther->m_Case.size();
			iBefore = lpOther->Count(S2C_PERSONAL_STORE, 0x05);
			SendStore(lpOther, Buy, 0x05);
			bool bAnswer = this->WaitFor([&] { return lpOther->Count(S2C_PERSONAL_STORE, 0x05) != iBefore; }, 6000);
			int iResult = bAnswer ? lpOther->Last(S2C_PERSONAL_STORE, 0x05)[9] : -1;
			this->Wait(500);
			lpOther->Check("Chợ cá nhân: chặn giá sai", iResult != 1 && (lpOther->m_iMoney == iTheirs || lpOther->DiedLately()) && lpOther->m_Case.size() == iCase, "Trả 1 zen cho món " + Num(iPrice) + ": kết quả " + Text(iResult));

			Buy.iPriceZen = Offer.iPriceZen;
			iBefore = lpOther->Count(S2C_PERSONAL_STORE, 0x05);
			int iSold = this->Count(S2C_PERSONAL_STORE, 0x0C);
			size_t iMine = this->m_Case.size();
			this->Wait(700);
			SendStore(lpOther, Buy, 0x05);
			bAnswer = this->WaitFor([&] { return lpOther->Count(S2C_PERSONAL_STORE, 0x05) != iBefore; }, 8000);
			iResult = bAnswer ? lpOther->Last(S2C_PERSONAL_STORE, 0x05)[9] : -1;
			bool bCase = this->WaitFor([&] { return lpOther->m_Case.size() > iCase; }, 5000);
			lpOther->Check("Chợ cá nhân: mua", iResult == 1 && bCase && (iTheirs - lpOther->m_iMoney == iPrice || lpOther->DiedLately()), g_World.ItemName(iType) + ", kết quả " + Text(iResult) + ", zen " + Num(iTheirs) + " -> " + Num(lpOther->m_iMoney) +
				(bCase ? ", đồ vào Gremory Case" : ", Gremory Case không có đồ mới"));

			if (iResult == 1)
			{
				bool bPaid = this->WaitFor([&] { return this->Count(S2C_PERSONAL_STORE, 0x0C) != iSold && this->m_Case.size() > iMine; }, 6000);
				this->Check("Chợ cá nhân: người bán được báo", bPaid, bPaid ? "Tiền vào Gremory Case" : "Không có thông báo hoặc không có tiền trong Gremory Case");
				int iMoney = this->m_iMoney;

				if (bPaid)
				{
					this->CollectCase("tiền bán hàng");
					int iWanted = iPrice - iPrice / 100;	// Common.ini ZenTaxRate
					this->Check("Chợ cá nhân: tiền người bán", abs(this->m_iMoney - iMoney - iWanted) <= 1 || this->m_Case.size() > 0, "Giá " + Num(iPrice) + ", nhận " + Num(this->m_iMoney - iMoney) + " (thuế 1 %)");
				}
			}
		}
		else
		{
			lpOther->Check("Chợ cá nhân: xem hàng", false, "Server không gửi chi tiết món hàng");
		}

		this->Wait(600);

		this->Wait(500);
		this->Check("Chợ cá nhân: đóng cửa hàng", SetStore(this, PSTORE_STATE_CLOSE, ""), "Shop " + this->m_strName);
		this->Wait(500);
		int iBack = TakeBackOffers(this, "Chợ cá nhân: rút hàng");	// what was not sold; only from a closed store
		this->Log("%d of %d offers came back", iBack, iOffers);
	}

	this->CollectCase("hàng rút về");

	lpOther->m_strDoing = "nhận hàng mua ở chợ";
	lpOther->m_bHold = false;
	this->Say("bày " + Text(iOffers) + " món ở chợ cá nhân, " + lpOther->m_strName + " mua một món");
}

// private server: every second bot sells, the others wait for a seller
void CBot::StoreLab()
{
	DWORD dwStart = GetTickCount();
	this->m_strDoing = "chờ mua ở chợ";
	this->ClearBag();

	if (this->m_iNumber % 2 == 0)
	{
		struct FREE { CBot* p; ~FREE() { p->m_bHunting = false; } } Free = { this };

		while (GetTickCount() - dwStart < 60000)
		{
			this->m_bHunting = true;
			this->Hold();
			this->Wait(200);

			if (this->m_Case.empty() == false)
			{
				this->CollectCase("đồ mua ở chợ");
			}
		}

		return;
	}

	for (int i = 0; i < 40 && this->Partner(false) == NULL; i++)
	{
		this->Wait(1000);
	}

	this->PersonalStore();
}

// ---------------------------------------------------------------- bosses

bool CBot::InvasionTime() const
{
	SYSTEMTIME t;
	GetLocalTime(&t);
	int iNow = t.wHour * 60 + t.wMinute;

	for (int iStart : g_World.m_Invasions)
	{
		if ((iNow - iStart + 1440) % 1440 < 20)
		{
			return true;
		}
	}

	return false;
}

static bool IsBoss(int iClass)
{
	for (const WORLD_BOSS& Boss : g_World.m_Bosses)
	{
		if (Boss.iMonster == iClass)
		{
			return true;
		}
	}

	return false;
}

// until it is dead; the drops are looked at by the one with the last hit
bool CBot::FightBoss(int iIndex, int iMsec)
{
	VIEW_OBJECT* lpBoss = this->Find(iIndex);

	if (lpBoss == NULL)
	{
		return false;
	}

	std::string strBoss = lpBoss->strName + " level " + Text(lpBoss->iLevel);
	int iClass = lpBoss->iClass;
	int iBossX = lpBoss->x;
	int iBossY = lpBoss->y;
	int iMap = this->m_iMap;
	int iKills = this->m_iKills;
	int iDeaths = this->m_iDeaths;
	UINT64 i64Exp = this->m_i64Exp;
	std::set<int> Before;

	for (auto& Pair : this->m_Ground)
	{
		Before.insert(Pair.first);
	}

	bool bMagic = std::find(this->m_Skills.begin(), this->m_Skills.end(), 17) != this->m_Skills.end();
	DWORD dwStart = GetTickCount();
	int iHits = 0;
	bool bDead = false;

	while (GetTickCount() - dwStart < (DWORD)iMsec && this->m_bDead == false && this->m_iMap == iMap)
	{
		lpBoss = this->Find(iIndex);

		if (lpBoss == NULL || lpBoss->iClass != iClass)
		{
			break;
		}

		if (lpBoss->bDead)
		{
			bDead = true;
			break;
		}

		iBossX = lpBoss->x;
		iBossY = lpBoss->y;

		if (this->Distance(lpBoss->x, lpBoss->y) > (bMagic ? 5 : 2) && this->WalkTo(lpBoss->x, lpBoss->y, bMagic ? 5 : 2, 8000) == false)
		{
			this->Wait(400);
			continue;
		}

		if (this->Attack(iIndex) == false)
		{
			if (g_World.IsSafe(iMap, this->m_iX, this->m_iY) || g_World.IsSafe(iMap, iBossX, iBossY))
			{
				break;
			}

			this->Wait(300);
			continue;
		}

		iHits++;
		this->StayAlive();
	}

	if (this->m_iDeaths != iDeaths)
	{
		this->Say("bị " + strBoss + " giết sau " + Text(iHits) + " đòn");
		return false;
	}

	if (bDead == false && this->m_iKills == iKills)
	{
		this->Log("%s is still alive or gone after %d hits", strBoss.c_str(), iHits);
		return false;
	}

	if (this->m_iKills == iKills)	// the last hit of somebody else
	{
		return true;
	}

	this->Wait(2500);
	std::string strDrops;
	int iDrops = 0;

	for (auto& Pair : this->m_Ground)
	{
		if (Before.count(Pair.first) == 0 && max(abs(Pair.second.x - iBossX), abs(Pair.second.y - iBossY)) <= 8)
		{
			strDrops += (iDrops ? ", " : "") + g_World.ItemName(Pair.second.iType) + (Pair.second.iLevel ? " +" + Text(Pair.second.iLevel) : "");
			iDrops++;
		}
	}

	bool bBag = false;

	for (const WORLD_BOSS& Boss : g_World.m_Bosses)
	{
		bBag = bBag || (Boss.iMonster == iClass && Boss.bBag);
	}

	this->Check("Săn boss: hạ được", true, strBoss + " ở " + g_World.MapName(iMap) + ", " + Text(iHits) + " đòn của " + this->m_strName + ", " + Text((GetTickCount() - dwStart) / 1000) + " giây, EXP " + Num((__int64)(this->m_i64Exp - i64Exp)));
	this->Check("Săn boss: đồ rơi", iDrops > 0 || bBag == false, strBoss + (iDrops ? " rơi " + Text(iDrops) + " món: " + strDrops : bBag ? ": có túi đồ riêng nhưng không rơi gì" : ": không rơi gì (không có túi đồ riêng)"));
	this->Say("hạ " + strBoss + ", rơi " + Text(iDrops) + " món" + (iDrops ? ": " + strDrops.substr(0, 200) : ""));

	for (int i = 0; i < 4 && this->FreeSpace(); i++)
	{
		this->PickUp();
	}

	return true;
}

// a boss this character can stand against: with a party if somebody is free
void CBot::BossHunt()
{
	if (g_Config.iFocus != 4 && (this->NeedsGear() || this->m_iFear > 45))	// first gear and some easy kills
	{
		return;
	}

	bool bInvasion = this->InvasionTime();
	static std::map<int, DWORD> Seen;	// place of a boss: not again for half an hour (-focus 4: 3 minutes, to see it come back on a private server with short times)
	std::vector<const WORLD_BOSS*> Bosses;

	for (const WORLD_BOSS& Boss : g_World.m_Bosses)
	{
		int iLevel = g_World.m_Monsters[Boss.iMonster].iLevel;
		int iKey = Boss.iMonster * 256 + Boss.iMap;
		bool bWarp = Boss.iMap == this->m_iMap;

		for (const WORLD_WARP& Warp : g_World.m_Warps)
		{
			bWarp = bWarp || (Warp.iMap == Boss.iMap && this->m_iLevel >= Warp.iMinLevel && (Warp.iMaxLevel < 0 || this->m_iLevel <= Warp.iMaxLevel) && this->m_iMoney >= Warp.iMoney * 3);
		}

		if (Boss.iMap >= 0 && bWarp && Boss.bInvasion == bInvasion && iLevel <= (g_Config.iFocus == 4 ? this->m_iLevel : this->MaxMonster()) + 10 && g_World.m_Monsters[Boss.iMonster].iLife < 200000 && (Seen.count(iKey) == 0 || GetTickCount() - Seen[iKey] > (DWORD)(g_Config.iFocus == 4 ? 180000 : 1800000)))
		{
			Bosses.push_back(&Boss);
		}
	}

	if (Bosses.empty())
	{
		return;
	}

	this->m_strDoing = "săn boss";

	if (this->m_Party.size() < 2)
	{
		this->MakeParty();
		this->m_strDoing = "săn boss";
	}

	const WORLD_BOSS& Boss = *Bosses[RandomInt(0, (int)Bosses.size() - 1)];
	std::string strBoss = g_World.MonsterName(Boss.iMonster);
	Seen[Boss.iMonster * 256 + Boss.iMap] = GetTickCount();
	this->Say("đi tìm " + strBoss + " ở " + g_World.MapName(Boss.iMap));

	// Dungeon, Lost Tower and Atlans have a line in the M window for every part: the one with a way to the boss
	int iWarp = -1;
	size_t iSteps = 100000;

	for (const WORLD_WARP& Warp : g_World.m_Warps)
	{
		if (Boss.x == 0 || Warp.iMap != Boss.iMap || this->m_iLevel < Warp.iMinLevel || (Warp.iMaxLevel >= 0 && this->m_iLevel > Warp.iMaxLevel))
		{
			continue;
		}

		POINT_XY From = { (Warp.x1 + Warp.x2) / 2, (Warp.y1 + Warp.y2) / 2 };
		size_t iPath = g_World.FindPath(Boss.iMap, From, { Boss.x, Boss.y }, 4).size();

		if (iPath > 0 && iPath < iSteps)
		{
			iSteps = iPath;
			iWarp = Warp.iIndex;
		}

		this->Wait(20);
	}

	if (Boss.x != 0 && iWarp < 0)
	{
		this->Log("no line of the M window leads to %s", strBoss.c_str());
		return;
	}

	if (this->WarpTo(Boss.iMap, iWarp) == false)
	{
		return;
	}

	DWORD dwWay = GetTickCount();
	int iDeaths = this->m_iDeaths;

	while (Boss.x != 0 && this->m_iMap == Boss.iMap && this->Distance(Boss.x, Boss.y) > 4 && this->m_iDeaths == iDeaths && GetTickCount() - dwWay < 300000)
	{
		if (this->WalkTo(Boss.x, Boss.y, 4, 60000) == false)	// the monsters on the way stop him again and again
		{
			this->StayAlive();
			this->Wait(300);
		}
	}

	if (Boss.x != 0 && (this->m_iMap != Boss.iMap || this->Distance(Boss.x, Boss.y) > 4))
	{
		this->Log("did not get to %s, stands at (%d,%d)", strBoss.c_str(), this->m_iX, this->m_iY);
		return;
	}

	DWORD dwStart = GetTickCount();

	while (GetTickCount() - dwStart < (Boss.bInvasion ? 420000u : 20000u) && this->m_iMap == Boss.iMap)
	{
		this->StayAlive();
		int iFound = -1;

		for (auto& Pair : this->m_View)
		{
			iFound = (Pair.second.bPlayer == false && Pair.second.bDead == false && IsBoss(Pair.second.iClass) && Pair.second.iLevel <= this->m_iLevel + 15) ? Pair.first : iFound;
		}

		if (iFound >= 0)
		{
			this->FightBoss(iFound, 180000);
			dwStart = GetTickCount() - (Boss.bInvasion ? 240000 : 0);
			continue;
		}

		if (Boss.bInvasion)	// it may be anywhere on the map
		{
			POINT_XY Point;

			if (g_World.FindFreePoint(this->m_iMap, RandomInt(40, 215), RandomInt(40, 215), 20, Point) == false || this->WalkTo(Point.x, Point.y, 3, 40000) == false)
			{
				this->Wait(300);
			}
		}
		else
		{
			this->Wait(1000);
		}
	}
}

// private server: every monster with a bag of its own is called and killed
void CBot::BossLab()
{
	std::vector<int> Monsters;

	for (const WORLD_BOSS& Boss : g_World.m_Bosses)
	{
		if (std::find(Monsters.begin(), Monsters.end(), Boss.iMonster) == Monsters.end())
		{
			Monsters.push_back(Boss.iMonster);
		}
	}

	this->m_strDoing = "gọi boss và hạ";
	// a hunting place of Tarkan for each: the drops of two bots must not mix, and nothing can be called into the town
	std::vector<POINT_XY> Places;

	for (const WORLD_SPAWN& Spawn : g_World.m_Spawns)
	{
		POINT_XY Middle = { (Spawn.x1 + Spawn.x2) / 2, (Spawn.y1 + Spawn.y2) / 2 };
		bool bFar = Spawn.iMap == 8 && g_World.IsWalkable(8, Middle.x, Middle.y) && g_World.IsSafe(8, Middle.x, Middle.y) == false;

		for (const POINT_XY& Other : Places)
		{
			bFar = bFar && max(abs(Other.x - Middle.x), abs(Other.y - Middle.y)) > 16;
		}

		if (bFar)
		{
			Places.push_back(Middle);
		}
	}

	if (Places.empty())
	{
		return;
	}

	POINT_XY Point = Places[(this->m_iNumber - 1) % Places.size()];

	if (this->WarpTo(8) == false || g_World.FindFreePoint(8, Point.x, Point.y, 12, Point) == false || this->WalkTo(Point.x, Point.y, 2, 240000) == false)
	{
		this->Log("no place for the bosses");
		return;
	}

	for (size_t i = 0; i < Monsters.size(); i++)
	{
		if ((int)(i % g_Config.iBots) != (this->m_iNumber - 1) % g_Config.iBots)
		{
			continue;
		}

		int iMonster = Monsters[i];
		std::string strBoss = g_World.MonsterName(iMonster) + " (" + Text(iMonster) + ") level " + Text(g_World.m_Monsters[iMonster].iLevel);

		for (int iTry = 0; iTry < 2; iTry++)
		{
			if (this->m_bDead)
			{
				this->StayAlive();
			}

			if (this->m_iMap != 8 && (this->WarpTo(8) == false || this->WalkTo(Point.x, Point.y, 2, 240000) == false))
			{
				break;
			}

			std::set<int> Before;

			for (auto& Pair : this->m_View)
			{
				Before.insert(Pair.first);
			}

			POINT_XY Place = { this->m_iX, this->m_iY };

			for (int n = 0; n < 60 && (this->Distance(Place.x, Place.y) < 2 || g_World.IsSafe(8, Place.x, Place.y)); n++)
			{
				g_World.FindFreePoint(8, this->m_iX, this->m_iY, 4, Place);
			}

			this->Chat("/spawn " + Text(iMonster) + " -1 0 " + Text(Place.x) + " " + Text(Place.y) + " 0 0");
			int iFound = -1;
			this->WaitFor([&] {
				for (auto& Pair : this->m_View)
				{
					iFound = (Before.count(Pair.first) == 0 && Pair.second.iClass == iMonster && Pair.second.bPlayer == false) ? Pair.first : iFound;
				}

				return iFound >= 0;
			}, 5000);

			if (iFound < 0)
			{
				this->Log("%s did not come", strBoss.c_str());
				POINT_XY Next;

				if (g_World.FindFreePoint(8, this->m_iX, this->m_iY, 6, Next))
				{
					this->WalkTo(Next.x, Next.y, 0, 9000);
				}

				continue;
			}

			this->m_View[iFound].bNpc = false;

			if (this->FightBoss(iFound, 240000) == false)
			{
				this->Say(strBoss + ": chưa hạ được");
			}

			break;
		}

		if (this->m_Bag.size() > 38)
		{
			this->ClearBag();
		}
	}

	this->Say("thử xong phần boss");
	this->Relog();
	this->ClearBag();
}
