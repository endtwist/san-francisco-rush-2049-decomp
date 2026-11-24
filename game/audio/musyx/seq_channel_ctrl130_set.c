/*
 * seq_channel_ctrl130_set — MusyX sequencer: sets controller 130 on a
 * channel of the current sequence instance (seq.current_index). The
 * first argument is the controller value and the second the channel.
 *
 * ROM: 0x800177EC (56 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_seq_channel_ctrl130_set(u8 channel, u8 value)
{
    pp_inpSetMidiCtrl(130, value, seq.current_index_byte, channel);
}
