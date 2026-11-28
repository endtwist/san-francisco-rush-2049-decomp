/*
 * fe10_cardraw — draw callbacks of the car-select screen.
 *
 * The UI element walker calls each callback with the element (a Blit of the car-select group) whose anim_func word holds the callback and whose anim_id word is the tag the callback decodes; every callback
 * returns 1. fe_cd_colour draws the colour choice, fe_cd_bars the stat bars, fe_cd_cells the option cells, fe_cd_labels the labels and fe_cd_names the car and part names.
 *
 * ROM: 0x803A3A6C (816 bytes)  fe_cd_colour
 * ROM: 0x803A3DA4 (912 bytes)  fe_cd_bars
 * ROM: 0x803A4134 (524 bytes)  fe_cd_cells
 * ROM: 0x803A4340 (428 bytes)  fe_cd_labels
 * ROM: 0x803A44FC (3668 bytes)  fe_cd_names
 *
 * Native: the elements are Blit records; a player's screen is car_select_screens[p] (rows, echoes and title pieces are 44 consecutive elements: the echo of row k is element k + 19), the
 * row kinds car_rows, the confirmed flags, the chosen car, the swatch colours, the stat factors and the per-part choice tables are the arrays of the spec; the text, blit, projection and
 * resource callees are called directly. A text is the string pointer the callee reads (a local buffer, a string of the language resource or of the pool). The names of the spec entries are proposals
 * taken from what the code does with them. The tag of an element holds, from the low nibble: the option (cells, bars), the player, the row; the stale frame words of the original (the swatch
 * slot of a colour tag that is none of 7 / 8 / 9) are not input: the tags the screen creates are 7, 8 and 9.
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "native/lang_table.h"
#include "native/loaders/nl_objs.h"
#include "render/rdl_text.h"

extern s8 pp_blit_hide_set(Blit *blit, s32 value);                                   /* input/blit_hide_set.c */
extern void pp_UpdateBlit(Blit *spr);                                                /* hud/UpdateBlit.c */
extern void pp_RenameBlit(Blit *blit, const u8 *name, s32 preserve);                       /* hud/RenameBlit.c */
extern void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* hud/MBOX_FindTexture_Err.c */
extern void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);   /* boot/title_pos_calc.c */
extern u8 *pp_text_strcpy(u8 *destination, const u8 *source);                        /* frontend/text_strcpy.c */
extern void pp_text_depth_set(f32 value);                                            /* frontend/text_depth_set.c */
extern s32 pp_font_size_set(s32 sel);                                                /* frontend/font_size_set.c */
extern void pp_text_color_set(s32 mode);                                             /* frontend/text_color_set.c */
extern void pp_text_draw(s16 x, s16 y, const u8 *object);                            /* frontend/text_draw.c */
extern s16 text_center_x(const u8 *str, s16 x);                                   /* audio/text_center_x.c */
extern s16 pp_text_line_height(void);                                                /* frontend/text_line_height.c */
extern void pp_text_mode_set(u32 first, u32 second);                                 /* frontend/text_mode_set.c */
extern void screen_fade_set(f32 amount);                                           /* render/screen_fade_set.c */
extern void pp_text_shadow_set(u32 first, u32 second);                               /* frontend/text_shadow_set.c */
extern void screen_dim_curve_set(f32 value);                                       /* render/screen_dim_curve_set.c */
extern void text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src);         /* audio/text_draw_fitted.c */
extern s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);              /* render/rdl_text_sprintf.c */

#define MAX_PLAYERS 4
#define PAINT_BLUE(c) (ARRAY_AT(paint_colors, (c)).b)
#define ELEMENT_ECHO_OFFSET 19     /* the echo of option row k is element k + 19 of the player's screen */
#define ROW_COLOUR_BASE 7          /* the colour tags: 7, 8, 9 are the paint slots 0, 1, 2 */

/* offsets in the overlay's string pool (car_select_text) */
enum {
    TEXT_BARS_SMALL = 0x20C,       /* resource name of the small stat bars */
    TEXT_BARS_LARGE = 0x21C,       /* resource name of the large stat bars */
    TEXT_GHOST_FORMAT = 0x22C,     /* "GHOST %d" */
    TEXT_TIME_FORMAT = 0x238,      /* "TIME m:ss.mmm" */
    TEXT_READY = 0x24C,            /* "GET READY TO RACE" */
    TEXT_NUMBER_FORMAT = 0x260     /* "%d" */
};

/* car_draw_limits */
enum {
    LIMIT_COLOUR_LOW, LIMIT_COLOUR_HIGH,       /* the colour swatch is shown while the slide value lies inside */
    LIMIT_BARS_LOW, LIMIT_BARS_HIGH,           /* the same for the stat bars */
    LIMIT_BARS_SHIFT,                          /* above this slide value the bars sit half an element lower */
    LIMIT_BAR_SCALE_FRONT, LIMIT_BAR_SCALE_REAR,
    LIMIT_NAMES_DIM, LIMIT_NAMES_HIGH, LIMIT_NAMES_LOW   /* the names are shown while the slide value is outside (low, high); below `dim` the label is bright */
};

/* car_select_row_layout */
enum { LAYOUT_CAMERA_SCALE = 0, LAYOUT_FOCAL_LENGTH = 5 };

/* option rows (stat ids) of a player's list */
enum {
    STAT_CAR_NAME = 0, STAT_COLOUR = 1, STAT_TRANSMISSION = 2, STAT_ENGINE = 3, STAT_TIRES = 4, STAT_FRAME = 5, STAT_PARAM = 6,
    STAT_TEAM = 10, STAT_TEXTURE_A = 11, STAT_TEXTURE_B = 12, STAT_PART_TEXTURE = 15, STAT_GHOST_1 = 16, STAT_GHOST_3 = 18, STAT_COUNT = 19
};

/* a text the callees take: the string (NULL: none) */
typedef const u8 *Text;

static Text text_none(void)
{
    return NULL;
}

static Text text_state(const u8 *p)
{
    return p;
}

/* the string a table entry of the language resource names */
static Text text_lang(const void *table, u32 off)
{
    return lang_table_string(table, off);
}

static Text text_pool(u32 off)
{
    return text_state(&car_select_text[off]);
}

/* the language resource: a string of the table the header halfword hw selects, entry index n */
static Text header_text(u32 hw, u32 n)
{
    return text_lang(lang_text.strings, (u32)bytes_be16(lang_text.header, hw) * 4u + n * 4u);
}

static s8 hide_set(Blit *e, s32 hide)
{
    s8 r;

    r = pp_blit_hide_set(e, hide);
    return r;
}

static void commit(Blit *e)
{
    pp_UpdateBlit(e);
}

/* screen position of a point (the player's view) in a local pair */
static void project(s32 player, const f32 *node, s16 xy[2])
{
    title_pos_calc(player, node, ARRAY_AT(views, player).orientation, NULL, xy);
}

static s32 half(s32 v)
{
    return v / 2;
}

static void draw(s32 x, s32 y, Text s)
{
    pp_text_draw((s16)x, (s16)y, s);
}

static void set_depth(f32 depth)
{
    pp_text_depth_set(depth);
}

static void set_font(s32 sel)
{
    (void)pp_font_size_set(sel);
}

static void set_colour(s32 mode)
{
    pp_text_color_set(mode);
}

static void set_mode(u32 first, u32 second)
{
    pp_text_mode_set(first, second);
}

static void set_fade(f32 amount)
{
    screen_fade_set(amount);
}

static s32 line_height(void)
{
    s32 h;

    h = pp_text_line_height();
    return h;
}

/* text s at (x measured by text_center_x, y) */
static void put_text(Text s, s32 x, s32 y)
{
    s32 v;

    v = text_center_x(s, (s16)x);
    draw((s32)(s16)v, y, s);
}

/* element k of a player's screen: the rows, the echoes and the title pieces are consecutive 64-byte elements */
static CarSelectElement *element(s32 player, u32 k)
{
    CarSelectScreen *s = &ARRAY_AT(car_select_screens, player);

    if (k < ELEMENT_ECHO_OFFSET)
        return &s->rows[k];
    if (k < 2 * ELEMENT_ECHO_OFFSET)
        return &s->echoes[k - ELEMENT_ECHO_OFFSET];
    return &ARRAY_AT(s->titles, k - 2 * ELEMENT_ECHO_OFFSET);
}

/* hidden = not (low < slide && slide < high), or the element's alpha is 0 */
static s32 hidden_test(const CarSelectElement *row, f32 low, f32 high)
{
    f32 slide = row->level;

    if (low < slide && slide < high)
        return 1;
    return row->alpha == 0;
}

/* the option a player chose for a car part: the choices of a table are 13 a player */
static s32 choice_at(const s8 *choices, s32 player, s32 car)
{
    return choices[13 * player + car];
}

s32 fe_cd_colour(Blit *e)
{
    u32 tag = e->anim_id;
    s32 p = (s32)(tag & 0xF);
    u32 k = (tag >> 16) & 0xFF;
    const CarSelectElement *rec;
    s16 xy[2];
    s32 car;
    u32 slot = 0;
    s32 c = 0;
    Rgba8 *swatch;

    if (!(p < num_humans)) {
        hide_set(e, 1);
        e->anim_func = NULL;
        return 1;
    }
    if (ARRAY_AT(car_confirmed, p) != 0) {
        hide_set(e, 1);
        return 1;
    }
    rec = element(p, k);
    if (hide_set(e, hidden_test(rec, car_draw_limits[LIMIT_COLOUR_LOW], car_draw_limits[LIMIT_COLOUR_HIGH])) != 0)
        return 1;
    {
        const CarSelectElement *echo = element(p, k + ELEMENT_ECHO_OFFSET);

        project(p, echo->pos, xy);
    }
    e->x = (s16)(xy[0] - half(e->width));
    e->y = (s16)(xy[1] - half(e->height));
    e->alpha = rec->alpha;
    car = ARRAY_AT(car_choice, p);
    if (k == ROW_COLOUR_BASE) {
        slot = 0;
        c = choice_at(&car_tex_index[136 + 13], p, car);
    } else if ((k << 6) == 0x200) {
        slot = 1;
        c = choice_at(&car_tune_idx[13], p, car);
    } else if ((k << 6) == 0x240) {
        slot = 2;
        c = choice_at(&car_variant_idx[13], p, car);
    }
    swatch = &ARRAY_AT(ARRAY_AT(car_select_swatches, p).slot, slot);
    swatch->r = ARRAY_AT(paint_colors, c).r;
    swatch->g = ARRAY_AT(paint_colors, c).g;
    swatch->b = PAINT_BLUE(c);
    swatch->a = e->alpha;
    e->image = swatch;
    e->anim_id = (e->anim_id & 0x0FFFFFFFu) | ((u32)c << 28);
    commit(e);
    return 1;
}

/* the fill column of a stat bar: ((stat - 0.75) / divisor * (width - 1)) / 15 */
static s16 bar_fill(const Blit *e, f32 stat, f32 divisor)
{
    f32 f = (stat - 0.75f) / divisor;

    f = f * (f32)(e->width - 1);
    return (s16)pp_f2i_s32(f / 15.0f);
}

s32 fe_cd_bars(Blit *e)
{
    u32 tag = e->anim_id;
    s32 p = (s32)((tag >> 4) & 0xF);
    u32 r = tag & 0xF;
    u32 k = tag >> 16;
    const CarSelectElement *rec;
    s16 xy[2];
    s32 w, h, q;

    if (!(p < num_humans)) {
        hide_set(e, 1);
        e->anim_func = NULL;
        return 1;
    }
    if (ARRAY_AT(car_confirmed, p) != 0) {
        hide_set(e, 1);
        return 1;
    }
    rec = element(p, k);
    if (hide_set(e, hidden_test(rec, car_draw_limits[LIMIT_BARS_LOW], car_draw_limits[LIMIT_BARS_HIGH])) != 0)
        return 1;
    {
        const CarSelectElement *echo = element(p, k + ELEMENT_ECHO_OFFSET);

        project(p, echo->pos, xy);
    }
    w = e->width;
    h = e->height;
    e->x = (s16)(xy[0] - half(w));
    q = h / 4;
    e->y = (s16)(xy[1] - half(q));
    e->left = 0;
    e->right = (s16)(w - 1);
    e->top = 0;
    e->bot = (s16)(q - 1);
    e->alpha = rec->alpha;
    if (car_draw_limits[LIMIT_BARS_SHIFT] < rec->level) {
        s32 hh = half(h);

        e->top = (s16)(e->top + hh);
        e->bot = (s16)(e->bot + hh);
    }
    if (r == 1) {
        s32 a = e->top, b = e->bot;
        s32 car = ARRAY_AT(car_choice, p);

        e->top = (s16)(a + q);
        e->bot = (s16)(b + q);
        if (k == 0xD)
            e->right = bar_fill(e, wheel_scale_front[13 + 13 * p + car], car_draw_limits[LIMIT_BAR_SCALE_FRONT]);
        else if (k == 0xE)
            e->right = bar_fill(e, wheel_scale_rear[13 + 13 * p + car], car_draw_limits[LIMIT_BAR_SCALE_REAR]);
    }
    commit(e);
    return 1;
}

s32 fe_cd_cells(Blit *e)
{
    u32 tag = e->anim_id;
    u32 i = (tag >> 4) & 0xF;
    s32 p = (s32)((tag >> 8) & 0xF);
    u32 j = tag & 0xF;

    if ((tag >> 31) == 0) {
        s32 n;

        if (!(num_humans < 3) && p < 2) {
            pp_RenameBlit(e, &car_select_text[TEXT_BARS_SMALL], 0);
            tag = e->anim_id;
        }
        e->anim_id = tag | (1u << 31);
        n = num_humans;
        if (p < n && n == 1 && game_mode != 2) {
            s32 h8 = e->height / 8;

            e->x = 10;
            e->y = (s16)((s32)(i * 2u) * h8 + 0x30);
            e->left = 0;
            e->top = (s16)((s32)(i * 2u + (j == 0)) * h8);
            e->bot = (s16)(e->top + h8 - 1);
        } else {
            hide_set(e, 1);
            e->anim_func = NULL;
            return 1;
        }
    }
    if (hide_set(e, ARRAY_AT(car_confirmed, p) == 1) != 0)
        return 1;
    if (j == 1) {
        f32 f = ARRAY_AT(ARRAY_AT(car_select_stats, p).v, i) * (f32)e->width;
        s32 c;

        e->right = (s16)pp_f2i_s32(f - 1.0f);
        c = e->right;
        if (c < 2)
            e->right = 2;
        else
            e->right = (s16)c;
    } else {
        e->right = (s16)(e->width - 1);
    }
    commit(e);
    return 1;
}

/* the texture record the resource banks name: its height in the loaded bank data */
static s32 texture_rows(const NlTexture *entry)
{
    return (s32)entry->height;
}

s32 fe_cd_labels(Blit *e)
{
    s32 n = num_humans;
    s32 pl;

    (void)e;
    set_depth(0.0f);
    set_font(0xC);
    set_colour(1);
    for (pl = 0; pl < n; pl++) {
        u32 row;

        if (ARRAY_AT(car_confirmed, pl) == 1)
            continue;
        for (row = 0; row != 4; row++) {
            s16 id;
            const NlTexture *entry;
            s32 y, d;
            s8 bank;

            if (!(pl < n))
                continue;
            if (n != 1)
                continue;
            if (game_mode == 2)
                continue;
            bank = (s8)(lang.language - 1);
            entry = (const NlTexture *)pp_MBOX_FindTexture_Err((const char *)&car_select_text[TEXT_BARS_LARGE], &id, 0, bank, 1);
            y = (s32)(row * 2u) * (texture_rows(entry) / 8) + 0x30;
            d = line_height();
            draw(0xA, y - d, header_text(0x1A, row));
            n = num_humans;
        }
    }
    set_depth(-1.0f);
    return 1;
}

static Text buffer_text(const u8 *buffer)
{
    return buffer;
}

/* sprintf("%d" and the like) into the buffer */
static Text format_one(u8 *buffer, u32 format_off, s32 value)
{
    RdlArg args[2];

    args[0].k = 'i';
    args[0].v.i = value;
    args[1].k = 0;
    (void)pp_text_sprintf(buffer, &car_select_text[format_off], args);
    return buffer_text(buffer);
}

/* the ghost name (the entry's name, else the text table's default) copied into the buffer */
static Text ghost_name(u8 *buffer, const PakEntrySlot *slot)
{
    if (slot != NULL) {
        Text name = text_state(slot->entry->name);

        (void)pp_text_strcpy(buffer, name);
    } else {
        Text name = text_lang(lang_text.strings, (u32)bytes_be16(lang_text.header, 0x1E) * 4u);

        (void)pp_text_strcpy(buffer, name);
    }
    return buffer_text(buffer);
}

/* the value string of stat id `stat` of the player; host NULL = none */
static Text stat_value(u8 *buffer, u32 stat, s32 human)
{
    s32 car = ARRAY_AT(car_choice, human);

    if (stat >= STAT_COUNT)
        return text_none();
    switch (stat) {
    case STAT_CAR_NAME: {
        return ARRAY_AT(car_name_strings, car);
    }
    case STAT_COLOUR:
        return header_text(8, (u32)choice_at(car_colour.current, human, car));
    case STAT_TRANSMISSION:
        return header_text(0xA, (u32)choice_at(car_trans.current, human, car));
    case STAT_ENGINE:
        return header_text(0xC, (u32)choice_at(car_engine.current, human, car));
    case STAT_TIRES:
        return header_text(0xE, (u32)choice_at(car_tire.current, human, car));
    case STAT_FRAME:
        return header_text(0x10, (u32)choice_at(car_frame.current, human, car));
    case STAT_PARAM:
        return header_text(0x12, (u32)choice_at(&car_param_idx.v[13], human, car));
    case STAT_TEAM:
        return header_text(0x18, (u32)(s32)ARRAY_AT(team_table, human));
    case STAT_TEXTURE_A:
        return header_text(0x14, (u32)choice_at(&car_tex_index[13], human, car));
    case STAT_TEXTURE_B:
        return header_text(0x16, (u32)choice_at(&car_tex_index[68 + 13], human, car));
    case STAT_PART_TEXTURE:
        return format_one(buffer, TEXT_NUMBER_FORMAT, ARRAY_AT(car_select_part_texture, human) + 1);
    case STAT_GHOST_1:
    case STAT_GHOST_1 + 1:
    case STAT_GHOST_3:
        return ghost_name(buffer, ghost_binds[stat - STAT_GHOST_1 + 1].slot);
    default:
        return text_none();
    }
}

s32 fe_cd_names(Blit *e)
{
    u8 text[0x5C];          /* the text buffer */
    s32 humans = num_humans;
    f32 dim = car_draw_limits[LIMIT_NAMES_DIM];
    f32 high = car_draw_limits[LIMIT_NAMES_HIGH];
    f32 low = car_draw_limits[LIMIT_NAMES_LOW];
    s32 human;

    (void)e;
    if (humans <= 0)
        return 1;
    for (human = 0; human < humans; human++) {
        f32 scale;
        s32 name_width;
        s16 xy[2];
        s32 text_x, text_y;
        const PlayerRec *player;

        if (ARRAY_AT(car_select_rows_built, human) != 1)
            continue;
        scale = car_select_row_layout[LAYOUT_CAMERA_SCALE];
        player = &ARRAY_AT(players, human);
        if (!(nplayers < 2))
            scale = scale * 0.5f;
        set_depth(0.0f);
        set_mode(1, 1);
        name_width = 0x45;
        if (nplayers == 1) {
            name_width = 0x8C;
            set_font(0xD);
        } else {
            set_font(0xC);
        }
        project(human, ARRAY_AT(car_select_screens, human).titles[0].pos, xy);
        text_x = xy[0];
        text_y = xy[1];
        {
            Text name = text_state(player->profile->slot->name);

            set_colour(1);
            text_draw_fitted((s16)text_x, (s16)text_y, (s16)name_width, name);
        }
        set_mode(0, 1);
        if (game_mode == 2 && !(car_extra_slots + 1 < 2)) {
            /* the ghost list rows */
            s32 g;

            for (g = 1;; g++) {
                f32 anchor[3];
                const PakEntrySlot *ghost;

                project(g, car_select_screens[0].titles[0].pos, xy);
                text_x = xy[0];
                text_y = xy[1];
                {
                    RdlArg args[2];

                    args[0].k = 'i';
                    args[0].v.i = g;
                    args[1].k = 0;
                    (void)pp_text_sprintf(text, &car_select_text[TEXT_GHOST_FORMAT], args);
                }
                set_colour(1);
                put_text(buffer_text(text), text_x, text_y);
                anchor[0] = car_select_screens[0].titles[0].pos[0];
                anchor[1] = -car_select_screens[0].titles[0].pos[1] * 0.5f;
                anchor[2] = car_select_screens[0].titles[0].pos[2];
                project(g, anchor, xy);
                ghost = ARRAY_AT(ghost_binds, g).slot;
                text_x = xy[0];
                text_y = xy[1];
                if (ghost == NULL) {
                    Text empty = car_select_ghost_rows == 0 ? text_lang(lang_text.strs, 0x384) : text_lang(lang_text.strs, 0x380);

                    set_colour(1);
                    put_text(empty, text_x, text_y);
                } else {
                    Text name = text_state(ghost->entry->name);
                    f32 seconds_f;
                    s32 sec, ms, x;

                    set_colour((s32)ARRAY_AT(player_text_colors, g));
                    x = (s16)text_x;
                    put_text(name, x, text_y);
                    text_y += line_height();
                    seconds_f = ghost->entry->score;
                    sec = pp_f2i_s32(seconds_f);
                    ms = pp_f2i_s32(seconds_f * 1000.0f) % 1000;
                    {
                        RdlArg args[4];

                        args[0].k = 'i';
                        args[0].v.i = sec / 60;
                        args[1].k = 'i';
                        args[1].v.i = sec % 60;
                        args[2].k = 'i';
                        args[2].v.i = ms;
                        args[3].k = 0;
                        (void)pp_text_sprintf(text, &car_select_text[TEXT_TIME_FORMAT], args);
                    }
                    set_colour(1);
                    put_text(buffer_text(text), x, text_y);
                }
                if (car_extra_slots < (s32)(g + 1))
                    break;
            }
        }
        if (ARRAY_AT(car_confirmed, human) != 0) {
            /* confirmed: the waiting text */
            f32 wait[3];
            s32 d, n, x, others = 0, other = 0, o;
            Text line;

            wait[0] = car_select_wait_pos[0];
            wait[1] = car_select_wait_pos[1];
            wait[2] = car_select_wait_pos[2];
            project(human, wait, xy);
            text_x = xy[0];
            d = line_height();
            n = num_humans;
            text_y = xy[1] - d;
            for (o = 0; o < n; o++) {
                if (human != o && ARRAY_AT(car_confirmed, o) == 0) {
                    other = o;
                    others++;
                }
            }
            if (others == 0) {
                text_y += line_height();
                line = text_pool(TEXT_READY);
                set_colour(1);
                x = (s16)text_x;
            } else {
                line = text_lang(lang_text.strs, 0x25C);
                set_colour(1);
                x = (s16)text_x;
                put_text(line, x, text_y);
                text_y += line_height();
                if (others == 1) {
                    set_colour((s32)ARRAY_AT(player_text_colors, other));
                    line = text_state(ARRAY_AT(players, other).profile->slot->name);
                } else {
                    line = text_lang(lang_text.strs, 0x7C);
                }
            }
            put_text(line, x, text_y);
            set_mode(0, 3);
            set_fade(-1.0f);
        } else {
            /* the stat rows */
            s32 rows;

            set_font(nplayers == 1 ? 0xB : 0xC);
            rows = ARRAY_AT(car_row_count, human);
            if (rows > 0) {
                s32 i;

                for (i = 0; i < ARRAY_AT(car_row_count, human); i++) {
                    u32 id = ARRAY_AT(ARRAY_AT(car_rows, human).kind, i);
                    const CarSelectElement *row = element(human, id);
                    f32 level = row->level;
                    u32 alpha;

                    if (low < level && level < high)
                        continue;
                    alpha = row->alpha;
                    if (alpha == 0)
                        continue;
                    {
                        f32 projected = 45.0f * scale * 300.0f;
                        f32 shift;
                        u32 shadow_a = text_defaults.menu_shadow_a, shadow_b = text_defaults.menu_shadow_b;
                        Text label, value;
                        u32 header;

                        set_fade((f32)(s32)alpha);
                        pp_text_shadow_set(shadow_a, shadow_b);
                        if (row->level < dim)
                            set_colour(1);
                        else
                            set_colour(0x16);
                        screen_dim_curve_set(row->pos[2] - 10.0f);
                        project(human, row->pos, xy);
                        shift = projected / car_select_row_layout[LAYOUT_FOCAL_LENGTH];
                        text_y = xy[1];
                        text_x = pp_f2i_s32((f32)xy[0] - shift);
                        header = nplayers == 1 ? 4u : 6u;
                        label = header_text(header, id);
                        draw(text_x, text_y, label);
                        value = stat_value(text, id, human);
                        if (value != NULL) {
                            projected = 50.0f * scale * 300.0f;
                            project(human, element(human, id + ELEMENT_ECHO_OFFSET)->pos, xy);
                            shift = projected / car_select_row_layout[LAYOUT_FOCAL_LENGTH];
                            text_y = xy[1];
                            text_x = pp_f2i_s32((f32)xy[0] - shift);
                            draw(text_x, text_y, value);
                        }
                    }
                }
            }
            set_mode(0, 3);
            set_fade(-1.0f);
            set_depth(-1.0f);
        }
        humans = num_humans;
    }
    return 1;
}
