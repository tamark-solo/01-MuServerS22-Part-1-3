//////////////////////////////////////////////////////////////////////
// SkillTree4th.cpp
#include "stdafx.h"
#include "SkillTree4th.h"
#include "zzzmathlib.h"
#include "AbilityCard.h"
#include "ObjUseSkill.h"
#include "user.h"
#include "BuffEffectSlot.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "protocol.h"
#include "ProtocolCodes.h"
#include "MagicDamage.h"
#include "MasterLevelSkillTreeSystem.h"
#include "ObjCalCharacter.h"
#include "FormulaData.h"
#include "configread.h"
#include "LuaSkill.h"
#include "MapClass.h"
#include "buffeffect.h"
#include "HuntingRecord.h"
#include "PartyClass.h"
#include "ChaosCastle.h"
#include "MapAttribute.h"
#include "CharacterStatInfo.h"

C4thSkillTree g_SkillTree4th;

#pragma pack (1)
struct PMSG_SKILL_PARTY_HEAL	// C1 BF:18, WORD targets follow
{
	PBMSG_HEAD2 h;
	BYTE SkillH;	// 4
	BYTE SkillL;	// 5
	WORD wIndex;	// 6
	BYTE btCount;	// 8
	BYTE btReserved;	// 9
};
#pragma pack ()

static_assert(sizeof(SKILLTREE4TH_DATA) == 108, "SKILLTREE4TH_DATA must be 108 bytes");
static_assert(sizeof(SKILLTREE4TH_SIDE_DATA) == 72, "SKILLTREE4TH_SIDE_DATA must be 72 bytes");
static_assert(sizeof(PMSG_ANS_SKILLTREE4TH_ADD) == 19, "PMSG_ANS_SKILLTREE4TH_ADD must be 19 bytes");
static_assert(sizeof(PMSG_ANS_SKILLTREE4TH_SIDE_ADD) == 18, "PMSG_ANS_SKILLTREE4TH_SIDE_ADD must be 18 bytes");
static_assert(sizeof(PMSG_ANS_SKILLTREE4TH_STAT) == 19, "PMSG_ANS_SKILLTREE4TH_STAT must be 19 bytes");
static_assert(sizeof(PMSG_SKILLTREE4TH_LIST) == 12, "PMSG_SKILLTREE4TH_LIST must be 12 bytes");
static_assert(sizeof(PMSG_SKILLTREE4TH_SIDE_LIST) == 11, "PMSG_SKILLTREE4TH_SIDE_LIST must be 11 bytes");

C4thSkillTree::C4thSkillTree()
{
	memset(this->m_Tree, 0, sizeof(this->m_Tree));
	memset(this->m_Side, 0, sizeof(this->m_Side));
}

C4thSkillTree::~C4thSkillTree()
{
}

// dump 140085890
void C4thSkillTree::LoadTree(LPSTR szFile)
{
	memset(this->m_Tree, 0, sizeof(this->m_Tree));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[4thSkillTree] Script file Load failed. (%s) (%s)", szFile, res.description());
		return;
	}

	char szName[32];

	for (pugi::xml_node cls = file.child("MasterSkillTree4th").child("Class"); cls; cls = cls.next_sibling())
	{
		int iClass = cls.attribute("ID").as_int(0) - 1;

		if (iClass < 0 || iClass >= MAX_SKILLTREE4TH_CLASS)
		{
			continue;
		}

		int iCount = 0;

		for (pugi::xml_node skill = cls.child("Skill"); skill && iCount < MAX_SKILLTREE4TH_SKILL; skill = skill.next_sibling(), iCount++)
		{
			SKILLTREE4TH_DATA * lpData = &this->m_Tree[iClass][iCount];

			lpData->iLine = skill.attribute("Line").as_int(0);
			lpData->iGroup = skill.attribute("Group").as_int(0);
			lpData->iUIGroup = skill.attribute("UIGroup").as_int(0);
			lpData->iUnk = skill.attribute("Unk").as_int(0);
			lpData->iIndex = skill.attribute("Index").as_int(0);
			lpData->iBuffIndex = skill.attribute("BuffIndex").as_int(0);
			lpData->iType = skill.attribute("Type").as_int(0);
			lpData->iFormulaID = skill.attribute("FormulaID").as_int(0);

			for (int i = 0; i < MAX_SKILLTREE4TH_LINK; i++)
			{
				sprintf(szName, "LinkSlot%d", i + 1);
				lpData->iLinkSlot[i] = skill.attribute(szName).as_int(0);
				sprintf(szName, "ActivateLinkSlot%d", i + 1);
				lpData->iActivateLinkSlot[i] = skill.attribute(szName).as_int(0);
			}

			lpData->iReqMinPoint = skill.attribute("ReqMinPoint").as_int(0);
			lpData->iMaxPoint = skill.attribute("MaxPoint").as_int(0);
			lpData->iActivateNextSlotPoint = skill.attribute("ActivateNextSlotPoint").as_int(0);

			for (int i = 0; i < MAX_SKILLTREE4TH_PARENT; i++)
			{
				sprintf(szName, "ParentSkill%d", i + 1);
				lpData->iParentSkill[i] = skill.attribute(szName).as_int(0);
				sprintf(szName, "NeedPoint%d", i + 1);
				lpData->iNeedPoint[i] = skill.attribute(szName).as_int(0);
			}
		}
	}
}

// dump 140085DD0
void C4thSkillTree::LoadSideOption(LPSTR szFile)
{
	memset(this->m_Side, 0, sizeof(this->m_Side));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[4thSkillTree] Side option file Load failed. (%s) (%s)", szFile, res.description());
		return;
	}

	char szName[32];

	for (pugi::xml_node cls = file.child("MasterSkillTree4th").child("Class"); cls; cls = cls.next_sibling())
	{
		int iClass = cls.attribute("ID").as_int(0) - 1;

		if (iClass < 0 || iClass >= MAX_SKILLTREE4TH_CLASS)
		{
			continue;
		}

		int iCount = 0;

		for (pugi::xml_node skill = cls.child("Skill"); skill && iCount < MAX_SKILLTREE4TH_SIDE; skill = skill.next_sibling(), iCount++)
		{
			SKILLTREE4TH_SIDE_DATA * lpData = &this->m_Side[iClass][iCount];

			lpData->iTable = skill.attribute("TableCondition").as_int(0);
			lpData->iSlot = skill.attribute("SlotNumber").as_int(0);
			lpData->iSkillIndex = skill.attribute("SkillIndex").as_int(0);

			for (int i = 0; i < MAX_SKILLTREE4TH_TIER; i++)
			{
				sprintf(szName, "PointCondition%d", i + 1);
				lpData->iPointCondition[i] = skill.attribute(szName).as_int(0);
				sprintf(szName, "NeedPoint%d", i + 1);
				lpData->iNeedPoint[i] = skill.attribute(szName).as_int(0);
				sprintf(szName, "MaxPoint%d", i + 1);
				lpData->iMaxPoint[i] = skill.attribute(szName).as_int(0);
			}

			lpData->iFormulaID1 = skill.attribute("FormulaID1").as_int(0);
			lpData->iStartPoint1 = skill.attribute("StartPoint1").as_int(0);
			lpData->iEndPoint1 = skill.attribute("EndPoint1").as_int(0);
			lpData->iStartPoint2 = skill.attribute("StartPoint2").as_int(0);
			lpData->iEndPoint2 = skill.attribute("EndPoint2").as_int(0);
			lpData->iFormulaID2 = skill.attribute("FormulaID2").as_int(0);
		}
	}
}

// dump 140087960
bool C4thSkillTree::IsTreeSkill(int iSkill)
{
	int iUseType = MagicDamageC.GetSkillUseType(iSkill);

	return iUseType >= 7 && iUseType <= 9;
}

// dump 140087980
bool C4thSkillTree::IsSideSkill(int iSkill)
{
	int iUseType = MagicDamageC.GetSkillUseType(iSkill);

	return iUseType == 10 || iUseType == 11;
}

// dump 140087AE0: value of the side option at its level (none for a bot, PlayerData+42904)
float C4thSkillTree::GetSideOptionValue(LPOBJ lpObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->ISBOT == true)
	{
		return 0.0f;
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE && lpMagic->m_Skill == iSkill && this->IsSideSkill(iSkill) == true)
		{
			return this->GetSideValue(lpObj->Class, lpMagic->m_i4thGroup, iSkill, lpMagic->m_Level);
		}
	}

	return 0.0f;
}

// dump 1400972A0 (CalcCharacter, after the wing passives): with an ItemKindB 76 wing, the values of the side options read in the
// magic list order (stops at the first empty slot) go to PlayerData+0xABC4 (1145 / 1193..1195, and the tree skills 1158..1160
// as the dump, whose side value is 0) and +0xABBC (1140); CalcMLSkillItemOption resets the damage one without such a wing
void C4thSkillTree::Calc4thWingSideOption(LPOBJ lpObj, int iWingType)
{
	if (lpObj->Type != OBJ_USER || GetItemKindB(iWingType) != ITEM_KIND_B_WING_2_5)
	{
		return;
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == FALSE)
		{
			return;
		}

		int iSkill = lpMagic->m_Skill;
		int iValue = (int)this->GetSideOptionValue(lpObj, iSkill);

		if (iSkill == SKILLTREE4TH_SIDE_4TH_WING_DAMAGE || (iSkill >= 1193 && iSkill <= 1195) || (iSkill >= 1158 && iSkill <= 1160))
		{
			lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDamage = (float)iValue;
		}

		if (iSkill == SKILLTREE4TH_SIDE_4TH_WING_DEFENSE)
		{
			lpObj->m_PlayerData->m_MPSkillOpt.fMpsAdd4thWingDefense = (float)iValue;
		}
	}
}

// dump CObjCalCharacter::CalcCharacter 14057D792..14057E3DE / 140583233: after the wing magic / curse options. The base defense
// (1139) is a perfect defense (CObjCalCharacter::GetPerfectDefense) and the max life (1137) is added at the end of CalcCharacter.
void C4thSkillTree::CalcSideOption(LPOBJ lpObj, int iPhase)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (iPhase == SKILLTREE4TH_CALC_COMMON)
	{
		lpObj->AddLife += (int)this->GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_MAX_LIFE);
		return;
	}

	int iDamageMagic = (int)this->GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_DAMAGE_MAGIC);
	int iMagic = (int)this->GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_MAGIC);
	int iWizardryCurse = (int)this->GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_WIZARDRY_CURSE);

	lpObj->m_AttackDamageMinRight += iDamageMagic;
	lpObj->m_AttackDamageMaxRight += iDamageMagic;
	lpObj->m_AttackDamageMinLeft += iDamageMagic;
	lpObj->m_AttackDamageMaxLeft += iDamageMagic;
	lpObj->m_MagicDamageMin += iMagic + iDamageMagic + iWizardryCurse;
	lpObj->m_MagicDamageMax += iMagic + iDamageMagic + iWizardryCurse;
	lpObj->m_CurseDamageMin += iWizardryCurse;
	lpObj->m_CurseDamageMax += iWizardryCurse;
}

// dump 140088F30 (Scroll of Black Oblivion): gives back the points of the tree skills and side options, the added stats are lost
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
bool C4thSkillTree::ResetTree(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
	{
		return false;
	}

	this->ClearTree(lpObj);

	g_Log.Add("[%s][%s] 4th Skill Tree Reset", lpObj->AccountID, lpObj->Name);
	gObjCloseSet(lpObj->m_Index, 1); // dump 140089185: the reset closes the character (back to the character select)
	return true;
}

// dump 1400891C0 (character reset): removes the tree skills and side options and gives their points back (the dump gives
// them back only for SkillTreePointsReturnMode 0; the reset system overwrites the points for the other modes)
void C4thSkillTree::ClearTree(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == FALSE || (this->IsTreeSkill(lpMagic->m_Skill) == false && this->IsSideSkill(lpMagic->m_Skill) == false))
		{
			continue;
		}

		lpObj->m_PlayerData->m_i4thSkillPoint += lpMagic->m_Level;

		// dump 1400891C0: UseType 7 / 9..11 and a UseType 8 skill without brand (or with a tree skill brand) are removed;
		// a UseType 8 enhancement turns back into its direct brand (GetBrandOfSkill, 14008926C) with the level of the left / right
		// hand weapon giving that skill (else 0) and no group / link (UpdateMasterSkill, 140089335). The base slot keeps its flag and
		// the MagicCount is not lowered
		int iUseType = MagicDamageC.GetSkillUseType(lpMagic->m_Skill);
		WORD wBrand = (iUseType == 8) ? MagicDamageC.GetBrandOfSkill(lpMagic->m_Skill) : 0;

		if (wBrand == 0 || this->IsTreeSkill(wBrand) == true)
		{
			lpMagic->Clear();
			continue;
		}

		BYTE btLevel = 0;

		if (lpObj->pInventory[1].m_Special[0] == wBrand)
		{
			btLevel = (BYTE)lpObj->pInventory[1].m_Level;
		}
		else if (lpObj->pInventory[0].m_Special[0] == wBrand)
		{
			btLevel = (BYTE)lpObj->pInventory[0].m_Level;
		}

		lpMagic->UpdateMasterSkill(wBrand, btLevel);
		lpMagic->m_i4thGroup = -1;
		lpMagic->m_i4thLink = -1;
	}

	// the dump keeps the added stats with Common.ini [Custom] Keep4thResetAddStats (byte_14135D4C0)
	if (g_ConfigRead.data.common.Keep4thResetAddStats == true)
	{
		return;
	}

	lpObj->m_PlayerData->m_wAddStrength = 0;
	lpObj->m_PlayerData->m_wAddDexterity = 0;
	lpObj->m_PlayerData->m_wAddVitality = 0;
	lpObj->m_PlayerData->m_wAddEnergy = 0;
	lpObj->m_PlayerData->m_wAddLeadership = 0;
}

// points spent in the tree and the side options (the levels ClearTree gives back), for the Lua UsedFourthTreePoint
int C4thSkillTree::GetUsedPoint(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	int iPoint = 0;

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE && (this->IsTreeSkill(lpMagic->m_Skill) == true || this->IsSideSkill(lpMagic->m_Skill) == true))
		{
			iPoint += lpMagic->m_Level;
		}
	}

	return iPoint;
}

// dump 140087190
SKILLTREE4TH_DATA * C4thSkillTree::GetTree(int iClass, int iGroup, int iSkill)
{
	if (iClass < 0 || iClass >= MAX_SKILLTREE4TH_CLASS)
	{
		return NULL;
	}

	for (int i = 0; i < MAX_SKILLTREE4TH_SKILL; i++)
	{
		if (this->m_Tree[iClass][i].iGroup == iGroup && this->m_Tree[iClass][i].iIndex == iSkill)
		{
			return &this->m_Tree[iClass][i];
		}
	}

	return NULL;
}

// dump 140087BE0 / 140087C70 / 140087CE0
SKILLTREE4TH_DATA * C4thSkillTree::GetTree(int iClass, int iGroup, int iSkill, int iLine)
{
	if (iClass < 0 || iClass >= MAX_SKILLTREE4TH_CLASS)
	{
		return NULL;
	}

	for (int i = 0; i < MAX_SKILLTREE4TH_SKILL; i++)
	{
		if (this->m_Tree[iClass][i].iGroup == iGroup && this->m_Tree[iClass][i].iIndex == iSkill && this->m_Tree[iClass][i].iLine == iLine)
		{
			return &this->m_Tree[iClass][i];
		}
	}

	return NULL;
}

// dump 1400871F0: the skill of the group whose link slots open the line
SKILLTREE4TH_DATA * C4thSkillTree::GetLinkParent(int iClass, int iGroup, int iLine)
{
	if (iClass < 0 || iClass >= MAX_SKILLTREE4TH_CLASS)
	{
		return NULL;
	}

	for (int i = 0; i < MAX_SKILLTREE4TH_SKILL; i++)
	{
		if (this->m_Tree[iClass][i].iGroup != iGroup)
		{
			continue;
		}

		for (int n = 0; n < MAX_SKILLTREE4TH_LINK; n++)
		{
			if (this->m_Tree[iClass][i].iLinkSlot[n] != -1 && this->m_Tree[iClass][i].iLinkSlot[n] == iLine)
			{
				return &this->m_Tree[iClass][i];
			}
		}
	}

	return NULL;
}

// dump 1400872E0
SKILLTREE4TH_SIDE_DATA * C4thSkillTree::GetSide(int iClass, int iTable, int iSlot)
{
	if (iClass < 0 || iClass >= MAX_SKILLTREE4TH_CLASS)
	{
		return NULL;
	}

	for (int i = 0; i < MAX_SKILLTREE4TH_SIDE; i++)
	{
		if (this->m_Side[iClass][i].iTable == iTable && this->m_Side[iClass][i].iSlot == iSlot)
		{
			return &this->m_Side[iClass][i];
		}
	}

	return NULL;
}

// dump 140087270
SKILLTREE4TH_SIDE_DATA * C4thSkillTree::GetSideBySkill(int iClass, int iTable, int iSkill)
{
	if (iClass < 0 || iClass >= MAX_SKILLTREE4TH_CLASS)
	{
		return NULL;
	}

	for (int i = 0; i < MAX_SKILLTREE4TH_SIDE; i++)
	{
		if (this->m_Side[iClass][i].iTable == iTable && this->m_Side[iClass][i].iSkillIndex == iSkill)
		{
			return &this->m_Side[iClass][i];
		}
	}

	return NULL;
}

// dump 140087350
CMagicInf * C4thSkillTree::GetTreeMagic(LPOBJ lpObj, int iGroup, int iSkill)
{
	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE && this->IsTreeSkill(lpMagic->m_Skill) == true && lpMagic->m_i4thGroup == iGroup && lpMagic->m_Skill == iSkill)
		{
			return lpMagic;
		}
	}

	return NULL;
}

// dump 140087EC0
int C4thSkillTree::GetTreeLevel(LPOBJ lpObj, int iGroup, int iSkill, int iLine)
{
	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE && this->IsTreeSkill(lpMagic->m_Skill) == true && lpMagic->m_i4thGroup == iGroup &&
			lpMagic->m_Skill == iSkill && lpMagic->m_i4thLink == iLine)
		{
			return lpMagic->m_Level;
		}
	}

	return 0;
}

// dump 140088080
int C4thSkillTree::GetSideLevel(LPOBJ lpObj, int iTable, int iSlot)
{
	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE && this->IsSideSkill(lpMagic->m_Skill) == true && lpMagic->m_i4thGroup == iTable && lpMagic->m_i4thLink == iSlot)
		{
			return lpMagic->m_Level;
		}
	}

	return 0;
}

// dump 140087F90: levels put in the first (tree Type 1, 2) and the second (Type 3, 4) table
void C4thSkillTree::GetTableLevels(LPOBJ lpObj, int & iFirst, int & iSecond)
{
	iFirst = 0;
	iSecond = 0;

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == FALSE || this->IsTreeSkill(lpMagic->m_Skill) == false)
		{
			continue;
		}

		SKILLTREE4TH_DATA * lpData = this->GetTree(lpObj->Class, lpMagic->m_i4thGroup, lpMagic->m_Skill);

		if (lpData == NULL)
		{
			continue;
		}

		if (lpData->iType == 1 || lpData->iType == 2)
		{
			iFirst += lpMagic->m_Level;
		}
		else if (lpData->iType == 3 || lpData->iType == 4)
		{
			iSecond += lpMagic->m_Level;
		}
	}
}

// dump 140088130: tier 0..2 of the side option by the levels of its table, -1 = locked
int C4thSkillTree::GetSideTier(LPOBJ lpObj, int iTable, int iSlot)
{
	SKILLTREE4TH_SIDE_DATA * lpSide = this->GetSide(lpObj->Class, iTable, iSlot);

	if (lpSide == NULL || (iTable != 0 && iTable != 1))
	{
		return -1;
	}

	int iFirst, iSecond;
	this->GetTableLevels(lpObj, iFirst, iSecond);

	int iLevels = (iTable == 0) ? iFirst : iSecond;

	for (int i = MAX_SKILLTREE4TH_TIER - 1; i >= 0; i--)
	{
		if (iLevels >= lpSide->iPointCondition[i])
		{
			return i;
		}
	}

	return -1;
}

// dump 140087550: UseType 8 skills need their parent skills with NeedPoint levels
bool C4thSkillTree::CheckParentSkill(LPOBJ lpObj, int iGroup, int iSkill, int iLine)
{
	int iUseType = MagicDamageC.GetSkillUseType(iSkill);

	if (iUseType == 7 || iUseType == 9)
	{
		return true;
	}

	SKILLTREE4TH_DATA * lpData = this->GetTree(lpObj->Class, iGroup, iSkill);
	SKILLTREE4TH_DATA * lpLine = this->GetTree(lpObj->Class, iGroup, iSkill, iLine);

	if (lpData == NULL || lpLine == NULL)
	{
		return false;
	}

	for (int i = 0; i < MAX_SKILLTREE4TH_PARENT; i++)
	{
		if (lpData->iParentSkill[i] <= 0)
		{
			continue;
		}

		bool bFound = false;

		for (int n = 0; n < lpObj->m_iMagicSize; n++)
		{
			if (lpObj->Magic[n].IsMagic() == TRUE && lpObj->Magic[n].m_Skill == lpData->iParentSkill[i] && lpObj->Magic[n].m_Level >= lpLine->iNeedPoint[i])
			{
				bFound = true;
				break;
			}
		}

		if (bFound == false)
		{
			return false;
		}
	}

	return true;
}

// dump 1400877D0: the line is open when the skill whose link slots hold it has ActivateNextSlotPoint levels
bool C4thSkillTree::IsLinkActivated(LPOBJ lpObj, int iGroup, int iSkill)
{
	SKILLTREE4TH_DATA * lpData = this->GetTree(lpObj->Class, iGroup, iSkill);

	if (lpData == NULL)
	{
		return false;
	}

	if (lpData->iType == 1 || lpData->iUIGroup == 1)
	{
		return true;
	}

	SKILLTREE4TH_DATA * lpParent = this->GetLinkParent(lpObj->Class, iGroup, lpData->iLine);

	if (lpParent == NULL)
	{
		return false;
	}

	CMagicInf * lpMagic = this->GetTreeMagic(lpObj, iGroup, lpParent->iIndex);

	return lpMagic != NULL && lpParent->iActivateNextSlotPoint <= lpMagic->m_Level;
}

// dump 140087860: only one Type 3 skill for each group
bool C4thSkillTree::CheckUniqueSkill(LPOBJ lpObj, int iGroup, int iSkill)
{
	SKILLTREE4TH_DATA * lpData = this->GetTree(lpObj->Class, iGroup, iSkill);

	if (lpData == NULL)
	{
		return false;
	}

	if (lpData->iType != 3)
	{
		return true;
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == FALSE || this->IsTreeSkill(lpMagic->m_Skill) == false)
		{
			continue;
		}

		SKILLTREE4TH_DATA * lpOther = this->GetTree(lpObj->Class, lpMagic->m_i4thGroup, lpMagic->m_Skill);

		if (lpOther != NULL && lpOther->iType == 3 && lpOther->iGroup == lpData->iGroup)
		{
			return false;
		}
	}

	return true;
}

// dump 140087D50
int C4thSkillTree::CheckAddSkill(LPOBJ lpObj, int iGroup, int iSkill, int iLine, int iLevel)
{
	if (gObjIsConnected(lpObj) == FALSE)	// dump 140087D6B
	{
		GSProtocol.GCResultSend(lpObj->m_Index, S2C_GUILD_RESULT, 0x03);
		return SKILLTREE4TH_RESULT_NOT_READY;
	}

	if (lpObj->Class >= MAX_SKILLTREE4TH_CLASS)
	{
		return -1;
	}

	// dump 140087DBC: the master level user check (1405282B0 is not used here), skipped with Common.ini IsmrDoc
	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == false && g_ConfigRead.data.common.IsmrDoc == false)
	{
		return SKILLTREE4TH_RESULT_NOT_READY;
	}

	SKILLTREE4TH_DATA * lpLine = this->GetTree(lpObj->Class, iGroup, iSkill, iLine);

	if (this->IsTreeSkill(iSkill) == false || lpLine == NULL || lpLine->iMaxPoint < iLevel || lpLine->iReqMinPoint < 0 ||
		lpObj->m_PlayerData->m_i4thSkillPoint < lpLine->iReqMinPoint)
	{
		return SKILLTREE4TH_RESULT_CANT_ADD;
	}

	if (iLevel != 1)
	{
		return SKILLTREE4TH_RESULT_SUCCESS;
	}

	SKILLTREE4TH_DATA * lpData = this->GetTree(lpObj->Class, iGroup, iSkill);

	if (this->CheckParentSkill(lpObj, iGroup, iSkill, iLine) == false || lpData == NULL ||
		(lpData->iType != 4 && this->IsLinkActivated(lpObj, iGroup, iSkill) == false) ||
		this->CheckUniqueSkill(lpObj, iGroup, iSkill) == false)
	{
		return SKILLTREE4TH_RESULT_CANT_ADD;
	}

	return SKILLTREE4TH_RESULT_SUCCESS;
}

// dump 1400882A0
int C4thSkillTree::CheckAddSideOption(LPOBJ lpObj, int iTable, int iSlot, int iLevel, int iTier)
{
	if (gObjIsConnected(lpObj) == FALSE)	// dump 1400882BB
	{
		GSProtocol.GCResultSend(lpObj->m_Index, S2C_GUILD_RESULT, 0x03);
		return SKILLTREE4TH_RESULT_NOT_READY;
	}

	if (lpObj->Class >= MAX_SKILLTREE4TH_CLASS)
	{
		return -1;
	}

	// dump 140088303: the master level user check (140528280), not the 4th class one (1405282B0)
	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == false)
	{
		return SKILLTREE4TH_RESULT_NOT_READY;
	}

	SKILLTREE4TH_SIDE_DATA * lpSide = this->GetSide(lpObj->Class, iTable, iSlot);

	if (lpSide == NULL || iTier < 0 || iTier >= MAX_SKILLTREE4TH_TIER || this->IsSideSkill(lpSide->iSkillIndex) == false ||
		lpSide->iMaxPoint[iTier] < iLevel || lpSide->iNeedPoint[iTier] < 0)
	{
		return SKILLTREE4TH_RESULT_CANT_ADD;
	}

	if (lpObj->m_PlayerData->m_i4thSkillPoint < lpSide->iNeedPoint[iTier])
	{
		return SKILLTREE4TH_RESULT_CANT_ADD;
	}

	return SKILLTREE4TH_RESULT_SUCCESS;
}

// dump 140088670 / 140088AA0: with the energy check on, the ReqEnergy of the skill (DK -10, Elf / DL -5) against the total energy
bool C4thSkillTree::CheckSkillEnergy(LPOBJ lpObj, int iSkill)
{
	if (g_EnergyCheckOff != 1)
	{
		return true;
	}

	int iReqEnergy = MagicDamageC.SkillGetRequireEnergy(iSkill);

	if (iReqEnergy < 0)
	{
		g_Log.Add("error-L2: Skill energy not enough");
		return false;
	}

	if (lpObj->Class == CLASS_KNIGHT)
	{
		iReqEnergy -= 10;
	}

	if (lpObj->Class == CLASS_ELF)
	{
		iReqEnergy -= 5;
	}

	if (lpObj->Class == CLASS_DARKLORD)
	{
		iReqEnergy -= 5;
	}

	if (iReqEnergy < 0)
	{
		iReqEnergy = 0;
	}

	// dump 1400886F9 / 140088B2B: the energy of the points and the master passive (GetAddStat type 1), not the item / card part
	if (g_CharacterStatInfo.GetAddStat(lpObj, 3, 1) < iReqEnergy)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,147), iReqEnergy);
		g_Log.Add("error-L2: Skill energy not enough");
		return false;
	}

	return true;
}

// dump 140088670: UseType 8 skills enhance their base skill and are sent in the magic list
int C4thSkillTree::AddSkill(LPOBJ lpObj, int iGroup, int iSkill, int iLine, int iLevel)
{
	if (this->CheckSkillEnergy(lpObj, iSkill) == false)
	{
		return -1;
	}

	// dump 140088790: a bot skips the class check
	if (MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->m_PlayerData->ChangeUP, iSkill) < 1 && lpObj->m_PlayerData->ISBOT == false)
	{
		g_Log.Add("error-L2: His class is not allowed to use the skill [ID: %d]", iSkill);
		return -1;
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE && lpMagic->m_Skill == iSkill && lpMagic->m_Level == iLevel && lpMagic->m_i4thGroup == iGroup && lpMagic->m_i4thLink == iLine)
		{
			g_Log.Add("Same skill already exists %d %d %d %d", lpMagic->m_Skill, iSkill, iGroup, iLine);
			return -1;
		}
	}

	int iUseType = MagicDamageC.GetSkillUseType(iSkill);
	SKILLTREE4TH_DATA * lpLine = this->GetTree(lpObj->Class, iGroup, iSkill, iLine);
	int iReqMinPoint = (lpLine != NULL) ? lpLine->iReqMinPoint : 0;

	if (iUseType == 8)
	{
		int iBaseSkill = MagicDamageC.GetBrandOfSkill(iSkill);	// dump 14008884B: the direct brand (the master skill slot), not the normal one

		for (int n = 0; n < lpObj->m_iMagicSize; n++)
		{
			CMagicInf * lpMagic = &lpObj->Magic[n];

			if (lpMagic->IsMagic() == FALSE)
			{
				continue;
			}

			if (lpMagic->m_Skill == iBaseSkill)
			{
				lpMagic->m_btFlag = 1;
			}

			if (lpMagic->m_Skill == iSkill && lpMagic->m_i4thGroup == iGroup && lpMagic->m_i4thLink == iLine)
			{
				return (lpMagic->UpdateMasterSkill(iSkill, iLevel) >= 0) ? n : -1;
			}
		}
	}
	else
	{
		for (int n = 0; n < lpObj->m_iMagicSize; n++)
		{
			CMagicInf * lpMagic = &lpObj->Magic[n];

			if (lpMagic->IsMagic() == TRUE && this->IsTreeSkill(lpMagic->m_Skill) == true && lpMagic->m_i4thGroup == iGroup &&
				lpMagic->m_Skill == iSkill && lpMagic->m_i4thLink == iLine && lpMagic->m_Level == iLevel - iReqMinPoint)
			{
				return (lpMagic->UpdateMasterSkill(iSkill, iLevel) >= 0) ? n : -1;
			}
		}
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE)
		{
			continue;
		}

		if (lpMagic->Set(iSkill, iLevel) < 0)
		{
			g_Log.Add("Same magic already exists %s %d", __FILE__, __LINE__);
			return -1;
		}

		lpMagic->m_i4thGroup = iGroup;
		lpMagic->m_i4thLink = iLine;
		lpObj->MagicCount++;

		if (iUseType == 8)
		{
			GSProtocol.GCMagicListOneSend(lpObj->m_Index, n, lpMagic->m_Skill, lpMagic->m_Level, 0, 0);
		}

		return n;
	}

	g_Log.Add("No space to add magic %s %d", __FILE__, __LINE__);
	return -1;
}

// dump 140088AA0: the stat side options (1138, 1143, 1241, 1242) open the stat distribution (7E:07)
int C4thSkillTree::AddSideOption(LPOBJ lpObj, int iTable, int iSkill, int iSlot, int iLevel, int iAddLevel)
{
	if (this->CheckSkillEnergy(lpObj, iSkill) == false)
	{
		return -1;
	}

	// dump 140088BE0: a bot skips the class check
	if (MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->m_PlayerData->ChangeUP, iSkill) < 1 && lpObj->m_PlayerData->ISBOT == false)
	{
		g_Log.Add("error-L2: His class is not allowed to use the skill [ID: %d]", iSkill);
		return -1;
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)	// dump 140088C30
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE && lpMagic->m_Skill == iSkill && lpMagic->m_Level == iLevel && lpMagic->m_i4thGroup == iTable && lpMagic->m_i4thLink == iSlot)
		{
			g_Log.Add("Same skill already exists %d %d %d %d", lpMagic->m_Skill, iSkill, iTable, iSlot);
			return -1;
		}
	}

	bool bStatOption = iSkill == 1138|| iSkill == 1143 || iSkill == 1241 || iSkill == 1242;

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE && this->IsSideSkill(lpMagic->m_Skill) == true && lpMagic->m_i4thGroup == iTable &&
			lpMagic->m_Skill == iSkill && lpMagic->m_i4thLink == iSlot && lpMagic->m_Level == iLevel - iAddLevel)
		{
			if (lpMagic->UpdateMasterSkill(iSkill, iLevel) < 0)
			{
				return -1;
			}

			if (bStatOption == true)
			{
				lpMagic->m_btFlag = 1;
			}

			return n;
		}
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == TRUE || lpMagic->Set(iSkill, iLevel) < 0)
		{
			continue;
		}

		lpMagic->m_i4thGroup = iTable;
		lpMagic->m_i4thLink = iSlot;
		lpObj->MagicCount++;

		if (bStatOption == true)
		{
			lpMagic->m_btFlag = 1;
		}

		return n;
	}

	return -1;
}

// dump 140088E50
float C4thSkillTree::GetTreeValue(int iClass, int iGroup, int iSkill, int iLevel)
{
	SKILLTREE4TH_DATA * lpData = this->GetTree(iClass, iGroup, iSkill);

	if (lpData == NULL)
	{
		return -1.0f;	// dump 140088EA2 (140A74870)
	}

	double dArg = iLevel;
	double dValue = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_SKILL_TREE, lpData->iFormulaID, &dArg, 1, dValue);
	return (float)dValue;
}

// dump 140088EB0: FormulaID2 from StartPoint2 (after EndPoint1) to EndPoint2
float C4thSkillTree::GetSideValue(int iClass, int iTable, int iSkill, int iLevel)
{
	SKILLTREE4TH_SIDE_DATA * lpSide = this->GetSideBySkill(iClass, iTable, iSkill);

	if (lpSide == NULL)
	{
		return -1.0f;	// dump 140088F14 (140A74870)
	}

	int iFormulaID = (iLevel<= lpSide->iEndPoint1 || iLevel > lpSide->iEndPoint2) ? lpSide->iFormulaID1 : lpSide->iFormulaID2;
	double dArg = iLevel;
	double dValue = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_SKILL_TREE, iFormulaID, &dArg, 1, dValue);
	return (float)dValue;
}

// dump 1400861E0: tree list, then the side option list
void C4thSkillTree::GCSendList(int aIndex)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		// dump: FA:A5 (GCSendDisableReconnect 140615B70) to an index that is not playing; the range check is local (the dump
		// writes gObj[aIndex] without it)
		if (ObjectMaxRange(aIndex) == true)
		{
			GSProtocol.GCSendDisableReconnect(aIndex);
		}

		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	BYTE sendbuf[8192];
	PMSG_SKILLTREE4TH_LIST_COUNT pCount;
	int lOfs = sizeof(pCount);
	DWORD dwCount = 0;

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == FALSE || this->IsTreeSkill(lpMagic->m_Skill) == false)
		{
			continue;
		}

		PMSG_SKILLTREE4TH_LIST pList;

		pList.btGroup = lpMagic->m_i4thGroup;
		pList.wLine = lpMagic->m_i4thLink;
		pList.btLevel = lpMagic->m_Level;
		pList.fValue = this->GetTreeValue(lpObj->Class, lpMagic->m_i4thGroup, lpMagic->m_Skill, lpMagic->m_Level);
		pList.fNextValue = this->GetTreeValue(lpObj->Class, lpMagic->m_i4thGroup, lpMagic->m_Skill, lpMagic->m_Level + 1);

		memcpy(&sendbuf[lOfs], &pList, sizeof(pList));
		lOfs += sizeof(pList);
		dwCount++;
	}

	PHeadSubSetWE((LPBYTE)&pCount, S2C_SKILLTREE_4TH, 0x02, lOfs);
	pCount.wPoint = lpObj->m_PlayerData->m_i4thSkillPoint;
	pCount.dwCount = dwCount;
	memcpy(sendbuf, &pCount, sizeof(pCount));

	IOCP.DataSend(aIndex, sendbuf, lOfs);

	this->GCSendSideList(aIndex);
}

// dump 1400864F0
void C4thSkillTree::GCSendSideList(int aIndex)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		// dump: FA:A5 (GCSendDisableReconnect 140615B70) to an index that is not playing; the range check is local (the dump
		// writes gObj[aIndex] without it)
		if (ObjectMaxRange(aIndex) == true)
		{
			GSProtocol.GCSendDisableReconnect(aIndex);
		}

		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	BYTE sendbuf[8192];
	PMSG_SKILLTREE4TH_SIDE_LIST_COUNT pCount;
	int lOfs = sizeof(pCount);
	DWORD dwCount = 0;

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == FALSE || this->IsSideSkill(lpMagic->m_Skill) == false)
		{
			continue;
		}

		PMSG_SKILLTREE4TH_SIDE_LIST pList;

		pList.btTable = lpMagic->m_i4thGroup;
		pList.btSlot = lpMagic->m_i4thLink;
		pList.btLevel = lpMagic->m_Level;
		pList.fValue = this->GetSideValue(lpObj->Class, lpMagic->m_i4thGroup, lpMagic->m_Skill, lpMagic->m_Level);
		pList.fNextValue = this->GetSideValue(lpObj->Class, lpMagic->m_i4thGroup, lpMagic->m_Skill, lpMagic->m_Level + 1);

		memcpy(&sendbuf[lOfs], &pList, sizeof(pList));
		lOfs += sizeof(pList);
		dwCount++;
	}

	PHeadSubSetWE((LPBYTE)&pCount, S2C_SKILLTREE_4TH, 0x06, lOfs);
	pCount.dwCount = dwCount;
	memcpy(sendbuf, &pCount, sizeof(pCount));

	IOCP.DataSend(aIndex, sendbuf, lOfs);
}

// dump 140087120
void C4thSkillTree::GCSendPoint(int aIndex)
{
	if (gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	PMSG_SKILLTREE4TH_POINT pMsg;

	PHeadSubSetBE((LPBYTE)&pMsg, S2C_SKILLTREE_4TH, 0x03, sizeof(pMsg));
	pMsg.wPoint = gObj[aIndex].m_PlayerData->m_i4thSkillPoint;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1400867C0: each add puts ReqMinPoint levels for ReqMinPoint points
void C4thSkillTree::CGReqAddSkill(PMSG_REQ_SKILLTREE4TH_ADD * lpMsg, int aIndex)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		// dump: FA:A5 (GCSendDisableReconnect 140615B70) to an index that is not playing; the range check is local (the dump
		// writes gObj[aIndex] without it)
		if (ObjectMaxRange(aIndex) == true)
		{
			GSProtocol.GCSendDisableReconnect(aIndex);
		}

		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_ANS_SKILLTREE4TH_ADD pMsg;

	PHeadSubSetBE((LPBYTE)&pMsg, S2C_SKILLTREE_4TH, 0x01, sizeof(pMsg));
	pMsg.btResult = SKILLTREE4TH_RESULT_FAIL;
	pMsg.wPoint = lpObj->m_PlayerData->m_i4thSkillPoint;
	pMsg.btGroup = 0xFF;
	pMsg.btLevel = 0;
	pMsg.wLine = 0xFFFF;
	pMsg.fValue = 0.0f;
	pMsg.fNextValue = 0.0f;

	if (lpObj->m_IfState.use != 0 && lpObj->m_IfState.type == 1)
	{
		g_Log.Add("[4thSkill] [%s][%s] Fail(Use Trade Interface) - Add Magic List", lpObj->AccountID, lpObj->Name);
		pMsg.btResult = SKILLTREE4TH_RESULT_INTERFACE;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iGroup = lpMsg->btGroup;
	int iSkill = lpMsg->wSkill;
	int iLine = lpMsg->wLine;
	SKILLTREE4TH_DATA * lpLine = this->GetTree(lpObj->Class, iGroup, iSkill, iLine);
	int iReqMinPoint = (lpLine != NULL) ? lpLine->iReqMinPoint : -1;
	int iLevel = this->GetTreeLevel(lpObj, iGroup, iSkill, iLine) + iReqMinPoint;
	int iResult = this->CheckAddSkill(lpObj, iGroup, iSkill, iLine, iLevel);

	if (iResult != SKILLTREE4TH_RESULT_SUCCESS)
	{
		g_Log.Add("[4thSkill] [%s][%s] Fail - Result:%d, (GR:%d SK:%d LN:%d) Level:%d MLPoint:%d", lpObj->AccountID, lpObj->Name,
			iResult, iGroup, iSkill, iLine, iLevel, lpObj->m_PlayerData->m_i4thSkillPoint);
		pMsg.btResult = iResult;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	if (this->AddSkill(lpObj, iGroup, iSkill, iLine, iLevel) < 0)
	{
		g_Log.Add("[4thSkill] [%s][%s] Fail - Add Magic List, (GR:%d SK:%d LN:%d) Level:%d", lpObj->AccountID, lpObj->Name,
			iGroup, iSkill, iLine, iLevel);
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	lpObj->m_PlayerData->m_i4thSkillPoint -= iReqMinPoint;
	lpObj->m_PlayerData->m_i4thSkillPointUsed += iReqMinPoint;	// dump 140086A1E

	pMsg.btResult = SKILLTREE4TH_RESULT_SUCCESS;
	pMsg.wPoint = lpObj->m_PlayerData->m_i4thSkillPoint;
	pMsg.btGroup = iGroup;
	pMsg.btLevel = iLevel;
	pMsg.wLine = iLine;
	pMsg.fValue = this->GetTreeValue(lpObj->Class, iGroup, iSkill, iLevel);
	pMsg.fNextValue = this->GetTreeValue(lpObj->Class, iGroup, iSkill, iLevel + 1);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	gObjCalCharacter.CalcCharacter(aIndex);
}

// dump 140086B50: the side option goes up to the target level, NeedPoint points per level of its tier
void C4thSkillTree::CGReqAddSideOption(PMSG_REQ_SKILLTREE4TH_SIDE_ADD * lpMsg, int aIndex)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		// dump: FA:A5 (GCSendDisableReconnect 140615B70) to an index that is not playing; the range check is local (the dump
		// writes gObj[aIndex] without it)
		if (ObjectMaxRange(aIndex) == true)
		{
			GSProtocol.GCSendDisableReconnect(aIndex);
		}

		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_ANS_SKILLTREE4TH_SIDE_ADD pMsg;

	PHeadSubSetBE((LPBYTE)&pMsg, S2C_SKILLTREE_4TH, 0x05, sizeof(pMsg));
	pMsg.btResult = 0xFF;
	pMsg.btTable = 0;
	pMsg.wPoint = 0;
	pMsg.btLevel = 0;
	pMsg.btSlot = 0;
	pMsg.fValue = 0.0f;
	pMsg.fNextValue = 0.0f;

	if (lpObj->m_IfState.use != 0 && lpObj->m_IfState.type == 1)
	{
		g_Log.Add("[4thSkill] [%s][%s] Fail(Use Trade Interface) - Add Side Option", lpObj->AccountID, lpObj->Name);
		pMsg.btResult = SKILLTREE4TH_RESULT_INTERFACE;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iTable = lpMsg->btTable;
	int iSlot = lpMsg->btSlot;
	int iLevel = lpMsg->btLevel;
	int iCurLevel = this->GetSideLevel(lpObj, iTable, iSlot);
	int iTier = this->GetSideTier(lpObj, iTable, iSlot);
	SKILLTREE4TH_SIDE_DATA * lpSide = this->GetSide(lpObj->Class, iTable, iSlot);

	if (iTier < 0 || lpSide == NULL)
	{
		pMsg.btResult = SKILLTREE4TH_RESULT_CANT_ADD;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iAddLevel = iLevel - iCurLevel;

	if (iAddLevel < 1)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iResult = this->CheckAddSideOption(lpObj, iTable, iSlot, iLevel, iTier);
	int iCost = iAddLevel * lpSide->iNeedPoint[iTier];

	if (iResult == SKILLTREE4TH_RESULT_SUCCESS && lpObj->m_PlayerData->m_i4thSkillPoint < iCost)
	{
		iResult = SKILLTREE4TH_RESULT_CANT_ADD;
	}

	if (iResult != SKILLTREE4TH_RESULT_SUCCESS)
	{
		g_Log.Add("[4thSkill] [%s][%s] Fail(SideOption) - Result:%d, (TB:%d SL:%d) Level:%d MLPoint:%d", lpObj->AccountID, lpObj->Name,
			iResult, iTable, iSlot, iLevel, lpObj->m_PlayerData->m_i4thSkillPoint);
		pMsg.btResult = iResult;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	if (this->AddSideOption(lpObj, iTable, lpSide->iSkillIndex, iSlot, iLevel, iAddLevel) < 0)
	{
		g_Log.Add("[4thSkill] [%s][%s] Fail - Add Side Option, (TB:%d SL:%d) Level:%d", lpObj->AccountID, lpObj->Name, iTable, iSlot, iLevel);
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	lpObj->m_PlayerData->m_i4thSkillPoint -= iCost;
	lpObj->m_PlayerData->m_i4thSkillPointUsed += iCost;	// dump 140086DE7

	pMsg.btResult = SKILLTREE4TH_RESULT_SUCCESS;
	pMsg.btTable = iTable;
	pMsg.wPoint = lpObj->m_PlayerData->m_i4thSkillPoint;
	pMsg.btLevel = iLevel;
	pMsg.btSlot = iSlot;
	pMsg.fValue = this->GetSideValue(lpObj->Class, iTable, lpSide->iSkillIndex, iLevel);
	pMsg.fNextValue = this->GetSideValue(lpObj->Class, iTable, lpSide->iSkillIndex, iLevel + 1);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	gObjCalCharacter.CalcCharacter(aIndex);
}

// dump 140086F10: a stat side option put since the last distribution allows adding stats once
void C4thSkillTree::CGReqStatDistribution(PMSG_REQ_SKILLTREE4TH_STAT * lpMsg, int aIndex)	// dump 140086F10
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		// dump: FA:A5 (GCSendDisableReconnect 140615B70) to an index that is not playing; the range check is local (the dump
		// writes gObj[aIndex] without it)
		if (ObjectMaxRange(aIndex) == true)
		{
			GSProtocol.GCSendDisableReconnect(aIndex);
		}

		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_ANS_SKILLTREE4TH_STAT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetBE((LPBYTE)&pMsg, S2C_SKILLTREE_4TH, 0x07, sizeof(pMsg));

	CMagicInf * lpMagic = NULL;

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		if (lpObj->Magic[n].IsMagic() == TRUE && this->IsSideSkill(lpObj->Magic[n].m_Skill) == true && lpObj->Magic[n].m_btFlag == 1)
		{
			lpMagic = &lpObj->Magic[n];
			break;
		}
	}

	if (lpMagic == NULL)
	{
		pMsg.btResult = 2;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	lpMagic->m_btFlag = 0;

	lpObj->m_PlayerData->m_wAddStrength += lpMsg->wStrength;
	lpObj->m_PlayerData->m_wAddDexterity += lpMsg->wDexterity;
	lpObj->m_PlayerData->m_wAddVitality += lpMsg->wVitality;
	lpObj->m_PlayerData->m_wAddEnergy += lpMsg->wEnergy;
	lpObj->m_PlayerData->m_wAddLeadership += lpMsg->wLeadership;

	pMsg.btResult = 0;
	pMsg.wStrength = lpObj->m_PlayerData->m_wAddStrength;
	pMsg.wDexterity = lpObj->m_PlayerData->m_wAddDexterity;
	pMsg.wVitality = lpObj->m_PlayerData->m_wAddVitality;
	pMsg.wEnergy = lpObj->m_PlayerData->m_wAddEnergy;
	pMsg.wLeadership = lpObj->m_PlayerData->m_wAddLeadership;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	gObjCalCharacter.CalcCharacter(aIndex);
}

// ---------------------------------------------------------------------------------------------------------------------
// active skills of the tree (UseType 8, dump 140089980): the base skill with the values of its enhancements
// (1002 / 1003 / 1004 more hits, 1009 range, 1011 area, 1012 targets, 1019 no cooldown)
// ---------------------------------------------------------------------------------------------------------------------

// dump 1400879A0: value of the enhancement iEnhance learned for the tree skill iSkill (-1 = the skill itself)
float C4thSkillTree::GetSkillEnhanceValue(LPOBJ lpObj, int iSkill, int iEnhance)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->ISBOT == true)
	{
		return 0.0f;
	}

	CMagicInf * lpSkill = NULL;

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		if (lpObj->Magic[n].IsMagic() == TRUE && this->IsTreeSkill(lpObj->Magic[n].m_Skill) == true && lpObj->Magic[n].m_Skill == iSkill)
		{
			lpSkill = &lpObj->Magic[n];
			break;
		}
	}

	if (lpSkill == NULL)
	{
		return 0.0f;
	}

	CMagicInf * lpEnhance = this->GetTreeMagic(lpObj, lpSkill->m_i4thGroup, (iEnhance != -1) ? iEnhance : iSkill);

	if (lpEnhance == NULL)
	{
		return 0.0f;
	}

	return this->GetTreeValue(lpObj->Class, lpEnhance->m_i4thGroup, lpEnhance->m_Skill, lpEnhance->m_Level);
}

// dump 140088430 (Get4thSkillAttackDamage): the value of a learned UseType 8 tree skill itself
float C4thSkillTree::GetSkillAttackDamage(LPOBJ lpObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER || this->IsTreeSkill(iSkill) == false || MagicDamageC.GetSkillUseType(iSkill) != 8)
	{
		return 0.0f;
	}

	return this->GetSkillEnhanceValue(lpObj, iSkill, iSkill);
}

// dump 140088570: damage % of the enhancements 1020 and 1021 of a UseType 8 tree skill
float C4thSkillTree::GetSkillDamageRate(LPOBJ lpObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER || this->IsTreeSkill(iSkill) == false || MagicDamageC.GetSkillUseType(iSkill) != 8)
	{
		return 0.0f;
	}

	return this->GetSkillEnhanceValue(lpObj, iSkill, 1020) + this->GetSkillEnhanceValue(lpObj, iSkill, 1021);
}

// dump 140088600: curse damage % of the enhancement 1156 of a UseType 8 tree skill
float C4thSkillTree::GetCurseDamageRate(LPOBJ lpObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER || this->IsTreeSkill(iSkill) == false || MagicDamageC.GetSkillUseType(iSkill) != 8)
	{
		return 0.0f;
	}

	return this->GetSkillEnhanceValue(lpObj, iSkill, 1156);
}

// dump 140572E90 / 140574B90 / 1405760D0: skill damage of a tree skill (UseType 7..9): master damage of its base skill,
// Get4thSkillAttackDamage and set option 294 (PlayerData+0xA806, min and max: dump 1405730C4..1405730ED); a 5th tree skill adds
// them for the 4th tree skill its card requires (14057314D..140573176), plus set option 301 (PlayerData+0xA808, min and max:
// 1405731E3..14057320C; the card damage, dump 14028F2D0, is added by the callers)
void C4thSkillTree::AddSkillAttackDamage(LPOBJ lpObj, int iSkill, int & iMin, int & iMax)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (this->IsTreeSkill(iSkill) == true)
	{
		int iBrand = MagicDamageC.GetBrandOfSkill(iSkill);

		if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(iBrand) == TRUE)
		{
			float fDamage = g_MasterLevelSkillTreeSystem.GetSkillAttackDamage(lpObj, iBrand);

			iMin = (int)((float)iMin + fDamage);
			iMax = (int)((float)iMax + fDamage);
		}

		float fDamage = this->GetSkillAttackDamage(lpObj, iSkill);

		iMin = (int)((float)iMin + fDamage) + lpObj->m_PlayerData->m_wSet4thSkillDamage;
		iMax = (int)((float)iMax + fDamage) + lpObj->m_PlayerData->m_wSet4thSkillDamage;
	}

	if (g_AbilityCard.IsTreeSkill(iSkill) == true)
	{
		int iReqSkill = g_AbilityCard.GetCardReqSkill(lpObj, iSkill);

		if (this->IsTreeSkill(iReqSkill) == true)
		{
			float fDamage = this->GetSkillAttackDamage(lpObj, iReqSkill);

			iMin = (int)((float)iMin + fDamage) + lpObj->m_PlayerData->m_wSet4thSkillDamage;
			iMax = (int)((float)iMax + fDamage) + lpObj->m_PlayerData->m_wSet4thSkillDamage;
		}

		int iBrand = (iReqSkill > 0) ? MagicDamageC.GetBrandOfSkill(iReqSkill) : 0;

		if (iBrand > 0 && g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(iBrand) == TRUE)
		{
			float fDamage = g_MasterLevelSkillTreeSystem.GetSkillAttackDamage(lpObj, iBrand);

			iMin = (int)((float)iMin + fDamage);
			iMax = (int)((float)iMax + fDamage);
		}

		iMin += lpObj->m_PlayerData->m_wSet5thSkillDamage;
		iMax += lpObj->m_PlayerData->m_wSet5thSkillDamage;
	}
}

// dump 140572E90 / 140574B90 / 1405760D0 (end): 1020 + 1021 % of a tree skill, or of the 4th tree skill a 5th skill requires
// S22 IGC.GameServer_R_dump.exe sub_140572E90 inline57492A..574A26, sub_140574B90 inline575E82..575F2A,
// and sub_1405760D0 inline5775DE..577677: signed64 input/result with original float percentage rounding.
INT64 C4thSkillTree::ApplySkillDamageRate(LPOBJ lpObj, int iSkill, INT64 iDamage)
{
	if (lpObj->Type != OBJ_USER)
	{
		return iDamage;
	}

	if (this->IsTreeSkill(iSkill) == true)
	{
		iDamage = (INT64)((float)iDamage * this->GetSkillDamageRate(lpObj, iSkill) / 100.0f + (float)iDamage);
	}

	if (g_AbilityCard.IsTreeSkill(iSkill) == true)
	{
		int iReqSkill = g_AbilityCard.GetCardReqSkill(lpObj, iSkill);

		if (this->IsTreeSkill(iReqSkill) == true)
		{
			iDamage = (INT64)((float)iDamage * this->GetSkillDamageRate(lpObj, iReqSkill) / 100.0f + (float)iDamage);
		}
	}

	return iDamage;
}

// dump 140574B90 (curse skills, after the book): 1156 % of a tree skill, or of the 4th tree skill a 5th skill requires
void C4thSkillTree::ApplyCurseDamageRate(LPOBJ lpObj, int iSkill, int & iMin, int & iMax)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	int iRateSkill = 0;

	if (this->IsTreeSkill(iSkill) == true)
	{
		iRateSkill = iSkill;
	}
	else if (g_AbilityCard.IsTreeSkill(iSkill) == true)
	{
		iRateSkill = g_AbilityCard.GetCardReqSkill(lpObj, iSkill);

		if (this->IsTreeSkill(iRateSkill) == false)
		{
			return;
		}
	}
	else
	{
		return;
	}

	float fRate = this->GetCurseDamageRate(lpObj, iRateSkill);

	iMin = (int)((float)iMin * fRate / 100.0f + (float)iMin);
	iMax = (int)((float)iMax * fRate / 100.0f + (float)iMax);
}

// dump 14028F6E0: the 5th tree extra ability (Nuke / Bolt / Wide Area) on the first target of a 4th / 5th tree skill
void C4thSkillTree::SkillExtraAbility(LPOBJ lpObj, int aTargetIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	g_AbilityCard.ApplyExtraAbility(lpObj, aTargetIndex, lpMagic);
}

static void SkillTree4thTrackTarget(int tObjNum, int aTargetIndex, int & iFirst)
{
	if (tObjNum == aTargetIndex || iFirst == -1)
	{
		iFirst = tObjNum;
	}
}

// 1069 Anger Blow (dump 14008AF00): targets within the skill distance + 1009, 4 hits with 1004 (combo: the combo hit)
void C4thSkillTree::SkillAngerBlow(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];
	float fRange = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill) + this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009);
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			fRange < (float)gObjCalDistance(lpObj, &gObj[tObjNum]))
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1004) <= 0.0f)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, bCombo, 0, FALSE);
		}
		else
		{
			for (int i = 0; i < 4; i++)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, bCombo != FALSE, bCombo != FALSE ? 0 : i, FALSE, TRUE, 4);
			}
		}

		if (bCombo != FALSE)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1071 Death Stab (dump 14008AB70): frustrum of 1.5 x (distance + buff 324 / 328 + 1011) towards the target, three passes
// (the 2nd and 3rd hit each target 1 of 3 times), 3 hits with 1003 (combo: the combo hit)
// local: the 1.21.28.0 client tree has DMG Count +1 (1002) in place of +2 (1003), taken as one more hit; the dump has no value for it
void C4thSkillTree::SkillDeathStab(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][EnhancedSlash_4th] Index : %d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	float fDistance = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (gObjCheckUsedBuffEffect(lpObj, 324) == TRUE)
	{
		fDistance += 1.0f;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 328) == TRUE)
	{
		fDistance += 2.0f;
	}

	fDistance += this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011);

	gObjUseSkill.SkillFrustrumDegree(aIndex, (float)gObjUseSkill.GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y), 1.5f, fDistance);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iFirst = -1;

	for (int iPass = 0; iPass < 3; iPass++)
	{
		for (int n = 0; n < MaxViewportMonster; n++)
		{
			if (lpObj->VpPlayer2[n].state == 0)
			{
				continue;
			}

			int tObjNum = lpObj->VpPlayer2[n].number;

			if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
				(iPass != 0 && rand() % 3 != 0) || SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) == FALSE)
			{
				continue;
			}

			SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

			int iHits = ((int)this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) != 0) ? 3 :
				((this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 2 : 1);

			if (iHits > 1)
			{
				for (int i = 0; i < iHits; i++)
				{
					gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, bCombo != FALSE, bCombo != FALSE ? 0 : i, FALSE, TRUE, iHits);
				}
			}
			else
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, bCombo, 0, FALSE);
			}
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1072 Fire Blow (dump 14008B1A0): frustrum as Death Stab, 4 hits with 1002 else 3 (combo: 1 hit and the combo effect)
void C4thSkillTree::SkillFireBlow(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][EnhancedFireBlow_4th] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	float fDistance = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (gObjCheckUsedBuffEffect(lpObj, 324) == TRUE)
	{
		fDistance += 1.0f;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 328) == TRUE)
	{
		fDistance += 2.0f;
	}

	fDistance += this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011);
	gObjUseSkill.SkillFrustrumDegree(aIndex, (float)gObjUseSkill.GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y), 1.5f, fDistance);

	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) == FALSE)
		{
			if (bCombo != FALSE)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
			}

			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f)
		{
			for (int i = 0; i < 4; i++)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, bCombo != FALSE, bCombo != FALSE ? 0 : i, FALSE, TRUE, 4);
			}

			if (bCombo != FALSE)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
			}
		}
		else if (bCombo != FALSE)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, bCombo, 0, FALSE);
			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
		}
		else
		{
			gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 3, 1);
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// circle around aCenterIndex of iRange, iHits hits, up to iMaxTarget (0 = no limit); the first target goes to the extra ability
void C4thSkillTree::SkillCircleAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iHits, int iMaxTarget)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aCenterIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		if (iMaxTarget > 0 && ++iCount >= iMaxTarget)
		{
			break;
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1075 Meteor Strike (dump 14008B550): circle of 1011 + 1 around the target, 4 hits with 1002 else 3, 5 targets
void C4thSkillTree::SkillMeteorStrike(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][EnhancedMeteorStrike_4th] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011) + 1.0f),
		(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3, 5);
}

// 1076 Meteor Storm (dump 14008B7E0): circle of 6 around the caster, 3 hits with 1002 else 2, 1012 + 8 targets
void C4thSkillTree::SkillMeteorStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aIndex, 6, (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2,
		(int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 8.0f));
}

// 1083 Multi-Shot (dump 14008BB90): the 5 arrows of Five Shot (frustrum 6 x 7 towards the client angle), every arrow that
// passes within 4 of a target hits it: 2 hits with 1002 else 1
void C4thSkillTree::SkillMultiShot(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	gObjUseSkill.SkillFrustrum3(aIndex, TargetPos, 6.0f, 7.0f, 1.0f, 0);

	vec3_t Angle;
	Vector(0.f, 6.0f, 0.f, Angle);

	vec3_t p[4];
	Vector(0.f, 0.f, 40.0f, p[0]);
	Vector(0.f, 0.f, 20.0f, p[1]);
	Vector(0.f, 0.f, 340.0f, p[2]);
	Vector(0.f, 0.f, 320.0f, p[3]);

	float Matrix[3][4];
	vec3_t vRay[5];

	AngleMatrix(p[0], Matrix);
	VectorRotate(Angle, Matrix, vRay[0]);
	AngleMatrix(p[1], Matrix);
	VectorRotate(Angle, Matrix, vRay[1]);
	Vector(0.f, 6.0f, 0.f, vRay[2]);
	AngleMatrix(p[2], Matrix);
	VectorRotate(Angle, Matrix, vRay[3]);
	AngleMatrix(p[3], Matrix);
	VectorRotate(Angle, Matrix, vRay[4]);

	Vector(0.f, 0.f, (float)(TargetPos * 360 / 255), p[0]);
	AngleMatrix((float *)p, Matrix);

	int iRayX[5];
	int iRayY[5];

	for (int i = 0; i < 5; i++)
	{
		vec3_t vRotated;

		VectorRotate(vRay[i], Matrix, vRotated);
		iRayX[i] = (int)vRotated[0] + lpObj->X;
		iRayY[i] = (int)vRotated[1] + lpObj->Y;
	}

	bool bTwoHits = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f;
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		for (int i = 0; i < 5; i++)
		{
			int iCross = (gObj[tObjNum].Y - lpObj->Y) * (iRayX[i] - lpObj->X) - (gObj[tObjNum].X - lpObj->X) * (iRayY[i] - lpObj->Y);

			if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) == FALSE || iCross < -4 || iCross > 4)
			{
				continue;
			}

			SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

			if (bTwoHits == false)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, TRUE, 0, 0, FALSE, 0, FALSE);
			}
			else
			{
				for (int j = 0; j < 2; j++)
				{
					gObjAttack(lpObj, &gObj[tObjNum], lpMagic, j == 0, 0, 0, FALSE, j, FALSE, TRUE, 2);
				}
			}
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1085 Focus Shot (dump 14008C0E0): up to 4 targets within 3 of the target, 6 hits with 1003 else 4, 41:35
void C4thSkillTree::SkillFocusShot(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false || lpMagic->m_Skill != 1085)
	{
		return;
	}

	int iHits = (this->GetSkillEnhanceValue(lpObj, 1085, 1003) > 0.0f) ? 6 : 4;
	WORD wTargets[5];
	int iCount = 0;
	int iFirst = -1;

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjCalDistance(&gObj[aTargetIndex], &gObj[tObjNum]) > 3)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (iCount + 1 >= 5)
		{
			break;
		}

		wTargets[iCount++] = tObjNum;

		for (int i = 0; i < iHits; i++)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, FALSE, i, FALSE, TRUE, iHits);
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1087 Gigantic Storm (dump 14008E080): (x, y) within the skill distance; targets in the square of distance + 1009 around it,
// the first 1012 + 8 always and then 1 of 2 up to 12, 2 delayed hits (400 ms)
void C4thSkillTree::SkillGiganticStorm(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iMaxSure = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 8.0f);
	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));
	int iFirst = -1;
	int iCount = 0;

	if (gObjUseSkill.CalDistance(lpObj->X, lpObj->Y, x, y) > MagicDamageC.GetSkillDistance(lpMagic->m_Skill))
	{
		return;
	}

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (gObj[tObjNum].X < x - iRange || gObj[tObjNum].X > x + iRange || gObj[tObjNum].Y < y - iRange || gObj[tObjNum].Y > y + iRange)
		{
			continue;
		}

		gObj[tObjNum].lpAttackObj = lpObj;
		iCount++;

		if (iCount > 12 || (iCount > iMaxSure && rand() % 2 == 0))
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		for (int i = 0; i < 2; i++)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 400, lpMagic->m_Skill, 0, i, 2);
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1089 Dark Blast (dump 14008DE70): circle of 1011 + 1 around the target, 4 hits with 1002 else 3
void C4thSkillTree::SkillDarkBlast(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011) + 1.0f),
		(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3, 0);
}

// 1094 Fire Blood (dump 14008D3A0) / 1095 Ice Blood (dump 14008D7F0, no client angle): wide cone of distance + 1009 towards the
// target, 4 hits with 1002 else 3, 10 targets; with the blood buffs and the right weapon the distance is 3 more and every 3rd use
// in a row one more hit (two with the 3rd buff), without hit count (14008D6DE / 14008D747)
void C4thSkillTree::SkillBlood(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle, bool bIce)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = gObjUseSkill.GetSkillDirection(aIndex, aTargetIndex);
	int iBuff1 = bIce ? 366 : 365;
	int iBuff2 = bIce ? 370 : 368;
	int iBuff3 = bIce ? 371 : 369;
	bool bEnhanced = false;

	if (gObjCheckUsedBuffEffect(lpObj, iBuff1) == TRUE || gObjCheckUsedBuffEffect(lpObj, iBuff2) == TRUE || gObjCheckUsedBuffEffect(lpObj, iBuff3) == TRUE)
	{
		if (bIce == true)
		{
			bEnhanced = (lpObj->pInventory[0].IsItem() == TRUE && lpObj->pInventory[0].GetDetailItemType() == 1) ||
				(lpObj->pInventory[1].IsItem() == TRUE && lpObj->pInventory[1].GetDetailItemType() == 1);
		}
		else
		{
			bEnhanced = lpObj->pInventory[0].IsItem() == TRUE && lpObj->pInventory[0].GetDetailItemType() == 0;
		}
	}

	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (bEnhanced == true)
	{
		iDistance += 3;	// 14008D46C / 14008D8E7
	}

	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)iDistance);
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;

	if (btAngle != 0xFF)
	{
		iDir = gObjUseSkill.GetSkillDirectionFromAngle(btAngle);
	}

	int iFirst = -1;
	int iCount = 0;
	bool bCounted = false;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aIndex, tObjNum, iRange, 8, iDir) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);
		iCount++;

		if (bEnhanced == true)
		{
			if (bCounted == false)
			{
				if (lpObj->m_PlayerData->m_iLastUseSkill == lpMagic->m_Skill)
				{
					lpObj->m_PlayerData->m_iBloodSkillCount++;
				}
				else
				{
					lpObj->m_PlayerData->m_iBloodSkillCount = 1;
				}

				bCounted = true;
			}

			if (lpObj->m_PlayerData->m_iBloodSkillCount >= 3)
			{
				BYTE btHit = bIce ? 0 : iHits;

				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, btHit, FALSE, TRUE, 0);	// no hit count, as the dump

				if (gObjCheckUsedBuffEffect(lpObj, iBuff3) == TRUE && (bIce == true || (lpObj->pInventory[0].IsItem() == TRUE && lpObj->pInventory[0].GetDetailItemType() == 0)))
				{
					gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, btHit, FALSE, TRUE, 0);
				}

				GSProtocol.GCMagicAttackNumberSend(lpObj, bIce ? 2019 : 2018, aTargetIndex, TRUE);
				lpObj->m_PlayerData->m_iBloodSkillCount = 0;
			}
		}

		if (iCount >= 10)
		{
			break;
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1096 Fire Burst (dump 14008EA50): targets within 1011 + 2 of the target, 1 delayed hit (500..799 ms), 3 with 1003
void C4thSkillTree::SkillFireBurst(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][EnhancedFireBurst_4th][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	float fRange = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011) + 2.0f;
	bool bThree = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) > 0.0f;
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			fRange < (float)gObjUseSkill.CalDistance(gObj[aTargetIndex].X, gObj[aTargetIndex].Y, gObj[tObjNum].X, gObj[tObjNum].Y))
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (bThree == false)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 17 * rand() % 300 + 500, lpMagic->m_Skill, 0);
		}
		else
		{
			for (int i = 0; i < 3; i++)
			{
				gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 17 * rand() % 300 + 500, lpMagic->m_Skill, 0, i, 3);
			}
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1098 Chaotic Diseier (dump 14008E600): frustrum 2 x 7 towards the client angle, 1 delayed hit (200 ms), 2 with 1002, and
// one more (300 ms) on the picked target
void C4thSkillTree::SkillChaoticDiseier(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	gObjUseSkill.SkillFrustrum3(aIndex, TargetPos, 2.0f, 7.0f, 2.0f, 0);

	bool bTwo = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f;
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (bTwo == false)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 200, lpMagic->m_Skill, 0);
		}
		else
		{
			for (int i = 0; i < 2; i++)
			{
				gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 200, lpMagic->m_Skill, 0, i, 2);
			}
		}

		if (ObjectMaxRange(aTargetIndex) == true && tObjNum == aTargetIndex)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 300, lpMagic->m_Skill, 0);
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1103 Lightning Shock (dump 14008F320): targets within the skill distance, the first 1012 + 5 always and then 1 of 2 up to 12,
// 1 delayed hit (250 ms), 4 with 1004
void C4thSkillTree::SkillLightningShock(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iMaxSure = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 5.0f);
	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	bool bFour = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1004) > 0.0f;
	int iFirst = -1;
	int iCount = 0;

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjCalDistance(lpObj, &gObj[tObjNum]) >= iDistance)
		{
			continue;
		}

		if (++iCount > iMaxSure && (iCount > 12 || rand() % 2 != 1))
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (bFour == false)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 50, tObjNum, 250, lpMagic->m_Skill, 0);
		}
		else
		{
			for (int i = 0; i < 4; i++)
			{
				gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 250, lpMagic->m_Skill, 0, i, 4);
			}
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1111 Dragon Roar (dump 1400901D0): (x, y) within distance + 1009; targets in the square of that size around (x, y),
// 6 hits with 1003 else 4
void C4thSkillTree::SkillDragonRoar(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	float fRange = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill) + this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009);
	int iFirst = -1;

	if (fRange < (float)gObjUseSkill.CalDistance(x, y, lpObj->X, lpObj->Y))
	{
		return;
	}

	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) > 0.0f) ? 6 : 4;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		float tx = (float)gObj[tObjNum].X;
		float ty = (float)gObj[tObjNum].Y;

		if (tx < (float)x - fRange || tx > (float)x + fRange || ty < (float)y - fRange || ty > (float)y + fRange)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		for (int i = 0; i < iHits; i++)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, i == 0, 0, 0, FALSE, i, FALSE, TRUE, iHits);
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1113 Dark Side, attack proc 61 (dump 14008FCA0): the target within distance + 1009 takes 4 hits with 1003 else 2
// (local: 3 with 1002 of the 1.21.28.0 tree)
void C4thSkillTree::SkillDarkSideBarrage(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][EnhancedMonkBarrageJustOneTarget] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (lpMagic->m_Skill == 1113)
	{
		iDistance = (int)(this->GetSkillEnhanceValue(lpObj, 1113, 1009) + (float)iDistance);
	}

	if (lpMagic->m_Skill != 1113 || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == false ||
		gObjUseSkill.CalDistance(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y) > iDistance)
	{
		return;
	}

	int iHits = (this->GetSkillEnhanceValue(lpObj, 1113, 1003) > 0.0f) ? 4 : ((this->GetSkillEnhanceValue(lpObj, 1113, 1002) > 0.0f) ? 3 : 2);

	for (int i = 0; i < iHits; i++)
	{
		gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, i != 0, 1, 0, FALSE, i, FALSE, TRUE, iHits);
	}
}

// 1117 Magic Pin / 1235 Oversting (attack proc 61) (dump 140090770): the target within distance + 1011 (1009 for Oversting)
// takes 3 hits; Magic Pin passes it to the extra ability
void C4thSkillTree::SkillBarrageOneTarget(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][EnhancedSkillBarrageJustOneTarget] Index: %d, AccountID: %s", aIndex, lpObj->AccountID);
		return;
	}

	if (gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == false)
	{
		return;
	}

	int iRange = 0;

	if (lpMagic->m_Skill == 1117 || lpMagic->m_Skill == 1235)
	{
		float fValue = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, (lpMagic->m_Skill == 1117) ? 1011 : 1009);

		iRange = (int)((float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill) + fValue);
	}

	if (gObjCalDistance(lpObj, &gObj[aTargetIndex]) > iRange || (lpMagic->m_Skill != 1117 && lpMagic->m_Skill != 1235))
	{
		return;
	}

	for (int i = 0; i < 3; i++)
	{
		gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, i % 3 == 0, 1, 0, bCombo, i, FALSE, TRUE, 3);
	}

	if (lpMagic->m_Skill == 1117)
	{
		this->SkillExtraAbility(lpObj, aTargetIndex, lpMagic);
	}
}

// 1118 Breche (dump 140090480): targets within the skill distance, 2 delayed hits (200 ms), 1012 + 6 targets
void C4thSkillTree::SkillBreche(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjCalDistance(lpObj, &gObj[tObjNum]) > iDistance)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		for (int i = 0; i < 2; i++)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 200, lpMagic->m_Skill, 0, i, 2);
		}

		if (++iCount >= iMax)
		{
			break;
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// dump 140089980: active skills of the tree (UseType 8); 1078 / 1088 / 1092 hit by the multi-target attack

// 1125 Poison Storm / 1126 Frozen Slayer / 1127 Bloodying Hit (and their enhancements) (dump 1400923A0 / 140092800 /
// 140091F60): on a target of the skill distance with the debuff of the skill (277 / 278 / 279) the debuff explodes for the
// skill damage + the enhancement damage; with the radius enhancement the monsters around take it too and, with the spread
// enhancement, get the first debuff (273 / 274 / 275) or the second one if they had the first
void C4thSkillTree::SkillDebuffExplosion(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iBase;
	int iDebuff;
	int iSpread1;

	switch (lpMagic->m_Skill)
	{
		case 1125: case 1129: case 1133: case 1196: iBase = 0; iDebuff = 277; iSpread1 = 273; break;
		case 1126: case 1130: case 1134: case 1197: iBase = 1; iDebuff = 278; iSpread1 = 274; break;
		default: iBase = 2; iDebuff = 279; iSpread1 = 275; break;
	}

	if (ObjectMaxRange(aTargetIndex) == false)	// the dump names of the three functions (1400923A0 / 140092800 / 140091F60)
	{
		static const char * s_szFunction[3] = { "SkillPoisoningStorm", "FreezingSlaughterer", "SkillBleedingHeart" };
		g_Log.Add("[InvalidTargetIndex][%s] Index :%d , AccountID : %s", s_szFunction[iBase], aIndex, lpObj->AccountID);
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];
	bool bInViewport = false;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 1 && lpObj->VpPlayer2[n].number == aTargetIndex && gObj[aTargetIndex].Live != FALSE)
		{
			bInViewport = lpObj->VpPlayer2[n].type != OBJ_USER;
			break;
		}
	}

	if (bInViewport == false || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == false ||
		gObjCheckUsedBuffEffect(lpTargetObj, iDebuff) == FALSE || gObjCalDistance(lpObj, lpTargetObj) > MagicDamageC.GetSkillDistance(lpMagic->m_Skill))
	{
		return;
	}

	static const int s_Skill[3] = { 1125, 1126, 1127 };
	static const int s_Damage1[3] = { 1129, 1130, 1131 };
	static const int s_Damage2[3] = { 1196, 1197, 1198 };
	static const int s_Radius[3] = { 1199, 1200, 1201 };
	static const int s_Spread[3] = { 1133, 1134, 1135 };

	gObjRemoveBuffEffect(lpTargetObj, iDebuff);

	int iDamage = (int)((float)MagicDamageC.SkillGet(s_Skill[iBase]) + this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, s_Damage1[iBase]) +
		this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, s_Damage2[iBase]));

	gObjAttack(lpObj, lpTargetObj, lpMagic, TRUE, 0, iDamage, FALSE, 0, FALSE);

	int iRadius = (int)this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, s_Radius[iBase]);

	if (iRadius <= 0)
	{
		return;
	}

	int iSpread = (int)this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, s_Spread[iBase]);

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state != 1)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || tObjNum == aTargetIndex || gObj[tObjNum].Live == FALSE || gObj[tObjNum].Type != OBJ_MONSTER ||
			gObjCalDistance(lpTargetObj, &gObj[tObjNum]) > iRadius)
		{
			continue;
		}

		LPOBJ lpNearObj = &gObj[tObjNum];

		gObjAttack(lpObj, lpNearObj, lpMagic, TRUE, 0, iDamage, FALSE, 0, FALSE);

		if (iSpread <= 0 || gObjCheckUsedBuffEffect(lpNearObj, iDebuff) == TRUE)
		{
			continue;
		}

		if (gObjCheckUsedBuffEffect(lpNearObj, iSpread1) == TRUE)
		{
			gObjRemoveBuffEffect(lpNearObj, iSpread1);
			lpNearObj->lpAttackObj = lpObj;

			switch (iBase)
			{
				case 0: gObjAddBuffEffect(lpNearObj, iDebuff, 18, 4000, 0, 0, 10); break;
				case 1: gObjAddBuffEffect(lpNearObj, iDebuff, 105, 20, 0, 0, 10); break;
				default: gObjAddBuffEffect(lpNearObj, iDebuff, 0, 0, 0, 0, 10); break;
			}
		}
		else
		{
			lpNearObj->lpAttackObj = lpObj;

			switch (iBase)
			{
				case 0: gObjAddBuffEffect(lpNearObj, iSpread1, 18, 2000, 0, 0, 10); break;
				case 1: gObjAddBuffEffect(lpNearObj, iSpread1, 106, 20, 0, 0, 10); break;
				default: gObjAddBuffEffect(lpNearObj, iSpread1, 0, 0, 0, 0, 10); break;
			}
		}
	}
}

// 1147 Spirit Hook (dump 14008FE70): line of the direction around the target (1009 + 3), 5 hits with 1002 else 4
void C4thSkillTree::SkillSpiritHook(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][EnhancedSpiritHook_4th] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = gObjUseSkill.GetSkillDirection(aIndex, aTargetIndex);

	if (btAngle != 0xFF)
	{
		iDir = gObjUseSkill.GetSkillDirectionFromAngle(btAngle);
	}

	int iShape = -1;

	switch (iDir)
	{
		case 1: case 9: iShape = 0; break;
		case 2: case 8: iShape = 2; break;
		case 3: case 7: iShape = 1; break;
		case 4: case 6: iShape = 3; break;
	}

	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + 3.0f);
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 5 : 4;
	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (iShape != -1 && gObjUseSkill.CheckSkillRange(aTargetIndex, tObjNum, iRange, iShape, 0) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1148 / 1149 / 1150 / 1158 / 1211 (dump 140090DF0): C1 41:60 with the projectile of the enhanced skill
void C4thSkillTree::SkillProjectileSend(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir)
{
	LPOBJ lpObj = &gObj[aIndex];
	PMSG_SKILL_PROJECTILE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetBE((LPBYTE)&pMsg, 0x41, 0x60, sizeof(pMsg));
	pMsg.SkillH = SET_NUMBERH(lpMagic->m_Skill);
	pMsg.SkillL = SET_NUMBERL(lpMagic->m_Skill);
	pMsg.NumberH = SET_NUMBERH(aIndex);
	pMsg.NumberL = SET_NUMBERL(aIndex);

	switch (lpMagic->m_Skill)
	{
		case 1148:	// Magic Arrow
			pMsg.btDir = dir;
			pMsg.btDistance = 5;
			pMsg.btSubCount = 4;
			pMsg.btCount = 1;
			break;
		case 1149:	// Plasma Ball
			pMsg.iX = lpObj->X;
			pMsg.iY = lpObj->Y;
			pMsg.btDir = dir;
			pMsg.fSpeed = 2.0f;
			pMsg.btDistance = 4;
			pMsg.btRange = 8;
			pMsg.btValue1 = (BYTE)(int)(this->GetSkillEnhanceValue(lpObj, 1149, 1012) + 5.0f);
			pMsg.btValue2 = (BYTE)(int)(5.0f - this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1151));
			break;
		case 1150:	// Lightning Storm
			pMsg.iX = x;
			pMsg.iY = y;
			pMsg.btRange = (BYTE)(int)(this->GetSkillEnhanceValue(lpObj, 1150, 1009) + 5.0f);
			break;
		case 1158:	// Sword Inertia
			pMsg.btSubCount = 3;
			break;
		case 1211:	// Chaos Blade
			pMsg.iX = x;
			pMsg.iY = y;
			pMsg.btDir = dir;
			pMsg.fSpeed = 2.0f;
			pMsg.btDistance = MagicDamageC.GetSkillDistance(1211);
			pMsg.btRange = (BYTE)(int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));
			pMsg.btValue1 = (BYTE)(int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 5.0f);
			pMsg.btValue2 = 5;
			break;
	}

	if (lpObj->Type == OBJ_USER)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}

	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 1155 Deathside (dump 14008F550): buff 306 picks the attack: without it (and adds it for 10 s) the circle of 1009 + 3 around
// the caster, with it the wide cone of 1009 + 3 towards the target and the buff lasts 1 s more (gObjChangeBuffValidTime
// 14008F7D5, the dump does not remove it: the cone stays while the buff lasts); 5 hits with 1002 else 4, 1012 + 6 targets
void C4thSkillTree::SkillDeathside(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iShape = 6;
	int iDir = 0;

	if (gObjCheckUsedBuffEffect(lpObj, 306) == FALSE)
	{
		gObjAddBuffEffect(lpObj, 306, 0, 0, 0, 0, 10);
	}
	else
	{
		gObjChangeBuffValidTime(lpObj, 306, 1);
		iShape = 8;
		iDir = gObjUseSkill.GetSkillDirection(aIndex, aTargetIndex);

		if (btAngle != 0xFF)
		{
			iDir = gObjUseSkill.GetSkillDirectionFromAngle(btAngle);
		}
	}

	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + 3.0f);
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 5 : 4;
	float fMax = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aIndex, tObjNum, iRange, iShape, iDir) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		if ((float)++iCount >= fMax)
		{
			break;
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1159 Bat Flock (dump 140092D80): frustrum 1.5 x 7 towards the target (or the client angle), 2 hits, 5 targets
// (local: 3 hits with 1002 of the 1.21.28.0 tree)
void C4thSkillTree::SkillBatFlock(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iAngle = TargetPos - 128;	// dump 140593E40: int, negative below 128

	if (ObjectMaxRange(aTargetIndex) == true && aTargetIndex != aIndex && gObj[aTargetIndex].MapNumber == lpObj->MapNumber &&
		(gObj[aTargetIndex].X != lpObj->X || gObj[aTargetIndex].Y != lpObj->Y))
	{
		iAngle = 255 * gObjUseSkill.GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y) / 360;
	}

	gObjUseSkill.SkillFrustrum3(aIndex, (float)iAngle, 1.5f, 7.0f, 1.5f, 0);

	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		if (++iCount >= 5)
		{
			break;
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1160 Pierce Attack (dump 140093130): the target and up to min(1012 + 6, 7) in all within distance + 1009 + 1011 of it,
// 2 hits (4 on a target with the debuff 315), 41:35 (local: one more with 1002 of the 1.21.28.0 tree)
void C4thSkillTree::SkillPierceAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	float fRange = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011) +
		(float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (iMax > 7)
	{
		iMax = 7;
	}

	int iList[8];
	int iCount = 0;

	if (gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == true)
	{
		iList[iCount++] = aTargetIndex;
	}

	for (int n = 0; n < MaxViewportMonster && iCount < iMax; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || tObjNum == aTargetIndex ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			(float)gObjUseSkill.CalDistance(gObj[aTargetIndex].X, gObj[aTargetIndex].Y, gObj[tObjNum].X, gObj[tObjNum].Y) > fRange)
		{
			continue;
		}

		iList[iCount++] = tObjNum;
	}

	int iMore = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 1 : 0;
	WORD wTargets[8];
	int iHit = 0;

	for (int i = 0; i < iCount; i++)
	{
		int tObjNum = iList[i];
		int iHits = ((gObjCheckUsedBuffEffect(&gObj[tObjNum], 315) == TRUE) ? 4 : 2) + iMore;

		wTargets[iHit++] = tObjNum;

		for (int j = 0; j < iHits; j++)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, FALSE, j, FALSE, TRUE, iHits);
		}

		if (iHit == 1)
		{
			this->SkillExtraAbility(lpObj, tObjNum, lpMagic);
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iHit);
}

// dump 14051C3B0: the master value of the skill iDepth steps up its brand chain, 0 when the caster doesn't have that master skill
float C4thSkillTree::GetBrandSkillValue(LPOBJ lpObj, int iSkill, int iDepth)
{
	for (int i = 0; i < iDepth && iSkill != 0; i++)
	{
		iSkill = MagicDamageC.GetBrandOfSkill(iSkill);
	}

	if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(iSkill) == FALSE)
	{
		return 0.0f;
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		if (lpObj->Magic[n].IsMagic() == TRUE && lpObj->Magic[n].m_Skill == iSkill)
		{
			return g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(iSkill), lpObj->Magic[n].m_Level);
		}
	}

	return 0.0f;
}

// the elf buffs can't be cast on others inside Chaos Castle
static bool SkillTree4thCanBuff(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (lpTargetObj->Type != OBJ_USER && lpTargetObj->m_RecallMon == -1)
	{
		return false;
	}

	if (lpObj->Class != CLASS_ELF)
	{
		return false;
	}

	if ((CC_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL) && lpObj->m_Index != lpTargetObj->m_Index)
	{
		return false;
	}

	return true;
}

static void SkillTree4thIncAgro(LPOBJ lpObj, int iValue)
{
	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].type == OBJ_MONSTER && lpObj->VpPlayer2[n].state != 0 && ObjectMaxRange(lpObj->VpPlayer2[n].number) == true)
		{
			LPOBJ lpMonster = &gObj[lpObj->VpPlayer2[n].number];

			if (lpMonster->m_iCurrentAI != 0)
			{
				lpMonster->m_Agro->IncAgro(lpObj->m_Index, iValue);
			}
		}
	}
}

// 1202 Enhanced Strike of Destruction (dump 1400969C0): box of 3 around x, y (within distance + 1009 of the caster), 4 targets
// sure then 1 of 2 up to 8, 4 hits with 1003 else 2 (combo: the combo hits and effect 59)
void C4thSkillTree::SkillDestructionStrike(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));

		if (gObjUseSkill.CalDistance(lpObj->X, lpObj->Y, x, y) > iRange ||
			gObj[tObjNum].X < x - 3 || gObj[tObjNum].X > x + 3 || gObj[tObjNum].Y < y - 3 || gObj[tObjNum].Y > y + 3)
		{
			continue;
		}

		gObj[tObjNum].lpAttackObj = lpObj;
		iCount++;

		if ((iCount > 4 && rand() % 2 == 0) || iCount > 8)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) > 0.0f) ? 4 : 2;

		if (bCombo != FALSE)
		{
			for (int i = 0; i < ((iHits == 4) ? 4 : 1); i++)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, (iHits == 4) ? TRUE : bCombo, 0, FALSE);
			}

			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, aIndex, TRUE);
			continue;
		}

		for (int i = 0; i < iHits; i++)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, FALSE, i, FALSE, TRUE, iHits);
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1203 Enhanced Sword Blow (dump 140096D80): within distance (+ 1 / 2 with the buffs 324 / 328) of the target, the shape 8 of
// range 2 around the target in the caster's direction, 5 targets, 4 hits with 1002 else 3 (combo: the combo hits and effect 59);
// C1 41:35 {skill, caster, count, targets} to the caster and the viewport
void C4thSkillTree::SkillSwordBlow(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][EnhancedSkillSwordBlow_4th] Index : %d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	int iDir = gObjUseSkill.GetSkillDirection(aIndex, aTargetIndex);
	float fDistance = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (gObjCheckUsedBuffEffect(lpObj, 324) == TRUE)
	{
		fDistance += 1.0f;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 328) == TRUE)
	{
		fDistance += 2.0f;
	}

	if ((float)gObjCalDistance(lpObj, &gObj[aTargetIndex]) > fDistance)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	WORD wTargets[MAX_VIEWPORT];
	WORD wCount = 0;
	int iFirst = -1;
	int iHitTargets = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aTargetIndex, tObjNum, 2, 8, iDir) != 1)
		{
			continue;
		}

		wTargets[wCount++] = tObjNum;

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;

		if (bCombo != FALSE)
		{
			for (int i = 0; i < ((iHits == 4) ? 4 : 1); i++)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, bCombo, 0, FALSE);
			}

			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
		}
		else
		{
			for (int i = 0; i < iHits; i++)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, i, FALSE, TRUE, iHits);
			}
		}

		if (++iHitTargets >= 5)
		{
			break;
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, wCount);

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1212 Enhanced Ice Blast (dump 1400964C0): x, y within distance + 1009 + 1 of the caster, the targets within distance + 1012
// of x, y, 3 hits with 1002 else 2 every 100 ms (attack proc 64)
void C4thSkillTree::SkillIceBlast(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER ||
		gObjUseSkill.CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, x, y, (int)this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009)) == false)
	{
		return;
	}

	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		float fDistance = (float)gObjUseSkill.CalDistance(x, y, gObj[tObjNum].X, gObj[tObjNum].Y);

		if (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill) < fDistance)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2;

		for (int i = 0; i < iHits; i++)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 100 * i, lpMagic->m_Skill, 0, i, iHits);
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1213 Enhanced Bursting Flare (dump 140096750): frustrum of 1.5 x (distance + 1011) towards the target, 3 hits; one more combo
// hit on the targets within 4 of the caster
void C4thSkillTree::SkillBurstingFlare(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	float fDistance = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	gObjUseSkill.SkillFrustrumDegree(aIndex, (float)gObjUseSkill.GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y), 1.5f, fDistance);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != FALSE)
		{
			SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

			for (int i = 0; i < 3; i++)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, FALSE, i, FALSE, TRUE, 3);
			}
		}

		if (gObjCalDistance(lpObj, &gObj[tObjNum]) <= 4)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, TRUE, 1, FALSE, TRUE, 3);
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1226 Enhanced Heal (dump 14008C4A0): HealingEnhancementSkill + the brand's master value in % + the skill's value + the set
// heal bonus
void C4thSkillTree::SkillHealing(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[UseSkill][EnhancedHeal_4th][%s][%s] Invalid TargetIndex : %d", lpObj->AccountID, lpObj->Name, aTargetIndex);
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (SkillTree4thCanBuff(lpObj, lpTargetObj) == false)
	{
		return;
	}

	double dHeal = 0.0;

	g_LuaSkill.Call(lpObj->Class, "HealingEnhancementSkill", "uu>d", lpObj, lpTargetObj, &dHeal);

	float fBrand = this->GetBrandSkillValue(lpObj, lpMagic->m_Skill, 1);
	float fValue = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, lpMagic->m_Skill);

	if (fBrand > 0.0f)
	{
		dHeal += dHeal * fBrand / 100.0;
	}

	if (fValue > 0.0f)
	{
		dHeal += fValue;
	}

	if (lpObj->Type == OBJ_USER)
	{
		dHeal += lpObj->m_PlayerData->m_wSetHealAdd;
	}

	lpTargetObj->Life += dHeal;
	g_HuntingRecord.AddHealValue(aIndex, (int)dHeal);

	if (lpTargetObj->Life > lpTargetObj->MaxLife + lpTargetObj->AddLife)
	{
		lpTargetObj->Life = lpTargetObj->MaxLife + lpTargetObj->AddLife;
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		GSProtocol.GCReFillSend(aTargetIndex, lpTargetObj->Life, 0xFF, 0, lpTargetObj->iShield);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
		SkillTree4thIncAgro(lpObj, lpObj->m_PlayerData->Energy / 200);
	}
	else if (lpTargetObj->m_RecallMon >= 0)
	{
		GSProtocol.GCRecallMonLife(lpTargetObj->m_RecallMon, lpTargetObj->MaxLife, lpTargetObj->Life);
	}
}

// 1227 Enhanced Party Healing (dump 14008CD50): the caster and up to 4 party members on the target's map within 10, C1 BF:18,
// PartyHealingEnhancementSkill + the brand's master value in % + the skill's value + the set party heal bonus after 200 ms
void C4thSkillTree::SkillPartyHealing(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);

	int iTargets[MAX_USER_IN_PARTY] = { aIndex, -1, -1, -1, -1 };
	int iCount = 1;

	if (lpObj->PartyNumber >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY && iCount < MAX_USER_IN_PARTY; i++)
		{
			int number = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

			if (number < 0 || number == aIndex || gObj[number].MapNumber != lpTargetObj->MapNumber || gObjCalDistance(lpObj, &gObj[number]) > 10)
			{
				continue;
			}

			iTargets[iCount++] = number;
		}
	}

	BYTE btBuf[sizeof(PMSG_SKILL_PARTY_HEAL) + sizeof(WORD) * MAX_USER_IN_PARTY];
	PMSG_SKILL_PARTY_HEAL * lpMsg = (PMSG_SKILL_PARTY_HEAL *)btBuf;
	WORD * lpTargets = (WORD *)&btBuf[sizeof(PMSG_SKILL_PARTY_HEAL)];
	int iSize = sizeof(PMSG_SKILL_PARTY_HEAL) + sizeof(WORD) * iCount;

	memset(btBuf, 0, sizeof(btBuf));
	PHeadSubSetB(btBuf, 0xBF, 0x18, iSize);
	lpMsg->SkillH = SET_NUMBERH(lpMagic->m_Skill);
	lpMsg->SkillL = SET_NUMBERL(lpMagic->m_Skill);
	lpMsg->wIndex = aIndex;
	lpMsg->btCount = iCount;

	for (int i = 0; i < iCount; i++)
	{
		lpTargets[i] = iTargets[i];
	}

	IOCP.DataSend(aIndex, btBuf, iSize);
	GSProtocol.MsgSendV2(lpObj, btBuf, iSize);

	int iHeal = 0;

	g_LuaSkill.Call(lpObj->Class, "PartyHealingEnhancementSkill", "uu>i", lpObj, lpObj, &iHeal);

	iHeal = (int)((double)iHeal + (double)(this->GetBrandSkillValue(lpObj, lpMagic->m_Skill, 1) * (float)iHeal) / 100.0);
	iHeal = (int)((float)iHeal + this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, lpMagic->m_Skill));
	iHeal += lpObj->m_PlayerData->m_wSetPartyHealAdd;

	for (int i = 0; i < iCount; i++)
	{
		if (ObjectMaxRange(iTargets[i]) == false)
		{
			continue;
		}

		g_HuntingRecord.AddHealValue(aIndex, iHeal);
		gObjAddMsgSendDelay(&gObj[iTargets[i]], 16, iTargets[i], 200, iHeal);
	}
}

// 1228 Enhanced Greater Damage / 1229 Enhanced Greater Defense (dump 14008CA70 / 14008C780): AttackPowerEnhancementSkill /
// DefenseEnhancementSkill + (the brand's master values + the set skill bonus) in % + the skill's value, buff 400 / 401 for
// the lua time + the brand's master value
void C4thSkillTree::SkillGreaterBuff(int aIndex, CMagicInf * lpMagic, int aTargetIndex, bool bDefense)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add(bDefense ? "[UseSkill][EnhancedDefense_4th][%s][%s] Invalid TargetIndex : %d" : "[UseSkill][EnhancedAttack_4th][%s][%s] Invalid TargetIndex : %d",
			lpObj->AccountID, lpObj->Name, aTargetIndex);
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (SkillTree4thCanBuff(lpObj, lpTargetObj) == false)
	{
		return;
	}

	int iSetAdd = bDefense ? lpObj->m_PlayerData->m_btSetSkillDefenseAdd : lpObj->m_PlayerData->m_btSetSkillAttackAdd;
	float fBrand2 = this->GetBrandSkillValue(lpObj, lpMagic->m_Skill, 2) + (float)iSetAdd;
	float fBrand1 = this->GetBrandSkillValue(lpObj, lpMagic->m_Skill, 1);
	float fValue = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, lpMagic->m_Skill);
	double dValue = 0.0;
	double dTime = 0.0;

	g_LuaSkill.Call(lpObj->Class, bDefense ? "DefenseEnhancementSkill" : "AttackPowerEnhancementSkill", "uu>dd", lpObj, lpTargetObj, &dValue, &dTime);

	dValue = dValue * (double)(fBrand2 + fBrand1) / 100.0 + dValue + (double)fValue;

	int iBuff = bDefense ? BUFFTYPE_DEFENSE_ENHANCEMENT_SKILL : BUFFTYPE_ATTACK_POWER_ENHANCEMENT_SKILL;

	if (gObjCheckPowerfulEffect(lpTargetObj, iBuff, (int)dValue, 0) == true)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, FALSE);
		return;
	}

	gObjAddBuffEffect(lpTargetObj, iBuff, bDefense ? EFFECTTYPE_IMPROVE_DEFENSE : EFFECTTYPE_IMPROVE_DAMAGE, (int)dValue, 0, 0, (int)((double)fBrand1 + dTime));
	SkillTree4thIncAgro(lpObj, (int)dValue / 10);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
}

// 1230 Enhanced Bless (dump 14008D0E0): replaces the blesses with buff 402 (all stats + BlessEnhancementSkill + the brand's
// master value + the skill's value + the set bless bonus); the dump checks the stat limits on the caster
void C4thSkillTree::SkillBless(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpTargetObj->Type != OBJ_USER)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, FALSE);
		return;
	}

	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BLESS) == TRUE)
	{
		gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_BLESS);
	}

	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_BLESS_ENHANCEMENT_SKILL) == TRUE)
	{
		gObjRemoveBuffEffect(lpTargetObj, BUFFTYPE_BLESS_ENHANCEMENT_SKILL);
	}

	int iValue = 0;

	g_LuaSkill.Call(lpObj->Class, "BlessEnhancementSkill", "uu>i", lpObj, lpTargetObj, &iValue);

	iValue = (int)((float)iValue + this->GetBrandSkillValue(lpObj, lpMagic->m_Skill, 1));
	iValue = (int)((float)iValue + this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, lpMagic->m_Skill));

	if (lpObj->Type == OBJ_USER &&
		(lpObj->m_PlayerData->Strength + lpObj->AddStrength + iValue > g_MaxStrength ||
		lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity + iValue > g_MaxAgility ||
		lpObj->m_PlayerData->Vitality + lpObj->AddVitality + iValue > g_MaxVitality ||
		lpObj->m_PlayerData->Energy + lpObj->AddEnergy + iValue > g_MaxEnergy ||
		lpObj->Leadership + lpObj->AddLeadership + iValue > g_MaxCommand))
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, FALSE);
		return;
	}

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_btSetSkillBlessAdd != 0)
	{
		iValue += lpObj->m_PlayerData->m_btSetSkillBlessAdd;
	}

	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BLESS_ENHANCEMENT_SKILL, EFFECTTYPE_ELF_BLESS, iValue, 0, 0, MagicDamageC.GetSkillKeepTime(lpMagic->m_Skill));
	gObjCalCharacter.CalcCharacter(aTargetIndex);
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
}

// 1236 Wild Breath Enhancement (dump 140090B70): targets within distance + 1009 of the caster, 1012 + 6 of them, 3 hits 200 ms
// later (attack proc 64)
void C4thSkillTree::SkillWildBreath(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false || lpMagic == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false || gObjCalDistance(lpObj, &gObj[tObjNum]) > iRange)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		for (int i = 0; i < 3; i++)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 200, lpMagic->m_Skill, 0, i, 3);
		}

		if (++iCount >= iMax)
		{
			break;
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1237 Angel Homunculus Enhancement (dump 140093560): frustrum of TargetPos, 1012 + 7 targets, 2 hits with 1002 else 1 (magic sent with the first), 41:35
void C4thSkillTree::SkillAngelHomunculus(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	SkillFrustrum(TargetPos, aIndex);

	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 7.0f);
	WORD wTargets[MAX_VIEWPORT];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		wTargets[iCount] = tObjNum;

		if (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) <= 0.0f)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, TRUE, 1, 0, FALSE, 0, FALSE);
		}
		else
		{
			for (int i = 0; i < 2; i++)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, i == 0, 1, 0, FALSE, i, FALSE, TRUE, 2);
			}
		}

		if (++iCount >= iMax)
		{
			break;
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1238 Ignition Bomber Enhancement (dump 140093910): shape 6 of half the distance + 1 around the target, 1012 + 6 targets, 2 hits with 1002 else 1;
// 41:35 with the picked target
void C4thSkillTree::SkillIgnitionBomber(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill) / 2 + 1;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aTargetIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) <= 0.0f)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, FALSE, 0, FALSE);
		}
		else
		{
			gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 2, 0);
		}

		if (++iCount >= iMax)
		{
			break;
		}
	}

	WORD wTarget = aTargetIndex;

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, &wTarget, 1);
	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1239 Countless Weapon / 1240 Spirit Blast / 1504 Runic Spear Enhancements (dump 140093C20 / 14008ED30 / 1400917D0): shape 6 of iRange around the center, iMax targets, iHits hits each,
// 41:35 (the magic attack sent first for 1239 / 1240)
void C4thSkillTree::SkillShapeHits(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iMax, int iHits)
{
	LPOBJ lpObj = &gObj[aIndex];
	WORD wTargets[MAX_VIEWPORT];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aCenterIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		wTargets[iCount] = tObjNum;
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		if (++iCount >= iMax)
		{
			break;
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1505 Enhanced Rune Phrase (dump 140091B30): as Rune Phrase with 1012 + 6 targets, 3 hits with 1002 else 2
void C4thSkillTree::SkillRunePhrase(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2;

	if (lpObj->Type == OBJ_USER)
	{
		if (lpObj->m_PlayerData->m_iLastUseSkill == lpMagic->m_Skill)
		{
			lpObj->m_PlayerData->m_iRunePhraseCount++;
		}
		else
		{
			lpObj->m_PlayerData->m_iRunePhraseCount = 1;
		}
	}

	WORD wTargets[MAX_VIEWPORT];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aIndex, tObjNum, 7, 6, 0) != 1)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		wTargets[iCount] = tObjNum;
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iRunePhraseCount >= 3 && rand() % 100 < 30)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, 2104, tObjNum, TRUE);
			gObjAddBuffEffect(&gObj[tObjNum], 446, 23, 30, 0, 0, 60);
		}

		if (++iCount >= iMax)
		{
			break;
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	this->SkillExtraAbility(lpObj, iFirst, lpMagic);

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iRunePhraseCount >= 3)
	{
		lpObj->m_PlayerData->m_iRunePhraseCount = 0;
	}
}

// 1506 Enhanced Divine Fall (dump 140093FB0): crusader weapon, x, y within distance + 1009 + 1 of the caster, the targets
// within distance + 1009 of x, y, 1012 + 6 targets, 3 hits with 1003 else 1
// S22 IGC.GameServer_R_dump.exe sub_140093FB0; local correction bounds viewport indices before access.
void C4thSkillTree::SkillDivineFall(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gObjUseSkill.IsCrusaderWeapon(lpObj) == false)
	{
		return;
	}

	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) > 0.0f) ? 3 : 1;

	if (gObjUseSkill.CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, x, y, (int)this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009)) == false)
	{
		return;
	}

	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (lpTarget->Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CalDistance(x, y, lpTarget->X, lpTarget->Y) > iRange)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (iHits == 1)
		{
			gObjAttack(lpObj, lpTarget, lpMagic, FALSE, 0, 0, FALSE, 0, FALSE);
		}
		else
		{
			gObjUseSkill.SkillMultiHit(lpObj, lpTarget, lpMagic, iHits, 0);
		}

		if (++iCount >= iMax)
		{
			break;
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1507 Holy Sweep Enhancement (dump 1400942E0): crusader weapon, targets within distance + 1009 of the caster, 6 of them, 3 hits with 1002 else 2, 41:35
// S22 IGC.GameServer_R_dump.exe sub_1400942E0; local correction bounds viewport indices before access.
void C4thSkillTree::SkillHolySweep(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gObjUseSkill.IsCrusaderWeapon(lpObj) == false)
	{
		return;
	}

	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2;
	WORD wTargets[6];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (lpTarget->Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CalDistance(lpObj->X, lpObj->Y, lpTarget->X, lpTarget->Y) > iRange)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		wTargets[iCount] = tObjNum;
		gObjUseSkill.SkillMultiHit(lpObj, lpTarget, lpMagic, iHits, 0);

		if (++iCount >= 6)
		{
			break;
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1508 Sacred Impact Enhancement (dump 140094670): crusader weapon, the target within distance + 1009 + 1 of the caster, CheckSkillRange(target, 7,
// shape 1009 + 6) around it, 6 targets, 2 hits; C3 41:35 of 50 bytes {skill, caster, count, targets[10], hit flags[10]} with
// the picked target first
// S22 IGC.GameServer_R_dump.exe sub_140094670; local correction bounds viewport indices before access.
void C4thSkillTree::SkillSacredImpact(int aIndex, CMagicInf *lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpCenter = &gObj[aTargetIndex];

	if (gObjUseSkill.IsCrusaderWeapon(lpObj) == false)
	{
		return;
	}

	int iShape = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + 6.0f);

	if (gObjUseSkill.CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, lpCenter->X, lpCenter->Y, (int)this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009)) == false)
	{
		return;
	}

	PMSG_SKILL_TARGET_HIT_LIST pMsg{};
	WORD wCount = 1;

	PHeadSubSetBE((LPBYTE)&pMsg, 0x41, 0x35, sizeof(pMsg));
	pMsg.wSkill = lpMagic->m_Skill;
	pMsg.wIndex = aIndex;
	pMsg.wTarget[0] = aTargetIndex;

	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[tObjNum];

		if (lpTarget->Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aTargetIndex, tObjNum, 7, iShape, 0) != 1)
		{
			continue;
		}

		pMsg.wTarget[wCount] = tObjNum;
		pMsg.wHit[wCount] = 1;
		wCount++;
		gObjUseSkill.SkillMultiHit(lpObj, lpTarget, lpMagic, 2, 0);

		if (++iCount >= 6)
		{
			break;
		}
	}

	pMsg.wCount = wCount;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
	this->SkillExtraAbility(lpObj, aTargetIndex, lpMagic);
}

// 1148 Magic Arrow Enhancement by the multi-target attack (dump 140091060): the targets within 1 (2 with 1153) of the reported
// target, up to 4 (5 with 1154), 3 hits with 1002 else 2, 41:35
void C4thSkillTree::BeattackMagicArrow(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];
	int iHits = (this->GetSkillEnhanceValue(lpObj, 1148, 1002) > 0.0f) ? 3 : 2;
	int iMax = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1154) > 0.0f) ? 6 : 5;
	int iRange = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1153) > 0.0f) ? 2 : 1;
	WORD wTargets[MAX_VIEWPORT];
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CalDistance(lpTargetObj->X, lpTargetObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) >= iRange)
		{
			continue;
		}

		if (iCount + 1 >= iMax)
		{
			break;
		}

		wTargets[iCount++] = tObjNum;
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 1);
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
}

// 1149 Plasma Ball / 1158 Sword Inertia / 1211 Dark Plasma Enhancements by the multi-target attack (dump 140091440 / 140092F70 /
// 140096310): the projectile hit, 2 hits with 1002 else 1
void C4thSkillTree::BeattackProjectile(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnected(aIndex) == FALSE && gObjIsConnected(aTargetIndex) == FALSE)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER || (lpMagic->m_Skill == 1149 && lpObj->Class != CLASS_RUNEWIZARD) || (lpMagic->m_Skill == 1158 && lpObj->Class != CLASS_SLAYER))
	{
		return;
	}

	lpObj->UseMagicTime = GetTickCount();
	lpObj->UseMagicCount = 0;

	if (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f)
	{
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[aTargetIndex], lpMagic, 2, 1);
	}
	else
	{
		gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, FALSE, 1, 0, FALSE, (lpMagic->m_Skill == 1211) ? 1 : 0, FALSE, TRUE, 2);
	}
}

// 1150 Lightning Storm Enhancement (dump 140091600): the whole packet, targets within 4 of x, y, 8 of them, 4 hits with 1002
// else 3
void C4thSkillTree::BeattackLightningStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE x, BYTE y)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CalDistance(x, y, gObj[tObjNum].X, gObj[tObjNum].Y) > 4)
		{
			continue;
		}

		SkillTree4thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 1);

		if (++iCount >= 8)
		{
			break;
		}
	}

	this->SkillExtraAbility(lpObj, iFirst, lpMagic);
}

// 1092 Fire Slash Enhancement by the multi-target attack (dump 14008DBF0): Magic Gladiator, within the skill distance, not on
// a friend; 45% of the defense debuff 58 (the brand's master value, 10 s); 6 hits with 1002 else 4
void C4thSkillTree::BeattackFireSlash(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Class != CLASS_MAGUMSA || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	if (g_MapAttr.GetPvPState(lpTargetObj->MapNumber) == 1 && lpTargetObj->Type == OBJ_USER)
	{
		return;
	}

	if (gObjUseSkill.CalDistance(lpObj->X, lpObj->Y, lpTargetObj->X, lpTargetObj->Y) > MagicDamageC.GetSkillDistance(lpMagic->m_Skill) ||
		gObjUseSkill.IsFriendlyTarget(lpObj, lpTargetObj) == true)
	{
		return;
	}

	// dump 14008DCFC: the master value of the direct brand, found with gObjGetMagicSearch (with its energy check)
	float fValue = 0.0f;
	WORD wBrand = MagicDamageC.GetBrandOfSkill(lpMagic->m_Skill);

	if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(wBrand) == TRUE)
	{
		CMagicInf * lpBrand = gObjGetMagicSearch(lpObj, wBrand);

		if (lpBrand != NULL)
		{
			fValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(wBrand), lpBrand->m_Level);
		}
	}

	if (rand() % 100 < 45)
	{
		gObjAddBuffEffect(lpTargetObj, BUFFTYPE_DEFENSE_POWER_DEC, EFFECTTYPE_DECREASE_DEFENSE, (int)fValue, 0, 0, 10);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	}

	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 6 : 4;

	for (int i = 0; i < iHits; i++)
	{
		gObjAttack(lpObj, lpTargetObj, lpMagic, (iHits == 4) ? TRUE : (i == 0), 1, 0, FALSE, i, FALSE, TRUE, iHits);
	}
}

// the 4th tree skills of the multi-target attack (dump CGBeattackRecv 1405F7040): one handler per target, then the extra
// ability on it
bool C4thSkillTree::BeattackSkill(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		// the logs of the dump handlers (14008BA7A / 14008E3C4 / 14008E50x)
		if (lpMagic->m_Skill == 1081 || lpMagic->m_Skill == 1078 || lpMagic->m_Skill == 1088)
		{
			g_Log.Add("[InvalidTargetIndex][%s] Index :%d , AccountID : %s", (lpMagic->m_Skill == 1081) ? "EnhancedTripleShot_4th" :
				((lpMagic->m_Skill == 1078) ? "EnhancedEvilSpirit_4th" : "EnhancedMagumsaEvilSpirit_4th"), aIndex, lpObj->AccountID);
			return true;
		}

		return false;
	}

	switch (lpMagic->m_Skill)
	{
		case 1148: this->BeattackMagicArrow(aIndex, lpMagic, aTargetIndex); break;
		case 1149: case 1158: case 1211: this->BeattackProjectile(aIndex, lpMagic, aTargetIndex); break;
		case 1078: case 1088:	// Evil Spirit Enhancements (dump 14008E380 / 14008E4C0): 2 hits with 1002 else 1
			gObjUseSkill.SkillMultiHit(lpObj, &gObj[aTargetIndex], lpMagic, (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 2 : 1, 0);
			break;
		case 1081:	// Triple Shot Enhancement (dump 14008BA50): 2 hits with 1002 else 1, the magic sent with the first
			if (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f)
			{
				for (int i = 0; i < 2; i++)
				{
					gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, i == 0, 0, 0, FALSE, i, FALSE, TRUE, 2);
				}
			}
			else
			{
				gObjAttack(lpObj, &gObj[aTargetIndex], lpMagic, TRUE, 0, 0, FALSE, 0, FALSE);
			}
			break;
		case 1092: this->BeattackFireSlash(aIndex, lpMagic, aTargetIndex); break;
		default: return false;
	}

	this->SkillExtraAbility(lpObj, aTargetIndex, lpMagic);
	return true;
}

bool C4thSkillTree::RunningSkill(int aIndex, int aTargetIndex, CMagicInf * lpMagic, BOOL bCombo, BYTE x, BYTE y, BYTE TargetPos, BYTE dir)
{
	if (lpMagic == NULL || MagicDamageC.GetSkillUseType(lpMagic->m_Skill) != 8)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	switch (lpMagic->m_Skill)
	{
		case 1069: this->SkillAngerBlow(aIndex, lpMagic, aTargetIndex, bCombo); return true;
		case 1071: this->SkillDeathStab(aIndex, lpMagic, aTargetIndex, bCombo); return true;
		case 1072: this->SkillFireBlow(aIndex, lpMagic, aTargetIndex, bCombo); return true;
		case 1075: this->SkillMeteorStrike(aIndex, lpMagic, aTargetIndex); return true;
		case 1076: this->SkillMeteorStorm(aIndex, lpMagic, aTargetIndex); return true;
		case 1078: case 1088: case 1092: return true;
		case 1083: this->SkillMultiShot(aIndex, lpMagic, TargetPos, aTargetIndex); return true;
		case 1085: this->SkillFocusShot(aIndex, lpMagic, aTargetIndex); return true;
		case 1087: this->SkillGiganticStorm(aIndex, lpMagic, x, y, aTargetIndex); return true;
		case 1089: this->SkillDarkBlast(aIndex, lpMagic, aTargetIndex); return true;
		case 1094: this->SkillBlood(aIndex, lpMagic, aTargetIndex, dir, false); return true;
		case 1095: this->SkillBlood(aIndex, lpMagic, aTargetIndex, 0xFF, true); return true;
		case 1096: this->SkillFireBurst(aIndex, lpMagic, aTargetIndex); return true;
		case 1098: this->SkillChaoticDiseier(aIndex, lpMagic, TargetPos, aTargetIndex); return true;
		case 1099:	// Wind Soul (dump 14008E830): circle of 1009 + 2 around the target, 4 hits with 1002 else 3, 9 targets
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + 2.0f),
				(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3, 9);
			return true;
		case 1102: case 1105:	// Fire / Aqua Beast (dump 14008F0F0): circle of 1009 + 1 around the target, 4 hits with 1002 else 3, 5 targets
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aTargetIndex, (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + 1.0f),
				(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3, 5);
			return true;
		case 1103: this->SkillLightningShock(aIndex, lpMagic, aTargetIndex); return true;
		case 1111: this->SkillDragonRoar(aIndex, lpMagic, x, y, aTargetIndex); return true;
		case 1113: gObjUseSkill.SkillDarkSide(aIndex, aTargetIndex, lpMagic); return true;	// dump 14008FAB0
		case 1117:	// Magic Pin (dump 1400906F0)
			if (ObjectMaxRange(aTargetIndex) == true)
			{
				this->SkillBarrageOneTarget(aIndex, lpMagic, aTargetIndex, FALSE);
				GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			}
			return true;
		case 1118: this->SkillBreche(aIndex, lpMagic, aTargetIndex); return true;
		case 1125: case 1126: case 1127: case 1129: case 1130: case 1131: case 1133: case 1134: case 1135:
		case 1196: case 1197: case 1198:	// dump 1400899FF: 1199..1201 are the radius enhancements (not cast), the table returns false
			this->SkillDebuffExplosion(aIndex, lpMagic, aTargetIndex); return true;
		case 1147: this->SkillSpiritHook(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 1148: case 1149: case 1150: case 1158: case 1211: this->SkillProjectileSend(aIndex, lpMagic, x, y, dir); return true;
		case 1155: this->SkillDeathside(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 1159: this->SkillBatFlock(aIndex, lpMagic, TargetPos, aTargetIndex); return true;
		case 1160: this->SkillPierceAttack(aIndex, lpMagic, aTargetIndex); return true;
		case 1202: this->SkillDestructionStrike(aIndex, lpMagic, x, y, aTargetIndex, bCombo); return true;
		case 1203: this->SkillSwordBlow(aIndex, lpMagic, aTargetIndex, bCombo); return true;
		case 1204: gObjUseSkill.SkillSolidProtection(aIndex, lpMagic); return true;	// dump 1400973C0
		case 1212: this->SkillIceBlast(aIndex, lpMagic, x, y, aTargetIndex); return true;
		case 1213: this->SkillBurstingFlare(aIndex, lpMagic, aTargetIndex); return true;
		case 1226: this->SkillHealing(aIndex, lpMagic, aTargetIndex); return true;
		case 1227: this->SkillPartyHealing(aIndex, lpMagic, aTargetIndex); return true;
		case 1228: this->SkillGreaterBuff(aIndex, lpMagic, aTargetIndex, false); return true;
		case 1229: this->SkillGreaterBuff(aIndex, lpMagic, aTargetIndex, true); return true;
		case 1230: this->SkillBless(aIndex, lpMagic, aTargetIndex); return true;
		case 1235: gObjUseSkill.SkillOversting(aIndex, lpMagic, aTargetIndex); return true;	// dump 14059BAF0
		case 1236: this->SkillWildBreath(aIndex, lpMagic, aTargetIndex); return true;
		case 1237: this->SkillAngelHomunculus(aIndex, lpMagic, TargetPos, aTargetIndex); return true;
		case 1238: this->SkillIgnitionBomber(aIndex, lpMagic, aTargetIndex); return true;
		case 1239:	// Countless Weapon (dump 140093C20): around the caster within distance + 1009, 1012 + 8 targets, 4 hits with 1002 else 3
			GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex,
				(int)(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill)),
				(int)(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1012) + 8.0f),
				(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3);
			return true;
		case 1240:	// Spirit Blast (dump 14008ED30): around the caster within 1009 + 6, 1012 + 8 targets, 3 hits with 1002 else 2
			GSProtocol.GCMagicAttackNumberSend(&gObj[aIndex], lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex, (int)(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1009) + 6.0f),
				(int)(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1012) + 8.0f),
				(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2);
			return true;
		case 1504:	// Runic Spear (dump 1400917D0): around the target within 1009 + 7, 1012 + 6 targets, 3 hits with 1002 else 2
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aTargetIndex, (int)(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1009) + 7.0f),
				(int)(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1012) + 6.0f),
				(this->GetSkillEnhanceValue(&gObj[aIndex], lpMagic->m_Skill, 1002) > 0.0f) ? 3 : 2);
			return true;
		case 1505: this->SkillRunePhrase(aIndex, lpMagic, aTargetIndex); return true;
		case 1506: this->SkillDivineFall(aIndex, lpMagic, x, y, aTargetIndex); return true;
		case 1507: this->SkillHolySweep(aIndex, lpMagic, aTargetIndex); return true;
		case 1508: this->SkillSacredImpact(aIndex, lpMagic, aTargetIndex); return true;
		case 1119:	// Shining Peak (dump 140090970): circle of the skill distance around the caster, 5 hits with 1003 else 3, 8 targets
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillCircleAttack(aIndex, lpMagic, aTargetIndex, aIndex, MagicDamageC.GetSkillDistance(lpMagic->m_Skill),
				(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) > 0.0f) ? 5 : 3, 8);
			return true;
	}

	return false;
}

// ---------------------------------------------------------------------------------------------------------------------------
// magic circles (dump 1400893F0..140095E10): the type 3 node of a tree line (1024 poison, 1025 chilling, 1026 bleeding) gives
// the active skills of that line a chance to summon a circle (monster 851 / 853 / 852) that debuffs the monsters around it;
// SkillSettings.ini [Debuffs]
// ---------------------------------------------------------------------------------------------------------------------------

// the circle node (1024 / 1025 / 1026) of the line of iSkill, 0 = none
int C4thSkillTree::GetMagicCircleSkill(LPOBJ lpObj, int iSkill)
{
	// dump 1400893F0: the skill must be a UseType 8 tree skill of the caster (140087400)
	if (lpObj->Type != OBJ_USER || this->IsTreeSkill(iSkill) == false || MagicDamageC.GetSkillUseType(iSkill) != 8)
	{
		return 0;
	}

	SKILLTREE4TH_DATA * lpSkillData = NULL;

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		if (lpObj->Magic[n].IsMagic() == TRUE && lpObj->Magic[n].m_Skill == iSkill)
		{
			lpSkillData = this->GetTree(lpObj->Class, lpObj->Magic[n].m_i4thGroup, iSkill);
			break;
		}
	}

	if (lpSkillData == NULL || lpSkillData->iType != 1)
	{
		return 0;
	}

	for (int n = 0; n < lpObj->m_iMagicSize; n++)
	{
		CMagicInf * lpMagic = &lpObj->Magic[n];

		if (lpMagic->IsMagic() == FALSE || this->IsTreeSkill(lpMagic->m_Skill) == false)
		{
			continue;
		}

		SKILLTREE4TH_DATA * lpData = this->GetTree(lpObj->Class, lpMagic->m_i4thGroup, lpMagic->m_Skill);

		if (lpData != NULL && lpData->iGroup == lpSkillData->iGroup && lpData->iType == 3)
		{
			return lpData->iIndex;
		}
	}

	return 0;
}

// dump 1400893F0 / 140089540 / 140089620 / 140089700: after a hit on a monster, the circle of the skill's line with
// 1046 + 1024 + 1062 (poison), 1047 + 1025 + 1063 (chilling), 1048 + 1026 + 1064 (bleeding) %, at most 100
void C4thSkillTree::MagicCircleAttack(LPOBJ lpObj, LPOBJ lpTargetObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER || lpTargetObj->Type == OBJ_USER)
	{
		return;
	}

	int iCircle = this->GetMagicCircleSkill(lpObj, iSkill);

	if (iCircle < 1024 || iCircle > 1026)
	{
		return;
	}

	static const int s_Rate[3][3] = { { 1046, 1024, 1062 }, { 1047, 1025, 1063 }, { 1048, 1026, 1064 } };
	int iType = iCircle - 1024;
	float fRate = this->GetSkillEnhanceValue(lpObj, iSkill, s_Rate[iType][0]) + this->GetSkillEnhanceValue(lpObj, iSkill, s_Rate[iType][1]) +
		this->GetSkillEnhanceValue(lpObj, iSkill, s_Rate[iType][2]);

	if (fRate > 100.0f)
	{
		fRate = 100.0f;
	}

	if (fRate > (float)(rand() % 100))
	{
		this->SkillMagicCircle(lpObj, iSkill, iType);
	}
}

// C4thSkillTree::SkillMagicCircle_Poison / _Ice / _Bleed (dump 1400949A0 / 140095080 / 140094D10, one body apart from the class,
// the duration enhance and the names): every 20 s at most, one circle at a time, not in a safe zone; the circle (class 851 /
// 853 / 852) is placed after gObjSetMonster, so the fail log shows the empty slot position as the dump does. It lasts the circle
// duration + 1032 / 1033 / 1034 seconds, as a field (m_Attribute 65) without regen, damage nor spawn position
void C4thSkillTree::SkillMagicCircle(LPOBJ lpObj, int iSkill, int iType)
{
	static const int s_Class[3] = { 851, 853, 852 };
	static const int s_Duration[3] = { 1032, 1033, 1034 };
	static const char * s_Name[3] = { "Poison", "Ice", "Bleed" };

	if (GetTickCount64() - lpObj->m_PlayerData->m_dwMagicCircleTime < 20000 || ObjectMaxRange(lpObj->m_PlayerData->m_iMagicCircleIndex) == true)
	{
		return;
	}

	BYTE btAttr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);

	if ((btAttr & 1) != 0)
	{
		return;
	}

	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(s_Class[iType]);	// 140094A4C

	if (lpAttr == NULL)
	{
		return;
	}

	int iIndex = gObjAddCallMon();

	if (iIndex < 0)
	{
		return;
	}

	LPOBJ lpCircle = &gObj[iIndex];

	if (gObjSetMonster(iIndex, lpAttr->m_Index) == FALSE)
	{
		g_Log.Add("[4thSkillTree][%s][%s][SkillMagicCircle_%s] Use Fail!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]",
			lpObj->AccountID, lpObj->Name, s_Name[iType], s_Class[iType], iIndex, lpCircle->MapNumber, lpCircle->X, lpCircle->Y);
		gObjDel(iIndex);
		return;
	}

	int iDuration = (iType == 0) ? gObjUseSkill.m_SkillData.PoisonDebuffCircleDuration : ((iType == 1) ? gObjUseSkill.m_SkillData.FreezeDebuffCircleDuration :
		gObjUseSkill.m_SkillData.BleedingDebuffCircleDuration);

	lpCircle->X = lpObj->X;
	lpCircle->Y = lpObj->Y;
	lpCircle->MTX = lpObj->X;
	lpCircle->MTY = lpObj->Y;
	lpCircle->TX = lpObj->X;
	lpCircle->TY = lpObj->Y;
	lpCircle->StartX = (BYTE)lpObj->X;
	lpCircle->StartY = (BYTE)lpObj->Y;
	lpCircle->MapNumber = lpObj->MapNumber;
	lpCircle->m_bGMSummon = false;
	lpCircle->m_PosNum = -1;
	lpCircle->m_iSkillSummonOwner = lpObj->m_Index;
	lpCircle->Level = 1;
	lpCircle->m_iSkillSummonDuration = (int)(this->GetSkillEnhanceValue(lpObj, iSkill, s_Duration[iType]) + (float)iDuration);
	lpCircle->m_MagicDamageMin = 0;
	lpCircle->m_MagicDamageMax = 0;
	lpCircle->m_Attribute = 65;
	lpCircle->MaxRegenTime = 0;
	lpCircle->Dir = rand() % 8;
	lpCircle->m_dwSkillSummonTime = GetTickCount64();

	lpObj->m_PlayerData->m_dwMagicCircleTime = GetTickCount64();
	lpObj->m_PlayerData->m_iMagicCircleSkill = iSkill;
	lpObj->m_PlayerData->m_iMagicCircleIndex = iIndex;

	g_Log.Add("[4thSkillTree][%s][%s][SkillMagicCircle_%s] Use Success!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]",
		lpObj->AccountID, lpObj->Name, s_Name[iType], s_Class[iType], iIndex, lpCircle->MapNumber, lpCircle->X, lpCircle->Y);
}

bool C4thSkillTree::IsMagicCircle(LPOBJ lpObj)
{
	return lpObj->Type == OBJ_MONSTER && lpObj->Class >= 851 && lpObj->Class <= 853;
}

// dump 14069FD60: the owner may summon again when its circle goes away
void C4thSkillTree::MagicCircleDelete(LPOBJ lpCircle)
{
	if (this->IsMagicCircle(lpCircle) == false || ObjectMaxRange(lpCircle->m_iSkillSummonOwner) == false)
	{
		return;
	}

	LPOBJ lpOwner = &gObj[lpCircle->m_iSkillSummonOwner];

	if (lpOwner->Type == OBJ_USER && lpOwner->m_PlayerData->m_iMagicCircleIndex == lpCircle->m_Index)
	{
		lpOwner->m_PlayerData->m_iMagicCircleIndex = -1;
		lpOwner->m_PlayerData->m_dwMagicCircleTime = 0;
		lpOwner->m_PlayerData->m_iMagicCircleSkill = 0;
	}

	lpCircle->m_iSkillSummonOwner = -1;
}

// every second (dump 140683D70): the circle goes away after its duration, else it debuffs the monsters around it
// (dump 1400953F0 poison, 140095920 bleeding, 140095E10 chilling)
void C4thSkillTree::MagicCircleProcess(LPOBJ lpCircle)
{
	if (this->IsMagicCircle(lpCircle) == false || lpCircle->Live == FALSE)
	{
		return;
	}

	if (GetTickCount64() - lpCircle->m_dwSkillSummonTime > (ULONGLONG)(1000 * lpCircle->m_iSkillSummonDuration) ||
		ObjectMaxRange(lpCircle->m_iSkillSummonOwner) == false)
	{
		g_Log.Add("[4thSkillTree][SkillMagicCircle] FieldClass : [%d], FieldIndex : [%d], Map[%d], X[%d], Y[%d]", lpCircle->Class, lpCircle->m_Index,
			lpCircle->MapNumber, lpCircle->X, lpCircle->Y);
		this->MagicCircleDelete(lpCircle);
		gObjDel(lpCircle->m_Index);
		return;
	}

	LPOBJ lpObj = &gObj[lpCircle->m_iSkillSummonOwner];

	if (gObjIsConnected(lpObj->m_Index) == FALSE || lpObj->Type != OBJ_USER)
	{
		return;
	}

	int iSkill = lpObj->m_PlayerData->m_iMagicCircleSkill;

	if (this->IsTreeSkill(iSkill) == false)
	{
		return;
	}

	SkillConfig * lpConfig = &gObjUseSkill.m_SkillData;
	int iType = (lpCircle->Class == 851) ? 0 : ((lpCircle->Class == 852) ? 1 : 2);	// poison, bleeding, chilling
	int iRate;
	int iMax1;
	int iMax2;
	int iRange;
	int iDuration;

	#define E(e) this->GetSkillEnhanceValue(lpObj, iSkill, e)

	if (iType == 0)
	{
		iRate = (int)(E(1184) + ((float)lpConfig->PoisonDebuffApplyBaseSuccessRate + E(1178)));
		iMax1 = (int)(E(1190) + ((float)lpConfig->PoisonDebuffMaxTargetCount + E(1166)));
		iMax2 = (int)(E(1190) + ((float)lpConfig->UpgradePoisonDebuffMaxTargetCount + E(1169)));
		iRange = (int)((float)lpConfig->PoisonDebuffCircleRange + E(1172));
		iDuration = lpConfig->PoisonDebuffDuration;
	}
	else if (iType == 1)
	{
		iRate = (int)(E(1186) + ((float)lpConfig->BleedingDebuffApplyBaseSuccessRate + E(1180)));
		iMax1 = (int)(E(1192) + ((float)lpConfig->BleedingDebuffMaxTargetCount + E(1168)));
		iMax2 = (int)(E(1192) + ((float)lpConfig->UpgradeBleedingDebuffMaxTargetCount + E(1171)));
		iRange = (int)((float)lpConfig->BleedingDebuffCircleRange + E(1174));
		iDuration = lpConfig->BleedingDebuffDuration;
	}
	else
	{
		iRate = (int)(E(1188) + ((float)lpConfig->FreezeDebuffApplyBaseSuccessRate + E(1182)));
		iMax1 = (int)(E(1191) + ((float)lpConfig->FreezeDebuffMaxTargetCount + E(1167)));
		iMax2 = (int)(E(1191) + ((float)lpConfig->UpgradeFreezeDebuffMaxTargetCount + E(1170)));
		iRange = (int)((float)lpConfig->FreezeDebuffCircleRange + E(1176));
		iDuration = lpConfig->FreezeDebuffDuration;
	}

	static const int s_Debuff1[3] = { BUFFTYPE_POISONING, BUFFTYPE_BLEEDING_275, BUFFTYPE_CHILLING };
	static const int s_Debuff2[3] = { BUFFTYPE_DEADLY_POISON, BUFFTYPE_HEMORRHAGE_279, BUFFTYPE_FREEZING };

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpCircle->VpPlayer2[n].state == 0 || ObjectMaxRange(lpCircle->VpPlayer2[n].number) == false || lpCircle->VpPlayer2[n].number == lpObj->m_Index)
		{
			continue;
		}

		LPOBJ lpTargetObj = &gObj[lpCircle->VpPlayer2[n].number];

		if (lpTargetObj->Live == FALSE || lpTargetObj->Type != OBJ_MONSTER || gObjCalDistance(lpCircle, lpTargetObj) > iRange ||
			gObjIsFieldSkillTarget(lpTargetObj) == FALSE)	// dump 14009567B (the filter has the trap check)
		{
			continue;
		}

		bool bFirst = gObjCheckUsedBuffEffect(lpTargetObj, s_Debuff1[iType]) == TRUE;
		bool bSecond = gObjCheckUsedBuffEffect(lpTargetObj, s_Debuff2[iType]) == TRUE;

		if (bSecond == true)
		{
			continue;
		}

		int iChance = iRate - lpTargetObj->m_wDebuffApplyRes;

		if (iChance < 0)
		{
			iChance = 0;
		}

		if (iChance > 10000)
		{
			iChance = 10000;
		}

		if (1 + rand() % 10000 > iChance)
		{
			continue;
		}

		if (bFirst == true)
		{
			if (iMax2 <= 0)
			{
				continue;
			}

			gObjRemoveBuffEffect(lpTargetObj, s_Debuff1[iType]);
			lpTargetObj->lpAttackObj = lpObj;

			if (iType == 0)
			{
				int iDamage = (int)((float)(int)((E(1036) + (float)lpConfig->PoisonDebuffBaseDamage + E(1058)) * 2.0f) +
					g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_POISON_DAMAGE));

				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_DEADLY_POISON, EFFECTTYPE_GIVE_DMG_TICK, iDamage, 0, 0, iDuration);
			}
			else if (iType == 1)
			{
				int iDamage = (int)((float)(int)(E(1060) * 2.0f + E(1038)) + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXCESSIVE_BLEEDING_DAMAGE));

				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_HEMORRHAGE_279, 0, iDamage, 0, 0, iDuration);
			}
			else
			{
				int iRate2 = (int)(E(1059) + E(1037));

				// dump 140096266 (r8b = 0x69): effect 105 adds the value to the monster attack delay; the former 0x4F lowered
				// m_AttackSpeed, which for a monster is that delay, so freezing made it attack faster
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FREEZING, EFFECTTYPE_FREEZING_ATTACK_DELAY,
					lpConfig->FreezeDebuffBaseReduceAttackSpeed + lpConfig->FreezeDebuffBaseReduceAttackSpeed * iRate2 / 100, 0, 0, iDuration);
			}

			iMax2--;
		}
		else
		{
			if (iMax1 <= 0)
			{
				continue;
			}

			lpTargetObj->lpAttackObj = lpObj;

			if (iType == 0)
			{
				int iDamage = (int)((float)(int)(E(1050) + (E(1028) + (float)lpConfig->PoisonDebuffBaseDamage)) +
					g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_DEADLY_POISON_DAMAGE));

				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_POISONING, EFFECTTYPE_GIVE_DMG_TICK, iDamage, 0, 0, iDuration);
			}
			else if (iType == 1)
			{
				int iDamage = (int)((float)(int)(E(1052) + E(1030)) + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_BLEEDING_DAMAGE));

				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_BLEEDING_275, 0, iDamage, 0, 0, iDuration);
			}
			else
			{
				// dump 14009616B (r8b = 0x6A): effect 106, a flat defense loss in GetTargetDefense (not the defense rate)
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_CHILLING, EFFECTTYPE_CHILLING_DEFENSE_DOWN,
					(int)(E(1051) + (E(1029) + (float)lpConfig->FreezeDebuffBaseReduceDefense)), 0, 0, iDuration);
			}

			iMax1--;
		}
	}

	#undef E
}

// S22 IGC.GameServer_R_dump.exe sub_14028EE30: 5th-tree splash uses DWORD input/product, promoted after division.
// Local SDK extraction retains its distinct int32 contract; invalid viewport indices are rejected before binding.
void C4thSkillTree::SkillSplashDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int iSkill, int iDamage, float fSplash)
{
	if (lpObj == NULL || lpTargetObj == NULL || fSplash <= 0.0f)
	{
		return;
	}

	int iSplash = iDamage * gObjUseSkill.m_SkillData.SplashDamage4thTreePercent / 100;

	if (iSplash <= 0)
	{
		return;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int iTargetIndex = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(iTargetIndex) == FALSE)
		{
			continue;
		}

		LPOBJ lpSplash = &gObj[iTargetIndex];

		if (lpSplash->Live == FALSE || iTargetIndex == lpTargetObj->m_Index || gObjUseSkill.IsAreaSkillTarget(lpObj, iSkill, lpTargetObj->m_Index, iTargetIndex) == false || gObjCalDistance(lpTargetObj, lpSplash) > 2)
		{
			continue;
		}

		gObjAttack(lpObj, lpSplash, NULL, FALSE, 0, iSplash, FALSE, 0, FALSE);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1400897E0: signed64 damage/product/result for 4th-tree splash.
// The SDK supplies the recovered enhancement value through fSplash instead of repeating its lookup here.
void C4thSkillTree::SkillSplashDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int iSkill, INT64 iDamage, float fSplash)
{
	if (lpObj == NULL || lpTargetObj == NULL || fSplash <= 0.0f)
	{
		return;
	}

	INT64 iSplash = iDamage * gObjUseSkill.m_SkillData.SplashDamage4thTreePercent / 100;

	if (iSplash <= 0)
	{
		return;
	}

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int iTargetIndex = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(iTargetIndex) == FALSE)
		{
			continue;
		}

		LPOBJ lpSplash = &gObj[iTargetIndex];

		if (lpSplash->Live == FALSE || iTargetIndex == lpTargetObj->m_Index || gObjUseSkill.IsAreaSkillTarget(lpObj, iSkill, lpTargetObj->m_Index, iTargetIndex) == false || gObjCalDistance(lpTargetObj, lpSplash) > 2)
		{
			continue;
		}

		gObjAttack(lpObj, lpSplash, NULL, FALSE, 0, iSplash, FALSE, 0, FALSE);
	}
}
