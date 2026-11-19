/*
 * inpFXCopyCtrl — MusyX input layer: copies one controller between two
 * voices.
 *
 * Copies controller `controller` in the per-voice FX controller table
 * (134-byte rows at 0x80055000, selected by the low byte of each voice's
 * identifier at offset 96) from `source` to `destination`. A 14-bit
 * controller (below 64, or 128/129, 132/133) copies both bytes of its pair;
 * any other copies one byte.
 *
 * ROM: 0x80020DA8 (420 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"
#include "native/nat_idx.h"

void pp_inpFXCopyCtrl(u8 controller, VoiceState *destination, VoiceState *source);

/* inpFXCopyCtrl @ 0x80020DA8: copies one MIDI controller of the default set (set 255: channels 128 + voice index of midi_ctrl_channels) from the channel of
 * `source` to the channel of `destination`; the controller's pair (+32, or the next byte) goes with it */
void pp_inpFXCopyCtrl(u8 controller, VoiceState *destination, VoiceState *source)
{
    u32 dst = destination->identifier & 255;
    u32 src = source->identifier & 255;
    u8 *d = midi_ctrl_channels[128 + NAT_IDX(dst, 32)].ctrl;
    const u8 *s = midi_ctrl_channels[128 + NAT_IDX(src, 32)].ctrl;
    u32 index;
    if (controller < 64) {
        index = (u32)(controller & 31);
        d[index] = s[index];
        d[index + 32] = s[index + 32];
    } else if (controller == 128 || controller == 129 || controller == 132 || controller == 133) {
        index = (u32)(controller & 254);
        d[index] = s[index];
        d[index + 1] = s[index + 1];
    } else {
        d[NAT_IDX(controller, 134)] = s[controller];
    }
}

PPRet pp_thunk_inpFXCopyCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_inpFXCopyCtrl((u8)a[0].v.i, (VoiceState *)nat_ptr(a[1].v.i), (VoiceState *)nat_ptr(a[2].v.i));
    return r;
}
const PPPortInfo pp_info_inpFXCopyCtrl = { "inpFXCopyCtrl", 0x80020DA8u, "iii", 'v', 32, pp_thunk_inpFXCopyCtrl, 'g' };
