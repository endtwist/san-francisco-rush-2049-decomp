/* gamecore/wave2/musyx/overrides/sound_loop_set.c — HAND decompilation (wave 2, batch musyx).
 *   function : sound_loop_set   ROM addr 0x800B574C   size 332
 *   why      : the decomp draft does not parse as a port; the attempt that ports is an empty
 *              stub. The ROM body (no parameters; -O3 IPA group: clobbers s0/s1/s2/s4) takes
 *              the queue at 0x801461D0, runs slot_state_setup with the IPA register param
 *              s2 = 13, formats/looks up an object name and (re)starts a crowd/ambient sound
 *              whose handle lives at 0x8011AD68. Written against the disassembly.
 *   callees  : osRecvMesg 0x80007270, slot_state_setup 0x800B4200 (IPA: s2, ipa_maps.txt),
 *              0x800075E0, fcvt_wrapper 0x800B4360, object_manager_update 0x800B3FA4,
 *              object_bytes_sum_global 0x800B3F50 (s16), crowd_cheer_play 0x800B39BC (5 args),
 *              ambient_sound_set 0x800B3B4C (8 args).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_sound_loop_set(void)
{
    PP_FRAME(fp, 0x90);
    const u32 q = 0x801461D0u, hslot = 0x8011AD68u, cfg = 0x8017A4E4u;
    s32 s0, v1;
    u32 v0;
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(q), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(13));
    pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(q), pp_ai(0), pp_ai(0));
    if (pp_ld_s8(0x8011AD6Cu) != 0) {
        u32 buf = fp + 0x44;
        pp_call_i(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(buf), pp_ai(0x80122614u),
                  pp_ai(pp_ld_u32(0x8015698Cu) + 1), pp_ai(pp_ld_u32(pp_ld_u32(cfg) + 0x3A4)));
        s0 = (s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(buf), pp_ai((u32)-1));
    } else {
        s0 = (s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2,
                            pp_ai(pp_ld_u32(pp_ld_u32(cfg) + 0xD4)), pp_ai((u32)-1));
    }
    v0 = pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
    v1 = s0 / 2;                                        /* sra with round-toward-zero fixup */
    if (pp_ld_u32(hslot) != 0) {
        pp_call_i(0x800B39BCu, "iiiii", "crowd_cheer_play", 5, pp_ai(pp_ld_u32(hslot)),
                  pp_ai((u32)(0x98 - v1)), pp_ai(6), pp_ai((u32)(v1 + 0xA8)), pp_ai(v0 + 0xE));
    } else {
        u32 h = pp_call_i(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, pp_ai((u32)(0x98 - v1)),
                          pp_ai(6), pp_ai((u32)(v1 + 0xA8)), pp_ai(v0 + 0xE), pp_ai(0xB0),
                          pp_ai(0), pp_ai(0), pp_ai(0));
        pp_st_u32(hslot, h);
    }
}

PPRet pp_thunk_sound_loop_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_loop_set();
    return r;
}
const PPPortInfo pp_info_sound_loop_set = { "sound_loop_set", 0x800B574Cu, "", 'v', 32, pp_thunk_sound_loop_set, 'o' };
