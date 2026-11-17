/*
 * pak_notes_close_all — closes every open note of a port.
 *
 * For each handle on the port's list (0x80144D60 + index * 16, head at
 * +8): calls the object's callback (+8) with the handle if set, frees the
 * image (+72) under the 0x80152770 lock, removes the handle from the
 * list and puts it on the free list at 0x801460E0.
 *
 * ROM: 0x800A3640 (204 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_pak_notes_close_all(s32 index);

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
                        rom_osRecvMesg(0x80152770u, 0, 1);
                        heap_free(allocation, 0);
                        rom_osSendMesg(0x80152770u, 0, 0);
                        pp_st_u32(object + 72 /*Object.allocation*/, 0);
                    }
                list_remove(0x80144D60u + pp_ld_u8(pp_ld_u32(handle + 0 /*Handle.object*/) + 16 /*Object.list*/) * 16u, handle);
                list_insert_before(0x801460E0u, handle, pp_ld_u32(0x801460E0u + 8 /*List.head*/));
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
