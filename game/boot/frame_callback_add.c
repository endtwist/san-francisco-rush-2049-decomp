/*
 * frame_callback_add — adds a callback to the table of per-frame callbacks.
 *
 * The table has ten slots. The first call (the `initialized` flag is 0) clears it.
 * The callback pointer goes into the first empty slot; with all ten full it is dropped. The file
 * holds a private copy of the first-use clearing.
 *
 * ROM: 0x800B7438 (96 bytes)  frame_callback_add
 * ROM: 0x800B73E4 (84 bytes)  the first-use clearing, standalone in frame_callbacks_init.c
 * Native: the slot table has no array root in the model (slot 0 and slots 1..9 live in two different blocks), so frame_callback_slot() picks the member by index; a slot holds the callback function (FrameCallback, NULL = free).
 */
#include "native/types.h"

void pp_frame_callback_add(FrameCallback callback);

/* Slot i of the ten-word callback table. The model has no array root for it, so the slot is picked by index:
 * slot 0 is track_state_block.frame_callback_0 and slots 1..9 are frame_callbacks_1_9.slots[0..8]. */
static FrameCallback *frame_callback_slot(int i)
{
    if (i < 0 || i >= 10)
        pp_fault("frame callback slot out of range", (u32)i);
    return i == 0 ? &track_state_block.frame_callback_0 : &frame_callbacks_1_9.slots[i - 1];
}

/* the first-use clearing of the table (the standalone copy is pp_frame_callbacks_init) */
static void callbacks_clear_once(void)
{
    if (frame_callbacks.initialized == 0) {
        int i;
        frame_callbacks.initialized = 1;
        for (i = 0; i < 10; i++)
            *frame_callback_slot(i) = NULL;
    }
}

/* Stores the callback in the first free of the ten slots; nothing happens when all are taken. */
void pp_frame_callback_add(FrameCallback callback)
{
    int i;
    if (frame_callbacks.initialized == 0)
        callbacks_clear_once();
    for (i = 0; i < 10; i++) {
        FrameCallback *slot = frame_callback_slot(i);
        if (*slot == NULL) {
            *slot = callback;
            break;
        }
    }
}
