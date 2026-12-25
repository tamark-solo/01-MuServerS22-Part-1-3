// MU Control: SQL / anti-hack setup window and the clean shutdown of the servers.
// The settings are written only to the config files next to MuControl.exe (C:\MuServer), never to the project folder.
using System;
using System.Collections.Generic;
using System.Data.SqlClient;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.NetworkInformation;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows.Forms;

// Changes single values of the server .ini files and keeps every other byte (comments, encoding, line ends)
static class Ini
{
    static readonly Encoding Raw = Encoding.GetEncoding(28591);

    static Match Find(string text, string section, string key)
    {
        var head = Regex.Match(text, @"^[ \t]*\[" + Regex.Escape(section) + @"\][^\r\n]*", RegexOptions.Multiline | RegexOptions.IgnoreCase);
        if (!head.Success) return Match.Empty;
        int start = head.Index + head.Length;
        var next = new Regex(@"^[ \t]*\[", RegexOptions.Multiline).Match(text, start);
        int end = next.Success ? next.Index : text.Length;
        return new Regex(@"^([ \t]*" + Regex.Escape(key) + @"[ \t]*=[ \t]*)([^\r\n]*)", RegexOptions.Multiline | RegexOptions.IgnoreCase)
            .Match(text, start, end - start);
    }

    public static string Read(string path, string section, string key)
    {
        if (!File.Exists(path)) return "";
        var m = Find(File.ReadAllText(path, Raw), section, key);
        return m.Success ? m.Groups[2].Value.Trim() : "";
    }

    public static void Write(string path, string section, Dictionary<string, string> values)
    {
        var before = File.ReadAllText(path, Raw);
        var text = before;
        foreach (var v in values)
        {
            var m = Find(text, section, v.Key);
            if (!m.Success) throw new InvalidDataException("Không thấy dòng " + v.Key + " trong [" + section + "] của " + path);
            text = text.Substring(0, m.Index) + m.Groups[1].Value + v.Value + text.Substring(m.Index + m.Length);
        }
        if (text == before) return;
        var temp = path + ".tmp";
        File.WriteAllText(temp, text, Raw);
        File.Replace(temp, path, null);
    }
}

class SqlSettings
{
    public string Server = "", User = "", Password = "";

    static readonly string[] Placeholders = { "DB_USER", "DB_PASSWD", @"SQL_INSTANCE\IP", "SQL_INSTANCE" };

    static string MainConfig(string root) { return Path.Combine(root, "1. DataServer", "config.ini"); }

    static string Clean(string value) { return Placeholders.Contains(value) ? "" : value; }

    public static SqlSettings Load(string root)
    {
        var file = MainConfig(root);
        return new SqlSettings
        {
            Server = Clean(Ini.Read(file, "SQL", "SQLServerName")),
            User = Clean(Ini.Read(file, "SQL", "User")),
            Password = Clean(Ini.Read(file, "SQL", "Pass"))
        };
    }

    public bool Complete { get { return Server != "" && User != "" && Password != ""; } }

    // the servers paste these values into an ODBC connection string without quoting them
    public string Problem()
    {
        if (!Complete) return "Hãy nhập đủ địa chỉ, tài khoản và mật khẩu SQL.";
        foreach (var v in new[] { Server, User, Password })
        {
            if (v.Any(c => c < 32 || c > 126)) return "Chỉ dùng chữ không dấu, số và ký hiệu thông thường.";
            if (v.IndexOfAny(new[] { ';', '{', '}' }) >= 0) return "Không dùng được các ký tự ; { } vì server không đọc được. Hãy đổi mật khẩu SQL.";
            if (v != v.Trim() || "\"'".IndexOf(v[0]) >= 0) return "Không được bắt đầu bằng dấu nháy, hoặc có dấu cách ở đầu hay cuối.";
        }
        if (Server.Length > 60 || User.Length > 40 || Password.Length > 60) return "Giá trị quá dài so với giới hạn của server.";
        return null;
    }

    public void Save(string root)
    {
        foreach (var folder in new[] { "1. DataServer", "1. DataServer_BattleCore" })
        {
            var file = Path.Combine(root, folder, "config.ini");
            if (File.Exists(file))
                Ini.Write(file, "SQL", new Dictionary<string, string> { { "User", User }, { "Pass", Password }, { "SQLServerName", Server } });
        }
        var chat = Path.Combine(root, "7. ChatServer", "config.ini");
        if (File.Exists(chat))
            Ini.Write(chat, "Database", new Dictionary<string, string> { { "Address", Server }, { "User", User }, { "Password", Password } });
    }

    public string ConnectionString()
    {
        return new SqlConnectionStringBuilder { DataSource = Server, UserID = User, Password = Password, ConnectTimeout = 6, Pooling = false }.ConnectionString;
    }

    static readonly string[] Classes = { "Dark Wizard", "Dark Knight", "Fairy Elf", "Magic Gladiator", "Dark Lord", "Summoner", "Rage Fighter", "Grow Lancer",
        "Rune Wizard", "Slayer", "Gun Crusher", "Light Wizard", "Lemuria Mage", "Illusion Knight", "Alchemist", "Crusader" };

    // best 20 characters for the launcher (name|class|level), game masters and blocked ones left out. Only reads; null = no answer
    public static string Ranking(string root)
    {
        try
        {
            var settings = Load(root);
            if (!settings.Complete) return null;
            var text = new StringBuilder();
            using (var c = new SqlConnection(new SqlConnectionStringBuilder(settings.ConnectionString()) { InitialCatalog = Ini.Read(MainConfig(root), "SQL", "CharacterDB") }.ConnectionString))
            {
                c.Open();
                using (var q = new SqlCommand("SELECT TOP 20 Name, Class, cLevel + ISNULL(mLevel, 0) FROM dbo.Character WHERE ISNULL(CtlCode, 0) = 0 ORDER BY 3 DESC, Name", c))
                using (var r = q.ExecuteReader())
                    while (r.Read()) { int k = Convert.ToInt32(r[1]) >> 4; text.Append(Convert.ToString(r[0]).Trim().Replace("|", "")).Append('|').Append(k < Classes.Length ? Classes[k] : "").Append('|').Append(Convert.ToInt32(r[2])).Append('\n'); }
            }
            return text.ToString();
        }
        catch (Exception) { return null; }
    }

    // null = everything the Regular realm needs is there; otherwise the reason, in Vietnamese. Only reads.
    public static string Check(string root, string connection)
    {
        var file = MainConfig(root);
        var databases = new[] { "AccountDB", "CharacterDB", "EventDB", "RankingDB" }.Select(k => Ini.Read(file, "SQL", k)).Where(d => d != "").Distinct().ToList();
        bool unified = Ini.Read(file, "SQL", "AccountDB") == Ini.Read(file, "SQL", "CharacterDB");
        foreach (var db in databases)
        {
            try
            {
                using (var c = new SqlConnection(new SqlConnectionStringBuilder(connection) { InitialCatalog = db }.ConnectionString))
                {
                    c.Open();
                    using (var q = new SqlCommand("SELECT ISNULL(IS_MEMBER('db_owner'), 0)", c))
                        if (Convert.ToInt32(q.ExecuteScalar()) != 1) return "Tài khoản này chưa có quyền db_owner trên database " + db + ".";
                    if (db != Ini.Read(file, "SQL", "AccountDB")) continue;
                    var need = unified ? "2.5.1" : "2.5.0";
                    using (var q = new SqlCommand("IF OBJECT_ID('dbo.IGC_Config') IS NOT NULL SELECT param_value FROM dbo.IGC_Config WHERE param_name = 'db_version'", c))
                    {
                        var version = Convert.ToString(q.ExecuteScalar()).Trim();
                        if (version != need) return "Database " + db + " có phiên bản '" + version + "', server cần " + need + ". Hãy chạy script trong thư mục Database.";
                    }
                }
            }
            catch (SqlException ex)
            {
                switch (ex.Number)
                {
                    case 18456: return "Sai tài khoản hoặc mật khẩu SQL.";
                    case 18470: return "Tài khoản SQL này đang bị tắt.";
                    case 4060: return "Không mở được database " + db + ": chưa được tạo, hoặc tài khoản chưa có quyền.";
                    case 53: case -1: case 2: case 258: case -2: return "Không kết nối được tới SQL Server. Kiểm tra địa chỉ và dịch vụ SQL Server.";
                    default: return "Lỗi SQL " + ex.Number + ": " + ex.Message;
                }
            }
        }
        return null;
    }
}

class SetupForm : Form
{
    readonly string root;
    readonly TextBox server = Box(false), user = Box(false), password = Box(true);
    readonly CheckBox speed = new CheckBox(), serial = new CheckBox();
    readonly Label status = new Label();
    readonly Button test, save;
    string checkedOk;       // connection string that passed the check

    static TextBox Box(bool secret)
    {
        return new TextBox { BackColor = Theme.PanelHi, ForeColor = Theme.Text, BorderStyle = BorderStyle.FixedSingle,
            Font = new Font("Segoe UI", 10.5f), UseSystemPasswordChar = secret };
    }

    string AntiHack { get { return Path.Combine(root, "Data", "AntiHack.ini"); } }

    public SetupForm(string root)
    {
        this.root = root;
        Text = "Thiết lập server";
        ClientSize = new Size(540, 500);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = MinimizeBox = false;
        StartPosition = FormStartPosition.CenterParent;
        BackColor = Theme.Back;
        ForeColor = Theme.Text;
        Font = new Font("Segoe UI", 9f);

        Title("KẾT NỐI SQL SERVER", 18);
        Field("Địa chỉ SQL Server (cài trên máy này: 127.0.0.1)", server, 48);
        Field("Tài khoản SQL", user, 106);
        Field("Mật khẩu SQL", password, 164);
        Note("Mật khẩu được lưu không mã hóa trong các file config.ini của server.", 222);

        Title("TỰ ĐỘNG KHÓA TÀI KHOẢN (ANTI-HACK)", 256);
        Option(speed, "Khóa khi phát hiện hack tốc độ", 284);
        Option(serial, "Khóa khi phát hiện vật phẩm trùng serial", 310);
        Note("Nên để tắt: hiện server khóa vĩnh viễn thay vì 24 giờ.", 336);
        Note("Có hiệu lực khi mở lại GameServer. Script triển khai sẽ chép đè từ dự án.", 354);

        status.SetBounds(24, 384, 492, 48);
        Controls.Add(status);

        test = Theme.Button("KIỂM TRA KẾT NỐI", Theme.Blue, 160, 38);
        test.Location = new Point(24, 444);
        save = Theme.Button("LƯU", Theme.Gold, 120, 38);
        save.Location = new Point(268, 444);
        var cancel = Theme.Button("ĐÓNG", Theme.Dim, 120, 38);
        cancel.Location = new Point(396, 444);
        cancel.DialogResult = DialogResult.Cancel;
        Controls.Add(test); Controls.Add(save); Controls.Add(cancel);
        CancelButton = cancel;

        var now = SqlSettings.Load(root);
        server.Text = now.Server == "" ? "127.0.0.1" : now.Server;
        user.Text = now.User;
        password.Text = now.Password;
        bool hasAntiHack = File.Exists(AntiHack);
        speed.Enabled = serial.Enabled = hasAntiHack;
        speed.Checked = Ini.Read(AntiHack, "AntiHack", "AutoBanSpeedHack") == "1";
        serial.Checked = Ini.Read(AntiHack, "AntiHack", "AutoBanDuplicateSerial") == "1";

        test.Click += async (s, e) => await Test();
        save.Click += async (s, e) => await SaveAll();
    }

    void Title(string text, int y)
    {
        Controls.Add(new Label { Text = text, ForeColor = Theme.Gold, Font = new Font("Segoe UI Semibold", 10f), Location = new Point(24, y), AutoSize = true });
    }

    void Note(string text, int y)
    {
        Controls.Add(new Label { Text = text, ForeColor = Theme.Dim, Location = new Point(24, y), AutoSize = true });
    }

    void Field(string text, TextBox box, int y)
    {
        Controls.Add(new Label { Text = text, ForeColor = Theme.Text, Location = new Point(24, y), AutoSize = true });
        box.SetBounds(24, y + 20, 492, 28);
        Controls.Add(box);
    }

    void Option(CheckBox box, string text, int y)
    {
        box.Text = text;
        box.SetBounds(26, y, 480, 24);
        Controls.Add(box);
    }

    SqlSettings Values() { return new SqlSettings { Server = server.Text.Trim(), User = user.Text.Trim(), Password = password.Text }; }

    void Show(string text, Color color) { status.Text = text; status.ForeColor = color; }

    async Task<bool> Test()
    {
        var values = Values();
        var problem = values.Problem();
        if (problem == null)
        {
            Show("Đang kiểm tra...", Theme.Amber);
            test.Enabled = save.Enabled = false;
            try
            {
                var connection = values.ConnectionString();
                problem = await Task.Run(() => SqlSettings.Check(root, connection));
                if (problem == null) checkedOk = connection;
            }
            catch (Exception ex) { problem = ex.Message; }
            if (IsDisposed) return false;
            test.Enabled = save.Enabled = true;
        }
        Show(problem ?? "Kết nối tốt: đủ database và đủ quyền.", problem == null ? Theme.Green : Theme.Red);
        return problem == null;
    }

    async Task SaveAll()
    {
        try
        {
            if (File.Exists(AntiHack))
                Ini.Write(AntiHack, "AntiHack", new Dictionary<string, string> {
                    { "AutoBanSpeedHack", speed.Checked ? "1" : "0" }, { "AutoBanDuplicateSerial", serial.Checked ? "1" : "0" } });

            var values = Values();
            if (values.User == "" && values.Password == "") { Show("Đã lưu phần anti-hack. Chưa có thông tin SQL.", Theme.Amber); return; }
            var problem = values.Problem();
            if (problem != null) { Show("Đã lưu phần anti-hack, chưa lưu SQL. " + problem, Theme.Red); return; }
            if (checkedOk != values.ConnectionString() && !await Test())
            {
                if (IsDisposed) return;
                if (MessageBox.Show(this, "Kết nối chưa được: " + status.Text + "\n\nVẫn lưu thông tin này?", "MU Control", MessageBoxButtons.YesNo,
                    MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) != DialogResult.Yes) return;
            }
            values.Save(root);
            DialogResult = DialogResult.OK;
        }
        catch (Exception ex) { Show("Không lưu được: " + ex.Message, Theme.Red); }
    }
}

// The servers ask for a confirmation on WM_CLOSE, so their own menu commands are used instead:
// GameServer "Players > Disconnect > With Close" saves and disconnects everybody (clients that stay are closed after 5 s),
// DataServer "Exit" stops its network threads before leaving.
static class CleanStop
{
    const uint WM_CLOSE = 0x0010, WM_COMMAND = 0x0111;
    const int GS_DISCONNECT_WITHCLOSE = 32924;  // zSources/GameServer/resource.h ID_DISCONNECT_WITHCLOSE
    const int DS_EXIT = 105;                    // zSources/DataServer/resource.h IDM_EXIT

    delegate bool EnumProc(IntPtr hwnd, IntPtr lp);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc proc, IntPtr lp);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr hwnd, StringBuilder name, int size);
    [DllImport("user32.dll", SetLastError = true)] static extern bool PostMessage(IntPtr hwnd, uint msg, IntPtr wp, IntPtr lp);

    static IntPtr Window(int pid, string className)
    {
        var found = IntPtr.Zero;
        EnumWindows((h, lp) =>
        {
            uint owner;
            GetWindowThreadProcessId(h, out owner);
            if (owner != pid) return true;
            var name = new StringBuilder(64);
            GetClassName(h, name, name.Capacity);
            if (!string.Equals(name.ToString(), className, StringComparison.OrdinalIgnoreCase)) return true;
            found = h;
            return false;
        }, IntPtr.Zero);
        return found;
    }

    public static bool IsGameServer(Server s) { return s.Pattern.StartsWith("IGC.GameServer"); }
    public static bool IsDataServer(Server s) { return s.Pattern.StartsWith("IGC.DataServer"); }
    static bool IsChatServer(Server s) { return s.Pattern.StartsWith("IGC.ChatServer"); }

    // seconds to wait for the program before it is closed by force; 0 = it has nothing to save
    public static int Patience(Server s) { return IsGameServer(s) ? 40 : IsDataServer(s) ? 30 : IsChatServer(s) ? 5 : 0; }

    public static bool Ask(Server s)
    {
        string window = IsGameServer(s) ? "GAMESERVER" : IsDataServer(s) ? "EDATASERVER" : IsChatServer(s) ? "IGCChatServerWindow" : null;
        if (window == null) return false;
        var h = Window(s.Proc.Id, window);
        if (h == IntPtr.Zero) return false;
        if (IsChatServer(s)) return PostMessage(h, WM_CLOSE, IntPtr.Zero, IntPtr.Zero);
        return PostMessage(h, WM_COMMAND, new IntPtr(IsGameServer(s) ? GS_DISCONNECT_WITHCLOSE : DS_EXIT), IntPtr.Zero);
    }

    // connections to several GameServers
    public static int Players(int[] ports)
    {
        return IPGlobalProperties.GetIPGlobalProperties().GetActiveTcpConnections().Count(c => ports.Contains(c.LocalEndPoint.Port) && c.State == TcpState.Established);
    }

    // players still connected to the port of a GameServer
    public static int Players(int port)
    {
        return IPGlobalProperties.GetIPGlobalProperties().GetActiveTcpConnections()
            .Count(c => c.LocalEndPoint.Port == port && c.State == TcpState.Established);
    }
}
