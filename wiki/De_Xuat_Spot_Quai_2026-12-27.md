# Đề xuất spot farm trên các bản đồ (2026-12-27)

**Trạng thái: chờ chủ server duyệt, chưa sửa file nào.**

## Client Webzen 1.21.28 có ghi spot không

Có, ở hai bảng trong `MuClient/Data/Lang.mpr` (client không ghi số lượng quái, chỉ ghi vị trí):

| Bảng | Nội dung | Số bãi |
| :--- | :--- | ---: |
| `GuideQuest.txt` | Nhiệm vụ hướng dẫn: loại quái cần săn, bản đồ và toạ độ bãi, từ Lorencia tới Raklion | 80 |
| `MapSearchInfo.txt` | "Hunting Grounds" của Helper Plus: mỗi bản đồ từ Debenter trở lên có 5 khu chính và 5 khu phụ, mỗi khu một thuộc tính nguyên tố, kèm khung toạ độ và điểm bắt đầu săn | 350 |

- Cột của `MapSearchInfo.txt`: số thứ tự, vùng, bản đồ, loại (0 chính, 1 phụ), nguyên tố (1 lửa, 2 nước, 3 đất, 4 gió, 5 tối), khung X1 Y1 X2 Y2, điểm buff, cửa vào, điểm bắt đầu săn, điểm đổi kênh, cổng tới bãi, cổng về an toàn. `MuServer/Data/MuHelper.xml` `HuntAreaInfo` dùng đúng các cột này.
- `minimap.bmd` và `World*/Minimap.bmd` chỉ có NPC và cổng.

## Server đang thế nào

- Bãi của `GuideQuest`: server đã đặt sẵn quái đúng chỗ, thường 5 con mỗi bãi trong ô 7x7.
- Bãi của Helper Plus: thưa, thường 2 đến 5 con trong khung 15x18. Riêng Arenil Temple có 8 con mỗi bãi (355 con chia 61 cụm), là bản đồ dày nhất.
- Kardamahal Underground Temple (143): client có 10 bãi, cổng vào có, nhưng `MonsterSpawn.xml` không có con quái nào. Quái của bản đồ đã có trong `MonsterList.xml` (963-968, level 950-960).
- Nguyên tố của quái khớp với khu trong client ở 260 trên 316 khu có quái; lệch nhiều nhất ở Volcano Ignis (10) và Debenter (9).
- Quái ở các bãi này hồi sinh sau 5 đến 15 giây, đa số 8 đến 10 giây.

## Đề xuất

Mỗi bãi thành một cụm quái cùng loại trong ô 7x7, đặt trên nền đi được và ngoài khu an toàn. Quái rải rác hiện có giữ nguyên.

| Mức | Bãi GuideQuest | Bãi Helper Plus và bản đồ khác | Thêm |
| :--- | ---: | ---: | ---: |
| Nhẹ | 8 con | 6 con | 1606 |
| **Vừa (đề xuất)** | 10 con | 8 con | 2497 |
| Dày | 15 con | 12 con | 4416 |

- Mức vừa: 10 con hồi sau 10 giây đủ cho một người hoặc một party đánh liên tục tại chỗ; 8 con bằng mật độ của Arenil Temple.
- Server Regular đang có 15356 quái, giới hạn `MonsterCount` là 20.000. Mức vừa lên khoảng 17821, nên nâng giới hạn lên 22.000 để còn chỗ cho quái event; mức dày cần 25.000.
- Nhiều quái hơn thì exp, zen, ngọc và đồ mỗi giờ cũng tăng theo, cộng với exp x50 đang bật.
- Bảy bản đồ client không ghi bãi (Icarus, Kanturu Relics, Karutan 2, Vulcanus, Swamp of Calmness, Crywolf; Acheron chỉ có một điểm gợi ý): lấy chỗ quái đang đứng dày nhất.
- Không thêm ở Kalima, Balgass, Land of Trials (cần vé, event hoặc guild).
- Kardamahal (nếu bạn đồng ý): 10 bãi x 8 con Devil Sword / Scythe / Sorcerer theo toạ độ client, cộng quái rải trên đường đi.

## Từng bản đồ (mức vừa)

| Bản đồ | Nguồn | Spot | Level quái | Đang có mỗi spot | Thêm | Quái trên bản đồ |
| :--- | :--- | ---: | :--- | ---: | ---: | :--- |
| Lorencia (0) | GuideQuest | 7 | 2-19 | 5-6 | 34 | 332 → 366 |
| Noria (3) | GuideQuest | 7 | 2-16 | 5-6 | 34 | 435 → 469 |
| Elbeland (51) | GuideQuest | 7 | 2-48 | 0-10 | 30 | 286 → 316 |
| Devias (2) | GuideQuest | 8 | 20-36 | 5-5 | 40 | 350 → 390 |
| Dungeon (1) | GuideQuest | 11 | 19-48 | 1-6 | 58 | 412 → 470 |
| Lost Tower (4) | GuideQuest | 7 | 47-64 | 0-6 | 39 | 501 → 540 |
| Atlans (7) | GuideQuest | 6 | 43-70 | 5-6 | 26 | 364 → 390 |
| Tarkan (8) | GuideQuest | 5 | 72-84 | 5-6 | 23 | 295 → 318 |
| Aida (33) | GuideQuest | 4 | 72-84 | 5-6 | 18 | 288 → 306 |
| Kanturu (37) | GuideQuest | 8 | 80-105 | 5-8 | 34 | 265 → 299 |
| Karutan 1 (80) | GuideQuest | 5 | 99-114 | 5-7 | 22 | 168 → 190 |
| Raklion (57) | GuideQuest | 5 | 102-148 | 5-8 | 19 | 189 → 208 |
| Debenter (95) | Helper Plus | 10 | 105-109 | 1-7 | 55 | 205 → 260 |
| Urk Montain 1 (100) | Helper Plus | 10 | 115 | 1-7 | 43 | 248 → 291 |
| Nars (110) | Helper Plus | 10 | 116-120 | 1-5 | 50 | 209 → 259 |
| Ferea (112) | Helper Plus | 10 | 121 | 2-6 | 41 | 371 → 412 |
| Nixie Lake (113) | Helper Plus | 10 | 192-194 | 2-6 | 34 | 289 → 323 |
| Old Kethotum (135) | Helper Plus | 10 | 195 | 0-3 | 59 | 190 → 249 |
| DeepDungeon 1 (116) | Helper Plus | 10 | 170 | 1-3 | 63 | 340 → 403 |
| DeepDungeon 2 (117) | Helper Plus | 10 | 170-230 | 1-1 | 70 | 297 → 367 |
| DeepDungeon 3 (118) | Helper Plus | 10 | 200-230 | 1-2 | 66 | 330 → 396 |
| DeepDungeon 4 (119) | Helper Plus | 10 | 250-275 | 0-2 | 69 | 272 → 341 |
| DeepDungeon 5 (120) | Helper Plus | 10 | 275 | 0-1 | 71 | 637 → 708 |
| Swamp Of Darkness (122) | Helper Plus | 10 | 275 | 0-7 | 70 | 422 → 492 |
| Kubera Mine Area 1 (123) | Helper Plus | 4 | 380-400 | 1-4 | 22 | 96 → 118 |
| Kubera Mine Area 2 (124) | Helper Plus | 4 | 380-400 | 1-4 | 22 | 96 → 118 |
| Kubera Mine Area 3 (125) | Helper Plus | 4 | 380-400 | 1-4 | 22 | 96 → 118 |
| Kubera Mine Area 4 (126) | Helper Plus | 4 | 380-400 | 1-4 | 22 | 96 → 118 |
| Kubera Mine Area 5 (127) | Helper Plus | 4 | 380-400 | 1-4 | 22 | 96 → 118 |
| Abyss Of Atlas 1 (128) | Helper Plus | 10 | 410 | 1-3 | 60 | 341 → 401 |
| Abyss Of Atlas 2 (129) | Helper Plus | 10 | 430 | 0-2 | 68 | 294 → 362 |
| Abyss Of Atlas 3 (130) | Helper Plus | 10 | 460 | 0-4 | 54 | 434 → 488 |
| Scorched Canyon (131) | Helper Plus | 39 | 470-480 | 1-4 | 226 | 412 → 638 |
| Red Smoke Icarus (132) | Helper Plus | 10 | 490-500 | 1-4 | 50 | 437 → 487 |
| Arenil Temple (133) | Helper Plus | 9 | 520-530 | 0-9 | 8 | 386 → 394 |
| Ashy Aida (134) | Helper Plus | 10 | 555-560 | 2-5 | 50 | 262 → 312 |
| Blaze Kethotum (136) | Helper Plus | 10 | 650-660 | 1-3 | 60 | 254 → 314 |
| Kanturu Undergrounds (137) | Helper Plus | 10 | 615-620 | 1-4 | 58 | 418 → 476 |
| Volcano Ignis (138) | Helper Plus | 10 | 750 | 0-4 | 62 | 234 → 296 |
| Bloody Tarkan (140) | Helper Plus | 10 | 800-810 | 1-4 | 54 | 375 → 429 |
| Tormenta Island (141) | Helper Plus | 10 | 850 | 1-3 | 59 | 403 → 462 |
| Twisted Karutan (142) | Helper Plus | 10 | 900 | 2-4 | 48 | 380 → 428 |
| Swamp of Destruction (144) | Helper Plus | 10 | 1000 | 1-3 | 62 | 299 → 361 |
| Aquilas Temple (145) | Helper Plus | 10 | 1150 | 2-6 | 43 | 175 → 218 |
| Raklion of Oblivion (146) | Helper Plus | 10 | 1100 | 1-4 | 50 | 243 → 293 |
| Arcana Archive (147) | Helper Plus | 10 | 1150 | 1-8 | 38 | 250 → 288 |
| Icarus (10) | server | 5 | 75-96 | 1-1 | 35 | 81 → 116 |
| Kanturu Ruins (38) | server | 5 | 117-119 | 1-7 | 27 | 99 → 126 |
| Karutan 2 (81) | server | 5 | 105-117 | 1-7 | 26 | 149 → 175 |
| Vulcanus (63) | server | 6 | 90-111 | 1-1 | 42 | 265 → 307 |
| Swamp Of Calmness (56) | server | 6 | 95-107 | 1-2 | 40 | 282 → 322 |
| Acheron (91) | server | 10 | 88-103 | 1-2 | 67 | 268 → 335 |
| Crywolf (34) | server | 5 | 97-123 | 1-2 | 32 | 174 → 206 |

## Toạ độ từng spot (mức vừa)

Đọc là: quái (x, y) số con đang có → sẽ có.

**Lorencia (0):** Spider (193, 126) 6 → 10; Bull Fighter (179, 55) 5 → 10; Giant (42, 52) 5 → 10; Elite Bull Fighter (34, 98) 5 → 10; Hound (63, 195) 5 → 10; Skeleton (118, 207) 5 → 10; Lich (166, 225) 5 → 10.

**Noria (3):** Spider (164, 80) 5 → 10; Chain Scorpion (136, 79) 5 → 10; Beetle Monster (102, 83) 5 → 10; Hunter (106, 37) 6 → 10; Elite Goblin (81, 116) 5 → 10; Forest Monster (134, 208) 5 → 10; Agon (229, 224) 5 → 10.

**Elbeland (51):** Spider (118, 222) 0 → 10; Polluted Butterfly (132, 212) 8 → 10; Strange Rabbit (126, 192) 5 → 10; Hideous Rabbit (142, 144) 7 → 10; Werewolf (78, 58) 10 → 10; Totem Golem (192, 149) 5 → 10; Captain Grizzly (215, 43) 5 → 10.

**Devias (2):** Worm (217, 87) 5 → 10; Hommerd (208, 118) 5 → 10; Ice Monster (166, 116) 5 → 10; Assassin (122, 27) 5 → 10; Yeti (114, 71) 5 → 10; Elite Yeti (53, 64) 5 → 10; Yeti (102, 164) 5 → 10; Hommerd (47, 209) 5 → 10.

**Dungeon (1):** Skeleton (101, 219) 6 → 10; Larva (84, 191) 5 → 10; Cyclops (51, 233) 6 → 10; Ghost (50, 155) 5 → 10; Hellhound (175, 119) 6 → 10; Skeleton Archer (131, 118) 5 → 10; Hell Spider (116, 75) 6 → 10; Chief Skeleton Warrior (225, 89) 1 → 10; Thunder Lich (235, 15) 6 → 10; Poison Bull Fighter (117, 31) 5 → 10; Dark Knight (30, 116) 1 → 10.

**Lost Tower (4):** Shadow (211, 96) 6 → 10; Poison Shadow (201, 35) 6 → 10; Cursed Wizard (212, 245) 1 → 10; Death Cow (118, 230) 6 → 10; Devil (107, 106) 0 → 10; Death Knight (115, 28) 6 → 10; Death Gorgon (30, 33) 6 → 10.

**Atlans (7):** Bahamut (23, 44) 6 → 10; Vepar (33, 70) 6 → 10; Valkyrie (32, 112) 6 → 10; Great Bahamut (236, 35) 5 → 10; Silver Valkyrie (78, 145) 6 → 10; Lizard King (162, 154) 5 → 10.

**Tarkan (8):** Mutant (179, 111) 6 → 10; Bloody Wolf (133, 93) 6 → 10; Iron Wheel (60, 83) 5 → 10; Tantalus (28, 114) 5 → 10; Beam Knight (93, 188) 5 → 10.

**Aida (33):** Death Tree (140, 21) 5 → 10; Forest Orc (165, 16) 6 → 10; Death Rider (212, 60) 6 → 10; Blue Golem (230, 144) 5 → 10.

**Kanturu (37):** Splinter Wolf (51, 231) 5 → 10; Iron Rider (197, 194) 5 → 10; Satyros (230, 85) 6 → 10; Blade Hunter (206, 38) 8 → 10; Berserker (165, 36) 6 → 10; Kentauros (115, 59) 5 → 10; Genocider (60, 45) 5 → 10; Gigantis (85, 24) 6 → 10.

**Karutan 1 (80):** Venomous Chain Scorpion (143, 74) 5 → 10; Bone Scorpion (183, 108) 5 → 10; Orcus (191, 155) 6 → 10; Crypos (70, 174) 5 → 10; Crypta (35, 132) 7 → 10.

**Raklion (57):** Ice Walker (182, 204) 8 → 10; Ice Giant (122, 181) 6 → 10; Iron Knight (191, 137) 6 → 10; Dark Coolutin (83, 116) 6 → 10; Dark Iron Knight (39, 87) 5 → 10.

**Debenter (95):** Debenter Devil Fairy Lửa (190, 98) 2 → 8; Debenter Elemental Beast Nước (239, 83) 2 → 8; Debenter Elemental Knight Đất (242, 39) 1 → 8; Debenter Devil Fairy Gió (60, 12) 7 → 8; Debenter Devil Fairy Tối (118, 10) 2 → 8; Debenter Devil Fairy Lửa (33, 60) 1 → 8; Debenter Devil Fairy Nước (27, 25) 1 → 8; Debenter Devil Fairy Đất (84, 61) 1 → 8; Debenter Devil Fairy Gió (224, 15) 5 → 8; Debenter Devil Fairy Tối (204, 14) 3 → 8.

**Urk Montain 1 (100):** Uruk Devil Fairy Lửa (96, 70) 3 → 8; Uruk Devil Fairy Nước (76, 131) 3 → 8; Uruk Devil Fairy Đất (213, 217) 7 → 8; Uruk Devil Fairy Gió (165, 55) 2 → 8; Uruk Devil Fairy Tối (207, 114) 2 → 8; Uruk Devil Fairy Lửa (85, 94) 1 → 8; Uruk Devil Fairy Nước (107, 199) 7 → 8; Uruk Devil Fairy Đất (180, 192) 7 → 8; Uruk Devil Fairy Gió (164, 82) 3 → 8; Uruk Devil Fairy Tối (202, 133) 2 → 8.

**Nars (110):** Nars Elemental Knight Lửa (87, 34) 3 → 8; Nars Devil Fairy Nước (79, 230) 3 → 8; Nars Elemental Knight Đất (129, 197) 3 → 8; Nars Elemental Beast Gió (227, 32) 2 → 8; Nars Devil Fairy Tối (119, 86) 3 → 8; Nars Elemental Beast Lửa (94, 11) 3 → 8; Nars Elemental Knight Nước (17, 133) 3 → 8; Nars Elemental Beast Đất (120, 234) 5 → 8; Nars Devil Fairy Gió (217, 106) 4 → 8; Nars Elemental Beast Tối (130, 61) 1 → 8.

**Ferea (112):** Ferea Knight Lửa (184, 216) 3 → 8; Ferea Knight Nước (15, 237) 5 → 8; Ferea Knight Đất (213, 60) 6 → 8; Ferea Knight Gió (185, 73) 4 → 8; Ferea Knight Tối (24, 56) 4 → 8; Ferea Knight Lửa (171, 193) 2 → 8; Ferea Knight Nước (31, 181) 4 → 8; Ferea Knight Đất (142, 19) 5 → 8; Ferea Knight Gió (141, 142) 4 → 8; Ferea Knight Tối (119, 19) 2 → 8.

**Nixie Lake (113):** Bass Lửa (56, 16) 6 → 8; Bass Nước (200, 99) 4 → 8; Vasuki Đất (136, 156) 4 → 8; Bass Gió (232, 130) 4 → 8; Bass Tối (144, 14) 6 → 8; Bass Lửa (18, 22) 6 → 8; Bass Nước (230, 14) 6 → 8; Paraca Đất (78, 236) 2 → 8; Bass Gió (181, 216) 4 → 8; Bass Tối (197, 20) 4 → 8.

**Old Kethotum (135):** Old Crimson Minos Lửa (232, 144) 0 → 8; Old Crimson Minos Nước (37, 11) 1 → 8; Old Crimson Lycan Đất (237, 16) 3 → 8; Old Crimson Minos Gió (16, 133) 3 → 8; Old Crimson Harpy Tối (59, 206) 3 → 8; Old Crimson Lycan Lửa (219, 189) 3 → 8; Old Crimson Lycan Nước (12, 67) 2 → 8; Old Crimson Lycan Đất (231, 63) 2 → 8; Old Crimson Lycan Gió (13, 102) 2 → 8; Old Crimson Minos Tối (18, 210) 2 → 8.

**DeepDungeon 1 (116):** Deep Dungeon Skeleton Warrior Lửa (48, 185) 3 → 8; Deep Dungeon Skeleton Warrior Nước (20, 231) 1 → 8; Deep Dungeon Cyclops Đất (98, 242) 1 → 8; Deep Dungeon Skeleton Warrior Gió (214, 214) 2 → 8; Deep Dungeon Skeleton Warrior Tối (241, 165) 1 → 8; Deep Dungeon Larva Lửa (9, 173) 2 → 8; Deep Dungeon Skeleton Warrior Nước (81, 215) 3 → 8; Deep Dungeon Cyclops Đất (164, 240) 1 → 8; Deep Dungeon Skeleton Warrior Gió (240, 225) 2 → 8; Deep Dungeon Cyclops Tối (239, 179) 1 → 8.

**DeepDungeon 2 (117):** Deep Dungeon Cyclops Lửa (13, 105) 1 → 8; Deep Dungeon Chief Skeleton Archer Nước (73, 27) 1 → 8; Deep Dungeon Chief Skeleton Archer Đất (143, 55) 1 → 8; Deep Dungeon Chief Skeleton Archer Gió (167, 24) 1 → 8; Deep Dungeon Cyclops Tối (223, 119) 1 → 8; Deep Dungeon Cyclops Lửa (53, 126) 1 → 8; Deep Dungeon Cyclops Nước (55, 10) 1 → 8; Deep Dungeon Cyclops Đất (136, 17) 1 → 8; Deep Dungeon Chief Skeleton Archer Gió (202, 51) 1 → 8; Deep Dungeon Cyclops Tối (218, 92) 1 → 8.

**DeepDungeon 3 (118):** Deep Dungeon Hellhound Lửa (43, 51) 2 → 8; Deep Dungeon Hellhound Nước (9, 141) 1 → 8; Deep Dungeon Chief Skeleton Archer Đất (31, 228) 1 → 8; Deep Dungeon Hellhound Gió (69, 245) 1 → 8; Deep Dungeon Hellhound Tối (164, 158) 1 → 8; Deep Dungeon Chief Skeleton Archer Lửa (65, 54) 1 → 8; Deep Dungeon Hellhound Nước (40, 89) 2 → 8; Deep Dungeon Hellhound Đất (18, 174) 2 → 8; Deep Dungeon Chief Skeleton Archer Gió (168, 241) 2 → 8; Deep Dungeon Chief Skeleton Archer Tối (177, 202) 1 → 8.

**DeepDungeon 4 (119):** Deep Dungeon Chief Skeleton Lửa (4, 17) 0 → 8; Deep Dungeon Thunder Lich Nước (151, 27) 1 → 8; Deep Dungeon Chief Skeleton Đất (232, 18) 2 → 8; Deep Dungeon Thunder Lich Gió (238, 95) 1 → 8; Deep Dungeon Thunder Lich Tối (242, 184) 1 → 8; Deep Dungeon Chief Skeleton Lửa (102, 25) 2 → 8; Deep Dungeon Thunder Lich Nước (183, 15) 1 → 8; Deep Dungeon Thunder Lich Đất (183, 97) 1 → 8; Deep Dungeon Chief Skeleton Gió (201, 122) 1 → 8; Deep Dungeon Chief Skeleton Tối (183, 153) 1 → 8.

**DeepDungeon 5 (120):** Deep Dungeon Dark Knight Lửa (37, 11) 0 → 8; Deep Dungeon Dark Knight Nước (21, 220) 1 → 8; Deep Dungeon Dark Knight Đất (120, 17) 1 → 8; Deep Dungeon Dark Knight Gió (175, 208) 1 → 8; Deep Dungeon Thunder Lich Tối (243, 104) 1 → 8; Deep Dungeon Thunder Lich Lửa (111, 67) 1 → 8; Deep Dungeon Dark Knight Nước (68, 199) 1 → 8; Deep Dungeon Dark Knight Đất (150, 76) 1 → 8; Deep Dungeon Dark Knight Gió (194, 210) 1 → 8; Deep Dungeon Dark Knight Tối (179, 101) 1 → 8.

**Swamp Of Darkness (122):** Swamp Ent Lửa (75, 222) 0 → 8; Mutantile Nước (220, 22) 1 → 8; Swamp Wizard Đất (91, 57) 1 → 8; Wooden Beast Gió (126, 164) 0 → 8; Wooden Beast Tối (126, 15) 7 → 8; Swamp Wizard Lửa (24, 138) 0 → 8; Swamp Wizard Nước (240, 115) 1 → 8; Mutantile Đất (23, 94) 0 → 8; Swamp Wizard Gió (217, 223) 0 → 8; Mutantile Tối (18, 45) 0 → 8.

**Kubera Mine Area 1 (123):** Mine Digger Lửa (238, 14) 2 → 8; Mine Porter Lửa (142, 37) 1 → 8; Dead Porter Lửa (125, 93) 4 → 8; Dead Porter Lửa (88, 53) 3 → 8.

**Kubera Mine Area 2 (124):** Mine Digger Nước (238, 14) 2 → 8; Mine Porter Nước (142, 37) 1 → 8; Dead Porter Nước (125, 93) 4 → 8; Dead Porter Nước (88, 53) 3 → 8.

**Kubera Mine Area 3 (125):** Mine Digger Đất (238, 14) 2 → 8; Mine Porter Đất (142, 37) 1 → 8; Dead Porter Đất (125, 93) 4 → 8; Dead Porter Đất (88, 53) 3 → 8.

**Kubera Mine Area 4 (126):** Mine Digger Gió (238, 14) 2 → 8; Mine Porter Gió (142, 37) 1 → 8; Dead Porter Gió (125, 93) 4 → 8; Dead Porter Gió (88, 53) 3 → 8.

**Kubera Mine Area 5 (127):** Mine Digger Tối (238, 14) 2 → 8; Mine Porter Tối (142, 37) 1 → 8; Dead Porter Tối (125, 93) 4 → 8; Dead Porter Tối (88, 53) 3 → 8.

**Abyss Of Atlas 1 (128):** Vepar of Abyss Lửa (238, 154) 2 → 8; Vepar of Abyss Nước (54, 21) 2 → 8; Vepar of Abyss Đất (120, 237) 3 → 8; Vepar of Abyss Gió (233, 52) 2 → 8; Vepar of Abyss Tối (25, 196) 1 → 8; Vepar of Abyss Lửa (240, 122) 2 → 8; Vepar of Abyss Nước (29, 56) 2 → 8; Vepar of Abyss Đất (131, 185) 2 → 8; Vepar of Abyss Gió (225, 19) 2 → 8; Vepar of Abyss Tối (70, 237) 2 → 8.

**Abyss Of Atlas 2 (129):** Silver Valkyrie of Abyss Lửa (228, 131) 2 → 8; Silver Valkyrie of Abyss Nước (39, 70) 1 → 8; Silver Valkyrie of Abyss Đất (144, 230) 1 → 8; Silver Valkyrie of Abyss Gió (167, 27) 0 → 8; Silver Valkyrie of Abyss Tối (36, 190) 2 → 8; Silver Valkyrie of Abyss Lửa (231, 104) 1 → 8; Silver Valkyrie of Abyss Nước (28, 92) 2 → 8; Medium Bahamut of Abyss Đất (164, 227) 1 → 8; Silver Valkyrie of Abyss Gió (136, 25) 1 → 8; Silver Valkyrie of Abyss Tối (50, 208) 1 → 8.

**Abyss Of Atlas 3 (130):** Lizard King of Abyss Lửa (232, 202) 3 → 8; Lizard King of Abyss Nước (122, 69) 3 → 8; Lizard King of Abyss Đất (121, 173) 3 → 8; Lizard King of Abyss Gió (173, 102) 3 → 8; Lizard King of Abyss Tối (70, 123) 3 → 8; Lizard King of Abyss Lửa (176, 157) 3 → 8; Lizard King of Abyss Nước (103, 33) 1 → 8; Lizard King of Abyss Đất (113, 217) 3 → 8; Lizard King of Abyss Gió (214, 73) 4 → 8; Lizard King of Abyss Tối (37, 137) 0 → 8.

**Scorched Canyon (131):** Scorched Warrior Lửa (188, 191) 2 → 8; Scorched Warrior Nước (111, 56) 2 → 8; Scorched Warrior Đất (237, 110) 2 → 8; Scorched Warrior Gió (129, 132) 3 → 8; Scorched Warrior Tối (77, 217) 2 → 8; Scorched Warrior Lửa (140, 171) 3 → 8; Scorched Warrior Lửa (148, 226) 3 → 8; Scorched Warrior Lửa (172, 233) 2 → 8; Scorched Warrior Nước (134, 52) 1 → 8; Scorched Warrior Nước (157, 34) 2 → 8; Scorched Warrior Nước (106, 11) 3 → 8; Scorched Warrior Đất (212, 94) 4 → 8; Scorched Warrior Đất (195, 73) 2 → 8; Scorched Warrior Đất (181, 82) 1 → 8; Scorched Warrior Gió (93, 160) 2 → 8; Scorched Warrior Gió (104, 100) 1 → 8; Scorched Warrior Gió (70, 62) 3 → 8; Scorched Warrior Tối (101, 232) 1 → 8; Scorched Warrior Tối (125, 233) 2 → 8; Scorched Warrior Tối (125, 195) 1 → 8; Scorched Wizard Lửa (217, 230) 2 → 8; Scorched Warrior Nước (38, 19) 3 → 8; Scorched Wizard Đất (202, 146) 2 → 8; Scorched Wizard Gió (21, 95) 3 → 8; Scorched Wizard Tối (29, 179) 4 → 8; Scorched Warrior Lửa (195, 225) 2 → 8; Scorched Warrior Lửa (215, 205) 1 → 8; Scorched Warrior Lửa (230, 181) 2 → 8; Scorched Warrior Nước (67, 14) 3 → 8; Scorched Warrior Nước (73, 46) 1 → 8; Scorched Warrior Nước (83, 13) 3 → 8; Scorched Warrior Đất (171, 132) 1 → 8; Scorched Warrior Đất (202, 114) 2 → 8; Scorched Wizard Đất (227, 134) 3 → 8; Scorched Warrior Gió (48, 77) 3 → 8; Scorched Warrior Gió (78, 124) 2 → 8; Scorched Warrior Tối (50, 182) 3 → 8; Scorched Warrior Tối (37, 218) 2 → 8; Scorched Warrior Tối (62, 237) 2 → 8.

**Red Smoke Icarus (132):** Red Phantom Knight Lửa (49, 87) 3 → 8; Red Phantom Knight Nước (54, 152) 3 → 8; Red Alpha Crust Đất (154, 99) 4 → 8; Red Queen Rainier Gió (154, 165) 3 → 8; Red Mega Crust Tối (197, 121) 1 → 8; Red Queen Rainier Lửa (94, 75) 4 → 8; Red Alpha Crust Nước (103, 152) 3 → 8; Red Phantom Knight Đất (194, 78) 4 → 8; Red Queen Rainier Gió (125, 190) 3 → 8; Red Alpha Crust Tối (170, 149) 2 → 8.

**Arenil Temple (133):** Temple Gargoyle Lửa (105, 156) 8 → 8; Temple Gargoyle Nước (212, 134) 8 → 8; Temple Gargoyle Đất (238, 45) 8 → 8; Temple Ogre Gió (235, 185) 8 → 8; Temple Gargoyle Tối (114, 84) 8 → 8; Temple Gremlin Lửa (48, 160) 9 → 9; Temple Gargoyle Nước (167, 153) 8 → 8; (Elite) Temple Ogre Đất (230, 17) 0 → 8; Temple Gargoyle Tối (56, 78) 8 → 8.

**Ashy Aida (134):** Ashy Witch Queen Lửa (30, 83) 3 → 8; (Elite) Ashy Bloody Witch Queen Nước (68, 139) 4 → 8; Ashy Witch Queen Đất (204, 157) 2 → 8; (Elite) Ashy Golem Gió (131, 167) 5 → 8; Ashy Forest Orc Tối (144, 108) 3 → 8; Ashy Deathrider Lửa (49, 70) 3 → 8; Ashy Witch Queen Nước (89, 118) 2 → 8; Ashy Deathrider Đất (170, 148) 3 → 8; Ashy Deathrider Gió (118, 114) 2 → 8; Ashy Deathrider Tối (242, 52) 3 → 8.

**Blaze Kethotum (136):** (Elite) Crimson Minos Lửa (231, 144) 2 → 8; (Elite) Crimson Harpy Nước (37, 11) 2 → 8; (Elite) Crimson Minos Đất (236, 16) 1 → 8; Crimson Harpy Gió (16, 133) 2 → 8; (Elite) Crimson Harpy Tối (59, 206) 2 → 8; (Elite) Crimson Harpy Lửa (219, 190) 2 → 8; (Elite) Crimson Minos Nước (12, 67) 3 → 8; (Elite) Crimson Minos Đất (232, 62) 2 → 8; Crimson Harpy Gió (13, 102) 1 → 8; (Elite) Crimson Harpy Tối (18, 210) 3 → 8.

**Kanturu Undergrounds (137):** Underground Dreadfear Lửa (23, 91) 1 → 8; Underground Dreadfear Nước (65, 239) 1 → 8; Underground Twin Tale Đất (179, 6) 4 → 8; Underground Dreadfear Gió (150, 232) 2 → 8; Underground Dreadfear Tối (238, 171) 2 → 8; Underground Dreadfear Lửa (54, 10) 2 → 8; Underground Persona Nước (18, 188) 3 → 8; Underground Dreadfear Đất (154, 53) 3 → 8; Underground Twin Tale Gió (181, 232) 1 → 8; Underground Twin Tale Tối (245, 81) 3 → 8.

**Volcano Ignis (138):** Magma Shaman Lửa (231, 66) 1 → 8; Magma Hook Nước (50, 159) 2 → 8; Magma Hook Đất (51, 30) 2 → 8; Magma Hook Gió (119, 221) 1 → 8; Magma Hook Tối (182, 226) 4 → 8; Magma Shaman Lửa (209, 101) 0 → 8; Magma Gladiator Nước (21, 100) 2 → 8; Magma Shaman Đất (131, 34) 1 → 8; Magma Hook Gió (43, 201) 1 → 8; Magma Gladiator Tối (227, 170) 4 → 8.

**Bloody Tarkan (140):** Bloody Tantalus Lửa (28, 26) 2 → 8; Bloody Tantalus Nước (240, 182) 3 → 8; Bloody Wolf Đất (208, 110) 3 → 8; Bloody Tantalus Gió (26, 187) 1 → 8; Bloody Tantalus Tối (233, 55) 3 → 8; (Elite) Bloody Tantalus Lửa (20, 54) 2 → 8; (Elite) Bloody Beam Knight Nước (240, 214) 4 → 8; Bloody Tantalus Đất (77, 109) 2 → 8; (Elite) Bloody Wolf Gió (21, 221) 3 → 8; Bloody Tantalus Tối (239, 27) 3 → 8.

**Tormenta Island (141):** Storm Fiend Lửa (187, 227) 2 → 8; Storm Guard Nước (44, 223) 1 → 8; Storm Reaper Đất (162, 42) 2 → 8; Storm Fiend Gió (216, 111) 2 → 8; Storm Guard Tối (27, 43) 3 → 8; Storm Guard Lửa (205, 181) 2 → 8; Storm Guard Nước (84, 242) 3 → 8; Storm Reaper Đất (136, 11) 3 → 8; Storm Reaper Gió (242, 86) 1 → 8; Storm Guard Tối (9, 80) 2 → 8.

**Twisted Karutan (142):** Twisted Crypta Lửa (241, 91) 4 → 8; Twisted Crypta Nước (235, 158) 3 → 8; Twisted Crypta Đất (163, 21) 2 → 8; Twisted Condra Gió (30, 147) 4 → 8; Twisted Crypta Tối (128, 227) 2 → 8; Twisted Condra Lửa (204, 29) 3 → 8; Twisted Crypta Nước (236, 230) 4 → 8; Twisted Gollock Đất (71, 29) 3 → 8; Twisted Crypta Gió (34, 57) 4 → 8; Twisted Gollock Tối (46, 215) 3 → 8.

**Swamp of Destruction (144):** Shadow Master of Destruction Lửa (49, 114) 2 → 8; Shadow Master of Destruction Nước (145, 91) 1 → 8; Shadow Master of Destruction Đất (61, 164) 3 → 8; Shadow Master of Destruction Gió (106, 72) 1 → 8; Shadow Master of Destruction Tối (136, 177) 2 → 8; Shadow Master of Destruction Lửa (25, 80) 2 → 8; Shadow Master of Destruction Nước (178, 124) 1 → 8; Shadow Master of Destruction Đất (89, 207) 1 → 8; Shadow Master of Destruction Gió (160, 74) 2 → 8; Shadow Master of Destruction Tối (166, 195) 3 → 8.

**Aquilas Temple (145):** Aquila Magician Lửa (62, 14) 4 → 8; Aquila Warrior Nước (13, 173) 2 → 8; Aquila Warrior Đất (85, 217) 3 → 8; Aquila Warrior Gió (231, 129) 4 → 8; Aquila Warrior Tối (182, 13) 5 → 8; Aquila Warrior Lửa (88, 15) 4 → 8; Aquila Warrior Nước (15, 145) 2 → 8; Aquila Warrior Đất (109, 236) 4 → 8; Aquila Warrior Gió (234, 158) 3 → 8; Aquila Warrior Tối (149, 16) 6 → 8.

**Raklion of Oblivion (146):** Giant Mammoth of Oblivion Lửa (182, 196) 3 → 8; Giant Mammoth of Oblivion Nước (234, 18) 3 → 8; Giant Mammoth of Oblivion Đất (222, 118) 1 → 8; Giant Mammoth of Oblivion Gió (31, 100) 3 → 8; Giant Mammoth of Oblivion Tối (37, 14) 4 → 8; Giant Mammoth of Oblivion Lửa (176, 231) 3 → 8; Giant Mammoth of Oblivion Nước (227, 85) 3 → 8; Giant Mammoth of Oblivion Đất (232, 184) 3 → 8; Giant Mammoth of Oblivion Gió (23, 180) 3 → 8; Giant Mammoth of Oblivion Tối (60, 67) 4 → 8.

**Arcana Archive (147):** Specter Knight Lửa (124, 30) 2 → 8; Specter Scythe Nước (16, 59) 3 → 8; Specter Knight Đất (26, 165) 1 → 8; Specter Knight Gió (184, 219) 3 → 8; Specter Knight Tối (234, 221) 1 → 8; Specter Scythe Lửa (168, 74) 4 → 8; Specter Knight Nước (94, 86) 6 → 8; Specter Knight Đất (96, 156) 7 → 8; Specter Knight Gió (175, 157) 7 → 8; Specter Knight Tối (219, 144) 8 → 8.

**Icarus (10):** Mega Crust (74, 38) 1 → 8; Alquamos (26, 41) 1 → 8; Queen Rainier (91, 59) 1 → 8; Phantom Knight (41, 113) 1 → 8; Drakan (45, 72) 1 → 8.

**Kanturu Ruins (38):** Persona (106, 159) 1 → 8; Twin Tale (110, 79) 7 → 8; Dreadfear (153, 138) 3 → 8; Persona (152, 120) 1 → 8; Twin Tale (197, 136) 1 → 8.

**Karutan 2 (81):** Gollock (66, 142) 4 → 8; Condra (165, 31) 7 → 8; Orcus (58, 160) 1 → 8; Orcus (67, 180) 1 → 8; Condra (127, 53) 1 → 8.

**Vulcanus (63):** Zombie Fighter (100, 30) 1 → 8; Resurrected Gladiator (48, 19) 1 → 8; Ash Slaughterer (37, 204) 1 → 8; Bloody Assassin (174, 228) 1 → 8; Cruel Blood Assassin (240, 119) 1 → 8; Burning Lava Giant (237, 66) 1 → 8.

**Swamp Of Calmness (56):** Blaze Napin (25, 209) 2 → 8; Sapi-Tres (40, 49) 1 → 8; Sapi-Unus (203, 198) 1 → 8; Sapi-Duo (231, 197) 2 → 8; Shadow Pawn (228, 10) 1 → 8; Thunder Napin (236, 238) 1 → 8.

**Acheron (91):** Devil Fairy Tối (164, 65) 1 → 8; Devil Fairy Lửa (127, 156) 1 → 8; Ubaid Devilfairy Tối (197, 55) 2 → 8; Elemental Beast Gió (44, 88) 1 → 8; Elemental Beast Đất (173, 40) 2 → 8; Ubaid Devilfairy Nước (244, 230) 1 → 8; Elemental Knight Nước (144, 9) 2 → 8; Ubaid Elemental Knight Gió (241, 46) 1 → 8; Elemental Knight Lửa (17, 22) 1 → 8; Ubaid Elemental Beast Đất (243, 201) 1 → 8.

**Crywolf (34):** Hammer Scout (206, 45) 2 → 8; Werewolf (204, 130) 2 → 8; Scout (Hero) (236, 156) 2 → 8; Lance Scout (22, 100) 1 → 8; Bow Scout (56, 115) 1 → 8.
