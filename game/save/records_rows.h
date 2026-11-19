/*
 * records_rows.h -- the rows of the records and statistics tables, as the functions of game/save use them.
 *
 * The game keeps its totals in five tables (12 track rows of 96 bytes, 4 rows of 64, 8 of 12, 1 of 24 and 4 of 28) and a player's
 * save data holds the same five at +140 in one run, so the same row types serve both. The native model cuts these tables into
 * several unrelated placeholder blocks (one home per byte, overlapping blocks), so no array of it covers a table; the functions take
 * the tables as the typed shapes below (native layout, only the members the functions use), and the registry thunk
 * decodes them from the image (stats_tables_get) and writes the changed bytes back (stats_tables_put). The shapes are replaced
 * by the model's own record types and the thunk side goes when the model keeps the tables whole.
 */
#ifndef RECORDS_ROWS_H
#define RECORDS_ROWS_H
#include "pp_rt.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

typedef struct TrackRow {      /* 96 bytes: the top five times of three classes, then the totals */
    f32 times[3][5];           /* +4 + 20 * class + 4 * rank: seconds, 0 = empty slot */
    f32 total;                 /* +64 */
    u16 count[9];              /* +68 */
    u32 sum;                   /* +88 */
    u16 flags;                 /* +92 */
} TrackRow;
typedef struct StatsRowB {     /* 64 bytes */
    u32 max0;                  /* +4 */
    u32 max1;                  /* +8 */
    u32 total;                 /* +12 */
    u16 count0;                /* +16 */
    u16 count1;                /* +18 */
    u32 sum[10];               /* +20 */
    u16 flags;                 /* +60 */
} StatsRowB;
typedef struct StatsRowC {     /* 12 bytes */
    u16 count[4];              /* +4 */
} StatsRowC;
typedef struct StatsRowD {     /* 24 bytes */
    f32 minimum;               /* +4 */
    f32 total;                 /* +8 */
    u16 count[5];              /* +12 */
} StatsRowD;
typedef struct StatsRowE {     /* 28 bytes */
    u16 count[6];              /* +4 */
    u16 maximum;               /* +16 */
    u32 total;                 /* +24 */
} StatsRowE;
typedef struct StatsTables {
    TrackRow a[12];
    StatsRowB b[4];
    StatsRowC c[8];
    StatsRowD d[1];
    StatsRowE e[4];
} StatsTables;

/* handles of the entries that own the best times, [track][class][rank], 0xFFFFFFFF = none (0x80151690, 60 bytes a track) */
typedef struct RecordOwners {
    u32 entry[12][3][5];
} RecordOwners;

#define RR_A_BYTES 1152u
#define RR_B_BYTES 256u
#define RR_C_BYTES 96u
#define RR_D_BYTES 24u
#define RR_E_BYTES 112u
#define RR_BYTES (RR_A_BYTES + RR_B_BYTES + RR_C_BYTES + RR_D_BYTES + RR_E_BYTES)

static inline u32 rr_u32(const u8 *b, unsigned o) { return (u32)b[o] << 24 | (u32)b[o + 1] << 16 | (u32)b[o + 2] << 8 | b[o + 3]; }
static inline u16 rr_u16(const u8 *b, unsigned o) { return (u16)((u32)b[o] << 8 | b[o + 1]); }
static inline f32 rr_f32(const u8 *b, unsigned o) { u32 v = rr_u32(b, o); f32 f; memcpy(&f, &v, sizeof f); return f; }
static inline void rw_u32(u8 *b, unsigned o, u32 v) { b[o] = (u8)(v >> 24); b[o + 1] = (u8)(v >> 16); b[o + 2] = (u8)(v >> 8); b[o + 3] = (u8)v; }
static inline void rw_u16(u8 *b, unsigned o, u16 v) { b[o] = (u8)(v >> 8); b[o + 1] = (u8)v; }
static inline void rw_f32(u8 *b, unsigned o, f32 f) { u32 v; memcpy(&v, &f, sizeof v); rw_u32(b, o, v); }

/* the five tables of `t` from the bytes raw (a, b, c, d, e one after the other) and back into those bytes */
static inline void stats_tables_decode(const u8 *raw, StatsTables *t)
{
    unsigned i, j, k;
    const u8 *p = raw;
    for (i = 0; i < 12; i++, p += 96) {
        for (j = 0; j < 3; j++)
            for (k = 0; k < 5; k++)
                t->a[i].times[j][k] = rr_f32(p, 4 + 20 * j + 4 * k);
        t->a[i].total = rr_f32(p, 64);
        for (k = 0; k < 9; k++)
            t->a[i].count[k] = rr_u16(p, 68 + 2 * k);
        t->a[i].sum = rr_u32(p, 88);
        t->a[i].flags = rr_u16(p, 92);
    }
    for (i = 0; i < 4; i++, p += 64) {
        t->b[i].max0 = rr_u32(p, 4);
        t->b[i].max1 = rr_u32(p, 8);
        t->b[i].total = rr_u32(p, 12);
        t->b[i].count0 = rr_u16(p, 16);
        t->b[i].count1 = rr_u16(p, 18);
        for (k = 0; k < 10; k++)
            t->b[i].sum[k] = rr_u32(p, 20 + 4 * k);
        t->b[i].flags = rr_u16(p, 60);
    }
    for (i = 0; i < 8; i++, p += 12)
        for (k = 0; k < 4; k++)
            t->c[i].count[k] = rr_u16(p, 4 + 2 * k);
    t->d[0].minimum = rr_f32(p, 4);
    t->d[0].total = rr_f32(p, 8);
    for (k = 0; k < 5; k++)
        t->d[0].count[k] = rr_u16(p, 12 + 2 * k);
    p += 24;
    for (i = 0; i < 4; i++, p += 28) {
        for (k = 0; k < 6; k++)
            t->e[i].count[k] = rr_u16(p, 4 + 2 * k);
        t->e[i].maximum = rr_u16(p, 16);
        t->e[i].total = rr_u32(p, 24);
    }
}

static inline void stats_tables_encode(const StatsTables *t, u8 *raw)
{
    unsigned i, j, k;
    u8 *p = raw;
    for (i = 0; i < 12; i++, p += 96) {
        for (j = 0; j < 3; j++)
            for (k = 0; k < 5; k++)
                rw_f32(p, 4 + 20 * j + 4 * k, t->a[i].times[j][k]);
        rw_f32(p, 64, t->a[i].total);
        for (k = 0; k < 9; k++)
            rw_u16(p, 68 + 2 * k, t->a[i].count[k]);
        rw_u32(p, 88, t->a[i].sum);
        rw_u16(p, 92, t->a[i].flags);
    }
    for (i = 0; i < 4; i++, p += 64) {
        rw_u32(p, 4, t->b[i].max0);
        rw_u32(p, 8, t->b[i].max1);
        rw_u32(p, 12, t->b[i].total);
        rw_u16(p, 16, t->b[i].count0);
        rw_u16(p, 18, t->b[i].count1);
        for (k = 0; k < 10; k++)
            rw_u32(p, 20 + 4 * k, t->b[i].sum[k]);
        rw_u16(p, 60, t->b[i].flags);
    }
    for (i = 0; i < 8; i++, p += 12)
        for (k = 0; k < 4; k++)
            rw_u16(p, 4 + 2 * k, t->c[i].count[k]);
    rw_f32(p, 4, t->d[0].minimum);
    rw_f32(p, 8, t->d[0].total);
    for (k = 0; k < 5; k++)
        rw_u16(p, 12 + 2 * k, t->d[0].count[k]);
    p += 24;
    for (i = 0; i < 4; i++, p += 28) {
        for (k = 0; k < 6; k++)
            rw_u16(p, 4 + 2 * k, t->e[i].count[k]);
        rw_u16(p, 16, t->e[i].maximum);
        rw_u32(p, 24, t->e[i].total);
    }
}

/* the bases of the five tables of one container (N64 addresses) */
typedef struct StatsBases { u32 a, b, c, d, e; } StatsBases;
static inline StatsBases stats_bases_record(u32 rec) { StatsBases s = { rec + 140u, rec + 1292u, rec + 1548u, rec + 1644u, rec + 1668u }; return s; }
static inline StatsBases stats_bases_global(void) { StatsBases s = { 0x80150F88u, 0x80151410u, 0x80151578u, 0x801515F8u, 0x80151618u }; return s; }

static inline void stats_tables_get(const StatsBases *s, StatsTables *t, u8 *raw)
{
    nat_bytes_get(s->a, raw, RR_A_BYTES);
    nat_bytes_get(s->b, raw + RR_A_BYTES, RR_B_BYTES);
    nat_bytes_get(s->c, raw + RR_A_BYTES + RR_B_BYTES, RR_C_BYTES);
    nat_bytes_get(s->d, raw + RR_A_BYTES + RR_B_BYTES + RR_C_BYTES, RR_D_BYTES);
    nat_bytes_get(s->e, raw + RR_A_BYTES + RR_B_BYTES + RR_C_BYTES + RR_D_BYTES, RR_E_BYTES);
    stats_tables_decode(raw, t);
}

/* `raw` holds the bytes stats_tables_get read; the shape's members are encoded over them and the bytes that changed written back */
static inline void stats_tables_put(const StatsBases *s, const StatsTables *t, const u8 *raw0)
{
    u8 raw[RR_BYTES];
    memcpy(raw, raw0, RR_BYTES);
    stats_tables_encode(t, raw);
    nat_bytes_put(s->a, raw, raw0, RR_A_BYTES);
    nat_bytes_put(s->b, raw + RR_A_BYTES, raw0 + RR_A_BYTES, RR_B_BYTES);
    nat_bytes_put(s->c, raw + RR_A_BYTES + RR_B_BYTES, raw0 + RR_A_BYTES + RR_B_BYTES, RR_C_BYTES);
    nat_bytes_put(s->d, raw + RR_A_BYTES + RR_B_BYTES + RR_C_BYTES, raw0 + RR_A_BYTES + RR_B_BYTES + RR_C_BYTES, RR_D_BYTES);
    nat_bytes_put(s->e, raw + RR_A_BYTES + RR_B_BYTES + RR_C_BYTES + RR_D_BYTES, raw0 + RR_A_BYTES + RR_B_BYTES + RR_C_BYTES + RR_D_BYTES, RR_E_BYTES);
}

/* the owner table from / to the image (180 words at 0x80151690) */
static inline void record_owners_get(RecordOwners *o, u8 *raw)
{
    unsigned i;
    nat_bytes_get(0x80151690u, raw, 720);
    for (i = 0; i < 180; i++)
        ((u32 *)o->entry)[i] = rr_u32(raw, 4 * i);
}

static inline void record_owners_put(const RecordOwners *o, const u8 *raw0)
{
    u8 raw[720];
    unsigned i;
    memcpy(raw, raw0, 720);
    for (i = 0; i < 180; i++)
        rw_u32(raw, 4 * i, ((const u32 *)o->entry)[i]);
    nat_bytes_put(0x80151690u, raw, raw0, 720);
}
#endif
