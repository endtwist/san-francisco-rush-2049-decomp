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

void pp_seq_program_map_build(u32 map, u32 record);

void pp_seq_program_map_build(u32 map, u32 record)
{
    {
        u8 index;
        for (index = 0; index < 128; index++)
            pp_st_u8(map + index * 1u, 255);
        index = 0;
        while (pp_ld_u8(record + 5 /*MapRecord.key*/) != 255)
            {
                pp_st_u8(map + pp_ld_u8(record + 5 /*MapRecord.key*/) * 1u, index);
                index++;
                ({ u32 _o = record; record += 8u; _o; });
            }
    }
}

PPRet pp_thunk_seq_program_map_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_program_map_build(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_seq_program_map_build = { "seq_program_map_build", 0x8001785Cu, "ii", 'v', 32, pp_thunk_seq_program_map_build, 'g' };
