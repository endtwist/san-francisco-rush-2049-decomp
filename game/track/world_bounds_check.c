/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : world_bounds_check
 *   ROM addr : 0x800ECB68   size: 176 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/world_bounds_check.c (byte-matched; lock src/blob/world_bounds_check.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/world_bounds_check.c (see docs/058). */
#include "pp_rt.h"

s16 pp_world_bounds_check(u32 p);

/* world_bounds_check @ 0x800ECB68: mechanically ported by port.py */
s16 pp_world_bounds_check(u32 p)
{
    PP_FRAME(_fp, 24);
    {
        f32 best = pp_ld_f32(0x80124570u);
        s16 bi;
        s32 i;
        for (i = 0; i < pp_ld_u16(0x801407F0u + 0 /*.count*/); i++)
            {
                f32 dx = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*.pts*/) + (u32)i * 6u + 0 /*.x*/) - pp_ld_s16(p + 0 /*.x*/));
                f32 dy = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*.pts*/) + (u32)i * 6u + 2 /*.y*/) - pp_ld_s16(p + 2 /*.y*/));
                f32 dz = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*.pts*/) + (u32)i * 6u + 4 /*.z*/) - pp_ld_s16(p + 4 /*.z*/));
                f32 d = (dx * dx + dy * dy) + dz * dz;
                if (d < best)
                    {
                        best = d;
                        bi = (s16)i;
                    }
            }
        return bi;
    }
}

PPRet pp_thunk_world_bounds_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_world_bounds_check(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_world_bounds_check = { "world_bounds_check", 0x800ECB68u, "i", 'i', 16, pp_thunk_world_bounds_check, 'g' };
