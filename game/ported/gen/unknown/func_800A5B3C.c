/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A5B3C
 *   ROM addr : 0x800A5B3C   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A5B3C.c (byte-matched; lock src/blob/func_800A5B3C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A5B3C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A5B3C(void);

/* func_800A5B3C @ 0x800A5B3C: mechanically ported by port.py */
void pp_func_800A5B3C(void)
{
    {
        pp_st_s32(0x80156990u, 0);
        pp_st_s32(0x80156CE0u, 0);
        pp_st_s32(0x801613ACu, 0);
        pp_st_s32(0x80156BACu, 0);
        pp_st_s32(0x801613B4u, 0);
        pp_st_s16(0x8015B254u, ((s16)((-1))));
        pp_call_v(0x800A5A40u, "", "func_800A5A40", 0);
        pp_st_f32(0x801613B8u, 0x1.0000000000000p+0f);
        pp_st_u16(0x80140618u, ((u16)(0)));
        pp_st_s32(0x801406B8u, ((s32)(0x8011EA18u)));
    }
}

PPRet pp_thunk_func_800A5B3C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A5B3C();
    return r;
}
const PPPortInfo pp_info_func_800A5B3C = { "func_800A5B3C", 0x800A5B3Cu, "", 'v', 32, pp_thunk_func_800A5B3C, 'g' };
