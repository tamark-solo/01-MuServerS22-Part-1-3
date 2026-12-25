# Kiểm tra opcode `ProtocolTranslate.cpp` với client 1.21.28.0

- **Ngày:** 2026-12-25. Phân tích tĩnh. Hai dòng `3D` đã được thêm vào bảng; dòng `41` cố ý chưa thêm (xem bên dưới).
- **Bản cũ (Part 1-1, mã nội bộ của GameServer):** `unpacked_main.exe` `1.21.17.0`, git blob `84875774`.
- **Bản mới (Part 1-3, client đang dùng):** `MuClient/unpacked_main.exe` `1.21.28.0`, SHA-256 `1b800120...`.
- **Phạm vi:** hai bảng `g_ProtocolTranslateS22P13RecvInfo` (211 dòng lúc kiểm tra, 213 sau khi sửa) và `g_ProtocolTranslateS22P13SendInfo` (304 dòng). Không gồm hai bảng mobile ở đầu file.

## Kết quả

| Chiều | Đã so sánh | Đúng | Cần sửa |
| :--- | :--- | :--- | :--- |
| Client → server | 1007 chỗ tạo gói (944 `Init` + 63 `SetHeadSub`) | 1004 | 3 |
| Server → client | 701 trường hợp (188 head, tính cả sub) | 701 | 0 |

Trong 1004 chỗ đúng có 2 chỗ gửi head `01` đi ChatServer (`0x0070D3F3`, `0x00FA4CDD`), không qua bảng dịch của GameServer.
Có thêm 112 sub truyền gián tiếp qua `AddData` được so riêng: 112/112 đúng.

## Dòng lệch (client → server)

| Client gửi | Bảng đang dịch thành | Đúng phải là | Nơi gửi (mới / cũ) | Ảnh hưởng |
| :--- | :--- | :--- | :--- | :--- |
| `3D:01` | `A0:01` | `A0:05` | `0x00951C01` / `0x0094F5F6` | Không thấy ảnh hưởng: `CShopMng::CGReqShopItemList` không đọc byte này |
| `3D:07` | `A0:07` | `A0:03` | `0x00C634EC` / `0x00C4F883` | GameServer không phân biệt sub của `A0`, nên gói 36 byte dữ liệu này bị đọc như yêu cầu tab shop, kể cả khi dịch đúng |
| `41` | `41` (giữ nguyên) | `00` | `0x00FAF752` / `0x00F9979D` | Bị nhầm thành `C2S_EVENTCHIP_END`; chỉ có tác dụng khi người chơi đang mở cửa sổ loại 9 |

Đã thêm vào `g_ProtocolTranslateS22P13RecvInfo`:

```cpp
{ 0x3D, 0x01, 0xA0, 0x05, "C2S_3D_01_TO_A0_05" },
{ 0x3D, 0x07, 0xA0, 0x03, "C2S_3D_07_TO_A0_03" },
```

**Không thêm riêng `41 → 00`.** `ProtocolCore` không có `case` cho head `00`, nên gói sẽ rơi vào `default`, nơi gọi `GCSendDisableReconnect` và bật `m_dwDCTimer` (hẹn giờ ngắt kết nối). Hiện tại gói `41` gần như vô hại. Muốn dịch đúng thì phải thêm cả `case 0x00` cùng lúc.

## Dòng thừa, không gây hại

- Head `52`, `86`, `91`: không thấy chỗ nào trong client gửi, nên không kiểm chứng được giá trị đích.
- Sub `81:03`: không thấy nơi gửi ở cả hai bản. Sub `81:30` do `IGC.dll` gửi (`ReconnectSystem.cpp:566`).

## Gói client gửi nhưng server chưa có chức năng (đã xử lý)

Trước đây các gói này rơi vào `default` của `ProtocolCore`: ghi `error-L2`, gọi `GCSendDisableReconnect` và ngắt kết nối sau khoảng 5 giây (`user.cpp`, `m_dwDCTimer`). Nay `ProtocolCore` nhận và bỏ qua.

| Client gửi | Mã nội bộ | Hằng số | Chức năng | Khi nào client gửi |
| :--- | :--- | :--- | :--- | :--- |
| `CB` (C2) | `C7` | `C2S_GAMEGUARD_DATA` | Dữ liệu GameGuard, callback `0x007F5414`, message `0x3FB` | Khi GameGuard yêu cầu |
| `C5` | `EC` | `C2S_EVENTCHIP_MUTONUM_ACK` | Trả lời tự động cho S2C `3F` (nội bộ `0x96`), `0x01043943` | Khi server trả số Muto của Event Chip (`EGRecvRegMutoNum`) |
| `7F:02` | `7F:02` | `C2S_EVENT_MU_MOBILE` | Cửa sổ `winEventMUMobile`, `0x009C44EE` | Bấm biểu tượng `mcAlarm` loại 13 |
| `FD:00` (C2) | `FD:00` | `C2S_CLIENT_DATA_SAVE` | Trả lại 255 byte dữ liệu, `0x009F76BF` | Khi đổi server/nhân vật, chỉ sau khi nhận S2C `FD` (`0x0105247F`); không thấy GameServer gửi gói này |
| `F2:00` | `F2:00` | `C2S_RESET_CHARACTER_POINT` | Reset điểm nhân vật (`CResetCharacterPointMsgBox`), `0x00C7DC6E` | Xác nhận hộp thoại của NPC talk `0x19`; không thấy GameServer gửi loại này |

`F2` bị bỏ sót ở lần kiểm tra đầu vì `case 0xF2` trong `protocol.cpp` là sub của `D0`, không phải head.

## Hàm nhận gói trông khác giữa hai bản

Các khác biệt trong cách đọc gói trùng với chỗ `IGC.dll` vá bộ nhớ (bản 1.21.17 có vẻ được dump khi DLL đang nạp). Mã nguồn DLL có bản vá tại địa chỉ 1.21.28 tương ứng:

| Gói (client) | Địa chỉ vá 1.21.28 | Mã nguồn |
| :--- | :--- | :--- |
| `13` quái xuất hiện | `0x00FEF2D7` | `CustomMonster.h:35` |
| `B3` sát thương | `0x00FE65EB` | `CharacterInfo.cpp:414` |
| `F6:75` | `0x0101B4AC` | `MainPatch.cpp:342` |
| `90` | `0x01018E55` | `CharacterInfo.cpp:451` |
| `27` | `0x0102B32C` | `CharacterInfo.cpp:452` |
| `53:50`, `53:60` | `0x0105322E`, `0x01052ADE` | `CharacterInfo.cpp:449-450` |
| `4D:00` | `0x00FEAF4B` | `MainPatch.cpp:345` |
| `E5` | `0x00FE4102` | `MainPatch.cpp:402` |

## Cách kiểm tra

- **Client → server:** hai bản có cùng số chỗ gọi (944, 63 và 1543 `AddByte`), được ghép theo thứ tự rồi so head/sub cũ với kết quả bảng dịch. Địa chỉ `Init` `0x00AD2DDD`, `SetHeadSub` `0x0069D06E`, `AddByte` `0x00698987`.
- **Server → client:** mô phỏng bộ phân phối (`0x010550A4`, bản cũ `0x0103F77B`) cho đủ 65.536 cặp head/sub, rồi so mã của hàm xử lý. 719 cặp hàm ghép 1-1, thứ tự địa chỉ không đảo.
- 4 trường hợp máy báo lệch (`03`, `26:00`, `27`, `C8`) được đọc lại: `26:00`, `27`, `C8` do bản vá của DLL; `03` do mã rác sau hàm.

## Chưa kiểm tra

- Nội dung và kích thước từng struct giữa GameServer và client.
- 42 chỗ gửi có byte đầu chỉ biết khi chạy; đều thuộc head không có bảng sub.
- Các opcode ghi trực tiếp trong mã `IGC.dll` ở chiều nhận.
- Chưa chạy client để thử thực tế.
