//////////////////////////////////////////////////////////////////////
// QuestInfo.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-05-09
// ------------------------------
#include "stdafx.h"
#include "QuestInfo.h"
#include "TLog.h"
#include "GameMain.h"
#include "protocol.h"
#include "gObjMonster.h"
#include "DSProtocol.h"
#include "configread.h"
#include "MasterLevelSkillTreeSystem.h"
#include "winutil.h"
#include "InstanceSystem.h"
#include "ClassQuestZone.h"
#include "GremoryCase.h"
#include "AbilityCard.h"

// GS-N 0.99.60T 0x0046EBF0
//	GS-N	1.00.18	JPN	0x00485BA0	-	Completed

//CQuestInfo::QuestClear Weird type of compilation
unsigned char QuestBitMask[8];
CQuestInfo g_QuestInfo;

// the change-up bits of DbClass (0x01 2nd .. 0x08 5th class), ChangeUP is the highest one (GetChangeUpLevel)
static void QuestSetChangeUp(LPOBJ lpObj, BYTE btBit)
{
	lpObj->m_PlayerData->DbClass |= btBit;

	lpObj->m_PlayerData->ChangeUP = GetChangeUpLevel(lpObj->m_PlayerData->DbClass);
	gObjMakePreviewCharSet(lpObj->m_Index);
}



char sQuestString[4][50] = { "None", "Accept", "Clear", "None"};	// THIS IS NOT THE PLACE OF THIS VARIABLE



CQuestInfo::CQuestInfo()
{
	QuestBitMask[0]=0xFC;
	QuestBitMask[1]=0xFC;
	QuestBitMask[2]=0xF3;
	QuestBitMask[3]=0xF3;
	QuestBitMask[4]=0xCF;
	QuestBitMask[5]=0xCF;
	QuestBitMask[6]=0x3F;
	QuestBitMask[7]=0x3F;

	this->Init();
}

CQuestInfo::~CQuestInfo()
{
	return;
}

void CQuestInfo::Init()
{
	this->m_QuestCount = 0;
	memset(this->QuestInfo, -1, sizeof(this->QuestInfo));

	for ( int i=0;i<MAX_QUEST_INFO;i++)
	{
		this->QuestInfo[i].QuestConditionCount=0;
		this->QuestInfo[i].QuestSubInfoCount= 0;
	}
}

BOOL CQuestInfo::LoadQuestInfo(char * filename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("load error %s (%s)", filename, res.description());
		return false;
	}

	this->Init();

	pugi::xml_node main = file.child("ClassQuest");

	this->m_bItemToInventory = main.attribute("ItemToInventory").as_bool(false);

	for (pugi::xml_node quest_info = main.child("QuestInfo"); quest_info; quest_info = quest_info.next_sibling())
	{
		int iQuestIndex = quest_info.attribute("Index").as_int();

		if (iQuestIndex < 0 || iQuestIndex >= MAX_QUEST_INFO)
		{
			g_Log.MsgBox("Error in %s - iQuestIndex out of range (%d)", __FUNCTION__, iQuestIndex);
			continue;
		}

		this->QuestInfo[iQuestIndex].QuestIndex = iQuestIndex;
		this->QuestInfo[iQuestIndex].QuestStartType = quest_info.attribute("Type").as_int();
		this->QuestInfo[iQuestIndex].QuestStartSubType = quest_info.attribute("SubType").as_int();
		strcpy(this->QuestInfo[iQuestIndex].Name, quest_info.attribute("Name").as_string());

		this->QuestInfo[iQuestIndex].QuestSubInfoCount = 0;
		this->QuestInfo[iQuestIndex].QuestConditionCount = 0;

		pugi::xml_node quest_job = quest_info.child("QuestJob");

		for (pugi::xml_node job = quest_job.child("Job"); job; job = job.next_sibling())
		{
			int iSubInfoCount = this->QuestInfo[iQuestIndex].QuestSubInfoCount;

			if (iSubInfoCount >= MAX_SUBINFO_QUEST)
			{
				g_Log.AddC(TColor::Red, "[Quest] Quest %d has more than %d Job rows, the rest is ignored", iQuestIndex, MAX_SUBINFO_QUEST);
				break;
			}

			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].QuestType				= job.attribute("Type").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].NeedType				= job.attribute("ReqItemCat").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].NeedSubType			= job.attribute("ReqItemIndex").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].ItemLevel				= job.attribute("ItemLevel").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].NeedNumber				= job.attribute("ItemCount").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].NeedTargetMinLevel		= job.attribute("MonsterMinLevel").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].NeedTargetMaxLevel		= job.attribute("MonsterMaxLevel").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].NeedDropRate			= job.attribute("DropRate").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].RewardType				= job.attribute("RewardType").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].RewardSubType			= job.attribute("RewardSubType").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].RewardCount			= job.attribute("RewardCount").as_int();
			this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].LinkConditionIndex		= job.attribute("LinkConditionIndex").as_int();
			// S22: 16 class columns (ClassQuest.xml)
			for (int iClass = 0; iClass < MAX_TYPE_PLAYER; iClass++)
			{
				this->QuestInfo[iQuestIndex].QuestSubInfo[iSubInfoCount].RequireClass[iClass] = job.attribute(GetCharacterClassName(iClass, false)).as_int();
			}
			this->QuestInfo[iQuestIndex].QuestSubInfoCount++;
		}

		pugi::xml_node quest_condition = quest_info.child("QuestCondition");

		for (pugi::xml_node condition = quest_condition.child("Condition"); condition; condition = condition.next_sibling())
		{
			int iConditionCount = this->QuestInfo[iQuestIndex].QuestConditionCount;

			if (iConditionCount >= MAX_CONDITION_QUEST)
			{
				g_Log.AddC(TColor::Red, "[Quest] Quest %d has more than %d Condition rows, the rest is ignored", iQuestIndex, MAX_CONDITION_QUEST);
				break;
			}

			this->QuestInfo[iQuestIndex].QuestCondition[iConditionCount].Index				= condition.attribute("Type").as_int();
			this->QuestInfo[iQuestIndex].QuestCondition[iConditionCount].NeedQuestIndex		= condition.attribute("Index").as_int();
			this->QuestInfo[iQuestIndex].QuestCondition[iConditionCount].MinLevel			= condition.attribute("MinLevel").as_int();
			this->QuestInfo[iQuestIndex].QuestCondition[iConditionCount].MaxLevel			= condition.attribute("MaxLevel").as_int();
			this->QuestInfo[iQuestIndex].QuestCondition[iConditionCount].ReqStr				= condition.attribute("ReqStrength").as_int();
			this->QuestInfo[iQuestIndex].QuestCondition[iConditionCount].NeedZen			= condition.attribute("ReqMoney").as_int();
			this->QuestInfo[iQuestIndex].QuestCondition[iConditionCount].StartContext		= condition.attribute("StartContext").as_int();
			this->QuestInfo[iQuestIndex].QuestConditionCount++;
		}

		g_Log.Add("[Quest] (%s) Load : Index %d, SubInfoCount %d, ConditionCount %d",
			this->QuestInfo[iQuestIndex].Name, iQuestIndex, this->QuestInfo[iQuestIndex].QuestSubInfoCount, this->QuestInfo[iQuestIndex].QuestConditionCount);

		this->m_QuestCount++;
	}
					
	this->InitQuestItem();
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_14062D3D0 (end of LoadQuestInfo 14062CD70): marks the items the quests ask for
void CQuestInfo::InitQuestItem()
{
	int questcount = this->GetQeustCount();
	int foundquest = 0;
	LPQUEST_INFO lpQuestInfo;
	LPQUEST_SUB_INFO lpSubInfo;

	for (int i=0;i<MAX_QUEST_INFO;i++)
	{
		lpQuestInfo = this->GetQuestInfo(i);

		if ( lpQuestInfo == NULL )
		{
			continue;
		}

		for ( int n=0;n<lpQuestInfo->QuestSubInfoCount;n++)
		{
			lpSubInfo = &lpQuestInfo->QuestSubInfo[n];

			if ( lpSubInfo != NULL )
			{
				if ( lpSubInfo->QuestType == 1 )
				{
					LPITEM_ATTRIBUTE p = &ItemAttribute[ITEMGET(lpSubInfo->NeedType, lpSubInfo->NeedSubType) ];

					// S22 IGC.GameServer_R_dump.exe sub_14062D3D0 14062D43F: the common jewels (ItemKindB 56) never become quest items
					// and an item already marked is not logged again
					if (p->ItemKindB == ITEM_KIND_B_COMMON_JEWEL || p->QuestItem == true)
					{
						continue;
					}

					p->QuestItem = TRUE;
					g_Log.Add("[Quest] [SetQuestItem] %s", p->Name);
				}
			}
		}
		foundquest++;
		if ( foundquest == questcount )
		{
			return;
		}
	}
}

BOOL CQuestInfo::IsQuest(int QuestIndex)
{
	if ( QuestIndex < 0 || QuestIndex >= MAX_QUEST_INFO )
	{
		return false;
	}

	if ( this->QuestInfo[QuestIndex].QuestIndex == -1 )
	{
		return false;
	}

	return true;
}

// dump 14062FF50: stat points given by the sub quests of a quest for this user (RewardType 200 / 201 and RewardSubType 200)
int CQuestInfo::GetQuestRewardStatPoint(LPOBJ lpObj, int QuestIndex)
{
	LPQUEST_INFO lpQuestInfo = this->GetQuestInfo(QuestIndex);

	if (lpQuestInfo == NULL || lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	int iPoint = 0;

	for (int n = 0; n < lpQuestInfo->QuestSubInfoCount; n++)
	{
		LPQUEST_SUB_INFO lpSubInfo = this->GetSubquestInfo(lpObj, lpQuestInfo, n);

		if (lpSubInfo == NULL)
		{
			continue;
		}

		if (lpSubInfo->RewardType == QUEST_COMPENSATION_STATUP || lpSubInfo->RewardType == QUEST_COMPENSATION_CHANGEUP)
		{
			iPoint += lpSubInfo->RewardCount;
		}

		if (lpSubInfo->RewardSubType == QUEST_COMPENSATION_STATUP)
		{
			iPoint += lpSubInfo->RewardCount;
		}
	}

	return iPoint;
}

int CQuestInfo::GetQuestState(LPOBJ lpObj, int QuestIndex)
{
	if ( QuestIndex < 0 || QuestIndex >= MAX_QUEST_INFO )
	{
		return false;
	}

	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	int index = (QuestIndex) /4;
	int shift = (QuestIndex % 4) *2;
	return (lpObj->m_PlayerData->m_Quest[index] >> shift) &3;
}

BYTE CQuestInfo::GetQuestStateBYTE(LPOBJ lpObj, int QuestIndex)
{
	if ( QuestIndex < 0 || QuestIndex >= MAX_QUEST_INFO )
	{
		return false;
	}

	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}
	
	int index = (QuestIndex / 4);
	return lpObj->m_PlayerData->m_Quest[index];
}

// dump 14062D540: bForceClear clears the quest whatever its state and conditions, keeping the master level data (ClassUPCMD)
BYTE CQuestInfo::SetQuestState(LPOBJ lpObj, int QuestIndex, int State, bool bForceClear)
{
	if ( QuestIndex < 0 || QuestIndex >= MAX_QUEST_INFO )
	{
		return -1;
	}

	if ( lpObj->Type != OBJ_USER )
	{
		return -1;
	}

	int QuestState = this->GetQuestState(lpObj, QuestIndex);

	if (bForceClear == true)
	{
		this->QuestClear(lpObj, QuestIndex, true);
		State = 2;
		g_Log.Add("[Quest] ClearQuest [%s][%s] (%s)", lpObj->AccountID, lpObj->Name,
			(this->GetQuestInfo(QuestIndex) != NULL) ? this->GetQuestInfo(QuestIndex)->Name : "");
	}
	else if ( QuestState == 3 || QuestState == 0)
	{
		BYTE btCond = this->QuestRunConditionCheck(lpObj, QuestIndex);

		if ( btCond != 0 )
		{
			return btCond;
		}

		this->QuestAccept(lpObj, QuestIndex);
		g_Log.Add("[Quest] AcceptQuest [%s][%s] (%s)", lpObj->AccountID, lpObj->Name,
			this->GetQuestInfo(QuestIndex)->Name);
		State = 1;
	}
	else if ( QuestState == 1 )
	{
		BYTE btCond = this->QuestClearConditionCheck(lpObj, QuestIndex);

		if ( btCond != 0 )
		{
			return btCond;
		}

		this->QuestClear(lpObj, QuestIndex);
		State = 2;
		g_Log.Add("[Quest] ClearQuest [%s][%s] (%s)", lpObj->AccountID, lpObj->Name,
			this->GetQuestInfo(QuestIndex)->Name);
	}
	else
	{
		return -1;
	}

	int index = (QuestIndex / 4);
	int shift =  (QuestIndex % 4) *2;
	lpObj->m_PlayerData->m_Quest[index] &= QuestBitMask[shift];
	lpObj->m_PlayerData->m_Quest[index] |= (State&3) << shift;
	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_14062D6B0 (called by gObjSetCharacter for the starter quests): the 2 bit state of the quest is
// written as given (no condition, accept or reward); 0xFF for a non user, else 0. The mask is QuestBitMask[(QuestIndex % 4) * 2]
// (dump table 140D878B0)
unsigned char CQuestInfo::SetQuestStateRaw(LPOBJ lpObj, int QuestIndex, int State)
{
	if (lpObj->Type != OBJ_USER)
	{
		return -1;
	}

	int index = QuestIndex / 4;
	int shift = (QuestIndex % 4) * 2;

	lpObj->m_PlayerData->m_Quest[index] &= QuestBitMask[shift];
	lpObj->m_PlayerData->m_Quest[index] |= (State & 3) << shift;

	return 0;
}

BYTE CQuestInfo::ReSetQuestState(LPOBJ lpObj, int QuestIndex)
{
	if(lpObj->Type != OBJ_USER)
	{
		return -1;
	}

	int State = 3;
	int index = (QuestIndex/4);
	int shift = (QuestIndex % 4)*2;
	lpObj->m_PlayerData->m_Quest[index] &= QuestBitMask[shift];
	lpObj->m_PlayerData->m_Quest[index] |= (State&3) << shift;

	return 0;
}

LPQUEST_INFO CQuestInfo::GetQuestInfo(int QuestIndex)
{
	if ( QuestIndex < 0 || QuestIndex >= MAX_QUEST_INFO )
	{
		return false;
	}
	
	if ( this->QuestInfo[QuestIndex].QuestIndex == -1 )
	{
		return NULL;
	}

	return &this->QuestInfo[QuestIndex];
}

// dump 14062D7B0: RequireClass 0 no, 1 any, 2..5 the 2nd..5th class
LPQUEST_SUB_INFO CQuestInfo::GetSubquestInfo(LPOBJ lpObj, LPQUEST_INFO lpQuestInfo, int subquestindex)
{
	if ( lpQuestInfo == NULL || subquestindex < 0 || subquestindex >= MAX_SUBINFO_QUEST || lpObj->Type != OBJ_USER )
	{
		return NULL;
	}

	LPQUEST_SUB_INFO lpSubInfo = &lpQuestInfo->QuestSubInfo[subquestindex];
	int iRequire = lpSubInfo->RequireClass[lpObj->Class];

	if ( iRequire == 0 || this->HasClassLevel(lpObj, iRequire) == false )
	{
		return NULL;
	}

	return lpSubInfo;
}

bool CQuestInfo::HasClassLevel(LPOBJ lpObj, int iRequire)	// PlayerData+149..152 in the dump = the change-up bits of DbClass
{
	if ( iRequire < 2 || iRequire > 5 )
	{
		return true;
	}

	return (lpObj->m_PlayerData->DbClass & (1 << (iRequire - 2))) != 0;
}

LPQUEST_CONDITION CQuestInfo::GetQuestCondition(LPQUEST_INFO lpQuestInfo, int conditionindex)
{
	if ( lpQuestInfo == NULL )
	{
		return NULL;
	}

	if ( conditionindex < 0 || conditionindex > MAX_CONDITION_QUEST )
	{
		return NULL;
	}

	return &lpQuestInfo->QuestCondition[conditionindex];
}

BYTE CQuestInfo::QuestClearConditionCheck(LPOBJ lpObj, int QuestIndex)
{
	LPQUEST_INFO lpQuestInfo = this->GetQuestInfo(QuestIndex);

	if ( lpQuestInfo == NULL )
	{
		return -1;
	}

	int subquestcount = lpQuestInfo->QuestSubInfoCount;
	int concount = lpQuestInfo->QuestConditionCount;
	LPQUEST_SUB_INFO lpSubInfo;
	BOOL bFoundSubQuest = FALSE;
	

	for ( int subquest=0;subquest<subquestcount;subquest++)
	{
		lpSubInfo = this->GetSubquestInfo(lpObj, lpQuestInfo, subquest);

		if ( lpSubInfo != NULL )
		{
			bFoundSubQuest = TRUE;

			if ( lpSubInfo->QuestType == 1 )
			{
				int NumberItemQuestFound = gObjGetItemCountInIventory(lpObj->m_Index, lpSubInfo->NeedType, lpSubInfo->NeedSubType, lpSubInfo->ItemLevel);

				if ( NumberItemQuestFound < lpSubInfo->NeedNumber)
				{
					return 1;
				}
			}
			else if ( lpSubInfo->QuestType == 2)
			{
				int NumberMonsterKillCount = this->GetQuestKillCount(lpObj, QuestIndex, lpSubInfo->NeedType);

				if ( NumberMonsterKillCount < lpSubInfo->NeedNumber)
				{
					return 1;
				}
			}
		}
	}

	if ( bFoundSubQuest == FALSE )
	{
		return -1;
	}

	return 0;
}

// dump 14062D930: kills of a monster for the accepted quest
int CQuestInfo::GetQuestKillCount(LPOBJ lpObj, int iQuestIndex, int iMonster)
{
	if ( lpObj->Type != OBJ_USER || this->GetQuestState(lpObj, iQuestIndex) != QS_ACCEPT )
	{
		return 0;
	}

	QUEST_MONSTER_KILL_INFO & Info = lpObj->m_PlayerData->m_QuestKillInfo;

	for ( int i = 0; i < MAX_QUEST_MONSTER_KILL; i++ )
	{
		if ( Info.Kill[i].sMonster == iMonster )
		{
			return Info.Kill[i].sCount;
		}
	}

	return 0;
}

BYTE CQuestInfo::QuestRunConditionCheck(LPOBJ lpObj, int QuestIndex)
{
	LPQUEST_INFO lpQuestInfo = this->GetQuestInfo(QuestIndex);

	if ( lpQuestInfo == NULL )
	{
		return -1;
	}

	int subquestcount = lpQuestInfo->QuestSubInfoCount;
	int concount = lpQuestInfo->QuestConditionCount;
	LPQUEST_SUB_INFO lpSubInfo;
	LPQUEST_CONDITION lpCondition;
	BOOL bFoundSubQuest = FALSE;

	for ( int subquest=0;subquest<subquestcount;subquest++)
	{
		lpSubInfo = this->GetSubquestInfo(lpObj, lpQuestInfo, subquest);

		if ( lpSubInfo != NULL )
		{
			bFoundSubQuest = TRUE;

			for ( int i=0;i<concount;i++)
			{
				lpCondition = this->GetQuestCondition(lpQuestInfo, i);

				if ( lpCondition != NULL && lpCondition->Index == -1)
				{
					if ( this->CompareCondition(lpObj, lpCondition) == FALSE )
					{
						return lpCondition->StartContext;
					}
				}
				else if ( lpCondition != NULL && lpCondition->Index == lpSubInfo->LinkConditionIndex )
				{
					if ( this->CompareCondition(lpObj, lpCondition) == 0)
					{
						return lpCondition->StartContext;
					}
				}
				else if ( lpCondition == NULL )
				{
					return -1;
				}
			}

		}
	}

	if ( bFoundSubQuest == FALSE )
	{
		return -1;
	}

	return 0;
}

BOOL CQuestInfo::CompareCondition(LPOBJ lpObj, LPQUEST_CONDITION lpCondition)
{
	if ( lpObj->Type != OBJ_USER )
	{
		return FALSE;
	}

	if ( lpCondition->NeedQuestIndex != -1 )
	{
		if ( this->GetQuestState(lpObj, lpCondition->NeedQuestIndex) != 2 )
		{
			return FALSE;
		}
	}

	if ( lpCondition->MinLevel != 0 )
	{
		if ( lpCondition->MinLevel > lpObj->Level + lpObj->m_PlayerData->MasterLevel )	// S22: the master level counts
		{
			return FALSE;
		}
	}

	if ( lpCondition->MaxLevel != 0 )
	{
		if ( lpCondition->MaxLevel < lpObj->Level )
		{
			return FALSE;
		}
	}

	if ( lpCondition->NeedZen > lpObj->m_PlayerData->Money )
	{
		return FALSE;
	}

	if ( lpCondition->ReqStr > lpObj->m_PlayerData->Strength + lpObj->AddStrength)
	{
		return FALSE;
	}

	return TRUE;

}



// dump CQuestInfo::NpcTalk: the quest of the NPC, the kill info has to be ready (SendQuestMonsterKill)
BOOL CQuestInfo::NpcTalk(LPOBJ lpNpc, LPOBJ lpObj)
{
	int questcount = this->GetQeustCount();
	int foundquest = 0;
	int queststate = -1;
	int questindex = -1;

	for ( int i = 0; i < MAX_QUEST_INFO; i++ )
	{
		LPQUEST_INFO lpQuestInfo = this->GetQuestInfo(i);

		if ( lpQuestInfo == NULL )
		{
			continue;
		}

		if ( lpQuestInfo->QuestStartType == 2 && lpNpc->Class == lpQuestInfo->QuestStartSubType )	// NPC click
		{
			if ( queststate == -1 )
			{
				if ( lpObj->Class == CLASS_GROWLANCER && lpQuestInfo->QuestIndex <= 2 )	// the Grow Lancer starts with the 2nd class
				{
					continue;
				}

				questindex = lpQuestInfo->QuestIndex;
				queststate = this->GetQuestState(lpObj, questindex);
			}
			else if ( queststate == 2 )
			{
				for ( int n = 0; n < lpQuestInfo->QuestSubInfoCount; n++ )
				{
					if ( this->GetSubquestInfo(lpObj, lpQuestInfo, n) != NULL )
					{
						questindex = lpQuestInfo->QuestIndex;
						queststate = this->GetQuestState(lpObj, questindex);
					}
				}
			}
		}

		if ( ++foundquest == questcount )
		{
			break;
		}
	}

	if ( queststate == -1 || this->SendQuestMonsterKill(lpObj, questindex) != 1 )
	{
		return false;
	}

	GSProtocol.GCSendQuestInfo(lpObj->m_Index, questindex);
	lpObj->m_IfState.type = 10;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.use = 1;
	lpObj->TargetNpcNumber = lpNpc->m_Index;
	return true;
}


// Not in the dump, ItemToInventory of ClassQuest.xml: the quest item goes to the inventory of its user. The helper of the client does
// not pick up quest items, so with it (or offline) the item disappeared on the ground after 60 s. Without room it drops as before
void CQuestInfo::GiveQuestItem(LPOBJ lpMonster, LPOBJ lpUser, int iType, int iLevel)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iType);

	if (this->m_bItemToInventory == true && lpAttr != NULL && lpAttr->QuestItem != false && CheckInventoryEmptySpace(lpUser, lpAttr->Height, lpAttr->Width) != FALSE)
	{
		ULONGLONG & Given = this->m_mapItemGiven[((DWORD)lpUser->m_Index << 16) | (WORD)iType];

		if (GetTickCount64() - Given < 3000)	// the item of the last kill is still on its way from the DataServer
		{
			return;
		}

		Given = GetTickCount64();
		ItemSerialCreateSend(lpUser->m_Index, ITEMCREATE_INVENTORY_INSERT, 0, 0, iType, iLevel, 0, 0, 0, 0, lpUser->m_Index, 0, 0, 0, NULL, 0);

		char szMsg[128];
		sprintf(szMsg, "[Quest] %s", lpAttr->Name);
		GSProtocol.GCServerMsgStringSend(szMsg, lpUser->m_Index, 1);
		return;
	}

	ItemSerialCreateSend(lpMonster->m_Index, GetItemCreateMapNumber(lpMonster->MapNumber), lpMonster->X, lpMonster->Y, iType, iLevel, 0, 0, 0, 0, lpUser->m_Index, 0, 0, 0, NULL, 0);
}

BOOL CQuestInfo::MonsterItemDrop(LPOBJ lpObj)
{
	int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

	if ( MaxHitUser == -1 )
	{
		return false;
	}

	LPOBJ lpTarget = &gObj[MaxHitUser];
	int questcount = this->GetQeustCount();
	int foundquest = 0;
	LPQUEST_INFO lpQuestInfo;
	LPQUEST_SUB_INFO lpSubInfo;
	int type;
	int level;
	int x;
	int y;
	float dur = 0;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;

	if(gParty.GetPartyCount(lpTarget->PartyNumber) > 0)
	{ 
		return this->MonsterItemDropParty(lpObj, lpTarget);
	}

	for ( int i=0;i<MAX_QUEST_INFO;i++)
	{
		lpQuestInfo = this->GetQuestInfo(i);

		if ( lpQuestInfo == NULL )
		{
			continue;
		}

		for ( int n =0;n<lpQuestInfo->QuestSubInfoCount;n++)
		{
			lpSubInfo = this->GetSubquestInfo(lpTarget, lpQuestInfo, n);
			
			if ( lpSubInfo != NULL )
			{
				if ( lpSubInfo->QuestType == 1 )
				{
					if ( (lpObj->Level >= lpSubInfo->NeedTargetMinLevel && lpObj->Level <= lpSubInfo->NeedTargetMaxLevel && lpSubInfo->NeedTargetMinLevel != -1) || (lpSubInfo->NeedTargetMinLevel == -1 && lpSubInfo->NeedTargetMaxLevel == lpObj->Class) )
					{
						if ( this->GetQuestState(lpTarget, lpQuestInfo->QuestIndex) == TRUE )
						{
							if ( (rand() % ITEM_QUEST_DROP_PROBABILITY) < lpSubInfo->NeedDropRate)
							{
								int itemcount = gObjGetItemCountInIventory(MaxHitUser, lpSubInfo->NeedType,
									lpSubInfo->NeedSubType, lpSubInfo->ItemLevel);
																		
								if ( itemcount >= lpSubInfo->NeedNumber)
								{
									continue;
								}
																												
								dur = 0;
								x = lpObj->X;
								y = lpObj->Y;
								level = lpSubInfo->ItemLevel;
								type = ItemGetNumberMake(lpSubInfo->NeedType, lpSubInfo->NeedSubType);
								this->GiveQuestItem(lpObj, lpTarget, type, level);
								g_Log.Add("[Quest] Quest Item Drop [%s]: [%s][%s] (%s) (%d,%d)", lpObj->Name,
									lpTarget->AccountID, lpTarget->Name, lpQuestInfo->Name, lpSubInfo->NeedType,
									lpSubInfo->NeedSubType);
								return true;
							}				
						}
					}
				}
			}
		}

		foundquest++;

		if ( foundquest == questcount )
		{
			break;
		}
	}

	return false;
}

BOOL CQuestInfo::MonsterItemDropParty(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	int questcount = this->GetQeustCount();
	int foundquest = 0;
	LPQUEST_INFO lpQuestInfo;
	LPQUEST_SUB_INFO lpSubInfo;
	int type;
	int level;
	int x;
	int y;
	float dur = 0;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;

	for(int i=0;i<MAX_USER_IN_PARTY;i++)
	{
		int aIndex = gParty.m_PartyS[lpTargetObj->PartyNumber].Number[i];

		if(aIndex >= 0 && gObj[aIndex].MapNumber == lpTargetObj->MapNumber)
		{
			LPOBJ lpPartyObj = &gObj[aIndex];

			for ( int j=0;j<MAX_QUEST_INFO;j++)
			{
				lpQuestInfo = this->GetQuestInfo(j);

				if ( lpQuestInfo == NULL )
				{
					continue;
				}

				for ( int n =0;n<lpQuestInfo->QuestSubInfoCount;n++)
				{
					lpSubInfo = this->GetSubquestInfo(lpPartyObj, lpQuestInfo, n);
			
					if ( lpSubInfo != NULL )
					{
						if ( lpSubInfo->QuestType == 1 )
						{
							if ( (lpObj->Level >= lpSubInfo->NeedTargetMinLevel && lpObj->Level <= lpSubInfo->NeedTargetMaxLevel && lpSubInfo->NeedTargetMinLevel != -1) || (lpSubInfo->NeedTargetMinLevel == -1 && lpSubInfo->NeedTargetMaxLevel == lpObj->Class) )
							{
								if ( this->GetQuestState(lpPartyObj, lpQuestInfo->QuestIndex) == TRUE )
								{
									if ( (rand() % ITEM_QUEST_DROP_PROBABILITY) < lpSubInfo->NeedDropRate)
									{
										int itemcount = gObjGetItemCountInIventory(aIndex, lpSubInfo->NeedType,
											lpSubInfo->NeedSubType, lpSubInfo->ItemLevel);
																		
										if ( itemcount >= lpSubInfo->NeedNumber)
										{
											continue;
										}
																												
										dur = 0;
										x = lpObj->X;
										y = lpObj->Y;
										level = lpSubInfo->ItemLevel;
										type = ItemGetNumberMake(lpSubInfo->NeedType, lpSubInfo->NeedSubType);
										this->GiveQuestItem(lpObj, lpPartyObj, type, level);
										g_Log.Add("[Quest] Quest Item Drop(Party) [%s]: [%s][%s] (%s) (%d,%d)", lpObj->Name,
											lpPartyObj->AccountID, lpPartyObj->Name, lpQuestInfo->Name, lpSubInfo->NeedType,
											lpSubInfo->NeedSubType);
										return true;
									}
								}
							}
						}
					}
				}

				foundquest++;

				if( foundquest == questcount )
				{
					break;
				}
			}
		}
	}

	return false;
}

// dump 14062E170: the kill jobs of the top hitter and of the party members on the map within 25; the monsters of the 4th / 5th
// class quest areas count only on the instance server
BOOL CQuestInfo::AddMonsterKillCount(LPOBJ lpObj, int iKiller)	// iKiller: when nobody is in the hit list yet
{
	int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);

	if ( MaxHitUser == -1 )
	{
		MaxHitUser = iKiller;
	}

	if ( MaxHitUser == -1 )
	{
		return false;
	}

	LPOBJ lpTarget = &gObj[MaxHitUser];

	if ( lpTarget->Type != OBJ_USER )
	{
		return false;
	}

	int iClass = lpObj->Class;

	if ( (iClass == 763 || iClass == 767 || iClass == 770 || iClass == 771 || iClass == 937 || iClass == 938) && IsInstanceSystemServer() == FALSE )
	{
		return false;
	}

	if ( lpTarget->PartyNumber < 0 )
	{
		this->AddQuestMonsterKill(lpTarget, iClass);
		return true;
	}

	for ( int i = 0; i < MAX_USER_IN_PARTY; i++ )
	{
		int aIndex = gParty.m_PartyS[lpTarget->PartyNumber].Number[i];

		if ( ObjectMaxRange(aIndex) == false )
		{
			continue;
		}

		LPOBJ lpPartyObj = &gObj[aIndex];

		if ( lpPartyObj->Connected == PLAYER_PLAYING && lpPartyObj->Type == OBJ_USER && lpPartyObj->Live != FALSE &&
			lpPartyObj->MapNumber == lpTarget->MapNumber && gObjCalDistance(lpTarget, lpPartyObj) <= 25 )
		{
			this->AddQuestMonsterKill(lpPartyObj, iClass);
		}
	}

	return true;
}

void CQuestInfo::AddQuestMonsterKill(LPOBJ lpObj, int iMonster)
{
	QUEST_MONSTER_KILL_INFO & Info = lpObj->m_PlayerData->m_QuestKillInfo;

	if ( Info.sQuestIndex == -1 )
	{
		return;
	}

	for ( int i = 0; i < MAX_QUEST_MONSTER_KILL; i++ )
	{
		if ( Info.Kill[i].sMonster == iMonster && Info.Kill[i].sCount <= 100 )
		{
			Info.Kill[i].sCount++;
			this->SendQuestMonsterKillUpdate(lpObj->m_Index);
			return;
		}
	}
}



// dump 14062E670: the zen of the conditions linked to the jobs; the kill jobs go to the kill info
BOOL CQuestInfo::QuestAccept(LPOBJ lpObj, int QuestIndex)
{
	LPQUEST_INFO lpQuestInfo = this->GetQuestInfo(QuestIndex);

	if ( lpQuestInfo == NULL || lpObj->Type != OBJ_USER )
	{
		return 0xFF;
	}

	int NeedZen = 0;

	for ( int subquest = 0; subquest < lpQuestInfo->QuestSubInfoCount; subquest++ )
	{
		LPQUEST_SUB_INFO lpSubInfo = this->GetSubquestInfo(lpObj, lpQuestInfo, subquest);

		if ( lpSubInfo == NULL )
		{
			continue;
		}

		for ( int n = 0; n < lpQuestInfo->QuestConditionCount; n++ )
		{
			LPQUEST_CONDITION lpCondition = this->GetQuestCondition(lpQuestInfo, n);

			if ( lpCondition != NULL && (lpCondition->Index == -1 || lpCondition->Index == lpSubInfo->LinkConditionIndex) )
			{
				NeedZen += lpCondition->NeedZen;
			}
		}

		if ( lpSubInfo->QuestType == 2 )
		{
			QUEST_MONSTER_KILL_INFO & Info = lpObj->m_PlayerData->m_QuestKillInfo;

			if ( Info.sQuestIndex == -1 )
			{
				Info.sQuestIndex = QuestIndex;
			}

			for ( int i = 0; i < MAX_QUEST_MONSTER_KILL; i++ )
			{
				if ( Info.Kill[i].sMonster == -1 )
				{
					Info.Kill[i].sMonster = lpSubInfo->NeedType;
					Info.Kill[i].sCount = 0;
					break;
				}
			}

			g_Log.Add("[Quest] Quest Accept - MonsterKillCount Set (%s) : [%s][%s]", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name);
		}
	}

	lpObj->m_PlayerData->Money -= NeedZen;
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	return true;
}

// dump CQuestInfo::QuestClear: rewards 200..208, RewardSubType 200 adds the RewardCount stat points
BOOL CQuestInfo::QuestClear(LPOBJ lpObj, int QuestIndex, bool bKeepMasterData)
{
	LPQUEST_INFO lpQuestInfo = this->GetQuestInfo(QuestIndex);

	if ( lpQuestInfo == NULL || lpObj->Type != OBJ_USER )
	{
		return 0xFF;
	}

	for ( int subquest = 0; subquest < lpQuestInfo->QuestSubInfoCount; subquest++ )
	{
		LPQUEST_SUB_INFO lpSubInfo = this->GetSubquestInfo(lpObj, lpQuestInfo, subquest);

		if ( lpSubInfo == NULL )
		{
			continue;
		}

		switch ( lpSubInfo->RewardType )
		{
			case QUEST_COMPENSATION_CHANGEUP:
				lpObj->m_PlayerData->LevelUpPoint += lpSubInfo->RewardCount;
				// as a stat reward: with the type of the class change the packet carries the class, and the client never showed the points
				GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_STATUP, lpSubInfo->RewardCount);
				QuestSetChangeUp(lpObj, 0x01);
				GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_CHANGEUP, (lpObj->m_PlayerData->DbClass & 0xF0) | 0x08);
				g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] Stat(%d,%d), ChangeUp", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
					lpObj->m_PlayerData->LevelUpPoint, lpSubInfo->RewardCount);
				break;

			case QUEST_COMPENSATION_STATUP:
				lpObj->m_PlayerData->LevelUpPoint += lpSubInfo->RewardCount;
				GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_STATUP, lpSubInfo->RewardCount);
				g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] Stat(%d,%d)", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
					lpObj->m_PlayerData->LevelUpPoint, lpSubInfo->RewardCount);
				break;

			case QUEST_COMPENSATION_PLUSSSTAT:
				{
					int level = (lpObj->Level > QUEST_MINLEVEL_PLUSSTAT) ? lpObj->Level - QUEST_MINLEVEL_PLUSSTAT : 0;

					lpObj->m_PlayerData->LevelUpPoint += level;
					lpObj->m_PlayerData->PlusStatQuestClear = true;
					GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_PLUSSSTAT, level);
					g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] Stat(%d,%d), PlusStat", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
						lpObj->m_PlayerData->LevelUpPoint, level);
				}
				break;

			case QUEST_COMPENSATION_COMBOSKILL:
				GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_COMBOSKILL, 0);
				lpObj->m_PlayerData->ComboSkillquestClear = true;
				g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] ComboSkill", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name);
				break;

			case QUEST_COMPENSATION_CIRCLESHIELD:
				{
					GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_CIRCLESHIELD, 0);

					int iPos = gObjMagicAdd(lpObj, 272, 0);

					if ( iPos >= 0 )
					{
						GSProtocol.GCMagicListOneSend(lpObj->m_Index, iPos, 272, 0, 0, 0);
					}

					g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] CircleShield Skill", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name);
				}
				break;

			case QUEST_COMPENSATION_CHANGEUP2:
				QuestSetChangeUp(lpObj, 0x02);
				g_MasterLevelSkillTreeSystem.InitData(lpObj, bKeepMasterData);
				GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_CHANGEUP2, (lpObj->m_PlayerData->DbClass & 0xF0) | 0x0C);
				g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] Class:%d(%d), 3rd ChangeUp", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
					lpObj->m_PlayerData->DbClass, lpObj->m_PlayerData->DbClass - 1);
				break;

			case QUEST_COMPENSATION_CHANGEUP3:
				{
					QuestSetChangeUp(lpObj, 0x04);
					g_MasterLevelSkillTreeSystem.Set4thClassData(lpObj, bKeepMasterData);
					GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_CHANGEUP3, (lpObj->m_PlayerData->DbClass & 0xF0) | 0x0E);
					g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] Class:%d(%d), 4th ChangeUp", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
						lpObj->m_PlayerData->DbClass, lpObj->m_PlayerData->DbClass - 1);

					// Scroll of Gray Oblivion to the Gremory Case
					BYTE SocketOption[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
					BYTE OptSlot[3] = { 0xFF, 0xFF, 0xFF };

					g_GremoryCase.GDReqInsertItem(lpObj->m_Index, GC_STORAGE_CHARACTER, GC_REWARD_EVENT_ITEMS, ITEMGET(13,155), 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
						SocketOption, OptSlot, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVENT_ITEMS), 0, 0);
				}
				break;

			case QUEST_COMPENSATION_CHANGEUP4:
				QuestSetChangeUp(lpObj, 0x08);
				GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_CHANGEUP4, lpObj->m_PlayerData->DbClass | 0x0F);
				g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] Class:%d(%d), 5th ChangeUp", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
					lpObj->m_PlayerData->DbClass, lpObj->m_PlayerData->DbClass - 1);

				// [Extra Damage] Nuke / Bolt / AoE cards (options 80..82) to the ability card storage
				for ( int i = 0; i < 3; i++ )
				{
					g_AbilityCard.CreateCard(lpObj->m_Index, ITEMCREATE_ABILITY_CARD, ITEMGET(20, 235 + i), 80 + i, 0xFF, 0);
				}
				break;

			case QUEST_COMPENSATION_GIANTMOUNT:	// dump CQuestInfo::QuestClear 14062E820: VIP GiantTypeAwardRate, else 5thQuestArea.xml
				lpObj->m_PlayerData->m_bGiantMountQuest = true;
				lpObj->m_PlayerData->m_btGiantMountGrade = g_5thClassQuest.GetGiantType(lpObj);
				lpObj->m_PlayerData->m_bGiantMountRide = false;
				GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_GIANTMOUNT, lpObj->m_PlayerData->m_btGiantMountGrade);
				g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] GiantMount", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name);
				break;
		}

		if ( lpSubInfo->QuestType == 1 )
		{
			gObjDeleteItemCount(lpObj, ITEMGET(lpSubInfo->NeedType, lpSubInfo->NeedSubType), lpSubInfo->NeedNumber, "Quest");	// dump 14062EFC0
		}
		else if ( lpSubInfo->QuestType == 2 )
		{
			lpObj->m_PlayerData->m_QuestKillInfo.Clear();
			g_Log.Add("[Quest] Quest Clear - MonsterKillCount Reset (%s) : [%s][%s]", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name);
		}

		if ( lpSubInfo->RewardSubType == QUEST_COMPENSATION_STATUP )
		{
			lpObj->m_PlayerData->LevelUpPoint += lpSubInfo->RewardCount;
			GSProtocol.GCSendQuestPrize(lpObj->m_Index, QUEST_COMPENSATION_STATUP, lpSubInfo->RewardCount);
			g_Log.Add("[Quest] Quest Clear (%s) : [%s][%s] Stat(%d,%d), Class:%d PlusStat", lpQuestInfo->Name, lpObj->AccountID, lpObj->Name,
				lpObj->m_PlayerData->LevelUpPoint, lpSubInfo->RewardCount, lpObj->m_PlayerData->DbClass);
		}
	}

	if ( lpObj->Class == CLASS_SLAYER )	// dump 140558F30: the Slayer muun (16,136) grows with the class quests
	{
		int iLevel = (QuestIndex == 1) ? 2 : ((QuestIndex == 2) ? 3 : ((QuestIndex == 6) ? 4 : 0));

		for ( int i = 0; i < MUUN_INVENTORY_SIZE && iLevel != 0 && lpObj->pMuunInventory != NULL; i++ )
		{
			if ( lpObj->pMuunInventory[i].IsItem() == TRUE && lpObj->pMuunInventory[i].m_Type == ITEMGET(16,136) )
			{
				lpObj->pMuunInventory[i].m_Level = iLevel;
				GSProtocol.GCMuunInventoryItemOneSend(lpObj->m_Index, i);
			}
		}

		if ( QuestIndex == 9 )	// the dump creates (16,211) with map 214 (inventory bag by item kind): here the muun inventory path
		{
			BYTE SocketOption[5];
			memset(SocketOption, -1, sizeof(SocketOption));

			ItemSerialCreateSend(lpObj->m_Index, 224, 0, 0, ITEMGET(16,211), 0, 255, 0, 0, 0, lpObj->m_Index, 0, 0, 0, SocketOption, 0);
		}
	}

	return true;
}

void CQuestInfo::QuestInfoSave(LPOBJ lpObj)
{
	int questcount = this->GetQeustCount();
	int foundquest = 0;
	LPQUEST_INFO lpQuestInfo;

	for ( int i = 0 ; i<MAX_QUEST_INFO;i++)
	{
		lpQuestInfo = this->GetQuestInfo(i);

		if ( lpQuestInfo == NULL )
		{
			continue;
		}

		g_Log.Add("[Quest] QuestSave [%s][%s] index(%d) name(%s) state(%s)",
			lpObj->AccountID, lpObj->Name, i, lpQuestInfo->Name,
			sQuestString[this->GetQuestState(lpObj, i)]);
		foundquest++;

		if ( foundquest == questcount )
		{
			break;
		}
	}
}

BOOL CQuestInfo::GetQuestItem(int iIndex, short nType, short nLevel)
{
	LPOBJ lpObj = &gObj[iIndex];

	// dump 14062F2A7: users only, and not while a monster kill quest is running (m_QuestKillInfo, PlayerData+0x11D7A)
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_QuestKillInfo.sQuestIndex != -1)
	{
		return FALSE;
	}

	LPQUEST_INFO lpQuestInfo;
	LPQUEST_SUB_INFO lpSubInfo;

	int iSubquestcount;
	int iQuestState = QS_NOTHING;

	for (int iQuestIndex = 0; iQuestIndex < m_QuestCount; iQuestIndex++)
	{
		iQuestState = GetQuestState(lpObj, iQuestIndex);
		if (iQuestState == QS_ACCEPT)
		{
			lpQuestInfo = GetQuestInfo(iQuestIndex);
			if (!lpQuestInfo)	return FALSE;

			iSubquestcount = lpQuestInfo->QuestSubInfoCount;
			for (int subquest = 0; subquest < iSubquestcount; subquest++)
			{
				lpSubInfo = GetSubquestInfo(lpObj, lpQuestInfo, subquest);
				if (!lpSubInfo)	continue;
				if (lpSubInfo->QuestType != 1)	return FALSE;

				if (nType == (lpSubInfo->NeedType*512) + lpSubInfo->NeedSubType)
				{
					if (nLevel == lpSubInfo->ItemLevel)
					{
						int iItemCount = gObjGetItemCountInIventory(iIndex, nType / 512, nType % 512, -1);	// dump 14062F37B: stacks count their durability
						if (iItemCount >= lpSubInfo->NeedNumber)
						{
							g_Log.Add("[Quest] Too many quest items [%s][%s] (%d/%d)", lpObj->AccountID, lpObj->Name, nType, iItemCount);
							return FALSE;
						}
						return TRUE;
					}
				}
			}
			return FALSE;
		}
	}
	return FALSE;
}

// dump 14062F630: A4:00 with the kill info of the accepted quest; 0 while the kill info is not ready
int CQuestInfo::SendQuestMonsterKill(LPOBJ lpObj, int iQuestIndex)
{
	if ( this->GetQuestState(lpObj, iQuestIndex) != QS_ACCEPT )
	{
		return 1;
	}

	LPQUEST_INFO lpQuestInfo = this->GetQuestInfo(iQuestIndex);
	LPQUEST_SUB_INFO lpKillJob = NULL;

	for ( int n = 0; lpQuestInfo != NULL && n < lpQuestInfo->QuestSubInfoCount && lpKillJob == NULL; n++ )
	{
		LPQUEST_SUB_INFO lpSubInfo = this->GetSubquestInfo(lpObj, lpQuestInfo, n);

		if ( lpSubInfo != NULL && lpSubInfo->QuestType == 2 )
		{
			lpKillJob = lpSubInfo;
		}
	}

	if ( lpKillJob == NULL )
	{
		return 1;
	}

	QUEST_MONSTER_KILL_INFO & Info = lpObj->m_PlayerData->m_QuestKillInfo;

	if ( Info.bLoaded == false )
	{
		this->GDReqQuestMonsterKillLoad(lpObj->m_Index);
		return 0;
	}

	if ( Info.sQuestIndex != -1 )
	{
		PMSG_QUEST_MONSTER_KILL_INFO pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x00, sizeof(pMsg));
		pMsg.btResult = 1;
		pMsg.btQuestIndex = (BYTE)Info.sQuestIndex;

		for ( int i = 0; i < MAX_QUEST_MONSTER_KILL; i++ )
		{
			pMsg.iKillInfo[i * 2] = Info.Kill[i].sMonster;
			pMsg.iKillInfo[i * 2 + 1] = Info.Kill[i].sCount;
		}

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
		return 1;
	}

	// accepted without kill info: set it again
	Info.sQuestIndex = iQuestIndex;

	for ( int i = 0; i < MAX_QUEST_MONSTER_KILL; i++ )
	{
		if ( Info.Kill[i].sMonster == -1 )
		{
			Info.Kill[i].sMonster = lpKillJob->NeedType;
			Info.Kill[i].sCount = 0;
			break;
		}
	}

	this->GDReqQuestMonsterKillSave(lpObj->m_Index);
	g_Log.Add("[Quest] Error - Invalid MonsterKillInfo [%s][%s] (QuestIndex:%d/DBIndex:%d)", lpObj->AccountID, lpObj->Name, iQuestIndex, Info.sQuestIndex);
	return 0;
}

// F6:1C (dump 14062F3C0): the kills of the accepted quest, also the client request F6:1C
void CQuestInfo::SendQuestMonsterKillUpdate(int aIndex)
{
	if ( ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE )
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	QUEST_MONSTER_KILL_INFO & Info = lpObj->m_PlayerData->m_QuestKillInfo;

	for ( int i = 0; i < MAX_QUEST_INFO; i++ )
	{
		LPQUEST_INFO lpQuestInfo = this->GetQuestInfo(i);

		if ( lpQuestInfo == NULL || this->GetQuestState(lpObj, i) != QS_ACCEPT )
		{
			continue;
		}

		bool bKillJob = false;

		for ( int n = 0; n < lpQuestInfo->QuestSubInfoCount && bKillJob == false; n++ )
		{
			LPQUEST_SUB_INFO lpSubInfo = this->GetSubquestInfo(lpObj, lpQuestInfo, n);
			bKillJob = (lpSubInfo != NULL && lpSubInfo->QuestType == 2);
		}

		if ( bKillJob == false )
		{
			continue;
		}

		if ( Info.bLoaded == false )
		{
			this->GDReqQuestMonsterKillLoad(aIndex);
			return;
		}

		if ( Info.sQuestIndex == -1 )
		{
			return;
		}

		PMSG_QUEST_MONSTER_KILL_UPDATE pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x1C, sizeof(pMsg));
		pMsg.btQuestIndex = (BYTE)Info.sQuestIndex;

		for ( int n = 0; n < MAX_QUEST_MONSTER_KILL; n++ )
		{
			if ( Info.Kill[n].sMonster == -1 )
			{
				continue;
			}

			pMsg.Kill[pMsg.btCount].wMonster = Info.Kill[n].sMonster;
			pMsg.Kill[pMsg.btCount].btCount = (BYTE)Info.Kill[n].sCount;
			pMsg.btCount++;
		}

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// DataServer 14:00 (dump 1403C62E0): sent with the character load and again while the kill info is not loaded
void CQuestInfo::GDReqQuestMonsterKillLoad(int aIndex)
{
	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER )
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->m_PlayerData->m_QuestKillInfo.bLoaded == true )
	{
		return;
	}

	SDHP_REQ_QUEST_MONSTER_KILL_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x14, 0x00, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1403C63B0. Local correction: correlate Name and state before applying the first load.
void CQuestInfo::DGAnsQuestMonsterKillLoad(LPBYTE aRecv)
{
	SDHP_ANS_QUEST_MONSTER_KILL_LOAD * lpMsg = (SDHP_ANS_QUEST_MONSTER_KILL_LOAD *)aRecv;

	if (lpMsg->h.c != 0xC1 || lpMsg->h.size < sizeof(*lpMsg) || lpMsg->h.headcode != 0x14 || lpMsg->h.subcode != 0x00 ||
		ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (strncmp(lpObj->Name, lpMsg->Name, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	QUEST_MONSTER_KILL_INFO * lpInfo = &lpObj->m_PlayerData->m_QuestKillInfo;

	if (lpInfo->bLoaded == true)
	{
		return;
	}

	lpInfo->sQuestIndex = lpMsg->sQuestIndex;

	for (int i = 0; i < MAX_QUEST_MONSTER_KILL; i++)
	{
		lpInfo->Kill[i].sMonster = lpMsg->Kill[i].sMonster;
		lpInfo->Kill[i].sCount = lpMsg->Kill[i].sCount;
	}

	lpInfo->bLoaded = true;

	g_Log.Add("[Quest] Set MonsterKillInfo [%s][%s](%d) (%d : %d/%d, %d/%d, %d/%d, %d/%d, %d/%d)", lpObj->AccountID, lpObj->Name, lpObj->m_Index,
		lpInfo->sQuestIndex, lpInfo->Kill[0].sMonster, lpInfo->Kill[0].sCount, lpInfo->Kill[1].sMonster, lpInfo->Kill[1].sCount, lpInfo->Kill[2].sMonster,
		lpInfo->Kill[2].sCount, lpInfo->Kill[3].sMonster, lpInfo->Kill[3].sCount, lpInfo->Kill[4].sMonster, lpInfo->Kill[4].sCount);

	this->SendQuestMonsterKillUpdate(lpObj->m_Index);
}

// DataServer 14:01 (dump 1403C6620): with the character save
void CQuestInfo::GDReqQuestMonsterKillSave(int aIndex)
{
	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER )
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	QUEST_MONSTER_KILL_INFO & Info = lpObj->m_PlayerData->m_QuestKillInfo;

	if ( Info.bLoaded == false )
	{
		return;
	}

	SDHP_REQ_QUEST_MONSTER_KILL_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x14, 0x01, sizeof(pMsg));
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
	pMsg.sQuestIndex = Info.sQuestIndex;

	for ( int i = 0; i < MAX_QUEST_MONSTER_KILL; i++ )
	{
		pMsg.Kill[i].sMonster = Info.Kill[i].sMonster;
		pMsg.Kill[i].sCount = Info.Kill[i].sCount;
	}

	g_Log.Add("[Quest] Save MonsterKillInfo [%s][%s] (%d : %d/%d, %d/%d, %d/%d, %d/%d, %d/%d)", lpObj->AccountID, lpObj->Name, Info.sQuestIndex,
		Info.Kill[0].sMonster, Info.Kill[0].sCount, Info.Kill[1].sMonster, Info.Kill[1].sCount, Info.Kill[2].sMonster, Info.Kill[2].sCount,
		Info.Kill[3].sMonster, Info.Kill[3].sCount, Info.Kill[4].sMonster, Info.Kill[4].sCount);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CQuestInfo::CheckQuestMapEnterOnWerwolf(int iIndex)
{
	PMSG_ANS_ENTER_ON_QUESTNPC pMsg;
	LPOBJ lpObj = &gObj[iIndex];

	if (!lpObj)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0x07, sizeof(pMsg));
	pMsg.btResult = 0;

	if (lpObj->m_IfState.use && lpObj->m_IfState.type != 12)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (lpObj->TargetNpcNumber == -1)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	LPOBJ lpNpc = &gObj[lpObj->TargetNpcNumber];

	if (lpNpc->Class != 407)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (gObjCalDistance(lpObj, lpNpc) > 5)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (lpObj->Level < 350)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (lpObj->m_PlayerData->Money < 3000000)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	int iQuestState = this->GetQuestState(lpObj, 5);

	if (iQuestState != 1 && iQuestState != 2)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	int iPartyNum = lpObj->PartyNumber;

	if (iPartyNum >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int iPartyUserIndex = gParty.m_PartyS[iPartyNum].Number[i];
			
			if (iPartyUserIndex >= 0 && iPartyUserIndex != iIndex)
			{
				LPOBJ lpPartyObj = &gObj[iPartyUserIndex];

				if ( lpPartyObj->Level >= 350 && 
					lpObj->MapNumber == lpPartyObj->MapNumber && 
					gObjCalDistance(lpObj, lpPartyObj) < 10 && 
					gObjMoveGate(iPartyUserIndex, 256) == FALSE )
				{
					IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
				}
			}
		}
	}

	if (gObjMoveGate(iIndex, 256) == TRUE)
	{
		lpObj->m_PlayerData->Money -= 3000000;
		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	}

	else
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

void CQuestInfo::CheckQuestMapEnterOnGateKeeper(int iIndex)
{
	PMSG_ANS_ENTER_ON_QUESTNPC pMsg;
	LPOBJ lpObj = &gObj[iIndex];

	if (!lpObj)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0x08, sizeof(pMsg));
	pMsg.btResult = 0;

	if (lpObj->m_IfState.use && lpObj->m_IfState.type != 12)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (lpObj->TargetNpcNumber == -1)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	LPOBJ lpNpc = &gObj[lpObj->TargetNpcNumber];

	if (lpNpc->Class != 408)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (gObjCalDistance(lpObj, lpNpc) > 5)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (lpObj->Level < 350)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	int iQuestState = this->GetQuestState(lpObj, 6);

	if (iQuestState != 1 || lpObj->m_PlayerData->m_QuestKillInfo.sQuestIndex != 6)	// dump 14062FC00
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	int iPartyNum = lpObj->PartyNumber;

	if (iPartyNum >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int iPartyUserIndex = gParty.m_PartyS[iPartyNum].Number[i];
			
			if (iPartyUserIndex >= 0 && iPartyUserIndex != iIndex)
			{
				LPOBJ lpPartyObj = &gObj[iPartyUserIndex];

				if ( lpPartyObj->Level >= 350 && 
					lpObj->MapNumber == lpPartyObj->MapNumber && 
					gObjCalDistance(lpObj, lpPartyObj) < 10 && 
					gObjMoveGate(iPartyUserIndex, 257) == FALSE )
				{
					IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
				}
			}
		}
	}

	if (gObjMoveGate(iIndex, 257) == FALSE)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

