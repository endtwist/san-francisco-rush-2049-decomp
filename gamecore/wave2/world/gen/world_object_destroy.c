/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : world_object_destroy   ROM addr : 0x800EB690   size: 636 bytes
 *   source   : cloud/work/tiny_A83/world_object_destroy.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in gamecore/wave2/world/overrides/world_object_destroy.c. */
#include "pp_rt.h"

void pp_world_object_destroy(u32 object);

/* world_object_destroy @ 0x800EB690: mechanically ported by port.py */
void pp_world_object_destroy(u32 object)
{
    PP_FRAME(_fp, 64);
    {
        s16 advances = (s16)(((s16)((((((s32)(pp_ld_s16((object + 248 /*Object.speed*/)))) >> 6)) + 4))));
        s16 index = (s16)(pp_ld_s16((object + 824 /*Object.path_index*/)));
        u32 entry;
        while ((((s32)(advances)) >= 0))
            {
                (index = (s16)(((s16)pp_call_i(0x800B9338u, "ii", "func_800B9338", 2, pp_ai((u32)(index)), pp_ai((u32)(((s16)(0))))))));
                (advances--);
            }
        pp_st_f32(((_fp + 36) + (u32)(0) * 4u), ((f32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(pp_ld_s16((object + 828 /*Object.track*/))) * 8u) + 4 /*Path8.points*/)) + (u32)(index) * 8u) + 0 /*Point8.x*/)))));
        pp_st_f32(((_fp + 36) + (u32)(1) * 4u), ((f32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(pp_ld_s16((object + 828 /*Object.track*/))) * 8u) + 4 /*Path8.points*/)) + (u32)(index) * 8u) + 2 /*Point8.y*/)))));
        pp_st_f32(((_fp + 36) + (u32)(2) * 4u), ((f32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(pp_ld_s16((object + 828 /*Object.track*/))) * 8u) + 4 /*Path8.points*/)) + (u32)(index) * 8u) + 4 /*Point8.z*/)))));
        (entry = (u32)(pp_ld_u32((0x801108B0u + (u32)(pp_ld_s8(0x8014978Cu)) * 4u))));
        if ((entry != ((u32)(0))))
            {
                while ((pp_ld_f32(((entry + 4 /*Position16.position*/) + (u32)(1) * 4u)) != pp_ld_f32(0x80124558u)))
                    {
                        pp_st_f32(((_fp + 48) + (u32)(0) * 4u), (pp_ld_f32(((entry + 4 /*Position16.position*/) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 36) + (u32)(0) * 4u))));
                        pp_st_f32(((_fp + 48) + (u32)(1) * 4u), (pp_ld_f32(((entry + 4 /*Position16.position*/) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 36) + (u32)(1) * 4u))));
                        pp_st_f32(((_fp + 48) + (u32)(2) * 4u), (pp_ld_f32(((entry + 4 /*Position16.position*/) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 36) + (u32)(2) * 4u))));
                        if ((!((0x1.9000000000000p+7f < sqrtf(((pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 48) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)))))))))
                            {
                                if ((((s32)(pp_ld_s8((entry + 0 /*Position16.flag*/)))) != 0))
                                    pp_call_v(0x800E9C70u, "iiii", "func_800E9C70", 4, pp_ai((u32)(((s16)(1)))), pp_ai((u32)(object)), pp_ai((u32)((entry + 4 /*Position16.position*/))), pp_ai((u32)((_fp + 0))));
                                else
                                    pp_call_v(0x800E9C70u, "iiii", "func_800E9C70", 4, pp_ai((u32)(((s16)(0)))), pp_ai((u32)(object)), pp_ai((u32)((entry + 4 /*Position16.position*/))), pp_ai((u32)((_fp + 0))));
                                return;
                            }
                        ({ u32 _o = entry; entry += 16u; _o; });
                    }
            }
        pp_st_u32(0x8011735Cu, ((pp_ld_u32(0x8011735Cu) * ((u32)(1103515245))) + ((u32)(12345))));
        pp_st_f32(((_fp + 48) + (u32)(0) * 4u), pp_ld_f32(((_fp + 36) + (u32)(0) * 4u)));
        pp_st_f32(((_fp + 48) + (u32)(1) * 4u), (((((f32)(((((((s32)(pp_ld_u32(0x8011735Cu))) >> 16)) & 32767)))) * 0x1.4000000000000p+3f) / 0x1.0000000000000p+15f) + ((pp_ld_f32(((_fp + 36) + (u32)(1) * 4u)) + 0x1.4000000000000p+3f))));
        pp_st_f32(((_fp + 48) + (u32)(2) * 4u), pp_ld_f32(((_fp + 36) + (u32)(2) * 4u)));
        ((s32)pp_call_i(0x800C69C0u, "ii", "entity_iterate", 2, pp_ai((u32)((_fp + 48))), pp_ai((u32)((_fp + 36)))));
        pp_call_v(0x800E9C70u, "iiii", "func_800E9C70", 4, pp_ai((u32)(((s16)(0)))), pp_ai((u32)(object)), pp_ai((u32)((_fp + 48))), pp_ai((u32)((_fp + 0))));
    }
}

PPRet pp_thunk_world_object_destroy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_world_object_destroy((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_world_object_destroy = { "world_object_destroy", 0x800EB690u, "i", 'v', 32, pp_thunk_world_object_destroy, 'g' };
