/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : physics_collision_test
 *   ROM addr : 0x800B9194   size: 240 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/physics_collision_test.c (byte-matched; lock src/blob/physics_collision_test.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/physics_collision_test.c (see docs/058). */
#include "pp_rt.h"

void pp_physics_collision_test(void);

/* physics_collision_test @ 0x800B9194: mechanically ported by port.py */
void pp_physics_collision_test(void)
{
    {
        s32 i;
        {
            pp_st_u32((0x8013F1E0u + 12 /*Pool.mem*/), ((u32)(0x8013C378u)));
            pp_st_s32((0x8013F1E0u + 4 /*Pool.count*/), (100));
            pp_st_s32((0x8013F1E0u + 8 /*Pool.size*/), (88));
            pp_st_u8((0x8013F1E0u + 0 /*Pool.flag*/), ((u8)(0)));
        }
        ;
        pp_call_v(0x800B04D0u, "i", "pool_linked_list_init", 1, pp_ai((u32)(0x8013F1E0u)));
        for ((i = (s32)(0)); (i < 6); (i++))
            {
                pp_st_s32((0x801392D8u + (u32)(i) * 4u), 0);
            }
        if ((((s32)(pp_ld_s8(0x80156994u))) || (((s32)(pp_ld_s8(0x8014978Cu))) >= 6)))
            {
                for ((i = (s32)(0)); (i < 6); (i++))
                    {
                        pp_call_v(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(pp_ld_s32((0x80117480u + (u32)(i) * 4u)))), pp_ai((u32)((0x8013F380u + (u32)(i) * 2u))), pp_ai((u32)(0)), pp_ai((u32)(((s32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))))), pp_ai((u32)(1)));
                    }
            }
    }
}

PPRet pp_thunk_physics_collision_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_physics_collision_test();
    return r;
}
const PPPortInfo pp_info_physics_collision_test = { "physics_collision_test", 0x800B9194u, "", 'v', 32, pp_thunk_physics_collision_test, 'g' };
