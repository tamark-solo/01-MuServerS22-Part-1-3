//////////////////////////////////////////////////////////////////////
// LuaBag.cpp
#include "stdafx.h"
#include "LuaBag.h"
#include "LuaApi.h"
#include "configread.h"
#include "MuunSystem.h"
#include "BagManager.h"
#include "DSProtocol.h"
#include "ItemDropControl.h"
#include "TLog.h"
#include "ItemSocketOptionSystem.h"
#include "WingCoreSystem.h"
#include "PentagramMixSystem.h"
#include "PentagramSystem.h"
#include "PeriodItemEx.h"

CLuaBag gLuaBag;

// ---------------------------------------------------------------- BagItem / BagItemResult userdata

static const LUA_API_FIELD LuaBagItemFields[] =
{
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, ItemType),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, ItemIndex),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, ItemMinLevel),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, ItemMaxLevel),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, Durability),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, Skill),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, Luck),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, Option),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, Anc),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, Socket),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, Elemental),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, MuunEvolutionItemType),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, MuunEvolutionItemIndex),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, KindA),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, Duration),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM, ErrtelRank),
	{ NULL, 0 },
};

static int LuaBagItem_GetExc(lua_State * L) { return LuaApi_GetArray(L, LUA_BAG_ITEM_TYPE, offsetof(LUA_BAG_ITEM, Exc), MAX_BAG_ITEM_EXC); }
static int LuaBagItem_GetSocket(lua_State * L) { return LuaApi_GetArray(L, LUA_BAG_ITEM_TYPE, offsetof(LUA_BAG_ITEM, SocketOption), MAX_BAG_ITEM_SOCKET); }
static int LuaBagItem_GetOptSlot(lua_State * L) { return LuaApi_GetArray(L, LUA_BAG_ITEM_TYPE, offsetof(LUA_BAG_ITEM, OptSlot), MAX_BAG_ITEM_OPTSLOT); }

static const luaL_Reg LuaBagItemMethods[] =
{
	{ "GetExc",			LuaBagItem_GetExc },
	{ "GetSocket",		LuaBagItem_GetSocket },
	{ "GetOptSlot",		LuaBagItem_GetOptSlot },
	{ NULL,				NULL },
};

static const LUA_API_FIELD LuaBagItemResultFields[] =
{
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, MapNumber),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, X),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, Y),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, ItemNum),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, ItemLevel),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, ItemDurability),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, LootIndex),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, Duration),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, Option1),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, Option2),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, Option3),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, SetOption),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, IsSocket),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, IsElemental),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, MuunEvolutionItemNum),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, ErrtelRank),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, UseGremoryCase),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, GremoryCaseType),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, GremoryCaseGiveType),
	LUA_API_FIELD_DEF(LUA_BAG_ITEM_RESULT, GremoryCaseReceiptDuration),
	{ NULL, 0 },
};

static int LuaBagItemResult_GetExc(lua_State * L) { return LuaApi_GetArray(L, LUA_BAG_ITEM_RESULT_TYPE, offsetof(LUA_BAG_ITEM_RESULT, Exc), MAX_BAG_ITEM_EXC); }
static int LuaBagItemResult_SetExc(lua_State * L) { return LuaApi_SetArray(L, LUA_BAG_ITEM_RESULT_TYPE, offsetof(LUA_BAG_ITEM_RESULT, Exc), MAX_BAG_ITEM_EXC); }
static int LuaBagItemResult_GetSocket(lua_State * L) { return LuaApi_GetArray(L, LUA_BAG_ITEM_RESULT_TYPE, offsetof(LUA_BAG_ITEM_RESULT, Socket), MAX_BAG_ITEM_SOCKET); }
static int LuaBagItemResult_SetSocket(lua_State * L) { return LuaApi_SetArray(L, LUA_BAG_ITEM_RESULT_TYPE, offsetof(LUA_BAG_ITEM_RESULT, Socket), MAX_BAG_ITEM_SOCKET); }
static int LuaBagItemResult_GetOptSlot(lua_State * L) { return LuaApi_GetArray(L, LUA_BAG_ITEM_RESULT_TYPE, offsetof(LUA_BAG_ITEM_RESULT, OptSlot), MAX_BAG_ITEM_OPTSLOT); }
static int LuaBagItemResult_SetOptSlot(lua_State * L) { return LuaApi_SetArray(L, LUA_BAG_ITEM_RESULT_TYPE, offsetof(LUA_BAG_ITEM_RESULT, OptSlot), MAX_BAG_ITEM_OPTSLOT); }

static const luaL_Reg LuaBagItemResultMethods[] =
{
	{ "GetExc",			LuaBagItemResult_GetExc },
	{ "SetExc",			LuaBagItemResult_SetExc },
	{ "GetSocket",		LuaBagItemResult_GetSocket },
	{ "SetSocket",		LuaBagItemResult_SetSocket },
	{ "GetOptSlot",		LuaBagItemResult_GetOptSlot },
	{ "SetOptSlot",		LuaBagItemResult_SetOptSlot },
	{ NULL,				NULL },
};

static void InitBagItemResult(LUA_BAG_ITEM_RESULT & Result)
{
	memset(&Result, 0, sizeof(Result));

	for (int i = 0; i < MAX_BAG_ITEM_EXC; i++) Result.Exc[i] = -1;
	for (int i = 0; i < MAX_BAG_ITEM_SOCKET; i++) Result.Socket[i] = -1;
	for (int i = 0; i < MAX_BAG_ITEM_OPTSLOT; i++) Result.OptSlot[i] = -1;
}

static int LuaBagItemResult_New(lua_State * L)
{
	LUA_BAG_ITEM_RESULT Result;
	InitBagItemResult(Result);
	LuaApi_PushUserData(L, LUA_BAG_ITEM_RESULT_TYPE, &Result, sizeof(Result));
	return 1;
}

static const luaL_Reg LuaBagItemResultFuncs[] =
{
	{ "new",			LuaBagItemResult_New },
	{ NULL,				NULL },
};

// ---------------------------------------------------------------- ItemBag table

// ItemBag.Add(BagType, ItemID/EventID, ItemLevel, 'FileName') with the S22 bag type numbers
// S22 IGC.GameServer_R_dump.exe sub_1400C3910: ItemBag.Add (CBagManager::AddItemBag)
static int LuaItemBag_Add(lua_State * L)
{
	int iScriptType = (int)luaL_checkinteger(L, 1);
	int iParam1 = (int)luaL_checkinteger(L, 2);
	int iParam2 = (int)luaL_checkinteger(L, 3);
	const char * szFileName = luaL_checkstring(L, 4);
	int iBagType = -1;

	switch (iScriptType)
	{
		case ITEMBAG_SCRIPT_DROP:		iBagType = BAG_COMMON;		break;
		case ITEMBAG_SCRIPT_INVENTORY:	iBagType = BAG_INVENTORY;	break;
		case ITEMBAG_SCRIPT_MONSTER:	iBagType = BAG_MONSTER;		break;
		case ITEMBAG_SCRIPT_EVENT:		iBagType = BAG_EVENT;		break;
	}

	if (iBagType == -1)
	{
		g_Log.AddC(TColor::Red, "[ItemBag] Unknown bag type %d (%s)", iScriptType, szFileName);
		return 0;
	}

	g_BagManager.AddItemBag(iBagType, iParam1, iParam2, szFileName);
	return 0;
}

// ItemBag.CreateItem(aIndex, BagItemResult). aIndex nil is 0 as the sol2 int of the dump: MonsterBagItemDrop of ItemBagScript.lua
// passes the undefined global aIndex (its drop goes to the map and LootIndex keeps the looter)
static int LuaItemBag_CreateItem(lua_State * L)
{
	int aIndex = (int)lua_tointeger(L, 1);
	LUA_BAG_ITEM_RESULT * lpResult = (LUA_BAG_ITEM_RESULT *)luaL_checkudata(L, 2, LUA_BAG_ITEM_RESULT_TYPE);

	lua_pushboolean(L, CLuaBag::CreateResultItem(aIndex, *lpResult));
	return 1;
}

// ItemBag.Use(playerIndex, bagType, param1, param2): gives the player the items of that bag (Enums.ItemBagType)
// S22 IGC.GameServer_R_dump.exe sub_1400C3980: ItemBag.Use (CBagManager::SearchAndUseBag)
static int LuaItemBag_Use(lua_State * L)
{
	int aIndex = (int)luaL_checkinteger(L, 1);
	int iScriptType = (int)luaL_checkinteger(L, 2);
	int iParam1 = (int)luaL_optinteger(L, 3, 0);
	int iParam2 = (int)luaL_optinteger(L, 4, 0);
	int iBagType = -1;

	switch (iScriptType)
	{
		case ITEMBAG_SCRIPT_DROP:		iBagType = BAG_COMMON;		break;
		case ITEMBAG_SCRIPT_INVENTORY:	iBagType = BAG_INVENTORY;	break;
		case ITEMBAG_SCRIPT_MONSTER:	iBagType = BAG_MONSTER;		break;
		case ITEMBAG_SCRIPT_EVENT:		iBagType = BAG_EVENT;		break;
	}

	if (iBagType == -1 || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		lua_pushboolean(L, false);
		return 1;
	}

	lua_pushboolean(L, g_BagManager.SearchAndUseBag(aIndex, iBagType, iParam1, iParam2));
	return 1;
}

static const luaL_Reg LuaItemBagFuncs[] =
{
	{ "Add",			LuaItemBag_Add },
	{ "CreateItem",		LuaItemBag_CreateItem },
	{ "Use",			LuaItemBag_Use },
	{ NULL,				NULL },
};

// BagItem / BagItemResult types and the ItemBag table, in every Lua context (LuaApi_RegisterCommon)
void LuaBag_RegisterApi(lua_State * L)
{
	LuaApi_RegisterUserType(L, LUA_BAG_ITEM_TYPE, LuaBagItemFields, LuaBagItemMethods);
	LuaApi_RegisterUserType(L, LUA_BAG_ITEM_RESULT_TYPE, LuaBagItemResultFields, LuaBagItemResultMethods);

	lua_newtable(L);
	luaL_setfuncs(L, LuaBagItemResultFuncs, 0);
	lua_setglobal(L, LUA_BAG_ITEM_RESULT_TYPE);

	lua_newtable(L);
	luaL_setfuncs(L, LuaItemBagFuncs, 0);
	lua_setglobal(L, "ItemBag");
}

// ---------------------------------------------------------------- CLuaBag

CLuaBag::CLuaBag() : m_Lua(true)
{
}

CLuaBag::~CLuaBag()
{
}

void CLuaBag::Init()
{
	this->m_Lua.DoFile(g_ConfigRead.GetPath(ITEMBAG_SCRIPT_FILE));	// ItemBag / BagItem: MULua::Create (LuaApi_RegisterCommon)
}

void CLuaBag::LoadItemBag()
{
	this->m_Lua.Generic_Call("LoadItemBag", ">");
}

void CLuaBag::MakeLuaBagItem(BAG_ITEM * lpItem, LUA_BAG_ITEM & LuaItem)
{
	LuaItem.ItemType = lpItem->btItemType;
	LuaItem.ItemIndex = lpItem->wItemIndex;
	LuaItem.ItemMinLevel = lpItem->btItemMinLevel;
	LuaItem.ItemMaxLevel = lpItem->btItemMaxLevel;
	LuaItem.Durability = lpItem->btItemDur;
	LuaItem.Skill = lpItem->btIsSkill;
	LuaItem.Luck = lpItem->btIsLuck;
	LuaItem.Option = lpItem->btIsOption;
	LuaItem.Anc = lpItem->btIsSetItem;
	LuaItem.Socket = lpItem->btIsSocketItem;
	LuaItem.Elemental = lpItem->btIsElementalItem;
	LuaItem.MuunEvolutionItemType = (char)lpItem->btMuunEvolutionItemType;
	LuaItem.MuunEvolutionItemIndex = (short)lpItem->wMuunEvolutionItemIndex;
	LuaItem.Duration = lpItem->dwDuration;
	LuaItem.ErrtelRank = lpItem->iErrtelRank;

	int iItemNum = ITEMGET(lpItem->btItemType, lpItem->wItemIndex);
	LuaItem.KindA = IsItem(iItemNum) ? ItemAttribute[iItemNum].ItemKindA : 0;

	memcpy(LuaItem.Exc, lpItem->iExc, sizeof(LuaItem.Exc));
	memcpy(LuaItem.SocketOption, lpItem->iSocketOption, sizeof(LuaItem.SocketOption));
	memcpy(LuaItem.OptSlot, lpItem->iOptSlot, sizeof(LuaItem.OptSlot));
}

// S22 IGC.GameServer_R_dump.exe sub_1400C39A0 (LuaCreateItemBagItem), the item part: the main attribute starts at 0xFF, the sockets
// and option slots empty (0xFF), and the item kind decides, in the dump order:
// - socket items (IsEnableSocketItem): IsSocket -2 draws the count (GetMakeSocketSlotCount), else the count (3 at most for the socket
//   necklaces, 1406BE200; outside 0..5 logged and 1) opens the first slots (0xFE); then the excellent options (1404E1890)
// - pentagrams (1405BC520): -2 rolls the slots (1405BE340), else the count as above; the element | 0x10; the mastery pentagrams
//   (1405BC590) open rand() % (n + 1) option slots, n = max(min(OptSlot[1], 4), OptSlot[0]), the first in the set option byte
// - errtels (1405BC610): 1405C30B0 options by rank, else element | 0x10 and no options
// - mithril (1405BC740): element | 0x10; stones of evolution: the Muun in sockets 0 / 1, attribute 0; Muuns: the rank, and a
//   Duration becomes the expiry date (14043A220)
// - earrings, graded / core wings, guardians, artifacts and legendary weapons (MakeBagSpecialOption, the Exc tokens), wing core
//   items (-2 random / -3;X X options), else the excellent options
// The Lua Socket[] values are not read by the dump (its bags give the slots by count) nor OptSlot[] out of the mastery pentagrams.
void CLuaBag::ResolveResult(const LUA_BAG_ITEM_RESULT & Result, BAG_RESULT_ITEM & Item)
{
	int iType = Result.ItemNum;
	int Option1 = Result.Option1;
	int Option2 = Result.Option2;
	int iSocketCount = Result.IsSocket;

	Item.iType = iType;
	Item.btLevel = Result.ItemLevel;
	Item.btDurability = Result.ItemDurability;
	Item.btOption3 = Result.Option3;
	Item.btNewOption = 0;
	Item.btSetOption = Result.SetOption;
	Item.btSocketCount = 0;
	Item.bPentagramNoSlots = false;
	Item.bExcSlot = false;
	Item.btMainAttribute = 0xFF;
	Item.iMuunEvolutionItemNum = Result.MuunEvolutionItemNum;
	Item.iDuration = Result.Duration;
	memset(Item.btSocketOption, 0xFF, sizeof(Item.btSocketOption));
	memset(Item.btOptSlot, 0xFF, sizeof(Item.btOptSlot));

	if (g_SocketOptionSystem.IsEnableSocketItem(iType) == true)
	{
		if (iSocketCount == -2)
		{
			iSocketCount = g_SocketOptionSystem.GetMakeSocketSlotCount(iType);
		}
		else
		{
			if (g_SocketOptionSystem.GetSlotCount(iType) == 3 && iSocketCount > 3)	// 1406BE200
			{
				iSocketCount = 3;
			}

			if ((unsigned int)iSocketCount > MAX_SOCKET_OPTION)
			{
				g_Log.Add("[LuaCreateItemBagItem] Invalid iSocketCount, set to 1");
				iSocketCount = 1;
			}
		}

		iSocketCount = max(0, min(iSocketCount, MAX_SOCKET_OPTION));
		memset(Item.btSocketOption, 0xFE, iSocketCount);
		Item.btSocketCount = iSocketCount;
		Item.btNewOption = g_ItemDropControl.MakeBagExcOption(Result.Exc, MAX_BAG_ITEM_EXC, iType, Option1, Option2, Item.btSocketOption);	// 1404E1890
	}
	else if (g_PentagramSystem.IsKindPentagram(iType) == true)
	{
		if (iSocketCount == -2)
		{
			BYTE btEnableSlot[MAX_SOCKET_OPTION] = { 0, 0, 0, 0, 0 };

			g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iType);	// 1405BE340

			for (int i = 0; i < MAX_SOCKET_OPTION; i++)
			{
				Item.btSocketOption[i] = (btEnableSlot[i] == 1) ? 0xFE : 0xFF;
			}

			// the Gremory Case reward (dump 1404380F0) takes the slots above; the port's _stGremoryCaseItem only carries a
			// count, where 0 makes CGremoryCase::GDReqAddItemToGremoryCase roll the slots the same way (1405BE340 -> 0xFE / 0xFF)
			Item.btSocketCount = 0;
		}
		else
		{
			if ((unsigned int)iSocketCount > MAX_SOCKET_OPTION)
			{
				g_Log.Add("[LuaCreateItemBagItem] Invalid iSocketCount, set to 1");
				iSocketCount = 1;
			}

			memset(Item.btSocketOption, 0xFE, iSocketCount);

			// the Gremory Case count: 1..5 opens the same first slots there (MakePentagramSocketSlot 1405BE930), 0 is passed as
			// GC_PENTAGRAM_NO_SLOTS so GDReqAddItemToGremoryCase does not roll them (the dump stores a pentagram without slots)
			Item.btSocketCount = iSocketCount;
			Item.bPentagramNoSlots = (iSocketCount == 0);
		}

		Item.btMainAttribute = Result.IsElemental | 0x10;

		// dump 1400C3C7F: the bytes of OptSlot[0] / OptSlot[1] as a 0..255 count; an unset slot (-1, 0xFF) gave n = 255 there and
		// wrote past the 4 slots (set option byte + 3 option slots) on the stack. Negative values are 0 here and the count stops at
		// the slots that exist
		if (g_PentagramSystem.IsMasteryPentagram(iType) == true)
		{
			int iMinSlot = max(Result.OptSlot[0], 0);
			int iMaxSlot = min(max(Result.OptSlot[1], 0), 1 + MAX_BAG_ITEM_OPTSLOT);

			if (iMaxSlot < iMinSlot)
			{
				iMaxSlot = min(iMinSlot, 1 + MAX_BAG_ITEM_OPTSLOT);
			}

			int iSlotCount = (iMaxSlot != 0) ? rand() % (iMaxSlot + 1) : 0;

			for (int i = 0; i < iSlotCount; i++)
			{
				if (i == 0)
				{
					Item.btSetOption = 0xFE;
				}
				else
				{
					Item.btOptSlot[i - 1] = 0xFE;
				}
			}
		}
	}
	else if (g_PentagramSystem.IsErrtel(iType) == true)
	{
		// dump 1400C3D43: errtels get one option per rank by 1405C30B0 (the lower ranks at level 7, the last one at the item level,
		// the rank in the high nibble of the main attribute); an errtel outside the option table keeps the element only
		if (g_PentagramMixSystem.MakeJewelOption(iType, Result.IsElemental, Item.btLevel, Item.btSocketOption, Item.btMainAttribute, Result.ErrtelRank) == false)
		{
			memset(Item.btSocketOption, 0xFF, sizeof(Item.btSocketOption));
			Item.btMainAttribute = Result.IsElemental | 0x10;	// dump 1400C3D8E
		}
	}
	else if (g_PentagramSystem.IsMithril(iType) == true)
	{
		Item.btMainAttribute = Result.IsElemental | 0x10;	// dump 1400C3DC0
	}
	else if (g_CMuunSystem.IsStoneofEvolution(iType) == true)
	{
		Item.btSocketOption[0] = Item.iMuunEvolutionItemNum >> 8;
		Item.btSocketOption[1] = ITEM_GET_INDEX(Item.iMuunEvolutionItemNum);
		Item.btMainAttribute = 0;	// dump 1400C3E00
	}
	else if (g_CMuunSystem.IsMuunItem(iType) == true)
	{
		Item.btMainAttribute = g_CMuunSystem.GetMuunRankOfMuunInfo(iType);	// dump 1400C3E11: the Muun rank

		// dump 1400C3E16: the Muun is created with its expiry date (CPeriodItemEx::GetExpireDate 14043A220, now + Duration) as
		// StarterInventory does; the dump also converts Duration 0 (a Muun expiring at once), kept without time here
		if (Result.Duration > 0)
		{
			Item.iDuration = (int)g_PeriodItemEx.GetExpireDate(Result.Duration);
		}
	}
	else if (g_ItemDropControl.MakeBagSpecialOption(Result.Exc, MAX_BAG_ITEM_EXC, iType, Item.btSocketOption, Item.btOptSlot, &Item.btMainAttribute) == true)
	{
		// dump 1400C3E36..1400C4224: earrings (1403D4770), graded / core wings (1404BD740, the core slot empty), guardians
		// (1404E29D0), artifacts (1402A29B0) and legendary weapons (1400B37E0) take their options from the Exc tokens
	}
	else if (g_WingCoreSystem.IsWingCoreItem(iType) == true)
	{
		// dump 1400C412C: the wing cores roll their options by the Exc tokens, -2 random (1404BBA60), -3;X X options (1404BBBA0)
		if (Result.Exc[0] == -2 || Result.Exc[0] == -3)
		{
			g_WingCoreSystem.MakeScriptCoreOptions(iType, Result.Exc, MAX_BAG_ITEM_EXC, Item.btOptSlot);
		}
	}
	else
	{
		Item.btNewOption = g_ItemDropControl.MakeBagExcOption(Result.Exc, MAX_BAG_ITEM_EXC, iType, Option1, Option2, Item.btSocketOption);	// 1404E1890
		Item.bExcSlot = true;
	}

	Item.btOption1 = Option1;
	Item.btOption2 = Option2;
}

// S22 IGC.GameServer_R_dump.exe sub_1400C39A0 (LuaCreateItemBagItem): ItemBag.CreateItem(aIndex, BagItemResult). A wrong item is logged;
// UseGremoryCase sends the item to the Gremory Case (1404380F0), else ItemCreateEx (1403B7980). The dump gives the Gremory Case
// item to aIndex with a range check only: EventBagItemDrop passes the monster there, so the looter (LootIndex, a player) gets it
// here. The inventory maps also go to LootIndex (EventBagItemDrop passes the monster as aIndex)
bool CLuaBag::CreateResultItem(int aIndex, const LUA_BAG_ITEM_RESULT & Result)
{
	if (IsItem(Result.ItemNum) == FALSE)
	{
		g_Log.AddC(TColor::Red, "[LuaCreateItemBagItem] Error - Wrong iItemType (%d)", Result.ItemNum);
		return false;
	}

	BAG_RESULT_ITEM Item;
	ResolveResult(Result, Item);

	if (Result.UseGremoryCase != 0)
	{
		if (ObjectMaxRange(Result.LootIndex) == false || gObj[Result.LootIndex].Type != OBJ_USER)
		{
			g_Log.AddC(TColor::Red, "[LuaCreateItemBagItem] Error - wrong aIndex (GC InsertItem) %d", Result.LootIndex);
			return false;
		}

		_stGremoryCaseItem stItem;

		stItem.btStorageType = Result.GremoryCaseType;
		stItem.btRewardSource = Result.GremoryCaseGiveType;
		stItem.wItemID = Item.iType;
		stItem.btItemLevel = Item.btLevel;
		stItem.btItemDurability = Item.btDurability != 0 ? Item.btDurability : ItemGetDurability(Item.iType, Item.btLevel, Item.btNewOption, Item.btSetOption);
		stItem.btItemSkill = Item.btOption1;
		stItem.btItemLuck = Item.btOption2;
		stItem.btItemOption = Item.btOption3;
		stItem.btItemExcOption = Item.btNewOption;
		stItem.btItemSetOption = Item.btSetOption;
		stItem.btItemSocketCount = (Item.bPentagramNoSlots == true) ? GC_PENTAGRAM_NO_SLOTS : Item.btSocketCount;
		stItem.btItemMainAttribute = Item.btMainAttribute;
		stItem.wMuunEvoItemType = ITEM_GET_TYPE(Item.iMuunEvolutionItemNum);
		stItem.btMuunEvoItemIndex = ITEM_GET_INDEX(Item.iMuunEvolutionItemNum);

		if (Item.bExcSlot == true)
		{
			memcpy(stItem.btItemExcSlot, Item.btSocketOption, sizeof(stItem.btItemExcSlot));
		}

		g_GremoryCase.GDReqAddItemToGremoryCase(Result.LootIndex, stItem, Result.GremoryCaseReceiptDuration);
		return true;
	}

	int iMapNumber = Result.MapNumber;
	int iTarget = aIndex;

	if (iMapNumber == BAG_RESULT_MAP_INVENTORY_BAG)
	{
		CLuaBag::m_iInventoryBagCreated++;
	}

	if (iMapNumber == BAG_RESULT_MAP_INVENTORY || iMapNumber == BAG_RESULT_MAP_INVENTORY_BAG)
	{
		iTarget = Result.LootIndex;	// EventBagItemDrop passes the monster as aIndex
	}

	ItemCreateEx(iTarget, iMapNumber, Result.X, Result.Y, Item.iType, Item.btLevel, Item.btDurability,
		Item.btOption1, Item.btOption2, Item.btOption3, Result.LootIndex, Item.btNewOption, Item.btSetOption,
		Item.iDuration, Item.btSocketOption, Item.btMainAttribute, Item.btOptSlot);

	return true;
}

int CLuaBag::m_iInventoryBagCreated = 0;

bool CLuaBag::CallBagFunction(const char * szFunc, const int * lpArgs, int iArgCount, BAG_ITEM * lpItem, LUA_BAG_ITEM_RESULT * lpResult)
{
	lua_State * L = this->m_Lua.GetLua();

	if (L == NULL)
	{
		return false;
	}

	LUA_BAG_ITEM LuaItem;
	MakeLuaBagItem(lpItem, LuaItem);

	this->m_Lua.Lock();

	int iTop = lua_gettop(L);
	bool bResult = false;

	lua_getglobal(L, szFunc);

	if (lua_isfunction(L, -1) == 0)
	{
		g_Log.AddC(TColor::Red, "[ItemBag] Function %s not found in %s", szFunc, ITEMBAG_SCRIPT_FILE);
	}
	else
	{
		for (int i = 0; i < iArgCount; i++)
		{
			lua_pushinteger(L, lpArgs[i]);
		}

		LuaApi_PushUserData(L, LUA_BAG_ITEM_TYPE, &LuaItem, sizeof(LuaItem));

		if (lua_pcall(L, iArgCount + 1, 1, 0) != 0)
		{
			g_Log.AddC(TColor::Red, "[ItemBag] %s error: %s", szFunc, lua_tostring(L, -1));
		}
		else if (lpResult != NULL)
		{
			LUA_BAG_ITEM_RESULT * lpRet = (LUA_BAG_ITEM_RESULT *)luaL_testudata(L, -1, LUA_BAG_ITEM_RESULT_TYPE);

			if (lpRet != NULL)
			{
				*lpResult = *lpRet;
				bResult = true;
			}
		}
		else
		{
			bResult = lua_tointeger(L, -1) != 0;
		}
	}

	lua_settop(L, iTop);
	this->m_Lua.Unlock();

	return bResult;
}

bool CLuaBag::DropCommonBag(int aIndex, BYTE MapNumber, BYTE DropX, BYTE DropY, BAG_ITEM *m_Item)
{
	int iArgs[] = { aIndex, GetItemCreateMapNumber(MapNumber), DropX, DropY };	// the script gets the S22 number of an instance map (obj+222 of the dump)
	return this->CallBagFunction("CommonBagItemDrop", iArgs, 4, m_Item, NULL);
}

bool CLuaBag::DropMonsterBag(int aIndex, int iMonsterIndex, BYTE MapNumber, BYTE DropX, BYTE DropY, BAG_ITEM *m_Item)
{
	int iArgs[] = { iMonsterIndex, GetItemCreateMapNumber(MapNumber), DropX, DropY, aIndex };	// the S22 number of an instance map, as above
	return this->CallBagFunction("MonsterBagItemDrop", iArgs, 5, m_Item, NULL);
}

bool CLuaBag::CreateInventoryBagItem(int aIndex, BAG_ITEM * m_Item)
{
	int iArgs[] = { aIndex };
	return this->CallBagFunction("InventoryBagItemCreate", iArgs, 1, m_Item, NULL);
}

bool CLuaBag::MakeItemFromBag(int aIndex, BAG_ITEM * m_Item, CItem & Item, time_t & DurationItem)
{
	LUA_BAG_ITEM_RESULT Result;
	InitBagItemResult(Result);

	if (this->CallBagFunction("EventBagMakeItem", NULL, 0, m_Item, &Result) == false)
	{
		return false;
	}

	BAG_RESULT_ITEM BagItem;
	ResolveResult(Result, BagItem);

	Item.m_Type = BagItem.iType;
	Item.m_Level = BagItem.btLevel;
	Item.m_Durability = BagItem.btDurability;
	Item.m_Option1 = BagItem.btOption1;
	Item.m_Option2 = BagItem.btOption2;
	Item.m_Option3 = BagItem.btOption3;
	Item.m_NewOption = BagItem.btNewOption;
	Item.m_SetOption = BagItem.btSetOption;
	Item.m_BonusSocketOption = BagItem.btMainAttribute;
	memcpy(Item.m_SocketOption, BagItem.btSocketOption, sizeof(BagItem.btSocketOption));
	memcpy(Item.m_ExtOption, BagItem.btOptSlot, sizeof(Item.m_ExtOption));
	DurationItem = BagItem.iDuration;

	return true;
}

bool CLuaBag::MakeItemFromBagForGremoryCase(int aIndex, BAG_ITEM * m_Item, _stGremoryCaseItem & Item)
{
	LUA_BAG_ITEM_RESULT Result;
	InitBagItemResult(Result);

	if (this->CallBagFunction("EventBagMakeItem", NULL, 0, m_Item, &Result) == false)
	{
		return false;
	}

	BAG_RESULT_ITEM BagItem;
	ResolveResult(Result, BagItem);

	Item.wItemID = BagItem.iType;
	Item.btItemLevel = BagItem.btLevel;
	Item.btItemDurability = BagItem.btDurability != 0 ? BagItem.btDurability : ItemGetDurability(BagItem.iType, BagItem.btLevel, BagItem.btNewOption, BagItem.btSetOption);
	Item.btItemSkill = BagItem.btOption1;
	Item.btItemLuck = BagItem.btOption2;
	Item.btItemOption = BagItem.btOption3;
	Item.btItemExcOption = BagItem.btNewOption;
	Item.btItemSetOption = BagItem.btSetOption;
	Item.btItemMainAttribute = BagItem.btMainAttribute;
	Item.btItemSocketCount = (BagItem.bPentagramNoSlots == true) ? GC_PENTAGRAM_NO_SLOTS : BagItem.btSocketCount;
	Item.wMuunEvoItemType = ITEM_GET_TYPE(BagItem.iMuunEvolutionItemNum);
	Item.btMuunEvoItemIndex = ITEM_GET_INDEX(BagItem.iMuunEvolutionItemNum);

	if (BagItem.bExcSlot == true)
	{
		memcpy(Item.btItemExcSlot, BagItem.btSocketOption, sizeof(Item.btItemExcSlot));
	}

	return true;
}
