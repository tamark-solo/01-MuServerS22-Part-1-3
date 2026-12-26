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

## X-Shop và shop NPC không trùng hàng (2026-12-26)

Quy định của chủ server: X-Shop là nơi duy nhất bán bằng WCoin, món có trong X-Shop thì NPC không bán, làm theo cấu trúc client Webzen.

- **Bỏ khỏi NPC:** Talisman Element Change (14,317) ở Lala, Silvia, Christine, Leina và hai Jin; Elemental Rune (12,288) ở Arena Guard, Izabel, Amy, Layla, Pamela, Angela; 24 cờ quốc gia (20,15)-(20,38) ở tab 2 của Lorence (241). Lorence còn 15 cờ class ở tab 1.
- **Tắt giá WCoin ở NPC:** `ItemBuy Enable="0"` trong `Plugins/ItemPriceSystem.xml`, và cùng nội dung ở `MuClient/Data/Local/ItemPriceSystem.bmd` (XOR 32 byte, hai file phải giống nhau). Bản client này chưa phát hành; tới lúc đó chỉ sai chữ giá của Large Complex Potion ở NPC Battle Core (hiện 8 WCoin, server thu zen).
- **Elemental Rune:** `main.exe` ghi cứng giá mua 80.000.000 và giá bán 1.000 zen (`0x01492BC2`), tức Webzen có tính đến việc bán ở NPC. Đã bỏ theo quy định trên. Nguồn trong game còn lại: Elemental Capsule, hộp Soul Converter, Boss Battle Bonus Box, nhiệm vụ.
- **Còn trùng, cố ý:** Bless, Soul, Guardian, Harmony và Elemental Rune ở `NPC(545)_Tester_Shop.xml`, shop thử sẽ gỡ trước khi mở server.
- **Nếu bật lại `ItemBuy`:** thuốc (14,35)-(14,40) và Elemental Rune mua lẻ khi trong túi đã có chồng cùng loại sẽ bị trừ zen thay vì coin, thiếu zen vẫn mua được (`CGBuyRequestRecv`, nhánh `gObjSearchItem`). Phải sửa nhánh đó trước.
- **Cửa sổ SkinShop của plugin Lua** (Ctrl+S) bán skin bằng WCoin, zen, Goblin Point, Ruud: chủ server giữ lại như một tính năng riêng (xem [GameServer_EXE](GameServer_EXE.md)).
- **Đã thử** trên server riêng Regular và Market: 1.585 lượt mua ở NPC đều chỉ trừ zen, đúng giá, thiếu 1 zen thì từ chối.

## Khác biệt còn lại sau khi đổi sang file Webzen

- Các bảng chữ tiếng Hàn: đã chuyển sang tiếng Anh, xem [Client_Text_Tables](Client_Text_Tables_1.21.28.0.md).
- Đã sửa: `pentagrammixneedsource.bmd` mất 2 dòng `(3,4)`, `(3,5)` (nâng Errtel lên rank 4 và 5); đã trả lại bản `aa45eac9a` vì 58 dòng còn lại giống hệt. Cột số lượng của nguyên liệu 12,151 ở rank 4/5 là 3, còn `PentagramMixNeedSource.xml` cần 6/9: chưa sửa, chưa thử trong game.
- `mix.bmd`, `questwords.bmd`, `formuladata.bmd` nhỏ hơn bản cũ; chưa giải mã nội dung.
