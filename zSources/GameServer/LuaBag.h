//////////////////////////////////////////////////////////////////////
// LuaBag.h
// S22 ItemBagScript.lua: ItemBag.Add / ItemBag.CreateItem, BagItem and BagItemResult userdata
#ifndef LUABAG_H
#define LUABAG_H

#include "Bag.h"
#include "MuLua.h"
#include "zzzitem.h"
#include "GremoryCase.h"

#pragma once

#define ITEMBAG_SCRIPT_FILE "\\Scripts\\ItemBags\\ItemBagScript.lua"

#define LUA_BAG_ITEM_TYPE			"BagItem"
#define LUA_BAG_ITEM_RESULT_TYPE	"BagItemResult"

// S22 special MapNumber values of BagItemResult
#define BAG_RESULT_MAP_INVENTORY		235	// EventBagItemDrop BAG_REWARD_INVENTORY (9.5 ItemSerialCreateSend inventory insert)
#define BAG_RESULT_MAP_INVENTORY_BAG	214	// InventoryBagItemCreate: ItemSerialCreateRecv 214 (dump 1403BD488) inserts it and answers D0:F2 result 2

// BagItem (read by the script, MuunEvolutionItemType is also written)
struct LUA_BAG_ITEM
{
	int ItemType;
	int ItemIndex;
	int ItemMinLevel;
	int ItemMaxLevel;
	int Durability;
	int Skill;
	int Luck;
	int Option;
	int Anc;
	int Socket;
	int Elemental;
	int MuunEvolutionItemType;
	int MuunEvolutionItemIndex;
	int KindA;
	int Duration;
	int ErrtelRank;
	int Exc[MAX_BAG_ITEM_EXC];
	int SocketOption[MAX_BAG_ITEM_SOCKET];
	int OptSlot[MAX_BAG_ITEM_OPTSLOT];
};

// BagItemResult (BagItemResult.new(), filled by the script, ItemBag.CreateItem or returned by EventBagMakeItem)
struct LUA_BAG_ITEM_RESULT
{
	int MapNumber;
	int X;
	int Y;
	int ItemNum;
	int ItemLevel;
	int ItemDurability;
	int LootIndex;
	int Duration;
	int Option1;
	int Option2;
	int Option3;
	int SetOption;
	int IsSocket;
	int IsElemental;
	int MuunEvolutionItemNum;
	int ErrtelRank;
	int UseGremoryCase;
	int GremoryCaseType;
	int GremoryCaseGiveType;
	int GremoryCaseReceiptDuration;
	int Exc[MAX_BAG_ITEM_EXC];
	int Socket[MAX_BAG_ITEM_SOCKET];
	int OptSlot[MAX_BAG_ITEM_OPTSLOT];
};

// item values resolved from a BagItemResult
struct BAG_RESULT_ITEM
{
	int iType;
	BYTE btLevel;
	BYTE btDurability;
	BYTE btOption1;
	BYTE btOption2;
	BYTE btOption3;
	BYTE btNewOption;
	BYTE btSetOption;
	BYTE btSocketCount;
	bool bPentagramNoSlots;	// pentagram with count 0: no slots (GC_PENTAGRAM_NO_SLOTS to the Gremory Case)
	BYTE btSocketOption[MAX_SOCKET_OPTION];
	bool bExcSlot;	// btSocketOption has the excellent options 6.. of mastery gear
	BYTE btMainAttribute;
	BYTE btOptSlot[MAX_BAG_ITEM_OPTSLOT];	// CItem::m_ExtOption
	int iMuunEvolutionItemNum;
	int iDuration;
};

class CLuaBag
{
public:
	CLuaBag();
	virtual ~CLuaBag();

	void Init();
	void LoadItemBag();

	bool DropCommonBag(int aIndex, BYTE MapNumber, BYTE DropX, BYTE DropY, BAG_ITEM * m_Item);
	bool DropMonsterBag(int aIndex, int iMonsterIndex, BYTE MapNumber, BYTE DropX, BYTE DropY, BAG_ITEM * m_Item);
	bool CreateInventoryBagItem(int aIndex, BAG_ITEM * m_Item);
	bool MakeItemFromBag(int aIndex, BAG_ITEM * m_Item, CItem & Item, time_t & Duration);
	bool MakeItemFromBagForGremoryCase(int aIndex, BAG_ITEM * m_Item, _stGremoryCaseItem & Item);

	static void MakeLuaBagItem(BAG_ITEM * lpItem, LUA_BAG_ITEM & LuaItem);
	static void ResolveResult(const LUA_BAG_ITEM_RESULT & Result, BAG_RESULT_ITEM & Item);
	static bool CreateResultItem(int aIndex, const LUA_BAG_ITEM_RESULT & Result);

	static int m_iInventoryBagCreated;	// items asked to the DataServer with MapNumber 214 (CGReqUseInventoryItemBag answers later)

	MULua m_Lua;

private:
	// calls szFunc(int args..., BagItem), bReturnResult: the function returns a BagItemResult (EventBagMakeItem)
	bool CallBagFunction(const char * szFunc, const int * lpArgs, int iArgCount, BAG_ITEM * lpItem, LUA_BAG_ITEM_RESULT * lpResult);
};

extern CLuaBag gLuaBag;

void LuaBag_RegisterApi(lua_State * L);	// BagItem, BagItemResult and ItemBag (Add, CreateItem, Use)

#endif
