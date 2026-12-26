# Biên dịch BotTest.exe (cần khi mã bot hoặc gói tin của GameServer thay đổi).
Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $vswhere -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find "MSBuild\**\Bin\MSBuild.exe" | Where-Object {
    $root = Split-Path (Split-Path (Split-Path $_ -Parent) -Parent) -Parent
    if ((Split-Path $root -Leaf) -eq "MSBuild") { $root = Split-Path $root -Parent }
    Get-ChildItem -Path (Join-Path $root "MSBuild\Microsoft\VC") -Filter "v143" -Directory -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
} | Select-Object -First 1

if (-not $msbuild) { throw "Không tìm thấy Visual Studio có bộ công cụ v143." }

& $msbuild (Join-Path $PSScriptRoot "BotTest.vcxproj") /m /nologo /v:minimal /p:Configuration=Release /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw "Biên dịch BotTest lỗi." }
