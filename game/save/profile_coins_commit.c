/*
 * profile_coins_commit — refreshes a track block checksum, marks coin flags dirty.
 *
 * Arguments are a profile handle and a mode (track) number. Modes 0-5 and 19-24
 * address a 96-byte race track block (19-24 are folded onto 0-5); modes 14-17
 * address a 64-byte stunt block; other modes do nothing. The block's checksum
 * word is recomputed over its data (92 or 60 bytes) and the checksum byte and the
 * 2-byte flag word 92 (or 60) bytes after it are marked dirty in the pak note.
 * For race blocks the same two ranges are also marked in the block 576 bytes
 * further on.
 *
 * ROM: 0x800CD798 (340 bytes)
 */
#include "pp_rt.h"

void pp_profile_coins_commit(u32 handle, u8 mode);

void pp_profile_coins_commit(u32 handle, u8 mode)
{
    {
        u32 data = pp_ld_u32(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/);
        u32 record;
        u32 hash;
        if ((mode >= 0 && mode < 6) || (mode >= 19 && mode < 25))
            {
                if (mode >= 19)
                    mode = (u8)(mode - 19);
                record = data + (u32)(mode * 96) * 1u;
                pp_st_u32(record + 140 * 1u, pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(record + 144 * 1u), pp_ai(92)));
                hash = record + 140 * 1u;
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(hash), pp_ai(1));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(hash + 92 * 1u), pp_ai(2));
                hash = record + 716 * 1u;
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(hash), pp_ai(1));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(hash + 92 * 1u), pp_ai(2));
            }
        else
            if (mode >= 14 && mode < 18)
                {
                    record = data + (u32)(mode * 64) * 1u;
                    pp_st_u32(record + 396 * 1u, pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(record + 400 * 1u), pp_ai(60)));
                    hash = record + 396 * 1u;
                    pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(hash), pp_ai(1));
                    pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(handle + 0 /*Handle.object*/) + 8 /*Object.lookup*/)), pp_ai(hash + 60 * 1u), pp_ai(2));
                }
    }
}

PPRet pp_thunk_profile_coins_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_coins_commit(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_coins_commit = { "profile_coins_commit", 0x800CD798u, "ii", 'v', 32, pp_thunk_profile_coins_commit, 'g' };
