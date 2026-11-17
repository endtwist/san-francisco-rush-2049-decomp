/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : profile_coins_commit   ROM addr : 0x800CD798   size: 340 bytes
 *   source   : cloud/work/tiny_A80/profile_coins_commit.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in game/save/profile_coins_commit.c. */
#include "pp_rt.h"

void pp_profile_coins_commit(u32 handle, u8 mode);

/* profile_coins_commit @ 0x800CD798: mechanically ported by port.py */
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
