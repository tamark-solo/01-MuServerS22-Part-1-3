param(
    [string]$ServerInstance = "(localdb)\MSSQLLocalDB",
    [string]$User = "",
    [string]$Password = "",
    # Put before every database name, to keep this set apart from another one on the same SQL Server
    [ValidatePattern('^[A-Za-z0-9_]*$')]
    [string]$Prefix = "",
    [switch]$SkipCoinExchange
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$databaseNames = "MuOnline|Events|Ranking|BattleCore|Me_MuOnline"

# 00 and 08 name the databases themselves: returns a copy of the script with the prefixed names
function Get-PrefixedScript {
    param([string]$ScriptPath)

    if ($Prefix -eq "") { return $ScriptPath }
    $text = [System.IO.File]::ReadAllText($ScriptPath)
    $text = [regex]::Replace($text, "(\[|N')($databaseNames)(\]|')", { param($m) $m.Groups[1].Value + $Prefix + $m.Groups[2].Value + $m.Groups[3].Value })
    if ([regex]::IsMatch($text, "(?im)^\s*USE\s+\[?($databaseNames)\]?\s*;?\s*$")) {
        throw "Nome de banco sem prefixo em '$ScriptPath'."
    }
    $copy = Join-Path $tempDir (Split-Path $ScriptPath -Leaf)
    [System.IO.File]::WriteAllText($copy, $text, (New-Object System.Text.UTF8Encoding($true)))
    return $copy
}

function Invoke-SqlFile {
    param(
        [string]$Database,
        [string]$ScriptPath
    )

    if (-not (Test-Path -LiteralPath $ScriptPath)) {
        throw "Script SQL nao encontrado: $ScriptPath"
    }

    $args = @("-S", $ServerInstance, "-d", $Database, "-b", "-I", "-i", $ScriptPath)
    if ($User -ne "") {
        $args += @("-U", $User, "-P", $Password)
    } else {
        $args += @("-E")
    }

    $fileName = Split-Path $ScriptPath -Leaf
    Write-Host "  -> [$Database] $fileName"
    & sqlcmd @args
    if ($LASTEXITCODE -ne 0) {
        throw "Falha ao executar '$fileName' no banco '$Database' (exit code $LASTEXITCODE)."
    }
}

$scriptDir = $PSScriptRoot
$repoRoot = Split-Path $scriptDir -Parent

$tempDir = Join-Path ([System.IO.Path]::GetTempPath()) ("MuInstall_" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $tempDir | Out-Null

try {

Write-Host "=== Instalando bancos MU Online S22 em '$ServerInstance' (prefixo: '$Prefix') ==="

# 1. Criar os 5 bancos
Invoke-SqlFile -Database "master" -ScriptPath (Get-PrefixedScript (Join-Path $scriptDir "00_CreateDatabases.sql"))

# 2. AccountDB (MuOnline e Me_MuOnline)
foreach ($db in @("MuOnline", "Me_MuOnline")) {
    Invoke-SqlFile -Database "$Prefix$db" -ScriptPath (Join-Path $scriptDir "01_AccountDB_Schema.sql")
}

# 3. CharacterDB (MuOnline e BattleCore)
foreach ($db in @("MuOnline", "BattleCore")) {
    Invoke-SqlFile -Database "$Prefix$db" -ScriptPath (Join-Path $scriptDir "02_CharacterDB_Tables_Core.sql")
    Invoke-SqlFile -Database "$Prefix$db" -ScriptPath (Join-Path $scriptDir "03_CharacterDB_Tables_S22.sql")
    Invoke-SqlFile -Database "$Prefix$db" -ScriptPath (Join-Path $scriptDir "04_CharacterDB_Procs_Core.sql")
    Invoke-SqlFile -Database "$Prefix$db" -ScriptPath (Join-Path $scriptDir "05_CharacterDB_Procs_S22.sql")
}

# 4. EventDB (Events e BattleCore)
foreach ($db in @("Events", "BattleCore")) {
    Invoke-SqlFile -Database "$Prefix$db" -ScriptPath (Join-Path $scriptDir "06_EventsDB_Schema.sql")
}

# 5. RankingDB (Ranking e BattleCore)
foreach ($db in @("Ranking", "BattleCore")) {
    Invoke-SqlFile -Database "$Prefix$db" -ScriptPath (Join-Path $scriptDir "07_RankingDB_Schema.sql")
}

# 6. Seeds obrigatorios multi-DB
Invoke-SqlFile -Database "master" -ScriptPath (Get-PrefixedScript (Join-Path $scriptDir "08_Seed_DefaultData.sql"))

# 7. Plugin Lua CoinExchange (em MuOnline)
if (-not $SkipCoinExchange) {
    $coinSql = Join-Path $repoRoot "MuServer\Data\Plugins\LuaAPI\SQL Scripts\CoinExchange.sql"
    if (Test-Path -LiteralPath $coinSql) {
        Invoke-SqlFile -Database "${Prefix}MuOnline" -ScriptPath $coinSql
    }
}

# 8. Plugin Lua SkinShop (em MuOnline)
Invoke-SqlFile -Database "${Prefix}MuOnline" -ScriptPath (Join-Path $repoRoot "MuServer\Data\Plugins\LuaAPI\SQL Scripts\SkinShop.sql")

} finally {
    Remove-Item -LiteralPath $tempDir -Recurse -Force
}

Write-Host "`n=== Instalacao concluida com sucesso! ==="
exit 0
