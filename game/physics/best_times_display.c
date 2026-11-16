/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : best_times_display   ROM addr : 0x800D5BB0   size: 224 bytes
 *   source   : hand-decompiled from the ROM disassembly; every candidate body
 *              (13 drafts/attempts) is for a different function or empty.
 * IPA (-O3 group with func_800D5E64): the slot arrives in s2 (sign-extended s16),
 * s0/s1/s2/f20 are clobbered unsaved. Oracle argmap `args=s2`; ROM-callee map
 * 800D5BB0 s2. Resets one player's 5 lap records (24 B each, 120 B per player at
 * 0x80140808) and per-player timers; releases its scheduler message slot. */
#include "pp_rt.h"

void pp_best_times_display(s16 slot)
{
    u32 s = (u32)(s32)slot;
    u32 rec = 0x80140808u + s * 120u;
    s32 k;
    for (k = 0; k < 5; k++) {
        pp_st_u32(rec + 24u * k + 0x14, 0);
        pp_st_f32(rec + 24u * k + 0x00, 0.0f);
        pp_st_f32(rec + 24u * k + 0x10, 0.0f);
    }
    pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai(pp_ld_u32(0x80140AE0u + s * 4u)));
    pp_st_u32(0x80140AE0u + s * 4u, (u32)-1);
    pp_st_u16(0x80140A08u + s * 2u, 0);
    pp_st_f32(0x80140B10u + s * 4u, 0.0f);
    pp_st_f32(0x80140BE0u + s * 4u, 0.0f);
    pp_st_f32(0x80142518u + s * 4u, 0.0f);
}

PPRet pp_thunk_best_times_display(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_best_times_display((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_best_times_display = { "best_times_display", 0x800D5BB0u, "i", 'v', 32, pp_thunk_best_times_display, 'o' };
