/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : update_viewport   (VI viewport offset + display_update (OSViMode on the mirror))
 *   ROM addr : 0x80001F2C   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_21f0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.1 (c17a3b7533) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

static void pp_display_update(void);
void pp_update_viewport(s32 x, s32 y);

static /* display_update @ 0x800015F0: mechanically ported by port.py */
void pp_display_update(void)
{
    {
        u32 saved;
        s32 left;
        s32 top;
        s32 right;
        s32 bottom;
        u32 verticalScale;
        f32 xRatio;
        f32 yRatio;
        if ((pp_ld_u32(0x8002EBFCu) == ((u32)((((u32)(0)))))))
            return;
        (left = (s32)((((s32)(pp_ld_s16(0x8002ECA0u))) + ((s32)(pp_ld_s16(0x8002ECB0u))))));
        (right = (s32)(((((s32)(pp_ld_s16(0x8002ECA4u))) + ((s32)(pp_ld_s16(0x8002ECB0u)))) + ((s32)(pp_ld_s16(0x8002ECA8u))))));
        (top = (s32)((((s32)(pp_ld_s16(0x8002ECA2u))) + ((s32)(pp_ld_s16(0x8002ECB2u))))));
        (bottom = (s32)(((((s32)(pp_ld_s16(0x8002ECA6u))) + ((s32)(pp_ld_s16(0x8002ECB2u)))) + ((s32)(pp_ld_s16(0x8002ECAAu))))));
        (xRatio = (f32)((((f32)(((((s32)(pp_ld_s16(0x8002ECA4u))) - ((s32)(pp_ld_s16(0x8002ECA0u))))))) / ((f32)(((right - left)))))));
        (yRatio = (f32)((((f32)(((((s32)(pp_ld_s16(0x8002ECA6u))) - ((s32)(pp_ld_s16(0x8002ECA2u))))))) / ((f32)(((bottom - top)))))));
        (saved = (u32)(pp_call_i(0x800071D0u, "i", "osSetGlobalIntMask", 1, pp_ai((u32)(((u32)(1)))))));
        if ((pp_ld_u32(0x8002B014u) == (0x8002EC00u + (u32)(0) * 80u)))
            {
                pp_st_u32(0x8002B014u, (0x8002EC00u + (u32)(1) * 80u));
            }
        else
            {
                pp_st_u32(0x8002B014u, (0x8002EC00u + (u32)(0) * 80u));
            }
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(pp_ld_u32(0x8002B014u))))), pp_ai((u32)(((u32)(pp_ld_u32(0x8002EBFCu))))), pp_ai((u32)(80u)));
        (left = (s32)(pp_f2i_s32(((((f32)(left)) - (((0x1.0000000000000p+0f - (((f32)(pp_ld_u32(((pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/) + 28 /*.xScale*/)))) / ((f32)(pp_ld_u32(((pp_ld_u32(0x8002EBFCu) + 4 /*.comRegs*/) + 28 /*.xScale*/))))))) * 0x1.4000000000000p+2f))))));
        pp_st_u32(((pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/) + 24 /*.hStart*/), (((((u32)(left)) << 16)) | ((u32)(right))));
        pp_st_u32(((pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/) + 28 /*.xScale*/), pp_f2i_u32((((((f32)(pp_ld_s16(0x8002ECACu))) * xRatio) * pp_ld_f32(0x8002D4C0u)))));
        pp_st_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(0) * 20u) + 8 /*.vStart*/), ((u32)((((((top & 1023)) << 16)) | ((bottom & 1023))))));
        pp_st_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(0) * 20u) + 0 /*.origin*/), ((u32)((((s32)(pp_ld_s16(0x8002ECACu))) * 2))));
        (verticalScale = (u32)(pp_f2i_u32(((((((f32)(pp_ld_s16(0x8002ECAEu))) * yRatio) * pp_ld_f32(0x8002D4C4u)) + 0x1.0800000000000p+4f)))));
        if ((pp_ld_u32((((pp_ld_u32(0x8002EBFCu) + 40 /*.fldRegs*/) + (u32)(0) * 20u) + 0 /*.origin*/)) != pp_ld_u32((((pp_ld_u32(0x8002EBFCu) + 40 /*.fldRegs*/) + (u32)(1) * 20u) + 0 /*.origin*/))))
            {
                pp_st_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(1) * 20u) + 0 /*.origin*/), ((u32)((((s32)(pp_ld_s16(0x8002ECACu))) * 4))));
                pp_st_u32(((pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/) + 4 /*.width*/), ((u32)((((s32)(pp_ld_s16(0x8002ECACu))) * 2))));
                (verticalScale = (u32)((u32)verticalScale >> (1)));
            }
        else
            {
                pp_st_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(1) * 20u) + 0 /*.origin*/), ((u32)((((s32)(pp_ld_s16(0x8002ECACu))) * 2))));
                pp_st_u32(((pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/) + 4 /*.width*/), ((u32)(pp_ld_s16(0x8002ECACu))));
            }
        if ((pp_ld_u32(((pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/) + 0 /*.ctrl*/)) & ((u32)(64))))
            {
                pp_st_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(1) * 20u) + 8 /*.vStart*/), ((u32)((((((((top + 2)) & 1023)) << 16)) | ((((bottom + 2)) & 1023))))));
            }
        else
            {
                pp_st_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(1) * 20u) + 8 /*.vStart*/), ((u32)((((((top & 1023)) << 16)) | ((bottom & 1023))))));
            }
        (verticalScale = (u32)((u32)verticalScale & (u32)(((u32)(65520)))));
        pp_st_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(0) * 20u) + 4 /*.yScale*/), (((pp_ld_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(0) * 20u) + 4 /*.yScale*/)) & 4294901760u)) | verticalScale));
        pp_st_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(1) * 20u) + 4 /*.yScale*/), (((pp_ld_u32((((pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/) + (u32)(1) * 20u) + 4 /*.yScale*/)) & 4294901760u)) | verticalScale));
        pp_st_s16(0x8002B010u, ((s16)(2)));
        pp_call_v(0x80007CA0u, "ii", "osWritebackDCache", 2, pp_ai((u32)(((u32)(pp_ld_u32(0x8002B014u))))), pp_ai((u32)(((s32)(80u)))));
        pp_call_i(0x800071D0u, "i", "osSetGlobalIntMask", 1, pp_ai((u32)(saved)));
    }
}

/* update_viewport @ 0x80001F2C: mechanically ported by port.py */
void pp_update_viewport(s32 x, s32 y)
{
    {
        s32 left;
        s32 top;
        s32 right;
        s32 bottom;
        if ((pp_ld_u32(0x8002B014u) == ((u32)((((u32)(0)))))))
            return;
        (left = (s32)((((s32)(pp_ld_s16(0x8002ECA0u))) + x)));
        (top = (s32)((((s32)(pp_ld_s16(0x8002ECA2u))) + y)));
        (right = (s32)(((((s32)(pp_ld_s16(0x8002ECA4u))) + x) + ((s32)(pp_ld_s16(0x8002ECA8u))))));
        (bottom = (s32)(((((s32)(pp_ld_s16(0x8002ECA6u))) + y) + ((s32)(pp_ld_s16(0x8002ECAAu))))));
        if (((((left > ((s32)(pp_ld_s16(((0x8002AFC8u + (u32)(pp_ld_s16(0x8002EBF8u)) * 16u) + (u32)(0) * 2u))))) && (left < ((s32)(pp_ld_s16(((0x8002AFC8u + (u32)(pp_ld_s16(0x8002EBF8u)) * 16u) + (u32)(1) * 2u)))))) && (right > ((s32)(pp_ld_s16(((0x8002AFC8u + (u32)(pp_ld_s16(0x8002EBF8u)) * 16u) + (u32)(2) * 2u)))))) && (right < ((s32)(pp_ld_s16(((0x8002AFC8u + (u32)(pp_ld_s16(0x8002EBF8u)) * 16u) + (u32)(3) * 2u)))))))
            {
                pp_st_s16(0x8002ECB0u, ((s16)((((s32)(pp_ld_s16((((((u32)(0x8002AFFCu))) + (u32)(pp_ld_s16(0x8002EBF8u)) * 8u) + (u32)(0) * 2u)))) + x))));
            }
        if (((((top > ((s32)(pp_ld_s16(((0x8002AFC8u + (u32)(pp_ld_s16(0x8002EBF8u)) * 16u) + (u32)(4) * 2u))))) && (top < ((s32)(pp_ld_s16(((0x8002AFC8u + (u32)(pp_ld_s16(0x8002EBF8u)) * 16u) + (u32)(5) * 2u)))))) && (bottom > ((s32)(pp_ld_s16(((0x8002AFC8u + (u32)(pp_ld_s16(0x8002EBF8u)) * 16u) + (u32)(6) * 2u)))))) && (bottom < ((s32)(pp_ld_s16(((0x8002AFC8u + (u32)(pp_ld_s16(0x8002EBF8u)) * 16u) + (u32)(7) * 2u)))))))
            {
                pp_st_s16(0x8002ECB2u, ((s16)((((s32)(pp_ld_s16((((((u32)(0x8002AFFEu))) + (u32)(pp_ld_s16(0x8002EBF8u)) * 8u) + (u32)(0) * 2u)))) + y))));
            }
        pp_display_update();
    }
}

PPRet pp_thunk_update_viewport(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_update_viewport((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_update_viewport = { "update_viewport", 0x80001F2Cu, "ii", 'v', 32, pp_thunk_update_viewport, 'g' };
