/*
 * results_menu_row_blit_update — blit callback of one results-menu row.
 *
 * The blit's selector word (+44) holds the player (bits 12..15), the row count (bits 0..3) and the other row parameters; the row index is advanced past row 8, which is skipped. Unless the player's
 * record (0x8014A118 + 0x4C * player) has port 5, it positions and updates the row's blits (UpdateBlit, RenameBlit, title_pos_calc, stat_race_update) according to the enable bytes at 0x80149DA8 and the scroll
 * position 0x8014A100[player].
 *
 * ROM: 0x800FF724 (1732 bytes)
 *
 * Native: the blit is a Blit (anim_id is the selector word), the result rows are ResultsRow (position and alpha), the layout table ResultsLayout (rows of the
 * 24-byte records for one to four players, heap_types.spec), the enable bytes arr_80149DA8[].on, the control kinds ctrl_config[].values, the per-player byte
 * unk_8015418C; title_pos_calc is the native function (replayed from the call log under the harness, nat_stage.h), the blit callees take the blit's
 * N64 address. A table indexed `player * stride + row` keeps its flat index (a row past the player's part reads the next one, as in the original).
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"

s32 pp_results_menu_row_blit_update(Blit *blit);
void (title_pos_calc)(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);

/* the first view record of a player is the projection title_pos_calc takes: nine matrix floats and the position, contiguous */
_Static_assert(offsetof(View, pos_24) == offsetof(View, rot_0) + 9 * sizeof(f32), "View.rot_0 and View.pos_24 are twelve consecutive floats");

/* the original's 8-byte frame: the two halfwords title_pos_calc writes (x at +0, y at +2) */
#define XY_SLOT NAT_FRAME_ADDR(8, 0)

/* the tables below are indexed by `player * N + row` in the original with a row that may leave its player's part: the flat index is kept and
 * only its end is tested */
static ResultsRow *result_row(s32 player, s32 row)
{
    return &NAT_AT(results_rows, player * 17 + row);
}

/* The enable byte of a row. The table is four players of ten rows (0x80149DA8..0x80149DD0); the original read on through the next player's bytes and, for
 * the last player, past the table into the text buffer length. A row from 10 on is hidden whatever its byte holds (the caller tests row < 10 next), so a
 * read past the table is 0 here. */
static s8 row_flag(s32 player, s32 row)
{
    s32 flat = player * 10 + row;

    if (flat >= 40)
        return 0;
    return NAT_AT(arr_80149DA8, nat_index(flat, 40, __LINE__) / 10).on[flat % 10];
}

/* the control kind of row `row` of the configuration `state` (four configurations of ten rows; a row is below 10 here, the others are hidden first) */
static s8 row_kind(s32 state, s32 row)
{
    s32 flat = state * 10 + row;

    return NAT_AT(ctrl_config, nat_index(flat, 40, __LINE__) / 10).values[flat % 10];
}

/* where title_pos_calc puts a result row of `player` on the screen */
static void row_pos(s32 player, const ResultsRow *rec, s16 xy[2])
{
    NAT_CALL(title_pos_calc(player, nat_map_n64(rec->pos), nat_map_n64(&NAT_AT(views, player)), 0, XY_SLOT),
             (title_pos_calc)(player, rec->pos, NAT_AT(views, player).rot_0, NULL, xy),
             nat_local_s16v(XY_SLOT, xy, 2));
}

/* results_menu_row_blit_update @ 0x800FF724: blit callback of one results-menu row; blit.anim_id is the selector (player bits 12..15, flags and the row
 * count in the lower bits, the kind of the shown row bits 16..23). */
s32 pp_results_menu_row_blit_update(Blit *blit)
{
    u32 selector = blit->anim_id;
    s32 stat = (s32)((selector >> 4) & 15);          /* the row shows a statistic */
    s32 player = (s32)((selector >> 12) & 15);
    s32 shown = (s32)((selector >> 8) & 15);         /* a position pass is due */
    s32 count = (s32)(selector & 15);
    s32 last = (s32)(((selector >> 16) & 255) - 1);  /* the kind last drawn */
    s16 scroll = NAT_AT(results_scroll, player).position;
    s32 row = scroll + count - 1;
    f32 scale = unk_80112A9C.unk_0;
    s16 seen = 0;
    s16 pass = 0;
    s8 hidden;
    s8 want;
    s16 xy[2];

    if (nplayers >= 2)
        scale = unk_80112A9C.unk_0 * 0.5f;
    if (count > 0) {
        do {
            s32 skipped = 1;

            if (scroll + pass == 8)
                skipped = 0;
            if (skipped == 0)
                row = row + 1;
            else
                seen = (s16)(seen + 1);
            pass = (s16)(pass + 1);
        } while (seen < count);
    }
    want = (s8)(NAT_AT(players, player).port == 5);
    if (want == 0 && (stat == 0 || (want = (s8)(row_flag(player, row) == 0)) == 0)) {
        want = (s8)((row < 10) ^ 1);
        if (want == 0) {
            want = (s8)(NAT_AT(unk_8015418C, player) == 0);
            if (want == 0)
                want = (s8)(ncols < count);
        }
    }
    hidden = blit->hide;
    if (want != hidden) {
        blit->hide = want;
        UpdateBlit(nat_map_n64(blit));
        hidden = blit->hide;
    }
    if (hidden != 0)
        return 1;
    if (shown != 0) {
        if (nplayers >= 2)
            RenameBlit(nat_map_n64(blit), 0x80120234u, 0);       /* the ROM string of the second-player label */
        if (NAT_AT(arr_80154618, player) != 0) {
            const ResultsRow *rec = result_row(player, row);

            row_pos(player, rec, xy);
            blit->x = (s16)pp_f2i_s32((f32)xy[0] + ((55.0f * scale) * 3.0e2f) / mainui.layout_depth);
            blit->y = (s16)(xy[1] - blit->height / 2);
            blit->alpha = rec->alpha;
        } else {
            const ResultsLayout *slot = &NAT_AT(results_layout, (nplayers - 1) * 4 + player);

            blit->x = (s16)(slot->x + 20);
            blit->y = (s16)(slot->y + count * 16 + 8);
        }
        if (stat != 0)
            blit->x = (s16)(blit->x + (nplayers == 1 ? 20 : 10));
        UpdateBlit(nat_map_n64(blit));
        blit->anim_id = blit->anim_id & 16773375u;
        if (stat != 0) {
            s16 h = blit->height;

            blit->anim_id = (blit->anim_id & 65535u) | 1835008u;
            stat_race_update(nat_map_n64(blit), unk_801140E8, (s32)h, (s32)h);
        }
    }
    if (NAT_AT(arr_80154618, player) != 0) {
        const ResultsRow *rec = result_row(player, row);
        u8 alpha;

        row_pos(player, rec, xy);
        blit->x = (s16)pp_f2i_s32((f32)xy[0] + ((75.0f * scale) * 3.0e2f) / mainui.layout_depth);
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
            UpdateBlit(nat_map_n64(blit));
            hidden = blit->hide;
        }
        if (hidden != 0)
            return 1;
        UpdateBlit(nat_map_n64(blit));
    } else {
        blit->alpha = 254;
        UpdateBlit(nat_map_n64(blit));
    }
    if (stat == 0) {
        s8 kind = row_kind(NAT_AT(players, player).port, row);

        if (last != kind) {
            s32 next = kind + 1;
            s16 h;

            last = kind;
            blit->anim_id = (blit->anim_id & 65535u) | (u32)((next << 16) & 16711680);
            if (last == 25 && (row == 0 || row == 1))
                last = next;
            h = blit->height;
            stat_race_update(nat_map_n64(blit), NAT_AT(arr_8011407C, last), (s32)h, (s32)h);
        }
    }
    return 1;
}

PPRet pp_thunk_results_menu_row_blit_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_results_menu_row_blit_update((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_results_menu_row_blit_update = { "results_menu_row_blit_update", 0x800FF724u, "i", 'i', 32, pp_thunk_results_menu_row_blit_update, 'g' };
