//////////////////////////////////////////////////////////////////////
// SetItemOption.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-05-09
// ------------------------------
// GS-N 0.99.60T 0x004E3170
//	GS-N	1.00.18	JPN	0x0050BB90	-	Completed

#include "stdafx.h"
#include "SetItemOption.h"
#include "ItemDropControl.h"
#include "TLog.h"
#include "LargeRand.h"
#include "LuckyItemManager.h"
#include "user.h"
#include "FormulaData.h"
#include "LegendaryItem.h"

CSetItemOption gSetItemOption;


CSetItemOption::CSetItemOption()
{
	return;
}

CSetItemOption::~CSetItemOption()
{
	return;
}

BOOL CSetItemOption::LoadTypeInfo(char* filename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file (%s)", filename, res.description());
		return FALSE;
	}

	memset(this->m_SetItemTypeInfo, -1, sizeof(this->m_SetItemTypeInfo) );
	memset(&this->m_SetItemDropInfo, 0, sizeof(this->m_SetItemDropInfo) );
	
	for (int i=0; i<MAX_ITEMS; i++)
	{
		this->m_SetItemTypeInfo[i].IsLoad = FALSE;
	}

	for (int i=0; i<MAX_TYPE_ITEMS; i++)
	{
		this->m_SetItemDropInfo.IsItemFound[i] = FALSE;
	}

	pugi::xml_node main = file.child("SetItemType");
	pugi::xml_node droprate = main.child("DropRate");

	for (pugi::xml_node section = droprate.child("Section"); section; section = section.next_sibling())
	{
		int SectionIdx = section.attribute("Index").as_int();
		this->m_SetItemDropInfo.dwSectionDropRate[SectionIdx] = section.attribute("DropRate").as_int();
		this->m_SetItemDropInfo.TotalDropRate += this->m_SetItemDropInfo.dwSectionDropRate[SectionIdx];
	}

	for (pugi::xml_node section = main.child("Section"); section; section = section.next_sibling())
	{
		int SectionIdx = section.attribute("Index").as_int();

		for (pugi::xml_node item = section.child("Item"); item; item = item.next_sibling())
		{
			int ItemIdx = item.attribute("Index").as_int();
			LPSETITEM_TYPEINFO pointer = &this->m_SetItemTypeInfo[ITEMGET(SectionIdx, ItemIdx)];

			pointer->OptionIndex[0] = item.attribute("TierI").as_int();
			pointer->OptionIndex[1] = item.attribute("TierII").as_int();
			pointer->OptionIndex[2] = item.attribute("TierIII").as_int();
			pointer->OptionIndex[3] = item.attribute("TierIV").as_int();
			pointer->ChaosMixLevel[0] = item.attribute("MixLevelA").as_int();
			pointer->ChaosMixLevel[1] = item.attribute("MixLevelB").as_int();

			pointer->IsLoad = TRUE;
			this->m_SetItemDropInfo.IsItemFound[SectionIdx] = TRUE;
		}

		if (this->m_SetItemDropInfo.IsItemFound[SectionIdx] == FALSE)
		{
			this->m_SetItemDropInfo.TotalDropRate -= this->m_SetItemDropInfo.dwSectionDropRate[SectionIdx];
			this->m_SetItemDropInfo.dwSectionDropRate[SectionIdx] = 0;
		}
	}

	return TRUE;
}

BOOL CSetItemOption::LoadOptionInfo(LPSTR filename)
{
	char szTemp[128];
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file (%s)", filename, res.description());
		return FALSE;
	}

	memset(&this->m_SetItemOptionInfo, 0, sizeof(this->m_SetItemOptionInfo));

	for (int i=0;i<MAX_SETITEM_OPTION;i++)
	{
		memset(&this->m_SetItemOptionInfo[i].SetOptionTable[0], -1, sizeof(this->m_SetItemOptionInfo[0].SetOptionTable) );
		memset(&this->m_SetItemOptionInfo[i].SetExPOptionTable, -1, sizeof(this->m_SetItemOptionInfo[0].SetExPOptionTable) );
		memset(&this->m_SetItemOptionInfo[i].SetFullOtionTable[0], -1, sizeof(this->m_SetItemOptionInfo[0].SetFullOtionTable) );
		memset(&this->m_SetItemOptionInfo[i].SetLegendaryOptionTable[0], -1, sizeof(this->m_SetItemOptionInfo[0].SetLegendaryOptionTable) );
	}

	pugi::xml_node main = file.child("SetItemOption");

	for (pugi::xml_node setitem = main.child("SetItem"); setitem; setitem = setitem.next_sibling())
	{
		int number = setitem.attribute("Index").as_int();
		LPSETITEM_OPTIONINFO p = &this->m_SetItemOptionInfo[number];

		strcpy(p->Name, setitem.attribute("Name").as_string());

		for (int i=0;i<OPTION_TABLE_SIZE;i++)
		{
			sprintf(szTemp, "OptIdx1_%d", i+1);
			p->SetOptionTable[i][0] = setitem.attribute(szTemp).as_int();

			sprintf(szTemp, "OptVal1_%d", i+1);
			p->SetOptionTableValue[i][0] = setitem.attribute(szTemp).as_int();

			sprintf(szTemp, "OptIdx2_%d", i+1);
			p->SetOptionTable[i][1] = setitem.attribute(szTemp).as_int();
				
			sprintf(szTemp, "OptVal2_%d", i+1);
			p->SetOptionTableValue[i][1] = setitem.attribute(szTemp).as_int();

			if ( (p->SetOptionTable[i][0] != -1) || (p->SetOptionTable[i][1] != -1) )
			{
				p->SetOptionCount++;
			}
		}
			
		// Special Set Item Options

		for (int i=0;i<SPECIAL_OPTION_TABLE_SIZE;i++)
		{
			sprintf(szTemp, "SpecialOptIdx%d", i+1);
			p->SetExPOptionTable[i] = setitem.attribute(szTemp).as_int();

			sprintf(szTemp, "SpecialOptVal%d", i+1);
			p->SetExPOptionTableValue[i] = setitem.attribute(szTemp).as_int();

			if ( p->SetExPOptionTable[i] != -1)
			{
				p->SetOptionCount ++;
			}
		}
			
		// Full Type Set Item

		for (int i=0;i<FULL_OPTION_TABLE_SIZE;i++)
		{
			sprintf(szTemp, "FullOptIdx%d", i+1);
			p->SetFullOtionTable[i] = setitem.attribute(szTemp).as_int();

			sprintf(szTemp, "FullOptVal%d", i+1);
			p->SetFullOtionTableValue[i] = setitem.attribute(szTemp).as_int();
		}

		for (int i=0;i<LEGENDARY_OPTION_TABLE_SIZE;i++)
		{
			sprintf(szTemp, "LegendaryOptIdx%d", i+1);
			p->SetLegendaryOptionTable[i] = setitem.attribute(szTemp).as_int(-1);

			sprintf(szTemp, "LegendaryOptVal%d", i+1);
			p->SetLegendaryOptionTableValue[i] = setitem.attribute(szTemp).as_int(0);
		}

		// Save Character Class Disponibility

		// S22: 16 class columns
		for (int iClass = 0; iClass < MAX_TYPE_PLAYER; iClass++)
		{
			p->RequireClass[iClass] = setitem.attribute(GetCharacterClassName(iClass, false)).as_int();
		}
			
		// Active SetItem
		p->IsLoad=TRUE;
	}

	return TRUE;
}

int CSetItemOption::IsSetItem(int itemnum)	
{
	if (itemnum<0 || itemnum > MAX_ITEMS-1)
	{
		g_Log.Add("IsSetItem Check error: (itemnum:%d)", itemnum);
		return 0;
	}
	return this->m_SetItemTypeInfo[itemnum].IsLoad ;
}


int CSetItemOption::GetOptionTableIndex(int itemnum, int setoption)	
{
	if (itemnum<0 || itemnum > MAX_ITEMS-1)
	{
		g_Log.Add("GetOptionTableIndex Check error: (itemnum:%d)", itemnum);
		return -1;
	}

	if (setoption != 1 && setoption != 2 && setoption != 0x10 && setoption != 0x20)	// S22: 4 tiers (dump 140636E00)
	{
		g_Log.Add("GetOptionTableIndex setoption Check error: (itemnum:%d)", itemnum);
		return -1;
	}

	if (this->m_SetItemTypeInfo[itemnum].IsLoad == FALSE)
	{
		return -1;
	}

	if (setoption == 0x10)
	{
		return this->m_SetItemTypeInfo[itemnum].OptionIndex[2];
	}

	else if (setoption == 0x20)
	{
		return this->m_SetItemTypeInfo[itemnum].OptionIndex[3];
	}

	return this->m_SetItemTypeInfo[itemnum].OptionIndex[setoption-1];
}


char * CSetItemOption::GetSetOptionName(int optionindex)
{
	if ( optionindex < 0 || optionindex > MAX_SETITEM_OPTION-1)
	{
		g_Log.Add("GetSetOptionName Check error: (itemnum:%d)", optionindex);
		return "";
	}
	if (this->m_SetItemOptionInfo[optionindex].IsLoad   ==0)
	{
		return "";
	}
	return &this->m_SetItemOptionInfo[optionindex].Name[0];
}



	
LPSTR CSetItemOption::GetSetOptionName(int itemnum, int settype)
{
	int optionindex;

	if (itemnum<0 || itemnum > MAX_ITEMS-1)
	{
		g_Log.Add("GetSetOptionName Check error: (itemnum:%d)", itemnum);
		return "";
	}

	if (this->m_SetItemTypeInfo[itemnum].IsLoad == FALSE)
	{
		return "";
	}
	
	optionindex= this->m_SetItemTypeInfo[itemnum].OptionIndex[settype-1];
	
	if (optionindex<0 || optionindex > MAX_SETITEM_OPTION-1)
	{	
		g_Log.Add("GetSetOptionName Check error: (itemnum:%d)", optionindex);
		return "";
	}

	if (this->m_SetItemOptionInfo[optionindex].IsLoad  == 0)
	{
		return "";
	}

	return &this->m_SetItemOptionInfo[optionindex].Name[0];
}

// dump 140637040: option ids > 183 need the class, ids are stored - 160, ids 280..311 take the value from FormulaData.xml
// SetOption (the value is the formula id)
int CSetItemOption::GetSetOption(int aIndex, int optionindex, int optablenum, int& op1, int& op2, int& opvalue1,int& opvalue2, int Class, int ChangeUp)
{
	opvalue1=0;
	opvalue2=0;

	if (optionindex <0 || optionindex > MAX_SETITEM_OPTION-1)
	{
		g_Log.Add("GetSetOption Check error: (itemnum:%d)", optionindex);
		return 0;
	}

	if (this->m_SetItemOptionInfo[optionindex].IsLoad==0)
	{
		return 0;
	}

	if (optablenum >= this->m_SetItemOptionInfo[optionindex].SetOptionCount)
	{
		return 0;
	}

	BOOL isRequireClass = this->IsRequireClass(optionindex, Class, ChangeUp);
	LPSETITEM_OPTIONINFO lpInfo = &this->m_SetItemOptionInfo[optionindex];

	if (optablenum < OPTION_TABLE_SIZE)
	{
		this->MakeOption(aIndex, optionindex, isRequireClass, lpInfo->SetOptionTable[optablenum][0], lpInfo->SetOptionTableValue[optablenum][0], op1, opvalue1, false);
		this->MakeOption(aIndex, optionindex, isRequireClass, lpInfo->SetOptionTable[optablenum][1], lpInfo->SetOptionTableValue[optablenum][1], op2, opvalue2, false);
	}
	else
	{
		this->MakeOption(aIndex, optionindex, isRequireClass, lpInfo->SetExPOptionTable[optablenum-OPTION_TABLE_SIZE], lpInfo->SetExPOptionTableValue[optablenum-OPTION_TABLE_SIZE], op1, opvalue1, false);
		op2 = -1;
	}

	return 1;
}

int CSetItemOption::GetMaxSetOptionCount(int optionindex)
{
	if (optionindex <0 || optionindex > MAX_SETITEM_OPTION-1)
	{
		g_Log.Add("GetMaxOptionCount Check error: (itemnum:%d)", optionindex);
		return -1;
	}

	if (this->m_SetItemOptionInfo[optionindex].IsLoad == 0)
	{
		return -1;
	}

	return this->m_SetItemOptionInfo[optionindex].SetOptionCount;
}

void CSetItemOption::MakeOption(int aIndex, int optionindex, BOOL bRequireClass, int iRawOption, int iRawValue, int & op, int & opvalue, bool bLegendary)
{
	op = iRawOption;
	opvalue = iRawValue;

	if (op > 183 && bRequireClass == FALSE)
	{
		op = -1;
		return;
	}

	if (op != -1)
	{
		op += 0xA0;
	}

	if (op >= 280 && op <= 311)
	{
		opvalue = (bLegendary == true) ? this->GetLegendaryFormulaOptionValue(aIndex, iRawValue) : this->GetFormulaOptionValue(aIndex, iRawValue, optionindex);
	}
}

// dump 140638570: the formula (FormulaData.xml SetOption, argument item level) summed over the equipped items of the set; the
// legendary weapons in the hands are skipped
int CSetItemOption::GetFormulaOptionValue(int aIndex, int iFormulaID, int optionindex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	int iValue = 0;

	for (int i = 0; i < 12; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (i < 2 && g_LegendaryItem.IsLegendaryWeapon(lpItem->m_Type) == true)
		{
			continue;
		}

		if (lpItem->m_Durability <= 0.0f || lpItem->m_IsValidItem == false)
		{
			continue;
		}

		int iSetType = lpItem->IsSetItem();

		if (iSetType == 0 || this->GetOptionTableIndex(lpItem->m_Type, iSetType) != optionindex)
		{
			continue;
		}

		double dArg = lpItem->m_Level;
		double dResult = 0.0;

		if (g_FormulaData.GetValue(FORMULA_TYPE_SET_OPTION, iFormulaID, &dArg, 1, dResult) == true)
		{
			iValue += (int)dResult;
		}
	}

	return iValue;
}

// dump 1406386B0: legendary set options are mostly constants; the item level argument is the right hand weapon level
int CSetItemOption::GetLegendaryFormulaOptionValue(int aIndex, int iFormulaID)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return 0;
	}

	double dArg = gObj[aIndex].pInventory[0].IsItem() == TRUE ? gObj[aIndex].pInventory[0].m_Level : 0;
	double dResult = 0.0;

	if (g_FormulaData.GetValue(FORMULA_TYPE_SET_OPTION, iFormulaID, &dArg, 1, dResult) == false)
	{
		return 0;
	}

	return (int)dResult;
}

// dump 1406372F0
int CSetItemOption::GetFullSetOption(int aIndex, int optionindex, int * op, int * opvalue, int Class, int ChangeUp)
{
	for (int i = 0; i < FULL_OPTION_TABLE_SIZE; i++)
	{
		op[i] = -1;
		opvalue[i] = 0;
	}

	if (optionindex <0 || optionindex > MAX_SETITEM_OPTION-1)
	{
		g_Log.Add("GetMaxOptionCount Check error: (itemnum:%d)", optionindex);
		return 0;
	}

	if (this->m_SetItemOptionInfo[optionindex].IsLoad == 0)
	{
		return 0;
	}

	BOOL isRequireClass = this->IsRequireClass(optionindex, Class, ChangeUp);

	for (int i = 0; i < FULL_OPTION_TABLE_SIZE; i++)
	{
		this->MakeOption(aIndex, optionindex, isRequireClass, this->m_SetItemOptionInfo[optionindex].SetFullOtionTable[i],
			this->m_SetItemOptionInfo[optionindex].SetFullOtionTableValue[i], op[i], opvalue[i], false);
	}

	return 1;
}

// dump 1406377C0
int CSetItemOption::GetLegendarySetOption(int aIndex, int optionindex, int * op, int * opvalue, int Class, int ChangeUp)
{
	for (int i = 0; i < LEGENDARY_OPTION_TABLE_SIZE; i++)
	{
		op[i] = -1;
		opvalue[i] = 0;
	}

	if (optionindex <0 || optionindex > MAX_SETITEM_OPTION-1)
	{
		g_Log.Add("GetMaxOptionCount Check error: (itemnum:%d)", optionindex);
		return 0;
	}

	if (this->m_SetItemOptionInfo[optionindex].IsLoad == 0)
	{
		return 0;
	}

	BOOL isRequireClass = this->IsRequireClass(optionindex, Class, ChangeUp);

	for (int i = 0; i < LEGENDARY_OPTION_TABLE_SIZE; i++)
	{
		this->MakeOption(aIndex, optionindex, isRequireClass, this->m_SetItemOptionInfo[optionindex].SetLegendaryOptionTable[i],
			this->m_SetItemOptionInfo[optionindex].SetLegendaryOptionTableValue[i], op[i], opvalue[i], true);
	}

	return 1;
}

BOOL CSetItemOption::IsRequireClass(int optionindex, int Class, int ChangeUP)
{
	int requireclass;
	
	if (optionindex <0 || optionindex > MAX_SETITEM_OPTION-1)
	{
		g_Log.Add("GetMaxOptionCount Check error: (itemnum:%d)", optionindex);
		return 0;
	}

	if (this->m_SetItemOptionInfo[optionindex].IsLoad == 0)
	{
		return 0;
	}

	if ( Class <0 || Class > MAX_TYPE_PLAYER-1)
	{
		return 0;
	}

	requireclass= this->m_SetItemOptionInfo[optionindex].RequireClass[Class];

	if (requireclass == 0)
	{
		return 0;
	}

	if (requireclass > 1)
	{
		if (requireclass > ChangeUP+1)
		{
			return 0;
		}
	}
	return 1;
}


int CSetItemOption::CheckMixContition(int itemnum, int mixitemlevel)
{
	if (mixitemlevel == -1)
	{
		return 0;
	}

	if ( itemnum <0 || itemnum > MAX_ITEMS-1)
	{
		g_Log.Add("MakeSetOption Check error: (itemnum:%d)", itemnum);
		return 0;
	}

	if (this->m_SetItemTypeInfo[itemnum].IsLoad == 0)
	{
		return 0;
	}

	if (this->m_SetItemTypeInfo[itemnum].ChaosMixLevel[0] == mixitemlevel || this->m_SetItemTypeInfo[itemnum].ChaosMixLevel[1] == mixitemlevel)
	{
		return 1;
	}

	return 0;
}

int CSetItemOption::MakeSetOption(int itemnum, int mixitemlevel)
{
	if ( itemnum <0 || itemnum > MAX_ITEMS-1)
	{
		g_Log.Add("MakeSetOption Check error: (itemnum:%d)", itemnum);
		return 0;
	}

	if (this->m_SetItemTypeInfo[itemnum].IsLoad == FALSE)
	{
		return 0;
	}

	if (this->m_SetItemTypeInfo[itemnum].ChaosMixLevel[0] == this->m_SetItemTypeInfo[itemnum].ChaosMixLevel[1])
	{
		return (rand() % 2) +1;
	}
	else if ( this->m_SetItemTypeInfo[itemnum].ChaosMixLevel[0] == mixitemlevel )
	{
		return 1;
	}
	else if ( this->m_SetItemTypeInfo[itemnum].ChaosMixLevel[1] == mixitemlevel )
	{
		return 2;
	}

	return 0;
}

// dump 140637DD0: section by SetItemDropRate, then one of the set items of the section. Mastery / legendary equipment
// (ItemKindA 14, 15, 18, legendary armor / weapon) only with bMasteryInclude and MasteryEquipmentIn*Drop of the map
static bool IsSetDropMasteryKind(int iType)
{
	int iKindA = GetItemKindA(iType);

	return iKindA == 14 || iKindA == 15 || iKindA == 18 || g_LegendaryItem.IsLegendaryArmor(iType) == true || g_LegendaryItem.IsLegendaryWeapon(iType) == true;
}

// dump 1406BE0A0 / 1406BE0C0: event items and some angel items never come from the set drop (and are the bound items of
// CGItemGetRequest 1405D2FBD)
bool IsSetDropExcluded(int iType)
{
	int iCategory = ItemAttribute[iType].ItemCategory;

	if (iCategory == ITEMTYPE_EVENT)
	{
		return true;
	}

	if (iCategory != ITEMTYPE_ANGEL)
	{
		return false;
	}

	if (iType == 6172 || iType == 6301 || iType == 6303 || iType == 6319 || iType == 6321 || (iType >= 6423 && iType <= 6426) ||
		(iType >= 6566 && iType <= 6589) || iType == 6612 || iType == 6617 || iType == 6640)
	{
		return true;
	}

	return false;
}

int CSetItemOption::GenRandomItemNum(int aIndex, bool bMasteryInclude)
{
	// dump 140637DF0: an invalid index gives no item before the rate check
	if (ObjectMaxRange(aIndex) == false)
	{
		return 0;
	}

	if (this->m_SetItemDropInfo.TotalDropRate <= 0)
	{
		g_Log.Add("No drop section section with rate > 0");
		return 0;
	}

	bool bMasteryAllowed = bMasteryInclude == true && g_ItemDropControl.IsMasteryEquipmentDrop(gObj[aIndex].MapNumber) == true;

	// not in the dump: it draws the section first and gives item 0 (a plain Kris) when nothing of the section is allowed. The spears hold only
	// mastery items (Temple Guard, Imperial, Dominion Lance), so every 12th ancient reward was a Kris. Only the sections that have an item left are drawn
	std::vector<int> vtItems[MAX_TYPE_ITEMS];
	DWORD dwTotalDropRate = 0;

	for (int iSection = 0; iSection < MAX_TYPE_ITEMS; iSection++)
	{
		if (this->m_SetItemDropInfo.dwSectionDropRate[iSection] == 0 || this->m_SetItemDropInfo.IsItemFound[iSection] == FALSE)
		{
			continue;
		}

		int maxindex = (g_MaxItemIndexOfEachItemType[iSection] <= 0) ? MAX_SUBTYPE_ITEMS : g_MaxItemIndexOfEachItemType[iSection];

		for (int index = 0; index < maxindex; index++)
		{
			int iItemIndex = ITEMGET(iSection, index);

			if (g_LuckyItemManager.IsLuckyItemEquipment(iItemIndex) == true)
			{
				continue;
			}

			if (IsSetDropMasteryKind(iItemIndex) == true && bMasteryAllowed == false)
			{
				continue;
			}

			if (IsSetDropExcluded(iItemIndex) == false && this->IsSetItem(iItemIndex) != FALSE)
			{
				vtItems[iSection].push_back(iItemIndex);
			}
		}

		if (vtItems[iSection].empty() == false)
		{
			dwTotalDropRate += this->m_SetItemDropInfo.dwSectionDropRate[iSection];
		}
	}

	if (dwTotalDropRate == 0)
	{
		return 0;
	}

	DWORD dwRandDropRate = GetLargeRand() % dwTotalDropRate;

	for (int iSection = 0; iSection < MAX_TYPE_ITEMS; iSection++)
	{
		if (vtItems[iSection].empty() == true)
		{
			continue;
		}

		if (dwRandDropRate < this->m_SetItemDropInfo.dwSectionDropRate[iSection])
		{
			return vtItems[iSection][rand() % vtItems[iSection].size()];
		}

		dwRandDropRate -= this->m_SetItemDropInfo.dwSectionDropRate[iSection];
	}

	return 0;
}

int CSetItemOption::GenSetOption(int itemnum)
{
	if ( itemnum < 0 || itemnum > MAX_ITEMS-1)
	{
		g_Log.AddC(TColor::Red, "GenSetType Check error: (itemnum:%d)", itemnum);
		return FALSE;
	}

	if ( this->m_SetItemTypeInfo[itemnum].IsLoad == FALSE )
		return FALSE;

	int iLinkCount = 0;
	int SetOption = 0;

	for (int i = 0; i < MAX_SETITEM_OPTION_INDEX; i++)
	{
		if (this->m_SetItemTypeInfo[itemnum].OptionIndex[i] != 0)
		{
			iLinkCount++;
		}
	}

	if (iLinkCount > 0)
	{
		int iLinkNum = rand() % iLinkCount;

		for (int i = 0; i < MAX_SETITEM_OPTION_INDEX; i++)
		{
			if (this->m_SetItemTypeInfo[itemnum].OptionIndex[iLinkNum] == 0)
			{
				if (this->m_SetItemTypeInfo[itemnum].OptionIndex[iLinkNum + 1])
				{
					iLinkNum++;
				}

				else if (this->m_SetItemTypeInfo[itemnum].OptionIndex[iLinkNum + 2])
				{
					iLinkNum += 2;
				}

				else if (this->m_SetItemTypeInfo[itemnum].OptionIndex[iLinkNum + 3])
				{
					iLinkNum += 3;
				}
			}
		}

		if (iLinkNum == 0 || iLinkNum == 1)
		{
			SetOption = 1 << iLinkNum;
		}

		else if (iLinkNum == 2 || iLinkNum == 3)
		{
			SetOption = 1 << (iLinkNum + 2);
		}
	}

	if (rand() % 100 < 80)
	{
		SetOption |= 4;
	}

	else
	{
		SetOption |= 8;
	}

	return SetOption;
}

int CSetItemOption::LuckyItemGenSetOption(int itemnum, int * piAddSetOptRate)
{
	if (itemnum < 0 || itemnum > MAX_ITEMS - 1)
	{
		g_Log.AddC(TColor::Red, "GenSetType Check error: (itemnum:%d)", itemnum);
		return false;
	}

	if (!this->m_SetItemTypeInfo[itemnum].IsLoad)
	{
		return false;
	}

	int iLinkCount = 0;
	int SetOption = 0;

	for (int i = 0; i < MAX_SETITEM_OPTION_INDEX; i++)
	{
		if (this->m_SetItemTypeInfo[itemnum].OptionIndex[i] != 0)
		{
			iLinkCount++;
		}
	}

	if (iLinkCount > 0)
	{
		int iLinkNum = rand() % iLinkCount;

		for (int i = 0; i < MAX_SETITEM_OPTION_INDEX; i++)
		{
			if (this->m_SetItemTypeInfo[itemnum].OptionIndex[iLinkNum] == 0)
			{
				if (this->m_SetItemTypeInfo[itemnum].OptionIndex[iLinkNum + 1])
				{
					iLinkNum++;
				}

				else if (this->m_SetItemTypeInfo[itemnum].OptionIndex[iLinkNum + 2])
				{
					iLinkNum += 2;
				}

				else if (this->m_SetItemTypeInfo[itemnum].OptionIndex[iLinkNum + 3])
				{
					iLinkNum += 3;
				}
			}
		}

		if (iLinkNum == 0 || iLinkNum == 1)
		{
			SetOption = 1 << iLinkNum;
		}

		else if (iLinkNum == 2 || iLinkNum == 3)
		{
			SetOption = 1 << (iLinkNum + 2);
		}
	}

	DWORD dwRand = GetLargeRand() % 1000000;

	if (dwRand <= piAddSetOptRate[0])
	{
		SetOption |= 4;
	}
	else if (dwRand <= piAddSetOptRate[0] + piAddSetOptRate[1])
	{
		SetOption |= 8;
	}

	return SetOption;
}

// S22 IGC.GameServer_R_dump.exe sub_1406381F0: set option of a given tier (1..4 -> bits 1, 2, 16, 32) plus the stat bit, 4 (+5)
// or 8 (+10): 4 with 80 %, with 95 % for the mastery armor / shield and the legendary items (KindA 15, 18, 45..49, 56).
// Out of 1..4 only the stat bit; 0 for an item without set data
int CSetItemOption::GenSetOptionByTier(int itemnum, int iTier)
{
	if (itemnum < 0 || itemnum > MAX_ITEMS - 1)
	{
		g_Log.AddC(TColor::Red, "GenSetType Check error: (itemnum:%d)", itemnum);
		return 0;
	}

	if (!this->m_SetItemTypeInfo[itemnum].IsLoad)
	{
		return 0;
	}

	int SetOption = 0;

	if (iTier == 1 || iTier == 2)
	{
		SetOption = 1 << (iTier - 1);
	}
	else if (iTier == 3 || iTier == 4)
	{
		SetOption = 1 << (iTier + 1);
	}

	int iKindA = GetItemKindA(itemnum);
	bool bHighRate = (iKindA == ITEM_KIND_A_MASTERY_ARMOR || iKindA == ITEM_KIND_A_MASTERY_SHIELD || (iKindA >= ITEM_KIND_A_LEGENDARY_WEAPON && iKindA <= ITEM_KIND_A_LEGENDARY_LANCER_SHIELD) ||
		iKindA == ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD);

	SetOption |= (rand() % 100 < (bHighRate == true ? 95 : 80)) ? 4 : 8;
	return SetOption;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

