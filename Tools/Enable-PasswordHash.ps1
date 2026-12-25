# Đổi mật khẩu người chơi từ chữ thường sang SHA-256 (PasswordEncryptType 3) và tắt tự tạo tài khoản.
# Chỉ chạy khi mọi server đã tắt. Mật khẩu cũ của người chơi vẫn dùng được. Hãy sao lưu trước (Backup-Databases.ps1).
param(
    [string]$ServerInstance = ".\SQLEXPRESS",
    [string]$ServerRoot = "C:\MuServer"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$raw = [System.Text.Encoding]::GetEncoding(28591)
if (Get-Process -Name "IGC.DataServer*", "IGC.GameServer*" -ErrorAction SilentlyContinue) { throw "Hãy tắt server trước." }

$main = Join-Path $ServerRoot "1. DataServer\config.ini"
function Read-Ini([string]$Path, [string]$Key) {
    return [regex]::Match([System.IO.File]::ReadAllText($Path, $raw), "(?m)^[ \t]*$Key[ \t]*=[ \t]*([^\r\n]*)").Groups[1].Value.Trim()
}
if ((Read-Ini $main "PasswordEncryptType") -ne "0") { throw "PasswordEncryptType không phải 0, không đổi gì." }
$database = Read-Ini $main "AccountDB"

$bytes = New-Object byte[] 24
$rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
$rng.GetBytes($bytes)
$rng.Dispose()
$salt = [System.BitConverter]::ToString($bytes).Replace("-", "")

# every file is prepared before anything is written
$files = @{}
foreach ($folder in @("1. DataServer", "1. DataServer_BattleCore")) {
    $path = Join-Path $ServerRoot "$folder\config.ini"
    $text = [System.IO.File]::ReadAllText($path, $raw)
    foreach ($pair in @(@("PasswordEncryptType", "3"), @("PasswordEncryptSalt", $salt), @("AutoCreateAccount", "0"))) {
        $value = $pair[1]
        $regex = [regex]("(?m)^([ \t]*" + $pair[0] + "[ \t]*=[ \t]*)[^\r\n]*")
        if ($regex.Matches($text).Count -ne 1) {
            if ($pair[0] -eq "AutoCreateAccount" -and $path -ne $main) { continue }    # the BattleCore file may not have it (default 0)
            throw "Không thấy $($pair[0]) trong $path"
        }
        $text = $regex.Replace($text, { param($m) $m.Groups[1].Value + $value })
    }
    $files[$path] = $text
}

# same input as DataServer (Sprotocol.cpp) and MuEditor: password + account + salt
$connection = New-Object System.Data.SqlClient.SqlConnection "Server=$ServerInstance;Database=$database;Integrated Security=true;Connect Timeout=8"
$connection.Open()
try {
    $transaction = $connection.BeginTransaction()
    $command = $connection.CreateCommand()
    $command.Transaction = $transaction
    $command.CommandText = "SELECT DATA_TYPE FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_NAME = 'MEMB_INFO' AND COLUMN_NAME = 'memb__pwd'"
    if ($command.ExecuteScalar() -ne "varchar") { throw "Cột memb__pwd của $database không phải varchar, không đổi gì." }
    $command.CommandText = "ALTER TABLE dbo.MEMB_INFO ADD memb__pwd_hash VARBINARY(32) NULL"
    [void]$command.ExecuteNonQuery()
    $command.CommandText = "UPDATE dbo.MEMB_INFO SET memb__pwd_hash = HASHBYTES('SHA2_256', CAST(memb__pwd + memb___id + @salt AS VARCHAR(200)))"
    [void]$command.Parameters.Add("@salt", [System.Data.SqlDbType]::VarChar, 64)
    $command.Parameters["@salt"].Value = $salt
    $count = $command.ExecuteNonQuery()
    $command.Parameters.Clear()
    $command.CommandText = "ALTER TABLE dbo.MEMB_INFO ALTER COLUMN memb__pwd_hash VARBINARY(32) NOT NULL; ALTER TABLE dbo.MEMB_INFO DROP COLUMN memb__pwd; EXEC sp_rename 'dbo.MEMB_INFO.memb__pwd_hash', 'memb__pwd', 'COLUMN'"
    [void]$command.ExecuteNonQuery()

    $transaction.Commit()
    foreach ($path in $files.Keys) { [System.IO.File]::WriteAllText($path, $files[$path], $raw) }
} finally {
    $connection.Close()
}
Write-Host "Xong: đã mã hóa mật khẩu của $count tài khoản trong $database và tắt tự tạo tài khoản."
