/*
 * frame_callbacks_init — clears the table of per-frame callbacks on first use.
 *
 * When the byte at 0x801147C4 is 0 it sets it to 1 and zeroes the ten word slots at 0x801551E8.
 *
 * ROM: 0x800B73E4 (84 bytes)
 * Native: the slot table has no array root in the model (slot 0 and slots 1..9 live in two different blocks), so frame_callback_slot() picks the member by index.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_frame_callbacks_init(void);

/* Slot i of the ten-word callback table at 0x801551E8. The model has no array root for it, so the slot is picked by index:
 * slot 0 is track_801527A4.unk_0_2A44 and slots 1..9 are unk_801551EC.unk_0[0..8]. */
static s32 *frame_callback_slot(int i)
{
    if (i < 0 || i >= 10)
        pp_fault("frame callback slot out of range", (u32)i);
    return i == 0 ? &track_801527A4.unk_0_2A44 : (s32 *)&unk_801551EC.unk_0[i - 1];
}

/* Zeroes the ten callback slots the first time (frame_callbacks.initialized is 0), then marks the table initialized. */
void pp_frame_callbacks_init(void)
{
    if (frame_callbacks.initialized == 0) {
        int i;
        frame_callbacks.initialized = 1;
        for (i = 0; i < 10; i++)
            *frame_callback_slot(i) = 0;
    }
}

PPRet pp_thunk_frame_callbacks_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frame_callbacks_init();
    return r;
}
const PPPortInfo pp_info_frame_callbacks_init = { "frame_callbacks_init", 0x800B73E4u, "", 'v', 32, pp_thunk_frame_callbacks_init, 'g' };
