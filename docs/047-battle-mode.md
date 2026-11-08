# 047 — Battle mode: weapons + image B (ovl2) decompiled and validated

**Area:** M5 battle mode (docs/040 A.4.7). **Code:** `gamecore/battle/`
(`test.sh`, `STATUS.md`), tools in `tools/battle/`.
**Bottom line:** the complete battle weapons simulation of image B — firing,
projectile flight for all 9 weapon kinds, homing, mines, sonic ring, swept
car collision, world impacts, explosions, damage/kill credit, shields/armour,
smoke trails, pools/init/teardown — is decompiled to platform-clean C and every
function is validated by **differential execution against the original MIPS on
real battle-mode RDRAM dumps** (whole 8 MB RDRAM + return value byte-identical).
Status at the end of this session: **image B 42/49** (10 empty + 32
decompiled, all validated), plus the main-image **pickup** (`0x8010D3C0`) and
**contact-mine** (`0x8010C7F4`) handlers; `gamecore/battle/test.sh` runs
**172 differential cases + a production link check, all PASS**. Open: 7 HUD
draw functions and the main-image `0x8010C974` (§7).

## 1. What image B ("ovl2") actually is

- ROM `0xB6FEC4`, raw DEFLATE 23,639 B (pointer word `D_8002B024` @ ROM
  `0x2BC24`) → 43,888 B at `0x8038A400` (text to `0x80393B34`, data to
  `0x80394F70`, BSS to `0x8039B440`). `tools/battle/ovl2_extract.py`
  re-inflates it and checks sha256 `b55fc2d1…` (MATCH). Boundaries (49
  functions, 10 empty) from `SFRush2049-decomp/asm/us/ovl_b/extents.json`.
- It is **not battle-only**: it is resident in every race dump checked
  (`rdram_race2_true.bin`, `rdram_T4.bin`, …: 9,677/9,677 words identical) and
  holds the race HUD + stunt names too. The battle code runs only when
  gameplay mode `0x8014A110 == 6` (verified in a live battle capture; normal
  races read 0): `0x800FA9B4` then calls `0x8038FCE0` (frame update) and
  `0x80390F60` (HUD draw).
- The WPR_/WFX_/BCOIN_/HEALTHBAR names in docs/034/040 are **asset name
  strings in image B's data** (`0x80394B80+`), not function names.
- Battle requires 2+ players: the front end's mode-lock row is indexed by the
  player count `0x8014A108` (rows @`0x803B4679`, 7 bytes): 1P row has BATTLE
  locked, 2P row unlocks SINGLE/PRACTICE/STUNT/BATTLE (captured screens).

## 2. Validation method (new infrastructure)

`gamecore/battle/test/mipsi.c` is a small R4300 user-mode interpreter (integer
64-bit GPRs, COP1 single/double FR=0, branch-likely, lwl/lwr/swl/swr, a
deterministic Count) used **only as an oracle**. For each case the harness:

1. loads a real RDRAM dump (gz, word-swap auto-detected against image B's
   first words), applies optional *documented* state edits;
2. reaches the call context — a direct call with explicit register args, or
   runs a ROM parent (e.g. `0x8038FCE0`) in the oracle until the target is
   entered the k-th time (captures IPA s-register arguments for free);
3. REF = original MIPS from that context; CAND = the decompiled C, whose
   not-yet-decompiled callees (main-image services) are executed by the oracle
   through the single dispatch `bx_ext_invoke` (`test/bx_ext_oracle.c`);
4. PASS iff all 8 MB of RDRAM and v0/f0 are identical; the case also prints
   the REF instruction count and bytes written (so trivially-empty paths are
   visible).

The C is independent host code (arm64, `-ffp-contract=off`), so an oracle bug
would have to be reproduced bit-for-bit by the C to hide; differences found so
far were all real decomp errors (see §4). Production builds link
`src/bx_ext_stub.c` instead: every un-wired external is a loud
`STUB: battle ext call 0x…` (checked by `LINK_production` in test.sh).

Memory model: all state through `bx_mem.h` accessors on a big-endian RDRAM
mirror (`BS8/BU16/BF32/WU32…`, ROM virtual addresses, pointers stay u32);
temporaries a callee needs by address go to a scratch tail (`0x80800000+`,
never compared). Float constants are written by bit pattern (`FC(0x3E4CCCCD)`).

## 3. Ground-truth captures

Private emulator copy `/tmp/m64-battle/` (glide64 + my input plugin + a
`poke`/`dumpn <prefix> <n> <stride>` command set; never touched /tmp/m64ctl).
Navigation (screenshots in `/tmp/m64-battle/s*.png`): START → PLAYERS 2 →
JUST PLAY ×2 → SELECT MODE: BATTLE → BATTLE 1 / 10 points → both cars →
battle (`gm 6`). Savestate `battle_start.st`.

- `battle_start` — right after spawn.
- `battle_kN` — P1 given weapon kind N (`+0x384`, ammo `+0x385` poked) and
  fired once with Z (fire mask lives in the player's input block `+0x3C`;
  Z = `0x2000`). Live projectile records for kinds 2/3/7, casing list for 1.
- `fl_*` — flight sequences (every 3rd frame × 24 per kind), scanned with
  `test.sh --scan <dump> 8038E114`; kept frames that reach distinct branches:
  `fl_k2_005` lob bounce, `fl_k3_006` mine landing + WPR_MINE drop,
  `fl_k3_017` held mine, `fl_k0_007` wall hit + HIT_WALL decal,
  `fl_k4_007` expiry/release.
- `race_t1` — docs/016 single-race dump (image B resident, gm 0).

Weapon injection is a state edit done in the emulator; everything after it is
the game's own code. Harness-side edits (armour bit, moving P1 onto a
trajectory, fuse timers, fire button bits) are listed per case in
`test/cases.c` and are applied identically to REF and CAND.

## 4. What the code does (facts established by the decomp)

- **Player record** `0x80152818`, stride `0x3B8`, count s16 `0x801543CA`:
  `+0x384` weapon kind (8 = none), `+0x385` ammo (-1 none), `+0x386` health
  s16 (800 full; pickup `0x8010D4D0` refills to 800), `+0x388` last hit,
  `+0x38C` status (1 armour timer, 2 shield bubble w/ phases 8 grow / 4 hold /
  0x10 shrink, 4 = armour damage ×0.2f), `+0x380` input block, `+0x3A4` mine
  arm state, `+0x3AC` refire timer, `+0x3B0/+0x3B4` auto-aim pitch/yaw.
- **Projectile record** 0x68 B, pool `0x8039A520` (24 @`0x80399B60`), list
  `0x8039A530`: owner car, hit mask, kind, flags (0x10→0x20→0x40 spawn phase,
  0x80 impact, 2 landed, 1 deflected), life `+8`, age `+0xC`, radius `+0x10`,
  velocity `+0x14`, position `+0x20`, previous `+0x2C`, 3×3 `+0x38`,
  spark `+0x5C`, objects `+0x60/+0x64`.
- **Per-kind behaviour** (life / radius / speed / damage): 0: 4 s, 0.5,
  1000/s, 400 · 1: casing-ejecting gun, 0.25, 2000/s, 114 · 2: lob, 2.5 g
  gravity, bounces ×0.9, fuse explodes, 800 · 3: mine — held on the car, drop
  on fire, ×0.9 drag, settles (|v|<10) into a WPR_MINE object, 960 · 4:
  homing missile (`0x8038DDDC` turns ±0.04/±0.03 rad toward the nearest enemy
  in a 45° pyramid < 2000), speed → 100, 960 · 6: thrust 800/s², 520 · 7: sonic
  ring (`0x8038D498`): radius from `0x8012E70C`, 800/400/200 damage tiers with
  330000-unit impulse + 66000 up · other: 2000/s, 80.
- Explosions: `0x8038D798` radius² 900 (projectiles) or 400 (main-image
  caller `0x8010D2C4`), damage `((r²-d²)/r²)² × magnitude`, ×0.35 through a
  kind-5 shield within |angle| < 1.35. Direct hits ×0.35 when deflected.
- `0x8038D3A4` damage: skips dead car / same car / same team
  (`0x8012E67C`); health wraps through s16 **before** the ≤ 0 test; kill →
  `0x800C55E4(src car, dst car, 1)` and car `+0x640 = 1`.
- Hit/score events `0x803914B4` add to the 4×4 score matrix
  `0x80149428` via `0x800F7E30(a, b, c)` (third argument was a hidden live
  register — found by the diff, see below).

**Bugs the differential tests caught** (all fixed before PASS): the score
call's third argument (a2 left live by the ROM); kind-7 ring placement only on
the creation frame (ROM branches *past* the `jal 0x8038D200`); the shield
status mask is `& -0x1F` (keeps bit 0), not `& ~0x1F`.

## 5. Constraints / gotchas for integration

- Compile with `-ffp-contract=off` (MIPS has no FMA; contraction changes
  binary32 results) and no fast-math. `x + 0.0f` adds are deliberate.
- Many image-B functions use IPA private conventions (arguments in s-regs,
  callee-clobbered s-regs). The C versions take normal parameters; the test
  adapters document which register each came from.
- `bx_mem` must cover `BX_MEM_SIZE` (8 MB + 256 KB scratch).
- External services still behind `bx_ext_invoke` (production STUB until the
  owning workstream wires them with `bx_ext_set_impl`): pools `0x8008E3C0` /
  `0x800AFA84` / `0x800B0550`, scene objects `0x8008E398` / `0x8008D0C0` /
  `0x8008E06C` / `0x8008C074` / `0x8008D870` / `0x8008D6FC`, matrices
  `0x8008D6B0` / `0x80090F44` / `0x80090E9C` / `0x8009EA68` / `0x8008B32C` /
  `0x800A61B0` / `0x8009E820`, angle `0x8008C768`, random `0x8008B2E4`, world
  raycast `0x800ADD58`, effects `0x800AF06C` / `0x800AEFE0` / `0x800ABCC8` /
  `0x800A78BC` / `0x800B24EC` / `0x800AF5E0` / `0x80092E2C`, sound
  `0x80090254` / `0x800B61A8` / `0x800B358C`, kill credit `0x800C55E4`,
  score `0x800F7E30`. The list is the exact contract surface (arg registers
  in `src/bx_ext.h`).
- The ROM reads an uninitialised stack slot in `0x8038D054` for type > 3
  (never observed; port uses 0.0f) — labelled in the source.

## 6. Status table

Authoritative per-function table with case names: `gamecore/battle/STATUS.md`.

| group | functions (ROM addr) | cases |
|---|---|---|
| frame + projectiles | FCE0 frame, E114 projectiles, CB20 smoke trails | 46 |
| weapon helpers | D054 spark, D200 placement, D328 fx create, D498 sonic ring, DA78 sweep hit, DDDC homing, E088 release, F568 auto-aim, F938 shield/armour | 42 |
| damage/score | D3A4 damage, D798 radial, 914B4 hit event, 91490/914A8 counter, CA24 player reset | 17 |
| pickups | 8010D3C0 collect (main), 8010C7F4 contact mine (main), 9133C setup, 90D38/90B10 respawn, 90F60 pickups+armour frame | 34 |
| lifecycle | 908D0 init, D1A8 pools, 9244C teardown, 925D0 HUD setup, A8CC scorch reset, A95C/AA14 handle release, C910 HUD attach | 26 |
| HUD draw | 93518 ammo counters, 936A8 scoreboard + hit markers (display-list bytes compared) | 7 |
| empty | 10 × `jr ra; nop` | byte check |

HUD-drawing cases set the display-list cursor `D_80149438` (null between
frames in a dump) to `0x807C0000`, so the emitted Gfx command bytes are part
of the compared RDRAM.

### 6.1 Correction (wave-1 review): idempotent-state cases

The reviewer (doc 051) refuted "scorch_reset 0x8038A8CC validated by A8CC_* (2)":
both cases wrote **0 bytes** in REF because the captured dumps already hold the
reset values, and deleting the C zeroing loop still passed. Fixed:

- `Case.min_written` (harness): a case with it set FAILS if REF changes fewer
  bytes than that ("path not exercised"), so a dirty-state case cannot silently
  degrade back into an identity.
- New A8CC cases (synthetic input run through BOTH the ROM code and the C):
  `A8CC_battle_dirty`, `A8CC_race_dirty` (whole state 0x80399A70..0x80399AD9
  filled with a nonzero pattern, REF writes 104 bytes), `A8CC_dirty_bdc0` /
  `A8CC_dirty_bdc81` (D_80140BDC = 0 / 0x81: callee's not-found path, handle 0),
  `A8CC_dirty_slot0` (the "SCORCH_MARK" resource slot aliased into slot 0, so
  the lookup start index a2 = 0 decides the handle).
- Mutation results (each break applied to a scratch copy, then discarded):
  loop deleted / loop end -4 / loop start +4 / u8 store dropped / u16 store
  dropped / a1 wrong / a2 = 1 -> all FAIL. The two original cases still pass
  the loop deletion (kept: they cover the natural idempotent state and catch
  a wrong a1).
- Not observable, by construction of the callee (documented, not a test gap):
  a3 = (s8)(BDC-1) vs BDC or unsigned — 0x800B24EC clamps a3 to BDC-1 and
  re-sign-extends it, so those mutants are equivalent; the 5th argument
  (sp+0x10 = 1) is never read by 0x800B24EC.
- C re-checked against the ROM disassembly (tools/battle/disasm.py fn
  0x8038A8CC): sb/sh at 0x80399A70/72, a3 = sll/sra 24 of (lbu BDC)-1,
  a2 = 0, sp10 = 1, unrolled loop zeroes 0x80399A74..0x80399AD7. Matches.
- Same weakness found in `D1A8_direct` (init_fx_pools, 0 bytes written):
  added `D1A8_dirty` / `D1A8_dirty_k2` (pool headers + storage dirtied, 825
  bytes written, min_written 64). Mutations (second pool call removed,
  count 0x96->0x95, size 0x40->0x3C) all FAIL.
- Audit: every validated function now has at least one case in which REF
  writes a nonzero number of bytes.

## 7. Open items

- Image B, not decompiled (7): `0x8038AA8C` (7.8 KB per-player HUD
  callback installed by `0x8038C910`), `0x8038A408` (game caller
  `0x80090AF8`), `0x80391650` / `0x80391864` / `0x80391B00` (status icons,
  "%sG1", battle coins; `0x80391650` carries an s6 value across calls in a
  stack spill slot, like E114's f22 — needs a carried-state parameter),
  `0x80392894` (score/stunt text), `0x80392FE4` (input).
- Main image: `0x8010C974` (2,636 B, calls `0x8038D798` with 400.0/1600).
- Note on naming: `0x80390F60` is NOT a HUD draw (doc 040's guess) — it is
  the pickup-respawn + armour-flash pass that runs right after the frame
  update; `0x80390B10` / `0x80390D38` are its shield / health respawners.
- A per-frame emulator trace (consecutive dumps around a hit) to validate the
  oracle itself against the hardware model end-to-end.
- Mac-app wiring (integration step, not this workstream): call
  `b_803908D0_battle_init` on battle load and `b_8038FCE0_battle_frame` per
  frame when gm == 6, and wire the externals above.
