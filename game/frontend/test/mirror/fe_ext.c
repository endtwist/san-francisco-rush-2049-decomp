/*
 * fe_ext — signature table and dispatch of external front-end calls.
 *
 * fe_sigs lists, for each core-gamecode callee, which argument registers it reads (a0-a3, f12, f14) and, where it reads them, its stack arguments, so the call log can show only the
 * arguments that matter. fe_ext hands a call to the installed fe_ext_handler, or reports a stub once per address when none is installed.
 *
 * ROM: none (C helper)
 */
#include "fe_ext.h"
#include <stdio.h>

FeExtFn fe_ext_handler = 0;

#define A0 1
#define A1 2
#define A2 4
#define A3 8
#define F12 1
#define F14 2

static const FeSig fe_sigs[] = {
    /* state / misc */
    {0x800B5570, "set_next_game_state",  A0, 0, 0, 0},   /* verified: sw a0, 0x801174B8 */
    {0x800B557C, "fe_free_screen_res",   0,  0, 0, 0},   /* verified: no args */
    {0x800B358C, "obj_release",          A0, 0, 0, 0},
    {0x80090254, "anim_stop",            A0, 0, 0, 0},
    {0x800A361C, "player_present",       A0, 0, 0, 1},
    {0x800F7644, "progress_unlocked",    A0, 0, 0, 1},
    /* menu sfx wrappers (each -> sfx 0x80092360(id,0,1,0)) */
    {0x800B5F4C, "sfx_nav",              A0, 0, 0, 0},   /* verified: id 0x28 if a0&0x400 else 0x27 */
    {0x800B5F88, "sfx_lr",               A0, 0, 0, 0},   /* verified: id 0x29 if a0&0x1000 else 0x2C */
    {0x800B5FC4, "sfx_confirm",          A0, 0, 0, 0},   /* verified: 0x2E if a0&1, 0x25 if a0&2, else 0x26 */
    {0x80092360, "sfx_play",             A0|A1|A2|A3, 0, 0, 0},
    /* top-level per-state handlers called by the dispatcher 0x800FD238 */
    {0x8039A2A0, "state_0002",           0, 0, 0, 0},
    {0x8038A400, "state_40000000",       0, 0, 0, 0},
    {0x8038F454, "state_0004",           0, 0, 0, 0},
    {0x800FD024, "state_0008_attract",   0, 0, 0, 0},
    {0x80097694, "state_0010_pre_a",     A0|A1, 0, 0, 1},
    {0x800965BC, "state_0010_pre_b",     A0, 0, 0, 0},
    {0x80390418, "state_0010_mainmenu",  0, 0, 0, 0},
    {0x80394058, "state_2000",           0, 0, 0, 0},
    {0x8039842C, "state_0020_players",   0, 0, 0, 0},
    {0x80399D10, "state_0040_mode",      0, 0, 0, 0},
    {0x8039C140, "state_4000",           0, 0, 0, 0},
    {0x8038E5DC, "state_0080_track",     0, 0, 0, 0},
    {0x803A1EAC, "state_0100_car",       0, 0, 0, 0},
    {0x800DB1E0, "state_0200",           0, 0, 0, 0},
    {0x800D91A0, "state_0400",           0, 0, 0, 0},
    {0x800D7634, "state_0800",           0, 0, 0, 0},
    {0x800B8C14, "state_1000",           0, 0, 0, 0},
    {0x803990D0, "state_04000000",       0, 0, 0, 0},
    {0x8039C910, "state_08000000",       0, 0, 0, 0},
    {0x800FC9F8, "fe_post_state_a",      0, 0, 0, 0},
    {0x800C813C, "fe_post_state_b",      A0|A1, 0, 0, 0},
    {0x803A6B50, "mode_select_draw",     A0, 0, 0, 1},
    {0x8038F744, "main_item_active",     A0, 0, 0, 1},
    {0x803ADDA8, "main_menu_draw",       0, 0, 0, 0},
    /* mode-select internals not yet ported (called through fe_ext) */
    {0x803993EC, "mode_anim_3d",         0, 0, 0, 0},
    {0x803998C0, "mode_screen_setup",    0, 0, 0, 0},
    /* text / 2D UI (draw path) */
    {0x800B65B4, "ui_text_frame_begin",  0, F12, 0, 0},
    {0x800B42F0, "set_font_size",        A0, 0, 0, 1},
    {0x80007270, "osRecvMesg",           A0|A1|A2, 0, 0, 1},
    {0x800075E0, "osSendMesg",           A0|A1|A2, 0, 0, 1},
    {0x800B74A0, "set_text_color",       A0, 0, 0, 0},
    {0x800B71D4, "draw_text",            A0|A1|A2, 0, 0, 0},
    {0x800B71A0, "text_center_x",        A0|A1, 0, 0, 1},   /* verified: a0 str passed to width 0x800B3FA4, a1 x */
    {0x800B7170, "text_right_x",         A1, 0, 0, 1},
    {0x800B3F50, "line_height",          0, 0, 0, 1},   /* verified: no args (font state 0x801497F0) */
    {0x800B3F00, "font_height2",         0, 0, 0, 1},
    {0x800B3FA4, "text_width",           A0|A1, 0, 0, 1},
    {0x800B669C, "ui_calc",              A0|A1, 0, 0, 0},
    {0x800ED66C, "ui_fade",              0, F12, 0, 0},
    {0x800ED764, "ui_fade_i",            A0, 0, 0, 0},
    {0x80004990, "libc_sprintf",         A0|A1|A2|A3, 0, 0, 1},   /* verified: varargs -> 0x80002CD0 */
    {0x800B4360, "sprintf",              A0|A1|A2|A3, 0, 0, 0},   /* verified: -> vsprintf 0x80002CD0(buf, fmt, va) */
    {0x800BEA3C, "draw_underline",       A0|A1, 0, 0, 0},
    {0x800B7360, "set_text_rgba",        A0|A1|A2|A3, 0, 0, 0},   /* verified: bytes -> 0x80149B48 */
    {0x800A6244, "title_pos_calc",       A0|A1|A2|A3, 0, 1, 0},   /* verified: frame 0x48, reads caller sp+0x10 (xy out) */
    {0x800A61B0, "mtx3_mul_vec",         A0|A1|A2, 0, 0, 0},
    /* 3D object helpers */
    {0x80007C68, "memcpy",               A0|A1|A2, 0, 0, 1},
    {0x8008AE8C, "obj_hide",             A0|A1|A2, 0, 0, 0},
    {0x8008B0D8, "obj_show",             A0|A1|A2, 0, 0, 0},
    {0x8008B32C, "obj_scale",            A0|A1|A2, 0, 0, 0},
    {0x8008D870, "obj_set_model",        A0|A1|A2, 0, 0, 0},
    {0x8008D6B0, "obj_set_pos",          A0|A1, 0, 0, 0},
    {0x800B24EC, "ui_model_lookup",      A0|A1|A2|A3, 0, 1, 1},
    {0x800B5898, "mtx_rot_x",            A1, F12, 0, 0},
    {0x800B5940, "mtx_rot_y",            A1, F12, 0, 0},
    {0, 0, 0, 0, 0, 0}
};

const FeSig *fe_sig(u32 addr)
{
    for (const FeSig *s = fe_sigs; s->addr; s++)
        if (s->addr == addr) return s;
    return 0;
}

FeRet fe_ext(u32 addr, const FeCall *c)
{
    if (fe_ext_handler) return fe_ext_handler(addr, c);
    return fe_ext_default(addr, c);
}

/* Default (no platform installed): every call is a loud stub, printed once
 * per address. Returns 0. */
FeRet fe_ext_default(u32 addr, const FeCall *c)
{
    static u32 seen[256]; static int nseen;
    (void)c;
    int known = 0;
    for (int i = 0; i < nseen; i++) if (seen[i] == addr) { known = 1; break; }
    if (!known && nseen < 256) {
        const FeSig *s = fe_sig(addr);
        seen[nseen++] = addr;
        fprintf(stderr, "STUB: fe_ext %08X (%s) not implemented on this platform\n",
                addr, s ? s->name : "?");
    }
    FeRet r = {0, 0.0f};
    return r;
}
