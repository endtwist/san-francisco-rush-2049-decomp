# 032 — AI Driver Found: 0x800E4B58 (the "walker" IS the AI controller)

## Breakthrough
WRITE watchpoint on an AI car's **gasFlag** (car+0x72C) caught the AI
controller writing it live:

```
Core: BPT: 0x800E52B0 wrote 0x0014B184
$a2 = $a3 = 0x8014AA58   (slot-1 car = AI)
$s2 = 0x8014A250 (car base)  $s3 = 0x808 (stride)
$ra = 0x800E506C  $s6 = 0x80152EE4 (AI state, aiIndex 1)
```

**The function previously labeled "walker" (0x800E4B58) is the AI DRIVER.**
It processes one car at a time and self-calls for the next car
(jal 0x800E4B58 at 0x800E5B3C). Its tail calls the per-car physics
pipeline 0x800E3724 — so the flow is: **AI think → physics step**, per car.

## Method notes (working recipe, after 3 failed sessions)
1. Debug sessions + savestate loads crash the game → boots reset. **Never
   load states under the debugger; navigate the menus instead.**
2. Debug boots are slow: press title/menu buttons at t≈48s.
3. Menu chain to a race: 0x10 (title) then 5× 0x80 (0.5s press/2.5s gap),
   then wait out the countdown.
4. Watchpoints: `bp add <PHYSICAL> <size> 4` (flags=4; no ENABLED bit).
   EXEC bps auto-pause on hit; **never send `run` to a running core** (it
   resets the ROM — the "NOTCOMPILED 80000000" boot signature).
5. gasFlag writes = every frame at 60 Hz → bp hits within seconds.

## AI architecture discovered
- **Car array**: 0x8014A250, stride 0x808. Slot 0 = player, slot 1+ = AI
  (slot-1 = 0x8014AA58 confirmed by watchpoint).
- **car->aiIndex**: s16 at +0x7C6. AI state = 0x80152B2C + 0x3B8×aiIndex
  (952 bytes: +0x00/+0x0C path progress floats, +0x14/0x18/0x1C interpolated
  waypoint xyz, +0x20 progress, +0x24/+0x28 path node indices s16).
- **Waypoint interpolation** (0x800E5000-0x800E5058): lerp of s16 xyz
  between consecutive path nodes by parameter $f0.
- **Steering helper**: 0x800E398C (disasm saved). Final steering via
  jal 0x8008C768 (atan2?) → car+0x720 (f32) + 0x80153F28[ai].
- **Throttle = integral speed controller** (decompiled 1:1 in
  `ai_driver.c`): desired speed × gain − |vel| error → integrators
  0x80153F68[ai]/0x80153F48[ai] → gasFlag clamp [0,1].
- **Mode flag** car+0x7E0 (s16): set from race-progress threshold
  (0x801543CC) and path-index < 0xB.
- Difficulty table: 0x801161D4[type byte @0x801543C8].

## Files
- `SFRush2049-decomp/src/ai_driver.c` — validated throttle controller 1:1
  + architecture map (compile-ready against car_physics.h).
- `SFRush2049-decomp/src/ai_driver_disasm.txt` — full 0x800E4B58..0x800E5CC0.
- `SFRush2049-decomp/src/ai_helper398c_disasm.txt` — steering helper.

## Next (gameplay workstream)
1. Decompile full ai_drive: path-node source ✓ (below), steering math, waypoint advance rate (0x80124470), the 0x800E451C setup.
2. Constants: read 0x80124468/6C/70/74/78 + 0x801543CC from a race dump;
   validate against watchpoint regs.
3. Race logic: car+0x7E0 mode + lap/position tracking (likely near
   0x800D4D84 / 0x800E05F0 called from the driver tail).
4. Game UI/HUD: strings (LAP/TIME/POS) in the 0x8019D934 table → draw fns.
5. Port to Swift behind RUSH_AI=1: 8 AI cars driven by decompiled ai_drive.

## Update: AI ROUTE SYSTEM DECODED (same session, fresh dump)
Fresh live race dump (`/tmp/m64ctl/ai_live.bin`, menus→race, dump @ ~60s)
revealed the route data the driver lerps:

- **Route table @ 0x8012E5E8** (note: `lui 0x8013; addiu -0x1A18` = 0x8012E5E8,
  NOT 0x8013E5E8 — first read used the wrong base and saw zeros):
  4 entries × 8 bytes {+0: node count, +4: node-array pointer}.
- **Node = 8 bytes**: s16 E, s16 U, s16 S (feet!), u8 targetSpeed, u8 flag.
- Route 0: 644 nodes / 12,697 ft, flat 181 ft/s
- Route 1: 650 nodes / 12,822 ft, **per-node 113..180 ft/s — a real
  corner-braking racing line** (peak density ~152-153)
- Route 2: 650 / 12,811 ft, flat 180 (car 1 confirmed on this route)
- Route 3: 651 / 12,837 ft, flat 180
- All are full laps start↔finish at the start line; flags {2 normal,
  3 special ~26-42, 5 rare 9-22 — jump/overtake markers}.
- Target-speed scale const 0x80124454 = 1.4667 feeds the throttle
  controller's `desired`.
- Exported: `SFRush2049-decomp/data/ai_routes_track1.json` (4 routes,
  2,595 nodes total) — ready for Swift AI opponents.
- `ai_driver.c` updated with the route system (compiles clean).
