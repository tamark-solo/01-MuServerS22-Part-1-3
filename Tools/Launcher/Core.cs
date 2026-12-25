// Settings of the launcher, screen modes of the game and the news list.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;
using Microsoft.Win32;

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
        var area = System.Windows.Forms.Screen.PrimaryScreen.WorkingArea.Size;
        var best = modes.Where(m => m.Width <= area.Width && m.Height + 40 <= area.Height).OrderByDescending(m => (long)m.Width * m.Height).FirstOrDefault();
        Write(Math.Max(0, modes.IndexOf(best)), false);
    }
}

// news.txt, newest first, entries separated by an empty line:  [dd/MM HH:mm] (kind) title | text
public class NewsItem
{
    public string Date { get; set; }
    public string Kind { get; set; }
    public string Title { get; set; }
    public string Body { get; set; }

    public static List<NewsItem> Parse(string text)
    {
        var list = new List<NewsItem>();
        foreach (Match m in Regex.Matches((text ?? "").Replace("\r", ""), @"^\[(?<d>[^\]\n]*)\][ ]*(\((?<k>[^)\n]{1,20})\)[ ]*)?(?<t>[^|\n]+)(\|(?<b>[^\n]*))?$", RegexOptions.Multiline))
            list.Add(new NewsItem { Date = m.Groups["d"].Value.Trim(), Kind = m.Groups["k"].Success ? m.Groups["k"].Value.Trim() : "Cập nhật", Title = m.Groups["t"].Value.Trim(), Body = m.Groups["b"].Value.Trim() });
        return list;
    }
}
