/*
 * voices_stop_all — flags every active voice for stopping.
 *
 * For each of the 0x801460F4 entries of the voice table (*0x80144C48,
 * 24 bytes each) whose byte +0 is non-zero, sets the stop-request byte
 * at +4 to 1. Then sets the stop-pending byte 0x8011028C, which the audio
 * thread clears once it has carried out the stops.
 *
 * ROM: 0x800958B8 (100 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_voices_stop_all(void);

/* Flags every active voice slot (voice_slots_view) to stop and raises the stop-pending flag. The flag is the byte at N64 +0 of the word
 * voice_handle_state.stop_pending (big-endian: its top byte). */
void pp_voices_stop_all(void)
{
    s32 i;
    for (i = 0; i < snd_voice_slot_count.count && i < (s32)(sizeof voice_slots_view / sizeof voice_slots_view[0]); i++) {
        if (voice_slots_view[i].in_use)
            voice_slots_view[i].stop_marked = 1;
    }
    voice_handle_state.stop_pending = (s32)(((u32)voice_handle_state.stop_pending & 0x00FFFFFFu) | (1u << 24));
}
