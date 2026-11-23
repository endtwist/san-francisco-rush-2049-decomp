/*
 * boot_online — the ONLINE screens (added behaviour, not in the original game).
 *
 * Opt-in: nothing here runs unless the online option is on (boot_online_set(1) before
 * boot_run, the app's "Online" setting or the runner's --online); with it off
 * boot_online_install does nothing and the game is exactly the ROM's. The screens are
 * front-end screens built from the game's own menu machinery, the way the OPTIONS screen
 * (state 0x200, main image) builds itself: pill objects from the game's models (BUTTON_S3G1,
 * BUTTON_S1G1, BUTTON_S2G1, CURSORG1, AB_BUTTONG1, ARROW_FGG1), a UI element whose draw
 * callback is a host function drawing with the game's text routines (font 13 for the title,
 * 11 for rows, under the font mutex 0x801461D0), the results screens' cell boxes for
 * tables, the game's sounds, and the front end's edge and repeat words for input.
 * Wiring, all behind the option: MAIN MENU row 5 (WEB SITE, hidden in the ROM by the table
 * 0x803B65E4) is enabled and relabelled "ONLINE"; A on it runs the ROM's empty case
 * 0x803909B8 and the host then requests state 0x10000000 (the unused DEBUG state, which has no
 * handler); the dispatcher 0x800FD238 gets one extra branch that runs the online screens
 * for that state. Demo data only: rooms, seats and results are static tables, and there is
 * no networking yet. Host data lives in the page 0x807E0000 (unused in the front end): the
 * UI descriptor, the pill records and the per-frame string pool.
 *
 * ROM: none (C helper)
 */
#include "boot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_lock_ids.h"
#include "runtime/pp_rt.h"

void pp_view_frame_quads_free(void);
void pp_view_records_reset_all(void);
void pp_view_frame_quads_create(void);
void pp_screen_point_lists_scroll(void);
void pp_pak_note_scan(u32 a0, u32 a1);
void pp_set_next_game_state(s32 arg0);
void RemoveBlit(Blit *blit);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void scene_node_hide(s32 node, s32 mode, u32 views);
void scene_node_show(s32 node, s32 mode, u32 views);
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);
Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);
void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);
void pp_results_cell_box_draw(s32 x, s32 width, const u8 *color, s32 y, s32 height);   /* frontend/results_cell_box_draw.c */
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void pp_menu_input_sound_updown(s32 arg0);
void pp_menu_input_sound_play(s32 arg0);
void pp_menu_input_sound_leftright(s32 arg0);
void controller_and_player_input_clear(void);   /* objects/controller_and_player_input_clear.c */
void pp_text_depth_set(f32 value);
void screen_fade_set(f32 amount);
void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);
void pp_text_color_set(s32 mode);
s32 pp_text_font_set(s32 selection);
void pp_text_shadow_set(u32 first, u32 second);
void pp_text_draw(s16 x, s16 y, const u8 *object);   /* frontend/text_draw.c */
s32 pp_text_width(const u8 *str, s16 maxlen);        /* frontend/text_width.c */

int boot_online_on;
extern int (*fe_online_frame_pre)(int *menu);      /* game/input/fe_screen_dispatch.c */
extern void (*fe_online_frame_post)(int menu);
void boot_online_set(int on) { boot_online_on = on != 0; }

/* ---- host objects ---------------------------------------------------------- */
/* The draw callback of the text layer is a host function the blit walker calls by this identity (a host address no ROM function has). */
#define DRAW_CALLBACK 0x807E0F00u
#define NREC       40

/* One pill record (the layout of the OPTIONS screen's records): the model id, the scene node handle (-1: none), the flip angle,
 * the object's transform (matrix and position) and the colour word the scene node shows. */
typedef struct OnlineRec {
    s32 model;
    s32 handle;
    f32 angle;
    Xform xf;
    u32 color;
} OnlineRec;
static OnlineRec g_rec[NREC];
#define REC(i)     (&g_rec[nat_index((i), NREC, __LINE__)])
enum { R_TITLE, R_BBADGE, R_BARROW, R_ABADGE, R_AARROW, R_CURSOR, R_ROW = 8, R_VAL = 24 };
#define MAXROWS 16

/* model ids (the OPTIONS row-name table options_row_names) */
enum { M_S3 = 0, M_S1 = 1, M_S2 = 2, M_CURSOR = 3, M_AB = 4, M_ARROW = 6 };
/* the game's texture names (the options screen's own) */
static const char S_CURSOR[] = "CURSOR";
static const char S_B1[] = "B1";
static const char S_A1[] = "A1";
static const char S_BUTTON_TITLE[] = "BUTTON_TITLE";
static const char S_BUTTON_SELECT[] = "BUTTON_SELECT";
static const char S_BUTTON[] = "BUTTON";
static const char S_ONLINE_LABEL[] = "ONLINE";
static f32 g_spd[2];                      /* row follow speed, cursor follow speed (host scratch: nothing else reads them) */

static const f32 PI = 3.14159274f, HALF_PI = 1.57079637f;
static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

typedef f32 (*Mat3)[3];
static Mat3 mat_of(OnlineRec *r) { return (Mat3)r->xf.m; }

/* ---- small helpers --------------------------------------------------------- */
static s8 last_bank(void) { return (s8)(lang.unk_0_0 - 1); }

/* a host string for the text routines (per-frame pool) */
static u8 g_pool_bytes[0x2000];
static u32 g_pool;
static const u8 *hstr(const char *s)
{
    u32 n = (u32)strlen(s) + 1;
    u8 *at;

    if (g_pool + n > sizeof g_pool_bytes) g_pool = 0;
    at = &g_pool_bytes[g_pool];
    memcpy(at, s, n);
    g_pool = (g_pool + n + 3u) & ~3u;
    return at;
}
/* string i of the game's text table (the table the menus label rows from) */
static const u8 *gstr(u32 i) { return nat_str_entry(lang_text.strings, i * 4u); }
static void gcopy(char *out, size_t n, const u8 *a)
{
    size_t i = 0;
    for (; i + 1 < n; i++) { u8 c = a[i]; if (!c) break; out[i] = (char)c; }
    out[i] = 0;
}

static void font(u32 f)                    /* under the font mutex, as the game does */
{
    nat_lock_take(NAT_LOCK_FONT);
    pp_text_font_set(f);
    nat_lock_give(NAT_LOCK_FONT);
}
static void colour(u32 c) { pp_text_color_set(c); }
/* text colour indices of the game's palette: 1 white, 3 grey, 5 red, 11 green,
 * 14 yellow; 0x16 the animated highlight the menus use for the selected item */
enum { C_WHITE = 1, C_GREY = 3, C_RED = 5, C_GREEN = 11, C_YELLOW = 14, C_LIT = 0x16 };
static void text_at(s32 x, s32 y, const u8 *s) { pp_text_draw((s16)x, (s16)y, s); }
static s32 text_w(const u8 *s) { return pp_text_width(s, (s16)-1); }
static void text_c(s32 x, s32 y, const u8 *s) { text_at(x - (text_w(s) >> 1), y, s); }
static void text_r(s32 x, s32 y, const u8 *s) { text_at(x - text_w(s), y, s); }
static void fade(f32 a) { screen_fade_set(a); }
static void depth(f32 z) { pp_text_depth_set(z); }
static void shadow_default(void)
{
    pp_text_shadow_set(text_801146BC.menu_shadow_a, text_801146BC.menu_shadow_b);
}
/* a results-screen cell box (x, w, colour bytes, y, h) */
static void cell(s32 x, s32 y, s32 w, s32 h, u32 r, u32 g, u32 b, u32 a)
{
    u8 col[4];

    col[0] = (u8)r; col[1] = (u8)g; col[2] = (u8)b; col[3] = (u8)a;
    pp_results_cell_box_draw(x, w, col, y, h);
}
/* screen position of a 3D point (title_pos_calc, the first view's camera) */
static void proj(const f32 *pos, s32 *x, s32 *y)
{
    s16 xy[2];

    title_pos_calc(0, pos, (const f32 *)&views[0], NULL, xy);
    *x = xy[0]; *y = xy[1];
}
static void snd_ok(u32 b) { pp_menu_input_sound_play(b); }
static void snd_move(u32 b) { pp_menu_input_sound_updown(b); }
static void snd_side(u32 b) { pp_menu_input_sound_leftright((s32)b); }

/* ---- objects ---------------------------------------------------------------- */
static void ident(OnlineRec *r) { memcpy(r->xf.m, identity, sizeof identity); }
static void texture(const OnlineRec *r, const char *name)
{
    s16 id;
    void *t = pp_MBOX_FindTexture_Err(name, &id, 0, last_bank(), 1);

    pp_scene_node_tex_set((s16)r->handle, (NlTexture *)t, -1);
}
static void obj_new(int i, u32 model)
{
    OnlineRec *r = REC(i);
    s32 s, h;
    u32 fl;

    r->model = (s32)model;
    r->angle = 0.0f;
    ident(r);
    s = pp_res_record_find_by_name(NAT_AT(options_row_names, model), 0, last_bank(), 1);
    fl = model <= M_S2 ? 0x42000u : 0u;
    h = scene_node_create(s, &r->xf, -1, fl);
    r->handle = h;
    NAT_AT(models, (s16)h).v3C = 0xFFFFFFFFu;
    r->color = 0xFFFFFFFFu;
}
static void obj_show(int i, int on)
{
    s32 h = REC(i)->handle;
    if (h == -1) return;
    if (on) scene_node_show(h, 0, 0xF);
    else scene_node_hide(h, 0, 0xF);
}
static void obj_alpha(int i, u32 a)
{
    OnlineRec *r = REC(i);
    s32 h = r->handle;
    r->color = (r->color & ~0xFFu) | (a & 0xFFu);
    if (h != -1) NAT_AT(models, (s16)h).v3C = r->color;
}
static void obj_pos(int i, f32 x, f32 y, f32 z)
{
    OnlineRec *r = REC(i);
    r->xf.pos_x = x; r->xf.pos_y = y; r->xf.pos_z = z;
}
/* identity, then the X tilt and Z turn in the order the game uses
 * for that object (turn_first: the OPTIONS cursor; else the MAIN MENU A arrow), then scale */
static void obj_orient2(int i, f32 tilt, f32 turn, f32 scale, int turn_first)
{
    OnlineRec *r = REC(i);
    Mat3 m = mat_of(r);
    ident(r);
    if (turn_first && turn != 0.0f) mat3_turn_z(turn, m);
    mat3_tilt_x(tilt, m);
    if (!turn_first && turn != 0.0f) mat3_turn_z(turn, m);
    if (scale != 1.0f) mat3_scale((const f32 (*)[3])m, m, scale);
}
static void obj_orient(int i, f32 tilt, f32 turn, f32 scale) { obj_orient2(i, tilt, turn, scale, 0); }
static void obj_free_all(void)
{
    for (int i = 0; i < NREC; i++) {
        OnlineRec *r = REC(i);
        s32 h = r->handle;
        if (h != -1) scene_node_free((s16)h, 0, 0);
        r->handle = -1;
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
static int g_sc = SC_ONLINE, g_built = -1, g_snap, g_lobby_from;
static Blit *g_elem;                       /* the text layer: the blit whose draw callback is online_draw */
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
    if (mode == MD_CIRCUIT) { const u8 *s = gstr(304u + (u32)(t & 3)); gcopy(buf, n, s); return buf; }   /* BEGINNER .. EXTREME */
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
    if (g_elem != NULL) { RemoveBlit(g_elem); g_elem = NULL; }
    pp_view_frame_quads_free();
    obj_free_all();
    g_built = -1;
}
s32 online_draw(Blit *elem);
static BlitDescriptor g_desc;               /* the text layer's descriptor: the options screen's with this file's callback */
static void screen_build(void)
{
    build_rows();
    pp_view_frame_quads_create();
    /* title pill (OPTIONS record 31: S2, BUTTON_TITLE, (0, 115, 200)) */
    obj_new(R_TITLE, M_S2); obj_orient(R_TITLE, -HALF_PI, 0, 1.0f); obj_pos(R_TITLE, 0.0f, 115.0f, 200.0f);
    texture(REC(R_TITLE), S_BUTTON_TITLE);
    /* B badge + arrow (OPTIONS records 29 / 30), A badge + arrow mirrored (MAIN MENU records 12 / 13) */
    obj_new(R_BBADGE, M_AB); obj_orient(R_BBADGE, -HALF_PI, 0, 0.5f); obj_pos(R_BBADGE, -75.1f, 55.2f, 100.0f);
    texture(REC(R_BBADGE), S_B1);
    obj_new(R_BARROW, M_ARROW); obj_orient(R_BARROW, -HALF_PI, 0, 1.0f); obj_pos(R_BARROW, -87.1f, 55.2f, 100.0f);
    obj_new(R_ABADGE, M_AB); obj_orient(R_ABADGE, -HALF_PI, 0, 0.5f); obj_pos(R_ABADGE, 75.1f, 55.2f, 100.0f);
    texture(REC(R_ABADGE), S_A1);
    obj_new(R_AARROW, M_ARROW); obj_orient(R_AARROW, -HALF_PI, PI, 1.0f); obj_pos(R_AARROW, 87.1f, 55.2f, 100.0f);
    /* cursor (OPTIONS record 28) */
    obj_new(R_CURSOR, M_CURSOR); obj_pos(R_CURSOR, -160.0f, 75.0f, 225.0f);
    texture(REC(R_CURSOR), S_CURSOR);
    for (int i = 0; i < g_nrows; i++) {
        if (g_hrow) obj_new(R_ROW + i, M_S1);
        else if (g_rows[i].kind == 1) { obj_new(R_ROW + i, M_S3); obj_new(R_VAL + i, M_S1); }
        else obj_new(R_ROW + i, M_S3);
    }
    pp_view_records_reset_all();
    /* the text layer: a UI element like the OPTIONS screen's (descriptor 0x80116D4C), callback = host */
    g_desc = options_list_blit;
    g_desc.animfunc = online_draw;
    g_elem = pp_NewMultiBlit(0, 0, &g_desc, 1);
    controller_and_player_input_clear();
    g_spd[0] = 0.0f; g_spd[1] = 180.0f;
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
static f32 follow(f32 *spd, f32 cur, f32 tgt, f32 lo, f32 hi, int *moving)
{
    f32 dt = tick_dt;
    f32 s = *spd;
    f32 want = fabsf(tgt - cur) * 60.0f / 10.0f;
    if (s < want) { s = want; if (s > hi) s = hi; if (s < lo) s = lo; }
    *spd = s;
    if (cur + s * dt < tgt) { if (moving) *moving = 1; return cur + s * dt; }
    if (tgt < cur - s * dt) { if (moving) *moving = 1; return cur - s * dt; }
    return tgt;
}
static void ease_flip(int i, int lit)
{
    OnlineRec *r = REC(i);
    f32 a = r->angle, dt = tick_dt, rate = 4.0f * PI;
    if (lit) { if (a < PI) a += rate * dt; if (a > PI || g_snap) a = PI; }
    else { if (a > 0.0f) a -= rate * dt; if (a < 0.0f || g_snap) a = 0.0f; }
    r->angle = a;
}
static void row_pill(int i, f32 x, f32 y, f32 z, f32 scale, f32 ang, u32 alpha)
{
    if (REC(i)->handle == -1) return;
    REC(i)->angle = ang;
    obj_orient(i, ang - HALF_PI, 0, scale);
    obj_pos(i, x, y, z);
    texture(REC(i), ang > HALF_PI ? S_BUTTON_SELECT : S_BUTTON);
    obj_alpha(i, alpha);
    obj_show(i, alpha != 0);
}
static u32 edge_alpha(f32 y)
{
    if (y > 140.0f || y < -160.0f) return 0;
    if (y > 100.0f) return pp_f2i_u8(255.0f - (y - 100.0f) * 255.0f / 40.0f);
    if (y < -120.0f) return pp_f2i_u8(255.0f - (-120.0f - y) * 255.0f / 40.0f);
    return 255;
}
static f32 g_rowy[MAXROWS], g_rowx[MAXROWS];
static u32 g_rowa[MAXROWS];
static void update_pills(void)
{
    int sel = g_sel[g_sc];
    f32 dt = tick_dt;
    /* cursor spin (OPTIONS record 28: += 2 pi dt, rotZ, rotX pi / 2, scale 0.4) */
    {
        OnlineRec *r = REC(R_CURSOR);
        f32 a = r->angle + 2.0f * PI * dt;
        if (a > 2.0f * PI) a -= 2.0f * PI;
        r->angle = a;
        obj_orient2(R_CURSOR, HALF_PI, a, 0.4f, 1);
    }
    if (g_hrow) {                                              /* lobby / results: compact rows under the table */
        for (int i = 0; i < g_nrows; i++) {
            ease_flip(R_ROW + i, i == sel);
            g_rowx[i] = 0.0f; g_rowy[i] = -71.0f - 32.0f * (f32)i; g_rowa[i] = 255;
            row_pill(R_ROW + i, g_rowx[i], g_rowy[i], 300.0f, 0.78f, REC(R_ROW + i)->angle, 255);
        }
        OnlineRec *r = REC(R_CURSOR);
        f32 ty = g_rowy[sel] * 0.75f, cy = r->xf.pos_y;
        f32 ny = g_snap ? ty : follow(&g_spd[1], cy, ty, 180.0f, 540.0f, 0);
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
        f32 cy = REC(lab)->xf.pos_y;
        f32 ny = g_snap ? y : follow(&g_spd[0], cy, y, 0.0f, 540.0f, &moving);
        u32 al = edge_alpha(ny);
        f32 ang = REC(lab)->angle;
        if (g_rows[i].kind == 1) {
            row_pill(lab, -90.0f, ny, 300.0f, 1.0f, ang, al);
            REC(val)->angle = ang;
            row_pill(val, 150.0f, ny * 31.0f / 30.0f, 310.0f, 1.0f, ang, al);
            g_rowx[i] = -90.0f;
        } else {
            row_pill(lab, 0.0f, ny, 300.0f, 1.0f, ang, al);
            g_rowx[i] = 0.0f;
        }
        g_rowy[i] = ny; g_rowa[i] = al;
        y -= 40.0f;
    }
    if (!moving) g_spd[0] = 0.0f;
    /* cursor follows the selected row, at depth 225 (y scaled 225 / 300), left of the pill */
    {
        OnlineRec *r = REC(R_CURSOR);
        /* inside the left end of the selected pill, as on OPTIONS (pill 300 wide at depth 300 -> depth 225 is x 0.75;
         * OPTIONS: label pill at x -90 -> -160). Centred single pills (x 0) put it at -99, not OPTIONS' -160. */
        f32 cx = (g_rowx[sel] - 150.0f + 18.0f) * 0.75f - (g_rows[sel].kind == 1 ? 1.0f : 0.0f);
        f32 ty = sely * 0.75f, cy = r->xf.pos_y;
        f32 ny = g_snap ? ty : follow(&g_spd[1], cy, ty, 180.0f, 540.0f, 0);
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
    u32 b = any_edge, rp = any_repeat | (b & (B_UP | B_DOWN | B_LEFT | B_RIGHT));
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
                snd_side(rp);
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
        if (g_sc == SC_ONLINE) { screen_free(); g_sc = SC_ONLINE; pp_set_next_game_state(0x10); }
        else if (g_sc == SC_LOBBY) go(g_lobby_from);
        else if (g_sc == SC_RESULTS) { g_ready = 0; go(SC_LOBBY); }
        else go(SC_ONLINE);
        return;
    }
    int dirn = (rp & B_UP) ? -1 : (rp & B_DOWN) ? 1 : 0;
    if (dirn) { snd_move(rp); step_sel(dirn); return; }
    if (!g_hrow && (rp & (B_LEFT | B_RIGHT)) && g_rows[sel].kind == 1) {
        int d = (rp & B_LEFT) ? -1 : 1;
        snd_side(rp);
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
    if (gstate_latch != 1) gstate_latch = 1;
    if (g_built != g_sc) screen_build();
    input();
    if (g_built != g_sc) {                     /* left the online screens, or changed screen */
        if ((u32)gstate_next != 0x10000000u) return;
        screen_build();
    }
    build_rows();
    if (g_sc == SC_LOBBY && g_ready && (g_count += tick_dt) >= 3.0f) { g_ready = 0; g_count = 0; g_sel[SC_RESULTS] = 0; go(SC_RESULTS); screen_build(); }
    update_fixed();
    update_pills();
    g_snap = 0;
}

/* ---- text layer (UI element draw callback) --------------------------------- */
static void draw_title(void)
{
    s32 x, y;
    depth(32320.0f);
    proj(&REC(R_TITLE)->xf.pos_x, &x, &y);
    font(13);
    colour(1);
    text_c(x, y, hstr(g_title));
}
static void draw_rows(void)
{
    font(11);
    for (int i = 0; i < g_nrows; i++) {
        OnlineRec *r = REC(R_ROW + i);
        f32 ang = r->angle;
        if (!g_rowon[i] || g_rowa[i] == 0) continue;
        if (ang > 0.698f && ang < 2.444f) continue;            /* mid-flip: no text (0x8010A8D0) */
        fade((f32)g_rowa[i]);
        depth(32384.0f);
        text_80118E28.shadow_color_a = text_801146BC.menu_shadow_a;
        text_80118E28.shadow_color_b = text_801146BC.menu_shadow_b;
        colour(ang < HALF_PI ? 1 : 0x16);
        s32 x, y;
        proj(&r->xf.pos_x, &x, &y);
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
        int you = g_room < 0 ? s == 0 : s == 1;
        int used = s < humans, open = s < maxp;
        cell(x, ty + row * rh, 152, rh - 1, 0, you ? 0x40 : 0, used ? 0x80 : 0x30, open ? 0xC0 : 0x60);
    }
    depth(0.0f);
    font(12);
    for (int s = 0; s < 16; s++) {
        int col = s / 8, row = s % 8;
        s32 x = col == 0 ? 6 : 162, y = ty + row * rh + 5;
        int you = g_room < 0 ? s == 0 : s == 1;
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
            int rd = you ? g_ready : s % 3 != 2;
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
    const u8 *place = nat_str_entry(lang_text.strs, 0x58), *time = nat_str_entry(lang_text.strs, 0x340);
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
/* the draw function of the text layer's blit (the callback 0x807E0F00 of nat_callbacks: this screen is not in the original) */
s32 online_draw(Blit *elem)
{
    (void)elem;
    g_pool = 0;
    depth(0.0f);
    justify_v = 1;
    justify = 0;
    draw_title();
    if (g_sc == SC_BROWSE) draw_browse();
    else if (g_sc == SC_LOBBY) draw_lobby();
    else if (g_sc == SC_RESULTS) draw_results();
    draw_rows();
    if (g_sc == SC_ONLINE) draw_hint();
    justify_v = 3;
    justify = 0;
    fade(-1.0f);
    shadow_default();
    depth(-1.0f);
    return 1;
}

/* ---- dispatcher with the one extra branch ------------------------------------ */
static void main_menu_row5(void)
{
    /* row 5 enabled (as if the image's table byte were 1); its label is boot_online_row_label's */
    menu_row_enabled[5] = 1;
}
/* the label of main-menu row 5 while the online option is on (boot_menu.c row_label), else NULL */
const u8 *boot_online_row_label(s32 row)
{
    return boot_online_on && row == 5 ? (const u8 *)S_ONLINE_LABEL : NULL;
}
static int g_init;
static void host_init(void)                 /* once the machine is powered on */
{
    for (int i = 0; i < NREC; i++) g_rec[i].handle = -1;
    g_init = 1;
}
/* the front-end dispatcher's pre hook (game/input/fe_screen_dispatch.c): the online screens' frame, or the main menu's row 5 */
static int online_frame_pre(int *menu)
{
    if (!g_init) host_init();
    u32 s = gstate;
    if (s & 0x10000000u) {                     /* the online screens (NEW) */
        online_frame();
        pp_screen_point_lists_scroll();
        pp_pak_note_scan(0, 0);
        return 1;
    }
    *menu = s == 0x10u && boot_res_overlay == 1;
    if (*menu) main_menu_row5();
    return 0;
}
/* the post hook: A on row 5: the ROM's case 0x803909B8 is empty, the menu tore itself down
 * (0x803B65DC = 0) and stays in state 0x10: go to the online screens */
static void online_frame_post(int menu)
{
    if (menu && menu_ready == 0 && menu_sel == 5u &&
        gstate == 0x10u && (u32)gstate_next == 0x10u) {
        g_sc = SC_ONLINE; g_built = -1; g_sel[SC_ONLINE] = 0;
        pp_set_next_game_state(0x10000000u);
    }
}
static PPRet t_draw(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.i = (u32)online_draw((Blit *)nat_ptr(a[0].v.i)); return r; }
static const PPPortInfo on_draw = { "online_draw", DRAW_CALLBACK, "i", 'i', 32, t_draw, 'h' };

void boot_online_install(void)
{
    if (!boot_online_on) return;
    fe_online_frame_pre = online_frame_pre;
    fe_online_frame_post = online_frame_post;
    pp_hand_add(&on_draw);
    fprintf(stderr, "[boot] online screens on (NEW, not original behaviour): MAIN MENU row 5 ONLINE, state 0x10000000\n");
}
