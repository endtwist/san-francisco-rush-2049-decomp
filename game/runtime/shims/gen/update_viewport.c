/*
 * update_viewport — moves the VI viewport by an offset and rebuilds the VI mode.
 *
 * Adds the offset (x, y) to the viewport rectangle and, when the new edges stay inside the
 * per-TV-type limits (table at 0x8002AFC8), stores the new offsets (0x8002ECB0, 0x8002ECB2); then
 * runs the file-private copy of the VI mode builder (ROM 0x800015F0), which writes a custom OSViMode
 * (80 bytes) into one of two buffers at 0x8002EC00 and flips 0x8002B014 to it, applying the screen
 * geometry, the x and y scale and the field origins, and sets the pending-change counter 0x8002B010 to 2.
 *
 * ROM: 0x80001F2C  update_viewport
 * ROM: 0x800015F0  vi_mode_build
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_vi_mode_build(void);
void pp_update_viewport(s32 x, s32 y);

static /* display_update @ 0x800015F0 */
void pp_vi_mode_build(void)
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
        if (LD(gViewportStruct) == 0)
            return;
        left = LD(gViewportLeftEdge) + LD(gViewportScaleX);
        right = LD(gViewportRightEdge) + LD(gViewportScaleX) + LD(gViewportXOverflow);
        top = LD(gViewportTopEdge) + LD(gViewportScaleY);
        bottom = LD(gViewportBottomEdge) + LD(gViewportScaleY) + LD(gViewportYOverflow);
        xRatio = (f32)(LD(gViewportRightEdge) - LD(gViewportLeftEdge)) / (f32)(right - left);
        yRatio = (f32)(LD(gViewportBottomEdge) - LD(gViewportTopEdge)) / (f32)(bottom - top);
        saved = osSetIntMask(1);
        if (pp_ld_u32(0x8002B014u) == 0x8002EC00u + 0 * 80u)
            {
                pp_st_u32(0x8002B014u, 0x8002EC00u + 1 * 80u);
            }
        else
            {
                pp_st_u32(0x8002B014u, 0x8002EC00u + 0 * 80u);
            }
        rom_memcpy(pp_ld_u32(0x8002B014u), pp_ld_u32(0x8002EBFCu), 80u);
        left = pp_f2i_s32((f32)left - (1.0f - (f32)pp_ld_u32(pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/ + 28 /*.xScale*/) / (f32)pp_ld_u32(LD(gViewportStruct) + 4 /*.comRegs*/ + 28 /*.xScale*/)) * 5.0f);
        pp_st_u32(pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/ + 24 /*.hStart*/, ((u32)left << 16) | (u32)right);
        pp_st_u32(pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/ + 28 /*.xScale*/, pp_f2i_u32(((f32)LD(gViewportScale) * xRatio) * LD(gViewportFloatA)));
        pp_st_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 0 * 20u + 8 /*.vStart*/, (u32)(((top & 1023) << 16) | (bottom & 1023)));
        pp_st_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 0 * 20u + 0 /*.origin*/, (u32)(LD(gViewportScale) * 2));
        verticalScale = pp_f2i_u32(((f32)LD(gViewportScaleYAlt) * yRatio) * LD(gViewportFloatB) + 16.5f);
        if (pp_ld_u32(LD(gViewportStruct) + 40 /*.fldRegs*/ + 0 * 20u + 0 /*.origin*/) != pp_ld_u32(LD(gViewportStruct) + 40 /*.fldRegs*/ + 1 * 20u + 0 /*.origin*/))
            {
                pp_st_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 1 * 20u + 0 /*.origin*/, (u32)(LD(gViewportScale) * 4));
                pp_st_u32(pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/ + 4 /*.width*/, (u32)(LD(gViewportScale) * 2));
                verticalScale = verticalScale >> 1;
            }
        else
            {
                pp_st_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 1 * 20u + 0 /*.origin*/, (u32)(LD(gViewportScale) * 2));
                pp_st_u32(pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/ + 4 /*.width*/, (u32)LD(gViewportScale));
            }
        if (pp_ld_u32(pp_ld_u32(0x8002B014u) + 4 /*.comRegs*/ + 0 /*.ctrl*/) & 64)
            {
                pp_st_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 1 * 20u + 8 /*.vStart*/, (u32)((((top + 2) & 1023) << 16) | ((bottom + 2) & 1023)));
            }
        else
            {
                pp_st_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 1 * 20u + 8 /*.vStart*/, (u32)(((top & 1023) << 16) | (bottom & 1023)));
            }
        verticalScale = verticalScale & 65520;
        pp_st_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 0 * 20u + 4 /*.yScale*/, (pp_ld_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 0 * 20u + 4 /*.yScale*/) & 4294901760u) | verticalScale);
        pp_st_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 1 * 20u + 4 /*.yScale*/, (pp_ld_u32(pp_ld_u32(0x8002B014u) + 40 /*.fldRegs*/ + 1 * 20u + 4 /*.yScale*/) & 4294901760u) | verticalScale);
        pp_st_s16(0x8002B010u, 2);
        rom_osWritebackDCache(pp_ld_u32(0x8002B014u), 80u);
        osSetIntMask(saved);
    }
}

/* update_viewport @ 0x80001F2C */
void pp_update_viewport(s32 x, s32 y)
{
    {
        s32 left;
        s32 top;
        s32 right;
        s32 bottom;
        if (pp_ld_u32(0x8002B014u) == 0)
            return;
        left = LD(gViewportLeftEdge) + x;
        top = LD(gViewportTopEdge) + y;
        right = LD(gViewportRightEdge) + x + LD(gViewportXOverflow);
        bottom = LD(gViewportBottomEdge) + y + LD(gViewportYOverflow);
        if (left > LD(gViewportBoundsTable, LD(gViewportX), left_min) && left < LD(gViewportBoundsTable, LD(gViewportX), left_max) && right > LD(gViewportBoundsTable, LD(gViewportX), right_min) && right < LD(gViewportBoundsTable, LD(gViewportX), right_max))
            {
                ST(gViewportScaleX, (s16)(pp_ld_s16(0x8002AFFCu + (u32)LD(gViewportX) * 8u + 0 * 2u) + x));
            }
        if (top > LD(gViewportBoundsTable, LD(gViewportX), top_min) && top < LD(gViewportBoundsTable, LD(gViewportX), top_max) && bottom > LD(gViewportBoundsTable, LD(gViewportX), bottom_min) && bottom < LD(gViewportBoundsTable, LD(gViewportX), bottom_max))
            {
                ST(gViewportScaleY, (s16)(pp_ld_s16(0x8002AFFEu + (u32)LD(gViewportX) * 8u + 0 * 2u) + y));
            }
        pp_vi_mode_build();
    }
}

PPRet pp_thunk_update_viewport(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_update_viewport((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_update_viewport = { "update_viewport", 0x80001F2Cu, "ii", 'v', 32, pp_thunk_update_viewport, 'g' };
