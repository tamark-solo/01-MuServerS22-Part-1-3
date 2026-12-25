# Danh sách tính năng: client 1.21.28.0 so với server

- **Ngày:** 2026-12-25. Lấy client Webzen Hàn `1.21.28.0` (`MuClient/unpacked_main.exe`) làm chuẩn, đối chiếu với `zSources/GameServer/` và cấu hình `MuServer/`.
- **Cách làm:** phân tích tĩnh cộng với đọc log ở `C:\MuServer`. **Chưa thử từng tính năng trong game.** "Có đủ" nghĩa là server có hàm xử lý cho mọi yêu cầu tìm thấy của tính năng đó và gói không thiếu trường; không có nghĩa là kết quả trong game đã đúng.

## Tổng quan

| Hạng mục | Kết quả |
| :--- | :--- |
| Chỗ client tạo gói | 1007 (944 `Init` + 63 `SetHeadSub`), gom thành 437 cặp head/sub |
| Kích thước và vị trí trường của gói `Init` | Không thấy gói nào lệch gây lỗi. Các chỗ máy báo lệch đã đọc lại: phần đệm cuối struct, giá trị little-endian, độ dài thay đổi, hoặc gói do `IGC.dll` dựng lại (`10`/`55`, `37`, `5A:01`) |
| Gói server không xử lý | 22 mã ở mục C (gồm 5 mã server nhận rồi bỏ qua) |
| Log server | 0 dòng báo gói lạ. Các lần chạy ngắn và chỉ có vài nhân vật, nên chưa chứng minh được nhiều |

## A. Có đủ phần xử lý và đang bật

| Nhóm | Tính năng |
| :--- | :--- |
| Cơ bản | Đăng nhập, tạo/xóa/đổi tên/sắp xếp nhân vật, di chuyển, đánh, kỹ năng, đồ, giao dịch, kho, đổi kênh, chuyển bản đồ |
| Xã hội | Tổ đội, tìm tổ đội, guild, tìm guild, liên minh, bạn bè, thư, chặn chat, đấu tay đôi, kết hôn, Gens |
| Nhân vật | Master skill, cây kỹ năng bậc 4, nhiệm vụ class 4 và 5, Guide Quest, MU Quest, Hunting Record, MU Helper và Helper Plus |
| Đồ | Chaos Machine, Harmony mới, socket/seed, pentagram/errtel (kể cả Mastery), lõi cánh, bông tai, Artifact, Ability Card, phân rã đồ, tách/gộp đồ, Muun, Guardian, đào mỏ |
| Cửa hàng | NPC, Ruud, cửa hàng cá nhân mới, Miracle Box, Gremory Case, mua lại đồ đã bán, X-Shop (đã sửa, **chưa mua thử**) |
| Sự kiện | Blood Castle, Devil Square, Chaos Castle và Survival, Illusion Temple Renewal, Doppelganger, Imperial Guardian, Tormented Square và Battle, Labyrinth, Kanturu, Raklion, Crywolf, Castle Siege, Arca Battle, Acheron, Loren Deep, Ferea, Nixies, God of Darkness, Boss Battle, Evolution Monster |
| Mini game | MU Rummy, Jewel Bingo, Bomb Game, Numeric Baseball, Blessing Box |

## B. Có trong server nhưng người chơi không dùng được vì cấu hình

| Tính năng | Lý do | File |
| :--- | :--- | :--- |
| Season Pass | **Đã sửa 2026-12-25:** thêm mùa 44–57 theo đúng 14 mốc ngày trong `MUPassInfo.txt` của client (`Lang.mpr`), từ 2026-12-03 đến 2028-02-03. Client đánh số lại từ 1; server giữ số tăng dần vì `IGC_SeasonPass.pass_id` dùng số này để nhận ra mùa mới, và gói trạng thái chỉ gửi ngày kết thúc | `Data/Events/SeasonPass.xml` |
| Play Time (thưởng thời gian chơi) | `Enable="0"` | `Data/Events/PlayTime.xml` |
| Illusion Temple League | `Enable="0"` | `Data/Events/IllusionTemple_League/IllusionTemple_League.xml` |
| Anniversary Event | `Enable="0"`, lịch hết hạn 2024-01-06 | `Data/Events/AnniversaryEvent.xml` |
| Level Up Compensation | `Enable="0"`, lịch hết hạn 2024 | `Data/Events/LevelUpCompensation.xml` |
| XMas Attack | `Enable="0"` | `Data/Events/XMasAttack.xml` |
| Last Man Standing, Ice Wind Valley, Hide and Seek, Raffle, Daily Reward, Vip Shop, Off Trade, Reset, Custom Quest | `Enable="0"`; tính năng của IGC, không phải của Webzen | `Data/Events/`, `Data/Plugins/`, `Data/OffTrade.xml`, `Data/ResetSystem.xml` |

## C. Client có, server chưa có

| Tính năng | Gói (client → nội bộ) | Nơi gửi | Hiện tượng dự kiến |
| :--- | :--- | :--- | :--- |
| Speed Server Plus: nhận thưởng | `10:02` → `83:22` | `0x009A269E`, `CSpeedServerPlusEIHandler` | Bấm nhận thưởng không có gì. Có file `SpeedServerPlus.xml` (đang tắt) nhưng **không có mã nào trong GameServer đọc nó** |
| Lệnh chỉ huy trên bản đồ Castle Siege | `DF:09` → `43:02` | `0x00CC1729`, `CNewUISiegeWarCommander` | Lệnh của chủ guild không tới thành viên |
| X-Shop: xác nhận trên món trong kho (nhiều khả năng là xóa) | `D2:0A` | `0x00AC19B0` | Bấm xác nhận không có tác dụng |
| X-Shop: yêu cầu phụ khi mở cửa sổ | `D2:13` | `0x00A2E9F3`, `CNewUIInGameShop` | Chưa rõ ảnh hưởng |
| Arca Battle: nút trong cửa sổ chọn loại ghép | `F8:3C` | `0x00935BB8`, `CMixSelEIHandler` | Một lựa chọn trong cửa sổ không phản hồi |
| Labyrinth: một yêu cầu phụ | `77:11` | `0x008F8360` | Server bỏ qua, chưa rõ nút nào |
| Illusion Temple: menu ghép trận | `BF:08` | `0x008A46AA`, `CGFxCursedTempleMatchMenu` | Cửa sổ cũ, server chỉ ghi log |
| MU Helper tổ đội: một yêu cầu trạng thái | `BF:86` | `0x0069AF5E` | Server chỉ ghi log. `BF:87`, `BF:89` được bỏ qua có chủ ý |
| Reset điểm nhân vật | `F2:00` | `0x00C7DE59` | Server nhận và bỏ qua; không gửi hộp thoại nên người chơi không thấy |
| MU Mobile event | `7F:02` | `0x009C4539` | Server nhận và bỏ qua |
| Quà PC Room, White Angel, Harvest | `D0:00`, `D0:03`, `D0:09` | `CPCRoomItemGiveLayout`, `CWhiteAngelEventLayout`, `CHarvestEventLayout` | Sự kiện NPC cũ; server chỉ ghi log |

Gói không xử lý nhưng ít quan trọng:

- `F6:57`, `F6:7C`: client gửi khi vào bản đồ; `F6:83`: vòng lặp chính, dữ liệu nhiệm vụ. Server chỉ ghi log. Cần xem lại nếu nhiệm vụ không cập nhật.
- `81:10` → `B7:10`: đường mở cửa hàng cá nhân cũ (`OpenPersonalShop : SendRequestInventory`).
- `9A:06` → `F3:06`: trả lời có/không của một hộp thoại có mở trang web.
- `E7:02`: đóng bản đồ nhỏ. `CB`, `C5`, `FD:00`: dữ liệu GameGuard, Event Chip và dữ liệu máy khách, server nhận và bỏ qua.

## D. Chạy được nhưng còn lệch dữ liệu

| Chỗ lệch | Chi tiết |
| :--- | :--- |
| Chữ tiếng Hàn trong client | **Đã sửa 2026-12-25:** 17 file `.bmd` và 11 file trong `Lang.mpr` đã chuyển sang tiếng Anh, xem [Client_Text_Tables](Client_Text_Tables_1.21.28.0.md) |
| 14 bộ đồ cổ (ancient) 50–63: Mahes, Bes, Serket, Apis, Khons, Hapy, Horus, Bragi, Alvis, Frigg, Tyr, Surt, Elune, Magni | **Đã sửa 2026-12-25:** client Hàn để trống; đã đưa lại 14 bộ (`itemsetoption.bmd`) và 49 món (`itemsettype.bmd`), khớp 373 bộ và 1.467 món trong `Data/Items/Ancient/` |
| Số nguyên liệu ghép Errtel rank 4/5 | **Đã sửa 2026-12-25:** 3 như client (trước là 6/9) |
| Số bình máu mỗi ô | Server 50, client 3. **Cố ý giữ 50:** `user.cpp` cắt chồng vượt mức khi nạp nhân vật, hạ xuống 3 sẽ làm mất bình đang có |
| Talisman of Ascension I (19,190) | Không có trong `ItemList` của server nên X-Shop không bán |
| Quái 2499 Pharaoh | Client không có tên |
| 4 kỹ năng Swell Life | Thời gian hiệu lực khác nhau |
| 8 cổng dịch chuyển | StartY/EndY bị đảo |
| Cây kỹ năng bậc 4 | **Đã sửa 2026-12-25:** 81 ô của Dark Knight, Magic Gladiator, Rage Fighter và Slayer lấy theo `4ThTreeData.txt`; 2.610/2.610 ô khớp. Ô `1002` (DMG Count +1) mới của `1071`, `1113`, `1159`, `1160`, `2061`, `2071` không có trong dump server, nên **suy luận** là thêm đúng 1 lần đánh |
| Level tối đa của MU Quest | **Đã sửa 2026-12-25:** 277 nhiệm vụ từ 1700 lên 1800 |
| Tỉ lệ nâng cấp bông tai và thuộc tính cánh | **Đã sửa 2026-12-25:** bông tai 60% mọi cấp, cánh từ 50% xuống 30% |
| Tùy chọn Harmony | **Đã sửa 2026-12-25:** 33 giá trị `RangeVal2` theo `JewelOfHarmonyOptionName.txt` |
| `formuladata.bmd` | Đã giải mã: đầu file 2 `uint32` (tổng, số nhóm); mỗi nhóm 2 `uint32` XOR riêng (mã, số dòng) rồi các bản ghi 260 byte (`uint32` ID, chuỗi). **Đã sửa 2026-12-25:** SkillTree 236, AbilityTree 10, GuardianItem 35/45/55/65/75 (client đặt bằng 0). Còn lệch, cố ý giữ: 4 dòng nhóm Exp (khác kiểu tham số trong code server) và CombatPower 6 (client để trống) |
| `mix.bmd` | **Đã giải mã 2026-12-25**, xem "Rà soát lần 2" bên dưới. `questwords.bmd` nhỏ hơn chỉ vì chữ Hàn ngắn hơn: cùng 2.719 ID |
| Database đang chạy | **Đã bổ sung ngày 2026-12-25** (xem bên dưới). Còn lại: `IGC_BattleCore_Set_RewardInfo` tham chiếu bảng `IGC_BattleCoreReward` không tồn tại; `BattleCore` thiếu các procedure xếp hạng, `OptionData.SwitchModeTime/ScreenRefreshTime` và `IGC_CustomQuestData.SavePoints`, chỉ cần khi chạy `1. DataServer_BattleCore` |

### Các bảng luật đã so từng giá trị (2026-12-25)

Khớp hoàn toàn: cây kỹ năng bậc 3 (1.052), tùy chọn phụ bậc 4 (128), `SkillRequire`, Confusion Stone, Artifact, thẻ kỹ năng (Ability Card), Errtel/Pentagram, socket, Legendary (tùy chọn và bộ), Guardian/pet mix, đồ gia hạn, đổi voucher, thưởng Season Pass, Speed Server Plus, 484 MU Quest, 186 Guide Quest, 76 điểm warp, Muun (388), StatSpecialize, mức level Blood Castle, Devil Square, Chaos Castle, Doppelganger, Illusion Temple.

### Rà soát lần 2: vật phẩm, option, set, ghép đồ, sự kiện (2026-12-25)

**Chỗ lệch** (cột Server là giá trị trước khi sửa; so tĩnh giữa file client và file server, chưa thử trong game):

| Mức | Phần | Client 1.21.28.0 | Server | Chỗ sửa |
| :--- | :--- | :--- | :--- | :--- |
| **Đã sửa 2026-12-25** | 5 rương Moss (Miracle Box 0-4) | 10.000.000 zen | 1.000.000 zen | `MiracleBoxShop.xml` |
| **Đã sửa 2026-12-25** | Nâng +1..+9 bằng Jewel of Soul ở cửa sổ ghép (mix 2002-2024) | Đồ thường 60% (85% có Luck), pentagram 60%; excellent/ancient/socket 50% (75%) | Mọi loại 50% (75%) | `ChaosBox.ini` `SoulRate_*`, `SoulAddLuckRate_*` (`EnchantItemMix.cpp`); thả ngọc thẳng lên đồ vẫn theo `UseSoulRate` của `Common.ini` |
| **Đã sửa 2026-12-25** | Tinh chế Gemstone (mix 33) | 50.000 zen | 0 | `HarmonySystem.ini` `JewelOfHarmonyMixReqMoney` |
| **Đã sửa 2026-12-25** | Làm Refining Stone (mix 34) | 150.000 zen | 0 | `HarmonySystem.ini` `RefiningStoneMixReqMoney` |
| **Đã sửa 2026-12-25** | 8 cánh `[Bound]` (12,438)-(12,445) | Không ghi level yêu cầu | Đòi level 400 | `ItemList.xml` |
| **Đã sửa 2026-12-25** | 39 món nhóm 20 (0-38, các lá cờ) | Được giao dịch, bày bán, cất kho | Cấm cả ba | `ItemList.xml` |
| **Đã sửa 2026-12-25** | Giáp Growth: 78 món (7..11, 372..387), `CashItemSetOption.txt` | Mỗi món +5 toàn chỉ số, thêm option set "Growth" | Không có file và không thấy code cộng (`ITEM_KIND_B_GROWTH_ARMOR` chỉ dùng trong một danh sách cho phép) | `GrowthArmor.cpp`, `Items/GrowthArmorSet.xml`: 2 món HP +50, 3 món sức đánh/phép/nguyền +25, 4 món phòng thủ +30, đủ bộ (MG, RF 4 món; còn lại 5) double 10%, exc 15%, crit 15%, sát thương exc/crit +20. Dump server không có code này; phòng thủ qua cùng công thức set (tính một nửa). Chưa hộp nào phát các món này |
| **Đã sửa 2026-12-25** | Bông tai đời 9, option Skill Damage | 33 | 32 | `EarringAttribute.xml` |
| **Đã sửa 2026-12-25** | Khiên Lancer Legendary, option rơi | Số 0 (38,66%), không có số 4 | Số 4 (11,46%), số 0 (27,2%) | `LegendaryItemChangeOption_*.xml`; có thể là lỗi của file client |
| **Đã sửa 2026-12-25** | Miracle Coin Box, Moss Bow Box | Có Bless of Light (Greater) (14,224) | Thiếu món đó; Bow Box có thêm (4,42), (4,43) | `MiracleBoxShop.xml`: thêm (14,224), `Rate=400` là **suy luận** từ rương Moss khác. Giữ (4,42), (4,43) vì client gọi rương là "Bow Box / Magic Gun Box" |
| Thấp | Ghép 5 Lackluster Box / Luxurious Box (mix 58) | Có công thức (tối đa 90% / 80%) | `CHAOS_TYPE` không có mã 58 | **Chưa làm:** client không có tên cho công thức (chữ 3958 trống), không nơi nào ghi vật phẩm nhận được |
| **Đã sửa 2026-12-25** | Hunting Record | 63 map, loại 32 quái | Thêm map 114, loại 40 quái | `HuntingRecord.xml` |
| **Đã sửa 2026-12-25** | Buff 443 (Confusion Stone) `EffectType` | 339 | 399 | `BuffEffectManager.xml` |
| **Đã sửa 2026-12-25** | Nhẫn Panda (13,77), (13,78), Unicorn (13,106), Ring of Block (13,174) | Không có level yêu cầu | 1 / 1 / 28 / 86 | `ItemList.xml` |

**Khớp:** chỉ số, class, kích thước của 4.974 vật phẩm; 203 món Ruud Shop (giá); excellent (21) và cánh (28; option Zen chỉ khác mã phép tính 2/1, cùng giá trị 30); socket (30 option, 30 bonus; client có thêm bonus 30-39 lặp lại giá trị cũ); Harmony đá cũ; option 380 (40 món); muun (78); buff (428/429); 373 set (`itemsetoption.bmd`) và bảng gán set; tỷ lệ option Legendary của vũ khí và khiên thường; bông tai (18 liên kết, 9 cặp); Wing Core; thời hạn đồ cash; Monster Soul; Arca Booty (client dùng gói ngọc, server dùng chồng ngọc).

**`mix.bmd` đã giải mã:** 88 byte đầu là 22 số `uint32` (số công thức mỗi nhóm, tổng 3.330), sau đó mỗi công thức 928 byte, XOR `FC CF AB` tính lại từ đầu mỗi bản ghi. Theo thứ tự `int32`: `[1]` mã ghép, `[3..5]` mã chữ tên, `[16]` zen, `[17]` số phép tính tỷ lệ, `[82]` tỷ lệ tối đa, `[231]` số nguyên liệu. Nguyên liệu bắt đầu ở byte 348, mỗi cái 72 byte: 2 `uint16` mã vật phẩm từ/đến, rồi `int32` `[6..7]` level, `[14..15]` số lượng. 2.608 công thức của `MasteryItemMix*.xml` khớp tỷ lệ, zen, vật phẩm, số lượng; client ghi đúng một level bông tai cho mỗi tỷ lệ, server nhận từ level đó tới 15. Tỷ lệ +10..+15, cánh, Fenrir, potion SD, vé sự kiện, lõi cánh và zen của mức +1..+15 cũng khớp.

**Chưa so được:** giá bán ở NPC, tỷ lệ mở rương và rơi đồ (client không chứa), `pet.bmd`/`petdata.bmd`, `muunexchange.bmd`, mini game, mê cung (mới xem phần đầu).

## E. Database đã bổ sung

| Phần thêm | Vì sao cần | Script |
| :--- | :--- | :--- |
| `MEMB_INFO.ServerCode`, `sno__numb` từ `CHAR(13)` lên `CHAR(18)` | Lệnh tự tạo tài khoản (`AutoCreateAccount`, `Sprotocol.cpp:1042`) ghi cả hai | `Database/09_Upgrade_Existing_MuOnline.sql` |
| Bảng `IGC_ChatServer_MessageLog` | ChatServer ghi và dọn log tin nhắn | `Database/09_Upgrade_Existing_MuOnline.sql` |
| Bảng và procedure `IGC_SkinShop_*`, `IGC_CoinExchange_*` | Hai cửa sổ Lua Skin Shop và Coin Exchange | `MuServer/Data/Plugins/LuaAPI/SQL Scripts/` |
| `mu_s22` được đọc, ghi, chạy procedure trong `BattleCore` | Procedure `IGC_BattleCore_*` của `MuOnline` truy cập database này mỗi lần nhân vật vào game | `Database/10_Grant_BattleCore_Access.sql` |

Đã thử từng lệnh bằng tài khoản `mu_s22` trong một giao dịch rồi hoàn tác. Chưa chạy lại server để xem log.

## Thứ tự đề xuất

1. Thử mua X-Shop trong game, vì phần này vừa sửa.
2. Bổ sung database: **đã làm**, xem mục E.
3. Thêm lịch Season Pass mới: **đã làm**.
4. Dịch các bảng chữ còn tiếng Hàn: **đã làm**. Còn lại: sửa các chỗ lệch ở mục D.
5. Viết phần thiếu ở mục C: lệnh Castle Siege, kho X-Shop, rồi Speed Server Plus.

## Chưa kiểm tra

- Struct server → client: opcode đã khớp 701/701, nhưng nội dung từng gói chưa so. Đây là chỗ dễ còn lỗi hiển thị nhất.
- Kích thước của 63 gói tạo bằng `SetHeadSub` (pentagram, socket, Labyrinth, tổ đội): chỉ kiểm được là có hàm xử lý.
- Tỉ lệ rơi đồ, chỉ số quái và luật sự kiện: client không chứa dữ liệu này nên không so được.

## Địa chỉ dùng để rút gói (`main.exe` 1.21.28.0)

| Hàm | Địa chỉ |
| :--- | :--- |
| `Init(C1/C2, head)` | `0x00AD2DDD` |
| `SetHeadSub` | `0x0069D06E` |
| `AddData(ptr, len, 1)` | `0x00AD2EC9` |
| Chèn byte đệm `Skip(n)` | `0x00AD2F3E` |
| Thêm 1 byte | `0x00698987`, `0x00C9A321` |
| Thêm 2 byte | `0x00700FFA`, `0x0091CCD9` |
| Thêm 4 byte | `0x0072D755`, `0x0072D773`, `0x0097D9B8`, `0x00A12536` |
| Thêm 8 / 16 byte | `0x0085CE45` / `0x0096D430` |
| `Send` | `0x00AD2F97` |

## Nhiệm vụ class và điểm chỉ số (2026-12-25)

`MuClient/Data/Local/quest.bmd` (không có checksum) là bảng nhiệm vụ class của client: 200 dòng x 1000 byte, XOR `FC CF AB` bắt đầu lại ở mỗi dòng.

| Vị trí | Nội dung |
| :--- | :--- |
| 0, 2, 4 | `short` số việc, `short` số điều kiện, `short` NPC |
| 6 (34) | Tên |
| 40, mỗi việc 40 byte | +1 loại (1 vật phẩm, 2 quái), +2 nhóm vật phẩm hoặc quái, +4 chỉ số (cộng 256 cho mỗi cấp vật phẩm), +8 `short` số lượng, +12 điều kiện liên kết, +13 16 byte class (DW, DK, ELF, MG, DL, SU, RF, GL, RW, SLA, GC, LW, LM, IK, AC, CR) |
| 680, mỗi điều kiện 20 byte | +2 nhiệm vụ trước, +4 level nhỏ nhất, +6 level lớn nhất, +12 `int` zen, +16 lời thoại |

So 15 nhiệm vụ với `Data/ClassQuest.xml`: vật phẩm, quái, số lượng, level, zen và nhiệm vụ trước đều khớp. Đã sửa ba ô Rune Wizard mà client không có:

- "The Four Treasures of Mu": hai dòng của Light Wizard và Lemuria Mage cũng đánh dấu Rune Wizard, nên thưởng 10 điểm bị trả 3 lần.
- "Secret of the 'Dark Stone'" (Combo, thưởng 203): client chỉ có Dark Knight.

Từ nhiệm vụ 7, client ghi bậc class 1/2 còn server ghi 3/4: giữ nguyên, vì điều kiện "nhiệm vụ trước" đã buộc đúng thứ tự. Client không chứa số điểm thưởng; các số dưới đây lấy từ `ClassQuest.xml`, `CalcCharacter.ini` và `QuestInfo.cpp`. Câu "5 / 7 điểm mỗi level" có trong `slide(kor).txt` của `Lang.mpr`, bản tiếng Anh.

| Class, level 1 tới 400 | Lên cấp | Nhiệm vụ | Tổng |
| :--- | ---: | ---: | ---: |
| Class thường (5 điểm mỗi level) | 1.995 | 270 | 2.265 |
| Magic Gladiator, Dark Lord, Rage Fighter (7) | 2.793 | 80 | 2.873 |
| Grow Lancer (7) | 2.793 | 70 | 2.863 |

270 = 10 + 10 (bậc 2) + 180 ("Hero Status": 1 điểm cho mỗi level sau 220) + 20 + 20 + 30 (bậc 3). Sau level 400: nhiệm vụ bậc 4 cho 100, bậc 5 cho 200; master level không cho điểm (`MasterLevelUpNormalPoint` = 0).

## Option vũ khí Ruud và bộ sinh số ngẫu nhiên (2026-12-25)

`MasteryItemExtOptionSet.txt` trong `Lang.mpr` (bản Hàn gốc ở commit `e71778d78`, không đổi tới nay) là bảng của `Data/Items/Mastery/MasteryWeaponExcellentOption.xml`: `KindA`, nhóm, chỉ số, 6 mã excellent, bonus (255 = không), tỷ lệ và tỷ lệ Luck trên 1.000.000. Ruud Shop dùng bảng này khi `Exc="-10"` (`DrawMasteryExcOption`).

- Client có 19 món, server 28 món. 10 món chung khớp hoàn toàn, tổng tỷ lệ mỗi món đúng 1.000.000. 18 món chỉ có ở server (khiên, vũ khí class mới); 9 món Holyangel chỉ có ở client, Ruud Shop không bán.
- Vũ khí Bloodangel, theo bảng của client: 2 dòng 80%, 3 dòng 20%; bonus không có 28%, mỗi mức 1-3 24%; Luck 50%.
- `main.exe` 1.21.28.0 không có chuỗi nào trỏ tới file này, nên bảng chỉ là dữ liệu đi kèm, không chứng minh tỷ lệ Webzen đang dùng. Webzen không công bố tỷ lệ Ruud Shop.
- Để so sánh, Mysterious Stone cho vũ khí (`MasteryItemChangeOption_Regular.xml`): 3 dòng 0,15%, Luck 4,5%, bonus 30%.
- **2026-12-26, người dùng chọn khác client:** bonus 36% (mỗi mức 12%), không bonus 64%, cho cả 28 món vũ khí và khiên. Tỷ lệ từng bộ excellent, Luck và Skill giữ nguyên. Trước đó khiên có bonus 88% và vài bộ ghi lặp một mức.

**Lỗi đã sửa:** `GetLargeRand` khởi tạo bằng hằng số `0x1105` nên lặp lại dãy số sau mỗi lần mở server; `rand()` của CRT giữ trạng thái riêng cho từng luồng, mà chỉ luồng chính gọi `srand`. Giờ cả hai dùng một `mt19937` riêng cho mỗi luồng, khởi tạo từ `std::random_device` (`LargeRand.cpp`; `stdafx.h` chuyển mọi `rand()` sang `ServerRand()`). Không đổi tỷ lệ nào.
