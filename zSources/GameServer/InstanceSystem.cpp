// InstanceSystem.cpp: instance maps of the instance server (see InstanceSystem.h)
#include "stdafx.h"
#include "InstanceSystem.h"
#include "GameMain.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "pugixml.hpp"

InstanceSystemInfo g_InstanceSystemInfo;
InstanceSystemMgr *g_InstanceSystemMgr = NULL;

BOOL IsInstanceSystemServer()
{
	return g_ConfigRead.server.GetServerType() == SERVER_INSTANCE;
}

// S22 IGC.GameServer_R_dump.exe sub_14043E3A0: the dump looks the map up in the 1000 map ranges of InstanceSystem.xml and logs a
// map out of all of them; the port numbers the instances INSTANCE_MAP_BASE + slot
int GetInstanceIndexFromMapNumber(int iMapNumber, int &nInstanceIdx)
{
	if (IS_INSTANCE_MAP(iMapNumber) == false)
	{
		g_Log.Add("[INSTANCE][ERROR] Failed, Resolution MapNum -> InstanceIndex. (%d)", iMapNumber);
		return EN_INSTANCE_ERROR_NOT_FOUND_INSTANCE_SYSTEM_INFO;
	}

	nInstanceIdx = iMapNumber - INSTANCE_MAP_BASE;
	return EN_INSTANCE_ERROR_NONE;
}

// local integration: the dump tests the S22 map number ranges directly (IsLabyrinthInstanceMap 140443010 ...), so a map out of
// the instances answers NONE here without the resolution log
int GetInstanceContentsType(int iMapNumber)
{
	int nInstanceIdx = -1;

	if (IS_INSTANCE_MAP(iMapNumber) == false)
	{
		return EN_INSTANCE_CONTENTS_TYPE_NONE;
	}

	if (g_InstanceSystemMgr == NULL || GetInstanceIndexFromMapNumber(iMapNumber, nInstanceIdx) != EN_INSTANCE_ERROR_NONE)
	{
		return EN_INSTANCE_CONTENTS_TYPE_NONE;
	}

	InstanceObject * lpInstance = g_InstanceSystemMgr->GetInstanceObject(nInstanceIdx);
	return lpInstance != NULL ? lpInstance->GetContentsType() : EN_INSTANCE_CONTENTS_TYPE_NONE;
}

int GetInstanceMapNumber(int nInstanceIdx)
{
	return INSTANCE_MAP_BASE + nInstanceIdx;
}

bool IsLabyrinthInstanceMap(int iMapNumber)
{
	return GetInstanceContentsType(iMapNumber) == EN_INSTANCE_CONTENTS_TYPE_LABYRINTH;
}

bool Is4thQuestInstanceMap(int iMapNumber)
{
	return GetInstanceContentsType(iMapNumber) == EN_INSTANCE_CONTENTS_TYPE_4TH_QUEST;
}

bool IsGaionInstanceMap(int iMapNumber)
{
	int iContentsType = GetInstanceContentsType(iMapNumber);

	return iContentsType >= EN_INSTANCE_CONTENTS_TYPE_GAION_1 && iContentsType <= EN_INSTANCE_CONTENTS_TYPE_GAION_4;
}

bool Is5thQuestInstanceMap(int iMapNumber)
{
	return GetInstanceContentsType(iMapNumber) == EN_INSTANCE_CONTENTS_TYPE_5TH_QUEST;
}

// dump 14043D340: the client sees the base map of the instance (Labyrinth 115, 4th / 5th quest 121)
BYTE GetClientMapNumber(int iMapNumber)
{
	if (IS_INSTANCE_MAP(iMapNumber) && g_InstanceSystemMgr != NULL)
	{
		InstanceObject *lpInstance = g_InstanceSystemMgr->GetInstanceObject(iMapNumber - INSTANCE_MAP_BASE);

		if (lpInstance != NULL && lpInstance->GetBaseMapNumber() >= 0)
		{
			return (BYTE)lpInstance->GetBaseMapNumber();
		}
	}

	return (BYTE)iMapNumber;
}

InstanceObject::InstanceObject()
{
	this->m_nMapSlot = -1;
	this->m_nState = EN_INSTANCE_STATE_NOT_USING;
	this->m_nContentsType = EN_INSTANCE_CONTENTS_TYPE_NONE;
	this->m_nBaseMapNumber = -1;
	this->m_nOwnerIndex = -1;
	memset(this->m_szOwnerName, 0, sizeof(this->m_szOwnerName));
	this->m_nMaxUserCount = 0;
	this->m_nMaxMonsterCount = 0;
	this->m_tAllocTime = 0;
}

// S22 IGC.GameServer_R_dump.exe sub_14043D560: the monsters and the map items of the instance are deleted, then the object +0x48
// (the per-instance map object the dump allocates, deleted through its virtual destructor) and the user / monster containers.
// Port: the instance map is the MapC slot m_nMapSlot owned by MapC, so there is no +0x48 object to free; m_vecMonsterInfo only
// holds monsters still alive (ClearInfo empties it after deleting them), so no monster is deleted twice. The manager is created
// once (GameMain, new InstanceSystemMgr) and never deleted, so this runs at most at process exit.
InstanceObject::~InstanceObject()
{
	this->DeleteAllMonster();
	this->DeleteAllMapItem();
}

void InstanceObject::ClearInfo()
{
	this->DeleteAllMonster();
	this->DeleteAllMapItem();

	this->m_nState = EN_INSTANCE_STATE_NOT_USING;
	this->m_nContentsType = EN_INSTANCE_CONTENTS_TYPE_NONE;
	this->m_nBaseMapNumber = -1;
	this->m_nOwnerIndex = -1;
	memset(this->m_szOwnerName, 0, sizeof(this->m_szOwnerName));
	this->m_nMaxUserCount = 0;
	this->m_nMaxMonsterCount = 0;
	this->m_mapUserInfo.clear();
	this->m_vecMonsterInfo.clear();
	this->m_tAllocTime = 0;
}

int InstanceObject::AddUserInfo(int nUserIndex, const char *szUserName)
{
	if (nUserIndex < g_ConfigRead.server.GetObjectStartUserIndex() || nUserIndex >= g_ConfigRead.server.GetObjectMax())
	{
		g_Log.Add("[INSTANCE][FATAL] Out of range, user index value.(%d) - AddUser", nUserIndex);
		return EN_INSTANCE_ERROR_OUT_OF_RANGE_USER_INDEX;
	}

	if (szUserName == NULL)
	{
		g_Log.Add("[INSTANCE][FATAL] User name argument is null. - AddUser");
		return EN_INSTANCE_ERROR_USER_NAME_IS_NULL;
	}

	std::map<std::string, int>::iterator it = this->m_mapUserInfo.find(szUserName);

	if (it != this->m_mapUserInfo.end())
	{
		if (it->second == nUserIndex)
		{
			g_Log.Add("[INSTANCE][WARN] Already in user info(map). (%d)(%s)", nUserIndex, szUserName);
			return EN_INSTANCE_ERROR_ALREADY_IN_MAP_USER;
		}

		g_Log.Add("[INSTANCE][WARN] Already in user, can't match user index.(%d -> %d)(%s)", it->second, nUserIndex, szUserName);
		it->second = nUserIndex;
		return EN_INSTANCE_ERROR_NONE;
	}

	this->m_mapUserInfo.insert(std::pair<std::string, int>(szUserName, nUserIndex));
	return EN_INSTANCE_ERROR_NONE;
}

int InstanceObject::AddMonsterInfo(int nMonsterIndex)
{
	if (nMonsterIndex < 0 || nMonsterIndex >= g_ConfigRead.server.GetObjectMaxMonster())
	{
		g_Log.Add("[INSTANCE][FATAL] Monster index is invalid.(%d) - AddMonster", nMonsterIndex);
		return EN_INSTANCE_ERROR_OUT_OF_RANGE_MONSTER_INDEX;
	}

	for (size_t i = 0; i < this->m_vecMonsterInfo.size(); i++)
	{
		if (this->m_vecMonsterInfo[i] == nMonsterIndex)
		{
			g_Log.Add("[INSTANCE][FATAL] monster index, Already in.(%d)", nMonsterIndex);
			return EN_INSTANCE_ERROR_ALREADY_IN_MAP_MONSTER_INDEX;
		}
	}

	this->m_vecMonsterInfo.push_back(nMonsterIndex);
	g_Log.Add("[INSTANCE][DEBUG] Add instance monster.(%d)", nMonsterIndex);	// dump 14043D9FE
	return EN_INSTANCE_ERROR_NONE;
}

int InstanceObject::DeleteAllMonster()
{
	for (size_t i = 0; i < this->m_vecMonsterInfo.size(); i++)
	{
		int nIndex = this->m_vecMonsterInfo[i];

		gObjViewportListProtocolDestroy(&gObj[nIndex]);
		gObjViewportClose(&gObj[nIndex]);
		gObjDel(nIndex);
	}

	this->m_vecMonsterInfo.clear();
	return EN_INSTANCE_ERROR_NONE;
}

// S22 IGC.GameServer_R_dump.exe sub_14043DB80: log, then the map items are cleared at once (MapClass::ClearAllItem 14050A7F0)
int InstanceObject::DeleteAllMapItem()
{
	g_Log.Add("[INSTANCE][INFO] Delete all instance map item, dropped.");

	if (this->m_nMapSlot >= 0)
	{
		MapC[this->m_nMapSlot].ClearAllItem();
	}

	return EN_INSTANCE_ERROR_NONE;
}

int InstanceObject::RegisterInstanceObject(int aIndex, const char *szName, int nContentsType, int nBaseMapNumber, WORD nAvailableUserCount, WORD nAvailableMonsterCount)
{
	this->m_nState = EN_INSTANCE_STATE_RESERVED;
	this->m_nContentsType = nContentsType;
	this->m_nBaseMapNumber = nBaseMapNumber;
	this->m_nOwnerIndex = aIndex;
	strncpy(this->m_szOwnerName, szName, MAX_ACCOUNT_LEN);
	this->m_nMaxUserCount = nAvailableUserCount;
	this->m_nMaxMonsterCount = nAvailableMonsterCount;

	this->AddUserInfo(aIndex, szName);
	this->m_tAllocTime = time(NULL);

	g_Log.Add("[INSTANCE] Register instance object by %s(%d), ContentsType:%d, (RU %d / RM %d)", szName, aIndex, nContentsType, nAvailableUserCount, nAvailableMonsterCount);
	return EN_INSTANCE_ERROR_NONE;
}

// the map slot gets the terrain of the base map again (the contents open / close its areas on it)
void InstanceObject::MakeInstanceMapInfo()
{
	if (this->m_nMapSlot < 0 || MAX_MAP_RANGE(this->m_nBaseMapNumber) == FALSE || this->m_nBaseMapNumber >= MAX_NUMBER_MAP)
	{
		return;
	}

	char szPath[MAX_PATH] = { 0 };
	_snprintf(szPath, sizeof(szPath) - 1, "%s", g_ConfigRead.GetPath((LPSTR)std::string("\\Map\\Terrains\\").append(g_szMapAttrFile[this->m_nBaseMapNumber]).c_str()));	// S22: <IGCData>\Map\Terrains\%s (dump 0x140A245F8)

	if (MapC[this->m_nMapSlot].m_cItem == NULL)
	{
		MapC[this->m_nMapSlot].ItemInit();
	}

	MapC[this->m_nMapSlot].LoadMapAttr(szPath, this->m_nMapSlot);
}

InstanceSystemInfo::InstanceSystemInfo()
{
}

InstanceSystemInfo::~InstanceSystemInfo()
{
}

// dump 14043E9B0 (Data\InstanceSystem.xml)
void InstanceSystemInfo::Load(const char *lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[INSTANCE][FATAL] %s File Load Error (%s)", lpszFileName, res.description());
		return;
	}

	this->m_mapInstanceSystemInfo.clear();

	for (pugi::xml_node inst = file.child("InstanceSystem").child("Instance"); inst; inst = inst.next_sibling("Instance"))
	{
		_INSTANCE_SYSTEM_INFO Info;

		Info.nContentsType = inst.attribute("Type").as_int();

		if (Info.nContentsType <= EN_INSTANCE_CONTENTS_TYPE_NONE || Info.nContentsType >= EN_INSTANCE_CONTENTS_TYPE_END)
		{
			g_Log.MsgBox("[INSTANCE][FATAL] %s File Load Error -> Invalid Contents Type (%d)", lpszFileName, Info.nContentsType);	// dump 14043E189
			break;
		}

		Info.nMapNumber = inst.attribute("MapNumber").as_int();
		Info.nAvailableUser = inst.attribute("AvailableUser").as_int();
		Info.nAvailableMonster = inst.attribute("AvailableMonster").as_int();

		this->m_mapInstanceSystemInfo[Info.nContentsType] = Info;
	}
}

int InstanceSystemInfo::GetInstanceSystemInfo(int nContentsType, _INSTANCE_SYSTEM_INFO &stInstanceSystemInfo)
{
	std::map<int, _INSTANCE_SYSTEM_INFO>::iterator it = this->m_mapInstanceSystemInfo.find(nContentsType);

	if (it == this->m_mapInstanceSystemInfo.end())
	{
		return EN_INSTANCE_ERROR_NOT_FOUND_INSTANCE_SYSTEM_INFO;
	}

	stInstanceSystemInfo = it->second;
	return EN_INSTANCE_ERROR_NONE;
}

InstanceCounter g_InstanceCounter;

InstanceCounter::InstanceCounter()
{
	this->m_nUsingInstanceObj = 0;
	this->m_nReservedUser = 0;
	this->m_nReservedMonster = 0;
}

// dump 14043E4C0
int InstanceCounter::CheckAvailableInstanceCounter(int nRequestUser, int nRequestMonster)
{
	if (this->m_nUsingInstanceObj >= 1000)
	{
		g_Log.Add("[INSTANCE][FATAL] Instance counter, over the using MAX instance object.(%d)", this->m_nUsingInstanceObj);
		return EN_INSTANCE_ERROR_EXCEED_INSTANCE_OBJECT;
	}

	g_Log.Add("[INSTANCE] [COUNT][%s](#1) gUserCnt(%d), gMonCnt(%d), Reserved User(%d), Reserved Mon(%d), Req User(%d), Req Mon(%d)",
		"InstanceCounter::CheckAvailableInstanceCounter", gObjCount, gObjMonCount, this->m_nReservedUser, this->m_nReservedMonster, nRequestUser, nRequestMonster);

	if (this->m_nReservedMonster < gObjMonCount)
	{
		this->m_nReservedMonster = gObjMonCount;
	}

	if (this->m_nReservedUser + nRequestUser >= g_ConfigRead.server.GetObjectMaxUser() || this->m_nReservedUser + nRequestUser >= 1000)
	{
		g_Log.Add("[INSTANCE][WARN] Instance counter, over the user count.(Reserve:%d)(Request:%d)(%d)(%d)",
			this->m_nReservedUser, nRequestUser, g_ConfigRead.server.GetObjectMaxUser(), 1000);
		return EN_INSTANCE_ERROR_EXCEED_INSTANCE_USER_COUNT;
	}

	if (this->m_nReservedMonster + nRequestMonster >= g_ConfigRead.server.GetObjectMaxMonster())
	{
		g_Log.Add("[INSTANCE][WARN] Instance counter, over the monster count.(Reserve:%d)(Request:%d)", this->m_nReservedMonster, nRequestMonster);
		return EN_INSTANCE_ERROR_EXCEED_INSTANCE_MONSTER_COUNT;
	}

	return EN_INSTANCE_ERROR_NONE;
}

// dump 14043E630 (+ 14043E8B0)
void InstanceCounter::IncInstanceCounter(int nRequestUser, int nRequestMonster)
{
	g_Log.Add("[INSTANCE] [COUNT][%s](#1) gUserCnt(%d), gMonCnt(%d), Reserved User(%d), Reserved Mon(%d), Req User(%d), Req Mon(%d)",
		"InstanceCounter::IncInstanceCounter", gObjCount, gObjMonCount, this->m_nReservedUser, this->m_nReservedMonster, nRequestUser, nRequestMonster);

	this->m_nReservedUser += nRequestUser;
	this->m_nReservedMonster += nRequestMonster;

	if (this->m_nReservedUser > g_ConfigRead.server.GetObjectMaxUser() || this->m_nReservedUser > 1000)
	{
		g_Log.Add("[INSTANCE][FATAL] Instance counter, over the user count.(Reserve:%d)(%d)(%d)", this->m_nReservedUser, g_ConfigRead.server.GetObjectMaxUser(), 1000);
	}

	if (this->m_nReservedMonster > g_ConfigRead.server.GetObjectMaxMonster())
	{
		g_Log.Add("[INSTANCE][FATAL] Instance counter, over the monster count.(Reserve:%d)", this->m_nReservedMonster);
	}

	g_Log.Add("[INSTANCE] [COUNT][%s](#2) gUserCnt(%d), gMonCnt(%d), Reserved User(%d), Reserved Mon(%d), Req User(%d), Req Mon(%d)",
		"InstanceCounter::IncInstanceCounter", gObjCount, gObjMonCount, this->m_nReservedUser, this->m_nReservedMonster, nRequestUser, nRequestMonster);

	this->m_nUsingInstanceObj++;
}

// dump 14043E780 (+ 14043E8C0)
void InstanceCounter::DecInstanceCounter(int nRequestUser, int nRequestMonster)
{
	g_Log.Add("[INSTANCE] [COUNT][%s](#1) gUserCnt(%d), gMonCnt(%d), Reserved User(%d), Reserved Mon(%d), Req User(%d), Req Mon(%d)",
		"InstanceCounter::DecInstanceCounter", gObjCount, gObjMonCount, this->m_nReservedUser, this->m_nReservedMonster, nRequestUser, nRequestMonster);

	this->m_nReservedUser -= nRequestUser;
	this->m_nReservedMonster -= nRequestMonster;

	if (this->m_nReservedUser < 0 || this->m_nReservedMonster < 0)
	{
		g_Log.Add("[INSTANCE][FATAL] Instance counter is error.(RU:%d)(RM:%d)", this->m_nReservedUser, this->m_nReservedMonster);
	}

	if (this->m_nReservedUser < 0)
	{
		this->m_nReservedUser = 0;
	}

	if (this->m_nReservedMonster < 0)
	{
		this->m_nReservedMonster = 0;
	}

	g_Log.Add("[INSTANCE] [COUNT][%s](#2) gUserCnt(%d), gMonCnt(%d), Reserved User(%d), Reserved Mon(%d), Req User(%d), Req Mon(%d)",
		"InstanceCounter::DecInstanceCounter", gObjCount, gObjMonCount, this->m_nReservedUser, this->m_nReservedMonster, nRequestUser, nRequestMonster);

	this->m_nUsingInstanceObj--;

	if (this->m_nUsingInstanceObj < 0)
	{
		g_Log.Add("[INSTANCE][FATAL] Instance counter is minus value. (%d)", this->m_nUsingInstanceObj);
		this->m_nUsingInstanceObj = 0;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14043E620: instance objects in use (140D6E678)
int InstanceCounter::GetUsingInstanceObj()
{
	return this->m_nUsingInstanceObj;
}

InstanceSystemMgr::InstanceSystemMgr()
{
	InitializeCriticalSection(&this->m_csInstanceSystem);

	for (int i = 0; i < MAX_INSTANCE_MAP; i++)
	{
		this->m_cInstanceObject[i].m_nMapSlot = INSTANCE_MAP_BASE + i;
	}
}

InstanceSystemMgr::~InstanceSystemMgr()
{
	DeleteCriticalSection(&this->m_csInstanceSystem);
}

// S22 IGC.GameServer_R_dump.exe sub_14043EB40: the whole allocation runs inside the instance lock (14043EB7B .. 14043EDFB), the map
// info and the counters included (the port released it before MakeInstanceMapInfo / IncInstanceCounter); log tags [INSTANCE]
int InstanceSystemMgr::RequestAllocInstanceResource(int aIndex, int nContentsType)
{
	_INSTANCE_SYSTEM_INFO stInstanceSystemInfo;
	LPOBJ lpObj = &gObj[aIndex];
	int nInstanceIndex = -1;

	EnterCriticalSection(&this->m_csInstanceSystem);

	int nRet = g_InstanceSystemInfo.GetInstanceSystemInfo(nContentsType, stInstanceSystemInfo);

	if (nRet != EN_INSTANCE_ERROR_NONE)
	{
		g_Log.Add("[INSTANCE][ERROR] [%s][%s] not found instance contents type.(%d)", lpObj->AccountID, lpObj->Name, nContentsType);
		LeaveCriticalSection(&this->m_csInstanceSystem);
		return nRet;
	}

	if (this->FindRegistUser(lpObj->Name, nInstanceIndex, nContentsType) == EN_INSTANCE_REGIST_USER_FIND)
	{
		g_Log.Add("[INSTANCE][WARN] Already regist user.[%s][%s]", lpObj->AccountID, lpObj->Name);
		LeaveCriticalSection(&this->m_csInstanceSystem);
		return EN_INSTANCE_ERROR_NONE;
	}

	nRet = g_InstanceCounter.CheckAvailableInstanceCounter(stInstanceSystemInfo.nAvailableUser, stInstanceSystemInfo.nAvailableMonster);	// dump 14043EC2B

	if (nRet != EN_INSTANCE_ERROR_NONE)
	{
		LeaveCriticalSection(&this->m_csInstanceSystem);
		return nRet;
	}

	nInstanceIndex = this->SearchInstanceIndex();

	if (nInstanceIndex == -1)
	{
		g_Log.Add("[INSTANCE][ERROR] [%s][%s] not found empty instance object.", lpObj->AccountID, lpObj->Name);
		LeaveCriticalSection(&this->m_csInstanceSystem);
		return EN_INSTANCE_ERROR_LACK_OF_INSTANCE_OBJECT;
	}

	this->m_cInstanceObject[nInstanceIndex].RegisterInstanceObject(aIndex, lpObj->Name, nContentsType, stInstanceSystemInfo.nMapNumber,
		stInstanceSystemInfo.nAvailableUser, stInstanceSystemInfo.nAvailableMonster);

	_INSTANCE_REG_LIST stInstanceRegList;
	stInstanceRegList.nInstanceIndex = nInstanceIndex;
	stInstanceRegList.nContentsType = nContentsType;
	this->m_mapRegisterList[lpObj->Name] = stInstanceRegList;

	this->m_cInstanceObject[nInstanceIndex].MakeInstanceMapInfo();
	g_InstanceCounter.IncInstanceCounter(stInstanceSystemInfo.nAvailableUser, stInstanceSystemInfo.nAvailableMonster);	// dump 14043EDF2

	LeaveCriticalSection(&this->m_csInstanceSystem);
	return EN_INSTANCE_ERROR_NONE;
}

int InstanceSystemMgr::RequestFreeInstanceResource(int nInstanceIdx, int aIndex, int nContentsType)
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	LPOBJ lpObj = &gObj[aIndex];
	_INSTANCE_SYSTEM_INFO stInstanceSystemInfo;

	// dump 14043EE30: the InstanceSystemInfo of the contents type first (its error, 11, when there is none); its users / monsters
	// are the ones given back to the counter
	int nRet = g_InstanceSystemInfo.GetInstanceSystemInfo(nContentsType, stInstanceSystemInfo);

	if (nRet != EN_INSTANCE_ERROR_NONE)
	{
		g_Log.Add("[INSTANCE][ERROR] %s, %d", "InstanceSystem.cpp", 794);
		return nRet;
	}

	if (this->FindRegistUser(lpObj->Name, nInstanceIdx, nContentsType) == EN_INSTANCE_REGIST_USER_NOT_FIND)
	{
		g_Log.Add("[INSTANCE][ERROR] RequestFreeInstanceResource [%s][%s](Contents:%d) not registered", lpObj->AccountID, lpObj->Name, nContentsType);
		return EN_INSTANCE_REGIST_USER_NOT_FIND;
	}

	EnterCriticalSection(&this->m_csInstanceSystem);

	this->m_cInstanceObject[nInstanceIdx].ClearInfo();
	this->m_mapRegisterList.erase(lpObj->Name);
	g_InstanceCounter.DecInstanceCounter(stInstanceSystemInfo.nAvailableUser, stInstanceSystemInfo.nAvailableMonster);	// dump 14043EF85

	LeaveCriticalSection(&this->m_csInstanceSystem);

	g_Log.Add("[INSTANCE] [INFO] free instance [%s][%s](%d)(%d)", lpObj->AccountID, lpObj->Name, nContentsType, nInstanceIdx);
	return EN_INSTANCE_ERROR_NONE;
}

// S22 IGC.GameServer_R_dump.exe sub_14043F150 (RequestAllocInstanceResource): the search starts at the number of instance
// objects in use and wraps around once over all the objects. The dump has 1000 objects; the port has MAX_INSTANCE_MAP (one
// per MapC slot), so the start index is taken modulo that count
int InstanceSystemMgr::SearchInstanceIndex()
{
	int nIndex = g_InstanceCounter.GetUsingInstanceObj();

	nIndex = (nIndex > 0) ? nIndex % MAX_INSTANCE_MAP : 0;

	for (int i = 0; i < MAX_INSTANCE_MAP; i++)
	{
		if (this->m_cInstanceObject[nIndex].GetState() == EN_INSTANCE_STATE_NOT_USING)
		{
			return nIndex;
		}

		nIndex = (nIndex + 1 < MAX_INSTANCE_MAP) ? nIndex + 1 : 0;
	}

	return -1;
}

// 1 s: a reserved instance nobody entered in 5 minutes is freed, a playing one without users too
void InstanceSystemMgr::StateSetInstanceMap()
{
	CNetLock NetLock;	// the network lock first, see giocp.h

	EnterCriticalSection(&this->m_csInstanceSystem);

	std::map<std::string, _INSTANCE_REG_LIST>::iterator it = this->m_mapRegisterList.begin();

	while (it != this->m_mapRegisterList.end())
	{
		InstanceObject & Instance = this->m_cInstanceObject[it->second.nInstanceIndex];
		bool bFree = false;

		if (Instance.GetState() == EN_INSTANCE_STATE_RESERVED)
		{
			if (time(NULL) - Instance.GetAllocTime() > 300 && Instance.GetCurrentUserCount() <= 1)
			{
				g_Log.Add("[INSTANCE] [INFO] Expired, reserved instance obj time. this instance obj delete.[%s](%d)[Contents:%d](%d)",
					Instance.GetOwnerUserName(), Instance.GetOwnerUserIndex(), Instance.GetContentsType(), it->second.nInstanceIndex);
				bFree = true;
			}
		}
		else if (Instance.GetState() == EN_INSTANCE_STATE_PLAYING && Instance.GetCurrentUserCount() == 0)
		{
			// dump 14043F626: MapClass::StateSetDestroy of a playing instance runs here; gObjSetState already ticks every MapC slot
			// (the instance slots too), a second call would expire the items twice as fast
			g_Log.Add("[INSTANCE][INFO] play user count zero. [%s](contents:%d)(index:%d)(RU:%d)(RM:%d)", it->first.c_str(), it->second.nContentsType,
				it->second.nInstanceIndex, Instance.GetMaxUserCount(), Instance.GetMaxMonsterCount());
			bFree = true;
		}

		if (bFree == true)
		{
			g_InstanceCounter.DecInstanceCounter(Instance.GetMaxUserCount(), Instance.GetMaxMonsterCount());	// dump 14043F51B / 14043F6B9
			Instance.ClearInfo();
			it = this->m_mapRegisterList.erase(it);
			continue;
		}

		it++;
	}

	LeaveCriticalSection(&this->m_csInstanceSystem);
}

int InstanceSystemMgr::FindRegistUser(const char *szName, int &nInstanceIndex, int nContentsType)
{
	EnterCriticalSection(&this->m_csInstanceSystem);

	std::map<std::string, _INSTANCE_REG_LIST>::iterator it = this->m_mapRegisterList.find(szName);
	int nResult = EN_INSTANCE_REGIST_USER_NOT_FIND;

	if (it != this->m_mapRegisterList.end() && it->second.nContentsType == nContentsType)
	{
		nInstanceIndex = it->second.nInstanceIndex;
		nResult = EN_INSTANCE_REGIST_USER_FIND;
	}

	LeaveCriticalSection(&this->m_csInstanceSystem);
	return nResult;
}

void InstanceSystemMgr::SetInstanceState(int nInstanceIndex, int nInstanceState)
{
	if (nInstanceIndex >= 0 && nInstanceIndex < MAX_INSTANCE_MAP)
	{
		this->m_cInstanceObject[nInstanceIndex].SetState(nInstanceState);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14043F370: the dump indexes the instance without a range check and always returns 0; the port
// keeps the range check (an out of range index would write outside m_cInstanceObject) and the AddMonsterInfo result (no caller uses it)
int InstanceSystemMgr::AddInstanceMonster(int nInstanceIdx, int nMonsterIndex)
{
	if (nInstanceIdx < 0 || nInstanceIdx >= MAX_INSTANCE_MAP)
	{
		return EN_INSTANCE_ERROR_LACK_OF_INSTANCE_OBJECT;
	}

	return this->m_cInstanceObject[nInstanceIdx].AddMonsterInfo(nMonsterIndex);
}

void InstanceSystemMgr::DeleteAllInstanceMonster(int nInstanceIdx)
{
	if (nInstanceIdx >= 0 && nInstanceIdx < MAX_INSTANCE_MAP)
	{
		this->m_cInstanceObject[nInstanceIdx].DeleteAllMonster();
	}
}

void InstanceSystemMgr::DeleteAllInstanceMapItem(int nInstanceIdx)
{
	if (nInstanceIdx >= 0 && nInstanceIdx < MAX_INSTANCE_MAP)
	{
		this->m_cInstanceObject[nInstanceIdx].DeleteAllMapItem();
	}
}

InstanceObject * InstanceSystemMgr::GetInstanceObject(int nInstanceIdx)
{
	if (nInstanceIdx < 0 || nInstanceIdx >= MAX_INSTANCE_MAP)
	{
		return NULL;
	}

	return &this->m_cInstanceObject[nInstanceIdx];
}

