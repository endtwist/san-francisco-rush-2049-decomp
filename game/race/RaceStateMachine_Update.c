/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : RaceStateMachine_Update   ROM addr 0x800DB81C   size 2148 bytes
 *   source   : written by hand from the ROM disassembly (tools/port2/loop/mdis2.py
 *              RaceStateMachine_Update); the only candidate (work/game/ai/.../base.c)
 *              was an empty stub.
 *   what     : front-end/attract state machine on gstate 0x801170FC (9 states, jump
 *              table 0x80124284): state 0 picks the first player slot with a press
 *              (0x8014A118 + i*0x4C flags bit0, or 0x80156CF0[i*16]==0) and starts the
 *              menu; state 1 drives the main menu (menu row 0x80149D98, 8 rows, jump
 *              table 0x801242AC; flags 0x400/0x800 = up/down, 5 = select, 2 = back);
 *              states 2-5 run their screen updates; 6-8 handle back/select. Tail: the
 *              controller-present latch 0x80117350 and the 0x80157244 abort request.
 *   args     : audio_distance_atten / audio_doppler / resource_type_select take the
 *              pad-flag word in $a0 (left there by this function's own load).
 *   IPA      : speed_set (0x800C9210) takes f20,f22,s1,s2; music_start_selected takes $t0
 *              (both via the oracle's ipa_maps.txt).
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
#include "pp_rt.h"

#define GSTATE 0x801170FCu
#define MENUROW 0x80149D98u
static void B4FB0(s32 m) { pp_call_v(0x800B4FB0u, "i", "pause_panel_setup", 1, pp_ai((u32)m)); }
static void call0(u32 a, const char *l) { pp_call_v(a, "", l, 0); }
static void w2_msg(s32 code)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
    u32 v = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
    pp_st_u8(v + 2, (u8)code);
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(v), pp_ai(0));
}
static void w2_reset_seq(void) { B4FB0(0); call0(0x800013DCu, "func_800013DC"); w2_msg(7); }
static u32 w2_flags(void) { return pp_ld_u32(0x8014A11Cu + (u32)(pp_ld_s32(0x8015698Cu) * 0x4C)); }
static void w2_D6160(s32 m) { pp_call_v(0x800D6160u, "i", "music_start_selected", 1, pp_ai((u32)m)); }

void pp_RaceStateMachine_Update(void);

/* RaceStateMachine_Update @ 0x800DB81C: hand decompiled (wave2/loop) */
void pp_RaceStateMachine_Update(void)
{
    PP_FRAME(_fp, 0x110);
    (void)_fp;
    if (pp_ld_u32(GSTATE) != 0)
        pp_call_v(0x800C813Cu, "ii", "pak_note_scan", 2, pp_ai(0), pp_ai(0));
    switch (pp_ld_u32(GSTATE)) {
    case 0: {
        s32 n = pp_ld_s16(0x80151AD0u), i;
        if (n <= 0) return;
        for (i = 0; i < n; i++) {
            int hit = (pp_ld_u32(0x8014A118u + (u32)(i * 0x4C) + 4) & 1) != 0;
            if (!hit) hit = pp_ld_s8(0x80156CF0u + (u32)(i * 16)) == 0;
            if (hit) break;
        }
        if (i >= n) return;
        pp_st_u32(0x8015698Cu, (u32)i);
        pp_st_u8(0x80117350u, pp_ld_s8(0x80156CF0u + (u32)(i * 16)) == 0);
        B4FB0(1);
        pp_st_u32(MENUROW, 0);
        call0(0x800013C0u, "func_800013C0");
        w2_msg(7);
        pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af(0.0f), pp_af(pp_ld_f32(0x801242A8u)), pp_ai(1), pp_ai(0));
        call0(0x800D5374u, "snd_listeners_free");
        call0(0x800D5798u, "players_frame_update");
        for (u32 p = pp_ld_u32(0x80143FD8u); p; p = pp_ld_u32(p)) {
            pp_st_u8(p + 0x64, 2);
            pp_st_u32(p + 0x60, (u32)-1);
        }
        pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)-1), pp_ai(1));
        pp_call_v(0x800B55FCu, "i", "visual_objects_update", 1, pp_ai(1));
        pp_call_v(0x80092360u, "iiii", "snd_play", 4, pp_ai(0x2E), pp_ai(0), pp_ai(1), pp_ai(0));
        break;
    }
    case 1: {
        u32 f = w2_flags();
        if (f & 2) {
            pp_call_v(0x80092360u, "iiii", "snd_play", 4, pp_ai(0x25), pp_ai(0), pp_ai(1), pp_ai(0));
            switch (pp_ld_u32(MENUROW)) {
            case 0:
            row0:
                B4FB0(0);
                call0(0x800013DCu, "func_800013DC");
                call0(0x800D6530u, "snd_listeners_init");
                w2_msg(9);
                w2_D6160(1);
                if (!((pp_ld_u32(0x801174B4u) << 10) & 0x80000000u)) w2_D6160(0);
                call0(0x800D60ACu, "race_go_start");
                pp_call_v(0x800C84C0u, "ii", "player_mode_set", 2, pp_ai((u32)-1), pp_ai(0));
                return;
            case 1: B4FB0(5); break;
            case 2:
                pp_st_u8(0x8015418Cu + pp_ld_u32(0x8015698Cu), 1);
                B4FB0(4);
                break;
            case 3: B4FB0(2); break;
            case 4: B4FB0(3); break;
            case 5: B4FB0(6); break;
            case 6:
                if (pp_ld_f32(0x801543CCu) < 15.0f) { pp_st_u8(0x80114650u, 1); goto e68; }
                B4FB0(7);
                break;
            case 7:
                if (pp_ld_f32(0x801543CCu) < 15.0f) {
                    u32 o = pp_ld_u32(0x801174B4u);
                    pp_st_u8(0x80114650u, 0);
                    if (!((o << 9) & 0x80000000u)) goto e68;
                    goto de0;
                }
                B4FB0(8);
                break;
            default: break;
            }
        } else if (f & 0x400) {
            pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai(f));
            s32 r = pp_ld_s32(MENUROW) - 1;
            pp_st_u32(MENUROW, (u32)r);
            if (r < 0) pp_st_u32(MENUROW, 7);
        } else if (f & 0x800) {
            pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai(f));
            s32 r = pp_ld_s32(MENUROW) + 1;
            pp_st_u32(MENUROW, (u32)r);
            if (!(r < 8)) pp_st_u32(MENUROW, 0);
        } else if (f & 5) {
            pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai(f));
            goto row0;
        }
        break;
    }
    case 2: call0(0x800D7634u, "audio_options_input"); break;
    case 3: call0(0x800B8C14u, "video_options_screen"); break;
    case 4: call0(0x800D91A0u, "func_800D91A0"); break;
    case 5: call0(0x800DB1E0u, "options_menu_input"); break;
    case 6: {
        u32 f = w2_flags();
        if (f & 7) { pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai(f)); B4FB0(1); }
        break;
    }
    case 7: case 8: {
        u32 f = w2_flags();
        if (f & 0x3000) {
            pp_st_u8(0x80117354u, pp_ld_s8(0x80117354u) == 0);
            pp_call_v(0x800B5F88u, "i", "audio_doppler", 1, pp_ai(f));
            f = w2_flags();
        }
        if (f & 2) {
            if (pp_ld_s8(0x80117354u) != 0) {
                u32 o = pp_ld_u32(0x801174B4u);
                u32 st = pp_ld_u32(GSTATE);
                if (((o << 9) & 0x80000000u) && st == 8) goto de0;
                pp_st_u8(0x80114650u, st == 7);
                goto e68;
            }
            B4FB0(1);
        } else if (f & 5) {
            pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai(f));
            B4FB0(1);
        }
        break;
    }
    default: break;
    }
    goto tail;
de0:
    pp_st_u8(0x80142699u, 1);
    w2_reset_seq();
    goto tail;
e68:
    w2_reset_seq();
    call0(0x800D5A04u, "race_teardown");
tail:;
    u32 st = pp_ld_u32(GSTATE);
    if (st != 0) {
        u32 c = 0x80156CF0u + (u32)(pp_ld_s32(0x8015698Cu) * 16);
        if ((u32)(pp_ld_s8(c) == 0) != (u32)(s32)pp_ld_s8(0x80117350u)) {
            pp_st_u8(0x80117350u, pp_ld_s8(c) == 0);
            if (st != 5 && st != 4 && st != 2 && st != 3) call0(0x800B438Cu, "pause_msg_box_update");
        }
    }
    if (pp_ld_s8(0x80157244u) != 0) {
        pp_st_u8(0x80114650u, 0);
        w2_reset_seq();
        call0(0x800D5A04u, "race_teardown");
    }
}

PPRet pp_thunk_RaceStateMachine_Update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_RaceStateMachine_Update();
    return r;
}
const PPPortInfo pp_info_RaceStateMachine_Update = { "RaceStateMachine_Update", 0x800DB81Cu, "", 'v', 32, pp_thunk_RaceStateMachine_Update, 'o' };
