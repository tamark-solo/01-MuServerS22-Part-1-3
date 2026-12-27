//////////////////////////////////////////////////////////////////////
// DeathExpPotionMng.cpp
#include "stdafx.h"
#include "DeathExpPotionMng.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "MasterLevelSkillTreeSystem.h"

CDeathExpPotionMng g_DeathExpPotionMng;

CDeathExpPotionMng::CDeathExpPotionMng()
{
	this->m_bEnable = false;
	this->m_iMaxDuration = 0;
}

CDeathExpPotionMng::~CDeathExpPotionMng()
{
}

// Local SDK XML integration for S22 IGC.GameServer_R_dump.exe recovery
// settings consumed by sub_1400A3700/sub_1400A2E50. Failed reload cannot
// leave an enabled system with its previous range data already discarded.
void CDeathExpPotionMng::Load(LPSTR szFile)
{
	std::lock_guard<std::mutex> lock(this->m_DataLock);
	this->m_bEnable = false;
	this->m_iMaxDuration = 0;
	this->m_vtRange.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[CDeathExpPotionMng] Cannot load %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("ExperienceRecoveryPotion");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iMaxDuration = main.attribute("MaxExpRecoveryDuration").as_int(0);

	for (pugi::xml_node range = main.child("LevelRange").child("Range"); range; range = range.next_sibling())
	{
		DEATHEXP_RANGE Range;

		Range.iMinLevel = range.attribute("MinLevel").as_int(0);
		Range.iMaxLevel = strcmp(range.attribute("MaxLevel").as_string(""), "MAX") == 0 ? g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel : range.attribute("MaxLevel").as_int(0);
		Range.i64ExpPerPotion = range.attribute("ExpPerPotion").as_llong(0);
		this->m_vtRange.push_back(Range);
	}

	g_Log.Add("[DeathExpPotionMng] File Load success. Level range count: %d", this->m_vtRange.size());
}

// S22 IGC.GameServer_R_dump.exe sub_1400A3700: ceil(exp/unit), BYTE
// result capped255. Quotient/remainder avoid signed addition overflow;
// do not change the original cap or the configured price policy.
BYTE CDeathExpPotionMng::GetPotionCount(int iLevel, UINT64 ui64Exp)
{
	for (std::vector<DEATHEXP_RANGE>::iterator it = this->m_vtRange.begin(); it != this->m_vtRange.end(); it++)
	{
		if (iLevel < it->iMinLevel || iLevel > it->iMaxLevel)
		{
			continue;
		}

		if (it->i64ExpPerPotion <= 0)
		{
			return 0;
		}

		UINT64 ui64Unit = (UINT64)it->i64ExpPerPotion;
		UINT64 ui64Count = ui64Exp / ui64Unit + (ui64Exp % ui64Unit != 0 ? 1 : 0);
		return ui64Count > 255 ? 255 : (BYTE)ui64Count;
	}

	return 0;
}

// Local SDK adaptation of S22 IGC.GameServer_R_dump.exe sub_1400A21F0
// and sorting sub_1400A2250. Native/current insertion by count followed by
// sorting all10 can overwrite an occupied slot while empty slots remain.
// Select the lowest time first, including a recovered slot cleared out of order.
void CDeathExpPotionMng::InsertEntry(LPOBJ lpObj, UINT64 ui64Exp, INT64 i64Time)
{
	DEATHEXP_ENTRY* lpEntry = lpObj->m_PlayerData->m_DeathExp;
	int iOldest = 0;

	for (int i = 1; i < MAX_DEATHEXP_ENTRY; i++)
	{
		if (lpEntry[i].i64Time < lpEntry[iOldest].i64Time)
		{
			iOldest = i;
		}
	}

	lpEntry[iOldest].i64Time = i64Time;
	lpEntry[iOldest].ui64Exp = ui64Exp;

	if (lpObj->m_PlayerData->m_iDeathExpCount < MAX_DEATHEXP_ENTRY)
	{
		lpObj->m_PlayerData->m_iDeathExpCount++;
	}

	std::sort(lpEntry, lpEntry + MAX_DEATHEXP_ENTRY, [](const DEATHEXP_ENTRY& left, const DEATHEXP_ENTRY& right)
	{
		return left.i64Time < right.i64Time;
	});
}

// Local SDK owner integration of S22 IGC.GameServer_R_dump.exe
// sub_1400A21F0 insertion and sub_1400A2C70 notification, called by death66B285.
void CDeathExpPotionMng::AddEntry(LPOBJ lpObj, UINT64 ui64Exp)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	std::lock_guard<std::mutex> lock(this->m_DataLock);

	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || ui64Exp == 0)
	{
		return;
	}

	this->InsertEntry(lpObj, ui64Exp, time(NULL));
	this->GCSendNewEntry(lpObj->m_Index);
}

// S22 IGC.GameServer_R_dump.exe sub_1400A3620. Paired SDK extension
// echoes the current client connection key with the requested character name.
void CDeathExpPotionMng::GDReqLoad(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || this->m_bEnable == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	SDHP_REQ_DEATHEXP_LOAD pMsg{};

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x78, 0x20, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.dwJoinKey = lpObj->m_dwJoinKey;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1400A34C0. SDK load validates frame,
// count and echoed name/connection before clearing cache. Preserve deaths
// recorded while this load was pending; duplicate replies do not reload used EXP.
void CDeathExpPotionMng::DGAnsLoad(LPBYTE aRecv, int iSize)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (aRecv == NULL || iSize < sizeof(SDHP_ANS_DEATHEXP_LOAD))
	{
		return;
	}

	SDHP_ANS_DEATHEXP_LOAD* lpMsg = (SDHP_ANS_DEATHEXP_LOAD*)aRecv;

	if (lpMsg->h.c != 0xC2 || lpMsg->h.headcode != 0x78 || lpMsg->h.subcode != 0x20 || MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) != iSize || lpMsg->btCount > MAX_DEATHEXP_ENTRY || iSize != sizeof(*lpMsg) + lpMsg->btCount * sizeof(SDHP_DEATHEXP_ENTRY) || ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];
	std::lock_guard<std::mutex> lock(this->m_DataLock);

	if (this->m_bEnable == false || gObjIsConnectedGP(lpMsg->aIndex) == FALSE || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->m_dwJoinKey != lpMsg->dwJoinKey || memcmp(lpObj->Name, lpMsg->Name, MAX_ACCOUNT_LEN) != 0 || lpObj->m_PlayerData->m_bDeathExpLoaded == true)
	{
		return;
	}

	DEATHEXP_ENTRY Pending[MAX_DEATHEXP_ENTRY];
	memcpy(Pending, lpObj->m_PlayerData->m_DeathExp, sizeof(Pending));
	memset(lpObj->m_PlayerData->m_DeathExp, 0, sizeof(lpObj->m_PlayerData->m_DeathExp));
	lpObj->m_PlayerData->m_iDeathExpCount = 0;
	SDHP_DEATHEXP_ENTRY* lpEntry = (SDHP_DEATHEXP_ENTRY*)(aRecv + sizeof(*lpMsg));

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		if (lpEntry[i].ui64Exp != 0 && lpEntry[i].i64Time > 0)
		{
			this->InsertEntry(lpObj, lpEntry[i].ui64Exp, lpEntry[i].i64Time);
		}
	}

	// Deaths recorded after the load request must survive its asynchronous reply.
	for (int i = 0; i < MAX_DEATHEXP_ENTRY; i++)
	{
		if (Pending[i].ui64Exp != 0 && Pending[i].i64Time > 0)
		{
			this->InsertEntry(lpObj, Pending[i].ui64Exp, Pending[i].i64Time);
		}
	}

	lpObj->m_PlayerData->m_bDeathExpLoaded = true;

	if (lpObj->m_PlayerData->m_iDeathExpCount != 0)
	{
		this->GCSendNewEntry(lpObj->m_Index);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1400A31F0: same17+16*n save format.
// Recovered/empty records are omitted; keep the loaded-state dependency.
void CDeathExpPotionMng::GDReqSave(int aIndex)
{
	std::lock_guard<std::mutex> lock(this->m_DataLock);

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || this->m_bEnable == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->m_PlayerData->m_bDeathExpLoaded == false)
	{
		return;
	}

	BYTE btBuf[sizeof(SDHP_REQ_DEATHEXP_SAVE) + sizeof(SDHP_DEATHEXP_ENTRY) * MAX_DEATHEXP_ENTRY];
	SDHP_REQ_DEATHEXP_SAVE * lpMsg = (SDHP_REQ_DEATHEXP_SAVE *)btBuf;
	SDHP_DEATHEXP_ENTRY * lpSave = (SDHP_DEATHEXP_ENTRY *)&btBuf[sizeof(SDHP_REQ_DEATHEXP_SAVE)];

	memset(btBuf, 0, sizeof(btBuf));

	for (int i = 0; i < MAX_DEATHEXP_ENTRY; i++)
	{
		DEATHEXP_ENTRY * lpEntry = &lpObj->m_PlayerData->m_DeathExp[i];

		if (lpEntry->ui64Exp == 0 || lpEntry->i64Time <= 0)
		{
			continue;
		}

		lpSave[lpMsg->btCount].ui64Exp = lpEntry->ui64Exp;
		lpSave[lpMsg->btCount].i64Time = lpEntry->i64Time;
		lpMsg->btCount++;
	}

	int iSize = sizeof(SDHP_REQ_DEATHEXP_SAVE) + lpMsg->btCount * sizeof(SDHP_DEATHEXP_ENTRY);
	PHeadSubSetW(btBuf, 0x78, 0x21, iSize);
	memcpy(lpMsg->Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
	wsDataCli.DataSend((char *)btBuf, iSize);
}

void CDeathExpPotionMng::GCSendNewEntry(int aIndex)
{
	PMSG_DEFAULT2 pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x34, 0x05, sizeof(pMsg));
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CDeathExpPotionMng::GCSendResult(int aIndex, BYTE btResult)
{
	PMSG_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x34, 0x00, sizeof(pMsg));
	pMsg.result = btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1400A2CB0: unchanged client34:31
// layout/expiry/free flag. A consumed slot is never listed as recoverable.
void CDeathExpPotionMng::GCSendList(int aIndex)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	std::lock_guard<std::mutex> lock(this->m_DataLock);

	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}
	BYTE btBuf[sizeof(PMSG_DEATHEXP_LIST) + sizeof(PMSG_DEATHEXP_LIST_ENTRY) * MAX_DEATHEXP_ENTRY];
	PMSG_DEATHEXP_LIST * lpMsg = (PMSG_DEATHEXP_LIST *)btBuf;
	PMSG_DEATHEXP_LIST_ENTRY * lpList = (PMSG_DEATHEXP_LIST_ENTRY *)&btBuf[sizeof(PMSG_DEATHEXP_LIST)];
	time_t tNow = time(NULL);
	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	memset(btBuf, 0, sizeof(btBuf));

	for (int i = 0; i < MAX_DEATHEXP_ENTRY; i++)
	{
		DEATHEXP_ENTRY * lpEntry = &lpObj->m_PlayerData->m_DeathExp[i];

		if (lpEntry->ui64Exp == 0 || lpEntry->i64Time <= 0)
		{
			continue;
		}

		int iLeft = this->m_iMaxDuration - (int)difftime(tNow, lpEntry->i64Time);

		if (iLeft <= 0)
		{
			continue;
		}

		lpList[lpMsg->btCount].dwSecondsLeft = iLeft;
		lpList[lpMsg->btCount].btSlot = i;
		lpList[lpMsg->btCount].ui64Exp = lpEntry->ui64Exp;
		lpList[lpMsg->btCount].btReserved = 0;
		lpList[lpMsg->btCount].btPotionCount = this->GetPotionCount(iLevel, lpEntry->ui64Exp);
		lpMsg->btCount++;
	}

	int iSize = sizeof(PMSG_DEATHEXP_LIST) + lpMsg->btCount * sizeof(PMSG_DEATHEXP_LIST_ENTRY);
	PHeadSubSetW(btBuf, 0x34, 0x31, iSize);
	lpMsg->btReserved = 1;
	lpMsg->btFreeUsed = difftime(tNow, lpObj->m_PlayerData->m_i64LastFreePotionUseTime) < DEATHEXP_FREE_INTERVAL;
	IOCP.DataSend(aIndex, btBuf, iSize);
}

// S22 IGC.GameServer_R_dump.exe sub_1400A31A0: open the existing list.
// Bind the validated actor once; list owns its cache lock.
void CDeathExpPotionMng::CGReqOpen(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnectedGP(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	g_Log.Add("[DeathExpPotionMng][%s][%s] Open Death Exp Potion Inventory", lpObj->AccountID, lpObj->Name);
	this->GCSendList(aIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_1400A2E50. Preserve PK/level, daily
// free interval and original255-potion cap. Reject absent/expired/recovered
// entries before either payment; add without UINT64 wrap and send actual EXP.
void CDeathExpPotionMng::CGReqUse(LPBYTE aRecv, int aIndex, int iSize)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (aRecv == NULL || iSize < sizeof(PMSG_REQ_DEATHEXP_USE) || aRecv[0] != 0xC1 || aRecv[1] != iSize || aRecv[2] != 0x97 || aRecv[3] != 0x01 || ObjectMaxRange(aIndex) == FALSE || gObjIsConnectedGP(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	std::lock_guard<std::mutex> lock(this->m_DataLock);

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if (this->m_bEnable == false)
	{
		this->GCSendResult(aIndex, 1);
		return;
	}

	BYTE btSlot = ((PMSG_REQ_DEATHEXP_USE*)aRecv)->btSlot;

	g_Log.Add("[DeathExpPotionMng][%s][%s] Request to use Death Exp Potion Index [%d]", lpObj->AccountID, lpObj->Name, btSlot);

	if (btSlot >= MAX_DEATHEXP_ENTRY)
	{
		g_Log.Add("[Anti-hack][%d][%s][%s] CGReqDeathExpPotionUseItem: Index out of bounds [%d]", aIndex, lpObj->AccountID, lpObj->Name, btSlot);
		return;
	}

	bool bMaster = g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true;

	if (lpObj->m_PK_Level > 3 ||
		(bMaster == false && lpObj->Level >= g_ConfigRead.data.common.UserMaxLevel) ||
		(bMaster == true && lpObj->Level + lpObj->m_PlayerData->MasterLevel >= g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel))
	{
		this->GCSendResult(aIndex, 3);
		return;
	}

	DEATHEXP_ENTRY * lpEntry = &lpObj->m_PlayerData->m_DeathExp[btSlot];
	time_t tNow = time(NULL);

	if (lpObj->m_PlayerData->m_bDeathExpLoaded == false || lpEntry->ui64Exp == 0 || lpEntry->i64Time <= 0 || difftime(tNow, lpEntry->i64Time) >= this->m_iMaxDuration)
	{
		this->GCSendResult(aIndex, 1);
		return;
	}

	if (difftime(tNow, lpObj->m_PlayerData->m_i64LastFreePotionUseTime) >= DEATHEXP_FREE_INTERVAL)	// free once a day
	{
		lpObj->m_PlayerData->m_i64LastFreePotionUseTime = tNow;
	}
	else
	{
		int iPotion = this->GetPotionCount(lpObj->Level + lpObj->m_PlayerData->MasterLevel, lpEntry->ui64Exp);

		if (gObjGetItemCountInIventory(aIndex, DEATHEXP_POTION / MAX_SUBTYPE_ITEMS, DEATHEXP_POTION % MAX_SUBTYPE_ITEMS, -1) < iPotion)	// dump 1400A2F6E: 1406925F0, slots 0..203, any level
		{
			this->GCSendResult(aIndex, 2);
			return;
		}


		gObjDeleteItemCount(lpObj, DEATHEXP_POTION, iPotion, "CDeathExpPotionMng][CGReqDeathExpPotionOpenInventory");	// 1400A307B
	}

	UINT64* lpExperience = bMaster ? &lpObj->m_PlayerData->MasterExperience : &lpObj->m_PlayerData->Experience;
	UINT64 ui64Next = bMaster ? lpObj->m_PlayerData->MasterNextExp : lpObj->m_PlayerData->NextExp;
	UINT64 ui64Room = ui64Next > *lpExperience ? ui64Next - *lpExperience : 0;
	UINT64 ui64Exp = lpEntry->ui64Exp < ui64Room ? lpEntry->ui64Exp : ui64Room;
	*lpExperience += ui64Exp;

	if (bMaster)
	{
		GSProtocol.GCKillPlayerMasterExpSend(aIndex, -1, ui64Exp, 0, 0);
	}
	else
	{
		GSProtocol.GCKillPlayerExpSend(aIndex, -1, ui64Exp, 0, 0);
	}

	g_Log.Add("[DeathExpPotionMng][%s][%s] Death Exp Potion Use. Recover Exp: [%I64d]", lpObj->AccountID, lpObj->Name, ui64Exp);

	lpEntry->i64Time = 0;
	lpEntry->ui64Exp = 0;
	this->GCSendResult(aIndex, 0);
}
