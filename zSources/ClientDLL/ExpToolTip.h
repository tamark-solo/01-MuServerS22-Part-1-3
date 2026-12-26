//////////////////////////////////////////////////////////////////////
// ExpToolTip.h
// S22 experience tooltip, dump IGC.dll 22.1.1.0 T4: RTTI CExpToolTip (vftable 10E86174), object 10F98B98 (0x70 bytes,
// constructor 10D31E80 in the static init, destructor 10D31F50).
//
// C3 FA:A1 with ExpToolTipMod == 1 calls InitHooks (10D33D10): the experience tooltip function of the main 0x9B53BD jumps
// to RenderTooltip (10D339D0), its other tooltip function 0x9B432A returns at once, and C2 FA:1A (10D336F0) is accepted.
// C2 FA:1A gives the formula, the VIP type, the eight rates and up to 28 bonus entries; RenderTooltip builds the HTML
// text (CustomText section ExpToolTip): the title once ("InitExpText" with "titleText", 10D32D80), (A) the base lines
// (10D323E0: the rates through the Lua function ExpSystemCalc of the LuaManager, script ExpToolTip.lsc), (B) the bonus
// lines (10D31F90, party size from the party frame of the main for the bonuses 2 / 8), (C) the premium lines when the
// premium rate is set (10D33370) and the current rate (10D33120), and passes "text" / "rate" to the Scaleform function
// "setExpTooltip" of the main. FormatLine (10DB9E40, cdecl, also used by the item option text of CItemStaticOption
// 10D3F350): "<" escaped as "&lt;", then <font color='#RRGGBB'> with the color of the index (0..21, other values white)
// and <b> when bold, closed by <br>.
// ExpSystemCalc now uses the owned LuaJIT state and original ExpToolTip.lsc.
// EXP shares the owned UI state; Game keeps its independent map-scoped VM.
// LuaManager owns UI initialization, input, events and packet queues.
#ifndef EXPTOOLTIP_H
#include "MainGFx.h"

#define EXPTOOLTIP_H

#include <map>
#include "protocol.h"

#define MAX_EXPTOOLTIP_COLOR	22		// dump 10DBA092: colors of the jump table 10DBA5C4
#define MAX_EXPTOOLTIP_BONUS	28		// dump 10D33735 / 10D32237: bonus entries (CustomText ExpToolTip 60..87)
#define EXPTOOLTIP_TEXT_SIZE	0x80	// dump 10D31F90 / 10D323E0 / 10D33120 / 10D33370: sprintf buffers
#define EXPTOOLTIP_BONUS_TEXT	60		// dump 10D3214E: CustomText ExpToolTip 60 + bonus type
#define EXPTOOLTIP_BONUS_LEVEL	5		// dump 10D3214A: the bonus with "%d" (level) before its rate
#define EXPTOOLTIP_BONUS_PARTY1	2		// dump 10D320E8: rate by party size
#define EXPTOOLTIP_BONUS_PARTY2	8		// dump 10D320ED: rate by party size

#define MAIN_EXPTOOLTIP_FUNC	0x009B79D4	// experience tooltip of the main: jmp RenderTooltip
#define MAIN_EXPTOOLTIP_FUNC2	0x009B6941	// other tooltip function of the main: ret
#define MAIN_GFX_GET_TOOLTIP	0x00698C8E	// thiscall (framework, CMainGFxFrame* out): frame of the tooltips (movie at +0xF0)
#define MAIN_GFX_GET_PARTY		0x00698D18	// thiscall CGFxFramework::GetPartyFrame(CMainGFxFrame* out)
#define MAIN_GFX_PARTY_COUNT	0x0069C258	// int __thiscall (frame): members of the party
#define MAIN_GFX_CREATE_OBJECT	0x009FA12F	// __stdcall (value*): object value
#define MAIN_GFX_SET_STRING		0x00835685	// __stdcall (value*, name, const char*)
#define MAIN_GFX_SET_NUMBER		0x00835753	// __stdcall (value*, name, int)
#define MAIN_GFX_INVOKE			0x009FA68D	// __thiscall (movie, name, value*), ret 8

#pragma pack(1)
struct PMSG_EXP_TOOLTIP_BONUS	// 0x18 bytes from +0x50 of C2 FA:1A (dump 10D337A2: 28 local entries {0xFF, -1, 0, 0})
{
	BYTE btType;				// +0x00 0..27: CustomText ExpToolTip 60 + type, map key
	BYTE btPad[3];				// +0x01
	int iLevel;					// +0x04 type 5: level of the "%d"
	double dRate;				// +0x08
	double dPartyRate;			// +0x10 types 2 / 8: rate per party member after the first
};

struct PMSG_EXP_TOOLTIP_RECV	// C2 FA:1A GS -> client (dump 10D336F0)
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btFormula;				// +0x05 FormulaID of ExpSystemCalc
	short sVipType;				// +0x06 PlayerVipType (-1 no VIP)
	double dStaticExp;			// +0x08
	double dDynamicExp;			// +0x10
	double dEventExp;			// +0x18
	double dVipExp;				// +0x20
	double dBonusEventExp;		// +0x28
	double dMapBonusExp;		// +0x30
	double dMiscExp;			// +0x38
	double dPremiumExp;			// +0x40 (C) premium rate, %
	int iCount;					// +0x48 bonus entries
	BYTE btPad[4];				// +0x4C
};
#pragma pack()


// One local display line after ExpSystemCalc: multiplier/rate and the
// CustomText ExpToolTip index (45..51). Not a transmitted structure.
struct EXP_TOOLTIP_RATE_LINE
{
	double dValue;
	int iText;
};

class CExpToolTip
{
public:
	CExpToolTip();			// dump 10D31E80
	virtual ~CExpToolTip();	// dump 10D31F50 (scalar deleting 10D31F70)

	void InitHooks();												// dump 10D33D10
	void GCExpToolTipRecv(PMSG_EXP_TOOLTIP_RECV* lpMsg, int iSize);	// dump 10D336F0 (C2 FA:1A)
	static void __cdecl RenderTooltip(BYTE* lpMovie);				// dump 10D339D0
	static bool FormatLine(const char* lpszText, std::string* lpOut, int iColor, bool bBold);	// dump 10DB9E40

private:
	bool BuildTitle(BYTE* lpMovie);									// dump 10D32D80
	std::string BuildBase(const std::string& strText, double* lpBase);	// dump 10D323E0
	std::string BuildBonus(double* lpBonus);						// dump 10D31F90
	std::string BuildPremium(double* lpPremium);					// dump 10D33370
	std::string BuildRate(double dBase, double dBonus, double dPremium, double* lpRate);	// dump 10D33120
	static int GetPartyCount();										// dump 10D320F9..10D32120

	bool m_bEnable;									// +0x08 InitHooks
	bool m_bTitleSent;								// +0x09 the title was sent (C2 FA:1A clears it)
	BYTE m_btFormula;								// +0x0A
	short m_sVipType;								// +0x0C
	double m_dStaticExp;							// +0x10
	double m_dDynamicExp;							// +0x18
	double m_dVipExp;								// +0x20
	double m_dEventExp;								// +0x28
	double m_dBonusEventExp;						// +0x30
	double m_dMapBonusExp;							// +0x38
	double m_dMiscExp;								// +0x40
	double m_dPremiumExp;							// +0x48
	std::map<int, PMSG_EXP_TOOLTIP_BONUS> m_Bonus;	// +0x50 by type
	CRITICAL_SECTION m_Lock;						// +0x58
};

extern CExpToolTip gExpToolTip;	// dump 10F98B98
#endif
