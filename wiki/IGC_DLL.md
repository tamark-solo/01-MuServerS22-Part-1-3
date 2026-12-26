# IGC_DLL (`IGC.dll` ↔ `zSources/dump/IGC_dump.dll`)

Catálogo de endereços, objetos globais e inicialização da DLL do cliente **Season 22 Part 1-3** (mapeamento REA atual baseado no dump `22.1.1.0` / Part 1-1).

---

## Metadados do Binário (Season 22 Part 1-3 — Atual)

- **Binário de referência (DLL / dump REA atual):** `zSources/dump/IGC_dump.dll` (`22.13.0+13`, 32.607.232 bytes, SHA-256 `513f57e8fbf0c70c834174ab35bd172e0a74c73b223da7ecb837a411cd69edb4`)
  - **Image Base:** `0x12590000` (`SizeOfImage = 0x01F23000`, `EntryVA = 0x139C0058`)
  - **Export `?Init@@YAHXZ`:** `0x12634F80` (RVA `0xA4F80`, ordinal 1) — REA `ev_dfa041e3bbe9adeb56f2a0f87c3bc39bb332ccfb462018fd64b6043acaa1ea33`
  - **Imports (`13` DLLs):** mesmas 13 DLLs (`kernel32.dll`, `USER32.dll`, `GDI32.dll`, `SHELL32.dll`, `ole32.dll`, `OLEAUT32.dll`, `IMM32.dll`, `CRYPT32.dll`, `OPENGL32.dll`, `WS2_32.dll`, `freetype.dll`, `DWrite.dll`, `ADVAPI32.dll`) — REA `ev_cf6ebf4ecb77b68c3e4f818c32abffb9de1e98beab2f173a1c3fd6d6886f8a47`
  - **Criptografia interna:** build oficial `22.13.0+13` substituiu Crypto++ 8.6 por OpenSSL 3.5.9 (`0` novas classes RTTI do IGC)
  - **`InitThread`:** `0x12635140` (faz polling em `MAIN_INIT_CHECK = 0x02099FF8` até virar `0x32`)
  - **`Setup()` (`0x12634FE0`, 34 chamadas):** `#31 CustomMap` (`0x125EAA50`), `#32 PlayerSkin/SkinShop.xdc` (`0x125F0190`, objeto `0x12A16220`, load `0x125F01C0`, parse `0x125F0D90`, hook `0x125F0110` em `0x01148A3C`, render `0x125F19A0`), `#33 CustomMonster` (`0x125EDE50`, `CreateMonster` hook `0x125ED4B0` com `[ebp-0x1714]`/`[ebp-0x170C]`), `#34 ModelView` (`0x1262D600`, hook único `0x0115F1C7` → `0x1262D5E0` / `0x1262CDF0`, retorno `0x0115F1CD`)
  - **Lua `Data.LoadXdc`:** `0x1262E360` (registrado em `0x1262E040` junto com `Data.LoadBmd` `0x1262E170`, helper compartilhado `PushXmlBuffer` `0x1262DD70`)
- **Binário de confirmação (Main):** `MuClient/unpacked_main.exe` (`1.21.28.0`, 101.033.984 bytes, SHA-256 `1B800120470E9C8EDDEEC97AB4E2FAA390014082CDE1629607A00397D2701D71`)
- **Arquitetura / ABI:** `Win32` (x86), `/MD` (`MultiThreadedDLL`), `NDEBUG` (obrigatório para compatibilidade de `std::string` com `main.exe`)
- **Projeto C++ correspondente:** `zSources/IGC_DLL.sln` (`zSources/ClientDLL/IGC_DLL.vcxproj`) — **`957/957` endereços do `main.exe 1.21.28.0` atualizados** (`799` alterados, `902` substituições em `60` arquivos)

### Histórico — Dump Anterior (`22.1.1.0` / Part 1-1)

- **Dump anterior:** `zSources/dump/IGC_dump.dll` (`22.1.1.0 S` / `T4`, 30.047.744 bytes, base `0x10CF0000`, SHA-256 `66cd5bb4253e0194d174679cc53c71f2640878fdfaf23c61ca37a7cbf46dc155`)

---

## Pontos de Entrada e Fluxo de Inicialização

Fonte confirmada em `zSources/ClientDLL/dllmain.cpp`:

| Endereço (VA) | RVA | Símbolo / Função | Arquivo C++ | Origem / Status | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `0x10D71D80` | `0x61D80` | `DllMain` | `dllmain.cpp` | `Confirmado (Código C++)` | Chamada por `dllmain_dispatch` (`0x10E4294B`) após init da CRT; chama `Init()` no `DLL_PROCESS_ATTACH` |
| `0x10E4294B` | `0x13294B` | `dllmain_dispatch` | CRT / dump | `Confirmado (Código C++)` | Dispatcher CRT que invoca `DllMain` |
| `0x10D71B70` *(atual `0x10D53560`)* | `0x63560` | `Init()` (export `?Init@@YAHXZ`) | `dllmain.cpp` | `Observado (REA/Dump)` | `ev_e2849399...`: `g_Config.Load` (`0x10CFC5D0` / `0x10EDC710`), `gLanguage.Init` (`0x10D257B0` / `0x10F7C310`), `gFontLoader.CheckFont` (`0x10D955A0` / `0x10FC4A98`) |
| `0x10D71D20` | `0x61D20` | `InitThread` | `dllmain.cpp` | `Confirmado (Código C++)` | Aguarda `0x02099FF8 == 0x32` (`MAIN_INIT_CHECK` no `main.exe` `1.21.28.0` após unpack; era `0x0205DFEC` na base `1.21.17.0`) e chama `Setup()` |
| `0x10D71BD0` *(atual `0x10D535C0`)* | `0x635C0` | `Setup()` | `dllmain.cpp` | `Observado (REA/Dump)` | No `IGC_dump.dll` atual inicializa **34** subsistemas (inclui `ChatExt` em #11 `0x10D4EDC0` e `PlayerSkin` em #34 `0x10D49970`) |

### Chamadas de `Init()` (`0x10D71B70`)

| Endereço Função | Endereço Objeto | Chamada C++ | Origem / Status | Observações |
| :--- | :--- | :--- | :--- | :--- |
| `0x10D1C590` | `0x10EFB670` | `g_Config.Load()` | `Confirmado (Código C++)` | Lê `MuClient/config.ini` |
| `0x10D45A10` | `0x10F9B270` | `gLanguage.Init()` | `Confirmado (Código C++)` | Inicializa idioma |
| `0x10DB3CF0` | `0x10FE38F8` | `gFontLoader.CheckFont()` | `Confirmado (Código C++)` | Verifica `[InstallFont]` |

---

## Subsistemas Inicializados por `Setup()` (`0x10D71BD0`)

Ordem exata de chamada em `zSources/ClientDLL/dllmain.cpp`:

| # | Chamada C++ | Endereço Função (VA) | Endereço Objeto (VA) | Origem / Status | Observações |
| :-: | :--- | :--- | :--- | :--- | :--- |
| 1 | `gDllConsole.Init(DLLCONSOLE_TITLE)` | `0x10D2EE60` | `0x10F95F20` | `Confirmado (Código C++)` | Console de debug da DLL |
| 2 | `g_ServerInfo.Load(SERVERINFO_FILE)` | `0x10D7F610` | `0x10FDAF68` | `Confirmado (Código C++)` | Lê `ServerInfo` |
| 3 | `gLangExtension.Init()` | `0x10D77080` | `0x10FDA4B8` | `Virtualizado/Emulado` | Parte nativa em `0x10D77010` |
| 4 | `g_MainPatch.Init()` | `0x10D6D330` | `0x10EDFA50` | `Confirmado (Código C++)` | Patches binários no `main.exe` |
| 5 | `gWindowProc.Init()` | `0x10DBBD10` | `0x10FE4D58` | `Confirmado (Código C++)` | Hook de `WndProc` / input |
| 6 | `gFontRenderer.Init(...)` | `0x10DB6390` | `0x10FE3908` | `Confirmado (Código C++)` | `[InstallFont] Size` em `0x10EFB6BC` |
| 7 | `gProtocolParse.Init()` | `0x10D7D720` | `0x10FDAE98` | `Confirmado (Código C++)` | Hooks de parsing de pacotes S22 |
| 8 | `gAntiHack.Init()` | `0x10D165E0` | `0x10EEB3F0` | `Confirmado (Código C++)` | Proteções client-side |
| 9 | `gFontWatch.Init()` | `0x10D8A570` | `0x10FE1BE0` | `Confirmado (Código C++)` | Monitoramento de fonte |
| 10 | `gCameraNew.Init()` | `0x10D185D0` | `0x10EEB438` | `Virtualizado/Emulado` | Câmera 3D recuperada por emulação (`0x10D5F120` no atual) |
| 11 | `gChatExt.Init()` | `0x10D4EDC0` *(base `0x10CF0000`)* | `0x10F92095` | `Observado (REA/Dump)` | **Lote 1:** Extended Chat/Whisper 120 chars (`ChatExt.cpp/.h`), confirmado em `unpacked_main.exe` |
| 12 | `gCustomRank.Init()` | `0x10D2E3B0` | `0x10F93B08` | `Confirmado (Código C++)` | Custom Rank |
| 13 | `gRankBar.Clear()` | `0x10D71880` | `0x10FB1050` | `Confirmado (Código C++)` | Limpeza da barra de rank |
| 14 | `gCharacterInfo.Init()` | `0x10D1B090` | `0x10EEB5D0` | `Confirmado (Código C++)` | Informações estendidas de personagem |
| 15 | `gCharacterSelect.Init()` | `0x10D1BC30` | `0x10EFB658` | `Confirmado (Código C++)` | Tela de seleção de personagem |
| 16 | `gItemExt.Init()` | `0x10D74020` | `0x10FD9F88` | `Confirmado (Código C++)` | Extensões de itens |
| 17 | `gCustomJewels.Init()` | `0x10D258C0` | `0x10EFDED4` | `Confirmado (Código C++)` | Joias customizadas |
| 18 | `gItemStaticOption.Init()` | `0x10D3DDD0` | `0x10F9A720` | `Confirmado (Código C++)` | Opções estáticas de item |
| 19 | `gExtendedOption.Init()` | `0x10D31A90` | `0x10F98B70` | `Confirmado (Código C++)` | Opções estendidas |
| 20 | `gItemSellSystem.Init()` | `0x10D3A1F0` | `0x10F9A618` | `Confirmado (Código C++)` | Sistema de venda de itens |
| 21 | `gFlagSystem.Init()` | `0x10D345B0` | `0x10F98C08` | `Confirmado (Código C++)` | Sistema de bandeiras |
| 22 | `gMapAttrExt.Init()` | `0x10D6D690` | `0x10FB0F78` | `Confirmado (Código C++)` | Atributos estendidos de mapa |
| 23 | `gEventManagerEx.Init()` | `0x10D721F0` | `0x10FB16CC` | `Confirmado (Código C++)` | Event Manager estendido |
| 24 | `gServerListDisplay.Init()` | `0x10D80990` | `0x10FDB46C` | `Confirmado (Código C++)` | Exibição da lista de servidores |
| 25 | `gGensExt.Init()` | `0x10D72380` | `0x10FB16F0` | `Confirmado (Código C++)` | Extensões de Gens |
| 26 | `gReconnectSystem.Init()` | `0x10D7E260` | `0x10FDAEDC` | `Confirmado (Código C++)` | Sistema de reconexão |
| 27 | `gIGCDashboard.Init()` | `0x10D366D0` | `0x10F98E74` | `Confirmado (Código C++)` | Integração Dashboard / Discord |
| 28 | `gItemBankMng.Init()` | `0x10D37770` | `0x10F9A608` | `Virtualizado/Emulado` | Loader reconstruído |
| 29 | `gDailyReward.Init()` | `0x10D2E9D0` | `0x10F95DD8` | `Virtualizado/Emulado` | Loader reconstruído |
| 30 | `gSpecialShop.Init()` | `0x10D34AC0` | `0x10F98C38` | `Confirmado (Código C++)` | Special Shop |
| 31 | `gCustomMap.Init()` | `0x10D28340` | — | `Confirmado (Código C++)` | Mapas customizados (recursos mantêm owners do `main`) |
| 32 | `gCustomMonster.Init()` | `0x10D2B430` | `0x10EC6068` | `Confirmado (Código C++)` | Level hook, `CustomMonster.xdc` e hooks custom-monster/Game |
| 33 | `gModelView.Init()` | `0x10D68A40` | `0x10FA34C0` | `Confirmado (Código C++)` | Visualização de modelos 3D |
| 34 | `gPlayerSkin.Init()` | `0x10D49970` *(base `0x10CF0000`)* | `0x10F91FA8` | `Observado (REA/Dump)` | **Lote 2:** Player skins em monstros (`PlayerSkin.cpp/.h`), chamado em `0x10D5371A` logo após `gModelView.Init()` (`0x10D53710`) |

---

## Lote 1 — `ChatExt` e Bindings Lua `Data` / `Lang` (Base `0x10CF0000`)

### `ChatExt` (`zSources/ClientDLL/ChatExt.cpp` / `ChatExt.h`)

| Endereço (VA) | RVA | Símbolo / Função | Arquivo C++ | Origem / Status | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `0x10D4ECC0` | `0x5ECC0` | `GetChatTextLength(lpPacket)` | `ChatExt.cpp` | `Observado (REA/Dump)` | `strnlen(lpPacket + 0x0D, min(lpPacket[1] - 0x0D, 0x79))` |
| `0x10D4ECF0` | `0x5ECF0` | `CopyChatText(lpPacket)` | `ChatExt.cpp` | `Observado (REA/Dump)` | Copia até `0x79` bytes para `g_szChatCopyBuffer` (`0x10F92098`) |
| `0x10D4ED30` | `0x5ED30` | `ChatRecvLenHook` | `ChatExt.cpp` | `Observado (REA/Dump)` | Hook em `0x009C5C71`, retorna para `[0x10EC0B2C]` (`0x009C5C7F`) |
| `0x10D4ED60` | `0x5ED60` | `ChatSendHook1` | `ChatExt.cpp` | `Observado (REA/Dump)` | Hook em `0x00835021`, retorna para `[0x10EC0B28]` (`0x00835073`) |
| `0x10D4ED80` | `0x5ED80` | `ChatRecvCopyHook` | `ChatExt.cpp` | `Observado (REA/Dump)` | Hook em `0x009C6046`, retorna para `[0x10EC0B34]` (`0x009C6050`) |
| `0x10D4EDA0` | `0x5EDA0` | `ChatSendHook2` | `ChatExt.cpp` | `Observado (REA/Dump)` | Hook em `0x009C7BE3`, retorna para `[0x10EC0B30]` (`0x009C7C26`) |
| `0x10D4EDC0` | `0x5EDC0` | `CChatExt::Init()` | `ChatExt.cpp` | `Observado (REA/Dump)` | 5 patches de byte (`0x78`/`0x79`) + 4 hooks `JMP` em `main.exe` |
| `0x10D4EE60` | `0x5EE60` | `SendExtendedChat` | `ChatExt.cpp` | `Observado (REA/Dump)` | Monta pacote `0xC1` de até `0x79 + 0x0E` bytes via `gProtocolParse.DataSend` (`0x10D5EE80`) |

### Bindings Lua `Data` e `Lang` (`zSources/ClientDLL/LuaDataBindings.cpp` / `.h`)

| Endereço (VA) | RVA | Símbolo / Função | Arquivo C++ | Origem / Status | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `0x10D4A8C0` | `0x5A8C0` | `PushXmlNode(L, node, depth)` | `LuaDataBindings.cpp` | `Observado (REA/Dump)` | Constrói `{ name, attr, kids }` recursivamente até profundidade `32` |
| `0x10D4AA30` | `0x5AA30` | `RegisterLuaDataBindings(L)` | `LuaDataBindings.cpp` | `Observado (REA/Dump)` | Registra globais `Data.LoadBmd`, `Lang.GetText` e `Lang.TYPE` |
| `0x10D4AB40` | `0x5AB40` | `LuaDataLoadBmd(L)` | `LuaDataBindings.cpp` | `Observado (REA/Dump)` | Lê arquivo, decifra XOR 32 bytes (`0x10EC0AD4`) e faz parse Pugixml |
| `0x10D4AE20` | `0x5AE20` | `LuaLangGetText(L)` | `LuaDataBindings.cpp` | `Observado (REA/Dump)` | Encaminha `(section, index)` para `CLanguage::GetText` (`0x10D25290`) |

---

## Lote 2 — `PlayerSkin` e `UI.SetPlayerSkins` (Base `0x10CF0000`)

Objeto global `gPlayerSkin` em `0x10F91FA8`, auxiliar `g_lpLastRenderedChar` em `0x10F92014` (`0x10F92018`/`0x10F9201C`/`0x10F92020` de scratch) e log em `PlayerSkin.log`.

| Endereço (VA) | RVA | Símbolo / Função | Arquivo C++ | Origem / Status | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `0x10D49690` | `0x59690` | `CalcAttackSpeedHook` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Hook `JMP` em `0x011520C3`; força temporariamente `*(DWORD*)(lpChar + 0x32B8) = 0x0A94` (`MODEL_PLAYER`) quando `lpChar[0x0E] != 0 && lpChar[0x3297] == 1` |
| `0x10D496F0` | `0x596F0` | `CPlayerSkin::DecodeEquipment` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Decodifica slots direita/esquerda (`+0xAE9`) e wing (via `0x01137373`) para `m_mapEquip[lpChar]` |
| `0x10D498C0` | `0x598C0` | `ChangeCharacterExtHook` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Hook `JMP` em `0x0113622E`; chama `OnChangeCharacterExt` (`0x10D4A090`), senão retorna a `[0x10EC0ACC]` (`0x01136233`) |
| `0x10D498F0` | `0x598F0` | `PostMonsterRenderHook` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Hook `JMP` em `0x01133518` (compatível com `CustomMonster.cpp`); restaura `ecx = 0x020913A0` e retorna a `[0x10EC0AD0]` (`0x0113351D`) |
| `0x10D49970` | `0x59970` | `CPlayerSkin::Init()` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Setup #34 (`0x10D5371A`); instala os 4 hooks em `main.exe` |
| `0x10D499D0` | `0x599D0` | `CPlayerSkin::IsPlayerSkin` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Checa `lpChar[0x0E] != 0`, `lpChar[0x3297] == 1`, model `!= 0x0A94` e `*(short*)(lpChar + 0x14E)` em `m_setMonsters` |
| `0x10D49A50` | `0x59A50` | `CPlayerSkin::ResolveModelLinks` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Cacheia vínculo dos ossos do jogador (`0x21, 0x2A, 0x2F`) nos ossos do monstro e matriz 3x4 via quaternion/posição da ação 0 |
| `0x10D4A030` | `0x5A030` | `CPlayerSkin::Log` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Append com `\n` em `PlayerSkin.log` |
| `0x10D4A080` | `0x5A080` | `CallOrigCalcAnimSpeed` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Trampolim naked (`push ebp; mov ebp, esp; sub esp, 0x1C; jmp [0x10EC0AC4]`) -> `0x011520C9` |
| `0x10D4A090` | `0x5A090` | `OnChangeCharacterExt` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Resolve `lpChar` via `0x0069BD81` / `0x006DF2A0` se nulo e chama `DecodeEquipment` para skins |
| `0x10D4A0E0` | `0x5A0E0` | `CPlayerSkin::GetPartSlot` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | `(iSlot < 2) ? (lpChar + 0x19B4 + iSlot * 0x3FC) : (lpChar + 0x21AC)` |
| `0x10D4A110` | `0x5A110` | `CPlayerSkin::RenderEquipment` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Aplica `m_vtBoneBuffer` em `lpObj+0x318` e renderiza direita/esquerda/wing via `0x01077410` |
| `0x10D4A640` | `0x5A640` | `RenderEquipCallHook` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Hook `CALL` em `0x01124C70`; renderiza skin (marca `g_lpLastRenderedChar`) ou encaminha a `0x0115A4A6` |
| `0x10D4A680` | `0x5A680` | `CPlayerSkin::SetMonsters` | `PlayerSkin.cpp` | `Observado (REA/Dump)` | Atualiza `m_setMonsters` e loga `"SetPlayerSkins: %d monsters"` |
| `0x10D41B00` | `0x51B00` | `CLuaUIManager::SetPlayerSkins` | `LuaUIBindings.cpp` | `Observado (REA/Dump)` | Binding Lua `UI.SetPlayerSkins(table)` registrado em `CLuaUIManager::RegisterBindings` (`0x10D39E12` ref) |

---

## Lote 3 — Fixes `btNotAddMasterLevelToLevel` (`CharacterInfo` + `ItemExt`) (Base `0x10CF0000`)

| Endereço (VA) | RVA | Símbolo / Função | Arquivo C++ | Origem / Status | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `0x10CFAC30` | `0xAC30` | `CCharacterInfo::GetEffectiveLevel` | `CharacterInfo.cpp` | `Observado (REA/Dump)` | Lê `m_bNotAddMasterLevel` (`+0x11`); se ativo chama `GetShownLevel()`, senão chama `0x007423A1` (`CHARACTER_ATTRIBUTE*`) |
| `0x10CFADB0` | `0xADB0` | `CCharacterInfo::GetShownLevel` | `CharacterInfo.cpp` | `Observado (REA/Dump)` | Quando `0x0115A1DC(+0x188)` retorna `AL == 1`, devolve `*(int*)(lpAttribute + 0x18)`; caso contrário retorna `0` explícito (`xor eax, eax`) |
| `0x10CFB300` | `0xB300` | `CCharacterInfo::PatchNotAddMasterLevel` | `CharacterInfo.cpp` | `Observado (REA/Dump)` | Marca `m_bNotAddMasterLevel = true`, aplica `NOP` em `0x007423B3` e instala 4 hooks `CALL` (`0x0090A4E1`, `0x009844AC`, `0x00995A53`, `0x00996877`) |
| `0x10D568D0` | `0x668D0` | `CItemExt::UpdateSlotDecoEffect` | `ItemExt.cpp` | `Observado (REA/Dump)` | Chamada `0x10D568FA` → `gCharacterInfo.GetEffectiveLevel()` (`0x10CFAC30`) no lugar de chamada direta a `0x007423A1` |

---

## Status Final da Auditoria (Itens Encerrados e Fronteiras Protegidas)

Varredura completa em `IGC_dump.dll` (437 chamadas de `HookManager`, 34 subsistemas de `Setup()`, 4 tabelas `switch` de `GameProtocol::ProtocolCore`, `ProtocolCorePost`, 41 chaves de `CConfig::Load`, bindings Lua e strings/RTTI):

- **Guardas LuaUI (encerrado — já presente):** verificações fora de contexto/callback já implementadas em `LuaUIDrawing.cpp`, `LuaUIGameWindow.cpp`, `LuaUIWindow.cpp` (corte automático após 3 erros consecutivos, alinhado a `0x10D337B0`) e `UIRender.cpp` (`IgnoreOutsideRender` com throttle de `1000 ms`, alinhado a `0x10D3A3D0`). As strings extras na `.rdata` (`0x10D379BB`, `0x10D39152`, `0x10D411CC`, `0x10D47350`) são apenas etiquetas de diagnóstico não exibidas por `0x10D3A3D0`.
- **`CSpeedServer` (`SpeedServerItemReqChange.bmd`), `PathTrace.log` e `Engine optimisations: ON` (encerrado — código morto):** possuem **0 referências** em todo o binário `IGC_dump.dll` (incluindo `.winlice`).
- **Fix local preservado (`MainPatch.cpp`):** os 3 patches de byte `0x0102431C`/`0x0102431D`/`0x01024320` (máscara/shift de nível `W` no `main.exe`) não constam na `IGC_dump.dll`, mas foram validados no código do cliente em `unpacked_main.exe` (`0x01024319`) e mantidos.
- **Fix local loopback (`MainPatch.cpp` — `SetConnectionInfo`):** patch de 1 byte `MemSet(0x010484CB, ASM_JMPS, 1)` (`75 20` → `EB 20`, `jmp short 0x010484ED`) em `CWsctlc::Connect` (`0x01048427`, validado em `MuClient/unpacked_main.exe`) para ignorar o bloqueio explícito de `127.0.0.1` (`0x010484C4..0x010484E8`).
- **`CustomMap` (única fronteira virtualizada):** `0x10D074D0` (`0x014A2EF1`, `.xtt`/`.att`), `0x10D07930` (`0x014A2A6E`, `.xap`/`.map`) e `0x10D07B40` (`0x014B3795`, `.xbj`/`.obj`) entram imediatamente em `.winlice` (`0x11C2350C`, `0x11C3963D`, etc.); o `CustomMap.cpp` mantém os leitores padrão `.att`/`.map`/`.obj` do `main.exe`.

---

## Auditoria de Logs (`IGC_dump.dll`, base `0x10CF0000`)

Varredura de strings `.log`/`.txt`, RTTI (`Console`/`Log`/`Debug`/`Error`/`Trace`) e xrefs/chamadas em `.text`/`.rdata` confirmou que **não existem outros arquivos `.log`/`.txt` ou loggers ocultos** além dos já conhecidos:

| Mecanismo | Endereço / Xref (`IGC_dump.dll`) | Status / Observações |
| :--- | :--- | :--- |
| **`CDllConsole::Log`** | Objeto `gDllConsole` `0x10F76FC0`; função `0x10D0EC00` (`ret 0`) | Stub vazio no binário Release; chamadas reais de log apenas em `FontWatch` (`0x10D6BE83` erro `0x10E6D798`, `0x10D6C01C` taxa `0x10E6D93C`). |
| **`CLuaConsole` (`.\LuaConsole.log`)** | Strings `0x10E66F2C` / `0x10E67044` (xref `0x10D10487`) | Já reconstruído em `LuaConsole.cpp/.h`. |
| **`CPlayerSkin` (`PlayerSkin.log`)** | String `0x10E6A9F8` (xref `0x10D4A037`) | Já reconstruído em `PlayerSkin.cpp/.h`. |
| **`PathTrace.log`** | String `0x10E6D144` | `0` xrefs (código morto). |
| **`DisableDebugConsole`** | String `0x10E6515C` (xref `0x10CFCC42`) | Chave lida em `CConfig::Load` (`[Lua]`), sem uso no dump. Na DLL compilada, `1` em `config.ini` impede o console e o `IGC_DebugConsole.txt` (`CDllConsole::Init`); o cliente publicado por `Tools/Publish-Client.ps1` usa `1`. |

---

## Mapeamento Completo: Funções em `IGC_dump.dll` Ausentes no `src` (Base `0x10CF0000`)

Auditoria cruzada cobrindo as **74 classes RTTI** (não-biblioteca), os **354 alvos únicos de `HookManager`** (`0x10D58CC0..0x10D590A0`), os **34 subsistemas de `Setup()`** e as **69 funções virtualizadas em `.winlice`** (`0x10CF1000..0x10DA0280`):

### 1. Ausentes no `src` por Fronteira Virtualizada (`.winlice`, 3 hooks em `main.exe`)

| Módulo | Função (`IGC_dump.dll`) | Stub `.winlice` | Hook `main.exe` | Instalação no dump | Status no `src` |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`CCustomMap` (`.xtt`/`.att`)** | `0x10D074D0` | `jmp 0x11C2350C` | `0x014A2EF1` | `0x10D0713F` | Ausente — `CustomMap.cpp` mantém leitor `.att` padrão do `main.exe` |
| **`CCustomMap` (`.xap`/`.map`)** | `0x10D07930` | `jmp 0x11C3963D` | `0x014A2A6E` | `0x10D07153` | Ausente — `CustomMap.cpp` mantém leitor `.map` padrão do `main.exe` |
| **`CCustomMap` (`.xbj`/`.obj`)** | `0x10D07B40` | `jmp 0x11C386BF` | `0x014B3795` | `0x10D07167` | Ausente — `CustomMap.cpp` mantém leitor `.obj` padrão do `main.exe` |

### 2. Classes RTTI Sem Classe Homônima no `src` (4 de 74)

| Classe RTTI | Endereços (`IGC_dump.dll`) | Callers | Status no `src` |
| :--- | :--- | :--- | :--- |
| **`CKeyGenerater`** | `vt 0x10E6C434`, ctor `0x10D583C0`, dtor `0x10D583D0`/`0x10D583E0`, `GenerateKeyValue` `0x10D58400` | `0x10D59189` (`GameProtocol`) | **Funcionalmente presente** como `CAntiHack::GetNextAttackKey` (`GameProtocol.cpp` `CGAttack`) |
| **`CLargeRand`** | `vt 0x10E6C450`, ctor `0x10D58B70` (init `0x10CF5295`), dtor `0x10D58B90`/`0x10D58BA0` | `0` fora de ctor/dtor | **Código morto** |
| **`CSpeedServer`** | `vt 0x10E6DAF0`, ctor `0x10D6C160` (init `0x10CF5425`), dtor `0x10D6C170`/`0x10D6C180` | `0` fora de ctor/dtor | **Código morto** |
| **`WRandom512`** | `vt 0x10E702A4`, ctor `0x10DA00F0` (init `0x10CF5555`), dtor `0x10DA0120`/`0x10DA0130`, `InitSeed` `0x10DA0150` | Só `0x10DA010D` (do próprio ctor) | **Código morto** |

### 3. Funções Virtualizadas (`.winlice`) Já Reconstruídas/Emuladas no `src` (66 de 69)

As demais 66 funções com salto para `.winlice` em `0x10CF1000..0x10DA0280` já possuem equivalente funcional em `zSources/ClientDLL/`:

| Módulo | Qtd. VM | Endereços das Funções (`IGC_dump.dll`) |
| :--- | :---: | :--- |
| **`CSessionCryptor`** | 11 | `0x10D631D0`, `0x10D637F0`, `0x10D63860`, `0x10D63930`, `0x10D639A0`, `0x10D63A10`, `0x10D63A70`, `0x10D63AF0`, `0x10D63B50`, `0x10D63BC0`, `0x10D63CF0` |
| **`MULua`** | 10 | `0x10D4F6A0`, `0x10D4F780`, `0x10D4F920`, `0x10D4FAD0`, `0x10D507F0`, `0x10D50A80`, `0x10D50BE0`, `0x10D50DA0`, `0x10D51140`, `0x10D512C0` |
| **`CCustomMap` (exceto `.xtt`/`.xap`/`.xbj`)** | 7 | `0x10D06620`, `0x10D06C60`, `0x10D07300`, `0x10D08770`, `0x10D096E0`, `0x10D09C90`, `0x10D09D80` |
| **`LuaManager`** | 7 | `0x10D29E50`, `0x10D29EE0`, `0x10D29FE0`, `0x10D2A100`, `0x10D2A840`, `0x10D2AAC0`, `0x10D2AAF0` |
| **`MuCrypto`** | 5 | `0x10D51E40`, `0x10D523F0`, `0x10D526C6`, `0x10D52BA0`, `0x10D52F10` |
| **`CServerInfoBMD`** | 5 | `0x10D60BD0`, `0x10D61043`, `0x10D61A40`, `0x10D61C10` *(2 saltos: `0x10D61C29` e `0x10D61CBE`)* |
| **`CCameraNew`** | 4 | `0x10CF84C0`, `0x10CF85E0`, `0x10CF9980`, `0x10CF9D30` |
| **`CIGCDashboard`** | 3 | `0x10D16390`, `0x10D16470`, `0x10D166E0` |
| **`GameProtocol`** | 3 | `0x10D5BE80`, `0x10D5DE30`, `0x10D5E210` |
| **`CDllConsole` / `MapFog`** | 2 | `0x10D0ED50`, `0x10D0F0A0` |
| **`CFlagSystem`** | 2 | `0x10D15560`, `0x10D157F0` |
| **`CCustomMonster`** | 1 | `0x10D0A610` |
| **`CDailyReward`** | 1 | `0x10D0E8F0` |
| **`CItemBankMng`** | 1 | `0x10D17510` |
| **`CLuaGameScript`** | 1 | `0x10D307A0` |
| **`CLangExtension`** | 1 | `0x10D58A80` |
| **`Engine`** | 1 | `0x10D68BD0` |
| **`UI*`** | 1 | `0x10D715FD` |
| **`CRT`** | 1 | `0x10CF2C2A` |

*(Nota: os 20 alvos `HookManager` não encontrados literalmente por string incluem 14 offsets em passo de 7 bytes de `0x006D238D` já escritos por loop em `CharacterInfo.cpp`, 1 byte de versão `0x0205DFF0` em `MAIN_CLIENT_VERSION + 4`, 2 trampolins já cobertos em `MeshRenderer`/`ModelLookup` (`0x0107269F`, `0x00C2E98C`) e os 3 hooks `.xtt`/`.xap`/`.xbj` acima.)*

### 4. Cobertura Global

- **`Setup()`:** **34/34** subsistemas presentes em `zSources/ClientDLL/dllmain.cpp`.
- **`HookManager` (`0x10D58CC0..0x10D590A0`):** **351/354** alvos únicos presentes em `zSources/ClientDLL/` (os únicos **3** ausentes são os 3 hooks `.xtt`/`.xap`/`.xbj` de `CCustomMap`).
- **Conclusão:** não há nenhuma outra função ativa ou subsistema de gameplay/rede/UI faltando portar da `IGC_dump.dll` para `zSources/ClientDLL/`.

### 5. Correção Confirmada em `CProtocolParse::RecvParse` (`0x10D5F270`, base `0x10CF0000`)

- Quando `m_bHandshake == false && btHead != 0xF4` e `CheckHandshake` (`0x10D5F0E0`) retorna `false`, o dump (`0x10D5F3FD..0x10D5F407`) chama `CloseSessions()` (`0x10D5EC90`) e **prossegue diretamente** para `0x10D5F407` (sem `continue;`), permitindo que o greeting `C1 04 00 01` do `ConnectServer` chegue ao `main.exe`.
- O `continue;` indevido em `zSources/ClientDLL/ProtocolParse.cpp` foi removido para manter paridade estrita com o dump.

### 6. Correções S22 Part 1-3 (`22.13.0+13`, base `0x12590000`) — `CustomMap::MapNameHook` e `ModelLookup`

- **`CustomMap::MapNameHook` (`zSources/ClientDLL/CustomMap.cpp`):**
  - Hook `JMP` instalado em `0x014BD23A` (ref. dump `0x125E9976`).
  - `g_dwMapNameNext` corrigido de `0x014BD204` (meio de `push 0x1ad6`, pulando `mov ecx, 0x74751d0` e causando `STATUS_ACCESS_VIOLATION` lendo `0x00000038` em `0x00F2D336` no `OpenWorld(94)`) para **`0x014BD240`** (dump `0x1294E04C`).
  - `g_dwMapNameDone`: **`0x014BD274`** (dump `0x1294E050`).
- **`CModelLookup` (`zSources/ClientDLL/ModelLookup.cpp`):**
  - Assinatura em `0x00A02696` atualizada de `{0x7D, 0x86, 0x00, 0x00}` (`0x867D` / `34429`) para **`{0xD8, 0x86, 0x00, 0x00}`** (`0x86D8` / `34520`), e `RangeLast[2]` atualizado para `34520`.

### 7. Porting de Opcodes S22 Part 1-3 (`22.13.0+13`, base `0x12590000`)

Confirmados em `IGC_dump.dll` (`22.13.0+13`: `RecvParse` `0x12640A80`, `SendPacket` `0x12640D00`, `ProtocolCorePre` `0x1263B300`, `ProtocolCorePost` `0x12640000`, `CGLogin` `0x1263B110`, `CGAttack` `0x1263AB20`):

- **C2S atualizados em `ProtocolParse.cpp`, `GameProtocol.cpp`, `ReconnectSystem.cpp`, `FlagSystem.cpp`, `LuaUIWindow.cpp`:**
  - `0xF3:03` → `0x9A:01` (`Login`), `0xF7:01` → `0x5A:01` (`MapSvrAuth`), `0xB0` → `0x37` (`LiveClient`), `0x10` → `0x55` (`Attack`), `0x50` → `0xC4` (`SetPacket50Value`)
  - `0xB7:15` → `0x81:52` (`CharMapJoin`), `0xB7:16` → `0x81:30` (`CharList`), `0xB7:31` → `0x81:03` (`MoveDataLoadingOk`)
  - `0xBD:00` → `0x19:00` (`FlagSystem`), `0x26` → `0x4D` (`LuaUIWindow` close)
- **S2C atualizados em `ProtocolParse.cpp` e `GameProtocol.cpp`:**
  - `0x90:02` → `0x50:01` (`PMSG_JOINRESULT` / auth gate), `0x90:FE` → `0x50:02` (`OnLoginResult`)
  - `0x41` → `0x53` (`C1`: `04->01`, `08->03`, `11->13`, `20->53`, `23->50`, `24->60`, `35->07`, `50->32`, `51->14`; `C2`: `04->01`)
  - `0x26` → `0x4D` (`ServerAddress`), `0xA2` → `0xB3` (`Damage`), `0xB2` → `0xA9` (`B2Value`), `0xDF` → `0x90` (`Life`), `0xC5:05` → `0x3C:63` (`StatInfo`)
  - `ProtocolCorePost`: `0x34:0C` → `0xC1:09`, `0x34:10` → `0xC1:01`, `0x71:15` → `0x51:A0`
- **`CAntiHack::GetNextAttackKey` / `g_iAttackKeyTable` (`zSources/ClientDLL/AntiHack.cpp`):**
  - `GetNextAttackKey`: `0x12639E10` (`CGAttack` `0x1263AB20` envia `0x55`, 12 bytes, `dwAttackKey` em `+0x08`).
  - `GCCharacterInfoRecv` (`0x53:03`): `0x1263C990` lê a seed em `+0x70` (`112`) para `0x1296EA68`.
  - Tabela `g_iAttackKeyTable` em `0x12967BE8` (10×4 `int`): corrigido `[5][1]` de `0x017B686C` (`24864876`) para **`0x0178341C`** (`24654876`), igualando `zSources/GameServer/user.cpp` (`g_AttackKeyStep`) e `KeyGenerater.h` (`KEY_GENERATE_FILTER`), eliminando o dessinc `[CGAttack] dwAttackKey does not match server key`.
- **`ViewportExt::GCFlagRecv` (`zSources/ClientDLL/ViewportExt.cpp`):**
  - Corrigido check residual `C1 41:11` para **`C1 53:13`** (confirmado em `IGC_dump.dll` `0x1263B4AB` → `0x1263D120`).
- **Console de Debug (`zSources/ClientDLL/IGC_DLL.vcxproj`):**
  - `IGC_DEBUG_CONSOLE` habilitado também em `Release|Win32` (mantendo `NDEBUG` e `/MD`), ativando as macros `DLL_DBG_*` no console e o log em `IGC_DebugConsole.txt`.
- **`ItemExt.cpp` (`ItemCheck1` / `ItemCheck2`):**
  - Corrigido VA residual da `1.21.17.0` `0x8073BD` para **`0x00809783`** (`1.21.25.0`, delta `+0x23C6`, linhas 323, 329, 352 e 358).

### 8. Porting de Offsets para `main.exe 1.21.28.0` (S22 Part 1-3)

- **Alvo:** `MuClient/unpacked_main.exe` `1.21.28.0` (Scylla dump limpo, `101.033.984` bytes, SHA-256 `1B800120470E9C8EDDEEC97AB4E2FAA390014082CDE1629607A00397D2701D71`).
- **Offsets aplicados:** **`957 / 957`** validados (`799` alterados, `158` inalterados; `902` substituições em `60` arquivos via `Tools/MainSigMaker.py apply --write`, `0` VAs residuais de `1.21.25.0`).
  - `MainPatch.cpp`: loopback `0x0105DCC6` → **`0x0105DE0E`** (log atualizado na linha 367); `MAINPATCH_TEXT_END` mantido em **`0x01D51FFD`**.
  - `CameraNew.h`: `CAMERA_MAIN_ANGLE_X` `0x01DA6C30` → **`0x01DA6C60`** (`+0x30`, única entrada `.rdata` deslocada).
  - `ModelLookup.cpp`: `23 / 23` assinaturas verificadas byte a byte (`RangeLast[2]` = `34520` / `0x86D8`).
  - `CustomMonster.h`: `MAIN_CREATE_MONSTER_HOOK` `0x0115FD3E` → **`0x0115FE8B`**.
- **Opcodes:** **`0` mudanças** S2C/C2S entre `1.21.25.0` e `1.21.28.0` (`GameServer/ProtocolTranslate.cpp` inalterado).
- **Build `MuClient/IGC.dll` (`Release|Win32`, `/MD`, `NDEBUG`, `IGC_DEBUG_CONSOLE`):** `0` erros (`1` aviso `LNK4075`), `1.805.824` bytes, SHA-256 **`8F2238BB9FE2D26F7E229C0AC3B17260A5F89289D15D316EAFF3FCBD92AF2E73`**.
- **Banco SigMaker regenerado (`Tools/MainSigDB.json` `1.21.28.0`):** `844` `code_unique`, `10` `code_multi`, `95` `data_xref`, `6` `derived_data`, `2` `data_failed`; autoteste **`954 / 957` (`99,69%`)**.

## `CrashRecorder` (không có trong dump)

`zSources/ClientDLL/CrashRecorder.cpp` ghi `MuCrash.log` cạnh `main.exe` khi client văng: địa chỉ lỗi, thanh ghi, các địa chỉ trả về. Tối đa 8 lần mỗi lần chạy, không ghi tên người chơi hay đường dẫn. Dò địa chỉ trong `MuClient/unpacked_main.exe`.

`Init()` cũng đặt `_set_invalid_parameter_handler`. Khi một hàm `printf` của `IGC.dll` nhận định dạng sai, `ucrtbase` đóng game ngay với mã `C0000409` và không sinh exception, nên vectored handler không thấy. Handler mới ghi các nơi gọi dạng `module+offset` rồi cho game chạy tiếp.

**Văng khi di chuột vào cờ (2026-12-26, đã sửa):** `CustomText.bmd`, mục `OptionText` ID 18 có `(%d%/10000)`. `%/` là định dạng sai, và `CItemStaticOption::GetOptionText` đưa chuỗi này vào `_snprintf_s`. Đúng 24 cờ quốc gia có `OptionIndex="18"`. Đã đổi thành `(%d/10000)`. `Lang.template` và `lang_mpr_editor.py` chỉ so số tham số nên không bắt được lỗi này.

**Cách thử tooltip không cần server:** ở màn hình đăng nhập, trên luồng cửa sổ (`0x07484300`), tạo vật phẩm bằng `0x00A3A042` + `0x00A3A6FA`, ghi mã vào `+0x10`, độ bền vào `+0x38`, gọi `0x00A3AAD4`, rồi gọi tooltip `0x00CA4B01` với `this` = `0x00CC68B9(0x00CC62DF())`. Kết quả: 4.984 vật phẩm không món nào làm client đóng.

## Con trỏ cửa sổ GFx dài 8 byte (2026-12-26)

**Văng khi dùng Party EXP Scroll, đã sửa.** `MuCrash.log`: `C0000005 at IGC.dll+62B10`, `ebp` chứa một địa chỉ heap. Các hàm lấy cửa sổ của `CGFxFramework` (`0x00698C8E` tooltip, `0x00698D18` nhóm) ghi 8 byte: `+0` cửa sổ, `+4` khối đếm tham chiếu. Mã cũ nhận vào biến 4 byte, nên phần thừa đè `ebp` đã lưu.

- Chỉ loại thưởng 2 (Party EXP Scroll) và 8 (Ferea) của gói `FA:1A` gọi `GetPartyCount`.
- Dùng `CMainGFxFrame` (`MainGFx.h`) cho mọi lần gọi. Hàm hủy trả tham chiếu bằng `0x0069B3C4`, như main làm tại `0x00E1571F`.
- Đã thay ở `ExpToolTip.cpp` (2 chỗ) và `CharacterInfo.cpp` (thanh EXP).
- Thử ở màn hình đăng nhập với cả 28 loại thưởng: bản cũ văng ở loại 2 và 8, bản mới không văng.

### `ItemSellSystem`: nhánh giá mua (2026-12-26)

Hook `0x00CA4EDB` thay 5 byte đầu của phép so `[ebp+14h]`; không có giá riêng thì phải quay về đúng nhánh của main: mua `0x00CA4EE5` (hook + 0xA), bán `0x00CA4FC7`, đã ghi giá `0x00CA5065`. Bản trước quay về `0x00CA4FE5` khi mua. Chi tiết ở `Main_EXE.md`, mục giá trong shop NPC.

### `ModelView`: mô hình xem trước bị tô một màu trong SkinShop (2026-12-26)

**Đã sửa** ở `ModelView.cpp` / `MapFog.cpp`, đối chiếu dump `22.13.0+13`: vẽ `0x1262D9A0`, đặt máy quay `0x1262CE50`.

- **Nguyên nhân:** `CMapFog` bật cờ sương mù của main (`0x0C280045`). Mỗi mesh, main gọi `0x0165B902` / `0x0165B981` / `0x0165BA10`, các hàm này bật lại `GL_FOG` khi cờ còn bật. Mô hình xem trước cách máy quay 10.000, sương mù Elbeland phủ kín từ 3.700 (`CustomMap.xdc`), nên cả mô hình thành một màu `0xB6B29A`, trông như mất texture. Dump tắt cờ này trước khi vẽ (`0x1262DB73`), mã cũ bỏ sót.
- **Trạng thái của main không còn nằm liền nhau.** Bản client đầu có một khối `0x0C138DB0`; từ 1.21.25.0 phải lưu và trả từng đoạn:

| Địa chỉ | Byte | Nội dung |
|---|---|---|
| `0x0C28020C` | 28 | gốc khung nhìn, tâm màn hình, kiểu trộn màu (`0x0C280224`) |
| `0x0C280020` | 24 | phối cảnh, rộng và cao khung nhìn (`0x0C280030/34`) |
| `0x0C2800FA`, `0x0C280104`, `0x0C280044` | 2, 1, 1 | `FB` là alpha test |
| `0x0C280045` | 1 | sương mù |
| `0x0C280046/47` | 2 | texture, kiểm tra độ sâu |
| `0x0C2800D4/D5` | 2 | cull face, ghi độ sâu |
| `0x0C280070` | 48 | ma trận máy quay |
| `0x0209A61C` | 4 | texture gắn gần nhất |

- Sau `glPopAttrib`, `CMapFog::SyncBlendState` (dump `0x125F47B0`) đọc lại kiểu trộn màu.
- Texture của 8 skin đang bán đều có trong client. Đọc được tên texture trong `.bmd` bản 15 bằng LEA-256 ECB, khóa `cc504513c2a6574ed69a4589bf2fbcd939b3b3bd50bdccb68546d1d61654e087`, sau 8 byte đầu.
- **Còn thiếu:** thẻ `Model` của `SkinShop.xml` (skin lấy model ngoài) mới đọc và vẽ được loại Player; phần tạo nhân vật (dump khoảng `0x125F0040`, dùng `0x125F00B0`) chưa chuyển sang. Danh sách hiện tại không dùng thẻ này.
- Chủ server đã xem trong game: hình hiện đúng. Phát hành cho tester lúc 23:25 ngày 2026-12-26 (bản 20261226232515).
