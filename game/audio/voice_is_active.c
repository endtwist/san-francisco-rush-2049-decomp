/*
 * voice_is_active — tells whether a voice id still refers to a live voice.
 *
 * The low byte of the id indexes the voice table (snd_voices.table, VoiceSlot records). Returns 0 for id -1 or when the slot's handle differs
 * from the id. A matching slot that has been started (hold non-zero) is live while MusyX sndFXCheck on its fx_handle does not return -1; a
 * matching slot not yet started counts as live.
 *
 * ROM: 0x800987E8 (120 bytes)
 */
#include "native/types.h"
#include "native/nat_voice.h"
u32 pp_sndFXCheck(u32 value);

/* True while the voice with this id is playing: it holds a slot of the voice table and, once started, its effect is live. */
s32 pp_voice_is_active(s32 id)
{
    VoiceSlot *voice;

    if (id != -1) {
        voice = voice_slot_any((u8)id);
        if (voice != NULL && id == voice->handle) {
            if (voice->hold != 0)
                return pp_sndFXCheck(voice->fx_handle) != (u32)-1;
            return 1;
        }
    }
    return 0;
}
