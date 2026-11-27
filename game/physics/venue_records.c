/*
 * venue_records -- the category state records of the venue as typed records in their placement.
 *
 * The original keeps the records of a category in a pool (venue_pool_base[c], heap memory of venue_pool_count[c] records) or in a static table
 * (venue_static_state[c]), venue_stride[c] bytes apart: record i sits at the table's base plus i times the stride. Here each table is an array of
 * the typed records of the category (venue_native.h: venue_record_sid), made once per table as the venue code asks for them, so a record's index
 * is its position in the array and its place is the table's plus the index times the stride (nat_table.h): arithmetic of the placement. The
 * original address of a record is asked for by the one reader of its low byte (race_car_tracked: venue_record_n64): the origin of its table (a pool
 * is a heap payload: heap_payload_origin; a static table: venue_static_origin) plus its index times the stride. The arrays follow the tables: a table
 * whose base moved (the next venue's pools) starts again.
 *
 * ROM: none (C helper)
 */
#include "physics/venue_native.h"

#define VENUE_TABLE_RECORDS 128     /* the most records of a category table (venue_pool_count is an s8: at most 127; the static tables are shorter) */

typedef struct VenueTable {
    const void *base;                         /* the table's base pointer when the array was made (venue_pool_base / venue_static_state) */
    void *record[VENUE_TABLE_RECORDS];        /* the typed records, by index (NULL: not made yet) */
    AngleVec *velocity[VENUE_TABLE_RECORDS];  /* category 2: the second AngleVec of the motion record */
} VenueTable;

static VenueTable venue_tables[2][VENUE_CATEGORIES];   /* [0] the static tables, [1] the pools */

u32 heap_payload_origin(const void *payload);   /* native/nat_heap.h: the original's address of a byte of a heap payload */

/* The original's address of the static table of a category: venue_static_state is data of the program, the same words in every state (the
 * tables of categories 0, 1 and 2; the others are NULL, 0). Category 0's table is venue_static_spin. */
static u32 venue_static_origin(s32 category)
{
    static const u32 origin[VENUE_CATEGORIES] = {
        0x80118D70u,   /* origin: venue_static_state.p[0] (venue_static_spin) */
        0x80118DB8u,   /* origin: venue_static_state.p[1] */
        0x80118DC4u,   /* origin: venue_static_state.p[2] */
        0u, 0u, 0u, 0u, 0u,
    };

    return origin[nat_idx(category, VENUE_CATEGORIES)];
}

static u32 table_stride(s32 category)
{
    return (u32)venue_stride[nat_idx(category, VENUE_CATEGORIES)];
}

/* Record `index` of the static table of a category. venue_static_state is program data, the same words in every state: category 0's table is
 * venue_static_spin (AngleVec records, venue_stride[0] = 12 bytes apart); the tables of categories 1 and 2 (venue_static_lists) are named by no
 * object model: every model whose category has a record and that takes it from the static table (flag 8 clear, category below 7) is of
 * category 0 (object_models). */
#define VENUE_STATIC_SPIN_RECORDS 6
static void *venue_static_record(s32 category, s32 index)
{
    if (category != 0 || table_stride(0) != 12u)
        pp_fault("venue_record: a static record of a category no object model names", (u32)category);
    return &venue_static_spin[nat_idx(index, VENUE_STATIC_SPIN_RECORDS)];
}

static const void *table_base(s32 pooled, s32 category)
{
    return pooled ? venue_pool_base.p[category] : venue_static_state.p[category];
}

static VenueTable *venue_table(s32 pooled, s32 category)
{
    VenueTable *t = &venue_tables[pooled != 0][nat_idx(category, VENUE_CATEGORIES)];
    const void *base = table_base(pooled, category);

    if (t->base != base) {
        memset(t, 0, sizeof *t);
        t->base = base;
    }
    return t;
}

/* the original's address of record `index` of a table */
static u32 table_n64(s32 pooled, s32 category, s32 index)
{
    const u32 origin = pooled ? heap_payload_origin(table_base(1, category)) : venue_static_origin(category);

    return origin + (u32)(venue_stride[nat_idx(category, VENUE_CATEGORIES)] * index);
}

void *venue_record(s32 category, s32 pooled, s32 index)
{
    VenueTable *t = venue_table(pooled, category);
    const s32 i = nat_idx(index, VENUE_TABLE_RECORDS);
    const s32 sid = venue_record_sid(category);

    if (t->record[i] == NULL) {
        if (!pooled)
            t->record[i] = venue_static_record(category, i);
        else
            t->record[i] = sid >= 0 ? nat_table_record(sid, table_base(1, category), i, table_stride(category))
                                    : nat_table_place(table_base(1, category), i, table_stride(category));
    }
    return t->record[i];
}

/* The spin record of a category 0 object: an AngleVec of venue_static_spin (the static table) or the AngleVec view of its pool record. */
const AngleVec *venue_spin(const void *record)
{
    const AngleVec *spin = (const AngleVec *)record;

    if (spin >= &venue_static_spin[0] && spin < &venue_static_spin[VENUE_STATIC_SPIN_RECORDS])
        return spin;
    return NAT_RECORD_AT(AngleVec, record);
}

/* the table and index of a record the venue code made, or 0 */
static int venue_record_place(const void *record, s32 *pooled, s32 *category, s32 *index)
{
    for (s32 p = 0; p < 2; p++) {
        for (s32 c = 0; c < VENUE_CATEGORIES; c++) {
            const VenueTable *t = &venue_tables[p][c];

            if (t->base == NULL || t->base != table_base(p, c))
                continue;
            for (s32 i = 0; i < VENUE_TABLE_RECORDS; i++) {
                if (t->record[i] == record) {
                    *pooled = p, *category = c, *index = i;
                    return 1;
                }
            }
        }
    }
    return 0;
}

u32 venue_record_n64(const void *record)
{
    s32 pooled, category, index;

    if (record == NULL)
        return 0u;
    if (venue_record_place(record, &pooled, &category, &index))
        return table_n64(pooled, category, index);
    /* a record the venue code did not ask for here (a state taken over from an image): the pool record at its place is that object */
    for (category = 0; category < VENUE_CATEGORIES; category++) {
        if (venue_pool_base.p[category] == NULL || venue_record_sid(category) < 0)
            continue;
        for (index = 0; index < venue_pool_count[category]; index++) {
            if (venue_record(category, 1, index) == record)
                return table_n64(1, category, index);
        }
    }
    pp_fault("venue_record_n64: the record is no record of a venue table", 0u);
    return 0u;
}

s32 venue_pool_cursor_index(s32 category)
{
    const u32 stride = table_stride(category);

    return stride ? nat_table_index(venue_pool_base.p[category], venue_pool_next.p[category], stride) : 0;
}

void venue_pool_cursor_advance(s32 category)
{
    const s32 c = nat_idx(category, VENUE_CATEGORIES);

    venue_pool_next.p[c] = nat_table_place(venue_pool_next.p[c], 1, table_stride(c));
}

AngleVec *venue_motion(const void *record, s32 part)
{
    s32 pooled, category, index;

    if (record != NULL && venue_record_place(record, &pooled, &category, &index)) {
        VenueTable *t = &venue_tables[pooled][category];

        if (nat_idx(part, 2) == 0)
            return (AngleVec *)t->record[index];      /* the category 2 record is its first AngleVec */
        if (t->velocity[index] == NULL)
            t->velocity[index] = NAT_TABLE_RECORD(AngleVec, t->record[index], 1, 12u);
        return t->velocity[index];
    }
    return NAT_TABLE_RECORD(AngleVec, record, nat_idx(part, 2), 12u);
}
