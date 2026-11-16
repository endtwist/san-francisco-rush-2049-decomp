/* Rush2049-Win/src/game.c — port of Game/Game.swift, Game/GameCore.swift,
 * Input/PadInput.swift and Core/Settings.swift (batch 12, docs/061 P9).
 *
 * Default (batch 12, owner decision docs/056 sec. 9): the game's own power-on
 * boot from the resources folder, its own start-up screens and menus, its own
 * race load: the decompiled spine (gcb_boot_*, docs/061 P5 / docs/072). The
 * host only feeds port-0 pad bytes (pad_poll) and draws the game's frames
 * (live renderer, hle.c). game_init sets RUSH_BOOT=1 for this path before
 * gcb_init (the validated boot configuration: no snapshot-path hooks); the
 * RUSH_VENUE quick start keeps the snapshot-path hooks.
 *
 * Developer quick start: RUSH_VENUE=<venue key | index> [RUSH_CAR=n] goes
 * straight into a race, started by the game's own code (gcb_standalone_start,
 * docs/075) and stepped by gcb_step. Timing: the ROM's sim thread runs
 * race_sim_step once per 1/60 s tick (docs/064); as many ticks run per display
 * frame as wall time asks for (fixed step 1 tick/frame with RUSH_FIXEDSTEP=1,
 * RUSH_SHOT or RUSH_AUTOPILOT, for reproducible runs). */
#include "game.h"
#include "gcb.h"
#include "gl.h"
#include "util.h"
#include "overlay.h"
#include "audio.h"
#include "hle.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static const char *env(const char *k) { const char *v = getenv(k); return v && *v ? v : NULL; }
static int env_is(const char *k, const char *v) { const char *e = env(k); return e && !strcmp(e, v); }

/* ------------------------------------------------------------------ venues */

/* The 19 venues in the game's own index order (0-5 tracks, 6-13 battle
 * arenas, 14-17 stunt arenas, 18 obstacle course; docs/075 sec. 2). */
typedef struct { char name[16]; char key[16]; int index; } Venue;
static Venue g_venues[19];
static const int NVENUES = 19;

static void venues_init(void)
{
    int k = 0;
    for (int i = 1; i <= 6; i++, k++) { snprintf(g_venues[k].name, 16, "TRACK %d", i); snprintf(g_venues[k].key, 16, "track%d", i); g_venues[k].index = i - 1; }
    for (int i = 1; i <= 8; i++, k++) { snprintf(g_venues[k].name, 16, "BATTLE %d", i); snprintf(g_venues[k].key, 16, "battle%d", i); g_venues[k].index = i + 5; }
    for (int i = 1; i <= 4; i++, k++) { snprintf(g_venues[k].name, 16, "STUNT %d", i); snprintf(g_venues[k].key, 16, "stunt%d", i); g_venues[k].index = i + 13; }
    snprintf(g_venues[k].name, 16, "OBSTACLE 1"); snprintf(g_venues[k].key, 16, "obstacle1"); g_venues[k].index = 18;
}

/* Car names = the game's own text, read at run time: the car-name pointer
 * table at 0x80110D70 (-> strings 0x8011FA5C.., docs/050) in the game's
 * initial data section (gcb_resource_ram_read; the live mirror is untouched).
 * The table ends where its entries stop pointing at printable strings. */
static char g_car_names[64][25];
static int g_ncars;

static void car_names_init(void)
{
    const uint32_t lo = 0x80110000u;
    const long size = 0x10000;
    static unsigned char buf[0x10000];
    if (gcb_resource_ram_read(res_dir(), lo, buf, size) != size) return;
#define R32(a) ((uint32_t)buf[(a) - lo] << 24 | (uint32_t)buf[(a) - lo + 1] << 16 | (uint32_t)buf[(a) - lo + 2] << 8 | buf[(a) - lo + 3])
    for (int i = 0; i < 64; i++) {
        uint32_t p = R32(0x80110D70u + (uint32_t)i * 4);
        if (p < lo || p >= lo + (uint32_t)size) break;
        int o = (int)(p - lo), n = 0, ok = 1;
        while (o + n < size && buf[o + n] && n < 24) { if (buf[o + n] < 0x20 || buf[o + n] >= 0x7F) ok = 0; n++; }
        if (!n || !ok) break;
        memcpy(g_car_names[g_ncars], buf + o, (size_t)n);
        g_car_names[g_ncars][n] = 0;
        g_ncars++;
    }
#undef R32
}

static const char *car_name(int i)
{
    static char b[16];
    if (i >= 0 && i < g_ncars) return g_car_names[i];
    snprintf(b, sizeof b, "CAR %d", i);
    return b;
}

/* --------------------------------------------------------------- GameCore */

static struct {
    int venue;            /* index into g_venues */
    int carIndex;
    int loaded;
    int aiEnabled, useHandPhysics;
    int frame;
} core = { 0, 0, 0, 1, 0, 0 };

/* Start a venue from the game's own code (docs/075): power-on boot, the game's
 * own menus driven by pad presses for this venue and car (docs/076 sec. 10),
 * the game's own race load; the session starts on the first race frame. */
static int core_load(int v, int car)
{
    core.venue = v;
    GcbStandaloneReq rq;
    GcbStandaloneInfo info;
    int maxc = (g_ncars > 1 ? g_ncars : 1) - 1;
    gcb_standalone_venue(g_venues[v].index, car < 0 ? 0 : car > maxc ? maxc : car, &rq);
    double t0 = now_s();
    if (gcb_standalone_start(res_dir(), &rq, &info) != 0) {
        fprintf(stderr, "[gamecore] ERROR: standalone start failed for %s: %s\n", g_venues[v].name, info.error);
        core.loaded = 0;
        return 0;
    }
    core.carIndex = gcb_car_body(gcb_player_car());
    core.frame = 0;
    core.loaded = 1;
    fprintf(stderr, "[gamecore] %s: started by the game's own race load (field %u, %u game frames, state %08X, %.2f s); player car body %d (%s), cars %d, track id %d\n",
            g_venues[v].name, info.field, info.frames, info.state, now_s() - t0, core.carIndex, car_name(core.carIndex), gcb_num_cars(), gcb_track_id());
    return 1;
}

static void core_step(void)
{
    if (!core.loaded) return;
    int flags = GCB_STEP_INPUT | GCB_STEP_RACE;
    if (core.aiEnabled) flags |= GCB_STEP_AI;
    if (core.useHandPhysics) flags |= GCB_STEP_HANDPHYS;
    gcb_step(flags);
    core.frame++;
}

/* the game's racing states (game state word 0x801174B4): 0x200000 = race frame
 * before GO, 0x400000 = in race (docs/061 sec. 6 rule 3, P5), and no in-race panel up:
 * the state word stays 0x400000 while the pause menu is shown, so a paused race is told
 * by the game's own panel kind 0x801170FC (1 = pause menu, other nonzero = its
 * sub-screens; the game freezes the race sim while it is nonzero). A paused race counts
 * as a menu for the keyboard mapping (docs/134 bug 1). */
static int game_is_racing(void)
{
    uint32_t gs = gcb_game_state();
    return (gs == 0x00200000u || gs == 0x00400000u) && gcb_race_panel() == 0;
}

/* ------------------------------------------------- N64 pad synthesis
 * (docs/061 sec 5). The host only produces what osContGetReadData would
 * deliver: a raw OSContPad button word + stick bytes for port 0. Everything
 * after that is ROM code in gamecore/input (incl. the button remap and the
 * player's control config: gas = A, brake = B, gear up = R, gear down =
 * C-down, reverse = C-left). */

enum { N64_A = 0x8000, N64_B = 0x4000, N64_Z = 0x2000, N64_START = 0x1000, N64_DU = 0x0800, N64_DD = 0x0400,
       N64_DL = 0x0200, N64_DR = 0x0100, N64_L = 0x20, N64_R = 0x10, N64_CU = 8, N64_CD = 4, N64_CL = 2, N64_CR = 1 };

typedef struct { uint16_t buttons; int8_t sx, sy; } PadState;
static float g_steer_ramp;
static SDL_GameController *g_pad;

static SDL_GameController *controller(void)
{
    if (g_pad && SDL_GameControllerGetAttached(g_pad)) return g_pad;
    if (g_pad) { SDL_GameControllerClose(g_pad); g_pad = NULL; }
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i) && (g_pad = SDL_GameControllerOpen(i)) != NULL) {
            fprintf(stderr, "[input] controller connected: %s\n", SDL_GameControllerName(g_pad));
            break;
        }
    return g_pad;
}

/* The Rumble Pak's motor (gcb_rumble: the game's own osMotorStart / osMotorStop, docs/111) on the
 * first game controller's rumble; renewed while it runs (SDL rumble has a duration). No controller
 * or no rumble support: nothing happens. */
static void rumble_update(void)
{
    static int on = 0;
    static Uint32 last;
    int want = gcb_rumble(0) != 0;
    SDL_GameController *g = controller();
    if (!g) { on = 0; return; }
    Uint32 now = SDL_GetTicks();
    if (want != on || (want && now - last > 400)) {
        SDL_GameControllerRumble(g, want ? 0xC000 : 0, want ? 0xC000 : 0, want ? 1000 : 0);
        on = want;
        last = now;
    }
}

/* Port 0's pad from the held keys + the first game controller (batch 12
 * mapping, PadInput.swift). Every held key counts in the same tick (no key
 * repeat), so codes that hold several buttons at once (docs/054 sec. 2) work.
 *  - always: arrows / WASD = analog stick X and Y (full range), plus the matching
 *    D-pad bits outside races; Return / keypad Enter = START; X = A; Escape / Backspace = B;
 *    Space or Z = Z; Q = L; E = R; I / K / J / L = C-Up / C-Down / C-Left / C-Right
 *  - racing only (game state 0x200000 / 0x400000 and not paused, game_is_racing):
 *    Up / W also A (gas), Down / S also B (brake) */
static PadState pad_poll(const Uint8 *k, int racing)
{
    PadState p = { 0, 0, 0 };
    int up = k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W];
    int down = k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S];
    int left = k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A];
    int right = k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D];
    /* the steering keys press the D-pad only outside races: in a race the game reads D-pad bits as
     * their own controls (e.g. D-pad right honks in stunt mode), so steering there is stick only */
    if (!racing) {
        if (up) p.buttons |= N64_DU;
        if (down) p.buttons |= N64_DD;
        if (left) p.buttons |= N64_DL;
        if (right) p.buttons |= N64_DR;
    }
    if (k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER]) p.buttons |= N64_START;
    if (k[SDL_SCANCODE_X]) p.buttons |= N64_A;
    if (k[SDL_SCANCODE_ESCAPE] || k[SDL_SCANCODE_BACKSPACE]) p.buttons |= N64_B;
    if (k[SDL_SCANCODE_SPACE] || k[SDL_SCANCODE_Z]) p.buttons |= N64_Z;
    if (k[SDL_SCANCODE_Q]) p.buttons |= N64_L;
    if (k[SDL_SCANCODE_E]) p.buttons |= N64_R;
    if (k[SDL_SCANCODE_I]) p.buttons |= N64_CU;
    if (k[SDL_SCANCODE_K]) p.buttons |= N64_CD;
    if (k[SDL_SCANCODE_J]) p.buttons |= N64_CL;
    if (k[SDL_SCANCODE_L]) p.buttons |= N64_CR;
    if (racing) {
        if (up) p.buttons |= N64_A;      /* gas */
        if (down) p.buttons |= N64_B;    /* brake */
    }
    float target = 0;
    if (left) target -= 1;
    if (right) target += 1;
    /* HOST: keys are digital; ramp the virtual stick X over ~0.15 s to full
     * range so a tap is not a full-lock jerk (an analog stick does this physically) */
    const float rate = 1.0f / 9.0f;
    if (target == 0) g_steer_ramp = 0;
    else { g_steer_ramp += target > 0 ? rate : -rate; if (g_steer_ramp > 1) g_steer_ramp = 1; if (g_steer_ramp < -1) g_steer_ramp = -1; }
    if (target != 0 && (g_steer_ramp > 0) != (target > 0)) g_steer_ramp = target * rate;
    float sx = g_steer_ramp * 80;
    float sy = (up ? 80.0f : 0.0f) - (down ? 80.0f : 0.0f);   /* stick Y (up = +) */

    /* game controller: A / B = A / B, right / left trigger = A (gas) / B (brake),
     * L1 / R1 = L / R, Y = Z, Start = START, D-pad = D-pad, left stick = analog
     * stick, right stick = C buttons, X = C-Left (reverse) */
    SDL_GameController *g = controller();
    if (g) {
        float rt = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
        float lt = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_A) || rt > 0.3f) p.buttons |= N64_A;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_B) || lt > 0.3f) p.buttons |= N64_B;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) p.buttons |= N64_L;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) p.buttons |= N64_R;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_X)) p.buttons |= N64_CL;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_Y)) p.buttons |= N64_Z;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_START)) p.buttons |= N64_START;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_UP)) p.buttons |= N64_DU;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) p.buttons |= N64_DD;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) p.buttons |= N64_DL;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) p.buttons |= N64_DR;
        /* SDL stick y is down-positive: negate so up = + (as GCController) */
        float rx = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
        float ry = -SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        if (ry > 0.5f) p.buttons |= N64_CU;
        if (ry < -0.5f) p.buttons |= N64_CD;
        if (rx < -0.5f) p.buttons |= N64_CL;
        if (rx > 0.5f) p.buttons |= N64_CR;
        float ax = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        float ay = -SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
        if (fabsf(ax) > fabsf(sx / 80)) sx = ax * 80;     /* N64 stick range ~ +-80 */
        if (fabsf(ay) > fabsf(sy / 80)) sy = ay * 80;
    }
    float rx = roundf(sx), ry = roundf(sy);
    p.sx = (int8_t)(rx > 127 ? 127 : rx < -127 ? -127 : rx);
    p.sy = (int8_t)(ry > 127 ? 127 : ry < -127 ? -127 : ry);
    return p;
}

/* -------------------------------------------------------------------- Game */

typedef enum { G_STARTING, G_RACE, G_BOOT } GState;

static struct {
    GState state;
    int quickStart;
    int selectedCar, selectedVenue;
    double startTime;
    int paused, quit;
    int fixedStep;
    double tickAccum, lastTick;
    int interpOn;
    int hasPresentTick;       /* race: draw-time interpolation clock (boot path, fixed step: none) */
    double presentTick;
    int frameNo;
    HleView *hle;
    int hleTried;
    struct { int field; uint16_t buttons; int8_t x, y; int hold; } script[512];
    int nscript;
} G;

static UIState ui;

static void set_env(const char *k, const char *v)
{
#ifdef _WIN32
    _putenv_s(k, v);   /* the CRT environment gcb_init's getenv reads */
#else
    setenv(k, v, 1);
#endif
}

/* Optional extra, NOT original behaviour (Settings.swift, docs/084 sec. 3):
 * "Show EXIT GAME" enables the MAIN MENU's hidden row 9 on the boot path;
 * selecting it quits to the desktop. RUSH_SHOW_EXIT_GAME=1. */
static int show_exit_game(void) { return env_is("RUSH_SHOW_EXIT_GAME", "1"); }
/* NEW, NOT original behaviour (docs/103): the ONLINE screens (MAIN MENU row 5). RUSH_ONLINE=1. */
static int online_screens(void) { return env_is("RUSH_ONLINE", "1"); }
/* NEW, NOT original behaviour (docs/136): "Unlock all": every track, arena, car and car part available
 * (the game's own ALL CARS / ALL TRACKS / ALL PARTS switches); nothing of it is saved. RUSH_UNLOCK_ALL=1. */
static int unlock_all(void) { return env_is("RUSH_UNLOCK_ALL", "1"); }

static int start_race(void);

static void start_boot(void)
{
    /* pad script (tools/playable/scripts format: FIELD BUTTONS_HEX [X Y] [HOLD], # comments) */
    const char *sp = env("RUSH_BOOT_SCRIPT");
    unsigned char *txt = sp ? read_file(sp, NULL) : NULL;
    if (txt) {
        char *save = NULL;
        for (char *line = strtok_r((char *)txt, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
            char *h = strchr(line, '#');
            if (h) *h = 0;
            int f, x = 0, y = 0, hold = 0;
            unsigned b;
            int n = sscanf(line, "%d %x %d %d %d", &f, &b, &x, &y, &hold);
            if (n >= 2 && G.nscript < 512) {
                G.script[G.nscript].field = f; G.script[G.nscript].buttons = (uint16_t)b;
                G.script[G.nscript].x = (int8_t)x; G.script[G.nscript].y = (int8_t)y; G.script[G.nscript].hold = hold;
                G.nscript++;
            }
        }
        free(txt);
    }
    G.state = G_BOOT;
    G.hasPresentTick = 0;
    G.lastTick = now_s();
    if (show_exit_game()) {
        gcb_set_exit_game_option(1);
        fprintf(stderr, "[boot] option Show EXIT GAME on (not original behaviour): MAIN MENU row 9 enabled, it quits to the desktop\n");
    }
    if (online_screens()) {
        gcb_set_online_option(1);
        fprintf(stderr, "[boot] option Online on (NEW, not original behaviour): MAIN MENU row 5 ONLINE opens the online screens (demo data)\n");
    }
    if (unlock_all()) {
        gcb_set_unlock_all_option(1);
        fprintf(stderr, "[boot] option Unlock all on (NEW, not original behaviour): every track, arena, car and car part available (the game's ALL CARS / ALL TRACKS / ALL PARTS); nothing of it is saved\n");
    }
    /* controller accessories (docs/111): RUSH_PAK (default "1:mem": a Controller Pak in controller 1, its
     * 32 KB image in the app's data folder %APPDATA%\Rush2049\Rush2049), before power-on */
    char *pref = SDL_GetPrefPath("Rush2049", "Rush2049");
    if (pref) { size_t n = strlen(pref); if (n && (pref[n - 1] == '\\' || pref[n - 1] == '/')) pref[n - 1] = 0; }
    gcb_pak_setup(pref);
    if (pref) SDL_free(pref);
    int rc = gcb_boot_start(res_dir());
    fprintf(stderr, "[boot] gcb_boot_start(%s) = %d; script steps %d\n", res_dir(), rc, G.nscript);
}

int game_init(void)
{
    venues_init();
    memset(&G, 0, sizeof G);
    G.quickStart = env("RUSH_VENUE") != NULL;
    /* gcb_init reads RUSH_BOOT once: "1" = the threaded boot path's configuration
     * (no snapshot-path hooks). The default run IS the boot path, so it gets
     * exactly the validated RUSH_BOOT=1 configuration; the RUSH_VENUE quick start
     * (and RUSH_SELFTEST, Mac only) keep the hooks. An explicit RUSH_BOOT in the
     * environment is left alone (GameCore.swift). */
    if (!getenv("RUSH_BOOT") && !getenv("RUSH_VENUE") && !getenv("RUSH_SELFTEST")) set_env("RUSH_BOOT", "1");
    gcb_init();
    /* cartridge (PI) reads of the decompiled code -> <resources>/data (no ROM image is opened) */
    int nres = gcb_resources_init(res_dir());
    if (nres >= 0) fprintf(stderr, "[resources] data/: %d cartridge ranges mapped (boot.bin + raw resources)\n", nres);
    else fprintf(stderr, "[resources] data/MANIFEST.txt missing: run tools/playable/make_resources.py %s\n", res_dir());
    car_names_init();

    G.fixedStep = env_is("RUSH_FIXEDSTEP", "1") || env("RUSH_SHOT") || env_is("RUSH_AUTOPILOT", "1");
    G.interpOn = !env_is("RUSH_HLE_INTERP", "0");
    ui.audioLabel = "AUDIO: DECOMPILED MUSYX ENGINE + HIGH-LEVEL MIXER";

    /* RUSH_VENUE=<venue key or index 0..18>, RUSH_CAR=<0..12>: developer quick start */
    const char *v = env("RUSH_VENUE");
    if (v) {
        char *end;
        long i = strtol(v, &end, 10);
        if (!*end && i >= 0 && i < NVENUES) G.selectedVenue = (int)i;
        else for (int k = 0; k < NVENUES; k++) if (!strcmp(g_venues[k].key, v)) G.selectedVenue = k;
    }
    const char *c = env("RUSH_CAR");
    if (c) { int i = atoi(c), mx = (g_ncars > 1 ? g_ncars : 1) - 1; G.selectedCar = i < 0 ? 0 : i > mx ? mx : i; }

    if (overlay_init() != 0) fprintf(stderr, "[render] overlay shaders failed\n");

    G.startTime = now_s();
    if (G.quickStart) start_race();
    else start_boot();
    return 0;
}

static int ticks_due(void)
{
    if (G.fixedStep) return 1;
    double now = now_s(), d = now - G.lastTick;
    G.tickAccum += d < 0.25 ? d : 0.25;
    G.lastTick = now;
    int t = (int)(G.tickAccum * 60);
    G.tickAccum -= t / 60.0;
    return t;
}

/* Boot path: one VI field per 1/60 s tick (wall time; fixed step = 1 per frame). */
static void update_boot(const Uint8 *held)
{
    if (gcb_exit_game_requested()) {   /* the game ran EXIT GAME (option Show EXIT GAME) */
        fprintf(stderr, "[boot] EXIT GAME selected: quitting to the desktop\n");
        G.quit = 1;
        return;
    }
    int ticks = ticks_due();
    for (int k = 0; k < ticks; k++) {
        PadState pad = pad_poll(held, game_is_racing());
        GcbBootInfo bi;
        gcb_boot_info(&bi);
        int f = (int)bi.granted;
        for (int i = 0; i < G.nscript; i++) {
            if (G.script[i].field > f) continue;
            if (G.script[i].hold > 0 && f >= G.script[i].field + G.script[i].hold) pad.buttons = 0;
            else pad.buttons |= G.script[i].buttons;
            pad.sx = G.script[i].x; pad.sy = G.script[i].y;
        }
        gcb_set_pad(0, pad.buttons, pad.sx, pad.sy);
        gcb_boot_tick();
        rumble_update();
    }
}

/* Debug line + the draw-time interpolation clock (race). */
static void pull_state(void)
{
    /* HLE draw-time interpolation clock (docs/061 P6): gcb ticks + the accumulator
     * fraction; fixed-step runs draw the newest frame exactly (no blend) */
    double fr = G.tickAccum * 60;
    G.hasPresentTick = !G.fixedStep;
    G.presentTick = (double)gcb_ticks() + (fr < 0 ? 0 : fr > 1 ? 1 : fr);
    GcbCar me;
    gcb_car(gcb_player_car(), &me);
    char ip[48];
    if (G.interpOn) snprintf(ip, sizeof ip, "on f=%.2f", G.hle ? hle_last_factor(G.hle) : 1.0);
    else snprintf(ip, sizeof ip, "off");
    snprintf(ui.debugLine, sizeof ui.debugLine, "%s  car %s  tick %d  gear %d rpm %d  AI %s  faults %ld  ports %d  %s  %s  interp %s",
             g_venues[G.selectedVenue].name, car_name(core.carIndex), core.frame, me.gear, me.rpm,
             core.aiEnabled ? "on" : "off (dev switch)", gcb_fault_count(), gcb_registry_size(),
             audio_status(), core.useHandPhysics ? "handphys" : "", ip);
}

/* developer quick start (RUSH_VENUE) */
static int start_race(void)
{
    if (!core_load(G.selectedVenue, G.selectedCar)) {
        fprintf(stderr, "[race] RUSH_VENUE=%s: the venue start failed (resources folder?); quitting\n", g_venues[G.selectedVenue].key);
        G.quit = 1;
        return 0;
    }
    core.aiEnabled = !env_is("RUSH_AI", "0");
    core.useHandPhysics = env_is("RUSH_HANDPHYS", "1");
    const char *l = env("RUSH_LAPS");
    if (l && atoi(l) > 0) gcb_set_laps_to_win(atoi(l));   /* the game's own laps option (0x80152734) */
    G.tickAccum = 0; G.lastTick = now_s();
    G.state = G_RACE;
    pull_state();
    return 1;
}

/* one 1/60 s tick: pad bytes for port 0, then gcb_step (race_sim_step + bridge) */
static void race_tick(const Uint8 *held)
{
    PadState pad = pad_poll(held, game_is_racing());
    if (env_is("RUSH_AUTOGAS", "1")) pad.buttons |= N64_A;   /* screenshots / soak runs */
    if (env_is("RUSH_AUTOPILOT", "1")) {                      /* TEST DRIVER (host): steer along the ROM road graph */
        pad.buttons |= N64_A;
        pad.sx = gcb_autopilot_stick(4);
    }
    gcb_set_pad(0, pad.buttons, pad.sx, pad.sy);
    core_step();
}

#define P(sc) (pressed[SDL_SCANCODE_##sc])

static void update_race(const Uint8 *held, const Uint8 *pressed)
{
    if (P(R)) { start_race(); return; }                                                     /* R: restart venue */
    if (P(H)) core.aiEnabled = !core.aiEnabled;                                             /* H: AI on/off */
    if (P(F5)) gcb_live_enable(gcb_live_enabled() ? 0 : 1);                                 /* F5: HLE live / captured frame */
    if (P(F6)) { G.interpOn = !G.interpOn; if (G.hle) hle_set_interp(G.hle, G.interpOn); }  /* F6: draw-time interpolation */
    /* (I / L are the pad's C-Up / C-Right since batch 12: pad_poll) */
    int ticks = ticks_due();
    for (int k = 0; k < ticks; k++) race_tick(held);
    pull_state();
}

static void sync_ui(void)
{
    snprintf(ui.hleLabel, sizeof ui.hleLabel, "%s", G.hle ? hle_label(G.hle) : "HLE: waiting for the first gfx task");
    if (G.state != G_BOOT) return;
    GcbBootInfo bi;
    gcb_boot_info(&bi);
    ui.audioLabel = bi.audio_tasks > 0 ? "AUDIO: THE BOOTED GAME'S RSP AUDIO TASKS -> HIGH-LEVEL MIXER"
                                       : "AUDIO: RSP AUDIO TASKS -> HIGH-LEVEL MIXER; THE BOOTED GAME HAS POSTED NONE YET";
    char stubs[64] = "";
    for (int i = 0; i < bi.stubs && i < 4; i++) { char s[12]; snprintf(s, sizeof s, "%s%08X", i ? " " : "", bi.stub_addr[i]); strcat(stubs, s); }
    snprintf(ui.debugLine, sizeof ui.debugLine, "BOOT (game's own spine)  field %u  game frames %u  state %08X  gfx %ld  audio tasks %ld  stubs %d %s  %s",
             bi.field, bi.frames, bi.state, bi.gfx_tasks, bi.audio_tasks, bi.stubs, stubs, audio_status());
}

void game_update(const Uint8 *held, const Uint8 *pressed)
{
    if (G.quit) return;
    const char *q = env("RUSH_QUIT_AFTER");
    if (q && now_s() - G.startTime > atof(q)) { G.quit = 1; return; }
    if (G.state == G_RACE && P(P)) G.paused = !G.paused;   /* P (quick start) */
    if (G.paused) return;
    switch (G.state) {
    case G_STARTING: break;
    case G_RACE: update_race(held, pressed); break;
    case G_BOOT: update_boot(held); break;
    }
    sync_ui();
}

void game_render(int W, int H, float dt)
{
    (void)dt;
    G.frameNo++;
    /* one view: the game's own display lists (live frame build), race or boot */
    int active = G.state != G_STARTING;
    if (active && !G.hle && !G.hleTried) {
        G.hleTried = 1;
        G.hle = hle_create();
        if (G.hle) hle_set_interp(G.hle, G.interpOn);
        else fprintf(stderr, "[hle] renderer unavailable\n");
    }
    if (active && G.hle) hle_update(G.hle, G.frameNo);
    glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 1);
    glDepthMask(GL_TRUE);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (active && G.hle) hle_draw(G.hle, W, H, G.state == G_RACE && G.hasPresentTick, G.presentTick);
    if (active) {
        if (G.hle) snprintf(ui.hleLabel, sizeof ui.hleLabel, "%s", hle_label(G.hle));
        overlay_draw(&ui, W, H);
    }
}

int game_wants_quit(void) { return G.quit; }

void game_shutdown(void)
{
    if (G.hle) hle_destroy(G.hle);
    G.hle = NULL;
    if (g_pad) SDL_GameControllerClose(g_pad);
}
