/*
 * frame_callback_add — adds a callback to the table of per-frame callbacks.
 *
 * The table has ten word slots at 0x801551E8. The first call (byte 0x801147C4 is 0) clears it.
 * The callback pointer goes into the first empty slot; with all ten full it is dropped. The file
 * holds a private copy of the first-use clearing (ROM 0x800B73E4).
 *
 * ROM: 0x800B7438 (96 bytes)  frame_callback_add
 * ROM: 0x800B73E4 (84 bytes)  the first-use clearing, standalone in frame_callbacks_init.c
 * Native: the slot table has no array root in the model (slot 0 and slots 1..9 live in two different blocks), so frame_callback_slot() picks the member by index; the slot holds the callback's address as an s32 in the model.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_frame_callback_add(s32 arg0);

/* Slot i of the ten-word callback table at 0x801551E8. The model has no array root for it, so the slot is picked by index:
 * slot 0 is track_801527A4.unk_0_2A44 and slots 1..9 are unk_801551EC.unk_0[0..8]. */
static s32 *frame_callback_slot(int i)
{
    if (i < 0 || i >= 10)
        pp_fault("frame callback slot out of range", (u32)i);
    return i == 0 ? &track_801527A4.unk_0_2A44 : (s32 *)&unk_801551EC.unk_0[i - 1];
}

/* the first-use clearing of the table (ROM 0x800B73E4; the standalone copy is pp_frame_callbacks_init) */
static void callbacks_clear_once(void)
{
    if (frame_callbacks.initialized == 0) {
        int i;
        frame_callbacks.initialized = 1;
        for (i = 0; i < 10; i++)
            *frame_callback_slot(i) = 0;
    }
}

/* Stores the callback (its address) in the first free of the ten slots; nothing happens when all are taken. */
void pp_frame_callback_add(s32 arg0)
{
    int i;
    if (frame_callbacks.initialized == 0)
        callbacks_clear_once();
    for (i = 0; i < 10; i++) {
        s32 *slot = frame_callback_slot(i);
        if (*slot == 0) {
            *slot = arg0;
            break;
        }
    }
}

PPRet pp_thunk_frame_callback_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frame_callback_add((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_frame_callback_add = { "frame_callback_add", 0x800B7438u, "i", 'v', 32, pp_thunk_frame_callback_add, 'g' };
