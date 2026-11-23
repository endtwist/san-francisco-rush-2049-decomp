/*
 * results_standings_text — fills the standings table text of the results screen.
 *
 * For the 5 rows at standings_text (10 bytes each) it picks the name pointer (standings_names[i]) and formats a m:ss.mmm time with sprintf (formats at fmt_time_race and fmt_time_best). Rows without an entry (-1) get a random
 * name (table random_names, 55 entries) and a random time. It then refreshes the title box results_title_boxes.
 *
 * ROM: 0x800F0914 (1584 bytes)
 *
 * Native: the five text rows are StandingsText (10 bytes each, heap_types.spec; the original's sprintf wrote them through the table's own address), the ids and
 * times of the records are rank_ids[group].id[] / rank_weights[group].weight[], a name is a string pointer (a row of name_table, an entry of
 * the table of random names, or the name inside the profile slot a player handle names; the id of such a record is the handle itself, native/rank_id.h), the time is formatted by the text sprintf into the row ("%01d:%02d.%03d" in both cases).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_str.h"
#include "native/rank_id.h"
#include "render/rdl_text.h"
void pp_ui_box_move_record(const arr_80116DE4_t *box, s32 x1, s32 y1, s32 x2, s32 y2);    /* frontend/ui_box_move.c */

s32 pp_text_font_set(s32 selection);
s16 pp_text_line_height(void);

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
s32 pp_text_width(const u8 *str, s16 maxlen);   /* frontend/text_width.c */

/* IDO cvt.w.s-based float -> u32 (see header) */
static u32 w2_f2u(f32 x)
{
    if (x > -2147483648.0f && x < 2147483648.0f) {
        s32 r = (s32)x;                      /* trunc toward zero */
        return r < 0 ? 0xFFFFFFFFu : (u32)r;
    }
    f32 y = x - 2147483648.0f;               /* sub.s */
    if (y > -2147483648.0f && y < 2147483648.0f)
        return (u32)(s32)y | 0x80000000u;
    return 0xFFFFFFFFu;
}

static u32 w2_rand(u32 s) { return s * 0x41C64E6Du + 0x3039u; }

void pp_results_standings_text(void);

/* results_standings_text @ 0x800F0914: hand decompiled (wave2/loop) */
void pp_results_standings_text(void)
{
    s32 mirror = hhigh;
    s32 track = track_index;
    s32 kind;
    s32 row;
    f32 t;
    u32 seed;
    s32 i;

    results_80142528.records_group = (s16)((mirror ? 6 : 0) + track);
    kind = results.record_kind;
    row = results_80142528.records_group;
    t = NAT_AT(arr_8002E870, (mirror ? 0x13 : 0) + track);
    seed = w2_f2u(t * unk_801245B4);
    if (kind == 1) {
        s32 m;

        seed = w2_rand(seed);
        m = (s32)((seed >> 16) & 0x7FFF) % 2000;
        t = t + (1.0f + (f32)m / 1000.0f);
    }
    for (i = 0; i < 5; i++) {
        void *e = NAT_AT(rank_ids[NAT_IDX(row, 12)].id, kind * 5 + i);
        s32 name_row;
        u32 secs, ms;
        const u8 *fmt;

        if (rank_id_is_none(e)) {
            seed = w2_rand(seed);
            standings_names[i].name = NAT_AT(random_names, (s32)((seed >> 16) & 0x7FFF) % 55).name;
            seed = w2_rand(seed);
            t = t + (f32)((s32)((seed >> 16) & 0x7FFF) % 1000) / 1000.0f;
            secs = w2_f2u(t);
            ms = w2_f2u(t * 1000.0f) % 1000u;
            fmt = fmt_time_race;
        } else {
            name_row = rank_id_name_row_below(e, 0x15);
            if (name_row >= 0)
                standings_names[i].name = NAT_AT(name_table, name_row).chars;
            else
                standings_names[i].name = ((const ProfileRef *)rank_id_record(e))->slot->name;      /* the slot a player handle names: the name inside its profile slot */
            t = NAT_AT(rank_weights[NAT_IDX(row, 12)].weight, kind * 5 + i);
            secs = w2_f2u(t);
            seed = secs;
            ms = w2_f2u(t * 1000.0f) % 1000u;
            fmt = fmt_time_best;
        }
        {
            const RdlArg args[] = { { 'i', { .i = (s32)(secs / 60u) } }, { 'i', { .i = (s32)(secs % 60u) } }, { 'i', { .i = (s32)ms } }, { 0, { 0 } } };

            pp_text_sprintf((u8 *)&NAT_AT(standings_text, i), fmt, args);
        }
    }
    if (results_title_boxes[0].handle == NULL)
        return;
    nat_text_lock_take();
    pp_text_font_set(0xDu);
    nat_text_lock_give();
    {
        const u8 *obj = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x36) * 4u + (u32)(results.record_kind * 4));
        s32 width = pp_text_width(obj, -1);
        s32 sum = pp_text_line_height();
        s32 half = width / 2;

        pp_ui_box_move_record(results_title_boxes[0].handle, 0x98 - half, 6, half + 0xA8, sum + 0xE);
    }
}

PPRet pp_thunk_results_standings_text(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_standings_text();
    return r;
}
const PPPortInfo pp_info_results_standings_text = { "results_standings_text", 0x800F0914u, "", 'v', 32, pp_thunk_results_standings_text, 'o' };
