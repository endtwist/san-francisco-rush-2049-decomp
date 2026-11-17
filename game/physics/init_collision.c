/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : init_collision
 *   ROM addr : 0x800D0810   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D0810.c (byte-matched; lock src/blob/func_800D0810.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/init_collision.c (see docs/058). */
#include "pp_rt.h"

void pp_init_collision(u32 p);

/* init_collision @ 0x800D0810: mechanically ported by port.py */
void pp_init_collision(u32 p)
{
    {
        s32 i;
        s32 j;
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(p + 292 /*State.first*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(p + 352 /*State.fourth*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(p + 364 /*State.fifth*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(p + 328 /*State.second*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(p + 340 /*State.third*/ + (u32)i * 4u, 0.0f);
            }
        for (i = 0; i < 4; i++)
            {
                pp_st_s32(p + 928 /*State.state*/ + (u32)i * 4u, pp_ld_s32(0x80124EECu));
                j = 0;
                do
                    {
                        j++;
                        pp_st_f32(p + 196 /*State.matrix*/ + (u32)i * 12u + (u32)(j - 1) * 4u, 0.0f);
                    }
                while (j < 3);
            }
    }
}

PPRet pp_thunk_init_collision(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_collision(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_init_collision = { "init_collision", 0x800D0810u, "i", 'v', 32, pp_thunk_init_collision, 'g' };
