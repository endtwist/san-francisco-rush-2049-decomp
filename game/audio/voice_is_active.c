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
u32 sndFXCheck(u32 value);

/* True while the voice with this id is playing: it holds a slot of the voice table and, once started, its effect is live. */
s32 voice_is_active(s32 id)
{
    s8 hold;
    u32 fx_handle;

    if (id != -1) {
        if (id == voice_slot_handle_any((u8)id)) {
            (void)voice_slot_read_any((u8)id, &hold, &fx_handle);   /* the slot's members, or the bytes past the table the handle names, as the original reads them */
            if (hold != 0)
                return sndFXCheck(fx_handle) != (u32)-1;
            return 1;
        }
    }
    return 0;
}
