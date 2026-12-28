# Bot chơi thử (`Tools/BotTest`)

Chương trình cho nhiều nhân vật giả vào GameServer đang chạy, dùng đúng giao thức của client `1.21.28.0`. Cách chạy và cách đọc báo cáo: [Tools/BotTest/README.md](../Tools/BotTest/README.md). Trang này ghi các điểm giao thức đã xác nhận bằng cách nói chuyện thật với `IGC.GameServer_R.exe` ngày 2026-12-26 và 2026-12-27.

## Kết nối và đăng nhập

| Bước | Gói (mã nội bộ) | Ghi chú |
| :--- | :--- | :--- |
| 1 | S2C `C1 23 FB` | Server gửi 32 byte ngẫu nhiên |
| 2 | C2S `FB` | HMAC-SHA256 với khóa của `ProtocolParse.cpp` + phiên bản 5 ký tự (`10115`) |
| 3 | S2C `FA:01` | 16 byte mã phiên, dùng để ký HWID |
| 4 | S2C `90:02` | `result`, index (byte 6 và 11), khóa JoinKey 4 byte ở byte 7 |
| 5 | C2S `F3:03` (C3) | 111 byte; tài khoản, mật khẩu, HWID qua khóa `FC CF AB`; chữ ký HWID 4 byte |
| 6 | S2C `90:FE` | 1 = vào được, 2 = không có tài khoản, 3 = tài khoản đang online |

- Gói C2S đi qua bộ lọc XOR rồi tới bảng opcode của `ProtocolTranslate.cpp`; gói C3/C4 có thêm mã hóa phiên và số thứ tự.
- Đổi server theo bản đồ: S2C `26:00` mang cổng và 16 byte xác thực, client nối lại và gửi `F7:01`. Gói này đến cả khi **chọn nhân vật**, nếu nhân vật thoát ở bản đồ thuộc server khác (ví dụ Event Square ở server Market).
- Rớt mạng đúng lúc chuyển server: tài khoản bị khóa đăng nhập (mã 3) trong 60 giây, `Sprotocol.cpp:271`. Server gốc cũng vậy.

## Trong game

- **Đi:** mỗi gói tối đa 15 bước. Một ô thẳng 400 ms, một ô chéo 520 ms (`PathSystem.cpp gObjMoveStep`).
- **Bị đánh trúng khi đang đi:** server dừng nhân vật và gửi lại gói đi (`F7`) mang vị trí thật cho chính người đó (`protocol.cpp GCDamageSend`). Bỏ qua gói này thì vị trí hai bên lệch nhau và mọi đòn đánh bị bỏ (`gObjCalDistance INVALID`).
- **Quái đi:** S2C `FA:5A`, điểm đầu, số điểm và hướng từng bước (4 bit một bước).
- **Khoảng cách đánh thường:** 4 ô, cung, nỏ và súng phép 6 ô.
- **Khóa đánh thường** đổi sau mỗi đòn (`AntiHack.ini EnableAttackSerialization`), bắt đầu từ `AttackKey` trong gói vào bản đồ.
- **Khóa dịch chuyển (M)** đổi sau mỗi lần xin (`KeyGenerater.cpp`), bắt đầu từ S2C `8E:01`. Nhân vật đang chết: server trả mã 0 nhưng không chuyển.
- **Shop:** nói chuyện với NPC chỉ nhận tab 1; tab khác phải xin bằng `C2S_SHOP_OPEN` (C3). Mua được kiểm theo tab xin cuối cùng.
- **Khi shop còn mở, không mặc hay chuyển đồ trong túi được** (`gObjCanItemTouch`).
- **Yêu cầu để mặc đồ** là đúng số trong `ItemList.xml` (không có công thức theo cấp của 9.5), cộng 5 sức mạnh cho mỗi cấp option thêm của vũ khí và giáp (`zzzitem.cpp`, dump `1406B5DE0`).
- **Nhặt đồ** trả lời `FF` khi người khác nhặt trước.
- **Tạo class:** Summoner và các class mới cần tài khoản đã có một nhân vật bất kỳ; Magic Gladiator 220, Dark Lord 250, Rage Fighter và Grow Lancer 200 (`1. DataServer/config.ini CreateMinLevel`).
- **Event Square (map 79)** cho dịch chuyển từ level 1, còn Lorencia, Noria, Elbeland cần level 10. Nhân vật dưới level 10 muốn về phải sang Loren Market (10.000 zen) tìm NPC Julia.
- **Kho của tài khoản chưa từng gửi đồ:** trả lời `A7` mã 2 và tiền `35`, không có danh sách `31`.
- **Uống bình** cách nhau dưới 100 ms bị từ chối bằng `26` với byte 3 là `FD`.
- **Thách đấu:** cần level 30 và 15.000 zen; vào sàn (map 64) rồi đếm 5 giây; gói bắt đầu hiệp `AA:0D` chỉ gửi cho người xem.
- **Blood Castle / Devil Square:** xin vào ở server thường, server Market giữ chỗ rồi chuyển người chơi sang. Cổng Blood Castle mở bằng gói `46` (loại ô 4, thao tác 1 là xóa).

- **Vé Devil Square** gửi vị trí trong túi cộng 12 (`GCReqmoveDevilSquare` trừ 12); vé Blood Castle và Chaos Castle gửi đúng vị trí.
- **Quà event** (hạng Devil Square) vào kho Gremory Case, báo bằng S2C `4F:01`, món đồ ở byte 12.
- **Sau khi chuyển bản đồ** client phải gửi `41`/`MOVE_DATA_LOADING_OK`. Gửi ngay lập tức thì gói này có thể tới trước lúc server ghi `RegenOk = 1` và nhân vật đứng kẹt; bot chờ 400 ms.

## Ép đồ, Moss, chợ cá nhân

- **`GameProtocol::PacketCheckTime`:** server chỉ nhận một gói thao tác đồ (chuyển đồ, ép, tách chồng, nhặt) mỗi 300 ms; gói tới sớm hơn bị trả `D3` mã 255 hoặc bỏ qua.
- **Goblin:** nói chuyện với NPC 238 trả cửa sổ 3 (`m_IfState.type` 7). Công thức nhóm 12, 14–21 của `mix.bmd` đi qua `E8:03` (mở), `E8:01` (ép, nguyên liệu nằm trong túi), `E8:04` (đóng). Các nhóm khác bỏ đồ vào hộp bằng gói chuyển đồ (cờ đích 3, kết quả 3 là được), rồi `C2S 71`; hộp cần chồng đúng số lượng nên phải tách chồng trước (`E8:00`).
- **Trả lời `E8:01`:** 0 thành công, 1 thất bại, 2 thiếu zen, 7 sai nguyên liệu. Mã 1 mà zen không đổi là bị từ chối (nhẫn, dây chuyền, đồ `[Bound]` với ngọc), giống dump.
- **Trả lời `S2C 1C`:** 1 thành công kèm món đồ (ô 0 của hộp), 0 thất bại: server xóa hộp mà không gửi lại danh sách, client tự xóa. Ghép nhiều lần một lượt (`MixCount` 2–32, hỏi chỗ trống bằng `88` trước): đầu tiên mã 16 với một bit cho mỗi lần, sau đó mỗi món một gói mã 1 có vị trí ở byte 19; thuốc gộp thành một chồng.
- **Zen của `mix.bmd`:** byte thấp của `int32 [15]` là loại: `A` giá cố định, `B` nhân với tỷ lệ (vũ khí Chaos, cánh 2.5), `C`, `D` ở công thức 15, 16, 35. Cờ nguyên liệu (`int32 [17]` của mỗi nguyên liệu): 1 hoàn hảo, 2 đồ 380, 4 đồ thần, 8 Harmony, 16 socket, 32 pentagram, 64 bông tai, 128 đồ thường; `[1..6]` là khoảng `Type`, `KindA`, `KindB`.
- **Thẻ Ability** (3001–3009) vào kho thẻ (`71:18`), kết quả ở `71:02`; cần class bậc 5.
- **Hộp quà trong túi** mở bằng `C2S D0:F2` (vị trí `WORD`), đồ vào Gremory Case hoặc túi. Lấy đồ khỏi Gremory Case (`4F:02`) cần một khoảng trống 4x4 trong túi (mã 4).
- **Moss (NPC 492, Elbeland):** trả lời bằng `70:11` (số rương mở), quay bằng `C2S 70:10`, đồ về bằng `70:12`; hai lần quay cách nhau 500 ms.
- **Chợ cá nhân (`7C`):** bày hàng `08`, mở/đóng `0A` (chỉ trong khu an toàn), danh sách `00`, hàng của một shop `02`, chi tiết `04`, mua `05`, hàng của mình `06`/`07`, rút `09` (chỉ khi cửa hàng đã đóng). Đồ mua và tiền bán đều vào Gremory Case; tiền là món `(14,15)` với số zen trong `serial`.
- **Tầm nhìn tối đa 75 đối tượng** (`MAX_VIEWPORT`), tính cả đồ dưới đất và đồ được thêm trước: quá nhiều đồ rơi quanh một chỗ thì không thấy NPC. Bản gốc cũng vậy.
- **Chat nhanh:** hơn 6 dòng, mỗi dòng cách nhau dưới 1 giây, thì server gửi `FA:A5` và ngắt kết nối sau 5 giây (`PChatProc`, `m_ChatFloodCount`). Lệnh như `/zen` cũng tính.
- **Hộp quà `D0:F2`:** mã `FE` là túi thiếu ô trống 4x4, `FD` là đang mang từ 1.900.000.000 zen. Moss cần ô trống 2x4.
- **Quái đang đi khi vào tầm nhìn:** gói `13` có vị trí hiện tại và vị trí đích; phải dùng đích, nếu không mọi đòn đánh ở xa bị bỏ.

## Skill, cây Master, cây bậc 4

Mã trong `Skills.cpp`. Cột `Handlers` của `SkillList.xml` cho biết skill đi bằng gói nào; bot gửi đúng các gói đó.

- **`C1` (`MagicAttack`):** một mục tiêu. **`1B` (`Duration`):** một vị trí và một hướng, rồi **`40` (`BeAttack`)** cho tối đa 5 mục tiêu trong 8 giây. **`50`:** đòn liên hoàn của Rage Fighter. **`59:01`:** báo trước khi lao tới.
- **Góc bắn:** `(atan2(dy, dx) + 90 + 180) / 360 * 255`. Penetration (52), Multi-Shot (235), Shining Bird (241), Wind Glaive (2029) lấy góc từ byte `TargetPos`, không phải `Dir`. Electric Spike (65) lấy `TargetPos` là vị trí: `(8 + dx) | (8 + dy) << 4`.
- **Penetration (52)** không tự trúng: mũi tên chạm ai thì client gửi `40` cho người đó.
- **Nova (40):** gửi `C1` với mục tiêu 58 để tụ lực, sau đó `C1` với mục tiêu thật. Sách chỉ dùng được khi đã xong nhiệm vụ 2.
- **Charge Slash (2028):** tầm 1 ô, client chạy tới sát mục tiêu trước.
- **Cần đồ đúng loại, nếu không chỉ mất mana:** Strong Belief (1502) cần khiên; Spiral Charge (2014) vũ khí hai tay, Crusher Charge (2015) một tay, Elemental Charge (2016) gậy.
- **Thú cưỡi** nằm trong túi, bật và tắt bằng `C2S BF:20` (vị trí, `FE` bật, `FF` tắt); bật rồi mới có skill 76, 49, 62. Con đang bật không bị `/clearbag` xóa và chặn con khác.
- **Đòn loại 5 trong gói sát thương** là chất độc, 3 % máu hiện tại mỗi nhịp; đừng tính vào sát thương skill.
- **Cây Master:** `C2S 41:30` (số skill), trả lời `41:07`. **Cây bậc 4:** `C2S 7E:01` (nhóm, skill, ô), trả lời `7E:01`. ID class trong `SkillTreeData_3rd.xml` là bit (1 Dark Knight, 2 Dark Wizard, 4 Elf, 8 Summoner, 16 Magic Gladiator, 32 Dark Lord, rồi theo thứ tự); trong `SkillTreeData_4th.xml` là số class + 1.
- **Poison Storm, Frozen Slayer, Bloodying Hit (1125-1135, 1196-1201)** chỉ nổ trên quái đang có hiệu ứng 277, 278, 279 của skill cường hóa.

**Kết quả 27/12 trên server riêng** (hình nộm không thủ, mọi chỉ số 3.000): 16 class, 176 lượt skill thường và 60 loại skill cường hóa bậc 4 đều ra sát thương hoặc buff; mana, AG đúng file. Cùng một class, các skill lệch nhau dưới 15 % mỗi hit, trừ skill nhiều hit cố ý yếu hơn. 16 cây Master cộng được hết ô, trừ ô cần skill của vũ khí hoặc thú cưỡi đang không mang. Combo của Dark Knight và Slayer ra đủ.

## Điểm chỉ số của 16 class (2026-12-28)

Bảng bot dùng để cộng điểm (`s_Share` trong `Tools/BotTest/Builds.cpp`), tính từ `Scripts/Character/CalcCharacter.lua` (sát thương, phòng thủ, tốc độ) và `FormulaData.xml` (`Character` 54-71, 200 và `CombatPower` 26-28, 200-202: phần trăm sát thương của skill). Người chơi cũng dùng được bảng này.

| Class | Sức mạnh | Nhanh nhẹn | Thể lực | Năng lượng | Mệnh lệnh | Vì sao |
| :--- | ---: | ---: | ---: | ---: | ---: | :--- |
| Dark Wizard | theo gậy | 20 | 25 | **55** | - | Sát thương phép = năng lượng / 9 tới / 4; tốc độ phép = nhanh nhẹn / 10 |
| Dark Knight | **50** | 25 | 25 | - | - | Sức mạnh / 6 tới / 4; phòng thủ = nhanh nhẹn / 3 |
| Fairy Elf (cung) | 15 | **60** | 25 | - | - | Nhanh nhẹn / 7 tới / 4, sức mạnh chỉ / 14 tới / 8 |
| Magic Gladiator (kiếm) | **55** | 20 | 25 | - | - | Sức mạnh / 6 tới / 4. Đi đường phép thì chia như Dark Wizard |
| Dark Lord | **45** | 10 | 20 | - | 25 | Sức mạnh / 6 + mệnh lệnh / 7; skill cộng thêm mệnh lệnh / 20 % |
| Summoner | theo gậy | 20 | 25 | **55** | - | Năng lượng / 9 tới / 4; sách từ 430 năng lượng |
| Rage Fighter | **45** | 20 | 35 | - | - | Sức mạnh / 7 + thể lực / 15; thể lực cũng tăng % của một nhóm skill |
| Grow Lancer | **45** | 30 | 25 | - | - | Sức mạnh / 8 + nhanh nhẹn / 10; một nửa skill theo sức mạnh, một nửa theo nhanh nhẹn |
| Rune Wizard | theo chùy | 20 | 25 | **55** | - | Phép như Dark Wizard, skill tăng nhanh hơn (năng lượng / 40 %) |
| Slayer | **45** | 30 | 25 | - | - | Sức mạnh / 9 + nhanh nhẹn / 20; kiếm ngắn đòi tới 433 nhanh nhẹn |
| Gun Crusher | theo súng | 20 | 25 | **55** | - | Năng lượng / 8 tới / 4 |
| Light Wizard | theo gậy | 20 | 25 | **55** | - | Năng lượng / 5 tới / 3, cao nhất trong các class phép cùng Lemuria Mage |
| Lemuria Mage | theo cầu phép | 20 | 25 | **55** | - | Năng lượng / 5 tới / 3 |
| Illusion Knight | 30 | **45** | 25 | - | - | Nhanh nhẹn / 9 + sức mạnh / 11; phòng thủ = sức mạnh / 5 + nhanh nhẹn / 10 |
| Alchemist | theo gậy | 30 | 20 | **50** | - | Năng lượng / 4 tới / 3; phòng thủ = nhanh nhẹn / 2 |
| Crusader | **45** | 30 | 25 | - | - | Sức mạnh / 6 tới / 4; phòng thủ = nhanh nhẹn / 2 |

- "Theo gậy": chỉ cộng tới số sức mạnh mà vũ khí và giáp tốt nhất vừa level đòi (Staff of Destruction +7 cần 218), khi phần vượt quá tỷ lệ của class không quá 25 % tổng điểm.
- Mỗi điểm vào chỉ số đang thiếu nhiều nhất so với bảng, nên nhân vật cũ cộng sai sẽ tự cân lại dần. `Chia-Lai-Diem-Bot.sql` trả hết điểm để chia lại ngay. Đã chạy trên database thật 28/12: 36 nhân vật, 36.166 điểm trả lại, tổng điểm mỗi nhân vật không đổi.
- **Skill bậc 3** (`Raining Arrow`, `Sword Blow`, `Death Scythe`, `Chaos Blade`, ...) cần trước 10 điểm ở một skill của cây Master (`Skills/SkillRequire.xml`, `CMagicDamage::IsRequireSkill`); thiếu thì server trả `28 FF`, sách vẫn còn.

## Shop test và Kalima (2026-12-28)

- **Mua ở shop test** trừ đúng 1 zen mọi món (hơn 400 lần mua). Gói `FA:A4` giá 1 tới ngay trước danh sách hàng, gói giá thường tới khi đóng shop.
- **Bán đồ từ hộp `[TEST]` cho NPC được hàng trăm triệu zen**, nên bot (và người chơi) có thể chạm trần 2 tỷ. Trên 1,9 tỷ zen thì server không mở hộp (`D0:F2` mã `FD`). Shop này chỉ để thử, phải gỡ trước khi mở server.
- **Mở rộng túi:** hai Magic Backpack, mỗi cái thêm 32 ô (vị trí 76-107 và 108-139); số đã dùng nằm ở `InvExpansion` của gói vào game. Lấy đồ khỏi Gremory Case và mở hộp cần ô trống 4x4, tính cả trang mở rộng.
- **Dây chuyền, nhẫn** đòi level gốc + 4 mỗi cấp, thêm 20 khi là hoàn hảo hoặc đồ thần (`zzzitem.cpp`, dump `1406B3C8A`); cánh cấp 1 thêm 4 mỗi cấp, cánh cấp 2 thêm 5.
- **Kalima:** thả Lost Map (14,28) +tầng bằng `A2` ở ô không an toàn; đá phép (NPC 152-158) hiện ra cách tối đa vài ô, chỉ đưa chủ và tổ đội của chủ vào (đứng trong 1 ô), tồn tại 3 phút hoặc 5 lượt. Tầng theo level: 40, 131, 181, 231, 281, 331, 350.
- **Đang cưỡi Horn of Dinorant thì không vào Atlans được** ("You cannot enter this area while riding a horn").

## Nhiệm vụ lên bậc

Mã trong `Quests.cpp`; bảng nhiệm vụ ở [GameServer_EXE](GameServer_EXE.md#nhiệm-vụ-nâng-bậc-chạy-thử-toàn-bộ-2026-12-26).

- Trạng thái mọi nhiệm vụ: `C2S 4B`, trả lời `51`, 2 bit mỗi nhiệm vụ (1 đang làm, 2 xong, 0 và 3 chưa nhận). Nhận và trả cùng một gói `C2S 57`; trả lời `F1`: 0 là được, 255 bị từ chối, số khác là câu thoại lý do.
- `Condition Type` là nhóm điều kiện nối với `LinkConditionIndex`, `Index` là nhiệm vụ phải xong trước. `MinLevel` 10000 nghĩa là class đó không làm nhiệm vụ này (Magic Gladiator, Dark Lord, Rage Fighter bắt đầu từ nhiệm vụ 4; Grow Lancer từ 3).
- Số quái đã hạ: `S2C F6:1C` sau mỗi con (mỗi mục 4 byte: quái, số đếm); `A4:00` chỉ gửi khi nói chuyện với NPC.
- Doanh trại Balgass: nói chuyện với Werewolf (407, Crywolf), `C2S D0:07`; Gatekeeper (408), `D0:08`.
- **Bot làm nhiệm vụ 5 và 6 theo nhóm (28/12, `QuestRaid`, `FollowRaid`):** bot cấp 400 gọi tối đa 4 bot từ cấp 360, hẹn ở khu an toàn giữa Crywolf (122,52), rồi cùng đi tới Werewolf (62,239). Đường này có quái cấp 97-134, bot 2.000-2.800 máu chết khoảng một nửa số lần. Werewolf không trả lời khi nói chuyện nên phải gửi `D0:07` ngay. Cổng kéo theo thành viên party trong 10 ô, từ cấp 350; người xin trả 3.000.000 zen.
- Quái giết trong party tính cho mọi thành viên đã nhận nhiệm vụ, trong 25 ô; server giữ số đếm khi chết hoặc thoát. Đi thành nhóm vừa đi vừa đánh: nhiệm vụ 5 mất 5-14 phút và không ai chết trong doanh trại; vào Refuge một mình thì chết sau 10 giây.
- Cấp 400 chưa lên bậc 3 thì không có EXP nữa. EXP master chỉ tính từ quái cấp 95 (`MonsterMinLevelFor3rdClassMLExp`).
- Bậc 4: `C2S B1:08` tới sảnh (map 114), `B1:34` vào khu riêng, `B1:33` bắt đầu. Bậc 5: `B1:22`, `B1:36`, `B1:3A`.
- Phoenix of Darkness ở Icarus: cần cánh, Dinorant hoặc Fenrir.
- Đã chạy tới bậc 5 cho 12 class (MG, SL, SU, IK, CR, RW, DK, GC, GL, LW, LM, AL) và vẫn còn sau khi vào lại; nhiệm vụ 6 (Into the Realm of 'Darkness') lên bậc 3 đã thử với Grow Lancer. DW, ELF, RF, DL chưa đi hết chuỗi: dừng ở nhiệm vụ 11 vì bot chết hoặc sai nhịp, đã sửa trong bot nhưng chưa chạy lại.

## Event cho tổ đội, guild và server Instance

Mã trong `Events.cpp`, chạy bằng `-lab 1 -step 7` trên server riêng (`-skip <file>` chứa số của event cần thử).

| Số | Event | Gói tin chính | Điều cần biết |
| :--- | :--- | :--- | :--- |
| 1 | Doppelganger | `BF:0E` + ô vé | Mirror of Dimensions (14,111) cho cả năm người, ô vé tính từ đầu túi (vị trí - 12). Bản đồ 82-85. Con quái thứ ba vào vòng phép là thua; đường đi của quái ở `DoppelGanger_PositionInfo.xml` |
| 2 | Illusion Temple | `BF:70`, nhận lời `BF:71` | Hai đội năm người. Thánh vật: `BF:6A` (vị trí, loại tượng, bước, 0 lấy / 1 đặt), đứng yên 10 giây rồi gửi bước 1 |
| 4 | Imperial Guardian | `3A:01` | Gaion's Order (14,102). Ba khu, sang khu bằng cổng `1C` (phải mã hóa, nếu không server ngắt kết nối) |
| 5 | Labyrinth of Dimensions | `77:00` | Elena's Letter (14,430), khu hiện tại ở `77:01`, nhiệm vụ ở `77:03` |
| 6 | Kanturu | `D1:00`, `D1:01` | Moonstone Pendant (13,38) và cánh; Gateway Machine (367) ở Kanturu Remain (141,191) |
| 7 | Crywolf | bàn thờ của Elf | Mọi bot cùng tới (121,34)-(121,44) |
| 8 | Raklion | cổng 290 | Từ chỗ dịch chuyển tới hang khoảng 200 ô |
| 9 | Acheron | `F8:4B` | Server Arca, không cùng ngày với Arca Battle |
| 10 | Arca Battle | dấu `F8:43`, hộp ghép mã 55; `F8:30`, `F8:32`, vào `F8:34` hai bước (0 rồi 1) | Guild từ 10 người, phải nộp Sign of Lord (14,21)+3 trước ngày đánh để vào nhóm 6 guild |
| 11 | Công thành | đầu `95`: đăng ký, nộp dấu, trạng thái `95:17` | Hai công tắc 217, 218, vương miện 216 giữ 60 giây |

## Kết quả các lượt chạy

| Lượt | Server | Bot | Lần kiểm đúng / sai |
| :--- | :--- | :--- | :--- |
| 27/12 00:24-02:04 | Server thật, exe 26/12 23:16 | 24, level 1-89 | 10.444 / 298 |
| 27/12 02:19-02:57 | Server riêng, exe đã sửa, database sao chép, 12 bot level 380 chỉ số cao | 24, đủ 16 class | 4.028 / 3 (lúc 02:41) |
| 27/12 02:57-03:35 | Như trên, thêm bản sửa cầu Blood Castle | 24 | 3.999 / 16, đều do bot |
| 27/12 09:14-10:14 | Server thật, exe `59433e29` (đã sửa năm lỗi đầu) | 24, level 1-89 | 10.977 / 7, đều do bot |
| 27/12 09:53-10:26 | Server riêng, `-lab 1`, 40 bot Game Master level 400 | 40 | xem dưới |
| 27/12 10:32-11:32 | Server thật, exe `8ffe7066`, đủ việc mới (Goblin, Moss, chợ, boss) | 24, level 1-89 | 7.595 / 125: 79 lần là một nhân vật đứng hình khi chuyển server (lỗi 12, đã sửa), 38 lần túi đầy ở Moss và hộp quà, 8 lần lẻ (5 do bot chết giữa chừng nên mất thêm 4 % zen, 1 túi đầy, 1 câu chat không nghe thấy, 1 lần ép `2001` server không trả lời chưa rõ vì sao) |
| 27/12 10:40-11:15 | Server riêng, exe mới, lịch boss rút ngắn, 207 công thức còn lại | tới 60 | xem dưới |
| 27/12 11:53-12:54 | Server thật, exe `b4bdbda4`, tỷ lệ mới (exp x50, exc x10) | 24, level 13-101 | 9.502 / 13: 6 lần ép món đã mòn hết (GameServer_EXE lỗi 13), 4 lần đánh quái đứng sát khu an toàn Crywolf, 1 túi đầy, 1 người nghe đang chết, 1 đứng xa 12 ô. 185 lần chuyển server, không mất nhân vật nào |
| 27/12 14:22-16:08 | Hai cụm server riêng, exe `gsout12` tới `gsout15`, tới 96 bot Game Master | từng nhóm 3-20 | event, xem dưới; tìm ra lỗi 21-26 của GameServer_EXE |
| 27/12 15:49-16:10 | Bản sao dữ liệu server thật, exe `dac491fd`, DataServer `5cb97771`, chơi thường | 24, level 14-101 | 5.641 / 1: bot mua sách khi chưa đủ sức mạnh (đã sửa) |
| 27/12 16:31-17:48 | Server thật, exe `dac491fd`, DataServer `5cb97771` (người quản trị tự dừng bot) | 24, level 14-190 | 24.161 / 45, không lần nào là lỗi server: bot tới Charon trước khi cổng mở, party cũ còn trưởng nhóm không chơi nữa nên Chaos Castle từ chối (`EF 09`), zen gần 2 tỷ nên không bán được đồ, túi đầy khi tách chồng, bắn cung khi hết tên, đánh quặng ở mỏ. Bot đã được sửa các chỗ này |
| 27/12 23:28 - 28/12 07:12 | Server thật, exe `10030863`, spot farm mới, bot đeo cánh (người quản trị chạy) | 24, level 21-338 | 53.848 / 267, không lần nào là lỗi server; SQL 0 lỗi, không có `WSASend 10038`. Bot chết 6.202 lần, hạ 3.099 quái: xem "Đêm 27/12" bên dưới |
| 27/12 23:23 | Bản sao dữ liệu thật, bot đã đeo cánh Small +7 (`Tools/BotTest/Them-Canh-Bot.sql`, đã chạy trên server thật cho 36 nhân vật bot) | 24 | 742 / 0 |
| 27/12 20:42-21:49 | Server thật, exe `10030863` (người quản trị chạy) | 24, level 14-290 | 14.032 / 21: 10 lần không tới được Marlon (bot đi tới chỗ đứng cũ, không theo `QuestNPCTeleport.xml`), còn lại là đánh từ khu an toàn, trả giá đúng lúc bị quái giết, người bán nhận một lúc 5 khoản cũ. Bot đã sửa hai chỗ đầu. SQL 0 lỗi, `WSASend 10038` 1 dòng trong 67 phút |
| 27/12 18:11-18:18 | Bản sao dữ liệu server thật, exe `gsout17` (GameServer_EXE lỗi 27) | 24, level 14-190 | 1.710 lần kiểm; 87 lượt thoát, 0 dòng `WSASend` / `Packet encrypt failed` / `DBInfoLoad flag`, SQL 0 lỗi. Sai do bot: Charon chưa mở cổng vì server riêng khởi động đúng 5 phút trước giờ; đánh quái từ khu an toàn Crywolf vì bot đọc bản đồ `34_Crywolf_Occupied.att` (đã sửa, nay đọc `34_Crywolf.att`) |

| 28/12 07:58-08:55 | Ba cụm server riêng, exe `gsout18` tới `gsout20`, database sao chép | tới 68 cùng lúc | Event, tỷ lệ ép, shop test, điểm theo class: xem hai mục dưới |
| 28/12 11:38-14:02 | Server thật, exe `547b0ddb` (người quản trị chạy) | 24, level 109-338 lên 295-382 | 83.901 / 13. Một lỗi server: bông tai mất sau khi vào lại ([GameServer_EXE](GameServer_EXE.md) lỗi 33). 12 lần còn lại không phải lỗi server: cung thủ hết tên giữa bài thử kỹ năng (6), Gun Crusher đánh trượt hoặc quái bị người khác hạ (3), bày bán Dinorant đang cưỡi, đeo sách cùng gậy hai tay, ép +14 món Imperial thuộc set cổ. DataServer 0 lỗi SQL, không server nào văng |
| 28/12 14:29-19:10 | Server thật, exe `fda07334` (người quản trị chạy) | 24, level 295-382 lên 347-400 | 51.032 / 452, chưa thấy lỗi server nào. Bông tai: 2 bot đeo lúc 14:31 vẫn còn ở ô 238 trong database sau 1-3 lần vào lại và các chuyến sang Crywolf (lỗi 33 hết). 312 lần không có EXP vì bot đã level 400 mà chưa chuyển sang master (server báo `You are reached a maximum level`); 14 lần khác là quái nhiều bot cùng đánh hoặc chưa rõ. 76 trên 79 lần kỹ năng 0 hit là bot thử kỹ năng trong phòng chờ Chaos Castle. Chaos Castle từ chối 35 lần: 18 lần hết 4 lượt trong ngày (mã 11), 17 lần không có mã trả lời, trong đó 3 lần còn chờ party (`EF:09`), gần hết còn lại là dùng vé ngoài khu an toàn (server im lặng, `dump 1405FFDE5`), 1 lần chưa rõ (BotELF19, Devias). `/pkclear` 9 lần dùng trong 60 giây sau khi đánh nhau. 3 lần lẻ (Gremory Case, đeo lại Blade +9, mở shop Christine) chưa xác định |
| 28/12 19:29-22:13 | Bản sao dữ liệu server thật, exe `fda07334`, 8 lượt để dạy nhiệm vụ 5, 6 | 24 | Lượt cuối 25 phút: 3.660 / 0. 5 nhân vật xong nhiệm vụ 5; BotRF15 và BotGL16 xong nhiệm vụ 6, từ bậc 1 lên bậc 3, rồi lên master 9 và 29, cộng được cây Master |

**28/12, tỷ lệ ép đo bằng bot (9.655 lần ép các công thức dưới 100 %):** mọi mức đều khớp tỷ lệ đặt trong server, lệch lớn nhất theo nhóm 1,4 độ lệch chuẩn. Lệnh đo: `-lab 1 -step 0 -tries 200`.

| Ép | Tỷ lệ đặt | Số lần | Đo được |
| :--- | ---: | ---: | ---: |
| +1 tới +6 bằng Jewel of Bless | 100 % | 235 (server thật) | 100 % |
| +1 tới +9 bằng Jewel of Soul | 60 % | 1.992 | 59,6 % |
| +10 | 60 % | 821 | 61,9 % |
| +11 | 55 % | 823 | 54,6 % |
| +12 | 50 % | 824 | 51,6 % |
| +13 | 45 % | 819 | 46,2 % |
| +14 | 40 % | 827 | 39,8 % |
| +15 | 30 % | 825 | 29,0 % |
| Cánh cấp 3, 4, 5 từ mảnh Relic | 24 % | 651 | 24,6 % |
| Lõi cánh +0 tới +9 | 90 % xuống 65 % | 219 | khớp từng mức |
| Bông tai | 60-90 % | 1.025 | 75,5 %, chờ đợi 74,9 % |
| Đồ huyền thoại | 60 % và 70 % | 189 | 60,3 %, chờ đợi 65,1 % |
| Đồ Ruud | 40 % và 80 % | 205 | 61,0 %, chờ đợi 63,8 % |

- **Toàn bộ 3.332 dòng công thức chạy lại trên bản sửa lỗi 28:** 3.068 lần ép, 2.857 thành công, 204 hỏng theo tỷ lệ, 7 bị từ chối đúng luật (mã `58` client không có tên, `18` chỉ guild giữ thành, `Dominion Lance` / `Imperial Lance` không nhận ngọc và +10 trở lên, option 380 ở +0). 476 dòng không thử được, 240 là mã `501` của Speed Server.
- Nhẫn và dây chuyền không ép +10 trở lên được (`dump 1404A19C9`), như với Bless và Soul.

**28/12, event trên server riêng, 24 bot chia 7 mức level tổng 300-1.800, 3 vòng mỗi event:**

- **Devil Square, 72 lượt vào:** 36 phần quà ở cả 7 khu, đối chiếu tự động với thiết kế ([Rates_Audit](Rates_Audit_1.21.28.0.md)): 0 sai lệch về class của giáp, số viên ngọc theo khu, số lượt quay theo hạng, Condor Magical Drops, số lượng và loại Mastery Box theo điểm. 13 lượt không có quà vì máy đã đủ số trận trong ngày, 3 lượt vì không đánh trúng quái.
- **Blood Castle, 3 vòng:** các thành 1, 3, 4, 7 thắng; người nộp vũ khí nhận Jewel of Chaos, phần quà đúng số viên theo thành và Mastery Box (thành 4 một hộp, thành 7 hai hộp), người sống sót nhận 1 Jewel of Chaos. Người nộp vũ khí có dưới 100 điểm thì không có quà, như luật `MinPoint`.
- **Chaos Castle:** 23 người vào đúng lâu đài theo tổng level (1 tới 7) và trả đúng phí 25.000 tới 1.000.000 zen của client. Vòng chỉ để 2 lính gác mỗi lâu đài: lâu đài 1, 2, 3, 4, 5, 7 có người thắng, quà rơi đúng túi `Event_ChaosCastle(n)_Reward`: Jewel of Bless hoặc Soul ở lâu đài 1, món set cổ ở 2, 3, 5, 7. Lâu đài 4 ra Kris +0, thành lỗi 32 của [GameServer_EXE](GameServer_EXE.md). Lâu đài 6 còn 1 lính gác nên không có người thắng. Với đủ lính gác thì chưa bot nào thắng.
- **Đồ quyết định sống chết:** chỉ số 30.000 nhưng mặc đồ shop thường thì vòng 1 chết 10/24; mặc hộp `[TEST]` đúng bậc level thì vòng 3 chết 2/24.

**28/12, hai điểm của event lệch với client, đã sửa:** quái Devil Square khu 1-3 ([Rates_Audit](Rates_Audit_1.21.28.0.md), mục "Quái Devil Square theo mốc level") và cách chọn lâu đài của Chaos Castle ([GameServer_EXE](GameServer_EXE.md), lỗi 31).

**28/12, Devil Square sau khi đổi quái, nhân vật bot thường (điểm cộng đúng level, đồ hộp `[TEST]`, chưa có master skill):**

| Khu | Nhân vật | Kết quả |
|---|---|---|
| 1 | level 185-340, 800-2.000 máu | phần lớn chết trong 1-2 phút, hạ 0-9 quái: quái đứng sẵn level 97-98, đánh 530-581, 70 con |
| 2 | tổng level 600, 1.600-3.000 máu | vòng 1: 4 trong 7 người trụ 11-12 phút, hạ 227, 97, 87, 13 quái; vòng 2 dừng sớm |
| 3 | tổng level 900, 2.300-3.700 máu | 6 trong 7 người chết trong 30 giây, quái đánh 805-996 |


**28/12, 24 nhân vật bot đang có trên server thật (bản sao, đã trả điểm):** 23.277 điểm cộng không lỗi. Trong khoảng 7 phút: 242 trận thắng, chết 1 lần (đêm 27/12: 6.202 lần trong 8 giờ); BotGC07 từ level 135 lên 184, BotGC23 từ 109 lên 157. Mười nhân vật này vào Blood Castle 1 lúc 08:59: sau 4 phút còn 8 người sống (dừng thử lúc đó, chưa hết trận).

**Đêm 27/12, vì sao bot chết 6.202 lần:**

- Bot không sửa đồ. Sau khoảng 3 giờ giáp còn độ bền 0; số quái hạ mỗi giờ giảm từ 732 (01 giờ) xuống 147 (06 giờ).
- Bảy class phép (Dark Wizard, Summoner, Rune Wizard, Gun Crusher, Light Wizard, Lemuria Mage, Alchemist) phải cộng Năng lượng; bot cũ chỉ cộng cho nhân vật có Energy Ball, sáu class kia dồn vào Sức mạnh nên không cầm được gậy phép.
- Chọn quái quá sức (gần bằng level nhân vật) và chỉ hạ mức xuống tới 1/3 level sau khi chết.
- Bậc PK 4 trở lên thì mỗi lần chết có 25 % rơi một món **đang mặc**; người thường (bậc 3) có 6 % rơi một món **trong túi** dưới +9 và mất 4 % zen (`PlayerKillSystem.xml`, `gObjPlayerKiller` trong `user.cpp`). Cả đêm: 152 lần rơi đồ trong túi.
- Đánh từ khu an toàn hoặc vào quái đứng trong đó: server bỏ đòn (`gObjCheckAttackArea` trả 5 hoặc 6). Đây là lý do của phần lớn "Skill: 0 hit".
- Vulcanus (63) là vùng của Gens (`GensSystem.xml`, `BattleZoneSettings`): người không có Gens bị từ chối "You cannot warp to Battle Zone". Sáu spot farm ở đó chỉ thành viên Gens dùng được.
- Marlon đứng ở Atlans 1 thì nhân vật trên level 220 không dịch chuyển thẳng tới được (cổng Atlans 1 giới hạn level 50-220).
- **Đã sửa bot (28/12):** tự sửa đồ (`37 FF 01`, trả lời `4B` mang số zen còn lại, từ level 50), mua lại đồ khi thiếu, mua ở cả Elbeland (vũ khí của Summoner, Alchemist, Gun Crusher), cộng điểm theo class, `/pkclear`, không đánh từ khu an toàn, bỏ bẫy và Vulcanus, chọn quái theo `MaxMonster()` (level 100 đánh quái tới 42, 200 tới 66, 300 tới 90) và lùi xa hơn sau mỗi lần chết.
- **Đã sửa bot (28/12, sau 10:00):** không nhắm vào chính mình trong Chaos Castle (ai cũng mặc đồ giống nhau), đứng ở (33,91) giữa hai hố của sàn (`g_btCastleCenterHollowZoneMapXY`) và chỉ đi ra khi quanh mình đã trống, sửa đồ trước khi vào event, cung thủ không đeo khiên vào chỗ của tên.
- **Bot còn làm chưa đúng (28/12):** bài thử kỹ năng không kiểm còn tên hay không; nhân vật level 230-240 (LM, DW, LW) vẫn sang Crywolf đánh Scout level 97, nên chiếm khoảng 100 trong 204 lần chết; ở Devil Square 1 cả 20 lượt vào đều chết trước khi hết giờ, ở Blood Castle 1 là 18 trong 20.
- **Đo trên bản sao dữ liệu sáng 28/12, 24 bot, khoảng 5 phút đầu:** bot cũ hạ 1 quái, chết 54 lần; bot mới cùng `Chia-Lai-Diem-Bot.sql` hạ 151 quái, chết 7 lần, 2.055 lần kiểm đều đúng.
- Ngọc Bless, Soul không dùng cho nhẫn và dây chuyền (`IsNotApplyJewelToItems`), Goblin trả mã 1.

Trong 298 lần sai của lượt đầu, lỗi thật của server là bốn mục ở [GameServer_EXE: Lỗi do bot chơi thử tìm ra](GameServer_EXE.md#lỗi-do-bot-chơi-thử-tìm-ra-2026-12-27); phần còn lại do bot hiểu sai gói tin và đã sửa trong bot. Lượt đó có 736 lần hồi sinh, 63 lần đăng nhập, 90 lần đổi server và một lần bị đuổi khỏi game (lỗi 3).

**Ép đồ, Moss, chợ, boss trên server riêng (27/12, exe `8ffe7066`):**

- **Goblin:** 2.833 trong 3.332 dòng công thức của client ra đúng món, trừ đúng nguyên liệu và zen; 2.392 dòng là đồ Ruud. Tỷ lệ thành công khớp với client (đo ở các mức có từ 12 lần ép trở lên). Đăng nhập lại sau mỗi 25 công thức: 234/234 lần túi đồ trên màn hình giống server.
- **Lượt sau (27/12 10:52-11:03), 207 dòng bot chưa tạo được món chính:** 186 dòng ép đúng, gồm Imperial, Temple Guard, Dominion, đồ Crusader, nâng bậc đồ huyền thoại (`4002`-`4005`, `4277`-`4280`), thêm option 380 (`36`), gỡ Harmony (`35`), +4 đến +15 cho đồ 380. Trước đó bot không làm được vì đọc `Items/ItemSetType.xml` cũ; server dùng `Items/Ancient/ItemSetType.xml`, và bảng này trùng hoàn toàn với `itemsettype.bmd` của client.
- **Công thức client có mà người chơi không gặp được:**
  - `501` (240 dòng): `[Bound]` giáp +11 / +13 / +15 và Bloodangel Conversion Mark (14,417) ra Blood Angel's Soul. Lời hướng dẫn trong client (câu 6687) ghi đây là quà của Speed Server; `SpeedServerPlus.xml` đang tắt và không nơi nào phát Mark này. Server chưa có mã xử lý.
  - `77` với Rune Legendary (7-9,118): món này không có bản thần ở cả client lẫn server.
  - Option 380 ở +0 đến +3 (8 dòng): mã `36` đòi +4 trở lên, chỉ gặp khi ép Soul hỏng làm tụt cấp.
  - `58` Lackluster / Luxurious Box: client không có tên.
- **Chưa thử:** `608`-`614`, `634`, `635` cần 2.500 đến 4.000 tinh thể (Season Pass); `18` chỉ guild giữ thành.
- **Mã `36` khi thành công chỉ gửi danh sách hộp `31` loại 3, không có gói `86`:** đúng với client, `main.exe` `0x0104EDD9` gọi `0x00934352(2)` để kết thúc lượt ép.
- **Ghép 3 lần một lượt:** 13 mã, 46/46 lần đúng (trước đây chưa thử).
- **Moss:** 845/845 lần quay đúng ở cả 11 rương.
- **Chợ cá nhân:** 19/19 lượt trọn vẹn sau khi sửa bảng `IGC_PersonalStore_Log`.
- **Boss:** 45 loại gọi ra và hạ được, loại có túi đồ riêng đều rơi đồ. Bot level 120 tự đi tìm và hạ được Ice Queen.
- **Boss hồi sinh (server riêng, `RegenTime` rút còn 2 phút):** Zaikan bị hạ lúc 11:10:33, 11:13:28, 11:16:28, 11:22:40; Hydra 11:14:02, 11:16:37, 11:19:53; Balrog 11:16:00, 11:19:05, 11:22:00. Bảng giờ của từng boss: [Rates_Audit](Rates_Audit_1.21.28.0.md).
- **Exp mới trên server thật (27/12 11:53):** 479 con quái cho 441 lần lên cấp. Bot level 86-89 chết 780 lần ở Crywolf (quái level 97-118) nên không lên cấp; từ nay bot chết thì tìm quái yếu hơn 6 level, mỗi con hạ được thì lên lại 1.
- **Tỷ lệ rơi mới (khoảng 1.800 quái, server riêng):** 13 món Excellent (0,72 %, đặt 1 %), 2 Jewel of Life, 3 Bless, 2 Soul, 3 Creation.

**Event chạy trọn vẹn trên server riêng, lịch dời lại cho gần:**

- **Devil Square 1:** 10 người vào, người thứ 11 và 12 bị trả mã 5 (đủ chỗ). Đánh 8 phút, bảng kết quả, zen, quà hạng 1 (Jewel of Creation, Jewel of Bless) và hạng 2 (Jewel of Soul) vào Gremory Case, 60 giây sau về Event Square.
- **Blood Castle 1:** 400 quái, mở cầu, phá cổng, 10 quái gác, phá tượng, nhặt Absolute Weapon, trả Archangel khi còn 128 giây. Người trả nhận Jewel of Chaos và Jewel of Creation, mỗi người còn sống một Jewel of Chaos, đều vào Gremory Case.
- **Chaos Castle 1:** 12 người vào, đánh, nhặt Jewel of Bless, rơi khỏi sàn thì bị loại. Hết 10 phút còn 1 người và 24 quái nên không có người thắng; quà của người thắng chưa thử.
- **Doppelganger:** quái nguyên sức thì hai đội level 1200 đều thua (con thứ ba vào vòng phép sau 1-5 phút). Hạ sức quái còn 3 % để thử nhánh thắng: một đội thắng ở phút thứ 10, quái canh rơi rương giữa trận, có rương cuối và 160.000.000 exp mỗi người.
- **Illusion Temple:** hai đội năm người vào, lấy thánh vật ở Cursed Statue, đặt vào tượng, sang hiệp mới, bảng kết quả `BF:04`, về Event Square.
- **Imperial Guardian:** đi hết ba khu ở bản đồ 69, 70 và 71, 28 quái, khoảng 3 tỷ exp, mỗi người một Jewel of Bless và một mảnh Artifact.
- **Labyrinth of Dimensions:** ba bot đi qua 21-25 khu, 17 nhiệm vụ xong (gây sát thương, không dùng bình máu, không dùng bình mana). Nút rời chỉ chạy khi xong nhiệm vụ chính, trước đó ra bằng dịch chuyển.
- **Kanturu:** ba trận Maya, Nightmare, Tower of Refinement, rồi server đưa ra Kanturu Remain.
- **Raklion:** 15 trứng, Selupan qua các dạng và chết sau 21 giây với sáu bot chỉ số 30.000.
- **Crywolf:** nếu không Elf nào nhận bàn thờ ở bước 3 thì thua ngay. Một Elf nhận bàn thờ thì trận mở, tượng cạn máu sau 33 giây vì chỉ có một Elf. Nhánh thắng (hạ Balgass) chưa thử.
- **Acheron:** vào, tháp và quái ra theo giờ, hết giờ được đưa ra. Bot không có Pentagram nên không hạ được quái.
- **Công thành:** đăng ký, nộp dấu, phá bốn tượng canh, hai công tắc và vương miện 60 giây, guild BotDo chiếm thành, đổi thuế Goblin và xem ngân khố. Chưa thử: phá cổng, mua cổng và tượng, thuế khu săn.
- **Chưa thử được:** Tormented Square, Tormented Square Battle và Chaos Castle Survival chỉ chạy trên server BattleCore (DataServer riêng); Illusion Temple League đang tắt.
- **Cánh (đo tay không, server riêng):** cánh nhỏ +12 đến 20 %, cánh 1 khoảng +12 %, cánh 2 +32 %, cánh 3 +39 %, Wings of Conqueror +70 %, đúng `ItemCalc.lua`. Vũ khí Blood Angel cộng thêm 3,5 lần điểm chỉ số vào mọi đòn (tùy chọn combo tự động 100 % trong `ItemOptionSystem_Exc.xml`), nên cầm chúng thì phần của cánh trông nhỏ đi.
- Quái Blood Castle 1 đánh 335-581 mỗi đòn. Bot level 80 và cả level 380 mặc đồ shop, không cánh, không buff đều chết trong khoảng 10 giây đầu; bot thử trọn event được đặt 9.000 thể lực.
