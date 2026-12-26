//////////////////////////////////////////////////////////////////////
// World.h
// The data of the server the bots need to find their way: map tiles, monster places, NPCs, warps and names.
#ifndef BOT_WORLD_H
#define BOT_WORLD_H

struct POINT_XY
{
	int x;
	int y;
};

struct WORLD_SPAWN
{
	int iMap;
	int iMonster;
	int x1, y1, x2, y2;
	int iCount;
};

struct WORLD_MONSTER
{
	std::string strName;
	int iLevel;
	int iLife;
};

struct WORLD_ITEM
{
	std::string strName;
	int iWidth;
	int iHeight;
	int iKindA;
	int iSlot;
	int iDropLevel;
	int iReqStr;
	int iReqDex;
	int iReqEne;
	int iReqLevel;
	bool bClass[16];
	bool bTwoHand;
	bool bSellToNPC;
};

struct WORLD_WARP
{
	int iIndex;
	std::string strName;
	int iMinLevel;
	int iMaxLevel;
	int iMoney;
	int iMap;
	int x1, y1, x2, y2;
};

struct WORLD_SHOP_ITEM
{
	int iTab;
	int iType;
	int iLevel;
};

struct WORLD_SHOP
{
	int iNpc;
	int iMap;
	int x, y;
	std::string strFile;
	std::vector<WORLD_SHOP_ITEM> Items;
};

enum WORLD_EVENT_TYPE
{
	EVENT_DEVIL_SQUARE,
	EVENT_BLOOD_CASTLE,
	EVENT_CHAOS_CASTLE,
};

struct WORLD_EVENT
{
	WORLD_EVENT_TYPE Type;
	std::string strName;
	int iNpc;					// takes the ticket, 0: the ticket is used from the bag
	int iTicket;
	int iOpen;					// minutes before the start
	int iDuration;
	std::vector<int> Starts;	// minute of the day
	std::vector<std::pair<int, int>> Levels;
	std::set<int> Maps;
};

class CWorld
{
public:
	bool Load(const std::string& strData);

	bool IsWalkable(int iMap, int x, int y) const;
	bool IsSafe(int iMap, int x, int y) const;
	std::vector<BYTE> FindPath(int iMap, POINT_XY From, POINT_XY To, int iRange) const;	// directions; empty: no way or already there
	bool FindFreePoint(int iMap, int x, int y, int iRadius, POINT_XY& Point) const;

	std::string MonsterName(int iIndex) const;
	std::string ItemName(int iType) const;
	std::string MapName(int iMap) const;
	bool IsNpc(int iIndex) const { return this->m_Npcs.count(iIndex) != 0; }

	std::map<int, std::vector<BYTE>> m_Tiles;
	std::map<int, WORLD_MONSTER> m_Monsters;
	std::map<int, WORLD_ITEM> m_Items;
	std::vector<WORLD_SPAWN> m_Spawns;		// monsters to hunt
	std::vector<WORLD_SPAWN> m_NpcPlaces;	// Spot Type 0
	std::vector<WORLD_WARP> m_Warps;
	std::vector<WORLD_SHOP> m_Shops;
	std::vector<WORLD_EVENT> m_Events;

private:
	bool LoadEvent(const std::string& strFile, WORLD_EVENT Event);
	std::set<int> m_Npcs;
	std::map<int, std::string> m_MapNames;
};

extern CWorld g_World;
extern const int g_iDirX[8];
extern const int g_iDirY[8];

int RandomInt(int iMin, int iMax);

#endif
