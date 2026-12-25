//////////////////////////////////////////////////////////////////////
// AbilityCard.cpp
#include "stdafx.h"
#include "PersonalStore.h"
#include "GremoryCase.h"
#include "AbilityCard.h"
#include "MagicDamage.h"
#include "SkillTree4th.h"
#include "protocol.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "DSProtocol.h"
#include "FormulaData.h"
#include "ProtocolCodes.h"
#include "ObjCalCharacter.h"
#include "EnchantItemMix.h"
#include "LargeRand.h"
#include "MapClass.h"
#include "configread.h"
#include "ObjUseSkill.h"
#include "ObjAttack.h"
#include "BuffEffectSlot.h"
#include "MasterLevelSkillTreeSystem.h"
#include "NewPVP.h"
#include "JewelOfHarmonySystem.h"
#include "ItemSocketOptionSystem.h"

CAbilityCard g_AbilityCard;

static_assert(sizeof(SDHP_REQ_ABILITY_CARD_LOAD) == 18, "SDHP_REQ_ABILITY_CARD_LOAD must be 18 bytes");
static_assert(sizeof(SDHP_ABILITY_CARD_ITEM) == 24, "SDHP_ABILITY_CARD_ITEM must be 24 bytes");
static_assert(sizeof(SDHP_REQ_ABILITY_CARD_SAVE) == 40, "SDHP_REQ_ABILITY_CARD_SAVE must be 40 bytes");
static_assert(sizeof(PMSG_ABILITY_CARD_ITEM_ONE) == 28, "PMSG_ABILITY_CARD_ITEM_ONE must be 28 bytes");
static_assert(sizeof(PMSG_ABILITY_CARD_MIX_RESULT) == 10, "PMSG_ABILITY_CARD_MIX_RESULT must be 10 bytes");
static_assert(sizeof(PMSG_ABILITY_CARD_GET_RESULT) == 26, "PMSG_ABILITY_CARD_GET_RESULT must be 26 bytes");

CAbilityCard::CAbilityCard()
{
	memset(this->m_LevelUp, 0, sizeof(this->m_LevelUp));
	memset(this->m_Reduction, 0, sizeof(this->m_Reduction));
	memset(this->m_OptionMix, 0, sizeof(this->m_OptionMix));
	memset(this->m_EliteMix, 0, sizeof(this->m_EliteMix));
	memset(&this->m_SkillMix, 0, sizeof(this->m_SkillMix));
	memset(&this->m_MaterialMix, 0, sizeof(this->m_MaterialMix));
}

CAbilityCard::~CAbilityCard()
{
}

// dump 140284C20 / 140284E60 / 1402851B0 / 1402853C0 / 1402855A0 / 140285880: a filethat does not load shows the MsgBox
// "%s file load failed (%s)"; a loaded one ends with "[SkillTree5th][<Info>] %s file load success"
static bool LoadXml(pugi::xml_document & file, const char * szPath, const char * szName, char * szFile)
{
	sprintf(szFile, "%s\\%s", szPath, szName);

	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load failed (%s)", szFile, res.description());
		return false;
	}

	return true;
}

// Data\Items\AbilityTree5th (dump 1402849C0 .. 140285880)
void CAbilityCard::Load(LPSTR szPath)
{
	static const char * s_Class[ABILITY_CARD_MAX_CLASS] = { "DW", "DK", "ELF", "MG", "DL", "SU", "RF", "GL", "RW", "SLA", "GC", "LW", "LM", "IK", "AC", "CR" };

	this->m_vtBook.clear();
	this->m_vtSkill.clear();
	this->m_vtAddOption.clear();
	this->m_vtOption.clear();
	memset(this->m_LevelUp, 0, sizeof(this->m_LevelUp));
	memset(this->m_Reduction, 0, sizeof(this->m_Reduction));

	pugi::xml_document file;
	char szFile[MAX_PATH];

	// dump 140284C20: at most 400 items, every attribute defaults to 0
	if (LoadXml(file, szPath, "AbilityCardBook.xml", szFile) == true)
	{
		for (pugi::xml_node item = file.child("AbilityCardBook").child("Item"); item; item = item.next_sibling())
		{
			if (this->m_vtBook.size() >= ABILITY_CARD_MAX_BOOK)
			{
				break;
			}

			ABILITY_CARD_BOOK Book;

			Book.iItemCode = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
			Book.btOption = (BYTE)item.attribute("OptionIndex").as_int(0);
			Book.btAddOption = (BYTE)item.attribute("AddOptionIndex").as_int(0);
			Book.iOptionID = (BYTE)item.attribute("OptionID").as_int(0);

			for (int i = 0; i < ABILITY_CARD_MAX_CLASS; i++)
			{
				Book.bClass[i] = item.attribute(s_Class[i]).as_int(0) == 1;
			}

			this->m_vtBook.push_back(Book);
		}

		g_Log.Add("[SkillTree5th][BookInfo] %s file load success", szFile);	// dump 140284C20
	}

	// dump 140284E60: a Class ID >= 16 (unsigned) is logged and skipped; at most 60 skills in all (the 60th ends the load)
	if (LoadXml(file, szPath, "AbilityCardSkill.xml", szFile) == true)
	{
		for (pugi::xml_node cls = file.child("AbilityCardSkill").child("Class"); cls && this->m_vtSkill.size() < ABILITY_CARD_MAX_SKILL; cls = cls.next_sibling())
		{
			int iClass = cls.attribute("ID").as_int(0);

			if ((unsigned int)iClass >= ABILITY_CARD_MAX_CLASS)
			{
				g_Log.Add("[SkillTree5th][SkillInfo] Invalid Class Type [%d]", iClass);
				continue;
			}

			for (pugi::xml_node skill = cls.child("Skill"); skill && this->m_vtSkill.size() < ABILITY_CARD_MAX_SKILL; skill = skill.next_sibling())
			{
				ABILITY_CARD_SKILL_INFO Skill;

				Skill.iID = (BYTE)skill.attribute("ID").as_int(0);
				Skill.iType = skill.attribute("Type").as_int(0);
				Skill.iClass = iClass;
				Skill.iItemCode = ITEMGET(skill.attribute("ItemCat").as_int(0), skill.attribute("ItemIndex").as_int(0));
				Skill.iSkillIndex = skill.attribute("SkillIndex").as_int(0);
				Skill.iReqSkill = skill.attribute("ReqSkill").as_int(0);
				Skill.iStaticOptionIndex = skill.attribute("StaticOptionIndex").as_int(0);
				Skill.iStaticOptionValue = skill.attribute("StaticOptionValue").as_int(0);
				Skill.iFormulaID = skill.attribute("FormulaID").as_int(0);

				this->m_vtSkill.push_back(Skill);
			}
		}

		g_Log.Add("[SkillTree5th][SkillInfo] %s file load success", szFile);
	}

	// dump 1402853C0: at most 3 add options, every attribute defaults to 0
	if (LoadXml(file, szPath, "AbilityCardAddOption.xml", szFile) == true)
	{
		for (pugi::xml_node option = file.child("AbilityCardAddOptions").child("CardAddOption").child("Option"); option && this->m_vtAddOption.size() < ABILITY_CARD_MAX_ADD_OPTION; option = option.next_sibling())
		{
			ABILITY_CARD_ADD_OPTION AddOption;

			AddOption.iIndex = (BYTE)option.attribute("Index").as_int(0);
			AddOption.iFormulaID = option.attribute("FormulaID").as_int(0);
			AddOption.iRate = option.attribute("Rate").as_int(0);

			this->m_vtAddOption.push_back(AddOption);
		}

		g_Log.Add("[SkillTree5th][AddOptionInfo] %s file load success", szFile);
	}

	if (LoadXml(file, szPath, "AbilityCardOption.xml", szFile) == true)
	{
		// dump 1402851B0: at most 300 options, every attribute defaults to 0
		for (pugi::xml_node option = file.child("AbilityCardOptions").child("CardOption").child("Option"); option && this->m_vtOption.size() < ABILITY_CARD_MAX_OPTION; option = option.next_sibling())
		{
			ABILITY_CARD_OPTION_INFO Option;

			Option.iID = (BYTE)option.attribute("ID").as_int(0);
			Option.iItemCode = ITEMGET(option.attribute("ItemCat").as_int(0), option.attribute("ItemIndex").as_int(0));
			Option.iIndex = option.attribute("Index").as_int(0);
			Option.iFormulaID = option.attribute("FormulaID").as_int(0);

			this->m_vtOption.push_back(Option);
		}

		g_Log.Add("[SkillTree5th][OptionInfo] %s file load success", szFile);
	}

	// dump 1402855A0: the card type is (BYTE)(Type - 1), above 3 it is logged and skipped; at most 15 upgrades in all (the 15th
	// ends the load). The dump keeps the upgrades as a list of (type, InitialLevel) rows; the table here has a slot per type and
	// level 0..4 (a level outside it is not stored)
	if (LoadXml(file, szPath, "AbilityCardLevelUp.xml", szFile) == true)
	{
		int iCount = 0;

		for (pugi::xml_node card = file.child("AbilityCardLevelUp").child("Card"); card && iCount < ABILITY_CARD_MAX_LEVELUP; card = card.next_sibling())
		{
			BYTE btType = (BYTE)(card.attribute("Type").as_int(0) - 1);

			if (btType > ABILITY_CARD_TYPE_MAX - 1)
			{
				g_Log.Add("[SkillTree5th][LevelUpInfo] Invalid Card Type [%d]", btType);
				continue;
			}

			int iType = btType;

			for (pugi::xml_node upgrade = card.child("Upgrade"); upgrade && iCount < ABILITY_CARD_MAX_LEVELUP; upgrade = upgrade.next_sibling())
			{
				int iLevel = (BYTE)upgrade.attribute("InitialLevel").as_int(0);

				iCount++;

				if (iLevel >= ABILITY_CARD_MAX_LEVEL)
				{
					continue;
				}

				ABILITY_CARD_LEVELUP * lpLevelUp = &this->m_LevelUp[iType][iLevel];

				lpLevelUp->iReqCardCount = upgrade.attribute("ReqCardCount").as_int(0);
				lpLevelUp->iReqMoney = upgrade.attribute("ReqMoney").as_int(0);
				lpLevelUp->iReqItemCode = ITEMGET(upgrade.attribute("ReqItemCat").as_int(0), upgrade.attribute("ReqItemIndex").as_int(0));
				lpLevelUp->iReqItemCount = upgrade.attribute("ReqItemCount").as_int(0);
			}
		}

		g_Log.Add("[SkillTree5th][LevelUpInfo] %s file load success", szFile);
	}

	// dump 140285880: the card typeis (BYTE)(Type - 1), above 3 it is logged and skipped; at most 3 cards (the 3rd ends the load)
	if (LoadXml(file, szPath, "AbilityCardReduction.xml", szFile) == true)
	{
		int iCount = 0;

		for (pugi::xml_node card = file.child("AbilityCardReduction").child("Card"); card && iCount < ABILITY_CARD_MAX_REDUCTION; card = card.next_sibling())
		{
			BYTE btType = (BYTE)(card.attribute("Type").as_int(0) - 1);

			if (btType > ABILITY_CARD_TYPE_MAX - 1)
			{
				g_Log.Add("[SkillTree5th][ReductionInfo] Invalid Card Type [%d]", btType);
				continue;
			}

			int iType = btType;

			iCount++;

			ABILITY_CARD_REDUCTION * lpReduction = &this->m_Reduction[iType];

			lpReduction->bLoaded = true;
			lpReduction->iRewardItemCode = ITEMGET(card.attribute("RewardItemCat").as_int(0), card.attribute("RewardItemIndex").as_int(0));
			lpReduction->iRate = card.attribute("Rate").as_int(0);
			lpReduction->iRewardItemCount = card.attribute("RewardItemCount").as_int(0);
			lpReduction->iReqMoney = card.attribute("ReqMoney").as_int(0);
		}

		g_Log.Add("[SkillTree5th][ReductionInfo] %s file load success", szFile);
	}

	this->LoadConfig();
}

// ChaosBox.ini [AbilityCard] (dump 14135EA1C..14135EA90)
void CAbilityCard::LoadConfig()
{
	char * szFile = g_ConfigRead.GetPath("ChaosBox.ini");
	char szKey[64];

	for (int i = 0; i < 5; i++)
	{
		sprintf(szKey, "CardOptionLevel%dCrystalCount", i + 1);
		this->m_OptionMix[i].iCrystalCount = GetPrivateProfileInt("AbilityCard", szKey, 5, szFile);
		sprintf(szKey, "CardOptionLevel%dBlessCount", i + 1);
		this->m_OptionMix[i].iBlessCount = GetPrivateProfileInt("AbilityCard", szKey, 1, szFile);
		sprintf(szKey, "CardOptionLevel%dReqMoney", i + 1);
		this->m_OptionMix[i].iReqMoney = GetPrivateProfileInt("AbilityCard", szKey, 10000000, szFile);
	}

	static const char * s_Elite[3] = { "Blue", "Green", "Purple" };

	for (int i = 0; i < 3; i++)
	{
		sprintf(szKey, "CardElite%sCrystalCount", s_Elite[i]);
		this->m_EliteMix[i].iCrystalCount = GetPrivateProfileInt("AbilityCard", szKey, 25, szFile);
		sprintf(szKey, "CardElite%sBlessCount", s_Elite[i]);
		this->m_EliteMix[i].iBlessCount = GetPrivateProfileInt("AbilityCard", szKey, 5, szFile);
		sprintf(szKey, "CardElite%sReqMoney", s_Elite[i]);
		this->m_EliteMix[i].iReqMoney = GetPrivateProfileInt("AbilityCard", szKey, 50000000, szFile);
	}

	this->m_SkillMix.iCrystalCount = GetPrivateProfileInt("AbilityCard", "CardSkillCrystalCount", 50, szFile);
	this->m_SkillMix.iBlessCount = GetPrivateProfileInt("AbilityCard", "CardSkillBlessCount", 10, szFile);
	this->m_SkillMix.iReqMoney = GetPrivateProfileInt("AbilityCard", "CardSkillReqMoney", 100000000, szFile);
	this->m_MaterialMix.iCrystalCount = GetPrivateProfileInt("AbilityCard", "EnhancementStoneCrystalCount", 5, szFile);
	this->m_MaterialMix.iBlessCount = GetPrivateProfileInt("AbilityCard", "EnhancementStoneBlessCount", 1, szFile);
	this->m_MaterialMix.iReqMoney = GetPrivateProfileInt("AbilityCard", "EnhancementStoneReqMoney", 10000000, szFile);
}

ABILITY_CARD_MIX_CONFIG * CAbilityCard::GetMixConfig(int iMixID)
{
	if (iMixID >= 3001 && iMixID <= 3005)
	{
		return &this->m_OptionMix[iMixID - 3001];
	}

	if (iMixID >= 3006 && iMixID <= 3008)
	{
		return &this->m_EliteMix[iMixID - 3006];
	}

	if (iMixID == 3009)
	{
		return &this->m_SkillMix;
	}

	if (iMixID == 3010)
	{
		return &this->m_MaterialMix;
	}

	return NULL;
}

// dump 140289730: ItemKindA 36..43
bool CAbilityCard::IsCardItem(int iItemCode)
{
	if (iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return false;
	}

	int iKindA = ItemAttribute[iItemCode].ItemKindA;

	return iKindA >= 36 && iKindA <= 43;
}

// dump 1406A6430: first free slot of the card storage (after the board), 0xFFFF when it is full
WORD CAbilityCard::GetEmptySlot(LPOBJ lpObj)
{
	for (int i = ABILITY_CARD_BOARD_SIZE; i < ABILITY_CARD_INVENTORY_SIZE; i++)
	{
		if (lpObj->pAbilityCardInventory[i].IsItem() == FALSE)
		{
			return i;
		}
	}

	return 0xFFFF;
}

// dump 140289760
int CAbilityCard::GetCardType(int iItemCode)
{
	if (iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return -1;
	}

	switch (ItemAttribute[iItemCode].ItemKindA)
	{
		case 36: return ABILITY_CARD_SKILL;
		case 37: case 38: case 39: return ABILITY_CARD_OPTION;
		case 40: case 41: case 42: return ABILITY_CARD_ELITE;
		case 43: return ABILITY_CARD_MATERIAL;
	}

	return -1;
}

WORD CAbilityCard::GetCount(CItem * lpItem)
{
	return lpItem->m_SocketOption[3] | (lpItem->m_SocketOption[4] << 8);
}

void CAbilityCard::SetCount(CItem * lpItem, WORD wCount)
{
	lpItem->m_SocketOption[3] = LOBYTE(wCount);
	lpItem->m_SocketOption[4] = HIBYTE(wCount);
}

void CAbilityCard::SetPosition(CItem * lpItem, WORD wPos)
{
	lpItem->m_ExtOption[1] = LOBYTE(wPos);
	lpItem->m_ExtOption[2] = HIBYTE(wPos);
}

// S22 IGC.GameServer_R_dump.exe sub_140285AC0. An explicit load resets the existing persistence gate.
void CAbilityCard::GDReqLoadInventory(LPOBJ lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING ||
		lpObj->m_PlayerData == NULL)
	{
		return;
	}

	lpObj->bAbilityCardInventoryLoad = false;

	SDHP_REQ_ABILITY_CARD_LOAD pMsg{};

	PHeadSubSetB((LPBYTE)&pMsg, 0xEB, 0x00, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.wIndex = lpObj->m_Index;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_140285B50. Local correction: validate Name and all rows before clearing or deleting DB items.
void CAbilityCard::DGAnsLoadInventory(LPBYTE lpRecv)
{
	SDHP_ANS_ABILITY_CARD_LOAD * lpMsg = (SDHP_ANS_ABILITY_CARD_LOAD *)lpRecv;
	int iSize = MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL);
	int iBaseSize = sizeof(*lpMsg) - sizeof(lpMsg->Item);

	if (lpMsg->h.c != 0xC2 || iSize < iBaseSize || lpMsg->h.headcode != 0xEB || lpMsg->h.subcode != 0x00)
	{
		return;
	}

	if (lpMsg->wCount > (iSize - iBaseSize) / sizeof(SDHP_ABILITY_CARD_ITEM) || ObjectMaxRange(lpMsg->wIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->wIndex];
	int aIndex = lpObj->m_Index;

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (lpObj->pAbilityCardInventory == NULL || strncmp(lpObj->Name, lpMsg->szName, MAX_ACCOUNT_LEN) != 0 ||
		lpObj->bAbilityCardInventoryLoad == true)
	{
		return;
	}

	for (int i = 0; i < ABILITY_CARD_INVENTORY_SIZE; i++)
	{
		lpObj->pAbilityCardInventory[i].Clear();
	}

	int iCount = 0;
	std::vector<INT64> vtDeleteSerial;

	for (int n = 0; n < lpMsg->wCount; n++)
	{
		SDHP_ABILITY_CARD_ITEM * lpCard = &lpMsg->Item[n];

		if (this->IsCardItem(lpCard->wItemCode) == false || lpCard->wPos >= ABILITY_CARD_INVENTORY_SIZE)
		{
			vtDeleteSerial.push_back(lpCard->i64Serial);
			continue;
		}

		CItem Item;
		BYTE SocketOption[5] = { lpCard->btOption, lpCard->btAddOption, 0xFF, LOBYTE(lpCard->wCount), HIBYTE(lpCard->wCount) };

		Item.m_Level = lpCard->btLevel;
		Item.Convert(lpCard->wItemCode, (this->GetCardType(lpCard->wItemCode) == ABILITY_CARD_SKILL) ? 1 : 0, 0, 0, 0, 0, 0, SocketOption, 0xFF, 0,
			CURRENT_DB_VERSION);
		Item.m_Number = lpCard->i64Serial;

		if (this->InsertItemAt(lpObj, Item, lpCard->wPos) == -1)
		{
			vtDeleteSerial.push_back(lpCard->i64Serial);
		}
		else
		{
			iCount++;
		}
	}

	lpObj->bAbilityCardInventoryLoad = true;

	// Local integration: the existing delete sender requires a committed load, so defer invalid-row cleanup until now.
	for (std::vector<INT64>::const_iterator It = vtDeleteSerial.begin(); It != vtDeleteSerial.end(); It++)
	{
		this->GDReqDeleteItem(lpObj, *It);
	}


	g_Log.Add("[AbilityCardInven](%s)(%s) Count: %d", lpObj->AccountID, lpObj->Name, iCount);

	this->GCInventoryListSend(aIndex);
	gObjCalCharacter.CalcCharacter(aIndex);
}

// dump 140286150 / 140286050 (the sender checks the connection, 140286072, and the card inventory load)
void CAbilityCard::GDReqSaveItem(LPOBJ lpObj, int iPos)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE || lpObj->bAbilityCardInventoryLoad == false || iPos < 0 || iPos >= ABILITY_CARD_INVENTORY_SIZE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pAbilityCardInventory[iPos];

	if (lpItem->IsItem() == FALSE)
	{
		return;
	}

	SDHP_REQ_ABILITY_CARD_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xEB, 0x01, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.btMode = 1;
	pMsg.wItemCode = lpItem->m_Type;
	pMsg.i64Serial = lpItem->m_Number;
	pMsg.btLevel = lpItem->m_Level;
	pMsg.btOption = lpItem->m_SocketOption[0];
	pMsg.btAddOption = lpItem->m_SocketOption[1];
	pMsg.wCount = this->GetCount(lpItem);
	pMsg.wPos = iPos;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140286050 (mode 0): the sender checks the connection (140286072) and the card inventory load
void CAbilityCard::GDReqDeleteItem(LPOBJ lpObj, INT64 i64Serial)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE || lpObj->bAbilityCardInventoryLoad == false)
	{
		return;
	}

	SDHP_REQ_ABILITY_CARD_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xEB, 0x01, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.btMode = 0;
	pMsg.i64Serial = i64Serial;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump GCAbilityCardInventoryItemListSend 1403D0440
void CAbilityCard::GCInventoryListSend(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	BYTE sendBuf[8192];
	PMSG_ABILITY_CARD_LIST_COUNT pMsg;
	int iOfs = sizeof(pMsg);
	int iCount = 0;

	memset(sendBuf, 0, sizeof(sendBuf));

	for (int i = 0; i < ABILITY_CARD_INVENTORY_SIZE; i++)
	{
		if (lpObj->pAbilityCardInventory[i].IsItem() == FALSE || lpObj->pAbilityCardInventory[i].m_bItemExist == false)
		{
			continue;
		}

		if (iOfs + MAX_ITEM_INFO > sizeof(sendBuf))
		{
			break;
		}

		ItemByteConvert(&sendBuf[iOfs], lpObj->pAbilityCardInventory[i]);
		iOfs += MAX_ITEM_INFO;
		iCount++;
	}

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.h.c = 0xC4;
	pMsg.h.sizeH = SET_NUMBERH(iOfs);
	pMsg.h.sizeL = SET_NUMBERL(iOfs);
	pMsg.h.headcode = S2C_ABILITY_CARD;
	pMsg.h.subcode = 0x15;
	pMsg.wCount = iCount;
	memcpy(sendBuf, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, sendBuf, iOfs);
}

// dump GCAbilityCardInventoryItemOneSend 140622040
void CAbilityCard::GCInventoryItemOneSend(int aIndex, int iPos)
{
	if (iPos < 0 || iPos >= ABILITY_CARD_INVENTORY_SIZE || gObj[aIndex].pAbilityCardInventory[iPos].IsItem() == FALSE)
	{
		return;
	}

	PMSG_ABILITY_CARD_ITEM_ONE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0x18, sizeof(pMsg));
	pMsg.wPos = iPos;
	ItemByteConvert(pMsg.ItemInfo, gObj[aIndex].pAbilityCardInventory[iPos]);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump GCAbilityCardInventoryItemDeleteSend 140622190
void CAbilityCard::GCInventoryItemDeleteSend(int aIndex, int iPos)
{
	PMSG_ABILITY_CARD_ITEM_DELETE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0x21, sizeof(pMsg));
	pMsg.wPos = iPos;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CAbilityCard::GCMoneySend(int aIndex, int iMoney)
{
	PMSG_ABILITY_CARD_MONEY pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0xA2, sizeof(pMsg));
	pMsg.iResult = 1;
	pMsg.iMoney = iMoney;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CAbilityCard::GCMixResultSend(int aIndex, BYTE btResult, int iItemCode, BYTE btOption, BYTE btAddOption, BYTE btCount)
{
	PMSG_ABILITY_CARD_MIX_RESULT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0x02, sizeof(pMsg));
	pMsg.btResult = btResult;
	pMsg.wItemCode = iItemCode;
	pMsg.btOption = btOption;
	pMsg.btAddOption = btAddOption;
	pMsg.btCount = btCount;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1406A61E0
int CAbilityCard::InsertItemAt(LPOBJ lpObj, CItem & Item, int iPos)
{
	if (iPos < 0 || iPos >= ABILITY_CARD_INVENTORY_SIZE || lpObj->pAbilityCardInventory[iPos].IsItem() == TRUE || Item.IsItem() == FALSE)
	{
		return -1;
	}

	lpObj->pAbilityCardInventory[iPos] = Item;
	this->SetPosition(&lpObj->pAbilityCardInventory[iPos], iPos);
	return iPos;
}

// dump 1406A6480: first free storage slot
int CAbilityCard::InsertItem(LPOBJ lpObj, CItem & Item)
{
	for (int i = ABILITY_CARD_BOARD_SIZE; i < ABILITY_CARD_INVENTORY_SIZE; i++)
	{
		if (lpObj->pAbilityCardInventory[i].IsItem() == FALSE)
		{
			return this->InsertItemAt(lpObj, Item, i);
		}
	}

	return -1;
}

// dump 1406A6C20 / 1406A6DF0: added to a card with the same options (a new card with no extra count counts as one)
int CAbilityCard::StackItem(LPOBJ lpObj, CItem & Item)
{
	for (int i = 0; i < ABILITY_CARD_INVENTORY_SIZE; i++)
	{
		CItem * lpCard = &lpObj->pAbilityCardInventory[i];

		if (lpCard->IsItem() == FALSE || lpCard->m_Type != Item.m_Type || lpCard->m_SocketOption[0] != Item.m_SocketOption[0] ||
			lpCard->m_SocketOption[1] != Item.m_SocketOption[1])
		{
			continue;
		}

		int iAdd = this->GetCount(&Item);
		int iCount = this->GetCount(lpCard) + ((iAdd == 0) ? 1 : iAdd);

		if (iCount > ABILITY_CARD_MAX_COUNT)
		{
			return -1;
		}

		this->SetCount(lpCard, iCount);
		return i;
	}

	return -1;
}

// dump 1406A6820 (the skill of a skill card slot 0..2 is removed by the 5th skill tree)
void CAbilityCard::DeleteItem(LPOBJ lpObj, int iPos)
{
	lpObj->pAbilityCardInventory[iPos].Clear();

	if (iPos < ABILITY_CARD_BOARD_SIZE)
	{
		gObjCalCharacter.CalcCharacter(lpObj->m_Index);
	}
}

// DataServer answer of ITEMCREATE_ABILITY_CARD / ITEMCREATE_ABILITY_CARD_MIX (dump ItemSerialCreateRecv 0xC9 / 0xCA)
void CAbilityCard::ItemCreateRecv(int aIndex, int iMapNumber, CItem & Item)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->pAbilityCardInventory == NULL)
	{
		return;
	}

	// dump 1403C18EF / 1403C1348: stacked on a card with the same options (1406A6DF0), else put in the first free storage slot (1406A6480).
	// The position is a WORD, 0xFFFF when the card fits nowhere, but the dump tests it against 0xFF (1403C1991 / 1403C1401): only a card
	// put in slot 255 takes the failure path, a card that fits nowhere takes the success path (the 71:18 send of slot 0xFFFF, 140622040,
	// reads past the card storage: original defect, GCInventoryItemOneSend checks the range; the save 140286150 ignores it itself)
	WORD wPos = (WORD)this->StackItem(lpObj, Item);

	if (wPos == 0xFFFF)
	{
		wPos = (WORD)this->InsertItem(lpObj, Item);
	}

	// dump 1403C1800 (201): no answer; the failure log has no serial
	if (iMapNumber == ITEMCREATE_ABILITY_CARD)
	{
		if (wPos == 0xFF)
		{
			g_Log.Add("[AbilityInventory Insert Item] Error : Failed To Insert Item Type:%d, TypeIndex:%d to [%s][%s]", Item.m_Type >> 9, Item.m_Type & 0x1FF,
				lpObj->AccountID, lpObj->Name);
			return;
		}

		this->GCInventoryItemOneSend(aIndex, wPos);
		this->GDReqSaveItem(lpObj, wPos);
		return;
	}

	// dump 1403C1247 (202): the insert logs with the serial, then E8:01 (1 failed, 0 inserted), ChaosLock released, the 71:02 mix result
	// and the mix result log of the card
	BYTE btResult = ENCHANT_MIX_FAIL;

	if (wPos == 0xFF)
	{
		g_Log.Add("[EnchantItemMix] [%s][%s] Mix Result Insert AbilityCardItem Fail - Serial : %I64d", lpObj->AccountID, lpObj->Name, Item.m_Number);
	}
	else
	{
		this->GCInventoryItemOneSend(aIndex, wPos);
		g_Log.Add("[EnchantItemMix] [%s][%s] Mix Result AbilityCardItem Insert Success - Serial : %I64d", lpObj->AccountID, lpObj->Name, Item.m_Number);
		btResult = ENCHANT_MIX_SUCCESS;
		this->GDReqSaveItem(lpObj, wPos);
	}

	g_EnchantItemMix.GCSendResult(aIndex, btResult);
	lpObj->ChaosLock = FALSE;
	this->GCMixResultSend(aIndex, 0, Item.m_Type, Item.m_SocketOption[0], Item.m_SocketOption[1], 0);

	BYTE ExOption[MAX_EXOPTION_SIZE];
	ItemIsBufExOption(ExOption, &Item);

	// dump 1403C17F6: HO is the strengthen option (1404EC7B0), then the level (1404EC7C0); the sockets by GetSocketSlot (1404E6AC0)
	g_Log.Add("[EnchantItemMix] [%s][%s] Mix Result AbilityCardItem:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]",
		lpObj->AccountID, lpObj->Name, Item.GetName(), Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_Number, (int)Item.m_Durability,
		ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10],
		Item.m_SetOption, Item.m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemStrengthenOption(&Item), g_kJewelOfHarmonySystem.GetItemOptionLevel(&Item),
		g_SocketOptionSystem.GetSocketSlot(&Item, 0), g_SocketOptionSystem.GetSocketSlot(&Item, 1), g_SocketOptionSystem.GetSocketSlot(&Item, 2),
		g_SocketOptionSystem.GetSocketSlot(&Item, 3), g_SocketOptionSystem.GetSocketSlot(&Item, 4), Item.m_BonusSocketOption);
}

// dump 140289280: board rules (level = level + master level)
bool CAbilityCard::IsRowFull(LPOBJ lpObj, int iStart)
{
	for (int i = iStart; i < iStart + 5; i++)
	{
		if (lpObj->pAbilityCardInventory[i].IsItem() == FALSE)
		{
			return false;
		}
	}

	return true;
}

bool CAbilityCard::CanPlaceCard(LPOBJ lpObj, int iItemCode, int iPos)
{
	if (this->IsCardItem(iItemCode) == false)
	{
		return false;
	}

	if (iPos >= ABILITY_CARD_BOARD_SIZE && iPos < ABILITY_CARD_INVENTORY_SIZE)
	{
		return true;
	}

	int iKindA = ItemAttribute[iItemCode].ItemKindA;
	int iKindB = ItemAttribute[iItemCode].ItemKindB;
	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	switch (iPos)
	{
		case 0: return iKindA == 36 && iLevel >= 1200;
		case 1: return iKindA == 36 && iLevel >= 1300;
		case 2: return iKindA == 36 && iLevel >= 1400;
		case 3: return iKindA == 43;
		case 35: return iKindA == 40 && this->IsRowFull(lpObj, 5);
		case 36: return iKindA == 40 && this->IsRowFull(lpObj, 10);
		case 37: return iKindA == 41 && this->IsRowFull(lpObj, 15);
		case 38: return iKindA == 41 && this->IsRowFull(lpObj, 20);
		case 39: return iKindA == 42 && this->IsRowFull(lpObj, 25);
		case 40: return iKindA == 42 && this->IsRowFull(lpObj, 30);
	}

	if (iPos >= 5 && iPos <= 9) return iKindA == 37 && iPos == iKindB - 104 && iLevel >= 1200;
	if (iPos >= 10 && iPos <= 14) return iKindA == 37 && iPos == iKindB - 99 && iLevel >= 1250;
	if (iPos >= 15 && iPos <= 19) return iKindA == 38 && iPos == iKindB - 94 && iLevel >= 1300;
	if (iPos >= 20 && iPos <= 24) return iKindA == 38 && iPos == iKindB - 89 && iLevel >= 1350;
	if (iPos >= 25 && iPos <= 29) return iKindA == 39 && iPos == iKindB - 84 && iLevel >= 1400;
	if (iPos >= 30 && iPos <= 34) return iKindA == 39 && iPos == iKindB - 79 && iLevel >= 1450;

	return false;
}

// item move with flags 29 / 29 (dump 1406A68E0), 29 = moved, 0xFF = fail
BYTE CAbilityCard::MoveItem(LPOBJ lpObj, int iSource, int iTarget, LPBYTE lpItemInfo)
{
	if (lpObj->pAbilityCardInventory == NULL || lpObj->bAbilityCardInventoryLoad == false)
	{
		return 0xFF;
	}

	if (iSource < 0 || iSource >= ABILITY_CARD_INVENTORY_SIZE || iTarget < 0 || iTarget >= ABILITY_CARD_INVENTORY_SIZE || iSource == iTarget)
	{
		g_Log.Add("[AbilityCard] [%s][%s] Move error s: %d, t: %d", lpObj->AccountID, lpObj->Name, iSource, iTarget);
		return 0xFF;
	}

	CItem * lpSource = &lpObj->pAbilityCardInventory[iSource];

	if (lpSource->IsItem() == FALSE || lpObj->pAbilityCardInventory[iTarget].IsItem() == TRUE)
	{
		return 0xFF;
	}

	if (this->CanPlaceCard(lpObj, lpSource->m_Type, iTarget) == false)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,847), lpObj->m_Index, 1);
		return 0xFF;
	}

	lpObj->pAbilityCardInventory[iTarget] = *lpSource;
	this->SetPosition(&lpObj->pAbilityCardInventory[iTarget], iTarget);
	lpSource->Clear();
	ItemByteConvert(lpItemInfo, lpObj->pAbilityCardInventory[iTarget]);

	if (iSource < ABILITY_CARD_BOARD_SIZE || iTarget < ABILITY_CARD_BOARD_SIZE)
	{
		gObjCalCharacter.CalcCharacter(lpObj->m_Index);
	}

	this->GDReqSaveItem(lpObj, iTarget);
	return 29;
}

// state checks shared by the 83 requests, each with its own log as the dump repeats them in 1402861E0 / 140286710 / 140286BE0
// (szFunc + 5 is the action of the window logs: "CGReqAbilityCardLevelUp" -> "AbilityCardLevelUp")
bool CAbilityCard::CanEnterRequest(LPOBJ lpObj, const char * szFunc)
{
	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (lpObj->CloseType != -1)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not CloseType %d", szFunc, lpObj->AccountID, lpObj->Name, lpObj->CloseType);
		return false;
	}

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not MapSvrMoveReq", szFunc, lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[%s][Fail][%s][%s] State is OBJST_DELCMD", szFunc, lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not MapSvrMoveQuit", szFunc, lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[%s][Fail][%s][%s] Transaction == 1, IF_TYPE : %d", szFunc, lpObj->AccountID, lpObj->Name, lpObj->m_IfState.type);
		return false;
	}

	if (lpObj->m_IfState.use == 1)
	{
		const char * szWindow = NULL;

		switch (lpObj->m_IfState.type)
		{
			case 1: szWindow = "Trade"; break;
			case 7: szWindow = "CHAOSBOX"; break;
			case 13: szWindow = "DARK_TRAINER"; break;
			case 21: szWindow = "PENTAGRAMMIXBOX"; break;
		}

		if (szWindow != NULL)
		{
			g_Log.Add("[%s][Fail][%s][%s] Can not %s using %s Window", szFunc, lpObj->AccountID, lpObj->Name, szFunc + 5, szWindow);
			return false;
		}
	}

	// not in the dump: it reads the card storage whether or not the DataServer loaded it (guard against a storage left from before
	// the load)
	if (lpObj->pAbilityCardInventory == NULL || lpObj->bAbilityCardInventoryLoad == false)
	{
		return false;
	}

	return true;
}

// dump CGReqAbilityCardLevelUp 1402861E0: the level up costs of every level up to the target are added
void CAbilityCard::CGReqLevelUp(PMSG_REQ_ABILITY_CARD_LEVELUP * lpMsg, int aIndex)	// dump 1402861E0
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CanEnterRequest(lpObj, "CGReqAbilityCardLevelUp") == false)
	{
		return;
	}

	int iPos = lpMsg->wPos;

	if (iPos >= ABILITY_CARD_INVENTORY_SIZE || lpObj->pAbilityCardInventory[iPos].IsItem() == FALSE)
	{
		g_Log.Add("[CGReqAbilityCardLevelUp] AbilityCard Item Is Not Exist [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	CItem * lpItem = &lpObj->pAbilityCardInventory[iPos];
	int iType = this->GetCardType(lpItem->m_Type);
	int iTarget = lpMsg->btLevel;

	if (iType < 0 || iType >= ABILITY_CARD_TYPE_MAX || lpItem->m_Level >= ABILITY_CARD_MAX_LEVEL || iTarget <= lpItem->m_Level ||
		iTarget > ABILITY_CARD_MAX_LEVEL)
	{
		return;
	}

	int iCards = 0;
	int iMoney = 0;
	int iItems = 0;

	for (int i = lpItem->m_Level; i < iTarget; i++)
	{
		iCards += this->m_LevelUp[iType][i].iReqCardCount;
		iMoney += this->m_LevelUp[iType][i].iReqMoney;
		iItems += this->m_LevelUp[iType][i].iReqItemCount;
	}

	WORD wCount = this->GetCount(lpItem);

	// dump 1402865A9: 1406925F0(aIndex, 10479, -1, 0), the count is compared as a WORD; 140286602: 1406927E0 with a6 = 0
	if (iCards > wCount || iItems > (WORD)gObjGetItemCountInIventory(aIndex, ABILITY_CARD_CRYSTAL / MAX_SUBTYPE_ITEMS,
		ABILITY_CARD_CRYSTAL % MAX_SUBTYPE_ITEMS, -1) || iMoney > lpObj->m_PlayerData->Money)
	{
		return;
	}

	this->SetCount(lpItem, wCount - iCards);
	gObjDeleteItemCount(lpObj, ABILITY_CARD_CRYSTAL, iItems, "Ability Card LevelUp");
	lpObj->m_PlayerData->Money -= iMoney;
	this->GCMoneySend(aIndex, lpObj->m_PlayerData->Money);

	int iOldLevel = lpItem->m_Level;

	lpItem->m_Level = iTarget;
	this->GCInventoryItemOneSend(aIndex, iPos);
	this->GDReqSaveItem(lpObj, iPos);

	if (iPos < ABILITY_CARD_BOARD_SIZE)
	{
		gObjCalCharacter.CalcCharacter(aIndex);
	}

	g_Log.Add("[AbilityCardLevelUp][%s][%s] Card:(%d,%d) Level %d -> %d Cards:%d Crystals:%d Zen:%d Serial:%I64d", lpObj->AccountID, lpObj->Name,
		lpItem->m_Type >> 9, lpItem->m_Type & 0x1FF, iOldLevel, iTarget, iCards, iItems, iMoney, lpItem->m_Number);
}

// dump CGReqAbilityCardReduction 140286710: extra cards exchanged for crystals
void CAbilityCard::CGReqReduction(PMSG_REQ_ABILITY_CARD_REDUCTION * lpMsg, int aIndex)	// dump 140286710
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CanEnterRequest(lpObj, "CGReqAbilityCardReduction") == false)
	{
		return;
	}

	int iPos = lpMsg->wPos;

	// the dump reads the card at wPos with no range check (original defect, guarded)
	if (iPos >= ABILITY_CARD_INVENTORY_SIZE || lpObj->pAbilityCardInventory[iPos].IsItem() == FALSE)
	{
		g_Log.Add("[CGReqAbilityCardReduction] AbilityCard Item Is Not Exist [%s][%s]", lpObj->AccountID, lpObj->Name);	// dump 140286975
		return;
	}

	CItem * lpItem = &lpObj->pAbilityCardInventory[iPos];
	int iReduce = lpMsg->wCount;

	if (this->IsCardItem(lpItem->m_Type) == false || iReduce == 0)	// dump 140286983 / 140286995
	{
		return;
	}

	int iType = this->GetCardType(lpItem->m_Type);

	if (iType < 0 || iType >= ABILITY_CARD_TYPE_MAX || this->m_Reduction[iType].bLoaded == false)
	{
		return;
	}

	ABILITY_CARD_REDUCTION * lpReduction = &this->m_Reduction[iType];
	WORD wCount = this->GetCount(lpItem);

	if (iReduce > wCount)
	{
		return;
	}

	// the dump multiplies in 32 bits, an overflow passes the money check with a negative cost (original defect, guarded)
	__int64 i64Money = (__int64)iReduce * lpReduction->iReqMoney;

	if (i64Money > lpObj->m_PlayerData->Money)
	{
		return;
	}

	lpObj->m_PlayerData->Money -= (int)i64Money;
	this->GCMoneySend(aIndex, lpObj->m_PlayerData->Money);	// 71:A2 (dump 140286A8B)
	// the dump converts the card again with its own options and ext bytes (CItem::Convert 140286B15): nothing changes, the count is
	// in the socket bytes; our Convert has no ext option argument and would clear the stored position
	this->SetCount(lpItem, wCount - iReduce);
	this->GCInventoryItemOneSend(aIndex, iPos);
	this->GDReqSaveItem(lpObj, iPos);

	if ((int)(GetLargeRand() % 1000000) + 1 < lpReduction->iRate)	// 1406AFB90(1, 1000000) at 140286B50
	{
		SDHP_ITEMCREATE pCreate;

		memset(&pCreate, 0, sizeof(pCreate));
		PHeadSetW((LPBYTE)&pCreate, 0x52, sizeof(pCreate));
		pCreate.aIndex = aIndex;
		pCreate.MapNumber = ITEMCREATE_INVENTORY_INSERT;	// dump 140286B64: 235 (203 is the wing core out)
		pCreate.Type = lpReduction->iRewardItemCode;
		pCreate.Dur = lpReduction->iRewardItemCount * iReduce;
		pCreate.lootindex = -1;
		memset(pCreate.SocketOption, 0xFF, sizeof(pCreate.SocketOption));
		memset(pCreate.OptSlot, 0xFF, sizeof(pCreate.OptSlot));
		pCreate.unk31 = 0xFF;
		pCreate.iDropID = -1;
		wsDataCli.DataSend((char *)&pCreate, sizeof(pCreate));
	}
}

ABILITY_CARD_SKILL_INFO * CAbilityCard::GetSkillByItem(int iItemCode, int iClass)
{
	for (std::vector<ABILITY_CARD_SKILL_INFO>::iterator It = this->m_vtSkill.begin(); It != this->m_vtSkill.end(); It++)
	{
		if (It->iItemCode == iItemCode && It->iClass == iClass)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 140289680: one of the 3 equipped cards (card inventory slots 0..2) gives this skill to the class of the user
bool CAbilityCard::IsEquippedCardSkill(LPOBJ lpObj, int iSkill)
{
	if (lpObj->bAbilityCardInventoryLoad == false || lpObj->pAbilityCardInventory == NULL)
	{
		return false;
	}

	for (int i = 0; i <= 2; i++)
	{
		if (lpObj->pAbilityCardInventory[i].IsItem() == FALSE)
		{
			continue;
		}

		ABILITY_CARD_SKILL_INFO * lpInfo = this->GetSkillByItem(lpObj->pAbilityCardInventory[i].m_Type, lpObj->Class);

		if (lpInfo != NULL && lpInfo->iSkillIndex == iSkill)
		{
			return true;
		}
	}

	return false;
}

ABILITY_CARD_SKILL_INFO * CAbilityCard::GetSkillByID(int iID)
{
	for (std::vector<ABILITY_CARD_SKILL_INFO>::iterator It = this->m_vtSkill.begin(); It != this->m_vtSkill.end(); It++)
	{
		if (It->iID == iID)
		{
			return &(*It);
		}
	}

	return NULL;
}

// card created by the DataServer (dump 1403B7980 with map 201 / 202)
void CAbilityCard::CreateCard(int aIndex, int iMapNumber, int iItemCode, BYTE btOption, BYTE btAddOption, WORD wCount)
{
	SDHP_ITEMCREATE pCreate;

	memset(&pCreate, 0, sizeof(pCreate));
	PHeadSetW((LPBYTE)&pCreate, 0x52, sizeof(pCreate));
	pCreate.aIndex = aIndex;
	pCreate.MapNumber = iMapNumber;
	pCreate.Type = iItemCode;
	pCreate.Level = 0;
	pCreate.Dur = 1;
	pCreate.Op1 = (this->GetCardType(iItemCode) == ABILITY_CARD_SKILL) ? 1 : 0;
	pCreate.lootindex = -1;
	pCreate.SocketOption[0] = btOption;
	pCreate.SocketOption[1] = btAddOption;
	pCreate.SocketOption[2] = 0xFF;
	pCreate.SocketOption[3] = LOBYTE(wCount);
	pCreate.SocketOption[4] = HIBYTE(wCount);
	memset(pCreate.OptSlot, 0xFF, sizeof(pCreate.OptSlot));
	pCreate.unk31 = 0xFF;
	pCreate.iDropID = -1;
	wsDataCli.DataSend((char *)&pCreate, sizeof(pCreate));
}

// dump CGReqAbilityCardConversion 140286BE0: a skill card turns into the other skill card of the class (Type 0 <-> 1),
// the cards spent on its level ups come back
void CAbilityCard::CGReqConversion(PMSG_REQ_ABILITY_CARD_CONVERSION * lpMsg, int aIndex)	// dump 140286BE0
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CanEnterRequest(lpObj, "CGReqAbilityCardConversion") == false)
	{
		return;
	}

	int iPos = lpMsg->wPos;

	if (iPos >= ABILITY_CARD_INVENTORY_SIZE || lpObj->pAbilityCardInventory[iPos].IsItem() == FALSE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pAbilityCardInventory[iPos];

	if (this->GetCardType(lpItem->m_Type) != ABILITY_CARD_SKILL)
	{
		return;
	}

	ABILITY_CARD_SKILL_INFO * lpSource = this->GetSkillByItem(lpItem->m_Type, lpObj->Class);
	ABILITY_CARD_SKILL_INFO * lpTarget = this->GetSkillByID(lpMsg->btSkillID);

	if (lpSource == NULL || lpTarget == NULL || lpTarget->iClass != lpObj->Class || lpTarget->iType == lpSource->iType)
	{
		return;
	}

	int iCards = this->GetCount(lpItem) + 1;

	for (int i = 0; i < lpItem->m_Level && i < ABILITY_CARD_MAX_LEVEL; i++)
	{
		iCards += this->m_LevelUp[ABILITY_CARD_SKILL][i].iReqCardCount;
	}

	double dArg = iCards;
	double dPieces = 0.0;
	double dMoney = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_ABILITY_TREE, 284, &dArg, 1, dPieces);
	g_FormulaData.GetValue(FORMULA_TYPE_ABILITY_TREE, 285, &dArg, 1, dMoney);

	int iPieces = (int)dPieces;
	int iMoney = (int)dMoney;
	// dump 140287101 / 140287119: 1406925F0(aIndex, 10478 / 10404, -1, 0), WORD counts; the old pieces only when the pieces are short
	int iPiece = (WORD)gObjGetItemCountInIventory(aIndex, ABILITY_CARD_PIECE / MAX_SUBTYPE_ITEMS, ABILITY_CARD_PIECE % MAX_SUBTYPE_ITEMS, -1);

	if ((iPiece < iPieces && iPiece + (WORD)gObjGetItemCountInIventory(aIndex, ABILITY_CARD_PIECE_OLD / MAX_SUBTYPE_ITEMS,
		ABILITY_CARD_PIECE_OLD % MAX_SUBTYPE_ITEMS, -1) < iPieces) || iMoney > lpObj->m_PlayerData->Money)
	{
		PMSG_ABILITY_CARD_CONVERSION pMsg;

		PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0x06, sizeof(pMsg));
		pMsg.btResult = 1;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	if (iPiece >= iPieces)
	{
		gObjDeleteItemCount(lpObj, ABILITY_CARD_PIECE, iPieces, "Ability Card Conversion");
	}
	else
	{
		if (iPiece != 0)	// dump 140287173
		{
			gObjDeleteItemCount(lpObj, ABILITY_CARD_PIECE, iPiece, "Ability Card Conversion");
		}

		gObjDeleteItemCount(lpObj, ABILITY_CARD_PIECE_OLD, iPieces - iPiece, "Ability Card Conversion");
	}

	lpObj->m_PlayerData->Money -= iMoney;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);

	BYTE btOption = lpItem->m_SocketOption[0];
	BYTE btAddOption = lpItem->m_SocketOption[1];
	INT64 i64Serial = lpItem->m_Number;

	g_Log.Add("[AbilityCardConversion][%s][%s] Card:(%d,%d) -> (%d,%d) Cards:%d Pieces:%d Zen:%d Serial:%I64d", lpObj->AccountID, lpObj->Name,
		lpItem->m_Type >> 9, lpItem->m_Type & 0x1FF, lpTarget->iItemCode >> 9, lpTarget->iItemCode & 0x1FF, iCards, iPieces, iMoney, i64Serial);

	this->DeleteItem(lpObj, iPos);
	this->GCInventoryItemDeleteSend(aIndex, iPos);
	this->GDReqDeleteItem(lpObj, i64Serial);

	for (int i = ABILITY_CARD_BOARD_SIZE; i < ABILITY_CARD_INVENTORY_SIZE; i++)
	{
		CItem * lpCard = &lpObj->pAbilityCardInventory[i];

		if (lpCard->IsItem() == TRUE && lpCard->m_Type == lpTarget->iItemCode && lpCard->m_SocketOption[1] == btAddOption)
		{
			int iCount = this->GetCount(lpCard) + iCards;

			// dump 1402873DA adds the cards to the WORD count of the first stack without any limit; a stack over the limit of
			// StackItem keeps looking, so the cards that come back are never cut (the old clamp lost them)
			if (iCount > ABILITY_CARD_MAX_COUNT)
			{
				continue;
			}

			this->SetCount(lpCard, iCount);
			this->GCInventoryItemOneSend(aIndex, i);
			this->GDReqSaveItem(lpObj, i);
			return;
		}
	}

	this->CreateCard(aIndex, ITEMCREATE_ABILITY_CARD, lpTarget->iItemCode, btOption, btAddOption, iCards - 1);
}

// dump 1402891C0: the card exists in AbilityCardBook.xml for the class with these options
bool CAbilityCard::IsCardForClass(int iItemCode, int iClass, BYTE btOption, BYTE btAddOption)
{
	if (iClass < 0 || iClass >= ABILITY_CARD_MAX_CLASS)
	{
		return false;
	}

	for (std::vector<ABILITY_CARD_BOOK>::iterator It = this->m_vtBook.begin(); It != this->m_vtBook.end(); It++)
	{
		if (It->iItemCode == iItemCode && It->bClass[iClass] == true && It->btOption == btOption && It->btAddOption == btAddOption)
		{
			return true;
		}
	}

	return false;
}

int CAbilityCard::RollFromList(std::vector<ABILITY_CARD_BOOK *> & vtList, LPBYTE lpSocketOption)
{
	if (vtList.empty() == true)
	{
		return -1;
	}

	ABILITY_CARD_BOOK * lpBook = vtList[rand() % vtList.size()];

	lpSocketOption[0] = lpBook->btOption;
	lpSocketOption[1] = lpBook->btAddOption;
	lpSocketOption[2] = 0xFF;
	lpSocketOption[3] = 0;
	lpSocketOption[4] = 0;

	return lpBook->iItemCode;
}

// dump 140288EF0: options of a dropped card without options
void CAbilityCard::RollCardOption(int iItemCode, int iClass, LPBYTE lpSocketOption)
{
	std::vector<ABILITY_CARD_BOOK *> vtList;

	if (iClass < 0 || iClass >= ABILITY_CARD_MAX_CLASS)
	{
		return;
	}

	for (std::vector<ABILITY_CARD_BOOK>::iterator It = this->m_vtBook.begin(); It != this->m_vtBook.end(); It++)
	{
		if (It->iItemCode == iItemCode && It->bClass[iClass] == true)
		{
			vtList.push_back(&(*It));
		}
	}

	BYTE btCount[2] = { lpSocketOption[3], lpSocketOption[4] };

	if (this->RollFromList(vtList, lpSocketOption) != -1)
	{
		lpSocketOption[3] = btCount[0];
		lpSocketOption[4] = btCount[1];
	}
}

// dump 1402888D0: option card of a level (ItemKindB 109..113)
int CAbilityCard::RollCardByKindB(int iClass, int iKindB, LPBYTE lpSocketOption)
{
	std::vector<ABILITY_CARD_BOOK *> vtList;

	if (iClass < 0 || iClass >= ABILITY_CARD_MAX_CLASS)
	{
		return -1;
	}

	for (std::vector<ABILITY_CARD_BOOK>::iterator It = this->m_vtBook.begin(); It != this->m_vtBook.end(); It++)
	{
		if (It->bClass[iClass] == true && It->iItemCode >= 0 && It->iItemCode < MAX_ITEMS && ItemAttribute[It->iItemCode].ItemKindB == iKindB)
		{
			vtList.push_back(&(*It));
		}
	}

	return this->RollFromList(vtList, lpSocketOption);
}

// dump 140288AD0: elite card of a color (ItemKindA 40..42)
int CAbilityCard::RollCardByKindA(int iClass, int iKindA, LPBYTE lpSocketOption)
{
	std::vector<ABILITY_CARD_BOOK *> vtList;

	if (iClass < 0 || iClass >= ABILITY_CARD_MAX_CLASS)
	{
		return -1;
	}

	for (std::vector<ABILITY_CARD_BOOK>::iterator It = this->m_vtBook.begin(); It != this->m_vtBook.end(); It++)
	{
		if (It->bClass[iClass] == true && It->iItemCode >= 0 && It->iItemCode < MAX_ITEMS && ItemAttribute[It->iItemCode].ItemKindA == iKindA)
		{
			vtList.push_back(&(*It));
		}
	}

	return this->RollFromList(vtList, lpSocketOption);
}

// dump 1402890C0: add option by AbilityCardAddOption.xml rates
int CAbilityCard::RollAddOption()
{
	int iRoll = GetLargeRand() % 1000000 + 1;
	int iSum = 0;

	for (std::vector<ABILITY_CARD_ADD_OPTION>::iterator It = this->m_vtAddOption.begin(); It != this->m_vtAddOption.end(); It++)
	{
		iSum += It->iRate;

		if (iRoll <= iSum)
		{
			return It->iIndex;
		}
	}

	return -1;
}

// dump 140288CD0: skill card of the class with a rolled add option
int CAbilityCard::RollSkillCard(int iClass, LPBYTE lpSocketOption)
{
	int iAddOption = this->RollAddOption();

	if (iAddOption == -1 || iClass < 0 || iClass >= ABILITY_CARD_MAX_CLASS)
	{
		return -1;
	}

	std::vector<ABILITY_CARD_BOOK *> vtList;

	for (std::vector<ABILITY_CARD_BOOK>::iterator It = this->m_vtBook.begin(); It != this->m_vtBook.end(); It++)
	{
		if (It->bClass[iClass] == true && It->btAddOption == iAddOption && It->iItemCode >= 0 && It->iItemCode < MAX_ITEMS &&
			ItemAttribute[It->iItemCode].ItemKindA == 36)
		{
			vtList.push_back(&(*It));
		}
	}

	return this->RollFromList(vtList, lpSocketOption);
}

// dump CGAbilityCardItemGetRequest 1406217F0: cards picked up from the ground go to the card storage
void CAbilityCard::CGItemGetRequest(PMSG_REQ_ABILITY_CARD_GET * lpMsg, int aIndex)	// dump 1406217F0
{
	PMSG_ABILITY_CARD_GET_RESULT pResult;

	memset(&pResult, 0, sizeof(pResult));
	pResult.h.c = 0xC3;
	pResult.h.size = sizeof(pResult);
	pResult.h.headcode = S2C_ABILITY_CARD;
	pResult.h.subcode = 0x11;
	pResult.btResult = 0xFF;

	if (gObjIsConnected(aIndex) == FALSE)
	{
		g_Log.AddC(TColor::Red, "[ERROR] (CGAbilityCardItemGetRequest) gObjIsConnected(aIndex) == FALSE, ignored [%d]", aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->CloseType != -1 || lpObj->pAbilityCardInventory == NULL)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_bSecurityCheck == false || lpObj->DieRegen != FALSE || g_NewPVP.IsObserver(*lpObj) != FALSE)	// dump 1406217F0
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if (lpObj->bAbilityCardInventoryLoad == false || lpObj->DieRegen != FALSE)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if (lpObj->m_IfState.use == 1)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,597), aIndex, 1);
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[%s][%s] CGAbilityCardItemGetRequest() Failed : Transaction == 1, IF_TYPE : %d", lpObj->AccountID, lpObj->Name,
			lpObj->m_IfState.type);
		return;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[GremoryCase][DebugLog][%s][%s] Waiting AbilityCard Item Reward(CGItemGetReq)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,561), aIndex, 1);
		return;
	}

	if (g_PersonalStore.IsTransaction(lpObj) == true)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[PersonalStore][DebugLog][%s][%s] Waiting DB Transaction(CGItemGetReq)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend("Private Store transaction processing, please wait", aIndex, 1);
		return;
	}

	int iItemNum = MAKE_NUMBERW(lpMsg->NumberH, lpMsg->NumberL);
	int iMap = lpObj->MapNumber;

	if (MaxItemTypeRange(iItemNum) == FALSE || MAX_MAP_RANGE(iMap) == FALSE)
	{
		g_Log.Add("error-L3 : %s %d", __FILE__, __LINE__);
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	CMapItem * lpMapItem = &MapC[iMap].m_cItem[iItemNum];

	if (lpMapItem->IsItem() == FALSE || lpMapItem->Give == true || lpMapItem->live == false || this->IsCardItem(lpMapItem->m_Type) == false)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if (lpMapItem->m_SocketOption[0] == 0xFF && lpMapItem->m_SocketOption[1] == 0xFF)
	{
		this->RollCardOption(lpMapItem->m_Type, lpObj->Class, lpMapItem->m_SocketOption);
	}

	if (lpMapItem->m_SocketOption[3] == 0xFF && lpMapItem->m_SocketOption[4] == 0xFF)
	{
		this->SetCount(lpMapItem, 0);
	}

	if (this->IsCardForClass(lpMapItem->m_Type, lpObj->Class, lpMapItem->m_SocketOption[0], lpMapItem->m_SocketOption[1]) == false)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	CItem Item = *lpMapItem;
	int iPos = -1;

	// dump 1406A6CA0: added to a card of the storage
	for (int i = 0; i < ABILITY_CARD_INVENTORY_SIZE; i++)
	{
		CItem * lpCard = &lpObj->pAbilityCardInventory[i];

		if (lpCard->IsItem() == FALSE || lpCard->m_Type != Item.m_Type || lpCard->m_SocketOption[0] != Item.m_SocketOption[0] ||
			lpCard->m_SocketOption[1] != Item.m_SocketOption[1])
		{
			continue;
		}

		int iAdd = this->GetCount(&Item);
		int iCount = this->GetCount(lpCard) + ((iAdd == 0) ? 1 : iAdd);

		if (iCount <= ABILITY_CARD_MAX_COUNT && MapC[iMap].ItemGive(aIndex, iItemNum, true) == TRUE)
		{
			this->SetCount(lpCard, iCount);
			iPos = i;
		}

		break;
	}

	if (iPos != -1)
	{
		pResult.btResult = 0xFD;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		this->GCInventoryItemOneSend(aIndex, iPos);
		this->GDReqSaveItem(lpObj, iPos);
		return;
	}

	// dump 1406217F0: the item is given first, then 1406A6600 puts it in the first free storage slot (50..529, 1406A6430); with
	// a full storage the dump sends 0xFF, the storage list (1403D0440) and the party notice (140600730), and the card is lost
	// (original defect). Here the free slot is found first and a full storage leaves the card on the ground (0xFF and the list)
	for (int i = ABILITY_CARD_BOARD_SIZE; i < ABILITY_CARD_INVENTORY_SIZE; i++)
	{
		if (lpObj->pAbilityCardInventory[i].IsItem() == FALSE)
		{
			iPos = i;
			break;
		}
	}

	if (iPos == -1 || MapC[iMap].ItemGive(aIndex, iItemNum, false) != TRUE)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

		if (iPos == -1)
		{
			this->GCInventoryListSend(aIndex);
		}

		return;
	}

	iPos = this->InsertItemAt(lpObj, Item, iPos);

	pResult.btResult = LOBYTE(iPos);
	ItemByteConvert(pResult.ItemInfo, lpObj->pAbilityCardInventory[iPos]);
	IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
	this->GDReqSaveItem(lpObj, iPos);

	g_Log.Add("[%s][%s][%d]%d/%d Get serial:%I64d [%d,%d] Level:%d Option:[%d,%d] Count:%d", lpObj->AccountID, lpObj->Name, iMap, lpObj->X,
		lpObj->Y, Item.m_Number, Item.m_Type >> 9, Item.m_Type & 0x1FF, Item.m_Level, Item.m_SocketOption[0], Item.m_SocketOption[1],
		this->GetCount(&Item));

	// dump 140622006: the party sees the picked card (C1:47), like the ground items of CGItemGetRequest
	GSProtocol.GCSendGetItemInfoForParty(aIndex, lpMapItem);
}

// dump 14028FD90: the option of an option / skill card by its OptionIndex
ABILITY_CARD_OPTION_INFO * CAbilityCard::GetOption(int iItemCode, int iIndex)
{
	for (std::vector<ABILITY_CARD_OPTION_INFO>::iterator It = this->m_vtOption.begin(); It != this->m_vtOption.end(); It++)
	{
		if (It->iItemCode == iItemCode && It->iIndex == iIndex)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 14028FDE0
ABILITY_CARD_ADD_OPTION * CAbilityCard::GetAddOption(int iIndex)
{
	for (std::vector<ABILITY_CARD_ADD_OPTION>::iterator It = this->m_vtAddOption.begin(); It != this->m_vtAddOption.end(); It++)
	{
		if (It->iIndex == iIndex)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 1402877B0: option value = AbilityTree formula of the card level
void CAbilityCard::AddOptionValue(LPOBJ lpObj, int iIndex, int iFormulaID, int iLevel)
{
	if (iIndex < 0 || iIndex >= ABILITY_CARD_OPTION_COUNT)
	{
		return;
	}

	double dArg = iLevel;
	double dValue = 0.0;

	if (g_FormulaData.GetValue(FORMULA_TYPE_ABILITY_TREE, iFormulaID, &dArg, 1, dValue) == false)
	{
		return;
	}

	lpObj->m_PlayerData->m_fAbilityCardOption[iIndex] += (float)dValue;
}

// dump 140287460 (start of CalcCharacter): the options of the cards on the board, the 5th skill of the skill cards and the
// extra ability flags of the material card
void CAbilityCard::CalcOption(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	memset(lpObj->m_PlayerData->m_fAbilityCardOption, 0, sizeof(lpObj->m_PlayerData->m_fAbilityCardOption));
	lpObj->m_PlayerData->m_btExtraAbilityNuke = 0;
	lpObj->m_PlayerData->m_btExtraAbilityBolt = 0;
	lpObj->m_PlayerData->m_btExtraAbilityWideArea = 0;

	if (lpObj->bAbilityCardInventoryLoad == false || lpObj->pAbilityCardInventory == NULL)
	{
		return;
	}

	for (int n = 0; n < ABILITY_CARD_BOARD_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pAbilityCardInventory[n];

		if (lpItem->IsItem() == FALSE || this->CanPlaceCard(lpObj, lpItem->m_Type, n) == false)
		{
			continue;
		}

		int iKindA = ItemAttribute[lpItem->m_Type].ItemKindA;
		BYTE btOption = lpItem->m_SocketOption[0];
		BYTE btAddOption = lpItem->m_SocketOption[1];

		if (iKindA == 36)
		{
			ABILITY_CARD_SKILL_INFO * lpSkill = this->GetSkillByItem(lpItem->m_Type, lpObj->Class);

			if (lpSkill == NULL || this->IsCardForClass(lpItem->m_Type, lpObj->Class, btOption, btAddOption) == false)
			{
				continue;
			}

			this->AddCardOptions(lpObj, lpItem);

			if (lpItem->m_Option1 != 0 && gObjGetMagicSearch(lpObj, lpSkill->iReqSkill) != NULL && gObjGetMagicSearch(lpObj, lpItem->m_Special[0]) == NULL)
			{
				int iPos = gObjWeaponMagicAdd(lpObj, lpItem->m_Special[0], (BYTE)lpItem->m_Level);

				if (iPos >= 0)
				{
					GSProtocol.GCMagicListOneSend(lpObj->m_Index, iPos, lpItem->m_Special[0], (BYTE)lpItem->m_Level, 0, 0);
				}
			}
		}
		else if (iKindA >= 37 && iKindA <= 42)
		{
			if (this->IsCardForClass(lpItem->m_Type, lpObj->Class, btOption, btAddOption) == true)
			{
				this->AddCardOptions(lpObj, lpItem);
			}
		}
		else if (iKindA == 43 && this->IsCardForClass(lpItem->m_Type, lpObj->Class, btOption, btAddOption) == true)
		{
			switch (btOption)
			{
				case ABILITY_CARD_OPT_NUKE_ATTACK: lpObj->m_PlayerData->m_btExtraAbilityNuke = 1; break;
				case ABILITY_CARD_OPT_BOLT_ATTACK: lpObj->m_PlayerData->m_btExtraAbilityBolt = 1; break;
				case ABILITY_CARD_OPT_AREA_ATTACK: lpObj->m_PlayerData->m_btExtraAbilityWideArea = 1; break;
			}
		}
	}

	// dump 1406A13C0: the card stats count as added stats
	lpObj->AddStrength += (int)lpObj->m_PlayerData->m_fAbilityCardOption[ABILITY_CARD_OPT_STRENGTH];
	lpObj->AddDexterity += (int)lpObj->m_PlayerData->m_fAbilityCardOption[ABILITY_CARD_OPT_AGILITY];
	lpObj->AddVitality += (int)lpObj->m_PlayerData->m_fAbilityCardOption[ABILITY_CARD_OPT_VITALITY];
	lpObj->AddEnergy += (int)lpObj->m_PlayerData->m_fAbilityCardOption[ABILITY_CARD_OPT_ENERGY];
}

void CAbilityCard::AddCardOptions(LPOBJ lpObj, CItem * lpItem)
{
	ABILITY_CARD_OPTION_INFO * lpOption = this->GetOption(lpItem->m_Type, lpItem->m_SocketOption[0]);

	if (lpOption != NULL)
	{
		this->AddOptionValue(lpObj, lpItem->m_SocketOption[0], lpOption->iFormulaID, lpItem->m_Level);
	}

	ABILITY_CARD_ADD_OPTION * lpAddOption = this->GetAddOption(lpItem->m_SocketOption[1]);

	if (lpAddOption != NULL)
	{
		this->AddOptionValue(lpObj, lpItem->m_SocketOption[1], lpAddOption->iFormulaID, lpItem->m_Level);
	}
}

// dump 140288120 (CalcCharacter after the 4th tree max life): attack / wizardry / curse (flat, mastery, every 20 levels, 5th
// wings), defense (/ 2, shield), critical / excellent damage and rates, life / mana / AG, AG recovery
void CAbilityCard::CalcCharacter(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	float * fOption = lpObj->m_PlayerData->m_fAbilityCardOption;
	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
	bool b5thWing = lpObj->pInventory[7].IsItem() == TRUE && lpObj->pInventory[7].m_IsValidItem == true &&
		ItemAttribute[lpObj->pInventory[7].m_Type].ItemKindA == 6 && ItemAttribute[lpObj->pInventory[7].m_Type].ItemKindB == 106;

	int iAttack = (int)(fOption[ABILITY_CARD_OPT_MASTERY_ATTACK] + (float)iLevel * fOption[ABILITY_CARD_OPT_ATTACK_PER_20LV] / 20.0f);
	int iMagic = (int)(fOption[ABILITY_CARD_OPT_MASTERY_MAGIC] + (float)iLevel * fOption[ABILITY_CARD_OPT_MAGIC_PER_20LV] / 20.0f);
	int iCurse = (int)(fOption[ABILITY_CARD_OPT_MASTERY_CURSE] + (float)iLevel * fOption[ABILITY_CARD_OPT_CURSE_PER_20LV] / 20.0f);

	lpObj->m_AttackDamageMinLeft += (int)fOption[ABILITY_CARD_OPT_MIN_ATTACK] + iAttack;
	lpObj->m_AttackDamageMaxLeft += (int)fOption[ABILITY_CARD_OPT_MAX_ATTACK] + iAttack;
	lpObj->m_AttackDamageMinRight += (int)fOption[ABILITY_CARD_OPT_MIN_ATTACK] + iAttack;
	lpObj->m_AttackDamageMaxRight += (int)fOption[ABILITY_CARD_OPT_MAX_ATTACK] + iAttack;
	lpObj->m_MagicDamageMin += (int)fOption[ABILITY_CARD_OPT_MIN_MAGIC] + iMagic;
	lpObj->m_MagicDamageMax += (int)fOption[ABILITY_CARD_OPT_MAX_MAGIC] + iMagic;
	lpObj->m_CurseDamageMin += (int)fOption[ABILITY_CARD_OPT_MIN_CURSE] + iCurse;
	lpObj->m_CurseDamageMax += (int)fOption[ABILITY_CARD_OPT_MAX_CURSE] + iCurse;

	int iDefense = (int)fOption[ABILITY_CARD_OPT_DEFENSE];

	if (b5thWing == true)
	{
		lpObj->m_AttackDamageMinLeft += (int)fOption[ABILITY_CARD_OPT_5TH_WING_ATTACK];
		lpObj->m_AttackDamageMaxLeft += (int)fOption[ABILITY_CARD_OPT_5TH_WING_ATTACK];
		lpObj->m_AttackDamageMinRight += (int)fOption[ABILITY_CARD_OPT_5TH_WING_ATTACK];
		lpObj->m_AttackDamageMaxRight += (int)fOption[ABILITY_CARD_OPT_5TH_WING_ATTACK];
		lpObj->m_MagicDamageMin += (int)fOption[ABILITY_CARD_OPT_5TH_WING_MAGIC];
		lpObj->m_MagicDamageMax += (int)fOption[ABILITY_CARD_OPT_5TH_WING_MAGIC];
		lpObj->m_CurseDamageMin += (int)fOption[ABILITY_CARD_OPT_5TH_WING_CURSE];
		lpObj->m_CurseDamageMax += (int)fOption[ABILITY_CARD_OPT_5TH_WING_CURSE];
		iDefense = (int)((float)iDefense + fOption[ABILITY_CARD_OPT_5TH_WING_DEFENSE]);
	}

	lpObj->m_Defense += iDefense * 10 / 20;

	if ((lpObj->pInventory[0].IsItem() == TRUE && ItemAttribute[lpObj->pInventory[0].m_Type].ItemKindB == 15) ||
		(lpObj->pInventory[1].IsItem() == TRUE && ItemAttribute[lpObj->pInventory[1].m_Type].ItemKindB == 15))
	{
		lpObj->m_Defense = (int)(fOption[ABILITY_CARD_OPT_SHIELD_DEFENSE] * 10.0f / 20.0f + (float)lpObj->m_Defense);
	}

	lpObj->m_PlayerData->SetOpAddCriticalDamage += (short)fOption[ABILITY_CARD_OPT_CRITICAL_DAMAGE];
	lpObj->m_PlayerData->SetOpAddExDamage += (short)fOption[ABILITY_CARD_OPT_EXCELLENT_DAMAGE];
	lpObj->m_CriticalDamage += (int)fOption[ABILITY_CARD_OPT_CRITICAL_RATE];
	lpObj->m_ExcelentDamage += (int)fOption[ABILITY_CARD_OPT_EXCELLENT_RATE];
	lpObj->AddLife += (int)fOption[ABILITY_CARD_OPT_HP];
	lpObj->AddMana += (int)fOption[ABILITY_CARD_OPT_MP];
	lpObj->AddBP += (int)fOption[ABILITY_CARD_OPT_AG];
	lpObj->m_PlayerData->SetOpIncAGValue += (short)fOption[ABILITY_CARD_OPT_AG_RECOVERY];

	// dump 14057AD90 (attack / defense success rate), 140572E90 / 1405760D0 (skill attack)
	lpObj->m_PlayerData->m_AttackRatePvM += (int)fOption[ABILITY_CARD_OPT_ATTACK_RATE];
	lpObj->m_SuccessfulBlocking += (int)fOption[ABILITY_CARD_OPT_DEFENSE_RATE];
	lpObj->m_PlayerData->SetOpAddSkillAttack += (short)fOption[ABILITY_CARD_OPT_SKILL_ATTACK];
}

bool CAbilityCard::IsTreeSkill(int iSkill)
{
	int iUseType = MagicDamageC.GetSkillUseType(iSkill);

	return iUseType == 13 || iUseType == 14;
}

// the required 4th tree skill of a 5th skill, from the skill card on the board that gives it, 0 = none
int CAbilityCard::GetCardReqSkill(LPOBJ lpObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER || lpObj->bAbilityCardInventoryLoad == false || lpObj->pAbilityCardInventory == NULL)
	{
		return 0;
	}

	for (int n = 0; n < 3; n++)
	{
		CItem * lpItem = &lpObj->pAbilityCardInventory[n];

		if (lpItem->IsItem() == FALSE || ItemAttribute[lpItem->m_Type].ItemKindA != 36)
		{
			continue;
		}

		ABILITY_CARD_SKILL_INFO * lpSkill = this->GetSkillByItem(lpItem->m_Type, lpObj->Class);

		if (lpSkill != NULL && lpSkill->iSkillIndex == iSkill)
		{
			return lpSkill->iReqSkill;
		}
	}

	return 0;
}

// a 5th skill uses the enhancements of its required 4th tree skill
float CAbilityCard::GetSkillEnhanceValue(LPOBJ lpObj, int iSkill, int iEnhance)
{
	if (lpObj->Type != OBJ_USER || this->IsTreeSkill(iSkill) == false)
	{
		return 0.0f;
	}

	int iReqSkill = this->GetCardReqSkill(lpObj, iSkill);

	if (iReqSkill <= 0 || g_SkillTree4th.IsTreeSkill(iReqSkill) == false)
	{
		return 0.0f;
	}

	return g_SkillTree4th.GetSkillEnhanceValue(lpObj, iReqSkill, iEnhance);
}

float CAbilityCard::GetOptionValue(LPOBJ lpObj, int iIndex)
{
	if (lpObj->Type != OBJ_USER || iIndex < 0 || iIndex >= ABILITY_CARD_OPTION_COUNT)
	{
		return 0.0f;
	}

	return lpObj->m_PlayerData->m_fAbilityCardOption[iIndex];
}

// dump 14028F6E0: after a 4th / 5th tree skill, the extra ability of the buffs 421 / 422 / 423 or the material card: Nuke
// (14028F830, the target, effect 2086), Bolt (14028F8E0, 2 targets within 4 of it, 2087) or Wide Area (14028FA90, 10 within 7,
// 2088)
void CAbilityCard::ApplyExtraAbility(LPOBJ lpObj, int aTargetIndex, CMagicInf * lpMagic)
{
	if ((lpObj->Type != OBJ_USER && lpObj->Type != OBJ_MONSTER) || ObjectMaxRange(aTargetIndex) == false || lpMagic == NULL)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if ((lpTargetObj->Type != OBJ_USER && lpTargetObj->Type != OBJ_MONSTER) ||
		(g_SkillTree4th.IsTreeSkill(lpMagic->m_Skill) == false && this->IsTreeSkill(lpMagic->m_Skill) == false))
	{
		return;
	}

	int iType = -1;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ADDITIONAL_NUKE_DAMAGE) == TRUE)
	{
		iType = 0;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ADDITIONAL_BOLT_DAMAGE) == TRUE)
	{
		iType = 1;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ADDITIONAL_WIDE_AREA_DAMAGE) == TRUE)
	{
		iType = 2;
	}
	else if (lpObj->Type == OBJ_USER)
	{
		if (lpObj->m_PlayerData->m_btExtraAbilityWideArea == 1)
		{
			iType = 2;
		}
		else if (lpObj->m_PlayerData->m_btExtraAbilityBolt == 1)
		{
			iType = 1;
		}
		else if (lpObj->m_PlayerData->m_btExtraAbilityNuke == 1)
		{
			iType = 0;
		}
	}

	if (iType == 0)
	{
		if (gObjIsConnected(lpObj->m_Index) == TRUE || gObjIsConnected(aTargetIndex) == TRUE)
		{
			gclassObjAttack.ExtraAbilityAttack(lpObj, lpTargetObj, lpMagic, 0);
			GSProtocol.GCMagicAttackNumberSend(lpTargetObj, 2086, aTargetIndex, TRUE);
		}

		return;
	}

	if (iType != 1 && iType != 2)
	{
		return;
	}

	int iRange = (iType == 1) ? 4 : 7;
	int iMax = (iType == 1) ? 2 : 10;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CalDistance(lpTargetObj->X, lpTargetObj->Y, gObj[tObjNum].X, gObj[tObjNum].Y) > iRange)
		{
			continue;
		}

		gclassObjAttack.ExtraAbilityAttack(lpObj, &gObj[tObjNum], lpMagic, iType);
		GSProtocol.GCMagicAttackNumberSend(&gObj[tObjNum], (iType == 1) ? 2087 : 2088, tObjNum, TRUE);

		if (++iCount >= iMax)
		{
			break;
		}
	}
}

// ---------------------------------------------------------------------------------------------------------------------------
// 5th tree skills (UseType 13 / 14, dump CSkillTree5th 140289800..14028EB00): the skill cards on the board give them, they use
// the enhancements of their required 4th tree skill (GetSkillEnhanceValue) and end with the extra ability on the first target
// ---------------------------------------------------------------------------------------------------------------------------

static void SkillTree5thTrackTarget(int tObjNum, int aTargetIndex, int & iFirst)
{
	if (tObjNum == aTargetIndex || iFirst == -1)
	{
		iFirst = tObjNum;
	}
}

// dump 14028F2D0: skill damage of the skill cards on the board slots 0..2 whose skill is iSkill: AbilityTree formula of the card
// level + the slot's card option (51 / 56 / 61)
int CAbilityCard::GetSkillCardDamage(LPOBJ lpObj, int iSkill)
{
	if (lpObj->Type != OBJ_USER || lpObj->bAbilityCardInventoryLoad == false || lpObj->pAbilityCardInventory == NULL)
	{
		return 0;
	}

	static const int s_SlotOption[3] = { ABILITY_CARD_OPT_SLOT1_SKILL_ATTACK, ABILITY_CARD_OPT_SLOT2_SKILL_ATTACK, ABILITY_CARD_OPT_SLOT3_SKILL_ATTACK };
	int iDamage = 0;

	for (int n = 0; n < 3; n++)
	{
		CItem * lpItem = &lpObj->pAbilityCardInventory[n];

		if (lpItem->IsItem() == FALSE || ItemAttribute[lpItem->m_Type].ItemKindA != 36 || lpItem->m_Special[0] != iSkill)
		{
			continue;
		}

		ABILITY_CARD_SKILL_INFO * lpSkill = this->GetSkillByItem(lpItem->m_Type, lpObj->Class);

		if (lpSkill == NULL)
		{
			continue;
		}

		double dArg = lpItem->m_Level;
		double dValue = 0.0;

		g_FormulaData.GetValue(FORMULA_TYPE_ABILITY_TREE, lpSkill->iFormulaID, &dArg, 1, dValue);
		iDamage = (int)((float)(int)(dValue + (double)iDamage) + this->GetOptionValue(lpObj, s_SlotOption[n]));
	}

	return iDamage;
}

// dump 14028F4E0: StaticOptionValue of the skill card of iSkill (-1 = any) with StaticOptionIndex iIndex
int CAbilityCard::GetCardStaticOption(LPOBJ lpObj, int iSkill, int iIndex)
{
	if (lpObj->Type != OBJ_USER || lpObj->bAbilityCardInventoryLoad == false || lpObj->pAbilityCardInventory == NULL)
	{
		return 0;
	}

	for (int n = 0; n < 3; n++)
	{
		CItem * lpItem = &lpObj->pAbilityCardInventory[n];

		if (lpItem->IsItem() == FALSE || ItemAttribute[lpItem->m_Type].ItemKindA != 36)
		{
			continue;
		}

		ABILITY_CARD_SKILL_INFO * lpSkill = this->GetSkillByItem(lpItem->m_Type, lpObj->Class);

		if (lpSkill != NULL && (iSkill == -1 || lpSkill->iSkillIndex == iSkill) && lpSkill->iStaticOptionIndex == iIndex)
		{
			return lpSkill->iStaticOptionValue;
		}
	}

	return 0;
}

// viewport targets of the area filter inside CheckSkillRange(center, iRange, iShape, iDir) (iShape -1 = no range check), iHits
// hits each (hit count iHitCount, -1 = iHits), up to iMax targets (0 = no limit); bList sends 41:35 with the hit targets
void CAbilityCard::SkillShapeHits(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iShape, int iDir, int iHits, int iMax, bool bList, BYTE MSBFlag)
{
	LPOBJ lpObj = &gObj[aIndex];
	WORD wTargets[MAX_VIEWPORT];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (iShape != -1 && gObjUseSkill.CheckSkillRange(aCenterIndex, tObjNum, iRange, iShape, iDir) != 1)
		{
			continue;
		}

		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);
		wTargets[iCount] = tObjNum;
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, MSBFlag);

		if (++iCount >= iMax && iMax > 0)
		{
			break;
		}
	}

	if (bList == true)
	{
		gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	}

	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2040 Sword Blow of Saturation (dump 140289FA0): within distance (+ 1 / 2 with buffs 324 / 328, + the card's static option 2)
// of the target, shape 8 of 2 around the target in the caster's direction, 5 targets, 5 hits with 1002 else 4 (combo: the combo
// hits and effect 59), 41:35
void CAbilityCard::SkillSwordBlow(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][FusionSkill5th_SwordBlow] Index : %d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	int iDir = gObjUseSkill.GetSkillDirection(aIndex, aTargetIndex);
	float fDistance = (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (gObjCheckUsedBuffEffect(lpObj, 324) == TRUE)
	{
		fDistance += 1.0f;
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 328) == TRUE)
	{
		fDistance += 2.0f;
	}

	if ((float)gObjCalDistance(lpObj, &gObj[aTargetIndex]) > (float)this->GetCardStaticOption(lpObj, lpMagic->m_Skill, 2) + fDistance)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 5 : 4;
	WORD wTargets[MAX_VIEWPORT];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aTargetIndex, tObjNum, 2, 8, iDir) != 1)
		{
			continue;
		}

		wTargets[iCount] = tObjNum;
		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (bCombo != FALSE)
		{
			for (int i = 0; i < ((iHits == 5) ? 5 : 1); i++)
			{
				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, bCombo, 0, FALSE);
			}

			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, tObjNum, TRUE);
		}
		else
		{
			gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);
		}

		if (++iCount >= 5)
		{
			break;
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2043 Destruction of Gale (dump 14028A4F0): box of 3 around x, y within distance + 1009 of the caster, 4 targets sure then 1 of
// 2 up to 8, 5 hits with 1003 else 3 (combo: one combo hit and effect 59)
void CAbilityCard::SkillDestruction(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1003) > 0.0f) ? 5 : 3;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CalDistance(lpObj->X, lpObj->Y, x, y) > iRange ||
			gObj[tObjNum].X < x - 3 || gObj[tObjNum].X > x + 3 || gObj[tObjNum].Y < y - 3 || gObj[tObjNum].Y > y + 3)
		{
			continue;
		}

		gObj[tObjNum].lpAttackObj = lpObj;

		if ((++iCount > 4 && rand() % 2 == 0) || iCount > 8)
		{
			continue;
		}

		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);

		if (bCombo != FALSE)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, bCombo, 0, FALSE);
			GSProtocol.GCMagicAttackNumberSend(lpObj, 59, aIndex, TRUE);
		}
		else
		{
			gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 1);
		}
	}

	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2049 Chaos Blade of Saturation (dump 14028AC80) / 2051 Havok Spear of Wrath (14028B100): shape 6 of the distance (+ 3 / 2 / 1
// with the blood / spear buffs and the weapon) around the caster, 5 hits with 1002 else 4, 6 targets; with the buffs every 3rd
// use in a row one more hit (two with the 3rd buff), effect 2017 / 2020, and the buff 378 / 379 for 2 s on each target
void CAbilityCard::SkillBloodStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	bool bEnhanced = false;
	bool bSpear = lpMagic->m_Skill == 2051;
	CItem * Right = &lpObj->pInventory[0];
	CItem * Left = &lpObj->pInventory[1];

	if (bSpear == true)
	{
		if ((gObjCheckUsedBuffEffect(lpObj, 367) == TRUE || gObjCheckUsedBuffEffect(lpObj, 372) == TRUE || gObjCheckUsedBuffEffect(lpObj, 373) == TRUE) &&
			Right->IsItem() == TRUE && (ItemAttribute[Right->m_Type].ItemKindB == 12 || ItemAttribute[Right->m_Type].ItemKindB == 124))
		{
			bEnhanced = true;
			iRange += 1;
		}
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 365) == TRUE || gObjCheckUsedBuffEffect(lpObj, 368) == TRUE || gObjCheckUsedBuffEffect(lpObj, 369) == TRUE)
	{
		if (Right->IsItem() == TRUE && Right->GetDetailItemType() == 0)
		{
			bEnhanced = true;
			iRange += 3;
		}
	}
	else if (gObjCheckUsedBuffEffect(lpObj, 366) == TRUE || gObjCheckUsedBuffEffect(lpObj, 370) == TRUE || gObjCheckUsedBuffEffect(lpObj, 371) == TRUE)
	{
		if ((Right->IsItem() == TRUE && Right->GetDetailItemType() == 1) || (Left->IsItem() == TRUE && Left->GetDetailItemType() == 1))
		{
			bEnhanced = true;
			iRange += 2;
		}
	}

	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 5 : 4;
	int iFirst = -1;
	int iCount = 0;
	bool bCounted = false;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		if (bEnhanced == true && lpObj->Type == OBJ_USER)
		{
			if (bCounted == false)
			{
				if (lpObj->m_PlayerData->m_iLastUseSkill == lpMagic->m_Skill)
				{
					lpObj->m_PlayerData->m_iBloodSkillCount++;
				}
				else
				{
					lpObj->m_PlayerData->m_iBloodSkillCount = 1;
				}

				bCounted = true;
			}

			if (lpObj->m_PlayerData->m_iBloodSkillCount >= 3)
			{
				BYTE btHit = (lpObj->m_PlayerData->m_iBloodSkillCount > 3) ? 5 : 4;

				gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, btHit, FALSE);

				if (bSpear == true)
				{
					if (gObjCheckUsedBuffEffect(lpObj, 373) == TRUE && Right->IsItem() == TRUE &&
						(ItemAttribute[Right->m_Type].ItemKindB == 12 || ItemAttribute[Right->m_Type].ItemKindB == 124))
					{
						gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, btHit, FALSE);
					}
				}
				else if (gObjCheckUsedBuffEffect(lpObj, 369) == TRUE && Right->IsItem() == TRUE && Right->GetDetailItemType() == 0)
				{
					gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 0, 0, FALSE, btHit, FALSE);
				}

				GSProtocol.GCMagicAttackNumberSend(lpObj, bSpear ? 2020 : 2017, aTargetIndex, TRUE);
				lpObj->m_PlayerData->m_iBloodSkillCount = 0;
			}

			gObjAddBuffEffect(&gObj[tObjNum], bSpear ? 379 : 378, 0, 0, 0, 0, 2);
		}

		if (++iCount >= 6)
		{
			break;
		}
	}

	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2049 / 2068 (dump 14028CD80): C1 41:60 with the projectile; 2068 Lightning Storm of Gale x, y and 1009 + 5, 2049 the blood
// count - 1
void CAbilityCard::SkillProjectileSend(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE x, BYTE y)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_SKILL_PROJECTILE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetBE((LPBYTE)&pMsg, 0x41, 0x60, sizeof(pMsg));
	pMsg.SkillH = SET_NUMBERH(lpMagic->m_Skill);
	pMsg.SkillL = SET_NUMBERL(lpMagic->m_Skill);
	pMsg.NumberH = SET_NUMBERH(aIndex);
	pMsg.NumberL = SET_NUMBERL(aIndex);

	if (lpMagic->m_Skill == 2068)
	{
		pMsg.iX = x;
		pMsg.iY = y;
		pMsg.btRange = (BYTE)(int)(this->GetSkillEnhanceValue(lpObj, 2068, 1009) + 5.0f);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
	}
	else if (lpMagic->m_Skill == 2049 && lpObj->Type == OBJ_USER)
	{
		pMsg.btCount = (BYTE)(lpObj->m_PlayerData->m_iBloodSkillCount - 1);
	}

	if (lpObj->Type == OBJ_USER)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}

	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 2068 Lightning Storm of Gale by the multi-target attack (dump 14028D900): the whole packet, targets within 4 of x, y, 8 of
// them, 5 hits with 1002 else 4
void CAbilityCard::BeattackLightningStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE x, BYTE y)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 5 : 4;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CalDistance(x, y, gObj[tObjNum].X, gObj[tObjNum].Y) > 4)
		{
			continue;
		}

		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 1);

		if (++iCount >= 8)
		{
			break;
		}
	}

	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2060 Death Scythe of Fury (dump 14028BD40): buff 306 picks the attack: without it (adds it for 10 s) shape 6 of 1009 + 3 around
// the caster, with it shape 8 of 1009 + 3 in the caster's direction and the buff lasts 1 s more (14028BFC5, not removed);
// 6 hits with 1002 else 5, 1012 + 6 targets
void CAbilityCard::SkillDeathScythe(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + 3.0f);
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 6 : 5;
	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEATH_SCYTHE) == FALSE)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_DEATH_SCYTHE, 0, 0, 0, 0, 10);
		this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex, iRange, 6, 0, iHits, iMax, false, 0);
		return;
	}

	gObjChangeBuffValidTime(lpObj, BUFFTYPE_DEATH_SCYTHE, 1);

	int iDir = gObjUseSkill.GetSkillDirection(aIndex, aTargetIndex);

	if (btAngle != 0xFF)
	{
		iDir = gObjUseSkill.GetSkillDirectionFromAngle(btAngle);
	}

	this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex, iRange, 8, iDir, iHits, iMax, false, 0);
}

// 2063 Spirit Hook of Saturation (dump 14028C660): the line of the caster's direction (or the client angle) through the target,
// 1009 + 3 long, 6 hits with 1002 else 5
void CAbilityCard::SkillSpiritHook(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][EnhancedSpiritHook_4th] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iDir = gObjUseSkill.GetSkillDirection(aIndex, aTargetIndex);

	if (btAngle != 0xFF)
	{
		iDir = gObjUseSkill.GetSkillDirectionFromAngle(btAngle);
	}

	int iShape = -1;

	switch (iDir)
	{
		case 1: case 9: iShape = 0; break;
		case 2: case 8: iShape = 2; break;
		case 3: case 7: iShape = 1; break;
		case 4: case 6: iShape = 3; break;
	}

	this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aTargetIndex, (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + 3.0f), iShape, 0,
		(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 6 : 5, 0, false, 0);
}

// 2061 Dark Side of Saturation, delayed hit (message 61 of gObjStateAttackProc 140667C99, dump 14028C490): the target within the
// skill distance + 1009 (MLS_CalDistance), 3 hits (5 with the enhance 1003). The dump sends the magic packet on the hits after
// the first one (magicsend = i != 0) and passes no bCombo
void CAbilityCard::FusionMonkBarrageJustOneTarget(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][FusionMonkBarrageJustOneTarget] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];
	int iDistance = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (lpMagic->m_Skill == 2061)
	{
		iDistance = (int)(this->GetSkillEnhanceValue(lpObj, 2061, 1009) + (float)iDistance);
	}

	if (gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == false)
	{
		return;
	}

	if (g_MasterLevelSkillTreeSystem.MLS_CalDistance(lpObj->X, lpObj->Y, lpTargetObj->X, lpTargetObj->Y) > iDistance || lpMagic->m_Skill != 2061)
	{
		return;
	}

	int iHitCount = (this->GetSkillEnhanceValue(lpObj, 2061, 1003) > 0.0f) ? 5 :
		((this->GetSkillEnhanceValue(lpObj, 2061, 1002) > 0.0f) ? 4 : 3);	// local: 1002 of the 1.21.28.0 tree, one more hit

	for (int i = 0; i < iHitCount; i++)
	{
		gObjAttack(lpObj, lpTargetObj, lpMagic, i != 0, 1, 0, FALSE, i, 0, TRUE, iHitCount);
	}
}

// 2065 Oversting of Saturation, delayed hit (message 61 of gObjStateAttackProc 140667D6B, dump 14028CBD0): the target within
// 1009 + 6 (gObjCalDistance), 4 hits (6 with the enhance 1003), the magic packet on the first one
void CAbilityCard::FusionSkillBarrageJustOneTarget(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		g_Log.Add("[InvalidTargetIndex][FusionSkillBarrageJustOneTarget] Index :%d , AccountID : %s", aIndex, lpObj->AccountID);
		return;
	}

	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == false)
	{
		return;
	}

	int iDistance = 0;

	if (lpMagic->m_Skill == 2065)
	{
		iDistance = (int)(this->GetSkillEnhanceValue(lpObj, 2065, 1009) + 6.0f);
	}

	if (gObjCalDistance(lpObj, lpTargetObj) > iDistance || lpMagic->m_Skill != 2065)
	{
		return;
	}

	int iHitCount = (this->GetSkillEnhanceValue(lpObj, 2065, 1003) > 0.0f) ? 6 : 4;

	for (int i = 0; i < iHitCount; i++)
	{
		gObjAttack(lpObj, lpTargetObj, lpMagic, i == 0, 1, 0, bCombo, i, 0, TRUE, iHitCount);
	}
}

// 2071 Pierce Attack of Saturation (dump 14028DAD0): the target and up to min(1012 + 6, 7) in all within distance + 1009 + 1011
// of it, 3 hits (5 on a target with the debuff 315), 41:35
void CAbilityCard::SkillPierceAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	float fRange = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011) +
		(float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill);

	if (iMax > 7)
	{
		iMax = 7;
	}

	WORD wTargets[8];
	int iCount = 0;

	if (gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, aTargetIndex) == true)
	{
		wTargets[iCount++] = aTargetIndex;
	}

	for (int n = 0; n < MaxViewportMonster && iCount < iMax; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE || tObjNum == aTargetIndex ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			(float)gObjUseSkill.CalDistance(gObj[aTargetIndex].X, gObj[aTargetIndex].Y, gObj[tObjNum].X, gObj[tObjNum].Y) > fRange)
		{
			continue;
		}

		wTargets[iCount++] = tObjNum;
	}

	int iMore = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 1 : 0;	// local: 1002 of the 1.21.28.0 tree, one more hit

	for (int i = 0; i < iCount; i++)
	{
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[wTargets[i]], lpMagic, ((gObjCheckUsedBuffEffect(&gObj[wTargets[i]], BUFFTYPE_BAT_FLOCK) == TRUE) ? 5 : 3) + iMore, 1);

		if (i == 0)
		{
			this->ApplyExtraAbility(lpObj, wTargets[i], lpMagic);
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
}

// 2073 Bursting Flare of Gale (dump 14028DEF0): frustrum of 1.5 x (distance + 1011) towards the target, 4 hits; one more combo hit
// on the targets within 4 of the caster
void CAbilityCard::SkillBurstingFlare(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	gObjUseSkill.SkillFrustrumDegree(aIndex, (float)gObjUseSkill.GetAngle(lpObj->X, lpObj->Y, gObj[aTargetIndex].X, gObj[aTargetIndex].Y), 1.5f,
		this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1011) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);

	int iFirst = -1;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false)
		{
			continue;
		}

		if (SkillTestFrustrum(gObj[tObjNum].X, gObj[tObjNum].Y, aIndex) != FALSE)
		{
			SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);
			gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 4, 1);
		}

		if (gObjCalDistance(lpObj, &gObj[tObjNum]) <= 4)
		{
			gObjAttack(lpObj, &gObj[tObjNum], lpMagic, FALSE, 1, 0, TRUE, 1, FALSE, TRUE, 4);
		}
	}

	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2076 Ultimate Storm of Saturation (dump 14028E430): targets within 3 of the target, 1012 + 4 of them, 4 hits with 1002 else 3,
// 41:35
void CAbilityCard::SkillUltimateStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 4.0f);
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;
	WORD wTargets[MAX_VIEWPORT];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjCalDistance(&gObj[aTargetIndex], &gObj[tObjNum]) > 3)
		{
			continue;
		}

		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);
		wTargets[iCount] = tObjNum;
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		if (++iCount >= iMax)
		{
			break;
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2080 Spear Storm of Saturation (dump 14028E160): shape 6 of the distance around the caster, 1012 + 6 targets, 4 hits with 1002
// else 3, a 41:35 per target
void CAbilityCard::SkillSpearStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iRange = MagicDamageC.GetSkillDistance(lpMagic->m_Skill);
	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aIndex, tObjNum, iRange, 6, 0) != 1)
		{
			continue;
		}

		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		WORD wTarget = tObjNum;

		gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, &wTarget, 1);

		if (++iCount >= iMax)
		{
			break;
		}
	}

	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2089 Wild Breath of Gale (dump 14028D680): targets within distance + 1009 of the caster, 1012 + 6 of them, 5 hits with 1002
// else 4, 200 ms later (attack proc 64)
void CAbilityCard::SkillWildBreath(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false || lpMagic == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iRange = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + (float)MagicDamageC.GetSkillDistance(lpMagic->m_Skill));
	bool bMore = this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f;
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (ObjectMaxRange(tObjNum) == false || gObj[tObjNum].Live == FALSE ||
			gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false || gObjCalDistance(lpObj, &gObj[tObjNum]) > iRange)
		{
			continue;
		}

		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);

		for (int i = 0; i < (bMore ? 5 : 4); i++)
		{
			gObjAddAttackProcMsgSendDelay(lpObj, 64, tObjNum, 200, lpMagic->m_Skill, 0, i, bMore ? 4 : 3);
		}

		if (++iCount >= iMax)
		{
			break;
		}
	}

	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);
}

// 2103 Rune Phrase of Saturation (dump 14028D250): as Rune Phrase with 1012 + 6 targets, 4 hits with 1002 else 3
void CAbilityCard::SkillRunePhrase(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iMax = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1012) + 6.0f);
	int iHits = (this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1002) > 0.0f) ? 4 : 3;

	if (lpObj->Type == OBJ_USER)
	{
		if (lpObj->m_PlayerData->m_iLastUseSkill == lpMagic->m_Skill)
		{
			lpObj->m_PlayerData->m_iRunePhraseCount++;
		}
		else
		{
			lpObj->m_PlayerData->m_iRunePhraseCount = 1;
		}
	}

	WORD wTargets[MAX_VIEWPORT];
	int iFirst = -1;
	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aIndex, tObjNum, 7, 6, 0) != 1)
		{
			continue;
		}

		SkillTree5thTrackTarget(tObjNum, aTargetIndex, iFirst);
		wTargets[iCount] = tObjNum;
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, iHits, 0);

		if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iRunePhraseCount >= 3 && rand() % 100 < 30)
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, 2104, tObjNum, TRUE);
			gObjAddBuffEffect(&gObj[tObjNum], 446, 23, 30, 0, 0, 60);
		}

		if (++iCount >= iMax)
		{
			break;
		}
	}

	gObjUseSkill.GCSkillTargetListSend(lpObj, lpMagic->m_Skill, wTargets, iCount);
	this->ApplyExtraAbility(lpObj, iFirst, lpMagic);

	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_iRunePhraseCount >= 3)
	{
		lpObj->m_PlayerData->m_iRunePhraseCount = 0;
	}
}

// 2109 Sacred Impact of Gale (dump 14028EB00): crusader weapon, the target within distance + 1009 + 1 of the caster,
// CheckSkillRange(target, 7, shape 1009 + 6) around it, 6 targets, 2 hits; C1 41:35 of 50 bytes with the picked target first
void CAbilityCard::SkillSacredImpact(int aIndex, CMagicInf * lpMagic, int aTargetIndex)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[aTargetIndex];

	if (gObjUseSkill.IsCrusaderWeapon(lpObj) == false)
	{
		return;
	}

	int iShape = (int)(this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009) + 6.0f);

	if (gObjUseSkill.CheckSkillTargetPosition(lpObj, lpMagic->m_Skill, lpTargetObj->X, lpTargetObj->Y, (int)this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, 1009)) == false)
	{
		return;
	}

	PMSG_SKILL_TARGET_HIT_LIST pMsg;
	WORD wCount = 1;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetBE((LPBYTE)&pMsg, 0x41, 0x35, sizeof(pMsg));
	pMsg.wSkill = lpMagic->m_Skill;
	pMsg.wIndex = aIndex;
	pMsg.wTarget[0] = aTargetIndex;

	int iCount = 0;

	for (int n = 0; n < MaxViewportMonster; n++)
	{
		if (lpObj->VpPlayer2[n].state == 0)
		{
			continue;
		}

		int tObjNum = lpObj->VpPlayer2[n].number;

		if (tObjNum < 0 || gObj[tObjNum].Live == FALSE || gObjUseSkill.IsAreaSkillTarget(lpObj, lpMagic->m_Skill, aTargetIndex, tObjNum) == false ||
			gObjUseSkill.CheckSkillRange(aTargetIndex, tObjNum, 7, iShape, 0) != 1)
		{
			continue;
		}

		pMsg.wTarget[wCount] = tObjNum;
		pMsg.wHit[wCount] = 1;
		wCount++;
		gObjUseSkill.SkillMultiHit(lpObj, &gObj[tObjNum], lpMagic, 2, 0);

		if (++iCount >= 6)
		{
			break;
		}
	}

	pMsg.wCount = wCount;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, sizeof(pMsg));
	this->ApplyExtraAbility(lpObj, aTargetIndex, lpMagic);
}

// dump 140289800 (UseSkill, after the 4th tree): the 5th tree skills
bool CAbilityCard::RunningSkill(int aIndex, int aTargetIndex, CMagicInf * lpMagic, BOOL bCombo, BYTE x, BYTE y, BYTE TargetPos, BYTE dir)
{
	if (ObjectMaxRange(aIndex) == false || lpMagic == NULL || this->IsTreeSkill(lpMagic->m_Skill) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	#define E5(e) this->GetSkillEnhanceValue(lpObj, lpMagic->m_Skill, e)
	#define DIST MagicDamageC.GetSkillDistance(lpMagic->m_Skill)

	switch (lpMagic->m_Skill)
	{
		case 2037:	// Meteor Storm of Gale (dump 140289D30): shape 6 of 6 around the caster, 4 hits with 1002 else 3, 1012 + 8 targets
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex, 6, 6, 0, (E5(1002) > 0.0f) ? 4 : 3, (int)(E5(1012) + 8.0f), false, 0);
			return true;
		case 2040: this->SkillSwordBlow(aIndex, lpMagic, aTargetIndex, bCombo); return true;
		case 2043: this->SkillDestruction(aIndex, lpMagic, x, y, aTargetIndex, bCombo); return true;
		case 2044:	// Raining Arrow of Saturation (dump 14028A960): shape 6 of 6 around the caster, 6 hits with 1003 else 4, 8 targets, 41:35
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex, 6, 6, 0, (E5(1003) > 0.0f) ? 6 : 4, 8, true, 0);
			return true;
		case 2047:	// Holy Bolt of Gale (dump 14028A7F0): the target, 5 hits with 1002 else 4
			if (ObjectMaxRange(aTargetIndex) == true)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
				gObjUseSkill.SkillMultiHit(lpObj, &gObj[aTargetIndex], lpMagic, (E5(1002) > 0.0f) ? 5 : 4, 0);
				this->ApplyExtraAbility(lpObj, aTargetIndex, lpMagic);
			}
			return true;
		case 2049:	// the dump falls through to 2068
			this->SkillBloodStorm(aIndex, lpMagic, aTargetIndex);
			this->SkillProjectileSend(aIndex, lpMagic, aTargetIndex, x, y);
			return true;
		case 2068: this->SkillProjectileSend(aIndex, lpMagic, aTargetIndex, x, y); return true;
		case 2051: this->SkillBloodStorm(aIndex, lpMagic, aTargetIndex); return true;
		case 2054:	// Wind Soul of Saturation (dump 14028B530): shape 6 of 1009 + 2 around the target, 6 hits with 1002 else 5, 9 targets
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aTargetIndex, (int)(E5(1009) + 2.0f), 6, 0, (E5(1002) > 0.0f) ? 6 : 5, 9, false, 0);
			return true;
		case 2058:	// Fire Beast of Saturation (dump 14028BB10): shape 6 of 1009 + 1 around the target, 5 hits with 1002 else 4, 5 targets
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aTargetIndex, (int)(E5(1009) + 1.0f), 6, 0, (E5(1002) > 0.0f) ? 5 : 4, 5, false, 0);
			return true;
		case 2060: this->SkillDeathScythe(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 2061: gObjUseSkill.SkillDarkSide(aIndex, aTargetIndex, lpMagic); return true;	// dump 14028C2A0
		case 2063: this->SkillSpiritHook(aIndex, lpMagic, aTargetIndex, dir); return true;
		case 2065: gObjUseSkill.SkillOversting(aIndex, lpMagic, aTargetIndex); return true;	// dump 14028C9C0
		case 2071: this->SkillPierceAttack(aIndex, lpMagic, aTargetIndex); return true;
		case 2073: this->SkillBurstingFlare(aIndex, lpMagic, aTargetIndex); return true;
		case 2076: this->SkillUltimateStorm(aIndex, lpMagic, aTargetIndex); return true;
		case 2080: this->SkillSpearStorm(aIndex, lpMagic, aTargetIndex); return true;
		case 2082:	// Blade Storm of Saturation (dump 14028E7B0): shape 6 of the distance + 2 around the caster, 6 hits with 1003 else 4, 8
			// targets, 41:35
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex, DIST + 2, 6, 0, (E5(1003) > 0.0f) ? 6 : 4, 8, true, 0);
			return true;
		case 2089: this->SkillWildBreath(aIndex, lpMagic, aTargetIndex); return true;
		case 2094:	// Fiery Countless Weapon (dump 14028CEC0): shape 6 of distance + 1009 around the caster, 1012 + 8 targets, 5 hits with
			// 1002 else 4, 41:35
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex, (int)(E5(1009) + (float)DIST), 6, 0, (E5(1002) > 0.0f) ? 5 : 4, (int)(E5(1012) + 8.0f), true, 0);
			return true;
		case 2096:	// Spirit Blast of Anger (dump 14028B750): shape 6 of 1009 + 6 around the caster, 4 hits with 1002 else 3, 1012 + 8
			// targets, 41:35
			GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aTargetIndex, TRUE);
			this->SkillShapeHits(aIndex, lpMagic, aTargetIndex, aIndex, (int)(E5(1009) + 6.0f), 6, 0, (E5(1002) > 0.0f) ? 4 : 3, (int)(E5(1012) + 8.0f), true, 0);
			return true;
		case 2103: this->SkillRunePhrase(aIndex, lpMagic, aTargetIndex); return true;
		case 2109: this->SkillSacredImpact(aIndex, lpMagic, aTargetIndex); return true;
	}

	#undef E5
	#undef DIST

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_140289120: the card (item code + option + add option) is in AbilityCardBook.xml and the item has
// that ItemKindB; empty entries are skipped and the class is not checked (used by the GM /make command)
bool CAbilityCard::IsBookCard(LPBYTE lpSocketOption, int iKindB, int iItemCode)
{
	if (lpSocketOption == NULL || iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return false;
	}

	if (ItemAttribute[iItemCode].ItemKindB != iKindB)
	{
		return false;
	}

	for (std::vector<ABILITY_CARD_BOOK>::iterator It = this->m_vtBook.begin(); It != this->m_vtBook.end(); It++)
	{
		if (It->iItemCode == iItemCode && It->btOption == lpSocketOption[0] && It->btAddOption == lpSocketOption[1])
		{
			return true;
		}
	}

	return false;
}
