//////////////////////////////////////////////////////////////////////
// ClassChangeCmd.cpp
#include "stdafx.h"
#include "ClassChangeCmd.h"
#include "user.h"
#include "TLog.h"
#include "winutil.h"
#include "GameMain.h"
#include "protocol.h"
#include "configread.h"
#include "GMMng.h"
#include "QuestInfo.h"
#include "MasterLevelSkillTreeSystem.h"
#include "SkillTree4th.h"
#include "ObjCalCharacter.h"

CClassChangeCmd g_ClassChangeCmd;

// the class change steps as the dump keeps them in PlayerData +149 .. +152 (set with the DbClass bits 1 / 2 / 4 / 8 by the class quests)
#define CHANGEUP_2ND(lpObj)	(((lpObj)->m_PlayerData->DbClass & 0x01) != 0)
#define CHANGEUP_3RD(lpObj)	(((lpObj)->m_PlayerData->DbClass & 0x02) != 0)
#define CHANGEUP_4TH(lpObj)	(((lpObj)->m_PlayerData->DbClass & 0x04) != 0)
#define CHANGEUP_5TH(lpObj)	(((lpObj)->m_PlayerData->DbClass & 0x08) != 0)

// Dark Lord, Magic Gladiator, Rage Fighter and Grow Lancer start with their 2nd class
static bool IsSecondClassStart(int iClass)
{
	return iClass == CLASS_DARKLORD || iClass == CLASS_MAGUMSA || iClass == CLASS_RAGEFIGHTER || iClass == CLASS_GROWLANCER;
}

CClassChangeCmd::CClassChangeCmd()
{
}

CClassChangeCmd::~CClassChangeCmd()
{
}

// Lang 699 with the needed level; the 3rd class and up count the master level too
bool CClassChangeCmd::CheckLevel(LPOBJ lpObj, int iLevel, bool bTotalLevel)
{
	int iCharLevel = lpObj->Level + ((bTotalLevel == true) ? lpObj->m_PlayerData->MasterLevel : 0);

	if (iCharLevel < iLevel)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,699), iLevel);
		return false;
	}

	return true;
}

// dump CQuestInfo::SetQuestState(lpObj, quest, 1, 1): forced clear, the rewards of the quests are given
void CClassChangeCmd::ClearQuests(LPOBJ lpObj, int iFirst, int iLast)
{
	for (int i = iFirst; i <= iLast; i++)
	{
		g_QuestInfo.SetQuestState(lpObj, i, 1, true);
	}
}

// dump ManagementProc 514 (ClassUPCMD): the class quests of the next class change are cleared when the character has the level of
// Common.ini [Custom] Class2..5QuestChangeMinLevel (the 5th asks ClassQuest5thQuestRequireCreationCnt Jewels of Creation, Lang 873);
// the 4th and 5th class quests take the character to the select screen. The F1 answer only carries data for the 2nd / 3rd class
// quests (the dump sends its stack bytes on the other paths)
void CClassChangeCmd::ClassUpCommand(LPOBJ lpObj)
{
	CUSTOM_COMMAND_CONFIG & Cmd = g_ConfigRead.data.cmd;
	int aIndex = lpObj->m_Index;

	PMSG_CLASSUP_QUEST_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, S2C_QUEST_SET_STATE, sizeof(pMsg));

	bool bSecondClassStart = IsSecondClassStart(lpObj->Class);

	if (CHANGEUP_5TH(lpObj) == false && CHANGEUP_4TH(lpObj) == true)
	{
		if (this->CheckLevel(lpObj, Cmd.iClassQuestMinLevel[3], true) == false)
		{
			return;
		}

		if (Cmd.iClass5thQuestCreationCount > 0)
		{
			int iCount = gObjGetItemCountInIventory(aIndex, 14, 22, -1);	// Jewel of Creation

			if (iCount < Cmd.iClass5thQuestCreationCount)
			{
				MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,873), Cmd.iClass5thQuestCreationCount - iCount);
				return;
			}
		}

		this->ClearQuests(lpObj, 10, 14);
		lpObj->m_PlayerData->m_Quest[0] = 0xAA;
		lpObj->m_PlayerData->m_Quest[1] = 0xAA;
		lpObj->m_PlayerData->m_Quest[2] = 0xEA;
		gObjCloseSet(aIndex, 1);
	}

	else if (CHANGEUP_4TH(lpObj) == false && CHANGEUP_3RD(lpObj) == true)
	{
		if (this->CheckLevel(lpObj, Cmd.iClassQuestMinLevel[2], true) == false)
		{
			return;
		}

		this->ClearQuests(lpObj, 7, 9);
		lpObj->m_PlayerData->m_Quest[0] = 0xAA;
		lpObj->m_PlayerData->m_Quest[1] = 0xAA;
		lpObj->m_PlayerData->m_Quest[2] = 0xFA;
		gObjCloseSet(aIndex, 1);
	}

	else if (CHANGEUP_3RD(lpObj) == false && (bSecondClassStart == true || CHANGEUP_2ND(lpObj) == true))
	{
		if (this->CheckLevel(lpObj, Cmd.iClassQuestMinLevel[1], false) == false)
		{
			return;
		}

		this->ClearQuests(lpObj, 4, 6);
		pMsg.btQuestIndex = 6;
		pMsg.btResult = 0;
		pMsg.btState = 1;
	}

	else if (bSecondClassStart == true || CHANGEUP_2ND(lpObj) == true)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,700));
	}

	else
	{
		if (this->CheckLevel(lpObj, Cmd.iClassQuestMinLevel[0], false) == false)
		{
			return;
		}

		this->ClearQuests(lpObj, 0, 3);
		pMsg.btQuestIndex = 3;
		pMsg.btResult = 0;
		pMsg.btState = 1;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 140424900: the skills a new character of the class gets (classes 0..8, the newer classes get none)
void CClassChangeCmd::AddClassSkills(LPOBJ lpObj, int iClass)
{
	static const WORD s_DW[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 38, 39, 40, 233, 724, 725, 726, 642 };
	static const WORD s_DK[] = { 41, 42, 43, 48, 232, 344, 813, 723 };
	static const WORD s_ELF[] = { 26, 27, 28, 51, 52, 77, 234, 235, 425, 426, 427, 430, 651, 652, 727 };
	static const WORD s_MG[] = { 1, 2, 3, 4, 5, 7, 8, 9, 10, 13, 14, 41, 55, 236, 237, 495, 731, 732, 733, 734 };
	static const WORD s_DL[] = { 60, 61, 63, 64, 65, 66, 74, 78, 238, 737 };
	static const WORD s_SU[] = { 4, 7, 11, 214, 215, 217, 218, 219, 221, 222, 223, 224, 225, 230, 461, 729, 730 };
	static const WORD s_RF[] = { 262, 263, 264, 265, 266, 267, 268, 269, 565, 739, 282 };
	static const WORD s_GL[] = { 271, 272, 273, 274, 275, 276, 277, 278, 279, 280, 0 };	// the dump adds skill 0 too
	static const WORD s_RW[] = { 4, 9, 13, 233, 5, 14, 1, 2, 8, 39, 283, 284, 285, 286, 287 };

	const WORD * lpSkill = NULL;
	int iCount = 0;

	switch (iClass)
	{
		case CLASS_WIZARD:		lpSkill = s_DW;		iCount = _countof(s_DW);	break;
		case CLASS_KNIGHT:		lpSkill = s_DK;		iCount = _countof(s_DK);	break;
		case CLASS_ELF:			lpSkill = s_ELF;	iCount = _countof(s_ELF);	break;
		case CLASS_MAGUMSA:		lpSkill = s_MG;		iCount = _countof(s_MG);	break;
		case CLASS_DARKLORD:	lpSkill = s_DL;		iCount = _countof(s_DL);	break;
		case CLASS_SUMMONER:	lpSkill = s_SU;		iCount = _countof(s_SU);	break;
		case CLASS_RAGEFIGHTER:	lpSkill = s_RF;		iCount = _countof(s_RF);	break;
		case CLASS_GROWLANCER:	lpSkill = s_GL;		iCount = _countof(s_GL);	break;
		case CLASS_RUNEWIZARD:	lpSkill = s_RW;		iCount = _countof(s_RW);	break;
		default:
			return;
	}

	for (int i = 0; i < iCount; i++)
	{
		gObjMagicAdd(lpObj, lpSkill[i], 0);
	}
}

// dump ManagementProc 516 (ChangeClassCMD <tag>): nothing equipped (Lang 461), the inventory pets are unequipped, the class of the
// Strings.xml ChangeClassCMD tag (Lang 702 unknown or the same class) for ChangeClassCoinType / ChangeClassCost; the skill trees are
// reset, the stats go back to the base of the old class (free points kept), the skills are replaced by the ones of the new class
// and the new class keeps the class changes of the character, then the character select
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
void CClassChangeCmd::ChangeClassCommand(LPOBJ lpObj, LPSTR szClassTag)
{
	CUSTOM_COMMAND_CONFIG& Cmd = g_ConfigRead.data.cmd;
	int aIndex = lpObj->m_Index;

	if (szClassTag == NULL)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 702));
		return;
	}

	if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 42), aIndex, 1);
		GSProtocol.GCCloseMsgSend(aIndex, -1);
		return;
	}

	for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 461));
			return;
		}
	}

	BYTE* lpPetPos[] = {&lpObj->m_btDarkSpiritPos, &lpObj->m_btInvenPetPos, &lpObj->m_btDarkHorsePos, &lpObj->m_btGuardianPetPos};

	for (int i = 0; i < _countof(lpPetPos); i++)
	{
		if (*lpPetPos[i] != 0)
		{
			lpObj->pInventory[*lpPetPos[i]].m_JewelOfHarmonyOption = 0; // equipped inventory pet flag (CItem +248)
			*lpPetPos[i] = 0;
		}
	}

	lpObj->m_wInvenPet = -1;

	int iNewClass = cManager.GetStringTag(szClassTag, 508);

	if (iNewClass < 0 || iNewClass == lpObj->Class)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 702));
		return;
	}

	if (cManager.CoinCheck(aIndex, Cmd.iChangeClassCoinType - 1, Cmd.iChangeClassCost, false) == false)
	{
		return;
	}

	cManager.CoinCharge(aIndex, Cmd.iChangeClassCoinType - 1, Cmd.iChangeClassCost, "CGMMng::ManagementProc", 0);

	bool bChangeUp[4] = {CHANGEUP_2ND(lpObj), CHANGEUP_3RD(lpObj), CHANGEUP_4TH(lpObj), CHANGEUP_5TH(lpObj)};

	g_SkillTree4th.ResetTree(aIndex); // dump 140088F30
	g_MasterLevelSkillTreeSystem.ResetMasterSkill(aIndex, 0);

	DEFAULTCLASSTYPE& DefClass = DCInfo.DefClass[lpObj->Class];

	EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
	lpObj->m_PlayerData->LevelUpPoint += (lpObj->Leadership - DefClass.Leadership) + (lpObj->m_PlayerData->Energy - DefClass.Energy) +
										 (lpObj->m_PlayerData->Vitality - DefClass.Vitality) + (lpObj->m_PlayerData->Dexterity - DefClass.Dexterity) +
										 (lpObj->m_PlayerData->Strength - DefClass.Strength);
	lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
	lpObj->m_PlayerData->Strength = DefClass.Strength;
	lpObj->m_PlayerData->Dexterity = DefClass.Dexterity;
	lpObj->m_PlayerData->Vitality = DefClass.Vitality;
	lpObj->m_PlayerData->Energy = DefClass.Energy;
	lpObj->Leadership = DefClass.Leadership;
	LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);

	gObjCalCharacter.CalcCharacter(aIndex);
	GSProtocol.GCLevelUpMsgSend(aIndex, 1);

	for (int i = 0; i < lpObj->m_iMagicSize; i++)
	{
		lpObj->Magic[i].Clear();
	}

	bool bSecondClassStart = IsSecondClassStart(iNewClass);
	BYTE btPrize = 0;

	lpObj->Class = iNewClass;
	lpObj->m_PlayerData->DbClass = iNewClass << 4;

	if (bChangeUp[3] == true)
	{
		lpObj->m_PlayerData->DbClass |= (bSecondClassStart == true) ? 0x0E : 0x0F;
		btPrize = QUEST_COMPENSATION_CHANGEUP4;
		lpObj->m_PlayerData->m_Quest[0] = 0xAA;
		lpObj->m_PlayerData->m_Quest[1] = 0xAA;
		lpObj->m_PlayerData->m_Quest[2] = 0xEA;
	}

	else if (bChangeUp[2] == true)
	{
		lpObj->m_PlayerData->DbClass |= (bSecondClassStart == true) ? 0x06 : 0x07;
		btPrize = QUEST_COMPENSATION_CHANGEUP3;
		lpObj->m_PlayerData->m_Quest[0] = 0xAA;
		lpObj->m_PlayerData->m_Quest[1] = 0xAA;
		lpObj->m_PlayerData->m_Quest[2] = 0xFA;
	}

	else if (bChangeUp[1] == true)
	{
		lpObj->m_PlayerData->DbClass |= (bSecondClassStart == true) ? 0x02 : 0x03;
		btPrize = QUEST_COMPENSATION_CHANGEUP2;
		lpObj->m_PlayerData->m_Quest[0] = 0xAA;
		lpObj->m_PlayerData->m_Quest[1] = 0xEA;
	}

	else if (bChangeUp[0] == true)
	{
		lpObj->m_PlayerData->DbClass |= 0x01;

		if (bSecondClassStart == false)
		{
			btPrize = QUEST_COMPENSATION_CHANGEUP;
		}
	}

	lpObj->m_PlayerData->ChangeUP = GetChangeUpLevel(lpObj->m_PlayerData->DbClass);

	this->AddClassSkills(lpObj, iNewClass);

	if (btPrize != 0)
	{
		gObjMakePreviewCharSet(aIndex);
		GSProtocol.GCSendQuestPrize(aIndex, btPrize, lpObj->m_PlayerData->DbClass); // the class and its change-up bits
	}

	g_Log.Add("[ChangeClass][%s][%s] Class changed to %d (DbClass %d)", lpObj->AccountID, lpObj->Name, iNewClass, lpObj->m_PlayerData->DbClass);
	gObjCloseSet(aIndex, 1);
	GSProtocol.GCMagicListMultiSend(lpObj, 0);
}
