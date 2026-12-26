// Update logic of the launcher, without any window: signed list of files, comparison, download, replacement.
//
// manifest.txt (UTF-8):  MULAUNCHER 1 / version <yyyyMMddHHmmss> / <U|O> <sha256> <size> <path>
//   U = always kept as published, O = only created when missing (files the player changes: macros, volume)
// manifest.sig: base64 of the RSA PKCS#1 SHA-256 signature of the bytes of manifest.txt
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

class Entry
{
    public bool Always;
    public string Hash, Path;
    public long Size;
}

class Manifest
{
    public long Version;
    public readonly Dictionary<string, Entry> Files = new Dictionary<string, Entry>(StringComparer.OrdinalIgnoreCase);

    public static Manifest Parse(byte[] data)
    {
        var lines = Encoding.UTF8.GetString(data).Split('\n').Select(l => l.TrimEnd('\r')).ToArray();
        if (lines.Length < 2 || lines[0] != "MULAUNCHER 1" || !lines[1].StartsWith("version ")) throw new InvalidDataException("Danh sách cập nhật không đúng định dạng.");
        var m = new Manifest { Version = long.Parse(lines[1].Substring(8)) };
        foreach (var line in lines.Skip(2))
        {
            if (line == "") continue;
            var p = line.Split(new[] { ' ' }, 4);
            if (p.Length != 4 || (p[0] != "U" && p[0] != "O") || p[1].Length != 64 || !SafePath(p[3])) throw new InvalidDataException("Dòng không hợp lệ trong danh sách cập nhật: " + line);
            m.Files[p[3]] = new Entry { Always = p[0] == "U", Hash = p[1].ToUpperInvariant(), Size = long.Parse(p[2]), Path = p[3] };
        }
        return m;
    }

    // relative, inside the game folder, and not the launcher's own data
    public static bool SafePath(string path)
    {
        if (string.IsNullOrWhiteSpace(path) || path.IndexOfAny(new[] { ':', '/', '*', '?', '"', '<', '>', '|' }) >= 0 || path.Any(c => c < 32)) return false;
        var parts = path.Split('\\');
        return !parts.Any(p => p == "" || p == "." || p == ".." || p != p.TrimEnd(' ', '.')) && !parts[0].Equals(Updater.DataFolder, StringComparison.OrdinalIgnoreCase);
    }
}

class UpdateException : Exception { public UpdateException(string m) : base(m) { } }

class Updater
{
    public const string DataFolder = "_launcher";
    const int Parallel = 6;

    readonly string root, url, publicKey;
    public Action<string, double> Progress = delegate { };      // text, 0..1 (-1 = unknown)

    public Updater(string root, string url, string publicKey)
    {
        this.root = root; this.url = url.TrimEnd('/') + "/"; this.publicKey = publicKey;
        ServicePointManager.DefaultConnectionLimit = Math.Max(ServicePointManager.DefaultConnectionLimit, Parallel + 2);
    }

    string Data(string name) { return Path.Combine(root, DataFolder, name); }
    string InstalledPath { get { return Data("installed.txt"); } }

    public Manifest Installed()
    {
        try { return File.Exists(InstalledPath) ? Manifest.Parse(File.ReadAllBytes(InstalledPath)) : null; }
        catch (Exception) { return null; }      // damaged: everything is compared again
    }

    byte[] Get(string name, int timeout)
    {
        var r = (HttpWebRequest)WebRequest.Create(url + name);
        r.Proxy = null;
        r.Timeout = r.ReadWriteTimeout = timeout;
        using (var a = r.GetResponse())
        using (var s = a.GetResponseStream())
        using (var m = new MemoryStream()) { s.CopyTo(m); return m.ToArray(); }
    }

    public string News()
    {
        try { return Encoding.UTF8.GetString(Get("news.txt", 5000)).TrimStart('\uFEFF'); }
        catch (Exception) { return null; }
    }

    // players in the game, counted by MuControl; -1 = not known
    public int Players()
    {
        try { int n; return int.TryParse(Encoding.ASCII.GetString(Get("status.txt", 3000)).Trim(), out n) ? n : -1; }
        catch (Exception) { return -1; }
    }

    // best characters, name | class | level, written by MuControl; null = not available
    public List<string[]> Ranking()
    {
        try { return Encoding.UTF8.GetString(Get("ranking.txt", 5000)).Split('\n').Select(l => l.Trim().Split('|')).Where(p => p.Length == 3).Take(20).ToList(); }
        catch (Exception) { return null; }
    }

    // a new version was published since the last Fetch; only the signature is read, the list itself has 5 MB
    string signed;
    public bool Changed()
    {
        try { return signed != null && Encoding.ASCII.GetString(Get("manifest.sig", 4000)).Trim() != signed; }
        catch (Exception) { return false; }
    }

    // the published list, only if it was signed by the owner of the server and is not older than the installed one
    public Manifest Fetch(out byte[] raw)
    {
        // a second try: the list may have been replaced between the two requests
        try { return FetchOnce(out raw); }
        catch (UpdateException) { Thread.Sleep(1500); return FetchOnce(out raw); }
    }

    Manifest FetchOnce(out byte[] raw)
    {
        raw = Get("manifest.txt", 15000);
        var text = Encoding.ASCII.GetString(Get("manifest.sig", 15000)).Trim();
        var signature = Convert.FromBase64String(text);
        using (var rsa = new RSACryptoServiceProvider())
        {
            rsa.PersistKeyInCsp = false;
            rsa.FromXmlString(publicKey);
            if (!rsa.VerifyData(raw, "SHA256", signature)) throw new UpdateException("Bản cập nhật không có chữ ký đúng nên không được cài. Hãy báo chủ server.");
        }
        var m = Manifest.Parse(raw);
        var old = Installed();
        if (old != null && m.Version < old.Version) throw new UpdateException("Bản trên server cũ hơn bản đang cài. Hãy báo chủ server.");
        signed = text;
        return m;
    }

    public static string HashFile(string path)
    {
        using (var sha = SHA256.Create())
        using (var f = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete, 1 << 16))
            return BitConverter.ToString(sha.ComputeHash(f)).Replace("-", "");
    }

    // full = reads every file (repair); otherwise size and the list of the last update are enough
    public List<Entry> Missing(Manifest wanted, bool full, CancellationToken stop)
    {
        var old = Installed();
        var need = new List<Entry>();
        int done = 0;
        System.Threading.Tasks.Parallel.ForEach(wanted.Files.Values, new ParallelOptions { MaxDegreeOfParallelism = full ? 4 : 8, CancellationToken = stop }, e =>
        {
            var info = new FileInfo(Path.Combine(root, e.Path));
            bool bad;
            if (!info.Exists) bad = true;
            else if (!e.Always) bad = false;
            else if (info.Length != e.Size) bad = true;
            else
            {
                Entry before = null;
                bool known = !full && old != null && old.Files.TryGetValue(e.Path, out before) && before.Hash == e.Hash;
                bad = !known && HashFile(info.FullName) != e.Hash;
            }
            if (bad) lock (need) need.Add(e);
            int n = Interlocked.Increment(ref done);
            if (n % 200 == 0) Progress(full ? "Đang kiểm tra toàn bộ file..." : "Đang so sánh file...", (double)n / wanted.Files.Count);
        });
        return need.OrderBy(e => e.Path, StringComparer.OrdinalIgnoreCase).ToList();
    }

    string Download(Entry e, string folder, Action<long> got, CancellationToken stop)
    {
        var temp = Path.Combine(folder, e.Hash + ".tmp");
        if (File.Exists(temp) && new FileInfo(temp).Length == e.Size && HashFile(temp) == e.Hash) { got(e.Size); return temp; }
        for (int attempt = 1; ; attempt++)
        {
            long received = 0;
            try
            {
                var r = (HttpWebRequest)WebRequest.Create(url + "files/" + e.Hash);
                r.Proxy = null;
                r.Timeout = r.ReadWriteTimeout = 30000;
                using (var a = r.GetResponse())
                using (var s = a.GetResponseStream())
                using (var f = File.Create(temp))
                {
                    var buffer = new byte[1 << 16];
                    int n;
                    while ((n = s.Read(buffer, 0, buffer.Length)) > 0)
                    {
                        stop.ThrowIfCancellationRequested();
                        received += n;
                        if (received > e.Size) throw new IOException("File tải về dài hơn dự kiến.");
                        f.Write(buffer, 0, n);
                        got(n);
                    }
                }
                if (received == e.Size && HashFile(temp) == e.Hash) return temp;
                throw new IOException("File tải về không khớp.");
            }
            catch (Exception ex)
            {
                got(-received);
                if (ex is OperationCanceledException) throw;
                if (attempt == 3) throw new UpdateException("Không tải được " + e.Path + ": " + ex.Message);
                Thread.Sleep(700 * attempt);
            }
        }
    }

    // returns true when the running launcher itself was replaced and has to be started again
    public bool Apply(Manifest wanted, byte[] raw, List<Entry> need, CancellationToken stop)
    {
        var folder = Data("download");
        Directory.CreateDirectory(folder);
        long total = need.Sum(e => e.Size), received = 0;
        var free = new DriveInfo(Path.GetPathRoot(Path.GetFullPath(root))).AvailableFreeSpace;
        if (free < total + (100L << 20)) throw new UpdateException(string.Format("Ổ đĩa không đủ chỗ: cần thêm {0:n0} MB.", (total + (100L << 20) - free) / 1048576 + 1));

        Action<long> got = n =>
        {
            long now = Interlocked.Add(ref received, n);
            Progress(string.Format("Đang tải {0:n1} / {1:n1} MB ({2:n0} file)", now / 1048576.0, total / 1048576.0, need.Count), total == 0 ? 1 : (double)now / total);
        };
        // the same content may be used by several files: each content is downloaded once
        var groups = need.GroupBy(e => e.Hash).ToList();
        try
        {
            System.Threading.Tasks.Parallel.ForEach(groups, new ParallelOptions { MaxDegreeOfParallelism = Parallel, CancellationToken = stop }, g =>
            {
                Download(g.First(), folder, got, stop);
                got(g.Skip(1).Sum(e => e.Size));
            });
        }
        catch (AggregateException ex) { throw ex.Flatten().InnerExceptions.OfType<UpdateException>().FirstOrDefault() ?? ex.Flatten().InnerException; }

        // everything is here and verified: only now the game files are touched
        Progress("Đang cài...", -1);
        var self = Path.GetFullPath(System.Reflection.Assembly.GetEntryAssembly().Location);
        bool restart = false;
        var uses = need.GroupBy(e => e.Hash).ToDictionary(g => g.Key, g => g.Count());
        foreach (var e in need)
        {
            var target = Path.GetFullPath(Path.Combine(root, e.Path));
            Directory.CreateDirectory(Path.GetDirectoryName(target));
            try
            {
                if (target.Equals(self, StringComparison.OrdinalIgnoreCase))
                {
                    var old = target + ".old";      // a running program can be renamed, not overwritten
                    if (File.Exists(old)) File.Delete(old);
                    File.Move(target, old);
                    restart = true;
                }
                else if (File.Exists(target)) File.SetAttributes(target, FileAttributes.Normal);
                var temp = Path.Combine(folder, e.Hash + ".tmp");
                if (--uses[e.Hash] > 0) { File.Copy(temp, target, true); continue; }
                if (File.Exists(target)) File.Delete(target);
                File.Move(temp, target);
            }
            catch (Exception ex) { throw new UpdateException("Không ghi được " + e.Path + ". Hãy tắt game rồi thử lại. (" + ex.Message + ")"); }
        }

        var before = Installed();
        if (before != null)
            foreach (var e in before.Files.Values.Where(x => x.Always && !wanted.Files.ContainsKey(x.Path)))
                try { File.Delete(Path.Combine(root, e.Path)); } catch (Exception) { }

        File.WriteAllBytes(InstalledPath + ".new", raw);
        if (File.Exists(InstalledPath)) File.Delete(InstalledPath);
        File.Move(InstalledPath + ".new", InstalledPath);
        try { Directory.Delete(folder, true); } catch (Exception) { }
        return restart;
    }
}
