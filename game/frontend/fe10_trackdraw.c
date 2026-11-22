/*
 * fe10_trackdraw — draw callbacks of the SELECT TRACK screen.
 *
 * The UI element walker calls each with the 0x40-byte element; fe_td_venue_box draws the venue box, fe_td_arrow the selection arrows and fe_td_text the text, using the text primitives (layer, colour, style) and the overlay's
 * rodata floats, strings and tables.
 *
 * ROM: 0x803AE63C (772 bytes)  fe_td_venue_box
 * ROM: 0x803AE940 (900 bytes)  fe_td_arrow
 * ROM: 0x803AECE4 (2656 bytes)  fe_td_text
 *
 * Native: the element is a Blit. The screen's rows are fe_ovl_track_rows (the label of row kind k is record k, its value record k + 21; a record's angle is `highlight`, the anchor
 * triple x / y / z), the kinds shown are fe_ovl_track_select[].row_kind, the arrow positions track_arrow_pos[k2 * 4 + k1] and the arrow image names track_arrow_blit_name[2 * kind + selected].
 * The angle limits of the rows (40, 140 and 90 degrees: a row is drawn only outside the window, in the near colour below 90) are the overlay's float constants. The label strings are entries
 * of the language tables, the value text is a local buffer, the screen position of title_pos_calc a local s16 pair. The track name of the first row kind is a word of ROM data (arr_8011A8D8)
 * without a native home yet, handed on to the text callee as that word.
 */
#include "pp_rt.h"
#include <stdio.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
#include "rom_calls.h"
#undef title_pos_calc        /* rom_calls.h: the registry call macros of the native callees below */
#undef screen_fade_set
#undef blit_hide_set
#undef RenameBlit
#undef UpdateBlit

void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);
void screen_fade_set(f32 amount);
s8 pp_blit_hide_set(Blit *blit, s32 value);
void pp_RenameBlit(Blit *blit, u32 name, s32 preserve);
void pp_UpdateBlit(Blit *spr);
f32 pp_text_scale_get(void);
void pp_text_draw(s16 x, s16 y, const u8 *object);
s32 pp_text_width(const u8 *str, s16 maxlen);
s32 pp_font_size_set(s32 sel);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
void pp_text_mode_set(u32 first, u32 second);
void pp_text_shadow_set(u32 first, u32 second);
s16 pp_text_center_x(const u8 *str, s16 x);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
u32 fe_td_venue_box(Blit *e);
u32 fe_td_arrow(Blit *e);
u32 fe_td_text(Blit *e);

_Static_assert(offsetof(View, pos_24) == offsetof(View, rot_0) + 9 * sizeof(f32), "View.rot_0 and View.pos_24 are twelve consecutive floats");
_Static_assert(offsetof(fe_ovl_track_rows_t, y) == offsetof(fe_ovl_track_rows_t, x) + sizeof(f32) &&
               offsetof(fe_ovl_track_rows_t, z) == offsetof(fe_ovl_track_rows_t, y) + sizeof(f32), "a row's x, y, z are three consecutive floats");

#define VALUE_ROW_BASE 21      /* the value record of row kind k is record k + 21 */

/* the row angle limits: a row is drawn outside the window (40, 140 degrees), in the near colour below 90 */
static const f32 ROW_WINDOW_NEAR = 0.6981316804885864f;
static const f32 ROW_WINDOW_FAR = 2.4434609413146973f;
static const f32 ROW_NEAR_BELOW = 1.5707963705062866f;

/* the string at byte offset off of the language string table */
static const u8 *lang_str(u32 off)
{
    return nat_str_entry(lang_text.strs, off);
}

/* string `k` of the menu table whose first index is the halfword at byte offset idx of the language header */
static const u8 *menu_str(u32 idx, s32 k)
{
    return nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, idx) * 4u + (u32)k * 4u);
}

/* the string of the on / off pair (index byte offset off, `on` 0 or 1) */
static const u8 *onoff(u32 off, s32 on)
{
    return menu_str(off, on);
}

static void put(s32 x, s32 y, const u8 *str)
{
    pp_text_draw((s16)x, (s16)y, str);
}

u32 fe_td_venue_box(Blit *e)
{
    u32 v = e->anim_id;
    u32 kind = v >> 16;
    u32 part = v & 0xF;
    fe_ovl_track_rows_t *row = &NAT_AT(fe_ovl_track_rows, kind + VALUE_ROW_BASE);
    f32 angle = row->highlight;
    s16 xy[2];
    s32 w, h, hq;
    int hide;

    if (ROW_WINDOW_NEAR < angle && angle < ROW_WINDOW_FAR)
        hide = 1;
    else
        hide = row->alpha == 0;
    if (pp_blit_hide_set(e, hide) != 0)
        return 1;
    title_pos_calc(0, &row->x, views[0].rot_0, NULL, xy);
    w = e->width;
    h = e->height;
    e->x = (s16)(xy[0] - w / 2);
    hq = h / 4;
    e->y = (s16)(xy[1] - hq / 2);
    e->top = 0;
    e->bot = (s16)(hq - 1);
    e->left = 0;
    e->right = (s16)(w - 1);
    e->alpha = row->alpha;
    if (e->alpha == 0xFF)
        e->alpha = 0xFE;
    if (ROW_NEAR_BELOW < row->highlight) {
        s32 h2 = e->height / 2;

        e->top = (s16)(e->top + h2);
        e->bot = (s16)(e->bot + h2);
    }
    if (part == 1) {
        s32 h4 = e->height / 4;
        s32 wm;

        e->top = (s16)(e->top + h4);
        e->bot = (s16)(e->bot + h4);
        wm = e->width - 1;
        if (kind == 0xE)
            e->right = (s16)((s32)((u32)wm * (u32)(s32)unk_8013F1D8) / 3);
        else if (kind == 0xF)
            e->right = (s16)((s32)((u32)wm * (u32)(s32)unk_80142726) / 4);
        else if (kind == 0x12)
            e->right = (s16)((s32)((u32)wm * (u32)(s32)diff) / 5);
        else if (kind == 0x13)
            e->right = (s16)((s32)((u32)wm * (u32)(s32)unk_80150EFC.unk_0) / 2);
    }
    pp_UpdateBlit(e);
    return 1;
}

u32 fe_td_arrow(Blit *e)
{
    u32 v = e->anim_id;
    s32 part = (s32)(v & 0xF), arrow = (s32)((v >> 4) & 0xF), group = (s32)((v >> 8) & 0xF), kind = (s32)((v >> 12) & 0xF);
    s32 selected;
    u32 slot_arrow;
    const ArrowPos *pos;

    if (pp_blit_hide_set(e, track_objects_ready == 1) != 0)
        return 1;
    if (group == 1 && pp_blit_hide_set(e, arrow == 2) != 0)
        return 1;
    if (group == 0) {
        if (arrow == 2) {
            if (pp_blit_hide_set(e, track_row_top == 0) != 0)
                return 1;
        } else if (arrow == 3) {
            if (pp_blit_hide_set(e, track_row_count - track_row_top < 5) != 0)
                return 1;
        }
    }
    selected = unk_803BA908 != 0;
    if (selected == 0)
        selected = !(arrow < 2);
    pp_RenameBlit(e, NAT_AT(track_arrow_blit_name, kind * 2 + (s32)(s16)selected), 1);
    if (part != 0) {
        f32 scale = pp_text_scale_get();

        e->alpha = pp_f2i_u8(scale * 255.0f);
    }
    slot_arrow = (u32)arrow << 2;
    pos = &NAT_AT(track_arrow_pos, group * 4 + arrow);
    e->x = (s16)(pos->x - e->width / 2);
    e->y = (s16)(pos->y - e->height / 2);
    if (group == 0) {
        pp_font_size_set(0xB);
        if (slot_arrow == 0) {
            const u8 *label = menu_str(2, NAT_AT(fe_ovl_track_select, track_row_cursor).row_kind);
            s32 wd = pp_text_width(label, -1);

            e->x = (s16)(e->x - wd);
        }
        if (slot_arrow == 0 || slot_arrow == 4) {
            s32 d = track_row_cursor - track_row_top;

            e->y = (s16)(e->y + d * 13);
        }
    }
    if (slot_arrow == 4)
        e->flip = 1;
    else if (slot_arrow == 0xC)
        NAT_AT(ui_sprites, e->render_slot).flags = (u8)(NAT_AT(ui_sprites, e->render_slot).flags | 8);
    pp_UpdateBlit(e);
    return 1;
}

/* the colour of a row part: the menu shadow colour, then colour 1 near / 0x16 far */
static void colour(int near)
{
    pp_text_shadow_set(text_801146BC.menu_shadow_a, text_801146BC.menu_shadow_b);
    pp_text_color_set(near ? 1 : 0x16);
}

/* part of a row: fade by the record's alpha, the screen position of the anchor (x less 35 times the row scale), near colour below 90 degrees;
 * returns x in *x, y in *y */
static void text_row(const fe_ovl_track_rows_t *row, u32 alpha, s32 *x, s32 *y)
{
    s16 xy[2];
    f32 k, px;
    int near;

    screen_fade_set((f32)alpha);
    title_pos_calc(0, &row->x, views[0].rot_0, NULL, xy);
    k = 35.0f * fe_ovl.track_select_row_scale;
    px = (f32)xy[0];
    *y = xy[1];
    near = row->highlight < ROW_NEAR_BELOW;
    *x = pp_f2i_s32(px - k);
    colour(near);
}

static void print_int(u8 *buf, s32 x, s32 y, s32 val)
{
    snprintf((char *)buf, 128, "%d", (int)val);
    put(x, y, buf);
}

static void row_value(u8 *buf, s32 kind, s32 x, s32 y)
{
    if ((u32)kind >= 0x15)
        return;
    switch (kind) {
    case 0:
        /* the track name: a word of ROM data (no native home yet), drawn through the registry text callee */
        text_draw((s32)(s16)x, (s32)(s16)y, NAT_AT(arr_8011A8D8, (s32)track_index));
        break;
    case 1:
        put(x, y, menu_str(0x46, old_track_flag));
        break;
    case 2: print_int(buf, x, y, total_laps); break;
    case 3: {
        s32 b = options.stunt_win_type;

        if (b == 0)
            put(x, y, lang_str(0x340));
        else if (b == 1)
            put(x, y, lang_str(0x208));
        else
            put(x, y, lang_str(0x30));
        break;
    }
    case 4: put(x, y, onoff(0x48, options.unk_21 != 0)); break;
    case 5: print_int(buf, x, y, options.stunt_score_limit); break;
    case 6: print_int(buf, x, y, options.stunt_time_limit_minutes); break;
    case 7: print_int(buf, x, y, options.unk_24); break;
    case 8:
        if (options.battle_win_type == 1)
            put(x, y, lang_str(0x340));
        else
            put(x, y, lang_str(0x208));
        break;
    case 9: print_int(buf, x, y, options.battle_kill_limit); break;
    case 10: print_int(buf, x, y, options.battle_time_limit_minutes); break;
    case 11: put(x, y, onoff(0x20, options.value != 0)); break;
    case 12: put(x, y, onoff(0x20, hhigh != 0)); break;
    case 13:
        if (game_mode == 3) {
            s32 p = circuit.race_index;

            put(x, y, onoff(0x20, NAT_AT(circuit_schedule, p).mirror != 0));
        } else {
            s32 b = options.mirror_mode;

            if (b == 2)
                put(x, y, menu_str(0x24, 2));
            else
                put(x, y, onoff(0x20, b != 0));
        }
        break;
    case 17: print_int(buf, x, y, unk_80142724); break;
    case 20: put(x, y, onoff(0x20, elimination_rule != 0)); break;
    default: break;
    }
}

u32 fe_td_text(Blit *e)
{
    u8 buf[128];
    s16 xy[2];
    RdlArg none[1];
    s32 x, y, i;

    (void)e;
    none[0].k = 0;
    if (track_objects_ready != 1)
        return 1;
    pp_text_depth_set(0.0f);
    pp_text_mode_set(0, 1);
    title_pos_calc(0, track_select_title_anchor, views[0].rot_0, NULL, xy);
    x = xy[0];
    y = xy[1];
    pp_font_size_set(0xD);
    pp_text_color_set(1);
    pp_text_sprintf(buf, lang_str(0xB4), none);
    put(pp_text_center_x(buf, (s16)x), y, buf);
    if (unk_80156994 == 0 && track_index == 5) {
        f32 pitch = fe_ovl.track_select_row_pitch * fe_ovl.track_select_row_scale;
        f32 node[3];
        const u8 *str;

        node[0] = 0.0f;
        node[1] = fe_ovl_track_rows[0].y - pitch;
        node[2] = fe_ovl_track_rows[0].z;
        pp_font_size_set(0xB);
        title_pos_calc(0, node, views[0].rot_0, NULL, xy);
        str = lang_str(0x3A0);
        x = xy[0];
        y = xy[1];
        pp_text_color_set(0x16);
        put(pp_text_center_x(str, (s16)x), y, str);
    }
    pp_font_size_set(0xB);
    for (i = 0; i < track_row_count; i++) {
        s32 kind = NAT_AT(fe_ovl_track_select, i).row_kind;
        const fe_ovl_track_rows_t *label = &NAT_AT(fe_ovl_track_rows, kind);
        const fe_ovl_track_rows_t *value = &NAT_AT(fe_ovl_track_rows, kind + VALUE_ROW_BASE);
        f32 angle = label->highlight;

        if (angle <= ROW_WINDOW_NEAR || ROW_WINDOW_FAR <= angle) {
            u32 alpha = label->alpha;

            if (alpha != 0) {
                text_row(label, alpha, &x, &y);
                put(x, y, menu_str(2, NAT_AT(fe_ovl_track_select, i).row_kind));
            }
        }
        angle = value->highlight;
        if (angle <= ROW_WINDOW_NEAR || ROW_WINDOW_FAR <= angle) {
            u32 alpha = value->alpha;

            if (alpha != 0) {
                text_row(value, alpha, &x, &y);
                row_value(buf, kind, x, y);
            }
        }
    }
    pp_text_mode_set(0, 3);
    screen_fade_set(-1.0f);
    pp_text_depth_set(-1.0f);
    return 1;
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_box(const PPArg *a) { RET0; r.i = fe_td_venue_box((Blit *)nat_obj_at(NAT_SID_Blit, a[0].v.i)); return r; }
static PPRet t_arrow(const PPArg *a) { RET0; r.i = fe_td_arrow((Blit *)nat_obj_at(NAT_SID_Blit, a[0].v.i)); return r; }
static PPRet t_text(const PPArg *a) { RET0; r.i = fe_td_text((Blit *)nat_obj_at(NAT_SID_Blit, a[0].v.i)); return r; }
static const PPPortInfo e_box = { "fe_td_venue_box", 0x803AE63Cu, "i", 'i', 32, t_box, 'A' };
static const PPPortInfo e_arrow = { "fe_td_arrow", 0x803AE940u, "i", 'i', 32, t_arrow, 'A' };
static const PPPortInfo e_text = { "fe_td_text", 0x803AECE4u, "i", 'i', 32, t_text, 'A' };
const PPPortInfo *const fe10_trackdraw_entries[] = { &e_box, &e_arrow, &e_text, NULL };
