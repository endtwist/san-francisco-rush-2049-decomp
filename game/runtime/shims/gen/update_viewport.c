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
 * Native: the VI modes are platform objects, not sim state: an OSViMode record (80 bytes, libultra layout with host words), the mode the game selected (vi.source, what the global word gViewportStruct points to), the two custom buffers, the current mode and the pending-change counter are the module's `vi` state; the viewport edges, scales and the two float factors are the native globals, the limit table gViewportBoundsTable[gViewportX] (checked) and the per-TV offsets (gViewportOffsetXExtra[gViewportX]) are native tables. The thunk fills `vi` from the words the model keeps (the source record, 0x8002EC00.., 0x8002B010/0x8002B014) and writes back what changed. The cache write-back of the record is dropped (the native record has no cache), the 80-byte copy is a struct copy.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

typedef struct OSViMode {
    u32 type;
    struct { u32 ctrl, width, burst, vSync, hSync, leap, hStart, xScale, vCurrent; } comRegs;
    struct { u32 origin, yScale, vStart, vBurst, vIntr; } fldRegs[2];
} OSViMode;

typedef struct ViState {
    const OSViMode *source;     /* the mode the game selected (NULL: none yet) */
    OSViMode custom[2];         /* the buffers the viewport mode is built in */
    OSViMode *current;          /* the mode in force (NULL before the video is set up) */
    s16 pending;                /* changes the video interrupt still has to apply */
} ViState;
static ViState vi;

static void pp_vi_mode_build(void);
void pp_update_viewport(s32 x, s32 y);

/* Builds the viewport's VI mode (ROM 0x800015F0, private to this file): a copy of the selected mode with the horizontal start/end, the
 * x and y scales, the field origins and vertical windows of the current viewport rectangle, in the buffer that is not in force. */
static void pp_vi_mode_build(void)
{
    u32 saved;
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    u32 verticalScale;
    f32 xRatio;
    f32 yRatio;
    OSViMode *cur;
    if (vi.source == NULL)
        return;
    left = gViewportLeftEdge + gViewportScaleX;
    right = gViewportRightEdge + gViewportScaleX + gViewportXOverflow;
    top = gViewportTopEdge + gViewportScaleY;
    bottom = gViewportBottomEdge + gViewportScaleY + gViewportYOverflow;
    xRatio = (f32)(gViewportRightEdge - gViewportLeftEdge) / (f32)(right - left);
    yRatio = (f32)(gViewportBottomEdge - gViewportTopEdge) / (f32)(bottom - top);
    saved = osSetIntMask(1);
    vi.current = vi.current == &vi.custom[0] ? &vi.custom[1] : &vi.custom[0];
    cur = vi.current;
    *cur = *vi.source;
    left = pp_f2i_s32((f32)left - (1.0f - (f32)cur->comRegs.xScale / (f32)vi.source->comRegs.xScale) * 5.0f);
    cur->comRegs.hStart = ((u32)left << 16) | (u32)right;
    cur->comRegs.xScale = pp_f2i_u32(((f32)gViewportScale * xRatio) * gViewportFloatA);
    cur->fldRegs[0].vStart = (u32)(((top & 1023) << 16) | (bottom & 1023));
    cur->fldRegs[0].origin = (u32)(gViewportScale * 2);
    verticalScale = pp_f2i_u32(((f32)gViewportScaleYAlt * yRatio) * gViewportFloatB + 16.5f);
    if (vi.source->fldRegs[0].origin != vi.source->fldRegs[1].origin) {
        cur->fldRegs[1].origin = (u32)(gViewportScale * 4);
        cur->comRegs.width = (u32)(gViewportScale * 2);
        verticalScale = verticalScale >> 1;
    } else {
        cur->fldRegs[1].origin = (u32)(gViewportScale * 2);
        cur->comRegs.width = (u32)gViewportScale;
    }
    if (cur->comRegs.ctrl & 64)
        cur->fldRegs[1].vStart = (u32)((((top + 2) & 1023) << 16) | ((bottom + 2) & 1023));
    else
        cur->fldRegs[1].vStart = (u32)(((top & 1023) << 16) | (bottom & 1023));
    verticalScale = verticalScale & 65520;
    cur->fldRegs[0].yScale = (cur->fldRegs[0].yScale & 4294901760u) | verticalScale;
    cur->fldRegs[1].yScale = (cur->fldRegs[1].yScale & 4294901760u) | verticalScale;
    vi.pending = 2;
    osSetIntMask(saved);
}

/* Moves the viewport by (x, y): an axis takes the new offset when the moved edges stay strictly inside the limits of the TV type
 * gViewportX; then the VI mode is rebuilt. Does nothing before the video is set up (no current mode). */
void pp_update_viewport(s32 x, s32 y)
{
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    const gViewportBoundsTable_t *lim;
    const gViewportOffsetXExtra_t *off;
    if (vi.current == NULL)
        return;
    lim = &NAT_AT(gViewportBoundsTable, gViewportX);
    off = &NAT_AT(gViewportOffsetXExtra, gViewportX);
    left = gViewportLeftEdge + x;
    top = gViewportTopEdge + y;
    right = gViewportRightEdge + x + gViewportXOverflow;
    bottom = gViewportBottomEdge + y + gViewportYOverflow;
    if (left > lim->left_min && left < lim->left_max && right > lim->right_min && right < lim->right_max)
        gViewportScaleX = (s16)((s16)(off->unk_4 >> 16) + x);
    if (top > lim->top_min && top < lim->top_max && bottom > lim->bottom_min && bottom < lim->bottom_max)
        gViewportScaleY = (s16)((s16)off->unk_6 + y);
    pp_vi_mode_build();
}

/* The words of an OSViMode record at N64 address a, as a host record (20 words). */
static void vi_load(OSViMode *m, u32 a)
{
    u32 *w = (u32 *)m;
    for (u32 i = 0; i < sizeof *m / 4; i++)
        w[i] = nb_get_u32(a + 4 * i);
}

static void vi_store(const OSViMode *m, const OSViMode *orig, u32 a)
{
    const u32 *w = (const u32 *)m, *o = (const u32 *)orig;
    for (u32 i = 0; i < sizeof *m / 4; i++)
        if (w[i] != o[i])
            nb_put_u32(a + 4 * i, w[i]);
}

PPRet pp_thunk_update_viewport(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 src = nb_get_u32(0x8002EBFCu), cur = nb_get_u32(0x8002B014u), pend = nb_get_u32(0x8002B010u);
    OSViMode srcm, other, orig[2];
    vi_load(&vi.custom[0], 0x8002EC00u); vi_load(&vi.custom[1], 0x8002EC50u);
    orig[0] = vi.custom[0]; orig[1] = vi.custom[1];
    vi.source = NULL;
    if (src != 0) { vi_load(&srcm, src); vi.source = &srcm; }
    memset(&other, 0, sizeof other);
    vi.current = cur == 0x8002EC00u ? &vi.custom[0] : cur == 0x8002EC50u ? &vi.custom[1] : cur != 0 ? &other : NULL;
    vi.pending = (s16)(pend >> 16);
    pp_update_viewport((s32)a[0].v.i, (s32)a[1].v.i);
    vi_store(&vi.custom[0], &orig[0], 0x8002EC00u); vi_store(&vi.custom[1], &orig[1], 0x8002EC50u);
    if (vi.current == &vi.custom[0] && cur != 0x8002EC00u) nb_put_u32(0x8002B014u, 0x8002EC00u);
    if (vi.current == &vi.custom[1] && cur != 0x8002EC50u) nb_put_u32(0x8002B014u, 0x8002EC50u);
    if ((u32)(u16)vi.pending != (pend >> 16)) nb_put_u32(0x8002B010u, ((u32)(u16)vi.pending << 16) | (pend & 0xFFFFu));
    return r;
}
const PPPortInfo pp_info_update_viewport = { "update_viewport", 0x80001F2Cu, "ii", 'v', 32, pp_thunk_update_viewport, 'g' };
