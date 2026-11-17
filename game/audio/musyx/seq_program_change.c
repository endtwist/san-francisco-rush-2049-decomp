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

void pp_seq_program_change(u32 context, u8 program, u8 channel);

void pp_seq_program_change(u32 context, u8 program, u8 channel)
{
    {
        if (channel != 9)
            {
                program = pp_ld_u8(context + 8 /*Context.primary_map*/ + program * 1u);
                if (program != 255)
                    {
                        pp_st_u32(context + 3968 /*Context.selected*/ + channel * 4u, ((u32)pp_ld_u16(pp_ld_u32(context + 4 /*Context.primary*/) + program * 8u + 0 /*ProgramEntry.high*/) << 16) | pp_ld_u8(pp_ld_u32(context + 4 /*Context.primary*/) + program * 8u + 3 /*ProgramEntry.low*/) | ((u32)pp_ld_u8(pp_ld_u32(context + 4 /*Context.primary*/) + program * 8u + 2 /*ProgramEntry.middle*/) << 8));
                    }
            }
        else
            {
                program = pp_ld_u8(context + 140 /*Context.secondary_map*/ + program * 1u);
                if (program != 255)
                    {
                        pp_st_u32(context + 3968 /*Context.selected*/ + channel * 4u, ((u32)pp_ld_u16(pp_ld_u32(context + 136 /*Context.secondary*/) + program * 8u + 0 /*ProgramEntry.high*/) << 16) | pp_ld_u8(pp_ld_u32(context + 136 /*Context.secondary*/) + program * 8u + 3 /*ProgramEntry.low*/) | ((u32)pp_ld_u8(pp_ld_u32(context + 136 /*Context.secondary*/) + program * 8u + 2 /*ProgramEntry.middle*/) << 8));
                    }
            }
    }
}

PPRet pp_thunk_seq_program_change(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_seq_program_change(a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_seq_program_change = { "seq_program_change", 0x80017720u, "iii", 'v', 32, pp_thunk_seq_program_change, 'g' };
