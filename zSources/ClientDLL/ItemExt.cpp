//////////////////////////////////////////////////////////////////////
// ItemExt.cpp
#include "stdafx.h"
#include "ItemExt.h"
#include "HookManager.h"
#include "MainPatch.h"
#include "Config.h"
#include "Language.h"
#include "CharacterSelect.h"
#include "CharacterInfo.h"
#include "ItemStaticOption.h"
#include "ExtendedOption.h"

CItemExt gItemExt;

// dump 10FD4D08 / 10FD9DF8 / 10FD9CB8 / 10FD9F38: the relocated item tables of the main (SetItemText 10D755B0, used by
// CItemSellSystem)
static char g_szItemExtText[MAX_ITEMEXT_TABLE][ITEMEXT_TABLE_TEXT];	// 0xB7E8BC8 of the main
static DWORD g_dwItemExtValue1[MAX_ITEMEXT_TABLE];						// 0xB7EB440
static DWORD g_dwItemExtValue2[MAX_ITEMEXT_TABLE];						// 0xB7EB3A0
static BYTE g_btItemExtFlag[MAX_ITEMEXT_TABLE];						// 0xB7EB4E0

static const char* g_lpszItemExtLevel4 = NULL;	// dump 10FDA018: CLanguage 1/3
static const char* g_lpszItemExtLevel5 = NULL;	// dump 10FDA01C: CLanguage 1/4

static BYTE g_btSlotDecoState[MAX_SLOT_DECO];	// dump 10FDA020: last SetSlotDecoEffect value + 1 of every slot
static BYTE* g_lpSlotDecoScript = NULL;			// dump 10FDA04C

// dump 10EDFB7C..10EDFBE0 (CMainPatch data): return addresses and constants of the stubs
static DWORD g_dwItemLevelJump = 0x014C2EF5;
static DWORD g_dwItemLevelNext = 0x014C2CF1;
static DWORD g_dwItemE0Case = 0x0115B547;
static DWORD g_dwItemE0Next = 0x0115B53A;
static DWORD g_dwItemE0Case2 = 0x0115B58E;
static DWORD g_dwItemE0Next2 = 0x0115B59E;
static DWORD g_dwItemSpecialType = 0x00001A6A;		// item 13 * 512 + 106
static DWORD g_dwItemSpecialModel = 0x00002557;	// item 0x1A6A + 0xAED (dump data next to 0x1A6A, Part 1-1 0x2553)
static DWORD g_dwItemSpecialObject = 0x0A857CD4;
static DWORD g_dwItemSpecialCall = 0x00A6C8A6;
static DWORD g_dwItemSpecialCase = 0x008EF4B3;
static DWORD g_dwItemSpecialNext = 0x008EF52C;
static DWORD g_dwPriceRate1Next = 0x014934DD;
static DWORD g_dwPriceRate0Next = 0x014936E5;
static DWORD g_dwPriceRate2Next = 0x014937E4;
static DWORD g_dwLevelText1Push = 0x00D64A20;
static DWORD g_dwLevelText1Next = 0x00D64A14;
static DWORD g_dwLevelText2Push = 0x00D64141;
static DWORD g_dwLevelText2Next = 0x00D64135;
static DWORD g_dwLevelText3Push = 0x00D64632;
static DWORD g_dwLevelText3Next = 0x00D64626;
static DWORD g_dwItemCheck1Next = 0x008217DE;
static DWORD g_dwItemCheck2Next = 0x00803B50;
static DWORD g_dwSlotWindowCall = 0x00969568;
static DWORD g_dwItemTooltip1Next = 0x00CA5CD3;	// dump 10EDFBB8
static DWORD g_dwItemTooltip2Next = 0x00CA4EA2;	// dump 10EDFBBC
static DWORD g_dwApplyTooltipOptions = (DWORD)&CItemExt::ApplyTooltipOptions;

// stub scratch values of the dump (10FDA050, 10FDA0CC..10FDA0DC)
static DWORD g_dwItemLevel = 0;
static DWORD g_dwLevelText1 = 0;
static DWORD g_dwLevelText2 = 0;
static DWORD g_dwLevelText3 = 0;
static DWORD g_dwItemCheck1 = 0;
static DWORD g_dwItemCheck2 = 0;

// dump 10D73DF0
CItemExt::CItemExt()
{
	static const DWORD dwRelocate[MAX_ITEMEXT_RELOCATE] =
	{
		0x0090D5C5, 0x0093C211, 0x0098CC51, 0x0098D64E, 0x0098D8B0, 0x00A1A7BD, 0x00A1B3AF, 0x00A1C661, 0x00C6A42A,
		0x00C6A5E4, 0x00C6A70A, 0x00C6BFEB, 0x00CA4E14, 0x00CA853D, 0x00F35CA9, 0x014C3E2D, 0x014C4CAA,
	};

	memcpy(this->m_dwRelocate, dwRelocate, sizeof(this->m_dwRelocate));
	memset(this->m_btVmOption, 0, sizeof(this->m_btVmOption));

	this->m_bVmHooks = false;
	this->m_btVmOption4D = 0;
	memset(this->m_fHPRecoveryLevel, 0, sizeof(this->m_fHPRecoveryLevel));
	this->m_iLuckyCoinExchangeCount = 0;

	memset(this->m_fPriceRate, 0, sizeof(this->m_fPriceRate));
}

// dump 10D73E80
CItemExt::~CItemExt()
{
}

// dump 10D74440: the item levels 8..12 take the path 0x149A34C
static void __declspec(naked) ItemLevelJump()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP - 0x38];
		MOV g_dwItemLevel, EDX;
		CMP g_dwItemLevel, 8;
		JL NEXT;
		CMP g_dwItemLevel, 0xC;
		JG NEXT;
		JMP DWORD PTR DS:[g_dwItemLevelJump];
	NEXT:
		JMP DWORD PTR DS:[g_dwItemLevelNext];
	}
}

// dump 10D74470: eax 0xE0 or [ebp - 0xE] 0xA0 -> 0x1136489
static void __declspec(naked) ItemE0Case()
{
	__asm
	{
		CMP EAX, 0xE0;
		JE CASE;
		MOVZX EAX, BYTE PTR SS:[EBP - 0xE];
		CMP EAX, 0xA0;
		JE CASE;
		JMP DWORD PTR DS:[g_dwItemE0Next];
	CASE:
		JMP DWORD PTR DS:[g_dwItemE0Case];
	}
}

// dump 10D744A0: [ebp - 0x28] 0xE0 -> 0x11364D0; 0xA0 -> [ebp - 0x18] = 0x6A
static void __declspec(naked) ItemE0Case2()
{
	__asm
	{
		CMP BYTE PTR SS:[EBP - 0x28], 0xE0;
		JE CASE;
		CMP BYTE PTR SS:[EBP - 0x28], 0xA0;
		JE CASE2;
		JMP DWORD PTR DS:[g_dwItemE0Next2];
	CASE:
		JMP DWORD PTR DS:[g_dwItemE0Case2];
	CASE2:
		PUSH 0x6A;
		POP EAX;
		MOV WORD PTR SS:[EBP - 0x18], AX;
		JMP DWORD PTR DS:[g_dwItemE0Next2];
	}
}

// dump 10D744D0: item 0x1A6A -> the model 0x2557 path. The dump adds the dword at the absolute address 0x158 (bytes
// 03 0D 58 01 00 00, not ecx + 0x158); kept as is.
static void __declspec(naked) ItemSpecialCase()
{
	__asm
	{
		MOV EAX, g_dwItemSpecialType;
		CMP DWORD PTR SS:[EBP - 4], EAX;
		JNE NEXT;
		PUSH 0;
		PUSH 0;
		MOV EAX, g_dwItemSpecialObject;
		PUSH DWORD PTR DS:[EAX];
		MOV ECX, DWORD PTR SS:[EBP - 8];
		ADD ECX, DWORD PTR DS:[0x158];
		CALL DWORD PTR DS:[g_dwItemSpecialCall];
		PUSH EAX;
		PUSH g_dwItemSpecialModel;
		JMP DWORD PTR DS:[g_dwItemSpecialCase];
	NEXT:
		JMP DWORD PTR DS:[g_dwItemSpecialNext];
	}
}

// local integration of the three price stubs (10D74D70 / 10D74C10 / 10D74CC0): the 64 bit price of [ebp - 0x6C]
// (low) / [ebp - 0x68] (high) through ApplyPriceRate; the dump keeps the low dword and the sign of the result
// (_allshr 64), returns with eax = that sign and edx = the low dword
static DWORD __cdecl ApplyPriceStub(BYTE btLevel, DWORD* lpPrice, BYTE btType)
{
	__int64 iPrice;
	memcpy(&iPrice, lpPrice, sizeof(iPrice));
	__int64 iResult = gItemExt.ApplyPriceRate(btLevel, iPrice, btType);

	lpPrice[0] = (DWORD)iResult;
	lpPrice[1] = (iResult < 0) ? 0xFFFFFFFF : 0;
	return lpPrice[0];
}

// dump 10D74D70 (0x146A65A): level = byte of [ebp - 0xCC], type 1
static void __declspec(naked) PriceRate1()
{
	__asm
	{
		MOVZX EDX, BYTE PTR SS:[EBP - 0xCC];
		LEA EAX, [EBP - 0x6C];
		PUSH 1;
		PUSH EAX;
		PUSH EDX;
		CALL ApplyPriceStub;
		ADD ESP, 0xC;
		MOV EDX, EAX;
		MOV EAX, DWORD PTR SS:[EBP - 0x68];
		JMP DWORD PTR DS:[g_dwPriceRate1Next];
	}
}

// dump 10D74C10 (0x146A862): level = al, type 0
static void __declspec(naked) PriceRate0()
{
	__asm
	{
		MOVZX EDX, AL;
		LEA EAX, [EBP - 0x6C];
		PUSH 0;
		PUSH EAX;
		PUSH EDX;
		CALL ApplyPriceStub;
		ADD ESP, 0xC;
		MOV EDX, EAX;
		MOV EAX, DWORD PTR SS:[EBP - 0x68];
		JMP DWORD PTR DS:[g_dwPriceRate0Next];
	}
}

// dump 10D74CC0 (0x146A961): level = al, type 2
static void __declspec(naked) PriceRate2()
{
	__asm
	{
		MOVZX EDX, AL;
		LEA EAX, [EBP - 0x6C];
		PUSH 2;
		PUSH EAX;
		PUSH EDX;
		CALL ApplyPriceStub;
		ADD ESP, 0xC;
		MOV EDX, EAX;
		MOV EAX, DWORD PTR SS:[EBP - 0x68];
		JMP DWORD PTR DS:[g_dwPriceRate2Next];
	}
}

// dump 10D74B10 (0xD50DA6): level 4 / 5 push the CLanguage text, the others the text 0x1710 + level of the main
static void __declspec(naked) LevelText1()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP + 8];
		MOVZX EDX, BYTE PTR DS:[EDX + 0x78];
		MOV g_dwLevelText1, EDX;
		CMP g_dwLevelText1, 4;
		JNE NOT4;
		PUSH g_lpszItemExtLevel4;
		JMP DWORD PTR DS:[g_dwLevelText1Push];
	NOT4:
		CMP g_dwLevelText1, 5;
		JNE NOT5;
		PUSH g_lpszItemExtLevel5;
		JMP DWORD PTR DS:[g_dwLevelText1Push];
	NOT5:
		MOVZX EAX, BYTE PTR DS:[g_dwLevelText1];
		ADD EAX, 0x1710;
		JMP DWORD PTR DS:[g_dwLevelText1Next];
	}
}

// dump 10D74B60 (0xD504C4)
static void __declspec(naked) LevelText2()
{
	__asm
	{
		MOVZX EDX, BYTE PTR SS:[EBP - 0x3A7];
		MOV g_dwLevelText2, EDX;
		CMP g_dwLevelText2, 4;
		JNE NOT4;
		PUSH g_lpszItemExtLevel4;
		JMP DWORD PTR DS:[g_dwLevelText2Push];
	NOT4:
		CMP g_dwLevelText2, 5;
		JNE NOT5;
		PUSH g_lpszItemExtLevel5;
		JMP DWORD PTR DS:[g_dwLevelText2Push];
	NOT5:
		MOVZX EAX, BYTE PTR DS:[g_dwLevelText2];
		ADD EAX, 0x1710;
		JMP DWORD PTR DS:[g_dwLevelText2Next];
	}
}

// dump 10D74BB0 (0xD509B3)
static void __declspec(naked) LevelText3()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP - 0x3CC];
		MOV EDX, DWORD PTR DS:[EDX + 0x5C];
		MOV g_dwLevelText3, EDX;
		CMP g_dwLevelText3, 4;
		JNE NOT4;
		PUSH g_lpszItemExtLevel4;
		JMP DWORD PTR DS:[g_dwLevelText3Push];
	NOT4:
		CMP g_dwLevelText3, 5;
		JNE NOT5;
		PUSH g_lpszItemExtLevel5;
		JMP DWORD PTR DS:[g_dwLevelText3Push];
	NOT5:
		MOVZX EAX, BYTE PTR DS:[g_dwLevelText3];
		ADD EAX, 0x1710;
		JMP DWORD PTR DS:[g_dwLevelText3Next];
	}
}

// dump 10D74A70 (0x81F3EA): 0x00809783 (1.21.25.0, was 0x8073BD)(object, check 0xB of [ebp - 0x92D4])
static void __declspec(naked) ItemCheck1()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP - 0x92D4];
		MOV g_dwItemCheck1, EDX;
		PUSH 0xB;
		MOV EAX, MAIN_ITEM_CHECK2;
		MOV ECX, g_dwItemCheck1;
		CALL EAX;
		MOVZX ECX, AL;
		CMP ECX, 1;
		JNE OFF;
		PUSH 1;
		PUSH DWORD PTR SS:[EBP - 0x92E8];
		MOV EDX, 0x008097A7;
		CALL EDX;
		JMP DONE;
	OFF:
		PUSH 0;
		PUSH DWORD PTR SS:[EBP - 0x92E8];
		MOV EDX, 0x008097A7;
		CALL EDX;
	DONE:
		JMP DWORD PTR DS:[g_dwItemCheck1Next];
	}
}

// dump 10D74AC0 (0x801756)
static void __declspec(naked) ItemCheck2()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP - 0x1E7C];
		MOV g_dwItemCheck2, EDX;
		PUSH 0xB;
		MOV EAX, MAIN_ITEM_CHECK2;
		MOV ECX, g_dwItemCheck2;
		CALL EAX;
		MOVZX ECX, AL;
		CMP ECX, 1;
		JNE OFF;
		PUSH 1;
		PUSH DWORD PTR SS:[EBP - 0x1E98];
		MOV EDX, 0x008097A7;
		CALL EDX;
		JMP DONE;
	OFF:
		PUSH 0;
		PUSH DWORD PTR SS:[EBP - 0x1E98];
		MOV EDX, 0x008097A7;
		CALL EDX;
	DONE:
		JMP DWORD PTR DS:[g_dwItemCheck2Next];
	}
}

// dump 10D74E30 (call at 0xFFC9CF, [Test] Key1): [ebp - 0x2904] == 0 -> 0x966F64 (with the return address of the call)
static void __declspec(naked) SlotWindowCheck()
{
	__asm
	{
		CMP DWORD PTR SS:[EBP - 0x2904], 0;
		JNE SKIP;
		JMP DWORD PTR DS:[g_dwSlotWindowCall];
	SKIP:
		RETN;
	}
}

// dump 10D74E50 (jmp at 0xC92043): option lines of the item [ebp + 0x10] with the counters [ebp - 0x4D8] /
// [ebp - 0x4DC] and the flag [ebp + 0x18], then the replaced movzx eax, word [item + 0x10]
static void __declspec(naked) ItemTooltip1()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP + 0x18];
		LEA EAX, SS:[EBP - 0x4DC];
		PUSH EAX;
		LEA EAX, SS:[EBP - 0x4D8];
		PUSH EAX;
		MOV EAX, DWORD PTR SS:[EBP + 0x10];
		PUSH EAX;
		CALL DWORD PTR DS:[g_dwApplyTooltipOptions];
		ADD ESP, 0x10;
		MOV EAX, DWORD PTR SS:[EBP + 0x10];
		MOVZX EAX, WORD PTR DS:[EAX + 0x10];
		JMP DWORD PTR DS:[g_dwItemTooltip1Next];
	}
}

// dump 10D74E80 (jmp at 0xC9120F): the same call, then the replaced mov dword [ebp - 0x628], 1
static void __declspec(naked) ItemTooltip2()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP + 0x18];
		LEA EAX, SS:[EBP - 0x4DC];
		PUSH EAX;
		LEA EAX, SS:[EBP - 0x4D8];
		PUSH EAX;
		MOV EAX, DWORD PTR SS:[EBP + 0x10];
		PUSH EAX;
		CALL DWORD PTR DS:[g_dwApplyTooltipOptions];
		ADD ESP, 0x10;
		MOV DWORD PTR SS:[EBP - 0x628], 1;
		JMP DWORD PTR DS:[g_dwItemTooltip2Next];
	}
}

// dump 10D74020
void CItemExt::Init()
{
	g_lpszItemExtLevel4 = gLanguage.GetTextPtr(LANGUAGE_IN_GAME_GENERAL, 3);
	g_lpszItemExtLevel5 = gLanguage.GetTextPtr(LANGUAGE_IN_GAME_GENERAL, 4);

	MemSet(0x008F397E, ASM_NOP, 5);
	MemSet(0x008F3991, ASM_NOP, 5);
	MemSet(0x008F3015, ASM_NOP, 5);
	MemSet(0x008F3345, ASM_NOP, 5);
	MemSet(0x00A40983, ASM_NOP, 2);

	SetOp(0x014C2CE7, ASM_JMP, (DWORD)&ItemLevelJump);
	MemSet(0x014C2CB1, 7, 1);
	SetOp(0x0115B533, ASM_JMP, (DWORD)&ItemE0Case);
	SetOp(0x0115B56B, ASM_JMP, (DWORD)&ItemE0Case2);
	SetOp(0x008EF371, ASM_JMP, (DWORD)&ItemSpecialCase);
	SetOp(0x014933F7, ASM_JMP, (DWORD)&PriceRate1);
	SetOp(0x014935FF, ASM_JMP, (DWORD)&PriceRate0);
	SetOp(0x014936FE, ASM_JMP, (DWORD)&PriceRate2);

	SetOp(0x00CA5CCC, ASM_JMP, (DWORD)&ItemTooltip1);
	SetOp(0x00CA4E98, ASM_JMP, (DWORD)&ItemTooltip2);

	MemSet(0x008AD2C7, ASM_JMPS, 1);
	MemSet(0x0080472E, ASM_JMPS, 1);
	MemSet(0x014BFB35, ASM_JMPS, 1);
	MemSet(0x00821E0C, ASM_NOP, 2);
	MemSet(0x00805EF7, ASM_JMPS, 1);

	SetOp(0x00A3F9C0, ASM_JMP, (DWORD)&CItemExt::IsExtendedItem);
	SetOp(0x00D64A0B, ASM_JMP, (DWORD)&LevelText1);
	SetOp(0x00D64129, ASM_JMP, (DWORD)&LevelText2);
	SetOp(0x00D64618, ASM_JMP, (DWORD)&LevelText3);
	SetOp(0x008217D1, ASM_JMP, (DWORD)&ItemCheck1);
	SetOp(0x00803B43, ASM_JMP, (DWORD)&ItemCheck2);
	SetJump(0x00695B1F, 0x00695B5E, 7);

	if (g_Config.GetTestKey1() != false)
	{
		SetOp(0x00998028, ASM_JMP, (DWORD)&CItemExt::UpdateSlotDecoEffect);
		SetOp(0x010122E6, ASM_CALL, (DWORD)&SlotWindowCheck);
		MemSet(0x00997F85, ASM_NOP, 2);
	}

	this->RelocateTables();
}

// dump 10D7A360
void CItemExt::GCItemPriceRecv(PMSG_ITEM_PRICE_RECV* lpMsg)
{
	ChangeAddress(0x01491DA0, lpMsg->iJewelOfChaosPrice);
	ChangeAddress(0x01491D56, lpMsg->iJewelOfBlessPrice);
	ChangeAddress(0x01491D7B, lpMsg->iJewelOfSoulPrice);
	ChangeAddress(0x01491DC5, lpMsg->iJewelOfLifePrice);
	ChangeAddress(0x01491DEA, lpMsg->iJewelOfCreationPrice);
	ChangeAddress(0x01491EF9, lpMsg->iCrestOfMonarchPrice);
	ChangeAddress(0x01491EEB, lpMsg->iLochFeatherPrice);
	ChangeAddress(0x0149275D, lpMsg->iJewelOfGuardianPrice);
	ChangeAddress(0x01492051, lpMsg->iWereRabbitEggPrice);
	ChangeAddress(0x01492BC2, lpMsg->iItem12_288BuyPrice);
	ChangeAddress(0x014944CF, lpMsg->iItem12_288SellPrice);
	MemSet(0x01493C0C, lpMsg->btItemSellPriceDivisor, 1);

	for (int i = 0; i < MAX_ITEMEXT_PRICE_RATE; i++)
	{
		this->m_fPriceRate[i] = lpMsg->fPriceRate[i];
	}
}

// dump 10D748F0: type 0 / 1: level 4..28 -> rate level / 4; type 2: level 5..35 -> rate level / 5;
// invalid level/type returns zero; price - (price * rate) / -10, with native signed64 conversion and wrap
__int64 CItemExt::ApplyPriceRate(BYTE btLevel, __int64 iPrice, BYTE btType)
{
	int iRate;

	if (btType == 0 || btType == 1)
	{
		if ((BYTE)(btLevel - 4) > 0x18)
		{
			return 0;
		}

		iRate = btLevel >> 2;
	}
	else if (btType == 2)
	{
		if ((BYTE)(btLevel - 5) > 0x1E)
		{
			return 0;
		}

		iRate = btLevel / 5;
	}
	else
	{
		return 0;
	}

	double dPrice = (double)iPrice;
	float fPrice = (float)dPrice * this->m_fPriceRate[iRate];

	double dAdjustment = (double)fPrice / -10.0;

	// CRT 10E41FF0 truncates valid signed64 values and yields INT64_MIN for
	// NaN/overflow (masked FP exceptions). Avoid an out-of-range C++ cast.
	unsigned __int64 uiAdjustment = (unsigned __int64)1 << 63;

	if (dAdjustment >= -9223372036854775808.0 && dAdjustment < 9223372036854775808.0)
	{
		uiAdjustment = (unsigned __int64)(__int64)dAdjustment;
	}

	// Native SUB/SBB wraps the low/high words; signed C++ subtraction may overflow.
	unsigned __int64 uiResult = (unsigned __int64)iPrice - uiAdjustment;
	__int64 iResult;
	memcpy(&iResult, &uiResult, sizeof(iResult));
	return iResult;
}

// dump 10D74370
void CItemExt::ClearTables()
{
	memset(g_szItemExtText, 0, sizeof(g_szItemExtText));
	memset(g_dwItemExtValue2, 0, sizeof(g_dwItemExtValue2));
	memset(g_dwItemExtValue1, 0, sizeof(g_dwItemExtValue1));
	memset(g_btItemExtFlag, 0, sizeof(g_btItemExtFlag));
}

// dump 10D75290
int CItemExt::GetOptionBits(BYTE btValue)
{
	if ((btValue & 0x30) != 0)
	{
		return btValue & 0x30;
	}

	return btValue & 3;
}

// dump 10D752F0: the option lines of the item for the tooltip of the main (flag 0xFF: none); each call counts one
// line more in both counters of the main and starts a new list (CItemStaticOption, then the C2 FA:C2 options)
void CItemExt::ApplyTooltipOptions(BYTE* lpItem, int* lpLineCount1, int* lpLineCount2, BYTE btFlag)
{
	if (btFlag == 0xFF || lpItem == NULL)
	{
		return;
	}

	DWORD dwLineCount = static_cast<DWORD>(*lpLineCount1) + 1u;
	memcpy(lpLineCount1, &dwLineCount, sizeof(dwLineCount));
	dwLineCount = static_cast<DWORD>(*lpLineCount2) + 1u;
	memcpy(lpLineCount2, &dwLineCount, sizeof(dwLineCount));

	gItemStaticOption.GetLines().clear();

	if (gItemStaticOption.IsEnabled() != false)
	{
		if (gItemStaticOption.IsPrintRequirementNotice() != false)
		{
			gItemStaticOption.ApplyNotice(lpItem);
		}
		else
		{
			gItemStaticOption.ApplyNoNotice(lpItem);
		}
	}

	if (gExtendedOption.IsEnabled() != false)
	{
		gExtendedOption.AddLines(lpItem);
	}
}

// dump 10D755B0: entry iIndex (0..79) of the relocated tables; NULL text / -1 values keep the current ones
void CItemExt::SetItemText(int iIndex, const char* lpszText, int iValue1, int iValue2)
{
	if ((DWORD)iIndex >= MAX_ITEMEXT_TABLE)
	{
		return;
	}

	if (lpszText != NULL)
	{
		strncpy(g_szItemExtText[iIndex], lpszText, ITEMEXT_TABLE_TEXT);
	}

	if (iValue1 != -1)
	{
		g_dwItemExtValue1[iIndex] = iValue1;
	}

	if (iValue2 != -1)
	{
		g_dwItemExtValue2[iIndex] = iValue2;
	}
}

// dump 10D74650: "i;" for the bits 5..0 of the excellent byte (bit 5 -> 0 .. bit 0 -> 5), then "value;" for the three
// bytes of lpData that are not 0xFF (CItemSellSystem ExcCode)
std::string CItemExt::GetExcellentCode(BYTE btExcellent, BYTE* lpData)
{
	std::string Code = "";
	char szText[16];

	for (int i = 0, iBit = 5; iBit > -1; i++, iBit--)
	{
		if ((btExcellent & (1 << iBit)) == (1 << iBit))
		{
			sprintf_s(szText, "%d;", i);
			Code.append(szText, strlen(szText));
		}
	}

	for (int i = 0; i < 3; i++)
	{
		if (lpData[i] != 0xFF)
		{
			sprintf_s(szText, "%d;", lpData[i]);
			Code.append(szText, strlen(szText));
		}
	}

	return Code;
}

// dump 10D74870: option bits 0x10 / 0x20 -> tiers 3 / 4, the others keep their value
int CItemExt::GetSetTier(int iBits)
{
	if (iBits == 0x10)
	{
		return 3;
	}

	return (iBits == 0x20) ? 4 : iBits;
}

// dump 10D75420: positions 0xEC / 0xED / 0xEE -> slots 12 / 13 / 14, the others keep their value
int CItemExt::GetSlotKeyIndex(int iPos)
{
	switch (iPos)
	{
		case 0xEC:
			return 0x0C;

		case 0xED:
			return 0x0D;

		case 0xEE:
			return 0x0E;
	}

	return (BYTE)iPos;
}

typedef bool (__thiscall* tItemExtCheck)(void* lpItem, int iType);

static DWORD g_dwMuunSellNext = 0x00D6D366;		// dump 10D753C3: the original call of 0x960373.. (thiscall)
static DWORD g_dwMuunSlotSkip = 0x00962C7C;		// dump 10EDFB6C
static DWORD g_dwMuunSlotNext = 0x00962CC7;		// dump 10EDFB70
static DWORD g_dwMuunItemNext = 0x00966CBB;		// dump 10EDFB74
static DWORD g_dwMuunItemDone = 0x00966E30;		// dump 10EDFB78
static DWORD g_dwIsMuunStoreItem = (DWORD)&CItemExt::IsMuunStoreItem;
static DWORD g_dwIsMuunStoreSlot = (DWORD)&CItemExt::IsMuunStoreSlot;

// dump 10D75400 (jmp at 0x960673): slot type eax 0xB or a muun store slot -> 0x960678, the others 0x9606C3
static void __declspec(naked) MuunStoreSlotHook()
{
	__asm
	{
		CMP EAX, 0xB;
		JE SKIP;
		CALL DWORD PTR DS:[g_dwIsMuunStoreSlot];
		TEST AL, AL;
		JE NEXT;
	SKIP:
		JMP DWORD PTR DS:[g_dwMuunSlotSkip];
	NEXT:
		JMP DWORD PTR DS:[g_dwMuunSlotNext];
	}
}

// dump 10D753D0 (jmp at 0x9646B1): item [ebp - 0x34]; a muun item sold in the personal store goes to 0x96482C, the others
// repeat the replaced push [item + 0x10]
static void __declspec(naked) MuunStoreItemHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP - 0x34];
		CALL DWORD PTR DS:[g_dwIsMuunStoreItem];
		TEST AL, AL;
		JNE DONE;
		MOV EAX, DWORD PTR SS:[EBP - 0x34];
		PUSH DWORD PTR DS:[EAX + 0x10];
		JMP DWORD PTR DS:[g_dwMuunItemNext];
	DONE:
		JMP DWORD PTR DS:[g_dwMuunItemDone];
	}
}

// dump 10D754F0: C1 FA:A1 btPersonalStoreAllowMuunItems; the hooks are installed once
void CItemExt::SetPersonalStoreMuunItems(BYTE btValue)
{
	this->m_btVmOption[3] = btValue;

	if (btValue == 0 || this->m_bVmHooks == true)
	{
		return;
	}

	SetOp(0x00962977, ASM_CALL, (DWORD)&CItemExt::GetMuunSellValue);
	SetOp(0x00962993, ASM_CALL, (DWORD)&CItemExt::GetMuunSellValue);
	SetOp(0x009629F1, ASM_CALL, (DWORD)&CItemExt::GetMuunSellValue);
	SetOp(0x00962A0E, ASM_CALL, (DWORD)&CItemExt::GetMuunSellValue);
	SetOp(0x00962C77, ASM_JMP, (DWORD)&MuunStoreSlotHook);
	SetOp(0x00966CB5, ASM_JMP, (DWORD)&MuunStoreItemHook);

	this->m_bVmHooks = true;
}

// dump 10D75370 (call at 0x960373 / 0x96038F / 0x9603ED / 0x96040A, thiscall): with the muun items allowed, an item with the
// check 0xC gets the value of 0x7FF649 with the flag 0x10000 (-1 stays -1); otherwise the original 0xD596FF
int __fastcall CItemExt::GetMuunSellValue(BYTE* lpThis)
{
	if (gItemExt.m_btVmOption[3] == 1)
	{
		BYTE* lpItem = *(BYTE**)(lpThis + 8);

		if (lpItem != NULL && ((bool(__thiscall*)(BYTE*, int))0x0069C4F4)(lpItem, 0xC) != false)
		{
			lpItem = *(BYTE**)(lpThis + 8);
			void* lpObject = ((void*(__thiscall*)(void*))0x0069C3C9)(((void*(__cdecl*)())0x0080E58C)());
			int iValue = ((int(__thiscall*)(void*, BYTE*))0x00801A30)(lpObject, lpItem);

			return (iValue != -1) ? (iValue | 0x10000) : -1;
		}
	}

	return ((int(__thiscall*)(BYTE*))0x00D6D366)(lpThis);
}

// dump 10D73EC0 (stdcall): a muun store item, with the window of 0x7FA13F open and no item in 0x8071DC: 0x95F56B(item, 0)
bool __stdcall CItemExt::IsMuunStoreItem(BYTE* lpItem)
{
	if (gItemExt.m_btVmOption[3] == 0 || lpItem == NULL)
	{
		return false;
	}

	BYTE* lpWindow = ((BYTE*(__thiscall*)(void*))0x007FC526)(((void*(__cdecl*)())0x0080E58C)());

	if (lpWindow == NULL || ((bool(__thiscall*)(BYTE*))0x007F8236)(lpWindow) == false || ((int(__thiscall*)(BYTE*))0x008095C6)(lpWindow) != 0)
	{
		return false;
	}

	((void(__thiscall*)(BYTE*, BYTE*, int))0x00961B6F)(lpWindow, lpItem, 0);

	return true;
}

// dump 10D75250: the item of the selected slot (0x69C20A / 0x967446) has the check 0xC
bool CItemExt::IsMuunStoreSlot()
{
	if (gItemExt.m_btVmOption[3] == 0)
	{
		return false;
	}

	void* lpObject = ((void*(__thiscall*)(void*))0x0069C3DB)(((void*(__cdecl*)())0x0080E58C)());

	if (lpObject == NULL)
	{
		return false;
	}

	BYTE* lpItem = ((BYTE*(__thiscall*)(void*))0x00969A4A)(lpObject);

	return lpItem != NULL && ((bool(__thiscall*)(BYTE*, int))0x0069C4F4)(lpItem, 0xC) != false;
}

// dump 10D74000
void CItemExt::PatchMaxItemOption(BYTE btValue)
{
	MemSet(0x008206E3, btValue, 1);
}

// dump 10D742A0
void CItemExt::PatchWeaponSocketLimit(BYTE btValue)
{
	MemSet(0x008EF20B, btValue, 1);
}

// dump 10D754B0
void CItemExt::PatchErrtelRankUp()
{
	MemSet(0x008B7878, 5, 1);
	MemSet(0x008B7AFC, 5, 1);
	MemSet(0x008B7CED, 5, 1);
	MemSet(0x008B1F30, 5, 1);
}

// dump 10D73F20
void CItemExt::PatchRepairLuckyItem()
{
	MemSet(0x008221F1, ASM_NOP, 2);
	MemSet(0x00824B5E, ASM_NOP, 2);
}

// dump 10D73F50
void CItemExt::PatchSpellStoneMixAll()
{
	MemSet(0x00A83DC2, ASM_NOP, 6);
}

// dump 10D742C0
void CItemExt::PatchSpellStone(BYTE btCount0, BYTE btCount1, BYTE btCount2, BYTE btCount3, BYTE btMinLevel, BYTE btMinOption)
{
	SetByte(0x00A83E90, btCount0);
	SetByte(0x00A83FBC, btCount1);
	SetByte(0x00A840F4, btCount2);
	SetByte(0x00A84226, btCount3);
	SetByte(0x00A83DD5, btMinLevel);
	SetByte(0x00A83DEC, btMinOption);
	SetByte(0x00A85F0D, btMinLevel);
	SetByte(0x00A85F16, btMinOption);
	SetByte(0x00A85F30, btMinLevel);
	SetByte(0x00A85F39, btMinOption);
	SetByte(0x00A85F53, btMinLevel);
	SetByte(0x00A85F5C, btMinOption);
}

// dump 10D73FB0
void CItemExt::PatchTOCAWithTOL()
{
	MemSet(0x00A8F460, ASM_JMPS, 1);
	MemSet(0x00A8F3D7, ASM_NOP, 2);
}

// dump 10D73F70
void CItemExt::PatchETOCAWithETOL()
{
	MemSet(0x00A8FA9D, ASM_JMPS, 1);
	MemSet(0x00A8FA33, ASM_JMPS, 1);
}

// dump 10D73FA0
void CItemExt::PatchSameEnhancedOption()
{
	ForceJump(0x008B511C);
}

// dump 10D73FE0
void CItemExt::PatchExpPotionAnyChangeUp()
{
	MemSet(0x00806A18, ASM_JMPS, 1);
}

// dump 10D752B0
bool CItemExt::IsItemFlag2(BYTE* lpItem)
{
	return ((tItemExtCheck)MAIN_ITEM_CHECK)(lpItem, 2);
}

// dump 10D75120
bool CItemExt::IsItemFlag2Range(BYTE* lpItem)
{
	return ((BYTE(__thiscall*)(void*, int))MAIN_ITEM_CHECK)(lpItem, 2) == 1 && (static_cast<unsigned int>(*(int*)(lpItem + 0x10)) - 0x2827u) <= 3;
}

// dump 10D751D0
bool CItemExt::IsItemCheck19And2B(BYTE* lpItem)
{
	return ((tItemExtCheck)MAIN_ITEM_CHECK2)(lpItem, 0x19) != false && ((tItemExtCheck)0x006C5914)(lpItem, 0x2B) != false;
}

// dump 10D75200: the full type must be 0x0C and its index (type % 512) 0x90 / 0x91 / 0x94 / 0x1F9..0x1FC, as in the
// dump (with type 0x0C the index is 0x0C, so it is always false)
bool CItemExt::IsItemType12Group(BYTE* lpItem)
{
	int iType = *(int*)(lpItem + 0x10);
	int iIndex = iType % 512;

	if (iType != 0x0C)
	{
		return false;
	}

	return (iIndex >= 0x90 && iIndex <= 0x91) || iIndex == 0x94 || (unsigned int)(iIndex - 0x1F9) <= 3;
}

// dump 10D751A0
bool CItemExt::IsItemCheckCOwner(BYTE* lpItem)
{
	if (((tItemExtCheck)MAIN_ITEM_CHECK2)(lpItem, 0xC) == false)
	{
		return false;
	}

	return (BYTE)((*(BYTE**)lpItem)[0x251] - 0x3F) <= 3;
}

// dump 10D752C0
bool CItemExt::IsItemCheckCAnd0(BYTE* lpItem)
{
	return ((tItemExtCheck)MAIN_ITEM_CHECK2)(lpItem, 0xC) != false && ((tItemExtCheck)0x006C5914)(lpItem, 0) != false;
}

// dump 10D75050
bool CItemExt::IsItemCheck1C(BYTE* lpItem)
{
	return ((tItemExtCheck)MAIN_ITEM_CHECK2)(lpItem, 0x1C);
}

// dump 10D75150
bool CItemExt::IsItemCheck2D(BYTE* lpItem)
{
	tItemExtCheck C = (tItemExtCheck)MAIN_ITEM_CHECK2;

	return C(lpItem, 0x2D) || C(lpItem, 0x2F) || C(lpItem, 0x30) || C(lpItem, 0x31) || C(lpItem, 0x38);
}

// dump 10D75060: item 0x1A25 never; with flag 2 only the 0x2827..0x282A items with one of the bits 0..6 of +0x3A;
// otherwise the bits 0..6 of +0x3A, or (when none of the checks of the main matches) a slot of +0x73..+0x75 in use
bool CItemExt::HasExtraOptions(BYTE* lpItem)
{
	bool bResult = false;

	if (*(int*)(lpItem + 0x10) == 0x1A25)
	{
		return false;
	}

	if (IsItemFlag2(lpItem) != false)
	{
		if (IsItemFlag2Range(lpItem) == true && (lpItem[0x3A] & 0x7F) != 0)
		{
			return true;
		}

		return false;
	}

	if (IsItemCheck19And2B(lpItem) == false && IsItemType12Group(lpItem) == false && IsItemCheckCOwner(lpItem) == false && IsItemCheckCAnd0(lpItem) == false && IsItemCheckCOwner(lpItem) == false && IsItemCheck1C(lpItem) == false)
	{
		for (int i = 0; i < 3; i++)
		{
			if (lpItem[0x73 + i] != 0xFF)
			{
				bResult = true;
				break;
			}
		}
	}

	if ((lpItem[0x3A] & 0x7F) != 0)
	{
		return true;
	}

	return bResult;
}

// dump 10D74780: bits 0..5 of +0x3A, plus the slots +0x73..+0x75 in use (0xFF free, and 0xFE too for the
// 0x2827..0x282A items)
int CItemExt::CountExtraOptions(BYTE* lpItem)
{
	if (HasExtraOptions(lpItem) == false)
	{
		return 0;
	}

	int iCount = 0;

	for (int i = 0; i < 6; i++)
	{
		iCount += (lpItem[0x3A] >> i) & 1;
	}

	bool bRange = IsItemFlag2Range(lpItem);

	for (int i = 0; i < 3; i++)
	{
		BYTE btSlot = lpItem[0x73 + i];

		if (btSlot != 0xFF && (bRange == false || btSlot != 0xFE))
		{
			iCount++;
		}
	}

	return iCount;
}

// dump 10D74830: 1 + the fields (byte 3 >> 3) & 7 and byte 3 & 7 that are 0..4 (0 without data)
int CItemExt::CountSlotBits(BYTE* lpData)
{
	if (lpData == NULL)
	{
		return 0;
	}

	BYTE btLow = lpData[3] & 7;
	BYTE btHigh = (lpData[3] >> 3) & 7;
	int iCount = 1;

	for (BYTE i = 0; i <= 4; i++)
	{
		iCount += (btHigh == i) + (btLow == i);
	}

	return iCount;
}

// dump 10D74510: socket option of the slot (0xFF none / 0xFE empty when its bits of +0x3B / +0x3A are clear)
WORD CItemExt::GetSocketOption(int iSlot, BYTE btValue, BYTE btValue3B, BYTE btValue3A)
{
	static const BYTE btCheck[5] = { 0xC0, 0x48, 0x12, 0x03, 0x48 };	// dump 10D74532..10D745FE
	static const BYTE btBits[5] = { 0xC0, 0x30, 0x0C, 0x03, 0x30 };
	static const BYTE btShift[5] = { 2, 4, 6, 8, 4 };
	iSlot = static_cast<BYTE>(iSlot);
	if ((unsigned int)iSlot > 4)
	{
		return 0;
	}

	BYTE btSource = (iSlot == 4) ? btValue3A : btValue3B;
	bool bSet = (btSource & btCheck[iSlot]) != 0;

	if (btValue == 0xFF && bSet == false)
	{
		return 0xFF;
	}

	if (btValue == 0xFE && bSet == false)
	{
		return 0xFE;
	}

	return (WORD)(((btSource & btBits[iSlot]) << btShift[iSlot]) | btValue);
}

// dump 10D748B0
int CItemExt::CountSocketOptions(BYTE* lpData, BYTE btValue3B, BYTE btValue3A)
{
	int iCount = 0;

	for (int i = 0; i < 5; i++)
	{
		if (GetSocketOption(i, lpData[i], btValue3B, btValue3A) != 0xFF)
		{
			iCount++;
		}
	}

	return iCount;
}

// dump 10D749A0: every inline clear of the main -> call ClearTables + NOPs (0x23 bytes at 0x149B284 / 0xC58370,
// 0x48 at the others), then the references of the main to its four tables point to the tables of the DLL
void CItemExt::RelocateTables()
{
	ClearTables();

	for (int i = 0; i < MAX_ITEMEXT_RELOCATE; i++)
	{
		DWORD dwAddr = this->m_dwRelocate[i];

		SetOp(dwAddr, ASM_CALL, (DWORD)&CItemExt::ClearTables);
		MemSet(dwAddr + 5, ASM_NOP, (dwAddr == 0x014C3E2D || dwAddr == 0x00C6BFEB) ? 0x23 : 0x48);
	}

	CMainPatch::ReplaceAddress(0x0B92F7E0, (DWORD)g_szItemExtText);
	CMainPatch::ReplaceAddress(0x0B932058, (DWORD)g_dwItemExtValue1);
	CMainPatch::ReplaceAddress(0x0B931FB8, (DWORD)g_dwItemExtValue2);
	CMainPatch::ReplaceAddress(0x0B9320F8, (DWORD)g_btItemExtFlag);
}

// dump 10D743C0: replaces 0xA3D2A2 (item check of the main)
bool __fastcall CItemExt::IsExtendedItem(void* lpItem)
{
	typedef bool (__thiscall* tCheck)(void* lpItem, int iType);
	typedef bool (__thiscall* tItemCall)(void* lpItem);

	tCheck lpCheck = (tCheck)MAIN_ITEM_CHECK;

	if (lpCheck(lpItem, 4) != false && gItemExt.m_btVmOption[2] == 1)
	{
		return true;
	}

	if (lpCheck(lpItem, 1) != false || lpCheck(lpItem, 6) != false || lpCheck(lpItem, 8) != false || lpCheck(lpItem, 3) != false || lpCheck(lpItem, 7) != false || lpCheck(lpItem, 5) != false)
	{
		return true;
	}

	return ((tItemCall)0x00A40696)(lpItem) != false || ((tItemCall)0x00A406CB)(lpItem) != false;
}

// dump 10D74890: slot entry of the socket window script (0x1C bytes from +0x7C)
BYTE* CItemExt::GetSlot(BYTE* lpScript, int iSlot)
{
	return *(BYTE**)(lpScript + 0x7C) + iSlot * 0x1C;
}

// dump 10D75590
void CItemExt::SetSlotDisable(BYTE* lpScript, int iSlot, bool bDisable)
{
	GetSlot(lpScript, iSlot)[0x14] = bDisable;
}

// dump 10D75450: slot iSlot enabled when one of iFrom..iTo - 1 has +0x18 == 0
bool CItemExt::UpdateSlotGroup(BYTE* lpScript, int iFrom, int iTo, int iSlot)
{
	bool bResult = false;

	for (int i = iFrom; i < iTo; i++)
	{
		if (*(DWORD*)(GetSlot(lpScript, i) + 0x18) == 0)
		{
			bResult = true;
		}
	}

	SetSlotDisable(lpScript, iSlot, bResult);
	return bResult;
}

// dump 10D74ED0 (replaces 0x995A44, [Test] Key1): slot unlocks by the level of the hero, then SetSlotDecoEffect of the
// slots 0..40 that changed (1 / 2 unlocked: slots 0..3 / the others, 0 locked)
bool __fastcall CItemExt::UpdateSlotDecoEffect(BYTE* lpScript)
{
	if (lpScript != g_lpSlotDecoScript)
	{
		memset(g_btSlotDecoState, 0, sizeof(g_btSlotDecoState));
		g_lpSlotDecoScript = lpScript;
	}

	int iLevel = gCharacterInfo.GetEffectiveLevel(); // dump 10D568FA -> 10CFAC30

	for (int i = 0; i < 0x23; i++)
	{
		SetSlotDisable(lpScript, i, true);
	}

	for (int i = 0, iStep = 0; iStep <= 200; i++, iStep += 100)
	{
		// Native ADD32 wraps before the signed level comparison.
		DWORD dwThreshold = *(DWORD*)MAIN_SLOT_BASE_LEVEL + (DWORD)iStep;
		int iThreshold;
		memcpy(&iThreshold, &dwThreshold, sizeof(iThreshold));

		if (iLevel >= iThreshold)
		{
			SetSlotDisable(lpScript, i, false);
		}
	}

	SetSlotDisable(lpScript, 3, false);

	int iBase = *(int*)MAIN_SLOT_BASE_LEVEL;

	if (iLevel >= iBase)
	{
		// Native SUB32 wraps before the signed division by 50.
		DWORD dwDifference = (DWORD)iLevel - (DWORD)iBase;
		int iDifference;
		memcpy(&iDifference, &dwDifference, sizeof(iDifference));
		int iCount = (iDifference / 50 + 1) * 5;

		if (iCount > 45)
		{
			iCount = 45;
		}

		for (int i = 0; i < iCount; i++)
		{
			SetSlotDisable(lpScript, i + 5, false);
		}
	}

	UpdateSlotGroup(lpScript, 5, 10, 0x23);
	UpdateSlotGroup(lpScript, 10, 15, 0x24);
	UpdateSlotGroup(lpScript, 15, 20, 0x25);
	UpdateSlotGroup(lpScript, 20, 25, 0x26);
	UpdateSlotGroup(lpScript, 25, 30, 0x27);

	bool bResult = UpdateSlotGroup(lpScript, 30, 35, 0x28);

	for (int i = 0; i < MAX_SLOT_DECO; i++)
	{
		BYTE btEffect = (GetSlot(lpScript, i)[0x14] != 0) ? 0 : ((i < 4) ? 2 : 1);

		if (g_btSlotDecoState[i] == btEffect + 1)
		{
			continue;
		}

		if (((int(__cdecl*)(void*, const char*, const char*, ...))MAIN_LUA_CALL)(lpScript, "SetSlotDecoEffect", "%d %d", i, btEffect) != 0)
		{
			g_btSlotDecoState[i] = btEffect + 1;
		}
	}

	return bResult;
}
