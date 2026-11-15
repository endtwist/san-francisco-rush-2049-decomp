/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : PhysicsObjectList_Update
 *   ROM addr : 0x800B0868   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/PhysicsObjectList_Update.c (byte-matched; lock src/blob/PhysicsObjectList_Update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/PhysicsObjectList_Update.c (see docs/058). */
#include "pp_rt.h"

void pp_PhysicsObjectList_Update(void);

/* PhysicsObjectList_Update @ 0x800B0868: mechanically ported by port.py */
void pp_PhysicsObjectList_Update(void)
{
    {
        u32 temp_v0;
        s32 var_a0;
        s32 var_s0;
        (var_a0 = (s32)(pp_ld_s32(0x801391F0u)));
        if ((pp_ld_s32(0x801391F0u) != 0))
            {
                (var_s0 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(pp_ld_s32(0x801391F0u)))) + (u32)((0)) * 1u)))))));
            }
        else
            {
                (var_s0 = (s32)(0));
            }
        if ((var_a0 != 0))
            {
                do
                    {
                        (temp_v0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((20)) * 1u)))))));
                        if ((temp_v0 != ((u32)((((u32)(0)))))))
                            {
                                ((s32)pp_call_i((u32)(temp_v0), "ii", "indirect", 2, pp_ai((u32)(var_a0)), pp_ai((u32)(1))));
                            }
                        (var_a0 = (s32)(var_s0));
                        if ((var_s0 != 0))
                            {
                                (var_s0 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_a0))) + (u32)((0)) * 1u)))))));
                            }
                    }
                while ((var_a0 != 0));
            }
        pp_call_v(0x800B066Cu, "", "audio_voice_set", 0);
    }
}

PPRet pp_thunk_PhysicsObjectList_Update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_PhysicsObjectList_Update();
    return r;
}
const PPPortInfo pp_info_PhysicsObjectList_Update = { "PhysicsObjectList_Update", 0x800B0868u, "", 'v', 32, pp_thunk_PhysicsObjectList_Update, 'g' };
