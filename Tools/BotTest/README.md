# BotTest: bot chơi thử server

`BotTest.exe` cho nhiều nhân vật giả vào server đang chạy và chơi như người thật. Mỗi bot có tài khoản, IP nội bộ và mã máy riêng, nói chuyện với GameServer bằng đúng gói tin và mã hóa của client 1.21.28, không cần mở game. Mỗi việc bot làm đều được kiểm lại: server có trả lời không, zen, đồ, level có đúng không.

## Chạy

1. Bật server trong MU Control.
2. Bấm đúp `Chay-Bot.bat`. Bot chạy 12 con trong 120 phút và báo cáo tự mở trên trình duyệt.
3. Bấm `Ctrl+C` để dừng sớm. Báo cáo vẫn còn trong `BaoCao\<ngày giờ>\`.

Số bot và thời gian khác: `.\Chay-Bot.ps1 -Bots 24 -Minutes 0` (0 là chạy tới khi bấm `Ctrl+C`, tối đa 60 bot).

## Bot làm gì

| Việc | Điều được kiểm |
| :--- | :--- |
| Đăng nhập, tạo nhân vật (đủ 16 class từ 16 bot trở lên), thoát ra vào lại | Vào được bản đồ; quà nhân vật mới đủ; level, zen, đồ còn nguyên sau khi vào lại |
| Cày level | Đánh có sát thương, quái chết có EXP, nhặt được zen và đồ, uống máu, hồi sinh |
| Cộng điểm | Mỗi class một bảng điểm (`Builds.cpp`, lý do ở `wiki/BotTest.md`): đủ chỉ số cho món tốt nhất vừa sức trước, phần còn lại chia theo tỷ lệ của class |
| Shop test ở Noria | Mỗi món trừ đúng 1 zen; mở hộp đồ đúng bậc level (1 / 400 / 800 / 1200 / 1600), hộp trang sức, hộp sách skill; lấy đồ từ Gremory Case; mặc món tốt hơn (vũ khí, giáp, cánh, nhẫn, dây chuyền, bông tai, Pentagram); gọi thú cưỡi; mở rộng túi; mua tên cho Fairy Elf |
| Nâng cấp đồ đang mặc | Lấy món yếu nhất ra, ép +1 tới +9 bằng ngọc rồi +10 trở lên ở Goblin, mặc lại; ép hỏng thì mua hộp mới |
| Kalima | Mua Lost Map đúng tầng, thả xuống đất, vào cổng, đánh quái, đi ra |
| Đồ | Mặc đồ nhặt được khi đủ class và chỉ số; sửa đồ khi độ bền dưới 20; mua lại khi mất vũ khí hoặc giáp; xoá tội PK bằng `/pkclear` |
| Thành phố | Mở shop, mua, bán, gửi và rút zen ở kho; zen trừ và cộng đúng |
| Đi lại | Dịch chuyển (M), rơi đúng chỗ, chuyển sang GameServer khác khi bản đồ ở server khác |
| Người chơi khác | Nhìn thấy nhau, chat, chat riêng, party 2 đến 5 người, chat party, rời party, giao dịch zen |
| PK và thách đấu | Gây sát thương, tính bậc PK khi giết; thách đấu: lời mời, vào sàn, tính điểm, rời sàn |
| SkinShop | Mở cửa sổ, chặn giá sai, trừ đúng tiền, mặc, cởi |
| Lỗi cũ | Hai bot đầu thử lại các lỗi đã sửa: kẹt dịch chuyển, trưởng nhóm rời party không vào lại được |
| Với người thật | Nhận lời mời party, giao dịch (bấm OK sau bạn, không đặt gì), thách đấu; trả lời tin nhắn riêng |
| Event | Devil Square, Blood Castle, Chaos Castle theo lịch server: mua vé, vào, đánh quái, bảng kết quả, trở về |

| Chaos Goblin | Tự mua nguyên liệu và ép theo công thức trong `mix.bmd` của client: +1 tới +15, vũ khí Chaos, cánh, trái cây, thuốc, đồ Ruud (đồ lấy từ hộp `[TEST]`). Kiểm: server có nhận công thức không, trừ đúng nguyên liệu và zen, ra đúng món |
| Moss | Quay rương bằng zen hoặc ngọc: trừ đúng giá, món ra có trong `MiracleBoxShop.xml` và vào túi |
| Chợ cá nhân | Một bot bày hàng, bot khác tìm và mua: chặn giá sai, đồ và tiền vào Gremory Case, thuế 1 %, đóng cửa hàng, rút hàng |
| Boss | Lập nhóm đi tìm boss vừa sức; giờ Golden Invasion thì đi săn quái vàng. Kiểm: hạ được, đồ rơi |

Bot chưa làm: guild, Castle Siege, X-Shop, lắp errtel vào Pentagram, socket, Pet Trainer. Nhiệm vụ lên bậc và cây Master bot tự làm khi đủ level; các event khác chỉ chạy ở `-lab 1 -step 7`.

## Thử riêng từng việc

`bin\BotTest.exe -focus N` cho bot làm mãi một việc: 1 ép đồ, 2 quay Moss, 3 chợ cá nhân, 4 săn boss, 5 chỉ săn quái và đi event, 6 chỉ chuyển qua lại giữa các GameServer, 7 Kalima.

`-lab 1` chỉ dành cho **server riêng** với database sao chép (không chạy ở cổng 56900): bot là Game Master, tự tạo nguyên liệu bằng `/item` rồi thử hết 3.330 công thức của client, ghép nhiều lần một lượt, mọi rương Moss, chợ cá nhân và gọi từng boss ra để hạ. `-step 0..4` chọn một phần. Kết quả từng công thức nằm trong `ep-do.csv` của thư mục báo cáo.

Chạy riêng một phần với `-step`: 0 Goblin, 1 ép nhiều lần, 2 Moss, 3 chợ, 4 boss, 5 skill (bot 1-16 skill thường, 17-32 cây Master và cây bậc 4; kết quả `skill.csv`), 6 nhiệm vụ lên bậc và cây Master, 7 event, 8 đếm quái ở từng spot farm. Với `-step`, chương trình tự thoát khi mọi bot xong. `-lab 1 -step 0 -tries 200` đo tỷ lệ ép: mọi mã công thức dưới 100 % được ép đủ 200 lần (cộng của tất cả bot), kết quả ở `ep-do.csv`; thêm `-skip <file>` để chỉ đo những mã ghi trong file. `-skip <file>` (mỗi dòng một số) ở bước 5 là danh sách skill muốn thử, ở bước 7 là event muốn thử: 1 Doppelganger, 2 Illusion Temple, 3 Tormented Square Battle, 4 Imperial Guardian, 5 Labyrinth, 6 Kanturu, 7 Crywolf, 8 Raklion, 9 Acheron, 10 Arca Battle, 11 Công Thành.

## Đọc báo cáo

- `bao-cao.html`: tính năng có lỗi nằm trên cùng. Bấm vào một lỗi để xem 30 dòng bot làm ngay trước đó. Dưới là các dòng lỗi mới trong log của mọi server, tình trạng từng bot và diễn biến.
- `kiem-tra.jsonl`: mọi lần kiểm, mỗi dòng một lần, để máy đọc.
- `bot\<tên>.log`: toàn bộ gói tin và việc làm của một bot.

Gửi cả thư mục báo cáo khi cần sửa lỗi.

Vài dòng dễ hiểu nhầm: chết thì mất khoảng 4 % zen và có thể rơi đồ, đó là luật của server; bot yếu thường chết ngay trong Blood Castle, báo cáo chỉ ghi "chết trong…" chứ không tính là lỗi.

## Tài khoản

`Tao-TaiKhoan-Bot.ps1` thêm tài khoản `bottest01`, `bottest02`, … vào database của server; mật khẩu tạo ngẫu nhiên, chỉ nằm trong `bin\matkhau-bot.txt`. Nhân vật tên `Bot<class><số>`, nhân vật mồi để mở class là `BotMo<số>`. Magic Gladiator, Dark Lord, Rage Fighter và Grow Lancer cần tài khoản có nhân vật cấp cao, nên bốn class này vào game từ lần chạy thứ hai, sau khi script nâng nhân vật mồi lên level 260.

**Trước khi mở server cho người chơi**, xóa hết bằng:

```powershell
.\Tao-TaiKhoan-Bot.ps1 -Remove
```

`Them-Canh-Bot.sql` đeo cánh cấp 1 (bản Small +7, không hạn) cho nhân vật bot tạo trước khi quà nhân vật mới có cánh. Tắt bot trước; script chỉ ghi vào ô cánh đang trống của tài khoản không online.

`Chia-Lai-Diem-Bot.sql` trả lại toàn bộ điểm của nhân vật bot (chỉ số về như lúc mới tạo); vào game, bot tự cộng lại theo bảng của class trong vài phút đầu. Tắt bot trước khi chạy.

## Mã nguồn

| File | Nội dung |
| :--- | :--- |
| `Connection.*` | Socket, bộ lọc XOR, mã hóa phiên, bảng opcode của `ProtocolTranslate.cpp` theo chiều ngược |
| `Bot.*` | Đọc gói tin, bước đi, đánh, dịch chuyển; mỗi bot là một fiber |
| `Actions.cpp` | Các việc của bot và lời kiểm (`Check`) |
| `Builds.cpp` | Điểm của 16 class, chọn đồ, shop test, Kalima |
| `Mixes.cpp` | Chaos Goblin, nâng cấp đồ, đo tỷ lệ ép |
| `Market.cpp` | Moss, Gremory Case, chợ cá nhân, boss |
| `World.*` | Bản đồ, quái, NPC, đồ, lịch event đọc từ `C:\MuServer\Data`; công thức ép đọc từ `MuClient\Data\Local\mix.bmd` |
| `Report.*` | Báo cáo |

Chương trình dùng thẳng struct gói tin của `zSources/GameServer`. Khi các struct đó đổi, chạy lại `Build-Bot.ps1`. Phiên bản và serial client đọc từ `Common.ini`.
