/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_reckon_snapshot
 *   ROM addr : 0x800D4DFC   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D4DFC.c (byte-matched; lock src/blob/func_800D4DFC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/car_reckon_snapshot.c (see docs/058). */
#include "pp_rt.h"

void pp_car_reckon_snapshot(u32 object);

/* car_reckon_snapshot @ 0x800D4DFC: mechanically ported by port.py */
void pp_car_reckon_snapshot(u32 object)
{
    {
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(object + 748 /*ModelSnapshot.uv*/), pp_ai(object + 1952 /*ModelSnapshot.reckon_uv*/));
        pp_st_s16(object + 1880 /*ModelSnapshot.speed_scaled*/, (s16)pp_f2i_s32(((pp_ld_f32(object + 1348 /*ModelSnapshot.rear3_radius*/) * pp_ld_f32(object + 1420 /*ModelSnapshot.rear3_angvel*/) + pp_ld_f32(object + 1328 /*ModelSnapshot.rear2_angvel*/) * pp_ld_f32(object + 1256 /*ModelSnapshot.rear2_radius*/)) * 0.5f) * 2.7272727f));
        {
            s32 i;
            for (i = 0; i < 4; i++)
                {
                    pp_st_f32(object + 1884 /*ModelSnapshot.reckon_suscomp*/ + (u32)i * 4u, pp_ld_f32(object + 1484 /*ModelSnapshot.suscomp*/ + (u32)i * 4u));
                    pp_st_f32(object + 1900 /*ModelSnapshot.reckon_airdist*/ + (u32)i * 4u, pp_ld_f32(object + 1516 /*ModelSnapshot.airdist*/ + (u32)i * 4u));
                }
        }
        {
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 0 * 4u + 0 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 0 * 4u + 0 * 4u));
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 0 * 4u + 1 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 0 * 4u + 1 * 4u));
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 0 * 4u + 2 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 0 * 4u + 2 * 4u));
        }
        ;
        {
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 3 * 4u + 0 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 3 * 4u + 0 * 4u));
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 3 * 4u + 1 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 3 * 4u + 1 * 4u));
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 3 * 4u + 2 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 3 * 4u + 2 * 4u));
        }
        ;
        {
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 6 * 4u + 0 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 6 * 4u + 0 * 4u));
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 6 * 4u + 1 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 6 * 4u + 1 * 4u));
            pp_st_f32(object + 1916 /*ModelSnapshot.reckon_vectors*/ + 6 * 4u + 2 * 4u, pp_ld_f32(object + 1844 /*ModelSnapshot.base_vectors*/ + 6 * 4u + 2 * 4u));
        }
        ;
    }
}

PPRet pp_thunk_car_reckon_snapshot(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_reckon_snapshot(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_reckon_snapshot = { "car_reckon_snapshot", 0x800D4DFCu, "i", 'v', 32, pp_thunk_car_reckon_snapshot, 'g' };
