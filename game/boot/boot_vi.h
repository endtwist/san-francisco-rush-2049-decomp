/*
 * boot_vi.h -- the VI modes of the viewport (boot_vi.c): the platform's own OSViMode records.
 */
#ifndef BOOT_VI_H
#define BOOT_VI_H
#include "native/types.h"

typedef struct ViModeState {
    OSViMode custom[2];     /* the buffers a viewport mode is built in */
    OSViMode *current;      /* the mode in force (NULL before the video is set up) */
} ViModeState;
extern ViModeState nat_vi;

const OSViMode *bv_base_mode(void);   /* the table entry the game picked its mode from (NULL before viewport_setup) */
void bv_mode_build(void);
OSViMode *bv_mode_in_force(void);   /* the buffer the last build left in force (from the model word when the host pointer is not set yet); NULL before the video is set up */
void bv_deadline_set(f32 secs);   /* ROM 0x800014F0 (viScheduleTick): the deadline of the VI timer is now + secs */
void bv_deadline_add(f32 secs);   /* ROM 0x8000153C (viAddTicks) */
void viUpdateTime(void);          /* ROM 0x800013F4 */
f32 viGetTimeToDeadline(void);    /* ROM 0x80001578 */
s32 viDeadlinePassed(void);       /* ROM 0x800015BC */
void update_viewport(s32 x, s32 y);   /* ROM 0x80001F2C: moves the viewport by (x, y) and rebuilds its VI mode (bv_mode_build, ROM 0x800015F0) */
#endif
