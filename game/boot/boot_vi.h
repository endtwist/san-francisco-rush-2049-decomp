/*
 * boot_vi.h -- the VI modes of the viewport (boot_vi.c, runtime/shims/gen/update_viewport.c): the platform's own OSViMode records.
 */
#ifndef BOOT_VI_H
#define BOOT_VI_H
#include "native/types.h"

typedef struct ViModeState {
    OSViMode custom[2];     /* the buffers a viewport mode is built in */
    OSViMode *current;      /* the mode in force (NULL before the video is set up) */
} ViModeState;
extern ViModeState nat_vi;

void bv_mode_build(void);
void viUpdateTime(void);          /* ROM 0x800013F4 */
f32 viGetTimeToDeadline(void);    /* ROM 0x80001578 */
s32 viDeadlinePassed(void);       /* ROM 0x800015BC */   /* the viewport's VI mode in the buffer that is not in force (ROM 0x800015F0) */
#endif
