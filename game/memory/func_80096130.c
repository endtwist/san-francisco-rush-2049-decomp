/* gamecore/wave2/musyx/overrides/func_80096130.c — HAND fix (wave 2, batch musyx).
 *   function : func_80096130   ROM addr 0x80096130   size 264
 *   why      : the best attempt (cloud/work/frontier/w11h/func_80096130/best.c) calls
 *              func_800960CC, which in the ROM is an empty `jr ra` stub at 0x800960CC; the
 *              body the ROM actually inlines is the function at 0x800960D4 (recv on the
 *              queue at 0x80152770, audio_reverb_update(-, alloc, 0), send). Body otherwise
 *              follows the attempt; checked against the disassembly.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80096130(s32 index)
{
    u32 slot = 0x80156D38u + (u32)index * 20u;
    u32 alloc = pp_ld_u32(slot + 12);
    if (alloc == 0)
        return;
    while (pp_ld_s16(0x8002EB70u) != 0) { }            /* dma_wait (inlined) */
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
    /* audio_reverb_update is IPA (params in a1,a2; ipa_maps.txt "80095FD8 a1,a2") */
    pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai(alloc), pp_ai(0));
    pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    pp_st_u32(slot + 12, 0);
    pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x801161F4u + (u32)index * 8u), pp_ai(0), pp_ai(8));
    pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80151AE8u + (u32)index * 8u), pp_ai(0), pp_ai(8));
    pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80138670u + (u32)index * 8u), pp_ai(0), pp_ai(8));
}

PPRet pp_thunk_func_80096130(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_80096130((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80096130 = { "func_80096130", 0x80096130u, "i", 'v', 32, pp_thunk_func_80096130, 'o' };
