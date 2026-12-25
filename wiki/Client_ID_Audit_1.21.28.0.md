# Rà soát client 1.21.28.0 với server (2026-12-25)

Phân tích tĩnh cộng với log của phiên chơi thử. Các bản sửa `IGC.dll` dưới đây đã build thử, chưa kiểm tra trong game.

## ID model bị dịch từ Part 1-1 sang Part 1-3

`MainSigMaker` chỉ cập nhật địa chỉ, không cập nhật các ID viết cứng. Giá trị đúng lấy từ `IGC_dump.dll` 22.13.0+13; model item và model nhân vật được đối chiếu thêm với `unpacked_main.exe` 1.21.28.0.

| Hằng số | Cũ | Mới | Bằng chứng (dump) |
| :--- | :--- | :--- | :--- |
| `FLAG_ITEM_MODEL`, `MODEL_SWORD`, vũ khí `CustomMonster` | `0xAE9` | `0xAED` | `125EE488`, `125F9253`, `1261353F` |
| `MODEL_PLAYER`, `SkillValueHook` (`CharacterInfo.cpp`, giá trị theo skill/động tác nhân vật) | `0xA94` | `0xA96` | `125E4C4B`, `125F008F`, `125F19AE` |
| `MODEL_LUA_FIRST` | `0x3AFA` | `0x3AFE` | `125E98BD`, `125F29AD`, `12612212` |
| `CUSTOMMONSTER_MODEL_BASE` | `0x42D5` | `0x42D3` | `125ED0D1`, `125F0CB4` |
| `CUSTOMMONSTER_MIN_TYPE` | 989 | 995 (`0x3E3`) | `125ED0D1` (cùng hàm) |
| `FLAG_MODEL_PANDA` / `CLASS` / `NATION` | `0x4C99` / `0x4C9A` / `0x4C9B` | `0x5BA` / `0x4C97` / `0x4C98` | `125F9455`, `125F9488`, `125F94B4` |
| `ItemModelHook` | `0x26F5` | `0x26F9` | `125F958A` |
| `g_dwItemSpecialModel` | `0x2553` | `0x2557` | dữ liệu cạnh `0x1A6A` (offset file `0x3D4198`) |

Khi nâng cấp client lần sau, cần so lại cả các ID này.

## Đã kiểm tra và khớp

- Hàm nhận gói tin: 719 cặp giữa 1.21.17 và 1.21.28. 661 giống hệt; các chỗ đọc gói khác nhau trong những hàm đã xem kỹ (`A2`, `A3`, `23`, `29`, `41:20`, `41:23`, `DF`, `F6:75`, `7E:07`, `25`) đều được `IGC.dll` vá đúng địa chỉ mới.
- `MuClient/IGC.dll` chứa đủ 790/790 địa chỉ đổi ở lần chuyển sang 1.21.28.0.
- Item: 4713/4713 item của client có trên server; kích thước, yêu cầu, tốc độ khớp.
- Skill: 970 skill khớp ở mọi cột so được, trừ `Duration` của 4 skill Swell Life. Quái: mọi quái được spawn đều có tên trên client, trừ quái custom 2499.
- Gate: 631; 8 gate chỉ đảo thứ tự StartY/EndY.

## Còn lại

- Server phát item không có trong `item.bmd` của client: cờ (nhóm 20, 0-38) ở shop NPC 241, 94 mục trong Cash Shop, elixir (14, 78-82), ngọc plugin (19, 210-241).
- Số lượng xếp chồng của potion: server 50, client 3.
- Database đang chạy thiếu cột `MEMB_INFO.ServerCode` và các thủ tục `IGC_SkinShop_Load`, `IGC_CoinExchange_*`. `Database/05_*.sql` có các thủ tục này, nhưng `01_*.sql` chỉ tạo cột khi tạo bảng mới, không thêm vào bảng cũ.
- Chưa so toàn bộ kích thước struct giữa `GameServer` và client; mới so hai bản client với nhau.
