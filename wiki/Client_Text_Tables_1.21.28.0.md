# Bảng chữ của client 1.21.28.0

- **Ngày:** 2026-12-25. Định dạng rút ra bằng cách so file của client mới với bản `aa45eac9a`; checksum tính lại khớp với file gốc.
- **Công cụ:** `Tools/ClientItemTables/restore_client_texts.py`, bản dịch ở `client_texts_en.json`. Chạy lại sau mỗi lần cập nhật client từ Webzen:

```powershell
python Tools\ClientItemTables\restore_client_texts.py --ref <thư mục chứa .bmd của aa45eac9a>
```

Công cụ chỉ thay cột chữ đang là tiếng Hàn; ID và số liệu giữ theo file mới. Thêm `--check` để chỉ xem, không ghi.

## Định dạng

Chữ mã CP949, XOR `FC CF AB`. Checksum là `GenerateCheckSum2` (`main.exe` `0x006B3ECF`) ở 4 byte cuối, tính trên phần sau tiêu đề.

| File | Tiêu đề | Cỡ dòng | Cột chữ: vị trí (độ dài) | Khóa checksum | XOR bắt đầu lại |
| :--- | ---: | ---: | :--- | :--- | :--- |
| `excellentcommonoption.bmd` | 4 | 120 | 2 (100) | 0xE2F1 | mỗi dòng |
| `excellentwingoption.bmd` | 4 | 120 | 2 (100) | 0xE2F1 | mỗi dòng |
| `infotooltiptext.bmd` | 4 | 258 | 2 (256) | 0xA4C6 | mỗi dòng |
| `itemsetoptiontext.bmd` | 4 | 102 | 1 (100) | 0xE2F1 | mỗi dòng |
| `skilltooltiptext.bmd` | 4 | 808 | 2 (256), 268 (256), 532 (256) | 0xE2F1 | mỗi dòng |
| `statoptiontext.bmd` | 4 | 260 | 4 (256) | 0xE2F1 | mỗi dòng |
| `ruudshopviewinfo.bmd` | 4 | 240 | 4 (64), 68 (64) | 0xE2F1 | mỗi dòng |
| `muunoption.bmd` | 4 | 836 | 13 (256), 297 (256), 565 (256) | 0xE2F1 | mỗi dòng |
| `helpdata.bmd` | 0 | 136 | 6 (64), 70 (64) | 0xC4F7 | mỗi dòng |
| `itemsetoption.bmd` | 0 | 468 | 0 (64), 64 (64) | 0xA2F1 | mỗi dòng |
| `masterskilltooltip.bmd` | 0 | 808 | 6 (64), 70 (256), 326 (32), 358 (64), 422 (128), 550 (256) | 0x2BC1 | mỗi dòng |
| `socketitem.bmd` | 0 | 84 | 12 (64) | không có | mỗi dòng |
| `quest.bmd` | 0 | 1000 | 6 (34) | không có | mỗi dòng |
| `jewelofharmonyoption.bmd` | 0 | 180 | 4 (60) | không có | mỗi dòng |
| `jewelofharmonysmelt.bmd` | 0 | 68 | 4 (60) | không có | liền cả file |

- `questwords.bmd`: mỗi mục gồm `int` ID, `short` độ dài, rồi chữ; hai phần XOR riêng từ đầu. Không có checksum.
- `serverlist.bmd`: `short` nhóm, tên (32), 3 byte, `short` độ dài, rồi chữ. Không có checksum.
- `masterskilltooltip.bmd` có ID lặp lại, nên phải ghép theo vị trí dòng trước, rồi mới theo ID.

## Bộ đồ cổ (ancient)

- `itemsetoption.bmd`, dòng = số bộ. Sau hai tên là 85 `int`: 12 mã option (2 cột cho mỗi mốc 1–6), 12 giá trị, 4 `int` option đặc biệt, 1 `int` chưa rõ nghĩa (8, 3 hoặc 6), 10 mã option đủ bộ, 10 giá trị, rồi phần Legendary. 373 bộ và 1.467 món của server đều khớp ở các cột đã so (mốc 1–6, đủ bộ, số bộ của từng món).
- GameServer đọc `Data/Items/Ancient/ItemSetOption.xml` và `ItemSetType.xml` (`GameMain.cpp`). Hai file cùng tên ngay trong `Data/Items/` là bản cũ (325 bộ, 1.226 món), không được đọc: đừng sửa nhầm.
- `itemsettype.bmd`: 11.264 dòng x 10 byte, dòng = nhóm x 512 + chỉ số, 4 `short` đầu là số bộ. Khóa checksum `0xE5F1`.
- Client Hàn không có bộ 50–63. Công cụ trên thêm lại 14 bộ và 49 món, gồm 7 trang sức thuộc nhiều bộ.

## Các file không cần dịch

`skill.bmd`, `movereq.bmd`, `minimap.bmd`, `itemleveltooltip.bmd`, `arcabattlescript.bmd` vẫn có chữ Hàn, nhưng `unpacked_main.exe` không có chuỗi đường dẫn nào tới chúng; `Lang.mpr` có file tương ứng cho bốn file, trừ `minimap.bmd`. `Filter(kor).txt` và `FilterName(kor).txt` là danh sách từ cấm, giữ nguyên.

## Chỗ đã sửa so với bản tiếng Anh cũ

- 13 câu nhiệm vụ trong `questwords.bmd` và 15 dòng trong `masterskilltooltip.bmd` có số liệu hoặc tên kỹ năng khác client mới: sửa theo client.
- `jewelofharmonyoption.bmd`: "Required Agility Increase" thành "Decrease".
- `serverlist.bmd`: bản cũ mang tên và trang web của một server khác, nên dịch từ bản Hàn thay vì khôi phục.

## Tên bản đồ và tên quái (2026-12-26)

- `Lang.mpr` `/movereq(kor).txt`: cột 2 là tên hiện trong bảng di chuyển, cột 3 là tên tiếng Anh của Webzen. Bản dịch cũ ghi cột 2 lệch dòng (Lorencia thành "Noria"); đã viết lại theo bản tiếng Hàn gốc trong commit `e71778d78`. Các cột số giữ nguyên và khớp `Warps/MoveReq.xml`, 77 điểm trên server đều tới đúng map.
- `/Npcname(kor).txt`: ID của 895 quái đều có trên server, không lệch. 25 tên dịch nhầm đã sửa (13, 38, 50, 58, 59, 67, 82, 290-294, 352, 781, 782 và vài tên khác). `MonsterList.xml` nhận lại tên của 434-440 theo client.
- File còn vài byte tiếng Hàn cũ: sửa theo byte (latin-1), không giải mã UTF-8 cả file.
