# GameServer_EXE (`IGC.GameServer.exe` / `IGC.GameServer_R.exe`)

Catálogo de endereços de referência S22 e pontos-chave do **GameServer** (`zSources/GameServer/`).

---

## Metadados do Binário

- **Projeto C++:** `zSources/GameServer/GameServer.vcxproj` (`zSources/GameServer.sln`)
- **Versão / Build:** `22.1.1.0` (`GAMESERVER_UPDATE=2201`) — *dados/configs em `MuServer/` atualizados para **Season 22 Part 1-3**, enquanto o projeto C++ permanece na base `22.1.1.0`*
- **Arquitetura / ABI:** `x64`, `/MT`, CallingConvention `FastCall` (`/Gr`), Lua `5.4.8` compilada embutida (`lua54_lib.c`)
- **Referência de dump citada nos fontes:** `IGC.GameServer_R_dump.exe` (S22, endereços `0x140...`)

---

## Funções e Pontos-Chave Documentados nos Fontes

Endereços S22 já referenciados diretamente em `GameServer.h`, `GameServer.cpp`, `GameMain.cpp` e `ProtocolCodes.h`:

| Endereço (VA) | Símbolo / Finalidade | Arquivo C++ | Origem / Status | Observações |
| :--- | :--- | :--- | :--- | :--- |
| `0x1409F32B8` | String `GAMESERVER_VERSION` (`"22.1.1.0"`) | `GameServer.h` | `Confirmado (Código C++)` | Referência da constante de versão |
| `0x1404026F0` | Inicialização única pós-login flags | `GameServer.cpp` | `Confirmado (Código C++)` | Disparo após as três flags de login |
| `0x140402930` | `WndProc` | `GameServer.cpp`, `GameMain.cpp` | `Confirmado (Código C++)` | Comandos de fechamento (5/3/1 min) e menu `32993`; `140402A93..140402AC7`, `140402BD4` |
| `0x140663D50` | `gObjDisconnectWithReconnect` | `GameMain.cpp` | `Confirmado (Código C++)` | Menu `32993` |
| `0x1402A4ED0` | Leitura de `[Logs]` em `GameServer.ini` | `GameMain.cpp` | `Confirmado (Código C++)` | Canais de log, path e `LogFileMaxSizeInMB` |
| `0x1403FDCB0` | Inicialização de `MonsterSpawn` | `GameMain.cpp` | `Confirmado (Código C++)` | Posições iniciais |
| `0x1403FE940` | Socket JoinServer (`FD_READ`/`FD_WRITE`/`FD_CLOSE`) | `GameMain.cpp` | `Confirmado (Código C++)` | Tratamento em `WndProc` |
| `0x1403FEBB0` | Socket DataServer (`FD_READ`/`FD_WRITE`/`FD_CLOSE`) | `GameMain.cpp` | `Confirmado (Código C++)` | Mensagem em `0x140A242E8` |
| `0x140380D80` | `Data\AntiHack.ini [Original]` / check de distância | `GameMain.cpp` | `Confirmado (Código C++)` | Parâmetros de anti-hack |
| `0x14050DF30` | `CMasterLevelSkillTreeSystem::Load` (`LoadValueTable`) | `GameMain.cpp` | `Confirmado (Código C++)` | Tabela de valores de master skill |
| `0x1400C0360` | `CMovePlayers` | `GameMain.cpp` | `Confirmado (Código C++)` | Carrega `Warps\MovePlayers.xml` |
| `0x140547960` / `0x140548EE0` | Ciclo de vida de grupo | `GameMain.cpp` | `Confirmado (Código C++)` | Integração S22 |

### Protocolo C2S (`GameProtocol::ProtocolCore`)

- **Dispatcher principal:** `GameProtocol::ProtocolCore` em `0x1405CA8B0` (`Confirmado (Código C++)`, referência completa de opcodes em `zSources/GameServer/ProtocolCodes.h`).
- **Exemplos de handlers citados em `ProtocolCodes.h`:**
  - `0x37` (`C2S_ITEM_REPAIR`): `CGModifyRequestItem` (`0x1405E20A0`)
  - `0x59` (`C2S_MAGIC_ACTION`): `CGMagicAttackAction` (`0x1405F5170`)
  - `0x72` (`C2S_PET_ITEM_COMMAND`): `CGRequestPetItemCommand` (`0x1406009E0`)
  - `0x81` (`C2S_ITEM_DECOMPOSITION`): `CItemDecomposition` (`0x14061CCC0`)
  - `0x89` sub `01` (`C2S_ENCHANT_MIX_89`): `CEnchantItemMix::CGReqEnchantItemMixButtonClick` (`0x14049FDF0`, `ProtocolCore` `0x1405CBD9D`)
  - `0xC8` (`C2S_FRIEND_STATE`): `FriendStateClientRecv` (`0x1403D9440`)

---

## Notas

- **Tradução de opcodes PC Season 22 Part 1-3 (`1.21.25.0` / `22.13.0+13`) ↔ Part 1-1 (`22.1.1.0`):**
  - Implementada em `zSources/GameServer/ProtocolTranslate.h`/`.cpp` e integrada na fronteira `CIOCP` (`zSources/GameServer/giocp.cpp`):
    - `ProtocolTranslateS22P13Recv(lpHead, lpSub)`: `211` linhas (`81` headcodes + `130` subcodes C2S, `0` conflitos) — aplicada após decifração `C3`/`C4` e em `C1`/`C2` antes de `GSProtocol.ProtocolCore`.
    - `ProtocolTranslateS22P13Send(lpHead, lpSub)`: `304` linhas (`72` headcodes + `232` subcodes S2C, `0` conflitos) — aplicada sobre cópia em `BUFFER` no ramo PC de `CIOCP::DataSend` (após `PacketObfuscationApply` e antes da cifragem `C3`/`C4`), sem mutar o buffer do chamador.
  - Tabelas extraídas por comparação estrutural completa de `unpacked_main.exe` (`1.21.17.0` vs `1.21.25.0`, `188/188` S2C e `1.016/1.016` call-sites C2S) e validadas com `IGC_dump.dll` (`22.13.0+13`).
  - **Auditoria pós-porting (desambiguação por ordem de VA e delta de callee `+0x157CC..+0x157DD`):**
    - S2C: removidas 4 trocas espúrias (`0x02<->0x0C`, `0x2E<->0x44`, inalterados no Part 1-3); corrigidos 5 heads empatados (`0x22->0x83`, `0x4D->0x36`, `0xBD->0xA2`, `0x5A->0x19`, `0xD7->0xA0`); corrigida troca de subcodes `0x71:14/17 -> 0x51:20/12`.
    - C2S: adicionados `0x3F:01 -> 0x31:07` e `0x3F:07 -> 0x31:01` (`C2S_IMPERIAL_GUARDIAN`).
    - C2S secundários (13 validados entre `1.21.17.0` e `1.21.25.0`): adicionados `11` mapeamentos faltantes (`0x10:11 -> 0x83:07`, `0x1B:08 -> 0x97:3B`, `0x1B:09 -> 0x97:34`, `0x30:27 -> 0x02:3B`, `0x30:38 -> 0x02:2A`, `0x3A:08 -> 0xB1:20`, `0x3A:39 -> 0xB1:3E`, `0x3A:3E -> 0xB1:3B`, `0x54:52 -> 0x61:57`, `0x54:73 -> 0x61:02`, `0x54:95 -> 0x61:08`) — fechando `0x3A->0xB1` (`18/18` bijeção fechada) e completando os `18` subcodes mapeados de `0x1B->0x97` (`0x97:0x05` inalterado; `0x00`∈dom / `0x34`∈img porque `0x97:0x00` não existe) — e confirmados inalterados `0x61:07 -> 0x54:07` (`sz=4`) e `0xB1:31 -> 0x3A:31`.
    - Auditoria completa de layouts internos (`1.21.17.0` vs `1.21.25.0`): `731/731` handlers S2C (`188` top-level + `543` sub-handlers nos 45 sistemas multi-subcode), `944/944` sequências `CStreamPacketEngine::Init -> Send` C2S e `63/63` construtores `PacketStruct` (`SetHeadSub`/`memset`) — **0 regressões** de tamanho/layout de struct (`ClientDLL` também confirmado `18/18` contra `IGC_dump.dll` `22.13.0+13`).
- Para futuras análises em `.exe` do GameServer via REA, utilize esta página ou crie subpáginas em `wiki/GameServer/` seguindo [TEMPLATE.md](TEMPLATE.md).

## Chữ ký hàm `Scripts\Skills` (S22 Part 1-3)

- Từ `6a3d26a1f`, hàm nhận mục tiêu ngay sau người dùng skill: `Name(oPlayer, oTarget, InDamage, ...)`. Quy ước nằm ở đầu `Scripts/Skills/Common.lua`; với `Defense`, `oPlayer` là người đỡ và `oTarget` là người đánh.
- C++ phải gọi `g_LuaSkill.Call` với chữ ký bắt đầu bằng `uu` cho các hàm này (`uul>l`, `uuli>l`, `uulii>l`). Gọi thiếu mục tiêu gây lỗi `InDamage` nil, hoặc trả về 0/nil khiến sát thương bằng 0.
- Các hàm không nhận `oTarget`: Burst, Demolish, Dignity, Evasion, Expansion of Wizardry, Fixed Fire, Ignore Defense, Solid Protection, Illusion Avatar.
- Kiểm tra 2026-12-25 bằng Lua 5.4.8 của dự án (API giả lập): 559/559 hàm sát thương trả về giá trị dương; kiểu gọi cũ chỉ được 34.

## Ngọc xếp chồng (2026-12-26)

- `CGUseItemRecv`: 9 ngọc `(20,500)`-`(20,508)` xếp tới 50 viên và X-Shop bán gói x10, x50, nhưng code cũ xóa cả ô sau một lần dùng. Nay trừ một viên bằng `gObjSearchItemMinus`.
- Bless và Soul bị từ chối nay có trả lời `0xFD` để client mở khóa dùng đồ ngay.
- `CEnchantItemMix` ghi log mỗi yêu cầu (`Request MixType`) và mỗi lần từ chối (`Result`: 1 thất bại, 2 thiếu zen, 7 sai nguyên liệu).

## Ngọc và Goblin: chạy thật toàn bộ (2026-12-26)

Dựng một bản GameServer thử (bản sao riêng, không nối DataServer) có nhân vật giả, tạo đồ đúng điều kiện từng công thức `Mix.bmd` rồi gọi hàm xử lý gói tin.

- **Ngọc:** 12 loại (Bless, Soul, Life, `(20,500)`-`(20,508)`) trên 12 kiểu đồ, 180 lượt: mỗi lượt trừ đúng 1 viên, món bị từ chối thì không mất viên nào.
- **Công thức:** 3.260 dòng của client, 2.950 dòng nhận ở mọi món thử. Số còn lại bị từ chối có lý do: đồ Lucky và `[Bound]` ở +1..+15, `18` (chỉ guild giữ thành), `28` (đồ phải có option), `35` (đồ phải có Harmony), `58` và `501` chưa có trong server.
- **Đã sửa:**
  - `4277`-`4280` nâng đồ Dominion (loại 13) bằng đá `(20,417)` / `(20,418)`, cùng luật và tỷ lệ với Imperial.
  - 61 công thức Imperial lên Dominion (`4070`-`4174`): server đòi option +16, client thì không.
  - `76` (Badge of Hardships): nhận 10 Bless, Soul, Life dạng chồng, trước chỉ nhận gói ngọc cũ. `134` (búa Archangel): nhận thêm 1 Jewel of Guardian mà client luôn đòi.
  - `6`, `15`, `16`, `46`, `47`: bỏ sai món thì `ChaosLock` không mở, mọi lần ghép sau đều báo "Already Used Chaos".
- **Chưa thử:** ghép hàng loạt (`MixCount` khác 1), bước tạo vật phẩm của DataServer.

## Lỗi tester báo 2026-12-26 (chiều)

- **Đồ nhóm 16 trở lên không di chuyển được** (cờ, ngọc `(20,500)`-`(20,508)`, Moru, hộp): `BufferItemtoConvert3` (`zzzitem.cpp`) bỏ bit 0 của byte 5, là bit 13 của mã đồ. Main đóng gói bit này tại `0x0082688A`. Log server ghi `Item information does not match. 816 / 2816`. Đã thêm `DBI_GET_TYPE_BIT13`. Thử: 4.974/4.974 món di chuyển được. Thử thêm đúng các món đang bán, kèm level và option (NPC 1.582, X-Shop 337): cả 1.919 món di chuyển được trong túi, kể cả khi mở shop, X-Shop hoặc kho. Bản cũ từ chối 141 món X-Shop và 67 món NPC. Kho vẫn từ chối 167 món `StoreWarehouse="0"` và 30 món có hạn, đúng luật.
- **Cả pack ngọc biến mất trên màn hình tới khi vào lại**: xem `Main_EXE.md`, gói một món. Server phải gửi lại món nguồn bằng `GCInventoryItemOneSend(pos)` trước món đích. Đã sửa cho ngọc tùy chỉnh, đá tinh luyện `(14,43)`/`(14,44)` và `JewelUpgradeSystem`.
- **Devil Square chỉ mở cửa 1 phút**: `DevilSquare_Classic.xml` `ToOpen` 1 -> 5. Giờ bắt đầu không đổi. Blood Castle đã là 5 phút (biểu tượng tắt 30 giây trước khi bắt đầu, log 09:05:01 -> 09:09:31).

## Kiểm tra AG và SD (2026-12-26)

Chạy thật trên server thử, 16 class, chỉ số thấp và rất cao:

- **AG tối đa** = `CalcAbilityGauge` trong `Scripts/Character/CalcCharacter.lua`, đúng cả 32 trường hợp. Client không tự tính, chỉ nhận từ server.
- **SD tối đa** = tổng chỉ số x `ConstA` / 10 + level² / `ConstB` + thủ. Summoner dùng `ConstB` 40, các class khác 30. Đúng cả 32 trường hợp.
- **Hồi AG** mỗi 3 giây: 5 % cho Dark Knight và Gun Crusher, 3 % cho class khác, cộng 2 (khu an toàn 5). SD tự hồi ngoài khu an toàn chỉ khi có option 380 (`ShieldAutoRefillOnSafeZoneOnly = 1`).
- **Skill:** 970 skill của `Skill(kor).txt` trong `Lang.mpr` trùng `SkillList.xml` về mana, AG, level, sát thương, tầm, thời gian chờ. Server có thêm 336, 339, 342. Mọi skill trừ đúng AG và bị từ chối khi thiếu 1 AG.

Đã sửa: `BuffEffect.cpp` cắt mana và AG về `WORD` khi buff đổi; trái cây giảm điểm gửi AG tối đa thiếu `AddBP`; `CalcCharacter` hạ mana và AG hiện có khi mức tối đa giảm (dump chỉ hạ HP và SD).

## Kiểm tra tốc độ đánh và sát thương cuối (2026-12-26)

- **Tốc độ đánh tối đa:** 16 số gốc trong main (`0x006D2560 + class * 7`) trùng `<class>MaxAttackSpeed` của `CalcCharacter.ini`. Tốc độ hiện có do server gửi, client không có công thức từ nhanh nhẹn.
- **Lỗi đã sửa:** `CObjAttack::Attack` chỉ dùng `GetAttackDamageWizard` cho class 0 và 3 (mã 9.5). Skill của Rune Wizard, Gun Crusher, Light Wizard, Lemuria Mage và Alchemist vì vậy ăn theo sát thương vật lý. Dump `1405798F0` dùng danh sách 0 / 3 / 8 / 10 / 11 / 12 / 14, nay là `CObjAttack::IsMagicClass`, dùng chung cho cả hai chỗ.
- **Kết quả đo** (chỉ số 1.000, cùng vũ khí, trung vị mọi skill): Light Wizard x2,3, Alchemist x2,3. Rune Wizard, Gun Crusher và Lemuria Mage tăng ít hơn trong phép đo vì vũ khí thử có Auto Combo cộng khoảng 3.500 mỗi đòn. Các class khác không đổi.
- **Đã thử đúng:** thủ 100 trừ đúng 100; đòn hoàn hảo = tối đa x 1,2; PvP chia 90 % SD, 10 % HP ở cả 16 class; 745 cặp class và skill đều gây sát thương. Chain Lightning (215 / 455) cần số thứ tự mục tiêu 1..3 ở tham số `bCombo`.
- **Auto Combo (option 4 của `ItemOptionSystem_Exc.xml`):** 347 món có tỷ lệ 100 %, client và server giống nhau.

## Đồ khởi đầu trong shop NPC (2026-12-26)

- **Client không có danh sách hàng của shop.** Client chỉ hiện danh sách server gửi (`S2C 0x31`, tối đa 5 tab), nên chỉ sửa `MuServer/Data/Shops/*.xml`.
- **Trước khi sửa:** nhân vật mới có hành trang trống (`DefaultClassType`, cả 16 class). Chỉ Grow Lancer và Crusader mua được bộ giáp đầu tiên. Nhiệm vụ phát giáp sớm nhất ở level 91. Sách skill của Gun Crusher và Illusion Knight không bán ở đâu.
- **Đã thêm** (đồ +0, tab 2 và 3, món cũ giữ nguyên):
  - Hanzo (251): Leather, Bronze, Slayer Red Wing, Illusion Knight Scale, Crusader Leather và vũ khí.
  - Pasi (254): Pad, Mage Pad, Glimmer, gậy, sách phép, orb, 26 sách skill. Gillard (891): 26 sách skill đó.
  - Lala (242): Vine, Silk, Rune Pad, Rune Spink, Mage Pad, vũ khí, thuốc, tên, sách skill của Elf, Rune Wizard, Lemuria Mage.
  - Rhea (416): Violent Wind, Leather Gunner, Alchemist Spirit và vũ khí. Marce (417): sách skill của Summoner, Gun Crusher, Alchemist.
- **Cơ sở:** [trang NPC của Webzen](https://muonline.webzen.com/en/gameinfo/guide/detail/56) ghi Hanzo bán vũ khí và giáp cho knight, Pasi bán đồ cơ bản cho Dark Wizard, Lala bán giáp và thuốc. Webzen không công bố danh sách từng món, nên món cụ thể là lựa chọn của server này.
- **Không bán:** Orb of Impale (12,13) vì skill 47 không có trong `SkillList.xml` và client; Death Scythe Parchment (15,45) vì cần Summoner bậc 3.
- **Thử trên server riêng:** mua được mọi món mới ở 6 shop, 26 sách skill đều học được ở class bậc 1. Shop 241 (cờ) chỉ bán cho chủ guild.

## Shop, NPC, zen và server của event (2026-12-26)

- **Shop đồ +15:** NPC 250 (Lorencia), 246 (Devias), 242 (Noria), 416 (Elbeland) bán đồ +15 và cánh cấp 3 bằng zen. Nay 250 dùng `NPC(250)_Wandering_Merchant.xml` có sẵn trong bộ server (Leather đến Plate, thêm thuốc); ba NPC kia bán bộ giáp và vũ khí cấp giữa.
- **Zen:** chỉ 200 trên 2.396 lần quay của `MainItemDropControl` rơi zen (8,3 %), và số zen là nửa exp gốc, không nhân `StaticExp`. Nay `ZenDropMultipler` = 10 và khóa mới `ZenExtraDropRate` = 4500 (n/10000, không có trong dump): lượt không trúng zen có thêm một lần quay. Tỷ lệ đồ không đổi. Đo 8.000 lượt mỗi quái: rơi 53–54 %, trung bình 150 zen (Spider) đến 24.500 zen (Bloody Orc).
- **Event chạy ở server Market:** `1403EB180` (chỉ Market nhận FD:03), `14060BB20` (Doppelganger), `1403CD7D0` và DataServer `1400098C0` (loại server 3) đều ghi như vậy. Bảng `SetEventTable` cũ lại bật Blood Castle, Devil Square, Chaos Castle, Doppelganger ở server thường, nên mọi yêu cầu vào bị trả lời 2. Đã đổi bảng, và bật Imperial Guardian ở server Instance (`CImperialGuardian::Run` chỉ chạy ở đó).
- **`MapServerInfo.xml`:** map 9, 32, 11–17, 52, 18–23, 53, 45–50, 82–90, 98, 99 của server 0, 13, 14, 15 chuyển tới server 12.
- **NPC cổng event:** Messenger of Archangel 233 (Devias) dùng chung cửa Blood Castle với 719, dump không có. Charon 237 (Noria) và 233 xem trạng thái event của cả nhóm server (`CEventMapPoint::IsEventStateOpen`).
- **Rà NPC:** bấm thử 191 vị trí NPC trên 6 loại server. Không có NPC nào thiếu tên ở client hay chồng lên nhau. Đã bỏ 6 Lumen ở map 114 vì đứng trong tường.
- **Không trả lời, giống bản gốc:** Mirage 385 / 722, Mait 643, Spirit Nixie 748, cây anh đào 451 và 6 vật thể Crywolf 204–209.

## Nhiệm vụ nâng bậc: chạy thử toàn bộ (2026-12-26)

- **Lỗi nặng đã sửa:** `gObjAddMonster` hỏi `CheckMapCanMove` cho cả map riêng (200 trở lên) của server Instance. Map đó không có trong `MapServerInfo.xml` nên luôn bị từ chối (`add monster error (-1)`): khu nhiệm vụ bậc 4 và 5 không có NPC (766, 941) lẫn quái. Labyrinth và Gaion gọi cùng hàm này.
- **Vật phẩm nhiệm vụ:** `DropRate` là n/1000 (`ITEM_QUEST_DROP_PROBABILITY`). Nhiệm vụ 0-3 từ 10 (1 %) lên 50 (5 %). Auto của client không nhặt món nhiệm vụ và món đó mất sau 60 giây, nên khóa mới `ItemToInventory="1"` (`ClassQuest.xml`, không có trong dump) đưa thẳng vào túi đồ (map 235), báo `[Quest] tên món`; túi đầy thì rơi xuống đất như cũ.
- **Dữ liệu:** nhiệm vụ 7 ghi Crusader bậc 2, các class khác bậc 3; đã sửa thành 3.
- **Thử:** 16 class x 15 nhiệm vụ trên server riêng: nhận, đủ món hoặc đủ quái, trả, bậc class và điểm đều đúng. Class thường 14 nhiệm vụ (Dark Knight, Slayer 15), Grow Lancer 12, Magic Gladiator, Dark Lord, Rage Fighter 11. Trên server Siege: Devin 406 (Crywolf), Werewolf 407 đưa vào map 41, Gatekeeper 408 vào map 42. Trên server Instance: nhiệm vụ 7-14 giết quái thật và hoàn thành. Với bản sao nhân vật Testert và DataServer: Scroll of the Emperor vào túi khi đang treo offline, trả nhiệm vụ được 10 điểm.

| Nhiệm vụ | Level | Món / quái | Quái cần giết | Map |
|---|---|---|---|---|
| 0 Scroll of the Emperor (Sebina, Devias) | 150 | Scroll of the Emperor | level 45-60 | Dungeon, Lost Tower, Atlans, Elbeland |
| 1 Four Treasures of Mu (Sebina) | - | món theo class | level 62-76 | Lost Tower, Atlans, Tarkan, Icarus, Aida |
| 2 Hero Status (Marlon) | 220 | Scroll of the Emperor +1 | level 72-108 | Tarkan, Icarus, Aida, Kanturu |
| 3 Dark Stone (Marlon; DK, GL, SLA) | 220 | Broken Sword +1 | level 72-108 | như trên |
| 4 Prove Your Strength (Devin, Crywolf) | 380 | Flame, Horn, Feather (100 %) | Death Beam Knight, Hell Maine, Phoenix of Darkness | Tarkan, Aida, Icarus |
| 5, 6 Balgass (Devin) | 400 | 20 Balram, 20 Death Spirit, 20 Soram; 1 Dark Elf | 409-412 | 41, 42 |
| 7-9 bậc 4 (Cent) | 800 | 763, 767, 770, 771 | khu riêng | 121 |
| 10-14 bậc 5 (Eunice) | 1200 | 937, 938; 300 Jewel of Creation | khu riêng | 121 |

## Treo offline: `/offlevel` (2026-12-26)

- **Luồng:** `/offlevel` hoặc nút F1 (`FA:20` loại 2) → `COfflineLevelling::StartOffLevel` → JoinServer `0x80` → `JGAnsSetOffPlayer` → `gObjUserKill`: client nhận `FA:A7` (không tự kết nối lại, `CReconnectSystem::Disable`), đếm 5 giây rồi thoát. Nhân vật ở lại với `m_bOff`, `m_bOffLevel`.
- **Đã sửa (không có trong dump):**
  - `gObjSecondProc`: đếm xong thì nhân vật offline có `CloseCount` = 0 mãi, nên mọi chỗ kiểm tra `CloseCount >= 0` (Dark Side `SkillDarkSide`, `SkillOversting`, trang bị, shop cá nhân...) đều từ chối. Nay trả về -1.
  - `CIOCP::CloseOffClient`: đóng socket của client đã thoát; `DataSend` bỏ qua nhân vật offline không còn socket. Trước đây mỗi gói đều lỗi `WSASend` và ghi log.
  - `gObjDel` tìm theo biến `i` thay vì `index`, nên mục offline còn lại; `COffLevel::Run` 100 ms sau đóng slot đó lần nữa, kể cả khi người khác vừa vào.
  - Đăng nhập lại khi nhân vật đang offline: JoinServer trả 3 (đã kết nối) và phải đăng nhập lần hai. GameServer nay giữ yêu cầu (`GJPLoginKeep`) và gửi lại một lần khi nhân vật offline cùng server đã rời.
- **Nút F1:** `PluginSettings.ini` `ActivateOfflevelButton` = 1. `ActivateOfftradeButton` = 0 vì `OffTrade.xml` đang `Enable="0"`.
- **Thử với DataServer riêng và bản sao DB:** Testert (Crusader, Lost Tower) 60 giây offline giết 22 quái, exp và zen giữ nguyên sau khi đăng nhập lại (110 ms, lần đầu). 16 class, 243 lượt skill tấn công: 227 trúng; không trúng chủ yếu là skill công thành (45, 46, 57, 73, 74, 275, 44), Nova (cần tụ), Earth-Shake (cần Dark Horse).
- **Giới hạn cấu hình:** `OffLevelling.xml` 24 giờ (VIP 48), 100 zen mỗi giờ, quái và người chơi không đánh được, không dùng trong khu an toàn; `GameServer.ini` 2 nhân vật offline mỗi IP mỗi server, `config.ini` 5 mỗi nhóm. Skill và cách nhặt đồ lấy từ bảng MU Helper (phím Z). `HitMode` có trong chú thích XML nhưng code chưa đọc.

## Đồ excellent và đồ boss (2026-12-26)

**Đã sửa** (số liệu trước khi sửa ở phần dưới):

- **Quái thường:** các dòng `Exc` khác `-1` trong `EachMonsterMapDrop` của 38 map (0-4, 7, 8, 10, 24-29, 31, 33, 34, 36-38, 41, 51, 56, 57, 63, 80, 81, 91, 95, 100, 110, 112, 113, 116-120) được nhân lên để mỗi quái có tổng `Rate` 1.198, tức 0,1 % mỗi lần giết (1.198 / 1.000.000 x 2.000 / 2.396). 229 loại quái. Quái đã cao hơn mức này, và quái vốn không có dòng excellent (level thấp, boss Acheron, Debenter), giữ nguyên. Devil Square, Blood Castle và map cao cấp giữ nguyên.
- **Boss:** Erohim, Dark Elf, Balgass, Medusa `ItemRate` 10000; Medusa thêm một nhóm 15 món excellent và 15 món đồ thần, `Rate` 6000 (sửa cả `Monster_` và `Event_Monster_`); Selupan thêm (14,390) `Rate` 1200; Death King đổi (8,5) thành (5,8).
- **Thử trên server riêng:** 11 loại quái, 200.000 lượt mỗi loại: 0,09-0,12 %. Boss 4.000 lượt: Erohim, Dark Elf, Balgass, Medusa 100 % ra đồ (excellent 23 %, 64 %, 56 %; Medusa 16 % excellent và 16 % đồ thần, 66 % ngọc); Selupan 9 % vé Nix.
- **Khi đếm đồ excellent:** option số 6 trở lên nằm ở `SocketOption[0..2]`, không ở `NewOption` (nhất là giáp KindA 15). Chỉ đếm `NewOption` sẽ thiếu tới một nửa.

**Trước khi sửa:**

- **Client không quyết định tỷ lệ.** `Lang.mpr` `EventmapAndBossSetup.txt` nhóm 1 chỉ ghi loại phần thưởng hiển thị của 9 boss (Lang 6612-6622, 6230, 6641); tên boss suy ra từ vé và phần thưởng: Kundun, Medusa, Nightmare, Selupan, Lord Silvester, Core Magriffy, Lord of Ferea, Nix, God of Darkness. Guide của Webzen không công bố phần trăm.
- **Quái thường, đồ excellent:** 0,01-0,02 % mỗi quái ở gần hết các map tới level 300 (đo 200.000 lượt: Death Knight 0,013 %, Hell Maine 0,012 %, Bloody Orc 0,010 %); Devil Square 0,04-0,17 %, Blood Castle 0,4-1 %, map 122-137 và 142 khoảng 7-8 %, map 138, 140, 141, 143-146 khoảng 0,75 %, map 147 không có.
- **Boss, giết thử 4.000 lần mỗi con:** Gorgon, Ice Queen, Balrog, Hydra, Death King, Zaikan 70-90 % được một món excellent; Kundun 100 % có đồ, 56 % kèm đồ thần, 27 % kèm excellent; Nightmare 50 %, Maya 42 %, Selupan 26 % excellent; God of Darkness 41 % có đồ, gần như đều là excellent.
- **`ItemRate` 1000 (10 %):** Erohim, Dark Elf, Balgass, Medusa: 90 % số lần chỉ được zen. Medusa ra đồ excellent hoặc thần 0,05 %.
- **Sai mã đồ:** `Monster_(55)_Death_King.xml` ghi `Cat="8" Index="5"` (Leather Armor), chú thích là Staff of Destruction (5,8). Đối chiếu mã và chú thích của mọi túi đồ: chỉ có một chỗ này.
- **Selupan:** client ghi có Nixie's spirit fragment (14,390, vé vào khu Nix, `NixiesLake.cpp`). Món đó chỉ nằm trong `Monster_459_Selupan.xml`, còn `ItemBagScript.lua` nạp `Monster_(459)_Selupan.xml`.

## Rơi ngọc và level của MU Helper (2026-12-26)

- **Ngọc:** Chaos, Bless, Soul, Life, Creation rơi từ `Items/Drop/AllMonsterBag.xml`, nhóm `All` (180 trên 2.396 lần quay của `MainItemDropControl`). Mỗi level quái (13 đến 149) có dòng riêng. Bản gốc chỉ cho 0,03–0,17 % mỗi quái ở map thường (1 viên trên 600 đến 3.000 quái); log thật: khoảng 460 quái, 0 viên.
- **Đã nâng:** mỗi level có tổng 0,5 % (khoảng 1 viên trên 200 quái), giữ tỷ lệ giữa các loại ngọc. Tổng `Rate` của 5 ngọc ở mỗi level là khoảng 66.556 (`Rate` / 1.000.000 x 180 / 2.396). Level 91, 103, 116, 136 trước không có ngọc, nay dùng dòng của level liền trước. Quái level 150 trở lên không đổi.
- **Thử trên server riêng:** 9 loại quái, 20.000 lượt mỗi loại: 0,44–0,58 %.
- **MU Helper:** `MuHelper.xml` `MinLevel` 80 thành 60. Chỉ server chặn (`CGReqMuBotUse`, `gObjMuBotPayForUse`); client chỉ đòi level 1, xem `Main_EXE.md`. Thử: level 59 bị từ chối, 60, 79, 80 chạy được.

## Đồ khởi đầu theo class trong shop NPC (2026-12-26)

Thay cho phần đồ và sách skill thêm vào Hanzo, Pasi, Gillard, Lala, Rhea, Marce ở mục "Đồ khởi đầu trong shop NPC"; Gillard đã trả về hàng cũ, Lala giữ thêm thuốc và tên ở tab 2.

- **Dùng NPC gốc của map, không thêm NPC** (bản 16 NPC riêng làm map rối). Mỗi class một tab ở map bắt đầu của class (`DefaultClassType`), giáp và vũ khí trước, sách skill sau. Các tab đầu là hàng gốc của NPC.

| Map | NPC | Tab theo class |
|---|---|---|
| Lorencia | Hanzo (251, 116/141) | 2 Dark Knight, 3 Slayer, 4 Illusion Knight, 5 Crusader |
| Lorencia | Pasi (254, 118/113) | 2 Dark Wizard, 3 Magic Gladiator, 4 Light Wizard |
| Lorencia | Alex (230, 114/120) | 2 Grow Lancer, 3 Dark Lord, 4 Rage Fighter |
| Noria | Lala (242, 173/125) | 3 Fairy Elf, 4 Rune Wizard, 5 Lemuria Mage |
| Elbeland | Rhea (416, 29/236) | 3 Gun Crusher |
| Elbeland | Marce (417, 36/219) | 3 Summoner, 4 Alchemist |

- Hanzo ở Crywolf dùng chung file nên cũng có các tab này.
- **Thử trên server riêng:** mua được mọi món trong 16 tab class và các tab gốc; sách của 16 class đều học được, trừ Scroll of Nova. Talisman Element Change (14,317, hàng gốc của Lala) cần DataServer cấp seri nên chưa thử được.
- **Không bán:** sách có trong Ruud Shop; Orb of Impale (skill 47 không tồn tại); Mysterious Bead.
- **Tên:** client lấy tên trên đầu NPC theo mã NPC nên không đổi được từ server. Tên class hiện trên bản đồ (`Map/MiniMap.xml`, gói `E7:03`) và trong câu nói của NPC (`SpeakTexts`).
- **Map bắt đầu:** `gObjSetCharacter` đưa nhân vật dưới level 6 về Lorencia trừ Elf và Summoner (code 9.5). Nay Rune Wizard, Lemuria Mage về Noria; Gun Crusher, Alchemist về Elbeland, đúng `DefaultClassType`.
- **Scroll of Nova (15,18)** chỉ học được sau nhiệm vụ class số 2 (`GetQuestState(2) == 2`).

## Gremory Case: dòng excellent của đồ mastery (2026-12-26)

- **Lỗi của bản port:** đồ KindA 15 (Blood Angel, Dark Angel...) giữ option excellent số 6 trở lên trong 5 byte socket (`CItemOptionTypeMng::AddExcOption`). `_stGremoryCaseItem` không mang 5 byte này, nên đồ từ túi `BagUseType="2"` vào Gremory Case mất các dòng đó. Đo trên server riêng: 60 % giáp Blood Angel/Dark Angel không còn dòng nào. Bản dump `1404380F0` nhận sẵn 5 byte socket.
- **Đã sửa:** thêm `btItemExcSlot[5]`, `CLuaBag` điền khi món đi qua `MakeBagExcOption` (`1404E1890`), `GDReqAddItemToGremoryCase` ghi vào `SocketOption`. Đo lại: 5.053 giáp mastery, món nào cũng có 1-2 dòng.
- **Ảnh hưởng:** mọi túi gửi đồ vào Gremory Case, gồm cả các hộp thử nghiệm của shop. Đồ đã nhận trước khi sửa không tự có lại dòng.
- **Chưa sửa:** `ImperialGuardian.cpp`, `LastManStanding.cpp`, `ResetSystem.cpp` cũng chỉ chép `m_NewOption`; đồ mastery phát qua ba chỗ này vẫn thiếu dòng nếu có.

## Giới hạn quà event theo máy (2026-12-26, sửa thêm, dump không có)

- `CEventMapPoint::TakeReward` hỏi một lần cho mỗi người khi Devil Square (`CDevilSquareGround::SendScore`) hoặc Blood Castle (`CBloodCastle::GiveReward_Win`, `DropSurvivorReward`) trả quà, trước túi quà và trước `GiveReward` (Mastery Box). Điểm lấy trước khi cộng exp thưởng, vì exp đó có thể đưa người level 399 lên master khi chưa có điểm. Bị từ chối thì điểm về 0, nên cũng không có hộp. Tin nhắn cho người chơi: `English.xml` 891, 892.
- Mã máy ở server Market lấy từ JoinServer lúc chuyển server (`szHWID`, 40 byte). Trong log thật mỗi máy có mã riêng, không trống. Mã trống thì chỉ đếm theo tài khoản.
- Muốn dùng cho event khác: thêm dòng `RewardLimit` và gọi `TakeReward` ở chỗ trả quà của event đó.

## Quà nhân vật mới và vũ khí cày ở shop NPC (2026-12-26)

- **Quà:** `Plugins/StarterInventory.xml` `Enable="1"` (trước là 0). GameServer gắn `Character.SIC` = 1 khi tạo nhân vật, lần vào game đầu tiên phát quà rồi trả về 0. Nhân vật đã tạo trước đó không có quà.

| Quà | Chi tiết |
|---|---|
| Buff 7 ngày | Seal of Ascension (+50 % exp), Scroll of Quickness, Defense, Health, Mana; Wrath cho class vật lý, Wizardry cho class phép, Magic Gladiator có cả hai |
| Pet Panda (13,80) | đeo sẵn, 7 ngày, tính từ lúc vào game lần đầu |
| Cánh cấp 1 theo class (27/12) | đeo sẵn, 7 ngày, +7; bảng bên dưới |
| Vé Lucky 2 (13,140-144) | 5 vé; Magic Gladiator 4 (không có mũ), Rage Fighter 4 (không có găng) |
| Zen | 300.000, để mua giáp, sách và vũ khí đầu tiên |

- **Cánh (2026-12-27):** cánh cấp 1 thường (KindB 23) đòi level 150 + 4 mỗi cấp cộng, nên quà dùng bản "Small" (KindB 22) của Webzen: level 1 ở mọi cấp cộng, trong `item.bmd` của client cũng vậy.

| Class | Cánh | Sát thương / giảm sát thương ở +7 |
|---|---|---|
| Dark Wizard, Rune Wizard, Gun Crusher, Lemuria Mage, Alchemist | Small Wings of Heaven (12,133) | 26 % / 26 % |
| Dark Knight, Magic Gladiator, Slayer | Small Wings of Satan (12,134) | 26 % / 26 % |
| Fairy Elf | Small Wings of Elf (12,132) | 26 % / 26 % |
| Summoner | Small Wing of Curse (12,131) | 26 % / 26 % |
| Light Wizard | Small White Cloak (12,154) | 26 % / 26 % |
| Illusion Knight | Small Iron Cloak (12,172) | 26 % / 26 % |
| Dark Lord | Small Cape of Lord (12,130) | 34 % / 34 % |
| Rage Fighter | Little Warrior's Cloak (12,135) | 34 % / 34 % |
| Grow Lancer | Small Cloak of Limit (12,278) | 34 % / 34 % |
| Crusader | Cloak of Protection (21,0) | 26 % / 26 % |

  - Công thức: `Scripts/Misc/ItemCalc.lua` `Wings_CalcIncAttack`, `Wings_CalcAbsorb` (12 hoặc 20, cộng 2 mỗi cấp).
  - Crusader không có bản Small trong client. Cloak of Protection thật đòi level 178 ở +7: đeo sẵn thì server vẫn tính sát thương (`gObjWingSprite` không xét level), nhưng tháo ra trước level đó thì không mặc lại được.
  - Cánh Small không nhận Luck (`IsLuckOptionKind` không có KindB 22), dù file quà ghi `Luck="1"`; option +12 chỉ có ở 12,130-134. Riêng Cloak of Protection có đủ Luck và option. Đọc từ dữ liệu nhân vật đã lưu.
  - Cánh Small không giao dịch, không bày chợ, không ép ngọc, không sửa được. Có hạn nên không hao độ bền (`user.cpp`, `IsPeriodItem`). Nếu bỏ hạn thì cánh sẽ mòn dần mà không sửa được, nên giữ `Duration`.
  - Thử trên server riêng: 16/16 class nhận đúng cánh, còn nguyên sau khi thoát ra vào lại. 12 phút từ level 1, 16 bot mỗi nhóm: có cánh trung bình level 35, 511 quái; không cánh level 30, 476 quái.
  - Đổi cấp cộng hoặc số ngày: `Level` và `Duration` (giây) của `Item ID="191"` tới `"200"`.
- **Dùng vé:** bấm chuột phải trong túi (`70:00`, `CGReqLuckyItemUse`), không cần NPC David (579, không có trên map nào). Cần trống ô 4x4. Đồ ra đúng class, mặc được từ level 150, cấp +7, +8 hoặc +9 (mỗi cấp một phần ba, chủ server chọn; bản gốc +0 đến +15), Luck và option quay ngẫu nhiên theo `Items/Lucky/LuckyItemInfo_Second.xml`. Vé Lucky 1 giữ bảng gốc. Không để dòng `SuccessRate="0"` ở đầu bảng: `GambleGetLevel` so sánh `<=` nên số quay 0 trúng dòng đó.
- **Không lợi dụng được:** vé không giao dịch, không cất kho, bán NPC được 33 zen; pet có hạn không bán được cho NPC và không bày được ở shop cá nhân.
- **Vũ khí ở tab class** (Luck, option +16, có skill với vũ khí có skill; mua bằng zen):

| Class | +5 | +7 | NPC, tab |
|---|---|---|---|
| Dark Wizard | Legendary Staff | Staff of Destruction | Pasi 2 |
| Dark Knight | Blade | Lighting Sword | Hanzo 2 |
| Fairy Elf | Silver Bow | Saint Crossbow | Lala 3 |
| Magic Gladiator | Legendary Staff, Blade | Lighting Sword; Staff of Destruction ở tab 2 | Pasi 3 |
| Dark Lord | Master Scepter | Lord Scepter | Alex 3 |
| Summoner | Red Wing Stick, Book of Shamut | Ancient Stick, Book of Neil | Marce 3 |
| Rage Fighter | Sacred Glove | Holy Storm Claws | Alex 4 |
| Grow Lancer | Prickle Lance | Alacran Lance | Alex 2 |
| Rune Wizard | Elemental Rune Mace | El Hazard Mace | Lala 4 |
| Slayer | Dacia Short Sword | Cookery Short Sword | Hanzo 3 |
| Gun Crusher | Entropy Gun | Entropy Gun | Rhea 3 |
| Light Wizard | Legendary Staff, Attribute Magic Book | Staff of Resurrection, Shining Feather Magic Book | Pasi 4 |
| Lemuria Mage | Myotis Orb | Blue Moon Orb | Lala 5 |
| Illusion Knight | Silver Blade | Xeno Blade | Hanzo 4 |
| Alchemist | Benito Aitwand, Abyss Elixir | Iolite Wand, Atomic Elixir | Marce 4 |
| Crusader | Floor Hammer | Considered Hammer | Hanzo 5 |

- **Giá:** +5 từ 0,12 đến 1,34 triệu zen, +7 từ 0,84 đến 5,93 triệu. +9 đắt gấp 2-3 lần mà chỉ thêm 6 sát thương, nên để người chơi tự ép.
- **Cách chọn:** cho server thử 174 vũ khí thường ở level 60, 150 và 300 với quái level 40, 72, 105. Ở level 300, vũ khí cao hơn bản +7 chỉ tăng dưới 15 % sát thương với đa số class mà giá 7-22 triệu. Ngoại lệ, chưa bán: Fairy Elf (nỏ, cung bậc 2 mạnh hơn khoảng 50 %), Dark Knight (Knight Blade, 37 %), Summoner (Raven Stick, 30 %). Không bán đồ excellent để giữ giá trị quà event và boss.
- **Bớt chỗ:** bỏ Serpent Staff +0 khỏi tab Dark Wizard vì hết ô (Legendary Staff +5 dùng được từ khoảng level 25).
- **Thử với DataServer riêng và bản sao DB:** tạo thật 16 class, vào game nhận đủ quà, thoát ra vào lại không nhận lần hai, pet và buff còn nguyên, 78 vé đổi ra đúng class, mua được cả 39 món vũ khí. Chưa thử bằng client thật.

## SkinShop: cửa hàng thời trang (2026-12-26)

Plugin Lua của IGC, mở bằng Ctrl+S. Người chơi mua hình dạng quái có hạn hoặc vĩnh viễn, mặc lên và mọi người đều thấy; chỉ đổi hình, không cộng chỉ số.

- **File:** `Plugins/LuaAPI/Windows/SkinShop.lua`, danh sách `Config/SkinShop.xml` (client đọc bản mã hóa `Data/Local/SkinShop.xdc`, hai bản đang giống nhau), chữ ở `CustomText.xml` của client.
- **Server:** `Player.SetShopSkin` ghi `m_iViewSkin`, `gObjIsChangeViewport` gửi nhân vật dưới dạng skin. Nhẫn biến hình được ưu tiên hơn, Chaos Castle không hiện skin.
- **Database `MuS22_MuOnline`:** `IGC_SkinShop_Owned`, `_Active`, `_History` và 3 thủ tục đã cài đúng bản của plugin. (Bảng `IGC_SkinShop` là bản cũ của dự án, không dùng.)
- **Đã sửa:** `CLuaPlugin::DGQueryResult` báo "gói cuối" ở mọi cột, nên script dừng ngay sau cột đầu: vào lại game thì mất skin đang mặc và không mặc lại được. Nay chỉ giá trị cuối cùng của gói cuối mang cờ này. Lỗi này cũng ảnh hưởng `CoinExchange.lua`.
- **Đã thử** với DataServer riêng và bản sao DB: 14 lựa chọn của 8 skin trừ đúng tiền; sai giá, thiếu tiền, đã có vĩnh viễn đều bị từ chối; mặc, tháo, thoát vào lại, hết hạn tự tháo đều đúng.

## Lỗi do bot chơi thử tìm ra (2026-12-27)

Tìm bằng [BotTest](BotTest.md): 24 nhân vật giả chơi trên server thật 100 phút, rồi trên server riêng với database sao chép. Lỗi 1, 2, 4, 5, 6 và 7 lặp lại được trên exe cũ và hết trên exe mới, ở server riêng với database sao chép. Lỗi 6 và 7 tìm ra trong lượt ép đồ ngày 27/12; lỗi mất tiền ở chợ cá nhân nằm ở database, xem [DataServer_EXE](DataServer_EXE.md#chợ-cá-nhân-người-bán-mất-đồ-và-tiền-2026-12-27). Lỗi 1 và 3 có sẵn trong server gốc (thứ tự các bước giống dump); các lỗi khác chưa đối chiếu được với dump.

| Lỗi | Nguyên nhân | Đã sửa |
| :--- | :--- | :--- |
| **1. Kẹt dịch chuyển (M):** mọi lần bấm M đều bị từ chối mã 12 tới khi đăng nhập lại | Client tạo khóa mới mỗi lần gửi (`0x0093A294`). Nếu yêu cầu tới trong 300 ms sau một gói khác (nhặt đồ, chuyển đồ), `PacketCheckTime` trả 0 trước khi server đổi khóa, từ đó hai bên lệch khóa | `CGReqMapMove`: kiểm và đổi khóa trước, rồi mới xét thời gian |
| **2. Trưởng nhóm tự rời party:** không ai mời được nữa (mã 9); vào Chaos Castle mất vé và zen mà vẫn đứng tại chỗ | `m_bPartyMatchingLeader` không được xóa, nên danh sách rỗng của DataServer không gỡ `m_bUsePartyMatching` (`EDSProtocol.cpp DGAnsSendPartyMemberListPartyMatching`) | `CGPartyDelUser` xóa cờ khi trưởng nhóm rời. `CGRequestEnterChaosCastle` từ chối (`EF:09`) trước khi lấy vé nếu còn chờ tìm nhóm |
| **3. Chết rồi bị đuổi khỏi game:** "Walk Speed check FAILED", 1 trong 525 lần hồi sinh | `gObjSetState` ghi tọa độ hồi sinh trước, mốc so tốc độ sau vài bước; `gObjSecondProc` ở luồng khác so đúng lúc đó, thấy đi 64 ô trong 3 giây | `gObjWalkSpeedCheck` bỏ qua khi `DieRegen` hoặc `RegenOk` khác 0 |
| **4. Devil Square, Blood Castle lấy vé mà không vào:** log ghi "Move DevilSquare success", nhân vật vẫn ở chỗ NPC | Từ server thường, `DGAnsEventMapEnter` không xóa `m_IfState` như đường vào trực tiếp. Cửa sổ NPC còn mở thì `gObjMoveGate` từ chối, lúc đó vé đã mất. Client thật tự gửi gói đóng cửa sổ nên thường thoát lỗi, trừ khi gói đó tới sau câu trả lời của server Market | `DGAnsEventMapEnter`: đóng cửa sổ NPC (loại 12) trước khi lấy vé; đang giao dịch hoặc mở shop thì từ chối, giữ vé |
| **5. Blood Castle không qua được cầu:** giết đủ quái mà không bước tiếp được, không ai phá được cổng | `SendCastleBridgeBlockInfo` gửi vùng lối vào (13,15)-(15,23) thay vì cây cầu (13,70)-(15,75). Server tự mở đúng cầu (`ReleaseCastleBridge`), nhưng client chỉ biết theo gói `46`: trong `main.exe` không có tọa độ cầu, và `11_BloodCastle.att` để cầu là "không có nền" (cờ 8) | Gửi đúng tọa độ cầu |

| **6. MG, DL, RF, GL bị tính thiếu một bậc class:** lên bậc 3 mà không dùng được skill bậc 3, không có Master Level, không nhận được nhiệm vụ bậc 4 (`ClassQuest.xml` đòi bậc 3); lên bậc 5 mà không ép được thẻ Ability | `ChangeUP` là số bit của `DbClass & 0x0F`. Bốn class này không có bậc 2 nên bit đi 0 / 2 / 6 / 14 (kiểm ở `gObjSetCharacter`, dump `14065B0F0`), đếm bit ra 0 / 1 / 2 / 3 thay vì 0 / 2 / 3 / 4 | `GetChangeUpLevel` (`user.h`) lấy bit cao nhất, dùng ở `user.cpp`, `QuestInfo.cpp`, `ClassChangeCmd.cpp`. Cờ class trong CharSet và danh sách tìm nhóm lấy thẳng từng bit của `DbClass`, như danh sách nhân vật đã gửi |
| **7. Ép vé event và cánh trừ khác số zen client hiện:** vé Devil Square 500.000 (client 900.000), Scroll of Blood 500.000 (1.000.000), cánh cấp 3 mã 39 và 2008 10.000.000 (15.000.000), cánh `[Bound]` cấp 3 mã 504 1.000.000 (250.000, chỉ 1.000.000 khi ép từ cánh `[Bound]`) | Số cố định của dump khác `mix.bmd` của client `1.21.28.0` | `TicketChaosMix`, `UpperWingMix`, `BoundWingMix` trừ đúng số client hiện |
| **8. Boss Battle Together mở trễ dần:** lịch 20:00, mở 20:00:39 đến 20:01:30 sau chưa đầy hai giờ; server bật liền một ngày sẽ trễ hơn 10 phút | `TickSecond` lấy số giây nguyên nhưng đặt mốc về đúng lúc gọi, nên mỗi lần gọi mất phần lẻ của giây (khoảng 1 %) | Mốc chỉ tiến đúng số giây đã tính. Tới giờ mà không ai vào thì ghi `Start time, nobody entered` |
| **9. Moss báo câu vô lý khi túi đầy:** "You are not allowed to use any item as observer" | `CGReqGetItem` gửi câu 319, mà trong `Langs` câu đó là của khán giả đấu tay đôi | "You need a free 2x4 space in your inventory." |
| **10. Cửa sổ server hiện sai giờ White Wizard:** hiện 2:00, 14:00, 18:00, 22:00 | `CEventManagement::Init` tắt lịch của `WhiteWizardAttack.xml` khi `InvasionManager.xml` đã có giờ cho nó, nhưng `PanelNextOpen` vẫn đọc lịch đó | `PanelNextOpen` bỏ qua lịch đã tắt |
| **11. Loren Deep ghi log thừa:** 5.900 dòng "Event Ended" trong 10 phút và một dòng mỗi giây cả ngày | Dòng log nằm ngoài điều kiện kết thúc | Ghi một lần khi nhóm cuối ra và một lần khi kết thúc |
| **12. Đứng hình khi chuyển sang GameServer khác:** không đi, không mở NPC, không gõ lệnh được cho tới khi thoát game (1 trong khoảng 150 lần chuyển của lượt 27/12) | `GJSetCharacterInfo` bật `m_bMapSvrMoveQuit` khi bắt đầu lưu, còn `m_dwMapSvrQuitTick` chỉ được ghi sau khi lưu xong (JG `0x7A`). `gObjSecondProc` ở luồng hẹn giờ chạy mỗi giây; rơi đúng lúc lưu thì thấy cờ bật với mốc 0, tưởng đã quá 30 giây và xóa nhân vật. Client không nhận được `B1:00`, còn socket thì vẫn mở | Ghi mốc trước, bật cờ sau. Khi hết 30 giây thật thì ghi log và đóng luôn socket. Hai bản thử kéo dài lúc lưu thêm 40 ms, 60 bot chuyển server liên tục: thứ tự cũ mất 25 nhân vật trong 565 lần, thứ tự mới 0 trong 656 |
| **13. Goblin không trả lời khi món mang ra đã mòn hết (độ bền 0):** bấm ép mà không có gì xảy ra | Các hàm ép của dump trả về mà không gửi gói `E8:01` khi độ bền dưới 1 | `CGReqEnchantItemMixButtonClick` báo "This item is worn out, repair it first." và trả mã 7. Không trừ zen, ngọc. Thử trên server riêng: 4/4 lần |
| **14. Skill cường hóa bậc 4 bấm không có gì xảy ra:** cộng điểm cây bậc 4 thành công, skill hiện ra, nhưng dùng thì không trừ mana, không ra sát thương; cả 16 class | `CMagicDamage::CheckStatus` coi mọi skill không thuộc `UseType` 0, 3, 4 là skill chức vụ guild, nên trả FALSE cho `UseType` 8 (60 skill cường hóa) và 13, 14 (skill của vũ khí huyền thoại). Log chỉ ghi `Invalid Status` | Chỉ `UseType` 1 (67-72, skill công thành) cần chức vụ. Sau khi sửa: 16 class, mọi skill cường hóa đều trúng |
| **15. Lemuria Mage đánh Magical Shot (240) không ra sát thương:** đây là skill class này có từ lúc tạo nhân vật | `SkillMagicalShot` (dump `14048C330`) chỉ nhận Rune Wizard, Light Wizard, Alchemist, trong khi dump `14065FFEF` và bảng skill của client đều cho Lemuria Mage | Thêm Lemuria Mage; đo trên server riêng: 1,64 lần đòn thường, 3/3 trúng |
| **16. Nhiệm vụ lên bậc 2 không hiện 10 điểm thưởng:** chỉ thấy sau khi đăng nhập lại | `QuestClear` báo điểm bằng gói `A3` loại 201, mà loại này mang số class nên client không cộng điểm | Báo bằng loại 200 (điểm chỉ số) rồi mới gửi 201 |
| **17. Không trả được nhiệm vụ lên bậc 4 (và bậc 5):** hạ xong Cent, khu nhiệm vụ báo xong, nhưng số quái vẫn 0 nên NPC từ chối | Quái cuối chết thì `CClassQuestZone::MonsterDie` đổi khu về chờ và `DeleteAllQuestMonsters` xóa mọi quái, gồm cả con vừa chết. Tin nhắn 1 của nó (800 ms sau, nơi gọi `AddMonsterKillCount`) không bao giờ tới | Ở khu bậc 4, 5 số quái được tính ngay trong `gObjLifeCheck`, trước `MonsterDie`; tin nhắn 1 bỏ qua hai khu này |
| **18. Không ai làm được nhiệm vụ diệt quái (nhiệm vụ 5 trở đi: lên bậc 3, 4, 5):** hạ quái nhưng số đếm không tăng, NPC không mở lại cửa sổ | DataServer không trả lời gói `14:00` khi nhân vật chưa có dòng trong `IGC_ClassQuest_MonsterKill`. GameServer chờ câu trả lời (`bLoaded`) mới đếm và mới lưu, nên dòng đầu tiên không bao giờ được tạo. Database thật: 58 nhân vật, 0 dòng | `DSExt_ClassQuestMonsterKillLoad` trả bộ đếm trống (-1). `DSExt_PlayTimeEventLoad` (đang tắt) có cùng lỗi, sửa cùng |
| **19. Công Thành báo thất bại cho mọi thao tác:** đăng ký guild, nộp ấn, bỏ cuộc; chủ thành không mua, sửa, nâng cổng và tượng, không đổi thuế, không rút tiền | 17 thủ tục `WZ_CS_*` trả `QueryResult` 0, còn GameServer và client hiểu 0 là thất bại, 1 là xong | `Database/12_Fix_CastleSiege_Results.sql` (chạy được nhiều lần, không đổi dữ liệu): 1 là xong, đăng ký lần hai trả 2, rút quá ngân khố trả 0 |
| **20. Cả GameServer đứng im, tiến trình vẫn còn:** không ai đi, đánh hay đăng nhập được cho tới khi khởi động lại | Khóa chéo. Luồng mạng giữ `CIOCP::criti` khi xử lý gói và khi cho nhân vật thoát (`CloseClient` → `gObjDel`), rồi xin khóa của tính năng. Luồng khác giữ khóa tính năng rồi gửi gói, tức là xin `criti`. Bắt được lúc 13:53:07 trên server riêng: `CDeathExpPotionMng::DGAnsLoad` (người vào) và `GDReqSave` (người ra) | `CNetLock` (`giocp.h`): hàm nào gửi gói khi đang giữ khóa riêng thì lấy `criti` trước. Áp dụng ở 51 hàm: rơi đồ và hộp quà, treo offline, chợ cá nhân, vào cửa event, cổng Kalima, Công Thành, quạ, đấu tay đôi, xổ số, Imperial Guardian... Thêm hàm mới kiểu này thì phải theo cùng thứ tự |
| **21. Không ai vào được Labyrinth of Dimensions:** bấm vào thì không có gì, log ghi `Max Entry Limit` | `EventMapPoint.xml` không có dòng `Type="9"`, nên giới hạn mỗi ngày là 0 (`CGReqEnterLabyrinth` không coi 0 là không giới hạn như các event khác) | Thêm dòng `Type="9" Count="1"` |
| **22. Cánh đời mới không cộng sát thương, không giảm sát thương nhận vào, không chạy option cánh;** cổng Kanturu báo không có cánh | `gObjWingSprite` và `CKanturu::CheckEnterKanturu` dùng danh sách số cánh của Season 9 (25 trong 126 cánh). Cánh bậc 4, cánh của các class từ Season 12 và cánh `[Bound]` không có trong đó, dù `ItemCalc.lua` có công thức cho chúng | Cả hai hỏi `ItemKindA = 6` như chỗ kiểm tra bay (`gObjMoveGateCanFly`, dump `14068D136`); luật cấm bán/đặt cánh khi PK ở `protocol.cpp` cũng vậy |
| **23. Arca Battle không guild nào đăng ký được:** NPC báo đã đủ guild, đội trưởng báo hạng guild không đủ | `IGC_ArcaBattleMarkCntSelect` trả `-1` (đã có 250 guild) cho mọi guild chưa có dấu, nên không guild nào nộp được Sign of Lord và vào nhóm 6 guild. Hai thủ tục đăng ký guild / thành viên trả `1` (không phải chủ guild) khi đã đăng ký rồi; đăng ký thành viên thành công thì người chơi không nhận được câu trả lời | `05_CharacterDB_Procs_S22.sql`, `13_Fix_ArcaBattle_Registration.sql` cho database đang dùng; `DGAnsArcaBattleGuildMemberJoin` gửi `F8:33` mã 0; `GDReqArcaBattleGuildRegInit` xóa đúng tên bảng |
| **24. Đang đánh Imperial Guardian thì bị đưa về Lorencia:** gặp khi dùng kỹ năng lao tới (Charge Slash, Rush ...); log ghi `[ CHECK POSITION ] ... Invalid location causes to force to move` | `gObjCheckXYMapTile` đổi mọi bản đồ từ 200 trở lên thành Lorencia. Imperial Guardian và Labyrinth chạy trên bản đồ riêng số 200-255, nên ô đứng bị tra theo Lorencia và bị coi là tường | Chỉ thay khi số bản đồ thật sự không hợp lệ (`MAX_MAP_RANGE`) |
| **25. Công thành không có cổng và tượng canh:** thành mở toang, chỉ cần đứng hai công tắc rồi lấy vương miện | `WZ_CS_GetCastleTotalInfo` luôn trả `FIRST_CREATE = 0`, nên GameServer không ghi cổng (`277`) và Guardian Statue (`283`) của `CastleSiege.xml` vào `MuCastle_NPC`; bảng này trống cả trên database đang dùng | Trả `1` khi thành chưa có chủ và chưa từng có cổng, tượng nào; nằm chung trong `12_Fix_CastleSiege_Results.sql` |
| **26. Illusion Temple mất tượng, không lấy được thánh vật:** Cursed Statue biến mất giữa trận, người đánh được cộng một mạng | Skill gửi danh sách mục tiêu (`40:01`) đánh trúng tượng `658` (10 HP) làm nó chết như một người chơi; `gObjIsFieldSkillTarget` chỉ chặn ở skill vùng | `gObjAttackQ` từ chối mọi đòn vào tượng `658`-`668` |
| **27. Khung "Erros" đầy dòng đỏ dù không có lỗi:** `WSASend(1261) failed with error 10038`, `Packet encrypt failed, no crypto session`, `[SeasonPass] ... DBInfoLoad flag state is invalid` | Người chơi vừa thoát hoặc đổi server mà gói tin cuối (danh sách party, tin hẹn giờ) còn gửi tới chỗ cũ; nhân vật đứng ở bản đồ của server khác bị chuyển đi trước khi tải Season Pass, nên không có gì để lưu | `CIOCP::DataSend`, `IoSendSecond`, `IoMoreSend` bỏ gói khi socket đã đóng (xét `m_socket`, không xét `Type`: sau `gObjDel` ô nhân vật đã trống); `CSeasonPassMng::GDReqSave` lặng lẽ bỏ qua khi chưa tải; khung lỗi không tính `[SKILL DISTANCE CHECK]` (đòn đánh tới trễ, quái đã đi) và Chaos Castle `Lack of User` (không ai vào) |
| **28. Goblin từ chối món không có độ bền:** 152 công thức mở bộ Blood Angel niêm phong (`Sealed Blood Angel ...`, mã `78` trở đi), ép cánh cấp 3 bằng Condor Feather (`39`), cánh cấp 4 bằng Garuda's Feather (`507`), lõi cánh từ Pure Wing Core Pattern (`616`), nâng lõi cánh từ +0 (`618`) đều báo "This item is worn out, repair it first." Có từ 27/12 12:07 | Do chính bản sửa lỗi 13 (`453ff003d`): món nào có độ bền 0 cũng bị coi là hỏng, kể cả món vốn không có độ bền (`Durability="0"` trong `ItemList.xml`, `ItemGetDurability` trả 0). `Scratched Bloodangel` (`602`-`606`) có độ bền 1 nên không bị | `CGReqEnchantItemMixButtonClick` chỉ xét món có `Durability` hoặc `MagicDurability` trong `ItemList.xml`. Thử lại trên server riêng: ép được hết |
| **29. Tổng exp trong Blood Castle và Devil Square thành số âm:** log ghi `Exp:-1771952297`. Người dưới level 400 mà tổng bị âm sẽ bị coi là không đánh và mất quà | Exp x50 làm tổng vượt 2.147.483.647 của `m_iBloodCastleEXP` / `m_nEventExp` (`int`, dump cũng vậy) | Cộng tới trần rồi dừng, ở `CBloodCastle::AddExperience` và `DevilSquare.cpp` |
| **30. Chợ cá nhân: cửa hàng mở lần đầu không có tên và không ai mua được,** cho tới khi khởi động lại DataServer. Người mua chỉ thấy lần bấm mua không có tác dụng (`7C:05` kết quả 0) | Thủ tục `IGC_PersonalStore_AddStore` chỉ trả `id`; `CPersonalStoreDS::AddStore` đọc thêm `account`, `name`, `store_title` nên giữ một cửa hàng tên rỗng trong bộ nhớ | DataServer tự điền tài khoản và tên nhân vật; `Database/04_CharacterDB_Procs_Core.sql` trả đủ cột cho database cài mới (database đang dùng không cần đổi). Thử lại: 11 cửa hàng mở lần đầu đều hiện, 8/8 lần mua xong |
| **31. Chaos Castle: mọi nhân vật từ class bậc 3 vào lâu đài 7,** lâu đài 2-6 luôn thiếu người; lâu đài 7 thu 850.000 zen | Luật và mức phí của 9.5 (`ChangeUP >= 2` trả 6, `g_iChaosCastle_EnterCost[6]`) | `GetUserLevelToEnter` chỉ theo tổng level, phí lâu đài 7 là 1.000.000. Theo client: `Text(kor).txt` 2448-2454 (level và phí từng lâu đài), 6474 "You will be automatically entered at a level appropriate for your level.", `EventMapLevel.txt` |
| **32. Quà là đồ set cổ (Chaos Castle 2-7, Kundun, Box of Blessing, Gift of Knights) thỉnh thoảng ra Kris +0 không thuộc set nào** | `CSetItemOption::GenRandomItemNum` (dump `140637DF0`) quay nhóm trước, lọc món sau. Nhóm 3 (Spears) của `Items/Ancient/ItemSetType.xml` chỉ có Temple Guard, Imperial và Dominion Lance, đồ Mastery luôn bị lọc khi túi không có `MasterySetItemInclude`, nên trả số 0 = Kris: 1/12 số lần | Chỉ quay trong các nhóm còn món được phép. Đo bằng `Item.MakeRandomSet`: trước 265/2.817 là Kris, sau 0/2.400. Khác dump |
| **33. Bông tai đang đeo mất hẳn sau mỗi lần vào game hoặc đổi GameServer** (28/12: 6 bot, mọi class) | `gObjInventoryInsertItemPos` (hàm đặt đồ lúc nạp nhân vật), `gObjInventoryItemSet`, `gObjInventoryDeleteItem` chỉ coi ô 0-11 và 236 là ô đeo. Ô 237, 238 bị tính là ô túi hàng 28, không có chỗ nên bỏ món đồ; lần lưu sau ghi ô trống vào `Character.Inventory` | Cả ba hàm dùng `IsMoveItemBodySlot` (0-11, 236-238). Thử trên server riêng, 3 nhân vật đeo cả hai bông tai: bản cũ mất cả hai ngay lần vào lại đầu; bản sửa giữ được qua 2 lần vào lại, sang Siege rồi về, tháo ra đeo lại, và có đủ trong database. Cài lên server thật 28/12 14:18 (exe `fda07334`) |

- Lỗi 3 là tranh chấp giữa hai luồng nên không ép lặp lại được; bản sửa dựa trên đọc mã và dòng log `01:21:24` của server Siege.
- Dòng `ERROR : .\MonsterSetBase.cpp 429` (179 lần một đêm ở server Market) chỉ là quái do event tạo ra không có chỗ trong bảng; không ghi nữa.
- Chết vì quái mất khoảng 4 % zen đang mang, 4 % zen trong kho, và có thể rơi một món trong túi; server báo bằng S2C `9A` (kết quả 1, vị trí).

## Giá cố định của một shop NPC (2026-12-28, sửa thêm, dump không có)

`<Shop Price="1">` trong `Data/Shops/*.xml`: mỗi món trừ đúng số zen đó, không theo giá của món đồ. Không có thuộc tính hoặc bằng 0 là như cũ. Đang dùng cho `NPC(545)_Tester_Shop.xml`.

- `CShop::FixedPrice` (`Shop.cpp`), dùng trong `GameProtocol::CGBuyRequestRecv`; thuế shop tính trên giá cố định.
- **Client tự tính giá để hiện** (`main.exe` `0x014919A4`) và không cho mua khi zen đang mang ít hơn giá đó (`0x009500B2`). Riêng giá ngọc client lấy từ gói `FA:A4` của server, nên khi mở shop có giá cố định, server gửi `FA:A4` với giá đó (`CShopMng::SendShopPrices`). Đóng shop (`CGCloseWindow`), mở shop khác hoặc cửa sổ mất vì lý do khác (`gObjSecondProc`, mỗi giây) thì server gửi lại giá thường.
- Đã tính bằng mã của client (giả lập `0x014919A4`) với giá 1: Bless, Soul, Chaos, Life, Creation, Guardian x30 hiện 30 zen thay vì 24-480 triệu; Elemental Rune x5 hiện 5; Loch's Feather và Crest of Monarch hiện 1.
- Món không có trong `FA:A4` vẫn hiện giá cũ dù chỉ bị trừ 1 zen, và người mua phải mang ít nhất số đó: Spirit 9.000.000 và 4.500.000, Condor Feather và Condor Flame 3.000.000, đá Harmony và đá tinh luyện 562.500, vé event 120.000-600.000.
