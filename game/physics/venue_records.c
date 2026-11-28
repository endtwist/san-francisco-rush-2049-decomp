/*
 * venue_records -- the category state records of the venue as typed records in their placement.
 *
 * The original keeps the records of a category in a pool (heap memory of venue_pool_count[c] records the venue load allocates, venue_pool_base[c]
 * its first record) or in a static table (venue_static_state[c]), venue_stride[c] bytes apart. An object takes the record its category's pool
 * cursor names (venue_pool_next[c], the cursor then moves one record on; a battle pickup takes the record a slot index past the cursor) or the
 * record of the static table its descriptor names. Here a pool record is the typed record of its category (venue_native.h: venue_record_sid) at
 * the cursor's place, an address of the pool memory as the original's (nat_table.h): no table base is read for it, as the original reads none. The
 * original address of a record is asked for by the one reader of its low byte (race_car_tracked: venue_record_n64): the origin of its place in the
 * pool memory (heap_payload_origin) or of its element of the static table.
 *
 * ROM: none (C helper)
 */
#include "physics/venue_native.h"

static u32 table_stride(s32 category)
{
    return (u32)venue_stride[nat_idx(category, VENUE_CATEGORIES)];
}

/* venue_static_state is program data, the same words in every state: category 0's table is venue_static_spin (AngleVec records, venue_stride[0]
 * = 12 bytes apart); the tables of categories 1 and 2 (venue_static_lists) are named by no object model: every model whose category has a record
 * and that takes it from the static table (flag 8 clear, category below 7) is of category 0 (object_models). */
#define VENUE_STATIC_SPIN_RECORDS 6
#define VENUE_STATIC_SPIN_ORIGIN 0x80118D70u   /* origin: venue_static_state.p[0] (venue_static_spin) */

void *venue_static_record(s32 category, s32 index)
{
    if (category != 0 || table_stride(0) != 12u)
        pp_fault("venue_static_record: a static record of a category no object model names", (u32)category);
    return &venue_static_spin[nat_idx(index, VENUE_STATIC_SPIN_RECORDS)];
}

static int is_static_spin(const void *record)
{
    const AngleVec *spin = (const AngleVec *)record;

    return spin >= &venue_static_spin[0] && spin < &venue_static_spin[VENUE_STATIC_SPIN_RECORDS];
}

/* The spin record of a category 0 object: an AngleVec of venue_static_spin (the static table) or the AngleVec view of its pool record. */
const AngleVec *venue_spin(const void *record)
{
    if (is_static_spin(record))
        return (const AngleVec *)record;
    return NAT_RECORD_AT(AngleVec, record);
}

/* The original's address of a record: its element of venue_static_spin, or its place in the pool memory. */
u32 venue_record_n64(const void *record)
{
    if (record == NULL)
        return 0u;
    if (is_static_spin(record))
        return VENUE_STATIC_SPIN_ORIGIN + 12u * (u32)((const AngleVec *)record - &venue_static_spin[0]);
    return heap_payload_origin(record);
}

/* The record `offset` records past the pool cursor of a category: the typed record of the category at that place, or the bare place for a
 * category with no record type. */
void *venue_pool_cursor_record(s32 category, s32 offset)
{
    const s32 c = nat_idx(category, VENUE_CATEGORIES);
    const s32 sid = venue_record_sid(c);

    if (sid >= 0)
        return nat_table_record(sid, venue_pool_next.p[c], offset, table_stride(c));
    return nat_table_place(venue_pool_next.p[c], offset, table_stride(c));
}

void venue_pool_cursor_advance(s32 category)
{
    const s32 c = nat_idx(category, VENUE_CATEGORIES);

    venue_pool_next.p[c] = nat_table_place(venue_pool_next.p[c], 1, table_stride(c));
}

/* part 0 (the angular velocity) or 1 (the velocity, 12 bytes on) of a category 2 motion record: the AngleVec views at the record's place */
AngleVec *venue_motion(const void *record, s32 part)
{
    return NAT_TABLE_RECORD(AngleVec, record, nat_idx(part, 2), 12u);
}
