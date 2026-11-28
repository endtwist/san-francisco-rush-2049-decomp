/*
 * results_menu_row_blit_update — blit callback of one results-menu row.
 *
 * The blit's selector word (anim_id) holds the player (bits 12..15), the row count (bits 0..3) and the other row parameters; the row index is advanced
 * past row 8, which is skipped. Unless the player's record has port 5, it positions and updates the row's blits (UpdateBlit, RenameBlit,
 * title_pos_calc, stat_race_update) according to the enable flags of player_board_marks and the scroll position results_scroll[player].
 *
 * ROM: 0x800FF724 (1732 bytes)
 */
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"
#include "native/n64_stage.h"

/* the blit name "CONTROLS_SM": a string of the blit-name text block (board_texture_name_text), 0x714 bytes into it */
#define CONTROLS_SM_NAME (&board_texture_name_text[0x714])
void pp_UpdateBlit(Blit *spr);
void pp_RenameBlit(Blit *blit, const u8 *name, s32 preserve);
void stat_race_update(Blit *blt, s32 index, s32 hSize, s32 vSize);

void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

/* the first view record of a player is the projection title_pos_calc takes: nine matrix floats and the position, contiguous */
_Static_assert(offsetof(View, eye) == offsetof(View, orientation) + 9 * sizeof(f32), "View.orientation and View.eye are twelve consecutive floats");

/* the tables below are indexed by `player * N + row` in the original with a row that may leave its player's part: the flat index is kept and
 * only its end is tested */
static ResultsRow *result_row(s32 player, s32 row)
{
    return &ARRAY_AT(results_rows, player * 17 + row);
}

/* The enable flag of a row. The table is four players of ten rows; the original read on through the next player's flags and, for the last player,
 * past the table. A row from 10 on is hidden whatever its flag holds (the caller tests row < 10 next), so a read past the table is 0 here. */
static s8 row_flag(s32 player, s32 row)
{
    s32 flat = player * 10 + row;

    if (flat >= 40)
        return 0;
    return ARRAY_AT(ARRAY_AT(player_board_marks, flat / 10).on, flat % 10);     /* rows of 10 bytes: the original's address is the table's + flat */
}

/* the control kind of row `row` of the configuration `state` (four configurations of ten rows; a row is below 10 here, the others are hidden first) */
static s8 row_kind(s32 state, s32 row)
{
    s32 flat = state * 10 + row;

    return ARRAY_AT(ARRAY_AT(ctrl_config, flat / 10).values, flat % 10);     /* rows of 10 bytes: the original's address is the table's + flat */
}

/* where title_pos_calc puts a result row of `player` on the screen */
static void row_pos(s32 player, const ResultsRow *rec, s16 xy[2])
{
    title_pos_calc(player, rec->pos, ARRAY_AT(views, player).orientation, NULL, xy);
}

/* blit.anim_id is the selector (player bits 12..15, flags and the row count in the lower bits, the kind of the shown row bits 16..23). */
s32 pp_results_menu_row_blit_update(Blit *blit)
{
    u32 selector = blit->anim_id;
    s32 stat = (s32)((selector >> 4) & 15);          /* the row shows a statistic */
    s32 player = (s32)((selector >> 12) & 15);
    s32 shown = (s32)((selector >> 8) & 15);         /* a position pass is due */
    s32 count = (s32)(selector & 15);
    s32 last = (s32)(((selector >> 16) & 255) - 1);  /* the kind last drawn */
    s16 scroll = ARRAY_AT(results_scroll, player).position;
    s32 row = scroll + count - 1;
    f32 scale = board_layout.scale;
    s16 seen = 0;
    s16 pass = 0;
    s8 hidden;
    s8 want;
    s16 xy[2];

    if (nplayers >= 2)
        scale = board_layout.scale * 0.5f;
    while (seen < count) {
        if (scroll + pass == 8)
            row = row + 1;
        else
            seen = (s16)(seen + 1);
        pass = (s16)(pass + 1);
    }
    want = (s8)(ARRAY_AT(players, player).port == 5 || (stat != 0 && row_flag(player, row) == 0) || row >= 10 ||
                ARRAY_AT(player_board_active, player) == 0 || ncols < count);
    hidden = blit->hide;
    if (want != hidden) {
        blit->hide = want;
        pp_UpdateBlit(blit);
        hidden = blit->hide;
    }
    if (hidden != 0)
        return 1;
    if (shown != 0) {
        if (nplayers >= 2)
            pp_RenameBlit(blit, CONTROLS_SM_NAME, 0);       /* the blit name "CONTROLS_SM" of the second-player label */
        if (ARRAY_AT(player_board_built, player) != 0) {
            const ResultsRow *rec = result_row(player, row);

            row_pos(player, rec, xy);
            blit->x = (s16)pp_f2i_s32((f32)xy[0] + ((55.0f * scale) * 3.0e2f) / board_layout.depth);
            blit->y = (s16)(xy[1] - blit->height / 2);
            blit->alpha = rec->alpha;
        } else {
            const ResultsLayout *slot = &ARRAY_AT(results_layout, (nplayers - 1) * 4 + player);

            blit->x = (s16)(slot->x + 20);
            blit->y = (s16)(slot->y + count * 16 + 8);
        }
        if (stat != 0)
            blit->x = (s16)(blit->x + (nplayers == 1 ? 20 : 10));
        pp_UpdateBlit(blit);
        blit->anim_id = blit->anim_id & 16773375u;
        if (stat != 0) {
            s16 h = blit->height;

            blit->anim_id = (blit->anim_id & 65535u) | 1835008u;
            stat_race_update(blit, results_stat_id_extra, (s32)h, (s32)h);
        }
    }
    if (ARRAY_AT(player_board_built, player) != 0) {
        const ResultsRow *rec = result_row(player, row);
        u8 alpha;

        row_pos(player, rec, xy);
        blit->x = (s16)pp_f2i_s32((f32)xy[0] + ((75.0f * scale) * 3.0e2f) / board_layout.depth);
        blit->y = (s16)(xy[1] - blit->height / 2);
        blit->state = 32512;
        if (stat != 0)
            blit->x = (s16)(blit->x + (nplayers == 1 ? 20 : 10));
        alpha = rec->alpha;
        blit->alpha = alpha >= 255 ? 254 : alpha;
        hidden = blit->hide;
        want = (s8)(blit->alpha == 0);
        if (want != hidden) {
            blit->hide = want;
            pp_UpdateBlit(blit);
            hidden = blit->hide;
        }
        if (hidden != 0)
            return 1;
        pp_UpdateBlit(blit);
    } else {
        blit->alpha = 254;
        pp_UpdateBlit(blit);
    }
    if (stat == 0) {
        s8 kind = row_kind(ARRAY_AT(players, player).port, row);

        if (last != kind) {
            s32 next = kind + 1;
            s16 h;

            last = kind;
            blit->anim_id = (blit->anim_id & 65535u) | (u32)((next << 16) & 16711680);
            if (last == 25 && (row == 0 || row == 1))
                last = next;
            h = blit->height;
            stat_race_update(blit, ARRAY_AT(results_stat_ids, last), (s32)h, (s32)h);
        }
    }
    return 1;
}
