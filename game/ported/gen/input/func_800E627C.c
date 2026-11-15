/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E627C
 *   ROM addr : 0x800E627C   size: 484 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/func_800E681C/group.c (byte-matched; lock src/blob/groups/func_800E681C/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E627C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E627C(u32 st, u32 in);

/* func_800E627C @ 0x800E627C: mechanically ported by port.py */
void pp_func_800E627C(u32 st, u32 in)
{
    {
        f32 x;
        f32 q;
        f32 d;
        f32 prev;
        if ((((s32)(pp_ld_s8(0x8013FECBu))) != 0))
            {
                pp_st_f32((st + 1824 /*.steer*/), 0x0.0p+0f);
                return;
            }
        (x = (f32)(pp_ld_f32(((0x80140620u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 8u) + (u32)(0) * 4u))));
        (prev = (f32)(pp_ld_f32((st + 1824 /*.steer*/))));
        if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(2) * 4u)) == ((u32)(25))))
            {
                if ((x < pp_ld_f32(0x80124498u)))
                    {
                        f32 c = (f32)(pp_ld_f32(0x8012449Cu));
                        (x = (f32)((f32)x + (f32)(c)));
                    }
                else
                    if ((pp_ld_f32(0x801244A0u) < x))
                        {
                            (x = (f32)((f32)x - (f32)(pp_ld_f32(0x801244A0u))));
                        }
                    else
                        {
                            (x = (f32)(((f32)(0x0.0p+0))));
                        }
            }
        else
            {
                (x = (f32)((((((x >= 0x0.0p+0f) ? x : (-x))) * (((x >= 0x0.0p+0f) ? x : (-x)))) * x)));
            }
        (q = (f32)((x * 0x1.fc00000000000p+6f)));
        (x = (f32)((((f32)(pp_f2i_s32((((q < 0x0.0p+0f) ? (q - 0x1.0000000000000p-1f) : (q + 0x1.0000000000000p-1f)))))) / ((f32)(127)))));
        (d = (f32)((x - prev)));
        if ((pp_ld_f32(0x801244A4u) < d))
            {
                (prev = (f32)(x));
            }
        else
            if ((d < pp_ld_f32(0x801244A8u)))
                {
                    (prev = (f32)(x));
                }
        if (((((((s32)(pp_ld_s8(0x80151AD8u))) != 0) || (((s32)(pp_ld_s8(0x80140A04u))) != 0))) && ((((((s32)(pp_ld_s8(0x80151AD8u))) == 0) || (((s32)(pp_ld_s8(0x80140A04u))) == 0)) || (((s32)(pp_ld_s8(0x8013F1D9u))) != 0)))))
            {
                (prev = (f32)((-prev)));
            }
        pp_st_f32((st + 1824 /*.steer*/), prev);
    }
}

PPRet pp_thunk_func_800E627C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E627C((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E627C = { "func_800E627C", 0x800E627Cu, "ii", 'v', 32, pp_thunk_func_800E627C, 'g' };
