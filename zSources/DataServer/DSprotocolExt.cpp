//////////////////////////////////////////////////////////////////////
// DSprotocolExt.cpp
// S22: DataServer heads that are new in S22 (module DSprotocolExt): init, dispatcher (part of the dump
// dispatcher 1400118E0) and the heads 13 14 16 3E 4D 6D 6E C1 C4 DD.
// Heads 78 7D 7F C0 C5..C8: DSprotocolExt_Item.cpp; heads 79 7A 7B BC EE F0 FF: DSprotocolExt_Event.cpp.
#include "stdafx.h"
#include "DSprotocolExt.h"
#include "DSprotocolExt_Internal.h"
#include "giocp.h"
#include "TLog.h"
#include "winutil.h"
#include "ItemSerial.h"

CDSProtocolExtDB g_DSProtocolExtDB;

CDSProtocolExtDB::CDSProtocolExtDB()
{
	// 14000F7C0: InitializeCriticalSection(m_DSProtocol +0x1A4830)
	InitializeCriticalSection(&this->m_EGQuestCriti);
	this->m_iConnectionCount = 0;
}

CDSProtocolExtDB::~CDSProtocolExtDB()
{
	DeleteCriticalSection(&this->m_EGQuestCriti);
}

// 14000FE49.. (CDataServerProtocol::Init): the CQuery members used by the module, connected to CharacterDB
// with the same error log as the dump.
void DSProtocolExtInit()
{
	CQuery * lpQuery[] =
	{
		&g_DSProtocolExtDB.m_ClassQuestDB,
		&g_DSProtocolExtDB.m_ItemBankDB,
		&g_DSProtocolExtDB.m_WarpChatDB,
		&g_DSProtocolExtDB.m_ITLDB,
		&g_DSProtocolExtDB.m_EvoMonDB,
		&g_DSProtocolExtDB.m_HuntingDB,
		&g_DSProtocolExtDB.m_MuItemsDB,
		&g_DSProtocolExtDB.m_MixLostDB,
		&g_DSProtocolExtDB.m_MonsterSoulDB,
		&g_DSProtocolExtDB.m_EGQuestDB,
		&g_DSProtocolExtDB.m_HarmonyDB,
		&g_DSProtocolExtDB.m_PlayTimeDB,
		&g_DSProtocolExtDB.m_AnniversaryDB,
		&g_DSProtocolExtDB.m_ArtifactDB,
		&g_DSProtocolExtDB.m_BlessingBoxDB,
		&g_DSProtocolExtDB.m_WingVoucherDB,
		&g_DSProtocolExtDB.m_SeasonPassDB,
		&g_DSProtocolExtDB.m_WingCoreDB,
		&g_DSProtocolExtDB.m_ExpRecoveryDB,
		&g_DSProtocolExtDB.m_ManualPlayDB,
	};

	g_DSProtocolExtDB.m_iConnectionCount = 0;

	for ( int i = 0; i < sizeof(lpQuery) / sizeof(lpQuery[0]); i++ )
	{
		if ( lpQuery[i]->Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str()) == FALSE )
		{
			g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - DATA SERVER CANNOT CONNECT TO MSSQL");
			return;
		}

		g_DSProtocolExtDB.m_iConnectionCount++;
	}
}

int DSProtocolExtGetConnectionCount()
{
	return g_DSProtocolExtDB.m_iConnectionCount;
}

// Not in the dump (head 13 socketopt, see DSExt_MuItemsSave): TRUE for a decimal number (optional -) or a
// 0x / 0X literal with at least one hexadecimal digit, the only unquoted values a VARBINARY / int column takes.
static BOOL DSExtSQLLiteralCheck(const char * szText)
{
	size_t iLen = strlen(szText);
	size_t i = 0;

	if ( iLen > 2 && szText[0] == '0' && (szText[1] == 'x' || szText[1] == 'X') )
	{
		for ( i = 2; i < iLen; i++ )
		{
			if ( isxdigit((unsigned char)szText[i]) == 0 )
			{
				return FALSE;
			}
		}

		return TRUE;
	}

	if ( szText[0] == '-' )
	{
		i = 1;
	}

	if ( i >= iLen )
	{
		return FALSE;
	}

	for ( ; i < iLen; i++ )
	{
		if ( isdigit((unsigned char)szText[i]) == 0 )
		{
			return FALSE;
		}
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_1400118E0 extension dispatcher.
// SDK physical F0 boundaries match paired GS producers24/48/5/4/6/15/24/20/8;
// existing78 framing and unrelated heads retain their contracts.
bool DSProtocolCoreExt(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	switch ( HeadCode )
	{
		case 0x13:	// 140011A31
			DSExt_MuItemsSave(aIndex, (SDHP_REQ_MUITEMS_SAVE *)aRecv);
			break;

		case 0x14:	// 140011A43
			switch ( aRecv[3] )
			{
				case 0x00:
					DSExt_ClassQuestMonsterKillLoad(aIndex, (SDHP_REQ_CLASSQUEST_MONSTERKILL_LOAD *)aRecv);
					break;
				case 0x01:
					DSExt_ClassQuestMonsterKillSave((SDHP_REQ_CLASSQUEST_MONSTERKILL_SAVE *)aRecv);
					break;
			}
			break;

		case 0x16:	// 140011A7B
			DSExt_ChangeCharacterName(aIndex, (SDHP_REQ_CHARACTER_NAME_CHANGE *)aRecv);
			break;

		case 0x3E:	// 140011A8F
			switch ( aRecv[3] )
			{
				case 0x01:
					DSExt_EvoMonInfoLoad(aIndex, (SDHP_REQ_EVOMON_INFO_LOAD *)aRecv);
					break;
				case 0x02:
					DSExt_EvoMonInfoSave((SDHP_REQ_EVOMON_INFO_SAVE *)aRecv);
					break;
			}
			break;

		case 0x4D:	// 140011B01
			switch ( aRecv[3] )
			{
				case 0x02:
					DSExt_MonsterSoulConverterInsert((SDHP_REQ_MONSTERSOUL_CONVERTER_INSERT *)aRecv);
					break;
				case 0x03:
					DSExt_MonsterSoulConverterUpdate((SDHP_REQ_MONSTERSOUL_CONVERTER_UPDATE *)aRecv);
					break;
				case 0x04:
					DSExt_MonsterSoulConverterGainInfoSet((SDHP_REQ_MONSTERSOUL_CONVERTER_GAININFO *)aRecv);
					break;
				case 0x05:
					DSExt_MonsterSoulConverterSelect(aIndex, (SDHP_REQ_MONSTERSOUL_SELECT *)aRecv);
					break;
				case 0x06:
					DSExt_MonsterSoulPurchasesSelect(aIndex, (SDHP_REQ_MONSTERSOUL_SELECT *)aRecv);
					break;
				case 0x07:
					DSExt_MonsterSoulPurchasesUpdate((SDHP_REQ_MONSTERSOUL_PURCHASES_UPDATE *)aRecv);
					break;
			}
			break;

		case 0x6D:	// 140011BDC
			switch ( aRecv[3] )
			{
				case 0x00:
					DSExt_FavoriteWarpLoad(aIndex, (SDHP_REQ_FAVORITE_WARP_LOAD *)aRecv);
					break;
				case 0x01:
					DSExt_FavoriteWarpSave((SDHP_REQ_FAVORITE_WARP_SAVE *)aRecv);
					break;
			}
			break;

		case 0x6E:	// 140011C13
			if ( aRecv[0] == 0xC1 )
			{
				if ( aRecv[3] == 0x00 )
				{
					DSExt_BlockChatLoad(aIndex, (SDHP_REQ_BLOCKCHAT_LOAD *)aRecv);
				}
			}
			else if ( aRecv[0] == 0xC2 )
			{
				if ( aRecv[4] == 0x01 )
				{
					DSExt_BlockChatSave((SDHP_REQ_BLOCKCHAT_SAVE *)aRecv);
				}
			}
			break;

		case 0x78:	// 140011C96
			if (aRecv == NULL || iSize < sizeof(PBMSG_HEAD2) || (aRecv[0] == 0xC2 && iSize < sizeof(PWMSG_HEAD2)))
			{
				return true;
			}

			if ( aRecv[0] == 0xC1 )
			{
				switch ( aRecv[3] )
				{
					case 0x00:
						DSExt_SeasonPassLoad(aIndex, (SDHP_REQ_SEASONPASS_LOAD *)aRecv);
						break;
					case 0x01:
						DSExt_SeasonPassSave((SDHP_REQ_SEASONPASS_SAVE *)aRecv);
						break;
					case 0x02:
						DSExt_SeasonPassDelete((SDHP_REQ_SEASONPASS_CHARACTER *)aRecv);
						break;
					case 0x03:
						DSExt_SeasonPassMissionLoad(aIndex, (SDHP_REQ_SEASONPASS_LOAD *)aRecv);
						break;
					case 0x05:
						DSExt_SeasonPassMissionReset((SDHP_REQ_SEASONPASS_CHARACTER *)aRecv);
						break;
					case 0x20:
						if (iSize == sizeof(SDHP_REQ_EXP_RECOVERY_POTION_LOAD) && aRecv[1] == iSize)
						{
							DSExt_ExpRecoveryPotionLoad(aIndex, (SDHP_REQ_EXP_RECOVERY_POTION_LOAD*)aRecv);
						}
						break;
				}
			}

			if ( aRecv[0] == 0xC2 )
			{
				switch ( aRecv[4] )
				{
					case 0x04:
						DSExt_SeasonPassMissionSave((SDHP_REQ_SEASONPASS_MISSION_SAVE *)aRecv);
						break;
					case 0x21:
						{
							int iPrefixSize = sizeof(SDHP_REQ_EXP_RECOVERY_POTION_SAVE) - sizeof(EXP_RECOVERY_POTION_DATA);

							if (iSize < iPrefixSize || MAKE_NUMBERW(aRecv[1], aRecv[2]) != iSize)
							{
								break;
							}

							SDHP_REQ_EXP_RECOVERY_POTION_SAVE* lpMsg = (SDHP_REQ_EXP_RECOVERY_POTION_SAVE*)aRecv;

							if (lpMsg->btCount <= 10 && iSize == iPrefixSize + lpMsg->btCount * sizeof(EXP_RECOVERY_POTION_DATA))
							{
								DSExt_ExpRecoveryPotionSave(lpMsg);
							}
						}
						break;
				}
			}
			break;

		case 0x79:	// 140011D37
			switch ( aRecv[3] )
			{
				case 0x01:
					DSExt_PlayTimeEventLoad(aIndex, (SDHP_PLAYTIME_EVENT_INFO *)aRecv);
					break;
				case 0x02:
					DSExt_PlayTimeEventSave((SDHP_PLAYTIME_EVENT_INFO *)aRecv);
					break;
			}
			break;

		case 0x7A:	// 140011D70
			if ( aRecv[0] == 0xC1 )
			{
				switch ( aRecv[3] )
				{
					case 0x00:
						DSExt_AnniversaryQuestLoad(aIndex, (SDHP_REQ_ANNIVERSARY_INFO_LOAD *)aRecv);
						break;
					case 0x02:
						DSExt_AnniversaryRewardLoad(aIndex, (SDHP_REQ_ANNIVERSARY_INFO_LOAD *)aRecv);
						break;
				}
			}
			else if ( aRecv[0] == 0xC2 )
			{
				switch ( aRecv[4] )
				{
					case 0x01:
						DSExt_AnniversaryQuestSave((SDHP_REQ_ANNIVERSARY_INFO_SAVE *)aRecv);
						break;
					case 0x03:
						DSExt_AnniversaryRewardSave((SDHP_REQ_ANNIVERSARY_INFO_SAVE *)aRecv);
						break;
				}
			}
			break;

		case 0x7B:	// 140011DF0
			switch ( aRecv[3] )
			{
				case 0x00:
					DSExt_BlessingBoxLoadRegen(aIndex, (SDHP_BLESSINGBOX_REGEN *)aRecv);
					break;
				case 0x01:
					DSExt_BlessingBoxSaveRegen((SDHP_BLESSINGBOX_REGEN *)aRecv);
					break;
				case 0x02:
					DSExt_BlessingBoxGetUser(aIndex, (SDHP_BLESSINGBOX_USER *)aRecv);
					break;
				case 0x03:
					DSExt_BlessingBoxAddUser((SDHP_REQ_BLESSINGBOX_ADD_USER *)aRecv);
					break;
				case 0x04:
					DSExt_BlessingBoxIncSpread((SDHP_REQ_BLESSINGBOX_ADD_USER *)aRecv);
					break;
				case 0x05:
					DSExt_BlessingBoxRanking(aIndex, (SDHP_REQ_BLESSINGBOX_RANKING *)aRecv);
					break;
			}
			break;

		case 0x7D:	// 1400132EC
			switch ( (aRecv[0] == 0xC1) ? aRecv[3] : aRecv[4] )
			{
				case 0x00:
					DSExt_HarmonyItemLoad(aIndex, (SDHP_REQ_HARMONY_ITEM_LOAD *)aRecv);
					break;
				case 0x01:
					DSExt_HarmonyItemSave((SDHP_REQ_HARMONY_ITEM_SAVE *)aRecv);
					break;
				case 0x02:
					DSExt_HarmonyItemDelete((SDHP_REQ_HARMONY_ITEM_DELETE *)aRecv);
					break;
				case 0x11:
					DSExt_GremoryCaseHarmonyLoad(aIndex, (SDHP_REQ_GREMORYCASE_HARMONY_LOAD *)aRecv);
					break;
			}
			break;

		case 0x7F:	// 14001335E
			switch ( (aRecv[0] == 0xC1) ? aRecv[3] : aRecv[4] )
			{
				case 0x00:
					DSExt_WingVoucherLoad(aIndex, (SDHP_REQ_WING_VOUCHER_LOAD *)aRecv);
					break;
				case 0x01:
					DSExt_WingVoucherSave((SDHP_REQ_WING_VOUCHER_SAVE *)aRecv);
					break;
				case 0x02:
					DSExt_WingVoucherDelete((SDHP_REQ_WING_VOUCHER_DELETE *)aRecv);
					break;
			}
			break;

		case 0xBC:	// 14001220D
			switch ( aRecv[3] )
			{
				case 0x10:
					DSExt_HuntingRecordLoad(aIndex, (SDHP_REQ_HUNTING_RECORD *)aRecv);
					break;
				case 0x12:
					DSExt_HuntingRecordUserOpenLoad(aIndex, (SDHP_REQ_HUNTING_RECORD *)aRecv);
					break;
				case 0x13:
					DSExt_HuntingRecordUserOpenSave((SDHP_REQ_HUNTING_RECORD *)aRecv);
					break;
				case 0x14:
					DSExt_HuntingRecordLoadCurrent(aIndex, (SDHP_REQ_HUNTING_RECORD *)aRecv);
					break;
				case 0x15:
					DSExt_HuntingRecordDelete((SDHP_REQ_HUNTING_RECORD *)aRecv);
					break;
				default:
					if ( aRecv[4] == 0x11 )	// C2:BC:11 (checked after the C1 subcodes, as the dump does)
					{
						DSExt_HuntingRecordSave((SDHP_REQ_HUNTING_RECORD_SAVE *)aRecv);
					}
					break;
			}
			break;

		case 0xC0:	// 140012FB6
			if ( aRecv[0] == 0xC1 )
			{
				switch ( aRecv[3] )
				{
					case 0x00:
						DSExt_ArtifactLoad(aIndex, (SDHP_REQ_ARTIFACT_LOAD *)aRecv);
						break;
					case 0x02:
						DSExt_ArtifactUpdate((SDHP_REQ_ARTIFACT_UPDATE *)aRecv);
						break;
				}
			}
			else if ( aRecv[0] == 0xC2 )
			{
				if ( aRecv[4] == 0x01 )
				{
					DSExt_ArtifactSave((SDHP_ARTIFACT_INFO_LIST *)aRecv);
				}
			}
			break;

		case 0xC1:	// 1400132C8
			DSExt_MossLotteryLog((SDHP_REQ_MOSS_LOTTERY_LOG *)aRecv);
			break;

		case 0xC4:	// 1400132DA
			DSExt_MixLostItemInfo((SDHP_REQ_MIX_LOST_ITEM_INFO *)aRecv);
			break;

		case 0xC5:	// 14001243E
			DSExt_WingCoreLoad(aIndex, (SDHP_REQ_WING_CORE_LOAD *)aRecv);
			break;

		case 0xC6:	// 140012452
			DSExt_WingCoreSaveAll((SDHP_REQ_WING_CORE_SAVE_ALL *)aRecv);
			break;

		case 0xC7:	// 140012464
			DSExt_WingCoreDelete((SDHP_REQ_WING_CORE_DELETE *)aRecv);
			break;

		case 0xC8:	// 140012476
			DSExt_WingCoreSave((SDHP_REQ_WING_CORE_SAVE *)aRecv);
			break;

		case 0xDD:	// 1400125B4
			DSExt_IBSItemListSearch(aIndex, (SDHP_REQ_IBS_ITEMLIST_SEARCH *)aRecv);
			break;

		case 0xEE:	// 140012839
			switch ( aRecv[3] )
			{
				case 0x00:
					DSExt_ManualPlayTimeLoad(aIndex, (SDHP_REQ_MANUAL_PLAY_TIME_LOAD *)aRecv);
					break;
				case 0x01:
					DSExt_ManualPlayTimeSave((SDHP_REQ_MANUAL_PLAY_TIME_SAVE *)aRecv);
					break;
			}
			break;

	case 0xF0: // 140012872
	{
		if(aRecv == NULL || iSize < sizeof(PBMSG_HEAD2) || aRecv[0] != 0xC1 || aRecv[2] != 0xF0 || aRecv[1] < sizeof(PBMSG_HEAD2) || aRecv[1] > iSize)
		{
			return true;
		}
		int iRequired = 0;
		switch(aRecv[3])
		{
		case 0xA1:
			iRequired = sizeof(SDHP_REQ_ITL_SAVE_GUILD_POINT);
			break;
		case 0xA2:
			iRequired = sizeof(SDHP_REQ_ITL_SAVE_USER_POINT);
			break;
		case 0xA5:
		case 0xA7:
			iRequired = sizeof(SDHP_REQ_ITL_BYTE);
			break;
		case 0xA6:
			iRequired = sizeof(PBMSG_HEAD2);
			break;
		case 0xA8:
		case 0xA9:
			iRequired = sizeof(PBMSG_HEAD2) + sizeof(WORD);
			break;
		case 0xAA:
			iRequired = sizeof(SDHP_REQ_ITL_REWARD);
			break;
		case 0xAB:
			iRequired = sizeof(SDHP_REQ_ITL_GUILD_COUNT);
			break;
		case 0xAC:
			iRequired = sizeof(SDHP_REQ_ITL_NAME);
			break;
		case 0xFD:
			iRequired = 8;
			break;
		}
		if(iRequired == 0 || aRecv[1] < iRequired)
		{
			return true;
		}

		switch(aRecv[3])
		{
		case 0xA1:
			DSExt_ITLSaveGuildPoint((SDHP_REQ_ITL_SAVE_GUILD_POINT*)aRecv);
			break;
		case 0xA2:
			DSExt_ITLSaveUserPoint((SDHP_REQ_ITL_SAVE_USER_POINT*)aRecv);
			break;
		case 0xA5:
			DSExt_ITLRenewGuildRank((SDHP_REQ_ITL_BYTE*)aRecv);
			break;
		case 0xA6:
			DSExt_ITLGetGuildRank(aIndex);
			break;
		case 0xA7:
			DSExt_ITLGetTournament(aIndex, (SDHP_REQ_ITL_BYTE*)aRecv);
			break;
		case 0xA8:
			DSExt_ITLUserRewardRenew();
			break;
		case 0xA9:
			DSExt_ITLGetUserRewardList(aIndex);
			break;
		case 0xAA:
			DSExt_ITLGiveReward((SDHP_REQ_ITL_REWARD*)aRecv);
			break;
		case 0xAB:
			DSExt_ITLGetGuildCount(aIndex, (SDHP_REQ_ITL_GUILD_COUNT*)aRecv);
			break;
		case 0xAC:
			DSExt_ITLGetUserEnterCount(aIndex, (SDHP_REQ_ITL_NAME*)aRecv);
			break;
		case 0xFD:
			DSExt_ITLRelay(aIndex, aRecv);
			break;
		}
	}
	break;

		case 0xFF:	// 1400133B3
			switch ( aRecv[3] )
			{
				case 0x1A:
					DSExt_EGQuestSave((SDHP_REQ_EGQUEST_SAVE *)aRecv);
					break;
				case 0x1B:
					DSExt_EGQuestIndexInfo((SDHP_REQ_EGQUEST_INDEX_INFO *)aRecv, aIndex);
					break;
				case 0x1C:
					DSExt_EGQuestAddStat((SDHP_REQ_EGQUEST_ADD_STAT *)aRecv);
					break;
			}
			break;

		default:
			return false;
	}

	return true;
}

// ---------------------------------------------------------------------------------------------
// 0x13

// 140025830
void DSExt_MuItemsSave(int aIndex, SDHP_REQ_MUITEMS_SAVE * aRecv)
{
	char szQuery[DSEXT_QUERY_LEN];
	INT64 i64Serial;

	szQuery[0] = 0;	// the dump leaves the buffer uninitialized for an unknown btType

	// socketopt goes into the statement without quotes, so it is a SQL literal (format not visible: the GS does not
	// send head 13). The dump formats the 20 bytes as they come: any text ran as SQL and a field without terminator
	// ran into btHarmonyOpt. Here it is read up to its 20 bytes and only a number or a 0x... literal is accepted;
	// anything else fails the save, as the invalid statement did in the dump.
	char szSocketOpt[sizeof(aRecv->szSocketOpt) + 1];

	memcpy(szSocketOpt, aRecv->szSocketOpt, sizeof(aRecv->szSocketOpt));
	szSocketOpt[sizeof(aRecv->szSocketOpt)] = 0;

	if ( (aRecv->btType == 0 || aRecv->btType == 1) && DSExtSQLLiteralCheck(szSocketOpt) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "Item save fail %d", aRecv->iCharacterID);
		return;
	}

	switch ( aRecv->btType )
	{
		case 0:
			i64Serial = aRecv->i64Serial;

			if ( i64Serial <= 0 )
			{
				i64Serial = g_ItemSerial.GenerateSerial();
			}

			// the dump writes "I64%d" (typo of %I64d): the serial goes out as "I64<low dword>" and the INSERT always
			// fails (invalid column name); here %I64d, so the row is stored
			sprintf(szQuery, "INSERT INTO MuItems (serial, realm, storage, pos, character_id, account_id, itemcode, level, dur, skill, luck, lifeopt, setopt, excopt, socketbonus, socketopt, harmonyopt, opt380, periodopt, creationdate) VALUES (%I64d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %s, %d, %d, %d, GETDATE())",
				i64Serial, aRecv->btRealm, aRecv->btStorage, aRecv->wPos, aRecv->iCharacterID, aRecv->iAccountID, aRecv->wItemCode,
				aRecv->btLevel, aRecv->btDur, aRecv->btSkill, aRecv->btLuck, aRecv->btLifeOpt, aRecv->btSetOpt, aRecv->btExcOpt,
				aRecv->btSocketBonus, szSocketOpt, aRecv->btHarmonyOpt, aRecv->btOpt380, aRecv->btPeriodOpt);
			break;

		case 1:
			sprintf(szQuery, "UPDATE MuItems SET storage = %d, pos = %d, level = %d, dur=%d, skill=%d,luck=%d,lifeopt=%d, setopt=%d, excopt=%d, socketbonus=%d, socketopt=%s, harmonyopt=%d, opt380=%d,periodopt=%d WHERE serial = %I64d",
				aRecv->btStorage, aRecv->wPos, aRecv->btLevel, aRecv->btDur, aRecv->btSkill, aRecv->btLuck, aRecv->btLifeOpt,
				aRecv->btSetOpt, aRecv->btExcOpt, aRecv->btSocketBonus, szSocketOpt, aRecv->btHarmonyOpt, aRecv->btOpt380,
				aRecv->btPeriodOpt, aRecv->i64Serial);
			break;

		case 2:
			sprintf(szQuery, "DELETE FROM MuItems WHERE serial = %I64d", aRecv->i64Serial);
			break;
	}

	int iResult = g_DSProtocolExtDB.m_MuItemsDB.ExecQuery("%s", szQuery);

	g_Log.Add(LOG_MAIN, (iResult == TRUE) ? (char *)"Item saved %d" : (char *)"Item save fail %d", aRecv->iCharacterID);
}

// ---------------------------------------------------------------------------------------------
// 0x14 class quest monster kill

// 14001D700
void DSExt_ClassQuestMonsterKillLoad(int aIndex, SDHP_REQ_CLASSQUEST_MONSTERKILL_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_ClassQuestDB;
	SDHP_ANS_CLASSQUEST_MONSTERKILL_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x14, 0x00, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;
	memcpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN + 1);

	if ( Query.ExecQuery("EXEC IGC_ClassQuest_MonsterKillLoad '%s'", SQL_ESCAPE(aRecv->szName)) != TRUE )
	{
		return;
	}

	if ( Query.Fetch() == SQL_NO_DATA )
	{
		Query.Close();

		// No row yet: an empty counter. Without an answer the GameServer never sets bLoaded, never counts a kill and never saves the
		// first row, so nobody could finish a quest with monsters (3rd, 4th and 5th class)
		pMsg.wQuestIndex = (WORD)-1;

		for ( int i = 0; i < sizeof(pMsg.m_Data) / sizeof(pMsg.m_Data[0]); i++ )
		{
			pMsg.m_Data[i].wMonsterIndex = (WORD)-1;
			pMsg.m_Data[i].wKillCount = 0;
		}

		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	pMsg.wQuestIndex = Query.GetAsInteger("QuestIndex");
	pMsg.m_Data[0].wMonsterIndex = Query.GetAsInteger("MonsterIndex_1");
	pMsg.m_Data[0].wKillCount = Query.GetAsInteger("MonsterKillCount_1");
	pMsg.m_Data[1].wMonsterIndex = Query.GetAsInteger("MonsterIndex_2");
	pMsg.m_Data[1].wKillCount = Query.GetAsInteger("MonsterKillCount_2");
	pMsg.m_Data[2].wMonsterIndex = Query.GetAsInteger("MonsterIndex_3");
	pMsg.m_Data[2].wKillCount = Query.GetAsInteger("MonsterKillCount_3");
	pMsg.m_Data[3].wMonsterIndex = Query.GetAsInteger("MonsterIndex_4");
	pMsg.m_Data[3].wKillCount = Query.GetAsInteger("MonsterKillCount_4");
	pMsg.m_Data[4].wMonsterIndex = Query.GetAsInteger("MonsterIndex_5");
	pMsg.m_Data[4].wKillCount = Query.GetAsInteger("MonsterKillCount_5");

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001D8E0
void DSExt_ClassQuestMonsterKillSave(SDHP_REQ_CLASSQUEST_MONSTERKILL_SAVE * aRecv)
{
	g_DSProtocolExtDB.m_ClassQuestDB.ExecQuery("EXEC IGC_ClassQuest_MonsterKillSave '%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
		SQL_ESCAPE(aRecv->szName), aRecv->wQuestIndex,
		aRecv->m_Data[0].wMonsterIndex, aRecv->m_Data[0].wKillCount,
		aRecv->m_Data[1].wMonsterIndex, aRecv->m_Data[1].wKillCount,
		aRecv->m_Data[2].wMonsterIndex, aRecv->m_Data[2].wKillCount,
		aRecv->m_Data[3].wMonsterIndex, aRecv->m_Data[3].wKillCount,
		aRecv->m_Data[4].wMonsterIndex, aRecv->m_Data[4].wKillCount);
}

// ---------------------------------------------------------------------------------------------
// 0x16 change character name

// 140017850
void DSExt_ChangeCharacterName(int aIndex, SDHP_REQ_CHARACTER_NAME_CHANGE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_ClassQuestDB;
	SDHP_ANS_CHARACTER_NAME_CHANGE pResult;
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szOldName[MAX_ACCOUNT_LEN + 1];
	char szNewName[MAX_ACCOUNT_LEN + 1];

	memset(&pResult, 0, sizeof(pResult));

	memcpy(szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN);
	szAccountID[MAX_ACCOUNT_LEN] = 0;
	memcpy(szOldName, aRecv->szOldName, MAX_ACCOUNT_LEN);
	szOldName[MAX_ACCOUNT_LEN] = 0;
	memcpy(szNewName, aRecv->szNewName, MAX_ACCOUNT_LEN);
	szNewName[MAX_ACCOUNT_LEN] = 0;

	if ( SQLSyntexCheck(szNewName) == FALSE ||
		SpaceSyntexCheck(szNewName) == FALSE ||
		QuoteSpaceSyntexCheck(szNewName) == FALSE ||
		PercentSyntaxCheck(szNewName) == FALSE )
	{
		pResult.btResult = 1;
	}
	else if ( Query.ExecQuery("EXEC IGC_ChangeCharacterName '%s', '%s', '%s'", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szOldName), SQL_ESCAPE(szNewName)) == FALSE )
	{
		Query.Close();
		pResult.btResult = 5;
	}
	else if ( Query.Fetch() == SQL_NO_DATA )
	{
		Query.Close();
		pResult.btResult = 0;
	}
	else
	{
		pResult.btResult = Query.GetAsInteger(0);
		Query.Close();
	}

	PHeadSetB((LPBYTE)&pResult, 0x16, sizeof(pResult));

	pResult.iIndex = aRecv->iIndex;
	memcpy(pResult.szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN);
	memcpy(pResult.szOldName, aRecv->szOldName, MAX_ACCOUNT_LEN);
	memcpy(pResult.szNewName, aRecv->szNewName, MAX_ACCOUNT_LEN);

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// ---------------------------------------------------------------------------------------------
// 0x3E evolution monster

// 140022790
void DSExt_EvoMonInfoLoad(int aIndex, SDHP_REQ_EVOMON_INFO_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_EvoMonDB;
	SDHP_ANS_EVOMON_INFO_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x3E, 0x01, sizeof(pMsg));

	Query.ExecQuery("EXEC IGC_EvolutionMonsterInfoLoad '%s', '%s'", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName));
	SQLRETURN Result = Query.Fetch();

	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.btUnk38 = 0;

	if ( Result == SQL_NO_DATA )
	{
		for ( int i = 0; i < 5; i++ )
		{
			pMsg.m_Info[i].wMonsterIndex = 0xFFFF;
			pMsg.m_Info[i].wMonsterLevel = 0;
			pMsg.m_Info[i].iKillCount = 0;
		}

		pMsg.i64AccumDmg = 0;
	}
	else
	{
		pMsg.m_Info[0].wMonsterIndex = Query.GetAsInteger("MonsterIndex1");
		pMsg.m_Info[0].wMonsterLevel = Query.GetAsInteger("MonsterLevel1");
		pMsg.m_Info[0].iKillCount = Query.GetAsInteger("KillCount1");
		pMsg.m_Info[1].wMonsterIndex = Query.GetAsInteger("MonsterIndex2");
		pMsg.m_Info[1].wMonsterLevel = Query.GetAsInteger("MonsterLevel2");
		pMsg.m_Info[1].iKillCount = Query.GetAsInteger("KillCount2");
		pMsg.m_Info[2].wMonsterIndex = Query.GetAsInteger("MonsterIndex3");
		pMsg.m_Info[2].wMonsterLevel = Query.GetAsInteger("MonsterLevel3");
		pMsg.m_Info[2].iKillCount = Query.GetAsInteger("KillCount3");
		pMsg.m_Info[3].wMonsterIndex = Query.GetAsInteger("MonsterIndex4");
		pMsg.m_Info[3].wMonsterLevel = Query.GetAsInteger("MonsterLevel4");
		pMsg.m_Info[3].iKillCount = Query.GetAsInteger("KillCount4");
		pMsg.m_Info[4].wMonsterIndex = Query.GetAsInteger("MonsterIndex5");
		pMsg.m_Info[4].wMonsterLevel = Query.GetAsInteger("MonsterLevel5");
		pMsg.m_Info[4].iKillCount = Query.GetAsInteger("KillCount5");
		pMsg.i64AccumDmg = Query.GetAsInteger64("AccumDmg");
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 1400229E0
void DSExt_EvoMonInfoSave(SDHP_REQ_EVOMON_INFO_SAVE * aRecv)
{
	g_DSProtocolExtDB.m_EvoMonDB.ExecQuery("EXEC IGC_EvolutionMonsterInfoSave '%s', '%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %I64d",
		SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
		aRecv->wMonsterIndex1, aRecv->wMonsterLevel1, aRecv->iKillCount1,
		aRecv->m_Info[0].wMonsterIndex, aRecv->m_Info[0].wMonsterLevel, aRecv->m_Info[0].iKillCount,
		aRecv->m_Info[1].wMonsterIndex, aRecv->m_Info[1].wMonsterLevel, aRecv->m_Info[1].iKillCount,
		aRecv->m_Info[2].wMonsterIndex, aRecv->m_Info[2].wMonsterLevel, aRecv->m_Info[2].iKillCount,
		aRecv->m_Info[3].wMonsterIndex, aRecv->m_Info[3].wMonsterLevel, aRecv->m_Info[3].iKillCount,
		aRecv->i64AccumDmg);
}

// ---------------------------------------------------------------------------------------------
// 0x4D monster soul converter / purchases

// 140026100
void DSExt_MonsterSoulConverterInsert(SDHP_REQ_MONSTERSOUL_CONVERTER_INSERT * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_MonsterSoulDB;

	Query.ExecQuery("EXEC IGC_MonsterSoulConverterInsert '%s', %d, %d, %I64d, %d, %I64d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
		SQL_ESCAPE(aRecv->szName), aRecv->wItemCode, aRecv->btItemStatus, aRecv->i64Serial, aRecv->iConverterLevel, aRecv->i64ExpireDate,
		aRecv->iData[0], aRecv->iData[1], aRecv->iData[2], aRecv->iData[3], aRecv->iData[4],
		aRecv->iData[5], aRecv->iData[6], aRecv->iData[7], aRecv->iData[8]);
	Query.Close();
}

// 1400261B0
void DSExt_MonsterSoulConverterUpdate(SDHP_REQ_MONSTERSOUL_CONVERTER_UPDATE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_MonsterSoulDB;

	Query.ExecQuery("EXEC IGC_MonsterSoulConverterUpdate '%s', %d, %I64d, %d, %d",
		SQL_ESCAPE(aRecv->szName), aRecv->wItemCode, aRecv->i64Serial, aRecv->btItemStatus, aRecv->btValue);
	Query.Close();
}

// 140026200
void DSExt_MonsterSoulConverterGainInfoSet(SDHP_REQ_MONSTERSOUL_CONVERTER_GAININFO * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_MonsterSoulDB;

	Query.ExecQuery("EXEC IGC_MonsterSoulConverterGainInfoSet '%s', %d, %I64d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
		SQL_ESCAPE(aRecv->szName), aRecv->wItemCode, aRecv->i64Serial, aRecv->btItemStatus,
		aRecv->iGain[0], aRecv->iGain[1], aRecv->iGain[2], aRecv->iGain[3],
		aRecv->iGain[4], aRecv->iGain[5], aRecv->iGain[6], aRecv->iGain[7]);
	Query.Close();
}

// 140026290
void DSExt_MonsterSoulConverterSelect(int aIndex, SDHP_REQ_MONSTERSOUL_SELECT * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_MonsterSoulDB;
	BYTE btBuffer[0x2000];
	SDHP_ANS_MONSTERSOUL_CONVERTER_SELECT * lpMsg = (SDHP_ANS_MONSTERSOUL_CONVERTER_SELECT *)btBuffer;
	MONSTERSOUL_CONVERTER_DATA Info;
	WORD wUserIndex = aRecv->wUserIndex;
	int iSize = sizeof(SDHP_ANS_MONSTERSOUL_CONVERTER_SELECT);
	BYTE btCount = 0;
	BYTE btResult;
	SQLRETURN Result;

	memset(btBuffer, 0, sizeof(btBuffer));

	if ( Query.ExecQuery("EXEC IGC_MonsterSoulConverterSelect '%s'", SQL_ESCAPE(aRecv->szName)) == FALSE ||
		(Result = Query.Fetch()) == SQL_ERROR )
	{
		btResult = 0;
	}
	else
	{
		btResult = 1;

		while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
		{
			if ( iSize + sizeof(Info) > sizeof(btBuffer) )	// not in the dump (no bound check)
			{
				break;
			}

			memset(&Info, 0, sizeof(Info));

			Info.wItemCode = Query.GetAsInteger("ItemCode");
			Info.btItemStatus = Query.GetAsInteger("ItemStatus");
			Info.i64SerialCode = Query.GetAsInteger64("SerialCode");
			Info.iConverterLevel = Query.GetAsInteger("ConverterLevel");
			Info.u64ExpireDateConvert = (DWORD)Query.GetAsInteger("ExpireDateConvert");
			Info.iGainType1 = Query.GetAsInteger("GainType1");
			Info.iGainCount1 = Query.GetAsInteger("GainCount1");
			Info.iGainType2 = Query.GetAsInteger("GainType2");
			Info.iGainCount2 = Query.GetAsInteger("GainCount2");
			Info.iGainType3 = Query.GetAsInteger("GainType3");
			Info.iGainCount3 = Query.GetAsInteger("GainCount3");
			Info.iGainType4 = Query.GetAsInteger("GainType4");
			Info.iGainCount4 = Query.GetAsInteger("GainCount4");

			memcpy(&btBuffer[iSize], &Info, sizeof(Info));
			btCount++;
			iSize += sizeof(Info);

			Result = Query.Fetch();
		}
	}

	Query.Close();

	PHeadSubSetW((LPBYTE)lpMsg, 0x4D, 0x05, iSize);
	lpMsg->btResult = btResult;
	lpMsg->wUserIndex = wUserIndex;
	lpMsg->btCount = btCount;

	DataSend(aIndex, btBuffer, iSize);
}

// 140026510
void DSExt_MonsterSoulPurchasesSelect(int aIndex, SDHP_REQ_MONSTERSOUL_SELECT * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_MonsterSoulDB;
	SDHP_ANS_MONSTERSOUL_PURCHASES_SELECT pMsg;
	SQLRETURN Result;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x06, sizeof(pMsg));

	memcpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN + 1);
	pMsg.wUserIndex = aRecv->wUserIndex;
	pMsg.iAvailablePurchases = 0;

	if ( Query.ExecQuery("EXEC IGC_MonsterSoulPurchasesSelect '%s'", SQL_ESCAPE(aRecv->szName)) == FALSE ||
		(Result = Query.Fetch()) == SQL_ERROR ||
		Result == SQL_NO_DATA )
	{
		pMsg.btResult = 0;
	}
	else
	{
		pMsg.btResult = 1;
		pMsg.iAvailablePurchases = Query.GetAsInteger("AvailablePurchases");
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 1400265F0
void DSExt_MonsterSoulPurchasesUpdate(SDHP_REQ_MONSTERSOUL_PURCHASES_UPDATE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_MonsterSoulDB;

	Query.ExecQuery("EXEC IGC_MonsterSoulPurchasesUpdate '%s', %d", SQL_ESCAPE(aRecv->szName), aRecv->iAvailablePurchases);
	Query.Close();
}

// ---------------------------------------------------------------------------------------------
// 0x6D favourite warp

// 140025400
void DSExt_FavoriteWarpLoad(int aIndex, SDHP_REQ_FAVORITE_WARP_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_WarpChatDB;
	SDHP_ANS_FAVORITE_WARP_LOAD pMsg;
	char szColumn[32];

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x6D, 0x00, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;
	memcpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN + 1);
	pMsg.btCount = 0;

	Query.ExecQuery("SELECT * FROM IGC_FavouriteWarpData WHERE Name = '%s'", SQL_ESCAPE(aRecv->szName));

	if ( Query.Fetch() != SQL_NO_DATA )
	{
		for ( int i = 0; i < 5; i++ )
		{
			sprintf(szColumn, "WarpIndex_%d", i + 1);
			pMsg.m_Data[i].wWarpIndex = Query.GetAsInteger(szColumn);

			sprintf(szColumn, "WarpMapNum_%d", i + 1);
			pMsg.m_Data[i].wWarpMapNum = Query.GetAsInteger(szColumn);

			pMsg.btCount++;
		}
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140025680
void DSExt_FavoriteWarpSave(SDHP_REQ_FAVORITE_WARP_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_WarpChatDB;

	Query.ExecQuery("SELECT Name FROM IGC_FavouriteWarpData WHERE Name = '%s'", SQL_ESCAPE(aRecv->szName));

	if ( Query.Fetch() == SQL_NO_DATA )
	{
		Query.Close();
		Query.ExecQuery("INSERT INTO IGC_FavouriteWarpData (Name, WarpIndex_1, WarpMapNum_1, WarpIndex_2, WarpMapNum_2, WarpIndex_3, WarpMapNum_3, WarpIndex_4, WarpMapNum_4, WarpIndex_5, WarpMapNum_5) VALUES ('%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d)",
			SQL_ESCAPE(aRecv->szName),
			aRecv->m_Data[0].wWarpIndex, aRecv->m_Data[0].wWarpMapNum,
			aRecv->m_Data[1].wWarpIndex, aRecv->m_Data[1].wWarpMapNum,
			aRecv->m_Data[2].wWarpIndex, aRecv->m_Data[2].wWarpMapNum,
			aRecv->m_Data[3].wWarpIndex, aRecv->m_Data[3].wWarpMapNum,
			aRecv->m_Data[4].wWarpIndex, aRecv->m_Data[4].wWarpMapNum);
	}
	else
	{
		Query.Close();
		Query.ExecQuery("UPDATE IGC_FavouriteWarpData SET WarpIndex_1 = %d, WarpMapNum_1 = %d, WarpIndex_2 = %d, WarpMapNum_2 = %d, WarpIndex_3 = %d, WarpMapNum_3 = %d, WarpIndex_4 = %d, WarpMapNum_4 = %d, WarpIndex_5 = %d, WarpMapNum_5 = %d WHERE Name = '%s'",
			aRecv->m_Data[0].wWarpIndex, aRecv->m_Data[0].wWarpMapNum,
			aRecv->m_Data[1].wWarpIndex, aRecv->m_Data[1].wWarpMapNum,
			aRecv->m_Data[2].wWarpIndex, aRecv->m_Data[2].wWarpMapNum,
			aRecv->m_Data[3].wWarpIndex, aRecv->m_Data[3].wWarpMapNum,
			aRecv->m_Data[4].wWarpIndex, aRecv->m_Data[4].wWarpMapNum,
			SQL_ESCAPE(aRecv->szName));
	}
}

// ---------------------------------------------------------------------------------------------
// 0x6E block chat

// 140023C20
void DSExt_BlockChatLoad(int aIndex, SDHP_REQ_BLOCKCHAT_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_WarpChatDB;
	SDHP_ANS_BLOCKCHAT_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x6E, 0x00, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;
	memcpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN + 1);
	pMsg.btCount = 0;

	Query.ExecQuery("SELECT BlockedName FROM IGC_BlockChat WHERE Name = '%s'", SQL_ESCAPE(aRecv->szName));

	SQLRETURN Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		if ( pMsg.btCount >= MAX_BLOCKCHAT_COUNT )	// not in the dump (no bound check)
		{
			break;
		}

		Query.GetAsString("BlockedName", pMsg.szBlockedName[pMsg.btCount], MAX_ACCOUNT_LEN + 1);
		pMsg.btCount++;

		Result = Query.Fetch();
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140023D30
void DSExt_BlockChatSave(SDHP_REQ_BLOCKCHAT_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_WarpChatDB;

	Query.ExecQuery("DELETE FROM IGC_BlockChat WHERE Name = '%s'", SQL_ESCAPE(aRecv->szName));

	for ( int i = 0; i < aRecv->btCount; i++ )
	{
		Query.ExecQuery("INSERT INTO IGC_BlockChat (Name, BlockedName) VALUES ('%s', '%s')", SQL_ESCAPE(aRecv->szName),
			CQuery::EscapeString((char *)aRecv + 0x11 + i * (MAX_ACCOUNT_LEN + 1), MAX_ACCOUNT_LEN + 1).c_str());	// szBlockedName[i] (no bound check in the dump)
	}
}

// ---------------------------------------------------------------------------------------------
// 0xC1 moss lottery log

// 140029550
void DSExt_MossLotteryLog(SDHP_REQ_MOSS_LOTTERY_LOG * aRecv)
{
	char szExOption[100];
	char szSocket[50];
	char szTemp[32];

	memset(szExOption, 0, sizeof(szExOption));
	memset(szSocket, 0, sizeof(szSocket));
	memset(szTemp, 0, sizeof(szTemp));

	for ( int i = 0; i < 20; i++ )
	{
		sprintf(szTemp, (i != 0) ? ";%d" : "%d", aRecv->btExOption[i]);
		strcat(szExOption, szTemp);
	}

	sprintf(szTemp, "%d", aRecv->btSocket[0]);
	strcat(szSocket, szTemp);

	for ( int i = 1; i < 5; i++ )
	{
		sprintf(szTemp, ";%d", aRecv->btSocket[i]);
		strcat(szSocket, szTemp);
	}

	g_DSProtocolExtDB.m_WarpChatDB.ExecQuery("INSERT INTO IGC_MossLottery_Log (character_id, section_id, item_type, item_index, item_durability, item_skill, item_luck, item_option, item_exoption, item_setoption, item_socket, item_mainattribute, create_date) VALUES (%d, %d, %d, %d, %d, %d, %d, %d, '%s', %d, '%s', %d, GETDATE())",
		aRecv->iCharacterID, aRecv->iSectionID, aRecv->btItemType, aRecv->wItemIndex, aRecv->btDurability, aRecv->btSkill,
		aRecv->btLuck, aRecv->btOption, szExOption, aRecv->btSetOption, szSocket, aRecv->btMainAttribute);
}

// ---------------------------------------------------------------------------------------------
// 0xC4 mix lost item info

// 140025FA0: CQuery::SetAsBinary inlined (no SQL log of the statement), SQLPrepare + SQLExecute
void DSExt_MixLostItemInfo(SDHP_REQ_MIX_LOST_ITEM_INFO * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_MixLostDB;
	char szQuery[2048];

	if ( aRecv->iLostItemCount < 1 )
	{
		return;
	}

	sprintf(szQuery, "INSERT INTO IGC_MixLostItemInfo (AccountID, Name, LostItemCount, LostDate, ItemInfo) VALUES ('%s', '%s', %d, GETDATE(), ?)",
		SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->iLostItemCount);

	SQLFreeStmt(Query.m_hStmt, SQL_CLOSE);	// pending result of a previous statement (see CQuery::ExecQuery)

	if ( SQLPrepare(Query.m_hStmt, (SQLCHAR *)szQuery, SQL_NTS) != SQL_SUCCESS )
	{
		bool bReconnect = false;
		Query.Diagnosis(bReconnect);
	}
	else
	{
		SQLLEN cbValueSize;
		SQLPOINTER pToken;

		SQLBindParameter(Query.m_hStmt, 1, SQL_PARAM_INPUT, SQL_C_BINARY, SQL_LONGVARBINARY, sizeof(aRecv->btItemInfo), 0, (SQLPOINTER)1, 0, &cbValueSize);
		cbValueSize = SQL_LEN_DATA_AT_EXEC((SQLLEN)sizeof(aRecv->btItemInfo));

		if ( SQLExecute(Query.m_hStmt) == SQL_ERROR )
		{
			bool bReconnect = false;
			Query.Diagnosis(bReconnect);
		}
		else
		{
			if ( SQLParamData(Query.m_hStmt, &pToken) == SQL_NEED_DATA )
			{
				SQLPutData(Query.m_hStmt, aRecv->btItemInfo, sizeof(aRecv->btItemInfo));
			}

			SQLParamData(Query.m_hStmt, &pToken);
		}
	}

	Query.Close();
}

// ---------------------------------------------------------------------------------------------
// 0xDD item bank (IBS) item list search

// 14001BC50
void DSExt_IBSItemListSearch(int aIndex, SDHP_REQ_IBS_ITEMLIST_SEARCH * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_ItemBankDB;
	BYTE btBuffer[0x4000];
	SDHP_ANS_IBS_ITEMLIST_SEARCH * lpMsg = (SDHP_ANS_IBS_ITEMLIST_SEARCH *)btBuffer;
	IBS_SEARCH_ITEM * lpItem = (IBS_SEARCH_ITEM *)&btBuffer[sizeof(SDHP_ANS_IBS_ITEMLIST_SEARCH)];
	char * szSearch = aRecv->szSearch;

	memset(btBuffer, 0, sizeof(btBuffer));

	if ( SQLSyntexCheck(szSearch) == FALSE || PercentSyntaxCheck(szSearch) == FALSE )
	{
		lpMsg->iResult = 0;
	}
	else
	{
		Query.ExecQuery("EXEC WZ_IBS_GetItemsListSearch '%s', %d, '%s'", SQL_ESCAPE(aRecv->szAccountID), aRecv->btInventoryType, SQL_ESCAPE(szSearch));

		lpMsg->iCount = 0;

		if ( Query.Fetch() != SQL_NO_DATA )
		{
			while ( true )
			{
				IBS_SEARCH_ITEM * lpData = &lpItem[lpMsg->iCount];

				lpData->iUniqueCode = Query.GetAsInteger("UniqueCode");
				lpData->iAuthCode = Query.GetAsInteger("AuthCode");
				lpData->iUniqueID1 = Query.GetAsInteger("UniqueID1");
				lpData->iUniqueID2 = Query.GetAsInteger("UniqueID2");
				lpData->iUniqueID3 = Query.GetAsInteger("UniqueID3");
				lpData->btInventoryType = Query.GetAsInteger("InventoryType");

				if ( aRecv->btInventoryType == 2 )
				{
					Query.GetAsString("GiftName", lpData->szGiftName, sizeof(lpData->szGiftName));
					Query.GetAsString("Message", lpData->szMessage, sizeof(lpData->szMessage));
				}

				lpMsg->iCount++;

				if ( lpMsg->iCount >= MAX_IBS_SEARCH_ITEM )
				{
					break;
				}

				if ( Query.Fetch() == SQL_NO_DATA )
				{
					break;
				}
			}
		}

		lpMsg->iResult = 1;
		Query.Close();
	}

	int iSize = sizeof(SDHP_ANS_IBS_ITEMLIST_SEARCH) + lpMsg->iCount * sizeof(IBS_SEARCH_ITEM);

	lpMsg->h.c = 0xC2;
	lpMsg->h.sizeH = SET_NUMBERH(iSize);
	lpMsg->h.sizeL = SET_NUMBERL(iSize);
	lpMsg->h.headcode = 0xDD;
	lpMsg->btSubCode = 0x00;
	lpMsg->wUserIndex = aRecv->wUserIndex;
	lpMsg->btInventoryType = aRecv->btInventoryType;
	lpMsg->btValue07 = aRecv->btValue07;
	memcpy(lpMsg->szAccountID, aRecv->szAccountID, sizeof(lpMsg->szAccountID));
	memcpy(lpMsg->szSearch, aRecv->szSearch, sizeof(lpMsg->szSearch));

	DataSend(aIndex, btBuffer, iSize);
}
