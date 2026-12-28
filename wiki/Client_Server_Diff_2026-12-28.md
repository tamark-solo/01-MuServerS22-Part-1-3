# Client Webzen 1.21.28.0 và server: còn khác nhau gì (2026-12-28)

So tĩnh giữa `MuClient/Data` (`Lang.mpr`, `Data/Local/*.bmd`, `World*/*.att`), `unpacked_main.exe` và `MuServer/Data`, `zSources/GameServer`. Bảng dưới là các chỗ chưa sửa. Các lần so trước: [Feature_Coverage](Feature_Coverage_1.21.28.0.md), [Opcode_Audit](Opcode_Audit_1.21.28.0.md), [Client_ID_Audit](Client_ID_Audit_1.21.28.0.md).

## Còn khác

| Mức | Chỗ | Client | Server | File |
| :--- | :--- | :--- | :--- | :--- |
| Cao | Lệnh của chủ guild trên bản đồ Castle Siege | Gửi `DF:09` (`0x00CC1729`, 4 byte dữ liệu) | Dịch thành `43:02`, không có `case`, nên bỏ qua | `protocol.cpp`, `case C2S_CASTLESIEGE` |
| Cao | Kho X-Shop, xác nhận trên món (`D2:0A`) | Có nút | Không có xử lý | mục C của [Feature_Coverage](Feature_Coverage_1.21.28.0.md) |
| Vừa, cần chủ server chọn | Swell Life (48, 356, 360, 363) | `Duration` 3.600.000 (1 giờ) | `Energy / 10 + 60` giây | `Scripts/Skills/DarkKnight.lua`, `Slayer.lua`. Bộ dữ liệu server cũ (`35fa90b00`) cũng ghi 3.600.000, bản Part 1-3 đổi về 0; code server không đọc cột này. Không tìm thấy thông báo của Webzen về thời gian này |
| Vừa | Speed Server Plus: nhận thưởng (`10:02`) | Có cửa sổ | Có `SpeedServerPlus.xml` (tắt), không có code đọc | mục C của Feature_Coverage |
| Nhẹ | Boss God of Darkness (794, 924), Swamp Monster (790), Pet of Swamp (791, 792), Water Monster (793), Evomon (681, 690), Cent (763) | `monsterskill.bmd`: 3-8 chiêu | 1-6 chiêu | `Monsters/Skills/Monster_Skill.xml`; dump server cũng vậy với 791, 792 |
| Nhẹ | Devias: 74 ô | Tường | Đi được, vùng an toàn | `02_Devias.att` |
| Nhẹ | Nixies Lake: 18 ô quanh (20-23, 231-236) | Đi được | Tường | `113_NixieLake.att` |
| Nhẹ | 10 Talisman of Ascension (19,190)-(19,199) | Có | Không có trong `ItemList.xml`; gói X-Shop 9918 không bán | |
| Nhẹ | Pharaoh (2499), map 199 | Không có tên | Có quái | map riêng của IGC |
| Cố ý | Số bình máu mỗi ô | 3 | 50 | xem Feature_Coverage mục D |

## Đã sửa (28/12, chiều)

Đã thử trên server riêng. Cài lên `C:\MuServer` 28/12 14:03 (có tác dụng từ lần mở server sau đó); client phát hành bản `20261228140315`.

| Chỗ | Trước | Nay | Đã thử |
| :--- | :--- | :--- | :--- |
| Địa hình Arena (map 6), `Map/MapList.xml` | `06_Arena.att` (bản IGC sửa cho Last Man Standing): từ chỗ dịch chuyển tới chỉ đi được 375 ô | `06_Arena_Org.att`, trùng client: 8.895 ô. Sân bóng 588 ô, NPC và khu an toàn không đổi | 4 bot: bản cũ bị kéo lại ở (64, 133), log `Can not Move Position Attr[8]`; bản mới đi qua lối bắc tới (48, 57) và quay về, 0 lần bị kéo |
| Helper Plus, 10 bãi Tormenta Island, `MuHelper.xml` | Khung lệch 1-4 ô, điểm vào lệch tới 9 ô | Theo `MapSearchInfo.txt` | 350/350 bãi trùng client; mọi điểm của map 141 đi tới được từ cổng; server nạp đủ 350 bãi. Chưa chạy Helper Plus thật |
| Mê cung tầng 21, 31, `LabyrinthOfDimension.xml` (chỉ có ở server) | `HP` và `Level` 2.0 và 3.0 | 3.0 và 4.0, giữa 2.9 / 3.1 và 3.9 / 4.1 | 2 bot vào mê cung và sang khu khác bình thường; chưa lên tới tầng 21. `ReBalanceMonster` nhân `HP` vào máu quái, `Level` không có code đọc |
| Custom Rank, `Plugins/CustomRank.xml` | Server bật, client tắt | Tắt cả hai. Đây là tính năng của IGC (biểu tượng theo cấp VIP), không phải của Webzen | Bot vào game bình thường |
| 12 câu trong `Text(kor).txt` của `Lang.mpr` | `%d`/`%s` khác bản gốc Webzen | Cùng ký hiệu với bản gốc | Client mở tới màn hình chọn server; 144 file còn lại trong gói không đổi |

- Muốn bật Last Man Standing thì phải đổi lại `06_Arena.att`: 10 phòng của event chỉ có trên bản đó, còn trong client chỗ ấy là tường.
- 6 câu có dùng trong `main.exe`: 1783, 2036, 2331, 2384, 2921, 4341. 6 câu không thấy chỗ dùng: 2584, 2867, 3319, 3320, 3759, 3760.
- Câu 1 có `%s` thừa so với bản Hàn nhưng `0x00FCF40A` có truyền tên tài khoản: đúng, giữ nguyên.

## Khớp

- **Địa hình:** 83 file `.att` của server đang dùng so từng ô với client (tường, vùng an toàn): chỉ Arena (đã sửa), Devias, Nixies Lake lệch ở chỗ đi tới được; Red Smoke Icarus lệch 551 ô ở rìa bản đồ.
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
