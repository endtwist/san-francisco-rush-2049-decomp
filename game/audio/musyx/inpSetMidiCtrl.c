/*
 * inpSetMidiCtrl — MusyX input layer: stores a 7-bit controller value (value
 * & 127) for (controller, channel, set); set 255 selects the per-voice FX
 * table at 0x80055000, anything else the table at 0x80050D00.
 *
 * ROM: 0x80020610 (156 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

/* the 134 controller bytes of a channel: set s channel c is channel s * 16 + c of the table, the default set (255) follows the 8 sets */
static u8 *mx_midi_ctrl(u8 channel, u8 set)
{
    s32 index = set != 255 ? set * 16 + channel : 128 + channel;
    MX_CHECK(index, midi_ctrl_channels);
    return midi_ctrl_channels[index].ctrl;
}

void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value)
{
    MX_CHECK(controller, midi_ctrl_channels[0].ctrl);
    mx_midi_ctrl(channel, set)[controller] = (u8)(value & 127);
}

PPRet pp_thunk_inpSetMidiCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_inpSetMidiCtrl((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_inpSetMidiCtrl = { "inpSetMidiCtrl", 0x80020610u, "iiii", 'v', 32, pp_thunk_inpSetMidiCtrl, 'g' };
