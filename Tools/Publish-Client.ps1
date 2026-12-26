# Phát hành client cho người chơi: chép MuClient sang thư mục phát, thêm Launcher, lập danh sách file có chữ ký.
# MuControl phát thư mục này (cổng 44480); Launcher của người chơi tự tải phần thay đổi ở lần mở sau.
#   -News "Tiêu đề | Nội dung"   tin hiện trong Launcher    -Kind "Sửa lỗi"   loại tin (mặc định Cập nhật)    -Zip   tạo thêm file zip cho người cài lần đầu
param(
    [string]$News = "",
    [ValidateSet("Cập nhật", "Sửa lỗi", "Sự kiện", "Công thành", "Thông báo")]
    [string]$Kind = "Cập nhật",
    [ValidatePattern('^((\d{1,3}\.){3}\d{1,3})?$')]
    [string]$Address = "",
    [string]$Destination = "D:\MuTester",
    [string]$ServerRoot = "C:\MuServer",
    [switch]$Zip
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$repo = Split-Path $PSScriptRoot -Parent
$source = Join-Path $repo "MuClient"
$patch = Join-Path $Destination "Patch"
$client = Join-Path $patch "MuClient"
$utf8 = New-Object System.Text.UTF8Encoding($false)

if ($Address -eq "") {
    $Address = [regex]::Match([System.IO.File]::ReadAllText((Join-Path $ServerRoot "2. ConnectServer\ServerList.xml")), '<Server\b[^>]*?\bIP="([^"]*)"').Groups[1].Value
}
Write-Host "Địa chỉ server: $Address"

# --- signing key: stays in the profile of the owner, only the public half goes into the launcher
$keyFile = Join-Path $env:USERPROFILE "MuLauncherKey\private.xml"
$publicFile = Join-Path $PSScriptRoot "Launcher\PublicKey.cs"
$rsa = New-Object System.Security.Cryptography.RSACryptoServiceProvider(3072)
$rsa.PersistKeyInCsp = $false
if (Test-Path -LiteralPath $keyFile) {
    $rsa.FromXmlString([System.IO.File]::ReadAllText($keyFile))
} else {
    if (Test-Path -LiteralPath $publicFile) { throw "Không thấy khóa ký $keyFile. Hãy chép lại khóa cũ; khóa mới sẽ làm Launcher của người chơi từ chối bản cập nhật." }
    [void](New-Item -ItemType Directory -Force -Path (Split-Path $keyFile -Parent))
    [System.IO.File]::WriteAllText($keyFile, $rsa.ToXmlString($true), $utf8)
    Write-Host "  [MỚI] Đã tạo khóa ký: $keyFile. Hãy sao lưu file này, không gửi cho ai."
}
$publicText = "// public half of the key of Tools\Publish-Client.ps1`r`nstatic class PublicKey`r`n{`r`n    public const string Xml = `"$($rsa.ToXmlString($false))`";`r`n}`r`n"
if (-not (Test-Path -LiteralPath $publicFile)) { [System.IO.File]::WriteAllText($publicFile, $publicText, $utf8) }
elseif ([System.IO.File]::ReadAllText($publicFile).Replace("`r", "") -ne $publicText.Replace("`r", "")) { throw "PublicKey.cs không khớp với khóa ký." }

# --- launcher
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
& (Join-Path $vs "MSBuild\Current\Bin\MSBuild.exe") (Join-Path $PSScriptRoot "Launcher\Launcher.csproj") /nologo /v:q /p:Configuration=Release /p:Platform=AnyCPU
if ($LASTEXITCODE -ne 0) { throw "Build Launcher lỗi." }

# --- files (option.ini, Data\Sound\Option.ini and Data\Macro.txt of this machine are personal: the published ones stay)
$own = @("Launcher.exe", "launcher.ini", "msvcp140.dll", "vcruntime140.dll") + @(Get-ChildItem (Join-Path $PSScriptRoot "TesterFiles") -File | ForEach-Object { $_.Name })
& robocopy $source $client /MIR /FFT /R:2 /W:1 /MT:8 /NP /NFL /NDL /NJH /NJS /XD (Join-Path $client "_launcher") /XF unpacked_main.exe *.lua *.log *.bak *.dmp CrashLog.txt stack_*.txt LauncherOption.if IGC_DebugConsole.txt README.txt option.ini Macro.txt $own | Out-Null
if ($LASTEXITCODE -ge 8) { throw "Robocopy lỗi mã $LASTEXITCODE" }

& python (Join-Path $PSScriptRoot "ServerInfoEditor\serverinfo_editor.py") (Join-Path $client "Data\Local\ServerInfo.bmd") --set "Connection.IP=$Address" --no-backup | Out-Null
if ($LASTEXITCODE -ne 0) { throw "Không đổi được địa chỉ trong ServerInfo.bmd" }

# no debug window for the players (read by IGC.dll, DllConsole.cpp)
$config = Join-Path $client "config.ini"
$text = [System.IO.File]::ReadAllText($config, [System.Text.Encoding]::GetEncoding(28591))
if ($text -match '(?m)^\[Lua\]') { throw "config.ini đã có mục [Lua]: hãy thêm DisableDebugConsole = 1 trong dự án rồi sửa script này." }
[System.IO.File]::WriteAllText($config, $text.TrimEnd() + "`r`n`r`n[Lua]`r`nDisableDebugConsole = 1`r`n", [System.Text.Encoding]::GetEncoding(28591))

$crt = Get-ChildItem (Join-Path $vs "VC\Redist\MSVC\*\x86\Microsoft.VC143.CRT") -Directory | Sort-Object FullName | Select-Object -Last 1
foreach ($dll in "msvcp140.dll", "vcruntime140.dll") { Copy-Item (Join-Path $crt.FullName $dll) $client -Force }
Copy-Item (Join-Path $PSScriptRoot "Launcher\bin\Release\Launcher.exe") $client -Force
Copy-Item (Join-Path $PSScriptRoot "TesterFiles\*.txt") $client -Force
[System.IO.File]::WriteAllText((Join-Path $client "launcher.ini"), "server=$Address`r`nport=44405`r`nupdate=44480`r`n", $utf8)

# --- signed list (hashes are cached by size and time)
if (-not ("MuPublish" -as [type])) {
Add-Type -TypeDefinition @"
using System; using System.Collections.Generic; using System.Collections.Concurrent; using System.IO; using System.Linq; using System.Security.Cryptography; using System.Threading.Tasks;
public static class MuPublish
{
    public static string[] List(string root, string cacheFile, string[] once)
    {
        root = Path.GetFullPath(root).TrimEnd('\\') + "\\";
        var cache = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        if (File.Exists(cacheFile)) foreach (var l in File.ReadAllLines(cacheFile)) { int i = l.LastIndexOf('|'); if (i > 0) cache[l.Substring(0, i)] = l.Substring(i + 1); }
        var keep = new ConcurrentBag<string>(); var lines = new ConcurrentBag<Tuple<string, string>>();
        Parallel.ForEach(new DirectoryInfo(root).EnumerateFiles("*", SearchOption.AllDirectories), new ParallelOptions { MaxDegreeOfParallelism = 4 }, f =>
        {
            var path = f.FullName.Substring(root.Length);
            if (path.StartsWith("_launcher\\", StringComparison.OrdinalIgnoreCase)) return;
            var key = path + "|" + f.Length + "|" + f.LastWriteTimeUtc.Ticks; string hash;
            if (!cache.TryGetValue(key, out hash))
                using (var sha = SHA256.Create()) using (var s = f.OpenRead()) hash = BitConverter.ToString(sha.ComputeHash(s)).Replace("-", "");
            keep.Add(key + "|" + hash);
            lines.Add(Tuple.Create(path, (once.Contains(path, StringComparer.OrdinalIgnoreCase) ? "O " : "U ") + hash + " " + f.Length + " " + path));
        });
        File.WriteAllLines(cacheFile, keep);
        return lines.OrderBy(l => l.Item1, StringComparer.OrdinalIgnoreCase).Select(l => l.Item2).ToArray();
    }
}
"@
}
$lines = [MuPublish]::List($client, (Join-Path $patch "hashcache.txt"), @("Data\Macro.txt", "Data\Sound\Option.ini"))

$manifest = Join-Path $patch "manifest.txt"
$before = @{}
if (Test-Path -LiteralPath $manifest) { foreach ($l in [System.IO.File]::ReadAllLines($manifest)) { $p = $l.Split([char[]]" ", 4); if ($p.Length -eq 4) { $before[$p[3]] = $p[1] } } }
$changed = New-Object System.Collections.Generic.List[string]
$bytes = 0L
$now = @{}
foreach ($l in $lines) { $p = $l.Split([char[]]" ", 4); $now[$p[3]] = $true; if ($before[$p[3]] -ne $p[1]) { $changed.Add($p[3]); $bytes += [long]$p[2] } }
$removed = @($before.Keys | Where-Object { -not $now.ContainsKey($_) })

if ($News -ne "") {
    $newsFile = Join-Path $patch "news.txt"
    $old = if (Test-Path -LiteralPath $newsFile) { [System.IO.File]::ReadAllText($newsFile) } else { "" }
    [System.IO.File]::WriteAllText($newsFile, "[$(Get-Date -Format 'dd/MM HH:mm')] ($Kind) $News`r`n`r`n$old", $utf8)
}

if ($changed.Count -eq 0 -and $removed.Count -eq 0) {
    Write-Host "Client không có gì thay đổi, không phát hành bản mới."
} else {
    $version = Get-Date -Format "yyyyMMddHHmmss"
    $raw = $utf8.GetBytes("MULAUNCHER 1`r`nversion $version`r`n" + ($lines -join "`r`n") + "`r`n")
    $signature = $rsa.SignData($raw, "SHA256")
    [System.IO.File]::WriteAllText((Join-Path $patch "manifest.sig"), [Convert]::ToBase64String($signature))
    [System.IO.File]::WriteAllBytes($manifest, $raw)
    [void](New-Item -ItemType Directory -Force -Path (Join-Path $client "_launcher"))
    [System.IO.File]::WriteAllBytes((Join-Path $client "_launcher\installed.txt"), $raw)
    Write-Host ("[OK] Đã phát hành bản {0}: {1} file mới hoặc đổi ({2:n1} MB), {3} file bỏ, tổng {4} file." -f $version, $changed.Count, ($bytes / 1MB), $removed.Count, $lines.Count)
    $changed | Select-Object -First 15 | ForEach-Object { Write-Host "     $_" }
}
[System.IO.File]::WriteAllText((Join-Path $ServerRoot "PatchFolder.txt"), $patch, $utf8)

if ($Zip) {
    $file = Join-Path $Destination "MuClient_Tester.zip"
    if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::CreateFromDirectory($client, $file, [System.IO.Compression.CompressionLevel]::Fastest, $true)
    Write-Host ("[OK] {0} ({1:n2} GB)" -f $file, ((Get-Item -LiteralPath $file).Length / 1GB))
}
$rsa.Dispose()
