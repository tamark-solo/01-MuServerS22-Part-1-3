// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
//------------------------------------------
// GameMain.cpp
//------------------------------------------
// GS-N 0.99.60T 0x004F4490
//	GS-N	1.00.18	JPN	0x0051FE00	-	Completed
#include "stdafx.h"
#include "DynamicOptionSystem.h"
#include "CustomBuffSystem.h"
#include "EGSetBonus.h"
#include "CustomMapRequirements.h"
#include "ItemSellPrice.h"
#include "ItemUpgradeRestriction.h"
#include "ChaosBox.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "InstanceSystem.h"
#include "Labyrinth.h"
#include "ClassQuestZone.h"
#include "HarmonyOptionRenewal.h"
#include "CollectItemCount.h"
#include "MasteryItem.h"
#include "GrowthArmor.h"
#include "LegendaryItem.h"
#include "AbilityCard.h"
#include "ArtifactSystem.h"
#include "BossBattleEvent.h"
#include "BombGameMng.h"
#include "JewelBingoMng.h"
#include "BaseBallMng.h"
#include "SkillTree4th.h"
#include "SocketItemMix.h"
#include "ResetSystem.h"
#include "BuffOverride.h"
#include "EnchantItemMix.h"
#include "Lang.h"
#include "gamemain.h"
#include "winutil.h"
#include "GameServer.h"
#include "DirPath.h"
#include "TLog.h"
#include "wsJoinServerCli.h"
#include "DoppelGanger.h"
#include "DSProtocol.h"
#include "CLoginCount.h"
#include "LoginQueue.h"
#include "MapClass.h"
#include "MonsterRegenSystem.h"
#include "WzUdp.h"
#include "classdef.h"
#include "prodef.h"
#include "wsGameServer.h"
#include "EledoradoEvent.h"
#include "ObjUseSkill.h"
#include "WhisperCash.h"
#include "MasterLevelSkillTreeSystem.h"
#include "SProtocol.h"
#include "ChaosCastle.h"
#include "DevilSquare.h"
#include "Gate.h"
#include "user.h"
#include "StatMng.h"
#include "PacketCheckSum.h"
#include "DragonEvent.h"
#include "AttackEvent.h"
#include "MapServerManager.h"
#include "QuestInfo.h"
#include "SkillHitBox.h"
#include "ItemDropControl.h"
#include "EventManagement.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"
#include "EDSProtocol.h"
#include "ConMember.h"
#include "GMMng.h"
#include "BuffScriptLoader.h"
#include "BattleSoccerManager.h"
#include "GuildClass.h"
#include "MoveCommand.h"
#include "BloodCastle.h"
#include "Shop.h"
#include "ItemAddOption.h"
#include "Kanturu.h"
#include "KanturuMonsterMng.h"
#include "SkillAdditionInfo.h"
#include "TMonsterSkillElement.h"
#include "TMonsterSkillUnit.h"
#include "TMonsterSkillManager.h"
#include "TMonsterAIElement.h"
#include "TMonsterAIAutomata.h"
#include "TMonsterAIUnit.h"
#include "TMonsterAIRule.h"
#include "TMonsterAIGroup.h"
//Added by HermeX
#include "Crywolf.h"
#include "CrywolfAltar.h"
#include "CashShop.h"
#include "CashLotterySystem.h"
#include "ImperialGuardian.h"
#include "MonsterStatCalc.h"
#include "Raklion.h"
#include "RaklionMonsterMng.h"
#include "BonusEvent.h"
#include "AntiSwear.h"
#include "ObjCalCharacter.h"
#include "MiracleBoxShop.h"
#include "RuudStore.h"
#include "PlayTimeEvent.h"
#include "BlessingBoxEvent.h"
#include "AnniversaryEvent.h"
#include "GodOfDarkness.h"
#include "JewelsManager.h"
#include "MuHelperPlus.h"
#include "MonsterSoul.h"
#include "ConfusionStone.h"
#include "AttackSpeedData.h"
#include "NoticeSystem.h"
#include "MapMoveNpc.h"
#include "ComboSkill.h"
#include "StarterInventory.h"
#include "ItemBankMng.h"
#include "DailyRewards.h"
#include "LimitedUseCommand.h"
#include "ConsumeItem.h"
#include "AntiLag.h"
#include "CoinStealSystem.h"
#include "CustomRankSystem.h"
#include "HideAndSeek.h"
#include "RaffleEvent.h"
#include "IceWindValley.h"
#include "UseItemSystem.h"
#include "JewelUpgradeSystem.h"
#include "CAntiAFK.h"
#include "ItemAutoExchange.h"
#include "ItemOverlapUpgrade.h"
#include "CustomQuest.h"
#include "QuestSystem.h"
#include "ItemRestriction.h"
#include "ExtendedOptionSystem.h"
#include "StaticOptionSystem.h"
#include "RegenSpawnZone.h"
#include "MonsterRegenSpanTime.h"
#include "MovePlayers.h"
#include "gObjMonster.h"
#include "MapPenalty.h"
#include "PetTrainerMix.h"
#include "ScoreBanner.h"
#include "MonsterDropCondition.h"
#include "MuQuest.h"
#include "GuideQuest.h"
#include "LevelUpCompensation.h"
#include "LevelUpReward.h"
#include "DeathExpPotionMng.h"
#include "ArchangelWeapon.h"
#include "HuntingRecord.h"
#include "ScrambleWords.h"
#include "ItemDecomposition.h"
#include "WingGradedOption.h"
#include "EarringAttribute.h"
#include "WingVoucherMng.h"
#include "EvoMon.h"
#include "GremoryCase.h"
#include "EventMapPoint.h"
#include "configread.h"
#include "VipSys.h"
#include "NewsSystem.h"
#include "PentagramSystem.h"
#include "PentagramMixSystem.h"
#include "LogToFile.h"
#include "MapAttribute.h"
#include "NewPVP.h"
#include "MonsterKillCount.h"
#include "PeriodItemEx.h"
#include "ExpManager.h"
#include "BagManager.h"
#include "LuckyItemManager.h"
#include "SkillUseTime.h"
#include "ProhibitedSymbols.h"
#include "TUnion.h"
#include "MuunSystem.h";
#include "ItemOptionTypeMng.h"
#include "SendNPCInfo.h"
#include "ChaosCastleFinal.h"
#include "MineSystem.h"
#include "ObjAttack.h"
#include "IllusionTempleEvent_Renewal.h"
#include "IllusionTempleLeagueEvent.h"
#include "AcheronGuardianEvent.h"
#include "StatSpecialize.h"
#include "OfflineLevelling.h"
#include "DevilSquareFinal.h"
#include "DevilSquareNormal.h"
#include "BotSystem.h"
#include "GensSystem.h"
#include "Marry.h"
#include "EventMonSetBase.h"
#include "SkillSafeZoneUse.h"

//+-----------------------------------------
//	Castle Siege
//+-----------------------------------------
#include "CastleDeepEvent.h"
#include "LastManStanding.h"
#include "FormulaData.h"
#include "LuaSkill.h"
#include "LuaPlugin.h"
//------------------------------------------
// GameMain.cpp Variables
//------------------------------------------

BOOL JoinServerConnected;
BOOL DataServerConnected;
BOOL GameServerCreated;
BOOL IsEventChipServerConnected;
CDragonEvent * DragonEvent;
CAttackEvent * AttackEvent;
WzUdp gUdpSoc;	// line 256
BOOL SpeedHackPlayerBlock;
int	 gCheckSumSwitch;
int  gSpeedHackPenalty;
BOOL gEnableEventNPCTalk;
BOOL gEnableServerDivision;
char gStalkProtocolId[11];
BOOL gXMasEvent;
BOOL gFireCrackerEvent;
BOOL gHeartOfLoveEvent;
BOOL gMedalEvent;
BOOL gWriteSkillLog;
BOOL g_bStoneItemDrop;
int g_iHiddenTreasureBoxOfflineRate;
BOOL bIsIgnorePacketSpeedHackDetect;
BOOL gIsKickDetecHackCountLimit;
BOOL gWriteChatLog;
BOOL gDisconnectHackUser;
BOOL GSInfoSendFlag = FALSE;

///////////////////////////////////////////////////////////////////////////////

DWORD JoinServerDCTime = 0;

CwsGameServer wsGServer;	// line : 213GameServer
wsJoinServerCli wsJServerCli;	// line : 214 Join Server
wsJoinServerCli wsDataCli;	// line : 215 DataServer
wsJoinServerCli wsExDbCli;	// line : 239 Extra DataBase Server
CDirPath gDirPath;	// line : 248 Directory Path
MapClass MapC[MAX_MAP_SLOT];	// line 249	// Map Manager (+ instance map slots)
char g_szMapAttrFile[MAX_NUMBER_MAP][65];	// terrain file of each map (instance maps reload it)
CMonsterAttr gMAttr;	// line 250
CMonsterSetBase gMSetBase;	// line 251
classdef DCInfo;	// line 252:
CWhisperCash WhisperCash;	// line 253
PartyClass gParty;	// line 254

CGuildClass Guild;	// line 265

CLoginCount gLCount[3];	// line 329

UINT64 * gLevelExperience;
char szGameServerExeSerial[24];


float gDarkSpiritAddExperience;
int  g_iUseCharacterAutoRecuperationSystem;
int  g_iCharacterRecuperationMaxLevel;
int g_iServerGroupGuildChatting;
int g_iServerGroupUnionChatting;
int g_iFenrirRepairRate;
int g_iFenrirDefaultMaxDurSmall;
int g_iFenrirElfMaxDurSmall;
int g_iFenrir_01Level_MixRate;
int g_iFenrir_02Level_MixRate;
int g_iFenrir_03Level_MixRate;
int g_iSkillDistanceCheck;
int g_iSkillDistanceCheckTemp;
int g_iSkillDistanceKick;
int g_iSkillDistanceKickCount;
int g_iSkillDiatanceKickCheckTime;
int g_iShadowPhantomMaxLevel;

int g_MaxStrength;
int g_MaxAgility;
int g_MaxVitality;
int g_MaxEnergy;
int g_MaxCommand;

DWORD dwgCheckSum[MAX_CHECKSUM_KEY];
BOOL g_bCastleGuildDestoyLimit;
DWORD  gItemNumberCount;
BOOL gStalkProtocol;
int  giKundunRefillHPSec;
int  giKundunRefillHP;
int  giKundunRefillHPAdd;	// Common.ini [Kundun] RefillHPAddValue
int  giKundunRefillHPTime;
int  giKundunHPLogSaveTime;
BOOL gUseNPGGChecksum;
int g_ShieldSystemOn;
int g_ShieldAutoRefillOn;
int g_ShieldAutoRefillOnSafeZone;
BOOL g_bShieldComboMissOptionOn;
int g_iShieldPotionLv1MixSuccessRate;
int g_iShieldPotionLv1MixMoney;
int g_iShieldPotionLv2MixSuccessRate;
int g_iShieldPotionLv2MixMoney;
int g_iShieldPotionLv3MixSuccessRate;
int g_iShieldPotionLv3MixMoney;

////////////////////////////////////////////////////////////////////

char szClientVersion[8]="000000";
bool g_bClientVersionCheck = false;	// Common.ini [General] ClientVersion parsed (CConfigread::ReadConfig)
BOOL bCanTrade=1;
BOOL bCanChaosBox=1;
BOOL bCanWarehouseLock=1;

BOOL gEnableBattleSoccer=1;
int  gLootingTime=3;
int  IsMultiWareHouse=1;
int  g_WareHouseCount=3;
int gItemDisapearTime=120;
BOOL gCreateCharacter=1;
BOOL gItemSerialCheck=1;
int  g_XMasEvent_ItemDropRateForStarOfXMas=2;
int  g_ItemDropRateForGoldMedal=2;
int  g_ItemDropRateForSilverMedal=2;
int  gDQChaosSuccessRateLevel1=75;
int  gDQChaosSuccessRateLevel2=70;
int  gDQChaosSuccessRateLevel3=65;
int  gDQChaosSuccessRateLevel4=60;
int  gDQChaosSuccessRateLevel5=55;
int  gDQChaosSuccessRateLevel6=50;
int	 gDQChaosSuccessRateLevel7=45;
DWORD  gAttackSpeedTimeLimit=130;
DWORD  gHackCheckCount=5;
float gDecTimePerAttackSpeed=5.33f;
int  gMinimumAttackSpeedTime=8;
int  gDetectedHackKickCount=10;
int  gQuestNPCTeleportTime=60;
int  gZenDurationTime=30;

short gPostLevel;
int gPostMoney;
char gIsDropCmd;


int gSetPartyExp2;
int gSetPartyExp3;
int gSetPartyExp4;
int gSetPartyExp5;
int gPartyExp1;
int gPartyExp2;
int gPartyExp3;
int gPartyExp4;
int gPartyExp5;


int gWeaponDefenseDamage;
int gWeaponAttackDamage;


CLogToFile * GMLog;
CLogToFile * MsgLog;
CLogToFile * TradeLog;
CLogToFile * AntiHackLog;
CLogToFile * BotShopLog;
CLogToFile * SerialCheck;
CLogToFile * TradePacketTraceLog;
CLogToFile * UserWatchTraceLog;

void CheckSumFileLoad(char* szCheckSum);

void GameMainInit(HWND hWnd)
{
	ItemSerialCreateSend = ItemCreate;
	srand(time(nullptr));

	g_ConfigRead.ReadServerInfo(true);
	g_ConfigRead.SetEventTable();

	g_Log.LogInit(g_ConfigRead.server.IsLogCreate(), g_ConfigRead.server.GetLogMaxFileSize());

	char Path[60];
	char IGCPath[60];
	char ServerDataPath[60];
	char ServerIGCDataPath[60];

	wsprintf(Path, "..\\data-%d\\", g_ConfigRead.server.GetGameServerCode());
	wsprintf(ServerDataPath, "..\\data-%d", g_ConfigRead.server.GetGameServerCode());
	wsprintf(ServerIGCDataPath, "..\\IGCData-%d", g_ConfigRead.server.GetGameServerCode());

	WIN32_FIND_DATA wfd;
	HANDLE hFind = FindFirstFile(ServerDataPath, &wfd);

	if (hFind == INVALID_HANDLE_VALUE)	// a data folder of this server code
	{
		wsprintf(Path, "..\\data\\");
		if (GetFileAttributes("..\\IGCData") != INVALID_FILE_ATTRIBUTES)
		{
			wsprintf(IGCPath, "..\\IGCData\\");
		}
		else
		{
			wsprintf(IGCPath, "..\\Data\\");
		}
	}
	else
	{
		FindClose(hFind);
		if (GetFileAttributes(ServerIGCDataPath) != INVALID_FILE_ATTRIBUTES)
		{
			wsprintf(IGCPath, "..\\IGCData-%d\\", g_ConfigRead.server.GetGameServerCode());
		}
		else
		{
			wsprintf(IGCPath, "..\\data-%d\\", g_ConfigRead.server.GetGameServerCode());
		}
	}

	// S22 GameServer.ini [Logs] channels (dump 1402A4ED0): path, <Name>Create and LogFileMaxSizeInMB
	int iLogSize = g_ConfigRead.server.GetLogMaxFileSize();

	GMLog = new CLogToFile("GM_LOG", g_ConfigRead.server.GetGMLogPath(), iLogSize, g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_GM));
	TradeLog = new CLogToFile("TRADE_LOG", g_ConfigRead.server.GetTradeLogPath(), iLogSize, g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_TRADE));
	MsgLog = new CLogToFile("MSG_LOG", g_ConfigRead.server.GetMsgLogPath(), iLogSize, g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_MESSAGE));
	AntiHackLog = new CLogToFile("ANTIHACK_LOG", g_ConfigRead.server.GetAntiHackLogPath(), iLogSize, g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_ANTIHACK));
	BotShopLog = new CLogToFile("BOT_SHOP_LOG", g_ConfigRead.server.GetBotShopLogPath(), iLogSize, g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_BOTSHOP));
	SerialCheck = new CLogToFile("SERIAL_CHECK_LOG", g_ConfigRead.server.GetSerialCheckLogPath(), iLogSize, g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_SERIALCHECK));
	TradePacketTraceLog = new CLogToFile("TRADE_PROTOCOL_TRACE", g_ConfigRead.server.GetLogChannelPath(LOG_CHANNEL_TRADEPACKETTRACE), iLogSize,
		g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_TRADEPACKETTRACE));
	UserWatchTraceLog = new CLogToFile("WATCH_PROTOCOL_TRACE", g_ConfigRead.server.GetLogChannelPath(LOG_CHANNEL_USERWATCHTRACE), iLogSize,
		g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_USERWATCHTRACE));

	gDirPath.SetFirstPath(Path);
	strcpy(g_ConfigRead.IGCData, IGCPath);

	Lang.Init();
	
	gCheckSumSwitch = FALSE;	// S22: no main.exe checksum check (9.5 commonserver.cfg CheckSumCheck)

	// Initialize classes ( gObj related )
	gObjInit();
	gMSetBase.Init();
	gParty.Init();
	g_OffLevel.Initiate();

	DragonEvent = new CDragonEvent;
//	g_Log.AddC(TColor::Red,"%s %s %s %d %s %s %d %i %s %d %d");
	if ( DragonEvent == 0 )
	{
		g_Log.MsgBox("CDragonEvent - Memory allocation error");	// Memory allocation error
		return;
	}

	AttackEvent = new CAttackEvent;
	
	if ( AttackEvent == 0 )
	{
		g_Log.MsgBox("AttackEvent - Memory allocation error");	// Memory allocation error
		return;
	}

	if ( gUdpSoc.CreateSocket() == 0)
	{
		g_Log.MsgBox("UDP Socket create error");
		return;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		g_SendNPCInfo.LoadScript(g_ConfigRead.GetPath("\\Map\\MiniMap_BattleCore.xml"));
	}

	else
	{
		g_SendNPCInfo.LoadScript(g_ConfigRead.GetPath("\\Map\\MiniMap.xml"));
	}

	g_ConfigRead.ReadServerInfo(false);	// GameServer.ini MapServerInfoFilePath needs the data folder
	g_MapServerManager.LoadData((char *)g_ConfigRead.server.GetMapServerInfoPath());
	ReadCommonServerInfo();
	// AntiAFK.xml reading disabled on request (file not shipped): the CAntiAFK constructor leaves it off. Dump loads it at 14030DA50
	//g_AntiAFK.Load(g_ConfigRead.GetPath("AntiAFK.xml"));
	g_MonsterStatCalc.LoadCustomScript(g_ConfigRead.GetPath("\\Monsters\\MonsterStatCalcCustom.xml"));	// dump 14054ADF0, after AntiAFK.xml

	DWORD dwThreadId;
	CreateThread(NULL, NULL, (LPTHREAD_START_ROUTINE)GameServerInfoSend, NULL, NULL, &dwThreadId);

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		g_CastleSiege.Clear();

		if (g_CastleSiege.Ready(g_MapServerManager.GetMapSvrGroup()) == TRUE)
		{
			if (g_CastleSiege.LoadData(g_ConfigRead.GetPath("\\Events\\CastleSiege.xml")))
			{
				g_CastleSiege.LoadPreFixData(g_ConfigRead.GetPath("\\Events\\CastleSiege.xml"));
				g_CastleSiege.SetDataLoadState(CASTLESIEGE_DATALOAD_2);
			}
		}
	}

	InitBattleSoccer();

	gMAttr.LoadAttr(g_ConfigRead.GetPath("\\Monsters\\MonsterList.xml"));
	gMSetBase.LoadSetBase(g_ConfigRead.GetPath("\\Monsters\\MonsterSpawn.xml"));
	gEventMSetBase.LoadScript(g_ConfigRead.GetPath("\\Monsters\\MonsterSpawn_Event.xml"));

	if ( gLevelExperience != NULL )
	{
		delete [] gLevelExperience;
	}

	gLevelExperience = new UINT64[g_ConfigRead.data.common.UserMaxLevel+1];

	if ( gLevelExperience == NULL )
	{
		g_Log.MsgBox("error - memory allocation failed");
		return;
	}

	gLevelExperience[0]=0;

	MULua * TempLua = new MULua(false);
	TempLua->DoFile(g_ConfigRead.GetPath("\\Scripts\\Misc\\ExpCalc.lua"));
	double exp = 0.0;

	for (int n=1;n<=g_ConfigRead.data.common.UserMaxLevel;n++)
	{
		TempLua->Generic_Call("SetExpTable_Normal", "i>d", n, &exp);
		gLevelExperience[n] = exp;
		g_Log.Add("[NORMAL EXP] [LEVEL %d] [EXP %I64d]", n, gLevelExperience[n]);
	}

	delete TempLua;

	g_MasterLevelSkillTreeSystem.SetExpTable();

	LoadMapFile();
	g_ShopMng.LoadShopList(g_ConfigRead.GetPath("ShopList.xml"));
	wsGServer.CreateSocket(hWnd);
	GameMonsterAllAdd();
	g_LastManStanding.SpawnRegNPC();
	//g_BotSystem.Init();

	g_PeriodItemEx.Initialize();
	g_CMuunSystem.Initialize();

	if (g_OffLevel.b_Enabled == true)
	{
		g_OffLevel.StartThread();
	}
}

int GetWarehouseUsedHowMuch(int UserLevel, BOOL IsLock)
{
	if (g_ConfigRead.data.common.FreeWarehouse == true)
	{
		return 0;
	}

	int rZen=0;
	rZen = (UserLevel * UserLevel)* 0.1 * 0.4;

	if (bCanWarehouseLock == TRUE)
	{
		if ( IsLock != 0)
		{
			rZen = rZen + ( UserLevel * 2 );
		}
	}
	if ( rZen < 1 )
	{
		rZen=1;
	}

	if ( rZen >= 1000 )
	{
		rZen = (rZen/100)*100;
	}
	
	else if ( rZen >= 100 )
	{
		rZen = (rZen/10)*10;
	}
	
	if ( rZen == 0 )
	{
		rZen=1;
	}
	
	return rZen;
}

// S22 IGC.GameServer_R_dump.exe sub_1403FDCB0: initial MonsterSpawn positions,
// Crywolf registration and EvoMon enrollment. Event initialization tail transfers
// to protected code; its existing SDK integrations remain unchanged here.
// Corrections: release failed spawns; register Crywolf monsters only once.
void GameMonsterAllAdd()
{
	#if(GAMESERVER_UPDATE>=2201)

	for (int n = 0; n < gMSetBase.m_Count; n++)
	{
		if (DS_MAP_RANGE(gMSetBase.m_Mp[n].m_MapNumber) != FALSE)
		{
			continue;
		}

		if (g_EvoMonRenewal.IsEvolutionMonster(gMSetBase.m_Mp[n].m_Type) == true && (g_EvoMonRenewal.IsEnable() == false ||
			g_ConfigRead.server.GetServerType() == SERVER_MARKET || g_ConfigRead.server.GetServerType() == SERVER_ARCA))
		{
			continue;
		}

		int result = gObjAddMonster(gMSetBase.m_Mp[n].m_MapNumber);

		if (ObjectMaxRange(result) != FALSE)
		{
			LPOBJ lpMonster = &gObj[result];

			if (gObjSetPosMonster(result, n) == FALSE || gObjSetMonster(result, gMSetBase.m_Mp[n].m_Type) == FALSE)
			{
				gObjDel(result);
				continue;
			}

			if (g_EvoMonRenewal.IsEvolutionMonster(gMSetBase.m_Mp[n].m_Type) == true)
			{
				g_EvoMonRenewal.AddFieldEvolutionMonster(result, gMSetBase.m_Mp[n].m_Type);
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				if (lpMonster->Class == 216)
				{
					g_CastleSiege.SetCrownIndex(result);
				}

				if (CRYWOLF_MAP_RANGE(lpMonster->MapNumber))
				{
					if (lpMonster->Type == OBJ_NPC)
					{
						if (lpMonster->Class == 406 || lpMonster->Class == 407)
						{

						}
						else if (CRYWOLF_ALTAR_CLASS_RANGE(lpMonster->Class)) //Altar?
						{
							g_Crywolf.m_ObjSpecialNPC.AddObj(result);
						}
						else
						{
							g_Crywolf.m_ObjCommonNPC.AddObj(result);
						}
					}
				}

			}

			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE && CHECK_CLASS(lpMonster->MapNumber, MAP_INDEX_CRYWOLF_FIRSTZONE))
			{
				if (lpMonster->Type == OBJ_MONSTER)
				{
					g_Crywolf.m_ObjCommonMonster.AddObj(result);
				}
			}
		}
	}

	g_DevilSquare.Init();
	g_BloodCastle.Init();
	g_ChaosCastle.Init();
	g_CastleDeepEvent.Init();
	g_Crywolf.Init();
	g_Kanturu.Init();
	g_Raklion.Init();
	g_DoppelGanger.DoppelgangerProcessInit();
	g_ImperialGuardian.ImperialGuardianProcessInit();
	g_RingAttackEvent.Init();
	g_XMasAttackEvent.Init();
	g_ArcaBattle.Init();
	g_AcheronGuardianEvent.Init();
	g_BossBattleEvent.Init();
	g_FereaBossZone.FereaBossZoneInit();
	g_NixiesLakeBossZone.InitNixiesBossZone(0);
	g_ChaosCastleFinal.Init();
	g_DevilSquareFinal.DSFEventInit();
	g_DevilSquareNormal.DSNEventInit();
	g_IT_Event.ITR_EventInit();
	g_IllusionTempleLeagueEvent.IllusionTempleLeague_EventInit();
	g_LastManStanding.Init();

	g_ShopMng.SetShopNpcs();
	g_MapMoveNpc.SetNpc();	// Plugins\\MapMoveNPC.xml NPCs
	g_MineSystem.SetTwinklesInfo();
	g_BotSystem.Init();
	#endif
}



// Local S22 group lifecycle integration for sub_140547960/sub_140548EE0.
void GameMonsterAllCloseAndReLoad()
{
	#if(GAMESERVER_UPDATE>=2201)
	g_MonsterRegenSystem.ClearMonsters();
	#endif

	for (int n = 0; n < g_ConfigRead.server.GetObjectMaxMonster(); n++)
	{
		if (ObjectMaxRange(n) == FALSE)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[n];

		if ( lpObj->Type == OBJ_MONSTER || lpObj->Type == OBJ_NPC )
		{
			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				if (lpObj->m_btCsNpcType)
				{
					continue;
				}
			}

			if ( lpObj->m_iCurrentAI )
			{
				lpObj->Live = FALSE;
				gObjViewportListProtocolDestroy(lpObj);
				gObjViewportClose(lpObj);
			}
			
			gObjDel(n);
		}

		if ( lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ISBOT == true )
		{
			lpObj->Type = OBJ_EMPTY;
			delete lpObj->m_PlayerData;
			lpObj->m_PlayerData = nullptr;
			gObjDel(n);
		}
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		g_Crywolf.m_ObjCommonNPC.Reset();
		g_Crywolf.m_ObjSpecialNPC.Reset();
		g_Crywolf.m_ObjCommonMonster.Reset();
		g_Crywolf.m_ObjSpecialMonster.Reset();
	}

	gMAttr.LoadAttr(g_ConfigRead.GetPath("\\Monsters\\MonsterList.xml"));
	gMSetBase.LoadSetBase(g_ConfigRead.GetPath("\\Monsters\\MonsterSpawn.xml"));
	gEventMSetBase.LoadScript(g_ConfigRead.GetPath("\\Monsters\\MonsterSpawn_Event.xml"));
	// dump 1403FE1F0: the regen times, the quest NPC teleports and the monster events are loaded again too
	g_MonsterRegenSpanTime.Load(g_ConfigRead.GetPath("\\Monsters\\MonsterRegenSpanTime.xml"));
	#if(GAMESERVER_UPDATE>=2201)
	// Local reload integration for CMonsterRegenSystem sub_140547960.
	g_MonsterRegenSystem.LoadScript(g_ConfigRead.GetPath("\\Monsters\\MonsterSpawn_Group.xml"));
	#endif
	gQeustNpcTeleport.Load("Marlon", 229, g_ConfigRead.GetPath("\\Quests\\QuestNPCTeleport.xml"));
	gQuestExpNpcTeleport.Load("Zyro", 568, g_ConfigRead.GetPath("\\Quests\\QuestNPCTeleport.xml"));
	gEledoradoEvent.Init();
	AttackEvent->LoadScript(g_ConfigRead.GetPath("\\Events\\AttackEvent.xml"));
	DragonEvent->LoadScript(g_ConfigRead.GetPath("\\Events\\DragonEvent.xml"));

	g_IT_Event.ResetPosNum();	// 1404C1E40
	g_IllusionTempleLeagueEvent.ResetPosNum();	// 1404C3AC0
	g_HideAndSeek.ResetNpcIndex();	// the hidden NPC was deleted above
	gObjMonCount = 0;
	GameMonsterAllAdd();
}

void GameMainFree()
{
	GDGameServerInfoSave();
	gObjEnd();
	gMSetBase.Delete();
	gParty.Delete();
	ClearBattleSoccer();
	UnionManager.DelAllUnion();
	delete TradeLog;
	delete MsgLog;
	delete GMLog;
	delete AntiHackLog;
	delete [] gLevelExperience;
	delete AttackEvent;
	delete DragonEvent;
	delete BotShopLog;
	delete SerialCheck;
}

// S22 IGC.GameServer_R_dump.exe sub_140663D50 (gObjDisconnectWithReconnect, menu 32993 of WndProc 140402930 / 140402BD4): sets
// gDisconnect (140D878BC, as gObjAllLogOut 140663A80), calls the Lua onDisconnectAllPlayersWithReconnect (sub_1406A8850 /
// sub_140663E10: CLuaPlugin::Call when Lua is on, the packets sent by the script are flushed after it; here they go out in place),
// saves and deletes the off-trade / off-level characters and closes every user connection without the C1 FA:A5 of
// gObjAllDisconnect, so the clients keep their auto reconnect. As after gObjAllLogOut, gDisconnect stays set: new connections
// (gObjAddSearch), the server info to the ConnectServer and gObjFind stop until the server is restarted
void gObjDisconnectWithReconnect()
{
	gDisconnect = 1;

	if (g_LuaPlugin.IsLoaded() == true)
	{
		g_LuaPlugin.Call("onDisconnectAllPlayersWithReconnect", "");
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected <= PLAYER_EMPTY || lpObj->Type != OBJ_USER)
		{
			continue;
		}

		if (lpObj->m_bOff != false)
		{
			GJSetCharacterInfo(lpObj, n, FALSE);
			lpObj->m_bOff = false;
			gObjDel(n);
		}

		IOCP.ResponErrorCloseClient(n);
	}
}

BOOL GMJoinServerConnect(LPSTR ConnectServer, DWORD wMsg)
{
	if ( wsJServerCli.GetConnect() == TRUE )
	{
		return TRUE;
	}

	wsJServerCli.CreateSocket(ghWnd);
	wsJServerCli.SetProtocolCore(SProtocolCore, 1);	// dump 1403FE5E0 (VM, emulated): server type 1 (JoinServer)
	int result = wsJServerCli.Connect(ConnectServer, g_ConfigRead.server.GetJoinServerPort(), wMsg);

	if ( result == 0 )
	{
		return FALSE;
	}

	GJServerLogin();

	g_Log.Add("JoinServer connect IP [ %s ] PORT [ %d ]", ConnectServer, g_ConfigRead.server.GetJoinServerPort());	// dump 1403FE6BC
	return TRUE;

}

BOOL GMDataServerConnect(char* ConnectServer, WPARAM wMsg)
{
	if ( wsDataCli.GetConnect() == TRUE )
	{
		return TRUE;
	}

	wsDataCli.CreateSocket(ghWnd);
	wsDataCli.SetProtocolCore(DataServerProtocolCore, 2);	// dump 1403FE6E0 (VM, emulated): server type 2 (DataServer)
	int result = wsDataCli.Connect(ConnectServer, g_ConfigRead.server.GetDataServerPort(), wMsg);

	if ( result == 0 )
	{
		g_Log.Add("DataServer connect fail IP [ %s ] PORT [ %d ]", ConnectServer, g_ConfigRead.server.GetDataServerPort());
		return FALSE;
	}

	DataServerLogin();
	g_Log.Add("DataServer connect IP [ %s ] PORT [ %d ]", ConnectServer, g_ConfigRead.server.GetDataServerPort());
	return TRUE;
}

BOOL ExDataServerConnect(char* ConnectServer, DWORD wMsg)
{
	if ( wsExDbCli.GetConnect() == TRUE )
	{
		return TRUE;
	}

	// dump 1403FE846: a BattleCore server has no ExDataServer, its connected flag (140D6D7FA) is set here for the WndProc timer 1008
	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
	{
		ExDataServerConnected = TRUE;
		return TRUE;
	}

	wsExDbCli.CreateSocket(ghWnd);
	wsExDbCli.SetProtocolCore(ExDataServerProtocolCore, 3);	// dump 1403FE864..1403FE878: server type 3 (ExDB), a size 0 packet closes it
	int result = wsExDbCli.Connect(ConnectServer, g_ConfigRead.server.GetExDBPort(), wMsg);
	if ( result == 0 )
	{
		g_Log.Add("ExDataServer connect fail IP [ %s ] PORT [ %d ]", ConnectServer, g_ConfigRead.server.GetExDBPort());
		return FALSE;
	}

	ExDataServerLogin();
	g_Log.Add("ExDataServer connect IP [ %s ] PORT [ %d ]", ConnectServer, g_ConfigRead.server.GetExDBPort());
	return TRUE;
}

BOOL GameMainServerCreate(DWORD sMsg, DWORD cMsg)
{
	g_Log.Add( "GameServer create PORT [ %d ]", g_ConfigRead.server.GetGameServerPort());
	return TRUE;
}

void GMServerMsgProc( WPARAM wParam, LPARAM lParam)
{

}

void GMClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch ( lParam & 0xFFFF & 0xFFFF)
	{
		case 1:
			wsGServer.DataRecv(wParam);
			break;

		case 2:
			wsGServer.FDWRITE_MsgDataSend(wParam);
			break;

		case 32:
			break;

	}
}



// S22 IGC.GameServer_R_dump.exe sub_1403FE940 (WndProc): FD_READ / FD_WRITE / FD_CLOSE of the JoinServer socket
void GMJoinClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch ( lParam & 0xFFFF & 0xFFFF )
	{
		case 1:
			wsJServerCli.DataRecv();
			break;

		case 2:
			wsJServerCli.FDWRITE_MsgDataSend();
			break;

		case 32:
			g_Log.AddC(TColor::Red,  "GameServer closed because JoinServer is closed.");	// dump text 140A241D0
			gObjAllDisconnect();
			wsJServerCli.Close();
			break;
	}
}

void ExDataClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch ( lParam & 0xFFFF & 0xFFFF )
	{
		case 1:
			wsExDbCli.DataRecv();
			break;

		case 2:
			wsExDbCli.FDWRITE_MsgDataSend();
			break;

		case 32:
			g_Log.AddC(TColor::Red,  "GameServer closed because ExDataServer is closed.");	// dump 1403FE9B0 (140A24200)
			wsExDbCli.Close();

			for ( int i =0;i<g_ConfigRead.server.GetObjectMax();i++)
			{
				if ( gObjIsConnectedGP(i) == TRUE )
				{
					PMSG_FRIEND_STATE pMsg;
					
					pMsg.h.set((LPBYTE)&pMsg, 0xC4 , sizeof(pMsg) );
					pMsg.State = -4;

					IOCP.DataSend(i, (unsigned char*)&pMsg, sizeof(pMsg) );

					gObj[i].m_FriendServerOnline = FRIEND_SERVER_STATE_OFFLINE;

					if (gObj[i].m_PlayerData->m_bUsePartyMatching == true)
					{
						if (gObj[i].PartyNumber < 0)
						{
							GSProtocol.GCPartyDelUserSendNoMessage(i);
						}

						else
						{
							GSProtocol.CGPartyList(i);
						}
					}

					gObj[i].m_PlayerData->m_nPartyMatchingIndex = -1;
					gObj[i].m_PlayerData->m_bUsePartyMatching = false;
					gObj[i].m_PlayerData->m_bPartyMatchingLeader = false;
					gObj[i].m_PlayerData->m_nPartyMatchingMemberCount = 0;
					gObj[i].m_PlayerData->m_bUseGuildMatching = false;
				}
			}

			g_Log.Add("Error-L1 : Friend Server Down (State Send Ok)");
			g_Log.AddC(TColor::Red,  "Error-L1 : Friend Server Down (State Send Ok)");
			break;
	}
}




// S22 IGC.GameServer_R_dump.exe sub_1403FEBB0: FD_READ / FD_WRITE / FD_CLOSE of the DataServer socket
void GMDataClientMsgProc(WPARAM wParam, LPARAM lParam)
{
	switch ( lParam & 0xFFFF & 0xFFFF )
	{
		case 1:
			wsDataCli.DataRecv();
			break;

		case 2:
			wsDataCli.FDWRITE_MsgDataSend();
			break;

		case 32:
			wsDataCli.Close();
			g_Log.AddC(TColor::Red,  "GameServer closed because DataServer is closed.");	// S22 IGC.GameServer_R_dump.exe sub_1403FEBB0 (140A242E8)
			break;
	}
}

// S22 Data\AntiHack.ini [Original] and the skill distance check (dump 140380D80, 9.5 commonserver.cfg)
void ReadAntiHackOriginal()
{
	char szTemp[16];

	gItemSerialCheck = GetPrivateProfileInt("Original", "ItemSerialCheck", 1, g_ConfigRead.GetPath("AntiHack.ini"));
	// dump 140380F6F reads [Original] SerialZeroCheck into g_ConfigRead+0x942 but nothing reads that byte: the 9.5 serial-0
	// item check (gObjCheckSerial0ItemList) is not in S22, so the key is not read
	gDisconnectHackUser = GetPrivateProfileInt("Original", "DisconnectHackUser", 0, g_ConfigRead.GetPath("AntiHack.ini"));
	GetPrivateProfileString("Original", "DecTimePerAttackSpeed", "5.33", szTemp, sizeof(szTemp), g_ConfigRead.GetPath("AntiHack.ini"));
	gDecTimePerAttackSpeed = atof(szTemp);
	gAttackSpeedTimeLimit = GetPrivateProfileInt("Original", "AttackSpeedTimeLimit", 800, g_ConfigRead.GetPath("AntiHack.ini"));
	bIsIgnorePacketSpeedHackDetect = GetPrivateProfileInt("Original", "IsIgnorePacketHackDetect", 0, g_ConfigRead.GetPath("AntiHack.ini"));
	gHackCheckCount = GetPrivateProfileInt("Original", "HackCheckCount", 5, g_ConfigRead.GetPath("AntiHack.ini"));
	gMinimumAttackSpeedTime = GetPrivateProfileInt("Original", "MinimumAttackSpeedTime", 200, g_ConfigRead.GetPath("AntiHack.ini"));
	gDetectedHackKickCount = GetPrivateProfileInt("Original", "DetectedHackKickCount", 10, g_ConfigRead.GetPath("AntiHack.ini"));
	gIsKickDetecHackCountLimit = GetPrivateProfileInt("Original", "IsKickDetecHackCountLimit", 0, g_ConfigRead.GetPath("AntiHack.ini"));
	gSpeedHackPenalty = GetPrivateProfileInt("Original", "SpeedHackPenalty", 0, g_ConfigRead.GetPath("AntiHack.ini"));
	SpeedHackPlayerBlock = GetPrivateProfileInt("Original", "SpeedHackPlayerBlock", 0, g_ConfigRead.GetPath("AntiHack.ini"));

	g_iSkillDistanceCheck = GetPrivateProfileInt("AntiHack", "SkillDistanceCheck", 0, g_ConfigRead.GetPath("AntiHack.ini"));
	g_iSkillDistanceCheckTemp = GetPrivateProfileInt("AntiHack", "SkillDistanceCheckeError", 4, g_ConfigRead.GetPath("AntiHack.ini"));
	g_iSkillDistanceKick = GetPrivateProfileInt("AntiHack", "SkillDistanceKick", 0, g_ConfigRead.GetPath("AntiHack.ini"));
	g_iSkillDistanceKickCount = GetPrivateProfileInt("AntiHack", "SkillDistanceKickCount", 5, g_ConfigRead.GetPath("AntiHack.ini"));
	g_iSkillDiatanceKickCheckTime = GetPrivateProfileInt("AntiHack", "SkillDistanceKickCheckTime", 10, g_ConfigRead.GetPath("AntiHack.ini"));
}

void ReadCommonServerInfo()
{
	char szTemp[256];

	g_ConfigRead.ReadServerInfo(false);
	gUdpSoc.SendSet(g_ConfigRead.server.GetConnectServerIP(), g_ConfigRead.server.GetConnectServerPort());

	g_VipSystem.ReadFile((char *)g_ConfigRead.server.GetVipSystemPath()); // GameServer.ini VIPSystemFilePath

	gGateC.Load(g_ConfigRead.GetPath("\\Warps\\GateSettings.xml"));

	g_ConfigRead.ReadConfig();

	gStalkProtocol = GetPrivateProfileInt("AntiHack", "IsWatchTraceLogging", 0, g_ConfigRead.GetPath("AntiHack.ini"));
	GetPrivateProfileString("AntiHack", "WatchTraceUserAccountName", "", gStalkProtocolId, 10, g_ConfigRead.GetPath("AntiHack.ini"));

	if (gStalkProtocol != 0)
	{
		g_Log.Add("Stalk Protocol ID = '%s' ", gStalkProtocolId);
	}

	g_Log.Add("[Option] Connect Server IP(%s) / PORT(%d)", g_ConfigRead.server.GetConnectServerIP(), g_ConfigRead.server.GetConnectServerPort());

	CheckSumFileLoad(gDirPath.GetNewPath("CheckSum.dat"));

	OpenItemScript(g_ConfigRead.GetPath("\\Items\\ItemList.xml"));
	g_PentagramMixSystem.LoadMixNeedSourceScript(g_ConfigRead.GetPath("\\Items\\Pentagrams\\PentagramMixNeedSource.xml"));
	g_PentagramMixSystem.LoadJewelOptionScript(g_ConfigRead.GetPath("\\Items\\Pentagrams\\PentagramJewelOptionValue.xml"));
	g_PentagramMixSystem.LoadWingAttributeScript(g_ConfigRead.GetPath("\\Items\\Pentagrams\\PentagramWingAttribute.xml"));
	g_PentagramMixSystem.LoadElementalUpgradeScript(g_ConfigRead.GetPath("\\Items\\Pentagrams\\ElementalUpgrade.xml"));
	g_SeasonPassMng.Load(g_ConfigRead.GetPath("\\Events\\SeasonPass.xml"));
	g_PentagramSystem.LoadDropScript(g_ConfigRead.GetPath("\\Items\\Drop\\PentagramItemDropRate.xml"));
	g_PentagramSystem.LoadJewelOutRate(g_ConfigRead.GetPath("\\Items\\Pentagrams\\PentagramJewelOutRate.xml"));
	g_ItemDecomposition.Load(g_ConfigRead.GetPath("\\Items\\ItemDecomposition.xml"));
	g_WingGradedOption.Load(g_ConfigRead.GetPath("\\Items\\ItemGradeOption.xml"));
	g_EarringAttribute.Load(g_ConfigRead.GetPath("\\Items\\EarringAttribute.xml"));
	g_WingVoucherMng.Load(g_ConfigRead.GetPath("\\Items\\VoucherItemExchange.xml"));
	g_PentagramSystem.LoadPentagramOptionScript(g_ConfigRead.GetPath("\\Items\\Pentagrams\\PentagramOption.xml"));
	g_PentagramSystem.LoadErrtelSetOptionScript(g_ConfigRead.GetPath("\\Items\\Pentagrams\\ErrtelSetOption.xml"));
	g_EnchantItemMix.LoadConfig();
	g_EnchantItemMix.LoadMasteryMix(g_ConfigRead.GetPath("MasteryItemMixInventory.xml"));
	g_MixSystem.LoadMasteryItemMix(g_ConfigRead.GetPath("MasteryItemMix.xml"));
	g_MixSystem.LoadCherryBlossomMix(g_ConfigRead.GetPath("CherryBlossomMix.xml"));
	g_WingCoreSystem.Load(g_ConfigRead.GetPath("\\Items\\WingCoreOption.xml"));
	g_AbilityCard.Load(g_ConfigRead.GetPath("\\Items\\AbilityTree5th"));
	g_ArtifactSystem.LoadOption(g_ConfigRead.GetPath("\\Items\\Artifacts\\ArtifactOption.xml"));
	g_ArtifactSystem.Load(g_ConfigRead.GetPath("\\Items\\Artifacts\\ArtifactSystem.xml"));

	LoadResetItemList(g_ConfigRead.GetPath("\\Items\\ResetItem.xml"));
	g_ResetSystem.Load(g_ConfigRead.GetPath("ResetSystem.xml"));

	// S22: the dump builds the master skill values inside CMasterLevelSkillTreeSystem::Load (LoadValueTable 14050DF30, only
	// caller 14050E297) from FormulaData SkillTree, so FormulaData.xml is in memory before SkillTreeData_3rd.xml
	g_FormulaData.Load(g_ConfigRead.GetPath("\\FormulaData.xml"));
	g_MasterLevelSkillTreeSystem.Load(g_ConfigRead.GetPath("\\Skills\\SkillTreeData_3rd.xml"));
	g_SkillTree4th.LoadTree(g_ConfigRead.GetPath("\\Skills\\SkillTreeData_4th.xml"));
	g_SkillTree4th.LoadSideOption(g_ConfigRead.GetPath("\\Skills\\SkillTreeSideOption_4th.xml"));
	MagicDamageC.LogSkillList(g_ConfigRead.GetPath("\\Skills\\SkillList.xml"));
	MagicDamageC.LoadSkillRequire(g_ConfigRead.GetPath("\\Skills\\SkillRequire.xml"));	// dump 140505380 (its caller is virtualized; S12 loads it after the list)
	g_LuaSkill.Load();	// S22 Scripts\Skills
	g_LuaPlugin.Load();	// S22 Plugins\LuaAPI\Main.lua

	SkillElectricSparkHitBox.Load(g_ConfigRead.GetPath("\\Skills\\SkillElect.hit"));

	gSetItemOption.LoadOptionInfo(g_ConfigRead.GetPath("\\Items\\Ancient\\ItemSetOption.xml"));
	gSetItemOption.LoadTypeInfo(g_ConfigRead.GetPath("\\Items\\Ancient\\ItemSetType.xml"));
	g_LegendaryItem.Load();
	g_MasteryItem.Load();
	g_GrowthArmor.Load(g_ConfigRead.GetPath("\\Items\\GrowthArmorSet.xml"));

	g_SocketOptionSystem.LoadOptionScript(g_ConfigRead.GetPath("\\Items\\Sockets\\SocketOption.xml"));
	g_SocketItemMix.LoadSocketItemUpgrade(g_ConfigRead.GetPath("\\Items\\Sockets\\SocketItem_Upgrade.xml"));
	g_SocketItemMix.LoadSeedSphereUpgrade(g_ConfigRead.GetPath("\\Items\\Sockets\\SeedSphere_Upgrade.xml"));

	g_ItemDropControl.LoadAll();	// Data\\Items\\Drop (dump gObjMonster_MainItemDropControl 14042F2C0)
	gObjUseSkill.LoadSkillInfo();
	gObjCalCharacter.Init();
	gclassObjAttack.Init();

	g_kJewelOfHarmonySystem.LoadScript(g_ConfigRead.GetPath("\\Items\\Harmony\\HarmonyItem_Option.xml"));
	g_kJewelOfHarmonySystem.LoadScriptOfSmelt(g_ConfigRead.GetPath("\\Items\\Harmony\\HarmonyItem_Smelt.xml"));
	g_kItemSystemFor380.Load380ItemOptionInfo(g_ConfigRead.GetPath("\\Items\\Item380Option.xml"));
	g_ItemAddOption.Load(g_ConfigRead.GetPath("\\Items\\ItemOptionManager.xml"));

	gMoveCommand.Load(g_ConfigRead.GetPath("\\Warps\\MoveReq.xml"));
	gMoveCommand.LoadMoveLevel(g_ConfigRead.GetPath("\\Warps\\MoveLevel.xml"));
	g_MovePlayers.LoadFile(g_ConfigRead.GetPath("\\Warps\\MovePlayers.xml"));	// S22 CMovePlayers (dump 1400C0360)

	ConMember.Load("ConnectMember.xml");

	Marry.LoadFile(g_ConfigRead.GetPath("MarriageSystem.xml"));

	g_QuestInfo.LoadQuestInfo(g_ConfigRead.GetPath("ClassQuest.xml"));

	SwearFilter.LoadFile(g_ConfigRead.GetPath("ProhibitedWords.xml"));
	g_prohibitedSymbols.LoadSymbolFile(g_ConfigRead.GetPath("ProhibitedSymbols.xml"));
	g_CashShop.Initialize();

	g_NewsSystem.LoadFile(g_ConfigRead.GetPath("NewsSystem.xml"));
	g_GensSystem.LoadData(g_ConfigRead.GetPath("GensSystem.xml"));

	TMonsterSkillElement::LoadData(g_ConfigRead.GetPath("\\Monsters\\Skills\\Monster_Skill_Element.xml"));
	TMonsterSkillUnit::LoadData(g_ConfigRead.GetPath("\\Monsters\\Skills\\Monster_Skill_Unit.xml"));
	TMonsterSkillManager::LoadData(g_ConfigRead.GetPath("\\Monsters\\Skills\\Monster_Skill.xml"));
	TMonsterAIElement::LoadData(g_ConfigRead.GetPath("\\Monsters\\AI\\Monster_AI_Element.xml"));
	TMonsterAIAutomata::LoadData(g_ConfigRead.GetPath("\\Monsters\\AI\\Monster_AI_Automata.xml"));
	TMonsterAIUnit::LoadData(g_ConfigRead.GetPath("\\Monsters\\AI\\Monster_AI_Unit.xml"));
	TMonsterAIRule::LoadData(g_ConfigRead.GetPath("\\Monsters\\AI\\Monster_AI_Rule.xml"));
	TMonsterAIGroup::LoadData(g_ConfigRead.GetPath("\\Monsters\\AI\\Monster_AI_Group.xml"));

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		g_Crywolf.LoadData(g_ConfigRead.GetPath("\\Events\\CryWolf.xml"));
	}	
	
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		g_Kanturu.LoadData(g_ConfigRead.GetPath("\\Events\\Kanturu\\KanturuEvent.xml"));
		g_KanturuMonsterMng.LoadData(g_ConfigRead.GetPath("\\Events\\Kanturu\\KanturuEvent_Monster.xml"));
	}

	g_SkillAdditionInfo.Load();
	g_SkillSafeZone.LoadFile(g_ConfigRead.GetPath("\\Skills\\Skill_UseArea.xml"));
	g_BuffScript.Load(g_ConfigRead.GetPath("BuffEffectManager.xml"));

	gCreateCharacter = GetPrivateProfileInt("General", "CreateCharacter", 1, g_ConfigRead.GetPath("Common.ini"));

	// Guild Settingss
	g_iServerGroupGuildChatting = GetPrivateProfileInt("General", "ServerGroupGuildChatting", 1, g_ConfigRead.GetPath("Common.ini"));	// emulated ReadConfig defaults
	g_iServerGroupUnionChatting = GetPrivateProfileInt("General", "ServerGroupUnionChatting", 1, g_ConfigRead.GetPath("Common.ini"));

	bCanTrade = GetPrivateProfileInt("General", "TradeSystem", 1, g_ConfigRead.GetPath("Common.ini"));

	

	if(bCanTrade != 0)
	{
		g_Log.Add("[Option] Trade on");
	}
	else
	{
		g_Log.Add("[Option] Trade off");
	}

	bCanChaosBox = GetPrivateProfileInt("Common","IsChaosMachine",1, g_ConfigRead.GetPath("ChaosBox.ini"));	// default 1 (emulated ReadConfig)

	// S22: item / zen life and looting times of Items\\Drop\\ItemDropRateControl.ini (9.5 commonserver.cfg)
	gItemDisapearTime = g_ItemDropControl.Get_ItemDisappearTime();
	gLootingTime = g_ItemDropControl.Get_ItemLootingTime();
	gZenDurationTime = g_ItemDropControl.Get_ZenDisappearTime();

	gSetPartyExp2 = 120;	// S22: no SetParty2ExpBonus setting (9.5 commonserver.cfg)
	gSetPartyExp3 = 230;	// S22: no SetParty3ExpBonus setting (9.5 commonserver.cfg)
	gSetPartyExp4 = 270;	// S22: no SetParty4ExpBonus setting (9.5 commonserver.cfg)
	gSetPartyExp5 = 300;	// S22: no SetParty5ExpBonus setting (9.5 commonserver.cfg)

	gPartyExp1 = 150;	// S22: no NormalParty1ExpBonus setting (9.5 commonserver.cfg)
	gPartyExp2 = 160;	// S22: no NormalParty2ExpBonus setting (9.5 commonserver.cfg)
	gPartyExp3 = 180;	// S22: no NormalParty3ExpBonus setting (9.5 commonserver.cfg)
	gPartyExp4 = 200;	// S22: no NormalParty4ExpBonus setting (9.5 commonserver.cfg)
	gPartyExp5 = 220;	// S22: no NormalParty5ExpBonus setting (9.5 commonserver.cfg)

	IsMultiWareHouse = GetPrivateProfileInt("General", "MultiWarehouse", 1, g_ConfigRead.GetPath("Common.ini"));
	g_WareHouseCount = GetPrivateProfileInt("General", "MultiWarehouseCount", 3, g_ConfigRead.GetPath("Common.ini"));

	// HAck Log Server
	gWriteChatLog = 0;	// S22: no WriteChatLog setting (9.5 commonserver.cfg)

	// Devil Square Event: S22 has no [EventMixes] DQChaosSuccessRateLevel1..7 (level-less tickets, rate DevilSquareInvitation); the
	// gDQChaosSuccessRateLevel* defaults are only the level bytes of the chaos box talk answer (CGTalkRequestRecv)

	// Skill Log
	gWriteSkillLog = 0;	// S22: no WriteSkillLog setting (9.5 commonserver.cfg)

	// Marlon Teleport
	gQuestNPCTeleportTime = 900;	// S22: unused, the interval is <QuestNPCTeleport TeleportTime> of QuestNPCTeleport.xml (CQeustNpcTeleport::Load)

	// Lucky Coin

	g_MaxStrength = GetPrivateProfileInt("General", "MaxStrength", 65535, g_ConfigRead.GetPath("CalcCharacter.ini"));
	g_MaxAgility = GetPrivateProfileInt("General", "MaxAgility", 65535, g_ConfigRead.GetPath("CalcCharacter.ini"));
	g_MaxVitality = GetPrivateProfileInt("General", "MaxVitality", 65535, g_ConfigRead.GetPath("CalcCharacter.ini"));
	g_MaxEnergy = GetPrivateProfileInt("General", "MaxEnergy", 65535, g_ConfigRead.GetPath("CalcCharacter.ini"));
	g_MaxCommand = GetPrivateProfileInt("General", "MaxCommand", 65535, g_ConfigRead.GetPath("CalcCharacter.ini"));

		// DeepBlue Candy Box
	
	
	// KUNDUN Settings
	giKundunRefillHPSec = 500;	// S22: no KundunRefillHPSec setting (9.5 commonserver.cfg)
	giKundunRefillHP = GetPrivateProfileInt("Kundun", "RefillHPRandValue", 400, g_ConfigRead.GetPath("Common.ini"));	// emulated ReadConfig defaults (+0x404 / +0x408)
	giKundunRefillHPAdd = GetPrivateProfileInt("Kundun", "RefillHPAddValue", 15000, g_ConfigRead.GetPath("Common.ini"));
	giKundunRefillHPTime = GetPrivateProfileInt("Kundun", "RefillHPInterval", 600, g_ConfigRead.GetPath("Common.ini"));
	giKundunHPLogSaveTime = GetPrivateProfileInt("Kundun", "RefillHPLogSaveInterval", 120, g_ConfigRead.GetPath("Common.ini"));

		// Fenrir Durability Settings
		g_iFenrirRepairRate = 4000;	// unused, S22 PetSettings.ini <Colour>FenrirRepairRate (CItem::GetFenrirRepairRate)
		g_iFenrirDefaultMaxDurSmall = 200;	// unused, S22 PetSettings.ini <Colour>FenrirDurabilityRate (CItem::GetFenrirDurabilityRate)
		g_iFenrirElfMaxDurSmall = 160;	// unused, S22 PetSettings.ini <Colour>FenrirDurabilityRate

		// Fenrir Mix Rate
		g_iFenrir_01Level_MixRate = GetPrivateProfileInt("Fenrir", "FragmentOfHornMixMaxSuccessRate", 70, g_ConfigRead.GetPath("ChaosBox.ini"));
		g_iFenrir_02Level_MixRate = GetPrivateProfileInt("Fenrir", "BrokenHornMixMaxSuccessRate", 50, g_ConfigRead.GetPath("ChaosBox.ini"));
		g_iFenrir_03Level_MixRate = GetPrivateProfileInt("Fenrir", "HornOfFenrirMixMaxSuccessRate", 30, g_ConfigRead.GetPath("ChaosBox.ini"));

		// Condor Flame Drop
		
		// Shadow Phantom NPC
		g_iShadowPhantomMaxLevel = GetPrivateProfileInt("QuestNPC", "ShadowPhantomBuffMaxLevel", 220, g_ConfigRead.GetPath("Common.ini"));

	// Battle Soccer
	gEnableBattleSoccer = GetPrivateProfileInt("BattleSoccer", "Enable", 1, g_ConfigRead.GetPath("\\Events\\BattleSoccer.ini"));	// S22: Events/BattleSoccer.ini

	// NPC Talk
	gEnableEventNPCTalk = GetPrivateProfileInt("General", "NPCSpeakEvent", 0, g_ConfigRead.GetPath("Common.ini"));

	// Server Division
	gEnableServerDivision = 0;	// S22: no EnableServerDivision setting (9.5 commonserver.cfg)

	// COMMANDS Init ( /make / Create /trace etc...)
	cManager.Init();

	// Shield System
	g_ShieldSystemOn = GetPrivateProfileInt("ShieldGage", "ShieldSystem", 1, g_ConfigRead.GetPath("CalcCharacter.ini"));

		g_ShieldAutoRefillOn = GetPrivateProfileInt("ShieldGage", "ShieldAutoRefill", 1, g_ConfigRead.GetPath("CalcCharacter.ini"));	// emulated ReadConfig default
		g_ShieldAutoRefillOnSafeZone = GetPrivateProfileInt("ShieldGage", "ShieldAutoRefillOnSafeZoneOnly", 1, g_ConfigRead.GetPath("CalcCharacter.ini"));

	// Shile System Combo
	g_bShieldComboMissOptionOn = GetPrivateProfileInt("ShieldGage", "ShieldComboMissOption", 0, g_ConfigRead.GetPath("CalcCharacter.ini"));

	// Shield Potions
	g_iShieldPotionLv1MixSuccessRate = GetPrivateProfileInt("ShieldGagePotions", "SmallSDPotionMixSuccessRate", 50, g_ConfigRead.GetPath("ChaosBox.ini"));
	g_iShieldPotionLv1MixMoney = GetPrivateProfileInt("ShieldGagePotions", "SmallSDPotionMixRequireMoney", 100000, g_ConfigRead.GetPath("ChaosBox.ini"));

	g_iShieldPotionLv2MixSuccessRate = GetPrivateProfileInt("ShieldGagePotions", "SDPotionMixSuccessRate", 30, g_ConfigRead.GetPath("ChaosBox.ini"));
	g_iShieldPotionLv2MixMoney = GetPrivateProfileInt("ShieldGagePotions", "SDPotionMixRequireMoney", 500000, g_ConfigRead.GetPath("ChaosBox.ini"));

	g_iShieldPotionLv3MixSuccessRate = GetPrivateProfileInt("ShieldGagePotions", "LargeSDPotionMixSuccessRate", 30, g_ConfigRead.GetPath("ChaosBox.ini"));
	g_iShieldPotionLv3MixMoney = GetPrivateProfileInt("ShieldGagePotions", "LargeSDPotionMixRequireMoney", 1000000, g_ConfigRead.GetPath("ChaosBox.ini"));
	

	// dump 140403D07..140403EB0: "%s %s" (22.1.1.0 T4) + format 140A25E78 with GameServerPort (server+0xD4),
	// ServerCode (server+0x34), ServerName, language, client version
	// fills at run time (virtualized code, no static source): here the dump's CompanyName and license type texts.
	char szVersion[32];

	sprintf(szVersion, "%s %s", GAMESERVER_VERSION, GAMESERVER_BUILD);

		wsprintf(szTemp, "[%s][%d] [%d] [%s] [%d] [%c.%c%c.%c%c] [%s] [%ls][%ls]", szVersion, g_ConfigRead.server.GetGameServerPort(), g_ConfigRead.server.GetGameServerCode(), g_ConfigRead.server.GetServerName(), Lang.GetDefaultLangID(), ::szClientVersion[0], szClientVersion[1], szClientVersion[2], szClientVersion[3], szClientVersion[4], szGameServerExeSerial, L"IGC-Network Inc", L"IGC Premium Plus");

		if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
		{
			strcat(szTemp, " [ Siege Server]");
		}

		else if (g_ConfigRead.server.GetServerType() == SERVER_ARCA)
		{
			strcat(szTemp, " [Arca War]");
		}

		else if (g_ConfigRead.server.GetServerType() == SERVER_MARKET)
		{
			strcat(szTemp, " [Market Server]");
		}
		
		g_Log.Add("User Object Size = %d", sizeof(OBJECTSTRUCT));

		SetWindowText(ghWnd, szTemp);

	

	// Eledorado Event Start
	gEledoradoEvent.Init();

	gPacketCheckSum.Init();
	g_NewPVP.LoadData();

	ReadEventInfo(MU_EVENT_ALL );

	// AutoRecuperation Level
	g_iUseCharacterAutoRecuperationSystem = GetPrivateProfileInt("General", "UseCharacterAutoRecuperation", 1, g_ConfigRead.GetPath("CalcCharacter.ini"));	// emulated ReadConfig default
	g_iCharacterRecuperationMaxLevel = GetPrivateProfileInt("General", "CharacterRecuperationMaxLevel", 100, g_ConfigRead.GetPath("CalcCharacter.ini"));

	ReadAntiHackOriginal();
	g_ChaosCardManager.Load(g_ConfigRead.GetPath("ChaosCardManager.xml"));
	g_PetTrainerMix.Load(g_ConfigRead.GetPath("GuardianItemMix.xml"));
	g_ScoreBanner.Load(g_ConfigRead.GetPath("ScoreBanner.xml"));
	g_MonsterDropCondition.Load(g_ConfigRead.GetPath("\\Items\\Drop\\Monster_DropCondition.xml"));
	g_MuQuest.Load(g_ConfigRead.GetPath("\\Quests\\MuQuest.xml"));
	g_MuQuest.LoadNpcMove(g_ConfigRead.GetPath("\\Quests\\MuQuestNPCMove.xml"));
	g_GuideQuest.Load(g_ConfigRead.GetPath("\\Quests\\GuideQuest.xml"));
	g_LevelUpCompensation.Load(g_ConfigRead.GetPath("\\Events\\LevelUpCompensation.xml"));
	g_DeathExpPotionMng.Load(g_ConfigRead.GetPath("\\Items\\ExperienceRecoveryPotion.xml"));
	g_PeriodItemEx.LoadExtendableItem(g_ConfigRead.GetPath("\\Items\\PeriodExtendableItem.xml"));
	g_ArchangelWeapon.Load(g_ConfigRead.GetPath("\\Items\\AngelWeaponUpgrade.xml"));
	g_HuntingRecord.Load(g_ConfigRead.GetPath("\\HuntingRecord.xml"));
	g_ScrambleWords.Load(g_ConfigRead.GetPath("\\Events\\ScrambleWords.xml"));
	g_EvoMonRenewal.Load(g_ConfigRead.GetPath("\\Events\\EvolutionMonsterEvent.xml"));

	g_MiracleBoxShop.Load(g_ConfigRead.GetPath("MiracleBoxShop.xml"));
	g_RuudStore.Load(g_ConfigRead.GetPath("RuudShop.xml"));
	g_PlayTimeEvent.Load(g_ConfigRead.GetPath("\\Events\\PlayTime.xml"));
	g_BlessingBoxEvent.Load(g_ConfigRead.GetPath("\\Events\\BlessingBox.xml"));
	g_AnniversaryEvent.Load(g_ConfigRead.GetPath("\\Events\\AnniversaryEvent.xml"));
	g_GodOfDarkness.Load(g_ConfigRead.GetPath("\\Events\\GodOfDarkness.xml"));
	g_FereaBossZone.Load(g_ConfigRead.GetPath("\\Events\\FereaBossZone.xml"));
	g_NixiesLakeBossZone.Load(g_ConfigRead.GetPath("\\Events\\NixiesBossZone.xml"));
	g_InstanceSystemInfo.Load(g_ConfigRead.GetPath("\\InstanceSystem.xml"));
	g_Labyrinth.LoadScript(g_ConfigRead.GetPath("\\Events\\LabyrinthOfDimension\\LabyrinthOfDimension.xml"));
	g_Labyrinth.LoadPathScript(g_ConfigRead.GetPath("\\Events\\LabyrinthOfDimension\\LabyrinthOfDimension_Path.xml"));
	g_Labyrinth.LoadLeagueScript(g_ConfigRead.GetPath("\\Events\\LabyrinthOfDimension\\LabyrinthOfDimension_League.xml"));
	g_4thClassQuest.Load(g_ConfigRead.GetPath("\\4thQuestArea.xml"));
	g_HarmonyOptionRenewal.Load(g_ConfigRead.GetPath("\\Items\\Harmony\\HarmonyOptionRenewal.xml"));
	g_CollectItemCount.Load(g_ConfigRead.GetPath("\\Items\\CollectitemCount.xml"));
	g_AttackSpeedData.LoadEmbedded();	// dump 1402ABB10
	g_JewelUpgradeSystem.Load(g_ConfigRead.GetPath("\\Plugins\\JewelUpgradeSystem.xml"));
	g_ItemOverlapUpgrade.Load(g_ConfigRead.GetPath("\\Plugins\\ItemOverlapUpgrade.xml"));	// dump 140330460
	g_ItemRestriction.Load(g_ConfigRead.GetPath("ItemRestriction.ini"));	// dump CConfigread 140384570
	g_HuntPointSystem.Load(g_ConfigRead.GetPath("\\Plugins\\HuntPointSystem.xml"));	// dump 1402C7BB0
	g_EGSetBonus.Load(g_ConfigRead.GetPath("\\Plugins\\EGSetBonus.ini"));	// dump 1402DA150 (optional plugin file)
	g_CustomBuffSystem.Load(g_ConfigRead.GetPath("\\Plugins\\CustomBuffSystem.xml"));	// dump 1402D3F30 (optional plugin file)
	#if(GAMESERVER_UPDATE>=2201)
	g_DynamicOptionSystem.LoadFile(g_ConfigRead.GetPath("\\Plugins\\DynamicOptionSystem.xml"));	// S22 loader sub_1402D8690; optional file.
	#endif
	g_CustomMapRequirements.Load(g_ConfigRead.GetPath("\\Plugins\\CustomMapRequirements.xml"));	// dump 14009E9A0 (optional plugin file, name 140A25558)
	g_DevilSquareNormal.LoadDSNScheduleScript(g_ConfigRead.GetPath("\\Events\\Tormented Square Battle\\TormentedSquare_Battle.xml"));
	g_DevilSquareNormal.LoadDSNMonsterScript(g_ConfigRead.GetPath("\\Events\\Tormented Square Battle\\TormentedSquare_Battle_Monsters.xml"));
	g_StaticOptionSystem.Load(g_ConfigRead.GetPath("\\Plugins\\ItemOptionSystem_Exc.xml"));	// dump 14033DB90
	g_ExtendedOptionSystem.Load(g_ConfigRead.GetPath("\\Plugins\\ExtendedOptionSystem.xml"));	// dump 1400A5840
	g_ItemUpgradeRestriction.Load(g_ConfigRead.GetPath("\\Plugins\\ItemUpgradeRestriction.xml"));	// dump 1400AC9D0 (not in the suite)
	g_UseItemSystem.Load(g_ConfigRead.GetPath("\\Plugins\\UseInventoryItem.xml"));
	g_IceWindValley.Load(g_ConfigRead.GetPath("\\Plugins\\IceWindValley.xml"));
	g_RaffleEvent.Load(g_ConfigRead.GetPath("\\Plugins\\RaffleEvent.xml"));
	g_HideAndSeek.Load(g_ConfigRead.GetPath("\\Plugins\\HideAndSeek.xml"));
	g_CustomRankSystem.Load(g_ConfigRead.GetPath("\\Plugins\\CustomRank.xml"));
	g_AntiLag.Load(g_ConfigRead.GetPath("\\Plugins\\HelperCmd.xml"));
	g_ConsumeItem.Load(g_ConfigRead.GetPath("\\Plugins\\ConsumeItem.xml"));
	g_LimitedUseCommand.Load(g_ConfigRead.GetPath("\\Plugins\\LimitedUseCommand.xml"));
	g_LevelUpReward.LoadFile(g_ConfigRead.GetPath("\\Plugins\\LevelUpReward.xml"));	// dump 140348570 (not shipped, format in LevelUpReward.h)
	g_DailyRewards.Load(g_ConfigRead.GetPath("\\Plugins\\DailyReward.xml"));
	g_ItemBankMng.Load(g_ConfigRead.GetPath("\\Plugins\\ItemBank.xml"));
	g_StarterInventory.Load(g_ConfigRead.GetPath("\\Plugins\\StarterInventory.xml"));
	g_ItemAutoExchange.Load(g_ConfigRead.GetPath("\\Plugins\\AutoExchange.xml"));	// dump 1402E9A20
	g_CustomQuest.Load(g_ConfigRead.GetPath("\\Plugins\\CMDQuestSystem.xml"));	// dump 1402D49A0
	g_CoinStealSystem.Load(g_ConfigRead.GetPath("\\Plugins\\CoinStealSystem.xml"));	// dump 14009DFB0 (not shipped, format in CoinStealSystem.h)
	g_StatsSystem.Load(g_ConfigRead.GetPath("\\Plugins\\StatsSystem.xml"));	// dump 14049D8E0 (not shipped, format in StatsSystem.h)
	g_ComboSkill.Load(g_ConfigRead.GetPath("\\Plugins\\ComboSkill.xml"));	// dump 14032FD70
	g_MapMoveNpc.Load(g_ConfigRead.GetPath("\\Plugins\\MapMoveNPC.xml"));	// dump 140351CB0
	g_ItemSellPrice.Load(g_ConfigRead.GetPath("\\Plugins\\ItemPriceSystem.xml"));	// dump 140340EC0
	g_NoticeSystem.Load(g_ConfigRead.GetPath("\\Plugins\\NoticeSystem.xml"));	// dump 140464090
	g_QuestSystem.LoadConfig(g_ConfigRead.GetPath("\\Plugins\\CustomQuestConfig.xml"));	// dump 140383EF0
	g_QuestSystem.Load(g_ConfigRead.GetPath("\\Plugins\\CustomQuest.xml"));	// dump 140470250
	g_ConfusionStone.Load(g_ConfigRead.GetPath("\\Skills\\ConfusionStone.xml"));
	g_MonsterSoul.LoadConversion(g_ConfigRead.GetPath("\\Items\\Drop\\MonsterSoulConversion.xml"));
	g_MonsterSoul.LoadReward(g_ConfigRead.GetPath("\\Items\\Drop\\MonsterSoulReward.xml"));
	g_5thClassQuest.Load(g_ConfigRead.GetPath("\\5thQuestArea.xml"));

	if (IsInstanceSystemServer() == TRUE && g_InstanceSystemMgr == NULL)
	{
		g_InstanceSystemMgr = new InstanceSystemMgr;
	}
	g_JewelsManager.Load(g_ConfigRead.GetPath("JewelsManager.ini"));
	g_MuHelperPlus.Load(g_ConfigRead.GetPath("MuHelper.xml"));
	g_RegenSpawnZone.Load(g_ConfigRead.GetPath("RegenSpawnZone.xml"));
	g_MonsterRegenSpanTime.Load(g_ConfigRead.GetPath("\\Monsters\\MonsterRegenSpanTime.xml"));
	gQeustNpcTeleport.Load("Marlon", 229, g_ConfigRead.GetPath("\\Quests\\QuestNPCTeleport.xml"));	// dump 1403FE42E -> 14046FA10
	gQuestExpNpcTeleport.Load("Zyro", 568, g_ConfigRead.GetPath("\\Quests\\QuestNPCTeleport.xml"));	// dump 1403FE45D
	g_MapPenalty.Load(g_ConfigRead.GetPath("\\Map\\MapPenalty.xml"));
	g_GremoryCase.Load(g_ConfigRead.GetPath("GremoryCase.xml"));
	g_EventMapPoint.Load(g_ConfigRead.GetPath("EventMapPoint.xml"));
	g_LastManStanding.LoadConfig(g_ConfigRead.GetPath("\\Events\\LastManStanding.xml"));
	g_MapAttr.LoadFile(g_ConfigRead.GetPath("\\Map\\MapAttribute.xml"));
	g_KillCountMng.ReadConfig(g_ConfigRead.GetPath("\\Monsters\\MonsterKillCount.xml"));
	g_MonsterRegenSystem.LoadScript(g_ConfigRead.GetPath("\\Monsters\\MonsterSpawn_Group.xml"));
	g_ExpManager.LoadScript(g_ConfigRead.GetPath("ExpSystem.xml"));
	gStatMng.Init();	// dump 140640750: FruitCalc.lua tables up to MaxNormalLevel
	g_BagManager.InitBagManager();

	g_LuckyItemManager.LoadLuckyItemInfo(g_ConfigRead.GetPath("\\Items\\Lucky\\LuckyItemInfo_First.xml"));
	g_LuckyItemManager.LoadLuckyItemInfo(g_ConfigRead.GetPath("\\Items\\Lucky\\LuckyItemInfo_Second.xml"));

	g_SkillUseTime.LoadConfig(g_ConfigRead.GetPath("Common.ini"));
	g_SkillUseTime.LoadFile(g_ConfigRead.GetPath("SkillUseTime.xml"));

	g_ItemOptionTypeMng.LoadScript(g_ConfigRead.GetPath("\\Items\\ExcellentOptions.xml"));
	g_BonusEvent.LoadFile(g_ConfigRead.GetPath("\\Events\\BonusEvent.xml"));

	g_ItemOptionTypeMng.LoadAccessoryItemOptionScript(g_ConfigRead.GetPath("\\Items\\AccessoryItem.xml"));
	g_ItemOptionTypeMng.LoadGuardianItemOption(g_ConfigRead.GetPath("\\Items\\GuardianItemOption.xml"));

	g_MineSystem.LoadMineingDropScript();

	g_CMuunSystem.LoadScriptMuunSystemInfo(g_ConfigRead.GetPath("\\MuunSystem\\MuunInfo.xml"));
	g_CMuunSystem.LoadScriptMuunSystemOption(g_ConfigRead.GetPath("\\MuunSystem\\MuunOption.xml"));
	g_CMuunSystem.LoadScriptMuunAddOption(g_ConfigRead.GetPath("\\MuunSystem\\MuunAddOption.xml"));
	g_CMuunSystem.LoadScriptMuunExchange(g_ConfigRead.GetPath("\\MuunSystem\\MuunExchange.xml"));
	
	g_StatSpec.LoadFile(g_ConfigRead.GetPath("StatSpecialize.xml"));

	g_UnityBattleField.LoadData(g_ConfigRead.GetPath("BattleCore.xml"));
}

struct PMSG_SERVERINFO
{
	PBMSG_HEAD h;	// C1:01
	short ServerCode;	// 4F
	BYTE Percent;	// 6
	BYTE PlayType;
	short UserCount;	// 8
	short AccountCount;	// A
	short MaxUserCount;	// E
};

void GameServerInfoSend()
{
	PMSG_SERVERINFO pMsg;

	pMsg.Percent = 0;	// the dump leaves the byte of its first loop unset in the fake online mode below 100 (a stack value)

	while (true)
	{
		if ( gDisconnect == TRUE )
		{
			return;
		}

		pMsg.h.c = 0xC1;
		pMsg.h.headcode = 0x01;
		pMsg.h.size = sizeof( pMsg );

		// dump 1404008CB: the users are the logged ones out of the login queue and not bots (140D96F80, UpdateInfoBar 1406826D0)
		int iUserCount = g_LoginQueue.GetLoggedUserCount();

		if ( GSInfoSendFlag == FALSE )
		{
			pMsg.Percent = 0x80;
		}

		else if ( iUserCount == 0 )
		{
			pMsg.Percent = 0;
		}

		else if (g_ConfigRead.data.common.CSFakeOnlineMod == true)	// dump 1404008F3: Common.ini [Custom] CSFakeOnlineMod / CSFakeOnlineDivisor
		{
			int iMaxUser = max(1, g_ConfigRead.server.GetObjectMaxOnlineUser() / g_ConfigRead.data.common.CSFakeOnlineDivisor);

			// dump 14040090F..140400914: only a full server stores 99, below it the byte keeps the previous value (kept)
			if ((iUserCount * 100) / iMaxUser >= 100)
			{
				pMsg.Percent = 99;
			}
		}

		else
		{
			pMsg.Percent = (iUserCount * 100)/ g_ConfigRead.server.GetObjectMaxOnlineUser();
		}

		pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode();
		pMsg.UserCount = iUserCount;
		pMsg.AccountCount = gLCount[0].Get();
		pMsg.MaxUserCount = g_ConfigRead.server.GetObjectMaxOnlineUser();

		if (g_VipSystem.IsVipServer() == true)	// dump 140400949 (sub_1404B6660): VIP type 0 is also a gold server
		{
			if (g_ConfigRead.server.IsNonPvP() == true)
			{
				pMsg.PlayType = GS_PLAY_GOLD_NONPVP;
			}

			else
			{
				pMsg.PlayType = GS_PLAY_GOLD_PVP;
			}
		}

		else
		{
			if (g_ConfigRead.server.IsNonPvP() == true)
			{
				pMsg.PlayType = GS_PLAY_NONPVP;
			}

			else
			{
				pMsg.PlayType = GS_PLAY_PVP;
			}
		}

		gUdpSoc.SendData((LPBYTE)&pMsg, pMsg.h.size);
		Sleep(1000);
	}
}

void CheckSumFileLoad(char * szCheckSum)
{
	if(!IsFile(szCheckSum))
	{
		g_Log.Add("%s file load fail", szCheckSum);
		return;
	}

	std::streampos fileSize;
	std::ifstream file(szCheckSum, std::ios::binary);

	file.seekg(0, std::ios::end);
	fileSize = file.tellg();
	file.seekg(0, std::ios::beg);

	file.read((char*)&dwgCheckSum[0], fileSize);

	file.close();

	g_Log.Add("%s file loaded", szCheckSum);
}

void LoadMapFile()
{
	pugi::xml_document file;
	pugi::xml_parse_result result = file.load_file(g_ConfigRead.GetPath("\\Map\\MapList.xml"));

	if (result.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load IGC_MapList.xml file!");
		ExitProcess(1);
		return;
	}

	pugi::xml_node main_section = file.child("MapList");
	pugi::xml_node map_default = main_section.child("DefaultMaps");
	pugi::xml_node cw_maps = main_section.child("CrywolfEventAttr");
	pugi::xml_node kt_maps = main_section.child("KanturuEventAttr");

	char (*MapAttrName)[65] = g_szMapAttrFile;

	for (int n = 0; n < MAX_NUMBER_MAP; n++)
	{
		strcpy(MapAttrName[n], "Null.att");
	}

	for (pugi::xml_node mapfile = map_default.child("Map"); mapfile; mapfile = mapfile.next_sibling())
	{
		int MapNumber = mapfile.attribute("Number").as_int(-1);

		if (MapNumberCheck(MapNumber) == FALSE)
		{
			continue;
		}

		strcpy(MapAttrName[MapNumber], mapfile.attribute("File").as_string("Null.att"));
	}

	char CrywolfEventAttr[3][65];
	char KanturuEventAttr[2][65];

	for (pugi::xml_node cwfile = cw_maps.child("Map"); cwfile; cwfile = cwfile.next_sibling())
	{
		int MapNumber = cwfile.attribute("Number").as_int(-1);

		if (MapNumberCheck(MapNumber) == FALSE)
		{
			continue;
		}

		int OccupationState = cwfile.attribute("OccupationState").as_int(-1);

		if (OccupationState < 0 || OccupationState > 2)
		{
			continue;
		}

		strcpy(CrywolfEventAttr[OccupationState], cwfile.attribute("File").as_string("Null.att"));
	}

	for (pugi::xml_node ktfile = kt_maps.child("Map"); ktfile; ktfile = ktfile.next_sibling())
	{
		int MapNumber = ktfile.attribute("Number").as_int(-1);

		if (MapNumberCheck(MapNumber) == FALSE)
		{
			continue;
		}

		int MayaState = ktfile.attribute("MayaState").as_int(-1);

		if (MayaState < 0 || MayaState > 1)
		{
			continue;
		}

		strcpy(KanturuEventAttr[MayaState], ktfile.attribute("File").as_string("Null.att"));
	}

	char szPath[260];

	// S22: <IGCData>\Map\Terrains\%s (dump 0x140A245F8)
	for (int n = 0; n<MAX_NUMBER_MAP; n++)
	{
		_snprintf(szPath, sizeof(szPath) - 1, "%s", g_ConfigRead.GetPath((LPSTR)std::string("\\Map\\Terrains\\").append(MapAttrName[n]).c_str()));
		szPath[sizeof(szPath) - 1] = 0;
		MapC[n].ItemInit();
		MapC[n].LoadMapAttr(szPath, n);
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		for (int i = 0; i < 3; i++)
		{
			_snprintf(szPath, sizeof(szPath) - 1, "%s", g_ConfigRead.GetPath((LPSTR)std::string("\\Map\\Terrains\\").append(CrywolfEventAttr[i]).c_str()));
			szPath[sizeof(szPath) - 1] = 0;
			g_Crywolf.LoadCrywolfMapAttr(szPath, i);
		}
	}

	else
	{
		for (int i = 0; i < 2; i++)
		{
			_snprintf(szPath, sizeof(szPath) - 1, "%s", g_ConfigRead.GetPath((LPSTR)std::string("\\Map\\Terrains\\").append(KanturuEventAttr[i]).c_str()));
			szPath[sizeof(szPath) - 1] = 0;
			g_Kanturu.LoadKanturuMapAttr(szPath, i);
		}
	}
}

void ReadEventInfo(MU_EVENT_TYPE eEventType)
{
	char szTemp[256];

	g_DevilSquare.Load(g_ConfigRead.GetPath("\\Events\\DevilSquare\\DevilSquare_Classic.xml"));
	g_DevilSquare.LoadMonster(g_ConfigRead.GetPath("\\Events\\DevilSquare\\DevilSquare_Classic_Monsters.xml"));

	g_BloodCastle.Load(g_ConfigRead.GetPath("\\Events\\BloodCastle\\BloodCastle.xml"));
	g_BloodCastle.LoadMonster(g_ConfigRead.GetPath("\\Events\\BloodCastle\\BloodCastle_Monster.xml"));
	gDarkSpiritAddExperience = 1.0f;	// unused, S22 PetSettings.ini [DLPets] PetsExpMultiplier

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
	}

	// S22: gWeaponAttackDamage / gWeaponDefenseDamage come from CastleSiege.xml <WeaponDamage AttackTeam DefenseTeam>
	// (CCastleSiege::LoadPreFixData, dump 14031E809), no longer from commonserver.cfg

	g_RingAttackEvent.Load(g_ConfigRead.GetPath("\\Events\\WhiteWizardAttack.xml"));
	g_XMasAttackEvent.Load(g_ConfigRead.GetPath("\\Events\\XMasAttack.xml"));
	g_CastleDeepEvent.Load(g_ConfigRead.GetPath("\\Events\\LorenDeep.xml"));

	gFireCrackerEvent = 0;	// S22: no FireCrackerEvent setting (9.5 commonserver.cfg)
	gMedalEvent = 0;	// S22: no MedalEvent setting (9.5 commonserver.cfg)
	gXMasEvent = 0;	// S22: no XMasEvent setting (9.5 commonserver.cfg)
	gHeartOfLoveEvent = 0;	// S22: no HeartOfLoveEvent setting (9.5 commonserver.cfg)
	g_ChaosCastle.Load(g_ConfigRead.GetPath("\\Events\\ChaosCastle\\ChaosCastle.xml"));
	g_ChaosCastle.LoadMonster(g_ConfigRead.GetPath("\\Events\\ChaosCastle\\ChaosCastle_Monster.xml"));

	g_iHiddenTreasureBoxOfflineRate = 0;	// S22: no HiddenTreasureBoxOfflineRate setting (9.5 commonserver.cfg)

	AttackEvent->LoadScript(g_ConfigRead.GetPath("\\Events\\AttackEvent.xml"));
	DragonEvent->LoadScript(g_ConfigRead.GetPath("\\Events\\DragonEvent.xml"));

	g_EventManager.Load(g_ConfigRead.GetPath("\\Events\\InvasionManager.xml"));
	g_EventManager.RegEvent(0, DragonEvent);
	g_EventManager.RegEvent(1, AttackEvent);
	g_EventManager.RegEvent(2, &gEledoradoEvent);
	g_EventManager.RegEvent(3, &g_RingAttackEvent);
	g_EventManager.RegEvent(4, &g_XMasAttackEvent);
	g_EventManager.Init();

	g_Crywolf.LoadData(g_ConfigRead.GetPath("\\Events\\CryWolf.xml"));

	g_Kanturu.LoadData(g_ConfigRead.GetPath("\\Events\\Kanturu\\KanturuEvent.xml"));
	g_KanturuMonsterMng.LoadData(g_ConfigRead.GetPath("\\Events\\Kanturu\\KanturuEvent_Monster.xml"));

	g_Raklion.LoadData(g_ConfigRead.GetPath("\\Events\\Raklion\\RaklionHatchery.xml"));
	g_RaklionMonsterMng.LoadData(g_ConfigRead.GetPath("\\Events\\Raklion\\RaklionHatchery_Monsters.xml"));
		
	g_IT_Event.Load_ITR_EventInfo();
	g_IllusionTempleLeagueEvent.Load_ITL_EventInfo();

	//Cherry Blossom

	g_DoppelGanger.DoppelgangerInfoLoad();

	g_ImperialGuardian.LoadScript(g_ConfigRead.GetPath("\\Events\\ImperialGuardian\\ImperialGuardian.xml"));
	g_MonsterStatCalc.LoadScript(g_ConfigRead.GetPath("\\Events\\ImperialGuardian\\ImperialGuardian_Monster_Info.xml"));

	g_ChaosCastleFinal.Load_CCFInfo(g_ConfigRead.GetPath("\\Events\\ChaosCastle_Survival\\ChaosCastle_Survival.xml"));
	g_ChaosCastleFinal.Load_CCFMonster(g_ConfigRead.GetPath("\\Events\\ChaosCastle_Survival\\ChaosCastle_Survival_Monster.xml"));

	g_DevilSquareFinal.Load_DSFScheduleScript(g_ConfigRead.GetPath("\\Events\\Tormented Square\\TormentedSquare.xml"));
	g_DevilSquareFinal.Load_DSFMonsterScript(g_ConfigRead.GetPath("\\Events\\Tormented Square\\TormentedSquare_Monsters.xml"));

	g_ArcaBattle.LoadScriptArcaBattle(g_ConfigRead.GetPath("\\Events\\ArcaBattle\\ArcaBattle.xml"));
	g_ArcaBattle.LoadScriptBootyMix(g_ConfigRead.GetPath("\\Events\\ArcaBattle\\ArcaBattle_BootyMix.xml"));
	g_AcheronGuardianEvent.LoadScriptAcheronEvent(g_ConfigRead.GetPath("\\Events\\AcheronGuardian.xml"));
	g_BossBattleEvent.Load(g_ConfigRead.GetPath("\\Events\\BossBattleTogether.xml"));
	g_BombGameMng.Load(g_ConfigRead.GetPath("\\Events\\MiniGames\\BombGame.xml"));
	g_BuffOverride.Load(g_ConfigRead.GetPath("BuffOverride.xml"));	// dump 1403FFBC6, after BombGame.xml
	g_JewelBingoMng.Load(g_ConfigRead.GetPath("\\Events\\MiniGames\\JewelBingo.ini"));
	g_BaseBallMng.Load(g_ConfigRead.GetPath("\\Events\\MiniGames\\NumericBaseBall.ini"));

	if (g_ArcaBattle.IsArcaBattleDay() == TRUE && g_AcheronGuardianEvent.IsAcheronGuardianDay() == TRUE)
	{
		g_Log.MsgBox(MB_OK | MB_ICONERROR, "Error", "Error - ArcaBattle and AcheronGuardian cannot be active at the same day.");
		ExitProcess(1);
	}
}

void ReadGameEtcInfo(MU_ETC_TYPE eGameEtcType)
{
	switch ( eGameEtcType )
	{
		case 0:
			gCreateCharacter = GetPrivateProfileInt("General", "CreateCharacter", 1, g_ConfigRead.GetPath("Common.ini"));

			bCanTrade = GetPrivateProfileInt("General", "TradeSystem", 1, g_ConfigRead.GetPath("Common.ini"));

			bCanChaosBox = GetPrivateProfileInt("Common","IsChaosMachine",1, g_ConfigRead.GetPath("ChaosBox.ini"));	// default 1 (emulated ReadConfig)



			ReadAntiHackOriginal();
			break;

		case 1:
			gCreateCharacter = GetPrivateProfileInt("General", "CreateCharacter", 1, g_ConfigRead.GetPath("Common.ini"));
			break;

		case 3:
			bCanTrade = GetPrivateProfileInt("General", "TradeSystem", 1, g_ConfigRead.GetPath("Common.ini"));

			break;
		case 4:
			bCanChaosBox = GetPrivateProfileInt("Common","IsChaosMachine",1, g_ConfigRead.GetPath("ChaosBox.ini"));	// default 1 (emulated ReadConfig)

			break;

		case 5:

			break;

		case 7:

			break;

		case 8:
			g_ConfigRead.ReadAntiHack();
			ReadAntiHackOriginal();

			break;
	}
}

void ReloadEvent(MU_EVENT_RELOAD eEvent)
{
	switch ( eEvent )
	{
		case 0:
			g_BloodCastle.Load(g_ConfigRead.GetPath("\\Events\\BloodCastle\\BloodCastle.xml"));
			g_BloodCastle.LoadMonster(g_ConfigRead.GetPath("\\Events\\BloodCastle\\BloodCastle_Monster.xml"));
			g_BloodCastle.Init();
			break;
		case 1:
			g_DevilSquare.Load(g_ConfigRead.GetPath("\\Events\\DevilSquare\\DevilSquare_Classic.xml"));
			g_DevilSquare.LoadMonster(g_ConfigRead.GetPath("\\Events\\DevilSquare\\DevilSquare_Classic_Monsters.xml"));
			g_DevilSquare.Init();
			break;
		case 2:
			g_ChaosCastle.Load(g_ConfigRead.GetPath("\\Events\\ChaosCastle\\ChaosCastle.xml"));
			g_ChaosCastle.LoadMonster(g_ConfigRead.GetPath("\\Events\\ChaosCastle\\ChaosCastle_Monster.xml"));
			g_ChaosCastle.Init();
			break;
		case 3:
			if (g_ConfigRead.server.GetServerType() == SERVER_MARKET)
			{
				g_IT_Event.Load_ITR_EventInfo();
				g_IllusionTempleLeagueEvent.Load_ITL_EventInfo();
			}

			g_IT_Event.ITR_EventInit();
			g_IllusionTempleLeagueEvent.IllusionTempleLeague_EventInit();
			break;
		case 4:
			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				if (g_CastleSiege.Ready(g_MapServerManager.GetMapSvrGroup()) == TRUE)
				{
					if (g_CastleSiege.LoadData(g_ConfigRead.GetPath("\\Events\\CastleSiege.xml")))
					{
						g_CastleSiege.LoadPreFixData(g_ConfigRead.GetPath("\\Events\\CastleSiege.xml"));
						g_CastleSiege.SetDataLoadState(CASTLESIEGE_DATALOAD_2);
					}
				}
			}

			else
			{
				g_Log.AddC(TColor::Blue, "Function not supported");
			}
			break;
		case 5:
			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				g_CastleDeepEvent.Load(g_ConfigRead.GetPath("\\Events\\LorenDeep.xml"));
			}

			else
			{
				g_Log.AddC(TColor::Blue, "Function not supported");
			}

			g_CastleDeepEvent.Init();
			break;
		case 6:
			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				g_Crywolf.LoadData(g_ConfigRead.GetPath("\\Events\\CryWolf.xml"));
			}

			else
			{
				g_Log.AddC(TColor::Blue, "Function not supported");
			}

			g_Crywolf.Init();
			break;

		case 7:
			if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
			{
				g_Kanturu.LoadData(g_ConfigRead.GetPath("\\Events\\Kanturu\\KanturuEvent.xml"));
				g_KanturuMonsterMng.LoadData(g_ConfigRead.GetPath("\\Events\\Kanturu\\KanturuEvent_Monster.xml"));
				g_Kanturu.Init();
			}

			else
			{
				g_Log.AddC(TColor::Blue, "Function not supported");
			}
			break;
		case 8:
			if (g_ConfigRead.server.GetServerType() == SERVER_NORMAL)
			{
				g_Raklion.LoadData(g_ConfigRead.GetPath("\\Events\\Raklion\\RaklionHatchery.xml"));
				g_RaklionMonsterMng.LoadData(g_ConfigRead.GetPath("\\Events\\Raklion\\RaklionHatchery_Monsters.xml"));
				g_Raklion.Init();
			}
			else
			{
				g_Log.AddC(TColor::Blue, "Function not supported");
			}
			break;
		case 9:
			g_DoppelGanger.DoppelgangerInfoLoad();
			g_DoppelGanger.DoppelgangerProcessInit();
			break;
		case 10:
			g_ImperialGuardian.LoadScript(g_ConfigRead.GetPath("\\Events\\ImperialGuardian\\ImperialGuardian.xml"));
			g_MonsterStatCalc.LoadScript(g_ConfigRead.GetPath("\\Events\\ImperialGuardian\\ImperialGuardian_Monster_Info.xml"));
			g_ImperialGuardian.ImperialGuardianProcessInit();
			break;
		case 13:
			g_ArcaBattle.LoadScriptArcaBattle(g_ConfigRead.GetPath("\\Events\\ArcaBattle\\ArcaBattle.xml"));
			g_ArcaBattle.LoadScriptBootyMix(g_ConfigRead.GetPath("\\Events\\ArcaBattle\\ArcaBattle_BootyMix.xml"));

			if (g_ArcaBattle.IsArcaBattleDay() == TRUE && g_AcheronGuardianEvent.IsAcheronGuardianDay() == TRUE)
			{
				g_Log.MsgBox("Error - ArcaBattle and AcheronGuardian cannot be active at the same day - ArcaBattle disabled.");
				g_ArcaBattle.SetEventEnable(false);
			}

			g_ArcaBattle.Init();
			break;
		case 14:
			g_AcheronGuardianEvent.LoadScriptAcheronEvent(g_ConfigRead.GetPath("\\Events\\AcheronGuardian.xml"));
	
			if (g_ArcaBattle.IsArcaBattleDay() == TRUE && g_AcheronGuardianEvent.IsAcheronGuardianDay() == TRUE)
			{
				g_Log.MsgBox("Error - ArcaBattle and AcheronGuardian cannot be active at the same day - Acheron Guardian disabled.");
				g_AcheronGuardianEvent.SetEventEnable(false);
			}

			g_AcheronGuardianEvent.Init();
			break;
		case EVENT_BOSSBATTLE:
			g_BossBattleEvent.Load(g_ConfigRead.GetPath("\\Events\\BossBattleTogether.xml"));
			g_BossBattleEvent.Init();
			break;
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

