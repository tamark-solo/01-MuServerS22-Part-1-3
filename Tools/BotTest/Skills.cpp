//////////////////////////////////////////////////////////////////////
// Skills.cpp
// The skills of the 16 classes on a private server: learned from their scroll or orb, cast at monsters that do not fight back,
// with the packets of the client. Written down: hits, damage, mana, AG, buffs (skill.csv in the folder of the report).
#include "stdafx.h"
#include <cmath>
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "Bot.h"

#define DUMMY_CLASS		3	// Spider; privpatch gives it 2,000,000,000 life, no attack and no defense

static const struct { int iGroup, iIndex, iLevel, iSkill; } s_Books[] = {
#include "SkillBooks.inc"
};

static const char* s_szClass[16] = { "Dark Wizard", "Dark Knight", "Fairy Elf", "Magic Gladiator", "Dark Lord", "Summoner", "Rage Fighter", "Grow Lancer", "Rune Wizard", "Slayer",
	"Gun Crusher", "Light Wizard", "Lemuria Mage", "Illusion Knight", "Alchemist", "Crusader" };

static std::string Text(int iValue) { return std::to_string(iValue); }

struct SKILL_ROW
{
	std::string strClass, strWeapon, strNote;
	int iSkill = 0;
	int iCasts = 0, iHitCasts = 0, iHits = 0, iTargets = 0;
	int iMin = 0, iMax = 0;
	__int64 i64Sum = 0;
	int iMana = -1, iAG = -1;		// of one cast, -1 not seen
	std::string strBuffs;
	std::map<int, std::pair<int, __int64>> Kinds;	// kind of the damage packet: number, sum
	double dNormal = 0;				// average of the plain attack with the same weapon
	int iStatus = 0;				// 0 not tried, 1 good, 2 wrong, 3 cannot be learned
};

static std::vector<SKILL_ROW> s_Rows;
static std::map<int, double> s_Normal;	// average damage of the plain attack by class

static void WriteRows()
{
	FILE* fp = fopen((g_Report.m_strFolder + "\\skill.csv").c_str(), "wb");

	if (fp == NULL)
	{
		return;
	}

	fprintf(fp, "\xEF\xBB\xBF" "class;skill;ten;vu khi;lan danh;lan trung;so hit;so muc tieu;nho nhat;trung binh;lon nhat;so voi danh thuong;mana;mana file;AG;AG file;buff;buff file;ket qua;kieu;ghi chu\n");

	for (const SKILL_ROW& Row : s_Rows)
	{
		const WORLD_SKILL& Skill = g_World.m_Skills[Row.iSkill];
		double dAverage = Row.iHits ? (double)Row.i64Sum / Row.iHits : 0;
		std::string strKinds;

		for (auto& Pair : Row.Kinds)
		{
			char szKind[60];
			sprintf_s(szKind, "%s%04X:%d x %.0f", strKinds.empty() ? "" : " ", Pair.first, Pair.second.first, (double)Pair.second.second / Pair.second.first);
			strKinds += szKind;
		}

		static const char* szStatus[4] = { "chua thu", "dung", "SAI", "khong hoc duoc" };
		fprintf(fp, "%s;%d;%s;%s;%d;%d;%d;%d;%d;%.0f;%d;%.2f;%d;%d;%d;%d;%s;%d;%s;%s;%s\n", Row.strClass.c_str(), Row.iSkill, Row.iSkill ? Skill.strName.c_str() : "danh thuong", Row.strWeapon.c_str(), Row.iCasts, Row.iHitCasts,
			Row.iHits, Row.iTargets, Row.iMin, dAverage, Row.iMax, Row.dNormal > 0 ? dAverage / Row.dNormal : 0.0, Row.iMana, Skill.iMana, Row.iAG, Skill.iAG, Row.strBuffs.c_str(), Skill.iBuff, szStatus[Row.iStatus], strKinds.c_str(), Row.strNote.c_str());
	}

	fclose(fp);
}

// the direction byte of the client: angle of the character towards the target, main CreateAngle + 180
static BYTE Direction(int x, int y, int tx, int ty, int iTurn = 0)
{
	double dAngle = atan2((double)(ty - y), (double)(tx - x)) * 180 / 3.14159265 + 90 + 180 + iTurn;
	dAngle = fmod(dAngle + 720, 360);
	return (BYTE)(dAngle / 360 * 255);
}

// the skill a master skill comes from
static int BaseSkill(int iSkill)
{
	for (int i = 0; i < 5; i++)
	{
		std::map<int, WORLD_SKILL>::const_iterator It = g_World.m_Skills.find(iSkill);

		if (It == g_World.m_Skills.end() || It->second.iUseType == 0 || It->second.iBrand <= 0)
		{
			break;
		}

		iSkill = It->second.iBrand;
	}

	return iSkill;
}

bool CBot::HasSkill(int iSkill) const
{
	return std::find(this->m_Skills.begin(), this->m_Skills.end(), iSkill) != this->m_Skills.end();
}

// one use of a skill as the client sends it: C1 with a target, 1B with a place, 40 for the targets of an area, 50 of the Rage Fighter
bool CBot::Cast(int iSkill, int iTarget, const std::vector<int>& Others, int iTurn)
{
	std::map<int, WORLD_SKILL>::const_iterator It = g_World.m_Skills.find(iSkill);

	if (It == g_World.m_Skills.end())
	{
		return false;
	}

	const std::string& strHandlers = It->second.strHandlers;
	auto Uses = [&](const char* lpszName) { return ("," + strHandlers + ",").find("," + std::string(lpszName) + ",") != std::string::npos; };
	VIEW_OBJECT* lpTarget = this->Find(iTarget);
	int x = lpTarget ? lpTarget->x : this->m_iX;
	int y = lpTarget ? lpTarget->y : this->m_iY;
	this->m_btMagicKey = this->m_btMagicKey % 50 + 1;
	this->m_btMagicSerial++;

	if (Uses("Monk") && Uses("Duration") == false)
	{
		PMSG_RAGEATTACK_REQ Msg{};
		Msg.NumberH = iTarget >> 8;
		Msg.NumberL = iTarget & 0xFF;
		Msg.MagicNumberH = iSkill >> 8;
		Msg.MagicNumberL = iSkill & 0xFF;
		this->Send(Msg, C2S_RAGE_ATTACK);
		this->Wait(80);
	}

	if (Uses("MagicAttackAction"))
	{
		PMSG_REQ_MAGIC_ATTACK_ACTION Msg{};
		Msg.TargetH = iTarget >> 8;
		Msg.TargetL = iTarget & 0xFF;
		Msg.SkillH = iSkill >> 8;
		Msg.SkillL = iSkill & 0xFF;
		Msg.X = x;
		Msg.Y = y;
		this->SendSub(Msg, C2S_MAGIC_ACTION, 1);
		this->Wait(80);
	}

	if (Uses("Duration"))
	{
		PMSG_DURATION_MAGIC_RECV Msg{};
		Msg.X = x;
		Msg.Y = y;
		Msg.MagicNumberH = iSkill >> 8;
		Msg.MagicNumberL = iSkill & 0xFF;
		Msg.Dir = Direction(this->m_iX, this->m_iY, x, y, iTurn);
		Msg.Dis = 0;
		Msg.NumberH = iTarget >> 8;
		Msg.NumberL = iTarget & 0xFF;
		// the arrows and the cones take their angle from TargetPos, Electric Spike the place in half bytes (GetTargetPos)
		int iBase = (It->second.iUseType == 0) ? iSkill : BaseSkill(iSkill);
		Msg.TargetPos = (iBase == 65) ? (BYTE)((8 + max(-8, min(7, x - this->m_iX))) | (8 + max(-8, min(7, y - this->m_iY))) << 4) : Msg.Dir;
		Msg.MagicKey = this->m_btMagicKey;
		this->Send(Msg, C2S_DURATION_MAGIC, true);
	}

	if (BaseSkill(iSkill) == 40)	// Nova loads up first: the same skill at the "target" 58 (SkillHellFire2Start)
	{
		PMSG_MAGICATTACK Msg{};
		Msg.NumberH = (iSkill == 40) ? 0 : 395 >> 8;	// the strengthened Nova (392) loads at the "target" 395
		Msg.NumberL = (iSkill == 40) ? 58 : 395 & 0xFF;
		Msg.MagicNumberH = iSkill >> 8;
		Msg.MagicNumberL = iSkill & 0xFF;
		this->Send(Msg, C2S_MAGIC_ATTACK, true);
		this->Wait(1500);
	}

	if (Uses("MagicAttack"))
	{
		int iTimes = (Uses("Monk")) ? 4 : 1;	// a hit packet for every blow of the chain (AttackSpeed hit times)

		for (int i = 0; i < iTimes; i++)
		{
			PMSG_MAGICATTACK Msg{};
			Msg.NumberH = iTarget >> 8;
			Msg.NumberL = iTarget & 0xFF;
			Msg.MagicNumberH = iSkill >> 8;
			Msg.MagicNumberL = iSkill & 0xFF;
			this->Send(Msg, C2S_MAGIC_ATTACK, true);

			if (i + 1 < iTimes)
			{
				this->Wait(110);
			}
		}
	}

	if (Uses("Monk") && Uses("Duration"))	// Dark Side, Oversting: the server takes the targets, the client asks for them
	{
		this->Wait(100);
		PMSG_RAGEATTACK_REQ Msg{};
		Msg.NumberH = iTarget >> 8;
		Msg.NumberL = iTarget & 0xFF;
		Msg.MagicNumberH = iSkill >> 8;
		Msg.MagicNumberL = iSkill & 0xFF;
		this->Send(Msg, C2S_RAGE_ATTACK);
	}

	if (Uses("BeAttack") || BaseSkill(iSkill) == 52)	// the arrow of Penetration asks for every target it meets (CGBeattackRecv)
	{
		this->Wait(250);
		std::vector<BYTE> vtMsg(sizeof(PMSG_BEATTACK_COUNT), 0);
		std::vector<int> Targets = { iTarget };

		for (int i : Others)
		{
			VIEW_OBJECT* lpFirst = this->Find(iTarget);
			VIEW_OBJECT* lpNext = this->Find(i);
			bool bNear = lpFirst != NULL && lpNext != NULL && max(abs(lpFirst->x - lpNext->x), abs(lpFirst->y - lpNext->y)) < max(3, g_World.m_Skills[iSkill].iDistance);

			if (Targets.size() < 5 && i != iTarget && bNear)	// the server drops what is farther from the first one than the skill reaches
			{
				Targets.push_back(i);
			}
		}

		for (int i : Targets)
		{
			vtMsg.push_back(i >> 8);
			vtMsg.push_back(this->m_btMagicKey);
			vtMsg.push_back(i & 0xFF);
		}

		PMSG_BEATTACK_COUNT* lpMsg = (PMSG_BEATTACK_COUNT*)vtMsg.data();
		lpMsg->h.c = 0xC1;
		lpMsg->h.size = (BYTE)vtMsg.size();
		lpMsg->h.headcode = C2S_BEATTACK;
		lpMsg->MagicNumberH = iSkill >> 8;
		lpMsg->MagicNumberL = iSkill & 0xFF;
		lpMsg->Count = (BYTE)Targets.size();
		lpMsg->X = x;
		lpMsg->Y = y;
		lpMsg->Serial = this->m_btMagicSerial;
		this->SendRaw(vtMsg.data(), (int)vtMsg.size(), false);
	}

	return true;
}

// a scroll, an orb or a book out of the hands of the Game Master; false: the server does not teach it
bool CBot::LearnSkill(int iSkill, std::string& strNote)
{
	if (this->HasSkill(iSkill))
	{
		return true;
	}

	for (const auto& Book : s_Books)
	{
		if (Book.iSkill != iSkill)
		{
			continue;
		}

		ITEM_WISH Wish;
		Wish.iType = ITEMGET(Book.iGroup, Book.iIndex);
		Wish.iLevel = Book.iLevel;

		if (this->MakeItem(Wish) == false)
		{
			strNote = "khong tao duoc " + g_World.ItemName(Wish.iType);
			return false;
		}

		int iPos = this->FindBagItem(Wish.iType);

		if (iPos < 0)
		{
			return false;
		}

		PMSG_USEITEM Use{};
		Use.inventoryPos = iPos;
		this->Pace();
		this->Send(Use, C2S_USE_ITEM);
		bool bLearned = this->WaitFor([&] { return this->HasSkill(iSkill); }, 2500);
		this->Wait(200);

		if (bLearned == false)
		{
			strNote = g_World.ItemName(Wish.iType) + " khong day duoc skill" + (this->FindBagItem(Wish.iType) < 0 ? ", sach mat" : "");
		}

		return bLearned;
	}

	strNote = "khong co sach";
	return false;
}

// the best plain weapon this class can hold; iSkill: one that carries this skill
bool CBot::HoldWeapon(int iSkill, std::string& strName, int iTwoHand, int iWantGroup)
{
	static const int s_iGroup[16] = { 5, 0, 4, 0, 2, 5, 0, 3, 2, 0, 4, 5, 5, 0, 5, 2 };
	int iBest = -1;
	int iBestScore = -1;

	for (auto& Pair : g_World.m_Items)
	{
		const WORLD_ITEM& Item = Pair.second;
		int iGroup = Pair.first / 512;

		if (iGroup > (iSkill == 18 ? 6 : 5) || Item.iSlot < 0 || Item.iSlot > 1 || Item.iClass[this->m_iWantedClass] == 0 || (Item.iCategory != 1 && (iSkill != 740 || Item.iCategory != 8)) || Item.iReqLevel > this->m_iLevel || Item.strName.find("[") != std::string::npos ||
			Item.iOverlap != 0 || Pair.first == ITEMGET(4, 7) || Pair.first == ITEMGET(4, 15) || (iSkill > 0 && iSkill != 740 && Item.iSkillIndex != iSkill) || (iSkill <= 0 && (iGroup != (iWantGroup >= 0 ? iWantGroup : s_iGroup[this->m_iWantedClass]) || Item.iSlot != 0)) || (iTwoHand >= 0 && Item.bTwoHand != (iTwoHand != 0)))
		{
			continue;
		}

		if (Item.iReqStr > this->m_iStats[0] || Item.iReqDex > this->m_iStats[1] || Item.iReqEne > this->m_iStats[3])
		{
			continue;
		}

		if (Item.iDropLevel > iBestScore)
		{
			iBestScore = Item.iDropLevel;
			iBest = Pair.first;
		}
	}

	if (iBest < 0)
	{
		return false;
	}

	strName = g_World.ItemName(iBest);
	int iSlot = g_World.m_Items[iBest].iSlot;

	if (this->m_Bag.count(iSlot) && this->m_Bag[iSlot].iType == iBest)
	{
		return true;
	}

	for (int i = 1; i >= 0; i--)	// both hands free
	{
		if (this->m_Bag.count(i))
		{
			int iFree = this->FindFreePlace(this->m_Bag[i].iType);

			if (iFree < 0)
			{
				this->ClearBag();
				iFree = this->FindFreePlace(this->m_Bag[i].iType);
			}

			this->MoveItem(i, iFree);
			this->Wait(300);
		}
	}

	ITEM_WISH Wish;
	Wish.iType = iBest;
	Wish.iSkill = 1;

	if (this->FindFreePlace(iBest) < 0)
	{
		this->ClearBag();
	}

	if (this->MakeItem(Wish) == false)
	{
		return false;
	}

	int iPos = this->FindBagItem(iBest);
	bool bOn = iPos >= 12 && this->MoveItem(iPos, iSlot);
	this->Wait(500);
	int iAmmo = (iBest / 512 == 4) ? ((g_World.m_Items[iBest].iSlot == 1) ? ITEMGET(4, 15) : ITEMGET(4, 7)) : 0;

	if (bOn && iAmmo && this->m_iWantedClass == 2)
	{
		ITEM_WISH Ammo;
		Ammo.iType = iAmmo;
		Ammo.iCount = 255;

		if (this->MakeItem(Ammo))
		{
			this->MoveItem(this->FindBagItem(iAmmo), 1 - iSlot);
			this->Wait(300);
		}
	}

	return bOn;
}

bool CBot::HoldShield()
{
	int iBest = -1;

	for (auto& Pair : g_World.m_Items)
	{
		const WORLD_ITEM& Item = Pair.second;

		if (Pair.first / 512 == 6 && Item.iClass[this->m_iWantedClass] != 0 && Item.iCategory == 1 && Item.iKindB == 15 && Item.iReqLevel <= this->m_iLevel && Item.strName.find("[") == std::string::npos &&
			Item.iReqStr <= this->m_iStats[0] && Item.iReqDex <= this->m_iStats[1] && (iBest < 0 || Item.iDropLevel > g_World.m_Items[iBest].iDropLevel))
		{
			iBest = Pair.first;
		}
	}

	ITEM_WISH Wish;
	Wish.iType = iBest;
	return iBest >= 0 && this->MakeItem(Wish) && this->MoveItem(this->FindBagItem(iBest), 1);
}

// Fenrir, Dark Horse, Dinorant: the animal gives the skill
bool CBot::HoldPet(int iSkill)
{
	int iType = (iSkill == 76) ? ITEMGET(13, 37) : (iSkill == 62 ? ITEMGET(13, 4) : ITEMGET(13, 3));

	std::vector<int> Old;	// one that is still switched on from the last time refuses the next

	for (auto& Pair : this->m_Bag)
	{
		if (Pair.first >= 12 && Pair.second.iType == iType)
		{
			Old.push_back(Pair.first);
		}
	}

	for (int iPos : Old)
	{
		this->Ride(iPos, false);
	}

	ITEM_WISH Wish;
	Wish.iType = iType;
	Wish.iSkill = 1;

	if (Old.empty() && this->MakeItem(Wish) == false)
	{
		return false;
	}

	return this->Ride(this->FindBagItem(iType), true) && this->WaitFor([&] { return this->HasSkill(iSkill); }, 2500);
}

// Season 22: the animal stays in the bag and is switched on there (GameProtocol::CGInventoryEquipment)
// every horn of the bag: which one is switched on is not known after a login
void CBot::Dismount()
{
	std::vector<int> Horns;

	for (auto& Pair : this->m_Bag)
	{
		if (Pair.first >= 12 && (Pair.second.iType == ITEMGET(13, 3) || Pair.second.iType == ITEMGET(13, 37)))
		{
			Horns.push_back(Pair.first);
		}
	}

	for (int iPos : Horns)
	{
		this->Ride(iPos, false);
	}
}

bool CBot::Ride(int iPos, bool bOn)
{
	BYTE btRide[6] = { 0xC1, 6, 0xBF, 0x20, (BYTE)iPos, (BYTE)(bOn ? 0xFE : 0xFF) };
	int iBefore = this->Count(0xBF, 0x20);
	this->Pace();
	this->SendRaw(btRide, 6, false);
	bool bDone = this->Answer(iBefore, 0xBF, 3000, 0x20) && this->Last(0xBF, 0x20)[5] == btRide[5];
	this->m_bRiding = bDone ? bOn : this->m_bRiding;
	return bDone;
}

// the plain attack is the measure for the skills with the same weapon
void CBot::MeasurePlain(const std::string& strWeapon, std::vector<int>& Dummies)
{
	if (this->CallDummies(Dummies) == false)
	{
		return;
	}

	SKILL_ROW Row;
	Row.strClass = s_szClass[this->m_iWantedClass];
	Row.strWeapon = strWeapon;
	this->m_Hits.clear();
	this->m_bPlainAttack = true;

	for (int i = 0; i < 6; i++)
	{
		this->Attack(Dummies[0]);
		Row.iCasts++;
	}

	this->Wait(700);
	this->m_bPlainAttack = false;

	for (const HIT& Hit : this->m_Hits)
	{
		if (std::find(Dummies.begin(), Dummies.end(), Hit.iTarget) == Dummies.end())
		{
			continue;
		}

		Row.iMin = (Row.iHits == 0) ? Hit.iDamage : min(Row.iMin, Hit.iDamage);
		Row.iMax = max(Row.iMax, Hit.iDamage);
		Row.i64Sum += Hit.iDamage;
		Row.iHits++;
		Row.iHitCasts += Hit.iDamage > 0 ? 1 : 0;
	}

	Row.dNormal = Row.iHits ? (double)Row.i64Sum / Row.iHits : 0;
	s_Normal[this->m_iNumber] = Row.dNormal;
	Row.iStatus = Row.iHitCasts ? 1 : 2;
	s_Rows.push_back(Row);
	this->Check("Skill: đánh thường", Row.iHitCasts > 0, Row.strClass + " cầm " + strWeapon + ": " + Text(Row.iHitCasts) + "/" + Text(Row.iCasts) + " trúng, sát thương " + Num(Row.iMin) + "-" + Num(Row.iMax));
}

// three dummies in a row, two steps away
bool CBot::CallDummies(std::vector<int>& Dummies)
{
	auto Near = [&] {
		Dummies.clear();

		for (auto& Pair : this->m_View)
		{
			if (Pair.second.iClass == DUMMY_CLASS && Pair.second.bPlayer == false && Pair.second.bDead == false && this->Distance(Pair.second.x, Pair.second.y) <= 4)
			{
				Dummies.push_back(Pair.first);
			}
		}

		std::sort(Dummies.begin(), Dummies.end(), [&](int a, int b) { return this->Distance(this->m_View[a].x, this->m_View[a].y) < this->Distance(this->m_View[b].x, this->m_View[b].y); });
		return Dummies.size() >= 3;
	};

	if (Near())
	{
		return true;
	}

	static const int s_iSide[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };

	for (int i = 0; i < 4; i++)
	{
		int x = this->m_iX + s_iSide[i][0] * 2;
		int y = this->m_iY + s_iSide[i][1] * 2;
		bool bFree = true;

		for (int n = -1; n <= 1; n++)
		{
			bFree = bFree && g_World.IsWalkable(this->m_iMap, x + (s_iSide[i][0] ? 0 : n), y + (s_iSide[i][1] ? 0 : n)) && g_World.IsSafe(this->m_iMap, x, y) == false;
		}

		if (bFree == false)
		{
			continue;
		}

		for (int n = 0; n < 3; n++)
		{
			static const int s_iShift[3] = { 0, 1, -1 };
			this->Chat("/spawn " + Text(DUMMY_CLASS) + " -1 0 " + Text(x + (s_iSide[i][0] ? 0 : s_iShift[n])) + " " + Text(y + (s_iSide[i][1] ? 0 : s_iShift[n])) + " 0 0");
			this->Wait(1100);
		}

		break;
	}

	return this->WaitFor(Near, 4000) || Dummies.empty() == false;
}

// casts, counts and judges one skill
void CBot::TrySkill(int iSkill, const std::string& strWeapon, std::vector<int>& Dummies)
{
	static const int CASTS = 3;
	const WORLD_SKILL& Skill = g_World.m_Skills[iSkill];
	SKILL_ROW Row;
	Row.strClass = s_szClass[this->m_iWantedClass];
	Row.strWeapon = strWeapon;
	Row.iSkill = iSkill;
	Row.dNormal = s_Normal[this->m_iNumber];
	int iPace = max(1100, Skill.iDelay + 200);
	std::set<int> Targets;
	std::map<int, int> Buffs;
	bool bDamage = Skill.iDamageType == 1 || Skill.iDamageType == 2;

	for (int iCast = 0; iCast < (iPace > 6000 ? 2 : CASTS); iCast++)
	{
		if (this->m_bDead)
		{
			this->StayAlive();
		}

		if (this->m_iMap != 8 || this->Distance(this->m_iLabX, this->m_iLabY) > 6)	// a charge or a death took the bot away
		{
			this->GoToMapPoint(8, this->m_iLabX, this->m_iLabY, 1);
		}

		if (this->CallDummies(Dummies) == false)
		{
			Row.strNote = "khong co hinh nom";
			break;
		}

		if (this->Distance(this->m_View[Dummies[0]].x, this->m_View[Dummies[0]].y) > 2)
		{
			this->WalkTo(this->m_View[Dummies[0]].x, this->m_View[Dummies[0]].y, 2, 4000);
		}

		if (this->m_iWantedClass == 2 && this->NeedsAmmo())	// the quiver is empty
		{
			ITEM_WISH Ammo;
			Ammo.iType = ITEMGET(4, 15);
			Ammo.iCount = 255;

			if (this->MakeItem(Ammo))
			{
				this->MoveItem(this->FindBagItem(Ammo.iType), 1);
			}
		}

		this->WaitFor([&] { return this->m_iAG >= Skill.iAG && this->m_iMana >= Skill.iMana; }, 20000);
		this->m_Hits.clear();
		this->m_Buffs.clear();
		int iMana = this->m_iMana;
		int iAG = this->m_iAG;
		int iManaPackets = this->Count(0x27);
		bool bOnSelf = bDamage == false && (Skill.iBuff > 0 || Skill.iDamageType == 4) && (Skill.iDistance == 0 || iCast % 2 == 0);	// in turn on itself and on the monster

		if (bDamage && BaseSkill(iSkill) == 2028)	// Charge Slash: the client runs to the target first
		{
			this->WalkTo(this->m_View[Dummies[0]].x, this->m_View[Dummies[0]].y, 1, 4000);
		}

		this->Cast(iSkill, bOnSelf ? this->m_iIndex : Dummies[0], Dummies, 0);
		DWORD dwStart = GetTickCount();
		this->WaitFor([&] { return this->Count(0x27) != iManaPackets; }, 600);

		if (this->Count(0x27) != iManaPackets && Row.iMana < 0)
		{
			Row.iMana = iMana - this->m_iMana;
			Row.iAG = iAG - this->m_iAG;
		}

		this->Wait(max(50, iPace - (int)(GetTickCount() - dwStart)));
		Row.iCasts++;
		int iHits = 0;

		for (const HIT& Hit : this->m_Hits)
		{
			if (std::find(Dummies.begin(), Dummies.end(), Hit.iTarget) == Dummies.end())
			{
				continue;
			}

			std::pair<int, __int64>& Kind = Row.Kinds[Hit.iType];
			Kind.first++;
			Kind.second += Hit.iDamage;
			Row.iMin = (Row.iHits == 0) ? Hit.iDamage : min(Row.iMin, Hit.iDamage);
			Row.iMax = max(Row.iMax, Hit.iDamage);
			Row.i64Sum += Hit.iDamage;
			Row.iHits++;
			iHits += (Hit.iDamage > 0) ? 1 : 0;
			Targets.insert(Hit.iTarget);
		}

		Row.iHitCasts += iHits ? 1 : 0;

		for (const BUFF_EVENT& Buff : this->m_Buffs)
		{
			if (Buff.bOn)
			{
				Buffs[Buff.iEffect * 2 + (Buff.iTarget == this->m_iIndex ? 1 : 0)]++;
			}
		}
	}

	Row.iTargets = (int)Targets.size();

	for (auto& Pair : Buffs)
	{
		Row.strBuffs += (Row.strBuffs.empty() ? "" : " ") + Text(Pair.first / 2) + (Pair.first % 2 ? "" : "(quai)");
	}

	bool bBuff = Buffs.count(Skill.iBuff * 2) || Buffs.count(Skill.iBuff * 2 + 1);
	bool bOk = (bDamage && (Skill.iBuff == 0 || bBuff == false)) ? Row.iHitCasts > 0 && Row.iMin >= 0 : (Skill.iBuff > 0 ? bBuff : Row.iMana > 0 || Row.iAG > 0 || Row.iHits > 0 || Buffs.empty() == false);

	if (bDamage && Row.iHitCasts > 0 && Row.iHitCasts < Row.iCasts)
	{
		Row.strNote += "trung " + Text(Row.iHitCasts) + "/" + Text(Row.iCasts) + " lan";
	}

	Row.iStatus = bOk ? 1 : 2;
	s_Rows.push_back(Row);
	this->Check(bDamage ? "Skill: đánh" : (Skill.iBuff > 0 ? "Skill: buff" : "Skill: khác"), bOk, Row.strClass + ", " + Skill.strName + " (" + Text(iSkill) + "): " + Text(Row.iHitCasts) + "/" + Text(Row.iCasts) + " lần trúng, " +
		Text(Row.iHits) + " hit, sát thương " + Num(Row.iMin) + "-" + Num(Row.iMax) + ", mana " + Text(Row.iMana) + "/" + Text(Skill.iMana) + ", AG " + Text(Row.iAG) + "/" + Text(Skill.iAG) + (Row.strBuffs.empty() ? "" : ", buff " + Row.strBuffs) +
		(Skill.iBuff ? " (file " + Text(Skill.iBuff) + ")" : ""));
	WriteRows();
}

void CBot::SkillLab()
{
	this->m_strDoing = "thử skill";
	std::vector<POINT_XY> Places;

	for (const WORLD_SPAWN& Spawn : g_World.m_Spawns)
	{
		POINT_XY Middle = { (Spawn.x1 + Spawn.x2) / 2, (Spawn.y1 + Spawn.y2) / 2 };
		bool bFar = Spawn.iMap == 8 && g_World.IsWalkable(8, Middle.x, Middle.y) && g_World.IsSafe(8, Middle.x, Middle.y) == false;

		for (const POINT_XY& Other : Places)
		{
			bFar = bFar && max(abs(Other.x - Middle.x), abs(Other.y - Middle.y)) > 16;
		}

		if (bFar)
		{
			Places.push_back(Middle);
		}
	}

	POINT_XY Point = Places.empty() ? POINT_XY{ 0, 0 } : Places[(this->m_iNumber - 1) % Places.size()];

	if (Places.empty() || this->WarpTo(8) == false || g_World.FindFreePoint(8, Point.x, Point.y, 12, Point) == false || this->WalkTo(Point.x, Point.y, 1, 240000) == false)
	{
		this->Check("Skill: tới chỗ thử", false, "Không tới được chỗ đặt hình nộm ở Tarkan");
		return;
	}

	this->m_iLabX = this->m_iX;
	this->m_iLabY = this->m_iY;
	this->ClearBag();
	std::vector<int> Dummies;
	std::string strWeapon;

	if (this->HoldWeapon(0, strWeapon) == false)
	{
		this->Check("Skill: cầm vũ khí", false, std::string(s_szClass[this->m_iWantedClass]) + ": không cầm được " + (strWeapon.empty() ? "vũ khí nào" : strWeapon));
	}

	this->MeasurePlain(strWeapon, Dummies);

	if (g_Config.Skip.size() == 1 && g_Config.Skip.count(999) != 0)	// -skip with the number 999: the wings only
	{
		this->WingLab(Dummies);
		return;
	}

	if (this->m_iNumber > 16)	// the second set of bots: master tree and the tree of the 4th class
	{
		this->MasterLab(Dummies, strWeapon);
		return;
	}

	std::vector<int> Weapons;

	for (auto& Pair : g_World.m_Skills)
	{
		const WORLD_SKILL& Skill = Pair.second;

		if (Skill.iUseType != 0 || Skill.iClass[this->m_iWantedClass] == 0 || Skill.strHandlers.empty() || Skill.strHandlers == "None" || Skill.bSiege || Pair.first == 6 || Pair.first == 15 || Pair.first == 298)
		{
			continue;
		}

		if (g_Config.Skip.empty() == false && g_Config.Skip.count(Pair.first) == 0)	// -skip file: here the only skills to try
		{
			continue;
		}

		std::string strNote;
		int iBase = Pair.first;

		if (iBase == 76 || iBase == 49 || (iBase == 62 && this->m_iWantedClass == 4))
		{
			bool bPet = this->HoldPet(iBase);
			this->Check("Skill: thú cưỡi có skill", bPet, std::string(s_szClass[this->m_iWantedClass]) + ", " + Skill.strName + " (" + Text(iBase) + "). " + (bPet ? "" : this->m_strLastNotice));

			if (bPet)
			{
				this->TrySkill(iBase, strWeapon, Dummies);
			}

			int iPet = this->FindBagItem((iBase == 76) ? ITEMGET(13, 37) : (iBase == 62 ? ITEMGET(13, 4) : ITEMGET(13, 3)));

			if (iPet >= 12)	// on the ground again
			{
				this->Ride(iPet, false);
			}

			this->ClearBag();
			continue;
		}

		if (iBase == 740)
		{
			Weapons.push_back(iBase);
			continue;
		}

		if (this->HasSkill(Pair.first) == false && Skill.bWeapon)
		{
			Weapons.push_back(Pair.first);
			continue;
		}

		if (this->LearnSkill(Pair.first, strNote) == false)
		{
			SKILL_ROW Row;
			Row.strClass = s_szClass[this->m_iWantedClass];
			Row.iSkill = Pair.first;
			Row.iStatus = 3;
			Row.strNote = strNote;
			s_Rows.push_back(Row);
			WriteRows();

			if (strNote != "khong co sach")
			{
				this->Check("Skill: học", false, Row.strClass + ", " + Skill.strName + " (" + Text(Pair.first) + "): " + strNote + ". " + this->m_strLastNotice);
			}

			continue;
		}

		this->Check("Skill: học", true, std::string(s_szClass[this->m_iWantedClass]) + ", " + Skill.strName + " (" + Text(Pair.first) + ")");
		std::string strOther = strWeapon;
		bool bOther = false;

		if (iBase == 1502)	// Strong Belief: only with a shield
		{
			bOther = this->HoldWeapon(0, strOther, 0) && this->HoldShield();
		}
		else if (iBase == 2014 || iBase == 2015 || iBase == 2016)	// the charges of the Magic Gladiator: two hands, one hand, staff
		{
			bOther = this->HoldWeapon(0, strOther, iBase == 2016 ? -1 : iBase == 2014, iBase == 2016 ? 5 : 0);
		}

		this->TrySkill(Pair.first, strOther, Dummies);

		if (bOther)
		{
			this->HoldWeapon(0, strWeapon);
		}
	}

	this->ComboLab(Dummies);

	for (int iSkill : Weapons)
	{
		std::string strOther;
		bool bHeld = this->HoldWeapon(iSkill, strOther) && this->WaitFor([&] { return this->HasSkill(iSkill); }, 2500);
		this->Check("Skill: vũ khí có skill", bHeld, std::string(s_szClass[this->m_iWantedClass]) + ", " + g_World.m_Skills[iSkill].strName + " (" + Text(iSkill) + ") từ " + (strOther.empty() ? "không có vũ khí nào" : strOther));

		if (bHeld)
		{
			this->MeasurePlain(strOther, Dummies);
			this->TrySkill(iSkill, strOther, Dummies);
		}
	}

	WriteRows();
	this->Say("thử xong " + std::string(s_szClass[this->m_iWantedClass]));
}

// what every wing of the class does for the plain attack (ItemCalc.lua Wings_CalcIncAttack)
void CBot::WingLab(std::vector<int>& Dummies)
{
	double dBase = s_Normal[this->m_iNumber];
	std::map<int, int> Kinds;	// one of each ItemKindB
	int iWeapon = this->m_Bag.count(0) ? this->m_Bag[0].iType : -1;

	if (iWeapon >= 0 && this->MoveItem(0, this->FindFreePlace(iWeapon)))	// the Blood Angel weapons add a combo of 3.5 x the points to every hit
	{
		this->ClearBag();
		this->Wait(500);
		this->MeasurePlain("tay không", Dummies);
		dBase = s_Normal[this->m_iNumber];
	}

	for (auto& Pair : g_World.m_Items)
	{
		const WORLD_ITEM& Item = Pair.second;

		if (Item.iSlot == 7 && Item.iKindA == 6 && Item.iClass[this->m_iWantedClass] != 0 && Item.iReqLevel <= this->m_iLevel && Item.strName.find("[PC]") == std::string::npos && Kinds.count(Item.iKindB) == 0)
		{
			Kinds[Item.iKindB] = Pair.first;
		}
	}

	for (auto& Pair : Kinds)
	{
		ITEM_WISH Wish;
		Wish.iType = Pair.second;

		if (this->MakeItem(Wish) == false)
		{
			this->Log("no wing %s", g_World.ItemName(Wish.iType).c_str());
			continue;
		}

		bool bOn = this->MoveItem(this->FindBagItem(Wish.iType), 7);
		this->Wait(800);
		std::string strWing = g_World.ItemName(Wish.iType);

		if (bOn)
		{
			this->MeasurePlain(strWing, Dummies);
			double dRate = dBase > 0 ? s_Normal[this->m_iNumber] / dBase * 100 - 100 : 0;
			char szRate[32];
			sprintf_s(szRate, "%.1f", dRate);
			this->Check("Cánh: tăng sát thương", dRate > 8, std::string(s_szClass[this->m_iWantedClass]) + ", " + strWing + " (loại " + Text(Pair.first) + "): " + szRate + " %");
			this->MoveItem(7, this->FindFreePlace(Wish.iType));
			this->Wait(400);
		}
		else
		{
			this->Check("Cánh: đeo được", false, std::string(s_szClass[this->m_iWantedClass]) + ", " + strWing + ". " + this->m_strLastNotice);
		}

		this->ClearBag();
	}
}

// a weapon skill, then two different combo skills in time: the blow of the combo comes on top (ComboAttack.cpp)
void CBot::ComboLab(std::vector<int>& Dummies)
{
	if ((this->m_iWantedClass != 1 && this->m_iWantedClass != 9) || this->HasSkill(22) == false || this->CallDummies(Dummies) == false)
	{
		return;
	}

	int iCombo = this->m_iCombo;
	int iTries = 0;

	for (; iTries < 4; iTries++)
	{
		this->WaitFor([&] { return this->m_iAG > 60; }, 15000);

		if (this->CallDummies(Dummies) == false)
		{
			break;
		}

		static const int s_iChain[3] = { 22, 41, 42 };

		for (int iSkill : s_iChain)
		{
			this->Cast(iSkill, Dummies[0], Dummies);
			this->Wait(750);
		}

		this->Wait(1200);
	}

	this->Check("Skill: combo", this->m_iCombo - iCombo >= iTries && iTries > 0, std::string(s_szClass[this->m_iWantedClass]) + ", Cyclone + Twisting Slash + Anger Strike: " + Text(this->m_iCombo - iCombo) + "/" + Text(iTries) + " lần ra combo");
}

// the points of the tree of the 4th class, 1 to 10 for every line
int CBot::SpendTree4()
{
	std::map<int, int> Levels;
	int iSpent = 0;
	bool bMore = true;

	while (bMore)
	{
		bMore = false;

		for (const WORLD_TREE4& Tree : g_World.m_Tree4)
		{
			int iKey = Tree.iGroup << 8 | Tree.iLine;

			if (Tree.iClass != this->m_iWantedClass)
			{
				continue;
			}

			while (Levels[iKey] + Tree.iMinPoint <= min(Tree.iMaxPoint, max(10, Tree.iMinPoint)))
			{
#pragma pack(push, 1)
				struct { PBMSG_HEAD2 h; BYTE btGroup; WORD wSkill; WORD wLine; } Msg = {};	// SkillTree4th.h PMSG_REQ_SKILLTREE4TH_ADD
#pragma pack(pop)
				Msg.btGroup = Tree.iGroup;
				Msg.wSkill = Tree.iSkill;
				Msg.wLine = Tree.iLine;
				int iBefore = this->Count(S2C_SKILLTREE_4TH, 0x01);
				this->SendSub(Msg, C2S_SKILLTREE_4TH, 0x01, true);

				if (this->Answer(iBefore, S2C_SKILLTREE_4TH, 3000, 0x01) == false || this->Last(S2C_SKILLTREE_4TH, 0x01)[4] != 1)
				{
					this->Log("tree 4: group %d line %d skill %d refused: %d", Tree.iGroup, Tree.iLine, Tree.iSkill, this->Last(S2C_SKILLTREE_4TH, 0x01).size() > 4 ? this->Last(S2C_SKILLTREE_4TH, 0x01)[4] : -1);
					break;
				}

				this->m_iTree4Point = *(WORD*)&this->Last(S2C_SKILLTREE_4TH, 0x01)[5];
				Levels[iKey] = this->Last(S2C_SKILLTREE_4TH, 0x01)[8];
				iSpent += Tree.iMinPoint;
				bMore = true;

				if (this->HasSkill(Tree.iSkill) == false)
				{
					this->m_Skills.push_back(Tree.iSkill);
				}

				this->Wait(30);
			}
		}
	}

	int iLines = 0, iTaken = 0;
	std::string strLeft;

	for (const WORLD_TREE4& Tree : g_World.m_Tree4)
	{
		if (Tree.iClass == this->m_iWantedClass)
		{
			iLines++;
			iTaken += Levels[Tree.iGroup << 8 | Tree.iLine] > 0;
			strLeft += Levels[Tree.iGroup << 8 | Tree.iLine] > 0 ? "" : " " + Text(Tree.iGroup) + "/" + Text(Tree.iLine) + ":" + Text(Tree.iSkill);
		}
	}

	this->Check("Cây bậc 4", iTaken > 0, std::string(s_szClass[this->m_iWantedClass]) + ": đã cộng " + Text(iSpent) + " điểm, " + Text(iTaken) + "/" + Text(iLines) + " ô; chưa có:" + strLeft);
	return iSpent;
}

void CBot::MasterLab(std::vector<int>& Dummies, const std::string& strWeapon)
{
	std::string strNote;

	for (auto& Pair : g_World.m_Skills)	// a master skill needs its base skill
	{
		if (Pair.second.iUseType == 0 && Pair.second.iClass[this->m_iWantedClass] != 0 && Pair.second.bSiege == false && Pair.second.strHandlers != "None")
		{
			this->LearnSkill(Pair.first, strNote);
		}
	}

	int iSpent = this->SpendMaster(3000);
	int iKnown = 0, iTaken = 0;
	std::string strLeft;

	for (const WORLD_MASTER& Master : g_World.m_Masters)
	{
		if (Master.iClass == this->m_iWantedClass)
		{
			iKnown++;
			iTaken += this->m_Master[Master.iSkill] > 0;
			strLeft += this->m_Master[Master.iSkill] > 0 ? "" : " " + Text(Master.iSkill);
		}
	}

	this->Check("Cây Master: cả cây", iTaken > 0, std::string(s_szClass[this->m_iWantedClass]) + ": đã cộng " + Text(iSpent) + " điểm, " + Text(iTaken) + "/" + Text(iKnown) + " skill; chưa có:" + strLeft);
	this->SpendTree4();
	this->MeasurePlain(strWeapon, Dummies);
	std::vector<int> Skills = this->m_Skills;
	std::sort(Skills.begin(), Skills.end());

	for (int iSkill : Skills)
	{
		std::map<int, WORLD_SKILL>::const_iterator It = g_World.m_Skills.find(iSkill);

		if (It == g_World.m_Skills.end() || It->second.iUseType == 0 || It->second.iUseType == 14 || It->second.bSiege || (iSkill >= 67 && iSkill <= 72) || It->second.strHandlers == "None" || It->second.strHandlers.empty() || (g_Config.Skip.empty() == false && g_Config.Skip.count(iSkill) == 0))
		{
			continue;
		}

		std::string strOther = strWeapon;
		int iBase = BaseSkill(iSkill);
		bool bOther = false;

		if (iBase == 1502)
		{
			bOther = this->HoldWeapon(0, strOther, 0) && this->HoldShield();
		}
		else if (iBase == 2014 || iBase == 2015 || iBase == 2016)
		{
			bOther = this->HoldWeapon(0, strOther, iBase == 2016 ? -1 : iBase == 2014, iBase == 2016 ? 5 : 0);
		}

		this->TrySkill(iSkill, strOther, Dummies);

		if (bOther)
		{
			this->HoldWeapon(0, strOther);
		}
	}

	WriteRows();
	this->Say("thử xong cây Master của " + std::string(s_szClass[this->m_iWantedClass]));
}

// ---------------------------------------------------------------- skills in the daily life of a bot

// a skill for the next fights, a new one from time to time; 0: the plain attack
int CBot::ChooseSkill()
{
	if ((int)(GetTickCount() - this->m_dwNextSkill) < 0 && (this->m_iFightSkill == 0 || this->HasSkill(this->m_iFightSkill)))
	{
		return this->m_iFightSkill;
	}

	if (this->m_iFightSkill != 0 && this->m_iFightCasts >= 6)	// what the last one did
	{
		const WORLD_SKILL& Skill = g_World.m_Skills[this->m_iFightSkill];
		int iHits = 0;
		__int64 i64Sum = 0;

		for (const HIT& Hit : this->m_Hits)
		{
			iHits += (Hit.iDamage > 0) ? 1 : 0;
			i64Sum += Hit.iDamage;
		}

		// nobody in reach of a blow in the waiting room of Chaos Castle
		bool bMeasured = iHits > 0 || (g_World.MapName(this->m_iMap).find("Chaos") == std::string::npos && (this->m_iWantedClass != 2 || this->NeedsAmmo() == false));

		if (bMeasured)	// a bow without arrows says nothing about the skill
		this->Check("Skill: đánh thật", iHits > 0, std::string(s_szClass[this->m_iWantedClass]) + " level " + Text(this->m_iLevel) + ", " + Skill.strName + " (" + Text(this->m_iFightSkill) + "): " + Text(this->m_iFightCasts) + " lần, " + Text(iHits) +
			" hit, trung bình " + Num(iHits ? i64Sum / iHits : 0));

		if (iHits == 0 && bMeasured)
		{
			this->m_BadSkills.insert(this->m_iFightSkill);
		}
	}

	this->m_dwNextSkill = GetTickCount() + 45000;
	this->m_iFightSkill = this->m_iFightCasts = 0;
	this->m_Hits.clear();
	std::vector<int> Good;
	bool bCaster = this->HasSkill(17);

	for (int iSkill : this->m_Skills)
	{
		std::map<int, WORLD_SKILL>::const_iterator It = g_World.m_Skills.find(iSkill);

		if (It == g_World.m_Skills.end() || iSkill == 17 || iSkill == 40 || this->m_BadSkills.count(iSkill) || (It->second.iUseType != 0 && It->second.iUseType != 4) || (It->second.iDamageType != 1 && It->second.iDamageType != 2) ||
			(this->m_iWantedClass == 3 && It->second.iDamageType != 1 && RandomInt(0, 3) != 0) ||	// his points are in strength: mostly sword skills
			It->second.bSiege || It->second.strHandlers == "None" || It->second.strHandlers.empty() || It->second.iDistance < (bCaster ? 5 : 2) || It->second.iDelay > 1500 || It->second.iMana * 4 > this->m_iMana || It->second.iAG * 2 > this->m_iAG || It->second.iReqEne > this->m_iStats[3])
		{
			continue;
		}

		static const std::set<int> s_No = { 44, 45, 46, 57, 73, 74, 269, 275, 60, 62, 76, 49, 56, 2028 };	// siege skills, mounts, the long spear, the charge

		if (s_No.count(BaseSkill(iSkill)) == 0)
		{
			Good.push_back(iSkill);
		}
	}

	if (Good.empty() == false && RandomInt(0, 9) != 0)
	{
		this->m_iFightSkill = Good[RandomInt(0, (int)Good.size() - 1)];
	}

	return this->m_iFightSkill;
}

// the scrolls and orbs on sale that this character can read now
void CBot::LearnSkills(bool bOnlyBag)
{
	for (const auto& Book : s_Books)
	{
		std::map<int, WORLD_SKILL>::const_iterator It = g_World.m_Skills.find(Book.iSkill);
		int iType = ITEMGET(Book.iGroup, Book.iIndex);

		bool bStronger = false;	// a skill of the master tree has taken the place of this one

		for (int iSkill : this->m_Skills)
		{
			bStronger = bStronger || BaseSkill(iSkill) == Book.iSkill;
		}

		std::map<int, std::pair<int, int>>::const_iterator Need = g_World.m_SkillNeeds.find(Book.iSkill);
		std::map<int, int>::const_iterator Points = (Need != g_World.m_SkillNeeds.end()) ? this->m_Master.find(Need->second.first) : this->m_Master.end();

		if (Need != g_World.m_SkillNeeds.end() && (Points == this->m_Master.end() || Points->second < Need->second.second))	// CMagicDamage::IsRequireSkill
		{
			continue;
		}

		if (It == g_World.m_Skills.end() || bStronger || this->m_NoBook.count(Book.iSkill) || It->second.iClass[this->m_iWantedClass] == 0 || It->second.iClass[this->m_iWantedClass] > this->Evolution() || g_World.m_Items[iType].iClass[this->m_iWantedClass] > this->Evolution() ||
			this->m_iLevel < max(It->second.iReqLevel, g_World.m_Items[iType].iReqLevel) || this->m_iStats[3] < max(It->second.iReqEne, g_World.m_Items[iType].iReqEne) || this->m_iStats[0] < g_World.m_Items[iType].iReqStr || this->m_iStats[1] < g_World.m_Items[iType].iReqDex ||
			this->m_iStats[4] < g_World.m_Items[iType].iReqCmd)
		{
			continue;
		}

		int iPos = this->FindBagItem(iType);	// found on the way

		if (iPos < 12 && bOnlyBag)
		{
			continue;
		}

		for (size_t i = 0; i < g_World.m_Shops.size() && iPos < 0 && this->m_iMoney > 300000; i++)
		{
			const WORLD_SHOP& Shop = g_World.m_Shops[i];

			if ((Shop.iMap == 0 || Shop.iMap == 2 || Shop.iMap == 3 || Shop.iMap == 51) && Shop.strFile.find("Tester") == std::string::npos && this->BuyFrom(Shop, iType, Book.iLevel))
			{
				iPos = this->FindBagItem(iType);
			}
		}

		if (iPos < 12)
		{
			this->m_NoBook.insert(Book.iSkill);	// not on sale or too expensive: again after the next login
			continue;
		}

		PMSG_USEITEM Use{};
		Use.inventoryPos = iPos;
		this->Pace();
		this->Send(Use, C2S_USE_ITEM);
		bool bLearned = this->WaitFor([&] { return this->HasSkill(Book.iSkill); }, 3000);
		this->m_NoBook.insert(Book.iSkill);
		this->Check("Skill: học từ sách", bLearned, std::string(s_szClass[this->m_iWantedClass]) + " level " + Text(this->m_iLevel) + ", năng lượng " + Text(this->m_iStats[3]) + ": " + g_World.ItemName(iType) + " -> " + It->second.strName + (bLearned ? "" : ". Đang có " + Text((int)this->m_Skills.size()) + " skill. " + this->m_strLastNotice));
	}
}
