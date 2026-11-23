/* GameCoreBridge — the app's only door into gamecore.
 * gamecore runs the game on an 8 MB RDRAM mirror (N64 addresses, big-endian
 * bytes); this header exposes plain host types to Swift. Not ROM code. */
#ifndef GCB_H
#define GCB_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float pos[3];        /* car+0x22C world position (ft; ROM x,y,z) */
    float vel[3];        /* car+0x220 world velocity (ft/s) */
    float M[9];          /* car+0x2EC body->world rotation, row-major as stored */
    float speed;         /* |vel| ft/s */
    int   rpm;           /* car+0x7D0 (s16) */
    int   gear;          /* car+0x730 (s8) */
    float steer, gas, brake;  /* car+0x720 / +0x72C / +0x728 (input chain outputs) */
    int   lap;           /* car+0x7E8 */
    int   nextCp;        /* car+0x7E4 */
    int   place;         /* record+0xEE (0 = first) */
    int   finished;      /* record+0xEF */
    float finishTime;    /* record+0xF0 */
    float raceDist;      /* record+0x100 */
    int   kind;          /* car+0x7CC: 2 human, 1 AI */
} GcbCar;

/* Start-up: runtime + merged registries (wave 1 + wave 2 + hand adapters). */
int  gcb_init(void);
/* Load an 8 MB RDRAM image (raw .bin, or gzip .bin.gz). Returns bytes or -1. */
/* RDRAM image files: DEVELOPMENT TOOLS / TEST FIXTURES ONLY (dumps/, references/rom-and-resources.md).
 * The app never calls them: its sessions start from the game's own code
 * (gcb_standalone_start below). */
long gcb_load_snapshot(const char *path);
/* Load base image then XOR a second gzip image over it (Track 1 car variants,
 * scripts/make_snapshots.sh). */
long gcb_load_snapshot_xor(const char *base_gz, const char *xor_gz);
/* Save the current mirror (raw) — debugging. */
int  gcb_save_snapshot(const char *path);
long  gcb_snapshot_read(const char *path, uint32_t addr, void *out, long len);   /* bytes of a start image, live mirror untouched */

/* Controller port p (0..3): raw OSContPad button word (N64 bits: A 0x8000,
 * B 0x4000, Z 0x2000, START 0x1000, DU..DR 0x0800..0x0100, L 0x20, R 0x10,
 * CU..CR 0x08..0x01) and stick bytes (-80..80 typical). Applied on next step. */
void gcb_set_pad(int port, uint16_t buttons, int8_t sx, int8_t sy);

/* One 1/60 s sim tick: host pad read chain (0x800E73D8, 0x800E7134,
 * 0x800C997C) -> race_sim_step 0x800E6AF8 (game/race, V3: clock, car
 * controls, players, AI round-robin, players_race_update) -> BRIDGE calls
 * still host-side (0x800E847C, race_check_checkpoints, GO flip; references/car-physics.md
 * sec. 4). GCB_STEP_AI off = HOST dev switch: AI car updates skipped.
 * Returns 0 ok. */
int  gcb_step(int flags);
long gcb_ticks(void);          /* ticks run since start */
long gcb_ai_skipped(void);     /* AI car updates skipped by the dev switch */
#define GCB_STEP_AI       1
#define GCB_STEP_RACE     2
#define GCB_STEP_INPUT    4

int   gcb_num_cars(void);
int   gcb_player_car(void);
void  gcb_car(int i, GcbCar *out);
/* teleport/orient a car (pos ft, M row-major), zero velocities */
void  gcb_place_car(int i, const float pos[3], const float M[9]);

/* race globals */
float gcb_race_time(void);      /* record[player]+4 or race clock */
int   gcb_laps_to_win(void);
void  gcb_set_laps_to_win(int n);
int   gcb_num_checkpoints(void);
void  gcb_checkpoint(int i, float pos[3]);

/* HUD (game/hud bodies) */

/* HOST fault guard (gcb.c): faults caught in ported code, last message */
long  gcb_fault_count(void);
const char *gcb_last_fault(void);
/* car body index (0..12) of race slot i: Config.body 0x80153E88 + i*8 + 1 */
int  gcb_car_body(int slot);
int  gcb_track_id(void);                    /* 0x80151CE8 checkpoint header +0 */
uint32_t gcb_game_state(void);              /* 0x801174B4 */
/* the in-race panel kind 0x801170FC (pause_panel_setup stores it; references/input-and-controls.md): 0 = driving, 1 = the pause menu,
 * other values = its sub-screens / panels. While it is nonzero in a race state the game's own game_loop
 * skips the race sim (and explosion_flipbook_update returns), so the race is paused. */
uint32_t gcb_race_panel(void);

/* TEST DRIVER (host, not ROM code): stick x that steers the player toward
 * the ROM road graph (0x801407F0) `ahead` nodes past its nearest node.
 * Used only for unattended runs (RUSH_AUTOPILOT) — it produces pad input,
 * the car is still driven by the ROM physics. */
int8_t gcb_autopilot_stick(int ahead);

/* ---- audio: game/audio high-level mixer bridge.
 * gcb_step drives the audio side once per tick (gc_audio_vi_tick: audio
 * thread -> decompiled MusyX frame callback, AI thread, DMA list, RSP stage ->
 * mixer -> ring). gcb_audio_vi_tick = the same for one VI frame without the
 * sim (menus). RUSH_AUDIO_DRIVE=0 / gcb_audio_drive(0): not driven. */
void     gcb_audio_drive(int on);
int      gcb_audio_driving(void);
int      gcb_audio_vi_tick(void);                   /* one VI frame: field count + audio side */
long     gcb_audio_vi_ticks(void);
long     gcb_audio_faults(void);                    /* audio ticks the fault guard caught */
/* The single resources folder: serve cartridge (PI) reads from
 * <dir>/data (boot.bin + raw resources, MANIFEST.txt). Returns files mapped
 * or -1 (no data/MANIFEST.txt). */
int      gcb_resources_init(const char *dir);
void     gcb_audio_init(double rate, int interp);   /* interp: 0 cubic, 1 sinc (GC_MIX_INTERP_*) */
int      gcb_audio_render(float *interleaved_lr, int frames);  /* real-time thread */
void     gcb_audio_set_gain(float g);
int      gcb_audio_buffered(void);
unsigned gcb_audio_underruns(void);
unsigned gcb_audio_dropped(void);                   /* frames lost to a full ring */
long     gcb_audio_tasks(void);                     /* audio OSTasks submitted */
int      gcb_audio_submit_task(uint32_t data_ptr, uint32_t nsfd);

/* ---- HLE renderer feed (references/display-lists-and-textures.md phase 2) ----
 * The game's frame DL in the native state -> game/render rdl_run_frame ->
 * "RDLF" packed blob (rdl_pack_frame) -> RenderHLE RHLEFrame(packed:).
 * Fast probe on the main thread (no texture decode; hash of geometry + draw
 * state; returns draws, 0 = no gfx task; source 1 = task captured at the RSP
 * hook, 2 = VI-displayed task of the start image), then the slow build (texture decode
 * + references/display-lists-and-textures.md keys) on the pages the snapshot recorded, off the main thread. */
int   gcb_hle_probe(uint64_t *hash, uint32_t *task, int *source);
void *gcb_hle_snapshot(void);              /* the pages the frame reads, recorded now (NULL: no frame); released by a build or gcb_hle_snapshot_free */
void  gcb_hle_snapshot_free(void *snap);
int   gcb_hle_build(void *snap, uint32_t task, uint8_t **packed, size_t *len);
void  gcb_hle_free(void *p);
void  gcb_hle_set_aspect(float aspect);   /* references/display-lists-and-textures.md host view (4/3 = ROM) */
/* tests: probe + build when *hash changed; *packed_len = blob size built (0 = none) */
int   gcb_hle_frame(uint64_t *hash, uint32_t *task, int *source, size_t *packed_len);
long gcb_gfx_tasks(void);

/* ---- HLE live (references/display-lists-and-textures.md/061 P4) ----
 * When enabled (default; RUSH_HLE_LIVE=0 or gcb_live_enable(0) = captured
 * frame), gcb_step runs the ROM's per-frame gfx-task build (frame begin
 * 0x800EDDC0 inside the frame sync 0x800C9AE0's wait, prep 0x800B811C + draw
 * 0x800A04C4 after race_frame_update, frame end 0x800EDACC) on the mirror once
 * per game frame (every 2nd tick) and its OSTask becomes the HLE source 1
 * (live).  P6. */
typedef struct {
    int      enabled;
    long     frames, faults;      /* builds done / faulted */
    uint32_t task, dl, dl_end;    /* last OSTask + main DL range */
    long     stub_calls;          /* loud-stub calls in the last build */
    int      nstubs;
    uint32_t stub_addr[8];
} GcbLiveInfo;
void gcb_live_enable(int on);
int  gcb_live_enabled(void);
void gcb_live_info(GcbLiveInfo *out);
/* gcb tick at which the newest live frame was ended (its time stamp for
 * draw-time interpolation), 0 none yet */
long gcb_live_frame_tick(void);
long gcb_session(void);          /* start-image loads so far (frames of different sessions never blend) */
/* frame sync 0x800C9AE0 calls / blocking waits the main thread served ( P6) */
long gcb_framesync_calls(void);
long gcb_framesync_blocks(void);
/*  P7: frame-sync waits whose retrace branch was not taken (should be
 * 0), fields between frames whose ROM retrace branch WOULD have been taken
 * (the host's 2-fields-per-frame assumption; should be 0), the frame phase
 * (parity of the ticks since load, -1 unknown), main-thread messages handled
 * [2750, 2 (task done), 1 (retrace), other] */
long gcb_framesync_notaken(void);
long gcb_framesync_early(void);
int  gcb_framesync_phase(void);
void gcb_main_thread_counts(long o[4]);
/* tools/gate/main_thread_oracle.c: one main-queue message through the ROM
 * statements of frame_event_dispatch 0x800EE5DC (frame_drawn: the 2750 end is
 * owed). Returns the message type, -1 if the queue is empty. */
int  gcb_test_main_thread_msg(int frame_drawn);

/* ---- draw-time HLE interpolation (references/display-lists-and-textures.md/061 P6) ----
 * gcb_hle_build_ex also returns the frame's blend copy (vertices + per-vertex
 * transform provenance). Keep the last two (prev = older, cur = newer):
 * gcb_hle_blend_match(prev, cur) once when cur arrives, then per display
 * refresh gcb_hle_blend_verts(prev, cur, t) writes cur's vertices (RDLF
 * 40-byte records) re-transformed with the blend of the two frames' matrices
 * at t (0 = prev's transforms, 1 = cur exactly). Presentation only. */
typedef struct {
    uint32_t xforms, by_identity, by_slot, unmatched, snapped, screen2d, forced;
    uint32_t verts, verts_blended;
    uint32_t by_nearest, verts_rect, verts_unmatched, verts_snapped;
} GcbBlendStats;
int      gcb_hle_build_ex(void *snap, uint32_t task, uint8_t **packed, size_t *len, void **blend);
void     gcb_hle_blend_free(void *blend);
uint32_t gcb_hle_blend_nverts(void *blend);
void     gcb_hle_blend_match(void *prev, void *cur, GcbBlendStats *st);
int      gcb_hle_blend_verts(void *prev, void *cur, float t, uint8_t *out, size_t cap, GcbBlendStats *st);
/* endpoint proof (game/render rdl_blend_selfcheck): t = 1 vs the packed
 * frame's vertex section (bytes differing), t = 0 vs prev on identical
 * geometry (vertices not bit-identical), t = 0.5 non-finite values */
typedef struct {
    uint32_t t1_bytes, t1_diff, t0_pairs, t0_verts, t0_diff, mid_verts, mid_nonfinite;
} GcbBlendCheck;
void     gcb_hle_blend_check(void *prev, void *cur, const uint8_t *packed_cur_verts, GcbBlendCheck *out);
int      gcb_hle_save_snapshot(void *snap, const char *path_gz);   /* the frame's pages as an 8 MB image + trailer; does not release */

/* ---- threaded boot path (references/boot-and-threads.md,  P5): the app's default run ----
 * gcb_init must see RUSH_BOOT=1 for this path (GameCore.swift sets it unless
 * RUSH_VENUE / RUSH_SELFTEST select the snapshot path; gcb_standalone_run sets it).
 * The game boots from its own decompiled spine (game/boot boot_run) on a
 * host thread; gcb_boot_tick grants one VI field (call at 60 Hz); pads from
 * gcb_set_pad; audio tasks -> mixer; each gfx task -> the HLE feed (source 3).
 * Exclusive with gcb_step / snapshots in one process. */
typedef struct {
    int      running;
    uint32_t field;               /* VI field the boot thread is at */
    long     granted;             /* fields granted by the host */
    uint32_t frames;              /* game_loop passes (0x80142AFC) */
    uint32_t state;               /* game state 0x801174B4 */
    long     gfx_tasks, audio_tasks;
    int      stubs;               /* distinct loud stubs reached (process) */
    uint32_t stub_addr[8];
} GcbBootInfo;
int  gcb_boot_start(const char *resources_dir);
int  gcb_booted(void);
long gcb_boot_tick(void);
void gcb_boot_info(GcbBootInfo *out);
/* Optional extra, NOT original behaviour (off by default; ):
 * "Show EXIT GAME" enables the MAIN MENU's hidden row 9 (enable-table byte
 * 0x803B65E4+9 = 1 in every load of the front-end image) and reports the game's
 * call of the empty EXIT GAME hook 0x800EE7AC from that row. Set before
 * gcb_boot_start; poll gcb_exit_game_requested and quit when it is 1. */
void gcb_set_exit_game_option(int on);
int  gcb_exit_game_requested(void);
/* NEW, NOT original behaviour (off by default; references/front-end-screens.md): the ONLINE screens. MAIN
 * MENU row 5 becomes ONLINE and leads to the online screens (state 0x10000000),
 * built on the game's own menu machinery, driven by demo data (no networking yet).
 * Set before gcb_boot_start (boot path only). */
void gcb_set_online_option(int on);
/* NEW, NOT original behaviour (off by default; references/unlocks-and-cheats.md): "Unlock all". Every track (TRACK 1-6), stunt
 * arena (STUNT 1-4), OBSTACLE, battle arena (BATTLE 1-8), car, circuit and car part is available, as with
 * the CHEATS screen's ALL CARS / ALL TRACKS / ALL PARTS: the game's own switches (s16 0x801164C0/C2/C4)
 * are kept at 1 and the game's own unlock recompute 0x800F2A28 rebuilds the unlock arrays on entry to
 * the MAIN MENU. The switches are not part of the player profile: nothing is saved on the Controller
 * Pak. Set before gcb_boot_start (boot path only). gcb_unlock_all_counts: how often the switches were
 * (re)applied and the recompute run (diagnostics). */
void gcb_set_unlock_all_option(int on);
void gcb_unlock_all_counts(long *applied, long *recomputes);
/* Controller accessories: the controller's accessory slot, served to the game's own libultra
 * Controller Pak / Rumble Pak code (game/boot boot_pfs.c / boot_pak.c). kind 0 none, 1 Controller Pak
 * (32 KB image file `path`, created blank and formatted when missing; NULL = in memory), 2 Rumble Pak.
 * Any time, also while the game runs (hot-plug). gcb_pak_setup(dir): the app's configuration, from
 * RUSH_PAK ("none" or a list like "1:mem,2:rumble"; default "1:mem": a Controller Pak in controller 1)
 * with the images in `dir` (an existing folder: controller_pak_<n>.mpk); call before gcb_boot_start.
 * Returns the number of accessories inserted. gcb_rumble(port): 1 while that Rumble Pak's motor runs
 * (poll it once per frame and drive the host controller's rumble / haptics). */
int  gcb_pak_set(int port, int kind, const char *path);
int  gcb_pak_kind(int port);
int  gcb_pak_setup(const char *dir);
int  gcb_rumble(int port);


/* ---- standalone start: no snapshot, no ROM ----
 * A venue starts from the game's OWN code: power-on boot from the resources
 * folder (game/boot boot_run), the game's title / main menu / players
 * screen / SELECT MODE / SELECT TRACK / car select (real C, CHEATS when the
 * venue or car is locked) driven by a pad script only;
 * then the game's own race load (0x800CA3B4 -> 0x800FBF88 ->
 * 0x800FB2C8 -> ...) until the first race frame (state 0x200000). Runs in a
 * forked child (boot_run is exclusive per process: it installs blocking OS
 * entries); the parent gets the child's mirror at the stop point. */
typedef struct { uint32_t addr; uint32_t size; uint32_t value; } GcbPoke;
enum { GCB_SA_MAINMENU = 0, GCB_SA_GRID = 1, GCB_SA_MODESELECT = 2 };
enum { GCB_SA_RACE = 0, GCB_SA_STUNT = 1, GCB_SA_BATTLE = 2, GCB_SA_OBSTACLE = 3 };   /* SELECT MODE path */
typedef struct {
    int stop;                     /* GCB_SA_MAINMENU (field 410) / GCB_SA_MODESELECT (field 530) / GCB_SA_GRID */
    int grid_delay;               /* extra VI fields after the first race frame */
    int max_fields;               /* 0 = 3000 */
    int path;                     /* GCB_SA_RACE (SINGLE RACE, 1 player) / _STUNT (1) / _BATTLE (2 players) / _OBSTACLE (1, via CHEATS) */
    int venue;                    /* 0-5 TRACK 1-6, 6-13 BATTLE 1-8, 14-17 STUNT 1-4, 18 OBSTACLE 1 */
    int car[4];                   /* car per human player */
    const GcbPoke *pokes; int npokes;   /* development: extra writes at the first car-select frame (normally 0) */
} GcbStandaloneReq;
typedef struct {
    int      ok;                  /* 1: the mirror holds the stop state */
    uint32_t field, frames, state;    /* VI field, game_loop passes, 0x801174B4 at the stop */
    uint32_t inject_field, grid_field;
    int      stubs;               /* loud stubs reached (distinct) */
    uint32_t stub_addr[16];
    char     error[160];
} GcbStandaloneInfo;
/* the request for one app venue (path / venue / humans as references/rom-and-resources.md) */
void gcb_standalone_venue(int venue, int car, GcbStandaloneReq *out);
/* fork + run; the parent's mirror becomes the child's at the stop point (a new
 * session, as a load). 0 ok, -1 error (info->error). The last few start states
 * are kept in memory (deterministic; requests without pokes). */
int  gcb_standalone_start(const char *resources_dir, const GcbStandaloneReq *rq, GcbStandaloneInfo *info);
/* bytes [addr, addr+len) of that start state, live mirror untouched. len or -1. */
long gcb_standalone_read(const char *resources_dir, const GcbStandaloneReq *rq, uint32_t addr, void *out, long len);
/* the same in THIS process (exclusive: boot_run installs blocking entries; for
 * tools and the child). */
int  gcb_standalone_run(const char *resources_dir, const GcbStandaloneReq *rq, GcbStandaloneInfo *info);
/* shipped-port audit: write the app's production dispatch table (boot_list_ports TSV) */
int  gcb_list_ports(const char *path);
/* bytes [addr, addr+len) of the game's initial RDRAM image as the resources
 * folder defines it (code-image data sections; no boot run, live mirror
 * untouched). len or -1. */
long gcb_resource_ram_read(const char *resources_dir, uint32_t addr, void *out, long len);
#ifdef _WIN32
/* Windows has no fork(): gcb_standalone_start re-runs this executable as
 * `exe --gcb-sa-child <in> <out>`. The app's main() must call this first when
 * argv[1] is "--gcb-sa-child" (it never returns to the caller in that case). */
int  gcb_sa_child_main(int argc, char **argv);
#endif

/* counters for the debug overlay */
long  gcb_port_calls(void);
long  gcb_unported_calls(void);
int   gcb_registry_size(void);
int   gcb_hand_lane_entries(void);   /* entries from ported/hand built-ins + discovered lanes */

/* raw mirror access for diagnostics */
uint64_t gcb_mirror_hash(void);            /* FNV-1a 64 of all 8 MB */
float    gcb_rf32(uint32_t addr);
uint32_t gcb_ru32(uint32_t addr);
void     gcb_wf32(uint32_t addr, float v);
void     gcb_wu8(uint32_t addr, uint8_t v);
uint8_t  gcb_ru8(uint32_t addr);
int16_t  gcb_rs16(uint32_t addr);
void     gcb_ws16(uint32_t addr, int16_t v);

/* DEV-ONLY PROTOTYPE, not original behaviour (RUSH_XTRACK=sf, references/arcade-and-dreamcast-editions.md): swap the
 * loaded race's road resource for a converted arcade road and put the player at
 * its segment 0; eye = camera eye of the last view-0 scene build. */
int  gcb_xtrack_apply(const char *road_bin);
int  gcb_xtrack_eye(float out[3]);
int  gcb_xtrack_active(void);
int  gcb_xtrack_guard(void);   /* per tick: snap the player back onto the converted course (respawn/fall) */

#ifdef __cplusplus
}
#endif
#endif
