# Main_EXE (`MuClient/main.exe`)

Catálogo de endereços, estruturas, offsets e pontos de hook do executável principal do cliente **MU Online Season 22 Part 1-3** (endereços confirmados abaixo referem-se ao dump `unpacked_main.exe` da base Part 1-1).

---

## Metadados do Binário (Season 22 Part 1-3 — `1.21.28.0` Atual)

- **Arquivo empacotado (produção — S22 Part 1-3):** `MuClient/main.exe` (`1.21.28.0`, 37.049.856 bytes, SHA-256 `A5B008D392B3865F92DD42379CB8887E3D06EAC6174E57E732A2E9745C0ABFF0`)
- **Arquivo desempacotado (alvo REA/SigMaker atual — Scylla dump limpo):** `MuClient/unpacked_main.exe` (`1.21.28.0`, 101.033.984 bytes, SHA-256 `1B800120470E9C8EDDEEC97AB4E2FAA390014082CDE1629607A00397D2701D71`)
- **Dump anterior preservado localmente:** `MuClient/unpacked_main_old.exe` (`1.21.25.0`, 101.004.288 bytes)
- **Arquitetura / ABI:** `Win32` (x86), `ImageBase = 0x00400000`, `SizeOfImage = 0x10225000`, ABI Release `/MD`
- **Seções principais (`1.21.28.0`):** `.text` VA `0x00401000` (VSize `0x1951000`, Raw `0x1950A00`), `.rdata` VA `0x01D52000` (VSize `0x344000`, Raw `0x340000`), `.data` VA `0x02096000` (VSize `0xA1F7000`, Raw `0x37400`)
- **Validação cruzada `1.21.25.0` → `1.21.28.0`:**
  - **Offsets (`zSources/ClientDLL/`):** **`957 / 957`** resolvidos e aplicados (`799` alterados, `158` inalterados; `0` ausentes, `0` ambíguos, `0` duplicatas, `0` violações de monotonicidade em `854` entradas `.text`).
  - **Opcodes S2C / C2S:** **`0` mudanças** entre `1.21.25.0` e `1.21.28.0`:
    - `CStreamPacketEngine::Init`: `0x00AD2D20` → **`0x00AD2DDD`** (`944 / 944` callers, `0` head diffs)
    - `SetHeadSub`: **`0x0069D06E`** (`63 / 63` callers, `0` diffs)
    - Switch S2C `ProtocolCore`: `0x01054F5C` → **`0x010550A4`** (`188 / 188` heads, jump table `0x0105BC54` → **`0x0105BD9C`**, delta `+0x148`, `0` anomalias)
  - **Pontos-chave confirmados em `unpacked_main.exe 1.21.28.0`:**
    - `MAIN_INIT_CHECK`: **`0x02099FF8`** (inalterado; stock `b'2446=\x00\x00\x00BGRero243fydEBGR'`, primeiro byte `0x32`)
    - Loopback `127.0.0.1` bypass (`MainPatch.cpp`): **`0x0105DE0E`** (`75 20` → `EB 20`, antes `0x0105DCC6`)
    - `MAINPATCH_TEXT_END` (`MainPatch.cpp:159`): mantido em **`0x01D51FFD`** (`0x00401000 + VSize 0x1951000 - 3`)
    - `CAMERA_MAIN_ANGLE_X`: `0x01DA6C30` → **`0x01DA6C60`** (`+0x30`, única entrada `.rdata` deslocada; tabela float de 32 bytes idêntica)
    - `ModelLookup`: **`23 / 23`** assinaturas em conformidade exata (`RangeLast[2]` inalterado em `34520` / `0x86D8` @ `0x00A0273C`)
    - `MAIN_CREATE_MONSTER_HOOK`: **`0x0115FE8B`** (antes `0x0115FD3E`)
    - Slots IAT `opengl32.dll` / `kernel32.dll`: todos inalterados (`delta = 0`)
    - Globais `.data` / `.bss`: todos inalterados (`delta = 0`), incluindo `MAIN_FOG_DENSITY` (`0x0209A608`), `MAIN_FOG_COLOR` (`0x0209A60C`), `MAIN_BOID_OBJECTS` (`0x0C271590`), `MAIN_AMBIENT_OBJECTS` (`0x0C27AF50`), `MAIN_CONNECTION_CLOSED_FLAG` (`0x0C280670`) e `0x0B931FB8`

### Histórico — `1.21.25.0` (Season 22 Part 1-3 anterior)

- **Arquivo empacotado:** `MuClient/main.exe` (`1.21.25.0`, 36.819.296 bytes / ~35,11 MB, SHA-256 `7e05989a...`)
- **Arquivo desempacotado:** `MuClient/unpacked_main.exe` (`1.21.25.0`, 101.004.288 bytes / ~96,33 MB, SHA-256 `7a508f2aee6e693e1f8adb7cfc8943fc622e2e02560e3350fb6d42513cfa2ffb`)
- **Arquitetura / ABI:** `Win32` (x86), `ImageBase = 0x00400000`, `EntryVA = 0x0172DB43`, `SizeOfImage = 0x10220000`, ABI Release `/MD`
- **Seções principais (`1.21.25.0`):** `.text` `0x00401000..0x01D51A00`, `.rdata` `0x01D52000..0x02091E00`, `.data` `0x02096000..0x020CD400`
- **Pontos-chave confirmados em `unpacked_main.exe 1.21.25.0`:**
  - `MAIN_INIT_CHECK`: `0x02099FF8` (`"22345"`, primeiro byte `0x32`; serial `"LORDMUSEASON22"` em `0x0209A000`)
  - Loopback `127.0.0.1` bypass (`MainPatch.cpp`): `0x0105DCC6` (`75 20` → `EB 20`, antes `0x010484CB`)
  - `CAMERA_MAIN_CHAT_CALL`: `0x014B11A1` (antes `0x01488718`), `CAMERA_MAIN_ANGLE_Z`: `0x0C280050` (antes `0x0C138DFC`), `CAMERA_MAIN_VIEW_DIR`: `0x0C280070`
  - `SkinShop.xdc` (`PlayerSkin.cpp` `#32`): hook `0x01148A3C` (15 bytes), done `0x011495EC`, next `0x01148A4B`, render `0x015F2DEC`
  - `CustomMonster` (`#33`): hook `0x0115FD3E`, next `0x0115FD4E`, done `0x0116D98F` (`[ebp-0x1714]` / `[ebp-0x170C]`)
  - `ModelView` (`#34`): hook único `0x0115F1C7`, retorno `0x0115F1CD`
  - `FrameLimiter`: hook `0x01663AA2`, period `0x01663ABD`, continue `0x01663AF1`, tick `0x0C2805F4` (`lpFrame - 0x958` / `lpFrame - 0x8CC`)
  - `CustomMap::MapNameHook`: hook `0x014BD23A`, `g_dwMapNameNext = 0x014BD240` (`0x014BD200..0x014BD205` trata mapa `0x93` ArcanaArchive; `0x014BD204` caía no meio de `push 0x1ad6`, pulando `mov ecx, 0x74751d0` e causando crash em `0x00F2D336` lendo `0x00000038`), `g_dwMapNameDone = 0x014BD274`
  - `ModelLookup` (`0x00A02693`): `cmp dword ptr [ebp + 8], 0x86D8` (imediato em `0x00A02696`: `D8 86 00 00`, limite superior `34520` na Part 1-3, antes `0x867D` / `34429`)
- **Proteção:** O `main.exe` inicia empacotado/protegido e realiza unpack em memória antes de `WinMain`.

### SigMaker e Atualização Automatizada de Offsets (`Tools/`)

Para atualizar `zSources/ClientDLL/` entre versões (ex.: `1.21.25.0` → `1.21.28.0`):

- **Ferramentas:**
  - `Tools/MainSigMaker.py` (Python 3 + `pefile` + `capstone`): subcomandos `generate`, `scan`, `apply`, `make-sig` e `opcodes`.
  - `Tools/MainSigDB.json`: banco de assinaturas mascaradas regenerado a partir do dump limpo `1.21.28.0` (`957` VAs: `844` `code_unique`, `10` `code_multi`, `95` `data_xref`, `6` `derived_data`, `2` `data_failed`).
  - `Tools/Update-MainOffsets.ps1`: wrapper PowerShell 5.1 (`-TargetExe`, `-CompareOpcodesFrom`, `-Apply`, `-Build`).
- **Resultados dos autotestes:**
  - `1.21.28.0 → 1.21.28.0`: **`954 / 957` (`99,69%`)** (`936` `EXACT`, `3` `BACKUP`, `6` `DERIVED`, `9` `DELTA`), `1` ambíguo (`0x0115FBB5`), `2` sem xref direto (`0x0C271590`, `0x0C27AF50`).
  - `1.21.25.0 → 1.21.25.0`: `953 / 957` (`99,58%`), `1` ambíguo (`0x0115FA68`), `3` sem xref direto (`0x0B931FB8`, `0x0C271590`, `0x0C27AF50`).
  - `1.21.25.0 → 1.21.17.0` (cross-version real): `874 / 957` (`91,33%`), `871 / 871` (`100,00%` de precisão, `0` erros, `0` ambíguos).
- **Uso ao receber `main.exe 1.21.28.0` desempacotado:**
  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File "Tools\Update-MainOffsets.ps1" -TargetExe "MuClient\unpacked_main_1_21_28.exe" -CompareOpcodesFrom "MuClient\unpacked_main.exe"
  ```
  Revise `Tools\offset_report.json` (especialmente `missing` e `ambiguous`), e então rode com `-Apply -Build` (e regenere `Tools\MainSigDB.json` com `--version 1.21.28.0` após validar).

### Tabelas Históricas (Base `1.21.17.0` / Part 1-1)

*As tabelas detalhadas abaixo preservam a rastreabilidade da base `1.21.17.0` (`unpacked_main.exe` anterior); todos os `962` endereços em `zSources/ClientDLL/` já foram remapeados para `1.21.25.0`.*

---

## Pontos de Sincronização e Globais Confirmados

| Endereço (VA) | Símbolo / Finalidade | Tipo / Valor | Origem / Status | Observações |
| :--- | :--- | :--- | :--- | :--- |
| `0x0205DFEC` | `MAIN_INIT_CHECK` | `BYTE` (`0x01` no arquivo, `0x32` após unpack) | `Observado (REA/Dump)` | Primeiro byte de versão do `main.exe`; `IGC.dll` faz polling em `InitThread` até virar `0x32` |

---

## Hooks Confirmados em `unpacked_main.exe`

### `ChatExt` (`zSources/ClientDLL/ChatExt.cpp` / `.h`) — Lote 1

| Endereço Alvo | Tipo | Bytes Originais / Patch | Handler (`IGC_dump.dll`) | Retorno | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `0x009C6AAB` | Patch byte | `0x78` (120) *(substitui `0x3C` de `MainPatch.cpp`)* | — | — | Limite de tamanho de chat/whisper |
| `0x009C5920` | Patch byte | `0x78` (120) | — | — | Limite de buffer de chat |
| `0x009C592F` | Patch byte | `0x78` (120) | — | — | Limite de buffer de chat |
| `0x009C6DC7` | Patch byte | `0x79` (121) | — | — | Comparação `cmp eax, 0x79` / `push 0x79` |
| `0x009C6DCB` | Patch byte | `0x79` (121) | — | — | Limite `push 0x79` |
| `0x00835021` | `JMP` hook | `E9 ...` | `ChatSendHook1` (`0x10D4ED60`) | `0x00835073` | Envio estendido (`ebp - 0xA4`) |
| `0x009C5C71` | `JMP` hook | `E9 ...` | `ChatRecvLenHook` (`0x10D4ED30`) | `0x009C5C7F` | Cálculo seguro de comprimento (`GetChatTextLength`) |
| `0x009C6046` | `JMP` hook | `E9 ...` | `ChatRecvCopyHook` (`0x10D4ED80`) | `0x009C6050` | Cópia de mensagem recebida (`CopyChatText`) |
| `0x009C7BE3` | `JMP` hook | `E9 ...` | `ChatSendHook2` (`0x10D4EDA0`) | `0x009C7C26` | Segundo caminho de envio estendido (`ebp - 0x74`) |

### `PlayerSkin` (`zSources/ClientDLL/PlayerSkin.cpp` / `.h`) — Lote 2

Todos os 4 hooks confirmados byte a byte em `MuClient/unpacked_main.exe` (com `IGC.dll` carregada em `0x10F10000`, delta `+0x220000` sobre `IGC_dump.dll`):

| Endereço Alvo | Tipo | Destino (`IGC_dump.dll`) | Retorno / Original | Observações |
| :--- | :--- | :--- | :--- | :--- |
| `0x0113622E` | `JMP` hook | `ChangeCharacterExtHook` (`0x10D498C0`) | `0x01136233` | Intercepta `ChangeCharacterExt` após prólogo (`push ebp; mov ebp, esp; push -1`) |
| `0x01124C70` | `CALL` hook | `RenderEquipCallHook` (`0x10D4A640`) | `0x0115A4A6` | Substitui chamada de renderização de equipamento; salva `g_lpLastRenderedChar` |
| `0x01133518` | `JMP` hook | `PostMonsterRenderHook` (`0x10D498F0`) | `0x0113351D` | Pós-render de monstro (alvo também usado por `CustomMonster.cpp` `g_dwMonsterRenderDone`); lê flag em `[ebp-0x989]` e restaura `ecx = 0x020913A0` |
| `0x011520C3` | `JMP` hook | `CalcAttackSpeedHook` (`0x10D49690`) | `0x011520C9` | Cálculo de velocidade de ataque/animação (`sub esp, 0x1C` no trampolim) |

#### Funções e Offsets de Structs do Cliente (`unpacked_main.exe`) Usados pelo `PlayerSkin`

| Endereço / Offset | Papel no `main.exe` | Origem / Status | Observações |
| :--- | :--- | :--- | :--- |
| `0x0069BD81` | `GetCharacterClientManager()` (`__cdecl`) | `Observado (REA/Dump)` | Retorna instância do gerenciador de personagens |
| `0x006DF2A0` | `FindCharacterByKey(key)` (`__thiscall`) | `Observado (REA/Dump)` | Resolve `CHARACTER*` a partir de `iKey` |
| `0x006A37D2` | `GetModelManager()` (`__cdecl`) | `Observado (REA/Dump)` | Retorna gerenciador de `BMD` |
| `0x00C2E987` | `GetModel(modelId)` (`__thiscall`) | `Observado (REA/Dump)` | `0x0A94` (`2708`) = `MODEL_PLAYER`, `0x0AE9` (`2793`) = base `MODEL_ITEM` |
| `0x0115204F` | `DecodeItemLevel(bits)` (`__cdecl`) | `Observado (REA/Dump)` | Converte 3 bits de nível no CharSet |
| `0x01137373` | `DecodeWingCharSet(charSet, lpChar)` (`__cdecl`) | `Observado (REA/Dump)` | Decodifica wing/cape para `lpChar + 0x21AC` |
| `0x01077410` | `RenderPartObject(...)` (`__cdecl`, 12 args) | `Observado (REA/Dump)` | Renderiza arma/wing no bone vinculado |
| `0x020913A0` | Instância global (`ecx`) pós-render | `Observado (REA/Dump)` | Restaurada antes do retorno `0x0113351D` |
| `CHARACTER` offsets | `+0x0E` Live (`BYTE`), `+0x14E` MonsterType (`short`), `+0x19B4`/`+0x1DB0`/`+0x21AC` Parts (`0x3FC` stride, wing em `+0x21AC`, scale `+0x14`), `+0x3297` Kind (`1`), `+0x32B8` Obj.Type (`DWORD`) | `Observado (REA/Dump)` | Validados em `CalcAttackSpeedHook`, `IsPlayerSkin`, `DecodeEquipment` e `RenderEquipment` |
| `OBJECT` / `BMD` offsets | `OBJECT+0x5C` Model (`int`), `OBJECT+0x318` BoneTransform (`float*`); `BMD+0x22` NumBones (`short`), `+0x26` NumActions (`short`), `+0x2C` Bones (`Bone_t*`, stride `0x8C`), `+0x30` Actions (`+0x08` NumKeys `short`) | `Observado (REA/Dump)` | Validados em `ResolveModelLinks` e `RenderEquipment` |

### `CharacterInfo` (`btNotAddMasterLevelToLevel`) e Patches Locais — Lote 3

Todos os 4 alvos de `call 0x007423A1` (`GetLevel` de `CHARACTER_ATTRIBUTE*`) e o patch de nível `W` confirmados em `MuClient/unpacked_main.exe`:

| Endereço Alvo | Bytes Originais (`unpacked_main.exe`) | Destino / Patch | Observações |
| :--- | :--- | :--- | :--- |
| `0x0090A4E1` | `e8 bb 7e e3 ff` (`call 0x007423A1`) | `CCharacterInfo::GetShownLevel` (`0x10CFADB0`) | 1º ponto de `PatchNotAddMasterLevel` |
| `0x009844AC` | `e8 f0 de db ff` (`call 0x007423A1`) | `CCharacterInfo::GetShownLevel` (`0x10CFADB0`) | 2º ponto de `PatchNotAddMasterLevel` |
| `0x00995A53` | `e8 49 c9 da ff` (`call 0x007423A1`) | `CCharacterInfo::GetShownLevel` (`0x10CFADB0`) | 3º ponto de `PatchNotAddMasterLevel` |
| `0x00996877` | `e8 25 bb da ff` (`call 0x007423A1`) | `CCharacterInfo::GetShownLevel` (`0x10CFADB0`) | **4º ponto adicionado no Lote 3** (faltava em `CharacterInfo.cpp`) |
| `0x01024319` | `25 00 00 00 ff c1 e8 18` | `SetByte` `0x0102431C/1D/20` (`MainPatch.cpp`) | Correção local da máscara/shift do nível `W` (mantida) |
| `0x010484CB` | `75 20` (`jne 0x010484ED` em `CWsctlc::Connect` `0x01048427`) | `MemSet(0x010484CB, ASM_JMPS, 1)` (`EB 20`, `jmp short 0x010484ED`, `MainPatch.cpp`) | Correção local: `0x010484C4..0x010484E8` rejeita explicitamente `127.0.0.1` (`7F 00 00 01`) retornando `FALSE` antes de chamar `connect()` |

### Hooks Virtualizados (`CustomMap` `.xtt`/`.xap`/`.xbj`) — Fronteira Protegida

Confirmados em `MuClient/unpacked_main.exe` apontando para wrappers `.text` que saltam diretamente para `.winlice` na `IGC_dump.dll` (leitores nativos `.att`/`.map`/`.obj` do `main.exe` mantidos):

- `0x014A2EF1`: `JMP` → `0x10F274D0` (`IGC_dump.dll` `0x10D074D0`, string próxima `'%s file not found.'`, `.xtt`/`.att`)
- `0x014A2A6E`: `JMP` → `0x10F27930` (`IGC_dump.dll` `0x10D07930`, `.xap`/`.map`)
- `0x014B3795`: `JMP` → `0x10F27B40` (`IGC_dump.dll` `0x10D07B40`, string próxima `'%s file not found.'`, `.xbj`/`.obj`)

---

## Sistemas de Log Confirmados em `unpacked_main.exe`

| Sistema / Arquivo | Endereços (VA) / Xrefs | Detalhes |
| :--- | :--- | :--- |
| **`CErrorReport` (`MuError.log`)** | Objeto `g_ErrorReport` em `0x0733D340`; `Create` `0x00FACECA` (`MuError.log` `0x01D67EE8`, xref `0x00FACE1B`; `MuError%d.log` `0x01D67F30`, xref `0x00FACF7D`); `Write` `0x00FADB10` (`__cdecl`: `Write(&g_ErrorReport, fmt, ...)`) | Logger principal do `main.exe`. Ex.: chamada em `0x010483A5` registra `"[Socket Closed][Clear PacketQueue]"` (`0x01D69FD0`). |
| **Crash / Minidump** | `CrashLog.txt` `0x01D67C14` (xref `0x00FABD9D`); `CrashLog_%d.txt` `0x01D67C24`; `crash_%04d%02d%02d_%02d%02d%02d.dmp` `0x01D66EC8`; RTTI `.?AVCCallStackDump@leaf@@` | Grava minidump e call stack em crashes. O uploader SFTP Webzen associado já é ignorado por `UploaderSkip` (`0x00FAC452` em `MainPatch.cpp`). |
| **EventPipe (`.\EventPipe.Log`)** | String `0x01DCF438` (xref `0x0061A01A`), objeto global `0x0C13E83C`, init `0x006222A0` | Log auxiliar interno do cliente para eventos de pipe. |
| **RTTI e classes internas** | `.?AVCHtmlLog@leaf@@`, `.?AVCMuRGReport@@` / `.?AVIRGReportObj@ResourceGuard@@`, `.?AVLogBase@@` / `.?AVLogContextExitor@@` / `.?AVLogNull@@`, `ConsoleWindowClass` `0x01D68530` (xref `0x00FB0CAB`) | Classes auxiliares de log HTML, ResourceGuard e logging nulo/desabilitado em Release; `ConsoleWindowClass` é apenas verificação de janela. |

---

## Confirmação de Protocolo — `unpacked_main.exe 1.21.28.0`

| Opcode / Handler | Endereço (VA) | Evidência Estática | Impacto no Servidor (`zSources/GameServer/`) |
| :--- | :--- | :--- | :--- |
| **S2C `0x31` (`ReceiveShopItemList`)** | `ProtocolCore` case `0x010559F5` → call `0x0104ED8D`..`0x0104F559` | `0x0104EDC5: mov dword ptr [ebp - 0x14ac], 7` (cabeçalho fixo de **7 bytes**); `byte [eax+4]` = `btType` (`0` = Shop/Warehouse, `3`/`5` = ChaosBox), `byte [eax+5]` = `btCount`, `byte [eax+6]` = `btTab` | `GCUserWarehouseSend` e `GCUserChaosBoxSend` em `protocol.cpp` atualizados de `PMSG_SHOPITEMCOUNT` (6 bytes) para `PMSG_SHOP_ITEM_LIST` (7 bytes). |
| **S2C `0x00` (`ReceiveChat`)** | `ProtocolCore` case `0x010556EB` → call `0x00FECFCF` | Recebe chat local/party/guild/aliança/gens com `headcode = 0x00`. | `PChatProc` em `protocol.cpp` força `lpChat->h.headcode = 0x00` (antes reenviava `0x53`, que o `ProtocolTranslate` mapeia para `0x81` no cliente!). |
| **S2C `0x02` (`ReceiveWhisper`)** | `ProtocolCore` case `0x01055707` → call `0x00FED6BF` | Handler de sussurro (`headcode = 0x02`). | `CGChatWhisperRecv` já envia `PHeadSetB(..., 0x02, ...)`. |
| **S2C `0x31` stride** | `ReceiveShopItemList` (`0x0104F436`) | `add eax, 0x10` (1 byte slot + 15 bytes `MAX_ITEM_INFO`). | Compatível com `1 + MAX_ITEM_INFO` (`16` bytes/slot). |
| **S2C `0x4C` (`ReceiveWarehouseMoney`)** | `ProtocolCore` case `0x0105762B` → call `0x0104C05F` | `+0x03` result, `+0x04` WarehouseMoney, `+0x08` InventoryMoney. | Mapeado por `S2C_WAREHOUSE_MONEY` (`0x35 -> 0x4C`). |
| **S2C `0x95` (`ReceiveWarehouseState`)** | `ProtocolCore` case `0x01057647` → call `0x0104C0DA` | `+0x03` state byte. | Mapeado por `S2C_WAREHOUSE_STATE` (`0x9F -> 0x95`). |
| **S2C `0xC5` (`ReceiveNpcTalk`)** | `ProtocolCore` case `0x010559D8` → call `0x0104CBBD` | Handler de resposta NPC Talk. | Mapeado por `S2C_NPC_TALK` (`0xA7 -> 0xC5`). |
| **S2C `0x4D:00/01` (`MapServerMove` / `Auth`)** | `ProtocolCore` case `0x01058A25` → calls `0x00FEAE83` / `0x00FEB29B` | Subcodes `0x00` e `0x01` despachados corretamente. | Mapeado por `S2C_MAPSERVER` (`0x26 -> 0x4D`). |
| **S2C `0xC1:13` (`ReceiveSeasonPassInfo`)** | `ProtocolCore` case `0x01055E0F` → `0x01055ED7` → call `0x00E195AA` | Subcode `0x13` identidade no SeasonPass. | `GCSendPassInfo(aIndex)` (`0x34:13 -> 0xC1:13`) validado. |
| **S2C `0xA3` (`ReceiveQuestPrize`)** | `ProtocolCore` case `0x01057855` → call `0x01044940` (jump table `0x01045AD0`, tipos `200..208`) | Nos casos de troca de classe (`201`: `0x01044B88`, `204`: `0x010451B8`, `206`: `0x01045416`, `207`: `0x01045748`), lê `BYTE cls = pkt[6]` e `WORD wChangeUp = *(WORD*)(pkt + 8)`, chamando `MakeClass` (`0x0117E4AF`) e `GetChangeUpLevel` (`0x0117E59E`). | `PMSG_SETQUEST_PRIZE` em `protocol.cpp` corrigido: `ChangeUp` (`+7`) trocado por `btPad7` (`+7`) + `WORD wChangeUp` (`+8..9`). |
| **S2C `0x1F` (`ReceiveCreateCallMonster`)** | `ProtocolCore` case `0x010557B5` → call `0x00FF181F` | Em `0x00FF1F42`, sobrescreve `[Object + 0x3B]` com `SummonType` (`pkt[0x35]`, valor `1`), anulando o `SubType = 8` gravado por `CreateMonster` (`0x0119C1DC..0x0119C21E`) para `890` (`0x37A`), `962` (`0x3C2` Confusion Stone) e `982` (`0x3D6`) — causando render do modelo fallback `0` (Bull Fighter). | `user.cpp` (`gObjViewportListProtocolCreate`) exclui `CONFUSION_STONE_CLASS` (`962`) do branch `0x1F`, enviando via `0x13` (`PMSG_MONSTER_VIEWPORTCREATE`). |
| **S2C `0x53:20` (`ReceiveSkillKey`)** | `ProtocolCore[0x53]` `0x01055240` case `0x20` (`0x0105559D`) → call `0x01039641` | Lê `SkillKey` (`+0x04..+0x17`, 10×2B), `GameOption` (`+0x18`), `WORD SwitchModeTime/ScreenRefreshTime` (`+0x19..+0x1A`), `Q/W/E/R` (`+0x1B..+0x1E`), `ChatWindow` (`+0x1F`), `QWERLevel` (`+0x20..+0x23`) e `MenuOrder` (`+0x24..+0x28`, total **41 bytes**). | `PMSG_SKILLKEY` (41 bytes) e `S2C_41_13_TO_53_20` confirmados em paridade com `OptionData` SQL. |
| **S2C `0x3C:54` (`ReceiveChannelList`)** | `ProtocolCore[0x3C]` `0x0105A65E` case `0x54` (`0x0105AB34`) → call `0x0104710C` | Lê `btCount` (`+5`), `btVip` (`+6`) e entradas de **8 bytes** (`+7 + i*8`: `wServerCode`, `wMaxUserCount`, `wUserCount`, `btType`, `btVip`). | `PMSG_CHANNEL_LIST` (167 bytes, `0xC5:25 -> 0x3C:54`) confirmado em paridade. |
| **S2C `0x7E` (4th Skill Tree)** | `ProtocolCore[0x7E]` `0x0105BB61` | Subcodes despachados: `01` `0x01017DA0` (`AddSkillAns`, 19B), `02` `0x0104B82B` (`TreeList`, header `+0x0B`), `03` `0x0104B96B` (`Point`, 6B), `05` `0x00FE3A7D` (`SideAns`, 18B), `06` (`SideList`), `07` (`StatDist`). | Structs em `SkillTree4th.h` (`PMSG_ANS_SKILLTREE4TH_*`) confirmadas em paridade. |
| **S2C `0xD2:0B` (usar item do storage do X-Shop)** | função `0x0101097D`; jump tables `0x01011A21` (código -2..7) e `0x01011A49` (22..30) | byte `+4` = resultado → texto de `Text(kor).txt`: -2 `2967`, -1 `2966`, 0 `2925`, 1 `2962`, 2 `2963` (sem espaço), 3 `2964`, 4 `2965`, 6 `4817`, 7 `4818` ("already using"), 22 e 26 `3036` ("Cannot use the selected item"), 25 `4797` (mais de 50 dias), 27 `4878` (inventário de evento), 28 `5561`, 29 `5562`, 30 `5563`; 5 e 23 sem mensagem | `CASH_SHOP_ITEM_USE_RESULT` em `CashShop.h`. Season Pass: o Premium exige o Gold (`CashShop.cpp`, dump `140314EE9`); recusa responde 22, ou 7 se o passe já é igual ou maior |

---

## Vídeo e opções do launcher — `unpacked_main.exe 1.21.28.0`

| Item | Endereço | Evidência |
| :--- | :--- | :--- |
| Leitura de `LauncherOption.if` | `0x00CC9D12` (UTF-8, `Chave:valor`, pasta atual) | Chaves `DevModeIndex` (objeto `+0x118`), `DevModeRDPIndex` (`+0x11C`), `WindowMode` (`+0x120`, invertido), `ID`. É a única fonte: sem o arquivo valem os zeros do construtor (`0x00CC9A5B`: índice 0, janela). No fim chama a gravação do registro |
| **Gravação** do registro | `0x00CC9A9B` | `HKCU\Software\Webzen\Mu\Config`: `DisplayDeviceModeIndex` (`+0x118`), `FullScreenMode` (`+0x120`), `Exe`, todos com `RegSetValueExA` (IAT `0x01D5205C`). O jogo não lê esses valores; o que for escrito só no registro é sobrescrito ao iniciar (corrige a nota anterior) |
| Lista de modos | `0x00D956F8`, filtro `0x00D954F0` | O índice **não** é o de `EnumDisplaySettingsA`: conta só os modos aceitos, na ordem da enumeração. Aceito = largura >= 800, altura >= 600, 32 bits, tamanho ainda não listado e proporção `w/4*3`, `w/16*9` ou `w/16*10` igual à altura (divisão inteira). Confirmado no jogo: arquivo com índice 7 = janela 1600x900, índice 3 = 1280x720 |

O `Tools/Launcher` monta a mesma lista e grava o `LauncherOption.if`.

---

## Protocolo ChatServer (Friend Chat Room) — `unpacked_main.exe 1.21.28.0`

| Direção / Opcode | Endereço (VA) | Evidência Estática / Layout | Impacto (`IGC.ChatServer.exe` / `IGC.dll`) |
| :--- | :--- | :--- | :--- |
| **S2C `0xA9` (`ReceiveFriendRoomCreateResult`)** | `0x00FEE7B8` | Recebe do GS `0xB2` → `0xA9`: `ServerIp` (`+0x03`, 15B), `RoomNumber` (`+0x12`), `Ticket` (`+0x14`), `Type` (`+0x18`), `Name` (`+0x19`, 10B), `Result` (`+0x23`), `wPort` (`+0x24`). | `IGC.dll` (`GameProtocol.cpp:310-317`) faz patch do `wPort` em `MAIN_B2_VALUE = 0x00FACD1E`. |
| **`ChatSocket::Connect`** | `0x00FACC6F` (`0x00FACD1D`) | `mov eax, 0xdaac` (porta hardcoded `55980`, operando em `0x00FACD1E`). | Patch dinâmico pela `IGC.dll` garante conexão na porta configurada (`56980`). |
| **C2S `0xC1:00` (Join Room)** | `0x0070D1FC` | `AddNullData(1)` (`+3`), `AddWord(room)` (`+4..+5`), `AddData(Xor3(ticketStr, 10), 10)` (`+6..+15`), **16 bytes**, com **XOR32** via `CStreamPacketEngine::AddData`. | `ChatServer.cpp` testa modo com e sem XOR32 e valida `ticket` (`1..0xFFFFFFFF`). |
| **C2S `0xC1:01` (Leave Room)** | `0x0070D37A` | 3 bytes (`C1 03 01`). | `OnClientPacket` encerra sessão e notifica saída (`S2C 0x01:01`). |
| **C2S `0xC1:05` (KeepAlive)** | `0x0070D9CF` | 3 bytes (`C1 03 05`). | Atualiza `lastSeen` para evitar `IDLE_TIMEOUT_MS`. |
| **C2S `0xC1:04` (Chat Message)** | `0x0070DAF5` | `AddByte(0)` (`+3`), `AddByte(len)` (`+4`), `AddData(Xor3(msg, len), len)` (`+5..`). | `ChatServer.cpp` aplica `FilterWords`, limita `1..100` e faz log SQL assíncrono. |
| **`CStreamPacketEngine::XorData`** | `0x00AD3302` | Confirma a chave `g_xor32[32]` usada em `Unxor32`. | Paridade confirmada com `ChatServer.cpp`. |
| **S2C Dispatch (`ChatRoomProtocolCore`)** | `0x00FE335A` → `0x01054FE8` | Despacha S2C `0x00`, `0x01`, `0x02`, `0x04`, `0x0D`. | Ver linhas abaixo. |
| **S2C `0xC1:00` (Join Result)** | `0x00FED147` | Se `pkt[3] == 0`, exibe mensagem localizada `0x422`. | `OnClientPacket` envia `{ 0xC1, 0x04, 0x00, 0x00 }` ao recusar entrada. |
| **S2C `0xC1:01` (Member Event)** | `0x00FED51F` | `pkt[3]` sub (`0` entrou / `1` saiu), `pkt[4]` index, `pkt[5..14]` nome (15B total). | `SendMemberEvent` em paridade. |
| **S2C `0xC2:02` (Member List)** | `0x008CF1DA` | Header 8B (`pkt[6]` count), stride `0x0B` (1B index + 10B nome). | `SendMemberList` limita `count < 255` e `size <= 65535`. |
| **S2C `0xC1:04` (Chat Message)** | `0x008CFC33` (`0x008CFC63`) | `pkt[3]` index, `pkt[4]` len (`cmp eax, 0x64` → **máximo 100 bytes**), `pkt[5..]` texto com `Xor3`. | `OnChatMessage` rejeita `length == 0 || length > 100` e define `out[4] = (BYTE)length`. |
| **S2C `0xC1:0D` (Notice)** | `0x00FED45A` | Mensagem de aviso (`pkt[5]`, terminador em `pkt[0x68] = 0`). | Documentado para referência. |

---

## Sistema Dark Spirit / Divine Spirit (S19+ → S22) — `unpacked_main.exe 1.21.28.0`

Verificação estática completa do sistema de Dark Spirit / Divine Spirit e ataque automático (Season 19+ → S22) em `MuClient/unpacked_main.exe` (`1.21.28.0`, ImageBase `0x00400000`). Nenhuma hook da `IGC.dll` (`zSources/ClientDLL/`) intercepta esses pacotes ou funções.

### Classes, Offsets e Instanciação (`CreatePet`)

| Símbolo / Estrutura | Endereço (VA) / Offset | Detalhes Confirmados |
| :--- | :--- | :--- |
| **`CSPetSystem` / `CSPetDarkSpirit` / `CSPetDivineSpirit`** | RTTI: `.?AVCSPetSystem@@` (`0x020BBA48`), `.?AVCSPetDarkSpirit@@` (`0x020BBA64`, vtable `0x01D55ADC`, COL `0x01F24804`), `.?AVCSPetDivineSpirit@@` (`0x020BBA84`, vtable `0x01D55AFC`, COL `0x01F24850`) | Ambos os pets alocam `0x3690` bytes e gravam **`PetType (+0x3684) = 0`** (`0x0072F18D` e `0x00732C9E`), lido por `GetPetType()` (`0x0073710D`). |
| **`CHARACTER::m_pPet`** | `CHARACTER + 0x31F8` | Ponteiro para a instância ativa de `CSPetSystem*`. |
| **`CSPetSystem::m_byCommand`** | `petObj + 0x368C` | Inicializado em `0` (`Normal`) em `0x0072E644`; gravado por `CSPetDarkSpirit::SetCommand` (`0x0072EE14`); lido **apenas** pelo renderer de ícone/UV em `0x00732823` (`0x00732AFF`, `0x00732B31`, `0x00732C1B`). Confirma que o servidor **precisa** enviar `S2C 0xC7` (`Command=1`) no login/equip/respawn para sincronizar o estado visual. |
| **`CreatePet`** | `0x009FD7D3` (`0x009FD81A..0x009FD84F`) | Instancia `CSPetDarkSpirit` (`0x0072F14C`) para `0x1A05` (`ITEMGET(13,5)`) e `CSPetDivineSpirit` (`0x00732C5D`) para `0x28F8` (`ITEMGET(20,248)`), `0x28F9` (`ITEMGET(20,249)`), `0x28FA` (`ITEMGET(20,250)`) e `0x2900` (`ITEMGET(20,256)`). Paridade 100% com `user.cpp:18264-18267`. |

### Protocolo S2C / C2S e Fluxo de Ataque

| Direção / Opcode | Endereço (VA) | Evidência Estática / Layout | Paridade (`GameServer` / `ProtocolTranslate.cpp`) |
| :--- | :--- | :--- | :--- |
| **S2C `0xC7` (`ReceivePetCommand`)** | `ProtocolCore[0xC7]` `0x0105872B` → `0x01042CCB` → `SetPetCommand` `0x00A00CAD` → `CSPetDarkSpirit::SetCommand` `0x0072EE06` | Lê `Command = pkt[4]`, `Target = (pkt[5]<<8)\|pkt[6]`, grava `[petObj+0x368C]`; se `Command == 3`, resolve alvo em `[petObj+8]` e seta `[petObj+0x3270]=1`. | `DarkSpirit.cpp:791` (`0xC1`) → `S2C_H_C1_TO_C7` (`ProtocolTranslate.cpp:1045`). **100% compatível.** |
| **S2C `0xA8` (`ReceivePetAttack`)** | `ProtocolCore[0xA8]` `0x01058739` → `0x01042C56` → `SetPetAttack` `0x00A00CDA` → `CSPetDarkSpirit::AttackPet` `0x0072EE81` | Lê `SkillType = pkt[4]`, `Master = (pkt[5]<<8)\|pkt[6]`, `Target = (pkt[7]<<8)\|pkt[8]`; valida debuffs do mestre (`0x3D` Stun, `0xB2`, `0x118`, `0x12`) e dispara animação de ataque. | `DarkSpirit.cpp:617` (`0xA8`, identidade). **100% compatível.** |
| **S2C `0x3D` (`ReceivePetInfo`)** | `ProtocolCore[0x3D]` `0x01058747` → `0x01042D0A` | `PetType=pkt[3]`, `InvenType=pkt[4]`, `Pos=pkt[5]`, `Level=pkt[6]`, `Exp=*(DWORD*)(pkt+8)`, `Dur=pkt[0x0C]` (16 bytes). | `DarkSpirit.cpp:2059` (`0xC4`) → `S2C_H_C4_TO_3D` (`ProtocolTranslate.cpp:1096`). **100% compatível.** |
| **C2S `0xBD` (`SendPetCommand`)** | `0x00A00A41` (`0x00A00B53` alvo `0x99`, `0x00A00BF9` modos `0x96..0x98`), chamada única em `0x00E2935F` (`0x00E28EA2`) | Barra de skills (`0x00CB1B1A..0x00CB1C67`) exibe ícones `0x96..0x99` (`150..153`) quando `Hero->m_pPet != NULL`; ao usar, envia `C1 07 BD [PetType=0] [skill-0x96] [TargetH] [TargetL]`. | `C2S_H_BD_TO_72` (`ProtocolTranslate.cpp:813`) → `CGRequestPetItemCommand` (`protocol.cpp:17736`). **100% compatível.** |
| **C2S `0xBD` legado (`Command = 0x78`)** | `CSPetDarkSpirit::MovePet` (`0x0072F56C`: `0x0072F851`, `0x0072F999`, `0x0072FA95`) e `CSPetDivineSpirit::MovePet` (`0x0073304C`: `0x0073337B`, `0x007334C3`, `0x007335BF`) | Envia `C1 07 BD 00 78 FF FF` (`0x78 = 120`, `AT_PET_COMMAND_DEFAULT` legado) quando `[0x020CD780+8]==0` (flag de reset de duelo, resetada em `0x00FFABAC`) ou quando mestre/alvo tem buff `0x12` (Transparência/Cloak) durante animação `2/4/5`. | `CGRequestPetItemCommand` (`protocol.cpp:17754`) ignora `Command > 3` (`0x78`), o que **protege** o auto-ataque S19+ de ser revertido para `Normal (0)`. |
| **C2S `0x73` (`SendRequestPetInfo`)** | `0x01004F13`, `0x0149ADD6`, `0x0149AEF3` | Solicita nível/EXP/durabilidade do pet. | `C2S_H_73_TO_82` (`ProtocolTranslate.cpp:776`) → `CGRequestPetItemInfo`. **100% compatível.** |
| **MU Helper (`CAIController`)** | Vtable `0x01D53E18`, ctor `0x0068E3D0`; UI Scaleform `CGFxMacroMain` em `0x008FD3BC..0x008FD592` (`DarkSpirit`, `DSAutoAtt`, `DSNoneAtt`, `DSWithAtt`, Lang `3533..3535`) | `CAIController` envia apenas `0xBF`, `0xAE`, `0x4E`, `0x83` e `0x9F` — **zero** envios de `C2S 0xBD` e **zero** lógica de auto-ataque do pet no cliente. Todo o loop de ataque automático é 100% server-side (`CDarkSpirit::Run`). | Confirmado: o ataque automático S19+ depende exclusivamente do `GameServer` (`DarkSpirit.cpp` + `user.cpp`). |
| **MU Helper: level tối thiểu** | `0x0068E77E` (`0x0068E7CF`..`0x0068E7D7`), `0x00690757` (`0x00690893`..`0x0069089B`) | `0x00743890` trả level của nhân vật; so với **1**, dưới mức thì hiện Lang `3573`. Lang `4379` (level 80) không có lệnh `push` nào dùng. | Mức thật do server: `MuHelper.xml` `MinLevel`. |

---

## Carregamento de Arquivos `.mpr` (`Lang.mpr` / `Muun.mpr`) — `unpacked_main.exe 1.21.28.0`

| Função / Endereço | Endereço (VA) | Detalhes Confirmados |
| :--- | :--- | :--- |
| **`MPR::Open`** | `0x00D96D23` → `0x00D9720B` | Lê `fileSize - 4` bytes (corpo) e os últimos `4` bytes (`uint32` LE, trailer de checksum). Se `0x00D9720B` retornar `NULL`, exibe `MessageBoxA(hWnd, "./Data/Lang.mpr", "ERROR", 0)` em `0x00D96D46..0x00D96D5F`. |
| **`GenerateCheckSum2`** | `0x006B3ECF` | Chamada com `wKey = 0x12DC` (`0x00D972AE..0x00D972B9`); resultado comparado com os últimos `4` bytes do arquivo em `0x00D972C1`. Divergência aborta o carregamento. |
| **`MPR::Decrypt`** | `0x00CAFFD5` | Decripta o corpo com `buf[i] ^= bBuxCode[i % 3] ^ (0x12DC & 0xFF)` (equivale ao XOR `[0x20, 0x13, 0x77]`), revelando o ZIP interno. |
| **`MAIN_LANGMPR_PASSWORD`** | `0x00D96EA8` | Operando `imm32` do `push` da senha do `Lang.mpr`, sobrescrito por `IGC.dll` em `MainPatch.cpp:393`. |
| **`MPR::ReadEntry`** | `0x00D96DF0` | Prefixar `"\\"` (`0x01D8A198`) → `unzLocateFile` (`0x005FF720`) → `unzOpenCurrentFilePassword` (`0x00600370` → `0x005FFA30`) → `unzReadCurrentFile` (`0x00600410`). Todas as entradas ZIP em `.mpr` devem iniciar com barra invertida `\`. |

---

## Chat / Whisper Estendido (`ChatExt`) — `unpacked_main.exe 1.21.28.0`

| Função / Hook | Endereço (VA) | Detalhes Confirmados |
| :--- | :--- | :--- |
| **`SendChat`** | `0x008372FD` | Constrói `PMSG_CHATDATA` (`0x008371FB`, `C1` head `0x86`) em `[ebp-0xA4]` e envia via `0x008376C6`. |
| **`ChatSendHook1`** | `0x0083765D` → ret `0x008376AF` | Empilha `lpszText` (`[ebp+8]`) e depois `lpPacket` (`[ebp-0xA4]`) antes de `CALL SendExtendedChat` (`__cdecl`). |
| **`ChatSendHook2` (Whisper)** | `0x009CA291` → ret `0x009CA2D4` | Head `0x52`; empilha `lpszText` (`[ebp+0x0C]`) e depois `lpPacket` (`[ebp-0x74]`) antes de `CALL SendExtendedChat` (`__cdecl`). |
| **`ChatRecvLenHook`** | `0x009C831F` → ret `0x009C832D` | Substitui o cálculo do comprimento de chat recebido (até `121` bytes via `GetChatTextLength`). |
| **`ChatRecvCopyHook`** | `0x009C86F4` → ret `0x009C86FE` | Copia o texto estendido recebido (`CopyChatText`, buffer `122` bytes). |
| **`SendExtendedChat` (`IGC.dll`)** | `zSources/ClientDLL/ChatExt.cpp:49` | Assinatura obrigatória **`__cdecl (const BYTE* lpPacket, const char* lpszText)`** (argumentos empilhados da direita para a esquerda). Ordem invertida corrompia `btBuf[2]` com `lpszText[2]` (ex.: `"/zen"` enviava `HEAD:65` `'e'`, causando desconexão). |

## Goblin (cửa sổ ghép), khóa dùng đồ và nạp model vật phẩm (`1.21.28.0`, 2026-12-26)

Đọc tĩnh trên `MuClient/unpacked_main.exe`, base `0x00400000`.

| Địa chỉ | Nội dung |
| :--- | :--- |
| `0x00A84390` | So một món với một nguyên liệu của công thức `Mix.bmd` (bản ghi 72 byte): level `+0x1C/+0x20`, option `+0x24/+0x28` (option x4), độ bền `+0x2C/+0x30`. So khoảng bằng `0x00698DA2` |
| `0x00A9FCB2` | Tạo gói `E8:01`: mã ghép (4), mã món (4), ô món chính (1), `WORD` = 1, số nguyên liệu (1), mỗi nguyên liệu 7 byte. 10 nơi gọi |
| `0x00940A94`, `0x00940B38` | Gửi `E8:04` (đóng) và `E8:03` (mở); `0x008A99E8` gửi `E8:00` (tách chồng) |
| `0x010571F8` | Nhận `E8`: `00` → `0x00FF9EDE`, `01` → `0x00FEE129`, `02` → `0x01012C83` |
| `0x074846C8` | Khóa dùng đồ: đặt 10 khi gửi yêu cầu dùng hoặc ghép, bằng 0 mới được gửi tiếp. Server trả lời thì mở; `0x009D9E0A` tự mở sau 1 giây |
| `0x014C3FB6` | Vẽ vật phẩm trong cửa sổ; `0x00C425FD` tìm model, `0x00A43DB0` nạp model và ảnh ở lần vẽ đầu. Thiếu ảnh hoặc model: hiện `MessageBox` rồi thoát game |
| `0x014D0FBC` | Giải mã BMD số 14 (`& 7`: TEA, 3-Way, CAST-128, RC5, RC6, MARS, IDEA, GOST) |
| `0x00FC1D0B` | Mở `CrashLog.txt` của client gốc |

**Lỗi đã sửa: Goblin không nhận đồ có option trên +16.** `Mix.bmd` của Webzen đòi option đúng `16..16` hoặc `20..20` ở 1.816 nguyên liệu; server cho tới +28 (`Common.ini` `Is28Option`, Jewel of Dark Life), nên client không khớp công thức và không gửi gì. Bản của IGC (commit `35fa90b00`) để `16..28` và `20..35`. `Tools/ClientItemTables/widen_mix_option.py` đặt lại hai khoảng đó; chạy lại sau mỗi lần cập nhật client Webzen.

### Điều kiện món chính của cửa sổ ghép

- `0x00A84A8D` đổi vật phẩm sang bảng 100 byte: mã `+0`, loại `+4`, KindA `+8`, KindB `+0xC`, level `+0x10`, option `+0x14`, độ bền `+0x1C`, cờ đặc biệt `+0x2C` (1 excellent, 2 đồ 380, 4 ancient, 8 harmony, 16 socket, 32 Lucky, 64 bông tai, 128 không có gì).
- `0x00A92748` nhận món chính: phải khớp nguyên liệu đầu của một công thức cùng nhóm (`0x00A89604`), không thì cửa sổ không nhận gì. `0x00A92967` tự đếm các nguyên liệu còn lại trong túi (`0x0081ECF9`: đồ chồng tính theo độ bền, đồ rời tính 1).
- Byte `+0x14C` của công thức là loại đồ cho phép (`0x00A850E5`): `B` trừ vũ khí Chaos, `E` vũ khí/giáp/khiên/cánh, `N` đồ Legendary ancient, `O` ngược lại.
- Vũ khí Ruud lên bậc: excellent, từ +11, option từ +16. Khiên: option từ +20.

## Món đang cầm trên tay và pet cưỡi

| VA | Vai trò |
| :--- | :--- |
| `0x0102DCFF` | S2C gói một món. Việc đầu tiên là gọi `0x00969568`, xóa món đang cầm (`+0x7C`). Gói độ bền `0x2A` gửi sau đó không còn món để sửa |
| `0x0096935C` / `0x009696B9` | Cầm món lên / trả món về chỗ cũ |
| `0x0082676A` | C2S di chuyển đồ. Byte 5: `F0` = bit 9-12 của mã, `01` = bit 13, `08` = 380, `02`/`04` = đồ có hạn |
| `0x01173ED0` | Ẩn pet cưỡi khi ra skill: byte 0 của thuộc tính skill (`0x0069E115`) bằng 1 thì giữ pet, còn lại đặt `CHARACTER+0x31F0` = 1 và giờ ở `+0x31F4` |
| `0x00E154CD` | Hiện lại pet khi quá 3.000 ms kể từ skill cuối |
| `0x00E15556` | Đang cưỡi hay không: trả 0 khi `+0x31F0` khác 0. Server không được báo, nên chỉ số của pet vẫn giữ |

## Công thức chỉ số từng class trong client (`1.21.28.0`)

Mỗi class có một lớp dẫn xuất từ `CCharacterStatBase` (vtable `0x01D54654`). Phương thức 0 của từng lớp tính chỉ số gốc từ điểm, chưa có đồ:

| Class | vtable | Class | vtable |
| :--- | :--- | :--- | :--- |
| `CDarkWizardStat` | `0x01D54884` | `CRuneWizardStat` | `0x01D555BC` |
| `CDarkKnightStat` | `0x01D547E8` | `CSlayerStat` | `0x01D559E8` |
| `CElfStat` | `0x01D54924` | `CGunCrasherStat` | `0x01D549BC` |
| `CMagicGladiatorStat` | `0x01D54CC0` | `CWhiteWizardStat` (Light Wizard) | `0x01D55C70` |
| `CDarkLordStat` | `0x01D54838` | `CMageStat` (Lemuria Mage) | `0x01D54C78` |
| `CSummonerStat` | `0x01D55B9C` | `CIllusionKnightStat` | `0x01D54C24` |
| `CRageFighterStat` | `0x01D553BC` | `CAlchemistStat` | `0x01D5443C` |
| `CGrowLancerStat` | `0x01D54970` | `CCrusaderStat` | `0x01D547A0` |

Kết quả ghi vào `CHARACTER_ATTRIBUTE`: `+0x1C0`..`+0x1C6` sát thương tay trái/phải, `+0x1CA`/`+0x1CC` phép, `+0x1CE`/`+0x1D0` nguyền, `+0x1BE` trúng PvM, `+0x19A` trúng PvP, `+0x19C` né PvP, `+0x1E0` né PvM, `+0x1E2` thủ. Điểm ở `+0x190`..`+0x198`, level qua `0x00743B8F`.

Đã chạy các hàm này ngoài game với 1.140 bộ chỉ số ngẫu nhiên và so với `CalcCharacter.lua`: khớp cả 16 class, kể cả buff của Dark Knight, Summoner và Gun Crusher. Các lớp này không tính AG và SD: client nhận hai số đó từ server.

## Giá vật phẩm trong shop NPC — `unpacked_main.exe 1.21.28.0` (2026-12-26)

- **Ô mô tả:** `0x00CA4EDB` `cmp [ebp+14h],1`. Bằng 1 (hàng của shop): `0x00CA4EE5`, giá mua, chữ 1620 kèm thuế. Bằng 0 (túi đồ): `0x00CA4FC7`, rồi `0x00CA4FE5`, giá bán lại, chữ 63 "Selling Price". Cả hai kết thúc ở `0x00CA5065`.
- **Lỗi đã sửa:** `MAIN_ITEM_PRICE_BUY_NEXT` trong `ItemSellSystem.h` ghi `0x00CA4FE5` thay vì `0x00CA4EE5`, nên mọi shop NPC hiện "Selling Price" bằng 1/3 giá mua. `IGC.dll` mới đã phát hành cho Launcher lúc 22:39 ngày 2026-12-26 (bản 20261226223919).
- **Client tự kiểm tra zen:** `0x009500B7` tính giá mua, `0x009500CE` so với zen (`+0x2D88`). Thiếu thì báo chữ 423 "You are short of Zen." và không gửi gói mua. Câu của server là "Not enough Zen to purchase." (Lang 865).
- **Hàm giá:** `0x014919A4` `__cdecl(item, mode)`, mode 0 giá mua, 1 giá bán (chia 3), 2 giá sửa đồ. Bảng thuộc tính là dòng `item.bmd` 708 byte: `+0x250` KindA, `+0x251` KindB, `+0x252` Type, `+0x253` TwoHand, `+0x254` DropLevel, `+0x258` skill, `+0x268` độ bền, `+0x288` Value, `+0x28C` Money, `+0x2AF` số lượng một chồng.
- **Đối chiếu 2.049 món của mọi shop:** vũ khí, giáp, khiên, sách skill và món có giá cố định khớp hết. Server: thiếu 1 zen thì từ chối, đủ đúng giá thì bán.
- **Đồ tiêu hao: server đã theo giá client** (`CItem::Value`, 2026-12-26; có hiệu lực từ lần mở lại GameServer kế tiếp). Lấy giá bằng cách chạy lại từng lệnh của `0x014919A4` cho mọi món trong shop:

| Món | Giá mua mới | Server trước đây trừ |
|---|---|---|
| Arrow +0 / +1 / +2 / +3 | 70 / 1.200 / 2.000 / 2.800 | 80 / 110 / 240 / 470 |
| Bolt +0 / +1 / +2 / +3 | 100 / 1.400 / 2.200 / 3.000 | 80 / 110 / 240 / 470 |
| Town Portal Scroll, Ale | 750 | 30 |
| Thuốc nhỏ và Antidote / thuốc vừa | 80 / 330 | 83 / 333 |
| Scroll of Archangel, Blood Bone +0 | 15.000 | 0 |
| Devil's Eye, Devil's Key +0 | 30.000 | 0 |
| Devil's Invitation +0 / Invisibility Cloak +0 | 120.000 / 540.000 | 0 |
| Mirror of Dimensions / Armor of Guardsman | 600.000 / 5.000 | 0 |
| Gemstone, Jewel of Harmony, hai loại đá tinh luyện (30 viên) | 562.500 | 150 |
| Bless of Light (Greater), Steel of Heaven (10 cái) | 1.000 | 100 |

  - Tên và mũi nỏ trước đây tính đúng theo KindB 10 / 11 rồi bị công thức chung ghi đè. Món có Value: `Value² × 10 / 12` (`0x01492C7C`), ngọc nhân số lượng.
  - Giá bán lại của tên, thuốc, Town Portal và ngọc cũng tăng theo, bằng 1/3 giá mua như client hiện. Vé +0, Mirror và Armor of Guardsman vẫn bán lại 1 zen (client hiện 0, `0x01494A5D`).
  - Mua thử trên server riêng: 2.042 trên 2.049 món khớp giá client; 1.412 món zen có NPC trên server thử đều bị từ chối khi thiếu 1 zen và trừ đúng giá khi đủ.
- **Talisman Element Change (14,317):** 7 món còn lệch đều là món này. Nó bán bằng 1.000 WCoin (`ItemPriceSystem.xml`), server không trừ zen, nên giữ nguyên giá zen 60.000.000; nâng lên chỉ làm tiền bán lại tăng từ 20 lên 60 triệu.
- **Món bán bằng WCoin, chưa sửa:** chỗ kiểm tra zen `0x009500B2` của client không biết `ItemPriceSystem.xml`, nên người mua vẫn phải cầm đủ giá zen gốc dù không bị trừ (Talisman 180.000.000, Jewel of Kundun 10.000.000, Blessing of Spirit 3.000.000). Đọc từ mã client, chưa thử trong game. Sửa ở `IGC.dll`.
