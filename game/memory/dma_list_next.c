/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : dma_list_next
 *   ROM addr : 0x8008ABE4   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_dma_queue_next/dma_list_next.c (byte-matched; lock src/blob/groups/frontier_dma_queue_next/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/dma_list_next.c (see docs/058). */
#include "pp_rt.h"

s32 pp_dma_list_next(void);

/* dma_list_next @ 0x8008ABE4: mechanically ported by port.py */
s32 pp_dma_list_next(void)
{
    {
        if (pp_ld_u16(0x80153F10u + 4 /*.next*/) < pp_ld_u16(0x80153F10u + 2 /*.count*/))
            {
                pp_st_u16(0x80153F10u + 4 /*.next*/, (u16)(pp_ld_u16(0x80153F10u + 4 /*.next*/) + 1));
                (s32)pp_call_i(0x80008630u, "iiiiiii", "osPiStartDma", 7, pp_ai(0x80161438u), pp_ai(1), pp_ai(0), pp_ai(pp_ld_u32(pp_ld_u32(0x80153F10u + 8 /*.reqs*/) + (u32)(pp_ld_u16(0x80153F10u + 4 /*.next*/) - 1) * 12u + 4 /*.devAddr*/)), pp_ai(pp_ld_u32(pp_ld_u32(0x80153F10u + 8 /*.reqs*/) + (u32)(pp_ld_u16(0x80153F10u + 4 /*.next*/) - 1) * 12u + 8 /*.vAddr*/)), pp_ai(pp_ld_u32(pp_ld_u32(0x80153F10u + 8 /*.reqs*/) + (u32)(pp_ld_u16(0x80153F10u + 4 /*.next*/) - 1) * 12u + 0 /*.size*/)), pp_ai(0x80153E68u));
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_dma_list_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dma_list_next();
    return r;
}
const PPPortInfo pp_info_dma_list_next = { "dma_list_next", 0x8008ABE4u, "", 'i', 32, pp_thunk_dma_list_next, 'g' };
