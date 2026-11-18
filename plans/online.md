# Online play: plan

The goal is a web version of the game, playable in a browser, with online race, circuit, battle and stunt
for up to 16 players. Empty race seats can be filled by AI drivers. The online screens look like the game's
own menus.

Online play is a new feature, not part of the original game. It is off by default, it is clearly labelled,
and with it off the game runs exactly as before.

For background on how the game's simulation, inputs and player tables work, and on the arcade Tournament
Edition's network, see `references/online-play.md`. The ONLINE screens are described in
`references/front-end-screens.md` (last section). The backend is documented in `online/README.md`.

## Decisions

These are settled:

| Topic | Decision |
|---|---|
| Style | Rooms, like current online racing games on Steam: a room browser with filters (mode, track, region, free seats), create room (public, or private with a code), join by code, quick match, ready-up, rematch. The host can change settings between races, kick players, hand over host and turn AI fill on or off. A room lasts across races until the last player leaves. |
| Seats | Up to 16 in every mode, from the first online release. There is no 4-player online release first. A 4-seat build may exist only as an internal test step. |
| AI fill | Single race and circuit only, not obstacle or practice. It is optional and set by the room host (default on). Battle and stunt have no AI. |
| Game data | No ROM is needed. The web build ships the game's extracted resources (the same files the Mac and Windows apps read from `Rush2049-Mac/Resources`). The lobby server stores no game data. Peers exchange only a build hash so a room runs one build. |
| New content | Labelled new content is allowed: extra grid positions, extra battle spawn points, new menu text, a "no car-car collision" stunt option. |
| Hosting | Vercel serves the static web build and runs short, stateless functions for sessions, rooms and WebRTC signalling. Room state lives in Upstash Redis (Vercel Marketplace). Gameplay never touches Vercel. |
| Gameplay transport | Peer to peer over WebRTC data channels, in a star around the room host's browser. There is no game server process. |
| Relay | Cloudflare Realtime TURN for peers that can't connect directly. A Vercel function mints short-lived credentials. Fallback if needed: self-hosted coturn on a small VPS. |
| Vercel tier | Pro is available, but no function needs more than the default 300 s. Every function is a short request. A function that runs for 300 s is a bug. |
| Tournament Edition | The arcade TE's nightly time-trial tournaments are not the model. No tournament mode is planned. TE wording and art may only flavour the screens. |
| Order of work | The faithful game is finished and frozen first (the reference version). Everything here except the single-player web host belongs to the separate updated version built from it. |
| Per-player data | The updated version first gives the game's state named C structs inside one contiguous state block (see "Getting to 16 players"). Relocating tables while keeping address arithmetic, and moving state into scattered globals, were both rejected. |
| Web host timing | A single-player web build of the faithful game is a host platform like the Mac and Windows apps, so it can be built now, on the reference version. 16 players, rollback, networking and the lobby wait for the updated version. |

The order is:

1. Reference port finished and frozen.
2. Updated version: named state structs, then the state block in host byte order.
3. 16 players.
4. Online: rollback, Vercel lobby, Cloudflare TURN.

The web host runs alongside all of this.

## What exists now

### The backend (`online/`)

TypeScript for Vercel Functions on the Node runtime. Nothing is deployed and no accounts exist yet;
`online/README.md` lists the deploy steps.

- Lobby functions (`online/api/`, logic in `online/lib/server/`): anonymous sessions; rooms (create, browse
  with filters, get, join by id or code, leave, quick match); host actions (settings between races, kick,
  hand over host); ready-up; start, which produces the match request; finish; rematch vote; presence
  heartbeats.
- WebRTC signalling through Redis mailboxes, with a long poll capped at 8 s. `maxDuration` is 15 s.
- Cloudflare TURN credentials. The key lives only in env vars. Without it, `/api/turn` answers 503 with
  STUN-only servers.
- Rate limits, request size caps, names limited to the game's character set with a blocklist, TTLs on
  every key.
- Storage: an Upstash REST store, and an in-memory store used when the Upstash env vars are unset.
- The peer protocol (`online/lib/protocol/`): a pure, transport-agnostic library with the binary wire
  format, the host's input timeline, prediction and rollback bookkeeping, AI takeover and park events,
  host migration, hash votes and clock sync. It has no DOM, WebRTC or Node dependency, so the web host can
  call it or port it to C.
- Tests (`cd online && npm install && npm test`): unit tests, a 16-player HTTP integration run against a
  local server, and a 16-peer simulation over a lossy, jittery network with a host drop, an AI takeover
  and return, and a forced desync. Every surviving peer ends with the same canonical timeline.

### The ONLINE screens (`game/boot/boot_online.c`)

Built and working in the Mac and Windows apps, with demo data and no networking. Turn them on with
`RUSH_ONLINE=1` (or the Mac user default `Online`), or `tools/playable/run --online`.

- MAIN MENU row 5, the ROM's hidden WEB SITE row, becomes ONLINE. The Dreamcast used this row for its web
  browser, so ONLINE fits the slot.
- The screens run in state `0x10000000`, the game's unused DEBUG state, through one extra branch at the
  state dispatcher `0x800FD238`. Every other state runs unchanged.
- Screens: ONLINE (BROWSE ROOMS, CREATE ROOM, JOIN BY CODE, QUICK MATCH, NAME), CREATE ROOM, BROWSE ROOMS,
  ROOM LOBBY (16 seats in two columns of 8) and ONLINE RESULTS (16 places).
- They are built from the OPTIONS screen's pill objects, row flip, scroll fade and cursor, the game's font
  and text routines, the results table cells and the menu sounds. Game strings are used where they exist;
  new text comes from a host string table drawn with the ROM font.
- Script walks and renders: `tools/playable/scripts/online/` and `tools/render/online_shots.sh`.

What is still demo or missing on the screens:

- Rooms, seats, ready states and result times are static tables. READY runs a 3 s countdown and shows the
  results; no race is run.
- NAME and ROOM NAME cycle preset handles. The game's own high-score name entry is now ported
  (`game/frontend/fe10_ptend.c`) and should replace the presets.
- CHANGE CAR cycles a car number. It should run the game's own car select.
- CREATE ROOM has no TEAMS, POINTS or MINUTES rows yet, though the backend accepts them.
- No preset chat messages, spectating or kick / hand-over controls on the screens yet.

### Not started

- The web build itself.
- Rollback inside the game, the sim/view split and the canonical match start.
- 16-player data.
- The browser glue between the ONLINE screens and the backend.

## The web build

### Route

Compile the game's C to WebAssembly with Emscripten. Write a thin TypeScript host for networking, the
lobby, resource loading and audio. Port the Windows app's renderer to WebGL2.

The game is not hand-translated to JavaScript. That would mean a second copy of 1,664 functions to keep in
sync, and JavaScript numbers are doubles, so every float op would need `Math.fround`; one missed call would
break lockstep. With Wasm, the same verified C runs, and the test suites can run in Wasm too.

### What carries over and what changes

| Piece | Today | Web |
|---|---|---|
| Game code on the 8 MB memory copy (`game/`, `game/runtime/pp_rt.h`) | clang, `-ffp-contract=off` | emcc with the same flags |
| N64 threads (`game/boot/boot_os.c`) | one host thread per N64 thread, exactly one running at a time | a fiber backend (Emscripten fibers on Asyncify) behind the same interface. Emscripten pthreads need SharedArrayBuffer and COOP/COEP headers, and their stacks can't be saved for rollback, so keep them only as a menus fallback. |
| Start cache (`gcb.c` `sa_fork`) | `fork()` on the Mac, re-run in process on Windows | use the Windows path |
| Code guard (`mprotect`) | dev only | off |
| `setjmp` / `longjmp` | yes | Emscripten Wasm exceptions |
| Renderer (`Rush2049-Win/src/hle*.c`) | SDL2 + OpenGL 3.3 | WebGL2 / GLSL ES 3.00. `GL_DEPTH_CLAMP` becomes `EXT_depth_clamp` where present, else a z clamp in the shader. The frame blob can go to a render worker with OffscreenCanvas. WebGPU later. |
| Audio (`Rush2049-Win/src/audio.c`) | SDL pulls from the ring buffer | an AudioWorklet reading the same ring. The MusyX engine and mixer don't change. |
| Input | SDL, keyboard map | the same keyboard map; the Gamepad API standard mapping to N64 buttons |
| Controller Pak | a file in the app's data folder | browser storage, for the local profile and ghosts. Not used online. |
| Game resources | `Rush2049-Mac/Resources` | bundled with the build, fetched by the page and cached in browser storage |

Checks for "no ROM": the web build runs with no ROM present (the web version of `tools/gate/no_rom.sh`), and
the shipped code contains no ROM code bytes (`tools/standalone/check_shipped_code.py`).

## Netcode

### The simulation

- The sim thread calls `race_sim_step` (`0x800E6AF8`, `game/race/sim_step.c`) once per 1/60 s tick. The game
  frame (logic, display-list build) runs every second tick.
- The pads are read every tick. So the network input frame is the 60 Hz tick. One input is 19 button bits
  plus stick x and y, about 5 bytes per player per tick.
- Time comes from the VI count, never a wall clock. Same start state and same inputs give the same result.

### The model: rollback with a host-owned input timeline

Options considered:

| Model | For | Against |
|---|---|---|
| Pure lockstep | simplest | the slowest of 16 players stalls everyone |
| Peer-to-peer rollback mesh | low latency | 120 links for 16 peers; any peer can stall others |
| Rollback with one owner of the input timeline (chosen) | one link per peer; nobody stalls the others; one place decides drops and AI takeover; needs no game data on a server | rollback costs CPU; needs exact determinism |
| Server-authoritative state sync | robust; easy late join | a server must run the game; the game code was never built to apply remote state; high bandwidth |

How it works:

- The room host's browser owns the input timeline. It simulates only its own game, like every other peer.
- Tick T is canonical once the host has sent every seat's input for T.
- The host finalises T when all connected humans' inputs for T are in, or when its clock reaches T + 5.
- A missing input becomes "repeat last": that seat's newest input received so far. The tick records which
  seats were substituted. A player on a slow link still steers, only with more delay, and stalls nobody.
- Peers predict ticks that aren't canonical yet. Their own seat uses its real input, other humans repeat
  their last canonical input, AI and empty seats are neutral. When the canonical tick differs, the peer
  rolls back and re-simulates.
- Input delay is 2 ticks (33 ms). A peer never predicts more than 10 ticks (167 ms) ahead; past that it
  stalls.
- Host messages carry the new ticks plus the last 3 again, and anything unacknowledged is resent after
  120 ms.

All of this is implemented and tested in `online/lib/protocol/`. What remains is the game side.

### Rollback in the game

- Saved state: the 8 MB memory copy, the 256 KB shadow-stack scratch (it holds stack words some functions
  read), and a small host struct (tick counters, audio-drive state, pad layer). Stores mark a bit per 4 KB
  page, so a snapshot copies only changed pages.
- A match runs in the single-threaded stepped mode (`gcb_step` in `Rush2049-Mac/Sources/GameCoreBridge/gcb.c`).
  No N64 thread is ever suspended mid-function, so the memory copy plus the host struct is the whole state.
  The threaded boot path runs only the menus and is never rolled back. If the stepped mode turns out not to
  match the boot path over full races, fall back to the boot path on fibers with full-memory snapshots.
- During re-simulation the display-list build still runs (it writes game state), but drawing is skipped and
  mixer output is thrown away. Only ticks at or past "now" reach the speakers.
- Sim and view: each browser shows only its own player. Anything view-dependent (camera, viewport layout,
  HUD, display-list buffers, maybe listener-relative audio) must never feed the sim. Memory that differs
  between views becomes a "view region", left out of hashes and rollback.

### Float determinism

- Wasm float add, multiply, divide and sqrt are exact IEEE with no fused multiply-add. Keep
  `-ffp-contract=off`. No relaxed SIMD.
- Wasm doesn't fix NaN bit patterns. Count NaNs in the test runs; if any appear, canonicalise them in the
  float store helpers in `game/runtime/pp_rt.h`.
- JavaScript `Math` differs between engines. Build with the Wasm libm and check that the `.wasm` imports no
  `Math_*`.
- Float-to-int conversions already follow MIPS rules through the `pp_rt.h` helpers.
- The game code uses 32-bit N64 addresses, so Wasm32's 4-byte pointers don't matter. Hand-written structs
  keep `offsetof` asserts.

### Match start

Every peer builds the same start state from the match request: mode, track, laps, per-seat car, colour and
kind (human, AI or empty), options and a random seed. This extends the game's deterministic standalone
start (`gcb_standalone_start` in `gcb.c`). Local profiles never enter the match state. Everyone enters the
race at the same start tick.

The backend already produces the match request (`online/lib/server/rooms.ts` `MatchRequest`): settings,
race number, seed, seats, host seat, a fixed host-migration order, `startAt` 5 s after START, start tick 0,
input delay 2 and the build hash.

### Drops, reconnects and late joins

- Race and circuit: after 2 s of silence the host stamps an AI takeover for that seat on a tick, and every
  peer applies it at that tick (the car slot's kind byte and the car's AI flag, see
  `references/ai-drivers.md`). When the player comes back, a human-return event reverses it and the host
  streams the ticks they missed.
- Battle and stunt have no AI, so the car parks with neutral input and is marked DROPPED. Whether a parked
  car still scores is open.
- A drone must be able to pick up a car mid-race (path search in `game/ai/`, drone catch-up `0x800F93A0`).
  This needs a test.
- Late join, reconnect and spectating replay the input log: the joining peer builds the start state and
  fast-forwards without drawing. The log is small (16 x 5 bytes x 60 Hz, about 5 KB/s). No memory snapshot
  ever crosses the network. The protocol supports this; the lobby has no endpoint for mid-race join yet.

### Host migration

- Every peer already receives the host's tick log.
- A peer that hears nothing from the host for 750 ms picks the next seat in the fixed migration order that
  is still human, and the timeline continues there after a short stall.
- Each new host raises an epoch number. A higher epoch always wins; for equal epochs the earlier seat in
  the order wins. A peer that was on the losing side of a split drops those ticks, refetches them and rolls
  back.
- A 2-human room can't tell a dead host from a cut link, so both sides go on and merge when the link returns.

### Desync detection

- Every 30 ticks each peer sends a 64-bit hash of its sim state after that canonical tick.
- Game state holds real C pointers (plans/refactor.md, phase 3). The hash comes from a routine generated from the
  struct map that hashes each pointer as its offset from the state block's start, so it is the same on every
  machine. Mid-match state transfer uses a generated serializer built the same way.
- The host relays all votes. The majority wins; a tie goes to the group holding the earliest seat in the
  migration order. The host can be outvoted.
- A peer in the minority re-syncs by rebuilding from the match start through the canonical log. Dropping
  repeat offenders to AI is left to the web host.

The arcade Rush The Rock exchanged per-link state checksums between linked cabinets, the same idea.

## Getting to 16 players

### Why it needs a refactor

Today every per-player table sits at a fixed address with the next table right behind it. For example the
four player structs at `0x8014A118 + 0x4C * r` end exactly where the car array starts at `0x8014A250`.
Growing a table in place overwrites its neighbour. The full list of these tables is in
`references/online-play.md` ("Player counts and limits").

### The approach

The updated version gives the game's state named C structs inside one contiguous state block:

1. Structs laid over the current memory addresses, so the code reads `car(i)->speed` instead of address
   arithmetic while every byte stays where it is. All reference checks still apply.
2. The block switched to host byte order, so the structs map onto it directly.
3. The per-player arrays grown to 16 inside the block. Sizes are build constants: 4 or 6 for the faithful
   game, 16 for online.

Rollback still saves and restores one block. No per-system save code, nothing forgotten, cheap hashes, and
the existing memory-comparison tools keep working.

`game/` is already being rewritten with named structures (see the main README). Steps 2 and 3 have not
started.

Still to census: place strings past 6TH, minimap marker colours, grid slots per track, the MusyX voice
budget for 16 engines, and the stunt per-player trick tables.

### Per mode

- Race and circuit: 16 seats. Empty seats get drones when the host has AI fill on. Tracks have up to 6 grid
  positions; extra ones are new content, placed behind the existing grid and labelled. Extend the AI
  round-robin table following the game's pattern. Drones share the 4 routes per track. Catch-up is a lobby
  option.
- Battle: 2-16 humans, no AI. Arenas have 4 spawn points; add more around each one, checked against
  drivable collision, as labelled new content. A 16 x 16 score matrix, a larger projectile pool, a kill feed
  in the game's banner style. Optional teams through the game's team table.
- Stunt: 2-16 players, scored per player. Optional "no car-car collision" setting, labelled.
- Camera and HUD: one full-screen view per browser. Today one player count drives both the sim and the
  views. Split "sim players" (all humans) from "view players" (local viewports) by classifying every read of
  the player counts (`0x8014A108`, `0x80151AD0`, `0x80153FD2`) as sim or view.
- Results: a 16-row results screen in the game's style (the game's results drawer is sized for 6 at most).
  Online results don't write local records unless decided otherwise. Match replays come free from the input
  log.

## The online screens: what is left

The screens exist (see "What exists now"). To finish them:

- Wire them to the backend through the browser host: sessions, rooms, ready, start, signalling, TURN.
- NAME uses the game's high-score name entry, limited to its character set. No free text anywhere.
- CHANGE CAR runs the game's own car select locally; confirming sends car and colour to the room.
- CREATE ROOM gets TEAMS, POINTS and MINUTES rows for battle and stunt, and the lobby shows host controls
  (kick, hand over host, change settings between races).
- BROWSE ROOMS: rooms racing now can be joined as a spectator, or into a free or AI seat at the next race
  (or mid-race into an AI seat in race and circuit, by fast-forward).
- LOBBY: preset messages on the C buttons ("READY", "WAIT", "GOOD RACE", "REMATCH?") shown as game banners.
- START: when all players are ready, every peer builds the canonical start from the match request and
  enters the race state at the start tick.
- POST-RACE: online results, then back to the room lobby (next race or rematch; the host may change track)
  or leave to the room browser.
- Menus don't need lockstep. Only lobby state is shared, through the backend. The game's own front end
  stays local and faithful.

TE flavour, used only for wording and look: an original badge in the spirit of the Tournament Network logo
(not the Midway mark), result callouts like "QUALIFIED!" or "TRY AGAIN!" where they fit, and a sync notice
in the tone of "Exchanging data with the tournament server". No cash prizes or coins.

## Hosting, cost and abuse limits

### Why gameplay stays off Vercel

Vercel functions can hold WebSockets, but each connection is pinned to one instance, 16 players may land on
different instances, and connections close at the function's max duration. A 60 Hz relay through Redis
pub/sub would be about 1,000 messages a second per room: slow and costly. So Vercel only does lobby and
signalling, and inputs go peer to peer.

### Layout

- Static web build (Wasm and JS) on Vercel's CDN, from `online/public/`.
- Functions under `/api/`: sessions, rooms, quick match, signalling, TURN, health. Endpoints are listed in
  `online/README.md`.
- Each peer opens an unreliable WebRTC data channel to the room host's browser (15 links at 16 seats). Host
  upload at 16 seats is about 16 x 15 x 5 bytes x 60 Hz, roughly 72 KB/s plus redundancy. That is fine on
  home connections.
- Public STUN for most peers. Cloudflare TURN for the rest. Last resort: relay that one peer's inputs
  through the host over a WebSocket pinned to one Vercel instance.

### Cost (rough; re-check prices)

- Vercel and Redis are used only for lobby and signalling: about 1,800 invocations and 10,000 Redis commands
  per full 16-player race. At current prices that is a few cents per race.
- TURN: only peers that can't connect directly use it, typically 10-20 %. A relayed peer sends about
  1.5 MB per 5-minute race, a relayed host about 20 MB. Cloudflare's free allowance (about 1 TB a month)
  covers roughly 50,000 races with a relayed host; after that about $0.05/GB.
- The main levers are the lobby poll interval, the heartbeat interval and the room list cache.

### Abuse limits

- The host checks input bits, stick ranges and timing windows.
- State hashes with a majority vote; the host can be outvoted.
- Build hashes must match to join a room.
- No free text: preset messages; names from the game's character set with a blocklist.
- Private room codes and rate limits in the functions.
- Input logs kept for disputes and replays.
- A cheating host can only delay or drop inputs. Hash votes and host migration contain that.

## Phases

Sizes: S is days, M is 1-3 weeks, L is 1-2 months.

| # | Phase | Size | Done when |
|---|---|---|---|
| 0 | Spikes: the game and the Windows host under emcc, booting to the title in Chrome; stepped match mode vs boot path over full races; cost per tick and per snapshot in Wasm; drone takeover mid-race; stores to view-dependent memory | M | written results; a choice between fibers and pthreads, and between stepped mode and boot path |
| 1 | Single-player web build: bundled resources, menus, every mode, WebGL2, AudioWorklet, gamepad, browser Controller Pak. Can run now, on the reference version. | L | G-W1, G-W2, G-W3, G-NOROM |
| 2 | Deterministic match core: start from a match request, snapshots, rollback, sim/view split, two clients in one page with simulated lag | M | G-R1, G-V1 |
| 3 | 16-player data: named state structs, host byte order, arrays grown to 16 | L | faithful build unchanged on every existing check; test suites pass in the 16-seat build; G-16 offline (16 seats driven by scripts or drones) |
| 4 | Online at 16 seats: deploy the backend, browser glue, WebRTC star, ONLINE screens on live data, all four modes, grid and spawn points, pools, HUD and results, AI fill, takeover, reconnect by fast-forward, host migration | L | G-N1 at 16, G-AI, G-FE, G-16 |
| 5 | Polish: local split screen plus online, spectating, replays, regional quick match, hardening | M | soak tests |

Phases 2-4 belong to the updated version.

### Checks

- G-W1 Wasm tests: the `game/run_all.sh` suites built with emcc and run under Node pass the same set as
  native.
- G-W2 Wasm side by side: native and Wasm run in lockstep on the same pad scripts (`tools/playable/scripts/`)
  with identical memory every frame.
- G-W3 Browsers: one input log replayed in Chrome, Firefox and Safari (headless) gives identical sim hashes
  every tick. No `Math_*` imports. NaN count.
- G-NOROM: the web build runs with no ROM present.
- G-R1 Rollback: at random points in every mode, restore up to 10 ticks back, re-simulate, and match the
  straight run byte for byte.
- G-V1 View independence: same inputs and different local views give identical sim hashes, audio included.
- G-AI: human to drone and back at random ticks, identical on all clients; the drone finishes.
- G-N1 Soak: 16 headless clients, 30-200 ms latency, jitter, 2-5 % loss, many races, zero desyncs.
- G-FE: pad scripts through ONLINE, CREATE ROOM, LOBBY and START with screenshots; with online off the MAIN
  MENU is unchanged.
- G-16: a 16-car race, a 16-player battle and a 16-player stunt run to results.

## Risks

1. Wasm cost per tick may be too high for a 10-tick rollback. Mitigations: dirty-page snapshots, a shorter
   window, more input delay.
2. View state may leak into the sim, especially audio voice allocation or display-list side effects.
3. The stepped match mode may not match the boot path. The fallback is bigger and slower.
4. Growing the tables touches hundreds of address uses.
5. New content (grid positions, spawns, strings) must stay opt-in and labelled.
6. Safari support for `EXT_depth_clamp`, AudioWorklet and WebRTC details varies.
7. Wasm download size. Use streaming compile and Brotli.
8. Hosting compiled decomp code publicly is a legal call.

## Open questions

- Battle and stunt drops: park, remove, or something else? Does a parked car still give or take points? The
  protocol parks for now.
- Should online results update local records and unlocks? In a room, whose unlocks apply?
- Is local split screen plus online required, or later?
- Is there a written plan for the named-struct refactor, beyond the steps above?

## Key files

- `game/boot/boot_os.c`: thread handover, to become a fiber backend; virtual time.
- `Rush2049-Mac/Sources/GameCoreBridge/gcb.c`: `gcb_step` and `gcb_standalone_start`, the match stepper and
  canonical start.
- `game/race/sim_step.c`: `race_sim_step`, the per-player loops, AI round-robin.
- `game/boot/boot_menu.c`, `game/boot/boot_online.c`: the ONLINE row, state and screens.
- `Rush2049-Win/src/hle_render.c`, `hle_shaders.c`, `audio.c`: the renderer and audio to port.
- `game/runtime/pp_rt.h`: dirty-page tracking, NaN policy.
- `online/lib/protocol/`, `online/lib/server/`: the peer protocol and lobby.
