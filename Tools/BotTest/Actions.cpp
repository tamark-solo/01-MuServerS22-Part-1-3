//////////////////////////////////////////////////////////////////////
// Actions.cpp
// What a bot does in the game, and what must be true afterwards. Every Check() is a line of the report.
#include "stdafx.h"
#include <deque>
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "Shop.h"
#include "KeyGenerater.h"
#include "Bot.h"

std::string Num(__int64 iValue)
{
	std::string s = std::to_string(iValue < 0 ? -iValue : iValue);

	for (int i = (int)s.size() - 3; i > 0; i -= 3)
	{
		s.insert(i, ".");
	}

	return (iValue < 0) ? "-" + s : s;
}

// the arrows of a bow, the bolts of a crossbow, 0 for the other weapons
static int AmmoOf(int iType)
{
	int iIndex = iType % 512;

	if (iType / 512 != 4 || iIndex == 7 || iIndex == 15)
	{
		return 0;
	}

	return (iIndex >= 8 && iIndex <= 14) || iIndex == 16 || iIndex == 18 || iIndex == 19 ? ITEMGET(4, 7) : ITEMGET(4, 15);
}

// iOption: every level of the additional option asks 5 more strength (zzzitem.cpp PlusSpecial); 7 when it is not known yet
static bool CanWear(const CBot& Bot, int iType, int iOption = 7)
{
	std::map<int, WORLD_ITEM>::const_iterator It = g_World.m_Items.find(iType);

	if (It == g_World.m_Items.end() || It->second.iClass[Bot.m_iWantedClass] == 0 || It->second.iClass[Bot.m_iWantedClass] > Bot.Evolution() || Bot.m_iLevel + (Bot.m_iLevel >= 400 ? Bot.m_iMasterLevel : 0) < It->second.iReqLevel)
	{
		return false;
	}

	if (AmmoOf(iType) != 0 && Bot.CountItem(AmmoOf(iType)) == 0)
	{
		return false;
	}

	const WORLD_ITEM& Item = It->second;	// zzzitem.cpp Convert, dump 1406B3A0B: the values of ItemList.xml as they are
	return Bot.m_iStats[0] >= (Item.iReqStr ? Item.iReqStr + 5 * iOption : 0) && Bot.m_iStats[1] >= Item.iReqDex && Bot.m_iStats[3] >= Item.iReqEne && Bot.m_iStats[4] >= Item.iReqCmd;
}

// ---------------------------------------------------------------- the day of a bot

void CBot::Play()
{
	this->Wait((g_Config.bLab ? 400 : 1500) * (this->m_iNumber - g_Config.iFirst + 1));

	for (;;)
	{
		std::string strReason;

		try
		{
			if (this->Login())
			{
				if (g_Config.bCheck && this->m_iNumber <= 2)
				{
					this->RepeatOldErrors();
				}

				if (g_Config.bLab && this->m_iLabStep >= 0)	// one step after the other, also over a lost connection
				{
					static void (CBot::*Steps[])() = { &CBot::CraftLab, &CBot::MassMixLab, &CBot::MossLab, &CBot::StoreLab, &CBot::BossLab, &CBot::SkillLab, &CBot::QuestLab, &CBot::EventLab, &CBot::SpotLab };

					while (this->m_iLabStep < 9)
					{
						int iStep = this->m_iLabStep++;

						if ((g_Config.iLabStep < 0 && iStep < 8) || g_Config.iLabStep == iStep)
						{
							(this->*Steps[iStep])();
						}
					}

					this->m_iLabStep = -1;
					this->Say("xong phần thử riêng");
				}

				while (true)
				{
					this->LeaveOldParty();

					if (this->m_iPoints > 0)
					{
						if (this->m_iPoints > 150 && g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY) == false)	// a character that got all points back: too weak for the field
						{
							this->WarpTo(0);
						}

						this->SpendPoints();
					}

					if (g_Config.iFocus != 7 && this->VisitEvent())
					{
						continue;
					}

					this->ClearPk();
					this->RepairGear();

					if (this->m_iMoney > 1000000 && (this->m_iLevel >= this->m_iGearLevel + 15 || (this->NeedsGear() && GetTickCount() - this->m_dwGear > 600000)))
					{
						this->GearUp();
						this->LearnSkills();
					}

					if (this->m_iLevel >= 10 && (this->m_dwTestShop == 0 || GetTickCount() - this->m_dwTestShop > 1800000) && g_Config.iFocus != 6)
					{
						this->VisitTestShop();
						this->UpgradeGear();
					}

					if (this->m_iMasterPoint > 0 && this->Evolution() >= 3)
					{
						this->SpendMaster(20);
					}

					if (this->HelpRaid() || (RandomInt(0, 2) == 0 && this->ClassQuest()))
					{
						continue;
					}

					if (g_Config.iFocus == 6)	// back and forth between two GameServers
					{
						std::vector<int> Maps;

						for (const WORLD_WARP& Warp : g_World.m_Warps)
						{
							bool bAway = Warp.iMap == 34 || Warp.iMap == 79;	// Crywolf and Loren Market have their own servers

							if (bAway == (this->m_iMap != 34 && this->m_iMap != 79) && (bAway || Warp.iMap == 0 || Warp.iMap == 3) && this->m_iLevel >= Warp.iMinLevel && (Warp.iMaxLevel < 0 || this->m_iLevel <= Warp.iMaxLevel))
							{
								Maps.push_back(Warp.iMap);
							}
						}

						if (Maps.empty() == false)
						{
							this->WarpTo(Maps[RandomInt(0, (int)Maps.size() - 1)]);
						}

						this->Wait(RandomInt(1000, 2500));
						continue;
					}

					this->m_strDoing = "đi săn";
					this->Hunt((g_Config.iFocus && g_Config.iFocus < 5) || g_Config.iFocus == 7 ? 5000 : RandomInt(60, 150) * 1000);
					this->SpendPoints();
					this->PutOnItems();
					this->WearBetter();

					if (this->m_Case.empty() == false && this->FreeSpace())	// gifts of an event, things bought in a store
					{
						this->CollectCase("quà đang chờ");
					}

					if (this->InvasionTime() && RandomInt(0, 2) != 0)
					{
						this->BossHunt();
						continue;
					}

					if (g_Config.iFocus == 5)
					{
						continue;
					}

					static const int iFocus[8] = { 0, 70, 83, 89, 94, 0, 0, 23 };
					int iAction = g_Config.iFocus ? iFocus[g_Config.iFocus] : RandomInt(0, 99);

					if (iAction < 11) this->VisitShop();
					else if (iAction < 16) this->VisitWarehouse();
					else if (iAction < 22) this->Travel();
					else if (iAction < 24) this->Kalima();
					else if (iAction < 34) this->MakeParty();
					else if (iAction < 42) this->FightPlayer();
					else if (iAction < 48) this->Duel();
					else if (iAction < 54) this->Trade();
					else if (iAction < 59) this->TalkAround();
					else if (iAction < 63) this->UseCommands();
					else if (iAction < 67) this->SkinShop();
					else if (iAction < 81) this->Craft();
					else if (iAction < 87) this->Moss();
					else if (iAction < 92) this->PersonalStore();
					else if (iAction < 97) this->BossHunt();
					else this->Relog();
				}
			}

			strReason = this->m_Con.m_strError;
		}
		catch (BOT_OFFLINE&)
		{
			this->m_iDisconnects++;
			this->Check("Giữ kết nối", false, "Bị ngắt khi đang " + this->m_strDoing + ": " + this->m_Con.m_strError + ". Thông báo cuối: " + this->m_strLastNotice);
		}

		this->m_Con.Close();
		this->m_Phase = BOT_PHASE_OFF;
		this->m_bBusy = this->m_bHold = this->m_bHolding = this->m_bHunting = this->m_bServerMove = false;
		this->Wait(15000);
	}
}

bool CBot::Login()
{
	this->m_strDoing = "đăng nhập";
	this->m_iPort = g_Config.iPort;
	this->m_bServerMove = false;
	this->m_iPartyFrom = this->m_iDuelFrom = -1;
	this->m_strTradeFrom.clear();
	this->m_strWhisperFrom.clear();
	this->m_bReacting = false;

	if (this->OpenConnection() == false)
	{
		return this->Check("Đăng nhập", false, "Không nối được GameServer: " + this->m_Con.m_strError);
	}

	int iResults = this->Count(S2C_ACCOUNT, S2C_ACCOUNT_LOGIN_RESULT);

	if (this->Answer(iResults, S2C_ACCOUNT, 12000, S2C_ACCOUNT_LOGIN_RESULT) == false)
	{
		return this->Check("Đăng nhập", false, "Server không trả lời đăng nhập. " + this->m_Con.m_strError);
	}

	int iResult = this->Last(S2C_ACCOUNT, S2C_ACCOUNT_LOGIN_RESULT)[4];

	if (this->Check("Đăng nhập", iResult == 1, "Kết quả " + std::to_string(iResult)) == false)
	{
		return false;
	}

	this->m_Phase = BOT_PHASE_CHARACTERS;
	this->Wait(800);
	bool bNew = false;

	for (int iTry = 0; iTry < 3; iTry++)
	{
		BYTE btList[5] = { 0xC1, 5, C2S_CHARACTER, C2S_CHARACTER_LIST, 0 };
		int iLists = this->Count(S2C_CHARACTER, S2C_CHARACTER_LIST);
		this->SendRaw(btList, 5, false);

		if (this->Answer(iLists, S2C_CHARACTER, 8000, S2C_CHARACTER_LIST) == false)
		{
			return this->Check("Danh sách nhân vật", false, "Không nhận được danh sách");
		}

		std::vector<BYTE> vtList = this->Last(S2C_CHARACTER, S2C_CHARACTER_LIST);
		PMSG_CHARLISTCOUNT* lpCount = (PMSG_CHARLISTCOUNT*)&vtList[0];
		bool bFound = false;

		for (int i = 0; i < lpCount->Count; i++)
		{
			PMSG_CHARLIST* lpChar = (PMSG_CHARLIST*)&vtList[sizeof(PMSG_CHARLISTCOUNT) + i * sizeof(PMSG_CHARLIST)];
			std::string strName = std::string(lpChar->Name, 10).c_str();
			this->Log("character %s level %d class %d", strName.c_str(), lpChar->Level, lpChar->Class);
			bFound = bFound || strName == this->m_strName;

			if (strName == this->m_strName)
			{
				this->m_iChangeUp = lpChar->ChangeUp & 15;
			}
		}

		if (bFound)
		{
			break;
		}

		if (iTry == 2)
		{
			return this->Check("Tạo nhân vật", false, "Tạo xong nhưng danh sách không có " + this->m_strName);
		}

		// Summoner and the later classes open with the first character of the account (config.ini CreateMinLevel)
		bool bFirst = this->m_iWantedClass >= 3 && lpCount->Count == 0;
		int iClass = bFirst ? 1 : this->m_iWantedClass;
		std::string strName = bFirst ? "BotMo" + std::to_string(this->m_iNumber) : this->m_strName;
		PMSG_CHARCREATE Create{};
		strncpy(Create.Name, strName.c_str(), 10);
		Create.ClassSkin = iClass;
		int iCreated = this->Count(S2C_CHARACTER, S2C_CHARACTER_CREATE_RESULT);
		this->Wait(1200);
		this->SendSub(Create, C2S_CHARACTER, C2S_CHARACTER_CREATE);
		bool bAnswer = this->Answer(iCreated, S2C_CHARACTER, 8000, S2C_CHARACTER_CREATE_RESULT);
		int iCode = bAnswer ? this->Last(S2C_CHARACTER, S2C_CHARACTER_CREATE_RESULT)[4] : -1;

		if (iCode == 0 && (iClass == 3 || iClass == 4 || iClass == 6 || iClass == 7) && this->m_strLastNotice.find("minimum level") != std::string::npos)
		{
			this->Say("class này cần một nhân vật level 200 trở lên trong tài khoản; chạy lại Chay-Bot để mở");
			this->Wait(600000);
			return false;
		}

		if (this->Check("Tạo nhân vật", iCode == 1, strName + ", mã class " + std::to_string(iClass) + ", kết quả " + std::to_string(iCode) + (iCode == 1 ? "" : ". " + this->m_strLastNotice)) == false)
		{
			return false;
		}

		bNew = bFirst == false;
		this->Wait(1500);
	}

	PMSG_CHARMAPJOIN Join{};
	strncpy(Join.Name, this->m_strName.c_str(), 10);
	this->Wait(1200);
	this->SendSub(Join, C2S_CHARACTER, C2S_CHARACTER_MAP_JOIN);

	if (this->WaitFor([&] { return this->m_Phase == BOT_PHASE_PLAYING; }, 10000) == false)
	{
		return this->Check("Vào game", false, "Chọn nhân vật nhưng không vào được bản đồ. " + this->m_Con.m_strError);
	}

	this->Wait(2500);
	BYTE btQuests[3] = { 0xC1, 3, C2S_QUEST_INFO };
	this->SendRaw(btQuests, 3, false);
	this->Check("Vào game", true, this->m_strName + " level " + std::to_string(this->m_iLevel) + " ở " + g_World.MapName(this->m_iMap) + ", " + Num(this->m_iMoney) + " zen, " +
		std::to_string(this->m_Bag.size()) + " món đồ");
	this->Say("vào game, level " + std::to_string(this->m_iLevel) + " ở " + g_World.MapName(this->m_iMap));

	if (bNew)	// Plugins\StarterInventory.xml
	{
		this->Wait(5000);
		int iTickets = 0;
		std::string strBag;

		for (auto& Pair : this->m_Bag)
		{
			iTickets += (Pair.second.iType >= ITEMGET(13, 140) && Pair.second.iType <= ITEMGET(13, 144)) ? 1 : 0;
			strBag += " " + std::to_string(Pair.first) + "=" + g_World.ItemName(Pair.second.iType) + ";";
		}

		int iWanted = (this->m_iWantedClass == 3 || this->m_iWantedClass == 6) ? 4 : 5;	// no helm for a Magic Gladiator, no gloves for a Rage Fighter
		static const int s_iWings[16] = { ITEMGET(12, 133), ITEMGET(12, 134), ITEMGET(12, 132), ITEMGET(12, 134), ITEMGET(12, 130), ITEMGET(12, 131), ITEMGET(12, 135), ITEMGET(12, 278),
			ITEMGET(12, 133), ITEMGET(12, 134), ITEMGET(12, 133), ITEMGET(12, 154), ITEMGET(12, 133), ITEMGET(12, 172), ITEMGET(12, 133), ITEMGET(21, 0) };
		bool bWings = this->m_Bag.count(7) != 0 && this->m_Bag[7].iType == s_iWings[this->m_iWantedClass];
		this->Check("Quà nhân vật mới", iTickets == iWanted && bWings && this->m_Bag.count(8) != 0 && this->m_iMoney >= 300000, std::string(bWings ? "" : "SAI CÁNH, ") + "cánh " +
			(this->m_Bag.count(7) ? g_World.ItemName(this->m_Bag[7].iType) + " +" + std::to_string(this->m_Bag[7].iLevel) : "không có") + ", " +
			std::to_string(iTickets) + " vé Lucky 2, pet " + (this->m_Bag.count(8) ? g_World.ItemName(this->m_Bag[8].iType) : "không có") +
			", " + Num(this->m_iMoney) + " zen. Túi:" + strBag);
	}

	return true;
}

// ---------------------------------------------------------------- hunting

static bool IsBot(const std::string& strName)
{
	for (CBot* lpBot : g_Bots)
	{
		if (lpBot->m_strName == strName)
		{
			return true;
		}
	}

	return false;
}

static bool IsBot(int iIndex, int iPort)
{
	for (CBot* lpBot : g_Bots)
	{
		if (lpBot->IsPlaying() && lpBot->m_iIndex == iIndex && lpBot->Port() == iPort)
		{
			return true;
		}
	}

	return false;
}

// the other bots answer for themselves in their scenes (Actions.cpp MakeParty, Trade, Duel); this is for the people in the game
void CBot::React()
{
	if (this->m_bReacting || this->m_bDead)
	{
		return;
	}

	this->m_bReacting = true;
	struct FREE { CBot* p; ~FREE() { p->m_bReacting = false; } } Free = { this };

	if (this->m_iPartyFrom >= 0)
	{
		int iFrom = this->m_iPartyFrom;
		this->m_iPartyFrom = -1;

		if (IsBot(iFrom, this->m_iPort) == false)
		{
			VIEW_OBJECT* lpPlayer = this->Find(iFrom);
			std::string strName = lpPlayer ? lpPlayer->strName : "người chơi";
			this->Wait(RandomInt(800, 2000));
			PMSG_PARTYREQUESTRESULT Yes{};
			Yes.Result = 1;
			Yes.NumberH = iFrom >> 8;
			Yes.NumberL = iFrom & 0xFF;
			size_t iSize = this->m_Party.size();
			this->Send(Yes, C2S_PARTY_REQUEST_RESULT, true);
			bool bParty = this->WaitFor([&] { return this->m_Party.size() >= max((size_t)2, iSize); }, 5000);
			this->Check("Nhận lời party của người thật", bParty, strName + ", nhóm " + std::to_string(this->m_Party.size()) + " người");

			if (bParty)
			{
				this->Say("vào party của " + strName);
				this->Chat("~ok, di thoi");
			}
		}
	}

	if (this->m_strTradeFrom.empty() == false)
	{
		std::string strName = this->m_strTradeFrom;
		this->m_strTradeFrom.clear();

		if (IsBot(strName) == false)
		{
			this->Wait(RandomInt(800, 2000));
			int iResults = this->Count(S2C_TRADE_RESULT);
			int iOk = this->Count(0x3C);
			int iMoney = this->m_iMoney;
			size_t iBag = this->m_Bag.size();
			PMSG_TRADE_RESPONSE Yes{};
			Yes.Response = 1;
			this->Send(Yes, C2S_TRADE_RESPONSE);
			this->Say(strName + " mời giao dịch, bot nhận lời");

			// presses OK after the other side did
			if (this->WaitFor([&] { return this->Count(0x3C) != iOk || this->Count(S2C_TRADE_RESULT) != iResults; }, 60000) && this->Count(S2C_TRADE_RESULT) == iResults)
			{
				this->Wait(1000);
				PMSG_TRADE_OKBUTTON Ok{};
				Ok.Flag = 1;
				this->Send(Ok, C2S_TRADE_OK, true);
				this->Answer(iResults, S2C_TRADE_RESULT, 15000);
			}

			if (this->Count(S2C_TRADE_RESULT) == iResults)
			{
				BYTE btCancel[3] = { 0xC1, 3, C2S_TRADE_CANCEL };
				this->SendRaw(btCancel, 3, true);
				this->Wait(1000);
			}
			else
			{
				this->Wait(1500);
				this->Say("giao dịch với " + strName + " kết quả " + std::to_string(this->Last(S2C_TRADE_RESULT)[3]) + ", zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + ", túi " + std::to_string(iBag) + " -> " +
					std::to_string(this->m_Bag.size()) + " món");
			}
		}
	}

	if (this->m_iDuelFrom >= 0)
	{
		int iFrom = this->m_iDuelFrom;
		this->m_iDuelFrom = -1;

		if (IsBot(iFrom, this->m_iPort) == false)
		{
			this->Wait(RandomInt(800, 2000));
			PMSG_ANS_DUEL_ANSWER Yes{};
			Yes.bDuelOK = 1;
			Yes.NumberH = iFrom >> 8;
			Yes.NumberL = iFrom & 0xFF;
			this->SendSub(Yes, C2S_DUEL, 2);

			if (this->WaitFor([&] { return this->m_iMap == 64; }, 10000))
			{
				this->Say("nhận lời thách đấu của người thật");
				DWORD dwStart = GetTickCount();
				this->Wait(7000);

				while (this->m_iMap == 64 && GetTickCount() - dwStart < 300000)
				{
					VIEW_OBJECT* lpPlayer = this->Find(iFrom);

					if (this->m_bDead || lpPlayer == NULL || (this->Distance(lpPlayer->x, lpPlayer->y) > 2 && this->WalkTo(lpPlayer->x, lpPlayer->y, 2, 5000) == false) || this->Attack(iFrom) == false)
					{
						this->Wait(500);
					}
				}
			}
		}
	}

	if (this->m_strWhisperFrom.empty() == false)
	{
		std::string strName = this->m_strWhisperFrom;
		this->m_strWhisperFrom.clear();

		if (IsBot(strName) == false && strName != this->m_strName)
		{
			this->Say(strName + " nhắn riêng, bot trả lời");
			this->Wait(RandomInt(1500, 3500));
			this->Whisper(strName, "chao ban, minh la bot test. " + g_World.MapName(this->m_iMap) + " " + std::to_string(this->m_iX) + "," + std::to_string(this->m_iY));
		}
	}
}

void CBot::StayAlive()
{
	this->React();

	if (this->m_bDead)
	{
		int iDeaths = this->m_iDeaths;
		bool bBack = this->WaitFor([&] { return this->m_bDead == false; }, 25000);
		this->Check("Hồi sinh sau khi chết", bBack, bBack ? "Về " + g_World.MapName(this->m_iMap) + " với " + Num(this->m_iLife) + " máu" : "Chết quá 25 giây vẫn chưa hồi sinh");
		this->Wait(1500);
		return;
	}

	if (this->m_iMaxLife <= 0 || this->m_iLife * 10 > this->m_iMaxLife * 6 || (int)(GetTickCount() - this->m_dwNextPotion) < 0)
	{
		return;
	}

	for (int iType = ITEMGET(14, 3); iType >= ITEMGET(14, 0); iType--)
	{
		int iPos = this->FindBagItem(iType);

		if (iPos < 0)
		{
			continue;
		}

		int iLife = this->m_iLife;
		int iBefore = this->CountItem(iType);
		PMSG_USEITEM Use{};
		Use.inventoryPos = iPos;
		this->Send(Use, C2S_USE_ITEM);
		int iRefused = this->m_iPotionRefused;
		bool bUsed = this->WaitFor([&] { return this->CountItem(iType) < iBefore || this->m_iPotionRefused != iRefused; }, 2500) && this->m_iPotionRefused == iRefused;
		this->m_dwNextPotion = GetTickCount() + 600;	// AntiHack.ini PotionDelayTime is 100

		if (this->m_iPotionRefused != iRefused)
		{
			this->Log("potion refused: too early");
		}
		else if (this->m_bDead == false)
		{
			this->Check("Uống bình máu", bUsed, g_World.ItemName(iType) + ": máu " + Num(iLife) + " -> " + Num(this->m_iLife) + ", còn " + std::to_string(this->CountItem(iType)));
		}

		return;
	}
}

bool CBot::NeedsAmmo() const
{
	std::map<int, BAG_ITEM>::const_iterator Weapon = this->m_Bag.find(0);
	std::map<int, BAG_ITEM>::const_iterator Ammo = this->m_Bag.find(1);
	int iAmmo = (Weapon != this->m_Bag.end()) ? AmmoOf(Weapon->second.iType) : 0;

	if (Ammo != this->m_Bag.end() && g_World.m_Items[Ammo->second.iType].iKindB == 75)	// a quiver shoots without arrows (ObjBaseAttack.cpp)
	{
		return false;
	}

	return iAmmo != 0 && (Ammo == this->m_Bag.end() || Ammo->second.iType != iAmmo || Ammo->second.iDurability <= 0);
}

void CBot::Hunt(int iMsec)
{
	DWORD dwStart = GetTickCount();
	int iKills = this->m_iKills;
	int iLevel = this->m_iLevel;

	if (this->NeedsAmmo())
	{
		int iAmmo = AmmoOf(this->m_Bag[0].iType);

		if (this->m_Bag.count(1) && this->m_Bag[1].iType != iAmmo && this->FindBagItem(iAmmo) >= 0 && this->FindFreePlace(this->m_Bag[1].iType) >= 0)
		{
			this->MoveItem(1, this->FindFreePlace(this->m_Bag[1].iType));
			this->Wait(400);
		}

		this->PutOnItems();

		if (this->NeedsAmmo())
		{
			this->VisitShop();
			this->m_strDoing = "đi săn";
		}
	}

	this->RepairGear();

	struct HUNTING { CBot* p; HUNTING(CBot* q) : p(q) { p->m_bHunting = true; } ~HUNTING() { p->m_bHunting = false; } } Hunting(this);

	while (GetTickCount() - dwStart < (DWORD)iMsec || this->m_bHold)
	{
		this->Wait(20);	// every round gives the time back, also when no way is found
		this->Hold();
		this->StayAlive();

		if (this->NeedsAmmo() && GetTickCount() - dwStart > 5000)	// the last arrow is gone: the next hunt begins at the shop
		{
			this->Wait(1000);
			break;
		}

		// the nearest monster this character can beat
		VIEW_OBJECT* lpTarget = NULL;

		for (auto& Pair : this->m_View)
		{
			VIEW_OBJECT& Object = Pair.second;

			if (Object.bPlayer || Object.bNpc || Object.bDead || Object.iLevel > this->MaxMonster() + 6 || Object.iLevel < this->MinMonster() || (Object.iLevel * 2 < this->MaxMonster() && this->m_iLevel < 120) || g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY) ||
				this->Distance(Object.x, Object.y) > 9)
			{
				continue;
			}

			if (lpTarget == NULL || this->Distance(Object.x, Object.y) < this->Distance(lpTarget->x, lpTarget->y))
			{
				lpTarget = &Object;
			}
		}

		if (lpTarget == NULL)
		{
			// go to a place of the map with monsters of a fitting level, or to a better map
			const WORLD_SPAWN* lpBest = NULL;
			int iBest = -1000000;

			for (const WORLD_SPAWN& Spawn : g_World.m_Spawns)
			{
				int iMonster = g_World.m_Monsters[Spawn.iMonster].iLevel;
				bool bHere = Spawn.iMap == this->m_iMap;

				if (iMonster <= 0 || iMonster > this->MaxMonster() || iMonster < this->MinMonster() || (bHere == false && RandomInt(0, 9) != 0))
				{
					continue;
				}

				bool bWarp = bHere;

				for (const WORLD_WARP& Warp : g_World.m_Warps)
				{
					bWarp = bWarp || (Warp.iMap == Spawn.iMap && this->m_iLevel >= Warp.iMinLevel && (Warp.iMaxLevel < 0 || this->m_iLevel <= Warp.iMaxLevel) &&
						this->m_iMoney >= Warp.iMoney * 3);
				}

				int iScore = iMonster * 10 + min(Spawn.iCount, 40) + (Spawn.iGroup != 0 ? 60 : 0) + (bHere ? 60 : 0) + RandomInt(0, 40) - max(abs(Spawn.x1 - this->m_iX), abs(Spawn.y1 - this->m_iY)) / (bHere ? 6 : 1000);

				if (bWarp && iScore > iBest)
				{
					iBest = iScore;
					lpBest = &Spawn;
				}
			}

			if (lpBest == NULL)
			{
				this->Wait(3000);
				continue;
			}

			POINT_XY Point;
			bool bPoint = false;

			for (int i = 0; i < 60 && bPoint == false; i++)
			{
				Point.x = RandomInt(min(lpBest->x1, lpBest->x2), max(lpBest->x1, lpBest->x2)) + RandomInt(-2, 2);
				Point.y = RandomInt(min(lpBest->y1, lpBest->y2), max(lpBest->y1, lpBest->y2)) + RandomInt(-2, 2);
				bPoint = g_World.IsWalkable(lpBest->iMap, Point.x, Point.y) && g_World.IsSafe(lpBest->iMap, Point.x, Point.y) == false;
			}

			if (bPoint == false || this->WarpTo(lpBest->iMap) == false)
			{
				this->Wait(500);
				continue;
			}

			// stop as soon as something to fight comes into view
			int iMap = this->m_iMap;
			std::vector<BYTE> Path = g_World.FindPath(this->m_iMap, { this->m_iX, this->m_iY }, Point, 2);
			this->Log("goes to %s (%d,%d), %d steps", g_World.MonsterName(lpBest->iMonster).c_str(), Point.x, Point.y, (int)Path.size());

			if (Path.empty())
			{
				this->Wait(500);
				continue;
			}

			for (int iDone = 0; iDone < (int)Path.size() && this->m_iMap == iMap && this->m_bDead == false;)
			{
				POINT_XY Next = { this->m_iX, this->m_iY };

				for (int i = 0; i < 9 && iDone < (int)Path.size(); i++, iDone++)
				{
					Next.x += g_iDirX[Path[iDone]];
					Next.y += g_iDirY[Path[iDone]];
				}

				if (this->WalkTo(Next.x, Next.y, 0, 15000) == false)
				{
					break;
				}

				this->StayAlive();
				bool bSeen = false;

				for (auto& Pair : this->m_View)
				{
					VIEW_OBJECT& Object = Pair.second;
					bSeen = bSeen || (Object.bPlayer == false && Object.bNpc == false && Object.bDead == false && Object.iLevel <= this->MaxMonster() + 6 && Object.iLevel >= this->MinMonster() && Object.iLevel * 2 >= this->MaxMonster() &&
						this->Distance(Object.x, Object.y) < 8);
				}

				if (bSeen && g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY) == false)
				{
					break;
				}
			}

			continue;
		}

		int iTarget = lpTarget->iIndex;
		int iClass = lpTarget->iClass;
		std::string strTarget = lpTarget->strName + " level " + std::to_string(lpTarget->iLevel);
		bool bMagic = std::find(this->m_Skills.begin(), this->m_Skills.end(), 17) != this->m_Skills.end() && this->m_iMana > 10;

		bool bSafe = g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY);	// no attack out of the safe tiles

		if (this->WalkTo(lpTarget->x, lpTarget->y, (bMagic && bSafe == false) ? 5 : 2, 8000) == false || g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY))
		{
			this->m_View.erase(iTarget);
			continue;
		}

		UINT64 i64Exp = this->m_i64Exp;
		int iFightLevel = this->m_iLevel;
		int iFightDeaths = this->m_iDeaths;
		int iMyKills = this->m_iKills;
		this->m_iWatch = iTarget;
		this->Log("attacks %s from (%d,%d), it is at (%d,%d)", strTarget.c_str(), this->m_iX, this->m_iY, this->Find(iTarget) ? this->Find(iTarget)->x : 0, this->Find(iTarget) ? this->Find(iTarget)->y : 0);
		int iHits = 0;
		DWORD dwFight = GetTickCount();

		while (iHits < 45 && this->m_bDead == false)
		{
			VIEW_OBJECT* lpNow = this->Find(iTarget);

			if (lpNow == NULL || lpNow->bDead || lpNow->iClass != iClass)
			{
				break;
			}

			if (this->Distance(lpNow->x, lpNow->y) > (bMagic ? 5 : 2) && this->WalkTo(lpNow->x, lpNow->y, bMagic ? 5 : 2, 6000) == false)
			{
				break;
			}

			if (this->Attack(iTarget) == false)
			{
				if (g_World.IsSafe(this->m_iMap, lpNow->x, lpNow->y))
				{
					this->m_View.erase(iTarget);
				}

				break;
			}

			iHits++;
			this->StayAlive();

			if (this->m_bHold)
			{
				break;
			}

			if (iHits == 12)
			{
				lpNow = this->Find(iTarget);
				bool bDamage = lpNow == NULL || (lpNow->dwHit != 0 && (int)(lpNow->dwHit - dwFight) >= 0);

				if (bDamage == false && this->m_Hits.empty() == false)	// a skill with an area of its own hits the others around
				{
					this->Log("%s is not reached by the skill, others are", strTarget.c_str());
					break;
				}

				if (bDamage == false)
				{
					this->Check("Đánh quái", false, strTarget + ": đánh 12 đòn, server không trả sát thương nào. Bot ở (" + std::to_string(this->m_iX) + "," + std::to_string(this->m_iY) + "), quái ở (" +
						(lpNow ? std::to_string(lpNow->x) + "," + std::to_string(lpNow->y) : "?") + ")");
					this->m_View.erase(iTarget);
					break;
				}
			}
		}

		if (this->m_iKills > iMyKills)
		{
			this->m_iFear = max(0, this->m_iFear - 1);
			// a kill that gives a level sends the 9C packet without experience (gObjLevelUp 140668D70)
			bool bExp = this->WaitFor([&] { return this->m_i64Exp != i64Exp || this->m_iLevel != iFightLevel; }, 2000);
			if (bExp == false && (iHits < 4 || this->m_iDeaths != iFightDeaths || strTarget.find("Evomon") == 0))	// the level 1 monster gives nothing
			{
				this->Log("no experience: only the last hit was mine, dead in between or a level 1 monster");
			}
			else if (bExp == false && this->m_iLevel >= 400)	// the last level before the third class, or a master with a weak monster
			{
				this->Log("no experience at level 400, class step %d", this->Evolution());
			}
			else if (bExp || this->m_iMasterLevel == 0) this->Check("Giết quái nhận EXP", bExp, strTarget + " chết sau " + std::to_string(iHits) + " đòn" + (bExp ? "" : " nhưng không có EXP"));
			this->Wait(RandomInt(300, 900));
			this->PickUp();
		}
		else if (iHits >= 45)
		{
			this->Log("gives up on %s", strTarget.c_str());
			this->m_iFear = min(this->m_iFear + 25, max(0, this->m_iLevel - 10));	// too much life for this weapon
			this->m_View.erase(iTarget);
		}
	}

	if (this->m_iLevel > iLevel)
	{
		this->Check("Lên level", true, std::to_string(iLevel) + " -> " + std::to_string(this->m_iLevel) + " sau " + std::to_string(this->m_iKills - iKills) + " quái");
		this->Say("lên level " + std::to_string(this->m_iLevel) + " ở " + g_World.MapName(this->m_iMap));
	}
}

void CBot::PickUp(int iOnly)
{
	for (int iRound = 0; iRound < 3; iRound++)
	{
		VIEW_ITEM* lpItem = NULL;

		for (auto& Pair : this->m_Ground)
		{
			if (Pair.second.bTried == false && (iOnly < 0 || Pair.second.iType == iOnly) && this->Distance(Pair.second.x, Pair.second.y) <= 5 && (lpItem == NULL || this->Distance(Pair.second.x, Pair.second.y) < this->Distance(lpItem->x, lpItem->y)))
			{
				lpItem = &Pair.second;
			}
		}

		if (lpItem == NULL || (lpItem->iType != ITEMGET(14, 15) && iOnly < 0 && this->m_Bag.size() > 45 + (size_t)this->m_iBagPages * 20))
		{
			return;
		}

		lpItem->bTried = true;
		int iIndex = lpItem->iIndex;
		int iType = lpItem->iType;
		int iMoney = this->m_iMoney;
		size_t iBag = this->m_Bag.size();

		if (this->WalkTo(lpItem->x, lpItem->y, 1, 6000) == false || this->m_Ground.count(iIndex) == 0)
		{
			continue;
		}

		PMSG_ITEMGETREQUEST Get{};
		Get.NumberH = iIndex >> 8;
		Get.NumberL = iIndex & 0xFF;
		int iBefore = this->Count(S2C_ITEM_GET_RESULT);
		this->Send(Get, C2S_ITEM_GET, true);
		bool bAnswer = this->Answer(iBefore, S2C_ITEM_GET_RESULT, 3000);

		if (bAnswer == false)
		{
			this->Check("Nhặt đồ", false, g_World.ItemName(iType) + ": server không trả lời");
		}
		else if (this->Last(S2C_ITEM_GET_RESULT)[3] == 0xFF)	// somebody else was faster, or it is not ours
		{
			this->Log("not picked up: %s", g_World.ItemName(iType).c_str());
		}
		else if (iType == ITEMGET(14, 15))
		{
			this->Check("Nhặt zen", this->m_iMoney > iMoney, Num(iMoney) + " -> " + Num(this->m_iMoney));
		}
		else if (this->Last(S2C_ITEM_GET_RESULT)[3] < 0xF0)
		{
			this->Check("Nhặt đồ", this->m_Bag.size() > iBag || this->CountItem(iType) > 0, g_World.ItemName(iType));
		}

		this->Wait(400);
	}
}

// no weapon, or most of the armour is gone (a death can take a piece)
bool CBot::NeedsGear() const
{
	int iMissing = this->m_Bag.count(0) ? 0 : 2;

	for (int i = 2; i <= 6; i++)
	{
		iMissing += (this->m_Bag.count(i) || (i == 2 && this->m_iWantedClass == 3) || (i == 5 && this->m_iWantedClass == 6)) ? 0 : 1;
	}

	return iMissing >= 2;
}

// "repair all" of the inventory window, from level 50 on (Common.ini SelfItemRepairMinLevel)
bool CBot::RepairGear()
{
	auto Worst = [&] {
		int iWorst = 255;

		for (int i = 0; i <= 6; i++)
		{
			std::map<int, BAG_ITEM>::const_iterator It = this->m_Bag.find(i);
			iWorst = (It != this->m_Bag.end() && It->second.iType != ITEMGET(4, 7) && It->second.iType != ITEMGET(4, 15)) ? min(iWorst, It->second.iDurability) : iWorst;
		}

		return iWorst;
	};

	int iWorst = Worst();

	if (this->m_iLevel < 50 || this->m_bDead || iWorst >= 20 || this->m_iMoney < 100000 || (this->m_dwRepair != 0 && GetTickCount() - this->m_dwRepair < 180000))
	{
		return false;
	}

	this->m_dwRepair = GetTickCount();
	int iMoney = this->m_iMoney;
	PMSG_ITEMDURREPAIR Msg{};
	Msg.Position = 0xFF;
	Msg.Requestpos = 1;
	this->Pace();
	this->Send(Msg, C2S_ITEM_REPAIR);
	bool bOk = this->WaitFor([&] { return Worst() > iWorst; }, 4000);
	this->Wait(500);
	if (bOk == false && iMoney < 5000000)	// good gear costs more than a new character has
	{
		this->Log("cannot pay the repair with %d zen", iMoney);
		return false;
	}

	return this->Check("Sửa đồ", bOk, "độ bền thấp nhất " + std::to_string(iWorst) + " -> " + std::to_string(Worst()) + ", zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + (bOk ? "" : ". " + this->m_strLastNotice));
}

// an outlaw loses worn gear with every death (PlayerKillSystem.xml), cannot enter events and pays more for warps
void CBot::ClearPk()
{
	if (this->m_iPkLevel <= 3 || this->m_iMoney < 5000000 || (this->m_dwPkTry != 0 && (int)(GetTickCount() - this->m_dwPkTry) < 0))
	{
		return;
	}

	int iMoney = this->m_iMoney;
	int iPk = this->m_iPkLevel;
	this->Chat("/pkclear");
	this->m_strLastNotice.clear();
	bool bOk = this->WaitFor([&] { return this->m_iPkLevel <= 3 || this->m_strLastNotice == "Defense setting"; }, 5000) && this->m_iPkLevel <= 3;

	if (bOk == false && this->m_strLastNotice == "Defense setting")	// GMMng.cpp case 392: 60 seconds after the last blow
	{
		this->m_dwPkTry = GetTickCount() + 62000;
		this->Log("/pkclear: still in combat, again in a minute");
		return;
	}

	this->Check("Lệnh /pkclear", bOk, "bậc PK " + std::to_string(iPk) + " -> " + std::to_string(this->m_iPkLevel) + ", zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + (bOk ? "" : ". " + this->m_strLastNotice));
}

// what nobody needs: old gear, books, orbs
std::vector<int> CBot::Junk() const
{
	std::vector<int> Sell;

	for (auto& Pair : this->m_Bag)
	{
		int iGroup = Pair.second.iType / 512;

		if (Pair.first >= 12 && Pair.first < 76 + this->m_iBagPages * 32 && (iGroup < 12 || iGroup == 15 || (iGroup == 12 && Pair.second.iType % 512 >= 7 && Pair.second.iType % 512 != 15)) && Pair.second.iType != ITEMGET(4, 7) && Pair.second.iType != ITEMGET(4, 15) && g_World.m_Items[Pair.second.iType].bSellToNPC && (Pair.second.iLevel < 5 || CanWear(*this, Pair.second.iType) == false || this->m_Bag.size() > 38) && this->KeepForLater(Pair.first) == false)
		{
			Sell.push_back(Pair.first);
		}
	}

	return Sell;
}

// nobody can carry more than 2.000.000.000 zen, so a rich bot cannot sell: it leaves the junk on the ground
void CBot::DropJunk()
{
	int iDropped = 0;

	for (int iPos : this->Junk())
	{
		if (this->m_bDead || iDropped >= 15)
		{
			break;
		}

		PMSG_ITEMTHROW Drop{};
		Drop.px = this->m_iX;
		Drop.py = this->m_iY;
		Drop.Ipos = iPos;
		int iBefore = this->Count(S2C_ITEM_DROP_RESULT);
		this->Pace();
		this->Send(Drop, C2S_ITEM_DROP);
		this->Answer(iBefore, S2C_ITEM_DROP_RESULT, 2000);
		this->Wait(250);
		iDropped += (this->m_Bag.count(iPos) == 0) ? 1 : 0;
	}

	this->Log("dropped %d pieces of junk, %d things in the bag", iDropped, (int)this->m_Bag.size());
}

int CBot::SellJunk()
{
	int iSold = 0;

	for (int iPos : this->Junk())
	{
		int iMoney = this->m_iMoney;
		int iType = this->m_Bag[iPos].iType;
		PMSG_SELLREQUEST Msg{};
		Msg.Pos = iPos;
		int iBefore = this->Count(S2C_SELL_RESULT);
		this->Send(Msg, C2S_SELL, true);
		bool bAnswer = this->Answer(iBefore, S2C_SELL_RESULT, 3000);
		bool bSold = bAnswer && this->Last(S2C_SELL_RESULT)[3] == 1;

		if (bSold)
		{
			this->m_Bag.erase(iPos);
			iSold++;
		}

		if (bSold == false && iMoney > 1000000000)	// nobody can carry more than 2.000.000.000
		{
			this->Log("too much zen to sell %s", g_World.ItemName(iType).c_str());
		}
		else this->Check("Bán đồ cho NPC", bSold && this->m_iMoney > iMoney, g_World.ItemName(iType) + ": zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + (bAnswer ? "" : ", server không trả lời"));
		this->Wait(RandomInt(300, 700));

		if (iSold >= 30 || this->m_iMoney > 1500000000)	// the gear of the test boxes brings a lot
		{
			break;
		}
	}

	return iSold;
}

void CBot::VisitShop()
{
	this->m_strDoing = "mua bán ở NPC";
	const WORLD_SHOP* lpShop = NULL;

	for (const WORLD_SHOP& Shop : g_World.m_Shops)
	{
		if (Shop.iMap == this->m_iMap && Shop.strFile.find("Tester") == std::string::npos && (lpShop == NULL || RandomInt(0, 2) == 0) &&
			(this->m_iWantedClass != 2 || Shop.iNpc == 242 || Shop.iNpc == 253))	// an elf goes where the arrows are
		{
			lpShop = &Shop;
		}
	}

	if (lpShop == NULL)
	{
		int iTown = (this->m_iLevel >= 10) ? (RandomInt(0, 1) ? 0 : 3) : this->m_iMap;	// Lorencia, Noria

		if (iTown == this->m_iMap || this->WarpTo(iTown) == false)
		{
			return;
		}

		return this->VisitShop();
	}

	std::string strNpc = g_World.MonsterName(lpShop->iNpc);

	if (this->WalkTo(lpShop->x, lpShop->y, 3) == false)
	{
		return;
	}

	this->Wait(1200);

	if (this->FindNpc(lpShop->iNpc) == NULL)
	{
		this->Check("Mở shop NPC", false, strNpc + " không có ở " + g_World.MapName(this->m_iMap) + " (" + std::to_string(lpShop->x) + "," + std::to_string(lpShop->y) + ")");
		return;
	}

	int iLists = this->Count(0x31);
	bool bTalk = this->TalkTo(lpShop->iNpc);
	bool bList = bTalk && this->Answer(iLists, 0x31, 3000);

	if (this->Check("Mở shop NPC", bList, strNpc + (bList ? "" : bTalk ? ": mở được nhưng không có danh sách hàng" : ": không trả lời")) == false)
	{
		return;
	}

	this->Wait(RandomInt(800, 2000));

	int iSold = this->SellJunk();

	// potions
	std::vector<BYTE> vtList = this->Last(0x31);
	int iWanted = -1;
	int iWantedType = 0;

	for (int i = 0; i < vtList[5] && 7 + i * 16 + 16 <= (int)vtList.size(); i++)
	{
		int iType = ItemType(&vtList[7 + i * 16 + 1]);

		if (iType >= ITEMGET(14, 1) && iType <= ITEMGET(14, 3) && (iType <= ITEMGET(14, 1) || this->m_iMoney > 200000) && iType >= iWantedType)
		{
			iWanted = vtList[7 + i * 16];
			iWantedType = iType;
		}
	}

	for (int i = 0; i < 4 && iWanted >= 0 && this->CountItem(iWantedType) < 30 && this->m_iMoney > 6000; i++)
	{
		int iMoney = this->m_iMoney;
		int iHad = this->CountItem(iWantedType);
		PMSG_BUYREQUEST Buy{};
		Buy.Pos = iWanted;
		Buy.Tab = 1;
		Buy.Count = 1;
		int iBefore = this->Count(S2C_BUY_RESULT);
		this->Send(Buy, C2S_BUY, true);
		bool bAnswer = this->Answer(iBefore, S2C_BUY_RESULT, 3000);
		this->Wait(300);
		bool bGot = this->CountItem(iWantedType) > iHad;
		this->Check("Mua đồ ở NPC", bAnswer && bGot && this->m_iMoney < iMoney, g_World.ItemName(iWantedType) + ": " + std::to_string(iHad) + " -> " + std::to_string(this->CountItem(iWantedType)) +
			", zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + (bAnswer ? "" : ", server không trả lời"));
		this->Wait(RandomInt(300, 800));
	}

	if (this->m_iWantedClass == 2)
	{
		int iAmmo = (this->m_Bag.count(0) && AmmoOf(this->m_Bag[0].iType) != 0) ? AmmoOf(this->m_Bag[0].iType) : ITEMGET(4, 15);

		for (int i = 0; i < vtList[5] && 7 + i * 16 + 16 <= (int)vtList.size() && this->CountItem(iAmmo) < 200; i++)
		{
			if (ItemType(&vtList[7 + i * 16 + 1]) != iAmmo)
			{
				continue;
			}

			int iMoney = this->m_iMoney;
			int iHad = this->CountItem(iAmmo);
			PMSG_BUYREQUEST Buy{};
			Buy.Pos = vtList[7 + i * 16];
			Buy.Tab = 1;
			Buy.Count = 1;
			int iBefore = this->Count(S2C_BUY_RESULT);
			this->Send(Buy, C2S_BUY, true);
			this->Answer(iBefore, S2C_BUY_RESULT, 3000);
			this->Wait(500);
			this->Check("Mua đồ ở NPC", this->CountItem(iAmmo) > iHad && this->m_iMoney < iMoney, g_World.ItemName(iAmmo) + ": " + std::to_string(iHad) + " -> " + std::to_string(this->CountItem(iAmmo)) + ", zen " + Num(iMoney) + " -> " + Num(this->m_iMoney));
			break;
		}
	}

	if (this->m_Bag.count(0) == 0 && this->m_iMoney > 60000)
	{
		int iBest = -1;
		int iBestTab = 0;
		int iBestType = 0;

		for (auto& Tab : this->m_ShopTabs)
		{
			std::vector<BYTE>& List = Tab.second;

			for (int i = 0; i < List[5] && 7 + i * 16 + 16 <= (int)List.size(); i++)
			{
				int iType = ItemType(&List[7 + i * 16 + 1]);

				if (iType / 512 <= 5 && CanWear(*this, iType) && g_World.m_Items[iType].iSlot == 0 && (iBest < 0 || g_World.m_Items[iType].iDropLevel > g_World.m_Items[iBestType].iDropLevel))
				{
					iBest = List[7 + i * 16];
					iBestTab = Tab.first;
					iBestType = iType;
				}
			}
		}

		if (iBest >= 0)
		{
			int iMoney = this->m_iMoney;
			PMSG_BUYREQUEST Buy{};
			Buy.Pos = iBest;
			Buy.Tab = max(1, iBestTab);
			Buy.Count = 1;
			int iBefore = this->Count(S2C_BUY_RESULT);
			this->Send(Buy, C2S_BUY, true);
			bool bAnswer = this->Answer(iBefore, S2C_BUY_RESULT, 3000);
			this->Wait(500);
			bool bGot = this->CountItem(iBestType) > 0;

			if (bGot || this->m_strLastNotice.find("Zen") == std::string::npos)
			{
				this->Check("Mua vũ khí ở NPC", bAnswer && bGot && this->m_iMoney < iMoney, g_World.ItemName(iBestType) + " ở " + strNpc + ": zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + (bAnswer ? "" : ", server không trả lời"));
			}
		}
	}

	this->CloseWindow();
	this->PutOnItems();
	this->Say("ghé " + strNpc + ", bán " + std::to_string(iSold) + " món, còn " + Num(this->m_iMoney) + " zen");
}

void CBot::VisitWarehouse()
{
	this->m_strDoing = "gửi kho";
	const WORLD_SPAWN* lpPlace = NULL;

	for (const WORLD_SPAWN& Place : g_World.m_NpcPlaces)
	{
		if (Place.iMonster == 240 && Place.iMap == this->m_iMap && (lpPlace == NULL || this->Distance(Place.x1, Place.y1) < this->Distance(lpPlace->x1, lpPlace->y1)))
		{
			lpPlace = &Place;
		}
	}

	if (lpPlace == NULL || this->m_iMoney < 5000 || this->WalkTo(lpPlace->x1, lpPlace->y1, 3) == false)
	{
		return;
	}

	this->Wait(1200);
	int iZens = this->Count(0x35);
	bool bTalk = this->TalkTo(240);
	bool bOpen = bTalk && this->Last(S2C_NPC_TALK)[3] == 2 && this->Answer(iZens, 0x35, 4000);	// an empty warehouse sends no item list

	if (this->Check("Mở kho", bOpen, bOpen ? "Safety Guardian ở " + g_World.MapName(this->m_iMap) : bTalk ? "Nói chuyện được nhưng kho không mở" : "Safety Guardian không trả lời") == false)
	{
		return;
	}

	this->Wait(1000);

	for (int iType = 0; iType < 2; iType++)	// 0 in, 1 out
	{
		int iAmount = (iType == 0) ? 1000 + RandomInt(0, 9) * 100 : 1000;
		int iMoney = this->m_iMoney;
		PMSG_WAREHOUSEMONEYINOUT Msg{};
		Msg.Type = iType;
		Msg.Money = iAmount;
		int iBefore = this->Count(S2C_WAREHOUSE_MONEY);
		this->Send(Msg, C2S_WAREHOUSE_MONEY);
		bool bAnswer = this->Answer(iBefore, S2C_WAREHOUSE_MONEY, 3000);
		int iResult = bAnswer ? this->Last(S2C_WAREHOUSE_MONEY)[3] : -1;
		this->Check(iType == 0 ? "Gửi zen vào kho" : "Rút zen khỏi kho", iResult == 1, Num(iAmount) + " zen, kết quả " + std::to_string(iResult) + ", túi " + Num(iMoney) + " -> " + Num(this->m_iMoney));

		this->Wait(900);
	}

	BYTE btClose[3] = { 0xC1, 3, C2S_WAREHOUSE_CLOSE };
	this->SendRaw(btClose, 3, false);
	this->Wait(800);
}

void CBot::Travel()
{
	if (this->m_iLevel < 10)	// Lorencia, Noria and Elbeland ask level 10: no warp back from the Event Square
	{
		return;
	}

	this->m_strDoing = "dạo bản đồ";
	std::vector<int> Maps;
	std::map<int, int> Weakest;	// no walk where even the weakest monster is too strong

	for (const WORLD_SPAWN& Spawn : g_World.m_Spawns)
	{
		int iMonster = g_World.m_Monsters[Spawn.iMonster].iLevel;

		if (iMonster > 1 && (Weakest.count(Spawn.iMap) == 0 || iMonster < Weakest[Spawn.iMap]))
		{
			Weakest[Spawn.iMap] = iMonster;
		}
	}

	for (const WORLD_WARP& Warp : g_World.m_Warps)
	{
		if (this->m_iLevel >= Warp.iMinLevel && (Warp.iMaxLevel < 0 || this->m_iLevel <= Warp.iMaxLevel) && this->m_iMoney >= Warp.iMoney * 2 && Warp.iMap != this->m_iMap && (Weakest.count(Warp.iMap) == 0 || Weakest[Warp.iMap] <= this->MaxMonster() + 6))
		{
			Maps.push_back(Warp.iMap);
		}
	}

	if (Maps.empty())
	{
		return;
	}

	int iMap = Maps[RandomInt(0, (int)Maps.size() - 1)];

	if (this->WarpTo(iMap))
	{
		this->Say("dịch chuyển tới " + g_World.MapName(iMap));
		POINT_XY Point;

		if (g_World.FindFreePoint(iMap, this->m_iX, this->m_iY, 8, Point))
		{
			bool bWalk = this->WalkTo(Point.x, Point.y, 1, 20000);
			this->Log("walk on the new map: %s", bWalk ? "ok" : "no");
		}

		this->Wait(3000);
	}
}

// ---------------------------------------------------------------- with other players

CBot* CBot::Partner(bool bSameMap, int iMaxLevelGap)
{
	std::vector<CBot*> List;

	for (CBot* lpBot : g_Bots)
	{
		if (lpBot != this && lpBot->IsPlaying() && lpBot->m_bHunting && lpBot->m_bBusy == false && lpBot->m_bDead == false && lpBot->m_iPort == this->m_iPort && abs(lpBot->m_iLevel - this->m_iLevel) <= iMaxLevelGap &&
			(lpBot->m_iMap == this->m_iMap || bSameMap == false))
		{
			List.push_back(lpBot);
		}
	}

	std::vector<CBot*> Near;

	for (CBot* lpBot : List)
	{
		if (lpBot->m_iMap == this->m_iMap)
		{
			Near.push_back(lpBot);
		}
	}

	std::vector<CBot*>& Choice = Near.empty() ? List : Near;
	return Choice.empty() ? NULL : Choice[RandomInt(0, (int)Choice.size() - 1)];
}

bool CBot::Meet(CBot* lpOther)
{
	if (this->WarpTo(lpOther->m_iMap) == false || this->WalkTo(lpOther->m_iX, lpOther->m_iY, 1, 120000) == false)
	{
		return false;
	}

	bool bSeen = this->WaitFor([&] { return this->FindPlayer(lpOther->m_strName) != NULL && lpOther->FindPlayer(this->m_strName) != NULL; }, 5000);

	if (bSeen == false && (this->m_bDead || lpOther->m_bDead || this->m_iMap != lpOther->m_iMap || this->Distance(lpOther->m_iX, lpOther->m_iY) > 12))
	{
		return false;	// one of them was killed on the way
	}

	this->Check("Nhìn thấy người chơi khác", bSeen, this->m_strName + " và " + lpOther->m_strName + " đứng cách nhau " + std::to_string(this->Distance(lpOther->m_iX, lpOther->m_iY)) + " ô ở " + g_World.MapName(this->m_iMap));
	return bSeen;
}

// a party stays after the logout: with a leader of an earlier run nobody else can invite this bot
void CBot::LeaveOldParty()
{
	if (this->m_Party.size() < 2 || this->m_Party[0].find("Bot") != 0)
	{
		return;
	}

	for (CBot* lpBot : g_Bots)
	{
		if (lpBot->m_strName == this->m_Party[0])
		{
			return;
		}
	}

	PMSG_PARTYDELUSER Leave{};
	strncpy(Leave.szTargetName, this->m_strName.c_str(), 10);

	for (int i = 0; i < (int)this->m_Party.size(); i++)
	{
		Leave.Number = (this->m_Party[i] == this->m_strName) ? i : Leave.Number;
	}

	std::string strLeader = this->m_Party[0];
	int iLeft = this->Count(S2C_PARTY_DEL_USER);
	this->Send(Leave, C2S_PARTY_DEL_USER);
	bool bLeft = this->WaitFor([&] { return this->Count(S2C_PARTY_DEL_USER) != iLeft || this->m_Party.size() < 2; }, 5000);
	this->Check("Rời party cũ", bLeft, "party của " + strLeader + " (không còn chơi)");
	this->m_Party.clear();
}

void CBot::MakeParty()
{
	this->m_strDoing = "rủ party";
	CBot* lpOther = this->Partner(false, 130);

	bool bLeader = this->m_Party.empty() || (this->m_Party[0] == this->m_strName && this->m_Party.size() < 5);

	if (lpOther == NULL || bLeader == false || lpOther->m_Party.empty() == false)
	{
		return;
	}

	size_t iSize = max((size_t)1, this->m_Party.size()) + 1;

	{
		SCENE Scene(this, lpOther);

		if (Scene.bReady == false || this->Meet(lpOther) == false)
		{
			return;
		}

		PMSG_PARTYREQUEST Ask{};
		Ask.NumberH = lpOther->m_iIndex >> 8;
		Ask.NumberL = lpOther->m_iIndex & 0xFF;
		int iBefore = lpOther->Count(0x40);
		int iAnswers = this->Count(S2C_PARTY_REQUEST_RESULT);
		this->Send(Ask, C2S_PARTY_REQUEST, true);

		if (lpOther->IsPlaying() == false || this->WaitFor([&] { return lpOther->Count(0x40) != iBefore; }, 5000) == false)
		{
			int iCode = (this->Count(S2C_PARTY_REQUEST_RESULT) != iAnswers) ? this->Last(S2C_PARTY_REQUEST_RESULT)[3] : -1;
			this->Check("Lập party", false, lpOther->m_strName + " không nhận được lời mời, mã " + std::to_string(iCode) + ". " + this->m_strLastNotice);
			return;
		}

		this->Wait(RandomInt(1000, 2500));
		PMSG_PARTYREQUESTRESULT Yes{};
		Yes.Result = 1;
		Yes.NumberH = this->m_iIndex >> 8;
		Yes.NumberL = this->m_iIndex & 0xFF;
		lpOther->Send(Yes, C2S_PARTY_REQUEST_RESULT, true);
		bool bParty = this->WaitFor([&] { return this->m_Party.size() >= iSize && lpOther->m_Party.size() >= iSize; }, 5000);
		this->Check("Lập party", bParty, this->m_strName + " (level " + std::to_string(this->m_iLevel) + ") và " + lpOther->m_strName + " (level " + std::to_string(lpOther->m_iLevel) + "), danh sách " +
			std::to_string(this->m_Party.size()) + "/" + std::to_string(lpOther->m_Party.size()) + " người" + (bParty ? "" : ". " + lpOther->m_strLastNotice));

		if (bParty == false)
		{
			return;
		}

		this->Say("lập party với " + lpOther->m_strName);
		int iChats = lpOther->Count(0x00);
		this->Chat("~di san cung nhe");
		bool bChat = this->WaitFor([&] { return lpOther->Count(0x00) != iChats; }, 3000);
		this->Check("Chat party", bChat, lpOther->m_strName + (bChat ? " nhận được" : " không nhận được tin"));
	}

	if (this->m_Party.size() < 5 && RandomInt(0, 1) == 0)	// one more
	{
		this->Wait(2000);
		return this->MakeParty();
	}

	this->m_strDoing = "đi săn cùng party";
	this->Hunt(90000);

	if (this->m_Party.size() < 2)
	{
		return;
	}

	PMSG_PARTYDELUSER Leave{};
	strncpy(Leave.szTargetName, this->m_strName.c_str(), 10);

	for (int i = 0; i < (int)this->m_Party.size(); i++)
	{
		if (this->m_Party[i] == this->m_strName)
		{
			Leave.Number = i;
		}
	}

	int iLeft = this->Count(S2C_PARTY_DEL_USER);
	this->Send(Leave, C2S_PARTY_DEL_USER);
	bool bLeft = this->WaitFor([&] { return this->Count(S2C_PARTY_DEL_USER) != iLeft || this->m_Party.size() < 2; }, 5000);
	this->Check("Rời party", bLeft, bLeft ? "Đã rời" : "Bấm rời nhưng vẫn còn trong party");
	this->m_Party.clear();
}

void CBot::FightPlayer()
{
	this->m_strDoing = "PK";
	CBot* lpOther = this->Partner(false, 60);

	for (int i = 0; i < 8 && lpOther != NULL && (lpOther->m_iLevel < 10 || lpOther->m_Party.empty() == false || g_World.IsSafe(lpOther->m_iMap, lpOther->m_iX, lpOther->m_iY)); i++)
	{
		lpOther = this->Partner(false, 60);
	}

	if (lpOther == NULL || this->m_iLevel < 10 || lpOther->m_iLevel < 10 || this->m_Party.empty() == false || lpOther->m_Party.empty() == false || g_World.IsSafe(lpOther->m_iMap, lpOther->m_iX, lpOther->m_iY))
	{
		return;
	}

	SCENE Scene(this, lpOther);

	if (Scene.bReady == false || this->Meet(lpOther) == false)
	{
		return;
	}

	this->Say("đánh nhau với " + lpOther->m_strName + " ở " + g_World.MapName(this->m_iMap));
	int iPk = this->m_iPkLevel;
	int iDeaths = lpOther->m_iDeaths;
	int iMyDeaths = this->m_iDeaths;

	if (this->m_bDead || lpOther->m_bDead || g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY) || g_World.IsSafe(lpOther->m_iMap, lpOther->m_iX, lpOther->m_iY))	// it may have come back to the town meanwhile
	{
		return;
	}

	int iFirstLife = lpOther->m_iLife;
	bool bHurt = false;
	int iHits = 0;

	for (; iHits < 80 && lpOther->IsPlaying() && lpOther->m_iDeaths == iDeaths && this->m_iDeaths == iMyDeaths; iHits++)
	{
		if (this->Distance(lpOther->m_iX, lpOther->m_iY) > 2 && this->WalkTo(lpOther->m_iX, lpOther->m_iY, 2, 5000) == false)
		{
			break;
		}

		int iLife = lpOther->m_iLife;

		if (this->Attack(lpOther->m_iIndex) == false)
		{
			break;
		}

		if (iHits >= 3)	// the other one hits back
		{
			lpOther->AttackNow(this->m_iIndex);
		}

		this->Wait(250);
		bHurt = bHurt || lpOther->m_iLife < iLife;

		if (iHits == 25 && bHurt == false)
		{
			break;
		}
	}

	std::string strFight = this->m_strName + " level " + std::to_string(this->m_iLevel) + " đánh " + lpOther->m_strName + " level " + std::to_string(lpOther->m_iLevel) + " ở " + g_World.MapName(this->m_iMap) + ", " + std::to_string(iHits) + " đòn";
	this->Check("PK gây sát thương", bHurt, strFight + ", máu " + Num(iFirstLife) + " -> " + Num(lpOther->m_iLife));

	if (lpOther->m_iDeaths != iDeaths)
	{
		this->Wait(1500);
		this->Check("PK tính tội", this->m_iPkLevel > 0, strFight + ", giết được, bậc PK " + std::to_string(iPk) + " -> " + std::to_string(this->m_iPkLevel));
	}

	this->Wait(1000);
}

void CBot::Trade()
{
	this->m_strDoing = "giao dịch";
	CBot* lpOther = this->Partner(false);

	if (lpOther == NULL || this->m_iLevel < 6 || lpOther->m_iLevel < 6 || this->m_iMoney < 20000)
	{
		return;
	}

	SCENE Scene(this, lpOther);

	if (Scene.bReady == false || this->Meet(lpOther) == false)
	{
		return;
	}

	int iZen = RandomInt(1, 9) * 1000;
	int iMine = this->m_iMoney;
	int iTheirs = lpOther->m_iMoney;
	int iDied = this->m_iDeaths + lpOther->m_iDeaths;
	PMSG_TRADE_REQUEST Ask{};
	Ask.NumberH = lpOther->m_iIndex >> 8;
	Ask.NumberL = lpOther->m_iIndex & 0xFF;
	int iBefore = lpOther->Count(S2C_TRADE_REQUEST);
	int iAnswers = this->Count(S2C_TRADE_RESPONSE);
	this->Send(Ask, C2S_TRADE_REQUEST, true);

	if (this->WaitFor([&] { return lpOther->Count(S2C_TRADE_REQUEST) != iBefore; }, 5000) == false)
	{
		this->Check("Giao dịch", false, lpOther->m_strName + " không nhận được yêu cầu. " + this->m_strLastNotice);
		return;
	}

	this->Wait(1200);
	PMSG_TRADE_RESPONSE Yes{};
	Yes.Response = 1;
	lpOther->Send(Yes, C2S_TRADE_RESPONSE);

	if (this->Answer(iAnswers, S2C_TRADE_RESPONSE, 5000) == false || this->Last(S2C_TRADE_RESPONSE)[3] != 1)
	{
		this->Check("Giao dịch", false, "Nhận lời nhưng cửa sổ giao dịch không mở. " + this->m_strLastNotice);
		return;
	}

	this->Wait(1200);
	PMSG_TRADE_GOLD Gold{};
	Gold.Money = iZen;
	int iMoneySeen = lpOther->Count(0x3B);
	this->Send(Gold, C2S_TRADE_MONEY);
	bool bSeen = this->WaitFor([&] { return lpOther->Count(0x3B) != iMoneySeen; }, 3000);
	this->Check("Giao dịch: thấy zen đối phương đặt", bSeen, Num(iZen) + " zen");
	this->Wait(5500);	// the OK button is locked for some seconds after a change
	int iResults = this->Count(S2C_TRADE_RESULT);
	PMSG_TRADE_OKBUTTON Ok{};
	Ok.Flag = 1;
	this->Send(Ok, C2S_TRADE_OK, true);
	this->Wait(1000);
	lpOther->Send(Ok, C2S_TRADE_OK, true);
	bool bResult = this->Answer(iResults, S2C_TRADE_RESULT, 6000);
	this->Wait(1500);
	int iCode = bResult ? this->Last(S2C_TRADE_RESULT)[3] : -1;
	bool bMoved = this->m_iMoney == iMine - iZen && lpOther->m_iMoney == iTheirs + iZen;
	bool bDied = this->m_iDeaths + lpOther->m_iDeaths != iDied || this->DiedLately() || lpOther->DiedLately();	// a death takes some zen
	this->Check("Giao dịch", iCode == 1 && (bMoved || bDied), Num(iZen) + " zen, kết quả " + std::to_string(iCode) + ": " + this->m_strName + " " + Num(iMine) + " -> " + Num(this->m_iMoney) + ", " + lpOther->m_strName + " " +
		Num(iTheirs) + " -> " + Num(lpOther->m_iMoney));

	if (iCode != 1)
	{
		BYTE btCancel[3] = { 0xC1, 3, C2S_TRADE_CANCEL };
		this->SendRaw(btCancel, 3, true);
		this->Wait(1000);
	}

	this->Say("giao dịch " + Num(iZen) + " zen với " + lpOther->m_strName);
}

void CBot::TalkAround()
{
	this->m_strDoing = "trò chuyện";
	CBot* lpOther = this->Partner(false);

	if (lpOther == NULL)
	{
		return;
	}

	static const char* Lines[] = { "ae di dau vay", "co ai party khong", "cho hoi duong ra bai", "vua len cap", "ai ban ngoc khong" };
	std::string strText = Lines[RandomInt(0, 4)];
	int iBefore = lpOther->Count(0x02);
	this->Whisper(lpOther->m_strName, strText);
	bool bWhisper = this->WaitFor([&] { return lpOther->Count(0x02) != iBefore; }, 4000);
	if (bWhisper || lpOther->IsPlaying())
	this->Check("Chat riêng", bWhisper, "Gửi cho " + lpOther->m_strName + (bWhisper ? "" : " nhưng không tới. " + this->m_strLastNotice));
	this->Wait(1500);

	if (lpOther->m_iMap == this->m_iMap && this->FindPlayer(lpOther->m_strName) != NULL)
	{
		iBefore = lpOther->Count(0x00);
		this->Chat(strText);
		bool bChat = this->WaitFor([&] { return lpOther->Count(0x00) != iBefore; }, 4000);
		if (bChat || (this->DiedLately() == false && lpOther->DiedLately() == false && lpOther->m_iMap == this->m_iMap && lpOther->Distance(this->m_iX, this->m_iY) < 12))
		this->Check("Chat quanh mình", bChat, lpOther->m_strName + (bChat ? " nghe thấy" : " đứng cạnh nhưng không nghe thấy"));
	}

	this->Wait(1500);
}

void CBot::UseCommands()
{
	this->m_strDoing = "dùng lệnh";
	int iMoney = this->m_iMoney;

	if (iMoney < 1000000000)
	{
		this->Chat("/zen");
		bool bZen = this->WaitFor([&] { return this->m_iMoney > iMoney; }, 5000);
		this->Check("Lệnh /zen (chỉ cho test)", bZen, Num(iMoney) + " -> " + Num(this->m_iMoney) + (bZen ? "" : ". " + this->m_strLastNotice));
		this->Wait(2000);
	}

	if (this->m_iPoints > 0)
	{
		int iPoints = this->m_iPoints;
		int iBefore = this->Count(S2C_NOTICE);
		this->Chat("/addstr 1");
		this->Wait(2500);
		this->Log("/addstr: %d points before, last notice %s", iPoints, this->m_strLastNotice.c_str());
		this->m_iPoints--;
	}
}

// leaves the game and comes back: nothing may be lost
void CBot::Relog()
{
	this->m_strDoing = "thoát ra vào lại";
	this->Wait(3000);

	if (this->m_bDead)
	{
		this->StayAlive();
	}

	int iDeaths = this->m_iDeaths;
	int iLevel = this->m_iLevel;
	int iMoney = this->m_iMoney;
	std::map<int, BAG_ITEM> Bag = this->m_Bag;
	this->m_bBusy = true;
	this->Say("thoát ra vào lại");
	this->m_Phase = BOT_PHASE_OFF;
	this->m_Con.Close();
	bool bDied = this->m_iDeaths != iDeaths;
	this->Wait(12000);
	this->m_bBusy = false;

	if (this->Login() == false)
	{
		throw BOT_OFFLINE();
	}

	int iMissing = 0;
	std::string strMissing;

	for (auto& Pair : Bag)
	{
		if (this->m_Bag.count(Pair.first) == 0 || this->m_Bag[Pair.first].iType != Pair.second.iType)
		{
			iMissing++;
			strMissing += " " + g_World.ItemName(Pair.second.iType) + " ô " + std::to_string(Pair.first) + ";";
		}
		else if (Pair.first >= 12 && (this->m_Bag[Pair.first].iLevel != Pair.second.iLevel || this->m_Bag[Pair.first].Option() != Pair.second.Option() || (g_World.m_Items[Pair.second.iType].iOverlap && this->m_Bag[Pair.first].iDurability != Pair.second.iDurability)))
		{
			iMissing++;
			strMissing += " " + g_World.ItemName(Pair.second.iType) + " ô " + std::to_string(Pair.first) + " đổi +" + std::to_string(Pair.second.iLevel) + "/" + std::to_string(Pair.second.Option()) + "/" + std::to_string(Pair.second.iDurability) + " thành +" +
				std::to_string(this->m_Bag[Pair.first].iLevel) + "/" + std::to_string(this->m_Bag[Pair.first].Option()) + "/" + std::to_string(this->m_Bag[Pair.first].iDurability) + ";";
		}
	}

	for (auto& Pair : this->m_Bag)	// the server has something the client did not show
	{
		if (Bag.count(Pair.first) == 0)
		{
			iMissing++;
			strMissing += " thừa " + g_World.ItemName(Pair.second.iType) + " ô " + std::to_string(Pair.first) + ";";
		}
	}

	this->Check("Lưu nhân vật khi thoát", this->m_iLevel == iLevel && ((this->m_iMoney == iMoney && iMissing == 0) || bDied), "Level " + std::to_string(iLevel) + " -> " + std::to_string(this->m_iLevel) + ", zen " + Num(iMoney) + " -> " +
		Num(this->m_iMoney) + ", đồ " + std::to_string(Bag.size()) + " -> " + std::to_string(this->m_Bag.size()) + (iMissing ? ", khác:" + strMissing : ""));
}

// ---------------------------------------------------------------- equipment

void CBot::PutOnItems()
{
	for (int iTry = 0; iTry < 4 && this->m_bDead == false; iTry++)
	{
		int iPos = -1;

		for (auto& Pair : this->m_Bag)
		{
			int iType = Pair.second.iType;

			if (Pair.first < 12 || Pair.first >= 236 || iType / 512 > 11 || CanWear(*this, iType, (Pair.second.btInfo[1] & 3) | (Pair.second.btInfo[3] & 0x40) >> 4) == false)
			{
				continue;
			}

			int iSlot = g_World.m_Items[iType].iSlot;

			if ((iType == ITEMGET(4, 7) || iType == ITEMGET(4, 15)) && (this->m_Bag.count(0) == 0 || AmmoOf(this->m_Bag[0].iType) != iType))
			{
				continue;
			}

			if (iType / 512 == 6 && this->m_Bag.count(0) != 0 && AmmoOf(this->m_Bag[0].iType) != 0)	// the other hand of a bow is for its arrows
			{
				continue;
			}

			if (iSlot < 0 || iSlot > 6 || this->m_Bag.count(iSlot) != 0 || (iSlot == 1 && this->m_Bag.count(0) && g_World.m_Items[this->m_Bag[0].iType].bTwoHand) ||
				(iSlot == 0 && this->m_Bag.count(1) && g_World.m_Items[iType].bTwoHand))
			{
				continue;
			}

			iPos = Pair.first;
			break;
		}

		if (iPos < 0)
		{
			return;
		}

		BAG_ITEM Item = this->m_Bag[iPos];
		int iSlot = g_World.m_Items[Item.iType].iSlot;
		PMSG_INVENTORYITEMMOVE Move{};
		Move.source_item_num = iPos;
		memcpy(Move.sItemInfo, Item.btInfo, MAX_ITEM_INFO);
		Move.target_item_num = iSlot;
		int iBefore = this->Count(S2C_ITEM_MOVE_RESULT);
		this->Send(Move, C2S_INVENTORY_ITEM_MOVE);
		bool bAnswer = this->Answer(iBefore, S2C_ITEM_MOVE_RESULT, 3000);
		int iResult = bAnswer ? this->Last(S2C_ITEM_MOVE_RESULT)[4] : -1;

		if (iResult == 0)
		{
			this->m_Bag.erase(iPos);
			this->m_Bag[iSlot] = Item;
		}

		if (iResult != 0 && this->m_bDead)	// killed in the middle
		{
			return;
		}

		if (this->Check("Mặc đồ", iResult == 0, g_World.ItemName(Item.iType) + " +" + std::to_string(Item.iLevel) + " từ ô " + std::to_string(iPos) + " vào ô " + std::to_string(iSlot) + ", kết quả " + std::to_string(iResult) +
			", sức mạnh " + std::to_string(this->m_iStats[0]) + ", nhanh nhẹn " + std::to_string(this->m_iStats[1]) + ", năng lượng " + std::to_string(this->m_iStats[3])) == false)
		{
			return;
		}

		this->Wait(700);
	}
}

// ---------------------------------------------------------------- Lua windows

#pragma pack(push, 1)
struct BOT_LUA_OPEN { PBMSG_HEAD2 h; WORD wWindow; DWORD dwParam; };
struct BOT_LUA_USE { PWMSG_HEAD2 h; WORD wWindow; DWORD dwParam; DWORD dwDataLen; BYTE Data[16]; };
#pragma pack(pop)

bool CBot::LuaOpen(int iWindow)
{
	BOT_LUA_OPEN Msg{};
	Msg.wWindow = iWindow;
	int iBefore = this->m_LuaCount[1];
	this->SendSub(Msg, 0xFA, 0x31);
	return this->WaitFor([&] { return this->m_LuaCount[1] != iBefore; }, 6000);
}

int CBot::LuaUse(int iWindow, int iAction, const std::vector<BYTE>& Data)
{
	BOT_LUA_USE Msg{};
	int iSize = 15 + (int)Data.size();
	Msg.h.c = 0xC2;
	Msg.h.sizeL = iSize;
	Msg.h.headcode = 0xFA;
	Msg.h.subcode = 0x31;
	Msg.wWindow = iWindow;
	Msg.dwParam = iAction;
	Msg.dwDataLen = (DWORD)Data.size();

	if (Data.empty() == false)
	{
		memcpy(Msg.Data, &Data[0], Data.size());
	}

	int iBefore = this->m_LuaCount[iAction];
	this->SendRaw((BYTE*)&Msg, iSize, false);

	if (this->WaitFor([&] { return this->m_LuaCount[iAction] != iBefore; }, 6000) == false)
	{
		return -1;
	}

	this->Wait(600);	// the new state comes right after the answer
	return this->m_LuaUse[iAction][11];
}

// Plugins\LuaAPI\Windows\SkinShop.lua: buys a skin, wears it, takes it off
// ---------------------------------------------------------------- errors that were found and must not come back

bool CBot::InviteToParty(CBot* lpOther, const std::string& strFeature)
{
	PMSG_PARTYREQUEST Ask{};
	Ask.NumberH = lpOther->m_iIndex >> 8;
	Ask.NumberL = lpOther->m_iIndex & 0xFF;
	int iBefore = lpOther->Count(0x40);
	int iAnswers = this->Count(S2C_PARTY_REQUEST_RESULT);
	this->Send(Ask, C2S_PARTY_REQUEST, true);
	bool bAsked = this->WaitFor([&] { return lpOther->Count(0x40) != iBefore; }, 5000);

	if (bAsked == false)
	{
		int iCode = (this->Count(S2C_PARTY_REQUEST_RESULT) != iAnswers) ? this->Last(S2C_PARTY_REQUEST_RESULT)[3] : -1;
		return this->Check(strFeature, false, lpOther->m_strName + " không nhận được lời mời, mã " + std::to_string(iCode));
	}

	this->Wait(1000);
	lpOther->m_iPartyFrom = -1;
	PMSG_PARTYREQUESTRESULT Yes{};
	Yes.Result = 1;
	Yes.NumberH = this->m_iIndex >> 8;
	Yes.NumberL = this->m_iIndex & 0xFF;
	lpOther->Send(Yes, C2S_PARTY_REQUEST_RESULT, true);
	bool bParty = this->WaitFor([&] { return this->m_Party.size() >= 2 && lpOther->m_Party.size() >= 2; }, 5000);
	return this->Check(strFeature, bParty, this->m_strName + " mời " + lpOther->m_strName);
}

bool CBot::LeaveParty()
{
	PMSG_PARTYDELUSER Leave{};
	strncpy(Leave.szTargetName, this->m_strName.c_str(), 10);

	for (int i = 0; i < (int)this->m_Party.size(); i++)
	{
		Leave.Number = (this->m_Party[i] == this->m_strName) ? i : Leave.Number;
	}

	int iLeft = this->Count(S2C_PARTY_DEL_USER);
	this->Send(Leave, C2S_PARTY_DEL_USER);
	bool bLeft = this->WaitFor([&] { return this->Count(S2C_PARTY_DEL_USER) != iLeft || this->m_Party.size() < 2; }, 5000);
	this->m_Party.clear();
	return bLeft;
}

void CBot::RepeatOldErrors()
{
	this->m_strDoing = "thử lại lỗi cũ";
	this->Wait(6000);

	if (this->m_Party.empty() == false)	// the party of the last visit
	{
		this->LeaveParty();
		this->Wait(3000);
		this->m_Party.clear();
	}

	CBot* lpOther = NULL;

	for (CBot* lpBot : g_Bots)
	{
		lpOther = (lpBot->m_iNumber == 3 - this->m_iNumber) ? lpBot : lpOther;
	}

	// a warp right after another packet: the key of the client and of the server must stay the same
	int iFrom = this->FindBagItem(ITEMGET(13, 140));

	if (iFrom >= 0 && this->m_iLevel >= 10 && this->FindFreePlace(ITEMGET(13, 140)) >= 0)
	{
		int iMap = (this->m_iMap == 0) ? 3 : 0;
		const WORLD_WARP* lpWarp = NULL;

		for (const WORLD_WARP& Warp : g_World.m_Warps)
		{
			lpWarp = (Warp.iMap == iMap && lpWarp == NULL) ? &Warp : lpWarp;
		}

		this->MoveItem(iFrom, this->FindFreePlace(ITEMGET(13, 140)));	// starts the 300 ms of PacketCheckTime
		this->m_dwMapKey = g_KeyGenerater.GenerateKeyValue(this->m_dwMapKey);
		PMSG_REQ_MAPMOVE Msg{};
		Msg.dwBlockKey = this->m_dwMapKey;
		Msg.wMapIndex = lpWarp->iIndex;
		Msg.btEventType = 0xFF;
		int iAnswers = this->Count(0x8E, 3);
		this->SendSub(Msg, 0x8E, 0x02);
		this->Answer(iAnswers, 0x8E, 3000, 3);
		this->Wait(3000);

		if (this->m_iMap != iMap)
		{
			this->Check("Lỗi cũ: kẹt dịch chuyển", this->WarpTo(iMap), "Bấm M ngay sau khi chuyển đồ, rồi bấm lại");
		}
	}

	if (this->m_iNumber == 2)	// waits for the other one
	{
		this->m_bHunting = true;
		this->WaitFor([&] { return this->m_bHold; }, 60000);
		this->Hold();
		this->m_bHunting = false;
		return;
	}

	if (this->WaitFor([&] { return lpOther->IsPlaying() && lpOther->m_bHunting; }, 60000) == false)
	{
		return;
	}

	SCENE Scene(this, lpOther);

	if (Scene.bReady == false || this->Meet(lpOther) == false)
	{
		this->Log("the two bots did not meet");
		return;
	}

	if (this->InviteToParty(lpOther, "Lập party"))
	{
		this->Wait(1500);
		this->Check("Rời party", this->LeaveParty(), "Trưởng nhóm tự rời");	// the leader goes
		this->Wait(2500);
		lpOther->LeaveParty();
		this->Wait(2500);
		lpOther->m_Party.clear();
		this->m_Party.clear();
		int iBefore = this->Count(0x40);
		PMSG_PARTYREQUEST Ask{};
		Ask.NumberH = this->m_iIndex >> 8;
		Ask.NumberL = this->m_iIndex & 0xFF;
		int iAnswers = lpOther->Count(S2C_PARTY_REQUEST_RESULT);
		lpOther->Send(Ask, C2S_PARTY_REQUEST, true);
		bool bAsked = this->WaitFor([&] { return this->Count(0x40) != iBefore; }, 5000);
		this->Check("Lỗi cũ: trưởng nhóm cũ không vào được party", bAsked, bAsked ? "Được mời lại bình thường" : "Mã " + std::to_string(lpOther->Count(S2C_PARTY_REQUEST_RESULT) != iAnswers ? lpOther->Last(S2C_PARTY_REQUEST_RESULT)[3] : -1));

		if (bAsked)
		{
			this->Wait(800);
			this->m_iPartyFrom = -1;
			PMSG_PARTYREQUESTRESULT Yes{};
			Yes.Result = 1;
			Yes.NumberH = lpOther->m_iIndex >> 8;
			Yes.NumberL = lpOther->m_iIndex & 0xFF;
			this->Send(Yes, C2S_PARTY_REQUEST_RESULT, true);
			this->WaitFor([&] { return this->m_Party.size() >= 2; }, 5000);
			this->Wait(1500);
			this->LeaveParty();
			lpOther->LeaveParty();
			this->Wait(1500);
			lpOther->m_Party.clear();
		}
	}
}

void CBot::SkinShop()
{
	static const struct { int iSkin; int iOption; int iPrice; int iCoin; const char* lpszText; } Offers[] =
	{
		{ 4, 0, 5000000, 0, "Hound 12 giờ, 5.000.000 zen" },
		{ 3, 0, 1500, 3, "skin 3 ngày, 1.500 Ruud" },
	};

	this->m_strDoing = "SkinShop";

	if (this->Check("SkinShop: mở cửa sổ", this->LuaOpen(20), "Ctrl+S") == false)
	{
		return;
	}

	int iOffer = RandomInt(0, 1);

	if (this->m_i64Coin[Offers[iOffer].iCoin] < Offers[iOffer].iPrice)
	{
		__int64 i64Before = this->m_i64Coin[Offers[iOffer].iCoin];
		this->Chat(iOffer == 0 ? "/zen" : "/ruud");	// only while the test commands are on
		this->Wait(3000);
		this->LuaOpen(20);
		this->Log("test command: %lld -> %lld", i64Before, this->m_i64Coin[Offers[iOffer].iCoin]);
	}

	if (this->m_i64Coin[Offers[iOffer].iCoin] < Offers[iOffer].iPrice)
	{
		return;
	}

	this->Wait(RandomInt(1500, 4000));
	std::vector<BYTE> Buy = { (BYTE)Offers[iOffer].iSkin, 0, (BYTE)Offers[iOffer].iOption, 1, 0, 0, 0, (BYTE)Offers[iOffer].iCoin };
	int iResult = this->LuaUse(20, 2, Buy);
	this->Check("SkinShop: chặn giá sai", iResult == 15, std::string(Offers[iOffer].lpszText) + " nhưng gửi giá 1, kết quả " + std::to_string(iResult));
	__int64 i64Coin = this->m_i64Coin[Offers[iOffer].iCoin];
	int iDeaths = this->m_iDeaths;
	memcpy(&Buy[3], &Offers[iOffer].iPrice, 4);
	iResult = this->LuaUse(20, 2, Buy);
	__int64 i64Paid = i64Coin - this->m_i64Coin[Offers[iOffer].iCoin];
	bool bOk = this->Check("SkinShop: mua", iResult == 0 && (i64Paid == Offers[iOffer].iPrice || this->m_iDeaths != iDeaths || this->DiedLately()) && this->m_Skins.count(Offers[iOffer].iSkin), std::string(Offers[iOffer].lpszText) + ", kết quả " + std::to_string(iResult) + ", đã trừ " + Num(i64Paid));

	if (Offers[iOffer].iCoin == 0 && iResult == 0)
	{
		this->m_iMoney = (int)this->m_i64Coin[0];
	}

	if (bOk == false)
	{
		return;
	}

	this->Wait(1500);
	iResult = this->LuaUse(20, 3, { (BYTE)Offers[iOffer].iSkin, 0 });
	this->Check("SkinShop: mặc", iResult == 0 && this->m_iActiveSkin == Offers[iOffer].iSkin, "Kết quả " + std::to_string(iResult) + ", đang mặc skin " + std::to_string(this->m_iActiveSkin));
	this->Say("mua và mặc skin " + std::to_string(Offers[iOffer].iSkin));
	this->Wait(4000);

	if (RandomInt(0, 2) != 0)
	{
		iResult = this->LuaUse(20, 4, {});
		this->Check("SkinShop: cởi", iResult == 0 && this->m_iActiveSkin == 65535, "Kết quả " + std::to_string(iResult));
	}
}

// ---------------------------------------------------------------- duel

void CBot::Duel()
{
	this->m_strDoing = "thách đấu";
	CBot* lpOther = this->Partner(false);

	if (lpOther == NULL || this->m_iLevel < 30 || lpOther->m_iLevel < 30 || this->m_iMoney < 40000 || lpOther->m_iMoney < 40000 || this->m_iPkLevel > 3 || lpOther->m_iPkLevel > 3 ||
		this->m_Party.empty() == false || lpOther->m_Party.empty() == false)
	{
		return;
	}

	SCENE Scene(this, lpOther);

	if (Scene.bReady == false || this->Meet(lpOther) == false)
	{
		return;
	}

	PMSG_REQ_DUEL_INVITE Ask{};
	Ask.NumberH = lpOther->m_iIndex >> 8;
	Ask.NumberL = lpOther->m_iIndex & 0xFF;
	strncpy(Ask.szName, lpOther->m_strName.c_str(), 10);
	std::string strPair = this->m_strName + " (level " + std::to_string(this->m_iLevel) + ") và " + lpOther->m_strName + " (level " + std::to_string(lpOther->m_iLevel) + ")";
	int iAsked = lpOther->Count(0xAA, 2);
	int iAnswers = this->Count(0xAA, 1);
	this->SendSub(Ask, C2S_DUEL, 1);

	if (this->WaitFor([&] { return lpOther->Count(0xAA, 2) != iAsked; }, 5000) == false)
	{
		int iCode = (this->Count(0xAA, 1) != iAnswers) ? this->Last(0xAA, 1)[4] : -1;
		this->Check("Thách đấu: gửi lời mời", false, strPair + ", mã " + std::to_string(iCode) + ". " + this->m_strLastNotice);
		return;
	}

	this->Check("Thách đấu: gửi lời mời", true, strPair);
	this->Wait(1500);
	int iScores = this->Count(0xAA, 4);
	int iResults = this->Count(0xAA, 0x0C);
	int iMap = this->m_iMap;
	PMSG_ANS_DUEL_ANSWER Yes{};
	Yes.bDuelOK = 1;
	Yes.NumberH = this->m_iIndex >> 8;
	Yes.NumberL = this->m_iIndex & 0xFF;
	lpOther->SendSub(Yes, C2S_DUEL, 2);
	bool bArena = this->WaitFor([&] { return this->m_iMap == 64 && lpOther->m_iMap == 64; }, 10000);

	if (this->Check("Thách đấu: vào sàn", bArena, strPair + ", đang ở " + g_World.MapName(this->m_iMap) + " và " + g_World.MapName(lpOther->m_iMap) + (bArena ? "" : ". " + this->m_strLastNotice)) == false)
	{
		return;
	}

	this->Say("thách đấu với " + lpOther->m_strName);
	this->Wait(7000);	// five seconds of countdown; the start itself is only sent to the spectators
	DWORD dwStart = GetTickCount();
	int iHits = 0;

	while (GetTickCount() - dwStart < 150000 && this->Count(0xAA, 0x0C) == iResults && this->m_iMap == 64 && lpOther->m_iMap == 64 && lpOther->IsPlaying())
	{
		if (this->m_bDead || lpOther->m_bDead || this->Find(lpOther->m_iIndex) == NULL)
		{
			this->Wait(500);
			continue;
		}

		if (this->Distance(lpOther->m_iX, lpOther->m_iY) > 2 && this->WalkTo(lpOther->m_iX, lpOther->m_iY, 2, 6000) == false)
		{
			this->Wait(500);
			continue;
		}

		this->Attack(lpOther->m_iIndex);
		lpOther->AttackNow(this->m_iIndex);
		iHits++;
		this->Wait(100);
	}

	std::vector<BYTE> Score = this->Last(0xAA, 4);
	std::string strScore = Score.size() >= 10 ? std::to_string(Score[8]) + " - " + std::to_string(Score[9]) : "chưa có điểm";
	this->Check("Thách đấu: tính điểm", this->Count(0xAA, 4) != iScores, strPair + ", " + std::to_string(iHits) + " lượt đánh, tỉ số " + strScore);

	if (this->Count(0xAA, 0x0C) == iResults && this->m_iMap == 64)	// long enough: one of them leaves
	{
		PMSG_REQ_DUEL_EXIT Leave{};
		this->SendSub(Leave, C2S_DUEL, 3);
	}

	bool bOut = this->WaitFor([&] { return this->m_iMap != 64 && lpOther->m_iMap != 64; }, 25000);
	this->Check("Thách đấu: rời sàn", bOut, "Từ " + g_World.MapName(iMap) + ", về " + g_World.MapName(this->m_iMap) + " và " + g_World.MapName(lpOther->m_iMap));
	this->Wait(1500);
}

// ---------------------------------------------------------------- events

int CBot::FindTicket(int iType) const
{
	for (auto& Pair : this->m_Bag)
	{
		if (Pair.second.iType == iType && Pair.second.iLevel == 0 && Pair.first >= 12)
		{
			return Pair.first;
		}
	}

	return -1;
}

bool CBot::OpenTab(int iNpcClass, int iTab)
{
	VIEW_OBJECT* lpNpc = this->FindNpc(iNpcClass);

	if (this->m_ShopTabs.count(iTab) != 0 || lpNpc == NULL)
	{
		return this->m_ShopTabs.count(iTab) != 0;
	}

	PMSG_REQ_SHOP_ITEM_LIST Msg{};
	Msg.btUnk3 = 5;
	Msg.btNpcIndexH = lpNpc->iIndex >> 8;
	Msg.btNpcIndexL = lpNpc->iIndex & 0xFF;
	Msg.btTab = iTab;
	this->Send(Msg, C2S_SHOP_OPEN, true);
	return this->WaitFor([&] { return this->m_ShopTabs.count(iTab) != 0; }, 2000);
}

bool CBot::OpenShop(const WORLD_SHOP& Shop)
{
	if (this->GoToMapPoint(Shop.iMap, Shop.x, Shop.y, 3) == false)
	{
		return false;
	}

	this->Wait(1000);
	bool bOpen = this->TalkTo(Shop.iNpc) && this->WaitFor([&] { return this->m_ShopTabs.empty() == false; }, 3000);
	this->Check("Mở shop NPC", bOpen, g_World.MonsterName(Shop.iNpc) + (bOpen ? "" : ": không mở được"));
	this->Wait(1000);
	return bOpen;
}

// from the open shop
bool CBot::BuyItem(const WORLD_SHOP& Shop, int iType, int iLevel, int iTab)
{
	if (this->OpenTab(Shop.iNpc, iTab) == false)
	{
		return this->Check("Mở tab shop", false, g_World.MonsterName(Shop.iNpc) + " tab " + std::to_string(iTab));
	}

	// the server keeps the tab that was asked last
	this->m_ShopTabs.erase(iTab);
	this->OpenTab(Shop.iNpc, iTab);
	this->Wait(400);
	std::vector<BYTE> List = this->m_ShopTabs[iTab];

	for (int i = 0; List.size() > 7 && i < List[5] && 7 + i * 16 + 16 <= (int)List.size(); i++)
	{
		BYTE* e = &List[7 + i * 16];

		if (ItemType(e + 1) != iType || ((e[2] >> 3) & 15) != iLevel)
		{
			continue;
		}

		int iMoney = this->m_iMoney;
		int iHad = this->CountItem(iType);
		int iAnswers = this->Count(S2C_BUY_RESULT);
		PMSG_BUYREQUEST Buy{};
		Buy.Pos = e[0];
		Buy.Tab = iTab;
		Buy.Count = 1;
		this->Send(Buy, C2S_BUY, true);
		this->Answer(iAnswers, S2C_BUY_RESULT, 3000);
		this->Wait(350);
		bool bGot = this->CountItem(iType) > iHad;

		if (bGot == false && this->FindFreePlace(iType) < 0)
		{
			this->Log("no room for %s", g_World.ItemName(iType).c_str());
			return false;
		}

		if (bGot == false && this->m_strLastNotice.find("Not enough Zen") != std::string::npos)
		{
			this->Log("cannot pay for %s with %d zen", g_World.ItemName(iType).c_str(), this->m_iMoney);
			this->m_strLastNotice.clear();
			return false;
		}

		return this->Check("Mua đồ ở NPC", bGot && this->m_iMoney < iMoney, g_World.ItemName(iType) + " +" + std::to_string(iLevel) + " ở " + g_World.MonsterName(Shop.iNpc) + " tab " + std::to_string(iTab) + ": " +
			std::to_string(iHad) + " -> " + std::to_string(this->CountItem(iType)) + ", zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + (bGot ? "" : ". " + this->m_strLastNotice));
	}

	return this->Check("Hàng trong shop", false, g_World.MonsterName(Shop.iNpc) + " tab " + std::to_string(iTab) + " không gửi " + g_World.ItemName(iType) + " +" + std::to_string(iLevel) + " dù file shop có bán");
}

bool CBot::BuyFrom(const WORLD_SHOP& Shop, int iType, int iLevel)
{
	for (const WORLD_SHOP_ITEM& Item : Shop.Items)
	{
		if (Item.iType == iType && Item.iLevel == iLevel)
		{
			bool bGot = this->OpenShop(Shop) && this->BuyItem(Shop, iType, iLevel, Item.iTab);
			this->CloseWindow();
			return bGot;
		}
	}

	return false;
}

int CBot::FindFreePlace(int iType) const	// 8 x 8 places from 12 on, then 8 x 4 for every Magic Backpack
{
	const WORLD_ITEM& Item = g_World.m_Items[iType];

	for (int iPage = 0; iPage <= this->m_iBagPages; iPage++)
	{
		int iFirst = iPage ? 76 + (iPage - 1) * 32 : 12;
		int iPlaces = iPage ? 32 : 64;
		bool bUsed[64] = {};

		for (auto& Pair : this->m_Bag)
		{
			std::map<int, WORLD_ITEM>::const_iterator Other = g_World.m_Items.find(Pair.second.iType);

			if (Pair.first < iFirst || Pair.first >= iFirst + iPlaces || Other == g_World.m_Items.end())
			{
				continue;
			}

			for (int y = 0; y < Other->second.iHeight; y++)
			{
				for (int x = 0; x < Other->second.iWidth; x++)
				{
					bUsed[min(63, Pair.first - iFirst + y * 8 + x)] = true;
				}
			}
		}

		for (int i = 0; i < iPlaces; i++)
		{
			bool bFree = i % 8 + Item.iWidth <= 8 && i / 8 + Item.iHeight <= iPlaces / 8;

			for (int y = 0; bFree && y < Item.iHeight; y++)
			{
				for (int x = 0; x < Item.iWidth; x++)
				{
					bFree = bFree && bUsed[i + y * 8 + x] == false;
				}
			}

			if (bFree)
			{
				return i + iFirst;
			}
		}
	}

	return -1;
}

bool CBot::MoveItem(int iFrom, int iTo)
{
	if (this->m_Bag.count(iFrom) == 0)
	{
		return false;
	}

	BAG_ITEM Item = this->m_Bag[iFrom];
	PMSG_INVENTORYITEMMOVE Move{};
	Move.source_item_num = iFrom;
	memcpy(Move.sItemInfo, Item.btInfo, MAX_ITEM_INFO);
	Move.target_item_num = iTo;
	this->Pace();
	int iBefore = this->Count(S2C_ITEM_MOVE_RESULT);
	this->Send(Move, C2S_INVENTORY_ITEM_MOVE);

	if (this->Answer(iBefore, S2C_ITEM_MOVE_RESULT, 3000) == false || this->Last(S2C_ITEM_MOVE_RESULT)[4] != 0)
	{
		return false;
	}

	this->m_Bag.erase(iFrom);
	this->m_Bag[iTo] = Item;
	return true;
}

// how good a piece is for this character; 0: cannot wear it
int CBot::ItemScore(int iType, int iLevel, int iOption) const
{
	if (CanWear(*this, iType, iOption) == false)
	{
		return 0;
	}

	const WORLD_ITEM& Item = g_World.m_Items[iType];
	return 10 + Item.iDropLevel + iLevel * 3 + this->WeaponFit(iType);
}

// what a player does with money before going to a better place: weapon, armour and potions of the town shops
void CBot::GearUp()
{
	std::string strBefore = this->m_strDoing;
	this->m_strDoing = "sắm đồ";
	this->m_iGearLevel = this->m_iLevel;
	this->m_dwGear = GetTickCount();
	int iBought = 0;

	for (int i = 0; i < 6 && this->m_iPoints > 0; i++)
	{
		int iPoints = this->m_iPoints;
		this->SpendPoints();

		if (this->m_iPoints == iPoints)
		{
			break;
		}
	}

	for (int iRound = 0; iRound < 4 && this->m_iMoney > 500000; iRound++)
	{
		const WORLD_SHOP* lpBest = NULL;
		int iBest = 0;
		std::map<int, WORLD_SHOP_ITEM> Wanted;

		for (const WORLD_SHOP& Shop : g_World.m_Shops)
		{
			if ((Shop.iMap != 0 && Shop.iMap != 3 && Shop.iMap != 2 && Shop.iMap != 51) || Shop.strFile.find("Tester") != std::string::npos)
			{
				continue;
			}

			std::map<int, WORLD_SHOP_ITEM> List;
			int iScore = 0;

			for (const WORLD_SHOP_ITEM& Item : Shop.Items)
			{
				int iSlot = g_World.m_Items[Item.iType].iSlot;
				int iNew = (Item.iType / 512 <= 11 && iSlot >= 0 && iSlot <= 6) ? this->ItemScore(Item.iType, Item.iLevel, Item.iOption) : 0;

				if (iNew == 0 || (iSlot == 1 && this->m_Bag.count(0) && g_World.m_Items[this->m_Bag[0].iType].bTwoHand) || (iSlot == 0 && g_World.m_Items[Item.iType].bTwoHand && this->m_Bag.count(1)))
				{
					continue;
				}

				if (Item.iType / 512 == 6 && this->m_Bag.count(0) && AmmoOf(this->m_Bag[0].iType) != 0)	// the other hand of a bow is for its arrows
				{
					continue;
				}

				int iOld = this->m_Bag.count(iSlot) ? this->GearScore(this->m_Bag[iSlot]) : 0;
				int iSame = List.count(iSlot) ? this->ItemScore(List[iSlot].iType, List[iSlot].iLevel, List[iSlot].iOption) : 0;

				if (iNew > iOld + 8 && iNew > iSame)
				{
					iScore += iNew - max(iOld, iSame);
					List[iSlot] = Item;
				}
			}

			if (iScore > iBest)
			{
				iBest = iScore;
				lpBest = &Shop;
				Wanted = List;
			}
		}

		if (lpBest == NULL || this->OpenShop(*lpBest) == false)
		{
			break;
		}

		this->SellJunk();
		std::map<int, int> Got;	// slot, place in the bag

		for (auto& Pair : Wanted)
		{
			std::set<int> Before;

			for (auto& Item : this->m_Bag)
			{
				Before.insert(Item.first);
			}

			// room for the new piece and then for the old one, else it is bought again and again and never worn
			int iPlace = this->FindFreePlace(Pair.second.iType);
			bool bRoom = iPlace >= 0;

			if (bRoom && this->m_Bag.count(Pair.first))
			{
				this->m_Bag[iPlace].iType = Pair.second.iType;
				bRoom = this->FindFreePlace(this->m_Bag[Pair.first].iType) >= 0;
				this->m_Bag.erase(iPlace);
			}

			if (bRoom == false)
			{
				this->Log("no room in the bag to change %s", g_World.ItemName(Pair.second.iType).c_str());
				continue;
			}

			if (this->BuyItem(*lpBest, Pair.second.iType, Pair.second.iLevel, Pair.second.iTab) == false)
			{
				break;
			}

			int iPos = -1;

			for (auto& Item : this->m_Bag)
			{
				iPos = (Before.count(Item.first) == 0 && Item.second.iType == Pair.second.iType) ? Item.first : iPos;
			}

			if (iPos < 0)
			{
				continue;
			}

			iBought++;
			Got[Pair.first] = iPos;
		}

		this->CloseWindow();	// nothing can be put on while the shop is open
		this->Wait(700);

		for (auto& Pair : Got)
		{
			int iPos = Pair.second;

			if (this->m_Bag.count(Pair.first))	// the old one goes to the bag
			{
				int iFree = this->FindFreePlace(this->m_Bag[Pair.first].iType);
				bool bOff = iFree >= 0 && this->MoveItem(Pair.first, iFree);

				if (iFree >= 0)
				{
					this->Check("Cởi đồ", bOff, "Ô " + std::to_string(Pair.first) + " sang ô túi " + std::to_string(iFree));
				}

				if (bOff == false)
				{
					continue;
				}

				this->Wait(400);
			}

			bool bOn = this->MoveItem(iPos, Pair.first);
			this->Check("Mặc đồ", bOn, g_World.ItemName(Wanted[Pair.first].iType) + " +" + std::to_string(Wanted[Pair.first].iLevel) + " vào ô " + std::to_string(Pair.first) + ", level " + std::to_string(this->m_iLevel) + ", sức mạnh " +
				std::to_string(this->m_iStats[0]) + ", nhanh nhẹn " + std::to_string(this->m_iStats[1]) + ", năng lượng " + std::to_string(this->m_iStats[3]));
			this->Wait(400);

			if (bOn == false)
			{
				Got.clear();
				break;
			}
		}

		if (Got.empty())
		{
			break;
		}
	}

	// potions, and arrows for an elf
	if (this->CountItem(ITEMGET(14, 3)) < 40 && this->m_iMoney > 300000)
	{
		const WORLD_SHOP* lpShop = NULL;

		for (const WORLD_SHOP& Shop : g_World.m_Shops)
		{
			if (Shop.iNpc == 242 || Shop.iNpc == 253)
			{
				lpShop = (lpShop == NULL || Shop.iMap == this->m_iMap) ? &Shop : lpShop;
			}
		}

		if (lpShop != NULL && this->OpenShop(*lpShop))
		{
			int iTab = 1;

			for (const WORLD_SHOP_ITEM& Item : lpShop->Items)
			{
				iTab = (Item.iType == ITEMGET(14, 3) && Item.iLevel == 0) ? Item.iTab : iTab;
			}

			if (this->m_iWantedClass == 2 && this->CountItem(ITEMGET(4, 15)) < 200)
			{
				this->BuyItem(*lpShop, ITEMGET(4, 15), 0, iTab);
			}

			for (int i = 0; i < 25 && this->CountItem(ITEMGET(14, 3)) < 60 && this->m_iMoney > 100000; i++)
			{
				if (this->BuyItem(*lpShop, ITEMGET(14, 3), 0, iTab) == false)
				{
					break;
				}
			}

			this->CloseWindow();
		}
	}

	if (iBought > 0)
	{
		this->Say("sắm " + std::to_string(iBought) + " món đồ, còn " + Num(this->m_iMoney) + " zen");
	}

	this->m_strDoing = strBefore;
}

// fights whatever comes, and goes forward when nothing is near
void CBot::EventHunt(const WORLD_EVENT& Event, int iMsec)
{
	DWORD dwNear = GetTickCount();	// Chaos Castle: the last time somebody stood in the middle
	DWORD dwStart = GetTickCount();
	int iMap = this->m_iMap;
	std::map<int, DWORD> Ignore;

	while (GetTickCount() - dwStart < (DWORD)iMsec && this->m_iMap == iMap)
	{
		this->Wait(20);

		if (this->m_bDead)
		{
			this->StayAlive();
			continue;
		}

		this->StayAlive();

		if (Event.Type == EVENT_CHAOS_CASTLE && (int)(GetTickCount() - this->m_dwFightOpen) < 0)	// still the waiting room
		{
			this->Wait(500);
			continue;
		}

		VIEW_OBJECT* lpTarget = NULL;

		// Blood Castle after the last monster (C1 9B: no number to kill any more): door, statue, weapon, Archangel
		const std::vector<BYTE>& vtState = this->Last(0x9B);
		bool bForward = Event.Type == EVENT_BLOOD_CASTLE && vtState.size() >= 10 && vtState[6] == 0xFF && vtState[7] == 0xFF;

		if (bForward && this->FindTicket(ITEMGET(13, 19)) < 0)
		{
			VIEW_ITEM* lpWeapon = NULL;

			for (auto& Pair : this->m_Ground)
			{
				lpWeapon = (Pair.second.iType == ITEMGET(13, 19)) ? &Pair.second : lpWeapon;
			}

			if (lpWeapon != NULL)
			{
				this->Log("the weapon lies at (%d,%d)", lpWeapon->x, lpWeapon->y);
				this->WalkTo(lpWeapon->x, lpWeapon->y, 1, 15000);
				lpWeapon->bTried = false;
				this->PickUp(ITEMGET(13, 19));
				this->Wait(300);
				continue;
			}

			for (int iClass = 131; iClass <= 134 && lpTarget == NULL; iClass++)
			{
				VIEW_OBJECT* lpObject = this->FindNpc(iClass);
				lpTarget = (lpObject != NULL && lpObject->bDead == false && (Ignore.count(lpObject->iIndex) == 0 || GetTickCount() - Ignore[lpObject->iIndex] > 3000)) ? lpObject : NULL;
			}

			if (lpTarget == NULL)
			{
				int iTo = (this->m_iY < 69) ? min(72, this->m_iY + 9) : 92;	// the door stands at (14,75), the statue at (14,95)

				if (this->WalkTo(14, iTo, 2, 9000) == false)
				{
					this->Log("cannot go on from (%d,%d) to (14,%d)", this->m_iX, this->m_iY, iTo);
					this->Wait(1500);
				}

				continue;
			}
		}
		else if (bForward)
		{
			VIEW_OBJECT* lpAngel = this->FindNpc(232);

			if (lpAngel == NULL)
			{
				this->WalkTo(14, 12, 2, 60000);
				this->Wait(300);
				continue;
			}

			int iGifts = (int)this->m_Gifts.size();
			this->WalkTo(lpAngel->x, lpAngel->y, 2, 30000);
			this->TalkTo(232);	// he answers with the end of the quest, not with a window
			this->Wait(3000);
			bool bTaken = this->FindTicket(ITEMGET(13, 19)) < 0;
			this->Check("Blood Castle: trả vũ khí", bTaken, std::string(bTaken ? "Archangel nhận" : "Archangel không nhận") + ", quà mới " + std::to_string(this->m_Gifts.size() - iGifts));
			continue;
		}

		bool bChosen = lpTarget != NULL;

		for (auto& Pair : this->m_View)
		{
			if (bChosen)
			{
				break;
			}

			VIEW_OBJECT& Object = Pair.second;
			bool bEnemy = Event.Type == EVENT_CHAOS_CASTLE || Object.bPlayer == false || (Event.Type == EVENT_TEAMS && this->m_Friends.count(Object.strName) == 0 && std::find(this->m_Party.begin(), this->m_Party.end(), Object.strName) == this->m_Party.end());

			if (bEnemy == false || Object.strName == this->m_strName || Object.bNpc || Object.bDead || Object.iClass == 232 || (Object.iClass >= 658 && Object.iClass <= 668) || (Ignore.count(Object.iIndex) && GetTickCount() - Ignore[Object.iIndex] < 20000) || this->Distance(Object.x, Object.y) > 12)
			{
				continue;
			}

			if (this->m_iHoldX > 0 && max(abs(Object.x - this->m_iHoldX), abs(Object.y - this->m_iHoldY)) > ((Event.Type == EVENT_CHAOS_CASTLE && GetTickCount() - dwNear < 6000) ? 4 : 14))
			{
				continue;
			}

			if (lpTarget == NULL || this->Distance(Object.x, Object.y) < this->Distance(lpTarget->x, lpTarget->y))
			{
				lpTarget = &Object;
			}
		}

		if (lpTarget == NULL)
		{
			POINT_XY Point = { this->m_iX, this->m_iY };
			bool bPoint = false;

			if (this->m_iHoldX > 0)
			{
				if (this->Distance(this->m_iHoldX, this->m_iHoldY) <= (Event.Type == EVENT_CHAOS_CASTLE ? 1 : 4) || this->WalkTo(this->m_iHoldX, this->m_iHoldY, 3, 9000) == false)
				{
					this->Wait(300);
				}

				this->PickUp();
				continue;
			}

			if (Event.Type == EVENT_TEAMS)	// towards the other side
			{
				CBot* lpEnemy = NULL;

				for (CBot* lpBot : g_Bots)
				{
					bool bOther = lpBot != this && lpBot->m_iMap == iMap && lpBot->m_bDead == false && this->m_Friends.count(lpBot->m_strName) == 0 && std::find(this->m_Party.begin(), this->m_Party.end(), lpBot->m_strName) == this->m_Party.end();
					lpEnemy = (bOther && (lpEnemy == NULL || this->Distance(lpBot->m_iX, lpBot->m_iY) < this->Distance(lpEnemy->m_iX, lpEnemy->m_iY))) ? lpBot : lpEnemy;
				}

				if (lpEnemy != NULL && this->WalkTo(lpEnemy->m_iX, lpEnemy->m_iY, 6, 9000))
				{
					continue;
				}
			}

			if (Event.Type == EVENT_BLOOD_CASTLE)	// over the bridge to the gate and the statue
			{
				bPoint = g_World.FindFreePoint(iMap, 14, min(95, this->m_iY + 9), 3, Point);
			}
			else
			{
				bPoint = g_World.FindFreePoint(iMap, this->m_iX, this->m_iY, 10, Point);
			}

			if (bPoint == false || this->WalkTo(Point.x, Point.y, 1, 8000) == false)
			{
				this->Wait(700);
			}

			this->PickUp();
			continue;
		}

		dwNear = (max(abs(lpTarget->x - this->m_iHoldX), abs(lpTarget->y - this->m_iHoldY)) <= 4) ? GetTickCount() : dwNear;
		this->Log("event target %s (%d,%d) from (%d,%d) life %d", lpTarget->strName.c_str(), lpTarget->x, lpTarget->y, this->m_iX, this->m_iY, this->m_iLife);
		int iTarget = lpTarget->iIndex;
		bool bMagic = std::find(this->m_Skills.begin(), this->m_Skills.end(), 17) != this->m_Skills.end() && this->m_iMana > 10;

		bool bSafe = g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY);	// no attack out of the safe tiles

		if (this->WalkTo(lpTarget->x, lpTarget->y, (bMagic && bSafe == false) ? 5 : 2, 6000) == false || g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY))
		{
			Ignore[iTarget] = GetTickCount();
			continue;
		}

		for (int i = 0; i < 25 && this->m_iMap == iMap && this->m_bDead == false; i++)
		{
			VIEW_OBJECT* lpNow = this->Find(iTarget);

			if (lpNow == NULL || lpNow->bDead || this->Distance(lpNow->x, lpNow->y) > (bMagic ? 6 : 3) || this->Attack(iTarget) == false)
			{
				break;
			}

			this->StayAlive();
		}

		if (this->FreeSpace())
		{
			this->PickUp();
		}
	}
}

bool CBot::VisitEvent()
{
	SYSTEMTIME t;
	GetLocalTime(&t);
	int iNow = t.wHour * 60 + t.wMinute;
	int iTotal = this->m_iLevel + this->m_iMasterLevel;

	for (const WORLD_EVENT& Event : g_World.m_Events)
	{
		int iStart = -1;

		for (int i : Event.Starts)
		{
			int iLeft = (i - iNow + 1440) % 1440;
			iStart = (iLeft > 1 && iLeft <= Event.iOpen + 4) ? iLeft : iStart;
		}

		int iRoom = -1;

		for (int i = 0; i < (int)Event.Levels.size(); i++)
		{
			iRoom = (iTotal >= Event.Levels[i].first && iTotal <= Event.Levels[i].second) ? i : iRoom;
		}

		std::map<int, int>::const_iterator Full = this->m_FullDay.find(Event.Type);

		if ((Full != this->m_FullDay.end() && Full->second == t.wDay) || iStart < 0 || iRoom < 0 || this->m_iPkLevel > 3 || this->m_iMoney < 300000 || this->m_iPort != g_Config.iPort)
		{
			continue;
		}

		this->m_strDoing = "đi " + Event.strName;
		this->m_bBusy = true;
		this->Say("chuẩn bị vào " + Event.strName + " " + std::to_string(iRoom + 1) + ", còn " + std::to_string(iStart) + " phút");

		struct FREE { CBot* p; ~FREE() { p->m_bBusy = false; } } Free = { this };

		if (iStart >= 4 && this->m_dwTestShop == 0)	// the box of the test shop makes the difference between a round and a death
		{
			this->VisitTestShop();
			this->m_strDoing = "đi " + Event.strName;
		}

		if (iStart > Event.iOpen)
		{
			this->GearUp();
			this->m_strDoing = "đi " + Event.strName;
		}

		if (this->FindTicket(Event.iTicket) < 0)
		{
			if (this->FindFreePlace(Event.iTicket) < 0)
			{
				this->DropJunk();
			}

			for (const WORLD_SHOP& Shop : g_World.m_Shops)
			{
				if (Shop.strFile.find("Tester") != std::string::npos && this->BuyFrom(Shop, Event.iTicket, 0))
				{
					break;
				}
			}
		}

		int iTicket = this->FindTicket(Event.iTicket);

		if (iTicket < 0)
		{
			this->Say("không có vé " + Event.strName);
			return false;
		}

		if (Event.iNpc != 0)
		{
			const WORLD_SPAWN* lpPlace = NULL;

			for (const WORLD_SPAWN& Place : g_World.m_NpcPlaces)
			{
				lpPlace = (Place.iMonster == Event.iNpc && lpPlace == NULL) ? &Place : lpPlace;
			}

			if (lpPlace == NULL || this->GoToMapPoint(lpPlace->iMap, lpPlace->x1, lpPlace->y1, 3) == false)
			{
				this->Log("no way to the NPC of %s", Event.strName.c_str());
				return false;
			}
		}

		this->m_dwRepair = 0;
		this->RepairGear();	// broken armour gives no defence

		// the gate opens some minutes before the start
		this->WaitFor([&] { SYSTEMTIME n; GetLocalTime(&n); return (iNow + iStart - (n.wHour * 60 + n.wMinute) + 1440) % 1440 < Event.iOpen; }, 240000);
		this->Wait(RandomInt(2000, 9000));
		iTicket = this->FindTicket(Event.iTicket);
		int iHead = (Event.Type == EVENT_DEVIL_SQUARE) ? S2C_DEVILSQUARE_MOVE : (Event.Type == EVENT_BLOOD_CASTLE) ? S2C_BLOODCASTLE_ENTER_RESULT : 0xAF;
		int iSub = (Event.Type == EVENT_CHAOS_CASTLE) ? 1 : 0;

		if (Event.iNpc == 0 && g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY) == false)	// the ticket works in a safe zone only, the server does not answer elsewhere
		{
			if (this->GoToMapPoint(0, 135, 126, 4) == false || g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY) == false)
			{
				this->Log("no way to a safe zone for the ticket of %s", Event.strName.c_str());
				return false;
			}

			iTicket = this->FindTicket(Event.iTicket);
		}

		bool bTalk = Event.iNpc == 0 || this->TalkTo(Event.iNpc);

		for (int i = 0; i < 12 && bTalk == false; i++)	// Charon says so while the gate is still closed (41:53 ... 3)
		{
			this->Wait(5000);
			bTalk = this->TalkTo(Event.iNpc);
		}

		if (bTalk == false)
		{
			this->Check("Vào " + Event.strName, false, g_World.MonsterName(Event.iNpc) + " không trả lời");
			return false;
		}

		this->Wait(1500);
		int iAnswers = this->Count(iHead, iSub);
		int iWaiting = this->Count(0xEF, 0x09);

		if (Event.Type == EVENT_CHAOS_CASTLE)
		{
			this->LeaveOldParty();	// who waits in a party without its leader is refused (EF:09)
			PMSG_REQ_MOVECHAOSCASTLE Msg{};
			Msg.iChaosCastleNumber = iRoom + 1;
			Msg.iItemPos = iTicket;
			this->SendSub(Msg, C2S_CHAOSCASTLE, 1);
		}
		else
		{
			PMSG_REQ_MOVEDEVILSQUARE Msg{};	// Blood Castle: the same two bytes
			Msg.SquareNumber = iRoom;
			Msg.InvitationItemPos = iTicket + ((Event.Type == EVENT_DEVIL_SQUARE) ? 12 : 0);	// GCReqmoveDevilSquare takes 12 off, the client adds them
			this->Send(Msg, (Event.Type == EVENT_DEVIL_SQUARE) ? C2S_DEVILSQUARE_MOVE : C2S_BLOODCASTLE_ENTER);
		}

		bool bThere = this->WaitFor([&] { return Event.Maps.count(this->m_iMap) != 0; }, 25000);
		int iCode = (this->Count(iHead, iSub) != iAnswers) ? this->Last(iHead, iSub)[iSub ? 4 : 3] : -1;
		std::string strText = Event.strName + " " + std::to_string(iRoom + 1) + ", level " + std::to_string(iTotal) + ", mã trả lời " + std::to_string(iCode);

		if (bThere == false && iCode == 5)
		{
			this->Say(Event.strName + " " + std::to_string(iRoom + 1) + " đã đủ người");
			this->CloseWindow();
			return false;
		}

		if (bThere == false && iCode == (Event.Type == EVENT_DEVIL_SQUARE ? 8 : 11))	// CEventMapPoint::CheckEnterLimit
		{
			this->m_FullDay[Event.Type] = t.wDay;
			this->Say("hết lượt " + Event.strName + " trong ngày");
			this->CloseWindow();
			return false;
		}

		if (bThere == false && this->Count(0xEF, 0x09) != iWaiting)
		{
			this->Say("chưa vào được " + Event.strName + ": còn trong party cũ, các thành viên không có mặt");
			this->CloseWindow();
			return false;
		}

		if (this->Check("Vào " + Event.strName, bThere, strText + (bThere ? "" : ", không vào được. " + this->m_strLastNotice)) == false)
		{
			this->CloseWindow();
			return false;
		}

		this->Say("đã vào " + Event.strName + " " + std::to_string(iRoom + 1));
		this->m_strDoing = "ở trong " + Event.strName;
		int iKills = this->m_iKills;
		int iLevel = this->m_iLevel;
		UINT64 i64Exp = this->m_i64Exp;
		int iMoney = this->m_iMoney;
		size_t iBag = this->m_Bag.size();
		int iResults = this->Count(0x93);
		int iDeaths = this->m_iDeaths;
		this->m_Gifts.clear();

		if (Event.Type == EVENT_CHAOS_CASTLE)	// the floor breaks away from the edges, and holes open at (32..35,84..87) and (32..35,96..99)
		{
			this->m_iHoldX = 33;
			this->m_iHoldY = 91;
			SYSTEMTIME n;
			GetLocalTime(&n);
			int iLeft = (iNow + iStart - (n.wHour * 60 + n.wMinute) + 1440) % 1440;
			this->m_dwFightOpen = GetTickCount() + (iLeft > 20 ? 0 : max(0, iLeft * 60 - n.wSecond)) * 1000;
		}

		this->EventHunt(Event, (Event.iOpen + Event.iDuration + 4) * 60000);
		this->m_iHoldX = this->m_iHoldY = 0;
		this->Wait(3000);
		std::string strBag;

		for (auto& Pair : this->m_Bag)
		{
			strBag += (Pair.first >= 12 && Pair.second.iType / 512 >= 12) ? " " + g_World.ItemName(Pair.second.iType) + ";" : "";
		}

		std::string strGifts;

		for (const std::string& strGift : this->m_Gifts)
		{
			strGifts += (strGifts.empty() ? "" : ", ") + strGift;
		}


		if (this->m_iDeaths != iDeaths)	// killed: a bad fight, not an error of the server
		{
			this->Say("chết trong " + Event.strName + " " + std::to_string(iRoom + 1) + " sau khi hạ " + std::to_string(this->m_iKills - iKills) + " quái");
			return true;
		}

		this->Check(Event.strName + ": đánh quái", this->m_iKills > iKills || Event.Type == EVENT_CHAOS_CASTLE, std::to_string(this->m_iKills - iKills) + " quái, level " + std::to_string(iLevel) + " -> " + std::to_string(this->m_iLevel) + ", EXP " +
			Num((__int64)(this->m_i64Exp - i64Exp)));
		this->Check(Event.strName + ": bảng kết quả", this->Count(0x93) != iResults || Event.Type == EVENT_CHAOS_CASTLE, "Quà vào Gremory Case: " + (strGifts.empty() ? std::string("không có") : strGifts) + ". Zen " + Num(iMoney) + " -> " + Num(this->m_iMoney) + ", túi " + std::to_string(iBag) + " -> " + std::to_string(this->m_Bag.size()) +
			" món:" + strBag);
		this->Check(Event.strName + ": trở về", Event.Maps.count(this->m_iMap) == 0, "Đang ở " + g_World.MapName(this->m_iMap));
		this->Say("xong " + Event.strName + ", hạ " + std::to_string(this->m_iKills - iKills) + " quái, quà: " + (strGifts.empty() ? "không có" : strGifts));
		return true;
	}

	return false;
}
