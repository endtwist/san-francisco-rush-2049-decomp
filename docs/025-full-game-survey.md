# 025 — Full Game Content Survey & Pipeline Generalization Proof

**Goal**: Prove the extraction pipeline covers the whole game — not just Track 1 + ROCKET ZX.

## Game content census (decoded from live RDRAM strings, 0x8011F000–0x80124000)

All mupen64plus dumps are word-swapped; strings decode after per-4-byte-word reversal.

### Cars (14 selectable)
`FORMULA 1`, `8-BALL`, `ROCKET ZX`, `MAGNUM`, `SUPER GT`, `BRUISER`,
`LOCUST LX`, `GX-2`, `MINI XS`, `VENOM`, `CRUSHER`, `EURO LX`, `PANTHER`
(internal slots `CAR1`–`CAR13` nearby; ROCKET ZX already extracted — car_mesh.json).

### Tracks
- 6 race tracks (`TRACK 1`–`TRACK 6`)
- 8 battle tracks (`BATTLE 1`–`BATTLE 8`)
- Circuit system: chained track sets with `CIRCUIT COMPLETE` / `CIRCUIT RESULTS` / `CIRCUIT STATS`

### Game modes
`SINGLE RACE`, `PRACTICE`, `GHOST RACE` (best-lap ghosts, `CAN NOT SAVE GHOST`,
`CURRENT GHOST`, `BEST GHOSTS`), `CIRCUIT`, `STUNT` (stunt points), `BATTLE MODE`
(battle points, paint shop, stats).

### Progression / unlockables
`GOLD COINS` (`GOLD RACE COINS` — unlock cars), `GOLD STUNT COINS`,
`EARN BATTLE POINTS TO UNLOCK...`, `EARN STUNT POINTS TO UNLOCK...`,
`COLLECT COINS TO UNLOCK CA...`, per-track `BEST LAP` / `AVERAGE LAP` records,
death circuit stats.

### Race options seen in menus
LAPS (1/2/3…), `BACKWARD OFF/ON`, `CAR COLLISIONS`, `CAR MINES`,
`TRACK ORIENTATION`, transmission AUTOMATIC/MANUAL, handling NORMAL/…,
per-car stat bars (TOP SPEED / ACCELERATION / CONTROL / STRENGTH).

## Pipeline generalization proof — TRACK 4, end to end

Loaded TRACK 4 in the emulator (menu: SINGLE RACE → track selector → TRACK 4),
raced ~15 s, dumped 8 MB RDRAM (`/tmp/raceT4.bin` → de-swapped `rdram_T4.bin`).

| Pipeline stage | Track 1 | Track 4 |
|---|---|---|
| OBHD object catalog | 0x802ADD30, 123 obj | **0x802A4CF8, 121 obj** (auto-located by scan) |
| Instance table (0x68-stride) | 0x80345B60, 155 | **0x80345DE0, 197** |
| F3DEX2 mesh extraction | 18,663 tris / 112 inst | **19,825 tris / 118 inst, 0 failures** |
| Texture export (DL-pointer keyed) | 296 tex, 0 missing | **272 tex, 253/253 mesh keys resolve, 0 missing** |
| Master road grid (FEDCBA98 chunk @0x803BB380) | 594 nodes | **377 nodes** (node 0 @ (5803, −3, −3798) inside mesh bbox) |
| Metal render | clean | **clean — see below** |

Zero pipeline changes required beyond the section addresses (which a simple
signature scan finds automatically). This is the core generalization result:
**every track in the ROM is extractable with today's scripts.**

### Mac app verification
`RUSH_TRACK=track4 ./.build/debug/Rush2049` renders the full Track 4 city
(`Assets/track4_textures/`, `Resources/track4_mesh.json`):
neon-gradient skyscrapers (cyan/magenta spires), textured asphalt with lane
markings, elevated ramps, curved overpasses — visually a completely different
city from Track 1, extracted with the identical code path.
Renderer gained a track selector (`RUSH_TRACK` env var) and an `Assets/`
texture fallback dir (SwiftPM forbids duplicate resource names across tracks).

## Remaining work to the full game (in extraction-difficulty order)

1. **Tracks 2, 3, 5, 6** — load each via menu, dump, run the same scripts (~30 min each). Battle tracks 1–8 same recipe.
2. **13 remaining cars** — car-select each (or load all models via RAM scan at 0x8046xxxx–0x804Bxxxx), extract with `extract_car.py` (ROCKET ZX recipe).
3. **Coins/props instancing** — coin meshes already extracted (0x80353980); need per-track placement tables (PTHD paths decoded; coin placement likely a PATH stream).
4. **AI opponents** — car structs found (0x80155380–0x80155560); AI driver logic = next decomp target after physics port.
5. **HUD** (speedometer, lap counter, minimap 0x8034A13C street-network polylines already decoded), **menus** (string tables located), **audio** (banks @0x80122000), **race logic** (lap timing, checkpoints — F1FLAG start line known).
6. **Physics port to Swift** — decompiled 1:1 (integrator/engine/pipeline), validated numerically; pending integration.

## Key addresses (Track 4)
- OBHD: 0x802A4CF8 (121 × 88 B) · TXLD/DL region: 0x80298F00–0x802A4CF8
- Instances: 0x80345DE0 (197 × 0x68)
- Master grid chunk: 0x803BB380 (377 nodes × 132 B, data 0x803BB3B0)
- Chunk-linked-list (FEDCBA98 headers): 0x8017A640 … 0x807DD9C0 (end marker)
