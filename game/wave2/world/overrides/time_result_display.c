/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : time_result_display   ROM addr : 0x800DA174   size: 332 bytes
 *   source   : hand-decompiled from the ROM disassembly; the one transformable
 *              candidate (work/game/ai/time_result_display/base.c) has the wrong body
 *              (109 B diff), the src/ drafts need unresolved font_* symbols/strings.
 * IPA: slot_state_setup's argument travels in s2 (callee map 800B4200 s2). */
#include "pp_rt.h"

void pp_time_result_display(void)
{
    PP_FRAME(fp, 0x48);                   /* char buf[] at ROM sp+0x44 */
    u32 buf = fp, w, v;
    pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_v(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(13));
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    if (pp_ld_s8(0x80116DA8u) != 0) {
        pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(buf), pp_ai(0x80121004u),
                  pp_ai(pp_ld_u32(0x8015698Cu) + 1), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x3A4)));
        w = pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai(buf), pp_ai((u32)-1));
    } else {
        w = pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2,
                      pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0xC8)), pp_ai((u32)-1));
    }
    s32 half = (s32)w / 2;
    if (pp_ld_u32(0x80116DA4u) != 0) {
        v = pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
        pp_call_v(0x800B39BCu, "iiiii", "crowd_cheer_play", 5, pp_ai(pp_ld_u32(0x80116DA4u)),
                  pp_ai((u32)(0x98 - half)), pp_ai(6), pp_ai((u32)(half + 0xA8)), pp_ai(v + 14));
    } else {
        v = pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
        v = pp_call_i(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, pp_ai((u32)(0x98 - half)), pp_ai(6),
                      pp_ai((u32)(half + 0xA8)), pp_ai(v + 14), pp_ai(0xB0), pp_ai(0), pp_ai(0), pp_ai(0));
        pp_st_u32(0x80116DA4u, v);
    }
}

PPRet pp_thunk_time_result_display(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_time_result_display();
    return r;
}
const PPPortInfo pp_info_time_result_display = { "time_result_display", 0x800DA174u, "", 'v', 32, pp_thunk_time_result_display, 'o' };
