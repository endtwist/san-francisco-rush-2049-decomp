/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : pak_notes_close_all
 *   ROM addr : 0x800A3640   size: 204 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w8b/pak_notes_close_all/b1.c:pak_notes_close_all (provisional candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/save/pak_notes_close_all.c. */
#include "pp_rt.h"

void pp_pak_notes_close_all(s32 index);

/* pak_notes_close_all @ 0x800A3640: mechanically ported by port.py */
void pp_pak_notes_close_all(s32 index)
{
    {
        u32 handle;
        u32 next;
        u32 object;
        u32 allocation;
        handle = pp_ld_u32(0x80144D60u + (u32)index * 16u + 8 /*List.head*/);
        while (handle != 0)
            {
                object = pp_ld_u32(handle + 0 /*Handle.object*/);
                next = pp_ld_u32(object + 0 /*Object.next*/);
                if (pp_ld_u32(object + 8 /*Object.func*/) != 0)
                    {
                        pp_call_v(pp_ld_u32(object + 8 /*Object.func*/), "i", "indirect", 1, pp_ai(handle));
                    }
                allocation = pp_ld_u32(object + 72 /*Object.allocation*/);
                if (allocation != 0)
                    {
                        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
                        pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(allocation), pp_ai(0));
                        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                        pp_st_u32(object + 72 /*Object.allocation*/, 0);
                    }
                pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80144D60u + pp_ld_u8(pp_ld_u32(handle + 0 /*Handle.object*/) + 16 /*Object.list*/) * 16u), pp_ai(handle));
                pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x801460E0u), pp_ai(handle), pp_ai(pp_ld_u32(0x801460E0u + 8 /*List.head*/)));
                handle = next;
            }
    }
}

PPRet pp_thunk_pak_notes_close_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_notes_close_all((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_notes_close_all = { "pak_notes_close_all", 0x800A3640u, "i", 'v', 32, pp_thunk_pak_notes_close_all, 'g' };
