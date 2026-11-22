/*
 * os_vi.c -- the video interface context routines of the kernel (libultra): the mode record copy, the VI init and the swap of the
 * pending context into the registers, on KViContext / KViMode of os_kernel.h.
 *
 * ROM: 0x80007840 osViModeTableGet
 * ROM: 0x8000C540 osViInit
 * ROM: 0x8000C660 osGetActiveQueue (= osViGetCurrentContext)
 * ROM: 0x8000C670 __osViSwapContext
 *
 * Native: the two contexts are k_vi_contexts[]; __osViCurr is the one the registers hold, __osViNext the pending one. A frame
 * buffer address is a pointer (the origin register holds it), osVirtualToPhysical does not exist. The three mode records of the
 * table are boot data of the cartridge's libultra that the host fills (the native build presents frames itself and reads
 * nothing of them but `ctrl`).
 */
#include "libultra/os_kernel.h"

#include <string.h>

#define VI_STATE_X_RELATIVE 0x02u
#define VI_STATE_Y_RELATIVE 0x04u
#define VI_STATE_BLACK 0x20u
#define VI_STATE_SPECIAL_ORIGIN_OFF 0x40u
#define VI_STATE_SPECIAL_Y 0x80u
#define VI_STATE_START 0x20u
#define VI_SCALE_HIGH_MASK 0xFFFFF000u
#define VI_Y_SCALE_FRACTION_MASK 0xFFFu
#define VI_SPECIAL_Y_MASK 0x03FF0000u
#define VI_LINE_WAIT 0x0Bu              /* init waits until the beam is above this line */

KViContext k_vi_contexts[2];
KViContext *__osViCurr;
KViContext *__osViNext;
KViMode k_vi_mode_table[3];
uint32_t k_vi_mgr_event_count;
static KViModeRec g_mode_rec;

/* Copies the mode record to the kernel's scratch record and returns it. The ROM turns its seven address words into physical
 * addresses first; a native address is its own physical address. */
const KViModeRec *osViModeTableGet(const KViModeRec *src)
{
    g_mode_rec = *src;
    return &g_mode_rec;
}

/* The context the VI registers currently hold. */
KViContext *osViGetCurrentContext(void)
{
    return __osViCurr;
}

/* The y scale register value: the field's fractional scale times the context's factor, 0xFFFFFFFF when that is out of range. */
static uint32_t scaled_y(float factor, uint32_t field_y_scale)
{
    float scaled = factor * (float)(field_y_scale & VI_Y_SCALE_FRACTION_MASK);

    if (scaled != scaled || scaled <= -1.0f || scaled >= 4294967296.0f)
        return 0xFFFFFFFFu;
    if (scaled < 0.0f)
        return 0;
    return (uint32_t)scaled;
}

/* Programs the VI registers from the pending context, then makes it the current one; the old current context becomes the
 * pending one with the new contents. */
void __osViSwapContext(void)
{
    KViContext *next = __osViNext;
    KViMode *mode = next->modep;
    const KViFieldRegs *field = &mode->field[nat_hw_read(HW_VI_CURRENT) & 1u];
    const uint8_t *origin_base = (const uint8_t *)next->framep;
    const uint8_t *origin = origin_base + field->origin;
    uint32_t h_start;
    uint32_t v_start;
    KViContext *old;

    if (next->state & VI_STATE_X_RELATIVE)
        next->x_scale = next->x_scale | (mode->x_scale & VI_SCALE_HIGH_MASK);
    else
        next->x_scale = mode->x_scale;
    if (next->state & VI_STATE_Y_RELATIVE)
        next->y_scale = scaled_y(next->y_factor, field->y_scale) | (field->y_scale & VI_SCALE_HIGH_MASK);
    else
        next->y_scale = field->y_scale;
    v_start = (field->v_start - (k_vi_mgr_event_count << 16)) + k_vi_mgr_event_count;
    h_start = mode->h_start;
    if (next->state & VI_STATE_BLACK)
        h_start = 0;
    if (next->state & VI_STATE_SPECIAL_ORIGIN_OFF) {
        next->y_scale = 0;
        origin = origin_base;
    }
    if (next->state & VI_STATE_SPECIAL_Y) {
        next->y_scale = ((uint32_t)next->special_origin << 16) & VI_SPECIAL_Y_MASK;
        origin = origin_base;
    }
    nat_hw_write_ptr(HW_VI_ORIGIN, origin);
    nat_hw_write(HW_VI_WIDTH, mode->width);
    nat_hw_write(HW_VI_BURST, mode->burst);
    nat_hw_write(HW_VI_V_SYNC, mode->v_sync);
    nat_hw_write(HW_VI_H_SYNC, mode->h_sync);
    nat_hw_write(HW_VI_LEAP, mode->leap);
    nat_hw_write(HW_VI_H_START, h_start);
    nat_hw_write(HW_VI_V_START, v_start);
    nat_hw_write(HW_VI_V_BURST, field->v_burst);
    nat_hw_write(HW_VI_INTR, field->v_intr);
    nat_hw_write(HW_VI_X_SCALE, next->x_scale);
    nat_hw_write(HW_VI_Y_SCALE, next->y_scale);
    nat_hw_write(HW_VI_STATUS, next->control);
    old = __osViCurr;
    __osViCurr = next;
    __osViNext = old;
    *old = *next;
}

/* Clears both contexts, points the pending one at the mode of the TV standard (PAL, MPAL, else NTSC), waits for the beam to be
 * above line 11 and swaps the context in. */
void osViInit(void)
{
    KViContext *next;

    memset(k_vi_contexts, 0, sizeof k_vi_contexts);
    __osViCurr = &k_vi_contexts[0];
    __osViNext = &k_vi_contexts[1];
    next = __osViNext;
    next->retrace_count = 1;
    __osViCurr->retrace_count = 1;
    next->framep = NULL;
    __osViCurr->framep = NULL;
    if (osTvType == 0)
        next->modep = &k_vi_mode_table[0];
    else if (osTvType == 2)
        next->modep = &k_vi_mode_table[1];
    else
        next->modep = &k_vi_mode_table[2];
    next->state = VI_STATE_START;
    next->control = next->modep->ctrl;
    while (nat_hw_read(HW_VI_CURRENT) >= VI_LINE_WAIT)
        ;
    nat_hw_write(HW_VI_STATUS, 0);
    __osViSwapContext();
}
