//////////////////////////////////////////////////////////////////////
// ExpToolTip.cpp
#include "stdafx.h"
#include "ExpToolTip.h"
#include "LuaManager.h"
#include "HookManager.h"
#include "Language.h"
#include <limits.h>

CExpToolTip gExpToolTip;

// dump 10E8EF48..10E8EFF0 (jump table 10DBA5C4)
static const char* g_lpszExpToolTipColor[MAX_EXPTOOLTIP_COLOR] =
{
	"#FFFFFF", "#7FB2FF", "#FF3319", "#FFCC19", "#19FF7F", "#A00000", "#FF19FF", "#0000A0", "#A06600", "#00FF00", "#666666",
	"#CC7FCC", "#B266FF", "#E56B0A", "#800080", "#FFFF00", "#00B0F0", "#00B050", "#CCFF00", "#00FFFF", "#BCBCBC", "#C1C469",
};

// dump 10D31E80
CExpToolTip::CExpToolTip()
{
	this->m_bEnable = false;
	this->m_bTitleSent = false;
	this->m_btFormula = 0;
	this->m_sVipType = 0;
	this->m_dStaticExp = 0.0;
	this->m_dDynamicExp = 0.0;
	this->m_dVipExp = 0.0;
	this->m_dEventExp = 0.0;
	this->m_dBonusEventExp = 0.0;
	this->m_dMapBonusExp = 0.0;
	this->m_dMiscExp = 0.0;
	this->m_dPremiumExp = 0.0;

	InitializeCriticalSection(&this->m_Lock);
}

// dump 10D31F50
CExpToolTip::~CExpToolTip()
{
	DeleteCriticalSection(&this->m_Lock);
}

// dump 10D33D10 (called by C3 FA:A1 with ExpToolTipMod == 1)
void CExpToolTip::InitHooks()
{
	this->m_bEnable = true;
	this->m_bTitleSent = false;	// dump 10D33D1F: word +0x08 = 1

	SetOp(MAIN_EXPTOOLTIP_FUNC, ASM_JMP, (DWORD)&CExpToolTip::RenderTooltip);
	MemSet(MAIN_EXPTOOLTIP_FUNC2, ASM_RETN, 1);
}

// dump 10D336F0: C2 FA:1A, only after InitHooks; the bonus entries go to the map by type (the first one of a type),
// then the tooltip is rebuilt for the tooltip frame of the main. Original defect, guarded: the dump copies iCount * 0x18
// bytes into a stack array of 28 entries. Validate the full physical list before writes, then retain at most28.
void CExpToolTip::GCExpToolTipRecv(PMSG_EXP_TOOLTIP_RECV* lpMsg, int iSize)
{
	if (this->m_bEnable == false || lpMsg == NULL || iSize < (int)sizeof(PMSG_EXP_TOOLTIP_RECV))
	{
		return;
	}

	if (lpMsg->h.c != 0xC2 || MAKEWORD(lpMsg->h.sizeL, lpMsg->h.sizeH) != iSize || lpMsg->h.headcode != 0xFA || lpMsg->h.subcode != 0x1A)
	{
		return;
	}

	int iFit = (iSize - (int)sizeof(PMSG_EXP_TOOLTIP_RECV)) / (int)sizeof(PMSG_EXP_TOOLTIP_BONUS);
	int iCount = lpMsg->iCount;

	if (iCount < 0 || iCount > iFit)
	{
		return;
	}

	PMSG_EXP_TOOLTIP_BONUS Bonus[MAX_EXPTOOLTIP_BONUS];

	for (int i = 0; i < MAX_EXPTOOLTIP_BONUS; i++)
	{
		memset(&Bonus[i], 0, sizeof(Bonus[i]));
		Bonus[i].btType = 0xFF;
		Bonus[i].iLevel = -1;
	}

	if (iCount > MAX_EXPTOOLTIP_BONUS)
	{
		iCount = MAX_EXPTOOLTIP_BONUS;
	}

	if (iCount > 0)
	{
		memcpy(Bonus, (BYTE*)lpMsg + sizeof(PMSG_EXP_TOOLTIP_RECV), iCount * sizeof(PMSG_EXP_TOOLTIP_BONUS));
	}

	EnterCriticalSection(&this->m_Lock);

	// Publish the rates and bonus map under the same lock used by RenderTooltip.
	this->m_btFormula = lpMsg->btFormula;
	this->m_sVipType = lpMsg->sVipType;
	this->m_dStaticExp = lpMsg->dStaticExp;
	this->m_dDynamicExp = lpMsg->dDynamicExp;
	this->m_dVipExp = lpMsg->dVipExp;
	this->m_dEventExp = lpMsg->dEventExp;
	this->m_dBonusEventExp = lpMsg->dBonusEventExp;
	this->m_dMapBonusExp = lpMsg->dMapBonusExp;
	this->m_dMiscExp = lpMsg->dMiscExp;
	this->m_dPremiumExp = lpMsg->dPremiumExp;
	this->m_bTitleSent = false;

	this->m_Bonus.clear();

	for (int i = 0; i < iCount; i++)
	{
		this->m_Bonus.insert(std::pair<int, PMSG_EXP_TOOLTIP_BONUS>(Bonus[i].btType, Bonus[i]));
	}

	LeaveCriticalSection(&this->m_Lock);

	CMainGFxFrame Frame(MAIN_GFX_GET_TOOLTIP);

	if (Frame.Get() != NULL)
	{
		CExpToolTip::RenderTooltip(Frame.Get() + 0xF0);
	}
}

// dump 10D339D0 (jmp at 0x9B53BD and from C2 FA:1A, cdecl): the whole text and its rate to "setExpTooltip" of the movie
void __cdecl CExpToolTip::RenderTooltip(BYTE* lpMovie)
{
	std::string Text;
	double dBase = 0.0;
	double dBonus = 0.0;
	double dPremium = 0.0;
	double dRate = 0.0;

	EnterCriticalSection(&gExpToolTip.m_Lock);

	if (gExpToolTip.m_bTitleSent == false)
	{
		gExpToolTip.BuildTitle(lpMovie);
	}

	Text.append(gExpToolTip.BuildBase(Text, &dBase));
	Text.append(gExpToolTip.BuildBonus(&dBonus));

	if (gExpToolTip.m_dPremiumExp > 0.0)
	{
		Text.append(gExpToolTip.BuildPremium(&dPremium));
	}

	Text.append(gExpToolTip.BuildRate(dBase, dBonus, dPremium, &dRate));

	LeaveCriticalSection(&gExpToolTip.m_Lock);

	// T4 CVTTSD2SI returns INT_MIN for invalid values with FP exceptions masked.
	int iRate = INT_MIN;

	if (dRate >= -2147483648.0 && dRate < 2147483648.0)
	{
		iRate = (int)dRate;
	}

	__declspec(align(8)) BYTE Value[0x40];

	((void(__thiscall*)(void*))MAIN_GFX_VALUE_CTOR)(Value);
	((void(__stdcall*)(void*))MAIN_GFX_CREATE_OBJECT)(Value);
	((void(__stdcall*)(void*, const char*, const char*))MAIN_GFX_SET_STRING)(Value, "text", Text.c_str());	// 10E860C0
	((void(__stdcall*)(void*, const char*, int))MAIN_GFX_SET_NUMBER)(Value, "rate", iRate);		// 10E860C8 (cvttsd2si)
	((void(__thiscall*)(void*, const char*, void*))MAIN_GFX_INVOKE)(lpMovie, "setExpTooltip", Value);		// 10E860D0
	((void(__thiscall*)(void*))MAIN_GFX_VALUE_DTOR)(Value);
}

// dump 10D32D80: "Gained EXP" (color 13), "EXP Gain Formula", the formula without / with premium (color 11), "<br>" and
// "-------(A)Base EXP-------" as "titleText" to "InitExpText" of the movie, once until the next C2 FA:1A
bool CExpToolTip::BuildTitle(BYTE* lpMovie)
{
	std::string Text;
	std::string Line;

	Line.clear();
	CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 0).c_str(), &Line, 13, false);
	Text.append(Line);
	CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 1).c_str(), &Line, 0, false);
	Text.append(Line);
	CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, (this->m_dPremiumExp > 0.0) ? 3 : 2).c_str(), &Line, 11, false);
	Text.append(Line);
	Text.append("<br>");	// 10E860E0
	CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 5).c_str(), &Line, 0, false);
	Text.append(Line);

	__declspec(align(8)) BYTE Value[0x40];

	((void(__thiscall*)(void*))MAIN_GFX_VALUE_CTOR)(Value);
	((void(__stdcall*)(void*))MAIN_GFX_CREATE_OBJECT)(Value);
	((void(__stdcall*)(void*, const char*, const char*))MAIN_GFX_SET_STRING)(Value, "titleText", Text.c_str());	// 10E860E8
	((void(__thiscall*)(void*, const char*, void*))MAIN_GFX_INVOKE)(lpMovie, "InitExpText", Value);			// 10E860F4
	((void(__thiscall*)(void*))MAIN_GFX_VALUE_DTOR)(Value);

	this->m_bTitleSent = true;
	return true;
}

// dump 10D323E0: the text given, then a line for each rate above 0 after ExpSystemCalc (VIP only with a VIP type), "<br>"
// and the base rate line ("(A)Base EXP : %0.2fX", color 3) or "There is no base EXP to be gained" (color 2)
std::string CExpToolTip::BuildBase(const std::string& strText, double* lpBase)
{
	std::string Out = strText;
	std::string Line;
	char szText[EXPTOOLTIP_TEXT_SIZE];

	*lpBase = 0.0;

	double dStatic = this->m_dStaticExp;
	double dDynamic = this->m_dDynamicExp;
	double dEvent = this->m_dEventExp;
	double dVip = this->m_dVipExp;
	double dBonusEvent = this->m_dBonusEventExp;
	double dMapBonus = this->m_dMapBonusExp;
	double dMisc = this->m_dMiscExp;
	double dExp = 0.0;

	// S22 IGC_dump.dll sub_10D323E0 / call 10D32602: the original Lua formula
	// transforms the seven display rates and returns their total as the eighth result.
	gLuaManager.Generic_Call("ExpSystemCalc", "iiddddddd>dddddddd", static_cast<int>(this->m_btFormula), static_cast<int>(this->m_sVipType), dStatic, dDynamic, dEvent, dVip, dBonusEvent, dMapBonus, dMisc, &dStatic, &dDynamic, &dEvent, &dVip, &dBonusEvent, &dMapBonus, &dMisc, &dExp);

	*lpBase = dExp;

	const EXP_TOOLTIP_RATE_LINE Rate[] =
	{
		{ dStatic, 45 }, { dDynamic, 46 }, { dEvent, 47 }, { dVip, 48 }, { dBonusEvent, 49 }, { dMapBonus, 50 }, { dMisc, 51 },
	};

	for (int i = 0; i < _countof(Rate); i++)
	{
		if (Rate[i].iText == 48 && this->m_sVipType < 0)
		{
			continue;	// dump 10D3288F
		}

		if (Rate[i].dValue > 0.0)
		{
			// original defect, guarded: the dump formats with sprintf into 0x80 bytes without a limit
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, Rate[i].iText).c_str(), Rate[i].dValue);

			Line.clear();
			CExpToolTip::FormatLine(szText, &Line, 1, false);
			Out.append(Line);
		}
	}

	Out.append("<br>");	// 10E86124

	if (*lpBase > 0.0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 6).c_str(), *lpBase);

		Line.clear();
		CExpToolTip::FormatLine(szText, &Line, 3, false);
	}
	else
	{
		Line.clear();
		CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 7).c_str(), &Line, 2, false);
	}

	Out.append(Line);
	Out.append("<br>");	// 10E8612C
	return Out;
}

// dump 10D320F9..10D32120: members of the party of the party frame of the main
int CExpToolTip::GetPartyCount()
{
	CMainGFxFrame Frame(MAIN_GFX_GET_PARTY);

	return (Frame.Get() != NULL) ? ((int(__thiscall*)(void*))MAIN_GFX_PARTY_COUNT)(Frame.Get()) : 0;
}

// dump 10D31F90: "-------(B)Additional EXP-------", a line for each bonus of the map in type order (bonuses 2 / 8: the
// rate of the first party member plus the per member rate for each other one), "<br>" and the total
// ("(B)Additional EXP : %0.2f%%", color 3) or "There is no additional EXP to be gained" (color 2)
std::string CExpToolTip::BuildBonus(double* lpBonus)
{
	std::string Out;
	std::string Line;
	char szText[EXPTOOLTIP_TEXT_SIZE];

	*lpBonus = 0.0;

	Line.clear();
	CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 15).c_str(), &Line, 0, false);
	Out.append(Line);

	for (int i = 0; i < MAX_EXPTOOLTIP_BONUS; i++)
	{
		std::map<int, PMSG_EXP_TOOLTIP_BONUS>::iterator it = this->m_Bonus.find(i);

		if (it == this->m_Bonus.end())
		{
			continue;
		}

		double dRate;

		if (it->first == EXPTOOLTIP_BONUS_PARTY1 || it->first == EXPTOOLTIP_BONUS_PARTY2)
		{
			int iCount = CExpToolTip::GetPartyCount();

			dRate = (iCount > 0) ? (double)(iCount - 1) * it->second.dPartyRate + it->second.dRate : it->second.dPartyRate;
			dRate = dRate + 0.0;	// 10E86178
		}
		else
		{
			dRate = it->second.dRate;
		}

		std::string Format = gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, EXPTOOLTIP_BONUS_TEXT + i);

		// original defect, guarded: the dump formats with sprintf into 0x80 bytes without a limit
		if (it->first == EXPTOOLTIP_BONUS_LEVEL)
		{
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, Format.c_str(), it->second.iLevel, dRate);
		}
		else
		{
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, Format.c_str(), dRate);
		}

		CExpToolTip::FormatLine(szText, &Line, 1, false);
		Out.append(Line);

		*lpBonus = dRate + *lpBonus;
	}

	Out.append("<br>");	// 10E86134

	if (*lpBonus > 0.0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 16).c_str(), *lpBonus);

		CExpToolTip::FormatLine(szText, &Line, 3, false);
	}
	else
	{
		CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 17).c_str(), &Line, 2, false);
	}

	Out.append(Line);
	Out.append("<br>");	// 10E8613C
	return Out;
}

// dump 10D33370: "-------(C)Premium EXP-------", the premium multiplier (premium + 100) / 100 when the premium rate is
// above 0 ("(C)Premium EXP : %0.2fX"), "<br>" and "(C) EXP Multiplier: %0.2f" (color 3) or "There is no Premium EXP to
// be gained" (color 2)
std::string CExpToolTip::BuildPremium(double* lpPremium)
{
	std::string Out;
	std::string Line;
	char szText[EXPTOOLTIP_TEXT_SIZE];

	Line.clear();
	CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 25).c_str(), &Line, 0, false);
	Out.append(Line);

	if (this->m_dPremiumExp > 0.0)
	{
		double dPremium = (this->m_dPremiumExp + 100.0) / 100.0;

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 26).c_str(), dPremium);

		CExpToolTip::FormatLine(szText, &Line, 1, false);
		Out.append(Line);

		*lpPremium = (this->m_dPremiumExp + 100.0) / 100.0;
	}
	else
	{
		*lpPremium = 0.0;
	}

	Out.append("<br>");	// 10E86144

	if (*lpPremium > 0.0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 28).c_str(), *lpPremium);

		CExpToolTip::FormatLine(szText, &Line, 3, false);
	}
	else
	{
		CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 27).c_str(), &Line, 2, false);
	}

	Out.append(Line);
	Out.append("<br>");	// 10E8614C
	return Out;
}

// dump 10D33120: the separator, "<br>" and "Current EXP Rate: %0.2fX" (color 3) with
// (bonus + 100) * base / 100, times the premium multiplier when it is above 1
std::string CExpToolTip::BuildRate(double dBase, double dBonus, double dPremium, double* lpRate)
{
	std::string Out;
	std::string Line;
	char szText[EXPTOOLTIP_TEXT_SIZE];

	Line.clear();
	CExpToolTip::FormatLine(gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 4).c_str(), &Line, 0, false);
	Out.append(Line);
	Out.append("<br>");	// 10E86154

	double dRate = (dBonus + 100.0) * dBase / 100.0;

	if (dPremium > 1.0)	// 10E86180
	{
		dRate = dRate * dPremium;
	}

	*lpRate = dRate;

	_snprintf_s(szText, sizeof(szText), _TRUNCATE, gLanguage.GetText(LANGUAGE_EXP_TOOLTIP, 35).c_str(), dRate);

	CExpToolTip::FormatLine(szText, &Line, 3, false);
	Out.append(Line);
	return Out;
}

// dump 10DB9E40: false (lpOut unchanged) for an empty text
bool CExpToolTip::FormatLine(const char* lpszText, std::string* lpOut, int iColor, bool bBold)
{
	std::string Text = lpszText;

	if (Text.size() == 0)
	{
		return false;
	}

	std::string Find = "<";

	for (size_t Pos = Text.find(Find); Pos != std::string::npos; Pos = Text.find(Find, Pos + strlen("&lt;")))
	{
		Text.replace(Pos, Find.size(), "&lt;", 4);
	}

	std::string Color = ((DWORD)iColor < MAX_EXPTOOLTIP_COLOR) ? g_lpszExpToolTipColor[iColor] : "#FFFFFF";

	if (bBold == true)
	{
		*lpOut = "<font color='" + Color + "'><b>" + Text + "</b></font><br>";
	}
	else
	{
		*lpOut = "<font color='" + Color + "'>" + Text + "</font><br>";
	}

	return true;
}
