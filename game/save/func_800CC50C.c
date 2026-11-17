/* OVERRIDE — wave2/loop (cleanup lane C1, docs/122).
 *   function : func_800CC50C   ROM addr 0x800CC50C   size 760 bytes
 *   source   : the generated port (gen/func_800CC50C.c: SFRush2049-decomp draft_c candidate
 *              codex_func_800C7200_2/group.c, sliced, port.py 1.1), unchanged except:
 *   fix      : the two block frees 0x80095FD8 (audio_reverb_update, ROM 0x800CC62C / 0x800CC758)
 *              take the block in $a1 and a flag in $a2 (its IPA map `80095FD8 a1,a2`; the ROM
 *              leaves $a0 as osRecvMesg returned it and the routine overwrites it at once). The
 *              draft passed three arguments (0, block, 0), so the C call freed address 0 with the
 *              block as the flag: in the oracle the ROM callee faults (bad address 0x1C at
 *              0x80095F00), in production pp_audio_reverb_update(0, block). Now (block, 0), as
 *              every other caller. Shown by test/cases_gate_harvest_c1a.txt (FAIL before, PASS after).
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

u32 pp_func_800CC50C(u32 arg0, u32 arg1);

/* func_800CC50C @ 0x800CC50C: mechanically ported by port.py */
u32 pp_func_800CC50C(u32 arg0, u32 arg1)
{
    {
        u32 sp60;
        s32 sp5C;
        u32 sp58;
        u32 sp54;
        s32 sp50;
        s32 sp44;
        u32 temp_a0;
        u32 temp_a3;
        u32 temp_v0_3;
        u32 temp_s2;
        u32 temp_s2_2;
        u32 temp_s2_3;
        u32 temp_v0_2;
        u32 temp_v1;
        s32 temp_a1;
        s32 temp_a2;
        s32 temp_a2_2;
        s32 temp_f10;
        u32 temp_v0;
        u32 temp_s2_4;
        temp_s2 = pp_ld_u32(arg0 + 76 * 1u);
        temp_f10 = pp_f2i_s32((f32)(pp_ld_f32(0x80111754u + (u32)(pp_ld_s8(0x8014978Cu) * 4) * 1u) + 1.0e1) * pp_ld_f32(0x8002AFB4u));
        sp58 = temp_s2;
        temp_a2 = pp_ld_s32(arg0 + 84 * 1u);
        sp5C = temp_f10;
        pp_call_v(0x800A47C0u, "iii", "func_800A47C0", 3, pp_ai(temp_s2 + (u32)temp_a2 * 1u), pp_ai(temp_s2 + (u32)temp_f10 * 1u), pp_ai((u32)temp_a2));
        temp_a2_2 = pp_ld_s32(arg0 + 84 * 1u);
        temp_s2_2 = pp_ld_u32(arg0 + 76 * 1u);
        pp_call_v(0x800A47C0u, "iii", "func_800A47C0", 3, pp_ai(temp_s2_2 + (u32)(temp_a2_2 * 2) * 1u), pp_ai(temp_s2_2 + (u32)(temp_f10 * 2) * 1u), pp_ai((u32)temp_a2_2));
        temp_a1 = pp_ld_s32(arg0 + 84 * 1u) * 3;
        sp44 = (s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai(sp58), pp_ai((u32)temp_a1));
        pp_st_s16(arg0 + 36 * 1u, 0);
        temp_v0_2 = (u32)(s32)pp_call_i(0x800CC3C0u, "ii", "sound_play_menu", 2, pp_ai(0), pp_ai((u32)temp_a1));
        sp54 = temp_v0_2;
        sp50 = (s32)pp_call_i(0x800AAE68u, "iiiiiii", "car_angular_velocity_clamp", 7, pp_ai(sp58), pp_ai((u32)temp_a1), pp_ai(temp_v0_2), pp_ai((u32)temp_a1), pp_ai(9), pp_ai(10), pp_ai(4));
        temp_s2_3 = pp_ld_u32(arg0 + 76 * 1u);
        (s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai(temp_s2_3), pp_ai(0));   /* ROM 0x800CC62C: a1 = block, a2 = 0 (C1 fix) */
        (s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
        pp_st_u32(arg0 + 76 * 1u, 0);
        temp_v0 = pp_call_i(0x800C7200u, "", "func_800C7200", 0);
        sp60 = temp_v0;
        temp_s2_4 = pp_ld_u32(temp_v0);
        (s32)pp_call_i(0x80002790u, "iii", "func_80002790", 3, pp_ai(temp_s2_4), pp_ai(0), pp_ai(44));
        temp_v0_3 = (u32)(s32)pp_call_i(0x800974ECu, "ii", "audio_task_complete", 2, pp_ai(0), pp_ai((u32)(sp50 + 88)));
        pp_st_u32(temp_s2_4 + 40 * 1u, temp_v0_3);
        (s32)pp_call_i(0x80007C68u, "iii", "func_80007c68", 3, pp_ai(pp_ld_u32(temp_v0_3)), pp_ai(arg0), pp_ai(88));
        pp_st_s8(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 4 * 1u, 17);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 76 * 1u, 0);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 80 * 1u, 0);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 84 * 1u, 0);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 60 * 1u, sp50);
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 64 * 1u, temp_a1);
        temp_v1 = pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u));
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)), (s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai(temp_v1 + 1 * 4u), pp_ai((u32)((s32)temp_v1 * 0 + 64))));
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 68 * 1u, (s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai(sp54), pp_ai((u32)sp50)));
        pp_st_s32(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 72 * 1u, sp44);
        (s32)pp_call_i(0x80007C68u, "iii", "func_80007c68", 3, pp_ai(pp_ld_u32(pp_ld_u32(temp_s2_4 + 40 * 1u)) + 22 * 4u), pp_ai(sp54), pp_ai((u32)sp50));
        (s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai(sp54), pp_ai(0));   /* ROM 0x800CC758 (C1 fix) */
        (s32)pp_call_i(0x800075E0u, "iii", "func_800075e0", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
        temp_a3 = pp_ld_u32(temp_s2_4 + 40 * 1u);
        pp_st_s8(temp_s2_4 + 8 * 1u, pp_ld_s8(pp_ld_u32(temp_a3) + 6 * 1u));
        pp_st_u8(temp_s2_4 + 9 * 1u, pp_ld_u8(pp_ld_u32(temp_a3) + 7 * 1u));
        (s32)pp_call_i(0x80007C68u, "iiii", "func_80007c68", 4, pp_ai(temp_s2_4 + 10 * 1u), pp_ai(pp_ld_u32(temp_a3) + 22 * 1u), pp_ai(13), pp_ai(temp_a3));
        temp_a0 = pp_ld_u32(temp_s2_4 + 40 * 1u);
        pp_st_s32(temp_s2_4 + 24 * 1u, pp_ld_s32(pp_ld_u32(temp_a0) + 40 * 1u));
        pp_st_s32(temp_s2_4 + 28 * 1u, pp_ld_s32(pp_ld_u32(temp_a0) + 44 * 1u));
        pp_st_f32(temp_s2_4 + 32 * 1u, pp_ld_f32(pp_ld_u32(temp_a0) + 56 * 1u));
        pp_st_s8(arg1, (s8)(((s32)pp_call_i(0x8009731Cu, "i", "audio_buffer_sync", 1, pp_ai(temp_a0)) + 255) >> 8));
        return temp_v0;
    }
}

PPRet pp_thunk_func_800CC50C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_func_800CC50C(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CC50C = { "func_800CC50C", 0x800CC50Cu, "ii", 'i', 32, pp_thunk_func_800CC50C, 'g' };
