# MU Online — Season 22 Part 1-3 (IGC Server Suite)

Workspace completo de servidor, código-fonte C++ e cliente para **MU Online Season 22 Part 1-3** (`main.exe 1.21.28.0`, `unpacked_main.exe 1.21.28.0` limpo, `IGC_dump.dll 22.13.0+13`), baseado na arquitetura **IGC Server Suite**. A `ClientDLL` (`zSources/ClientDLL/` → `MuClient/IGC.dll`) já está **portada para `main.exe 1.21.28.0`** (`957/957` offsets, `34` subsistemas, `IGC_DEBUG_CONSOLE` ativo em `Release|Win32`), e o `GameServer` inclui a camada de tradução de opcodes S22 Part 1-3 (`ProtocolTranslate.cpp`: `211` rotas C2S + `304` rotas S2C).

> **Observação:** Os executáveis compilados do servidor (`.exe`) ficam em `C:\MuServer\` (fora do Git). Compile via `Tools\Sync-MuServer.ps1 -Build` ou `MSBuild.exe` antes de iniciar o servidor.

---

## Estrutura do Projeto

```text
01-MuServerS22 Part 1-1/
├── zSources/                      # Código-fonte C++ (Visual Studio, Toolset v143, Windows SDK 10.0)
│   ├── IGC_Server_Suite_9.5.sln   # Solution agregadora (GameServer, DataServer, ConnectServer, ClientDLL)
│   ├── GameServer.sln             # Solution isolada do GameServer
│   ├── DataServer.sln             # Solution isolada do DataServer
│   ├── ConnectServer.sln          # Solution isolada do ConnectServer
│   ├── IGC_DLL.sln                # Solution isolada da ClientDLL (IGC.dll)
│   ├── GameServer/                # Núcleo do servidor de jogo (x64, ~316 .cpp / ~340 .h) + _port/
│   ├── DataServer/                # JoinServer + DataServer + ExDataServer (x64, ~48 .cpp / ~54 .h)
│   ├── ConnectServer/             # Gateway de conexão TCP/UDP e auto-update (x64/Win32, ~11 .cpp / ~15 .h)
│   ├── ClientDLL/                 # DLL injetada no main.exe do cliente (Win32 obrigatório, ~103 .cpp / ~198 .h) + FreeType/ + _port/
│   ├── Library/                   # Dependências vendored (Boost, Cryptopp, Glee, iniparser, lua, lua54, LuaJIT, MinHook, mpir, Pugixml, Vld)
│   └── dump/                      # Dump REA S22 Part 1-3 (IGC_dump.dll 22.13.0+13, base 0x12590000)
│
├── Database/                      # Scripts SQL idempotentes (00..08_*.sql) + Install-Databases.ps1
│
├── Tools/                         # Ferramentas de build, SigMaker e editores locais
│   ├── Sync-MuServer.ps1          # Build + cópia MuServer/ -> C:\MuServer\ + validação SHA-256 e 9 .exe
│   ├── MainSigMaker.py            # SigMaker x86-32 (generate, scan, apply, make-sig, opcodes)
│   ├── MainSigDB.json             # Banco de assinaturas para main.exe 1.21.28.0 (957 VAs, 99,69% autoteste)
│   ├── Update-MainOffsets.ps1     # Wrapper PowerShell para atualização de offsets em novas versões do main.exe
│   ├── ServerInfoEditor/          # Editor GUI em Python (serverinfo_editor.py) para ServerInfo.bmd
│   └── ServerInfoEditorCpp/       # Editor GUI nativo C++ Win32 para ServerInfo.bmd
│
├── MuServer/                      # Configurações, XMLs, INIs, bancos de itens/monstros e scripts S22 Part 1-3 (saída runtime: C:\MuServer\)
│   ├── 1. DataServer/             # Configuração do DataServer principal (Regular)
│   ├── 1. DataServer_BattleCore/  # Configuração do DataServer dedicado ao BattleCore
│   ├── 2. ConnectServer/          # Config.ini, ServerList.xml e News.dat
│   ├── 3. GameServer_Regular/     # GameServer comum (ServerType=0, ServerCode=0)
│   ├── 4. GameServer_Arca/        # Arca Battle (ServerType=2, ServerCode=13)
│   ├── 5. GameServer_Siege/       # Castle Siege & Crywolf (ServerType=1, ServerCode=14)
│   ├── 6. GameServer_Market/      # Loren Market, Event Square, BC/CC/DS/IT Renewal (ServerType=3, ServerCode=12)
│   ├── 7. ChatServer/             # Configuração do ChatServer (somente runtime/config, sem código-fonte em zSources/)
│   ├── 8. GameServer_Instance/    # Labyrinth, Imperial Guardian, 4th/5th Class Quest (ServerType=5, ServerCode=15)
│   ├── 9. GameServer_BattleCore/  # BattleCore Server (ServerType=4, ServerCode=480)
│   ├── GameServer_Types.txt       # Resumo oficial dos 6 tipos de GameServer
│   └── Data/                      # Dados globais (Common.ini, MapServerInfo.xml, Items/, Monsters/, Quests/, Scripts/, Plugins/, etc.)
│
├── MuClient/                      # Cliente MU Online Season 22 Part 1-3 pré-montado (1.21.28.0)
│   ├── main.exe                   # Executável principal do cliente S22 Part 1-3 (1.21.28.0, empacotado)
│   ├── unpacked_main.exe          # Dump Scylla limpo de 1.21.28.0 (~96,35 MB, uso em dev com REA/SigMaker; não distribuir)
│   ├── IGC.dll                    # DLL compilada de zSources/ClientDLL/ (portada p/ 1.21.28.0, IGC_DEBUG_CONSOLE ativo)
│   ├── config.ini                 # Configurações de performance, gráficos, idioma, fonte e debug Lua
│   ├── freetype.dll / DSETUP.dll / awesomium_process.exe / muplayer.exe / Popup.exe
│   ├── Data/Gate.bmd              # Tabela de gates/teleportes do cliente
│   ├── Data/Lang.mpr              # Pacote criptografado de tabelas e textos (EarringAttribute, etc.)
│   ├── Data/Local/ServerInfo.bmd  # Configs criptografadas de conexão, versão, serial e LangMPRPassword
│   ├── Data/Local/serverlist.bmd  # Nomes e grupos exibidos na tela de seleção de servidor
│   ├── Data/World148/ & Object148/# Assets do mapa Arcana Archive (S22 Part 1-3)
│   └── Data/Custom/Scripts/       # Scripts LuaJIT do cliente (UI/*.usc, Game/*.gsc, ExpToolTip.lsc; .lua em dev)

└── wiki/                          # Catálogo de engenharia reversa (.exe e .dll) para consulta rápida
    ├── INDEX.md                   # Índice geral dos binários e status de mapeamento
    ├── TEMPLATE.md                # Modelo padrão para novas páginas e descobertas
    ├── IGC_DLL.md                 # Endereços e subsistemas da IGC.dll / IGC_dump.dll
    ├── Main_EXE.md                # Endereços, offsets e hooks do main.exe
    ├── GameServer_EXE.md          # Endereços e handlers do IGC.GameServer(_R).exe
    ├── DataServer_EXE.md          # Endereços e protocolos do IGC.DataServer.exe
    └── ConnectServer_EXE.md       # Endereços e timers do IGC.ConnectServer.exe
```

> **Nota sobre artefatos de referência e runtime:** `zSources/dump/IGC_dump.dll` (`22.13.0+13`, base `0x12590000`) e `MuClient/unpacked_main.exe` (`1.21.28.0`, ~96,35 MB, base `0x00400000`) são utilizados com o **REA** (`reverse-engineer-anything`) e o **SigMaker** (`Tools/MainSigMaker.py`) como referências de engenharia reversa para manter e atualizar hooks, endereços e structs de `zSources/IGC_DLL.sln` (`zSources/ClientDLL/`). Já `zSources/GameServer/_port/` e `zSources/ClientDLL/_port/` guardam utilitários/callgraphs auxiliares de porting. Nenhum desses artefatos deve ser distribuído no cliente final de produção (`MuClient/`). `MuServer/7. ChatServer/` contém apenas configurações e dados de idioma (não há projeto C++ para o ChatServer em `zSources/`).

---

## Componentes e Topologia de Rede

### Projetos Compiláveis (`zSources/`)

| Projeto | Arquivo `.vcxproj` | Plataforma | Versão Interna | Binário Gerado | Papel |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **IGC.GameServer** | `zSources/GameServer/GameServer.vcxproj` | `x64` | `22.1.1.0` (`GAMESERVER_UPDATE=2201` + `ProtocolTranslate.cpp` Part 1-3) | `IGC.GameServer.exe` (Debug) / `IGC.GameServer_R.exe` (Release) | Lógica de jogo, combate, eventos, mapas, tradução de opcodes S22 Part 1-3 (`211` C2S / `304` S2C) e scripts Lua 5.4.8 |
| **IGC.DataServer** | `zSources/DataServer/DataServer.vcxproj` | `x64` | `22.1.1.0` | `IGC.DataServer.exe` | Unifica JoinServer, DataServer e ExDataServer via ODBC (SQL Server) |
| **IGC.ConnectServer** | `zSources/ConnectServer/ConnectServer.vcxproj` | `x64` / `Win32` | `21.2.3.4 S` | `IGC.ConnectServer.exe` | Lista de servidores, balanceamento/status via UDP e protocolo de auto-update |
| **IGC DLL** | `zSources/ClientDLL/IGC_DLL.vcxproj` | `Win32` (x86) | Portada p/ `main.exe 1.21.28.0` (ref. `22.13.0+13`) | `IGC.dll` | `957/957` offsets `1.21.28.0`, protocolo S22 Part 1-3, OpenGL/FreeType, UI customizada, LuaJIT e console debug (`IGC_DebugConsole.txt`) |

### Instâncias do Servidor e Portas (`MuServer/`)

| Pasta | Módulo / Tipo | `ServerType` | `ServerCode` | Porta(s) | Exposição | Observações |
| :--- | :--- | :---: | :---: | :--- | :--- | :--- |
| `1. DataServer` | Join / Data / ExDB (Regular) | — | — | Join `56970` / Data `56960` / ExDB `56906` | **Interna** (fechada) | DBs: `MuOnline`, `Events`, `Ranking` |
| `1. DataServer_BattleCore` | Join / Data / ExDB (BattleCore) | — | — | Join `56770` / Data `56760` / ExDB `56706` | **Interna** (fechada) | `IsBattleCoreServer = 1`; DBs: `BattleCore`, `Me_MuOnline` |
| `2. ConnectServer` | ConnectServer | — | — | TCP `44405` / UDP GS `55667` | TCP `44405` **Pública** / UDP **Interna** | Lê `ServerList.xml` e `Config.ini` |
| `7. ChatServer` | ChatServer (Friend/Messenger) | — | — | TCP `56980` (conecta ExDB `56906`) | TCP `56980` **Pública** | `config.ini` exige **UTF-8 sem BOM** |
| `3. GameServer_Regular` | GameServer Regular | `0` | `0` | TCP `56900` | **Pública** | Jogabilidade geral (`Visible="1"`) |
| `6. GameServer_Market` | GameServer Market | `3` | `12` | TCP `56912` | **Pública** | Loren Market, Event Square, BC, CC, DS, CC Survival, IT Renewal |
| `4. GameServer_Arca` | GameServer Arca | `2` | `13` | TCP `56913` | **Pública** | Arca Battle (`Visible="0"`, warp via `MapServerInfo.xml`) |
| `5. GameServer_Siege` | GameServer Siege | `1` | `14` | TCP `56914` | **Pública** | Castle Siege e Crywolf |
| `8. GameServer_Instance` | GameServer Instance | `5` | `15` | TCP `56915` | **Pública** | Labyrinth of Dimensions, Imperial Guardian, 4th/5th Class Quest |
| `9. GameServer_BattleCore` | GameServer BattleCore | `4` | `480` | TCP `56120` | **Pública** | Conecta ao `DataServer_BattleCore` (`56770`/`56760`, `ExDBPort=-1`) |

> **Ordem recomendada de inicialização:** `1. DataServer` (e `1. DataServer_BattleCore`, se usado) → `2. ConnectServer` → `7. ChatServer` → instâncias `GameServer_*`.

---

## Principais Recursos (Season 22 Part 1-3)

- **16 Classes Jogáveis:** Dark Wizard, Dark Knight, Fairy Elf, Magic Gladiator, Dark Lord, Summoner, Rage Fighter, Grow Lancer, Rune Wizard, Slayer, Gun Crusher, Light Wizard, Lemuria Mage, Illusion Knight, **Alchemist** e **Crusader**.
- **Novidades S22 Part 1-3 (`MuServer/` e `MuClient/`):** novo mapa **Arcana Archive** (`147_ArcanaArchive.att`, `World148`/`Object148`, `Sound/Arcana_Archive`), `LastManStandingV2.xml`, `IceWindValleyV2.xml`, `SpeedServerPlus.xml`, `SkinShop` (`SkinShop.lua`/`SkinShop.xml`/`SkinShop.sql`/`SkinShop.xdc`), `Emoji` (`Emoji.lua`/`Emoji.xml`), `VipShop.xml`, `NPC(492)_Moss.xml`, `Commands.xml`, `ConsoleText.xml`, `AllowedClientType.xml`, `DropCountLimit.xml`, `MasteryBonusOptions.xml` e `BeAttackHitLimit.xml`.
- **Progressão e Sistemas S22:** Nível Normal até `400`, Master Level até `1400`, 4th/5th Class Quest (`4thQuestArea.xml`, `5thQuestArea.xml`), 4th Skill Tree (`SkillTree4th.cpp`), Artifact (`ArtifactSystem.cpp`), Ability Card (`AbilityCard.cpp`), Pentagram & Mastery Pentagram, Wing Core & Wing Graded Options, Earring Attribute, Harmony Option Renewal, Socket Mix, Item Decomposition, MuHelper Plus e Hunting Record.
- **Eventos e Instâncias:** Castle Siege, Crywolf, Arca Battle, Blood Castle, Devil Square, Chaos Castle / Chaos Castle Final, Illusion Temple Renewal / League, Imperial Guardian, DoppelGanger, Labyrinth of Dimensions, Nixies Lake, God of Darkness, Season Pass, BaseBall, BombGame, JewelBingo, BlessingBox, EvoMon, MuRummy e Boss Battle.
- **Plugins & UI Customizada (`MuServer/Data/Plugins/PluginSettings.ini`):** Painel de comandos (`F1`: Reset, Clear Inventory, OffTrade, OffLevelling, Event Timer, Add Stats, Ranking Panel, Item Bank, Daily Rewards), Câmera 3D e sistema de janelas/mapas/monstros em Lua.

---

## Sistema Dual Lua (Servidor & Cliente)

O projeto utiliza **dois runtimes Lua distintos e independentes**:

1. **Servidor (`GameServer` — Lua 5.4.8)**
   - Compilado diretamente dentro do `GameServer` via `zSources/Library/lua54/lua54_lib.c` (com camada de compatibilidade `LuaCompat54.h`).
   - `MuServer/Data/Scripts/`: cálculos de personagem (`Character/CalcCharacter.lua`), fórmulas (`Misc/ExpCalc.lua`, `FruitCalc.lua`, `ItemCalc.lua`, `MiscCalc.lua`), scripts de bolsas/drops (`ItemBags/ItemBagScript.lua`) e habilidades por classe (`Skills/*.lua`).
   - `MuServer/Data/Plugins/LuaAPI/`: extensão **LuaAPI Core + LuaUI** (`Main.lua`, `Callbacks.lua`, `CallbacksDB.lua`, `CallbacksUI.lua`, `EventHandler.lua`, `Timers.lua`, janelas de exemplo como `Windows/CoinExchange.lua` e scripts SQL).

2. **Cliente (`ClientDLL` — LuaJIT / Lua 5.1)**
   - Linkado estaticamente via `lua51.lib` compilado pelo script `zSources/Library/LuaJIT/BuildLuaJIT.ps1`.
   - `MuClient/Data/Custom/Scripts/UI/`: scripts de interface empacotados em `.usc` usando a chave `LuaUIScriptKey` (`PluginSettings.ini`).
   - `MuClient/Data/Custom/Scripts/Game/`: scripts de mapas (`Maps/<id>.gsc`) e monstros (`Monsters/<id>.gsc`) empacotados usando `LuaGameScriptKey`. Executam em um estado Lua sandboxed separado da UI e reconstruído a cada troca de mapa.
   - `MuClient/Data/Custom/Scripts/ExpToolTip.lsc`: formato legado `.lsc`.
   - **Modo Desenvolvedor:** com `ClientDevMode = 1` e a conta listada em `DevModeAccounts` (`PluginSettings.ini`), o cliente carrega arquivos `.lua` não criptografados, habilita hot-reload com `F9` e exibe o console de debug (que pode ser suprimido localmente em `MuClient/config.ini` via `[Lua] DisableDebugConsole = 1`).
   - **Produção:** remova todos os arquivos `.lua` soltos do cliente distribuído aos jogadores; envie apenas `.usc`, `.gsc` e `.lsc` criptografados.

---

## Ferramentas Locais (`Tools/`)

- **Sincronização e build do servidor (`Tools/Sync-MuServer.ps1`):**
  ```powershell
  # Apenas sincronizar MuServer/ -> C:\MuServer\ e validar SHA-256 + 9 .exe
  powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\Sync-MuServer.ps1"

  # Compilar Release|x64 (DataServer, ConnectServer, GameServer), sincronizar e validar
  powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\Sync-MuServer.ps1" -Build
  ```
- **SigMaker e atualização de offsets do `main.exe` (`Tools/MainSigMaker.py`, `Tools/MainSigDB.json`, `Tools/Update-MainOffsets.ps1`):**
  ```powershell
  # Ao atualizar para uma nova versão desempacotada do main.exe (ex.: 1.21.29.0)
  powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\Update-MainOffsets.ps1" -TargetExe "MuClient\unpacked_main_new.exe" -CompareOpcodesFrom "MuClient\unpacked_main.exe"

  # Uso direto do MainSigMaker.py
  python Tools\MainSigMaker.py scan --db Tools\MainSigDB.json --exe MuClient\unpacked_main.exe
  python Tools\MainSigMaker.py opcodes --old MuClient\unpacked_main_old.exe --new MuClient\unpacked_main.exe
  python Tools\MainSigMaker.py apply --report Tools\offset_report.json --src zSources\ClientDLL --write
  python Tools\MainSigMaker.py generate --exe MuClient\unpacked_main.exe --src zSources\ClientDLL --out Tools\MainSigDB.json --version 1.21.28.0
  ```
  O banco atual `Tools/MainSigDB.json` (`1.21.28.0`) contém `957` VAs com autoteste de **`954 / 957` (`99,69%`)**.
- **Editores de `ServerInfo.bmd`:**
  - `Tools/ServerInfoEditor/Abrir_ServerInfoEditor.bat` (interface gráfica Python)
  - `Tools/ServerInfoEditorCpp/ServerInfoEditor.sln` (interface gráfica nativa C++ Win32)
  - *Lembrete:* mantenha **`LangMPRPassword`** sincronizado com a senha do `MuClient/Data/Lang.mpr` em uso (a senha padrão do `main.exe 1.21.28.0` é `3q*#P<8ALZy*soC2&eHwrA^@=`).

---

## Compilação (Build)

### Pré-requisitos

- **Visual Studio 2022** ou **Visual Studio Build Tools** com:
  - Platform Toolset **v143** (MSVC C++)
  - **Windows 10 SDK** (`10.0`)
  - Ferramentas de build para **x64** e **x86** (obrigatório `vcvars32.bat` para o passo de build do LuaJIT na `ClientDLL`)
- **PowerShell** (usado pelo `CustomBuild` do LuaJIT em `IGC_DLL.vcxproj`)
- Dependências já incluídas em `zSources/Library/` e `zSources/ClientDLL/FreeType/`.

### Aviso Importante sobre `OutDir` e ABI

1. **Diretório de saída (`<OutDir>`) nos `.vcxproj`:** os 3 projetos do servidor (`DataServer`, `ConnectServer`, `GameServer`) gravam em `C:\MuServer\` (com `<PostBuildEvent>` espelhando os `.exe` para `1. DataServer_BattleCore\` e `4..9. GameServer_*`), enquanto `IGC_DLL.vcxproj` grava em `MuClient\IGC.dll`.
2. **`IGC.DLL` (`ClientDLL`) — Regra crítica:** compilar **sempre** para `Win32` (x86). Tanto `Debug` quanto `Release` utilizam `/MD` (`MultiThreadedDLL`) e `NDEBUG` porque o `main.exe` passa objetos `std::string` em layout Release pelos hooks. Não altere para `/MDd`. Além disso, não sobrescreva `IntDir` ao compilar `IGC_DLL.vcxproj`, pois `BuildLuaJIT.ps1` valida o caminho intermediário exato `zSources\ClientDLL\<Configuration>\LuaJIT`.

### Comandos de Build via PowerShell (`MSBuild.exe`)

Execute a partir da raiz do workspace (`d:\WorkSpace\MuOnline\01-MuServerS22 Part 1-1`):

```powershell
# Compilar servidor (Release|x64) -> C:\MuServer\..., copiar dados de MuServer\ e validar SHA-256 + 9 .exe
powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\Sync-MuServer.ps1" -Build

# MSBuild direto (garantindo toolset v143)
$msbuild = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find "MSBuild\**\Bin\MSBuild.exe" | Where-Object {
    $root = Split-Path (Split-Path (Split-Path $_ -Parent) -Parent) -Parent
    Get-ChildItem -Path (Join-Path $root "Microsoft\VC") -Filter "v143" -Directory -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
} | Select-Object -First 1

# 1. DataServer (x64 -> C:\MuServer\1. DataServer\ + espelho em 1. DataServer_BattleCore\)
& $msbuild "zSources\DataServer\DataServer.vcxproj" /m /p:Configuration=Release /p:Platform=x64

# 2. ConnectServer (x64 -> C:\MuServer\2. ConnectServer\)
& $msbuild "zSources\ConnectServer\ConnectServer.vcxproj" /m /p:Configuration=Release /p:Platform=x64

# 3. GameServer (x64 -> C:\MuServer\3. GameServer_Regular\ + espelhos em 4..9. GameServer_*)
& $msbuild "zSources\GameServer\GameServer.vcxproj" /m /p:Configuration=Release /p:Platform=x64

# 4. ClientDLL (Win32 obrigatório; use barras '/' no OutDir no PowerShell) -> gera IGC.dll
& $msbuild "zSources\ClientDLL\IGC_DLL.vcxproj" /m /p:Configuration=Release /p:Platform=Win32 "/p:OutDir=$($PWD.Path.Replace('\','/'))/MuClient/"
```

### Atualização da `IGC_DLL.sln` com REA e Wiki de Binários

- Os binários `zSources/dump/IGC_dump.dll` (`22.13.0+13`, base `0x12590000`) e `MuClient/unpacked_main.exe` (`1.21.28.0`, ~96,35 MB, base `0x00400000`) servem como referência conjunta para atualizar, confirmar hooks/endereços/structs e manter paridade da `ClientDLL` (`zSources/IGC_DLL.sln`) via **REA** (`reverse-engineer-anything`) e **SigMaker** (`Tools/MainSigMaker.py`).
- Consulte sempre [wiki/INDEX.md](wiki/INDEX.md) antes de iniciar uma análise para reaproveitar endereços, offsets, structs e hooks já localizados, e registre em `wiki/` ([wiki/IGC_DLL.md](wiki/IGC_DLL.md), [wiki/Main_EXE.md](wiki/Main_EXE.md) e [wiki/GameServer_EXE.md](wiki/GameServer_EXE.md)) todas as novas confirmações e descobertas relacionadas a `.exe` e `.dll` seguindo [wiki/TEMPLATE.md](wiki/TEMPLATE.md).
- Ao atualizar funções ou hooks em `zSources/ClientDLL/`, confirme o alvo em `MuClient/unpacked_main.exe`, mantenha os comentários com os endereços correspondentes do dump (`// dump ...`) para rastreabilidade e valide a compilação em `Win32` (`/MD`, `NDEBUG`, `IGC_DEBUG_CONSOLE`) via `MSBuild.exe`.

---

## Configuração Inicial do Servidor e Cliente

Antes de rodar o servidor em ambiente local ou de produção, revise os seguintes parâmetros:

1. **IP (`127.0.0.1` local / IP público em produção):** configure o IP/domínio desejado em:
   - `MuServer/1. DataServer/config.ini` (`ChatServerIP`)
   - `MuServer/2. ConnectServer/ServerList.xml` (`IP="..."`)
   - `MuServer/Data/MapServerInfo.xml` (`IP="..."`)
   *(Após qualquer alteração em `MuServer/`, execute `Tools\Sync-MuServer.ps1` para espelhar em `C:\MuServer\`.)*
2. **Banco de Dados SQL Server (`SQL_INSTANCE\IP`, `DB_USER`, `DB_PASSWD`, `Driver`):**
   - Crie os bancos executando `Database\Install-Databases.ps1` (e os scripts opcionais `CoinExchange.sql` / `SkinShop.sql` em `MuServer/Data/Plugins/LuaAPI/SQL Scripts/`).
   - Configure credenciais (e opcionalmente `Driver =` para forçar o driver ODBC) em `C:\MuServer\1. DataServer\config.ini`, `C:\MuServer\1. DataServer_BattleCore\config.ini` e `C:\MuServer\7. ChatServer\config.ini` *(salvar em **UTF-8 sem BOM**)*.
   - Em `1. DataServer/config.ini` e `1. DataServer_BattleCore/config.ini`, `AutoCreateAccount = 1` habilita criação automática de contas no primeiro login (use `0` em produção).
3. **Versão, Serial e `Lang.mpr`:**
   - Mantenha `ClientVersion` e `ClientSerial` em `MuServer/Data/Common.ini` (padrão `1.00.00` / `PoweredByIGCN800`) sincronizados com `MuClient/Data/Local/ServerInfo.bmd`.
   - O campo `LangMPRPassword` do `ServerInfo.bmd` deve corresponder à senha usada em `MuClient/Data/Lang.mpr` (caso contrário ocorre erro `EarringAttribute` ao iniciar). Para o `Lang.mpr` oficial da `1.21.28.0`, use a senha padrão do `main.exe` (`3q*#P<8ALZy*soC2&eHwrA^@=`).
4. **Modo Janela e Resolução do Cliente (`1600x900`):**
   - Configurado via `MuClient/LauncherOption.if` (UTF-8 com BOM: `DevModeIndex`, `DevModeRDPIndex`, `WindowMode:1` para janela). O `main.exe` só lê esse arquivo; o registro `HKCU\Software\Webzen\Mu\Config` é apenas uma cópia que ele grava ao iniciar. O `Launcher.exe` cria e altera o arquivo.
   - O índice conta só os modos aceitos pelo jogo (ver `wiki/Main_EXE.md`, "Vídeo e opções do launcher"); o `Tools/Launcher` já grava o valor certo.
5. **Chaves de Script Lua (`MuServer/Data/Plugins/PluginSettings.ini`):** configure `LuaUIScriptKey` e `LuaGameScriptKey` (32 caracteres) com as mesmas chaves usadas para criptografar os `.usc` e `.gsc` do cliente. Em produção, defina `ClientDevMode = 0` e limpe `DevModeAccounts`.
6. **Regra de XML:** os arquivos XML da suíte IGCN não toleram comentários dentro de tags (`STRICTLY NO COMMENTS INSIDE TAGS`).

### Servidor de teste para poucos jogadores (VPN)

1. `Tools\Backup-Databases.ps1`: backup verificado dos bancos `MuS22_*` em `D:\MuBackup` (mantém 14 dias).
2. `Tools\Set-ServerAddress.ps1 -Address <IP>`: IP visto pelos jogadores em `C:\MuServer\`; o projeto continua com `127.0.0.1` e `Sync-MuServer.ps1` preserva o IP local.
3. `Tools\Enable-PasswordHash.ps1` (servidores desligados): converte `memb__pwd` para SHA-256 (`PasswordEncryptType = 3`, salt próprio) e desliga `AutoCreateAccount`. As contas passam a ser criadas no MuEditor.
4. `Tools\Set-ServerFirewall.ps1` (como administrador): abre as portas do jogo só para `26.0.0.0/8` (Radmin VPN) e bloqueia as portas internas.
5. `Tools\Publish-Client.ps1 -News "..."`: publica o cliente em `D:\MuTester\Patch` (sem `unpacked_main.exe`, `.lua`, logs e console de debug), com o `Launcher.exe` e a lista de arquivos assinada; `-Zip` cria o pacote da primeira instalação. O MuControl aberto entrega as atualizações na porta 44480 e o Launcher (`Tools\Launcher`) baixa só o que mudou. O Launcher (WPF) usa as imagens do kit `MU-Season22-Launcher-Kit` em `Tools/Launcher/Art`; para usar a fonte Cinzel, coloque os `.ttf` em `Tools/Launcher/Fonts`. O MuControl também responde o número de jogadores (`status.txt`) e o ranking (`ranking.txt`). A chave de assinatura fica em `%USERPROFILE%\MuLauncherKey` (faça backup, nunca no Git).
