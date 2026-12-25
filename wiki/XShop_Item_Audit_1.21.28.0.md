# X-Shop và bảng vật phẩm của client 1.21.28.0 (2026-12-25)

Kiểm tra tĩnh trên `MuClient/unpacked_main.exe` (base `0x00400000`) và các file dữ liệu. Chưa thử trong game.

## Icon X-Shop bị mất

X-Shop vẽ icon từ model 3D của vật phẩm (`IBSPackage.txt`, cột 20 = mã item). Commit `e71778d78` thay `item.bmd` bằng file gốc của Webzen, làm mất 271 vật phẩm do IGC thêm. 54/192 gói trỏ vào vật phẩm không còn tồn tại nên không có icon.

Ba bảng đã được ghép lại: giữ mọi số liệu của bản mới, lấy tên/chữ tiếng Anh và các dòng bị mất từ commit `aa45eac9a`.

| File | Dòng trước | Dòng sau | Thêm |
|---|---|---|---|
| `item.bmd` | 4713 | 4984 | 271 |
| `itemtooltip.bmd` | 4862 | 5057 | 195 |
| `itemtooltiptext.bmd` | 1382 | 1460 | 78 |

Sau khi nâng cấp client lần sau, chạy lại `Tools/ClientItemTables/restore_item_tables.py`.

### Định dạng

| File | Bản ghi | Đầu file | Trường |
|---|---|---|---|
| `item.bmd` | 708 byte | `uint32` số dòng | `0x000` mã item (`nhóm*512+số`), `0x210` tên (64 byte) |
| `itemtooltip.bmd` | 136 byte, cố định 11264 dòng | không có | `short` nhóm, `short` số, tên ở 4 (64 byte) |
| `itemtooltiptext.bmd` | 260 byte | `uint32` số dòng | `short` id, chữ ở 2; XOR thêm `0xF1` |

Mỗi bản ghi XOR `FC CF AB`. 4 byte cuối file là `GenerateCheckSum2` (`0x006B3ECF`) với khóa `0xE2F1`, tính trên phần bản ghi đã mã hóa, không gồm số dòng. Hàm đọc `item.bmd`: `0x00A43596`; cấp phát theo số dòng trong file, không có giới hạn 4713.

## Mua hàng X-Shop: chưa khớp, chưa sửa

1. **Danh sách.** `CItemShop::FindItemInList` cần đúng `iIndex`, `iSubIndex`, `OptionSelect`, `ShopCategory`. Client có danh mục 12-21, `CashItem_List.xml` có danh mục 27-59: 0/192 gói khớp. Chỉ 37/192 gói có vật phẩm nằm trong `CashItem_Info.xml`. Bản script cũ của client (`35fa90b00`, danh mục 93-267) cũng không khớp.
2. **Gói tin.** Client không gửi loại tiền, và `IGC.dll` (dump lẫn bản build) không vá các hàm này.

| Gói | Hàm client | Client gửi sau header | `GameServer` đọc |
|---|---|---|---|
| Mua `D2:03` | `0x00ABCF10` | 3 `int`, `WORD` mã item | thêm `int ItemSubIndex`, nằm ngoài gói |
| Tặng `D2:04` | `0x00AC467E` | 4 `int`, tên 11 byte, lời nhắn 40 byte | thêm `short`, `int`, `BYTE` trước tên |

Suy luận: 3 `int` của gói mua là mã gói, danh mục, mã giá (theo tên trường của server); chưa bắt gói thật để xác nhận.

## Khác biệt còn lại sau khi đổi sang file Webzen

- Các bảng chữ vẫn là tiếng Hàn: `excellentcommonoption`, `excellentwingoption`, `itemsetoptiontext`, `muunoption`, `ruudshopviewinfo`, `skilltooltiptext`, `statoptiontext`, `infotooltiptext`.
- Đã sửa: `pentagrammixneedsource.bmd` mất 2 dòng `(3,4)`, `(3,5)` (nâng Errtel lên rank 4 và 5); đã trả lại bản `aa45eac9a` vì 58 dòng còn lại giống hệt. Cột số lượng của nguyên liệu 12,151 ở rank 4/5 là 3, còn `PentagramMixNeedSource.xml` cần 6/9: chưa sửa, chưa thử trong game.
- `mix.bmd`, `questwords.bmd`, `formuladata.bmd` nhỏ hơn bản cũ; chưa giải mã nội dung.
