// MU Control: gives the client updates to the launcher of the players (HTTP, read only).
// Folder = first line of PatchFolder.txt next to MuControl.exe, written by Tools\Publish-Client.ps1. Served: manifest.txt, manifest.sig,
// news.txt, status.txt (number of players), ranking.txt and files/<sha256> of the files named in the manifest, nothing else.
using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Threading;

class PatchServer
{
    public const int Port = 44480;
    readonly string folder;
    readonly HttpListener listener = new HttpListener();
    readonly object gate = new object();
    Dictionary<string, string> files = new Dictionary<string, string>();
    DateTime stamp;
    public string Version = "";
    public long Requests;
    public volatile int Players = -1;       // answered as status.txt
    public volatile string Ranking = "";    // answered as ranking.txt: name|class|level

    public PatchServer(string folder, string prefix)
    {
        this.folder = folder;
        listener.Prefixes.Add(prefix);
        listener.IgnoreWriteExceptions = true;
    }

    public void Start()
    {
        listener.Start();
        Refresh();
        for (int i = 0; i < 8; i++) new Thread(Loop) { IsBackground = true }.Start();
    }

    public void Stop() { try { listener.Close(); } catch (Exception) { } }

    public void Refresh()
    {
        var path = Path.Combine(folder, "manifest.txt");
        lock (gate)
        {
            var now = File.GetLastWriteTimeUtc(path);
            if (now == stamp) return;
            var map = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            var version = "";
            foreach (var line in File.ReadAllLines(path))
            {
                var p = line.Split(new[] { ' ' }, 4);
                if (p.Length == 2 && p[0] == "version") version = p[1];
                if (p.Length == 4 && p[1].Length == 64) map[p[1]] = p[3];
            }
            files = map; Version = version; stamp = now;
        }
    }

    void Loop()
    {
        while (listener.IsListening)
        {
            HttpListenerContext c;
            try { c = listener.GetContext(); }
            catch (Exception) { return; }
            try { Answer(c); }
            catch (Exception) { try { c.Response.Abort(); } catch (Exception) { } }
        }
    }

    void Answer(HttpListenerContext c)
    {
        Interlocked.Increment(ref Requests);
        var name = c.Request.Url.AbsolutePath.TrimStart('/');
        if (name == "status.txt" || name == "ranking.txt")
        {
            var text = System.Text.Encoding.UTF8.GetBytes(name == "status.txt" ? Players.ToString() : Ranking);
            c.Response.ContentLength64 = text.Length;
            c.Response.OutputStream.Write(text, 0, text.Length);
            c.Response.Close();
            return;
        }
        string path = null;
        if (c.Request.HttpMethod == "GET")
        {
            Refresh();
            if (name == "manifest.txt" || name == "manifest.sig" || name == "news.txt") path = Path.Combine(folder, name);
            else if (name.StartsWith("files/"))
            {
                string relative;
                lock (gate) if (files.TryGetValue(name.Substring(6), out relative)) path = Path.Combine(folder, "MuClient", relative);
            }
        }
        if (path == null || !File.Exists(path)) { c.Response.StatusCode = 404; c.Response.Close(); return; }
        using (var f = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete, 1 << 16))
        {
            c.Response.ContentType = "application/octet-stream";
            c.Response.ContentLength64 = f.Length;
            f.CopyTo(c.Response.OutputStream, 1 << 16);
        }
        c.Response.Close();
    }
}
