//////////////////////////////////////////////////////////////////////
// Bot.cpp
// Connection, packets and the basic moves of a bot. What it does with them is in Actions.cpp.
#include "stdafx.h"
#include <deque>
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "KeyGenerater.h"
#include "TNotice.h"
#include "Bot.h"

BOT_CONFIG g_Config;
std::vector<CBot*> g_Bots;
LPVOID g_lpMainFiber = NULL;

static const char* g_szClass[16] = { "DW", "DK", "ELF", "MG", "DL", "SU", "RF", "GL", "RW", "SL", "GC", "LW", "LM", "IK", "AL", "CR" };

// ProtocolParse.cpp of the client: key A ^ key B
static const BYTE g_btHandshakeKey[32] =
{
	0x7C, 0x3D, 0xAE, 0x1F, 0x60, 0xB1, 0xE2, 0x53, 0x94, 0xC5, 0x06, 0xD7, 0x48, 0xF9, 0x2A, 0x6B,
	0xBC, 0x0D, 0x5E, 0x8F, 0xE0, 0x31, 0x72, 0xA3, 0x14, 0xD5, 0x66, 0xF7, 0x28, 0x89, 0x4A, 0xCB,
};

// GameProtocol::SignHWID of the client
static const BYTE g_btSignKey[32] =
{
	0xA3, 0x7F, 0x14, 0xC8, 0x56, 0x2B, 0xE9, 0x01, 0xD4, 0x8A, 0x3C, 0x67, 0xF0, 0x19, 0x5E, 0x2D,
	0xB8, 0x4F, 0x93, 0x16, 0x7A, 0xE5, 0x28, 0xC1, 0x60, 0xD3, 0x4B, 0x9E, 0x82, 0xF7, 0x31, 0x6C,
};

static const int g_iAttackKeyStep[10][4] =	// user.cpp g_AttackKeyStep
{
	{ 321, 37531879, 8734, 32 }, { 873, 64374332, 3546, 87 }, { 537, 24798765, 5798, 32 }, { 654, 32498765, 3573, 73 },
	{ 546, 98465432, 6459, 12 }, { 987, 24654876, 5616, 54 }, { 357, 34599876, 8764, 98 }, { 665, 78641332, 6547, 54 },
	{ 813, 85132165, 8421, 98 }, { 454, 57684216, 6875, 45 },
};

#pragma pack(push, 1)
struct BOT_HANDSHAKE { PBMSG_HEAD h; BYTE Platform; BYTE Hmac[32]; char Version[5]; };
struct BOT_CHAT { PBMSG_HEAD h; char Name[10]; char Text[62]; };
#pragma pack(pop)

static int Number(const BYTE* p) { return (p[0] & 0x7F) << 8 | p[1]; }
static int Big32(const BYTE* p) { return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static std::string Text(const BYTE* p, int iMax) { std::string s((const char*)p, iMax); return s.c_str(); }

static void Bux(char* p, int iSize)
{
	static const BYTE btCode[3] = { 0xFC, 0xCF, 0xAB };

	for (int i = 0; i < iSize; i++)
	{
		p[i] ^= btCode[i % 3];
	}
}

int ItemType(const BYTE* p)	// ItemByteConvert
{
	return p[0] | (p[3] & 0x80) << 1 | (p[5] & 0xF0) << 5 | (p[5] & 1) << 13;
}

static bool HasSubCode(BYTE btHead)
{
	switch (btHead)
	{
		case 0x41: case 0x90: case 0xFA: case 0x8E: case 0xF6: case 0x26: case 0xAA: case 0xD0: case 0xD2: case 0xEC: case 0xC5: case 0xC3:
		case 0xBF: case 0xAE: case 0xEF: case 0xED: case 0x7C: case 0x95: case 0x10: case 0x3A: case 0x34: case 0x4E: case 0x4F: case 0x71: case 0xF8: case 0xE8: case 0x70:
		case 0x7E: case 0xD1: case 0xDB: case 0xDD: case 0x77: case 0xB1: case 0xAF: case 0x55: case 0xA5: case 0xDA:
			return true;
	}

	return false;
}

CBot::CBot(int iNumber, int iClass)
{
	char szText[64];
	this->m_iNumber = iNumber;
	this->m_iWantedClass = iClass;
	sprintf_s(szText, "bottest%02d", iNumber);
	this->m_strAccount = szText;
	sprintf_s(szText, "Bot%s%02d", g_szClass[iClass & 15], iNumber);
	this->m_strName = szText;
	sprintf_s(szText, "127.0.10.%d", iNumber);
	this->m_strOwnIP = szText;

	std::mt19937 Machine(7919 * iNumber);
	memset(this->m_szHWID, 0, sizeof(this->m_szHWID));

	for (int i = 0; i < 8; i++)
	{
		sprintf(&this->m_szHWID[i * 5], (i < 7) ? "%04X-" : "%04X", (int)(Machine() & 0xFFFF));
	}

	this->m_Phase = BOT_PHASE_OFF;
	this->m_iIndex = this->m_iMap = this->m_iX = this->m_iY = this->m_iLevel = this->m_iPoints = 0;
	this->m_iLife = this->m_iMaxLife = this->m_iMana = this->m_iMoney = this->m_iPkLevel = 0;
	this->m_iActiveSkin = 65535;
	memset(this->m_iStats, 0, sizeof(this->m_iStats));
	memset(this->m_i64Coin, 0, sizeof(this->m_i64Coin));
	this->m_i64Exp = 0;
	this->m_bDead = this->m_bBusy = this->m_bHold = this->m_bHolding = this->m_bHunting = false;
	this->m_iLabStep = 0;
	this->m_iKills = this->m_iDeaths = this->m_iDisconnects = 0;
	this->m_iPartyFrom = this->m_iLastAttacker = this->m_iDuelFrom = -1;
	this->m_bReacting = false;
	this->m_bAcceptParty = this->m_bAcceptTrade = true;
	this->m_dwWake = this->m_dwNextLive = this->m_dwNextAttack = this->m_dwLastSend = 0;
	this->m_bMoving = this->m_bServerMove = this->m_bLoginSent = false;
	this->m_iPositionSets = 0;
	this->m_iWatch = -1;
	this->m_bLoading = false;
	this->m_dwLoaded = 0;
	this->m_iGearLevel = -100;
	this->m_iWalkX = this->m_iWalkY = 0;
	this->m_dwNextPotion = 0;
	this->m_iPotionRefused = 0;
	this->m_dwAttackKey = this->m_dwMapKey = 0;
	this->m_iPort = g_Config.iPort;
	memset(this->m_iCount, 0, sizeof(this->m_iCount));
	memset(this->m_btSession, 0, sizeof(this->m_btSession));
	CreateDirectoryA((g_Report.m_strFolder + "\\bot").c_str(), NULL);
	this->m_lpLog = _fsopen((g_Report.m_strFolder + "\\bot\\" + this->m_strName + ".log").c_str(), "wb", _SH_DENYWR);
	this->m_lpFiber = CreateFiber(512 * 1024, &CBot::FiberMain, this);
}

CBot::~CBot()
{
	DeleteFiber(this->m_lpFiber);
	fclose(this->m_lpLog);
}

void WINAPI CBot::FiberMain(void* lpParam)
{
	((CBot*)lpParam)->Play();
	SwitchToFiber(g_lpMainFiber);
}

void CBot::Log(const char* lpszFormat, ...)
{
	char szText[600];
	va_list pArg;
	va_start(pArg, lpszFormat);
	_vsnprintf_s(szText, _TRUNCATE, lpszFormat, pArg);
	va_end(pArg);

	std::string strLine = TimeText() + " " + szText;
	fprintf(this->m_lpLog, "%s\n", strLine.c_str());
	fflush(this->m_lpLog);
	this->m_Recent.push_back(strLine);

	if (this->m_Recent.size() > 30)
	{
		this->m_Recent.pop_front();
	}
}

std::string CBot::Recent() const
{
	std::string strText;

	for (const std::string& strLine : this->m_Recent)
	{
		strText += strLine + "\n";
	}

	return strText;
}

void CBot::Say(const std::string& strText)
{
	this->Log("# %s", strText.c_str());
	g_Report.Event(this->m_strName, strText);
}

bool CBot::Check(const std::string& strFeature, bool bOk, const std::string& strText)
{
	this->Log("%s %s: %s", bOk ? "[ĐÚNG]" : "[LỖI]", strFeature.c_str(), strText.c_str());
	g_Report.Check(strFeature, bOk, this->m_strName, strText, bOk ? "" : this->Recent());
	return bOk;
}

std::string CBot::StatusRow() const
{
	char szText[700];
	sprintf_s(szText, "<tr><td>%s<td>%s<td class=n>%d<td class=n>%d<td>%s (%d,%d)<td class=n>%d<td class=n>%d<td class=n>%d</tr>", this->m_strName.c_str(),
		this->IsPlaying() ? this->m_strDoing.c_str() : "chưa vào game", this->m_iLevel, this->m_iMoney, g_World.MapName(this->m_iMap).c_str(), this->m_iX,
		this->m_iY, this->m_iKills, this->m_iDeaths, this->m_iDisconnects);
	return szText;
}

bool CBot::SendRaw(BYTE* lpMsg, int iSize, bool bEncrypt)
{
	int iHead = (lpMsg[0] == 0xC2) ? 3 : 2;

	if (lpMsg[iHead] != C2S_LIVE_CLIENT && lpMsg[iHead] != C2S_ATTACK && lpMsg[iHead] != C2S_MOVE && lpMsg[iHead] != C2S_MAGIC_ATTACK)
	{
		this->Log("> %02X %02X (%d)", lpMsg[iHead], (iSize > iHead + 1) ? lpMsg[iHead + 1] : 0, iSize);
		this->m_dwLastSend = (lpMsg[iHead] != C2S_CHAT) ? GetTickCount() : this->m_dwLastSend;
	}

	return this->m_Con.Send(lpMsg, iSize, bEncrypt);
}

// ---------------------------------------------------------------- main loop side

bool CBot::OpenConnection()
{
	this->m_View.clear();
	this->m_Ground.clear();
	this->m_Box.clear();
	this->m_Case.clear();
	this->m_bLoginSent = false;
	this->m_bLoading = false;
	this->m_Phase = BOT_PHASE_HANDSHAKE;

	if (this->m_Con.Open(g_Config.strServer.c_str(), this->m_iPort, this->m_strOwnIP.c_str()) == false)
	{
		this->m_Phase = BOT_PHASE_OFF;
		return false;
	}

	return true;
}

void CBot::Tick()
{
	if (this->m_Con.IsOpen())
	{
		bool bOpen = this->m_Con.Receive();
		std::vector<BYTE> vtPacket;

		while (this->m_Con.NextPacket(vtPacket))
		{
			this->OnPacket(&vtPacket[0], (int)vtPacket.size());
		}

		if (this->m_Con.IsOpen() && this->m_Phase == BOT_PHASE_PLAYING && (int)(GetTickCount() - this->m_dwNextLive) >= 0)
		{
			PMSG_CLIENTTIME Live{};
			DWORD dwCrc = 0;

			for (int i = 0; i < 40; i++)	// protocol.cpp GetHWIDCrc
			{
				dwCrc ^= (DWORD)(BYTE)this->m_szHWID[i] << 8;

				for (int n = 0; n < 8; n++)
				{
					dwCrc = ((dwCrc & 0x8000) != 0) ? ((dwCrc << 1) ^ 0x10213465) : (dwCrc << 1);
				}
			}

			strcpy_s(Live.Version, "22.1.1.0 T4");
			Live.dwHWIDCrc = dwCrc;
			this->Send(Live, C2S_LIVE_CLIENT, true);
			this->m_dwNextLive = GetTickCount() + 20000;
		}
	}

	if (this->m_bLoading && this->m_Con.IsOpen() && (int)(GetTickCount() - this->m_dwLoaded) >= 0)
	{
		BYTE btLoaded[4] = { 0xC1, 4, C2S_CHARACTER, C2S_CHARACTER_MOVE_DATA_LOADING_OK };
		this->m_bLoading = false;
		this->SendRaw(btLoaded, 4, false);
	}

	if ((int)(GetTickCount() - this->m_dwWake) >= 0)
	{
		SwitchToFiber(this->m_lpFiber);
	}
}

void CBot::SetMap(int iMap, int x, int y)
{
	if (iMap != this->m_iMap)
	{
		this->Log("map %s (%d,%d)", g_World.MapName(iMap).c_str(), x, y);
	}

	if (iMap >= 200 && g_World.m_Tiles.count(iMap) == 0)	// a map of the instance server: the quest areas are copies of the map 121
	{
		bool bQuest = (iMap >= 6000 && iMap < 7000) || (iMap >= 11000 && iMap < 12000);
		std::vector<BYTE> vtOpen(65536, 0);
		g_World.m_Tiles[iMap] = (bQuest && g_World.m_Tiles.count(121)) ? g_World.m_Tiles[121] : vtOpen;
	}

	this->m_iMap = iMap;
	this->m_iX = x;
	this->m_iY = y;
	this->m_bMoving = false;
	this->m_iPositionSets++;
	this->m_View.clear();
	this->m_Ground.clear();

	this->m_bLoading = true;	// sent at once it could overtake the server, which marks the move after the packet (gObjTeleport)
	this->m_dwLoaded = GetTickCount() + 400;
}

void CBot::SendHandshake(const BYTE* lpNonce)
{
	BOT_HANDSHAKE Msg{};
	CryptoPP::HMAC<CryptoPP::SHA256>(g_btHandshakeKey, sizeof(g_btHandshakeKey)).CalculateDigest(Msg.Hmac, lpNonce, 32);
	memcpy(Msg.Version, g_Config.strVersion.c_str(), 5);
	this->Send(Msg, C2S_PLATFORM_HANDSHAKE);
	this->m_Phase = BOT_PHASE_LOGIN;
}

void CBot::SendLogin()
{
	PMSG_IDPASS Msg{};
	BYTE btData[56];
	BYTE btDigest[32];

	strncpy(Msg.Id, this->m_strAccount.c_str(), 10);
	strncpy(Msg.Pass, g_Config.strPassword.c_str(), 20);
	Bux(Msg.Id, 10);
	Bux(Msg.Pass, 20);
	memcpy(Msg.HWID, this->m_szHWID, 40);
	memcpy(btData, this->m_szHWID, 40);
	memcpy(btData + 40, this->m_btSession, 16);
	CryptoPP::HMAC<CryptoPP::SHA256>(g_btSignKey, sizeof(g_btSignKey)).CalculateDigest(btDigest, btData, sizeof(btData));
	memcpy(Msg.btHwidSignature, btDigest, 4);
	Bux(Msg.HWID, 40);
	Msg.TickCount = GetTickCount();
	memcpy(Msg.CliVersion, g_Config.strVersion.c_str(), 5);
	memcpy(Msg.CliSerial, g_Config.strSerial.c_str(), 16);
	this->SendSub(Msg, C2S_ACCOUNT, C2S_ACCOUNT_LOGIN, true);
	this->m_bLoginSent = true;
}

void CBot::SendMapServerAuth()
{
	PMSG_REQ_MAPSERVERAUTH Msg{};
	strncpy(Msg.szAccountID, this->m_strAccount.c_str(), 10);
	strncpy(Msg.szCharName, this->m_strName.c_str(), 10);
	Bux(Msg.szAccountID, 10);	// CGReqMapSvrAuth converts the account back, the name goes as it is
	memcpy(&Msg.iJoinAuthCode1, this->m_btAuth, 16);
	Msg.iTickCount = GetTickCount();
	memcpy(Msg.btCliVersion, g_Config.strVersion.c_str(), 5);
	memcpy(Msg.btCliSerial, g_Config.strSerial.c_str(), 16);
	this->SendSub(Msg, C2S_MAPSERVER_AUTH, 0x01, true);
	this->m_bLoginSent = true;
}

void CBot::OnPacket(BYTE* p, int iSize)
{
	bool bWord = p[0] == 0xC2;
	BYTE btHead = bWord ? p[3] : p[2];
	BYTE btSub = (iSize > (bWord ? 4 : 3)) ? (bWord ? p[4] : p[3]) : 0;
	int iKey = btHead << 8 | (HasSubCode(btHead) ? btSub : 0);

	switch (btHead)
	{
		case S2C_PLATFORM_HANDSHAKE:
			this->SendHandshake(p + 3);
			break;

		case S2C_CUSTOM_FA:
			if (btSub == 0x01 && this->m_Phase == BOT_PHASE_LOGIN)
			{
				memcpy(this->m_btSession, p + 4, 16);
			}
			else if (btSub == 0x5A)	// PathSystem.cpp gObjPathSend: a monster walks
			{
				VIEW_OBJECT* lpObject = this->Find(Number(p + 4));

				if (lpObject != NULL)
				{
					lpObject->x = p[6];
					lpObject->y = p[7];

					for (int i = 0; i < p[8] - 1 && 9 + i / 2 < iSize; i++)
					{
						int iDir = (i % 2 == 0) ? p[9 + i / 2] >> 4 : p[9 + i / 2] & 15;
						lpObject->x += g_iDirX[iDir & 7];
						lpObject->y += g_iDirY[iDir & 7];
					}
				}
			}
			else if (btSub == 0x31 && bWord && iSize >= 16)	// LuaPlugin.h PMSG_ANS_LUA_WINDOW_USE
			{
				int iAction = *(int*)(p + 7);
				this->m_LuaUse[iAction].assign(p, p + iSize);

				if (*(WORD*)(p + 5) == 20 && iAction == 1)	// SkinShop.lua sendState
				{
					BYTE* e = p + 17;

					for (int i = 0; i < p[16] && i < 4 && e + 5 <= p + iSize; i++, e += 5)
					{
						this->m_i64Coin[e[0] & 3] = *(DWORD*)(e + 1);
					}

					if (e + 3 <= p + iSize)
					{
						this->m_iActiveSkin = *(WORD*)e;
						this->m_Skins.clear();

						for (int i = 0; i < e[2] && e + 3 + i * 7 + 7 <= p + iSize; i++)
						{
							this->m_Skins[*(WORD*)(e + 3 + i * 7)] = e[3 + i * 7 + 2];
						}
					}
				}

				this->m_LuaCount[iAction]++;
			}
			else if (btSub == 0xA5)
			{
				this->Log("server sends FA:A5: the client must close and not reconnect");
			}
			break;

		case S2C_ACCOUNT:	// 0x90
			if (btSub == 0x02 && iSize >= 21 && this->m_bLoginSent == false)
			{
				DWORD dwKey;
				memcpy(&dwKey, p + 7, 4);
				this->m_Con.SetJoinKey(dwKey);
				this->m_iIndex = p[6] << 8 | p[11];

				if (this->m_bServerMove)
				{
					this->SendMapServerAuth();
				}
				else
				{
					this->SendLogin();
				}
			}
			else if (btSub == S2C_ACCOUNT_LOGIN_RESULT)
			{
				this->Log("login result %d", p[4]);
			}
			break;

		case S2C_CHARACTER:	// 0x41
			switch (btSub)
			{
				case S2C_CHARACTER_MAP_JOIN:
				{
					PMSG_CHARMAPJOINRESULT* lpMsg = (PMSG_CHARMAPJOINRESULT*)p;
					this->m_iLevel = lpMsg->Level;
					this->m_iPoints = lpMsg->LevelUpPoint32;
					this->m_iLife = lpMsg->IGCLife;
					this->m_iMaxLife = lpMsg->IGCMaxLife;
					this->m_iMana = lpMsg->IGCMana;
					this->m_iMoney = lpMsg->Money;
					this->m_iPkLevel = lpMsg->PkLevel;
					this->m_iStats[0] = lpMsg->Str;
					this->m_iStats[1] = lpMsg->Dex;
					this->m_iStats[2] = lpMsg->Vit;
					this->m_iStats[3] = lpMsg->Energy;
					this->m_iStats[4] = lpMsg->Leadership;
					this->m_iBagPages = lpMsg->InvExpansion;
					this->m_i64Exp = lpMsg->Exp;
					this->m_dwAttackKey = lpMsg->AttackKey;
					this->m_bDead = false;
					this->m_Party.clear();
					this->m_Phase = BOT_PHASE_PLAYING;
					this->m_dwNextLive = GetTickCount() + 3000;
					this->m_bServerMove = false;
					this->Log("in the game: level %d zen %d life %d/%d points %d", this->m_iLevel, this->m_iMoney, this->m_iLife, this->m_iMaxLife, this->m_iPoints);
					this->SetMap(lpMsg->MapNumber, lpMsg->MapX, lpMsg->MapY);
					break;
				}

				case S2C_CHARACTER_REGEN:
				{
					PMSG_CHARREGEN* lpMsg = (PMSG_CHARREGEN*)p;
					this->m_iLife = lpMsg->IGCLife;
					this->m_iMana = lpMsg->IGCMana;
					this->m_iMoney = lpMsg->Money;
					this->m_bDead = false;
					this->Log("respawn life %d", this->m_iLife);
					this->SetMap(lpMsg->MapNumber, lpMsg->MapX, lpMsg->MapY);
					break;
				}

				case S2C_CHARACTER_INVENTORY_LIST:
					this->m_Bag.clear();

					for (int i = 0; i < p[5] && 6 + i * 16 + 16 <= iSize; i++)
					{
						BYTE* e = p + 6 + i * 16;
						BAG_ITEM& Item = this->m_Bag[e[0]];
						Item.iType = ItemType(e + 1);
						Item.iLevel = (e[2] >> 3) & 15;
						Item.iDurability = e[3];
						memcpy(Item.btInfo, e + 1, MAX_ITEM_INFO);
					}
					break;

				case S2C_CHARACTER_INVENTORY_ITEM_ONE:
				{
					BAG_ITEM& Item = this->m_Bag[p[5]];	// protocol.cpp PMSG_INVENTORYITEMMODIFY
					Item.iType = ItemType(p + 7);
					Item.iLevel = (p[8] >> 3) & 15;
					Item.iDurability = p[9];
					memcpy(Item.btInfo, p + 7, MAX_ITEM_INFO);
					break;
				}

				case S2C_CHARACTER_LEVEL_UP:
				{
					this->m_iLevel = *(WORD*)(p + 4);	// protocol.cpp PMSG_LEVELUP
					this->m_iMaxLife = *(int*)(p + 0x18);
					this->m_i64Exp = *(UINT64*)(p + 0x28);
					this->m_iPoints = *(int*)(p + 0x38);
					break;
				}

				case 0x23:	// master level, points (MasterSkillSystem.h PMSG_MASTER_INFO_SEND)
					this->m_iMasterLevel = *(WORD*)(p + 4);
					this->m_iMasterPoint = *(WORD*)(p + 22);
					break;

				case S2C_CHARACTER_MASTER_LEVEL_UP:
					this->m_iMasterLevel = *(WORD*)(p + 4);
					this->m_iMasterPoint = *(WORD*)(p + 8);
					break;

				case S2C_CHARACTER_MASTER_SKILL:
					this->m_iMasterPoint = *(WORD*)(p + 6);
					break;

				case S2C_CHARACTER_PK_LEVEL:
					if (Number(p + 4) == this->m_iIndex)
					{
						this->m_iPkLevel = p[6];
					}
					break;

				case S2C_CHARACTER_MAGIC_LIST:
					if (bWord && iSize >= 11 && p[5] >= 0xFE)	// one skill comes (FE) or goes (FF)
					{
						int iSkill = *(WORD*)(p + 8);
						this->m_Skills.erase(std::remove(this->m_Skills.begin(), this->m_Skills.end(), iSkill), this->m_Skills.end());

						if (p[5] == 0xFE)
						{
							this->m_Skills.push_back(iSkill);
						}
					}
					else if (bWord && iSize >= 7)
					{
						this->m_Skills.clear();

						for (int i = 0; i < p[5] && 7 + i * 4 + 4 <= iSize; i++)
						{
							this->m_Skills.push_back(*(WORD*)(p + 7 + i * 4 + 1));
						}
					}
					break;
			}
			break;

		case 0x12: case 0x13: case 0x14: case 0x1F: case 0x20: case 0x21: case 0x45:
			this->OnView(btHead, p, iSize);
			break;

		case S2C_MOVE:
		case S2C_POSITION_SET:
		{
			int iIndex = Number(p + 3);

			if (iIndex == this->m_iIndex)
			{
				// put back, or stopped by a hit while walking (GCDamageSend): a walk with another end than the own one
				if (btHead == S2C_POSITION_SET || p[5] != this->m_iWalkX || p[6] != this->m_iWalkY)
				{
					this->m_iX = p[5];
					this->m_iY = p[6];
					this->m_iPositionSets++;
				}
			}
			else if (this->m_View.count(iIndex))
			{
				this->m_View[iIndex].x = p[5];
				this->m_View[iIndex].y = p[6];
			}
			break;
		}

		case S2C_TELEPORT:
		{
			PMSG_TELEPORT_RESULT* lpMsg = (PMSG_TELEPORT_RESULT*)p;
			this->SetMap(lpMsg->MapNumber, lpMsg->MapX, lpMsg->MapY);
			break;
		}

		case 0x17:	// death
		{
			int iDead = Number(p + 3);
			int iKiller = Number(p + 7);

			if (iDead == this->m_iIndex)
			{
				this->m_bDead = true;
				this->m_iLife = 0;
				this->m_iDeaths++;
				this->m_iFear = min(this->m_iFear + 25, max(0, this->m_iLevel - 10));
				this->m_dwDeath = GetTickCount();
				this->m_iLastAttacker = iKiller;
				this->Log("killed by %s", this->m_View.count(iKiller) ? this->m_View[iKiller].strName.c_str() : std::to_string(iKiller).c_str());
			}
			else if (this->m_View.count(iDead))
			{
				this->m_View[iDead].bDead = true;

				if (iKiller == this->m_iIndex)
				{
					this->m_iKills++;
				}
			}
			break;
		}

		case 0x9C:
		{
			UINT64 i64Exp = 0;

			for (int i = 0; i < 8; i++)
			{
				i64Exp = i64Exp << 8 | p[5 + i];
			}

			this->m_i64Exp += i64Exp;
			break;
		}

		case S2C_DAMAGE:
		{
			int iTarget = Number(p + 3);
			int iDamage = *(int*)(p + 8);

			if (iTarget == this->m_iIndex)
			{
				this->m_iLife = max(0, this->m_iLife - iDamage);
			}
			else if (this->m_View.count(iTarget))
			{
				this->m_View[iTarget].dwHit = GetTickCount();

				if (this->m_Hits.size() < 500 && (p[0x0D] & 0x0F) != 5)	// 5: poison, 3 % of the life with every tick
				{
					this->m_Hits.push_back({ iTarget, iDamage, p[0x0C] << 8 | p[0x0D], GetTickCount() });
				}
			}
			break;
		}

		case S2C_REFILL:
			if (p[3] == 0xFF)
			{
				this->m_iLife = *(int*)(p + 4);
			}
			else if (p[3] == 0xFD)
			{
				this->m_iPotionRefused++;
			}
			else if (p[3] == 0xFE)
			{
				this->m_iMaxLife = *(int*)(p + 4);
			}
			break;

		case 0x27:
			if (p[3] == 0xFF)
			{
				this->m_iMana = *(int*)(p + 8);
				this->m_iAG = *(int*)(p + 12);
			}
			break;

		case S2C_MAGIC_ATTACK:
			if (iSize >= 9 && (p[5] << 8 | p[6]) == 59 && Number(p + 3) == this->m_iIndex)	// AT_SKILL_COMBO
			{
				this->m_iCombo++;
			}
			break;

		case 0x07:	// a buff comes or goes (GCStateInfoSend)
			if (iSize >= 8 && this->m_Buffs.size() < 500)
			{
				this->m_Buffs.push_back({ Number(p + 4), p[3] != 0, *(WORD*)(p + 6), GetTickCount() });
			}
			break;

		case S2C_ITEM_GET_RESULT:	// 0xB7
			if (p[3] == 0xFE)
			{
				this->m_iMoney = Big32(p + 7);
			}
			else if (p[3] < 0xF0)
			{
				BAG_ITEM& Item = this->m_Bag[p[3]];
				Item.iType = ItemType(p + 7);
				Item.iLevel = (p[8] >> 3) & 15;
				Item.iDurability = p[9];
				memcpy(Item.btInfo, p + 7, MAX_ITEM_INFO);
			}
			break;

		case S2C_BUY_RESULT:
			for (int i = 0; p[3] == 0 && i < p[4] && 5 + i * 16 + 16 <= iSize; i++)
			{
				BYTE* e = p + 5 + i * 16;
				BAG_ITEM& Item = this->m_Bag[e[0]];
				Item.iType = ItemType(e + 1);
				Item.iLevel = (e[2] >> 3) & 15;
				Item.iDurability = e[3];
				memcpy(Item.btInfo, e + 1, MAX_ITEM_INFO);
			}
			break;

		case S2C_SELL_RESULT:
			if (p[3] == 1)
			{
				this->m_iMoney = *(int*)(p + 4);
			}
			break;

		case 0x31:
			if (bWord && iSize >= 7 && (p[4] == 3 || p[4] == 5))	// what lies in the chaos box
			{
				this->m_Box.clear();

				for (int i = 0; i < p[5] && 7 + i * 16 + 16 <= iSize; i++)
				{
					BYTE* e = p + 7 + i * 16;
					BAG_ITEM& Item = this->m_Box[e[0]];
					Item.iType = ItemType(e + 1);
					Item.iLevel = (e[2] >> 3) & 15;
					Item.iDurability = e[3];
					memcpy(Item.btInfo, e + 1, MAX_ITEM_INFO);
				}
			}
			else if (bWord && iSize >= 7)
			{
				this->m_ShopTabs[p[6]].assign(p, p + iSize);
			}
			break;

		case 0x46:	// doors and bridges of the events
			for (int i = 0; i < p[6] && 7 + i * 4 + 4 <= iSize; i++)
			{
				BYTE* e = p + 7 + i * 4;
				std::map<int, std::vector<BYTE>>::iterator Tiles = g_World.m_Tiles.find(this->m_iMap);

				for (int y = e[1]; Tiles != g_World.m_Tiles.end() && y <= e[3]; y++)
				{
					for (int x = e[0]; x <= e[2]; x++)
					{
						BYTE& btTile = Tiles->second[y * 256 + x];
						btTile = (p[5] == 0) ? (btTile | p[4]) : (btTile & ~p[4]);
					}
				}
			}
			break;

		case S2C_QUEST_INFO:	// 0x51: the state of every class quest, 2 bits each
			memset(this->m_btQuest, 0, sizeof(this->m_btQuest));
			memcpy(this->m_btQuest, p + 4, min(iSize - 4, (int)sizeof(this->m_btQuest)));
			break;

		case S2C_QUEST_SET_STATE:	// 0xF1: number, result, the state byte
			if (p[3] < 200)
			{
				this->m_btQuest[p[3] / 4] = p[5];
			}
			break;

		case 0x77:	// Labyrinth: the zone comes with its own packet instead of a teleport (Labyrinth.h PMSG_ANS_MOVE_LABYRINTH_ZONE)
			if (btSub == 0x01 && iSize >= 19 && p[4] == 0)
			{
				this->SetMap(p[5], p[6], p[7]);
			}
			break;

		case 0xA3:	// reward of a class quest
			if (Number(p + 3) == this->m_iIndex)
			{
				bool bClass = p[5] == 201 || p[5] == 204 || p[5] == 206 || p[5] == 207;
				this->m_iChangeUp = bClass ? *(WORD*)(p + 8) : this->m_iChangeUp;
				this->m_iPoints += (p[5] == 200 || p[5] == 202) ? p[6] : 0;
				this->m_strPrizes += " " + std::to_string(p[5]) + ":" + std::to_string(bClass ? *(WORD*)(p + 8) : p[6]);
			}
			break;

		case 0x35:	// zen of the warehouse and of the bag
			if (btSub == 0x01 && iSize >= 12)
			{
				this->m_iMoney = *(int*)(p + 8);
			}
			break;

		case S2C_ITEM_DROP_RESULT:	// also a piece lost by a death
			if (p[3] == 1)
			{
				this->m_Bag.erase(p[4]);
			}
			break;

		case 0x28:
			this->m_Bag.erase(p[3]);
			break;

		case 0x4B:	// one packet per repaired piece: the zen that is left, 0 when nothing was done
			if (iSize >= 8 && *(int*)(p + 4) > 0)
			{
				this->m_iMoney = *(int*)(p + 4);
			}
			break;

		case 0x2A:
			if (this->m_Bag.count(p[3]))
			{
				this->m_Bag[p[3]].iDurability = p[4];
			}
			break;

		case 0x40:	// somebody invites to a party
			this->m_iPartyFrom = Number(p + 3);
			break;

		case 0x4F:	// GremoryCase.h PMSG_RECEIVE_GREMORYCASE_ITEM
			if (btSub == 0x01 && iSize >= 0x20)
			{
				this->m_Gifts.push_back(g_World.ItemName(ItemType(p + 12)));
				this->m_Case.push_back({ p[4], ItemType(p + 12), *(DWORD*)(p + 8), *(DWORD*)(p + 0x1C) });
			}
			else if (btSub == 0x00 && bWord)
			{
				for (int i = 0; i < p[5] && 6 + i * 48 + 48 <= iSize; i++)
				{
					BYTE* e = p + 6 + i * 48;
					this->m_Case.push_back({ e[0], ItemType(e + 8), *(DWORD*)(e + 4), *(DWORD*)(e + 0x18) });
				}
			}
			else if (btSub == 0x03 && iSize >= 20)	// taken out, or too old
			{
				for (size_t i = 0; i < this->m_Case.size(); i++)
				{
					if (this->m_Case[i].dwSerial == *(DWORD*)(p + 12) && this->m_Case[i].dwDate == *(DWORD*)(p + 16))
					{
						this->m_Case.erase(this->m_Case.begin() + i);
						break;
					}
				}
			}
			break;

		case 0x02:	// whisper
			this->m_strWhisperFrom = Text(p + 3, 10);
			break;

		case 0xAA:	// duel
			if (btSub == 2)
			{
				this->m_iDuelFrom = Number(p + 4);
			}
			break;

		case S2C_PARTY_LIST:
			this->m_Party.clear();

			for (int i = 0; i < p[4] && 5 + i * 42 + 42 <= iSize; i++)
			{
				this->m_Party.push_back(Text(p + 5 + i * 42, 10));
			}
			break;

		case S2C_PARTY_DEL_USER:
			this->m_Party.clear();
			break;

		case S2C_TRADE_REQUEST:
			this->m_strTradeFrom = Text(p + 3, 10);
			break;

		case S2C_NOTICE:
			this->m_strLastNotice = Text(p + 13, iSize - 13);
			this->Log("notice: %s", this->m_strLastNotice.c_str());
			break;

		case 0x8E:
			if (btSub == 0x01)
			{
				this->m_dwMapKey = *(DWORD*)(p + 4);
			}
			break;

		case S2C_CHAOS_MIX_RESULT:
			this->m_MixAnswers.push_back(std::vector<BYTE>(p, p + iSize));
			break;

		case S2C_MAPSERVER:	// 0x26
			if (btSub == S2C_MAPSERVER_MOVE && iSize >= 40)
			{
				WORD wPort = *(WORD*)(p + 20);
				this->Log("map server move to port %d", wPort);

				if (wPort != 0)
				{
					memcpy(this->m_btAuth, p + 24, 16);
					this->m_iPort = wPort;
					this->m_bServerMove = true;
				}
			}
			break;

		default:
			break;
	}

	this->m_iCount[iKey]++;
	this->m_Last[iKey].assign(p, p + iSize);

	if (this->m_iWatch >= 0)
	{
		int iObject = (btHead == S2C_CUSTOM_FA && btSub == 0x5A) ? Number(p + 4) : (btHead == S2C_MOVE || btHead == S2C_POSITION_SET || btHead == S2C_ACTION || btHead == S2C_DAMAGE) ? Number(p + 3) : -1;

		if (iObject == this->m_iWatch || iObject == this->m_iIndex)
		{
			std::string strHex;
			char szByte[8];

			for (int i = 0; i < iSize && i < 18; i++)
			{
				sprintf_s(szByte, "%02X ", p[i]);
				strHex += szByte;
			}

			this->Log("watch %s %02X %s", iObject == this->m_iIndex ? "me" : "target", btHead, strHex.c_str());
		}
	}

	switch (btHead)	// the busy ones are not logged
	{
		case 0x12: case 0x13: case 0x14: case 0x20: case 0x21: case 0x45: case 0x1F: case S2C_MOVE: case S2C_DAMAGE: case S2C_REFILL: case 0x27: case 0x17:
		case S2C_ACTION: case S2C_POSITION_SET: case 0x9C: case S2C_NOTICE: case 0x2D: case 0x25: case 0x65: case 0x0F: case 0x0B: case S2C_MAGIC_ATTACK:
		case S2C_DURATION_MAGIC: case 0x07: case 0x44: case 0x55: case 0x2A: case S2C_FRIEND_STATE: case 0xBF:
			break;

		default:
			if ((btHead != S2C_CUSTOM_FA || (btSub != 0x08 && btSub != 0x1A && btSub != 0x5A && btSub != 0xB2)) && btHead != S2C_PENTAGRAM && btHead != S2C_MINE && btHead != 0x59)
			{
				std::string strHex;
				char szByte[8];

				for (int i = 0; i < iSize && i < 24; i++)
				{
					sprintf_s(szByte, "%02X ", p[i]);
					strHex += szByte;
				}

				this->Log("< %02X %02X (%d) %s", btHead, btSub, iSize, strHex.c_str());
			}
			break;
	}

	if (this->m_bServerMove && this->m_Phase >= BOT_PHASE_CHARACTERS && btHead == S2C_MAPSERVER)	// also from the character list
	{
		this->m_Con.Close();
		this->OpenConnection();
	}
}

void CBot::OnView(BYTE btHead, BYTE* p, int iSize)
{
	if (btHead == 0x14 || btHead == 0x21)	// gone
	{
		int iCount = (p[0] == 0xC2) ? p[4] : p[3];
		BYTE* e = p + ((p[0] == 0xC2) ? 5 : 4);

		for (int i = 0; i < iCount && e + 2 <= p + iSize; i++, e += 2)
		{
			if (btHead == 0x14)
			{
				if (this->m_View.count(Number(e)) && this->m_View[Number(e)].bNpc)
				{
					this->Log("npc %s (%d) goes out of view at (%d,%d)", this->m_View[Number(e)].strName.c_str(), Number(e), this->m_iX, this->m_iY);
				}

				this->m_View.erase(Number(e));
			}
			else
			{
				this->m_Ground.erase(Number(e));
			}
		}

		return;
	}

	int iOfs = 5;

	for (int i = 0; i < p[4]; i++)
	{
		BYTE* e = p + iOfs;

		if (btHead == 0x20)
		{
			if (iOfs + 4 + MAX_ITEM_INFO > iSize)
			{
				break;
			}

			VIEW_ITEM Item{};
			Item.iIndex = Number(e);
			Item.x = e[2];
			Item.y = e[3];
			Item.iType = ItemType(e + 4);
			Item.iLevel = (e[5] >> 3) & 15;
			Item.iDurability = e[6];
			this->m_Ground[Item.iIndex] = Item;
			iOfs += 4 + MAX_ITEM_INFO;
			continue;
		}

		VIEW_OBJECT Object{};
		int iFixed = 0;
		int iBuffs = 0;

		if (btHead == 0x12 || btHead == 0x45)
		{
			iFixed = 72;

			if (iOfs + iFixed > iSize)
			{
				break;
			}

			PMSG_VIEWPORTCREATE* v = (PMSG_VIEWPORTCREATE*)e;
			PMSG_VIEWPORTCREATE_CHANGE* c = (PMSG_VIEWPORTCREATE_CHANGE*)e;
			bool bSkin = btHead == 0x45;
			BYTE* lpLevel = bSkin ? &c->LevelH : &v->LevelH;
			Object.bPlayer = true;
			Object.x = e[2];
			Object.y = e[3];
			Object.strName = Text(bSkin ? (BYTE*)c->Id : (BYTE*)v->Id, 10);
			Object.iLevel = lpLevel[0] << 8 | lpLevel[1];
			Object.iMaxLife = Big32(lpLevel + 2);
			Object.iLife = Big32(lpLevel + 6);
			iBuffs = bSkin ? c->BuffEffectCount : v->BuffEffectCount;
		}
		else if (btHead == 0x13)
		{
			iFixed = 28;

			if (iOfs + iFixed > iSize)
			{
				this->Log("view packet 13 cut: %d of %d objects, %d bytes", i, p[4], iSize);
				break;
			}

			PMSG_MONSTER_VIEWPORTCREATE* m = (PMSG_MONSTER_VIEWPORTCREATE*)e;
			Object.iClass = (m->Type_HI & 0x7F) << 8 | m->Type_LO;
			Object.x = m->TX ? m->TX : m->X;	// it may be on its way
			Object.y = m->TY ? m->TY : m->Y;
			Object.iLevel = g_World.m_Monsters.count(Object.iClass) ? g_World.m_Monsters[Object.iClass].iLevel : 0;	// only sent to the mobile client
			Object.iMaxLife = Big32(&m->MaxLifeHH);
			Object.iLife = Big32(&m->CurLifeHH);
			Object.iElement = m->PentagramMainAttribute;
			iBuffs = m->BuffEffectCount;
		}
		else
		{
			iFixed = 56;

			if (iOfs + iFixed > iSize)
			{
				break;
			}

			PMSG_CALLMONSTER_VIEWPORTCREATE* m = (PMSG_CALLMONSTER_VIEWPORTCREATE*)e;
			Object.iClass = (m->Type_HI & 0x7F) << 8 | m->Type_LO;
			Object.x = m->X;
			Object.y = m->Y;
			Object.bNpc = true;	// somebody's summon: not a target
			iBuffs = m->BuffEffectCount;
		}

		Object.iIndex = Number(e);

		if (Object.bPlayer == false)
		{
			Object.strName = g_World.MonsterName(Object.iClass);
			Object.bNpc = Object.bNpc || Object.strName.find("Trap") != std::string::npos || g_World.IsNpc(Object.iClass) || (Object.iClass >= 605 && Object.iClass <= 607);	// the ore of the mines is dug, not fought
		}

		if (Object.bNpc)
		{
			this->Log("npc %s (%d) at (%d,%d)", Object.strName.c_str(), Object.iIndex, Object.x, Object.y);
		}

		this->m_View[Object.iIndex] = Object;
		iOfs += iFixed + iBuffs * sizeof(PMSG_VIEWPORT_BUFF);
	}
}

// ---------------------------------------------------------------- fiber side

void CBot::Wait(int iMsec)
{
	DWORD dwEnd = GetTickCount() + iMsec;

	do
	{
		this->m_dwWake = min(dwEnd, GetTickCount() + 200);
		SwitchToFiber(g_lpMainFiber);

		if (this->m_Phase == BOT_PHASE_PLAYING && this->m_Con.IsOpen() == false)
		{
			throw BOT_OFFLINE();
		}
	}
	while ((int)(GetTickCount() - dwEnd) < 0);

	if (this->m_bServerMove)	// between two servers: the scene goes on when the character is on the other one
	{
		DWORD dwStart = GetTickCount();

		while (this->m_bServerMove && GetTickCount() - dwStart < 20000)
		{
			this->m_dwWake = GetTickCount() + 50;
			SwitchToFiber(g_lpMainFiber);
		}

		if (this->m_bServerMove)
		{
			this->Check("Chuyển server theo bản đồ", false, "Không vào được server cổng " + std::to_string(this->m_iPort) + ": " + this->m_Con.m_strError);
			throw BOT_OFFLINE();
		}

		this->Check("Chuyển server theo bản đồ", true, "Vào " + g_World.MapName(this->m_iMap) + " ở cổng " + std::to_string(this->m_iPort));
	}
}

void CBot::Pace()
{
	int iWait = 370 - (int)(GetTickCount() - this->m_dwLastSend);

	if (iWait > 0)
	{
		this->Wait(iWait);
	}
}

VIEW_OBJECT* CBot::Find(int iIndex)
{
	std::map<int, VIEW_OBJECT>::iterator It = this->m_View.find(iIndex);
	return (It != this->m_View.end()) ? &It->second : NULL;
}

VIEW_OBJECT* CBot::FindPlayer(const std::string& strName)
{
	for (auto& Pair : this->m_View)
	{
		if (Pair.second.bPlayer && Pair.second.strName == strName)
		{
			return &Pair.second;
		}
	}

	return NULL;
}

VIEW_OBJECT* CBot::FindNpc(int iClass)
{
	for (auto& Pair : this->m_View)
	{
		if (Pair.second.bPlayer == false && Pair.second.iClass == iClass)
		{
			return &Pair.second;
		}
	}

	return NULL;
}

int CBot::CountItem(int iType) const
{
	int iCount = 0;

	for (auto& Pair : this->m_Bag)
	{
		iCount += (Pair.second.iType == iType) ? max(1, Pair.second.iDurability) : 0;
	}

	return iCount;
}

int CBot::FindBagItem(int iType) const
{
	for (auto& Pair : this->m_Bag)
	{
		if (Pair.second.iType == iType && Pair.first >= 12)
		{
			return Pair.first;
		}
	}

	return -1;
}

// up to 10 steps at a time, at the pace of a walking character
bool CBot::WalkTo(int x, int y, int iRange, int iMsec)
{
	DWORD dwStart = GetTickCount();
	int iMap = this->m_iMap;
	int iRefused = 0;

	while (this->Distance(x, y) > iRange)
	{
		this->Hold();
		this->React();

		if (this->m_bDead || this->m_iMap != iMap || GetTickCount() - dwStart > (DWORD)iMsec || iRefused > 6)
		{
			return false;
		}

		std::vector<BYTE> Path = g_World.FindPath(this->m_iMap, { this->m_iX, this->m_iY }, { x, y }, iRange);

		if (Path.empty())
		{
			this->Log("no way from (%d,%d) to (%d,%d)", this->m_iX, this->m_iY, x, y);
			return false;
		}

		int iSteps = min((int)Path.size(), 10);
		PMSG_MOVE Msg{};
		Msg.X = this->m_iX;
		Msg.Y = this->m_iY;
		Msg.Path[0] = Path[0] << 4 | iSteps;

		for (int i = 0; i < iSteps; i++)
		{
			Msg.Path[i / 2 + 1] |= (i % 2 == 0) ? Path[i] << 4 : Path[i];
		}

		int iSets = this->m_iPositionSets;
		this->m_iWalkX = this->m_iX;
		this->m_iWalkY = this->m_iY;

		for (int i = 0; i < iSteps; i++)
		{
			this->m_iWalkX += g_iDirX[Path[i]];
			this->m_iWalkY += g_iDirY[Path[i]];
		}

		this->Send(Msg, C2S_MOVE);

		for (int i = 0; i < iSteps && iSets == this->m_iPositionSets && this->m_bDead == false; i++)
		{
			this->Wait((Path[i] & 1) ? 420 : 540);	// PathSystem.cpp gObjMoveStep: a diagonal step takes 1.3 times as long

			if (iSets == this->m_iPositionSets)
			{
				this->m_iX += g_iDirX[Path[i]];
				this->m_iY += g_iDirY[Path[i]];
			}
		}

		if (iSets != this->m_iPositionSets)
		{
			iRefused++;
			this->Wait(300);
		}
	}

	return true;
}

void CBot::Chat(const std::string& strText)
{
	BOT_CHAT Msg{};
	strncpy(Msg.Name, this->m_strName.c_str(), 10);
	strncpy(Msg.Text, strText.c_str(), 61);
	this->Log("says: %s", strText.c_str());
	this->Send(Msg, C2S_CHAT);
}

void CBot::Whisper(const std::string& strName, const std::string& strText)
{
	BOT_CHAT Msg{};
	strncpy(Msg.Name, strName.c_str(), 10);
	strncpy(Msg.Text, strText.c_str(), 61);
	this->Log("whispers to %s: %s", strName.c_str(), strText.c_str());
	this->Send(Msg, C2S_CHAT_WHISPER);
}

// another bot asked this one to stand still for a scene
void CBot::Hold()
{
	DWORD dwStart = GetTickCount();

	while (this->m_bHold && GetTickCount() - dwStart < 300000)
	{
		this->m_bHolding = true;
		this->Wait(100);
	}

	this->m_bHolding = false;
}

bool CBot::Attack(int iTarget)
{
	int iWait = (int)(this->m_dwNextAttack - GetTickCount());

	if (iWait > 0)
	{
		this->Wait(iWait);
	}

	return this->AttackNow(iTarget);
}

bool CBot::AttackNow(int iTarget)
{
	VIEW_OBJECT* lpTarget = this->Find(iTarget);

	if (lpTarget == NULL || this->m_bDead)
	{
		return false;
	}

	// the server drops every attack from or into the safe tiles (gObjCheckAttackArea 5 and 6)
	if (g_Config.bLab == false && (g_World.IsSafe(this->m_iMap, this->m_iX, this->m_iY) || g_World.IsSafe(this->m_iMap, lpTarget->x, lpTarget->y)))
	{
		return false;
	}

	this->m_dwNextAttack = GetTickCount() + 900;

	if (this->m_bPlainAttack == false && (g_Config.bLab == false || g_Config.iLabStep == 7) && this->ChooseSkill() != 0)
	{
		const WORLD_SKILL& Skill = g_World.m_Skills[this->m_iFightSkill];

		if (this->m_iMana >= Skill.iMana && this->m_iAG >= Skill.iAG)
		{
			std::vector<int> Others;

			for (auto& Pair : this->m_View)
			{
				if (Pair.first != iTarget && Pair.second.bPlayer == false && Pair.second.bNpc == false && Pair.second.bDead == false && this->Distance(Pair.second.x, Pair.second.y) <= Skill.iDistance)
				{
					Others.push_back(Pair.first);
				}
			}

			this->m_dwNextAttack = GetTickCount() + max(900, Skill.iDelay + 150);
			this->m_iFightCasts++;
			return this->Cast(this->m_iFightSkill, iTarget, Others);
		}
	}

	bool bMagic = std::find(this->m_Skills.begin(), this->m_Skills.end(), 17) != this->m_Skills.end() && this->m_iMana > 10 && this->m_bPlainAttack == false;	// Energy Ball

	if (bMagic)
	{
		PMSG_MAGICATTACK Msg{};
		Msg.NumberH = iTarget >> 8;
		Msg.NumberL = iTarget & 0xFF;
		Msg.MagicNumberL = 17;
		return this->Send(Msg, C2S_MAGIC_ATTACK, true);
	}

	const int* lpStep = g_iAttackKeyStep[this->m_dwAttackKey % 10];
	this->m_dwAttackKey = this->m_dwAttackKey * (DWORD)lpStep[0] - (DWORD)(lpStep[2] / lpStep[3]) + (DWORD)lpStep[1];

	PMSG_ATTACK Msg{};
	Msg.NumberH = iTarget >> 8;
	Msg.NumberL = iTarget & 0xFF;
	Msg.AttackAction = 120;
	Msg.dwAttackKey = this->m_dwAttackKey;
	return this->Send(Msg, C2S_ATTACK);
}

bool CBot::TalkTo(int iNpcClass)
{
	VIEW_OBJECT* lpNpc = this->FindNpc(iNpcClass);

	if (lpNpc == NULL)
	{
		return false;
	}

	PMSG_TALKREQUEST Msg{};
	Msg.NumberH = lpNpc->iIndex >> 8;
	Msg.NumberL = lpNpc->iIndex & 0xFF;
	int iBefore = this->Count(S2C_NPC_TALK);
	this->m_ShopTabs.clear();
	this->Send(Msg, C2S_NPC_TALK, true);
	return this->Answer(iBefore, S2C_NPC_TALK, 4000);
}

void CBot::CloseWindow()
{
	BYTE btMsg[3] = { 0xC1, 3, C2S_CLOSE_WINDOW };
	this->SendRaw(btMsg, 3, false);
	this->Wait(400);
}

// warp with the M window: the key of the server changes with every request
bool CBot::WarpTo(int iMap, int iIndex)
{
	if (this->m_bDead)
	{
		this->StayAlive();
	}

	if (this->m_iMap == iMap && iIndex < 0)
	{
		return true;
	}

	const WORLD_WARP* lpWarp = NULL;

	for (const WORLD_WARP& Warp : g_World.m_Warps)
	{
		if (Warp.iMap == iMap && (iIndex < 0 || Warp.iIndex == iIndex) && this->m_iLevel >= Warp.iMinLevel && (Warp.iMaxLevel < 0 || this->m_iLevel <= Warp.iMaxLevel) && this->m_iMoney >= Warp.iMoney)
		{
			lpWarp = &Warp;
			break;
		}
	}

	for (const WORLD_WARP& Warp : g_World.m_FlyWarps)
	{
		if (lpWarp == NULL && Warp.iMap == iMap && this->CanFly() && this->m_iLevel >= Warp.iMinLevel && (Warp.iMaxLevel < 0 || this->m_iLevel <= Warp.iMaxLevel) && this->m_iMoney >= Warp.iMoney)
		{
			lpWarp = &Warp;
		}
	}

	if (lpWarp == NULL)
	{
		return false;
	}

	if (iMap == 7)	// no Dinorant under water
	{
		this->Dismount();
	}

	auto There = [&] { return this->m_iMap == iMap && (iIndex < 0 || this->Distance((lpWarp->x1 + lpWarp->x2) / 2, (lpWarp->y1 + lpWarp->y2) / 2) < 14); };
	int iMoney = this->m_iMoney;
	this->m_dwMapKey = g_KeyGenerater.GenerateKeyValue(this->m_dwMapKey);

	PMSG_REQ_MAPMOVE Msg{};
	Msg.dwBlockKey = this->m_dwMapKey;
	Msg.wMapIndex = lpWarp->iIndex;
	Msg.btEventType = 0xFF;
	this->SendSub(Msg, 0x8E, 0x02);

	bool bThere = this->WaitFor(There, 4000);

	if (bThere == false)	// too early after another packet: a person presses again
	{
		if (this->m_bDead)
		{
			this->StayAlive();
		}

		this->m_dwMapKey = g_KeyGenerater.GenerateKeyValue(this->m_dwMapKey);
		Msg.dwBlockKey = this->m_dwMapKey;
		this->SendSub(Msg, 0x8E, 0x02);
		bThere = this->WaitFor(There, 12000);
	}

	char szText[200];
	sprintf_s(szText, "%s, level %d, phí %d zen (còn %d)", lpWarp->strName.c_str(), this->m_iLevel, lpWarp->iMoney, this->m_iMoney);

	if (bThere == false)
	{
		int iAnswer = this->Last(0x8E, 3).size() > 4 ? this->Last(0x8E, 3)[4] : -1;
		this->Check("Dịch chuyển bản đồ", false, std::string(szText) + ", không tới nơi, mã trả lời " + std::to_string(iAnswer) + ", thông báo: " + this->m_strLastNotice);
		return false;
	}

	this->Wait(1500);
	bool bPlace = this->m_iX >= min(lpWarp->x1, lpWarp->x2) - 6 && this->m_iX <= max(lpWarp->x1, lpWarp->x2) + 6 && this->m_iY >= min(lpWarp->y1, lpWarp->y2) - 6 &&
		this->m_iY <= max(lpWarp->y1, lpWarp->y2) + 6;
	this->Check("Dịch chuyển bản đồ", bPlace, std::string(szText) + (bPlace ? "" : ", rơi sai chỗ (" + std::to_string(this->m_iX) + "," + std::to_string(this->m_iY) + ")"));
	return true;
}

bool CBot::GoToMapPoint(int iMap, int x, int y, int iRange)
{
	return this->WarpTo(iMap) && this->WalkTo(x, y, iRange);
}
