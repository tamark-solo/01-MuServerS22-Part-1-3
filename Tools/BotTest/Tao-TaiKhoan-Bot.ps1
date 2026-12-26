# Tạo tài khoản riêng cho bot (bottest01, bottest02, ...) trong database của server đang chạy. Chỉ thêm tài khoản chưa có.
#   -Count 60      số tài khoản      -Remove      xóa hết tài khoản và nhân vật của bot (hỏi lại trước khi xóa; tắt bot trước)
param([int]$Count = 60, [string]$ServerRoot = "C:\MuServer", [switch]$Remove, [switch]$Yes)
Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$config = [IO.File]::ReadAllText("$ServerRoot\1. DataServer\config.ini", [Text.Encoding]::GetEncoding(1252))
function Read-Setting([string]$Name) { [regex]::Match($config, "(?m)^\s*$Name\s*=\s*([^\r\n;]*)").Groups[1].Value.Trim() }
$server = Read-Setting "SQLServerName"
$database = Read-Setting "AccountDB"
$characters = Read-Setting "CharacterDB"
$salt = Read-Setting "PasswordEncryptSalt"
if ((Read-Setting "PasswordEncryptType") -ne "3") { throw "Script này chỉ dùng cho mật khẩu SHA256 (PasswordEncryptType = 3)." }

$sql = New-Object System.Data.SqlClient.SqlConnection("Server=$server;Database=$database;Integrated Security=SSPI")
$sql.Open()
try {
    if ($Remove) {
        # every table of the game databases: rows of the bot accounts (bottest01..99) and of their characters
        $clean = $sql.CreateCommand()
        $clean.CommandTimeout = 300
        $clean.CommandText = "CREATE TABLE #Acc (v varchar(20) COLLATE DATABASE_DEFAULT); CREATE TABLE #Chr (v varchar(20) COLLATE DATABASE_DEFAULT); CREATE TABLE #Id (v int);
INSERT #Acc SELECT memb___id FROM MEMB_INFO WHERE memb___id LIKE 'bottest[0-9][0-9]';
INSERT #Chr SELECT Name FROM [$characters].dbo.Character WHERE AccountID LIKE 'bottest[0-9][0-9]';
IF OBJECT_ID('[$characters].dbo.T_CGuid') IS NOT NULL INSERT #Id SELECT g.GUID FROM [$characters].dbo.T_CGuid g JOIN #Chr c ON c.v = g.Name COLLATE DATABASE_DEFAULT;"
        [void]$clean.ExecuteNonQuery()
        $clean.CommandText = "SELECT (SELECT COUNT(*) FROM #Acc), (SELECT COUNT(*) FROM #Chr)"
        $row = $clean.ExecuteReader(); [void]$row.Read(); $accounts = $row.GetInt32(0); $chars = $row.GetInt32(1); $row.Close()

        if (-not $Yes -and (Read-Host "Xóa $accounts tài khoản bot và $chars nhân vật bot? Không lấy lại được. Gõ XOA để đồng ý") -ne "XOA") { "Không xóa gì."; return }

        $kinds = @{ "#Acc" = "AccountID", "account_id", "memb___id", "account", "AccountID1", "AccountID2"
            "#Chr" = "Name", "FriendName", "LeaderName", "PartyLeaderName", "MemberName", "TargetName", "UserName", "UserName1", "UserName2", "character_name", "CharacterName", "CharName", "ApplicantName", "BlockedName", "Player1", "Player2", "Killer", "Victim"
            "#Id" = "CharacterId", "character_id", "UserGUID" }
        $total = 0

        foreach ($db in ($database, $characters, (Read-Setting "EventDB"), (Read-Setting "RankingDB") | Where-Object { $_ } | Select-Object -Unique)) {
            $clean.CommandText = "SELECT t.name, c.name FROM [$db].sys.tables t JOIN [$db].sys.columns c ON c.object_id = t.object_id"
            $columns = @(); $row = $clean.ExecuteReader(); while ($row.Read()) { $columns += , @($row.GetString(0), $row.GetString(1)) }; $row.Close()

            foreach ($pair in $columns) {
                $list = $kinds.Keys | Where-Object { $kinds[$_] -contains $pair[1] } | Select-Object -First 1
                if ($pair[0] -eq "AccountCharacter" -and $pair[1] -eq "Id") { $list = "#Acc" }
                if (-not $list) { continue }
                $compare = if ($list -eq "#Id") { "IN (SELECT v FROM #Id)" } else { "COLLATE DATABASE_DEFAULT IN (SELECT v FROM $list)" }
                $clean.CommandText = "DELETE FROM [$db].dbo.[$($pair[0])] WHERE [$($pair[1])] $compare"
                try { $count = $clean.ExecuteNonQuery() } catch { "  bỏ qua $db.$($pair[0]).$($pair[1]): $($_.Exception.InnerException.Message)"; continue }
                if ($count -gt 0) { "  $db.$($pair[0]): $count dòng"; $total += $count }
            }
        }

        "Đã xóa $accounts tài khoản bot, $chars nhân vật, $total dòng dữ liệu."
        return
    }

    $file = Join-Path $PSScriptRoot "bin\matkhau-bot.txt"	# also written by BotTest.exe
    if (-not (Test-Path -LiteralPath $file)) {
        [void](New-Item -ItemType Directory -Force -Path (Split-Path $file -Parent))
        $chars = "abcdefghjkmnpqrstuvwxyz23456789"; $rng = New-Object Security.Cryptography.RNGCryptoServiceProvider; $bytes = New-Object byte[] 10; $rng.GetBytes($bytes)
        [IO.File]::WriteAllText($file, -join ($bytes | ForEach-Object { $chars[$_ % $chars.Length] }))
    }
    $password = [IO.File]::ReadAllText($file).Trim()
    $sha = [Security.Cryptography.SHA256]::Create()
    $new = 0
    for ($i = 1; $i -le $Count; $i++) {
        $id = "bottest{0:00}" -f $i
        $command = $sql.CreateCommand()
        $command.CommandText = "IF NOT EXISTS (SELECT 1 FROM MEMB_INFO WHERE memb___id=@id) INSERT INTO MEMB_INFO (memb___id, memb__pwd, memb_name, sno__numb, mail_addr, mail_chek, bloc_code, ctl1_code, ServerCode) VALUES (@id, @pwd, @id, '111111111111111111', @id + '@local.mu', '1', '0', '0', 0)"
        [void]$command.Parameters.AddWithValue("@id", $id)
        $command.Parameters.Add("@pwd", [Data.SqlDbType]::VarBinary, 32).Value = $sha.ComputeHash([Text.Encoding]::GetEncoding(1252).GetBytes($password + $id + $salt))
        if ($command.ExecuteNonQuery() -gt 0) { $new++ }
    }

    # Magic Gladiator, Dark Lord, Rage Fighter và Grow Lancer chỉ mở khi tài khoản có nhân vật cấp cao: nâng nhân vật mồi của các tài khoản đó
    $open = $sql.CreateCommand()
    $open.CommandText = "UPDATE [$characters].dbo.Character SET cLevel = 260 WHERE AccountID LIKE 'bottest[0-9][0-9]' AND (CAST(RIGHT(AccountID, 2) AS int) - 1) % 16 >= 12 AND cLevel < 260 AND Name NOT LIKE 'BotMG%' AND Name NOT LIKE 'BotDL%' AND Name NOT LIKE 'BotRF%' AND Name NOT LIKE 'BotGL%'"
    $raised = $open.ExecuteNonQuery()
    if ($raised -gt 0) { "Đã nâng $raised nhân vật mồi để mở Magic Gladiator, Dark Lord, Rage Fighter, Grow Lancer." }
    "Đã tạo $new tài khoản mới trong $database (tổng $Count tài khoản bot)."
} finally { $sql.Close() }
