// Estado compartilhado, janela de log e base das paginas.
#pragma once
#include "ui.h"
#include "repo.h"

namespace mu
{
// ------------------------------------------------------------------ janela de log (abre sozinha a cada gravacao)
class Logger : public Panel
{
public:
	wstring module = L"Editor";

	void Open(HWND owner)
	{
		back = theme::Card;
		Create(nullptr, WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_CLIPCHILDREN, L"Nhật ký MuEditor", WS_EX_TOOLWINDOW | WS_EX_CONTROLPARENT);
		SetWindowLongPtrW(hwnd, GWLP_HWNDPARENT, (LONG_PTR)owner);
		BOOL dark = TRUE;
		DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
		list.Create(hwnd, { { L"Giờ", 66 }, { L"Mục", 110 }, { L"Kết quả", 70 }, { L"Nội dung", 900 } });
		criticalOnly = Check(L"Chỉ mở khi có lỗi");
		writeSql = Check(L"Ghi lại lệnh SQL");
		clear = Button(L"Xóa", [this] { list.Clear(); });
		file = Button(L"Mở file", [] { ShellExecuteW(nullptr, L"open", (ExeDir() / L"MuEditor.log").c_str(), nullptr, nullptr, SW_SHOWNORMAL); });

		RECT o;
		GetWindowRect(owner, &o);
		SetWindowPos(hwnd, nullptr, o.right - S(640), o.bottom - S(270), S(624), S(250), SWP_NOZORDER | SWP_NOACTIVATE);
		KeepOnScreen(hwnd);
		Layout();
	}

	void Add(bool ok, const wstring & message, bool pop = true)
	{
		if (!ok) AuditLog(L"LỖI [" + module + L"] " + message);
		const int row = list.Add({ TimeStamp(L"%H:%M:%S"), module, ok ? L"OK" : L"LỖI", message }, ok ? theme::Green : theme::Red);
		ListView_EnsureVisible(list.hwnd, row, FALSE);
		if (pop && (!ok || Button_GetCheck(criticalOnly) != BST_CHECKED) && !IsWindowVisible(hwnd))
		{
			KeepOnScreen(hwnd);
			ShowWindow(hwnd, SW_SHOWNOACTIVATE);
		}
	}

	void Sql(const wstring & sql)
	{
		if (Button_GetCheck(writeSql) != BST_CHECKED) return;
		list.Add({ TimeStamp(L"%H:%M:%S"), module, L"SQL", sql }, theme::Muted);
		AuditLog(L"SQL " + sql);
	}

	void Toggle()
	{
		KeepOnScreen(hwnd);
		ShowWindow(hwnd, IsWindowVisible(hwnd) ? SW_HIDE : SW_SHOW);
	}

	void Layout() override
	{
		if (!list.hwnd) return;
		const RECT r = Client();
		Place(list.hwnd, 0, 0, r.right, r.bottom - S(40));
		Place(criticalOnly, S(10), r.bottom - S(30), S(200), S(22));
		Place(writeSql, S(215), r.bottom - S(30), S(180), S(22));
		Place(file, r.right - S(190), r.bottom - S(32), S(100), S(26));
		Place(clear, r.right - S(84), r.bottom - S(32), S(74), S(26));
	}

	void OnNotify(NMHDR * n) override
	{
		list.Handle(n, nullptr, [this](int row)
		{
			wchar_t text[2048]{};
			ListView_GetItemText(list.hwnd, row, 3, text, 2048);
			Info(hwnd, text, L"Chi tiết nhật ký");
		});
	}

	LRESULT Message(UINT msg, WPARAM wp, LPARAM lp) override
	{
		if (msg == WM_CLOSE) { Show(false); return 0; }
		LRESULT res = 0;
		if (msg == WM_NOTIFY && List::CustomDraw((NMHDR *)lp, list, res)) return res;
		return DefWindowProcW(hwnd, msg, wp, lp);
	}

	List list;

private:
	HWND criticalOnly{}, writeSql{}, clear{}, file{};
};

// ------------------------------------------------------------------ estado
struct App
{
	Config cfg;
	GameData data;
	std::unique_ptr<Source> src;
	Repo repo;
	Logger log;
	HWND main = nullptr;
	wstring account, character;		// the ones the user works with: every page opens on them
	std::function<void(const wstring & account, const wstring & character, int slot)> openItem;
	std::function<void()> refreshHeader;

	bool connected() const { return src != nullptr; }

	void Attach(std::unique_ptr<Source> source)
	{
		src = std::move(source);
		repo.src = src.get();
		repo.cfg = &cfg;
		src->readOnly = cfg.readOnly && !src->demo;
		src->backupDir = Config::Resolve(cfg.backupDir);
		if (src->demo) src->backupDir /= L"demo";
		src->onLocked = [this] { return AllowWrite(); };
		src->onEvent = [this](bool ok, const wstring & m) { log.Add(ok, m); };
		src->onSql = [this](const wstring & sql) { log.Sql(sql); };
	}

	// em somente leitura, pergunta se pode gravar; vale para as proximas gravacoes tambem
	bool AllowWrite()
	{
		if (!src) return false;
		if (!src->readOnly) return true;
		if (!Confirm(main, L"MuEditor đang ở chế độ CHỈ XEM.\n\nBật quyền GHI vào database " + cfg.characterDb + L" trên " + cfg.server +
			L"?\nMỗi lần sửa, dữ liệu cũ được sao lưu trước.\n\nYes = bật và tiếp tục     No = giữ chỉ xem", true)) return false;
		cfg.readOnly = false;
		cfg.SaveReadOnly();
		src->readOnly = false;
		log.Add(true, L"Đã bật quyền ghi vào " + cfg.server + L" / " + cfg.characterDb, false);
		if (refreshHeader) refreshHeader();
		return true;
	}

	// aviso que nao veio de uma gravacao (ex.: item nao cabe)
	void Notice(const wstring & m) { log.Add(false, m); }

	void Failed(const wstring & what) { Error(main, what + L"\n\n" + (src ? repo.error() : L"")); }
};

// ------------------------------------------------------------------ pagina
class Page : public Panel
{
public:
	App * app = nullptr;
	bool built = false;

	virtual const wchar_t * Title() const = 0;
	virtual void Build() = 0;
	virtual void Activate() {}
	virtual bool CanLeave() { return true; }
	virtual void Reset() {}		// apos reconectar

	HWND Parent() const { return app->main; }

	bool Ready()
	{
		if (app->connected()) return true;
		Error(app->main, L"Hãy kết nối database trước (trang Kết nối).");
		return false;
	}
};

inline wstring OnlineText(bool online) { return online ? L"ONLINE" : L"offline"; }
}
