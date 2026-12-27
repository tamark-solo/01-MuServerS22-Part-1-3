//////////////////////////////////////////////////////////////////////
// MagicDamage.cpp
#include "stdafx.h"
#include "MagicDamage.h"
#include "TLog.h"
#include "GameMain.h"
#include "configread.h"
#include "MasterLevelSkillTreeSystem.h"
#include "user.h"

// GS-N 0.99.60T 0x0046B890 - Completed
//	GS-N	1.00.18	JPN	0x00482100	-	Completed

CMagicDamage MagicDamageC;

// dump 140504AF0 (static constructor): the SkillRequire table is Index -1, ItemGroup / ItemIndex 0, the requirements -1
CMagicDamage::CMagicDamage()
{
	for (int n = 0; n < MAX_SKILL; n++)
	{
		this->m_SkillRequire[n].iSkillIndex = -1;
		this->m_SkillRequire[n].btItemGroup = 0;
		this->m_SkillRequire[n].wItemIndex = 0;
		this->m_SkillRequire[n].iReqSkillIndex = -1;
		this->m_SkillRequire[n].iReqMasterSkillIndex = -1;
		this->m_SkillRequire[n].iReqMasterPoint = -1;
	}
}

CMagicDamage::~CMagicDamage()
{
	return;
}

void CMagicDamage::Init()
{
	for ( int n=0; n< MAX_SKILL;n++)
	{
		this->m_Damage[n] = -1;
	}
}

void CMagicDamage::LogSkillList(char * filename)
{
	this->Init();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load status - fail, error (%s)", filename, res.description());
		return;
	}

	pugi::xml_node main = file.child("SkillList");

	int number;
	char name[250];	// dump keeps 0xFA bytes per name; S22 SkillList.xml has names of up to 55 characters
	int requireLevel;
	int damage;
	int mana;
	int bp=0;
	int dis;
	int rEnergy;
	int iSkillType;
	int rLeadership;
	int rDelay;
	int attr;
	int iSkillUseType;
	int iSkillBrand;
	int iKillCount;
	int RequireStatus[MAX_REQ_SKILL_STATUS] = {0};
	BYTE RequireClass[MAX_TYPE_PLAYER+1] = {0}; // S22 keeps 17 bytes per skill, the last one is never loaded
	WORD nSkillRank;
	WORD nSkillGroup;
	WORD nRequireMLPoint;
	WORD nHP;
	WORD nSD;
	int wKeepTime;	// dump 140506850: a DWORD (Duration up to 1800000 ms)
	WORD nRequireStr;
	WORD nRequireDex;
	BYTE btIconNum;
	BYTE btItemSkill;
	BYTE btIsDamage;
	WORD wBuffIndex;
	WORD wStatType[MAX_SKILL_STAT];
	WORD wStatValue[MAX_SKILL_STAT];
	WORD wImprintValue;
	BYTE btAddDamage;

	for (pugi::xml_node skill = main.child("Skill"); skill; skill = skill.next_sibling())
	{
		number			= skill.attribute("Index").as_int();

		strncpy(name, skill.attribute("Name").as_string(), sizeof(name) - 1);
		name[sizeof(name) - 1] = 0;

		requireLevel		= skill.attribute("ReqLevel").as_int();
		damage				= skill.attribute("Damage").as_int(); // S22: no STID column anymore
		mana				= skill.attribute("ManaUsage").as_int();
		bp					= skill.attribute("BPUsage").as_int();
		dis					= skill.attribute("Distance").as_int();
		rDelay				= skill.attribute("Delay").as_int();
		rEnergy				= skill.attribute("ReqEnergy").as_int();
		rLeadership			= skill.attribute("ReqCommand").as_int();

		if (g_ConfigRead.SeasonX == false)
		{
			attr = skill.attribute("Attribute").as_int();
		}

		else
		{
			attr = skill.attribute("Element").as_int();
		}

		iSkillType			= skill.attribute("Type").as_int();
		iSkillUseType		= skill.attribute("UseType").as_int();
		iSkillBrand			= skill.attribute("Brand").as_int();
		iKillCount			= skill.attribute("KillCount").as_int();

		RequireStatus[0]	= skill.attribute("ReqStatus0").as_int();
		RequireStatus[1]	= skill.attribute("ReqStatus1").as_int();
		RequireStatus[2]	= skill.attribute("ReqStatus2").as_int();

		// S22: one column per class, named by GetCharacterClassName (dump 140504BB0)
		for (int iClass = 0; iClass < MAX_TYPE_PLAYER; iClass++)
		{
			RequireClass[iClass] = skill.attribute(GetCharacterClassName(iClass, false)).as_int();
		}

		nSkillRank			= skill.attribute("Rank").as_int();
		nSkillGroup			= skill.attribute("Group").as_int();
		nRequireMLPoint		= skill.attribute("ReqMLPoint").as_int();
		nHP					= skill.attribute("HP").as_int();
		nSD					= skill.attribute("SD").as_int();
		wKeepTime			= skill.attribute("Duration").as_int();
		nRequireStr			= skill.attribute("ReqStrength").as_int();
		nRequireDex			= skill.attribute("ReqDexterity").as_int();
		btIconNum			= skill.attribute("IconNumber").as_int();
		btItemSkill			= skill.attribute("ItemSkill").as_int();
		btIsDamage			= skill.attribute("isDamage").as_int();
		wBuffIndex			= skill.attribute("BuffIndex").as_int();
		wStatType[0]		= skill.attribute("StatType1").as_int();
		wStatType[1]		= skill.attribute("StatType2").as_int();
		wStatValue[0]		= skill.attribute("StatValue1").as_int();
		wStatValue[1]		= skill.attribute("StatValue2").as_int();
		wImprintValue		= skill.attribute("ImprintValue").as_int();
		btAddDamage			= skill.attribute("AddDamage").as_int();
		// not read by the S22 GameServer: ReqVitality, DamageClassification, Handlers

		this->Set(name, number,damage, requireLevel, mana, bp, dis, attr, iSkillType, RequireClass, rEnergy, rLeadership, rDelay, btItemSkill, btIsDamage, wBuffIndex, wStatType, wStatValue, wImprintValue, btAddDamage);
		this->SetEx(number, iSkillUseType, iSkillBrand, iKillCount, RequireStatus);
		this->SetMasterLevelSkillInfo(number, nSkillRank, nSkillGroup, nRequireMLPoint, nHP, nSD, wKeepTime, nRequireStr, nRequireDex);
		DefMagicInf[number].Set(number, 0);
	}

	g_Log.Add("[%s] Skill information data load complete", filename);
}

void CMagicDamage::SetMasterLevelSkillInfo(int iSkill, int iSkillRank, int iSkillGroup, int iRequireMLPoint, int iHP, int iSD, int wKeepTime, int iRequireStr, int iRequireDex)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL -1 )
	{
		g_Log.MsgBox("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return;
	}

	if ( this->m_Damage[iSkill] == -1 )
	{
		g_Log.MsgBox("Damage value is already set (%s %d)", __FILE__, __LINE__);
		return;
	}

	this->m_iSkillRank[iSkill] = iSkillRank;
	this->m_iSkillGroup[iSkill] = iSkillGroup;
	this->m_nRequirePoint[iSkill] = iRequireMLPoint;
	this->m_iHP[iSkill] = iHP;
	this->m_iSD[iSkill] = iSD;
	this->m_wKeepTime[iSkill] = wKeepTime;
	this->m_iRequireStr[iSkill] = iRequireStr;
	this->m_iRequireDex[iSkill] = iRequireDex;
}

void CMagicDamage::SetEx(int iSkill, int iSkillUseType, int iSkillBrand, int iKillCount, int * pReqStatus)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL -1 )
	{
		g_Log.MsgBox("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return;
	}

	if ( this->m_Damage[iSkill] == -1 )
	{
		g_Log.MsgBox("Damage value is already set (%s %d)", __FILE__, __LINE__);
		return;
	}

	this->m_iSkillUseType[iSkill] = iSkillUseType;
	this->m_iSkillBrand[iSkill] = iSkillBrand;
	this->m_iKillCount[iSkill] = iKillCount;
	memcpy(this->m_iRequireStatus[iSkill], pReqStatus, sizeof(this->m_iRequireStatus[iSkill]));	// #error Deathway Fix
}

void CMagicDamage::Set(char* name, int skill, int damage,  int rlevel,  int mana,  int bp,  int dis, int Attr,  int iSkillType, unsigned char* ReqClass, int rEnergy, int rLeadership, int rdelay, BYTE byItemSkill, BYTE byIsDamage, WORD wBuffIndex, const WORD* lpStatType, const WORD* lpStatValue, WORD wImprintValue, BYTE btAddDamage)
{
	if ( skill < 0 || skill > MAX_SKILL -1 )
	{
		g_Log.MsgBox("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return;
	}

	if ( this->m_Damage[skill] != -1 )
	{
		g_Log.MsgBox("Damage value is already set (%s %d)", __FILE__, __LINE__);
		return;
	}

	strncpy(this->m_Name[skill], name, sizeof(this->m_Name[skill]) - 1);
	this->m_Name[skill][sizeof(this->m_Name[skill]) - 1] = 0;
	this->m_Damage[skill] = damage;
	this->m_rLevel[skill] = rlevel;
	this->m_Mana[skill] = mana;
	this->m_Distance[skill] = dis;
	this->m_RequireLeadership[skill] = rLeadership;
	this->m_Delay[skill] = rdelay;
	this->m_BrainPower[skill] = bp;
	this->m_Attr[skill] = Attr;
	this->m_iSkillType[skill] = iSkillType;
	memcpy(this->m_RequireClass[skill], ReqClass, sizeof(this->m_RequireClass[0]));
	this->m_RequireEnergy[skill] = rEnergy; // S22: ReqEnergy is used as is (no 9.5 formula)

	if ( this->m_RequireEnergy[skill] <= 0 )
	{
		this->m_RequireEnergy[skill] = 0;
	}

	this->m_byItemAttachedSkill[skill] = byItemSkill;
	this->m_byIsDamage[skill] = byIsDamage;
	this->m_wBuffIndex[skill] = wBuffIndex;
	this->m_wStatType[skill][0] = lpStatType[0];
	this->m_wStatType[skill][1] = lpStatType[1];
	this->m_wStatValue[skill][0] = lpStatValue[0];
	this->m_wStatValue[skill][1] = lpStatValue[1];
	this->m_wImprintValue[skill] = wImprintValue;
	this->m_btAddDamage[skill] = btAddDamage;

	// Set Level Requirements for Skills
	this->m_RequireLevel[skill] = 0;	// Required Level to use the skill

	if ( skill == 41 )	// Twisting Slash
	{
		this->m_RequireLevel[skill] = 80;
	}
	else if ( skill == 42 )	// Rageful Blow
	{
		this->m_RequireLevel[skill] = 170;
	}
	else if ( skill == 43 )	// Death Stab
	{
		this->m_RequireLevel[skill] = 160;
	}
	else if ( skill == 47 )	// Impale
	{
		this->m_RequireLevel[skill] = 28;
	}
	else if ( skill == 48 )	// Inner Strength
	{
		this->m_RequireLevel[skill] = 120;
	}
	else if ( skill == 52 )	
	{
		this->m_RequireLevel[skill] = 130;
	}

	if ( skill == 30 )
	{
		this->m_RequireEnergy[skill] = 30;
	}
	else if ( skill == 31 )
	{
		this->m_RequireEnergy[skill] = 60;
	}
	else if ( skill == 32 )
	{
		this->m_RequireEnergy[skill] = 90;
	}
	else if ( skill == 33 )
	{
		this->m_RequireEnergy[skill] = 130;
	}
	else if ( skill == 34 )
	{
		this->m_RequireEnergy[skill] = 170;
	}
	else if ( skill == 35 )
	{
		this->m_RequireEnergy[skill] = 210;
	}
	else if ( skill == 36 )
	{
		this->m_RequireEnergy[skill] = 300;
	}
	else if ( skill == 41 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 42 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 43 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 47 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 48 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 49  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 55  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 51  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 52  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 24  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 17 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 18 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 19 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 20  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 21  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 22  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 23  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 25  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 56  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 60  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 44  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 45  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 46  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 57  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 73  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 74  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 67  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 68  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 69  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 70  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 71  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 72  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 76  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 77  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 78  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 79  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 62  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 214  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 215  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 216  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 217  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 219  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 220  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 223 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 224  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 221  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 222  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 225  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 230  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 218  )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 232 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 233 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 234 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 235 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 236 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 237 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 238 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 239 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 260 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 261 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 262 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 263 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 264 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 265 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 266 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 267 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 268 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 269 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
	else if ( skill == 270 )
	{
		this->m_RequireEnergy[skill] = 0;
	}
}



int CMagicDamage::Get(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return this->m_Damage[0];
	}

	if ( this->m_Damage[skill] == -1 )
	{
		g_Log.Add("Damage value doesn't exist (%s %d)", __FILE__, __LINE__);
		return this->m_Damage[0];
	}

	return this->m_Damage[skill];
}




// dump 140505380: Skills\SkillRequire.xml, every key defaults to 0; the entries are written from the first slot on (the table is not
// reset first). The dump has no bound on the count; here at most MAX_SKILL entries (port guard against the overflow)
void CMagicDamage::LoadSkillRequire(char * filename)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load status - fail, error (%s)", filename, res.description());
		return;
	}

	int iCount = 0;

	for (pugi::xml_node skill = file.child("SkillRequire").child("Skill"); skill && iCount < MAX_SKILL; skill = skill.next_sibling(), iCount++)
	{
		SKILL_REQUIRE_INFO & Info = this->m_SkillRequire[iCount];

		Info.iSkillIndex = skill.attribute("Index").as_int(0);
		Info.btItemGroup = skill.attribute("ItemGroup").as_int(0);
		Info.wItemIndex = skill.attribute("ItemIndex").as_int(0);
		Info.iReqSkillIndex = skill.attribute("ReqIndex").as_int(0);
		Info.iReqMasterSkillIndex = skill.attribute("ReqMasterSkillIndex").as_int(0);
		Info.iReqMasterPoint = skill.attribute("ReqMasterPoint").as_int(0);
	}

	g_Log.Add("[%s] Skill Require information data load complete", filename);
}

// dump 1405055A0 (gObjMagicAdd 14068ED70 adds the skill only when this is >= 0): 0 when the skill has no SkillRequire entry
// (the search stops at the first unused one), 1 when the user has the required master skill at ReqMasterPoint or more, else -1.
// A table full of other skills falls back to the first entry
int CMagicDamage::IsRequireSkill(int aIndex, int iSkill)
{
	if (ObjectMaxRange(aIndex) == false || (unsigned int)iSkill > MAX_SKILL - 1)
	{
		return -1;
	}

	int nIndex = 0;

	for (int i = 0; i < MAX_SKILL; i++)
	{
		if (this->m_SkillRequire[i].iSkillIndex == iSkill)
		{
			nIndex = i;
			break;
		}

		if (this->m_SkillRequire[i].iSkillIndex < 0)
		{
			return 0;
		}
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (int n = 0; n < lpObj->m_iMagicSize; n++)	// the dump reads the 450 user slots
	{
		if (lpObj->Magic[n].IsMagic() == TRUE && lpObj->Magic[n].m_Skill == this->m_SkillRequire[nIndex].iReqMasterSkillIndex &&
			lpObj->Magic[n].m_Level >= this->m_SkillRequire[nIndex].iReqMasterPoint)
		{
			return 1;
		}
	}

	return -1;
}

int CMagicDamage::SkillGet(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return this->m_Damage[0];
	}

	if ( this->m_Damage[skill] == -1 )
	{
		g_Log.Add("Damage value doesn't exist (%s %d)", __FILE__, __LINE__);
		return this->m_Damage[0];
	}

	return this->m_Damage[skill];
}



int CMagicDamage::SkillGetMana(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return this->m_Mana[0];
	}

	if ( this->m_Damage[skill] == -1 )
	{
		g_Log.Add("Damage value doesn't exist (%s %d)", __FILE__, __LINE__);
		return this->m_Damage[0];
	}

	return this->m_Mana[skill];
}




int CMagicDamage::SkillGetBP(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return 0;
	}

	if ( this->m_Damage[skill] == -1 )
	{
		g_Log.Add("Damage value doesn't exist (%s %d)", __FILE__, __LINE__);
		return 0;
	}

	return this->m_BrainPower[skill];
}





int CMagicDamage::SkillGetRequireEnergy(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return -1;
	}

	if ( this->m_RequireEnergy[skill] == -1 )
	{
		g_Log.Add("Damage value doesn't exist (%s %d)", __FILE__, __LINE__);
		return -1;
	}

	return this->m_RequireEnergy[skill];
}





BOOL CMagicDamage::SkillGetRequireClass(int Cclass, int ChangeUP,  int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return -1;
	}

	if ( Cclass < 0 || Cclass > MAX_TYPE_PLAYER-1 )
	{
		g_Log.Add("Damage value doesn't exist (%s %d)", __FILE__, __LINE__);
		return -1;
	}

	int requireclass = this->m_RequireClass[skill][Cclass];

	if ( requireclass == 0 )
	{
		return FALSE;
	}

	if ( requireclass > 1 )
	{
		if ( requireclass > (ChangeUP+1) )
		{
			return FALSE;
		}
	}

	return TRUE;
}




int CMagicDamage::GetSkillAttr(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		return -1;
	}

	return this->m_Attr[skill];
}






int CMagicDamage::GetskillRequireLeadership(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return -1;
	}

	if ( this->m_RequireLeadership[skill] == -1 )
	{
		g_Log.Add("Damage value doesn't exist (%s %d)", __FILE__, __LINE__);
		return -1;
	}

	return this->m_RequireLeadership[skill];
}


int CMagicDamage::GetDelayTime(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return 0;
	}

	return this->m_Delay[skill];
}




int CMagicDamage::GetSkillType(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return 0;
	}
	
	return this->m_iSkillType[iSkill];
}



int CMagicDamage::SkillGetRequireLevel(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return -1;
	}

	return this->m_RequireLevel[skill];
}




BOOL CMagicDamage::CheckStatus(int iSkill, int iGuildStatus)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return 0;
	}

	if ( this->m_iSkillUseType[iSkill] == 0 )
	{
		return TRUE;
	}

	if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(iSkill) == true)
	{
		return TRUE;
	}

	// only the skills of the UseType 1 (67..72) belong to a guild status: without this the enhancement skills of the 4th class tree
	// (UseType 8) and the skills of the legendary weapons (13, 14) were refused for everybody
	if ( this->m_iSkillUseType[iSkill] != 1 )
	{
		return TRUE;
	}

	if ( iGuildStatus == 0x80 )
	{
		if ( this->m_iRequireStatus[iSkill][0] == 1 )
		{
			return TRUE;
		}
	}
	else if ( iGuildStatus == 0x40 )
	{
		if ( this->m_iRequireStatus[iSkill][1] == 1 )
		{
			return TRUE;
		}
	}
	else if ( iGuildStatus == 0x20 )
	{
		if ( this->m_iRequireStatus[iSkill][2] == 1 )
		{
			return TRUE;
		}
	}

	return FALSE;
}




int CMagicDamage::CheckKillCount(int iSkill, int iKillCount)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return iKillCount - this->m_iKillCount[iSkill];
}

int CMagicDamage::GetSkillDistance(int skill)
{
	if ( skill < 0 || skill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, skill);
		return -1;
	}

	return this->m_Distance[skill];
}

int CMagicDamage::GetRequireMLPoint(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_nRequirePoint[iSkill];
}

int CMagicDamage::GetRequireStrength(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_iRequireStr[iSkill];
}

int CMagicDamage::GetRequireDexterity(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_iRequireDex[iSkill];
}

WORD CMagicDamage::GetBrandOfSkill(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_iSkillBrand[iSkill];
}

WORD CMagicDamage::GetNormalBrandOfSkill(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	int iCnt = 0;
	WORD iBrandOfSkill = iSkill;
	WORD nBrandOfSkill;

	while ( true )
	{
		nBrandOfSkill = this->GetBrandOfSkill(iBrandOfSkill);

		if ( g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(nBrandOfSkill) == false )
			break;

		iBrandOfSkill = nBrandOfSkill;
		iCnt++;

		if ( iCnt > 3 )
		{
			g_Log.Add("[GetNormalBrandOfSkill] fail!!! - %d", iSkill);
			return iSkill;
		}
	}

	if ( !nBrandOfSkill && g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(iBrandOfSkill) )
	{
		return iBrandOfSkill;
	}

	return nBrandOfSkill;
}

BYTE CMagicDamage::IsItemAttachedSkill(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_byItemAttachedSkill[iSkill];
}

int CMagicDamage::GetSkillUseType(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_iSkillUseType[iSkill];
}

int CMagicDamage::GetSkillLevel(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_rLevel[iSkill];
}

int CMagicDamage::GetSkillGroup(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_iSkillGroup[iSkill];
}

int CMagicDamage::GetSkillRank(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_iSkillRank[iSkill];
}

int CMagicDamage::GetSkillKeepTime(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_wKeepTime[iSkill];
}

int CMagicDamage::GetSkillBuffIndex(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return -1;
	}

	return this->m_wBuffIndex[iSkill];
}

int CMagicDamage::GetSkillAddDamage(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		return 0;
	}

	return this->m_btAddDamage[iSkill];
}

// dump 1405068A0: the two stat types of the skill (1 Strength, 2 Dexterity, 3 Energy, 4 Vitality, 5 Command), read by the
// skill stat damage of GetAttackDamage / GetAttackDamageSummoner / GetAttackDamageWizard
WORD* CMagicDamage::GetSkillStatType(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return NULL;
	}

	return this->m_wStatType[iSkill];
}

// dump 1405068F0: the two stat divisors of the skill, paired with GetSkillStatType
WORD* CMagicDamage::GetSkillStatValue(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return NULL;
	}

	return this->m_wStatValue[iSkill];
}

// dump 140506940: the pentagram imprint damage % of the skill (WORD table 141DDFC00, right after the stat tables 141DDB740 / 141DDD9A0)
WORD CMagicDamage::GetSkillImprintValue(int iSkill)
{
	if ( iSkill < 0 || iSkill > MAX_SKILL-1 )
	{
		g_Log.Add("Skill limit error: (%s %d), ID: %d", __FILE__, __LINE__, iSkill);
		return 0;
	}

	return this->m_wImprintValue[iSkill];
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

