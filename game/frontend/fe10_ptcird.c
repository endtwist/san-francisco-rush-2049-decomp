/*
 * fe10_ptcird — draw callbacks of the CIRCUIT select screen.
 *
 * fe_cir_draw (0x803A5948) is the blit draw callback: it draws nothing unless the models are built, then draws the circuit list with the text primitives, and
 * below it the name entry, the YES / NO question or one of the message boxes (circuit complete, points needed, circuit kind info); fe_cir_standings draws the
 * circuit standings.
 *
 * ROM: 0x803A5948 (4320 bytes)  fe_cir_draw
 * ROM: 0x803A5658 (736 bytes)  fe_cir_standings
 *
 * Native: the screen's state is the globals of the model (circuit_models_built, dlg, dlg2, kind0, kind1, spin, row, yesno, codebuf, codecur, circuit_kind), the
 * circuit list rows are fe_ovl_cir_models[0..3] (rows 4 to 6 hold the screen anchors of the texts), the progress record prog is the circuit record of the current
 * profile (+8 the circuit, +9 the race), the standings records are gShadowTextureId[0..5]; the strings are the language resource's (nat_str_entry), the format
 * strings are literals and the message buffers are locals. The text and box callees are called directly on typed pointers.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_host.h"
#include "native/nat_str.h"
#include <string.h>

void pp_text_draw(s16 x, s16 y, const u8 *object);
s16 pp_text_center_x(const u8 *str, s16 x);
s32 pp_text_width(const u8 *str, s16 maxlen);
s16 pp_text_line_height(void);
u8 pp_text_glyph_height(void);
s32 pp_font_size_set(s32 sel);
void pp_text_color_set(s32 mode);
void pp_text_mode_set(u32 first, u32 second);
void pp_text_depth_set(f32 value);
void pp_text_shadow_set(u32 first, u32 second);
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);
void pp_text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src);
u8 *pp_text_strcpy(u8 *destination, const u8 *source);
u8 *pp_text_strcat(u8 *destination, const u8 *source);
void screen_fade_set(f32 amount);
void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);
/* the ui_box_move of game/frontend: a box is five blits */
typedef struct UiBoxGroup { Blit *part[5]; } UiBoxGroup;
void pp_ui_box_move(const UiBoxGroup *group, s32 x1, s32 y1, s32 x2, s32 y2);
/* the message lines of the circuit screen (fe10_ptcir.c): the buffer is filled with one text line for player p */
void fe_cir_str_908(u8 *buf, s32 p);
void fe_cir_str_988(u8 *buf, s32 p);
void fe_cir_str_a28(u8 *buf);
void fe_cir_str_ae0(u8 *buf);
s32 fe_cir_draw(u32 blit);
void fe_cir_standings(void);

#define ROW_ANCHOR_RACE 4                 /* fe_ovl_cir_models rows whose position is the screen anchor of a text */
#define ROW_ANCHOR_KIND 5
#define ROW_ANCHOR_TITLE 6
#define CIRCUIT_ROWS 4
#define STANDINGS_ROWS 6
#define MSG_BUF 160
#define SCREEN_CENTRE 0xA0                /* the x the message lines are centred on */
#define HIDE_LOW 0.6981317f               /* a circuit row whose highlight angle is between these is not drawn */
#define HIDE_HIGH 2.4434609f
#define SELECT_ANGLE 1.5707964f           /* the highlight angle at which the row text turns to the selected colour */

static const u8 DEL_LABEL[] = "DEL";

static void font(s32 f) { pp_font_size_set(f); }
static void colour(s32 c) { pp_text_color_set(c); }
static void text_at(s32 x, s32 y, const u8 *s) { pp_text_draw((s16)x, (s16)y, s); }
static s32 centre_x(const u8 *s, s32 x) { return pp_text_center_x(s, (s16)x); }
static u32 width(const u8 *s) { return (u32)pp_text_width(s, -1); }
static s32 line_h(void) { return pp_text_line_height(); }
static void mode(u32 a, u32 b) { pp_text_mode_set(a, b); }

/* the language resource's string number off / 4 */
static const u8 *txt(u32 off) { return nat_str_entry(lang_text.strs, off); }
/* the string k of the list the header names at +off */
static const u8 *str_tab(u32 off, u32 k)
{
    return nat_str_entry(lang_text.strings, 4u * nat_be16(lang_text.header, off) + 4u * k);
}

/* the message box width: the larger of the running width w and the line's width, calling the width function a second time when the line is not narrower
 * (compared unsigned, kept as s16) */
static s32 max_w(s32 w, const u8 *s)
{
    if (width(s) < (u32)w)
        return (s16)w;
    return (s16)width(s);
}

/* the screen position (x, y) of a row's anchor point, projected through the first camera */
static void project(const f32 *anchor, s16 xy[2])
{
    title_pos_calc(0, anchor, views[0].rot_0, NULL, xy);
}

/* x = trunc ((f32) px - 35.0f * the list scale) */
static s32 list_x(const s16 xy[2])
{
    f32 offset = 35.0f * circuit_list_scale;
    f32 x = (f32)xy[0] - offset;

    return pp_f2i_s32(x);
}

/* one centred message line at y, then y += line height */
static s32 msg_line(const u8 *buf, s32 y)
{
    text_at(centre_x(buf, SCREEN_CENTRE), y, buf);
    return y + line_h();
}

static void box_at(s32 x0, s32 y0, s32 x1, s32 y1)
{
    UiBoxGroup group;
    s32 i;

    group.part[0] = (Blit *)nat_ptr(box->part_vj_part);
    for (i = 1; i < 5; i++)
        group.part[i] = (Blit *)nat_ptr(NAT_AT(box->raw_10, i - 1));
    pp_ui_box_move(&group, x0, y0, x1, y1);
}

/* the message box sized by w (s16), rows y0 .. y + 4 */
static void msg_box(s32 w, s32 y0, s32 y)
{
    s32 h = w / 2;

    box_at(0x9C - h, y0, h + 0xA4, y + 4);
}

/* the name of a circuit in the language resource, by the circuit number of the progress record */
static const u8 *circuit_name(const s8 *progress)
{
    return str_tab(0x58, (u32)(s32)progress[8]);
}

s32 fe_cir_draw(u32 blit)
{
    const s8 *progress = (const s8 *)prog;
    u8 buf[MSG_BUF];
    s16 xy[2];
    const u8 *title;
    s32 x, y, cx;

    (void)blit;
    if (circuit_models_built != 1)
        return 1;
    pp_text_depth_set(0.0f);
    mode(0, 1);
    project(&fe_ovl_cir_models[ROW_ANCHOR_TITLE].x, xy);
    x = xy[0];
    y = xy[1];
    font(0xD);
    colour(1);
    title = txt(0xA8);
    cx = centre_x(title, x);
    text_at(cx, y, title);
    buf[1] = 0;
    if (dlg != 0) {
        /* name entry */
        s32 s1, s5, s2, i;

        mode(0, 3);
        font(0xB);
        s1 = 0x73;
        colour(1);
        text_at(centre_x(txt(0xB0), 0xA0), 0x3B, txt(0xB0));
        s5 = 0x4B;
        if ((s8)fe_ovl_803B3408.cir_screen_code_check_zero != 0 || (s8)fe_ovl_803B3408.cir_screen_code_check_minus1 != 0) {
            colour(5);
            text_at(centre_x(txt(0x218), 0xA0), s5, txt(0x218));
        }
        s5 += 0x10;
        colour(0xC);
        buf[1] = 0;
        i = 0;
        do {
            buf[0] = NAT_AT(codebuf, i);
            s2 = (s16)s5;
            text_at(centre_x(buf, s1 + 4), s2, buf);
            i++;
            if (i % 10 == 0) {
                s1 = 0x73;
                s5 += 9;
            } else {
                s1 += 9;
            }
        } while (i < 0x14);
        colour(1);
        s1 = 0x5E;
        s5 = 0x7E;
        s2 = 0x7E;
        i = 0;
        do {
            buf[0] = code_symbols.chars[i];
            colour(i == codecur ? 0x16 : 1);
            text_at(centre_x(buf, s1 + 5), s2, buf);
            i++;
            s1 += 0xB;
            if (i % 12 == 0) {
                s5 += 0xB;
                s2 = (s16)s5;
                s1 = 0x5E;
            }
        } while (i != 0x20);
        s1 += 0xC;
        colour(codecur == -2 ? 0x16 : 1);
        text_at(centre_x(DEL_LABEL, s1 + 5), s2, DEL_LABEL);
        if (box != NULL)
            box_at(0x50, 0x37, 0xF0, 0xA5);
    } else if (dlg2 != 0) {
        /* YES / NO */
        s32 h, s5, s2;

        mode(1, 3);
        font(0xB);
        colour(1);
        pp_text_draw_wrapped(0xA0, 0x3B, 0x8C, 0x4E, -1, 0, (u8 *)txt(0x180));
        h = line_h();
        s5 = h * 5 + 0x3B;
        colour((s8)yesno != 0 ? 0x16 : 1);
        s2 = (s16)s5;
        text_at(0x91, s2, str_tab(0x30, 0));
        colour((s8)yesno != 0 ? 1 : 0x16);
        text_at(0xAF, s2, str_tab(0x30, 1));
        mode(0, 3);
        if (box != NULL)
            box_at(0x3C, 0x37, 0x104, 0x82);
    } else {
        /* the circuit list */
        s32 k;

        font(0xB);
        for (k = 0; k != CIRCUIT_ROWS; k++) {
            const fe_ovl_cir_models_t *rec = &fe_ovl_cir_models[k];
            u32 alpha;
            s32 lx, ly;
            f32 hl = rec->highlight;

            if (HIDE_LOW < hl && hl < HIDE_HIGH)
                continue;
            alpha = rec->alpha;
            if (alpha == 0)
                continue;
            screen_fade_set((f32)(s32)alpha);
            project(&fe_ovl_cir_models[k].x, xy);
            lx = list_x(xy);
            ly = xy[1];
            if (rec->highlight < SELECT_ANGLE) {
                pp_text_shadow_set(text_801146BC.menu_shadow_a, text_801146BC.menu_shadow_b);
                colour(1);
            } else {
                pp_text_shadow_set(text_801146BC.menu_shadow_a, text_801146BC.menu_shadow_b);
                colour(0x16);
            }
            text_at(lx, ly, str_tab(0x56, (u32)k));
            if (k == 1) {
                const u8 *s;
                s32 race;

                project(&fe_ovl_cir_models[ROW_ANCHOR_RACE].x, xy);
                lx = list_x(xy);
                race = fe_ovl_803B9A84.cir_screen_race;
                ly = xy[1];
                if (progress[9] == race) {
                    s = txt(0x2C0);
                } else {
                    nat_sprintf((char *)buf, "%s%d", (const char *)txt(0x148), (int)(race + 1));
                    s = buf;
                }
                text_at(lx, ly, s);
            }
            if (k == 2) {
                project(&fe_ovl_cir_models[ROW_ANCHOR_KIND].x, xy);
                ly = xy[1];
                lx = list_x(xy);
                text_at(lx, ly, str_tab(0x58, circuit_kind));
            }
        }
        screen_fade_set(-1.0f);
        if (spin != 0) {
            /* circuit complete */
            s32 w, s5;

            mode(0, 3);
            font(0xB);
            colour(1);
            nat_sprintf((char *)buf, "%s %s", (const char *)circuit_name(progress), (const char *)txt(0x130));
            w = width(buf) < 0x14 ? 0x14 : (s16)width(buf);
            text_at(centre_x(buf, SCREEN_CENTRE), 0x99, buf);
            s5 = line_h() + 0x99;
            s5 += line_h();
            pp_text_strcpy(buf, txt(0x138));
            pp_text_strcat(buf, nat_str_entry(lang_text.strings, 4u * (u32)gShadowTextureId[0].place + 4u * nat_be16(lang_text.header, 0x6C)));
            pp_text_strcat(buf, (const u8 *)" ");
            pp_text_strcat(buf, txt(0x204));
            w = max_w(w, buf);
            s5 = msg_line(buf, s5);
            w = (s16)w;
            fe_cir_str_908(buf, 0);
            w = max_w(w, buf);
            s5 = msg_line(buf, s5);
            msg_box(w, 0x95, s5);
        } else if (row == 2) {
            /* points needed */
            s32 w, h, s5, t1;
            u32 kind, t0;

            mode(0, 3);
            font(0xB);
            colour(1);
            nat_sprintf((char *)buf, "%s %s", (const char *)str_tab(0x58, circuit_kind), (const char *)txt(0xA8));
            w = width(buf) < 0x14 ? 0x14 : (s16)width(buf);
            text_at(centre_x(buf, SCREEN_CENTRE), 0x81, buf);
            h = line_h();
            kind = circuit_kind;
            t1 = NAT_AT(circuit_mode, kind).track_count;
            s5 = h + 0x81;
            if (unk_80156994 == 0 && !(t1 < 5))
                t1 = 5;
            t0 = kind == 3 ? 4 : 2;
            nat_sprintf((char *)buf, "%d %s", (int)(t0 * (u32)t1), (const char *)txt(0x11C));
            w = max_w(w, buf);
            s5 = msg_line(buf, s5);
            msg_box(w, 0x7D, s5);
        } else if (kind1 == 0) {
            box_at(-0x14, 0x64, -0xA, 0x78);
        } else {
            /* circuit kind info */
            mode(0, 3);
            font(0xB);
            colour(1);
            if (row == 1) {
                mode(0, 3);
                fe_cir_standings();
                if (box != NULL)
                    box_at(0xC, 0x7D, 0x134, 0xCD);
            } else {
                s32 w, s5;

                if (kind0 != 0) {
                    nat_sprintf((char *)buf, "%s %s", (const char *)circuit_name(progress), (const char *)txt(0x10C));
                    w = width(buf) < 0x14 ? 0x14 : (s16)width(buf);
                    text_at(centre_x(buf, SCREEN_CENTRE), 0x81, buf);
                    s5 = line_h() + 0x81;
                    w = (s16)w;
                    fe_cir_str_ae0(buf);
                    w = max_w(w, buf);
                    s5 = msg_line(buf, s5);
                    w = (s16)w;
                    fe_cir_str_a28(buf);
                    w = max_w(w, buf);
                    s5 = msg_line(buf, s5);
                } else {
                    nat_sprintf((char *)buf, "%s %s", (const char *)circuit_name(progress), (const char *)txt(0x130));
                    w = width(buf) < 0x14 ? 0x14 : (s16)width(buf);
                    text_at(centre_x(buf, SCREEN_CENTRE), 0x81, buf);
                    s5 = line_h() + 0x81;
                }
                s5 += line_h();
                fe_cir_str_988(buf, 0);
                w = max_w(w, buf);
                s5 = msg_line(buf, s5);
                w = (s16)w;
                fe_cir_str_908(buf, 0);
                w = max_w(w, buf);
                s5 = msg_line(buf, s5);
                msg_box(w, 0x7D, s5);
            }
        }
    }
    mode(0, 3);
    pp_text_depth_set(-1.0f);
    return 1;
}

/*
 * fe_cir_standings: the circuit standings (fe_cir_draw while row == 1). Font 10, colour 1, the glyph height; then the six circuit records gShadowTextureId[k]:
 * place p = the record's place when the progress record's race equals the race of the screen, else the per-race place of that race (p >= 6: the "no result"
 * text centred at y 0xA5 in font 10 / colour 1, and the function ends). Column x0 = p < 3 ? 0x10 : 0xA0, row y = (p % 3) 24 + 0x81; colour 0x11 for a human
 * player (k < num_humans) else 1, font 5, "p + 1" at (centred on x0 + 6, y + 1); font 11, the name (the profile's name for a human, else the driver's name from
 * the table of names) clipped to 0x78 at (x0 + 15, y + 2); the points (the record's total, or the points of that race) with the points text at (x0 + 15, y + 11).
 */
void fe_cir_standings(void)
{
    const s8 *progress = (const s8 *)prog;
    u8 name[32];
    u8 number[64];
    s32 k;

    font(0xA);
    colour(1);
    pp_text_glyph_height();
    for (k = 0; k < STANDINGS_ROWS; k++) {
        const gShadowTextureId_t *rec = &gShadowTextureId[k];
        s32 race = fe_ovl_803B9A84.cir_screen_race;
        s32 p, x0, x, y, x1;
        u32 pts;

        if (progress[9] == race) {
            p = rec->place;
        } else {
            p = NAT_AT(rec->races, race);
            if (!(p < 6)) {
                font(0xA);
                colour(1);
                x = centre_x(txt(0x144), 0xA0);
                text_at(x, 0xA5, txt(0x144));
                return;
            }
        }
        x0 = p < 3 ? 0x10 : 0xA0;
        colour(k < num_humans ? 0x11 : 1);
        font(5);
        nat_sprintf((char *)number, "%d", (int)(p + 1));
        x = centre_x(number, x0 + 6);
        y = p % 3 * 24 + 0x81;
        text_at(x, y + 1, number);
        font(0xB);
        if (k < num_humans)
            pp_text_strcpy(name, NAT_AT(players, k).handle_48->object->name);
        else
            pp_text_strcpy(name, (const u8 *)nat_map_host(NAT_AT(gPlayerInputEnabled, rec->id_vj_id)));
        x1 = (s16)(x0 + 0xF);
        pp_text_draw_fitted((s16)x1, (s16)(y + 2), 0x78, name);
        race = fe_ovl_803B9A84.cir_screen_race;
        pts = progress[9] == race ? rec->h2 : NAT_AT(rec->points, race);
        nat_sprintf((char *)number, "%d ", (int)pts);
        pp_text_strcat(number, txt(0x208));
        text_at(x1, y + 0xB, number);
    }
}

static PPRet t_draw(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    r.i = (u32)fe_cir_draw(a[0].v.i);
    return r;
}
static PPRet t_stand(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    (void)a;
    fe_cir_standings();
    return r;
}
static const PPPortInfo c_5948 = { "fe_cir_draw", 0x803A5948u, "i", 'i', 32, t_draw, 'A' };
static const PPPortInfo c_5658 = { "fe_cir_standings", 0x803A5658u, "", 'v', 32, t_stand, 'A' };
const PPPortInfo *const fe10_ptcird_entries[] = { &c_5948, &c_5658, NULL };
