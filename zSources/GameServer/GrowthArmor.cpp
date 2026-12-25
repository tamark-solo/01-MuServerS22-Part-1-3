//////////////////////////////////////////////////////////////////////
// GrowthArmor.cpp
#include "stdafx.h"
#include "GrowthArmor.h"
#include "ObjCalCharacter.h"
#include "SetItemOption.h"
#include "TLog.h"
#include "user.h"

CGrowthArmor g_GrowthArmor;

void CGrowthArmor::Load(const char * szFile)
{
	this->m_mapAllStats.clear();
	this->m_vtOption.clear();

	for (int i = 0; i < GROWTH_ARMOR_MAX_CLASS; i++)
	{
		this->m_iFullCount[i] = 5;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[GrowthArmorSet] File %s load error (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("GrowthArmorSet");

	for (pugi::xml_node node = main.child("SetOption").child("Option"); node; node = node.next_sibling("Option"))
	{
		GROWTH_ARMOR_OPTION Option;
		Option.iCount = node.attribute("Count").as_int();
		Option.iType = node.attribute("Type").as_int(-1);
		Option.iValue = node.attribute("Value").as_int();
		this->m_vtOption.push_back(Option);
	}

	for (pugi::xml_node node = main.child("FullCount").child("Class"); node; node = node.next_sibling("Class"))
	{
		int iClass = node.attribute("Index").as_int(-1);

		if (iClass >= 0 && iClass < GROWTH_ARMOR_MAX_CLASS)
		{
			this->m_iFullCount[iClass] = node.attribute("Count").as_int(5);
		}
	}

	for (pugi::xml_node node = main.child("ItemList").child("Item"); node; node = node.next_sibling("Item"))
	{
		this->m_mapAllStats[ITEMGET(node.attribute("Cat").as_int(), node.attribute("Index").as_int())] = node.attribute("AllStats").as_int();
	}
}

void CGrowthArmor::CalcOption(OBJECTSTRUCT * lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->Class >= GROWTH_ARMOR_MAX_CLASS)
	{
		return;
	}

	int iCount = 0;

	for (int i = 2; i <= 6; i++)	// helm, armor, pants, gloves, boots
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || lpItem->m_IsValidItem == false)
		{
			continue;
		}

		std::map<int, int>::iterator It = this->m_mapAllStats.find(lpItem->m_Type);

		if (It == this->m_mapAllStats.end())
		{
			continue;
		}

		iCount++;
		gObjCalCharacter.SetItemStatPlusSpecial(lpObj, AT_SET_OPTION_ALL_STATS, It->second);
	}

	if (iCount == 0)
	{
		return;
	}

	for (size_t i = 0; i < this->m_vtOption.size(); i++)
	{
		GROWTH_ARMOR_OPTION & Option = this->m_vtOption[i];

		if (iCount < ((Option.iCount > 0) ? Option.iCount : this->m_iFullCount[lpObj->Class]))
		{
			continue;
		}

		switch (Option.iType)
		{
			case 0: gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_MAX_LIFE, Option.iValue); break;
			case 1: gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_DEFENSE, Option.iValue); break;
			case 2:
				gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_ATTACK, Option.iValue);
				gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_MAGIC_CURSE, Option.iValue);
				break;
			case 3: gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_EXCELLENT_RATE, Option.iValue); break;
			case 4: gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_CRITICAL_RATE, Option.iValue); break;
			case 5: gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_EXCELLENT_DAMAGE, Option.iValue); break;
			case 6: gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_CRITICAL_DAMAGE, Option.iValue); break;
			case 7: gObjCalCharacter.SetItemPlusSpecial(lpObj, AT_SET_OPTION_DOUBLE_DAMAGE, Option.iValue); break;
		}
	}
}
