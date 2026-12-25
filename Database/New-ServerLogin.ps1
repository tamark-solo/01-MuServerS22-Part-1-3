# Tao tai khoan SQL rieng cho server: hoi mat khau, cap quyen db_owner tren cac database cua bo nay
# va ghi tai khoan vao config.ini trong C:\MuServer. Khong dung toi database hay tai khoan khac.
param(
    [string]$ServerInstance = ".\SQLEXPRESS",
    [ValidatePattern('^[A-Za-z0-9_]+$')]
    [string]$LoginName = "mus22",
    [ValidatePattern('^[A-Za-z0-9_]*$')]
    [string]$Prefix = "MuS22_",
    [string]$ServerRoot = "C:\MuServer",
    [switch]$ResetPassword
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function ConvertTo-PlainText {
    param([System.Security.SecureString]$Value)
    $ptr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($Value)
    try { return [Runtime.InteropServices.Marshal]::PtrToStringBSTR($ptr) }
    finally { [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($ptr) }
}

# the servers paste the password into an ODBC string without quoting it (same rules as MuControl)
function Get-PasswordProblem {
    param([string]$Value)
    if ($Value.Length -lt 8 -or $Value.Length -gt 60) { return "Mật khẩu phải dài từ 8 đến 60 ký tự." }
    if ($Value -notmatch '^[\x21-\x7E]+$') { return "Chỉ dùng chữ không dấu, số và ký hiệu, không có dấu cách." }
    if ($Value -match '[;{}]' -or $Value -match '^["'']') { return "Không dùng ký tự ; { } và không bắt đầu bằng dấu nháy." }
    return $null
}

function Set-IniValues {
    param([string]$Path, [string]$Section, [hashtable]$Values)
    $raw = [System.Text.Encoding]::GetEncoding(28591)
    $text = [System.IO.File]::ReadAllText($Path, $raw)
    foreach ($key in $Values.Keys) {
        $value = $Values[$key]
        $regex = [regex]("(?ms)(^[ \t]*\[" + [regex]::Escape($Section) + "\](?:(?!^[ \t]*\[).)*?^[ \t]*" + [regex]::Escape($key) + "[ \t]*=[ \t]*)([^\r\n]*)")
        if (-not $regex.IsMatch($text)) { throw "Không thấy dòng $key trong [$Section] của $Path" }
        $text = $regex.Replace($text, { param($m) $m.Groups[1].Value + $value }, 1)
    }
    [System.IO.File]::WriteAllText($Path, $text, $raw)
}

$databases = @("MuOnline", "Events", "Ranking", "BattleCore", "Me_MuOnline") | ForEach-Object { "$Prefix$_" }

$password = ConvertTo-PlainText (Read-Host "Đặt mật khẩu cho tài khoản SQL '$LoginName'" -AsSecureString)
$problem = Get-PasswordProblem $password
if ($problem) { throw $problem }
if ($password -cne (ConvertTo-PlainText (Read-Host "Gõ lại mật khẩu" -AsSecureString))) { throw "Hai lần gõ không giống nhau." }

$connection = New-Object System.Data.SqlClient.SqlConnection "Server=$ServerInstance;Integrated Security=true;Connect Timeout=8"
$connection.Open()
try {
    $command = $connection.CreateCommand()
    $command.CommandText = "SELECT CASE WHEN SUSER_ID(@l) IS NULL THEN 0 ELSE 1 END"
    [void]$command.Parameters.AddWithValue("@l", $LoginName)
    $exists = [int]$command.ExecuteScalar() -eq 1
    if ($exists -and -not $ResetPassword) { throw "Tài khoản '$LoginName' đã có. Thêm -ResetPassword để đổi mật khẩu của nó." }

    $verb = if ($exists) { "ALTER" } else { "CREATE" }
    $command.CommandText = "DECLARE @s NVARCHAR(MAX) = N'$verb LOGIN ' + QUOTENAME(@l) + N' WITH PASSWORD = N''' + REPLACE(@p, N'''', N'''''') + N''''; EXEC (@s);"
    [void]$command.Parameters.AddWithValue("@p", $password)
    [void]$command.ExecuteNonQuery()

    $command.Parameters.Clear()
    foreach ($database in $databases) {
        $command.CommandText = "USE [$database]; IF DATABASE_PRINCIPAL_ID(N'$LoginName') IS NULL CREATE USER [$LoginName] FOR LOGIN [$LoginName]; ALTER ROLE db_owner ADD MEMBER [$LoginName];"
        [void]$command.ExecuteNonQuery()
        Write-Host "  [OK] quyền trên $database"
    }
} finally {
    $connection.Close()
}

foreach ($folder in @("1. DataServer", "1. DataServer_BattleCore")) {
    Set-IniValues -Path (Join-Path $ServerRoot "$folder\config.ini") -Section "SQL" -Values @{ User = $LoginName; Pass = $password; SQLServerName = $ServerInstance }
}
Set-IniValues -Path (Join-Path $ServerRoot "7. ChatServer\config.ini") -Section "Database" -Values @{ User = $LoginName; Password = $password; Address = $ServerInstance }

$test = New-Object System.Data.SqlClient.SqlConnection
$builder = New-Object System.Data.SqlClient.SqlConnectionStringBuilder
$builder["Data Source"] = $ServerInstance
$builder["Initial Catalog"] = "${Prefix}MuOnline"
$builder["User ID"] = $LoginName
$builder["Password"] = $password
$test.ConnectionString = $builder.ConnectionString
$test.Open()
$test.Close()
Write-Host "Xong: đăng nhập được bằng '$LoginName' và đã ghi vào config.ini trong $ServerRoot."
