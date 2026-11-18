/*
 * gate_table_load — copies the checkpoint header, resets section state.
 *
 * Copies 812 bytes from *0x80153F20 to cp_hdr (0x80151CE8). The three selected
 * section fields (+2, +4, +6) start at -1 and the limit (+0) is set to 90. Over
 * the sections (80-byte records from +12, count at +8) the first one with flag
 * bit 4 becomes selected_a (+2), bit 1 selected_b (+4) and bit 2 selected_c
 * (+6). Every section's 20 s16 cells (+34) are cleared and both of its timers
 * (+30, +32) are set to 45. A selection still negative afterwards becomes 0.
 *
 * ROM: 0x800BADE0 (388 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_gate_table_load(void);

void pp_gate_table_load(void)
{
    {
        s16 i;
        s16 j;
        rom_memcpy(0x80151CE8u, pp_ld_u32(0x80153F20u), 812);
        ST(cp_hdr.arming_checkpoint, -1);
        ST(cp_hdr.loop_checkpoint, LD(cp_hdr.arming_checkpoint));
        ST(cp_hdr.finish_checkpoint, LD(cp_hdr.loop_checkpoint));
        pp_st_s16(0x80151CE8u + 0 /*Track812.limit*/, 90);
        for (i = 0; i < LD(cp_hdr.count); i++)
            {
                for (j = 0; j < 3; j++)
                    {
                    }
                if (LD(cp_hdr.finish_checkpoint) < 0 && (pp_ld_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 28 /*Track80.flags*/) & 1))
                    ST(cp_hdr.finish_checkpoint, i);
                if (LD(cp_hdr.loop_checkpoint) < 0 && (pp_ld_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 28 /*Track80.flags*/) & 4))
                    ST(cp_hdr.loop_checkpoint, i);
                if (LD(cp_hdr.arming_checkpoint) < 0 && (pp_ld_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 28 /*Track80.flags*/) & 2))
                    ST(cp_hdr.arming_checkpoint, i);
                for (j = 0; j < 20; j++)
                    pp_st_s16(0x80151CE8u + 12 /*Track812.tracks*/ + (u32)i * 80u + 34 /*Track80.cells*/ + (u32)j * 2u, 0);
                ST(checkpoints, i, timer_b, 45);
                ST(checkpoints, i, timer_a, LD(checkpoints, i, timer_b));
            }
        if (LD(cp_hdr.finish_checkpoint) < 0)
            ST(cp_hdr.finish_checkpoint, 0);
        if (LD(cp_hdr.loop_checkpoint) < 0)
            ST(cp_hdr.loop_checkpoint, 0);
        if (LD(cp_hdr.arming_checkpoint) < 0)
            ST(cp_hdr.arming_checkpoint, 0);
    }
}

PPRet pp_thunk_gate_table_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gate_table_load();
    return r;
}
const PPPortInfo pp_info_gate_table_load = { "gate_table_load", 0x800BADE0u, "", 'v', 32, pp_thunk_gate_table_load, 'g' };
