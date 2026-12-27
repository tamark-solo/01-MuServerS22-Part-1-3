# Spot farm trên các bản đồ (2026-12-27)

**Trạng thái: chủ server chọn mức vừa. Đã đặt trong `MuServer/Data/Monsters/MonsterSpawn.xml` và thử trên server riêng.**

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

(Phần trên là tình trạng trước khi thêm spot.)

## Đã đặt

Mỗi spot là một cụm quái cùng loại trong ô 7x7, trên nền đi được, ngoài khu an toàn. Quái rải rác cũ giữ nguyên.

- **Bãi GuideQuest: 10 con. Bãi Helper Plus và bản đồ khác: 8 con** (thường là 5 đến 7 con thêm vào chỗ đã có vài con).
- 464 cụm trên 54 bản đồ, thêm 3118 quái; tám bãi đã đủ quái sẵn nên không cần thêm. Bản tính nháp ghi 2.497 vì tính cả quái khác loại và quái hay đi xa; đếm bằng bot thấy có spot chỉ còn 5 đến 7 con, nên chỉ tính quái cùng loại đứng tại chỗ.
- **Kardamahal Underground Temple (143):** 10 spot theo toạ độ client, thêm 210 quái lẻ (Devil Sword, Scythe, Sorcerer level 950) và 30 quái Elite (level 960), chia theo năm vùng nguyên tố ghi trên bản đồ nhỏ, cùng cách xếp của Twisted Karutan. Không đặt quái quanh chỗ người chơi tới.
- Khu trong client là khu Elite trên server thì cụm cũng là quái Elite (Blaze Kethotum, khu phụ của Bloody Tarkan và Arcana Archive).
- `MonsterCount` của `3. GameServer_Regular` từ 20.000 lên 22.000: tổng quái và NPC của các bản đồ là 19.107, chưa kể event.
- Không thêm ở Kalima, Balgass, Land of Trials (cần vé, event hoặc guild).

**Đổi mật độ:** sửa `LOW` và `HIGH` trong `Tools/build_farm_spots.py` rồi chạy lại. Công cụ chỉ thay các khối `Farm spots` và bản đồ 143, chạy nhiều lần không cộng dồn; `--check` để so file.

**Thử trên server riêng (27/12, 23:02-23:18):**

- 24 bot Game Master tới từng chỗ và đếm quái như client thấy: 464/464 cụm đủ số con, 240/240 quái lẻ ở Kardamahal đúng loại, đúng nguyên tố. Lệnh `/move` của Game Master không vào được bản đồ từ 147 trở lên (giống bản dump, `gObjTeleport`), nên 10 spot của Arcana Archive đếm bằng nhân vật đặt sẵn tại chỗ.
- 16 nhân vật mới của đủ class, farm khoảng 8 phút: trung bình level 35 khi có spot, level 28 với bản cũ.
- 24 nhân vật level 100 giống nhau, chỉ săn quái: 2,7 con mỗi phút so với 2,1. Bot đánh từng con và đi lại nhiều, nên người chơi dùng skill lan sẽ chênh nhiều hơn.
- Tải của `GameServer_Regular` với cùng số người: 24 % một nhân CPU so với 22 %, bộ nhớ như nhau (1,7 GB). Không có lỗi mới trong log.

## Từng bản đồ

| Bản đồ | Nguồn | Spot | Level quái | Thêm | Quái trên bản đồ |
| :--- | :--- | ---: | :--- | ---: | :--- |
| Lorencia (0) | GuideQuest | 7 | 2-19 | 35 | 332 → 367 |
| Dungeon (1) | GuideQuest | 11 | 19-48 | 65 | 412 → 477 |
| Devias (2) | GuideQuest | 8 | 20-36 | 40 | 350 → 390 |
| Noria (3) | GuideQuest | 7 | 2-16 | 35 | 435 → 470 |
| Lost Tower (4) | GuideQuest | 7 | 47-64 | 45 | 501 → 546 |
| Atlans (7) | GuideQuest | 6 | 43-70 | 30 | 364 → 394 |
| Tarkan (8) | GuideQuest | 5 | 72-84 | 25 | 295 → 320 |
| Icarus (10) | server | 5 | 75-96 | 40 | 81 → 121 |
| Aida (33) | GuideQuest | 4 | 72-84 | 20 | 288 → 308 |
| Crywolf (34) | server | 5 | 97-123 | 40 | 174 → 214 |
| Kanturu (37) | GuideQuest | 8 | 80-105 | 40 | 265 → 305 |
| Kanturu Ruins (38) | server | 5 | 117-119 | 34 | 99 → 133 |
| Elbeland (51) | GuideQuest | 7 | 2-48 | 43 | 286 → 329 |
| Swamp Of Calmness (56) | server | 6 | 95-107 | 40 | 282 → 322 |
| Raklion (57) | GuideQuest | 5 | 102-148 | 32 | 189 → 221 |
| Vulcanus (63) | server | 6 | 90-111 | 48 | 265 → 313 |
| Karutan 1 (80) | GuideQuest | 5 | 99-114 | 25 | 168 → 193 |
| Karutan 2 (81) | server | 5 | 105-117 | 37 | 149 → 186 |
| Acheron (91) | server | 10 | 88-103 | 80 | 268 → 348 |
| Debenter (95) | Helper Plus | 10 | 105-109 | 80 | 205 → 285 |
| Urk Montain 1 (100) | Helper Plus | 10 | 115-119 | 80 | 248 → 328 |
| Nars (110) | Helper Plus | 10 | 116-120 | 80 | 209 → 289 |
| Ferea (112) | Helper Plus | 10 | 121-125 | 80 | 371 → 451 |
| Nixie Lake (113) | Helper Plus | 10 | 194 | 80 | 289 → 369 |
| DeepDungeon 1 (116) | Helper Plus | 10 | 170 | 78 | 340 → 418 |
| DeepDungeon 2 (117) | Helper Plus | 10 | 170-230 | 72 | 297 → 369 |
| DeepDungeon 3 (118) | Helper Plus | 10 | 200-230 | 74 | 330 → 404 |
| DeepDungeon 4 (119) | Helper Plus | 10 | 250-275 | 75 | 272 → 347 |
| DeepDungeon 5 (120) | Helper Plus | 10 | 275 | 72 | 637 → 709 |
| Swamp Of Darkness (122) | Helper Plus | 10 | 275 | 78 | 422 → 500 |
| Kubera Mine Area 1 (123) | Helper Plus | 4 | 380-400 | 27 | 96 → 123 |
| Kubera Mine Area 2 (124) | Helper Plus | 4 | 380-400 | 27 | 96 → 123 |
| Kubera Mine Area 3 (125) | Helper Plus | 4 | 380-400 | 27 | 96 → 123 |
| Kubera Mine Area 4 (126) | Helper Plus | 4 | 380-400 | 27 | 96 → 123 |
| Kubera Mine Area 5 (127) | Helper Plus | 4 | 380-400 | 27 | 96 → 123 |
| Abyss Of Atlas 1 (128) | Helper Plus | 10 | 410 | 69 | 341 → 410 |
| Abyss Of Atlas 2 (129) | Helper Plus | 10 | 430 | 74 | 294 → 368 |
| Abyss Of Atlas 3 (130) | Helper Plus | 10 | 460 | 54 | 434 → 488 |
| Scorched Canyon (131) | Helper Plus | 40 | 470-550 | 264 | 412 → 676 |
| Red Smoke Icarus (132) | Helper Plus | 10 | 490-500 | 61 | 437 → 498 |
| Arenil Temple (133) | Helper Plus | 2 | 520-530 | 16 | 386 → 402 |
| Ashy Aida (134) | Helper Plus | 10 | 555-560 | 61 | 262 → 323 |
| Old Kethotum (135) | Helper Plus | 10 | 195 | 67 | 190 → 257 |
| Blaze Kethotum (136) | Helper Plus | 10 | 650-660 | 80 | 254 → 334 |
| Kanturu Undergrounds (137) | Helper Plus | 10 | 615-620 | 66 | 418 → 484 |
| Volcano Ignis (138) | Helper Plus | 10 | 750 | 80 | 234 → 314 |
| Bloody Tarkan (140) | Helper Plus | 10 | 800-810 | 73 | 375 → 448 |
| Tormenta Island (141) | Helper Plus | 10 | 850 | 71 | 403 → 474 |
| Twisted Karutan (142) | Helper Plus | 10 | 900 | 70 | 380 → 450 |
| Kardamahal Underground Temple (143) | Helper Plus | 10 | 950 | 320 | 0 → 320 |
| Swamp of Destruction (144) | Helper Plus | 10 | 1000 | 70 | 299 → 369 |
| Aquilas Temple (145) | Helper Plus | 10 | 1150 | 66 | 175 → 241 |
| Raklion of Oblivion (146) | Helper Plus | 10 | 1100 | 68 | 243 → 311 |
| Arcana Archive (147) | Helper Plus | 10 | 1150-1265 | 70 | 250 → 320 |

## Toạ độ từng spot

Đọc là: quái (x, y) số con thêm vào.

**Lorencia (0):** Bull Fighter (179, 55) +5; Hound (63, 195) +5; Spider (193, 126) +5; Elite Bull Fighter (34, 98) +5; Lich (166, 225) +5; Giant (42, 52) +5; Skeleton (118, 207) +5.

**Dungeon (1):** Hellhound (175, 119) +5; Poison Bull Fighter (117, 31) +5; Thunder Lich (235, 15) +5; Dark Knight (30, 116) +10; Ghost (50, 155) +5; Larva (84, 191) +5; Hell Spider (116, 75) +5; Skeleton (101, 219) +5; Skeleton Archer (131, 118) +5; Chief Skeleton Warrior (225, 89) +10; Cyclops (51, 233) +5.

**Devias (2):** Yeti (102, 164) +5; Yeti (114, 71) +5; Elite Yeti (53, 64) +5; Assassin (122, 27) +5; Ice Monster (166, 116) +5; Hommerd (47, 209) +5; Hommerd (208, 118) +5; Worm (217, 87) +5.

**Noria (3):** Spider (164, 80) +5; Chain Scorpion (136, 79) +5; Beetle Monster (102, 83) +5; Hunter (106, 37) +5; Forest Monster (134, 208) +5; Agon (229, 224) +5; Elite Goblin (81, 116) +5.

**Lost Tower (4):** Cursed Wizard (212, 245) +10; Death Gorgon (30, 33) +5; Shadow (211, 96) +5; Devil (107, 106) +10; Poison Shadow (201, 35) +5; Death Knight (115, 28) +5; Death Cow (118, 230) +5.

**Atlans (7):** Bahamut (23, 44) +5; Vepar (33, 70) +5; Valkyrie (32, 112) +5; Lizard King (162, 154) +5; Great Bahamut (236, 35) +5; Silver Valkyrie (78, 145) +5.

**Tarkan (8):** Iron Wheel (60, 83) +5; Tantalus (28, 114) +5; Bloody Wolf (133, 93) +5; Beam Knight (93, 188) +5; Mutant (179, 111) +5.

**Icarus (10):** Alquamos (21, 36) +8; Queen Rainier (69, 77) +8; Mega Crust (74, 38) +8; Phantom Knight (33, 119) +8; Drakan (26, 74) +8.

**Aida (33):** Blue Golem (230, 144) +5; Death Rider (212, 60) +5; Forest Orc (165, 16) +5; Death Tree (140, 21) +5.

**Crywolf (34):** Hammer Scout (206, 45) +8; Lance Scout (22, 100) +8; Bow Scout (56, 115) +8; Werewolf (204, 130) +8; Scout (Hero) (236, 156) +8.

**Kanturu (37):** Berserker (165, 36) +5; Splinter Wolf (51, 231) +5; Iron Rider (197, 194) +5; Satyros (230, 85) +5; Blade Hunter (206, 38) +5; Kentauros (115, 59) +5; Gigantis (85, 24) +5; Genocider (60, 45) +5.

**Kanturu Ruins (38):** Persona (106, 154) +8; Persona (128, 69) +8; Twin Tale (110, 79) +5; Twin Tale (197, 136) +8; Dreadfear (153, 138) +5.

**Elbeland (51):** Spider (118, 222) +10; Strange Rabbit (126, 192) +5; Hideous Rabbit (142, 144) +5; Werewolf (78, 58) +5; Polluted Butterfly (132, 212) +5; Totem Golem (192, 149) +8; Captain Grizzly (215, 43) +5.

**Swamp Of Calmness (56):** Sapi-Unus (203, 198) +7; Sapi-Duo (231, 197) +6; Sapi-Tres (40, 49) +7; Shadow Pawn (224, 14) +7; Thunder Napin (236, 238) +7; Blaze Napin (20, 207) +6.

**Raklion (57):** Ice Walker (182, 204) +7; Ice Giant (122, 181) +5; Iron Knight (191, 137) +7; Dark Coolutin (83, 116) +8; Dark Iron Knight (39, 87) +5.

**Vulcanus (63):** Zombie Fighter (100, 30) +8; Resurrected Gladiator (48, 19) +8; Ash Slaughterer (37, 204) +8; Bloody Assassin (174, 228) +8; Cruel Blood Assassin (198, 129) +8; Burning Lava Giant (233, 61) +8.

**Karutan 1 (80):** Venomous Chain Scorpion (143, 74) +5; Bone Scorpion (183, 108) +5; Orcus (191, 155) +5; Crypta (35, 132) +5; Crypos (70, 174) +5.

**Karutan 2 (81):** Orcus (53, 165) +8; Orcus (131, 146) +8; Gollock (66, 142) +8; Condra (74, 105) +8; Condra (164, 30) +5.

**Acheron (91):** Devil Fairy Gió (36, 59) +8; Devil Fairy Đất (64, 104) +8; Elemental Beast Đất (173, 39) +8; Elemental Beast Gió (232, 20) +8; Elemental Knight Lửa (16, 22) +8; Elemental Knight Gió (46, 22) +8; Ubaid Devilfairy Lửa (156, 186) +8; Ubaid Devilfairy Tối (204, 60) +8; Ubaid Elemental Beast Lửa (169, 105) +8; Ubaid Elemental Knight Đất (240, 45) +8.

**Debenter (95):** Debenter Devil Fairy Gió (60, 12) +8; Debenter Devil Fairy Đất (84, 61) +8; Debenter Devil Fairy Tối (118, 10) +8; Debenter Devil Fairy Lửa (190, 98) +8; Debenter Devil Fairy Tối (204, 14) +8; Debenter Devil Fairy Gió (224, 15) +8; Debenter Elemental Beast Nước (27, 25) +8; Debenter Elemental Beast Lửa (33, 60) +8; Debenter Elemental Beast Nước (239, 83) +8; Debenter Elemental Knight Đất (242, 39) +8.

**Urk Montain 1 (100):** Uruk Devil Fairy Nước (76, 131) +8; Uruk Devil Fairy Lửa (85, 94) +8; Uruk Devil Fairy Lửa (96, 70) +8; Uruk Devil Fairy Nước (107, 199) +8; Uruk Devil Fairy Gió (164, 82) +8; Uruk Devil Fairy Đất (180, 192) +8; Uruk Devil Fairy Tối (202, 133) +8; Uruk Devil Fairy Tối (207, 114) +8; Uruk Devil Fairy Đất (213, 217) +8; Uruk Elemental Knight Gió (165, 55) +8.

**Nars (110):** Nars Devil Fairy Nước (79, 230) +8; Nars Devil Fairy Gió (217, 106) +8; Nars Elemental Beast Tối (119, 86) +8; Nars Elemental Beast Đất (120, 234) +8; Nars Elemental Beast Gió (227, 32) +8; Nars Elemental Knight Nước (17, 133) +8; Nars Elemental Knight Lửa (87, 34) +8; Nars Elemental Knight Lửa (94, 11) +8; Nars Elemental Knight Đất (129, 197) +8; Nars Elemental Knight Tối (130, 61) +8.

**Ferea (112):** Ferea Knight Nước (31, 181) +8; Ferea Fighter Nước (15, 237) +8; Ferea Fighter Tối (24, 56) +8; Ferea Fighter Tối (119, 19) +8; Ferea Fighter Gió (141, 142) +8; Ferea Fighter Đất (142, 19) +8; Ferea Fighter Gió (185, 73) +8; Ferea Fighter Đất (213, 60) +8; Ferea Archer Lửa (171, 193) +8; Ferea Archer Lửa (184, 216) +8.

**Nixie Lake (113):** Bass Lửa (18, 22) +8; Bass Lửa (56, 16) +8; Bass Đất (78, 236) +8; Bass Đất (136, 156) +8; Bass Tối (144, 14) +8; Bass Gió (181, 216) +8; Bass Tối (197, 20) +8; Bass Nước (200, 99) +8; Bass Nước (230, 14) +8; Bass Gió (232, 130) +8.

**DeepDungeon 1 (116):** Deep Dungeon Skeleton Warrior Nước (20, 231) +7; Deep Dungeon Skeleton Warrior Lửa (48, 185) +8; Deep Dungeon Skeleton Warrior Gió (214, 214) +8; Deep Dungeon Skeleton Warrior Gió (240, 225) +8; Deep Dungeon Skeleton Warrior Tối (241, 165) +8; Deep Dungeon Larva Lửa (9, 173) +7; Deep Dungeon Cyclops Nước (81, 215) +8; Deep Dungeon Cyclops Đất (98, 242) +8; Deep Dungeon Cyclops Đất (164, 240) +8; Deep Dungeon Cyclops Tối (239, 179) +8.

**DeepDungeon 2 (117):** Deep Dungeon Chief Skeleton Archer Nước (73, 27) +7; Deep Dungeon Chief Skeleton Archer Đất (143, 55) +8; Deep Dungeon Chief Skeleton Archer Gió (167, 24) +7; Deep Dungeon Chief Skeleton Archer Gió (202, 51) +7; Deep Dungeon Cyclops Lửa (13, 105) +7; Deep Dungeon Cyclops Lửa (53, 126) +7; Deep Dungeon Cyclops Nước (55, 10) +7; Deep Dungeon Cyclops Đất (136, 17) +7; Deep Dungeon Cyclops Tối (218, 92) +8; Deep Dungeon Cyclops Tối (223, 119) +7.

**DeepDungeon 3 (118):** Deep Dungeon Chief Skeleton Archer Đất (31, 228) +7; Deep Dungeon Chief Skeleton Archer Lửa (65, 54) +7; Deep Dungeon Chief Skeleton Archer Gió (168, 241) +7; Deep Dungeon Chief Skeleton Archer Tối (177, 202) +8; Deep Dungeon Hellhound Nước (9, 141) +7; Deep Dungeon Hellhound Đất (18, 174) +8; Deep Dungeon Hellhound Nước (40, 89) +8; Deep Dungeon Hellhound Lửa (43, 51) +7; Deep Dungeon Hellhound Gió (69, 245) +7; Deep Dungeon Hellhound Tối (164, 158) +8.

**DeepDungeon 4 (119):** Deep Dungeon Chief Skeleton Lửa (4, 17) +8; Deep Dungeon Chief Skeleton Lửa (102, 25) +7; Deep Dungeon Chief Skeleton Tối (183, 153) +8; Deep Dungeon Chief Skeleton Gió (201, 122) +7; Deep Dungeon Chief Skeleton Đất (232, 18) +7; Deep Dungeon Thunder Lich Nước (151, 27) +8; Deep Dungeon Thunder Lich Nước (183, 15) +7; Deep Dungeon Thunder Lich Đất (183, 97) +8; Deep Dungeon Thunder Lich Gió (238, 95) +7; Deep Dungeon Thunder Lich Tối (242, 184) +8.

**DeepDungeon 5 (120):** Deep Dungeon Thunder Lich Lửa (111, 67) +7; Deep Dungeon Thunder Lich Tối (243, 104) +7; Deep Dungeon Dark Knight Nước (21, 220) +7; Deep Dungeon Dark Knight Lửa (37, 11) +8; Deep Dungeon Dark Knight Nước (68, 199) +7; Deep Dungeon Dark Knight Đất (120, 17) +8; Deep Dungeon Dark Knight Đất (150, 76) +7; Deep Dungeon Dark Knight Gió (175, 208) +7; Deep Dungeon Dark Knight Tối (179, 101) +7; Deep Dungeon Dark Knight Gió (194, 210) +7.

**Swamp Of Darkness (122):** Swamp Ent Lửa (75, 222) +8; Swamp Wizard Lửa (24, 138) +8; Swamp Wizard Đất (91, 57) +8; Swamp Wizard Gió (217, 223) +8; Swamp Wizard Nước (240, 115) +8; Mutantile Tối (18, 45) +8; Mutantile Đất (23, 94) +8; Mutantile Tối (126, 15) +6; Mutantile Gió (126, 164) +8; Mutantile Nước (220, 22) +8.

**Kubera Mine Area 1 (123):** Mine Carrier Lửa (238, 14) +8; Mine Porter Lửa (142, 37) +7; Dead Porter Lửa (88, 53) +5; Dead Porter Lửa (125, 93) +7.

**Kubera Mine Area 2 (124):** Mine Carrier Nước (238, 14) +8; Mine Porter Nước (142, 37) +7; Dead Porter Nước (88, 53) +5; Dead Porter Nước (125, 93) +7.

**Kubera Mine Area 3 (125):** Mine Carrier Đất (238, 14) +8; Mine Porter Đất (142, 37) +7; Dead Porter Đất (88, 53) +5; Dead Porter Đất (125, 93) +7.

**Kubera Mine Area 4 (126):** Mine Carrier Gió (238, 14) +8; Mine Porter Gió (142, 37) +7; Dead Porter Gió (88, 53) +5; Dead Porter Gió (125, 93) +7.

**Kubera Mine Area 5 (127):** Mine Carrier Tối (238, 14) +8; Mine Porter Tối (142, 37) +7; Dead Porter Tối (88, 53) +5; Dead Porter Tối (125, 93) +7.

**Abyss Of Atlas 1 (128):** Vepar of Abyss Tối (25, 196) +8; Vepar of Abyss Nước (29, 56) +8; Vepar of Abyss Nước (54, 21) +8; Vepar of Abyss Tối (70, 237) +8; Vepar of Abyss Đất (120, 237) +5; Vepar of Abyss Đất (131, 185) +6; Vepar of Abyss Gió (225, 19) +8; Vepar of Abyss Gió (233, 52) +6; Vepar of Abyss Lửa (238, 154) +6; Vepar of Abyss Lửa (240, 122) +6.

**Abyss Of Atlas 2 (129):** Silver Valkyrie of Abyss Nước (28, 92) +8; Silver Valkyrie of Abyss Tối (36, 190) +7; Silver Valkyrie of Abyss Nước (39, 70) +7; Silver Valkyrie of Abyss Tối (50, 208) +8; Silver Valkyrie of Abyss Gió (136, 25) +7; Silver Valkyrie of Abyss Đất (144, 230) +7; Silver Valkyrie of Abyss Đất (164, 227) +8; Silver Valkyrie of Abyss Gió (167, 27) +8; Silver Valkyrie of Abyss Lửa (228, 131) +6; Silver Valkyrie of Abyss Lửa (231, 104) +8.

**Abyss Of Atlas 3 (130):** Lizard King of Abyss Tối (37, 137) +8; Lizard King of Abyss Tối (70, 123) +5; Lizard King of Abyss Nước (103, 33) +7; Lizard King of Abyss Đất (113, 217) +5; Lizard King of Abyss Đất (121, 173) +5; Lizard King of Abyss Nước (122, 69) +5; Lizard King of Abyss Gió (173, 102) +5; Lizard King of Abyss Lửa (176, 157) +5; Lizard King of Abyss Gió (214, 73) +4; Lizard King of Abyss Lửa (232, 202) +5.

**Scorched Canyon (131):** Scorched Warrior Tối (37, 218) +7; Scorched Warrior Nước (38, 19) +6; Scorched Warrior Gió (48, 77) +6; Scorched Warrior Tối (50, 182) +6; Scorched Warrior Tối (62, 237) +6; Scorched Warrior Nước (67, 14) +6; Scorched Warrior Nước (73, 46) +7; Scorched Warrior Tối (77, 217) +7; Scorched Warrior Gió (78, 124) +6; Scorched Warrior Nước (83, 13) +6; Scorched Warrior Gió (93, 160) +6; Scorched Warrior Tối (101, 232) +7; Scorched Warrior Gió (104, 100) +7; Scorched Warrior Nước (106, 11) +6; Scorched Warrior Nước (111, 56) +7; Scorched Warrior Tối (125, 233) +6; Scorched Warrior Gió (129, 132) +7; Scorched Warrior Nước (134, 52) +7; Scorched Warrior Lửa (140, 171) +6; Scorched Warrior Nước (157, 34) +6; Scorched Warrior Đất (181, 82) +7; Scorched Warrior Lửa (188, 191) +7; Scorched Warrior Đất (195, 73) +6; Scorched Warrior Lửa (195, 225) +6; Scorched Warrior Đất (202, 114) +8; Scorched Warrior Đất (212, 94) +5; Scorched Warrior Lửa (215, 205) +7; Scorched Warrior Lửa (230, 181) +6; Scorched Warrior Đất (237, 110) +7; Scorched Assassin Gió (70, 62) +6; Scorched Wizard Gió (21, 95) +7; Scorched Wizard Tối (29, 179) +7; Scorched Wizard Gió (82, 75) +7; Scorched Wizard Tối (125, 195) +8; Scorched Wizard Lửa (148, 226) +6; Scorched Wizard Đất (171, 132) +8; Scorched Wizard Lửa (172, 233) +6; Scorched Wizard Đất (202, 146) +7; (Elite) Scorched Wizard Lửa (217, 230) +8; (Elite) Scorched Wizard Đất (227, 134) +7.

**Red Smoke Icarus (132):** Red Queen Rainier Gió (125, 190) +5; Red Queen Rainier Gió (154, 165) +5; Red Alpha Crust Tối (170, 149) +7; Red Alpha Crust Tối (198, 122) +7; Red Phantom Knight Lửa (49, 87) +7; Red Phantom Knight Nước (54, 152) +6; Red Phantom Knight Lửa (94, 75) +6; Red Phantom Knight Nước (103, 152) +7; Red Phantom Knight Đất (154, 99) +6; Red Phantom Knight Đất (194, 78) +5.

**Arenil Temple (133):** Temple Ogre Gió (194, 153) +8; (Elite) Temple Ogre Đất (230, 17) +8.

**Ashy Aida (134):** Ashy Deathrider Lửa (49, 70) +6; Ashy Deathrider Gió (118, 114) +6; Ashy Deathrider Đất (170, 148) +6; Ashy Deathrider Tối (242, 52) +6; Ashy Witch Queen Lửa (30, 83) +8; Ashy Witch Queen Nước (89, 118) +7; Ashy Witch Queen Đất (204, 157) +6; (Elite) Ashy Golem Gió (131, 167) +5; (Elite) Ashy Bloody Witch Queen Nước (68, 139) +6; (Elite) Ashy Bloody Witch Queen Tối (242, 105) +5.

**Old Kethotum (135):** Old Crimson Lycan Nước (12, 67) +8; Old Crimson Lycan Gió (13, 102) +8; Old Crimson Lycan Lửa (219, 189) +5; Old Crimson Lycan Đất (231, 63) +6; Old Crimson Lycan Đất (237, 16) +5; Old Crimson Minos Gió (16, 133) +8; Old Crimson Minos Tối (18, 210) +6; Old Crimson Minos Nước (37, 11) +8; Old Crimson Minos Lửa (232, 144) +8; Old Crimson Harpy Tối (59, 206) +5.

**Blaze Kethotum (136):** Crimson Harpy Gió (16, 133) +8; (Elite) Crimson Minos Nước (12, 67) +8; (Elite) Crimson Minos Lửa (231, 144) +8; (Elite) Crimson Minos Đất (232, 62) +8; (Elite) Crimson Minos Đất (236, 16) +8; (Elite) Crimson Harpy Gió (13, 102) +8; (Elite) Crimson Harpy Tối (18, 210) +8; (Elite) Crimson Harpy Nước (37, 11) +8; (Elite) Crimson Harpy Tối (59, 206) +8; (Elite) Crimson Harpy Lửa (219, 190) +8.

**Kanturu Undergrounds (137):** Underground Persona Nước (18, 188) +5; Underground Twin Tale Đất (179, 6) +8; Underground Twin Tale Gió (181, 232) +7; Underground Twin Tale Tối (245, 81) +5; Underground Dreadfear Lửa (23, 91) +7; Underground Dreadfear Lửa (54, 10) +6; Underground Dreadfear Nước (65, 239) +7; Underground Dreadfear Gió (150, 232) +8; Underground Dreadfear Đất (154, 53) +5; Underground Dreadfear Tối (238, 171) +8.

**Volcano Ignis (138):** Magma Gladiator Nước (21, 100) +8; Magma Gladiator Tối (227, 170) +8; Magma Hook Gió (43, 201) +8; Magma Hook Nước (50, 159) +8; Magma Hook Đất (51, 30) +8; Magma Hook Gió (119, 221) +8; Magma Hook Tối (182, 226) +8; Magma Shaman Đất (131, 34) +8; Magma Shaman Lửa (209, 101) +8; Magma Shaman Lửa (231, 66) +8.

**Bloody Tarkan (140):** Bloody Tantalus Gió (26, 187) +8; Bloody Tantalus Lửa (28, 26) +7; Bloody Tantalus Đất (208, 110) +7; Bloody Tantalus Tối (233, 55) +7; Bloody Tantalus Nước (240, 182) +7; (Elite) Bloody Tantalus Lửa (20, 54) +8; (Elite) Bloody Tantalus Gió (21, 221) +8; (Elite) Bloody Tantalus Đất (77, 109) +8; (Elite) Bloody Tantalus Tối (239, 27) +7; (Elite) Bloody Tantalus Nước (240, 214) +6.

**Tormenta Island (141):** Storm Guard Nước (44, 223) +7; Storm Guard Nước (84, 242) +7; Storm Reaper Tối (9, 80) +7; Storm Reaper Đất (136, 11) +8; Storm Reaper Lửa (205, 181) +7; Storm Fiend Tối (27, 43) +6; Storm Fiend Đất (162, 42) +8; Storm Fiend Lửa (187, 227) +6; Storm Fiend Gió (216, 111) +8; Storm Fiend Gió (242, 86) +7.

**Twisted Karutan (142):** Twisted Crypta Nước (235, 158) +8; Twisted Gollock Tối (46, 215) +7; Twisted Condra Gió (30, 147) +8; Twisted Condra Gió (34, 57) +6; Twisted Condra Đất (71, 29) +6; Twisted Condra Tối (128, 227) +8; Twisted Condra Đất (163, 21) +8; Twisted Condra Lửa (204, 29) +7; Twisted Condra Nước (236, 230) +6; Twisted Condra Lửa (241, 91) +6.

**Kardamahal Underground Temple (143):** Devil Sword Đất (64, 88) +8; Devil Sword Tối (210, 208) +8; Devil Sword Nước (242, 31) +8; Devil Scythe Lửa (11, 11) +8; Devil Scythe Đất (83, 97) +8; Devil Scythe Gió (241, 88) +8; Devil Sorcerer Lửa (11, 37) +8; Devil Sorcerer Nước (230, 13) +8; Devil Sorcerer Tối (231, 179) +8; Devil Sorcerer Gió (241, 109) +8.

**Swamp of Destruction (144):** Shadow Master of Destruction Lửa (25, 80) +6; Shadow Master of Destruction Lửa (49, 114) +6; Shadow Master of Destruction Đất (61, 164) +7; Shadow Master of Destruction Đất (89, 207) +7; Shadow Master of Destruction Gió (106, 72) +7; Shadow Master of Destruction Nước (145, 91) +7; Shadow Master of Destruction Gió (160, 74) +7; Shadow Master of Destruction Tối (166, 195) +8; Shadow Master of Destruction Nước (178, 124) +7; Sapi Queen of Destruction Tối (136, 177) +8.

**Aquilas Temple (145):** Aquila Warrior Nước (13, 173) +8; Aquila Warrior Đất (85, 217) +7; Aquila Gunner Đất (109, 236) +6; Aquila Gunner Tối (182, 13) +7; Aquila Magician Nước (15, 145) +6; Aquila Magician Lửa (62, 14) +6; Aquila Magician Lửa (88, 15) +8; Aquila Magician Tối (149, 16) +6; Aquila Magician Gió (231, 129) +6; Aquila Magician Gió (234, 158) +6.

**Raklion of Oblivion (146):** Giant Mammoth of Oblivion Gió (31, 100) +7; Giant of Oblivion Gió (23, 180) +6; Giant of Oblivion Tối (37, 14) +7; Giant of Oblivion Tối (60, 67) +6; Giant of Oblivion Lửa (176, 231) +6; Giant of Oblivion Lửa (182, 196) +8; Giant of Oblivion Đất (222, 118) +8; Giant of Oblivion Nước (227, 85) +6; Giant of Oblivion Đất (232, 184) +7; Giant of Oblivion Nước (234, 18) +7.

**Arcana Archive (147):** Specter Scythe Đất (26, 165) +7; Specter Scythe Lửa (124, 30) +7; Specter Scythe Tối (234, 221) +7; Specter Sorcerer Nước (16, 59) +7; Specter Sorcerer Gió (184, 219) +7; (Elite) Specter Sorcerer Nước (94, 86) +7; (Elite) Specter Sorcerer Đất (96, 156) +7; (Elite) Specter Sorcerer Lửa (168, 74) +8; (Elite) Specter Sorcerer Gió (175, 157) +7; (Elite) Specter Sorcerer Tối (219, 144) +6.
