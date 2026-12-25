//////////////////////////////////////////////////////////////////////
// EGSetBonus.cpp
#include "stdafx.h"
#include "EGSetBonus.h"
#include "user.h"
#include "TLog.h"
#include "BuffEffectSlot.h"
#include "giocp.h"
#include "winutil.h"
#include "IniReader.h"
#include "configread.h"
#include "StaticOptionSystem.h"

CEGSetBonus g_EGSetBonus;

static_assert(sizeof(PMSG_EG_SETBONUS_INFO) == 28, "PMSG_EG_SETBONUS_INFO must be 28 bytes");
static_assert(sizeof(PMSG_EG_LVLBONUS_INFO) == 36, "PMSG_EG_LVLBONUS_INFO must be 36 bytes");

// dump 1406A2E50(i, 1): the short class names of the "%sPercent" keys
static const char * s_szEGSetBonusClass[MAX_EGSETBONUS_CLASS] =
{
	"DW", "DK", "ELF", "MG", "DL", "SU", "RF", "GL", "RW", "SLA", "GC", "LW", "LM", "IK", "AC", "CR"
};

// dump 1402DB0F0 (CSimpleIni GetBoolValue): 1 / t / y / on true, 0 / f / n / off false, anything else the default
static bool EGSetBonusReadBool(CIniReader & Ini, LPSTR szSection, LPSTR szKey, bool bDefault)
{
	std::string szValue = Ini.ReadString(szSection, szKey, "");

	if (szValue.empty() == true)
	{
		return bDefault;
	}

	switch (szValue[0])
	{
		case '1': case 't': case 'T': case 'y': case 'Y':
			return true;
		case '0': case 'f': case 'F': case 'n': case 'N':
			return false;
		case 'o': case 'O':
			if (szValue.size() > 1 && (szValue[1] == 'n' || szValue[1] == 'N'))
			{
				return true;
			}

			if (szValue.size() > 1 && (szValue[1] == 'f' || szValue[1] == 'F'))
			{
				return false;
			}

			break;
	}

	return bDefault;
}

// dump 1402DB010 (CSimpleIni GetDoubleValue): strtod of the whole value, else the default
static double EGSetBonusReadDouble(CIniReader & Ini, LPSTR szSection, LPSTR szKey, double dDefault)
{
	std::string szValue = Ini.ReadString(szSection, szKey, "");

	if (szValue.empty() == true || szValue.size() >= 64)
	{
		return dDefault;
	}

	char * lpEnd = NULL;
	double dValue = strtod(szValue.c_str(), &lpEnd);

	if (lpEnd == NULL || *lpEnd != 0)
	{
		return dDefault;
	}

	return dValue;
}

CEGSetBonus::CEGSetBonus()
{
	this->m_bSetBonusEnabled = false;
	this->m_iAllExcellentMultplr = 0;
	this->m_iAllLuckMultplr = 0;
	this->m_iAllLevelDivider = 2;
	this->m_iAllZatockaDivider = 1;
	this->m_iDmgDefPercent = 1;
	this->m_iCritDmgPercent = 1;
	memset(this->m_iSetIndex, 0, sizeof(this->m_iSetIndex));
	memset(this->m_iMaxRate, 0, sizeof(this->m_iMaxRate));
	memset(this->m_dClassPercent, 0, sizeof(this->m_dClassPercent));
	this->m_iLvlBonusEnabled = 0;
	this->m_iLifeMultpr = 100;
	this->m_iLifeDivider = 1;
	this->m_iExDmgMultpr = 1;
	this->m_iExDmgDivider = 1;
	this->m_iDmgMultpr = 1;
	this->m_iDmgDivider = 1;
	this->m_iDefMultpr = 1;
	this->m_iDefDivider = 1;
}

CEGSetBonus::~CEGSetBonus()
{
}

// dump 1402DA150: the [SetBonus] part is cleared first (memset of 232 bytes); a missing file leaves the defaults. A 0 divider would
// crash the dump (idiv), it is taken as 1
void CEGSetBonus::Load(LPSTR szFile)
{
	CIniReader Ini(szFile, GetFileAttributesA(szFile) == INVALID_FILE_ATTRIBUTES);
	char szKey[64];

	if (Ini.IsLoaded() == false)
	{
		g_Log.Add("[EGSetBonus] optional plugin file not present, plugin off");
	}

	this->m_bSetBonusEnabled = EGSetBonusReadBool(Ini, "SetBonus", "Enabled", false);

	for (int i = 0; i < MAX_EGSETBONUS_CLASS; i++)
	{
		sprintf(szKey, "%sPercent", s_szEGSetBonusClass[i]);
		this->m_dClassPercent[i] = EGSetBonusReadDouble(Ini, "SetBonus", szKey, 0.0);
	}

	this->m_iAllExcellentMultplr = Ini.ReadInt("SetBonus", "AllExcellentMultplr", 0);
	this->m_iAllLuckMultplr = Ini.ReadInt("SetBonus", "AllLuckMultplr", 0);
	this->m_iAllLevelDivider = Ini.ReadInt("SetBonus", "AllLevelDivider", 2);
	this->m_iAllZatockaDivider = Ini.ReadInt("SetBonus", "AllZatockaDivider", 1);
	this->m_iDmgDefPercent = Ini.ReadInt("SetBonus", "DmgDefPercent", 1);
	this->m_iCritDmgPercent = Ini.ReadInt("SetBonus", "CritDmgPercent", 1);

	for (int i = 0; i < MAX_EGSETBONUS_STEP; i++)
	{
		sprintf(szKey, "SetIndex%d", i + 1);
		this->m_iSetIndex[i] = Ini.ReadInt("SetBonus", szKey, 1);
		sprintf(szKey, "MaxRate%d", i + 1);
		this->m_iMaxRate[i] = Ini.ReadInt("SetBonus", szKey, 1);
	}

	this->m_iLvlBonusEnabled = Ini.ReadInt("LvlBonus", "Enabled", 0);
	this->m_iLifeMultpr = Ini.ReadInt("LvlBonus", "LifeMultpr", 100);
	this->m_iLifeDivider = Ini.ReadInt("LvlBonus", "LifeDivider", 1);
	this->m_iExDmgMultpr = Ini.ReadInt("LvlBonus", "ExDmgMultpr", 1);
	this->m_iExDmgDivider = Ini.ReadInt("LvlBonus", "ExDmgDivider", 1);
	this->m_iDmgMultpr = Ini.ReadInt("LvlBonus", "DmgMultpr", 1);
	this->m_iDmgDivider = Ini.ReadInt("LvlBonus", "DmgDivider", 1);
	this->m_iDefMultpr = Ini.ReadInt("LvlBonus", "DefMultpr", 1);
	this->m_iDefDivider = Ini.ReadInt("LvlBonus", "DefDivider", 1);

	int * lpDivider[6] = { &this->m_iAllLevelDivider, &this->m_iAllZatockaDivider, &this->m_iLifeDivider, &this->m_iExDmgDivider,
		&this->m_iDmgDivider, &this->m_iDefDivider };

	for (int i = 0; i < 6; i++)
	{
		if (*lpDivider[i] == 0)
		{
			*lpDivider[i] = 1;
		}
	}
}

// dump 1402DAA50: the score of the equipped items 0..6 (any item code, no validity check): drop levels / AllLevelDivider + item levels /
// AllZatockaDivider + luck * AllLuckMultplr + excellent options * AllExcellentMultplr, then score * class percent + score. DmgDefPercent
// of it is a percent of the defense, attack and magic damage, CritDmgPercent of it the critical damage, and the score by the MaxRate of
// its step the life. Buff 97 marks a score above 0 (removed at 0); a disabled [SetBonus] leaves the buff as it is
void CEGSetBonus::CalcSetBonus(OBJECTSTRUCT * lpObj)
{
	if (this->m_bSetBonusEnabled == false)
	{
		return;
	}

	int iExcellent = 0;
	int iLevel = 0;
	int iLuck = 0;
	int iDropLevel = 0;

	for (int i = 0; i < 7; i++)	// 1402DAABD..1402DAC37
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->m_Type == -1)
		{
			continue;
		}

		iExcellent += GetItemExcellentOptionCount(lpItem);	// 1406BD840
		iLevel += lpItem->m_Level;	// CItem+0xC
		iLuck += lpItem->m_Option2;	// CItem+0xC1
		iDropLevel += ItemAttribute[lpItem->m_Type].Level;	// 1406B7020
	}

	int iScore = iDropLevel / this->m_iAllLevelDivider + iLevel / this->m_iAllZatockaDivider + iLuck * this->m_iAllLuckMultplr +
		iExcellent * this->m_iAllExcellentMultplr;

	double dClassPercent = (lpObj->Class >= 0 && lpObj->Class < MAX_EGSETBONUS_CLASS) ? this->m_dClassPercent[lpObj->Class] : 0.0;

	iScore = (int)((double)iScore * dClassPercent + (double)iScore);	// 1402DAC7D

	int iRate = iScore * this->m_iDmgDefPercent / 100;
	int iCriticalDamage = iScore * this->m_iCritDmgPercent / 100;
	int iLifeRate = 1;	// 1402DACD2: MaxRate9 from SetIndex9 on, then the MaxRate of each lower SetIndex the score is under

	if (iScore >= this->m_iSetIndex[MAX_EGSETBONUS_STEP - 1])
	{
		iLifeRate = this->m_iMaxRate[MAX_EGSETBONUS_STEP - 1];
	}

	for (int i = MAX_EGSETBONUS_STEP - 2; i >= 0; i--)
	{
		if (iScore < this->m_iSetIndex[i])
		{
			iLifeRate = this->m_iMaxRate[i];
		}
	}

	int iLife = iScore * iLifeRate;

	lpObj->m_Defense += lpObj->m_Defense * iRate / 100;	// obj+0xA58
	lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * iRate / 100;
	lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * iRate / 100;
	lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * iRate / 100;
	lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * iRate / 100;
	lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * iRate / 100;
	lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * iRate / 100;
	lpObj->m_PlayerData->SetOpAddCriticalDamage += iCriticalDamage;	// PlayerData+0xA7C0
	lpObj->AddLife += iLife;	// obj+0xE0
	lpObj->m_PlayerData->m_iEGSetBonusScore = iScore;	// 1402DAEBD: PlayerData+0x12634, any score (gObjSetState re-adds buff 97 above 0)

	if (iScore <= 0)	// 1402DAFCA
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SANTA_LUCKY) == TRUE)
		{
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_SANTA_LUCKY);
		}

		return;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SANTA_LUCKY) == FALSE)	// buff 97, permanent
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_SANTA_LUCKY, 0, 0, 0, 0, -10);
	}

	PMSG_EG_SETBONUS_INFO pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0xB3, sizeof(pMsg));
	pMsg.iScore = iScore;
	pMsg.iAttackRate = iRate;
	pMsg.iMagicRate = iRate;
	pMsg.iDefenseRate = iRate;
	pMsg.iCriticalDamage = iCriticalDamage;
	pMsg.iLife = iLife;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);	// 1402DAFC3
}

// dump 1402DA760: Character.LVLB (PlayerData+0x12604, gObjSetCharacter) above 0 gives LifeMultpr / LifeDivider life and ExDmgMultpr /
// ExDmgDivider excellent damage per point, DmgMultpr / DmgDivider (at least 1) percent of the attack and magic damage and DefMultpr /
// DefDivider (at least 1) percent of the defense; buff 93 marks it. At 0 the dump removes buff 93 only when it is not active (the check
// is inverted, 1402DAA23), so an active buff 93 stays: nothing is done
void CEGSetBonus::CalcLvlBonus(OBJECTSTRUCT * lpObj)
{
	if (this->m_iLvlBonusEnabled == 0)
	{
		return;
	}

	int iLvlBonus = lpObj->m_PlayerData->m_iLVLB;

	if (iLvlBonus <= 0)
	{
		return;
	}

	int iLife = this->m_iLifeMultpr * iLvlBonus / this->m_iLifeDivider;
	int iExcellentDamage = this->m_iExDmgMultpr * iLvlBonus / this->m_iExDmgDivider;
	int iAttackRate = this->m_iDmgMultpr * iLvlBonus / this->m_iDmgDivider;
	int iDefenseRate = this->m_iDefMultpr * iLvlBonus / this->m_iDefDivider;

	if (iAttackRate < 1)
	{
		iAttackRate = 1;
	}

	if (iDefenseRate < 1)
	{
		iDefenseRate = 1;
	}

	lpObj->AddLife += iLife;	// 1402DA7C7
	lpObj->m_PlayerData->SetOpAddExDamage += iExcellentDamage;	// PlayerData+0xA7BC
	lpObj->m_AttackDamageMinRight += lpObj->m_AttackDamageMinRight * iAttackRate / 100;
	lpObj->m_AttackDamageMaxRight += lpObj->m_AttackDamageMaxRight * iAttackRate / 100;
	lpObj->m_AttackDamageMinLeft += lpObj->m_AttackDamageMinLeft * iAttackRate / 100;
	lpObj->m_AttackDamageMaxLeft += lpObj->m_AttackDamageMaxLeft * iAttackRate / 100;
	lpObj->m_MagicDamageMin += lpObj->m_MagicDamageMin * iAttackRate / 100;
	lpObj->m_MagicDamageMax += lpObj->m_MagicDamageMax * iAttackRate / 100;
	lpObj->m_Defense += lpObj->m_Defense * iDefenseRate / 100;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SANTA_PROTECT) == FALSE)	// buff 93, permanent
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_SANTA_PROTECT, 0, 0, 0, 0, -10);
	}

	PMSG_EG_LVLBONUS_INFO pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0xB5, sizeof(pMsg));
	pMsg.iLvlBonus = iLvlBonus;
	pMsg.iDefenseRate = iDefenseRate;
	pMsg.iAttackRate = iAttackRate;
	pMsg.iMagicRate = iAttackRate;
	pMsg.iExcellentDamage = iExcellentDamage;
	pMsg.iUnk18[0] = 0;
	pMsg.iUnk18[1] = 0;
	pMsg.iLife = iLife;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);	// 1402DA9FC
}
