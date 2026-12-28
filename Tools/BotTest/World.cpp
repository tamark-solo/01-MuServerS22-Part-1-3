//////////////////////////////////////////////////////////////////////
// World.cpp
#include "stdafx.h"
#include "World.h"
#include <queue>
#include <numeric>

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

	for (pugi::xpath_node Node : Doc.select_nodes("//Map[@Number and @File and not(@OccupationState)]"))	// not the Crywolf of the Balgass army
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

	if (LoadXml(Doc, strData + "\\Events\\DoppelGanger\\DoppelGanger_PositionInfo.xml"))
	{
		for (pugi::xpath_node Node : Doc.select_nodes("//Party/Pos"))
		{
			pugi::xml_node Pos = Node.node();
			this->m_Lanes[Pos.parent().attribute("Number").as_int()].push_back({ (Pos.attribute("StartX").as_int() + Pos.attribute("EndX").as_int()) / 2, (Pos.attribute("StartY").as_int() + Pos.attribute("EndY").as_int()) / 2 });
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
				Info.iElement = Spawn.attribute("Element").as_int();
				std::string strSpot = Spot.attribute("Description").as_string();
				Info.iGroup = (strSpot.find("Farm spots") == 0) ? (strSpot.find("guide quests") != std::string::npos ? 10 : 8) : (Info.iMap == 143 ? 1 : 0);

				if (Info.iGroup != 0)
				{
					this->m_FarmSpots.push_back(Info);
				}

				if (Spot.attribute("Type").as_int() == 0)
				{
					this->m_NpcPlaces.push_back(Info);
					this->m_Npcs.insert(Info.iMonster);
				}
				else if (Spot.attribute("Type").as_int() <= 2 && this->MonsterName(Info.iMonster).find("Trap") == std::string::npos)
				{
					this->m_Spawns.push_back(Info);
				}
			}
		}
	}
	if (LoadXml(Doc, strData + "\\Quests\\QuestNPCTeleport.xml"))	// these walk from town to town, their entry of MonsterSpawn.xml is only the start
	{
		for (pugi::xpath_node Node : Doc.select_nodes("//NPC[@Type]"))
		{
			int iNpc = Node.node().attribute("Type").as_int();
			this->m_NpcPlaces.erase(std::remove_if(this->m_NpcPlaces.begin(), this->m_NpcPlaces.end(), [&](const WORLD_SPAWN& Place) { return Place.iMonster == iNpc; }), this->m_NpcPlaces.end());
			this->m_Npcs.insert(iNpc);

			for (pugi::xml_node Position : Node.node().children("Position"))
			{
				int x = Position.attribute("X").as_int();
				int y = Position.attribute("Y").as_int();
				this->m_NpcPlaces.push_back({ Position.attribute("MapNumber").as_int(), iNpc, x, y, x, y, 1 });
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
			Info.iReqCmd = Item.attribute("ReqCommand").as_int();
			Info.iReqLevel = Item.attribute("ReqLevel").as_int();
			Info.bTwoHand = Item.attribute("TwoHand").as_bool();
			Info.iCategory = Item.attribute("Type").as_int();
			Info.iKindB = Item.attribute("KindB").as_int();
			Info.iOverlap = Item.attribute("Overlap").as_int();
			Info.bPersonalStore = Item.attribute("PersonalStore").as_bool();
			Info.iSetOption = 0;
			Info.b380 = false;
			Info.iSkillIndex = Item.attribute("SkillIndex").as_int();
			static const char* Classes[16] = { "DarkWizard", "DarkKnight", "FairyElf", "MagicGladiator", "DarkLord", "Summoner", "RageFighter", "GrowLancer", "RuneWizard", "Slayer",
				"GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader" };

			for (int i = 0; i < 16; i++)
			{
				Info.iClass[i] = Item.attribute(Classes[i]).as_int();
				Info.bClass[i] = Item.attribute(Classes[i]).as_int() == 1;	// 2 and more: a later class evolution
			}
		}
	}

	std::set<int> WeaponSkills;

	for (auto& Pair : this->m_Items)
	{
		if (Pair.first / 512 < 12 && Pair.second.iSkillIndex > 0)
		{
			WeaponSkills.insert(Pair.second.iSkillIndex);
		}
	}

	if (LoadXml(Doc, strData + "\\Skills\\SkillRequire.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Skill"))
	{
		this->m_SkillNeeds[Node.node().attribute("Index").as_int()] = std::make_pair(Node.node().attribute("ReqMasterSkillIndex").as_int(), Node.node().attribute("ReqMasterPoint").as_int());
	}

	if (LoadXml(Doc, strData + "\\Skills\\SkillList.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Skill"))
	{
		pugi::xml_node Skill = Node.node();
		int iIndex = Skill.attribute("Index").as_int();
		WORLD_SKILL& Info = this->m_Skills[iIndex];
		static const char* Classes[16] = { "DarkWizard", "DarkKnight", "FairyElf", "MagicGladiator", "DarkLord", "Summoner", "RageFighter", "GrowLancer", "RuneWizard", "Slayer",
			"GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader" };

		Info.strName = Skill.attribute("Name").as_string();
		Info.strHandlers = Skill.attribute("Handlers").as_string();
		Info.iUseType = Skill.attribute("UseType").as_int();
		Info.iBrand = Skill.attribute("Brand").as_int();
		Info.iReqLevel = Skill.attribute("ReqLevel").as_int();
		Info.iDamage = Skill.attribute("Damage").as_int();
		Info.iMana = Skill.attribute("ManaUsage").as_int();
		Info.iAG = Skill.attribute("BPUsage").as_int();
		Info.iDistance = Skill.attribute("Distance").as_int();
		Info.iDelay = Skill.attribute("Delay").as_int();
		Info.iReqEne = Skill.attribute("ReqEnergy").as_int();
		Info.iDamageType = Skill.attribute("isDamage").as_int();
		Info.iBuff = Skill.attribute("BuffIndex").as_int();
		Info.iDuration = Skill.attribute("Duration").as_int();
		Info.bSiege = Skill.attribute("KillCount").as_int() > 0 || Skill.attribute("ReqStatus0").as_int() > 0 || Skill.attribute("ReqStatus1").as_int() > 0 || Skill.attribute("ReqStatus2").as_int() > 0;
		Info.bWeapon = WeaponSkills.count(iIndex) != 0;

		for (int i = 0; i < 16; i++)
		{
			Info.iClass[i] = Skill.attribute(Classes[i]).as_int();
		}
	}

	if (this->LoadQuests(strData) == false)
	{
		return false;
	}

	pugi::xml_document Gates;

	if (LoadXml(Gates, strData + "\\Warps\\GateSettings.xml") == false || LoadXml(Doc, strData + "\\Warps\\MoveReq.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Gates.select_nodes("//Gate[@Flag='1']"))
	{
		pugi::xml_node Gate = Node.node();
		this->m_Gates.push_back({ Gate.attribute("Index").as_int(), Gate.attribute("MapNumber").as_int(), Gate.attribute("StartX").as_int(), Gate.attribute("StartY").as_int(), Gate.attribute("EndX").as_int(), Gate.attribute("EndY").as_int() });
	}

	std::set<int> Gens;
	pugi::xml_document Family;

	if (LoadXml(Family, strData + "\\GensSystem.xml"))
	{
		for (pugi::xpath_node Node : Family.select_nodes("//BattleZoneSettings/MapList/Map[@Enable='1']"))
		{
			Gens.insert(Node.node().attribute("Number").as_int());
		}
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

		if (Gens.count(Info.iMap))	// only for the members of a Gens family
		{
			continue;
		}

		Info.x1 = Gate.attribute("StartX").as_int();
		Info.y1 = Gate.attribute("StartY").as_int();
		Info.x2 = Gate.attribute("EndX").as_int();
		Info.y2 = Gate.attribute("EndY").as_int();

		if (Info.iMap == 10)
		{
			this->m_FlyWarps.push_back(Info);
		}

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
					Info.Items.push_back({ Tab.node().attribute("Id").as_int(), Item.attribute("Cat").as_int() * 512 + Item.attribute("Index").as_int(), Item.attribute("Level").as_int(), Item.attribute("Option").as_int() });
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

	if (LoadXml(Doc, strData + "\\Items\\Ancient\\ItemSetType.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Section : Doc.select_nodes("//Section"))
	{
		for (pugi::xml_node Item : Section.node().children("Item"))
		{
			static const char* Tiers[4] = { "TierI", "TierII", "TierIII", "TierIV" };
			static const int iOption[4] = { 5, 6, 20, 24 };	// Commands.xml setitem

			for (int i = 3; i >= 0; i--)
			{
				std::map<int, WORLD_ITEM>::iterator It = this->m_Items.find(Section.node().attribute("Index").as_int() * 512 + Item.attribute("Index").as_int());

				if (It != this->m_Items.end() && Item.attribute(Tiers[i]).as_int() > 0)
				{
					It->second.iSetOption = iOption[i];
				}
			}
		}
	}

	if (LoadXml(Doc, strData + "\\Items\\Item380Option.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//*[@Cat and @Index]"))
	{
		std::map<int, WORLD_ITEM>::iterator It = this->m_Items.find(Node.node().attribute("Cat").as_int() * 512 + Node.node().attribute("Index").as_int());

		if (It != this->m_Items.end())
		{
			It->second.b380 = true;
		}
	}

	if (LoadXml(Doc, strData + "\\MiracleBoxShop.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Section[Input]"))
	{
		WORLD_MOSS Moss;
		Moss.iId = Node.node().attribute("ID").as_int();
		Moss.strName = Node.node().attribute("Name").as_string();
		Moss.iZen = 0;

		for (pugi::xml_node Item : Node.node().child("Input").children("Item"))
		{
			if (Item.attribute("ItemCat").as_int(-1) < 0)
			{
				Moss.iZen = Item.attribute("Cost").as_int();
			}
			else
			{
				Moss.Cost.push_back(std::make_pair(Item.attribute("ItemCat").as_int() * 512 + Item.attribute("ItemIndex").as_int(), Item.attribute("Cost").as_int()));
			}
		}

		for (pugi::xml_node Item : Node.node().child("Reward").children("Item"))
		{
			Moss.Rewards.insert(Item.attribute("Cat").as_int() * 512 + Item.attribute("Index").as_int());
		}

		if (Node.node().attribute("Active").as_bool() && Moss.Rewards.empty() == false)
		{
			this->m_Moss.push_back(Moss);
		}
	}

	if (this->LoadBosses(strData) == false)
	{
		return false;
	}

	printf("maps %d, monsters %d, places %d, items %d, warps %d, shops %d\n", (int)this->m_Tiles.size(), (int)this->m_Monsters.size(),
		(int)this->m_Spawns.size(), (int)this->m_Items.size(), (int)this->m_Warps.size(), (int)this->m_Shops.size());
	return true;
}

// the monsters with an item bag of their own, where they stand and which ones come with the golden invasion
bool CWorld::LoadBosses(const std::string& strData)
{
	WIN32_FIND_DATAA File;
	HANDLE hFile = FindFirstFileA((strData + "\\ItemBags\\Monster_(*").c_str(), &File);
	std::set<int> Bags;

	if (hFile != INVALID_HANDLE_VALUE)
	{
		do
		{
			Bags.insert(atoi(strchr(File.cFileName, '(') + 1));
		}
		while (FindNextFileA(hFile, &File));

		FindClose(hFile);
	}

	for (const WORLD_SPAWN& Spawn : this->m_Spawns)
	{
		if (Bags.count(Spawn.iMonster) && Spawn.iCount == 1 && this->m_Monsters[Spawn.iMonster].iLevel < 400)
		{
			this->m_Bosses.push_back({ Spawn.iMonster, Spawn.iMap, (Spawn.x1 + Spawn.x2) / 2, (Spawn.y1 + Spawn.y2) / 2, true, false });
		}
	}

	pugi::xml_document Doc;

	if (LoadXml(Doc, strData + "\\Events\\GoldenInvasion.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Spawn"))
	{
		for (int i = 1; i <= 4; i++)
		{
			int iMap = Node.node().attribute(("MapNumber" + std::to_string(i)).c_str()).as_int(-1);
			int iMonster = Node.node().attribute("Index").as_int();

			if (iMap >= 0)
			{
				this->m_Bosses.push_back({ iMonster, iMap, 0, 0, Bags.count(iMonster) != 0, true });
			}
		}
	}

	std::set<int> Known;

	for (const WORLD_BOSS& Boss : this->m_Bosses)
	{
		Known.insert(Boss.iMonster);
	}

	for (int iMonster : Bags)
	{
		if (Known.count(iMonster) == 0 && this->m_Monsters.count(iMonster))
		{
			this->m_Bosses.push_back({ iMonster, -1, 0, 0, true, false });
		}
	}

	if (LoadXml(Doc, strData + "\\Events\\InvasionManager.xml") == false)
	{
		return false;
	}

	for (pugi::xpath_node Node : Doc.select_nodes("//Invasion[@Type='2']/Start"))
	{
		if (Node.node().attribute("DayOfWeek").as_int(-1) == -1)
		{
			this->m_Invasions.push_back(Node.node().attribute("Hour").as_int() * 60 + Node.node().attribute("Minute").as_int());
		}
	}

	return true;
}

// the recipes as the client knows them: 88 bytes of counts per group, then 928 bytes each, XOR FC CF AB from the start of every part
bool CWorld::LoadMixes(const std::string& strFile, const std::string& strData)
{
	std::ifstream In(strFile, std::ios::binary);
	std::vector<char> Raw((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());

	if (Raw.size() < 88 + 928)
	{
		printf("%s: not found, the bots will not use the Chaos Goblin\n", strFile.c_str());
		return false;
	}

	static const BYTE btKey[3] = { 0xFC, 0xCF, 0xAB };
	std::map<int, int> Results;
	std::set<int> Groups = { 12, 14, 15, 16, 17, 18, 19, 20, 21 };

	for (const char* lpszFile : { "\\MasteryItemMix.xml", "\\MasteryItemMixInventory.xml" })
	{
		pugi::xml_document Doc;

		if (LoadXml(Doc, strData + lpszFile) == false)
		{
			return false;
		}

		for (pugi::xpath_node Node : Doc.select_nodes("//CombinationResult/Mix"))
		{
			Results[Node.node().attribute("ID").as_int()] = Node.node().attribute("RandomID") && Node.node().attribute("RandomID").as_int(-1) >= 0 ? -1 :
				Node.node().attribute("Cat").as_int() * 512 + Node.node().attribute("Index").as_int();
		}
	}

	int iCounts[22];
	memcpy(iCounts, &Raw[0], sizeof(iCounts));

	if ((size_t)std::accumulate(iCounts, iCounts + 22, 0) * 928 + 88 != Raw.size())
	{
		for (int i = 0; i < 88; i++)
		{
			Raw[i] ^= btKey[i % 3];
		}

		memcpy(iCounts, &Raw[0], sizeof(iCounts));
	}

	size_t iPos = 88;

	for (int iGroup = 0; iGroup < 22; iGroup++)
	{
		for (int i = 0; i < iCounts[iGroup] && iPos + 928 <= Raw.size(); i++, iPos += 928)
		{
			int iValue[232];

			for (int n = 0; n < 928; n++)
			{
				Raw[iPos + n] ^= btKey[n % 3];
			}

			memcpy(iValue, &Raw[iPos], sizeof(iValue));
			WORLD_MIX Mix;
			Mix.iGroup = iGroup;
			Mix.iCode = iValue[1];
			Mix.iMoney = iValue[16];
			Mix.bMoneyPerRate = (iValue[15] & 0xFF) == 'B';
			Mix.iMaxRate = iValue[82];
			Mix.iResult = Results.count(Mix.iCode) ? Results[Mix.iCode] : -1;
			Mix.bInventory = Groups.count(iGroup) != 0;

			for (int n = 0; n < iValue[231] && n < 8; n++)
			{
				const int* m = &iValue[87 + n * 18];
				Mix.Materials.push_back({ m[0] & 0xFFFF, (m[0] >> 16) & 0xFFFF, m[1], m[3], m[5], m[7], m[8], m[9], m[10], m[11], m[12], m[15], m[16], m[17] });
			}

			if (Mix.iCode == 36 && Mix.Materials.empty() == false)	// the item gets its 380 option here
			{
				Mix.Materials[0].iFlags = MIX_FLAG_TAKES_380;
			}

			if (Mix.iCode == 2004)	// one range over the three chaos weapons and all that lies between them
			{
				for (int iWeapon : { 2 * 512 + 6, 4 * 512 + 6, 5 * 512 + 7 })
				{
					Mix.Materials[0].iFrom = Mix.Materials[0].iTo = iWeapon;
					this->m_Mixes.push_back(Mix);
				}

				continue;
			}

			this->m_Mixes.push_back(Mix);
		}
	}

	printf("mixes %d, Moss %d, bosses %d\n", (int)this->m_Mixes.size(), (int)this->m_Moss.size(), (int)this->m_Bosses.size());
	return this->m_Mixes.empty() == false;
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

// the class quests and the master tree
bool CWorld::LoadQuests(const std::string& strData)
{
	static const char* Classes[16] = { "DarkWizard", "DarkKnight", "FairyElf", "MagicGladiator", "DarkLord", "Summoner", "RageFighter", "GrowLancer", "RuneWizard", "Slayer",
		"GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader" };
	pugi::xml_document Doc;

	if (LoadXml(Doc, strData + "\\ClassQuest.xml") == false)
	{
		return false;
	}

	for (pugi::xml_node Node : Doc.child("ClassQuest").children("QuestInfo"))
	{
		WORLD_QUEST Quest;
		Quest.iIndex = Node.attribute("Index").as_int();
		Quest.iNpc = Node.attribute("SubType").as_int();
		Quest.strName = Node.attribute("Name").as_string();
		for (pugi::xml_node Condition : Node.child("QuestCondition").children("Condition"))
		{
			Quest.Conditions.push_back({ Condition.attribute("Type").as_int(), Condition.attribute("Index").as_int(), Condition.attribute("MinLevel").as_int(), Condition.attribute("ReqMoney").as_int() });
		}

		for (pugi::xml_node Job : Node.child("QuestJob").children("Job"))
		{
			WORLD_QUEST_JOB Info;
			Info.iType = Job.attribute("Type").as_int();
			Info.iNeed = Job.attribute("ReqItemCat").as_int();
			Info.iNeedIndex = Job.attribute("ReqItemIndex").as_int();
			Info.iLevel = Job.attribute("ItemLevel").as_int();
			Info.iCount = Job.attribute("ItemCount").as_int();
			Info.iMinLevel = Job.attribute("MonsterMinLevel").as_int();
			Info.iMaxLevel = Job.attribute("MonsterMaxLevel").as_int();
			Info.iReward = Job.attribute("RewardType").as_int();
			Info.iRewardSub = Job.attribute("RewardSubType").as_int();
			Info.iRewardCount = Job.attribute("RewardCount").as_int();
			Info.iLink = Job.attribute("LinkConditionIndex").as_int();

			for (int i = 0; i < 16; i++)
			{
				Info.iClass[i] = Job.attribute(Classes[i]).as_int();
			}

			Quest.Jobs.push_back(Info);
		}

		this->m_Quests.push_back(Quest);
	}

	if (LoadXml(Doc, strData + "\\Skills\\SkillTreeData_3rd.xml") == false)
	{
		return false;
	}

	static const int s_iBit[16] = { 1, 0, 2, 4, 5, 3, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };	// Blade Master 1, Grand Master 2, High Elf 4, Dimension Master 8...

	for (int i = 0; i < 16; i++)
	{
		for (pugi::xml_node Class : Doc.child("MasterSkillTree").children("Class"))
		{
			for (pugi::xml_node Tree : Class.children("Tree"))
			{
				for (pugi::xml_node Skill : Tree.children("Skill"))
				{
					if (Class.attribute("ID").as_int() >> s_iBit[i] & 1)
					{
						this->m_Masters.push_back({ i, Skill.attribute("MagicNumber").as_int(), Skill.attribute("ReqMinPoint").as_int(), Skill.attribute("MaxPoint").as_int(), Skill.attribute("ParentSkill1").as_int(),
							Skill.attribute("ParentSkill2").as_int(), Skill.attribute("Name").as_string() });
					}
				}
			}
		}
	}

	if (LoadXml(Doc, strData + "\\Skills\\SkillTreeData_4th.xml") == false)
	{
		return false;
	}

	for (int i = 0; i < 16; i++)
	{
		for (pugi::xml_node Class : Doc.child("MasterSkillTree4th").children("Class"))
		{
			for (pugi::xml_node Skill : Class.children("Skill"))
			{
				if (Class.attribute("ID").as_int() == i + 1)
				{
					this->m_Tree4.push_back({ i, Skill.attribute("Group").as_int(), Skill.attribute("Line").as_int(), Skill.attribute("Index").as_int(), Skill.attribute("ReqMinPoint").as_int(), Skill.attribute("MaxPoint").as_int() });
				}
			}
		}
	}

	return this->m_Quests.empty() == false;
}
