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

## Kết quả các lượt chạy

Bảng dưới lấy từ báo cáo của bot, chạy trên server thật.

