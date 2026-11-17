/*
 * results_flow_update — runs the post-race flow.
 *
 * Sends sound command 1, then, depending on the game mode (0x8014A110), snapshots the unlock arrays (memcpy), recomputes them and compares with the snapshot (memcmp) to find new unlocks, picks the results screen mode with
 * results_screen_mode_set, starts the name entry (name_entry_init), packs or builds the circuit code (circuit_code_pack, circuit_code_build), validates the network state and sets the race state. The mode-specific
 * branches differ per game mode.
 *
 * ROM: 0x800F5F90 (1348 bytes)
 */
#include "pp_rt.h"

void pp_results_flow_update(void);

void pp_results_flow_update(void)
{
    PP_FRAME(_fp, 8);
    {
        s32 changed;
        u32 msg;
        u32 car;
        s32 i;
        s32 v;
        s8 keep;
        s32 add;
        f32 blend;
        changed = 0;
        pp_st_u32(0x801461A8u, 0);
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        msg = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        pp_st_u8(msg + 2 * 1u, 1);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(msg), pp_ai(0));
        if (pp_ld_s8(0x80146116u) < 13)
            {
                pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai(5), pp_ai(1));
                blend = (f32)pp_ld_s8(0x80146114u) / 1.0e1f;
                pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af(blend), pp_af(pp_ld_f32(0x80124600u)), pp_ai(1), pp_ai(0));
            }
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x801426A0u), pp_ai(0x80150DD8u), pp_ai(76));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x801426F0u), pp_ai(0x80150E30u), pp_ai(52));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80142750u), pp_ai(0x80150E88u), pp_ai(16));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80142780u), pp_ai(0x80150EB8u), pp_ai(32));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80142AD8u), pp_ai(0x80150ED8u), pp_ai(36));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80142D78u), pp_ai(0x80150F00u), pp_ai(20));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80142DC0u), pp_ai(0x80150F40u), pp_ai(24));
        pp_call_v(0x800F5EF8u, "", "results_stats_commit_by_mode", 0);
        pp_st_s32(0x80140B20u, 0);
        pp_st_u8(0x801148A4u, 1);
        pp_st_s8(0x80143CE8u, 0);
        if (pp_ld_s32(0x8014A110u) == 3)
            {
                car = 0x80152818u + (u32)(pp_ld_u8(0x801543D4u) * 952) * 1u;
                if (pp_ld_s8(car + 239 * 1u) != 0)
                    {
                        for (i = 0; i < 6; i++)
                            {
                                pp_st_s8(_fp + 0 + (u32)i * 1u, pp_ld_s8(0x80152818u + (u32)(i * 952) * 1u + 238 * 1u));
                            }
                        keep = pp_ld_s8(0x80154628u);
                        pp_call_v(0x800F45F8u, "ii", "circuit_code_pack", 2, pp_ai(_fp + 0), pp_ai(pp_ld_u32(car + 240 * 1u)));
                        pp_st_s8(0x80154628u, keep);
                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)(pp_ld_u8(0x801543D4u) * 19) * 4u)) + 8 * 1u) == 0)
                            {
                                if (pp_ld_s8(0x80154628u) < pp_ld_s8(0x80154640u) - 1)
                                    {
                                        pp_st_s8(0x80143CE8u, 1);
                                        pp_call_v(0x800F42C8u, "i", "circuit_code_build", 1, pp_ai(0x80143EF0u));
                                    }
                            }
                    }
            }
        pp_call_v(0x800F2A28u, "", "unl_recompute", 0);
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                v = (s32)pp_call_i(0x800A1910u, "iii", "memcmp", 3, pp_ai(0x801426A0u + (u32)(i * 19) * 1u), pp_ai(0x80150DD8u + (u32)(i * 19) * 1u), pp_ai(19)) != 0;
                if (!v)
                    v = (s32)pp_call_i(0x800A1910u, "iii", "memcmp", 3, pp_ai(0x801426F0u + (u32)(i * 13) * 1u), pp_ai(0x80150E30u + (u32)(i * 13) * 1u), pp_ai(13)) != 0;
                if (!v)
                    v = (s32)pp_call_i(0x800A1910u, "iii", "memcmp", 3, pp_ai(0x80142750u + (u32)(i * 4) * 1u), pp_ai(0x80150E88u + (u32)(i * 4) * 1u), pp_ai(4)) != 0;
                if (!v)
                    v = (s32)pp_call_i(0x800A1910u, "iii", "memcmp", 3, pp_ai(0x80142780u + (u32)(i * 8) * 1u), pp_ai(0x80150EB8u + (u32)(i * 8) * 1u), pp_ai(8)) != 0;
                if (!v)
                    v = (s32)pp_call_i(0x800A1910u, "iii", "memcmp", 3, pp_ai(0x80142AD8u + (u32)(i * 9) * 1u), pp_ai(0x80150ED8u + (u32)(i * 9) * 1u), pp_ai(9)) != 0;
                if (!v)
                    v = (s32)pp_call_i(0x800A1910u, "iii", "memcmp", 3, pp_ai(0x80142D78u + (u32)(i * 5) * 1u), pp_ai(0x80150F00u + (u32)(i * 5) * 1u), pp_ai(5)) != 0;
                if (!v)
                    v = (s32)pp_call_i(0x800A1910u, "iii", "memcmp", 3, pp_ai(0x80142DC0u + (u32)(i * 6) * 1u), pp_ai(0x80150F40u + (u32)(i * 6) * 1u), pp_ai(6)) != 0;
                pp_st_s8(0x80142694u + (u32)i * 1u, (s8)v);
                if (pp_ld_s8(0x80142694u + (u32)i * 1u) != 0)
                    {
                        changed = 1;
                    }
                pp_st_u8(0x80143F18u + (u32)i * 1u, 0);
            }
        add = pp_ld_s8(0x80152570u) != 0 ? 6 : 0;
        pp_st_s16(0x80142528u, (s16)(add + pp_ld_s8(0x8014978Cu)));
        if (pp_ld_s32(0x8014A110u) == 0 || pp_ld_s32(0x8014A110u) == 2 || pp_ld_s32(0x8014A110u) == 3)
            {
                pp_call_v(0x800F2888u, "", "name_entry_init", 0);
            }
        pp_call_v(0x800B6138u, "", "controller_and_player_input_clear", 0);
        if (changed)
            {
                pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(1));
            }
        else
            if (pp_ld_s8(0x80143CE8u) != 0)
                {
                    pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(2));
                }
            else
                if (pp_ld_s32(0x8014A110u) == 0 || pp_ld_s32(0x8014A110u) == 3 || pp_ld_s32(0x8014A110u) == 2)
                    {
                        pp_call_v(0x800F1210u, "i", "results_screen_mode_set", 1, pp_ai(3));
                    }
                else
                    {
                        pp_call_v(0x800F1114u, "", "results_boxes_free", 0);
                    }
    }
}

PPRet pp_thunk_results_flow_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_flow_update();
    return r;
}
const PPPortInfo pp_info_results_flow_update = { "results_flow_update", 0x800F5F90u, "", 'v', 32, pp_thunk_results_flow_update, 'g' };
