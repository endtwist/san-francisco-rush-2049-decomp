/*
 * hw_subframe_build — MusyX hardware layer: builds one 192-frame subframe of
 * audio commands.
 *
 * Every active voice gets a command record (hw_voice_build_sfd); voices
 * flagged as changed since the last subframe are collected into a bit mask
 * by their bit index. The current command block (header plus up to 32
 * 80-byte commands) is then closed: the output buffer address goes into its
 * last command, and the work area, change mask and delay buffer pointer are
 * stored in its header. With a delay active the block also records the delay
 * position in subframes, which advances by 192 frames and wraps at the delay
 * length. Finally the block counter moves on and, if more blocks fit in the
 * frame, the allocation cursors move to the start of the next block, whose
 * command count is cleared.
 *
 * ROM: 0x800139D4 (688 bytes)
 */
#include "pp_rt.h"

void pp_hw_subframe_build(u32 output, u16 samples);

void pp_hw_subframe_build(u32 output, u16 samples)
{
    {
        u16 i;
        u8 active;
        u32 changed;
        active = 0;
        changed = 0;
        for (i = 0; i < pp_ld_u16(0x8003829Cu); i++)
            {
                if (pp_ld_u8(pp_ld_u32(0x80038294u) + i * 104u + 97 /*AudioState.changed*/) != 0)
                    {
                        pp_st_u8(pp_ld_u32(0x80038294u) + i * 104u + 97 /*AudioState.changed*/, 0);
                        changed = changed | (1u << (pp_ld_u8(pp_ld_u32(0x80038294u) + i * 104u + 96 /*AudioState.bit_index*/) & 31));
                    }
                if (pp_ld_u8(pp_ld_u32(0x80038294u) + i * 104u + 0 /*AudioState.active*/) != 0)
                    {
                        pp_call_v(0x80012D18u, "iii", "hw_voice_build_sfd", 3, pp_ai(pp_ld_u32(0x80038294u) + i * 104u), pp_ai(samples), pp_ai(active));
                        active++;
                    }
            }
        if (pp_ld_u16(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 0 /*AudioBlock.count*/) == 0)
            {
                pp_st_u16(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 16 /*AudioBlock.commands*/ + 0 * 80u + 44 /*AudioCommand.status*/, 0);
                pp_st_u32(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 16 /*AudioBlock.commands*/ + 0 * 80u + 68 /*AudioCommand.output*/, output);
            }
        else
            {
                pp_st_u32(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 16 /*AudioBlock.commands*/ + (u32)(pp_ld_u16(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 0 /*AudioBlock.count*/) - 1) * 80u + 68 /*AudioCommand.output*/, output);
            }
        pp_st_u32(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 8 /*AudioBlock.work*/, pp_ld_u32(0x800382E4u));
        pp_st_u32(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 4 /*AudioBlock.changed*/, changed);
        pp_st_u32(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 12 /*AudioBlock.loop*/, pp_ld_u32(0x800382E8u));
        if (pp_ld_u32(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 12 /*AudioBlock.loop*/) != 0)
            {
                pp_st_u16(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 2 /*AudioBlock.sample*/, (u16)pp_div_s32(pp_ld_s32(0x800382ECu), 192));
                pp_st_s32(0x800382ECu, pp_ld_s32(0x800382ECu) + 192);
                if (pp_ld_s32(0x800382ECu) == pp_ld_s32(pp_ld_u32(0x800382E8u) + 4 /*AudioLoop.length*/))
                    {
                        pp_st_s32(0x800382ECu, 0);
                    }
            }
        ({ u32 _t2 = pp_ld_u32(0x800382D4u); u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
        if (pp_ld_u16(pp_ld_u32(0x800382D4u)) < pp_ld_u16(0x800382CEu))
            {
                pp_st_u32(0x80038034u, (pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 16 /*AudioBlock.commands*/ + 0 * 80u) & ~15u);
                pp_st_u32(0x80038030u, pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 16 /*AudioBlock.commands*/ + 0 * 80u);
                pp_st_u16(pp_ld_u32(0x800382D0u) + pp_ld_u16(pp_ld_u32(0x800382D4u)) * 2576u + 0 /*AudioBlock.count*/, 0);
            }
    }
}

PPRet pp_thunk_hw_subframe_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_subframe_build(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_subframe_build = { "hw_subframe_build", 0x800139D4u, "ii", 'v', 32, pp_thunk_hw_subframe_build, 'g' };
