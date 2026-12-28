# Client Webzen 1.21.28.0 và server: còn khác nhau gì (2026-12-28)

So tĩnh giữa `MuClient/Data` (`Lang.mpr`, `Data/Local/*.bmd`, `World*/*.att`), `unpacked_main.exe` và `MuServer/Data`, `zSources/GameServer`. Chưa sửa mục nào trong bảng dưới. Các lần so trước: [Feature_Coverage](Feature_Coverage_1.21.28.0.md), [Opcode_Audit](Opcode_Audit_1.21.28.0.md), [Client_ID_Audit](Client_ID_Audit_1.21.28.0.md).

## Còn khác

| Mức | Chỗ | Client | Server | File |
| :--- | :--- | :--- | :--- | :--- |
| Cao | Lệnh của chủ guild trên bản đồ Castle Siege | Gửi `DF:09` (`0x00CC1729`, 4 byte dữ liệu) | Dịch thành `43:02`, không có `case`, nên bỏ qua | `protocol.cpp`, `case C2S_CASTLESIEGE` |
| Cao | Kho X-Shop, xác nhận trên món (`D2:0A`) | Có nút | Không có xử lý | mục C của [Feature_Coverage](Feature_Coverage_1.21.28.0.md) |
| Vừa, cần chủ server chọn | Swell Life (48, 356, 360, 363) | `Duration` 3.600.000 (1 giờ) | `Energy / 10 + 60` giây | `Scripts/Skills/DarkKnight.lua`, `Slayer.lua`. Bộ dữ liệu server cũ (`35fa90b00`) cũng ghi 3.600.000, bản Part 1-3 đổi về 0; code server không đọc cột này. Không tìm thấy thông báo của Webzen về thời gian này |
| Vừa | Địa hình Arena (map 6) | Sân thi đấu có lối ra phía bắc (62-65, 130) | `06_Arena.att` là bản IGC sửa: chặn 266 ô mà client cho đi, thêm khu cho Last Man Standing (đang tắt) | `Map/MapList.xml`; `06_Arena_Org.att` có sẵn và khớp client 100 % |
| Vừa | Speed Server Plus: nhận thưởng (`10:02`) | Có cửa sổ | Có `SpeedServerPlus.xml` (tắt), không có code đọc | mục C của Feature_Coverage |
| Nhẹ | Helper Plus, 10 bãi của Tormenta Island (141) | Khung bãi trong `MapSearchInfo.txt` | Khung lệch 1-4 ô, điểm vào lệch tới 9 ô; điểm bắt đầu săn giống nhau | `MuHelper.xml` `HuntAreaInfo` |
| Nhẹ | Custom Rank | `CustomRank.bmd` `Enabled="0"` | `Enabled="1"` | `Plugins/CustomRank.xml` |
| Nhẹ | Boss God of Darkness (794, 924), Swamp Monster (790), Pet of Swamp (791, 792), Water Monster (793), Evomon (681, 690), Cent (763) | `monsterskill.bmd`: 3-8 chiêu | 1-6 chiêu | `Monsters/Skills/Monster_Skill.xml`; dump server cũng vậy với 791, 792 |
| Nhẹ | Devias: 74 ô | Tường | Đi được, vùng an toàn | `02_Devias.att` |
| Nhẹ | Nixies Lake: 18 ô quanh (20-23, 231-236) | Đi được | Tường | `113_NixieLake.att` |
| Nhẹ | 10 Talisman of Ascension (19,190)-(19,199) | Có | Không có trong `ItemList.xml`; gói X-Shop 9918 không bán | |
| Nhẹ | Pharaoh (2499), map 199 | Không có tên | Có quái | map riêng của IGC |
| Cố ý | Số bình máu mỗi ô | 3 | 50 | xem Feature_Coverage mục D |

**Chữ tiếng Anh lệch bản gốc Webzen** (`Text(kor).txt`, so ký hiệu `%d`/`%s` của 6.511 câu, 13 câu khác):

- 2036 (nhắc nghỉ chơi): `main.exe` không truyền số (`0x00FD0ECC`), câu tiếng Anh có `%d` nên hiện số rác.
- 2384 (Illusion Temple): bản gốc không có số, câu tiếng Anh có `%d`.
- 4341 (Conflict Area): `main.exe` truyền số exp thêm (`0x009B9662`), câu tiếng Anh mất `%d`.
- 2921 (người tặng quà): bản gốc `%s`, tiếng Anh `%d`, nên hiện số thay cho tên.
- 2331, 1783: thiếu số so với bản gốc. 2584, 2867, 3319, 3320, 3759, 3760: không thấy chỗ dùng.
- Câu 1 có `%s` thừa so với bản Hàn nhưng `0x00FCF40A` có truyền tên tài khoản: đúng.

**Lỗi gõ chỉ có ở server:** `LabyrinthOfDimension.xml`, tầng 21 và 31: hệ số `HP` và `Level` là 2.0 và 3.0, các tầng quanh đó là 2.9 / 3.1 và 3.9 / 4.1.

## Khớp

- **Địa hình:** 83 file `.att` của server đang dùng so từng ô với client (tường, vùng an toàn): chỉ Arena, Devias, Nixies Lake lệch ở chỗ đi tới được; Red Smoke Icarus lệch 551 ô ở rìa bản đồ.
- **Cổng:** 630 cổng, chỉ 8 cổng ghi đảo StartY/EndY, cùng một vùng. **Dịch chuyển:** 76 điểm, cùng level, giá, cổng. `MoveLevel.xml` chỉ dùng cho kỹ năng gọi đồng đội của Dark Lord và dịch chuyển vợ chồng, không chặn dịch chuyển thường.
- **Quái và NPC:** mọi quái được đặt đều có tên ở client, trừ Pharaoh. 348/350 bãi Helper Plus có quái đúng nguyên tố của client; hai bãi còn lại client ghi toạ độ rỗng.
- **Vật phẩm:** 4.974 món khớp mọi cột chỉ số, yêu cầu, class và kích thước của đồ đeo được; chỉ khác vài cờ của đồ không đeo (Jewel of Chaos, Seal, hộp). **Kỹ năng:** 970 kỹ năng, 47 cột khớp, trừ `Duration` của Swell Life.
- **Nhiệm vụ:** 484 MU Quest, 186 Guide Quest. **Mê cung:** 38 vùng, 11 nhiệm vụ, 30 đường đi x 100 ô.
- Hunting Record, `SkillRequire`, đồ gia hạn, đồ sưu tập, cấp option cánh, nâng Errtel/Pentagram Mastery, buff Season Pass (nhóm 2 của `MUPassBuffoption.txt`), mốc level của năm event, `ItemPriceSystem`, `ItemBank`, `ItemOptionSystem_Exc`.
- **Log server thật từ 25/12:** 0 yêu cầu lạ từ client.

## Chưa so

- Cấu trúc từng gói server gửi về client (opcode đã khớp 701/701).
- `pet.bmd`, `petdata.bmd`, `evolutionmonsterbox.bmd`, thẻ MU Rummy.
- Tỷ lệ rơi và chỉ số quái: client không chứa.

## Cách giải mã địa hình

`EncTerrain*.att` bắt đầu bằng `ATT` + 1 byte: hai lớp Crypto++ ECB, thuật toán = byte & 7 (0 TEA, 1 3-Way, 2 CAST-128, 3 RC5, 4 RC6, 5 MARS, 6 IDEA, 7 GOST), khoá 1 `webzen#@!01webzen#@!01webzen#@!0`, khoá 2 là 32 byte sau hai byte thuật toán; rồi XOR `FC CF AB`. Kết quả: 4 byte đầu (0, số World, 255, 255), rồi 65.536 `uint16`; bit 1 an toàn, 4 tường, 8 không có đất. File không có `ATT` dùng XOR 16 byte kiểu cũ. World N của client là map N-1 của server.
