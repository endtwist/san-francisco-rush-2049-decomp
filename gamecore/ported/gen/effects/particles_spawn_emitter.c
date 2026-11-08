/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : particles_spawn_emitter
 *   ROM addr : 0x800B80C8   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: effects
 *   source   : SFRush2049-decomp/src/blob/particles_spawn_emitter.c (byte-matched; lock src/blob/particles_spawn_emitter.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/particles_spawn_emitter.c (see docs/058). */
#include "pp_rt.h"

void pp_particles_spawn_emitter(s32 arg0);

/* particles_spawn_emitter @ 0x800B80C8: mechanically ported by port.py */
void pp_particles_spawn_emitter(s32 arg0)
{
    {
        u32 temp_v0;
        s32 temp_v1;
        u32 temp_a1;
        (temp_v0 = (u32)(((0x80124FD0u) + (u32)(arg0) * 4u)));
        (temp_v1 = (s32)(pp_ld_s32(temp_v0)));
        if ((temp_v1 != 0))
            {
                (temp_a1 = (u32)(((u32)(((u32)(((arg0 * 152))) * 1u + (u32)((0x80150B70u)))))));
                pp_st_f32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(36) * 1u))))), ((f32)(pp_ld_f32((((u32)((((u32)((((u32)(temp_a1)))) + (u32)(36) * 1u)))))))));
                pp_st_f32((((u32)((((u32)((((u32)(pp_ld_s32(temp_v0))))) + (u32)(44) * 1u))))), ((f32)(pp_ld_f32((((u32)((((u32)((((u32)(temp_a1)))) + (u32)(44) * 1u)))))))));
            }
    }
}

PPRet pp_thunk_particles_spawn_emitter(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_particles_spawn_emitter((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_particles_spawn_emitter = { "particles_spawn_emitter", 0x800B80C8u, "i", 'v', 32, pp_thunk_particles_spawn_emitter, 'g' };
