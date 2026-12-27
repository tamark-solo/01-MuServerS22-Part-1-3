//////////////////////////////////////////////////////////////////////
// DSProtocol.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
// GS-n 0.99.60T 0x0041D4D0
// GS-N	1.00.18	JNP	0x00424550	-	Completed

#include "stdafx.h"
#include "DynamicOptionSystem.h"
#include "LuaBag.h"
#include "ResetCommand.h"
#include "CharacterItemDrop.h"
#include "LimitedUseCommand.h"
#include "PathSystem.h"
#include "DailyRewards.h"
#include "HuntPointSystem.h"
#include "CustomQuest.h"
#include "QuestSystem.h"
#include "ItemBankMng.h"
#include "StarterInventory.h"
#include "Ferea.h"
#include "BuffEffectSlot.h"
#include "InstanceSystem.h"
#include "Labyrinth.h"
#include "HarmonyOptionRenewal.h"
#include "CollectItemCount.h"
#include "IllusionTempleLeagueEvent.h"
#include "MoveCommand.h"
#include "WingVoucherMng.h"
#include "MapAttribute.h"
#include "ScoreBanner.h"
#include "OfflineLevelling.h"
#include "SkillTree4th.h"
#include "ArtifactSystem.h"
#include "AbilityCard.h"
#include "DSProtocol.h"
#include "IceWindValley.h"
#include "TLog.h"
#include "GameMain.h"
#include "GameServer.h"
#include "MapServerManager.h"
#include "CastleSiegeSync.h"
#include "ChaosBox.h"
#include "QuestInfo.h"
#include "TNotice.h"
#include "SProtocol.h"
#include "EDSProtocol.h"
#include "protocol.h"
#include "user.h"
#include "giocp.h"
#include "ObjUseSkill.h"
#include "PeriodItemEx.h"
#include "BuffEffect.h"
#include "BloodCastle.h"
#include "winutil.h"
#include "ObjCalCharacter.h"
#include "CrywolfSync.h"
#include "CashShop.h"
#include "Event.h"
#include "configread.h"
#include "AntiLag.h"
#include "VipSys.h"
#include "CustomRankSystem.h"
#include "LoginQueue.h"
#include "GensSystem.h"
#include "ArcaBattle.h"
#include "MasterLevelSkillTreeSystem.h"
#include "Crywolf.h"
#include "CastleSiege.h"
#include "LuckyItemManager.h"
#include "PentagramSystem.h"
#include "ItemSocketOptionSystem.h"
#include "MuunSystem.h"
#include "SendNPCInfo.h"
#include "ChaosCastleFinal.h"
#include "MuRummyMng.h"
#include "MineSystem.h"
#include "PersonalStore.h"
#include "EnchantItemMix.h"
#include "KeyGenerater.h"
#include "AcheronGuardianEvent.h"
#include "classdef.h"
#include "Shop.h"
#include "MiracleBoxShop.h"
#include "RuudStore.h"
#include "PlayTimeEvent.h"
#include "BlessingBoxEvent.h"
#include "AnniversaryEvent.h"
#include "GremoryCase.h"
#include "UnityBattleField.h"
#include "ChaosCastle.h"
#include "StatSpecialize.h"
#include "MonsterKillCount.h"
#include "EventMapPoint.h"
#include "MonsterSoul.h"
#include "ItemRestriction.h"
#include "PentagramMixSystem.h"
#include "JewelsManager.h"
#include "BossBattleEvent.h"
#include "ResetSystem.h"
#include "SeasonPass.h"
#include "GodOfDarkness.h"
#include "WingCoreSystem.h"
#include "DeathExpPotionMng.h"
#include "GuideQuest.h"
#include "MuQuest.h"
#include "HuntingRecord.h"
#include "MuHelperPlus.h"
#include "LuaPlugin.h"

int g_iCharacterDeleteMaxLevel = 0;	// DataServer login answer, sent to the client in FA/A1 (dump 14061C670)

void(*ItemSerialCreateSend)(int aIndex, WORD MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption, BYTE SetOption, time_t lDuration, BYTE *SocketOption, BYTE MainAttribute);

// Existing SDK DataServer dispatcher; League7E now carries the physical
// transport length into its owner (GS sub_1404C4FA0..1404C5510).
// Other dispatches and their contracts are unchanged.
void DataServerProtocolCore(BYTE protoNum, unsigned char* aRecv, int aLen)
{
	// Local correction: reject incomplete or inconsistent C1/C2 frames before dispatching.
	if (aRecv == NULL || aLen < sizeof(PBMSG_HEAD))
	{
		return;
	}

	if (aRecv[0] == 0xC1)
	{
		if (aRecv[1] != aLen || aRecv[2] != protoNum)
		{
			return;
		}
	}
	else if (aRecv[0] == 0xC2)
	{
		if (aLen < sizeof(PWMSG_HEAD) || MAKE_NUMBERW(aRecv[1], aRecv[2]) != aLen || aRecv[3] != protoNum)
		{
			return;
		}
	}
	else
	{
		return;
	}

	// These auxiliary families read a subcode before calling their owner. Other handlers keep their own body validation.
	if ((protoNum == 0x14 || protoNum == 0x6E || protoNum == 0xC0 || protoNum == 0xC3 || protoNum == 0xEB || protoNum == 0xF6) &&
		aLen < ((aRecv[0] == 0xC1) ? sizeof(PBMSG_HEAD2) : sizeof(PWMSG_HEAD2)))
	{
		return;
	}

	#if(TRACE_PROTOCOL==1)
		LogAddHeadHex("DATA_SERVER", aRecv, aLen);
	#endif

	switch ( protoNum )
	{
		case 0x00:
			DataServerLoginResult((SDHP_RESULT *)aRecv);
			break;

		case 0xFD:	// LuaQuery result (dump 1403D0690)
			g_LuaPlugin.DGQueryResult(aRecv, false);
			break;

		case 0x01:
			JGPGetCharList(aRecv);
			break;

		case 0x02:
			DCInfo.DGAnsClassDefData((PMSG_ANS_CLASSDEF *)aRecv);
			break;

		case 0x03:
			DGAnsSwitchWare((PMSG_ANS_SWITCHWARE *)aRecv);
			break;

		case 0x04:
			JGCharacterCreateRequest((SDHP_CREATECHARRESULT *)aRecv);
			break;

		case 0x05:
			JGCharDelRequest((SDHP_CHARDELETERESULT *)aRecv);
			break;

		case 0x06:
			JGGetCharacterInfo((SDHP_DBCHAR_INFORESULT *)aRecv);
			break;

		case 0x08:
			DGGetWarehouseList((SDHP_GETWAREHOUSEDB_SAVE *)aRecv);
			break;

		case 0x09:
			DGSetWarehouseList((PMSG_ANS_WARESAVE *)aRecv);
			break;

		case 0x16:
			DGAnsCharacterNameChange((SDHP_ANS_CHARACTER_NAME_CHANGE *)aRecv);
			break;

		case 0x7E:	// Illusion Temple League (dump 1404C4FA0..1404C5510)
			g_IllusionTempleLeagueEvent.DGProtocol(aRecv, aLen);
			break;

		case 0x7D:	// HarmonyOptionRenewal options of the items (dump 1403CEE80)
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x00)
			{
				g_HarmonyOptionRenewal.DGAnsLoad(aRecv);
			}

			else if (aRecv[0] == 0xC2 && aRecv[4] == 0x11)
			{
				g_GremoryCase.DGAnsHarmonyLoad(aRecv);	// dump 1403CF870
			}
			break;

		case 0x14:	// class quest kills (dump 1403C63B0)
			if (aRecv[0] == 0xC1 && aRecv[3] == 0x00)
			{
				g_QuestInfo.DGAnsQuestMonsterKillLoad(aRecv);
			}
			break;

		case 0x10:
			GDGetWarehouseNoItem((SDHP_GETWAREHOUSEDB_RESULT *)aRecv);
			break;

		case 0x4D:	// Monster Soul (dump 1403B20F0)
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x05)
				g_MonsterSoul.DGAnsConverterList(aRecv);
			else if (aRecv[0] == 0xC1 && aRecv[3] == 0x06)
				g_MonsterSoul.DGAnsPurchases((SDHP_MONSTERSOUL_PURCHASES *)aRecv);
			break;

		case 0x4C:
			if (aRecv[3] == 0x00)
				g_MineSystem.GDAnsModifyMineSystemUPTUserInfo((SDHP_ANS_MINESYSTEM_UPT_USERINFO *)aRecv);
			else if (aRecv[3] == 0x01)
				g_MineSystem.GDAnsLoadMineSystemUPTUserInfo((SDHP_ANS_LOAD_MINESYSTEM_UPT_USERINFO *)aRecv);
			break;

		case 0xF4: // Gremory Case
			if (aLen < sizeof(PBMSG_HEAD2))
			{
				break;
			}

			if (aRecv[0] == 0xC2)
			{
				if (aLen < sizeof(PWMSG_HEAD2))
				{
					break;
				}

				if (aRecv[4] == 0x10)
				{
					g_GremoryCase.DGAnsStorageItemList(aRecv);
				}
			}

			else
			{
				switch (aRecv[3])
				{
					case 0x00:
						g_GremoryCase.DGAnsAddItemToGremoryCase((_stAnsAddItemToGremoryCase *)aRecv, aLen);
						break;
					case 0x02:
						g_GremoryCase.DGAnsReceiveItem((_stAnsUseItemGremoryCase *)aRecv);
						break;
					case 0x01:
						g_GremoryCase.DGAnsExpireItem((_stAnsUseItemGremoryCase *)aRecv);
						break;
					case 0x04:
						g_GremoryCase.DGAnsDeleteItem((_stAnsUseItemGremoryCase *)aRecv);
						break;
				}
			}
			break;

		case 0x52:
			ItemSerialCreateRecv((SDHP_ITEMCREATERECV *)aRecv);
			break;

		case 0x56:
			DGRecvPetItemInfo(aRecv);
			break;

		case 0x60:
			DGOptionDataRecv((SDHP_SKILLKEYDATA_SEND *)aRecv);
			break;

		case 0x6F:
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x00)
			{
				g_CancelItemSale.DGAnsSoldItemList((SDHP_ANS_RESTORE_ITEM_LIST *)aRecv);
			}
			break;

		case 0x80:
			{
				PMSG_DEFAULT2 * lpDef1 = (PMSG_DEFAULT2 *)aRecv;

				// dump 1403B2378: C1 -> subcode at [3] (0x00..0x1B), C2 -> only 80:0F (subcode at [4])
				if ( aRecv[0] == 0xC2 )
				{
					if ( aRecv[4] == 0x0F )
					{
						GS_DGAnsMapSvrMsgMultiCast(aRecv);
					}

					break;
				}

				switch ( lpDef1->subcode )
				{
					case 0x00:
						GS_DGAnsCastleTotalInfo(aRecv);
						break;

					case 0x01:
						GS_DGAnsOwnerGuildMaster(aRecv);
						break;

					case 0x03:
						GS_DGAnsCastleNpcBuy(aRecv);
						break;

					case 0x04:
						GS_DGAnsCastleNpcRepair(aRecv);
						break;

					case 0x05:
						GS_DGAnsCastleNpcUpgrade(aRecv);
						break;

					case 0x06:
						GS_DGAnsTaxInfo(aRecv);
						break;

					case 0x07:
						GS_DGAnsTaxRateChange(aRecv);
						break;

					case 0x08:
						GS_DGAnsCastleMoneyChange(aRecv);
						break;

					case 0x09:
						GS_DGAnsSiegeDateChange(aRecv);
						break;

					case 0x0A:
						GS_DGAnsGuildMarkRegInfo(aRecv);
						break;

					case 0x0B:
						GS_DGAnsSiegeEndedChange(aRecv);
						break;

					case 0x0C:
						GS_DGAnsCastleOwnerChange(aRecv);
						break;

					case 0x0D:
						GS_DGAnsRegAttackGuild(aRecv);
						break;

					case 0x0E:
						GS_DGAnsRestartCastleState(aRecv);
						break;

					case 0x10:
						GS_DGAnsRegGuildMark(aRecv);
						break;

					case 0x11:
						GS_DGAnsGuildMarkReset(aRecv);
						break;

					case 0x12:
						GS_DGAnsGuildSetGiveUp(aRecv);
						break;

					case 0x16:
						GS_DGAnsNpcRemove(aRecv);
						break;

					case 0x17:
						GS_DGAnsCastleStateSync(aRecv);
						break;

					case 0x18:
						GS_DGAnsCastleTributeMoney(aRecv);
						break;

					case 0x19:
						GS_DGAnsResetCastleTaxInfo(aRecv);
						break;

					case 0x1A:
						GS_DGAnsResetSiegeGuildInfo(aRecv);
						break;

					case 0x1B:
						GS_DGAnsResetRegSiegeInfo(aRecv);
						break;
				}
			}
			break;

		case 0x81:
			GS_DGAnsCastleInitData(aRecv);
			break;

		case 0x82:
			GS_DGAnsCastleNpcInfo(aRecv);
			break;

		case 0x83:
			GS_DGAnsAllGuildMarkRegInfo(aRecv);
			break;

		case 0x84:
			GS_DGAnsFirstCreateNPC(aRecv);
			break;

		case 0x85:
			GS_DGAnsCalcREgGuildList(aRecv);
			break;

		case 0x86:
			GS_DGAnsCsGulidUnionInfo(aRecv);
			break;

		case 0x87:
			GS_DGAnsCsSaveTotalGuildInfo(aRecv);
			break;

		case 0x88:
			GS_DGAnsCsLoadTotalGuildInfo(aRecv);
			break;

		case 0x89:
			GS_DGAnsCastleNpcUpdate(aRecv);
			break;

		case 0xAE:
			DGAnsMuBotData(reinterpret_cast<MUBOT_DATA *>(aRecv));
			break;

		case 0x6E:
			DGAnsChatBlockLoad(aRecv);
			break;

		case 0x6D:	// favorite warps (dump 1403CBE50)
			gMoveCommand.DGAnsFavoriteWarpLoad((SDHP_ANS_FAVORITE_WARP_LOAD *)aRecv);
			break;

		case 0xF6:
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x00)
			{
				g_MuQuest.DGAnsLoad(aRecv);	// dump 14045A940
			}
			else if (aRecv[0] == 0xC2 && aRecv[4] == 0x10)
			{
				g_GuideQuest.DGAnsLoad(aRecv);	// dump 1402E3890
			}
			break;

		case 0xBE:
			DGAnsMuHelperPlusLoad(aRecv);
			break;

		case 0x3E:
			if (aRecv[3] == 0x01)
			{
				g_EvoMonRenewal.DGAnsEvolutionMonsterInfo(aRecv);	// dump 1403F52E0
			}
			break;

		case 0xBC:
			if (aRecv[0] == 0xC1 && aRecv[3] == 0x12)
			{
				g_HuntingRecord.DGAnsUserOpenLoad(aRecv);	// dump 1403CCD80
			}
			else if (aRecv[0] == 0xC2 && aRecv[4] == 0x10)
			{
				g_HuntingRecord.DGAnsRecordLoad(aRecv);	// dump 1403CC290
			}
			else if (aRecv[0] == 0xC2 && aRecv[4] == 0x14)
			{
				g_HuntingRecord.DGAnsRecordLoadToday(aRecv);	// dump 1403CCF90
			}
			break;

		case 0x7F:
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x00)
			{
				g_WingVoucherMng.DGAnsLoad(aRecv);	// dump 1406AD990
			}
			break;

		case 0x78:
			if (aRecv[0] == 0xC2 && aLen >= sizeof(PWMSG_HEAD2) && aRecv[4] == 0x20)
			{
				g_DeathExpPotionMng.DGAnsLoad(aRecv, aLen);	// dump 1400A34C0
			}
			else if (aRecv[0] == 0xC1 && aRecv[3] == 0x00)
			{
				g_SeasonPassMng.DGAnsLoad(aRecv);	// dump 140485790
			}
			else if (aRecv[0] == 0xC2 && aRecv[4] == 0x03)
			{
				g_SeasonPassMng.DGAnsMissionLoad(aRecv);	// dump 140485FB0
			}
			break;

		case 0x7A:
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x00)
			{
				g_AnniversaryEvent.DGAnsQuestInfo(aRecv);
			}
			else if (aRecv[0] == 0xC2 && aRecv[4] == 0x02)
			{
				g_AnniversaryEvent.DGAnsRewardInfo(aRecv);
			}
			break;

		case 0x7B:
			if (aRecv[3] == 0x00)
			{
				g_BlessingBoxEvent.DGAnsRegenInfo(aRecv);
			}
			else if (aRecv[3] == 0x02)
			{
				g_BlessingBoxEvent.DGAnsUserInfo(aRecv);
			}
			else if (aRecv[3] == 0x05)
			{
				g_BlessingBoxEvent.DGAnsRanking(aRecv);
			}
			break;

		case 0x79:
			if (aRecv[3] == 0x01)
			{
				g_PlayTimeEvent.DGAnsLoad((SDHP_PLAYTIME_INFO *)aRecv);
			}
			break;

		case 0xB0:
			DGAnsCrywolfSync(aRecv);
			break;

		case 0xB1:
			DGAnsCrywolfInfoLoad(aRecv);
			break;

		case 0xCE:
			EventChipEventProtocolCore(aRecv[3], aRecv, aLen);
			break;

		case 0xCF:
			DGMoveOtherServer((SDHP_CHARACTER_TRANSFER_RESULT *)aRecv);
			break;

		case 0xC0:	// DGLoadArtifactInfo (C2 C0:00)
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x00)
			{
				g_ArtifactSystem.DGAnsLoad(aRecv);
			}
			break;

		case 0xD0:
			{
				PMSG_DEFAULT2 * lpDef1 = (PMSG_DEFAULT2 *)aRecv;
				PWMSG_DEFAULT2 * lpDef2 = (PWMSG_DEFAULT2*)aRecv;

				if (aRecv[0] == 0xC1)
				{
					switch ( lpDef1->subcode )
					{
						case 0x01:
							g_PeriodItemEx.DGPeriodItemExInsert((PMSG_ANS_PERIODITEMEX_INSERT *)aRecv);
							break;

						case 0x02:
							g_PeriodItemEx.DGPeriodItemExDelete((PMSG_ANS_PERIODITEMEX_DELETE *)aRecv);
							break;

						case 0x04:
							g_PeriodItemEx.DGPeriodItemExListCount((PMSG_ANS_PERIODITEMEX_LIST_COUNT *)aRecv);
							break;

						case 0x05:
							g_PeriodItemEx.DGPeriodItemExList((PMSG_ANS_PERIODITEMEX_LIST *)aRecv);
							break;
					}
				}

				else if (aRecv[0] == 0xC2)
				{
					switch ( lpDef2->subcode )
					{
						case 0x03:
							g_PeriodItemEx.DGPeriodItemExExpiredItemList((PMSG_ANS_PERIODITEMEX_EXPIRED_ITEMLIST *)aRecv);
							break;
					}
				}
			}

			break;

		case 0xD1:
			DGAnsInGameShopPoint((ISHOP_ANS_POINT *)aRecv);
			break;
		case 0xD2:
			DGAnsInGameShopItemList(aRecv);
			break;
		case 0xD4:
			g_LuckyItemManager.DGAnsLuckyItemList((PMSG_ANS_LUCKYITEM_SELECT *)aRecv);
			break;
		case 0xD5:
			DGAnsInGameShopItemBuy(aRecv);
			break;
		case 0xD6:
			DGAnsInGameShopItemGift(aRecv);
			break;
		case 0xD9:
			DGAnsInGameShopItemUse((ISHOP_ITEM_USEANS *)aRecv);
			break;
		case 0xDD:	// cash shop inventory search (dump 1403C6A80)
			g_CashShop.DGAnsInventorySearch((SDHP_ANS_CASHSHOP_INVENTORY_SEARCH *)aRecv);
			break;
		case 0xC5:
			g_WingCoreSystem.DGAnsWingCoreInfo(aRecv);
			break;
		case 0xE9:	// DailyReward load (dump 1400A0BB0)
			if (aRecv[0] == 0xC1 && aRecv[3] == 0x00)
			{
				g_DailyRewards.DGAnsLoad((SDHP_ANS_DAILYREWARD_LOAD *)aRecv);
			}
			else if (aRecv[0] == 0xC2 && aRecv[4] == 0x10)	// ExtendedItemOption list (dump 1403D0A70)
			{
				g_ExtendedOptionSystem.DGAnsLoadOptions(aRecv);
			}
			break;
		case 0xEB:	// DGAnsLoadAbilityCardInventory
			g_AbilityCard.DGAnsLoadInventory(aRecv);
			break;
		case 0xEE:	// ManualPlayServer play time (dump 1403D0040)
			DGAnsManualPlayTimeLoad((SDHP_ANS_MANUAL_PLAY_TIME_LOAD *)aRecv);
			break;

		case 0xE0:
			g_PentagramSystem.DBANS_GetPentagramJewel(aRecv);
			break;

		case 0xE4:
			{
				if (aRecv[0] != 0xC1 || aLen < sizeof(PBMSG_HEAD2))
				{
					break;
				}

				PMSG_DEFAULT2 * lpDef1 = (PMSG_DEFAULT2 *)aRecv;

				switch ( lpDef1->subcode )
				{
					case 0x03:
						g_BuffEffect.DGPeriodItemExSelect((PMSG_ANS_PERIODBUFF_SELECT*)aRecv, aLen);
						break;
				}
			}
			break;

		case 0xE5:
			g_ArcaBattle.DGAnsArcaBattleAllJoinUser((_tagPMSG_ANS_AB_ALL_JOIN_USER_DS *)aRecv);
			break;

		case 0xE6:
			DGLoadEventInvenItem((_tagSDHP_ANS_DBEVENT_INVEN_LOAD *)aRecv);
			break;

		case 0xE8:
			g_CMuRummyMng.GDAnsCardInfo((_tagPMSG_ANS_MURUMMY_SELECT_DS *)aRecv);
			break;

		case 0xF5:
			g_ChaosCastleFinal.DG_Ans_CCF_Rank((_tagPMSG_ANS_CCF_RANK *)aRecv);
			break;

		case 0xF9:
			if (aRecv[3] == 0x01)
			{
				DGAns_ChaosCastle_KillPoint_Result((SDHP_ANS_KILLPOINT_RESULT_CC_UBF *)aRecv);
			}
			else if (aRecv[3] == 0xA3)
			{
				DGAns_GetCCFPermission((SDHP_ANS_CCF_GETPERMISSION *)aRecv);
			}
			else if (aRecv[3] == 0xA4)
			{
				DGAns_CCF_Info_Notify((SDHP_ANS_CCF_INFO_NOTIFY *)aRecv);
			}
			break;

		case 0xFE:
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x00)
			{
				g_KillCountMng.DGAnsLoad((PMSG_ANS_MONSTER_KILLCOUNT_LOAD *)aRecv);
			}
			break;

		case 0xFC:
			if (aRecv[0] == 0xC1)
			{
				if (aRecv[3] == 0x00)
				{
					DG_DSF_CanPartyEnter((PMSG_ANS_DSF_CAN_PARTY_ENTER *)aRecv);
				}

				else if (aRecv[3] == 0x03)
				{
					DG_DSF_PartyRankRenew((PMSG_ANS_DSF_PARTYRANKRENEW *)aRecv);
				}

				// S22: no FC:07 (DSF reward answer, C1 DB:09 to the client) any more, the dump dispatch (1403B27E1) routes only
				// C1 FC:00 / FC:03 and C2 FC:05
			}

			else if (aRecv[0] == 0xC2)
			{
				if (aRecv[4] == 0x05)
				{
					DG_DSF_GoFinalParty(aRecv);
				}
			}
			break;


		case 0xF8:
			{
				PMSG_DEFAULT2 * lpDef1 = (PMSG_DEFAULT2*)aRecv;
				PWMSG_DEFAULT2 * lpDef2 = (PWMSG_DEFAULT2*)aRecv;

				if(aRecv[0] == 0xC1)
				{
					switch (lpDef1->subcode)
					{						
						case 0x2B:
							DGAnsArcaBattleGuildJoinSelect((_tagPMSG_ANS_ARCA_BATTLE_GUILD_JOIN_DS *)aRecv);
							break;
						case 0x31:
							DGAnsArcaBattleGuildJoin((_tagPMSG_ANS_ARCA_BATTLE_GUILD_JOIN_DS *)aRecv);
							break;
						case 0x33:
							DGAnsArcaBattleGuildMemberJoin((_tagPMSG_ANS_ARCA_BATTLE_GUILD_MEMBER_JOIN_DS *)aRecv);
							break;
						case 0x35:
							DGAnsArcaBattleEnter((_tagPMSG_ANS_ARCA_BATTLE_ENTER_DS *)aRecv);
							break;
						case 0x3A:
							DGAnsArcaBattleWinGuildInfo((_tagPMSG_ANS_AB_WIN_GUILD_INFO_DS *)aRecv);
							break;
						case 0x40:
							DGReqArcaBattleProcMultiCast((_tagPMSG_ANS_AB_PROC_STATE_DS *)aRecv);
							break;
						case 0x42:
							GDAnsJoinMemberUnder((_tagPMSG_ANS_AB_JOIN_MEMBER_UNDER_DS *)aRecv);
							break;
						case 0x44:
							g_ArcaBattle.DGAnsArcaBattleJoinMemberUnderReq((_tagPMSG_ANS_AB_JOIN_CANCEL_DS *)aRecv);
							break;
						case 0x46:
							g_ArcaBattle.DGAnsRegisteredMemberCnt((_tagPMSG_ANS_AB_REG_MEMBER_CNT_DS *)aRecv);
							break;
						case 0x48:
							g_ArcaBattle.DGAnsRemoveAllRewardBuff();
							break;
						case 0x4C:
							g_ArcaBattle.DGAnsRemoveRewardBuff((_tagPMSG_ANS_REMOVE_GUILD_BUFF_DS *)aRecv);
							break;
						case 0x4E:
							g_ArcaBattle.DGAnsMarkCnt((_tagPMSG_ANS_ARCA_BATTLE_MARK_CNT_DS *)aRecv);
							break;
						case 0x50:
							g_ArcaBattle.DGAnsMarkReg((_tagPMSG_ANS_ARCA_BATTLE_MARK_REG_DS *)aRecv);
							break;
						case 0x52:
							g_ArcaBattle.DGAnsMarkRank((_tagPMSG_ANS_ARCA_BATTLE_MARK_RANK_DS *)aRecv);
							break;
						case 0xF1:
							g_AcheronGuardianEvent.DGAnsAcheronEventProcMultiCast((_tagPMSG_ANS_AE_PLAY_DS *)aRecv);
							break;
						default:
							if (aRecv[4] == 0xFC)
								g_ArcaBattle.DGAnsAllGuildMarkCnt((_tagPMSG_ANS_ALL_GUILD_MARK_CNT_DS *)aRecv);
							break;
					}
				}
			}
			break;
		case 0xF3:
			{
				PMSG_DEFAULT2 * lpDef1 = (PMSG_DEFAULT2 *)aRecv;

				switch ( lpDef1->subcode )
				{
					case 0x01:
						DGAnsUBFAccountUserInfo((PMSG_ANS_UBF_ACCOUNT_USERINFO *)aRecv);
						break;
					case 0x02:
						DGUBFRegisterAccountUserResult((PMSG_UBF_REGISTER_ACCOUNT_USER_RESULT *)aRecv);
						break;
					case 0x03:
						DGUBFAccountUserCopyResult((PMSG_UBF_ACCOUNT_USER_COPY_RESULT *)aRecv);
						break;
					case 0x05:
						DGAnsSetReceivedWinnerItem((PMSG_ANS_UBF_SET_RECEIVED_REWARD *)aRecv);
						break;
					case 0x06:
						DGAnsUBFGetReward((PMSG_ANS_UBF_GET_REWARD *)aRecv);
						break;
					case 0x07:
						DGUBFAnsCancelToJoinResult((PMSG_UBF_ANS_CANCEL_REGISTER_USER *)aRecv);
						break;
					case 0x08:
						DGUBFAnsGetRealNameAndServerCode((PMSG_ANS_GET_UBF_REAL_NAME *)aRecv);
						break;
					case 0x09:	// reward saved (dump 1403C9EB0)
						g_UnityBattleField.DGAnsSaveRewardInfoOfUnityBattleField((PMSG_ANS_UBF_SAVE_REWARD_INFO *)aRecv);
						break;
				}
			}
			break;
		case 0xF1:
			if (aRecv[0] == 0xC2 && aRecv[4] == 0x00)
			{
				g_CMuunSystem.DGLoadMuunInvenItem((_tagSDHP_ANS_DBMUUN_INVEN_LOAD *)aRecv);
			}

			else if (aRecv[0] == 0xC2 && aRecv[4] == 0x02)
			{
				g_CMuunSystem.DGAnsMuunPeriodItemInfo((SDHP_ANS_MUUN_PERIOD_INFO_SELECT *)aRecv);
			}

			else if (aRecv[0] == 0xC1 && aRecv[3] == 0x03)
			{
				g_CMuunSystem.DGAnsMuunConditionInfoLoad((SDHP_ANS_MUUN_CONDITION_INFO_LOAD *)aRecv);
			}
			break;
		case 0xFF:	// Plugins\\CustomQuest.xml (dump 1403B20F0 head 0xFF)
			if (aRecv[3] == 0x00)
			{
				g_QuestSystem.DGAnsLoad((SDHP_ANS_QUEST_SYSTEM_LOAD *)aRecv);	// dump 140471BF0
			}
			else if (aRecv[3] == 0x01)
			{
				g_QuestSystem.DGAnsIndexSum((SDHP_ANS_QUEST_SYSTEM_INDEX_SUM *)aRecv);	// dump 140471AF0
			}
			break;
		case 0xC3:
			if (aRecv[0] == 0xC2)	// C2 subcodes (dump 1403B20F0)
			{
				if (aRecv[4] == 0x51)
				{
					g_IceWindValley.DGAnsGuildList(aRecv, aLen);	// dump 1403CDF90
				}
				else if (aRecv[4] == 0x70)
				{
					g_HuntPointSystem.DGAnsLoad((SDHP_ANS_HUNTPOINT_LOAD*)aRecv, aLen);	// dump 1403CE7C0
				}
				else if (aRecv[4] == 0x90)	// Plugins\\StatsSystem.xml counters of the character (dump 14049E720)
				{
					g_StatsSystem.DGAnsUserData((SDHP_STATS_SYSTEM *)aRecv);
				}
				else if (aRecv[4] == 0xA0)	// ItemRestriction.ini restricted item list (dump 1403CFD90)
				{
					g_ItemRestriction.DGAnsRestrictedItemList(aRecv);
				}

				break;
			}

			{
				PMSG_DEFAULT2 * lpDef1 = (PMSG_DEFAULT2 *)aRecv;
				switch(lpDef1->subcode)
				{
					// the 9.5 joinmu multi channel whisper (head C2, C3:00..03) is not in S22: Common.ini ServerGroupWhisper uses
					// the ExDataServer head 0x53 (GDServerGroupWhisperSend 1403D7730 / DGServerGroupWhisperRecv 1403D7800)
					case 0x04:
						{
							DGDisconnectOtherChannel((PMSG_RECV_DC_OTHER_CHANNEL*)aRecv);
						}
						break;
					case 0x05:	// account of the master of the castle owner guild (dump 1403C6EC0)
						DGSiegeMasterAccount((SDHP_SIEGE_MASTER_ACCOUNT *)aRecv);
						break;
					case 0x12:	// IGC_GrandResetReward of the character (dump 1403CD630)
						g_ResetCommand.DGGrandResetRewardInfo((SDHP_GRANDRESET_REWARD *)aRecv);
						break;
					case 0x20:	// LimitedUseCommand event info, market server (dump 1403CD7D0)
						g_LimitedUseCommand.DGReqEventInfo((SDHP_REQ_EVENT_INFO *)aRecv);
						break;
					case 0x21:	// dump 14034B920
						g_LimitedUseCommand.DGAnsEventInfo((SDHP_EVENT_INFO_REMAIN *)aRecv);
						break;
					case 0x30:	// /pkclear time (dump 1403CD930)
						DGPkClearCooldownLoad((SDHP_PK_CLEAR_COOLDOWN *)aRecv);
						break;
					case 0x40:	// LimitedUseCommand use count (dump 1403CDA80)
						g_LimitedUseCommand.DGAnsUseCount((SDHP_ANS_LIMITED_CMD_COUNT *)aRecv);
						break;
					case 0x42:	// daily value limit of the character (dump 1403CDB70)
						DGValueLimitLoad((SDHP_VALUE_LIMIT *)aRecv);
						break;
					case 0x43:	// daily reset of the value limits (dump 1403CDC10)
						DGValueLimitDailyReset();
						break;
					case 0x50:	// Ice Wind castle data (dump 1403CE070)
						g_IceWindValley.DGAnsCastleData((SDHP_ICEWIND_DATA *)aRecv, aLen);
						break;
					case 0x62:	// divorce of a character of the map server group (dump 1403CE150)
						DGDivorceMultiCast((SDHP_DIVORCE *)aRecv);
						break;
					case 0x80:	// Plugins\\CMDQuestSystem.xml progress (dump 1403CE2B0)
						g_CustomQuest.DGAnsLoad((SDHP_ANS_CUSTOM_QUEST_LOAD *)aRecv);
						break;
					case 0x90:	// resets of today (dump 140479090)
						g_ResetSystem.DGAnsResetInfo((SDHP_ANS_RESET_INFO *)aRecv);
						break;
					case 0xB0:	// mobile auto stats (dump 14009A540)
						GSProtocol.DGAnsAutoStatLoad((SDHP_ANS_AUTOSTAT_LOAD *)aRecv);
						break;
				}
			}
			break;
	}
}

void DataServerLogin()
{
	SDHP_SERVERINFO pInfo;

	memset(&pInfo, 0, sizeof(pInfo));

	pInfo.h.c = 0xC1;
	pInfo.h.size = sizeof(SDHP_SERVERINFO);	// Size
	pInfo.h.headcode = 0x00;
	pInfo.Port = g_ConfigRead.server.GetGameServerPort();
	pInfo.Type = 1;
	pInfo.ServerCode = g_ConfigRead.server.GetGameServerCode();
	strcpy(pInfo.ServerName, g_ConfigRead.server.GetServerName());

	pInfo.ServerType = g_ConfigRead.server.GetServerType();
	pInfo.PlayMode = g_ConfigRead.server.GetServerEventType();	// the DataServer picks DefaultClassType_ManualPlay / _SpeedServer
	wsDataCli.DataSend((char *)&pInfo, sizeof(pInfo));
}

// S22 IGC.GameServer_R_dump.exe sub_1403B32A0: existing backend login result.
// Local rejection closes this socket so the existing10-second reconnect timer can perform a fresh login; flags/success bootstrap are unchanged.
void DataServerLoginResult(SDHP_RESULT * lpMsg)
{
	if (lpMsg->Result == false )
	{
		g_Log.Add("Authentication error from authentication server");
		wsDataCli.Close();
		return;
	}

	DataServerConnected = TRUE;	// the WndProc timer 1008 starts the server once this, the JoinServer and the ExDataServer flags are set
	DCInfo.GDReqClassDefData();
	g_iCharacterDeleteMaxLevel = lpMsg->CharacterDeleteMaxLevel;
}





/*
 *  S22 character list - dump JGPGetCharList 1403B32F0
 *  C2 41/04 : PMSG_CHARLISTCOUNT (13 bytes) + Count * PMSG_CHARLIST (42 bytes)
 */
// Local selection-preview helper for S22 IGC.GameServer_R_dump.exe sub_1403B32F0.
static WORD CharListItemNumber(BYTE* lpDbItem, WORD wEmpty)
{
	if ( lpDbItem[0] == (BYTE)-1 && (lpDbItem[2] & 0x80) == 0x80 && (lpDbItem[3] & 0xF0) == 0xF0 )
	{
		return wEmpty;
	}

	return (WORD)((lpDbItem[0] + (lpDbItem[2] & 0x80) * 2) + (lpDbItem[3] & 0xF0) * 32 + DBI_GET_TYPE_BIT13(lpDbItem[3]));
}

// S22 IGC.GameServer_R_dump.exe sub_1403B32F0: list, account locks and bootstrap.
// Local correction: discard obsolete replies and bound the variable DS list before indexing.
void JGPGetCharList(unsigned char * lpRecv)
{
	SDHP_CHARLISTCOUNT * lpCount = (SDHP_CHARLISTCOUNT *)lpRecv;
	SDHP_CHARLIST * lpCL;
	char szId[MAX_ACCOUNT_LEN+1];
	BYTE sendbuf[1024];
	int lOfs = sizeof(PMSG_CHARLISTCOUNT);
	int lsOfs = sizeof(SDHP_CHARLISTCOUNT);
	int aIndex = lpCount->Number;

	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_LOGGED || lpObj->Name[0] != 0)
	{
		return;
	}

	int iPacketSize = MAKE_NUMBERW(lpCount->h.sizeH, lpCount->h.sizeL);

	if (lpCount->Count > 10 || iPacketSize < sizeof(SDHP_CHARLISTCOUNT) + lpCount->Count * sizeof(SDHP_CHARLIST))
	{
		g_Log.Add("[JGPGetCharList] Invalid character list (%d/%d)", aIndex, lpCount->Count);
		return;
	}

	PMSG_CHARLISTCOUNT pCLCount{};
	PMSG_CHARLIST pCList{};
	WORD TempInventory[12];

	szId[MAX_ACCOUNT_LEN] = 0;
	memcpy(szId, lpCount->AccountId, MAX_ACCOUNT_LEN);

	if ( ::gObjIsAccontConnect(aIndex, szId) == FALSE )
	{
		g_Log.AddC(TColor::Red, "Requested character list doesn't match the user (%s)%s", lpObj->AccountID, szId);
		return;
	}

	lpObj->EnableCharacterCreate = lpCount->EnableCharacterCreate;
	lpObj->m_PlayerData->m_WarehouseExpansion = lpCount->WhExpansion;
	lpObj->m_PlayerData->m_iSecurityCode = lpCount->SecurityCode;

	// S22 (dump 1403B32F0): the security code (PD+248/252) and the item lock code ILC (PD+256/260, only with
	// ItemLockSystem) start locked with notice 534 each
	if(lpObj->m_PlayerData->m_iSecurityCode != 0)
	{
		lpObj->m_PlayerData->m_bSecurityCheck = false;
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,534), aIndex, 0);
	}

	else
	{
		lpObj->m_PlayerData->m_bSecurityCheck = true;
	}

	lpObj->m_PlayerData->m_iItemLockCode = g_ConfigRead.data.cmd.bItemLockSystem == true ? lpCount->LockCode : 0;

	if(lpObj->m_PlayerData->m_iItemLockCode != 0)
	{
		lpObj->m_PlayerData->m_bItemLockCheck = false;
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,534), aIndex, 0);
	}

	else
	{
		lpObj->m_PlayerData->m_bItemLockCheck = true;
	}

	memset(&pCLCount, 0, sizeof(pCLCount));
	pCLCount.AccountIdByte5 = szId[5];
	pCLCount.MaxClass = LOBYTE(lpCount->EnableCharacterCreate);
	pCLCount.MoveCnt = lpCount->MoveCnt;
	pCLCount.Count = lpCount->Count;
	pCLCount.Count2 = lpCount->Count;
	pCLCount.WhExpansion = lpCount->WhExpansion;
	pCLCount.CreateLimitPerDay = lpCount->CreateLimitPerDay;
	pCLCount.CreateCountUsed = lpCount->CreateCountUsed;

	PMSG_CHARLIST_ENABLE_CREATION pMsgC{};
	PHeadSubSetB((LPBYTE)&pMsgC, S2C_CUSTOM_FA, S2C_CUSTOM_FA_CHARLIST_ENABLE_CREATION, sizeof(pMsgC));
	pMsgC.EnableClass = lpCount->EnableCharacterCreate;

	IOCP.DataSend(aIndex,(UCHAR *)&pMsgC,sizeof(pMsgC));

	memset(sendbuf, 0, sizeof(sendbuf));

	lpObj->m_PlayerData->m_NameConvertOfUBF.InitData();

	if (pCLCount.Count > 0)
	{

		for ( int n=0;n<pCLCount.Count ;n++)
		{
			memset(&pCList, 0, sizeof(pCList));
			lpCL = (SDHP_CHARLIST *)&lpRecv[lsOfs];

			pCList.Index = lpCL->Index;
			pCList.Level = lpCL->Level;
			pCList.CtlCode = lpCL->CtlCode;

			if (lpObj->m_cAccountItemBlock != 0)
			{
				pCList.CtlCode |= 0x10;
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
			{
				std::string tmpKeyName;
				std::string tmpRealName;

				tmpKeyName.insert(0, lpCL->Name, MAX_ACCOUNT_LEN);
				tmpRealName.insert(0, lpCL->UnityBFRealName, MAX_ACCOUNT_LEN);

				lpObj->m_PlayerData->m_NameConvertOfUBF.InputData(n, tmpKeyName.c_str(), tmpRealName.c_str(), lpCL->ServerCodeOfHomeWorld, MAX_ACCOUNT_LEN);
				g_Log.Add("[UBF][ConvertInputData][%d][%s][KeyName: %s][RealName: %s] ServerCode: %d",
					aIndex, lpObj->AccountID, tmpKeyName.c_str(), tmpRealName.c_str(), lpCL->ServerCodeOfHomeWorld);

				memcpy(pCList.Name, lpCL->UnityBFRealName, MAX_ACCOUNT_LEN);
			}

			else
			{
				memcpy(pCList.Name, lpCL->Name, MAX_ACCOUNT_LEN);
			}

			pCList.Class = lpCL->Class >> 4;
			pCList.ChangeUp = lpCL->Class & 0x0F;

			if ( lpCL->SIC != 0 )	// dump 14049A3B0: the starter equipment in the preview
			{
				g_StarterInventory.MakePreview(lpCL->Class >> 4, lpCL->dbInventory);
			}

			for ( int i = 0; i < 9; i++ )
			{
				TempInventory[i] = CharListItemNumber(&lpCL->dbInventory[i * 4], (i < 2) ? (WORD)-1 : 0x1FF);

				if ( i >= 2 && TempInventory[i] != 0x1FF )
				{
					TempInventory[i] %= MAX_SUBTYPE_ITEMS;
				}
			}

			// S22 keeps the full number of the wings slot (5 bit section), dump: rec+62 & 1
			WORD wWingItem = (WORD)-1;

			if ( lpCL->dbInventory[28] != (BYTE)-1 || (lpCL->dbInventory[30] & 0x80) != 0x80 || (lpCL->dbInventory[31] & 0xF0) != 0xF0 )
			{
				wWingItem = lpCL->dbInventory[28] + 2 * ((lpCL->dbInventory[30] & 0x80) + 16 * ((lpCL->dbInventory[31] & 0xF0) + ((lpCL->dbInventory[31] & 0x01) << 8)));
			}

			BYTE* lpCharSet = pCList.CharSet; // lpCharSet[k] = 9.5 CharSet[k+1]

			lpCharSet[11] |= DBI_GET_TYPE(TempInventory[0]);
			lpCharSet[0] = TempInventory[0] % 256;

			lpCharSet[12] |= DBI_GET_TYPE(TempInventory[1]);
			lpCharSet[1] = TempInventory[1] % 256;

			lpCharSet[12] |= (int)(TempInventory[2] & 0x1E0) >> 5;
			lpCharSet[8] |= (int)(TempInventory[2] & 0x10) << 3;
			lpCharSet[2] |= (int)(TempInventory[2] & 0x0F) << 4;

			lpCharSet[13] |= (int)(TempInventory[3] & 0x1E0) >> 1;
			lpCharSet[8] |= (int)(TempInventory[3] & 0x10) << 2;
			lpCharSet[2] |= (int)(TempInventory[3] & 0x0F);

			lpCharSet[13] |= (int)(TempInventory[4] & 0x1E0) >> 5;
			lpCharSet[8] |= (int)(TempInventory[4] & 0x10) << 1;
			lpCharSet[3] |= (int)(TempInventory[4] & 0x0F) << 4;

			lpCharSet[14] |= (int)(TempInventory[5] & 0x1E0) >> 1;
			lpCharSet[8] |= (int)(TempInventory[5] & 0x10);
			lpCharSet[3] |= (int)(TempInventory[5] & 0x0F);

			lpCharSet[14] |= (int)(TempInventory[6] & 0x1E0) >> 5;
			lpCharSet[8] |= (int)(TempInventory[6] & 0x10) >> 1;
			lpCharSet[4] |= (int)(TempInventory[6] & 0x0F) << 4;

			BYTE index = 0;

			if ( (TempInventory[8] & 0x04) == 0 && TempInventory[8] != 0x1FF )
			{
				index |= (TempInventory[8]) & 0x03;
			}
			else
			{
				index |= 0x03;
			}

			lpCharSet[4] |= index;

			int levelindex = 0;

			if ( TempInventory[0] != (WORD)-1 )
			{
				levelindex = LevelSmallConvert(DBI_GET_LEVEL(lpCL->dbInventory[1]));
			}

			if ( TempInventory[1] != (WORD)-1 )
			{
				levelindex |= (int)LevelSmallConvert(DBI_GET_LEVEL(lpCL->dbInventory[5])) << 3;
			}

			for ( int i = 2; i < 7; i++ )
			{
				if ( TempInventory[i] < 0x1FF )
				{
					levelindex |= (int)LevelSmallConvert(DBI_GET_LEVEL(lpCL->dbInventory[i * 4 + 1])) << (i * 3);
				}
			}

			lpCharSet[5] = ((int)levelindex >> 0x10) & 0xFF;
			lpCharSet[6] = ((int)levelindex >> 0x08) & 0xFF;
			lpCharSet[7] = ((int)levelindex) & 0xFF;

			if ( (TempInventory[8] & 0x03) != 0 && TempInventory[8] != 0x1FF )
			{
				lpCharSet[9] = 1;
			}

			if ( (TempInventory[8] & 0x04) != 0 && TempInventory[8] != 0x1FF )
			{
				lpCharSet[11] |= 0x01;
			}

			if ( TempInventory[8] == 0x25 ) // Fenrir
			{
				lpCharSet[9] = 0;
				lpCharSet[11] = (lpCharSet[11] & 0xFA) | 0x04;

				BYTE btExcellentOption = lpCL->dbInventory[34];

				if ( (btExcellentOption & 1) != 0 )
				{
					lpCharSet[15] |= 0x01;
				}

				if ( (btExcellentOption & 2) != 0 )
				{
					lpCharSet[15] |= 0x02;
				}

				if ( (btExcellentOption & 4) != 0 ) //Golden Fenrir
				{
					lpCharSet[16] = 1;
				}
			}

			if ( wWingItem != (WORD)-1 )
			{
				BYTE btWingLevel = (lpCL->dbInventory[29] >> 3) & 0x0F;
				int iWingCode = GetWingCharSetCode(wWingItem, btWingLevel);

				lpCharSet[4] |= 4 * ((iWingCode >> 6) & 3);
				lpCharSet[8] |= (iWingCode >> 3) & 7;
				lpCharSet[15] |= 4 * (iWingCode & 7);
				lpCharSet[17] |= btWingLevel;
			}

			switch ( TempInventory[8] )
			{
				case 64:
					lpCharSet[15] |= 0x20;
					break;
				case 65:
					lpCharSet[15] |= 0x40;
					break;
				case 67:
					lpCharSet[4] &= 0xFC;
					lpCharSet[9] = 1;
					lpCharSet[15] |= 0x80;
					break;
				case 80:
					lpCharSet[15] |= 0xE0;
					break;
				case 106:
					lpCharSet[15] |= 0xA0;
					break;
				case 123:
					lpCharSet[15] |= 0x60;
					lpCharSet[4] -= 0x03;
					break;
				default:
					break;
			}

			pCList.CharSet[18] = 0xFF;
			pCList.btGuildStatus = lpCL->btGuildStatus;
			pCList.btPkLevel = lpCL->PK_Level;
			pCList.WingCoreType = lpCL->WingCoreType;
			pCList.WingCoreLevel = lpCL->WingCoreLevel;

			memcpy(&sendbuf[lOfs], &pCList, sizeof(pCList));
			lsOfs += sizeof(SDHP_CHARLIST);
			lOfs += sizeof(pCList);
		}
	}

	PHeadSubSetW((LPBYTE)&pCLCount, S2C_CHARACTER, S2C_CHARACTER_LIST, lOfs);
	memcpy(sendbuf, &pCLCount, sizeof(pCLCount));

	IOCP.DataSend(aIndex, sendbuf, lOfs);

	g_MapAttr.SendPKCtrlMode(aIndex); // FA/F7 (dump 140507F20)
	g_GensSystem.SendBattleZoneData(lpObj); // FA/F8 (dump 1402DFA40)
	GCSendClientConfig(aIndex); // FA/A1 (dump 14061C670)
	GCSendClientPluginConfig(aIndex); // FA/AA (dump 14061C8C0)
	GCSendCommandPanelConfig(aIndex); // FA/20 (dump 140622CF0)
	GSProtocol.GCSetCharColors(aIndex);

	_MAPSVR_DATA * lpSvrData = g_MapServerManager.GetSvrData(g_ConfigRead.server.GetGameServerCode());

	if (lpSvrData != NULL)
	{
		char szMsg[256];

		if (lpSvrData->m_iMinEntryReset > -1 && lpSvrData->m_iMaxEntryReset > -1)
		{
			_snprintf_s(szMsg, sizeof(szMsg), _TRUNCATE, Lang.GetText(lpObj->m_iLangID,731), lpSvrData->m_iMinEntryReset, lpSvrData->m_iMaxEntryReset);
			GSProtocol.GCServerMsgStringSend(szMsg, aIndex, 1);
		}

		if (lpSvrData->m_iMinEntryLevel > -1 && lpSvrData->m_iMaxEntryLevel > -1)
		{
			_snprintf_s(szMsg, sizeof(szMsg), _TRUNCATE, Lang.GetText(lpObj->m_iLangID,789), lpSvrData->m_iMinEntryLevel, lpSvrData->m_iMaxEntryLevel);
			GSProtocol.GCServerMsgStringSend(szMsg, aIndex, 1);
		}
	}

	LuaPlugin_OnCharacterSelectEnter(aIndex);	// Plugins\LuaAPI (dump JGPGetCharList)
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Get Char List Request Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 0x01
 */




// FA:AA (dump 14061C8C0, virtualized, emulated): every field also needs its IGC license feature in the dump (42 flag item,
// 30 anti lag, 35 custom maps, 28 camera, 53 Lua UI); the port has every plugin on
void GCSendClientPluginConfig(int aIndex)
{
	PMSG_CLIENT_PLUGIN_CONFIG pMsg;
	PLUGIN_SETTINGS & Plugin = g_ConfigRead.plugin;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetBE((LPBYTE)&pMsg, 0xFA, 0xAA, sizeof(pMsg));

	pMsg.btFlagItemOption = g_ConfigRead.bFlagItemOptionEnable;
	pMsg.btAntiLag = g_AntiLag.IsEnable();
	pMsg.btLuaCustomMapEnable = Plugin.bLuaCustomMapEnable;

	if (Plugin.bLuaCustomMapEnable == true)
	{
		memcpy(pMsg.szLuaGameScriptKey, Plugin.szLuaGameScriptKey, MAX_LUA_SCRIPT_KEY);
	}

	pMsg.btLicenseValue = 0;
	pMsg.btCamera3D = Plugin.bCamera3D;
	pMsg.btLuaUIEnable = Plugin.bLuaUIEnable;
	memcpy(pMsg.szLuaUIScriptKey, Plugin.szLuaUIScriptKey, MAX_LUA_SCRIPT_KEY);
	pMsg.btClientDevMode = Plugin.bClientDevMode == true && g_ConfigRead.IsDevModeAccount(gObj[aIndex].AccountID) == true;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// FA:20 (dump 140622CF0, virtualized, emulated): the buttons of the command panel (F1)
void GCSendCommandPanelConfig(int aIndex)
{
	PMSG_COMMAND_PANEL_CONFIG pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x20, sizeof(pMsg));

	for (int i = 0; i < MAX_COMMAND_PANEL_BUTTON; i++)
	{
		pMsg.btButton[i] = g_ConfigRead.plugin.bCommandPanel[i];
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void GCSendClientConfig(int aIndex)
{
	PMSG_CLIENT_CONFIG pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetBE((LPBYTE)&pMsg, 0xFA, 0xA1, sizeof(pMsg));	// dump 14061C69E: C3

	pMsg.wReserved = 0;
	pMsg.iCharacterDeleteMaxLevel = g_iCharacterDeleteMaxLevel;
	pMsg.btMaxItemOption = g_ConfigRead.data.common.Is28Opt == true ? 7 : 4;
	pMsg.btTotalWeaponSocketLimit = g_SocketOptionSystem.m_TotalWeaponSocketLimit;
	pMsg.btMaxErrtelRankUp = g_PentagramMixSystem.m_iMaxErrtelRankUp;
	pMsg.btDisplay65kExt = g_ConfigRead.data.common.Display65kExt;
	pMsg.btNotAddMasterLevelToLevel = g_ConfigRead.calc.NotAddMasterLevelToLevel;

	for (int i = 0; i < 16; i++)
	{
		pMsg.iMaxAttackSpeed[i] = (i < MAX_TYPE_PLAYER) ? g_ConfigRead.calc.MaxAttackSpeed[i] : 0;
	}

	pMsg.btItemSellPriceZero = g_ConfigRead.data.common.joinmuSellPriceZero;
	pMsg.btLiftPKPartyRestriction = g_ConfigRead.pk.bLiftPKPartyRestriction;
	pMsg.btAllowExcellentOnSocket = g_ConfigRead.data.common.AllowExcellentOnSocket;	// dump 14061C72F
	pMsg.btAllowExcellentOnLucky = g_ConfigRead.data.common.AllowExcellentOnLucky;
	pMsg.btAllowCustomJewelOnLuckyItem = g_ConfigRead.data.common.AllowCustomJewelOnLuckyItem;	// dump 14061C71B
	pMsg.btAllowEnchantLuckyItemByJewels = g_ConfigRead.data.common.LuckyItemAllowUseJewels != 0;
	pMsg.btAllowRepairLuckyItemDur0 = g_ConfigRead.data.common.AllowRepairLuckyItemDur0;
	pMsg.btAllowTOCAWithTOL = g_ConfigRead.mix.AllowTOCAWithTOL;
	pMsg.btAllowETOCAWithETOL = g_ConfigRead.mix.AllowETOCAWithETOL;
	pMsg.btAllowSameEnhancedOption = g_PentagramMixSystem.m_bAllowSameEnhancedOption;
	pMsg.btEnableClientScan = g_ConfigRead.antihack.EnableClientScan;
	pMsg.btDarkBlessMaxLevel = g_JewelsManager.GetDarkBlessMaxLevel();
	pMsg.btDarkSoulMaxLevel = g_JewelsManager.GetDarkSoulMaxLevel();
	pMsg.btOverrideDefense = g_ConfigRead.data.common.OverrideDefense;	// dump 14061C775
	pMsg.btSpellStoneAllowMixAllItem = g_ConfigRead.mix.SpellStoneAllowMixAllItem;
	memcpy(pMsg.btSpellStoneCreateCount, g_ConfigRead.mix.SpellStoneCreateCount, sizeof(pMsg.btSpellStoneCreateCount));
	pMsg.btSpellStoneCreateItemMinLevel = g_ConfigRead.mix.SpellStoneCreateItemMinLevel;
	pMsg.btSpellStoneCreateItemMinOption = g_ConfigRead.mix.SpellStoneCreateItemMinOption;
	pMsg.iBossBattleToStart = g_BossBattleEvent.GetToStart();
	pMsg.iBossBattlePlayDuration = g_BossBattleEvent.GetPlayDuration();
	pMsg.iBossBattleToClose = g_BossBattleEvent.GetToClose();
	pMsg.wMaxNormalLevel = g_ConfigRead.data.common.UserMaxLevel;
	pMsg.wMaxMasterLevelFor3rdClass = g_ConfigRead.data.common.MLMaxLevelFor3rdClass;
	pMsg.btExpPotionUseAnyChangeUp = g_ConfigRead.data.item.ExpPotionUseAnyChangeUp;
	pMsg.btAllowAllMapPKCtrlMode = g_ConfigRead.pk.bAllowAllMapPKCtrlMode;
	pMsg.btCustomEventWindowMove = g_ConfigRead.data.common.CustomEventWindowMove;
	pMsg.btResetSystemEnable = g_ResetSystem.IsEnable();
	pMsg.btExpToolTipMod = g_ConfigRead.data.common.ExpToolTipMod;	// dump 14061C83F
	memcpy(pMsg.iHPRecoveryOptionLevel, g_ConfigRead.data.common.HPRecoveryOptionLevel, sizeof(pMsg.iHPRecoveryOptionLevel));
	pMsg.iLuckyCoinExchangeCount = g_ConfigRead.data.common.LuckyCoinExchangeCount;
	pMsg.btBlockVirtualMachine = g_ConfigRead.antihack.BlockVirtualMachine;
	pMsg.btUseBlessSoulOnItems = g_ConfigRead.data.common.UseBlessSoulOnItems;
	pMsg.btPersonalStoreAllowMuunItems = g_PersonalStore.IsAllowMuunItems();
	pMsg.btSeasonPassSpecialShop = g_SeasonPassMng.IsSpecialShopEnabled();

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1403B4160: authenticated selection list request.
void DataServerGetCharListRequest(short aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Connected != PLAYER_LOGGED || lpObj->Type != OBJ_USER || lpObj->AccountID[0] == 0)
	{
		return;
	}

	// Local correlation: a new selection list cancels any pending character-load identity.
	memset(lpObj->Name, 0, sizeof(lpObj->Name));

	SDHP_GETCHARLIST pMsg{};

	PHeadSetB((LPBYTE)&pMsg, 0x01, sizeof(pMsg));
	memcpy(pMsg.Id, lpObj->AccountID, MAX_ACCOUNT_LEN);
	pMsg.Number = aIndex;
	pMsg.IsUnityBattleFieldServer = g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? TRUE : FALSE;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}




/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Get Char List Result Packet
 *	Direction : GameServer -> Client
 *  Code     : 0xC1
 *	HeadCode : 0xF3
 *	SubCode  : 0x01
 */
#include "LargeRand.h"


// S22 layout - dump JGCharacterCreateRequest 1403B4290 / JGCharacterCreateFailSend 1403B43B0 (C1 41/02, 46 bytes)
struct PMSG_CHARCREATERESULT
{
	PBMSG_HEAD2 h;	// C1:41:02
	unsigned char Result;	// 4
	unsigned char Name[10];	// 5
	BYTE pos;	// F
	WORD Level;	// 10
	BYTE Class;	// 12
	WORD ChangeUp;	// 14
	BYTE Equipment[24];	// 16
};

static_assert(sizeof(PMSG_CHARCREATERESULT) == 46, "S22 PMSG_CHARCREATERESULT must be 46 bytes");



void JGCharacterCreateRequest(SDHP_CREATECHARRESULT* lpMsg)
{
	PMSG_CHARCREATERESULT pResult;
	char szAccountID[MAX_ACCOUNT_LEN+1];
	int aIndex = lpMsg->Number;

	szAccountID[MAX_ACCOUNT_LEN] = 0;
	memcpy(szAccountID, lpMsg->AccountId, sizeof(lpMsg->AccountId));

	if ( gObjIsAccontConnect(aIndex, szAccountID) == FALSE )
	{
		g_Log.AddC(TColor::Red,  "Request to create character doesn't match the user %s", szAccountID);
		IOCP.CloseClient(aIndex);
		return;
	}

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, S2C_CHARACTER, S2C_CHARACTER_CREATE_RESULT, sizeof(pResult));
	pResult.Result = lpMsg->Result;
	pResult.pos = lpMsg->Pos;
	pResult.Class = lpMsg->ClassSkin >> 4;
	pResult.ChangeUp = lpMsg->ClassSkin & 0x0F;
	pResult.Level = lpMsg->Level;
	memcpy(pResult.Name, lpMsg->Name, sizeof(pResult.Name));

	if ( pResult.Result == 1 )
	{
		memcpy(pResult.Equipment, lpMsg->Equipment, sizeof(pResult.Equipment));
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

void JGCharacterCreateFailSend(int aIndex, char* id)
{
	PMSG_CHARCREATERESULT  pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, S2C_CHARACTER, S2C_CHARACTER_CREATE_RESULT, sizeof(pResult));
	pResult.Result = false;
	pResult.pos = 0;
	memcpy(pResult.Name, id, sizeof(pResult.Name));

	IOCP.DataSend(aIndex, (UCHAR*)&pResult, pResult.h.size);
}



void JGCharDelRequest(SDHP_CHARDELETERESULT * lpMsg)
{
	PMSG_RESULT pResult;
	char szAccountId[MAX_ACCOUNT_LEN+1];
	int aIndex = lpMsg->Number;
	szAccountId[MAX_ACCOUNT_LEN] = 0;
	memcpy(szAccountId, lpMsg->AccountID, sizeof(lpMsg->AccountID));

	if ( ::gObjIsAccontConnect(aIndex, szAccountId) == FALSE )
	{
		g_Log.AddC(TColor::Red, "Request to delete character doesn't match the user %s", szAccountId);
		IOCP.CloseClient(aIndex);

		return;
	}

	pResult.h.c = 0xC1;
	pResult.h.size = sizeof(PMSG_RESULT);
	pResult.h.headcode = S2C_CHARACTER;
	pResult.subcode = S2C_CHARACTER_DELETE_RESULT;
	pResult.result = lpMsg->Result;

	IOCP.DataSend(lpMsg->Number, (UCHAR*)&pResult, pResult.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1403B44D0 and its contiguous fragments through 1403B5A84.
// Local correction: stale replies do not disconnect/reinitialize an unrelated session.
// Auxiliary loads follow routing and C3:41:08; their owner implementations remain independent.
void JGGetCharacterInfo(SDHP_DBCHAR_INFORESULT * lpMsg)
{
	PMSG_CHARMAPJOINRESULT pMsgJoin{};

	char szAccountId[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];
	int aIndex = lpMsg->Number;

	szAccountId[MAX_ACCOUNT_LEN] = 0;
	memcpy(szAccountId, lpMsg->AccountID, MAX_ACCOUNT_LEN);

	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_LOGGED)
	{
		return;
	}

	if (gObjIsAccontConnect(aIndex, szAccountId) == FALSE)
	{
		g_Log.AddC(TColor::Red, "Request to receive character information doesn't match the user %s", szAccountId);
		return;
	}

	szName[MAX_ACCOUNT_LEN] = 0;
	memcpy(szName, lpMsg->Name, MAX_ACCOUNT_LEN);

	// Local correction: account and state alone do not identify the latest character selected in this slot.
	if (lpObj->Name[0] == 0 || strncmp(lpObj->Name, szName, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	if (lpMsg->result == false)
	{
		g_Log.AddC(TColor::Red, "error : %s Character data setting fail %s", szName, lpObj->AccountID);
		IOCP.CloseClient(aIndex);

		return;
	}

	if ((lpMsg->CtlCode & 1) != 0)
	{
		g_Log.AddC(TColor::Red, "error-L1 : Load Block Character infomation", szName, lpObj->AccountID);	// Deathway Fix HERE
		IOCP.CloseClient(aIndex);

		return;
	}

	for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
	{
		if (ObjectMaxRange(i) == FALSE)
		{
			continue;
		}

		LPOBJ lpOther = &gObj[i];

		if (lpOther->Connected == PLAYER_PLAYING)
		{
			if (lpOther->Type == OBJ_USER)
			{
				if (!strncmp(szName, lpOther->Name, MAX_ACCOUNT_LEN) || !strncmp(szAccountId, lpOther->AccountID, MAX_ACCOUNT_LEN))
				{
					g_Log.Add("[Anti-HACK][JGGetCharacterInfo] Attempted Character-Copy by double logging [%s][%s]",
						szName, lpObj->AccountID);
					GSProtocol.GCSendDisableReconnect(aIndex);
					//IOCP.CloseClient(aIndex);
					return;
				}
			}
		}
	}


	g_StarterInventory.SetCharacterData(lpMsg);	// Character.SIC: stats, money and location of the starter settings

	if (gObjSetCharacter((UCHAR*)lpMsg, aIndex) == false)
	{
		g_Log.AddC(TColor::Red, "error : %s Character data setting fail", szName);
		g_Log.AddC(TColor::Red, "CL:%d LV:%d MLV:%d IDX:%d CS:%d", lpMsg->Class, lpMsg->Level, lpMsg->mLevel, aIndex, lpObj->Connected);
		IOCP.CloseClient(aIndex);

		return;
	}


	lpObj->iShield = lpObj->iMaxShield + lpObj->iAddShield;

	if (lpObj->m_Index != aIndex)
	{
		g_Log.AddC(TColor::Red, "Index number error %s %d", __FILE__, __LINE__);
		IOCP.CloseClient(aIndex);

		return;
	}

	if (lpObj->m_PlayerData->Money < 0)
	{
		g_Log.AddC(TColor::Red, "ERROR: MONEY < 0 [%s][%s] %d -> 0", szName, lpObj->AccountID, lpObj->m_PlayerData->Money);
		lpObj->m_PlayerData->Money = 0;
	}

	if (lpObj->m_bMapSvrMoveReq == false)
	{
		if (MapNumberCheck(lpObj->MapNumber) == FALSE)
		{
			g_Log.Add("error-L3 : %s %d", __FILE__, __LINE__);
			IOCP.CloseClient(aIndex);

			return;
		}

		if (lpObj->m_PK_Level > 4)
		{
			lpObj->MapNumber = MAP_INDEX_RORENCIA;
			lpObj->X = 143;
			lpObj->Y = 135;
			lpObj->TX = 143;
			lpObj->TY = 135;

			g_Log.Add("[CRenewal][PKSetting][%s][%s] PkLevel:[%d],KillCount:[%d], PkPoint:[%d] PK Character move to LORENCIA",
				lpObj->AccountID, lpObj->Name, lpObj->m_PK_Level, lpObj->m_PK_Count, lpObj->m_PK_Time);
		}

		short wGameServerCode = g_MapServerManager.CheckMoveMapSvr(lpObj->m_Index, lpObj->MapNumber, lpObj->m_sPrevMapSvrCode, lpObj->m_wMapSvrMoveData);

		if (wGameServerCode != g_ConfigRead.server.GetGameServerCode())
		{
			if (wGameServerCode == -1)
			{
				g_Log.AddC(TColor::Red, "[MapServerMng] Map Server Move Fail : CheckMoveMapSvr() == -1 [%s][%s] (%d)",
					lpObj->AccountID, lpObj->Name, lpObj->m_Index);
				IOCP.CloseClient(aIndex);

				return;
			}

			GJReqMapSvrMove(lpObj->m_Index, wGameServerCode, lpObj->MapNumber, lpObj->X, lpObj->Y);
			g_Log.Add("[MapServerMng] Request to Move Map Server : (%d) - [%s][%s] (%d)",
				wGameServerCode, lpObj->AccountID, lpObj->Name, lpObj->m_Index);

			return;
		}
	}

	if (lpObj->m_PlayerData->m_iSecurityCode != 0)
	{
		lpObj->m_PlayerData->m_bSecurityCheck = false;
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 534), aIndex, 0);
	}
	else
	{
		lpObj->m_PlayerData->m_bSecurityCheck = true;
	}

	lpObj->m_bMapSvrMoveReq = false;
	lpObj->m_bMapSvrMoveReq_2 = false;

	PHeadSubSetBE((LPBYTE)&pMsgJoin, S2C_CHARACTER, S2C_CHARACTER_MAP_JOIN, sizeof(pMsgJoin));
	pMsgJoin.MapX = lpObj->X;
	pMsgJoin.MapY = lpObj->Y;
	pMsgJoin.MapNumber = GetClientMapNumber(lpObj->MapNumber);
	pMsgJoin.Dir = lpObj->Dir;

	UINT64 Experience = lpObj->m_PlayerData->Experience;

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) != FALSE)
	{
		Experience = lpObj->m_PlayerData->MasterExperience;
	}

	pMsgJoin.ExpHHH = SET_NUMBERH(SET_NUMBERHW(HIDWORD(Experience)));
	pMsgJoin.ExpHHL = SET_NUMBERL(SET_NUMBERHW(HIDWORD(Experience)));
	pMsgJoin.ExpHLH = SET_NUMBERH(SET_NUMBERLW(HIDWORD(Experience)));
	pMsgJoin.ExpHLL = SET_NUMBERL(SET_NUMBERLW(HIDWORD(Experience)));
	pMsgJoin.ExpLHH = SET_NUMBERH(SET_NUMBERHW(LODWORD(Experience)));
	pMsgJoin.ExpLHL = SET_NUMBERL(SET_NUMBERHW(LODWORD(Experience)));
	pMsgJoin.ExpLLH = SET_NUMBERH(SET_NUMBERLW(LODWORD(Experience)));
	pMsgJoin.ExpLLL = SET_NUMBERL(SET_NUMBERLW(LODWORD(Experience)));

	UINT64 NextExperience = lpObj->m_PlayerData->NextExp;

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) != FALSE)
	{
		NextExperience = lpObj->m_PlayerData->MasterNextExp;
	}

	pMsgJoin.NextExpHHH = SET_NUMBERH(SET_NUMBERHW(HIDWORD(NextExperience)));
	pMsgJoin.NextExpHHL = SET_NUMBERL(SET_NUMBERHW(HIDWORD(NextExperience)));
	pMsgJoin.NextExpHLH = SET_NUMBERH(SET_NUMBERLW(HIDWORD(NextExperience)));
	pMsgJoin.NextExpHLL = SET_NUMBERL(SET_NUMBERLW(HIDWORD(NextExperience)));
	pMsgJoin.NextExpLHH = SET_NUMBERH(SET_NUMBERHW(LODWORD(NextExperience)));
	pMsgJoin.NextExpLHL = SET_NUMBERL(SET_NUMBERHW(LODWORD(NextExperience)));
	pMsgJoin.NextExpLLH = SET_NUMBERH(SET_NUMBERLW(LODWORD(NextExperience)));
	pMsgJoin.NextExpLLL = SET_NUMBERL(SET_NUMBERLW(LODWORD(NextExperience)));

	pMsgJoin.LevelUpPoint = lpObj->m_PlayerData->LevelUpPoint;
	pMsgJoin.Str = lpObj->m_PlayerData->Strength;
	pMsgJoin.Dex = lpObj->m_PlayerData->Dexterity;
	pMsgJoin.Vit = lpObj->m_PlayerData->Vitality;
	pMsgJoin.Energy = lpObj->m_PlayerData->Energy;
	pMsgJoin.Money = lpObj->m_PlayerData->Money;
	pMsgJoin.PkLevel = lpObj->m_PK_Level;
	pMsgJoin.Life = lpObj->Life;
	pMsgJoin.MaxLife = lpObj->AddLife + lpObj->MaxLife;
	pMsgJoin.Mana = lpObj->Mana;
	pMsgJoin.MaxMana = lpObj->AddMana + lpObj->MaxMana;
	pMsgJoin.wShield = lpObj->iShield;
	pMsgJoin.wMaxShield = lpObj->iMaxShield + lpObj->iAddShield;
	pMsgJoin.CtlCode = lpMsg->CtlCode;
	pMsgJoin.BP = lpObj->BP;
	pMsgJoin.MaxBP = lpObj->MaxBP + lpObj->AddBP;
	pMsgJoin.Leadership = lpObj->Leadership;
	pMsgJoin.InvExpansion = lpObj->m_PlayerData->m_InventoryExpansion;
	pMsgJoin.IGCLife = lpObj->Life;
	pMsgJoin.IGCMaxLife = lpObj->AddLife + lpObj->MaxLife;
	pMsgJoin.IGCMana = lpObj->Mana;
	pMsgJoin.IGCMaxMana = lpObj->AddMana + lpObj->MaxMana;
	pMsgJoin.Ruud = lpObj->m_PlayerData->Ruud;
	pMsgJoin.IGCShield = lpObj->iShield;
	pMsgJoin.IGCMaxShield = lpObj->iMaxShield + lpObj->iAddShield;
	pMsgJoin.IGCBP = lpObj->BP;
	pMsgJoin.IGCMaxBP = lpObj->MaxBP + lpObj->AddBP;
	pMsgJoin.Flags = 2 * (lpObj->m_PlayerData->m_btGiantMountGrade & 0x1F);
	if (lpObj->m_PlayerData->m_bGiantMountRide == true)
	{
		pMsgJoin.Flags |= 0x80;
	}
	lpObj->m_dwAttackKey = GetLargeRand();	// dump sub_1404F6E00
	pMsgJoin.AttackKey = lpObj->m_dwAttackKey;
	lpObj->m_PlayerData->m_i64WalkCheckIgnoreTick = GetTickCount64();
	pMsgJoin.Exp = Experience;
	pMsgJoin.NextExp = NextExperience;
	pMsgJoin.Level = lpObj->Level;
	pMsgJoin.PrevLevelExp = (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) != FALSE || lpObj->Level <= 0) ? 0 : gLevelExperience[lpObj->Level - 1];
	pMsgJoin.LevelUpPoint32 = lpObj->m_PlayerData->LevelUpPoint;
	short AddPoint = 0;
	short MaxAddPoint = 0;
	short MinusPoint = 0;
	short MaxMinusPoint = 0;

	if (lpObj->m_PlayerData->m_iFruitAddPoint == -10)	// dump 1403B4DA7: a character saved before the fruit counter existed
	{
		gObjCalcFruitAddPoint(lpObj->m_Index);
	}

	gObjGetStatPointState(lpObj->m_Index, AddPoint, MaxAddPoint, MinusPoint, MaxMinusPoint);
	pMsgJoin.AddPoint = AddPoint;
	pMsgJoin.MaxAddPoint = MaxAddPoint;
	pMsgJoin.wMinusPoint = MinusPoint;
	pMsgJoin.wMaxMinusPoint = MaxMinusPoint;

	g_Log.Add("[FRUIT System] [%s][%s] (MinusPoint:%d/PlusPoint:%d) (MaxMinus:%d/MaxPlus:%d)",
		lpObj->AccountID, lpObj->Name, MinusPoint, AddPoint, MaxMinusPoint, MaxAddPoint);

	if (AddPoint < 0 || AddPoint > MaxAddPoint || MinusPoint < 0 || MinusPoint > MaxMinusPoint)
	{
		g_Log.Add("[FRUIT System] Character Stat Error [%s][%s] (MinusPoint:%d/PlusPoint:%d) (MaxMinus:%d/MaxPlus:%d)",
			lpObj->AccountID, lpObj->Name, MinusPoint, AddPoint, MaxMinusPoint, MaxAddPoint);
	}

	if (g_ArcaBattle.IsArcaBattleServer() == TRUE && g_AcheronGuardianEvent.IsPlayStart() == FALSE)
	{
		g_ArcaBattle.SendArcaBattlePlayInfo(lpObj, 1);
		g_ArcaBattle.SendArcaBattleCurrentState(lpObj);
	}

	if (g_ArcaBattle.IsArcaBattleServer() == TRUE && g_AcheronGuardianEvent.IsPlayStart() == TRUE)
	{
		g_ArcaBattle.SendArcaBattleCurrentState(lpObj);
	}

	if (g_ArcaBattle.IsArcaBattleServer() == TRUE && g_AcheronGuardianEvent.IsPlayStart() == FALSE)
	{
		g_ArcaBattle.EnterArcaBattleEvent(lpObj->m_Index);
	}

	g_QuestInfo.QuestInfoSave(lpObj);

	GCResetCountSend(aIndex, lpObj->m_PlayerData->m_iResets);	// dump JGGetCharacterInfo 1403B4F04 -> 14061F560, C1 FA:0B
	g_MapAttr.SendEnable3DMapList(aIndex);	// T4 GameProtocol sub_14061F400, caller 1403B4F13.
	GCPathSystemSend(aIndex);	// S22 FA:5B PathSystem state (dump 1403B4F1B)
	IOCP.DataSend(aIndex, (UCHAR*)&pMsgJoin, pMsgJoin.h.size);

	GCItemListSend(aIndex);
	FriendListRequest(aIndex);
	GDReqMuHelperPartySettings(aIndex);
	g_CMuRummyMng.GDReqCardInfo(lpObj);
	g_CMuunSystem.GDReqLoadMuunInvenItem(lpObj);
	g_CMuunSystem.GDReqMuunPeriodItemInfo(lpObj);
	g_MonsterSoul.AddUser(lpObj);
	GSProtocol.GCMagicListMultiSend(lpObj, 0);
	g_MasterLevelSkillTreeSystem.SendMLData(lpObj);
	g_MasterLevelSkillTreeSystem.CGReqGetMasterLevelSkillTree(aIndex);
	g_SkillTree4th.GCSendList(aIndex);

	if (lpObj->MapNumber == MAP_INDEX_FEREA)
	{
		g_FereaBossZone.SendToUserBossZoneDoorBlockInfo(aIndex);
	}

	GDReqLoadEventInvenItem(lpObj);
	GSProtocol.CGRequestQuestInfo(aIndex);
	g_QuestInfo.GDReqQuestMonsterKillLoad(aIndex);
	g_PeriodItemEx.RequestPeriodItemInfo(lpObj);
	g_LuckyItemManager.GDReqLuckyItemSelect(lpObj);
	g_GensSystem.ReqExDBGensInfo(lpObj);
	g_GensSystem.GDReqAbusingInfo(lpObj);
	g_GensSystem.ReqGensRewardDay(lpObj);
	g_BuffEffect.RequestPeriodBuffSelect(lpObj);
	g_PentagramSystem.DBREQ_GetPentagramJewel(lpObj, lpMsg->AccountID, 0);
	g_PentagramSystem.DBREQ_GetPentagramJewel(lpObj, lpMsg->AccountID, 1);
	g_HuntingRecord.GDReqUserOpenLoad(aIndex);
	g_MineSystem.CheckIsUPTUserWhenConnect(aIndex);
	g_GremoryCase.GDReqStorageItemList(aIndex);
	g_SendNPCInfo.SendNpcCoordinate(aIndex, lpObj->MapNumber, 0);
	g_SendNPCInfo.SendPortalCoordinate(aIndex, lpObj->MapNumber);
	GCSendExpBonusInfo(aIndex);
	g_UnityBattleField.GDReqCheckJoinedUnityBattleField(aIndex, g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? TRUE : FALSE, 0);
	g_UnityBattleField.SendUBFNotice(aIndex);
	g_StatSpec.SendOptionList(lpObj);
	g_ScoreBanner.GCSendUsingScoreBoard(aIndex);
	g_CancelItemSale.GDReqSoldItemList(aIndex);
	g_EventMapPoint.GDReqEnterCount(lpObj);
	g_Labyrinth.GDReqLabyrinthInfo(aIndex);
	g_EvoMonRenewal.GDReqEvolutionMonsterInfo(aIndex);
	g_EvoMonRenewal.SetEvolutionMonsterReAuthorize(lpObj);
	g_PersonalStore.GDReqStoreInfo(aIndex, lpObj->m_PlayerData->m_iCharacterDbNumber);
	g_ArtifactSystem.GDReqLoad(lpObj);
	g_SeasonPassMng.GDReqLoad(aIndex);
	g_WingCoreSystem.GDReqWingCoreInfo(lpObj);
	g_AbilityCard.GDReqLoadInventory(lpObj);
	g_EventMapPoint.EnterReservedEvent(aIndex);

	if (g_ConfigRead.server.GetServerType() == SERVER_MARKET && g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == ITL_TYPE_LEAGUE)
	{
		g_IllusionTempleLeagueEvent.GD_Load_ITLUserEnterCount(lpObj->Name, aIndex);
	}

	g_EventMapPoint.SendEventStates(aIndex);
	DGGuildMemberInfoRequest(aIndex);
	GDReqChatBlockLoad(aIndex);
	gMoveCommand.GDReqFavoriteWarpLoad(aIndex);
	g_CustomQuest.GDReqLoad(aIndex);
	g_HuntPointSystem.GDReqLoad(aIndex);
	g_ResetSystem.GDReqResetInfoLoad(aIndex);
	gMoveCommand.GCSendWarpMonsterInfo(lpObj);

	lpObj->m_PlayerData->m_dwMapMoveKeyValue = g_KeyGenerater.GenerateSeedValue();
	GSProtocol.GCSendMapMoveCheckSum(lpObj);

	if (g_ConfigRead.data.common.EnterGameMessage == 1)
	{
		// dump 1403B52D0: one C1:02 per playing user (Connected == PLAYER_PLAYING, Type == OBJ_USER, the entering user
		// included), the text Lang 544 in the receiver's language (obj+0x28)
		for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			if (ObjectMaxRange(n) == FALSE)
			{
				continue;
			}

			LPOBJ lpReceiver = &gObj[n];

			if (lpReceiver->Connected != PLAYER_PLAYING || lpReceiver->Type != OBJ_USER)
			{
				continue;
			}

			PMSG_CHATDATA_WHISPER pMsg{};
			PHeadSetB((LPBYTE)&pMsg, 0x02, sizeof(pMsg));

			memset(pMsg.chatmsg, 0x00, sizeof(pMsg.chatmsg));
			memcpy(pMsg.id, lpObj->Name, sizeof(pMsg.id));
			strncpy(pMsg.chatmsg, Lang.GetText(lpReceiver->m_iLangID,544), sizeof(pMsg.chatmsg) - 1);	// S22 75-byte C1:02 (dump 1403B5386 strcpy's the text unbounded)

			pMsg.h.size -= sizeof(pMsg.chatmsg);
			pMsg.h.size += strlen(pMsg.chatmsg) + 1;

			IOCP.DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);	// 1403B53EE
		}
	}

	// dump JGGetCharacterInfo 1403B5408: no welcome message nor GM entry notice on the BattleCore and instance servers
	if (g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE && g_ConfigRead.server.GetServerType() != SERVER_INSTANCE)
	{
		if (g_ConfigRead.data.common.WelcomeMessage == true)	// Common.ini WelcomeMessage: lang 678 (1403B541A)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 678), lpObj->m_Index, 0);
		}

		// Common.ini GMEntryNotification (1403B544D): lang 779 with the name, map and position of the GM to every other player
		// whose VIP level reaches GMTypeEntryNotificationMinVipLevel, as GMTypeEntryNotificationMsgType
		if (g_ConfigRead.data.common.GMEntryNotification == true &&
			((int)lpObj->Authority & g_ConfigRead.data.common.GMTypeEntryNotification) == g_ConfigRead.data.common.GMTypeEntryNotification &&
			lpObj->MapNumber <= 199)
		{
			int iMinVipLevel = g_VipSystem.GetVipLevel(g_ConfigRead.data.common.GMTypeEntryNotificationMinVipLevel);	// 1404B6630

			for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				if (ObjectMaxRange(n) == FALSE)
				{
					continue;
				}

				LPOBJ lpReceiver = &gObj[n];

				if (lpReceiver->Connected != PLAYER_PLAYING || lpReceiver->Type != OBJ_USER || n == lpObj->m_Index)
				{
					continue;
				}

				if (g_VipSystem.GetVipLevel(lpReceiver->m_PlayerData->VipType) < iMinVipLevel)	// 1404B65F0
				{
					continue;
				}

				char szMsg[256];
				_snprintf_s(szMsg, sizeof(szMsg), _TRUNCATE, Lang.GetText(lpReceiver->m_iLangID, 779), lpObj->Name, Lang.GetMap(lpReceiver->m_iLangID, lpObj->MapNumber), lpObj->X, lpObj->Y);
				GSProtocol.GCServerMsgStringSend(szMsg, n, g_ConfigRead.data.common.GMTypeEntryNotificationMsgType);
			}
		}
	}

	gObjUseSkill.SkillChangeUse(lpObj->m_Index);

	GSProtocol.GCReFillSend(aIndex, lpObj->Life, 0xFF, 0, lpObj->iShield);
	GSProtocol.GCReFillSend(aIndex, lpObj->AddLife + lpObj->MaxLife, 0xFE, 0, lpObj->iAddShield + lpObj->iMaxShield);

	GSProtocol.GCManaSend(aIndex, lpObj->Mana, 0xFF, 0, lpObj->BP);
	// Local correction of the original 1403B5646..1403B5671: preserve the bonus totals already sent at bootstrap.
	GSProtocol.GCManaSend(aIndex, lpObj->MaxMana + lpObj->AddMana, 0xFE, 0, lpObj->MaxBP + lpObj->AddBP);

	GDReqMuBotLoad(aIndex);
	GDReqMuHelperPlusLoad(aIndex);
	GSProtocol.GCResSendExpEventInfo(aIndex);

	PMSG_SETAGILITYBUG pAgilityBug{};
	pAgilityBug.h.c = 0xC1;
	pAgilityBug.h.headcode = 0xFA;
	pAgilityBug.h.size = sizeof(pAgilityBug);
	pAgilityBug.subcode = 0xA2;

	// dump 14061A9C0: Common.ini AgilityBugFix<class> (0 automatic, 2-15 fixed timing of the client)
	pAgilityBug.value = (lpObj->Class >= 0 && lpObj->Class < MAX_TYPE_PLAYER) ? (BYTE)g_ConfigRead.data.common.AgilityBugFix[lpObj->Class] : 0;

	IOCP.DataSend(aIndex, (LPBYTE)&pAgilityBug, sizeof(pAgilityBug));
	GCSendPlayTimeInit(aIndex);
	g_MuQuest.GDReqLoad(aIndex);
	g_GuideQuest.GDReqLoad(aIndex);

	if (g_PlayTimeEvent.IsActive() == true)
	{
		GSProtocol.GCSendEventBanner(aIndex, 23);
	}

	g_PlayTimeEvent.GDReqLoad(lpObj);
	g_BlessingBoxEvent.OnCharacterLoad(aIndex);
	g_AnniversaryEvent.OnCharacterLoad(aIndex);

	if (g_ConfigRead.data.common.LuckyItemAllowUseJewels == true)
	{
		BYTE dataenable[] = { 0xC1, 0x04, 0xFA, 0xA4 };
		IOCP.DataSend(aIndex, dataenable, sizeof(dataenable));
	}

	if (g_ConfigRead.data.common.joinmuRemoveItemSellDropRestriction == true)
	{
		BYTE dataenable[] = { 0xC1, 0x04, 0xFA, 0xB0 };
		IOCP.DataSend(aIndex, dataenable, sizeof(dataenable));
	}

	GSProtocol.GCSendRareItemPriceInfo(aIndex);

	if(g_ConfigRead.data.common.bReconnectSystem == 0)
	{
		GSProtocol.GCSendDisableReconnectSystem(aIndex);
	}

	if (lpObj->MapNumber == GOD_OF_DARKNESS_MAP)	// dump JGGetCharacterInfo -> 140431F00: C1 76:25 when the character enters on map 122
	{
		g_GodOfDarkness.SendState(aIndex);
	}

	g_DeathExpPotionMng.GDReqLoad(aIndex);
	g_CharacterItemDrop.GDReqLoad(lpObj);
	g_KillCountMng.GDReqLoad(aIndex);
	GSProtocol.GDReqAutoStatLoad(aIndex);
	GCSendPersonalStoreState(aIndex, g_PersonalStore.IsEnabled());
	g_VipSystem.ApplyJoinGameBuffs(lpObj);
	g_CustomRankSystem.SetRank(lpObj);
	gObjSetWalkCheckPosition(lpObj, lpObj->X, lpObj->Y, lpObj->MapNumber);

	// dump 1403B5850: the VIP status in the language of the user (Lang VIPSystem 109 on an equality server, 108 with the VIP
	// name, 104 a free player), then the server event type (879 ManualPlay, 880 SpeedServer)
	char * szVipMsg;

	if (g_VipSystem.GetServerAccessType() == -2)
	{
		szVipMsg = Lang.GetVipText(lpObj->m_iLangID, 109);
	}

	else if (g_VipSystem.IsVipUser(lpObj) == true)
	{
		szVipMsg = Lang.GetVipText(lpObj->m_iLangID, 108);
	}

	else
	{
		szVipMsg = Lang.GetVipText(lpObj->m_iLangID, 104);
	}

	if (szVipMsg != NULL)
	{
		MsgOutput(aIndex, szVipMsg, g_VipSystem.GetVipName(lpObj->m_iLangID, lpObj->m_PlayerData->VipType));
	}

	if (g_ConfigRead.server.GetServerEventType() == SERVER_EVENT_MANUALPLAY)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 879));
	}

	else if (g_ConfigRead.server.GetServerEventType() == SERVER_EVENT_SPEEDSERVER)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 880));
	}

	g_ItemBankMng.GDReqLoad(aIndex);	// dump 1400A9970
	g_DailyRewards.GDReqLoad(aIndex);	// dump 1400A0A90
	gMSetBase.SendMapMonsterList(aIndex);

	// dump 1403B58DA: MapServerInfo.xml Min/MaxEntry* of this server (level plus the master level unless
	// NotAddMasterLevelToLevel, resets, grand resets); outside them the character goes back to the selection (gObjCloseSet 1),
	// below a minimum the starter settings and the channel party move are skipped as well
	_MAPSVR_DATA * lpThisSvrData = g_MapServerManager.GetSvrData(g_ConfigRead.server.GetGameServerCode());
	bool bBelowEntryMin = false;

	if (lpThisSvrData != NULL)
	{
		int iEntryLevel = lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);
		int iEntryReset = lpObj->m_PlayerData->m_iResets;
		int iEntryGrandReset = lpObj->m_PlayerData->m_iGrandResets;

		if ((lpThisSvrData->m_iMinEntryLevel != -1 && iEntryLevel < lpThisSvrData->m_iMinEntryLevel) ||
			(lpThisSvrData->m_iMinEntryReset != -1 && iEntryReset < lpThisSvrData->m_iMinEntryReset) ||
			(lpThisSvrData->m_iMinEntryGrandReset != -1 && iEntryGrandReset < lpThisSvrData->m_iMinEntryGrandReset))
		{
			bBelowEntryMin = true;
			gObjCloseSet(aIndex, 1);
		}
		else if ((lpThisSvrData->m_iMaxEntryLevel != -1 && iEntryLevel > lpThisSvrData->m_iMaxEntryLevel) ||
			(lpThisSvrData->m_iMaxEntryReset != -1 && iEntryReset > lpThisSvrData->m_iMaxEntryReset) ||
			(lpThisSvrData->m_iMaxEntryGrandReset != -1 && iEntryGrandReset > lpThisSvrData->m_iMaxEntryGrandReset))
		{
			gObjCloseSet(aIndex, 1);
		}
	}

	if (bBelowEntryMin == false)
	{
		g_StarterInventory.SetCharacter(aIndex);	// Character.SIC: master level, equipment, inventory, skills and buffs
	}

	LuaPlugin_OnCharacterJoinMap(aIndex);	// Plugins\LuaAPI onCharacterJoinMap (dump 1406A8390, caller virtualized)

	if (bBelowEntryMin == false && lpObj->m_PlayerData->m_wChannelMoveArea != 0xFFFF)	// party move continued in this channel (dump 1403B5A16)
	{
		gObjAddMsgSendDelay(lpObj, 1002, aIndex, 3000, 0);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403B5A90; dynamic join list sub_1403B4F47.
void GCItemListSend(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	PMSG_INVENTORYLISTCOUNT pMsgILC;	// Packet Message Item List Count
	PMSG_INVENTORYLIST pMsgIL;	// Packet Message Item List
	int sOfs = sizeof(PMSG_INVENTORYLISTCOUNT);
	int pMsgILSize = sizeof(PMSG_INVENTORYLIST);
	BYTE sendBuf[4096];
	LPOBJ lpObj = &gObj[aIndex];
	int itemcount = 0;
	
	for ( int n=0;n<INVENTORY_SIZE;n++)
	{
		if ( lpObj->pInventory[n].IsItem() == TRUE )
		{
			if ( lpObj->pInventory[n].m_bItemExist == false )
			{
				continue;
			}

			pMsgIL.Pos = n;
			ItemByteConvert(pMsgIL.ItemInfo,lpObj->pInventory[n]);
			memcpy(&sendBuf[sOfs], &pMsgIL, pMsgILSize);
			itemcount++;
			sOfs += pMsgILSize;
		}
	}

	pMsgILC.h.c = 0xC4;
	pMsgILC.h.headcode = S2C_CHARACTER;
	pMsgILC.subcode = S2C_CHARACTER_INVENTORY_LIST; // dump 1403B5A90
	pMsgILC.h.sizeH = SET_NUMBERH(sOfs);
	pMsgILC.h.sizeL = SET_NUMBERL(sOfs);
	pMsgILC.Count = itemcount;
	memcpy(sendBuf, &pMsgILC, sizeof(PMSG_INVENTORYLISTCOUNT));

	IOCP.DataSend(aIndex, sendBuf, sOfs);
	g_ExtendedOptionSystem.GCSendExtendedOptions(lpObj, 0);	// dump 1403B5A90
	g_DynamicOptionSystem.GCSendOptions(aIndex);	// Join bootstrap sub_1403B4F47, also refresh the cache with an inventory resync.
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Save Character Info Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC2
 *	HeadCode  : 0x07
 */
// DataServer dump 140017270: C2 07, 10240 bytes
#pragma pack (1)
struct SDHP_DBCHAR_INFOSAVE
{
	PWMSG_HEAD h;	// C2:07
	char AccountID[11];	// 4
	char Name[11];	// F
	short Level;	// 1A
	short mLevel;	// 1C
	BYTE Class;	// 1E
	BYTE unk1F;
	int LevelUpPoint;	// 20
	int mlPoint;	// 24
	UINT64 Exp;	// 28
	UINT64 mlExp;	// 30
	UINT64 NextExp;	// 38
	UINT64 mlNextExp;	// 40
	int Money;	// 48
	WORD Str;	// 4C
	WORD Dex;	// 4E
	WORD Vit;	// 50
	WORD Energy;	// 52
	DWORD Life;	// 54
	DWORD MaxLife;	// 58
	DWORD Mana;	// 5C
	DWORD MaxMana;	// 60
	BYTE dbInventory[7648];	// 64
	BYTE dbMagicList[2250];	// 1E44
	WORD MapNumber;	// 270E
	BYTE MapX;	// 2710
	BYTE MapY;	// 2711
	BYTE Dir;	// 2712
	BYTE unk2713;
	int PkCount;	// 2714
	int PkLevel;	// 2718
	int PkTime;	// 271C
	BYTE dbQuest[100];	// 2720
	BYTE CharInfoSave;	// 2784 - insert into T_CurCharName
	BYTE unk2785;
	WORD Leadership;	// 2786
	WORD ChatLitmitTime;	// 2788
	BYTE unk278A[2];
	int resets;	// 278C
	char MarryName[11];	// 2790
	char Married;	// 279B
	int WinDuels;	// 279C
	int LoseDuels;	// 27A0
	BYTE unk27A4[4];
	INT64 ChatBlockTime;	// 27A8
	DWORD PenaltyMask;	// 27B0
	int Ruud;	// 27B4
	BYTE OpenHuntingLog;	// 27B8
	BYTE unk27B9[3];
	int StatGP;	// 27BC
	int StatCoin;	// 27C0
	int i4thSkillPoint;	// 27C4
	WORD AddStrength;	// 27C8
	WORD AddDexterity;	// 27CA
	WORD AddVitality;	// 27CC
	WORD AddEnergy;	// 27CE
	WORD AddLeadership;	// 27D0
	BYTE unk27D2[2];
	int FruitAddPoint;	// 27D4
	int FruitDecPoint;	// 27D8
	int GrandResets;	// 27DC
	int MonStat;	// 27E0
	int Age;	// 27E4
	int CJL;	// 27E8
	BYTE StarterInventory;	// 27EC
	BYTE WingCoreType;	// 27ED
	BYTE WingCoreLevel;	// 27EE
	BYTE GiantMountType;	// 27EF
	BYTE GiantMountWear;	// 27F0
	BYTE unk27F1[7];
	INT64 LastFreePotionUseTime;	// 27F8
};
#pragma pack ()

static_assert(sizeof(SDHP_DBCHAR_INFOSAVE) == 10240, "SDHP_DBCHAR_INFOSAVE must be 10240 bytes");

void GJSetCharacterInfo(LPOBJ lpObj, int aIndex, BOOL bMapServerMove)
{
	if ( lpObj->m_bMapSvrMoveQuit == true )
	{
		g_Log.AddC(TColor::Red, "[MapServerMng] GJSetCharacterInfo() - Inventory Already Saved [%s][%s] (%d)",
			lpObj->AccountID, lpObj->Name, lpObj->m_Index);

		return;
	}

	if ( bMapServerMove == TRUE )
	{
		// the time goes before the flag: the save below takes a while and gObjSecondProc, on the timer thread, deletes a character
		// with the flag whose time is 30 seconds old. JG 0x7A set the time only after the save (0 until then), so the check that fell
		// into the save removed the character, the client got no new address and stood still (27.12.2026, 1 of about 150 moves)
		lpObj->m_dwMapSvrQuitTick = GetTickCount();
		lpObj->m_bMapSvrMoveQuit = TRUE;

		g_Log.AddC(TColor::Brown,  "[MapServerMng][%s][%s] GJSetCharacterInfo() - MapServerMove Character Save Start (%d)",
			lpObj->AccountID, lpObj->Name, lpObj->m_Index);

		g_HuntPointSystem.MapServerMove(aIndex);	// dump 1402CCFC0 type 3
	}

	if (lpObj->Type == OBJ_USER && lpObj->m_btOpenWarehouse == TRUE)
	{
		GDSetWarehouseList(aIndex, FALSE);
	}

	g_QuestInfo.GDReqQuestMonsterKillSave(aIndex);
	g_CharacterItemDrop.GDReqSave(lpObj);	// dump 14009C450 (caller virtualized)
	g_HarmonyOptionRenewal.GDReqSave(aIndex, 0);
	g_HuntPointSystem.GDReqSave(aIndex);	// dump 1403CE5A0, C3:71
	g_ResetCommand.GDGrandResetRewardSave(aIndex);	// dump 1403CD6F0, C3:12
	GDReqPkClearCooldownSave(aIndex);	// dump 1403CD890, C3:30
	GDReqValueLimitSave(aIndex);	// dump 1403CDC80, C3:43
	g_CustomQuest.GDReqSave(aIndex);	// dump 1403CE3C0 (caller virtualized), C3:80
	g_ResetSystem.GDReqResetInfoSave(aIndex);	// dump 140479110, C3:91
	// dump 1403B6791..1403B684B: the systems below are saved on every character save (periodic, map server move, close),
	// not only when the character leaves; each one checks that its data was loaded
	g_PlayTimeEvent.GDReqSave(lpObj);	// dump 14046F130
	g_MonsterSoul.SaveConverters(lpObj);	// dump 140455510
	g_ArtifactSystem.GDReqSave(lpObj);	// dump 14029FC70
	g_SeasonPassMng.GDReqSave(aIndex);	// dump 140485B70
	g_WingCoreSystem.GDReqSaveWingCoreInfo(aIndex);	// dump 1404B8A10
	g_DeathExpPotionMng.GDReqSave(aIndex);	// dump 1400A31F0
	g_DailyRewards.GDReqSave(lpObj);	// dump 1400A0E60
	g_QuestSystem.GDReqSave(aIndex);	// dump 1404718C0
	g_EventMapPoint.GDSaveEnterCount(lpObj);	// dump 1403E9C30
	g_HuntingRecord.GDReqUserOpenSave(lpObj);	// dump 1403CCDF0
	g_GuideQuest.GDReqSave(aIndex);	// dump 1402E3AD0
	g_MuQuest.GDReqSave(aIndex);	// dump 14045AB40

	SDHP_DBCHAR_INFOSAVE pCSave;	// Packet Character Save
 
	memset(&pCSave, 0, sizeof(pCSave));
	pCSave.h.c = 0xC2;
	pCSave.h.headcode = 0x07;
	pCSave.h.sizeH = sizeof(SDHP_DBCHAR_INFOSAVE) >> 8;
	pCSave.h.sizeL = sizeof(SDHP_DBCHAR_INFOSAVE) & 0xFF;
	pCSave.Name[MAX_ACCOUNT_LEN] = 0;
	memcpy(pCSave.AccountID, lpObj->AccountID, sizeof(pCSave.AccountID)-1);
	memcpy(pCSave.Name, lpObj->Name, sizeof(pCSave.Name)-1);
	pCSave.Class = lpObj->m_PlayerData->DbClass;
	pCSave.Level = lpObj->Level;
	pCSave.mLevel = lpObj->m_PlayerData->MasterLevel;
	pCSave.LevelUpPoint = lpObj->m_PlayerData->LevelUpPoint;
	pCSave.mlPoint = lpObj->m_PlayerData->MasterPoint;
	pCSave.Exp = lpObj->m_PlayerData->Experience;
	pCSave.mlExp = lpObj->m_PlayerData->MasterExperience;
	pCSave.NextExp = lpObj->m_PlayerData->NextExp;
	pCSave.mlNextExp = lpObj->m_PlayerData->MasterNextExp;
	pCSave.Money = lpObj->m_PlayerData->Money;
	pCSave.Str = lpObj->m_PlayerData->Strength;
	pCSave.Dex = lpObj->m_PlayerData->Dexterity;
	pCSave.Vit = lpObj->m_PlayerData->Vitality;
	pCSave.Energy = lpObj->m_PlayerData->Energy;
	pCSave.Life = lpObj->Life;
	pCSave.MaxLife =lpObj->MaxLife;
	pCSave.Mana = lpObj->Mana;
	pCSave.MaxMana = lpObj->MaxMana;
	ItemByteConvert32((LPBYTE)pCSave.dbInventory , lpObj->pInventory, DB_INVENTORY_SIZE);
	MagicByteConvert(pCSave.dbMagicList, lpObj->Magic, DB_MAGIC_SIZE);
	pCSave.MapNumber = GetClientMapNumber(lpObj->MapNumber);	// dump GJSetCharacterInfo: an instance map saves its base map
	pCSave.MapX = lpObj->X;
	pCSave.MapY = lpObj->Y;
	pCSave.Dir = lpObj->Dir;
	pCSave.PkCount = lpObj->m_PK_Count;
	pCSave.PkLevel = lpObj->m_PK_Level;
	pCSave.PkTime = lpObj->m_PK_Time;
	pCSave.Leadership = lpObj->Leadership;
	pCSave.ChatLitmitTime = lpObj->ChatLimitTime;
	pCSave.FruitAddPoint = lpObj->m_PlayerData->m_iFruitAddPoint;
	pCSave.FruitDecPoint = lpObj->m_PlayerData->iFruitPoint;
	pCSave.CharInfoSave = 0;
	pCSave.resets = lpObj->m_PlayerData->m_iResets;
	memcpy(pCSave.dbQuest, lpObj->m_PlayerData->m_Quest, sizeof(pCSave.dbQuest));
	memcpy(pCSave.MarryName, lpObj->MarryName, sizeof(pCSave.MarryName));
	pCSave.Married = lpObj->Married;
	pCSave.WinDuels = lpObj->WinDuels;
	pCSave.LoseDuels = lpObj->LoseDuels;
	pCSave.ChatBlockTime = lpObj->ChatBlockTime;
	pCSave.PenaltyMask = lpObj->PenaltyMask;
	pCSave.Ruud = lpObj->m_PlayerData->Ruud;
	pCSave.OpenHuntingLog = lpObj->m_PlayerData->m_bOpenHuntingLog;
	pCSave.StatGP = lpObj->m_PlayerData->m_iStatGP;
	pCSave.StatCoin = lpObj->m_PlayerData->m_iStatCoin;
	pCSave.i4thSkillPoint = lpObj->m_PlayerData->m_i4thSkillPoint;
	pCSave.AddStrength = lpObj->m_PlayerData->m_wAddStrength;
	pCSave.AddDexterity = lpObj->m_PlayerData->m_wAddDexterity;
	pCSave.AddVitality = lpObj->m_PlayerData->m_wAddVitality;
	pCSave.AddEnergy = lpObj->m_PlayerData->m_wAddEnergy;
	pCSave.AddLeadership = lpObj->m_PlayerData->m_wAddLeadership;
	pCSave.GrandResets = lpObj->m_PlayerData->m_iGrandResets;
	pCSave.MonStat = lpObj->m_PlayerData->m_iMonStat;
	pCSave.Age = lpObj->m_PlayerData->m_iAge;
	pCSave.CJL = lpObj->m_PlayerData->m_iCJL;
	pCSave.StarterInventory = lpObj->m_PlayerData->m_btStarterInventory;
	pCSave.WingCoreType = lpObj->m_PlayerData->m_btWingCoreType;
	pCSave.WingCoreLevel = lpObj->m_PlayerData->m_btWingCoreLevel;
	pCSave.GiantMountType = lpObj->m_PlayerData->m_btGiantMountGrade;	// dump PlayerData+85269
	pCSave.GiantMountWear = lpObj->m_PlayerData->m_bGiantMountRide == true ? 1 : 0;	// dump PlayerData+85270
	pCSave.LastFreePotionUseTime = lpObj->m_PlayerData->m_i64LastFreePotionUseTime;

	if ( wsDataCli.DataSend((char*)&pCSave, sizeof(SDHP_DBCHAR_INFOSAVE)) == FALSE )
	{
		g_Log.AddC(TColor::Red,  "%s Character data save fail", lpObj->Name);
		return;
	}

	gObjItemTextSave(lpObj);
	gObjStatTextSave(lpObj);
	g_WingVoucherMng.GDReqSave(lpObj);	// dump 1406ADAC0
	g_KillCountMng.GDReqSave(lpObj);
	g_CancelItemSale.GDReqSaveSoldItemList(lpObj);
	gObjSavePetItemInfo(aIndex, 0);
	g_LuckyItemManager.GDReqLuckyItemInsert2nd(aIndex);
	// The dump also sends the chat block list here (sub_1403CB770 = GDReqChatBlockSave, C2 6E:01). Not reproduced: the list is
	// saved on every add / delete (CGReqChatBlock), and a save before DGAnsChatBlockLoad arrives would replace it with an empty one.
	g_GensSystem.GDReqSaveContributePoint(lpObj);
	g_GensSystem.DBSaveAbusingKillUserName(lpObj);
	g_PentagramSystem.DBREQ_SetPentagramJewel(aIndex, 0);
	g_PentagramSystem.DBREQ_SetPentagramJewel(aIndex, 1);
	GDReqSaveEventInvenItem(lpObj);
	g_CMuunSystem.GDReqSaveMuunInvenItem(lpObj);
	g_CMuunSystem.GDReqMuunConditionInfoSave(lpObj);
}



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Get Warehouse Info Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 0x08
 */
struct SDHP_GETWAREHOUSEDB
{
	PBMSG_HEAD h;	// C1:08
	char AccountID[11];	// 3
	short aIndex;	// E
};

void GDGetWarehouseList(int aIndex, char* AccountID)
{
	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	if ( strlen(AccountID) < 1 )
	{
		return;
	}

	if ( gObj[aIndex].m_bMapSvrMoveReq == true ) 
	{
		g_Log.Add("[GetWarehouseList] MapServerMove User. Can't Open WhareHouse. return!! [%s], IP [%s] ",
			AccountID, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	if ( gObj[aIndex].m_State == 32 )
	{
		g_Log.Add("[GetWarehouseList] MapServerMove User. Can't Open WhareHouse. return!! [%s], IP [%s] ",
			AccountID, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	if ( gObj[aIndex].m_bMapSvrMoveQuit == true )
	{
		g_Log.Add("[GetWarehouseList] MapServerMove User. Can't Open WhareHouse. return!! [%s], IP [%s] ",
			AccountID, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	SDHP_GETWAREHOUSEDB	pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x08;
	pMsg.h.size = sizeof(SDHP_GETWAREHOUSEDB);
	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, AccountID, sizeof(pMsg.AccountID));

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}




void DGGetWarehouseList(SDHP_GETWAREHOUSEDB_SAVE * lpMsg)
{
	char szId[11];
	int aIndex = 0;
	PMSG_TALKRESULT pResult;

	szId[MAX_ACCOUNT_LEN]=0;
	memcpy(szId, lpMsg->AccountID, sizeof(lpMsg->AccountID));
	aIndex = lpMsg->aIndex;

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	if ( gObj[aIndex].m_bMapSvrMoveReq == true ) 
	{
		g_Log.Add("[DGGetWarehouseList] MapServerMove User. Can't Open WhareHouse. return!! [%s], IP [%s] ",
			szId, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	if ( gObj[aIndex].m_State == 32 )
	{
		g_Log.Add("[DGGetWarehouseList] MapServerMove User. Can't Open WhareHouse. return!! [%s], IP [%s] ",
			szId, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	if ( gObj[aIndex].m_bMapSvrMoveQuit == true )
	{
		g_Log.Add("[DGGetWarehouseList] MapServerMove User. Can't Open WhareHouse. return!! [%s], IP [%s] ",
			szId, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	if ( !gObjIsAccontConnect(aIndex, szId))
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", szId, aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int itype;
	int _type;
	BYTE OptionData;
	CItem item;

	memset(gObj[aIndex].pWarehouseMap, (BYTE)-1, WAREHOUSE_SIZE);
	gObj[aIndex].WarehouseMoney = lpMsg->Money;
	gObj[aIndex].WarehousePW = lpMsg->pw;

	int count = 0;
	for ( int n=0;n<WAREHOUSE_SIZE;n++)
	{
		itype = lpMsg->dbItems[n*MAX_DBITEM_INFO];
		
		itype |= (lpMsg->dbItems[n*MAX_DBITEM_INFO+9] & 0xF0) << 5;
		itype |= DBI_GET_TYPE_BIT13(lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_OPTION380_DATA]);
		itype |= (lpMsg->dbItems[n*MAX_DBITEM_INFO+7] & 0x80) << 1;
		_type = itype;

		gObj[aIndex].pWarehouse[n].Clear();

		if ( lpMsg->dbItems[n*MAX_DBITEM_INFO] == (BYTE)-1 && (lpMsg->dbItems[n*MAX_DBITEM_INFO+9] & 0xF0) == 0xF0 && (lpMsg->dbItems[n*MAX_DBITEM_INFO+7] & 0x80) == 0x80)
		{
			itype = -1;
		}

		if ( IsItem(_type) == FALSE )
		{
			itype = -1;
		}

		if ( _type == ITEMGET(14,17) || _type == ITEMGET(14,18) )
		{
			if ( lpMsg->dbItems[n*MAX_DBITEM_INFO+2]== 0 )	// Level 0
			{
				_type = -1;	// #error maybe this is itype
			}
		}

		if ( _type == ITEMGET(14,19) )
		{
			if ( lpMsg->dbItems[n*MAX_DBITEM_INFO+2] == (BYTE)-1 )
			{
				itype = -1;
			}
		}

		if ( itype != -1 )
		{
			item.m_Level = DBI_GET_LEVEL(lpMsg->dbItems[n*MAX_DBITEM_INFO+1]);

			if ( _type != ITEMGET(14,11) )	// Box Of Luck
			{
				if ( item.m_Level > 15 )
				{
					item.m_Level = 0;
				}
			}

			OptionData = lpMsg->dbItems[n*MAX_DBITEM_INFO+1];
			item.m_Option1 = DBI_GET_SKILL(OptionData);
			item.m_Option2 = DBI_GET_LUCK(OptionData);
			item.m_Option3 = DBI_GET_OPTION(OptionData);
			item.m_Option3 |= DBI_GET_DINO_OPTION(lpMsg->dbItems[n*MAX_DBITEM_INFO+7]);
			item.m_Durability = lpMsg->dbItems[n*MAX_DBITEM_INFO+2];
			item.m_JewelOfHarmonyOption = lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_JOH_DATA];
			item.m_ItemOptionEx = DBI_GET_380OPTION(lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_OPTION380_DATA]);

			if ( item.m_ItemOptionEx != 0 )
			{
				item.m_Type = itype;
				if ( g_kItemSystemFor380.Is380Item(&item)== FALSE )
				{
					item.m_ItemOptionEx = 0;

					g_Log.Add("[380Item][%s][%s] Invalid 380 Item Option in Warehouse pos[%d]",
						lpObj->AccountID, lpObj->Name, n);
				}
			}

			BYTE SocketOption[5];
			BYTE SocketOptionIndex = 0xFF;
			int i = 0;
			memset(&SocketOption, 0xFF, 5);

			// dump: CItem::Convert gets the five socket bytes of every item and keeps them by item kind
			SocketOptionIndex = lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_JOH_DATA];

			for (i = 0; i < 5; i++)
			{
				SocketOption[i] = lpMsg->dbItems[((n*MAX_DBITEM_INFO) + DBI_SOCKET_1) + i];
			}
			
			item.m_PeriodItemOption = (lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_OPTION380_DATA] & 6) >> 1;

			item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, DBI_GET_NOPTION(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_NOPTION_DATA]), lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SOPTION_DATA], item.m_ItemOptionEx, SocketOption, SocketOptionIndex, item.m_PeriodItemOption, CURRENT_DB_VERSION);
			for (int iExt = 0; iExt < MAX_ITEM_EXTOPTION; iExt++)
			{
				item.m_ExtOption[iExt] = lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_EXTOPTION_1+iExt];
			}

			if ( _type == ITEMGET(14,7) ) // Siege Potion
			{

			}

			else if ( (_type >= ITEMGET(14,0) && _type <= ITEMGET(14,8)) || ( _type >= ITEMGET(14,35) && _type <= ITEMGET(14,40) ) )
			{
				if ( item.m_Durability == 0.0f )
				{
					item.m_Durability = 1.0f;
				}
			}
			else if ( _type != ITEMGET(13,10) && _type != ITEMGET(14,29) && _type != ITEMGET(14,21) && item.m_Level == 3 )
			{
				if ( item.m_Durability > item.m_BaseDurability )
				{
					item.m_Durability = item.m_BaseDurability;
				}
			}

			int iMaxOverlap = IsOverlapItem(item.m_Type);

			if (iMaxOverlap != 0)
			{
				if (item.m_Durability > iMaxOverlap)
				{
					item.m_Durability = iMaxOverlap;
				}
			}

			lpObj->pWarehouse[n].m_Option1 = item.m_Option1;
			lpObj->pWarehouse[n].m_Option2 = item.m_Option2;
			lpObj->pWarehouse[n].m_Option3 = item.m_Option3;
			lpObj->pWarehouse[n].m_JewelOfHarmonyOption = item.m_JewelOfHarmonyOption;
			lpObj->pWarehouse[n].m_ItemOptionEx = item.m_ItemOptionEx;

			DWORD hidword = MAKE_NUMBERDW(MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_SERIAL1], lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_SERIAL2]), MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_SERIAL3], lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_SERIAL4]));
			DWORD lodword = MAKE_NUMBERDW(MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_SERIAL5], lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_SERIAL6]), MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_SERIAL7], lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_SERIAL8]));
			item.m_Number = MAKEQWORD(hidword, lodword);

			gObjWarehouseInsertItemPos(lpObj->m_Index, item, n, -1);
			gObjWarehouseItemSet(lpObj->m_Index, n, 1);

			count++;
		}
	}

	pResult.h.c = 0xC3;
	pResult.h.headcode = S2C_NPC_TALK;
	pResult.h.size = sizeof(PMSG_TALKRESULT);
	pResult.result = 2;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);
	GSProtocol.GCUserWarehouseSend(&gObj[aIndex]);

	if ( bCanWarehouseLock == TRUE )
	{
		if ( gObj[aIndex].WarehousePW > 0 )
		{
			if ( gObj[aIndex].WarehouseLock == 0 )
			{
				GSProtocol.GCWarehouseStateSend(aIndex, 12);
			}
			else
			{
				GSProtocol.GCWarehouseStateSend(aIndex, 1);
			}
		}
		else
		{
			GSProtocol.GCWarehouseStateSend(aIndex, 0);
		}
	}

	lpObj->LoadWareHouseInfo = true;
	lpObj->m_PlayerData->m_ReqWarehouseOpen = false;
	gObjRequestPetItemInfo(lpObj->m_Index, 1);
	g_HarmonyOptionRenewal.GDReqLoad(lpObj->m_Index, 1);	// dump DGGetWarehouseList -> 1403CEBC0
	g_ItemRestriction.GDReqRestrictedItemList(lpObj->m_Index, ITEM_RESTRICTION_WAREHOUSE);	// dump DGGetWarehouseList -> 1403CFD00
	g_WingCoreSystem.CheckItemCores(aIndex, WINGCORE_POS_WAREHOUSE);	// dump 1404BBFA0
	g_WingCoreSystem.GCWingCoreInfo(aIndex);
	bool bCheck = false;
	Check_SameSerialItem(aIndex, 1, bCheck);
}

void GDGetWarehouseNoItem( SDHP_GETWAREHOUSEDB_RESULT * lpMsg)
{
	char szId[11];
	int aIndex = lpMsg->aIndex;
	PMSG_TALKRESULT pResult;

	szId[MAX_ACCOUNT_LEN] = 0;
	memcpy(szId, lpMsg->AccountID, sizeof(lpMsg->AccountID));

	if ( !gObjIsAccontConnect(aIndex, szId) )
	{
		g_Log.AddC(TColor::Red, "Error-L1 : Request to receive Warehouse information doesn't match the user [%s][%d]", szId, aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	
	if ( lpObj->m_IfState.type == 6 )
	{
		if ( lpObj->m_IfState.state == 0 )
		{
			gObjSetIfState(lpObj->m_Index, lpObj->m_IfState.use, 1, 6, __FUNCTION__);	// dump 1403B75AE
			pResult.h.c = 0xC3;
			pResult.h.headcode = S2C_NPC_TALK;
			pResult.h.size = sizeof(pResult);
			pResult.result = 2;

			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);
			g_Log.AddC(TColor::Red, "Warehouse item not found [%s]", lpObj->Name);

			PMSG_MONEY pMsg; // Season 4.5 fix

			PHeadSetB((LPBYTE)&pMsg, S2C_WAREHOUSE_MONEY, sizeof(pMsg));
			pMsg.Result = 1;
			pMsg.iMoney = lpObj->m_PlayerData->Money;
			pMsg.wMoney = lpObj->WarehouseMoney;

			IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}

	lpObj->LoadWareHouseInfo = true;
	lpObj->m_PlayerData->m_ReqWarehouseOpen = false;
	lpObj->m_btOpenWarehouse = TRUE;
	LuaPlugin_OnOpenWarehouse(aIndex);	// Plugins\LuaAPI (dump GDGetWarehouseNoItem)
}

void GDSetWarehouseList(int aIndex, BOOL bCloseWindow)
{
	SDHP_GETWAREHOUSEDB_SAVE pMsg;
	
	if ( gObj[aIndex].LoadWareHouseInfo == false )
	{
		g_Log.Add("[%s][%s] WareHouse Save Fail : Not Open",
			gObj[aIndex].AccountID, gObj[aIndex].Name);

		return;
	}

	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, sizeof(pMsg.AccountID));
	pMsg.aIndex = aIndex;
	pMsg.h.c = 0xC2;
	pMsg.h.headcode = 0x09;
	pMsg.h.sizeH = HIBYTE(sizeof(pMsg));
	pMsg.h.sizeL = LOBYTE(sizeof(pMsg));
	pMsg.Money = gObj[aIndex].WarehouseMoney;
	pMsg.pw = gObj[aIndex].WarehousePW;
	pMsg.WarehouseID = gObj[aIndex].WarehouseID;
	pMsg.CloseWindow = bCloseWindow;

	ItemByteConvert32(pMsg.dbItems, gObj[aIndex].pWarehouse, WAREHOUSE_SIZE);

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));

	gObj[aIndex].WarehouseSaveLock = TRUE;

	gObjSavePetItemInfo(aIndex, 1);
	g_HarmonyOptionRenewal.GDReqSave(aIndex, 1);	// dump GDSetWarehouseList -> 1403CF390
	gObjWarehouseTextSave(&gObj[aIndex]);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu DB Char Item Save Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC2
 *	HeadCode  : 0x11
 */
struct SDHP_DBCHAR_ITEMSAVE
{
	PWMSG_HEAD h;	// C2:11
	char Name[11];	// 4
	BYTE dbInventory[7648];	// F
};

void GDUserItemSave(LPOBJ lpObj)
{
	SDHP_DBCHAR_ITEMSAVE pMsg;

	pMsg.h.c = 0xC2;
	pMsg.h.headcode = 0x11;
	pMsg.h.sizeH = HIBYTE(sizeof(pMsg));
	pMsg.h.sizeL = LOBYTE(sizeof(pMsg));
	memcpy(pMsg.Name, lpObj->Name, sizeof(pMsg.Name));
	ItemByteConvert32(pMsg.dbInventory, lpObj->pInventory, DB_INVENTORY_SIZE);

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Warehouse Money Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 0x12
 */
struct SDHP_WAREHOUSEMONEY_SAVE
{
	PBMSG_HEAD h;	// C1:12
	char AccountID[11];	// 3
	short aIndex;	// E
	int Money;	// 10
};

void GDSetWarehouseMoney(int aIndex)
{
	SDHP_WAREHOUSEMONEY_SAVE pMsg;

	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, sizeof(pMsg.AccountID));
	pMsg.aIndex = aIndex;
	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x12;
	pMsg.h.size = sizeof(pMsg);
	pMsg.Money = gObj[aIndex].WarehouseMoney;

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

void GDGameServerInfoSave()
{
	return;		// GHere goes a MACRO
}



// Default values of the S22 item create request (dump 14009AB90)
static void ItemCreateInit(SDHP_ITEMCREATE & pMsg, BYTE PetItem)
{
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0x52, sizeof(pMsg));
	pMsg.lootindex = -1;
	memset(pMsg.SocketOption, 0xFF, sizeof(pMsg.SocketOption));
	memset(pMsg.OptSlot, 0xFF, sizeof(pMsg.OptSlot));
	pMsg.unk31 = 0xFF;
	memset(pMsg.btHarmonyType, 0xFF, sizeof(pMsg.btHarmonyType));	// no option (the dump _stITEMSERIAL_CREATE 14009AB90 leaves 0, which reads as option 0)
	pMsg.iDropID = -1;
	pMsg.PetItem = PetItem;
}

// S22 instance map numbers (InstanceSystem.xml ranges, dump 14043E250 / 14043E3A0): the instances of content type Type are numbered
// 5000 + 1000 * (Type - 1) + instance index, so a ground drop on an instance map never meets the destination codes 200..255 of
// ItemSerialCreateRecv (1403B80F0 tests the codes first, then drops on the map). The port keeps the instance maps in the BYTE map
// slots INSTANCE_MAP_BASE + index, which are those codes, so the request carries the S22 number and the answer turns it back
#define ITEMCREATE_INSTANCE_MAP_FIRST	5000
#define ITEMCREATE_INSTANCE_MAP_END	(ITEMCREATE_INSTANCE_MAP_FIRST + 1000 * (EN_INSTANCE_CONTENTS_TYPE_END - 1))

// dump 14043D390 (IsMapNumberInstanceArea) with the S22 numbers: from the first range start to the last range start + 1000
static bool ItemCreateIsInstanceArea(int iMapNumber)
{
	return iMapNumber >= ITEMCREATE_INSTANCE_MAP_FIRST && iMapNumber < ITEMCREATE_INSTANCE_MAP_END;
}

// the map number of a ground drop for the item create request: the map itself (the dump writes the WORD obj+222), an instance map
// of the instance server as its S22 number. An instance slot without contents type is numbered in the first range
WORD GetItemCreateMapNumber(int iMapNumber)
{
	if (IS_INSTANCE_MAP(iMapNumber) == false || g_ConfigRead.server.GetServerType() != SERVER_INSTANCE)
	{
		return (WORD)iMapNumber;
	}

	int nInstanceIdx = iMapNumber - INSTANCE_MAP_BASE;
	int nContentsType = EN_INSTANCE_CONTENTS_TYPE_LABYRINTH;
	InstanceObject * lpInstance = (g_InstanceSystemMgr != NULL) ? g_InstanceSystemMgr->GetInstanceObject(nInstanceIdx) : NULL;

	if (lpInstance != NULL && lpInstance->GetContentsType() > EN_INSTANCE_CONTENTS_TYPE_NONE && lpInstance->GetContentsType() < EN_INSTANCE_CONTENTS_TYPE_END)
	{
		nContentsType = lpInstance->GetContentsType();
	}

	return (WORD)(ITEMCREATE_INSTANCE_MAP_FIRST + 1000 * (nContentsType - 1) + nInstanceIdx);
}

// dump 1403B83DB (235 inventory insert), 1403C06B3 (205 enchant mix), 1403C2AB7 (255 chaos mix): the created item takes the 364 bytes of the
// answer at +0x44, the extended options and their count (the request of MasteryItemMix OptKeepType 64 carries them)
static void ItemCreateRecvSetExtOption(CItem & Item, SDHP_ITEMCREATERECV * lpMsg)
{
	static_assert(sizeof(Item.m_ExtendedOption) == sizeof(lpMsg->ExtData), "ExtData is CItem::m_ExtendedOption");
	memcpy(Item.m_ExtendedOption, lpMsg->ExtData, sizeof(Item.m_ExtendedOption));
	Item.m_btExtendedOptionCount = lpMsg->btExtOptionCount;
}

// dump 14050AC30 (the MapC getter of the drop in 1403B80F0): a map above 199 is an instance only on the instance server and inside
// the instance ranges (14043D390), resolved to the instance number - range start (14043E3A0); any other number logs and gets the
// spare MapClass, so the item is lost. Port: the map slot of the instance, -1 (nothing dropped) for what the dump loses
static int ItemCreateRecvMapNumber(int iMapNumber)
{
	if (iMapNumber >= 0 && iMapNumber < MAX_NUMBER_MAP)
	{
		return iMapNumber;
	}

	if (iMapNumber < 0 || g_ConfigRead.server.GetServerType() != SERVER_INSTANCE)
	{
		g_Log.Add("error-L1, FATAL : In referencing Map Class - map number is invalid = %d", iMapNumber);
		return -1;
	}

	if (ItemCreateIsInstanceArea(iMapNumber) == false)
	{
		g_Log.Add("[ERROR-L1][FATAL] : In referencing Instance Map Class.(MapNum:%d)", iMapNumber);
		return -1;
	}

	int nInstanceIdx = (iMapNumber - ITEMCREATE_INSTANCE_MAP_FIRST) % 1000;

	if (nInstanceIdx >= MAX_INSTANCE_MAP)	// port guard: the port has MAX_INSTANCE_MAP instance slots
	{
		g_Log.Add("[ERROR-L1][FATAL] : In referencing Instance Map Class.(MapNum:%d)(Find RetVal = %d)", iMapNumber, EN_INSTANCE_ERROR_NOT_FOUND_INSTANCE_SYSTEM_INFO);
		return -1;
	}

	return INSTANCE_MAP_BASE + nInstanceIdx;
}

// the callers still give the chaos box destinations 255 / 254 as -1 / -2 (a BYTE parameter in 9.5), which reach the WORD as 0xFFFF /
// 0xFFFE: the low byte is the code (no map or S22 instance number is that high)
static WORD ItemCreateDestination(WORD MapNumber)
{
	return (MapNumber >= 0xFF00) ? (MapNumber & 0xFF) : MapNumber;
}

// MapNumber [235:Mu_2nd_Aniv], [236:CashShop]
void ItemCreate(int aIndex, WORD MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption, BYTE SetOption, time_t lDuration, BYTE *SocketOption, BYTE MainAttribute)
{
	ItemCreateEx(aIndex, MapNumber, x, y, type, level, dur, Op1, Op2, Op3, LootIndex, NewOption, SetOption, lDuration, SocketOption, MainAttribute, NULL);
}

// dump 1403B7980: the map number of the request is a WORD (_stITEMSERIAL_CREATE +0 -> SDHP_ITEMCREATE +8)
void ItemCreateEx(int aIndex, WORD MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption, BYTE SetOption, time_t lDuration, BYTE *SocketOption, BYTE MainAttribute, BYTE *OptSlot, int iDropID,
	BYTE ItemOptionEx, BYTE * HarmonyType, WORD * HarmonyValue, CItem * lpExtOptionItem)
{
	SDHP_ITEMCREATE  pMsg;
	ItemCreateInit(pMsg, 0);
	MapNumber = ItemCreateDestination(MapNumber);
	pMsg.ItemOptionEx = ItemOptionEx;

	if (HarmonyType != NULL && HarmonyValue != NULL)
	{
		memcpy(pMsg.btHarmonyType, HarmonyType, sizeof(pMsg.btHarmonyType));
		memcpy(pMsg.wHarmonyValue, HarmonyValue, sizeof(pMsg.wHarmonyValue));
	}

	pMsg.MapNumber = MapNumber;
	pMsg.x = x;
	pMsg.y = y;
	pMsg.Type = type;
	pMsg.Level = level;

	if (IsItem(type) == 0)	// dump 1403B79B0
	{
		g_Log.AddC(TColor::Red, "[ItemSerialCreateSend][Error] Unknown Item Type: %d", type);
		return;
	}

	if (dur == 0 )
	{
		// dump 1403B7B84: the excellent flag of the durability. Socket items count it only for 20,39..42 (1406BE1D0); the pentagram,
		// errtel, Muun, evolution stone, kind B 79, core wing and wing core items by their excellent options (NewOption & 0x7F);
		// the other items also when one of the first three option slots is set (grade / earring / special options)
		int iExcellent = ((NewOption & 0x7F) != 0) ? 1 : 0;

		if (g_SocketOptionSystem.IsEnableSocketItem(type) == true)
		{
			if (type < ITEMGET(20, 39) || type > ITEMGET(20, 42))
			{
				iExcellent = 0;
			}
		}
		else if (g_PentagramSystem.IsKindPentagram(type) == false && g_PentagramSystem.IsErrtel(type) == false && g_CMuunSystem.IsMuunItem(type) == false &&
			g_CMuunSystem.IsStoneofEvolution(type) == false && GetItemKindB(type) != 79 && g_WingCoreSystem.IsCoreWing(type) == false &&
			g_WingCoreSystem.IsWingCoreItem(type) == false && SocketOption != NULL &&
			(SocketOption[0] != 0xFF || SocketOption[1] != 0xFF || SocketOption[2] != 0xFF))
		{
			iExcellent = 1;
		}

		dur = ItemGetDurability(type, level, iExcellent, SetOption);
	}

	pMsg.Dur = dur;
	pMsg.iDropID = iDropID;

	if (OptSlot != NULL)
	{
		memcpy(pMsg.OptSlot, OptSlot, sizeof(pMsg.OptSlot));
	}

	// dump 1403614AA (CMixSystem::MasteryItemMix copy): the 360 bytes of extended options and their count, only when there are any
	if (lpExtOptionItem != NULL && lpExtOptionItem->m_btExtendedOptionCount > 0)
	{
		static_assert(sizeof(lpExtOptionItem->m_ExtendedOption) == sizeof(pMsg.ExtData), "ExtData is CItem::m_ExtendedOption");
		memcpy(pMsg.ExtData, lpExtOptionItem->m_ExtendedOption, sizeof(pMsg.ExtData));
		pMsg.btExtOptionCount = lpExtOptionItem->m_btExtendedOptionCount;
	}

	if (CCollectItemCount::IsCollectItem(type) == true)	// dump 1403B7980: the durability is the count of the Horn Crystal
	{
		pMsg.OptSlot[1] = HIBYTE(dur);
		pMsg.OptSlot[2] = LOBYTE(dur);
		pMsg.Dur = 0;
	}

	pMsg.Op1 = Op1;
	pMsg.Op2 = Op2;
	pMsg.Op3 = Op3;
	pMsg.NewOption = NewOption;
	pMsg.aIndex = aIndex;
	pMsg.lootindex = LootIndex;
	pMsg.SetOption = SetOption;
	pMsg.lDuration = lDuration;

	if (g_PentagramSystem.IsErrtel(type) == true || g_PentagramSystem.IsMithril(type) == true || g_WingCoreSystem.IsWingCoreItem(type) == true)	// dump 1403B7C97 / 1403B7CB4: never period items
	{
		pMsg.lDuration = 0;
	}

	// dump 14009AB90 / 1403B7980: without sockets the request keeps the 0xFF of ItemCreateInit (no socket). The 9.5 port sent 0,
	// which ItemSerialCreateRecv took as options for the errtels and wing cores and as excellent for the durability (1403BE459)
	if (SocketOption)
	{
		for (int i = 0; i < MAX_SOCKET_OPTION; i++)
		{
			pMsg.SocketOption[i] = SocketOption[i];
		}
	}

	pMsg.MainAttribute = MainAttribute;

	// a new 4th wing has no elemental option yet: main level 0xFF, additional option in socket 4 0xFF (PentagramMixSystem.h)
	if (ItemAttribute[type].ItemKindB == ITEM_KIND_B_WING_2_5)
	{
		pMsg.MainAttribute = 0xFF;
		pMsg.SocketOption[4] = 0xFF;
	}

	// dump 1402A29B0: a new artifact without options (0xFE) rolls them by OptionSelect
	if (g_ArtifactSystem.IsArtifactItem(type) == true && (SocketOption == NULL || SocketOption[0] == 0xFE))
	{
		g_ArtifactSystem.RollItemOption(type, pMsg.SocketOption, pMsg.MainAttribute);
	}

	if (LootIndex != -1 && gObj[LootIndex].Type == OBJ_USER)
	{
		if (g_ConfigRead.data.common.joinmuDropItemUnderCharacter[gObj[LootIndex].Class] == true)
		{
			pMsg.x = gObj[LootIndex].X;
			pMsg.y = gObj[LootIndex].Y;
		}
	}

	if ( ObjectMaxRange(aIndex) != FALSE  && gObj[aIndex].Type != OBJ_USER )
	{
		BYTE NewOption[MAX_EXOPTION_SIZE];

		for ( int i=0;i<MAX_EXOPTION_SIZE;i++)
		{
			NewOption[i] = 0;
		}

		if ( (pMsg.NewOption & 0x20) != 0 )
		{
			NewOption[0] = TRUE;
		}
		if ( (pMsg.NewOption & 0x10) != 0 )
		{
			NewOption[1] = TRUE;
		}

		if ( (pMsg.NewOption & 0x8) != 0 )
		{
			NewOption[2] = TRUE;
		}
		if ( (pMsg.NewOption & 0x4) != 0 )
		{
			NewOption[3] = TRUE;
		}

		if ( (pMsg.NewOption & 0x2) != 0 )
		{
			NewOption[4] = TRUE;
		}
		if ( (pMsg.NewOption & 0x1) != 0 )
		{
			NewOption[5] = TRUE;
		}

		g_Log.Add("Item Create Request [%s] [%d][%d][%d] : [%s][%d][%d][%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set:[%d] MainAttr:[%d] Expire:[%I64d]",
			gObj[aIndex].Name, MapNumber, pMsg.x, pMsg.y, ItemAttribute[pMsg.Type].Name,
			pMsg.Level, pMsg.Op1,pMsg.Op2, pMsg.Op3, NewOption[0], NewOption[1], NewOption[2],
			NewOption[3], NewOption[4],	NewOption[5], NewOption[6], pMsg.SetOption, pMsg.MainAttribute, pMsg.lDuration);
	}

	wsDataCli.DataSend( (char*)&pMsg, sizeof(pMsg));
}

void PetItemSerialCreateSend(int aIndex, WORD MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption, BYTE SetOption)
{
	SDHP_ITEMCREATE  pMsg;
	ItemCreateInit(pMsg, 1);
	pMsg.MapNumber = ItemCreateDestination(MapNumber);
	pMsg.x = x;
	pMsg.y = y;
	pMsg.Type = type;
	pMsg.Level = level;

	if (dur == 0 )
	{
		dur = ItemGetDurability(type, level, NewOption, SetOption);
	}

	pMsg.Dur = dur;
	pMsg.Op1 = Op1;
	pMsg.Op2 = Op2;
	pMsg.Op3 = Op3;
	pMsg.NewOption = NewOption;
	pMsg.aIndex = aIndex;
	pMsg.lootindex = LootIndex;
	pMsg.SetOption = SetOption;
	pMsg.lDuration = 0;
	pMsg.MainAttribute = 0;

	wsDataCli.DataSend( (char*)&pMsg, sizeof(pMsg));
}

// Local integration helper (no dump function of its own): the ITEMCREATE_INVENTORY_POS (210) request whose answer is ported at dump
// 1403BE892. Its only sender in the dump is the virtualized position check of the event inventory split (CGOverlapItemSplitRequest,
// dump 14061CEE0): the item create of 14009AB90 defaults with the destination 210 and the free position in +0x31
void ItemCreateInventoryPos(int aIndex, int type, BYTE level, BYTE dur, BYTE btPos)
{
	SDHP_ITEMCREATE pMsg;
	ItemCreateInit(pMsg, 0);

	pMsg.aIndex = aIndex;
	pMsg.MapNumber = ITEMCREATE_INVENTORY_POS;
	pMsg.Type = type;
	pMsg.Level = level;
	pMsg.Dur = dur;
	pMsg.lootindex = aIndex;
	pMsg.unk31 = btPos;

	wsDataCli.DataSend((char*)&pMsg, sizeof(pMsg));
}

static int ItemCreateRecvExcellent(int iType, BYTE NewOption, const BYTE * SocketOption);

// dump ItemSerialCreateRecv 211 (1403BE0F4): an item of a mass (LQ) chaos mix(CMixSystem::MassMixItemCreate, dump 140360570) into the
// chaos box; the loot index is the step: the first (1) or only (4) item clears the box, the last (3) or only one commits the inventory
// and releases ChaosLock (the mix released it already). No GJSetCharacterInfo, unlike the single mix answer 255
static void MassMixItemCreateRecv(SDHP_ITEMCREATERECV * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (gObjIsConnectedGP(aIndex) == FALSE)
	{
		g_Log.AddC(TColor::Red, "error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.type != 7)
	{
		g_Log.Add("error-L2: ChaosBox not used.");
		return;
	}

	int iStep = lpMsg->lootindex;

	PMSG_CHAOSMIXRESULT pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = S2C_CHAOS_MIX_RESULT;
	pMsg.h.size = sizeof(PMSG_CHAOSMIXRESULT);
	pMsg.Result = CB_SUCCESS;
	pMsg.Pos = 0;

	CItem NewItem;

	NewItem.m_Type = lpMsg->Type;
	NewItem.m_Level = lpMsg->Level;

	// dump 1403BE1DC: the sockets and the main attribute of the item. A socket item gets its empty slots (0xFE) with no main attribute; a
	// KindB 76 item (1403BE25E) the sockets of the request (none: 0xFF) with no main attribute; an artifact (1403BE2DE) the sockets and main
	// attribute of the request (its OptionSelect roll); a core wing (1403BE2F8) the sockets of the request as they are with no main
	// attribute; any other item the sockets of the request (none: 0xFF) and main attribute 0
	BYTE SocketOption[5];
	BYTE SocketBonusOption = 0xFF;
	bool bNoSocket = true;

	for (int i = 0; i < 5; i++)
	{
		if (lpMsg->SocketOption[i] != 0)
		{
			bNoSocket = false;
		}
	}

	if (g_SocketOptionSystem.IsEnableSocketItem(&NewItem) == true)
	{
		int iSlotCount = g_SocketOptionSystem.GetMakeSocketSlotCount(lpMsg->Type);

		for (int i = 0; i < 5; i++)
		{
			SocketOption[i] = (i < iSlotCount) ? 0xFE : 0xFF;
		}
	}
	else if (GetItemKindB(lpMsg->Type) == 76)
	{
		if (bNoSocket == true)
		{
			memset(SocketOption, 0xFF, sizeof(SocketOption));
		}
		else
		{
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
		}
	}
	else if (g_ArtifactSystem.IsArtifactItem(lpMsg->Type) == true)
	{
		memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
		SocketBonusOption = lpMsg->MainAttribute;
	}
	else if (g_WingCoreSystem.IsCoreWing(lpMsg->Type) == true)
	{
		memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
	}
	else
	{
		if (bNoSocket == true)
		{
			memset(SocketOption, 0xFF, sizeof(SocketOption));
		}
		else
		{
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
		}

		SocketBonusOption = 0;
	}

	// dump 1403BE373..1403BE459: the durability of the kind, excellent by these sockets (ItemCreateRecvExcellent); Fenrir (13,37), Spirit
	// Stones (12,99 / 12,404..406), Lapidary Stone (13,510) and Siege Potion (14,7) keep the durability (stack count) of the request
	NewItem.m_Durability = ItemGetDurability(lpMsg->Type, lpMsg->Level, ItemCreateRecvExcellent(lpMsg->Type, lpMsg->NewOption, SocketOption), lpMsg->SetOption);

	if (lpMsg->Type == ITEMGET(13,37) || lpMsg->Type == ITEMGET(12,99) || (lpMsg->Type >= ITEMGET(12,404) && lpMsg->Type <= ITEMGET(12,406)) ||
		lpMsg->Type == ITEMGET(13,510) || lpMsg->Type == ITEMGET(14,7))
	{
		NewItem.m_Durability = lpMsg->Dur;
	}

	NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, SocketOption, SocketBonusOption, 0, CURRENT_DB_VERSION);
	memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));	// the dump's Convert takes OptSlot (1403BE4FD)
	ItemByteConvert(pMsg.ItemInfo, NewItem);
	NewItem.m_Number = lpMsg->m_Number;

	if (iStep == MASS_MIX_CREATE_FIRST || iStep == MASS_MIX_CREATE_ONLY)
	{
		g_MixSystem.ChaosBoxInit(lpObj);
	}

	BYTE btPos = gObjChaosBoxInsertItemTemp(lpObj, &NewItem);

	if (btPos == 0xFF)
	{
		pMsg.Result = CB_ERROR;
		g_Log.Add("[LQMix] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]", ITEM_GET_TYPE(NewItem.m_Type), ITEM_GET_INDEX(NewItem.m_Type),
			lpObj->AccountID, lpObj->Name);

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	gObjChaosBoxInsertItemPos(aIndex, NewItem, btPos, -1);
	gObjChaosItemSet(aIndex, btPos, 1);

	BYTE ExOption[MAX_EXOPTION_SIZE];
	ItemIsBufExOption(ExOption, &NewItem);

	g_Log.Add("[%s][%s] LQMix Item Create Item:%s [%I64d][%d] [%d][%d][%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d]",
		lpObj->AccountID, lpObj->Name, NewItem.GetName(), lpMsg->m_Number, lpMsg->Dur, NewItem.m_Level,
		NewItem.m_Option1, NewItem.m_Option2, NewItem.m_Option3, ExOption[0], ExOption[1],
		ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10], lpMsg->SetOption);

	pMsg.Pos = btPos;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	if (iStep == MASS_MIX_CREATE_LAST || iStep == MASS_MIX_CREATE_ONLY)
	{
		gObjInventoryCommit(aIndex);
		lpObj->ChaosLock = FALSE;
	}
}

// dump 1406BE960: the pet kind of a new item, 1 dark horse / (20,247), 0 the other pets, -1 not a pet
int ChaosMixGetPetItemType(int iType)
{
	if (iType == ITEMGET(13,4) || iType == ITEMGET(20,247))
	{
		return 1;
	}

	if (iType == ITEMGET(13,5) || iType == ITEMGET(20,248) || iType == ITEMGET(20,249) || iType == ITEMGET(20,250) || iType == ITEMGET(20,256))
	{
		return 0;
	}

	return -1;
}

// dump 1403B86ED (234) / 1403B9EF5 (228) / 1403BE373 (211) / 1403C307A (255): the excellent flag of the durability. A socket item counts
// only as a socket necklace (20,39..42, 1406BE1D0) with an excellent option; another item counts its excellent option, or one of its first
// three socket bytes set when it is not a pentagram, errtel, Muun, evolution stone, KindB 79 item, core wing or wing core
static int ItemCreateRecvExcellent(int iType, BYTE NewOption, const BYTE * SocketOption)
{
	if (g_SocketOptionSystem.IsEnableSocketItem(iType) == true)
	{
		if (iType < ITEMGET(20,39) || iType > ITEMGET(20,42))
		{
			return 0;
		}
	}
	else if (g_PentagramSystem.IsKindPentagram(iType) == false && g_PentagramSystem.IsErrtel(iType) == false && g_CMuunSystem.IsMuunItem(iType) == false &&
		g_CMuunSystem.IsStoneofEvolution(iType) == false && GetItemKindB(iType) != 79 && g_WingCoreSystem.IsCoreWing(iType) == false &&
		g_WingCoreSystem.IsWingCoreItem(iType) == false)
	{
		for (int i = 0; i < 3; i++)
		{
			if (SocketOption[i] != 0xFF)
			{
				return 1;
			}
		}
	}

	return ((NewOption & 0x7F) != 0) ? 1 : 0;
}

// dump 1403BA4E6 (227) / 1403C27A5 (map drop): the 11 excellent flags of the drop logs, the six option bits and, for an item that is not a
// socket item, pentagram, errtel, Muun, evolution stone, KindB 79 item, core wing or wing core, the options 6..10 in its first three socket bytes
static void ItemCreateRecvLogExOption(BYTE * ExOption, SDHP_ITEMCREATERECV * lpMsg)
{
	memset(ExOption, 0, MAX_EXOPTION_SIZE);

	ExOption[0] = ((lpMsg->NewOption & 0x20) != 0) ? TRUE : FALSE;
	ExOption[1] = ((lpMsg->NewOption & 0x10) != 0) ? TRUE : FALSE;
	ExOption[2] = ((lpMsg->NewOption & 0x08) != 0) ? TRUE : FALSE;
	ExOption[3] = ((lpMsg->NewOption & 0x04) != 0) ? TRUE : FALSE;
	ExOption[4] = ((lpMsg->NewOption & 0x02) != 0) ? TRUE : FALSE;
	ExOption[5] = ((lpMsg->NewOption & 0x01) != 0) ? TRUE : FALSE;

	if (g_SocketOptionSystem.IsEnableSocketItem(lpMsg->Type) == true || g_PentagramSystem.IsKindPentagram(lpMsg->Type) == true ||
		g_PentagramSystem.IsErrtel(lpMsg->Type) == true || g_CMuunSystem.IsMuunItem(lpMsg->Type) == true || g_CMuunSystem.IsStoneofEvolution(lpMsg->Type) == true ||
		GetItemKindB(lpMsg->Type) == 79 || g_WingCoreSystem.IsCoreWing(lpMsg->Type) == true || g_WingCoreSystem.IsWingCoreItem(lpMsg->Type) == true)
	{
		return;
	}

	for (int i = 0; i < 3; i++)
	{
		if (lpMsg->SocketOption[i] >= 6 && lpMsg->SocketOption[i] <= 10)
		{
			ExOption[lpMsg->SocketOption[i]] = TRUE;
		}
	}
}

// the result log of the mix destinations (dump 1403BEEEF 209, 1403BF43C 208, 1403BF98C 207, 1403C0A4F 205, 1403BCE30 216, 1403B9C28 230):
// szHead is the "[account][name][system]" head of each one; the harmony option as strengthen option (1404EC7B0) and level (1404EC7C0), the
// socket slots by GetSocketSlot (1404E6AC0)
static void ItemCreateRecvMixResultLog(const char * szHead, CItem & Item)
{
	BYTE ExOption[MAX_EXOPTION_SIZE];
	ItemIsBufExOption(ExOption, &Item);

	g_Log.Add("%s Mix Result Item:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]",
		szHead, Item.GetName(), Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_Number, (int)Item.m_Durability,
		ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10],
		Item.m_SetOption, Item.m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemStrengthenOption(&Item), g_kJewelOfHarmonySystem.GetItemOptionLevel(&Item),
		g_SocketOptionSystem.GetSocketSlot(&Item, 0), g_SocketOptionSystem.GetSocketSlot(&Item, 1), g_SocketOptionSystem.GetSocketSlot(&Item, 2),
		g_SocketOptionSystem.GetSocketSlot(&Item, 3), g_SocketOptionSystem.GetSocketSlot(&Item, 4), Item.m_BonusSocketOption);
}

// the out / extract logs (dump 1403B96E7 231, 1403C10F5 203, 1403BBFE5 219): the item, its 11 excellent flags, harmony option and raw sockets
static void ItemCreateRecvOutLog(const char * szTag, LPOBJ lpObj, CItem & Item, bool bMainAttribute)
{
	BYTE ExOption[MAX_EXOPTION_SIZE];
	ItemIsBufExOption(ExOption, &Item);

	if (bMainAttribute == true)
	{
		g_Log.Add("[%s] User:%s(%s) Item:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d] 380:[%d] HO:[%d,%d] Socket[%d,%d,%d,%d,%d], MainAttribute[%d]",
			szTag, lpObj->AccountID, lpObj->Name, Item.GetName(), Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_Number, (int)Item.m_Durability,
			ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10],
			Item.m_SetOption, Item.m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemStrengthenOption(&Item), g_kJewelOfHarmonySystem.GetItemOptionLevel(&Item),
			Item.m_SocketOption[0], Item.m_SocketOption[1], Item.m_SocketOption[2], Item.m_SocketOption[3], Item.m_SocketOption[4], Item.m_BonusSocketOption & 0x0F);
	}
	else
	{
		g_Log.Add("[%s] User:%s(%s) Item:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d] 380:[%d] HO:[%d,%d] Socket[%d,%d,%d,%d,%d]",
			szTag, lpObj->AccountID, lpObj->Name, Item.GetName(), Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_Number, (int)Item.m_Durability,
			ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10],
			Item.m_SetOption, Item.m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemStrengthenOption(&Item), g_kJewelOfHarmonySystem.GetItemOptionLevel(&Item),
			Item.m_SocketOption[0], Item.m_SocketOption[1], Item.m_SocketOption[2], Item.m_SocketOption[3], Item.m_SocketOption[4]);
	}
}

// the reward result log of the MuRummy destinations (dump 1403BADE8 225, 1403BD353 215, 1403BBC1C 220): szItem names the kind of reward
static void ItemCreateRecvMuRummyRewardLog(LPOBJ lpObj, CMuRummyInfo * pCMuRummyInfo, const char * szItem, CItem & Item)
{
	BYTE ExOption[MAX_EXOPTION_SIZE];
	ItemIsBufExOption(ExOption, &Item);

	g_Log.Add("[%s][%s][Mu Rummy] Event Reward Result [Point : %d, %s:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]",
		lpObj->AccountID, lpObj->Name, pCMuRummyInfo->GetScore(), szItem, Item.GetName(), Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_Number,
		(int)Item.m_Durability, ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9],
		ExOption[10]);
}

void ItemSerialCreateRecv(SDHP_ITEMCREATERECV * lpMsg)
{
	if (ObjectMaxRange(lpMsg->aIndex) == false)	// dump 1403B8129
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];
	int mapnumber = lpMsg->MapNumber;
	int aIndex = lpMsg->aIndex;
	int lootindex = lpMsg->lootindex;

	// dump ItemSerialCreateRecv 0xC9 (1403C1800) / 0xCA (1403C1247): ability card to the card storage, for a user past the connection state
	// (Connected > 1, not only a playing one)
	if (mapnumber == ITEMCREATE_ABILITY_CARD || mapnumber == ITEMCREATE_ABILITY_CARD_MIX)
	{
		if (lpObj->Connected <= PLAYER_CONNECTED)
		{
			return;
		}

		CItem NewItem;

		NewItem.m_Level = lpMsg->Level;
		NewItem.m_Durability = lpMsg->Dur;
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		NewItem.m_Number = lpMsg->m_Number;
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));	// the dump's Convert takes OptSlot (1403C18D9 / 1403C131A)
		g_AbilityCard.ItemCreateRecv(aIndex, mapnumber, NewItem);
		return;
	}

	// dump ItemSerialCreateRecv 207 (1403BF632) / 208 (1403BF0E5): mastery errtel / pentagram refine result to the inventory, answer C5:31 /
	// C5:32. No connection check. A failed insert releases ChaosLock and the pentagram mix lock and answers 0; an inserted item answers 1
	// before the item one send, releases the pentagram mix lock and logs the item
	if (mapnumber == ITEMCREATE_ERRTEL_MASTERY || mapnumber == ITEMCREATE_PENTAGRAM_MASTERY)
	{
		const char * szTag = (mapnumber == ITEMCREATE_ERRTEL_MASTERY) ? "ErrtelMastery" : "PentagramMastery";
		CItem NewItem;
		PMSG_RESULT pResult;

		NewItem.m_Level = lpMsg->Level;
		NewItem.m_Durability = lpMsg->Dur;
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		NewItem.m_Number = lpMsg->m_Number;
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));

		PHeadSubSetB((LPBYTE)&pResult, S2C_PENTAGRAM, (mapnumber == ITEMCREATE_ERRTEL_MASTERY) ? 0x31 : 0x32, sizeof(pResult));
		pResult.result = 0;

		BYTE btPos = gObjInventoryInsertItem(aIndex, NewItem);

		if (btPos == 0xFF)
		{
			g_Log.Add("[%s] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]", szTag, lpMsg->Type >> 9, lpMsg->Type & 0x1FF, lpObj->AccountID, lpObj->Name);
			lpObj->ChaosLock = FALSE;	// dump 1403BF2A9 / 1403BF7F9
			lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
			return;
		}

		pResult.result = 1;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
		g_Log.Add("[%s][%s][%s] Mix Result Item Insert Inventory - Serial : %I64d", lpObj->AccountID, lpObj->Name, szTag, NewItem.m_Number);
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;

		char szHead[128];
		sprintf(szHead, "[%s][%s][%s]", lpObj->AccountID, lpObj->Name, szTag);
		ItemCreateRecvMixResultLog(szHead, NewItem);
		return;
	}

	// dump 1403C0E60 (203): the wing core taken out of a core wing (CWingCoreSystem::CGReqCoreOut, dump 1404BA170) to the inventory. No
	// connection check; a failed insert answers the jewel in / out result 0 (1403C0FDA), an inserted item is sent and logged
	if (mapnumber == ITEMCREATE_WING_CORE_OUT)
	{
		CItem NewItem;

		NewItem.m_Level = lpMsg->Level;
		NewItem.m_Durability = lpMsg->Dur;
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		NewItem.m_Number = lpMsg->m_Number;
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));

		BYTE btPos = gObjInventoryInsertItem(aIndex, NewItem);

		if (btPos == 0xFF)
		{
			GSProtocol.GCAnsPentagramJewelInOut(aIndex, 0);
			g_Log.Add("[Make WingCore Item] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]", lpMsg->Type >> 9, lpMsg->Type & 0x1FF,
				lpObj->AccountID, lpObj->Name);
			return;
		}

		GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
		ItemCreateRecvOutLog("WingCore Out Success", lpObj, NewItem, true);
		return;
	}

	// dump 1403C0C45 (204): a bundle / ItemBank item (CGBundleItemInventory 14061E4C0, CItemBankMng::CGReqWithdrawItem 1400AB5A0) to the
	// inventory; an inserted item gets its period info (1403C0E35), its one send and the answer E8:02 with its position; a failed insert
	// only logs
	if (mapnumber == ITEMCREATE_ITEM_BANK)
	{
		if (lpObj->Connected <= PLAYER_CONNECTED)
		{
			return;
		}

		CItem NewItem;

		NewItem.m_Level = lpMsg->Level;
		NewItem.m_Durability = lpMsg->Dur;
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		NewItem.m_Number = lpMsg->m_Number;
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));

		PMSG_ANS_ITEMCREATE_BUNDLE pMsg;

		PHeadSubSetB((LPBYTE)&pMsg, 0xE8, 0x02, sizeof(pMsg));
		pMsg.btPos = 0;

		BYTE btPos = gObjInventoryInsertItem(aIndex, NewItem);

		if (btPos == 0xFF)
		{
			g_Log.Add("[Bundle Item] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]", lpMsg->Type >> 9, lpMsg->Type & 0x1FF,
				lpObj->AccountID, lpObj->Name);
			return;
		}

		pMsg.btPos = btPos;

		if (lpMsg->lDuration > 0)
		{
			g_PeriodItemEx.SetPeriodItemInfo(lpObj, lpMsg->Type, lpMsg->m_Number, lpMsg->lDuration);
		}

		GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	// dump 1403C067E (205): an EnchantItemMix result with its extended options to the inventory; answer E8:01 (0 inserted, 1 failed), ChaosLock
	// released and the result logged either way
	if (mapnumber == ITEMCREATE_ENCHANT_MIX)
	{
		if (lpObj->Connected <= PLAYER_CONNECTED)
		{
			return;
		}

		CItem NewItem;

		NewItem.m_Level = lpMsg->Level;
		NewItem.m_Durability = lpMsg->Dur;
		NewItem.m_Number = lpMsg->m_Number;
		ItemCreateRecvSetExtOption(NewItem, lpMsg);
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));

		BYTE btPos = gObjInventoryInsertItem(aIndex, NewItem);

		if (btPos == 0xFF)
		{
			g_Log.Add("[EnchantItemMix] [%s][%s] Mix Result Insert Item Fail - Serial : %I64d", lpObj->AccountID, lpObj->Name, NewItem.m_Number);
		}
		else
		{
			GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
			g_Log.Add("[EnchantItemMix] [%s][%s] Mix Result Item Insert Success - Serial : %I64d", lpObj->AccountID, lpObj->Name, NewItem.m_Number);
		}

		g_EnchantItemMix.GCSendResult(aIndex, (btPos == 0xFF) ? ENCHANT_MIX_FAIL : ENCHANT_MIX_SUCCESS);
		lpObj->ChaosLock = FALSE;

		char szHead[128];
		sprintf(szHead, "[EnchantItemMix] [%s][%s]", lpObj->AccountID, lpObj->Name);
		ItemCreateRecvMixResultLog(szHead, NewItem);
		return;
	}

	if (mapnumber == ITEMCREATE_STARTER_INVENTORY)	// dump ItemSerialCreateRecv 206
	{
		g_StarterInventory.ItemCreateResult(lpMsg);
		return;
	}

	if (mapnumber == ITEMCREATE_MASS_MIX)	// dump ItemSerialCreateRecv 211
	{
		MassMixItemCreateRecv(lpMsg);
		return;
	}

	if (mapnumber == ITEMCREATE_EVOMON_REWARD)	// dump ItemSerialCreateRecv 212 (1403BDDED): Connected > 1
	{
		if (lpObj->Connected <= PLAYER_CONNECTED)
		{
			return;
		}

		CItem NewItem;

		NewItem.m_Level = lpMsg->Level;
		NewItem.m_Durability = lpMsg->Dur;
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		NewItem.m_Number = lpMsg->m_Number;
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));	// the dump's Convert takes OptSlot (1403BDEC6)
		g_EvoMonRenewal.RewardBoxCreated(aIndex, NewItem);
		return;
	}

	// dump 1403BE892 (210): an item made at a given position (SDHP_ITEMCREATE +0x31), an event inventory item (KindA 11) in the
	// event inventory and any other in the inventory; answer E8:00 with result 1 whether it fits or not (the client takes the item
	// from the item one send) and the "[ITEMMAKE_INVENTORY_POS]" log. No inventory commit
	if (mapnumber == ITEMCREATE_INVENTORY_POS)
	{
		if (ObjectMaxRange(aIndex) == false || lpObj->Connected <= PLAYER_CONNECTED)	// dump 1403B8129 / 1403BE8AC
		{
			return;
		}

		CItem NewItem;

		NewItem.m_Level = lpMsg->Level;
		NewItem.m_Durability = lpMsg->Dur;
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		NewItem.m_Number = lpMsg->m_Number;
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));

		PMSG_RESULT pMsg;

		PHeadSubSetB((LPBYTE)&pMsg, 0xE8, 0x00, sizeof(pMsg));
		pMsg.result = 0;

		bool bEventInventory = (GetItemKindA(lpMsg->Type) == ITEM_KIND_A_EVENT_INVENTORY_ITEM);
		BYTE btPos = (bEventInventory == true) ? gObjEventInventoryInsertItemAtPos(aIndex, NewItem, lpMsg->unk31) : gObjInventoryInsertItemAtPos(aIndex, NewItem, lpMsg->unk31);

		pMsg.result = 1;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

		if (btPos != lpMsg->unk31)
		{
			g_Log.Add("[ITEMMAKE_INVENTORY_POS][%s][%s] Item Make InventoryPos Error! (itemtype:%d, count:%d)", lpObj->AccountID, lpObj->Name, lpMsg->Type, lpMsg->Dur);
			return;
		}

		if (bEventInventory == true)
		{
			GSProtocol.GCEventInvenItemOneSend(aIndex, btPos);
		}
		else
		{
			GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
		}

		g_Log.Add("[ITEMMAKE_INVENTORY_POS][%s][%s] Item Make InventoryPos Success! (itemtype:%d, count:%d)", lpObj->AccountID, lpObj->Name, lpMsg->Type, lpMsg->Dur);
		return;
	}

	// dump 1403BEBC0 (209): the result of a pet trainer mix (CPetTrainerMix::Mix, dump 140279110) to the inventory; a new pet starts at
	// level 1, the mix lock is released and the result is logged. The dump does not check the connection here (the item would go to the
	// inventory of a free object slot): ours returns as the other inventory destinations do
	if (mapnumber == ITEMCREATE_PET_TRAINER_MIX)
	{
		if (gObjIsConnectedGP(aIndex) == FALSE)
		{
			return;
		}

		CItem NewItem;

		NewItem.m_Level = lpMsg->Level;
		NewItem.m_Durability = lpMsg->Dur;
		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		NewItem.m_Number = lpMsg->m_Number;
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));

		if (ChaosMixGetPetItemType(NewItem.m_Type) != -1)	// 1406BE960
		{
			NewItem.SetPetItemInfo(1, 0);
		}

		BYTE btPos = gObjInventoryInsertItem(aIndex, NewItem);

		if (btPos == 0xFF)
		{
			g_Log.Add("[PetTrainerMix] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]", ITEM_GET_TYPE(NewItem.m_Type), ITEM_GET_INDEX(NewItem.m_Type),
				lpObj->AccountID, lpObj->Name);
			lpObj->ChaosLock = FALSE;
			return;
		}

		GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
		g_Log.Add("[%s][%s][PetTrainerMix] Mix Result Item Insert Inventory - Serial : %I64d", lpObj->AccountID, lpObj->Name, NewItem.m_Number);
		lpObj->ChaosLock = FALSE;

		char szHead[128];
		sprintf(szHead, "[%s][%s][PetTrainerMix]", lpObj->AccountID, lpObj->Name);
		ItemCreateRecvMixResultLog(szHead, NewItem);	// dump 1403BEEEF: HO is the strengthen option (1404EC7B0), then the level (1404EC7C0)
		return;
	}

	// dump ItemSerialCreateRecv has no case for 254 (the DarkTrainerBox destination of the 9.5 pet mixes, which the dump's Chaos Box
	// DarkHorseChaosMix 140357D60 / DarkSpiritChaosMix 1403581E0 still send): it falls into the map drop path, whose map lookup
	// (14050AC30) logs a map above 199 and drops the item on the spare map slot, where nobody gets it. Port deviation: the
	// result goes through the single chaos mix answer (255) so the Dark Horse / Dark Raven are not lost; the mixes release
	// ChaosLock themselves as the dump does
	if ( mapnumber == ITEMCREATE_DARK_TRAINER_BOX )
	{
		lpMsg->MapNumber = (BYTE)-1;
		mapnumber = (BYTE)-1;
	}

	// dump 1403B81A3: no range check of the destination, only 200 needs the instance server and no instance area (14043D390, false
	// for 200 with the S22 instance numbers); on the instance server it then reaches the map drop, whose getter loses it
	// (ItemCreateRecvMapNumber). The 9.5 check here dropped every destination 200..217, so the Miracle Box (213), inventory bag (214)
	// and Ruud store (217) items were lost
	if ( mapnumber == 200 && (g_ConfigRead.server.GetServerType() != SERVER_INSTANCE || ItemCreateIsInstanceArea(mapnumber)) )
	{
		return;
	}

	if ( lpMsg->MapNumber == (BYTE)-1 )	// dump ItemSerialCreateRecv (1403B80F0) destination 255: a single chaos mix result
	{
		if ( gObjIsConnectedGP(aIndex) == FALSE )
		{
			g_Log.AddC(TColor::Red,  "error-L3 [%s][%d]", __FILE__, __LINE__);
			return;
		}

		lpObj = &gObj[aIndex];

		if ( lpObj->m_IfState.type != 7 )
		{
			g_Log.Add("error-L2: ChaosBox not used.");
			return;
		}

		PMSG_CHAOSMIXRESULT pMsg;

		pMsg.h.c = 0xC1;
		pMsg.h.headcode = S2C_CHAOS_MIX_RESULT;
		pMsg.h.size = sizeof(PMSG_CHAOSMIXRESULT);
		pMsg.Result = CB_SUCCESS;
		pMsg.Pos = 0;

		CItem NewItem;

		NewItem.m_Type = lpMsg->Type;
		NewItem.m_Level = lpMsg->Level;

		// the sockets and the main attribute of the item, as the 211 answer but with its own order: a socket item gets its empty slots (0xFE); a
		// KindA 76 item the sockets of the request (none: 0xFF) with no main attribute; a pentagram and a core wing the open slots of
		// the request (0xFE) or new ones (pentagram slot roll / slot 0), a pentagram with the main attribute of the request, a core
		// wing with none; an errtel and an artifact the sockets and main attribute of the request (the artifact OptionSelect roll);
		// mithril no sockets and the main attribute of the request; a wing core the sockets of the request with no main attribute;
		// any other item the sockets of the request (none: 0xFF) and main attribute 0
		BYTE SocketOption[5] = { 0, 0, 0, 0, 0 };
		BYTE SocketBonusOption = 0xFF;
		bool bNoSocket = true;
		int iOpenSlotCount = 0;

		for (int i = 0; i < 5; i++)
		{
			if (lpMsg->SocketOption[i] != 0)
			{
				bNoSocket = false;
			}

			if (lpMsg->SocketOption[i] == 0xFE)
			{
				iOpenSlotCount++;
			}
		}

		if (g_SocketOptionSystem.IsEnableSocketItem(&NewItem) == true)
		{
			int iSlotCount = g_SocketOptionSystem.GetMakeSocketSlotCount(lpMsg->Type);

			for (int i = 0; i < 5; i++)
			{
				SocketOption[i] = (i < iSlotCount) ? 0xFE : 0xFF;
			}
		}
		else if (GetItemKindB(lpMsg->Type) == 76)	// dump 1403C2C4D
		{
			if (bNoSocket == true)
			{
				memset(SocketOption, 0xFF, sizeof(SocketOption));
			}
			else
			{
				memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
			}
		}
		else if (g_PentagramSystem.IsKindPentagram(lpMsg->Type) == true || g_WingCoreSystem.IsCoreWing(lpMsg->Type) == true)
		{
			bool bPentagram = g_PentagramSystem.IsKindPentagram(lpMsg->Type);
			BYTE btEnableSlot[5] = { 0, 0, 0, 0, 0 };

			for (int i = 0; i < 5; i++)
			{
				btEnableSlot[i] = (lpMsg->SocketOption[i] == 0xFE) ? 1 : 0;
			}

			if (iOpenSlotCount <= 0)
			{
				memset(btEnableSlot, 0, sizeof(btEnableSlot));

				if (bPentagram == true)
				{
					iOpenSlotCount = g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, lpMsg->Type);	// 1405BE340
				}
				else
				{
					btEnableSlot[0] = 1;	// 1404B7FA0
					iOpenSlotCount = 1;
				}
			}

			for (int i = 0; i < 5; i++)
			{
				SocketOption[i] = (btEnableSlot[i] != 0) ? 0xFE : 0xFF;
			}

			SocketBonusOption = (bPentagram == true) ? lpMsg->MainAttribute : 0xFF;

			g_Log.Add("[%s] Drop %s Item ( Socket Slot : %d ) - %s, [%d,%d,%d,%d], Serial : %I64d, ItemCode : %d, Level : %d, MapNumber : %d(%d/%d)",
				(bPentagram == true) ? "PentagramItem" : "Wing5thItem", (bPentagram == true) ? "Pentagram" : "Wing5th", iOpenSlotCount,
				ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->m_Number, lpMsg->Type, lpMsg->Level,
				255, lpMsg->x, lpMsg->y);
		}
		else if (g_PentagramSystem.IsErrtel(lpMsg->Type) == true || g_ArtifactSystem.IsArtifactItem(lpMsg->Type) == true)
		{
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
			SocketBonusOption = lpMsg->MainAttribute;
		}
		else if (g_PentagramSystem.IsMithril(lpMsg->Type) == true)
		{
			SocketBonusOption = lpMsg->MainAttribute;
		}
		else if (g_WingCoreSystem.IsWingCoreItem(lpMsg->Type) == true)
		{
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
		}
		else
		{
			if (bNoSocket == true)
			{
				memset(SocketOption, 0xFF, sizeof(SocketOption));
			}
			else
			{
				memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
			}

			SocketBonusOption = 0;
		}

		// dump 1403C307A..1403C315E: the durability of the kind, excellent by the request sockets (ItemCreateRecvExcellent)
		NewItem.m_Durability = ItemGetDurability(lpMsg->Type, lpMsg->Level, ItemCreateRecvExcellent(lpMsg->Type, lpMsg->NewOption, lpMsg->SocketOption),
			lpMsg->SetOption);

		// dump ItemSerialCreateRecv 1403C3177: Siege Potion (14,7), Spirit Stones (12,404..406), Lapidary Stone (13,510) and KindB 56
		// (1403C3192) keep the durability (stack count) of the request, so does a stackable item (ItemList Overlap, 1406BD490) asked with one
		if ( lpMsg->Type == ITEMGET(14,7) || (lpMsg->Type >= ITEMGET(12,404) && lpMsg->Type <= ITEMGET(12,406)) || lpMsg->Type == ITEMGET(13,510) ||
			GetItemKindB(lpMsg->Type) == 56 || (ItemAttribute[lpMsg->Type].ItemOverlap > 0 && lpMsg->Dur != 0) )
		{
			NewItem.m_Durability = lpMsg->Dur;
		}

		NewItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, SocketOption, SocketBonusOption, 0, CURRENT_DB_VERSION);
		memcpy(NewItem.m_ExtOption, lpMsg->OptSlot, sizeof(NewItem.m_ExtOption));	// the dump's Convert takes OptSlot

		if (ChaosMixGetPetItemType(lpMsg->Type) != -1)	// 1406BE960: a new pet starts at level 1
		{
			NewItem.SetPetItemInfo(1, 0);
		}

		ItemByteConvert(pMsg.ItemInfo, NewItem);
		NewItem.m_Number = lpMsg->m_Number;
		ItemCreateRecvSetExtOption(NewItem, lpMsg);

		g_MixSystem.ChaosBoxInit(lpObj);	// dump 1403C32F8

		BYTE btPos = gObjChaosBoxInsertItemTemp(lpObj, &NewItem);

		if (btPos == 0xFF)
		{
			pMsg.Result = CB_ERROR;
			g_Log.Add("[CBMix] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]", ITEM_GET_TYPE(NewItem.m_Type), ITEM_GET_INDEX(NewItem.m_Type), lpObj->AccountID, lpObj->Name);

			IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
			lpObj->ChaosLock = FALSE;

			return;
		}

		gObjChaosBoxInsertItemPos(aIndex, NewItem, btPos, -1);
		gObjChaosItemSet(aIndex, btPos, 1);
		BYTE ExOption[MAX_EXOPTION_SIZE];
		ItemIsBufExOption(ExOption, &NewItem);

		g_Log.Add("[%s][%s] CBMix Item Create Item:%s [%I64d][%d] [%d][%d][%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d]",
			lpObj->AccountID, lpObj->Name, NewItem.GetName(), lpMsg->m_Number, lpMsg->Dur, NewItem.m_Level,
			NewItem.m_Option1, NewItem.m_Option2, NewItem.m_Option3, ExOption[0], ExOption[1],
			ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10], lpMsg->SetOption);

		pMsg.Pos = btPos;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

		gObjInventoryCommit(aIndex);
		GJSetCharacterInfo(lpObj, aIndex, 0);
		lpObj->ChaosLock = FALSE;

		return;
	}

	// dump 1403B983E (230): an item of the pentagram inventory refine (CPentagramMixSystem::PentagramRefineInventory); with the
	// inventory full it goes to the character Gremory Case (Use Type 16), the answer is C5:71 with the place of the item and the mix
	// lock is released
	if (lpMsg->MapNumber == 230)
	{
		if (lpObj->Connected <= PLAYER_CONNECTED)
		{
			return;
		}

		CItem Item;
		int iType = ITEM_GET_TYPE(lpMsg->Type);
		int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
		Item.m_Level = lpMsg->Level;
		Item.m_Durability = lpMsg->Dur;
		Item.m_Number = lpMsg->m_Number;
		Item.m_Type = lpMsg->Type;

		Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403B990C)

		PMSG_ANS_REFINE_PENTAGRAM_JEWEL pAnswer;

		memset(&pAnswer, 0, sizeof(pAnswer));
		PHeadSubSetB((LPBYTE)&pAnswer, S2C_PENTAGRAM, 0x71, sizeof(pAnswer));
		pAnswer.btResult = 1;

		BYTE btPos = gObjInventoryInsertItem(aIndex, Item);

		if (btPos == 0xFF)
		{
			g_GremoryCase.GDReqInsertItem(aIndex, GC_STORAGE_CHARACTER, GC_REWARD_INVENTORY_MIX, Item.m_Type, (BYTE)Item.m_Level, (BYTE)Item.m_Durability,
				Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_SetOption, Item.m_ItemOptionEx, Item.m_JewelOfHarmonyOption, Item.m_NewOption,
				Item.m_BonusSocketOption, Item.m_SocketOption, Item.m_ExtOption, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_INVENTORY_MIX), 0, 0);
			pAnswer.btPlace = 2;
			g_Log.Add("[%s][%s][PentagramInventoryMix] Mix Result Item Insert GremoryCase - Serial : %I64d", lpObj->AccountID, lpObj->Name, Item.m_Number);
		}
		else
		{
			GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
			pAnswer.btPlace = 1;
			pAnswer.btPos = btPos;
			g_Log.Add("[%s][%s][PentagramInventoryMix] Mix Result Item Insert Inventory - Serial : %I64d", lpObj->AccountID, lpObj->Name, Item.m_Number);
		}

		IOCP.DataSend(aIndex, (LPBYTE)&pAnswer, sizeof(pAnswer));
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;

		char szHead[128];
		sprintf(szHead, "[%s][%s][Mu PentagramInventoryMix]", lpObj->AccountID, lpObj->Name);
		ItemCreateRecvMixResultLog(szHead, Item);	// dump 1403B9B37..1403B9E14, inserted or not
	}

	else if (lpMsg->MapNumber == 231)
	{
		CItem Item;
		int iType = ITEM_GET_TYPE(lpMsg->Type);
		int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
		Item.m_Level = lpMsg->Level;
		Item.m_Durability = lpMsg->Dur;
		Item.m_Number = lpMsg->m_Number;
		Item.m_Type = lpMsg->Type;

		Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403B9514)
		BYTE btInOutResult = FALSE;

		BYTE btRes = gObjInventoryInsertItem(aIndex, Item);

		if (btRes == 0xFF)
		{
			GSProtocol.GCAnsPentagramJewelInOut(aIndex, btInOutResult);
			g_Log.Add("[Make Pentagram Item] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]",
				iType, iTypeIndex, lpObj->AccountID, lpObj->Name);
		}

		else
		{
			GSProtocol.GCInventoryItemOneSend(aIndex, btRes);
			GSProtocol.GCAnsPentagramJewelInOut(aIndex, 1);
			ItemCreateRecvOutLog("PentagramJewel Out Success", lpObj, Item, true);	// dump 1403B9614..1403B982F
		}
	}

	else if (lpMsg->MapNumber == ITEMCREATE_GREMORY_CASE)	// dump 1403B80F0 case 232
	{
		g_GremoryCase.DGAnsItemCreate(lpMsg);
	}

	else if (lpMsg->MapNumber == 233)
	{
		if (gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED)
		{
			CItem Item;
			int iType = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403B8A0B)

			BYTE iItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			if (iItemPos == (BYTE)-1)
			{
				g_Log.Add("[QuestExp RewardItem] Error: Failed To Add Item Type:%d, TypeIndex:%d to [%s][%s]",
					iType, iTypeIndex, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);
			}
			else
			{
				::GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, iItemPos);
				GSProtocol.GCServerMsgStringSendEx(lpMsg->aIndex, 1, Lang.GetText(gObj[lpMsg->aIndex].m_iLangID,535), ItemAttribute[Item.m_Type].Name);
			}
		}
	}

	else if ( lpMsg->MapNumber == 234 )
	{
		if ( gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED )
		{
			CItem Item;
			int iType  = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403B86DE)

			// dump 1403B86ED..1403B87D9: the durability of the kind, excellent by the request sockets (ItemCreateRecvExcellent)
			Item.m_Durability = ItemGetDurability(ITEMGET(iType, iTypeIndex), Item.m_Level, ItemCreateRecvExcellent(lpMsg->Type, lpMsg->NewOption, lpMsg->SocketOption),
				Item.m_SetOption);

			BYTE iItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			if ( iItemPos == (BYTE)-1 )
			{
				g_Log.Add("[Lucky Coin Trade] Error: Failed To Add Item Type:%d, TypeIndex:%d to [%s][%s]",
					iType, iTypeIndex, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);

				GSProtocol.GCAnsLuckyCoinTrade(lpMsg->aIndex, 2);
			}
			else
			{
				if (lpMsg->lDuration > 0)
				{
					g_PeriodItemEx.SetPeriodItemInfo(lpObj, lpMsg->Type, lpMsg->m_Number, lpMsg->lDuration);
				}
				
				// the dump sends no period item info here (no 1405C58C0 in ItemSerialCreateRecv): the DataServer insert answer sends D2:12 (1405C4DF0)
				GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, iItemPos);
				GSProtocol.GCAnsLuckyCoinTrade(lpMsg->aIndex, 1);
			}

			// dump 1403B8613..1403B8933: no character save here (GJSetCharacterInfo is only in the chaos mix answer 255, 1403C35C1)
		}
	}

	else if ( lpMsg->MapNumber == BAG_RESULT_MAP_INVENTORY_BAG )	// dump 1403BD488: InventoryBagItemCreate of a box used from the inventory
	{
		if ( gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED )
		{
			CItem Item;
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			Item.m_Number = lpMsg->m_Number;
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));

			// dump 1403BD56C: by the KindA of the item, the event inventory, the Muun inventory (a Muun without a set period gets its expire
			// date first, 1403BD64D, and the insert takes the period of the request, 1403BD6D8) or the inventory
			int iKindA = GetItemKindA(lpMsg->Type);
			BYTE btPos;

			if (iKindA == ITEM_KIND_A_EVENT_INVENTORY_ITEM)
			{
				btPos = gObjEventInventoryInsertItem(lpMsg->aIndex, Item);
			}
			else if (iKindA == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
			{
				if (g_CMuunSystem.IsSetPeriodMuun(lpMsg->Type) == false && g_CMuunSystem.IsMuunExpireDate(lpMsg->Type) == true)
				{
					Item.SetMuunItemPeriodExpire();
				}

				btPos = gObjMuunInventoryInsertItem(lpMsg->aIndex, Item, lpMsg->lDuration);
			}
			else
			{
				btPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);
			}

			PMSG_ANS_USE_ITEMBAG pMsg;
			memset(&pMsg, 0, sizeof(pMsg));
			PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0xF2, sizeof(pMsg));

			if (btPos == 0xFF)
			{
				pMsg.btResult = 0xFF;
				memset(pMsg.btPad, 0xFF, sizeof(pMsg.btPad));
				g_Log.Add("[InventoryBag][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", lpMsg->Type >> 9, lpMsg->Type & 0x1FF,
					Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
				IOCP.DataSend(lpMsg->aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
				return;
			}

			pMsg.btResult = 2;
			pMsg.iItemType = lpMsg->Type;
			g_Log.Add("[InventoryBag][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", lpMsg->Type >> 9, lpMsg->Type & 0x1FF,
				Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);

			if (iKindA == ITEM_KIND_A_EVENT_INVENTORY_ITEM)
			{
				GSProtocol.GCEventInvenItemOneSend(lpMsg->aIndex, btPos);
			}
			else if (iKindA == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
			{
				GSProtocol.GCMuunInventoryItemOneSend(lpMsg->aIndex, btPos);
			}
			else
			{
				if (lpMsg->lDuration > 0)	// dump 1403BD8D1: the period info of an inventory item
				{
					g_PeriodItemEx.SetPeriodItemInfo(lpObj, lpMsg->Type, lpMsg->m_Number, lpMsg->lDuration);
				}

				GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, btPos);
			}

			IOCP.DataSend(lpMsg->aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}

	else if ( lpMsg->MapNumber == ITEMCREATE_INVENTORY_INSERT )
	{
		if ( gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED )
		{
			CItem Item;
			int iType  = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			ItemCreateRecvSetExtOption(Item, lpMsg);	// dump 1403B83DB: the extended options of the answer, before the Convert
			Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// 5th wing options (VoucherItemExchange)

			BYTE iItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			if ( iItemPos == (BYTE)-1 )
			{
				g_Log.Add("[Inventory Insert Item] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]",
					iType, iTypeIndex, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);		
			}

			else
			{
				if (lpMsg->lDuration > 0)
				{
					g_PeriodItemEx.SetPeriodItemInfo(lpObj, lpMsg->Type, lpMsg->m_Number, lpMsg->lDuration);
				}
				
				// dump 1403B8352..1403B8613: no HarmonyOptionRenewal load (only 232 / 206 load it, 1403B9250 / 1403C0212) and no character save
				// the dump sends no period item info here (no 1405C58C0 in ItemSerialCreateRecv): the DataServer insert answer sends D2:12 (1405C4DF0)
				GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, iItemPos);
			}
		}
	}

	else if ( lpMsg->MapNumber == 236 )
	{
		if ( gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED )
		{
			CItem pCreateItem;
			time_t curtime = time(NULL);
			int iItemType = ITEM_GET_TYPE(lpMsg->Type);
			int iItemIndex	= ITEM_GET_INDEX(lpMsg->Type);

			pCreateItem.m_Type = lpMsg->Type;

			pCreateItem.Convert(ITEMGET(iItemType, iItemIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(pCreateItem.m_ExtOption, lpMsg->OptSlot, sizeof(pCreateItem.m_ExtOption));	// the dump's Convert takes OptSlot (1403B828A)
			pCreateItem.m_Level = lpMsg->Level;
			pCreateItem.m_Durability = 255.0;
			pCreateItem.m_Number = lpMsg->m_Number;	// dump 1403B81D3..1403B8352: no extended options here (they are on 235)

			BYTE btItemPos = gObjInventoryInsertItem(lpMsg->aIndex, pCreateItem);

			if ( btItemPos == (BYTE)-1 )
			{
				g_Log.Add("[ItemShop] Error : Failed To Insert Period Item Type:%d, TypeIndex:%d to [%s][%s]",
					iItemType, iItemIndex, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);
			}

			else
			{
				if (lpMsg->lDuration > 0)
				{
					g_PeriodItemEx.SetPeriodItemInfo(lpObj, lpMsg->Type, lpMsg->m_Number, lpMsg->lDuration);
				}
				
				// the dump sends no period item info here (no 1405C58C0 in ItemSerialCreateRecv): the DataServer insert answer sends D2:12 (1405C4DF0)
				GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, btItemPos);
			}
		}
	}

	// dump 1403BCA56 (216): a socket / seed sphere inventory mix result (CSocketItemMix, dump 140491260..1404950E0) to the inventory, or with
	// the inventory full to the character Gremory Case (Use Type 16); the answer 78:01 has the place of the item, ChaosLock is released
	// (1403BCD31) and the result logged either way. No connection check
	else if ( lpMsg->MapNumber == ITEMCREATE_SOCKET_INVEN_MIX )
	{
		CItem Item;
		Item.m_Level = lpMsg->Level;
		Item.m_Durability = lpMsg->Dur;
		Item.m_Number = lpMsg->m_Number;
		Item.m_Type = lpMsg->Type;
		Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
		memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));

		PMSG_ANS_SOCKET_INVEN_MIX pAnswer;

		memset(&pAnswer, 0, sizeof(pAnswer));
		PHeadSubSetB((LPBYTE)&pAnswer, C2S_SOCKET_ITEM, 0x01, sizeof(pAnswer));
		pAnswer.btResult = 1;

		BYTE btPos = gObjInventoryInsertItem(aIndex, Item);

		if (btPos == 0xFF)
		{
			pAnswer.btPlace = 2;
			g_GremoryCase.GDReqInsertItem(aIndex, GC_STORAGE_CHARACTER, GC_REWARD_INVENTORY_MIX, Item.m_Type, (BYTE)Item.m_Level, (BYTE)Item.m_Durability,
				Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_SetOption, Item.m_ItemOptionEx, Item.m_JewelOfHarmonyOption, Item.m_NewOption,
				Item.m_BonusSocketOption, Item.m_SocketOption, Item.m_ExtOption, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_INVENTORY_MIX), 0, 0);	// 1403BCCAA
			g_Log.Add("[%s][%s][SOCKET_INVEN_MIX] Mix Result Item Insert GremoryCase - Serial : %I64d", lpObj->AccountID, lpObj->Name, Item.m_Number);
		}
		else
		{
			GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
			pAnswer.btPlace = 1;
			pAnswer.btPos = btPos;
			g_Log.Add("[%s][%s][SOCKET_INVEN_MIX] Mix Result Item Insert Inventory - Serial : %I64d", lpObj->AccountID, lpObj->Name, Item.m_Number);
		}

		IOCP.DataSend(aIndex, (LPBYTE)&pAnswer, sizeof(pAnswer));
		lpObj->ChaosLock = FALSE;

		char szHead[128];
		sprintf(szHead, "[%s][%s][SOCKET_INVEN_MIX]", lpObj->AccountID, lpObj->Name);
		ItemCreateRecvMixResultLog(szHead, Item);
	}

	// dump 1403BD026 (215): a MuRummy end reward to the event inventory (no sender in the dump, CMuRummyMng::CGReqMuRummyEnd 1405345C0 sends
	// 225): the 225 answer with the event inventory, its C3:44 one send (1403BD2C2) and the "RewardEventItem" log; a failed insert only
	// clears the reward wait and sends message 7
	else if ( lpMsg->MapNumber == ITEMCREATE_MURUMMY_EVENT_ITEM )
	{
		if (lpObj->Connected > PLAYER_CONNECTED)
		{
			CMuRummyInfo * pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

			if (!pCMuRummyInfo)
			{
				g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
				return;
			}

			CItem Item;
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;
			Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));

			BYTE btItemPos = gObjEventInventoryInsertItem(lpMsg->aIndex, Item);

			if (btItemPos == (BYTE)-1)
			{
				pCMuRummyInfo->SetWaitReward(0);
				g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 7, 0);
				g_Log.Add("[MuRummy][EventInven][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", lpMsg->Type >> 9, lpMsg->Type & 0x1FF,
					Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
				return;
			}

			_tagPMSG_ANS_MURUMMY_END pMsg;

			PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_END, sizeof(pMsg));
			pMsg.btResult = TRUE;
			IOCP.DataSend(lpMsg->aIndex, (LPBYTE)&pMsg, pMsg.h.size);

			g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 9, lpMsg->Type);
			GSProtocol.GCEventInvenItemOneSend(lpMsg->aIndex, btItemPos);
			g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 8, 0);
			ItemCreateRecvMuRummyRewardLog(lpObj, pCMuRummyInfo, "RewardEventItem", Item);

			g_Log.Add("[%s][%s][Mu Rummy] Event end", lpObj->AccountID, lpObj->Name);
			g_CMuRummyMng.GDReqMuRummyDBLog(lpObj, pCMuRummyInfo->IsX3Game() == true ? 3 * pCMuRummyInfo->GetScore() : pCMuRummyInfo->GetScore());	// X3 game: 3x
			pCMuRummyInfo->Clear();
			g_CMuRummyMng.GDReqScoreDelete(lpObj);
		}
	}

	else if ( lpMsg->MapNumber == RUUDSTORE_ITEM_CREATE_MAP )	// Ruud store item (dump 1403B80F0 case 0xD9)
	{
		if (gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED)
		{
			// a Muun takes the rank of its MuunInfo as main attribute (CMuunSystem::GetMuunRankOfMuunInfo)
			BYTE btMainAttribute = (g_CMuunSystem.IsMuunItem(lpMsg->Type) == TRUE) ? (BYTE)g_CMuunSystem.GetMuunRankOfMuunInfo(lpMsg->Type) : lpMsg->MainAttribute;

			CItem Item;
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, btMainAttribute, 0, CURRENT_DB_VERSION);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// 5th wing options

			g_RuudStore.ItemCreateResult(lpMsg->aIndex, &Item, lpMsg->lDuration);
		}
	}

	// dump 1403BD900 (213): a Miracle Box (Moss Merchant) reward, Connected > 1; the insert by the KindA of the item, its answer and the
	// DataServer log are CMiracleBoxShop::ItemCreateResult
	else if ( lpMsg->MapNumber == MIRACLEBOX_ITEM_CREATE_MAP )
	{
		if (gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED)
		{
			CItem Item;
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			Item.m_Level = lpMsg->Level;
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403BD9D9)

			g_MiracleBoxShop.ItemCreateResult(lpMsg->aIndex, Item, lpMsg->lDuration, lpMsg->iDropID);	// iDropID: the section (1403BDDCE)
		}
	}

	else if ( lpMsg->MapNumber == 228 )
	{
		if ( gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED )
		{
			CItem Item;
			int iType  = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403B9EE6)

			// dump 1403B9EF5..1403B9FE0: the durability of the kind, excellent by the request sockets (ItemCreateRecvExcellent)
			Item.m_Durability = ItemGetDurability(ITEMGET(iType, iTypeIndex), Item.m_Level, ItemCreateRecvExcellent(lpMsg->Type, lpMsg->NewOption, lpMsg->SocketOption),
				Item.m_SetOption);

			BYTE iItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			if ( iItemPos == (BYTE)-1 )
			{
				g_Log.Add("[Gens Reward] Error: Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]",
					iType, iTypeIndex, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);
			}
			else
			{
				GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, iItemPos);
				g_Log.Add("[GensRanking] Reward User:[%s][%s] Influence:%d, GensClass:%d, ContributePoint:%d, Item:%s",
					gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name, gObj[lpMsg->aIndex].m_PlayerData->m_GensInfluence, 
					gObj[lpMsg->aIndex].m_PlayerData->m_GensClass, gObj[lpMsg->aIndex].m_PlayerData->m_ContributePoint, Item.GetName());

			}
		}
	}

	// dump 1403BA152 (227): an item of a GM command dropped on the map of the GM (14050AC30 with its map, 1403BA36F), no connection check. A
	// Muun drops with the rank of its MuunInfo as main attribute; the drop takes the option slots and the drop id of the request (1403BA46F)
	else if (lpMsg->MapNumber == 227)
	{
		BYTE btMainAttribute = lpMsg->MainAttribute;

		if (g_CMuunSystem.IsMuunItem(lpMsg->Type) == true)
		{
			int nMuunRank = g_CMuunSystem.GetMuunRankOfMuunInfo(lpMsg->Type);
			btMainAttribute = (BYTE)nMuunRank;

			g_Log.Add("[MuunSystem] Drop Muun Item (Muun Rank : %d[%d]) - %s, [%d,%d,%d,%d], Serial : %I64d, ItemCode : %d, Level : %d, MapNumber : %d(%d/%d)",
				nMuunRank, btMainAttribute, ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->m_Number, lpMsg->Type,
				lpMsg->Level, 227, lpMsg->x, lpMsg->y);
		}

		int iGMMapNumber = gObj[lpMsg->aIndex].MapNumber;
		int iItemCount = MapC[iGMMapNumber].MonsterItemDrop(lpMsg->Type, lpMsg->Level, lpMsg->Dur, lpMsg->x, lpMsg->y, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3,
			lpMsg->NewOption, lpMsg->SetOption, lootindex, lpMsg->m_Number, 0, lpMsg->SocketOption, btMainAttribute, lpMsg->lDuration);

		if (iItemCount != -1)
		{
			memcpy(MapC[iGMMapNumber].m_cItem[iItemCount].m_ExtOption, lpMsg->OptSlot, sizeof(MapC[iGMMapNumber].m_cItem[iItemCount].m_ExtOption));
			MapC[iGMMapNumber].m_cItem[iItemCount].m_iDropID = lpMsg->iDropID;
		}

		BYTE ExOption[MAX_EXOPTION_SIZE];
		ItemCreateRecvLogExOption(ExOption, lpMsg);

		g_Log.Add("[GameMaster Command] Item Drop [%d][%d][%d] : serial:%I64d [%s][%d][%d][%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d]",
			227, lpMsg->x, lpMsg->y, lpMsg->m_Number, ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3,
			ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10],
			lpMsg->SetOption);
	}

	else if (lpMsg->MapNumber == 226)
	{
		if (gObj[lpMsg->aIndex].Connected > 1)
		{
			CItem Item;
			int iType = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403BA848)

			BYTE btItemPos = gObjEventInventoryInsertItem(lpMsg->aIndex, Item);

			if (btItemPos == (BYTE)-1)
			{
				g_Log.Add("[EventInven][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					iType, iTypeIndex, Item.m_Level, Item.m_Number, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);
			}

			else
			{
				GSProtocol.GCEventInvenItemOneSend(lpMsg->aIndex, btItemPos);	// dump 1403BA94C: C3:44 (140612B90; the C3:47 of 1403BDFBA is the EvoMon 212)
				g_Log.Add("[EventInven][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					iType, iTypeIndex, Item.m_Level, Item.m_Number, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);
			}
		}
	}

	else if (lpMsg->MapNumber == 225)
	{
		if (gObj[lpMsg->aIndex].Connected > 1)
		{
			LPOBJ lpObj = &gObj[lpMsg->aIndex];
			CMuRummyInfo * pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

			if (!pCMuRummyInfo)
			{
				g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
				return;
			}

			CItem Item;
			int iType = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			if (g_PentagramSystem.IsKindPentagram(lpMsg->Type) == TRUE)
			{
				BYTE btEnableSlot[5];
				BYTE btSocketSlotCount[5];
				BYTE btSlotCount = g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, lpMsg->Type);

				for (int i = 0; i < 5; i++)
				{
					if (btEnableSlot[i])
					{
						btSocketSlotCount[i] = 0xFE;
					}

					else
					{
						btSocketSlotCount[i] = 0xFF;
					}
				}

				Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, btSocketSlotCount, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			}

			// dump 1403BAB04 / 1403BAB1C: a core wing gets its first slot open (1404B7FA0) and no main attribute
			else if (g_WingCoreSystem.IsCoreWing(lpMsg->Type) == true)
			{
				BYTE btSocketSlot[5] = { 0xFE, 0xFF, 0xFF, 0xFF, 0xFF };

				Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, btSocketSlot, 0xFF, 0, CURRENT_DB_VERSION);
			}

			else
			{
				Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			}

			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot

			BYTE btItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			if (btItemPos == (BYTE)-1)
			{
				pCMuRummyInfo->SetWaitReward(0);
				g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 7, 0);

				g_Log.Add("[%s][%s][Mu Rummy] Event Reward fail (1)", lpObj->AccountID, lpObj->Name);
				g_Log.Add("[MuRummy][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", iType, iTypeIndex, Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
			}

			else
			{
				_tagPMSG_ANS_MURUMMY_END pMsg;

				PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_END, sizeof(pMsg));
				pMsg.btResult = TRUE;
				IOCP.DataSend(lpMsg->aIndex, (LPBYTE)&pMsg, pMsg.h.size);

				g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 9, ITEMGET(iType, iTypeIndex));

				if (lpMsg->lDuration > 0)
				{
					g_PeriodItemEx.SetPeriodItemInfo(lpObj, lpMsg->Type, lpMsg->m_Number, lpMsg->lDuration);
				}

				// the dump sends no period item info here (no 1405C58C0 in ItemSerialCreateRecv): the DataServer insert answer sends D2:12 (1405C4DF0)
				GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, btItemPos);

				g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 8, 0);
				ItemCreateRecvMuRummyRewardLog(lpObj, pCMuRummyInfo, "RewardItem", Item);	// dump 1403BAD7F

				g_Log.Add("[%s][%s][Mu Rummy] Event end", lpObj->AccountID, lpObj->Name);

				g_CMuRummyMng.GDReqMuRummyDBLog(lpObj, pCMuRummyInfo->IsX3Game() == true ? 3 * pCMuRummyInfo->GetScore() : pCMuRummyInfo->GetScore());	// X3 game: 3x
				pCMuRummyInfo->Clear();
				g_CMuRummyMng.GDReqScoreDelete(lpObj);
			}
		}
	}

	else if (lpMsg->MapNumber == 224)
	{
		if (gObj[lpMsg->aIndex].Connected > 1)
		{
			LPOBJ lpObj = &gObj[lpMsg->aIndex];

			CItem MuunItem;
			int ItemType = ITEM_GET_TYPE(lpMsg->Type);
			int ItemIndex = ITEM_GET_INDEX(lpMsg->Type);
			int nMuunRank = (g_CMuunSystem.IsMuunItem(lpMsg->Type) == true) ? g_CMuunSystem.GetMuunRankOfMuunInfo(lpMsg->Type) : 0;	// dump 1403BAEEB
			BYTE SocketOption[5];
			int SocketSlotCount = 0;

			for (int k = 0; k < 5; k++)
			{
				SocketOption[k] = lpMsg->SocketOption[k];
			}

			MuunItem.m_Level = lpMsg->Level;
			MuunItem.m_Durability = lpMsg->Dur;
			MuunItem.m_Number = lpMsg->m_Number;
			MuunItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, SocketOption, nMuunRank, 0, 3);
			memcpy(MuunItem.m_ExtOption, lpMsg->OptSlot, sizeof(MuunItem.m_ExtOption));	// the dump's Convert takes OptSlot (1403BAFB4)

			if (g_CMuunSystem.IsSetPeriodMuun(lpMsg->Type) == false && g_CMuunSystem.IsMuunExpireDate(lpMsg->Type) == TRUE)
			{
				MuunItem.SetMuunItemPeriodExpire();
			}

			BYTE btItemPos = gObjMuunInventoryInsertItem(lpMsg->aIndex, MuunItem, lpMsg->lDuration);	// SetPeriod Muun expire date (evolution keeps it)

			if (btItemPos == (BYTE)-1)
			{
				g_Log.Add("[MuunSystem] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]",
					ItemType, ItemIndex, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);
			}
			else
			{
				GSProtocol.GCMuunInventoryItemOneSend(lpMsg->aIndex, btItemPos);
				g_Log.Add("[MuunSystem][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					ItemType, ItemIndex, MuunItem.m_Level, MuunItem.m_Number, lpObj->AccountID, lpObj->Name);
			}
		}
	}

	else if (lpMsg->MapNumber == 223)
	{
		if (gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED)
		{
			CItem Item;
			int iType = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, 0, -1, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403BB202)

			BYTE iItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			if (iItemPos == (BYTE)-1)
			{
				g_Log.Add("[MineSystem][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					iType, iTypeIndex, Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
			}
			else
			{
				g_Log.Add("[MineSystem][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					iType, iTypeIndex, Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
				::GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, iItemPos);
			}

		}
	}

	else if (lpMsg->MapNumber == 222)
	{
		if (gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED)
		{
			CItem Item;
			int iType = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// dump 1403BB388: the option slots of the shop item (CGBuyRequestRecv serial item)

			BYTE iItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			PMSG_BUYRESULT pResult;	// dump ItemSerialCreateRecv 222: 5 bytes failed, 21 with the item
			pResult.Result = 0xFF;
			pResult.Count = 0;

			if (iItemPos == (BYTE)-1)
			{
				g_Log.Add("[Shop Buy][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					iType, iTypeIndex, Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
			}
			else
			{
				pResult.Result = 0;
				pResult.Count = 1;
				pResult.Item[0].Pos = iItemPos;
				ItemByteConvert(pResult.Item[0].ItemInfo, Item);
				g_Log.Add("[Shop Buy][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					iType, iTypeIndex, Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
			}

			PHeadSetB((LPBYTE)&pResult, S2C_BUY_RESULT, 5 + pResult.Count * sizeof(PMSG_BUYRESULT_ITEM));
			IOCP.DataSend(lpMsg->aIndex, (LPBYTE)&pResult, pResult.h.size);
		}
	}

	else if (lpMsg->MapNumber == 221)
	{
		if (gObj[lpMsg->aIndex].Connected > PLAYER_CONNECTED)
		{
			CItem Item;

			int iType = ITEM_GET_TYPE(lpMsg->Type);
			int iTypeIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;
			Item.m_Type = lpMsg->Type;

			Item.Convert(ITEMGET(iType, iTypeIndex), lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, lpMsg->MainAttribute, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403BB6A4)

			BYTE iItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			PMSG_BUYRESULT pResult;// dump ItemSerialCreateRecv 222: 5 bytes failed, 21 with the item
			pResult.Result = 0xFF;
			pResult.Count = 0;

			if (iItemPos == (BYTE)-1)
			{
				g_Log.Add("[Shop Buy][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					iType, iTypeIndex, Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
			}
			else
			{
				pResult.Result = 0;
				pResult.Count = 1;
				pResult.Item[0].Pos = iItemPos;
				ItemByteConvert(pResult.Item[0].ItemInfo, Item);
				g_Log.Add("[Shop Buy][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					iType, iTypeIndex, Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
			}

			PHeadSetB((LPBYTE)&pResult, S2C_BUY_RESULT, 5 + pResult.Count * sizeof(PMSG_BUYRESULT_ITEM));
			IOCP.DataSend(lpMsg->aIndex, (LPBYTE)&pResult, pResult.h.size);
		}
	}

	else if (lpMsg->MapNumber == 220)
	{
		if (gObj[lpMsg->aIndex].Connected > 1)
		{
			LPOBJ lpObj = &gObj[lpMsg->aIndex];
			CMuRummyInfo * pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

			if (!pCMuRummyInfo)
			{
				g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
				return;
			}

			CItem MuunItem;
			int ItemType = ITEM_GET_TYPE(lpMsg->Type);
			int ItemIndex = ITEM_GET_INDEX(lpMsg->Type);
			int nMuunRank = g_CMuunSystem.GetMuunRankOfMuunInfo(lpMsg->Type);
			BYTE SocketOption[5];
			int SocketSlotCount = 0;

			for (int k = 0; k < 5; k++)
			{
				SocketOption[k] = lpMsg->SocketOption[k];
			}

			MuunItem.m_Level = lpMsg->Level;
			MuunItem.m_Durability = lpMsg->Dur;
			MuunItem.m_Number = lpMsg->m_Number;
			MuunItem.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, SocketOption, nMuunRank, 0, 3);
			memcpy(MuunItem.m_ExtOption, lpMsg->OptSlot, sizeof(MuunItem.m_ExtOption));	// the dump's Convert takes OptSlot (1403BB9CB)

			if (g_CMuunSystem.IsSetPeriodMuun(lpMsg->Type) == false && g_CMuunSystem.IsMuunExpireDate(lpMsg->Type) == TRUE)
			{
				MuunItem.SetMuunItemPeriodExpire();
			}

			BYTE btItemPos = gObjMuunInventoryInsertItem(lpMsg->aIndex, MuunItem, lpMsg->lDuration);	// SetPeriod Muun expire date (evolution keeps it)

			if (btItemPos == (BYTE)-1)
			{
				pCMuRummyInfo->SetWaitReward(0);
				g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 7, 0);

				g_Log.Add("[%s][%s][Mu Rummy] Event Reward fail (1)", lpObj->AccountID, lpObj->Name);
				g_Log.Add("[MuRummy][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", ItemType, ItemIndex, MuunItem.m_Level, MuunItem.m_Number, lpObj->AccountID, lpObj->Name);
			}

			else
			{
				_tagPMSG_ANS_MURUMMY_END pMsg;

				PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_END, sizeof(pMsg));
				pMsg.btResult = TRUE;
				IOCP.DataSend(lpMsg->aIndex, (LPBYTE)&pMsg, pMsg.h.size);

				g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 9, ITEMGET(ItemType, ItemIndex));
				GSProtocol.GCMuunInventoryItemOneSend(lpMsg->aIndex, btItemPos);
				g_CMuRummyMng.GCSendMsg(lpMsg->aIndex, 8, 0);
				ItemCreateRecvMuRummyRewardLog(lpObj, pCMuRummyInfo, "RewardMuunItem", MuunItem);	// dump 1403BBBB3

				g_Log.Add("[%s][%s][Mu Rummy] Event end", lpObj->AccountID, lpObj->Name);

				g_CMuRummyMng.GDReqMuRummyDBLog(lpObj, pCMuRummyInfo->IsX3Game() == true ? 3 * pCMuRummyInfo->GetScore() : pCMuRummyInfo->GetScore());	// X3 game: 3x
				pCMuRummyInfo->Clear();
				g_CMuRummyMng.GDReqScoreDelete(lpObj);
			}
		}
	}

	else if (lpMsg->MapNumber == 219)
	{
		if (gObj[lpMsg->aIndex].Connected > 1)
		{
			CItem Item;
			int ItemType = ITEM_GET_TYPE(lpMsg->Type);
			int ItemIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;

			// dump 1403BBD54 (219, "[Extract Seed]"): the item takes no main attribute (1403BBE01) and the option slots of the request; a failed
			// insert keeps ChaosLock, an inserted item releases it (1403BC159)
			Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, lpMsg->SocketOption, 0, 0, CURRENT_DB_VERSION);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));

			BYTE btItemPos = gObjInventoryInsertItem(lpMsg->aIndex, Item);

			if (btItemPos == (BYTE)-1)
			{
				g_Log.Add("[Extract Seed] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]",
					ItemType, ItemIndex, gObj[lpMsg->aIndex].AccountID, gObj[lpMsg->aIndex].Name);
			}

			else
			{
				GSProtocol.GCInventoryItemOneSend(lpMsg->aIndex, btItemPos);
				ItemCreateRecvOutLog("Extract Seed Success", lpObj, Item, false);
				gObj[lpMsg->aIndex].ChaosLock = FALSE;
			}
		}

		else
		{
			gObj[lpMsg->aIndex].ChaosLock = FALSE;
		}
	}

	else if (lpMsg->MapNumber == 218)
	{
		if (gObj[lpMsg->aIndex].Connected > 1)
		{
			LPOBJ lpObj = &gObj[lpMsg->aIndex];

			int nRank = 0;
			BYTE SocketOption[5];

			if (g_CMuunSystem.IsMuunItem(lpMsg->Type) == TRUE)
			{
				nRank = g_CMuunSystem.GetMuunRankOfMuunInfo(lpMsg->Type);
			}

			else if (g_CMuunSystem.IsStoneofEvolution(lpMsg->Type) == TRUE)
			{
				nRank = 0;
			}

			for (int n = 0; n < 5; n++)
			{
				SocketOption[n] = lpMsg->SocketOption[n];
			}

			CItem Item;
			int ItemType = ITEM_GET_TYPE(lpMsg->Type);
			int ItemIndex = ITEM_GET_INDEX(lpMsg->Type);
			Item.m_Level = lpMsg->Level;
			Item.m_Durability = lpMsg->Dur;
			Item.m_Number = lpMsg->m_Number;

			Item.Convert(lpMsg->Type, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption, 0, SocketOption, nRank, 0, 3);
			memcpy(Item.m_ExtOption, lpMsg->OptSlot, sizeof(Item.m_ExtOption));	// the dump's Convert takes OptSlot (1403BC27C)

			BYTE btRet = g_CMuunSystem.DGMuunExchangeInsertInven(lpObj, Item, lpMsg->x);

			if (btRet == 0xFF)
			{
				g_Log.Add("[MuunSystem][MuunExchange][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]",
					ItemType, ItemIndex, Item.m_Level, Item.m_Number, lpObj->AccountID, lpObj->Name);
			}

			else
			{
				BYTE NewOption[MAX_EXOPTION_SIZE];
				ItemIsBufExOption(NewOption, &Item);

				if (g_CMuunSystem.IsStoneofEvolution(lpMsg->Type) == TRUE)
				{
					WORD wPetItemNumber = (Item.m_SocketOption[0] << 8) | Item.m_SocketOption[1];
					LPITEM_ATTRIBUTE lpItemAttribute = GetItemAttr(wPetItemNumber);

					if (lpItemAttribute != NULL)
					{
						g_Log.Add("[%s][%s][MuunSystem][MuunExchange][ItemSerialCreateRecv][SUCCESS] Item:[%s(%s),%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]",
							lpObj->AccountID, lpObj->Name, Item.GetName(), lpItemAttribute->Name, Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_Number, (int)Item.m_Durability,
							NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6], NewOption[7], NewOption[8], NewOption[9], NewOption[10]);
					}

					else
					{
						g_Log.Add("[MuunSystem][Error] pItemAttribute is NULL : %s %d", __FILE__, __LINE__);
					}
				}

				else
				{
					g_Log.Add("[%s][%s][MuunSystem][MuunExchange][ItemSerialCreateRecv][SUCCESS] Item:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]",
						lpObj->AccountID, lpObj->Name, Item.GetName(), Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_Number, (int)Item.m_Durability,
						NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6], NewOption[7], NewOption[8], NewOption[9], NewOption[10]);
				}
			}
		}
	}

	else
	{
		int iRetMapNumber = lpMsg->MapNumber;

		if ( lpMsg->MapNumber >= 238 && lpMsg->MapNumber <= 245 )
		{
			mapnumber = g_BloodCastle.GetItemMapNumberFirst(iRetMapNumber);
		}

		if ( lpMsg->MapNumber >= 246 && lpMsg->MapNumber <= 253 )
		{
			mapnumber = g_BloodCastle.GetItemMapNumberSecond(iRetMapNumber);
		}

		int iDropMapNumber = mapnumber;	// the map of the drop logs (dump 1403C1A15: after the Blood Castle maps, before the MapC getter)

		// dump 14050AC30 (the MapC getter of the drop): an S22 instance number is the map of its instance; an invalid map logs and
		// gets a spare MapClass (the item is lost); the port's MapC has no spare entry, so it returns here
		mapnumber = ItemCreateRecvMapNumber(mapnumber);

		if ( mapnumber == -1 )
		{
			return;
		}

		if (mapnumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL && g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
		{
			if (gObj[lpMsg->aIndex].MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
			{
				if (gObjIsConnected(lpMsg->aIndex))
				{
					lpMsg->x = gObj[lpMsg->aIndex].X;
					lpMsg->y = gObj[lpMsg->aIndex].Y;
				}
			}

			BYTE btAttr = MapC[MAP_INDEX_CHAOSCASTLE_SURVIVAL].GetAttr(lpMsg->x, lpMsg->y);

			if ((btAttr & 8) == 8)
			{
				g_ChaosCastleFinal.GetRandomDropPos(lpMsg->x, lpMsg->y);
			}
		}

		// dump 1403C1B48..1403C2237: the sockets and the main attribute of the drop by the kind of the item
		BYTE SocketSlotCount = 0;
		BYTE SocketOption[5] = { 0, 0, 0, 0, 0 };
		BYTE SocketOptionIndex = 0;
		bool bNoSocket = (memcmp(lpMsg->SocketOption, SocketOption, sizeof(SocketOption)) == 0);

		if (g_SocketOptionSystem.IsEnableSocketItem(lpMsg->Type) == true)
		{
			// the open slots (0xFE) of the request; none, or no request sockets: the slot count of the item (1403C1BD3)
			if (bNoSocket == false)
			{
				for (int i = 0; i < 5; i++)
				{
					if (lpMsg->SocketOption[i] == 0xFE)
					{
						SocketSlotCount++;
					}
				}
			}

			if (SocketSlotCount == 0)
			{
				SocketSlotCount = g_SocketOptionSystem.GetMakeSocketSlotCount(lpMsg->Type);
			}

			g_Log.Add("[SocketItem] Drop Socket Item ( Socket Slot : %d ) - %s, [%d,%d,%d,%d], Serial : %I64d, ItemCode : %d, Level : %d, MapNumber : %d(%d/%d)",
				SocketSlotCount, ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->m_Number, lpMsg->Type, lpMsg->Level,
				iDropMapNumber, lpMsg->x, lpMsg->y);

			SocketOptionIndex = 0xFF;

			for (int i = 0; i < 5; i++)
			{
				SocketOption[i] = (i < SocketSlotCount) ? 0xFE : 0xFF;
			}
		}

		else if (g_PentagramSystem.IsKindPentagram(lpMsg->Type) == true)
		{
			// the open slots of the request; none, or no request sockets: new ones (1403C1D30 / 1403C1D9C)
			BYTE btEnableSlot[5] = { 0, 0, 0, 0, 0 };

			if (bNoSocket == false)
			{
				for (int i = 0; i < 5; i++)
				{
					btEnableSlot[i] = (lpMsg->SocketOption[i] == 0xFE) ? 1 : 0;

					if (btEnableSlot[i] != 0)
					{
						SocketSlotCount++;
					}
				}
			}

			if (SocketSlotCount == 0)
			{
				SocketSlotCount = g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, lpMsg->Type);
			}

			g_Log.Add("[PentagramItem] Drop Pentagram Item ( Socket Slot : %d ) - %s, [%d,%d,%d,%d], Serial : %I64d, ItemCode : %d, Level : %d, MapNumber : %d(%d/%d)",
				SocketSlotCount, ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->m_Number, lpMsg->Type, lpMsg->Level,
				iDropMapNumber, lpMsg->x, lpMsg->y);

			SocketOptionIndex = lpMsg->MainAttribute;

			for (int k = 0; k < 5; k++)
			{
				SocketOption[k] = (btEnableSlot[k] != 0) ? 0xFE : 0xFF;
			}
		}

		else if (g_CMuunSystem.IsMuunItem(lpMsg->Type) == true)
		{
			int nMuunRank = g_CMuunSystem.GetMuunRankOfMuunInfo(lpMsg->Type);
			SocketOptionIndex = (BYTE)nMuunRank;
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));

			g_Log.Add("[MuunSystem] Drop Muun Item (Muun Rank : %d[%d]) - %s, [%d,%d,%d,%d], Serial : %I64d, ItemCode : %d, Level : %d, MapNumber : %d(%d/%d)",
				nMuunRank, SocketOptionIndex, ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->m_Number, lpMsg->Type,
				lpMsg->Level, iDropMapNumber, lpMsg->x, lpMsg->y);
		}

		else if (g_CMuunSystem.IsStoneofEvolution(lpMsg->Type) == true)
		{
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));

			g_Log.Add("[MuunSystem] Drop Stone of Evolution Item - %s, [%d,%d,%d,%d], Serial : %I64d, ItemCode : %d, Level : %d, MapNumber : %d(%d/%d)",
				ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->m_Number, lpMsg->Type, lpMsg->Level, iDropMapNumber,
				lpMsg->x, lpMsg->y);
		}

		else if (g_PentagramSystem.IsErrtel(lpMsg->Type) == true || g_ArtifactSystem.IsArtifactItem(lpMsg->Type) == true)	// 1403C2057 / 1403C206F
		{
			SocketOptionIndex = lpMsg->MainAttribute;
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
		}

		else if (g_PentagramSystem.IsMithril(lpMsg->Type) == true)	// 1403C2087: no sockets
		{
			SocketOptionIndex = lpMsg->MainAttribute;
		}

		else if (g_WingCoreSystem.IsCoreWing(lpMsg->Type) == true)	// 1403C20A5
		{
			// the open slots of the request; none, or no request sockets: the core slot open (1403C2140)
			BYTE btEnableSlot[5] = { 0, 0, 0, 0, 0 };

			if (bNoSocket == false)
			{
				for (int i = 0; i < 5; i++)
				{
					btEnableSlot[i] = (lpMsg->SocketOption[i] == 0xFE) ? 1 : 0;

					if (btEnableSlot[i] != 0)
					{
						SocketSlotCount++;
					}
				}
			}

			if (SocketSlotCount == 0)
			{
				btEnableSlot[0] = 1;
				SocketSlotCount = 1;
			}

			g_Log.Add("[Wing5thItem] Drop Wing5th Item ( Socket Slot : %d ) - %s, [%d,%d,%d,%d], Serial : %I64d, ItemCode : %d, Level : %d, MapNumber : %d(%d/%d)",
				SocketSlotCount, ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->m_Number, lpMsg->Type, lpMsg->Level,
				iDropMapNumber, lpMsg->x, lpMsg->y);

			SocketOptionIndex = 0xFF;

			for (int k = 0; k < 5; k++)
			{
				SocketOption[k] = (btEnableSlot[k] != 0) ? 0xFE : 0xFF;
			}
		}

		else if (g_WingCoreSystem.IsWingCoreItem(lpMsg->Type) == true)	// 1403C2237: the sockets of the request, no main attribute
		{
			SocketOptionIndex = 0xFF;
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
		}

		else if (bNoSocket == true)
		{
			memset(SocketOption, 0xFF, sizeof(SocketOption));
		}

		else	// the options the item carries in its socket bytes (the 9.5 drop cleared them)
		{
			memcpy(SocketOption, lpMsg->SocketOption, sizeof(SocketOption));
		}

		int iItemCount = MapC[mapnumber].MonsterItemDrop(lpMsg->Type, lpMsg->Level, lpMsg->Dur, lpMsg->x,
			lpMsg->y, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3, lpMsg->NewOption, lpMsg->SetOption,
			lootindex, lpMsg->m_Number, 0, SocketOption, SocketOptionIndex, lpMsg->lDuration);

		if ( iItemCount != -1 )
		{
			memcpy(MapC[mapnumber].m_cItem[iItemCount].m_ExtOption, lpMsg->OptSlot, sizeof(MapC[mapnumber].m_cItem[iItemCount].m_ExtOption));	// S22 options / Horn Crystal count
			MapC[mapnumber].m_cItem[iItemCount].m_iDropID = lpMsg->iDropID;	// dump MapClass::MonsterItemDrop a19

			// dump 1403C2396..1403C2675: the times of the dropped item, the first case that matches. The 9.5 Illusion Temple times of
			// (14,64) / (12,15) are not in the dump
			if ( GetItemKindA(lpMsg->Type) != ITEM_KIND_A_MUUN_INVENTORY_ITEM && lpMsg->lDuration > 0 )
			{
				// 14050B190: a period item (not a Muun inventory item) disappears and can be looted by anyone after 180 seconds
				MapC[mapnumber].m_cItem[iItemCount].m_Time = GetTickCount() + 180000;
				MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount() + 180000;
			}
			else if ( iRetMapNumber >= 238 && iRetMapNumber <= 245)
			{
				MapC[mapnumber].m_cItem[iItemCount].m_Time = GetTickCount() + 300000;
				MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount() + 20000;
			}
			else if ( iRetMapNumber >= 246 && iRetMapNumber <= 253)
			{
				MapC[mapnumber].m_cItem[iItemCount].m_Time = GetTickCount() + 900000;
				MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount() + 10000;

				int iBridgeIndex = g_BloodCastle.GetBridgeIndex(mapnumber);

				g_BloodCastle.SetQuestItemSerialNumber(iBridgeIndex, lpMsg->m_Number);	// dump 1403C24EC
			}
			else if ( g_CMuunSystem.IsMuunItem(lpMsg->Type) == true )	// dump 1403C2501 (140552A70)
			{
				MapC[mapnumber].m_cItem[iItemCount].m_Time = GetTickCount() + 120000;
				MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount() + 180000;
			}
			else if ( (mapnumber >= MAP_INDEX_ILLUSIONTEMPLE1 && mapnumber <= MAP_INDEX_ILLUSIONTEMPLE5) || mapnumber == MAP_INDEX_ILLUSIONTEMPLE7 ||
				mapnumber == MAP_INDEX_ILLUSIONTEMPLE8 )	// dump 1403C2561 / 1403C256F
			{
				if ( lpMsg->Type == ITEMGET(14,223) )	// dump 1403C257D: the Illusion Temple relic
				{
					MapC[mapnumber].m_cItem[iItemCount].m_Time = GetTickCount() + 1800000;
					MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount() + 30000;
				}
			}
			else if ( MapC[mapnumber].m_cItem[iItemCount].m_iDropID != -1 )	// dump 1403C260B: a CharacterItemDrop item
			{
				MapC[mapnumber].m_cItem[iItemCount].m_Time = GetTickCount() + 30000;
				MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount() + 15000;
			}

			else	// dump 1403C2657..1403C26EA: the MapAttribute.xml times of the map again, any item (-1 keeps the item ones)
			{
				int iLootTime = g_MapAttr.GetItemLootingTime(mapnumber);
				int iDisappearTime = g_MapAttr.GetItemDisappearTime(mapnumber);

				if ( iLootTime > -1 )
				{
					MapC[mapnumber].m_cItem[iItemCount].m_LootTime = GetTickCount() + iLootTime * 1000;
				}

				if ( iDisappearTime > -1 )
				{
					MapC[mapnumber].m_cItem[iItemCount].m_Time = GetTickCount() + iDisappearTime * 1000;
				}
			}
		}

		else	// dump 1403C272C: the drop failed
		{
			g_Log.AddC(TColor::Red, "ItemDrop Fail (%d) (%d %d %d)", lpMsg->Type, iDropMapNumber, lpMsg->x, lpMsg->y);
		}

		// dump 1403C27A5..1403C2A27: the flags of ItemCreateRecvLogExOption; the format reads 7 of them and then the option 7 flag as Set (the
		// dump passes the 11 flags and the set option)
		BYTE ExOption[MAX_EXOPTION_SIZE];
		ItemCreateRecvLogExOption(ExOption, lpMsg);

		g_Log.Add("Item Drop [%d][%d][%d] : serial:%I64d [%s][%d][%d][%d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set:[%d]",
			iDropMapNumber, lpMsg->x, lpMsg->y, lpMsg->m_Number, ItemAttribute[lpMsg->Type].Name, lpMsg->Level, lpMsg->Op1, lpMsg->Op2, lpMsg->Op3,
			ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7]);
		
	}
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Item Move Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 0x53
 */






// S22 IGC.GameServer_R_dump.exe sub_1403C3640 supplies the native52-byte prefix fields; local paired extension is56 bytes, Name11 and SkillKey20.
// Local SDK integration reads the existing character PlayGuide fields after validated role/data binding; native packet padding is zeroed.
// Local paired-contract correction: main sub_1023D1D/sub_160D2C3 requires41 bytes; persist its seven existing preference bytes through GS/DS56/64.
void DGOptionDataSend(int aIndex, char* szName, BYTE* KeyBuffer, BYTE GO, BYTE Qk, BYTE Wk, BYTE Ek, BYTE ChatWnd, BYTE Rk, int QWER, BYTE Transform, BYTE SwitchModeTime, BYTE ScreenRefreshTime, const BYTE* MenuOrder)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData == NULL)
	{
		return;
	}

	SDHP_SKILLKEYDATA pMsg{};

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0x60;
	pMsg.h.size = sizeof(pMsg);
	memcpy(pMsg.Name, szName, sizeof(pMsg.Name));
	memcpy(pMsg.SkillKeyBuffer, KeyBuffer, sizeof(pMsg.SkillKeyBuffer));
	pMsg.GameOption = GO;
	pMsg.QkeyDefine = Qk;
	pMsg.WkeyDefine = Wk;
	pMsg.EkeyDefine = Ek;
	pMsg.ChatWindow = ChatWnd;
	pMsg.RkeyDefine = Rk;
	pMsg.QWERLevelDefine = QWER;
	pMsg.EnableTransformMode = Transform;
	pMsg.PlayGuideLv = lpObj->m_PlayerData->m_wPlayGuideLv;
	pMsg.PlayGuideCK = lpObj->m_PlayerData->m_bPlayGuideCK;
	pMsg.SwitchModeTime = SwitchModeTime;
	pMsg.ScreenRefreshTime = ScreenRefreshTime;
	memcpy(pMsg.MenuOrder, MenuOrder, sizeof(pMsg.MenuOrder));

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}



// S22 IGC.GameServer_R_dump.exe sub_1403C3710. Local correction: validate the reply before applying character settings.
// Local paired-contract correction: main sub_1023D1D/sub_160D2C3 requires41 bytes; persist its seven existing preference bytes through GS/DS56/64.
void DGOptionDataRecv(SDHP_SKILLKEYDATA_SEND* lpMsg)
{
	if (lpMsg->h.c != 0xC1 || lpMsg->h.size < sizeof(*lpMsg) || lpMsg->h.headcode != 0x60 || ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (strncmp(lpObj->Name, lpMsg->Name, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	GSProtocol.GCSkillKeySend(lpObj->m_Index, lpMsg->SkillKeyBuffer, lpMsg->GameOption, lpMsg->QkeyDefine, lpMsg->WkeyDefine, lpMsg->EkeyDefine,
							  lpMsg->ChatWindow, lpMsg->RkeyDefine, lpMsg->QWERLevelDefine, lpMsg->SwitchModeTime, lpMsg->ScreenRefreshTime, lpMsg->MenuOrder);
	lpObj->m_PlayerData->m_EnableUseChangeSkin = lpMsg->EnableTransformMode;
	gObjViewportListProtocolCreate(lpObj);

	// Native1403C3811/1403C3827 store persisted values only; no PlayGuide UI notifier is established here.
	lpObj->m_PlayerData->m_wPlayGuideLv = lpMsg->PlayGuideLv;
	lpObj->m_PlayerData->m_bPlayGuideCK = lpMsg->PlayGuideCK != 0;
}

void DGMoveOtherServer(SDHP_CHARACTER_TRANSFER_RESULT * lpMsg)
{
	if ( !gObjIsConnectedGP(lpMsg->Number))
	{
		g_Log.AddC(TColor::Red,  "error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->Number];

	if ( lpMsg->Result != 0 )
	{
		PMSG_DEFRESULT pResult;

		PHeadSetB((LPBYTE)&pResult, 0x99, sizeof(pResult));
		pResult.result = 1;

		IOCP.DataSend(lpMsg->Number, (LPBYTE)&pResult, pResult.h.size);

		g_Log.Add("[CharTrasfer] Fail [%s][%s] (%d)",
			lpObj->AccountID, lpObj->Name, lpMsg->Result);
		
		lpObj->m_MoveOtherServer = 0;
		
		GSProtocol.GCServerMsgStringSend("???? ????? change@webzen.co.kr?? ?????? ??ñ??????",lpObj->m_Index, 1);
		// Deathway translation here
		return;
	}

	g_Log.Add("[CharTrasfer] Success [%s][%s] (%d)",
		lpObj->AccountID, lpObj->Name, lpMsg->Result);

	GSProtocol.GCServerMsgStringSend("?????? ???????.", lpObj->m_Index, 1);// Deathway translation here
	GSProtocol.GCServerMsgStringSend("???? ?????? ????????ñ? ??????.", lpObj->m_Index, 1);// Deathway translation here
	GJSetCharacterInfo(lpObj, lpObj->m_Index, 0);
	lpObj->LoadWareHouseInfo = false;
	gObjCloseSet(lpMsg->Number, 2);
	lpObj->m_MoveOtherServer = 0;
}

#pragma pack (1)
struct Request_PetItem_Info	// 16 bytes (dump 1403C3A15..1403C3A46)
{
	BYTE nPos;	// 0
	BYTE btPad1[7];
	UINT64 nSerial;	// 8
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Request Pet Info Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC2
 *	HeadCode  : 0x56
 *	BASE PACKET - Complete with Request_PetItem_Info
 */
struct SDHP_REQUEST_PETITEM_INFO	// 0x1C bytes (dump 1403C39B0 / 1403C3AD6..1403C3B88; DS dump 140017CA0)
{
	PWMSG_HEAD h;	// 0
	char AccountID[MAX_ACCOUNT_LEN];	// 4 (DS echoes +4..+0xD back in the answer)
	BYTE btPad14[2];	// 0x0E, 0
	int Number;	// 0x10 user index (echoed by the DS)
	BYTE InvenType;	// 0x14
	BYTE nCount;	// 0x15
	WORD ServerType;	// 0x16 1 = battle core
	WORD ServerCode;	// 0x18 battle core: home world server code, else GameServerCode / 20
	BYTE btPad26[2];	// 0x1A
};
#pragma pack ()
static_assert(sizeof(Request_PetItem_Info) == 16, "Request_PetItem_Info must be 16 bytes");
static_assert(sizeof(SDHP_REQUEST_PETITEM_INFO) == 0x1C, "SDHP_REQUEST_PETITEM_INFO must be 0x1C bytes");

void gObjRequestPetItemInfo(int aIndex, int inventype)
{
	LPOBJ lpObj = &gObj[aIndex];
	char pbuffer[4096];
	int lofs = sizeof(SDHP_REQUEST_PETITEM_INFO);
	int founditemcount = 0;
	Request_PetItem_Info petIteminfo;

	if ( inventype == 0 )
	{
		for ( int n=0;n<INVENTORY_SIZE;n++)
		{
			if ( lpObj->pInventory[n].IsItem() )
			{
				if ( ChaosMixGetPetItemType(lpObj->pInventory[n].m_Type) != -1 )	// dump 1403C3A22: every pet item (1406BE960)
				{
					founditemcount++;
					petIteminfo.nPos = n;
					petIteminfo.nSerial = lpObj->pInventory[n].m_Number;
					memcpy(&pbuffer[lofs], &petIteminfo, sizeof(petIteminfo));
					lofs +=sizeof(petIteminfo);
				}
			}
		}
	}
	else if ( inventype == 1 )
	{
		for ( int n=0;n<WAREHOUSE_SIZE;n++)
		{
			if ( lpObj->pWarehouse[n].IsItem() )
			{
				if ( ChaosMixGetPetItemType(lpObj->pWarehouse[n].m_Type) != -1 )	// dump 1403C3A8D
				{
					founditemcount++;
					petIteminfo.nPos = n;
					petIteminfo.nSerial = lpObj->pWarehouse[n].m_Number;
					memcpy(&pbuffer[lofs], &petIteminfo, sizeof(petIteminfo));
					lofs +=sizeof(petIteminfo);
				}
			}
		}
	}
	
	if ( founditemcount )
	{
		SDHP_REQUEST_PETITEM_INFO pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		// the dump (1403C3AD8) also adds the header twice to the size (lofs already includes it)
		pMsg.h.set((LPBYTE)&pMsg, 0x56, lofs + sizeof(pMsg));
		memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
		pMsg.Number = aIndex;
		pMsg.InvenType = inventype;
		pMsg.nCount = founditemcount;
		pMsg.ServerType = g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? TRUE : FALSE;

		if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )	// dump 1403C3B13
		{
			pMsg.ServerCode = lpObj->m_PlayerData->m_nServerCodeOfHomeWorld;
		}
		else
		{
			pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
		}

		memcpy(pbuffer, &pMsg, sizeof(pMsg));
		wsDataCli.DataSend((PCHAR)pbuffer, lofs+sizeof(pMsg));
	}
}		

#pragma pack (1)
struct Recv_PetItem_Info	// 32 bytes (dump 1403C3C90..1403C3CCC)
{
	BYTE nPos;	// 0
	BYTE btPad1[7];
	UINT64 nSerial;	// 8
	BYTE Level;	// 0x10
	BYTE btPad17[7];
	UINT64 Exp;	// 0x18
};

struct SDHP_RECV_PETITEM_INFO	// DS -> GS C2:56, 0x18 bytes + entries (dump 1403C3BC0; DS dump 140017CA0)
{
	PWMSG_HEAD h;	// 0
	char AccountID[MAX_ACCOUNT_LEN];	// 4
	BYTE btPad14[2];	// 0x0E
	int Number;	// 0x10
	BYTE InvenType;	// 0x14
	BYTE nCount;	// 0x15
	BYTE btPad22[2];	// 0x16
};
#pragma pack ()
static_assert(sizeof(Recv_PetItem_Info) == 32, "Recv_PetItem_Info must be 32 bytes");
static_assert(sizeof(SDHP_RECV_PETITEM_INFO) == 0x18, "SDHP_RECV_PETITEM_INFO must be 0x18 bytes");

void DGRecvPetItemInfo(LPBYTE lpData)
{
	SDHP_RECV_PETITEM_INFO* lpMsg = (SDHP_RECV_PETITEM_INFO *)lpData;
	Recv_PetItem_Info* pPetItemInfo = (Recv_PetItem_Info *)(lpData + sizeof(SDHP_RECV_PETITEM_INFO));
	int aIndex = lpMsg->Number;
	char szAccountId[MAX_ACCOUNT_LEN+1];
	szAccountId[MAX_ACCOUNT_LEN]=0;

	memcpy(szAccountId, lpMsg->AccountID, MAX_ACCOUNT_LEN);
	
	if ( !gObjIsAccontConnect(aIndex, szAccountId))
	{
		g_Log.AddC(TColor::Red,  "Request to receive petitem infomation doesn't match the user %s", szAccountId);
		IOCP.CloseClient(aIndex);
		
		return;
	}

	if ( lpMsg->InvenType == 0 )
	{
		BOOL ReCalc = 0;

		for ( int n=0;n<lpMsg->nCount;n++)
		{
			if ( pPetItemInfo[n].nPos < INVETORY_WEAR_SIZE )
			{
				ReCalc = 1;
			}

			if ( gObj[aIndex].pInventory[pPetItemInfo[n].nPos].IsItem() )
			{
				if ( gObj[aIndex].pInventory[pPetItemInfo[n].nPos].m_Number == pPetItemInfo[n].nSerial )
				{
					gObj[aIndex].pInventory[pPetItemInfo[n].nPos].SetPetItemInfo(pPetItemInfo[n].Level, pPetItemInfo[n].Exp);
				}
			}
		}

		if ( ReCalc != FALSE )
		{
			gObjCalCharacter.CalcCharacter(aIndex);
		}
	}
	else if ( lpMsg->InvenType == 1 )
	{
		for ( int n=0;n<lpMsg->nCount;n++)
		{

			if ( gObj[aIndex].pWarehouse[pPetItemInfo[n].nPos].IsItem() )
			{
				if ( gObj[aIndex].pWarehouse[pPetItemInfo[n].nPos].m_Number == pPetItemInfo[n].nSerial )
				{
					gObj[aIndex].pWarehouse[pPetItemInfo[n].nPos].SetPetItemInfo(pPetItemInfo[n].Level, pPetItemInfo[n].Exp);
				}
			}
		}

	}
}

struct Save_PetItem_Info	// 0x18 bytes (dump 1403C3EA9..1403C3EBF, natural alignment)
{
	UINT64 nSerial;	// 0
	BYTE Level;	// 8
	UINT64 Exp;	// 0x10
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu PetInfo Save Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC2
 *	HeadCode  : 0x55
 *	BASE PACKET - Complete with Save_PetItem_Info
 */
struct SDHP_SAVE_PETITEM_INFO	// C2:57, 0x0A bytes + 0x18 per entry (dump 1403C3D90, DS dump 140017F40)
{
	PWMSG_HEAD h;
	BYTE nCount;	// 4
	WORD ServerType;	// 6
	WORD ServerCode;	// 8
};
static_assert(sizeof(Save_PetItem_Info) == 0x18, "Save_PetItem_Info must be 0x18 bytes");
static_assert(sizeof(SDHP_SAVE_PETITEM_INFO) == 0x0A, "SDHP_SAVE_PETITEM_INFO must be 0x0A bytes");

void gObjSavePetItemInfo(int aIndex, int inventype)
{
	LPOBJ lpObj = &gObj[aIndex];
	char pbuffer[4096];
	int lofs = sizeof(SDHP_SAVE_PETITEM_INFO);
	int founditemcount = 0;
	Save_PetItem_Info petIteminfo;

	if ( inventype == 0 )
	{
		for ( int n=0;n<INVENTORY_SIZE;n++)
		{
			if ( lpObj->pInventory[n].IsItem() )
			{
				if ( ChaosMixGetPetItemType(lpObj->pInventory[n].m_Type) != -1 )	// dump 1403C3E2B: every pet item (1406BE960)
				{
					if ( lpObj->pInventory[n].m_IsLoadPetItemInfo != FALSE )
					{
						founditemcount++;
						petIteminfo.nSerial = lpObj->pInventory[n].m_Number;
						petIteminfo.Level = lpObj->pInventory[n].m_PetItem_Level;
						petIteminfo.Exp = lpObj->pInventory[n].m_PetItem_Exp;

						g_Log.Add("[%s][%s][PI][%d,%s]serial:[%d] Level:%d Exp:%I64d",
							lpObj->AccountID, lpObj->Name, n, lpObj->pInventory[n].GetName(),petIteminfo.nSerial,
							petIteminfo.Level, petIteminfo.Exp);

						memcpy(&pbuffer[lofs], &petIteminfo, sizeof(petIteminfo));
						lofs += sizeof(petIteminfo);
					}
				}
			}
		}
	}
	else if ( inventype == 1 )
	{
		for ( int n=0;n<WAREHOUSE_SIZE;n++)
		{
			if ( lpObj->pWarehouse[n].IsItem() )
			{
				if ( ChaosMixGetPetItemType(lpObj->pWarehouse[n].m_Type) != -1 )	// dump 1403C3F1B
				{
					if ( lpObj->pWarehouse[n].m_IsLoadPetItemInfo != FALSE )
					{
						founditemcount++;
						petIteminfo.nSerial = lpObj->pWarehouse[n].m_Number;
						petIteminfo.Level = lpObj->pWarehouse[n].m_PetItem_Level;
						petIteminfo.Exp = lpObj->pWarehouse[n].m_PetItem_Exp;

						g_Log.Add("[%s][%s][PW][%d,%s]serial:[%d] Level:%d Exp:%I64d",
							lpObj->AccountID, lpObj->Name, n, lpObj->pWarehouse[n].GetName(),petIteminfo.nSerial,
							petIteminfo.Level, petIteminfo.Exp);

						memcpy(&pbuffer[lofs], &petIteminfo, sizeof(petIteminfo));
						lofs += sizeof(petIteminfo);
					}
				}
			}
		}
	}

	if ( founditemcount )
	{
		SDHP_SAVE_PETITEM_INFO pMsg;

		pMsg.h.set((LPBYTE)&pMsg, 0x57, lofs+sizeof(pMsg));
		pMsg.nCount = founditemcount;
		pMsg.ServerType = g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? TRUE : FALSE;

		if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
		{
			pMsg.ServerCode = lpObj->m_PlayerData->m_nServerCodeOfHomeWorld;
		}

		else
		{
			pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
		}

		memcpy(pbuffer, &pMsg, sizeof(pMsg));

		wsDataCli.DataSend(pbuffer, lofs+sizeof(pMsg));
	}
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_OWNERGUILDMASTER
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
};

//00434180 - identical
void GS_GDReqOwnerGuildMaster(int iMapSvrGroup, int aIndex)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_OWNERGUILDMASTER pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x01, sizeof(CSP_REQ_OWNERGUILDMASTER));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_NPCBUY
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iNpcNumber;	// C
	int iNpcIndex;	// 10
	int iNpcDfLevel;	// 14
	int iNpcRgLevel;	// 18
	int iNpcMaxHp;	// 1C
	int iNpcHp;	// 20
	BYTE btNpcX;	// 24
	BYTE btNpcY;	// 25
	BYTE btNpcDIR;	// 26
	int iBuyCost;	// 28
};

//00434220 - identical
void GS_GDReqCastleNpcBuy(int iMapSvrGroup, int aIndex, int iNpcNumber, int iNpcIndex, int iNpcDfLevel, int iNpcRgLevel, int iNpcMaxHP, int iNpcHP, BYTE btNpcX, BYTE btNpcY, BYTE btNpcDIR, int iBuyCost)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_NPCBUY pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x03, sizeof(CSP_REQ_NPCBUY));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	pMsg.iNpcNumber = iNpcNumber;
	pMsg.iNpcIndex = iNpcIndex;
	pMsg.iNpcDfLevel = iNpcDfLevel;
	pMsg.iNpcRgLevel = iNpcRgLevel;
	pMsg.iNpcMaxHp = iNpcMaxHP;
	pMsg.iNpcHp = iNpcHP;
	pMsg.btNpcX = btNpcX;
	pMsg.btNpcY = btNpcY;
	pMsg.btNpcDIR = btNpcDIR;
	pMsg.iBuyCost = iBuyCost;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_NPCREPAIR
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iNpcNumber;	// C
	int iNpcIndex;	// 10
	int iRepairCost;	// 14
};

//00434310 - identical
void GS_GDReqCastleNpcRepair(int iMapSvrGroup, int aIndex, int iNpcNumber, int iNpcIndex, int iRepairCost)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_NPCREPAIR pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x04, sizeof(CSP_REQ_NPCREPAIR));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	pMsg.iNpcNumber = iNpcNumber;
	pMsg.iNpcIndex = iNpcIndex;
	pMsg.iRepairCost = iRepairCost;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_NPCUPGRADE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iNpcNumber;	// C
	int iNpcIndex;	// 10
	int iNpcUpType;	// 14
	int iNpcUpValue;	// 18
	int iNpcUpIndex;	// 1C
};

void GS_GDReqCastleNpcUpgrade(int iMapSvrGroup, int aIndex, int iNpcNumber, int iNpcIndex, int iNpcUpType, int iNpcUpValue, int iNpcUpIndex)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_NPCUPGRADE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x05, sizeof(CSP_REQ_NPCUPGRADE));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	pMsg.iNpcNumber = iNpcNumber;
	pMsg.iNpcIndex = iNpcIndex;
	pMsg.iNpcUpType = iNpcUpType;
	pMsg.iNpcUpValue = iNpcUpValue;
	pMsg.iNpcUpIndex = iNpcUpIndex;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_TAXINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 3
	int iIndex;	// 8
};

void GS_GDReqTaxInfo(int iMapSvrGroup, int aIndex)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_TAXINFO pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x06, sizeof(CSP_REQ_TAXINFO));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_TAXRATECHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iTaxKind;	// C
	int iTaxRate;	// 10
};

void GS_GDReqTaxRateChange( int iMapSvrGroup, int aIndex, int iTaxType, int iTaxRate)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_TAXRATECHANGE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x07, sizeof(CSP_REQ_TAXRATECHANGE));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	pMsg.iTaxRate = iTaxRate; 
	pMsg.iTaxKind = iTaxType;
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_MONEYCHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iMoneyChanged;	// C
};

void GS_GDReqCastleMoneyChange(int iMapSvrGroup, int aIndex,int iMoneyChange)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_MONEYCHANGE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x08, sizeof(CSP_REQ_MONEYCHANGE));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	pMsg.iMoneyChanged = iMoneyChange;
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_SDEDCHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	WORD wStartYear;	// C
	BYTE btStartMonth;	// E
	BYTE btStartDay;	// F
	WORD wEndYear;	// 10
	BYTE btEndMonth;	// 12
	BYTE btEndDay;	// 13
};

void GS_GDReqSiegeDateChange(int iMapSvrGroup, int aIndex,WORD wStartYear, BYTE btStartMonth, BYTE btStartDay, WORD wEndYear, BYTE btEndMonth, BYTE btEndDay)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_SDEDCHANGE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x09, sizeof(CSP_REQ_SDEDCHANGE));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	pMsg.wStartYear = wStartYear;
	pMsg.btStartMonth = btStartMonth;
	pMsg.btStartDay = btStartDay;
	pMsg.wEndYear = wEndYear;
	pMsg.btEndMonth = btEndMonth;
	pMsg.btEndDay = btEndDay;
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_GUILDREGINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szGuildName[8];	// C
};

void GS_GDReqGuildMarkRegInfo(int iMapSvrGroup, int aIndex)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_GUILDREGINFO pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x0A, sizeof(CSP_REQ_GUILDREGINFO));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	memcpy(pMsg.szGuildName, gObj[aIndex].m_PlayerData->GuildName, 8);
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_SIEGEENDCHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	BOOL bIsSiegeEnded;	// 8
};

void GS_GDReqSiegeEndedChange(int iMapSvrGroup, BOOL bIsSiegeEnded)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_SIEGEENDCHANGE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x0B, sizeof(CSP_REQ_SIEGEENDCHANGE));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.bIsSiegeEnded = bIsSiegeEnded;
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLEOWNERCHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	BOOL bIsCastleOccupied;	// 8
	char szOwnerGuildName[8];	// C
};

void GS_GDReqCastleOwnerChange( int iMapSvrGroup, BOOL bIsCastleOccupied, char* lpszGuildName)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( lpszGuildName == NULL )
	{
		return;
	}

	CSP_REQ_CASTLEOWNERCHANGE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x0C, sizeof(CSP_REQ_CASTLEOWNERCHANGE));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.bIsCastleOccupied = bIsCastleOccupied;
	memcpy(pMsg.szOwnerGuildName, lpszGuildName, 8);
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_REGATTACKGUILD
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szEnemyGuildName[8];	// C
};

void GS_GDReqRegAttackGuild( int iMapSvrGroup, int aIndex)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_REGATTACKGUILD pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x0D, sizeof(CSP_REQ_REGATTACKGUILD));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	memcpy(pMsg.szEnemyGuildName, gObj[aIndex].m_PlayerData->GuildName, 8);
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLESIEGEEND
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
};

void GS_GDReqRestartCastleState( int iMapSvrGroup)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_CASTLESIEGEEND pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x0E, sizeof(CSP_REQ_CASTLESIEGEEND));
	pMsg.wMapSvrNum = iMapSvrGroup;
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

#define MAX_MULTICAST_NOTICE_LANG	6

#pragma pack (1)
// S22 multi-language notice (0x610 bytes): PMSG_NOTICE header + one 256-byte text per language.
// dump 14064D290 sets the default properties, 14064CE80 writes the text of one language,
// 14064CF80 / 14064D1E0 send the text of each user's language as a 0x0D notice.
struct MULTICAST_LANG_NOTICE
{
	PBMSG_HEAD h;	// 0 (not used)
	BYTE type;	// 3
	BYTE btCount;	// 4
	BYTE btPad5;
	WORD wDelay;	// 6
	DWORD dwColor;	// 8
	BYTE btSpeed;	// 0x0C
	char Notice[MAX_MULTICAST_NOTICE_LANG][256];	// 0x0D
	BYTE btPad1549[3];	// 0x60D
};

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer -> GameServer (the DS forwards it as is)
 *  Code      : 0xC2
 *	HeadCode  : 0x80
 *	SubCode   : 0x0F
 *	dump 1403C4770 (send) / 1403C5600 (receive), DS dump 140019170
 */
struct CSP_REQ_MAPSVRMULTICAST	// 0x618 bytes
{
	PWMSG_HEAD2 h;	// 0
	BYTE btPad5;
	WORD wMapSvrNum;	// 6
	MULTICAST_LANG_NOTICE Notice;	// 8 (0x610 bytes)
};
#pragma pack ()
static_assert(sizeof(MULTICAST_LANG_NOTICE) == 0x610, "MULTICAST_LANG_NOTICE must be 0x610 bytes");
static_assert(sizeof(CSP_REQ_MAPSVRMULTICAST) == 0x618, "CSP_REQ_MAPSVRMULTICAST must be 0x618 bytes");

// a text that is not from Lang: the same text in every language slot
void GS_GDReqMapSvrMsgMultiCast( int iMapSvrGroup,char * lpszMsgText)
{
	if ( lpszMsgText == NULL )
	{
		return;
	}

	NOTICE_LANG Notice;
	memset(&Notice, 0, sizeof(Notice));

	for (int i = 0; i < MAX_NOTICE_LANG; i++)
	{
		strncpy(Notice.szNotice[i], lpszMsgText, sizeof(Notice.szNotice[i]) - 1);
	}

	GS_GDReqMapSvrMsgMultiCastNotice(iMapSvrGroup, &Notice);
}

void GS_GDReqMapSvrMsgMultiCastLang(int iMapSvrGroup, int iTextID, ...)
{
	NOTICE_LANG Notice;

	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(&Notice, 0, iTextID, pArguments);
	va_end(pArguments);

	GS_GDReqMapSvrMsgMultiCastNotice(iMapSvrGroup, &Notice);
}

// dump 1403C4770: the notice block (14064D290 default properties, 14064CE80 one text per language) to the DataServer,
// which forwards it to every GameServer of the map server group
void GS_GDReqMapSvrMsgMultiCastNotice(int iMapSvrGroup, NOTICE_LANG * lpNotice)
{
	if ( iMapSvrGroup < 0 || lpNotice == NULL )
	{
		return;
	}

	CSP_REQ_MAPSVRMULTICAST pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x0F, sizeof(CSP_REQ_MAPSVRMULTICAST));
	pMsg.wMapSvrNum = iMapSvrGroup;

	// default notice properties (dump 14064D290): type 0, count 1, delay 0, color FF50C8FF, speed 20
	pMsg.Notice.type = 0;
	pMsg.Notice.btCount = 1;
	pMsg.Notice.wDelay = 0;
	pMsg.Notice.dwColor = _ARGB(255, 255, 200, 80);
	pMsg.Notice.btSpeed = 20;

	for (int i = 0; i < MAX_MULTICAST_NOTICE_LANG && i < MAX_NOTICE_LANG; i++)
	{
		strncpy(pMsg.Notice.Notice[i], lpNotice->szNotice[i], sizeof(pMsg.Notice.Notice[i]) - 1);
	}

	wsDataCli.DataSend((char*)&pMsg, sizeof(pMsg));
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_GUILDREGMARK
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szGuildName[8];	// C
	int iItemPos;	// 14
};

void GS_GDReqRegGuildMark( int iMapSvrGroup, int aIndex, int iItemPos)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_GUILDREGMARK pMsg;

	pMsg.h.set((LPBYTE)&pMsg,0x80,0x10, sizeof(CSP_REQ_GUILDREGMARK));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	pMsg.iItemPos = iItemPos;
	memcpy(&pMsg.szGuildName,gObj[aIndex].m_PlayerData->GuildName,sizeof(pMsg.szGuildName));
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_GUILDSETGIVEUP
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szGuildName[8];	// C
	BOOL bIsGiveUp;	// 14
};

void GS_GDReqGuildSetGiveUp( int iMapSvrGroup, int aIndex, BOOL bIsGiveUp)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( ObjectMaxRange(aIndex) == FALSE )
	{
		return;
	}

	CSP_REQ_GUILDSETGIVEUP pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x12, sizeof(CSP_REQ_GUILDSETGIVEUP));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;
	pMsg.bIsGiveUp = bIsGiveUp;
	memcpy(pMsg.szGuildName, gObj[aIndex].m_PlayerData->GuildName, 8);
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_NPCREMOVE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iNpcNumber;	// 8
	int iNpcIndex;	// C
};

void GS_GDReqNpcRemove(int iMapSvrGroup, int iNpcNumber, int iNpcIndex)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_NPCREMOVE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x16, sizeof(CSP_REQ_NPCREMOVE));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iNpcNumber = iNpcNumber;
	pMsg.iNpcIndex = iNpcIndex;
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLESTATESYNC
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iCastleState;	// 8
	int iTaxRateChaos;	// C
	int iTaxRateStore;	// 10
	int iTaxHuntZone;	// 14
	char szOwnerGuildName[8];	// 18
};

void GS_GDReqCastleStateSync( int iMapSvrGroup, int iCastleState, int iTaxRateChaos, int iTaxRateStore, int iTaxHuntZone, char* lpszOwnerGuild)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_CASTLESTATESYNC pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x17, sizeof(CSP_REQ_CASTLESTATESYNC));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iCastleState = iCastleState;
	pMsg.iTaxRateChaos = iTaxRateChaos;
	pMsg.iTaxRateStore = iTaxRateStore;
	pMsg.iTaxHuntZone = iTaxHuntZone;
	memcpy(pMsg.szOwnerGuildName, lpszOwnerGuild, 8);
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLETRIBUTEMONEY
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iCastleTributeMoney;	// 8
};

void GS_GDReqCastleTributeMoney(int iMapSvrGroup, int iCastleTributeMoney)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	if ( iCastleTributeMoney < 0 )
	{
		return;
	}

	CSP_REQ_CASTLETRIBUTEMONEY pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x18, sizeof(CSP_REQ_CASTLETRIBUTEMONEY));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iCastleTributeMoney = iCastleTributeMoney;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_RESETCASTLETAXINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
};

void GS_GDReqResetCastleTaxInfo( int iMapSvrGroup)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_RESETCASTLETAXINFO pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x19, sizeof(CSP_REQ_RESETCASTLETAXINFO));
	pMsg.wMapSvrNum = iMapSvrGroup;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_RESETSIEGEGUILDINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
};

void GS_GDReqResetSiegeGuildInfo( int iMapSvrGroup)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_RESETSIEGEGUILDINFO pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x1A, sizeof(CSP_REQ_RESETSIEGEGUILDINFO));
	pMsg.wMapSvrNum = iMapSvrGroup;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_RESETREGSIEGEINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 2
};

void GS_GDReqResetRegSiegeInfo( int iMapSvrGroup)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_RESETREGSIEGEINFO pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x80, 0x1B, sizeof(CSP_REQ_RESETREGSIEGEINFO));
	pMsg.wMapSvrNum = iMapSvrGroup;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_CSINITDATA
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iCastleEventCycle;	// 8
};

void GS_GDReqCastleInitData( int iMapSvrGroup, int iCastleEventCycle)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_CSINITDATA pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x81, sizeof(CSP_REQ_CSINITDATA));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iCastleEventCycle = iCastleEventCycle;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_ALLGUILDREGINFO
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
};

void GS_GDReqAllGuildMarkRegInfo( int iMapSvrGroup, int aIndex)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_ALLGUILDREGINFO pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x83, sizeof(CSP_REQ_ALLGUILDREGINFO));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iIndex = aIndex;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_CALCREGGUILDLIST
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
};

void GS_GDReqCalcRegGuildList(int iMapSvrGroup)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_CALCREGGUILDLIST pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x85, sizeof(CSP_REQ_CALCREGGUILDLIST));
	pMsg.wMapSvrNum = iMapSvrGroup;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_CSLOADTOTALGUILDINFO
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
};

void GS_GDReqCsLoadTotalGuildInfo(int iMapSvrGroup)
{
	if ( iMapSvrGroup < 0 )
	{
		return;
	}

	CSP_REQ_CSLOADTOTALGUILDINFO pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x88, sizeof(CSP_REQ_CSLOADTOTALGUILDINFO));
	pMsg.wMapSvrNum = iMapSvrGroup;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

struct CSP_ANS_CASTLEDATA
{

  // static data ------------------------------------

  // non-static data --------------------------------
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xa>*/ /*|0x2|*/ WORD wStartYear;
  /*<thisrel this+0xc>*/ /*|0x1|*/ BYTE btStartMonth;
  /*<thisrel this+0xd>*/ /*|0x1|*/ BYTE btStartDay;
  /*<thisrel this+0xe>*/ /*|0x2|*/ WORD wEndYear;
  /*<thisrel this+0x10>*/ /*|0x1|*/ BYTE btEndMonth;
  /*<thisrel this+0x11>*/ /*|0x1|*/ BYTE btEndDay;
  /*<thisrel this+0x12>*/ /*|0x1|*/ BYTE btIsSiegeGuildList;
  /*<thisrel this+0x13>*/ /*|0x1|*/ BYTE btIsSiegeEnded;
  /*<thisrel this+0x14>*/ /*|0x1|*/ BYTE btIsCastleOccupied;
  /*<thisrel this+0x15>*/ /*|0x8|*/ char szCastleOwnGuild[8];
  /*<thisrel this+0x20>*/ /*|0x8|*/ __int64 i64CastleMoney;
  /*<thisrel this+0x28>*/ /*|0x4|*/ int iTaxRateChaos;
  /*<thisrel this+0x2c>*/ /*|0x4|*/ int iTaxRateStore;
  /*<thisrel this+0x30>*/ /*|0x4|*/ int iTaxHuntZone;
  /*<thisrel this+0x34>*/ /*|0x4|*/ int iFirstCreate;
};

void GS_DGAnsCastleTotalInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		CSP_ANS_CASTLEDATA* lpMsg = (CSP_ANS_CASTLEDATA*)lpRecv;

		if (lpMsg == NULL)
			return;

		if (lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
			g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x00] GS_DGAnsCastleTotalInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()");
	}

	else
	{
		return;
	}
}

struct CSP_ANS_OWNERGUILDMASTER {

  // static data ------------------------------------

  // non-static data --------------------------------
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x8|*/ char szCastleOwnGuild[8];
  /*<thisrel this+0x18>*/ /*|0xa|*/ char szCastleOwnGuildMaster[10];

};

void GS_DGAnsOwnerGuildMaster(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_OWNERGUILDMASTER* lpMsg = (CSP_ANS_OWNERGUILDMASTER*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x00] GS_DGAnsCastleTotalInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	GSProtocol.GCAnsCastleSiegeState(lpMsg->iIndex,lpMsg->iResult,lpMsg->szCastleOwnGuild,lpMsg->szCastleOwnGuildMaster);
}

struct CSP_ANS_NPCBUY {

  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x4|*/ int iNpcNumber;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iNpcIndex;
  /*<thisrel this+0x18>*/ /*|0x4|*/ int iBuyCost;
};

void GS_DGAnsCastleNpcBuy(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_NPCBUY* lpMsg = (CSP_ANS_NPCBUY*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x03] GS_DGAnsCastleNpcBuy() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if (lpMsg->iResult == 1)
	{
		BOOL bAddResult = g_CastleSiege.AddDbNPC(lpMsg->iNpcNumber,lpMsg->iNpcIndex);
	
		if ( bAddResult == TRUE)
		{
			if(gObjIsConnected(lpMsg->iIndex))
			{
				gObj[lpMsg->iIndex].m_PlayerData->Money -= lpMsg->iBuyCost;

				if(gObj[lpMsg->iIndex].m_PlayerData->Money < 0 )
				{
					gObj[lpMsg->iIndex].m_PlayerData->Money = 0;
				}

				GSProtocol.GCMoneySend(lpMsg->iIndex,gObj[lpMsg->iIndex].m_PlayerData->Money);
			}

			g_Log.Add("[CastleSiege] GS_DGAnsCastleNpcBuy() - CCastleSiege::AddDbNPC() OK - Npc:(CLS:%d, IDX:%d)",lpMsg->iNpcNumber,lpMsg->iNpcIndex);
		}
		else
		{
			g_Log.Add("[CastleSiege] GS_DGAnsCastleNpcBuy() - CCastleSiege::AddDbNPC() FAILED - Npc:(CLS:%d, IDX:%d)",lpMsg->iNpcNumber,lpMsg->iNpcIndex);
		}
	}
	else
	{
		g_Log.Add("[CastleSiege] GS_DGAnsCastleNpcBuy() FAILED - Result:(%d), Npc:(CLS:%d, IDX:%d)",lpMsg->iResult,lpMsg->iNpcNumber,lpMsg->iNpcIndex); 
	}

	GSProtocol.GCAnsNpcBuy(lpMsg->iIndex,lpMsg->iResult,lpMsg->iNpcNumber,lpMsg->iNpcIndex);
}

struct CSP_ANS_NPCREPAIR {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x4|*/ int iNpcNumber;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iNpcIndex;
  /*<thisrel this+0x18>*/ /*|0x4|*/ int iNpcMaxHp;
  /*<thisrel this+0x1c>*/ /*|0x4|*/ int iNpcHp;
  /*<thisrel this+0x20>*/ /*|0x4|*/ int iRepairCost;
};

void GS_DGAnsCastleNpcRepair(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_NPCREPAIR* lpMsg = (CSP_ANS_NPCREPAIR*) lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x04] GS_DGAnsCastleNpcRepair() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == 1)
	{
		BOOL bRepairResult =  g_CastleSiege.RepairDbNPC(lpMsg->iNpcNumber,lpMsg->iNpcIndex,lpMsg->iNpcHp,lpMsg->iNpcMaxHp);
		if( bRepairResult == TRUE)
		{
			if(gObjIsConnected(lpMsg->iIndex))
			{
				gObj[lpMsg->iIndex].m_PlayerData->Money -= lpMsg->iRepairCost;

				if(gObj[lpMsg->iIndex].m_PlayerData->Money < 0 )
				{
					gObj[lpMsg->iIndex].m_PlayerData->Money = 0;
				}

				GSProtocol.GCMoneySend(lpMsg->iIndex,gObj[lpMsg->iIndex].m_PlayerData->Money);
			}

			g_Log.Add("[CastleSiege] GS_DGAnsCastleNpcRepair() - CCastleSiege::RepairDbNPC() OK - Npc:(CLS:%d, IDX:%d)",lpMsg->iNpcNumber,lpMsg->iNpcIndex);
		}
		else
		{
			g_Log.Add("[CastleSiege] GS_DGAnsCastleNpcRepair() - CCastleSiege::RepairDbNPC() FAILED - Npc:(CLS:%d, IDX:%d)",lpMsg->iNpcNumber,lpMsg->iNpcIndex);
		}
	}
	else
	{
		g_Log.Add("[CastleSiege] GS_DGAnsCastleNpcRepair() FAILED - Result:(%d), Npc:(CLS:%d, IDX:%d)",lpMsg->iResult,lpMsg->iNpcNumber,lpMsg->iNpcIndex);
	}

	GSProtocol.GCAnsNpcRepair(lpMsg->iIndex,lpMsg->iResult,lpMsg->iNpcNumber,lpMsg->iNpcIndex,lpMsg->iNpcHp,lpMsg->iNpcMaxHp);
}

struct CSP_ANS_NPCUPGRADE {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x4|*/ int iNpcNumber;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iNpcIndex;
  /*<thisrel this+0x18>*/ /*|0x4|*/ int iNpcUpType;
  /*<thisrel this+0x1c>*/ /*|0x4|*/ int iNpcUpValue;
  /*<thisrel this+0x20>*/ /*|0x4|*/ int iNpcUpIndex;
};

void GS_DGAnsCastleNpcUpgrade(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_NPCUPGRADE* lpMsg = (CSP_ANS_NPCUPGRADE*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x05] GS_DGAnsCastleNpcUpgrade() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == 0)
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] ERROR - Castle NPC Upgrade Fail() (CLS:%d, IDX:%d, UPTYPE:%d, UPVAL:%d)",lpMsg->iNpcNumber,lpMsg->iNpcIndex,lpMsg->iNpcUpType,lpMsg->iNpcUpValue);
	}
	else
	{
		g_CastleSiege.UpgradeDbNPC(lpMsg->iIndex,lpMsg->iNpcNumber,lpMsg->iNpcIndex,lpMsg->iNpcUpType,lpMsg->iNpcUpValue,lpMsg->iNpcUpIndex);
		g_Log.Add("[CastleSiege] [0x80][0x06] GS_DGAnsTaxInfo() - Npc Upgrade OK (CLS:%d, IDX:%d, UPTYPE:%d, UPVAL:%d)",lpMsg->iNpcNumber, lpMsg->iNpcIndex,lpMsg->iNpcUpType,lpMsg->iNpcUpValue);
	}

	GSProtocol.GCAnsNpcUpgrade(lpMsg->iIndex,lpMsg->iResult,lpMsg->iNpcNumber,lpMsg->iNpcIndex,lpMsg->iNpcUpType,lpMsg->iNpcUpValue);
}

struct CSP_ANS_TAXINFO {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x8|*/ __int64 i64CastleMoney;
  /*<thisrel this+0x18>*/ /*|0x4|*/ int iTaxRateChaos;
  /*<thisrel this+0x1c>*/ /*|0x4|*/ int iTaxRateStore;
  /*<thisrel this+0x20>*/ /*|0x4|*/ int iTaxHuntZone;
};

void GS_DGAnsTaxInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_TAXINFO* lpMsg = (CSP_ANS_TAXINFO*)lpRecv;

	if(lpMsg == NULL)
		return;
	
	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x06] GS_DGAnsTaxInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == TRUE)
	{
		GSProtocol.GCAnsTaxMoneyInfo(lpMsg->iIndex,lpMsg->iResult,lpMsg->iTaxRateChaos,lpMsg->iTaxRateStore,lpMsg->i64CastleMoney);
		g_CastleSiege.SetCastleMoney(lpMsg->i64CastleMoney);
	}
}

struct CSP_ANS_TAXRATECHANGE {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x4|*/ int iTaxKind;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iTaxRate;
};

void GS_DGAnsTaxRateChange(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_TAXRATECHANGE* lpMsg = (CSP_ANS_TAXRATECHANGE*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x07] GS_DGAnsTaxRateChange() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == 1)
	{
		g_CastleSiege.SetTaxRate(lpMsg->iTaxKind,lpMsg->iTaxRate);
		GSProtocol.GCAnsTaxRateChange(lpMsg->iIndex,lpMsg->iResult,lpMsg->iTaxKind,lpMsg->iTaxRate);
	}
}

struct CSP_ANS_MONEYCHANGE {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x4|*/ int iMoneyChanged;
  /*<thisrel this+0x18>*/ /*|0x8|*/ __int64 i64CastleMoney;
};

void GS_DGAnsCastleMoneyChange(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_MONEYCHANGE* lpMsg = (CSP_ANS_MONEYCHANGE*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x08] GS_DGAnsCastleMoneyChange() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == TRUE)
	{
		if(gObjIsConnected(lpMsg->iIndex))
		{
			if(lpMsg->iMoneyChanged < 0)
			{
				gObj[lpMsg->iIndex].m_PlayerData->Money -= lpMsg->iMoneyChanged;

				if(gObj[lpMsg->iIndex].m_PlayerData->Money > MAX_ZEN)
				{
					gObj[lpMsg->iIndex].m_PlayerData->Money = MAX_ZEN;
				}

				GSProtocol.GCMoneySend(lpMsg->iIndex,gObj[lpMsg->iIndex].m_PlayerData->Money);

				g_Log.Add("[CastleSiege] [0x80][0x08] GS_DGAnsCastleMoneyChange() - Withdraw Request OK [%s][%s] (ReqMoney:%d, TotMoney:%I64d)",gObj[lpMsg->iIndex].AccountID,
				gObj[lpMsg->iIndex].Name,lpMsg->iMoneyChanged,lpMsg->i64CastleMoney);
			}
		}
		g_CastleSiege.SetCastleMoney(lpMsg->i64CastleMoney);
	}
	
	GSProtocol.GCAnsMoneyDrawOut(lpMsg->iIndex,lpMsg->iResult,lpMsg->i64CastleMoney);
}

struct CSP_ANS_SDEDCHANGE {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x2|*/ WORD wStartYear;
  /*<thisrel this+0x12>*/ /*|0x1|*/ BYTE btStartMonth;
  /*<thisrel this+0x13>*/ /*|0x1|*/ BYTE btStartDay;
  /*<thisrel this+0x14>*/ /*|0x2|*/ WORD wEndYear;
  /*<thisrel this+0x16>*/ /*|0x1|*/ BYTE btEndMonth;
  /*<thisrel this+0x17>*/ /*|0x1|*/ BYTE btEndDay;
};

void GS_DGAnsSiegeDateChange(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_SDEDCHANGE* lpMsg = (CSP_ANS_SDEDCHANGE*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x09] GS_DGAnsSiegeDateChange() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}
}

void GS_DGAnsGuildMarkRegInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_GUILDREGINFO* lpMsg = (CSP_ANS_GUILDREGINFO*)lpRecv;

	if(lpMsg == NULL)
		return;
	
	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x0A] GS_DGAnsGuildMarkRegInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	GSProtocol.GCAnsGuildRegInfo(lpMsg->iIndex,lpMsg->iResult,lpMsg);
}

struct CSP_ANS_SIEGEENDCHANGE {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int bIsSiegeEnded;
};

void GS_DGAnsSiegeEndedChange(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_SIEGEENDCHANGE* lpMsg = (CSP_ANS_SIEGEENDCHANGE*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x0B] GS_DGAnsSiegeEndedChange() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}
}

struct CSP_ANS_CASTLEOWNERCHANGE
{
	PBMSG_HEAD2 h;	// C1:80:0C
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int bIsCastleOccupied;	// C
	char szOwnerGuildName[0x8];	// 10
};

void GS_DGAnsCastleOwnerChange(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_CASTLEOWNERCHANGE* lpMsg = (CSP_ANS_CASTLEOWNERCHANGE*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x0C] GS_DGAnsCastleOwnerChange() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}
}

struct CSP_ANS_REGATTACKGUILD {

  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x8|*/ char szEnemyGuildName[8];
};

void GS_DGAnsRegAttackGuild(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_REGATTACKGUILD* lpMsg = (CSP_ANS_REGATTACKGUILD*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x0D] GS_DGAnsRegAttackGuild() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	GSProtocol.GCAnsRegCastleSiege(lpMsg->iIndex,lpMsg->iResult,lpMsg->szEnemyGuildName);
}

struct CSP_ANS_CASTLESIEGEEND {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
};

void GS_DGAnsRestartCastleState(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_CASTLESIEGEEND* lpMsg = (CSP_ANS_CASTLESIEGEEND*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x0E] GS_DGAnsRestartCastleState() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}
	else
	{
		g_CastleSiege.ResetCastleCycle();
	}
}

// DS -> GS C2 80:0F, same packet as CSP_REQ_MAPSVRMULTICAST (dump 1403C5600: map server group at +6, notice at +8)
void GS_DGAnsMapSvrMsgMultiCast(LPBYTE lpRecv)
{
	CSP_REQ_MAPSVRMULTICAST * lpMsg = (CSP_REQ_MAPSVRMULTICAST *)lpRecv;

	if ( lpMsg == NULL )
	{
		return;
	}

	if ( lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup() )
	{
		g_Log.AddC(TColor::Red,  "[CastleSiege] PACKET-ERROR [0x80][0x0F] GS_DGAnsMapSvrMsgMultiCast() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()");
		return;
	}

	// dump 14064CF80: one 0x0D notice per language with the properties of the block; each user gets the text of
	// its language (m_iLangID)
	const MULTICAST_LANG_NOTICE * lpNotice = &lpMsg->Notice;
	PMSG_NOTICE pNotice[MAX_MULTICAST_NOTICE_LANG];

	for (int i = 0; i < MAX_MULTICAST_NOTICE_LANG; i++)
	{
		memset(&pNotice[i], 0, sizeof(pNotice[i]));
		strncpy(pNotice[i].Notice, lpNotice->Notice[i], sizeof(pNotice[i].Notice) - 1);
		TNotice::SetNoticeProperty(&pNotice[i], lpNotice->type, lpNotice->dwColor, lpNotice->btCount, lpNotice->wDelay, lpNotice->btSpeed);
		PHeadSetB((LPBYTE)&pNotice[i], 0x0D, NOTICE_PACKET_SIZE(&pNotice[i]));
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected != PLAYER_PLAYING || gObj[n].Type != OBJ_USER)
		{
			continue;
		}

		int iLangID = (gObj[n].m_iLangID >= 0 && gObj[n].m_iLangID < MAX_MULTICAST_NOTICE_LANG) ? gObj[n].m_iLangID : 0;

		IOCP.DataSend(n, (LPBYTE)&pNotice[iLangID], pNotice[iLangID].h.size);
	}
}

void GS_DGAnsRegGuildMark(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_GUILDREGMARK* lpMsg = (CSP_ANS_GUILDREGMARK*)lpRecv;
		
	if ( lpMsg == NULL )
	{
		return;
	}

	if ( lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup() )
	{
		g_Log.AddC(TColor::Red,  "[CastleSiege] PACKET-ERROR [0x80][0x10] GS_DGAnsRegGuildMark() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()");
		return;
	}
	else
	{
		GSProtocol.GCAnsRegGuildMark(lpMsg->iIndex,lpMsg->iResult,lpMsg);
	}
}

struct CSP_ANS_GUILDRESETMARK {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x8|*/ char szGuildName[8];
  /*<thisrel this+0x18>*/ /*|0x4|*/ int iRegMarkCount;
};

void GS_DGAnsGuildMarkReset(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_GUILDRESETMARK* lpMsg = (CSP_ANS_GUILDRESETMARK*)lpRecv;
	
	if ( lpMsg == NULL )
	{
		return;
	}

	if ( lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup() )
	{
		g_Log.AddC(TColor::Red,  "[CastleSiege] PACKET-ERROR [0x80][0x11] GS_DGAnsGuildMarkReset() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()");
		return;
	}
}

struct CSP_ANS_GUILDSETGIVEUP {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x8|*/ char szGuildName[8];
  /*<thisrel this+0x18>*/ /*|0x4|*/ int bIsGiveUp;
  /*<thisrel this+0x1c>*/ /*|0x4|*/ int iRegMarkCount;
};

void GS_DGAnsGuildSetGiveUp(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_GUILDSETGIVEUP* lpMsg = (CSP_ANS_GUILDSETGIVEUP*)lpRecv;

	if ( lpMsg == NULL )
	{
		return;
	}

	if ( lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup() )
	{
		g_Log.AddC(TColor::Red,  "[CastleSiege] PACKET-ERROR [0x80][0x12] GS_DGAnsGuildSetGiveUp() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()");
		return;
	}
	
	GSProtocol.GCAnsGiveUpCastleSiege(lpMsg->iIndex,lpMsg->iResult,lpMsg->bIsGiveUp,lpMsg->iRegMarkCount,lpMsg->szGuildName);
}

struct CSP_ANS_NPCREMOVE {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iNpcNumber;
  /*<thisrel this+0x10>*/ /*|0x4|*/ int iNpcIndex;
};

void GS_DGAnsNpcRemove(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_NPCREMOVE* lpMsg = (CSP_ANS_NPCREMOVE*)lpRecv;
	
	if ( lpMsg == NULL )
	{
		return;
	}

	if ( lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup() )
	{
		g_Log.AddC(TColor::Red,  "[CastleSiege] PACKET-ERROR [0x80][0x16] GS_DGAnsNpcRemove() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()");
		return;
	}
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : DataServer -> GameServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode	  :
 */
struct CSP_ANS_CASTLESTATESYNC
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iCastleState;	// 8
	int iTaxRateChaos;	// C
	int iTaxRateStore;	// 10
	int iTaxHuntZone;	// 14
	char szOwnerGuildName[8];	// 18
};

void GS_DGAnsCastleStateSync(LPBYTE lpRecv) //Identical gs-cs 56
{
	CSP_ANS_CASTLESTATESYNC * lpMsg = (CSP_ANS_CASTLESTATESYNC *)lpRecv;

	if ( lpMsg == NULL )
	{
		return;
	}

	if ( lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup() )
	{
		return;
	}

	g_CastleSiegeSync.SetCastleState(lpMsg->iCastleState); 
	g_CastleSiegeSync.SetTaxRateChaos(lpMsg->iTaxRateChaos);
	g_CastleSiegeSync.SetTaxRateStore(lpMsg->iTaxRateStore);
	g_CastleSiegeSync.SetTaxHuntZone(lpMsg->iTaxHuntZone);
	g_CastleSiegeSync.SetCastleOwnerGuild(lpMsg->szOwnerGuildName);
}

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : DataServer -> GameServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode	  :
 */
struct CSP_ANS_CASTLETRIBUTEMONEY
{
	PBMSG_HEAD2 h;
	int iResult;	// 4
	WORD wMapSvrNum;	// 8
};

void GS_DGAnsCastleTributeMoney(LPBYTE lpRecv)
{
	CSP_ANS_CASTLETRIBUTEMONEY * lpMsg = (CSP_ANS_CASTLETRIBUTEMONEY *)lpRecv;

	if ( lpMsg == NULL )
	{
		return;
	}

	if ( lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup() )
	{
		g_Log.AddC(TColor::Red,  "[CastleSiege] PACKET-ERROR [0x80][0x18] GS_DGAnsCastleTributeMoney() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()");
		return;
	}
	
	g_Log.Add("[CastleSiege] [0x80][0x18] GS_DGAnsCastleTributeMoney() - Money Tribute OK (%d)",	g_CastleSiegeSync.GetTributeMoney());
	g_CastleSiegeSync.ResetTributeMoney();
	
}

struct CSP_ANS_RESETCASTLETAXINFO {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;

};

void GS_DGAnsResetCastleTaxInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_RESETCASTLETAXINFO* lpMsg = (CSP_ANS_RESETCASTLETAXINFO*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x19] GS_DGAnsResetCastleTaxInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}
	else
	{
		if(lpMsg->iResult == 1)
		{
			g_CastleSiege.ResetCastleTaxInfo();
		}
	}
}

struct CSP_ANS_RESETSIEGEGUILDINFO {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
};

void GS_DGAnsResetSiegeGuildInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_RESETSIEGEGUILDINFO* lpMsg = (CSP_ANS_RESETSIEGEGUILDINFO*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x1A] GS_DGAnsResetSiegeGuildInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}
}

struct CSP_ANS_RESETREGSIEGEINFO {
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
};

void GS_DGAnsResetRegSiegeInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_RESETREGSIEGEINFO* lpMsg = (CSP_ANS_RESETREGSIEGEINFO*)lpRecv;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x80][0x1B] GS_DGAnsResetRegSiegeInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}
}

void GS_DGAnsCastleInitData(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_CSINITDATA* lpMsg = (CSP_ANS_CSINITDATA*)lpRecv;
	CSP_CSINITDATA* lpMsgBody = (CSP_CSINITDATA*)(lpRecv + sizeof(CSP_ANS_CSINITDATA));

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x81] GS_DGAnsCastleInitData() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(g_CastleSiege.GetDataLoadState() != 2)
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] CASTLE SIEGE DATA SETTING FAILED [0x81] - m_iCastleDataLoadState != CASTLESIEGE_DATALOAD_2 (%d)",g_CastleSiege.GetDataLoadState()) ;
		return;
	}

	g_CastleSiege.SetDataLoadState(3);

	if(lpMsg->iResult == FALSE)
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] CASTLE SIEGE DATA SETTING FAILED [0x81] - lpMsg->iResult == 0");
		g_Log.MsgBox("[CastleSiege] CASTLE SIEGE DATA SETTING FAILED [0x81] - lpMsg->iResult == 0");
		return;
	}
	
	BOOL bRET_VAL = FALSE;

	bRET_VAL = g_CastleSiege.SetCastleInitData(lpMsg);

	if(bRET_VAL == FALSE)
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] CASTLE SIEGE DATA SETTING FAILED [0x81] - g_CastleSiege.SetCastleInitData() == FALSE");
		return;
	}

	bRET_VAL = g_CastleSiege.SetCastleNpcData(lpMsgBody,lpMsg->iCount);
	
	if(bRET_VAL == FALSE)
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] CASTLE SIEGE DATA SETTING FAILED [0x81] - g_CastleSiege.SetCastleNpcData() == FALSE");
		return;
	}

	g_CastleSiege.SetDbDataLoadOK(TRUE);

	g_CastleSiege.SetDataLoadState(4);

	if(lpMsg->iFirstCreate == 1)
	{
		g_CastleSiege.FirstCreateDbNPC();
	}

	g_CastleSiege.Init();
}

struct CSP_NPCDATA {
  /*<thisrel this+0x0>*/ /*|0x4|*/ int iNpcNumber;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iNpcIndex;
  /*<thisrel this+0x8>*/ /*|0x4|*/ int iNpcDfLevel;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iNpcRgLevel;
  /*<thisrel this+0x10>*/ /*|0x4|*/ int iNpcMaxHp;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iNpcHp;
  /*<thisrel this+0x18>*/ /*|0x1|*/ BYTE btNpcX;
  /*<thisrel this+0x19>*/ /*|0x1|*/ BYTE btNpcY;
  /*<thisrel this+0x1a>*/ /*|0x1|*/ BYTE btNpcDIR;
};

void GS_DGAnsCastleNpcInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_NPCDATA* lpMsg = (CSP_ANS_NPCDATA*)lpRecv;
	CSP_NPCDATA* lpMsgBody = (CSP_NPCDATA*)(lpRecv+sizeof(CSP_ANS_NPCDATA));

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x82] GS_DGAnsCastleNpcInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}
}

struct CSP_ANS_ALLGUILDREGINFO { // <size 0x14>
  /*<thisrel this+0x0>*/ /*|0x4|*/ PWMSG_HEAD h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iIndex;
  /*<thisrel this+0x10>*/ /*|0x4|*/ int iCount;
};
struct CSP_GUILDREGINFO {// <size 0x10>
  /*<thisrel this+0x0>*/ /*|0x8|*/ char szGuildName[8];
  /*<thisrel this+0x8>*/ /*|0x4|*/ int iRegMarkCount;
  /*<thisrel this+0xc>*/ /*|0x1|*/ BYTE bIsGiveUp;
  /*<thisrel this+0xd>*/ /*|0x1|*/ BYTE btRegRank;
};
struct PMSG_ANS_CSREGGUILDLIST {// <size 0xc>
  /*<thisrel this+0x0>*/ /*|0x4|*/ PWMSG_HEAD h;
  /*<thisrel this+0x4>*/ /*|0x1|*/ BYTE btResult;
  /*<thisrel this+0x8>*/ /*|0x4|*/ int iCount;
};
struct PMSG_CSREGGUILDLIST {// <size 0xe>
  /*<thisrel this+0x0>*/ /*|0x8|*/ char szGuildName[8];
  /*<thisrel this+0x8>*/ /*|0x1|*/ BYTE btRegMarks1;
  /*<thisrel this+0x9>*/ /*|0x1|*/ BYTE btRegMarks2;
  /*<thisrel this+0xa>*/ /*|0x1|*/ BYTE btRegMarks3;
  /*<thisrel this+0xb>*/ /*|0x1|*/ BYTE btRegMarks4;
  /*<thisrel this+0xc>*/ /*|0x1|*/ BYTE btIsGiveUp;
  /*<thisrel this+0xd>*/ /*|0x1|*/ BYTE btSeqNum;
};

void GS_DGAnsAllGuildMarkRegInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_ALLGUILDREGINFO* lpMsg = (CSP_ANS_ALLGUILDREGINFO*)lpRecv;
	CSP_GUILDREGINFO* lpMsgBody = (CSP_GUILDREGINFO*)(lpRecv+sizeof(CSP_ANS_ALLGUILDREGINFO));
	char cBUFFER[1668];
	PMSG_ANS_CSREGGUILDLIST* lpMsgSend;
	PMSG_CSREGGUILDLIST* lpMsgSendBody;

	if(lpMsg == NULL)
		return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x83] GS_DGAnsAllGuildMarkRegInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(!gObjIsConnected(lpMsg->iIndex))
		return;

	lpMsgSend = (PMSG_ANS_CSREGGUILDLIST*)cBUFFER;
	lpMsgSendBody = (PMSG_CSREGGUILDLIST*)&cBUFFER[12];

	lpMsgSend->iCount = 0;
	lpMsgSend->btResult = lpMsg->iResult;
	
	if(lpMsg->iResult == TRUE)
	{
		lpMsgSend->iCount = lpMsg->iCount;

		for(int i=0;i< lpMsg->iCount;i++)
		{
			lpMsgSendBody[i].btSeqNum = lpMsgBody[i].btRegRank;
			lpMsgSendBody[i].btIsGiveUp = lpMsgBody[i].bIsGiveUp;
			lpMsgSendBody[i].btRegMarks1 = SET_NUMBERH(SET_NUMBERHW(lpMsgBody[i].iRegMarkCount));
			lpMsgSendBody[i].btRegMarks2 = SET_NUMBERL(SET_NUMBERHW(lpMsgBody[i].iRegMarkCount));
			lpMsgSendBody[i].btRegMarks3 = SET_NUMBERH(SET_NUMBERLW(lpMsgBody[i].iRegMarkCount));
			lpMsgSendBody[i].btRegMarks4 = SET_NUMBERL(SET_NUMBERLW(lpMsgBody[i].iRegMarkCount));
			memcpy(&lpMsgSendBody[i].szGuildName,lpMsgBody[i].szGuildName,sizeof(lpMsgSendBody[i].szGuildName));
		}
	}
	
	lpMsgSend->h.set((LPBYTE)&cBUFFER,0xB4,(lpMsgSend->iCount*sizeof(PMSG_CSREGGUILDLIST)+sizeof(PMSG_ANS_CSREGGUILDLIST)));

	IOCP.DataSend(lpMsg->iIndex,(LPBYTE)&cBUFFER,(lpMsgSend->iCount*sizeof(PMSG_CSREGGUILDLIST)+sizeof(PMSG_ANS_CSREGGUILDLIST)));
}

struct CSP_ANS_NPCSAVEDATA {

  // static data ------------------------------------

  // non-static data --------------------------------
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
};

void GS_DGAnsFirstCreateNPC(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_NPCSAVEDATA* lpMsg = (CSP_ANS_NPCSAVEDATA*)lpRecv;

	if(lpMsg == NULL)
	return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x84] GS_DGAnsFirstCreateNPC() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == TRUE)
	{
		if(g_CastleSiege.GetDbNpcCreated() == FALSE)
		{
			g_CastleSiege.CreateDbNPC();
			g_CastleSiege.SetDbNpcCreated(1);
		}
	}
}
struct CSP_ANS_CALCREGGUILDLIST {// <size 0x10>
  /*<thisrel this+0x0>*/ /*|0x4|*/ PWMSG_HEAD h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iCount;
};

void GS_DGAnsCalcREgGuildList(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_CALCREGGUILDLIST* lpMsg = (CSP_ANS_CALCREGGUILDLIST*)lpRecv;
	CSP_CALCREGGUILDLIST* lpMsgBody = (CSP_CALCREGGUILDLIST*)(lpRecv+sizeof(CSP_ANS_CALCREGGUILDLIST));
	
	if(lpMsg == NULL)
	return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x85] GS_DGAnsCalcREgGuildList() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == TRUE)
	{
		g_CastleSiege.SetCalcRegGuildList(lpMsgBody,lpMsg->iCount);
		return;
	}

	g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x85] GS_DGAnsCalcREgGuildList() - lpMsg->iResult != 1 (%d)",lpMsg->iResult) ;
}

struct CSP_ANS_CSGUILDUNIONINFO {// <size 0x10>
  /*<thisrel this+0x0>*/ /*|0x4|*/ struct PWMSG_HEAD h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iCount;
};

void GS_DGAnsCsGulidUnionInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_CSGUILDUNIONINFO* lpMsg = (CSP_ANS_CSGUILDUNIONINFO*)lpRecv;
	CSP_CSGUILDUNIONINFO* lpMsgBody = (CSP_CSGUILDUNIONINFO*)(lpRecv+sizeof(CSP_ANS_CSGUILDUNIONINFO));
	
	if(lpMsg == NULL)
	return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x86] GS_DGAnsCsGulidUnionInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == TRUE)
	{
		g_CastleSiege.MakeCsTotalGuildInfo(lpMsgBody,lpMsg->iCount);
		return;
	}
}

struct CSP_ANS_CSSAVETOTALGUILDINFO {// <size 0xc>
  /*<thisrel this+0x0>*/ /*|0x3|*/ PBMSG_HEAD h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
};

void GS_DGAnsCsSaveTotalGuildInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_CSSAVETOTALGUILDINFO* lpMsg = (CSP_ANS_CSSAVETOTALGUILDINFO*)lpRecv;
	
	if(lpMsg == NULL)
	return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x87] GS_DGAnsCsSaveTotalGuildInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == TRUE)
	{
		g_CastleSiege.SetIsSiegeGuildList(TRUE);
		return;
	}
	g_CastleSiege.SetIsSiegeGuildList(FALSE);
}

struct CSP_ANS_CSLOADTOTALGUILDINFO {// <size 0x10>
  /*<thisrel this+0x0>*/ /*|0x4|*/ PWMSG_HEAD h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
  /*<thisrel this+0xc>*/ /*|0x4|*/ int iCount;
};

void GS_DGAnsCsLoadTotalGuildInfo(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_CSLOADTOTALGUILDINFO* lpMsg = (CSP_ANS_CSLOADTOTALGUILDINFO*)lpRecv;
	CSP_CSLOADTOTALGUILDINFO* lpMsgBody = (CSP_CSLOADTOTALGUILDINFO*)(lpRecv+sizeof(CSP_ANS_CSLOADTOTALGUILDINFO));

	if(lpMsg == NULL)
	return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x88] GS_DGAnsCsLoadTotalGuildInfo() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	if(lpMsg->iResult == TRUE)
	{
		g_CastleSiege.SetCsTotalGuildInfo(lpMsgBody,lpMsg->iCount);
		return;
	}
}

struct CSP_ANS_NPCUPDATEDATA {// <size 0xc>
  /*<thisrel this+0x0>*/ /*|0x3|*/ PBMSG_HEAD h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iResult;
  /*<thisrel this+0x8>*/ /*|0x2|*/ WORD wMapSvrNum;
};

void GS_DGAnsCastleNpcUpdate(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CSP_ANS_NPCUPDATEDATA* lpMsg = (CSP_ANS_NPCUPDATEDATA*)lpRecv;

	if(lpMsg == NULL)
	return;

	if(lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup())
	{
		g_Log.AddC(TColor::Red, "[CastleSiege] PACKET-ERROR [0x89] GS_DGAnsCastleNpcUpdate() - lpMsg->wMapSvrNum != g_MapServerManager.GetMapSvrGroup()") ;
		return;
	}

	char* szResult;

	if(lpMsg->iResult != FALSE)
	{
		szResult = "SUCCEED";
	}
	else
	{
		szResult = "FAIL";
	}

	g_Log.Add("[CastleSiege] [0x89] GS_DGAnsCastleNpcUpdate() - Npc Data Update Result : '%s'",szResult);
}



struct CWP_REQ_CRYWOLFSYNC
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iCrywolfState;	// 8
	int iOccupationState;	// C
	int iApplyBenefit;
	int iApplyPenalty;
	int iPlusChaosRate;
	int iGemDropPenaltyRate;
	int iGettingExpPenaltyRate;
	int iMinusMonHPBenefitRate;
	int iKundunHPRefillState;
};

void GDReqCrywolfSync(int iMapSvrGroup, int iCrywolfState, int iOccupationState)
{
	if ( iMapSvrGroup < 0 )
		return;

	CWP_REQ_CRYWOLFSYNC pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xB0, sizeof(CWP_REQ_CRYWOLFSYNC));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iCrywolfState = iCrywolfState;
	pMsg.iOccupationState = iOccupationState;
	pMsg.iApplyBenefit = g_CrywolfSync.GetApplyBenefit();
	pMsg.iApplyPenalty = g_CrywolfSync.GetApplyPenalty();
	pMsg.iPlusChaosRate = g_CrywolfSync.GetPlusChaosRate();
	pMsg.iGemDropPenaltyRate = g_CrywolfSync.GetGemDropPenaltiyRate(); // zapisz, bo mi dzis prad wylaczaja czesto k
	pMsg.iGettingExpPenaltyRate = g_CrywolfSync.GetGettingExpPenaltyRate();
	pMsg.iMinusMonHPBenefitRate = g_CrywolfSync.GetMonHPBenefitRate();
	pMsg.iKundunHPRefillState = g_CrywolfSync.GetKundunHPRefillState();

	wsDataCli.DataSend((PCHAR)&pMsg, pMsg.h.size);
}



struct CWP_ANS_CRYWOLFSYNC
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3
	int iCrywolfState;	// 4
	int iOccupationState;	// 8
	int iApplyBenefit;
	int iApplyPenalty;
	int iPlusChaosRate;
	int iGemDropPenaltyRate;
	int iGettingExpPenaltyRate;
	int iMinusMonHPBenefitRate;
	int iKundunHPRefillState;
};


DWORD dwCrywolfSyncLogTickCount = 0;

void DGAnsCrywolfSync(LPBYTE lpRecv)
{
	CWP_ANS_CRYWOLFSYNC * lpMsg = (CWP_ANS_CRYWOLFSYNC *)lpRecv;

	if ( lpMsg == NULL )
		return;

	g_CrywolfSync.SetApplyBenefit(lpMsg->iApplyBenefit);
	g_CrywolfSync.SetApplyPenalty(lpMsg->iApplyPenalty);
	g_CrywolfSync.SetPlusChaosRate(lpMsg->iPlusChaosRate);
	g_CrywolfSync.SetGemDropPenaltiyRate(lpMsg->iGemDropPenaltyRate);
	g_CrywolfSync.SetGettingExpPenaltyRate(lpMsg->iGettingExpPenaltyRate);
	g_CrywolfSync.SetMonHPBenefitRate(lpMsg->iMinusMonHPBenefitRate);
	g_CrywolfSync.SetKundunHPRefillState(lpMsg->iKundunHPRefillState);

	int iOldOccupationState = g_CrywolfSync.GetOccupationState();
	g_CrywolfSync.SetCrywolfState(lpMsg->iCrywolfState);
	g_CrywolfSync.SetOccupationState(lpMsg->iOccupationState);

	if ( GetTickCount() > (dwCrywolfSyncLogTickCount + 60000) )
	{
		g_Log.AddC(TColor::Blue,  "[Crywolf Sync] Occupation: %d, State: %d, Benefit: %d, Penalty: %d, PlusChaosRate: %d, GemDropPenaltyRate: %d, ExpPenaltyRate: %d, MinusMonHPBenefitRate: %d, KundunHPRefillState: %d",
			lpMsg->iOccupationState, lpMsg->iCrywolfState, lpMsg->iApplyBenefit, lpMsg->iApplyPenalty, lpMsg->iPlusChaosRate, lpMsg->iGemDropPenaltyRate, lpMsg->iGettingExpPenaltyRate, lpMsg->iMinusMonHPBenefitRate, lpMsg->iKundunHPRefillState);
		dwCrywolfSyncLogTickCount = GetTickCount();
	}
}

struct CWP_REQ_CRYWOLFINFOLOAD
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
};

void GDReqCrywolfInfoLoad(int iMapSvrGroup)
{
	if ( iMapSvrGroup <0 )
		return;

	CWP_REQ_CRYWOLFINFOLOAD pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xB1, sizeof(CWP_REQ_CRYWOLFINFOLOAD));
	pMsg.wMapSvrNum = iMapSvrGroup;

	wsDataCli.DataSend((PCHAR)&pMsg, pMsg.h.size);
}


struct CWP_ANS_CRYWOLFINFOLOAD
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3
	int iCrywolfState;	// 4
	int iOccupationState;	// 8
};

void DGAnsCrywolfInfoLoad(LPBYTE lpRecv)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		return;
	}

	CWP_ANS_CRYWOLFINFOLOAD * lpMsg = (CWP_ANS_CRYWOLFINFOLOAD *)lpRecv;

	if(lpMsg == NULL)
	{
		return;
	}

	int iResult;

	if( true != FALSE && lpMsg->iOccupationState >= 0 && lpMsg->iOccupationState <= 2)
	{
		iResult = 1;
	}
	else
	{
		iResult = 0;
	}

	lpMsg->btResult = iResult;

	if((iResult & 0xFF) != 0)
	{
		g_Crywolf.ApplyCrywolfDBInfo(lpMsg->iCrywolfState,lpMsg->iOccupationState);
		return;
	}

	g_Log.AddC(TColor::Red, "[ Crywolf ] Incorrect DB OccupationState!!!");
}

struct CWP_REQ_CRYWOLFINFOSAVE
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iCrywolfState;	// 8
	int iOccupationState;	// C
};


void GDReqCrywolfInfoSave(int iMapSvrGroup, int iCrywolfState, int iOccupationState)
{
	if ( iMapSvrGroup <0 )
		return;

	CWP_REQ_CRYWOLFINFOSAVE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xB2, sizeof(CWP_REQ_CRYWOLFINFOSAVE));
	pMsg.wMapSvrNum = iMapSvrGroup;
	pMsg.iCrywolfState = iCrywolfState;
	pMsg.iOccupationState = iOccupationState;

	wsDataCli.DataSend((PCHAR)&pMsg, pMsg.h.size);
}



void GDReqInGameShopItemList(int aIndex, BYTE InventoryType, BYTE InventoryNum)
{
	ISHOP_REQ_ITEMLIST pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xD2, 0x02, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, 11);
	pMsg.aIndex = aIndex;
	pMsg.InvType = InventoryType;
	pMsg.InvNum = InventoryNum;

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

void DGAnsInGameShopItemList(LPBYTE lpRecv)
{
	ISHOP_ANS_ITEMLIST * lpMsg = (ISHOP_ANS_ITEMLIST *)(lpRecv);
	ISHOP_ITEMLIST * lpMsgBody = (ISHOP_ITEMLIST *)(lpRecv+sizeof(ISHOP_ANS_ITEMLIST));

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	g_CashShop.GCCashInventoryItemCount(lpObj, lpRecv);
}

void GDReqInGameShopPoint(int aIndex)
{
	ISHOP_REQ_POINT pMsg = {0};

	PHeadSetB((LPBYTE)&pMsg, 0xD1, sizeof(pMsg));
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, 11);
	pMsg.aIndex = aIndex;

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

// dump 1403C6B30: S22 has two balances, WCoin (+0x14) and GoblinPoint (+0x18), negative values become 0
void DGAnsInGameShopPoint(ISHOP_ANS_POINT *lpMsg)
{
	if(lpMsg->aIndex < g_ConfigRead.server.GetObjectStartUserIndex() || lpMsg->aIndex > g_ConfigRead.server.GetObjectMax())
		return;

	if (lpMsg->WCoin < 0)
	{
		lpMsg->WCoin = 0;
	}

	if (lpMsg->GoblinPoint < 0)
	{
		lpMsg->GoblinPoint = 0;
	}

	gObj[lpMsg->aIndex].m_PlayerData->m_WCoinC = lpMsg->WCoin;
	gObj[lpMsg->aIndex].m_PlayerData->m_WCoinP = lpMsg->GoblinPoint;	// the DS charges any coin type != 0 to GoblinPoint
	gObj[lpMsg->aIndex].m_PlayerData->m_GoblinPoint = lpMsg->GoblinPoint;

	g_CashShop.GCCashPoint(&gObj[lpMsg->aIndex]);
}

// dump 1403C6BB0 (CoinMng add 1402D3860): D7:00 WZ_IBS_AddCoin; a negative Coin goes as D7:01 WZ_IBS_DecCoin with the
// amount (1403C6DB0, CoinMng charge 1402D3700). Type: 0 WCoin, 1 Goblin Point (the S22 procedures, 9.5 had 2 for Goblin)
void GDReqInGameShopPointAdd(int aIndex, BYTE Type, float Coin)
{
	ISHOP_POINT_ADD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xD7, (Coin < 0.0f) ? 0x01 : 0x00, sizeof(pMsg));

	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, 11);
	pMsg.Type = Type;
	pMsg.Coin = (Coin < 0.0f) ? -Coin : Coin;

	wsDataCli.DataSend((PCHAR)&pMsg, pMsg.h.size);
}

// dump 1403C6CC0: D7:00 for an account (user index 0), used by the coins given to the master of the castle owner guild
void GDReqInGameShopPointAddByAccount(LPSTR szAccountID, BYTE Type, float Coin, LPSTR szFunction)
{
	ISHOP_POINT_ADD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xD7, 0x00, sizeof(pMsg));

	pMsg.aIndex = 0;
	memcpy(pMsg.AccountID, szAccountID, 11);
	pMsg.Type = Type;
	pMsg.Coin = Coin;

	wsDataCli.DataSend((PCHAR)&pMsg, pMsg.h.size);

	g_Log.Add("[%s] Add Coin. Type[%d] Amount[%f] Added By[%s]", pMsg.AccountID, Type, (double)Coin, szFunction);
}

void DGAnsInGameShopItemBuy(LPBYTE lpRecv)
{
	ISHOP_ITEM_BUYANS * pItem = (ISHOP_ITEM_BUYANS *)(lpRecv);

	// before GCCashItemBuy, which asks for the new balance
	g_CashShop.FinishPendingPurchase(pItem->aIndex, pItem->AccountID, false, pItem->ID2, pItem->ID3, pItem->Result);

	// the user may have left and the index may belong to another account
	if (gObjIsAccontConnect(pItem->aIndex, pItem->AccountID) == FALSE)
	{
		return;
	}

	g_CashShop.GCCashItemBuy(&gObj[pItem->aIndex], pItem->ID1, pItem->ID2, pItem->ID3, pItem->Result);
}

// dump 1403C6F10: C2 D5 of 0x58 bytes; szExtra is the 50-character Description of the ItemInfo record (+0x29,
// CItemShop::LoadItemInfo): empty when NULL
void GDReqInGameShopItemBuy(int aIndex, int ID1, int ID2, int ID3, int Price, BYTE CoinType, const char * szExtra)
{
	ISHOP_ITEM_BUY pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0xD5, sizeof(pMsg));

	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, 11);
	pMsg.ID1 = ID1;
	pMsg.ID2 = ID2;
	pMsg.ID3 = ID3;
	pMsg.Price = Price;
	pMsg.CoinType = CoinType;

	if (szExtra != NULL)
	{
		strncpy(pMsg.szExtra, szExtra, sizeof(pMsg.szExtra) - 1);
	}

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

void GDReqInGameShopItemUse(int aIndex, int UniqueCode, int AuthCode)
{
	ISHOP_ITEM_USE pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0xD9, sizeof(pMsg));

	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, 11);
	pMsg.UniqueCode = UniqueCode;
	pMsg.AuthCode = AuthCode;

	wsDataCli.DataSend((PCHAR)&pMsg, pMsg.h.size);
}

void DGAnsInGameShopItemUse(ISHOP_ITEM_USEANS * lpMsg)
{
	if(!ObjectMaxRange(lpMsg->aIndex))
		return;

	g_CashShop.GCCashInventoryItemUse(&gObj[lpMsg->aIndex], lpMsg->Result, lpMsg->UniqueCode, lpMsg->AuthCode, lpMsg->ID1, lpMsg->ID2, lpMsg->ID3);
}

// dump 1403C7120: C2 D6 of 0x98 bytes, message of 41 bytes, szExtra as in GDReqInGameShopItemBuy
void GDReqInGameShopItemGift(int aIndex, int ID1, int ID2, int ID3, int Price, BYTE CoinType, char Target[11], char Message[200], const char * szExtra)
{
	ISHOP_ITEM_GIFT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0xD6, sizeof(pMsg));

	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, 11);
	pMsg.ID1 = ID1;
	pMsg.ID2 = ID2;
	pMsg.ID3 = ID3;
	pMsg.Price = Price;
	pMsg.CoinType = CoinType;
	memcpy(pMsg.TargetName, Target, 11);
	memcpy(pMsg.Name, gObj[aIndex].Name, 11);
	memcpy(pMsg.Message, Message, sizeof(pMsg.Message) - 1);

	if (szExtra != NULL)
	{
		strncpy(pMsg.szExtra, szExtra, sizeof(pMsg.szExtra) - 1);
	}

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

void DGAnsInGameShopItemGift(LPBYTE lpRecv)
{
	ISHOP_ITEM_GIFTANS * pItem = (ISHOP_ITEM_GIFTANS *)(lpRecv);

	// before GCCashItemGift, which asks for the new balance
	g_CashShop.FinishPendingPurchase(pItem->aIndex, pItem->AccountID, true, pItem->ID2, pItem->ID3, pItem->Result);

	// the user may have left and the index may belong to another account
	if (gObjIsAccontConnect(pItem->aIndex, pItem->AccountID) == FALSE)
	{
		return;
	}

	g_CashShop.GCCashItemGift(&gObj[pItem->aIndex], pItem->ID1, pItem->ID2, pItem->ID3, pItem->Result);
}

void GDReqInGameShopItemDelete(int aIndex, int UniqueCode, int AuthCode)
{
	ISHOP_ITEM_DELETE pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0xDB, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN+1);
	pMsg.UniqueCode = UniqueCode;
	pMsg.AuthCode = AuthCode;

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

void GDReqInGameShopItemRollbackUse(int aIndex, int UniqueCode, int AuthCode)
{
	ISHOP_ITEM_ROLLBACK pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0xDC, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN + 1);
	pMsg.UniqueCode = UniqueCode;
	pMsg.AuthCode = AuthCode;

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_140531020 / sub_1405310A0: requested when the character joins
void GDReqMuBotLoad(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	MUBOT_DATA pMsg{};

	PHeadSetW((LPBYTE)&pMsg, 0xAE, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_140531140
void GDReqMuBotSave(int aIndex, BYTE * MuBotData)
{
	if (ObjectMaxRange(aIndex) == FALSE || MuBotData == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	MUBOT_DATA pMsg{};

	PHeadSetW((LPBYTE)&pMsg, 0xAF, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	memcpy(pMsg.MuBotData, MuBotData, MUBOT_DATA_SIZE);

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_140531260: the user check is Type == OBJ_USER, the AE (512 bytes) goes to the client first
// and the off-level helper settings are only set while the off-level system is enabled (141E7CAA0 = g_OffLevel.b_Enabled)
void DGAnsMuBotData(MUBOT_DATA * lpMsg)
{
	if (lpMsg->h.c != 0xC2 || MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) < sizeof(*lpMsg) || lpMsg->h.headcode != 0xAE ||
		ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (strncmp(lpObj->AccountID, lpMsg->AccountID, MAX_ACCOUNT_LEN) != 0 || strncmp(lpObj->Name, lpMsg->Name, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	GSProtocol.GCAnsMuBotData(lpObj->m_Index, lpMsg->btUnk, lpMsg->MuBotData);

	if (g_OffLevel.b_Enabled == true)
	{
		g_OffLevel.SetHelperSettings(lpObj->m_Index, lpMsg->MuBotData);
	}
}

// Type 1: account (S22 sends it to the JoinServer, GJ 0xFD, dump 14063DE50), Type 0: character CtlCode (GD 0xFA)
void GDReqBanUser(int aIndex, BYTE Type, BYTE Ban)
{
	if(Type == 1)
	{
		GJReqAccountBanUpdate(gObj[aIndex].AccountID, Ban, 1, 0);
	}
	else
	{
		GDReqSetCharacterCtlCode(gObj[aIndex].Name, Ban);
	}
}

// dump 1403C7430: GD 0xFA sets the CtlCode of the character; with 1 the character (if online) gets the FA:A5 disconnect
void GDReqSetCharacterCtlCode(char * szName, BYTE btCtlCode)
{
	BAN_REQ_USER pBan;

	memset(&pBan, 0, sizeof(pBan));
	PHeadSetB((LPBYTE)&pBan, 0xFA, sizeof(pBan));
	strncpy(pBan.Name, szName, sizeof(pBan.Name));
	pBan.CtlCode = btCtlCode;

	wsDataCli.DataSend((PCHAR)&pBan, pBan.h.size);

	if (btCtlCode == 1)
	{
		LPOBJ lpTarget = gObjFind(szName);	// dump 140691FC0

		if (lpTarget != NULL)
		{
			GSProtocol.GCSendDisableReconnect(lpTarget->m_Index);	// FA:A5, dump 140615B70
		}
	}
}

// dump 1403C6EC0 -> 14032DAB0: C3:05, the DataServer sends it when the GameServer logs in (DS dump 140025210)
void DGSiegeMasterAccount(SDHP_SIEGE_MASTER_ACCOUNT * lpMsg)
{
	g_CastleSiegeSync.SetCastleOwnerMasterAccount(lpMsg->AccountID);
}

// dump 1403CD890: C3:30 with the character save, the DataServer stores it only with [DataServer] PKClearCooldown = 1
void GDReqPkClearCooldownSave(int aIndex)
{
	SDHP_PK_CLEAR_COOLDOWN pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x30, sizeof(pMsg));
	pMsg.iIndex = gObj[aIndex].m_PlayerData->m_iCharacterDbNumber;
	pMsg.i64Epoch = gObj[aIndex].m_PlayerData->m_i64PkClearEpoch;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1403CD930; DataServer sub_140026A20: C1:C3:30 after the character info.
void DGPkClearCooldownLoad(SDHP_PK_CLEAR_COOLDOWN * lpMsg)
{
	if (lpMsg->h.c != 0xC1 || lpMsg->h.size < sizeof(*lpMsg) || lpMsg->h.headcode != 0xC3 || lpMsg->h.subcode != 0x30 ||
		ObjectMaxRange(lpMsg->iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	lpObj->m_PlayerData->m_i64PkClearEpoch = lpMsg->i64Epoch;

	g_Log.AddC(TColor::LightGreen, "(%d)[%s][%s] PKClear Set Epoch %I64d", lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_i64PkClearEpoch);
}

// S22 IGC.GameServer_R_dump.exe sub_1403CDB70; DataServer sub_140026C50: C1:C3:42 with Character.id and value.
void DGValueLimitLoad(SDHP_VALUE_LIMIT * lpMsg)
{
	if (lpMsg->h.c != 0xC1 || lpMsg->h.size < sizeof(*lpMsg) || lpMsg->h.headcode != 0xC3 || lpMsg->h.subcode != 0x42 ||
		ObjectMaxRange(lpMsg->iUserIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_iCharacterDbNumber != lpMsg->iCharacterId)
	{
		return;
	}

	lpObj->m_PlayerData->m_btValueLimitKind = (BYTE)lpMsg->iKind;
	lpObj->m_PlayerData->m_iValueLimit = lpMsg->iValue;

	// the dump prints the int with %I64d
	g_Log.AddC(TColor::LightGreen, "(%d)[%s][%s] SetLimits %d", lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_iValueLimit);
}

// dump 1403CDC10: C3:43, the DataServer cleared the limits of kind 1 at the day change (DS dump 140026DD0)
void DGValueLimitDailyReset()
{
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObjIsConnectedGP(n) == TRUE)
		{
			gObj[n].m_PlayerData->m_iValueLimit = 0;
		}
	}
}

// dump 1403CDC80: C3:43 with the character save, only on the server of Plugins\IceWindValley.xml ServerCode
void GDReqValueLimitSave(int aIndex)
{
	if (g_ConfigRead.server.GetGameServerCode() != g_IceWindValley.GetServerCode())
	{
		return;
	}

	SDHP_VALUE_LIMIT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x43, sizeof(pMsg));
	pMsg.iKind = 1;
	pMsg.iCharacterId = gObj[aIndex].m_PlayerData->m_iCharacterDbNumber;
	pMsg.iValue = gObj[aIndex].m_PlayerData->m_iValueLimit;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1403CE0D0: C3:60, Married = 0 / MarryName = NULL of the character in the database
void GDReqOfflineDivorce(char * szName)
{
	SDHP_DIVORCE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x60, sizeof(pMsg));
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump CMarry::Divorce 14050DA60: C3:61, the DataServer sends it back as C3:62 to the servers of the map server group
void GDReqDivorceMultiCast(char * szName)
{
	SDHP_DIVORCE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x61, sizeof(pMsg));
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1403CE150: C3:62, the spouse of a character that divorced (text 392)
void DGDivorceMultiCast(SDHP_DIVORCE * lpMsg)
{
	char szName[MAX_ACCOUNT_LEN + 1];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, lpMsg->szName, MAX_ACCOUNT_LEN);

	if (strcmp(szName, "") == 0)
	{
		return;
	}

	LPOBJ lpObj = gObjFind(szName);	// dump 140691FC0

	if (lpObj == NULL)
	{
		return;
	}

	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		GDReqOfflineDivorce(szName);
		g_Log.Add("[Marry] Offline Divorce: [%s]", szName);
		return;
	}

	lpObj->Married = 0;
	lpObj->MarryName[0] = 0;	// the dump clears both bytes with one WORD
	GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,392), lpObj->m_Index, 1);

	g_Log.Add("[Marry] MultiCast Divorce: [%s]", lpObj->Name);
}

struct SDHP_EXPANDEDWAREHOUSE_SET
{
	PBMSG_HEAD h;
	char AccountID[11];
	BYTE ExpansionType;
	BYTE ExpansionLevel;
};

void GDSetExpWare(int aIndex, BYTE ExpansionType, BYTE ExpansionLevel)
{
	SDHP_EXPANDEDWAREHOUSE_SET pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0xDA, sizeof(pMsg));

	pMsg.ExpansionType = ExpansionType;

	if(pMsg.ExpansionType == 2)
	{
		memcpy(pMsg.AccountID, gObj[aIndex].AccountID, 11);
	}
	else
	{
		memcpy(pMsg.AccountID, gObj[aIndex].Name, 11);
	}

	pMsg.ExpansionLevel = ExpansionLevel;

	wsDataCli.DataSend((PCHAR)&pMsg, pMsg.h.size);
}

void GDCharCardBuy(char AccountID[11], BYTE Type)
{
	ISHOP_CHARCARD_BUY pCard;

	PHeadSetB((LPBYTE)&pCard, 0xD4, sizeof(pCard));

	memcpy(pCard.AccountID, AccountID, 11);

	pCard.Type = Type;

	wsDataCli.DataSend((PCHAR)&pCard, pCard.h.size);
}

void DGSetWarehouseList(PMSG_ANS_WARESAVE *lpMsg)
{
	if(!ObjectMaxRange(lpMsg->iIndex))
	{
		return;
	}

	if(gObj[lpMsg->iIndex].Type != OBJ_USER)
	{
		return;
	}

	gObj[lpMsg->iIndex].WarehouseSaveLock = FALSE;

	if (lpMsg->CloseWindow == TRUE)
	{
		gObj[lpMsg->iIndex].m_btOpenWarehouse = FALSE;
		gObj[lpMsg->iIndex].WarehouseTick = GetTickCount();

		if (gObj[lpMsg->iIndex].m_IfState.use == 1 && gObj[lpMsg->iIndex].m_IfState.type == 6)
		{
			gObjSetIfState(lpMsg->iIndex, 0, 0, 0, __FUNCTION__);	// dump 1403C76BF
		}

		LuaPlugin_OnCloseWarehouse(lpMsg->iIndex);	// Plugins\LuaAPI (dump DGSetWarehouseList)
	}

	g_Log.Add("[%s][%s] Warehouse save OK (WindowClose:%d)", gObj[lpMsg->iIndex].AccountID, gObj[lpMsg->iIndex].Name, lpMsg->CloseWindow);
}

void GDReqSecLock(int aIndex, int Code)
{
	SECLOCK_REQ_SAVE pLock;

	memset(&pLock, 0, sizeof(pLock));
	PHeadSubSetB((LPBYTE)&pLock, 0xFB, 0x00, sizeof(pLock));

	memcpy(pLock.AccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN);

	pLock.Code = Code;

	wsDataCli.DataSend((char *)&pLock, pLock.h.size);
}

// DataServer FB:01 (dump 1403C77E0, DS 14001D450): AccountCharacter.ILC, /itemlock
void GDReqItemLock(int aIndex, int Code)
{
	SECLOCK_REQ_SAVE pLock;

	memset(&pLock, 0, sizeof(pLock));
	PHeadSubSetB((LPBYTE)&pLock, 0xFB, 0x01, sizeof(pLock));

	memcpy(pLock.AccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN);

	pLock.Code = Code;

	wsDataCli.DataSend((char *)&pLock, pLock.h.size);
}

void ReqSavePlayerKiller(short kIndex, short vIndex)
{
	DS_SAVE_PLAYERKILLER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFE, 0x10, sizeof(pMsg));
	memcpy(pMsg.Victim,gObj[vIndex].Name,10);
	memcpy(pMsg.Killer,gObj[kIndex].Name,10);
	pMsg.ServerType = g_ConfigRead.server.GetServerType();
	pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode();
	pMsg.MapNumber = gObj[kIndex].MapNumber;
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void GDReqArcaBattleGuildJoin(OBJECTSTRUCT *obj)
{
	_tagPMSG_REQ_ARCA_BATTLE_GUILD_JOIN_DS pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF8;
	pMsg.h.subcode = 0x30;
	memcpy(pMsg.szGuildMaster, obj->Name, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szGuildName, obj->m_PlayerData->lpGuild->Name, MAX_GUILD_LEN+1);
	pMsg.wNumber = obj->m_Index;
	pMsg.dwGuild= obj->m_PlayerData->GuildNumber;
	wsDataCli.DataSend((char*) &pMsg, pMsg.h.size);
}

void DGAnsArcaBattleGuildJoin(_tagPMSG_ANS_ARCA_BATTLE_GUILD_JOIN_DS *lpMsg)
{
	_tagPMSG_ANS_ARCA_BATTLE_JOIN pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF8;
	pMsg.h.subcode = 0x31;
	pMsg.btResult = lpMsg->btResult;
	IOCP.DataSend(lpMsg->wNumber, (LPBYTE)&pMsg, sizeof(pMsg));
}

void DGAnsArcaBattleGuildJoinSelect(_tagPMSG_ANS_ARCA_BATTLE_GUILD_JOIN_DS *lpMsg)
{
	_tagPMSG_ANS_ARCA_BATTLE_JOIN pMsg; 
	int aIndex = lpMsg->wNumber;

	if ( ObjectMaxRange(aIndex) == false )
		return;

	if ( gObj[aIndex].Type != OBJ_USER )
		return;

	LPOBJ lpObj = &gObj[aIndex];

	if ( gObjIsConnected(aIndex) )
	{
		switch ( lpMsg->btResult )
		{
			case 0:
				g_Log.Add("[ArcaBattle] [%s][%s][%s] ArcaBattle Guild Join",gObj[aIndex].AccountID,gObj[aIndex].Name,gObj[aIndex].m_PlayerData->GuildName);
				GDReqArcaBattleGuildJoin(lpObj);
				return;

			case 1:
				g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Join Fail to Not Guild Master", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 2:
				g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Join Fail to Below Guild Member", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 3:
				g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Join Fail to Guild Over", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 4:
				g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Join Fail to be Guild Name Same", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 5:
				g_Log.Add("[ArcaBattle] [%s][%s] (Guild Master) ArcaBattle Join Fail to Time Over", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 6:
				g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Join Fail to not enough Guild Rank", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			default:
				g_Log.Add("[ArcaBattle] [%s][%s] GuildJoin Error Result : %d", gObj[aIndex].AccountID, gObj[aIndex].Name, lpMsg->btResult);
				break;
		}

		pMsg.h.c = 0xC1;
		pMsg.h.size = sizeof(pMsg);
		pMsg.h.headcode = 0xF8;
		pMsg.h.subcode = 0x31;
		pMsg.btResult = lpMsg->btResult;
        IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

void GDReqArcaBattleGuildMemberJoin(OBJECTSTRUCT *obj)
{
	_tagPMSG_REQ_ARCA_BATTLE_GUILD_MEMBER_JOIN_DS pMsg; 

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF8;
	pMsg.h.subcode = 0x32;
	memcpy(pMsg.szCharName, obj->Name, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szGuildName, obj->m_PlayerData->lpGuild->Name, MAX_GUILD_LEN+1);
	pMsg.dwGuild = obj->m_PlayerData->GuildNumber;
	pMsg.wNumber = obj->m_Index;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

void DGAnsArcaBattleGuildMemberJoin(_tagPMSG_ANS_ARCA_BATTLE_GUILD_MEMBER_JOIN_DS *lpMsg)
{
	_tagPMSG_ANS_ARCA_BATTLE_JOIN pMsg; 
	int aIndex = lpMsg->wNumber;

	if ( ObjectMaxRange(aIndex) == false )
		return;

	if ( gObj[aIndex].Type != OBJ_USER )
		return;

	LPOBJ lpObj = &gObj[aIndex];

	if ( gObjIsConnected(aIndex) )
	{
		switch ( lpMsg->btResult )
		{
			case 0:
				g_Log.Add("[ArcaBattle] [%s][%s][%s] ArcaBattle Guild Member Join" ,gObj[aIndex].AccountID,gObj[aIndex].Name,gObj[aIndex].m_PlayerData->GuildName);
				break;	// the player hears of the success, as the master does with F8:31 (it said nothing before)

			case 7:
				g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Join Fail to Not Guild Member", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 8:
				g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Join Fail to be Name Same", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 9:
				g_Log.Add("[ArcaBattle] [%s][%s] (Guild Member) ArcaBattle Join Fail to Guild Member Over", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 10:
				g_Log.Add("[ArcaBattle] [%s][%s] (Guild Member) ArcaBattle Join Fail to Time Over", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 13:
				g_Log.Add("[ArcaBattle] [%s][%s] (Guild Master) ArcaBattle Join Fail GuildMaster Will be Registered Automatically", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			case 14:
				g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Join Fail to Guild Master Join Time ", gObj[aIndex].AccountID, gObj[aIndex].Name);
				break;

			default:
				g_Log.Add("[ArcaBattle] [%s][%s] GuildMemberJoin Error Result : %d", gObj[aIndex].AccountID, gObj[aIndex].Name, lpMsg->btResult);
				break;
		}

		pMsg.h.c = 0xC1;
		pMsg.h.size = sizeof(pMsg);
		pMsg.h.headcode = 0xF8;
		pMsg.h.subcode = 0x33;
		pMsg.btResult = lpMsg->btResult;
        IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

void GDReqArcaBattleEnter(OBJECTSTRUCT *obj, BYTE btEnterSeq)
{
	_tagPMSG_REQ_ARCA_BATTLE_ENTER_DS pMsg; 

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xF8;
	pMsg.h.subcode = 0x34;
	pMsg.h.size = sizeof(pMsg);
	memcpy(pMsg.szCharName, obj->Name, MAX_ACCOUNT_LEN+1);
	pMsg.wNumber = obj->m_Index;
	pMsg.btEnterSeq = btEnterSeq;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

void DGAnsArcaBattleEnter(_tagPMSG_ANS_ARCA_BATTLE_ENTER_DS *lpMsg)
{
	int aIndex = lpMsg->wNumber;

	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	if (gObj[aIndex].Teleport != FALSE || gObj[aIndex].m_ActState.Move != 0)	// dump 1403C8042
	{
		return;
	}

	if (lpMsg->btResult == 11)
	{
		g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Enter Fail to Not Join Guild Master", gObj[aIndex].AccountID, gObj[aIndex].Name);
	}

	else if (lpMsg->btResult == 12)
	{
		g_Log.Add("[ArcaBattle] [%s][%s] ArcaBattle Enter Fail to Not Play Time", gObj[aIndex].AccountID, gObj[aIndex].Name);
	}

	else if(lpMsg->btResult == 0)
	{
		if (lpMsg->btEnterSeq == TRUE)
		{
			gObjMoveGate(aIndex, 426);
			g_Log.Add("[ArcaBattle] [%s][%s][%s] ArcaBattle Enter", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].m_PlayerData->GuildName);
			return;
		}
	}

	else
	{
		g_Log.Add("[ArcaBattle] [%s][%s] Enter Error Result : %d", gObj[aIndex].AccountID, gObj[aIndex].Name, lpMsg->btResult);
		return;
	}

	// S22 ArcaBattle.xml DestroyPartyWhenEnter (dump 1403C80D8): the player leaves his party (Number 0, own name),
	// as a party matching member (nType 1, btDelType 2) when he uses the party matching
	if (g_ArcaBattle.IsDestroyPartyWhenEnter() == true && gObj[aIndex].PartyNumber >= 0)
	{
		PMSG_PARTYDELUSER pDelMsg;
		pDelMsg.Number = 0;
		memcpy(pDelMsg.szTargetName, gObj[aIndex].Name, MAX_ACCOUNT_LEN + 1);

		if (gObj[aIndex].m_PlayerData->m_bUsePartyMatching == true)
			GSProtocol.CGPartyDelUser(&pDelMsg, aIndex, 1, 2);
		else
			GSProtocol.CGPartyDelUser(&pDelMsg, aIndex, 0, 0);
	}

	_tagPMSG_ANS_ARCA_BATTLE_JOIN pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF8;
	pMsg.h.subcode = 0x35;
	pMsg.btResult = lpMsg->btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void DGAnsArcaBattleWinGuildInfo(_tagPMSG_ANS_AB_WIN_GUILD_INFO_DS *lpMsg)
{
	g_ArcaBattle.AddArcaBattleWinGuildInfo(lpMsg->m_stABWinGuildInfoDS, lpMsg->btGuildCnt);
}

void DGReqArcaBattleProcMultiCast(_tagPMSG_ANS_AB_PROC_STATE_DS *lpMsg)
{
	if ( !g_ArcaBattle.IsArcaBattleServer() )
	{
		g_ArcaBattle.SetState(lpMsg->btProcState);
	}

	g_Log.Add("[ArcaBattle] ArcaBattle Proc State [%d]", lpMsg->btProcState);
}

void GDAnsJoinMemberUnder(_tagPMSG_ANS_AB_JOIN_MEMBER_UNDER_DS *lpMsg)
{
	_tagPMSG_ANS_AB_JOIN_MEMBER_UNDER pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF8;
	pMsg.h.subcode = 0x3E;
	pMsg.btMinGuildMember = g_ArcaBattle.GetJoinMemberCnt();

	for (int i = 0; i < lpMsg->btGuildCnt; ++i)
	{
		_GUILD_INFO_STRUCT * lpGuild = Guild.SearchGuild(lpMsg->GuildMemberCnt[i].szGuildNames);

		if (lpMsg->GuildMemberCnt[i].btGuildMemberCnt < g_ArcaBattle.GetJoinMemberCnt() && lpGuild != NULL)
		{
			for (int j = 0; j < 80; j++)
			{
				if (lpGuild->GuildStatus[j] == GUILD_MASTER)
				{
					if (gObjIsConnected(lpGuild->Index[j]) == 1)
					{
						pMsg.btGuildMemberCnt = lpMsg->GuildMemberCnt[i].btGuildMemberCnt;
						IOCP.DataSend(lpGuild->Index[j], (LPBYTE)&pMsg, pMsg.h.size);
					}

					break;
				}
			}
		}
	}
}

void DGAns_CCF_Info_Notify(SDHP_ANS_CCF_INFO_NOTIFY *lpMsg)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	char *szTemp;

	switch (lpMsg->nType)
	{ 
		case 1:
			szTemp = "Preliminary Battle";
			break;
		case 2:
			szTemp = "Semi Final Battle";
			break;
		case 3:
			szTemp = "The final battle";
			break;
	}

	char szMsg[256];

	for (int nUser = g_ConfigRead.server.GetObjectStartUserIndex(); nUser < g_ConfigRead.server.GetObjectMax(); nUser++)
	{
		LPOBJ lpObj = &gObj[nUser];

		if (gObjIsConnected(nUser) && lpObj->Type == OBJ_USER)
		{
			memset(szMsg, 0x00, sizeof(szMsg));
			sprintf(szMsg, Lang.GetText(gObj[nUser].m_iLangID,567), szTemp, lpMsg->nMin);

			GSProtocol.GCServerMsgStringSend(szMsg, nUser, 0);
		}
	}
}

void DGAns_GetCCFPermission(SDHP_ANS_CCF_GETPERMISSION *lpMsg)
{
	if (gObjIsConnected(lpMsg->nIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->nIndex];

	BYTE byCCF_Enter_Result = -1;

	if (lpMsg->nResult)
	{
		byCCF_Enter_Result = 3;
	}

	else
	{
		if (lpObj->m_byCCF_CanEnter != 0xFF || lpObj->m_bCCF_UI_Using != TRUE)
		{
			byCCF_Enter_Result = 6;
		}

		else
		{
			DWORD nNowTick = GetTickCount();
			DWORD nUserTick = lpObj->m_nCCF_CertiTick;
			DWORD nTickGap = nNowTick - nUserTick;
			if (nTickGap >= 60000)
				byCCF_Enter_Result = 4;
			else
				byCCF_Enter_Result = 0;
		}
	}

	PMSG_RESULT_CCF_ENTERCHECK pResult;

	PHeadSubSetB((LPBYTE)&pResult, 0xAF, 0x05, sizeof(pResult));

	if (byCCF_Enter_Result)
	{
		pResult.byResult = 3;
		pResult.byRemainTime = 0;
		pResult.byRemainTime_LOW = 0;

		IOCP.DataSend(lpMsg->nIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[Chaos Castle Survival][DGAns_GetCCFPermission] ACC:%s, NAME:%s byCCF_Enter_Result:%d ", lpObj->AccountID, lpObj->Name, byCCF_Enter_Result);
		lpObj->m_byCCF_CanEnter = 0;
		lpObj->m_bCCF_UI_Using = false;
	}

	else
	{
		int nResult = GSProtocol.CGReqEnterChaosCastleFinal(lpMsg->nIndex);

		if (nResult)
		{
			g_Log.Add("[CGReqCCF_EnterCheck][CGReqEnterChaosCastleFinal] ACC :%s , NAME :%s return :%d ", lpObj->AccountID, lpObj->Name, nResult);
		}
	}
}

void GCMuunInventoryItemListSend(int aIndex)
{
	int itemcount;
	OBJECTSTRUCT *lpObj;
	BYTE sendBuf[4096];
	unsigned int pMsgILSize;
	unsigned int sOfs;
	PMSG_INVENTORYLIST pMsgIL;
	PMSG_INVENTORYLISTCOUNT pMsgILC;

	sOfs = 6;
	pMsgILSize = 13;
	lpObj = &gObj[aIndex];
	itemcount = 0;
	for (int n = 0; n < MUUN_INVENTORY_SIZE; ++n)
	{
		if (lpObj->pMuunInventory[n].IsItem() == 1)
		{
			if (lpObj->pMuunInventory[n].m_bItemExist)
			{
				/*			pMsgIL.Pos = n;
			ItemByteConvert(pMsgIL.ItemInfo,lpObj->pInventory[n]);
			memcpy(&sendBuf[sOfs], &pMsgIL, pMsgILSize);
			itemcount++;
			sOfs += pMsgILSize;*/
				pMsgIL.Pos = n;
				//memcpy(&sendBuf[3920], &lpObj->pMuunInventory[n], 0xC8u);
				ItemByteConvert(pMsgIL.ItemInfo, lpObj->pMuunInventory[n]);
				memcpy(&sendBuf[sOfs], &pMsgIL, pMsgILSize);
				++itemcount;
				sOfs += pMsgILSize;
			}
		}
	}

	pMsgILC.h.c = 0xC4;
	pMsgILC.h.headcode = 0x4E;
	pMsgILC.subcode = 0x02;
	pMsgILC.h.sizeH = SET_NUMBERH(sOfs);
	pMsgILC.h.sizeL = SET_NUMBERL(sOfs);
	pMsgILC.Count = itemcount;
	memcpy(sendBuf, &pMsgILC, sizeof(PMSG_INVENTORYLISTCOUNT));
	IOCP.DataSend(aIndex, sendBuf, sOfs);
}

void GDReqSaveEventInvenItem(OBJECTSTRUCT *lpObj)
{
	if (g_CMuRummyMng.IsMuRummyEventOn() == false && g_ConfigRead.data.common.EventInventoryOpen == false)
	{
		return;
	}

	if (lpObj->EventInventoryLoad == false)
	{
		return;
	}

	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	BYTE NewOption[MAX_EXOPTION_SIZE];

	for (int n = 0; n < EVENT_INVENTORY_SIZE; n++)
	{
		if (lpObj->pEventInventory[n].IsItem() == TRUE)
		{
			ItemIsBufExOption(NewOption, &lpObj->pEventInventory[n]);

			g_Log.Add("[%s][%s]EI[%d,%s,%d,%d,%d,%d]serial:[%I64d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]", 
				lpObj->AccountID, lpObj->Name, n, lpObj->pEventInventory[n].GetName(),
				lpObj->pEventInventory[n].m_Level, lpObj->pEventInventory[n].m_Option1,
				lpObj->pEventInventory[n].m_Option2, lpObj->pEventInventory[n].m_Option3,
				lpObj->pEventInventory[n].m_Number, (BYTE)lpObj->pEventInventory[n].m_Durability,
				NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6],
				lpObj->pEventInventory[n].m_SetOption, lpObj->pEventInventory[n].m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemStrengthenOption(&lpObj->pEventInventory[n]), g_kJewelOfHarmonySystem.GetItemOptionLevel(&lpObj->pEventInventory[n]),
				lpObj->pEventInventory[n].m_SocketOption[0], lpObj->pEventInventory[n].m_SocketOption[1], lpObj->pEventInventory[n].m_SocketOption[2], 
				lpObj->pEventInventory[n].m_SocketOption[3], lpObj->pEventInventory[n].m_SocketOption[4], lpObj->pEventInventory[n].m_BonusSocketOption);
		}
	}

	g_Log.Add("[EventInvenItem] [%s][%s] Event Item Save Complete.", lpObj->AccountID, lpObj->Name);

	_tagSDHP_REQ_DBEVENT_INVEN_SAVE pMsg;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);

	pMsg.h.c = 0xC2;
	pMsg.h.sizeH = HIBYTE(sizeof(pMsg));
	pMsg.h.sizeL = LOBYTE(sizeof(pMsg));
	pMsg.h.headcode = 0xE7;
	ItemByteConvert32(pMsg.dbInventory, lpObj->pEventInventory, 32);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1403C8C00: an explicit E6 load resets the existing persistence gate.
void GDReqLoadEventInvenItem(OBJECTSTRUCT *lpObj)
{
	if (g_CMuRummyMng.IsMuRummyEventOn() == false && g_ConfigRead.data.common.EventInventoryOpen == false)
	{
		return;
	}

	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	lpObj->EventInventoryLoad = false;

	_tagSDHP_REQ_DBEVENT_INVEN_LOAD pMsg{};
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);

	pMsg.aIndex = lpObj->m_Index;
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xE6;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1403C8CD0. Local correction: validate index/frame/state before reading the current object.
// E6 echoes no identity; the SDK DataServer serializes E6/E7 with the main character load on Q4.
void DGLoadEventInvenItem(_tagSDHP_ANS_DBEVENT_INVEN_LOAD * lpMsg)
{
	if (g_CMuRummyMng.IsMuRummyEventOn() == false && g_ConfigRead.data.common.EventInventoryOpen == false)
	{
		return;
	}

	if (lpMsg->h.c != 0xC2 || MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) < sizeof(*lpMsg) || lpMsg->h.headcode != 0xE6 ||
		ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];
	int aIndex = lpObj->m_Index;

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (lpObj->pEventInventory == NULL || lpObj->pEventInventoryMap == NULL || lpObj->EventInventoryLoad == true)
	{
		return;
	}

	int itype;
	int _type;
	BYTE OptionData;
	CItem item;

	memset(lpObj->pEventInventoryMap, (BYTE)-1, EVENT_INVENTORY_MAP_SIZE);

	int count = 0;
	for (int n = 0; n < EVENT_INVENTORY_SIZE; n++)
	{
		itype = lpMsg->dbItems[n*MAX_DBITEM_INFO];

		itype |= (lpMsg->dbItems[n*MAX_DBITEM_INFO + 9] & 0xF0) << 5;
		itype |= DBI_GET_TYPE_BIT13(lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_OPTION380_DATA]);
		itype |= (lpMsg->dbItems[n*MAX_DBITEM_INFO + 7] & 0x80) << 1;
		_type = itype;

		lpObj->pEventInventory[n].Clear();

		if (lpMsg->dbItems[n*MAX_DBITEM_INFO] == (BYTE)-1 && (lpMsg->dbItems[n*MAX_DBITEM_INFO + 9] & 0xF0) == 0xF0 && (lpMsg->dbItems[n*MAX_DBITEM_INFO + 7] & 0x80) == 0x80)
		{
			itype = -1;
		}

		if (IsItem(_type) == FALSE)
		{
			itype = -1;
		}

		if (_type == ITEMGET(14, 17) || _type == ITEMGET(14, 18))
		{
			if (lpMsg->dbItems[n*MAX_DBITEM_INFO + 2] == 0)
			{
				_type = -1;
			}
		}

		if (_type == ITEMGET(14, 19))
		{
			if (lpMsg->dbItems[n*MAX_DBITEM_INFO + 2] == (BYTE)-1)
			{
				itype = -1;
			}
		}

		if (itype != -1)
		{
			item.m_Level = DBI_GET_LEVEL(lpMsg->dbItems[n*MAX_DBITEM_INFO + 1]);

			if (_type != ITEMGET(14, 11))	// Box Of Luck
			{
				if (item.m_Level > 15)
				{
					item.m_Level = 0;
				}
			}

			OptionData = lpMsg->dbItems[n*MAX_DBITEM_INFO + 1];
			item.m_Option1 = DBI_GET_SKILL(OptionData);
			item.m_Option2 = DBI_GET_LUCK(OptionData);
			item.m_Option3 = DBI_GET_OPTION(OptionData);
			item.m_Option3 |= DBI_GET_DINO_OPTION(lpMsg->dbItems[n*MAX_DBITEM_INFO + 7]);
			item.m_Durability = lpMsg->dbItems[n*MAX_DBITEM_INFO + 2];
			item.m_JewelOfHarmonyOption = lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_JOH_DATA];
			item.m_ItemOptionEx = DBI_GET_380OPTION(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_OPTION380_DATA]);

			if (item.m_ItemOptionEx != 0)
			{
				item.m_Type = itype;
				if (g_kItemSystemFor380.Is380Item(&item) == FALSE)
				{
					item.m_ItemOptionEx = 0;

					g_Log.Add("[380Item][%s][%s] Invalid 380 Item Option in Event Inventory pos[%d]",
						lpObj->AccountID, lpObj->Name, n);
				}
			}

			BYTE SocketOption[5];
			BYTE SocketOptionIndex = 0xFF;
			int i = 0;
			memset(&SocketOption, 0xFF, 5);

			// dump: CItem::Convert gets the five socket bytes of every item and keeps them by item kind
			SocketOptionIndex = lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_JOH_DATA];

			for (i = 0; i < 5; i++)
			{
				SocketOption[i] = lpMsg->dbItems[((n*MAX_DBITEM_INFO) + DBI_SOCKET_1) + i];
			}

			item.m_PeriodItemOption = (lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_OPTION380_DATA] & 6) >> 1;

			item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, DBI_GET_NOPTION(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_NOPTION_DATA]), lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SOPTION_DATA], item.m_ItemOptionEx, SocketOption, SocketOptionIndex, item.m_PeriodItemOption, CURRENT_DB_VERSION);
			for (int iExt = 0; iExt < MAX_ITEM_EXTOPTION; iExt++)
			{
				item.m_ExtOption[iExt] = lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_EXTOPTION_1+iExt];
			}

			if (_type == ITEMGET(14, 7)) // Siege Potion
			{

			}

			else if ((_type >= ITEMGET(14, 0) && _type <= ITEMGET(14, 8)) || (_type >= ITEMGET(14, 35) && _type <= ITEMGET(14, 40)))
			{
				if (item.m_Durability == 0.0f)
				{
					item.m_Durability = 1.0f;
				}
			}

			else if (_type != ITEMGET(13, 10) && _type != ITEMGET(14, 29) && _type != ITEMGET(14, 21) && item.m_Level == 3)
			{
				if (item.m_Durability > item.m_BaseDurability)
				{
					item.m_Durability = item.m_BaseDurability;
				}
			}

			lpObj->pEventInventory[n].m_Option1 = item.m_Option1;
			lpObj->pEventInventory[n].m_Option2 = item.m_Option2;
			lpObj->pEventInventory[n].m_Option3 = item.m_Option3;
			lpObj->pEventInventory[n].m_JewelOfHarmonyOption = item.m_JewelOfHarmonyOption;
			lpObj->pEventInventory[n].m_ItemOptionEx = item.m_ItemOptionEx;

			DWORD hidword = MAKE_NUMBERDW(MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL1], lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL2]), MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL3], lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL4]));
			DWORD lodword = MAKE_NUMBERDW(MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL5], lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL6]), MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL7], lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL8]));
			item.m_Number = MAKEQWORD(hidword, lodword);

			gObjEventInventoryInsertItemPos(lpObj->m_Index, item, n, -1);
			gObjEventInventoryItemSet(lpObj->m_Index, n, 1);
			count++;
		}
	}

	g_Log.Add("[EventInvenItem](%s)(%s) Count: %d", lpObj->AccountID, lpObj->Name, count);

	BYTE NewOption[MAX_EXOPTION_SIZE];

	for (int n = 0; n < EVENT_INVENTORY_SIZE; n++)
	{
		if (lpObj->pEventInventory[n].IsItem() == TRUE)
		{
			ItemIsBufExOption(NewOption, &lpObj->pEventInventory[n]);

			g_Log.Add("[%s][%s]EI[%d,%s,%d,%d,%d,%d]serial:[%I64d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]",
				lpObj->AccountID, lpObj->Name, n, lpObj->pEventInventory[n].GetName(),
				lpObj->pEventInventory[n].m_Level, lpObj->pEventInventory[n].m_Option1,
				lpObj->pEventInventory[n].m_Option2, lpObj->pEventInventory[n].m_Option3,
				lpObj->pEventInventory[n].m_Number, (BYTE)lpObj->pEventInventory[n].m_Durability,
				NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6],
				lpObj->pEventInventory[n].m_SetOption, lpObj->pEventInventory[n].m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemStrengthenOption(&lpObj->pEventInventory[n]), g_kJewelOfHarmonySystem.GetItemOptionLevel(&lpObj->pEventInventory[n]),
				lpObj->pEventInventory[n].m_SocketOption[0], lpObj->pEventInventory[n].m_SocketOption[1], lpObj->pEventInventory[n].m_SocketOption[2],
				lpObj->pEventInventory[n].m_SocketOption[3], lpObj->pEventInventory[n].m_SocketOption[4], lpObj->pEventInventory[n].m_BonusSocketOption);
		}
	}

	lpObj->EventInventoryLoad = true;

	g_Log.Add("[EventInvenItem] [%s][%s] Event Item Load Complete.", lpObj->AccountID, lpObj->Name);
	GSProtocol.GCEventInventoryItemListSend(aIndex);
	g_StarterInventory.SetEventInventory(aIndex);	// dump 140499E50

	if (g_ConfigRead.data.common.EventInventoryOpen == true)
	{
		GSProtocol.GCSendEventBanner(aIndex, 1);
	}

	// dump DGLoadEventInvenItem 1403C97D9: Common.ini [EventBanner] Lunar Rabbit 4, Merry Christmas 5, New Year 6, Egg 2, Chicken 12
	static const int s_iEventBannerType[5] = { 4, 5, 6, 2, 12 };

	for (int i = 0; i < 5; i++)
	{
		if (g_ConfigRead.data.common.EventBanner[i] == true)
		{
			GSProtocol.GCSendEventBanner(aIndex, s_iEventBannerType[i]);
		}
	}

	if (g_ConfigRead.mix.MasteryUpgradeEvent == true)	// dump 1403C9873: ChaosBox.ini [Event]
	{
		GSProtocol.GCSendEventBanner(aIndex, 18);
	}

	if (g_ConfigRead.mix.PentagramUpgradeEvent == true)	// 1403C9889
	{
		GSProtocol.GCSendEventBanner(aIndex, 20);
	}
}

void GDReqSwitchWare(int aIndex, int WareID)
{
	PMSG_REQ_SWITCHWARE pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0x03, sizeof(pMsg));

	pMsg.iIndex = aIndex;
	memcpy(pMsg.szAccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN+1);
	pMsg.WarehouseID = WareID;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void DGAnsSwitchWare(PMSG_ANS_SWITCHWARE *lpMsg)
{
	int iIndex = lpMsg->iIndex;

	if (ObjectMaxRange(iIndex) == false)
	{
		return;
	}

	if (!gObjIsAccontConnect(iIndex, lpMsg->szAccountID))
	{
		return;
	}

	if (lpMsg->Result == 0)
	{
		MsgOutput(iIndex, Lang.GetText(gObj[iIndex].m_iLangID,452), lpMsg->WarehouseID);
	}

	else if (lpMsg->Result == 1)
	{
		MsgOutput(iIndex, "Internal error");
	}

	else if (lpMsg->Result == 2)
	{
		MsgOutput(iIndex, "You cannot switch warehouse now, please wait.");
	}

	else if (lpMsg->Result == 3)
	{
		MsgOutput(iIndex, "You cannot switch warehouse now, warehouse is open or still not saved");
	}

	else if (lpMsg->Result == 4)
	{
		MsgOutput(iIndex, "This is already used warehouse (%d)", lpMsg->WarehouseID);
	}
}

void DGAnsUBFAccountUserInfo(PMSG_ANS_UBF_ACCOUNT_USERINFO *lpMsg)
{
	if (!ObjectMaxRange(lpMsg->iUserIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( lpMsg->btResult == TRUE )
	{
		g_UnityBattleField.DGAnsCheckJoinedUnityBattleField(lpObj->m_Index, lpMsg->btRegisterState);
	}

	else
	{
		g_UnityBattleField.DGAnsCheckJoinedUnityBattleField(lpObj->m_Index, 0);
	}

	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE && lpMsg->btObserverMode == TRUE && (lpMsg->btRegisterState == 0 || lpMsg->btResult == 0) )
	{
		g_UnityBattleField.DGAnsCheckJoinedUnityBattleField(lpObj->m_Index, lpMsg->btRegisterState);

		g_Log.Add("[DGAnsUBFAccountUserInfo][%s][%s] LogOut, Because Not Resister State or Request To Cancel", lpObj->AccountID, lpObj->Name);
		gObjCloseSet(lpObj->m_Index, 0);
	}

	if ( lpMsg->btObserverMode == FALSE )
	{
		PMSG_ANS_UBF_INFO pResult;
		PHeadSubSetB((LPBYTE)&pResult, 0xDC, 0x01, sizeof(pResult));
		pResult.btResult = lpMsg->btRegisterState;
		IOCP.DataSend(lpMsg->iUserIndex, (LPBYTE)&pResult, pResult.h.size);
	}
}

void DGUBFRegisterAccountUserResult(PMSG_UBF_REGISTER_ACCOUNT_USER_RESULT *lpMsg)
{
	if (!ObjectMaxRange(lpMsg->iUserIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( lpMsg->btResult != TRUE )
	{
		g_Log.Add("[UBFRegisterAccountUserResult][%s][%s] UBFRegisterAccountUserResult Error :%d (0:DB fail/3: Unexpired Day)",
			lpObj->AccountID, lpObj->Name, lpMsg->btResult);
	}

	g_UnityBattleField.DGAnsJoinUnityBattleField(lpMsg->iUserIndex, lpMsg->btResult, lpMsg->nLeftSec);
}

void DGUBFAccountUserCopyResult(PMSG_UBF_ACCOUNT_USER_COPY_RESULT *lpMsg)
{
	if (!ObjectMaxRange(lpMsg->iUserIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	g_UnityBattleField.DGAnsCopyCharacterInfo(lpMsg->iUserIndex, lpMsg->btResult, lpMsg->btSubResult);
}

// dump 1403C9C60: the stored rewards go to the Gremory Case, then the text 672 and the result CD:06
void DGAnsUBFGetReward(PMSG_ANS_UBF_GET_REWARD *lpMsg)
{
	if (!ObjectMaxRange(lpMsg->iUserIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	for (int i = 0; i < 4; i++)
	{
		g_UnityBattleField.GiveRewardItemOfUnityBattleField(lpObj->m_Index, UBF_REWARD_KIND_CCF, i + 1, lpMsg->btCountCCF[i]);
		g_UnityBattleField.GiveRewardItemOfUnityBattleField(lpObj->m_Index, UBF_REWARD_KIND_DSF, i + 1, lpMsg->btCountDSF[i]);
	}

	for (int i = 0; i < 2; i++)
	{
		g_UnityBattleField.GiveRewardItemOfUnityBattleField(lpObj->m_Index, UBF_REWARD_KIND_CC, i + 1, lpMsg->btCountCC[i]);
	}

	for (int i = 0; i < 14; i++)
	{
		g_UnityBattleField.GiveRewardItemOfUnityBattleField(lpObj->m_Index, UBF_REWARD_KIND_DSN, i + 1, lpMsg->btCountDSN[i]);
	}

	if (lpMsg->btReturn == 1)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,672), lpObj->m_Index, 1);
		g_Log.Add("[UBF][DGAnsUBFGetReward][%d][%s][%s] WinnerItem Give, Success - ContentsType: %d (9:All) return : %d",
			lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpMsg->btContentsType, lpMsg->btReturn);
	}
	else
	{
		g_Log.Add("[UBF][DGAnsUBFGetReward][%d][%s][%s] WinnerItem Give, Fail - ContentsType: %d (9:All) return : %d,  (0:No_Item, 2: ContentsTypeMiss, 3: No_UserInfo)",
			lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpMsg->btContentsType, lpMsg->btReturn);
	}

	PMSG_ANS_GET_REWARD pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xCD, 0x06, sizeof(pMsg));
	pMsg.btResult = lpMsg->btReturn;
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

void DGAnsSetReceivedWinnerItem(PMSG_ANS_UBF_SET_RECEIVED_REWARD *lpMsg)
{
	if (!ObjectMaxRange(lpMsg->iUserIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	g_UnityBattleField.DGAnsSetReceivedWinnerItem(lpMsg->iUserIndex, lpMsg->btReturn);
}

void DGUBFAnsCancelToJoinResult(PMSG_UBF_ANS_CANCEL_REGISTER_USER *lpMsg)
{
	g_UnityBattleField.DGAnsCancelUnityBattleField(lpMsg->iUserIndex, lpMsg->btCanceledResult, lpMsg->btDeletedResult);
}

void DGUBFAnsGetRealNameAndServerCode(PMSG_ANS_GET_UBF_REAL_NAME *lpMsg)
{
	if (!ObjectMaxRange(lpMsg->iUserIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	g_UnityBattleField.DGAnsGetRealNameAndServerCode(lpMsg->iUserIndex, lpMsg->iServerCode);
}

void GDReqCopyPetItemInfo(int aIndex)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( !gObjIsConnected(aIndex) )
	{
		return;
	}

	char Buffer[4096];
	int lOfs = sizeof(PMSG_UBF_ACCOUNT_USER_COPY_PETITEM);

	int Count = 0;
	PMSG_UBF_ACCOUNT_USER_COPY_PETITEM pMsg;
	PMSG_UBF_COPY_PETITEM pPetItem;

	memset(&pMsg, 0, sizeof(pMsg));
	memset(&pPetItem, 0, sizeof(pPetItem));

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		if ( lpObj->pInventory[i].IsItem() == TRUE && ChaosMixGetPetItemType(lpObj->pInventory[i].m_Type) != -1 )	// dump 1403C9FC8: every pet item (1406BE960)
		{
			pPetItem.btItemPos = i;
			pPetItem.i64ItemSerial = lpObj->pInventory[i].m_Number;

			memcpy(&Buffer[lOfs], &pPetItem, sizeof(pPetItem));
			lOfs += sizeof(pPetItem);
			Count++;
		}
	}

	if ( Count > 0 )
	{
		pMsg.h.set((LPBYTE)&pMsg, 0xF3, 0x0A, lOfs);	// dump 1403CA042: C2 F3:0A
		memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN+1);

		pMsg.iUserIndex = aIndex;
		pMsg.btCount = Count;
		pMsg.IsUnityBattleFieldServer = g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? TRUE : FALSE;
		pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
		memcpy(&Buffer, &pMsg, sizeof(pMsg));

		wsDataCli.DataSend(Buffer, lOfs);
	}

	g_Log.Add("[UBF][GDReqCopyPetItemInfo][%s][%s] Move(Copy) the PetInfo Into UnityBattleField",
		lpObj->AccountID, lpObj->Name);
}

// S22 IGC.GameServer_R_dump.exe sub_1403CFAC0 (CUnityBattleField::GDReqCopyCharacterInfo after the pets): serials of the
// inventory items with HarmonyOptionRenewal data kept by the DataServer, C2 F3:0B (DS IGC_BattleCore_JewelOfHarmonyCopy)
void GDReqCopyJewelOfHarmonyInfo(int aIndex)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( !gObjIsConnected(aIndex) )
	{
		return;
	}

	char Buffer[8192];
	int lOfs = sizeof(PMSG_UBF_ACCOUNT_USER_COPY_PETITEM);

	int Count = 0;
	PMSG_UBF_ACCOUNT_USER_COPY_PETITEM pMsg;
	PMSG_UBF_COPY_PETITEM pHarmonyItem;

	memset(&pMsg, 0, sizeof(pMsg));
	memset(&pHarmonyItem, 0, sizeof(pHarmonyItem));

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if ( lpItem->IsItem() == TRUE && g_HarmonyOptionRenewal.IsRenewalItem(lpItem) == true && lpItem->m_bHarmonyData != false )
		{
			pHarmonyItem.btItemPos = i;
			pHarmonyItem.i64ItemSerial = lpItem->m_Number;

			memcpy(&Buffer[lOfs], &pHarmonyItem, sizeof(pHarmonyItem));
			lOfs += sizeof(pHarmonyItem);
			Count++;
		}
	}

	if ( Count > 0 )
	{
		pMsg.h.set((LPBYTE)&pMsg, 0xF3, 0x0B, lOfs);	// dump 1403CFC4F: C2 F3:0B
		memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN+1);

		pMsg.iUserIndex = aIndex;
		pMsg.btCount = Count;
		pMsg.IsUnityBattleFieldServer = g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? TRUE : FALSE;
		pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
		memcpy(&Buffer, &pMsg, sizeof(pMsg));

		wsDataCli.DataSend(Buffer, lOfs);
	}

	g_Log.Add("[UBF][GDReqCopyJewelOfHarmonyInfo][%s][%s] Move(Copy) the JewelOfHarmonyInfo Into UnityBattleField",
		lpObj->AccountID, lpObj->Name);
}

void DGAns_ChaosCastle_KillPoint_Result(SDHP_ANS_KILLPOINT_RESULT_CC_UBF *lpMsg)
{
	int aIndex = lpMsg->nIndex;

	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( !gObjIsConnected(aIndex) )
	{
		return;
	}

	g_Log.Add("[CChaosCastle][DGAns_ChaosCastle_KillPoint_Result][%s][%s][%s] Ans Result-Return:%d / KillPoint:%d/ TotalPoint:%d",
		lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_RealNameOfUBF, lpMsg->nResult, lpMsg->nCurrentPoint, lpMsg->nTotalPoint);
}

void GDReqDSFCanPartyEnter(int aIndex)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	g_Log.Add("[DSF][GDReqCanPartyEnter][%s][%s][%s][%d] DSF Enter Request",
		gObj[aIndex].AccountID, gObj[aIndex].m_PlayerData->m_RealNameOfUBF, 
		gObj[aIndex].Name, gObj[aIndex].m_PlayerData->m_nServerCodeOfHomeWorld);

	PMSG_ANS_DSF_ENTER pResult;
	PHeadSubSetB((LPBYTE)&pResult, 0xDB, 0x01, sizeof(pResult));

	memset(pResult.Name, 0x00, sizeof(pResult.Name));

	if (gObj[aIndex].PartyNumber < 0)
	{
		pResult.btResult = 1;

		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if (gParty.Isleader(gObj[aIndex].PartyNumber, aIndex, gObj[aIndex].DBNumber) == FALSE)
	{
		pResult.btResult = 3;

		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if (gParty.GetCount(gObj[aIndex].PartyNumber) != 2)
	{
		pResult.btResult = 4;

		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	SYSTEMTIME sysTime;
	GetLocalTime(&sysTime);
	int dbnumber = 0, useridx = -1;

	PMSG_REQ_DSF_CAN_PARTY_ENTER pMsg;

	for (int i = 0; i < 2; i++)
	{
		if (gParty.GetIndexUser(gObj[aIndex].PartyNumber, i, useridx, dbnumber) == FALSE)
		{
			pResult.btResult = 13;

			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		if (useridx > 0)
		{
			if (i == 0)
			{
				memcpy(pMsg.szAccountID1, gObj[useridx].AccountID, MAX_ACCOUNT_LEN+1);
				memcpy(pMsg.szUserName1, gObj[useridx].Name, MAX_ACCOUNT_LEN+1);
			}

			else if (i == 1)
			{
				memcpy(pMsg.szAccountID2, gObj[useridx].AccountID, MAX_ACCOUNT_LEN+1);
				memcpy(pMsg.szUserName2, gObj[useridx].Name, MAX_ACCOUNT_LEN+1);
			}
		}
	}

	pMsg.iUserIndex = aIndex;
	pMsg.btDSFType = g_DevilSquareFinal.WhatIsTodayTypeOfDSF();
	pMsg.iEnterYear = sysTime.wYear;
	pMsg.btEnterMonth = sysTime.wMonth;
	pMsg.btEnterDay = sysTime.wDay;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFC, 0x00, sizeof(pMsg));
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void DG_DSF_CanPartyEnter(PMSG_ANS_DSF_CAN_PARTY_ENTER *lpMsg)
{
	int aIndex = lpMsg->iUserIndex;

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (!lpObj)
	{
		return;
	}

	PMSG_ANS_DSF_ENTER pResult;
	PHeadSubSetB((LPBYTE)&pResult, 0xDB, 0x01, sizeof(pResult));
	
	memset(pResult.Name, 0x00, sizeof(pResult.Name));

	if (lpMsg->btResult == 3)
	{
		if (g_DevilSquareFinal.WhatIsTodayTypeOfDSF() == 1)
		{
			pResult.btResult = 22;
		}

		else if (g_DevilSquareFinal.WhatIsTodayTypeOfDSF() == 2)
		{
			pResult.btResult = 23;
		}

		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		
		g_Log.Add("[DSF][DG_DSF_CanPartyEnter] [%s][%s][%s][%d] Can't Enter : Already Pass Party",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF,
			lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);
	}

	else if (lpMsg->btResult == 0 || lpMsg->btResult == 4)
	{
		GSProtocol.CGReqDSFEnter(aIndex);
		
		g_Log.Add("[DSF][DG_DSF_CanPartyEnter] [%s][%s][%s][%d] Can Enter : EnterCnt:%d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF,
			lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld,
			lpMsg->btCount);
	}

	else if (lpMsg->btResult == 1)
	{
		if (g_DevilSquareFinal.WhatIsTodayTypeOfDSF() == 2)
		{
			pResult.btResult = 18;
		}

		else if (g_DevilSquareFinal.WhatIsTodayTypeOfDSF() == 3)
		{
			pResult.btResult = 19;
		}

		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

		g_Log.Add("[DSF][DG_DSF_CanPartyEnter] [%s][%s][%s][%d] Can't Enter : Not Tournament User",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF,
			lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);
	}

	else if (lpMsg->btResult == 2 && g_DevilSquareFinal.WhatIsTodayTypeOfDSF() == 1)
	{
		pResult.btResult = 22;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

		g_Log.Add("[DSF][DG_DSF_CanPartyEnter] [%s][%s][%s][%d] Can't Enter : Already Exist Pass User",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF,
			lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);
	}

	else if (lpMsg->btResult == 5)
	{
		pResult.btResult = 21;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

		g_Log.Add("[DSF][DG_DSF_CanPartyEnter] [%s][%s][%s][%d] Can't Enter : Enter With Different User",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF,
			lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);
	}
}

void DG_DSF_PartyRankRenew(PMSG_ANS_DSF_PARTYRANKRENEW *lpMsg)
{
	if (!lpMsg)
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE)
	{
		return;
	}

	if (lpMsg->btResult == 1)
	{
		g_DevilSquareFinal.GDReqDSFGoFinalParty(2);
		g_DevilSquareFinal.GDReqDSFGoFinalParty(3);
		g_DevilSquareFinal.GDReqDSFGoFinalParty(4);
	}
}

void DG_DSF_GoFinalParty(LPBYTE lpRecv)
{
	PMSG_ANS_DSF_GO_FINAL_PARTY * lpMsg = (PMSG_ANS_DSF_GO_FINAL_PARTY *)(lpRecv);

	if (!lpMsg)
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE)
	{
		return;
	}

	int nPartyCnt = lpMsg->btPartyCnt;

	switch ( lpMsg->btDSFType )
	{
		case 2:
			if (nPartyCnt > 40)
			{
				nPartyCnt = 40;
			}

			for (int i = 0; i < 40; i++)
			{
				g_DevilSquareFinal.m_GoSemiFinalParty[i].Clear();
			}

			for (int j = 0; j < nPartyCnt; j++)
			{
				DSF_GO_FINAL_PARTY * lpData = (DSF_GO_FINAL_PARTY *)(lpRecv + sizeof(PMSG_ANS_DSF_GO_FINAL_PARTY) + (j * sizeof(DSF_GO_FINAL_PARTY)));

				if (lpData->btRank <= 0)
				{
					memset(g_DevilSquareFinal.m_GoSemiFinalParty[j].szUserName1, 0x00, MAX_ACCOUNT_LEN+1);
					memset(g_DevilSquareFinal.m_GoSemiFinalParty[j].szUserName2, 0x00, MAX_ACCOUNT_LEN+1);
					g_DevilSquareFinal.m_GoSemiFinalParty[j].wServerCode1 = -1;
					g_DevilSquareFinal.m_GoSemiFinalParty[j].wServerCode2 = -1;
					g_DevilSquareFinal.m_GoSemiFinalParty[j].btRank = 0;
					g_DevilSquareFinal.m_GoSemiFinalParty[j].btDSFType = 0;
					g_DevilSquareFinal.m_GoSemiFinalParty[j].iPoint = 0;
				}

				else
				{
					memcpy(g_DevilSquareFinal.m_GoSemiFinalParty[j].szUserName1, lpData->szUserName1, MAX_ACCOUNT_LEN+1);
					memcpy(g_DevilSquareFinal.m_GoSemiFinalParty[j].szUserName2, lpData->szUserName2, MAX_ACCOUNT_LEN+1);
					g_DevilSquareFinal.m_GoSemiFinalParty[j].wServerCode1 = lpData->wServerCode1;
					g_DevilSquareFinal.m_GoSemiFinalParty[j].wServerCode2 = lpData->wServerCode2;
					g_DevilSquareFinal.m_GoSemiFinalParty[j].btRank = lpData->btRank;
					g_DevilSquareFinal.m_GoSemiFinalParty[j].btDSFType = lpData->btDSFType;
					g_DevilSquareFinal.m_GoSemiFinalParty[j].iPoint = lpData->iPoint;
				}
			}
			break;
		case 3:
			if (nPartyCnt > 10)
			{
				nPartyCnt = 10;
			}

			for (int i = 0; i < 10; i++)
			{
				g_DevilSquareFinal.m_GoFinalParty[i].Clear();
			}

			for (int j = 0; j < nPartyCnt; j++)
			{
				DSF_GO_FINAL_PARTY * lpData = (DSF_GO_FINAL_PARTY *)(lpRecv + sizeof(PMSG_ANS_DSF_GO_FINAL_PARTY) + (j * sizeof(DSF_GO_FINAL_PARTY)));

				if (lpData->btRank <= 0)
				{
					memset(g_DevilSquareFinal.m_GoFinalParty[j].szUserName1, 0x00, MAX_ACCOUNT_LEN+1);
					memset(g_DevilSquareFinal.m_GoFinalParty[j].szUserName2, 0x00, MAX_ACCOUNT_LEN+1);
					g_DevilSquareFinal.m_GoFinalParty[j].wServerCode1 = -1;
					g_DevilSquareFinal.m_GoFinalParty[j].wServerCode2 = -1;
					g_DevilSquareFinal.m_GoFinalParty[j].btRank = 0;
					g_DevilSquareFinal.m_GoFinalParty[j].btDSFType = 0;
					g_DevilSquareFinal.m_GoFinalParty[j].iPoint = 0;
				}

				else
				{
					memcpy(g_DevilSquareFinal.m_GoFinalParty[j].szUserName1, lpData->szUserName1, MAX_ACCOUNT_LEN+1);
					memcpy(g_DevilSquareFinal.m_GoFinalParty[j].szUserName2, lpData->szUserName2, MAX_ACCOUNT_LEN+1);
					g_DevilSquareFinal.m_GoFinalParty[j].wServerCode1 = lpData->wServerCode1;
					g_DevilSquareFinal.m_GoFinalParty[j].wServerCode2 = lpData->wServerCode2;
					g_DevilSquareFinal.m_GoFinalParty[j].btRank = lpData->btRank;
					g_DevilSquareFinal.m_GoFinalParty[j].btDSFType = lpData->btDSFType;
					g_DevilSquareFinal.m_GoFinalParty[j].iPoint = lpData->iPoint;
				}
			}
			break;
		case 4:

			if (nPartyCnt <= 0)
			{
				break;
			}

			g_DevilSquareFinal.m_WinnerParty.Clear();

			DSF_GO_FINAL_PARTY * lpData = (DSF_GO_FINAL_PARTY *)(lpRecv + sizeof(PMSG_ANS_DSF_GO_FINAL_PARTY));

			if (lpData->btRank <= 0)
			{
				memset(g_DevilSquareFinal.m_WinnerParty.szUserName1, 0x00, MAX_ACCOUNT_LEN+1);
				memset(g_DevilSquareFinal.m_WinnerParty.szUserName2, 0x00, MAX_ACCOUNT_LEN+1);
				g_DevilSquareFinal.m_WinnerParty.wServerCode1 = -1;
				g_DevilSquareFinal.m_WinnerParty.wServerCode2 = -1;
				g_DevilSquareFinal.m_WinnerParty.btRank = 0;
				g_DevilSquareFinal.m_WinnerParty.btDSFType = 0;
				g_DevilSquareFinal.m_WinnerParty.iPoint = 0;
			}

			else
			{
				memcpy(g_DevilSquareFinal.m_WinnerParty.szUserName1, lpData->szUserName1, MAX_ACCOUNT_LEN+1);
				memcpy(g_DevilSquareFinal.m_WinnerParty.szUserName2, lpData->szUserName2, MAX_ACCOUNT_LEN+1);
				g_DevilSquareFinal.m_WinnerParty.wServerCode1 = lpData->wServerCode1;
				g_DevilSquareFinal.m_WinnerParty.wServerCode2 = lpData->wServerCode2;
				g_DevilSquareFinal.m_WinnerParty.btRank = lpData->btRank;
				g_DevilSquareFinal.m_WinnerParty.btDSFType = lpData->btDSFType;
				g_DevilSquareFinal.m_WinnerParty.iPoint = lpData->iPoint;
			}
			break;

	}
}

void GDReqDisconnectOtherChannel(char * charname)
{
	PMSG_RECV_DC_OTHER_CHANNEL pMsg;
	pMsg.h.set((LPBYTE)&pMsg,0xC3,0x04,sizeof(pMsg));
	
	pMsg.wMapSrvGroup = g_MapServerManager.GetMapSvrGroup();
	memcpy(pMsg.szName,charname,MAX_ACCOUNT_LEN+1);

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);

}
void DGDisconnectOtherChannel(PMSG_RECV_DC_OTHER_CHANNEL * aRecv)
{
	int iTargetIndex = gObjGetIndex(aRecv->szName);

	if ( iTargetIndex >= 0 )
	{
		LPOBJ lpTargetObj = &gObj[iTargetIndex];

		if ( lpTargetObj == NULL )
		{
			return;
		}

		if(lpTargetObj->m_bOff != false)
		{
			GJSetCharacterInfo(lpTargetObj, iTargetIndex, FALSE);
			gObj[iTargetIndex].m_bOff = false;
			gObjDel(iTargetIndex);
			
		}

		GSProtocol.GCSendDisableReconnect(iTargetIndex);
		g_Log.Add("Multi-Cast Disconnect: %s", aRecv->szName);
	}
}



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////


// dump 1403C61B0
void DGAnsCharacterNameChange(SDHP_ANS_CHARACTER_NAME_CHANGE * lpMsg)
{
	int aIndex = lpMsg->iIndex;
	char szAccountID[MAX_ACCOUNT_LEN + 1] = { 0 };

	memcpy(szAccountID, lpMsg->szAccountID, MAX_ACCOUNT_LEN);

	// dump 1403C61E7: gObjIsAccontConnect (140665D70, a user index connected with that account). The dump logs and closes any
	// index; the ObjectMaxRange guards are local (out of range reads gObj out of bounds)
	if (gObjIsAccontConnect(aIndex, szAccountID) == FALSE)
	{
		g_Log.AddC(TColor::Red, "Requested character list doesn't match the user (%s)%s", (ObjectMaxRange(aIndex) == TRUE) ? gObj[aIndex].AccountID : "", szAccountID);

		if (ObjectMaxRange(aIndex) == TRUE)
		{
			IOCP.CloseClient(aIndex);
		}

		return;
	}

	PMSG_ANS_CHARACTER_NAME_CHANGE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_CHARACTER, 0x14, sizeof(pMsg));
	memcpy(pMsg.szOldName, lpMsg->szOldName, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szNewName, lpMsg->szNewName, MAX_ACCOUNT_LEN);
	pMsg.btResult = lpMsg->btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if (lpMsg->btResult == 0)
	{
		g_Log.Add("Character Name Change : %s -> %s", lpMsg->szOldName, lpMsg->szNewName);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403CB2A0: C1:6E:00 loads IGC_BlockChat.
void GDReqChatBlockLoad(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	SDHP_REQ_CHAT_BLOCK_LOAD pMsg{};

	PHeadSubSetB((LPBYTE)&pMsg, 0x6E, 0x00, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1403CB770: C2:6E:01 saves at most MAX_CHAT_BLOCK names.
void GDReqChatBlockSave(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	SDHP_REQ_CHAT_BLOCK_SAVE pMsg{};

	PHeadSubSetW((LPBYTE)&pMsg, 0x6E, 0x01, sizeof(pMsg));
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);

	for (int i = 0; i < MAX_CHAT_BLOCK; i++)
	{
		if (lpObj->m_PlayerData->m_ChatBlock[i].btUsed == 1)
		{
			memcpy(pMsg.BlockName[pMsg.btCount++], lpObj->m_PlayerData->m_ChatBlock[i].szName, MAX_ACCOUNT_LEN);
		}
	}

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1403CB340. Local correction: validate the complete list before clearing it.
void DGAnsChatBlockLoad(LPBYTE aRecv)
{
	SDHP_ANS_CHAT_BLOCK_LOAD * lpMsg = (SDHP_ANS_CHAT_BLOCK_LOAD *)aRecv;

	if (lpMsg->h.c != 0xC2 || MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) < sizeof(*lpMsg) || lpMsg->h.headcode != 0x6E ||
		lpMsg->h.subcode != 0x00 || lpMsg->btCount > MAX_CHAT_BLOCK || ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (strncmp(lpObj->Name, lpMsg->Name, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	gObjChatBlockClear(lpObj->m_PlayerData->m_ChatBlock);

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		lpObj->m_PlayerData->m_ChatBlock[i].btUsed = 1;
		lpObj->m_PlayerData->m_ChatBlock[i].btIndex = i;
		memcpy(lpObj->m_PlayerData->m_ChatBlock[i].szName, lpMsg->BlockName[i], MAX_ACCOUNT_LEN);
	}

	GSProtocol.GCChatBlockList(lpObj->m_Index, 1, (lpMsg->btCount != 0) ? 1 : 0);
}

// S22 IGC.GameServer_R_dump.exe sub_140458E50 + sub_140458ED0 (the C2 BE send, inline): aIndex, AccountID and Name of a
// valid object index
void GDReqMuHelperPlusLoad(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	SDHP_MUHELPERPLUS_DATA pMsg{};

	PHeadSetW((LPBYTE)&pMsg, 0xBE, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_140458F70: C2:BF saves Character.MuHelperPlusData.
void GDReqMuHelperPlusSave(int aIndex, LPBYTE lpData)
{
	if (ObjectMaxRange(aIndex) == FALSE || lpData == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	SDHP_MUHELPERPLUS_DATA pMsg{};

	PHeadSetW((LPBYTE)&pMsg, 0xBF, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	memcpy(pMsg.btData, lpData, MUHELPERPLUS_DATA_SIZE);

	wsDataCli.DataSend((PCHAR)&pMsg, sizeof(pMsg));
}

// -> client C2 BE
// dump 1403CFFC0: the weekly play time of the account on a ManualPlay server (JGPAccountRequest, the login result in btValue)
void GDReqManualPlayTimeLoad(LPOBJ lpObj, BYTE btValue)
{
	SDHP_REQ_MANUAL_PLAY_TIME_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xEE, 0x00, sizeof(pMsg));
	pMsg.iUserIndex = lpObj->m_Index;
	pMsg.btValue = btValue;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);

	lpObj->m_bManualPlayTimeLoaded = false;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1403D0040: the play time goes back to 0 when the last save is older than the last ResetDayOfWeek (00:00:10); under
// MaxPlayTime the login goes on (Connected -1 -> 2, login queue), at it the login answers 25
void DGAnsManualPlayTimeLoad(SDHP_ANS_MANUAL_PLAY_TIME_LOAD * lpMsg)
{
	int aIndex = lpMsg->iUserIndex;

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpMsg->btValue != 0xFF && lpObj->Connected != -1)
	{
		g_Log.Add("DG_AnsManualPlayServerPlayTime Connected error");
		return;
	}

	char szAccountID[MAX_ACCOUNT_LEN + 1];
	memcpy(szAccountID, lpMsg->szAccountID, MAX_ACCOUNT_LEN);
	szAccountID[MAX_ACCOUNT_LEN] = 0;

	if (strcmp(lpObj->AccountID, szAccountID) != 0)
	{
		g_Log.Add("DG_AnsManualPlayServerPlayTime AccountID error");
		return;
	}

	// port: the client left while the play time was asked (gObjDel does nothing with Connected -1): release the account
	if (lpObj->Connected == -1 && lpObj->m_socket == INVALID_SOCKET)
	{
		lpObj->Connected = PLAYER_LOGGED;
		gObjDel(aIndex);
		return;
	}

	INT64 i64PlayTime = lpMsg->i64PlayTime;
	time_t tNow = time(NULL);
	tm tmNow;
	int iDay = 0;	// the dump's values when localtime_s fails
	int iHour = -1;
	int iMinute = -1;
	int iSecond = -1;

	if (localtime_s(&tmNow, &tNow) == 0)
	{
		iDay = tmNow.tm_wday + 1;
		iHour = tmNow.tm_hour;
		iMinute = tmNow.tm_min;
		iSecond = tmNow.tm_sec;
	}

	int iDays = iDay - g_ConfigRead.data.common.ManualPlayResetDayOfWeek;

	if (iDay < g_ConfigRead.data.common.ManualPlayResetDayOfWeek)
	{
		iDays += 7;
	}

	if (lpMsg->i64SaveTime < tNow - 60 * (iMinute + 60 * (iHour + 24LL * iDays)) - (iSecond - 10))
	{
		i64PlayTime = 0;
		g_Log.Add("[ManualPlayServer] User Play Time Reset %s, (%I64d)", lpObj->AccountID, (INT64)0);
	}

	if (i64PlayTime < g_ConfigRead.data.common.ManualPlayMaxTime)
	{
		lpObj->m_i64ManualPlayTime = i64PlayTime;
		lpObj->m_ui64ManualPlayTick = GetTickCount64();
		lpObj->m_bManualPlayTimeWarned = false;
		lpObj->m_bManualPlayTimeOut = false;
		lpObj->m_ui64ManualPlaySaveTick = GetTickCount64();

		if (lpMsg->btValue != 0xFF)
		{
			lpObj->Connected = PLAYER_LOGGED;

			int iQueue = g_LoginQueue.Add(aIndex, LOGIN_QUEUE_ACCOUNT, NULL);	// as JGPAccountRequest

			if (iQueue == -1 || iQueue == -2)
			{
				IOCP.CloseClient(aIndex);
			}

			else if (iQueue == 0)
			{
				GSProtocol.GCJoinResult(lpMsg->btValue, aIndex);
			}
		}

		lpObj->m_bManualPlayTimeLoaded = true;
		g_Log.Add("[ManualPlayServer] User Play Time OK %s, (%I64d)", lpObj->AccountID, i64PlayTime);
		gObjAddMsgSendDelay(lpObj, 1004, aIndex, 500, 0);	// the play time left (Lang 876) and BF:53
	}

	else
	{
		g_Log.Add("[ManualPlayServer] User Play Time out %s, (%I64d)", lpObj->AccountID, i64PlayTime);

		// port: the dump answers 25 and calls gObjDel with Connected still -1, so the client gets nothing and the JoinServer keeps
		// the account online; as a logged account the answer is sent and gObjDel logs the account out of the JoinServer
		lpObj->Connected = PLAYER_LOGGED;
		GSProtocol.GCJoinResult(25, aIndex);
		gObjDel(aIndex);
		lpObj->Connected = PLAYER_CONNECTED;
	}
}

// dump 1403D0370: every 10 minutes (gObjManualPlayTimeProc) and when the time is over out of the game
void GDReqManualPlayTimeSave(LPOBJ lpObj)
{
	if (lpObj->m_bManualPlayTimeLoaded == false)
	{
		g_Log.Add("[ManualPlayServer] User Play Time SAVE error %s", lpObj->AccountID);
		return;
	}

	g_Log.Add("[ManualPlayServer] User Play Time SAVE %s, (%I64d)", lpObj->AccountID, lpObj->m_i64ManualPlayTime);

	SDHP_REQ_MANUAL_PLAY_TIME_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xEE, 0x01, sizeof(pMsg));
	pMsg.iUserIndex = lpObj->m_Index;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	pMsg.i64PlayTime = lpObj->m_i64ManualPlayTime;
	pMsg.i64SaveTime = time(NULL);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_140459070. Local correction: correlate both identities before sending or resuming.
void DGAnsMuHelperPlusLoad(LPBYTE aRecv)
{
	SDHP_MUHELPERPLUS_DATA * lpMsg = (SDHP_MUHELPERPLUS_DATA *)aRecv;

	if (lpMsg->h.c != 0xC2 || MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) < sizeof(*lpMsg) || lpMsg->h.headcode != 0xBE ||
		ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (strncmp(lpObj->AccountID, lpMsg->AccountID, MAX_ACCOUNT_LEN) != 0 || strncmp(lpObj->Name, lpMsg->Name, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	PMSG_MUHELPERPLUS_DATA pMsg{};

	PHeadSetW((LPBYTE)&pMsg, 0xBE, sizeof(pMsg));
	pMsg.btState = lpMsg->btState;
	memcpy(pMsg.btData, lpMsg->btData, MUHELPERPLUS_DATA_SIZE);
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));

	// T4 sub_1404586C0 consumes m_iChannelMoveData after restoring the helper run on the destination channel.
	if (lpObj->m_PlayerData->m_iChannelMoveData != -1)
	{
		g_MuHelperPlus.RunAfterChannelMove(lpObj->m_Index, lpObj->m_PlayerData->m_iChannelMoveData, lpObj->m_PlayerData->m_btChannelMoveY);
	}
}
