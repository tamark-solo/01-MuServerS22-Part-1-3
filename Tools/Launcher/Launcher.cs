// Launcher of the game: server state, automatic update, screen settings and start. The update logic is in Updater.cs.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Runtime.InteropServices;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Win32;

static class Ui
{
    public static readonly Color Back = Color.FromArgb(13, 15, 22), Panel = Color.FromArgb(22, 26, 37), PanelHi = Color.FromArgb(31, 36, 51),
        Line = Color.FromArgb(44, 51, 71), Text = Color.FromArgb(232, 235, 242), Dim = Color.FromArgb(132, 141, 164), Gold = Color.FromArgb(240, 185, 70),
        Green = Color.FromArgb(62, 207, 130), Red = Color.FromArgb(236, 88, 96), Amber = Color.FromArgb(245, 158, 66), Blue = Color.FromArgb(78, 148, 255);

    public static Button Button(string text, Color color, int x, int y, int w, int h, float size)
    {
        var b = new Button { Text = text, FlatStyle = FlatStyle.Flat, BackColor = PanelHi, ForeColor = color, Cursor = Cursors.Hand, Font = new Font("Segoe UI Semibold", size) };
        b.SetBounds(x, y, w, h);
        b.FlatAppearance.BorderColor = color;
        b.FlatAppearance.MouseOverBackColor = Color.FromArgb(60, color);
        return b;
    }
}

// launcher.ini next to the program: server=, port=, update=
class Settings
{
    public string Server = "127.0.0.1";
    public int Port = 44405, Update = 44480;

    public static Settings Load(string path)
    {
        var s = new Settings();
        if (!File.Exists(path)) return s;
        foreach (var line in File.ReadAllLines(path))
        {
            var p = line.Split(new[] { '=' }, 2);
            if (p.Length != 2) continue;
            int n;
            var v = p[1].Trim();
            switch (p[0].Trim().ToLowerInvariant())
            {
                case "server": s.Server = v; break;
                case "port": if (int.TryParse(v, out n)) s.Port = n; break;
                case "update": if (int.TryParse(v, out n)) s.Update = n; break;
            }
        }
        return s;
    }
}

// the game keeps the screen as an index in its own list of modes (main.exe 1.21.28.0 0x00D956F8 / 0x00D954F0) and reads it from the registry
static class Screens
{
    const string Key = @"Software\Webzen\Mu\Config";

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

    public static List<Size> List()
    {
        var modes = new List<Size>();
        for (int i = 0; ; i++)
        {
            var m = new DevMode { Size = (short)Marshal.SizeOf(typeof(DevMode)) };
            if (!EnumDisplaySettingsA(null, i, ref m)) return modes;
            var size = new Size(m.Width, m.Height);
            if (m.Width < 800 || m.Height < 600 || m.BitsPerPel != 32 || modes.Contains(size)) continue;
            if (m.Width / 4 * 3 == m.Height || m.Width / 16 * 9 == m.Height || m.Width / 16 * 10 == m.Height) modes.Add(size);
        }
    }

    public static void Read(out int index, out bool full, out bool set)
    {
        using (var k = Registry.CurrentUser.OpenSubKey(Key))
        {
            object a = k == null ? null : k.GetValue("DisplayDeviceModeIndex"), b = k == null ? null : k.GetValue("FullScreenMode");
            set = a is int && b is int;
            index = a is int ? (int)a : 0;
            full = b is int && (int)b != 0;
        }
    }

    public static void Write(int index, bool full)
    {
        using (var k = Registry.CurrentUser.CreateSubKey(Key))
        {
            k.SetValue("DisplayDeviceModeIndex", index, RegistryValueKind.DWord);
            k.SetValue("FullScreenMode", full ? 1 : 0, RegistryValueKind.DWord);
        }
    }

    // first start: a window that fits the screen
    public static void Default()
    {
        int index; bool full, set;
        Read(out index, out full, out set);
        if (set) return;
        var modes = List();
        var area = Screen.PrimaryScreen.WorkingArea.Size;
        var best = modes.Where(m => m.Width <= area.Width && m.Height + 40 <= area.Height).OrderByDescending(m => (long)m.Width * m.Height).FirstOrDefault();
        Write(Math.Max(0, modes.IndexOf(best)), false);
    }
}

class SettingsForm : Form
{
    public SettingsForm()
    {
        Text = "Cài đặt";
        ClientSize = new Size(380, 220);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = MinimizeBox = false;
        StartPosition = FormStartPosition.CenterParent;
        BackColor = Ui.Back; ForeColor = Ui.Text;
        Font = new Font("Segoe UI", 10f);

        var modes = Screens.List();
        int index; bool full, set;
        Screens.Read(out index, out full, out set);

        Controls.Add(new Label { Text = "Độ phân giải", Location = new Point(24, 22), AutoSize = true, ForeColor = Ui.Dim });
        var box = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat, BackColor = Ui.PanelHi, ForeColor = Ui.Text };
        box.SetBounds(24, 46, 332, 28);
        foreach (var m in modes) box.Items.Add(m.Width + " x " + m.Height);
        if (index >= 0 && index < modes.Count) box.SelectedIndex = index;
        else if (modes.Count > 0) box.SelectedIndex = 0;
        Controls.Add(box);

        var window = new RadioButton { Text = "Cửa sổ", Location = new Point(24, 96), AutoSize = true, Checked = !full };
        var screen = new RadioButton { Text = "Toàn màn hình", Location = new Point(140, 96), AutoSize = true, Checked = full };
        Controls.Add(window); Controls.Add(screen);

        var ok = Ui.Button("LƯU", Ui.Gold, 24, 156, 160, 40, 10f);
        var cancel = Ui.Button("ĐÓNG", Ui.Dim, 196, 156, 160, 40, 10f);
        cancel.DialogResult = DialogResult.Cancel;
        ok.Click += (s, e) => { if (box.SelectedIndex >= 0) Screens.Write(box.SelectedIndex, screen.Checked); DialogResult = DialogResult.OK; };
        Controls.Add(ok); Controls.Add(cancel);
        AcceptButton = ok; CancelButton = cancel;
    }
}

class MainForm : Form
{
    readonly string root = AppDomain.CurrentDomain.BaseDirectory;
    readonly Settings cfg;
    readonly Updater updater;
    readonly Label news = new Label { UseMnemonic = false };      // newest first, what does not fit is cut
    readonly Button play, setup, repair;
    readonly System.Windows.Forms.Timer timer = new System.Windows.Forms.Timer { Interval = 5000 };
    readonly CancellationTokenSource stop = new CancellationTokenSource();
    string message = "Đang kiểm tra...", version = "";
    Color messageColor = Ui.Dim;
    double progress;
    bool serverUp, vpnUp, checkedOnce, busy, ready, probing;
    DateTime retry = DateTime.MinValue;

    public MainForm()
    {
        cfg = Settings.Load(Path.Combine(root, "launcher.ini"));
        updater = new Updater(root, "http://" + cfg.Server + ":" + cfg.Update + "/", PublicKey.Xml);
        updater.Progress = (t, v) => { if (!IsDisposed && IsHandleCreated) BeginInvoke((Action)(() => { message = t; messageColor = Ui.Text; progress = v; Invalidate(); })); };

        Text = "MU Season 22";
        ClientSize = new Size(820, 500);
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = Ui.Back; ForeColor = Ui.Text;
        DoubleBuffered = true;
        try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch (Exception) { }

        news.BackColor = Ui.Panel; news.ForeColor = Ui.Text;
        news.Font = new Font("Segoe UI", 10f);
        news.SetBounds(40, 142, 740, 188);
        Controls.Add(news);

        play = Ui.Button("VÀO GAME", Ui.Gold, 570, 414, 226, 60, 15f);
        setup = Ui.Button("CÀI ĐẶT", Ui.Blue, 24, 430, 130, 44, 10f);
        repair = Ui.Button("SỬA FILE", Ui.Dim, 166, 430, 130, 44, 10f);
        Controls.Add(play); Controls.Add(setup); Controls.Add(repair);
        CanPlay(false);

        setup.Click += (s, e) => { using (var f = new SettingsForm()) f.ShowDialog(this); };
        repair.Click += async (s, e) => await Update_(true);
        play.Click += (s, e) => { if (ready && !busy) Play(); };
        timer.Tick += async (s, e) => { await Probe(); if (!busy && !ready && serverUp && DateTime.Now > retry) await Update_(false); };
        Shown += async (s, e) =>
        {
            Screens.Default();
            foreach (var f in new[] { Application.ExecutablePath + ".old" }) try { if (File.Exists(f)) File.Delete(f); } catch (Exception) { }
            timer.Start();
            var probe = Probe();
            await Update_(false);
            await probe;
        };
        FormClosing += (s, e) => stop.Cancel();
    }

    async Task Probe()
    {
        if (probing) return;
        probing = true;
        vpnUp = !cfg.Server.StartsWith("26.") || NetworkInterface.GetAllNetworkInterfaces().Any(n => n.OperationalStatus == OperationalStatus.Up &&
            n.GetIPProperties().UnicastAddresses.Any(a => a.Address.ToString().StartsWith("26.")));
        bool up = false;
        using (var c = new TcpClient())
        {
            try { var t = c.ConnectAsync(cfg.Server, cfg.Port); up = await Task.WhenAny(t, Task.Delay(3000)) == t && c.Connected; }
            catch (Exception) { }
        }
        serverUp = up; checkedOnce = true; probing = false;
        if (!IsDisposed) Invalidate();
    }

    // a disabled flat button has black text: the state is only shown by the colour, the click checks it
    void CanPlay(bool yes)
    {
        play.ForeColor = play.FlatAppearance.BorderColor = yes ? Ui.Gold : Ui.Dim;
        play.Cursor = yes ? Cursors.Hand : Cursors.Default;
    }

    void Show(string text, Color color, double value) { message = text; messageColor = color; progress = value; Invalidate(); }

    async Task Update_(bool full)
    {
        if (busy) return;
        busy = true; ready = false;
        CanPlay(false);
        repair.Enabled = false;
        Show("Đang kiểm tra bản cập nhật...", Ui.Text, -1);
        try
        {
            byte[] raw = null;
            Manifest wanted = null;
            string text = null;
            await Task.Run(() => { wanted = updater.Fetch(out raw); text = updater.News(); });
            if (!string.IsNullOrWhiteSpace(text)) news.Text = text.Replace("\r\n", "\n").Replace("\n", "\r\n");
            var need = await Task.Run(() => updater.Missing(wanted, full, stop.Token));
            var installed = updater.Installed();
            if (need.Count > 0 || installed == null || installed.Version != wanted.Version)
            {
                if (need.Count > 0 && GameRunning()) throw new UpdateException("Có bản cập nhật mới. Hãy tắt game, Launcher sẽ tự cài.");
                if (await Task.Run(() => updater.Apply(wanted, raw, need, stop.Token)))
                {
                    Process.Start(new ProcessStartInfo(Application.ExecutablePath) { WorkingDirectory = root, UseShellExecute = true });
                    Close();
                    return;
                }
            }
            version = wanted.Version.ToString();
            ready = true;
            Show(full ? "Đã kiểm tra xong, sửa " + need.Count + " file." : "Đã là bản mới nhất.", Ui.Green, 1);
        }
        catch (OperationCanceledException) { }
        catch (UpdateException ex) { Show(ex.Message, Ui.Red, 0); }
        catch (System.Net.WebException) { Show(vpnUp ? "Chưa nối được tới máy cập nhật. Hãy hỏi chủ server đã mở máy chưa." : "Hãy bật Radmin VPN và vào mạng của server.", Ui.Amber, 0); }
        catch (Exception ex) { Show("Lỗi khi cập nhật: " + ex.Message, Ui.Red, 0); }
        finally
        {
            busy = false;
            retry = DateTime.Now.AddSeconds(20);
            if (!IsDisposed) { CanPlay(ready); repair.Enabled = true; Invalidate(); }
        }
    }

    bool GameRunning()
    {
        var path = Path.GetFullPath(Path.Combine(root, "main.exe"));
        return Process.GetProcessesByName("main").Any(p => { try { return string.Equals(p.MainModule.FileName, path, StringComparison.OrdinalIgnoreCase); } catch (Exception) { return true; } });
    }

    void Play()
    {
        var game = Path.Combine(root, "main.exe");
        try
        {
            Process.Start(new ProcessStartInfo(game) { WorkingDirectory = root, UseShellExecute = true });
            WindowState = FormWindowState.Minimized;
        }
        catch (Exception ex) { Show("Không mở được game: " + ex.Message, Ui.Red, 0); }
    }

    static void Dot(Graphics g, Font f, int x, int y, Color color, string text)
    {
        using (var b = new SolidBrush(color)) g.FillEllipse(b, x, y + 5, 10, 10);
        using (var b = new SolidBrush(Ui.Text)) g.DrawString(text, f, b, x + 16, y);
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        var g = e.Graphics;
        g.SmoothingMode = SmoothingMode.AntiAlias;
        g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;
        using (var b = new LinearGradientBrush(new Rectangle(0, 0, Width, 100), Color.FromArgb(44, 34, 20), Ui.Back, 90f)) g.FillRectangle(b, 0, 0, Width, 100);
        using (var f = new Font("Segoe UI Semibold", 24f)) using (var b = new SolidBrush(Ui.Gold)) g.DrawString("MU SEASON 22", f, b, 20, 18);
        using (var f = new Font("Segoe UI", 9.5f))
        {
            Dot(g, f, 28, 70, !checkedOnce ? Ui.Dim : serverUp ? Ui.Green : Ui.Red, !checkedOnce ? "Đang hỏi server..." : serverUp ? "Server đang mở" : "Server chưa mở");
            if (cfg.Server.StartsWith("26.")) Dot(g, f, 190, 70, !checkedOnce ? Ui.Dim : vpnUp ? Ui.Green : Ui.Red, vpnUp || !checkedOnce ? "Radmin VPN" : "Radmin VPN chưa bật");
            if (version != "") using (var b = new SolidBrush(Ui.Dim)) g.DrawString("Bản " + version, f, b, new RectangleF(520, 70, 276, 20), new StringFormat { Alignment = StringAlignment.Far });
            using (var b = new SolidBrush(messageColor)) g.DrawString(message, f, b, new RectangleF(24, 352, 772, 20), new StringFormat { Trimming = StringTrimming.EllipsisCharacter, FormatFlags = StringFormatFlags.NoWrap });
        }
        using (var b = new SolidBrush(Ui.Panel)) { g.FillRectangle(b, 24, 126, 772, 216); g.FillRectangle(b, 24, 380, 772, 14); }
        using (var p = new Pen(Ui.Line)) { g.DrawRectangle(p, 24, 126, 772, 216); g.DrawRectangle(p, 24, 380, 772, 14); }
        double v = progress < 0 ? 1 : Math.Min(1, progress);
        if (v > 0) using (var b = new SolidBrush(progress < 0 ? Ui.Line : ready ? Ui.Green : Ui.Gold)) g.FillRectangle(b, 26, 382, (int)(769 * v), 11);
    }
}

static class Program
{
    [STAThread]
    static void Main()
    {
        bool first;
        // the updated launcher starts while the old one is still closing
        using (var mutex = new Mutex(false, "MuSeason22Launcher_" + Math.Abs(AppDomain.CurrentDomain.BaseDirectory.ToLowerInvariant().GetHashCode())))
        {
            try { first = mutex.WaitOne(4000); } catch (AbandonedMutexException) { first = true; }
            if (!first) { MessageBox.Show("Launcher đang mở rồi."); return; }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
            mutex.ReleaseMutex();
        }
    }
}
