/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : func_80108AB0   ROM addr : 0x80108AB0   size: 760 bytes
 *   source   : the registered-heads seed (cloud/work/registered-heads/seeds/func_80108AB0/group.c)
 *              corrected by hand against the ROM disassembly: the seed passes
 *              func_800ED66C's float argument as an int (that callee takes f12), feeds
 *              render_helper the integer 0xBF800000 converted to float instead of -1.0f,
 *              and reads the per-player byte at +0xEF from a constant address (first
 *              player only) instead of the player record pointer.
 * Per-frame task handler (descriptor table entry at 0x8011525C, arg = the task record,
 * unused): unless game mode 0x8014A110 == 5, for each of the 0x80151AD0 players
 * (0x3B8-byte records from 0x80152818) decides whether the player is "wrong-way /
 * off-course" (f32 +0x364 outside [0x801248C4,0x801248C8] with flag 0x400000 set in
 * 0x801174B4, not finished (+0xEF != 1), 0x801613A0 != 0, mode != 1); flag byte
 * 0x8013F2F8[i], timer 0x801543B8[i] vs. the clock 0x8002EB90, and after 2 s draws
 * the warning (slot_state_setup 10/11 under the 0x801461D0 message-queue lock). */
#include "pp_rt.h"

s32 pp_func_80108AB0(s32 arg0)
{
    PP_FRAME(fp, 0xC8);
    (void)fp;
    (void)arg0;
    if (pp_ld_s32(0x8014A110u) == 5)
        return 1;
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    s32 n = pp_ld_s16(0x80151AD0u);
    pp_st_s32(0x80118E20u, 1);
    pp_st_s32(0x80118E24u, 1);
    u32 rec = 0x80152818u, tim = 0x801543B8u, flg = 0x8013F2F8u;
    for (s32 i = 0; i < n; i++, rec += 0x3B8u, tim += 4u, flg += 1u) {
        f32 f0 = pp_ld_f32(rec + 0x364);
        int quiet;
        if (pp_ld_f32(0x801248C4u) <= f0 && f0 <= pp_ld_f32(0x801248C8u))
            quiet = 1;
        else if ((s32)(pp_ld_u32(0x801174B4u) << 9) >= 0)
            quiet = 1;
        else if (pp_ld_s8(rec + 0xEF) == 1)
            quiet = 1;
        else if (pp_ld_s8(0x801613A0u) == 0)
            quiet = 1;
        else
            quiet = pp_ld_s32(0x8014A110u) == 1;
        if (quiet) {
            pp_st_s8(flg, 0);
            pp_st_f32(tim, pp_ld_f32(0x8002EB90u));
            continue;
        }
        f32 d = pp_ld_f32(0x8002EB90u) - pp_ld_f32(tim);
        pp_st_s8(flg, 1);
        if (d < 2.0f)
            continue;
        pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(n == 1 ? 10 : 11));
        pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(pp_ld_f32(0x8017A630u) * 255.0f));
        u32 v0 = (u32)(pp_ld_s16(0x80151AD0u) << 5) + (u32)(i * 8) + 0x80115F28u;
        s32 s0 = pp_ld_s32(v0 - 0x20), s1 = pp_ld_s32(v0 - 0x1C);
        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(0));
        pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)(s0 + 1)),
                  pp_ai((u32)(s32)(s16)(s1 + 1)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x68)));
        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(14));
        pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)s0),
                  pp_ai((u32)(s32)(s16)s1), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x68)));
        n = pp_ld_s16(0x80151AD0u);
    }
    pp_st_s32(0x80118E24u, 3);
    pp_st_s32(0x80118E20u, 0);
    pp_call_v(0x800ED66Cu, "f", "func_800ED66C", 1, pp_af(-1.0f));
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_func_80108AB0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_func_80108AB0((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80108AB0 = { "func_80108AB0", 0x80108AB0u, "i", 'i', 32, pp_thunk_func_80108AB0, 'o' };
