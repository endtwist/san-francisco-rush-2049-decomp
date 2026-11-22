/*
 * synth_fx_set_doppler — MusyX: sets the doppler value of a sound.
 *
 * Walks the voice chain of the public id and writes `value` as the 14-bit
 * controller pair 132/133 on each voice's controller row. Returns 0 if any
 * voice was found, otherwise -1.
 *
 * ROM: 0x8001B4A4 (336 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
s32 pp_vidGetInternalId(u32 key);
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

s32 pp_synth_fx_set_doppler(u32 identifier, u16 value);

s32 pp_synth_fx_set_doppler(u32 identifier, u16 value)
{
    VoiceState *voice;
    s32 result = -1;
    u8 slot;
    identifier = pp_vidGetInternalId(identifier);
    while (identifier != 4294967295u) {
        voice = &NAT_AT(synth_voice_table, identifier & 255);
        if (voice->identifier != identifier) {
            return result;
        }
        result = 0;
        slot = (u8)(identifier & 255);
        if (voice->flags & 2) {
            pp_inpSetMidiCtrl(132, slot, voice->channel55, (u8)(value >> 7));
            pp_inpSetMidiCtrl(133, slot, voice->channel55, (u8)(value & 127));
        } else {
            pp_inpSetMidiCtrl(132, slot, voice->set, (u8)(value >> 7));
            pp_inpSetMidiCtrl(133, slot, voice->set, (u8)(value & 127));
        }
        identifier = voice->next_identifier;
    }
    return result;
}

PPRet pp_thunk_synth_fx_set_doppler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_synth_fx_set_doppler(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_fx_set_doppler = { "synth_fx_set_doppler", 0x8001B4A4u, "ii", 'i', 32, pp_thunk_synth_fx_set_doppler, 'g' };
