/* Rush2049-Win/src/game.c — port of Game/Game.swift, Game/GameCore.swift,
 * Game/Interp.swift and Input/PadInput.swift (docs/061).
 *
 * The game runs on gamecore's 8 MB RDRAM mirror. A session starts from the
 * game's OWN code (docs/075): power-on boot from the resources folder, the
 * game's menus, its race load up to the first race frame
 * (gcb_standalone_start; no RAM snapshot, no ROM). Then every 1/60 s tick runs
 * the decompiled code through gcb_step: input chain -> per-car update (ROM
 * physics + ROM AI) -> race logic. This file only feeds pads, reads state and
 * draws.
 *
 * Menus: title -> MAIN MENU (decompiled draw) -> START GAME mode list
 * (decompiled input handler 0x80399D10) -> SELECT CAR (13 ROM cars) ->
 * SELECT TRACK (debug venue list) -> race. The ROM's own car/track select
 * screens are not wired here: those two lists are a debug selector. */
#include "game.h"
#include "gcb.h"
#include "gl.h"
#include "util.h"
#include "vmath.h"
#include "scene.h"
#include "overlay.h"
#include "frontend.h"
#include "audio.h"
#include "hle.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ------------------------------------------------------------------ venues */

typedef struct { char name[16]; char mesh[16]; int index; const char *kind; } Venue;
static Venue g_venues[19];
static const int NVENUES = 19;

static void venues_init(void)
{
    int k = 0;
    for (int i = 1; i <= 6; i++, k++) { snprintf(g_venues[k].name, 16, "TRACK %d", i); snprintf(g_venues[k].mesh, 16, "track%d", i); g_venues[k].index = i - 1; g_venues[k].kind = "RACE"; }
    for (int i = 1; i <= 8; i++, k++) { snprintf(g_venues[k].name, 16, "BATTLE %d", i); snprintf(g_venues[k].mesh, 16, "battle%d", i); g_venues[k].index = i + 5; g_venues[k].kind = "BATTLE"; }
    for (int i = 1; i <= 4; i++, k++) { snprintf(g_venues[k].name, 16, "STUNT %d", i); snprintf(g_venues[k].mesh, 16, "stunt%d", i); g_venues[k].index = i + 13; g_venues[k].kind = "STUNT"; }
    snprintf(g_venues[k].name, 16, "OBSTACLE 1"); snprintf(g_venues[k].mesh, 16, "obstacle1"); g_venues[k].index = 18; g_venues[k].kind = "OBSTACLE";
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

typedef struct { V3 pos, fwd, left, up; float speed; GcbCar raw; } CoreCar;

static struct {
    int venue;            /* index into g_venues */
    int carIndex;
    int loaded;
    int aiEnabled, useHandPhysics;
    int frame;
    int menuStateLoaded;
} core = { 0, 0, 0, 1, 0, 0, 0 };

/* ROM -> app frame. ROM world: x east, y up, z south. App: x east, y = ROM z, z up. */
static V3 rom_to_app(float x, float y, float z) { return v3(x, z, y); }

static CoreCar core_car(int i)
{
    CoreCar c;
    gcb_car(i, &c.raw);
    const float *p = c.raw.pos, *m = c.raw.M;
    /* body axis k in world = row k of the stored M */
    c.left = rom_to_app(m[0], m[1], m[2]);
    c.up = rom_to_app(m[3], m[4], m[5]);
    c.fwd = rom_to_app(m[6], m[7], m[8]);
    c.pos = rom_to_app(p[0], p[1], p[2]);
    c.speed = c.raw.speed;
    return c;
}

static int core_body_of_car(int i)
{
    int slot = gcb_rs16(0x8014A250u + (uint32_t)i * 0x808u + 0x7C6u);
    return gcb_car_body(slot > 0 ? slot : 0);
}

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
    core.menuStateLoaded = 0;
    core.carIndex = gcb_car_body(gcb_player_car());
    core.frame = 0;
    core.loaded = 1;
    fprintf(stderr, "[gamecore] %s: started by the game's own race load (field %u, %u game frames, state %08X, %.2f s); player car body %d (%s), cars %d, track id %d\n",
            g_venues[v].name, info.field, info.frames, info.state, now_s() - t0, core.carIndex, car_name(core.carIndex), gcb_num_cars(), gcb_track_id());
    return 1;
}

static int core_load_menu_state(void)
{
    core.loaded = 0;
    GcbStandaloneReq rq;
    GcbStandaloneInfo info;
    memset(&rq, 0, sizeof rq);
    rq.stop = GCB_SA_MAINMENU;
    if (gcb_standalone_start(res_dir(), &rq, &info) != 0) {
        core.menuStateLoaded = 0;
        fprintf(stderr, "[gamecore] main menu start failed: %s: menus are silent\n", info.error);
        return 0;
    }
    core.menuStateLoaded = 1;
    fprintf(stderr, "[gamecore] main menu reached by the game's own boot (field %u, %u game frames): menu music from the decompiled MusyX engine\n", info.field, info.frames);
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

/* ------------------------------------------------- render interpolation
 * (docs/061 P4.1, PRESENTATION ONLY). Each car keeps the pose of its own last
 * two updates and is drawn blended by how far wall time has moved past its
 * newest update: f = clamp((T - t1) / (t1 - t0), 0, 1). A jump larger than
 * `snap` ft (re-placed car, respawn) is not blended. */

typedef struct { V3 pos, fwd, left, up; } Pose;
typedef struct { Pose prev, cur; double t0, t1; int valid; } Track;
static Track g_tracks[8];
static int g_interp_on = 1;
static const float SNAP = 60;

static int pose_eq(const Pose *a, const Pose *b) { return v3eq(a->pos, b->pos) && v3eq(a->fwd, b->fwd) && v3eq(a->left, b->left) && v3eq(a->up, b->up); }

static void interp_reset(void) { memset(g_tracks, 0, sizeof g_tracks); }

static void interp_record(int i, Pose s, double tick)
{
    if (i < 0 || i >= 8) return;
    Track *t = &g_tracks[i];
    if (!t->valid || v3len(v3sub(s.pos, t->cur.pos)) > SNAP) {
        if (t->valid && pose_eq(&s, &t->cur)) return;
        t->prev = t->cur = s; t->t0 = tick - 1; t->t1 = tick; t->valid = 1;
        return;
    }
    if (pose_eq(&s, &t->cur)) return;          /* not updated this tick */
    t->prev = t->cur; t->t0 = t->t1;
    t->cur = s; t->t1 = tick;
}

static float interp_factor(int i, double T)
{
    if (i < 0 || i >= 8 || !g_tracks[i].valid || !(g_tracks[i].t1 > g_tracks[i].t0)) return 1;
    double f = (T - g_tracks[i].t1) / (g_tracks[i].t1 - g_tracks[i].t0);
    return (float)(f < 0 ? 0 : f > 1 ? 1 : f);
}

/* rotation of the body axes; the ROM frame may be left-handed relative to
 * left x up (rom_to_app swaps y/z): hand = -1 then, fwd = -(left x up) */
static Quat pose_quat(const Pose *s, float *hand)
{
    V3 l = v3norm(s->left);
    V3 u = v3norm(v3sub(s->up, v3mul(l, v3dot(s->up, l))));
    V3 f = v3cross(l, u);
    *hand = v3dot(f, s->fwd) < 0 ? -1.0f : 1.0f;
    return quat_from_cols(l, u, f);
}

static int interp_pose(int i, double T, Pose *out)
{
    if (i < 0 || i >= 8 || !g_tracks[i].valid) return 0;
    const Track *t = &g_tracks[i];
    if (!g_interp_on) { *out = t->cur; return 1; }
    float f = interp_factor(i, T);
    if (f >= 1) { *out = t->cur; return 1; }
    float ha, hb;
    Quat qa = pose_quat(&t->prev, &ha), qb = pose_quat(&t->cur, &hb);
    (void)hb;
    V3 c0, c1, c2;
    quat_cols(quat_slerp(qa, qb, f), &c0, &c1, &c2);
    out->pos = v3add(t->prev.pos, v3mul(v3sub(t->cur.pos, t->prev.pos), f));
    out->fwd = v3mul(c2, ha);
    out->left = c0;
    out->up = c1;
    return 1;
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

static PadState pad_poll(const Uint8 *k)
{
    PadState p = { 0, 0, 0 };
    if (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) p.buttons |= N64_A;        /* gas */
    if (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]) p.buttons |= N64_B;      /* brake */
    if (k[SDL_SCANCODE_E]) p.buttons |= N64_R;                              /* gear up */
    if (k[SDL_SCANCODE_Q]) p.buttons |= N64_CD;                             /* gear down */
    if (k[SDL_SCANCODE_X]) p.buttons |= N64_CL;                             /* reverse */
    if (k[SDL_SCANCODE_Z] || k[SDL_SCANCODE_SPACE]) p.buttons |= N64_Z;
    if (k[SDL_SCANCODE_RETURN]) p.buttons |= N64_START;
    float target = 0;
    if (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) target -= 1;
    if (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) target += 1;
    /* HOST: keys are digital; ramp the virtual stick over ~0.15 s so a tap is
     * not a full-lock jerk (an analog stick does this physically) */
    const float rate = 1.0f / 9.0f;
    if (target == 0) g_steer_ramp = 0;
    else { g_steer_ramp += target > 0 ? rate : -rate; if (g_steer_ramp > 1) g_steer_ramp = 1; if (g_steer_ramp < -1) g_steer_ramp = -1; }
    if (target != 0 && (g_steer_ramp > 0) != (target > 0)) g_steer_ramp = target * rate;
    float sx = g_steer_ramp * 80, sy = 0;
    SDL_GameController *g = controller();
    if (g) {
        float rt = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
        float lt = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_A) || rt > 0.3f) p.buttons |= N64_A;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_B) || lt > 0.3f) p.buttons |= N64_B;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) p.buttons |= N64_R;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) p.buttons |= N64_CD;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_X)) p.buttons |= N64_CL;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_Y)) p.buttons |= N64_Z;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_START)) p.buttons |= N64_START;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_UP)) p.buttons |= N64_DU;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) p.buttons |= N64_DD;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) p.buttons |= N64_DL;
        if (SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) p.buttons |= N64_DR;
        float ax = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        float ay = -SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;   /* SDL y is down */
        if (fabsf(ax) > fabsf(sx / 80)) sx = ax * 80;     /* N64 stick range ~ +-80 */
        sy = ay * 80;
    }
    float rx = roundf(sx), ry = roundf(sy);
    p.sx = (int8_t)(rx > 127 ? 127 : rx < -127 ? -127 : rx);
    p.sy = (int8_t)(ry > 127 ? 127 : ry < -127 ? -127 : ry);
    return p;
}

/* -------------------------------------------------------------------- Game */

typedef enum { G_MENU, G_MAINMENU, G_MODESELECT, G_CARSELECT, G_TRACKSELECT, G_RACE, G_RESULTS, G_BOOT } GState;

static struct {
    GState state;
    int selectedCar, selectedVenue, selectedMode;
    double startTime;
    int paused, quit;
    int fixedStep;
    int finishFrame;          /* -1 none */
    double tickAccum, lastTick;
    double menuTickAccum, menuLastTick;
    /* renderer state (Renderer.swift) */
    int useScene, hleEnabled, freeOrbit;
    int hasPresentTick;
    double presentTick;
    CarPose poses[8];
    int nPoses, playerIndex;
    int frameNo;
    HleView *hle;
    int hleTried;
    /* boot path */
    int bootMode;
    struct { int field; uint16_t buttons; int8_t x, y; int hold; } script[512];
    int nscript;
} G;

static UIState ui;

static const char *env(const char *k) { const char *v = getenv(k); return v && *v ? v : NULL; }
static int env_is(const char *k, const char *v) { const char *e = env(k); return e && !strcmp(e, v); }

int game_init(void)
{
    venues_init();
    gcb_init();
    /* cartridge (PI) reads of the decompiled code -> <resources>/data (no ROM image is opened) */
    int nres = gcb_resources_init(res_dir());
    if (nres >= 0) fprintf(stderr, "[resources] %s/data: %d cartridge ranges mapped (boot.bin + raw resources)\n", res_dir(), nres);
    else fprintf(stderr, "[resources] %s/data/MANIFEST.txt missing: run tools/playable/make_resources.py\n", res_dir());
    /* char widths for the HUD text sink: ROM font metrics (big: ids 1/4, small: 12/2) */
    romfont_load();
    static const int ids[4][2] = { { 1, 0 }, { 4, 0 }, { 12, 1 }, { 2, 1 } };
    for (int k = 0; k < 4; k++) {
        int32_t w[128];
        for (int c = 0; c < 128; c++) w[c] = 8;
        for (int c = 32; c < 127; c++) w[c] = (int32_t)lroundf(romfont_char_width(c, ids[k][1]));
        gcb_set_char_widths(ids[k][0], w);
    }
    car_names_init();

    memset(&G, 0, sizeof G);
    G.state = G_MENU;
    G.finishFrame = -1;
    G.fixedStep = env_is("RUSH_FIXEDSTEP", "1") || env("RUSH_SHOT") || env_is("RUSH_AUTOPILOT", "1");
    G.hleEnabled = env_is("RUSH_RENDER", "hle");
    g_interp_on = !env_is("RUSH_INTERP", "0");
    ui.audioLabel = "AUDIO: DECOMPILED MUSYX ENGINE + HIGH-LEVEL MIXER; ENGINE-SOUND / VOICE CALLS STUBBED";
    ui.totalLaps = 3; ui.totalCars = 8; ui.lap = 1; ui.position = 1;

    /* RUSH_VENUE=<mesh name or index>, RUSH_CAR=<0..12>: skip the menus */
    const char *v = env("RUSH_VENUE");
    if (v) {
        char *end;
        long i = strtol(v, &end, 10);
        if (!*end && i >= 0 && i < NVENUES) G.selectedVenue = (int)i;
        else for (int k = 0; k < NVENUES; k++) if (!strcmp(g_venues[k].mesh, v)) G.selectedVenue = k;
    }
    const char *c = env("RUSH_CAR");
    if (c) { int i = atoi(c), mx = (g_ncars > 1 ? g_ncars : 1) - 1; G.selectedCar = i < 0 ? 0 : i > mx ? mx : i; }

    if (scene_init() != 0) fprintf(stderr, "[render] stand-in scene shaders failed\n");
    if (overlay_init() != 0) fprintf(stderr, "[render] overlay shaders failed\n");

    G.startTime = now_s();
    /* RUSH_BOOT=1: the game boots from its own decompiled spine (gcb_boot_*, docs/061 P5) */
    G.bootMode = env_is("RUSH_BOOT", "1");
    if (G.bootMode) {
        const char *sp = env("RUSH_BOOT_SCRIPT");   /* FIELD BUTTONS_HEX [X Y] [HOLD] per line, # comments */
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
        G.hleEnabled = 1;
        G.useScene = 1;
        G.lastTick = now_s();
        int rc = gcb_boot_start(res_dir());
        fprintf(stderr, "[boot] gcb_boot_start(%s) = %d; script steps %d\n", res_dir(), rc, G.nscript);
    }
    return 0;
}

static int ticks_due(double *accum, double *last)
{
    if (G.fixedStep) return 1;
    double now = now_s(), d = now - *last;
    *accum += d < 0.25 ? d : 0.25;
    *last = now;
    int t = (int)(*accum * 60);
    *accum -= t / 60.0;
    return t;
}

static void update_boot(const Uint8 *held)
{
    int ticks = ticks_due(&G.tickAccum, &G.lastTick);
    for (int k = 0; k < ticks; k++) {
        PadState pad = pad_poll(held);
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
    }
}

/* menu music (docs/061 P5): the menus run on the main-menu image with the menu
 * song playing; each 1/60 s tick the audio side runs one VI frame */
static void menu_audio(void)
{
    if (!core.menuStateLoaded) {
        if (!core_load_menu_state()) return;
        G.menuTickAccum = 0; G.menuLastTick = now_s();
    }
    int ticks = ticks_due(&G.menuTickAccum, &G.menuLastTick);
    for (int k = 0; k < ticks; k++) gcb_audio_vi_tick();
}

static void record_poses(void)
{
    double t = core.frame;
    int n = gcb_num_cars();
    for (int i = 0; i < n && i < 8; i++) {
        CoreCar c = core_car(i);
        Pose p = { c.pos, c.fwd, c.left, c.up };
        interp_record(i, p, t);
    }
}

/* render time in ticks: ticks run + the accumulator's fraction of the next one
 * (fixed-step runs draw the newest state: fraction 1) */
static double render_tick(void)
{
    double f = G.tickAccum * 60;
    return core.frame + (G.fixedStep ? 1 : (f < 0 ? 0 : f > 1 ? 1 : f));
}

static void pull_state(void)
{
    int pi = gcb_player_car(), n = gcb_num_cars();
    if (n > 8) n = 8;
    double T = render_tick();
    for (int i = 0; i < n; i++) {
        CoreCar c = core_car(i);
        Pose s;
        if (!interp_pose(i, T, &s)) { s.pos = c.pos; s.fwd = c.fwd; s.left = c.left; s.up = c.up; }
        G.poses[i].body = core_body_of_car(i);
        G.poses[i].pos = s.pos; G.poses[i].fwd = s.fwd; G.poses[i].left = s.left; G.poses[i].up = s.up;
    }
    G.nPoses = n;
    /* HLE draw-time interpolation clock: gcb ticks + the accumulator fraction */
    double fr = G.tickAccum * 60;
    G.hasPresentTick = !G.fixedStep;
    G.presentTick = (double)gcb_ticks() + (fr < 0 ? 0 : fr > 1 ? 1 : fr);
    G.playerIndex = pi;
    CoreCar me = core_car(pi);
    ui.racing = 1;
    ui.lap = me.raw.lap + 1;
    ui.totalLaps = gcb_laps_to_win();
    ui.position = me.raw.place + 1;
    ui.totalCars = gcb_num_cars();
    ui.raceTime = gcb_race_time();
    ui.finished = me.raw.finished == 1;
    ui.finishPosition = me.raw.place + 1;
    ui.finishTime = me.raw.finishTime;
    ui.nHudText = gcb_hud_text(ui.hudText, 64);
    int size = 0;
    ui.minimapSize = gcb_hud_minimap(ui.minimap, (int)sizeof ui.minimap, &size) > 0 ? size : 0;
    ui.nDots = 0;
    if (ui.minimapSize) {
        for (int i = 0; i < gcb_num_cars() && i < 8; i++) {
            GcbCar c;
            gcb_car(i, &c);
            float col, row;
            if (gcb_minimap_project(c.pos[0], c.pos[2], ui.minimapSize, &col, &row)) {
                ui.dots[ui.nDots].x = col; ui.dots[ui.nDots].y = row; ui.dots[ui.nDots].me = i == pi; ui.nDots++;
            }
        }
    }
    snprintf(ui.venueKind, sizeof ui.venueKind, "%s", g_venues[G.selectedVenue].kind);
    char ip[48];
    if (g_interp_on) snprintf(ip, sizeof ip, "on f=%.2f", interp_factor(pi, render_tick())); else snprintf(ip, sizeof ip, "off");
    snprintf(ui.debugLine, sizeof ui.debugLine, "%s  car %s  tick %d  gear %d rpm %d  AI %s  faults %ld  ports %d  %s  %s  interp %s",
             g_venues[G.selectedVenue].name, car_name(core.carIndex), core.frame, me.raw.gear, me.raw.rpm,
             core.aiEnabled ? "on" : "off (dev switch)", gcb_fault_count(), gcb_registry_size(),
             audio_status(), core.useHandPhysics ? "handphys" : "", ip);
}

static void start_race(void)
{
    if (!core_load(G.selectedVenue, G.selectedCar)) { G.state = G_TRACKSELECT; return; }
    core.aiEnabled = !env_is("RUSH_AI", "0");
    core.useHandPhysics = env_is("RUSH_HANDPHYS", "1");
    const char *l = env("RUSH_LAPS");
    if (l && atoi(l) > 0) gcb_set_laps_to_win(atoi(l));   /* the game's own laps option (0x80152734) */
    scene_load_venue(g_venues[G.selectedVenue].mesh);
    G.useScene = 1;
    G.freeOrbit = env_is("RUSH_ORBIT", "1");
    G.finishFrame = -1;
    G.tickAccum = 0; G.lastTick = now_s();
    interp_reset();
    G.state = G_RACE;
    record_poses();
    pull_state();
}

/* one 1/60 s tick: pad bytes for port 0, then gcb_step */
static void race_tick(const Uint8 *held)
{
    PadState pad = pad_poll(held);
    if (env_is("RUSH_AUTOGAS", "1")) pad.buttons |= N64_A;
    if (env_is("RUSH_AUTOPILOT", "1")) {          /* TEST DRIVER (host): steer along the ROM road graph */
        pad.buttons |= N64_A;
        pad.sx = gcb_autopilot_stick(4);
    }
    gcb_set_pad(0, pad.buttons, pad.sx, pad.sy);
    core_step();
}

#define P(sc) (pressed[SDL_SCANCODE_##sc])
#define CONFIRM (P(RETURN) || P(SPACE))

static void update_race(const Uint8 *held, const Uint8 *pressed)
{
    if (P(ESCAPE)) { G.state = G_TRACKSELECT; ui.menuIndex = G.selectedVenue; return; }   /* Esc: selector */
    if (P(R)) { start_race(); return; }                                                      /* R: restart venue */
    if (P(H)) core.aiEnabled = !core.aiEnabled;                                              /* H: AI on/off */
    if (P(C)) G.freeOrbit = !G.freeOrbit;                                                    /* C: camera */
    if (P(P)) G.paused = !G.paused;                                                          /* P */
    if (P(G)) G.hleEnabled = !G.hleEnabled;                                                  /* G: HLE renderer (game DL) */
    if (P(L)) gcb_live_enable(gcb_live_enabled() ? 0 : 1);                                   /* L: HLE live / captured */
    if (P(I)) { g_interp_on = !g_interp_on; if (G.hle) hle_set_interp(G.hle, g_interp_on); } /* I: render interpolation */
    int ticks = ticks_due(&G.tickAccum, &G.lastTick);
    for (int k = 0; k < ticks; k++) { race_tick(held); record_poses(); }
    pull_state();
    GcbCar me;
    gcb_car(gcb_player_car(), &me);
    if (me.finished == 1 && G.finishFrame < 0) G.finishFrame = core.frame;
    if (G.finishFrame >= 0 && core.frame - G.finishFrame > 120) G.state = G_RESULTS;   /* let the car roll over the line */
}

static void sync_ui(void)
{
    switch (G.state) {
    case G_MENU: ui.screen = UI_TITLE; break;
    case G_MAINMENU: ui.screen = UI_MAINMENU; break;
    case G_MODESELECT:
        ui.screen = UI_MODESELECT;
        ui.nItems = 7;
        for (int i = 0; i < 7; i++) { ui.items[i] = fe_bridge_mode_string(i); ui.itemEnabled[i] = fe_bridge_item_active(i); }
        break;
    case G_CARSELECT:
        ui.screen = UI_CARSELECT;
        ui.nItems = g_ncars < 32 ? g_ncars : 32;
        for (int i = 0; i < ui.nItems; i++) { ui.items[i] = g_car_names[i]; ui.itemEnabled[i] = 1; }
        break;
    case G_TRACKSELECT:
        ui.screen = UI_TRACKSELECT;
        ui.nItems = NVENUES;
        for (int i = 0; i < NVENUES; i++) { ui.items[i] = g_venues[i].name; ui.itemEnabled[i] = 1; }
        break;
    case G_RACE: ui.screen = UI_RACE; break;
    case G_RESULTS: ui.screen = UI_RESULTS; break;
    case G_BOOT: {
        ui.screen = UI_RACE;
        ui.racing = 1;
        snprintf(ui.hleLabel, sizeof ui.hleLabel, "%s", G.hle ? hle_label(G.hle) : "HLE: waiting for the first gfx task");
        GcbBootInfo bi;
        gcb_boot_info(&bi);
        ui.audioLabel = bi.audio_tasks > 0 ? "AUDIO: THE BOOTED GAME'S RSP AUDIO TASKS -> HIGH-LEVEL MIXER"
                                           : "AUDIO: RSP AUDIO TASKS -> HIGH-LEVEL MIXER; THE BOOTED GAME HAS POSTED NONE YET";
        char stubs[64] = "";
        for (int i = 0; i < bi.stubs && i < 4; i++) { char s[12]; snprintf(s, sizeof s, "%s%08X", i ? " " : "", bi.stub_addr[i]); strcat(stubs, s); }
        snprintf(ui.debugLine, sizeof ui.debugLine, "BOOT (game's own spine)  field %u  game frames %u  state %08X  gfx %ld  audio tasks %ld  stubs %d %s  %s",
                 bi.field, bi.frames, bi.state, bi.gfx_tasks, bi.audio_tasks, bi.stubs, stubs, audio_status());
        return;
    }
    }
    snprintf(ui.carName, sizeof ui.carName, "%s", car_name(core.loaded ? core.carIndex : G.selectedCar));
    snprintf(ui.trackName, sizeof ui.trackName, "%s", g_venues[G.selectedVenue].name);
    if (G.hleEnabled) snprintf(ui.hleLabel, sizeof ui.hleLabel, "%s", G.hle ? hle_label(G.hle) : "HLE: renderer unavailable");
    else ui.hleLabel[0] = 0;
}

void game_update(const Uint8 *held, const Uint8 *pressed)
{
    const char *q = env("RUSH_QUIT_AFTER");
    if (q && now_s() - G.startTime > atof(q)) { G.quit = 1; return; }
    if (G.paused) {
        if (G.state == G_RACE && P(P)) G.paused = 0;
        return;
    }
    if (G.state != G_RACE && G.state != G_RESULTS && G.state != G_BOOT && !(G.state == G_MENU && env("RUSH_VENUE"))) menu_audio();
    switch (G.state) {
    case G_MENU: {
        if (env_is("RUSH_AUTORACE", "1") || env("RUSH_VENUE")) { start_race(); break; }
        const char *scr = env("RUSH_SCREEN");
        if (scr && !strcmp(scr, "modeSelect")) { G.state = G_MODESELECT; ui.menuIndex = fe_bridge_load() ? fe_bridge_selection() : 0; break; }
        if (scr && !strcmp(scr, "mainMenu")) { G.state = G_MAINMENU; break; }
        if (scr && !strcmp(scr, "carSelect")) { G.state = G_CARSELECT; ui.menuIndex = G.selectedCar; break; }
        if (CONFIRM) { G.state = G_MAINMENU; ui.menuIndex = 0; }
        break;
    }
    case G_MAINMENU:
        if (P(UP)) ui.menuIndex = (ui.menuIndex + 4) % 5;
        if (P(DOWN)) ui.menuIndex = (ui.menuIndex + 1) % 5;
        if (P(ESCAPE)) G.state = G_MENU;
        if (CONFIRM) { G.state = G_MODESELECT; ui.menuIndex = fe_bridge_load() ? fe_bridge_selection() : 0; }
        break;
    case G_MODESELECT: {
        int sel, confirm;
        fe_bridge_tick_mode_select(P(UP) || P(W), P(DOWN) || P(S), CONFIRM, P(ESCAPE), &sel, &confirm);
        ui.menuIndex = sel;
        if (confirm == 1) { fe_bridge_clear_confirm(); G.selectedMode = sel; G.state = G_CARSELECT; ui.menuIndex = G.selectedCar; }
        else if (confirm == 2) { fe_bridge_clear_confirm(); G.state = G_MAINMENU; ui.menuIndex = 0; }
        break;
    }
    case G_CARSELECT: {   /* DEBUG SELECTOR (not the ROM screen): 13 cars */
        int n = g_ncars > 0 ? g_ncars : 1;
        if (P(UP)) ui.menuIndex = (ui.menuIndex + n - 1) % n;
        if (P(DOWN)) ui.menuIndex = (ui.menuIndex + 1) % n;
        if (P(ESCAPE)) { G.state = G_MODESELECT; ui.menuIndex = G.selectedMode; }
        if (CONFIRM) { G.selectedCar = ui.menuIndex; G.state = G_TRACKSELECT; ui.menuIndex = G.selectedVenue; }
        break;
    }
    case G_TRACKSELECT:   /* DEBUG SELECTOR: 19 venues */
        if (P(UP)) ui.menuIndex = (ui.menuIndex + NVENUES - 1) % NVENUES;
        if (P(DOWN)) ui.menuIndex = (ui.menuIndex + 1) % NVENUES;
        if (P(ESCAPE)) { G.state = G_CARSELECT; ui.menuIndex = G.selectedCar; }
        if (CONFIRM) { G.selectedVenue = ui.menuIndex; start_race(); }
        break;
    case G_RACE: update_race(held, pressed); break;
    case G_RESULTS:
        if (CONFIRM || P(ESCAPE)) { G.state = G_TRACKSELECT; ui.menuIndex = G.selectedVenue; }
        break;
    case G_BOOT: update_boot(held); break;
    }
    sync_ui();
}

void game_render(int W, int H, float dt)
{
    G.frameNo++;
    int showHLE = G.hleEnabled && G.useScene;
    if (showHLE && !G.hle && !G.hleTried) {
        G.hleTried = 1;
        G.hle = hle_create();
        if (G.hle) hle_set_interp(G.hle, g_interp_on && !env_is("RUSH_HLE_INTERP", "0"));
        else fprintf(stderr, "[hle] renderer unavailable\n");
    }
    if (showHLE && G.hle) hle_update(G.hle, G.frameNo);
    glViewport(0, 0, W, H);
    if (G.useScene && !showHLE) glClearColor(0.35f, 0.55f, 0.85f, 1);
    else glClearColor(0, 0, 0, 1);
    glDepthMask(GL_TRUE);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (showHLE) {
        if (G.hle) hle_draw(G.hle, W, H, G.state == G_RACE && G.hasPresentTick, G.presentTick);
    } else if (G.useScene && G.state != G_BOOT) {
        scene_draw(G.poses, G.nPoses, G.playerIndex, G.freeOrbit, dt, W, H);
    }
    /* (menus: the overlay draws the ROM front end over a clear frame) */
    if (G.hleEnabled && G.state != G_BOOT) snprintf(ui.hleLabel, sizeof ui.hleLabel, "%s", G.hle ? hle_label(G.hle) : "HLE: renderer unavailable");
    overlay_draw(&ui, W, H);
}

int game_wants_quit(void) { return G.quit; }

void game_shutdown(void)
{
    if (G.hle) hle_destroy(G.hle);
    G.hle = NULL;
    if (g_pad) SDL_GameControllerClose(g_pad);
}
