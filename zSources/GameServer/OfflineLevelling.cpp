//////////////////////////////////////////////////////////////////////
// OfflineLevelling.cpp
#include "StdAfx.h"
#include "user.h"
#include "ObjUseSkill.h"
#include "OfflineLevelling.h"
#include "TLog.h"
#include "configread.h"
#include "protocol.h"
#include "GameMain.h"
#include "winutil.h"
#include "DSProtocol.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "StaticOptionSystem.h"
#include "CashShop.h"
#include "LuckyItemManager.h"
#include "MuunSystem.h"
#include "MasterLevelSkillTreeSystem.h"
#include "VipSys.h"
#include "PartyClass.h"
#include "SProtocol.h"
#include "gObjMonster.h"
#include "BuffEffectSlot.h"
#include "BuffScriptLoader.h"
#include "ConfusionStone.h"
#include "ResetSystem.h"
#include "GMMng.h"

COfflineLevelling g_OffLevel;

void OffLevelThread()
{
	while(g_OffLevel.m_bThreadStop == false)
	{
		for(int i=g_ConfigRead.server.GetObjectStartUserIndex();i<g_ConfigRead.server.GetObjectMax();i++)
		{
			if(!gObjIsConnectedGP(i))
				continue;

			if(g_OffLevel.FindUser(i) != -1)
			{
				g_OffLevel.Process(&gObj[i]);
			}
		}

		Sleep(g_OffLevel.m_General.HitInterval);
	}
}

COfflineLevelling::COfflineLevelling()
{
	this->b_Enabled = false;
	memset(&this->m_General, 0, sizeof(this->m_General));
	memset(&this->m_Timing, 0, sizeof(this->m_Timing));
	memset(this->m_PerMapAttr, 0, sizeof(this->m_PerMapAttr));
	this->m_PickItemSettings.bPickUpItems = false;
	this->m_PickItemSettings.bIgnoreList = false;
	this->m_PickItemSettings.iIgnoreCount = 0;
	this->m_hThread = NULL;
	this->m_bThreadStop = false;
}

COfflineLevelling::~COfflineLevelling()
{

}

// Local integration (GS start, GameMainInit): one OffLevelThread
void COfflineLevelling::StartThread()
{
	if (this->m_hThread != NULL)
	{
		return;
	}

	DWORD ThreadId;

	this->m_bThreadStop = false;
	this->m_hThread = CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(OffLevelThread), nullptr, 0, &ThreadId);
}

// Local integration (GS shutdown): ends OffLevelThread and waits for it, so it does not process gObj while
// GameMainFree frees it (C0000005 on close)
void COfflineLevelling::StopThread()
{
	if (this->m_hThread == NULL)
	{
		return;
	}

	this->m_bThreadStop = true;

	if (WaitForSingleObject(this->m_hThread, 5000) == WAIT_TIMEOUT)
	{
		TerminateThread(this->m_hThread, 0);
	}

	CloseHandle(this->m_hThread);
	this->m_hThread = NULL;
}

void COfflineLevelling::Initiate()
{
	InitializeCriticalSection(&m_OfflevelCriti);
	this->m_OffPlayerData.clear();
	this->LoadFile(g_ConfigRead.GetPath("\\Plugins\\OffLevelling.xml"));
}

// dump COfflineLevelling::LoadFile 14053A2A0
BOOL COfflineLevelling::LoadFile(LPCSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load fail (%s)", szFile, res.description());
		return FALSE;
	}

	pugi::xml_node main = file.child("OffLevelling");
	pugi::xml_node general = main.child("General");

	this->b_Enabled = main.attribute("Enable").as_bool(false);
	m_General.VipType = g_VipSystem.GetVipLevel(general.attribute("VipType").as_int(-1));	// dump 14053A2A0: 1404B6630, -1 for a type not in VIPSystem.xml
	m_General.CoinType = general.attribute("CoinType").as_int(0);

	if (m_General.CoinType < 0 || m_General.CoinType > 2)
	{
		g_Log.MsgBox("Offline Levelling - Wrong Coin Type (System disabled) (%d)", m_General.CoinType);
		this->b_Enabled = false;
		return FALSE;
	}

	m_General.HitInterval = general.attribute("HitInterval").as_int(1000);
	m_General.ChargeInterval = general.attribute("ChargeInterval").as_int(0);
	m_General.CoinValue = general.attribute("CoinValue").as_int(0);
	m_General.ImmortalToPlayers = general.attribute("ImmortalToPlayers").as_bool(false);
	m_General.Immortal = general.attribute("ImmortalToMonsters").as_bool(false);
	m_General.MaxDuration = general.attribute("MaxDuration").as_int(0);
	m_General.MaxVipDuration = general.attribute("MaxVipDuration").as_int(0);
	m_General.DisconnectAfterDeath = general.attribute("DisconnectAfterDeath").as_bool(true);
	m_General.StayInSafeZoneAfterDeath = general.attribute("StayInSafeZoneAfterDeath").as_bool(false);
	m_General.SelfBuffInterval = general.attribute("SelfBuffInterval").as_int(10);
	m_General.DisableMovement = general.attribute("DisableMovement").as_bool(false);
	m_General.DisableInfoAbovePlayer = general.attribute("DisableInfoAbovePlayer").as_bool(false);
	m_General.AllowPersonalStore = general.attribute("AllowPersonalStore").as_bool(false);
	m_General.AllowGainGoblinPoint = general.attribute("AllowGainGoblinPoint").as_bool(false);

	if (m_General.SelfBuffInterval < 1)
	{
		m_General.SelfBuffInterval = 10;
	}

	pugi::xml_node timing = main.child("Timing");

	m_Timing.wStartHour = timing.attribute("StartHour").as_int(0);
	m_Timing.wStartMinute = timing.attribute("StartMinute").as_int(0);
	m_Timing.wEndHour = timing.attribute("EndHour").as_int(23);
	m_Timing.wEndMinute = timing.attribute("EndMinute").as_int(59);

	pugi::xml_node pickitem = main.child("PickItem");
	pugi::xml_node ignorelist = pickitem.child("IgnoreList");

	m_PickItemSettings.bPickUpItems = pickitem.attribute("Enable").as_bool(true);
	m_PickItemSettings.bIgnoreList = ignorelist.attribute("Enable").as_bool(false);
	m_PickItemSettings.iIgnoreCount = 0;

	for (pugi::xml_node item = ignorelist.child("Item"); item && m_PickItemSettings.iIgnoreCount < MAX_OFFLEVEL_IGNORE_ITEM; item = item.next_sibling())
	{
		int iItem = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));

		if (iItem >= 0 && iItem < MAX_ITEMS)
		{
			m_PickItemSettings.wIgnoreItem[m_PickItemSettings.iIgnoreCount++] = iItem;
		}
	}

	for (int i = 0; i < MAX_OFFLEVEL_SEARCH_TAG; i++)
	{
		m_PickItemSettings.strTag[i].clear();
	}

	for (pugi::xml_node tag = pickitem.child("SearchTag").child("Tag"); tag; tag = tag.next_sibling())
	{
		int iID = tag.attribute("ID").as_int(-1);

		if (iID < 0 || iID >= MAX_OFFLEVEL_SEARCH_TAG)
		{
			g_Log.MsgBox("[Off-Level] Wrong tag ID (system disabled): %d", iID);
			this->b_Enabled = false;
			continue;
		}

		m_PickItemSettings.strTag[iID] = tag.attribute("String").as_string("");
	}

	for (int i = 0; i < MAX_OFFLEVEL_MAP; i++)
	{
		m_PerMapAttr[i].Disable = false;
		m_PerMapAttr[i].CoinType = -1;
		m_PerMapAttr[i].CoinValue = 0;
	}

	for (pugi::xml_node map = main.child("PerMapAdjustments").child("Map"); map; map = map.next_sibling())
	{
		int MapNumber = map.attribute("Number").as_int(-1);

		if (MapNumber < 0 || MapNumber >= MAX_OFFLEVEL_MAP)
		{
			continue;
		}

		m_PerMapAttr[MapNumber].CoinType = map.attribute("CoinType").as_int(-1);
		m_PerMapAttr[MapNumber].CoinValue = map.attribute("CoinValue").as_int(100);
		m_PerMapAttr[MapNumber].Disable = map.attribute("Disable").as_bool(false);

		if (m_PerMapAttr[MapNumber].CoinType < -1 || m_PerMapAttr[MapNumber].CoinType > 2)
		{
			g_Log.MsgBox("[Off-Level] Wrong Coin Type (system disabled) MapNumber: (%d), CoinType: (%d)", MapNumber, m_PerMapAttr[MapNumber].CoinType);
			this->b_Enabled = false;
		}
	}

	return TRUE;
}

static_assert(offsetof(MUHELPER_DATA, wBuffItem) == 428 && offsetof(MUHELPER_DATA, wFlags3) == 434, "MUHELPER_DATA");
static_assert(offsetof(MUHELPER_DATA, wBuffSkill2) == 440 && offsetof(MUHELPER_DATA, wPartyHealSkill) == 450, "MUHELPER_DATA");

static BYTE GetHelperRate(int iNibble)	// dump 14053D390: rate nibble * 10, 50 when over 100
{
	BYTE btRate = 10 * (iNibble & 0x0F);
	return (btRate > 100) ? 50 : btRate;
}

// dump 14053D390: the helper settings from the client save (AE) or the DataServer load
void COfflineLevelling::SetHelperSettings(int aIndex, BYTE * lpBuf)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	MUHELPER_SETTINGS * lpHelper = &gObj[aIndex].m_PlayerData->m_MuHelper;
	MUHELPER_DATA * lpData = (MUHELPER_DATA *)lpBuf;
	WORD wFlag1 = lpData->wFlags1;
	WORD wFlag2 = lpData->wFlags2;
	WORD wFlag3 = lpData->wFlags3;
	WORD wRate = lpData->wRates;

	memset(lpHelper, 0, sizeof(MUHELPER_SETTINGS));

	lpHelper->btHuntingRange = lpData->btRange & 0x0F;

	if (lpHelper->btHuntingRange == 0 || lpHelper->btHuntingRange > 8)
	{
		lpHelper->btHuntingRange = 8;
	}

	if (this->m_General.DisableMovement == true)
	{
		lpHelper->btHuntingRange = 0;
	}

	lpHelper->btObtainRange = lpData->btRange >> 4;

	if (lpHelper->btObtainRange == 0 || lpHelper->btObtainRange > 8)
	{
		lpHelper->btObtainRange = 8;
	}

	lpHelper->wReturnTime = lpData->wReturnTime;

	if (lpHelper->wReturnTime == 0)
	{
		lpHelper->wReturnTime = 10;
	}

	lpHelper->wBasicSkill = lpData->wBasicSkill;
	lpHelper->wActivationSkill[0] = lpData->wActivationSkill1;
	lpHelper->wActivationSkill[1] = lpData->wActivationSkill2;
	lpHelper->bBuff = (wFlag1 & 0x400) != 0;
	for (int i = 0; i < 3; i++)
	{
		lpHelper->wBuffSkill[i] = lpData->wBuffSkill1[i];
		lpHelper->wBuffSkill[3 + i] = lpData->wBuffSkill2[i];
		lpHelper->wBuffItem[i] = lpData->wBuffItem[i];
	}
	lpHelper->bBuffItem = (wFlag3 & 0x01) != 0;
	lpHelper->bParty = (wFlag1 & 0x40) != 0;
	lpHelper->bPartyBuffInterval = (wFlag1 & 0x100) != 0;
	lpHelper->wPartyBuffInterval = lpData->wPartyBuffInterval;

	if (lpHelper->wPartyBuffInterval == 0)
	{
		lpHelper->wPartyBuffInterval = 10;
	}

	lpHelper->bPartyDistance = (wFlag3 & 0x200) != 0;
	lpHelper->btPartyDistance = (wFlag3 >> 10) & 0x0F;

	if (lpHelper->btPartyDistance == 0 || lpHelper->btPartyDistance > 8)
	{
		lpHelper->btPartyDistance = 8;
	}

	lpHelper->bPartyHeal = (wFlag1 & 0x80) != 0;
	lpHelper->btPartyHealRate = GetHelperRate(wRate >> 12);
	lpHelper->wPartyHealSkill[0] = lpData->wPartyHealSkill[0];
	lpHelper->wPartyHealSkill[1] = lpData->wPartyHealSkill[1];
	lpHelper->bAlternatePartyHeal = lpData->btAlternatePartyHeal == 1;
	lpHelper->bAutoPotion = (wFlag1 & 0x01) != 0;
	lpHelper->btPotionRate = GetHelperRate(wRate);
	lpHelper->bAutoHeal = (wFlag1 & 0x02) != 0;
	lpHelper->btHealRate = GetHelperRate(wRate >> 4);
	lpHelper->bDrainLife = (wFlag1 & 0x04) != 0;
	lpHelper->btDrainLifeRate = GetHelperRate(wRate >> 8);
	lpHelper->bEliteManaPotion = (wFlag2 & 0x1000) != 0;
	lpHelper->bRepair = (wFlag2 & 0x20) != 0;
	lpHelper->bMuunEnergy = (wFlag3 & 0x40) != 0;
	lpHelper->bMountBless = (wFlag3 & 0x100) != 0;
	lpHelper->bPickAllNear = (wFlag2 & 0x40) != 0;
	lpHelper->bPickSelected = (wFlag2 & 0x80) != 0;
	lpHelper->bPickJewel = (lpData->btPickFlags & 0x08) != 0;
	lpHelper->bPickAncient = (lpData->btPickFlags & 0x10) != 0;	// dump 14053DAA7 -> 14053C239: the 0x10 flag picks the set items
	lpHelper->bPickExcellent = (lpData->btPickFlags & 0x20) != 0;	// dump 14053DABE -> 14053C220: the 0x20 flag picks the excellent items
	lpHelper->bPickZen = (lpData->btPickFlags & 0x40) != 0;
	lpHelper->bPickExtra = (lpData->btPickFlags & 0x80) != 0;
	lpHelper->bPickMuun = (wFlag2 & 0x8000) != 0;
	memcpy(lpHelper->szExtraItem, lpData->szExtraItem, sizeof(lpHelper->szExtraItem));

	for (int i = 0; i < MAX_HELPER_EXTRA_ITEM; i++)
	{
		lpHelper->szExtraItem[i][15] = 0;
	}

	lpHelper->bLoaded = true;
}

// dump 14053CD80: /offlevel
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
bool COfflineLevelling::StartOffLevel(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->b_Enabled == false || lpObj->Type != OBJ_USER)
	{
		return false;
	}

	// S22 IGC.GameServer_R_dump.exe sub_14053CD80 (14053CDDB): already in an offline mode (obj+0xE0D, offtrade or offlevel)
	if (lpObj->m_bOff == true || lpObj->m_bOffLevel == true)
	{
		g_Log.Add("[Off-Level][%s][%s](%d) Entering offline mode requested already (%d)", lpObj->AccountID, lpObj->Name, aIndex, lpObj->m_bOffLevel == true ? 2 : 1);
		return false;
	}

	// 14053CE19: closing (CloseType >= 0), then the self-defense of the last minute (Lang 42)
	if (lpObj->CloseType >= 0)
	{
		return false;
	}

	if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 42), aIndex, 1);
		return false;
	}

	// 14053CE66: only these interfaces block it (types 1, 6, 7, 13 and 21), then the map server moves
	if (lpObj->m_IfState.use != 0 && (lpObj->m_IfState.type == 1 || lpObj->m_IfState.type == 6 || lpObj->m_IfState.type == 7 ||
									  lpObj->m_IfState.type == 13 || lpObj->m_IfState.type == 21))
	{
		return false;
	}

	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true || lpObj->m_bMapSvrMoveQuit == true)
	{
		return false;
	}

	if (lpObj->m_PlayerData->m_bAutoReset == true && g_ResetSystem.IsAutoResetAllowInOffLevel() == false) // dump 14053CD80: ResetSystem.xml AllowInOffLevel
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 861));
		return false;
	}

	if (g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType) < this->m_General.VipType) // dump 14053CF11: 1404B65F0, -1 without a VIP type
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 602), this->m_General.VipType);
		return false;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true && this->m_General.AllowPersonalStore == false) // 14053CF49: MsgOutput 843
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 843));
		return false;
	}

	// original defect (14053CF7C): the dump returns true here, so /offlevel on a disabled map answers as a success without
	// entering the mode; the port refuses it
	if (lpObj->MapNumber < MAX_OFFLEVEL_MAP && this->m_PerMapAttr[lpObj->MapNumber].Disable == true)
	{
		return false;
	}

	if ((MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y) & 1) == 1)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 635));
		return false;
	}

	if (this->CheckTiming() == false)
	{
		// 14053CFC5: the current time as strftime "%H:%M %Z" of the local time
		char szStartHour[4], szStartMinute[4], szEndHour[4], szEndMinute[4], szNow[256];
		time_t tNow = time(NULL);
		tm Now;

		localtime_s(&Now, &tNow);
		strftime(szNow, sizeof(szNow), "%H:%M %Z", &Now);
		sprintf(szStartHour, "%02d", this->m_Timing.wStartHour);
		sprintf(szStartMinute, "%02d", this->m_Timing.wStartMinute);
		sprintf(szEndHour, "%02d", this->m_Timing.wEndHour);
		sprintf(szEndMinute, "%02d", this->m_Timing.wEndMinute);
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 543), szStartHour, szStartMinute, szEndHour, szEndMinute, szNow);
		return false;
	}

	MUHELPER_SETTINGS* lpHelper = &lpObj->m_PlayerData->m_MuHelper;
	WORD wSkill = lpHelper->wBasicSkill;

	if (wSkill == 2031 || wSkill == 883 || wSkill == 884 || wSkill == 1234)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 839));
		return false;
	}

	int iMode = OFFLEVEL_MODE_NONE;

	if (wSkill != 0 && gObjGetMagicSearch(lpObj, wSkill) != NULL)
	{
		iMode = OFFLEVEL_MODE_ATTACK;
	}
	else if (lpObj->PartyNumber >= 0 && gParty.GetCount(lpObj->PartyNumber) != 0) // 14053D10D: PartyClass::GetCount 1405A8F70
	{
		for (int i = 0; i < MAX_HELPER_BUFF; i++)
		{
			if (lpHelper->wBuffSkill[i] != 0 && gObjGetMagicSearch(lpObj, lpHelper->wBuffSkill[i]) != NULL)
			{
				iMode = OFFLEVEL_MODE_PARTY_BUFF;
				break;
			}
		}
	}

	// original defect (14053D2F0): without a usable skill the dump sends 776, logs "Entered Offline-Levelling mode" and returns
	// true; the port refuses it
	if (iMode == OFFLEVEL_MODE_NONE)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 776));
		return false;
	}

	if (this->ChargePlayer(aIndex) == false)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 289));
		return false;
	}

	this->AddUser(aIndex, iMode, (iMode == OFFLEVEL_MODE_ATTACK) ? wSkill : 0);

	if (iMode == OFFLEVEL_MODE_ATTACK)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 603), MagicDamageC.m_Name[wSkill], wSkill);
	}
	else
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 604));
	}

	lpObj->m_bOffLevel = true;
	lpObj->m_bOff = true;
	lpObj->m_dwOffTime = GetTickCount64();

	if (this->m_General.DisableInfoAbovePlayer == false)
	{
		sprintf(lpObj->m_PlayerData->m_szPStoreTitle, Lang.GetText(Lang.GetDefaultLangID(), 610)); // dump 14053CD80: the default language
	}

	// 14053D2BC: no further text (the dump sends only 603 / 604 above), then the log
	GJReqSetOffTrade(lpObj, 2);
	g_Log.Add("[Off-Level][%s][%s](%d) Entered Offline-Levelling mode", lpObj->AccountID, lpObj->Name, aIndex);
	return true;
}

int COfflineLevelling::FindUser(int aIndex)
{
	EnterCriticalSection(&m_OfflevelCriti);
	std::map<int,OFF_LEVEL_PLAYERS>::iterator iter = m_OffPlayerData.find(aIndex);
	int iResult = (iter == m_OffPlayerData.end()) ? -1 : aIndex;
	LeaveCriticalSection(&m_OfflevelCriti);
	return iResult;
}

// dump 14053AAD0
BOOL COfflineLevelling::AddUser(int aIndex, int iMode, WORD wSkillId)
{
	EnterCriticalSection(&m_OfflevelCriti);

	if(m_OffPlayerData.find(aIndex) != m_OffPlayerData.end())
	{
		g_Log.Add("[OfflineLevelling] User Already exist %d",aIndex);
		LeaveCriticalSection(&m_OfflevelCriti);
		return false;
	}

	OFF_LEVEL_PLAYERS obj;

	obj.aIndex = aIndex;
	obj.iMode = iMode;
	obj.wSkillNumber = wSkillId;
	obj.dwChargeTime = GetTickCount();
	obj.dwActionTime = GetTickCount();
	obj.dwPartyBuffTime = 0;
	obj.dwPartyHealTime = 0;
	obj.btStartX = gObj[aIndex].X;
	obj.btStartY = gObj[aIndex].Y;
	m_OffPlayerData.insert(std::pair<int, OFF_LEVEL_PLAYERS>(aIndex,obj));

	g_Log.Add("[OfflineLevelling] Add user %d Mode %d Skill Id %d", aIndex, iMode, wSkillId);

	LeaveCriticalSection(&m_OfflevelCriti);
	return true;
}

// dump COffLevel::DeleteUser 14053AC10 (aIndex, reason, disconnect): a user in off-level mode leaves it (logged with the reason), its
// character is saved (GJSetCharacterInfo) and m_bOff cleared; with bDisconnect its connection closes and the object goes (gObjDel).
// Without a reason (the gObjDel / JoinServer answer callers, that do the rest) only the entry of the port list goes
BOOL COfflineLevelling::DeleteUser(int aIndex, const char * szReason, bool bDisconnect)
{
	EnterCriticalSection(&m_OfflevelCriti);
	bool bFound = m_OffPlayerData.erase(aIndex) != 0;
	LeaveCriticalSection(&m_OfflevelCriti);

	if (szReason == NULL)
	{
		return bFound ? TRUE : FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_bOffLevel == false)
	{
		g_Log.Add("[Off-Level] User (%d) does not exist", aIndex);
		return FALSE;
	}

	g_Log.Add("[Off-Level] User [%s][%s](%d) removed from off-levelling mode -> Disconnected, [%s]", lpObj->AccountID, lpObj->Name, aIndex, szReason);
	lpObj->m_bOffLevel = false;
	GJSetCharacterInfo(lpObj, aIndex, FALSE);
	lpObj->m_bOff = false;

	if (bDisconnect == true)
	{
		IOCP.CloseClient(aIndex);
		gObjDel(aIndex);
	}

	return TRUE;
}

// dump 14053B860: 2 / 1 = the skill is used at the target position (with the action), 0 = on the target
int COfflineLevelling::GetSkillAttackType(WORD wSkill)
{
	static const WORD wPositionSkill[] =
	{
		41, 215, 223, 224, 225, 230, 235, 237, 243, 263, 264, 282, 283, 284, 285, 288, 292, 293, 294, 411, 431, 496, 559, 560, 561, 563,
		725, 726, 727, 729, 730, 731, 732, 733, 744, 745, 748, 749, 750, 751, 774, 775, 776, 777, 778, 779, 780, 781, 782, 877, 878, 879,
		880, 881, 882, 894, 896, 916, 919, 920, 921, 923, 929, 930, 1069, 1071, 1072, 1075, 1076, 1078, 1081, 1083, 1085, 1087, 1088,
		1089, 1092, 1094, 1095, 1096, 1098, 1099, 1102, 1103, 1105, 1111, 1112, 1113, 1117, 1118, 1119, 1147, 1148, 1149, 1150, 1155,
		1158, 1159, 1160, 1211, 1212, 1213, 1222, 1231, 1232, 1233, 1235, 1236, 1504, 1505, 1506, 1507, 1508, 2001, 2002, 2003, 2004,
		2005, 2006, 2023, 2028, 2029, 2030, 2036, 2037, 2043, 2054, 2058, 2060, 2061, 2063, 2065, 2068, 2071, 2073, 2080, 2082, 2085,
		2089, 2101, 2102, 2103, 2105, 2106, 2107, 2109,
	};

	static const WORD wAreaSkill[] =
	{
		5, 8, 9, 10, 12, 13, 14, 24, 39, 41, 42, 43, 47, 50, 52, 55, 78, 277, 1203, 1501, 2040,
		326, 327, 328, 329, 330, 331, 336, 337, 339, 344, 346, 356, 360, 363, 378, 379, 380, 381, 382, 383, 385, 386, 387, 388, 389, 391,
		392, 403, 404, 406, 411, 413, 414, 415, 416, 417, 418, 419, 420, 424, 425, 426, 427, 428, 429, 430, 432, 433, 441, 459, 460, 461,
		466, 468, 469, 470, 472, 479, 480, 481, 482, 483, 484, 486, 487, 488, 489, 490, 492, 493, 495, 496, 497, 508, 509, 510, 512, 515,
		518, 519, 520, 521, 522, 523, 524, 539, 551, 552, 554, 555, 556, 558, 559, 560, 563, 564, 565, 567, 575, 577, 696, 698, 699, 700,
		701, 703, 706, 748, 749, 750, 751, 811, 820, 821, 822, 895,
	};

	for (int i = 0; i < sizeof(wPositionSkill) / sizeof(WORD); i++)
	{
		if (wPositionSkill[i] == wSkill)	return 2;
	}

	WORD wBrand = wSkill;

	if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(wSkill) == true)
	{
		wBrand = MagicDamageC.GetNormalBrandOfSkill(wSkill);
	}

	for (int i = 0; i < sizeof(wAreaSkill) / sizeof(WORD); i++)
	{
		if (wAreaSkill[i] == wSkill || wAreaSkill[i] == wBrand)	return 1;
	}

	return 0;
}

// dump 14053B810: the position skills that do not hit the other monsters around
bool COfflineLevelling::IsSingleTargetSkill(WORD wSkill)
{
	return wSkill == 41 || wSkill == 293 || wSkill == 294 || wSkill == 781 || wSkill == 782 || wSkill == 1159 || wSkill == 1160 || wSkill == 2071;
}

// dump 14053EE50: the classes that buff the party only with the helper party option (Wizard, Elf, Light Wizard, Lemuria Mage)
bool COfflineLevelling::IsPartyBuffClass(int iClass)
{
	return iClass == CLASS_WIZARD || iClass == CLASS_ELF || iClass == CLASS_LIGHTWIZARD || iClass == CLASS_LEMURIAMAGE;
}

// dump 14053EE70: buffs without skill distance cast on the party members by the other classes
bool COfflineLevelling::IsPartyBuffSkill(WORD wSkill)
{
	static const WORD wPartySkill[] = { 48, 356, 360, 363, 267, 268, 273, 287, 693, 768, 769, 803, 804, 806, 1503, 1204, 572, 573, 569 };

	for (int i = 0; i < sizeof(wPartySkill) / sizeof(WORD); i++)
	{
		if (wPartySkill[i] == wSkill)	return true;
	}

	return false;
}

// dump 14053BE80
BOOL COfflineLevelling::SkillDistanceCheck(int aIndex, int aTargetIndex, int iSkillNum)
{
	if ( iSkillNum == 40 || iSkillNum == 392 )
		return TRUE;

	int iSkillDistance = MagicDamageC.GetSkillDistance(iSkillNum);

	if ( iSkillDistance == -1 )
		return FALSE;

	iSkillDistance += 1;
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	return abs(lpObj->X - lpTargetObj->X) <= iSkillDistance && abs(lpObj->Y - lpTargetObj->Y) <= iSkillDistance;
}

// dump 14053DBA0
bool COfflineLevelling::InRange(int x, int y, int tx, int ty, int iRange)
{
	return abs(x - tx) <= iRange && abs(y - ty) <= iRange;
}

// dump 14053AD00 / 14053B2E0 / 14053CB80 / 14053B080: a live monster that is not a MonsterList trap
bool COfflineLevelling::IsTarget(LPOBJ lpTarget)
{
	return lpTarget->Live != FALSE && lpTarget->DieRegen == FALSE && lpTarget->m_btIsTrap == 0 && lpTarget->Class != 707 && lpTarget->Class != 918;
}

// dump 14053E9C0: life * 100 / (max life + add life)
int COfflineLevelling::GetLifeRate(LPOBJ lpObj)
{
	double dMaxLife = lpObj->MaxLife + lpObj->AddLife;

	if (dMaxLife <= 0.0)
	{
		return 100;
	}

	return (int)(lpObj->Life * 100.0 / dMaxLife);
}

// dump 1406A4F40 / 14053EDB0 / 14053DDE0: the first inventory slot from iStartPos with an item between the two codes
int COfflineLevelling::FindInventoryItem(LPOBJ lpObj, int iStartPos, int iMinType, int iMaxType)
{
	for (int n = iStartPos; n < MAIN_INVENTORY_SIZE; n++)
	{
		if (lpObj->pInventory[n].IsItem() == TRUE && lpObj->pInventory[n].m_Type >= iMinType && lpObj->pInventory[n].m_Type <= iMaxType)
		{
			return n;
		}
	}

	return -1;
}

CMagicInf * COfflineLevelling::FindFirstMagic(LPOBJ lpObj, const WORD * lpSkill, int iCount)
{
	for (int i = 0; i < iCount; i++)
	{
		CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, lpSkill[i]);

		if (lpMagic != NULL)
		{
			return lpMagic;
		}
	}

	return NULL;
}

// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14053AD00/sub_14053B2E0/sub_14053DBD0 walk branches.
// The original GetTargetPos calls pass argument0; PathFindMoveMsgSend is sub_14042A630.
bool COfflineLevelling::MoveTo(LPOBJ lpObj, int x, int y)
{
	int tx = 0;
	int ty = 0;

	if (gObjGetTargetPos(lpObj, x, y, tx, ty, FALSE) == FALSE)
	{
		return false;
	}

	lpObj->m_ActState.Move = 1;
	lpObj->MTX = tx;
	lpObj->MTY = ty;
	lpObj->NextActionTime = 1000;

	if (PathFindMoveMsgSend(lpObj) == TRUE)
	{
		lpObj->m_ActState.Move = 0;
	}

	return true;
}

// dump 14053AD00 / 14053B080 / 14053CB80: a position skill towards the target, with the 0x7A action for the viewport
void COfflineLevelling::UseSkillAtTarget(LPOBJ lpObj, CMagicInf * lpMagic, int iTarget, bool bAction)
{
	BYTE Dir = GetPathPacketDirPos(gObj[iTarget].X - lpObj->X, gObj[iTarget].Y - lpObj->Y);

	if (bAction == true)
	{
		PMSG_ACTIONRESULT pActionResult;

		lpObj->Dir = Dir;
		PHeadSetB((LPBYTE)&pActionResult, S2C_ACTION, sizeof(pActionResult));
		pActionResult.NumberH = SET_NUMBERH(lpObj->m_Index);
		pActionResult.NumberL = SET_NUMBERL(lpObj->m_Index);
		pActionResult.ActionNumber = 0x7A;
		pActionResult.Dir = Dir;
		pActionResult.TargetNumberH = SET_NUMBERH(iTarget);
		pActionResult.TargetNumberL = SET_NUMBERL(iTarget);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pActionResult, sizeof(pActionResult));
	}

	gObjUseSkill.UseSkill(lpObj->m_Index, lpMagic, lpObj->X, lpObj->Y, Dir, 0, iTarget);
}

// dump 14053AFF0: a mana potion when the basic skill needs more mana, then the first monster in skill distance (the dump tries
// the kept target first behind a check folded to return false, so it always searches)
void COfflineLevelling::Hunt(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer)
{
	if (MagicDamageC.SkillGetMana(lpPlayer->wSkillNumber) > lpObj->Mana)
	{
		this->UseManaPotion(lpObj);
	}

	int iTarget = this->FindTarget(lpObj, lpPlayer);

	if (iTarget != -1)
	{
		this->Attack(lpObj, lpPlayer, iTarget);
	}
}

// dump 14053B2E0: the first monster of the viewport inside the skill distance; the character walks towards each one inside the
// helper hunting range from the start position
int COfflineLevelling::FindTarget(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer)
{
	MUHELPER_SETTINGS * lpHelper = &lpObj->m_PlayerData->m_MuHelper;

	for (int i = 0; i < MAX_VIEWPORT; i++)
	{
		if (lpObj->VpPlayer2[i].state == 0 || lpObj->VpPlayer2[i].type != OBJ_MONSTER)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[i].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (this->IsTarget(lpTarget) == false || lpTarget->Type != OBJ_MONSTER)
		{
			continue;
		}

		if (this->SkillDistanceCheck(lpObj->m_Index, tObjNum, lpPlayer->wSkillNumber) == TRUE)
		{
			return tObjNum;
		}

		if (this->InRange(lpTarget->X, lpTarget->Y, lpPlayer->btStartX, lpPlayer->btStartY, lpHelper->btHuntingRange) == true)
		{
			lpPlayer->dwActionTime = GetTickCount();
			this->MoveTo(lpObj, lpTarget->X, lpTarget->Y);
		}
	}

	return -1;
}

// dump 14053AD00: the basic skill on the target (position skills with the action and the monsters around), or walk to it when it
// is out of the skill distance but inside the hunting range
bool COfflineLevelling::Attack(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer, int iTarget)
{
	CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, lpPlayer->wSkillNumber);

	if (lpMagic == NULL || ObjectMaxRange(iTarget) == false)
	{
		return false;
	}

	LPOBJ lpTarget = &gObj[iTarget];

	if (this->IsTarget(lpTarget) == false)
	{
		return false;
	}

	if (this->SkillDistanceCheck(lpObj->m_Index, iTarget, lpMagic->m_Skill) == TRUE)
	{
		lpPlayer->dwActionTime = GetTickCount();

		if (this->GetSkillAttackType(lpPlayer->wSkillNumber) == 0)
		{
			gObjUseSkill.UseSkill(lpObj->m_Index, iTarget, lpMagic);
			return true;
		}

		this->UseSkillAtTarget(lpObj, lpMagic, iTarget, true);

		if (this->IsSingleTargetSkill(lpPlayer->wSkillNumber) == false)
		{
			this->AttackAround(lpObj, lpPlayer->wSkillNumber);
		}

		return true;
	}

	MUHELPER_SETTINGS * lpHelper = &lpObj->m_PlayerData->m_MuHelper;

	if (this->InRange(lpTarget->X, lpTarget->Y, lpPlayer->btStartX, lpPlayer->btStartY, lpHelper->btHuntingRange) == true)
	{
		lpPlayer->dwActionTime = GetTickCount();
		this->MoveTo(lpObj, lpTarget->X, lpTarget->Y);
		return true;
	}

	return false;
}

// dump 14053CB80: the position skill also hits the first 5 monsters around (13 tiles, skill distance); a 6th gets the skill
void COfflineLevelling::AttackAround(LPOBJ lpObj, WORD wSkill)
{
	int iHitCount = 0;

	for (int i = 0; i < MAX_VIEWPORT; i++)
	{
		if (lpObj->VpPlayer2[i].state == 0 || lpObj->VpPlayer2[i].type != OBJ_MONSTER)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[i].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpOther = &gObj[tObjNum];

		if (this->IsTarget(lpOther) == false || gObjCalDistance(lpObj, lpOther) > 13 || this->SkillDistanceCheck(lpObj->m_Index, tObjNum, wSkill) == FALSE)
		{
			continue;
		}

		CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, wSkill);

		if (lpMagic == NULL)
		{
			g_Log.Add("[Off-Level][%s][%s] Skill %d not found", lpObj->AccountID, lpObj->Name, wSkill);
			return;
		}

		if (++iHitCount > 5)
		{
			this->UseSkillAtTarget(lpObj, lpMagic, tObjNum, false);
			return;
		}

		gObjAttack(lpObj, lpOther, lpMagic, TRUE, 1, 0, FALSE, 0, 0);
	}
}

// dump 14053B080: Summoner Drain Life (462 / 458 / 214) on the first monster in skill distance, with a mana potion when needed
void COfflineLevelling::DrainLife(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer, WORD wSkill)
{
	if (lpObj->Class != CLASS_SUMMONER)
	{
		return;
	}

	if (MagicDamageC.SkillGetMana(wSkill) > lpObj->Mana)
	{
		this->UseManaPotion(lpObj);
	}

	for (int i = 0; i < MAX_VIEWPORT; i++)
	{
		if (lpObj->VpPlayer2[i].state == 0 || lpObj->VpPlayer2[i].type != OBJ_MONSTER)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[i].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (this->IsTarget(lpTarget) == false || lpTarget->Type != OBJ_MONSTER)
		{
			continue;
		}

		CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, wSkill);

		if (lpMagic == NULL)
		{
			g_Log.Add("[Off-Level][%s][%s](%d) SkillId: %d not found", lpObj->AccountID, lpObj->Name, lpObj->m_Index, wSkill);
			return;
		}

		if (this->SkillDistanceCheck(lpObj->m_Index, tObjNum, lpMagic->m_Skill) == TRUE)
		{
			lpPlayer->dwActionTime = GetTickCount();
			this->UseSkillAtTarget(lpObj, lpMagic, tObjNum, true);
			return;
		}
	}
}

// dump 14053DEE0: the helper buff items and buffs on the character while they are missing, then the party buffs
void COfflineLevelling::UseBuffs(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer)
{
	MUHELPER_SETTINGS * lpHelper = &lpObj->m_PlayerData->m_MuHelper;

	if (lpHelper->bBuffItem == true)
	{
		for (int i = 0; i < MAX_OFFLEVEL_BUFF_ITEM; i++)
		{
			if (lpHelper->wBuffItem[i] == 0xFFFF)
			{
				continue;
			}

			LPBUFF_EFFECT_DATE lpBuff = g_BuffScript.GetBuffDataFromItemCode(lpHelper->wBuffItem[i]);

			if (lpBuff == NULL || gObjCheckUsedBuffEffect(lpObj, lpBuff->BuffIndex) == true)
			{
				continue;
			}

			int iItemCode = ITEMGET(lpBuff->ItemType, lpBuff->ItemIndex);
			int iPos = this->FindInventoryItem(lpObj, 0, iItemCode, iItemCode);

			if (iPos == -1)
			{
				continue;
			}

			if (gObjSearchItemMinus(lpObj, iPos, 1) == FALSE)
			{
				gObjInventoryItemSet(lpObj->m_Index, iPos, 0xFF);
				lpObj->pInventory[iPos].Clear();
				GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
			}

			gObjAddBuffEffect(lpObj, lpBuff->BuffIndex);
		}
	}

	if (lpHelper->bBuff == true)
	{
		for (int i = 0; i < MAX_HELPER_BUFF; i++)
		{
			if (lpHelper->wBuffSkill[i] == 0)
			{
				continue;
			}

			CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, lpHelper->wBuffSkill[i]);

			if (lpMagic == NULL)
			{
				continue;
			}

			if (lpMagic->m_Skill == 2108 || lpMagic->m_Skill == 928)	// Lugard's Protection, while there is no field
			{
				if (ObjectMaxRange(lpObj->m_iLugardFieldIndex) == false)
				{
					gObjUseSkill.UseSkill(lpObj->m_Index, lpMagic, lpObj->X, lpObj->Y, 0, 0, lpObj->m_Index);
				}

				continue;
			}

			if (lpMagic->m_Skill == 2090 || lpMagic->m_Skill == 905 || lpMagic->m_Skill == 906)	// Confusion Stone, while there is no stone
			{
				if (g_ConfusionStone.HasStone(lpObj->m_Index) == false)
				{
					gObjUseSkill.UseSkill(lpObj->m_Index, lpMagic, lpObj->X, lpObj->Y, 0, 0, lpObj->m_Index);
				}

				continue;
			}

			int iBuffIndex = MagicDamageC.GetSkillBuffIndex(lpHelper->wBuffSkill[i]);

			if (iBuffIndex != 0 && gObjCheckUsedBuffEffect(lpObj, iBuffIndex) == false)
			{
				gObjUseSkill.UseSkill(lpObj->m_Index, lpObj->m_Index, lpMagic);
			}
		}
	}

	if (lpObj->PartyNumber < 0)
	{
		return;
	}

	int iDistance = gObjUseSkill.m_SkillData.PartySkillRange;
	bool bPartyClass = this->IsPartyBuffClass(lpObj->Class);

	if (bPartyClass == true)
	{
		if (lpHelper->bParty == false)
		{
			return;
		}

		if (lpHelper->bPartyBuffInterval == true)
		{
			if (GetTickCount() - lpPlayer->dwPartyBuffTime < (DWORD)lpHelper->wPartyBuffInterval * 1000)
			{
				return;
			}

			lpPlayer->dwPartyBuffTime = GetTickCount();
		}

		if (lpHelper->bPartyDistance == true)
		{
			iDistance = lpHelper->btPartyDistance;
		}
	}
	else if (lpHelper->bBuff == false)
	{
		return;
	}

	for (int n = 0; n < MAX_USER_IN_PARTY; n++)
	{
		int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[n];

		if (ObjectMaxRange(iMember) == false || iMember == lpObj->m_Index)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if (lpMember->Live == FALSE || lpMember->MapNumber != lpObj->MapNumber || gObjCalDistance(lpObj, lpMember) > iDistance)
		{
			continue;
		}

		for (int i = 0; i < MAX_HELPER_BUFF; i++)
		{
			WORD wSkill = lpHelper->wBuffSkill[i];

			if (wSkill == 0)
			{
				continue;
			}

			CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, wSkill);

			if (lpMagic == NULL)
			{
				continue;
			}

			int iBuffIndex = MagicDamageC.GetSkillBuffIndex(wSkill);
			bool bMissing = iBuffIndex > 0 && gObjCheckUsedBuffEffect(lpMember, iBuffIndex) == false;

			if (bPartyClass == true)
			{
				if (MagicDamageC.GetSkillDistance(wSkill) != 0 && (lpHelper->bPartyBuffInterval == true || bMissing == true))
				{
					gObjUseSkill.UseSkill(lpObj->m_Index, iMember, lpMagic);
				}
			}
			else if ((MagicDamageC.GetSkillDistance(wSkill) != 0 || this->IsPartyBuffSkill(wSkill) == true) && wSkill != 266 && bMissing == true)
			{
				gObjUseSkill.UseSkill(lpObj->m_Index, iMember, lpMagic);
			}
		}
	}
}

// dump 14053E9C0: life potion; Elf / Lemuria Mage heal and party heal; Summoner Drain Life
void COfflineLevelling::UseHealing(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer)
{
	static const WORD wElfHeal[] = { 1226, 413, 26 };
	static const WORD wLemuriaHeal[] = { 857, 2007 };
	static const WORD wDrainLife[] = { 462, 458, 214 };
	MUHELPER_SETTINGS * lpHelper = &lpObj->m_PlayerData->m_MuHelper;
	int iLifeRate = this->GetLifeRate(lpObj);

	if (lpHelper->bAutoPotion == true && iLifeRate < lpHelper->btPotionRate)
	{
		this->UseLifePotion(lpObj);
	}

	if (lpObj->Class == CLASS_SUMMONER)
	{
		if (lpHelper->bDrainLife == true && iLifeRate < lpHelper->btDrainLifeRate)
		{
			CMagicInf * lpMagic = this->FindFirstMagic(lpObj, wDrainLife, 3);

			if (lpMagic != NULL)
			{
				this->DrainLife(lpObj, lpPlayer, lpMagic->m_Skill);
			}
		}

		return;
	}

	if (lpObj->Class != CLASS_ELF && lpObj->Class != CLASS_LEMURIAMAGE)
	{
		return;
	}

	bool bElf = lpObj->Class == CLASS_ELF;

	if (lpHelper->bAutoHeal == true && iLifeRate < lpHelper->btHealRate)
	{
		CMagicInf * lpMagic = (bElf == true) ? this->FindFirstMagic(lpObj, wElfHeal, 3) : this->FindFirstMagic(lpObj, wLemuriaHeal, 2);

		if (lpMagic != NULL)
		{
			gObjUseSkill.UseSkill(lpObj->m_Index, lpObj->m_Index, lpMagic);
		}
	}

	if (lpHelper->bPartyHeal == false || lpObj->PartyNumber < 0 || lpHelper->wPartyBuffInterval == 0)
	{
		return;
	}

	bool bAlternate = false;	// Elf: the second party heal skill every party buff interval

	if (bElf == true && lpHelper->bAlternatePartyHeal == true && GetTickCount() - lpPlayer->dwPartyHealTime >= (DWORD)lpHelper->wPartyBuffInterval * 1000)
	{
		bAlternate = true;
		lpPlayer->dwPartyHealTime = GetTickCount();
	}

	for (int n = 0; n < MAX_USER_IN_PARTY; n++)
	{
		int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[n];

		if (ObjectMaxRange(iMember) == false || iMember == lpObj->m_Index)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if (lpMember->Live == FALSE || lpMember->MapNumber != lpObj->MapNumber || gObjCalDistance(lpObj, lpMember) > 9 ||
			this->GetLifeRate(lpMember) >= lpHelper->btPartyHealRate)
		{
			continue;
		}

		CMagicInf * lpMagic = NULL;

		if (bElf == true)
		{
			WORD wSkill = lpHelper->wPartyHealSkill[(bAlternate == true) ? 1 : 0];

			if (wSkill == 1226 || wSkill == 413 || wSkill == 26)
			{
				lpMagic = gObjGetMagicSearch(lpObj, wSkill);
			}
		}
		else
		{
			lpMagic = this->FindFirstMagic(lpObj, wLemuriaHeal, 2);
		}

		if (lpMagic != NULL)
		{
			gObjUseSkill.UseSkill(lpObj->m_Index, iMember, lpMagic);
		}
	}
}

// dump 14053EDB0: a life potion (14,0..14,3) of the inventory
void COfflineLevelling::UseLifePotion(LPOBJ lpObj)
{
	int iPos = this->FindInventoryItem(lpObj, INVETORY_WEAR_SIZE, ITEMGET(14,0), ITEMGET(14,3));

	if (iPos != -1)
	{
		PMSG_USEITEM pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		pMsg.inventoryPos = iPos;
		GSProtocol.CGUseItemRecv(&pMsg, lpObj->m_Index);
	}
}

// dump 14053DD80 / 14053DDE0: a mana potion (14,4..14,6), or the elite one (14,71) with the helper option
void COfflineLevelling::UseManaPotion(LPOBJ lpObj)
{
	int iPos = this->FindInventoryItem(lpObj, INVETORY_WEAR_SIZE, ITEMGET(14,4), ITEMGET(14,6));

	if (iPos == -1 && lpObj->m_PlayerData->m_MuHelper.bEliteManaPotion == true)
	{
		iPos = this->FindInventoryItem(lpObj, INVETORY_WEAR_SIZE, ITEMGET(14,71), ITEMGET(14,71));
	}

	if (iPos != -1)
	{
		PMSG_USEITEM pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		pMsg.inventoryPos = iPos;
		GSProtocol.CGUseItemRecv(&pMsg, lpObj->m_Index);
	}
}

// dump 14053DBD0: teleport back to the start position when the character got more than 12 tiles away, and walk back there when it
// did not attack or walk for the helper return time
void COfflineLevelling::ReturnToStart(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer)
{
	if (this->InRange(lpObj->X, lpObj->Y, lpPlayer->btStartX, lpPlayer->btStartY, 12) == false)
	{
		g_Log.Add("[%d][%s][%s][OFF-DEBUG] Re-Set player position CurX[%d] CurY[%d] -> OrgX[%d] OrgY[%d]", lpObj->m_Index, lpObj->AccountID, lpObj->Name,
			lpObj->X, lpObj->Y, lpPlayer->btStartX, lpPlayer->btStartY);
		gObjTeleport(lpObj->m_Index, lpObj->MapNumber, lpPlayer->btStartX, lpPlayer->btStartY);
		gObjMoveDataLoadingOK(lpObj->m_Index);	// no client to answer the teleport
	}

	MUHELPER_SETTINGS * lpHelper = &lpObj->m_PlayerData->m_MuHelper;

	// the dump walks only when both coordinates differ from the start
	if (GetTickCount() - lpPlayer->dwActionTime > (DWORD)lpHelper->wReturnTime * 1000 && lpObj->X != lpPlayer->btStartX && lpObj->Y != lpPlayer->btStartY)
	{
		if (this->MoveTo(lpObj, lpPlayer->btStartX, lpPlayer->btStartY) == true)
		{
			lpPlayer->dwActionTime = GetTickCount();
		}
	}
}

// dump COffLevel main timer 14053A070 (sub_14053AFF0, CheckUseTime, sub_14053C860) and COffLevel::Run 14053B660 (sub_14053DBD0,
// sub_14053DEE0, sub_14053E9C0)
void COfflineLevelling::Process(LPOBJ lpObj)
{
	EnterCriticalSection(&m_OfflevelCriti);
	std::map<int, OFF_LEVEL_PLAYERS>::iterator iter = m_OffPlayerData.find(lpObj->m_Index);

	if (iter == m_OffPlayerData.end())
	{
		LeaveCriticalSection(&m_OfflevelCriti);
		return;
	}

	OFF_LEVEL_PLAYERS * lpPlayer = &iter->second;

	if (lpObj->Live == FALSE || lpObj->m_bOffLevel == false)
	{
		LeaveCriticalSection(&m_OfflevelCriti);
		return;
	}

	if (lpPlayer->iMode == OFFLEVEL_MODE_ATTACK)
	{
		this->Hunt(lpObj, lpPlayer);
	}

	this->CheckItems(lpObj);
	this->ReturnToStart(lpObj, lpPlayer);
	this->UseBuffs(lpObj, lpPlayer);
	this->UseHealing(lpObj, lpPlayer);

	LeaveCriticalSection(&m_OfflevelCriti);
}

// dump gObjUserDie (PK_CONFIG::GetItemDropRate 14066A2AA): DisconnectAfterDeath leaves the off state, StayInSafeZoneAfterDeath keeps
// the character offline in the safe zone without hunting; else it keeps hunting and the respawn is teleported back to the start
void COfflineLevelling::PlayerDie(LPOBJ lpObj)
{
	if (lpObj->m_bOffLevel == false)
	{
		return;
	}

	if (this->m_General.DisconnectAfterDeath == true)
	{
		lpObj->m_bOff = false;
		lpObj->m_bOffLevel = false;
		g_Log.Add("[Off-Level][%s][%s] Player died, DisconnectAfterDeath is 1, removed from Off-State", lpObj->AccountID, lpObj->Name);
	}
	else if (this->m_General.StayInSafeZoneAfterDeath == true)
	{
		if (g_ConfigRead.offtrade.MaxTime != -1)	// it stays as an off-trader: the OffTrade MaxTime counts from 3 s later
		{
			lpObj->m_dwOffTime = GetTickCount64() + 3000;
		}

		lpObj->m_bOffLevel = false;
		g_Log.Add("[Off-Level][%s][%s] Player died, StayInSafeZoneAfterDeath is 1, switched to Zombie state", lpObj->AccountID, lpObj->Name);
	}
}

// dump COffLevel::ChargePlayer 14053B4E0
bool COfflineLevelling::ChargePlayer(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER)
		return false;

	int iCoinType = this->m_General.CoinType;
	int iCoinValue = this->m_General.CoinValue;

	if (lpObj->MapNumber < MAX_OFFLEVEL_MAP && this->m_PerMapAttr[lpObj->MapNumber].CoinType != -1)
	{
		iCoinType = this->m_PerMapAttr[lpObj->MapNumber].CoinType;
		iCoinValue = this->m_PerMapAttr[lpObj->MapNumber].CoinValue;
	}

	switch (iCoinType)
	{
		case 0:
			if (lpObj->m_PlayerData->Money < iCoinValue)	return false;
			lpObj->m_PlayerData->Money -= iCoinValue;
			return true;
		case 1:
		case 2:
			// dump 14053B4E0: CGMMng::CoinCheck 1402D3610 (with its message) and CoinCharge 1402D3700 of coin CoinType - 1
			if (cManager.CoinCheck(lpObj->m_Index, iCoinType - 1, iCoinValue, false) == false)	return false;
			cManager.CoinCharge(lpObj->m_Index, iCoinType - 1, iCoinValue, "COffLevel::ChargePlayer", 0);
			return true;
	}

	return false;
}

// dump COffLevel::Run 14053B660: charge every ChargeInterval, stop out of the Timing hours or the max duration
void COfflineLevelling::Run()
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	if (this->b_Enabled == false)
	{
		return;
	}

	std::vector<int> vtRemove;

	EnterCriticalSection(&this->m_OfflevelCriti);

	for(std::map<int, OFF_LEVEL_PLAYERS>::iterator iter = m_OffPlayerData.begin(); iter != m_OffPlayerData.end(); iter++)
	{
		LPOBJ lpObj = &gObj[iter->second.aIndex];

		if (lpObj->m_bOffLevel == false || lpObj->m_bOff == false)	// stopped, or offline in the safe zone after death
		{
			vtRemove.push_back(iter->second.aIndex);
			continue;
		}

		// dump 14053B660: a failed charge or the end of the open period only clears m_bOff (logged); the next pass removes the user
		if (GetTickCount() - iter->second.dwChargeTime > this->m_General.ChargeInterval * 1000)
		{
			iter->second.dwChargeTime = GetTickCount();

			if (this->ChargePlayer(lpObj->m_Index) == false)
			{
				lpObj->m_bOff = false;
				g_Log.Add("[Off-Level][%s][%s](%d) Not enough money -> Removed from off-levelling mode", lpObj->AccountID, lpObj->Name, lpObj->m_Index);
				continue;
			}
		}

		if (this->CheckTiming() == false)
		{
			lpObj->m_bOff = false;
			g_Log.Add("[Off-Level][%s][%s](%d) Open period is over -> Removed from off-levelling mode", lpObj->AccountID, lpObj->Name, lpObj->m_Index);
		}
	}

	LeaveCriticalSection(&this->m_OfflevelCriti);

	// dump 14053B660: an off-level user with m_bOff cleared leaves the mode and is disconnected (DeleteUser with 1)
	for (size_t i = 0; i < vtRemove.size(); i++)
	{
		if (gObj[vtRemove[i]].m_bOffLevel == true)
		{
			this->DeleteUser(vtRemove[i], "COffLevel::Run", true);
		}
		else
		{
			this->DeleteUser(vtRemove[i]);
		}
	}

	for (std::map<int, OFF_LEVEL_PLAYERS>::iterator iter = m_OffPlayerData.begin(); iter != m_OffPlayerData.end(); )
	{
		int aIndex = iter->first;
		iter++;
		this->CheckUseTime(aIndex);
	}
}

int COfflineLevelling::GetOffLevelerCount()
{
	int counter = 0;

	for(int i=g_ConfigRead.server.GetObjectStartUserIndex();i<g_ConfigRead.server.GetObjectMax();i++)
	{
		if(gObj[i].Connected == 3 && gObj[i].Type == OBJ_USER && gObj[i].m_bOffLevel )
		{
			counter++;
		}
	}

	return counter;
}

// dump COffLevel::CheckUseTime 14053BFA0
bool COfflineLevelling::CheckUseTime(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	DWORD dwMaxHours = (g_VipSystem.IsVipUser(lpObj) == false) ? this->m_General.MaxDuration : this->m_General.MaxVipDuration;	// 1404B65B0

	if (dwMaxHours == 0 || lpObj->m_dwOffTime == 0)
	{
		return false;
	}

	DWORD64 useTime = GetTickCount64() - lpObj->m_dwOffTime;

	if (useTime > (DWORD64)dwMaxHours * 3600000)
	{
		// dump 14053BFA0: logged (the hours as ms, 1404B65F0 type), then out of the mode and disconnected
		g_Log.Add("[Off-Level][%s][%s](%d) Exceed Max Time of using OffLevel [Hours: %d] [Vip: %d]", lpObj->AccountID, lpObj->Name, aIndex,
			dwMaxHours * 3600000, g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType));
		this->DeleteUser(aIndex, "COffLevel::CheckUseTime", true);
	}

	return true;
}

// dump 14053C7C0
bool COfflineLevelling::CheckTiming()
{
	SYSTEMTIME tm;
	GetLocalTime(&tm);

	int iNow = tm.wHour * 60 + tm.wMinute;

	return iNow >= this->m_Timing.wStartHour * 60 + this->m_Timing.wStartMinute && iNow <= this->m_Timing.wEndHour * 60 + this->m_Timing.wEndMinute;
}

// dump 14053C0D0: the name with the SearchTag texts (level, skill, luck, option, sockets) has to contain one of the helper extra items
bool COfflineLevelling::IsExtraItem(LPOBJ lpObj, CMapItem * lpItem)
{
	std::string strName = lpItem->GetName();

	if (lpItem->m_Level > 0)
	{
		char szLevel[8];
		sprintf(szLevel, "%d", lpItem->m_Level);
		strName += this->m_PickItemSettings.strTag[OFFLEVEL_TAG_LEVEL] + szLevel;
	}

	if (lpItem->m_Option1 != 0)	strName += this->m_PickItemSettings.strTag[OFFLEVEL_TAG_SKILL];
	if (lpItem->m_Option2 != 0)	strName += this->m_PickItemSettings.strTag[OFFLEVEL_TAG_LUCK];
	if (lpItem->m_Option3 != 0)	strName += this->m_PickItemSettings.strTag[OFFLEVEL_TAG_OPTION];

	// dump 14053C4D5: the number of socket slots (1406BD7B0, open or with a seed sphere), also for the pentagrams (errtel slots)
	int iSocketCount = GetItemSocketSlotCount(lpItem);

	if (g_PentagramSystem.IsKindPentagram(lpItem->m_Type) == true || iSocketCount != 0)
	{
		char szCount[8];
		sprintf(szCount, "%d", iSocketCount);
		strName += this->m_PickItemSettings.strTag[OFFLEVEL_TAG_SOCKET] + szCount;
	}

	for (size_t i = 0; i < strName.size(); i++)	strName[i] = tolower((unsigned char)strName[i]);

	for (int i = 0; i < MAX_HELPER_EXTRA_ITEM; i++)
	{
		std::string strExtra = lpObj->m_PlayerData->m_MuHelper.szExtraItem[i];

		if (strExtra.empty() == true)	continue;

		for (size_t n = 0; n < strExtra.size(); n++)	strExtra[n] = tolower((unsigned char)strExtra[n]);

		if (strName.find(strExtra) != std::string::npos)	return true;
	}

	return false;
}

// dump 14053C0D0: the items of the viewport the helper settings pick
void COfflineLevelling::CheckAndPickUpItem(int aIndex, CMapItem* cMapItem, short tObjNum)
{
	LPOBJ lpObj = &gObj[aIndex];
	MUHELPER_SETTINGS * lpHelper = &lpObj->m_PlayerData->m_MuHelper;

	if (this->m_PickItemSettings.bPickUpItems == false || lpHelper->bLoaded == false)
	{
		return;
	}

	if (this->m_PickItemSettings.bIgnoreList == true)
	{
		for (int i = 0; i < this->m_PickItemSettings.iIgnoreCount; i++)
		{
			if (this->m_PickItemSettings.wIgnoreItem[i] == cMapItem->m_Type)	return;
		}
	}

	if (this->InRange(lpObj->X, lpObj->Y, cMapItem->px, cMapItem->py, lpHelper->btObtainRange) == false)
	{
		return;
	}

	bool bTakeItem = false;
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(cMapItem->m_Type);

	// dump 14053C16F: "all near" takes every item but the Zen; the Zen only with the selected items and its flag, and in a party
	// with a 1 / members chance (14053C1A9), so the helpers of the members do not all run to it
	if (lpHelper->bPickAllNear == true)
	{
		bTakeItem = cMapItem->m_Type != ITEMGET(14,15);
	}
	else if (lpHelper->bPickSelected == false)
	{
		return;
	}
	else if (lpHelper->bPickZen == true && cMapItem->m_Type == ITEMGET(14,15))
	{
		if (lpObj->PartyNumber >= 0)
		{
			int iPartyCount = gParty.GetCount(lpObj->PartyNumber);

			if (iPartyCount <= 0 || rand() % 100 >= 100 / iPartyCount)
			{
				return;
			}
		}

		bTakeItem = true;
	}
	else
	{
		bTakeItem = (lpHelper->bPickJewel == true && lpAttr != NULL && lpAttr->ItemKindA == 9) ||
			(lpHelper->bPickAncient == true && cMapItem->IsSetItem() != 0) ||
			(lpHelper->bPickExcellent == true && cMapItem->IsExtItem() != 0) ||
			(lpHelper->bPickMuun == true && lpAttr != NULL && lpAttr->ItemKindA == 11) ||
			(lpHelper->bPickExtra == true && this->IsExtraItem(lpObj, cMapItem) == true);
	}

	if (bTakeItem == false)
	{
		return;
	}

	if (IsEventItem(cMapItem->m_Type) == TRUE)
	{
		PMSG_EVENTITEM_GETREQUEST pMsg;
		pMsg.NumberH = SET_NUMBERH(tObjNum);
		pMsg.NumberL = SET_NUMBERL(tObjNum);
		GSProtocol.CGEventItemGetRequest(&pMsg, aIndex);
	}
	else if (g_CMuunSystem.IsMuunItem(cMapItem->m_Type) == true)
	{
		PMSG_MUUNITEM_GETREQUEST pMsg;
		pMsg.NumberH = SET_NUMBERH(tObjNum);
		pMsg.NumberL = SET_NUMBERL(tObjNum);
		GSProtocol.CGMuunItemGetRequest(&pMsg, aIndex);
	}
	else
	{
		PMSG_ITEMGETREQUEST pItemGetReq;
		pItemGetReq.NumberH = SET_NUMBERH(tObjNum);
		pItemGetReq.NumberL = SET_NUMBERL(tObjNum);
		GSProtocol.CGItemGetRequest(&pItemGetReq, aIndex);
	}
}

// dump 14053C860: helper RepairItem on the worn items, Jewel of Life on the muuns without energy, Jewel of Bless on the mount
void COfflineLevelling::CheckItems(LPOBJ lpObj)
{
	MUHELPER_SETTINGS * lpHelper = &lpObj->m_PlayerData->m_MuHelper;

	if (lpHelper->bRepair == true)
	{
		for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
		{
			CItem * lpItem = &lpObj->pInventory[i];

			if (lpItem->IsItem() == FALSE || lpItem->m_Durability >= lpItem->m_BaseDurability)
			{
				continue;
			}

			if (IsCashItem(lpItem->m_Type) == TRUE || IsPremiumItem(lpItem->m_Type) == TRUE || lpItem->IsPeriodItem() == TRUE ||
				lpItem->IsPeriodItemExpire() == TRUE || g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type))
			{
				continue;
			}

			int iType = lpItem->m_Type;

			if ((iType == ITEMGET(13,20) && lpItem->m_Level <= 2) || (iType == ITEMGET(12,26) && lpItem->m_Level >= 1 && lpItem->m_Level <= 5) ||
				iType == ITEMGET(13,4) || iType == ITEMGET(13,5) || (iType >= ITEMGET(13,37) && iType <= ITEMGET(13,42)) || iType == ITEMGET(13,51) ||
				iType == ITEMGET(13,64) || iType == ITEMGET(13,65) || iType == ITEMGET(13,67) || iType == ITEMGET(13,70) ||
				(iType >= ITEMGET(13,76) && iType <= ITEMGET(13,78)) || iType == ITEMGET(13,80) || iType == ITEMGET(13,106) ||
				iType == ITEMGET(13,123) || iType == ITEMGET(13,166) || IsRepairItem(iType) == FALSE)
			{
				continue;
			}

			GSProtocol.ItemDurRepaire(lpObj, lpItem, i, 1);
		}
	}

	if (lpHelper->bMuunEnergy == true)
	{
		for (int i = 0; i < 3; i++)
		{
			if (lpObj->pMuunInventory[i].IsItem() == FALSE || lpObj->pMuunInventory[i].m_Durability > 2.0f)
			{
				continue;
			}

			int iPos = this->FindInventoryItem(lpObj, 0, ITEMGET(14,16), ITEMGET(14,16));

			if (iPos == -1)
			{
				break;
			}

			PMSG_USEITEM_MUUN_INVEN pMsg;

			memset(&pMsg, 0, sizeof(pMsg));
			pMsg.inventoryPos = iPos;
			pMsg.invenrotyTarget = i;
			pMsg.btItemUseType = 3;
			g_CMuunSystem.CGMuunInventoryUseItemRecv(&pMsg, lpObj->m_Index);
		}
	}

	if (lpHelper->bMountBless == true && lpObj->m_btInvenPetPos < MAIN_INVENTORY_SIZE)
	{
		BYTE btPetPos = lpObj->m_btInvenPetPos;

		if (lpObj->pInventory[btPetPos].IsItem() == TRUE && GetItemKindB(lpObj->pInventory[btPetPos].m_Type) == ITEM_KIND_B_RIDE_PET)
		{
			int iPos = this->FindInventoryItem(lpObj, 0, ITEMGET(14,13), ITEMGET(14,13));

			if (iPos != -1)
			{
				PMSG_USEITEM pMsg;

				memset(&pMsg, 0, sizeof(pMsg));
				pMsg.inventoryPos = iPos;
				pMsg.invenrotyTarget = btPetPos;
				GSProtocol.CGUseItemRecv(&pMsg, lpObj->m_Index);
			}
		}
	}
}
