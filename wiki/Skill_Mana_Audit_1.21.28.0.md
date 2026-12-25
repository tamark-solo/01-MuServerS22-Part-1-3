# Kiểm tra mana và hệ thống kỹ năng nhân vật (client 1.21.28.0)

- **Ngày:** 2026-12-25. Phân tích tĩnh mã nguồn, dữ liệu và `MuClient/unpacked_main.exe`; chưa đo trực tiếp trong game.
- **Báo lỗi:** dùng kỹ năng không thấy mất mana. Nhân vật thử: `Tester`, Alchemist, 84 mana, kỹ năng tấn công duy nhất là Magical Shot (240).

## Kết luận

Không tìm thấy lỗi trừ mana. Magical Shot tốn 1 mana mỗi phát, còn mana tự hồi 3,7% mức tối đa mỗi 3 giây (`CCharacterStatInfo::GetManaRecovery`), tức khoảng 3,1 mana với 84 mana. Lên level cũng nạp đầy mana.

Mô phỏng 60 giây với 84 mana, bắt đầu đầy:

| Mana mỗi phát | Phát/giây | Mana thấp nhất |
| :--- | :--- | :--- |
| 1 | 0,8 đến 1 | 81 |
| 1 | 1,5 | 51 |
| 1 | 2 | 21 |
| 10 | 1 | 0 (hết sau khoảng 14 phát) |

## Đường trừ mana

| Bước | Nơi | Kết quả |
| :--- | :--- | :--- |
| Kỹ năng có mục tiêu | `CObjUseSkill::UseSkill(aIndex, aTargetIndex, lpMagic)` | Trừ khi `RunningSkill` trả về 1; mọi nhánh kỹ năng đều trả về 1 |
| Kỹ năng diện rộng | `CObjUseSkill::UseSkill(..., x, y, dir, ...)` | Trừ trước khi chạy kỹ năng |
| Teleport, Teleport Ally | `protocol.cpp`, `gObjMagicManaUse` | Có trừ |
| Nova (58, 392) | `user.cpp`, trừ dần 20% mỗi nhịp | Có trừ |
| Gói `C1:27` | `GCManaSend`, 16 byte, `iMana` ở `+0x08`, `iBP` ở `+0x0C` | Khớp `PMSG_MANA_RECV` của `IGC.dll` |
| Hồi thêm khi đứng yên (level tối đa 100) | `gProcessAutoRecuperation` | `ObjAttack.cpp` đặt lại bộ đếm mỗi lần đánh, nên không bù mana khi đang đánh |

## Địa chỉ trong `main.exe` 1.21.28.0

| Địa chỉ | Nội dung |
| :--- | :--- |
| `0x0102B232` | Hàm nhận `C1:27`; `0xFF` = hiện tại, `0xFE` = tối đa, giá trị khác là ô item |
| `0x0102B32C` | Khối `0xFE` cho master, `IGC.dll` xoá `0x59` byte, kết thúc đúng ở `0x0102B385` |
| `0x009DA388` | Cập nhật HP/MP cho giao diện Lua (`setHPMP`), `IGC.dll` thay bằng `CCharacterInfo::UpdateHPMP` |
| `CHARACTER_ATTRIBUTE` | `+0x68` HP, `+0x6C` MP, `+0x70` HP tối đa, `+0x74` MP tối đa, `+0x78`/`+0x7C` SD, `+0x80`/`+0x84` AG; master: `+0x40` đến `+0x4C` |

Khoá Lua (`hp`, `maxHp`, `mp`, `maxMp`, `Shield`, `ShieldMax`, `SkillMana`, `SkillManaMax`) khớp với mã nguồn DLL.

## Các kiểm tra khác

- `ManaUsage` 550/550, `BPUsage` 365/365, `Distance` 470/470, `Delay` 156/156, `Damage` 736/736, yêu cầu level/chỉ số và 16 cột class: server khớp client (`Lang.mpr`).
- Không có kỹ năng nào được bộ điều phối của server xử lý mà tốn 0 mana và 0 AG.
- Kỹ năng chủ động không có nhánh xử lý riêng đã được xem lại: phép diện rộng và các bản Mastery đánh qua `CGBeattackRecv`; 210 đến 213 thuộc Illusion Temple; 298 thuộc Blessing Box; 708 đến 710 không nằm trong cây kỹ năng.
- Mọi ID kỹ năng trong `SkillTreeData_3rd`, `SkillTreeData_4th`, `SkillTreeSideOption_4th` và `SkillRequire` đều có trong `SkillList.xml`.

## Chưa kiểm tra

- Hiệu ứng hình ảnh của từng kỹ năng, và cảm giác khi chơi thật của các class khác Alchemist.
