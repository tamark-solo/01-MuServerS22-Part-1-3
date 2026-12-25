# Đóng gói client cho tester: chép MuClient, bỏ file phân tích, script .lua chưa mã hóa và log, đặt địa chỉ server, nén zip.
param(
    [Parameter(Mandatory = $true)]
    [ValidatePattern('^(\d{1,3}\.){3}\d{1,3}$')]
    [string]$Address,
    [string]$Destination = "D:\MuTester",
    [switch]$NoZip
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$repo = Split-Path $PSScriptRoot -Parent
$source = Join-Path $repo "MuClient"
$client = Join-Path $Destination "MuClient"
$zip = Join-Path $Destination "MuClient_Tester.zip"
$python = (Get-Command python -ErrorAction Stop).Source

# /MIR only touches the folder made by this script
& robocopy $source $client /MIR /FFT /R:2 /W:1 /MT:8 /NP /NFL /NDL /NJH /NJS /XF unpacked_main.exe *.lua *.log *.bak CrashLog.txt IGC_DebugConsole.txt README.txt *.dmp | Out-Null
if ($LASTEXITCODE -ge 8) { throw "Robocopy lỗi mã $LASTEXITCODE" }

$info = Join-Path $client "Data\Local\ServerInfo.bmd"
& $python (Join-Path $PSScriptRoot "ServerInfoEditor\serverinfo_editor.py") $info --set "Connection.IP=$Address" --no-backup | Out-Null
if ($LASTEXITCODE -ne 0) { throw "Không đổi được địa chỉ trong ServerInfo.bmd" }

Copy-Item (Join-Path $PSScriptRoot "TesterFiles\*") $client -Force
Set-Content -LiteralPath (Join-Path $client "che_do_cua_so.reg") -Encoding Unicode -Value @("Windows Registry Editor Version 5.00", "", "[HKEY_CURRENT_USER\Software\Webzen\Mu\Config]", '"FullScreenMode"=dword:00000000', "")

$forbidden = @(Get-ChildItem -LiteralPath $client -Recurse -File | Where-Object { $_.Name -eq "unpacked_main.exe" -or $_.Extension -in ".lua", ".log", ".bak" })
if ($forbidden.Count -gt 0) { throw "Còn file không được gửi: $($forbidden[0].FullName)" }

if (-not $NoZip) {
    if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::CreateFromDirectory($client, $zip, [System.IO.Compression.CompressionLevel]::Fastest, $true)
    Write-Host ("  [OK] {0} ({1:n2} GB)" -f $zip, ((Get-Item -LiteralPath $zip).Length / 1GB))
    Write-Host "  SHA256 $((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash)"
}
Write-Host "  [OK] $client -> $Address"
