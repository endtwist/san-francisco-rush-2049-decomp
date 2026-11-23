/*
 * voice_is_active — tells whether a voice id still refers to a live voice.
 *
 * The low byte of the id indexes the voice table at *0x80144C48 (24-byte
 * entries). Returns 0 for id -1 or when the entry's id (+8) differs from
 * the id. A matching entry that has been started (byte +1 non-zero) is
 * live while MusyX sndFXCheck (ROM 0x800201D0) on its handle (+16) does
 * not return -1; a matching entry not yet started counts as live.
 *
 * ROM: 0x800987E8 (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u32 pp_sndFXCheck(u32 value);

s32 pp_voice_is_active(s32 id);

/* True while the voice with this id is playing: it holds a slot of the voice table (voice_slots_view) and, once started, its effect is live. */
s32 pp_voice_is_active(s32 id)
{
    u8 slot;
    if (id != -1) {
        slot = (u8)id;
        if (slot < sizeof voice_slots_view / sizeof voice_slots_view[0] && id == voice_slots_view[slot].handle) {
            if (voice_slots_view[slot].hold != 0)
                return pp_sndFXCheck((u32)voice_slots_view[slot].fx_handle) != (u32)-1;
            return 1;
        }
    }
    return 0;
}
