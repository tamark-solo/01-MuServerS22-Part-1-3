// Window of the launcher: server state, automatic update, screen settings and start. The update logic is in Updater.cs.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

namespace Launcher
{
    // sparks in the banner; stands still when Windows animations are off
    public class Embers : FrameworkElement
    {
        class Spark { public double X, Y, Speed, Drift, Size, Phase, Life; public bool Violet; }
        readonly Spark[] sparks = new Spark[70];
        readonly Random rnd = new Random();
        static Brush[] Shades(int r, int g, int b) { return Enumerable.Range(0, 16).Select(i => { var s = new SolidColorBrush(Color.FromArgb((byte)(i * 14), (byte)r, (byte)g, (byte)b)); s.Freeze(); return (Brush)s; }).ToArray(); }
        readonly Brush[] gold = Shades(255, 206, 128), violet = Shades(206, 150, 255);

        public Embers() { for (int i = 0; i < sparks.Length; i++) sparks[i] = Make(true); }
        Spark Make(bool any) { return new Spark { X = rnd.NextDouble() * 1986, Y = any ? rnd.NextDouble() * 734 : 640 + rnd.NextDouble() * 100, Speed = 24 + rnd.NextDouble() * 62, Drift = 10 + rnd.NextDouble() * 30, Size = 1.6 + rnd.NextDouble() * 3.4, Phase = rnd.NextDouble() * 6.3, Life = any ? rnd.NextDouble() : 0, Violet = rnd.Next(3) > 0 }; }

        public void Move(double dt, double time)
        {
            for (int i = 0; i < sparks.Length; i++)
            {
                var s = sparks[i];
                s.Y -= s.Speed * dt; s.X += (Math.Sin(time * 0.9 + s.Phase) * s.Drift + 10) * dt; s.Life += dt * 0.09;
                if (s.Y < -10 || s.Life > 1) sparks[i] = Make(false);
            }
            InvalidateVisual();
        }

        protected override void OnRender(DrawingContext g)
        {
            foreach (var s in sparks) { double a = Math.Min(1, s.Life * 6) * (1 - s.Life); g.DrawEllipse((s.Violet ? violet : gold)[(int)(a * 15)], null, new Point(s.X, s.Y), s.Size, s.Size); }
        }
    }

    public partial class MainWindow : Window
    {
        readonly string root = AppDomain.CurrentDomain.BaseDirectory;
        readonly Settings cfg;
        readonly Updater updater;
        readonly DispatcherTimer timer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(5) };
        readonly CancellationTokenSource stop = new CancellationTokenSource();
        static readonly Brush Good = Solid(0x78D57E), Bad = Solid(0xEF7E92), Warn = Solid(0xF6DAA8), Plain = Solid(0xFDF5EB), Quiet = Solid(0xBDAFD6);
        List<NewsItem> news = new List<NewsItem>();
        bool serverUp, vpnUp, busy, ready, probing, waiting;     // waiting: an update is there, the game has to be closed first
        DateTime retry = DateTime.MinValue, look = DateTime.MinValue;
        double last;
        int slide, players = -1;
        readonly Stopwatch clock = Stopwatch.StartNew();

        static Brush Solid(int rgb) { var b = new SolidColorBrush(Color.FromRgb((byte)(rgb >> 16), (byte)(rgb >> 8), (byte)rgb)); b.Freeze(); return b; }
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int what, ref int value, int size);

        public MainWindow()
        {
            InitializeComponent();
            cfg = Settings.Load(Path.Combine(root, "launcher.ini"));
            updater = new Updater(root, "http://" + cfg.Server + ":" + cfg.Update + "/", PublicKey.Xml);
            updater.Progress = (t, v) => Dispatcher.BeginInvoke((Action)(() => { if (busy) Show(t, Plain, v); }));
            VpnRow.Visibility = cfg.Server.StartsWith("26.") ? Visibility.Visible : Visibility.Collapsed;
            // the picture of the kit has a stray line at its left
            NextButton.Tag = new CroppedBitmap(new BitmapImage(new Uri("pack://application:,,,/Art/09-button-next.png")), new Int32Rect(19, 0, 68, 71));

            SourceInitialized += (s, e) => { int round = 2; try { DwmSetWindowAttribute(new WindowInteropHelper(this).Handle, 33, ref round, 4); } catch (Exception) { } };     // rounded corners of Windows 11
            if (SystemParameters.ClientAreaAnimation) CompositionTarget.Rendering += Frame;
            timer.Tick += async (s, e) =>
            {
                await Probe();
                if (busy || !serverUp) return;
                if (!ready) { if (DateTime.Now > retry && !(waiting && GameRunning())) await Check(false); return; }
                if (DateTime.Now < look) return;
                look = DateTime.Now.AddSeconds(30);
                if (await Task.Run(() => updater.Changed()) && !busy) await Check(false);      // the launcher often stays open for days
            };
            Loaded += async (s, e) =>
            {
                try { Screens.Default(root); } catch (Exception) { }
                ShowScreen();
                try { File.Delete(Assembly.GetEntryAssembly().Location + ".old"); } catch (Exception) { }
                timer.Start();
                var probe = Probe();
                await Check(false);
                await probe;
            };
            Closing += (s, e) => stop.Cancel();
        }

        // about 30 pictures a second, none while the window cannot be seen
        void Frame(object sender, EventArgs e)
        {
            double now = clock.Elapsed.TotalSeconds, dt = now - last;
            if (dt < 0.032 || WindowState == WindowState.Minimized) return;
            last = now;
            Sparks.Move(Math.Min(dt, 0.1), now);
        }

        async Task Probe()
        {
            if (probing) return;
            probing = true;
            vpnUp = !cfg.Server.StartsWith("26.") || NetworkInterface.GetAllNetworkInterfaces().Any(n => n.OperationalStatus == OperationalStatus.Up &&
                n.GetIPProperties().UnicastAddresses.Any(a => a.Address.ToString().StartsWith("26.")));
            bool up = false;
            var time = Stopwatch.StartNew();
            using (var c = new TcpClient())
            {
                try { var t = c.ConnectAsync(cfg.Server, cfg.Port); up = await Task.WhenAny(t, Task.Delay(3000)) == t && c.Connected; }
                catch (Exception) { }
            }
            var ms = time.ElapsedMilliseconds;
            players = up ? await Task.Run(() => updater.Players()) : -1;
            serverUp = up; probing = false;
            ServerDot.Fill = ServerText.Foreground = up ? Good : Bad;
            ServerText.Text = up ? "ONLINE" : "OFFLINE";
            PlayersText.Text = players < 0 ? "-" : players == 0 ? "Chưa có ai" : players + " người";
            PingText.Text = up ? ms + " ms" : "-";
            VpnText.Text = vpnUp ? "Đã bật" : "Chưa bật"; VpnText.Foreground = vpnUp ? Good : Bad;
            Buttons();
        }

        // value: 0..1 progress, -1 working without a known end, -2 only a message (it takes the place of the meter)
        void Show(string text, Brush color, double value)
        {
            StatusText.Text = text; StatusText.Foreground = color;
            StatusMark.Data = Geometry.Parse(value == -2 ? "M 25,13 L 25,28 M 25,36 L 25,36.5" : "M 14,26 L 23,35 L 37,17");
            StatusMark.Stroke = value == 1 ? Good : value == -2 ? color : Quiet;
            Meter.Visibility = value == -2 ? Visibility.Collapsed : Visibility.Visible;
            StatusText.Width = value == -2 ? 1800 : 420;
            double v = Math.Max(0, Math.Min(1, value));
            Bar.Rect = new Rect(0, 0, v <= 0 ? 0 : 578 + 1174 * v + (v == 1 ? 60 : 0), 1520);
            PercentText.Text = value < 0 ? "" : (int)(v * 100) + "%";
            if (busy) PlayButton.Content = value > 0 && value < 1 ? "UPDATING" : "CHECKING";
        }

        void Buttons()
        {
            PlayButton.IsEnabled = ready && !busy && serverUp;
            if (!busy) PlayButton.Content = !ready ? "NOT READY" : serverUp ? "START GAME" : "OFFLINE";
        }

        async Task Check(bool full)
        {
            if (busy) return;
            busy = true; ready = false; waiting = false;
            Buttons();
            Show("Đang kiểm tra", Plain, -1);
            try
            {
                byte[] raw = null;
                Manifest wanted = null;
                string text = null;
                await Task.Run(() => { wanted = updater.Fetch(out raw); text = updater.News(); });
                if (text != null) { news = NewsItem.Parse(text); Slide(0); Card1.ToolTip = news.Count > 0 ? news[0].Title : null; }
                var need = await Task.Run(() => updater.Missing(wanted, full, stop.Token));
                var installed = updater.Installed();
                if (need.Count > 0 || installed == null || installed.Version != wanted.Version)
                {
                    waiting = need.Count > 0 && GameRunning();
                    if (waiting) throw new UpdateException("Có bản cập nhật mới. Hãy tắt game, Launcher sẽ tự cài.");
                    if (await Task.Run(() => updater.Apply(wanted, raw, need, stop.Token)))
                    {
                        Process.Start(new ProcessStartInfo(Assembly.GetEntryAssembly().Location) { WorkingDirectory = root, UseShellExecute = true });
                        Close();
                        return;
                    }
                }
                var v = wanted.Version.ToString();
                VersionText.Text = v.Length == 14 ? string.Format("Bản {0}/{1} {2}:{3}", v.Substring(6, 2), v.Substring(4, 2), v.Substring(8, 2), v.Substring(10, 2)) : "Bản " + v;
                ready = true;
                busy = false;
                Show(full ? "Xong, đã sửa " + need.Count + " file" : "Game đã là bản mới nhất", Plain, 1);
            }
            catch (OperationCanceledException) { }
            catch (UpdateException ex) { Show(ex.Message, Bad, -2); }
            catch (System.Net.WebException) { Show(vpnUp ? "Chưa nối được tới máy cập nhật. Hãy hỏi chủ server đã mở máy chưa." : "Hãy bật Radmin VPN và vào mạng của server.", Warn, -2); }
            catch (Exception ex) { Show("Lỗi khi cập nhật: " + ex.Message, Bad, -2); }
            finally
            {
                busy = false;
                retry = DateTime.Now.AddSeconds(20);
                Buttons();
            }
        }

        bool GameRunning()
        {
            var path = Path.GetFullPath(Path.Combine(root, "main.exe"));
            return Process.GetProcessesByName("main").Any(p => { try { return string.Equals(p.MainModule.FileName, path, StringComparison.OrdinalIgnoreCase); } catch (Exception) { return true; } });
        }

        async void Play(object sender, RoutedEventArgs e)
        {
            if (busy || !ready) return;
            PlayButton.IsEnabled = false;
            if (await Task.Run(() => updater.Changed())) await Check(false);
            Buttons();
            if (busy || !ready) return;
            try
            {
                Process.Start(new ProcessStartInfo(Path.Combine(root, "main.exe")) { WorkingDirectory = root, UseShellExecute = true });
                WindowState = WindowState.Minimized;
            }
            catch (Exception ex) { Show("Không mở được game: " + ex.Message, Bad, -2); }
        }

        // ------------------------------------------------------------ window
        void Drag(object sender, MouseButtonEventArgs e) { if (e.ButtonState == MouseButtonState.Pressed) DragMove(); }
        void Small(object sender, RoutedEventArgs e) { WindowState = WindowState.Minimized; }
        void Exit(object sender, RoutedEventArgs e) { Close(); }

        void Resize(object sender, RoutedEventArgs e)
        {
            var area = SystemParameters.WorkArea;
            double w = Width > 1210 ? 1200 : Math.Min(1680, Math.Min(area.Width, area.Height * 2688 / 1520)), h = Math.Round(w * 1520 / 2688);
            Left = Math.Max(area.Left, Math.Min(area.Right - w, Left + (Width - w) / 2)); Top = Math.Max(area.Top, Math.Min(area.Bottom - h, Top + (Height - h) / 2));
            Width = w; Height = h;
        }

        // ------------------------------------------------------------ banner: the season, then the newest news
        void Slide(int to)
        {
            int count = 1 + Math.Min(3, news.Count);
            slide = (to % count + count) % count;
            var item = slide == 0 ? null : news[slide - 1];
            HeroTitle.FontFamily = HeroText.FontFamily = (FontFamily)FindResource(item == null ? "Display" : "Title");      // Cinzel has no Vietnamese letters
            HeroTitle.FontSize = item == null ? 112 : 74;
            HeroTitle.Text = item == null ? "SEASON 22" : item.Title;
            HeroText.Text = item == null ? "A NEW LEGEND BEGINS" : item.Kind + ", " + item.Date;
        }
        void Previous(object sender, RoutedEventArgs e) { Slide(slide - 1); }
        void Next(object sender, RoutedEventArgs e) { Slide(slide + 1); }
        void Home(object sender, RoutedEventArgs e) { Slide(0); }
        void Explore(object sender, RoutedEventArgs e) { if (slide == 0) AllNews(sender, e); else Open_("Tin tức", new[] { news[slide - 1] }, ""); }

        // ------------------------------------------------------------ pages
        TextBlock Line(string text, double size, Brush color, double below, bool title = false)
        {
            return new TextBlock { Text = text, FontSize = size, Foreground = color, Margin = new Thickness(0, 0, 0, below), TextWrapping = TextWrapping.Wrap, FontFamily = title ? (FontFamily)FindResource("Title") : FontFamily, FontWeight = title ? FontWeights.Bold : FontWeights.Normal };
        }

        void OpenPage(string title)
        {
            ServerList.Visibility = Visibility.Collapsed;
            PageTitle.Text = title;
            Page.Children.Clear();
            PageScroll.ScrollToTop();
            Layer.Visibility = Visibility.Visible;
            CloseButton.Focus();
        }

        void Open_(string title, IEnumerable<NewsItem> items, string empty)
        {
            OpenPage(title);
            foreach (var n in items)
            {
                Page.Children.Add(Line(n.Kind + ", " + n.Date, 28, Quiet, 4));
                Page.Children.Add(Line(n.Title, 44, Plain, 6, true));
                Page.Children.Add(Line(n.Body, 33, Solid(0xDCD0EC), 40));
            }
            if (Page.Children.Count == 0) Page.Children.Add(Line(empty, 34, Quiet, 0));
        }

        void AllNews(object sender, RoutedEventArgs e) { Open_("Tin tức", news.Take(20), "Chưa có tin nào."); }
        void EventNews(object sender, RoutedEventArgs e) { Open_("Sự kiện", news.Where(n => n.Kind == "Sự kiện"), "Chưa có sự kiện nào. Khi có lịch mới, chủ server sẽ đăng ở đây."); }
        void SiegeNews(object sender, RoutedEventArgs e) { Open_("Castle Siege", news.Where(n => n.Kind == "Công thành"), "Chưa có lịch công thành. Khi có lịch mới, chủ server sẽ đăng ở đây."); }

        async void Rankings(object sender, RoutedEventArgs e)
        {
            OpenPage("Xếp hạng");
            Page.Children.Add(Line("Đang tải", 34, Quiet, 0));
            var rows = await Task.Run(() => updater.Ranking());
            if (PageTitle.Text != "Xếp hạng") return;
            Page.Children.Clear();
            if (rows == null || rows.Count == 0) { Page.Children.Add(Line(rows == null ? "Chưa lấy được bảng xếp hạng. Hãy thử lại khi server đang mở." : "Chưa có nhân vật nào.", 34, Quiet, 0)); return; }
            for (int i = 0; i < rows.Count; i++)
            {
                var g = new Grid { Margin = new Thickness(0, 0, 0, 14) };
                foreach (var w in new[] { 90.0, 480, 540, 200 }) g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(w) });
                var cells = new[] { (i + 1).ToString(), rows[i][0], rows[i][1], rows[i][2] };
                for (int c = 0; c < 4; c++) { var t = Line(cells[c], 35, c == 0 ? Warn : c == 2 ? Quiet : Plain, 0); t.TextAlignment = c == 3 ? TextAlignment.Right : TextAlignment.Left; Grid.SetColumn(t, c); g.Children.Add(t); }
                Page.Children.Add(g);
            }
        }

        void ClosePage(object sender, RoutedEventArgs e) { Layer.Visibility = Visibility.Collapsed; }
        void LayerClick(object sender, MouseButtonEventArgs e) { Layer.Visibility = Visibility.Collapsed; }
        void KeepOpen(object sender, MouseButtonEventArgs e) { e.Handled = true; }
        void ToggleServer(object sender, RoutedEventArgs e) { ServerList.Visibility = ServerList.IsVisible ? Visibility.Collapsed : Visibility.Visible; }

        // ------------------------------------------------------------ settings
        void ShowScreen()
        {
            int index; bool full, set;
            Screens.Read(root, out index, out full, out set);
            var modes = Screens.List();
            ScreenText.Text = index >= 0 && index < modes.Count ? modes[index].Width + " x " + modes[index].Height : "Chưa chọn";
        }

        ListBox Choices(string name, IEnumerable<KeyValuePair<string, int>> items, int selected, double width, Action<int> changed)
        {
            var list = new ListBox { Style = (Style)FindResource("Choices"), Margin = new Thickness(0, 0, 0, 14) };
            System.Windows.Automation.AutomationProperties.SetName(list, name);
            foreach (var i in items) { var item = new ListBoxItem { Content = i.Key, Tag = i.Value, Width = width }; list.Items.Add(item); if (i.Value == selected) list.SelectedItem = item; }
            list.SelectionChanged += (s, e) => { var item = list.SelectedItem as ListBoxItem; if (item != null) changed((int)item.Tag); };
            return list;
        }

        Button Action_(string text, Action run) { var b = new Button { Style = (Style)FindResource("Plain"), Content = text }; b.Click += (s, e) => run(); return b; }

        public void OpenSettings(object sender, RoutedEventArgs e)
        {
            OpenPage("Cài đặt");
            int index; bool full, set;
            Screens.Read(root, out index, out full, out set);
            Action save = () =>
            {
                try { Screens.Write(root, index, full); ShowScreen(); }
                catch (Exception ex) { ClosePage(null, null); Show("Không lưu được cài đặt màn hình: " + ex.Message, Bad, -2); }
            };
            Page.Children.Add(Line("Màn hình, có hiệu lực ở lần mở game tiếp theo", 32, Quiet, 16));
            Page.Children.Add(Choices("Kiểu màn hình", new Dictionary<string, int> { { "Cửa sổ", 0 }, { "Toàn màn hình", 1 } }, full ? 1 : 0, 330, v => { full = v == 1; save(); }));
            Page.Children.Add(Choices("Độ phân giải", Screens.List().Select((m, i) => new { m, i }).OrderBy(x => x.m.Width * x.m.Height).Select(x => new KeyValuePair<string, int>(x.m.Width + " x " + x.m.Height, x.i)), index, 236, v => { index = v; save(); }));
            Page.Children.Add(Line("Game", 32, Quiet, 16));
            var row = new WrapPanel();
            row.Children.Add(Action_("Kiểm tra và sửa file", async () => { ClosePage(null, null); await Check(true); }));
            row.Children.Add(Action_("Hướng dẫn", () => Open("HUONG_DAN.txt")));
            row.Children.Add(Action_("Báo lỗi", () => Open("MAU_BAO_LOI.txt")));
            row.Children.Add(Action_("Thư mục game", () => Open("")));
            Page.Children.Add(row);
        }

        void Open(string name)
        {
            try { Process.Start(new ProcessStartInfo(Path.Combine(root, name)) { UseShellExecute = true }); }
            catch (Exception) { ClosePage(null, null); Show("Không thấy " + name + ". Hãy vào Settings, bấm Kiểm tra và sửa file.", Warn, -2); }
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
                var app = new Application();
                app.Run(new MainWindow());
                mutex.ReleaseMutex();
            }
        }
    }
}
