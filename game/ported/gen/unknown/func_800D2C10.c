/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D2C10
 *   ROM addr : 0x800D2C10   size: 196 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D2C10.c (byte-matched; lock src/blob/func_800D2C10.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D2C10.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_800D2C10(u32 pos, s16 set);

/* NOTE: func_800D2C10.best: ROM stack slot 6(sp) of the 32-byte frame (data/romslots.txt, verified in retail code) */

/* func_800D2C10 @ 0x800D2C10: mechanically ported by port.py */
s16 pp_func_800D2C10(u32 pos, s16 set)
{
    PP_FRAME(_fp, 48);
    u32 _fp_rom = _fp + 16;   /* the ROM's 32-byte frame (data/romslots.txt) */
    {
        u32 p;
        s32 i;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 d;
        f32 min;
        (min = (f32)(0x1.5af1d80000000p+66f));
        (i = (s32)(0));
        if ((((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(set) * 8u) + 0 /*.n*/)))) > 0))
            {
                (p = (u32)(pp_ld_u32(((0x8012E5E8u + (u32)(set) * 8u) + 4 /*.pts*/))));
loop:
                (dx = (f32)(((f32)((((s32)(pp_ld_s16((p + 0 /*.x*/)))) - ((s32)(pp_ld_s16((pos + 0 /*.x*/)))))))));
                (dy = (f32)(((f32)((((s32)(pp_ld_s16((p + 2 /*.y*/)))) - ((s32)(pp_ld_s16((pos + 2 /*.y*/)))))))));
                (dz = (f32)(((f32)((((s32)(pp_ld_s16((p + 4 /*.z*/)))) - ((s32)(pp_ld_s16((pos + 4 /*.z*/)))))))));
                (d = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                if ((d < min))
                    {
                        (min = (f32)(d));
                        pp_st_s16((_fp_rom + 6), ((s16)(i)));
                    }
                (i++);
                ({ u32 _o = p; p += 8u; _o; });
                if ((i < ((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(set) * 8u) + 0 /*.n*/))))))
                    {
                        goto loop;
                    }
            }
        return pp_ld_s16((_fp_rom + 6));
    }
}

PPRet pp_thunk_func_800D2C10(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800D2C10((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D2C10 = { "func_800D2C10", 0x800D2C10u, "ii", 'i', 16, pp_thunk_func_800D2C10, 'g' };
