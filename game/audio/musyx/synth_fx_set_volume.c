/*
 * synth_fx_set_volume — MusyX: sets controller 7 (volume) to `value` on
 * every voice of a public sound id's chain. Returns 0 if any voice was
 * found, otherwise -1.
 *
 * ROM: 0x8001B7C0 (260 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
s32 pp_vidGetInternalId(u32 key);
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

s32 pp_synth_fx_set_volume(u32 identifier, u8 value);

s32 pp_synth_fx_set_volume(u32 identifier, u8 value)
{
    VoiceState *voice;
    s32 result = -1;
    identifier = (u32)pp_vidGetInternalId(identifier);
    while (identifier != 4294967295u) {
        voice = &NAT_AT(synth_voice_table, identifier & 255);
        if (voice->identifier != identifier) {
            return result;
        }
        result = 0;
        if (voice->flags & 2) {
            pp_inpSetMidiCtrl(7, (u8)(identifier & 255), voice->channel55, value);
        } else {
            pp_inpSetMidiCtrl(7, (u8)(identifier & 255), voice->set, value);
        }
        identifier = voice->next_identifier;
    }
    return result;
}

PPRet pp_thunk_synth_fx_set_volume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_synth_fx_set_volume(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_fx_set_volume = { "synth_fx_set_volume", 0x8001B7C0u, "ii", 'i', 32, pp_thunk_synth_fx_set_volume, 'g' };
