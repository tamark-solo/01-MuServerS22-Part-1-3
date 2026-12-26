//////////////////////////////////////////////////////////////////////
// ItemSellSystem.h
// S22 shop prices in other coins, dump IGC.dll 22.1.1.0 T4: RTTI CItemSellSystem (vftable 10E86A48), object 10F9A618
// (0xF8 bytes).
//
// Load (10D3A200): Data\Local\ItemPriceSystem.bmd (XML, the 32 byte XOR of the .bmd files; missing -> message and
// exit, corrupted -> nothing loaded): <ItemSell Enable SellOptionSpec> items (Cat, Index, Level, CoinType, CoinValue,
// PriceMode, ExcOption, SetOption, ExcCode, SetTier, SocketCount), <ItemBuy Enable> items (Cat, Index, ItemMinLevel,
// ItemMaxLevel, CoinType, CoinValue, PriceMode) and <Strings><String Id Text> (Id 0..5: coin names, 4 = sell price
// format, 5 = buy price format). The item lists are read only when their Enable is set.
// InitHook (10D3A190): call at 0xC91252 of the shop price text of the main -> 10D3A1B0: the first matching item writes
// "<format> <price> <coin>" into the entry 0 of the CItemExt text table (10D755B0) and the main goes on at 0xC913DC;
// without a match the main goes on at 0xC9135C (buy) / 0xC9133E (sell).
// The buy check does not use ItemMinLevel / ItemMaxLevel (the dump only compares Cat / Index).
#ifndef ITEMSELLSYSTEM_H
#define ITEMSELLSYSTEM_H

#define ITEMSELLSYSTEM_FILE			".\\Data\\Local\\ItemPriceSystem.bmd"	// dump 10E86898
#define MAX_ITEMSELL_STRING			6		// dump 10D3A930: Id 0..5
#define ITEMSELL_STRING_TEXT		0x1E	// dump 10D3A965: strcpy_s size of a text
#define ITEMSELL_STRING_SELL		4		// dump 10D3A152: +0xB4 = text of the string 4
#define ITEMSELL_STRING_BUY			5		// dump 10D39EB5: +0xD8 = text of the string 5
#define ITEMSELL_PRICE_TEXT			100		// dump 10D39E20 / 10D39F00: price text buffer
#define ITEMSELL_LEVEL_ANY			0xFFFF	// Level -1

#define MAIN_ITEM_PRICE_HOOK		0x00CA4EDB	// call replaced by 10D3A1B0
#define MAIN_ITEM_PRICE_SELL_NEXT	0x00CA4FC7	// dump 10EDF95C
#define MAIN_ITEM_PRICE_BUY_NEXT	0x00CA4EE5	// dump 10EDF960; 0x00CA4FE5 is the text of the selling price, a third of the price
#define MAIN_ITEM_PRICE_FOUND		0x00CA5065	// dump 10EDF964

enum eItemSellMode
{
	ITEMSELL_MODE_BUY = 0,		// 10D39E20 ([ebp + 0x14] == 1 in the main)
	ITEMSELL_MODE_SELL = 1,		// 10D39F00
};

// <ItemSell><Item> (dump 0x2C bytes, vector at +0x04)
struct ITEM_SELL_INFO
{
	BYTE Cat;				// +0x00
	WORD Index;				// +0x02
	WORD Level;				// +0x04 ITEMSELL_LEVEL_ANY for any level
	BYTE CoinType;			// +0x06 string of the coin name
	int CoinValue;			// +0x08
	bool PriceMode;			// +0x0C false: multiplied by the durability of overlap items (owner +0x2AF)
	BYTE ExcOption;			// +0x0D minimum of excellent options / with SellOptionSpec 1: compare ExcCode
	BYTE SetOption;			// +0x0E ancient item needed
	std::string ExcCode;	// +0x10 "X;X;...;" (CItemExt::GetExcellentCode)
	BYTE SetTier;			// +0x28 with SellOptionSpec 1 (CItemExt::GetSetTier)
	BYTE SocketCount;		// +0x29 minimum of socket options
};

// <ItemBuy><Item> (dump 0x14 bytes, vector at +0x10)
struct ITEM_BUY_INFO
{
	BYTE Cat;				// +0x00
	WORD Index;				// +0x02
	WORD ItemMinLevel;		// +0x04 not read
	WORD ItemMaxLevel;		// +0x06 not read
	BYTE CoinType;			// +0x08
	int CoinValue;			// +0x0C
	bool PriceMode;			// +0x10
};

// <Strings><String> (dump 0x24 bytes at +0x20)
struct ITEM_SELL_STRING
{
	int Id;					// +0x00
	char Text[0x20];		// +0x04 ITEMSELL_STRING_TEXT bytes copied
};

class CItemSellSystem
{
public:
	CItemSellSystem();			// dump 10D39C10
	virtual ~CItemSellSystem();	// dump 10D39D80 (scalar deleting 10D39DF0)

	void Init();				// dump 10D3A1F0
	void InitHook();			// dump 10D3A190
	void Load();				// dump 10D3A200
	bool SetSellPriceText(BYTE* lpItem);	// dump 10D39F00
	bool SetBuyPriceText(BYTE* lpItem);		// dump 10D39E20

	static int CheckItemPrice(BYTE* lpItem, int iMode);	// dump 10D3AA30

private:
	static int GetItemPrice(BYTE* lpItem, int iCoinValue, bool bPriceMode);	// integration helper of 10D39E20 / 10D39F00
	void SetPriceText(int iFormat, int iPrice, BYTE btCoinType);			// integration helper of 10D39E20 / 10D39F00

	std::vector<ITEM_SELL_INFO> m_Sell;					// +0x04
	std::vector<ITEM_BUY_INFO> m_Buy;					// +0x10
	bool m_bSellEnable;									// +0x1C <ItemSell Enable>
	bool m_bSellOptionSpec;								// +0x1D <ItemSell SellOptionSpec>
	bool m_bBuyEnable;									// +0x1E <ItemBuy Enable>
	ITEM_SELL_STRING m_String[MAX_ITEMSELL_STRING];		// +0x20
};

extern CItemSellSystem gItemSellSystem;	// dump 10F9A618
#endif
