# Báo cáo phiên làm việc 2026-12-26

- **Thời gian:** từ tối 2026-12-25 tới 18:30 ngày 2026-12-26, tiếp theo [báo cáo ngày 25](Bao_Cao_Trien_Khai_2026-12-25.md).
- **Mục tiêu:** đưa server chạy cho nhóm test, sửa lỗi gặp trong game và cân bằng để người chơi mới vào chơi được.
- **Nhánh:** `_adv`, 50 commit sau báo cáo trước, 79 commit sau `main`, chưa tính commit của báo cáo này. `main` chưa đổi.
- **Bản đang chạy:** cả 5 GameServer mở lúc 18:08 với bản mới nhất. Dữ liệu ở `C:\MuServer` khớp mã nguồn: 955/955 file, 10/10 file chạy.

## Tóm tắt

Server đã chạy cho nhóm test. Phần lớn thay đổi được thử trên server riêng của người phát triển; **trong game thật mới xác nhận được một phần**. Còn một việc chờ duyệt: lịch event 24/24.

## Đã làm

| Phần | Nội dung | Tình trạng |
| :--- | :--- | :--- |
| Hạ tầng test | Database riêng, Launcher tự cập nhật client, công cụ mở server cho nhóm test, MuControl báo lỗi client | Đang dùng |
| MuEditor | Nút chuẩn bị nhân vật test, tặng đồ theo class, đồng bộ các trang với database | Đang dùng |
| Client tự tắt | Hai lỗi: xem mô tả cờ, dùng Party EXP Scroll | Đã sửa và phát hành cho Launcher |
| Vật phẩm | Dùng một viên trong chồng ngọc, đồ nhóm 16 trở lên di chuyển được, Goblin nhận đồ +28 và khớp công thức client | Thử trên server riêng; Magic Backpack, Kundun chồng chưa thử trong game |
| Sát thương, AG, mana | So công thức với client; skill phép của class mới dùng sát thương phép (Light Wizard, Alchemist khoảng x2,3) | Thử trên server riêng |
| Exp và zen | Exp gốc x10, x100, x1000; zen rơi 53–54 % số quái thay vì 8,3 % | Log server thật xác nhận zen |
| Đồ khởi đầu | Giáp, vũ khí, sách skill của 16 class bán ở NPC gốc, mỗi class một tab: Hanzo, Pasi, Alex (Lorencia), Lala (Noria), Rhea, Marce (Elbeland). Bỏ đồ +15 khỏi shop thành | Thử mua mọi món trên server riêng; đã có người mua ở Rhea |
| Map bắt đầu | Rune Wizard, Lemuria Mage ở Noria; Gun Crusher, Alchemist ở Elbeland | Chưa thử trong game |
| Event | Blood Castle, Devil Square, Chaos Castle, Doppelganger chạy ở server Market, trước đây không vào được. Thưởng event giữ 7 ngày, thêm Ruud Box | Nhân vật giả vào được 3 event đầu; **chưa thử với client thật** |
| MU Helper | Bật từ level 60 (trước là 80) | Server báo đúng mức 60 |
| Rơi ngọc | Quái level 13–149: khoảng 1 viên / 200 quái (trước 1 / 600–3.000) | Thử 180.000 lượt trên server riêng |
| Đồ excellent | Map thường: khoảng 1 món / 1.000 quái (trước 1 / 5.000–10.000) | Thử 11 loại quái, 200.000 lượt mỗi loại |
| Boss | Erohim, Dark Elf, Balgass, Medusa luôn ra đồ; Selupan có vé Nix; Death King hết rơi nhầm Leather Armor | Thử 4.000 lượt mỗi boss trên server riêng |
| Treo offline | 4 lỗi: skill bị chặn, log lỗi liên tục, có thể ngắt nhầm người khác, phải đăng nhập hai lần. Có nút trong bảng F1 | Thử với bản sao nhân vật thật; **chưa thử với client thật** |
| Nhiệm vụ nâng bậc | Khu nhiệm vụ bậc 4, 5 không có NPC và quái: đã sửa. Vật phẩm rơi 5 % (trước 1 %) và vào thẳng túi | Thử 16 class x 15 nhiệm vụ; hai nhiệm vụ lên bậc 2 đã hoàn thành trong game thật lúc 18:16 và 18:20 |

## Cần thử trong game

1. Treo offline bằng nút F1 hoặc `/offlevel`, rồi đăng nhập lại: vào được ngay lần đầu, exp tăng.
2. Vào Blood Castle, Devil Square, Chaos Castle, Doppelganger, Imperial Guardian và nhận thưởng.
3. Labyrinth và nhiệm vụ bậc 4, 5: có quái và NPC (cần server Instance).
4. Ngọc và đồ excellent khi treo máy khoảng một giờ.
5. Hanzo hiện đủ 5 tab; nhân vật mới của Rune Wizard, Lemuria Mage, Gun Crusher, Alchemist xuất hiện đúng map.
6. Kundun Box chồng, di chuyển cờ, Magic Backpack, Party EXP Scroll.

## Chờ quyết định

**Lịch event 24/24** (bản nháp, chưa áp dụng, chu kỳ 2 giờ, không trùng nhau, cách nhau ít nhất 6 phút):

| Event | Giờ |
| :--- | :--- |
| Blood Castle | giờ chẵn, mở :00, bắt đầu :05, hết :22 |
| Chaos Castle | giờ chẵn, mở :30, bắt đầu :35, hết :47 |
| Devil Square | giờ lẻ, mở trước 5 phút, bắt đầu :00, hết :21; bỏ 23:00 (Acheron), trừ thứ Tư |
| Doppelganger | 1:40, 7:40, 13:40, 19:40 |
| Boss Battle | 3:40, 9:40, 15:40, 21:40 |
| Illusion Temple | 5:35, 11:35, 17:35 |
| White Wizard | 1:22, 7:22, 13:22, 19:22; bỏ lịch trùng ở file còn lại |
| Quái vàng | 5:22, 11:22, 17:22 |
| Skeleton King | 3:22, 9:22, 15:22, 21:22 |
| Red Dragon | 2:23, 6:23, 10:23, 14:23, 18:23, 22:23 |
| Loren Deep | chuyển từ 20:00 sang 23:32 |

Giữ nguyên: Arca (thứ Tư 22:00), Castle Siege (thứ Bảy 20:00–21:30), Crywolf (thứ Hai 21:30), Santa 21:56. Event vào cửa trùng các tối đó sẽ tạm nghỉ. Doppelganger cần ít nhất 2 tổ đội 5 người, Illusion Temple cần tổ đội 5 người; nhóm test ít người cần hạ mức này.

**Các việc khác chưa quyết:** bán hàng offline (`/offtrade`, đang tắt), quyền lợi VIP, event săn quái theo giờ, đồ tặng sẵn cho nhân vật mới, lệnh `/buyruud`.

## Trước khi mở cho mọi người

- Bỏ shop test (`NPC(545)_Tester_Shop.xml` trong `ShopList.xml`), lệnh `/zen` và `/ruud` (`Plugins/LimitedUseCommand.xml`), 7 hộp `[TEST]`.
- Xem lại tỷ lệ exp, zen, ngọc và đồ excellent sau khi có số liệu của nhóm test.
- Gộp `_adv` vào `main` sau khi thử xong danh sách ở trên.

## Ghi chú vận hành

- Mở đủ 5 GameServer: Crywolf và Balgass nằm ở Siege, event vào cửa ở Market, nhiệm vụ bậc 4, 5 và Labyrinth ở Instance.
- Sửa dữ liệu trong `MuServer/` xong chạy `Tools\Sync-MuServer.ps1`, rồi mở lại server.
- Các file `IGC.GameServer_R.exe.old*` trong `C:\MuServer` là bản cũ để quay lại khi cần, xóa được khi bản mới ổn định.
- `HitMode` trong `OffLevelling.xml` chưa có tác dụng.

## Tài liệu chi tiết

- [GameServer_EXE](GameServer_EXE.md): nhiệm vụ, treo offline, tỷ lệ rơi, boss, shop, event
- [Main_EXE](Main_EXE.md): kiểm tra phía client; [Rates_Audit](Rates_Audit_1.21.28.0.md): tỷ lệ
