/*
 * stats_totals_accumulate — adds one player's statistics into the running totals.
 *
 * Takes an object whose model holder points at a statistics record (returns at
 * once if there is none) and merges that record's five tables into the totals
 * tables in RDRAM:
 *   a: 12 rows of 96 bytes at 0x80150F88 (float total, nine u16 counts,
 *      u32 sum added; flag bits OR-ed)
 *   b: 4 rows of 64 bytes at 0x80151410 (two u32 maxima kept; total, counts
 *      and ten sums added; flags OR-ed)
 *   c: 8 rows of 12 bytes at 0x80151578 (four u16 counts added)
 *   d: 1 row of 24 bytes at 0x801515F8 (smallest non-zero float minimum kept;
 *      total and five counts added)
 *   e: 4 rows of 28 bytes at 0x80151618 (six u16 counts added, u16 maximum
 *      kept, u32 total added)
 *
 * ROM: 0x800F769C (1020 bytes)
 *
 * Native: the object, its model and the holder are handle records the model does not type, and the five totals tables are cut across
 * unrelated blocks of it. The function takes the handle chain and the totals as the typed shapes of records_rows.h (the registry
 * thunk builds them from the image and writes the changed bytes back; the caller passes the real records once the model has them).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat.h"
#include "save/records_rows.h"

typedef struct StatsHolder { const StatsTables *statistics; } StatsHolder;
typedef struct StatsModel { const StatsHolder *holder; } StatsModel;
typedef struct StatsObject { const StatsModel *model; } StatsObject;

void stats_totals_accumulate(const StatsObject *object, StatsTables *totals);

/* stats_totals_accumulate @ 0x800F769C */
void stats_totals_accumulate(const StatsObject *object, StatsTables *totals)
{
    const StatsTables *s;
    s32 i;
    s32 j;
    s32 k;
    if (!object->model->holder)
        return;
    s = object->model->holder->statistics;
    for (i = 0; i < 12; i++) {
        totals->a[NAT_IDX(i, 12)].total = totals->a[i].total + s->a[i].total;
        for (k = 0; k < 9; k++)
            totals->a[i].count[NAT_IDX(k, 9)] = (u16)(totals->a[i].count[k] + s->a[i].count[k]);
        totals->a[i].sum = totals->a[i].sum + s->a[i].sum;
        totals->a[i].flags = (u16)(totals->a[i].flags | s->a[i].flags);
    }
    for (i = 0; i < 4; i++) {
        (void)NAT_IDX(i, 4);
        if (totals->b[i].max0 < s->b[i].max0)
            totals->b[i].max0 = s->b[i].max0;
        if (totals->b[i].max1 < s->b[i].max1)
            totals->b[i].max1 = s->b[i].max1;
        totals->b[i].total = totals->b[i].total + s->b[i].total;
        totals->b[i].count0 = (u16)(totals->b[i].count0 + s->b[i].count0);
        totals->b[i].count1 = (u16)(totals->b[i].count1 + s->b[i].count1);
        for (j = 0; j < 10; j++)
            totals->b[i].sum[NAT_IDX(j, 10)] = totals->b[i].sum[j] + s->b[i].sum[j];
        totals->b[i].flags = (u16)(totals->b[i].flags | s->b[i].flags);
    }
    for (i = 0; i < 8; i++)
        for (k = 0; k < 4; k++)
            totals->c[NAT_IDX(i, 8)].count[NAT_IDX(k, 4)] = (u16)(totals->c[i].count[k] + s->c[i].count[k]);
    for (i = 0; i != 1; i++) {
        if (s->d[i].minimum > 0.0f && (totals->d[i].minimum == 0.0f || s->d[i].minimum < totals->d[i].minimum))
            totals->d[i].minimum = s->d[i].minimum;
        totals->d[i].total = totals->d[i].total + s->d[i].total;
        for (k = 0; k < 5; k++)
            totals->d[i].count[NAT_IDX(k, 5)] = (u16)(totals->d[i].count[k] + s->d[i].count[k]);
    }
    for (k = 0; k < 4; k++) {
        for (j = 0; j < 6; j++)
            totals->e[NAT_IDX(k, 4)].count[NAT_IDX(j, 6)] = (u16)(totals->e[k].count[j] + s->e[k].count[j]);
        if (totals->e[k].maximum < s->e[k].maximum)
            totals->e[k].maximum = s->e[k].maximum;
        totals->e[k].total = totals->e[k].total + s->e[k].total;
    }
}

PPRet pp_thunk_stats_totals_accumulate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 model = nat_peek_u32(a[0].v.i);
    u32 holder = model ? nat_peek_u32(model + 44u) : 0;
    u32 stats = holder ? nat_peek_u32(holder) : 0;
    StatsHolder h; StatsModel m; StatsObject o;
    StatsTables rec, totals;
    u8 raw_rec[RR_BYTES], raw_tot[RR_BYTES];
    StatsBases gb = stats_bases_global();
    memset(&rec, 0, sizeof rec);
    h.statistics = stats ? &rec : NULL;
    m.holder = holder ? &h : NULL;
    o.model = model ? &m : NULL;
    if (stats) {
        StatsBases rb = stats_bases_record(stats);
        stats_tables_get(&rb, &rec, raw_rec);
    }
    stats_tables_get(&gb, &totals, raw_tot);
    stats_totals_accumulate(&o, &totals);
    stats_tables_put(&gb, &totals, raw_tot);
    return r;
}
const PPPortInfo pp_info_stats_totals_accumulate = { "stats_totals_accumulate", 0x800F769Cu, "i", 'v', 32, pp_thunk_stats_totals_accumulate, 'g' };
