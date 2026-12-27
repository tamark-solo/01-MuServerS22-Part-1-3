//////////////////////////////////////////////////////////////////////
// RaffleEvent.cpp
#include "stdafx.h"
#include "RaffleEvent.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "TNotice.h"
#include "Lang.h"
#include "BagManager.h"
#include "GMMng.h"

CRaffleEvent g_RaffleEvent;

CRaffleEvent::CRaffleEvent()
{
	this->m_bEnable = false;
	this->m_iOpenTime = 0;
	this->m_iEndTime = 0;
	this->m_iState = RAFFLE_STATE_NONE;
	this->m_iType = 0;
	this->m_i64RemainMSec = -100;
	this->m_ui64Tick = 0;
	this->m_iNotifyMinute = -1;
	this->m_iCouponNumber = 0;

	InitializeCriticalSection(&this->m_Lock);
}

CRaffleEvent::~CRaffleEvent()
{
	DeleteCriticalSection(&this->m_Lock);
}

static void RaffleReadConfig(pugi::xml_node node, RAFFLE_CONFIG * lpConfig)
{
	lpConfig->iMaxCoupons = node.attribute("MaxCoupons").as_int(-1);
	lpConfig->iUserMaxCouponBuy = node.attribute("UserMaxCouponBuy").as_int(-1);
	lpConfig->iWinnerCount = node.attribute("WinnerCount").as_int(1);
	lpConfig->iRewardItemBag = node.attribute("RewardItemBag").as_int(-1);
	lpConfig->bCouponUnique = node.attribute("CouponUnique").as_bool(false);
	lpConfig->bNumbersInOrder = node.attribute("NumbersInOrder").as_bool(false);
	lpConfig->iNumbersOnCoupon = node.attribute("NumbersOnCoupon").as_int(0);
	lpConfig->iDrawMinNumber = node.attribute("DrawMinNumber").as_int(1);
	lpConfig->iDrawMaxNumber = node.attribute("DrawMaxNumber").as_int(1);
	lpConfig->iPriceType = node.attribute("PriceType").as_int(0);
	lpConfig->iPriceMoney = node.attribute("PriceMoney").as_int(0);
	lpConfig->vtReward.clear();

	if (lpConfig->iNumbersOnCoupon > MAX_RAFFLE_NUMBERS)
	{
		lpConfig->iNumbersOnCoupon = MAX_RAFFLE_NUMBERS;
	}

	if (lpConfig->iDrawMinNumber < 1)
	{
		lpConfig->iDrawMinNumber = 1;
	}

	// the draw takes unique numbers: the range must hold them
	if (lpConfig->iDrawMaxNumber - lpConfig->iDrawMinNumber + 1 < lpConfig->iNumbersOnCoupon)
	{
		lpConfig->iDrawMaxNumber = lpConfig->iDrawMinNumber + lpConfig->iNumbersOnCoupon - 1;
	}

	for (pugi::xml_node reward = node.child("Reward"); reward; reward = reward.next_sibling("Reward"))
	{
		RAFFLE_REWARD Reward;

		Reward.iMinNumbers = reward.attribute("MinNumbers").as_int(0);
		Reward.iMaxNumbers = reward.attribute("MaxNumbers").as_int(0);
		Reward.iItemBag = reward.attribute("ItemBag").as_int(-1);

		lpConfig->vtReward.push_back(Reward);
	}
}

void CRaffleEvent::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_vtSchedule.clear();
	this->m_iState = RAFFLE_STATE_NONE;
	this->ClearCoupons();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("RaffleEvent");

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	pugi::xml_node schedule = main.child("Schedule");

	this->m_iOpenTime = schedule.attribute("OpenTime").as_int(1);
	this->m_iEndTime = schedule.attribute("EndTime").as_int(1);

	for (pugi::xml_node start = schedule.child("Start"); start; start = start.next_sibling("Start"))
	{
		RAFFLE_SCHEDULE Schedule;

		Schedule.iYear = start.attribute("Year").as_int(-1);
		Schedule.iMonth = start.attribute("Month").as_int(-1);
		Schedule.iDay = start.attribute("Day").as_int(-1);
		Schedule.iDayOfWeek = start.attribute("DayOfWeek").as_int(-1);
		Schedule.iHour = start.attribute("Hour").as_int(-1);
		Schedule.iMinute = start.attribute("Minute").as_int(-1);
		Schedule.iSecond = start.attribute("Second").as_int(-1);
		Schedule.iType = start.attribute("Type").as_int(0);

		if (Schedule.iType >= 0 && Schedule.iType < MAX_RAFFLE_TYPE)
		{
			this->m_vtSchedule.push_back(Schedule);
		}
	}

	RaffleReadConfig(main.child("Raffle"), &this->m_Config[RAFFLE_TYPE_RAFFLE]);
	RaffleReadConfig(main.child("Lotto"), &this->m_Config[RAFFLE_TYPE_LOTTO]);
	RaffleReadConfig(main.child("HitOrder"), &this->m_Config[RAFFLE_TYPE_HITORDER]);

	if (this->m_bEnable == true)
	{
		this->SetState(RAFFLE_STATE_IDLE);
	}
}

char * CRaffleEvent::GetText(int iTextID, int iLangID)
{
	return Lang.GetSectionText(iLangID, LANG_SECTION_RAFFLE, iTextID);
}

// the raffle notices of the dump: the Lang section text in each language 0..5, formatted (14064CE80) or copied (14064CE40), and every
// playing user gets the text of its language (14064CF80)
void CRaffleEvent::SendNoticeLangAll(bool bFormat, int iTextID, ...)
{
	NOTICE_LANG Notice;
	memset(&Notice, 0, sizeof(Notice));

	for (int i = 0; i < MAX_NOTICE_LANG; i++)
	{
		if (bFormat == false)
		{
			strncpy(Notice.szNotice[i], this->GetText(iTextID, i), sizeof(Notice.szNotice[i]) - 1);
			continue;
		}

		va_list pArguments;
		va_start(pArguments, iTextID);
		_vsnprintf_s(Notice.szNotice[i], sizeof(Notice.szNotice[i]), _TRUNCATE, this->GetText(iTextID, i), pArguments);
		va_end(pArguments);
	}

	TNotice::SendNoticeLangToAllUser(&Notice);
}

// dump 140473300: coupons and winners of the last event (kept while it ends)
void CRaffleEvent::ClearCoupons()
{
	EnterCriticalSection(&this->m_Lock);

	for (int i = 0; i < MAX_RAFFLE_TYPE; i++)
	{
		this->m_vtCoupon[i].clear();
	}

	this->m_mapWinner.clear();
	this->m_iCouponNumber = 0;

	LeaveCriticalSection(&this->m_Lock);
}

void CRaffleEvent::SetState(int iState)
{
	if (iState < RAFFLE_STATE_NONE || iState > RAFFLE_STATE_END)
	{
		return;
	}

	this->m_iState = iState;

	switch (iState)
	{
		case RAFFLE_STATE_IDLE:
			g_Log.Add("[RaffleEvent] SetState IDLE");
			break;
		case RAFFLE_STATE_CLOSED:
			this->ClearCoupons();
			this->m_iNotifyMinute = -1;
			g_Log.Add("[RaffleEvent][%d] SetState CLOSED", this->m_iType);
			break;
		case RAFFLE_STATE_OPEN:
			this->ClearCoupons();
			this->m_iNotifyMinute = -1;
			this->m_i64RemainMSec = 60000 * (INT64)this->m_iOpenTime;
			this->m_ui64Tick = GetTickCount64();
			g_Log.Add("[RaffleEvent][%d] SetState OPEN", this->m_iType);
			break;
		case RAFFLE_STATE_END:
			this->Draw();
			this->AnnounceWinners();
			this->GiveRewards();
			this->m_i64RemainMSec = 60000 * (INT64)this->m_iEndTime;
			this->m_ui64Tick = GetTickCount64();
			g_Log.Add("[RaffleEvent][%d] SetState END", this->m_iType);
			break;
	}
}

bool CRaffleEvent::UpdateRemainTime()
{
	ULONGLONG ui64Elapsed = GetTickCount64() - this->m_ui64Tick;

	if (ui64Elapsed < 1000)
	{
		return false;
	}

	this->m_i64RemainMSec -= ui64Elapsed;
	this->m_ui64Tick = GetTickCount64();
	return true;
}

void CRaffleEvent::Run()
{
	if (this->m_bEnable == false)
	{
		return;
	}

	switch (this->m_iState)
	{
		case RAFFLE_STATE_IDLE:
			this->ProcStateIdle();
			break;
		case RAFFLE_STATE_CLOSED:
			this->ProcStateClosed();
			break;
		case RAFFLE_STATE_OPEN:
			this->ProcStateOpen();
			break;
		case RAFFLE_STATE_END:
			this->ProcStateEnd();
			break;
	}
}

// dump 140473100: the next start and its type
void CRaffleEvent::ProcStateIdle()
{
	if (this->m_vtSchedule.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[RaffleEvent] No Schedule Time Data - (m_lstEventTime.empty())");
		this->SetState(RAFFLE_STATE_NONE);
		return;
	}

	time_t tNow = time(NULL);
	time_t tBest = 0;
	int iBestType = 0;

	for (std::vector<RAFFLE_SCHEDULE>::iterator It = this->m_vtSchedule.begin(); It != this->m_vtSchedule.end(); It++)
	{
		bool bFound = false;

		for (int iDay = 0; iDay <= 400 && bFound == false; iDay++)
		{
			time_t tDay = tNow + iDay * 86400;
			tm Date;

			localtime_s(&Date, &tDay);

			if ((It->iYear != -1 && Date.tm_year + 1900 != It->iYear) || (It->iMonth != -1 && Date.tm_mon + 1 != It->iMonth) ||
				(It->iDay != -1 && Date.tm_mday != It->iDay) || (It->iDayOfWeek != -1 && Date.tm_wday + 1 != It->iDayOfWeek))
			{
				continue;
			}

			for (int h = (It->iHour == -1 ? 0 : It->iHour); h <= (It->iHour == -1 ? 23 : It->iHour) && bFound == false; h++)
			{
				for (int m = (It->iMinute == -1 ? 0 : It->iMinute); m <= (It->iMinute == -1 ? 59 : It->iMinute); m++)
				{
					Date.tm_hour = h;
					Date.tm_min = m;
					Date.tm_sec = (It->iSecond == -1) ? 0 : It->iSecond;
					Date.tm_isdst = -1;

					time_t tStart = mktime(&Date);

					if (tStart > tNow)
					{
						if (tBest == 0 || tStart < tBest)
						{
							tBest = tStart;
							iBestType = It->iType;
						}

						bFound = true;
						break;
					}
				}
			}
		}
	}

	if (tBest == 0)
	{
		this->m_i64RemainMSec = -100;
		return;
	}

	this->m_iType = iBestType;
	this->m_i64RemainMSec = 1000 * (INT64)(tBest - tNow);
	this->SetState(RAFFLE_STATE_CLOSED);
	this->m_ui64Tick = GetTickCount64();

	tm StartDate;
	localtime_s(&StartDate, &tBest);

	g_Log.Add("[RaffleEvent][%d] Sync Start Time. [%I64d] min remain (START HOUR:%d, MIN:%d)", this->m_iType, this->m_i64RemainMSec / 60000,
		StartDate.tm_hour, StartDate.tm_min);
}

// dump 140473660: notice 5 minutes before the start (texts 0 / 1 / 2 per type)
void CRaffleEvent::ProcStateClosed()
{
	if (this->m_i64RemainMSec == -100 || this->UpdateRemainTime() == false)
	{
		return;
	}

	if (this->m_i64RemainMSec > 0 && this->m_i64RemainMSec <= 300000)
	{
		int iMinute = (int)(this->m_i64RemainMSec / 60000);

		if (iMinute != this->m_iNotifyMinute)
		{
			this->m_iNotifyMinute = iMinute;

			if (iMinute == 4)
			{
				this->SendNoticeLangAll(true, this->m_iType, iMinute + 1);
			}
		}
	}

	if (this->m_i64RemainMSec <= 0)
	{
		this->SetState(RAFFLE_STATE_OPEN);
	}
}

// dump 140473880: every minute the sales end time and how to buy
void CRaffleEvent::ProcStateOpen()
{
	if (this->UpdateRemainTime() == true && this->m_i64RemainMSec > 0)
	{
		int iMinute = (int)(this->m_i64RemainMSec / 60000);

		if (iMinute != this->m_iNotifyMinute)
		{
			this->m_iNotifyMinute = iMinute;

			RAFFLE_CONFIG & Config = this->m_Config[this->m_iType];

			switch (this->m_iType)
			{
				case RAFFLE_TYPE_RAFFLE:
					this->SendNoticeLangAll(true, 3, iMinute + 1);
					this->SendNoticeLangAll(false, 4);
					break;
				case RAFFLE_TYPE_LOTTO:
					this->SendNoticeLangAll(true, 5, iMinute + 1);
					this->SendNoticeLangAll(true, 6, Config.iNumbersOnCoupon, Config.iDrawMinNumber, Config.iDrawMaxNumber);
					break;
				case RAFFLE_TYPE_HITORDER:
					this->SendNoticeLangAll(true, 7, iMinute + 1);
					this->SendNoticeLangAll(true, 8, Config.iNumbersOnCoupon, Config.iDrawMinNumber, Config.iDrawMaxNumber);
					break;
			}
		}
	}

	if (this->m_i64RemainMSec <= 0)
	{
		this->SetState(RAFFLE_STATE_END);
	}
}

// dump 140473BB0
void CRaffleEvent::ProcStateEnd()
{
	this->UpdateRemainTime();

	if (this->m_i64RemainMSec <= 0)
	{
		this->SetState(RAFFLE_STATE_IDLE);
	}
}

int CRaffleEvent::GetUserCouponCount(int iType, LPSTR szName)
{
	int iCount = 0;

	for (std::vector<RAFFLE_COUPON>::iterator It = this->m_vtCoupon[iType].begin(); It != this->m_vtCoupon[iType].end(); It++)
	{
		if (strncmp(It->szName, szName, MAX_ACCOUNT_LEN) == 0)
		{
			iCount++;
		}
	}

	return iCount;
}

// S22 IGC.GameServer_R_dump.exe sub_140474AE0 / sub_140474F40 / sub_140475490 (common part): event open (9), coupon type (10);
// lotto / hit order: numbers count (17 / 21) and numbers check (18); coupon limits (11, 12); lotto / hit order unique coupon (19)
bool CRaffleEvent::BuyCheck(OBJECTSTRUCT * lpObj, int iType, RAFFLE_CONFIG * lpConfig, int * lpNumbers, int iCount)
{
	if (this->m_iState != RAFFLE_STATE_OPEN)
	{
		MsgOutput(lpObj->m_Index, this->GetText(9, lpObj->m_iLangID));
		return false;
	}

	if (this->m_iType != iType)
	{
		MsgOutput(lpObj->m_Index, this->GetText(10, lpObj->m_iLangID));
		return false;
	}

	if (iType != RAFFLE_TYPE_RAFFLE && this->CheckNumbers(lpConfig, iType, lpNumbers, iCount, lpObj) == false)
	{
		return false;
	}

	if (lpConfig->iMaxCoupons > 0 && (int)this->m_vtCoupon[iType].size() >= lpConfig->iMaxCoupons)
	{
		MsgOutput(lpObj->m_Index, this->GetText(11, lpObj->m_iLangID));
		return false;
	}

	if (lpConfig->iUserMaxCouponBuy > 0 && this->GetUserCouponCount(iType, lpObj->Name) >= lpConfig->iUserMaxCouponBuy)
	{
		MsgOutput(lpObj->m_Index, this->GetText(12, lpObj->m_iLangID));
		return false;
	}

	if (iType != RAFFLE_TYPE_RAFFLE && this->CheckUniqueCoupon(lpConfig, iType, lpNumbers, iCount) == false)
	{
		MsgOutput(lpObj->m_Index, this->GetText(19, lpObj->m_iLangID));
		return false;
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140474F40 / sub_140475490 (count, text 17 / 21) + sub_140474A30 (repeated number, text 18).
// The dump does not check the DrawMinNumber..DrawMaxNumber range: a number outside it can never be drawn, so the coupon
// would be paid for nothing; ours rejects it with text 10 (local correction of that defect).
bool CRaffleEvent::CheckNumbers(RAFFLE_CONFIG * lpConfig, int iType, int * lpNumbers, int iCount, OBJECTSTRUCT * lpObj)
{
	if (iCount != lpConfig->iNumbersOnCoupon)
	{
		MsgOutput(lpObj->m_Index, this->GetText((iType == RAFFLE_TYPE_LOTTO) ? 17 : 21, lpObj->m_iLangID), lpConfig->iNumbersOnCoupon);
		return false;
	}

	for (int i = 0; i < iCount; i++)
	{
		for (int j = 0; j < i; j++)
		{
			if (lpNumbers[i] == lpNumbers[j])
			{
				MsgOutput(lpObj->m_Index, this->GetText(18, lpObj->m_iLangID));
				return false;
			}
		}
	}

	for (int i = 0; i < iCount; i++)
	{
		if (lpNumbers[i] < lpConfig->iDrawMinNumber || lpNumbers[i] > lpConfig->iDrawMaxNumber)
		{
			MsgOutput(lpObj->m_Index, this->GetText(10, lpObj->m_iLangID));
			return false;
		}
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404747F0: with CouponUnique, false when a sold coupon has the same numbers
// (by position for hit order and for lotto with NumbersInOrder, anywhere on the coupon otherwise)
bool CRaffleEvent::CheckUniqueCoupon(RAFFLE_CONFIG * lpConfig, int iType, int * lpNumbers, int iCount)
{
	if (lpConfig->bCouponUnique == false)
	{
		return true;
	}

	bool bOrder = (iType == RAFFLE_TYPE_HITORDER || lpConfig->bNumbersInOrder == true);

	for (std::vector<RAFFLE_COUPON>::iterator It = this->m_vtCoupon[iType].begin(); It != this->m_vtCoupon[iType].end(); It++)
	{
		int iSame = 0;

		for (int i = 0; i < iCount; i++)
		{
			for (int j = 0; j < iCount; j++)
			{
				if ((bOrder == false || i == j) && It->iNumbers[j] == lpNumbers[i])
				{
					iSame++;
					break;
				}
			}
		}

		if (iSame == iCount)
		{
			return false;
		}
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140474AE0 / sub_140474F40 / sub_140475490 (price part): PriceType 0 Zen (text 13),
// 1 WCoin / 2 Goblin Point through CGMMng::CoinCheck (its own Lang 701, then text 14 with the coin name Lang 646 + coin)
// and CGMMng::CoinCharge, 3 Ruud (text 15). The dump also charges a negative price (it would add Zen / Ruud): ours
// skips the charge when PriceMoney <= 0.
bool CRaffleEvent::Charge(OBJECTSTRUCT * lpObj, RAFFLE_CONFIG * lpConfig, LPSTR szFunction)
{
	int iPrice = lpConfig->iPriceMoney;

	if (iPrice <= 0)
	{
		return true;
	}

	switch (lpConfig->iPriceType)
	{
		case RAFFLE_PRICE_ZEN:
			if (lpObj->m_PlayerData->Money < iPrice)
			{
				MsgOutput(lpObj->m_Index, this->GetText(13, lpObj->m_iLangID));
				return false;
			}

			lpObj->m_PlayerData->Money -= iPrice;
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
			return true;
		case RAFFLE_PRICE_WCOIN:
		case RAFFLE_PRICE_GOBLINPOINT:
			if (cManager.CoinCheck(lpObj->m_Index, lpConfig->iPriceType - 1, iPrice, false) == false)
			{
				MsgOutput(lpObj->m_Index, this->GetText(14, lpObj->m_iLangID), Lang.GetText(lpObj->m_iLangID, 646 + lpConfig->iPriceType - 1));
				return false;
			}

			return cManager.CoinCharge(lpObj->m_Index, lpConfig->iPriceType - 1, iPrice, szFunction, 0);
		case RAFFLE_PRICE_RUUD:
			if (lpObj->m_PlayerData->Ruud < iPrice)
			{
				MsgOutput(lpObj->m_Index, this->GetText(15, lpObj->m_iLangID));
				return false;
			}

			lpObj->m_PlayerData->Ruud -= iPrice;
			GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, 0, false);
			return true;
	}

	return false;
}

void CRaffleEvent::AddCoupon(OBJECTSTRUCT * lpObj, int iType, int * lpNumbers, int iCount, int iSuccessText)
{
	RAFFLE_COUPON Coupon;

	memset(&Coupon, 0, sizeof(Coupon));
	Coupon.iNumber = this->m_iCouponNumber++;
	memcpy(Coupon.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(Coupon.szName, lpObj->Name, MAX_ACCOUNT_LEN);

	for (int i = 0; i < iCount && i < MAX_RAFFLE_NUMBERS; i++)
	{
		Coupon.iNumbers[i] = lpNumbers[i];
	}

	this->m_vtCoupon[iType].push_back(Coupon);

	MsgOutput(lpObj->m_Index, this->GetText(iSuccessText, lpObj->m_iLangID), this->GetUserCouponCount(iType, lpObj->Name));
	g_Log.Add("[RaffleEvent][%d][%s][%s] Buy Coupon %d", iType, lpObj->AccountID, lpObj->Name, Coupon.iNumber);
}

// S22 IGC.GameServer_R_dump.exe sub_140474AE0: ObjectMaxRange, Type 1, gObjIsConnectedGP, checks, price, coupon (text 16).
// The dump checks and charges before taking the lock at +0x138; ours keeps the whole purchase inside it.
void CRaffleEvent::BuyRaffleTicket(int aIndex)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnectedGP(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	RAFFLE_CONFIG * lpConfig = &this->m_Config[RAFFLE_TYPE_RAFFLE];

	EnterCriticalSection(&this->m_Lock);

	if (this->BuyCheck(lpObj, RAFFLE_TYPE_RAFFLE, lpConfig, NULL, 0) == true && this->Charge(lpObj, lpConfig, "CRaffleEvent::BuyRaffleTicket") == true)
	{
		this->AddCoupon(lpObj, RAFFLE_TYPE_RAFFLE, NULL, 0, 16);
	}

	LeaveCriticalSection(&this->m_Lock);
}

// S22 IGC.GameServer_R_dump.exe sub_140474F40: as sub_140474AE0 with a NULL numbers check and the lotto numbers (text 20)
void CRaffleEvent::BuyLottoTicket(int aIndex, int * lpNumbers, int iCount)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || lpNumbers == NULL || gObjIsConnectedGP(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	RAFFLE_CONFIG * lpConfig = &this->m_Config[RAFFLE_TYPE_LOTTO];

	EnterCriticalSection(&this->m_Lock);

	if (this->BuyCheck(lpObj, RAFFLE_TYPE_LOTTO, lpConfig, lpNumbers, iCount) == true && this->Charge(lpObj, lpConfig, "CRaffleEvent::BuyLottoTicket") == true)
	{
		this->AddCoupon(lpObj, RAFFLE_TYPE_LOTTO, lpNumbers, iCount, 20);
	}

	LeaveCriticalSection(&this->m_Lock);
}

// S22 IGC.GameServer_R_dump.exe sub_140475490: as sub_140474F40 for the hit order coupon (text 22)
void CRaffleEvent::BuyHitOrderTicket(int aIndex, int * lpNumbers, int iCount)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || lpNumbers == NULL || gObjIsConnectedGP(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	RAFFLE_CONFIG * lpConfig = &this->m_Config[RAFFLE_TYPE_HITORDER];

	EnterCriticalSection(&this->m_Lock);

	if (this->BuyCheck(lpObj, RAFFLE_TYPE_HITORDER, lpConfig, lpNumbers, iCount) == true && this->Charge(lpObj, lpConfig, "CRaffleEvent::BuyHitOrderTicket") == true)
	{
		this->AddCoupon(lpObj, RAFFLE_TYPE_HITORDER, lpNumbers, iCount, 22);
	}

	LeaveCriticalSection(&this->m_Lock);
}

// dump 1404759E0: lotto counts the drawn numbers anywhere on the coupon (in order with NumbersInOrder), hit order by position
int CRaffleEvent::CountMatches(RAFFLE_CONFIG * lpConfig, int iType, RAFFLE_COUPON & Coupon, int * lpDraw)
{
	int iMatches = 0;
	int iCount = lpConfig->iNumbersOnCoupon;

	if (iType == RAFFLE_TYPE_HITORDER || lpConfig->bNumbersInOrder == true)
	{
		for (int i = 0; i < iCount; i++)
		{
			if (lpDraw[i] == Coupon.iNumbers[i])
			{
				iMatches++;
			}
		}

		return iMatches;
	}

	for (int i = 0; i < iCount; i++)
	{
		for (int j = 0; j < iCount; j++)
		{
			if (lpDraw[i] == Coupon.iNumbers[j])
			{
				iMatches++;
			}
		}
	}

	return iMatches;
}

// dump 1404759E0: raffle draws WinnerCount players, lotto / hit order draw the numbers; one reward per character
void CRaffleEvent::Draw()
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_Lock);

	this->m_mapWinner.clear();

	RAFFLE_CONFIG & Config = this->m_Config[this->m_iType];
	std::vector<RAFFLE_COUPON> & vtCoupon = this->m_vtCoupon[this->m_iType];

	if (this->m_iType == RAFFLE_TYPE_RAFFLE)
	{
		int iWinnerCount = Config.iWinnerCount;

		if (iWinnerCount <= 0)
		{
			g_Log.AddC(TColor::Red, "[RaffleEvent] WinnerCount <= 0 -> Set to 1");
			iWinnerCount = 1;
		}

		std::vector<int> vtIndex;

		for (int i = 0; i < (int)vtCoupon.size(); i++)
		{
			vtIndex.push_back(i);
		}

		while (vtIndex.empty() == false && (int)this->m_mapWinner.size() < iWinnerCount)
		{
			int iPick = rand() % vtIndex.size();
			RAFFLE_COUPON & Coupon = vtCoupon[vtIndex[iPick]];

			vtIndex.erase(vtIndex.begin() + iPick);

			if (this->m_mapWinner.find(Coupon.szName) != this->m_mapWinner.end())
			{
				continue;
			}

			RAFFLE_WINNER Winner;

			Winner.iCouponNumber = Coupon.iNumber;
			Winner.iItemBag = Config.iRewardItemBag;
			Winner.iCorrectNumbers = 0;

			this->m_mapWinner[Coupon.szName] = Winner;
			g_Log.Add("[RaffleEvent] Raffle Winner: [%s][%s] CouponNum:[%d]", Coupon.szAccountID, Coupon.szName, Coupon.iNumber);
		}

		LeaveCriticalSection(&this->m_Lock);
		return;
	}

	int iDraw[MAX_RAFFLE_NUMBERS];
	char szNumbers[256];

	memset(szNumbers, 0, sizeof(szNumbers));

	for (int i = 0; i < Config.iNumbersOnCoupon; i++)
	{
		bool bUsed = true;

		while (bUsed == true)
		{
			iDraw[i] = Config.iDrawMinNumber + rand() % (Config.iDrawMaxNumber - Config.iDrawMinNumber + 1);
			bUsed = false;

			for (int j = 0; j < i; j++)
			{
				if (iDraw[j] == iDraw[i])
				{
					bUsed = true;
					break;
				}
			}
		}

		char szNumber[16];
		sprintf_s(szNumber, "%d ", iDraw[i]);
		strcat_s(szNumbers, szNumber);
	}

	this->SendNoticeLangAll(true, 23, szNumbers);	// dump 1404759E0: text 23 for both draw types

	for (std::vector<RAFFLE_COUPON>::iterator It = vtCoupon.begin(); It != vtCoupon.end(); It++)
	{
		int iMatches = this->CountMatches(&Config, this->m_iType, *It, iDraw);

		for (std::vector<RAFFLE_REWARD>::iterator ItReward = Config.vtReward.begin(); ItReward != Config.vtReward.end(); ItReward++)
		{
			if (iMatches < ItReward->iMinNumbers || iMatches > ItReward->iMaxNumbers)
			{
				continue;
			}

			if (this->m_mapWinner.find(It->szName) == this->m_mapWinner.end())
			{
				RAFFLE_WINNER Winner;

				Winner.iCouponNumber = It->iNumber;
				Winner.iItemBag = ItReward->iItemBag;
				Winner.iCorrectNumbers = iMatches;

				this->m_mapWinner[It->szName] = Winner;
				g_Log.Add("[RaffleEvent] %s Winner: [%s][%s] CouponNum:[%d] CorrectNumbers:[%d]", (this->m_iType == RAFFLE_TYPE_LOTTO) ? "Lotto" : "HitOrder",
					It->szAccountID, It->szName, It->iNumber, iMatches);
			}

			break;
		}
	}

	LeaveCriticalSection(&this->m_Lock);
}

// dump 140476B20: winners (28 / 29 / 30) or no winners (25 / 26 / 27)
void CRaffleEvent::AnnounceWinners()
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_Lock);

	if (this->m_mapWinner.empty() == true)
	{
		this->SendNoticeLangAll(false, 25 + this->m_iType);
	}

	for (std::map<std::string, RAFFLE_WINNER>::iterator It = this->m_mapWinner.begin(); It != this->m_mapWinner.end(); It++)
	{
		this->SendNoticeLangAll(true, 28 + this->m_iType, It->first.c_str(), (this->m_iType == RAFFLE_TYPE_RAFFLE) ? It->second.iCouponNumber : It->second.iCorrectNumbers);
	}

	LeaveCriticalSection(&this->m_Lock);
}

// dump 140477130: the bag goes to the winners connected to this server
void CRaffleEvent::GiveRewards()
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_Lock);

	for (std::map<std::string, RAFFLE_WINNER>::iterator It = this->m_mapWinner.begin(); It != this->m_mapWinner.end(); It++)
	{
		LPOBJ lpObj = gObjFind((char *)It->first.c_str());	// dump 140477130: gObjFind 140691FC0, the bag of the winner whatever its number

		if (lpObj != NULL)
		{
			g_BagManager.SearchAndUseBag(lpObj->m_Index, BAG_EVENT, It->second.iItemBag, lpObj->m_Index);	// dump 14047717E: bag type 3 (event bag)
		}
	}

	LeaveCriticalSection(&this->m_Lock);
}
