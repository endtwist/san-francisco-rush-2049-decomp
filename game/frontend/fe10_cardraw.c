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
 * row kinds car_select_row_kinds, the confirmed flags, the chosen car, the swatch colours, the stat factors and the per-part choice tables are the arrays of the spec; the text, blit, projection and
 * resource callees are called directly. Under the harness each call is replayed as the registry call of the original (N64 operands; a local is the address its slot had in the original's frame:
 * a position vector, the screen position and the text buffer; a text a callee reads from the buffer is what a callee call before it wrote there). The names of the spec entries are proposals
 * taken from what the code does with them. The tag of an element holds, from the low nibble: the option (cells, bars), the player, the row; the stale frame words of the original (the swatch
 * slot of a colour tag that is none of 7 / 8 / 9) are not input: the tags the screen creates are 7, 8 and 9.
 */
#include "pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
#include "render/rdl_text.h"
#include "rom_calls.h"

u32 fe_cd_colour(Blit *e);
u32 fe_cd_bars(Blit *e);
u32 fe_cd_cells(Blit *e);
u32 fe_cd_labels(Blit *e);
u32 fe_cd_names(Blit *e);

extern s8 pp_blit_hide_set(Blit *blit, s32 value);                                   /* input/blit_hide_set.c */
extern void pp_UpdateBlit(Blit *spr);                                                /* hud/UpdateBlit.c */
extern void pp_RenameBlit(Blit *blit, u32 name, s32 preserve);                       /* hud/RenameBlit.c */
extern void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* hud/MBOX_FindTexture_Err.c */
extern void (title_pos_calc)(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);   /* boot/title_pos_calc.c */
extern u8 *pp_text_strcpy(u8 *destination, const u8 *source);                        /* frontend/text_strcpy.c */
extern void pp_text_depth_set(f32 value);                                            /* frontend/text_depth_set.c */
extern s32 pp_font_size_set(s32 sel);                                                /* frontend/font_size_set.c */
extern void pp_text_color_set(s32 mode);                                             /* frontend/text_color_set.c */
extern void pp_text_draw(s16 x, s16 y, const u8 *object);                            /* frontend/text_draw.c */
extern s16 pp_text_center_x(const u8 *str, s16 x);                                   /* audio/text_center_x.c */
extern s16 pp_text_line_height(void);                                                /* frontend/text_line_height.c */
extern void pp_text_mode_set(u32 first, u32 second);                                 /* frontend/text_mode_set.c */
extern void (screen_fade_set)(f32 amount);                                           /* render/screen_fade_set.c */
extern void pp_text_shadow_set(u32 first, u32 second);                               /* frontend/text_shadow_set.c */
extern void (screen_dim_curve_set)(f32 value);                                       /* render/screen_dim_curve_set.c */
extern void pp_text_draw_fitted(s16 x, s16 y, s16 max_width, const u8 *src);         /* audio/text_draw_fitted.c */
extern s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);              /* render/rdl_text_sprintf.c */

/* sprintf of the text renderer (no macro in rom_calls.h): the replay of the original's call */
#define replay_sprintf(a0, a1, ...) pp_call_v(0x800B4360u, "iii", "text_sprintf", 3, pp_ai(a0), pp_ai(a1), pp_ai(__VA_ARGS__))
#define replay_sprintf_time(a0, a1, a2, a3, a4) pp_call_v(0x800B4360u, "iiiii", "text_sprintf", 5, pp_ai(a0), pp_ai(a1), pp_ai(a2), pp_ai(a3), pp_ai(a4))

#define MAX_PLAYERS 4
#define paint_colours arr_801226C0           /* the paint table (RGB entries; the blue byte is the model's third member) */
#define PAINT_BLUE(c) (NAT_AT(paint_colours, (c)).unk_2)
#define player_text_colours arr_801146AC   /* the text colour of each player */
#define ELEMENT_ECHO_OFFSET 19     /* the echo of option row k is element k + 19 of the player's screen */
#define ROW_COLOUR_BASE 7          /* the colour tags: 7, 8, 9 are the paint slots 0, 1, 2 */

/* offsets in the overlay's string pool (car_select_text) */
enum {
    TEXT_BARS_SMALL = 0x23B,       /* resource name of the small stat bars */
    TEXT_BARS_LARGE = 0x24B,       /* resource name of the large stat bars */
    TEXT_GHOST_FORMAT = 0x25B,     /* "GHOST %d" */
    TEXT_TIME_FORMAT = 0x267,      /* "TIME m:ss.mmm" */
    TEXT_READY = 0x27B,            /* "GET READY TO RACE" */
    TEXT_NUMBER_FORMAT = 0x28F     /* "%d" */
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

/* a text the callees take: the pointer the native callee reads and the N64 address the harness replays the original's call with */
typedef struct {
    const u8 *host;
    u32 n64;
} TextRef;

static TextRef text_none(void)
{
    TextRef t = { NULL, 0 };

    return t;
}

static TextRef text_state(const u8 *p)
{
    TextRef t = { p, nat_map_n64(p) };

    return t;
}

/* the string a table entry of the language resource names */
static TextRef text_lang(const void *table, u32 off)
{
    TextRef t = { nat_str_entry(table, off), nat_be32(table, off) };

    return t;
}

static TextRef text_pool(u32 off)
{
    return text_state(&car_select_text[off]);
}

/* the language resource: a string of the table the header halfword hw selects, entry index n */
static TextRef header_text(u32 hw, u32 n)
{
    return text_lang(lang_text.strings, (u32)nat_be16(lang_text.header, hw) * 4u + n * 4u);
}

static s8 hide_set(Blit *e, s32 hide)
{
    s8 r;

    NAT_CALL(r = (s8)blit_hide_set(nat_map_n64(e), (u32)hide), r = pp_blit_hide_set(e, hide));
    return r;
}

static void commit(Blit *e)
{
    NAT_CALL(UpdateBlit(nat_map_n64(e)), pp_UpdateBlit(e));
}

/* screen position of a point (the player's view) in a local pair; node_n64 is the point's address in the original (a state word or a frame slot) */
static void project(s32 player, const f32 *node, u32 node_n64, u32 xy_slot, s16 xy[2])
{
    NAT_CALL(title_pos_calc((u32)player, node_n64, nat_map_n64(&NAT_AT(views, player)), 0, xy_slot),
             (title_pos_calc)(player, node, NAT_AT(views, player).rot_0, NULL, xy),
             nat_local_s16v(xy_slot, xy, 2));
}

static void project_state(s32 player, const f32 *node, u32 xy_slot, s16 xy[2])
{
    project(player, node, nat_map_n64(node), xy_slot, xy);
}

static s32 half(s32 v)
{
    return v / 2;
}

static void draw(s32 x, s32 y, TextRef s)
{
    NAT_CALL(text_draw((u32)(s32)(s16)x, (u32)(s32)(s16)y, s.n64), pp_text_draw((s16)x, (s16)y, s.host));
}

static void set_depth(f32 depth)
{
    NAT_CALL(text_depth_set(depth), pp_text_depth_set(depth));
}

static void set_font(s32 sel)
{
    NAT_CALL(font_size_set((u32)sel), (void)pp_font_size_set(sel));
}

static void set_colour(s32 mode)
{
    NAT_CALL(text_color_set((u32)mode), pp_text_color_set(mode));
}

static void set_mode(u32 first, u32 second)
{
    NAT_CALL(text_mode_set(first, second), pp_text_mode_set(first, second));
}

static void set_fade(f32 amount)
{
    NAT_CALL(screen_fade_set(amount), (screen_fade_set)(amount));
}

static s32 line_height(void)
{
    s32 h;

    NAT_CALL(h = text_line_height(), h = pp_text_line_height());
    return h;
}

/* text s at (x measured by text_center_x, y) */
static void put_text(TextRef s, s32 x, s32 y)
{
    s32 v;

    NAT_CALL(v = text_center_x(s.n64, (u32)(s32)(s16)x), v = pp_text_center_x(s.host, (s16)x));
    draw((s32)(s16)v, y, s);
}

/* element k of a player's screen: the rows, the echoes and the title pieces are consecutive 64-byte elements */
static CarSelectElement *element(s32 player, u32 k)
{
    CarSelectScreen *s = &NAT_AT(car_select_screens, player);

    if (k < ELEMENT_ECHO_OFFSET)
        return &s->rows[k];
    if (k < 2 * ELEMENT_ECHO_OFFSET)
        return &s->echoes[k - ELEMENT_ECHO_OFFSET];
    return &NAT_AT(s->titles, k - 2 * ELEMENT_ECHO_OFFSET);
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

u32 fe_cd_colour(Blit *e)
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
        e->anim_func = 0;
        return 1;
    }
    if (NAT_AT(car_select_confirmed, p) != 0) {
        hide_set(e, 1);
        return 1;
    }
    rec = element(p, k);
    if (hide_set(e, hidden_test(rec, car_draw_limits[LIMIT_COLOUR_LOW], car_draw_limits[LIMIT_COLOUR_HIGH])) != 0)
        return 1;
    {
        const CarSelectElement *echo = element(p, k + ELEMENT_ECHO_OFFSET);

        project_state(p, echo->pos, NAT_FRAME_ADDR(0x48, 0x34), xy);
    }
    e->x = (s16)(xy[0] - half(e->width));
    e->y = (s16)(xy[1] - half(e->height));
    e->alpha = rec->alpha;
    car = NAT_AT(car_select_selected, p);
    if (k == ROW_COLOUR_BASE) {
        slot = 0;
        c = choice_at(&car_tex_index[136 + 13], p, car);
    } else if ((k << 6) == 0x200) {
        slot = 1;
        c = choice_at(car_paint_slot1_choice, p, car);
    } else if ((k << 6) == 0x240) {
        slot = 2;
        c = choice_at(car_paint_slot2_choice, p, car);
    }
    swatch = &NAT_AT(NAT_AT(car_select_swatches, p).slot, slot);
    swatch->r = NAT_AT(paint_colours, c).r;
    swatch->g = NAT_AT(paint_colours, c).g;
    swatch->b = PAINT_BLUE(c);
    swatch->a = e->alpha;
    e->image = nat_map_n64(swatch);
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

u32 fe_cd_bars(Blit *e)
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
        e->anim_func = 0;
        return 1;
    }
    if (NAT_AT(car_select_confirmed, p) != 0) {
        hide_set(e, 1);
        return 1;
    }
    rec = element(p, k);
    if (hide_set(e, hidden_test(rec, car_draw_limits[LIMIT_BARS_LOW], car_draw_limits[LIMIT_BARS_HIGH])) != 0)
        return 1;
    {
        const CarSelectElement *echo = element(p, k + ELEMENT_ECHO_OFFSET);

        project_state(p, echo->pos, NAT_FRAME_ADDR(0x40, 0x30), xy);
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
        s32 car = NAT_AT(car_select_selected, p);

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

u32 fe_cd_cells(Blit *e)
{
    u32 tag = e->anim_id;
    u32 i = (tag >> 4) & 0xF;
    s32 p = (s32)((tag >> 8) & 0xF);
    u32 j = tag & 0xF;

    if ((tag >> 31) == 0) {
        s32 n;

        if (!(num_humans < 3) && p < 2) {
            u32 name = nat_map_n64(&car_select_text[TEXT_BARS_SMALL]);

            NAT_CALL(RenameBlit(nat_map_n64(e), name, 0), pp_RenameBlit(e, name, 0));
            tag = e->anim_id;
        }
        e->anim_id = tag | 0x80000000u;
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
            e->anim_func = 0;
            return 1;
        }
    }
    if (hide_set(e, NAT_AT(car_select_confirmed, p) == 1) != 0)
        return 1;
    if (j == 1) {
        f32 f = NAT_AT(NAT_AT(car_select_stats, p).v, i) * (f32)e->width;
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

/* the texture record the resource banks name: its height halfword (+0x12) in the loaded bank data */
static s32 texture_rows(u32 entry_n64)
{
    return (s32)(u16)nat_peek_u32(entry_n64 + 0x10u);
}

u32 fe_cd_labels(Blit *e)
{
    s32 n = num_humans;
    s32 pl;

    (void)e;
    set_depth(0.0f);
    set_font(0xC);
    set_colour(1);
    for (pl = 0; pl < n; pl++) {
        u32 row;

        if (NAT_AT(car_select_confirmed, pl) == 1)
            continue;
        for (row = 0; row != 4; row++) {
            s16 id;
            u32 entry;
            s32 y, d;
            s8 bank;

            if (!(pl < n))
                continue;
            if (n != 1)
                continue;
            if (game_mode == 2)
                continue;
            bank = (s8)(lang.unk_0_0 - 1);
            NAT_CALL(entry = (u32)MBOX_FindTexture_Err(nat_map_n64(&car_select_text[TEXT_BARS_LARGE]), NAT_FRAME_ADDR(0x70, 0x66), 0, (u32)(s32)bank, 1),
                     entry = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)&car_select_text[TEXT_BARS_LARGE], &id, 0, bank, 1)));
            y = (s32)(row * 2u) * (texture_rows(entry) / 8) + 0x30;
            d = line_height();
            draw(0xA, y - d, header_text(0x1A, row));
            n = num_humans;
        }
    }
    set_depth(-1.0f);
    return 1;
}

#define NAMES_FRAME 0x138u
#define NAMES_BUFFER_SLOT NAT_FRAME_ADDR(NAMES_FRAME, 0xDC)
#define NAMES_XY_SLOT NAT_FRAME_ADDR(NAMES_FRAME, 0xD8)

static TextRef buffer_text(const u8 *buffer)
{
    TextRef t = { buffer, NAMES_BUFFER_SLOT };

    return t;
}

/* sprintf("%d" and the like) into the buffer */
static TextRef format_one(u8 *buffer, u32 format_off, s32 value)
{
    RdlArg args[2];

    args[0].k = 'i';
    args[0].v.i = value;
    args[1].k = 0;
    NAT_CALL(replay_sprintf(NAMES_BUFFER_SLOT, nat_map_n64(&car_select_text[format_off]), (u32)value),
             (void)pp_text_sprintf(buffer, &car_select_text[format_off], args));
    return buffer_text(buffer);
}

/* the ghost name (the entry's name, else the text table's default) copied into the buffer */
static TextRef ghost_name(u8 *buffer, const PakEntrySlot *slot)
{
    if (slot != NULL) {
        TextRef name = text_state(slot->entry->name);

        NAT_CALL(text_strcpy(NAMES_BUFFER_SLOT, name.n64), (void)pp_text_strcpy(buffer, name.host));
    } else {
        TextRef name = text_lang(lang_text.strings, (u32)nat_be16(lang_text.header, 0x1E) * 4u);

        NAT_CALL(text_strcpy(NAMES_BUFFER_SLOT, name.n64), (void)pp_text_strcpy(buffer, name.host));
    }
    return buffer_text(buffer);
}

/* the value string of stat id `stat` of player s3; host NULL = none */
static TextRef stat_value(u8 *buffer, u32 stat, s32 s3)
{
    s32 car = NAT_AT(car_select_selected, s3);

    if (stat >= STAT_COUNT)
        return text_none();
    switch (stat) {
    case STAT_CAR_NAME: {
        u32 str = NAT_AT(car_name_strings, car);
        TextRef t = { (const u8 *)nat_map_host(str), str };

        return t;
    }
    case STAT_COLOUR:
        return header_text(8, (u32)choice_at(car_colour.choice, s3, car));
    case STAT_TRANSMISSION:
        return header_text(0xA, (u32)choice_at(car_trans.choice, s3, car));
    case STAT_ENGINE:
        return header_text(0xC, (u32)choice_at(car_engine.choice, s3, car));
    case STAT_TIRES:
        return header_text(0xE, (u32)choice_at(car_tire.choice, s3, car));
    case STAT_FRAME:
        return header_text(0x10, (u32)choice_at(car_frame.choice, s3, car));
    case STAT_PARAM:
        return header_text(0x12, (u32)choice_at(&car_param_idx.v[13], s3, car));
    case STAT_TEAM:
        return header_text(0x18, (u32)(s32)NAT_AT(team_table, s3));
    case STAT_TEXTURE_A:
        return header_text(0x14, (u32)choice_at(&car_tex_index[13], s3, car));
    case STAT_TEXTURE_B:
        return header_text(0x16, (u32)choice_at(&car_tex_index[68 + 13], s3, car));
    case STAT_PART_TEXTURE:
        return format_one(buffer, TEXT_NUMBER_FORMAT, NAT_AT(car_select_part_texture, s3) + 1);
    case STAT_GHOST_1:
    case STAT_GHOST_1 + 1:
    case STAT_GHOST_3:
        return ghost_name(buffer, ghost_binds[stat - STAT_GHOST_1 + 1].slot);
    default:
        return text_none();
    }
}

u32 fe_cd_names(Blit *e)
{
    u8 text[0x5C];          /* the text buffer of the original's frame (+0xDC) */
    s32 humans = num_humans;
    f32 dim = car_draw_limits[LIMIT_NAMES_DIM];
    f32 high = car_draw_limits[LIMIT_NAMES_HIGH];
    f32 low = car_draw_limits[LIMIT_NAMES_LOW];
    s32 s3;

    (void)e;
    if (humans <= 0)
        return 1;
    for (s3 = 0; s3 < humans; s3++) {
        f32 scale;
        s32 name_width;
        s16 xy[2];
        s32 s1, s2;
        const PlayerRec *player;

        if (car_select_rows_built[s3] != 1)
            continue;
        scale = car_select_row_layout[LAYOUT_CAMERA_SCALE];
        player = &players[s3];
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
        project_state(s3, car_select_screens[s3].titles[0].pos, NAMES_XY_SLOT, xy);
        s1 = xy[0];
        s2 = xy[1];
        {
            TextRef name = text_state(player->handle_48->object->name);

            set_colour(1);
            NAT_CALL(text_draw_fitted((u32)(s32)(s16)s1, (u32)(s32)(s16)s2, (u32)(s32)(s16)name_width, name.n64),
                     pp_text_draw_fitted((s16)s1, (s16)s2, (s16)name_width, name.host));
        }
        set_mode(0, 1);
        if (game_mode == 2 && !(car_extra_slots + 1 < 2)) {
            /* the ghost list rows */
            s32 g;

            for (g = 1;; g++) {
                f32 anchor[3];
                const PakEntrySlot *ghost;

                project_state(g, car_select_screens[0].titles[0].pos, NAMES_XY_SLOT, xy);
                s1 = xy[0];
                s2 = xy[1];
                {
                    RdlArg args[2];

                    args[0].k = 'i';
                    args[0].v.i = g;
                    args[1].k = 0;
                    NAT_CALL(replay_sprintf(NAMES_BUFFER_SLOT, nat_map_n64(&car_select_text[TEXT_GHOST_FORMAT]), (u32)g),
                             (void)pp_text_sprintf(text, &car_select_text[TEXT_GHOST_FORMAT], args));
                }
                set_colour(1);
                put_text(buffer_text(text), s1, s2);
                anchor[0] = car_select_screens[0].titles[0].pos[0];
                anchor[1] = -car_select_screens[0].titles[0].pos[1] * 0.5f;
                anchor[2] = car_select_screens[0].titles[0].pos[2];
                NAT_STAGE_F32V(NAT_FRAME_ADDR(NAMES_FRAME, 0xC4), anchor, 3);
                project(g, anchor, NAT_FRAME_ADDR(NAMES_FRAME, 0xC4), NAMES_XY_SLOT, xy);
                ghost = NAT_AT(ghost_binds, g).slot;
                s1 = xy[0];
                s2 = xy[1];
                if (ghost == NULL) {
                    TextRef empty = car_select_ghost_rows == 0 ? text_lang(lang_text.strs, 0x384) : text_lang(lang_text.strs, 0x380);

                    set_colour(1);
                    put_text(empty, s1, s2);
                } else {
                    TextRef name = text_state(ghost->entry->name);
                    f32 seconds_f;
                    s32 sec, ms, x;

                    set_colour((s32)NAT_AT(player_text_colours, g));
                    x = (s16)s1;
                    put_text(name, x, s2);
                    s2 += line_height();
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
                        NAT_CALL(replay_sprintf_time(NAMES_BUFFER_SLOT, nat_map_n64(&car_select_text[TEXT_TIME_FORMAT]), (u32)(sec / 60), (u32)(sec % 60), (u32)ms),
                                 (void)pp_text_sprintf(text, &car_select_text[TEXT_TIME_FORMAT], args));
                    }
                    set_colour(1);
                    put_text(buffer_text(text), x, s2);
                }
                if (car_extra_slots < (s32)(g + 1))
                    break;
            }
        }
        if (NAT_AT(car_select_confirmed, s3) != 0) {
            /* confirmed: the waiting text */
            f32 wait[3];
            s32 d, n, x, others = 0, other = 0, o;
            TextRef line;

            wait[0] = car_select_wait_pos[0];
            wait[1] = car_select_wait_pos[1];
            wait[2] = car_select_wait_pos[2];
            NAT_STAGE_F32V(NAT_FRAME_ADDR(NAMES_FRAME, 0xAC), wait, 3);
            project(s3, wait, NAT_FRAME_ADDR(NAMES_FRAME, 0xAC), NAMES_XY_SLOT, xy);
            s1 = xy[0];
            d = line_height();
            n = num_humans;
            s2 = xy[1] - d;
            for (o = 0; o < n; o++) {
                if (s3 != o && NAT_AT(car_select_confirmed, o) == 0) {
                    other = o;
                    others++;
                }
            }
            if (others == 0) {
                s2 += line_height();
                line = text_pool(TEXT_READY);
                set_colour(1);
                x = (s16)s1;
            } else {
                line = text_lang(lang_text.strs, 0x25C);
                set_colour(1);
                x = (s16)s1;
                put_text(line, x, s2);
                s2 += line_height();
                if (others == 1) {
                    set_colour((s32)NAT_AT(player_text_colours, other));
                    line = text_state(NAT_AT(players, other).handle_48->object->name);
                } else {
                    line = text_lang(lang_text.strs, 0x7C);
                }
            }
            put_text(line, x, s2);
            set_mode(0, 3);
            set_fade(-1.0f);
        } else {
            /* the stat rows */
            s32 rows;

            set_font(nplayers == 1 ? 0xB : 0xC);
            rows = car_select_row_count[s3];
            if (rows > 0) {
                s32 i;

                for (i = 0; i < car_select_row_count[s3]; i++) {
                    u32 id = NAT_AT(car_select_row_kinds[s3].kind, i);
                    const CarSelectElement *row = element(s3, id);
                    f32 level = row->level;
                    u32 alpha;

                    if (low < level && level < high)
                        continue;
                    alpha = row->alpha;
                    if (alpha == 0)
                        continue;
                    {
                        f32 f20 = 45.0f * scale * 300.0f;
                        f32 shift;
                        u32 shadow_a = text_801146BC.menu_shadow_a, shadow_b = text_801146BC.menu_shadow_b;
                        TextRef label, value;
                        u32 header;

                        set_fade((f32)(s32)alpha);
                        NAT_CALL(text_shadow_set(shadow_a, shadow_b), pp_text_shadow_set(shadow_a, shadow_b));
                        if (row->level < dim)
                            set_colour(1);
                        else
                            set_colour(0x16);
                        NAT_CALL(screen_dim_curve_set(row->pos[2] - 10.0f), (screen_dim_curve_set)(row->pos[2] - 10.0f));
                        project_state(s3, row->pos, NAMES_XY_SLOT, xy);
                        shift = f20 / car_select_row_layout[LAYOUT_FOCAL_LENGTH];
                        s2 = xy[1];
                        s1 = pp_f2i_s32((f32)xy[0] - shift);
                        header = nplayers == 1 ? 4u : 6u;
                        label = header_text(header, id);
                        draw(s1, s2, label);
                        value = stat_value(text, id, s3);
                        if (value.host != NULL) {
                            f20 = 50.0f * scale * 300.0f;
                            project_state(s3, element(s3, id + ELEMENT_ECHO_OFFSET)->pos, NAMES_XY_SLOT, xy);
                            shift = f20 / car_select_row_layout[LAYOUT_FOCAL_LENGTH];
                            s2 = xy[1];
                            s1 = pp_f2i_s32((f32)xy[0] - shift);
                            draw(s1, s2, value);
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

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_colour(const PPArg *a) { RET0; r.i = fe_cd_colour((Blit *)nat_ptr(a[0].v.i)); return r; }
static PPRet t_bars(const PPArg *a) { RET0; r.i = fe_cd_bars((Blit *)nat_ptr(a[0].v.i)); return r; }
static PPRet t_cells(const PPArg *a) { RET0; r.i = fe_cd_cells((Blit *)nat_ptr(a[0].v.i)); return r; }
static PPRet t_labels(const PPArg *a) { RET0; r.i = fe_cd_labels((Blit *)nat_ptr(a[0].v.i)); return r; }
static PPRet t_names(const PPArg *a) { RET0; r.i = fe_cd_names((Blit *)nat_ptr(a[0].v.i)); return r; }
static const PPPortInfo cd_803A3A6C = { "fe_cd_colour", 0x803A3A6Cu, "i", 'i', 32, t_colour, 'A' };
static const PPPortInfo cd_803A3DA4 = { "fe_cd_bars", 0x803A3DA4u, "i", 'i', 32, t_bars, 'A' };
static const PPPortInfo cd_803A4134 = { "fe_cd_cells", 0x803A4134u, "i", 'i', 32, t_cells, 'A' };
static const PPPortInfo cd_803A4340 = { "fe_cd_labels", 0x803A4340u, "i", 'i', 32, t_labels, 'A' };
static const PPPortInfo cd_803A44FC = { "fe_cd_names", 0x803A44FCu, "i", 'i', 32, t_names, 'A' };
const PPPortInfo *const fe10_cardraw_entries[] = { &cd_803A3A6C, &cd_803A3DA4, &cd_803A4134, &cd_803A4340, &cd_803A44FC, NULL };
