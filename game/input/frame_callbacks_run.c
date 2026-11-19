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
#include "rom_calls.h"

#undef frame_callbacks_run   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void frame_callbacks_run(void);

/* Entry i of the callback table. The entries are the ROM addresses of the callbacks (the callees are dispatched by address until they
 * are converted); the model cuts the ten-word table where bigger blocks overlap it: entry 0 is a member of track_801527A4, entries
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
        frame_callbacks_init();
    }
    for (i = 0; i < 10; i++) {
        u32 callback = frame_callback(i);
        if (callback != 0) {
            pp_call_v(callback, "", "indirect", 0);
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
