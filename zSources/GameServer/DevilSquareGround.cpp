//////////////////////////////////////////////////////////////////////
// DevilSquareGround.cpp
#include "stdafx.h"
#include "BagManager.h"
#include "MuQuest.h"
#include "DevilSquareGround.h"
#include "DevilSquare.h"
#include "GameMain.h"
#include "TLog.h"
#include "winutil.h"
#include "CrywolfSync.h"
#include "CashShop.h"
#include "BuffEffectSlot.h"
#include "configread.h"
#include "EventMapPoint.h"

// GS-N 0.99.60T - 0x00457190 
// GS-N	1.00.18	JPN	0x004667C0	-	Completed

bool DevilSquareScoreSort(LPOBJ const & lhs,LPOBJ const & rhs)
{
	if ( lhs->m_nEventScore == rhs->m_nEventScore )
	{
		if ( lhs->Level < rhs->Level)
		{
			return true;
		}

		return false;
	}

	if ( lhs->m_nEventScore > rhs->m_nEventScore)
	{
		return true;
	}

	return false;
}


CDevilSquareGround::CDevilSquareGround()
{
	InitializeCriticalSection(&this->m_criti);	// before Init, which empties the user list under it
	this->Init(0);

	// S22 dump 1403A2580: the bonus score table (+0x43C, 7 squares per class) is filled in the constructor (9.5 did it in the
	// destructor, so it was never used): DW 0,0,0,170,170,170,170 / DK 20,90,120,400,400,400,400 / Elf 10,10,10,200,200,200,200,
	// every other class (S22 classes included) 0
	memset(this->m_BonusScoreTable, 0, sizeof(this->m_BonusScoreTable));

	for (int i = 3; i < MAX_DEVILSQUARE_GROUND; i++)
	{
		this->m_BonusScoreTable[CLASS_WIZARD][i] = 170;
		this->m_BonusScoreTable[CLASS_KNIGHT][i] = 400;
		this->m_BonusScoreTable[CLASS_ELF][i] = 200;
	}

	this->m_BonusScoreTable[CLASS_KNIGHT][0] = 20;
	this->m_BonusScoreTable[CLASS_KNIGHT][1] = 90;
	this->m_BonusScoreTable[CLASS_KNIGHT][2] = 120;
	this->m_BonusScoreTable[CLASS_ELF][0] = 10;
	this->m_BonusScoreTable[CLASS_ELF][1] = 10;
	this->m_BonusScoreTable[CLASS_ELF][2] = 10;
}



CDevilSquareGround::~CDevilSquareGround()
{
	this->m_BonusScoreTable[0][0] = 0;
	this->m_BonusScoreTable[0][1] = 0;
	this->m_BonusScoreTable[0][2] = 0;
	this->m_BonusScoreTable[0][3] = 170;
	
	this->m_BonusScoreTable[1][0] = 20;
	this->m_BonusScoreTable[1][1] = 90;
	this->m_BonusScoreTable[1][2] = 120;
	this->m_BonusScoreTable[1][3] = 400;

	this->m_BonusScoreTable[2][0] = 10;
	this->m_BonusScoreTable[2][1] = 10;
	this->m_BonusScoreTable[2][2] = 10;
	this->m_BonusScoreTable[2][3] = 200;

	this->m_BonusScoreTable[3][0] = 0;
	this->m_BonusScoreTable[3][1] = 0;
	this->m_BonusScoreTable[3][2] = 0;
	this->m_BonusScoreTable[3][3] = 0;

	this->m_BonusScoreTable[0][4] = 170;
	this->m_BonusScoreTable[0][5] = 170;

	this->m_BonusScoreTable[1][4] = 400;
	this->m_BonusScoreTable[1][5] = 400;

	this->m_BonusScoreTable[2][4] = 200;
	this->m_BonusScoreTable[2][5] = 200;

	this->m_BonusScoreTable[3][4] = 0;
	this->m_BonusScoreTable[3][5] = 0;

	this->m_BonusScoreTable[4][0] = 0;
	this->m_BonusScoreTable[4][1] = 0;
	this->m_BonusScoreTable[4][2] = 0;
	this->m_BonusScoreTable[4][3] = 0;
	this->m_BonusScoreTable[4][4] = 0;
	this->m_BonusScoreTable[4][5] = 0;

	DeleteCriticalSection(&this->m_criti);
}



// S22 IGC.GameServer_R_dump.exe sub_1403A26A0 (CDevilSquare::Load, once per square): index, monster / boss tables to 0xFF
// and the rank list emptied. The object count and the user slots are reset here too (the constructor uses this Init)
void CDevilSquareGround::Init(int Index)
{
	this->m_dwObjCount = 0;
	this->m_iIndex = Index;
	memset(this->m_DevilSquareMonsterInfo, 0xFF, sizeof(this->m_DevilSquareMonsterInfo));
	memset(this->m_DevilSquareBossMonsterInfo, 0xFF, sizeof(this->m_DevilSquareBossMonsterInfo));
	this->m_DevilSquareRankList.clear();
	memset(this->m_iUserIndex, 0xFF, sizeof(this->m_iUserIndex));

	EnterCriticalSection(&this->m_criti);
	this->m_vtUser.clear();
	LeaveCriticalSection(&this->m_criti);
}



// the square closes (CDevilSquare::SetClose): the users and the reservations of the square list go too
void CDevilSquareGround::Clear()
{
	this->m_dwObjCount = 0;
	memset(this->m_iUserIndex, 0xFF, sizeof(this->m_iUserIndex));

	EnterCriticalSection(&this->m_criti);
	this->m_vtUser.clear();
	LeaveCriticalSection(&this->m_criti);
}



void CDevilSquareGround::Set(WORD type, int starttime, int endtime)
{
	for (int i=0;i<MAX_ST_DEVILSQUARE_MONSTER;i++)
	{
		if ( this->m_DevilSquareMonsterInfo[i].m_Type == (WORD)-1  )
		{
			this->m_DevilSquareMonsterInfo[i].m_Type = type;
			this->m_DevilSquareMonsterInfo[i].m_RegenStartTime = starttime;
			this->m_DevilSquareMonsterInfo[i].m_RegenEndTime = endtime;
			this->m_DevilSquareMonsterInfo[i].m_iDevilSquareNumber = this->m_iIndex;
			
			return;
		}
	}
}



void CDevilSquareGround::SetBoss(WORD type, int starttime, int x, int y, int tx, int ty)
{
	for (int i=0;i<MAX_ST_DEVILSQUARE_MONSTER;i++)
	{
		if ( this->m_DevilSquareBossMonsterInfo[i].m_Type == (WORD)-1  )
		{
			this->m_DevilSquareBossMonsterInfo[i].m_Type = type;
			this->m_DevilSquareBossMonsterInfo[i].m_RegenStartTime = starttime;
			this->m_DevilSquareBossMonsterInfo[i].X = x;
			this->m_DevilSquareBossMonsterInfo[i].Y = y;
			this->m_DevilSquareBossMonsterInfo[i].TX = tx;
			this->m_DevilSquareBossMonsterInfo[i].TY = ty;
			this->m_DevilSquareBossMonsterInfo[i].m_iDevilSquareNumber = this->m_iIndex;
			
			return;
		}
	}
}



void CDevilSquareGround::SetBonus(int index, int exp, int zen)
{
	this->m_Bonus[index][0] = exp;
	this->m_Bonus[index][1] = zen;
}

// S22 IGC.GameServer_R_dump.exe sub_1403A2C00 (CDevilSquare::Load RewardExpSettings Multiplier): the 4 rank EXP bonuses
// multiplied in float and truncated
void CDevilSquareGround::ApplyBonusRate(float fRewardExpRate)
{
	for (int i = 0; i < 4; i++)
	{
		this->m_Bonus[i][0] *= fRewardExpRate;
	}
}




// S22 IGC.GameServer_R_dump.exe sub_1403A2C70: size of the user list of the square (reserved and entered users), which
// CheckUsersOnConnect (sub_1403A2810) cleans of the left users and of the expired reservations
long  CDevilSquareGround::GetObjCount()
{
	EnterCriticalSection(&this->m_criti);
	long lCount = (long)this->m_vtUser.size();
	LeaveCriticalSection(&this->m_criti);

	return lCount;
}

// S22 IGC.GameServer_R_dump.exe sub_1403A2810: retain30-second expiry
// and map filtering. Do not keep a recycled object index under the old roster
// account/name, and validate the index before binding the current user.
void CDevilSquareGround::CheckUsersOnConnect()
{
	int iMapNumber = (this->m_iIndex >= DEVIL_SQUARE_GROUND_1 && this->m_iIndex <= DEVIL_SQUARE_GROUND_4) ? MAP_INDEX_DEVILSQUARE : MAP_INDEX_DEVILSQUARE2;

	EnterCriticalSection(&this->m_criti);

	for(std::vector<DEVILSQUARE_USER>::iterator it = this->m_vtUser.begin(); it != this->m_vtUser.end();)
	{
		bool bErase = false;

		if(it->m_iIndex != -1)
		{
			if(ObjectMaxRange(it->m_iIndex) == FALSE || gObjIsConnected(it->m_iIndex) == FALSE)
			{
				bErase = true;
			}
			else
			{
				LPOBJ lpUser = &gObj[it->m_iIndex];
				bErase = lpUser->Type != OBJ_USER || lpUser->MapNumber != iMapNumber || memcmp(lpUser->AccountID, it->m_szAccountID, MAX_ACCOUNT_LEN) != 0 || memcmp(lpUser->Name, it->m_szName, MAX_ACCOUNT_LEN) != 0;
			}
		}
		else
		{
			bErase = it->m_iReserveState == DS_RESERVE_WAITING && GetTickCount64() - it->m_i64ReserveTick >= 30000;
		}

		if(bErase == true)
		{
			it = this->m_vtUser.erase(it);
			continue;
		}

		it++;
	}

	LeaveCriticalSection(&this->m_criti);
}

// S22 IGC.GameServer_R_dump.exe sub_1403A2920: take an existing
// reservation, retaining its original reset behavior. A recycled object index
// is not an already-admitted user unless the stored account/name also match.
BOOL CDevilSquareGround::EnterReservedUser(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return FALSE;
	}

	BOOL bResult = FALSE;

	EnterCriticalSection(&this->m_criti);

	for(std::vector<DEVILSQUARE_USER>::iterator it = this->m_vtUser.begin(); it != this->m_vtUser.end(); it++)
	{
		if(it->m_iIndex != -1)
		{
			if(it->m_iIndex == aIndex && memcmp(it->m_szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN) == 0 && memcmp(it->m_szName, lpObj->Name, MAX_ACCOUNT_LEN) == 0)
			{
				bResult = TRUE;
				break;
			}

			continue;
		}

		if(it->m_iReserveState == DS_RESERVE_WAITING && strcmp(it->m_szAccountID, lpObj->AccountID) == 0 && strcmp(it->m_szName, lpObj->Name) == 0)
		{
			it->m_iIndex = aIndex;
			it->m_iReserveState = DS_RESERVE_TAKEN;
			it->m_i64ReserveTick = 0;
			bResult = TRUE;
			break;
		}
	}

	LeaveCriticalSection(&this->m_criti);

	return bResult;
}

// S22 IGC.GameServer_R_dump.exe sub_1403A2A60: existing reservation owner.
// Local correction checks capacity inside its lock and recognizes an already
// entered identity, so repeated requests cannot occupy a second slot.
BOOL CDevilSquareGround::ReserveEnter(char* szAccountID, char* szName)
{
	EnterCriticalSection(&this->m_criti);

	for(std::vector<DEVILSQUARE_USER>::iterator it = this->m_vtUser.begin(); it != this->m_vtUser.end(); it++)
	{
		if(strcmp(it->m_szAccountID, szAccountID) == 0 && strcmp(it->m_szName, szName) == 0)
		{
			LeaveCriticalSection(&this->m_criti);
			return TRUE;
		}
	}

	if(this->m_vtUser.size() >= g_DevilSquare.GetMaxUserInSquare())
	{
		LeaveCriticalSection(&this->m_criti);
		return FALSE;
	}

	DEVILSQUARE_USER User;
	memset(&User, 0x00, sizeof(User));
	User.m_iReserveState = DS_RESERVE_WAITING;
	memcpy(User.m_szAccountID, szAccountID, MAX_ACCOUNT_LEN);
	memcpy(User.m_szName, szName, MAX_ACCOUNT_LEN);
	User.m_i64ReserveTick = GetTickCount64();
	User.m_iIndex = -1;

	this->m_vtUser.push_back(User);

	LeaveCriticalSection(&this->m_criti);

	return TRUE;
}



void CDevilSquareGround::RegenBossMonster(int currtime)
{
	for ( int i=0;i<MAX_ST_DEVILSQUARE_MONSTER;i++)
	{
		if ( this->m_DevilSquareBossMonsterInfo[i].m_Type != (WORD)-1 )
		{
			if ( currtime == this->m_DevilSquareBossMonsterInfo[i].m_RegenStartTime )
			{
				int iMapNumber = (this->m_DevilSquareBossMonsterInfo[i].m_iDevilSquareNumber >= DEVIL_SQUARE_GROUND_1&& this->m_DevilSquareBossMonsterInfo[i].m_iDevilSquareNumber <= DEVIL_SQUARE_GROUND_4)?MAP_INDEX_DEVILSQUARE:(this->m_DevilSquareBossMonsterInfo[i].m_iDevilSquareNumber>=DEVIL_SQUARE_GROUND_5  && this->m_DevilSquareBossMonsterInfo[i].m_iDevilSquareNumber <= DEVIL_SQUARE_GROUND_7 )?MAP_INDEX_DEVILSQUARE2:-1;

				int iMonIndex = gObjAddMonster(iMapNumber);

				if ( iMonIndex >= 0 )
				{
					gObjSetMonster(iMonIndex, this->m_DevilSquareBossMonsterInfo[i].m_Type);
					gObj[iMonIndex].MapNumber = iMapNumber;
					gMSetBase.GetBoxPosition(gObj[iMonIndex].MapNumber,
						this->m_DevilSquareBossMonsterInfo[i].X, this->m_DevilSquareBossMonsterInfo[i].Y,
						this->m_DevilSquareBossMonsterInfo[i].TX, this->m_DevilSquareBossMonsterInfo[i].TY,
						gObj[iMonIndex].X, gObj[iMonIndex].Y);
					int map = gObj[iMonIndex].MapNumber;
					int x = gObj[iMonIndex].X;
					int y = gObj[iMonIndex].Y;

					g_Log.Add("[DevilSquare] Boss %d %d %d create ", map, x, y);

					gObj[iMonIndex].TX = gObj[iMonIndex].X;
					gObj[iMonIndex].TY = gObj[iMonIndex].Y;
					gObj[iMonIndex].MTX = gObj[iMonIndex].X;
					gObj[iMonIndex].MTY = gObj[iMonIndex].Y;
					gObj[iMonIndex].StartX = gObj[iMonIndex].X;
					gObj[iMonIndex].StartY = gObj[iMonIndex].Y;
					gObj[iMonIndex].m_bDevilSquareIndex = this->m_iIndex;
					gObj[iMonIndex].DieRegen = FALSE;
					gObj[iMonIndex].m_PosNum = -1;
					gObj[iMonIndex].Live = TRUE;
					gObj[iMonIndex].m_State = 1;
				}
			}
		}
	}
}






WORD CDevilSquareGround::GetMonsterType(int currtime)
{
	WORD sTemp[MAX_ST_DEVILSQUARE_MONSTER];
	int icount = 0;

	for ( int i=0;i<MAX_ST_DEVILSQUARE_MONSTER;i++)
	{
		if ( this->m_DevilSquareMonsterInfo[i].m_Type != (WORD)-1 )
		{
			if ( currtime >= this->m_DevilSquareMonsterInfo[i].m_RegenStartTime )
			{
				if ( currtime <= this->m_DevilSquareMonsterInfo[i].m_RegenEndTime )
				{
					sTemp[icount] = this->m_DevilSquareMonsterInfo[i].m_Type;
					icount++;
				}
			}
		}
	}

	if ( icount == 0 )
	{
		return (BYTE)-1;
	}

	return sTemp[rand()%icount];
}




void CDevilSquareGround::ClearScore()
{
	this->m_DevilSquareRankList.clear();
}



void CDevilSquareGround::SortScore()
{
	std::sort( this->m_DevilSquareRankList.begin(), this->m_DevilSquareRankList.end(), DevilSquareScoreSort);
}



void CDevilSquareGround::InsertObj(LPOBJ lpObj)
{
	if ( lpObj->Authority != 2 )
	{
		if ( lpObj->Class >= 0 && lpObj->Class < MAX_TYPE_PLAYER)
		{
			if ( DS_LEVEL_RANGE(lpObj->m_bDevilSquareIndex) != FALSE )
			{
				lpObj->m_nEventScore +=  this->m_BonusScoreTable[lpObj->Class][lpObj->m_bDevilSquareIndex] / 100;
			}
		}

		this->m_DevilSquareRankList.push_back(lpObj);
	}
}



// S22 IGC.GameServer_R_dump.exe sub_1403A3180: rank, EXP/Zen, points,
// bags1..5, result and completion callback. Keep the native C1 limit of nine
// ranked rows plus the personal row; correct third-place preview/payment mismatch.
void CDevilSquareGround::SendScore()
{
	if(this->m_DevilSquareRankList.size() < 1)
	{
		return;
	}

	BYTE count = 1;
	int iUserCount = this->m_DevilSquareRankList.size();
	UINT64 iExp = 0;
	std::vector<OBJECTSTRUCT*>::iterator Itor;
	for(Itor = this->m_DevilSquareRankList.begin(); Itor != this->m_DevilSquareRankList.end(); Itor++)
	{
		LPOBJ lpObj = *Itor;
		memcpy(this->m_DevilSquareScoreInfoTOP10.Score[count].Name, lpObj->Name, MAX_ACCOUNT_LEN);
		this->m_DevilSquareScoreInfoTOP10.Score[count].TotalScore = lpObj->m_nEventScore;

		if(iUserCount <= 6)
		{
			if(count < 4) // For DS from 0 to 3
			{
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = this->m_Bonus[count - 1][0];
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = this->m_Bonus[count - 1][1];
			}
			else
			{
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = this->m_Bonus[3][0];
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = this->m_Bonus[3][1];
			}
		}
		else
		{
			int lc5 = count * 100 / iUserCount;

			if(count == 1)
			{
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = this->m_Bonus[0][0];
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = this->m_Bonus[0][1];
			}
			else if(lc5 <= 30)
			{
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = this->m_Bonus[1][0];
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = this->m_Bonus[1][1];
			}
			else if(lc5 <= 50)
			{
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = this->m_Bonus[2][0];
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = this->m_Bonus[2][1];
			}
			else
			{
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusZen = this->m_Bonus[3][0];
				this->m_DevilSquareScoreInfoTOP10.Score[count].BonusExp = this->m_Bonus[3][1];
			}
		}

		count++;

		if(count >= 10)
		{
			break;
		}
	}

	this->m_DevilSquareScoreInfoTOP10.Count = count;
	int iSize = count * 24 + 5;

	PHeadSetB((LPBYTE) & this->m_DevilSquareScoreInfoTOP10, 0x93, iSize);
	count = 1;

	Itor = this->m_DevilSquareRankList.begin();

	g_Log.Add("[DevilSquare] Rank [%d]", this->m_iIndex);

	for(; Itor != this->m_DevilSquareRankList.end(); Itor++)
	{
		LPOBJ lpObj = *Itor;
		if(iUserCount <= 6)
		{
			if(count < 4)
			{
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = this->m_Bonus[count - 1][0];
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = this->m_Bonus[count - 1][1];
			}
			else
			{
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = this->m_Bonus[3][0];
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = this->m_Bonus[3][1];
			}
		}
		else
		{
			int lc7 = count * 100 / iUserCount;

			if(count == 1)
			{
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = this->m_Bonus[0][0];
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = this->m_Bonus[0][1];
			}
			else if(lc7 <= 30)
			{
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = this->m_Bonus[1][0];
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = this->m_Bonus[1][1];
			}
			else if(lc7 <= 50)
			{
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = this->m_Bonus[2][0];
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = this->m_Bonus[2][1];
			}
			else
			{
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusZen = this->m_Bonus[3][0];
				this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = this->m_Bonus[3][1];
			}
		}

		if(lpObj->Type != OBJ_USER)
		{
			continue;
		}

		if(g_CrywolfSync.GetOccupationState() == 1 && g_CrywolfSync.GetApplyPenalty() == TRUE)
		{
			this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = (this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp * g_CrywolfSync.GetGettingExpPenaltyRate()) / 100;
		}

		int iKillPoint = g_EventMapPoint.GetUserPoint(lpObj);	// before the experience, see TakeReward
		int iEventPoint = iKillPoint;

		iExp = this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp;
		CheckItemOptForGetExpExRenewal(lpObj, NULL, iExp, 0, true);

		// the experience is added by gObjLevelUp / MasterLevelUp (dump 14066884B / 140527C9D)

		bool ret = false;

		if(iExp > 0)
		{
			ret = gObjLevelUp(lpObj, iExp, 0, "Devil Square");
		}

		lpObj->m_nEventMoney = this->m_DevilSquareScoreInfoTOP10.Score[0].BonusZen;

		if(gObjCheckMaxZen(lpObj->m_Index, lpObj->m_nEventMoney) == FALSE)
		{
			int Zen = MAX_ZEN - lpObj->m_PlayerData->Money;
			lpObj->m_PlayerData->Money += Zen;
		}
		else
		{
			lpObj->m_PlayerData->Money += lpObj->m_nEventMoney;
		}

		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

		if(ret == true)
		{
			if(iExp > 0)
			{
				GSProtocol.GCKillPlayerExpSend(lpObj->m_Index, (WORD)-1, iExp, 0, 0);
			}
		}

		this->SendRankingInfo(lpObj);

		g_Log.Add("Rank :[%d] : [%s][%s][%d][%d][%d]", count, lpObj->AccountID, lpObj->Name, lpObj->m_nEventMoney, lpObj->m_nEventExp, lpObj->m_nEventScore);
		memcpy(this->m_DevilSquareScoreInfoTOP10.Score[0].Name, lpObj->Name, MAX_ACCOUNT_LEN);
		this->m_DevilSquareScoreInfoTOP10.Score[0].TotalScore = lpObj->m_nEventScore;

		if(iExp == 0)
		{
			this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = 0;
		}
		else
		{
			this->m_DevilSquareScoreInfoTOP10.Score[0].BonusExp = iExp;
		}

		if(g_EventMapPoint.IsPointUser(lpObj) == true) // dump SendScore: points of the first three places
		{
			if(count >= 1 && count <= 3)
			{
				lpObj->m_PlayerData->m_iEventMapPoint += g_EventMapPoint.GetPoint(EVENTMAP_PNT_DS_RANKINGPLACE1 + count - 1);
			}

			g_Log.Add("[EventMap_INTGRTN][DS] ACC:%s, NAME:%s, AllPnt:%d, Rank :%d ", lpObj->AccountID, lpObj->Name,
					  lpObj->m_PlayerData->m_iEventMapPoint, count);
		}

		// server addition: the reward limits of EventMapPoint.xml for the item of the rank and the mastery boxes (given after this from
		// the points, CDevilSquare::CalcScore). InsertObj added the score bonus of the class, the rest comes from monsters. The points of
		// the rank alone are enough for a box, so a player without a hit or a kill of the party gets nothing
		int iBonusScore = (lpObj->Class >= 0 && lpObj->Class < MAX_TYPE_PLAYER && DS_LEVEL_RANGE(lpObj->m_bDevilSquareIndex) != FALSE) ?
			this->m_BonusScoreTable[lpObj->Class][lpObj->m_bDevilSquareIndex] / 100 : 0;
		bool bReward = count <= 5 || iKillPoint >= 0;

		if(iKillPoint >= 0)
		{
			iEventPoint = lpObj->m_PlayerData->m_iEventMapPoint;
		}

		if(bReward == true && g_EventMapPoint.TakeReward(lpObj, EVENTMAP_POINT_DEVILSQUARE, iEventPoint, lpObj->m_nEventScore > iBonusScore || iKillPoint > 0) == false)
		{
			g_EventMapPoint.ResetPoint(lpObj);
			bReward = false;
		}

		// Native event bag key is the one-based rank, only places1..5.
		if(bReward == true && count >= 1 && count <= 5)
		{
			g_BagManager.SearchAndUseBag(lpObj->m_Index, BAG_EVENT, count, lpObj->m_Index);
		}

		this->m_DevilSquareScoreInfoTOP10.MyRank = count;
		count++;

		IOCP.DataSend(lpObj->m_Index, (BYTE*)&this->m_DevilSquareScoreInfoTOP10, iSize);

		if(bReward == true)
		{
			g_CashShop.AddCoin(lpObj, EVENT_DS);
		}

		g_MuQuest.Event(lpObj->m_Index, -1, MUQUEST_KIND_DS_CLEAR, 0);

		lpObj->m_nEventScore = 0;
		lpObj->m_nEventMoney = 0;
		lpObj->m_nEventExp = 0;
	}
}




void CDevilSquareGround::SendRankingInfo(LPOBJ lpObj)
{
	if ( lpObj->m_nEventScore <= 0 )
	{
		return;
	}

	PMSG_ANS_EVENTUSERSCORE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBD, 0x00, sizeof(pMsg));
	pMsg.Score = lpObj->m_nEventScore;
	pMsg.SquareNum = lpObj->m_bDevilSquareIndex + 1;
	pMsg.Class = lpObj->Class << 4;
	pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode();
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.GameID, lpObj->Name, MAX_ACCOUNT_LEN);

	wsExDbCli.DataSend((char *)&pMsg, pMsg.h.size);
}

BOOL CDevilSquareGround::AddUser(int aIndex)
{
	EnterCriticalSection(&this->m_criti);

	for(int i=0;i<10;i++)
	{
		if(this->m_iUserIndex[i] == -1)
		{
			this->m_iUserIndex[i] = aIndex;
			LeaveCriticalSection(&this->m_criti);
			return TRUE;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return FALSE;

}

BOOL CDevilSquareGround::DelUser(int aIndex)
{
	EnterCriticalSection(&this->m_criti);

	for(int i=0;i<10;i++)
	{
		if(this->m_iUserIndex[i] == aIndex)
		{
			this->m_iUserIndex[i] = -1;
			LeaveCriticalSection(&this->m_criti);
			return TRUE;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return FALSE;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

