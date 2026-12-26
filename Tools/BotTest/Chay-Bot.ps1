# Chạy bot trên server đang bật: tạo tài khoản bot còn thiếu, mở báo cáo, rồi cho bot chơi.
#   .\Chay-Bot.ps1                     12 bot trong 120 phút
#   .\Chay-Bot.ps1 -Bots 24 -Minutes 0 24 bot, chạy tới khi bấm Ctrl+C
param([ValidateRange(1, 60)][int]$Bots = 12, [int]$Minutes = 120, [string]$ServerRoot = "C:\MuServer", [switch]$NoReport)
Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$exe = Join-Path $PSScriptRoot "bin\BotTest.exe"

if (-not (Test-Path -LiteralPath $exe)) {
    & (Join-Path $PSScriptRoot "Build-Bot.ps1")
}

if (-not (Get-Process -Name "IGC.GameServer_R" -ErrorAction SilentlyContinue)) {
    throw "GameServer chưa chạy. Bật server trong MU Control trước."
}

& (Join-Path $PSScriptRoot "Tao-TaiKhoan-Bot.ps1") -Count $Bots -ServerRoot $ServerRoot
$report = Join-Path $PSScriptRoot ("BaoCao\" + (Get-Date -Format "yyyy-MM-dd_HHmm"))
[void](New-Item -ItemType Directory -Force -Path $report)

if (-not $NoReport) {
    $page = Join-Path $report "bao-cao.html"
    [IO.File]::WriteAllText($page, "<meta charset=utf-8><meta http-equiv=refresh content=5>Bot đang vào game, báo cáo hiện sau vài giây.")
    Start-Process $page
}

"Bot đang chạy, báo cáo: $report\bao-cao.html. Bấm Ctrl+C để dừng."
& $exe -bots $Bots -minutes $Minutes -root $ServerRoot -report $report -check 1
