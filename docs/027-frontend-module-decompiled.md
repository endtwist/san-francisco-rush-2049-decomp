# 027 — Front-End Module Located & Mode-Select Decompiled

**User directive: decompile the game itself — no reimplementations.** This doc
records the discovery of the game's front-end (menus/modes) code module and the
first decompiled menu function.

## The game is module-based

The 645 KB main gamecode blob (0x80086A4C, `gamecode.bin`) does NOT contain the
menus. The front-end is a separately-loaded code chunk:

- **Chunk header @ 0x8038A3E0** (FEDCBA98 magic, size **0x30F80 = 195 KB**)
- Module region 0x8038A3E0–0x803BB360, ~55+ functions (stack-prologue scan)
- **Loads only while menus are up** — during races the memory reads 0x7FFF0BAD
  (loader's unload pattern). Proof: race dumps have no code there; car-select
  dumps (cars/car_00.bin … car_13.bin) have it resident.
- Module-internal calls (e.g. jal 0x80399394) interleave with core-gamecode
  helpers (0x800Bxxxx text/render utilities, 0x800A6244, 0x800ED66C).

Extracted binary: `SFRush2049-decomp/src/frontend_module.bin`.
Disassembly source RAM: `/tmp/m64ctl/rdram_carselect.bin` (de-swapped).

## Menu engine architecture (from ground truth)

READ watchpoint on the "SINGLE RACE" string-pointer entry (0x8019DC14,
physical 0x19DC14) fired at **0x803A6E70** — inside the mode-select screen:

```
lui $t6, 0x8019; lw ... — no! The table is reached INDIRECTLY:
UI context @ 0x8018A4E0 ($s6):
  +0x04  display state (font handle at +0xA0)
  +0x0C  menu-definition struct ptr
  +0x10  string-table base 0x8019D934 (374 strings)
menu def struct: +0x2C u16 first-string-index (mode menu = 184)
string = table[184 + i]   /* i = 0..6 = mode items */
```

Strings 184–190: **SINGLE RACE, PRACTICE, GHOST RACE, CIRCUIT, STUNT,
OBSTACLE, BATTLE** — the ROM's own mode list (matches on-screen menu).

## Decompiled: menu_draw_mode_select (0x803A6B50)

`SFRush2049-decomp/src/menu_mode_select.c` + `frontend.h` — 1:1 with
disassembly (`/tmp/m64ctl/mode_select_disasm.txt`). Behavior confirmed against
the live menu:
- 7-item loop; per-item active check (locked-mode skip) via 0x80399394
- selection @ 0x803B469C → yellow (0x16) vs white (1) text — exactly as seen
- fade-in animation records @ 0x803B42F4 (64 B/item, f32 timer at +0x08)
- title-position calculator 0x800A6244 for the 3D flying title

## Core text primitives identified (decomp targets)

| Addr | Role |
|---|---|
| 0x800B65B4 | ui_text_frame_begin |
| 0x800B42F0 | set_font_size |
| 0x800B74A0 | set_text_color (1 white, 0xA subtitle, 0x16 yellow) |
| 0x800B71D4 | draw_text(x, y, str) |
| 0x800B3F50 | line_height |
| 0x800A6244 | title_pos_calc |
| 0x800ED66C | ui_fade (cos-ish) |
| 0x800BEA3C | draw_underline/quad |

## Implications for the rebuild

The native Mac app's game logic = decompiled front-end + physics + race
modules. The front-end module gives us the REAL mode/menu/race-setup behavior:
menus are data-driven (menu-def structs + string indices), so we can decompile
the screen dispatcher + input handler and port the behavior exactly.

Next decomp targets (in order):
1. Module dispatcher: which function per screen (state var → draw fn table)
2. Input handler: selection state 0x803B469C writes (up/down/A)
3. Race setup: what SINGLE RACE confirm writes into the race config
4. The other screens: track select, car select (same engine, other def structs)

## UPDATE — dispatcher decompiled (ground truth)

Exec bp on `menu_draw_mode_select` (bp add **0x803A6B50** — NOTE: exec bps
need the VIRTUAL address; memory bps need physical) → `$ra = 0x800A08D8` →
**`jalr $v1` at 0x800A08D0**.

The caller is the **UI FRAME DRIVER** at 0x800A04C4 (core gamecode, ~250 instrs,
decompiled to `SFRush2049-decomp/src/ui_frame_driver.c`):

- resets UI state globals, builds the UI display list directly (F3DEX2 words
  via DL cursor @ 0x801497C8)
- switches on UI mode @ 0x80146618 (3 DL-setup variants)
- **walks screen objects and calls `screen->draw(screen->arg)`**:

```
screen object: +0x00 arg (module state struct, e.g. 0x803B4600)
              +0x04 draw_fn (module code, e.g. 0x803A6B50)
              +0x15 flags  (0x80 = active)
current screen index @ 0x801613AC
aux indexed table @ 0x8014BF0 (32-byte stride)
```

This is the game's real UI architecture: core drives, module renders, data
defines screens. Porting the Mac app's menu system = porting THIS mechanism
with the real screen structs.

## Vehicle data set complete
All 14 car-select RAM dumps collected (cars/car_00..13.bin, car_05 re-dumped
and verified distinct). Model-region diff candidates located
(0x8004B000-0x80052000, 0x801A6000-0x801AE000, 0x802F0000-0x802F6000, ...);
per-car F3DEX2 extraction = next vehicles step.

## Lessons (debugger)
- EXEC breakpoints: `bp add <VIRTUAL addr> <size> 8` (e.g. 0x803A6B50)
- MEMORY watchpoints: `bp add <PHYSICAL addr> <size> 2|4`
- `regs` prints the full register dump (use after bp hits)
- Debug sessions boot slower than m64ctl-vis; press buttons late (t~40s+)
  or menus never open (sessions "freeze" at title = idle thread)

## UPDATE 3 — mode-select INPUT HANDLER decompiled (ground truth)

WRITE watchpoint on selection (physical 0x3B469C) fired:
`BPT: 0x80399EC4 wrote 0x003B469C` -> `sw $a0, 0($s1)` = the selection-- in
the UP-navigation of the input handler @ **0x80399D10** (front-end module).

Decompiled: `SFRush2049-decomp/src/menu_input_mode_select.c`. Key mechanics:

- **Button words: current @ 0x801174BC, previous @ 0x801174B4**
  (game-word bits: **UP = 0x800, DOWN = 0x4000**, A = 0x2, B = 0x4, Z = 0x80)
- Selection @ 0x803B469C: UP → sel-1 (wrap 6), DOWN → sel+1 (wrap 0),
  each followed by a locked-item skip loop via menu_item_active (0x80399394)
- **Confirm flag @ 0x803B46A0: 1 = A-pressed, 2 = B/back** (the screen
  transition trigger the dispatcher reacts to)
- Controller state @ 0x8015694C (A/B masks 3 / 0x400)
- Menu sounds: 0x800B5570 (per-button blip), 0x800B5FC4 (confirm blip)
- Layout flag @ 0x803B4678 triggers one-time screen setup (0x803998C0)

This is the game's REAL navigation logic — wraparound, locked-item skipping,
sound feedback, and the confirm/back state machine, exactly as shipped.

## Car-select preview models — status
The two per-car 6.5KB vertex regions (0x802EDC00-0x802EF600,
0x802F0100-0x802F1B00) + strip streams (0x802F1B20, 0x802F44A0) render as a
winding flat ribbon (top-view PBM shows hairpins) — likely the animated
menu backdrop, NOT the car bodies. The textured preview car is drawn via the
frame DL (DE binds seen: 0x80259028, 0x802CF338, 0x802CF0A8, 0x802572A8 —
candidates to decode). Race-time car slots (0x80463A18+) are 0x7FFF0BAD
(unloaded) during car-select.
