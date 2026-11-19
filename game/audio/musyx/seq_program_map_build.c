/*
 * seq_program_map_build — MusyX sequencer: builds a 128-entry program map.
 *
 * Fills `map` with 0xFF, then for each 8-byte record of the bank (the list
 * ends at a record whose key byte at offset 5 is 0xFF) stores the record's
 * index at the entry for its key.
 *
 * ROM: 0x8001785C (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"

void pp_seq_program_map_build(u8 *map, const u8 *record);

/* Builds the program map of a bank: every program starts unmapped (255); the key of each 8-byte map record (up to the record whose key is
 * 255) gets the index of its record. The map has 128 entries. */
void pp_seq_program_map_build(u8 *map, const u8 *record)
{
    u8 index;
    for (index = 0; index < 128; index++)
        map[index] = 255;
    index = 0;
    while (record[5] != 255) {
        NAT_AT(((u8(*)[128])map)[0], record[5]) = index;
        index++;
        record += 8;
    }
}

PPRet pp_thunk_seq_program_map_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_program_map_build((u8 *)nat_map_host(a[0].v.i), mxr_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_seq_program_map_build = { "seq_program_map_build", 0x8001785Cu, "ii", 'v', 32, pp_thunk_seq_program_map_build, 'g' };
