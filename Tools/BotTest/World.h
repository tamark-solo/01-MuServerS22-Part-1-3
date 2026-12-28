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

struct WORLD_QUEST_JOB			// ClassQuest.xml
{
	int iType;					// 1 items, 2 monsters
	int iNeed, iNeedIndex, iLevel, iCount;
	int iMinLevel, iMaxLevel;	// of the monsters that drop the item; -1: only the monster iMaxLevel
	int iReward, iRewardSub, iRewardCount;
	int iLink;					// conditions with this Type, besides those with -1
	int iClass[16];
};

struct WORLD_QUEST
{
	int iIndex;
	int iNpc;
	std::string strName;
	struct CONDITION { int iType, iQuest, iMinLevel, iMoney; };
	std::vector<CONDITION> Conditions;
	std::vector<WORLD_QUEST_JOB> Jobs;
};

struct WORLD_MASTER				// SkillTreeData_3rd.xml
{
	int iClass;
	int iSkill;
	int iMinPoint, iMaxPoint;
	int iParent1, iParent2;
	std::string strName;
};

struct WORLD_GATE				// GateSettings.xml, Flag 1: a place to walk into
{
	int iIndex, iMap;
	int x1, y1, x2, y2;
};

struct WORLD_TREE4				// SkillTreeData_4th.xml
{
	int iClass;
	int iGroup, iLine, iSkill;
	int iMinPoint, iMaxPoint;
};

struct WORLD_SPAWN
{
	int iMap;
	int iMonster;
	int x1, y1, x2, y2;
	int iCount;
	int iElement = 0;
	int iGroup = 0;		// farm spot of Tools/build_farm_spots.py: monsters it should have, 1 for a single of the temple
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
	int iReqCmd;
	int iReqLevel;
	bool bClass[16];
	int iClass[16];				// 0: never, else the evolution it takes
	bool bTwoHand;
	bool bSellToNPC;
	int iCategory;				// ItemList Type
	int iKindB;
	int iOverlap;				// pieces in one stack, 0: no stack
	bool bPersonalStore;
	int iSetOption;				// an ancient option the item can have (ItemSetType.xml), 0 none
	bool b380;					// Item380Option.xml
	int iSkillIndex;			// skill of a weapon
};

struct WORLD_SKILL				// SkillList.xml
{
	std::string strName;
	std::string strHandlers;	// the packets of the client: MagicAttack C1, Duration 1B, BeAttack 40, Monk 50, MagicAttackAction 59
	int iBrand;					// the skill a master skill makes stronger
	int iUseType, iReqLevel, iDamage, iMana, iAG, iDistance, iDelay, iReqEne;
	int iDamageType;			// isDamage: 1 weapon, 2 magic, 4 on friends, 0 none
	int iBuff;
	int iDuration;
	int iClass[16];
	bool bSiege;				// only for the masters of a guild in the Castle Siege
	bool bWeapon;				// comes with a weapon
};

enum WORLD_MIX_FLAG			// last field of a material of mix.bmd
{
	MIX_FLAG_EXCELLENT = 1,
	MIX_FLAG_380 = 2,
	MIX_FLAG_TAKES_380 = 3,		// ours: an item that can have the 380 option and does not have it yet
	MIX_FLAG_ANCIENT = 4,
	MIX_FLAG_HARMONY = 8,
	MIX_FLAG_SOCKET = 16,
	MIX_FLAG_PENTAGRAM = 32,
	MIX_FLAG_EARRING = 64,
	MIX_FLAG_NORMAL = 128,
};

struct WORLD_MIX_MATERIAL	// 72 bytes of mix.bmd
{
	int iFrom, iTo;
	int iCategory, iKindA, iKindB;	// 0: any
	int iLevelMin, iLevelMax;
	int iOptionMin, iOptionMax;		// additional option in points (level x 4, shields x 5)
	int iStageMin, iStageMax;		// legendary items: the option level is their stage
	int iCountMin, iCountMax;
	int iFlags;
};

struct WORLD_MIX	// 928 bytes of mix.bmd
{
	int iGroup;
	int iCode;
	int iMoney;
	bool bMoneyPerRate;	// zen type B: for every percent of the rate
	int iMaxRate;
	std::vector<WORLD_MIX_MATERIAL> Materials;
	int iResult;		// MasteryItemMix*.xml, -1 not known or drawn
	bool bInventory;	// the window that takes the materials from the inventory (E8:01), else the chaos box
};

struct WORLD_MOSS	// MiracleBoxShop.xml
{
	int iId;
	std::string strName;
	int iZen;
	std::vector<std::pair<int, int>> Cost;	// item, count
	std::set<int> Rewards;
};

struct WORLD_BOSS
{
	int iMonster;
	int iMap;			// -1: only comes with an event
	int x, y;
	bool bBag;			// has a bag in ItemBags, Monster_(n)
	bool bInvasion;		// walks around in this map during an invasion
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
	int iOption;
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
	EVENT_MONSTERS,				// everything that is not a player
	EVENT_TEAMS,				// also the players of the other party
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
	std::map<int, WORLD_SKILL> m_Skills;
	std::map<int, std::pair<int, int>> m_SkillNeeds;	// SkillRequire.xml: a skill of the master tree and its points
	std::vector<WORLD_QUEST> m_Quests;
	std::vector<WORLD_MASTER> m_Masters;
	std::vector<WORLD_TREE4> m_Tree4;
	std::vector<WORLD_SPAWN> m_Spawns;		// monsters to hunt
	std::vector<WORLD_SPAWN> m_FarmSpots;	// step 8 counts them
	std::vector<WORLD_SPAWN> m_NpcPlaces;	// Spot Type 0
	std::vector<WORLD_WARP> m_Warps;
	std::vector<WORLD_WARP> m_FlyWarps;		// Icarus: wings, Dinorant or Fenrir
	std::vector<WORLD_GATE> m_Gates;
	std::map<int, std::vector<POINT_XY>> m_Lanes;	// Doppelganger: the way of the monsters, party -> 23 places, the last one is the magic circle
	std::vector<WORLD_SHOP> m_Shops;
	std::vector<WORLD_EVENT> m_Events;
	std::vector<WORLD_MIX> m_Mixes;
	std::vector<WORLD_MOSS> m_Moss;
	std::vector<WORLD_BOSS> m_Bosses;
	std::vector<int> m_Invasions;			// minute of the day of the golden invasion
	bool LoadMixes(const std::string& strFile, const std::string& strData);

private:
	bool LoadQuests(const std::string& strData);
	bool LoadBosses(const std::string& strData);
	bool LoadEvent(const std::string& strFile, WORLD_EVENT Event);
	std::set<int> m_Npcs;
	std::map<int, std::string> m_MapNames;
};

extern CWorld g_World;
extern const int g_iDirX[8];
extern const int g_iDirY[8];

int RandomInt(int iMin, int iMax);

#endif
