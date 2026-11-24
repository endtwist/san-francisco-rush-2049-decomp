/*
 * frame_callbacks_run — runs the registered per-frame callbacks.
 *
 * If the callback table has not been initialised (frame_callbacks.initialized is 0) it calls frame_callbacks_init, then calls every
 * nonzero entry of the ten-entry callback table in order. The only callback ever registered is the pulsing text colour update.
 *
 * ROM: 0x800C9528 (104 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"


typedef void (*FrameCallbackFn)(void);

void frame_callbacks_run(void);
extern void pp_frame_callbacks_init(void);   /* boot/frame_callbacks_init.c */
extern void pp_text_pulse_update(void);      /* frontend/text_pulse_update.c */

/* The function a table entry names. The entries hold the code id the registering code passes (frame_callback_add); the only one ever registered is the pulsing text colour update. */
static FrameCallbackFn frame_callback_fn(u32 callback)
{
    if (callback != 0x800947F0u)
        pp_fault("frame_callbacks_run: unknown callback", callback);
    return pp_text_pulse_update;
}

/* Entry i of the callback table: entry 0 is a member of track_state_block, entries 1..9 are frame_callbacks_1_9. */
static u32 frame_callback(s32 i)
{
    switch (NAT_IDX(i, 10)) {
    case 0: return (u32)track_state_block.frame_callback_0;
    default: return frame_callbacks_1_9.slots[i - 1];
    }
}

void frame_callbacks_run(void)
{
    s32 i;
    if (frame_callbacks.initialized == 0) {
        pp_frame_callbacks_init();
    }
    for (i = 0; i < 10; i++) {
        u32 callback = frame_callback(i);
        if (callback != 0) {
            frame_callback_fn(callback)();
        }
    }
}
