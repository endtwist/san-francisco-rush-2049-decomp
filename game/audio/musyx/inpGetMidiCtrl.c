/*
 * inpGetMidiCtrl — MusyX input layer: reads a controller as a 14-bit value.
 *
 * Controllers live in 134-byte rows per channel: set `set` at 0x80050D00 +
 * set * 2144, or, for set 255, the per-voice FX table at 0x80055000.
 * Controllers below 64 and the pairs 128/129 and 132/133 combine an MSB and
 * LSB byte (MSB << 7 | LSB); 64 to 69 are switches reading 0 or 0x3FFF; 96
 * to 101 always read 0; the rest are the 7-bit value shifted left by 7.
 *
 * ROM: 0x80020A04 (932 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

u16 pp_inpGetMidiCtrl(u8 controller, u8 channel, u8 set);

/* the 134 controller bytes of a channel: set s channel c is channel s * 16 + c of the table, the default set (255) follows the 8 sets */
static u8 *mx_midi_ctrl(u8 channel, u8 set)
{
    s32 index = set != 255 ? set * 16 + channel : 128 + channel;
    MX_CHECK(index, midi_ctrl_channels);
    return midi_ctrl_channels[index].ctrl;
}

u16 pp_inpGetMidiCtrl(u8 controller, u8 channel, u8 set)
{
    const u8 *ctrl = mx_midi_ctrl(channel, set);
    const u8 *pair;
    MX_CHECK(controller, midi_ctrl_channels[0].ctrl);
    if (controller < 64) {
        pair = ctrl + (controller & 31);
        return (u16)((pair[0] << 7) | pair[32]);
    } else if (controller == 128 || controller == 129) {
        pair = ctrl + (controller & 254);
        return (u16)((pair[0] << 7) | pair[1]);
    } else if (controller == 132 || controller == 133) {
        pair = ctrl + (controller & 254);
        return (u16)((pair[0] << 7) | pair[1]);
    } else if (controller < 70) {
        return (u16)(ctrl[controller] < 64 ? 0 : 16383);
    } else if (controller >= 96 && controller <= 101) {
        return 0;
    }
    return (u16)(ctrl[controller] << 7);
}

PPRet pp_thunk_inpGetMidiCtrl(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_inpGetMidiCtrl((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_inpGetMidiCtrl = { "inpGetMidiCtrl", 0x80020A04u, "iii", 'i', 16, pp_thunk_inpGetMidiCtrl, 'g' };
