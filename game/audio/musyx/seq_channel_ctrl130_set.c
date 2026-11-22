/*
 * seq_channel_ctrl130_set — MusyX sequencer: sets controller 130 on a
 * channel of the current sequence instance (index byte 0x8004BE7B). The
 * first argument is the controller value and the second the channel.
 *
 * ROM: 0x800177EC (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_inpSetMidiCtrl(u8 controller, u8 channel, u8 set, u8 value);

void pp_seq_channel_ctrl130_set(u8 channel, u8 value);

void pp_seq_channel_ctrl130_set(u8 channel, u8 value)
{
    pp_inpSetMidiCtrl(130, value, seq.current_index_byte, channel);
}

PPRet pp_thunk_seq_channel_ctrl130_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_channel_ctrl130_set((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_seq_channel_ctrl130_set = { "seq_channel_ctrl130_set", 0x800177ECu, "ii", 'v', 32, pp_thunk_seq_channel_ctrl130_set, 'g' };
