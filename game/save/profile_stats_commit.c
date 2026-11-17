/*
 * profile_stats_commit — refreshes the checksum of one profile stats block.
 *
 * Arguments are a profile handle and a mode number. The block touched depends on
 * the mode: 0-5 and 19-24 a 96-byte track block (checksum word, then 92 bytes; the
 * 19-24 blocks lie in the second group at +716), 6-13 a 12-byte block at
 * +1476 + mode * 12 (checksum over 8 bytes), 14-17 a 64-byte block at
 * +396 + mode * 64 (checksum over 60 bytes) and anything else a 24-byte block at
 * +1212 + mode * 24 (checksum over 20 bytes). The checksum is recomputed and the
 * whole block marked dirty in the pak note.
 *
 * ROM: 0x800CD8EC (372 bytes)
 */
#include "pp_rt.h"

void pp_profile_stats_commit(u32 handle, u8 mode);

void pp_profile_stats_commit(u32 handle, u8 mode)
{
    {
        u32 data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        u32 record;
        if ((mode >= 0 && mode < 6) || (mode >= 19 && mode < 25))
            {
                if (mode >= 19)
                    record = data + (u32)(mode * 96) * 1u - 1108 * 1u;
                else
                    record = data + (u32)(mode * 96) * 1u + 140 * 1u;
                pp_st_u32(record, pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(record + 4 * 1u), pp_ai(92)));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(record), pp_ai(96));
            }
        else
            if (mode >= 6 && mode < 14)
                {
                    record = data + (u32)(mode * 12) * 1u;
                    pp_st_u32(record + 1476 * 1u, pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(record + 1480 * 1u), pp_ai(8)));
                    pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(record + 1476 * 1u), pp_ai(12));
                }
            else
                if (mode >= 14 && mode < 18)
                    {
                        record = data + (u32)(mode * 64) * 1u;
                        pp_st_u32(record + 396 * 1u, pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(record + 400 * 1u), pp_ai(60)));
                        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(record + 396 * 1u), pp_ai(64));
                    }
                else
                    {
                        record = data + (u32)(mode * 24) * 1u;
                        pp_st_u32(record + 1212 * 1u, pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(record + 1216 * 1u), pp_ai(20)));
                        pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(record + 1212 * 1u), pp_ai(24));
                    }
    }
}

PPRet pp_thunk_profile_stats_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_stats_commit(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_stats_commit = { "profile_stats_commit", 0x800CD8ECu, "ii", 'v', 32, pp_thunk_profile_stats_commit, 'g' };
