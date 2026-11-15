/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : Effects_UpdateEmitters
 *   ROM addr : 0x800B811C   size: 256 bytes   image: game (0x80086A50)
 *   subsystem: effects
 *   source   : SFRush2049-decomp/src/blob/Effects_UpdateEmitters.c (byte-matched; lock src/blob/Effects_UpdateEmitters.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/Effects_UpdateEmitters.c (see docs/058). */
#include "pp_rt.h"

void pp_Effects_UpdateEmitters(void);

/* Effects_UpdateEmitters @ 0x800B811C: mechanically ported by port.py */
void pp_Effects_UpdateEmitters(void)
{
    {
        s32 i;
        u32 e;
        u32 b;
        for ((i = (s32)(0)); (i < ((s32)(((s16)(pp_ld_u16(0x80151AD0u)))))); (i++))
            {
                (e = (u32)(((u32)(((u32)(0x80150B70u))) + (u32)(i) * 152u)));
                (b = (u32)(((u32)(((u32)(0x80150BA0u))) + (u32)(i) * 152u)));
                pp_st_f32((e + 84 /*.f54*/), pp_ld_f32((e + 36 /*.f24*/)));
                pp_st_f32((e + 88 /*.f58*/), pp_ld_f32((e + 40 /*.f28*/)));
                pp_st_f32((e + 92 /*.f5C*/), pp_ld_f32((e + 44 /*.f2C*/)));
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(e)))), pp_ai((u32)(((u32)(b)))));
                pp_st_f32((e + 52 /*.f34*/), (-pp_ld_f32((e + 52 /*.f34*/))));
                pp_st_f32((e + 56 /*.f38*/), (-pp_ld_f32((e + 56 /*.f38*/))));
                pp_st_f32((e + 60 /*.f3C*/), (-pp_ld_f32((e + 60 /*.f3C*/))));
                pp_st_f32((e + 72 /*.f48*/), (-pp_ld_f32((e + 72 /*.f48*/))));
                if ((pp_ld_s32(0x801170FCu) == 0))
                    {
                        pp_call_v(0x800B80C8u, "i", "particles_spawn_emitter", 1, pp_ai((u32)(i)));
                    }
            }
        pp_call_v(0x800B7FF8u, "", "func_800B7FF8", 0);
        pp_call_v(0x800B61FCu, "i", "audio_doppler_full", 1, pp_ai((u32)((((s32)(pp_ld_s16(0x80152032u))) > 0))));
    }
}

PPRet pp_thunk_Effects_UpdateEmitters(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Effects_UpdateEmitters();
    return r;
}
const PPPortInfo pp_info_Effects_UpdateEmitters = { "Effects_UpdateEmitters", 0x800B811Cu, "", 'v', 32, pp_thunk_Effects_UpdateEmitters, 'g' };
