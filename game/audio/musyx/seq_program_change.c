/*
 * seq_program_change — MusyX sequencer: selects an instrument program on a
 * channel.
 *
 * Maps `program` through the instance's program map, from bank A for every
 * channel except 9 and from bank B for channel 9 (drums), and stores the
 * 32-bit program id built from the bank entry in the channel's slot (context
 * offset 3968). Does nothing if the program is not in the map (0xFF).
 *
 * ROM: 0x80017720 (204 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"

void pp_seq_program_change(SequenceContext *context, u8 program, u8 channel);

/* The 32-bit word a program entry selects: high halfword, middle byte, low byte of the 8-byte entry (big-endian song data) */
static u32 program_word(const u8 *bank, u8 program)
{
    const u8 *entry = bank + program * 8u;
    return ((u32)mxr_be16(entry) << 16) | entry[3] | ((u32)entry[2] << 8);
}

/* Selects the program for a channel: channels other than 9 use the primary bank and map, channel 9 (percussion) the secondary ones. */
void pp_seq_program_change(SequenceContext *context, u8 program, u8 channel)
{
    if (channel != 9) {
        program = context->map_a[program];
        if (program != 255)
            NAT_AT(context->programs, channel) = program_word((const u8 *)context->bank_a, program);
    } else {
        program = context->map_b[program];
        if (program != 255)
            NAT_AT(context->programs, channel) = program_word((const u8 *)context->bank_b, program);
    }
}

PPRet pp_thunk_seq_program_change(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        SequenceContext *context = (SequenceContext *)nat_map_host(a[0].v.i);
        mxr_fix(&context->bank_a);
        mxr_fix(&context->bank_b);
        pp_seq_program_change(context, (u8)a[1].v.i, (u8)a[2].v.i);
    }
    return r;
}
const PPPortInfo pp_info_seq_program_change = { "seq_program_change", 0x80017720u, "iii", 'v', 32, pp_thunk_seq_program_change, 'g' };
