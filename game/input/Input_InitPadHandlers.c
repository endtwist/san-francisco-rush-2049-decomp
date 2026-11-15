/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : Input_InitPadHandlers
 *   ROM addr : 0x80094E88   size: 64 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/Input_InitPadHandlers.c (byte-matched; lock src/blob/Input_InitPadHandlers.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/Input_InitPadHandlers.c (see docs/058). */
#include "pp_rt.h"

void pp_Input_InitPadHandlers(u32 index, u32 h8, u32 w4, u32 w0, u32 hA, u32 hC, u32 h10, u32 h12);

/* Input_InitPadHandlers @ 0x80094E88: mechanically ported by port.py */
void pp_Input_InitPadHandlers(u32 index, u32 h8, u32 w4, u32 w0, u32 hA, u32 hC, u32 h10, u32 h12)
{
    {
        u32 r = (u32)((0x80140BF0u + (u32)(index) * 32u));
        pp_st_u32((r + 4 /*.word4*/), w4);
        pp_st_u32((r + 0 /*.word0*/), w0);
        pp_st_u16((r + 8 /*.half8*/), ((u16)(h8)));
        pp_st_u16((r + 10 /*.halfA*/), ((u16)(hA)));
        pp_st_u16((r + 12 /*.halfC*/), ((u16)(hC)));
        pp_st_u16((r + 16 /*.half10*/), ((u16)(h10)));
        pp_st_u16((r + 18 /*.half12*/), ((u16)(h12)));
    }
}

PPRet pp_thunk_Input_InitPadHandlers(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_Input_InitPadHandlers((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i, (u32)a[5].v.i, (u32)a[6].v.i, (u32)a[7].v.i);
    return r;
}
const PPPortInfo pp_info_Input_InitPadHandlers = { "Input_InitPadHandlers", 0x80094E88u, "iiiiiiii", 'v', 32, pp_thunk_Input_InitPadHandlers, 'g' };
