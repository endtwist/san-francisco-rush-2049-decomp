# 035 — Decompiled front-end runs the app's mode-select

The app's menus are now driven by the ROM's own decompiled menu logic, not a
reimplementation. User directive (this turn): use the decompiled rendering/menu
code for the front-end, not a lookalike.

## Architecture

```
Swift (Game.swift)                    C (RushFrontend target)
  keyboard edges ──► button words ──► fe_tick_mode_select()   [decompiled 1:1]
  selection ◄─────── fe_selection()      │
  confirm   ◄─────── fe_confirm()        ▼
                                     RAM model
  fe_globals.bin  (0x80110000..0x801A0000, live RDRAM slice)
  fe_module_state.bin (0x803B0000..0x803C0000, live RDRAM slice)
```

- `Sources/RushFrontend/fe_menu.c` — byte-faithful port of
  `menu_input_mode_select.c` (0x80399D10, ovl1) + `menu_item_active`
  (0x80399394). Only the memory access is redirected: `FE8/FE16/FE32` macros
  index the two RDRAM slices instead of dereferencing N64 addresses.
- The slices are raw big-endian RDRAM from a live car-select session
  (`rdram_carselect_ds.bin`, front-end module resident, magic FEDCBA98 @
  0x8038A3E0 verified). They carry the REAL state: string table @ 0x8019D934,
  UI context/menu defs, buttons words, controller state, item-activity table,
  selection/confirm.
- `Sources/UI/Frontend.swift` — Swift bridge: loads slices + `rom_strings.json`
  (373 strings extracted from the table), translates keyboard to game button
  words (UP=0x800, DOWN=0x4000; Enter→ctl A bits; Esc→ctl B 0x400), ticks,
  reads back ROM state.
- `MenuOverlay.swift` renders FROM the decompiled state: strings from the ROM
  table (first index 184 from the live menu def via ui-ctx 0x8017A4E0),
  item-active from the ROM table, yellow highlight = selected.

## Validation (C harness `/tmp/fe_test.c`, real slices)

```
first string idx: 184          <- SINGLE RACE, matches live menu def
initial selection: 0
item 0..5 active: 1           <- ROM progression row 1
item 6 active: 0              <- BATTLE locked (row @ 0x803B4679, idx @ 0x8014A108)
after DOWN: selection = 1 (buttons word consumed to 0x1)   x3 -> 3
after UP:   selection = 2, 1
after A (ctl=3, clean frame): confirm = 1
```

Visual: `RUSH_SCREEN=modeSelect` — menu renders with SINGLE RACE highlighted
yellow, BATTLE greyed, driven entirely by ROM state. Screencap verified.

## Bugs found & fixed on the way

1. **Wrong progression-index address**: `lh -0x5ef8($t6)` with `$t6=0x80150000`
   is **0x8014A108**, not 0x80150108 (sign-extended offset is subtracted!).
   With the wrong address the row was all-zero → infinite locked-skip loop
   (the ROM's own loop would hang the same way).
2. **Endianness**: slices are big-endian RDRAM. Per-word bswap fixes u32
   reads but shifts u16/u8 by 2 within each word. Correct fix: keep memory
   big-endian, make all accessors assemble by bytes (`FE16(a) = B[a]<<8|B[a+1]`),
   writes disassemble by bytes (`fe_w32`). This makes lw/lh/lb semantics exact
   on any host.
3. `((int8_t))x` double-paren casts are invalid C — parser sees a parenthesized
   type-name. Single cast required.

## What is ROM-true vs. app-side (labeled, not hidden)

ROM-true (decompiled code / ROM data): selection movement, wraparound,
locked-item skip, A/B confirm, string list, item activity, menu def first-string
index, button-word consume behavior.

App-side (pending): glyph rendering (AppKit fonts until the ROM font bitmap
@ font struct 0x801597F0 is extracted — 0x800B71D4 draw path documented);
car-select/track-select handlers (ovl1 functions mapped, not yet ported);
sound blips (audio subsystem not yet ported).

## Files

- `Rush2049-Mac/Sources/RushFrontend/include/fe_port.h` — RAM model + accessors
- `Rush2049-Mac/Sources/RushFrontend/fe_menu.c` — decompiled logic
- `Rush2049-Mac/Sources/UI/Frontend.swift` — Swift bridge
- `Rush2049-Mac/Sources/Resources/fe_globals.bin` / `fe_module_state.bin` — RDRAM slices
- `Rush2049-Mac/Sources/Resources/rom_strings.json` — 373-entry string table
