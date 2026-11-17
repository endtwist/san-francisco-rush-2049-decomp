/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FBE60
 *   ROM addr : 0x800FBE60   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FBE60.c (byte-matched; lock src/blob/func_800FBE60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/func_800FBE60.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FBE60(void);

/* func_800FBE60 @ 0x800FBE60: mechanically ported by port.py */
void pp_func_800FBE60(void)
{
    {
        s32 i;
        pp_st_f32(0x80152018u, (f32)0);
        pp_st_s8(0x80152031u, 0);
        for (i = 0; i < (s8)pp_ld_u8(0x80152744u); i++)
            {
                pp_st_f32(0x80152818u + (u32)(i * 952) * 1u + 264 * 1u, 0.0f);
                pp_st_f32(0x80152218u + (u32)(i * 12) * 1u, pp_ld_f32(0x80152818u + (u32)(i * 952) * 1u + 8 * 1u));
                pp_st_f32(0x80152218u + (u32)(i * 12) * 1u + 4 * 1u, pp_ld_f32(0x80152818u + (u32)(i * 952) * 1u + 12 * 1u));
                pp_st_f32(0x80152218u + (u32)(i * 12) * 1u + 8 * 1u, pp_ld_f32(0x80152818u + (u32)(i * 952) * 1u + 16 * 1u));
            }
    }
}

PPRet pp_thunk_func_800FBE60(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FBE60();
    return r;
}
const PPPortInfo pp_info_func_800FBE60 = { "func_800FBE60", 0x800FBE60u, "", 'v', 32, pp_thunk_func_800FBE60, 'g' };
