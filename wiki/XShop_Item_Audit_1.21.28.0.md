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

## Mua hàng X-Shop: đã sửa theo client (chưa thử trong game)

### Client nhận dạng gói hàng thế nào

| Mục | Nguồn trong file client | Địa chỉ `main.exe` |
|---|---|---|
| `D2:03` mua, 18 byte: `int` mã gói, `int` danh mục, `int` mã giá, `WORD` mã item | `IBSPackage` cột 2, 0, 23, 20 | gửi `0x00ABCF10`, gán trường `0x00ABCD92` |
| Gói một giá gửi mã giá 0, gói nhiều giá gửi mã giá thật | `IBSPackage` cột 22 (số giá) | `0x00C9682E`, hộp một giá `0x00ABDE8A`, nhiều giá `0x00ABF734` |
| `D2:04` tặng, 71 byte: 4 `int` (số cuối luôn 0), tên 11 byte, lời nhắn 40 byte | | gửi `0x00AC467E` |

Client không gửi loại tiền. Cấu trúc gói mua cũ của server đọc thêm `ItemSubIndex` nằm ngoài gói; `CItemShop::FindItemInList` giờ không dùng trường này. Mã gói của client là duy nhất nên không bị nhầm.

### Danh sách bán của server

`Tools/ClientItemTables/build_cash_shop.py` tạo `CashItem_Info.xml`, `CashItem_List.xml`, `CashItem_Package.xml` từ `IBSPackage.txt` và `IBSProduct.txt`. Muốn đổi hàng hoặc giá thì sửa file client rồi chạy lại.

- `Info GUID` = mã sản phẩm, `Info ID` = mã giá (suy luận từ `OptionSelect` = `Info ID` trong danh sách cũ).
- 363 giá bán của 192 gói. Số lượng vượt giới hạn xếp chồng được giao thành nhiều phần. 10 sản phẩm mới (mã 9001-9010) ở cuối `IBSProduct.txt` để kho X-Shop có tên cho các phần đó.
- Không bán: Talisman of Ascension I (19,190), vì `ItemList.xml` không có vật phẩm này.
- Fenrir: `ExcellentOptions.xml` không có dòng cho KindA 5, nên `Exc` 0/1/2 = đen/xanh/vàng được xử lý riêng trong `CashShop.cpp`.
- Ruud Box (14,446) chưa có nội dung ở server; đã thêm túi 50.000 Ruud theo mô tả của client.

## Khác biệt còn lại sau khi đổi sang file Webzen

- Các bảng chữ vẫn là tiếng Hàn: `excellentcommonoption`, `excellentwingoption`, `itemsetoptiontext`, `muunoption`, `ruudshopviewinfo`, `skilltooltiptext`, `statoptiontext`, `infotooltiptext`.
- Đã sửa: `pentagrammixneedsource.bmd` mất 2 dòng `(3,4)`, `(3,5)` (nâng Errtel lên rank 4 và 5); đã trả lại bản `aa45eac9a` vì 58 dòng còn lại giống hệt. Cột số lượng của nguyên liệu 12,151 ở rank 4/5 là 3, còn `PentagramMixNeedSource.xml` cần 6/9: chưa sửa, chưa thử trong game.
- `mix.bmd`, `questwords.bmd`, `formuladata.bmd` nhỏ hơn bản cũ; chưa giải mã nội dung.
