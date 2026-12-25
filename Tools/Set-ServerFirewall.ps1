# Tường lửa Windows cho server test qua Radmin VPN. Chạy trong PowerShell bằng quyền quản trị.
# Mở cổng game và cổng cập nhật của Launcher (44480) chỉ cho dải VPN 26.0.0.0/8; chặn từ bên ngoài các cổng nội bộ (DataServer, UDP của ConnectServer, SQL).
# Kết nối trong cùng máy (127.0.0.1) không bị ảnh hưởng. -Remove để gỡ.
param([switch]$Remove, [string]$ServerRoot = "C:\MuServer")

$ErrorActionPreference = "Stop"
$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) { throw "Hãy mở PowerShell bằng quyền quản trị rồi chạy lại." }

$group = "MU S22 Tester"
Get-NetFirewallRule -Group $group -ErrorAction SilentlyContinue | Remove-NetFirewallRule
if ($Remove) { Write-Host "Đã gỡ các luật của '$group'."; exit 0 }

# rules Windows added when the "allow access" window was accepted: they open every port of the programs to everybody
Get-NetFirewallApplicationFilter | Where-Object { $_.Program -like "$ServerRoot\*" } | Get-NetFirewallRule | Where-Object { $_.Direction -eq "Inbound" } | Remove-NetFirewallRule

$common = @{ Group = $group; Direction = "Inbound"; Profile = "Any" }
[void](New-NetFirewallRule @common -DisplayName "MU cổng game (VPN)" -Action Allow -Protocol TCP -LocalPort 44405, 56900, 56912, 56913, 56914, 56915, 56980, 44480 -RemoteAddress 26.0.0.0/8)
[void](New-NetFirewallRule @common -DisplayName "MU chặn cổng nội bộ TCP" -Action Block -Protocol TCP -LocalPort 56906, 56960, 56970, 56706, 56760, 56770, 1433)
[void](New-NetFirewallRule @common -DisplayName "MU chặn cổng nội bộ UDP" -Action Block -Protocol UDP -LocalPort 55667, 1434)
Get-NetFirewallRule -Group $group | ForEach-Object { Write-Host ("  [OK] {0}: {1}" -f $_.DisplayName, $_.Action) }
