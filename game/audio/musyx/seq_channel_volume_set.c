/*
 * seq_channel_volume_set — MusyX sequencer: sets controller 7 (volume) on a
 * channel of the current sequence instance (index byte 0x8004BE7B). The
 * first argument is the volume and the second the channel.
 *
 * ROM: 0x80017824 (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

void pp_seq_channel_volume_set(u8 channel, u8 value);

void pp_seq_channel_volume_set(u8 channel, u8 value)
{
    pp_inpSetMidiCtrl(7, value, seq.current_index_byte, channel);
}

PPRet pp_thunk_seq_channel_volume_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_channel_volume_set((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_seq_channel_volume_set = { "seq_channel_volume_set", 0x80017824u, "ii", 'v', 32, pp_thunk_seq_channel_volume_set, 'g' };
