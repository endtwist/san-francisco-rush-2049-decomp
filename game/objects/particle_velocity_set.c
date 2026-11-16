/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : particle_velocity_set
 *   ROM addr : 0x800B82C8   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/particle_velocity_set.c (byte-matched; lock src/blob/particle_velocity_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/particle_velocity_set.c (see docs/058). */
#include "pp_rt.h"

void pp_particle_velocity_set(void);

/* particle_velocity_set @ 0x800B82C8: mechanically ported by port.py */
void pp_particle_velocity_set(void)
{
    {
        s16 var_a0;
        s32 var_v0;
        s32 var_v1;
        s32 var_s0;
        (var_s0 = (s32)(0));
        do
            {
                if ((var_s0 == 0))
                    {
                        (var_a0 = (s16)(((s16)(1))));
                    }
                else
                    {
                        if ((var_s0 == 1))
                            {
                                (var_v0 = (s32)(2));
                            }
                        else
                            {
                                if ((var_s0 == 2))
                                    {
                                        (var_v1 = (s32)(4));
                                    }
                                else
                                    {
                                        (var_v1 = (s32)(8));
                                    }
                                (var_v0 = (s32)(var_v1));
                            }
                        (var_a0 = (s16)(((s16)(var_v0))));
                    }
                pp_call_v(0x800B821Cu, "i", "particle_position_set", 1, pp_ai((u32)(var_a0)));
                (var_s0 = (s32)((s32)var_s0 + (s32)(1)));
            }
        while ((var_s0 != 4));
        pp_call_v(0x800B811Cu, "", "Effects_UpdateEmitters", 0);
    }
}

PPRet pp_thunk_particle_velocity_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_particle_velocity_set();
    return r;
}
const PPPortInfo pp_info_particle_velocity_set = { "particle_velocity_set", 0x800B82C8u, "", 'v', 32, pp_thunk_particle_velocity_set, 'g' };
