/*
 * seq_channel_ctrl130_set — MusyX sequencer: sets controller 130 on a
 * channel of the current sequence instance (index byte 0x8004BE7B). The
 * first argument is the controller value and the second the channel.
 *
 * ROM: 0x800177EC (56 bytes)
 */
#include "pp_rt.h"

void pp_seq_channel_ctrl130_set(u8 channel, u8 value);

void pp_seq_channel_ctrl130_set(u8 channel, u8 value)
{
    {
        pp_call_v(0x80020610u, "iiii", "inpSetMidiCtrl", 4, pp_ai(130), pp_ai(value), pp_ai(pp_ld_u8(0x8004BE7Bu)), pp_ai(channel));
    }
}

PPRet pp_thunk_seq_channel_ctrl130_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_channel_ctrl130_set((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_seq_channel_ctrl130_set = { "seq_channel_ctrl130_set", 0x800177ECu, "ii", 'v', 32, pp_thunk_seq_channel_ctrl130_set, 'g' };
