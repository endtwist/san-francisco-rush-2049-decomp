/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : wheel_surface_flags_update
 *   ROM addr : 0x800E7FA0   size: 1244 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w2e/wheel_surface_flags_update/grp/group.c:wheel_surface_flags_update (provisional candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/physics/wheel_surface_flags_update.c. */
#include "pp_rt.h"

void pp_wheel_surface_flags_update(s16 index);

/* wheel_surface_flags_update @ 0x800E7FA0: mechanically ported by port.py */
void pp_wheel_surface_flags_update(s16 index)
{
    {
        s32 blocked;
        s32 alternate;
        s32 i;
        s32 sample;
        u32 car;
        s32 segment;
        u32 lo;
        f32 a;
        f32 f;
        f32 magnitude;
        f32 scale;
        u32 curve;
        car = 0x8014A250u + (u32)index * 2056u;
        blocked = pp_ld_u16(car + 1564 /*Car.wheel*/ + 1 * 2u) == 8 || pp_ld_u16(car + 1564 /*Car.wheel*/ + 2 * 2u) == 8;
        alternate = pp_ld_u16(car + 1564 /*Car.wheel*/ + 1 * 2u) == 2 || pp_ld_u16(car + 1564 /*Car.wheel*/ + 2 * 2u) == 2;
        for (i = 0; i < 4; i++)
            {
                if (pp_ld_u16(car + 1564 /*Car.wheel*/ + (u32)i * 2u) == 1)
                    {
                        pp_st_u32(car + 2004 /*Car.flags*/, pp_ld_u32(car + 2004 /*Car.flags*/) | pp_ld_u32(0x80120ECCu + (u32)i * 4u));
                    }
                else
                    {
                        pp_st_u32(car + 2004 /*Car.flags*/, pp_ld_u32(car + 2004 /*Car.flags*/) & ~(pp_ld_u32(0x80120EDCu + (u32)i * 4u) | pp_ld_u32(0x80120ECCu + (u32)i * 4u)));
                    }
            }
        if (blocked || alternate || pp_ld_s8(0x8013FECBu) != 0)
            {
                for (i = 0; i < 4; i++)
                    {
                        pp_st_f32(car + 2040 /*Car.level*/ + (u32)i * 4u, 0.0f);
                        pp_st_u32(car + 2004 /*Car.flags*/, pp_ld_u32(car + 2004 /*Car.flags*/) & ~(pp_ld_u32(0x80120EDCu + (u32)i * 4u) | pp_ld_u32(0x80120EBCu + (u32)i * 4u)));
                    }
            }
        else
            {
                curve = 0x80120EECu;
                for (i = 0; i < 4; i++, ({ u32 _o = curve; curve += 28u; _o; }))
                    {
                        switch (i)
                            {
                                case 0:
                                    if (fabsf(pp_ld_f32(car + 1244 /*Car.f4DC*/)) > fabsf(pp_ld_f32(car + 1428 /*Car.f594*/)))
                                        {
                                            sample = pp_f2i_s32(fabsf(pp_ld_f32(car + 1244 /*Car.f4DC*/)));
                                        }
                                    else
                                        {
                                            sample = pp_f2i_s32(fabsf(pp_ld_f32(car + 1428 /*Car.f594*/)));
                                        }
                                break;
                                case 1:
                                    if (fabsf(pp_ld_f32(car + 1152 /*Car.f480*/)) > fabsf(pp_ld_f32(car + 1336 /*Car.f538*/)))
                                        {
                                            sample = pp_f2i_s32(fabsf(pp_ld_f32(car + 1152 /*Car.f480*/)));
                                        }
                                    else
                                        {
                                            sample = pp_f2i_s32(fabsf(pp_ld_f32(car + 1336 /*Car.f538*/)));
                                        }
                                break;
                                case 2:
                                    if (fabsf(pp_ld_f32(car + 1156 /*Car.f484*/)) > fabsf(pp_ld_f32(car + 1248 /*Car.f4E0*/)))
                                        {
                                            sample = pp_f2i_s32(fabsf(pp_ld_f32(car + 1156 /*Car.f484*/)));
                                        }
                                    else
                                        {
                                            sample = pp_f2i_s32(fabsf(pp_ld_f32(car + 1248 /*Car.f4E0*/)));
                                        }
                                break;
                                case 3:
                                    sample = pp_f2i_s32(fabsf(pp_ld_f32(car + 1340 /*Car.f53C*/)) + fabsf(pp_ld_f32(car + 1432 /*Car.f598*/)));
                                break;
                            }
                        magnitude = (f32)sample;
                        if (pp_ld_s32(0x8014A110u) == 6)
                            {
                                scale = 3.0f;
                            }
                        else
                            {
                                scale = pp_ld_f32(pp_ld_u32(car + 4 /*Car.params*/) + 32 /*CarParams.scale*/);
                            }
                        if ((f32)pp_ld_s32(curve + 0 /*Curve.level*/ + 0 * 4u) * scale <= magnitude)
                            {
                                lo = curve + 0 /*Curve.level*/;
                                if (pp_ld_s32(lo + 4 * 4u) < sample)
                                    {
                                        sample = pp_ld_s32(lo + 4 * 4u);
                                    }
                                for (segment = 0; segment < 4; segment++, ({ u32 _o = lo; lo += 4u; _o; }))
                                    {
                                        if (pp_ld_s32(lo + 1 * 4u) >= sample)
                                            {
                                                break;
                                            }
                                    }
                                f = ((f32)(sample - pp_ld_s32(lo + 0 * 4u)) / (f32)(pp_ld_s32(lo + 1 * 4u) - pp_ld_s32(lo + 0 * 4u)) + (f32)segment) * 0.25f;
                                pp_st_f32(car + 2040 /*Car.level*/ + (u32)i * 4u, f);
                                if (pp_ld_f32(curve + 20 /*Curve.first*/) < f)
                                    {
                                        pp_st_u32(car + 2004 /*Car.flags*/, pp_ld_u32(car + 2004 /*Car.flags*/) | pp_ld_u32(0x80120EDCu + (u32)i * 4u));
                                    }
                                if (pp_ld_f32(curve + 24 /*Curve.second*/) < pp_ld_f32(car + 2040 /*Car.level*/ + (u32)i * 4u))
                                    {
                                        pp_st_u32(car + 2004 /*Car.flags*/, pp_ld_u32(car + 2004 /*Car.flags*/) | pp_ld_u32(0x80120EBCu + (u32)i * 4u));
                                    }
                            }
                        else
                            if (pp_ld_f32(car + 2040 /*Car.level*/ + (u32)i * 4u) != 0.0f)
                                {
                                    if (pp_ld_f32(curve + 20 /*Curve.first*/) < pp_ld_f32(car + 2040 /*Car.level*/ + (u32)i * 4u))
                                        {
                                            pp_st_u32(car + 2004 /*Car.flags*/, pp_ld_u32(car + 2004 /*Car.flags*/) | pp_ld_u32(0x80120EDCu + (u32)i * 4u));
                                        }
                                    if (pp_ld_f32(curve + 24 /*Curve.second*/) < pp_ld_f32(car + 2040 /*Car.level*/ + (u32)i * 4u))
                                        {
                                            pp_st_u32(car + 2004 /*Car.flags*/, pp_ld_u32(car + 2004 /*Car.flags*/) | pp_ld_u32(0x80120EBCu + (u32)i * 4u));
                                        }
                                    pp_st_f32(car + 2040 /*Car.level*/ + (u32)i * 4u, pp_ld_f32(car + 2040 /*Car.level*/ + (u32)i * 4u) - 0.125f);
                                    if (pp_ld_f32(car + 2040 /*Car.level*/ + (u32)i * 4u) <= 0.0f)
                                        {
                                            pp_st_f32(car + 2040 /*Car.level*/ + (u32)i * 4u, 0.0f);
                                            pp_st_u32(car + 2004 /*Car.flags*/, pp_ld_u32(car + 2004 /*Car.flags*/) & ~(pp_ld_u32(0x80120EDCu + (u32)i * 4u) | pp_ld_u32(0x80120EBCu + (u32)i * 4u)));
                                        }
                                }
                    }
            }
    }
}

PPRet pp_thunk_wheel_surface_flags_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_wheel_surface_flags_update((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_wheel_surface_flags_update = { "wheel_surface_flags_update", 0x800E7FA0u, "i", 'v', 32, pp_thunk_wheel_surface_flags_update, 'g' };
