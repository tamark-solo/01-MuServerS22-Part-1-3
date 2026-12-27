//////////////////////////////////////////////////////////////////////
// KalimaGate.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
// GS-N 0.99.60T 0x0040D2F0
//	GS-N	1.00.18	JPN	0x004102D0	-	Completed
#include "stdafx.h"
#include "KalimaGate.h"
#include "TLog.h"
#include "DevilSquare.h"
#include "BloodCastle.h"
#include "ChaosCastle.h"
#include "GameMain.h"
#include "configread.h"

CKalimaGate g_KalimaGate;



CKalimaGate::CKalimaGate()
{
	InitializeCriticalSection(&this->m_critKalimaGate );
}




CKalimaGate::~CKalimaGate()
{
	DeleteCriticalSection(&this->m_critKalimaGate );
}





// S22 IGC.GameServer_R_dump.exe sub_1404EEE80: QWORD gate creation/expiry clock.
// Configured seconds still multiply as signed DWORD before the QWORD deadline addition; wire fields remain unchanged.
BOOL CKalimaGate::CreateKalimaGate(int iIndex, BYTE btLevel, BYTE cTX, BYTE cTY)
{
	BOOL bKalimaGateCreateSucceed = FALSE;
	int iMonsterIndex = -1;

	bool bNet = CNetLock::Enter();	// the network lock first, see giocp.h
	EnterCriticalSection(&this->m_critKalimaGate);

	__try
	{
		int iKalimaGateLevel;
		int iMapNumber;
		BYTE btMapAttr;
		int iMonsterType;
		BYTE cX;
		BYTE cY;

		if (gObjIsConnected(iIndex) == PLAYER_EMPTY)
		{
			return false;
		}

		LPOBJ lpOwner = &gObj[iIndex];

		g_Log.Add("[Kalima] [%s][%s] Try to Create Kalima Gate", lpOwner->AccountID, lpOwner->Name);
		iKalimaGateLevel = this->GetKalimaGateLevel(iIndex);

		if (iKalimaGateLevel < btLevel - 1)
		{
			return false;
		}

		iKalimaGateLevel = btLevel - 1;

		if (DS_MAP_RANGE(lpOwner->MapNumber))
		{
			return false;
		}

		if (BC_MAP_RANGE(lpOwner->MapNumber))
		{
			return false;
		}

		if (CC_MAP_RANGE(lpOwner->MapNumber))
		{
			return false;
		}

		if (lpOwner->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
		{
			return false;
		}

		if (IT_MAP_RANGE(lpOwner->MapNumber))
		{
			return false;
		}

		if (IMPERIAL_MAP_RANGE(lpOwner->MapNumber))
		{
			return false;
		}

		if (KALIMA_FLOOR_RANGE(iKalimaGateLevel) == FALSE)
		{
			g_Log.Add("[Kalima] [%s][%s] Failed to Summon Kalima Gate - Gate Level Check Error : %d",
					  lpOwner->AccountID, lpOwner->Name, iKalimaGateLevel + 1);
			return false;
		}

		iMapNumber = lpOwner->MapNumber;

		btMapAttr = MapC[iMapNumber].GetAttr(lpOwner->X, lpOwner->Y);

		if (btMapAttr & 1 != 0)
		{
			g_Log.Add("[Kalima] [%s][%s] Failed to Summon Kalima Gate - Called in Saftey Area (Map:%d, X:%d, Y:%d)",
					  lpOwner->AccountID, lpOwner->Name, lpOwner->MapNumber,
					  lpOwner->X, lpOwner->Y);
			return false;
		}

		if (lpOwner->m_cKalimaGateExist == TRUE)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpOwner->m_iLangID, 150), iIndex, 1);
			g_Log.Add("[Kalima] [%s][%s] Failed to Summon Kalima Gate - Already Have Gate (SummonIndex:%d)",
					  lpOwner->AccountID, lpOwner->Name, lpOwner->m_iKalimaGateIndex);
			return false;
		}

		iMonsterType = iKalimaGateLevel + 152;
		cX = cTX;
		cY = cTY;

		btMapAttr = MapC[iMapNumber].GetAttr(cX, cY);

		if (btMapAttr != 0)
		{
			if (this->GetRandomLocation(iMapNumber, cX, cY) == 0)
			{
				g_Log.Add("[Kalima] [%s][%s] Failed to Summon Kalima Gate - Failed to get Location (MapNumber:%d, X:%d, Y:%d)",
						  lpOwner->AccountID, lpOwner->Name, lpOwner->MapNumber, cX, cY);
				return false;
			}
		}

		if (lpOwner->MapNumber == 10)
		{
			g_Log.Add("[Kalima] [%s][%s] Failed to Summon Kalima Gate - Uable to Summon in this Map (MapNumber:%d)",
					  lpOwner->AccountID, lpOwner->Name, lpOwner->MapNumber);
			return false;
		}

		iMonsterIndex = gObjAddMonster(iMapNumber);

		if (iMonsterIndex >= 0)
		{
			LPMONSTER_ATTRIBUTE lpMATTR = gMAttr.GetAttr(iMonsterType);

			if (lpMATTR == NULL)
			{
				gObjDel(iMonsterIndex);
				g_Log.Add("[Kalima] [%s][%s] Kalima Gate Vanished - lpMATTR == NULL (SummonIndex:%d)",
						  lpOwner->AccountID, lpOwner->Name, iMonsterIndex);
				return false;
			}

			gObjSetMonster(iMonsterIndex, iMonsterType);
			LPOBJ lpGate = &gObj[iMonsterIndex];

			lpGate->Live = TRUE;
			lpGate->Life = 1000.0;
			lpGate->MaxLife = 1000.0;
			lpGate->m_PosNum = -1;
			lpGate->X = cX;
			lpGate->Y = cY;
			lpGate->MTX = cX;
			lpGate->MTY = cY;
			lpGate->TX = cX;
			lpGate->TY = cY;
			lpGate->m_OldX = cX;
			lpGate->m_OldY = cY;
			lpGate->StartX = cX;
			lpGate->StartY = cY;
			lpGate->MapNumber = iMapNumber;
			lpGate->m_MoveRange = 0;
			lpGate->m_cKalimaGateEnterCount = 0;

			lpOwner->m_cKalimaGateExist = TRUE;
			lpOwner->m_iKalimaGateIndex = iMonsterIndex;

			lpGate->Level = lpMATTR->m_Level;
			lpGate->Type = OBJ_MONSTER;
			lpGate->MaxRegenTime = 1000;
			lpGate->Dir = 1;

			lpGate->m_RecallMon = iIndex;
			lpGate->RegenTime = GetTickCount64();
			lpGate->m_Attribute = iKalimaGateLevel + 51;
			lpGate->DieRegen = FALSE;

			g_Log.Add("[Kalima] [%s][%s] Create Kalima Gate Successfuly (Live:%d, GateTick:%I64u, DieRegen:%d, Map:%d, X:%d, Y:%d, SummonIndex:%d, OwnerIndex:%d, GateNo.:%d)",
					  lpOwner->AccountID, lpOwner->Name, lpGate->Live, lpGate->RegenTime,
					  lpGate->DieRegen, lpGate->MapNumber, lpGate->X,
					  lpGate->Y, iMonsterIndex, iIndex, iKalimaGateLevel + 1);
			bKalimaGateCreateSucceed = TRUE;
		}
	}
	__finally
	{
		LeaveCriticalSection(&this->m_critKalimaGate);
		CNetLock::Leave(bNet);
	}

	return true;
}





// S22 IGC.GameServer_R_dump.exe sub_1404EF5B0: QWORD gate creation/expiry clock.
// Configured seconds still multiply as signed DWORD before the QWORD deadline addition; wire fields remain unchanged.
void CKalimaGate::KalimaGateAct(int iIndex)
{

	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpGate = &gObj[iIndex];

	if (lpGate->Live == FALSE)
	{
		return;
	}

	if (gObjIsConnected(lpGate->m_RecallMon) == PLAYER_EMPTY)
	{
		g_Log.Add("[Kalima] Kalima Gate Vanished - Summoner Vanished (SummonIndex:%d, EnterCount:%d)",
				  iIndex, lpGate->m_cKalimaGateEnterCount);
		GSProtocol.GCDiePlayerSend(lpGate, iIndex, 0, 0);
		gObjDel(iIndex);
		gObjCharZeroSet(iIndex);
		return;
	}

	LPOBJ lpOwner = &gObj[lpGate->m_RecallMon];

	if (lpOwner->DieRegen > 0)
	{
		lpOwner->AccountID[MAX_ACCOUNT_LEN] = 0;
		lpOwner->Name[MAX_ACCOUNT_LEN] = 0;

		g_Log.Add("[Kalima] [%s][%s] Kalima Gate Vanished - Summoner Died (SummonIndex:%d, EnterCount:%d)",
				  lpOwner->AccountID, lpOwner->Name,
				  iIndex, lpGate->m_cKalimaGateEnterCount);
		this->DeleteKalimaGate(iIndex, lpGate->m_RecallMon);
		return;
	}

	if (lpGate->m_cKalimaGateEnterCount >= MAX_KALIMA_ENTER)
	{
		lpOwner->AccountID[MAX_ACCOUNT_LEN] = 0;
		lpOwner->Name[MAX_ACCOUNT_LEN] = 0;

		g_Log.Add("[Kalima] [%s][%s] Kalima Gate Vanished - Enter Count Over (SummonIndex:%d, EnterCount:%d)",
				  lpOwner->AccountID, lpOwner->Name,
				  iIndex, lpGate->m_cKalimaGateEnterCount);
		this->DeleteKalimaGate(iIndex, lpGate->m_RecallMon);
		return;
	}

	ULONGLONG ullTickCount = GetTickCount64();

	if (ullTickCount > lpGate->RegenTime + KALIMA_GATE_TIMEOUT)
	{
		lpOwner->AccountID[MAX_ACCOUNT_LEN] = 0;
		lpOwner->Name[MAX_ACCOUNT_LEN] = 0;

		g_Log.Add("[Kalima] [%s][%s] Kalima Gate Vanished - Time Out (SummonIndex:%d, EnterCount:%d)",
				  lpOwner->AccountID, lpOwner->Name,
				  iIndex, lpGate->m_cKalimaGateEnterCount);
		this->DeleteKalimaGate(lpGate->m_Index, lpOwner->m_Index);
		return;
	}

	if (lpGate->VPCount < 1)
	{
		return;
	}

	int tObjNum = -1;

	for (int i = 0; i < MaxViewportMonster; i++)
	{
		tObjNum = lpGate->VpPlayer[i].number;

		if (ObjectMaxRange(tObjNum) != FALSE)
		{
			LPOBJ lpTarget = &gObj[tObjNum];

			if (lpTarget->Type == OBJ_USER)
			{
				if (lpTarget->Live != FALSE)
				{
					if (abs(lpGate->Y - lpTarget->Y) < 2)
					{
						if (abs(lpGate->X - lpTarget->X) < 2)
						{
							if (lpGate->m_RecallMon == tObjNum || (lpTarget->PartyNumber != -1 && lpOwner->PartyNumber == lpTarget->PartyNumber))
							{
								int iMoveMapLevel = lpGate->m_Attribute - 51;
								int iMapNumber = iMoveMapLevel + 24;
								int iGateNumber = g_iKalimaGateGateIndex[iMoveMapLevel];
								int iOverLevel = this->GetKalimaGateLevel(tObjNum);

								if (iOverLevel >= iMoveMapLevel)
								{
									if (gObjMoveGate(tObjNum, iGateNumber) == FALSE)
									{
										g_Log.Add("[Kalima] [%s][%s] - [%s][%s] move fail (MapNumber:%d)",
												  lpOwner->AccountID, lpOwner->Name,
												  lpTarget->AccountID, lpTarget->Name, iMapNumber);
									}
									else
									{
										g_Log.Add("[Kalima] [%s][%s] - [%s][%s] Transported by Kalima Gate (SummonIndex:%d, GateNo.:%d, MapNumber:%d)",
												  lpOwner->AccountID, lpOwner->Name,
												  lpTarget->AccountID, lpTarget->Name, iIndex, iMoveMapLevel + 1, iMapNumber);
										lpGate->m_cKalimaGateEnterCount++;

										if (lpGate->m_cKalimaGateEnterCount >= MAX_KALIMA_ENTER)
										{
											return;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
}





int CKalimaGate::CheckOverlapKundunMark(int iIndex, BYTE btLevel)
{
	for ( int x = 0;x<MAIN_INVENTORY_SIZE;x++ )
	{
		if ( gObj[iIndex].pInventory[x].IsItem() == TRUE )
		{
			if ( gObj[iIndex].pInventory[x].m_Type == ITEMGET(14, 29) )
			{
				if ( gObj[iIndex].pInventory[x].m_Level == btLevel )
				{
					int iITEM_DUR = gObj[iIndex].pInventory[x].m_Durability;

					if (iITEM_DUR >= 0 && iITEM_DUR <= IsOverlapItem(gObj[iIndex].pInventory[x].m_Type))
					{
						return x;
					}
				}
			}
		}
	}

	return -1;
}



BOOL CKalimaGate::GetRandomLocation(int iMapNumber, BYTE & cX, BYTE & cY)
{
	int iCount = 100;
	int iUX = cX;
	int iUY = cY;

	while ( iCount-- > 0 )
	{
		cX = ( rand() %6) * (((rand()%2==0)?-1:1)) + iUX;
		cY = (rand()%6) * (((rand()%2==0)?-1:1)) + iUY;

		BYTE btMapAttr = MapC[iMapNumber].GetAttr(cX,cY);

		if ( btMapAttr == 0 )
		{
			return TRUE;
		}
	}

	return FALSE;
}
		




			
// S22 IGC.GameServer_R_dump.exe sub_1404EFB60: the MG/DL table (lower bound MAGUMSA) is used for
// classes 3..7 except Summoner (MG, DL, RF and Grow Lancer); the last floor only checks the lower bound.
int CKalimaGate::GetKalimaGateLevel(int iIndex)
{
	LPOBJ lpObj = &gObj[iIndex];

	if ( lpObj->Class == CLASS_MAGUMSA || lpObj->Class == CLASS_DARKLORD || lpObj->Class == CLASS_RAGEFIGHTER || lpObj->Class == CLASS_GROWLANCER )
	{
		for ( int i =0;i<KALIMA_FLOORS;i++)
		{
			if ( lpObj->Level >= g_sttKALIMAGATE_LEVEL[i].iLOWER_BOUND_MAGUMSA )
			{
				if ( i == KALIMA_FLOORS - 1 || lpObj->Level <= g_sttKALIMAGATE_LEVEL[i].iUPPER_BOUND_MAGUMSA )
				{
					return i;
				}
			}
		}
	}
	else
	{
		for ( int i =0;i<KALIMA_FLOORS;i++)
		{
			if ( lpObj->Level >= g_sttKALIMAGATE_LEVEL[i].iLOWER_BOUND )
			{
				if ( i == KALIMA_FLOORS - 1 || lpObj->Level <= g_sttKALIMAGATE_LEVEL[i].iUPPER_BOUND )
				{
					return i;
				}
			}
		}
	}

	return -1;
}


BOOL CKalimaGate::DeleteKalimaGate(int iKalimaGateIndex, int iCallOwnerIndex)
{
	bool bNet = CNetLock::Enter();	// the network lock first, see giocp.h
	EnterCriticalSection(&this->m_critKalimaGate);

	__try
	{
		if ( !ObjectMaxRange(iKalimaGateIndex ) || !ObjectMaxRange(iCallOwnerIndex ))
		{
			g_Log.Add("[Kalima] DeleteKalimaGate() - out of Index (iKalimaGateIndex:%d, iCallOwnerIndex:%d)",
				iKalimaGateIndex, iCallOwnerIndex);
			return 0;
		}

		GSProtocol.GCDiePlayerSend( &gObj[iKalimaGateIndex], iKalimaGateIndex, 0 , 0);
		gObj[iCallOwnerIndex].m_cKalimaGateExist = FALSE;
		gObj[iCallOwnerIndex].m_iKalimaGateIndex = -1;
		gObjDel(iKalimaGateIndex);
		gObjCharZeroSet(iKalimaGateIndex);
	}
	__finally
	{
		LeaveCriticalSection(&this->m_critKalimaGate);
		CNetLock::Leave(bNet);
	}
	return true;
}




BOOL CKalimaGate::DeleteKalimaGate(int iCallOwnerIndex)
{
	if ( ObjectMaxRange(iCallOwnerIndex ) == FALSE )
	{	
		g_Log.Add("[Kalima] DeleteKalimaGate() - out of Index (iCallOwnerIndex:%d)",
			iCallOwnerIndex);
		return false;
	}

	int iKalimaGateIndex = gObj[iCallOwnerIndex].m_iKalimaGateIndex;

	if (  ObjectMaxRange (iKalimaGateIndex ) == FALSE )
	{	
		return false;
	}

	if ( gObj[iKalimaGateIndex].Live == FALSE || !KALIMA_ATTRIBUTE_RANGE(gObj[iKalimaGateIndex].m_Attribute) )
	{
		return FALSE;
	}

	return this->DeleteKalimaGate(iKalimaGateIndex, iCallOwnerIndex);
}


// S22 IGC.GameServer_R_dump.exe sub_1404EFD90: QWORD gate creation/expiry clock.
// Configured seconds still multiply as signed DWORD before the QWORD deadline addition; wire fields remain unchanged.
BOOL CKalimaGate::CreateKalimaGate2(int iIndex, int iMonMapNumber, BYTE cTX, BYTE cTY)
{
	BOOL bKalimaGateCreateSucceed = FALSE;
	int iMonsterIndex = -1;

	bool bNet = CNetLock::Enter();	// the network lock first, see giocp.h
	EnterCriticalSection(&this->m_critKalimaGate);

	__try
	{
		if (!gObjIsConnected(iIndex))
		{
			return FALSE;
		}

		LPOBJ lpOwner = &gObj[iIndex];

		g_Log.Add("[Kalima] [%s][%s] Try to Create Kalima Gate (NextMap)",
				  lpOwner->AccountID, lpOwner->Name);

		if (iMonMapNumber < MAP_INDEX_KALIMA1 || iMonMapNumber > MAP_INDEX_KALIMA6 - 1)
		{
			g_Log.Add("[Kalima] [%s][%s] Failed to Summon Kalima Gate (NextMap) - MapNumber Error : %d",
					  lpOwner->AccountID, lpOwner->Name, iMonMapNumber);

			return FALSE;
		}

		if (lpOwner->m_cKalimaGateExist == TRUE)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpOwner->m_iLangID, 150), iIndex, 1);

			g_Log.Add("[Kalima] [%s][%s] Failed to Summon Kalima Gate (NextMap) - Already Have Gate (SummonIndex:%d)",
					  lpOwner->AccountID, lpOwner->Name, lpOwner->m_iKalimaGateIndex);

			return FALSE;
		}

		int iMonsterType = iMonMapNumber + 129;
		BYTE cX = cTX;
		BYTE cY = cTY;
		BYTE btMapAttr = MapC[iMonMapNumber].GetAttr(cX, cY);

		if (btMapAttr != 0)
		{
			if (this->GetRandomLocation(iMonMapNumber, cX, cY) == FALSE)
			{
				g_Log.Add("[Kalima] [%s][%s] Failed to Summon Kalima Gate (NextMap) - Failed to get Location (MapNumber:%d, X:%d, Y:%d)",
						  lpOwner->AccountID, lpOwner->Name, iMonMapNumber, cX, cY);

				return FALSE;
			}
		}

		iMonsterIndex = gObjAddMonster(iMonMapNumber);

		if (iMonsterIndex >= 0)
		{
			MONSTER_ATTRIBUTE* lpMATTR = gMAttr.GetAttr(iMonsterType);

			if (!lpMATTR)
			{
				gObjDel(iMonsterIndex);

				g_Log.Add("[Kalima] [%s][%s] Kalima Gate Vanished (NextMap) - lpMATTR == NULL (SummonIndex:%d)",
						  lpOwner->AccountID, lpOwner->Name, iMonsterIndex);

				return FALSE;
			}

			gObjSetMonster(iMonsterIndex, iMonsterType);
			LPOBJ lpGate = &gObj[iMonsterIndex];

			lpGate->Live = TRUE;
			lpGate->Life = 1000.0;
			lpGate->MaxLife = 1000.0;
			lpGate->m_PosNum = -1;
			lpGate->X = cX;
			lpGate->Y = cY;
			lpGate->MTX = cX;
			lpGate->MTY = cY;
			lpGate->TX = cX;
			lpGate->TY = cY;
			lpGate->m_OldX = cX;
			lpGate->m_OldY = cY;
			lpGate->StartX = cX;
			lpGate->StartY = cY;
			lpGate->MapNumber = iMonMapNumber;
			lpGate->m_MoveRange = 0;
			lpGate->m_cKalimaGateEnterCount = 0;

			lpOwner->m_cKalimaGateExist = TRUE;
			lpOwner->m_iKalimaGateIndex = iMonsterIndex;

			lpGate->Level = lpMATTR->m_Level;
			lpGate->Type = OBJ_MONSTER;
			lpGate->MaxRegenTime = 1000;
			lpGate->Dir = 1;

			lpGate->m_RecallMon = iIndex;
			lpGate->RegenTime = GetTickCount64();
			lpGate->m_Attribute = 58;
			lpGate->DieRegen = FALSE;

			g_Log.Add("[Kalima] [%s][%s] Create Kalima Gate Successfuly (NextMap) (Live:%d, GateTick:%I64u, DieRegen:%d, Map:%d, X:%d, Y:%d, SummonIndex:%d, OwnerIndex:%d)",
					  lpOwner->AccountID, lpOwner->Name, lpGate->Live, lpGate->RegenTime,
					  lpGate->DieRegen, lpGate->MapNumber, lpGate->X,
					  lpGate->Y, iMonsterIndex, iIndex);
			bKalimaGateCreateSucceed = TRUE;
		}
	}
	__finally
	{
		LeaveCriticalSection(&this->m_critKalimaGate);
		CNetLock::Leave(bNet);
	}

	return TRUE;
}

/////////////////////////////////////////////////
// START REVIEW HERE

// S22 IGC.GameServer_R_dump.exe sub_1404F0220: QWORD gate creation/expiry clock.
// Configured seconds still multiply as signed DWORD before the QWORD deadline addition; wire fields remain unchanged.
void CKalimaGate::KalimaGateAct2(int iIndex)
{

	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpGate = &gObj[iIndex];

	if (lpGate->Live == 0)
	{
		return;
	}

	if (!gObjIsConnected(lpGate->m_RecallMon))
	{
		g_Log.Add("[Kalima] Kalima Gate Vanished (NextMap) - Summoner Vanished (SummonIndex:%d, EnterCount:%d)",
				  iIndex, lpGate->m_cKalimaGateEnterCount);

		GSProtocol.GCDiePlayerSend(lpGate, iIndex, 0, 0);
		gObjDel(iIndex);
		gObjCharZeroSet(iIndex);

		return;
	}

	LPOBJ lpOwner = &gObj[lpGate->m_RecallMon];

	if (lpGate->m_cKalimaGateEnterCount >= MAX_KALIMA_ENTER)
	{
		lpOwner->AccountID[MAX_ACCOUNT_LEN] = 0;
		lpOwner->Name[MAX_ACCOUNT_LEN] = 0;

		g_Log.Add("[Kalima] [%s][%s] Kalima Gate Vanished - Enter Count Over (SummonIndex:%d, EnterCount:%d)",
				  lpOwner->AccountID, lpOwner->Name, iIndex, lpGate->m_cKalimaGateEnterCount);

		this->DeleteKalimaGate(iIndex, lpGate->m_RecallMon);

		return;
	}

	ULONGLONG ullTickCount = GetTickCount64();

	if (ullTickCount > (lpGate->RegenTime + g_ConfigRead.data.common.KalimaGateAppearanceTime * 1000)) // Common.ini [Kalima] GateAppearanceTime (dump 1404F035D)
	{
		lpOwner->AccountID[MAX_ACCOUNT_LEN] = 0;
		lpOwner->Name[MAX_ACCOUNT_LEN] = 0;

		g_Log.Add("[Kalima] [%s][%s] Kalima Gate Vanished (NextMap) - Time Out (SummonIndex:%d, EnterCount:%d)",
				  lpOwner->AccountID, lpOwner->Name, iIndex, lpGate->m_cKalimaGateEnterCount);

		this->DeleteKalimaGate(lpGate->m_Index, lpOwner->m_Index);

		return;
	}

	if (lpGate->VPCount < 1)
	{
		return;
	}

	if (lpGate->MapNumber < MAP_INDEX_KALIMA1 || lpGate->MapNumber > MAP_INDEX_KALIMA6 - 1)
	{
		return;
	}

	int tObjNum = -1;

	for (int i = 0; i < MaxViewportMonster; i++)
	{
		tObjNum = lpGate->VpPlayer[i].number;

		if (ObjectMaxRange(tObjNum) != FALSE)
		{
			LPOBJ lpTarget = &gObj[tObjNum];

			if (lpTarget->Type == OBJ_USER)
			{
				if (lpTarget->Live)
				{
					if (abs(lpGate->Y - lpTarget->Y) < 2)
					{
						if (abs(lpGate->X - lpTarget->X) < 2)
						{
							if (lpGate->m_RecallMon == tObjNum || (lpTarget->PartyNumber != -1 && lpOwner->PartyNumber == lpTarget->PartyNumber))
							{
								int iMoveMapLevel = lpGate->MapNumber - MAP_INDEX_KALIMA1 + 1; // #error "Deatwway - remove the -1
								int iGateNumber = g_iKalimaGateGateIndex[iMoveMapLevel];

								if (!gObjMoveGate(tObjNum, iGateNumber))
								{
									g_Log.Add("[Kalima] [%s][%s] - [%s][%s] move fail (MapNumber:%d)",
											  lpOwner->AccountID, lpOwner->Name,
											  lpTarget->AccountID, lpTarget->Name,
											  lpGate->MapNumber);
								}
								else
								{
									g_Log.Add("[Kalima] [%s][%s] - [%s][%s] Transported by Kalima Gate (NextMap) (SummonIndex:%d, GateNo.:%d, MapNumber:%d)",
											  lpOwner->AccountID, lpOwner->Name,
											  lpTarget->AccountID, lpTarget->Name,
											  iIndex, iMoveMapLevel + 1, lpGate->MapNumber);

									lpGate->m_cKalimaGateEnterCount++;

									if (lpGate->m_cKalimaGateEnterCount >= MAX_KALIMA_ENTER)
									{
										break;
									}
								}
							}
						}
					}
				}
			}
		}
	}
}



// S22 IGC.GameServer_R_dump.exe sub_1404F0610: the MG/DL table for MG, DL and RF only. Defect of the original not reproduced:
// GetKalimaGateLevel (1404EFB60) also gives it to the Grow Lancer, so the Kalima ticket level differed from the gate level
int CKalimaGate::GetKalimaGateLevel2(int iIndex)
{
	if ( gObj[iIndex].Class == CLASS_MAGUMSA || gObj[iIndex].Class == CLASS_DARKLORD || gObj[iIndex].Class == CLASS_RAGEFIGHTER || gObj[iIndex].Class == CLASS_GROWLANCER )	// DarkLord and MagicGLadiaro
	{
		for ( int i =0;i<KALIMA_FLOORS;i++)
		{
			if ( gObj[iIndex].Level >= g_sttKALIMAGATE_LEVEL[i].iLOWER_BOUND_MAGUMSA )
			{
				if ( gObj[iIndex].Level <= g_sttKALIMAGATE_LEVEL[i].iUPPER_BOUND_MAGUMSA )
				{
					return i;
				}
			}
		}
	}
	else
	{
		for ( int i =0;i<KALIMA_FLOORS;i++)
		{
			if ( gObj[iIndex].Level >= g_sttKALIMAGATE_LEVEL[i].iLOWER_BOUND )
			{
				if ( gObj[iIndex].Level <= g_sttKALIMAGATE_LEVEL[i].iUPPER_BOUND )
				{
					return i;
				}
			}
		}
	}
	return -1;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

