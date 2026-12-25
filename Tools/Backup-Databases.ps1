# Sao lưu các database của server ra file .bak (chạy được khi server đang mở), kiểm tra file và xóa bản cũ.
param(
    [string]$ServerInstance = ".\SQLEXPRESS",
    [string]$Prefix = "MuS22_",
    [string]$Destination = "D:\MuBackup",
    [int]$KeepDays = 14
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$connection = New-Object System.Data.SqlClient.SqlConnection "Server=$ServerInstance;Integrated Security=true;Connect Timeout=8"
$connection.Open()
try {
    $command = $connection.CreateCommand()
    $command.CommandTimeout = 600
    if (-not (Test-Path -LiteralPath $Destination)) {
        [void](New-Item -ItemType Directory -Path $Destination)
        $command.CommandText = "SELECT TOP 1 service_account FROM sys.dm_server_services WHERE servicename LIKE 'SQL Server (%'"
        $account = [string]$command.ExecuteScalar()
        & icacls $Destination /grant "${account}:(OI)(CI)M" | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Không cấp được quyền ghi cho $account trên $Destination" }
    }

    $stamp = Get-Date -Format "yyyyMMdd_HHmmss"
    foreach ($name in @("MuOnline", "Events", "Ranking", "BattleCore", "Me_MuOnline")) {
        $file = Join-Path $Destination "${Prefix}${name}_$stamp.bak"
        $command.Parameters.Clear()
        [void]$command.Parameters.AddWithValue("@f", $file)
        $command.CommandText = "BACKUP DATABASE [$Prefix$name] TO DISK = @f WITH COPY_ONLY, CHECKSUM, INIT; RESTORE VERIFYONLY FROM DISK = @f WITH CHECKSUM"
        [void]$command.ExecuteNonQuery()
        Write-Host ("  [OK] {0} ({1:n1} MB)" -f $file, ((Get-Item -LiteralPath $file).Length / 1MB))
    }
} finally {
    $connection.Close()
}

Get-ChildItem -LiteralPath $Destination -Filter "$Prefix*_????????_??????.bak" | Where-Object { $_.LastWriteTime -lt (Get-Date).AddDays(-$KeepDays) } | Remove-Item -Confirm:$false
