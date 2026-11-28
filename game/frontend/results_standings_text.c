/*
 * results_standings_text — fills the standings table text of the results screen.
 *
 * For the 5 rows of standings_text it picks the name pointer (standings_names[i]) and formats an m:ss.mmm time (fmt_time_race and fmt_time_best). Rows
 * without an entry (-1) get a random name (random_names, 55 entries) and a random time. It then refreshes the title box results_title_boxes[0].
 *
 * ROM: 0x800F0914 (1584 bytes)
 */
#include "native/types.h"
#include "native/host.h"
#include "native/array_bounds.h"
#include "native/array_idx.h"
#include "native/lang_table.h"
#include "native/rank_id.h"
#include "render/rdl_text.h"
#include "frontend/text_native.h"
#include "frontend/float_convert.h"

s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

/* the linear congruential step of the original's rand() */
static u32 rand_next(u32 s) { return s * 0x41C64E6Du + 0x3039u; }

void pp_results_standings_text(void)
{
    s32 mirror = hhigh;
    s32 track = track_index;
    s32 kind;
    s32 row;
    f32 t;
    u32 seed;
    s32 i;

    results_records.records_group = (s16)((mirror ? 6 : 0) + track);
    kind = results.record_kind;
    row = results_records.records_group;
    t = ARRAY_AT(record_base_times, (mirror ? 0x13 : 0) + track);
    seed = f32_to_u32(t * record_seed_scale);
    if (kind == 1) {
        s32 m;

        seed = rand_next(seed);
        m = (s32)((seed >> 16) & 0x7FFF) % 2000;
        t = t + (1.0f + (f32)m / 1000.0f);
    }
    for (i = 0; i < 5; i++) {
        IndexUnion e = ARRAY_AT(rank_ids[ARRAY_IDX(row, 12)].id, kind * 5 + i);
        s32 name_row;
        u32 secs, ms;
        const u8 *fmt;

        if (rank_id_is_none(e)) {
            seed = rand_next(seed);
            ARRAY_AT(standings_names, i).name = ARRAY_AT(random_names, (s32)((seed >> 16) & 0x7FFF) % 55).name;
            seed = rand_next(seed);
            t = t + (f32)((s32)((seed >> 16) & 0x7FFF) % 1000) / 1000.0f;
            secs = f32_to_u32(t);
            ms = f32_to_u32(t * 1000.0f) % 1000u;
            fmt = fmt_time_race;
        } else {
            name_row = rank_id_name_row_below(e, 0x15);
            if (name_row >= 0)
                ARRAY_AT(standings_names, i).name = ARRAY_AT(name_table, name_row).chars;
            else
                ARRAY_AT(standings_names, i).name = ((const ProfileRef *)rank_id_record(e))->slot->name;      /* the slot a player handle names: the name inside its profile slot */
            t = ARRAY_AT(rank_weights[ARRAY_IDX(row, 12)].weight, kind * 5 + i);
            secs = f32_to_u32(t);
            seed = secs;
            ms = f32_to_u32(t * 1000.0f) % 1000u;
            fmt = fmt_time_best;
        }
        {
            const RdlArg args[] = { { 'i', { .i = (s32)(secs / 60u) } }, { 'i', { .i = (s32)(secs % 60u) } }, { 'i', { .i = (s32)ms } }, { 0, { 0 } } };

            pp_text_sprintf((u8 *)&ARRAY_AT(standings_text, i), fmt, args);
        }
    }
    if (results_title_boxes[0].handle == NULL)
        return;
    text_mutex_take();
    pp_text_font_set(0xDu);
    text_mutex_give();
    {
        const u8 *obj = lang_table_string(lang_text.strings, (u32)bytes_be16(lang_text.header, 0x36) * 4u + (u32)(results.record_kind * 4));
        s32 width = pp_text_width(obj, -1);
        s32 sum = pp_text_line_height();
        s32 half = width / 2;

        pp_ui_box_move_record(results_title_boxes[0].handle, 0x98 - half, 6, half + 0xA8, sum + 0xE);
    }
}
