# Đối chiếu exp, đồ rơi, event với Webzen (2026-12-26)

Nguồn chính: `https://muonline.webzen.com/en/gameinfo/guide/detail/<số>`. Không tìm thấy trang nào của Webzen công bố tỷ lệ rơi, nên tỷ lệ chỉ dựa theo bộ server.

## Đã khớp
- Exp một mình: `FormulaData.xml` nhóm Exp cho đúng 19/22 dòng của bảng "New EXP" (trang 45). `CalcType=0`, `StaticExp=1.0`.
- Giờ Blood Castle, Devil Square (127), Boss Battle Together (305), ngày Acheron Guardian (143).

## Đã sửa
| Chỗ | Trước | Sau | Nguồn |
| :--- | :--- | :--- | :--- |
| `ExpSystem.xml` PartyRegAddExp 2–5 | 1.3 / 1.6 / 1.9 / 2.2 | 1.02 / 1.03 / 1.04 / 1.05 | trang 45 |
| `ExpSystem.xml` PartySetAddExp 3–5 | 1.7 / 2.05 / 2.4 | 1.05 / 1.06 / 1.07 | trang 45 |
| `Events/BonusEvent.xml` | bật, 8 giờ mỗi ngày, +1.5 exp | tắt | không có trong hướng dẫn |
| `ItemDropRateControl.ini` Luck / Skill / Exc Luck / Exc Skill | 50 / 50 / 50 / 50 | 4 / 6 / 1 / 100 | mặc định trong GameServer gốc (`14043FC35`) |
| Hộp Kundun của Golden Titan / Lizard King / Tantalos | +1 / +2 / +3 | +2 / +4 / +5 | trang 128 |
| `MonsterMap_(137)` | mã quái của map 136 | 905–907 | trang 406 |
| `MonsterMap_(138)` | trống | giáp Apocalypse, mảnh bùa Brilliant | trang 409 |
| `MonsterMap_(145)` | trống | giáp Imperial, đá Imperial, Temple Guard Soul | trang 423 |
| `MonsterMap_(122)` | mã quái của Kubera Mine | 786–789, giáp Excellent Soul | muonlinefanz.com (nguồn người chơi) |
| `MonsterMap_(146)` | trống | giáp Imperial, đá Imperial, Socket Necklace; Elite thêm Harmony, Garuda's Flame, Uriel's Feather | muonline.eu/topic/84 (nguồn người chơi) |
| Dead Porter (816), map 123–127 | không có danh sách | như các quái khác của mỏ | theo map |
| `MonsterMap_(142)` | giáp Apocalypse | giáp Lightning | trang 394 |
| Quái Elite map 132, 133, 134, 136, 137 | chỉ có đồ hằng tuần | thêm đồ chung của map, Jewel of Harmony, Garuda's Flame | trang 401, 404, 407 |

Tỷ lệ tự chọn vì không có số gốc: Harmony 50000, Garuda's Flame 5000, Uriel's Feather 5000, Temple Guard Soul 1000 (trên 1000000). Các tỷ lệ còn lại lấy theo map 140 và 144.
Ability Crystal nằm ở `ItemDrop_Character.xml`; đồ hằng tuần của quái Elite nằm ở `ItemDrop_Realm.xml`.

## Chưa sửa
- Kubera Mine đến Kanturu Underground (123–137): khoảng 1 món Excellent mỗi 12 con, không có số gốc để so.

## Mức đang dùng (chủ server chọn, dễ hơn Webzen)
- Exp tổ đội trả về mức của bộ server: 1.3 / 1.6 / 1.9 / 2.2; 3 class khác nhau 1.7 / 2.05 / 2.4.
- Luck / Skill đồ thường 20 / 20, Luck đồ Excellent 10.
- Giờ vàng vẫn tắt. Hộp Kundun và đồ của map giữ theo bảng trên.
- Exp nền `StaticExp`: Normal 10 (level 1–400), Master 100 (400–800), Majestic 1000 (từ 800, class bậc 4).
- Vật phẩm tăng exp cộng % với nhau rồi nhân lên exp nền (`CheckItemOptForGetExpExRenewal`), thêm `PremiumExpRangeList`. Đủ bộ khoảng 8,6 đến 10 lần. `MinExpPercent` đầu đổi 0 thành 1, vì mức 0 cộng dư 10% cho người không dùng vật phẩm.
- Exp thưởng cuối event không nhân theo `StaticExp`, nên đã nhân sẵn trong file: Blood Castle, Chaos Castle, Devil Square, Doppelganger cấp 1 x10, cấp 2 x100, cấp 3–7 x1000; Crywolf x100 (cao hơn sẽ tràn số int). Nhiệm vụ, bình exp và Arca Battle giữ mức cũ.
- Devil Square: sửa trực tiếp `ExpBonus`. Không tăng `RewardExpSettings Multiplier`, vì trong code nó nhân vào zen chứ không nhân vào exp (`SetBonus` trong `DevilSquare.cpp`).
