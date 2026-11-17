/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : profile_stats_commit   ROM addr : 0x800CD8EC   size: 372 bytes
 *   source   : cloud/work/ipa-groups/codex_records_a90/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in game/save/profile_stats_commit.c. */
#include "pp_rt.h"

void pp_profile_stats_commit(u32 handle, u8 mode);

/* profile_stats_commit @ 0x800CD8EC: mechanically ported by port.py */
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
