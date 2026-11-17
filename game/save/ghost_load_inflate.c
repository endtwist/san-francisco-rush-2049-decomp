/*
 * ghost_load_inflate — inflates a saved ghost into RAM on first use.
 *
 * `h` is a pointer to an object whose data block (the MenuData reached
 * through its +40 field) describes the ghost. If the data block has no
 * buffer yet, one is allocated with heap_handle_alloc using the block's tag
 * and stored in the object (+36) and the block (+76). The compressed data
 * at block +88, with its size from +60, is inflated into it through
 * inflate_ram; the entry count (+84) is set to the inflated byte count
 * divided by 3, the pak block checksum routine (0x800B466C) is run on the
 * buffer and the block is marked loaded (+5). Does nothing when a buffer
 * already exists.
 *
 * ROM: 0x800CBE08 (132 bytes)
 */
#include "pp_rt.h"

void pp_ghost_load_inflate(u32 h);

void pp_ghost_load_inflate(u32 h)
{
    {
        u32 m = pp_ld_u32(pp_ld_u32(pp_ld_u32(h) + 40 /*Obj.h40*/));
        s32 n;
        if (pp_ld_s32(m + 76 /*MenuData.buffer*/) == 0)
            {
                pp_st_u32(pp_ld_u32(h) + 36 /*Obj.h36*/, (u32)(s32)pp_call_i(0x800974ECu, "ii", "heap_handle_alloc", 2, pp_ai(0), pp_ai((u32)pp_ld_s32(m + 64 /*MenuData.tag*/))));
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
