/*
 * fe10_video — draw of the VIDEO menu screen (front-end state 0x1000).
 *
 * fe_video_draw (0x8010F218) is a blit info callback (the address sits in the screen's blit records); it returns 1 on both paths. It draws a test pattern into the 2D display list (32 grey bars 8 pixels wide, a black bar,
 * then white, black, red, green and blue rectangles), then either the screen-adjust view (fe_video_adjust) when video_options.rows_built is 1, or the screen title (the "CONTROLLER %d" string in the pad-config states, otherwise string +0xD4),
 * and for each of four players with the slot flag set the player's name and (players 0 and 1) a value line. fe_video_adjust (0x8010EA08) is the per-player screen-adjust view with the two box widgets.
 *
 * ROM: 0x8010F218 (2444 bytes)  fe_video_draw
 * ROM: 0x8010EA08 (2056 bytes)  fe_video_adjust
 *
 * Native: ordinary C over the native state. The test pattern goes through gfx2d_emit; the strings are entries of the language tables (lang_text.strs, and lang_text.strings with the
 * halfword index of lang_text.header), the format strings are C literals, the text buffers are local arrays, the screen position of title_pos_calc a local s16 pair, and every callee that
 * is native is called directly with native pointers. The anchors the names are projected from are video_nodes[k].pos (player k, and k + 4 for the value column) and video_nodes[11].pos (the
 * title); the two message boxes of the adjust view have their record words in unk_8011AD60.unk_0 / unk_4 (the address of the box record ui_box_create made, 0 while closed), their text heights in video_adjust_box_height
 * and their text widths in video_adjust_box_width; their on-flags are video_options.adjust_on_1B8 and adjust_on_1BB[1]. The angle limits
 * of the name rows (hidden from 40 to 140 degrees, faded from 20 to 160, highlighted below 90) are the ROM's float constants.
 */
#include "pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_gfx2d.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
#include "rom_calls.h"
#undef title_pos_calc        /* rom_calls.h: the registry call macros of the native callees below */
#undef screen_fade_set
#undef text_wrap_line_count

void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);
void screen_fade_set(f32 amount);
s16 text_wrap_line_count(s16 width, const u8 *text);
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);
s32 pp_text_width(const u8 *str, s16 maxlen);
s16 pp_text_line_height(void);
s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
arr_80116DE4_t *pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);
void pp_ui_box_release(arr_80116DE4_t *box);
void fe_video_adjust(void);
s32 fe_video_draw(Blit *blit);

_Static_assert(offsetof(View, pos_24) == offsetof(View, rot_0) + 9 * sizeof(f32), "View.rot_0 and View.pos_24 are twelve consecutive floats");

#define NAME_NODE_TITLE 11   /* video_nodes[] index of the title anchor */
#define NAME_NODE_VALUE 4    /* the value column of player k is node k + 4 */

/* the angle limits of the name rows, radians (40, 140, 20, 160 and 90 degrees) */
static const f32 ROW_HIDE_FROM = 0.6981316804885864f;
static const f32 ROW_HIDE_TO = 2.4434609413146973f;
static const f32 ROW_FADE_FROM = 0.3490658402442932f;
static const f32 ROW_FADE_TO = 2.7925267219543457f;
static const f32 ROW_HIGHLIGHT_BELOW = 1.5707963705062866f;

#define ADJUST_BOX_FONT 0xA

/* the on-flag of message box k of the adjust view (the countdown box 0, the confirm box 1) */
static s8 *adjust_box_on(int k)
{
    return k ? &video_options.adjust_on_1BB[1] : &video_options.adjust_on_1B8;
}

/* the record word of message box k: the address of the box record ui_box_create made, 0 while the box is closed */
static u32 *adjust_box_word(int k)
{
    return k ? &unk_8011AD60.unk_4 : &unk_8011AD60.unk_0;
}

/* FA prim colour, grey level g (byte) */
static void bar(u32 g)
{
    g &= 0xFF;
    gfx2d_emit(0xFA000000u, g << 24 | g << 16 | g << 8 | 0xFF);
}

/* F6 fill rectangle: x0 / x1 in bits 14.., y in the low bits */
static void rect(u32 x1, u32 y1, u32 x0, u32 y0)
{
    gfx2d_emit(((x1 & 0x3FF) << 14) | 0xF6000000u | y1, ((x0 & 0x3FF) << 14) | y0);
}

/* the font selection inside the lock of the text queue (osRecvMesg / osSendMesg on the queue 0x801461D0) */
static void font_select(s32 font)
{
    u32 lock = nat_map_n64(&arr_801461C0[4]);

    nat_text_lock_take();
    pp_text_font_set(font);
    nat_text_lock_give();
}

/* the string at byte offset off of the language string table */
static const u8 *lang_str(u32 off)
{
    return nat_str_entry(lang_text.strs, off);
}

/* string k of the menu table whose first index is the halfword at byte offset idx of the language header */
static const u8 *menu_str(u32 idx, u32 k)
{
    return nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, idx) * 4u + k * 4u);
}

/* the string s centred on x 0xA0 at y 10 */
static void centred(const u8 *s)
{
    u32 w = (u32)pp_text_width(s, -1);

    pp_text_draw((s16)(0xA0u - (w >> 1)), 10, s);
}

/* the menu shadow colour words become the current shadow colours */
static void shadow_colours_reset(void)
{
    text_80118E28.shadow_color_a = text_801146BC.menu_shadow_a;
    text_80118E28.shadow_color_b = text_801146BC.menu_shadow_b;
}

/* players 0 / 1: the value line "%s%d" (a plus sign for a positive value) at (x, y) */
static void player_value(u8 *buf, s32 val, s32 x, s32 y)
{
    RdlArg args[3];

    args[0].k = 'p';
    args[0].v.p = val > 0 ? "+" : "";
    args[1].k = 'i';
    args[1].v.i = val;
    args[2].k = 0;
    pp_text_sprintf(buf, (const u8 *)"%s%d", args);
    pp_text_draw((s16)x, (s16)y, buf);
}

/* one box widget of the adjust view (k 0: the countdown box, k 1: the confirm box with the two choices) */
static void adjust_box(int k)
{
    u32 off = k ? 0x368u : 0x364u;

    if (*adjust_box_on(k) != 1) {
        if (*adjust_box_word(k) != 0) {
            pp_ui_box_release((arr_80116DE4_t *)nat_map_host(*adjust_box_word(k)));
            *adjust_box_word(k) = 0;
        }
        return;
    }
    font_select(ADJUST_BOX_FONT);
    if (*adjust_box_word(k) == 0) {
        s32 lines = (s16)text_wrap_line_count(video_adjust_box_width[k], lang_str(off));
        s32 rows = (s16)(k ? lines + 1 : lines);
        u32 n = (u32)pp_text_line_height();
        s32 w = video_adjust_box_width[k];
        s32 height = (s16)(n * (u32)rows);
        s32 half = w / 2;

        video_adjust_box_height[k] = (s16)height;
        *adjust_box_word(k) = nat_map_n64(pp_ui_box_create(0x98 - half, 0x33, half + 0xA8, height + 0x3B, 0xB0, 0, 0, 0));
    }
    pp_text_draw_wrapped(0xA0, 0x37, video_adjust_box_width[k], video_adjust_box_height[k], -1, 0, (u8 *)lang_str(off));
    if (!k)
        return;
    {
        s32 n = pp_text_line_height();
        s32 w = video_adjust_box_width[1];
        s32 y = video_adjust_box_height[1] - n + 0x37;
        s32 x = 0xA0 - w / 4;
        s32 row_y = (s16)y;

        pp_text_color_set(video_options.swap_rows != 0 ? 0x16 : 1);
        pp_text_draw((s16)x, (s16)row_y, menu_str(0x30, 0));
        w = video_adjust_box_width[1];
        x = w / 4 + 0xA0;
        pp_text_color_set(video_options.swap_rows != 0 ? 1 : 0x16);
        pp_text_draw((s16)x, (s16)row_y, menu_str(0x30, 1));
    }
}

/* 0x8010EA08: the screen-adjust view */
void fe_video_adjust(void)
{
    u8 buf[64];
    s16 xy[2];
    s32 x, y;
    u32 w;
    int k;

    video_adjust_box_width[1] = 0xA0;
    video_adjust_box_width[0] = 0xA0;
    pp_text_depth_set(0.0f);
    justify_v = 1;
    justify = 0;
    font_select(0xD);
    pp_text_color_set(1);
    title_pos_calc(0, video_nodes[NAME_NODE_TITLE].pos, views[0].rot_0, NULL, xy);
    w = (u32)pp_text_width(lang_str(0xD4), -1);
    pp_text_draw((s16)((u32)xy[0] - (w >> 1)), xy[1], lang_str(0xD4));
    font_select(0xB);
    for (k = 0; k != 4; k++) {
        const VideoNode *node = &video_nodes[k];

        if (video_options_slot_active[k].active == 0)
            continue;
        if (ROW_HIDE_FROM < node->ang && node->ang < ROW_HIDE_TO)
            continue;
        if (ROW_FADE_TO > node->ang && node->ang > ROW_FADE_FROM)
            screen_fade_set(128.0f);
        else
            screen_fade_set(-1.0f);
        if (node->ang < ROW_HIGHLIGHT_BELOW) {
            shadow_colours_reset();
            pp_text_color_set(1);
        } else {
            shadow_colours_reset();
            pp_text_color_set(0x16);
        }
        title_pos_calc(0, node->pos, views[0].rot_0, NULL, xy);
        x = xy[0] - 0x37;
        y = xy[1];
        pp_text_draw((s16)x, (s16)y, menu_str(0x52, (u32)k));
        title_pos_calc(0, video_nodes[k + NAME_NODE_VALUE].pos, views[0].rot_0, NULL, xy);
        x = xy[0] - 0x23;
        y = xy[1];
        if (k == 0)
            player_value(buf, video_options.y_offset, x, y);
        else if (k == 1)
            player_value(buf, video_options.x_offset, x, y);
    }
    justify = 1;
    justify_v = 3;
    screen_fade_set(-1.0f);
    shadow_colours_reset();
    pp_text_depth_set(-1.0f);
    adjust_box(0);
    adjust_box(1);
    justify = 0;
    justify_v = 3;
}

/* 0x8010F218: the VIDEO screen's blit draw (the blit is not used) */
s32 fe_video_draw(Blit *blit)
{
    u8 buf[128];
    u32 x, p, q, s0, s1, s2, t4, row_y, label_x;
    int k;

    (void)blit;
    gfx2d_emit(0xE7000000u, 0);
    gfx2d_emit(0xFCFFFFFFu, 0xFFFDF6FBu);
    gfx2d_emit(0xEE000000u, 0x00100000u);
    gfx2d_emit(0xFA000000u, 0xFFFFFFFFu);
    gfx2d_emit(0xF6080280u, 0x00060230u);
    /* the grey ramp: four bars per pass */
    x = 0x20; s0 = 0; s1 = 8; s2 = 0x10; t4 = 0x18;
    do {
        bar(s0); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(s1); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(s2); rect(x + 8, 0x280, x, 0x230); x += 8;
        bar(t4); rect(x + 8, 0x280, x, 0x230); x += 8;
        t4 += 0x20; s2 += 0x20; s1 += 0x20; s0 += 0x20;
    } while (t4 != 0x118);
    gfx2d_emit(0xFA000000u, 0xFF);
    rect(x + 8, 0x280, x, 0x230);
    /* the colour patches */
    gfx2d_emit(0xFA000000u, 0xFFFFFFFFu);
    gfx2d_emit(0xF60E02D0u, 0x00060280u);
    gfx2d_emit(0xFA000000u, 0xFF);
    gfx2d_emit(0xF60E0320u, 0x000602D0u);
    gfx2d_emit(0xFA000000u, 0xFF0000FFu);
    p = 0x68;
    rect(p, 0x320, 0x38, 0x280);
    q = p + 0x20;
    gfx2d_emit(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    gfx2d_emit(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    p = q + 0x30;
    gfx2d_emit(0xFA000000u, 0x00FF00FFu);
    rect(p, 0x320, q, 0x280);
    q = p + 0x20;
    gfx2d_emit(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    gfx2d_emit(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    p = q + 0x30;
    gfx2d_emit(0xFA000000u, 0x0000FFFFu);
    rect(p, 0x320, q, 0x280);
    q = p + 0x20;
    gfx2d_emit(0xFA000000u, 0xFFFFFFFFu);
    rect(q, 0x2D0, p, 0x280);
    gfx2d_emit(0xFA000000u, 0xFF);
    rect(q, 0x320, p, 0x2D0);
    gfx2d_emit(0xE7000000u, 0);
    if (video_options.rows_built == 1) {
        fe_video_adjust();
        return 1;
    }
    pp_text_depth_set(0.0f);
    font_select(0xD);
    pp_text_color_set(1);
    if ((gstate & 0x7C0000u) && video_options.controller_flag != 0) {
        RdlArg args[3];

        args[0].k = 'i';
        args[0].v.i = unk_8015698C + 1;
        args[1].k = 'p';
        args[1].v.p = lang_str(0x3A4);
        args[2].k = 0;
        pp_text_sprintf(buf, (const u8 *)"CONTROLLER %d %s", args);
        centred(buf);
    } else {
        centred(lang_str(0xD4));
    }
    row_y = (u32)pp_text_line_height() * 2 + 10;
    font_select(0xB);
    label_x = video_options.name_box_label_x + 5;
    for (k = 0; k != 4; k++) {
        const u8 *name;
        s32 xr, y;
        u32 w;

        if (video_options_slot_active[k].active == 0)
            continue;
        pp_text_color_set((u32)k == (u32)video_options.selected_row ? 0x16 : 1);
        name = menu_str(0x52, (u32)k);
        xr = (s16)(video_options.name_box_label_x - 5);
        w = (u32)pp_text_width(name, -1);
        y = (s16)row_y;
        pp_text_draw((s16)((u32)xr - w), (s16)y, name);
        if (k == 0)
            player_value(buf, video_options.y_offset, (s16)label_x, y);
        else if (k == 1)
            player_value(buf, video_options.x_offset, (s16)label_x, y);
        row_y += (u32)pp_text_line_height();
    }
    screen_fade_set(-1.0f);
    shadow_colours_reset();
    pp_text_depth_set(-1.0f);
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_video(const PPArg *a) { RET0; r.i = (u32)fe_video_draw((Blit *)nat_map_host(a[0].v.i)); return r; }
static PPRet t_videoadj(const PPArg *a) { RET0; (void)a; fe_video_adjust(); return r; }
static const PPPortInfo vd_8010F218 = { "fe_video_draw", 0x8010F218u, "i", 'i', 32, t_video, 'h' };
static const PPPortInfo vd_8010EA08 = { "fe_video_adjust", 0x8010EA08u, "", 'v', 32, t_videoadj, 'h' };
const PPPortInfo *const fe10_video_entries[] = { &vd_8010F218, &vd_8010EA08, NULL };
