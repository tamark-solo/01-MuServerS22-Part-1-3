//////////////////////////////////////////////////////////////////////
// DSprotocol2.cpp
// CDataServerProtocol, heads E0..FE of the S22 dispatcher 1400118E0 (DS-A2). The C3 subheads, LuaQuery (FD) and
// ExtendedItemOption are in DSprotocol2_C3.cpp.
#include "stdafx.h"
#include "DSprotocol.h"
#include "DSprotocol2_Util.h"
#include "giocp.h"
#include "TLog.h"
#include "winutil.h"
#include "Query.h"
#include "ItemSerial.h"
#include "ServerEngine.h"
#include "Hooks.h"

//////////////////////////////////////////////////////////////////////
// Helpers shared by the DS-A2 files (DSprotocol2_Util.h)
//////////////////////////////////////////////////////////////////////

// The dump copies the names of the packets into a local buffer of 11 bytes: 8 + 2 bytes and a terminator at 10
void DS2CopyName(char * szDest, const char * szSrc)
{
	memcpy(szDest, szSrc, MAX_ACCOUNT_LEN);
	szDest[MAX_ACCOUNT_LEN] = 0;
}

// strlen in 1..10 (checks of the pentagram handlers)
bool DS2CheckNameLength(const char * szName)
{
	size_t iLen = strlen(szName);
	return iLen != 0 && iLen <= MAX_ACCOUNT_LEN;
}

// Local lease correction of the existing SDK helper used by S22 DS
// IGC.DataServer_dump.exe sub_1400226C0 and other map-group relay owners.
// Registry snapshot/recipient retention is local; no native helper address is invented.
void DS2SendToMapSvrGroup(int aIndex, LPBYTE lpMsg, int iSize, WORD wGroup)
{
	CServerConnection* lpSourceConnection = g_ServerMng.GetConnection(aIndex);

	if (lpSourceConnection == NULL)
	{
		return;
	}

	bool bSourceRetained = false;
	int iSourceType = ST_NONE;
	EnterCriticalSection(&scriti);

	if (lpSourceConnection->m_bOccupied == true && g_ServerMng.RetainWork(aIndex) == true)
	{
		tagSERVER_ENGINE* lpSource = g_ServerMng.GetServer(aIndex);
		iSourceType = lpSource->m_Type;
		bSourceRetained = true;
	}

	LeaveCriticalSection(&scriti);

	if (bSourceRetained == false)
	{
		return;
	}

	CServerWorkGuard SourceWork(aIndex);

	for (int i = 0; i < MAX_SERVER; i++)
	{
		bool bRecipientRetained = false;
		EnterCriticalSection(&scriti);
		CServerConnection* lpRecipientConnection = g_ServerMng.GetConnection(i);
		tagSERVER_ENGINE* lpRecipient = g_ServerMng.GetServer(i);

		if (lpRecipientConnection->m_bOccupied == true && lpRecipientConnection->m_bClosing == false && lpRecipient->m_Index != -1 &&
			lpRecipient->m_State >= SS_LOGGED && lpRecipient->m_Type == iSourceType && lpRecipient->m_ServerGroup == wGroup && g_ServerMng.RetainWork(i) == true)
		{
			bRecipientRetained = true;
		}

		LeaveCriticalSection(&scriti);

		if (bRecipientRetained == false)
		{
			continue;
		}

		CServerWorkGuard RecipientWork(i);
		DataSend(i, lpMsg, iSize);
	}
}

// Local metadata-ready recipient boundary for the existing same-group owner used by native DS28080.
// AddServer can reuse a slot before DataServerLogin publishes its group; SS_CONNECTED alone is not usable group metadata.
// Select only SS_LOGGED-or-later recipients under scriti. Already accepted closing-source work keeps its established lease behavior.
void DS2SendToSameGroup(int aIndex, LPBYTE lpMsg, int iSize, bool bSkipSender)
{
	CServerConnection* lpSourceConnection = g_ServerMng.GetConnection(aIndex);

	if (lpSourceConnection == NULL)
	{
		return;
	}

	bool bSourceRetained = false;
	int iSourceType = 0;
	WORD wSourceGroup = 0;

	EnterCriticalSection(&scriti);

	if (lpSourceConnection->m_bOccupied == true && g_ServerMng.RetainWork(aIndex) == true)
	{
		tagSERVER_ENGINE* lpSource = g_ServerMng.GetServer(aIndex);

		iSourceType = lpSource->m_Type;
		wSourceGroup = lpSource->m_ServerGroup;
		bSourceRetained = true;
	}

	LeaveCriticalSection(&scriti);

	if (bSourceRetained == false)
	{
		return;
	}

	CServerWorkGuard SourceWork(aIndex);

	for (int i = 0; i < MAX_SERVER; i++)
	{
		if (bSkipSender == true && i == aIndex)
		{
			continue;
		}

		bool bRecipientRetained = false;

		EnterCriticalSection(&scriti);

		CServerConnection* lpRecipientConnection = g_ServerMng.GetConnection(i);
		tagSERVER_ENGINE* lpRecipient = g_ServerMng.GetServer(i);

		if (lpRecipientConnection != NULL && lpRecipientConnection->m_bOccupied == true && lpRecipientConnection->m_bClosing == false &&
			lpRecipient->m_Index != -1 && lpRecipient->m_State >= SS_LOGGED && lpRecipient->m_Type == iSourceType && lpRecipient->m_ServerGroup == wSourceGroup && g_ServerMng.RetainWork(i) == true)
		{
			bRecipientRetained = true;
		}

		LeaveCriticalSection(&scriti);

		if (bRecipientRetained == false)
		{
			continue;
		}

		CServerWorkGuard RecipientWork(i);

		DataSend(i, lpMsg, iSize);
	}
}

//////////////////////////////////////////////////////////////////////
// Init / dispatcher
//////////////////////////////////////////////////////////////////////

static BOOL DS2ConnectQuery(CQuery & Query, int & iConnectionCount)
{
	if ( Query.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - DATA SERVER CANNOT CONNECT TO MSSQL");
		return FALSE;
	}

	iConnectionCount++;
	return TRUE;
}

// Part of Init 14000FE10: the members of DS-A2 (all CharacterDB), in the order of the dump
void CDataServerProtocol::Init2()
{
	if ( this->m_bInit2Criti == false )
	{
		InitializeCriticalSection(&this->m_ValueLimitCriti);		// constructor 14000F7C0
		InitializeCriticalSection(&this->m_ExtendedOptionCriti);
		this->m_bInit2Criti = true;
	}

	CQuery * lpQuery[] =
	{
		&this->m_PentagramDB,		// [6] (connected after [11] in the dump)
		&this->m_ArcaDB,			// [11]
		&this->m_QuestExpDB,		// [12]
		&this->m_CCFinalDB,			// [14]
		&this->m_RummyDB,			// [15]
		&this->m_EventInvDB,		// [18]
		&this->m_MuunDB,			// [19]
		&this->m_GremoryCaseDB,		// [22]
		&this->m_DSFinalDB,			// [24]
		&this->m_ValueLimitDB,		// [34]
		&this->m_CustomQuestDB,		// [36]
		&this->m_IceWindDB,			// [37]
		&this->m_MarryDB,			// [38]
		&this->m_StatsSystemDB,		// [42]
		&this->m_StatsSystemLoadDB,	// [43]
		&this->m_ResetInfoDB,		// [48]
		&this->m_RestrictedItemDB,	// [49]
		&this->m_AbilityCardDB,		// [52]
		&this->m_DailyRewardDB,		// [54]
		&this->m_LuaQueryDB,		// [56]
		&this->m_ExtendedOptionDB,	// [57]
	};

	for ( int i = 0; i < _countof(lpQuery); i++ )
	{
		if ( DS2ConnectQuery(*lpQuery[i], this->m_iConnectionCount) == FALSE )
		{
			return;
		}
	}
}

// Local SDK split of S22 IGC.DataServer_dump.exe sub_1400118E0.
// F4 family header precedes subcode; AddItem retains its original96-byte request.
bool CDataServerProtocol::ProtocolCore2(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	switch ( HeadCode )
	{
		case 0xE0:
			this->GDReqPentagramJewelLoad(aIndex, (SDHP_REQ_PENTAGRAM_JEWEL_LOAD *)aRecv);
			break;
		case 0xE1:
			this->GDReqPentagramJewelSave(aIndex, (SDHP_REQ_PENTAGRAM_JEWEL_SAVE *)aRecv);
			break;
		case 0xE2:
			this->GDReqPentagramJewelDelete(aIndex, (SDHP_REQ_PENTAGRAM_JEWEL_DELETE *)aRecv);
			break;
		case 0xE3:
			this->GDReqPentagramJewelInsert(aIndex, (SDHP_REQ_PENTAGRAM_JEWEL_INSERT *)aRecv);
			break;
		case 0xE4:
			switch ( aRecv[3] )
			{
				case 0x01:
					this->GDReqPeriodBuffInsert(aIndex, (SDHP_REQ_PERIOD_BUFF_INSERT *)aRecv);
					break;
				case 0x02:
					this->GDReqPeriodBuffDelete(aIndex, (SDHP_REQ_PERIOD_BUFF_DELETE *)aRecv);
					break;
				case 0x03:
					this->GDReqPeriodBuffSelect(aIndex, (SDHP_REQ_PERIOD_BUFF_SELECT *)aRecv);
					break;
			}
			break;
		case 0xE5:
			this->GDReqArcaBattleAllJoinUser(aIndex);
			break;
		case 0xE6:
			this->GDReqEventInventoryLoad(aIndex, (SDHP_REQ_EVENT_INVENTORY_LOAD *)aRecv);
			break;
		case 0xE7:
			this->GDReqEventInventorySave(aIndex, (SDHP_REQ_EVENT_INVENTORY_SAVE *)aRecv);
			break;
		case 0xE8:
			switch ( aRecv[3] )
			{
				case 0x00:
					this->GDReqMuRummyLoad(aIndex, (SDHP_REQ_MURUMMY_LOAD *)aRecv);
					break;
				case 0x01:
					this->GDReqMuRummyInsert(aIndex, (SDHP_REQ_MURUMMY_INSERT *)aRecv);
					break;
				case 0x02:
					this->GDReqMuRummyScoreUpdate(aIndex, (SDHP_REQ_MURUMMY_SCORE_UPDATE *)aRecv);
					break;
				case 0x03:
					this->GDReqMuRummyUpdate(aIndex, (SDHP_REQ_MURUMMY_UPDATE *)aRecv);
					break;
				case 0x04:
					this->GDReqMuRummyDelete(aIndex, (SDHP_REQ_MURUMMY_DELETE *)aRecv);
					break;
				case 0x05:
					this->GDReqMuRummySlotUpdate(aIndex, (SDHP_REQ_MURUMMY_SLOT_UPDATE *)aRecv);
					break;
				case 0x06:
					this->GDReqMuRummyInfoUpdate(aIndex, (SDHP_REQ_MURUMMY_INFO_UPDATE *)aRecv);
					break;
				case 0x07:
					this->GDReqMuRummyLog(aIndex, (SDHP_REQ_MURUMMY_LOG *)aRecv);
					break;
				case 0x10:
					this->GDReqBombGameScore(aIndex, (SDHP_REQ_BOMB_GAME_SCORE *)aRecv);
					break;
			}
			break;
		case 0xE9:
			if ( aRecv[0] == 0xC1 )
			{
				switch ( aRecv[3] )
				{
					case 0x00:
						this->GDReqDailyRewardLoad(aIndex, (SDHP_REQ_DAILY_REWARD_LOAD *)aRecv);
						break;
					case 0x01:
						this->GDReqDailyRewardSave(aIndex, (SDHP_REQ_DAILY_REWARD_SAVE *)aRecv);
						break;
					case 0x02:
						this->GDReqDailyRewardLog(aIndex, (SDHP_REQ_DAILY_REWARD_LOG *)aRecv);
						break;
					case 0x11:
						this->GDReqExtendedItemOptionDelete((SDHP_REQ_EXTENDED_ITEM_OPTION_DELETE *)aRecv);
						break;
					case 0x12:
						this->GDReqExtendedItemOptionSerial((SDHP_REQ_EXTENDED_ITEM_OPTION_SERIAL *)aRecv);
						break;
				}
			}
			else if ( aRecv[0] == 0xC2 && aRecv[4] == 0x10 )
			{
				this->GDReqExtendedItemOptionSave((SDHP_EXTENDED_ITEM_OPTION_SAVE *)aRecv);
			}
			break;
		case 0xEB:
			switch ( aRecv[3] )
			{
				case 0x00:
					this->GDReqAbilityCardLoad(aIndex, (SDHP_REQ_ABILITY_CARD_LOAD *)aRecv);
					break;
				case 0x01:
					this->GDReqAbilityCardSave(aIndex, (SDHP_REQ_ABILITY_CARD_SAVE *)aRecv);
					break;
			}
			break;
		case 0xF1:
			if ( aRecv[0] == 0xC1 )
			{
				if ( aRecv[3] == 0x00 )
				{
					this->GDReqMuunInventoryLoad(aIndex, (SDHP_REQ_MUUN_INVENTORY_LOAD *)aRecv);
				}
			}
			else if ( aRecv[0] == 0xC2 && aRecv[4] == 0x01 )
			{
				this->GDReqMuunInventorySave(aIndex, (SDHP_REQ_MUUN_INVENTORY_SAVE *)aRecv);
			}

			if ( aRecv[0] == 0xC1 )
			{
				switch ( aRecv[3] )
				{
					case 0x02:
						this->GDReqMuunPeriodInfoSelect(aIndex, (SDHP_REQ_MUUN_INFO_LOAD *)aRecv);
						break;
					case 0x03:
						this->GDReqMuunConditionInfoLoad(aIndex, (SDHP_REQ_MUUN_INFO_LOAD *)aRecv);
						break;
					case 0x04:
						this->GDReqMuunConditionInfoSave(aIndex, (SDHP_REQ_MUUN_CONDITION_INFO_SAVE *)aRecv);
						break;
					case 0x05:
						this->GDReqMuunConditionInfoDelete(aIndex, (SDHP_REQ_MUUN_INFO_LOAD *)aRecv);
						break;
					case 0x06:
						this->GDReqMuunPeriodInfoInsert(aIndex, (SDHP_REQ_MUUN_PERIOD_INFO_INSERT *)aRecv);
						break;
					case 0x07:
						this->GDReqMuunPeriodInfoUpdate(aIndex, (SDHP_REQ_MUUN_PERIOD_INFO_UPDATE *)aRecv);
						break;
				}
			}
			break;
		case 0xF3:
			switch ( aRecv[3] )
			{
				case 0x01:
					this->GDReqBattleCoreUserInfo(aIndex, (SDHP_REQ_BATTLECORE_USERINFO *)aRecv);
					break;
				case 0x02:
					this->GDReqBattleCoreRegister(aIndex, (SDHP_REQ_BATTLECORE_REGISTER *)aRecv);
					break;
				case 0x03:
					this->GDReqBattleCoreCopy(aIndex, (SDHP_REQ_BATTLECORE_COPY *)aRecv);
					break;
				case 0x06:
					this->GDReqBattleCoreGetReward(aIndex, (SDHP_REQ_BATTLECORE_GET_REWARD *)aRecv);
					break;
				case 0x07:
					this->GDReqBattleCoreCancel(aIndex, (SDHP_REQ_BATTLECORE_CANCEL *)aRecv);
					break;
				case 0x09:
					this->GDReqBattleCoreSetReward(aIndex, (SDHP_REQ_BATTLECORE_SET_REWARD *)aRecv);
					break;
				case 0x08:
					break;
				default:	// C2 packets (byte 4 = sub)
					if ( aRecv[4] == 0x0A )
					{
						this->GDReqBattleCoreCopyPetItem((SDHP_BATTLECORE_COPY_ITEM *)aRecv);
					}

					if ( aRecv[4] == 0x0B )
					{
						this->GDReqBattleCoreCopyJOHItem((SDHP_BATTLECORE_COPY_ITEM *)aRecv);
					}
					break;
			}
			break;
		case 0xF4:
			if (aRecv == NULL || iSize < sizeof(PBMSG_HEAD2) || aRecv[0] != 0xC1 || aRecv[1] != iSize || aRecv[2] != 0xF4)
			{
				return false;
			}

			switch ( aRecv[3] )
			{
				case 0x00:
					if (iSize == sizeof(SDHP_REQ_GREMORY_CASE_ADD))
					{
						this->GDReqGremoryCaseAddItem(aIndex, (SDHP_REQ_GREMORY_CASE_ADD *)aRecv);
					}
					break;
				case 0x01:
				case 0x02:
				case 0x04:
					this->GDReqGremoryCaseUseItem(aIndex, (SDHP_REQ_GREMORY_CASE_USE *)aRecv, aRecv[3]);
					break;
				case 0x10:
					this->GDReqGremoryCaseItemList(aIndex, (SDHP_REQ_GREMORY_CASE_LIST *)aRecv);
					break;
			}
			break;
		case 0xF6:
			if ( aRecv[0] == 0xC1 && aRecv[3] == 0x00 )
			{
				this->GDReqMuQuestInfoLoad(aIndex, (SDHP_REQ_QUEST_INFO_LOAD *)aRecv);
			}
			else if ( aRecv[0] == 0xC1 && aRecv[3] == 0x02 )
			{
				this->GDReqMuQuestInfoDelete(aIndex, (SDHP_REQ_QUEST_INFO_DELETE *)aRecv);
			}
			else if ( aRecv[0] == 0xC1 && aRecv[3] == 0x10 )
			{
				this->GDReqGuideQuestInfoLoad(aIndex, (SDHP_REQ_QUEST_INFO_LOAD *)aRecv);
			}
			else if ( aRecv[0] == 0xC2 && aRecv[4] == 0x01 )
			{
				this->GDReqMuQuestInfoSave(aIndex, (SDHP_REQ_QUEST_INFO_SAVE *)aRecv);
			}
			else if ( aRecv[0] == 0xC2 && aRecv[4] == 0x11 )
			{
				this->GDReqGuideQuestInfoSave(aIndex, (SDHP_REQ_QUEST_INFO_SAVE *)aRecv);
			}
			else if ( aRecv[0] == 0xC1 && aRecv[3] == 0x12 )
			{
				this->GDReqGuideQuestInfoDelete(aIndex, (SDHP_REQ_QUEST_INFO_DELETE *)aRecv);
			}
			break;
		case 0xF8:
			switch ( aRecv[3] )
			{
				case 0x30:
					this->GDReqArcaBattleGuildJoin(aIndex, (SDHP_REQ_ARCA_GUILD_JOIN *)aRecv);
					break;
				case 0x32:
					this->GDReqArcaBattleGuildMemberJoin(aIndex, (SDHP_REQ_ARCA_GUILD_JOIN *)aRecv);
					break;
				case 0x34:
					this->GDReqArcaBattleEnter(aIndex, (SDHP_REQ_ARCA_ENTER *)aRecv);
					break;
				case 0x38:
					this->GDReqArcaBattleWinGuildInfoInsert(aIndex, (SDHP_REQ_ARCA_WIN_GUILD_INSERT *)aRecv);
					break;
				case 0x39:
					this->GDReqArcaBattleWinGuildInfo(aIndex);
					break;
				case 0x3D:
					this->GDReqDeleteArcaBattleInfo(aIndex);
					break;
				case 0x3E:
					this->GDReqArcaBattleProcMultiCast(aIndex, (SDHP_REQ_ARCA_MAPSVR *)aRecv);
					break;
				case 0x3F:
					this->GDReqArcaBattleProcState(aIndex);
					break;
				case 0x41:
					this->GDReqArcaBattleJoinMemberUnder(aIndex, (SDHP_REQ_ARCA_MAPSVR *)aRecv);
					break;
				case 0x43:
					this->GDReqArcaBattleJoinMemberUnderReq(aIndex, (SDHP_REQ_ARCA_JOIN_CANCEL *)aRecv);
					break;
				case 0x45:
					this->GDReqArcaBattleRegisteredMemberCnt(aIndex, (SDHP_REQ_ARCA_REG_MEMBER_CNT *)aRecv);
					break;
				case 0x47:
					this->GDReqRemoveAllGuildBuffMultiCast(aIndex, (SDHP_REQ_ARCA_MAPSVR *)aRecv);
					break;
				case 0x4D:
					this->GDReqArcaBattleMarkCnt(aIndex, (SDHP_REQ_ARCA_GUILD_NUMBER *)aRecv);
					break;
				case 0x4F:
					this->GDReqArcaBattleMarkReg(aIndex, (SDHP_REQ_ARCA_MARK_REG *)aRecv);
					break;
				case 0x51:
					this->GDReqArcaBattleMarkRank(aIndex, (SDHP_REQ_ARCA_GUILD_NUMBER *)aRecv);
					break;
				case 0x53:
					this->GDReqArcaBattleMarkRegDel(aIndex, (SDHP_REQ_ARCA_GUILD_NUMBER *)aRecv);
					break;
				case 0x54:
					this->GDReqArcaBattleIsTopRank(aIndex, (SDHP_REQ_ARCA_GUILD_NUMBER *)aRecv);
					break;
				case 0x55:
					this->GDReqArcaBattleMarkRegAllDel(aIndex);
					break;
				case 0xF0:
					this->GDReqAcheronGuardianProcMultiCast(aIndex, (SDHP_REQ_ARCA_MAPSVR *)aRecv);
					break;
				case 0xFD:
					this->GDReqArcaBattleMarkRegSet(aIndex, (SDHP_REQ_ARCA_MARK_REG_SET *)aRecv);
					break;
				case 0xFE:
					this->GDReqArcaBattleGuildRegInit(aIndex);
					break;
				default:
					if ( aRecv[4] == 0xFB )	// C2:F8:FB
					{
						this->GDReqArcaBattleAllGuildMarkCnt(aIndex);
					}
					break;
			}
			break;
		case 0xF9:
			switch ( aRecv[3] )
			{
				case 0xA1:
					this->GDReqChaosCastleFinalSave(aIndex, (SDHP_REQ_CCF_SAVE *)aRecv);
					break;
				case 0xA2:
					this->GDReqChaosCastleFinalPermission(aIndex, (SDHP_REQ_CCF_PERMISSION *)aRecv);
					break;
				case 0xA3:
					this->GDReqChaosCastleFinalLoad(aIndex, (SDHP_REQ_CCF_TYPE *)aRecv);
					break;
				case 0xA4:
					this->GDReqChaosCastleFinalRenew(aIndex, (SDHP_REQ_CCF_TYPE *)aRecv);
					break;
				case 0xA5:
					this->GDReqChaosCastleFinalSendMsgAllSvr(aIndex, (SDHP_REQ_CCF_INFO_ALL_SERVER *)aRecv);
					break;
				case 0xA6:
					this->GDReqChaosCastleFinalReset(aIndex);
					break;
			}
			break;
		case 0xFA:
			this->GDReqSetCtlCode(aIndex, (SDHP_REQ_SET_CTLCODE *)aRecv);
			break;
		case 0xFB:
			switch ( aRecv[3] )
			{
				case 0x00:
					this->GDReqSetSecCode(aIndex, (SDHP_REQ_ACCOUNT_LOCK_CODE *)aRecv);
					break;
				case 0x01:
					this->GDReqSetILC(aIndex, (SDHP_REQ_ACCOUNT_LOCK_CODE *)aRecv);
					break;
			}
			break;
		case 0xFC:
			switch ( aRecv[3] )
			{
				case 0x00:
					this->GDReqDSFCanPartyEnter(aIndex, (SDHP_REQ_DSF_CAN_PARTY_ENTER *)aRecv);
					break;
				case 0x02:
					this->GDReqDSFSavePartyPoint(aIndex, (SDHP_REQ_DSF_SAVE_PARTY_POINT *)aRecv);
					break;
				case 0x03:
					this->GDReqDSFPartyRankRenew(aIndex, (SDHP_REQ_DSF_TYPE *)aRecv);
					break;
				case 0x05:
					this->GDReqDSFGoFinalParty(aIndex, (SDHP_REQ_DSF_TYPE *)aRecv);
					break;
			}
			break;
		case 0xFD:
			this->GDReqLuaQuery(aIndex, (SDHP_REQ_LUA_QUERY *)aRecv);
			break;
		case 0xFE:
			if ( aRecv[0] == 0xC1 && aRecv[3] == 0x00 )
			{
				this->GDReqMonsterKillCountLoad(aIndex, (SDHP_REQ_MONSTER_KILL_COUNT_LOAD *)aRecv);
			}
			else if ( aRecv[0] == 0xC2 && aRecv[4] == 0x01 )
			{
				this->GDReqMonsterKillCountSave(aIndex, (SDHP_REQ_MONSTER_KILL_COUNT_SAVE *)aRecv);
			}
			else if ( aRecv[3] == 0x10 )
			{
				this->GDReqPlayerKillerSave(aIndex, (SDHP_REQ_PLAYER_KILLER_SAVE *)aRecv);
			}
			break;
		case 0xC3:
			return this->ProtocolCoreC3(aIndex, aRecv, iSize);
		default:
			return false;
	}

	return true;
}

//////////////////////////////////////////////////////////////////////
// E0..E3 Pentagram jewels (CQuery [6])
//////////////////////////////////////////////////////////////////////

// 14001F5A0
void CDataServerProtocol::GDReqPentagramJewelLoad(int aIndex, SDHP_REQ_PENTAGRAM_JEWEL_LOAD * aRecv)
{
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	DS2CopyName(szAccountID, aRecv->szAccountID);
	DS2CopyName(szName, aRecv->szName);

	if ( DS2CheckNameLength(szAccountID) == false || DS2CheckNameLength(szName) == false )
	{
		return;
	}

	BYTE btBuffer[0x2000];
	memset(btBuffer, 0, sizeof(btBuffer));

	int iSize = sizeof(SDHP_ANS_PENTAGRAM_JEWEL_LOAD);
	int iCount = 0;

	this->m_PentagramDB.ExecQuery("EXEC IGC_PentagramInfoSelect %d, '%s', '%s', %d", aRecv->iUserGuid, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), aRecv->btJewelPos);

	short sResult = this->m_PentagramDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR && iCount < MAX_PENTAGRAM_JEWEL_DS )
	{
		PENTAGRAM_JEWEL_INFO_DS * lpInfo = (PENTAGRAM_JEWEL_INFO_DS *)&btBuffer[iSize];

		lpInfo->btJewelPos = aRecv->btJewelPos;
		lpInfo->btJewelIndex = this->m_PentagramDB.GetAsInteger("JewelIndex");
		lpInfo->btItemType = this->m_PentagramDB.GetAsInteger("ItemType");
		lpInfo->wItemIndex = this->m_PentagramDB.GetAsInteger("ItemIndex");
		lpInfo->btMainAttribute = this->m_PentagramDB.GetAsInteger("MainAttribute");
		lpInfo->btLevel = this->m_PentagramDB.GetAsInteger("JewelLevel");
		lpInfo->btRank1OptionNum = this->m_PentagramDB.GetAsInteger("Rank1");
		lpInfo->btRank1Level = this->m_PentagramDB.GetAsInteger("Rank1Level");
		lpInfo->btRank2OptionNum = this->m_PentagramDB.GetAsInteger("Rank2");
		lpInfo->btRank2Level = this->m_PentagramDB.GetAsInteger("Rank2Level");
		lpInfo->btRank3OptionNum = this->m_PentagramDB.GetAsInteger("Rank3");
		lpInfo->btRank3Level = this->m_PentagramDB.GetAsInteger("Rank3Level");
		lpInfo->btRank4OptionNum = this->m_PentagramDB.GetAsInteger("Rank4");
		lpInfo->btRank4Level = this->m_PentagramDB.GetAsInteger("Rank4Level");
		lpInfo->btRank5OptionNum = this->m_PentagramDB.GetAsInteger("Rank5");
		lpInfo->btRank5Level = this->m_PentagramDB.GetAsInteger("Rank5Level");
		lpInfo->btSetOption = this->m_PentagramDB.GetAsInteger("SetOption");

		iSize += sizeof(PENTAGRAM_JEWEL_INFO_DS);
		iCount++;

		sResult = this->m_PentagramDB.Fetch();
	}

	this->m_PentagramDB.Close();

	SDHP_ANS_PENTAGRAM_JEWEL_LOAD * lpMsg = (SDHP_ANS_PENTAGRAM_JEWEL_LOAD *)btBuffer;

	PHeadSetW((LPBYTE)lpMsg, 0xE0, iSize);
	lpMsg->btJewelCnt = iCount;
	lpMsg->iUserIndex = aRecv->iUserIndex;
	lpMsg->iAnsType = aRecv->btJewelPos;

	DataSend(aIndex, btBuffer, iSize);
}

// 14001F9D0
void CDataServerProtocol::GDReqPentagramJewelSave(int aIndex, SDHP_REQ_PENTAGRAM_JEWEL_SAVE * aRecv)
{
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	DS2CopyName(szAccountID, aRecv->szAccountID);
	DS2CopyName(szName, aRecv->szName);

	if ( DS2CheckNameLength(szAccountID) == false || DS2CheckNameLength(szName) == false )
	{
		return;
	}

	int iUserGuid = aRecv->iUserGuid;
	BYTE btJewelCnt = aRecv->btJewelCnt;

	if ( btJewelCnt >= MAX_PENTAGRAM_JEWEL_DS )
	{
		return;
	}

	PENTAGRAM_JEWEL_INFO_DS JewelInfo[MAX_PENTAGRAM_JEWEL_DS];
	memcpy(JewelInfo, (LPBYTE)aRecv + sizeof(SDHP_REQ_PENTAGRAM_JEWEL_SAVE), btJewelCnt * sizeof(PENTAGRAM_JEWEL_INFO_DS));

	for ( int i = 0; i < btJewelCnt; i++ )
	{
		PENTAGRAM_JEWEL_INFO_DS * lpInfo = &JewelInfo[i];

		this->m_PentagramDB.ExecQuery("EXEC IGC_PentagramInfoUpdate %d, '%s', '%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
			iUserGuid, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), lpInfo->btJewelPos, lpInfo->btJewelIndex, lpInfo->btItemType, lpInfo->wItemIndex,
			lpInfo->btMainAttribute, lpInfo->btLevel, lpInfo->btRank1OptionNum, lpInfo->btRank1Level, lpInfo->btRank2OptionNum,
			lpInfo->btRank2Level, lpInfo->btRank3OptionNum, lpInfo->btRank3Level, lpInfo->btRank4OptionNum, lpInfo->btRank4Level,
			lpInfo->btRank5OptionNum, lpInfo->btRank5Level, lpInfo->btSetOption);

		this->m_PentagramDB.Close();
	}
}

// 14001FCB0
void CDataServerProtocol::GDReqPentagramJewelDelete(int aIndex, SDHP_REQ_PENTAGRAM_JEWEL_DELETE * aRecv)
{
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	DS2CopyName(szAccountID, aRecv->szAccountID);
	DS2CopyName(szName, aRecv->szName);

	if ( DS2CheckNameLength(szAccountID) == false || DS2CheckNameLength(szName) == false )
	{
		return;
	}

	this->m_PentagramDB.ExecQuery("EXEC IGC_PentagramInfoDelete %d, '%s', '%s', %d, %d",
		aRecv->iUserGuid, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), aRecv->btJewelPos, aRecv->btJewelIndex);

	this->m_PentagramDB.Close();
}

// 14001FDA0
void CDataServerProtocol::GDReqPentagramJewelInsert(int aIndex, SDHP_REQ_PENTAGRAM_JEWEL_INSERT * aRecv)
{
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	DS2CopyName(szAccountID, aRecv->szAccountID);
	DS2CopyName(szName, aRecv->szName);

	if ( DS2CheckNameLength(szAccountID) == false || DS2CheckNameLength(szName) == false )
	{
		return;
	}

	this->m_PentagramDB.ExecQuery("EXEC IGC_PentagramInfoUpdate %d, '%s', '%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
		aRecv->iUserGuid, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), aRecv->btJewelPos, aRecv->btJewelIndex, aRecv->btItemType, aRecv->wItemIndex,
		aRecv->btMainAttribute, aRecv->btLevel, aRecv->btRank1OptionNum, aRecv->btRank1Level, aRecv->btRank2OptionNum,
		aRecv->btRank2Level, aRecv->btRank3OptionNum, aRecv->btRank3Level, aRecv->btRank4OptionNum, aRecv->btRank4Level,
		aRecv->btRank5OptionNum, aRecv->btRank5Level, aRecv->btSetOption);

	this->m_PentagramDB.Close();
}

// 140029860: conversion of the 9.5 table IGC_PentagramInfo_old (varbinary PentagramInfo) at the end of Init
void CDataServerProtocol::PentagramInfoConvert()
{
	CQuery * lpSelect = new CQuery;
	CQuery * lpUpdate = new CQuery;

	lpSelect->Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str());
	lpUpdate->Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str());

	lpSelect->ExecQuery("IF ((SELECT data_type FROM INFORMATION_SCHEMA.columns WHERE table_name = 'IGC_PentagramInfo_old' AND column_name = 'PentagramInfo') = 'varbinary') SELECT 1 AS Result");
	lpSelect->Fetch();
	int iResult = lpSelect->GetAsInteger("Result");
	lpSelect->Close();

	if ( iResult == 1 )
	{
		lpSelect->ExecQuery("SELECT UserGuid, AccountID, Name, JewelPos FROM IGC_PentagramInfo_old");

		short sResult = lpSelect->Fetch();

		while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			char szAccountID[MAX_ACCOUNT_LEN + 1] = {0};
			char szName[MAX_ACCOUNT_LEN + 1] = {0};

			int iUserGuid = lpSelect->GetAsInteger("UserGuid");
			lpSelect->GetAsString("AccountID", szAccountID, MAX_ACCOUNT_LEN);
			lpSelect->GetAsString("Name", szName, MAX_ACCOUNT_LEN);
			int iJewelPos = lpSelect->GetAsInteger("JewelPos");

			BYTE btInfo[MAX_PENTAGRAM_JEWEL_DS * 18];
			char szQuery[0x800];

			memset(btInfo, 0, sizeof(btInfo));
			memset(szQuery, 0, sizeof(szQuery));

			if ( iJewelPos == 0 )
			{
				sprintf(szQuery, "SELECT PentagramInfo FROM IGC_PentagramInfo_old WHERE UserGuid = %d AND AccountID = '%s' AND Name = '%s' AND JewelPos = %d", iUserGuid, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iJewelPos);
			}
			else if ( iJewelPos == 1 )
			{
				sprintf(szQuery, "SELECT PentagramInfo FROM IGC_PentagramInfo_old WHERE UserGuid = %d AND AccountID = '%s' AND JewelPos = %d", iUserGuid, SQL_ESCAPE(szAccountID), iJewelPos);
			}

			strcpy(szName, "_Convert_");

			lpUpdate->GetAsBinary(szQuery, btInfo, sizeof(btInfo));
			lpUpdate->Close();

			for ( int i = 0; i < MAX_PENTAGRAM_JEWEL_DS; i++ )
			{
				LPBYTE lpEntry = &btInfo[i * 18];	// 9.5 entry: pos, index, type, index (big endian), attribute, level, ranks, set option

				if ( lpEntry[0] == 0xFF && lpEntry[1] == 0xFF )
				{
					continue;
				}

				int iItemCode = ((lpEntry[3] << 8) | lpEntry[4]) + (lpEntry[2] << 9);

				if ( iItemCode != 0x18DD &&
					!(((unsigned int)(iItemCode - 0x18DE) <= 0x27) && ((0x8060180601ULL >> (iItemCode - 0x18DE)) & 1)) &&
					!((unsigned int)(iItemCode - 0x19F9) <= 3) )
				{
					continue;
				}

				lpUpdate->ExecQuery("EXEC IGC_PentagramInfoUpdate %d, '%s', '%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
					iUserGuid, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iJewelPos, lpEntry[1], lpEntry[2], (lpEntry[3] << 8) | lpEntry[4],
					lpEntry[5], lpEntry[6], lpEntry[7], lpEntry[8], lpEntry[9], lpEntry[10], lpEntry[11], lpEntry[12],
					lpEntry[13], lpEntry[14], lpEntry[15], lpEntry[16], lpEntry[17]);

				lpUpdate->Close();
			}

			sResult = lpSelect->Fetch();
		}

		lpSelect->Close();
		lpSelect->ExecQuery("sp_rename 'IGC_PentagramInfo_old', 'IGC_PentagramInfo_conv'");
		lpSelect->Close();
	}

	lpSelect->Disconnect();
	lpUpdate->Disconnect();

	delete lpSelect;
	delete lpUpdate;
}

//////////////////////////////////////////////////////////////////////
// E4 Period buffs (CQuery [9] m_PeriodItemDB of DS-A1)
//////////////////////////////////////////////////////////////////////

// 14001EE60
void CDataServerProtocol::GDReqPeriodBuffInsert(int aIndex, SDHP_REQ_PERIOD_BUFF_INSERT * aRecv)
{
	this->m_PeriodItemDB.ExecQuery("EXEC IGC_PeriodBuffInsert '%s', %d, %d, %d, %d, %I64d",
		SQL_ESCAPE(aRecv->szCharacterName), aRecv->wBuffIndex, aRecv->btEffectType1, aRecv->btEffectType2, aRecv->dwDuration, aRecv->lExpireDate);

	this->m_PeriodItemDB.Close();
}

// 14001EEC0
void CDataServerProtocol::GDReqPeriodBuffDelete(int aIndex, SDHP_REQ_PERIOD_BUFF_DELETE * aRecv)
{
	this->m_PeriodItemDB.ExecQuery("EXEC IGC_PeriodBuffDelete '%s', %d", SQL_ESCAPE(aRecv->szCharacterName), aRecv->wBuffIndex);
	this->m_PeriodItemDB.Close();
}

// 14001EEF0
void CDataServerProtocol::GDReqPeriodBuffSelect(int aIndex, SDHP_REQ_PERIOD_BUFF_SELECT * aRecv)
{
	SDHP_ANS_PERIOD_BUFF_SELECT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xE4, 0x03, sizeof(pMsg));
	memcpy(pMsg.szCharacterName, aRecv->szCharacterName, sizeof(pMsg.szCharacterName));
	pMsg.btResultCode = 1;
	pMsg.wUserIndex = aRecv->wUserIndex;

	std::vector<int> vExpired;

	this->m_PeriodItemDB.ExecQuery("EXEC IGC_PeriodBuffSelect '%s'", SQL_ESCAPE(aRecv->szCharacterName));

	short sResult = this->m_PeriodItemDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		pMsg.wBuffIndex = this->m_PeriodItemDB.GetAsInteger("BuffIndex");
		pMsg.btEffectType1 = this->m_PeriodItemDB.GetAsInteger("EffectType1");
		pMsg.btEffectType2 = this->m_PeriodItemDB.GetAsInteger("EffectType2");
		pMsg.lExpireDate = (DWORD)this->m_PeriodItemDB.GetAsInteger("ExpireDate");

		if ( time(NULL) > pMsg.lExpireDate )
		{
			vExpired.push_back(pMsg.wBuffIndex);
		}
		else
		{
			DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		}

		sResult = this->m_PeriodItemDB.Fetch();
	}

	this->m_PeriodItemDB.Close();

	for ( std::vector<int>::iterator it = vExpired.begin(); it != vExpired.end(); it++ )
	{
		this->m_PeriodItemDB.ExecQuery("EXEC IGC_PeriodBuffDelete '%s', %d", SQL_ESCAPE(aRecv->szCharacterName), *it);
		this->m_PeriodItemDB.Close();
	}
}

//////////////////////////////////////////////////////////////////////
// E5 Arca battle joined users (CQuery [11])
//////////////////////////////////////////////////////////////////////

// 14001ECA0
void CDataServerProtocol::GDReqArcaBattleAllJoinUser(int aIndex)
{
	BYTE btBuffer[0x2000];
	ARCA_BATTLE_JOIN_USER_DS UserInfo[MAX_ARCA_BATTLE_JOIN_USER_DS];

	memset(btBuffer, 0, sizeof(btBuffer));
	memset(UserInfo, 0, sizeof(UserInfo));

	int iCount = 0;

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleAllJoinUserSelect");

	short sResult = this->m_ArcaDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		this->m_ArcaDB.GetAsString("G_Name", UserInfo[iCount].szGuildName, MAX_GUILD_LEN + 1);
		UserInfo[iCount].dwGuild = this->m_ArcaDB.GetAsInteger("Number");
		this->m_ArcaDB.GetAsString("CharName", UserInfo[iCount].szUserName, MAX_ACCOUNT_LEN + 1);

		iCount++;

		if ( iCount >= MAX_ARCA_BATTLE_JOIN_USER_DS )
		{
			break;
		}

		sResult = this->m_ArcaDB.Fetch();
	}

	this->m_ArcaDB.Close();

	int iSize = sizeof(SDHP_ANS_ARCA_BATTLE_ALL_JOIN_USER) + iCount * sizeof(ARCA_BATTLE_JOIN_USER_DS);
	memcpy(&btBuffer[sizeof(SDHP_ANS_ARCA_BATTLE_ALL_JOIN_USER)], UserInfo, iCount * sizeof(ARCA_BATTLE_JOIN_USER_DS));

	SDHP_ANS_ARCA_BATTLE_ALL_JOIN_USER * lpMsg = (SDHP_ANS_ARCA_BATTLE_ALL_JOIN_USER *)btBuffer;
	PHeadSetW((LPBYTE)lpMsg, 0xE5, iSize);
	lpMsg->btUserCnt = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

//////////////////////////////////////////////////////////////////////
// E6 / E7 Event inventory (CQuery [18])
//////////////////////////////////////////////////////////////////////

// 1400209D0
void CDataServerProtocol::GDReqEventInventoryLoad(int aIndex, SDHP_REQ_EVENT_INVENTORY_LOAD * aRecv)
{
	SDHP_ANS_EVENT_INVENTORY_LOAD pMsg;
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];
	char szQuery[1024];

	PHeadSetW((LPBYTE)&pMsg, 0xE6, sizeof(pMsg));

	DS2CopyName(szAccountID, aRecv->szAccountID);
	DS2CopyName(szName, aRecv->szName);

	this->m_EventInvDB.ExecQuery("SELECT * FROM T_Event_Inventory WHERE Name = '%s'", SQL_ESCAPE(szName));
	pMsg.aIndex = aRecv->aIndex;

	if ( this->m_EventInvDB.Fetch() == SQL_NO_DATA )
	{
		this->m_EventInvDB.Close();
		this->m_EventInvDB.ExecQuery("INSERT INTO T_Event_Inventory (AccountID, Name) VALUES ('%s', '%s')", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName));

		memset(pMsg.dbItems, 0xFF, sizeof(pMsg.dbItems));

		sprintf(szQuery, "UPDATE T_Event_Inventory SET Inventory=? WHERE Name = '%s'", SQL_ESCAPE(szName));
		this->m_EventInvDB.SetAsBinary(szQuery, pMsg.dbItems, sizeof(pMsg.dbItems));
	}
	else
	{
		this->m_EventInvDB.Close();

		sprintf(szQuery, "SELECT Inventory FROM T_Event_Inventory WHERE Name = '%s'", SQL_ESCAPE(szName));
		this->m_EventInvDB.GetAsBinary(szQuery, pMsg.dbItems, sizeof(pMsg.dbItems));
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140020B80
void CDataServerProtocol::GDReqEventInventorySave(int aIndex, SDHP_REQ_EVENT_INVENTORY_SAVE * aRecv)
{
	char szName[MAX_ACCOUNT_LEN + 1];
	char szQuery[1024];

	DS2CopyName(szName, aRecv->szName);

	wsprintf(szQuery, "UPDATE T_Event_Inventory SET Inventory=? WHERE Name = '%s'", SQL_ESCAPE(szName));
	this->m_EventInvDB.SetAsBinary(szQuery, aRecv->dbInventory, sizeof(aRecv->dbInventory));
}

//////////////////////////////////////////////////////////////////////
// E8 MuRummy / bomb game (CQuery [15])
//////////////////////////////////////////////////////////////////////

// 140020C10
void CDataServerProtocol::GDReqMuRummyLoad(int aIndex, SDHP_REQ_MURUMMY_LOAD * aRecv)
{
	SDHP_ANS_MURUMMY_LOAD pMsg;
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	memset(&pMsg, 0, sizeof(pMsg));
	memset(pMsg.stCardInfo, 0xFF, sizeof(pMsg.stCardInfo));

	PHeadSubSetB((LPBYTE)&pMsg, 0xE8, 0x00, sizeof(pMsg));

	DS2CopyName(szAccountID, aRecv->szAccountID);
	DS2CopyName(szName, aRecv->szName);

	this->m_RummyDB.ExecQuery("EXEC IGC_SetSelectMuRummy '%s', '%s'", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName));

	int iCount = 0;
	short sResult = this->m_RummyDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		pMsg.wScore = this->m_RummyDB.GetAsInteger("mTotalScore");
		pMsg.btGameType = this->m_RummyDB.GetAsInteger("mGameType");
		pMsg.btSpecialCardCnt = this->m_RummyDB.GetAsInteger("mSPUseCnt");
		pMsg.stCardInfo[iCount].btColor = this->m_RummyDB.GetAsInteger("mColor");
		pMsg.stCardInfo[iCount].btNumber = this->m_RummyDB.GetAsInteger("mNumber");
		pMsg.stCardInfo[iCount].btSlotNum = this->m_RummyDB.GetAsInteger("mPosition");
		pMsg.stCardInfo[iCount].btStatus = this->m_RummyDB.GetAsInteger("mStatus");
		pMsg.stCardInfo[iCount].btSeq = this->m_RummyDB.GetAsInteger("mSequence");

		iCount++;

		if ( iCount >= MAX_MURUMMY_CARD_DS )
		{
			break;
		}

		sResult = this->m_RummyDB.Fetch();
	}

	this->m_RummyDB.Close();

	pMsg.aIndex = aRecv->aIndex;
	pMsg.btResult = (iCount > 0) ? TRUE : FALSE;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 140020E40
void CDataServerProtocol::GDReqMuRummyInsert(int aIndex, SDHP_REQ_MURUMMY_INSERT * aRecv)
{
	this->m_RummyDB.ExecQuery("EXEC IGC_SetSaveMuRummyInfo '%s', '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), 0, aRecv->btGameType, aRecv->btSpecialCardCnt);
	this->m_RummyDB.Fetch();
	this->m_RummyDB.Close();

	for ( int i = 0; i < aRecv->btSpecialCardCnt + MURUMMY_NORMAL_CARD_DS; i++ )
	{
		MURUMMY_CARD_INFO_DS * lpCard = &aRecv->stCardInfo[i];

		this->m_RummyDB.ExecQuery("EXEC IGC_SetInsertMuRummy '%s', '%s',%d, %d, %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
			lpCard->btNumber, lpCard->btColor, lpCard->btSlotNum, lpCard->btStatus, lpCard->btSeq);

		this->m_RummyDB.Fetch();
		this->m_RummyDB.Close();
	}
}

// 140020F50
void CDataServerProtocol::GDReqMuRummyScoreUpdate(int aIndex, SDHP_REQ_MURUMMY_SCORE_UPDATE * aRecv)
{
	this->m_RummyDB.ExecQuery("EXEC IGC_SetSaveMuRummyInfo '%s', '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->wScore, aRecv->btGameType, aRecv->btSpecialCardCnt);
	this->m_RummyDB.Fetch();
	this->m_RummyDB.Close();

	int iMaxSeq = (aRecv->btSpecialMode == 1) ? MAX_MURUMMY_CARD_DS : MURUMMY_NORMAL_CARD_DS;
	int iCount = 3 + ((aRecv->btSpecialMode == 1) ? 1 : 0);

	for ( int i = 0; i < iCount; i++ )
	{
		MURUMMY_CARD_UPDATE_DS * lpCard = &aRecv->stCardUpdate[i];

		if ( lpCard->btSeq >= iMaxSeq )
		{
			break;
		}

		this->m_RummyDB.ExecQuery("EXEC IGC_SetUpdateMuRummy  '%s', '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), lpCard->btSlotNum, lpCard->btStatus, lpCard->btSeq);
		this->m_RummyDB.Fetch();
		this->m_RummyDB.Close();
	}
}

// 140021060
void CDataServerProtocol::GDReqMuRummyUpdate(int aIndex, SDHP_REQ_MURUMMY_UPDATE * aRecv)
{
	this->m_RummyDB.ExecQuery("EXEC IGC_SetUpdateMuRummy  '%s', '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->btSlotNum, aRecv->btStatus, aRecv->btSequence);
	this->m_RummyDB.Fetch();
	this->m_RummyDB.Close();
}

// 1400210C0
void CDataServerProtocol::GDReqMuRummyDelete(int aIndex, SDHP_REQ_MURUMMY_DELETE * aRecv)
{
	this->m_RummyDB.ExecQuery("EXEC IGC_SetDeleteMuRummy '%s', '%s'", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName));
	this->m_RummyDB.Fetch();
	this->m_RummyDB.Close();
}

// 140021100
void CDataServerProtocol::GDReqMuRummySlotUpdate(int aIndex, SDHP_REQ_MURUMMY_SLOT_UPDATE * aRecv)
{
	if ( aRecv->stCardUpdate.btSeq == 0xFF || aRecv->stCardUpdate.btSeq >= 8 )
	{
		return;
	}

	this->m_RummyDB.ExecQuery("EXEC IGC_SetUpdateMuRummy  '%s', '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
		aRecv->stCardUpdate.btSlotNum, aRecv->stCardUpdate.btStatus, aRecv->stCardUpdate.btSeq);

	this->m_RummyDB.Fetch();
	this->m_RummyDB.Close();
}

// 140021170
void CDataServerProtocol::GDReqMuRummyInfoUpdate(int aIndex, SDHP_REQ_MURUMMY_INFO_UPDATE * aRecv)
{
	this->m_RummyDB.ExecQuery("EXEC IGC_SetSaveMuRummyInfo '%s', '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->wScore, aRecv->btGameType, aRecv->btSpecialCardCnt);
	this->m_RummyDB.Fetch();
	this->m_RummyDB.Close();

	for ( int i = 0; i < aRecv->btSpecialCardCnt + MURUMMY_NORMAL_CARD_DS && i < MAX_MURUMMY_CARD_DS; i++ )
	{
		MURUMMY_CARD_UPDATE_DS * lpCard = &aRecv->stCardUpdate[i];

		if ( lpCard->btSeq >= aRecv->btSpecialCardCnt + MURUMMY_NORMAL_CARD_DS )
		{
			break;
		}

		this->m_RummyDB.ExecQuery("EXEC IGC_SetUpdateMuRummy  '%s', '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), lpCard->btSlotNum, lpCard->btStatus, lpCard->btSeq);
		this->m_RummyDB.Fetch();
		this->m_RummyDB.Close();
	}
}

// 140021280
void CDataServerProtocol::GDReqMuRummyLog(int aIndex, SDHP_REQ_MURUMMY_LOG * aRecv)
{
	this->m_RummyDB.ExecQuery("EXEC IGC_SetSaveMuRummyLog '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->wScore);
	this->m_RummyDB.Fetch();
	this->m_RummyDB.Close();
}

// 140024830: score of the bomb game (T_BombGameScore); INSERT / UPDATE are left open as in the dump
void CDataServerProtocol::GDReqBombGameScore(int aIndex, SDHP_REQ_BOMB_GAME_SCORE * aRecv)
{
	char szQuery[256];

	sprintf(szQuery, "SELECT mTotalScore FROM T_BombGameScore WHERE Name = '%s'", SQL_ESCAPE(aRecv->szName));

	if ( this->m_RummyDB.ExecQuery("%s", szQuery) != TRUE )
	{
		return;
	}

	if ( this->m_RummyDB.Fetch() == SQL_NO_DATA )
	{
		this->m_RummyDB.Close();
		this->m_RummyDB.ExecQuery("INSERT INTO T_BombGameScore (AccountID, Name, mTotalScore) VALUES ('%s', '%s', %d)", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->dwScore);
	}
	else
	{
		this->m_RummyDB.Close();
		this->m_RummyDB.ExecQuery("UPDATE T_BombGameScore SET mTotalScore = mTotalScore + %d WHERE Name = '%s'", aRecv->dwScore, SQL_ESCAPE(aRecv->szName));
	}
}

//////////////////////////////////////////////////////////////////////
// E9 DailyReward (CQuery [54])
//////////////////////////////////////////////////////////////////////

// 14002C660
void CDataServerProtocol::GDReqDailyRewardLoad(int aIndex, SDHP_REQ_DAILY_REWARD_LOAD * aRecv)
{
	SDHP_ANS_DAILY_REWARD_LOAD pMsg;
	char szQuery[512];

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xE9, 0x00, sizeof(pMsg));

	this->m_DailyRewardDB.ExecQuery("SELECT id, current_month, online_hours, current_day, daily_hours FROM IGC_DailyReward WHERE account_id = '%s'", SQL_ESCAPE(aRecv->szAccountID));
	pMsg.dwUserIndex = aRecv->dwUserIndex;

	if ( this->m_DailyRewardDB.Fetch() == SQL_NO_DATA )
	{
		this->m_DailyRewardDB.Close();
		this->m_DailyRewardDB.ExecQuery("INSERT INTO IGC_DailyReward (account_id, current_month, online_hours, current_day, daily_hours) VALUES ('%s', 0, 0, 0, 0)", SQL_ESCAPE(aRecv->szAccountID));

		memset(pMsg.btData, 0, sizeof(pMsg.btData));

		sprintf(szQuery, "UPDATE IGC_DailyReward SET daily_reward_data = ? WHERE account_id = '%s'", SQL_ESCAPE(aRecv->szAccountID));
		this->m_DailyRewardDB.SetAsBinary(szQuery, pMsg.btData, sizeof(pMsg.btData));

		pMsg.btCurrentMonth = 0;
		pMsg.dwOnlineHours = 0;
		pMsg.btCurrentDay = 0;
		pMsg.dwDailyHours = 0;
	}
	else
	{
		pMsg.btCurrentMonth = this->m_DailyRewardDB.GetAsInteger("current_month");
		pMsg.dwOnlineHours = this->m_DailyRewardDB.GetAsInteger("online_hours");
		pMsg.btCurrentDay = this->m_DailyRewardDB.GetAsInteger("current_day");
		pMsg.dwDailyHours = this->m_DailyRewardDB.GetAsInteger("daily_hours");
		this->m_DailyRewardDB.Close();

		sprintf(szQuery, "SELECT daily_reward_data FROM IGC_DailyReward WHERE account_id = '%s'", SQL_ESCAPE(aRecv->szAccountID));
		this->m_DailyRewardDB.GetAsBinary(szQuery, pMsg.btData, sizeof(pMsg.btData));
	}

	this->m_DailyRewardDB.ExecQuery("EXEC IGC_DailyRewardCheckCharLevel '%s', %d", SQL_ESCAPE(aRecv->szAccountID), aRecv->iCharLevel);

	short sResult = this->m_DailyRewardDB.Fetch();

	if ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		pMsg.btCharLevelCheck = (this->m_DailyRewardDB.GetAsInteger("Result") != 0) ? TRUE : FALSE;
	}
	else
	{
		pMsg.btCharLevelCheck = FALSE;
	}

	this->m_DailyRewardDB.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14002C880
void CDataServerProtocol::GDReqDailyRewardSave(int aIndex, SDHP_REQ_DAILY_REWARD_SAVE * aRecv)
{
	char szQuery[512];

	this->m_DailyRewardDB.ExecQuery("SELECT id FROM IGC_DailyReward WHERE account_id = '%s'", SQL_ESCAPE(aRecv->szAccountID));

	if ( this->m_DailyRewardDB.Fetch() == SQL_NO_DATA )
	{
		this->m_DailyRewardDB.Close();
		this->m_DailyRewardDB.ExecQuery("INSERT INTO IGC_DailyReward (account_id, current_month, online_hours, current_day, daily_hours) VALUES ('%s', 0, 0, 0, 0)", SQL_ESCAPE(aRecv->szAccountID));
	}
	else
	{
		this->m_DailyRewardDB.Close();
	}

	this->m_DailyRewardDB.ExecQuery("UPDATE IGC_DailyReward SET current_month = %d, online_hours = %d, current_day = %d, daily_hours = %d WHERE account_id = '%s'",
		aRecv->btCurrentMonth, aRecv->dwOnlineHours, aRecv->btCurrentDay, aRecv->dwDailyHours, SQL_ESCAPE(aRecv->szAccountID));

	sprintf(szQuery, "UPDATE IGC_DailyReward SET daily_reward_data = ? WHERE account_id = '%s'", SQL_ESCAPE(aRecv->szAccountID));
	this->m_DailyRewardDB.SetAsBinary(szQuery, aRecv->btData, sizeof(aRecv->btData));
}

// 14002C980
void CDataServerProtocol::GDReqDailyRewardLog(int aIndex, SDHP_REQ_DAILY_REWARD_LOG * aRecv)
{
	this->m_DailyRewardDB.ExecQuery("INSERT INTO IGC_DailyRewardLog (account_id, character_name, ip_address, reward_type, reward_level, reward_give_date) VALUES ('%s', '%s', '%s', %d, %d, GETDATE())",
		SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), SQL_ESCAPE(aRecv->szIP), aRecv->btRewardType, aRecv->btRewardLevel);
}

//////////////////////////////////////////////////////////////////////
// EB AbilityCard (CQuery [52])
//////////////////////////////////////////////////////////////////////

// 140029200
void CDataServerProtocol::GDReqAbilityCardLoad(int aIndex, SDHP_REQ_ABILITY_CARD_LOAD * aRecv)
{
	BYTE btBuffer[0x2000];
	memset(btBuffer, 0, sizeof(btBuffer));

	int iSize = sizeof(SDHP_ANS_ABILITY_CARD_LOAD);
	int iCount = 0;

	this->m_AbilityCardDB.ExecQuery("SELECT ItemCode, ItemSerial, ItemLevel, OptionIndex, AddOptionIndex, ItemCount, Pos FROM IGC_AbilityCardInfo WHERE Name = '%s'", SQL_ESCAPE(aRecv->szName));

	short sResult = this->m_AbilityCardDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		ABILITY_CARD_INFO_DS Info;
		memset(&Info, 0, sizeof(Info));

		Info.wItemCode = this->m_AbilityCardDB.GetAsInteger("ItemCode");
		Info.ItemSerial = this->m_AbilityCardDB.GetAsInteger64("ItemSerial");
		Info.btItemLevel = this->m_AbilityCardDB.GetAsInteger("ItemLevel");
		Info.btOptionIndex = this->m_AbilityCardDB.GetAsInteger("OptionIndex");
		Info.btAddOptionIndex = this->m_AbilityCardDB.GetAsInteger("AddOptionIndex");
		Info.wItemCount = this->m_AbilityCardDB.GetAsInteger("ItemCount");
		Info.wPos = this->m_AbilityCardDB.GetAsInteger("Pos");

		memcpy(&btBuffer[iSize], &Info, sizeof(Info));
		iSize += sizeof(Info);
		iCount++;

		if ( iCount >= MAX_ABILITY_CARD_DS )
		{
			break;
		}

		sResult = this->m_AbilityCardDB.Fetch();
	}

	this->m_AbilityCardDB.Close();

	SDHP_ANS_ABILITY_CARD_LOAD * lpMsg = (SDHP_ANS_ABILITY_CARD_LOAD *)btBuffer;
	PHeadSubSetW((LPBYTE)lpMsg, 0xEB, 0x00, iSize);
	memcpy(lpMsg->szName, aRecv->szName, sizeof(lpMsg->szName));
	lpMsg->aIndex = aRecv->aIndex;
	lpMsg->wCount = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

// 140029400: btMode 0 delete, 1 insert / update (statements left open as in the dump)
void CDataServerProtocol::GDReqAbilityCardSave(int aIndex, SDHP_REQ_ABILITY_CARD_SAVE * aRecv)
{
	if ( aRecv->btMode == 0 )
	{
		this->m_AbilityCardDB.ExecQuery("DELETE FROM IGC_AbilityCardInfo WHERE Name = '%s' AND ItemSerial = %I64d", SQL_ESCAPE(aRecv->szName), aRecv->ItemSerial);
	}

	if ( aRecv->btMode != 1 )
	{
		return;
	}

	this->m_AbilityCardDB.ExecQuery("SELECT id FROM IGC_AbilityCardInfo WHERE Name = '%s' AND ItemSerial = %I64d", SQL_ESCAPE(aRecv->szName), aRecv->ItemSerial);

	if ( this->m_AbilityCardDB.Fetch() != SQL_NO_DATA )
	{
		this->m_AbilityCardDB.Close();
		this->m_AbilityCardDB.ExecQuery("UPDATE IGC_AbilityCardInfo SET ItemCode = %d, ItemLevel = %d, OptionIndex = %d, AddOptionIndex = %d, ItemCount = %d, Pos = %d WHERE Name = '%s' AND ItemSerial = %I64d",
			aRecv->wItemCode, aRecv->btItemLevel, aRecv->btOptionIndex, aRecv->btAddOptionIndex, aRecv->wItemCount, aRecv->wPos, SQL_ESCAPE(aRecv->szName), aRecv->ItemSerial);
	}
	else
	{
		this->m_AbilityCardDB.Close();
		this->m_AbilityCardDB.ExecQuery("INSERT INTO IGC_AbilityCardInfo (Name, ItemCode, ItemSerial, ItemLevel, OptionIndex, AddOptionIndex, ItemCount, Pos) VALUES ('%s', %d, %I64d, %d, %d, %d, %d, %d)",
			SQL_ESCAPE(aRecv->szName), aRecv->wItemCode, aRecv->ItemSerial, aRecv->btItemLevel, aRecv->btOptionIndex, aRecv->btAddOptionIndex, aRecv->wItemCount, aRecv->wPos);
	}
}

//////////////////////////////////////////////////////////////////////
// F1 Muun (CQuery [19])
//////////////////////////////////////////////////////////////////////

// 1400203A0
void CDataServerProtocol::GDReqMuunInventoryLoad(int aIndex, SDHP_REQ_MUUN_INVENTORY_LOAD * aRecv)
{
	SDHP_ANS_MUUN_INVENTORY_LOAD pMsg;
	char szName[MAX_ACCOUNT_LEN + 1];
	char szQuery[256];

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0xF1, 0x00, sizeof(pMsg));

	DS2CopyName(szName, aRecv->szName);

	this->m_MuunDB.ExecQuery("SELECT * FROM IGC_Muun_Inventory WHERE Name= '%s'", SQL_ESCAPE(szName));
	pMsg.aIndex = aRecv->aIndex;

	if ( this->m_MuunDB.Fetch() == SQL_NO_DATA )
	{
		this->m_MuunDB.Close();
		this->m_MuunDB.ExecQuery("INSERT INTO IGC_Muun_Inventory (Name) VALUES ('%s')", SQL_ESCAPE(szName));

		memset(pMsg.dbItems, 0xFF, sizeof(pMsg.dbItems));

		sprintf(szQuery, "UPDATE IGC_Muun_Inventory SET Items=? WHERE Name='%s'", SQL_ESCAPE(szName));
		this->m_MuunDB.SetAsBinary(szQuery, pMsg.dbItems, sizeof(pMsg.dbItems));
	}
	else
	{
		this->m_MuunDB.Close();

		sprintf(szQuery, "SELECT Items from IGC_Muun_Inventory WHERE Name= '%s'", SQL_ESCAPE(szName));
		int iLen = this->m_MuunDB.GetAsBinary(szQuery, pMsg.dbItems, sizeof(pMsg.dbItems));

		if ( iLen < 0 )
		{
			return;
		}

		if ( iLen == 0 )
		{
			memset(pMsg.dbItems, 0xFF, sizeof(pMsg.dbItems));
		}
		else if ( iLen < (int)sizeof(pMsg.dbItems) )
		{
			memset(&pMsg.dbItems[iLen], 0xFF, sizeof(pMsg.dbItems) - iLen);
		}
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140020560
void CDataServerProtocol::GDReqMuunInventorySave(int aIndex, SDHP_REQ_MUUN_INVENTORY_SAVE * aRecv)
{
	char szName[MAX_ACCOUNT_LEN + 1];
	char szQuery[256];

	DS2CopyName(szName, aRecv->szName);

	wsprintf(szQuery, "UPDATE IGC_Muun_Inventory SET Items=? WHERE Name='%s'", SQL_ESCAPE(szName));
	this->m_MuunDB.SetAsBinary(szQuery, aRecv->dbInventory, sizeof(aRecv->dbInventory));
}

// 1400205F0
void CDataServerProtocol::GDReqMuunPeriodInfoSelect(int aIndex, SDHP_REQ_MUUN_INFO_LOAD * aRecv)
{
	BYTE btBuffer[0x1000];
	memset(btBuffer, 0, sizeof(btBuffer));

	int iSize = sizeof(SDHP_ANS_MUUN_PERIOD_INFO_SELECT);
	BYTE btCount = 0;
	BYTE btResult;

	WORD aUserIndex = aRecv->aIndex;

	if ( this->m_MuunDB.ExecQuery("EXEC IGC_MuunPeriodSelect '%s'", SQL_ESCAPE(aRecv->szName)) == FALSE )
	{
		btResult = FALSE;
	}
	else
	{
		short sResult = this->m_MuunDB.Fetch();

		if ( sResult == SQL_ERROR )
		{
			btResult = FALSE;
		}
		else
		{
			btResult = TRUE;

			while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
			{
				SDHP_MUUN_PERIOD_INFO Info;
				memset(&Info, 0, sizeof(Info));

				Info.wItemType = this->m_MuunDB.GetAsInteger("ItemType");
				Info.Serial = this->m_MuunDB.GetAsInteger64("Serial");
				Info.lExpireDate = this->m_MuunDB.GetAsInteger64("ExpireDateConvert");

				memcpy(&btBuffer[iSize], &Info, sizeof(Info));
				iSize += sizeof(Info);
				btCount++;

				if ( btCount >= MUUN_INVENTORY_SLOTS_DS )
				{
					break;
				}

				sResult = this->m_MuunDB.Fetch();
			}
		}
	}

	this->m_MuunDB.Close();

	SDHP_ANS_MUUN_PERIOD_INFO_SELECT * lpMsg = (SDHP_ANS_MUUN_PERIOD_INFO_SELECT *)btBuffer;
	PHeadSubSetW((LPBYTE)lpMsg, 0xF1, 0x02, iSize);
	lpMsg->btResult = btResult;
	lpMsg->aIndex = aUserIndex;
	lpMsg->btCount = btCount;

	DataSend(aIndex, btBuffer, iSize);
}

// 140020890
void CDataServerProtocol::GDReqMuunConditionInfoLoad(int aIndex, SDHP_REQ_MUUN_INFO_LOAD * aRecv)
{
	SDHP_ANS_MUUN_CONDITION_INFO_LOAD pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF1, 0x03, sizeof(pMsg));
	pMsg.aIndex = aRecv->aIndex;

	for ( int i = 0; i < MAX_MUUN_CONDITION_DS; i++ )
	{
		pMsg.Info[i].btConditionType = 0xFF;
		pMsg.Info[i].btSlotIndex = 0xFF;
		pMsg.Info[i].wValue = 0;
	}

	this->m_MuunDB.ExecQuery("EXEC IGC_MuunConditionInfoGetLoad '%s'", SQL_ESCAPE(aRecv->szName));

	int iCount = 0;
	short sResult = this->m_MuunDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR && iCount < MAX_MUUN_CONDITION_DS )
	{
		pMsg.Info[iCount].btSlotIndex = this->m_MuunDB.GetAsInteger("SlotIndex");
		pMsg.Info[iCount].btConditionType = this->m_MuunDB.GetAsInteger("ConditionType");
		pMsg.Info[iCount].wValue = this->m_MuunDB.GetAsInteger("Value");
		iCount++;

		sResult = this->m_MuunDB.Fetch();
	}

	this->m_MuunDB.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140020820
void CDataServerProtocol::GDReqMuunConditionInfoSave(int aIndex, SDHP_REQ_MUUN_CONDITION_INFO_SAVE * aRecv)
{
	for ( int i = 0; i < MAX_MUUN_CONDITION_DS; i++ )
	{
		this->m_MuunDB.ExecQuery("EXEC IGC_MuunConditionInfoSetSave '%s', %d, %d, %d", SQL_ESCAPE(aRecv->szName),
			(char)aRecv->Info[i].btSlotIndex, aRecv->Info[i].btConditionType, aRecv->Info[i].wValue);

		this->m_MuunDB.Close();
	}
}

// 1400209A0
void CDataServerProtocol::GDReqMuunConditionInfoDelete(int aIndex, SDHP_REQ_MUUN_INFO_LOAD * aRecv)
{
	this->m_MuunDB.ExecQuery("EXEC IGC_MuunConditionInfoDel '%s'", SQL_ESCAPE(aRecv->szName));
	this->m_MuunDB.Close();
}

// 140020780
void CDataServerProtocol::GDReqMuunPeriodInfoInsert(int aIndex, SDHP_REQ_MUUN_PERIOD_INFO_INSERT * aRecv)
{
	this->m_MuunDB.ExecQuery("EXEC IGC_MuunPeriodInsert '%s', %d, %I64d, %d, %I64d", SQL_ESCAPE(aRecv->szName), aRecv->wItemType, aRecv->Serial, aRecv->dwItemDuration, aRecv->lExpireDate);
	this->m_MuunDB.Close();
}

// 1400207D0
void CDataServerProtocol::GDReqMuunPeriodInfoUpdate(int aIndex, SDHP_REQ_MUUN_PERIOD_INFO_UPDATE * aRecv)
{
	this->m_MuunDB.ExecQuery("EXEC IGC_MuunPeriodUpdate '%s', %d, %I64d, %d", SQL_ESCAPE(aRecv->szName), aRecv->wItemType, aRecv->Serial, aRecv->btUsedInfo);
	this->m_MuunDB.Close();
}

//////////////////////////////////////////////////////////////////////
// F3 Battle Core (CQuery [23] m_BattleCoreDB of DS-A1)
//////////////////////////////////////////////////////////////////////

// 140021900
void CDataServerProtocol::GDReqBattleCoreUserInfo(int aIndex, SDHP_REQ_BATTLECORE_USERINFO * aRecv)
{
	SDHP_ANS_BATTLECORE_USERINFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x01, sizeof(pMsg));
	pMsg.btObserverMode = aRecv->btObserverMode;
	pMsg.iUserIndex = aRecv->iUserIndex;

	if ( this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_AccountUserInfoSelect '%s', '%s', %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->iServerCode, aRecv->IsUnityBattleFieldServer) == FALSE )
	{
		pMsg.btResult = 0;
	}
	else
	{
		short sResult = this->m_BattleCoreDB.Fetch();

		if ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			pMsg.btResult = 1;
			pMsg.btRegisterState = this->m_BattleCoreDB.GetAsInteger("RegisterState");
			pMsg.btRegisterMonth = this->m_BattleCoreDB.GetAsInteger("RegisterMonth");
			pMsg.btRegisterDay = this->m_BattleCoreDB.GetAsInteger("RegisterDay");
		}
		else
		{
			pMsg.btResult = 0;
		}
	}

	this->m_BattleCoreDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 140021A20
void CDataServerProtocol::GDReqBattleCoreRegister(int aIndex, SDHP_REQ_BATTLECORE_REGISTER * aRecv)
{
	SDHP_ANS_BATTLECORE_REGISTER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x02, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;

	if ( this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_AccountUserAdd '%s', '%s', %d, %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
		aRecv->ServerCode, aRecv->btRegisterState, aRecv->btRegisterMonth, aRecv->btRegisterDay) == FALSE )
	{
		pMsg.btResult = 0;
	}
	else
	{
		short sResult = this->m_BattleCoreDB.Fetch();

		if ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			pMsg.btResult = this->m_BattleCoreDB.GetAsInteger("Result");
			pMsg.nLeftSec = this->m_BattleCoreDB.GetAsInteger("Left_Second");
		}
		else
		{
			pMsg.btResult = 0;
		}
	}

	this->m_BattleCoreDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 140021B30
void CDataServerProtocol::GDReqBattleCoreCopy(int aIndex, SDHP_REQ_BATTLECORE_COPY * aRecv)
{
	SDHP_ANS_BATTLECORE_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x03, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;

	BOOL bResult;

	if ( aRecv->btPromotionCode == 0 )
	{
		bResult = this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_AccountUserDataCopy '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->ServerCode);
	}
	else
	{
		bResult = this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_AccountUserDataCopy_Promotion '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->ServerCode);
	}

	if ( bResult == FALSE )
	{
		pMsg.btResult = 0;
	}
	else
	{
		short sResult = this->m_BattleCoreDB.Fetch();

		if ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			pMsg.btResult = 1;
			pMsg.btSubResult = this->m_BattleCoreDB.GetAsInteger(0);
		}
		else
		{
			pMsg.btResult = 0;
		}
	}

	this->m_BattleCoreDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 140021E70
void CDataServerProtocol::GDReqBattleCoreGetReward(int aIndex, SDHP_REQ_BATTLECORE_GET_REWARD * aRecv)
{
	SDHP_ANS_BATTLECORE_GET_REWARD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x06, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.btContentsType = aRecv->btContentsType;

	if ( this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_All_GetAndUpdate_RewardInfo %d, '%s', %d, %d", aRecv->btBattleKind, SQL_ESCAPE(aRecv->szName), aRecv->iServerCode, aRecv->btContentsType) == FALSE )
	{
		pMsg.btReturn = 0;
	}
	else
	{
		short sResult = this->m_BattleCoreDB.Fetch();

		if ( sResult == SQL_NO_DATA || sResult == SQL_ERROR )
		{
			pMsg.btReturn = 0;
		}
		else
		{
			pMsg.btReturn = this->m_BattleCoreDB.GetAsInteger("Result");
			pMsg.btContentsType = this->m_BattleCoreDB.GetAsInteger("ContentsType");

			if ( pMsg.btReturn != 0 )
			{
				pMsg.btCountCCF[0] = this->m_BattleCoreDB.GetAsInteger("CCF_Reward_PreLeague");
				pMsg.btCountCCF[1] = this->m_BattleCoreDB.GetAsInteger("CCF_Reward_SemiLeague");
				pMsg.btCountCCF[2] = this->m_BattleCoreDB.GetAsInteger("CCF_Reward_FinalLeague");
				pMsg.btCountCCF[3] = this->m_BattleCoreDB.GetAsInteger("CCF_Reward_LastWinner");
				pMsg.btCountDSF[0] = this->m_BattleCoreDB.GetAsInteger("DSF_Reward_PreLeague");
				pMsg.btCountDSF[1] = this->m_BattleCoreDB.GetAsInteger("DSF_Reward_SemiLeague");
				pMsg.btCountDSF[2] = this->m_BattleCoreDB.GetAsInteger("DSF_Reward_FinalLeague");
				pMsg.btCountDSF[3] = this->m_BattleCoreDB.GetAsInteger("DSF_Reward_LastWinner");
				pMsg.btCountCC[0] = this->m_BattleCoreDB.GetAsInteger("CC_Reward_General");
				pMsg.btCountCC[1] = this->m_BattleCoreDB.GetAsInteger("CC_Reward_LastWinner");

				char szColumn[32];

				for ( int i = 0; i < 14; i++ )
				{
					sprintf(szColumn, "DSN_Reward_Type_%d", i + 1);
					pMsg.btCountDSN[i] = this->m_BattleCoreDB.GetAsInteger(szColumn);
				}
			}
		}
	}

	this->m_BattleCoreDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 140021D10: the answer is sent only when btCanceled is 1
void CDataServerProtocol::GDReqBattleCoreCancel(int aIndex, SDHP_REQ_BATTLECORE_CANCEL * aRecv)
{
	SDHP_ANS_BATTLECORE_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x07, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;

	if ( this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_CancelToJoin '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->ServerCode) == FALSE )
	{
		pMsg.btResult = 0;
	}
	else
	{
		short sResult = this->m_BattleCoreDB.Fetch();

		if ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			pMsg.btResult = this->m_BattleCoreDB.GetAsInteger(0);
		}
		else
		{
			pMsg.btResult = 0;
		}
	}

	this->m_BattleCoreDB.Close();

	if ( pMsg.btResult == 1 )
	{
		if ( this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_DeleteCharacter '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), aRecv->ServerCode) == FALSE )
		{
			pMsg.btSubResult = 0;
		}
		else
		{
			short sResult = this->m_BattleCoreDB.Fetch();

			if ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
			{
				pMsg.btSubResult = this->m_BattleCoreDB.GetAsInteger(0);
			}
			else
			{
				pMsg.btSubResult = 0;
			}
		}

		this->m_BattleCoreDB.Close();
	}
	else
	{
		pMsg.btSubResult = 0;
	}

	if ( aRecv->btCanceled == 1 )
	{
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

// 1400221A0
void CDataServerProtocol::GDReqBattleCoreSetReward(int aIndex, SDHP_REQ_BATTLECORE_SET_REWARD * aRecv)
{
	SDHP_ANS_BATTLECORE_SET_REWARD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x09, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.btContentsType = aRecv->btContentsType;
	pMsg.btSubContentsType = aRecv->btSubContentsType;
	pMsg.iItemCode = aRecv->iItemCode;
	pMsg.btItemCount = aRecv->btItemCount;

	if ( this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_Set_RewardInfo %d, '%s', '%s', %d, %d, %d, %d, %d, %d", aRecv->btServerKind, SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
		aRecv->sServerCode, aRecv->btContentsType, aRecv->btSubContentsType, aRecv->iItemCode, aRecv->btItemCount, aRecv->btTakeState) == FALSE )
	{
		pMsg.btResult = 0;
	}
	else
	{
		short sResult = this->m_BattleCoreDB.Fetch();

		if ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			pMsg.btResult = this->m_BattleCoreDB.GetAsInteger("Result");
		}
		else
		{
			pMsg.btResult = 0;
		}
	}

	this->m_BattleCoreDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 140021C30
void CDataServerProtocol::GDReqBattleCoreCopyPetItem(SDHP_BATTLECORE_COPY_ITEM * aRecv)
{
	SDHP_BATTLECORE_COPY_ITEM_INFO * lpItem = (SDHP_BATTLECORE_COPY_ITEM_INFO *)((LPBYTE)aRecv + sizeof(SDHP_BATTLECORE_COPY_ITEM));

	for ( int i = 0; i < aRecv->btCount; i++ )
	{
		this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_PetInfoCopy %I64d, %d", lpItem[i].ItemSerial, aRecv->ServerCode);
		this->m_BattleCoreDB.Close();
	}
}

// 140021CA0
void CDataServerProtocol::GDReqBattleCoreCopyJOHItem(SDHP_BATTLECORE_COPY_ITEM * aRecv)
{
	SDHP_BATTLECORE_COPY_ITEM_INFO * lpItem = (SDHP_BATTLECORE_COPY_ITEM_INFO *)((LPBYTE)aRecv + sizeof(SDHP_BATTLECORE_COPY_ITEM));

	for ( int i = 0; i < aRecv->btCount; i++ )
	{
		this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_JewelOfHarmonyCopy %I64d, %d", lpItem[i].ItemSerial, aRecv->ServerCode);
		this->m_BattleCoreDB.Close();
	}
}

//////////////////////////////////////////////////////////////////////
// F4 GremoryCase (CQuery [22])
//////////////////////////////////////////////////////////////////////

// S22 IGC.DataServer_dump.exe sub_140022AE0. Local correction: failed
// execution/fetch/no-row is not result0 success. Preserve original SQL/serial
// semantics and echo existing request account/name in the paired SDK reply suffix.
void CDataServerProtocol::GDReqGremoryCaseAddItem(int aIndex, SDHP_REQ_GREMORY_CASE_ADD * aRecv)
{
	if (aRecv == NULL)
	{
		return;
	}

	SDHP_ANS_GREMORY_CASE_ADD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF4, 0x00, sizeof(pMsg));
	pMsg.aIndex = aRecv->aIndex;
	pMsg.btStorageType = aRecv->btStorageType;
	pMsg.btRewardSource = aRecv->btRewardSource;
	memcpy(pMsg.szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN);

	UINT64 Serial;
	UINT64 ItemSerial = 0;

	if ( aRecv->btItemType == 14 && aRecv->wItemIndex == 15 )	// zen: the serial comes with the packet
	{
		Serial = aRecv->ItemSerial;
	}
	else
	{
		if ( aRecv->btStorageType == 4 && aRecv->ItemSerial != 0 )	// personal store: keeps the item serial
		{
			ItemSerial = aRecv->ItemSerial;
		}

		Serial = g_GremoryCaseSerial.GenerateSerial();
	}

	BOOL bExecuted = this->m_GremoryCaseDB.ExecQuery("EXEC IGC_GremoryCaseInsert %d, %d, '%s','%s', %d,%d,%d,%d,%d,%d,%d,%d,%d,%d, %d, %d,%d,%d,%d,%d,%d, %d,%d,%d, %llu, %u,%u, %llu,%llu,%llu, %llu",
		aRecv->btStorageType, aRecv->btRewardSource, SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
		aRecv->btItemType, aRecv->wItemIndex, aRecv->btLevel, aRecv->btDurability, aRecv->btSkill, aRecv->btLuck, aRecv->btOption,
		aRecv->btSetOption, aRecv->btExcOption, aRecv->btJOHOption, aRecv->wNewOption,
		aRecv->btBonusSocketOption, aRecv->btSocketOption[0], aRecv->btSocketOption[1], aRecv->btSocketOption[2], aRecv->btSocketOption[3], aRecv->btSocketOption[4],
		aRecv->btOptSlot[0], aRecv->btOptSlot[1], aRecv->btOptSlot[2],
		Serial, aRecv->dwRecvExpirePeriod, aRecv->dwItemExpirePeriod, aRecv->lRecvDate, aRecv->lRecvExpireDate, aRecv->lItemExpireDate, ItemSerial);

	pMsg.btResult = 1;

	if (bExecuted != FALSE)
	{
		SQLRETURN sqlResult = this->m_GremoryCaseDB.Fetch();

		if (sqlResult == SQL_SUCCESS || sqlResult == SQL_SUCCESS_WITH_INFO)
		{
			pMsg.btResult = this->m_GremoryCaseDB.GetAsInteger(0);
		}
	}

	this->m_GremoryCaseDB.Close();

	pMsg.btItemType = aRecv->btItemType;
	pMsg.wItemIndex = aRecv->wItemIndex;
	pMsg.btLevel = aRecv->btLevel;
	pMsg.btDurability = aRecv->btDurability;
	pMsg.btSkill = aRecv->btSkill;
	pMsg.btLuck = aRecv->btLuck;
	pMsg.btOption = aRecv->btOption;
	pMsg.btSetOption = aRecv->btSetOption;
	pMsg.btExcOption = aRecv->btExcOption;
	pMsg.btJOHOption = aRecv->btJOHOption;
	pMsg.wNewOption = aRecv->wNewOption;
	pMsg.btBonusSocketOption = aRecv->btBonusSocketOption;
	memcpy(pMsg.btSocketOption, aRecv->btSocketOption, sizeof(pMsg.btSocketOption));
	memcpy(pMsg.btOptSlot, aRecv->btOptSlot, sizeof(pMsg.btOptSlot));
	pMsg.dwSerial = (DWORD)Serial;
	pMsg.lRecvDate = aRecv->lRecvDate;
	pMsg.lRecvExpireDate = aRecv->lRecvExpireDate;
	pMsg.lItemExpireDate = aRecv->lItemExpireDate;
	pMsg.ItemSerial = ItemSerial;

	if ( aRecv->aIndex != 0xFFFF )
	{
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

// 140022E10 (01 expire), 140022F50 (02 receive), 140023090 (04 delete when the storage is full)
void CDataServerProtocol::GDReqGremoryCaseUseItem(int aIndex, SDHP_REQ_GREMORY_CASE_USE * aRecv, BYTE btSub)
{
	SDHP_ANS_GREMORY_CASE_USE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	if ( btSub == 0x02 )
	{
		this->m_GremoryCaseDB.ExecQuery("EXEC IGC_GremoryCaseItemRecv %d, '%s','%s', %d,%d,%d, %u,%u, %d", aRecv->btStorageType, SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
			aRecv->btItemType, aRecv->wItemIndex, aRecv->btLevel, (DWORD)aRecv->Serial, (DWORD)aRecv->lRecvDate, aRecv->btUsedInfo);
	}
	else
	{
		this->m_GremoryCaseDB.ExecQuery("EXEC IGC_GremoryCaseDelete %d, '%s','%s', %d,%d,%d, %u,%u, %d", aRecv->btStorageType, SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName),
			aRecv->btItemType, aRecv->wItemIndex, aRecv->btLevel, (DWORD)aRecv->Serial, (DWORD)aRecv->lRecvDate, aRecv->btUsedInfo);
	}

	if ( this->m_GremoryCaseDB.Fetch() == SQL_NO_DATA )
	{
		pMsg.btResult = 0;
	}
	else
	{
		pMsg.btResult = this->m_GremoryCaseDB.GetAsInteger(0);
	}

	this->m_GremoryCaseDB.Close();

	PHeadSubSetB((LPBYTE)&pMsg, 0xF4, btSub, sizeof(pMsg));
	pMsg.aIndex = aRecv->aIndex;
	pMsg.btItemType = aRecv->btItemType;
	pMsg.wItemIndex = aRecv->wItemIndex;
	pMsg.btLevel = aRecv->btLevel;
	pMsg.Serial = aRecv->Serial;
	pMsg.lRecvDate = aRecv->lRecvDate;
	pMsg.ItemSerial = aRecv->ItemSerial;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// Rows of IGC_GremoryCaseSelect (part of 1400231D0)
static void DS2ReadGremoryCaseItem(CQuery & Query, GREMORY_CASE_ITEM_DS * lpItem, bool bItemSerial)
{
	lpItem->btStorageType = Query.GetAsInteger("GCType");
	lpItem->btRewardSource = Query.GetAsInteger("GiveType");
	lpItem->btItemType = Query.GetAsInteger("ItemType");
	lpItem->wItemIndex = Query.GetAsInteger("ItemIndex");
	lpItem->btLevel = Query.GetAsInteger("Level");
	lpItem->btDurability = Query.GetAsInteger("ItemDur");
	lpItem->btSkill = Query.GetAsInteger("Skill");
	lpItem->btLuck = Query.GetAsInteger("Luck");
	lpItem->btOption = Query.GetAsInteger("Opt");
	lpItem->btSetOption = Query.GetAsInteger("SetOpt");
	lpItem->btExcOption = Query.GetAsInteger("ItemOptionEx");
	lpItem->btJOHOption = Query.GetAsInteger("ItemJOHOption");
	lpItem->wNewOption = Query.GetAsInteger("NewOpt");
	lpItem->btBonusSocketOption = Query.GetAsInteger("BonusSocketOpt");
	lpItem->btSocketOption[0] = Query.GetAsInteger("SocketOpt1");
	lpItem->btSocketOption[1] = Query.GetAsInteger("SocketOpt2");
	lpItem->btSocketOption[2] = Query.GetAsInteger("SocketOpt3");
	lpItem->btSocketOption[3] = Query.GetAsInteger("SocketOpt4");
	lpItem->btSocketOption[4] = Query.GetAsInteger("SocketOpt5");
	lpItem->btOptSlot[0] = Query.GetAsInteger("OptSlot1");
	lpItem->btOptSlot[1] = Query.GetAsInteger("OptSlot2");
	lpItem->btOptSlot[2] = Query.GetAsInteger("OptSlot3");
	lpItem->dwSerial = Query.GetAsInteger("Serial");
	lpItem->lRecvDate = Query.GetAsInteger64("RecvDateConvert");
	lpItem->lRecvExpireDate = Query.GetAsInteger64("RecvExpireDateConvert");
	lpItem->lItemExpireDate = Query.GetAsInteger64("ItemExpireDateConvert");

	if ( bItemSerial == true )
	{
		lpItem->ItemSerial = Query.GetAsInteger64("ItemSerial");
	}
}

// 1400231D0: storages 1 (account), 2 (character) and 4 (personal store)
void CDataServerProtocol::GDReqGremoryCaseItemList(int aIndex, SDHP_REQ_GREMORY_CASE_LIST * aRecv)
{
	static const struct
	{
		int iStorage;
		int iLimit;
	} Storage[] =
	{
		{ 1, GREMORY_CASE_LIST_LIMIT_ACCOUNT },
		{ 2, GREMORY_CASE_LIST_LIMIT_CHARACTER },
		{ 4, GREMORY_CASE_LIST_LIMIT_PSTORE },
	};

	const int iMaxItems = GREMORY_CASE_LIST_LIMIT_ACCOUNT + GREMORY_CASE_LIST_LIMIT_CHARACTER + GREMORY_CASE_LIST_LIMIT_PSTORE;

	std::vector<BYTE> vBuffer(sizeof(SDHP_ANS_GREMORY_CASE_LIST) + iMaxItems * sizeof(GREMORY_CASE_ITEM_DS), 0);
	GREMORY_CASE_ITEM_DS * lpItems = (GREMORY_CASE_ITEM_DS *)&vBuffer[sizeof(SDHP_ANS_GREMORY_CASE_LIST)];

	WORD wCount = 0;

	for ( int i = 0; i < _countof(Storage); i++ )
	{
		this->m_GremoryCaseDB.ExecQuery("EXEC IGC_GremoryCaseChkLimitedCnt '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), Storage[i].iStorage);
		this->m_GremoryCaseDB.Close();
	}

	for ( int i = 0; i < _countof(Storage); i++ )
	{
		this->m_GremoryCaseDB.ExecQuery("EXEC IGC_GremoryCaseSelect '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName), Storage[i].iStorage);

		int iRows = 0;
		short sResult = this->m_GremoryCaseDB.Fetch();

		while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			iRows++;

			if ( iRows > Storage[i].iLimit )
			{
				break;
			}

			DS2ReadGremoryCaseItem(this->m_GremoryCaseDB, &lpItems[wCount], Storage[i].iStorage == 4);
			wCount++;

			sResult = this->m_GremoryCaseDB.Fetch();
		}

		this->m_GremoryCaseDB.Close();
	}

	int iSize = sizeof(SDHP_ANS_GREMORY_CASE_LIST) + wCount * sizeof(GREMORY_CASE_ITEM_DS);

	SDHP_ANS_GREMORY_CASE_LIST * lpMsg = (SDHP_ANS_GREMORY_CASE_LIST *)&vBuffer[0];
	PHeadSubSetW((LPBYTE)lpMsg, 0xF4, 0x10, iSize);
	lpMsg->btResult = 1;
	lpMsg->aIndex = aRecv->aIndex;
	lpMsg->wCount = wCount;

	DataSend(aIndex, &vBuffer[0], iSize);
}

//////////////////////////////////////////////////////////////////////
// F6 MuQuest / GuideQuest (CQuery [12])
//////////////////////////////////////////////////////////////////////

// 140025AD0
void CDataServerProtocol::GDReqMuQuestInfoLoad(int aIndex, SDHP_REQ_QUEST_INFO_LOAD * aRecv)
{
	BYTE btBuffer[0x4000];
	char szQuery[1024];

	memset(btBuffer, 0, sizeof(btBuffer));

	int iSize = sizeof(SDHP_ANS_QUEST_INFO_LOAD);
	int iCount = 0;

	sprintf(szQuery, "EXEC IGC_LoadMuQuestInfo %d", aRecv->iCharacterId);

	if ( this->m_QuestExpDB.ExecQuery("%s", szQuery) == TRUE )
	{
		short sResult = this->m_QuestExpDB.Fetch();

		while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			MU_QUEST_INFO_DS Info;
			memset(&Info, 0, sizeof(Info));

			Info.wQuestId = this->m_QuestExpDB.GetAsInteger("quest_id");
			Info.btState = this->m_QuestExpDB.GetAsInteger("state");
			Info.wObjective = this->m_QuestExpDB.GetAsInteger("objective");
			Info.lDate = this->m_QuestExpDB.GetAsInteger64("date");

			memcpy(&btBuffer[iSize], &Info, sizeof(Info));
			iSize += sizeof(Info);
			iCount++;

			if ( iCount >= MAX_QUEST_INFO_DS )
			{
				break;
			}

			sResult = this->m_QuestExpDB.Fetch();
		}
	}

	this->m_QuestExpDB.Close();

	SDHP_ANS_QUEST_INFO_LOAD * lpMsg = (SDHP_ANS_QUEST_INFO_LOAD *)btBuffer;
	PHeadSubSetW((LPBYTE)lpMsg, 0xF6, 0x00, iSize);
	lpMsg->iUserIndex = aRecv->iUserIndex;
	lpMsg->iCharacterId = aRecv->iCharacterId;
	lpMsg->iCount = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

// 140025C80
void CDataServerProtocol::GDReqMuQuestInfoSave(int aIndex, SDHP_REQ_QUEST_INFO_SAVE * aRecv)
{
	MU_QUEST_INFO_DS * lpInfo = (MU_QUEST_INFO_DS *)((LPBYTE)aRecv + sizeof(SDHP_REQ_QUEST_INFO_SAVE));

	for ( int i = 0; i < aRecv->iCount; i++ )
	{
		this->m_QuestExpDB.ExecQuery("EXEC IGC_SaveMuQuestInfo %d, %d, %d, %d, %I64d", aRecv->iCharacterId, lpInfo[i].wQuestId, lpInfo[i].btState, lpInfo[i].wObjective, lpInfo[i].lDate);
		this->m_QuestExpDB.Close();
	}
}

// 140025D00
void CDataServerProtocol::GDReqMuQuestInfoDelete(int aIndex, SDHP_REQ_QUEST_INFO_DELETE * aRecv)
{
	this->m_QuestExpDB.ExecQuery("EXEC IGC_DeleteMuQuestInfo %d, %d", aRecv->iCharacterId, aRecv->wQuestId);
	this->m_QuestExpDB.Close();
}

// 140025D30
void CDataServerProtocol::GDReqGuideQuestInfoLoad(int aIndex, SDHP_REQ_QUEST_INFO_LOAD * aRecv)
{
	std::vector<BYTE> vBuffer(sizeof(SDHP_ANS_QUEST_INFO_LOAD) + MAX_QUEST_INFO_DS * sizeof(GUIDE_QUEST_INFO_DS), 0);
	char szQuery[1024];

	int iSize = sizeof(SDHP_ANS_QUEST_INFO_LOAD);
	int iCount = 0;

	sprintf(szQuery, "EXEC IGC_LoadGuideQuestInfo %d", aRecv->iCharacterId);

	if ( this->m_QuestExpDB.ExecQuery("%s", szQuery) == TRUE )
	{
		short sResult = this->m_QuestExpDB.Fetch();

		while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			GUIDE_QUEST_INFO_DS Info;
			memset(&Info, 0, sizeof(Info));

			Info.wQuestId = this->m_QuestExpDB.GetAsInteger("quest_id");
			Info.dwCount = this->m_QuestExpDB.GetAsInteger("count");
			Info.btState = this->m_QuestExpDB.GetAsInteger("state");
			Info.lDate = this->m_QuestExpDB.GetAsInteger64("date");

			memcpy(&vBuffer[iSize], &Info, sizeof(Info));
			iSize += sizeof(Info);
			iCount++;

			if ( iCount >= MAX_QUEST_INFO_DS )
			{
				break;
			}

			sResult = this->m_QuestExpDB.Fetch();
		}
	}

	this->m_QuestExpDB.Close();

	SDHP_ANS_QUEST_INFO_LOAD * lpMsg = (SDHP_ANS_QUEST_INFO_LOAD *)&vBuffer[0];
	PHeadSubSetW((LPBYTE)lpMsg, 0xF6, 0x10, iSize);
	lpMsg->iUserIndex = aRecv->iUserIndex;
	lpMsg->iCharacterId = aRecv->iCharacterId;
	lpMsg->iCount = iCount;

	DataSend(aIndex, &vBuffer[0], iSize);
}

// 140025EF0
void CDataServerProtocol::GDReqGuideQuestInfoSave(int aIndex, SDHP_REQ_QUEST_INFO_SAVE * aRecv)
{
	GUIDE_QUEST_INFO_DS * lpInfo = (GUIDE_QUEST_INFO_DS *)((LPBYTE)aRecv + sizeof(SDHP_REQ_QUEST_INFO_SAVE));

	for ( int i = 0; i < aRecv->iCount; i++ )
	{
		this->m_QuestExpDB.ExecQuery("EXEC IGC_SaveGuideQuestInfo %d, %d, %d, %d, %I64d", aRecv->iCharacterId, lpInfo[i].wQuestId, lpInfo[i].dwCount, lpInfo[i].btState, lpInfo[i].lDate);
		this->m_QuestExpDB.Close();
	}
}

// 140025F70
void CDataServerProtocol::GDReqGuideQuestInfoDelete(int aIndex, SDHP_REQ_QUEST_INFO_DELETE * aRecv)
{
	this->m_QuestExpDB.ExecQuery("EXEC IGC_DeleteGuideQuestInfo %d, %d", aRecv->iCharacterId, aRecv->wQuestId);
	this->m_QuestExpDB.Close();
}

//////////////////////////////////////////////////////////////////////
// F8 Arca Battle / Acheron Guardian (CQuery [11])
//////////////////////////////////////////////////////////////////////

// 14001D990
void CDataServerProtocol::GDReqArcaBattleGuildJoin(int aIndex, SDHP_REQ_ARCA_GUILD_JOIN * aRecv)
{
	SDHP_ANS_ARCA_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x31, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleGuildInsert '%s', '%s', %d", SQL_ESCAPE(aRecv->szGuildName), SQL_ESCAPE(aRecv->szName), aRecv->dwGuild);
	this->m_ArcaDB.Fetch();

	pMsg.btResult = this->m_ArcaDB.GetResult(0);
	pMsg.wNumber = aRecv->wNumber;

	this->m_ArcaDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001DA40
void CDataServerProtocol::GDReqArcaBattleGuildMemberJoin(int aIndex, SDHP_REQ_ARCA_GUILD_JOIN * aRecv)
{
	SDHP_ANS_ARCA_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x33, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleGuildMemberInsert '%s', '%s', %d", SQL_ESCAPE(aRecv->szGuildName), SQL_ESCAPE(aRecv->szName), aRecv->dwGuild);
	this->m_ArcaDB.Fetch();

	pMsg.btResult = this->m_ArcaDB.GetResult(0);
	pMsg.wNumber = aRecv->wNumber;

	this->m_ArcaDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001DAF0
void CDataServerProtocol::GDReqArcaBattleEnter(int aIndex, SDHP_REQ_ARCA_ENTER * aRecv)
{
	SDHP_ANS_ARCA_ENTER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x35, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMemberSelect '%s'", SQL_ESCAPE(aRecv->szCharName));
	this->m_ArcaDB.Fetch();

	pMsg.btResult = this->m_ArcaDB.GetResult(0);
	pMsg.wNumber = aRecv->wNumber;
	pMsg.btEnterSeq = aRecv->btEnterSeq;

	this->m_ArcaDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001DBA0
void CDataServerProtocol::GDReqArcaBattleWinGuildInfoInsert(int aIndex, SDHP_REQ_ARCA_WIN_GUILD_INSERT * aRecv)
{
	SDHP_ANS_ARCA_WIN_GUILD_INFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x3A, sizeof(pMsg));

	for ( int i = 0; i < aRecv->btGuildCnt; i++ )
	{
		this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleWinGuildInsert '%s', %d, %d, %d, %I64d", SQL_ESCAPE(aRecv->stInfo[i].szGuildName), aRecv->stInfo[i].dwGuild,
			aRecv->stInfo[i].wOccupyObelisk, aRecv->stInfo[i].wObeliskGroup, (INT64)0);

		this->m_ArcaDB.Fetch();
		this->m_ArcaDB.Close();
	}

	for ( int i = 0; i < aRecv->btGuildCnt && i < MAX_ARCA_WIN_GUILD_DS; i++ )
	{
		pMsg.stInfo[i].dwGuild = aRecv->stInfo[i].dwGuild;
		pMsg.stInfo[i].wObeliskGroup = aRecv->stInfo[i].wObeliskGroup;
		pMsg.stInfo[i].wOccupyObelisk = aRecv->stInfo[i].wOccupyObelisk;
		memcpy(pMsg.stInfo[i].szGuildName, aRecv->stInfo[i].szGuildName, MAX_GUILD_LEN + 1);
	}

	pMsg.btGuildCnt = aRecv->btGuildCnt;

	DS2SendToMapSvrGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), aRecv->wMapSvrNum);
}

// 14001DD80
void CDataServerProtocol::GDReqArcaBattleWinGuildInfo(int aIndex)
{
	SDHP_ANS_ARCA_WIN_GUILD_INFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x3A, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleWinGuildSelect");

	short sResult = this->m_ArcaDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		ARCA_WIN_GUILD_INFO_DS * lpInfo = &pMsg.stInfo[pMsg.btGuildCnt];

		this->m_ArcaDB.GetAsString("G_Name", lpInfo->szGuildName, MAX_GUILD_LEN + 1);
		lpInfo->dwGuild = this->m_ArcaDB.GetAsInteger("G_Number");
		lpInfo->wOccupyObelisk = this->m_ArcaDB.GetAsInteger("OuccupyObelisk");
		lpInfo->wObeliskGroup = this->m_ArcaDB.GetAsInteger("ObeliskGroup");
		pMsg.btGuildCnt++;

		if ( pMsg.btGuildCnt >= MAX_ARCA_WIN_GUILD_DS )
		{
			break;
		}

		sResult = this->m_ArcaDB.Fetch();
	}

	this->m_ArcaDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001DF30
void CDataServerProtocol::GDReqDeleteArcaBattleInfo(int aIndex)
{
	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleInfoDelete");
	this->m_ArcaDB.Fetch();
	this->m_ArcaDB.Close();
}

// 14001DF70
void CDataServerProtocol::GDReqArcaBattleProcMultiCast(int aIndex, SDHP_REQ_ARCA_MAPSVR * aRecv)
{
	SDHP_ANS_ARCA_PROC_STATE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x40, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleProcInsert %d", aRecv->btValue);
	this->m_ArcaDB.Fetch();
	this->m_ArcaDB.Close();

	pMsg.btValue = aRecv->btValue;

	DS2SendToMapSvrGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), aRecv->wMapSvrNum);
}

// 14001E050
void CDataServerProtocol::GDReqArcaBattleProcState(int aIndex)
{
	SDHP_ANS_ARCA_PROC_STATE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x40, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleProcSelect");
	this->m_ArcaDB.Fetch();

	pMsg.btValue = this->m_ArcaDB.GetResult(0);
	this->m_ArcaDB.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001E0D0
void CDataServerProtocol::GDReqArcaBattleJoinMemberUnder(int aIndex, SDHP_REQ_ARCA_MAPSVR * aRecv)
{
	SDHP_ANS_ARCA_JOIN_MEMBER_UNDER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x42, sizeof(pMsg));
	pMsg.btGuildCnt = 0;

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleGuildNamesSelect");

	int iGuildNamesCnt = 0;
	short sResult = this->m_ArcaDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		this->m_ArcaDB.GetAsString("G_Name", pMsg.stInfo[iGuildNamesCnt].szGuildName, MAX_GUILD_LEN + 1);
		iGuildNamesCnt++;

		if ( iGuildNamesCnt >= MAX_ARCA_GUILD_NAMES_DS )
		{
			break;
		}

		sResult = this->m_ArcaDB.Fetch();
	}

	this->m_ArcaDB.Close();

	for ( int i = 0; i < iGuildNamesCnt; i++ )
	{
		this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMemberUnderSelect '%s'", SQL_ESCAPE(pMsg.stInfo[i].szGuildName));
		this->m_ArcaDB.Fetch();
		pMsg.stInfo[i].btGuildMemberCnt = this->m_ArcaDB.GetResult(0);
		this->m_ArcaDB.Close();
	}

	pMsg.btGuildCnt = iGuildNamesCnt;

	DS2SendToMapSvrGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), aRecv->wMapSvrNum);
}

// 14001E2A0
void CDataServerProtocol::GDReqArcaBattleJoinMemberUnderReq(int aIndex, SDHP_REQ_ARCA_JOIN_CANCEL * aRecv)
{
	SDHP_ANS_ARCA_JOIN_CANCEL pMsg;
	char szGuildNames[MAX_ARCA_GUILD_NAMES_DS][MAX_GUILD_LEN + 1];

	memset(&pMsg, 0, sizeof(pMsg));
	memset(szGuildNames, 0, sizeof(szGuildNames));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x44, sizeof(pMsg));
	pMsg.btGuildCnt = 0;

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleGuildNamesSelect");

	int iGuildNamesCnt = 0;
	short sResult = this->m_ArcaDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		this->m_ArcaDB.GetAsString("G_Name", szGuildNames[iGuildNamesCnt], MAX_GUILD_LEN + 1);
		iGuildNamesCnt++;

		if ( iGuildNamesCnt >= MAX_ARCA_GUILD_NAMES_DS )
		{
			break;
		}

		sResult = this->m_ArcaDB.Fetch();
	}

	this->m_ArcaDB.Close();

	for ( int i = 0; i < iGuildNamesCnt; i++ )
	{
		this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMinGuildSelect '%s', %d", SQL_ESCAPE(szGuildNames[i]), aRecv->btMinGuildMemNum);
		this->m_ArcaDB.Fetch();

		if ( this->m_ArcaDB.GetResult(0) < 0 )
		{
			memcpy(pMsg.szGuildNames[pMsg.btGuildCnt], szGuildNames[i], MAX_GUILD_LEN + 1);
			pMsg.btGuildCnt++;
		}

		this->m_ArcaDB.Close();
	}

	for ( int i = 0; i < pMsg.btGuildCnt; i++ )
	{
		this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMinGuildDelete '%s'", SQL_ESCAPE(pMsg.szGuildNames[i]));
		this->m_ArcaDB.Fetch();
		this->m_ArcaDB.Close();
	}

	DS2SendToMapSvrGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), aRecv->wMapSvrNum);
}

// 14001E4B0
void CDataServerProtocol::GDReqArcaBattleRegisteredMemberCnt(int aIndex, SDHP_REQ_ARCA_REG_MEMBER_CNT * aRecv)
{
	SDHP_ANS_ARCA_REG_MEMBER_CNT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x46, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleGuildMemberSelect %d", aRecv->iGuildNumber);
	this->m_ArcaDB.Fetch();

	pMsg.btRegMemCnt = this->m_ArcaDB.GetResult(0);
	pMsg.wNumber = aRecv->iIndex;

	this->m_ArcaDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001E540
void CDataServerProtocol::GDReqRemoveAllGuildBuffMultiCast(int aIndex, SDHP_REQ_ARCA_MAPSVR * aRecv)
{
	PBMSG_HEAD2 pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x48, sizeof(pMsg));

	DS2SendToMapSvrGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), aRecv->wMapSvrNum);
}

// 14001E5E0
void CDataServerProtocol::GDReqArcaBattleMarkCnt(int aIndex, SDHP_REQ_ARCA_GUILD_NUMBER * aRecv)
{
	SDHP_ANS_ARCA_MARK_CNT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x4E, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMarkCntSelect %d", aRecv->dwGuildNum);
	this->m_ArcaDB.Fetch();

	int iResult = this->m_ArcaDB.GetResult(0);

	if ( iResult < 0 )
	{
		pMsg.dwMarkCnt = 0;
		pMsg.btResult = 1;
	}
	else
	{
		pMsg.dwMarkCnt = iResult;
		pMsg.btResult = 0;
	}

	pMsg.wNumber = aRecv->wNumber;
	this->m_ArcaDB.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001E6A0: in S22 the answer is sent only when the insert returns no row (error)
void CDataServerProtocol::GDReqArcaBattleMarkReg(int aIndex, SDHP_REQ_ARCA_MARK_REG * aRecv)
{
	SDHP_ANS_ARCA_MARK_REG pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x50, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMarkInsert '%s', %d, '%s', %I64d", SQL_ESCAPE(aRecv->szGuildName), aRecv->dwGuildNum, SQL_ESCAPE(aRecv->szGuildMaster), (INT64)aRecv->dwMarkCnt);

	short sResult = this->m_ArcaDB.Fetch();

	if ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		this->m_ArcaDB.Close();
		return;
	}

	this->m_ArcaDB.Close();

	g_Log.Add(LOG_MAIN, "[ArcaBattle] Error GDReqArcaBattleMarkReg() GuildName[%s] GuildNum[%d] GuildMaster[%s] MarkCnt[%d]",
		aRecv->szGuildName, aRecv->dwGuildNum, aRecv->szGuildMaster, aRecv->dwMarkCnt);

	pMsg.wNumber = aRecv->wNumber;
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001E790
void CDataServerProtocol::GDReqArcaBattleMarkRank(int aIndex, SDHP_REQ_ARCA_GUILD_NUMBER * aRecv)
{
	SDHP_ANS_ARCA_MARK_RANK pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x52, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleTopRankSelect");
	pMsg.btGuildCnt = 0;

	short sResult = this->m_ArcaDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		ARCA_MARK_TOP_RANK_DS * lpRank = &pMsg.stTopRank[pMsg.btGuildCnt];

		lpRank->btRank = pMsg.btGuildCnt + 1;
		this->m_ArcaDB.GetAsString("G_Name", lpRank->szGuildName, MAX_GUILD_LEN + 1);
		lpRank->dwMarkCnt = this->m_ArcaDB.GetAsInteger("MarkCnt");
		pMsg.btGuildCnt++;

		if ( pMsg.btGuildCnt >= MAX_ARCA_GUILD_NAMES_DS )
		{
			break;
		}

		sResult = this->m_ArcaDB.Fetch();
	}

	this->m_ArcaDB.Close();
	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMarkRankSelect %d", aRecv->dwGuildNum);
	this->m_ArcaDB.Fetch();

	int iResult = this->m_ArcaDB.GetResult(0);

	if ( iResult == 0 || pMsg.btGuildCnt == 0 )
	{
		pMsg.btRank = 0;
		pMsg.dwMarkCnt = 0;
		pMsg.btGuildCnt = 0;
	}
	else
	{
		pMsg.btRank = iResult;
		pMsg.dwMarkCnt = this->m_ArcaDB.GetResult(1);
	}

	pMsg.wNumber = aRecv->wNumber;
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	this->m_ArcaDB.Close();
}

// 14001E960
void CDataServerProtocol::GDReqArcaBattleMarkRegDel(int aIndex, SDHP_REQ_ARCA_GUILD_NUMBER * aRecv)
{
	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMarkRegDel %d", aRecv->dwGuildNum);
	this->m_ArcaDB.Fetch();
	this->m_ArcaDB.Close();
}

// 14001E9A0
void CDataServerProtocol::GDReqArcaBattleIsTopRank(int aIndex, SDHP_REQ_ARCA_GUILD_NUMBER * aRecv)
{
	SDHP_ANS_ARCA_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x2B, sizeof(pMsg));

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleMarkRankSelect %d", aRecv->dwGuildNum);
	this->m_ArcaDB.Fetch();

	int iRank = this->m_ArcaDB.GetResult(0);
	pMsg.btResult = ((unsigned int)(iRank - 1) <= 5) ? 0 : 6;

	this->m_ArcaDB.Close();
	pMsg.wNumber = aRecv->wNumber;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14001EA60
void CDataServerProtocol::GDReqArcaBattleMarkRegAllDel(int aIndex)
{
	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleGuildMarkInfoAllDel");
	this->m_ArcaDB.Fetch();
	this->m_ArcaDB.Close();
}

// 14001EAA0: C2:F8:FB -> C2:F8:FC
void CDataServerProtocol::GDReqArcaBattleAllGuildMarkCnt(int aIndex)
{
	BYTE btBuffer[0x1000];
	ARCA_GUILD_MARK_DS GuildMark[MAX_ARCA_ALL_GUILD_MARK_DS];

	memset(btBuffer, 0, sizeof(btBuffer));
	memset(GuildMark, 0, sizeof(GuildMark));

	int iCount = 0;

	this->m_ArcaDB.ExecQuery("EXEC IGC_ArcaBattleAllMarkCntSelect");

	short sResult = this->m_ArcaDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		this->m_ArcaDB.GetAsString("G_Name", GuildMark[iCount].szGuildName, MAX_GUILD_LEN + 1);
		GuildMark[iCount].dwMarkCnt = this->m_ArcaDB.GetAsInteger("MarkCnt");
		iCount++;

		if ( iCount >= MAX_ARCA_ALL_GUILD_MARK_DS )
		{
			break;
		}

		sResult = this->m_ArcaDB.Fetch();
	}

	this->m_ArcaDB.Close();

	int iSize = sizeof(SDHP_ANS_ARCA_ALL_GUILD_MARK_CNT) + iCount * sizeof(ARCA_GUILD_MARK_DS);
	memcpy(&btBuffer[sizeof(SDHP_ANS_ARCA_ALL_GUILD_MARK_CNT)], GuildMark, iCount * sizeof(ARCA_GUILD_MARK_DS));

	SDHP_ANS_ARCA_ALL_GUILD_MARK_CNT * lpMsg = (SDHP_ANS_ARCA_ALL_GUILD_MARK_CNT *)btBuffer;
	PHeadSubSetW((LPBYTE)lpMsg, 0xF8, 0xFC, iSize);
	lpMsg->wGuildCnt = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

// 14001EC30 (statement left open as in the dump)
void CDataServerProtocol::GDReqArcaBattleMarkRegSet(int aIndex, SDHP_REQ_ARCA_MARK_REG_SET * aRecv)
{
	this->m_ArcaDB.ExecQuery("UPDATE IGC_ARCA_BATTLE_GUILDMARK_REG SET MarkCnt = %d WHERE G_Number = %d", aRecv->dwMarkCnt, aRecv->dwGuildNum);
}

// 14001EC50
void CDataServerProtocol::GDReqArcaBattleGuildRegInit(int aIndex)
{
	this->m_ArcaDB.ExecQuery("DELETE IGC_ARCA_BATTLE_MEMBER");
	this->m_ArcaDB.ExecQuery("DELETE IGC_ARCA_BATTLE_GUILD");
	this->m_ArcaDB.ExecQuery("DELETE IGC_ARCA_BATTLE_GUILDMARK_REG");
}

// 140021490: C1:F8:F0 -> C1:F8:F1 to the map server group
void CDataServerProtocol::GDReqAcheronGuardianProcMultiCast(int aIndex, SDHP_REQ_ARCA_MAPSVR * aRecv)
{
	SDHP_ANS_ARCA_PROC_STATE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0xF1, sizeof(pMsg));
	pMsg.btValue = aRecv->btValue;

	DS2SendToMapSvrGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), aRecv->wMapSvrNum);
}

//////////////////////////////////////////////////////////////////////
// F9 Chaos Castle Final (CQuery [14])
//////////////////////////////////////////////////////////////////////

// 14001FFD0
void CDataServerProtocol::GDReqChaosCastleFinalSave(int aIndex, SDHP_REQ_CCF_SAVE * aRecv)
{
	this->m_CCFinalDB.ExecQuery("EXEC IGC_ChaosCastleFinal_Save '%s', %d, %d, %d, %I64d, %d", SQL_ESCAPE(aRecv->szCharName), aRecv->nPoint, aRecv->nCharClass, aRecv->nCharLevel, aRecv->nCharExp, aRecv->byCCFType);
	this->m_CCFinalDB.Fetch();
	this->m_CCFinalDB.Close();
}

// 140020030: the answer uses the subhead A3
void CDataServerProtocol::GDReqChaosCastleFinalPermission(int aIndex, SDHP_REQ_CCF_PERMISSION * aRecv)
{
	SDHP_ANS_CCF_PERMISSION pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF9, 0xA3, sizeof(pMsg));

	this->m_CCFinalDB.ExecQuery("EXEC IGC_ChaosCastleFinal_GetPermission '%s', %d", SQL_ESCAPE(aRecv->szCharName), aRecv->byCCFType);

	if ( this->m_CCFinalDB.Fetch() == SQL_NO_DATA )
	{
		pMsg.nResult = -1;
	}
	else
	{
		pMsg.nResult = this->m_CCFinalDB.GetResult(0);
	}

	this->m_CCFinalDB.Close();

	pMsg.nIndex = aRecv->nIndex;
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 1400200F0: answer C2:F5
void CDataServerProtocol::GDReqChaosCastleFinalLoad(int aIndex, SDHP_REQ_CCF_TYPE * aRecv)
{
	SDHP_ANS_CCF_RANK pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSetW((LPBYTE)&pMsg, 0xF5, sizeof(pMsg));

	this->m_CCFinalDB.ExecQuery("EXEC IGC_ChaosCastleFinal_GetRank %d", aRecv->byCCFType);
	pMsg.byUserCnt = 0;

	short sResult = this->m_CCFinalDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		pMsg.RankingInfo[pMsg.byUserCnt].byRank = this->m_CCFinalDB.GetAsInteger("mRank");
		this->m_CCFinalDB.GetAsString("mName", pMsg.RankingInfo[pMsg.byUserCnt].szCharName, MAX_ACCOUNT_LEN + 1);
		pMsg.RankingInfo[pMsg.byUserCnt].nPoint = this->m_CCFinalDB.GetAsInteger("mPoint");
		pMsg.byUserCnt++;

		if ( pMsg.byUserCnt >= MAX_CCF_RANK_DS )
		{
			break;
		}

		sResult = this->m_CCFinalDB.Fetch();
	}

	this->m_CCFinalDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140020270
void CDataServerProtocol::GDReqChaosCastleFinalRenew(int aIndex, SDHP_REQ_CCF_TYPE * aRecv)
{
	this->m_CCFinalDB.ExecQuery("EXEC IGC_ChaosCastleFinal_Renew %d", aRecv->byCCFType);
	this->m_CCFinalDB.Fetch();
	this->m_CCFinalDB.Close();
}

// 1400202B0: C1:F9:A5 -> C1:F9:A4 to the map server group
void CDataServerProtocol::GDReqChaosCastleFinalSendMsgAllSvr(int aIndex, SDHP_REQ_CCF_INFO_ALL_SERVER * aRecv)
{
	SDHP_ANS_CCF_INFO_ALL_SERVER pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF9, 0xA4, sizeof(pMsg));
	pMsg.nMin = aRecv->nMin;
	pMsg.nType = aRecv->nType;

	DS2SendToMapSvrGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), aRecv->wMapSvrNum);
}

// 140020370 (statements left open as in the dump)
void CDataServerProtocol::GDReqChaosCastleFinalReset(int aIndex)
{
	this->m_CCFinalDB.ExecQuery("DELETE FROM IGC_ChaosCastleFinal_Scores");
	this->m_CCFinalDB.ExecQuery("DELETE FROM IGC_ChaosCastleFinal_Ranking");
}

//////////////////////////////////////////////////////////////////////
// FA CtlCode, FB SecCode / ILC (CQuery [0] m_CharDB of DS-A1)
//////////////////////////////////////////////////////////////////////

// 14001D3B0
void CDataServerProtocol::GDReqSetCtlCode(int aIndex, SDHP_REQ_SET_CTLCODE * aRecv)
{
	this->m_CharDB.ExecQuery("UPDATE Character SET CtlCode = %d WHERE Name = '%s'", aRecv->btCtlCode, SQL_ESCAPE(aRecv->szName));
	this->m_CharDB.Close();
}

// 14001D3E0
void CDataServerProtocol::GDReqSetSecCode(int aIndex, SDHP_REQ_ACCOUNT_LOCK_CODE * aRecv)
{
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	DS2CopyName(szAccountID, aRecv->szAccountID);

	this->m_CharDB.ExecQuery("UPDATE AccountCharacter SET SecCode = %d WHERE Id = '%s'", aRecv->iCode, SQL_ESCAPE(szAccountID));
	this->m_CharDB.Close();
}

// 14001D450
void CDataServerProtocol::GDReqSetILC(int aIndex, SDHP_REQ_ACCOUNT_LOCK_CODE * aRecv)
{
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	DS2CopyName(szAccountID, aRecv->szAccountID);

	this->m_CharDB.ExecQuery("UPDATE AccountCharacter SET ILC = %d WHERE Id = '%s'", aRecv->iCode, SQL_ESCAPE(szAccountID));
	this->m_CharDB.Close();
}

//////////////////////////////////////////////////////////////////////
// FC Devil Square Final (CQuery [24])
//////////////////////////////////////////////////////////////////////

// 1400222D0
void CDataServerProtocol::GDReqDSFCanPartyEnter(int aIndex, SDHP_REQ_DSF_CAN_PARTY_ENTER * aRecv)
{
	SDHP_ANS_DSF_CAN_PARTY_ENTER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xFC, 0x00, sizeof(pMsg));

	this->m_DSFinalDB.ExecQuery("EXEC IGC_DevilSquareFinal_CanPartyEnter '%s', '%s', '%s', '%s', %d", SQL_ESCAPE(aRecv->szAccountID1), SQL_ESCAPE(aRecv->szUserName1),
		SQL_ESCAPE(aRecv->szAccountID2), SQL_ESCAPE(aRecv->szUserName2), aRecv->btDSFType);

	this->m_DSFinalDB.Fetch();
	pMsg.btResult = this->m_DSFinalDB.GetAsInteger("Result");
	pMsg.btCount = this->m_DSFinalDB.GetAsInteger("EnterCount");
	this->m_DSFinalDB.Close();

	pMsg.iUserIndex = aRecv->iUserIndex;
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 1400223B0
void CDataServerProtocol::GDReqDSFSavePartyPoint(int aIndex, SDHP_REQ_DSF_SAVE_PARTY_POINT * aRecv)
{
	this->m_DSFinalDB.ExecQuery("EXEC IGC_DevilSquareFinal_Save '%s', '%s', %d, '%s', '%s', %d, %d, %d, %d", SQL_ESCAPE(aRecv->szAccountID1), SQL_ESCAPE(aRecv->szUserName1), aRecv->nUserLevel1,
		SQL_ESCAPE(aRecv->szAccountID2), SQL_ESCAPE(aRecv->szUserName2), aRecv->nUserLevel2, aRecv->nPoint, aRecv->nDSFType, aRecv->btEnterCnt);

	this->m_DSFinalDB.Fetch();
	this->m_DSFinalDB.Close();
}

// 140022430
void CDataServerProtocol::GDReqDSFPartyRankRenew(int aIndex, SDHP_REQ_DSF_TYPE * aRecv)
{
	this->m_DSFinalDB.ExecQuery("EXEC IGC_DevilSquareFinal_Renew %d", aRecv->btDSFType);
	this->m_DSFinalDB.Fetch();
	this->m_DSFinalDB.Close();

	SDHP_ANS_DSF_PARTY_RANK_RENEW pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFC, 0x03, sizeof(pMsg));
	pMsg.btResult = 1;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 1400224A0
void CDataServerProtocol::GDReqDSFGoFinalParty(int aIndex, SDHP_REQ_DSF_TYPE * aRecv)
{
	BYTE btBuffer[0x1000];
	memset(btBuffer, 0, sizeof(btBuffer));

	int iSize = sizeof(SDHP_ANS_DSF_GO_FINAL_PARTY);
	BYTE btCount = 0;

	this->m_DSFinalDB.ExecQuery("EXEC IGC_DevilSquareFinal_GetRank %d", aRecv->btDSFType);

	short sResult = this->m_DSFinalDB.Fetch();

	// the dump has no limit of rows (stack buffer of 0x1000 bytes)
	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR && iSize + (int)sizeof(DSF_FINAL_PARTY_DS) <= (int)sizeof(btBuffer) )
	{
		DSF_FINAL_PARTY_DS Party;
		memset(&Party, 0, sizeof(Party));

		Party.btRank = this->m_DSFinalDB.GetAsInteger("mRank");
		this->m_DSFinalDB.GetAsString("mUserName1", Party.szUserName1, MAX_ACCOUNT_LEN + 1);
		this->m_DSFinalDB.GetAsString("mUserName2", Party.szUserName2, MAX_ACCOUNT_LEN + 1);
		Party.wServerCode1 = this->m_DSFinalDB.GetAsInteger("mServerCode1");
		Party.wServerCode2 = this->m_DSFinalDB.GetAsInteger("mServerCode2");
		Party.iPoint = this->m_DSFinalDB.GetAsInteger("mPoint");
		Party.btDSFType = aRecv->btDSFType;
		Party.iEnterYear = this->m_DSFinalDB.GetAsInteger("mYear");
		Party.btEnterMonth = this->m_DSFinalDB.GetAsInteger("mMonth");
		Party.btEnterDay = this->m_DSFinalDB.GetAsInteger("mDay");

		memcpy(&btBuffer[iSize], &Party, sizeof(Party));
		iSize += sizeof(Party);
		btCount++;

		sResult = this->m_DSFinalDB.Fetch();
	}

	this->m_DSFinalDB.Close();

	SDHP_ANS_DSF_GO_FINAL_PARTY * lpMsg = (SDHP_ANS_DSF_GO_FINAL_PARTY *)btBuffer;
	PHeadSubSetW((LPBYTE)lpMsg, 0xFC, 0x05, iSize);
	lpMsg->btPartyCnt = btCount;
	lpMsg->btDSFType = aRecv->btDSFType;

	DataSend(aIndex, btBuffer, iSize);
}

//////////////////////////////////////////////////////////////////////
// FE MonsterKillCount / PlayerKiller (CQuery [10] m_CharMiscDB of DS-A1)
//////////////////////////////////////////////////////////////////////

// 14001D4C0
void CDataServerProtocol::GDReqMonsterKillCountLoad(int aIndex, SDHP_REQ_MONSTER_KILL_COUNT_LOAD * aRecv)
{
	std::vector<BYTE> vBuffer(sizeof(SDHP_ANS_MONSTER_KILL_COUNT_LOAD) + MAX_MONSTER_KILL_COUNT_DS * sizeof(MONSTER_KILL_COUNT_DS), 0);
	char szQuery[1024];

	int iSize = sizeof(SDHP_ANS_MONSTER_KILL_COUNT_LOAD);
	int iCount = 0;

	sprintf(szQuery, "EXEC IGC_LoadMonsterKillCountData %d", aRecv->iCharacterId);

	if ( this->m_CharMiscDB.ExecQuery("%s", szQuery) == TRUE )
	{
		short sResult = this->m_CharMiscDB.Fetch();

		while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
		{
			MONSTER_KILL_COUNT_DS Info;

			Info.iMonsterId = this->m_CharMiscDB.GetAsInteger("monster_id");
			Info.iKillCount = this->m_CharMiscDB.GetAsInteger("kill_count");

			memcpy(&vBuffer[iSize], &Info, sizeof(Info));
			iSize += sizeof(Info);
			iCount++;

			if ( iCount >= MAX_MONSTER_KILL_COUNT_DS )
			{
				break;
			}

			sResult = this->m_CharMiscDB.Fetch();
		}
	}

	this->m_CharMiscDB.Close();

	SDHP_ANS_MONSTER_KILL_COUNT_LOAD * lpMsg = (SDHP_ANS_MONSTER_KILL_COUNT_LOAD *)&vBuffer[0];
	PHeadSubSetW((LPBYTE)lpMsg, 0xFE, 0x00, iSize);
	lpMsg->iUserIndex = aRecv->iUserIndex;
	lpMsg->iCharacterId = aRecv->iCharacterId;
	lpMsg->iCount = iCount;

	DataSend(aIndex, &vBuffer[0], iSize);
}

// 14001D640
void CDataServerProtocol::GDReqMonsterKillCountSave(int aIndex, SDHP_REQ_MONSTER_KILL_COUNT_SAVE * aRecv)
{
	MONSTER_KILL_COUNT_DS * lpInfo = (MONSTER_KILL_COUNT_DS *)((LPBYTE)aRecv + sizeof(SDHP_REQ_MONSTER_KILL_COUNT_SAVE));

	for ( int i = 0; i < aRecv->iCount; i++ )
	{
		this->m_CharMiscDB.ExecQuery("EXEC IGC_SaveMonsterKillCountData %d, %d, %d", aRecv->iCharacterId, lpInfo[i].iMonsterId, lpInfo[i].iKillCount);
		this->m_CharMiscDB.Close();
	}
}

// 14001D6B0
void CDataServerProtocol::GDReqPlayerKillerSave(int aIndex, SDHP_REQ_PLAYER_KILLER_SAVE * aRecv)
{
	this->m_CharMiscDB.ExecQuery("INSERT INTO C_PlayerKiller_Info (Victim, Killer, KillDate, ServerType, ServerCode, MapNumber) VALUES ('%s', '%s', GETDATE(), %d, %d, %d)",
		SQL_ESCAPE(aRecv->szVictim), SQL_ESCAPE(aRecv->szKiller), aRecv->btServerType, aRecv->wServerCode, aRecv->wMapNumber);

	this->m_CharMiscDB.Close();
}

//////////////////////////////////////////////////////////////////////
// Menu "Fix Quest Monster Kill" / "Fix Giant Quest" (own connections, all the characters)
//////////////////////////////////////////////////////////////////////

// 140024910: state (2 bits) of a quest in the binary Character.Quest
static int DS2GetQuestState(LPBYTE lpQuest, int iQuestIndex)
{
	return (lpQuest[iQuestIndex / 4] >> ((iQuestIndex % 4) * 2)) & 3;
}

// The tools refuse to run with a game server connected
static bool DS2IsGameServerConnected()
{
	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( g_ServerMng.GetServer(i)->m_Index != -1 && g_ServerMng.GetServer(i)->m_Type == 2 )
		{
			return true;
		}
	}

	return false;
}

static CQuery * DS2NewConnectedQuery()
{
	CQuery * lpQuery = new CQuery;
	lpQuery->Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str());
	return lpQuery;
}

// 140024940
void CDataServerProtocol::FixQuestMonsterKill()
{
	if ( DS2IsGameServerConnected() == true )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "Error - disconnect all gameservers from IGCDS");
		return;
	}

	static const struct
	{
		int iQuest;
		char * szInsert;
		char * szUpdate;
	} QuestFix[] =
	{
		{ 5, "INSERT INTO IGC_ClassQuest_MonsterKill VALUES ('%s', 5, 409, 0, 410, 0, 411, 0, -1, 0, -1, 0)",
			"UPDATE IGC_ClassQuest_MonsterKill SET QuestIndex = 5, MonsterIndex_1 = 409,MonsterKillCount_1 = 0, MonsterIndex_2 = 410 , MonsterKillCount_2 = 0, MonsterIndex_3 = 411, MonsterKillCount_3 = 0, MonsterIndex_4 = -1, MonsterKillCount_4 = 0, MonsterIndex_5 = -1, MonsterKillCount_5 = 0 WHERE CharacterName = '%s'" },
		{ 6, "INSERT INTO IGC_ClassQuest_MonsterKill VALUES ('%s', 6, 412, 0, -1, 0, -1, 0, -1, 0, -1, 0)",
			"UPDATE IGC_ClassQuest_MonsterKill SET QuestIndex = 6, MonsterIndex_1 = 412,MonsterKillCount_1 = 0, MonsterIndex_2 = -1 , MonsterKillCount_2 = 0, MonsterIndex_3 = -1, MonsterKillCount_3 = 0, MonsterIndex_4 = -1, MonsterKillCount_4 = 0, MonsterIndex_5 = -1, MonsterKillCount_5 = 0 WHERE CharacterName = '%s'" },
		{ 7, "INSERT INTO IGC_ClassQuest_MonsterKill VALUES ('%s', 7, 763, 0, -1, 0, -1, 0, -1, 0, -1, 0)",
			"UPDATE IGC_ClassQuest_MonsterKill SET QuestIndex = 7, MonsterIndex_1 = 763,MonsterKillCount_1 = 0, MonsterIndex_2 = -1 , MonsterKillCount_2 = 0, MonsterIndex_3 = -1, MonsterKillCount_3 = 0, MonsterIndex_4 = -1, MonsterKillCount_4 = 0, MonsterIndex_5 = -1, MonsterKillCount_5 = 0 WHERE CharacterName = '%s'" },
		{ 8, "INSERT INTO IGC_ClassQuest_MonsterKill VALUES ('%s', 8, 767, 0, 771, 0, 770, 0, -1, 0, -1, 0)",
			"UPDATE IGC_ClassQuest_MonsterKill SET QuestIndex = 8, MonsterIndex_1 = 767,MonsterKillCount_1 = 0, MonsterIndex_2 = 771 , MonsterKillCount_2 = 0, MonsterIndex_3 = 770, MonsterKillCount_3 = 0, MonsterIndex_4 = -1, MonsterKillCount_4 = 0, MonsterIndex_5 = -1, MonsterKillCount_5 = 0 WHERE CharacterName = '%s'" },
		{ 9, "INSERT INTO IGC_ClassQuest_MonsterKill VALUES ('%s', 9, 763, 0, -1, 0, -1, 0, -1, 0, -1, 0)",
			"UPDATE IGC_ClassQuest_MonsterKill SET QuestIndex = 9, MonsterIndex_1 = 763,MonsterKillCount_1 = 0, MonsterIndex_2 = -1 , MonsterKillCount_2 = 0, MonsterIndex_3 = -1, MonsterKillCount_3 = 0, MonsterIndex_4 = -1, MonsterKillCount_4 = 0, MonsterIndex_5 = -1, MonsterKillCount_5 = 0 WHERE CharacterName = '%s'" },
	};

	CQuery * lpNames = DS2NewConnectedQuery();
	CQuery * lpQuest = DS2NewConnectedQuery();
	CQuery * lpKill = DS2NewConnectedQuery();

	lpNames->ExecQuery("SELECT Name FROM Character");

	short sResult = lpNames->Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		char szName[MAX_ACCOUNT_LEN + 1];
		char szQuery[256];
		BYTE btQuest[100];

		lpNames->GetAsString("Name", szName, MAX_ACCOUNT_LEN);
		szName[MAX_ACCOUNT_LEN] = 0;

		sprintf(szQuery, "SELECT Quest FROM Character WHERE Name = '%s'", SQL_ESCAPE(szName));
		lpQuest->GetAsBinary(szQuery, btQuest, sizeof(btQuest));

		for ( int i = 0; i < _countof(QuestFix); i++ )
		{
			if ( DS2GetQuestState(btQuest, QuestFix[i].iQuest) != 1 )
			{
				continue;
			}

			lpKill->ExecQuery("SELECT CharacterName FROM IGC_ClassQuest_MonsterKill WHERE CharacterName = '%s'", SQL_ESCAPE(szName));

			if ( lpKill->Fetch() == SQL_NO_DATA )
			{
				lpKill->Close();
				lpKill->ExecQuery(QuestFix[i].szInsert, SQL_ESCAPE(szName));
			}
			else
			{
				lpKill->Close();
				lpKill->ExecQuery(QuestFix[i].szUpdate, SQL_ESCAPE(szName));
			}
		}

		sResult = lpNames->Fetch();
	}

	lpNames->Disconnect();
	lpQuest->Disconnect();
	lpKill->Disconnect();

	delete lpNames;
	delete lpQuest;
	delete lpKill;
}

// 140024E50
void CDataServerProtocol::FixGiantQuest()
{
	if ( DS2IsGameServerConnected() == true )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "Error - disconnect all gameservers from IGCDS");
		return;
	}

	CQuery * lpNames = DS2NewConnectedQuery();
	CQuery * lpQuest = DS2NewConnectedQuery();
	CQuery * lpMount = DS2NewConnectedQuery();

	lpNames->ExecQuery("SELECT Name FROM Character");

	short sResult = lpNames->Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		char szName[MAX_ACCOUNT_LEN + 1];
		char szQuery[256];
		BYTE btQuest[100];

		lpNames->GetAsString("Name", szName, MAX_ACCOUNT_LEN);
		szName[MAX_ACCOUNT_LEN] = 0;

		sprintf(szQuery, "SELECT Quest FROM Character WHERE Name = '%s'", SQL_ESCAPE(szName));
		lpQuest->GetAsBinary(szQuery, btQuest, sizeof(btQuest));

		if ( DS2GetQuestState(btQuest, 14) == 2 )
		{
			// the dump reads GiantMountType without a Fetch (stale bound data); here the row is fetched first
			int iMountType = 0;

			if ( lpMount->ExecQuery("SELECT GiantMountType FROM Character WHERE Name = '%s'", SQL_ESCAPE(szName)) == TRUE )
			{
				SQLRETURN sqlRet = lpMount->Fetch();

				if ( sqlRet == SQL_SUCCESS || sqlRet == SQL_SUCCESS_WITH_INFO )
				{
					iMountType = lpMount->GetAsInteger("GiantMountType");
				}
			}

			lpMount->Close();

			if ( iMountType <= 0 )
			{
				lpMount->ExecQuery("UPDATE Character SET GiantMountType = %d WHERE Name = '%s'", rand() % 3 + 1, SQL_ESCAPE(szName));
				lpMount->Close();
			}
		}

		sResult = lpNames->Fetch();
	}

	lpNames->Disconnect();
	lpQuest->Disconnect();
	lpMount->Disconnect();

	delete lpNames;
	delete lpQuest;
	delete lpMount;
}

//////////////////////////////////////////////////////////////////////
// Entry points of Hooks.h / DSprotocol.h
//////////////////////////////////////////////////////////////////////

// timer 0x3E8: 140026DD0
void DSSecondProc()
{
	m_DSProtocol.ValueLimitDailyReset();
}

// menu "Fix Quest Monster Kill": 140024940
void DSFixQuestMonsterKill()
{
	m_DSProtocol.FixQuestMonsterKill();
}

// menu "Fix Giant Quest": 140024E50
void DSFixGiantQuest()
{
	m_DSProtocol.FixGiantQuest();
}

// 140029860, end of Init
void DSPentagramInfoConvert()
{
	m_DSProtocol.PentagramInfoConvert();
}

// 140026620, after head 06
void DSSendGrandResetReward(int aIndex, int iCharacterID, int iUserIndex)
{
	m_DSProtocol.GDGrandResetRewardLoad(aIndex, iCharacterID, iUserIndex);
}

// 140026A20, after head 06
void DSSendPkClearCooldown(int aIndex, int iCharacterID, int iUserIndex)
{
	m_DSProtocol.GDPkClearCooldownLoad(aIndex, iCharacterID, iUserIndex);
}

// 140026C50, after head 06
void DSSendValueLimit(int aIndex, int iUserIndex, int iCharacterID)
{
	m_DSProtocol.GDValueLimitLoad(aIndex, iUserIndex, iCharacterID);
}

// 14002B230, after head 06
void DSSendStatsSystem(int aIndex, char * szName, int iUserIndex)
{
	m_DSProtocol.GDStatsSystemLoad(aIndex, szName, iUserIndex);
}
