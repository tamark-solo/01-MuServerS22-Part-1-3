# Báo cáo triển khai: server theo client 1.21.28.0

- **Ngày:** 2026-12-25
- **Mục tiêu:** lấy client Webzen Hàn `1.21.28.0` làm chuẩn, chỉnh server cho khớp.
- **Nhánh:** `_adv`, 28 commit sau `main`, chưa tính commit của báo cáo này. `main` chưa đổi.
- **Bản đang cài ở `C:\MuServer`:** 953/953 file dữ liệu và 10/10 file chạy khớp với mã nguồn.

## Tóm tắt

Opcode, vật phẩm, kỹ năng, luật ghép đồ và các bảng option đã được so với client; chỗ lệch tìm thấy phần lớn đã sửa. **Bản GameServer mới nhất chưa được mở chạy và phần lớn thay đổi chưa được thử trong game.** Việc cần làm trước tiên là test theo danh sách bên dưới, rồi mới gộp vào `main`.

## Đã làm

| Phần | Nội dung | Tình trạng |
| :--- | :--- | :--- |
| Giao thức | So opcode hai chiều với client, thêm các dòng dịch còn thiếu; 5 gói client bình thường không còn làm rớt kết nối | Chưa có báo cáo test riêng |
| Kỹ năng, mana | Truyền đủ tham số cho script kỹ năng Part 1-3 (sát thương); sửa mã model trong `IGC.dll` để kỹ năng trừ mana | Người dùng xác nhận mana đã hoạt động |
| Vật phẩm client | Đưa lại 271 vật phẩm client Hàn bỏ mất và 14 bộ đồ cổ 50–63 | Chưa thử |
| X-Shop | Danh sách bán lấy theo client, đọc đúng gói mua/tặng; điểm thưởng chỉ cộng sau khi mua thành công | Chưa mua thử |
| Chữ tiếng Hàn | 17 file `.bmd` và 11 file trong `Lang.mpr` sang tiếng Anh | Chưa thử |
| Database | Bổ sung cột, bảng và quyền còn thiếu trên database đang chạy; tạo tài khoản tự động vẫn bật | Đã chạy, DataServer không báo lỗi SQL ở lần mở thử |
| Season Pass | Lịch mùa 44–57 theo client, tới 2028-02-03 | Chưa thử nhận thưởng |
| Luật và bảng số | Cây kỹ năng bậc 4 (81 ô), 277 MU Quest lên level 1800, tỷ lệ nâng bông tai và cánh, Errtel, Harmony, 7 công thức | Chưa thử |
| Zen và tỷ lệ | 5 rương Moss 10 triệu zen; Gemstone 50.000, Refining Stone 150.000; Jewel of Soul 60% (85% có Luck) cho đồ thường trong cửa sổ ghép | Chưa thử |
| Giáp Growth | Code mới `GrowthArmor.cpp`, số liệu ở `Items/GrowthArmorSet.xml` | Chưa thử |
| Chỗ lệch nhỏ | 8 cánh `[Bound]`, 39 lá cờ, khiên Lancer Legendary, Miracle Coin Box, Hunting Record, vài món khác | Chưa thử |
| Bảng "Erros" | Bỏ các dòng báo lỗi sai | Đã mở thử với bản cũ hơn, sạch |
| MuControl | Cài SQL, mở game, tắt server đúng cách, tiếng Việt | Có dùng |
| MuEditor | Trang GM nhanh, tiếng Việt, cửa sổ luôn ở trong màn hình, hỏi bật ghi khi đang chỉ xem | Người dùng đã lưu được WCoin và Goblin Point |

## Cần test trước khi gộp vào `main`

1. Mở server bằng MuControl, xem bảng "Erros" và log DataServer.
2. Đánh quái và dùng kỹ năng của vài class, xem sát thương và mana.
3. X-Shop: mua và tặng một món, xem icon, số dư và điểm thưởng.
4. Ruud Box, rương Moss, tinh chế Gemstone và Refining Stone: đồ nhận được và zen bị trừ.
5. Nâng đồ thường bằng Jewel of Soul trong cửa sổ ghép: client phải hiện 60%.
6. Nhân vật bậc 4 của Slayer, Rage Fighter, Dark Knight: cộng điểm và số lần đánh.
7. Giáp Growth, cánh `[Bound]` với nhân vật dưới level 400, nhận thưởng Season Pass, tạo tài khoản mới.

## Còn lại

| Việc | Ghi chú |
| :--- | :--- |
| Tính năng server chưa có | Lệnh chỉ huy Castle Siege, xác nhận trên món trong kho X-Shop, nhận thưởng Speed Server Plus, một nút của Arca Battle, vài sự kiện NPC cũ. Danh sách đủ ở mục C của [Feature_Coverage](Feature_Coverage_1.21.28.0.md) |
| Ghép Lackluster/Luxurious Box | Client để trống tên công thức, không ghi nhận được món gì |
| Nội dung gói server → client | Mã gói đã khớp, từng trường bên trong chưa so. Dễ còn lỗi hiển thị nhất |
| Bảng chưa so | Giá bán NPC, hai bảng pet, đổi Muun, mini game, phần lớn mê cung, `MasteryItemExtOptionSet.txt` |
| Chỗ lệch nhỏ | Talisman of Ascension I, tên quái 2499, thời gian của 4 kỹ năng Swell Life, 8 cổng đảo StartY/EndY |
| BattleCore | Database thiếu các procedure xếp hạng; chỉ cần khi chạy `1. DataServer_BattleCore` |
| Không thể so | Tỷ lệ rơi đồ, tỷ lệ mở rương, chỉ số quái: client không chứa |

## Phần suy luận và phần cố ý khác client

- **Suy luận:** ô "DMG Count +1" thêm đúng 1 lần đánh; tỷ lệ Bless of Light trong Miracle Coin Box (`Rate=400`). Client không ghi hai số này.
- **Cố ý giữ khác:** chồng bình máu 50 (client 3) vì hạ xuống sẽ làm người chơi mất bình; 4 công thức kinh nghiệm và 1 công thức sức mạnh; hai cây súng trong rương Moss Bow.
- **Jewel of Soul thả thẳng lên đồ** vẫn 50%/75% theo `Common.ini`; chưa tìm thấy số của client.

## Bản sao lưu

- `C:\MuServer_backup_20261225`: bản server trước khi sửa. Có mật khẩu cấu hình, không chia sẻ.
- `E:\SQLData\MuOnline_before_db_additions_20261225.bak` và `BattleCore_before_db_additions_20261225.bak`: database trước khi bổ sung. Lịch sử SQL Server có ghi hai bản này; chưa thử khôi phục.

Giữ các bản này tới khi test xong.

## Tài liệu chi tiết

- [Feature_Coverage](Feature_Coverage_1.21.28.0.md): tính năng, bảng luật, cách đọc `mix.bmd` và `formuladata.bmd`
- [Opcode_Audit](Opcode_Audit_1.21.28.0.md), [Skill_Mana_Audit](Skill_Mana_Audit_1.21.28.0.md), [Client_ID_Audit](Client_ID_Audit_1.21.28.0.md)
- [XShop_Item_Audit](XShop_Item_Audit_1.21.28.0.md), [Client_Text_Tables](Client_Text_Tables_1.21.28.0.md)
