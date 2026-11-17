/*
 * seq_channel_volume_set — MusyX sequencer: sets controller 7 (volume) on a
 * channel of the current sequence instance (index byte 0x8004BE7B). The
 * first argument is the volume and the second the channel.
 *
 * ROM: 0x80017824 (56 bytes)
 */
#include "pp_rt.h"

void pp_seq_channel_volume_set(u8 channel, u8 value);

void pp_seq_channel_volume_set(u8 channel, u8 value)
{
    {
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(7), pp_ai(value), pp_ai(pp_ld_u8(0x8004BE7Bu)), pp_ai(channel));
    }
}

PPRet pp_thunk_seq_channel_volume_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_channel_volume_set((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_seq_channel_volume_set = { "seq_channel_volume_set", 0x80017824u, "ii", 'v', 32, pp_thunk_seq_channel_volume_set, 'g' };
