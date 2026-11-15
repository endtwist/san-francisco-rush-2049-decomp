/* gamecore/boot/boot_online.c — the ONLINE screens (NEW, not original behaviour;
 * docs/101 sec. 5 owner approved, docs/103). Opt-in: nothing here runs unless the
 * online option is on (boot_online_set(1) before boot_run: the app's "Online"
 * setting, the runner's --online). With the option off boot_online_install() does
 * nothing, so the game is exactly the ROM's.
 *
 * The screens are real front-end screens of the game, built from the game's own
 * menu machinery, the way its OPTIONS screen (state 0x200, main image) builds
 * itself (0x800DABDC set-up, 0x800DA2C0 per-frame update, 0x8010A8D0 text layer,
 * 0x800DA0BC tear-down):
 *   - pill objects: the game's models BUTTON_S3G1 / BUTTON_S1G1 / BUTTON_S2G1 /
 *     CURSORG1 / AB_BUTTONG1 / ARROW_FGG1 (model-name table 0x801164E8), created
 *     with 0x80092E2C + 0x8008E26C, shown / hidden with 0x8008B0D8 / 0x8008AE8C,
 *     freed with 0x80090088; textures BUTTON / BUTTON_SELECT / BUTTON_TITLE / B1 /
 *     CURSOR (0x800B24EC + 0x8008D870); transforms 0x800B5898 / 0x800B5940 /
 *     0x8008B32C; the row "flip" highlight (angle eased 0 -> pi at 4 pi / s,
 *     texture swapped past pi / 2), the spinning cursor, the scroll speed limiter
 *     and the edge alpha fade are the OPTIONS screen's (0x800DA2C0);
 *   - text: a UI element (0x800B37E8 with a descriptor whose draw callback is the
 *     host function below, freed with 0x800B358C) whose callback draws with the
 *     game's text routines: font 0x800B4200 (13 title, 11 rows, under the font
 *     mutex 0x801461D0 as the game does), colour 0x800B74A0 / 0x800B7360, draw
 *     0x800B71D4, centring 0x800B71A0, width 0x800B3FA4, projection of the 3D
 *     rows 0x800A6244, fade 0x800ED66C, shadow 0x800BEA3C, depth 0x800B65B4;
 *     tables use the results screens' cell boxes 0x80100D5C and font 11;
 *   - sounds: 0x800B5FC4 (A / B), 0x800B5F4C (up / down), 0x800B5F88 (left / right);
 *   - input: the front end's edge word 0x8015694C and repeat word 0x80149784.
 *
 * Wiring (all behind the option):
 *   - MAIN MENU row 5 (WEB SITE, hidden in the ROM by the build-constant table
 *     0x803B65E4) is enabled and its label pointer (string 172 of the table
 *     *(0x8017A4F0)) points to the host string "ONLINE"; A on it runs the ROM's
 *     empty case 0x803909B8 (the menu tears itself down) and the host then requests
 *     the state 0x10000000 (the dead DEBUG state, docs/055: no handler, no enter
 *     action, no reader);
 *   - the dispatcher 0x800FD238 gets one extra branch: a hand entry at its address
 *     runs the online screens for state 0x10000000 (then the dispatcher's two
 *     trailing calls 0x800FC9F8 / 0x800C813C), else the registry's dispatcher.
 *
 * Demo data only (no networking yet): rooms, seats, results are static tables.
 * Host data lives in the page 0x807E0000 (zero and unused in the front end):
 * the UI descriptor, the pill records, the per-frame string pool. */
#include "boot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

int boot_online_on;
void boot_online_set(int on) { boot_online_on = on != 0; }

/* ---- host page ----------------------------------------------------------- */
#define HR         0x807E0000u
#define H_DESC     (HR + 0x000)            /* UI element descriptor (0x24 bytes) */
#define H_CB       (HR + 0x0F00)           /* pseudo address of the draw callback (hand entry) */
#define H_VEC      (HR + 0x0080)           /* scratch vec3 */
#define H_COL      (HR + 0x0090)           /* cell colour bytes */
#define H_XY       (HR + 0x00A0)           /* projection output s16[2] */
#define H_SPD      (HR + 0x00B0)           /* f32 row follow speed, cursor follow speed */
#define H_REC      (HR + 0x0100)           /* records, 0x40 each (the OPTIONS layout) */
#define NREC       40
#define H_STR      (HR + 0x1000)           /* string pool (per frame) */
#define H_STR_END  (HR + 0x3000)
#define H_FIX      (HR + 0x3000)           /* fixed strings (written once) */

/* record layout (OPTIONS 0x8011650C): +0 model id, +4 handle (-1 none), +8 f32 angle,
 * +0xC 0x24 matrix, +0x30 f32 pos[3] (the object's 0x30-byte transform at +0xC), +0x3C colour */
#define REC(i)     (H_REC + (u32)(i) * 0x40u)
enum { R_TITLE, R_BBADGE, R_BARROW, R_ABADGE, R_AARROW, R_CURSOR, R_ROW = 8, R_VAL = 24 };
#define MAXROWS 16

/* model ids (the OPTIONS model-name table 0x801164E8) */
enum { M_S3 = 0, M_S1 = 1, M_S2 = 2, M_CURSOR = 3, M_AB = 4, M_ARROW = 6 };
/* the game's texture / string names (main image) */
#define S_CURSOR        0x8012102Cu
#define S_B1            0x80121034u
#define S_BUTTON_TITLE  0x80121038u
#define S_BUTTON_SELECT 0x80121048u
#define S_BUTTON        0x80121058u
static u32 g_s_a1, g_s_online;            /* host copies: "A1" (texture name), "ONLINE" */

static const f32 PI = 3.14159274f, HALF_PI = 1.57079637f;

/* ---- small helpers --------------------------------------------------------- */
static u32 lang(void) { return (u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1); }
static u32 g_pool = H_STR;
static u32 hstr(const char *s)            /* a host string on the mirror (per-frame pool) */
{
    u32 n = (u32)strlen(s) + 1;
    if (g_pool + n > H_STR_END) g_pool = H_STR;
    u32 a = g_pool;
    for (u32 i = 0; i < n; i++) pp_st_u8(a + i, (u8)s[i]);
    g_pool = (a + n + 3u) & ~3u;
    return a;
}
static u32 hfix(u32 *at, const char *s)    /* a fixed host string */
{
    u32 a = *at, n = (u32)strlen(s) + 1;
    for (u32 i = 0; i < n; i++) pp_st_u8(a + i, (u8)s[i]);
    *at = (a + n + 3u) & ~3u;
    return a;
}
/* string i of the game's text table *(0x8017A4F0) (the table the menus label rows from) */
static u32 gstr(u32 i) { return pp_ld_u32(pp_ld_u32(0x8017A4F0u) + i * 4u); }
static void gcopy(char *out, size_t n, u32 a)
{
    size_t i = 0;
    for (; i + 1 < n; i++) { u8 c = pp_ld_u8(a + (u32)i); if (!c) break; out[i] = (char)c; }
    out[i] = 0;
}

static void font(u32 f)                    /* 0x800B4200 under the font mutex, as the game does */
{
    CI(0x80007270u, "iii", "osRecvMesg", 3, A(0x801461D0u), A(0), A(1));
    CI(0x800B4200u, "i", "slot_state_setup", 1, A(f));
    CI(0x800075E0u, "iii", "osJamMesg", 3, A(0x801461D0u), A(0), A(0));
}
static void colour(u32 c) { CV(0x800B74A0u, "i", "dispatch_handler", 1, A(c)); }
/* text colour indices of the game's palette (0x800B74A0): 1 white, 3 grey, 5 red, 11 green,
 * 14 yellow; 0x16 the animated highlight the menus use for the selected item */
enum { C_WHITE = 1, C_GREY = 3, C_RED = 5, C_GREEN = 11, C_YELLOW = 14, C_LIT = 0x16 };
static void rgba(u32 r, u32 g, u32 b, u32 a) { CV(0x800B7360u, "iiii", "set_text_rgba", 4, A(r), A(g), A(b), A(a)); }
static void text_at(s32 x, s32 y, u32 s) { CV(0x800B71D4u, "iii", "state_utility", 3, A((u32)(s32)(s16)x), A((u32)(s32)(s16)y), A(s)); }
static s32 text_w(u32 s) { return (s32)CI(0x800B3FA4u, "ii", "object_manager_update", 2, A(s), A((u32)(s32)(s16)-1)); }
static void text_c(s32 x, s32 y, u32 s) { text_at(x - (text_w(s) >> 1), y, s); }
static void text_r(s32 x, s32 y, u32 s) { text_at(x - text_w(s), y, s); }
static void fade(f32 a) { CV(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(a)); }
static void depth(f32 z) { CV(0x800B65B4u, "f", "render_helper", 1, pp_af(z)); }
static void shadow_default(void)
{
    CV(0x800BEA3Cu, "ii", "func_800BEA3C", 2, A(pp_ld_u32(0x801146BCu)), A(pp_ld_u32(0x801146C0u)));
}
/* a results-screen cell box (0x80100D5C: x, w, colour bytes, y, h) */
static void cell(s32 x, s32 y, s32 w, s32 h, u32 r, u32 g, u32 b, u32 a)
{
    pp_st_u8(H_COL + 0, (u8)r); pp_st_u8(H_COL + 1, (u8)g); pp_st_u8(H_COL + 2, (u8)b); pp_st_u8(H_COL + 3, (u8)a);
    CV(0x80100D5Cu, "iiiii", "func_80100D5C", 5, A((u32)x), A((u32)w), A(H_COL), A((u32)y), A((u32)h));
}
/* screen position of a 3D point (title_pos_calc 0x800A6244, gfx state 0x80150B70) */
static void proj(u32 pos, s32 *x, s32 *y)
{
    PP_FRAME_ROM(fp, 0x20);
    pp_st_u32(fp + 0x10, H_XY);
    CV(0x800A6244u, "iiiii", "title_pos_calc", 5, A(0), A(pos), A(0x80150B70u), A(0), A(H_XY));
    *x = pp_ld_s16(H_XY); *y = pp_ld_s16(H_XY + 2);
}
static void snd_ok(u32 b) { CV(0x800B5FC4u, "i", "resource_type_select", 1, A(b)); }
static void snd_move(u32 b) { CV(0x800B5F4Cu, "i", "audio_distance_atten", 1, A(b)); }
static void snd_side(u32 b, s32 d) { CV(0x800B5F88u, "ii", "audio_doppler", 2, A(b), A((u32)d)); }

/* ---- objects ---------------------------------------------------------------- */
static void ident(u32 r) { CI(0x80007C68u, "iii", "memcpy", 3, A(r + 0xC), A(0x8011418Cu), A(0x24)); }
static void texture(u32 r, u32 name)
{
    PP_FRAME_ROM(fp, 0x28);
    pp_st_u32(fp + 0x10, 1);
    u32 t = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(name), A(fp + 0x20), A(0), A(lang()), A(1));
    CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)(s16)pp_ld_s32(r + 4)), A(t), A(0xFFFFFFFFu));
}
static void obj_new(int i, u32 model)
{
    u32 r = REC(i);
    pp_st_u32(r + 0, model);
    pp_st_f32(r + 8, 0.0f);
    ident(r);
    u32 s = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x801164E8u + model * 4u)), A(0), A(lang()), A(1));
    u32 fl = model <= M_S2 ? 0x42000u : 0u;
    s32 h = (s32)CI(0x8008E26Cu, "iiii", "func_8008E26C", 4, A(s), A(r + 0xC), A(0xFFFFFFFFu), A(fl));
    pp_st_s32(r + 4, h);
    pp_st_u32(0x8012E700u + (u32)(s32)(s16)h * 68u + 60u, 0xFFFFFFFFu);
    pp_st_u32(r + 0x3C, 0xFFFFFFFFu);
}
static void obj_show(int i, int on)
{
    s32 h = pp_ld_s32(REC(i) + 4);
    if (h == -1) return;
    if (on) CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A((u32)h), A(0), A(0xF));
    else CV(0x8008AE8Cu, "iii", "model_data_load", 3, A((u32)h), A(0), A(0xF));
}
static void obj_alpha(int i, u32 a)
{
    u32 r = REC(i);
    s32 h = pp_ld_s32(r + 4);
    pp_st_u8(r + 0x3C + 3, (u8)a);
    if (h != -1) pp_copy(0x8012E700u + (u32)(s32)(s16)h * 68u + 60u, r + 0x3C, 4);
}
static void obj_pos(int i, f32 x, f32 y, f32 z)
{
    u32 r = REC(i);
    pp_st_f32(r + 0x30, x); pp_st_f32(r + 0x34, y); pp_st_f32(r + 0x38, z);
}
/* identity, then the X tilt (0x800B5898) and Z turn (0x800B5940) in the order the game uses
 * for that object (turn_first: the OPTIONS cursor; else the MAIN MENU A arrow), then scale (0x8008B32C) */
static void obj_orient2(int i, f32 tilt, f32 turn, f32 scale, int turn_first)
{
    u32 r = REC(i), m = r + 0xC;
    ident(r);
    if (turn_first && turn != 0.0f) CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(turn), A(m));
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(tilt), A(m));
    if (!turn_first && turn != 0.0f) CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(turn), A(m));
    if (scale != 1.0f) CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(m), A(m), pp_af(scale));
}
static void obj_orient(int i, f32 tilt, f32 turn, f32 scale) { obj_orient2(i, tilt, turn, scale, 0); }
static void obj_free_all(void)
{
    for (int i = 0; i < NREC; i++) {
        u32 r = REC(i);
        s32 h = pp_ld_s32(r + 4);
        if (h != -1) CV(0x80090088u, "iii", "entity_spawn_callback", 3, A((u32)(s32)(s16)h), A(0), A(0));
        pp_st_s32(r + 4, -1);
    }
}

/* ---- demo data (made-up handles, no real names) ------------------------------ */
typedef struct { const char *name; int mode, track, players, ping, status, region; } Room;   /* status 0 open 1 full 2 racing 3 private */
enum { MD_RACE, MD_CIRCUIT, MD_BATTLE, MD_STUNT };
static const char *const k_mode[] = { "RACE", "CIRCUIT", "BATTLE", "STUNT" };
static const char *const k_region[] = { "US EAST", "US WEST", "EUROPE", "ASIA" };
static const Room k_rooms[] = {
    { "SKYLINE CLUB",  MD_RACE,    2,  9, 32, 0, 0 }, { "TURBO TINAS",  MD_CIRCUIT, 1, 16, 48, 1, 0 },
    { "NIGHT RUN",     MD_RACE,    4, 12, 41, 2, 1 }, { "BATTLE BOX",   MD_BATTLE,  0,  6, 55, 0, 0 },
    { "STUNT JAM",     MD_STUNT,   1,  3, 87, 0, 2 }, { "ROOKIES ONLY", MD_RACE,    0,  2, 29, 0, 0 },
    { "MIDNIGHT 2049", MD_RACE,    5, 14, 63, 2, 1 }, { "DRIFT KINGS",  MD_CIRCUIT, 2,  7, 120, 0, 3 },
    { "FOG RACERS",    MD_RACE,    3,  5, 38, 0, 0 }, { "WINGS UP",     MD_STUNT,   0,  8, 95, 0, 2 },
    { "OVERDRIVE",     MD_RACE,    1, 16, 44, 1, 1 }, { "LAST LAP",     MD_BATTLE,  3, 10, 140, 2, 3 },
    { "FRIENDS ONLY",  MD_RACE,    0,  4, 35, 3, 0 },   /* private: not listed, joined by its code */
};
#define ROOM_PRIVATE 12
#define NROOMS ((int)(sizeof k_rooms / sizeof k_rooms[0]))
static const char *const k_handles[] = { "SKYLINE", "RACER", "TURBO TINA", "NITRO NED", "ZIPPY", "APEX",
    "VORTEX", "BLAZE", "ROSA", "DUSTY", "QUICKSAND", "MAVERICK", "PIXEL", "JETSTREAM", "COMET", "GRIDLOCK" };
static const char *const k_names[] = { "RACER", "SKYLINE", "TURBO TINA", "NITRO NED", "APEX" };   /* NAME choices */
static const char *const k_roomnames[] = { "RACER ROOM", "FRIDAY NIGHT", "SPEED DEMONS", "OPEN TRACK" };

/* ---- screen state ---------------------------------------------------------- */
enum { SC_ONLINE, SC_CREATE, SC_BROWSE, SC_LOBBY, SC_RESULTS };
static int g_sc = SC_ONLINE, g_built = -1, g_snap, g_elem, g_lobby_from;
static int g_sel[5];                       /* selected row per screen */
static int g_name;                         /* NAME choice */
/* create-room settings */
static int g_rname, g_priv, g_maxp = 16, g_mode, g_track = 2, g_laps = 3, g_aifill = 1, g_ailevel, g_catchup = 1;
/* browse */
static int g_bsel, g_btop, g_fmode = -1, g_fregion = -1, g_bfocus, g_bfsel;
/* lobby */
static int g_room = -1, g_ready, g_car = 2;
static f32 g_count;                        /* seconds since READY (demo start countdown); g_room -1: the room the player created */

typedef struct { int kind; char label[24]; char value[24]; } Row;   /* kind 0 action, 1 label + value */
static Row g_rows[MAXROWS];
static int g_nrows, g_rowon[MAXROWS], g_hrow;   /* g_hrow: 1 = compact rows of small pills under a table (lobby / results) */
static const char *g_title = "ONLINE";
static char g_titlebuf[32];

static const char *track_name(int mode, int t, char *buf, size_t n)
{
    if (mode == MD_CIRCUIT) { u32 s = gstr(304u + (u32)(t & 3)); gcopy(buf, n, s); return buf; }   /* BEGINNER .. EXTREME */
    if (mode == MD_BATTLE) snprintf(buf, n, "ARENA %d", t + 1);
    else if (mode == MD_STUNT) snprintf(buf, n, "STUNT %d", t + 1);
    else snprintf(buf, n, "TRACK %d", t + 1);
    return buf;
}
static int track_count(int mode) { return mode == MD_RACE ? 6 : mode == MD_CIRCUIT ? 4 : mode == MD_BATTLE ? 8 : 4; }
static int room_mode(void) { return g_room < 0 ? g_mode : k_rooms[g_room].mode; }
static int room_track(void) { return g_room < 0 ? g_track : k_rooms[g_room].track; }
static const char *room_name(void) { return g_room < 0 ? k_roomnames[g_rname] : k_rooms[g_room].name; }
static int room_aifill(void) { int m = room_mode(); return (m == MD_RACE || m == MD_CIRCUIT) && (g_room < 0 ? g_aifill : 1); }
static int room_max(void) { return g_room < 0 ? g_maxp : 16; }
static int room_humans(void) { return g_room < 0 ? 1 : (k_rooms[g_room].players > 9 ? 9 : k_rooms[g_room].players); }

/* rows of the current screen (values recomputed every frame) */
static void add_row(int kind, const char *label, const char *value, int on)
{
    if (g_nrows >= MAXROWS) return;
    Row *r = &g_rows[g_nrows];
    r->kind = kind;
    snprintf(r->label, sizeof r->label, "%s", label);
    snprintf(r->value, sizeof r->value, "%s", value ? value : "");
    g_rowon[g_nrows] = on;
    g_nrows++;
}
static void gval(char *b, size_t n, u32 i) { gcopy(b, n, gstr(i)); }
enum { CR_NAME, CR_VIS, CR_MAX, CR_MODE, CR_TRACK, CR_LAPS, CR_AIFILL, CR_AILEVEL, CR_CATCHUP, CR_CREATE };
static void build_rows(void)
{
    char v[32], t[32];
    g_nrows = 0; g_hrow = 0;
    switch (g_sc) {
    case SC_ONLINE:
        g_title = "ONLINE";
        add_row(0, "BROWSE ROOMS", 0, 1);
        add_row(0, "CREATE ROOM", 0, 1);
        add_row(0, "JOIN BY CODE", 0, 1);
        add_row(0, "QUICK MATCH", 0, 1);
        add_row(1, "NAME", k_names[g_name], 1);
        break;
    case SC_CREATE: {
        int race = g_mode == MD_RACE || g_mode == MD_CIRCUIT;
        g_title = "CREATE ROOM";
        add_row(1, "ROOM NAME", k_roomnames[g_rname], 1);
        add_row(1, "VISIBILITY", g_priv ? "PRIVATE" : "PUBLIC", 1);
        snprintf(v, sizeof v, "%d", g_maxp); add_row(1, "MAX PLAYERS", v, 1);
        add_row(1, "MODE", k_mode[g_mode], 1);
        gval(t, sizeof t, 13); add_row(1, t, track_name(g_mode, g_track, v, sizeof v), 1);          /* TRACK */
        snprintf(v, sizeof v, "%d", g_laps); gval(t, sizeof t, 15); add_row(1, t, v, g_mode == MD_RACE);   /* LAPS */
        gval(v, sizeof v, g_aifill ? 148 : 147); add_row(1, "AI FILL", v, race);                   /* ON / OFF */
        gval(v, sizeof v, 371u + (u32)g_ailevel); add_row(1, "AI LEVEL", v, race && g_aifill);     /* NORMAL .. EXTREME */
        gval(v, sizeof v, g_catchup ? 148 : 147); add_row(1, "CATCH UP", v, 1);
        add_row(0, "CREATE ROOM", 0, 1);
        break; }
    case SC_BROWSE:
        g_title = "BROWSE ROOMS";
        break;
    case SC_LOBBY:
        snprintf(g_titlebuf, sizeof g_titlebuf, "%s", room_name());
        g_title = g_titlebuf;
        g_hrow = 1;
        add_row(0, g_ready ? "NOT READY" : "READY", 0, 1);
        add_row(0, "CHANGE CAR", 0, 1);
        add_row(0, "LEAVE ROOM", 0, 1);
        break;
    case SC_RESULTS:
        g_title = "RACE RESULTS";
        gval(g_titlebuf, sizeof g_titlebuf, 301); g_title = g_titlebuf;                            /* RACE RESULTS */
        g_hrow = 1;
        gval(t, sizeof t, 300); add_row(0, t, 0, 1);                                               /* NEXT RACE */
        add_row(0, "CHANGE CAR", 0, 1);
        add_row(0, "LEAVE ROOM", 0, 1);
        break;
    }
    if (g_sel[g_sc] >= g_nrows) g_sel[g_sc] = 0;
}

/* ---- screen build / tear-down ---------------------------------------------- */
static void screen_free(void)
{
    if (g_elem) { CV(0x800B358Cu, "i", "sound_stop", 1, A((u32)g_elem)); g_elem = 0; }
    CV(0x800B557Cu, "", "ambient_sounds_clear", 0);
    obj_free_all();
    g_built = -1;
}
static void screen_build(void)
{
    build_rows();
    CV(0x800B8374u, "", "particle_lifetime_set", 0);
    /* title pill (OPTIONS record 31: S2, BUTTON_TITLE, (0, 115, 200)) */
    obj_new(R_TITLE, M_S2); obj_orient(R_TITLE, -HALF_PI, 0, 1.0f); obj_pos(R_TITLE, 0.0f, 115.0f, 200.0f);
    texture(REC(R_TITLE), S_BUTTON_TITLE);
    /* B badge + arrow (OPTIONS records 29 / 30), A badge + arrow mirrored (MAIN MENU records 12 / 13) */
    obj_new(R_BBADGE, M_AB); obj_orient(R_BBADGE, -HALF_PI, 0, 0.5f); obj_pos(R_BBADGE, -75.1f, 55.2f, 100.0f);
    texture(REC(R_BBADGE), S_B1);
    obj_new(R_BARROW, M_ARROW); obj_orient(R_BARROW, -HALF_PI, 0, 1.0f); obj_pos(R_BARROW, -87.1f, 55.2f, 100.0f);
    obj_new(R_ABADGE, M_AB); obj_orient(R_ABADGE, -HALF_PI, 0, 0.5f); obj_pos(R_ABADGE, 75.1f, 55.2f, 100.0f);
    texture(REC(R_ABADGE), g_s_a1);
    obj_new(R_AARROW, M_ARROW); obj_orient(R_AARROW, -HALF_PI, PI, 1.0f); obj_pos(R_AARROW, 87.1f, 55.2f, 100.0f);
    /* cursor (OPTIONS record 28) */
    obj_new(R_CURSOR, M_CURSOR); obj_pos(R_CURSOR, -160.0f, 75.0f, 225.0f);
    texture(REC(R_CURSOR), S_CURSOR);
    for (int i = 0; i < g_nrows; i++) {
        if (g_hrow) obj_new(R_ROW + i, M_S1);
        else if (g_rows[i].kind == 1) { obj_new(R_ROW + i, M_S3); obj_new(R_VAL + i, M_S1); }
        else obj_new(R_ROW + i, M_S3);
    }
    CV(0x800B82C8u, "", "particle_velocity_set", 0);
    /* the text layer: a UI element like the OPTIONS screen's (descriptor 0x80116D4C), callback = host */
    pp_copy(H_DESC, 0x80116D4Cu, 0x24);
    pp_st_u32(H_DESC + 0x1C, H_CB);
    g_elem = (int)CI(0x800B37E8u, "iiii", "sound_control", 4, A(0), A(0), A(H_DESC), A(1));
    CV(0x800B6138u, "i", "entity_audio_update", 1, A(0));
    pp_st_f32(H_SPD, 0.0f); pp_st_f32(H_SPD + 4, 180.0f);
    g_snap = 1;
    g_built = g_sc;
    static const char *const nm[] = { "ONLINE", "CREATE ROOM", "BROWSE ROOMS", "ROOM LOBBY", "ONLINE RESULTS" };
    fprintf(stderr, "[online] screen %s (field %u)\n", nm[g_sc], boot_os_field());
}
static void go(int sc)
{
    screen_free();
    g_sc = sc;
}

/* ---- per-frame pill update (the OPTIONS screen's 0x800DA2C0 behaviour) ----------- */
static f32 follow(u32 spd, f32 cur, f32 tgt, f32 lo, f32 hi, int *moving)
{
    f32 dt = pp_ld_f32(0x8002EB94u);
    f32 s = pp_ld_f32(spd);
    f32 want = fabsf(tgt - cur) * 60.0f / 10.0f;
    if (s < want) { s = want; if (s > hi) s = hi; if (s < lo) s = lo; }
    pp_st_f32(spd, s);
    if (cur + s * dt < tgt) { if (moving) *moving = 1; return cur + s * dt; }
    if (tgt < cur - s * dt) { if (moving) *moving = 1; return cur - s * dt; }
    return tgt;
}
static void ease_flip(int i, int lit)
{
    u32 r = REC(i);
    f32 a = pp_ld_f32(r + 8), dt = pp_ld_f32(0x8002EB94u), rate = 4.0f * PI;
    if (lit) { if (a < PI) a += rate * dt; if (a > PI || g_snap) a = PI; }
    else { if (a > 0.0f) a -= rate * dt; if (a < 0.0f || g_snap) a = 0.0f; }
    pp_st_f32(r + 8, a);
}
static void row_pill(int i, f32 x, f32 y, f32 z, f32 scale, f32 ang, u32 alpha)
{
    if (pp_ld_s32(REC(i) + 4) == -1) return;
    pp_st_f32(REC(i) + 8, ang);
    obj_orient(i, ang - HALF_PI, 0, scale);
    obj_pos(i, x, y, z);
    texture(REC(i), ang > HALF_PI ? S_BUTTON_SELECT : S_BUTTON);
    obj_alpha(i, alpha);
    obj_show(i, alpha != 0);
}
static u32 edge_alpha(f32 y)
{
    if (y > 140.0f || y < -160.0f) return 0;
    if (y > 100.0f) return (u32)pp_f2i_u8(255.0f - (y - 100.0f) * 255.0f / 40.0f);
    if (y < -120.0f) return (u32)pp_f2i_u8(255.0f - (-120.0f - y) * 255.0f / 40.0f);
    return 255;
}
static f32 g_rowy[MAXROWS], g_rowx[MAXROWS];
static u32 g_rowa[MAXROWS];
static void update_pills(void)
{
    int sel = g_sel[g_sc];
    f32 dt = pp_ld_f32(0x8002EB94u);
    /* cursor spin (OPTIONS record 28: += 2 pi dt, rotZ, rotX pi / 2, scale 0.4) */
    {
        u32 r = REC(R_CURSOR);
        f32 a = pp_ld_f32(r + 8) + 2.0f * PI * dt;
        if (a > 2.0f * PI) a -= 2.0f * PI;
        pp_st_f32(r + 8, a);
        obj_orient2(R_CURSOR, HALF_PI, a, 0.4f, 1);
    }
    if (g_hrow) {                                              /* lobby / results: compact rows under the table */
        for (int i = 0; i < g_nrows; i++) {
            ease_flip(R_ROW + i, i == sel);
            g_rowx[i] = 0.0f; g_rowy[i] = -71.0f - 32.0f * (f32)i; g_rowa[i] = 255;
            row_pill(R_ROW + i, g_rowx[i], g_rowy[i], 300.0f, 0.78f, pp_ld_f32(REC(R_ROW + i) + 8), 255);
        }
        u32 r = REC(R_CURSOR);
        f32 ty = g_rowy[sel] * 0.75f, cy = pp_ld_f32(r + 0x34);
        f32 ny = g_snap ? ty : follow(H_SPD + 4, cy, ty, 180.0f, 540.0f, 0);
        /* inside the left end of the compact pill (300 x 0.78 wide at depth 300), at the cursor's depth 225 */
        obj_pos(R_CURSOR, (g_rowx[sel] - 150.0f * 0.78f + 52.0f) * 0.75f, ny, 225.0f);
        obj_show(R_CURSOR, 1);
        return;
    }
    if (g_sc == SC_BROWSE) { obj_show(R_CURSOR, 0); return; }
    /* vertical rows: enabled rows from y = 100 down, 40 apart; more than 7 scroll as OPTIONS does */
    int nen = 0, before = 0;
    for (int i = 0; i < g_nrows; i++) if (g_rowon[i]) { if (i < sel) before++; nen++; }
    f32 top, sely;
    if (nen <= 7) { top = 100.0f; sely = 100.0f - 40.0f * (f32)before; }
    else {
        f32 sy = 75.0f - (f32)before * 165.0f / (f32)(nen - 1);
        sely = sy * 1.3325f;
        top = (f32)pp_f2i_s32(sy * 1.3325f + (f32)(before * 40));
    }
    int moving = 0;
    f32 y = top;
    for (int i = 0; i < g_nrows; i++) {
        int lab = R_ROW + i, val = R_VAL + i;
        ease_flip(lab, i == sel);
        if (!g_rowon[i]) { obj_show(lab, 0); obj_show(val, 0); g_rowa[i] = 0; continue; }
        f32 cy = pp_ld_f32(REC(lab) + 0x34);
        f32 ny = g_snap ? y : follow(H_SPD, cy, y, 0.0f, 540.0f, &moving);
        u32 al = edge_alpha(ny);
        f32 ang = pp_ld_f32(REC(lab) + 8);
        if (g_rows[i].kind == 1) {
            row_pill(lab, -90.0f, ny, 300.0f, 1.0f, ang, al);
            pp_st_f32(REC(val) + 8, ang);
            row_pill(val, 150.0f, ny * 31.0f / 30.0f, 310.0f, 1.0f, ang, al);
            g_rowx[i] = -90.0f;
        } else {
            row_pill(lab, 0.0f, ny, 300.0f, 1.0f, ang, al);
            g_rowx[i] = 0.0f;
        }
        g_rowy[i] = ny; g_rowa[i] = al;
        y -= 40.0f;
    }
    if (!moving) pp_st_f32(H_SPD, 0.0f);
    /* cursor follows the selected row, at depth 225 (y scaled 225 / 300), left of the pill */
    {
        u32 r = REC(R_CURSOR);
        /* inside the left end of the selected pill, as on OPTIONS (pill 300 wide at depth 300 -> depth 225 is x 0.75;
         * OPTIONS: label pill at x -90 -> -160). Centred single pills (x 0) put it at -99, not OPTIONS' -160. */
        f32 cx = (g_rowx[sel] - 150.0f + 18.0f) * 0.75f - (g_rows[sel].kind == 1 ? 1.0f : 0.0f);
        f32 ty = sely * 0.75f, cy = pp_ld_f32(r + 0x34);
        f32 ny = g_snap ? ty : follow(H_SPD + 4, cy, ty, 180.0f, 540.0f, 0);
        obj_pos(R_CURSOR, cx, ny, 225.0f);
        obj_show(R_CURSOR, 1);
    }
}
static void update_fixed(void)
{
    obj_show(R_TITLE, 1); obj_show(R_BBADGE, 1); obj_show(R_BARROW, 1);
    obj_show(R_ABADGE, 1); obj_show(R_AARROW, 1);
}

/* ---- input ------------------------------------------------------------------ */
#define B_START 0x1u
#define B_A     0x2u
#define B_B     0x4u
#define B_Z     0x80u
#define B_L     0x100u
#define B_R     0x200u
#define B_UP    0x400u
#define B_DOWN  0x800u
#define B_LEFT  0x1000u
#define B_RIGHT 0x2000u
static void step_sel(int dir)
{
    int n = g_nrows, s = g_sel[g_sc];
    for (int k = 0; k < n; k++) {
        s = (s + dir + n) % n;
        if (g_rowon[s]) break;
    }
    g_sel[g_sc] = s;
}
static int wrap(int v, int d, int lo, int hi) { v += d; if (v > hi) v = lo; if (v < lo) v = hi; return v; }
static void create_change(int row, int d)
{
    switch (row) {
    case CR_NAME: g_rname = wrap(g_rname, d, 0, 3); break;
    case CR_VIS: g_priv ^= 1; break;
    case CR_MAX: g_maxp = wrap(g_maxp, d, 2, 16); break;
    case CR_MODE: g_mode = wrap(g_mode, d, 0, 3); if (g_track >= track_count(g_mode)) g_track = 0; break;
    case CR_TRACK: g_track = wrap(g_track, d, 0, track_count(g_mode) - 1); break;
    case CR_LAPS: g_laps = wrap(g_laps, d, 1, 8); break;
    case CR_AIFILL: g_aifill ^= 1; break;
    case CR_AILEVEL: g_ailevel = wrap(g_ailevel, d, 0, 2); break;
    case CR_CATCHUP: g_catchup ^= 1; break;
    }
}
static int room_visible(int i)
{
    return k_rooms[i].status != 3 && (g_fmode < 0 || k_rooms[i].mode == g_fmode) && (g_fregion < 0 || k_rooms[i].region == g_fregion);
}
static int browse_list(int *out)
{
    int n = 0;
    for (int i = 0; i < NROOMS; i++) if (room_visible(i)) out[n++] = i;
    return n;
}
static void enter_lobby(int room, int from)
{
    g_room = room; g_ready = 0; g_count = 0; g_lobby_from = from; g_sel[SC_LOBBY] = 0;
    go(SC_LOBBY);
}

static void input(void)
{
    u32 b = pp_ld_u32(0x8015694Cu), rp = pp_ld_u32(0x80149784u) | (b & (B_UP | B_DOWN | B_LEFT | B_RIGHT));
    int sel = g_sel[g_sc];
    if (g_sc == SC_BROWSE) {
        int list[NROOMS], n = browse_list(list);
        if (b & B_B) { snd_ok(b); if (g_bfocus) g_bfocus = 0; else go(SC_ONLINE); return; }
        if (b & B_R) { snd_move(b); g_bfocus ^= 1; return; }
        if (b & B_L) { snd_ok(b); enter_lobby(ROOM_PRIVATE, SC_BROWSE); return; }      /* JOIN BY CODE (demo private room) */
        if (b & B_Z) { snd_ok(b); g_bsel = 0; g_btop = 0; return; }                    /* REFRESH (demo) */
        if (g_bfocus) {
            if (rp & (B_UP | B_DOWN)) { snd_move(rp); g_bfsel ^= 1; }
            else if (rp & (B_LEFT | B_RIGHT)) {
                int d = (rp & B_LEFT) ? -1 : 1;
                snd_side(rp, d);
                if (g_bfsel == 0) g_fmode = wrap(g_fmode, d, -1, 3); else g_fregion = wrap(g_fregion, d, -1, 3);
                g_bsel = 0; g_btop = 0;
            } else if (b & (B_A | B_START)) { snd_ok(b); g_bfocus = 0; }
            return;
        }
        if (n == 0) return;
        if (b & (B_A | B_START)) { snd_ok(b); enter_lobby(list[g_bsel], SC_BROWSE); return; }
        if (rp & B_UP) { snd_move(rp); g_bsel = (g_bsel + n - 1) % n; }
        else if (rp & B_DOWN) { snd_move(rp); g_bsel = (g_bsel + 1) % n; }
        if (g_bsel < g_btop) g_btop = g_bsel;
        if (g_bsel >= g_btop + 8) g_btop = g_bsel - 7;
        return;
    }
    if (b & B_B) {
        snd_ok(b);
        if (g_sc == SC_ONLINE) { screen_free(); g_sc = SC_ONLINE; CV(0x800B5570u, "i", "state_request", 1, A(0x10)); }
        else if (g_sc == SC_LOBBY) go(g_lobby_from);
        else if (g_sc == SC_RESULTS) { g_ready = 0; go(SC_LOBBY); }
        else go(SC_ONLINE);
        return;
    }
    int dirn = (rp & B_UP) ? -1 : (rp & B_DOWN) ? 1 : 0;
    if (dirn) { snd_move(rp); step_sel(dirn); return; }
    if (!g_hrow && (rp & (B_LEFT | B_RIGHT)) && g_rows[sel].kind == 1) {
        int d = (rp & B_LEFT) ? -1 : 1;
        snd_side(rp, d);
        if (g_sc == SC_CREATE) create_change(sel, d);
        else if (g_sc == SC_ONLINE) g_name = wrap(g_name, d, 0, 4);
        build_rows();
        return;
    }
    if (!(b & (B_A | B_START))) return;
    snd_ok(b);
    switch (g_sc) {
    case SC_ONLINE:
        if (sel == 0) { g_bsel = g_btop = 0; go(SC_BROWSE); }
        else if (sel == 1) go(SC_CREATE);
        else if (sel == 2) enter_lobby(ROOM_PRIVATE, SC_ONLINE); /* JOIN BY CODE: demo private room */
        else if (sel == 3) enter_lobby(0, SC_ONLINE);            /* QUICK MATCH: the first open room */
        else if (sel == 4) g_name = wrap(g_name, 1, 0, 4);
        break;
    case SC_CREATE:
        if (sel == CR_CREATE) enter_lobby(-1, SC_CREATE);
        else { create_change(sel, 1); build_rows(); }
        break;
    case SC_LOBBY:
        if (sel == 0) { g_ready ^= 1; g_count = 0; build_rows(); }
        else if (sel == 1) g_car = wrap(g_car, 1, 0, 11);
        else if (sel == 2) go(g_lobby_from == SC_CREATE ? SC_ONLINE : g_lobby_from);
        break;
    case SC_RESULTS:
        if (sel == 0) { g_ready = 0; go(SC_LOBBY); }
        else if (sel == 1) g_car = wrap(g_car, 1, 0, 11);
        else if (sel == 2) go(SC_ONLINE);
        break;
    }
}

/* the online screens' per-frame handler (state 0x10000000) */
static void online_frame(void)
{
    if (pp_ld_u32(0x801174BCu) != 1) pp_st_u32(0x801174BCu, 1);
    if (g_built != g_sc) screen_build();
    input();
    if (g_built != g_sc) {                     /* left the online screens, or changed screen */
        if (pp_ld_u32(0x801174B8u) != 0x10000000u) return;
        screen_build();
    }
    build_rows();
    if (g_sc == SC_LOBBY && g_ready && (g_count += pp_ld_f32(0x8002EB94u)) >= 3.0f) { g_ready = 0; g_count = 0; g_sel[SC_RESULTS] = 0; go(SC_RESULTS); screen_build(); }
    update_fixed();
    update_pills();
    g_snap = 0;
}

/* ---- text layer (UI element draw callback) --------------------------------- */
static void draw_title(void)
{
    s32 x, y;
    depth(32320.0f);
    proj(REC(R_TITLE) + 0x30, &x, &y);
    font(13);
    colour(1);
    text_c(x, y, hstr(g_title));
}
static void draw_rows(void)
{
    font(11);
    for (int i = 0; i < g_nrows; i++) {
        u32 r = REC(R_ROW + i);
        f32 ang = pp_ld_f32(r + 8);
        if (!g_rowon[i] || g_rowa[i] == 0) continue;
        if (ang > 0.698f && ang < 2.444f) continue;            /* mid-flip: no text (0x8010A8D0) */
        fade((f32)g_rowa[i]);
        depth(32384.0f);
        pp_st_u32(0x80118E28u, pp_ld_u32(0x801146BCu));
        pp_st_u32(0x80118E2Cu, pp_ld_u32(0x801146C0u));
        colour(ang < HALF_PI ? 1 : 0x16);
        s32 x, y;
        proj(r + 0x30, &x, &y);
        if (g_hrow || g_rows[i].kind == 0) text_c(x, y, hstr(g_rows[i].label));
        else {
            text_at(x - 55, y, hstr(g_rows[i].label));
            text_at(x + 90, y, hstr(g_rows[i].value));
        }
    }
    fade(-1.0f);
}
/* a centred line: font 11, or the small font 12 (line_s) */
static void line_f(u32 f, s32 y, const char *s, u32 col)
{
    font(f);
    colour(col);
    text_c(160, y, hstr(s));
}
static void line_s(s32 y, const char *s, u32 col) { line_f(12, y, s, col); }
static void line_c(s32 y, const char *s, u32 col)
{
    font(11);
    colour(col);
    text_c(160, y, hstr(s));
}
static void draw_browse(void)
{
    int list[NROOMS], n = browse_list(list);
    char b[48], t[24];
    /* filters */
    const s32 fy = 44;
    for (int k = 0; k < 2; k++) {
        int lit = g_bfocus && g_bfsel == k;
        s32 x = k == 0 ? 20 : 164;
        cell(x, fy, 136, 14, lit ? 0x80 : 0, lit ? 0x80 : 0, lit ? 0 : 0x80, 0xC0);
    }
    depth(0.0f);
    font(11);
    for (int k = 0; k < 2; k++) {
        int lit = g_bfocus && g_bfsel == k;
        s32 x = k == 0 ? 20 : 164;
        colour(lit ? 0x16 : 1);
        text_at(x + 6, fy + 7, hstr(k == 0 ? "MODE" : "REGION"));
        const char *v = k == 0 ? (g_fmode < 0 ? "ALL" : k_mode[g_fmode]) : (g_fregion < 0 ? "ALL" : k_region[g_fregion]);
        text_r(x + 130, fy + 7, hstr(v));
    }
    /* table: header + 8 rows (results-screen cells: 14 high, colour 0,0,0,C0; selection tinted) */
    static const s32 cx[] = { 6, 85, 130, 201, 244, 273 }, cw[] = { 78, 44, 70, 42, 28, 41 };
    const s32 ty = 64, rh = 14;
    for (int r = 0; r <= 8; r++) {
        int idx = g_btop + r - 1;
        if (r > 0 && idx >= n) break;
        int lit = r > 0 && idx == g_bsel && !g_bfocus;
        for (int c = 0; c < 6; c++)
            cell(cx[c], ty + r * rh, cw[c], rh - 1, 0, lit ? 0x40 : 0, lit ? 0x80 : (r == 0 ? 0x60 : 0), 0xC0);
    }
    depth(0.0f);
    font(12);
    static const char *const hdr[] = { "ROOM", "MODE", "TRACK", "PLAYERS", "PING", "STATUS" };
    colour(C_YELLOW);
    for (int c = 0; c < 6; c++)
        if (c == 4) text_r(cx[c] + cw[c] - 3, ty + 6, hstr(hdr[c])); else text_at(cx[c] + 3, ty + 6, hstr(hdr[c]));
    for (int r = 1; r <= 8; r++) {
        int idx = g_btop + r - 1;
        if (idx >= n) break;
        const Room *rm = &k_rooms[list[idx]];
        int lit = idx == g_bsel && !g_bfocus;
        s32 y = ty + r * rh + 6;
        colour(lit ? 0x16 : 1);
        text_at(cx[0] + 3, y, hstr(rm->name));
        text_at(cx[1] + 3, y, hstr(k_mode[rm->mode]));
        text_at(cx[2] + 3, y, hstr(track_name(rm->mode, rm->track, t, sizeof t)));
        snprintf(b, sizeof b, "%d/16", rm->players); text_at(cx[3] + 3, y, hstr(b));
        snprintf(b, sizeof b, "%d", rm->ping); text_r(cx[4] + cw[4] - 3, y, hstr(b));
        colour(lit ? C_LIT : rm->status == 0 ? C_GREEN : rm->status == 1 ? C_RED : C_YELLOW);
        text_at(cx[5] + 3, y, hstr(rm->status == 0 ? "OPEN" : rm->status == 1 ? "FULL" : "RACING"));
    }
    if (n == 0) line_s(ty + 30, "NO ROOMS FOUND", 3);
    snprintf(b, sizeof b, "%d ROOMS  -  %s", n, k_region[0]);
    line_s(ty + 9 * rh + 6, b, 3);
    line_s(208, "A JOIN   B BACK   Z REFRESH   R FILTERS   L JOIN BY CODE", 1);
}
static void draw_lobby(void)
{
    char b[64], t[24], v[16];
    int mode = room_mode(), ai = room_aifill(), humans = room_humans(), maxp = room_max();
    /* info line */
    {
        char lp[16] = "";
        if (mode == MD_RACE) snprintf(lp, sizeof lp, " - %d LAPS", g_room < 0 ? g_laps : 3);
        snprintf(b, sizeof b, "%s - %s%s - AI FILL %s - %s", k_mode[mode], track_name(mode, room_track(), t, sizeof t), lp,
                 ai ? "ON" : "OFF", (g_room < 0 && g_priv) || g_room == ROOM_PRIVATE ? "PRIVATE - CODE K7Q2" : "PUBLIC");
        depth(0.0f);
        line_s(40, b, 1);
    }
    /* 16 seats, two columns of 8 (results-screen cells) */
    const s32 ty = 47, rh = 10;
    for (int s = 0; s < 16; s++) {
        int col = s / 8, row = s % 8;
        s32 x = col == 0 ? 6 : 162;
        int you = (g_room < 0) ? s == 0 : s == 1;
        int used = s < humans, open = s < maxp;
        cell(x, ty + row * rh, 152, rh - 1, 0, you ? 0x40 : 0, used ? 0x80 : 0x30, open ? 0xC0 : 0x60);
    }
    depth(0.0f);
    font(12);
    for (int s = 0; s < 16; s++) {
        int col = s / 8, row = s % 8;
        s32 x = col == 0 ? 6 : 162, y = ty + row * rh + 5;
        int you = (g_room < 0) ? s == 0 : s == 1;
        int used = s < humans, open = s < maxp;
        snprintf(v, sizeof v, "%d", s + 1);
        colour(3); text_r(x + 13, y, hstr(v));
        if (!open) { text_at(x + 18, y, hstr("CLOSED")); continue; }
        if (used) {
            const char *h = you ? k_names[g_name] : k_handles[s == 1 ? 1 : s];
            colour(you ? C_YELLOW : C_WHITE);
            text_at(x + 18, y, hstr(h));
            snprintf(v, sizeof v, "CAR %d", you ? g_car + 1 : (s * 5 + 3) % 12 + 1);
            colour(1); text_at(x + 78, y, hstr(v));
            if (s == 0) { colour(C_YELLOW); text_r(x + 149, y, hstr("HOST")); continue; }
            int rd = you ? g_ready : (s % 3 != 2);
            colour(rd ? C_GREEN : C_GREY); text_r(x + 149, y, hstr(rd ? "READY" : "WAIT"));
        } else if (ai) {
            colour(3); text_at(x + 18, y, hstr("AI DRIVER"));
            snprintf(v, sizeof v, "CAR %d", (s * 7) % 12 + 1); text_at(x + 78, y, hstr(v));
        } else {
            colour(3); text_at(x + 18, y, hstr("OPEN"));
        }
    }
    if (g_ready) {
        snprintf(b, sizeof b, "ALL READY - STARTING IN %d", 3 - (int)g_count);
        line_s(133, b, C_GREEN);
    } else {
        snprintf(b, sizeof b, "%d OF %d PLAYERS - PRESS READY WHEN YOU ARE SET", humans, maxp);
        line_s(133, b, 3);
    }
}
static void draw_results(void)
{
    char b[48], t[24];
    static const int order[16] = { 2, 0, 1, 5, 3, 7, 4, 6, 8, 9, 10, 11, 12, 13, 14, 15 };
    const s32 ty = 40, rh = 10;
    u32 place = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x58), time = pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x340);
    for (int c = 0; c < 2; c++) {
        s32 x = c == 0 ? 6 : 162;
        cell(x, ty, 152, rh - 1, 0, 0, 0x60, 0xC0);
        for (int r = 0; r < 8; r++) {
            int p = c * 8 + r, who = order[p];
            int you = who == 1;
            cell(x, ty + (r + 1) * rh, 152, rh - 1, 0, you ? 0x40 : 0, who < 9 ? 0x80 : 0x30, 0xC0);
        }
    }
    depth(0.0f);
    font(12);
    for (int c = 0; c < 2; c++) {
        s32 x = c == 0 ? 6 : 162;
        colour(C_YELLOW);
        text_at(x + 4, ty + 5, place);
        text_at(x + 40, ty + 5, hstr("DRIVER"));
        text_r(x + 149, ty + 5, time);
        for (int r = 0; r < 8; r++) {
            int p = c * 8 + r, who = order[p];
            s32 y = ty + (r + 1) * rh + 5;
            int you = who == 1;
            /* 1ST .. 6TH are the game's strings (350..355) */
            if (p < 6) gcopy(t, sizeof t, gstr(350u + (u32)p)); else snprintf(t, sizeof t, "%dTH", p + 1);
            colour(you ? C_YELLOW : C_WHITE); text_at(x + 6, y, hstr(t));
            if (who < 9) snprintf(t, sizeof t, "%s", you ? k_names[g_name] : k_handles[who]);
            else snprintf(t, sizeof t, "AI DRIVER");
            colour(you ? C_YELLOW : who < 9 ? C_WHITE : C_GREY); text_at(x + 40, y, hstr(t));
            f32 tm = 151.372f + (f32)p * 1.917f + (f32)(p * p) * 0.113f;
            int m = (int)(tm / 60.0f), sec = (int)tm % 60, ms = (int)(tm * 1000.0f) % 1000;
            snprintf(b, sizeof b, "%d:%02d.%03d", m, sec, ms);
            text_r(x + 149, y, hstr(b));
        }
    }
    snprintf(b, sizeof b, "%s - %s - YOU FINISHED 3RD", k_mode[room_mode()], track_name(room_mode(), room_track(), t, sizeof t));
    line_s(ty + 9 * rh + 3, b, 3);
}
static void draw_hint(void)
{
    char b[64];
    snprintf(b, sizeof b, "%s - %s - CONNECTED", k_names[g_name], k_region[0]);
    depth(0.0f);
    line_c(208, b, 3);
}
static s32 online_draw(u32 elem)
{
    (void)elem;
    g_pool = H_STR;
    depth(0.0f);
    pp_st_u32(0x80118E24u, 1);
    pp_st_u32(0x80118E20u, 0);
    draw_title();
    if (g_sc == SC_BROWSE) draw_browse();
    else if (g_sc == SC_LOBBY) draw_lobby();
    else if (g_sc == SC_RESULTS) draw_results();
    draw_rows();
    if (g_sc == SC_ONLINE) draw_hint();
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
    fade(-1.0f);
    shadow_default();
    depth(-1.0f);
    return 1;
}

/* ---- dispatcher with the one extra branch ------------------------------------ */
static const PPPortInfo *g_disp;
static void main_menu_row5(void)
{
    /* row 5 enabled (as if the image's table byte were 1) and labelled ONLINE */
    pp_st_u8(0x803B65E4u + 5u, 1);
    u32 def = pp_ld_u32(0x8017A4ECu), tab = pp_ld_u32(0x8017A4F0u);
    pp_st_u32(tab + (u32)pp_ld_u16(def + 0x28) * 4u + 5u * 4u, g_s_online);
}
static int g_init;
static void host_init(void)                 /* the host page, once the machine is powered on */
{
    u32 at = H_FIX;
    g_s_a1 = hfix(&at, "A1");
    g_s_online = hfix(&at, "ONLINE");
    for (int i = 0; i < NREC; i++) pp_st_s32(REC(i) + 4, -1);
    g_init = 1;
}
static PPRet t_dispatch(const PPArg *a)
{
    if (!g_init) host_init();
    u32 s = pp_ld_u32(0x801174B4u);
    if (s & 0x10000000u) {                     /* the online screens (NEW) */
        PP_FRAME_ROM(fp, 0x18); (void)fp;
        online_frame();
        CV(0x800FC9F8u, "", "func_800FC9F8", 0);
        CV(0x800C813Cu, "ii", "func_800C813C", 2, A(0), A(0));
        PPRet r; memset(&r, 0, sizeof r); return r;
    }
    int menu = s == 0x10u && boot_res_overlay == 1;
    if (menu) main_menu_row5();
    PPRet r = g_disp->fn(a);
    /* A on row 5: the ROM's case 0x803909B8 is empty, the menu tore itself down
     * (0x803B65DC = 0) and stays in state 0x10: go to the online screens */
    if (menu && pp_ld_u8(0x803B65DCu) == 0 && pp_ld_u32(0x803B6A68u) == 5u &&
        pp_ld_u32(0x801174B4u) == 0x10u && pp_ld_u32(0x801174B8u) == 0x10u) {
        g_sc = SC_ONLINE; g_built = -1; g_sel[SC_ONLINE] = 0;
        CV(0x800B5570u, "i", "state_request", 1, A(0x10000000u));
    }
    return r;
}
static PPRet t_draw(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = (u32)online_draw(a[0].v.i); return r; }
static const PPPortInfo on_dispatch = { "online_dispatch", 0x800FD238u, "", 'v', 32, t_dispatch, 'h' };
static const PPPortInfo on_draw = { "online_draw", H_CB, "i", 'i', 32, t_draw, 'h' };

void boot_online_install(void)
{
    if (!boot_online_on) return;
    g_disp = pp_lookup_generated(0x800FD238u);
    if (!g_disp) gc_fatal("online: no dispatcher 0x800FD238 in the registry");
    pp_hand_add(&on_dispatch);
    pp_hand_add(&on_draw);
    fprintf(stderr, "[boot] online screens on (NEW, not original behaviour): MAIN MENU row 5 ONLINE, state 0x10000000\n");
}
