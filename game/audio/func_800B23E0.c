/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B23E0
 *   ROM addr : 0x800B23E0   size: 268 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B23E0.c (byte-matched; lock src/blob/func_800B23E0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B23E0.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_rand(void);
static f32 pp_Random(f32 max);
u8 pp_func_800B23E0(u8 index);

static /* rand @ 0x00000000: mechanically ported by port.py */
s32 pp_rand(void)
{
    {
        pp_st_s32(0x8011735Cu, ((pp_ld_s32(0x8011735Cu) * 1103515245) + 12345));
        return (((pp_ld_s32(0x8011735Cu) >> 16)) & 32767);
    }
}

static /* Random @ 0x00000000: mechanically ported by port.py */
f32 pp_Random(f32 max)
{
    {
        f32 rannum;
        (rannum = (f32)((((((f32)(((pp_rand() & 32767)))) * max)) / 0x1.0000000000000p+15f)));
        return rannum;
    }
}

/* func_800B23E0 @ 0x800B23E0: mechanically ported by port.py */
u8 pp_func_800B23E0(u8 index)
{
    {
        u8 bit;
        do
            {
                (bit = (u8)(pp_f2i_u8(pp_Random(0x1.0000000000000p+5f))));
            }
        while ((!((pp_ld_u32((0x80123418u + (u32)(index) * 4u)) & ((u32)(((1 << ((((s32)(bit))) & 31)))))))));
        return bit;
    }
}

PPRet pp_thunk_func_800B23E0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800B23E0((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B23E0 = { "func_800B23E0", 0x800B23E0u, "i", 'i', 8, pp_thunk_func_800B23E0, 'g' };
