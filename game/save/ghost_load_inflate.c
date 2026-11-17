/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : menu_back
 *   ROM addr : 0x800CBE08   size: 132 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/menu_cc040_20261004/group.c : menu_back (draft_c, slice)
 *   oracle   : PASS 2/2 differentials (ghost2 results entries, args=s1); promoted by hand to gen/ in batch 15 lane F final (docs/116): the entries are fe15 captures (docs/108) appended to test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/save/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_ghost_load_inflate(u32 h);

/* menu_back @ 0x800CBE08: mechanically ported by port.py */
void pp_ghost_load_inflate(u32 h)
{
    {
        u32 m = pp_ld_u32(pp_ld_u32(pp_ld_u32(h) + 40 /*Obj.h40*/));
        s32 n;
        if (pp_ld_s32(m + 76 /*MenuData.buffer*/) == 0)
            {
                pp_st_u32(pp_ld_u32(h) + 36 /*Obj.h36*/, (u32)(s32)pp_call_i(0x800974ECu, "ii", "heap_alloc_clear", 2, pp_ai(0), pp_ai((u32)pp_ld_s32(m + 64 /*MenuData.tag*/))));
                pp_st_s32(m + 76 /*MenuData.buffer*/, pp_ld_s32(pp_ld_u32(pp_ld_u32(h) + 36 /*Obj.h36*/)));
                n = (s32)pp_call_i(0x8000697Cu, "iii", "inflate_ram", 3, pp_ai(m + 88 /*MenuData.data*/), pp_ai((u32)pp_ld_s32(m + 60 /*MenuData.size*/)), pp_ai((u32)pp_ld_s32(m + 76 /*MenuData.buffer*/)));
                pp_st_s32(m + 84 /*MenuData.count*/, pp_div_s32(n, 3));
                (s32)pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai((u32)pp_ld_s32(m + 76 /*MenuData.buffer*/)), pp_ai((u32)n));
                pp_st_s8(m + 5 /*MenuData.loaded*/, 1);
            }
    }
}

PPRet pp_thunk_ghost_load_inflate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ghost_load_inflate(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_load_inflate = { "ghost_load_inflate", 0x800CBE08u, "i", 'v', 32, pp_thunk_ghost_load_inflate, 'g' };
