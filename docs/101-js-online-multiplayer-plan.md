# 101 — Web build with online multiplayer (battle, race, stunt; up to 16 players): plan

Status: PLAN; the online backend (lobby functions + peer protocol library) now exists in `online/`, sec. 9. Owner decisions recorded in sec. 8 (2026-11-14). Owner request (2026-11-14): a JavaScript/web version of the game with
online battle, race and stunt modes, up to 16 players each; in race modes, AI drones fill empty seats; an
online interface that looks native to the game.

Ground rules carried over: docs/040, docs/056 sec. 9 (V3 bar, no stubs, no invented behaviour in the
faithful game), the memory-mirror model (docs/058), the side-by-side and oracle gates (docs/059, docs/081).
Online play is a new feature. Like EXIT GAME (docs/084), it is opt-in, clearly labelled, and the original
game runs unchanged when it is off.

## 0. Recommendation in one screen

| Question | Recommendation |
|---|---|
| How to get it into a browser | Compile the decomp's C to **WebAssembly with Emscripten**. Write a thin TypeScript host for net, lobby, ROM loading and audio. Port the Windows app's SDL2 + GL 3.3 host (`Rush2049-Win/src`) to WebGL2. No hand translation to JS. |
| Netcode | **Deterministic prediction + rollback on inputs.** The room host's browser owns the input timeline: it orders inputs and substitutes late ones (it simulates only its own game, like every peer). Host role migrates deterministically if the host leaves. Clients compare checksums of the simulation state. AI drones take over a seat on disconnect in race modes. |
| Transport / hosting | **Vercel, distributed (owner).** Vercel serves the static web build and runs stateless Node functions for lobby, room codes, matchmaking and WebRTC signalling, with room state in Redis (Marketplace). Gameplay inputs go **peer to peer over WebRTC data channels** in a star around the room host. No game server process exists. Fallback for peers that can't connect directly: a managed TURN service (sec. 6.5). |
| 16 players | **16 from the first online release (owner: no 4-player-first release).** The per-player tables must be widened before online ships, so the native-struct refactor of the per-player subsystems (sec. 4.1) moves ahead of online. A 4-player online build may exist internally as a test step only. |
| Interface | The game's own main menu, with row 5 (the hidden WEB SITE row) turned into **ONLINE**. One new game-state bit drives the online screens, built from the game's own text objects and font. The game's own car select runs per local player. Race start goes through a canonical, deterministic start path (docs/075). |
| Game data | **No ROM needed** (owner, 2026-11-14): the web build ships the game's extracted resources, like the native apps (`Rush2049-Mac/Resources`). The lobby server stores no game data. |

## 1. History and prior art

### 1.1 Arcade: Rush 2049 Tournament Edition (owner input)

- **Owner input:** the arcade Tournament Edition (TE) had online multiplayer over a T1 network connection,
  the Midway Tournament Network. It was shut down shortly after release. **This is the game's precedent for
  online play**, and the online feature should be presented as a revival of it.
- **What the repo has about that network: nothing.** Searched: docs/091–094, `assets/arcade_cut/` (both
  READMEs) and `tools/arcade/`.
  - The only TE material is the hard-disk filesystem reader. `tools/arcade/fsys.py` handles the TE's MBR
    partition.
  - docs/092 confirms the unseen courses are byte-identical on the TE disk.
  - docs/091 sec. "Reachability in the TE executable" notes one byte, `0x81151856`. It forces 7 available
    tracks and is written only by an unanalysed module around `0x800A30xx`. Its line "Tournament mode is a
    guess" is the only TE-mode note in the repo.
  - No lobby flow, screens, rankings, join method or network UI is documented.
- **Related facts from the rushtherock notes** (Rush The Rock, 1997; facts only, nothing copied):
  - It had **local cabinet linking** for up to 8 cars at once.
  - Its game-level link layer exchanged **per-link checksums of game state**, plus timing and countdown
    corrections. That is the same idea as the desync checksums in sec. 3.
  - It had an operator **tournament mode**: fixed track and car settings, a remote switch box.
  - All of this is cabinet-to-cabinet LAN, not the TE's T1 network. It says nothing about the 2049 TE
    network UI.
- **Worth confirming** (local work only, nothing to download):
  1. Disassemble the TE executable's `0x800A30xx` module (docs/091) and its string table. Look for network,
     ranking, PIN/ID or "tournament" screens.
  2. List the TE disk's files (`fsys.py`) for screen art or fonts the SE disk lacks.
  3. Find out from the owner or the community how TE players joined (player ID/PIN card? operator-scheduled
     events?), whether rankings were shown on the cabinet, and how many cabinets one race could link.

  If the TE has a native online/tournament screen style, the online screens (sec. 5) should take their cues
  from it.

### 1.2 Dreamcast

- docs/090 (string and file-list pass of four DC builds) found:
  - From the Apr 2000 build on, the disc ships a **Planetweb browser**.
  - The executable references a modem, a dial loop and `sg_dpldr.bin`. The home URL is a Rush 2049 site.
    **WEB SITE was a real DC feature.**
  - The Feb/Apr builds have a battle setup with NUMBER OF PLAYERS.
- A scan of the retail (PAL Aug 7) and Aug 1 discs for online terms found:
  - Retail: only "modem".
  - Aug 1: IRC-style JOIN/CHAT strings belonging to the browser's built-in chat.
  - No lobby, host/join or network-race text in the game. **No evidence of online multiplayer on the DC.**
- From general knowledge (unverified here): the DC version had 4-player split screen and no online play.
  SH-4 disassembly would be needed to be sure.
- **So the DC has no online UI to copy.** The native look must come from the N64 front end (and the TE, if
  item 1.1.1 finds anything).

### 1.3 N64

- 1–4 player split screen. Track races are offered only for 1–2 players: the mode table
  `0x803B4679[players*7+mode]` offers only STUNT and BATTLE for 3–4 players (docs/079 sec. 3.1.1). The 3–4P
  race code exists but cannot be reached.
- Battle needs 2+ humans and has **no bots**.
- The game "races at most 6 cars" (docs/066 sec. 13): 4 humans + drones.

## 2. Target architecture and translation route

### 2.1 The three routes

| Route | Performance | Determinism | Single source of truth | Effort |
|---|---|---|---|---|
| (a) Emscripten: the C decomp → Wasm | near native; `pp_ld/pp_st` byte swaps cost a few ops | Wasm f32/f64 is IEEE, no FMA, same binary in every browser (caveats in sec. 3.4) | **yes**: the validated ports run unchanged; the oracle suites can run in Wasm | low–medium |
| (b) C → JS/TS, by hand or mechanically | slower: JS numbers are f64, so every f32 op needs `Math.fround` | risky: one missed `fround` breaks lockstep | no: a second copy of 1,664 functions to keep in sync | very high |
| (c) Hybrid: TS host + Wasm core | as (a) | as (a) | yes | as (a) |

**Recommendation: (a)/(c).** The game itself stays the C decomp compiled to Wasm. Network, lobby glue, ROM
import, audio worklet and page shell are TypeScript. The renderer is the Windows app's C HLE renderer, built
for WebGL2. "JavaScript translation" therefore means a web app (JS + Wasm), not rewriting the game in JS.
Every V3 claim keeps holding because the same C runs.

### 2.2 What compiles as is, and what does not

| Piece | Today | Web |
|---|---|---|
| `gamecore/` (C on the 8 MB mirror, `gamecore/ported/rt/pp_rt.h`) | clang, `-ffp-contract=off` | emcc with the same flags. `pp_p()` and the big-endian accessors are plain C. |
| N64 threads (`gamecore/boot/boot_os.c`) | one host pthread per N64 thread; exactly one runs at a time (baton) | A **fiber backend** (Emscripten fibers on Asyncify) behind the same interface. Only one thread ever runs, so nothing changes semantically. Emscripten pthreads need SharedArrayBuffer plus COOP/COEP headers, and suspended thread stacks can't be saved for rollback; keep them as a menus-only fallback. |
| `fork()` start cache (`gcb.c` `sa_fork`) | Mac fork; Windows re-runs in process | Use the Windows path (deterministic, docs/075). |
| Code guard (`mprotect`) | dev only | off |
| `setjmp/longjmp` (`pp_fault`) | yes | Emscripten Wasm exceptions/longjmp support |
| Renderer `Rush2049-Win/src/hle*.c` (GL 3.3 core) | SDL2 + GL 3.3 | WebGL2 / GLSL ES 3.00. `GL_DEPTH_CLAMP` becomes `EXT_depth_clamp` where present, or a shader-side z clamp. The frame blob `rdl_pack_frame` ("RDLF") can go to a render worker with OffscreenCanvas. WebGPU later. |
| Audio `Rush2049-Win/src/audio.c` | SDL pull from the gcb ring | AudioWorklet reading the same ring. The decompiled MusyX engine and mixer are unchanged (docs/063). |
| Input (docs/061; gamepads) | SDL | Same keyboard map; Gamepad API "standard" mapping to N64 bits; stick into PadState `0x80156CF0` as on the SI path (docs/049). |
| Controller Pak (`osPfs*`, still PLATFORM) | none | A browser-storage Pak for the local profile and ghosts. Not needed online. |
| Game resources | `Rush2049-Mac/Resources` (extracted by `tools/standalone/extract.py`) | Bundled with the web build and fetched by the page (cached in browser storage); no ROM involved. |

### 2.3 Game data: no ROM needed (owner decision 2026-11-14)

- The web build ships the game's extracted resources (the same `Rush2049-Mac/Resources` the native apps read), as
  static files fetched by the page and cached in browser storage. Players need no ROM.
- Gate: the web build runs with no ROM present (the web counterpart of `tools/gate/no_rom.sh`), and the shipped
  code contains no ROM code bytes (`tools/standalone/check_shipped_code.py`), as for the apps.
- The lobby server stores no game data; peers exchange only a build hash so a room runs one build.

This supersedes the earlier "never host ROM data / import the ROM in the browser" plan, which was a planning
assumption, not an owner requirement.

## 3. Netcode model

### 3.1 What the simulation is

- The sim thread `0x800E7808` calls `race_sim_step` `0x800E6AF8` once per 1/60 s tick (docs/064). The game
  frame (render, DL build) runs every 2nd tick.
- Pads are read every tick: `pad_read 0x800E73D8` → `pad_process 0x800E7134` → `car_controls 0x800E681C`;
  `process_inputs 0x800C997C` runs once per game frame (docs/049, docs/061). So the **net input frame is the
  60 Hz tick**. One input is a PadState: 19 button bits plus stick x/y, about 5 bytes per player per tick.
- Timing is virtual: the frame delta comes from the VI count (`boot_os.c`). Wall-clock time never enters the
  sim. **The sim is deterministic.**

### 3.2 Options for 16 players over the internet

| Model | For | Against |
|---|---|---|
| Pure lockstep | simplest | the slowest of 16 stalls everyone |
| Peer-to-peer rollback (GGPO mesh) | low latency | 120 links for 16 peers; NAT/TURN; any peer can stall or cheat on timing |
| **Rollback + server-owned input timeline** | one link per client; nobody stalls others (a late input becomes "repeat last", decided by the server); server referees joins, drops and AI takeover; the server needs no ROM data | rollback costs CPU; needs exact determinism (gates below) |
| Server-authoritative state sync | robust to desyncs; easy late join | the server must run the game (the game data itself could be hosted); the ROM code was never built to apply remote state; large bandwidth |

**Recommendation: rollback with a server-owned input timeline.** Tick T is canonical when the server has
broadcast all seats' inputs for T. Clients predict missing inputs by repeating the last one, then roll back and
re-simulate when the canonical inputs arrive. Default input delay 2 ticks (33 ms); rollback window up to 10
ticks (167 ms). Players beyond that get "repeat last" from the server and see some lag; they don't stall anyone.

### 3.3 Rollback mechanics

- **Saved state:** the 8 MB mirror; the 256 KB shadow-stack scratch (it holds ROM stack words ports read); a
  small host struct (gcb tick counters, audio-drive state, pad layer). `pp_st_*` sets a bit per 4 KB page so a
  snapshot copies only changed pages.
- **The match runs in the single-threaded stepped mode** (`gcb.c gcb_step` ordering: VI retrace, audio, pad,
  `race_sim_step`, frame sync, `race_frame_update 0x800FA9B4`, prep `0x800B811C`, draw `0x800A04C4`). No N64
  thread is suspended mid-function, so the mirror plus the host struct is the whole state. The threaded boot
  path is used only for menus and is never rolled back. Spike S2 proves the stepped mode equals the boot path
  over full races; if not, fall back to the boot path on Asyncify fibers with full-memory snapshots.
- **During re-simulation** the game's DL build still runs (it writes game state); HLE drawing is skipped; mixer
  output is thrown away (only ticks at or past "now" reach the speakers).
- **View vs sim:** each browser shows only its own player(s). Anything view-dependent (camera, viewport layout,
  HUD, DL buffers, possibly listener-relative audio) must never feed the sim. Gate G-V1 checks this; regions
  that differ become "view regions", excluded from checksums and rollback.

### 3.4 Float determinism

- Wasm f32/f64 add/mul/div/sqrt are exact IEEE with no FMA contraction (`-ffp-contract=off` stays). No
  relaxed-SIMD.
- NaN bit patterns are not fixed by the Wasm spec: run a NaN census in the oracle runs; canonicalise NaNs in
  `pp_st_f32/f64` if any appear.
- JS `Math` is not deterministic across engines: build with the Wasm libm; gate that the .wasm imports no
  `Math_*`.
- Float→int: MIPS semantics come from the `pp_rt.h` helpers; HWONLY rows assume native behaviour; gate G-W1
  must pass the same cases.
- Ports use u32 N64 addresses, so Wasm32's 4-byte pointers don't matter; hand structs with `offsetof` asserts
  catch layout changes.

### 3.5 Joining, dropping, AI takeover

- **Race start:** every client builds the identical start state from a "match request" (mode, venue, laps,
  per-seat car/colour/kind, options, seed), extending the deterministic standalone start (docs/075). Local
  profiles never enter the match state.
- **Disconnect in race modes:** the server broadcasts `{tick T, seat s, human→drone}`; every client applies it
  at T (slot kind +7 = 0, car+0x7CA set; docs/066 sec. 9, slot table `0x80153E88 + 8p`). Reconnect reverses it.
  Spike S4: a drone must be able to pick up a car mid-race (path search in `gamecore/ai`, catch-up
  `0x800F93A0`).
- **Disconnect in battle/stunt:** no AI, so the car parks with neutral input, marked DROPPED (Q6).
- **Late join / reconnect / spectate:** the server keeps the match's input log (16 × ~5 B × 60 Hz ≈ 5 KB/s). A
  joining client builds the start state and fast-forwards through the log without rendering. No RAM snapshot
  ever crosses the network.

### 3.6 Desync detection

Every 30 ticks each client sends a 64-bit hash of the sim regions. On a mismatch the majority wins; a minority
client re-syncs by fast-forwarding, or is dropped and its seat goes to a drone (same idea as the rushtherock
per-link state check, sec. 1.1).

## 4. 16-player changes per mode

### 4.1 Why 16 needs a refactor

Every per-player table sits at a fixed ROM address with the next table right behind it (the 4 player structs at
`0x8014A118 + 0x4C·r` end exactly where the car array starts at `0x8014A250`). Growing a table in place
overwrites its neighbour. Ports reach these tables through address literals; a literal-only grep finds:

| Table | Literals | Files |
|---|---|---|
| `0x8014A250` | 317 | 121 |
| `0x80152818` | 375 | 151 |
| `0x8014A108` | 252 | 113 |
| `0x80151AD0` | 226 | 73 |

Generated ports also build addresses from split lui/addiu pairs, so this undercounts.

| Way | How | Risk |
|---|---|---|
| R1. Relocation map (before the refactor) | Move each widened table to an extension region above 8 MB; regenerate `tools/port/port.py` output with a symbol-relocation map; fix hand ports from a census; poison old table tails in debug builds. | Missed references fail silently |
| **R2. Native-struct refactor first (recommended)** | Per-player data becomes C arrays sized by a build constant: 4/6 for the faithful game, 16 for online. | Depends on the refactor (planned last; no committed refactor doc yet, Q3) |

The faithful game stays byte-identical because the sizes are build constants. (Owner: no 4-player-first release, so R2 for the per-player subsystems is on the critical path to online.)

### 4.2 Inventory of 4- and 6-sized structures (from docs; unknowns flagged)

| Structure | Address / function | Size today | Source |
|---|---|---|---|
| Player (input/view) structs | `0x8014A118 + 0x4C·r` | 4 | docs/042, docs/049 |
| Car array | `0x8014A250`, stride 0x808 | 6 used | docs/032, docs/066 |
| Race/battle player records | `0x80152818`, stride 0x3B8, count s16 `0x801543CA` | 6 | docs/047, docs/064 |
| Car slot table | `0x80153E88 + 8p` | 6? | docs/075, docs/066 |
| Counts | players `0x8014A108`, humans `0x80151AD0`, local players `0x80153FD2`, mode `0x8014A110` | 1–4 | docs/042, docs/064, docs/075 |
| Mode-lock table | `0x803B4679[players*7+mode]` | 4 rows | docs/047, docs/079 |
| Pad layer | PadState `0x80156CF0+0x10·port`; CUR u32[4] `0x8013FED0`; stick range `0x80149AF8`; norm stick `0x80140620`; press ticks `0x80149B90+port·0x80` | 4 | docs/049 |
| Sim-step loops | `race_sim_step` per-record loop; AI round-robin table `0x80120E74`; AI list `0x80152808`, wrap `0x8015274C` | 6 | docs/064 |
| Finish/rank | `race_finish_place 0x800D1CE0`, `race_rank_update 0x800D1AB0`: fixed stack arrays that overlap at 7–8 cars | ≤6 | docs/066 sec. 13 |
| Drone catch-up | `0x800F93A0` | 6 | docs/066 |
| Battle score matrix | 4×4 `0x80149428` via `0x800F7E30`; hit-marker ring `0x80395E70` | 4 | docs/047, docs/068 |
| Battle projectile pool | 24 records `0x80399B60`/`0x8039A520` | 24 | docs/047 |
| Teams | team table `0x8012E67C`, colours `0x80138664` | ? | docs/047, docs/075 |
| Arena spawn points | 4 nodes per arena | 4 | docs/069 |
| Player slot objects | `0x80111998 + 0x440·q` | 4 | docs/072 |
| HUD by viewport count | tachometer `0x800EF62C`; viewport layouts | 1–4 | docs/088, docs/053 |
| **Unknown** | place strings past "6TH"; minimap marker colours; grid slots per track; MusyX voice budget for 16 engines; stunt per-player trick tables | – | to census |

### 4.3 Per mode

- **Race** (single race and circuit; owner): 16 seats. Empty seats are filled by drones **only if the room host turns AI fill on** (lobby option, default on). Obstacle and practice get no AI fill. Needs 16 grid
  positions (tracks have up to 6; extra ones are new content, placed behind the existing grid and labelled).
  Extend the AI round-robin table with the ROM's pattern. Drones share the 4 routes per track (docs/033).
  Catch-up is a lobby option.
- **Battle:** 2–16 humans, no bots. Needs 16 spawn points (arenas have 4; place more around each node, checked
  against drivable collision; labelled new content). Score matrix 16×16, larger projectile pool, kill feed in
  the native banner style. Optional teams via the existing team table.
- **Stunt:** 2–16 players, scored per player. Optional "no car-car collision" setting (labelled).
- **Camera and HUD:** online, one local view per browser, full screen. Split "sim players" (all humans) from
  "view players" (local viewports): today one count drives both; a census of reads of `0x80153FD2`,
  `0x8014A108`, `0x80151AD0` classifies each as sim or view. Later: 2–4 local split screen plus online.
- **Results and records:** a 16-row online results screen in the game's style (the ROM's results drawer
  `0x80101D84` is sized for ≤6). Online results don't write local RECORDS unless the owner says so (Q7). Match
  replays come free from the input log.

## 5. A game-native online interface

Fits the existing state machine (docs/042): dispatcher `0x800FD238`; `set_next_game_state` `0x800B5570`; state
change `0x800CA3B4`; front-end handlers register through `boot_overlay_add` (`gamecore/boot/boot_menu.c`).

1. **MAIN MENU entry.** The online build sets row 5's enable byte in the row table `0x803B65E4`, as EXIT GAME
   sets byte 9 (docs/084 sec. 3b). The string pointer for id 172 ("WEB SITE") in table `0x803B65F0` points to a
   host string "ONLINE". Row 5's empty jump-table case (`0x803909B8`) gets a host hook:
   `set_next_game_state(ONLINE)`. The DC shipped WEB SITE as its online feature, so ONLINE belongs in this slot.
2. **One new state bit for all online screens.** Candidate `0x10000000`: the dead DEBUG state, no handler, no
   reader, produced only by the hidden DEBUG row (docs/055). Alternative `0x8000`, after a census of the reads
   of `0x801174B4`. The dispatcher port gets one branch for it behind the online build flag; sub-screens are a
   host sub-state.
3. **Screens**, drawn with the game's own text objects (`0x800B24EC`, `0x80092E2C`, `0x8008E398`), ROM font,
   row highlight easing and menu sounds; input from the game's edge word `0x8015694C`:
   - **ONLINE:** BROWSE ROOMS / CREATE ROOM / JOIN BY CODE / QUICK MATCH / NAME.
   - **BROWSE ROOMS:** a scrolling list of public rooms (name, mode, track, players n/16, region, ping, in
     progress or waiting), with filters (mode, track, region, has free seats) and refresh. Rooms whose race is
     in progress can be joined as a spectator or into a free/AI seat at the next race (or mid-race into an AI
     seat in race modes, via fast-forward).
   - **CREATE ROOM:** room name, public/private (private rooms get a code), max seats (2–16), mode, track,
     laps, AI fill on/off and AI level (race/circuit), catch-up, teams, points/minutes; the host can change
     settings between races, kick players and hand over host.
   - **NAME:** the game's high-score name entry `0x80104704` (needs porting), limited to its character set. No
     free text.
   - **LOBBY:** 16 seats in two columns of 8: name, car, signal bar, READY; "AI" for empty race seats, "OPEN" in
     battle/stunt. The host sets MODE, TRACK, LAPS, AI LEVEL, CATCH-UP, TEAMS, POINTS/MINUTES using the game's
     own option rows and strings where they exist. Preset messages on the C-buttons ("READY", "WAIT", "GOOD
     RACE", "REMATCH?") shown as game banners.
   - **CAR SELECT:** the game's own car select (`0x803A1EAC`, fe10 ports) runs locally; the confirm sends
     `{car, colour}` to the server.
   - **START:** when all are ready, the server sends the match request and start tick; every client builds the
     canonical start (docs/075) and enters race state `0x200000` at that tick.
   - **POST-RACE:** online results, then back to the room lobby (next race / rematch; host may change track)
     or LEAVE to the room browser. Rooms persist across races until the last player leaves.
4. **New strings** (ONLINE, HOST GAME, JOIN, READY, AI, OPEN…) live in a host string table, drawn with the ROM
   font. If the TE check (1.1) finds native network screens, align the wording with them.
5. **Menus don't need lockstep.** Only lobby state syncs (through the server); the game's front end stays local
   and faithful.

## 6. Roadmap, gates, dependencies, risks

### 6.1 Phases (S ≈ days, M ≈ 1–3 weeks, L ≈ 1–2 months)

| # | Phase | Size | Exit gates |
|---|---|---|---|
| 0 | **Spikes.** S1 gamecore + Win host under emcc, boot to title in Chrome. S2 stepped match mode vs boot path over full races. S3 cost per tick and snapshot cost in Wasm. S4 drone takeover mid-race. S5 stores to view-dependent memory (first G-V1). | M | written results; go/no-go on fibers vs pthreads and stepped vs boot |
| 1 | **Single-player web build**: bundled resources, menus, every mode, WebGL2, AudioWorklet, gamepad, browser Pak | L | G-W1, G-W2, G-W3, G-NOROM |
| 2 | **Deterministic match core**: match-request start, snapshots, rollback, sim/view split, two clients in one page with simulated lag | M | G-R1, G-V1 |
| 3 | **Widen per-player data** (R2 native structs for the per-player subsystems, ahead of the rest of the refactor) | L | faithful build byte-identical (sbs, run_all); 16-build oracle suites pass; G-16 offline (16 local seats driven by scripts/drones) |
| 4 | **Online (16 seats)**: Vercel lobby/signalling, WebRTC host star, ONLINE screens, 16 seats in race/circuit/battle/stunt, grid/spawns, pools, HUD/results, optional AI fill, takeover, reconnect by fast-forward, host migration. (A 4-seat build is an internal test step only.) | L | G-N1 at 16, G-AI, G-FE, G-16 |
| 5 | (merged into 4) | – | – |
| 6 | Polish: local split + online, spectate, replays, regional quick match, hardening | M | soak tests |

### 6.2 Gates

- **G-W1 Wasm oracle:** `gamecore/run_all.sh` suites built with emcc and run under Node give the same PASS set
  as native.
- **G-W2 Wasm side-by-side:** native and Wasm in lockstep on the same pad scripts (`tools/playable/scripts`,
  playthrough scripts); RDRAM identical every frame.
- **G-W3 Browser triad:** one input log replayed in Chrome, Firefox and Safari (headless Playwright) gives
  identical sim hashes every tick; no `Math_*` imports; NaN census.
- **G-NOROM:** the web build runs with no ROM present (like tools/gate/no_rom.sh for the apps).
- **G-R1 Rollback:** at random points in every mode, restore k ≤ 10 ticks back, re-simulate, byte match with
  the straight run.
- **G-V1 View independence:** same inputs, different local views → identical sim-region hashes (audio
  included).
- **G-AI:** human→drone and back at random ticks, identical on all clients; the drone finishes.
- **G-N1 Soak:** 16 headless clients, 30–200 ms latency, jitter, 2–5 % loss, N races; zero desyncs.
- **G-FE:** pad scripts ONLINE → HOST → LOBBY → START with screenshot pairs; with online off the MAIN MENU is
  unchanged.
- **G-16:** a 16-car race, 16-player battle and stunt run to results with 0 stubs.

### 6.3 Decomp items that block the web build

From the playthrough gate (docs/095, docs/070 batches 13–14):
- Unported: `0x80104704` high-score / name entry (needed for NAME); `0x80394058` RECORDS; `0x8039C140`
  circuit select; `voice_stop 0x800B438C`; stunt results screen `0x80102448`; battle results `0x80101904`.
- Crashes: ghost race and stunt results fixed in batch 14 item 2; the 2P battle fix (battle scratch
  allocator) is under verification (docs/070 batch 14).
- Controller Pak: no host replacement yet.
- Side-by-side divergence at frame 473 (race-load heap): a fidelity issue, not a determinism one.
- The live functions not yet "done" are a quality bar, not a web blocker, as long as they are ported.

### 6.4 Risks

1. Wasm cost per tick too high for a 10-tick rollback (S3). Mitigations: dirty-page snapshots, shorter window,
   more input delay.
2. View state leaks into the sim (G-V1), especially audio voice allocation or DL-build side effects.
3. The stepped match mode is not faithful to the boot path (S2); fallback costs size and speed.
4. Widening touches hundreds of address uses; refactor timing is unclear.
5. New content (grid positions, spawns, strings) stretches "nothing invented": keep it opt-in and labelled.
6. Safari: WebTransport, `EXT_depth_clamp`, AudioWorklet support vary.
7. Wasm download size: streaming compile, Brotli.
8. Legal: hosting compiled decomp code publicly (same stance as the repo; owner's call).

### 6.5 Server, hosting, cost, anti-cheat (Vercel, distributed)

What Vercel Functions allow (vercel-functions reference): WebSockets work on Node functions with Fluid
Compute, but a connection is **pinned to one instance**, there is **no affinity across connections** (16 players
of a room may land on different instances), and connections **close at the function's max duration** (300 s on
Hobby, 800 s Pro, 1800 s beta). Durable rooms, presence and pub/sub must live in an external store. So a 60 Hz
input relay inside Vercel would mean Redis pub/sub at ~1,000 messages/s per room: slow and costly. Design:

- **Vercel (static + stateless functions):**
  - the web build (Wasm + JS) as static files on Vercel's CDN;
  - `POST /api/rooms` (create; public, or private with code), `GET /api/rooms` (room browser list with filters,
    served from Redis with a short cache), `GET /api/rooms/:id`, quick match (fills the best public room or creates one),
    lobby state (seats, settings, ready flags, host id) in **Redis** (Upstash via Marketplace), with short TTLs;
  - **WebRTC signalling** (SDP offer/answer + ICE) over short HTTP requests or a short-lived WebSocket that
    reconnects with backoff; signalling messages go through Redis, so instance affinity doesn't matter;
  - the lobby functions store no game data; the web build itself (static files) ships the extracted resources.
- **Gameplay, peer to peer:** each peer opens a WebRTC unreliable data channel to the **room host's browser**
  (star, 15 links). The host orders the input timeline, substitutes late inputs ("repeat last") and fans the
  canonical inputs out. Host upload at 16 seats ≈ 16 × 15 × 5 B × 60 Hz ≈ 72 KB/s plus redundancy: fine on home
  connections.
- **Host migration:** the host's tick log is mirrored to every peer (they receive it anyway). If the host drops,
  the next seat in a fixed order becomes host at the last canonical tick, peers reconnect their data channel to
  it through signalling, and play continues (a short stall).
- **NAT traversal:** public STUN for most peers. Peers that can't connect directly need **TURN**, which Vercel
  can't host (it is UDP). Use a managed TURN service with short-lived credentials minted by a Vercel function:
  Cloudflare Realtime TURN (owner decision, sec. 8). Last resort: relay that peer's inputs through the host over a WebSocket pinned
  to one Vercel instance (only host + that peer use it, so affinity is not needed).
- **Cost** (rough, unverified): Vercel functions run only for lobby/signalling (seconds per player per match);
  Redis commands per room are in the hundreds, not per tick; the main variable cost is TURN bandwidth for the
  peers that need it.
- **Anti-cheat basics:** the host validates bit and stick ranges and timing windows; state checksums with
  majority vote (the host can be outvoted); build and ROM hash must match (hashes only); no free text (preset
  messages; names from the game's character set with a blocklist); private room codes and rate limits in the
  Vercel functions; input logs kept for disputes and replays. A cheating host can only delay or drop inputs, and
  checksums plus host migration contain it.

## 7. Open questions for the owner

1. **Q1 ROM data:** confirm the web build hosts no ROM-derived data. May a server ever hold it (e.g. a referee
   sim)? The plan says no.
2. **Q2:** Online-4 first, then 16: acceptable? (Answered: no, sec. 8.)
3. **Q3 Refactor:** is there a written native-struct refactor plan? Can the per-player subsystems go first?
4. **Q4:** which modes count as "race" for AI fill: single race only, or also circuit, obstacle, practice?
5. **Q5:** new content (extra grid positions, battle spawns, "no collision" stunt option, host strings) OK as
   labelled extras?
6. **Q6:** battle/stunt disconnect: park, remove, or other? Does a parked car still give or take points?
7. **Q7:** should online results update local RECORDS/unlocks? In lobbies, whose unlocks apply?
8. **Q8:** server stack (Go vs Node), regions, who runs and pays for hosting.
9. **Q9:** local split screen plus online: required, or later?
10. **Q10 TE network:** can the owner or community confirm how TE players joined (IDs/PINs, rankings,
    scheduling), so the ONLINE screens can echo it?

### Critical files

- gamecore/boot/boot_os.c (thread baton → fiber backend; virtual time)
- Rush2049-Mac/Sources/GameCoreBridge/gcb.c (gcb_step, gcb_standalone_start: match stepper and canonical start)
- gamecore/race/sim_step.c (race_sim_step 0x800E6AF8, per-player loops, AI round-robin)
- gamecore/boot/boot_menu.c and the dispatcher 0x800FD238 (ONLINE row and state)
- Rush2049-Win/src/hle_render.c, hle_shaders.c, audio.c (WebGL2 / WebAudio host)
- gamecore/ported/rt/pp_rt.h (dirty-page tracking, NaN policy, extension region)

## 8. Owner decisions (2026-11-14)

| Question | Decision |
|---|---|
| Q1 ROM-derived data on the web build or any server | Superseded 2026-11-14: **no ROM is needed**; the web build ships the extracted game resources (the in-browser ROM import was a planning assumption, not an owner requirement). The lobby server stores no game data. |
| Q2 Ship 4-player online first, then 16 | **No.** The first online release has 16 seats; per-player widening (sec. 4.1, R2) comes first. |
| Q4 Which modes get AI fill | **Single race and circuit.** Not obstacle or practice. **AI fill is optional, set by the room host.** |
| Q5 Labelled new content (extra grid positions, battle spawns, new menu text) | **Yes.** |
| Hosting | **Vercel, distributed** (sec. 6.5): static build + stateless lobby/signalling functions + Redis; gameplay peer to peer over WebRTC around the room host. |
| Online style (after docs/102) | **Traditional online multiplayer with rooms**, like current online racing games on Steam: a room browser (public rooms, filters by mode/track/region/players), create room (public or private with code, max seats up to 16, host settings), join, quick match, host controls (kick, settings, AI fill), ready-up, rematch. The TE's nightly time-trial tournaments (docs/102) are **not** the model; its wording and art may only flavour the screens. No tournament mode is planned. |
| TE prior art | The owner supplied the Tournament Edition disk `sf2049-chd/sf2049tea.chd` (git-ignored). Its network/tournament UI is being analysed (docs/102) to guide the ONLINE screens. |

| Q8 TURN relay and Vercel tier | **Cloudflare Realtime TURN: chosen by the owner (2026-11-14)** (free allowance ~1 TB/month, then ~$0.05/GB; prices to re-check at sign-up); fallback: self-hosted coturn on a ~$5/month VPS. Owner has **Vercel Pro**, but no function needs more than the default 300 s: every function is a short request (rooms, matchmaking, signalling); gameplay never touches Vercel. A function reaching 300 s is a bug. |

Relay traffic estimate: only peers that can't connect directly (typically ~10–20 %) use TURN. A relayed peer sends
~5 KB/s (~1.5 MB per 5-minute race); a relayed host ~70 KB/s (~20 MB per race). 1 TB covers ~50,000 races with a
relayed host.

Still open: Q3 (refactor plan), Q6 (battle/stunt disconnect), Q7 (records/unlocks), Q9 (local split + online),
Q10 (TE join flow, partly answered by docs/102).

### Sequencing (owner decision 2026-11-14)

All of this plan (per-player widening, refactor, web build, online) starts only after the main port is complete,
in a separate **updated version** derived from the frozen **reference version** of the faithful port (docs/056
sec. 9, "reference version first"). The per-player refactor (sec. 4.1, R2) is the first step of the updated
version, not a change to the reference.

### Owner decisions 2026-11-14 (later): named state structs, and the web host now

**Per-player data (replaces R1 / R2 in sec. 4.1).** The updated version first gives the game's state named C
structs that live INSIDE one contiguous state block: (1) structs laid over the current RDRAM-mirror addresses, so the
code reads `car(i)->speed` instead of address arithmetic while every byte stays where it is (all reference gates
still apply); (2) the block switched to host byte order so structs map onto it directly; (3) the per-player arrays
grown to 16 inside the block. Rollback still saves / restores one block (no per-system serialisation, no forgotten
state, cheap desync hashes, the existing RDRAM-comparison tools keep working), and the code stays readable and
maintainable. Rejected: relocating tables while keeping address-arithmetic code (hard to update), and moving state
into scattered native globals (rollback would need save code for every piece).

**Web host now (on the reference).** A web build of the faithful game is a host platform like the Mac / Windows
apps, so it may be built while the reference is still being finished: Emscripten compile of the unchanged C, a
WebGL2 renderer (from the Windows app's HLE renderer), AudioWorklet audio, keyboard / gamepad input, the game's
extracted resources bundled (no ROM needed), and a fiber thread backend for boot_os whose behaviour must be identical
(gate: the playthrough / modes scripts in Wasm vs native, same RDRAM). It ships the single-player reference game in
a browser; 16 players, rollback, networking and the lobby wait for the updated version.

Updated order: reference port finished and frozen -> updated version -> named state structs (1, 2) -> 16 players
(3) -> online (rollback, Vercel lobby, Cloudflare TURN). The web host runs in parallel now.


## 9. Built so far: the online backend (`online/`, 2026-11-14)

The server side and the netcode library of sec. 3 and 6.5 exist in [`online/`](../online/README.md). It is
TypeScript for Vercel Functions on the Node runtime. Nothing is deployed and no accounts exist; the README lists
the owner's deploy steps.

- **Lobby functions** (`online/api`, logic in `online/lib/server`):
  - anonymous sessions;
  - rooms: create (public, or private with a 6-character code), browse with filters and short caching, get, join
    (by id or code), leave, quick match;
  - host actions: settings between races, kick, hand over host;
  - ready-up, start (produces the match request: seat → player / AI / empty, seed, fixed host-migration order,
    start time and tick), finish, rematch vote;
  - presence heartbeats.

  Also: WebRTC signalling through Redis mailboxes (short poll or a long poll capped at 8 s), Cloudflare TURN
  credentials (key only in env vars; a clear 503 when unset), health, rate limits, names restricted to the game's
  character set with a blocklist, and TTLs on every key.
- **Storage:** an interface with an Upstash REST implementation, and an in-memory one used automatically when the
  Upstash env vars are unset.
- **Peer protocol** (`online/lib/protocol`, pure and transport-agnostic):
  - a versioned binary wire format;
  - the host's input timeline: input delay, a deadline, "repeat last received", canonical broadcast with
    redundancy and retransmit;
  - prediction and rollback bookkeeping;
  - AI takeover, park and human return as tick-stamped timeline events;
  - host migration with epochs, sync of missing ticks and split-merge;
  - 64-bit hash votes with a majority rule, and clock sync.
- **Tests:** 62, all passing (`cd online && npm install && npm test`). They are unit tests, a 16-player HTTP
  integration run against a local server, and a 16-peer simulation over a lossy, jittery network with a host
  drop, an AI takeover and reconnect, and a forced desync. Every survivor ends up with the identical canonical
  timeline.

Not built: the game side (web build, rollback in the game, sim/view split, canonical start from the match
request), the 16-player data (sec. 4), and the browser glue between the ONLINE screens (docs/103) and these
endpoints.
