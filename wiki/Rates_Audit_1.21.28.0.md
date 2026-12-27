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
- Exp nền `StaticExp` (27/12, gấp 50 lần mức 10 / 100 / 1000 trước đó): Normal 500 (level 1–400), Master 5000 (400–800), Majestic 50000 (từ 800, class bậc 4). Exp là số 64 bit ở server, database và gói `9C` nên không tràn. Một con quái chỉ cho tối đa một cấp, phần exp dư bị bỏ (`gObjLevelUp`), nên level 1–200 gần như mỗi con một cấp.
- Zen (27/12): `ZenDropMultipler` 10 lên 50 (mỗi lần rơi nhiều gấp 5), `ZenExtraDropRate` 4500 lên 8500 (tỷ lệ rơi 54 % lên khoảng 86 % số quái). Zen tính từ exp gốc của quái, không theo `StaticExp`. Giữ mức này vì người mang quá 1.900.000.000 zen không mở được hộp quà (`D0:F2` mã `FD`) và túi chỉ chứa 2 tỷ.
- Đồ Excellent (27/12): khóa riêng của server `ExcItemDropMultipler = 10` trong `ItemDropRateControl.ini` nhân các dòng Excellent của `EachMonsterMapDrop`. Mọi map săn quái từ 0,10 % lên 1,00 % mỗi con (1 món mỗi 100 con). `ExcItemDropMaxRate = 20000` là trần cho mỗi loại quái; boss và map đã cao hơn trần (Kubera Mine, Abyss) giữ nguyên. Đặt `1.0` để về đúng số trong file.
- Jewel of Life (27/12): gấp đôi ở quái level 74 trở lên (`AllMonsterBag.xml`), và thêm dòng mới cho quái level 45–73 bằng mức của Bless / Soul ở đó; trước đây dưới level 74 không bao giờ rơi Life.
- Vật phẩm tăng exp cộng % với nhau rồi nhân lên exp nền (`CheckItemOptForGetExpExRenewal`), thêm `PremiumExpRangeList`. Đủ bộ khoảng 8,6 đến 10 lần. `MinExpPercent` đầu đổi 0 thành 1, vì mức 0 cộng dư 10% cho người không dùng vật phẩm.
- Exp thưởng cuối event không nhân theo `StaticExp`, nên đã nhân sẵn trong file: Blood Castle, Chaos Castle, Devil Square, Doppelganger cấp 1 x10, cấp 2 x100, cấp 3–7 x1000; Crywolf x100 (cao hơn sẽ tràn số int). Nhiệm vụ, bình exp và Arca Battle giữ mức cũ.
- Devil Square: sửa trực tiếp `ExpBonus`. Không tăng `RewardExpSettings Multiplier`, vì trong code nó nhân vào zen chứ không nhân vào exp (`SetBonus` trong `DevilSquare.cpp`).

## Lịch event so với client (2026-12-26)
Server dùng giờ của máy. Client không có lịch Blood Castle, Devil Square, Chaos Castle; nó hỏi server số phút còn lại. Lịch cố định chỉ nằm trong `Text(kor).txt` của `Lang.mpr`: Castle Siege (6551–6561), Arca Battle (6562–6573), Crywolf (6574–6575).
- Blood Castle: `CheckSync` đi theo thứ tự trong file; 3:10 đứng đầu làm mất 6 trận từ 0:10 đến 2:40. Đã xếp lại file và sắp xếp trong `CBloodCastle::Load`.
- Crywolf: thứ Hai 9:30 đổi thành 21:30. `DayOfWeek` của `CryWolf.xml` đếm từ 0 là Chủ nhật, các event khác đếm từ 1.
- Castle Siege: chu kỳ 7 ngày bắt đầu Chủ nhật, đánh thứ Bảy 20:00–21:30. Ngày bắt đầu nằm ở `MuCastle_DATA.SIEGE_START_DATE`, phải là Chủ nhật.
- `CCastleSiege::SkipFinishedCycles` (sửa thêm, dump không có): server tắt qua lúc hết chu kỳ thì nhảy sang chu kỳ mới, trước đây báo lỗi và server Siege không chạy.
- Event chỉ chạy khi GameServer nối được DataServer. Illusion Temple, Blood Castle, Devil Square, Chaos Castle, Doppelganger chạy ở server Market; Crywolf, Castle Siege, Loren Deep ở Siege; Acheron và Arca Battle ở Arca.


## Giờ boss đã kiểm (2026-12-27)
Đối chiếu log ba ngày 25-27/12 của năm GameServer: 16 lần boss tới giờ khi server đang bật, cả 16 lần ra đúng, lệch nhiều nhất 4 giây. Riêng Boss Battle Together trễ 39-90 giây, đã sửa ([GameServer_EXE](GameServer_EXE.md) lỗi 8). Trên server riêng với lịch dời lại, từng loại dưới đây cũng ra đúng giây đã hẹn.

| Boss | Giờ | Tên trong log |
| :--- | :--- | :--- |
| Red Dragon | 1:00, 3:00, 13:00, 15:00, 23:00 (5 phút) | `Red Dragon Event` |
| Skeleton King (Devias, Lorencia hoặc Noria) | 8:00, 12:00, 20:00 | `Attack Event` |
| Golden Invasion | 9:30, 16:30, 18:08 | `Eledorado Event` |
| White Wizard (Lorencia, Devias, Noria, 30 phút) | 3:30, 5:30, 7:30, 11:30, 15:30, 19:30, 23:30 | `RingAttack Event` |
| Santa | 21:56 | `XMasAttack Event` |
| Medusa (Swamp of Calmness, 60 phút) | 11:08 | `MonsterSpawnGroup` |
| Loren Deep | 20:00 | `CastleDeep Event` |
| Boss Battle Together | 20:00, chỉ bắt đầu khi có người vào từ 19:55 (cần class bậc 4) | `Boss Battle` |
| Crywolf | Chủ nhật 21:30 | `Crywolf` |

Boss đứng sẵn ở map và hồi sinh theo giờ tính từ lúc bị hạ; mở lại server thì tất cả có mặt ngay:

- **24 giờ:** Ice Queen (Devias), Gorgon (Dungeon), Balrog (Lost Tower), Hydra (Atlans), Zaikan (Tarkan), Deep Dungeon Gorgon.
- **18-24 giờ, ngẫu nhiên:** Kundun (Kalima 7), Lord Silvester (Urk Mountain), Core Magriffy (Nars), Selupan (Raklion), Lord of Ferea, Nix, God of Darkness.
- **12 giờ:** Erohim (Land of Trials), Pharaoh. **3 giờ:** Illusion of Kundun (Kalima 1-6). **1 giờ:** boss nguyên tố ở Acheron và Debenter.

## Quà event (2026-12-26)
- Quà vào Gremory Case giữ 7 ngày (`GremoryCase.xml`, tính bằng giây), trước là 1 giờ. Mỗi nhân vật chứa tối đa 50 món.
- Devil Square: đảo 5 túi quà để hạng 1 nhận đồ tốt nhất. Code dùng số hạng làm mã túi (`DevilSquareGround.cpp`).
- Hộp Ruud (sửa thêm, dump không có): `ItemBags/Event_Ruud_Box.xml`, túi event 910, gọi bằng `CBagManager::GiveRuudBox`. Nay chỉ còn Boss Battle Together cho hộp này; Blood Castle, Chaos Castle, Devil Square, Doppelganger và Illusion Temple trả Ruud trong Mastery Box (mục dưới). Mỗi lần nhận được một hộp: 80% thường, 16% hiếm, 4% 10.000 Ruud. Event mới chỉ cần gọi lại hàm này.

## Devil Square và Mastery Box làm lại (2026-12-26)

**Trạng thái:** đã thử trên server riêng; exe và dữ liệu (cả Blood Castle) đã chép vào `C:\MuServer` lúc 21:40 ngày 2026-12-26, có hiệu lực khi mở lại GameServer. Bản exe trước là `IGC.GameServer_R.exe.old2140`. Muốn quay lại thì trả cả dữ liệu và exe: túi quà mới chạy với exe cũ thì đồ Blood Angel/Dark Angel mất một phần dòng excellent (xem `GameServer_EXE.md`, mục Gremory Case).

- **Lịch:** 24 trận mỗi ngày, bắt đầu phút 40 mỗi giờ, mở cửa phút 35, đánh 20 phút. Giới hạn vào cửa 24 (`EventMapPoint.xml` và hai gói trong `VIPSystem.xml`, VIP trước là 6).
- **Giới hạn quà** (`EventMapPoint.xml`, nhóm `RewardLimit`, sửa thêm, dump không có):
  - `DailyCount="4"`: 4 trận có quà mỗi ngày, đếm theo mã máy (HWID) và theo tài khoản, bên nào hết trước thì dừng. Trận sau chỉ có exp và zen. Lưu ở `EventRewardCount.txt` trong thư mục của server chạy event (Market), khởi động lại không mất.
  - `MinPoint="100"`: dưới 100 điểm đóng góp không có quà và không mất lượt. Điểm thưởng hạng 1 (200) đã đủ một hộp, nên còn phải đánh trúng quái hoặc có điểm từ tổ đội. Dưới level 400 game không tính điểm, chỉ cần đánh trúng quái.
  - `WeekendBox="1"`: số Mastery Box nhân lên vào thứ Bảy và Chủ nhật, 1 là tắt.
- **Mastery Box:** luôn cho Ruud: Minor 1.000, Standard 2.000, Greater 3.000 (trước là 3 đến 10 Ruud ở 10-30 %). Hộp dùng chung cho mọi event nên Blood Castle và các event khác cũng hưởng. Món khác trong hộp giữ nguyên.
- **Quà theo hạng:** hạng 1 quay 2 lần, hạng 2-5 quay 1 lần; từ khu 2 mọi trận thắng thêm 4 Condor Magical Drops (khóa). Mọi món vào Gremory Case.

| Một lần quay (%) | Khu 1 | Khu 2 | Khu 3-7 |
|---|---|---|---|
| Ngọc (1/2/3/4/5/6/8 viên theo khu) | 75 | 70 | 57 |
| Giáp excellent đúng class | 20 | 14 | 12 |
| Đồ thần đúng class, option +16 | - | 8 | 8 |
| Loch's Feather | 5 | - | - |
| Condor Flame / Condor Feather | - | 5 / 3 | 2 / 2 |
| Garuda's Flame / Garuda's Feather | - | - | 2,5 / 2,5 |
| 10 Golden Sentence | - | - | 14 |

- Giáp: khu 1-2 bộ thường, khu 3 Blood Angel, khu 4-7 Dark Angel; không có đồ socket. Đồ thần là 83 món client nhận ở mix 77 (Ancient Hero's Soul) có bộ thần trên server.
- Túi quà của Devil Square và Blood Castle do `Tools/build_event_rewards.py` ghi ra. Đổi tỷ lệ trong script rồi chạy lại, không sửa tay file túi.
- **Thử trên server riêng:** 16 class x 7 khu, 1.600 trận mỗi khu, khoảng 60.800 lần quay: tỷ lệ từng loại lệch dưới 1,3 điểm %, không có món sai class, socket hay sai số lượng. Lịch đúng ở cả 1.440 phút trong ngày; 24 phép thử đếm trận và điểm đều đúng; mỗi loại hộp mở 2.000 lần, lần nào cũng đủ Ruud. Chưa thử: vào khu bằng client thật, lấy đồ ra khỏi Gremory Case qua DataServer.

## Blood Castle làm lại (2026-12-26)

- **Lịch:** 24 trận mỗi ngày, bắt đầu phút 10 mỗi giờ, mở cửa phút 5, đánh 15 phút. Không trùng Devil Square (cửa mở phút 35). Giới hạn vào cửa 24, VIP cũng 24.
- **Giới hạn quà:** dòng `Type="1"` trong `RewardLimit`, cùng luật với Devil Square: 4 trận thắng có quà mỗi ngày theo máy và tài khoản, đếm riêng với Devil Square. Người nộp vũ khí luôn được tính là có đánh.
- **Tổ đội thắng, còn sống trong thành:** 1 Jewel of Chaos, Mastery Box theo điểm (thành 2-4 một hộp, thành 5-7 hai hộp) và một phần quà:

| Phần quà | Thành 1 | Thành 2 | Thành 3-7 |
|---|---|---|---|
| Ngọc (1/2/3/4/5/6/8 viên theo thành) | 80 % | 80 % | 80 % |
| Loch's Feather | 20 % | 10 % | - |
| Condor Flame | - | 10 % | 10 % |
| Garuda's Flame | - | - | 10 % |

- **Người khác còn sống khi trận kết thúc** (cả khi hết giờ): 1 Jewel of Chaos nếu có đánh, tối đa 4 viên mỗi ngày theo máy và tài khoản, không trừ vào 4 trận thắng. Túi event 911, `Event_BloodCastle_Survivor_Reward.xml`. Trang hướng dẫn 116 của Webzen chỉ ghi người sống sót khi event kết thúc đều nhận, không nói trường hợp hết giờ.
- **Chết trong thành:** không có quà, như bản gốc (`FixUsersPlayStateWin`).
- `CoinAddBC` / `CoinAddDS` (`CashShop.ini`, đang tắt) nay chỉ trả ở trận có quà, để mở lại cũng không cày được.
- **Thử trên server riêng:** 1.600 trận mỗi thành, 8.000 phần quà mỗi thành, tỷ lệ lệch không quá 0,5 điểm %; lịch đúng cả 1.440 phút; 21 phép thử về điểm, đếm trận, người sống sót và hết giờ đều đúng. Chưa thử bằng client thật.
