//////////////////////////////////////////////////////////////////////
// World.cpp
#include "stdafx.h"
#include "World.h"
#include <queue>

CWorld g_World;

const int g_iDirX[8] = { -1, 0, 1, 1, 1, 0, -1, -1 };	// RoadPathTable of the server
const int g_iDirY[8] = { -1, -1, -1, 0, 1, 1, 1, 0 };

int RandomInt(int iMin, int iMax)
{
	static std::mt19937 Generator(GetTickCount() ^ GetCurrentProcessId());
	return (iMax <= iMin) ? iMin : std::uniform_int_distribution<int>(iMin, iMax)(Generator);
}

static bool LoadXml(pugi::xml_document& Doc, const std::string& strFile)
{
	pugi::xml_parse_result Result = Doc.load_file(strFile.c_str());

	if (Result.status != pugi::status_ok)
	{
		printf("%s: %s\n", strFile.c_str(), Result.description());
		return false;
	}

	return true;
}

bool CWorld::Load(const std::string& strData)
{
	pugi::xml_document Doc;

	if (LoadXml(Doc, strData + "\\Map\\MapList.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Map[@Number and @File]"))
	{
		std::string strFile = Node.node().attribute("File").as_string();
		int iMap = Node.node().attribute("Number").as_int();
		FILE* fp = fopen((strData + "\\Map\\Terrains\\" + strFile).c_str(), "rb");

		this->m_MapNames[iMap] = strFile.size() > 7 ? strFile.substr(3, strFile.size() - 7) : strFile;

		if (fp != NULL)
		{
			std::vector<BYTE>& Tiles = this->m_Tiles[iMap];
			Tiles.assign(65536, 4);
			fseek(fp, 3, SEEK_SET);
			fread(&Tiles[0], 1, 65536, fp);
			fclose(fp);
		}
	}

	if (LoadXml(Doc, strData + "\\Monsters\\MonsterList.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Monster"))
	{
		WORLD_MONSTER& Monster = this->m_Monsters[Node.node().attribute("Index").as_int()];
		Monster.strName = Node.node().attribute("Name").as_string();
		Monster.iLevel = Node.node().attribute("Level").as_int();
		Monster.iLife = Node.node().attribute("HP").as_int();
	}

	if (LoadXml(Doc, strData + "\\Monsters\\MonsterSpawn.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Map : Doc.select_nodes("//Map[@Number]"))
	{
		for (pugi::xml_node Spot : Map.node().children("Spot"))
		{
			for (pugi::xml_node Spawn : Spot.children("Spawn"))
			{
				WORLD_SPAWN Info;
				Info.iMap = Map.node().attribute("Number").as_int();
				Info.iMonster = Spawn.attribute("Index").as_int();
				Info.x1 = Spawn.attribute("StartX").as_int();
				Info.y1 = Spawn.attribute("StartY").as_int();
				Info.x2 = Spawn.attribute("EndX").as_int(Info.x1);
				Info.y2 = Spawn.attribute("EndY").as_int(Info.y1);
				Info.iCount = Spawn.attribute("Count").as_int(1);

				if (Spot.attribute("Type").as_int() == 0)
				{
					this->m_NpcPlaces.push_back(Info);
					this->m_Npcs.insert(Info.iMonster);
				}
				else if (Spot.attribute("Type").as_int() <= 2)
				{
					this->m_Spawns.push_back(Info);
				}
			}
		}
	}

	if (LoadXml(Doc, strData + "\\Items\\ItemList.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Section : Doc.select_nodes("//Section"))
	{
		for (pugi::xml_node Item : Section.node().children("Item"))
		{
			WORLD_ITEM& Info = this->m_Items[Section.node().attribute("Index").as_int() * 512 + Item.attribute("Index").as_int()];
			Info.strName = Item.attribute("Name").as_string();
			Info.iWidth = Item.attribute("Width").as_int(1);
			Info.iHeight = Item.attribute("Height").as_int(1);
			Info.iKindA = Item.attribute("KindA").as_int();
			Info.iSlot = Item.attribute("Slot").as_int(-1);
			Info.bSellToNPC = Item.attribute("SellToNPC").as_bool(true);
			Info.iDropLevel = Item.attribute("DropLevel").as_int();
			Info.iReqStr = Item.attribute("ReqStrength").as_int();
			Info.iReqDex = Item.attribute("ReqDexterity").as_int();
			Info.iReqEne = Item.attribute("ReqEnergy").as_int();
			Info.iReqLevel = Item.attribute("ReqLevel").as_int();
			Info.bTwoHand = Item.attribute("TwoHand").as_bool();
			static const char* Classes[16] = { "DarkWizard", "DarkKnight", "FairyElf", "MagicGladiator", "DarkLord", "Summoner", "RageFighter", "GrowLancer", "RuneWizard", "Slayer",
				"GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader" };

			for (int i = 0; i < 16; i++)
			{
				Info.bClass[i] = Item.attribute(Classes[i]).as_int() == 1;	// 2 and more: a later class evolution
			}
		}
	}

	pugi::xml_document Gates;

	if (LoadXml(Gates, strData + "\\Warps\\GateSettings.xml") == false || LoadXml(Doc, strData + "\\Warps\\MoveReq.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Warp"))
	{
		pugi::xml_node Warp = Node.node();
		pugi::xml_node Gate = Gates.select_node((std::string("//Gate[@Index='") + Warp.attribute("GateNumber").as_string() + "']").c_str()).node();

		if (!Gate)
		{
			continue;
		}

		WORLD_WARP Info;
		Info.iIndex = Warp.attribute("Index").as_int();
		Info.strName = Warp.attribute("ServerName").as_string();
		Info.iMinLevel = Warp.attribute("MinLevel").as_int();
		Info.iMaxLevel = Warp.attribute("MaxLevel").as_int();
		Info.iMoney = Warp.attribute("ReqMoney").as_int();
		Info.iMap = Gate.attribute("MapNumber").as_int();
		Info.x1 = Gate.attribute("StartX").as_int();
		Info.y1 = Gate.attribute("StartY").as_int();
		Info.x2 = Gate.attribute("EndX").as_int();
		Info.y2 = Gate.attribute("EndY").as_int();

		if (Info.iMap == 30 || Info.strName.find("Icarus") != std::string::npos)	// "Loren Deep" is for the owners of the castle, Icarus needs wings
		{
			continue;
		}

		this->m_Warps.push_back(Info);
	}

	if (LoadXml(Doc, strData + "\\ShopList.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Shop"))
	{
		pugi::xml_node Shop = Node.node();
		WORLD_SHOP Info;
		Info.iNpc = Shop.attribute("NPCIndex").as_int();
		Info.iMap = Shop.attribute("MapNumber").as_int();
		Info.x = Shop.attribute("PosX").as_int();
		Info.y = Shop.attribute("PosY").as_int();
		Info.strFile = Shop.attribute("FileName").as_string();
		this->m_Npcs.insert(Info.iNpc);

		if (Shop.attribute("BattleCore").as_bool() == false && Info.iNpc > 0 && Info.iNpc != 241)	// Lorence only answers members of a gens family
		{
			pugi::xml_document List;

			if (LoadXml(List, strData + "\\Shops\\" + Info.strFile) == false)
			{
				return false;
			}

			for (pugi::xpath_node Tab : List.select_nodes("//Tab"))
			{
				for (pugi::xml_node Item : Tab.node().children("Item"))
				{
					Info.Items.push_back({ Tab.node().attribute("Id").as_int(), Item.attribute("Cat").as_int() * 512 + Item.attribute("Index").as_int(), Item.attribute("Level").as_int() });
				}
			}

			this->m_Shops.push_back(Info);
		}
	}

	if (this->LoadEvent(strData + "\\Events\\DevilSquare\\DevilSquare_Classic.xml", { EVENT_DEVIL_SQUARE, "Devil Square", 237, 14 * 512 + 19, 5, 20, {}, {}, { 9, 32 } }) == false ||
		this->LoadEvent(strData + "\\Events\\BloodCastle\\BloodCastle.xml", { EVENT_BLOOD_CASTLE, "Blood Castle", 233, 13 * 512 + 18, 5, 15, {}, {}, { 11, 12, 13, 14, 15, 16, 17, 52 } }) == false ||
		this->LoadEvent(strData + "\\Events\\ChaosCastle\\ChaosCastle.xml", { EVENT_CHAOS_CASTLE, "Chaos Castle", 0, 13 * 512 + 29, 5, 10, {}, {}, { 18, 19, 20, 21, 22, 23, 53 } }) == false)
	{
		return false;
	}

	printf("maps %d, monsters %d, places %d, items %d, warps %d, shops %d\n", (int)this->m_Tiles.size(), (int)this->m_Monsters.size(),
		(int)this->m_Spawns.size(), (int)this->m_Items.size(), (int)this->m_Warps.size(), (int)this->m_Shops.size());
	return true;
}

bool CWorld::LoadEvent(const std::string& strFile, WORLD_EVENT Event)
{
	pugi::xml_document Doc;

	if (LoadXml(Doc, strFile) == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//EntryLevel/*"))
	{
		int iMax = Node.node().attribute("MaxLevel").as_int();	// "MAX"
		Event.Levels.push_back(std::make_pair(Node.node().attribute("MinLevel").as_int(), iMax > 0 ? iMax : 100000));
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Schedule/Start"))
	{
		if (Node.node().attribute("DayOfWeek").as_int(-1) == -1)
		{
			Event.Starts.push_back(Node.node().attribute("Hour").as_int() * 60 + Node.node().attribute("Minute").as_int());
		}
	}

	if (Event.Starts.empty() || Event.Levels.empty())
	{
		printf("%s: no times or levels\n", strFile.c_str());
		return false;
	}

	this->m_Events.push_back(Event);
	return true;
}

bool CWorld::IsWalkable(int iMap, int x, int y) const
{
	std::map<int, std::vector<BYTE>>::const_iterator It = this->m_Tiles.find(iMap);

	return It != this->m_Tiles.end() && x >= 0 && y >= 0 && x < 256 && y < 256 && (It->second[y * 256 + x] & (4 | 8)) == 0;
}

bool CWorld::IsSafe(int iMap, int x, int y) const
{
	std::map<int, std::vector<BYTE>>::const_iterator It = this->m_Tiles.find(iMap);

	return It != this->m_Tiles.end() && x >= 0 && y >= 0 && x < 256 && y < 256 && (It->second[y * 256 + x] & 1) != 0;
}

bool CWorld::FindFreePoint(int iMap, int x, int y, int iRadius, POINT_XY& Point) const
{
	for (int i = 0; i < 200; i++)
	{
		int iX = x + RandomInt(-iRadius, iRadius);
		int iY = y + RandomInt(-iRadius, iRadius);

		if (this->IsWalkable(iMap, iX, iY))
		{
			Point.x = iX;
			Point.y = iY;
			return true;
		}
	}

	return false;
}

// breadth first over the walkable tiles until a tile within iRange of the target
std::vector<BYTE> CWorld::FindPath(int iMap, POINT_XY From, POINT_XY To, int iRange) const
{
	std::vector<BYTE> Path;

	if (max(abs(From.x - To.x), abs(From.y - To.y)) <= iRange)
	{
		return Path;
	}

	std::vector<BYTE> Came(65536, 0xFF);
	std::queue<int> Queue;
	Queue.push(From.y * 256 + From.x);
	Came[From.y * 256 + From.x] = 0xFE;

	while (Queue.empty() == false)
	{
		int iPos = Queue.front();
		int x = iPos & 255;
		int y = iPos >> 8;
		Queue.pop();

		if (max(abs(x - To.x), abs(y - To.y)) <= iRange)
		{
			while (Came[iPos] != 0xFE)
			{
				BYTE btDir = Came[iPos];
				Path.push_back(btDir);
				iPos = ((iPos >> 8) - g_iDirY[btDir]) * 256 + (iPos & 255) - g_iDirX[btDir];
			}

			std::reverse(Path.begin(), Path.end());
			return Path;
		}

		for (int i = 0; i < 8; i++)
		{
			int iDir = (i < 4) ? i * 2 + 1 : (i - 4) * 2;	// straight steps first
			int iX = x + g_iDirX[iDir];
			int iY = y + g_iDirY[iDir];

			if (this->IsWalkable(iMap, iX, iY) && Came[iY * 256 + iX] == 0xFF)
			{
				Came[iY * 256 + iX] = iDir;
				Queue.push(iY * 256 + iX);
			}
		}
	}

	return Path;
}

std::string CWorld::MonsterName(int iIndex) const
{
	std::map<int, WORLD_MONSTER>::const_iterator It = this->m_Monsters.find(iIndex);

	return (It != this->m_Monsters.end()) ? It->second.strName : "monster " + std::to_string(iIndex);
}

std::string CWorld::ItemName(int iType) const
{
	std::map<int, WORLD_ITEM>::const_iterator It = this->m_Items.find(iType);
	std::string strCode = "(" + std::to_string(iType / 512) + "," + std::to_string(iType % 512) + ")";

	return (It != this->m_Items.end()) ? It->second.strName + " " + strCode : strCode;
}

std::string CWorld::MapName(int iMap) const
{
	std::map<int, std::string>::const_iterator It = this->m_MapNames.find(iMap);

	return (It != this->m_MapNames.end()) ? It->second : "map " + std::to_string(iMap);
}
