/*
 * frame_callbacks_run — runs the registered per-frame callbacks.
 *
 * If the callback table has not been initialised (s8 0x801147C4 is 0) it calls frame_callbacks_init, then calls
 * every nonzero entry of the callback pointer table 0x801551E8..0x80155210 (ten entries) in order.
 *
 * ROM: 0x800C9528 (104 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

#undef frame_callbacks_run   /* rom_calls.h names every ROM function as a call macro; this file defines it */

typedef void (*FrameCallbackFn)(void);

void frame_callbacks_run(void);
extern void pp_frame_callbacks_init(void);   /* boot/frame_callbacks_init.c */
extern void pp_text_pulse_update(void);      /* frontend/text_pulse_update.c */

/* The callback a table entry registers. The entries still hold the ROM address the registering code passes (frame_callback_add; the model keeps them as s32); the only one
 * ever registered is the pulsing text colour update (text_color_set), the one callee of the recorded sessions. */
static FrameCallbackFn frame_callback_fn(u32 callback)
{
    if (callback != 0x800947F0u)
        pp_fault("frame_callbacks_run: unknown callback", callback);
    return pp_text_pulse_update;
}

/* Entry i of the callback table. The entries are the ROM addresses of the callbacks (frame_callback_fn turns one into the function); the model cuts the ten-word table where bigger blocks overlap it: entry 0 is a member of track_801527A4, entries
 * 1..9 of unk_801551EC. */
static u32 frame_callback(s32 i)
{
    switch (NAT_IDX(i, 10)) {
    case 0: return (u32)track_801527A4.unk_0_2A44;
    default: return unk_801551EC.unk_0[i - 1];
    }
}

/* frame_callbacks_run @ 0x800C9528 */
void frame_callbacks_run(void)
{
    s32 i;
    if (frame_callbacks.initialized == 0) {
        NAT_CALL(frame_callbacks_init(), pp_frame_callbacks_init());
    }
    for (i = 0; i < 10; i++) {
        u32 callback = frame_callback(i);
        if (callback != 0) {
            NAT_CALL(pp_call_v(callback, "", "indirect", 0), frame_callback_fn(callback)());
        }
    }
}

PPRet pp_thunk_frame_callbacks_run(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    frame_callbacks_run();
    return r;
}
const PPPortInfo pp_info_frame_callbacks_run = { "frame_callbacks_run", 0x800C9528u, "", 'v', 32, pp_thunk_frame_callbacks_run, 'g' };
