/*
 * voices_stop_all — flags every active voice for stopping.
 *
 * For each of the snd_voice_slot_count entries of the voice table (voice_slots_view) whose in-use flag is set, sets the stop mark. Then sets
 * the stop-pending flag (voice_handle_state.stop_pending), which the audio thread clears once it has carried out the stops.
 *
 * ROM: 0x800958B8 (100 bytes)
 */
#include "native/types.h"

void pp_voices_stop_all(void);

/* Flags every active voice slot (voice_slots_view) to stop and raises the stop-pending flag, which is the top byte of the word
 * voice_handle_state.stop_pending. */
void pp_voices_stop_all(void)
{
    s32 i;
    for (i = 0; i < snd_voice_slot_count.count && i < (s32)(sizeof voice_slots_view / sizeof voice_slots_view[0]); i++) {
        if (voice_slots_view[i].in_use)
            voice_slots_view[i].stop_marked = 1;
    }
    voice_handle_state.stop_pending = (s32)(((u32)voice_handle_state.stop_pending & 0x00FFFFFFu) | (1u << 24));
}
