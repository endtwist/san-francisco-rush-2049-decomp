# game/battle — STATUS (image B 49/49 complete; docs/047-battle-mode.md, docs/068-battle-completion.md)

Validation = `test.sh` differential execution: original MIPS (oracle interpreter
on a real RDRAM dump) vs decompiled C, whole 8 MB RDRAM + return value identical.
Cases with `min_written` FAIL if REF changes fewer bytes (guards against a dump
that already holds the result; added after the wave-1 review refuted A8CC).
**663 cases, 0 failed** (batch 15 lane G; 2 INVALID: 92FE4 constant edits where REF and C both
hit the ROM's FPE), plus the 14-frame emulator-vs-oracle trace around a hit
(`harness --trace battle/hit_k0/h 0 14`: 0 problems). Production build:
`test/prod.sh` (docs/068 sec. 4). Per-function ROM branch-outcome coverage is
printed by test.sh (COV lines); V2/V3 status and the V1 worklist: docs/068 sec. 8.

| function | addr | tier | validation (test.sh case) | state |
|---|---|---|---|---|
| 1 empty fn | A400 | T3 | EMPTY_functions (byte check) | done (the nine other empty ovl2 functions, CB10 CB18 F560 FCD8 90B00 90B08 91640 91648 925C8, are dead in the ROM and their ports were removed, docs/141) |
| player_battle_reset | 0x8038CA24 | T1 | CA24_* | validated |
| init_fx_pools | 0x8038D1A8 | T2 | D1A8_direct + D1A8_dirty* (pools dirtied; mutation-checked) | validated |
| fx_create (IPA) | 0x8038D328 | T1 | D328_* | validated |
| apply_damage | 0x8038D3A4 | T1 | D3A4_* (6) | validated |
| radial_damage | 0x8038D798 | T1 | D798_* (4) | validated |
| wrec_release_fx (IPA) | 0x8038E088 | T1 | E088_* (3) | validated |
| counter_inc / clear | 0x80391490 / 0x803914A8 | T3 | 91490_direct / 914A8_direct | validated |
| hit_event | 0x803914B4 | T1 | 914B4_* (3) | validated |
| spawn_particle | 0x8038D054 | T2 | D054_* (5) | validated |
| place_object (IPA) | 0x8038D200 | T1 | D200_* (9) | validated |
| sonic_ring (IPA) | 0x8038D498 | T1 | D498_* (17) | validated, V3 (mutant kill 155/158 = 98 %) |
| sweep_hit (IPA) | 0x8038DA78 | T1 | DA78_* (5) | validated |
| homing_steer | 0x8038DDDC | T1 | DDDC_* (4) | validated |
| auto_aim | 0x8038F568 | T1 | F568_* (4, incl. captured from FCE0) | validated |
| status_fx (IPA) | 0x8038F938 | T1 | F938_* (8) | validated |
| weapons_update (projectiles) | 0x8038E114 | T1 | E114_* (18: natural, flight frames, edits: car hit, fuse, expiry, arm/drop/unheld mine) | validated |
| battle_frame (top level) | 0x8038FCE0 | T1 | FCE0_* (21: natural + fire each kind 0-8, held fire, drop, ammo-out, timer, both players) | validated |
| smoke trails | 0x8038CB20 | T1 | CB20_* (7) | validated |
| scorch reset | 0x8038A8CC | T2 | A8CC_* (7: 2 natural (0 bytes, idempotent) + 5 dirty-state with min_written; mutation-checked, see doc 047 s6.1) | validated |
| HUD handle release (IPA) | 0x8038A95C | T2 | A95C_* (4) | validated, V3 (mutant kill 34/34) |
| lock-on handle release | 0x8038AA14 | T2 | AA14_* (5) | validated, V3 (mutant kill 14/14) |
| HUD attach | 0x8038C910 | T2 | C910_* (3) | validated |
| battle module init | 0x803908D0 | T2 | 908D0_* (15) | validated, V3 (mutant kill 119/137 = 87 %) |
| HUD teardown | 0x8039244C | T2 | 9244C_* (2) | validated |
| health pickup respawn | 0x80390D38 | T1 | 90D38_* (3) | validated |
| shield pickup respawn | 0x80390B10 | T1 | 90B10_* (3) | validated |
| pickups/armour frame | 0x80390F60 | T1 | 90F60_* (6) | validated |
| pickup table setup | 0x8039133C | T1 | 9133C_* (3) | validated |
| **main** pickup collect | 0x8010D3C0 | T1 | D3C0_* (15: every type 350-360, other, same weapon, untouched, blocked) | validated |
| **main** contact mine | 0x8010C7F4 | T1 | C7F4_* (9) | validated, V3 (mutant kill 93/97 = 96 %) |
| ammo counter HUD | 0x80393518 | T2 | 93518_* (3; DL bytes compared) | validated |
| HUD setup | 0x803925D0 | T2 | 925D0_* (4) | validated |
| scoreboard + hit markers HUD | 0x803936A8 | T2 | 936A8_* (4; DL bytes compared) | validated |
| per-player weapon HUD callback | 0x8038AA8C | T1 | AA8C_* (71; 90/90 branch outcomes, 8 dumps) | validated, V3 (mutant kill 128/157 = 82 %) |
| scorch placement / race-battle HUD | 0x8038A408 | T1 | 8A408_* (29) | validated |
| status icons (carried stack word) | 0x80391650 | T1 | 91650_* (11) | validated |
| weapon icons (carried stack word) | 0x80391864 | T1 | 91864_* (13) | validated |
| battle / coin icons | 0x80391B00 | T1 | 91B00_* (22) | validated |
| stunt / score text | 0x80392894 | T1 | 92894_* (11) | validated |
| health bar callback | 0x80392FE4 | T1 | 92FE4_* (22) | validated |
| **main** dropped bomb | 0x8010C974 | T1 | C974_* (21) | validated |
| **main** score add | 0x800F7E30 | T1 | RULE_7E30_* (4) | validated |
| **main** score reset | 0x800F7E70 | | removed (dead in the ROM, docs/141) | |
| **main** kill credit gate | 0x800C55E4 | T1 | RULE_C55E4_* (5) | validated |

Totals: image B 49/49 (10 empty + 39 hand ports, all validated); main-image
battle handlers 3/3 (0x8010C7F4, 0x8010C974, 0x8010D3C0) and battle rules 3
(0x800F7E30, 0x800F7E70, 0x800C55E4). Registered for pp_call dispatch:
game/battle/battle_adapters.c (48 entries; 7 IPA image-B internals
are called only from C).

Open outside this lane (docs/068 sec. 1.2, 4.3): the merge of 6 wave-2 ports the
battle externals need; the 0x800B6788 argument-order conflict between wave2/ui
and wave2/musyx; the main standings pass 0x800E6AF8 and the leaderboard/award
readers 0x80101904 / 0x80102980 (no port anywhere).
