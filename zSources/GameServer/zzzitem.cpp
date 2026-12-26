//////////////////////////////////////////////////////////////////////
// zzzitem.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
// GS-N 0.99.60T 0x004E5740 - Status Completed :)
// GS-N	1.00.18	JPN	0x0051E110	-	Completed

#include "StdAfx.h"
#include "zzzitem.h"
#include "AbilityCard.h"
#include "ArtifactSystem.h"
#include "SetItemOption.h"
#include "TLog.h"
#include "JewelOfHarmonySystem.h"
#include "ItemSystemFor380.h"
#include "user.h"
#include "ItemSocketOptionSystem.h"
#include "configread.h"
#include "GameMain.h"
#include "classdef.h"
#include "LuckyItemManager.h"
#include "PentagramSystem.h"
#include "MuunSystem.h"
#include "WingGradedOption.h"
#include "EarringAttribute.h"
#include "ItemOptionTypeMng.h"
#include "FormulaData.h"
#include "HarmonyOptionRenewal.h"
#include "DSProtocol.h"
#include "WingCoreSystem.h"

ITEM_ATTRIBUTE ItemAttribute[MAX_ITEMS];
CPetItemExp gPetItemExp;
int g_MaxItemIndexOfEachItemType[MAX_TYPE_ITEMS];
RESETITEMLIST gObjResetItem[1000];

CItem::CItem()
{
	this->Clear();
}

// S22 IGC.GameServer_R_dump.exe sub_1406B3080: custom option storage starts empty.
void CItem::Clear()	// Fine
{
	this->m_Type =-1;
	this->m_Level =0;
	this->m_Part=0;
	this->m_Class=0;
	this->m_TwoHand=0;
	this->m_AttackSpeed=0;
	this->m_DamageMin=0;
	this->m_DamageMax=0;
	this->m_AttackRate = 0;
	this->m_SuccessfulBlocking=0;
	this->m_Defense=0;
	this->m_MagicDefense =0;
	this->m_Durability=0;
	this->m_SpecialNum=0;
	this->m_Value=0;
	this->m_Option1 =0;
	this->m_Option2 =0;
	this->m_Option3 =0;
	this->m_NewOption =0;
	this->m_Number =0;
	this->m_DurabilitySmall =0;
	this->m_iPShopValue=-1;
	this->m_bItemExist=true;
	this->m_CurrentDurabilityState=-1;
	this->m_SetOption=0;
	this->m_QuestItem=false;
	this->m_CombatPower=0;

	memset(this->m_Special, 0, sizeof(this->m_Special));
	memset(this->m_SpecialValue, 0, sizeof(this->m_SpecialValue));
	memset(this->m_Resistance, 0, sizeof(this->m_Resistance));

	this->m_IsLoadPetItemInfo=0;
	this->m_PetItem_Level =1;
	this->m_PetItem_Exp =0;
	this->m_Leadership=0;
	this->m_JewelOfHarmonyOption = 0;
	this->m_ItemOptionEx = 0;
	this->m_BonusSocketOption = -1;
	memset(this->m_SocketOption, -1, sizeof(this->m_SocketOption));
	#if(GAMESERVER_UPDATE>=2201)
	memset(this->m_CustomOptionData, 0xFF, sizeof(this->m_CustomOptionData));	// S22 sub_1406B3080.
	#endif
	this->m_PeriodItemOption = 0;
	memset(this->m_ExtOption, -1, sizeof(this->m_ExtOption));
	memset(this->m_btHarmonyOption, -1, sizeof(this->m_btHarmonyOption));
	memset(this->m_wHarmonyValue, -1, sizeof(this->m_wHarmonyValue));
	this->m_bHarmonyData = false;
	this->m_iVoucherState = 0;
	this->m_btVoucherReward = 0xFF;
	this->m_btVoucherOptionSet = 0xFF;
	this->m_ImproveDurabilityRate = 0;
	this->m_btDropFlag = 0;	// dump CItem__Clear: WORD +314 = 0
	this->m_bRestricted = false;
	this->m_wExtendedOptionBuff = 0;	// dump CItem__Clear (dword at +310)
	// the dump clears the extended options only in the constructor (1406B3010); the port reuses cleared CItem temporaries
	memset(this->m_ExtendedOption, 0, sizeof(this->m_ExtendedOption));
	this->m_btExtendedOptionCount = 0;
	this->m_btLegendarySetType = LEGENDARY_SET_BONUS_NONE;	// dump 1406B31A5: byte +308 = 0xFF
	this->m_wLegendarySetValue = 0;	// dump 1406B31AC
}

// S22 IGC.GameServer_R_dump.exe sub_1406B31D0: unsigned WORD item code 0..0x2BFF.
// ItemAttribute capacity (MAX_ITEMS) is a separate loader contract and must not widen this predicate.
BOOL CItem::IsItem()
{
	return (WORD)this->m_Type <= 0x2BFF;
}

// S22 IGC.GameServer_R_dump.exe sub_1406BDBA0.
bool CItem::HasCustomOptions() const
{
	#if(GAMESERVER_UPDATE>=2201)
	for (int i = MAX_DYNAMIC_OPTION_SLOT; i < DYNAMIC_OPTION_DATA_SIZE; i++)
	{
		if (this->m_CustomOptionData[i] != 0xFF)
		{
			return true;
		}
	}
	#endif

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_1406B31E0: not for socket items, pentagrams, errtels, muuns, evolution stones and ride pets
// (KindB 79), which use m_SetOption for other data, nor for a type without a set in SetItemType (CSetItemOption::IsSetItem)
int CItem::IsSetItem() // Good
{
	if (this->m_Type < 0 || this->IsItem() == FALSE)
	{
		return 0;
	}
	else
	{
		// S22 socket items keep the socket slot high bits in m_SetOption (ItemSocketOptionSystem.h); the dump asks
		// IsSocketItem (1404E4C30), every socket capable type is excluded here
		if (g_SocketOptionSystem.IsEnableSocketItem(this->m_Type) == true)
		{
			return 0;
		}

		if (g_PentagramSystem.IsKindPentagram(this->m_Type) == true || g_PentagramSystem.IsErrtel(this->m_Type) == true)
		{
			return 0;
		}

		if (g_CMuunSystem.IsMuunItem(this->m_Type) == true || g_CMuunSystem.IsStoneofEvolution(this->m_Type) == true)
		{
			return 0;
		}

		if (GetItemKindB(this->m_Type) == ITEM_KIND_B_RIDE_PET || gSetItemOption.IsSetItem(this->m_Type) == FALSE)
		{
			return 0;
		}

		if ((this->m_SetOption & 0x30) != 0)	// S22 tiers III / IV (dump 1406B31E0)
		{
			return this->m_SetOption & 0x30;
		}

		return this->m_SetOption & 3;
	}
}

// dump 1403FCB60 on <ExcellentOption>: the per level value of a legendary item (every %d of the formula is the item level), added
// to the stat as a double
static void AddLegendaryLevelValue(WORD & wValue, int iFormula, int iLevel)
{
	double dArgs[4] = { (double)iLevel, (double)iLevel, (double)iLevel, (double)iLevel };
	double dResult = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, iFormula, dArgs, 4, dResult);
	wValue = (WORD)(int)((double)wValue + dResult);
}

// dump 1406BDFB0: the legendary shields
static bool IsLegendaryShield(LPITEM_ATTRIBUTE p)
{
	return (p->ItemKindA >= ITEM_KIND_A_LEGENDARY_SHIELD && p->ItemKindA <= ITEM_KIND_A_LEGENDARY_LANCER_SHIELD) || p->ItemKindA == ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD;
}

// dump 1406B5208: the item kinds with the luck option (weapons, armors, mastery and legendary items, wings, capes)
static bool IsLuckOptionKind(LPITEM_ATTRIBUTE p)
{
	static const BYTE s_btKindA[] = { 1, 3, 14, 15, 18, 27, 33, 45, 46, 47, 48, 49, 55, 56 };
	static const BYTE s_btKindB[] = { 23, 24, 25, 26, 27, 28, 60, 62, 76, 80, 106 };

	for ( int i = 0; i < _countof(s_btKindA); i++ )
	{
		if ( s_btKindA[i] == p->ItemKindA )
		{
			return true;
		}
	}

	for ( int i = 0; i < _countof(s_btKindB); i++ )
	{
		if ( s_btKindB[i] == p->ItemKindB )
		{
			return true;
		}
	}

	return false;
}

static bool IsItemInList(int iType, const int * lpList, int iCount)
{
	for ( int i = 0; i < iCount; i++ )
	{
		if ( lpList[i] == iType )
		{
			return true;
		}
	}

	return false;
}

// dump 1406B5260..1406B5DD0 (CItem::Convert): the additional option (Option3, at most 4, 7 with Common.ini Is28Option, always 4 for
// the legendary items, which keep only the level). Weapons / staffs / shields / armors damage 80, magic 81, defense rate 82, defense
// 83; rings and pendants life recovery 85 (Ring of Magic 172, Pendant of Ability 173); the Dinorant bits 103 / 97 / 104. The wings
// pick the option from the NewOption bits 0x20 / 0x10 (85 life recovery, 80 damage, 81 magic, 83 defense, 113 curse) and some add
// 4 strength per level
void CItem::ConvertAdditionalOption(LPITEM_ATTRIBUTE p, BYTE btOption)
{
	static const int s_iRingPendant[] = { ITEMGET(13,8), ITEMGET(13,9), ITEMGET(13,10), ITEMGET(13,11), ITEMGET(13,12), ITEMGET(13,13),
		ITEMGET(13,20), ITEMGET(13,21), ITEMGET(13,22), ITEMGET(13,23), ITEMGET(13,24), ITEMGET(13,25), ITEMGET(13,26), ITEMGET(13,27),
		ITEMGET(13,28), ITEMGET(13,109), ITEMGET(13,110), ITEMGET(13,111), ITEMGET(13,112), ITEMGET(13,113), ITEMGET(13,114),
		ITEMGET(13,115), ITEMGET(13,171), ITEMGET(13,172), ITEMGET(13,173), ITEMGET(13,174), ITEMGET(13,175), ITEMGET(13,176) };
	// 85, 83 with 0x20, 81 with 0x10 (1406B5A86)
	static const int s_iWing604[] = { ITEMGET(12,27), ITEMGET(12,28), ITEMGET(12,37), ITEMGET(12,430), ITEMGET(12,152), ITEMGET(12,158),
		ITEMGET(12,159), ITEMGET(12,160), ITEMGET(12,180), ITEMGET(12,191), ITEMGET(12,192), ITEMGET(12,194), ITEMGET(12,195),
		ITEMGET(12,196), ITEMGET(12,198), ITEMGET(12,414), ITEMGET(12,348), ITEMGET(12,467), ITEMGET(12,468), ITEMGET(12,469),
		ITEMGET(12,489), ITEMGET(12,490), ITEMGET(12,496), ITEMGET(12,188), ITEMGET(12,190) };
	// 85, 83 with 0x20, else 80 with 0x10 (1406B5B4B)
	static const int s_iWing602[] = { ITEMGET(12,36), ITEMGET(12,431), ITEMGET(12,415), ITEMGET(12,181), ITEMGET(12,38), ITEMGET(12,432),
		ITEMGET(12,416), ITEMGET(12,182), ITEMGET(12,40), ITEMGET(12,434), ITEMGET(12,418), ITEMGET(12,184), ITEMGET(12,50), ITEMGET(12,436),
		ITEMGET(12,420), ITEMGET(12,186), ITEMGET(12,270), ITEMGET(12,437), ITEMGET(12,421), ITEMGET(12,187), ITEMGET(12,472),
		ITEMGET(12,473), ITEMGET(12,474), ITEMGET(12,189), ITEMGET(21,1), ITEMGET(21,2), ITEMGET(21,3), ITEMGET(21,5), ITEMGET(12,176),
		ITEMGET(12,177), ITEMGET(12,178), ITEMGET(12,193) };
	static const int s_iWingEternal[] = { ITEMGET(12,39), ITEMGET(12,433), ITEMGET(12,417), ITEMGET(12,183) };	// 85, 81 with 0x20, else 80 with 0x10
	static const int s_iWingDimension[] = { ITEMGET(12,43), ITEMGET(12,435), ITEMGET(12,419), ITEMGET(12,185) };	// 85, 81 with 0x10, else 113 with 0x20
	static const int s_iCloak[] = { ITEMGET(12,49), ITEMGET(12,428), ITEMGET(12,269), ITEMGET(12,429), ITEMGET(12,174), ITEMGET(12,175) };	// +4 str, 80 with 0x20 else 85
	static const int s_iMonsterWing[] = { ITEMGET(12,262), ITEMGET(12,279), ITEMGET(12,263), ITEMGET(12,280), ITEMGET(12,265), ITEMGET(12,282) };	// 85, 80 with 0x10

	int iType = this->m_Type;
	WORD & wSpecial = this->m_Special[this->m_SpecialNum];
	bool bLegendary = p->ItemKindA == ITEM_KIND_A_LEGENDARY_ARMOR || p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON || IsLegendaryShield(p) == true;
	BYTE btMax = ( bLegendary == false && g_ConfigRead.data.common.Is28Opt == true ) ? 7 : 4;	// 1404EBA30

	if ( btOption > btMax )
	{
		btOption = btMax;
	}

	if ( bLegendary == true )
	{
		this->m_Option3 = btOption;
	}

	else if ( iType >= 0 && iType < ITEMGET(12,0) )
	{
		wSpecial = ( iType < ITEMGET(5,0) ) ? 80 : ( iType < ITEMGET(6,0) ) ? 81 : ( iType < ITEMGET(7,0) ) ? 82 : 83;
		this->m_Option3 = btOption;
	}

	else if ( iType == ITEMGET(13,3) )	// Dinorant
	{
		this->m_Option3 = btOption;

		if ( (this->m_Option3 & 0x02) != 0 )
		{
			this->m_Special[this->m_SpecialNum] = 103;
			this->m_SpecialNum++;
		}

		if ( (this->m_Option3 & 0x04) != 0 )
		{
			this->m_Special[this->m_SpecialNum] = 97;
			this->m_SpecialNum++;
			this->m_AttackSpeed += g_ConfigRead.pet.DinorantAttackSpeedIncrease;
		}

		if ( (this->m_Option3 & 0x01) != 0 )
		{
			this->m_Special[this->m_SpecialNum] = 104;
		}

		return;
	}

	// 1406B5313: rings / pendants and the socket accessories (1406BE1D0)
	if ( IsItemInList(iType, s_iRingPendant, _countof(s_iRingPendant)) == true ||
		( iType >= ITEMGET(20,39) && iType <= ITEMGET(20,42) && g_SocketOptionSystem.IsEnableSocketItem(iType) == true ) )
	{
		wSpecial = ( iType == ITEMGET(13,24) ) ? 172 : ( iType == ITEMGET(13,28) ) ? 173 : 85;
		this->m_Option3 = btOption;

		if ( iType == ITEMGET(13,24) || iType == ITEMGET(13,28) )
		{
			return;
		}
	}

	BYTE btNewOption = this->m_NewOption;

	switch ( iType )	// 1406B5379: the 1st / 2nd wings
	{
		case ITEMGET(12,0):	case ITEMGET(12,132):
			wSpecial = 85;
			this->m_Option3 = btOption;
			return;

		case ITEMGET(12,1):	case ITEMGET(12,133):
		case ITEMGET(12,41):	case ITEMGET(12,131):
		case ITEMGET(12,155):
			wSpecial = 81;
			this->m_RequireStrength += 4 * btOption;
			this->m_Option3 = btOption;
			return;

		case ITEMGET(12,2):	case ITEMGET(12,134):
		case ITEMGET(12,173):	case ITEMGET(21,0):
		case ITEMGET(13,30):	case ITEMGET(12,130):	case ITEMGET(12,426):
			wSpecial = 80;
			this->m_RequireStrength += 4 * btOption;
			this->m_Option3 = btOption;
			return;

		case ITEMGET(12,3):	case ITEMGET(12,424):
			this->m_RequireStrength += 4 * btOption;
			this->m_Option3 = btOption;
			wSpecial = ( (btNewOption & 0x20) != 0 ) ? 85 : 80;
			return;

		case ITEMGET(12,4):	case ITEMGET(12,422):	case ITEMGET(12,156):	case ITEMGET(12,157):
			this->m_RequireStrength += 4 * btOption;
			this->m_Option3 = btOption;
			wSpecial = ( (btNewOption & 0x20) != 0 ) ? 81 : 85;
			return;

		case ITEMGET(12,5):	case ITEMGET(12,423):
			this->m_RequireStrength += 4 * btOption;
			this->m_Option3 = btOption;
			wSpecial = ( (btNewOption & 0x20) != 0 ) ? 80 : 85;
			return;

		case ITEMGET(12,6):	case ITEMGET(12,425):
			this->m_RequireStrength += 4 * btOption;
			this->m_Option3 = btOption;
			wSpecial = ( (btNewOption & 0x20) != 0 ) ? 80 : 81;
			return;

		case ITEMGET(12,42):	case ITEMGET(12,427):
			this->m_RequireStrength += 4 * btOption;
			this->m_Option3 = btOption;
			wSpecial = ( (btNewOption & 0x20) != 0 ) ? 81 : 113;
			return;

		case ITEMGET(12,264):	case ITEMGET(12,281):
			this->m_Option3 = btOption;
			wSpecial = ( (btNewOption & 0x10) != 0 ) ? 81 : 85;
			return;

		case ITEMGET(12,266):
			wSpecial = 85;
			this->m_Option3 = btOption;
			return;

		case ITEMGET(12,268):
			this->m_Option3 = btOption;
			wSpecial = ( (btNewOption & 0x20) != 0 ) ? 113 : ( (btNewOption & 0x10) != 0 ) ? 80 : 85;
			return;

		case ITEMGET(12,480):
			this->m_Option3 = btOption;
			wSpecial = 80;
			return;
	}

	if ( IsItemInList(iType, s_iCloak, _countof(s_iCloak)) == true )
	{
		this->m_RequireStrength += 4 * btOption;
		this->m_Option3 = btOption;
		wSpecial = ( (btNewOption & 0x20) != 0 ) ? 80 : 85;
	}

	else if ( IsItemInList(iType, s_iWing604, _countof(s_iWing604)) == true )
	{
		this->m_Option3 = btOption;
		wSpecial = ( (btNewOption & 0x20) != 0 ) ? 83 : ( (btNewOption & 0x10) != 0 ) ? 81 : 85;
	}

	else if ( IsItemInList(iType, s_iWing602, _countof(s_iWing602)) == true )
	{
		this->m_Option3 = btOption;
		wSpecial = ( (btNewOption & 0x20) != 0 ) ? 83 : ( (btNewOption & 0x10) != 0 ) ? 80 : 85;
	}

	else if ( IsItemInList(iType, s_iWingEternal, _countof(s_iWingEternal)) == true )
	{
		this->m_Option3 = btOption;
		wSpecial = ( (btNewOption & 0x20) != 0 ) ? 81 : ( (btNewOption & 0x10) != 0 ) ? 80 : 85;
	}

	else if ( IsItemInList(iType, s_iWingDimension, _countof(s_iWingDimension)) == true )
	{
		this->m_Option3 = btOption;
		wSpecial = ( (btNewOption & 0x10) != 0 ) ? 81 : ( (btNewOption & 0x20) != 0 ) ? 113 : 85;
	}

	else if ( IsItemInList(iType, s_iMonsterWing, _countof(s_iMonsterWing)) == true )
	{
		this->m_Option3 = btOption;
		wSpecial = ( (btNewOption & 0x10) != 0 ) ? 80 : 85;
	}
}

// dump 1406BE220: the SpeedServer starter items(mastery / set / growth armors of their kinds and the listed weapons)
static bool IsSpeedServerStarterItem(CItem * lpItem)
{
	static const int s_iArmors[] = { ITEMGET(6,34), ITEMGET(6,44), ITEMGET(6,60), ITEMGET(6,70), ITEMGET(6,87), ITEMGET(6,102) };
	static const int s_iItems[] = { ITEMGET(0,42), ITEMGET(0,44), ITEMGET(0,46), ITEMGET(0,56), ITEMGET(0,71), ITEMGET(0,89), ITEMGET(0,105),
		ITEMGET(2,22), ITEMGET(2,32), ITEMGET(2,60), ITEMGET(3,19), ITEMGET(3,24), ITEMGET(4,28), ITEMGET(4,34), ITEMGET(4,48), ITEMGET(5,41),
		ITEMGET(5,43), ITEMGET(5,57), ITEMGET(5,73), ITEMGET(5,86), ITEMGET(5,114), ITEMGET(5,133), ITEMGET(12,266), ITEMGET(12,267),
		ITEMGET(12,480), ITEMGET(13,268) };
	int iType = lpItem->m_Type;
	BYTE btKindA = ItemAttribute[iType].ItemKindA;

	if ( btKindA == 15 || btKindA == 18 || btKindA == 27 || btKindA == 33 || btKindA == 55 )
	{
		for ( int i = 0; i < _countof(s_iArmors); i++ )
		{
			if ( s_iArmors[i] == iType )
			{
				return true;
			}
		}

		if ( lpItem->IsSetItem() != FALSE || ItemAttribute[iType].ItemKindB == ITEM_KIND_B_GROWTH_ARMOR )
		{
			return true;
		}
	}

	for ( int i = 0; i < _countof(s_iItems); i++ )
	{
		if ( s_iItems[i] == iType )
		{
			return true;
		}
	}

	return false;
}

// dump 1406B3D58: the other SpeedServer items with level requirement 1
static bool IsSpeedServerLevelOneItem(int iType)
{
	static const int s_iItems[] = { ITEMGET(0,42), ITEMGET(0,44), ITEMGET(0,46), ITEMGET(0,56), ITEMGET(0,71), ITEMGET(0,89), ITEMGET(0,105),
		ITEMGET(2,22), ITEMGET(2,32), ITEMGET(2,60), ITEMGET(3,19), ITEMGET(3,24), ITEMGET(4,36), ITEMGET(4,42), ITEMGET(4,56), ITEMGET(5,73),
		ITEMGET(5,75), ITEMGET(5,89), ITEMGET(5,105), ITEMGET(5,118), ITEMGET(5,146), ITEMGET(5,165), ITEMGET(6,34), ITEMGET(6,44),
		ITEMGET(6,60), ITEMGET(6,70), ITEMGET(6,87), ITEMGET(6,102) };

	for ( int i = 0; i < _countof(s_iItems); i++ )
	{
		if ( s_iItems[i] == iType )
		{
			return true;
		}
	}

	return false;
}

void CItem::Convert(int type, BYTE Option1, BYTE Option2, BYTE Option3, BYTE Attribute2, BYTE SetOption, BYTE ItemEffectEx, BYTE *SocketOption, BYTE SocketBonusOption, BYTE PeriodItemOption, BYTE DbVersion)
{
	int _type;
	int ItemLevel;
	LPITEM_ATTRIBUTE p;
	int SOption;
	int SOptionStatValue;
	int iChaosItem;
	int i;
	
	_type = type;
	
	if ( _type >MAX_ITEMS-1)
	{
		g_Log.AddC(TColor::Red,  "error-L1 : ItemIndex error %d", _type);
	}
	
	p=&ItemAttribute[_type];
	this->m_serial=ItemAttribute[_type].Serial ;
	this->m_Type=type;
	
	if ( (DbVersion ) <= 2)
	{
		this->m_Type=_type;
	}

	this->m_NewOption =Attribute2;
	
	if (p->OptionFlag  == 0)
	{
		this->m_NewOption=0;
	}

	if ( ((_type >= ITEMGET(12,3) ) && (_type <= ITEMGET(12,6) ) ) || ((_type >= ITEMGET(12,36) ) && (_type <= ITEMGET(12,40) ) ) || (_type == ITEMGET(13,30) ) || (_type == ITEMGET(12,41)) || (_type == ITEMGET(12,42)) || (_type == ITEMGET(12,43)) || (_type == ITEMGET(12,49)) || (_type == ITEMGET(12,50)) || ((_type >= ITEMGET(12,262) && _type <= ITEMGET(12,265))) ) //Third Wings Fix
	{
		Attribute2=0;
	}

	if ( _type == ITEMGET(13,37) )
		Attribute2 = 0;

	BYTE btSocketHighBits = SetOption;	// S22 socket items: slot 0..3 high bits (dump CItem::Convert)
	SetOption = SetOption & 15;
		
	SOption=SetOption & 3;
	SOptionStatValue=0;

	if (SOption != 1 && SOption != 2)
	{
		SOption=0;
	}

	if ( (( (SetOption>>2) & 3) != 1) && ( ((SetOption>>2) & 3) != 2) )
	{
		SOption=0;
	}

	// dump 1406B32A0: the set option (the S22 tiers III / IV, 0x10 / 0x20 with no valid low bits, keep the whole byte), else the socket
	// slot high bits of the socket items
	if ( gSetItemOption.IsSetItem(_type) != 0 && SOption != 0 )
	{
		this->m_SetOption = SetOption;
		SOptionStatValue = (SetOption >> 2) & 3;
	}

	else if ( gSetItemOption.IsSetItem(_type) != 0 && btSocketHighBits != 0xFF && ( (btSocketHighBits & 0x30) == 0x10 || (btSocketHighBits & 0x30) == 0x20 ) )
	{
		this->m_SetOption = btSocketHighBits;
		SOptionStatValue = (btSocketHighBits & 0x0F) >> 2;
	}

	else if ( g_SocketOptionSystem.IsEnableSocketItem(_type) == true )
	{
		this->m_SetOption = btSocketHighBits;
	}

	else
	{
		this->m_SetOption = 0;
	}

	this->m_ItemOptionEx = ItemEffectEx;

	// dump 1406B3340..1406B3700: the socket bytes by item kind (the loaders pass them for every item). The pentagram, errtel and
	// mithril checks are the item wrappers (1405BC4E0 / 1405BC5D0 / 1405BC700 at 1406B348D / 1406B34A4 / 1406B34BB): a valid item
	// that is not an expired period item, by the period byte the item has before this Convert (set below, 1406B38AB)
	bool bPentagramSystemItem = this->IsItem() == TRUE && this->IsPeriodItemExpire() == FALSE;
	bool bPentagram = bPentagramSystemItem == true && g_PentagramSystem.IsKindPentagram(_type) == true;
	bool bErrtel = bPentagramSystemItem == true && g_PentagramSystem.IsErrtel(_type) == true;

	if (g_SocketOptionSystem.IsEnableSocketItem(this) == true)
	{
		if (SocketOption)
		{
			this->m_BonusSocketOption = SocketBonusOption;

			for (int i = 0; i < 5; i++)
			{
				this->m_SocketOption[i] = SocketOption[i];
			}
		}

		if (g_SocketOptionSystem.IsSocketItem(this) == true)
		{
			this->m_JewelOfHarmonyOption = 0;
			this->m_ItemOptionEx = 0;

			// bits 4-5 of the excellent byte are the slot 4 high bits
			Attribute2 &= 0xCF;

			if (g_ConfigRead.data.common.SocketExcLimit == false)
			{
				Attribute2 = 0;
				this->m_NewOption &= 0x30;
			}
		}
	}

	else if ( bPentagram == true || bErrtel == true )	// dump 1405BC4E0 / 1405BC5D0: pentagrams (mastery ones included) and errtels
	{
		if (SocketOption)
		{
			this->m_BonusSocketOption = SocketBonusOption;

			for (int i = 0; i < 5; i++)
			{
				this->m_SocketOption[i] = SocketOption[i];
			}
		}

		this->m_ItemOptionEx = 0;
		this->m_JewelOfHarmonyOption = 0;
		Attribute2 = 0;
		this->m_NewOption = 0;

		// dump 1406B33F6 / 1406B35E8: a mastery errtel keeps the whole set option byte (its errtel set), the other errtels 0xFF; a mastery
		// pentagram keeps its option slot 0 there, a pentagram the open flag of its first slot (1406B380A / 1406B381D: the errtel and
		// mastery errtel wrappers; this branch is only reached by a valid, not expired item)
		if ( bErrtel == true )
		{
			this->m_SetOption = ( g_PentagramSystem.IsMasteryErrtel(_type) == true ) ? btSocketHighBits : 0xFF;
		}

		else if ( p->MasteryPentagram == true && p->ItemKindA == ITEM_KIND_A_PENTAGRAM_MASTERY && p->ItemKindB == 43 )
		{
			// dump 1406B37EB (IsMasteryPentagram 1405BC550): an empty option slot 0 (0) is stored as none (0xFF)
			this->m_SetOption = ( btSocketHighBits == 0 ) ? 0xFF : btSocketHighBits;
		}

		else
		{
			this->m_SetOption = ( this->m_SocketOption[0] == 0xFF ) ? 0xFF : 0;
		}
	}

	else if (bPentagramSystemItem == true && g_PentagramSystem.IsMithril(_type) == true)	// dump 1405BC700 (1406B34BB): only the bonus socket option
	{
		this->m_BonusSocketOption = SocketBonusOption;

		for (int i = 0; i < 5; i++)
		{
			this->m_SocketOption[i] = 0xFF;
		}
	}

	else if (g_CMuunSystem.IsMuunItem(this) == true)
	{
		if (SocketOption)
		{
			this->m_BonusSocketOption = SocketBonusOption;

			for (int j = 0; j < 5; ++j)
			{
				this->m_SocketOption[j] = SocketOption[j];
			}
		}

		this->m_ItemOptionEx = 0;
		this->m_SetOption = 0;
		Attribute2 = 0;
		this->m_NewOption = 0;
		this->m_JewelOfHarmonyOption = 0;
	}

	else if (g_CMuunSystem.IsStoneofEvolution(this) == true)
	{
		if (SocketOption)
		{
			this->m_BonusSocketOption = 0;

			for (int k = 0; k < 5; ++k)
			{
				this->m_SocketOption[k] = SocketOption[k];
			}
		}

		this->m_ItemOptionEx = 0;
		this->m_SetOption = 0;
		Attribute2 = 0;
		this->m_NewOption = 0;
		this->m_JewelOfHarmonyOption = 0;
	}

	else if (g_EarringAttribute.IsEarring(type) == true)	// sockets 0..4 = earring options (EarringAttribute.h); dump 1403D38F0 (KindA 19)
	{
		if (SocketOption)
		{
			for (int i = 0; i < 5; i++)
			{
				this->m_SocketOption[i] = SocketOption[i];
			}
		}

		this->m_BonusSocketOption = 0;
		this->m_ItemOptionEx = 0;
		this->m_SetOption = 0;
		this->m_JewelOfHarmonyOption = 0;
		Attribute2 = 0;
		this->m_NewOption = 0;
	}

	else if (p->ItemKindB == WING_GRADED_KINDB_4TH || g_WingCoreSystem.IsCoreWing(type) == true)	// 4th / 5th wings: graded options / core index
	{
		if (SocketOption)
		{
			this->m_BonusSocketOption = SocketBonusOption;

			for (int i = 0; i < 5; i++)
			{
				this->m_SocketOption[i] = SocketOption[i];
			}
		}

		this->m_ItemOptionEx = 0;
		this->m_SetOption = 0;
		this->m_JewelOfHarmonyOption = 0;
	}

	else if (g_ArtifactSystem.IsArtifactItem(type) == true)	// option sets and values (ArtifactSystem.h); dump 1402A2E60 (KindA 28)
	{
		if (SocketOption)
		{
			this->m_BonusSocketOption = SocketBonusOption;

			for (int i = 0; i < 5; i++)
			{
				this->m_SocketOption[i] = SocketOption[i];
			}
		}

		this->m_ItemOptionEx = 0;
		this->m_SetOption = 0;
		this->m_JewelOfHarmonyOption = 0;
		Attribute2 = 0;
		this->m_NewOption = 0;
	}

	else if (p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON || IsLegendaryShield(p) == true)	// dump 1406BDFE0: weapon options / bonus option in 3 / 4
	{
		Attribute2 = 0;
		this->m_NewOption = 0;
		this->m_BonusSocketOption = 0;
		this->m_SocketOption[0] = 0xFF;
		this->m_SocketOption[1] = 0xFF;
		this->m_SocketOption[2] = 0xFF;
		this->m_SocketOption[3] = (SocketOption != NULL) ? SocketOption[3] : 0xFF;
		this->m_SocketOption[4] = (SocketOption != NULL) ? SocketOption[4] : 0xFF;
	}

	else
	{
		// dump 1406B36A0: the other items keep the five bytes (guardian / ability card options, the S22 excellent option numbers 6..), the
		// pets (1406BE960) none
		this->m_BonusSocketOption = 0;

		for (int i = 0; i < 5; i++)
		{
			this->m_SocketOption[i] = ( SocketOption != NULL && ChaosMixGetPetItemType(_type) == -1 ) ? SocketOption[i] : 0xFF;
		}
	}

	this->m_PeriodItemOption = PeriodItemOption;
	memset( this->m_SkillResistance , 0, sizeof(this->m_SkillResistance) );
	
	if ( _type == ITEMGET(0,19) || _type == ITEMGET(4,18) || _type == ITEMGET(5,10) || _type == ITEMGET(2,13))
	{
		Attribute2=0;
	}

	iChaosItem = 0;

	if ( this->m_Type == ITEMGET(2,6) )
	{
		iChaosItem = 15;
	}
	else if ( this->m_Type == ITEMGET(5,7) )
	{
		iChaosItem = 25;
	}
	else if ( this->m_Type == ITEMGET(4,6) )
	{
		iChaosItem = 30;
	}

	// dump 1406B3895: the excellent bonus of the stats (1406BA490) is not for the 2nd / 3rd / 4th / 5th wings, capes, monster wings,
	// Fenrir, angel / blessed archangel items and earrings
	BOOL bExcellent = this->IsExtItem();

	if ( (p->ItemKindB >= ITEM_KIND_B_WING_2ND && p->ItemKindB <= ITEM_KIND_B_MONSTER_WING) || p->ItemKindB == WING_GRADED_KINDB_4TH ||
		p->ItemKindB == WING_GRADED_KINDB_5TH || _type == ITEMGET(13,37) || p->ItemCategory == ITEMTYPE_ANGEL ||
		p->ItemCategory == ITEMTYPE_BLESSED_ARCHANGEL || p->ItemKindA == ITEM_KIND_A_EARRING )
	{
		bExcellent = FALSE;
	}

	if ( ItemGetDurability(this->m_Type, 0, 0, 0) != 0 )
	{
		this->m_BaseDurability = (float)ItemGetDurability(this->m_Type, this->m_Level, bExcellent, this->IsSetItem() );
	}
	else
	{
		this->m_BaseDurability = 0;
	}

	// dump 1406B3ACA: the HarmonyOptionRenewal durability option (9, 10 on the defensive items) adds its value, at most 255
	if ( g_HarmonyOptionRenewal.HasOptions(this) == true )
	{
		int iHarmonyType = g_HarmonyOptionRenewal.GetHarmonyType(this->m_Type);
		BYTE btDurabilityOption = ( iHarmonyType == HARMONY_RENEWAL_TYPE_DEFENSIVE ) ? 10 : 9;

		for ( int k = 0; k < 3 && iHarmonyType != HARMONY_RENEWAL_TYPE_NONE; k++ )
		{
			if ( this->m_btHarmonyOption[k] == btDurabilityOption )
			{
				this->m_BaseDurability += (short)this->m_wHarmonyValue[k];
				break;
			}
		}
	}

	if ( this->m_BaseDurability > 255.0f )
	{
		this->m_BaseDurability = 255.0f;
	}

	this->m_DurabilityState[0] = this->m_BaseDurability * 0.5f;
	this->m_DurabilityState[1] = this->m_BaseDurability * 0.3f;
	this->m_DurabilityState[2] = this->m_BaseDurability * 0.2f;
	if (g_SocketOptionSystem.IsSeedSphereItem(this->m_Type))
		this->m_Durability = g_SocketOptionSystem.GetSeedSphereItemLevel(this->m_Type);
	this->m_Value = p->Value;
	this->m_AttackSpeed = p->AttackSpeed;
	this->m_TwoHand = p->TwoHand;
	this->m_DamageMin = p->DamageMin;
	this->m_DamageMax = p->DamageMax;
	this->m_SuccessfulBlocking = p->SuccessfulBlocking;
	this->m_Defense = p->Defense;
	this->m_MagicDefense = p->MagicDefense;
	this->m_WalkSpeed = p->WalkSpeed;
	this->m_serial = p->Serial;
	this->m_QuestItem = (bool)p->QuestItem;
	this->m_RequireLeaderShip = 0;

	this->m_CombatPower = p->CombatPower;	// dump 1406B3CE4

	if ( (type >> 9) != 5 || p->ItemKindB != ITEM_KIND_B_BOOK_SUMMONER )	// dump 1406B3C2A: the summoner books have curse
	{
		this->m_Magic = p->MagicPW;
		this->m_CurseSpell = 0;
	}
	else
	{
		this->m_Magic = 0;
		this->m_CurseSpell = p->MagicPW;
	}

	if ( this->m_Durability == 0 )
	{
		this->m_CurrentDurabilityState = 1;
	}
	else if ( this->m_Durability < this->m_DurabilityState[2] )
	{
		this->m_CurrentDurabilityState = (float)0.5;
	}
	else if ( this->m_Durability < this->m_DurabilityState[1] )
	{
		this->m_CurrentDurabilityState = (float)0.3;
	}
	else if ( this->m_Durability < this->m_DurabilityState[0] )
	{
		this->m_CurrentDurabilityState = (float)0.2;
	}
	else
	{
		this->m_CurrentDurabilityState = 0.0;
	}

	memcpy(this->m_RequireClass, p->RequireClass , sizeof(this->m_RequireClass));

	for ( i = 0; i<MAX_ITEM_SPECIAL_ATTRIBUTE ; i++ )
	{
		this->m_Resistance[i] = p->Resistance[i] * this->m_Level;
	}

	ItemLevel = p->Level;

	if ( bExcellent != FALSE || this->IsSetItem() != 0 )
	{
		ItemLevel = p->Level + 25;
	}

	// dump 1406B3A0B: the ItemList.xml requirements are the values of the item (+0), not the 9.5 formula; a SpeedServer takes a tenth
	// of the stat requirements of its starter weapons
	bool bSpeedServer = g_ConfigRead.server.GetServerEventType() == SERVER_EVENT_SPEEDSERVER;
	bool bSpeedStrDex = bSpeedServer == true && (_type == ITEMGET(0,56) || _type == ITEMGET(3,24));
	bool bSpeedStat = bSpeedServer == true && (_type == ITEMGET(0,46) || _type == ITEMGET(0,56) || _type == ITEMGET(3,19) || _type == ITEMGET(3,24));

	this->m_RequireStrength = (bSpeedStrDex == true) ? p->RequireStrength / 10 : p->RequireStrength;
	this->m_RequireDexterity = (bSpeedStrDex == true) ? p->RequireDexterity / 10 : p->RequireDexterity;
	this->m_RequireEnergy = (bSpeedStat == true) ? p->RequireEnergy / 10 : p->RequireEnergy;
	this->m_RequireVitality = (bSpeedStat == true) ? p->RequireVitality / 10 : p->RequireVitality;
	this->m_RequireLeaderShip = (bSpeedStat == true) ? (WORD)p->RequireLeadership / 10 : (WORD)p->RequireLeadership;

	if ( _type == ITEMGET(12,11) )	// Orb of Summoning: the energy by level (dump 1406B3B5A)
	{
		static const WORD s_wSummonOrbEnergy[7] = { 30, 60, 90, 130, 170, 210, 300 };

		this->m_RequireEnergy = (this->m_Level >= 0 && this->m_Level < 7) ? s_wSummonOrbEnergy[this->m_Level] : 0;
	}

	// dump 1406B3BC2: the pet level is capped by CPetItemInfo, whose table is not in the dump image; the 9.5 cap of the Dark Horse /
	// Dark Raven is kept
	if( _type == ITEMGET(13,4) || _type == ITEMGET(13,5) )
	{
		if(this->m_PetItem_Level > MAX_PET_LEVEL)
		{
			this->m_PetItem_Level = MAX_PET_LEVEL;
		}
	}

	if ( _type == ITEMGET(13,5) )	// Dark Raven (pet kind 0, 1406BE9A0)
		this->m_RequireLeaderShip = this->m_PetItem_Level * 10 + 185;

	// dump 1406B3C10: HarmonyOptionRenewal items lower both requirements 10 per bonus level, otherwise the Jewel of Harmony option
	this->m_HJOpStrength = 0;
	this->m_HJOpDexterity = 0;

	if ( g_HarmonyOptionRenewal.HasOptions(this) == true )
	{
		BYTE btBonusLevel = this->m_ExtOption[0] & 0x0F;

		if ( btBonusLevel != 0x0F )
		{
			this->m_HJOpStrength = btBonusLevel * 10;
			this->m_HJOpDexterity = btBonusLevel * 10;
		}
	}

	else if ( g_kJewelOfHarmonySystem.IsActive(this) == TRUE )
	{
		BYTE btOption = g_kJewelOfHarmonySystem.GetItemStrengthenOption(this);

		if ( btOption == AT_JEWELOFHARMONY_WEAPON_DECREASE_REQUIRE_STR || btOption == AT_JEWELOFHARMONY_WEAPON_IMPROVE_MAXATTACKDAMAGE )
			this->m_HJOpStrength = g_kJewelOfHarmonySystem.GetItemEffectValue(this, btOption);
		else if ( btOption == AT_JEWELOFHARMONY_WEAPON_DECREASE_REQUIRE_DEX )
			this->m_HJOpDexterity = g_kJewelOfHarmonySystem.GetItemEffectValue(this, btOption);
	}

	g_SocketOptionSystem.SetRequireStatOption(this);

	// dump 1406B3C8A: the level requirement by item kind (no 9.5 excellent bonus nor 400 cap); a SpeedServer drops it to 1 for its
	// starter items
	if ( p->RequireLevel == 0 )
	{
		this->m_RequireLevel = 0;
	}

	else
	{
		if ( _type == ITEMGET(13,4) )	// Dark Horse
		{
			this->m_RequireLevel = (this->m_PetItem_Level + 109) * 2;
		}

		else if ( p->ItemKindB == ITEM_KIND_B_WING_1ST || p->ItemKindB == ITEM_KIND_B_LORD_CAPE || p->ItemKindB == ITEM_KIND_B_RAGEFIGHTER_CAPE ||
			p->ItemKindB == ITEM_KIND_B_MONSTER_WING )
		{
			this->m_RequireLevel = p->RequireLevel + this->m_Level * 4;
		}

		else if ( p->ItemKindB == ITEM_KIND_B_WING_2ND )
		{
			this->m_RequireLevel = p->RequireLevel + this->m_Level * 5;
		}

		else if ( _type == ITEMGET(13,10) )	// Transformation Ring
		{
			this->m_RequireLevel = (this->m_Level <= 2) ? 20 : 50;
		}

		else if ( p->ItemKindA == ITEM_KIND_A_PENDANT || p->ItemKindA == ITEM_KIND_A_RING )
		{
			this->m_RequireLevel = p->RequireLevel + this->m_Level * 4;

			if ( this->IsExtItem() != FALSE || this->IsSetItem() != FALSE )
			{
				this->m_RequireLevel += 20;
			}
		}

		else if ( p->ItemKindB != ITEM_KIND_B_PENTAGRAM_ITEM || p->MasteryPentagram == true )
		{
			this->m_RequireLevel = p->RequireLevel;
		}

		else
		{
			this->m_RequireLevel = p->RequireLevel + this->m_Level * 4;
		}

		if ( bSpeedServer == true && (IsSpeedServerStarterItem(this) == true || IsSpeedServerLevelOneItem(_type) == true) )
		{
			this->m_RequireLevel = 1;
		}
	}

	if ( this->IsSetItem() != 0 )
	{
		ItemLevel = p->Level + 30;
	}

	this->m_Leadership = 0;

	if ( this->m_DamageMax > 0 )
	{
		if ( this->IsSetItem() != 0 && ItemLevel != 0 )
		{
			this->m_DamageMax += (this->m_DamageMin * 25) / p->Level + 5;
			this->m_DamageMax += ItemLevel / 40 + 5;
		}
		else
		{
			if ( bExcellent != FALSE )
			{
				if ( iChaosItem != 0 )
				{
					this->m_DamageMax += iChaosItem;
				}
				else if ( p->Level != 0 )
				{
					this->m_DamageMax += (this->m_DamageMin * 25) / p->Level + 5;
				}
			}
		}

		if ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON )	// dump 1406B4479: <ExcellentOption> 59, plus 60 from +10
		{
			AddLegendaryLevelValue(this->m_DamageMax, 59, this->m_Level);

			if ( this->m_Level >= 10 )
			{
				AddLegendaryLevelValue(this->m_DamageMax, 60, this->m_Level);
			}
		}

		else
		{
			this->m_DamageMax += this->m_Level * 3;

			if ( this->m_Level >= 10 )
			{
				this->m_DamageMax += (this->m_Level - 9) * (this->m_Level - 8) / 2;
			}
		}
	}

	if ( this->m_DamageMin > 0 )	
	{
		if ( this->IsSetItem() != 0 && ItemLevel != 0 )
		{
			this->m_DamageMin += (this->m_DamageMin * 25) / p->Level + 5;
			this->m_DamageMin += ItemLevel / 40 + 5;
		}
		else
		{
			if ( bExcellent != FALSE )
			{
				if ( iChaosItem != 0 )
				{
					this->m_DamageMin += iChaosItem;
				}
				else if ( p->Level != 0 )
				{
					this->m_DamageMin += (this->m_DamageMin * 25) / p->Level + 5;
				}
			}
		}

		if ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON )	// dump 1406B4479: <ExcellentOption> 59, plus 60 from +10
		{
			AddLegendaryLevelValue(this->m_DamageMin, 59, this->m_Level);

			if ( this->m_Level >= 10 )
			{
				AddLegendaryLevelValue(this->m_DamageMin, 60, this->m_Level);
			}
		}

		else
		{
			this->m_DamageMin += this->m_Level * 3;

			if ( this->m_Level >= 10 )
			{
				this->m_DamageMin += (this->m_Level - 9) * (this->m_Level - 8) / 2;
			}
		}
	}

	if ( this->m_Magic > 0 )	
	{
		if ( this->IsSetItem() != 0 && ItemLevel != 0 )
		{
			this->m_Magic += (this->m_Magic * 25) / p->Level + 5;
			this->m_Magic += ItemLevel / 60 + 2;
		}
		else
		{
			if ( bExcellent != FALSE )
			{
				if ( iChaosItem != 0 )
				{
					this->m_Magic += iChaosItem;
				}
				else if ( p->Level != 0 )
				{
					this->m_Magic += (this->m_Magic * 25) / p->Level + 5;
				}
			}
		}

		if ( ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON || p->ItemKindA == ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD ) && p->ItemKindB != ITEM_KIND_B_SCEPTER )	// dump 1406B4769: <ExcellentOption> 61, plus 62 from +10
		{
			AddLegendaryLevelValue(this->m_Magic, 61, this->m_Level);

			if ( this->m_Level >= 10 )
			{
				AddLegendaryLevelValue(this->m_Magic, 62, this->m_Level);
			}
		}

		else
		{
			this->m_Magic += this->m_Level * 3;

			if ( this->m_Level >= 10 )
			{
				this->m_Magic += (this->m_Level - 9) * (this->m_Level - 8) / 2;
			}
		}
	}

	if( this->m_CurseSpell > 0) //Season3 Summoner
	{
		if ( this->IsSetItem() != 0 && ItemLevel != 0 )
		{
			this->m_CurseSpell += (this->m_CurseSpell * 25) / p->Level + 5;
			this->m_CurseSpell += ItemLevel / 60 + 2;
		}
		else
		{
			if ( bExcellent != FALSE )
			{
				if ( iChaosItem != 0 ) //season4 changed
				{
					this->m_CurseSpell += iChaosItem; //season4 changed
				}
				else if ( p->Level != 0 )
				{
					this->m_CurseSpell += (this->m_CurseSpell * 25) / p->Level + 5;
				}
			}
		}

		if ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON )	// dump 1406B48BF: <ExcellentOption> 61, plus 62 from +10
		{
			AddLegendaryLevelValue(this->m_CurseSpell, 61, this->m_Level);

			if ( this->m_Level >= 10 )
			{
				AddLegendaryLevelValue(this->m_CurseSpell, 62, this->m_Level);
			}
		}

		else
		{
			this->m_CurseSpell += this->m_Level * 3;

			if ( this->m_Level >= 10 )
			{
				this->m_CurseSpell += (this->m_Level - 9) * (this->m_Level - 8) / 2;
			}
		}
	}

	// dump 1406B4979: FormulaData CombatPower 0 / 1 (CombatPower, level..) by the item level (< 11 / >= 11), then the adjustment
	// (result, ItemList DropLevel, result, level): excellent 4 / 5, normal 2 / 3, ancient legendary weapons (KindA 45) 15 / 16;
	// the other ancient items keep the ItemList CombatPower
	if ( this->m_CombatPower != 0 )
	{
		bool bHighLevel = this->m_Level >= 11;
		double dArgs[5] = { (double)this->m_CombatPower, (double)this->m_Level, (double)this->m_Level, (double)this->m_Level, (double)this->m_Level };
		double dResult = 0.0;

		g_FormulaData.GetValue(FORMULA_TYPE_COMBATPOWER, bHighLevel ? 1 : 0, dArgs, bHighLevel ? 5 : 3, dResult);

		int iResult = (int)dResult;
		int iFormula = -1;

		if ( this->IsExtItem() != FALSE )
		{
			iFormula = bHighLevel ? 5 : 4;
		}
		else if ( this->IsSetItem() == 0 )
		{
			iFormula = bHighLevel ? 3 : 2;
		}
		else if ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON )
		{
			iFormula = bHighLevel ? 16 : 15;
		}

		if ( iFormula != -1 )
		{
			double dAdjust[4] = { (double)iResult, (double)p->Level, (double)iResult, (double)this->m_Level };

			dResult = 0.0;
			g_FormulaData.GetValue(FORMULA_TYPE_COMBATPOWER, iFormula, dAdjust, 4, dResult);
			this->m_CombatPower = (WORD)(int)dResult;
		}
	}

	if ( p->SuccessfulBlocking > 0 )	
	{
		if ( this->IsSetItem() != 0 && ItemLevel != 0 )
		{
			this->m_SuccessfulBlocking += (this->m_SuccessfulBlocking * 25) / p->Level + 5;
			this->m_SuccessfulBlocking += ItemLevel / 40 + 5;
		}
		else
		{
			if ( bExcellent != FALSE )
			{
				if ( p->Level != 0 )
				{
					this->m_SuccessfulBlocking += (this->m_SuccessfulBlocking * 25) / p->Level + 5;
				}
			}
		}

		if ( IsLegendaryShield(p) == true )	// dump 1406B4B85: <ExcellentOption> 67, plus 68 from +10
		{
			AddLegendaryLevelValue(this->m_SuccessfulBlocking, 67, this->m_Level);

			if ( this->m_Level >= 10 )
			{
				AddLegendaryLevelValue(this->m_SuccessfulBlocking, 68, this->m_Level);
			}
		}

		else
		{
			this->m_SuccessfulBlocking += this->m_Level * 3;

			if ( this->m_Level >= 10 )
			{
				this->m_SuccessfulBlocking += (this->m_Level - 9) * (this->m_Level - 8) / 2;
			}
		}
	}

	if ( p->Defense > 0 )	
	{
		if ( this->m_Type >= ITEMGET(6,0) && this->m_Type < ITEMGET(7,0) )
		{
			if ( IsLegendaryShield(p) == false )
			{
				this->m_Defense += this->m_Level;
			}

			if ( this->IsSetItem() != 0 && ItemLevel != 0 )
			{
				this->m_Defense += (this->m_Defense * 20) / ItemLevel + 2;
			}

			if ( IsLegendaryShield(p) == true )	// dump 1406B4CAE: <ExcellentOption> 65, plus 66 from +10
			{
				AddLegendaryLevelValue(this->m_Defense, 65, this->m_Level);

				if ( this->m_Level >= 10 )
				{
					AddLegendaryLevelValue(this->m_Defense, 66, this->m_Level);
				}
			}
		}
		else
		{
			if ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_ARMOR )	// dump 1406B4D4F: the base defense of <ExcellentOption> 72 (set) / 71 (excellent)
			{
				double dResult = 0.0;

				if ( this->IsSetItem() != 0 )
				{
					double dArgs[2] = { (double)p->Defense, (double)p->LegendaryGrade };

					g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, 72, dArgs, 2, dResult);
					this->m_Defense = (WORD)(int)dResult;
				}

				else if ( this->IsExtItem() != FALSE )
				{
					double dArgs[1] = { (double)p->Defense };

					g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, 71, dArgs, 1, dResult);
					this->m_Defense = (WORD)(int)dResult;
				}
			}

			else if ( this->IsSetItem() != 0 && ItemLevel != 0 )
			{
				this->m_Defense += (this->m_Defense * 12) / p->Level + (p->Level / 5 ) + 4;
				this->m_Defense += (this->m_Defense * 3) / ItemLevel  + ( ItemLevel / 30 ) + 2;
			}
			else if ( bExcellent != FALSE )
			{
				if ( p->Level != 0 )
				{
					this->m_Defense += (this->m_Defense * 12) / p->Level + (p->Level / 5 ) + 4;
				}
			}

			if ( ( _type >= ITEMGET(12,36) && _type <= ITEMGET(12,40)) || _type == ITEMGET(12,43) || _type == ITEMGET(12,50) || _type == ITEMGET(12,268) )
			{
				this->m_Defense += this->m_Level * 4;

				if ( this->m_Level >= 10 )	// dump 1406B5000: no triangular bonus for the 3rd wings
				{
					this->m_Defense += (this->m_Level - 9);
				}
			}

			else if ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_ARMOR && ( _type < ITEMGET(12,3) || _type > ITEMGET(12,6) ) && _type != ITEMGET(13,30) && _type != ITEMGET(13,4) )
			{
				// dump 1406B4EEF: <ExcellentOption> 63 / 64 for a set legendary armor, 69 / 70 for an excellent one
				int iFormula = ( this->IsSetItem() != 0 ) ? 63 : ( ( this->IsExtItem() != FALSE ) ? 69 : -1 );

				if ( iFormula != -1 )
				{
					AddLegendaryLevelValue(this->m_Defense, iFormula, this->m_Level);

					if ( this->m_Level >= 10 )
					{
						AddLegendaryLevelValue(this->m_Defense, iFormula + 1, this->m_Level);
					}
				}
			}

			else
			{
				if ( ( _type >= ITEMGET(12,3) && _type <= ITEMGET(12,6)) || _type == ITEMGET(13,30) || _type == ITEMGET(13,4) )
				{
					this->m_Defense += this->m_Level * 2;
				}

				else
				{
					this->m_Defense += this->m_Level * 3;
				}

				if ( this->m_Level >= 10 )
				{
					this->m_Defense += (this->m_Level - 9) * (this->m_Level - 8) / 2;
				}
			}
		}
	}

	// dump 1406B5097: the attack rate of the legendary weapons (ItemList AttackRate), plus <ExcellentOption> 57 / 58 by level
	this->m_AttackRate = 0;

	if ( p->AttackRate > 0 )
	{
		this->m_AttackRate = (WORD)p->AttackRate;

		if ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON )
		{
			AddLegendaryLevelValue(this->m_AttackRate, 57, this->m_Level);

			if ( this->m_Level >= 10 )
			{
				AddLegendaryLevelValue(this->m_AttackRate, 58, this->m_Level);
			}
		}
	}

	switch ( _type ) // Wings
	{
		case ITEMGET(12,0):
		case ITEMGET(12,1):
		case ITEMGET(12,2):
		case ITEMGET(12,41):
			this->m_Defense += this->m_Level*3;
			if(this->m_Level >= 10)
				this->m_Defense += (this->m_Level - 9) * (this->m_Level - 8) / 2;
			break;
		case ITEMGET(12,3):
		case ITEMGET(12,4):
		case ITEMGET(12,5):
		case ITEMGET(12,6):
		case ITEMGET(12,42):
		case ITEMGET(12,49):
		case ITEMGET(12,269):
			this->m_Defense += this->m_Level*2;
			if(this->m_Level >= 10)
				this->m_Defense += (this->m_Level - 9) * (this->m_Level - 8) / 2 + (this->m_Level - 9);
			break;
		case ITEMGET(13,30):
			this->m_Defense += this->m_Level*2 + 15;
			if(this->m_Level >= 10)
				this->m_Defense += (this->m_Level - 9) * (this->m_Level - 8) / 2 + (this->m_Level - 9);
			break;

		case ITEMGET(12,36):
		case ITEMGET(12,37):
		case ITEMGET(12,38):
		case ITEMGET(12,39):
		case ITEMGET(12,40):
		case ITEMGET(12,43):
		case ITEMGET(12,50):
		case ITEMGET(12,270):
			this->m_Defense += this->m_Level*4;
			if ( this->m_Level >= 10 )
			{
				this->m_Defense += (this->m_Level - 8) * (this->m_Level - 9) / 2;
			}
			break;
		case ITEMGET(12,262):
		case ITEMGET(12,263):
		case ITEMGET(12,264):
		case ITEMGET(12,265):
			this->m_Defense += this->m_Level*3;
			if ( this->m_Level >= 10 )
			{
				this->m_Defense += (this->m_Level - 9) * (this->m_Level - 8) / 2;
			}
			break;

	}

	// dump 1406B3270: the 4th (ItemKindB 76) and 5th (106) wings take their defense from FormulaData Wing4th5thDefense
	// (formula 0 / 2 of the level, plus formula 1 / 3 from +10)
	if ( p->ItemKindB == WING_GRADED_KINDB_4TH || p->ItemKindB == WING_GRADED_KINDB_5TH )
	{
		int iFormula = (p->ItemKindB == WING_GRADED_KINDB_4TH) ? 0 : 2;
		double dLevel = this->m_Level;
		double dDefense = 0.0;

		g_FormulaData.GetValue(FORMULA_TYPE_WING4TH5TH_DEFENSE, iFormula, &dLevel, 1, dDefense);
		this->m_Defense = (WORD)(int)dDefense;

		if ( this->m_Level >= 10 )
		{
			double dAddDefense = 0.0;

			g_FormulaData.GetValue(FORMULA_TYPE_WING4TH5TH_DEFENSE, iFormula + 1, &dLevel, 1, dAddDefense);
			this->m_Defense = (WORD)(int)((double)this->m_Defense + dAddDefense);
		}
	}

	if ( p->MagicDefense > 0 )
	{
		this->m_MagicDefense += this->m_Level * 3;

		if ( this->m_Level >= 10 )
		{
			this->m_MagicDefense += (this->m_Level - 9) * (this->m_Level - 8) / 2;
		}
	}

	this->m_Level &= 15;

	memset(this->m_Special, 0, sizeof(this->m_Special));
	memset(this->m_SpecialValue, 0, sizeof(this->m_SpecialValue));
	this->m_SpecialNum = 0;
	this->m_Option1 = 0;
	this->m_Option2 = 0;
	this->m_Option3 = 0;
	this->m_SkillChange = FALSE;

	// dump 1406B5150: the skill option (ItemList SkillType, 66 = skill change) and the rides
	if ( Option1 != 0 && p->SkillType != 0 )
	{
		if ( p->SkillType == 66 )
		{
			this->m_SkillChange = TRUE;
			this->m_Special[this->m_SpecialNum] = 0;
		}
		else
		{
			this->m_Special[this->m_SpecialNum] = p->SkillType;
		}

		this->m_Option1 = 1;
	}

	if ( this->m_Type == ITEMGET(13,3) )	// Dinorant
	{
		this->m_Option1 = TRUE;
		this->m_Special[this->m_SpecialNum] = 49;
	}

	else if ( this->m_Type == ITEMGET(13,4) )	// Dark Horse
	{
		this->m_Option1 = TRUE;
		this->m_Special[this->m_SpecialNum] = 62;
	}

	else if ( this->m_Type == ITEMGET(13,37) )	// Fenrir
	{
		this->m_Option1 = TRUE;
		this->m_Special[this->m_SpecialNum] = 76;
	}

	if ( this->m_Type == ITEMGET(20,247) )	// Divine Horse
	{
		this->m_Option1 = TRUE;
		this->m_Special[this->m_SpecialNum] = 62;
	}

	this->m_SpecialNum++;

	// dump 1406B5208: the luck option by item kind
	if ( Option2 != 0 && IsLuckOptionKind(p) == true )
	{
		this->m_Special[this->m_SpecialNum] = 84;
		this->m_Option2 = 1;
	}

	this->m_SpecialNum++;

	if ( Option3 != 0 )
	{
		this->ConvertAdditionalOption(p, Option3);
	}

	// dump 1406B5DE0: the additional option raises the strength requirement 5 per level of the weapons and armors (not the lucky
	// items)
	if ( this->m_Option3 != 0 && ( p->ItemKindA == ITEM_KIND_A_WEAPON || p->ItemKindA == ITEM_KIND_A_ARMOR || p->ItemKindA == ITEM_KIND_A_MASTERY_WEAPON ||
		p->ItemKindA == ITEM_KIND_A_MASTERY_ARMOR || p->ItemKindA == ITEM_KIND_A_MASTERY_SHIELD ) && p->ItemCategory != ITEMTYPE_LUCKY )
	{
		this->m_RequireStrength += 5 * this->m_Option3;
	}

	this->m_SpecialNum++;

	// dump 1406B5E40..1406B6640: the excellent options in m_Special (their effects come from ExcellentOptions.xml, CItemOptionTypeMng;
	// m_Special gives the price and the excellent flag): the attack kinds (weapons, pendants, mastery weapons) 92..99, 95 / 96 on the
	// magic ones (staffs, magic pendants), the defense kinds (armors, rings, mastery armors / shields, legendary armors, socket
	// accessories) 86..91, plus the S22 option numbers 6.. kept in the sockets 0..2; then the wings by item kind and the Fenrir
	{
		static const BYTE s_btDefenseKindA[] = { 3, 4, 15, 18, 27, 33, 46, 55 };
		BYTE btExc = this->m_NewOption;
		bool bSocketAccessory = _type >= ITEMGET(20,39) && _type <= ITEMGET(20,42) && g_SocketOptionSystem.IsEnableSocketItem(_type) == true;
		bool bDefenseKind = bSocketAccessory;
		// dump 1406B6014 / 1406B602B (1406B6342 / 1406B6359): the pentagram and errtel item wrappers, with the period byte of this Convert
		bool bSlotOptions = g_SocketOptionSystem.IsEnableSocketItem(_type) == false && g_PentagramSystem.IsPentagramItem(this) == false &&
			( this->IsItem() == FALSE || this->IsPeriodItemExpire() == TRUE || g_PentagramSystem.IsErrtel(_type) == false ) &&
			( p->ItemKindA != ITEM_KIND_A_MUUN_INVENTORY_ITEM || ( p->ItemKindB != 0 && ( p->ItemKindB < 63 || p->ItemKindB > 66 ) ) );

		for ( int k = 0; k < _countof(s_btDefenseKindA); k++ )
		{
			if ( s_btDefenseKindA[k] == p->ItemKindA )
			{
				bDefenseKind = true;
			}
		}

		if ( bDefenseKind == false && ( p->ItemKindA == ITEM_KIND_A_WEAPON || p->ItemKindA == ITEM_KIND_A_PENDANT || p->ItemKindA == ITEM_KIND_A_MASTERY_WEAPON ) )
		{
			bool bMagic = ( _type >= ITEMGET(5,0) && _type < ITEMGET(6,0) ) || _type == ITEMGET(13,12) || _type == ITEMGET(13,25) || _type == ITEMGET(13,27) ||
				_type == ITEMGET(13,109) || _type == ITEMGET(13,115);

			if ( (btExc & 0x20) != 0 )	this->AddSpecial(92);
			if ( (btExc & 0x10) != 0 )	this->AddSpecial(bMagic == true ? 95 : 93);
			if ( (btExc & 0x08) != 0 )	this->AddSpecial(bMagic == true ? 96 : 94);
			if ( (btExc & 0x04) != 0 )	this->AddSpecial(97);
			if ( (btExc & 0x02) != 0 )	this->AddSpecial(98);
			if ( (btExc & 0x01) != 0 )	this->AddSpecial(99);

			for ( int k = 0; k < 3 && bSlotOptions == true; k++ )
			{
				if ( this->m_SocketOption[k] == 6 )	this->AddSpecial(bMagic == true ? 95 : 93);
				if ( this->m_SocketOption[k] == 7 )	this->AddSpecial(bMagic == true ? 96 : 94);
			}
		}

		else if ( bDefenseKind == true )
		{
			if ( (btExc & 0x20) != 0 )	this->AddSpecial(86);
			if ( (btExc & 0x10) != 0 )	this->AddSpecial(87);
			if ( (btExc & 0x08) != 0 )	this->AddSpecial(88);
			if ( (btExc & 0x04) != 0 )	this->AddSpecial(89);
			if ( (btExc & 0x02) != 0 )	this->AddSpecial(90);
			if ( (btExc & 0x01) != 0 )	this->AddSpecial(91);

			for ( int k = 0; k < 3 && bSlotOptions == true; k++ )
			{
				static const BYTE s_btSlotSpecial[7] = { 86, 87, 88, 89, 116, 121, 122 };	// option numbers 6..12

				if ( this->m_SocketOption[k] >= 6 && this->m_SocketOption[k] <= 12 )
				{
					this->AddSpecial(s_btSlotSpecial[this->m_SocketOption[k] - 6]);
				}
			}
		}

		if ( p->ItemKindA == ITEM_KIND_A_WING )	// dump 1406B6170
		{
			switch ( p->ItemKindB )
			{
				case ITEM_KIND_B_WING_2ND:
				case ITEM_KIND_B_LORD_CAPE:
					if ( (btExc & 0x01) != 0 )	this->AddSpecial(100);
					if ( (btExc & 0x02) != 0 )	this->AddSpecial(101);
					if ( (btExc & 0x04) != 0 )	this->AddSpecial(102);
					if ( (btExc & 0x08) != 0 )	this->AddSpecial(p->ItemKindB == ITEM_KIND_B_LORD_CAPE ? 105 : 117);
					if ( (btExc & 0x10) != 0 )	this->AddSpecial(114);
					break;

				case ITEM_KIND_B_RAGEFIGHTER_CAPE:
					if ( (btExc & 0x01) != 0 )	this->AddSpecial(100);
					if ( (btExc & 0x02) != 0 )	this->AddSpecial(101);
					if ( (btExc & 0x04) != 0 )	this->AddSpecial(118);
					break;

				case ITEM_KIND_B_WING_3RD:
				case 60:
					if ( (btExc & 0x01) != 0 )	this->AddSpecial(108);
					if ( (btExc & 0x02) != 0 )	this->AddSpecial(109);
					if ( (btExc & 0x04) != 0 )	this->AddSpecial(110);
					if ( (btExc & 0x08) != 0 )	this->AddSpecial(111);
					break;

				case ITEM_KIND_B_MONSTER_WING:
					if ( (btExc & 0x01) != 0 )	this->AddSpecial(102);
					if ( (btExc & 0x02) != 0 )	this->AddSpecial(110);
					break;

				case 62:
					if ( (btExc & 0x01) != 0 )	this->AddSpecial(115);
					if ( (btExc & 0x02) != 0 )	this->AddSpecial(108);
					if ( (btExc & 0x04) != 0 )	this->AddSpecial(110);
					break;

				case 80:
					if ( (btExc & 0x01) != 0 )	this->AddSpecial(110);
					if ( (btExc & 0x02) != 0 )	this->AddSpecial(108);
					if ( (btExc & 0x04) != 0 )	this->AddSpecial(115);
					break;
			}
		}

		if ( _type == ITEMGET(13,37) )	// Fenrir: one option (dump 1406B6380)
		{
			if ( (btExc & 0x01) != 0 )
				this->AddSpecial(106);
			else if ( (btExc & 0x02) != 0 )
				this->AddSpecial(107);
			else if ( (btExc & 0x04) != 0 )
				this->AddSpecial(112);
		}
	}

	// dump 1406B6400: the ancient stat of a set item (ItemList SetAttr 1 strength, 2 agility, 3 energy, 4 vitality, 5 command, 6 all) is
	// the special 169 + SetAttr (170..174); its value is 5 per SetOption level, or on the mastery / legendary items FormulaData
	// SetAddStatOption of the ItemList DropLevel (level 1 / 2: SetAttr 1 0 / 1 .. 5 8 / 9, all 10 / 11, legendary all 12 / 13)
	if ( SOptionStatValue != 0 && p->SetAttr != 0 )
	{
		static const BYTE s_btFormulaKindA[] = { 15, 18, 14, 27, 33, 55, 45, 46, 47, 48, 49, 56 };
		bool bFormula = false;

		for ( int k = 0; k < _countof(s_btFormulaKindA); k++ )
		{
			if ( s_btFormulaKindA[k] == p->ItemKindA )
			{
				bFormula = true;
			}
		}

		if ( bFormula == false )
		{
			this->m_Special[this->m_SpecialNum] = p->SetAttr + 169;
			this->m_SetAddStat = SOptionStatValue * 5;
		}

		else
		{
			int iFormula = -1;

			if ( p->SetAttr == 6 )
			{
				for ( int k = 0; k < 4; k++ )
				{
					this->AddSpecial(170 + k);
				}

				this->m_Special[this->m_SpecialNum] = 174;

				if ( SOptionStatValue <= 2 )
				{
					bool bLegendary = p->ItemKindA == ITEM_KIND_A_LEGENDARY_ARMOR || p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON || IsLegendaryShield(p) == true;

					iFormula = ( bLegendary == true ? 12 : 10 ) + SOptionStatValue - 1;
				}
			}

			else
			{
				this->m_Special[this->m_SpecialNum] = p->SetAttr + 169;

				if ( p->SetAttr <= 5 && SOptionStatValue <= 2 )
				{
					iFormula = ( p->SetAttr - 1 ) * 2 + SOptionStatValue - 1;
				}
			}

			this->m_SetAddStat = 0;

			if ( iFormula != -1 )
			{
				double dArg = p->Level;
				double dResult = 0.0;

				g_FormulaData.GetValue(FORMULA_TYPE_SET_ADD_STAT_OPTION, iFormula, &dArg, 1, dResult);
				this->m_SetAddStat = (BYTE)(int)dResult;
			}
		}

		this->m_SpecialNum++;
	}

	// dump 1406B6BCE..1406B6DDA: a legendary set item (IsLegendaryArmor 1406BDF70 / IsLegendaryWeapon 1406BDFE0 and IsSetItem) gets a
	// bonus by ItemKindB: ExcellentOption formula 25 / 27 / 29 of the level and the additional option, plus 26 / 28 / 30 from level 10
	if ( ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_ARMOR || p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON || IsLegendaryShield(p) == true ) && this->IsSetItem() != 0 )
	{
		int iKindB = p->ItemKindB;
		int iFormula = -1;

		if ( ( iKindB >= ITEM_KIND_B_SWORD_KNIGHT && iKindB <= ITEM_KIND_B_BOLT ) || iKindB == ITEM_KIND_B_QUIVER || iKindB == ITEM_KIND_B_SHORT_SWORD || iKindB == ITEM_KIND_B_HAMMER )
		{
			this->m_btLegendarySetType = LEGENDARY_SET_BONUS_ATTACK;
			iFormula = 25;
		}

		else if ( iKindB == ITEM_KIND_B_STAFF_WIZARD || iKindB == ITEM_KIND_B_STAFF_SUMMONER || iKindB == ITEM_KIND_B_RUNE_MACE || iKindB == ITEM_KIND_B_MAGIC_GUN ||
			iKindB == ITEM_KIND_B_MAGIC_BOOK || iKindB == ITEM_KIND_B_ORB || iKindB == ITEM_KIND_B_ELIXIR_WEAPON || iKindB == ITEM_KIND_B_WAND || iKindB == ITEM_KIND_B_MAGIC_STAFF )
		{
			this->m_btLegendarySetType = LEGENDARY_SET_BONUS_MAGIC;
			iFormula = 27;
		}

		else if ( iKindB == ITEM_KIND_B_BOOK_SUMMONER )
		{
			this->m_btLegendarySetType = LEGENDARY_SET_BONUS_CURSE;
			iFormula = 27;
		}

		else if ( iKindB >= ITEM_KIND_B_SHIELD && iKindB <= ITEM_KIND_B_BOOTS )
		{
			this->m_btLegendarySetType = LEGENDARY_SET_BONUS_DEFENSE;
			iFormula = 29;
		}

		if ( iFormula != -1 )
		{
			double dArgs[2] = { (double)this->m_Level, (double)this->m_Option3 };	// 1403FCB60: %d level, %d additional option
			double dResult = 0.0;

			g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, iFormula, dArgs, 2, dResult);
			this->m_wLegendarySetValue = (WORD)(int)dResult;

			if ( this->m_Level >= 10 )
			{
				dResult = 0.0;
				g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, iFormula + 1, dArgs, 2, dResult);
				this->m_wLegendarySetValue = (WORD)(int)((double)this->m_wLegendarySetValue + dResult);
			}
		}
	}

	this->m_Part = p->ItemSlot;
	this->Value();

	if ( g_PentagramSystem.IsPentagramItem(this) == TRUE )
	{
		this->m_CurrentDurabilityState = 0.0;
	}

	if ( this->m_Type != ITEMGET(4,7) && this->m_Type != ITEMGET(4,15) ) // Arrows and Bolts
	{
		this->m_DamageMinOrigin = this->m_DamageMin;
		this->m_DefenseOrigin = this->m_Defense;
		this->m_DamageMin -= (int)(this->m_DamageMin * this->m_CurrentDurabilityState);
		this->m_DamageMax -= (int)(this->m_DamageMax * this->m_CurrentDurabilityState);
		this->m_Defense -= (int)(this->m_Defense * this->m_CurrentDurabilityState);
		this->m_SuccessfulBlocking -= (int)(this->m_SuccessfulBlocking * this->m_CurrentDurabilityState);

		if ( this->m_Durability < 1.0f )
		{
			this->m_AttackSpeed = 0;
		}
	}
	
	if ( this->m_Durability == 0.0f )
	{
		memset(this->m_Resistance , 0, sizeof(this->m_Resistance));
	}

	// dump 1406B6EE1: Items\CustomItemLevelMod.xml percentage by item level. Original defect: the dump computes
	// (Percentraise / 100) * value in integers, so 150 acts as 100 and 50 clears the value; applied as value * Percentraise / 100
	if ( g_ConfigRead.data.itemlevelmod.Enable == true && this->m_Level >= 0 && this->m_Level < MAX_CUSTOM_ITEM_LEVEL )
	{
		this->m_DamageMin = (WORD)(this->m_DamageMin * g_ConfigRead.data.itemlevelmod.AttackPowerLevelMod[this->m_Level] / 100);
		this->m_DamageMax = (WORD)(this->m_DamageMax * g_ConfigRead.data.itemlevelmod.AttackPowerLevelMod[this->m_Level] / 100);
		this->m_Defense = (WORD)(this->m_Defense * g_ConfigRead.data.itemlevelmod.DefenseLevelMod[this->m_Level] / 100);
	}
}

 
int CItem::GetLevel() 
{
	return ItemAttribute[this->m_Type].Level;
}

UINT64 CItem::GetNumber()
{
	return this->m_Number;
}


// dump 1406B7090 (1406BE0A0 / 1406BE0C0): no price for the event items (ItemList Type 5), these angel items (Type 6) and the KindA 32 items
static bool IsUnsellableItemKind(int iType)
{
	LPITEM_ATTRIBUTE p = &ItemAttribute[iType];

	if ( p->ItemCategory == ITEMTYPE_EVENT || p->ItemKindA == 32 )
	{
		return true;
	}

	if ( p->ItemCategory != ITEMTYPE_ANGEL )
	{
		return false;
	}

	return iType == ITEMGET(12,28) || iType == ITEMGET(12,157) || iType == ITEMGET(12,159) || iType == ITEMGET(12,175) || iType == ITEMGET(12,177) ||
		( iType >= ITEMGET(12,279) && iType <= ITEMGET(12,282) ) || ( iType >= ITEMGET(12,422) && iType <= ITEMGET(12,445) ) ||
		iType == ITEMGET(12,468) || iType == ITEMGET(12,473) || iType == ITEMGET(12,496);
}

void CItem::Value()
{
	if (this->m_Type == -1)
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		this->m_SellMoney = 1;
		this->m_BuyMoney = 1;
		return;
	}

	LPITEM_ATTRIBUTE p = &ItemAttribute[this->m_Type];

	if (p->BuyMoney != 0)	// dump 1406B9480
	{
		this->m_SellMoney = p->BuyMoney;
		this->m_BuyMoney = p->BuyMoney;
		this->m_SellMoney /= g_ConfigRead.itemPrices.btItemSellPriceDivisor;

		if (this->m_SellMoney == 0)
		{
			this->m_SellMoney = 1;
		}

		else if (this->m_SellMoney < 1000)
		{
			if (this->m_SellMoney >= 100)
			{
				this->m_SellMoney = 10 * (this->m_SellMoney / 10);
			}
		}

		else
		{
			this->m_SellMoney = 100 * (this->m_SellMoney / 100);
		}

		if (this->m_BuyMoney < 1000)
		{
			if (this->m_BuyMoney >= 100)
			{
				this->m_BuyMoney = 10 * (this->m_BuyMoney / 10);
			}
		}

		else
		{
			this->m_BuyMoney = 100 * (this->m_BuyMoney / 100);
		}

		// dump 1406B9500: (12,99), (12,401), (12,404..406) are priced by the durability
		if (this->m_Type == ITEMGET(12,99) || this->m_Type == ITEMGET(12,401) || (this->m_Type >= ITEMGET(12,404) && this->m_Type <= ITEMGET(12,406)))
		{
			this->m_SellMoney = (UINT64)((float)this->m_SellMoney * this->m_Durability);
			this->m_BuyMoney = (UINT64)((float)this->m_BuyMoney * this->m_Durability);
		}

		return;
	}

	// dump 1406B7090: no price for the event items (ItemList Type 5), some angel items and the KindA 32 items
	if (IsUnsellableItemKind(this->m_Type) == true)
	{
		this->m_SellMoney = 0;
		this->m_BuyMoney = 0;
		return;
	}

	int Level = sqrt((float)this->m_Level);
	UINT64 Gold = 0;
	int Type = (this->m_Type)/MAX_SUBTYPE_ITEMS;
	int Level2 = p->Level + this->m_Level*3;
	int excellent = 0;

	for (int i=0;i<this->m_SpecialNum;i++)
	{
		switch ( this->m_Special[i] )
		{
			case 0x56:	// 86.
			case 0x57:
			case 0x58:
			case 0x59:
			case 0x5A:
			case 0x5B:
			case 0x5C:
			case 0x5D:
			case 0x5E:
			case 0x5F:
			case 0x60:
			case 0x61:
			case 0x62:
			case 0x63:	// 99.
			case 103:	// dump 1406B7340: plus the S22 excellent specials 116 / 121 / 122
			case 116:
			case 121:
			case 122:
				excellent = 1;
				break;
			default:
				continue;
		}
	}

	// dump 1406B736F: the legendary items take +25 excellent / +35 set instead
	if ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_ARMOR || p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON || IsLegendaryShield(p) == true )
	{
		if ( this->IsExtItem() != FALSE )
		{
			Level2 += 25;
		}

		else if ( this->IsSetItem() != 0 )
		{
			Level2 += 35;
		}
	}

	else if ( excellent != 0 )
	{
		Level2 += 25;
	}

	if ( p->ItemKindB == 10 ) // Arrows (dump 1406B73E2: by item kind)
	{
		int levelgold = 70;

		switch ( this->m_Level )
		{
			case 1:
				levelgold = 1200;
				break;
			case 2:
				levelgold = 2000;
				break;
			case 3:
				levelgold = 2800;
				break;
		}

		if ( this->m_Durability > 0.0f )
		{
			Gold = levelgold * this->m_Durability/p->Durability;
		}
	}

	else if ( p->ItemKindB == 11 ) // Bolts
	{
		int levelgold;

		if ( this->m_Durability > 0.0f )
		{
			levelgold = 100;

			switch ( this->m_Level )
			{
				case 1:
					levelgold = 1400;
					break;
				case 2:
					levelgold = 2200;
					break;
				case 3:
					levelgold = 3000;
					break;
			}
		
			Gold = levelgold * this->m_Durability/p->Durability;
		}
	}

	// main.exe 1.21.28.0 014919A4 (price of the shop window): the arrows and bolts keep this price, no general formula after it
	else if (this->m_Type == ITEMGET(14,13))
	{
		Gold = (UINT64)((float)g_ConfigRead.itemPrices.iJewelOfBlessPrice * this->m_Durability);	// dump: by the stack
	}

	else if (this->m_Type == ITEMGET(14,14))
	{
		Gold = (UINT64)((float)g_ConfigRead.itemPrices.iJewelOfSoulPrice * this->m_Durability);	// dump: by the stack
	}

	else if (this->m_Type == ITEMGET(12,15))
	{
		Gold = (UINT64)((float)g_ConfigRead.itemPrices.iJewelOfChaosPrice * this->m_Durability);	// dump: by the stack
	}

	else if (this->m_Type == ITEMGET(14,16))
	{
		Gold = (UINT64)((float)g_ConfigRead.itemPrices.iJewelOfLifePrice * this->m_Durability);	// dump: by the stack
	}

	else if (this->m_Type == ITEMGET(14,22))
	{
		Gold = (UINT64)((float)g_ConfigRead.itemPrices.iJewelOfCreationPrice * this->m_Durability);	// dump: by the stack
	}

	else if (this->m_Type == ITEMGET(12,136))
	{
		Gold = g_ConfigRead.itemPrices.iJewelOfLifePrice * 10 * (this->m_Level + 1);
	}

	else if (this->m_Type == ITEMGET(12,137))
	{
		Gold = g_ConfigRead.itemPrices.iJewelOfCreationPrice * 10 * (this->m_Level + 1);
	}

	else if (this->m_Type == ITEMGET(12,138))
	{
		Gold = g_ConfigRead.itemPrices.iJewelOfGuardianPrice * 10 * (this->m_Level + 1);
	}

	else if (this->m_Type == ITEMGET(12,139) || this->m_Type == ITEMGET(12,140) || this->m_Type == ITEMGET(12,142) || this->m_Type == ITEMGET(12,143))
	{
		Gold = 186000 * (this->m_Level + 1);
	}

	else if (this->m_Type == ITEMGET(12,141))
	{
		Gold = g_ConfigRead.itemPrices.iJewelOfChaosPrice * 10 * (this->m_Level + 1);
	}

	else if (this->m_Type == ITEMGET(12,30))
	{
		Gold = g_ConfigRead.itemPrices.iJewelOfBlessPrice * 10 * (this->m_Level + 1);
	}
	
	else if (this->m_Type == ITEMGET(12,31))
	{
		Gold = g_ConfigRead.itemPrices.iJewelOfSoulPrice * 10 * (this->m_Level + 1);
	}

	else if (this->m_Type == ITEMGET(13,15))
	{
		Gold = 9000000;	// dump 1406B7790
	}

	else if (this->m_Type == ITEMGET(13,14))
	{
		if ( this->m_Level == 1 )
		{
			Gold = g_ConfigRead.itemPrices.iCrestOfMonarchPrice;
		}
		else
		{
			Gold = g_ConfigRead.itemPrices.iLochFeatherPrice;
		}
	}

	else if (this->m_Type == ITEMGET(14,31))
	{
		Gold = (UINT64)((float)g_ConfigRead.itemPrices.iJewelOfGuardianPrice * this->m_Durability);	// dump: by the stack
	}

	else if (this->m_Type == ITEMGET(14,7))
	{
		Gold = (int)(this->m_Durability) * 900000;
	}

	else if (this->m_Type == ITEMGET(13,11))
	{
		if (this->m_Level == 1)
		{
			Gold = 2400000;
		}
	}
	else if (this->m_Type == ITEMGET(13,7))
	{
		if (this->m_Level == 0)
		{
			Gold = 1500000;
		}
		else if (this->m_Level == 1)
		{
			Gold = 1200000;
		}
	}

	else if (this->m_Type == ITEMGET(13,32)) 
	{
		Gold = (int)this->m_Durability * 150;
	}

	else if (this->m_Type == ITEMGET(13,33)) 
	{
		Gold = (int)this->m_Durability * 300;
	}

	else if (this->m_Type == ITEMGET(13,34)) 
	{
		Gold = (int)this->m_Durability * 3000;
	}

	else if (this->m_Type == ITEMGET(13,35)) 
	{
		Gold = 30000;
	}

	else if (this->m_Type == ITEMGET(13,36)) 
	{
		Gold = 90000;
	}

	else if (this->m_Type == ITEMGET(13,37)) 
	{
		Gold = 150000;
	}

	else if (this->m_Type == ITEMGET(14,101))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,102))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,103))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,104))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,105))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,106))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,107))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,108))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,109))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(12,144) || this->m_Type == ITEMGET(12,146))
	{
		this->m_SellMoney = (int)this->m_Durability * 100000;
		this->m_BuyMoney = (int)this->m_Durability * 100000 * 3;
		return;
	}

	else if (this->m_Type == ITEMGET(13,210))
	{
		this->m_SellMoney = g_ConfigRead.itemPrices.iWereRabbitEggPrice;
		return;
	}

	else if (this->m_Type == ITEMGET(14,35))
	{
		Gold = (int)this->m_Durability * 2000;	// dump
	}

	else if (this->m_Type == ITEMGET(14,36))
	{
		Gold = (int)this->m_Durability * 4000;	// dump
	}

	else if (this->m_Type == ITEMGET(14,37)) 
	{
		Gold = (int)this->m_Durability * 6000;
	}

	else if (this->m_Type == ITEMGET(14,38)) 
	{
		Gold = (int)this->m_Durability * 2500;
	}

	else if (this->m_Type == ITEMGET(14,39)) 
	{
		Gold = (int)this->m_Durability * 5000;
	}

	else if (this->m_Type == ITEMGET(14,40)) 
	{
		Gold = (int)this->m_Durability * 7500;
	}

	else if (this->m_Type == ITEMGET(14,110))
	{
		Gold = 0;	// dump: no price
	}

	else if (this->m_Type == ITEMGET(14,111))
	{
		Gold = 600000;	// main.exe 01492114
	}

	else if (this->m_Type >= ITEMGET(12,130) && this->m_Type <= ITEMGET(12,135))
	{
		Gold = 240;
	}

	else if (this->m_Type == ITEMGET(13,76))
	{
		Gold = 3000;
	}

	else if (this->m_Type == ITEMGET(13,77))
	{
		Gold = 3000;
	}

	else if (this->m_Type == ITEMGET(13,78))
	{
		Gold = 3000;
	}

	else if (this->m_Type == ITEMGET(13,163))
	{
		Gold = 6000;
	}

	else if (this->m_Type == ITEMGET(13,164))
	{
		Gold = 6000;
	}

	else if (this->m_Type == ITEMGET(13,165))
	{
		Gold = 6000;
	}

	else if (this->m_Type == ITEMGET(13,166))
	{
		Gold = 3000;	// dump
	}

	else if (this->m_Type == ITEMGET(13,169))
	{
		Gold = 90000;
	}

	else if (this->m_Type == ITEMGET(13,170))
	{
		Gold = 90000;
	}

	else if (this->m_Type == ITEMGET(13,20))
	{
		Gold = 3000;
	}

	else if (this->m_Type == ITEMGET(13,80))
	{
		Gold = 3000;
	}

	else if (this->m_Type == ITEMGET(13,64))
	{
		Gold = 3000;
	}

	else if (this->m_Type == ITEMGET(13,65))
	{
		Gold = 3000;
	}

	else if (this->m_Type >= ITEMGET(13,109) && this->m_Type <= ITEMGET(13,115))
	{
		Gold = 3000;
	}

	else if (this->m_Type == ITEMGET(14,112))
	{
		Gold = 3000;
	}

	else if (this->m_Type == ITEMGET(14,113))
	{
		Gold = 3000;
	}

	else if (this->m_Type >= ITEMGET(14,121) && this->m_Type <= ITEMGET(14,124))
	{
		Gold = 3000;
	}

	else if (this->m_Type >= ITEMGET(13,122) && this->m_Type <= ITEMGET(13,123))
	{
		Gold = 6000;
	}

	else if (this->m_Type == ITEMGET(13,3))
	{
		Gold = 960000;

		for ( int k=0;k<3;k++)
		{
			if ( (this->m_Option3 & (1<<k)) != 0 )
			{
				Gold += 300000;
			}
		}
	}

	else if (this->m_Type == ITEMGET(14,17))
	{
		switch ( this->m_Level )
		{
			case 1:
				Gold = 10000;
				break;
			case 2:
				Gold = 50000;
				break;
			case 3:
				Gold = 100000;
				break;
			case 4:
				Gold = 300000;
				break;
			case 5:
				Gold = 500000;
				break;
			case 6:
				Gold = 800000;
				break;
			case 7:
				Gold = 1000000;
				break;
			default:
				Gold = 30000;	// main.exe 014919A4
				break;
		}
	}
	
	else if (this->m_Type == ITEMGET(14,18))
	{
		switch ( this->m_Level )
		{
			case 1:
				Gold = 15000;
				break;
			case 2:
				Gold = 75000;
				break;
			case 3:
				Gold = 150000;
				break;
			case 4:
				Gold = 450000;
				break;
			case 5:
				Gold = 750000;
				break;
			case 6:
				Gold = 1200000;
				break;
			case 7:
				Gold = 1500000;
				break;
			default:
				Gold = 30000;	// main.exe 014919A4
				break;
		}
	}

	else if (this->m_Type == ITEMGET(14,19))
	{
		switch ( this->m_Level )
		{
			case 1:
				Gold = 60000;
				break;
			case 2:
				Gold = 84000;
				break;
			case 3:
				Gold = 120000;
				break;
			case 4:
				Gold = 180000;
				break;
			case 5:
				Gold = 240000;
				break;
			case 6:
				Gold = 300000;
				break;
			case 7:
				Gold = 180000;
				break;
			default:
				Gold = 120000;	// main.exe 014919A4
				break;
		}
	}

	else if (this->m_Type == ITEMGET(14,20))
	{
		Gold = 900;
	}

	else if (this->m_Type == ITEMGET(14,21))	// dump 1406B7AA0
	{
		Gold = (int)(this->m_Durability) * ( (this->m_Level == 3) ? 3900 : 9000 );
	}

	else if (this->m_Type == ITEMGET(14,100))
	{
		Gold = (int)this->m_Durability * 300;
	}

	else if (this->m_Type == ITEMGET(14,9) && this->m_Level == 1)
	{
		Gold = 1000;
	}

	else if (this->m_Type == ITEMGET(13,18))
	{
		switch ( this->m_Level )
		{
			case 1:
				Gold = 150000;
				break;
			case 2:
				Gold = 660000;
				break;
			case 3:
				Gold = 720000;
				break;
			case 4:
				Gold = 780000;
				break;
			case 5:
				Gold = 840000;
				break;
			case 6:
				Gold = 900000;
				break;
			case 7:
				Gold = 960000;
				break;
			case 8:
				Gold = 1020000;
				break;
			default:
				Gold = 540000;	// main.exe 014919A4
				break;
		}
	}

	else if (this->m_Type == ITEMGET(13,16) || this->m_Type == ITEMGET(13,17)) 
	{
		switch ( this->m_Level )
		{
			case 1:
				Gold = 10000;
				break;
			case 2:
				Gold = 50000;
				break;
			case 3:
				Gold = 100000;
				break;
			case 4:
				Gold = 300000;
				break;
			case 5:
				Gold = 500000;
				break;
			case 6:
				Gold = 800000;
				break;
			case 7:
				Gold = 1000000;
				break;
			case 8:
				Gold = 1200000;
				break;
			default:
				Gold = 15000;	// main.exe 014919A4
				break;
		}
	}

	else if (this->m_Type == ITEMGET(13,29))
	{
		Gold = 5000;	// main.exe 014919A4 (dump of the server: 0)
	}

	else if (this->m_Type == ITEMGET(13,20))
	{
		switch ( this->m_Level )
		{
			case 0:
				Gold = 30000;
				break;
			default:
				Gold = 0;
				break;
		}
	}

	else if (this->m_Type == ITEMGET(13,31))
	{
		switch ( this->m_Level )
		{	
			case 0:
				Gold = 9000000;
				break;
			case 1:
				Gold = 4500000;
				break;
		}
	}

	else if (this->m_Type == ITEMGET(14,28))
	{
		Gold = 210000;
	}

	else if (this->m_Type == ITEMGET(14,29))
	{
		Gold = (int)this->m_Durability * 10000 * 3;
	}

	else if (this->m_Type == ITEMGET(14,45) ||
		      this->m_Type == ITEMGET(14,46) ||
			  this->m_Type == ITEMGET(14,47) ||
			  this->m_Type == ITEMGET(14,48) ||
			  this->m_Type == ITEMGET(14,49) ||
			  this->m_Type == ITEMGET(14,50))
	{
		Gold = (int)this->m_Durability * 50 * 3;
	}

	else if (this->m_Type == ITEMGET(12,26))
	{
		switch ( this->m_Level )
		{
			case 0:
				Gold = 60000;
				break;
		}
	}

	else if (this->m_Type == ITEMGET(14,51))
	{
		Gold = 200000;
	}

	else if (this->m_Type == ITEMGET(13,49) || this->m_Type == ITEMGET(13,50) || this->m_Type == ITEMGET(13,51))
	{
		switch ( this->m_Level )
		{
			case 1:
				Gold = 500000;
				break;
			case 2:
				Gold = 600000;
				break;
			case 3:
				Gold = 800000;
				break;
			case 4:
				Gold = 1000000;
				break;
			case 5:
				Gold = 1200000;
				break;
			case 6:
				Gold = 1400000;
				break;
			default:
				Gold = 0;
				break;
		}
	}

	else if (this->m_Type == ITEMGET(13,52) || this->m_Type == ITEMGET(13,53))
	{
		Gold = 3000000;
	}

	else if (this->m_Type == ITEMGET(13,145))
	{
		Gold = (int)this->m_Durability * 30000;
	}

	else if (this->m_Type == ITEMGET(13,146))
	{
		Gold = 600000;
	}

	else if (this->m_Type == ITEMGET(13,147))
	{
		Gold = (int)this->m_Durability * 300000;
	}

	else if (this->m_Type == ITEMGET(14,23) ||
			this->m_Type == ITEMGET(14,24) ||
			this->m_Type == ITEMGET(14,25) ||
			this->m_Type == ITEMGET(14,26) ||
			this->m_Type == ITEMGET(14,65) ||
			this->m_Type == ITEMGET(14,66) ||
			this->m_Type == ITEMGET(14,67) ||
			this->m_Type == ITEMGET(14,68))
	{
		Gold = 9000;
	}

	else if (this->m_Type == ITEMGET(12,288))	// Elemental Rune: price per durability (dump 1406B8006)
	{
		this->m_BuyMoney = (UINT64)this->m_Durability * g_ConfigRead.itemPrices.iElementalRuneBuyPrice;
		this->m_SellMoney = (UINT64)this->m_Durability * g_ConfigRead.itemPrices.iElementalRuneSellPrice;
		return;
	}

	else if (p->Value > 0)	// dump 1406B835F
	{
		Gold = p->Value;

		if ( this->m_Type >= ITEMGET(14,0) && this->m_Type <= ITEMGET(14,8) )	// Potions + Antidote
		{
			Gold = (p->Value * p->Value * 10) / 12;

			if ( this->m_Type == ITEMGET(14,3) || this->m_Type == ITEMGET(14,6) )
			{
				Gold *= 2;
			}

			if ( this->m_Level > 0 )
			{
				Gold *= (__int64)(pow(2.0f, Level)) ;
			}

			Gold = Gold/10*10;	// main.exe: rounded before the stack
			Gold *= (UINT64)this->m_Durability;
			this->m_BuyMoney = Gold;
			this->m_SellMoney = Gold/g_ConfigRead.itemPrices.btItemSellPriceDivisor;
			this->m_SellMoney = this->m_SellMoney/10*10;
			return;
		}

		if ( this->m_Type == ITEMGET(14,9) || this->m_Type == ITEMGET(14,10) || (this->m_Type >= ITEMGET(14,41) && this->m_Type <= ITEMGET(14,44)) )
		{
			Gold = (p->Value * p->Value * 10) / 12;	// main.exe 01492C7C: every item with a value

			if ( p->ItemKindA == 9 && this->m_Durability > 1.0f )
			{
				Gold *= (UINT64)this->m_Durability;	// main.exe 01492CAA: the jewels by the stack
			}
		}
	}

	else if (p->ItemKindA == ITEM_KIND_A_PENTAGRAM_MASTERY && p->ItemKindB == 43)	// dump 1406B83F0 (1405BC520): pentagrams, mastery ones too
	{
		Gold = this->m_Level * 10 * this->m_Level * (this->m_Level + 50) * p->RequireLevel + 100000;
	}

	else if ( ( (Type == 12 || Type == 13 || Type == 15) && ( p->ItemKindA != ITEM_KIND_A_WING || ( p->ItemKindB != ITEM_KIND_B_WING_1ST &&
		p->ItemKindB != ITEM_KIND_B_WING_2ND && p->ItemKindB != ITEM_KIND_B_LORD_CAPE && p->ItemKindB != ITEM_KIND_B_RAGEFIGHTER_CAPE &&
		p->ItemKindB != ITEM_KIND_B_MONSTER_WING && p->ItemKindB != ITEM_KIND_B_WING_3RD && p->ItemKindB != WING_GRADED_KINDB_4TH &&
		p->ItemKindB != WING_GRADED_KINDB_5TH ) ) ) || p->ItemKindA == ITEM_KIND_A_SKILL_ITEM )	// dump 1406B8440
	{
		Gold = Level2*Level2*Level2+100;

		for (int u=0;u<this->m_SpecialNum;u++)
		{
			switch ( this->m_Special[u] )
			{
				case 0x55:
					Gold += Gold*this->m_Option3;
			}
		}
	}

	else
	{
		bool bGeneralPrice = false;

		if (this->m_Type == ITEMGET(14,63))
		{
			Gold = 200000;
		}

		else if (this->m_Type == ITEMGET(14,85) || this->m_Type == ITEMGET(14,86) || this->m_Type == ITEMGET(14,87) || this->m_Type == ITEMGET(14,90))
		{
			Gold = (int)this->m_Durability * 300;
		}

		else if (this->m_Type == ITEMGET(14,141))
		{
			Gold = 672000;
		}

		else if (this->m_Type == ITEMGET(14,142))
		{
			Gold = 546000;
		}

		else if (this->m_Type == ITEMGET(14,143))
		{
			Gold = 471000;
		}

		else if (this->m_Type == ITEMGET(14,144))
		{
			Gold = 363000;
		}

		else if (this->m_Type == ITEMGET(14,176) || this->m_Type == ITEMGET(14,177) || this->m_Type == ITEMGET(14,178) || this->m_Type == ITEMGET(14,179))
		{
			Gold = Level2 * Level2 * (Level2 + 40) / 8 + 100;
		}

		else if (this->m_Type == ITEMGET(0,41))
		{
			Gold = 100000;
		}

		else if (this->m_Type >= ITEMGET(14,217) && this->m_Type <= ITEMGET(14,221))
		{
			Gold = 100000;	// dump
		}

		else if (this->m_Type == ITEMGET(14,234))
		{
			Gold = 1000000;	// dump (the 9.5 code gave 3000000 to every item from (14,234) on)
		}

		// dump 1406B7F1F..1406B8300: the S22 items
		else if (this->m_Type == ITEMGET(16,239))
		{
			Gold = 900000;
		}

		else if (this->m_Type == ITEMGET(12,150))
		{
			Gold = (int)this->m_Durability * 3000000;
		}

		else if (this->m_Type == ITEMGET(12,151))
		{
			Gold = (int)this->m_Durability * 9000000;
		}

		else if ( (this->m_Type >= ITEMGET(14,269) && this->m_Type <= ITEMGET(14,276)) || this->m_Type == ITEMGET(14,279) || this->m_Type == ITEMGET(14,280) )
		{
			this->m_BuyMoney = 1000;
			this->m_SellMoney = 1000;
			return;
		}

		else if (this->m_Type == ITEMGET(14,290) || this->m_Type == ITEMGET(14,320))
		{
			this->m_BuyMoney = (UINT64)((int)this->m_Durability) * ( (this->m_Type == ITEMGET(14,290)) ? 3000 : 3000000 );
			this->m_SellMoney = this->m_BuyMoney / g_ConfigRead.itemPrices.btItemSellPriceDivisor / 10 * 10;
			return;
		}

		else if (this->m_Type >= ITEMGET(14,309) && this->m_Type <= ITEMGET(14,312))
		{
			Gold = 1500000;
		}

		else if (this->m_Type == ITEMGET(14,316))
		{
			Gold = 6000000;
		}

		else if (this->m_Type == ITEMGET(14,317))
		{
			Gold = 60000000;
		}

		else if (this->m_Type >= ITEMGET(14,153) && this->m_Type <= ITEMGET(14,156))
		{
			Gold = 1000;
		}

		else if (this->m_Type >= ITEMGET(14,157) && this->m_Type <= ITEMGET(14,159))
		{
			Gold = 10000;
		}

		else if (p->ItemKindA == 24)
		{
			Gold = (UINT64)(this->m_Durability * 3000000.0f);
		}

		else if (p->ItemKindA == 23)
		{
			Gold = 30000000;
		}

		else if (this->m_Type == ITEMGET(20,94) || this->m_Type == ITEMGET(20,158))
		{
			Gold = (UINT64)(this->m_Durability * 30000.0f);
		}

		else if (p->ItemKindB == 92)
		{
			Gold = (UINT64)(this->m_Durability * 150000.0f);
		}

		else if (p->ItemKindB >= 93 && p->ItemKindB <= 99)
		{
			Gold = 600000;
		}

		else if (p->ItemKindB == 107)
		{
			Gold = 150000;
		}

		else if (this->m_Type == ITEMGET(14,467))
		{
			Gold = (UINT64)(this->m_Durability * 600000.0f);
		}

		else if (this->m_Type == ITEMGET(14,468))
		{
			Gold = (UINT64)(this->m_Durability * 1500000.0f);
		}

		else if (this->m_Type == ITEMGET(20,159))
		{
			Gold = 30000;
		}

		else if (this->m_Type == ITEMGET(20,161) || this->m_Type == ITEMGET(20,164) || this->m_Type == ITEMGET(20,238) || this->m_Type == ITEMGET(20,239))
		{
			Gold = (UINT64)(this->m_Durability * 3000.0f);
		}

		else
		{
			bGeneralPrice = true;
		}

		if ( bGeneralPrice == true )
		{
			switch ( this->m_Level )
			{
				case  5:	Level2 +=   4;	break;
				case  6:	Level2 +=  10;	break;
				case  7:	Level2 +=  25;	break;
				case  8:	Level2 +=  45;	break;
				case  9:	Level2 +=  65;	break;
				case 10:	Level2 +=  95;	break;
				case 11:	Level2 += 135;	break;
				case 12:	Level2 += 185;	break;
				case 13:	Level2 += 245;	break;
				case 14:	Level2 += 305;	break;
				case 15:	Level2 += 365;	break;
			}

			// dump 1406B8650: the wings and capes by item kind (1st / 2nd / 3rd / monster / 4th / 5th wings, capes)
			if ( p->ItemKindB == ITEM_KIND_B_WING_1ST || p->ItemKindB == ITEM_KIND_B_WING_2ND || p->ItemKindB == ITEM_KIND_B_WING_3RD ||
				p->ItemKindB == ITEM_KIND_B_MONSTER_WING || p->ItemKindB == WING_GRADED_KINDB_4TH || p->ItemKindB == ITEM_KIND_B_LORD_CAPE ||
				p->ItemKindB == ITEM_KIND_B_RAGEFIGHTER_CAPE || p->ItemKindB == WING_GRADED_KINDB_5TH )
			{
				Gold = 40000000 + 11 * Level2 * Level2 * (Level2 + 40);
			}

			else
			{
				Gold = Level2 * Level2 * (Level2 + 40) / 8 + 100;

				if ( this->m_Type == ITEMGET(14,224) || this->m_Type == ITEMGET(14,342) )
				{
					Gold *= (UINT64)this->m_Durability;	// main.exe 01493B38: by the stack (it does so for every stack, only these two are sold by an NPC)
				}
			}

			if ( Type >= 0 && Type <=  6 )
			{
				if ( p->TwoHand == 0 )
				{
					Gold = Gold*80/100;
				}
			}

			for ( int g=0;g<this->m_SpecialNum;g++)
			{
				switch ( this->m_Special[g] )
				{
					case 18:
					case 19:
					case 20:
					case 21:
					case 22:
					case 23:
					case 24:
					case 56:
					case 223:	// dump 1406B8731: the S22 skill specials too
					case 224:
					case 225:
					case 260:
					case 261:
					case 270:
						Gold += (UINT64)(Gold * 1.5);
						break;

					case 80:	// dump 1406B87A9: PriceSettings.ini [ItemOption] ValueMultiplier_<level> / 10 (the socket accessories only levels 1..3)
					case 81:
					case 83:
					case 85:
					case 113:
					case 82:
						if ( this->m_Option3 >= 1 && this->m_Option3 <= 7 && ( this->m_Special[g] == 82 || this->m_Type < ITEMGET(20,39) ||
							this->m_Type > ITEMGET(20,42) || this->m_Option3 <= 3 ) )
						{
							Gold += (UINT64)((double)((float)Gold * g_ConfigRead.itemPrices.fValueMultiplier[this->m_Option3]) / 10.0);
						}
						break;

					case 84:
						Gold += (UINT64)(Gold * 25.0 / 100.0);
						break;

					case 86:
					case 87:
					case 88:
					case 89:
					case 90:
					case 91:
					case 92:
					case 93:
					case 94:
					case 95:
					case 96:
					case 97:
					case 98:
					case 99:
					case 116:
					case 121:
					case 122:
						Gold += Gold;
						break;

					case 100:
					case 101:
					case 102:
					case 103:
					case 104:
					case 105:
					case 108:
					case 109:
					case 110:
					case 111:
					case 114:
					case 117:
					case 118:
						Gold += (UINT64)(Gold * 25.0 / 100.0);
						break;

				}
			}
		}
	}

	if (g_kItemSystemFor380.Is380OptionItem(this) == TRUE)	// dump 1406B88E0
	{
		Gold += (UINT64)(Gold * 16.0 / 100.0);
	}

	// dump 1406B8960: HarmonyOptionRenewal options (1..13, 1403433A0) add 50000 each
	if ( g_HarmonyOptionRenewal.HasOptions(this) == true )
	{
		for ( int i = 0; i < 3; i++ )
		{
			if ( this->m_btHarmonyOption[i] >= 1 && this->m_btHarmonyOption[i] <= 13 )
			{
				Gold += 50000;
			}
		}
	}

	if (g_SocketOptionSystem.IsSocketItem(this) == TRUE)	// dump 1406B89A0: 70% per used slot plus the seed sphere values
	{
		int iSocketSlotCount = 0;
		DWORD dwSeedSphereValue = 0;

		// S22 IGC.GameServer_R_dump.exe sub_1404E4EF0 (1406B8AA6..1406B8B4E): every opened slot counts, the empty ones (0xFE)
		// included; only the seed spheres add their value. The dump tests the low byte only, the full 10-bit slot is kept here
		for (int i=0;i<5;i++)
		{
			if (g_SocketOptionSystem.GetSocketSlot(this, i) == SOCKET_SLOT_NONE)
			{
				continue;
			}

			iSocketSlotCount++;

			WORD wSeedSphereIndex = g_SocketOptionSystem.GetSeedSphereIndex(this, i);

			if (wSeedSphereIndex != SEED_SPHERE_INDEX_NONE)
			{
				dwSeedSphereValue += g_SocketOptionSystem.GetSeedSphereValue(wSeedSphereIndex);
			}
		}

		Gold += (UINT64)((double)(Gold * (7 * iSocketSlotCount)) / 10.0) + dwSeedSphereValue;
	}

	// dump 1406B8BC0 (the pentagram item wrapper 1405BC4E0, not for an expired period item): 0.8 per errtel slot, the five of
	// 1406B8BDB..1406B8C10
	if (g_PentagramSystem.IsPentagramItem(this) == true)
	{
		int iPentagramSocketSlotCount = 0;

		for (int i=0;i<5;i++)
		{
			if (this->m_SocketOption[i] != 0xFF)
			{
				iPentagramSocketSlotCount++;
			}
		}

		Gold = (UINT64)((double)iPentagramSocketSlotCount * 0.8 * (double)Gold);
	}

	if (this->IsItem() == TRUE && this->IsPeriodItemExpire() == FALSE && g_PentagramSystem.IsErrtel(this->m_Type) == true)	// dump 1406B8C6F (1405BC5D0): the errtel ranks
	{
		int iRankCount = 0;
		int iTotalLevel = 0;

		for (int i=0;i<5;i++)
		{
			if (this->m_SocketOption[i] != 0xFF)
			{
				iTotalLevel += (this->m_SocketOption[i] & 0xF0) >> 4;
				iRankCount++;
			}
		}

		int iAddLevel = 5 * iTotalLevel + p->Level;
		Gold = (UINT64)(2 * iRankCount) * (UINT64)(iAddLevel * iAddLevel / 8 * (iAddLevel + 40) + 100);
	}

	// dump 1406B8D5C: a set legendary weapon / shield doubles once plus once per weapon option of the slot 3 (7 = none, 1400B3BC0)
	if ( ( p->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON || IsLegendaryShield(p) == true ) && this->IsSetItem() != 0 )
	{
		int iDouble = 1 + ( ( (this->m_SocketOption[3] >> 3) & 7 ) != 7 ) + ( ( this->m_SocketOption[3] & 7 ) != 7 );

		Gold <<= iDouble;
	}

	if ( this->m_Type == ITEMGET(12,215) )	// dump 1406B8DAD: Pentagram for Beginners
	{
		Gold = 3;
	}

	else if ( this->m_Type >= ITEMGET(20,39) && this->m_Type <= ITEMGET(20,42) )	// the socket accessories
	{
		Gold /= 100;
	}

	if ( p->ItemKindB == 60 )	// dump 1406B8DCB: by item kind (the 9.5 code had (12,266) / (12,267))
	{
		Gold = 300000000;
	}

	else if ( p->ItemKindB == 62 )
	{
		Gold = 3000000;
	}

	else if (Gold > 3000000000)
	{
		Gold = 3000000000;
	}

	this->m_BuyMoney = Gold;
	this->m_SellMoney = Gold;

	if ( p->NonValue == 1 )	// dump 1406B8E1A: ItemList NonValue
	{
		this->m_BuyMoney = 0;
		this->m_SellMoney = 0;
	}

	// dump 1406B8E3A: (14,153..159) and (14,217..221) are sold at the buy price
	if ( !( this->m_Type >= ITEMGET(14,153) && this->m_Type <= ITEMGET(14,159) ) && !( this->m_Type >= ITEMGET(14,217) && this->m_Type <= ITEMGET(14,221) ) )
	{
		this->m_SellMoney /= g_ConfigRead.itemPrices.btItemSellPriceDivisor;
	}

	// dump 1406B8E80: the sell price drops with the durability (up to 60%) except for these items
	static const int s_iNoDurabilityPrice[] = { ITEMGET(13,20), ITEMGET(14,28), ITEMGET(14,29), ITEMGET(14,21), ITEMGET(13,7), ITEMGET(13,11),
		ITEMGET(13,15), ITEMGET(13,16), ITEMGET(13,17), ITEMGET(13,18), ITEMGET(13,32), ITEMGET(13,33), ITEMGET(13,34), ITEMGET(13,35),
		ITEMGET(13,36), ITEMGET(13,37), ITEMGET(14,45), ITEMGET(14,46), ITEMGET(14,47), ITEMGET(14,48), ITEMGET(14,49), ITEMGET(14,85),
		ITEMGET(14,100), ITEMGET(14,86), ITEMGET(14,87), ITEMGET(14,88), ITEMGET(14,89), ITEMGET(14,90), ITEMGET(14,101), ITEMGET(14,110),
		ITEMGET(13,76), ITEMGET(13,77), ITEMGET(13,78), ITEMGET(13,80), ITEMGET(13,122), ITEMGET(13,123), ITEMGET(13,163), ITEMGET(13,164),
		ITEMGET(13,165), ITEMGET(13,166), ITEMGET(13,169), ITEMGET(13,170), ITEMGET(12,288), ITEMGET(12,266), ITEMGET(12,267),
		ITEMGET(12,150), ITEMGET(12,151), ITEMGET(14,35), ITEMGET(14,36), ITEMGET(14,37), ITEMGET(13,145), ITEMGET(13,146), ITEMGET(13,147) };
	bool bDurabilityPrice = !( this->m_Type >= ITEMGET(14,0) && this->m_Type <= ITEMGET(14,8) ) && this->m_Type < ITEMGET(14,151) &&
		!( this->m_Type >= ITEMGET(13,109) && this->m_Type <= ITEMGET(13,115) ) && !( this->m_Type >= ITEMGET(13,128) && this->m_Type <= ITEMGET(13,134) ) &&
		!( this->m_Type >= ITEMGET(12,130) && this->m_Type <= ITEMGET(12,135) ) && g_PentagramSystem.IsKindPentagram(this->m_Type) == false &&
		g_PentagramSystem.IsErrtel(this->m_Type) == false && g_PentagramSystem.IsMithril(this->m_Type) == false;	// dump 1406B9030 / 1406B903D / 1406B904D: by code

	for ( int i = 0; i < _countof(s_iNoDurabilityPrice) && bDurabilityPrice == true; i++ )
	{
		if ( s_iNoDurabilityPrice[i] == this->m_Type )
		{
			bDurabilityPrice = false;
		}
	}

	if ( bDurabilityPrice == true && this->m_BaseDurability != 0.0f )
	{
		float persent = 1.0f - this->m_Durability / this->m_BaseDurability;

		if ( persent > 0.0f )
		{
			this->m_SellMoney -= (UINT64)(this->m_SellMoney * 0.6 * persent);
		}
	}

	// main.exe 01494A5D: no sell price for these. Their shop price must not turn into zen, so 1 zen as before the shop price was set
	// (the tickets of level 1 and up keep the price of the server)
	if ( this->m_Type == ITEMGET(14,111) || this->m_Type == ITEMGET(13,29) || ( this->m_Level == 0 &&
		( ( this->m_Type >= ITEMGET(13,16) && this->m_Type <= ITEMGET(13,18) ) || ( this->m_Type >= ITEMGET(14,17) && this->m_Type <= ITEMGET(14,19) ) ) ) )
	{
		this->m_SellMoney = 0;
	}

	if ( this->m_SellMoney == 0 )	// dump 1406B8F7A
	{
		this->m_SellMoney = 1;
	}

	if ( this->m_Type == ITEMGET(12,222) || this->m_Type == ITEMGET(12,232) || this->m_Type == ITEMGET(12,242) || this->m_Type == ITEMGET(12,252) )
	{
		this->m_SellMoney = 1;	// the beginner errtels
	}

	else if ( this->m_SellMoney >= 1000 )
	{
		this->m_SellMoney = this->m_SellMoney/100*100;
	}
	else if ( this->m_SellMoney >= 100 )
	{
		this->m_SellMoney = this->m_SellMoney/10*10;
	}

	if ( this->m_BuyMoney >= 1000 )
	{
		this->m_BuyMoney = this->m_BuyMoney/100*100;
	}
	else if ( this->m_BuyMoney >= 100 )
	{
		this->m_BuyMoney = this->m_BuyMoney/10*10;
	}

	if (g_ConfigRead.data.common.joinmuSellPriceZero == true)
	{
		this->m_SellMoney = 0;
	}
}


BOOL CItem::GetSize(int & w, int & h)
{
	w=ItemAttribute[this->m_Type].Width  ;
	h=ItemAttribute[this->m_Type].Height  ;

	return 1;
}

int CItem::ItemDefense()
{
	int Defense;
	
	if (this->m_Type < 0)
	{
		return 0;
	}
	else
	{
		if (this->m_IsValidItem == false)
		{
			return 0;
		}
		else
		{
			Defense=this->m_Defense;
			this->PlusSpecial(&Defense, 83);
			return Defense;
		}
	}
}




// S22 IGC.GameServer_R_dump.exe sub_1406B97B0: the class (0..15) and the four evolution flags of the player (PlayerData +0x95..+0x98,
// the DbClass bits 0..3: 2nd, 3rd, 4th, 5th). RequireClass 0 refuses without a log, 2..5 need the flag of that evolution, 1 and
// any value above 5 pass
BOOL CItem::IsClass(char aClass, BYTE btDbClass)
{
	if ((BYTE)aClass >= MAX_TYPE_PLAYER)
	{
		g_Log.Add("CItem: Invalid class: %d (%s %d)", aClass, __FILE__, __LINE__);
		return 0;
	}

	switch (this->m_RequireClass[(BYTE)aClass])
	{
		case 0:
			return 0;

		case 2:
			if ((btDbClass & 0x01) == 0)
			{
				g_Log.Add("CItem: Wrong Quest State (ChangeUP)");
				return 0;
			}
			break;

		case 3:
			if ((btDbClass & 0x02) == 0)
			{
				g_Log.Add("CItem: Wrong Quest State (ThirdChangeUP)");
				return 0;
			}
			break;

		case 4:
			if ((btDbClass & 0x04) == 0)
			{
				g_Log.Add("CItem: Wrong Quest State (FourthChangeUP)");
				return 0;
			}
			break;

		case 5:
			if ((btDbClass & 0x08) == 0)
			{
				g_Log.Add("CItem: Wrong Quest State (FifthChangeUP)");
				return 0;
			}
			break;
	}

	return 1;
}

LPSTR CItem::GetName()
{
	return &ItemAttribute[this->m_Type].Name[0];
}


void CItem::PlusSpecialSetRing(BYTE * Value)
{
	if ( this->m_Type < 0 )
	{
		return;
	}

	if ( this->IsSetItem() == FALSE )
	{
		return;
	}

	if ( this->m_Durability == 0.0f)
	{
		return;
	}

	if ( this->m_IsValidItem == false )
	{
		return;
	}

	LPITEM_ATTRIBUTE p = &ItemAttribute[this->m_Type];

	if ( p->ResistanceType == -1 )
	{
		return;
	}

	BYTE iValue = 5;
	Value[p->ResistanceType] += iValue - (BYTE)( iValue * this->m_CurrentDurabilityState);

}


void CItem::PlusSpecial(int * Value, int Special)
{
	if ( this->m_Type < 0 )
	{
		return;
	}

	if ( this->m_Durability == 0.0f)
	{
		return;
	}

	if ( this->m_IsValidItem == false )
	{
		return;
	}

	for (int i =0;i<this->m_SpecialNum;i++)
	{
		if ( this->m_Special[i] == Special )
		{
			switch ( Special )
			{
				case 82:
					{
						int lc3 = this->m_Option3*5;
						*Value += lc3 - (int)( lc3 * this->m_CurrentDurabilityState );
					}
					break;

				case 84:
					* Value += 5;	// dump 1406B9A05: 5 (the port added 4)
					break;

				case 93:
					*Value = *Value + (this->m_Level + 20) * 5;	// dump 1406B9A17
					break;

				case 81:
				case 80:
				case 83:
				case 113:
					{
						int lc4 = this->m_Option3*4;
						*Value += lc4 - (int)( lc4 * this->m_CurrentDurabilityState );
					}
					break;

				case 100:
				case 101:
					*Value =  *Value + this->m_Level * 5 + 50;
					break;

				case 103:
					*Value += 50;	// dump 1406B9A31: a fixed 50 (PetSettings.ini DinorantMaxAGIncreaseValue is the 1406BA650 bonus)
					break;

				case 105:
					*Value =  *Value + this->m_Level * 5 + 10;
					break;

				default:
					*Value = *Value + (this->m_Option3*4);
					break;
			}
		}
	}
}


void CItem::PlusSpecialPercentEx(int * Value, int SourceValue, int Special)
{
	if ( this->m_Type < 0 )
	{
		return;
	}

	if ( this->m_Durability == 0.0f )
	{
		return;
	}

	if ( this->m_IsValidItem == false  )
	{
		return;
	}

	for ( int i =0;i<this->m_SpecialNum;i++)
	{
		if ( this->m_Special[i] == Special )
		{
			int lc3 = SourceValue * this->m_Option3/100;
			*Value += lc3 - (int)(lc3 * this->m_CurrentDurabilityState );
		}
	}
}

void CItem::PlusSpecialPercentEx(float * Value, float SourceValue, float Special)
{
	if ( this->m_Type < 0 )
	{
		return;
	}

	if ( this->m_Durability == 0.0f )
	{
		return;
	}

	if ( this->m_IsValidItem == false  )
	{
		return;
	}

	for ( int i =0;i<this->m_SpecialNum;i++)
	{
		if ( this->m_Special[i] == Special )
		{
			int lc3 = SourceValue * this->m_Option3/100;
			*Value += lc3 - (int)(lc3 * this->m_CurrentDurabilityState );
		}
	}
}

void CItem::SetItemPlusSpecialStat(int * Value, int Special)
{
	if ( this->m_Type < 0 )
	{
		return;
	}

	if ( this->m_Durability == 0.0f )
	{
		return;
	}

	for ( int i =0;i<this->m_SpecialNum;i++)
	{
		if ( this->m_Special[i] == Special )
		{
			switch ( Special )
			{
				case 170:	// dump 1406B9B60: the ancient stats 170..174
				case 171:
				case 172:
				case 173:
				case 174:
					{
						int lc3 = this->m_SetAddStat;
						//*Value += lc3 - (int)(lc3 * this->m_CurrentDurabilityState);
						*Value += lc3;
					}
					break;

				default:
					*Value += this->m_Option3*3;
			}
		}
	}
}

int CItem::GetAddStatType()
{
	LPITEM_ATTRIBUTE p;
	p = &ItemAttribute[this->m_Type];
	return p->SetAttr;
}

int CItem::GetWeaponType()
{
	if ( this->m_Type <= ITEMGET(5,0) )
	{
		return 1;
	}

	if ( this->m_Type <= ITEMGET(6,0) )
	{
		return 2;
	}
	return 0;
}


void CItem::SetPetItemInfo(int petlevel, UINT64 petexp)
{
	if ( this->m_Type == ITEMGET(13,4) )
	{
		this->m_PetItem_Level = petlevel;
		this->m_PetItem_Exp = petexp;

		if ( this->m_PetItem_Exp < gPetItemExp.m_DarkHorseExpTable[this->m_PetItem_Level] || this->m_PetItem_Exp >= gPetItemExp.m_DarkHorseExpTable[1+this->m_PetItem_Level] )
		{
			this->m_PetItem_Exp = gPetItemExp.m_DarkHorseExpTable[this->m_PetItem_Level];
		}

		this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
			this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
		this->PetValue();
		this->m_IsLoadPetItemInfo = 1;
	}
	else if ( this->m_Type == ITEMGET(13,5) )
	{
		this->m_PetItem_Level = petlevel;
		this->m_PetItem_Exp = petexp;

		if ( this->m_PetItem_Exp < gPetItemExp.m_DarkSpiritExpTable[this->m_PetItem_Level] || this->m_PetItem_Exp >= gPetItemExp.m_DarkSpiritExpTable[1+this->m_PetItem_Level] )
		{
			this->m_PetItem_Exp = gPetItemExp.m_DarkSpiritExpTable[this->m_PetItem_Level];
		}

		this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
			this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);

		this->PetValue();
		this->m_IsLoadPetItemInfo = 1;
	}
}



// S22 IGC.GameServer_R_dump.exe sub_1406B9D30: the Convert of a new level keeps the item sockets, bonus option and period flag (dump
// 1406B9D69 / 1406B9E5D); the level cap and the exp table per pet type come from 1406BEA00 / 1406BEA30, whose table is written by
// virtualized code (only the 9.5 Dark Horse / Dark Raven tables are known)
BOOL CItem::AddPetItemExp(UINT64 petexp)
{
	if ( this->m_Durability <= 0.0f )
	{
		return FALSE;
	}

	if ( this->m_IsLoadPetItemInfo == 0 )
	{
		return FALSE;
	}

	if ( this->m_PetItem_Level < 1 )
	{
		this->m_PetItem_Level = 1;
		this->m_PetItem_Exp = 0;
		this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
			this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, this->m_SocketOption, this->m_BonusSocketOption, this->m_PeriodItemOption, CURRENT_DB_VERSION);
		this->PetValue();

		return FALSE;
	}

	if ( this->m_Type == ITEMGET(13,4) )
	{
		if ( this->m_PetItem_Level >= MAX_PET_LEVEL )
		{
			return FALSE;
		}

		BOOL ret = FALSE;
		UINT64 maxexp = gPetItemExp.m_DarkHorseExpTable[1+this->m_PetItem_Level];
		this->m_PetItem_Exp += petexp;

		while ( this->m_PetItem_Exp >= maxexp )
		{
			if(this->m_PetItem_Level == MAX_PET_LEVEL)
			{
				ret = TRUE;
				break;
			}
			this->m_PetItem_Level++;
			maxexp = gPetItemExp.m_DarkHorseExpTable[1+this->m_PetItem_Level];
			ret = TRUE;
		}

		if (ret != FALSE)
		{
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
				this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, this->m_SocketOption, this->m_BonusSocketOption, this->m_PeriodItemOption, CURRENT_DB_VERSION);
			this->PetValue();

			return TRUE;
		}
	}
	else if ( this->m_Type == ITEMGET(13,5) )
	{
		if ( this->m_PetItem_Level >= MAX_PET_LEVEL )
		{
			return FALSE;
		}

		BOOL ret = FALSE;
		UINT64 maxexp = gPetItemExp.m_DarkSpiritExpTable[1+this->m_PetItem_Level];

		this->m_PetItem_Exp += petexp;

		while ( this->m_PetItem_Exp >= maxexp )
		{
			if(this->m_PetItem_Level == MAX_PET_LEVEL)
			{
				ret = TRUE;
				break;
			}

			this->m_PetItem_Level++;
			maxexp = gPetItemExp.m_DarkSpiritExpTable[1+this->m_PetItem_Level];
			ret = TRUE;
		}

		if (ret != FALSE)
		{
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
				this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, this->m_SocketOption, this->m_BonusSocketOption, this->m_PeriodItemOption, CURRENT_DB_VERSION);
			this->PetValue();

			return TRUE;
		}
	}

	return FALSE;
}

BOOL CItem::DecPetItemExp(int percent)
{
	if ( this->m_IsLoadPetItemInfo == 0 )
	{
		return FALSE;
	}

	if ( this->m_PetItem_Level < 1 )
	{
		this->m_PetItem_Level = 1;
		this->m_PetItem_Exp = 0;
		this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
			this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
		this->PetValue();

		return FALSE;
	}

	if ( this->m_Type == ITEMGET(13,4) )
	{
		UINT64 exp = gPetItemExp.m_DarkHorseExpTable[1+this->m_PetItem_Level] - gPetItemExp.m_DarkHorseExpTable[this->m_PetItem_Level];
		exp = exp * percent/100;
		this->m_PetItem_Exp -= exp;

		if ( this->m_PetItem_Exp < 0 )
		{
			this->m_PetItem_Level = 1;
			this->m_PetItem_Exp = 0;
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
				this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
			this->PetValue();
		}
		else if ( this->m_PetItem_Exp < gPetItemExp.m_DarkHorseExpTable[this->m_PetItem_Level] )
		{
			this->m_PetItem_Level--;
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
				this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
			this->PetValue();
			
			return TRUE;
		}
	}
	else if ( this->m_Type == ITEMGET(13,5) )
	{
		UINT64 exp = gPetItemExp.m_DarkSpiritExpTable[1+this->m_PetItem_Level] - gPetItemExp.m_DarkSpiritExpTable[this->m_PetItem_Level];
		exp = exp * percent/100;
		this->m_PetItem_Exp -= exp;

		if ( this->m_PetItem_Exp < 0 )
		{
			this->m_PetItem_Level = 1;
			this->m_PetItem_Exp = 0;
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
				this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
			this->PetValue();
		}
		else if ( this->m_PetItem_Exp < gPetItemExp.m_DarkSpiritExpTable[this->m_PetItem_Level] )
		{
			this->m_PetItem_Level--;
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
				this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
			this->PetValue();
			
			return TRUE;
		}
	}

	return FALSE;
}

BOOL CItem::PetItemLevelDown(UINT64 exp)
{
	if ( this->m_IsLoadPetItemInfo == FALSE )
	{
		return FALSE;
	}

	if ( this->m_PetItem_Level < 2 )
	{
		return FALSE;
	}

	this->m_PetItem_Exp -= exp;
	this->m_PetItem_Level--;

	if ( this->m_Type == ITEMGET(13,4) )
	{
		int petlevel = this->m_PetItem_Level;
		UINT64 petexp = gPetItemExp.m_DarkHorseExpTable[petlevel];

		while ( this->m_PetItem_Exp <= petexp )
		{
			if ( petlevel <= 1 )
			{
				break;
			}

			petlevel--;
			petexp = gPetItemExp.m_DarkHorseExpTable[petlevel];
		}

		this->m_PetItem_Level = petlevel;
	}
	else if ( this->m_Type == ITEMGET(13,5) )
	{
		int petlevel = this->m_PetItem_Level;
		UINT64 petexp = gPetItemExp.m_DarkSpiritExpTable[petlevel];

		while ( this->m_PetItem_Exp <= petexp )
		{
			if ( petlevel <= 1 )
			{
				break;
			}

			petlevel--;
			petexp = gPetItemExp.m_DarkSpiritExpTable[petlevel];
		}

		this->m_PetItem_Level = petlevel;
	}

	this->Convert(this->m_Type, this->m_Option1, this->m_Option2,
		this->m_Option3, this->m_NewOption, this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
	this->PetValue();

	return TRUE;
}



void CItem::PetValue()
{
	if ( this->m_Type == ITEMGET(13,4) )
	{
		this->m_SellMoney = this->m_PetItem_Level * 2000000;
	}
	else if ( this->m_Type == ITEMGET(13,5) )
	{
		this->m_SellMoney = this->m_PetItem_Level * 1000000;
	}

	this->m_BuyMoney = this->m_SellMoney;

	if ( this->m_SellMoney >= 1000 )
	{
		this->m_SellMoney = this->m_SellMoney / 100 * 100;
	}
	else if ( this->m_SellMoney >= 100 )
	{
		this->m_SellMoney = this->m_SellMoney / 10 * 10;
	}

	if ( this->m_BuyMoney >= 1000 )
	{
		this->m_BuyMoney = this->m_BuyMoney / 100 * 100;
	}
	else if ( this->m_BuyMoney >= 100 )
	{
		this->m_BuyMoney = this->m_BuyMoney / 10 * 10;
	}

	if (g_ConfigRead.data.common.joinmuSellPriceZero == true)
	{
		this->m_SellMoney = 0;
	}
}


BOOL CItem::IsExtItem()
{
	if ( this->m_Type == ITEMGET(13,37) )
	{
		return FALSE;
	}

	// dump 1406BA490: socket items keep the high bits of the 5th slot in m_NewOption 0x30, only the socket necklaces (3 slots,
	// 1406BE1D0) are excellent
	if ( g_SocketOptionSystem.IsEnableSocketItem(this->m_Type) == true )
	{
		return ( g_SocketOptionSystem.GetSlotCount(this->m_Type) < MAX_SOCKET_OPTION && (this->m_NewOption & 0x7F) != 0 ) ? TRUE : FALSE;
	}

	if ( (this->m_NewOption & 0x7F)!= 0 )
	{
		return TRUE;
	}

	// S22: excellent option numbers 6.. are kept in the sockets 0..2 (dump 1406BA4C6..1406BA524), not for the item types that use
	// the sockets: pentagrams (IsKindPentagram 1405BC520), errtels (IsErrtel 1405BC610: 12,505..508 and the jewel option table),
	// muuns (IsMuunItem 140552A70), Stone of Evolution (140552AF0), ItemKindB 79 and ItemKindA 28 (artifacts)
	if (g_PentagramSystem.IsKindPentagram(this->m_Type) == true || g_PentagramSystem.IsErrtel(this->m_Type) == true ||
		g_CMuunSystem.IsMuunItem(this->m_Type) == true || g_CMuunSystem.IsStoneofEvolution(this->m_Type) == true)
	{
		return FALSE;
	}

	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(this->m_Type);

	if (lpAttr == NULL || lpAttr->ItemKindB == 79 || lpAttr->ItemKindA == ITEM_KIND_A_ARTIFACT)
	{
		return FALSE;
	}

	for (int i = 0; i < 3; i++)
	{
		if (this->m_SocketOption[i] != 0xFF)
		{
			return TRUE;
		}
	}

	return FALSE;
}

BOOL CItem::IsCurseSpell()
{
	if ( this->m_IsValidItem == FALSE )
	{
		return 0;
	}

	if ( this->m_Type < 0 )
	{
		return 0;
	}

	return this->m_CurseSpell;
}

// dump 1406BA5F0: the Dinorant option bits are the additional option (CItem+194, set by Convert 1406B562E), not the excellent byte
BOOL CItem::IsDinorantReduceAttackDamaege()
{
	if ( this->m_Durability  < 1.0f )
	{
		return 0;
	}

	if ( (this->m_Option3 & 1 ) == 1 )
	{
		return g_ConfigRead.pet.DinorantAdditionalDamageAbsorb;	// S22 PetSettings.ini (was 5)
	}
	return 0;
}

// dump 1406BA650: max AG of the Dinorant option 0x02 (added by CalcCharacter 14058412D to MaxBP)
int CItem::IsDinorantAddMaxAG()
{
	if ( this->m_Durability < 1.0f )
	{
		return 0;
	}

	if ( (this->m_Option3 & 2) != 0 )
	{
		return g_ConfigRead.pet.DinorantMaxAGIncrease;
	}

	return 0;
}

// dump 1406BA620: attack speed of the Dinorant option 0x04 (added by CalcCharacter 14058417F to the magic speed)
int CItem::IsDinorantAddAttackSpeed()
{
	if ( this->m_Durability < 1.0f )
	{
		return 0;
	}

	if ( (this->m_Option3 & 4) != 0 )
	{
		return g_ConfigRead.pet.DinorantAttackSpeedIncrease;
	}

	return 0;
}

// dump 1406BDBF0: life recovery of the additional option of the rings / pendants / wings, the Common.ini [HPRecovery] OptionLevel1..7
// value of its level (the table the client also gets in FA:A1), 0 out of 1..7
int CItem::GetLifeRecoveryOption()
{
	if ( this->m_Option3 < 1 || this->m_Option3 > 7 )
	{
		return 0;
	}

	return g_ConfigRead.data.common.HPRecoveryOptionLevel[this->m_Option3 - 1];
}

// dump 1406BA5C0: the legendary set bonus of the item when it is valid and of the asked LEGENDARY_SET_BONUS_TYPE
int CItem::GetLegendarySetValue(int iType)
{
	if ( this->m_IsValidItem == false || this->m_Type < 0 )
	{
		return 0;
	}

	if ( this->m_btLegendarySetType != iType )
	{
		return 0;
	}

	return this->m_wLegendarySetValue;
}

// dump 1406BA680: 0 red, 1 black, 2 blue, 3 gold, -1 broken or unknown
int CItem::GetFenrirType()
{
	if ( this->m_Durability < 1.0f )
	{
		return -1;
	}

	if ( this->m_NewOption == 0 )
	{
		return 0;
	}

	if ( (this->m_NewOption&1) == 1 )
	{
		return 1;
	}

	if ( (this->m_NewOption&2) == 2 )
	{
		return 2;
	}

	if ( (this->m_NewOption&4) == 4 )
	{
		return 3;
	}

	return -1;
}

// dump 1406BA7C0 ([Pet] <Colour>FenrirDurabilityRate)
int CItem::GetFenrirDurabilityRate()
{
	int iType = this->GetFenrirType();

	if ( iType < 0 )
	{
		return 0;
	}

	return g_ConfigRead.pet.FenrirDurabilityRate[iType];
}

// dump 1406BA840 ([Pet] <Colour>FenrirRepairRate, n/10000)
int CItem::GetFenrirRepairRate()
{
	int iType = this->GetFenrirType();

	if ( iType < 0 )
	{
		return 0;
	}

	return g_ConfigRead.pet.FenrirRepairRate[iType];
}

// dump 1406BA6D0
int CItem::IsFenrirIncLastAttackDamage()
{
	if ( this->GetFenrirType() == 1 )
	{
		return g_ConfigRead.pet.BlackFenrirIncDmg;
	}

	return 0;
}

// dump 1406BA700
int CItem::IsFenrirDecLastAttackDamage()
{
	if ( this->GetFenrirType() == 2 )
	{
		return g_ConfigRead.pet.BlueFenrirDecDmg;
	}

	return 0;
}

int CItem::IsFenrirAddExp()
{
	if ( this->m_Durability < 1.0f )
	{
		return 0;
	}

	if ( this->m_NewOption == 0 )
	{
		return g_ConfigRead.pet.RedFenrirAddExp;
	}

	if ( (this->m_NewOption&1) == 1 )	// dump 1406BA740: the exp table is Red, Blue, Black, Gold by GetFenrirType
	{
		return g_ConfigRead.pet.BlueFenrirAddExp;
	}

	if ( (this->m_NewOption&2) == 2 )
	{
		return g_ConfigRead.pet.BlackFenrirAddExp;
	}

	if ( (this->m_NewOption&4) == 4 )
	{
		return g_ConfigRead.pet.GoldFenrirAddExp;
	}

	return 0;
}

int CItem::IsFenrirIllusionDecDmg()
{
	if ( this->m_Durability < 1.0f )
	{
		return 0;
	}

	if ( (this->m_NewOption&4) == 4 )
	{
		return g_ConfigRead.pet.GoldFenrirDefenseRise; // custom feature dmg dec 
	}

	return 0;
}

int CItem::IsFenrirIllusion()
{
	if ( this->m_Durability < 1.0f )
	{
		return 0;
	}

	if ( (this->m_NewOption&4) == 4 )
	{
		return g_ConfigRead.pet.GoldFenrirAttackRise; //Attack %
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1406BA790: a golden Fenrir that is not broken (GetFenrirType 3), the flag of the ride
// select pet option 4 and of the CharSet; IsFenrirIllusion gives the attack config value, 0 when it is configured as 0
bool CItem::IsGoldFenrir()
{
	if (this->m_Durability < 1.0f)
	{
		return false;
	}

	return this->GetFenrirType() == 3;
}

int CItem::IsPeriodItem()
{
	return (this->m_PeriodItemOption & 1) == 1;
}

int CItem::IsPeriodItemExpire()
{
	if (this->IsPeriodItem() == false)
	{
		return false;
	}

	return (this->m_PeriodItemOption & 2) == 2;
}

void CItem::SetPeriodItem()
{
	this->m_PeriodItemOption = 1;
}

void CItem::SetPeriodItemExpire()
{
	this->m_PeriodItemOption |= 2;
	this->m_Durability = 0.0;
}

int CItem::SimpleDurabilityDown(int iDecValue)
{
	if(this->IsPeriodItem() == TRUE)
	{
		return 0;
	}

	if(g_ConfigRead.data.common.joinmuDurabilityDownDisable == true)
	{
		return 0;
	}

	this->m_Durability -= 1.0f ;

	if ( this->m_Durability < 0 )
	{
		this->m_Durability = 0.0f;
		return 0;
	}

	if ( this->CheckDurabilityState() != 0 )
	{
		return 2;
	}

	return this->m_Durability;
}

int CItem::DurabilityDown(int dur, int aIndex)
{
	if ( this->m_Durability <= 0 )
	{
		return 0;
	}

	if ( this->IsPeriodItem() == TRUE )
	{
		return 0;
	}

	// dump CItem::DurabilityDown 1406BA9B7: Common.ini IsDisableDurabilityDec leaves the wizard rings (13,20) / (13,107) wearing out
	if(g_ConfigRead.data.common.joinmuDurabilityDownDisable == true && this->m_Type != ITEMGET(13,20) && this->m_Type != ITEMGET(13,107))
	{
		return 0;
	}

	// 1406BA9DC: Common.ini DisableDurDownTransfRing, no durability loss of the transformation rings (ItemKindB 32)
	if(g_ConfigRead.data.common.DisableDurDownTransfRing == true && GetItemKindB(this->m_Type) == ITEM_KIND_B_EVENT_CHANGE_RING)
	{
		return 0;
	}

	this->m_DurabilitySmall += dur;

	int iBaseDurSmall = 564;

	if (gObj[aIndex].Class == CLASS_RAGEFIGHTER)
	{
		if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur2_Monk > 0.0)
		{
			iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur2_Monk;
		}
	}

	else if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur2 > 0.0)
	{
		iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur2;
	}
	
	if ( this->m_DurabilitySmall > iBaseDurSmall )
	{
		this->m_DurabilitySmall = 0;
		this->m_Durability -= 1.0f;

		if ( this ->m_Durability < 0.0f )
		{
			this->m_Durability = 0;
		}

		if ( this->CheckDurabilityState() != FALSE )
		{
			return 2;
		}
		return 1;
	}
	
	return this->m_Durability;
}





int CItem::NormalWeaponDurabilityDown(int defense, int aIndex)
{
	if ( this->m_Durability <= 0 )
	{
		return 0;
	}

	if ( this->IsPeriodItem() == TRUE )
	{
		return 0;
	}

	if(g_ConfigRead.data.common.joinmuDurabilityDownDisable == true)
	{
		return 0;
	}

	int damagemin = this->m_DamageMinOrigin;
	int plusdamage = 0;
	this->PlusSpecial(&plusdamage, 80);

	if ( damagemin == 0 )
	{
		g_Log.Add("MinDamage is 0!");
		return 0;
	}

	int div = damagemin + damagemin/2 + plusdamage;

	if ( div == 0 )
	{
		return 0;
	}

	int DecreaseDur = (defense*2)/div;

	DecreaseDur -= DecreaseDur*(int)this->m_ImproveDurabilityRate / 100; //season4 add-on

	if(DecreaseDur < 0)
	{
		DecreaseDur = 0;
	}

	this->m_DurabilitySmall += DecreaseDur;

	int iBaseDurSmall = 846;

	if (gObj[aIndex].Class == CLASS_RAGEFIGHTER)
	{
		if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk > 0.0)
		{
			iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk;
		}
	}

	else if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1 > 0.0)
	{
		iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1;
	}

	if ( this->m_DurabilitySmall > iBaseDurSmall )
	{
		this->m_DurabilitySmall = 0;
		this->m_Durability -= 1.0f;

		if ( this->m_Durability < 0.0f )
		{
			this->m_Durability = 0;
		}

		if ( this->CheckDurabilityState() != 0 )
		{
			return 2;
		}
		
		return 1;
		
	}
	return 0;
}


int CItem::BowWeaponDurabilityDown(int defense, int aIndex)
{
	if ( this->m_Durability <= 0 )
	{
		return 0;
	}

	if ( this->IsPeriodItem() == TRUE )
	{
		return 0;
	}

	if(g_ConfigRead.data.common.joinmuDurabilityDownDisable == true)
	{
		return 0;
	}

	int damagemin = this->m_DamageMinOrigin;
	int plusdamage = 0;
	this->PlusSpecial(&plusdamage, 80);
	
	int div = damagemin + damagemin/2 + plusdamage;

	if ( div == 0 )
	{
		return 0;
	}

	int DecreaseDur = (defense*2)/div;

	DecreaseDur -= DecreaseDur*(int)this->m_ImproveDurabilityRate / 100; //season4 add-on

	if(DecreaseDur < 0)
	{
		DecreaseDur = 0;
	}

	this->m_DurabilitySmall += DecreaseDur;

	int iBaseDurSmall = 1170;

	if (gObj[aIndex].Class == CLASS_RAGEFIGHTER)
	{
		if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk > 0.0)
		{
			iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk;
		}
	}

	else if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1 > 0.0)
	{
		iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1;
	}

	if ( this->m_DurabilitySmall > iBaseDurSmall )
	{
		this->m_DurabilitySmall = 0;
		this->m_Durability -= 1.0f;

		if ( this->m_Durability < 0.0f )
		{
			this->m_Durability = 0;
		}
		
		if ( this->CheckDurabilityState() != 0 )
		{
			return 2;
		}
		
		return 1;
		
	}
	return 0;
}

int CItem::StaffWeaponDurabilityDown(int defence, int aIndex)
{
	if ( this->m_Durability <= 0 )
	{
		return 0;
	}

	if ( this->IsPeriodItem() == TRUE )
	{
		return 0;
	}

	if(g_ConfigRead.data.common.joinmuDurabilityDownDisable == true)
	{
		return 0;
	}

	int magic = this->m_Magic/2 + this->m_Level*2;
	int plusmagic = 0;
	this->PlusSpecial(&plusmagic, 81);
	int div = magic + magic/3 + plusmagic;

	if ( div == 0 )
	{
		return 0;
	}

	int DecreaseDur = defence/div;

	DecreaseDur -= DecreaseDur*(int)this->m_ImproveDurabilityRate / 100; //season4 add-on

	if(DecreaseDur < 0)
	{
		DecreaseDur = 0;
	}

	this->m_DurabilitySmall += DecreaseDur;

	int iBaseDurSmall = 1575;

	if (gObj[aIndex].Class == CLASS_RAGEFIGHTER)
	{
		if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk > 0.0)
		{
			iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk;
		}
	}

	else if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1 > 0.0)
	{
		iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1;
	}

	if ( this->m_DurabilitySmall > iBaseDurSmall )
	{
		this->m_DurabilitySmall = 0;
		this->m_Durability -= 1.0f;

		if ( this->m_Durability < 0.0f )
		{
			this->m_Durability = 0;
		}
		
		if ( this->CheckDurabilityState() != 0 )
		{
			return 2;
		}
		return 1;
		
	}
	return 0;
}

int CItem::LuckyItemArmorDurabilityDown(int damagemin, int aIndex)
{
	if (this->m_Durability <= 0.0f)
	{
		return 0;
	}

	if (this->m_Type == -1)
	{
		return 0;
	}

	if (this->m_DefenseOrigin == 0)
	{
		g_Log.Add("Defense is 0!");
		return 0;
	}

	// S22 IGC.GameServer_R_dump.exe sub_1406BAEC0 (1406BAF2F): one step per hit (inc word +0x30), damagemin is not used;
	// sub_140503F60 = GetLuckyItemDurabilityTime (Common.ini LuckyItemDurabilityTime)
	this->m_DurabilitySmall++;

	if (this->m_DurabilitySmall < g_LuckyItemManager.GetLuckyItemDurabilityTime())
	{
		return 0;
	}

	this->m_DurabilitySmall = 0;
	this->m_Durability -= 1.0;

	if (this->m_Durability < 0.0)
	{
		this->m_Durability = 0;
	}

	g_Log.Add("[LuckyItem] Durability Down [%s][%s] [%d][%s] Serial:[%I64d] Dur:[%d/%d]",
		gObj[aIndex].AccountID, gObj[aIndex].Name, this->m_Type,
		this->GetName(), this->m_Number, (int)this->m_Durability, (int)this->m_BaseDurability);

	if (CheckDurabilityState())
	{
		g_LuckyItemManager.GDReqLuckyItemDelete(this->m_Type, this->m_Number, aIndex);
		return 2;
	}
	else
	{
		return 1;
	}

}

int CItem::ArmorDurabilityDown(int damagemin, int aIndex)
{
	if ( this->m_Durability <= 0 )
	{
		return 0;
	}	
	
	if ( this->m_Type == -1 )
	{
		return 0;
	}

	if(g_ConfigRead.data.common.joinmuDurabilityDownDisable == true)
	{
		return 0;
	}

	if (g_LuckyItemManager.IsLuckyItemEquipment(this->m_Type))
	{
		return this->m_Durability;
	}

	if ( this->IsPeriodItem() == TRUE )
	{
		return 0;
	}

	int def = this->m_DefenseOrigin;
	int plusdef = 0;
	int DecreaseDur;

	if ( def == 0 )
	{
		g_Log.Add("def = 0!");
		return 0;
	}

	if ( this->m_Type >= ITEMGET(6,0) && this->m_Type < ITEMGET(7,0) )
	{
		this->PlusSpecial(&plusdef, 82);
		DecreaseDur = damagemin/(def * 5+ plusdef);
	}
	else if ( this->m_RequireClass[0] != 0 )	// Dark Wize
	{
		this->PlusSpecial(&plusdef, 83);
		DecreaseDur = damagemin/(def * 3 + plusdef);
	}
	else if ( this->m_RequireClass[1] != 0 )	// Dark Knight
	{
		this->PlusSpecial(&plusdef, 83);
		DecreaseDur = damagemin/(def * 3 + plusdef);
	}
	else if ( this->m_RequireClass[2] != 0 )	// Elf
	{
		this->PlusSpecial(&plusdef, 83);
		DecreaseDur = damagemin/(def * 2 + plusdef);
	}
	else if ( this->m_RequireClass[3] != 0 )	// MAgic Gladiator ( aka Magunsa )
	{
		this->PlusSpecial(&plusdef, 83);
		DecreaseDur = damagemin/(def * 7 + plusdef);
	}
	else if ( this->m_RequireClass[4] != 0 )	// Dark Lord
	{
		this->PlusSpecial(&plusdef, 83);
		DecreaseDur = damagemin/(def * 6 + plusdef);
	}
	else if ( this->m_RequireClass[5] != 0 )	// Summoner
	{
		this->PlusSpecial(&plusdef, 83);
		DecreaseDur = damagemin/(def * 3 + plusdef);
	}
	else if ( this->m_RequireClass[6] != 0 )	// RF
	{
		this->PlusSpecial(&plusdef, 83);
		DecreaseDur = damagemin/(def * 3 + plusdef);
	}

	if(DecreaseDur < 0)
	{
		DecreaseDur = 0;
	}

	this->m_DurabilitySmall += DecreaseDur;

	int iBaseDurSmall = 69;

	if (gObj[aIndex].Class == CLASS_RAGEFIGHTER)
	{
		if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk > 0.0)
		{
			iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1_Monk;
		}
	}

	else if (gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1 > 0.0)
	{
		iBaseDurSmall += gObj[aIndex].m_PlayerData->m_MPSkillOpt.iMpsDownDur1;
	}

	if ( this->m_DurabilitySmall > iBaseDurSmall )
	{
		this->m_DurabilitySmall = 0;
		this->m_Durability -= 1.0f;

		if ( this->m_Durability < 0.0f )
		{
			this->m_Durability = 0;
		}
		
		if ( this->CheckDurabilityState() != 0 )
		{
			return 2;
		}
		
		return 1;
		
	}
	return 0;
}



BOOL CItem::CheckDurabilityState()
{
	if ( this->m_Durability == 0.0f )
	{
		if ( this->m_CurrentDurabilityState != 1.0f )
		{
			this->m_CurrentDurabilityState = 1.0f;
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2, this->m_Option3, this->m_NewOption,
				this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
			return true;
		}
	}
	else if ( this->m_Durability < this->m_DurabilityState[2] )
	{
		if ( this->m_CurrentDurabilityState != 0.5f )
		{
			this->m_CurrentDurabilityState = 0.5f;
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2, this->m_Option3, this->m_NewOption,
				this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
			return true;
		}
	}
	else if ( this->m_Durability < this->m_DurabilityState[1] )
	{
		if ( this->m_CurrentDurabilityState != 0.3f )
		{
			this->m_CurrentDurabilityState = 0.3f;
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2, this->m_Option3, this->m_NewOption,
				this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
			return true;
		}
	}
	else if ( this->m_Durability < this->m_DurabilityState[0] )
	{
		if ( this->m_CurrentDurabilityState != 0.2f )
		{
			this->m_CurrentDurabilityState = 0.2f;
			this->Convert(this->m_Type, this->m_Option1, this->m_Option2, this->m_Option3, this->m_NewOption,
				this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
			return true;
		}
	}
	else if ( this->m_CurrentDurabilityState != 0.0f )
	{
		this->m_CurrentDurabilityState = 0;
		this->Convert(this->m_Type, this->m_Option1, this->m_Option2, this->m_Option3, this->m_NewOption,
			this->m_SetOption, this->m_ItemOptionEx, 0, -1, 0, CURRENT_DB_VERSION);
		return true;
	}

	return false;
}

bool CItem::IsMuunItemPeriodExpire()
{
	return (this->m_BonusSocketOption & 0x10) != false;
}

void CItem::SetMuunItemPeriodExpire()
{
	this->m_BonusSocketOption |= 0x10;
}

void CItem::SetMuunItemPeriodReset()
{
	this->m_BonusSocketOption &= 0xF;
}

int CItem::GetMuunItemRank()
{
	return this->m_BonusSocketOption & 0xF;
}

//-----------------------------------------------------------
// End of CItem class
//-----------------------------------------------------------

void BufferItemtoConvert3(unsigned char* buf, int& type, BYTE& level, BYTE& op1, BYTE& op2, BYTE& op3, BYTE& dur)
{
	type = buf[0] + ((buf[3]&0x80)*2)+((buf[5]&0xF0)<<5)+DBI_GET_TYPE_BIT13(buf[5]);	// main 0x0082688A: groups 16 and up
	level = (buf[1]>>3) & 15;
	op1 = (buf[1]>>7) & 1;
	op2 = (buf[1]>>2) & 1;
	op3 = (buf[1] & 3 );
	dur = buf[2];
	op3 |= (buf[3] & 0x40) >> 4;
}

void ItemByteConvert(unsigned char* buf, CItem item)
{
	int n=0;

	memset(buf, 0, MAX_ITEM_INFO);
	buf[n] = item.m_Type & 0xFF;
	n++;
	buf[n] = 0;
	buf[n] |= item.m_Level * 8;
	buf[n] |= item.m_Option1 * 128;
	buf[n] |= item.m_Option2 * 4;
	buf[n] |= item.m_Option3 & 3;
	n++;
	buf[n] = item.m_Durability;
	n++;
	buf[n] = 0;
	buf[n] |= ((item.m_Type & 0x100) >> 1);

	if ( item.m_Option3 > 3 )
	{
		buf[n] |= 0x40; // item +16 option
	}

	buf[n] |= item.m_NewOption;
	n++;
	buf[n] = item.m_SetOption;
 	n++;
	buf[n] |= (item.m_Type & 0x1E00 ) >> 5;
	buf[n] |= (item.m_Type >> 13) & 0x01;

	BYTE btItemEffectFor380 = 0;
	btItemEffectFor380 = (item.m_ItemOptionEx & 0x80 ) >> 4;
	buf[n] |= btItemEffectFor380;
	buf[n] |= 2 * item.m_PeriodItemOption;
	n++;
	buf[n] = item.m_JewelOfHarmonyOption;

	if (g_SocketOptionSystem.IsSocketItem(&item) == true)
	{
		buf[n] = item.m_BonusSocketOption;
	}

	if (g_WingGradedOption.IsGradedWing(item.m_Type) == true)	// dump 1406BB4B0: ItemKindB 76 / 106
	{
		buf[n] = item.m_BonusSocketOption;
	}

	// dump 1406BB4B0: the pentagram (1405BC4E0), errtel (1405BC5D0, the mastery errtels included) and mithril (1405BC700) wrappers,
	// each for a valid item that is not an expired period item
	if (item.IsItem() == TRUE && item.IsPeriodItemExpire() == FALSE && (g_PentagramSystem.IsKindPentagram(item.m_Type) == true ||
		g_PentagramSystem.IsErrtel(item.m_Type) == true || g_PentagramSystem.IsMithril(item.m_Type) == true))
		buf[n] = item.m_BonusSocketOption;
	if (g_CMuunSystem.IsMuunItem(&item) == 1)
		buf[n] = item.m_BonusSocketOption;
	if (g_CMuunSystem.IsStoneofEvolution(&item) == 1)
		buf[n] = 0;
	if (g_ArtifactSystem.IsArtifactItem(item.m_Type) == true)
		buf[n] = item.m_BonusSocketOption;
	n++;
	buf[n] = item.m_SocketOption[0];
	n++;
	buf[n] = item.m_SocketOption[1];
	n++;
	buf[n] = item.m_SocketOption[2];
	n++;
	buf[n] = item.m_SocketOption[3];
	n++;
	buf[n] = item.m_SocketOption[4];
	n++;
	buf[n] = item.m_ExtOption[0];
	n++;
	buf[n] = item.m_ExtOption[1];
	n++;
	buf[n] = item.m_ExtOption[2];
}

void ItemByteConvert(unsigned char* buf, int type, BYTE Option1, BYTE Option2, BYTE Option3, BYTE level, BYTE dur, BYTE Noption, BYTE SetOption, BYTE JewelOfHarmonyOption, BYTE ItemEffectEx, BYTE *SocketOption, BYTE SocketBonusOption, BYTE PeriodItemOption)
{
	memset(buf, 0, MAX_ITEM_INFO);
	int n = 0;

	buf[n] = type & 0xFF;
	n++;
	buf[n] = 0;
	buf[n] |= level * 8;
	buf[n] |= Option1 * 128;
	buf[n] |= Option2 * 4;
	buf[n] |= Option3 & 3;
	n++;
	buf[n] = dur;
	n++;
	buf[n] = 0;
	buf[n] |= ((type& 0x100) >> 1);

	if ( Option3 > 3 )
	{
		buf[n] |= 0x40;
	}

	buf[n] |= Noption;
	n++;
	buf[n] = SetOption;
	n++;
	buf[n] |= (type & 0x1E00 ) >> 5;
	buf[n] |= (type >> 13) & 0x01;

	BYTE btItemEffectFor380 = 0;
	btItemEffectFor380 = (ItemEffectEx  & 0x80 ) >> 4;
	buf[n] |= btItemEffectFor380;
	buf[n] |= 2 * PeriodItemOption;
	n++;
	buf[n] = JewelOfHarmonyOption;

	if(SocketOption)
	{
		buf[n] = SocketBonusOption;
		n++;
		buf[n] = SocketOption[0];
		n++;
		buf[n] = SocketOption[1];
		n++;
		buf[n] = SocketOption[2];
		n++;
		buf[n] = SocketOption[3];
		n++;
		buf[n] = SocketOption[4];
	}
	else
	{
		n++;
		buf[n] = -1;
		n++;
		buf[n] = -1;
		n++;
		buf[n] = -1;
		n++;
		buf[n] = -1;
		n++;
		buf[n] = -1;
	}
	// S22: CItem::m_ExtOption (not carried by this overload)
	buf[12] = 0xFF;
	buf[13] = 0xFF;
	buf[14] = 0xFF;
}

// One 32 byte DataServer item into a CItem (same decoding as DbItemSetInByte). False when empty or unknown.
// S22 IGC.GameServer_R_dump.exe sub_14065A8E0 (Cancel Item Sale, lpObj NULL) / sub_1406597C0 (CLimitedUseCommand::GiveItems, with the
// owner for the 380 log): the same decoding, with the event ticket level reset, the old jewel bundles as stacked jewels and the
// durability normalizations of both
bool DbItemByteToItem(LPBYTE lpDbItem, CItem * lpItem, OBJECTSTRUCT * lpObj)
{
	lpItem->Clear();

	if (lpDbItem[0] == 0xFF && (lpDbItem[DBI_NOPTION_DATA] & 0x80) == 0x80 && (lpDbItem[DBI_OPTION380_DATA] & 0xF0) == 0xF0)
	{
		return false;
	}

	int itype = lpDbItem[0];
	itype |= (lpDbItem[DBI_OPTION380_DATA] & 0xF0) * 32;
	itype |= DBI_GET_TYPE_BIT13(lpDbItem[DBI_OPTION380_DATA]);
	itype |= (lpDbItem[DBI_NOPTION_DATA] & 0x80) * 2;

	if (IsItem(itype) == false)
	{
		return false;
	}

	// dump 140659884..1406598BF: Devil's Eye / Key (14,17 / 14,18) and 13,49 / 13,50 without durability, and 14,19 with 255, are not items
	if ((itype == ITEMGET(14,17) || itype == ITEMGET(14,18) || itype == ITEMGET(13,49) || itype == ITEMGET(13,50)) && lpDbItem[DBI_DUR] == 0)
	{
		return false;
	}

	if (itype == ITEMGET(14,19) && lpDbItem[DBI_DUR] == 0xFF)
	{
		return false;
	}

	CItem item;

	item.m_Level = DBI_GET_LEVEL(lpDbItem[DBI_OPTION_DATA]);

	if (itype != ITEMGET(14,11) && item.m_Level > 15)
	{
		item.m_Level = 0;
	}

	BYTE OptionData = lpDbItem[DBI_OPTION_DATA];
	item.m_Option1 = DBI_GET_SKILL(OptionData);
	item.m_Option2 = DBI_GET_LUCK(OptionData);
	item.m_Option3 = DBI_GET_OPTION(OptionData);
	item.m_Option3 |= DBI_GET_OPTION16(lpDbItem[DBI_NOPTION_DATA]) >> 4;
	item.m_Durability = lpDbItem[DBI_DUR];
	item.m_JewelOfHarmonyOption = lpDbItem[DBI_JOH_DATA];
	item.m_ItemOptionEx = DBI_GET_380OPTION(lpDbItem[DBI_OPTION380_DATA]);

	if (item.m_ItemOptionEx)
	{
		item.m_Type = itype;

		if (g_kItemSystemFor380.Is380Item(&item) == false)
		{
			item.m_ItemOptionEx = 0;

			if (lpObj != NULL)	// dump 14065996B
			{
				g_Log.Add("[380Item][%s][%s] Invalid 380 Item Option in Inventory ", lpObj->AccountID, lpObj->Name);
			}
			else
			{
				g_Log.Add("[380Item] Invalid 380 Item Option in Cancel Item Sale");	// dump 14065A8E0
			}
		}
	}

	BYTE SocketOption[5];
	BYTE SocketOptionIndex = 0;
	memset(SocketOption, 0xFF, sizeof(SocketOption));

	// dump 140659983..140659A78: socket, pentagram, errtel, KindB 76 / 79, artifact, core wing and wing core items take the five socket
	// bytes and the bonus (harmony byte) as stored; mithril no sockets and the bonus; any other item its bytes with 0 as empty (0xFF)
	// and bonus 0
	if (g_SocketOptionSystem.IsEnableSocketItem(itype) == true || g_PentagramSystem.IsKindPentagram(itype) == true || g_PentagramSystem.IsErrtel(itype) == true ||
		GetItemKindB(itype) == ITEM_KIND_B_WING_2_5 || GetItemKindB(itype) == 79 || g_ArtifactSystem.IsArtifactItem(itype) == true ||
		g_WingCoreSystem.IsCoreWing(itype) == true || g_WingCoreSystem.IsWingCoreItem(itype) == true)
	{
		memcpy(SocketOption, &lpDbItem[DBI_SOCKET_1], sizeof(SocketOption));
		SocketOptionIndex = lpDbItem[DBI_JOH_DATA];
	}
	else if (g_PentagramSystem.IsMithril(itype) == true)
	{
		SocketOptionIndex = lpDbItem[DBI_JOH_DATA];
	}
	else
	{
		for (int i = 0; i < 5; i++)
		{
			SocketOption[i] = (lpDbItem[DBI_SOCKET_1 + i] == 0) ? 0xFF : lpDbItem[DBI_SOCKET_1 + i];
		}
	}

	// dump 140659A97..140659AC3 / 14065AC13: the event tickets (13,16..18 / 13,49..51 / 14,17..19) are loaded without level
	if ((itype >= ITEMGET(13,16) && itype <= ITEMGET(13,18)) || (itype >= ITEMGET(13,49) && itype <= ITEMGET(13,51)) || (itype >= ITEMGET(14,17) && itype <= ITEMGET(14,19)))
	{
		item.m_Level = 0;
	}

	// dump 140659AC7..140659B85 / 14065AC3D: the old jewel bundles are loaded as stacked jewels, durability (level + 1) * 10, level 0
	int iBundleJewel = -1;

	switch (itype)
	{
		case ITEMGET(12,30):	iBundleJewel = ITEMGET(14,13);	break;
		case ITEMGET(12,31):	iBundleJewel = ITEMGET(14,14);	break;
		case ITEMGET(12,136):	iBundleJewel = ITEMGET(14,16);	break;
		case ITEMGET(12,137):	iBundleJewel = ITEMGET(14,22);	break;
		case ITEMGET(12,138):	iBundleJewel = ITEMGET(14,31);	break;
		case ITEMGET(12,139):	iBundleJewel = ITEMGET(14,41);	break;
		case ITEMGET(12,140):	iBundleJewel = ITEMGET(14,42);	break;
		case ITEMGET(12,141):	iBundleJewel = ITEMGET(12,15);	break;
		case ITEMGET(12,142):	iBundleJewel = ITEMGET(14,43);	break;
		case ITEMGET(12,143):	iBundleJewel = ITEMGET(14,44);	break;
	}

	if (iBundleJewel != -1)
	{
		item.m_Durability = (float)(item.m_Level * 10.0 + 10.0);
		item.m_Level = 0;
		itype = iBundleJewel;
	}

	// dump 140659B89..140659BB2 / 14065AD03: common jewels (KindB 56) and refine stones (59) with durability 0 count as one
	if ((GetItemKindB(itype) == ITEM_KIND_B_COMMON_JEWEL || GetItemKindB(itype) == ITEM_KIND_B_JEWELOFHARMONY_REFINE_STONE) && item.m_Durability == 0.0f)
	{
		item.m_Durability = 1.0f;
	}

	// dump 140659BBB: the divine spirits (types 3..6) always have their skill; the Cancel Item Sale copy (14065A8E0) does not do it
	int iSpiritType = gObjGetSpiritPetType(itype);

	if (lpObj != NULL && iSpiritType >= SPIRIT_PET_FIRE_DIVINE_SPIRIT && iSpiritType <= SPIRIT_PET_BOUND_FIRE_DIVINE_SPIRIT)
	{
		item.m_Option1 = 1;
	}

	item.m_PeriodItemOption = (lpDbItem[DBI_OPTION380_DATA] & 6) >> 1;
	item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, DBI_GET_NOPTION(lpDbItem[DBI_NOPTION_DATA]), lpDbItem[DBI_SOPTION_DATA], item.m_ItemOptionEx, SocketOption, SocketOptionIndex, item.m_PeriodItemOption, CURRENT_DB_VERSION);

	for (int iExt = 0; iExt < MAX_ITEM_EXTOPTION; iExt++)
	{
		item.m_ExtOption[iExt] = lpDbItem[DBI_EXTOPTION_1 + iExt];
	}

	// dump 140659C3D..140659D4F / 14065AD9A..14065AE6B: potions and other stacked items with durability 0 count as one; any other item
	// of level 3 (except 13,10 / 14,29 / 14,21) is limited to its base durability. 1406597C0 also limits the stacked items of 14,35..37 /
	// 14,46..50 / 14,63..64 / 13,51 that way and gives 13,70 with durability 1 its base durability; 14065A8E0 does neither
	if (itype != ITEMGET(14,7))
	{
		bool bOneWhenEmpty = false;
		bool bLevel3Limit = true;

		if ((itype >= ITEMGET(14,0) && itype <= ITEMGET(14,8)) || (itype >= ITEMGET(14,38) && itype <= ITEMGET(14,40)) || itype == ITEMGET(14,70) || itype == ITEMGET(14,71) ||
			(itype >= ITEMGET(14,78) && itype <= ITEMGET(14,82)))
		{
			bOneWhenEmpty = true;
		}
		else if (itype == ITEMGET(14,63) || itype == ITEMGET(14,64) || (itype >= ITEMGET(14,46) && itype <= ITEMGET(14,50)) ||
			(itype >= ITEMGET(14,35) && itype <= ITEMGET(14,37)) || itype == ITEMGET(13,51))
		{
			bOneWhenEmpty = true;
			bLevel3Limit = (lpObj != NULL);
		}
		else if (itype == ITEMGET(13,10) || itype == ITEMGET(14,29) || itype == ITEMGET(14,21))
		{
			bLevel3Limit = false;
		}

		if (bOneWhenEmpty == true && item.m_Durability == 0.0f)
		{
			item.m_Durability = 1.0f;
		}

		if (lpObj != NULL && itype == ITEMGET(13,70) && item.m_Durability == 1.0f)
		{
			item.m_Durability = item.m_BaseDurability;
			bLevel3Limit = false;
		}

		if (bLevel3Limit == true && item.m_Level == 3 && item.m_Durability > item.m_BaseDurability)
		{
			item.m_Durability = item.m_BaseDurability;
		}
	}

	int iMaxOverlap = IsOverlapItem(item.m_Type);	// dump 140659D58 / 14065AE8B

	if (iMaxOverlap != 0 && item.m_Durability > iMaxOverlap)
	{
		item.m_Durability = iMaxOverlap;
	}

	DWORD hidword = MAKE_NUMBERDW(MAKE_NUMBERW(lpDbItem[DBI_SERIAL1], lpDbItem[DBI_SERIAL2]), MAKE_NUMBERW(lpDbItem[DBI_SERIAL3], lpDbItem[DBI_SERIAL4]));
	DWORD lodword = MAKE_NUMBERDW(MAKE_NUMBERW(lpDbItem[DBI_SERIAL5], lpDbItem[DBI_SERIAL6]), MAKE_NUMBERW(lpDbItem[DBI_SERIAL7], lpDbItem[DBI_SERIAL8]));
	item.m_Number = MAKEQWORD(hidword, lodword);

	*lpItem = item;
	return true;
}

void ItemByteConvert32(LPBYTE buf, CItem * const item , int maxitem)
{
	int n=0;
	int count=0;
	DWORD hidword, lodword;

	for (int index=0; index < maxitem ;index++)
	{
		if ( item[index].m_Type == ITEMGET(13,19) )
		{
			if ( CHECK_LIMIT(item[index].m_Level, 3) != FALSE )
			{
				buf[n+0]=-1;
				buf[n+1]=-1;
				buf[n+2]=-1;
				buf[n+3]=-1;
				buf[n+4]=-1;
				buf[n+5]=-1;
				buf[n+6]=-1;
				buf[n+7]=-1;
				buf[n+8]=-1;
				buf[n+9]=-1;
				buf[n+10]=-1;
				buf[n+11]=-1;
				buf[n+12]=-1;
				buf[n+13]=-1;
				buf[n+14]=-1;
				buf[n+15]=-1;
				buf[n+16]=-1;
				buf[n+17]=-1;
				buf[n+18]=-1;
				buf[n+19]=-1;
				buf[n+20]=-1;
				buf[n+21]=-1;
				buf[n+22]=-1;
				buf[n+23]=-1;
				buf[n+24]=-1;
				buf[n+25]=-1;
				buf[n+26]=-1;
				buf[n+27]=-1;
				buf[n+28]=-1;
				buf[n+29]=-1;
				buf[n+30]=-1;
				buf[n+31]=-1;
				n+=32;

				continue;
			}
		}

		if ( item[index].m_Type < ITEMGET(0,0) )
		{
			buf[n+0]=-1;
			buf[n+1]=-1;
			buf[n+2]=-1;
			buf[n+3]=-1;
			buf[n+4]=-1;
			buf[n+5]=-1;
			buf[n+6]=-1;
			buf[n+7]=-1;
			buf[n+8]=-1;
			buf[n+9]=-1;
			buf[n+10]=-1;
			buf[n+11]=-1;
			buf[n+12]=-1;
			buf[n+13]=-1;
			buf[n+14]=-1;
			buf[n+15]=-1;
			buf[n+16]=-1;
			buf[n+17]=-1;
			buf[n+18]=-1;
			buf[n+19]=-1;
			buf[n+20]=-1;
			buf[n+21]=-1;
			buf[n+22]=-1;
			buf[n+23]=-1;
			buf[n+24]=-1;
			buf[n+25]=-1;
			buf[n+26]=-1;
			buf[n+27]=-1;
			buf[n+28]=-1;
			buf[n+29]=-1;
			buf[n+30]=-1;
			buf[n+31]=-1;
			n+=32;
		}
		else
		{
			memset(buf+n, 0, 32);

			buf[n] = (BYTE)item[index].m_Type % 256;
			n++;
			buf[n]=0;
			buf[n] |= item[index].m_Level * 8;
			buf[n] |= item[index].m_Option1 * 128;
			buf[n] |= item[index].m_Option2 * 4;
			buf[n] |= item[index].m_Option3 & 3;
			n++;
			buf[n] = item[index].m_Durability;
			n++;
			hidword = HIDWORD(item[index].m_Number);
			lodword = LODWORD(item[index].m_Number);
			buf[n] = SET_NUMBERH(SET_NUMBERHW(hidword));
			n++;
			buf[n] = SET_NUMBERL(SET_NUMBERHW(hidword));
			n++;
			buf[n] = SET_NUMBERH(SET_NUMBERLW(hidword));
			n++;
			buf[n] = SET_NUMBERL(SET_NUMBERLW(hidword));
			n++;
			buf[n] = 0;
			BYTE btItemType=0;
			btItemType |= (item[index].m_Type & 0x1E00 ) >> 5;
			btItemType |= (item[index].m_Type >> 13) & 0x01; // S22: DBI_GET_TYPE_BIT13
			buf[n] |= ((item[index].m_Type & 0x100) >> 1);

			if ( item[index].m_Option3 > 3 )
			{
				buf[n] |= 0x40; // item +16 option
			}

			buf[n] |= item[index].m_NewOption;
			n++;
			buf[n] = item[index].m_SetOption;
			n++;
			buf[n] = 0;
			buf[n] |= btItemType;
			BYTE btItemEffectFor380 = 0;
			btItemEffectFor380 = (item[index].m_ItemOptionEx & 0x80 ) >> 4;
			buf[n] |= btItemEffectFor380;
			buf[n] |= 2 * item[index].m_PeriodItemOption;
			n++;
			
			if ( item[index].m_JewelOfHarmonyOption == 0xFF )
				item[index].m_JewelOfHarmonyOption = 0;

			buf[n] = item[index].m_JewelOfHarmonyOption;

			if (g_SocketOptionSystem.IsSocketItem(&item[index]) == true)
				buf[n] = item[index].m_BonusSocketOption;

			// S22 IGC.GameServer_R_dump.exe sub_1406BB750 (1406BB995..1406BBA41): the byte keeps m_BonusSocketOption for the
			// pentagrams (KindA 25 / KindB 43, 1405BC4E0), the errtels (12,505..508 and the jewel option table, 1405BC5D0), the
			// mithril (1405BC700), the muuns (the whole byte, not only the rank nibble), KindB 76 / 106 wings and the artifacts.
			// The three pentagram wrappers skip an item that is not valid or is an expired period item (1406BA8B0)
			if (item[index].IsItem() == TRUE && item[index].IsPeriodItemExpire() == FALSE &&
				(g_PentagramSystem.IsKindPentagram(item[index].m_Type) == true || g_PentagramSystem.IsErrtel(item[index].m_Type) == true ||
				g_PentagramSystem.IsMithril(item[index].m_Type) == true))
			{
				buf[n] = item[index].m_BonusSocketOption;
			}

			if (g_CMuunSystem.IsMuunItem(&item[index]) == true)
			{
				buf[n] = item[index].m_BonusSocketOption;
			}

			if (g_WingGradedOption.IsGradedWing(item[index].m_Type) == true)
			{
				buf[n] = item[index].m_BonusSocketOption;
			}

			if (g_ArtifactSystem.IsArtifactItem(item[index].m_Type) == true)
			{
				buf[n] = item[index].m_BonusSocketOption;
			}

			n++;
			buf[n] = item[index].m_SocketOption[0];
			n++;
			buf[n] = item[index].m_SocketOption[1];
			n++;
			buf[n] = item[index].m_SocketOption[2];
			n++;
			buf[n] = item[index].m_SocketOption[3];
			n++;
			buf[n] = item[index].m_SocketOption[4];
			n++;

			buf[n] = SET_NUMBERH(SET_NUMBERHW(lodword));
			n++;
			buf[n] = SET_NUMBERL(SET_NUMBERHW(lodword));
			n++;
			buf[n] = SET_NUMBERH(SET_NUMBERLW(lodword));
			n++;
			buf[n] = SET_NUMBERL(SET_NUMBERLW(lodword));
			n++;

			buf[n] = item[index].m_ExtOption[0]; // DBI_EXTOPTION_1
			n++;
			buf[n] = item[index].m_ExtOption[1]; // DBI_EXTOPTION_2
			n++;
			buf[n] = item[index].m_ExtOption[2]; // DBI_EXTOPTION_3
			n++;
			buf[n] = -1;
			n++;
			buf[n] = -1;
			n++;
			buf[n] = -1;
			n++;
			buf[n] = -1;
			n++;
			buf[n] = -1;
			n++;
			buf[n] = -1;
			n++;
			buf[n] = -1;
			n++;
			buf[n] = -1;
			n++;
			buf[n] = -1;
			n++;

			count++;
		}
	}

	//g_Log.AddC(1, __FILE__, __FUNCTION__, TColor::Yellow, "[DEBUG] count:%d", count);
}
	
// ItemAttribute Begin:9439368 END 9446B68 Array[512]


int ItemGetNumberMake(int type, int index)
{
	int make;

	if (type < 0 || index < 0 || type > (MAX_TYPE_ITEMS-1) || index > (MAX_SUBTYPE_ITEMS-1))
	{
		return -1;
	}

	make = type*MAX_SUBTYPE_ITEMS + index;

	if (ItemAttribute[make].Width < 1 ||  ItemAttribute[make].Height < 1)
	{
		return -1;
	}
	return make;
}

// S22 IGC.GameServer_R_dump.exe sub_1406BBBE0: rejects index > 0x2BFF (unsigned) with -1/-1, else Width/Height of ItemAttribute.
// Local fix: our ItemAttribute holds MAX_ITEMS (0x2E00) entries, so the upper bound is index >= MAX_ITEMS (the old "> MAX_ITEMS" read one entry past the array).
void ItemGetSize(int index, int & width, int & height)
{
	if(index < 0 || index >= MAX_ITEMS)
	{
		width = -1;
		height = -1;
		return;
	}

	width = ItemAttribute[index].Width;
	height = ItemAttribute[index].Height;
}

BOOL HasItemDurability(int index)
{
	if ( ItemAttribute[index].Durability == 0 && ItemAttribute[index].MagicDurability == 0)
	{
		return FALSE; 
	}
	
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406BBC50: ItemGetDurability
int ItemGetDurability(int index, int itemLevel, int ExcellentItem, int SetItem)
{
	 // the dump rejects index > 0x2BFF (last used section 21); "> MAX_ITEMS" let index == MAX_ITEMS read past ItemAttribute
	 if ( index < 0 || index >= MAX_ITEMS )
	 {
		 g_Log.AddC(TColor::Red,"BAD INDEX %d",index);
		 return 0;
	 }

	 if (index == ITEMGET(14, 21) && itemLevel == 3)	// Mark Lord
		 itemLevel = 0;

	 if (index == ITEMGET(14, 29))
		 return 1;

	 if (index == ITEMGET(14, 100)) //season 4.5 lucky coin add-on
		 return 1;

	 // dump ItemGetDurability: the mastery pentagrams (KindA 25 / KindB 43) keep the ItemList durability
	 if (g_PentagramSystem.IsKindPentagram(index) == true ||
		 (ItemAttribute[index].ItemKindA == ITEM_KIND_A_PENTAGRAM_MASTERY && ItemAttribute[index].ItemKindB == 43))
	 {
		 return ItemAttribute[index].Durability;
	 }

	 if (g_SocketOptionSystem.IsEnableSocketItem(index) == true)
	 {
		 // S22: the set / excellent bytes of the socket items keep the socket slot high bits
		 ExcellentItem &= 0xCF;
		 SetItem = 0;
	 }

	 // dump: no level durability for (12,144) / (12,146), the ItemKindB 51 / 71 / 72 items, (14,51) and (14,63)
	 if (index == ITEMGET(12, 144) || index == ITEMGET(12, 146) || ItemAttribute[index].ItemKindB == 51 || ItemAttribute[index].ItemKindB == 71 ||
		 ItemAttribute[index].ItemKindB == 72 || index == ITEMGET(14, 51) || index == ITEMGET(14, 63))
	 {
		 return 1;
	 }

	 int dur = 0;

	 if (itemLevel < 5)
	 {
		 dur = ItemAttribute[index].Durability + itemLevel;
	 }

	 else if (itemLevel >= 5)
	 {
		 if (itemLevel == 10)
		 {
			 dur = ItemAttribute[index].Durability + itemLevel * 2 - 3;
		 }
		 else if (itemLevel == 11)
		 {
			 dur = ItemAttribute[index].Durability + itemLevel * 2 - 1;
		 }
		 else if (itemLevel == 12)
		 {
			 dur = ItemAttribute[index].Durability + itemLevel * 2 + 2;
		 }
		 else if (itemLevel == 13)
		 {
			 dur = ItemAttribute[index].Durability + itemLevel * 2 + 6;
		 }
		 else if (itemLevel == 14)
		 {
			 dur = ItemAttribute[index].Durability + 39;
		 }
		 else if (itemLevel == 15)
		 {
			 dur = ItemAttribute[index].Durability + 47;
		 }
		 else
		 {
			 dur = ItemAttribute[index].Durability + itemLevel * 2 - 4;
		 }
	 }

	 if (index == ITEMGET(13, 51) || index == ITEMGET(14, 216) || index == ITEMGET(14, 244) || index == ITEMGET(14, 290))	// dump
	 {
		 dur = 1;
	 }

	 // dump: the set / excellent bonus is not for the angel / blessed archangel items, the wings (KindA 6) and the earrings
	 if (ItemAttribute[index].ItemCategory != ITEMTYPE_ANGEL && ItemAttribute[index].ItemCategory != ITEMTYPE_BLESSED_ARCHANGEL &&
		 ItemAttribute[index].ItemKindA != ITEM_KIND_A_WING && ItemAttribute[index].ItemKindA != ITEM_KIND_A_EARRING)
	 {
		 if (SetItem != 0)
			 dur += 20;
		 else if (ExcellentItem != 0) // Prevent duple if items
			 dur += 15;
	 }

	 if (dur > 255)
		 dur = 255;

	 return dur;
}


// ItemAttribute Begin:9439368 END 9446B68 Array[512]

float GetAllRepairItemRate(int index)
{
	return ItemAttribute[index].AllRepaireMoneyRate;
}

void CalRepairRate( int itemtype, int itemsubtype, LPITEM_ATTRIBUTE p)
{
	p->RepaireMoneyRate = (float)0.1;
	p->AllRepaireMoneyRate = (float)1.4;
}

// dump 1406A2E50 - ItemList.xml class columns / short names (CalcCharacter.ini prefixes)
const char* GetCharacterClassName(WORD wClass, bool bShortName)
{
	static const char* szShortName[MAX_TYPE_PLAYER] =
	{
		"DW", "DK", "ELF", "MG", "DL", "SU", "RF", "GL",
		"RW", "SLA", "GC", "LW", "LM", "IK", "AC", "CR"
	};

	static const char* szName[MAX_TYPE_PLAYER] =
	{
		"DarkWizard", "DarkKnight", "FairyElf", "MagicGladiator", "DarkLord", "Summoner", "RageFighter", "GrowLancer",
		"RuneWizard", "Slayer", "GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader"
	};

	if (bShortName)
	{
		return szShortName[wClass];
	}

	return szName[wClass];
}

BOOL OpenItemScript(char* FileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FileName);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", FileName, res.description());
		return FALSE;
	}

	memset(ItemAttribute, 0, sizeof(ItemAttribute));

	for (int n = 0; n<MAX_ITEMS; n++)
	{
		ItemAttribute[n].Level = -1;
		ItemAttribute[n].RepaireMoneyRate = 0;
		ItemAttribute[n].AllRepaireMoneyRate = 0;
	}
	
	int iItemCount = 0;

	pugi::xml_node main = file.child("ItemList");

	// dump 1406BBED0
	for(pugi::xml_node section = main.child("Section"); section; section = section.next_sibling())
	{
		int ItemType = section.attribute("Index").as_int();

		for(pugi::xml_node item = section.child("Item"); item; item = item.next_sibling())
		{
			int ItemIndex = item.attribute("Index").as_int();

			if((DWORD)ITEMGET(ItemType, ItemIndex) >= MAX_ITEMS)
			{
				g_Log.MsgBox("Error - wrong Item configuration (ItemType:%d ItemIndex:%d) in Section:%d", ItemType, ItemIndex, ItemType);
				return FALSE;
			}

			if ((DWORD)ItemType < MAX_TYPE_ITEMS)
			{
				if (g_MaxItemIndexOfEachItemType[ItemType] <= ItemIndex)
				{
					g_MaxItemIndexOfEachItemType[ItemType] = ItemIndex;
				}
			}

			LPITEM_ATTRIBUTE p = &ItemAttribute[ItemType*MAX_SUBTYPE_ITEMS + ItemIndex];

			p->ItemSlot = item.attribute("Slot").as_int();
			p->SkillType = item.attribute("SkillIndex").as_int();
			p->Width = item.attribute("Width").as_int();
			p->Height = item.attribute("Height").as_int();
			p->Serial = item.attribute("Serial").as_int();
			p->OptionFlag = item.attribute("Option").as_int();
			strcpy(p->Name, item.attribute("Name").as_string());

			if (ItemType >= 0 && ItemType <= 5)
			{
				p->Level = item.attribute("DropLevel").as_int();
				p->DamageMin = item.attribute("DamageMin").as_int();
				p->DamageMax = item.attribute("DamageMax").as_int();
				p->AttackSpeed = item.attribute("AttackSpeed").as_int();
				p->Durability = item.attribute("Durability").as_int();
				p->MagicDurability = item.attribute("MagicDurability").as_int();
				p->AttackRate = item.attribute("AttackRate").as_int();
				p->CombatPower = item.attribute("CombatPower").as_int();
				p->MagicPW = item.attribute("MagicPower").as_int();
				p->RequireLevel = item.attribute("ReqLevel").as_int();
				p->RequireStrength = item.attribute("ReqStrength").as_int();
				p->RequireDexterity = item.attribute("ReqDexterity").as_int();
				p->RequireEnergy = item.attribute("ReqEnergy").as_int();
				p->RequireVitality = item.attribute("ReqVitality").as_int();
				p->RequireLeadership = item.attribute("ReqCommand").as_int();
				p->TwoHand = item.attribute("TwoHand").as_int();

				p->Durability += p->MagicDurability;
			}

			if (ItemType >= 6 && ItemType <= 11)
			{
				p->Level = item.attribute("DropLevel").as_int();

				if (ItemType == 6)
				{
					p->Defense = item.attribute("Defense").as_int();
					p->ElementalDefense = item.attribute("ElementalDefense").as_int();
					p->SuccessfulBlocking = item.attribute("SuccessfulBlocking").as_int();
					p->MagicPW = item.attribute("MagicPower").as_int();
				}

				else if (ItemType >= 7 && ItemType <= 9)
				{
					p->Defense = item.attribute("Defense").as_int();
				}

				else if (ItemType == 10)
				{
					p->Defense = item.attribute("Defense").as_int();
					p->AttackSpeed = item.attribute("AttackSpeed").as_int();
				}

				else
				{
					p->Defense = item.attribute("Defense").as_int();
					p->WalkSpeed = item.attribute("WalkSpeed").as_int();
				}

				p->Durability = item.attribute("Durability").as_int();
				p->RequireLevel = item.attribute("ReqLevel").as_int();
				p->RequireStrength = item.attribute("ReqStrength").as_int();
				p->RequireDexterity = item.attribute("ReqDexterity").as_int();
				p->RequireEnergy = item.attribute("ReqEnergy").as_int();
				p->RequireVitality = item.attribute("ReqVitality").as_int();
				p->RequireLeadership = item.attribute("ReqCommand").as_int();
			}

			if (ItemType == 13 || ItemType == 16)
			{
				p->Level = item.attribute("DropLevel").as_int();
				p->RequireLevel = item.attribute("ReqLevel").as_int();
				p->Durability = item.attribute("Durability").as_int();
				p->Resistance[0] = item.attribute("IceRes").as_int();
				p->Resistance[1] = item.attribute("PoisonRes").as_int();
				p->Resistance[2] = item.attribute("LightRes").as_int();
				p->Resistance[3] = item.attribute("FireRes").as_int();
				p->Resistance[4] = item.attribute("EarthRes").as_int();
				p->Resistance[5] = item.attribute("WindRes").as_int();
				p->Resistance[6] = item.attribute("WaterRes").as_int();

				p->ResistanceType = -1;

				for (int n = 0; n<MAX_ITEM_SPECIAL_ATTRIBUTE - 1; n++)
				{
					if ((p->Resistance[n]) != 0)
					{
						p->ResistanceType = n;
					}
				}

				if (ItemType == 13 && ItemIndex >= 148 && ItemIndex <= 151)
				{
					p->Durability = 1;
				}
			}

			if (ItemType == 14)
			{
				p->Value = item.attribute("Money").as_int();
				p->Level = item.attribute("DropLevel").as_int();

				p->Durability = 1;

				p->ItemCategory = item.attribute("Type").as_int();
				p->Dump = item.attribute("Dump").as_int();
				p->Transaction = item.attribute("Transaction").as_int();
				p->PersonalStore = item.attribute("PersonalStore").as_int();
				p->StoreWarehouse = item.attribute("StoreWarehouse").as_int();
				p->SellToNPC = item.attribute("SellToNPC").as_int();
				p->ExpensiveItem = item.attribute("ExpensiveItem").as_int();
				p->Repair = item.attribute("Repair").as_int();
				p->ItemKindA = item.attribute("KindA").as_int();
				p->ItemKindB = item.attribute("KindB").as_int();
				p->ItemOverlap = item.attribute("Overlap").as_int();
				p->NonValue = item.attribute("NonValue").as_int();
			}

			if (ItemType == 12 || (ItemType >= 19 && ItemType <= 21))
			{
				p->Level = item.attribute("DropLevel").as_int();
				p->Defense = item.attribute("Defense").as_int();
				p->Durability = item.attribute("Durability").as_int();

				int iKindB = item.attribute("KindB").as_int();

				if (iKindB == ITEM_KIND_B_COMMON_JEWEL || iKindB == ITEM_KIND_B_LUCKY_BOX || iKindB == ITEM_KIND_B_GIFT_BOX)
				{
					p->Durability = 1;
				}

				p->DamageMin = item.attribute("DamageMin").as_int();
				p->DamageMax = item.attribute("DamageMax").as_int();
				p->RequireLevel = item.attribute("ReqLevel").as_int();
				p->RequireEnergy = item.attribute("ReqEnergy").as_int();
				p->RequireStrength = item.attribute("ReqStrength").as_int();
				p->RequireDexterity = item.attribute("ReqDexterity").as_int();
				p->RequireVitality = item.attribute("ReqVitality").as_int();
				p->RequireLeadership = item.attribute("ReqCommand").as_int();

				if (iKindB == ITEM_KIND_B_COMMON_JEWEL)
				{
					p->Value = item.attribute("Money").as_int();
				}

				else
				{
					p->BuyMoney = item.attribute("Money").as_int();
				}

				if (ItemType == 12)
				{
					p->ElementalDamage = item.attribute("ElementalDamage").as_int();
					p->ElementalDefense = item.attribute("ElementalDefense").as_int();
					p->PentagramType = item.attribute("PentagramType").as_int();
					p->MasteryPentagram = item.attribute("MasteryPentagram").as_bool();
				}
			}

			if (ItemType == 15)
			{
				p->Level = item.attribute("DropLevel").as_int();
				p->RequireLevel = item.attribute("ReqLevel").as_int();
				p->RequireEnergy = item.attribute("ReqEnergy").as_int();
				p->RequireVitality = item.attribute("ReqVitality").as_int();
				p->RequireStrength = item.attribute("ReqStrength").as_int();
				p->RequireDexterity = item.attribute("ReqDexterity").as_int();
				p->RequireLeadership = item.attribute("ReqCommand").as_int();
				p->BuyMoney = item.attribute("Money").as_int();

				p->DamageMin = p->Level;
				p->DamageMax = p->Level + p->Level / 2;
			}

			if (ItemType <= 11 || ItemType == 13)
			{
				p->SetAttr = item.attribute("SetAttrib").as_int();
			}

			if (ItemType != 14 && (ItemType <= 13 || (ItemType >= 15 && ItemType <= 21)))
			{
				for (int iClass = 0; iClass < MAX_TYPE_PLAYER; iClass++)
				{
					p->RequireClass[iClass] = item.attribute(GetCharacterClassName(iClass, false)).as_int();
				}

				p->ItemCategory = item.attribute("Type").as_int();
				p->Dump = item.attribute("Dump").as_int();
				p->Transaction = item.attribute("Transaction").as_int();
				p->PersonalStore = item.attribute("PersonalStore").as_int();
				p->StoreWarehouse = item.attribute("StoreWarehouse").as_int();
				p->SellToNPC = item.attribute("SellToNPC").as_int();
				p->ExpensiveItem = item.attribute("ExpensiveItem").as_int();
				p->Repair = item.attribute("Repair").as_int();
				p->ItemKindA = item.attribute("KindA").as_int();
				p->ItemKindB = item.attribute("KindB").as_int();
				p->ItemOverlap = item.attribute("Overlap").as_int();
				p->NonValue = item.attribute("NonValue").as_int();
				p->MasteryGrade = item.attribute("MasteryGrade").as_int();
				p->LegendaryGrade = item.attribute("LegendaryGrade").as_int();
			}

			if (IsOverlapItem(ITEMGET(ItemType, ItemIndex)) != 0 && p->Durability == 0)
			{
				p->Durability = 1;
			}

			CalRepairRate(ItemType, ItemIndex, p);

			p->HaveItemInfo = TRUE;

			iItemCount++;
		}
	}

	g_Log.Add("(OpenItemScript) LoadItem complete. (ItemCount:%d)", iItemCount);
	return TRUE;
}





int IsItem(int item_num)
{
	if ( item_num < 0 || item_num >= MAX_ITEMS )
	{
		return 0;
	}

	return ItemAttribute[item_num].HaveItemInfo;
}



LPITEM_ATTRIBUTE GetItemAttr(int item_num)
{
	if ( item_num < 0 || item_num >= MAX_ITEMS )
	{
		return NULL;
	}

	return &ItemAttribute[item_num];
}

int GetItemGroup(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return -1;
	}

	return pItemAttribute->ItemCategory;
}

BOOL IsDumpItem(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return FALSE;
	}

	return pItemAttribute->Dump ? TRUE : FALSE;
}

BOOL IsTransactionItem(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return FALSE;
	}

	return pItemAttribute->Transaction;// ? TRUE : FALSE;
}

BOOL IsPersonalStoreItem(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return FALSE;
	}

	return pItemAttribute->PersonalStore ? TRUE : FALSE;
}

BOOL IsStoreWarehouseItem(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return FALSE;
	}

	return pItemAttribute->StoreWarehouse ? TRUE : FALSE;
}

BOOL IsSellToNPCItem(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return FALSE;
	}

	return pItemAttribute->SellToNPC ? TRUE : FALSE;
}

BOOL IsRepairItem(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return FALSE;
	}

	return pItemAttribute->Repair ? TRUE : FALSE;
}

int IsOverlapItem(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return FALSE;
	}

	return pItemAttribute->ItemOverlap;
}

// S22 - dump 1406BD4B0: the weapon kind comes from the ItemKindB of ItemList.xml
int CItem::GetDetailItemType()
{
	if ( this->m_Type < 0 )
	{
		return -1;
	}

	switch ( GetItemKindB(this->m_Type) )
	{
		case ITEM_KIND_B_SWORD_KNIGHT:
		case ITEM_KIND_B_SWORD_MAGUMSA:
			return ( this->m_TwoHand == TRUE ) ? DETAIL_ITEM_TYPE::ITEM_TWOHAND_SWORD : DETAIL_ITEM_TYPE::ITEM_ONEHAND_SWORD;
		case ITEM_KIND_B_SWORD_RAGEFIGHTER:	return DETAIL_ITEM_TYPE::ITEM_RAGEFIGHTER_WEAPON;
		case ITEM_KIND_B_MACE:				return DETAIL_ITEM_TYPE::ITEM_MACE;
		case ITEM_KIND_B_SCEPTER:			return DETAIL_ITEM_TYPE::ITEM_DARKLORD_SCEPTER;
		case ITEM_KIND_B_SPEAR:				return DETAIL_ITEM_TYPE::ITEM_SPEAR;
		case ITEM_KIND_B_BOW:				return DETAIL_ITEM_TYPE::ITEM_BOW;
		case ITEM_KIND_B_CROSSBOW:			return DETAIL_ITEM_TYPE::ITEM_CROSSBOW;
		case ITEM_KIND_B_STAFF_WIZARD:
			return ( this->m_TwoHand == TRUE ) ? DETAIL_ITEM_TYPE::ITEM_TWOHAND_STAFF : DETAIL_ITEM_TYPE::ITEM_ONEHAND_STAFF;
		case ITEM_KIND_B_STAFF_SUMMONER:		return DETAIL_ITEM_TYPE::ITEM_SUMMONER_STAFF;
		case ITEM_KIND_B_BOOK_SUMMONER:		return DETAIL_ITEM_TYPE::ITEM_SUMMONER_BOOK;
		case ITEM_KIND_B_SHIELD:				return DETAIL_ITEM_TYPE::ITEM_SHIELD;
		case ITEM_KIND_B_RUNE_MACE:			return DETAIL_ITEM_TYPE::ITEM_RUNE_MACE;
		case ITEM_KIND_B_SHORT_SWORD:		return DETAIL_ITEM_TYPE::ITEM_SHORT_SWORD;
		case ITEM_KIND_B_MAGIC_GUN:			return DETAIL_ITEM_TYPE::ITEM_MAGIC_GUN;
		case ITEM_KIND_B_MAGIC_BOOK:		return DETAIL_ITEM_TYPE::ITEM_MAGIC_BOOK;
		case ITEM_KIND_B_ORB:				return DETAIL_ITEM_TYPE::ITEM_ORB;
		case ITEM_KIND_B_ELIXIR_WEAPON:		return DETAIL_ITEM_TYPE::ITEM_ELIXIR;
		case ITEM_KIND_B_WAND:				return DETAIL_ITEM_TYPE::ITEM_WAND;
		case ITEM_KIND_B_HAMMER:			return DETAIL_ITEM_TYPE::ITEM_HAMMER;
		case ITEM_KIND_B_MAGIC_STAFF:		return DETAIL_ITEM_TYPE::ITEM_ONEHAND_STAFF;
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1406BD630: up to 5 empty slots (3 for 20,39..42, 1406BE200), and the high bits of each slot
// value (GetSocketSlot: m_SetOption 2 bits for slots 0..3, m_NewOption 0x30 for slot 4) cleared. No socket item check, as the dump
// (every caller checks IsEnableSocketItem first)
void CItem::MakeSocketSlot(BYTE SlotCount)
{
	static const BYTE s_btSetOptionMask[4] = { 0x3F, 0xCF, 0xF3, 0xFC };

	if (this->m_Type >= ITEMGET(20,39) && this->m_Type <= ITEMGET(20,42) && SlotCount > 3)
	{
		SlotCount = 3;
	}

	for (int i = 0; i < SlotCount && i < MAX_SOCKET_OPTION; i++)
	{
		this->m_SocketOption[i] = 0xFE;

		if (i < 4)
		{
			this->m_SetOption &= s_btSetOptionMask[i];
		}
		else
		{
			this->m_NewOption &= 0xCF;
		}
	}

	this->m_BonusSocketOption = 0xFF;
}

void LoadResetItemList(LPSTR szFile)
{
	for(int i = 0; i < 1000; i++ )
	{
		gObjResetItem[i].itemIndex = 0;
		gObjResetItem[i].iResets = 0;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("Reset");
	int iCount = 0;

	for (pugi::xml_node item = main.child("Item"); item; item = item.next_sibling())
	{
		int iCat = item.attribute("Cat").as_int();
		int iIndex = item.attribute("Index").as_int();
		int Resets = item.attribute("ReqReset").as_int();

		gObjResetItem[iCount].itemIndex = ITEMGET(iCat,iIndex);
		gObjResetItem[iCount].iResets = Resets;
		iCount++;
	}
	
	g_Log.AddC(TColor::DarkOrange, "[%s]::LoadFile() -> Success!", szFile);
}

bool CheckCanWearResetItem(int aIndex, int itemid)
{
	if (!ObjectMaxRange(aIndex))
		return false;

	LPOBJ lpObj = &gObj[aIndex];

	for (int i = 0; i < 1000; i++)
	{
		if (gObjResetItem[i].itemIndex == itemid)
		{
			if (lpObj->m_PlayerData->m_iResets < gObjResetItem[i].iResets)
			{
				MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,599), gObjResetItem[i].iResets);
				return false;
			}
			else
				return true;
			
		}
	}
	return true;
}

BOOL IsJumpingEventItem(int iItemCode)
{
	if (GetItemGroup(iItemCode) == ITEMTYPE_EVENT)
	{
		return TRUE;
	}

	else
	{
		return FALSE;
	}
}

int GetItemKindA(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return -1;
	}

	return pItemAttribute->ItemKindA;
}

int GetItemKindB(int item_num)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(item_num);

	if (pItemAttribute == NULL)
	{
		return -1;
	}

	return pItemAttribute->ItemKindB;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

// dump 1406820C0 - wings / capes item number -> CharSet wing code (charlist and viewport CharSet)
int GetWingCharSetCode(WORD wItemNumber, BYTE btLevel)
{
	switch ( wItemNumber )
	{
		case ITEMGET(12,0):		return 1;
		case ITEMGET(12,1):		return 2;
		case ITEMGET(12,2):		return 3;
		case ITEMGET(12,3):		return 4;
		case ITEMGET(12,4):		return 5;
		case ITEMGET(12,5):		return 6;
		case ITEMGET(12,6):		return 7;
		case ITEMGET(12,27):
		case ITEMGET(12,28):	return 72;
		case ITEMGET(12,36):	return 8;
		case ITEMGET(12,37):	return 9;
		case ITEMGET(12,38):	return 10;
		case ITEMGET(12,39):	return 11;
		case ITEMGET(12,40):	return 12;
		case ITEMGET(12,41):	return 13;
		case ITEMGET(12,42):	return 14;
		case ITEMGET(12,43):	return 15;
		case ITEMGET(12,49):	return 16;
		case ITEMGET(12,50):	return 17;
		case ITEMGET(12,130):	return 18;
		case ITEMGET(12,131):	return 19;
		case ITEMGET(12,132):	return 20;
		case ITEMGET(12,133):	return 21;
		case ITEMGET(12,134):	return 22;
		case ITEMGET(12,135):	return 23;
		case ITEMGET(12,152):	return 73;
		case ITEMGET(12,153):	return 74;
		case ITEMGET(12,154):	return 66;
		case ITEMGET(12,155):	return 67;
		case ITEMGET(12,156):
		case ITEMGET(12,157):	return 68;
		case ITEMGET(12,158):
		case ITEMGET(12,159):	return 69;
		case ITEMGET(12,160):	return 70;
		case ITEMGET(12,161):
		case ITEMGET(12,172):	return 75;
		case ITEMGET(12,173):	return 76;
		case ITEMGET(12,174):
		case ITEMGET(12,175):	return 77;
		case ITEMGET(12,176):
		case ITEMGET(12,177):	return 78;
		case ITEMGET(12,178):	return 79;
		case ITEMGET(12,180):	return 81;
		case ITEMGET(12,181):	return 82;
		case ITEMGET(12,182):	return 83;
		case ITEMGET(12,183):	return 84;
		case ITEMGET(12,184):	return 85;
		case ITEMGET(12,185):	return 86;
		case ITEMGET(12,186):	return 87;
		case ITEMGET(12,187):	return 88;
		case ITEMGET(12,188):	return 89;
		case ITEMGET(12,189):	return 90;
		case ITEMGET(12,190):	return 91;
		case ITEMGET(12,191):	return 92;
		case ITEMGET(12,192):	return 93;
		case ITEMGET(12,193):	return 94;
		case ITEMGET(12,194):
		case ITEMGET(12,195):	return 95;
		case ITEMGET(12,196):	return 96;
		case ITEMGET(12,198):	return 98;
		case ITEMGET(12,262):	return 24;
		case ITEMGET(12,263):
		case ITEMGET(12,285):	return 25;
		case ITEMGET(12,264):
		case ITEMGET(12,286):	return 26;
		case ITEMGET(12,265):
		case ITEMGET(12,287):	return 27;
		case ITEMGET(12,266):	return 28;
		case ITEMGET(12,267):
		case ITEMGET(12,283):	return 29;
		case ITEMGET(12,268):	return 35;
		case ITEMGET(12,269):
		case ITEMGET(12,429):	return 31;
		case ITEMGET(12,270):
		case ITEMGET(12,437):	return (btLevel == 15) ? 34 : 32;
		case ITEMGET(12,278):	return 33;
		case ITEMGET(12,279):	return 36;
		case ITEMGET(12,280):	return 37;
		case ITEMGET(12,281):	return 38;
		case ITEMGET(12,282):	return 39;
		case ITEMGET(12,284):	return 24;
		case ITEMGET(12,414):
		case ITEMGET(12,438):	return 40;
		case ITEMGET(12,415):
		case ITEMGET(12,439):	return 41;
		case ITEMGET(12,416):
		case ITEMGET(12,440):	return 42;
		case ITEMGET(12,417):
		case ITEMGET(12,441):	return 43;
		case ITEMGET(12,418):
		case ITEMGET(12,442):	return 44;
		case ITEMGET(12,419):
		case ITEMGET(12,443):	return 45;
		case ITEMGET(12,420):
		case ITEMGET(12,444):	return 46;
		case ITEMGET(12,421):
		case ITEMGET(12,445):	return 47;
		case ITEMGET(12,422):	return 5;
		case ITEMGET(12,423):	return 6;
		case ITEMGET(12,424):	return 4;
		case ITEMGET(12,425):	return 7;
		case ITEMGET(12,426):	return 30;
		case ITEMGET(12,427):	return 14;
		case ITEMGET(12,428):	return 16;
		case ITEMGET(12,430):	return 9;
		case ITEMGET(12,431):	return 8;
		case ITEMGET(12,432):	return 10;
		case ITEMGET(12,433):	return 11;
		case ITEMGET(12,434):	return 12;
		case ITEMGET(12,435):	return 15;
		case ITEMGET(12,436):	return 17;
		case ITEMGET(12,467):
		case ITEMGET(12,468):	return 56;
		case ITEMGET(12,469):
		case ITEMGET(12,470):	return 57;
		case ITEMGET(12,472):
		case ITEMGET(12,473):	return 60;
		case ITEMGET(12,474):
		case ITEMGET(12,475):	return 61;
		case ITEMGET(12,480):	return 59;
		case ITEMGET(12,489):
		case ITEMGET(12,496):	return 63;
		case ITEMGET(12,490):	return 64;
		case ITEMGET(13,30):	return 30;
		case ITEMGET(21,0):		return 99;
		case ITEMGET(21,1):
		case ITEMGET(21,2):		return 100;
		case ITEMGET(21,3):		return 101;
		case ITEMGET(21,5):		return 102;
		default:				return 0;
	}
}
