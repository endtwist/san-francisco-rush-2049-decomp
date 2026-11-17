/*
 * struct_init_and_call — starts a DMA list.
 *
 * If arg1 (the request count) is non-zero it fills the list descriptor at
 * 0x80153F10: request array arg0 (+8), count arg1 (+2), completion queue arg2
 * (+12), next index 0 (+4) and the active byte (+0) set to 1, then calls
 * dma_list_next to start the first request. Always returns 1.
 *
 * ROM: 0x8010FD1C (68 bytes)
 */
#include "pp_rt.h"

s32 pp_struct_init_and_call(s32 arg0, s32 arg1, s32 arg2);

/* struct_init_and_call @ 0x8010FD1C */
s32 pp_struct_init_and_call(s32 arg0, s32 arg1, s32 arg2)
{
    {
        if (arg1 != 0)
            {
                pp_st_s32(0x80153F10u + 8 /*.arg*/, arg0);
                pp_st_s16(0x80153F10u + 2 /*.id*/, (s16)arg1);
                pp_st_s32(0x80153F10u + 12 /*.aux*/, arg2);
                pp_st_s16(0x80153F10u + 4 /*.count*/, 0);
                pp_st_s8(0x80153F10u + 0 /*.active*/, 1);
                (s32)pp_call_i(0x8008ABE4u, "", "dma_list_next", 0);
            }
        return 1;
    }
}

PPRet pp_thunk_struct_init_and_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_struct_init_and_call((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_struct_init_and_call = { "struct_init_and_call", 0x8010FD1Cu, "iii", 'i', 32, pp_thunk_struct_init_and_call, 'g' };
