//////////////////////////////////////////////////////////////////////
// PersonalStoreDS.cpp
#include "stdafx.h"
#include "PersonalStoreDS.h"
#include "ExDBSubsystems.h"
#include "EDSprotocol.h"
#include <climits>
#include "ServerEngine.h"
#include "winutil.h"

CPersonalStoreDS g_PersonalStoreDS;

// ---- helpers ----

// names of the requests: the handlers of the dump copy 10 characters and set the 11th to 0
static void PStoreCopyName(char * szDest, const char * szSrc)
{
	memcpy(szDest, szSrc, MAX_ACCOUNT_LEN);
	szDest[MAX_ACCOUNT_LEN] = 0;
}

// map key: lower case name (tolower 14008A9E8)
static std::string PStoreKey(const char * szName)
{
	std::string strKey(szName);

	for ( size_t i = 0; i < strKey.size(); i++ )
	{
		strKey[i] = (char)tolower(strKey[i]);
	}

	return strKey;
}

// 140065440
static void PStoreInitItem(PSTORE_ITEM * lpItem)
{
	memset(lpItem, 0, sizeof(PSTORE_ITEM));
	lpItem->iItemID = -1;
	lpItem->btType = 0xFF;
	lpItem->wIndex = 0xFFFF;
	lpItem->btOptionEx = 0xFF;
	lpItem->btJoHOption = 0xFF;
	memset(lpItem->btSocket, 0xFF, sizeof(lpItem->btSocket));
	lpItem->btSocketBonus = 0xFF;
	memset(lpItem->btOptSlot, 0xFF, sizeof(lpItem->btOptSlot));
}

// 140065480
static void PStoreInitOffer(PSTORE_OFFER * lpOffer)
{
	memset(lpOffer, 0, sizeof(PSTORE_OFFER));
	lpOffer->iOfferID = -1;
	lpOffer->btOfferType = 0xFF;
	lpOffer->btValid = 0;

	for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
	{
		PStoreInitItem(&lpOffer->m_Item[i]);
	}
}

// 1400655C0
static void PStoreInitStore(PSTORE_INFO * lpStore)
{
	memset(lpStore, 0, sizeof(PSTORE_INFO));
	lpStore->iStoreID = -1;
	lpStore->iOpen = 0;
	lpStore->iOpenParam4C = 0;
	lpStore->iCoinType = -1;
	lpStore->iServerIndex = -1;

	for ( int i = 0; i < MAX_PSTORE_OFFER; i++ )
	{
		PStoreInitOffer(&lpStore->m_Offer[i]);
	}
}

static void PStoreItemToData(PSTORE_ITEM * lpItem, PSTORE_ITEM_DATA * lpData)
{
	lpData->btType = lpItem->btType;
	lpData->wIndex = lpItem->wIndex;
	lpData->btLevel = lpItem->btLevel;
	lpData->btDurability = lpItem->btDurability;
	lpData->btSkill = lpItem->btSkill;
	lpData->btLuck = lpItem->btLuck;
	lpData->btOption = lpItem->btOption;
	lpData->btExcOption = lpItem->btExcOption;
	lpData->btSetOption = lpItem->btSetOption;
	lpData->btOptionEx = lpItem->btOptionEx;
	lpData->btJoHOption = lpItem->btJoHOption;
	memcpy(lpData->btSocket, lpItem->btSocket, sizeof(lpData->btSocket));
	lpData->btSocketBonus = lpItem->btSocketBonus;
	memcpy(lpData->btOptSlot, lpItem->btOptSlot, sizeof(lpData->btOptSlot));
	lpData->i64Serial = lpItem->i64Serial;
	lpData->i64MuunExpire = lpItem->i64MuunExpire;
}

static void PStoreDataToItem(PSTORE_ITEM_DATA * lpData, PSTORE_ITEM * lpItem)
{
	lpItem->btType = lpData->btType;
	lpItem->wIndex = lpData->wIndex;
	lpItem->btLevel = lpData->btLevel;
	lpItem->btDurability = lpData->btDurability;
	lpItem->btSkill = lpData->btSkill;
	lpItem->btLuck = lpData->btLuck;
	lpItem->btOption = lpData->btOption;
	lpItem->btExcOption = lpData->btExcOption;
	lpItem->btSetOption = lpData->btSetOption;
	lpItem->btOptionEx = lpData->btOptionEx;
	lpItem->btJoHOption = lpData->btJoHOption;
	memcpy(lpItem->btSocket, lpData->btSocket, sizeof(lpItem->btSocket));
	lpItem->btSocketBonus = lpData->btSocketBonus;
	memcpy(lpItem->btOptSlot, lpData->btOptSlot, sizeof(lpItem->btOptSlot));
	lpItem->i64Serial = lpData->i64Serial;
	lpItem->i64MuunExpire = lpData->i64MuunExpire;
}

// offer with its items as in 7C:01 / 7C:07 (all 5 items)
static void PStoreOfferToData(PSTORE_OFFER * lpOffer, BYTE btOfferIndex, PSTORE_OFFER_DATA * lpData)
{
	memset(lpData, 0, sizeof(PSTORE_OFFER_DATA));
	lpData->btOfferIndex = btOfferIndex;
	lpData->btOfferType = lpOffer->btOfferType;
	lpData->iPriceMoney = lpOffer->iPriceMoney;
	lpData->iPriceBless = lpOffer->iPriceBless;
	lpData->iPriceSoul = lpOffer->iPriceSoul;

	for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
	{
		PStoreItemToData(&lpOffer->m_Item[i], &lpData->m_Item[i]);
	}
}

// 7C:05 / 7C:06 entry (first item)
static void PStoreOfferToSummary(PSTORE_INFO * lpStore, PSTORE_OFFER * lpOffer, BYTE btOfferIndex, PSTORE_OFFER_SUMMARY_DATA * lpData)
{
	PSTORE_ITEM * lpItem = &lpOffer->m_Item[0];

	memset(lpData, 0, sizeof(PSTORE_OFFER_SUMMARY_DATA));
	strncpy(lpData->szName, lpStore->szName, sizeof(lpData->szName));
	lpData->btOfferIndex = btOfferIndex;
	lpData->btOfferType = lpOffer->btOfferType;
	lpData->iPriceMoney = lpOffer->iPriceMoney;
	lpData->iPriceBless = lpOffer->iPriceBless;
	lpData->iPriceSoul = lpOffer->iPriceSoul;
	lpData->btType = lpItem->btType;
	lpData->wIndex = lpItem->wIndex;
	lpData->btLevel = lpItem->btLevel;
	lpData->btDurability = lpItem->btDurability;
	lpData->btSkill = lpItem->btSkill;
	lpData->btLuck = lpItem->btLuck;
	lpData->btOption = lpItem->btOption;
	lpData->btExcOption = lpItem->btExcOption;
	lpData->btSetOption = lpItem->btSetOption;
	lpData->btOptionEx = lpItem->btOptionEx;
	lpData->btJoHOption = lpItem->btJoHOption;
	memcpy(lpData->btSocket, lpItem->btSocket, sizeof(lpData->btSocket));
	lpData->btSocketBonus = lpItem->btSocketBonus;
	memcpy(lpData->btOptSlot, lpItem->btOptSlot, sizeof(lpData->btOptSlot));
}

static int PStoreGetItemCount(PSTORE_OFFER * lpOffer)
{
	int iCount = 0;

	for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
	{
		if ( lpOffer->m_Item[i].iItemID != -1 )
		{
			iCount++;
		}
	}

	return iCount;
}

// 140064F80: coin with a limit on the GameServer of the seller (WCoin / Goblin Point / Ruud)
static BOOL PStoreIsLimitedCoin(int iCoinType, int iAmount)
{
	if ( iAmount == 0 )
	{
		return FALSE;
	}

	return (unsigned int)(iCoinType - 1) <= 2;
}

// 14005E830: items of the 9.5 binary (32 bytes each) of IGC_PStore_Items_old, first free slots, id -2
static void PStoreDecodeOldItems(BYTE * lpData, PSTORE_ITEM * lpItem, int iBundle)
{
	for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
	{
		PStoreInitItem(&lpItem[i]);
	}

	if ( iBundle < 1 )
	{
		return;
	}

	if ( iBundle > MAX_PSTORE_OFFER_ITEM )
	{
		iBundle = MAX_PSTORE_OFFER_ITEM;
	}

	for ( int n = 0; n < iBundle; n++ )
	{
		BYTE * d = &lpData[n * 32];

		if ( d[0] == 0xFF && (d[7] & 0x80) != 0 && (d[9] & 0xF0) == 0xF0 && (d[9] & 0x01) != 0 )
		{
			continue;
		}

		int iType = d[0] | ((d[9] & 0xF0) << 5) | ((d[7] & 0x80) << 1) | ((d[9] & 0x01) << 13);

		int iSlot = -1;

		for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
		{
			if ( lpItem[i].iItemID == -1 )
			{
				iSlot = i;
				break;
			}
		}

		if ( iSlot == -1 )
		{
			continue;
		}

		PSTORE_ITEM * lpDst = &lpItem[iSlot];

		lpDst->iItemID = -2;
		lpDst->btType = iType / 512;
		lpDst->wIndex = iType % 512;
		lpDst->btLevel = (d[1] >> 3) & 0x0F;
		lpDst->btDurability = d[2];
		lpDst->btSkill = d[1] >> 7;
		lpDst->btLuck = (d[1] >> 2) & 0x01;
		lpDst->btOption = (d[1] & 0x03) | (d[7] & 0x40);
		lpDst->btExcOption = d[7] & 0x3F;
		lpDst->btSetOption = d[8];
		lpDst->btOptionEx = (BYTE)((d[9] & 0xF8) << 4);
		lpDst->btJoHOption = d[10];
		lpDst->btSocket[0] = d[11];
		lpDst->btSocket[1] = d[12];
		lpDst->btSocket[2] = d[13];
		lpDst->btSocket[3] = d[14];
		lpDst->btSocket[4] = d[15];
		lpDst->btSocketBonus = d[10];
		lpDst->btOptSlot[0] = d[20];
		lpDst->btOptSlot[1] = d[21];
		lpDst->btOptSlot[2] = d[22];
		lpDst->i64Serial = ((INT64)((d[3] << 24) | (d[4] << 16) | (d[5] << 8) | d[6]) << 32) |
			(UINT64)(DWORD)((d[16] << 24) | (d[17] << 16) | (d[18] << 8) | d[19]);
	}
}

// ---- class ----

// S22 IGC.DataServer_dump.exe sub_14005D4A0. Local monotonic pre-payment
// correlation state is separate from the original store cache and wire layouts.
CPersonalStoreDS::CPersonalStoreDS()
{
	this->m_iNextCoinCheck = MAX_SERVER;
	this->m_bLoaded = false;
	InitializeCriticalSection(&this->m_cs);
}

// 14005D5D0
CPersonalStoreDS::~CPersonalStoreDS()
{
	DeleteCriticalSection(&this->m_cs);
}

// 14005D660
void CPersonalStoreDS::Init()
{
	for ( int i = 0; i < 4; i++ )
	{
		if ( this->m_DBQuery[i].Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
		{
			g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL");
			return;
		}
	}

	this->ConvertOldData();
	this->LoadAllStores();
}

// 14005D760
void CPersonalStoreDS::LoadAllStores()
{
	CQuery & qStore = this->m_DBQuery[0];
	CQuery & qOffer = this->m_DBQuery[1];
	CQuery & qItem = this->m_DBQuery[2];

	qStore.ExecQuery("EXEC IGC_PersonalStore_LoadAllStores");

	short sqlReturn = qStore.Fetch();

	while ( sqlReturn != SQL_NO_DATA && sqlReturn != SQL_ERROR )
	{
		static PSTORE_INFO Store;
		int iOfferID[MAX_PSTORE_OFFER];
		char szColumn[64];

		PStoreInitStore(&Store);

		Store.iStoreID = qStore.GetAsInteger("id");
		qStore.GetAsString("account", Store.szAccountID, sizeof(Store.szAccountID));
		qStore.GetAsString("name", Store.szName, sizeof(Store.szName));
		qStore.GetAsString("store_title", Store.szTitle, sizeof(Store.szTitle));

		for ( int i = 0; i < MAX_PSTORE_OFFER; i++ )
		{
			sprintf_s(szColumn, "offer_id_%d", i + 1);
			iOfferID[i] = qStore.GetAsInteger(szColumn);
		}

		Store.iOpen = 0;
		Store.iOpenParam4C = 0;
		Store.iCoinType = -1;
		Store.iServerIndex = -1;

		for ( int n = 0; n < MAX_PSTORE_OFFER; n++ )
		{
			if ( iOfferID[n] == -1 )
			{
				continue;
			}

			PSTORE_OFFER * lpOffer = &Store.m_Offer[n];

			qOffer.ExecQuery("EXEC IGC_PersonalStore_LoadOffer %d", iOfferID[n]);

			short sqlOffer = qOffer.Fetch();

			while ( sqlOffer != SQL_NO_DATA && sqlOffer != SQL_ERROR )
			{
				int iItemID[MAX_PSTORE_OFFER_ITEM];

				lpOffer->iOfferID = iOfferID[n];
				lpOffer->btValid = 1;
				lpOffer->btOfferType = qOffer.GetAsInteger("offer_type");
				lpOffer->iPriceMoney = qOffer.GetAsInteger("price_money");
				lpOffer->iPriceBless = qOffer.GetAsInteger("price_bless");
				lpOffer->iPriceSoul = qOffer.GetAsInteger("price_soul");

				for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
				{
					sprintf_s(szColumn, "item_id_%d", i + 1);
					iItemID[i] = qOffer.GetAsInteger(szColumn);
				}

				for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
				{
					if ( iItemID[i] == -1 )
					{
						continue;
					}

					PSTORE_ITEM * lpItem = &lpOffer->m_Item[i];

					qItem.ExecQuery("EXEC IGC_PersonalStore_LoadItem %d", iItemID[i]);

					short sqlItem = qItem.Fetch();

					while ( sqlItem != SQL_NO_DATA && sqlItem != SQL_ERROR )
					{
						lpItem->iItemID = iItemID[i];
						lpItem->btType = qItem.GetAsInteger("item_type");
						lpItem->wIndex = qItem.GetAsInteger("item_index");
						lpItem->btLevel = qItem.GetAsInteger("item_level");
						lpItem->btDurability = qItem.GetAsInteger("item_durability");
						lpItem->btSkill = qItem.GetAsInteger("item_skill");
						lpItem->btLuck = qItem.GetAsInteger("item_luck");
						lpItem->btOption = qItem.GetAsInteger("item_option");
						lpItem->btExcOption = qItem.GetAsInteger("item_exc_option");
						lpItem->btSetOption = qItem.GetAsInteger("item_set_option");
						lpItem->btOptionEx = qItem.GetAsInteger("item_option_ex");
						lpItem->btJoHOption = qItem.GetAsInteger("item_joh_option");
						lpItem->btSocket[0] = qItem.GetAsInteger("item_socket_1");
						lpItem->btSocket[1] = qItem.GetAsInteger("item_socket_2");
						lpItem->btSocket[2] = qItem.GetAsInteger("item_socket_3");
						lpItem->btSocket[3] = qItem.GetAsInteger("item_socket_4");
						lpItem->btSocket[4] = qItem.GetAsInteger("item_socket_5");
						lpItem->btSocketBonus = qItem.GetAsInteger("item_socket_bonus");
						lpItem->btOptSlot[0] = qItem.GetAsInteger("item_optslot_1");
						lpItem->btOptSlot[1] = qItem.GetAsInteger("item_optslot_2");
						lpItem->btOptSlot[2] = qItem.GetAsInteger("item_optslot_3");
						lpItem->i64Serial = qItem.GetAsInteger64("item_serial");
						lpItem->i64MuunExpire = qItem.GetAsInteger64("item_muun_expire");

						sqlItem = qItem.Fetch();
					}

					qItem.Close();
				}

				sqlOffer = qOffer.Fetch();
			}

			qOffer.Close();
		}

		EnterCriticalSection(&this->m_cs);
		this->m_mapStore.insert(std::pair<std::string, PSTORE_INFO>(PStoreKey(Store.szName), Store));
		LeaveCriticalSection(&this->m_cs);

		sqlReturn = qStore.Fetch();
	}

	qStore.Close();
}

// 14005E100: one time conversion of the 9.5 tables IGC_PStore_Data_old / IGC_PStore_Items_old (ItemData varbinary)
void CPersonalStoreDS::ConvertOldData()
{
	CQuery & qStore = this->m_DBQuery[0];
	CQuery & qOffer = this->m_DBQuery[1];
	CQuery & qItem = this->m_DBQuery[2];

	qStore.ExecQuery("IF ((SELECT data_type FROM INFORMATION_SCHEMA.columns WHERE table_name = 'IGC_PStore_Items_old' AND column_name = 'ItemData') = 'varbinary') SELECT 1 AS Result");
	qStore.Fetch();
	int iResult = qStore.GetAsInteger("Result");
	qStore.Close();

	if ( iResult != 1 )
	{
		return;
	}

	qStore.ExecQuery("SELECT Name, Title FROM IGC_PStore_Data_old");

	while ( true )
	{
		short sqlReturn = qStore.Fetch();

		if ( sqlReturn != SQL_SUCCESS && sqlReturn != SQL_SUCCESS_WITH_INFO )
		{
			break;
		}

		char szName[MAX_ACCOUNT_LEN+1] = { 0 };
		char szTitle[MAX_PSTORE_TITLE] = { 0 };
		char szAccountID[MAX_ACCOUNT_LEN+1] = { 0 };

		qStore.GetAsString("Name", szName, sizeof(szName));
		qStore.GetAsString("Title", szTitle, sizeof(szTitle));

		if ( strlen(szName) < 4 )
		{
			continue;
		}

		qOffer.ExecQuery("SELECT AccountID FROM Character WHERE Name = '%s'", SQL_ESCAPE(szName));
		qOffer.Fetch();
		qOffer.GetAsString("AccountID", szAccountID, sizeof(szAccountID));
		qOffer.Close();

		qOffer.ExecQuery("IF EXISTS (SELECT * FROM IGC_PersonalStore_Info WHERE name = '%s') SELECT 1 AS Result ELSE SELECT 0 AS Result", SQL_ESCAPE(szName));
		qOffer.Fetch();
		iResult = qOffer.GetAsInteger("Result");
		qOffer.Close();

		if ( iResult == 1 )
		{
			continue;
		}

		qOffer.ExecQuery("INSERT INTO IGC_PersonalStore_Info (account, name, store_title) OUTPUT INSERTED.id AS id VALUES ('%s', '%s', '%s')", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), SQL_ESCAPE(szTitle));
		qOffer.Fetch();
		int iStoreID = qOffer.GetAsInteger("id");
		qOffer.Close();

		qOffer.ExecQuery("SELECT * FROM IGC_PStore_Items_old WHERE Name = '%s'", SQL_ESCAPE(szName));

		while ( true )
		{
			sqlReturn = qOffer.Fetch();

			if ( sqlReturn != SQL_SUCCESS && sqlReturn != SQL_SUCCESS_WITH_INFO )
			{
				qOffer.Close();
				break;
			}

			int iOldID = qOffer.GetAsInteger("ID");
			int iPos = qOffer.GetAsInteger("Pos");
			int iBundle = qOffer.GetAsInteger("Bundle");
			int iPriceZen = qOffer.GetAsInteger("PriceZen");
			int iPriceBless = qOffer.GetAsInteger("PriceBless");
			int iPriceSoul = qOffer.GetAsInteger("PriceSoul");

			char szQuery[256];
			BYTE btData[0xA0];

			sprintf_s(szQuery, "SELECT ItemData FROM IGC_PStore_Items_old WHERE ID = %d", iOldID);

			// original defect, guarded: the dump (14005E100) passes the row ID as the buffer size of GetAsBinary (with an ID over
			// 0xA0 a longer ItemData runs past btData[0xA0]); the port uses the buffer size
			int iSize = qItem.GetAsBinary(szQuery, btData, sizeof(btData));

			qItem.Close();

			if ( iSize != 0xA0 )
			{
				continue;
			}

			PSTORE_ITEM Item[MAX_PSTORE_OFFER_ITEM];
			int iItemID[MAX_PSTORE_OFFER_ITEM] = { -1, -1, -1, -1, -1 };

			PStoreDecodeOldItems(btData, Item, iBundle);

			int iCount = 0;

			for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
			{
				if ( Item[i].iItemID == -2 )
				{
					iCount++;
				}
			}

			int iOfferType = (iCount > 1) ? 2 : 1;

			for ( int i = 0; i < iCount; i++ )
			{
				PSTORE_ITEM * lpItem = &Item[i];

				qItem.ExecQuery("INSERT INTO IGC_PersonalStore_Items (item_type, item_index, item_level, item_durability, item_skill, item_luck, item_option, item_exc_option, item_set_option, item_option_ex, item_joh_option, item_socket_1, item_socket_2, item_socket_3, item_socket_4, item_socket_5, item_socket_bonus, item_optslot_1, item_optslot_2, item_optslot_3, item_serial) OUTPUT INSERTED.id AS id VALUES (%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %I64d)",
					lpItem->btType, lpItem->wIndex, lpItem->btLevel, lpItem->btDurability, lpItem->btSkill, lpItem->btLuck, lpItem->btOption,
					lpItem->btExcOption, lpItem->btSetOption, lpItem->btOptionEx, lpItem->btJoHOption, lpItem->btSocket[0], lpItem->btSocket[1],
					lpItem->btSocket[2], lpItem->btSocket[3], lpItem->btSocket[4], lpItem->btSocketBonus, lpItem->btOptSlot[0], lpItem->btOptSlot[1],
					lpItem->btOptSlot[2], lpItem->i64Serial);

				sqlReturn = qItem.Fetch();

				if ( sqlReturn == SQL_SUCCESS || sqlReturn == SQL_SUCCESS_WITH_INFO )
				{
					iItemID[i] = qItem.GetAsInteger("id");
				}

				qItem.Close();
			}

			qItem.ExecQuery("INSERT INTO IGC_PersonalStore_Offer (offer_type, price_money, price_bless, price_soul, item_id_1, item_id_2, item_id_3, item_id_4, item_id_5) OUTPUT INSERTED.id AS id VALUES (%d, %d, %d, %d, %d, %d, %d, %d, %d)",
				iOfferType, iPriceZen, iPriceBless, iPriceSoul, iItemID[0], iItemID[1], iItemID[2], iItemID[3], iItemID[4]);

			sqlReturn = qItem.Fetch();

			if ( sqlReturn != SQL_SUCCESS && sqlReturn != SQL_SUCCESS_WITH_INFO )
			{
				qItem.Close();

				for ( int i = 0; i < iCount; i++ )
				{
					qItem.ExecQuery("DELETE FROM IGC_PersonalStore_Items WHERE id = %d", iItemID[i]);
				}

				continue;
			}

			int iOfferID = qItem.GetAsInteger("id");
			qItem.Close();

			char szColumn[64];

			sprintf_s(szColumn, "offer_id_%d", iPos + 1);
			qItem.ExecQuery("UPDATE IGC_PersonalStore_Info SET %s = %d WHERE id = %d", szColumn, iOfferID, iStoreID);
		}
	}

	qStore.Close();
	qStore.ExecQuery("sp_rename 'IGC_PStore_Items_old', 'IGC_PStore_Items_conv'");
	qStore.Close();
	qStore.ExecQuery("sp_rename 'IGC_PStore_Data_old', 'IGC_PStore_Data_conv'");
	qStore.Close();
}

// S22 IGC.DataServer_dump.exe sub_14005EC00. Local correction reports
// query failure to the sale transaction and closes the existing statement.
BOOL CPersonalStoreDS::InsertLog(int iType, char * szName, char * szBuyerName, BYTE btOfferIndex)
{
	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL || btOfferIndex >= MAX_PSTORE_OFFER )
	{
		return FALSE;
	}

	PSTORE_OFFER * lpOffer = &lpStore->m_Offer[btOfferIndex];

	if ( lpOffer->iOfferID == -1 )
	{
		return FALSE;
	}

	char szItem[MAX_PSTORE_OFFER_ITEM][512];

	for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
	{
		PSTORE_ITEM * lpItem = &lpOffer->m_Item[i];

		if ( lpItem->iItemID == -1 )
		{
			sprintf_s(szItem[i], "-");
			continue;
		}

		sprintf_s(szItem[i], "ITEM INFO: type:%d, index:%d, level:%d, dur:%d, skill:%d, luck:%d, opt:%d, exc:%d, set:%d, opex:%d, joh:%d, socket:%d/%d/%d/%d/%d, socketbonus:%d, optslot:%d/%d/%d, serial:%I64d",
			lpItem->btType, lpItem->wIndex, lpItem->btLevel, lpItem->btDurability, lpItem->btSkill, lpItem->btLuck, lpItem->btOption, lpItem->btExcOption,
			lpItem->btSetOption, lpItem->btOptionEx, lpItem->btJoHOption, lpItem->btSocket[0], lpItem->btSocket[1], lpItem->btSocket[2], lpItem->btSocket[3],
			lpItem->btSocket[4], lpItem->btSocketBonus, lpItem->btOptSlot[0], lpItem->btOptSlot[1], lpItem->btOptSlot[2], lpItem->i64Serial);
	}

	char szQuery[4096];

	if ( iType == PSTORE_LOG_SOLD )
	{
		PSTORE_INFO * lpBuyer = this->GetStore(szBuyerName);

		if ( lpBuyer == NULL )
		{
			return FALSE;
		}

		sprintf_s(szQuery, "INSERT INTO IGC_PersonalStore_Log VALUES (%d, '%s', '%s', '%s', '%s', %d, %d, %d, %d, %d, '%s', '%s', '%s', '%s', '%s', GETDATE())",
			3, SQL_ESCAPE(lpBuyer->szAccountID), SQL_ESCAPE(lpBuyer->szName), SQL_ESCAPE(lpStore->szAccountID), SQL_ESCAPE(lpStore->szName), lpOffer->iOfferID, lpOffer->btOfferType,
			lpOffer->iPriceMoney, lpOffer->iPriceBless, lpOffer->iPriceSoul, szItem[0], szItem[1], szItem[2], szItem[3], szItem[4]);
	}
	else
	{
		sprintf_s(szQuery, "INSERT INTO IGC_PersonalStore_Log VALUES (%d, '%s', '%s', '%s', '%s', %d, %d, %d, %d, %d, '%s', '%s', '%s', '%s', '%s', GETDATE())",
			iType, "-", "-", SQL_ESCAPE(lpStore->szAccountID), SQL_ESCAPE(lpStore->szName), lpOffer->iOfferID, lpOffer->btOfferType,
			lpOffer->iPriceMoney, lpOffer->iPriceBless, lpOffer->iPriceSoul, szItem[0], szItem[1], szItem[2], szItem[3], szItem[4]);
	}

	BOOL bResult = this->m_DBQuery[0].ExecQuery("%s", szQuery);
	this->m_DBQuery[0].Close();
	return bResult;
}

// S22 IGC.DataServer_dump.exe sub_14005F010. Preserve72 pre-payment cleanup.
// Retire the buyer route of a sent reservation before reuse, without reopening
// an offer whose reply/payment may already have been processed.
void CPersonalStoreDS::ServerDown(int aIndex)
{
	EnterCriticalSection(&this->m_cs);

	for ( std::map<std::string, PSTORE_INFO>::iterator it = this->m_mapStore.begin(); it != this->m_mapStore.end(); it++ )
	{
		if ( it->second.iServerIndex == aIndex )
		{
			it->second.iOpen = 0;
			it->second.iOpenParam4C = 0;
			it->second.iCoinType = -1;
			it->second.iServerIndex = -1;
		}
	}

	for (std::map<int, PSTORE_PENDING_COIN_CHECK>::iterator it = this->m_PendingCoinChecks.begin(); it != this->m_PendingCoinChecks.end();)
	{
		const PSTORE_PENDING_COIN_CHECK* lpCheck = &it->second;

		if (lpCheck->iBuyerServerIndex == aIndex)
		{
			it = this->m_PendingCoinChecks.erase(it);
		}
		else if (lpCheck->iSellerServerIndex == aIndex)
		{
			this->SendCoinCheckFailure(lpCheck);
			it = this->m_PendingCoinChecks.erase(it);
		}
		else
		{
			it++;
		}
	}

	for (std::map<std::pair<std::string, BYTE>, PSTORE_PENDING_BUY>::iterator it = this->m_PendingBuys.begin(); it != this->m_PendingBuys.end(); it++)
	{
		if (it->second.iBuyerServerIndex == aIndex)
		{
			it->second.iBuyerServerIndex = -1;
		}
	}

	LeaveCriticalSection(&this->m_cs);
}

// Local integration of S22 IGC.DataServer_dump.exe sub_140061110 failure
// response and sub_14005F010 Down. No payment/offer reservation has happened.
// Caller owns m_cs until selection/send; Down on the buyer requires the same
// cache lock before its transport slot can retire. Send helper retains the peer.
void CPersonalStoreDS::SendCoinCheckFailure(const PSTORE_PENDING_COIN_CHECK* lpCheck)
{
	const SDHP_REQ_PSTORE_BUY* lpBuy = &lpCheck->Buy;
	PSTORE_ANS_BUY pMsg{};

	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x0C, sizeof(pMsg));
	pMsg.iUserIndex = lpBuy->iUserIndex;
	memcpy(pMsg.szName, lpBuy->szName, sizeof(pMsg.szName));
	memcpy(pMsg.szSellerName, lpBuy->szSellerName, sizeof(pMsg.szSellerName));
	pMsg.btOfferIndex = lpBuy->btOfferIndex;
	memcpy(pMsg.btItemInfo, lpBuy->btData28, sizeof(pMsg.btItemInfo));
	pMsg.btResult = 3;

	CExDBProtocol::SendToGameServer(lpCheck->iBuyerServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14005F0D0: name change of the character (IGC_PersonalStore_ChangeName)
void CPersonalStoreDS::ChangeName(int iCharacterID)
{
	CQuery & qStore = this->m_DBQuery[0];

	qStore.ExecQuery("SELECT old_name, new_name FROM IGC_PersonalStore_ChangeName WHERE character_id = %d", iCharacterID);

	short sqlReturn = qStore.Fetch();

	if ( sqlReturn != SQL_SUCCESS && sqlReturn != SQL_SUCCESS_WITH_INFO )
	{
		qStore.Close();
		return;
	}

	char szOldName[MAX_ACCOUNT_LEN+1] = { 0 };
	char szNewName[MAX_ACCOUNT_LEN+1] = { 0 };

	qStore.GetAsString("old_name", szOldName, MAX_ACCOUNT_LEN);
	qStore.GetAsString("new_name", szNewName, MAX_ACCOUNT_LEN);
	qStore.Close();

	EnterCriticalSection(&this->m_cs);

	std::map<std::string, PSTORE_INFO>::iterator it = this->m_mapStore.find(PStoreKey(szOldName));

	if ( it != this->m_mapStore.end() )
	{
		std::string strNewKey = PStoreKey(szNewName);
		PSTORE_INFO Store = it->second;

		this->m_mapStore.erase(it);
		this->m_mapStore.insert(std::pair<std::string, PSTORE_INFO>(strNewKey, Store));

		std::map<std::string, PSTORE_INFO>::iterator itNew = this->m_mapStore.find(strNewKey);

		if ( itNew == this->m_mapStore.end() )
		{
			static PSTORE_INFO NewStore;

			PStoreInitStore(&NewStore);
			itNew = this->m_mapStore.insert(std::pair<std::string, PSTORE_INFO>(strNewKey, NewStore)).first;
		}

		memcpy(itNew->second.szName, szNewName, sizeof(itNew->second.szName));
	}

	LeaveCriticalSection(&this->m_cs);

	qStore.ExecQuery("DELETE FROM IGC_PersonalStore_ChangeName WHERE character_id = %d", iCharacterID);
	qStore.Close();
}

// 14005F7E0
PSTORE_INFO * CPersonalStoreDS::GetStore(char * szName)
{
	PSTORE_INFO * lpStore = NULL;

	EnterCriticalSection(&this->m_cs);

	std::map<std::string, PSTORE_INFO>::iterator it = this->m_mapStore.find(PStoreKey(szName));

	if ( it != this->m_mapStore.end() )
	{
		lpStore = &it->second;
	}

	LeaveCriticalSection(&this->m_cs);
	return lpStore;
}

// 14005F990
PSTORE_OFFER * CPersonalStoreDS::GetOffer(char * szName, BYTE btOfferIndex)
{
	PSTORE_OFFER * lpOffer = NULL;

	EnterCriticalSection(&this->m_cs);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore != NULL && btOfferIndex < MAX_PSTORE_OFFER )
	{
		lpOffer = &lpStore->m_Offer[btOfferIndex];
	}

	LeaveCriticalSection(&this->m_cs);
	return lpOffer;
}

// 14005FA10
PSTORE_INFO * CPersonalStoreDS::AddStore(char * szAccountID, char * szName)
{
	static PSTORE_INFO Store;
	CQuery & qStore = this->m_DBQuery[0];

	PStoreInitStore(&Store);

	qStore.ExecQuery("EXEC IGC_PersonalStore_AddStore '%s', '%s'", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName));
	qStore.Fetch();
	Store.iStoreID = qStore.GetAsInteger("id");
	qStore.GetAsString("account", Store.szAccountID, sizeof(Store.szAccountID));
	qStore.GetAsString("name", Store.szName, sizeof(Store.szName));
	qStore.GetAsString("store_title", Store.szTitle, sizeof(Store.szTitle));
	qStore.Close();

	// not in the dump: IGC_PersonalStore_AddStore of older databases returns the id alone. Without its name a first store stood
	// nameless in the list and nobody could buy there until the DataServer read all stores again
	strncpy_s(Store.szAccountID, szAccountID, _TRUNCATE);
	strncpy_s(Store.szName, szName, _TRUNCATE);

	Store.iOpen = 0;
	Store.iOpenParam4C = 0;
	Store.iCoinType = -1;
	Store.iServerIndex = -1;

	PSTORE_INFO * lpStore = NULL;

	EnterCriticalSection(&this->m_cs);

	std::string strKey = PStoreKey(szName);

	this->m_mapStore.insert(std::pair<std::string, PSTORE_INFO>(strKey, Store));

	std::map<std::string, PSTORE_INFO>::iterator it = this->m_mapStore.find(strKey);

	if ( it != this->m_mapStore.end() )
	{
		lpStore = &it->second;
	}

	LeaveCriticalSection(&this->m_cs);
	return lpStore;
}

// 14005FD00: character deleted
void CPersonalStoreDS::DeleteStore(char * szName)
{
	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL )
	{
		return;
	}

	CQuery & qStore = this->m_DBQuery[0];

	for ( int n = 0; n < MAX_PSTORE_OFFER; n++ )
	{
		PSTORE_OFFER * lpOffer = &lpStore->m_Offer[n];

		if ( lpOffer->iOfferID == -1 )
		{
			continue;
		}

		for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
		{
			if ( lpOffer->m_Item[i].iItemID != -1 )
			{
				qStore.ExecQuery("DELETE FROM IGC_PersonalStore_Items WHERE id = %d", lpOffer->m_Item[i].iItemID);
			}
		}

		qStore.ExecQuery("DELETE FROM IGC_PersonalStore_Offer WHERE id = %d", lpOffer->iOfferID);
		PStoreInitOffer(lpOffer);
	}

	qStore.ExecQuery("DELETE FROM IGC_PersonalStore_Info WHERE id = %d", lpStore->iStoreID);
	PStoreInitStore(lpStore);

	EnterCriticalSection(&this->m_cs);
	this->m_mapStore.erase(PStoreKey(szName));
	LeaveCriticalSection(&this->m_cs);
}

// S22 IGC.DataServer_dump.exe sub_140064370. Local correction: item rows,
// offer and store link commit together before RAM success. A slot awaiting
// a confirmed seller payout cannot overwrite its retained reservation context.
BYTE CPersonalStoreDS::AddOffer(char * szName, BYTE btOfferIndex, BYTE btOfferType, int iPriceMoney, int iPriceBless, int iPriceSoul, int iItemCount, PSTORE_ITEM_DATA * lpItem)
{
	CQuery & qStore = this->m_DBQuery[0];

	EnterCriticalSection(&this->m_cs);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL || btOfferIndex >= MAX_PSTORE_OFFER || lpStore->m_Offer[btOfferIndex].iOfferID != -1 || this->m_PendingBuys.find(std::make_pair(PStoreKey(szName), btOfferIndex)) != this->m_PendingBuys.end() || iItemCount <= 0 )
	{
		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	if ( iItemCount > MAX_PSTORE_OFFER_ITEM )	// no check in the dump
	{
		iItemCount = MAX_PSTORE_OFFER_ITEM;
	}

	BOOL bResult = qStore.ExecQuery("BEGIN TRANSACTION");
	qStore.Close();

	if (bResult == FALSE)
	{
		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	int iItemID[MAX_PSTORE_OFFER_ITEM] = { -1, -1, -1, -1, -1 };

	for ( int i = 0; i < iItemCount; i++ )
	{
		PSTORE_ITEM_DATA * lpData = &lpItem[i];

		bResult = qStore.ExecQuery("INSERT INTO IGC_PersonalStore_Items (item_type, item_index, item_level, item_durability, item_skill, item_luck, item_option, item_exc_option, item_set_option, item_option_ex, item_joh_option, item_socket_1, item_socket_2, item_socket_3, item_socket_4, item_socket_5, item_socket_bonus, item_optslot_1, item_optslot_2, item_optslot_3, item_serial, item_muun_expire) OUTPUT INSERTED.id AS id VALUES (%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %I64d, %I64d)",
			lpData->btType, lpData->wIndex, lpData->btLevel, lpData->btDurability, lpData->btSkill, lpData->btLuck, lpData->btOption,
			lpData->btExcOption, lpData->btSetOption, lpData->btOptionEx, lpData->btJoHOption, lpData->btSocket[0], lpData->btSocket[1],
			lpData->btSocket[2], lpData->btSocket[3], lpData->btSocket[4], lpData->btSocketBonus, lpData->btOptSlot[0], lpData->btOptSlot[1],
			lpData->btOptSlot[2], lpData->i64Serial, lpData->i64MuunExpire);

		SQLRETURN sqlReturn = (bResult != FALSE) ? qStore.Fetch() : SQL_ERROR;

		if ( sqlReturn != SQL_SUCCESS && sqlReturn != SQL_SUCCESS_WITH_INFO )
		{
			qStore.Close();
			qStore.ExecQuery("IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION");
			qStore.Close();
			LeaveCriticalSection(&this->m_cs);
			return 0;
		}

		iItemID[i] = qStore.GetAsInteger("id");
		qStore.Close();
	}

	bResult = qStore.ExecQuery("INSERT INTO IGC_PersonalStore_Offer (offer_type, price_money, price_bless, price_soul, item_id_1, item_id_2, item_id_3, item_id_4, item_id_5) OUTPUT INSERTED.id AS id VALUES (%d, %d, %d, %d, %d, %d, %d, %d, %d)",
		btOfferType, iPriceMoney, iPriceBless, iPriceSoul, iItemID[0], iItemID[1], iItemID[2], iItemID[3], iItemID[4]);

	SQLRETURN sqlReturn = (bResult != FALSE) ? qStore.Fetch() : SQL_ERROR;

	if ( sqlReturn != SQL_SUCCESS && sqlReturn != SQL_SUCCESS_WITH_INFO )
	{
		qStore.Close();

		qStore.ExecQuery("IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION");
		qStore.Close();

		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	int iOfferID = qStore.GetAsInteger("id");
	qStore.Close();

	char szColumn[64];

	sprintf_s(szColumn, "offer_id_%d", btOfferIndex + 1);
	bResult = qStore.ExecQuery("UPDATE IGC_PersonalStore_Info SET %s = %d WHERE id = %d", szColumn, iOfferID, lpStore->iStoreID);
	qStore.Close();

	if (bResult != FALSE)
	{
		bResult = qStore.ExecQuery("COMMIT TRANSACTION");
		qStore.Close();
	}

	if (bResult == FALSE)
	{
		qStore.ExecQuery("IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION");
		qStore.Close();
		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	PSTORE_OFFER * lpOffer = &lpStore->m_Offer[btOfferIndex];

	lpOffer->iOfferID = iOfferID;
	lpOffer->btOfferType = btOfferType;
	lpOffer->btValid = 1;
	lpOffer->iPriceMoney = iPriceMoney;
	lpOffer->iPriceBless = iPriceBless;
	lpOffer->iPriceSoul = iPriceSoul;

	for ( int i = 0; i < iItemCount; i++ )
	{
		lpOffer->m_Item[i].iItemID = iItemID[i];
		PStoreDataToItem(&lpItem[i], &lpOffer->m_Item[i]);
	}

	LeaveCriticalSection(&this->m_cs);
	return 1;
}

// S22 IGC.DataServer_dump.exe sub_140064890. Local correction: existing
// item/offer deletes commit together before clearing the live RAM offer.
// IGC_PersonalStore_Info retains its original offer-id semantics.
BYTE CPersonalStoreDS::DeleteOffer(char * szName, BYTE btOfferIndex)
{
	EnterCriticalSection(&this->m_cs);
	PSTORE_OFFER* lpOffer = this->GetOffer(szName, btOfferIndex);

	if (lpOffer == NULL || lpOffer->iOfferID == -1)
	{
		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	CQuery& qStore = this->m_DBQuery[0];
	BOOL bResult = qStore.ExecQuery("BEGIN TRANSACTION");
	qStore.Close();

	if (bResult != FALSE)
	{
		bResult = this->DeleteOfferRows(lpOffer);
	}

	if (bResult != FALSE)
	{
		bResult = qStore.ExecQuery("COMMIT TRANSACTION");
		qStore.Close();
	}

	if (bResult == FALSE)
	{
		qStore.ExecQuery("IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION");
		qStore.Close();
		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	PStoreInitOffer(lpOffer);
	LeaveCriticalSection(&this->m_cs);
	return 1;
}

// Local SQL-only split of S22 IGC.DataServer_dump.exe sub_140064890.
// Caller owns m_cs and one transaction on the existing query0 connection.
// Do not clear RAM until the caller has observed a successful COMMIT.
BOOL CPersonalStoreDS::DeleteOfferRows(PSTORE_OFFER* lpOffer)
{
	CQuery& qStore = this->m_DBQuery[0];

	for (int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++)
	{
		if (lpOffer->m_Item[i].iItemID == -1)
		{
			continue;
		}

		BOOL bResult = qStore.ExecQuery("DELETE FROM IGC_PersonalStore_Items WHERE id = %d", lpOffer->m_Item[i].iItemID);
		qStore.Close();

		if (bResult == FALSE)
		{
			return FALSE;
		}
	}

	BOOL bResult = qStore.ExecQuery("DELETE FROM IGC_PersonalStore_Offer WHERE id = %d", lpOffer->iOfferID);
	qStore.Close();
	return bResult;
}

// 1400649E0
BYTE CPersonalStoreDS::SetOfferPrice(char * szName, BYTE btOfferIndex, int iPriceMoney, int iPriceBless, int iPriceSoul)
{
	EnterCriticalSection(&this->m_cs);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL || btOfferIndex >= MAX_PSTORE_OFFER || lpStore->m_Offer[btOfferIndex].iOfferID == -1 || lpStore->m_Offer[btOfferIndex].btValid == 0 )
	{
		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	PSTORE_OFFER * lpOffer = &lpStore->m_Offer[btOfferIndex];

	lpOffer->iPriceBless = iPriceBless;
	lpOffer->iPriceMoney = iPriceMoney;
	lpOffer->iPriceSoul = iPriceSoul;

	this->m_DBQuery[0].ExecQuery("UPDATE IGC_PersonalStore_Offer SET price_money = %d, price_bless = %d, price_soul = %d WHERE id = %d",
		iPriceMoney, iPriceBless, iPriceSoul, lpOffer->iOfferID);

	LeaveCriticalSection(&this->m_cs);
	return 1;
}

// 140064AB0
BYTE CPersonalStoreDS::SetOfferValid(char * szName, BYTE btOfferIndex, BYTE btValid)
{
	EnterCriticalSection(&this->m_cs);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL || btOfferIndex >= MAX_PSTORE_OFFER || lpStore->m_Offer[btOfferIndex].iOfferID == -1 || lpStore->m_Offer[btOfferIndex].btValid == btValid )
	{
		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	lpStore->m_Offer[btOfferIndex].btValid = btValid;

	LeaveCriticalSection(&this->m_cs);
	return 1;
}

// 140064B50: 0 close, 1 open (needs an offer), 2 title
BYTE CPersonalStoreDS::SetStoreState(char * szName, BYTE btType, int aIndex, int iCoinType, char * szTitle, int iOpenParam)
{
	EnterCriticalSection(&this->m_cs);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL )
	{
		LeaveCriticalSection(&this->m_cs);
		return 0;
	}

	if ( btType == 0 )
	{
		lpStore->iCoinType = -1;
		lpStore->iServerIndex = -1;
		lpStore->iOpen = 0;
		lpStore->iOpenParam4C = 0;
	}
	else if ( btType == 1 )
	{
		if ( this->GetOfferCount(szName) <= 0 )
		{
			LeaveCriticalSection(&this->m_cs);
			return 0;
		}

		lpStore->iOpenParam4C = iOpenParam;
		lpStore->iCoinType = iCoinType;
		lpStore->iOpen = 1;
		lpStore->iServerIndex = aIndex;
	}
	else if ( btType == 2 )
	{
		strncpy(lpStore->szTitle, szTitle, sizeof(lpStore->szTitle));
		this->m_DBQuery[0].ExecQuery("UPDATE IGC_PersonalStore_Info SET store_title = '%s' WHERE id = %d", SQL_ESCAPE(szTitle), lpStore->iStoreID);
	}

	LeaveCriticalSection(&this->m_cs);
	return 1;
}

// 140064C70
int CPersonalStoreDS::GetStoreOpen(char * szName)
{
	int iOpen = 0;

	EnterCriticalSection(&this->m_cs);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore != NULL )
	{
		iOpen = lpStore->iOpen;
	}

	LeaveCriticalSection(&this->m_cs);
	return iOpen;
}

// 140064CE0
int CPersonalStoreDS::GetStoreServerIndex(char * szName)
{
	int iServerIndex = -1;

	EnterCriticalSection(&this->m_cs);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore != NULL )
	{
		iServerIndex = lpStore->iServerIndex;
	}

	LeaveCriticalSection(&this->m_cs);
	return iServerIndex;
}

// S22 IGC.DataServer_dump.exe sub_140064D50. Local transport integration:
// deferred Down preserves old metadata, so occupied/closing state must also be
// checked. Snapshot only; cache ownership covers lookup through the actual send.
BOOL CPersonalStoreDS::IsServerConnected(int aIndex)
{
	bool bConnected = false;
	EnterCriticalSection(&scriti);
	CServerConnection* lpConnection = g_ServerMng.GetConnection(aIndex);

	if (lpConnection != NULL && lpConnection->m_bOccupied == true && lpConnection->m_bClosing == false)
	{
		tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(aIndex);
		bConnected = lpServer->m_Index == aIndex && lpServer->m_Type == ST_EXDATASERVER && lpServer->m_State == SS_GUILD;
	}

	LeaveCriticalSection(&scriti);
	return bConnected ? TRUE : FALSE;
}

// 140064DA0
int CPersonalStoreDS::GetOfferCount(char * szName)
{
	int iCount = 0;

	EnterCriticalSection(&this->m_cs);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore != NULL )
	{
		for ( int i = 0; i < MAX_PSTORE_OFFER; i++ )
		{
			if ( lpStore->m_Offer[i].iOfferID != -1 )
			{
				iCount++;
			}
		}
	}

	LeaveCriticalSection(&this->m_cs);
	return iCount;
}

// 140064F20: empty slots of the personal store box (4) of the Gremory Case
int CPersonalStoreDS::GetGremoryCaseSpace(char * szAccountID, char * szName)
{
	CQuery & qStore = this->m_DBQuery[0];

	qStore.ExecQuery("EXEC IGC_GremoryCaseGetCnt '%s', '%s', %d", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), 4);
	qStore.Fetch();
	int iSpace = qStore.GetAsInteger("EmptySpace");
	qStore.Close();

	return iSpace;
}

// ---- 7C handlers ----

#pragma pack(push, 1)
struct PSTORE_ANS_HEAD	// common part of the answers 7C:01..0C
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
};

struct PSTORE_ANS_PAGE	// C2 7C:04 / 7C:05 (7C:06 answers with 7C:05) header, 0x20 bytes
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	BYTE btPad17;					// +0x17
	int iCount;						// +0x18
	BYTE btPage;					// +0x1C
	BYTE btMore;					// +0x1D 1: more pages follow
	BYTE btPad1E[2];				// +0x1E
};
static_assert(sizeof(PSTORE_ANS_PAGE) == 0x20, "PSTORE_ANS_PAGE size");

struct PSTORE_ANS_OFFER_ITEMS	// C2 7C:08 / 7C:09, 0x100 bytes
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	char szSellerName[MAX_ACCOUNT_LEN+1];	// +0x17
	BYTE btResult;					// +0x22 1 ok, 2 fail
	BYTE btOfferIndex;				// +0x23
	int iPriceMoney;				// +0x24
	int iPriceBless;				// +0x28
	int iPriceSoul;					// +0x2C
	BYTE btItemCount;				// +0x30
	BYTE btPad31[7];				// +0x31
	PSTORE_ITEM_DATA m_Item[MAX_PSTORE_OFFER_ITEM];	// +0x38
};
static_assert(sizeof(PSTORE_ANS_OFFER_ITEMS) == 0x100, "PSTORE_ANS_OFFER_ITEMS size");

struct PSTORE_SELLER_NOTICE	// C2 7C:0E ExDataServer -> GS of the seller, 0x30 bytes
{
	PWMSG_HEAD2 h;					// +0x00
	char szName[MAX_ACCOUNT_LEN+1];	// +0x05 buyer
	char szSellerName[MAX_ACCOUNT_LEN+1];	// +0x10
	BYTE btReason;					// +0x1B 1 sold, 2 Gremory Case of the seller full
	BYTE btOfferIndex;				// +0x1C
	BYTE btPad1D[3];				// +0x1D
	int iPriceMoney;				// +0x20
	int iPriceBless;				// +0x24
	int iPriceSoul;					// +0x28
	int iOfferCount;				// +0x2C
};
static_assert(sizeof(PSTORE_SELLER_NOTICE) == 0x30, "PSTORE_SELLER_NOTICE size");



struct PSTORE_ANS_SOCKET_HEAD	// C2 7C:12 / 7C:14 header, 0x1C bytes
{
	PWMSG_HEAD2 h;					// +0x00
	char szName[MAX_ACCOUNT_LEN+1];	// +0x05
	BYTE btCount;					// +0x10
	BYTE btTarget;					// +0x11 0 buyer, 1 seller
	BYTE btOldIndex[5];				// +0x12
	BYTE btNewIndex[5];				// +0x17
};
static_assert(sizeof(PSTORE_ANS_SOCKET_HEAD) == 0x1C, "PSTORE_ANS_SOCKET_HEAD size");
#pragma pack(pop)

// 1400626D0: C2 7C:00 -> C2 7C:00 0x58 (store of the character, created when missing)
void CPersonalStoreDS::GDReqStoreInfo(int aIndex, char * szAccountID, char * szName, int iUserIndex, int iCharacterID)
{
	BYTE btBuffer[0x58];

	memset(btBuffer, 0, sizeof(btBuffer));
	PHeadSubSetW(btBuffer, 0x7C, 0x00, 0x58);
	*(int *)&btBuffer[0x08] = iUserIndex;
	memcpy(&btBuffer[0x17], szName, MAX_ACCOUNT_LEN);

	this->ChangeName(iCharacterID);

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL )
	{
		g_Log.Add(LOG_MAIN, "[PShop][%s] No Info Found -> Add Personal Store", szName);

		lpStore = this->AddStore(szAccountID, szName);

		if ( lpStore == NULL )
		{
			g_Log.Add(LOG_MAIN, "[PShop][%s] Add Info Fail", szName);
			btBuffer[0x22] = 0;
			DataSend(aIndex, btBuffer, 0x58);
			return;
		}
	}

	btBuffer[0x22] = 1;
	strncpy((char *)&btBuffer[0x23], lpStore->szTitle, MAX_PSTORE_TITLE);
	btBuffer[0x50] = (BYTE)lpStore->iOpen;
	*(int *)&btBuffer[0x54] = this->GetOfferCount(szName);

	DataSend(aIndex, btBuffer, 0x58);
}

// S22 IGC.DataServer_dump.exe sub_140061990. Local confirmed-sale
// continuation is tied to the current seller requesting its own store.
void CPersonalStoreDS::GDReqStoreOffers(int aIndex, char * szName, int iUserIndex)
{
	if (ExDBGetUserServerIndex(szName) == aIndex)
	{
		this->RetryPendingSales(szName);
	}

	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	int iSize = 0x1C;
	int iCount = 0;
	BYTE btResult = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore != NULL )
	{
		for ( int n = 0; n < MAX_PSTORE_OFFER; n++ )
		{
			PSTORE_OFFER * lpOffer = &lpStore->m_Offer[n];

			if ( lpOffer->iOfferID == -1 || lpOffer->btValid == 0 || lpOffer->m_Item[0].iItemID == -1 )
			{
				continue;
			}

			PStoreOfferToData(lpOffer, n, (PSTORE_OFFER_DATA *)&btBuffer[iSize]);
			iSize += sizeof(PSTORE_OFFER_DATA);
			iCount++;
		}

		btResult = 1;
	}

	PHeadSubSetW(btBuffer, 0x7C, 0x01, iSize);
	*(int *)&btBuffer[0x08] = iUserIndex;
	memcpy(&btBuffer[0x0C], szName, MAX_ACCOUNT_LEN+1);
	btBuffer[0x17] = btResult;
	*(int *)&btBuffer[0x18] = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

// 140061EA0: C2 7C:02 add offer (mode 0) / change price (mode 1) -> C2 7C:02 0x110
void CPersonalStoreDS::GDReqAddOffer(int aIndex, char * szName, int iUserIndex, BYTE btOfferIndex, BYTE btOfferType, BYTE btMode, BYTE * lpData1C,
	int iPriceMoney, int iPriceBless, int iPriceSoul, BYTE btItemCount, PSTORE_ITEM_DATA * lpItem)
{
	BYTE btBuffer[0x110];
	BYTE btResult;

	memset(btBuffer, 0, sizeof(btBuffer));
	PHeadSubSetW(btBuffer, 0x7C, 0x02, 0x110);
	*(int *)&btBuffer[0x08] = iUserIndex;
	memcpy(&btBuffer[0x0C], szName, MAX_ACCOUNT_LEN+1);
	btBuffer[0x18] = btMode;
	memcpy(&btBuffer[0x1C], lpData1C, 20);
	btBuffer[0x30] = btItemCount;

	if ( btMode == 0 )
	{
		btResult = this->AddOffer(szName, btOfferIndex, btOfferType, iPriceMoney, iPriceBless, iPriceSoul, btItemCount, lpItem);
	}
	else if ( btMode == 1 )
	{
		btResult = this->SetOfferPrice(szName, btOfferIndex, iPriceMoney, iPriceBless, iPriceSoul);
	}
	else
	{
		btResult = 0;
	}

	btBuffer[0x17] = btResult;

	PSTORE_OFFER_DATA * lpOfferData = (PSTORE_OFFER_DATA *)&btBuffer[0x38];

	lpOfferData->btOfferIndex = btOfferIndex;
	lpOfferData->btOfferType = btOfferType;
	lpOfferData->iPriceMoney = iPriceMoney;
	lpOfferData->iPriceBless = iPriceBless;
	lpOfferData->iPriceSoul = iPriceSoul;
	memcpy(lpOfferData->m_Item, lpItem, sizeof(lpOfferData->m_Item));

	if ( btResult == 1 )
	{
		if ( btMode == 0 )
		{
			this->InsertLog(PSTORE_LOG_ADD_OFFER, szName, NULL, btOfferIndex);
		}
		else if ( btMode == 1 )
		{
			this->InsertLog(PSTORE_LOG_CHANGE_PRICE, szName, NULL, btOfferIndex);
		}
	}

	DataSend(aIndex, btBuffer, 0x110);
}

// S22 IGC.DataServer_dump.exe sub_1400625A0. Local confirmed-sale
// continuation is tied to the current seller requesting its own store.
void CPersonalStoreDS::GDReqStoreState(int aIndex, char * szName, int iUserIndex, BYTE btType, BYTE btOpenParam, int iCoinType, char * szTitle)
{
	if (btType == 1 && ExDBGetUserServerIndex(szName) == aIndex)
	{
		this->RetryPendingSales(szName);
	}

	BYTE btBuffer[0x4C];

	memset(btBuffer, 0, sizeof(btBuffer));
	PHeadSubSetW(btBuffer, 0x7C, 0x03, 0x4C);
	*(int *)&btBuffer[0x08] = iUserIndex;
	memcpy(&btBuffer[0x0C], szName, MAX_ACCOUNT_LEN+1);
	btBuffer[0x18] = btType;
	btBuffer[0x46] = btOpenParam;
	*(int *)&btBuffer[0x48] = iCoinType;
	strncpy((char *)&btBuffer[0x19], szTitle, MAX_PSTORE_TITLE);

	if ( PercentSyntaxCheck(szTitle) == FALSE )
	{
		btBuffer[0x17] = 0;
	}
	else
	{
		btBuffer[0x17] = this->SetStoreState(szName, btType, aIndex, iCoinType, szTitle, btOpenParam);
	}

	DataSend(aIndex, btBuffer, 0x4C);
}

// 140060100: C2 7C:04 open stores of other users, pages of 100 (40 pages max)
void CPersonalStoreDS::GDReqStoreList(int aIndex, char * szName, int iUserIndex)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	PSTORE_ANS_PAGE * lpHead = (PSTORE_ANS_PAGE *)btBuffer;
	int iSize = sizeof(PSTORE_ANS_PAGE);
	int iCount = 0;
	BYTE btPage = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	EnterCriticalSection(&this->m_cs);

	for ( std::map<std::string, PSTORE_INFO>::iterator it = this->m_mapStore.begin(); it != this->m_mapStore.end() && btPage < MAX_PSTORE_LIST_PAGE; it++ )
	{
		if ( iCount >= MAX_PSTORE_LIST_PAGE_ENTRY )
		{
			PHeadSubSetW(btBuffer, 0x7C, 0x04, iSize);
			lpHead->iUserIndex = iUserIndex;
			memcpy(lpHead->szName, szName, MAX_ACCOUNT_LEN+1);
			lpHead->iCount = iCount;
			lpHead->btPage = btPage;
			lpHead->btMore = 1;

			DataSend(aIndex, btBuffer, iSize);

			btPage++;
			iSize = sizeof(PSTORE_ANS_PAGE);
			iCount = 0;
		}

		PSTORE_INFO * lpStore = &it->second;

		if ( lpStore->iOpen == 0 || lpStore->iServerIndex == -1 )
		{
			continue;
		}

		if ( lstrcmpiA(lpStore->szName, szName) == 0 )
		{
			continue;
		}

		PSTORE_LIST_DATA * lpData = (PSTORE_LIST_DATA *)&btBuffer[iSize];

		strncpy(lpData->szName, lpStore->szName, sizeof(lpData->szName));
		strncpy(lpData->szTitle, lpStore->szTitle, sizeof(lpData->szTitle));
		iSize += sizeof(PSTORE_LIST_DATA);
		iCount++;
	}

	LeaveCriticalSection(&this->m_cs);

	PHeadSubSetW(btBuffer, 0x7C, 0x04, iSize);
	lpHead->iUserIndex = iUserIndex;
	memcpy(lpHead->szName, szName, MAX_ACCOUNT_LEN+1);
	lpHead->iCount = iCount;
	lpHead->btPage = btPage;
	lpHead->btMore = 0;

	DataSend(aIndex, btBuffer, iSize);
}

// 1400603B0: C2 7C:05 offers of the open stores of other users (first item), pages of 100 (the offers of a store
// beyond the 100th entry of a page are skipped, as the dump)
void CPersonalStoreDS::GDReqOfferList(int aIndex, char * szName, int iUserIndex)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	PSTORE_ANS_PAGE * lpHead = (PSTORE_ANS_PAGE *)btBuffer;
	int iSize = sizeof(PSTORE_ANS_PAGE);
	int iCount = 0;
	BYTE btPage = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	EnterCriticalSection(&this->m_cs);

	for ( std::map<std::string, PSTORE_INFO>::iterator it = this->m_mapStore.begin(); it != this->m_mapStore.end() && btPage < MAX_PSTORE_LIST_PAGE; it++ )
	{
		if ( iCount >= MAX_PSTORE_LIST_PAGE_ENTRY )
		{
			PHeadSubSetW(btBuffer, 0x7C, 0x05, iSize);
			lpHead->iUserIndex = iUserIndex;
			memcpy(lpHead->szName, szName, MAX_ACCOUNT_LEN+1);
			lpHead->iCount = iCount;
			lpHead->btPage = btPage;
			lpHead->btMore = 1;

			DataSend(aIndex, btBuffer, iSize);

			btPage++;
			iSize = sizeof(PSTORE_ANS_PAGE);
			iCount = 0;
		}

		PSTORE_INFO * lpStore = &it->second;

		if ( lpStore->iOpen == 0 || lpStore->iServerIndex == -1 )
		{
			continue;
		}

		if ( lstrcmpiA(lpStore->szName, szName) == 0 )
		{
			continue;
		}

		for ( int n = 0; n < MAX_PSTORE_OFFER; n++ )
		{
			PSTORE_OFFER * lpOffer = &lpStore->m_Offer[n];

			if ( lpOffer->iOfferID == -1 || lpOffer->btValid == 0 || lpOffer->m_Item[0].iItemID == -1 )
			{
				continue;
			}

			PStoreOfferToSummary(lpStore, lpOffer, n, (PSTORE_OFFER_SUMMARY_DATA *)&btBuffer[iSize]);
			iSize += sizeof(PSTORE_OFFER_SUMMARY_DATA);
			iCount++;

			if ( iCount >= MAX_PSTORE_LIST_PAGE_ENTRY )
			{
				break;
			}
		}
	}

	LeaveCriticalSection(&this->m_cs);

	PHeadSubSetW(btBuffer, 0x7C, 0x05, iSize);
	lpHead->iUserIndex = iUserIndex;
	memcpy(lpHead->szName, szName, MAX_ACCOUNT_LEN+1);
	lpHead->iCount = iCount;
	lpHead->btPage = btPage;
	lpHead->btMore = 0;

	DataSend(aIndex, btBuffer, iSize);
}

// 140060780: C2 7C:06 search by item codes (any item of the offer), answered with 7C:05 pages (no page limit, as the dump)
void CPersonalStoreDS::GDReqOfferSearch(int aIndex, char * szName, int iUserIndex, int iCount, WORD * lpItemCode)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	PSTORE_ANS_PAGE * lpHead = (PSTORE_ANS_PAGE *)btBuffer;
	int iSize = sizeof(PSTORE_ANS_PAGE);
	int iEntry = 0;
	BYTE btPage = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	EnterCriticalSection(&this->m_cs);

	for ( std::map<std::string, PSTORE_INFO>::iterator it = this->m_mapStore.begin(); it != this->m_mapStore.end(); it++ )
	{
		if ( iEntry >= MAX_PSTORE_LIST_PAGE_ENTRY )
		{
			PHeadSubSetW(btBuffer, 0x7C, 0x05, iSize);
			lpHead->iUserIndex = iUserIndex;
			memcpy(lpHead->szName, szName, MAX_ACCOUNT_LEN+1);
			lpHead->iCount = iEntry;
			lpHead->btPage = btPage;
			lpHead->btMore = 1;

			DataSend(aIndex, btBuffer, iSize);

			btPage++;
			iSize = sizeof(PSTORE_ANS_PAGE);
			iEntry = 0;
		}

		PSTORE_INFO * lpStore = &it->second;

		if ( lpStore->iOpen == 0 || lpStore->iServerIndex == -1 )
		{
			continue;
		}

		if ( lstrcmpiA(lpStore->szName, szName) == 0 )
		{
			continue;
		}

		for ( int n = 0; n < MAX_PSTORE_OFFER; n++ )
		{
			PSTORE_OFFER * lpOffer = &lpStore->m_Offer[n];

			if ( lpOffer->iOfferID == -1 || lpOffer->btValid == 0 || lpOffer->m_Item[0].iItemID == -1 )
			{
				continue;
			}

			bool bFound = false;

			for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM && bFound == false; i++ )
			{
				int iItemCode = lpOffer->m_Item[i].btType * 512 + lpOffer->m_Item[i].wIndex;

				for ( int k = 0; k < iCount; k++ )
				{
					if ( iItemCode == lpItemCode[k] )
					{
						bFound = true;
						break;
					}
				}
			}

			if ( bFound == false )
			{
				continue;
			}

			if ( iSize + (int)sizeof(PSTORE_OFFER_SUMMARY_DATA) > PSTORE_SEND_BUFFER_SIZE )
			{
				continue;
			}

			PStoreOfferToSummary(lpStore, lpOffer, n, (PSTORE_OFFER_SUMMARY_DATA *)&btBuffer[iSize]);
			iSize += sizeof(PSTORE_OFFER_SUMMARY_DATA);
			iEntry++;
		}
	}

	LeaveCriticalSection(&this->m_cs);

	PHeadSubSetW(btBuffer, 0x7C, 0x05, iSize);
	lpHead->iUserIndex = iUserIndex;
	memcpy(lpHead->szName, szName, MAX_ACCOUNT_LEN+1);
	lpHead->iCount = iEntry;
	lpHead->btPage = btPage;
	lpHead->btMore = 0;

	DataSend(aIndex, btBuffer, iSize);
}

// 140060BB0: C2 7C:07 offers of an open store (result 1 ok, 2 closed / none)
void CPersonalStoreDS::GDReqSellerOffers(int aIndex, char * szName, int iUserIndex, char * szSellerName)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	int iSize = 0x54;
	int iCount = 0;

	memset(btBuffer, 0, sizeof(btBuffer));
	*(int *)&btBuffer[0x08] = iUserIndex;
	memcpy(&btBuffer[0x0C], szName, MAX_ACCOUNT_LEN+1);
	memcpy(&btBuffer[0x17], szSellerName, MAX_ACCOUNT_LEN+1);

	PSTORE_INFO * lpStore = NULL;

	if ( this->GetStoreOpen(szSellerName) != 0 )
	{
		lpStore = this->GetStore(szSellerName);
	}

	if ( lpStore == NULL )
	{
		btBuffer[0x22] = 2;
	}
	else
	{
		strncpy((char *)&btBuffer[0x23], lpStore->szTitle, MAX_PSTORE_TITLE);

		for ( int n = 0; n < MAX_PSTORE_OFFER; n++ )
		{
			PSTORE_OFFER * lpOffer = &lpStore->m_Offer[n];

			if ( lpOffer->iOfferID == -1 || lpOffer->btValid == 0 || lpOffer->m_Item[0].iItemID == -1 )
			{
				continue;
			}

			PStoreOfferToData(lpOffer, n, (PSTORE_OFFER_DATA *)&btBuffer[iSize]);
			iSize += sizeof(PSTORE_OFFER_DATA);
			iCount++;
		}

		btBuffer[0x22] = (iCount == 0) ? 2 : 1;
	}

	PHeadSubSetW(btBuffer, 0x7C, 0x07, iSize);
	*(int *)&btBuffer[0x50] = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

// items of an offer for 7C:08 / 7C:09: true with the n first items when the offer is valid
static bool PStoreFillOfferItems(PSTORE_OFFER * lpOffer, PSTORE_ANS_OFFER_ITEMS * lpMsg)
{
	if ( lpOffer == NULL || lpOffer->iOfferID == -1 || lpOffer->btValid == 0 )
	{
		return false;
	}

	int iCount = PStoreGetItemCount(lpOffer);

	if ( iCount == 0 )
	{
		return false;
	}

	lpMsg->btItemCount = 0;

	for ( int i = 0; i < iCount; i++ )
	{
		PStoreItemToData(&lpOffer->m_Item[i], &lpMsg->m_Item[i]);
		lpMsg->btItemCount++;
	}

	lpMsg->iPriceMoney = lpOffer->iPriceMoney;
	lpMsg->iPriceBless = lpOffer->iPriceBless;
	lpMsg->iPriceSoul = lpOffer->iPriceSoul;
	return true;
}

// 140060EC0: C2 7C:08 offer of an open store
void CPersonalStoreDS::GDReqOfferDetail(int aIndex, char * szName, int iUserIndex, char * szSellerName, BYTE btOfferIndex)
{
	PSTORE_ANS_OFFER_ITEMS pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x08, sizeof(pMsg));
	pMsg.iUserIndex = iUserIndex;
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szSellerName, szSellerName, MAX_ACCOUNT_LEN+1);
	pMsg.btOfferIndex = btOfferIndex;

	if ( this->GetStoreOpen(szSellerName) != 0 && PStoreFillOfferItems(this->GetOffer(szSellerName, btOfferIndex), &pMsg) == true )
	{
		pMsg.btResult = 1;
	}
	else
	{
		pMsg.btResult = 2;
		pMsg.btItemCount = 0;
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140061C50: C2 7C:09 offer of the own store (no open check)
void CPersonalStoreDS::GDReqMyOfferDetail(int aIndex, char * szName, int iUserIndex, char * szSellerName, BYTE btOfferIndex)
{
	PSTORE_ANS_OFFER_ITEMS pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x09, sizeof(pMsg));
	pMsg.iUserIndex = iUserIndex;
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szSellerName, szSellerName, MAX_ACCOUNT_LEN+1);
	pMsg.btOfferIndex = btOfferIndex;

	if ( this->GetStore(szSellerName) != NULL && PStoreFillOfferItems(this->GetOffer(szSellerName, btOfferIndex), &pMsg) == true )
	{
		pMsg.btResult = 1;
	}
	else
	{
		pMsg.btResult = 2;
		pMsg.btItemCount = 0;
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22 IGC.DataServer_dump.exe sub_140062270. Same price correction as
// purchase: all three signed prices describe the same offer, not any one match.
void CPersonalStoreDS::GDReqWithdraw(int aIndex, char * szName, int iUserIndex, BYTE btOfferIndex, BYTE * lpData1C, int iItemCount,
	int iPriceMoney, int iPriceBless, int iPriceSoul)
{
	BYTE btBuffer[0x140];
	BYTE btResult = 0;

	memset(btBuffer, 0, sizeof(btBuffer));
	PHeadSubSetW(btBuffer, 0x7C, 0x0A, 0x140);
	*(int *)&btBuffer[0x08] = iUserIndex;
	memcpy(&btBuffer[0x0C], szName, MAX_ACCOUNT_LEN+1);
	btBuffer[0x17] = btOfferIndex;
	memcpy(&btBuffer[0x1C], lpData1C, 0x4B);

	if ( this->GetStoreOpen(szName) != 1 )
	{
		PSTORE_INFO * lpStore = this->GetStore(szName);
		PSTORE_OFFER * lpOffer = (lpStore != NULL) ? this->GetOffer(szName, btOfferIndex) : NULL;

		if ( lpOffer != NULL && lpOffer->iOfferID != -1 && lpOffer->btValid != 0 )
		{
			int iCount = PStoreGetItemCount(lpOffer);

			if ( iCount != 0 && iItemCount == iCount &&
				(iPriceMoney == lpOffer->iPriceMoney && iPriceBless == lpOffer->iPriceBless && iPriceSoul == lpOffer->iPriceSoul) )
			{
				PSTORE_ITEM_DATA * lpItemData = (PSTORE_ITEM_DATA *)&btBuffer[0x78];

				for ( int i = 0; i < iCount; i++ )
				{
					PStoreItemToData(&lpOffer->m_Item[i], &lpItemData[i]);
				}

				this->SetOfferValid(lpStore->szName, btOfferIndex, 0);

				btBuffer[0x75] = iCount;
				*(int *)&btBuffer[0x68] = lpOffer->iPriceMoney;
				*(int *)&btBuffer[0x6C] = lpOffer->iPriceBless;
				*(int *)&btBuffer[0x70] = lpOffer->iPriceSoul;
				btResult = 1;
			}
		}
	}

	btBuffer[0x74] = btResult;

	DataSend(aIndex, btBuffer, 0x140);
}

// 140062530: C2 7C:0B end of the withdrawal (restore, or log and delete)
void CPersonalStoreDS::GDReqWithdrawResult(char * szName, BYTE btOfferIndex, BYTE btRestore)
{
	if ( btRestore == 1 )
	{
		this->SetOfferValid(szName, btOfferIndex, 1);
		return;
	}

	this->InsertLog(PSTORE_LOG_WITHDRAW, szName, NULL, btOfferIndex);
	this->DeleteOffer(szName, btOfferIndex);
}

// S22 IGC.DataServer_dump.exe sub_140061110. Local correction associates
// the actual reservation with its buyer backend/name, offer ID and three prices.
// Preserve72 pre-payment correlation; FALSE send releases only this reservation.
void CPersonalStoreDS::GDReqBuy(int aIndex, char * szName, int iUserIndex, char * szSellerName, BYTE btOfferIndex, BYTE * lpItemInfo, int iCoinType,
	int iItemCount, int iPriceMoney, int iPriceBless, int iPriceSoul, int iGremorySpace, int iCoinAmount, SDHP_REQ_PSTORE_BUY * lpRequest, int bCoinChecked)
{
	EnterCriticalSection(&this->m_cs);

	PSTORE_ANS_BUY pMsg{};

	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x0C, sizeof(pMsg));
	pMsg.iUserIndex = iUserIndex;
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szSellerName, szSellerName, MAX_ACCOUNT_LEN+1);
	pMsg.btOfferIndex = btOfferIndex;
	memcpy(pMsg.btItemInfo, lpItemInfo, sizeof(pMsg.btItemInfo));

	int iOpen = this->GetStoreOpen(szSellerName);
	int iServerIndex = this->GetStoreServerIndex(szSellerName);
	BOOL bConnected = this->IsServerConnected(iServerIndex);

	pMsg.btResult = 3;

	PSTORE_INFO * lpStore = NULL;

	if ( (BYTE)iOpen != 0 && bConnected != FALSE )
	{
		lpStore = this->GetStore(szSellerName);
	}

	if ( lpStore != NULL )
	{
		if ( lpStore->iCoinType != iCoinType && iServerIndex != aIndex )
		{
			pMsg.btResult = 100;
			pMsg.iCoinType = lpStore->iCoinType;
			pMsg.iChannel = (g_ServerMng.GetServer(iServerIndex)->m_ServerCode % 20) + 1;
		}
		else
		{
			PSTORE_OFFER * lpOffer = this->GetOffer(szSellerName, btOfferIndex);

			if ( lpOffer != NULL && lpOffer->iOfferID != -1 && lpOffer->btValid != 0 )
			{
				int iCount = PStoreGetItemCount(lpOffer);

				pMsg.btResult = 0;

				if ( iCount != 0 && iItemCount == iCount &&
					(iPriceMoney == lpOffer->iPriceMoney && iPriceBless == lpOffer->iPriceBless && iPriceSoul == lpOffer->iPriceSoul) )
				{
					int iSpace = this->GetGremoryCaseSpace(lpStore->szAccountID, lpStore->szName);

					if ( iSpace <= 0 || (unsigned int)iSpace < (unsigned int)iGremorySpace )
					{
						pMsg.btResult = 6;
					}
					else if ( bCoinChecked == 0 && PStoreIsLimitedCoin(lpStore->iCoinType, iCoinAmount) == TRUE )
					{
						pMsg.btResult = 3;

						if (this->m_iNextCoinCheck < INT_MAX)
						{
							SDHP_PSTORE_COIN_CHECK pCheck{};
							PSTORE_PENDING_COIN_CHECK Pending{};
							int iCheckID = ++this->m_iNextCoinCheck;

							Pending.iBuyerServerIndex = aIndex;
							Pending.iSellerServerIndex = iServerIndex;
							memcpy(&Pending.Buy, lpRequest, sizeof(Pending.Buy));
							this->m_PendingCoinChecks.insert(std::make_pair(iCheckID, Pending));

							PHeadSubSetW((LPBYTE)&pCheck, 0x7C, 0x15, sizeof(pCheck));
							pCheck.iServerIndex = iCheckID;
							memcpy(pCheck.btBuy, lpRequest, sizeof(pCheck.btBuy));

							if (DataSend(iServerIndex, (LPBYTE)&pCheck, sizeof(pCheck)) != FALSE)
							{
								LeaveCriticalSection(&this->m_cs);
								return;
							}

							this->m_PendingCoinChecks.erase(iCheckID);
						}
					}
					else
					{
						for ( int i = 0; i < iCount; i++ )
						{
							PStoreItemToData(&lpOffer->m_Item[i], &pMsg.m_Item[i]);
						}

						if (this->SetOfferValid(lpStore->szName, btOfferIndex, 0) != 0)
						{
							PSTORE_PENDING_BUY Pending{};

							Pending.iBuyerServerIndex = aIndex;
							Pending.iOfferID = lpOffer->iOfferID;
							Pending.iPriceMoney = lpOffer->iPriceMoney;
							Pending.iPriceBless = lpOffer->iPriceBless;
							Pending.iPriceSoul = lpOffer->iPriceSoul;
							memcpy(Pending.szBuyerName, szName, sizeof(Pending.szBuyerName));
							memcpy(Pending.szSellerName, szSellerName, sizeof(Pending.szSellerName));
							memcpy(Pending.szSellerAccountID, lpStore->szAccountID, sizeof(Pending.szSellerAccountID));
							Pending.btOfferIndex = btOfferIndex;
							this->m_PendingBuys[std::make_pair(PStoreKey(szSellerName), btOfferIndex)] = Pending;

							pMsg.btItemCount = iCount;
							pMsg.iPriceMoney = lpOffer->iPriceMoney;
							pMsg.iPriceBless = lpOffer->iPriceBless;
							pMsg.iPriceSoul = lpOffer->iPriceSoul;
							pMsg.btResult = 1;
						}
					}
				}
			}
		}
	}

	if (DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg)) == FALSE && pMsg.btResult == 1)
	{
		this->SetOfferValid(szSellerName, btOfferIndex, 1);
		this->m_PendingBuys.erase(std::make_pair(PStoreKey(szSellerName), btOfferIndex));
	}

	if ( pMsg.btResult == 6 )
	{
		PSTORE_SELLER_NOTICE pNotice{};

		PHeadSubSetW((LPBYTE)&pNotice, 0x7C, 0x0E, sizeof(pNotice));
		memcpy(pNotice.szName, szName, MAX_ACCOUNT_LEN+1);
		memcpy(pNotice.szSellerName, szSellerName, MAX_ACCOUNT_LEN+1);
		pNotice.btReason = 2;
		pNotice.btOfferIndex = btOfferIndex;
		pNotice.iPriceMoney = iPriceMoney;
		pNotice.iPriceBless = iPriceBless;
		pNotice.iPriceSoul = iPriceSoul;
		pNotice.iOfferCount = this->GetOfferCount(szSellerName);

		DataSend(iServerIndex, (LPBYTE)&pNotice, sizeof(pNotice));
	}

	LeaveCriticalSection(&this->m_cs);
}

// S22 IGC.DataServer_dump.exe sub_140061850. Local correction validates
// reservation ownership before cancel/commit, ignores duplicates and uses the
// current seller character binding even when its store is closed or moved.
void CPersonalStoreDS::GDReqBuyResult(int iBuyerServerIndex, char * szName, char * szSellerName, BYTE btOfferIndex, int iPriceMoney, int iPriceBless, int iPriceSoul, BYTE btCancel)
{
	EnterCriticalSection(&this->m_cs);
	std::map<std::pair<std::string, BYTE>, PSTORE_PENDING_BUY>::iterator it = this->m_PendingBuys.find(std::make_pair(PStoreKey(szSellerName), btOfferIndex));

	if (it == this->m_PendingBuys.end() || it->second.iBuyerServerIndex != iBuyerServerIndex || strcmp(it->second.szBuyerName, szName) != 0 || btCancel > 1)
	{
		LeaveCriticalSection(&this->m_cs);
		return;
	}

	PSTORE_PENDING_BUY* lpBuy = &it->second;
	PSTORE_OFFER* lpOffer = this->GetOffer(szSellerName, btOfferIndex);

	if (lpBuy->bBuyerConfirmed == true || lpOffer == NULL || lpOffer->iOfferID != lpBuy->iOfferID || lpOffer->btValid != 0)
	{
		LeaveCriticalSection(&this->m_cs);
		return;
	}

	if (btCancel == 1)
	{
		this->SetOfferValid(szSellerName, btOfferIndex, 1);
		this->m_PendingBuys.erase(it);
		LeaveCriticalSection(&this->m_cs);
		return;
	}

	if (iPriceMoney != lpBuy->iPriceMoney || iPriceBless != lpBuy->iPriceBless || iPriceSoul != lpBuy->iPriceSoul)
	{
		LeaveCriticalSection(&this->m_cs);
		return;
	}

	lpBuy->bBuyerConfirmed = true;

	if (this->CompletePendingBuy(lpBuy) != FALSE)
	{
		this->m_PendingBuys.erase(it);
	}

	LeaveCriticalSection(&this->m_cs);
}

// Local integration of S22 IGC.DataServer_dump.exe sub_140061850,
// sub_14005EC00 and sub_140064890. Caller owns EX cache lifetime and m_cs.
// A confirmed sale waits for a live seller; SQL failures leave the RAM offer.
// Retry only an explicitly FALSE payout send, never a TRUE send or ambiguous ACK.
BOOL CPersonalStoreDS::CompletePendingBuy(PSTORE_PENDING_BUY* lpBuy)
{
	int iSellerServerIndex = ExDBGetUserServerIndex(lpBuy->szSellerName);

	if (this->IsServerConnected(iSellerServerIndex) == FALSE)
	{
		return FALSE;
	}

	BYTE btOfferIndex = lpBuy->btOfferIndex;
	PSTORE_INFO* lpSeller = this->GetStore(lpBuy->szSellerName);

	if (lpSeller == NULL || strcmp(lpSeller->szAccountID, lpBuy->szSellerAccountID) != 0)
	{
		return FALSE;
	}

	if (lpBuy->bDatabaseCommitted == false)
	{
		PSTORE_OFFER* lpOffer = this->GetOffer(lpBuy->szSellerName, btOfferIndex);

		if (lpOffer == NULL || lpOffer->iOfferID != lpBuy->iOfferID || lpOffer->btValid != 0)
		{
			return FALSE;
		}

		CQuery& qStore = this->m_DBQuery[0];
		BOOL bResult = qStore.ExecQuery("BEGIN TRANSACTION");
		qStore.Close();

		if (bResult != FALSE)
		{
			bResult = this->InsertLog(PSTORE_LOG_SOLD, lpBuy->szSellerName, lpBuy->szBuyerName, btOfferIndex);
		}

		if (bResult != FALSE)
		{
			bResult = this->DeleteOfferRows(lpOffer);
		}

		if (bResult != FALSE)
		{
			bResult = qStore.ExecQuery("COMMIT TRANSACTION");
			qStore.Close();
		}

		if (bResult == FALSE)
		{
			qStore.ExecQuery("IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION");
			qStore.Close();
			return FALSE;
		}

		PStoreInitOffer(lpOffer);
		lpBuy->bDatabaseCommitted = true;
	}

	PSTORE_SELLER_NOTICE pNotice{};

	PHeadSubSetW((LPBYTE)&pNotice, 0x7C, 0x0E, sizeof(pNotice));
	memcpy(pNotice.szName, lpBuy->szBuyerName, sizeof(pNotice.szName));
	memcpy(pNotice.szSellerName, lpBuy->szSellerName, sizeof(pNotice.szSellerName));
	pNotice.btReason = 1;
	pNotice.btOfferIndex = btOfferIndex;
	pNotice.iPriceMoney = lpBuy->iPriceMoney;
	pNotice.iPriceBless = lpBuy->iPriceBless;
	pNotice.iPriceSoul = lpBuy->iPriceSoul;
	pNotice.iOfferCount = this->GetOfferCount(lpBuy->szSellerName);

	return CExDBProtocol::SendToGameServer(iSellerServerIndex, (LPBYTE)&pNotice, sizeof(pNotice));
}

// Local settlement continuation of S22 IGC.DataServer_dump.exe sub_140061850.
// Re-enter only from the seller's own offer/open request after GS user checks;
// this is not a periodic timeout, blind resend or durable pending-payment queue.
void CPersonalStoreDS::RetryPendingSales(char* szSellerName)
{
	EnterCriticalSection(&this->m_cs);

	for (std::map<std::pair<std::string, BYTE>, PSTORE_PENDING_BUY>::iterator it = this->m_PendingBuys.begin(); it != this->m_PendingBuys.end();)
	{
		PSTORE_PENDING_BUY* lpBuy = &it->second;

		if (lpBuy->bBuyerConfirmed == true && PStoreKey(lpBuy->szSellerName) == PStoreKey(szSellerName) && this->CompletePendingBuy(lpBuy) != FALSE)
		{
			it = this->m_PendingBuys.erase(it);
		}
		else
		{
			it++;
		}
	}

	LeaveCriticalSection(&this->m_cs);
}

// 140062830: C2 7C:0F level / exp of the pets of an offer (T_PetItem_Info)
void CPersonalStoreDS::GDReqPetInfo(int aIndex, int iUserIndex, char * szName, int iParam, BYTE btOfferIndex)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	std::map<int, INT64> mapSerial;
	int iCount = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	PSTORE_OFFER * lpOffer = this->GetOffer(szName, btOfferIndex);

	if ( lpOffer != NULL )
	{
		for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
		{
			if ( lpOffer->m_Item[i].iItemID != -1 && lpOffer->m_Item[i].i64Serial != 0 )
			{
				mapSerial.insert(std::pair<int, INT64>(i, lpOffer->m_Item[i].i64Serial));
			}
		}
	}

	CQuery & qStore = this->m_DBQuery[0];
	PSTORE_PET_DATA * lpData = (PSTORE_PET_DATA *)&btBuffer[0x20];

	for ( std::map<int, INT64>::iterator it = mapSerial.begin(); it != mapSerial.end(); it++ )
	{
		qStore.ExecQuery("SELECT Pet_Level, Pet_Exp FROM T_PetItem_Info WHERE ItemSerial=%I64d", it->second);

		if ( qStore.Fetch() != SQL_NO_DATA )
		{
			PSTORE_ITEM * lpItem = &lpOffer->m_Item[it->first];

			lpData->wItemCode = lpItem->btType * 512 + lpItem->wIndex;
			lpData->btPetLevel = qStore.GetAsInteger("Pet_Level");
			lpData->i64PetExp = qStore.GetAsInteger64("Pet_Exp");
			lpData->btDurability = lpItem->btDurability;
			lpData->btItemPos = it->first;
			lpData->i64Serial = it->second;
			lpData++;
			iCount++;
		}

		qStore.Close();
	}

	int iSize = (iCount + 1) * 0x20;

	PHeadSubSetW(btBuffer, 0x7C, 0x0F, iSize);
	*(int *)&btBuffer[0x08] = iUserIndex;
	memcpy(&btBuffer[0x0C], szName, MAX_ACCOUNT_LEN+1);
	btBuffer[0x17] = btOfferIndex;
	*(int *)&btBuffer[0x18] = iParam;
	*(int *)&btBuffer[0x1C] = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

// harmony option row (IGC_HarmonyItemData) of a serial, false when missing
static bool PStoreGetHarmony(CQuery & Query, INT64 i64Serial, PSTORE_HARMONY_DATA * lpData)
{
	bool bResult = false;

	Query.ExecQuery("SELECT Opt1, Opt1value, Opt2, Opt2value, Opt3, Opt3value FROM IGC_HarmonyItemData WHERE Serial=%I64d", i64Serial);

	if ( Query.Fetch() != SQL_NO_DATA )
	{
		lpData->btOpt1 = Query.GetAsInteger("Opt1");
		lpData->wOpt1Value = Query.GetAsInteger("Opt1value");
		lpData->btOpt2 = Query.GetAsInteger("Opt2");
		lpData->wOpt2Value = Query.GetAsInteger("Opt2value");
		lpData->btOpt3 = Query.GetAsInteger("Opt3");
		lpData->wOpt3Value = Query.GetAsInteger("Opt3value");
		bResult = true;
	}

	Query.Close();
	return bResult;
}

// 140062BF0: C2 7C:10 harmony options: type 0 first item of an offer, 1 first item of every offer of the store,
// 2 every item of an offer
void CPersonalStoreDS::GDReqHarmonyInfo(int aIndex, int iUserIndex, char * szName, BYTE btType, BYTE btOfferIndex)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	int iCount = 0;
	PSTORE_HARMONY_DATA * lpData = (PSTORE_HARMONY_DATA *)&btBuffer[0x20];
	CQuery & qStore = this->m_DBQuery[0];

	memset(btBuffer, 0, sizeof(btBuffer));

	if ( btType == 0 )
	{
		PSTORE_OFFER * lpOffer = this->GetOffer(szName, btOfferIndex);

		if ( lpOffer != NULL && lpOffer->m_Item[0].i64Serial != -1 )
		{
			if ( PStoreGetHarmony(qStore, lpOffer->m_Item[0].i64Serial, lpData) == true )
			{
				lpData->i64Serial = lpOffer->m_Item[0].i64Serial;
				iCount++;
			}
		}
	}
	else if ( btType == 1 || btType == 2 )
	{
		std::map<int, INT64> mapSerial;

		if ( btType == 1 )
		{
			PSTORE_INFO * lpStore = this->GetStore(szName);

			if ( lpStore != NULL )
			{
				for ( int n = 0; n < MAX_PSTORE_OFFER; n++ )
				{
					if ( lpStore->m_Offer[n].iOfferID != -1 && lpStore->m_Offer[n].m_Item[0].i64Serial != 0 )
					{
						mapSerial.insert(std::pair<int, INT64>(n, lpStore->m_Offer[n].m_Item[0].i64Serial));
					}
				}
			}
		}
		else
		{
			PSTORE_OFFER * lpOffer = this->GetOffer(szName, btOfferIndex);

			if ( lpOffer != NULL )
			{
				for ( int i = 0; i < MAX_PSTORE_OFFER_ITEM; i++ )
				{
					if ( lpOffer->m_Item[i].iItemID != -1 && lpOffer->m_Item[i].i64Serial != 0 )
					{
						mapSerial.insert(std::pair<int, INT64>(i, lpOffer->m_Item[i].i64Serial));
					}
				}
			}
		}

		for ( std::map<int, INT64>::iterator it = mapSerial.begin(); it != mapSerial.end(); it++ )
		{
			if ( PStoreGetHarmony(qStore, it->second, lpData) == true )
			{
				lpData->btPos = it->first;
				lpData->i64Serial = it->second;
				lpData++;
				iCount++;
			}
		}
	}

	int iSize = (iCount + 1) * 0x20;

	PHeadSubSetW(btBuffer, 0x7C, 0x10, iSize);
	*(int *)&btBuffer[0x08] = iUserIndex;
	btBuffer[0x0C] = btType;
	memcpy(&btBuffer[0x0D], szName, MAX_ACCOUNT_LEN+1);
	btBuffer[0x18] = btOfferIndex;
	*(int *)&btBuffer[0x1C] = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

// errtel row of IGC_PentagramInfoSelectOne, false when missing
static bool PStoreGetPentagram(CQuery & Query, PSTORE_INFO * lpStore, BYTE btJewelIndex, PSTORE_PENTAGRAM_DATA * lpData)
{
	bool bResult = false;

	Query.ExecQuery("EXEC IGC_PentagramInfoSelectOne '%s', '%s', %d, %d", SQL_ESCAPE(lpStore->szAccountID), SQL_ESCAPE(lpStore->szName), 0, btJewelIndex);

	short sqlReturn = Query.Fetch();

	if ( sqlReturn != SQL_NO_DATA && sqlReturn != SQL_ERROR )
	{
		char szColumn[32];

		lpData->btPad00 = 0;
		lpData->btJewelIndex = Query.GetAsInteger("JewelIndex");
		lpData->btItemType = Query.GetAsInteger("ItemType");
		lpData->wItemIndex = Query.GetAsInteger("ItemIndex");
		lpData->btMainAttribute = Query.GetAsInteger("MainAttribute");
		lpData->btJewelLevel = Query.GetAsInteger("JewelLevel");

		for ( int i = 0; i < 5; i++ )
		{
			sprintf_s(szColumn, "Rank%d", i + 1);
			lpData->btRank[i][0] = Query.GetAsInteger(szColumn);
			sprintf_s(szColumn, "Rank%dLevel", i + 1);
			lpData->btRank[i][1] = Query.GetAsInteger(szColumn);
		}

		lpData->btSetOption = Query.GetAsInteger("SetOption");
		bResult = true;
	}

	Query.Close();
	return bResult;
}

// wing core row of IGC_WingCoreInfoSelectOne, false when missing
static bool PStoreGetWingCore(CQuery & Query, PSTORE_INFO * lpStore, BYTE btCoreIndex, PSTORE_WINGCORE_DATA * lpData)
{
	bool bResult = false;

	Query.ExecQuery("EXEC IGC_WingCoreInfoSelectOne '%s', '%s', %d, %d", SQL_ESCAPE(lpStore->szAccountID), SQL_ESCAPE(lpStore->szName), 0, btCoreIndex);

	short sqlReturn = Query.Fetch();

	if ( sqlReturn != SQL_NO_DATA && sqlReturn != SQL_ERROR )
	{
		lpData->btPad00 = 0;
		lpData->btCoreIndex = Query.GetAsInteger("CoreIndex");
		lpData->wItemType = Query.GetAsInteger("ItemType");
		lpData->btCoreLevel = Query.GetAsInteger("CoreLevel");
		lpData->btOption1 = Query.GetAsInteger("Option1");
		lpData->btOption2 = Query.GetAsInteger("Option2");
		bResult = true;
	}

	Query.Close();
	return bResult;
}

// 140063390: C2 7C:11 errtels of the seller (no answer when the store is missing)
void CPersonalStoreDS::GDReqPentagramInfo(int aIndex, int iUserIndex, char * szName, int iCount, BYTE * lpIndex)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	int iSize = 0x0C;
	int iFound = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL )
	{
		return;
	}

	for ( int i = 0; i < iCount; i++ )
	{
		if ( iSize + (int)sizeof(PSTORE_PENTAGRAM_DATA) > PSTORE_SEND_BUFFER_SIZE )
		{
			break;
		}

		if ( PStoreGetPentagram(this->m_DBQuery[0], lpStore, lpIndex[i], (PSTORE_PENTAGRAM_DATA *)&btBuffer[iSize]) == true )
		{
			iSize += sizeof(PSTORE_PENTAGRAM_DATA);
			iFound++;
		}
	}

	PHeadSubSetW(btBuffer, 0x7C, 0x11, iSize);
	btBuffer[0x05] = iFound;
	*(int *)&btBuffer[0x08] = iUserIndex;

	DataSend(aIndex, btBuffer, iSize);
}

// 140063720: C2 7C:12 errtels of a sold offer: same answer to the GameServer of the buyer (target 0) and of the seller (target 1)
void CPersonalStoreDS::GDReqPentagramMove(int aIndex, char * szName, char * szSellerName, BYTE * lpOldIndex, BYTE * lpNewIndex)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	int iSize = sizeof(PSTORE_ANS_SOCKET_HEAD);
	int iFound = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	PSTORE_INFO * lpStore = this->GetStore(szSellerName);

	if ( lpStore == NULL )
	{
		return;
	}

	int iServerIndex = this->GetStoreServerIndex(szSellerName);

	if ( iServerIndex == -1 )
	{
		return;
	}

	for ( int i = 0; i < 5; i++ )
	{
		if ( lpOldIndex[i] >= 0xFE )
		{
			continue;
		}

		if ( PStoreGetPentagram(this->m_DBQuery[0], lpStore, lpOldIndex[i], (PSTORE_PENTAGRAM_DATA *)&btBuffer[iSize]) == true )
		{
			iSize += sizeof(PSTORE_PENTAGRAM_DATA);
			iFound++;
		}
	}

	PSTORE_ANS_SOCKET_HEAD * lpHead = (PSTORE_ANS_SOCKET_HEAD *)btBuffer;

	PHeadSubSetW(btBuffer, 0x7C, 0x12, iSize);
	lpHead->btCount = iFound;
	memcpy(lpHead->btOldIndex, lpOldIndex, 5);
	memcpy(lpHead->btNewIndex, lpNewIndex, 5);

	strncpy(lpHead->szName, szName, sizeof(lpHead->szName));
	lpHead->btTarget = 0;
	DataSend(aIndex, btBuffer, iSize);

	strncpy(lpHead->szName, szSellerName, sizeof(lpHead->szName));
	lpHead->btTarget = 1;
	DataSend(iServerIndex, btBuffer, iSize);
}

// 140063B10: C2 7C:13 wing cores of the seller (no answer when the store is missing)
void CPersonalStoreDS::GDReqWingCoreInfo(int aIndex, int iUserIndex, char * szName, int iCount, BYTE * lpIndex)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	int iSize = 0x0C;
	int iFound = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	PSTORE_INFO * lpStore = this->GetStore(szName);

	if ( lpStore == NULL )
	{
		return;
	}

	for ( int i = 0; i < iCount; i++ )
	{
		if ( iSize + (int)sizeof(PSTORE_WINGCORE_DATA) > PSTORE_SEND_BUFFER_SIZE )
		{
			break;
		}

		if ( PStoreGetWingCore(this->m_DBQuery[0], lpStore, lpIndex[i], (PSTORE_WINGCORE_DATA *)&btBuffer[iSize]) == true )
		{
			iSize += sizeof(PSTORE_WINGCORE_DATA);
			iFound++;
		}
	}

	PHeadSubSetW(btBuffer, 0x7C, 0x13, iSize);
	btBuffer[0x05] = iFound;
	*(int *)&btBuffer[0x08] = iUserIndex;

	DataSend(aIndex, btBuffer, iSize);
}

// 140063D40: C2 7C:14 wing cores of a sold offer (as 7C:12)
void CPersonalStoreDS::GDReqWingCoreMove(int aIndex, char * szName, char * szSellerName, BYTE * lpOldIndex, BYTE * lpNewIndex)
{
	BYTE btBuffer[PSTORE_SEND_BUFFER_SIZE];
	int iSize = sizeof(PSTORE_ANS_SOCKET_HEAD);
	int iFound = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	PSTORE_INFO * lpStore = this->GetStore(szSellerName);

	if ( lpStore == NULL )
	{
		return;
	}

	int iServerIndex = this->GetStoreServerIndex(szSellerName);

	if ( iServerIndex == -1 )
	{
		return;
	}

	for ( int i = 0; i < 5; i++ )
	{
		if ( lpOldIndex[i] >= 0xFE )
		{
			continue;
		}

		if ( PStoreGetWingCore(this->m_DBQuery[0], lpStore, lpOldIndex[i], (PSTORE_WINGCORE_DATA *)&btBuffer[iSize]) == true )
		{
			iSize += sizeof(PSTORE_WINGCORE_DATA);
			iFound++;
		}
	}

	PSTORE_ANS_SOCKET_HEAD * lpHead = (PSTORE_ANS_SOCKET_HEAD *)btBuffer;

	PHeadSubSetW(btBuffer, 0x7C, 0x14, iSize);
	lpHead->btCount = iFound;
	memcpy(lpHead->btOldIndex, lpOldIndex, 5);
	memcpy(lpHead->btNewIndex, lpNewIndex, 5);

	strncpy(lpHead->szName, szName, sizeof(lpHead->szName));
	lpHead->btTarget = 0;
	DataSend(aIndex, btBuffer, iSize);

	strncpy(lpHead->szName, szSellerName, sizeof(lpHead->szName));
	lpHead->btTarget = 1;
	DataSend(iServerIndex, btBuffer, iSize);
}

// S22 IGC.DataServer_dump.exe sub_140061630. Local pre-payment correction:
// match one outstanding ID, seller connection and exact Buy bytes, consume once,
// then retain its original buyer backend before reserve/send. Old/duplicate replies
// cannot select a recycled backend. This is not durable settlement or crash recovery.
void CPersonalStoreDS::GDAnsCoinCheck(int iSellerServerIndex, SDHP_PSTORE_COIN_CHECK_RESULT * lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(SDHP_PSTORE_COIN_CHECK_RESULT) || lpMsg->h.c != 0xC2 || lpMsg->h.headcode != 0x7C || lpMsg->h.subcode != 0x16 || ((lpMsg->h.sizeH << 8) | lpMsg->h.sizeL) != iSize)
	{
		return;
	}

	EnterCriticalSection(&this->m_cs);
	std::map<int, PSTORE_PENDING_COIN_CHECK>::iterator it = this->m_PendingCoinChecks.find(lpMsg->iServerIndex);

	if (it == this->m_PendingCoinChecks.end() || it->second.iSellerServerIndex != iSellerServerIndex || memcmp(&it->second.Buy, &lpMsg->Buy, sizeof(lpMsg->Buy)) != 0)
	{
		LeaveCriticalSection(&this->m_cs);
		return;
	}

	int iBuyerServerIndex = it->second.iBuyerServerIndex;
	this->m_PendingCoinChecks.erase(it);
	CServerConnection* lpBuyerConnection = g_ServerMng.GetConnection(iBuyerServerIndex);

	if (lpBuyerConnection == NULL)
	{
		LeaveCriticalSection(&this->m_cs);
		return;
	}

	bool bBuyerRetained = false;
	EnterCriticalSection(&scriti);
	tagSERVER_ENGINE* lpBuyerServer = g_ServerMng.GetServer(iBuyerServerIndex);

	if (lpBuyerConnection->m_bOccupied == true && lpBuyerConnection->m_bClosing == false && lpBuyerServer->m_Index == iBuyerServerIndex &&
		lpBuyerServer->m_Type == ST_EXDATASERVER && lpBuyerServer->m_State == SS_GUILD && g_ServerMng.RetainWork(iBuyerServerIndex) == true)
	{
		bBuyerRetained = true;
	}

	LeaveCriticalSection(&scriti);

	if (bBuyerRetained == false)
	{
		LeaveCriticalSection(&this->m_cs);
		return;
	}

	CServerWorkGuard BuyerWork(iBuyerServerIndex);

	SDHP_REQ_PSTORE_BUY * lpBuy = &lpMsg->Buy;
	char szName[MAX_ACCOUNT_LEN+1];
	char szSellerName[MAX_ACCOUNT_LEN+1];

	PStoreCopyName(szName, lpBuy->szName);
	PStoreCopyName(szSellerName, lpBuy->szSellerName);

	if ( lpMsg->btResult == 1 )
	{
		this->GDReqBuy(iBuyerServerIndex, szName, lpBuy->iUserIndex, szSellerName, lpBuy->btOfferIndex, lpBuy->btData28, lpBuy->iCoinType,
			lpBuy->iItemCount, lpBuy->iPriceMoney, lpBuy->iPriceBless, lpBuy->iPriceSoul, lpBuy->iGremorySpace, lpBuy->iCoinAmount, lpBuy, 1);
		LeaveCriticalSection(&this->m_cs);
		return;
	}

	PSTORE_ANS_BUY pMsg{};
	PHeadSubSetW((LPBYTE)&pMsg, 0x7C, 0x0C, sizeof(pMsg));
	pMsg.iUserIndex = lpBuy->iUserIndex;
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szSellerName, szSellerName, MAX_ACCOUNT_LEN+1);
	pMsg.btOfferIndex = lpBuy->btOfferIndex;
	memcpy(pMsg.btItemInfo, lpBuy->btData28, sizeof(pMsg.btItemInfo));
	pMsg.btResult = 101;

	PSTORE_INFO * lpStore = this->GetStore(szSellerName);

	pMsg.iCoinType = (lpStore != NULL) ? lpStore->iCoinType : lpBuy->iCoinType;

	DataSend(iBuyerServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	g_Log.Add(LOG_MAIN, "[PShop][%s] Sale blocked, seller [%s] would exceed the currency limit [Currency:%d][Amount:%u]",
		szName, szSellerName, pMsg.iCoinType, lpBuy->iCoinAmount);

	LeaveCriticalSection(&this->m_cs);
}

// Local SDK split of S22 IGC.DataServer_dump.exe sub_14002F950. Preserve
//72 physical Buy/check guards and bind44-byte0D to its source backend.
bool GDPersonalStoreProtocol(int aIndex, LPBYTE aRecv, int iSize)
{
	if (aRecv == NULL || iSize < sizeof(PWMSG_HEAD2))
	{
		return false;
	}

	PWMSG_HEAD2* lpHeader = (PWMSG_HEAD2*)aRecv;

	if (lpHeader->c != 0xC2 || lpHeader->headcode != 0x7C || ((lpHeader->sizeH << 8) | lpHeader->sizeL) != iSize)
	{
		return false;
	}

	SDHP_REQ_PSTORE_HEAD * lpHead = (SDHP_REQ_PSTORE_HEAD *)aRecv;
	char szName[MAX_ACCOUNT_LEN+1];
	char szSellerName[MAX_ACCOUNT_LEN+1];

	switch ( aRecv[4] )
	{
		case 0x00:	// 14003B340
			{
				SDHP_REQ_PSTORE_INFO * lpMsg = (SDHP_REQ_PSTORE_INFO *)aRecv;
				char szAccountID[MAX_ACCOUNT_LEN+1];

				PStoreCopyName(szAccountID, lpMsg->szAccountID);
				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.GDReqStoreInfo(aIndex, szAccountID, szName, lpMsg->iUserIndex, lpMsg->iCharacterID);
			}
			break;
		case 0x01:	// 14003B0C0
			PStoreCopyName(szName, lpHead->szName);
			g_PersonalStoreDS.GDReqStoreOffers(aIndex, szName, lpHead->iUserIndex);
			break;
		case 0x02:	// 14003B170
			{
				SDHP_REQ_PSTORE_ADD_OFFER * lpMsg = (SDHP_REQ_PSTORE_ADD_OFFER *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.GDReqAddOffer(aIndex, szName, lpMsg->iUserIndex, lpMsg->btOfferIndex, lpMsg->btOfferType, lpMsg->btMode, lpMsg->btData1C,
					lpMsg->iPriceMoney, lpMsg->iPriceBless, lpMsg->iPriceSoul, lpMsg->btItemCount, lpMsg->m_Item);
			}
			break;
		case 0x03:	// 14003B2E0
			{
				SDHP_REQ_PSTORE_STATE * lpMsg = (SDHP_REQ_PSTORE_STATE *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.GDReqStoreState(aIndex, szName, lpMsg->iUserIndex, lpMsg->btType, lpMsg->btOpenParam, lpMsg->iCoinType, lpMsg->szTitle);
			}
			break;
		case 0x04:	// 14003AD70
			PStoreCopyName(szName, lpHead->szName);
			g_PersonalStoreDS.GDReqStoreList(aIndex, szName, lpHead->iUserIndex);
			break;
		case 0x05:	// 14003ADD0
			PStoreCopyName(szName, lpHead->szName);
			g_PersonalStoreDS.GDReqOfferList(aIndex, szName, lpHead->iUserIndex);
			break;
		case 0x06:	// 14003AE30
			{
				SDHP_REQ_PSTORE_SEARCH * lpMsg = (SDHP_REQ_PSTORE_SEARCH *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.GDReqOfferSearch(aIndex, szName, lpMsg->iUserIndex, lpMsg->iCount, lpMsg->wItemCode);
			}
			break;
		case 0x07:	// 14003AEA0
		case 0x08:	// 14003AF00
		case 0x09:	// 14003B100
			{
				SDHP_REQ_PSTORE_SELLER * lpMsg = (SDHP_REQ_PSTORE_SELLER *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				PStoreCopyName(szSellerName, lpMsg->szSellerName);

				if ( aRecv[4] == 0x07 )
				{
					g_PersonalStoreDS.GDReqSellerOffers(aIndex, szName, lpMsg->iUserIndex, szSellerName);
				}
				else if ( aRecv[4] == 0x08 )
				{
					g_PersonalStoreDS.GDReqOfferDetail(aIndex, szName, lpMsg->iUserIndex, szSellerName, lpMsg->btOfferIndex);
				}
				else
				{
					g_PersonalStoreDS.GDReqMyOfferDetail(aIndex, szName, lpMsg->iUserIndex, szSellerName, lpMsg->btOfferIndex);
				}
			}
			break;
		case 0x0A:	// 14003B220
			{
				SDHP_REQ_PSTORE_WITHDRAW * lpMsg = (SDHP_REQ_PSTORE_WITHDRAW *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.GDReqWithdraw(aIndex, szName, lpMsg->iUserIndex, lpMsg->btOfferIndex, lpMsg->btData1C, lpMsg->iItemCount,
					lpMsg->iPriceMoney, lpMsg->iPriceBless, lpMsg->iPriceSoul);
			}
			break;
		case 0x0B:	// 14003B290
			{
				SDHP_REQ_PSTORE_WITHDRAW_RESULT * lpMsg = (SDHP_REQ_PSTORE_WITHDRAW_RESULT *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.GDReqWithdrawResult(szName, lpMsg->btOfferIndex, lpMsg->btRestore);
			}
			break;
		case 0x0C:	// 14003AF70
			{
				if (iSize != sizeof(SDHP_REQ_PSTORE_BUY))
				{
					return false;
				}

				SDHP_REQ_PSTORE_BUY * lpMsg = (SDHP_REQ_PSTORE_BUY *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				PStoreCopyName(szSellerName, lpMsg->szSellerName);
				g_PersonalStoreDS.GDReqBuy(aIndex, szName, lpMsg->iUserIndex, szSellerName, lpMsg->btOfferIndex, lpMsg->btData28, lpMsg->iCoinType,
					lpMsg->iItemCount, lpMsg->iPriceMoney, lpMsg->iPriceBless, lpMsg->iPriceSoul, lpMsg->iGremorySpace, lpMsg->iCoinAmount, lpMsg, 0);
			}
			break;
		case 0x0D:	// 14003B040
			{
				if (iSize != sizeof(SDHP_REQ_PSTORE_BUY_RESULT))
				{
					return false;
				}

				SDHP_REQ_PSTORE_BUY_RESULT * lpMsg = (SDHP_REQ_PSTORE_BUY_RESULT *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				PStoreCopyName(szSellerName, lpMsg->szSellerName);
				g_PersonalStoreDS.GDReqBuyResult(aIndex, szName, szSellerName, lpMsg->btOfferIndex, lpMsg->iPriceMoney, lpMsg->iPriceBless, lpMsg->iPriceSoul, lpMsg->btCancel);
			}
			break;
		case 0x0F:	// 14003B3D0
			{
				SDHP_REQ_PSTORE_PET_INFO * lpMsg = (SDHP_REQ_PSTORE_PET_INFO *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.GDReqPetInfo(aIndex, lpMsg->iUserIndex, szName, lpMsg->iParam, lpMsg->btOfferIndex);
			}
			break;
		case 0x10:	// 14003B420
			{
				SDHP_REQ_PSTORE_HARMONY_INFO * lpMsg = (SDHP_REQ_PSTORE_HARMONY_INFO *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.GDReqHarmonyInfo(aIndex, lpMsg->iUserIndex, szName, lpMsg->btType, lpMsg->btOfferIndex);
			}
			break;
		case 0x11:	// 14003B490
		case 0x13:	// 14003B570
			{
				SDHP_REQ_PSTORE_SOCKET_INFO * lpMsg = (SDHP_REQ_PSTORE_SOCKET_INFO *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);

				if ( aRecv[4] == 0x11 )
				{
					g_PersonalStoreDS.GDReqPentagramInfo(aIndex, lpMsg->iUserIndex, szName, lpMsg->iCount, lpMsg->btIndex);
				}
				else
				{
					g_PersonalStoreDS.GDReqWingCoreInfo(aIndex, lpMsg->iUserIndex, szName, lpMsg->iCount, lpMsg->btIndex);
				}
			}
			break;
		case 0x12:	// 14003B4E0
		case 0x14:	// 14003B5C0
			{
				SDHP_REQ_PSTORE_SOCKET_MOVE * lpMsg = (SDHP_REQ_PSTORE_SOCKET_MOVE *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				PStoreCopyName(szSellerName, lpMsg->szSellerName);

				if ( aRecv[4] == 0x12 )
				{
					g_PersonalStoreDS.GDReqPentagramMove(aIndex, szName, szSellerName, lpMsg->btOldIndex, lpMsg->btNewIndex);
				}
				else
				{
					g_PersonalStoreDS.GDReqWingCoreMove(aIndex, szName, szSellerName, lpMsg->btOldIndex, lpMsg->btNewIndex);
				}
			}
			break;
		case 0x15:	// 14003B650
			{
				SDHP_REQ_PSTORE_DELETE * lpMsg = (SDHP_REQ_PSTORE_DELETE *)aRecv;

				PStoreCopyName(szName, lpMsg->szName);
				g_PersonalStoreDS.DeleteStore(szName);
			}
			break;
		case 0x16:	// 140061630
			g_PersonalStoreDS.GDAnsCoinCheck(aIndex, (SDHP_PSTORE_COIN_CHECK_RESULT *)aRecv, iSize);
			break;
		default:
			return false;
	}

	return true;
}
