/*
 * boot_vi.h -- the VI modes of the viewport (boot_vi.c): the platform's own OSViMode records.
 */
#ifndef BOOT_VI_H
#define BOOT_VI_H
#include "native/types.h"

/* the platform's VI mode records; the mode in force is the pointer gViewportOffsetXExtra[3].mode (NULL before the video is set up) */
typedef struct ViModeState {
    OSViMode custom[2];     /* the buffers a viewport mode is built in */
    OSViMode foreign;       /* stands for a mode in force that is neither buffer (a loaded state; never built into) */
} ViModeState;
extern ViModeState vi_mode_state;

const OSViMode *bv_base_mode(void);   /* the table entry the game picked its mode from (NULL before viewport_setup) */
void bv_mode_build(void);
OSViMode *bv_mode_in_force(void);   /* the buffer the last build left in force; NULL before the video is set up */
void bv_deadline_set(f32 secs);   /* ROM (viScheduleTick): the deadline of the VI timer is now + secs */
void bv_deadline_add(f32 secs);   /* ROM (viAddTicks) */
void viUpdateTime(void);          /* ROM */
f32 viGetTimeToDeadline(void);    /* ROM */
s32 viDeadlinePassed(void);       /* ROM */
void update_viewport(s32 x, s32 y);   /* ROM: moves the viewport by (x, y) and rebuilds its VI mode (bv_mode_build, ROM) */
#endif
