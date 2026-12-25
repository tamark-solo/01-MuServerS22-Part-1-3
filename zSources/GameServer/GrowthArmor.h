//////////////////////////////////////////////////////////////////////
// GrowthArmor.h
// "Growth" armor set, items (7..11, 372..387), ITEM_KIND_B_GROWTH_ARMOR. Items\GrowthArmorSet.xml holds the values that the client
// shows (CashItemSetOption.txt of Lang.mpr); no code for it was found in the server dump
#pragma once

#include <map>
#include <vector>

struct OBJECTSTRUCT;

#define GROWTH_ARMOR_MAX_CLASS	16

struct GROWTH_ARMOR_OPTION
{
	int iCount;	// worn parts, 0 = full set
	int iType;
	int iValue;
};

class CGrowthArmor
{
public:
	void Load(const char * szFile);
	void CalcOption(OBJECTSTRUCT * lpObj);	// CalcCharacter, together with the set item options

private:
	std::map<int, int> m_mapAllStats;	// item type, value
	std::vector<GROWTH_ARMOR_OPTION> m_vtOption;
	int m_iFullCount[GROWTH_ARMOR_MAX_CLASS];
};

extern CGrowthArmor g_GrowthArmor;
