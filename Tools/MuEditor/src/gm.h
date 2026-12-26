// Quick GM actions: GM rights, timed / permanent account ban and coins, all through Repo (backup, log and read-only mode apply).
#pragma once
#include "app.h"
#include "kit.h"
#include "promote.h"

namespace mu
{
class GmPage : public Page
{
public:
	const wchar_t * Title() const override { return L"GM nhanh"; }

	void Build() override
	{
		search = Edit(ES_AUTOHSCROLL, L"Tên nhân vật hoặc tài khoản");
		find = Button(L"Tìm", [this] { Find(Trim(GetText(search))); }, 1);
		character = Combo();
		OnChange(character, [this] { app->character = Name(); Refresh(); });
		who = Label(L"Nhập tên nhân vật hoặc tài khoản rồi bấm Tìm.", false, theme::res.bold);

		hGm = Label(L"QUYỀN GM", false, theme::res.bold);
		sGm = Label(L"", false);
		lKind = Label(L"Loại GM");
		kind = Combo();
		FillCombo(kind, { L"Toàn quyền (gồm tạo vật phẩm)", L"Hỗ trợ (không tạo vật phẩm)" }, 1);
		lGmDays = Label(L"Thời hạn (ngày)");
		gmDays = Edit(ES_NUMBER | ES_AUTOHSCROLL);
		SetText(gmDays, L"365");
		grant = Button(L"Cấp quyền GM", [this] { Grant(); }, 1);
		revoke = Button(L"Gỡ quyền GM", [this] { Revoke(); }, 2);

		hBan = Label(L"KHÓA TÀI KHOẢN", false, theme::res.bold);
		sBan = Label(L"", false);
		lBanDays = Label(L"Số ngày khóa (0 = vĩnh viễn)");
		banDays = Edit(ES_NUMBER | ES_AUTOHSCROLL);
		SetText(banDays, L"1");
		ban = Button(L"Khóa tài khoản", [this] { Ban(); }, 2);
		unban = Button(L"Gỡ khóa", [this] { Unban(); });

		hCoin = Label(L"COIN", false, theme::res.bold);
		sCoin = Label(L"", false);
		lCoin = Label(L"Loại coin");
		coin = Combo();
		FillCombo(coin, { L"WCoin", L"Goblin Point" });
		lAmount = Label(L"Số lượng");
		amount = Edit(ES_NUMBER | ES_AUTOHSCROLL);
		add = Button(L"Cộng", [this] { Coins(1); }, 1);
		sub = Button(L"Trừ", [this] { Coins(-1); }, 2);
		hTest = Label(L"NHÂN VẬT TEST", false, theme::res.bold);
		sTest = Label(L"", false);
		lTest = Label(L"Lên bậc và level đã chọn, đủ điểm và nhiệm vụ class. Nâng thì kèm 1,9 tỷ zen, 1 triệu Ruud, 1 triệu WCoin. Hạ thì điểm được trả lại hết.");
		lTier = Label(L"Bậc class");
		tier = Combo();
		FillCombo(tier, { L"Bậc 1", L"Bậc 2 (từ level 220)", L"Bậc 3 (từ level 400)", L"Bậc 4 (từ level 800)", L"Bậc 5 (từ level 1200)" }, 2);
		OnChange(tier, [this] { TierLevel(); });
		lLevel = Label(L"Level (gồm master)");
		level = Edit(ES_NUMBER | ES_AUTOHSCROLL);
		SetText(level, L"400");
		test = Button(L"Đặt bậc và level", [this] { Prepare(); }, 1);
		lKit = Label(L"Bộ Bloodangel +13 (giáp, vũ khí, cánh) theo class, đưa vào túi đồ. Cần class bậc 3: nâng ở mục trên rồi vào game cộng điểm.");
		kit = Button(L"Cấp đồ theo class", [this] { Gear(); }, 1);
		note = Label(L"Mọi thao tác đều sao lưu dữ liệu cũ trước và ghi vào MuEditor.log. Khôi phục ở trang Bảo trì.");
	}

	void Reset() override
	{
		if (!built) return;
		account.clear();
		chars.clear();
		FillCombo(character, {});
		Refresh();
	}

	void Activate() override
	{
		if (!app->connected()) return;
		if (!app->account.empty()) Open(app->account, app->character);
		else if (!account.empty()) Refresh();
	}

	void Open(const wstring & id, const wstring & name)
	{
		if (id != account) SetText(search, id);
		account = id;
		app->repo.Characters(account, chars);
		std::vector<wstring> names;
		int selected = 0;
		for (const Row & c : chars)
		{
			if (Get(c, L"Name") == name) selected = (int)names.size();
			names.push_back(Get(c, L"Name"));
		}
		FillCombo(character, names, selected);
		Refresh();
	}

	void Layout() override
	{
		if (!note) return;
		const RECT r = Client();
		int y = -m_scroll;
		Place(search, S(3), y + S(4), S(250), S(18));
		Place(find, S(268), y, S(80), S(27));
		Place(character, S(364), y, S(200), S(300)); y += S(40);
		Place(who, 0, y, r.right, S(20)); y += S(40);

		auto head = [&](HWND title, HWND status) { Place(title, 0, y, S(170), S(18)); Place(status, S(180), y, r.right - S(180), S(18)); y += S(28); };
		head(hGm, sGm);
		Place(lKind, 0, y, S(240), S(17)); Place(lGmDays, S(262), y, S(130), S(17));
		Place(kind, 0, y + S(19), S(240), S(200)); Place(gmDays, S(265), y + S(23), S(110), S(18));
		Place(grant, S(396), y + S(19), S(150), S(27)); Place(revoke, S(554), y + S(19), S(150), S(27)); y += S(76);

		head(hBan, sBan);
		Place(lBanDays, 0, y, S(240), S(17));
		Place(banDays, S(3), y + S(23), S(234), S(18));
		Place(ban, S(396), y + S(19), S(150), S(27)); Place(unban, S(554), y + S(19), S(150), S(27)); y += S(76);

		head(hCoin, sCoin);
		Place(lCoin, 0, y, S(240), S(17)); Place(lAmount, S(262), y, S(130), S(17));
		Place(coin, 0, y + S(19), S(240), S(200)); Place(amount, S(265), y + S(23), S(110), S(18));
		Place(add, S(396), y + S(19), S(150), S(27)); Place(sub, S(554), y + S(19), S(150), S(27)); y += S(76);

		head(hTest, sTest);
		Place(lTest, 0, y, r.right, S(18)); y += S(24);
		Place(lTier, 0, y, S(240), S(17)); Place(lLevel, S(262), y, S(130), S(17));
		Place(tier, 0, y + S(19), S(240), S(200)); Place(level, S(265), y + S(23), S(110), S(18));
		Place(test, S(396), y + S(19), S(150), S(27)); y += S(66);
		Place(lKit, 0, y, r.right, S(18)); y += S(24);
		Place(kit, 0, y, S(150), S(27)); y += S(48);
		Place(note, 0, y, r.right, S(18));
		Scrollable(y + m_scroll + S(30));
	}

	void Find(const wstring & text)
	{
		if (!Ready() || text.empty()) return;
		wstring found;
		int selected = 0;
		if (!app->repo.FindPlayer(text, found, chars, selected)) { app->Notice(L"Không tìm thấy nhân vật hoặc tài khoản '" + text + L"'."); return; }
		app->account = found;
		app->character = selected < (int)chars.size() ? Get(chars[selected], L"Name") : L"";
		Open(found, app->character);
	}

private:
	HWND search{}, find{}, character{}, who{}, hGm{}, sGm{}, lKind{}, kind{}, lGmDays{}, gmDays{}, grant{}, revoke{}, hBan{}, sBan{}, lBanDays{},
		banDays{}, ban{}, unban{}, hCoin{}, sCoin{}, lCoin{}, coin{}, lAmount{}, amount{}, add{}, sub{}, hTest{}, sTest{}, lTest{}, lTier{}, tier{}, lLevel{}, level{}, test{}, lKit{}, kit{}, note{};
	wstring account;
	std::vector<Row> chars;

	wstring Name() const
	{
		const int i = ComboSel(character);
		return i >= 0 && i < (int)chars.size() ? Get(chars[i], L"Name") : L"";
	}

	void Refresh()
	{
		const bool any = !account.empty() && app->connected(), hasChar = any && !Name().empty();
		for (HWND h : { ban, unban, add, sub }) EnableWindow(h, any);
		for (HWND h : { grant, revoke, test, kit }) EnableWindow(h, hasChar);
		for (HWND h : { sGm, sBan, sCoin, sTest }) SetText(h, L"");
		if (!any) { SetText(who, L"Nhập tên nhân vật hoặc tài khoản rồi bấm Tìm."); return; }

		SetText(who, L"Tài khoản " + account + (hasChar ? L"   |   Nhân vật " + Name() : L"   |   chưa có nhân vật") + L"   |   " +
			(app->repo.IsOnline(account) ? L"ĐANG ONLINE" : L"offline"));
		SetText(sGm, hasChar ? app->repo.GmStatus(Name()) : L"");
		Row now;
		if (hasChar && app->src->One(CHR, L"Character", { { L"Name", Name() } }, now))
			SetText(sTest, ClassLabel((int)GetInt(now, L"Class")) + L", level " + ToStr(GetInt(now, L"cLevel") + GetInt(now, L"mLevel")) + L", " + ToStr(GetInt(now, L"LevelUpPoint")) + L" điểm chưa cộng, " +
				ToStr(GetInt(now, L"Money")) + L" zen, " + ToStr(GetInt(now, L"Ruud")) + L" Ruud");
		SetText(sBan, app->repo.BanStatus(account));
		Row c;
		app->src->One(ACC, L"T_InGameShop_Point", { { L"AccountID", account } }, c);
		SetText(sCoin, L"Hiện có " + ToStr(GetInt(c, L"WCoin")) + L" WCoin và " + ToStr(GetInt(c, L"GoblinPoint")) + L" Goblin Point");
	}

	void Grant()
	{
		const bool full = ComboSel(kind) == 0;
		const int days = (int)ToInt(GetText(gmDays));
		if (!Confirm(app->main, L"Cấp quyền GM " + wstring(full ? L"TOÀN QUYỀN (gồm tạo vật phẩm)" : L"hỗ trợ") + L" cho " + Name() + L" trong " + ToStr(days) + L" ngày?")) return;
		app->repo.GrantGm(account, Name(), full, days);
		Refresh();
	}

	void Revoke()
	{
		if (!Confirm(app->main, L"Gỡ quyền GM của " + Name() + L"?")) return;
		app->repo.RevokeGm(account, Name());
		Refresh();
	}

	void Ban()
	{
		const int days = (int)ToInt(GetText(banDays), -1);
		if (GetText(banDays).empty()) { app->Notice(L"Hãy nhập số ngày khóa (0 = vĩnh viễn)."); return; }
		const bool online = app->repo.IsOnline(account);
		if (!Confirm(app->main, L"Khóa tài khoản " + account + (days == 0 ? wstring(L" VĨNH VIỄN?") : L" trong " + ToStr(days) + L" ngày?") +
			(online ? L"\n\nNgười chơi đang online: lệnh khóa chỉ chặn lần đăng nhập sau. Hãy ngắt kết nối họ trong GameServer." : L""))) return;
		app->repo.BanAccount(account, days);
		Refresh();
	}

	void Unban()
	{
		if (!Confirm(app->main, L"Gỡ khóa tài khoản " + account + L"?")) return;
		app->repo.UnbanAccount(account);
		Refresh();
	}

	void TierLevel()	// the level that goes with the chosen class change
	{
		const int step = ComboSel(tier) + 1;
		if (step >= 1 && step <= 5) SetText(level, ToStr(app->data.tierLevel[step]));
	}

	void Prepare()
	{
		if (app->data.items.empty()) { app->Notice(L"Chưa đọc được thư mục Data của server nên không tính được điểm. Hãy kiểm tra trang Kết nối."); return; }
		const int step = ComboSel(tier) + 1, total = (int)ToInt(GetText(level));
		Row now;
		if (!app->src->One(CHR, L"Character", { { L"Name", Name() } }, now)) { app->Notice(L"Không tìm thấy nhân vật " + Name() + L"."); return; }
		const int isTier = TierOf((int)GetInt(now, L"Class")), isTotal = (int)(GetInt(now, L"cLevel") + GetInt(now, L"mLevel"));
		if (step < isTier || total < isTotal)
		{
			if (!Confirm(app->main, L"HẠ " + Name() + L" từ bậc " + ToStr(isTier) + L", level " + ToStr(isTotal) + L" xuống bậc " + ToStr(step) + L", level " + ToStr(total) +
				L"?\n\nChỉ số về mức ban đầu, điểm được trả lại để cộng lại từ đầu. Zen, Ruud và đồ giữ nguyên; đồ vượt class hoặc level có thể không dùng được.")) return;
			Lower(app->repo, app->data, account, Name(), step, total);
			Refresh();
			return;
		}
		if (!Confirm(app->main, L"Nâng " + Name() + L" lên bậc " + ToStr(step) + L", level " + ToStr(total) + L", đủ điểm, 1,9 tỷ zen, 1 triệu Ruud và cho tài khoản " + account +
			L" 1 triệu WCoin?\n\nChỉ số nào đang cao hơn thì giữ nguyên.")) return;
		Promote(app->repo, app->data, account, Name(), step, total);
		Refresh();
	}

	void Gear()
	{
		if (!Confirm(app->main, L"Đưa bộ Bloodangel +13 đúng class vào túi đồ của " + Name() + L"?\n\nMón nào nhân vật đã có thì không cấp thêm.")) return;
		GiveKit(app->repo, app->data, account, Name());
		Refresh();
	}

	void Coins(int sign)
	{
		const long long n = ToInt(GetText(amount));
		if (n <= 0) { app->Notice(L"Hãy nhập số lượng lớn hơn 0."); return; }
		const bool goblin = ComboSel(coin) == 1;
		const wstring label = goblin ? L" Goblin Point" : L" WCoin";
		if (!Confirm(app->main, (sign > 0 ? L"Cộng " : L"Trừ ") + ToStr(n) + label + (sign > 0 ? L" cho " : L" của ") + account + L"?" +
			(app->repo.IsOnline(account) ? L"\n\nNgười chơi đang online. Nếu họ đang mua hàng trong shop, số coin này có thể bị ghi đè. Nên đợi họ thoát game." : L""))) return;
		if (app->repo.AddCoins(account, goblin, sign * n)) SetText(amount, L"");
		Refresh();
	}
};
}
