# Database — Scripts SQL de Criação (MU Online Season 22 Part 1-3)

Scripts modulares e idempotentes (**SQL Server 2012+**) reconstruídos diretamente a partir das queries de `zSources/DataServer/`, `MuServer/7. ChatServer/config.ini` e `MuServer/Data/Plugins/LuaAPI/SQL Scripts/CoinExchange.sql`.

## Bancos Criados

| Banco | Papel | `IGC_Config.db_version` | Referência |
| :--- | :--- | :---: | :--- |
| **`MuOnline`** | Realm Principal (`CharacterDB` + `AccountDB` unificados + `ChatServer`) | `2.5.1` | `1. DataServer/config.ini`, `7. ChatServer/config.ini` |
| **`Events`** | Realm Principal (`EventDB`) | — | `1. DataServer/config.ini` |
| **`Ranking`** | Realm Principal (`RankingDB`) | `2.5.0` | `1. DataServer/config.ini` |
| **`BattleCore`** | Realm BattleCore (`CharacterDB` + `EventDB` + `RankingDB`) | `2.5.0` | `1. DataServer_BattleCore/config.ini` |
| **`Me_MuOnline`** | Realm BattleCore (`AccountDB` separado) | `2.5.0` | `1. DataServer_BattleCore/config.ini` |

## Instalação Automática (`sqlcmd`)

```powershell
# Autenticação Windows (exemplo: LocalDB)
powershell -NoProfile -ExecutionPolicy Bypass -File "Database\Install-Databases.ps1" -ServerInstance "(localdb)\MSSQLLocalDB"

# Autenticação SQL Server (exemplo: instância padrão)
powershell -NoProfile -ExecutionPolicy Bypass -File "Database\Install-Databases.ps1" -ServerInstance "localhost" -User "sa" -Password "SUA_SENHA"
```

### Outro conjunto de bancos no mesmo SQL Server

`-Prefix` cria os 5 bancos com outro nome (ex.: `MuS22_MuOnline`), sem tocar em um `MuOnline` de outro servidor:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File "Database\Install-Databases.ps1" -ServerInstance ".\SQLEXPRESS" -Prefix "MuS22_"
```

Depois ajuste `CharacterDB`, `AccountDB`, `EventDB`, `RankingDB` (DataServer) e `Name` (ChatServer) nos `config.ini` de `C:\MuServer\`; `Tools\Sync-MuServer.ps1` preserva esses valores locais.

`Database\New-ServerLogin.ps1` cria o login SQL desse conjunto (pergunta a senha), dá `db_owner` nos 5 bancos e grava usuário, senha e instância nos `config.ini` de `C:\MuServer\`. Execute em um terminal, como administrador do SQL Server.

## Ordem Manual no SSMS

1. `00_CreateDatabases.sql` (executar em `master`)
2. `01_AccountDB_Schema.sql` (executar em `MuOnline` e `Me_MuOnline`)
3. `02_CharacterDB_Tables_Core.sql`, `03_CharacterDB_Tables_S22.sql`, `04_CharacterDB_Procs_Core.sql`, `05_CharacterDB_Procs_S22.sql` (executar em `MuOnline` e `BattleCore`)
4. `06_EventsDB_Schema.sql` (executar em `Events` e `BattleCore`)
5. `07_RankingDB_Schema.sql` (executar em `Ranking` e `BattleCore`)
6. `08_Seed_DefaultData.sql` (multi-DB, seleciona cada banco via `USE`)
7. `..\MuServer\Data\Plugins\LuaAPI\SQL Scripts\CoinExchange.sql` e `..\MuServer\Data\Plugins\LuaAPI\SQL Scripts\SkinShop.sql` (executar em `MuOnline`)

## Banco `MuOnline` já existente (schema original da IGC)

Não execute `01..08` sobre um banco original da IGC: esses scripts recriam procedures feitas para o schema desta pasta. Faça backup e aplique somente as adições (re-executáveis, sem remover dados):

1. `09_Upgrade_Existing_MuOnline.sql` em `MuOnline`: `MEMB_INFO.ServerCode`, `sno__numb CHAR(18)` (ambos usados por `AutoCreateAccount`) e `IGC_ChatServer_MessageLog`.
2. `SkinShop.sql` e `CoinExchange.sql` (`MuServer/Data/Plugins/LuaAPI/SQL Scripts/`) em `MuOnline`.
3. `10_Grant_BattleCore_Access.sql` em `BattleCore`, com `-v LoginName="<login do DataServer>"`.

## Correção para bancos criados antes de 2026-12-27

`11_Fix_PersonalStore_Log.sql` em `MuOnline`: a primeira versão de `IGC_PersonalStore_Log` tinha 7 colunas e o `DataServer` grava 16. Sem a correção, o vendedor da loja pessoal perde o item e não recebe o zen. Pode ser executado com o servidor ligado.

`12_Fix_CastleSiege_Results.sql` em `MuOnline`: as rotinas `WZ_CS_*` respondiam 0 ("falhou") para tudo; agora 1 quando a operação é concluída.

`13_Fix_ArcaBattle_Registration.sql` em `MuOnline`: `IGC_ArcaBattleMarkCntSelect` respondia -1 ("mais de 250 guilds registradas") para toda guild sem Signs of Lord, então nenhuma guild conseguia participar da Arca Battle.

## Observações Importantes

- **`PasswordEncryptType`** em `config.ini`:
  - `0` (`PWENC_NONE`, padrão) e `2` (`PWENC_MD5`) funcionam diretamente com `MEMB_INFO.memb__pwd VARCHAR(64)`.
  - Para `1` (`PWENC_WZMD5`) ou `3` (`PWENC_SHA256`), o `DataServer` lê `memb__pwd` via `GetAsBinary` — altere a coluna para `VARBINARY(32)`.
- **Idempotência:** todos os scripts podem ser re-executados com segurança sem apagar dados existentes de tabelas.
- **Stored procedures S22:** as rotinas críticas (`WZ_CreateCharacter`, `WZ_GetItemSerial*`, `IGC_GetGremoryCaseSerial`, `IGC_GremoryCase*`, `WZ_GuildCreate`, `WZ_Friend*`, `WZ_WriteMail`, `WZ_DelMail`, `WZ_CS_*`, `WZ_IBS_*`, `IGC_DeleteCharacter`, `IGC_ChangeCharacterName`, `IGC_Gens*`, `IGC_StatsSystemLoad`, `IGC_PlayerTop100_*`, `IGC_PersonalStore_AddStore`, `VIPSystem_CheckAccount`, `WZ_CONNECT_MEMB`, `WZ_DISCONNECT_MEMB`, `RankingDB` e `EventsDB`) possuem implementação T-SQL completa; procedures auxiliares de sistemas estendidos (`05_CharacterDB_Procs_S22.sql` e demais `IGC_*`) possuem assinatura e colunas de retorno compatíveis com o `DataServer` para evitar falhas de runtime.
- Após criar os bancos, atualize `SQLServerName`, `User` e `Pass` em `MuServer/1. DataServer/config.ini`, `MuServer/1. DataServer_BattleCore/config.ini` e `MuServer/7. ChatServer/config.ini` e sincronize com `Tools\Sync-MuServer.ps1`.
