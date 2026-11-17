/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : game_late_init
 *   ROM addr : 0x800EEA7C   size: 820 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_game_init_O2_a161/caller.c:game_late_init (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/boot/game_late_init.c. */
#include "pp_rt.h"

void pp_game_late_init(void);

/* game_late_init @ 0x800EEA7C: mechanically ported by port.py */
void pp_game_late_init(void)
{
    {
        u32 release;
        pp_call_v(0x800E7D0Cu, "ii", "func_800E7D0C", 2, pp_ai(50), pp_ai(10));
        pp_call_v(0x800CDEECu, "", "menu_save_options", 0);
        pp_st_s32(0x8015F738u, 0);
        pp_st_s32(0x80161380u, 0);
        pp_st_s32(0x80161398u, 0);
        pp_st_s32(0x801613A4u, 0);
        pp_st_f32(0x80154188u, 9.0e1f);
        while (!pp_ld_s32(0x80000300u))
            {
            }
        pp_call_v(0x80001B44u, "iiii", "viewport_setup", 4, pp_ai((u32)pp_ld_s32(0x80000300u)), pp_ai((u32)(s32)pp_call_i(0x80001DFCu, "", "get_tv_offset", 0)), pp_ai((u32)pp_ld_s32(0x8002AFC0u)), pp_ai((u32)pp_ld_s32(0x8002AFC4u)));
        pp_st_u32(0x8002EBB0u, pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai(0), pp_ai(140832)));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai(pp_ld_u32(0x8002EBB0u)), pp_ai(0));
        pp_st_u32(0x80156CECu, pp_call_i(0x800CC3C0u, "ii", "sound_play_menu", 2, pp_ai(0), pp_ai(140832)));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai(pp_ld_u32(0x80156CECu)), pp_ai(0));
        pp_st_u32(0x80157240u, pp_call_i(0x800CC3C0u, "ii", "sound_play_menu", 2, pp_ai(0), pp_ai(140832)));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai(pp_ld_u32(0x80157240u)), pp_ai(0));
        pp_st_u32(0x8002EBB0u, (pp_ld_u32(0x8002EBB0u) + 32) & ~63u);
        pp_st_u32(0x80156CECu, (pp_ld_u32(0x80156CECu) + 32) & ~63u);
        pp_st_u32(0x80157240u, (pp_ld_u32(0x80157240u) + 32) & ~63u);
        pp_st_u32(0x80156BE0u + 1 * 128u + 124 /*TaskView128.buffer*/, pp_ld_u32(0x80157240u));
        pp_st_u32(0x80156BE0u + 0 * 128u + 88 /*TaskView128.commands*/, 0x800586D0u);
        pp_st_u32(0x80156BE0u + 1 * 128u + 88 /*TaskView128.commands*/, 0x8006A090u);
        pp_st_u16(0x80156BE0u + 0 * 128u + 92 /*TaskView128.kind*/, 2);
        pp_st_u16(0x80156BE0u + 1 * 128u + 92 /*TaskView128.kind*/, 2);
        pp_st_u32(0x80156BE0u + 0 * 128u + 124 /*TaskView128.buffer*/, pp_ld_u32(0x80156CECu));
        pp_st_u32(0x8015B250u, 0x800586D0u);
        pp_st_u32(0x8015B260u, 0x800586D0u + 1728 * 1u);
        pp_st_u32(0x801497C8u, 0x800586D0u + 40128 * 1u);
        pp_st_u32(0x801497F4u, pp_ld_u32(0x801497C8u));
        pp_call_v(0x800A5B3Cu, "", "func_800A5B3C", 0);
        pp_call_v(0x800A5488u, "", "func_800A5488", 0);
        pp_call_v(0x800B82C8u, "", "particle_velocity_set", 0);
        pp_call_v(0x800C8B8Cu, "iiiiiffi", "hud_setup", 8, pp_ai(32), pp_ai(16), pp_ai(16), pp_ai(5), pp_ai(64), pp_af(1.0f), pp_af(2.0e2f), pp_ai(0));
        if (!pp_ld_s8(0x80156994u))
            {
                if ((release = pp_ld_u32(0x8011025Cu)) != 0)
                    {
                        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
                        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai(release), pp_ai(0));
                        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                        pp_st_u32(0x8011025Cu, 0);
                    }
                if ((release = pp_ld_u32(0x80110260u)) != 0)
                    {
                        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
                        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai(release), pp_ai(0));
                        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                        pp_st_u32(0x80110260u, 0);
                    }
            }
        pp_call_v(0x800EE820u, "", "effect_spawn", 0);
        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)-1), pp_ai(0));
        pp_call_v(0x800DE45Cu, "", "func_800DE45C", 0);
        pp_call_v(0x80001350u, "", "viTickStart", 0);
        if (!pp_ld_s8(0x801147C0u))
            {
                pp_st_s8(0x801147C0u, 1);
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x801461D0u), pp_ai(0x801461FCu), pp_ai(1));
                (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
            }
        pp_st_s8(0x80149DA0u, -1);
    }
}

PPRet pp_thunk_game_late_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_late_init();
    return r;
}
const PPPortInfo pp_info_game_late_init = { "game_late_init", 0x800EEA7Cu, "", 'v', 32, pp_thunk_game_late_init, 'g' };
