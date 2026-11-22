/*
 * options_hud_list_draw — draws the list of HUD options.
 *
 * Projects the list anchor (0x80116CFC) with title_pos_calc and draws one row per HUD option (PLAYER ARROWS, LAP TIMES, TRACK MAP, RADAR and so on) with its value, using depth 0 and justify (0, 1).
 *
 * ROM: 0x8010A8D0 (1500 bytes)
 *
 * dc-vary: 80116514=3F32B8C2; 80116514=401C61AA; 80116554=3F32B8C2; 80116554=401C61AA; 80116594=3F32B8C2; 80116594=401C61AA; 801165D4=3F32B8C2; 801165D4=401C61AA; 80116614=3F32B8C2; 80116614=401C61AA; 80116654=3F32B8C2; 80116654=401C61AA; 80116694=3F32B8C2; 80116694=401C61AA; 801166D4=3F32B8C2; 801166D4=401C61AA; 80116714=3F32B8C2; 80116714=401C61AA; 80116754=3F32B8C2; 80116754=401C61AA; 80116794=3F32B8C2; 80116794=401C61AA; 801167D4=3F32B8C2; 801167D4=401C61AA; 80116814=3F32B8C2; 80116814=401C61AA; 80116854=3F32B8C2; 80116854=401C61AA
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_language.h"
#include "native/nat_str.h"
#include "native/nat_stage.h"
void pp_view_records_reset_all(void);
s32 pp_text_font_set(s32 selection);
void pp_text_depth_set(f32 value);
void pp_text_color_set(s32 mode);
void pp_text_shadow_set(u32 first, u32 second);

void pp_options_hud_list_draw(void);
void (title_pos_calc)(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

/* the first view record is the projection title_pos_calc takes: nine matrix floats and the position, contiguous */
_Static_assert(offsetof(View, pos_24) == offsetof(View, rot_0) + 9 * sizeof(f32), "View.rot_0 and View.pos_24 are twelve consecutive floats");

/* the original's 8-byte frame: the two halfwords title_pos_calc writes (x at +0, y at +2) */
#define XY_SLOT NAT_FRAME_ADDR(8, 0)

/* the position of one list row (or of the list anchor) on the screen: the x and y of title_pos_calc */
static void row_pos(const f32 *node, s16 xy[2])
{
    (title_pos_calc)(0, node, views[0].rot_0, NULL, xy);
}

/* The value text of row `index`: the word of the string table (lang_text.strings) at the option's value plus the table's string offset. */
static u32 value_text(s32 value)
{
    return nat_be32(lang_text.strings, (u32)(value + nat_be16(lang_text.header, 32)) * 4u);
}

/* options_hud_list_draw @ 0x8010A8D0: draws the title and one row per HUD option (14 rows of the slide list arr_8011650C, the anchor is row 31). */
void pp_options_hud_list_draw(void)
{
    s32 index;
    s32 x;
    s32 y;
    s16 xy[2];
    u32 label;

    pp_text_depth_set(0.0f);
    justify_v = 1;
    justify = 0;
    pp_text_depth_set(3.232e4f);
    row_pos(arr_8011650C[31].pos, xy);
    x = xy[0];
    y = xy[1];
    rom_osRecvMesg(0x801461D0u, 0, 1);
    pp_text_font_set(13);
    rom_osSendMesg(0x801461D0u, 0, 0);
    pp_text_color_set(1);
    label = nat_be32(lang_text.strs, 50 * 4u);
    text_draw((s16)((u32)x - ((u32)text_width(label, (s16)-1) >> 1)), (s16)y, label);
    rom_osRecvMesg(0x801461D0u, 0, 1);
    pp_text_font_set(11);
    rom_osSendMesg(0x801461D0u, 0, 0);
    for (index = 0; index < 14; index++) {
        const arr_8011650C_t *row = &arr_8011650C[index];

        if ((row->ang > 0.6981317f && row->ang < 2.443461f) || row->alpha == 0)
            continue;
        screen_fade_set((f32)row->alpha);
        pp_text_depth_set(32384.0f);
        row_pos(row->pos, xy);
        x = xy[0] + 50;
        y = xy[1];
        switch (index) {
        case 1:
            options_row_draw(1, x, y, nat_be32(lang_text.strs, 13 * 4u), value_text(options.player_arrows));
            break;
        case 2:
            options_row_draw(2, x, y, nat_be32(lang_text.strs, 15 * 4u), value_text(options.value));
            break;
        case 3:
            options_row_draw(3, x, y, nat_be32(lang_text.strs, 16 * 4u), value_text(options.radar_on));
            break;
        case 4:
            options_row_draw(4, x, y, nat_be32(lang_text.strs, 17 * 4u), value_text(options.clock_on));
            break;
        case 5:
            options_row_draw(5, x, y, nat_be32(lang_text.strs, 18 * 4u), value_text(options.countdown_clock_on));
            break;
        case 6:
            options_row_draw(6, x, y, nat_be32(lang_text.strs, 19 * 4u), value_text(options.tach_on));
            break;
        case 7:
            options_row_draw(7, x, y, nat_be32(lang_text.strs, 20 * 4u), value_text(options.speedo_on));
            break;
        case 8:
            options_row_draw(8, x, y, nat_be32(lang_text.strs, 21 * 4u), value_text(options.odometer_on));
            break;
        case 9:
            options_row_draw(9, x, y, nat_be32(lang_text.strs, 22 * 4u), value_text(options.counters_on));
            break;
        case 10:
            options_row_draw(10, x, y, nat_be32(lang_text.strs, 23 * 4u), value_text(options.shifter_on));
            break;
        case 11:
            options_row_draw(11, x, y, nat_be32(lang_text.strs, 24 * 4u), value_text(options.metric));
            break;
        case 12:
            options_row_draw(12, x, y, nat_be32(lang_text.strs, 26 * 4u), value_text(options.wrong_way_on));
            break;
        case 13:
            options_row_draw(13, x, y, nat_be32(lang_text.strs, 14 * 4u), value_text(options.coin_display));
            break;
        case 0:
            options_row_draw(0, x, y, nat_be32(lang_text.strs, 25 * 4u), NAT_AT(arr_801164D0, nat_language_get()));
            break;
        }
    }
    pp_view_records_reset_all();
    justify_v = 3;
    justify = 0;
    screen_fade_set(-1.0f);
    pp_text_shadow_set(text_801146BC.menu_shadow_a, text_801146BC.menu_shadow_b);
    pp_text_depth_set(-1.0f);
}

PPRet pp_thunk_options_hud_list_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_hud_list_draw();
    return r;
}
const PPPortInfo pp_info_options_hud_list_draw = { "options_hud_list_draw", 0x8010A8D0u, "", 'v', 32, pp_thunk_options_hud_list_draw, 'g' };
