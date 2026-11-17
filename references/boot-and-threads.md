# Boot, threads and the main loop

How the cartridge starts: from the IPL3 jump to 0x80000400 through the thread set-up to the game
thread's `game_loop`, which runs once per game frame for as long as the console is on. It also lists
the threads the game creates, how they wait on each other, and the libultra behaviours the game depends on.
For the resource tables and the decompressors see rom-and-resources.md; for the front-end states the
boot reaches see front-end-screens.md.

## Memory layout after power-on

The IPL3 copies the first megabyte of game code and data (cartridge 0x1000..0x101000) to RDRAM
0x80000400 and jumps there. Everything else is loaded later by the game's own code.

| range | what | loaded by |
|---|---|---|
| 0x80000000..0x80000400 | exception vectors, OS boot info (`osTvType` at 0x80000300) | IPL3 / `osInitialize` |
| 0x80000400..0x8002AF80 | boot segment code: libultra, libc, libm, the scheduler, inflate, the MusyX SDK | IPL3 |
| 0x8002AF80..0x8002E8E0 | boot segment data | IPL3 |
| 0x8002E8E0..0x80086A50 | boot .bss (cleared by the entry code), thread stacks, the inflate windows | entry |
| 0x80086A50..0x8010FD80 | game code image, text | main thread, inflated from ROM 0xB0CB10 |
| 0x8010FD80..0x801249F0 | game code image, data | same |
| 0x801249F0..0x8017A640 | game .bss (cleared by the main thread) | main thread |
| 0x8038A400.. | overlay region: image A (front end, ROM 0xB5C534, 194,128 bytes inflated, data from 0x803AF978) or image B (battle HUD, ROM 0xB6FEC4, data from 0x80393B34) | `playgame_state_change` on state changes |

The two overlay ROM offsets are stored at 0x8002B020 (image A) and 0x8002B024 (image B). Both images
start at 0x8038A400, so the same address is a different function depending on which image is
resident. For example 0x8038A400 is the title screen `fe_pak_check_screen` in image A and an empty
function in image B.

RDRAM 0x80000400..0x80002400 is byte-identical to ROM 0x1000..0x3000, and the first word at
0x80000400 is 0x3C088003. That word is a quick way to tell whether a RAM dump is in N64 byte order:
some emulator dumps store RDRAM word-swapped (each 32-bit word byte-reversed), others store it as
the console sees it, and there is no marker in the file. Swapping an already correct dump scrambles it.

## Boot sequence

The boot spine is in `game/boot/boot_spine.c`.

1. `entrypoint` 0x80000400 (assembly) clears 0x58170 bytes from 0x8002E8E0, sets sp = 0x80086A50
   and calls `main` 0x800020F0.
2. `main` 0x800020F0 (the libultra-style boot main) calls `osInitialize`, reads 16 words from
   the PI at 0x00FFB000 with `osPiReadIo`, and creates and starts the idle thread (id 1,
   priority 2). It never returns.
3. `idle_thread_entry` 0x800021A4 starts the PI manager (`osCreatePiManager`, priority 150, a
   200-entry queue at 0x8002EE08), drops its own priority to 0, creates and starts the main
   thread (id 6, priority 4) and then spins on `b .` forever. It is the thread that runs when
   every other thread is waiting.
4. `game_init` 0x80002238, the main thread:
   - writes the FPU control register (`__setfpcsr` 0x800049F0, value 0x01000E00: flush denormals,
     trap on invalid, divide by zero and overflow);
   - creates four message queues (0x80035410, 0x80035428, 0x8002ECF8 with 60 slots, 0x8002ECC0);
   - picks the VI mode from `osTvType` (`vi_mode_index` 0x80001DFC: NTSC 0, PAL 14, MPAL 28) and
     starts the scheduler (`osCreateScheduler` 0x80000450 on the scheduler record 0x8002E8E8,
     priority 12, one field per retrace message);
   - invalidates the caches over the game image area and inflates the game code image from ROM
     0xB0CB10 to 0x80086A50, then clears the game .bss 0x801249F0..0x8017A640;
   - creates the loader thread (id 8, priority 3) and its idle token queue 0x80035440, and the
     sim thread (id 5, priority 7);
   - runs `game_late_init` 0x800EEA7C (heaps, the three 140,832-byte frame buffers, display-list
     pools, the voice manager and with it the audio threads, the VI tick, the font lock 0x801461D0);
   - creates the game thread (id 7, priority 5) and starts it unless s8 0x8002B028 is set;
   - stores 0xABF at 0x80142D90, waits on queue 0x8002ECF8 for a message whose first halfword
     is 0xABE, clears 0x80035472 and then calls `frame_event_dispatch` 0x800EE5DC in an endless loop.
5. `game_thread` 0x800024FC writes the FPU control register again and calls `game_loop`
   0x800FD464 forever.

The game state word 0x801174B4 holds its static value 0xFFFFFFFF until the game thread's first
pass. Its first real value is 1 (power-on set-up), which `playgame_state_change` turns into
state 2, the start-up screen.

### Timing of the boot on hardware

The CPU count register runs at 46.875 MHz, which is 781,250 counts per 60 Hz field. The count is
already well above zero when the game's code starts (the PIF and IPL3 have run): an emulator capture
shows about 6.4 million counts at `osInitialize`.

| event | VI field (emulator) |
|---|---|
| `osInitialize`, the main thread starts inflating the code image | 0 |
| code image inflated (the main thread is busy for about 22 fields) | 0..21 |
| sim thread: `pad_init` 0x800E7710 calls `osContInit` | 22 |
| `game_late_init`, controller bit pattern written | 22 |
| first `pad_read` 0x800E73D8 | 23 |
| game thread: `input_init` 0x800E7038, first `game_loop` | 24 |
| state 2 (start-up screen) | 47 |
| title screen (state 0x40000000) | 227, 180 fields after state 2 |

`osContInit` waits until 500 ms (0x0165A0BC counts) have passed since power-on before it talks to
the controllers. On the console that time is already over when it runs, because the main thread
spent the first 22 fields decompressing. `input_init` then waits while the controller bit-pattern
byte 0x80111950 still reads 0x80 (a byte compare); on hardware the pattern is already written by
then and the loop does not spin.

### Power-on paths through the front end

From state 2 the start-up screen (`fe_startup_screen` 0x8039A2A0, the MIDWAY legal screen) runs a
3-second jingle deadline and requests the title (state 0x40000000). On its first pass it also
calls `pak_system_init` 0x800A4508 with the error callback `pak_error_box` 0x800DE20C, which
starts the Rumble Pak thread.

| at power-on | result |
|---|---|
| no input | the title waits for START; it does not start the attract demo by itself |
| a controller has a Controller Pak with room for a save (pak present, enough free pages, a free note) | the title moves on to state 4 at once |
| START on the title, then nothing | state 4's 5-second deadline starts the attract demo (state 8) |
| START held on any controller when state 2 first runs | state 0x04000000, the CONTROLLER PAK manager screen `fe_pak_screen` 0x803990D0 |
| the four C buttons held (controller 1) on the MIDWAY screen | the screen also shows the build stamp, see hidden-and-cut-content.md |

## Threads

Every thread the shipped game creates, with the id and priority it passes to `osCreateThread`
0x80006F30. Higher numbers run first.

| id | entry | name | priority | created by | job |
|---|---|---|---|---|---|
| 1 | 0x800021A4 | `idle_thread_entry` | 2, then 0 | `main` | starts the PI manager and the main thread, then idles |
| 6 | 0x80002238 | `game_init` (main thread) | 4 | idle thread | boot, then the `frame_event_dispatch` loop |
| 4 | 0x8000063C | `__scMain` | 12 | `osCreateScheduler` | the scheduler: retrace, RSP and RDP messages, task queue |
| - | 0x80006BB0 | `viMgrMain` | 254 | `osCreateViManager` (from the scheduler start) | VI manager |
| - | PI manager | | 150 | `osCreatePiManager` | cartridge DMA requests |
| 8 | 0x800AC75C | `loader_thread_main` | 3 | main thread | loads resources requested asynchronously |
| 5 | 0x800E7808 | `render_thread_entry` (the sim thread) | 7 | main thread | reads the pads and runs one race simulation step per retrace |
| 7 | 0x800024FC | `game_thread` | 5 | main thread | `game_loop` forever |
| 10 | 0x800992AC | `sound_cmd_thread` | 10 | `voice_manager_start` 0x800C8B8C | game-side sound commands, per-frame sound update |
| 3 | 0x8008AC74 | `dma_thread_main` | 10 | `audio_init` 0x800A5D34 | MusyX sample DMA lists |
| 9 | 0x8008AA40 | `audio_thread_main` | 9 | `audio_init` | one MusyX frame per retrace |
| 0 | 0x80010A40 | `hw_ai_thread` | 122 | `hw_ai_init` 0x80010C68 | feeds the audio DAC (the only caller of `osAiSetNextBuffer`) |
| 2 | 0x8008A77C | `rumble_thread_main` | 6 | `pak_system_init` 0x800A4508 | Rumble Pak motor pulses |

`osCreateThread` gives every thread the return address `__osExceptionPanic` 0x8000D298, so a
thread function that returns ends there. `osCreatePiManager` also installs two PI DMA routines as
function pointers (0x8000DDA0 and 0x8000DF80). The first writes `PI_CART_ADDR =
(0xB0000000 | devAddr) & 0x1FFFFFFF`, which is why MusyX can stream samples with KSEG1 cartridge
addresses (0xB0xxxxxx).

### The sim thread

`render_thread_entry` 0x800E7808 (the name is historical; it does not render) is a scheduler
client on queue 0x8017A498 (8 slots). It runs `pad_init`, clears the run flag u16 0x801525F0 and
presets the race clock. Then, for every retrace message, it drains the queue, calls `pad_read`
0x800E73D8 and, if the read succeeded and 0x801525F0 is set, runs one simulation step
`race_sim_step` 0x800E6AF8. The race simulation therefore runs at 60 steps a second, independent
of the 30 Hz game frame. See car-physics.md and race-rules.md.

`pad_read` holds the pad lock (queue 0x801497D0). Every 30th call it re-queries the controller
status (0x80149440) and polls for Controller Pak changes (`pak_insert_poll` 0x800A43FC). It reads
the pads and fills the four 16-byte records at 0x80156CF0 (+0 connected, +4 button bits in the order
of the 19-entry mask table 0x8011FAD4, +8 stick x, +9 stick y), then calls `pad_process` 0x800E7134.
See input-and-controls.md.

### The loader thread

`loader_thread_main` 0x800AC75C waits on 0x80156BB0, runs the resource loader `res_load` 0x80097164
on the slot index stored at 0x801569AC and signals 0x80035440. An asynchronous `res_request`
0x80097798 first waits for that token (the loader is idle), posts the slot and lets the loader
thread do the work; a synchronous request runs `res_load` on the calling thread. The resource
slots, tables and decompression methods are in rom-and-resources.md.

### The sound command thread

`sound_cmd_thread` 0x800992AC (`game/audio/sound_cmd_thread.c`) creates its 128-slot queue
0x801427A8 (storage 0x80142B70) and registers it as a scheduler client. A scheduler retrace message
(halfword type 1) runs `sound_frame_update` 0x80098FB8. Any other message is a command block from
`snd_cmd_alloc` 0x80091B00: the thread takes the command lock 0x80142728, runs the handler for the
opcode byte at +2 and frees the block.

| opcode | action |
|---|---|
| 0 | start song +4 if none is playing and it differs (`music_start` 0x800979A0) |
| 1 | stop the current song (`music_stop` 0x80096238; current song s32 0x80110240 set to -1) |
| 2 | start sound +0x14 |
| 3 | start the voice of sound +4 and move it to the playing list |
| 4 | update the parameters of sound +0x14 (-2.0 keeps a value) |
| 5 | stop sound +4 |
| 6 | free sound +4 |
| 7 | stop everything and free both sound lists |
| 8 / 9 | pause / resume all sounds |
| 10 | music track control |
| 11 | 0x800954A8 with s8 +4 |
| 12 and up | nothing |

Starting a song requests its resource synchronously, so this thread also runs the loader and the
display-list relocator `dl_relocate` 0x80096734 for songs. It is not part of the render path.
Opcodes 1 and 7 are what `snd_cmd_post_music_stop` 0x800C87F4 and `snd_cmd_post_stop_all` 0x800C878C post;
the voice-manager shutdown and the hidden EXIT GAME menu item use them. See audio-musyx.md.

### Audio threads and the Expansion Pak

`game_late_init` starts the voice manager through `voice_manager_start` 0x800C8B8C
(`game/boot/boot_gfx.c`). It creates the command lock, calls `audio_init` 0x800A5D34, which on its
first call creates the DMA-list and audio threads and starts MusyX (whose `hw_ai_init` creates the AI
thread), and then creates the sound command thread. `playgame_state_change` calls it again on many
state changes with one of two parameter sets:

| s8 0x80156994 (Expansion Pak present) | arguments |
|---|---|
| set (8 MB) | (32, 16, 16, 5, 64, 1.0, 200.0, 0) |
| clear (4 MB) | (8, 8, 0, 0, 0, 1.0, 200.0, 0) |

When the parameters differ from the running ones, the voice manager is shut down
(`voice_manager_shutdown` 0x800C8918) and MusyX is re-initialised on `audio_init`'s
"already initialised" path (byte 0x8011EAA4): silence, wait until idle, quit, re-init. A 4 MB console
therefore runs with fewer voices. The 4 MB boot also loads resource 81 where the 8 MB boot loads 80.

## game_loop

`game_loop` 0x800FD464 (`game/boot/boot_spine.c`) is one pass of the game thread. It returns
to `game_thread`, which calls it again. A normal pass ends with a display-list build. The game builds
one frame every two fields, so the game frame rate is 30 Hz while the simulation steps at 60 Hz.

| global | meaning |
|---|---|
| u32 0x801174B4 | game state (one bit per state) |
| u32 0x801174B8 | the state of the previous pass |
| u32 0x80142AFC | frame counter |
| s16 0x8002EB70 | graphics tasks in flight |
| s8 0x801146EC | first-pass flag |

One pass:

1. On the first pass, clear the frame counter.
2. If the state has not changed since the last pass, run `frame_submit_and_poll_inputs` 0x800C9AE0.
   Otherwise busy-wait until no graphics task is in flight, clear the per-pass input latch
   0x80149438, run `gfx_frame_begin` 0x800EDDC0, copy 0x801497C8 to 0x801497F4 and run
   `process_inputs` 0x800C997C.
3. Measure the time since the menu sound started (scheduler frame count minus 0x80111958, in
   seconds). After 300 seconds outside states 0x4000000F it creates a UI element from the
   descriptor 0x801146C4 (handle at 0x801146E8); otherwise it removes it.
4. Run `playgame_state_change` 0x800CA3B4, which switches to a requested state and sets it up.
5. If the state has any bit of 0x7C03FFFE (front-end screens and the other non-race states), run the
   per-state dispatcher `fe_screen_dispatch` 0x800FD238.
6. If bit 21 or 22 is set (the race is running) run `RaceStateMachine_Update` 0x800DB81C and, when
   0x801170FC is non-zero, the object, physics-object and effect updates and the frame draw
   `ui_frame_draw` 0x800A04C4, and return 1 without counting the frame.
7. If the state has any bit of 0x03FC0000 (race load and race states), run `race_state_update`
   0x800FBF88.
8. If the state did not change in this pass, run `controller_missing_ticker` 0x800FBC30, the object,
   physics-object and effect updates and `ui_frame_draw`.
9. Count the frame.

The per-state dispatcher has a branch for each of the bits 0x2, 0x40000000, 0x4, 0x8, 0x10,
0x2000, 0x20, 0x40, 0x4000, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x04000000 and 0x08000000.
The list of states and their screens is in front-end-screens.md. A new state is requested with
`set_next_game_state` 0x800B5570 and takes effect at the next `playgame_state_change`.

## Waits on another thread

Several loops in the game spin until another thread changes a value. On the console these spins
end because an interrupt or a higher-priority thread runs in between.

| function | waits for | ended by |
|---|---|---|
| `game_loop` 0x800FD464 | s16 0x8002EB70 (graphics tasks in flight) to reach 0 | the scheduler, when the RDP finishes |
| `input_init` 0x800E7038 | byte 0x80111950 to differ from 0x80 | `osContInit` on the sim thread |
| `audio_thread_main` 0x8008AA40 | the scheduler's current task to stop being the retrace task (only while a frame callback is set at 0x8011EAA8) | the scheduler thread |
| `audio_init` 0x800A5D34 (re-init path) | `sndIsIdle` 0x800202C4 to report every voice idle | the audio thread |
| `voice_manager_shutdown` 0x800C8918 | no slot of the sound command pool 0x80142DD8 (128 slots of 24 bytes, busy byte +3) in use | the sound command thread freeing the two shutdown commands |
| `hw_dma_exit` 0x80011848 | busy flag 0x800382CC cleared | the audio thread |
| `hw_frame_callback_remove` 0x80014140 | counter 0x80038362 (set to the AI buffer count) to reach 0 | the audio thread |

## libultra behaviours the game relies on

The boot segment carries libultra 2.0-era code. The points below matter for anyone reading the
disassembly or reproducing the OS.

### Message queues

- 0x800075E0 is `osSendMesg` (append at the tail; about 110 call sites) and 0x80007440 is
  `osJamMesg` (insert at the head). Early symbol files had the two names swapped.
- `osRecvMesg` 0x80007270 with `OS_MESG_BLOCK` on an empty queue, and a send on a full one, park
  the thread. A send that wakes a waiting thread of higher priority switches to it at once.
- The events the scheduler registers with `osSetEventMesg` 0x80006E10: SP done (4, message 0x29B),
  DP done (9, 0x29C), PRE-NMI (14, 0x29D) and event 0 (0x29E); `osViSetEvent` sends 0x29A on every
  retrace. The audio AI thread gets `OS_EVENT_AI` (6).

### Scheduler

`osCreateScheduler` 0x80000450 (`game/boot/boot_sched.c`) clears the task counter 0x8002EB70, creates
the scheduler's interrupt and command queues (8 slots each), starts the VI manager at priority 254,
sets the VI mode from the table at 0x8002B1B0 (0x50 bytes per mode), blanks the screen and creates
`__scMain` (id 4). Clients register with `osScAddClient` 0x800005D4 and receive a retrace message
(halfword type 1) every field, and a PRE-NMI message (type 4) when the reset button is pressed.
The sim thread, the audio thread, the sound command thread and the Rumble Pak thread are all
scheduler clients.

### Audio interface

`osAiSetNextBuffer` 0x8000BE70 keeps the libultra workaround for the AI's 8 KB boundary bug: while
the byte `hdwrBugFlag` 0x8002C3C0 is set it programs the DMA address as `buf - 0x2000`, then sets the
flag to `((buf + size) & 0x1FFF) == 0`. The AI has a two-entry DMA FIFO. When it is full,
`__osAiDeviceBusy` 0x8000FB60 reports busy and `osAiSetNextBuffer` returns -1 without writing.
The AI thread allocates a ring of 16 buffers of 768 bytes (24 buffers if 0x80038290 is set, half the
size at 22,050 Hz or below) and queues the next one on every AI event.

### Floating point and libm

- `__isnan` 0x80002BF0 and `__isinf` 0x80002C60 are the libc classifiers `vsprintf` 0x80002CD0 uses
  for `%f`, `%e` and `%g`. Early symbol files had these two names swapped as well.
- `sinf` 0x80008730 and `cosf` 0x800088F0 are libultra's own polynomial versions. Their results differ
  from a host C library's on many inputs, so the car rotation code needs these exact routines.
- `sqrtf` 0x8000E3C0 is a single `sqrt.s`.
- The R4300 has no fused multiply-add. Reproducing the game's float results bit for bit needs
  the operations in the game's order with no contraction.

### Other library routines in use

`osGetThreadId` 0x8000BE50, `osStopThread` 0x8000BD90, `osContInit` 0x80009450, `osMotorInit`
0x8000A194 and `__osMotorAccess` 0x80009F20 (Rumble Pak), `osPfsFileState` 0x8000A520,
`osVirtualToPhysical` 0x8000D5C0, `guOrtho`, `guPerspective`, `guLookAtF`, `guMtxF2L`,
`guMtxIdentF` and `guMtxIdent`, `bzero` 0x80008590 (a signed length), `memset`, `memcpy` (a byte
loop), `strlen`, `sprintf` 0x80004990. The VI time helpers `viUpdateTime` 0x800013F4,
`viGetTimeToDeadline` 0x80001578 and `viDeadlinePassed` 0x800015BC drive the screen deadlines.

### Decompression

All cartridge decompression goes through a one-token lock (queue 0x8002F190, created on first use by
`decomp_lock_init` 0x80002540). `lzss_decompress` 0x80002660 and `inflate_decompress` 0x800026C0 take
it and call the decoders:

- LZSS (`lzss_decode` 0x80004AFC) double-buffers the compressed stream through two 4 KB windows at
  0x80084A50 and 0x80085A50. The refill `inflate_io_wait` 0x80004A10 waits for the pending PI DMA,
  starts the next one from the cartridge address in 0x800354A0, adds 0x1000 there and toggles
  0x80035480. After reading C compressed bytes with R = ceil(C / 0x1000) refills the decoder leaves
  0x800354A0 = rom + 0x1000 (R + 1) and 0x80035480 = 1 xor (R and 1).
- DEFLATE (`inflate_rom` 0x80006814) uses the window 0x80084A50 and, when asked, takes a 0x2EE0-byte
  work area from the heap (`heap_alloc_top` 0x800CC3C0) and frees it afterwards (`heap_free_locked`
  0x800960D4). Its globals: 0x800354B8 output pointer, 0x800354D0 cartridge address,
  0x800354B0 / 0x800354B4 window pointers, 0x800354D4 = 1. `inflate_ram` 0x8000697C inflates from
  memory instead.

The formats are described in rom-and-resources.md.

## Not known

- What the UI element `game_loop` creates after 300 seconds on a front-end screen is for.
- What the 16 words read from PI address 0x00FFB000 in `main` are used for.
- What the event registered as number 0 (message 0x29E) is used for in this game.
