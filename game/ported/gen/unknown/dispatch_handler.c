/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : dispatch_handler
 *   ROM addr : 0x800B74A0   size: 1028 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/dispatch_handler.c (byte-matched; lock src/blob/dispatch_handler.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/dispatch_handler.c (see docs/058). */
#include "pp_rt.h"

void pp_dispatch_handler(s32 mode);

/* dispatch_handler @ 0x800B74A0: mechanically ported by port.py */
void pp_dispatch_handler(s32 mode)
{
    {
        if ((mode == 22))
            {
                if ((!pp_ld_s8(0x80118E1Cu)))
                    {
                        if ((!pp_ld_s8(0x80118E1Cu)))
                            {
                                pp_st_s8(0x80118E1Cu, ((s8)(1)));
                                pp_call_v(0x800947F0u, "", "func_800947F0", 0);
                                pp_call_v(0x800B7438u, "i", "func_800B7438", 1, pp_ai((u32)(0x800947F0u)));
                            }
                    }
                pp_call_v(0x800B7360u, "iiii", "func_800B7360", 4, pp_ai((u32)(pp_f2i_u8((((((f32)(((s32)(pp_ld_u8((0x80118E2Cu + 0 /*Color4.r*/)))))) * ((0x1.0000000000000p+0f - pp_ld_f32(0x8017A630u)))) + (((f32)(((s32)(pp_ld_u8((0x80118E28u + 0 /*Color4.r*/)))))) * pp_ld_f32(0x8017A630u))))))), pp_ai((u32)(pp_f2i_u8((((((f32)(((s32)(pp_ld_u8((0x80118E2Cu + 1 /*Color4.g*/)))))) * ((0x1.0000000000000p+0f - pp_ld_f32(0x8017A630u)))) + (((f32)(((s32)(pp_ld_u8((0x80118E28u + 1 /*Color4.g*/)))))) * pp_ld_f32(0x8017A630u))))))), pp_ai((u32)(pp_f2i_u8((((((f32)(((s32)(pp_ld_u8((0x80118E2Cu + 2 /*Color4.b*/)))))) * ((0x1.0000000000000p+0f - pp_ld_f32(0x8017A630u)))) + (((f32)(((s32)(pp_ld_u8((0x80118E28u + 2 /*Color4.b*/)))))) * pp_ld_f32(0x8017A630u))))))), pp_ai((u32)(pp_f2i_u8((((((f32)(((s32)(pp_ld_u8((0x80118E2Cu + 3 /*Color4.a*/)))))) * ((0x1.0000000000000p+0f - pp_ld_f32(0x8017A630u)))) + (((f32)(((s32)(pp_ld_u8((0x80118E28u + 3 /*Color4.a*/)))))) * pp_ld_f32(0x8017A630u))))))));
            }
        else
            {
                pp_call_v(0x800B7360u, "iiii", "func_800B7360", 4, pp_ai((u32)(pp_ld_u8((((0x80118E34u + (u32)(mode) * 8u) + 0 /*Color8.color*/) + 0 /*Color4.r*/)))), pp_ai((u32)(pp_ld_u8((((0x80118E34u + (u32)(mode) * 8u) + 0 /*Color8.color*/) + 1 /*Color4.g*/)))), pp_ai((u32)(pp_ld_u8((((0x80118E34u + (u32)(mode) * 8u) + 0 /*Color8.color*/) + 2 /*Color4.b*/)))), pp_ai((u32)(pp_ld_u8((((0x80118E34u + (u32)(mode) * 8u) + 0 /*Color8.color*/) + 3 /*Color4.a*/)))));
            }
    }
}

PPRet pp_thunk_dispatch_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dispatch_handler((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dispatch_handler = { "dispatch_handler", 0x800B74A0u, "i", 'v', 32, pp_thunk_dispatch_handler, 'g' };
