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
| Số nguyên liệu ghép Errtel rank 4/5 | Client hiện 3, server đòi 6/9 |
| Số bình máu mỗi ô | Server 50, client 3 |
| Talisman of Ascension I (19,190) | Không có trong `ItemList` của server nên X-Shop không bán |
| Quái 2499 Pharaoh | Client không có tên |
| 4 kỹ năng Swell Life | Thời gian hiệu lực khác nhau |
| 8 cổng dịch chuyển | StartY/EndY bị đảo |
| Cây kỹ năng bậc 4 (`4ThTreeData.txt` với `SkillTreeData_4th.xml`) | **Chưa sửa.** 2.529/2.610 ô khớp, 81 ô lệch: Dark Knight 6, Magic Gladiator 1, Rage Fighter 34, Slayer 40. Rage Fighter và Slayer của server có nhánh Poison, client có nhánh Bleeding. `C4thSkillTree::GetTree` không thấy kỹ năng thì từ chối cộng điểm. `1071` Death Stab Enhancement trên server đòi `339` cấp 10, kỹ năng không còn trong cây bậc 3; client chỉ đòi `43` |
| Level tối đa của MU Quest | **Chưa sửa.** 277/484 nhiệm vụ: client 1800, server 1700. Server cho tới level 1800 nên từ 1701 các nhiệm vụ này bị từ chối |
| Tỉ lệ nâng cấp bông tai và thuộc tính cánh (`PentagramMixNeedSource.xml`) | **Chưa sửa.** Nguyên liệu và zen khớp. `EarringLevelUp` cấp 7–14: client 60%, server 80%. `WingOptionLevelUp`: client giảm từ 50% xuống 30%, server từ 90% xuống 6% |
| Tùy chọn Harmony (`HarmonyOptionRenewal.xml`) | `RangeVal2` bằng `RangeVal1`, client có giá trị giữa riêng (ví dụ 6/15/29/30, server 6/6/29/30): chỉ ảnh hưởng phân bố giá trị ngẫu nhiên |
| `formuladata.bmd` | Đã giải mã: đầu file 2 `uint32` (tổng, số nhóm); mỗi nhóm 2 `uint32` XOR riêng (mã, số dòng) rồi các bản ghi 260 byte (`uint32` ID, chuỗi). Lệch: nhóm SkillTree ID 236 (Sword Blow Enhancement 1203), AbilityTree ID 10 (Raining Arrow of Saturation 2044), GuardianItem ID 35/45/55/65/75, CombatPower ID 6 và 4 dòng nhóm Exp |
| `mix.bmd` | Nhỏ hơn bản cũ, chưa giải mã. `questwords.bmd` nhỏ hơn chỉ vì chữ Hàn ngắn hơn: cùng 2.719 ID |
| Database đang chạy | **Đã bổ sung ngày 2026-12-25** (xem bên dưới). Còn lại: `IGC_BattleCore_Set_RewardInfo` tham chiếu bảng `IGC_BattleCoreReward` không tồn tại; `BattleCore` thiếu các procedure xếp hạng, `OptionData.SwitchModeTime/ScreenRefreshTime` và `IGC_CustomQuestData.SavePoints`, chỉ cần khi chạy `1. DataServer_BattleCore` |

### Các bảng luật đã so từng giá trị (2026-12-25)

Khớp hoàn toàn: cây kỹ năng bậc 3 (1.052), tùy chọn phụ bậc 4 (128), `SkillRequire`, Confusion Stone, Artifact, thẻ kỹ năng (Ability Card), Errtel/Pentagram, socket, Legendary (tùy chọn và bộ), Guardian/pet mix, đồ gia hạn, đổi voucher, thưởng Season Pass, Speed Server Plus, 484 MU Quest (trừ level tối đa), 186 Guide Quest, 76 điểm warp, Muun (388), StatSpecialize, mức level Blood Castle, Devil Square, Chaos Castle, Doppelganger, Illusion Temple.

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
