// MU Control: painel para ligar, parar e vigiar os servidores. Fica em C:\MuServer. Interface em vietnamita; Setup.cs tem a
// janela de configuracao e o fechamento limpo.
// Nao acessa a internet e nao mexe no registro; so entrega as atualizacoes do cliente na porta 44480 (PatchServer.cs). Para parar, pede aos servidores que salvem e so forca o fechamento se nao responderem.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Net.NetworkInformation;
using System.Runtime.InteropServices;
using System.ServiceProcess;
using System.Text;
using System.Windows.Forms;

static class Theme
{
    public static readonly Color Back = Color.FromArgb(13, 15, 22);
    public static readonly Color Panel = Color.FromArgb(22, 26, 37);
    public static readonly Color PanelHi = Color.FromArgb(31, 36, 51);
    public static readonly Color Line = Color.FromArgb(44, 51, 71);
    public static readonly Color Text = Color.FromArgb(232, 235, 242);
    public static readonly Color Dim = Color.FromArgb(132, 141, 164);
    public static readonly Color Gold = Color.FromArgb(240, 185, 70);
    public static readonly Color Green = Color.FromArgb(62, 207, 130);
    public static readonly Color Red = Color.FromArgb(236, 88, 96);
    public static readonly Color Amber = Color.FromArgb(245, 158, 66);
    public static readonly Color Blue = Color.FromArgb(78, 148, 255);

    public static Button Button(string text, Color color, int w, int h)
    {
        var b = new Button();
        b.Text = text;
        b.Size = new Size(w, h);
        b.FlatStyle = FlatStyle.Flat;
        b.FlatAppearance.BorderColor = color;
        b.FlatAppearance.BorderSize = 1;
        b.FlatAppearance.MouseOverBackColor = Color.FromArgb(60, color);
        b.BackColor = PanelHi;
        b.ForeColor = color;
        b.Font = new Font("Segoe UI Semibold", 9f);
        b.Cursor = Cursors.Hand;
        return b;
    }
}

enum State { Stopped, Starting, Ready, Stopping, Error }

class Server : Panel
{
    public readonly string Folder, Title, Pattern;
    public readonly int Port;
    public State Status = State.Stopped;
    public Process Proc;
    public DateTime Since;
    public DateTime StopAsked;                // quando o pedido de fechamento limpo foi enviado
    public bool Wanted;                       // o usuario quer este servidor ligado
    public readonly List<DateTime> Restarts = new List<DateTime>();
    public readonly CheckBox Include = new CheckBox();
    public readonly ComboBox Exe = new ComboBox();
    public readonly Button Start, Stop, Log;
    string info = "";
    readonly string root;

    public Server(string root, string folder, string title, string pattern, int port, bool include)
    {
        this.root = root; Folder = folder; Title = title; Pattern = pattern; Port = port;
        Size = new Size(900, 72);
        Margin = new Padding(0, 0, 0, 8);
        BackColor = Theme.Panel;
        DoubleBuffered = true;

        Include.Checked = include;
        Include.SetBounds(20, 27, 18, 18);
        Controls.Add(Include);

        Exe.DropDownStyle = ComboBoxStyle.DropDownList;
        Exe.FlatStyle = FlatStyle.Flat;
        Exe.BackColor = Theme.PanelHi;
        Exe.ForeColor = Theme.Text;
        Exe.SetBounds(385, 24, 230, 24);
        Controls.Add(Exe);

        Start = Theme.Button("MỞ", Theme.Green, 78, 32);
        Stop = Theme.Button("TẮT", Theme.Red, 78, 32);
        Log = Theme.Button("LOG", Theme.Blue, 62, 32);
        Start.Location = new Point(635, 20);
        Stop.Location = new Point(721, 20);
        Log.Location = new Point(807, 20);
        Controls.Add(Start); Controls.Add(Stop); Controls.Add(Log);
        RefreshExes();
    }

    public string Dir { get { return Path.Combine(root, Folder); } }
    public string ExePath { get { return Exe.SelectedItem == null ? null : Path.Combine(Dir, (string)Exe.SelectedItem); } }

    public void RefreshExes()
    {
        var current = Exe.SelectedItem as string;
        var names = Directory.Exists(Dir)
            ? Directory.GetFiles(Dir, Pattern).Select(Path.GetFileName).OrderBy(n => n).ToArray()
            : new string[0];
        if (names.SequenceEqual(Exe.Items.Cast<string>())) return;
        Exe.Items.Clear();
        Exe.Items.AddRange(names);
        if (current != null && names.Contains(current)) Exe.SelectedItem = current;
        else if (names.Length > 0) Exe.SelectedIndex = 0;
    }

    public void SetState(State state, string text)
    {
        if (state != Status && state == State.Ready) Since = DateTime.Now;
        Status = state;
        info = text;
        Start.Enabled = state == State.Stopped || state == State.Error;
        Stop.Enabled = Proc != null;
        Exe.Enabled = Proc == null;
        Invalidate();
    }

    Color StateColor()
    {
        switch (Status)
        {
            case State.Ready: return Theme.Green;
            case State.Starting: return Theme.Amber;
            case State.Stopping: return Theme.Amber;
            case State.Error: return Theme.Red;
            default: return Theme.Dim;
        }
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        var g = e.Graphics;
        g.SmoothingMode = SmoothingMode.AntiAlias;
        var color = StateColor();
        using (var b = new SolidBrush(color)) g.FillRectangle(b, 0, 0, 4, Height);
        using (var glow = new SolidBrush(Color.FromArgb(55, color))) g.FillEllipse(glow, 49, 25, 22, 22);
        using (var dot = new SolidBrush(color)) g.FillEllipse(dot, 54, 30, 12, 12);
        using (var f = new Font("Segoe UI Semibold", 11.5f))
        using (var b = new SolidBrush(Theme.Text)) g.DrawString(Title, f, b, 84, 13);
        using (var f = new Font("Segoe UI", 8.5f))
        using (var b = new SolidBrush(Status == State.Error ? Theme.Red : Theme.Dim))
            g.DrawString(info.Length > 0 ? info : "cổng " + Port, f, b, 85, 40);
        using (var p = new Pen(Theme.Line)) g.DrawRectangle(p, 0, 0, Width - 1, Height - 1);
    }
}

// "Vao Game": maior janela 16:9/16:10/4:3 que cabe na tela principal e aviso com o fim do MuCrash.log quando o jogo fecha com erro
static class GameDebug
{
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    struct DevMode
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string DeviceName;
        public short SpecVersion, DriverVersion, Size, DriverExtra;
        public int Fields, X, Y, Orientation, FixedOutput;
        public short Color, Duplex, YResolution, TTOption, Collate;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string FormName;
        public short LogPixels;
        public int BitsPerPel, Width, Height, Flags, Frequency, R1, R2, R3, R4, R5, R6, R7, R8;
    }

    [DllImport("user32.dll", CharSet = CharSet.Ansi)] static extern bool EnumDisplaySettingsA(string device, int index, ref DevMode mode);

    // o indice do LauncherOption.if conta os modos como o main.exe (mesma lista de Tools\Launcher\Core.cs)
    public static string BigWindow(string root)
    {
        var modes = new List<Size>();
        var m = new DevMode { Size = (short)Marshal.SizeOf(typeof(DevMode)) };
        for (int i = 0; EnumDisplaySettingsA(null, i, ref m); i++)
        {
            var size = new Size(m.Width, m.Height);
            if (m.Width >= 800 && m.Height >= 600 && m.BitsPerPel == 32 && !modes.Contains(size) &&
                (m.Width / 4 * 3 == m.Height || m.Width / 16 * 9 == m.Height || m.Width / 16 * 10 == m.Height)) modes.Add(size);
        }
        var area = Screen.PrimaryScreen.WorkingArea.Size;
        var best = modes.Where(x => x.Width <= area.Width && x.Height + 40 <= area.Height).OrderByDescending(x => (long)x.Width * x.Height).FirstOrDefault();
        if (best.IsEmpty) return "như cũ";
        string path = Path.Combine(root, "LauncherOption.if"), index = modes.IndexOf(best).ToString();
        var lines = (File.Exists(path) ? File.ReadAllLines(path) : new string[0])
            .Where(l => !l.StartsWith("DevModeIndex:") && !l.StartsWith("DevModeRDPIndex:") && !l.StartsWith("WindowMode:")).ToList();
        lines.AddRange(new[] { "DevModeRDPIndex:" + index, "DevModeIndex:" + index, "WindowMode:1" });
        File.WriteAllLines(path, lines, new UTF8Encoding(true));
        return best.Width + "x" + best.Height;
    }

    public static void Watch(Form owner, Process game, string root, Action<string> say)
    {
        string log = Path.Combine(root, "MuCrash.log");
        long before = File.Exists(log) ? new FileInfo(log).Length : 0;
        game.SynchronizingObject = owner;
        game.Exited += delegate
        {
            string code = "?";
            try { code = game.ExitCode.ToString("X8"); } catch (Exception) { }
            try
            {
                string text = "";
                if (File.Exists(log) && new FileInfo(log).Length > before)
                    using (var f = new FileStream(log, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                    using (var r = new StreamReader(f)) { f.Position = before; text = r.ReadToEnd().Trim(); }
                say(text != "" ? "GAME CÓ LỖI, mã thoát " + code + ". Ghi trong MuCrash.log:\n" + text
                    : "Game đã đóng, mã thoát " + code + (code == "00000000" ? "." : ". Không có gì mới trong MuCrash.log."));
            }
            catch (IOException ex) { say("Không đọc được MuCrash.log: " + ex.Message); }
        };
        game.EnableRaisingEvents = true;
    }
}

class MainForm : Form
{
    readonly string root = AppDomain.CurrentDomain.BaseDirectory;
    readonly List<Server> servers = new List<Server>();
    readonly FlowLayoutPanel list = new FlowLayoutPanel();
    readonly RichTextBox console = new RichTextBox();
    readonly CheckBox autoRestart = new CheckBox();
    readonly Timer timer = new Timer();
    readonly Label sql = new Label();
    PatchServer patch;                          // client updates for the launcher of the players
    string patchFolder = "", patchVersion = "";
    DateTime rankingTime;
    readonly Button startAll, stopAll, play, setup;
    string client = "";                       // main.exe do cliente
    readonly Queue<Server> startQueue = new Queue<Server>();
    readonly Queue<Server> stopQueue = new Queue<Server>();
    Server starting, stopping;
    DateTime startedAt, stoppedAt;
    int tick;

    public MainForm()
    {
        Text = "MU Control";
        try { Icon = System.Drawing.Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
        ClientSize = new Size(948, 730);
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = Theme.Back;
        ForeColor = Theme.Text;
        Font = new Font("Segoe UI", 9f);
        DoubleBuffered = true;

        startAll = Theme.Button("\u25B6  MỞ SERVER", Theme.Gold, 150, 44);
        startAll.Location = new Point(618, 24);
        startAll.Font = new Font("Segoe UI", 10.5f, FontStyle.Bold);
        stopAll = Theme.Button("\u25A0  TẮT SERVER", Theme.Red, 150, 44);
        stopAll.Location = new Point(774, 24);
        stopAll.Font = startAll.Font;
        setup = Theme.Button("THIẾT LẬP", Theme.Blue, 124, 44);
        setup.Location = new Point(342, 24);
        setup.Font = startAll.Font;
        play = Theme.Button("VÀO GAME", Theme.Green, 140, 44);
        play.Location = new Point(472, 24);
        play.Font = startAll.Font;
        play.Enabled = false;
        Controls.Add(startAll); Controls.Add(stopAll); Controls.Add(setup); Controls.Add(play);

        list.SetBounds(24, 108, 924, 424);
        list.FlowDirection = FlowDirection.TopDown;
        list.WrapContents = false;
        list.AutoScroll = true;
        Controls.Add(list);

        autoRestart.Text = "Tự mở lại nếu server bị sập";
        autoRestart.ForeColor = Theme.Text;
        autoRestart.SetBounds(26, 540, 260, 22);
        Controls.Add(autoRestart);

        sql.TextAlign = ContentAlignment.MiddleRight;
        sql.SetBounds(600, 540, 324, 22);
        Controls.Add(sql);

        console.SetBounds(24, 568, 900, 146);
        console.ReadOnly = true;
        console.BorderStyle = BorderStyle.None;
        console.BackColor = Theme.Panel;
        console.ForeColor = Theme.Dim;
        console.Font = new Font("Consolas", 9f);
        Controls.Add(console);

        // ordem de inicio: DataServers, ConnectServer, ChatServer (precisa do DataServer), GameServers. Ligados por padrao, menos o
        // BattleCore, que precisa de um banco proprio completo.
        Add("1. DataServer", "DataServer", "IGC.DataServer*.exe", 56970, true);
        Add("1. DataServer_BattleCore", "DataServer BattleCore", "IGC.DataServer*.exe", 56770, false);
        Add("2. ConnectServer", "ConnectServer", "IGC.ConnectServer*.exe", 44405, true);
        Add("7. ChatServer", "ChatServer", "IGC.ChatServer*.exe", 56980, true);
        Add("3. GameServer_Regular", "GameServer Regular", "IGC.GameServer*.exe", 56900, true);
        Add("4. GameServer_Arca", "GameServer Arca", "IGC.GameServer*.exe", 56913, true);
        Add("5. GameServer_Siege", "GameServer Siege (CS)", "IGC.GameServer*.exe", 56914, true);
        Add("6. GameServer_Market", "GameServer Market", "IGC.GameServer*.exe", 56912, true);
        Add("8. GameServer_Instance", "GameServer Instance", "IGC.GameServer*.exe", 56915, true);
        Add("9. GameServer_BattleCore", "GameServer BattleCore", "IGC.GameServer*.exe", 56120, false);
        AddUnknownFolders();
        Load_();

        startAll.Click += (s, e) => StartAll();
        stopAll.Click += (s, e) => StopAll();
        setup.Click += (s, e) => OpenSetup();
        play.Click += (s, e) => Play();
        timer.Interval = 1000;
        timer.Tick += (s, e) => Tick();
        timer.Start();
        FormClosing += (s, e) => { Save_(); if (patch != null) patch.Stop(); };
        Say("Đã mở MU Control tại " + root);
        Tick();
    }

    // qualquer pasta com um IGC*.exe que a lista acima nao conhece entra no fim, ligada, sem porta de teste (port 0)
    void AddUnknownFolders()
    {
        try
        {
            foreach (var dir in Directory.GetDirectories(root).OrderBy(d => d))
            {
                var name = Path.GetFileName(dir);
                if (servers.Any(x => string.Equals(x.Folder, name, StringComparison.OrdinalIgnoreCase))) continue;
                if (Directory.GetFiles(dir, "IGC*.exe").Length == 0) continue;
                Add(name, name, "IGC*.exe", 0, true);
            }
        }
        catch (Exception) { }
    }

    void Add(string folder, string title, string pattern, int port, bool include)
    {
        if (!Directory.Exists(Path.Combine(root, folder))) return;
        var s = new Server(root, folder, title, pattern, port, include);
        s.Start.Click += (o, e) => { if (CleanStop.IsDataServer(s) && !SqlReady()) return; s.Wanted = true; s.Restarts.Clear(); Enqueue(s); };
        s.Stop.Click += (o, e) => StopOne(s);
        s.Log.Click += (o, e) => OpenLog(s);
        s.SetState(State.Stopped, "");
        servers.Add(s);
        list.Controls.Add(s);
    }

    void Say(string text)
    {
        console.AppendText(DateTime.Now.ToString("HH:mm:ss") + "  " + text + "\n");
        console.ScrollToCaret();
    }

    void Enqueue(Server s)
    {
        if (s != starting && !startQueue.Contains(s) && s.Proc == null) startQueue.Enqueue(s);
    }

    // abre a janela de configuracao; true = o DataServer ja tem os dados do SQL
    bool SqlReady()
    {
        if (!Directory.Exists(Path.Combine(root, "1. DataServer")) || SqlSettings.Load(root).Complete) return true;
        Say("Chưa có thông tin SQL. Hãy nhập trong THIẾT LẬP.");
        OpenSetup();
        return SqlSettings.Load(root).Complete;
    }

    void OpenSetup()
    {
        using (var f = new SetupForm(root))
            if (f.ShowDialog(this) == DialogResult.OK) Say("Đã lưu thiết lập. Server đang chạy cần mở lại để nhận thay đổi.");
    }

    // o minimo para entrar no jogo: DataServer, ConnectServer e GameServer Regular
    bool GameReady()
    {
        return new[] { "1. DataServer", "2. ConnectServer", "3. GameServer_Regular" }
            .All(f => servers.Any(s => s.Folder == f && s.Status == State.Ready));
    }

    void Play()
    {
        if (!File.Exists(client))
        {
            using (var d = new OpenFileDialog { Title = "Chọn file main.exe trong thư mục game (MuClient)", Filter = "main.exe|main.exe" })
            {
                if (d.ShowDialog(this) != DialogResult.OK) return;
                client = d.FileName;
            }
            Save_();
        }
        try
        {
            string size = GameDebug.BigWindow(Path.GetDirectoryName(client));
            var game = Process.Start(new ProcessStartInfo(client) { WorkingDirectory = Path.GetDirectoryName(client), UseShellExecute = true });
            Say("Đang mở game, cửa sổ " + size + ". Chọn server Regular.");
            if (game != null) GameDebug.Watch(this, game, Path.GetDirectoryName(client), Say);
        }
        catch (Exception ex) { Say("LỖI khi mở game: " + ex.Message); client = ""; }
    }

    void StartAll()
    {
        if (servers.Any(x => x.Include.Checked && x.Proc == null && CleanStop.IsDataServer(x)) && !SqlReady()) return;
        stopQueue.Clear();
        stopping = null;
        foreach (var s in servers.Where(x => x.Include.Checked))
        {
            s.Wanted = true;
            s.Restarts.Clear();
            Enqueue(s);
        }
        Save_();
    }

    void StopAll()
    {
        var running = servers.Where(x => x.Proc != null).Reverse().ToList();
        if (running.Count == 0) { Say("Không có server nào đang chạy."); return; }
        startQueue.Clear();
        starting = null;
        // ordem inversa: GameServers, ConnectServer e por ultimo o DataServer, para salvar os personagens
        foreach (var s in running.OrderByDescending(x => servers.IndexOf(x))) { s.Wanted = false; stopQueue.Enqueue(s); }
        // todos os GameServers salvam e desconectam ao mesmo tempo; a fila fecha um por um
        foreach (var s in running.Where(CleanStop.IsGameServer)) AskToStop(s);
    }

    void StopOne(Server s)
    {
        if (CleanStop.IsDataServer(s) && servers.Any(x => CleanStop.IsGameServer(x) && x.Proc != null) &&
            MessageBox.Show(this, "GameServer vẫn đang chạy. Tắt DataServer lúc này có thể làm mất dữ liệu nhân vật chưa lưu.\n\nVẫn tắt?",
                "MU Control", MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) != DialogResult.Yes) return;
        s.Wanted = false;
        if (s != stopping && !stopQueue.Contains(s)) stopQueue.Enqueue(s);
    }

    // pede o fechamento limpo uma unica vez; false = nao ha como pedir (janela ausente ou sem permissao)
    bool AskToStop(Server s)
    {
        if (s.StopAsked != DateTime.MinValue) return true;
        if (!CleanStop.Ask(s)) return false;
        s.StopAsked = DateTime.Now;
        if (CleanStop.IsGameServer(s)) Say(s.Title + ": đang lưu và ngắt kết nối người chơi...");
        return true;
    }

    static HashSet<int> Listening()
    {
        return new HashSet<int>(IPGlobalProperties.GetIPGlobalProperties().GetActiveTcpListeners().Select(p => p.Port));
    }

    static Process Find(string exePath)
    {
        if (exePath == null) return null;
        foreach (var p in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(exePath)))
        {
            try { if (string.Equals(p.MainModule.FileName, exePath, StringComparison.OrdinalIgnoreCase)) return p; }
            catch (Exception) { }
        }
        return null;
    }

    void Tick()
    {
        tick++;
        var ports = Listening();

        foreach (var s in servers)
        {
            if (s.Proc != null && s.Proc.HasExited)
            {
                s.Proc = null;
                s.StopAsked = DateTime.MinValue;
                bool expected = s.Status == State.Stopping || !s.Wanted;
                if (s == starting) starting = null;
                if (expected) { s.SetState(State.Stopped, ""); Say(s.Title + " đã tắt."); }
                else
                {
                    s.SetState(State.Error, "tự đóng - xem LOG");
                    Say("LỖI: " + s.Title + " tự đóng.");
                    s.Restarts.RemoveAll(t => (DateTime.Now - t).TotalMinutes > 10);
                    if (autoRestart.Checked && s.Restarts.Count < 3)
                    {
                        s.Restarts.Add(DateTime.Now);
                        Say("Đang mở lại " + s.Title + " (" + s.Restarts.Count + "/3 trong 10 phút)...");
                        Enqueue(s);
                    }
                    else startQueue.Clear();
                }
            }

            if (s.Proc == null)
            {
                if (tick % 5 == 1) s.RefreshExes();
                var found = tick % 3 == 1 ? Find(s.ExePath) : null;
                if (found != null)
                {
                    s.Proc = found;
                    s.Wanted = true;
                    s.SetState(State.Starting, "đã mở từ trước, đang kiểm tra...");
                }
            }

            if (s.Proc != null && s.Status != State.Stopping)
            {
                if (ports.Contains(s.Port) || (s.Port == 0 && AliveFor(s, 8)))
                {
                    if (s.Status != State.Ready) { s.SetState(State.Ready, ""); Say(s.Title + " sẵn sàng (cổng " + s.Port + ")."); }
                    Describe(s);
                }
                else if (s.Status == State.Ready) s.SetState(State.Error, "cổng " + s.Port + " đã đóng");
                else if (s != starting) s.SetState(s.Status == State.Error ? State.Error : State.Starting, "đang chờ cổng " + s.Port);
            }
        }

        DriveStart();
        DriveStop();
        play.Enabled = GameReady();
        if (tick % 5 == 1) CheckSql();
        if (tick % 5 == 2) DrivePatch();
    }

    // PatchFolder.txt is written by Tools\Publish-Client.ps1; without it nothing is opened
    void DrivePatch()
    {
        try
        {
            var note = Path.Combine(root, "PatchFolder.txt");
            var folder = File.Exists(note) ? File.ReadAllText(note).Trim() : "";
            if (folder != "" && !File.Exists(Path.Combine(folder, "manifest.txt"))) folder = "";
            if (folder != patchFolder)
            {
                if (patch != null) { patch.Stop(); patch = null; }
                patchFolder = folder; patchVersion = "";
                if (folder != "")
                {
                    var p = new PatchServer(folder, "http://+:" + PatchServer.Port + "/");
                    p.Start();
                    patch = p;
                }
            }
            if (patch == null) return;
            patch.Refresh();
            if (DateTime.Now > rankingTime)
            {
                rankingTime = DateTime.Now.AddSeconds(60);
                var target = patch;
                System.Threading.Tasks.Task.Run(() => { var text = SqlSettings.Ranking(root); if (text != null) target.Ranking = text; });
            }
            patch.Players = CleanStop.Players(servers.Where(s => CleanStop.IsGameServer(s) && s.Proc != null).Select(s => s.Port).ToArray());
            if (patch.Version != patchVersion) { patchVersion = patch.Version; Say("Đang phát bản cập nhật " + patchVersion + " cho Launcher (cổng " + PatchServer.Port + ")."); }
        }
        catch (Exception ex) { Say("LỖI phát bản cập nhật: " + ex.Message); }
    }

    // sem porta para conferir (port 0): considera pronto se o programa continua aberto depois de alguns segundos
    static bool AliveFor(Server s, int seconds)
    {
        try { return !s.Proc.HasExited && (DateTime.Now - s.Proc.StartTime).TotalSeconds > seconds; }
        catch (Exception) { return false; }
    }

    void Describe(Server s)
    {
        try
        {
            s.Proc.Refresh();
            var up = DateTime.Now - s.Proc.StartTime;
            s.SetState(State.Ready, string.Format("cổng {0}  |  PID {1}  |  {2} MB  |  đã chạy {3}{4:00}h{5:00}",
                s.Port, s.Proc.Id, s.Proc.WorkingSet64 / 1048576, up.Days > 0 ? up.Days + " ngày " : "", up.Hours, up.Minutes));
        }
        catch (Exception) { }
    }

    void DriveStart()
    {
        if (starting != null)
        {
            if (starting.Status == State.Ready) starting = null;
            else
            {
                int seconds = (int)(DateTime.Now - startedAt).TotalSeconds;
                if (seconds > 180)
                {
                    starting.SetState(State.Error, "quá 3 phút chưa mở cổng - xem LOG");
                    Say("LỖI: " + starting.Title + " chưa mở được cổng " + starting.Port + ". Đã dừng, không mở tiếp.");
                    starting = null;
                    startQueue.Clear();
                }
                else starting.SetState(State.Starting, "đang mở... " + seconds + " giây");
            }
            return;
        }

        if (stopping != null || startQueue.Count == 0) return;
        var s = startQueue.Dequeue();
        if (s.Proc != null) return;

        var path = s.ExePath;
        if (path == null)
        {
            s.SetState(State.Error, "không thấy file .exe trong thư mục");
            Say("LỖI: không có chương trình trong " + s.Folder);
            startQueue.Clear();
            return;
        }

        try
        {
            var psi = new ProcessStartInfo(path);
            psi.WorkingDirectory = s.Dir;
            psi.UseShellExecute = true;
            psi.WindowStyle = ProcessWindowStyle.Minimized;
            s.Proc = Process.Start(psi);
            starting = s;
            startedAt = DateTime.Now;
            s.SetState(State.Starting, "đang mở...");
            Say("Đang mở " + s.Title + " (" + Path.GetFileName(path) + ")");
        }
        catch (Exception ex)
        {
            s.SetState(State.Error, ex.Message);
            Say("LỖI khi mở " + s.Title + ": " + ex.Message);
            startQueue.Clear();
        }
    }

    void DriveStop()
    {
        if (stopping != null)
        {
            var s = stopping;
            if (s.Proc == null || s.Proc.HasExited) { stopping = null; return; }   // ja fechou: proximo da fila
            var waited = (DateTime.Now - stoppedAt).TotalSeconds;
            int patience = CleanStop.Patience(s);
            bool asked = s.StopAsked != DateTime.MinValue;
            int players = CleanStop.IsGameServer(s) ? CleanStop.Players(s.Port) : 0;

            if (CleanStop.IsGameServer(s))
            {
                // sem jogadores ha pelo menos 4 segundos depois do pedido: tudo ja foi enviado ao DataServer
                if (asked && players > 0 && waited < patience) { s.SetState(State.Stopping, "đang lưu, còn " + players + " kết nối..."); return; }
                if (asked && (DateTime.Now - s.StopAsked).TotalSeconds < 4) return;
                if (!asked && players > 0)
                {
                    s.SetState(State.Error, "không gửi được lệnh lưu, còn " + players + " kết nối");
                    Say("LỖI: không gửi được lệnh lưu cho " + s.Title + " nên chưa tắt. Hãy dùng menu Players > Disconnect trong cửa sổ server.");
                    s.Wanted = true;
                    stopping = null;
                    stopQueue.Clear();
                    return;
                }
                if (players > 0) Say("CẢNH BÁO: " + s.Title + " vẫn còn " + players + " kết nối sau " + patience + " giây, buộc phải đóng.");
            }
            else if (asked && waited < patience) return;
            else if (asked) Say("CẢNH BÁO: " + s.Title + " không tự đóng sau " + patience + " giây, buộc phải đóng.");

            try { s.Proc.Kill(); }
            catch (Exception ex) { Say("Không tắt được " + s.Title + ": " + ex.Message); }
            stopping = null;
            return;
        }

        if (stopQueue.Count == 0) return;
        var next = stopQueue.Dequeue();
        if (next.Proc == null) return;
        stopping = next;
        stoppedAt = DateTime.Now;
        AskToStop(next);
        next.SetState(State.Stopping, "đang tắt...");
        Say("Đang tắt " + next.Title);
    }

    void CheckSql()
    {
        try
        {
            var found = ServiceController.GetServices().Where(x => x.ServiceName == "MSSQLSERVER" || x.ServiceName.StartsWith("MSSQL$")).ToList();
            bool up = found.Any(x => x.Status == ServiceControllerStatus.Running);
            sql.Text = found.Count == 0 ? "SQL Server: chưa cài" : up ? "\u25CF SQL Server đang chạy" : "\u25CF SQL Server ĐANG TẮT";
            sql.ForeColor = up ? Theme.Green : Theme.Red;
        }
        catch (Exception) { sql.Text = ""; }
    }

    void OpenLog(Server s)
    {
        var files = new List<FileInfo>();
        foreach (var name in new[] { "LOG", "SQL_LOG" })
        {
            var dir = Path.Combine(s.Dir, name);
            if (Directory.Exists(dir)) files.AddRange(new DirectoryInfo(dir).GetFiles());
        }
        var newest = files.OrderByDescending(f => f.LastWriteTime).FirstOrDefault();
        if (newest == null) { Say(s.Title + " chưa có log."); return; }
        Process.Start("notepad.exe", "\"" + newest.FullName + "\"");
    }

    string IniPath { get { return Path.Combine(root, "MuControl.ini"); } }

    void Load_()
    {
        if (!File.Exists(IniPath)) return;
        var saved = File.ReadAllLines(IniPath);
        // opcoes de uma versao antiga do painel guardavam "desligado" para servidores que agora entram por padrao: so respeita
        // a marcacao salva se ela veio desta versao
        bool current = saved.Any(l => l.StartsWith("versao|3"));
        foreach (var line in saved)
        {
            var p = line.Split('|');
            if (p[0] == "autorestart") { autoRestart.Checked = p.Length > 1 && p[1] == "1"; continue; }
            if (p[0] == "client") { client = p.Length > 1 ? p[1] : ""; continue; }
            var s = servers.FirstOrDefault(x => x.Folder == p[0]);
            if (s == null || p.Length < 3) continue;
            if (current) s.Include.Checked = p[1] == "1";
            if (s.Exe.Items.Contains(p[2])) s.Exe.SelectedItem = p[2];
        }
    }

    void Save_()
    {
        var text = new List<string>();
        text.Add("versao|3");
        text.Add("autorestart|" + (autoRestart.Checked ? "1" : "0"));
        if (client != "") text.Add("client|" + client);
        foreach (var s in servers) text.Add(s.Folder + "|" + (s.Include.Checked ? "1" : "0") + "|" + s.Exe.SelectedItem);
        try { File.WriteAllLines(IniPath, text.ToArray()); }
        catch (Exception ex) { Say("Không lưu được tùy chọn: " + ex.Message); }
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        var g = e.Graphics;
        g.SmoothingMode = SmoothingMode.AntiAlias;
        var header = new Rectangle(0, 0, ClientSize.Width, 92);
        using (var b = new LinearGradientBrush(header, Color.FromArgb(46, 30, 62), Theme.Back, 12f)) g.FillRectangle(b, header);
        using (var p = new Pen(Theme.Gold, 2)) g.DrawLine(p, 0, 92, ClientSize.Width, 92);
        using (var f = new Font("Segoe UI", 22f, FontStyle.Bold))
        using (var b = new SolidBrush(Theme.Gold)) g.DrawString("MU CONTROL", f, b, 20, 16);
        using (var f = new Font("Segoe UI", 9f))
        using (var b = new SolidBrush(Theme.Dim)) g.DrawString("Season 22  |  tích các server muốn mở", f, b, 25, 60);
        if (servers.Count == 0)
            using (var f = new Font("Segoe UI", 11f))
            using (var b = new SolidBrush(Theme.Red)) g.DrawString("Hãy đặt file này trong C:\\MuServer, cạnh các thư mục server.", f, b, 30, 130);
    }

    [STAThread]
    static void Main()
    {
        bool first;
        using (new System.Threading.Mutex(true, "MuControlPanel", out first))
        {
            if (!first) { MessageBox.Show("MU Control đang mở rồi."); return; }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
        }
    }
}
