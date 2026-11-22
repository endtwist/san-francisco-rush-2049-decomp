/*
 * inpResetMidiCtrl — MusyX input layer: resets a channel's controllers.
 *
 * Zeroes the channel's 134 controller bytes (in set `set`, or the per-voice
 * FX table for set 255), then sets the defaults: volume (7) 127, pan (10)
 * 64, pitch wheel (128) 64, doppler (132) 64 and the rest of the used
 * controllers 0. The last note is set to 255 and the portamento flag
 * cleared.
 *
 * ROM: 0x80020820 (484 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);
void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);
void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value);

void pp_inpResetMidiCtrl(u8 channel, u8 set);

/* the 134 controller bytes of a channel: set s channel c is channel s * 16 + c of the table, the default set (255) follows the 8 sets */
static u8 *mx_midi_ctrl(u8 channel, u8 set)
{
    s32 index = set != 255 ? set * 16 + channel : 128 + channel;
    MX_CHECK(index, midi_ctrl_channels);
    return midi_ctrl_channels[index].ctrl;
}

void pp_inpResetMidiCtrl(u8 channel, u8 set)
{
    u8 *ctrl = mx_midi_ctrl(channel, set);
    u32 i;
    for (i = 0; i < 134; i++) {
        ctrl[i] = 0;
    }
    pp_inpSetMidiCtrl(7, channel, set, 127);
    pp_inpSetMidiCtrl(10, channel, set, 64);
    pp_inpSetMidiCtrl(128, channel, set, 64);
    pp_inpSetMidiCtrl(129, channel, set, 0);
    pp_inpSetMidiCtrl(64, channel, set, 0);
    pp_inpSetMidiCtrl(65, channel, set, 0);
    pp_inpSetMidiCtrl(91, channel, set, 0);
    pp_inpSetMidiCtrl(131, channel, set, 0);
    pp_inpSetMidiCtrl(132, channel, set, 64);
    pp_inpSetMidiCtrl(133, channel, set, 0);
    pp_inpSetMidiLastNote(channel, set, 255);
    pp_synth_porta_flag_set(channel, set, 0);
}

PPRet pp_thunk_inpResetMidiCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpResetMidiCtrl((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_inpResetMidiCtrl = { "inpResetMidiCtrl", 0x80020820u, "ii", 'v', 32, pp_thunk_inpResetMidiCtrl, 'g' };
