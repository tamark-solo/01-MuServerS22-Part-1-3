# Ghi địa chỉ mà người chơi kết nối tới (IP VPN hoặc IP công khai) vào C:\MuServer. Dự án vẫn giữ 127.0.0.1.
# Địa chỉ nội bộ giữa các server (GameServer.ini) không đổi. Mở lại server sau khi chạy.
param(
    [Parameter(Mandatory = $true)]
    [ValidatePattern('^(\d{1,3}\.){3}\d{1,3}$')]
    [string]$Address,
    [string]$ServerRoot = "C:\MuServer"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$raw = [System.Text.Encoding]::GetEncoding(28591)

foreach ($rel in @("2. ConnectServer\ServerList.xml", "Data\MapServerInfo.xml")) {
    $path = Join-Path $ServerRoot $rel
    $regex = [regex]'(<Server\b[^>]*?\bIP=")[^"]*(")'
    $text = [System.IO.File]::ReadAllText($path, $raw)
    $count = $regex.Matches($text).Count
    if ($count -eq 0) { throw "Không thấy IP nào trong $path" }
    [System.IO.File]::WriteAllText($path, $regex.Replace($text, { param($m) $m.Groups[1].Value + $Address + $m.Groups[2].Value }), $raw)
    Write-Host "  [OK] $rel ($count dòng) -> $Address"
}

$path = Join-Path $ServerRoot "1. DataServer\config.ini"
$regex = [regex]'(?m)^([ \t]*ChatServerIP[ \t]*=[ \t]*)[^\r\n]*'
$text = [System.IO.File]::ReadAllText($path, $raw)
if ($regex.Matches($text).Count -ne 1) { throw "Không thấy ChatServerIP trong $path" }
[System.IO.File]::WriteAllText($path, $regex.Replace($text, { param($m) $m.Groups[1].Value + $Address }), $raw)
Write-Host "  [OK] ChatServerIP -> $Address"
