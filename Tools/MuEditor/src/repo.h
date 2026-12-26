// Regras de negocio: conta online, senha, inventario, bau, serial, busca de itens, duplicados, GremoryCase.
#pragma once
#include "source.h"
#include "item.h"
#include "gamedata.h"
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

namespace mu
{
struct AccountRef { wstring id; bool online = false; wstring info; };

struct FoundItem
{
	wstring account, character;		// character vazio = bau
	int slot = 0;
	Item item;
};

struct ItemQuery
{
	int type = -1;			// -1 = qualquer
	int minLevel = 0;
	bool excellentOnly = false, ancientOnly = false;
	unsigned long long serial = 0;
};

class Repo
{
public:
	Source * src = nullptr;
	const Config * cfg = nullptr;

	bool Fail(const wstring & msg) { m_error = msg; src->Emit(false, msg); return false; }

	const wstring & error() const { return m_error.empty() ? src->error : m_error; }

	// ---------------------------------------------------------- contas
	bool IsOnline(const wstring & account)
	{
		Row r;
		return src->One(ACC, L"MEMB_STAT", { { L"memb___id", account } }, r) && GetInt(r, L"ConnectStat") != 0;
	}

	std::set<wstring> OnlineSet()
	{
		std::set<wstring> s;
		Table t;
		if (src->Select(ACC, L"MEMB_STAT", { { L"ConnectStat", L"1" } }, {}, L"", 0, t))
			for (size_t i = 0; i < t.size(); ++i) s.insert(Lower(Get(t.row(i), L"memb___id")));
		return s;
	}

	bool SearchAccounts(const wstring & text, std::vector<AccountRef> & out)
	{
		Clear();
		out.clear();
		const std::set<wstring> online = OnlineSet();
		std::set<wstring> seen;
		auto add = [&](const wstring & id, const wstring & info)
		{
			if (id.empty() || !seen.insert(Lower(id)).second) return;
			out.push_back({ id, online.count(Lower(id)) != 0, info });
		};

		std::vector<Filter> any;
		if (!text.empty()) any = { { L"memb___id", text }, { L"mail_addr", text }, { L"memb_name", text } };
		Table t;
		if (!src->Select(ACC, L"MEMB_INFO", {}, any, L"memb___id", 500, t)) return false;
		for (size_t i = 0; i < t.size(); ++i) add(Get(t.row(i), L"memb___id"), L"");

		if (!text.empty())
		{
			// por nome de personagem
			if (src->Select(CHR, L"Character", {}, { { L"Name", text } }, L"", 100, t))
				for (size_t i = 0; i < t.size(); ++i) add(Get(t.row(i), L"AccountID"), L"nhân vật " + Get(t.row(i), L"Name"));
			// por IP
			if (src->Select(ACC, L"MEMB_STAT", {}, { { L"IP", text } }, L"", 100, t))
				for (size_t i = 0; i < t.size(); ++i) add(Get(t.row(i), L"memb___id"), L"IP " + Get(t.row(i), L"IP"));
		}
		return true;
	}

	static Bytes Hash(const wchar_t * alg, const std::string & data)
	{
		Bytes out;
		BCRYPT_ALG_HANDLE h = nullptr;
		if (BCryptOpenAlgorithmProvider(&h, alg, nullptr, 0) != 0) return out;
		DWORD len = 0, got = 0;
		BCryptGetProperty(h, BCRYPT_HASH_LENGTH, (PUCHAR)&len, sizeof(len), &got, 0);
		out.resize(len);
		BCRYPT_HASH_HANDLE hh = nullptr;
		if (BCryptCreateHash(h, &hh, nullptr, 0, nullptr, 0, 0) == 0)
		{
			BCryptHashData(hh, (PUCHAR)data.data(), (ULONG)data.size(), 0);
			BCryptFinishHash(hh, out.data(), len, 0);
			BCryptDestroyHash(hh);
		}
		BCryptCloseAlgorithmProvider(h, 0);
		return out;
	}

	// valor de memb__pwd conforme PasswordEncryptType do DataServer (texto, ou hexadecimal se a coluna for binaria)
	bool PasswordValue(const wstring & account, const wstring & password, wstring & out)
	{
		Clear();
		if (password.empty() || password.size() > 20) return Fail(L"Mật khẩu phải dài từ 1 đến 20 ký tự.");
		std::vector<Column> cols;
		src->Schema(ACC, L"MEMB_INFO", cols);
		for (const Column & c : cols)
		{
			if (_wcsicmp(c.name.c_str(), L"memb__pwd") == 0 && c.isBinary() != (cfg->passwordType == PW_SHA256))
				return Fail(L"Cột memb__pwd không khớp với PasswordEncryptType=" + ToStr(cfg->passwordType) + L". Hãy kiểm tra config.ini của DataServer.");
		}
		const std::string pw = Narrow(password, CP_ACP);
		switch (cfg->passwordType)
		{
		case PW_NONE:
			out = password;
			return true;
		case PW_MD5:
		{
			const Bytes d = Hash(BCRYPT_MD5_ALGORITHM, pw);
			out = Lower(Hex(d.data(), d.size()));
			return true;
		}
		case PW_SHA256:
		{
			const Bytes d = Hash(BCRYPT_SHA256_ALGORITHM, pw + Narrow(account, CP_ACP) + Narrow(cfg->passwordSalt, CP_ACP));
			out = Hex(d.data(), d.size());
			return true;
		}
		default:
			return Fail(L"PasswordEncryptType 1 (WZ_MD5) cần DLL của SQL: hãy đổi mật khẩu qua website hoặc SQL.");
		}
	}

	bool SetPassword(const wstring & account, const wstring & password)
	{
		wstring value;
		if (!PasswordValue(account, password, value)) return false;
		return src->Update(ACC, L"MEMB_INFO", { { L"memb___id", account } }, { { L"memb__pwd", value } }, {}, nullptr);
	}

	static bool ValidName(const wstring & s, size_t min, size_t max)
	{
		if (s.size() < min || s.size() > max) return false;
		return std::all_of(s.begin(), s.end(), [](wchar_t c) { return iswalnum(c) || c == L'_'; });
	}

	bool CreateAccount(const wstring & id, const wstring & password, const wstring & mail)
	{
		Clear();
		if (!ValidName(id, 4, 10)) return Fail(L"Tên tài khoản: 4 đến 10 chữ cái hoặc số.");
		Row exists;
		if (src->One(ACC, L"MEMB_INFO", { { L"memb___id", id } }, exists)) return Fail(L"Tài khoản này đã tồn tại.");
		wstring value;
		if (!PasswordValue(id, password, value)) return false;
		Row r = { { L"memb___id", id }, { L"memb__pwd", value }, { L"memb_name", id }, { L"sno__numb", L"1111111111111" },
			{ L"bloc_code", L"0" }, { L"ctl1_code", L"0" } };
		if (!mail.empty()) r[L"mail_addr"] = mail;
		return src->Insert(ACC, L"MEMB_INFO", r);
	}

	// grava (ou cria) a linha 1:1 de uma conta (AccountCharacter, T_InGameShop_Point, IGC_VIPSystem)
	bool Upsert(DbId db, const wstring & table, const wstring & keyCol, const wstring & key, const Row & set, const std::set<wstring> & nulls,
		const Row & old, const Row & defaults)
	{
		Clear();
		if (set.empty() && nulls.empty()) return true;
		Row current;
		if (src->One(db, table, { { keyCol, key } }, current))
		{
			// the form was loaded before the row existed and the server created it since then (login of a new account): a row that
			// still has the default values holds nothing to lose
			bool fresh = old.empty();
			for (const auto & kv : set)
			{
				const auto d = defaults.find(kv.first);
				fresh = fresh && d != defaults.end() && ToInt(Get(current, kv.first)) == ToInt(d->second);
			}
			return src->Update(db, table, { { keyCol, key } }, set, nulls, fresh ? &current : &old);
		}
		Row r = defaults;
		for (const auto & kv : set) r[kv.first] = kv.second;
		r[keyCol] = key;
		std::vector<Column> cols;	// descarta padroes de colunas que este banco nao tem
		src->Schema(db, table, cols);
		for (auto it = r.begin(); it != r.end();)
		{
			const bool known = cols.empty() || std::any_of(cols.begin(), cols.end(), [&](const Column & c) { return _wcsicmp(c.name.c_str(), it->first.c_str()) == 0; });
			it = known ? std::next(it) : r.erase(it);
		}
		return src->Insert(db, table, r);
	}

	// ---------------------------------------------------------- personagens
	bool Characters(const wstring & account, std::vector<Row> & out)
	{
		Table t;
		out.clear();
		if (!src->Select(CHR, L"Character", { { L"AccountID", account } }, {}, L"Name", 50, t)) return false;
		for (size_t i = 0; i < t.size(); ++i) out.push_back(t.row(i));
		return true;
	}

	bool GuardOffline(const wstring & account)
	{
		Clear();
		if (IsOnline(account))
			return Fail(L"Tài khoản " + account + L" đang ONLINE. Server sẽ ghi đè thay đổi khi người chơi thoát. Hãy yêu cầu thoát game rồi thử lại.");
		return true;
	}

	bool SaveCharacter(const wstring & account, const wstring & name, const Row & set, const std::set<wstring> & nulls, const Row & old)
	{
		if (!GuardOffline(account)) return false;
		return src->Update(CHR, L"Character", { { L"Name", name }, { L"AccountID", account } }, set, nulls, &old);
	}

	bool SaveInventory(const wstring & account, const wstring & name, const Row & old, const std::vector<Item> & items)
	{
		const Bytes blob = EncodeItems(items, FromHex(Get(old, L"Inventory")));
		return SaveCharacter(account, name, { { L"Inventory", Hex(blob.data(), blob.size(), blob.size()) } }, {}, old);
	}

	bool SaveMagic(const wstring & account, const wstring & name, const Row & old, const std::vector<Magic> & list)
	{
		const Bytes blob = EncodeMagic(list, FromHex(Get(old, L"MagicList")).size());
		return SaveCharacter(account, name, { { L"MagicList", Hex(blob.data(), blob.size(), blob.size()) } }, {}, old);
	}

	// ---------------------------------------------------------- quick GM actions
	// character name first, then account name; 'selected' = index of the character that was typed
	bool FindPlayer(const wstring & text, wstring & account, std::vector<Row> & chars, int & selected)
	{
		Clear();
		selected = 0;
		Row r;
		if (src->One(CHR, L"Character", { { L"Name", text } }, r)) account = Get(r, L"AccountID");
		else if (src->One(ACC, L"MEMB_INFO", { { L"memb___id", text } }, r)) account = Get(r, L"memb___id");
		else return false;
		Characters(account, chars);
		for (size_t i = 0; i < chars.size(); ++i)
			if (_wcsicmp(Get(chars[i], L"Name").c_str(), text.c_str()) == 0) selected = (int)i;
		return true;
	}

	// the server needs both: T_GMSystem (command mask, future Expiry) and Character.CtlCode 8 or 32.
	// CtlCode 32 is required by /item (GMMng.cpp); the masks are the GM_COMMAND_* bits of GameServer/user.h
	enum { GM_CTL_HELPER = 8, GM_CTL_FULL = 32, GM_MASK_ALL = 0x3FF, GM_MASK_ITEM_CREATE = 0x20 };

	bool GrantGm(const wstring & account, const wstring & name, bool full, int days)
	{
		if (days < 1 || days > 3650) return Fail(L"Thời hạn GM phải từ 1 đến 3650 ngày.");
		if (!GuardOffline(account)) return false;
		Row c, old;
		if (!src->One(CHR, L"Character", { { L"Name", name }, { L"AccountID", account } }, c)) return Fail(L"Không tìm thấy nhân vật " + name + L".");
		if ((GetInt(c, L"CtlCode") & 3) != 0) return Fail(L"Nhân vật " + name + L" đang bị khóa. Hãy đổi Loại nhân vật về Bình thường trước.");
		src->One(CHR, L"T_GMSystem", { { L"Name", name } }, old);
		const Row set = { { L"AuthorityMask", ToStr(full ? GM_MASK_ALL : GM_MASK_ALL & ~GM_MASK_ITEM_CREATE) },
			{ L"Expiry", TimeStamp(L"%Y-%m-%dT00:00:00", time(nullptr) + (time_t)days * 86400) } };
		if (!Upsert(CHR, L"T_GMSystem", L"Name", name, set, {}, old, {})) return false;
		return SaveCharacter(account, name, { { L"CtlCode", ToStr(full ? GM_CTL_FULL : GM_CTL_HELPER) } }, {}, c);
	}

	bool RevokeGm(const wstring & account, const wstring & name)
	{
		if (!GuardOffline(account)) return false;
		Row c, old;
		if (!src->One(CHR, L"Character", { { L"Name", name }, { L"AccountID", account } }, c)) return Fail(L"Không tìm thấy nhân vật " + name + L".");
		const long long ctl = GetInt(c, L"CtlCode");
		const bool listed = src->One(CHR, L"T_GMSystem", { { L"Name", name } }, old), marked = (ctl & (GM_CTL_HELPER | GM_CTL_FULL)) != 0;
		if (!listed && !marked) return Fail(name + L" không có quyền GM.");
		if (listed && !src->Delete(CHR, L"T_GMSystem", { { L"Name", name } })) return false;
		return !marked || SaveCharacter(account, name, { { L"CtlCode", ToStr(ctl & ~(long long)(GM_CTL_HELPER | GM_CTL_FULL)) } }, {}, c);
	}

	wstring GmStatus(const wstring & name)
	{
		Row c, g;
		src->One(CHR, L"Character", { { L"Name", name } }, c);
		const bool listed = src->One(CHR, L"T_GMSystem", { { L"Name", name } }, g);
		const long long ctl = GetInt(c, L"CtlCode");
		const bool marked = (ctl & (GM_CTL_HELPER | GM_CTL_FULL)) != 0;
		if (!listed && !marked) return L"Không phải GM";
		const wstring until = Get(g, L"Expiry").substr(0, 10);
		if (!listed || !marked || GetInt(g, L"AuthorityMask") == 0) return L"Thiết lập GM chưa đủ nên chưa có hiệu lực. Hãy cấp lại.";
		if (until.empty() || until <= TimeStamp(L"%Y-%m-%d")) return L"Quyền GM đã hết hạn ngày " + until;
		return wstring((ctl & GM_CTL_FULL) ? L"GM toàn quyền" : L"GM hỗ trợ") + L", hết hạn ngày " + until;
	}

	// login (DataServer/Sprotocol.cpp): BanType 0 = until BanTimeConvert (UTC seconds), BanType 1 = permanent, the time is ignored
	bool BanAccount(const wstring & account, int days)
	{
		Clear();
		if (days < 0 || days > 3650) return Fail(L"Số ngày khóa phải từ 0 (vĩnh viễn) đến 3650.");
		Row old;
		src->One(ACC, L"IGC_AccountBan", { { L"AccountID", account } }, old);
		const long long until = days == 0 ? 0 : (long long)time(nullptr) + days * 86400LL;
		return Upsert(ACC, L"IGC_AccountBan", L"AccountID", account,
			{ { L"BanType", days == 0 ? L"1" : L"0" }, { L"BanTimeConvert", ToStr(until) } }, {}, old, { { L"BanReason", L"1" } });
	}

	bool UnbanAccount(const wstring & account)
	{
		Clear();
		Row old;
		if (!src->One(ACC, L"IGC_AccountBan", { { L"AccountID", account } }, old))
			return Fail(L"Tài khoản " + account + L" không nằm trong danh sách khóa.");
		return src->Delete(ACC, L"IGC_AccountBan", { { L"AccountID", account } });
	}

	wstring BanStatus(const wstring & account)
	{
		Row b, m;
		wstring text = L"Không bị khóa";
		if (src->One(ACC, L"IGC_AccountBan", { { L"AccountID", account } }, b))
		{
			const long long until = GetInt(b, L"BanTimeConvert");
			if (GetInt(b, L"BanType") == 1) text = L"ĐANG BỊ KHÓA VĨNH VIỄN";
			else if (GetInt(b, L"BanType") == 0 && until > (long long)time(nullptr)) text = L"Đang bị khóa đến " + TimeStamp(L"%d/%m/%Y %H:%M", (time_t)until);
		}
		if (src->One(ACC, L"MEMB_INFO", { { L"memb___id", account } }, m) && GetInt(m, L"bloc_code") != 0)
			text += L"   (trạng thái tài khoản cũng đang là BỊ KHÓA, sửa ở trang Tài khoản)";
		return text;
	}

	// VIP of an account (IGC_VIPSystem, read by VIPSystem_CheckAccount). Type 0 or an empty date takes the VIP away
	bool SetVip(const wstring & account, long long type, const wstring & until, const Row & old)
	{
		Clear();
		Row current;
		const bool has = src->One(ACC, L"IGC_VIPSystem", { { L"AccountID", account } }, current);
		if (type == 0 && until.empty()) return !has || src->Delete(ACC, L"IGC_VIPSystem", { { L"AccountID", account } });
		if (type < 1 || type > 4) return Fail(L"Loại VIP phải từ 1 đến 4. Muốn bỏ VIP thì để loại là 0 và xóa ngày.");
		int y = 0, m = 0, d = 0, h = 0, n = 0;
		const int read = swscanf(until.c_str(), L"%4d-%2d-%2d %2d:%2d", &y, &m, &d, &h, &n);
		if ((until.size() != 10 && until.size() != 16) || (read != 3 && read != 5) || y < 2000 || m < 1 || m > 12 || d < 1 || d > 31 || h > 23 || n > 59)
			return Fail(L"Ngày hết VIP phải ghi dạng NNNN-TT-NN GG:PP, ví dụ 2027-01-31 23:59.");
		return Upsert(ACC, L"IGC_VIPSystem", L"AccountID", account, { { L"VIPType", ToStr(type) }, { L"ExpireDate", IsoDate(until) } }, {}, old, {});
	}

	bool AddCoins(const wstring & account, bool goblin, long long delta)
	{
		Clear();
		const wchar_t * column = goblin ? L"GoblinPoint" : L"WCoin";
		Row old;
		src->One(ACC, L"T_InGameShop_Point", { { L"AccountID", account } }, old);
		const long long now = GetInt(old, column), after = now + delta;
		if (after < 0) return Fail(L"Không đủ coin để trừ: hiện chỉ có " + ToStr(now) + L".");
		if (after > 2000000000LL) return Fail(L"Vượt quá giới hạn 2.000.000.000.");
		return Upsert(ACC, L"T_InGameShop_Point", L"AccountID", account, { { column, ToStr(after) } }, {}, old,
			{ { L"WCoin", L"0" }, { L"GoblinPoint", L"0" } });
	}

	// Zen, Ruud and WCoin of a character ready for testing (Promote in promote.h)
	enum { TEST_ZEN = 1900000000, TEST_RUUD = 1000000, TEST_WCOIN = 1000000 };

	// Data\\Scripts\\Misc\\ExpCalc.lua SetExpTable_Normal: the experience that ends the level
	static long long NormalExp(long long level)
	{
		const long long over = level > 255 ? level - 255 : 0;
		return 10 * level * level * (level + 9) + (over ? 1000 * over * over * (over + 9) : 0);
	}

	// Data\\Scripts\\Misc\\ExpCalc.lua SetExpTable_Master: the experience up to the master level; the server keeps the part of one level
	static double MasterExpSum(int master, int maxNormal)
	{
		if (master <= 0) return 0;
		const double t = master + maxNormal;
		if (master > 400)
		{
			const double first = MasterExpSum(400, maxNormal);
			if (master >= 1200) return first + 1026586760718480.0 + (t - 1600) * 22500000000000.0 + 35500000000.0 * ((t - 1601) * (t - 1600) / 2);
			if (master >= 1150) return first + 396271760718481.0 + (t - 1550) * 6300000000000.0 + (5200000000.0 * (t - 1551) * (t - 1550) / 2) * (49 + (t - 1550)) * 0.5;
			if (master >= 1050)
			{
				const double n = (t - 1450) * (t - 1449) / 2;
				return first + 197413333648350.0 + (t - 1450) * 753724359459.0 + 1500000000.0 * n + 150001.0 * n * pow(n, 1.4);
			}
			const double base = first + (t - 800) * 19024359459.0 + 300000000.0 * (t - 801) * ((t - 800) / 2);
			return master >= 600 ? base + 1200000000.0 * (t - 999) * ((t - 1000) / 2) : base;
		}
		const double base = ((9 + t) * t * t * 10 + (9 + (t - 255)) * (t - 255) * (t - 255) * 1000 - 3892250000.0) / 2;
		if (master > 370) return base * (1 + 1.2 * pow(t - (600 - 0.3 * ((t - 770) * (t - 770))), 2) / 100000);
		if (master > 200) return base * (1 + 1.2 * pow(t - 600, 2) / 100000);
		return base;
	}

	static long long MasterNextExp(int master, int maxNormal, int maxMaster)
	{
		return master < 0 || master >= maxMaster ? 0 : (long long)MasterExpSum(master + 1, maxNormal) - (long long)MasterExpSum(master, maxNormal);
	}

	// ---------------------------------------------------------- bau
	bool LoadWarehouse(const wstring & account, Row & row)
	{
		Clear();
		row.clear();
		return src->One(CHR, L"warehouse", { { L"AccountID", account } }, row);
	}

	bool SaveWarehouse(const wstring & account, const Row & old, bool exists, const std::vector<Item> & items, const wstring & money)
	{
		if (!GuardOffline(account)) return false;
		if (GetInt(old, L"WHOpen") != 0) return Fail(L"Kho đang được đánh dấu là mở (WHOpen=1). Hãy vào rồi thoát nhân vật, hoặc dùng trang Bảo trì.");
		const Bytes blob = EncodeItems(items, FromHex(Get(old, L"Items")));
		Row set = { { L"Items", Hex(blob.data(), blob.size(), blob.size()) }, { L"Money", money } };
		if (exists) return src->Update(CHR, L"warehouse", { { L"AccountID", account } }, set, {}, &old);
		set[L"AccountID"] = account;
		set[L"WHOpen"] = L"0";
		return src->Insert(CHR, L"warehouse", set);
	}

	// a siege registration; SEQ_NUM is numbered by the database when it is an identity column
	bool AddSiegeGuild(const wstring & group, const wstring & guild, long long marks)
	{
		Clear();
		Row r = { { L"MAP_SVR_GROUP", group }, { L"REG_SIEGE_GUILD", guild }, { L"REG_MARKS", ToStr(marks) }, { L"IS_GIVEUP", L"0" } };
		std::vector<Column> cols;
		src->Schema(CHR, L"MuCastle_REG_SIEGE", cols);
		if (std::none_of(cols.begin(), cols.end(), [](const Column & c) { return c.identity && _wcsicmp(c.name.c_str(), L"SEQ_NUM") == 0; }))
		{
			Table t;
			long long seq = 0;
			if (src->Select(CHR, L"MuCastle_REG_SIEGE", { { L"MAP_SVR_GROUP", group } }, {}, L"", 200, t))
				for (size_t i = 0; i < t.size(); ++i) seq = std::max(seq, GetInt(t.row(i), L"SEQ_NUM"));
			r[L"SEQ_NUM"] = ToStr(seq + 1);
		}
		return src->Insert(CHR, L"MuCastle_REG_SIEGE", r);
	}

	bool NewSerial(Item & item)
	{
		Clear();
		const long long s = src->NextSerial();
		if (s <= 0) { src->Emit(false, L"Serial của item: " + src->error); return false; }
		item.setSerial((unsigned long long)s);
		return true;
	}

	// ---------------------------------------------------------- varredura de itens
	bool ScanItems(const std::function<void(const FoundItem &)> & fn)
	{
		Clear();
		Table t;
		if (!src->Select(CHR, L"Character", {}, {}, L"", 0, t)) return false;
		for (size_t i = 0; i < t.size(); ++i)
		{
			const Row r = t.row(i);
			Visit(Get(r, L"AccountID"), Get(r, L"Name"), Get(r, L"Inventory"), INVENTORY_SLOTS, fn);
		}
		if (!src->Select(CHR, L"warehouse", {}, {}, L"", 0, t)) return false;
		for (size_t i = 0; i < t.size(); ++i)
		{
			const Row r = t.row(i);
			Visit(Get(r, L"AccountID"), L"", Get(r, L"Items"), WAREHOUSE_SLOTS, fn);
		}
		return true;
	}

	bool FindItems(const ItemQuery & q, std::vector<FoundItem> & out, size_t max = 2000)
	{
		out.clear();
		return ScanItems([&](const FoundItem & f)
		{
			const Item & it = f.item;
			if (out.size() >= max) return;
			if (q.type >= 0 && it.type() != q.type) return;
			if (it.level() < q.minLevel) return;
			if (q.excellentOnly && it.excellent() == 0) return;
			if (q.ancientOnly && it.ancient() == 0) return;
			if (q.serial != 0 && it.serial() != q.serial) return;
			out.push_back(f);
		});
	}

	// mesmo serial em dois lugares = item clonado (serial 0 e -1 nao contam)
	bool FindDuplicates(std::vector<std::vector<FoundItem>> & out)
	{
		std::map<unsigned long long, std::vector<FoundItem>> bySerial;
		const bool ok = ScanItems([&](const FoundItem & f)
		{
			const unsigned long long s = f.item.serial();
			if (s != 0 && s != ~0ULL && (s & 0xFFFFFFFFULL) != 0xFFFFFFFFULL) bySerial[s].push_back(f);
		});
		out.clear();
		for (const auto & kv : bySerial)
			if (kv.second.size() > 1) out.push_back(kv.second);
		return ok;
	}

	// ---------------------------------------------------------- GremoryCase (entrega item mesmo com a conta online)
	bool GiveGremory(const wstring & account, const wstring & name, int storage, const Item & it, int receiveDays, int itemDays)
	{
		Clear();
		if (it.empty()) return Fail(L"Hãy chọn một item.");
		const long long serial = src->NextGremorySerial();
		if (serial <= 0) { src->Emit(false, L"Serial của GremoryCase: " + src->error); return false; }
		const long long now = (long long)time(nullptr);
		const long long recvEnd = now + (long long)receiveDays * 86400;
		const long long itemEnd = itemDays > 0 ? now + (long long)itemDays * 86400 : 0;

		// byte 10: bonus em item com socket, harmony nos outros
		bool socketItem = false;
		for (int i = 0; i < 5; ++i) socketItem = socketItem || it.socket(i) != 0xFF;
		const int bonus = socketItem ? (it.harmony() == 0 ? 255 : it.harmony()) : 255;
		const int harmony = socketItem ? 0 : it.harmony();

		// the columns IGC_GremoryCaseInsert fills; the dates are unix times, ItemExpireDate 0 = permanent
		Row r = {
			{ L"AccountID", account }, { L"Name", name }, { L"StorageType", ToStr(storage) }, { L"RewardSource", L"100" },
			{ L"ItemType", ToStr(it.group()) }, { L"ItemIndex", ToStr(it.index()) }, { L"ItemLevel", ToStr(it.level()) },
			{ L"ItemDur", ToStr(it.durability()) }, { L"ItemSkill", ToStr(it.skill()) }, { L"ItemLuck", ToStr(it.luck()) }, { L"ItemOpt", ToStr(it.option()) },
			{ L"ItemSet", ToStr(it.ancient()) }, { L"NewOpt", ToStr(it.excellent()) }, { L"ItemBonus", ToStr(bonus) },
			{ L"SocketOpt1", ToStr(it.socket(0)) }, { L"SocketOpt2", ToStr(it.socket(1)) }, { L"SocketOpt3", ToStr(it.socket(2)) },
			{ L"SocketOpt4", ToStr(it.socket(3)) }, { L"SocketOpt5", ToStr(it.socket(4)) }, { L"ItemOptEx", it.option380() ? L"128" : L"0" },
			{ L"ItemJoH", ToStr(harmony) }, { L"OptSlot1", L"255" }, { L"OptSlot2", L"255" }, { L"OptSlot3", L"255" },
			{ L"UsedFlag", L"0" }, { L"Serial", ToStr(serial) }, { L"ItemSerial", L"0" },
			{ L"RecvExpirePeriod", ToStr((long long)receiveDays * 86400) }, { L"ItemExpirePeriod", ToStr((long long)itemDays * 86400) },
			{ L"ReceiveDate", ToStr(now) }, { L"ExpireDate", ToStr(recvEnd) }, { L"ItemExpireDate", ToStr(itemEnd) } };
		return src->Insert(CHR, L"IGC_GremoryCase", r);
	}

private:
	static void Visit(const wstring & account, const wstring & name, const wstring & hex, int slots, const std::function<void(const FoundItem &)> & fn)
	{
		if (hex.empty()) return;
		const std::vector<Item> items = DecodeItems(FromHex(hex), slots);
		for (int i = 0; i < slots; ++i)
		{
			if (items[i].empty()) continue;
			FoundItem f;
			f.account = account;
			f.character = name;
			f.slot = i;
			f.item = items[i];
			fn(f);
		}
	}

	void Clear() { m_error.clear(); src->error.clear(); }
	wstring m_error;
};
}
