# 055 — DEBUG, PATH EDITOR and WEB SITE: leftover menu entries with no code behind them

Workstream "debugmenu". Code: `gamecore/debugmenu/` (STATUS.md). Tools: `tools/debugmenu/`.
Test: `gamecore/debugmenu/test.sh` (178 checks, PASS).

## Verdict

The three strings are items 5, 7 and 8 of the **MAIN MENU** (game state 0x10). They are
leftovers from a shared menu. There is **no debug menu, path editor or web browser in the
N64 ROM**: the code for them was never built into this version.

| item | in shipped game | if forced on (RAM patch) | what the ROM does on A |
|---|---|---|---|
| 5 WEB SITE | hidden: static table byte = 0 | visible, selectable | **empty jump-table case**: the menu tears down and rebuilds itself, still in state 0x10 |
| 6 CHEATS | hidden until the button code below | — | next state 0x08000000 (cheat menu, handler 0x8039C910) |
| 7 DEBUG | hidden: table byte = 0, **and** L must be held | visible only while L is held | next state **0x10000000**, which has **no handler** anywhere: black screen, all input ignored, soft-lock |
| 8 PATH EDITOR | hidden: table byte = 0 | visible (the menu has room for 8 rows, so it is drawn at the bottom edge) | **empty jump-table case**, same as WEB SITE |
| 9 EXIT GAME | hidden: table byte = 0 | drawn below the screen (off-screen) | sound-thread command 1 (stop music), command 7 (stop all voices), then calls 0x800EE7AC, which is an empty `jr ra`. The menu rebuilds. |

How each item is gated:
- **Build constant, not a flag.** The per-item enable table is ovl1 static data at
  0x803B65E4, inflated from ROM 0xB5C534: `01 01 01 01 01 00 00 00 00 00`.
- No instruction in main or ovl1 writes the table. The lui/addiu/load/store xref scan
  (`tools/debugmenu/xref.py 803B65E4`) finds only the one read at 0x8038F748, and no data
  word points into it.
- The table is reloaded from ROM every time ovl1 is loaded. So without patching memory,
  WEB SITE, DEBUG, PATH EDITOR and EXIT GAME are unreachable.
- DEBUG has a second gate: `main_menu_item_active` (0x8038F744) clears item 7 unless game
  button 0x100 (**L**) is set in the OR of all held buttons, 0x80156944.

**Developer feature that IS reachable in the shipped game: a build stamp.** Hold **C-Up +
C-Down + C-Left + C-Right** (exactly those, controller 1) on the MIDWAY legal screen at boot.
The game draws **`Built 07-17-00 02:26:18`**.
- Draw callback: 0x803A6A28, MIDWAY screen element 0x803B4280.
- Condition: `*(u32*)0x80156978 == 0x3C000`.
- Format string: "Built %s %s" at 0x803B87E8.
- Date and time strings: ROM 0x2F060 and 0x2F06C, which load to 0x8002E460 and 0x8002E46C.

Emulator: `docs/055-midway-plain.png` vs `docs/055-midway-build-stamp.png`.

![build stamp](055-midway-build-stamp.png)

## Evidence

### Menu definition

- The string table pointer array is at 0x8019D934, indexed by def-table ranges (doc 039).
  Main menu = def+0x28 = strings 167..177:
  PLAYERS, RECORDS, OPTIONS, AUDIO, VIDEO, WEB SITE (172), CHEATS (173), DEBUG (174),
  PATH EDITOR (175), EXIT GAME (176), JUST PLAY.
- The main-menu draw (0x803ADDA8, doc 042) loops `i = 0..9` and draws string `167 + i` only
  if `item_active(i)`.
- The strings are pointed to only from this table: 0x8019DBE4..0x8019DBF0 are the sole
  pointers to them. "CHEATS" also exists as string 195 (another menu) and once more at
  0x8019E279, which is a different table.

### Handler 0x80390418 (state 0x10), decompiled in `gamecore/debugmenu/debugmenu.c`

- Input comes from the any-port edge word 0x8015694C:
  - START: select PLAYERS and activate.
  - A: activate the selected item.
  - B: go back (next state 4).
  - D-Left / D-Right on PLAYERS: player count down / up, capped by the leading run of
    connected pads.
  - D-Up / D-Down: move the selection, skipping inactive items, wrapping at 10.
- Activation (0x803B6A70 = 1) frees the 10 item objects. It then jumps through table
  0x803B9404:

```
0 PLAYERS  -> 0x20        5 WEB SITE    -> (0x803909B8: nothing)
1 RECORDS  -> 0x2000      6 CHEATS      -> 0x08000000
2 OPTIONS  -> 0x200       7 DEBUG       -> 0x10000000
3 AUDIO    -> 0x800       8 PATH EDITOR -> (0x803909B8: nothing)
4 VIDEO    -> 0x1000      9 EXIT GAME   -> 0x800C87F4(); 0x800C878C(); 0x800EE7AC()
```

- Afterwards 0x803B65DC = 0, so the next frame re-runs screen setup 0x8038FFD8. For items
  5, 8 and 9 the menu therefore rebuilds in place.

**State 0x10000000 is dead:**
- Dispatcher 0x800FD238 tests the bits 0x2, 0x40000000, 0x4, 0x8, 0x10, 0x2000, 0x20, 0x40,
  0x4000, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x04000000 and 0x08000000. It has no
  branch for 0x10000000.
- The state-change function 0x800CA3B4 has no enter action for it.
- Of the 171 reads of the state word 0x801174B4, none tests bit 28. I checked every
  `sll …,3` and `lui 0x1000` near those reads; all are index arithmetic.
- The only place that produces 0x10000000 is the `lui $a0,0x1000` at 0x80390984 (DEBUG).

The same table shows that WEB SITE, DEBUG and PATH EDITOR are not unfinished N64 screens.
They are dropped entries of a menu shared with other builds. EXIT GAME's empty
0x800EE7AC looks like a stubbed "quit to OS".

**EXIT GAME's sound commands.**
- 0x800C87F4 and 0x800C878C take the mutex queue 0x80142728 and allocate a message
  (0x80091B00).
- They set opcode byte +2 to 1 or 7 and post it to the queue 0x801427A8 of thread
  0x800992AC (doc 041).
- That thread dispatches on table 0x80123A8C:
  - opcode 1 (0x800993EC) calls 0x80096238 when the current song 0x80110240 is ≥ 0, then
    sets the song to -1;
  - opcode 7 (0x800998CC) flags every voice in the list at 0x80149868 and frees two lists.
- Calling these "stop music" and "stop all voices" is my reading of those two bodies. It is
  not validated further.

### Main-menu CHEATS unlock (the one hidden item a player can reach)

- At the end of every main-menu frame, if 0x801164A1 == 0, the handler stores
  `cheat_seq_step()` (0x8038F648) there.
- The active sequence is 0x803B4278. Setup points it at entry 21 of the 22-entry table
  0x803B3460 (stride 0xA4) whenever CHEATS is still locked.
- Entry 21 is one step: **hold L + R + C-Up + C-Right, press Z**.
- Each step must come within 1.0 s (clock 0x8002EB90) of the previous one. Any other press
  or held button resets the sequence.

Verified in the emulator: the unlock byte goes to 1 on the Z frame
(`fixtures/emu_run1_trace.log` F 1176), and CHEATS appears
(`docs/055-mainmenu-cheats-unlocked.png`).

Entries 0..20 are the cheat menu's own codes:
- The cheat menu (0x8039CF80) calls the same detector and stores the result into
  0x8011648C[idx], so 0x8011648C..0x801164A1 is one 22-byte unlock array.
- `tools/debugmenu/cheatseqs.py` prints all 22 sequences.
- `cheat_seq_select` 0x8038FF90 has no static caller; the cheat menu inlines it at
  0x8039CA60 and 0x8039CB9C.
- Which cheat each code unlocks belongs to whoever ports the cheat menu (state 0x08000000);
  I did not map it.

### "Path editor" traces elsewhere (developer heritage, not a feature)

- The AI path code draws the on-screen error "Corrupt Maxpath Data" (0x80120E50) at
  (0x50, 0xA0) when its path-distance check fails (0x800E4F54).
- While a track is loaded, RDRAM 0x80151FE0 holds the source asset path of the
  checkpoint/route file, e.g. `Art/Track1/Paths/track1cp.txt` and
  `Art/Track4/Paths/track4cp.txt`.
- That path string is not plain text in the ROM. It arrives inside a compressed track
  resource.
- These are the files a PC-side path editor would write. The N64 build only reads their
  compiled form.

## Emulator captures (`tools/debugmenu/m64dm.c`, private copy of the frontend driver)

Setup:
- Run `tools/debugmenu/run_emu.sh`. It builds into /tmp/m64-debugmenu, uses its own cfg and
  save dir, and never touches /tmp/m64ctl.
- Scripts and traces are in `gamecore/debugmenu/fixtures/emu_run{1,2}_*`.
- New op: `force8 ADDR:VAL` re-writes a byte every frame. It was used to set 0x803B65E9,
  0x803B65EB, 0x803B65EC and 0x803B65ED to 1 once the main menu was up (ovl1 resident).

| shot | what |
|---|---|
| `055-mainmenu-rom.png` | shipped main menu: 5 items |
| `055-mainmenu-cheats-unlocked.png` | after L+R+CU+CR, Z: CHEATS appears (no patch) |
| `055-mainmenu-patched-noL.png` | table patched, L not held: WEB SITE, CHEATS, PATH EDITOR (DEBUG hidden) |
| `055-mainmenu-patched-L.png` | table patched, L held: DEBUG appears in row 8, PATH EDITOR/EXIT GAME pushed off-screen |
| `055-after-website.png` | A on WEB SITE: menu rebuilt, still state 0x10 (same for PATH EDITOR, EXIT GAME) |
| `055-sel-exit-offscreen.png` | selection on EXIT GAME (index 9): no visible highlight, it is below the screen |
| `055-sel-debug.png` → `055-after-debug-black.png` | A on DEBUG: state 0x10000000, black screen; A/B/START 350 frames later change nothing (trace F 2341-2397) |
| `055-midway-plain.png` / `055-midway-build-stamp.png` | MIDWAY screen without / with all four C buttons |

Every page the hidden entries can open has been captured. DEBUG opens nothing (black screen);
WEB SITE, PATH EDITOR and EXIT GAME open nothing.

## Validation (A.2 rule 1)

`gamecore/debugmenu/test.sh` checks the following.

1. **ROM provenance**
   - ovl1 inflates from ROM 0xB5C534 to 194,128 bytes.
   - The ovl1 code [0x8038A400, 0x803B4278) in all three fixture dumps is byte-identical to
     it.
   - The item table and the build strings come from ROM bytes.
2. **Differential**
   - Seven functions run against the ROM's own code: 0x8038F744, 0x8038F648, 0x8038FF90,
     0x80390418, 0x800C87F4, 0x800C878C and 0x803A6A28. The ROM code runs in the vendored
     mipsi oracle, on emulator dumps.
   - PASS requires identical external call logs (arguments from registers and stack),
     identical return values and an identical 8 MB RDRAM.
   - Instruction coverage is 100% everywhere except the handler: 386/388 there. The two
     missing instructions are unreachable copies of delay-slot instructions.
3. **Emulator replay**
   - The button script of the real run is pushed through the port, starting from the dump
     taken in that run.
   - The port's selection, next state and unlock byte equal the emulator trace on all 34
     events: the cheat code from the ROM dump, then 30 events from the patched dump
     (WEB SITE, PATH EDITOR, EXIT GAME, DEBUG → 0x10000000). The ROM oracle agrees on every
     frame.
4. **Mutations** (STATUS.md): seven targeted mutations each make the suite fail.

## Limits / open items

- External callees (sound effects, item objects, screen setup 0x8038FFD8, the item
  animation 0x8038F79C, text/box draws) go through `dm_call_hook`. Its default is a loud
  `STUB:` line. In the validation they are logged no-ops, not executed.
- The frontend workstream owns 0x8038FFD8, 0x8038F79C and the draw chain.
- `gamecore/frontend` already has a T1 `fe_main_item_active_8038F744`. Mine is the same
  logic on the core mirror. At integration, keep one of them; both are validated.
- I did not map which cheat each of the 21 cheat-menu codes unlocks, and did not decompile
  the cheat menu (0x8039C910).
- "Stop music" / "stop all voices" are readings of the sound thread's opcodes 1 and 7, not
  validated further.
