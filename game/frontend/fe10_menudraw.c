/*
 * fe10_menudraw — draw callbacks of the CHEATS, SELECT MODE and players screens.
 *
 * fe_md_cheats_draw draws the cheat list, fe_md_mode_draw the SELECT MODE screen, fe_md_players_draw the players screen; fe_md_panel, fe_md_wait, fe_md_name and fe_md_car_panel are the players screen's
 * panel pieces. The drawing uses the text primitives of the main image (text layer begin and end, colour, style, mode, aligned print, sprintf, line height) with strings, tables and float constants read from the overlay data.
 *
 * ROM: 0x803A5358 (768 bytes)  fe_md_cheats_draw
 * ROM: 0x803A6B50 (964 bytes)  fe_md_mode_draw
 * ROM: 0x803A9EEC (1260 bytes)  fe_md_players_draw
 * ROM: 0x803A7B58 (3196 bytes)  fe_md_panel
 * ROM: 0x803A87D4 (920 bytes)  fe_md_wait
 * ROM: 0x803A8B74 (1300 bytes)  fe_md_name
 * ROM: 0x803A9088 (3668 bytes)  fe_md_9088 (fe_md_car_panel)
 *
 * Native: the UI walker's element is a Blit (unused by these callbacks). The cheat list is the cheats screen's value members (cheat_value), cheat_revealed and the cursor cs_sel, its strings entries
 * of the language tables; the SELECT MODE rows are mode_records and the cursor mode_sel; a player's SELECT PLAYERS screen is 22 rows of players_panels (kind, tilt angle, position, fade), the layout of
 * its panel a record of players_layout, the per-player state the players_* arrays (box, sub-state, cursor row, pad, profile cursor, name being typed, dialog flags). The rows a player picks from are the
 * tree of profile slots whose root is players_profile[p] (ProfileSlot.link the larger side, .left the smaller; the node's note names the pad the profile was saved on) and, beyond it, the profile list
 * (the head record ghost_refs_a, shared with the ghost list). Text goes through the typed text callees: a string is a `const u8 *` (language table entry, pool entry or profile name), the
 * format strings are entries of mode_select_text, players_text and cir_text[0x17], the sprintf arguments RdlArg. fe_md_name takes the player as its argument (the original reads the word at
 * its caller's stack pointer); fe_md_players_draw's other callees are called directly.
 *
 * dc-direct: 0x80399394=boot/boot_mode.c, 0x80395E24=boot/boot_players.c, 0x80396F44=boot/boot_players.c, 0x80396EE8=boot/boot_players.c, 0x800B39BC=frontend/ui_box_move.c, 0x800B3F00=objects/text_glyph_height.c, 0x800B3F50=frontend/text_line_height.c, 0x800B3FA4=frontend/text_width.c, 0x800B7170=audio/text_right_align_x.c, 0x800B71A0=audio/text_center_x.c, 0x800B71D4=frontend/text_draw.c, 0x800B74A0=frontend/text_color_set.c, 0x800BDEBC=camera/text_wrap_line_count.c, 0x800BE078=camera/text_draw_wrapped.c, 0x800BE9A0=audio/text_draw_fitted.c, 0x800ED764=modes/text_char_spacing_set.c, 0x800B669C=frontend/text_mode_set.c, 0x800ED66C=render/screen_fade_set.c, 0x800F6928=render/screen_dim_curve_set.c, 0x800B65B4=frontend/text_depth_set.c, 0x800B42F0=frontend/font_size_set.c, 0x800BEA3C=frontend/text_shadow_set.c, 0x800B4360=render/rdl_text_sprintf.c
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"

/* callee ports: the native functions of their files, called directly */
void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);
void screen_fade_set(f32 amount);
void screen_dim_curve_set(f32 value);
s16 text_wrap_line_count(s16 width, const u8 *text);
void pp_ui_box_move_record(const UiBox *box, s32 x1, s32 y1, s32 x2, s32 y2);    /* ui_box_move.c */
u8 pp_text_glyph_height(void);
s16 pp_text_line_height(void);
s32 pp_text_width(const u8 *str, s16 maxlen);
s16 pp_text_right_align_x(const u8 *str, s16 x);
s16 pp_text_center_x(const u8 *str, s16 x);
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);
void pp_text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src);
void pp_text_char_spacing_set(s16 a);
void pp_text_mode_set(u32 first, u32 second);
void pp_text_shadow_set(u32 first, u32 second);
s32 pp_font_size_set(s32 sel);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
/* the screens' other functions (boot_mode.c, boot_players.c) */
s32 fe_mode_enabled(s32 item);
s32 fe_players_car_taken(const ProfileRef *obj, s32 p);
s32 fe_players_other_in_name(s32 p);
s32 fe_players_other_in_car(s32 p);

#define ARG_INT(v) { 'i', { .i = (s32)(v) } }
#define ARG_STR(s) { 'p', { .p = (s) } }
#define ARG_END { 0, { .i = 0 } }

#define ROWS_PER_PLAYER 22          /* the rows of players_panels a player owns */
#define PLAYER_ROWS 14              /* the option rows (the first rows of the player's block) */
#define ROW_VALUE_A 14              /* the two value rows and the title row after the option rows */
#define ROW_VALUE_B 15
#define ROW_TITLE 16
#define ROW_FLAGS_PER_PLAYER 14
#define NAME_TEXT_SIZE 13           /* a player's name being typed, and the text of the dialog */
#define CHEAT_COUNT 21
#define SLOT_NAME_LIMIT (-1)        /* text_width / text_draw_fitted: no limit */

/* offsets in mode_select_text (the SELECT MODE screen's player count lines) and players_text */
#define TEXT_ONE_PLAYER 0x0
#define TEXT_PLAYERS 0x8
#define TEXT_PANEL_TITLE 0x0
#define TEXT_GHOST_DIALOG 0x8
#define TEXT_TITLE_PANEL 0x10
#define TEXT_LABEL_PANEL 0x18
#define TEXT_TITLE_WAIT 0x24
#define TEXT_LABEL_WAIT 0x2C
/* offsets in players_name_keys: the three keys under the character grid (cursor -3, -2, -1) */
#define KEY_FIRST 0x8
#define KEY_SECOND 0x0
#define KEY_THIRD 0x4

/* the string the entry at byte offset off of the language string table names */
static const u8 *lang_str(u32 off)
{
    return nat_str_entry(lang_text.strs, off);
}

/* string `k` of the menu table whose first index is the halfword at byte offset idx of the language header */
static const u8 *menu_str(u32 idx, s32 k)
{
    return nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, idx) * 4u + (u32)k * 4u);
}

static void select_font(s32 size)
{
    pp_font_size_set(size);
}

static void style(s32 s)
{
    pp_text_color_set(s);
}

static void put(s32 x, s32 y, const u8 *str)
{
    pp_text_draw((s16)x, (s16)y, str);
}

static s32 align_center(const u8 *str, s32 x)
{
    return (s16)pp_text_center_x(str, (s16)x);
}

/* the text shadow pair of the menu text */
static void shadow(void)
{
    pp_text_shadow_set(text_defaults.menu_shadow_a, text_defaults.menu_shadow_b);
}

/* the menu value of cheat item k (items 14 to 16 are the cheat_all* words, the rest members of cheats) */
static s16 cheat_value(s32 k)
{
    switch (nat_index(k, CHEAT_COUNT, __LINE__)) {
    case 0: return cheats.tail_lock_value;
    case 1: return cheats.cone_mines_value;
    case 2: return cheats.car_mines_value;
    case 3: return cheats.track_orientation_value;
    case 4: return cheats.auto_abort_value;
    case 5: return cheats.super_speed_value;
    case 6: return cheats.invincible_value;
    case 7: return cheats.invisible_car_value;
    case 8: return cheats.invisible_track_value;
    case 9: return cheats.brakes_value;
    case 10: return cheats.super_tires_value;
    case 11: return cheats.mass_value;
    case 12: return cheats.suicide_mode_value;
    case 13: return cheats.battle_paint_shop_value;
    case 14: return cheat_allcars;
    case 15: return cheat_alltracks;
    case 16: return cheat_allparts;
    case 17: return cheats.resurrect_in_place_value;
    case 18: return cheats.frame_scale_value;
    case 19: return cheats.tire_scaling_value;
    default: return cheats.fog_color_value;
    }
}

/* ---- 0x803A5358 CHEATS draw ------------------------------------------------ */
s32 fe_md_cheats_draw(Blit *element)
{
    const u8 *title;
    s32 x, h, y, row;
    s32 selected;

    (void)element;
    pp_text_depth_set(0.0f);
    select_font(0xA);
    style(0xC);
    title = lang_str(0xD8);
    x = align_center(title, 0x97);
    h = 0x12 - pp_text_glyph_height();
    put(x, h / 2 + 6, title);
    select_font(0xC);
    y = 0x2F;
    selected = cs_sel;
    for (row = 0; row != 13; row++) {
        u8 text[0x18];
        const u8 *val;
        const u8 *name;
        u32 id;
        s32 it = row + selected - 6;
        s32 up;
        s32 c, st;
        s32 revealed;

        if (it < 0)
            it += CHEAT_COUNT;
        else if (it >= CHEAT_COUNT)
            it -= CHEAT_COUNT;
        id = nat_be16(lang_text.data4, 2u * nat_be16(lang_text.data3, 0) + 2u * (u32)it);
        if (it == 0x12) {
            const RdlArg args[] = { ARG_INT(cheat_frame_scale), ARG_END };

            memset(text, 0, sizeof text);
            pp_text_sprintf(text, &cir_text[0x17], args);
            val = text;
        } else {
            s32 v = cheat_value(it);

            val = nat_str_entry(lang_text.ptrs5, (u32)v * 4u + id * 4u + 4u);
        }
        name = nat_str_entry(lang_text.ptrs5, id * 4u);
        select_font(it == selected ? 0xB : 0xC);
        style(it == selected ? 0x16 : 1);
        x = (s16)pp_text_right_align_x(name, 0x96);
        up = it == selected ? 1 : 0;
        put(x, y - up, name);
        revealed = NAT_AT(cheat_revealed, it);
        c = 0xC;
        if (revealed != 0 && it == selected)
            c = 0xB;
        select_font(c);
        st = 4;
        if (revealed != 0)
            st = it == selected ? 0xB : 1;
        style(st);
        up = 0;
        if (revealed != 0 && it == selected)
            up = 1;
        put(0xA6, y - up, val);
        y += pp_text_line_height();
    }
    pp_text_depth_set(-1.0f);
    return 1;
}

/* ---- 0x803A6B50 SELECT MODE draw ------------------------------------------ */
s32 fe_md_mode_draw(Blit *element)
{
    s32 x = 0xA0, y = 0xA;
    s32 tx;
    s32 players;
    s32 row;
    s16 xy[2];
    u8 count_text[0x34];
    const u8 *title;

    (void)element;
    pp_text_depth_set(0.0f);
    select_font(0xD);
    style(1);
    if ((s32)mode_active == 1) {
        pp_text_mode_set(0, 1);
        title_pos_calc(0, &mode_records[12].xf.pos_x, views[0].orientation, NULL, xy);
        x = xy[0];
        y = xy[1];
    }
    title = lang_str(0xA0);
    tx = align_center(title, x);
    put(tx, y, title);
    y = (s16)(y + 2 * pp_text_line_height());
    players = num_humans;
    memset(count_text, 0, sizeof count_text);
    if (players == 1) {
        const RdlArg args[] = { ARG_INT(players), ARG_STR(lang_str(0x74)), ARG_END };

        pp_text_sprintf(count_text, &mode_select_text[TEXT_ONE_PLAYER], args);
    } else {
        const RdlArg args[] = { ARG_INT(players), ARG_STR(menu_str(0x28, 0)), ARG_END };

        pp_text_sprintf(count_text, &mode_select_text[TEXT_PLAYERS], args);
    }
    style(0xA);
    y = (s16)(y + 2 * pp_text_line_height());
    select_font(0xA);
    for (row = 0; row != 7; row++) {
        if (fe_mode_enabled(row) == 0)
            continue;
        style(row == (s32)mode_sel ? 0x16 : 1);
        if ((s32)mode_active == 1) {
            const ModeRecord *rec = &mode_records[row];
            f32 highlight = rec->highlight;

            if (mode_select_window[0] < highlight) {
                if (highlight < mode_select_window[1])
                    continue;
            }
            if (mode_select_window[2] < highlight && highlight < mode_select_window[3])
                screen_fade_set(128.0f);
            else
                screen_fade_set(-1.0f);
            if (rec->highlight < mode_select_window[4]) {
                shadow();
                style(1);
            } else {
                shadow();
                style(0x16);
            }
            title_pos_calc(0, &rec->xf.pos_x, views[0].orientation, NULL, xy);
            x = (s16)(xy[0] - 0x2D);
            y = xy[1];
        }
        put(x, y, menu_str(0x2C, row));
        y = (s16)(y + pp_text_line_height());
    }
    pp_text_mode_set(0, 3);
    screen_fade_set(-1.0f);
    shadow();
    pp_text_depth_set(-1.0f);
    return 1;
}

/* trunc((f32)x - ((k * scale) * ratio) / players_layout.depth) */
static s32 trunc_off(s32 x, f32 k, f32 scale, f32 ratio)
{
    f32 a = k * scale;
    f32 b = a * ratio;
    f32 q = b / players_layout.depth;

    return pp_f2i_s32((f32)x - q);
}

/* the node of the profile list that holds the player's pick on pad `pad`: the profile-slot search of rows 3..10 (the player's tree root head, then the profile list ghost_refs_a:
 * first / last end, link or left side): first the tree below head (right side, left side when row < sel), nodes whose note's pad equals `pad`; the k-th match (k = |row - sel|) wins; then the
 * profile list (sel < row or pad status < 8: from the first entry along the link, else from the last along left) with the distance row - (3 or 10) and the counter continued (and bumped on every compare) */
static ProfileRef *profile_search(ProfileRef *head, s32 row, s32 sel, s32 pad, s32 status)
{
    ProfileRef *node = head;
    ProfileSlot *slot_rec;
    s32 seen = 0;

    if (node != NULL) {
        slot_rec = node->slot;
        for (;;) {
            s32 lt = row < sel;
            PakNoteHandle *handle = slot_rec->note;

            if (handle != NULL) {
                PakNote *m = handle->note;

                if ((s32)m->port == pad) {
                    s32 d = row - sel;

                    if (d < 0)
                        d = -d;
                    if (d == seen)
                        break;
                    seen++;
                }
            }
            node = lt ? slot_rec->left : slot_rec->link;
            if (node == NULL)
                break;
            slot_rec = node->slot;
        }
    }
    if (node != NULL)
        return node;
    if (sel < row || status < 8)
        node = (ProfileRef *)ghost_refs_a.first;
    else
        node = (ProfileRef *)ghost_refs_a.last;
    if (node == NULL)
        return NULL;
    slot_rec = node->slot;
    for (;;) {
        PakNoteHandle *handle = slot_rec->note;

        if (handle != NULL) {
            PakNote *m = handle->note;

            if ((s32)m->port == pad) {
                s32 base = sel < row || status < 8 ? 3 : 0xA;
                s32 d;
                s32 hit;

                if (row - base >= 0)
                    d = row - base;
                else
                    d = -(row - base);
                hit = d == seen;
                seen++;
                if (hit)
                    break;
            }
        }
        if (sel < row || status < 8)
            node = slot_rec->link;
        else
            node = slot_rec->left;
        if (node == NULL)
            break;
        slot_rec = node->slot;
    }
    return node;
}

/* the name of the profile a list node holds */
static const u8 *profile_name(const ProfileRef *node)
{
    return node->slot->name;
}

/* the name of the profile of player p: the handle the player holds, else the default profile of the pad */
static const u8 *player_profile_name(s32 p)
{
    const default_car_t *handle = NAT_AT(players, p).profile;

    if (handle != NULL)
        return handle->object->name;
    return NAT_AT(default_car, p).object->name;
}

/* the layout record of player p for the current player count */
static const PlayersLayout *layout_of(s32 p)
{
    return &NAT_AT(players_row_layouts, (num_humans - 1) * 4 + p);
}

/* the width the profile names of the rows are fitted to */
static s32 name_fit_width(s32 players)
{
    if (players == 1)
        return 0x62;
    return (s16)(players == 2 ? 0x46 : 0x37);
}

/* ---- 0x803A7B58 the player panel (frame 0xB0) ---------------------- */
static void fe_md_panel(s32 p)
{
    f32 layout_scale = players_layout.scale;
    ResultsRow *rows = NAT_AT(players_panels, p).rows;
    const f32 *view = NAT_AT(views, p).orientation;
    s32 *cursor = &NAT_AT(cursor_row, p);
    u8 title_text[0x18];
    s16 xy[2];
    s32 n, anchor_x, anchor_y, name_x = 0, w, row, cur_row;
    f32 highlight_limit, hide_max, hide_min, focal;
    const u8 *text = NULL;
    const s8 *pad = &NAT_AT(player_pad, p);
    const s8 *status = &NAT_AT(pad_profiles, p);

    if (!(num_humans < 2))
        layout_scale = layout_scale * 0.5f;
    pp_ui_box_move_record(NAT_AT(players_boxes, p).box, -0x14, 0, -0xA, 0xA);
    n = num_humans;
    if (n == 1)
        select_font(0xD);
    else if (n == 2)
        select_font(0xB);
    else
        select_font(0xC);
    {
        const RdlArg args[] = { ARG_STR(lang_str(0x74)), ARG_INT(p + 1), ARG_END };

        memset(title_text, 0, sizeof title_text);
        pp_text_sprintf(title_text, &players_text[TEXT_PANEL_TITLE], args);
    }
    style(NAT_AT(player_text_colors, p));
    pp_text_mode_set(0, 1);
    title_pos_calc(p, rows[ROW_TITLE].pos, view, NULL, xy);
    anchor_x = xy[0];
    anchor_y = xy[1];
    screen_dim_curve_set(rows[ROW_TITLE].pos[2] - 10.0f);
    style(1);
    w = align_center(title_text, anchor_x);
    put(w, anchor_y, title_text);
    select_font(0xC);
    if (*cursor == 0) {
        f32 anchor[3];

        anchor[2] = rows[0].pos[2];
        anchor[0] = 0.0f;
        if (num_humans == 1)
            anchor[1] = 130.0f;
        else
            anchor[1] = 115.0f;
        title_pos_calc(p, anchor, view, NULL, xy);
        anchor_x = xy[0];
        anchor_y = xy[1];
        screen_dim_curve_set(anchor[2] - 10.0f);
        style(1);
        text = lang_str(0x17C);
        style(0x16);
        w = align_center(text, anchor_x);
        put(w, anchor_y, text);
    }
    (void)pp_text_line_height();
    if (num_humans == 1)
        select_font(0xA);
    else
        select_font(0xC);
    highlight_limit = players_window[0];
    hide_max = players_window[1];
    hide_min = players_window[2];
    focal = 300.0f;
    for (row = 0; row != PLAYER_ROWS; row++) {
        const ResultsRow *r = &rows[row];
        f32 angle = r->ang;
        u32 al;
        u32 kind;

        if (hide_min < angle) {
            if (angle < hide_max)
                continue;
        }
        al = r->alpha;
        if (al == 0)
            continue;
        screen_fade_set((f32)(s32)al);
        if (r->ang < highlight_limit) {
            shadow();
            style(1);
        } else {
            shadow();
            style(0x16);
        }
        screen_dim_curve_set(r->pos[2] - 10.0f);
        title_pos_calc(p, r->pos, view, NULL, xy);
        kind = (u32)r->kind;
        if (kind == 9)
            name_x = xy[0];
        else if (kind == 7)
            name_x = trunc_off(xy[0], 65.0f, layout_scale, focal);
        else
            name_x = trunc_off(xy[0], 45.0f, layout_scale, focal);
        anchor_y = xy[1];
        if (row == 1) {
            f32 a = 25.0f * layout_scale;
            f32 projected = a * focal;
            f32 q;

            title_pos_calc(p, rows[ROW_VALUE_B].pos, view, NULL, xy);
            q = projected / players_layout.depth;
            anchor_x = pp_f2i_s32((f32)xy[0] - q);
        }
        if (row < 4)
            text = menu_str(0x2A, row);
        else if (row < 0xB)
            text = menu_str(0x2A, 3);
        else
            text = menu_str(0x2A, row - 7);
        if (row == 0) {
            if (row == *cursor)
                style(NAT_AT(confirmed, p) != 0 ? 1 : 0x16);
            else
                style(1);
            put(name_x, anchor_y, text);
        } else if (row == 1) {
            s32 value_x = (s16)anchor_x;
            s32 y;

            style(*cursor == 1 ? 0x16 : 1);
            y = (s16)anchor_y;
            put(name_x, y, text);
            text = (const u8 *)nat_map_host(NAT_AT(ui_word_table, (s32)*pad));
            put(value_x, y, text);
        } else if (row == 2) {
            s32 b = *status;

            switch ((u32)(b + 5) < 6 ? b + 5 : -1) {   /* jump table */
            case 0: text = lang_str(0x284); break;
            case 1: text = lang_str(0x294); break;
            case 2: text = lang_str(0x2A4); break;
            case 3: text = lang_str(0x298); break;
            case 4: text = lang_str(0x2A0); break;
            case 5: text = lang_str(0x250); break;
            default: break;
            }
            if (NAT_AT(pad_busy, (s32)*pad) != 0)
                text = lang_str(0x284);
            style(0);
            w = align_center(text, name_x);
            put(w, anchor_y, text);
        } else if (row < 0xB) {
            ProfileRef *head = NAT_AT(players_profile, p).slot;
            ProfileRef *node = profile_search(head, row, *cursor, *pad, *status);

            if (node != NULL) {
                s32 np = num_humans;
                const u8 *str = profile_name(node);
                s32 wd = name_fit_width(np);
                u32 r2 = (u32)pp_text_width(str, (s16)SLOT_NAME_LIMIT);

                if ((u32)wd < r2)
                    pp_text_char_spacing_set(0);
                if (row == *cursor && node == head) {
                    style(NAT_AT(confirmed, p) != 0 ? 1 : 0x16);
                } else {
                    style(1);
                    if (fe_players_car_taken(node, p) != 0)
                        style(0);
                }
                pp_text_draw_fitted((s16)name_x, (s16)anchor_y, (s16)wd, str);
                pp_text_char_spacing_set(-1);
            }
        } else {
            style(row == *cursor ? 0x16 : 1);
            if (row == 0xB) {
                if (fe_players_other_in_name(p) != 0)
                    style(0);
            } else if (row == 0xC) {
                if (fe_players_other_in_car(p) != 0)
                    style(0);
            }
            put(name_x, anchor_y, text);
        }
        (void)pp_text_line_height();
    }
    cur_row = *cursor;
    if (cur_row == 0 || (cur_row >= 3 && cur_row < 0xB)) {
        f32 a = 45.0f * layout_scale;
        f32 projected = a * 300.0f;
        const s8 *changed = &NAT_AT(confirmed, p);
        const ResultsRow *value_row = &rows[ROW_VALUE_A];
        f32 q;
        f32 angle;
        int draw;

        title_pos_calc(p, value_row->pos, view, NULL, xy);
        q = projected / players_layout.depth;
        anchor_y = xy[1];
        anchor_x = pp_f2i_s32((f32)xy[0] - q);
        style(*changed == 1 ? 0x16 : 1);
        angle = value_row->ang;
        if (angle <= hide_min)
            draw = 1;
        else
            draw = hide_max <= angle;
        if (draw) {
            u32 al = value_row->alpha;

            if (al != 0) {
                screen_fade_set((f32)(s32)al);
                if (value_row->ang < highlight_limit) {
                    shadow();
                    style(1);
                } else {
                    shadow();
                    style(0x16);
                }
                put(anchor_x, anchor_y, lang_str(0xCC));
            }
        }
    }
    pp_text_mode_set(0, 3);
    screen_fade_set(-1.0f);
    pp_text_depth_set(0.0f);
}

/* ---- 0x803A87D4 the wait panel (frame 0x58) ------------------------ */
static void fe_md_wait(s32 p)
{
    const PlayersLayout *layout;
    const f32 *view = NAT_AT(views, p).orientation;
    const ResultsRow *title_row = &NAT_AT(players_panels, p).rows[ROW_TITLE];
    s16 xy[2];
    const u8 *text;
    s32 x, y, x16, y0, w, wd, n, count = 0, other = 0, i, cx, lh, h;
    f32 d;
    u32 r;

    select_font(num_humans < 2 ? 0xD : 0xB);
    text = player_profile_name(p);
    style(NAT_AT(player_text_colors, p));
    pp_text_mode_set(1, 1);
    title_pos_calc(p, title_row->pos, view, NULL, xy);
    d = title_row->pos[2] - 10.0f;
    x = xy[0];
    y = xy[1];
    screen_dim_curve_set(d);
    style(1);
    x16 = (s16)x;
    pp_text_draw_fitted((s16)x16, (s16)y, 0x45, text);
    y = y + 2 * pp_text_line_height();
    y0 = (s16)(y - 4);
    pp_text_mode_set(0, 3);
    screen_dim_curve_set(0.0f);
    text = lang_str(0x25C);
    style(1);
    w = align_center(text, x16);
    put(w, y, text);
    wd = (s16)pp_text_width(text, (s16)SLOT_NAME_LIMIT);
    y = y + pp_text_line_height();
    n = num_humans;
    for (i = 0; i < n; i++) {
        if (i == p)
            continue;
        if (NAT_AT(player_substate, i) == 1)
            continue;
        other = i;
        count++;
    }
    if (count == 1) {
        style(NAT_AT(player_text_colors, other));
        text = player_profile_name(other);
    } else {
        text = lang_str(0x7C);
    }
    w = align_center(text, x16);
    put(w, y, text);
    r = (u32)pp_text_width(text, (s16)SLOT_NAME_LIMIT);
    if ((u32)wd < r)
        wd = (s16)pp_text_width(text, (s16)SLOT_NAME_LIMIT);
    layout = &NAT_AT(players_row_layouts, (num_humans - 1) * 4 + p);
    cx = layout->x;
    lh = pp_text_line_height();
    h = wd / 2;
    pp_ui_box_move_record(NAT_AT(players_boxes, p).box, cx - h - 4, y0, cx + h + 4, 2 * lh + y0 + 8);
}

/* ---- 0x803A8B74 the name entry (frame 0x58) ---- */
static void fe_md_name(s32 p)
{
    const f32 *view = NAT_AT(views, p).orientation;
    const ResultsRow *title_row = &NAT_AT(players_panels, p).rows[ROW_TITLE];
    const s16 *cursor = &NAT_AT(name_key, p);
    const PlayersLayout *layout;
    s16 xy[2];
    s16 box_top = 0;
    u8 one[2] = { 0, 0 };
    s32 x, y, wd, n, rx, ry, y16, i, nx, w, bx;
    f32 d;

    select_font(num_humans < 2 ? 0xD : 0xB);
    pp_text_mode_set(1, 1);
    title_pos_calc(p, title_row->pos, view, NULL, xy);
    d = title_row->pos[2] - 10.0f;
    x = xy[0];
    y = xy[1];
    screen_dim_curve_set(d);
    style(0x16);
    wd = num_humans == 1 ? 0x96 : 0x45;
    pp_text_draw_fitted((s16)x, (s16)y, (s16)wd, &NAT_AT(players_name_text, NAME_TEXT_SIZE * p));
    pp_text_mode_set(0, 1);
    select_font(0xB);
    screen_dim_curve_set(0.0f);
    pp_text_mode_set(0, 3);
    n = num_humans;
    layout = layout_of(p);
    ry = layout->y;
    rx = layout->x;
    ry += 0x20;
    if (!(n < 2))
        ry -= 0x1A;
    if (n == 1) {
        const u8 *prompt = lang_str(0x258);

        box_top = (s16)(ry - 4);
        style(1);
        w = align_center(prompt, rx);
        put(w, ry, prompt);
    }
    select_font(0xC);
    n = num_humans;
    layout = layout_of(p);
    rx = layout->x - 0x30;
    ry = layout->y + 0x2E;
    if (!(n < 2)) {
        ry -= 0x1A;
        box_top = (s16)(ry - 4);
    }
    y16 = (s16)ry;
    i = 0;
    do {
        s32 c = *cursor;

        one[0] = name_entry_charset.charset[i];
        style(i == c ? 0x16 : 1);
        w = align_center(one, rx);
        put(w, y16, one);
        nx = i + 1;
        rx += 0xC;
        if (nx % 9 == 0) {
            ry += 0xA;
            rx = layout_of(p)->x - 0x30;
            y16 = (s16)ry;
        }
        i = nx;
    } while (nx != 0x36);
    bx = layout_of(p)->x;
    rx = bx - 0x24;
    style(*cursor == -3 ? 0x16 : 0x10);
    w = align_center(&players_name_keys[KEY_FIRST], rx);
    put(w, y16, &players_name_keys[KEY_FIRST]);
    rx += 0x24;
    style(*cursor == -2 ? 0x16 : 0x10);
    w = align_center(&players_name_keys[KEY_SECOND], rx);
    put(w, y16, &players_name_keys[KEY_SECOND]);
    rx += 0x24;
    style(*cursor == -1 ? 0x16 : 0x10);
    w = align_center(&players_name_keys[KEY_THIRD], rx);
    put(w, y16, &players_name_keys[KEY_THIRD]);
    bx = layout_of(p)->x;
    ry += 0xA;
    pp_ui_box_move_record(NAT_AT(players_boxes, p).box, bx - 0x38, box_top, bx + 0x38, ry + 4);
}

/* ---- 0x803A9088 the car / ghost panel (frame 0x110) ---------------- */
static void fe_md_car_panel(s32 p)
{
    s32 n = num_humans;
    f32 layout_scale = players_layout.scale;
    ResultsRow *rows = NAT_AT(players_panels, p).rows;
    const f32 *view = NAT_AT(views, p).orientation;
    const ResultsRow *title_row = &rows[ROW_TITLE];
    const PlayersLayout *layout;
    u8 text[0x90];
    s16 xy[2];
    const u8 *line_text;
    s32 anchor_x, anchor_y, left_x, w;

    if (!(n < 2))
        layout_scale = layout_scale * 0.5f;
    select_font(n < 2 ? 0xD : 0xC);
    line_text = lang_str(0x230);
    style(NAT_AT(player_text_colors, p));
    pp_text_mode_set(0, 1);
    title_pos_calc(p, title_row->pos, view, NULL, xy);
    anchor_x = xy[0];
    anchor_y = xy[1];
    screen_dim_curve_set(title_row->pos[2] - 10.0f);
    style(1);
    left_x = (s16)anchor_x;
    w = align_center(line_text, left_x);
    put(w, anchor_y, line_text);
    anchor_y = anchor_y + pp_text_line_height();
    select_font(num_humans < 2 ? 0xA : 0xC);
    if (NAT_AT(name_pending, p) == 1 || NAT_AT(dialog_open, p) == 1) {
        int ghost = NAT_AT(name_pending, p) == 1;
        const u8 *typed = &NAT_AT(players_dialog_text, NAME_TEXT_SIZE * p);
        s32 box_top, bh, lines, lh, h;

        pp_text_mode_set(0, 3);
        screen_dim_curve_set(0.0f);
        anchor_y = anchor_y + pp_text_line_height();
        box_top = (s16)(anchor_y - 4);
        memset(text, 0, sizeof text);
        if (ghost) {
            const RdlArg args[] = { ARG_STR(lang_str(0x234)), ARG_STR(typed), ARG_STR(lang_str(0x238)), ARG_END };

            pp_text_sprintf(text, &players_text[TEXT_GHOST_DIALOG], args);
        } else {
            const RdlArg args[] = { ARG_STR(typed), ARG_END };

            pp_text_sprintf(text, lang_str(0x244), args);
        }
        style(1);
        pp_text_mode_set(1, 3);
        layout = layout_of(p);
        bh = (s16)(layout->height + layout->y - anchor_y);
        pp_text_draw_wrapped((s16)left_x, (s16)anchor_y, (s16)layout->width, (s16)bh, -1, 0, text);
        pp_text_mode_set(0, 3);
        layout = layout_of(p);
        lines = (s16)text_wrap_line_count((s16)layout->width, text);
        lh = pp_text_line_height();
        if (ghost) {
            const u8 *answer_yes = menu_str(0x30, 0);
            const u8 *answer_no = menu_str(0x30, 1);
            s32 lx, yy;
            s32 chosen = NAT_AT(name_answer, p);

            anchor_y = anchor_y + (s32)((u32)lh * (u32)(lines + 1));
            line_text = answer_yes;
            style(chosen == 1 ? 0x16 : 1);
            lx = (s16)pp_text_right_align_x(line_text, (s16)(anchor_x - 5));
            yy = (s16)anchor_y;
            put(lx, yy, line_text);
            line_text = answer_no;
            style(chosen != 0 ? 1 : 0x16);
            put(anchor_x + 5, yy, line_text);
            anchor_y = anchor_y + pp_text_line_height();
        } else {
            anchor_y = anchor_y + (s32)((u32)lh * (u32)lines);
        }
        h = layout_of(p)->width / 2;
        pp_ui_box_move_record(NAT_AT(players_boxes, p).box, anchor_x - h - 4, box_top, h + anchor_x + 4, anchor_y + 4);
    } else {
        f32 highlight_limit, hide_max, hide_min, focal;
        const s8 *pad = &NAT_AT(player_pad, p);
        const s8 *status = &NAT_AT(pad_profiles, p);
        s32 name_x = 0, value_left_x = left_x, row;

        pp_ui_box_move_record(NAT_AT(players_boxes, p).box, -0x14, 0, -0xA, 0xA);
        highlight_limit = players_dialog_window[0];
        hide_max = players_dialog_window[1];
        hide_min = players_dialog_window[2];
        focal = 300.0f;
        for (row = 0; row != PLAYER_ROWS; row++) {
            const ResultsRow *r = &rows[row];
            f32 angle = r->ang;
            u32 al;
            u32 kind;

            if (hide_min < angle) {
                if (angle < hide_max)
                    continue;
            }
            al = r->alpha;
            if (al == 0)
                continue;
            screen_fade_set((f32)(s32)al);
            if (r->ang < highlight_limit) {
                shadow();
                style(1);
            } else {
                shadow();
                style(0x16);
            }
            screen_dim_curve_set(r->pos[2] - 10.0f);
            title_pos_calc(p, r->pos, view, NULL, xy);
            kind = (u32)r->kind;
            if (kind == 9)
                name_x = trunc_off(xy[0], 105.0f, layout_scale, focal);
            else if (kind == 7)
                name_x = trunc_off(xy[0], 65.0f, layout_scale, focal);
            else
                name_x = trunc_off(xy[0], 45.0f, layout_scale, focal);
            anchor_y = xy[1];
            if (row == 0 || (row >= 3 && row < 0xB)) {
                f32 a = 45.0f * layout_scale;
                f32 projected = a * focal;
                f32 q;

                title_pos_calc(p, rows[ROW_VALUE_A].pos, view, NULL, xy);
                q = projected / players_layout.depth;
                anchor_x = pp_f2i_s32((f32)xy[0] - q);
            } else if (row == 1) {
                f32 a = 25.0f * layout_scale;
                f32 projected = a * focal;
                f32 q;

                title_pos_calc(p, rows[ROW_VALUE_B].pos, view, NULL, xy);
                q = projected / players_layout.depth;
                anchor_x = pp_f2i_s32((f32)xy[0] - q);
            }
            if (row == 1) {
                s32 yy;

                value_left_x = (s16)anchor_x;
                style(NAT_AT(car_row, p) == 1 ? 0x16 : 1);
                yy = (s16)anchor_y;
                put(name_x, yy, menu_str(0x2A, row));
                line_text = (const u8 *)nat_map_host(NAT_AT(ui_word_table, (s32)*pad));
                put(value_left_x, yy, line_text);
            } else if (row == 2) {
                s32 b = *status;
                f32 a = 65.0f * layout_scale;
                f32 bb = a * focal;
                f32 projected_name = bb / players_layout.depth;

                switch ((u32)(b + 5) < 6 ? b + 5 : -1) {   /* jump table */
                case 0: line_text = lang_str(0x284); break;
                case 1: line_text = lang_str(0x294); break;
                case 2: line_text = lang_str(0x2A4); break;
                case 3: line_text = lang_str(0x298); break;
                case 4: line_text = lang_str(0x2A0); break;
                case 5: line_text = lang_str(0x250); break;
                default: break;
                }
                name_x = pp_f2i_s32((f32)name_x + projected_name);
                style(0);
                w = align_center(line_text, name_x);
                put(w, anchor_y, line_text);
            } else if (row >= 3 && row < 0xB) {
                ProfileRef *head = NAT_AT(players_profile, p).slot;
                s32 selected = NAT_AT(car_row, p);
                ProfileRef *node = profile_search(head, row, selected, *pad, *status);

                if (node != NULL) {
                    s32 np = num_humans;
                    s32 wd = name_fit_width(np);
                    u32 r2;

                    line_text = profile_name(node);
                    r2 = (u32)pp_text_width(line_text, (s16)SLOT_NAME_LIMIT);
                    if ((u32)wd < r2)
                        pp_text_char_spacing_set(0);
                    if (row == selected && node == head) {
                        style(0x16);
                    } else {
                        s8 enabled = NAT_AT(players_row_enabled, ROW_FLAGS_PER_PLAYER * p + row);

                        style(1);
                        if (fe_players_car_taken(node, p) != 0)
                            style(0);
                        if (enabled == 0)
                            style(4);
                    }
                    pp_text_draw_fitted((s16)name_x, (s16)anchor_y, (s16)wd, line_text);
                    pp_text_char_spacing_set(-1);
                }
            }
            (void)pp_text_line_height();
        }
    }
    pp_text_mode_set(0, 3);
    screen_fade_set(-1.0f);
    pp_text_depth_set(0.0f);
}

/* ---- 0x803A9EEC players-screen draw --------------------------------------- */
s32 fe_md_players_draw(Blit *element)
{
    s32 p = 0;

    (void)element;
    pp_text_depth_set(0.0f);
    if (num_humans > 0) {
        do {
            u32 k = NAT_AT(player_substate, p);

            switch (k < 7 ? (s32)k : -1) {
            case 0:
                fe_md_panel(p);
                break;
            case 1:
                fe_md_wait(p);
                break;
            case 2:
                pp_ui_box_move_record(NAT_AT(players_boxes, p).box, -0x14, 0, -0xA, 0xA);
                break;
            case 3:
                fe_md_name(p);
                break;
            case 4:
                fe_md_car_panel(p);
                break;
            case 5:
            case 6: {
                int six = k == 6;
                const PlayersLayout *layout = layout_of(p);
                s32 y = layout->y, x = layout->x, x16, w;
                u8 text[0x40];
                const u8 *label;
                s32 n = num_humans;
                const RdlArg args[] = { ARG_STR(lang_str(0x74)), ARG_INT(p + 1), ARG_END };

                if (!(n < 3))
                    select_font(0xB);
                else if (n == 2)
                    select_font(0xA);
                else
                    select_font(0xD);
                memset(text, 0, sizeof text);
                pp_text_sprintf(text, &players_text[six ? TEXT_TITLE_WAIT : TEXT_TITLE_PANEL], args);
                style(NAT_AT(player_text_colors, p));
                x16 = (s16)x;
                w = align_center(text, x16);
                put(w, y, text);
                y = y + 2 * pp_text_line_height();
                if (!(n < 3))
                    select_font(0xC);
                else if (n == 2)
                    select_font(0xB);
                else
                    select_font(0xA);
                style(0x11);
                label = &players_text[six ? TEXT_LABEL_WAIT : TEXT_LABEL_PANEL];
                w = align_center(label, x16);
                put(w, y, label);
                break;
            }
            default:
                break;
            }
            p++;
        } while (p < num_humans);
    }
    pp_text_depth_set(-1.0f);
    return 1;
}
