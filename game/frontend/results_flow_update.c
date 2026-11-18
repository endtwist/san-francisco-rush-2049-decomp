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
#include "state.h"
#include "rom_calls.h"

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
        ST(g_ghost.compressed, 0);
        rom_osRecvMesg(0x80142728u, 0, 1);
        msg = snd_cmd_alloc();
        pp_st_u8(msg + 2 * 1u, 1);
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, msg, 0);
        if (LD(g_options.song) < 13)
            {
                sync_entry_register(5, 1);
                blend = (f32)LD(g_options.music_volume) / 1.0e1f;
                snd_master_volume_queue(blend, pp_ld_f32(0x80124600u), 1, 0);
            }
        rom_memcpy(0x801426A0u, 0x80150DD8u, 76);
        rom_memcpy(0x801426F0u, 0x80150E30u, 52);
        rom_memcpy(0x80142750u, 0x80150E88u, 16);
        rom_memcpy(0x80142780u, 0x80150EB8u, 32);
        rom_memcpy(0x80142AD8u, 0x80150ED8u, 36);
        rom_memcpy(0x80142D78u, 0x80150F00u, 20);
        rom_memcpy(0x80142DC0u, 0x80150F40u, 24);
        results_stats_commit_by_mode();
        pp_st_s32(0x80140B20u, 0);
        ST(g_results.started, 1);
        ST(g_results.circuit_code_ready, 0);
        if (LD(g_game_mode) == 3)
            {
                car = 0x80152818u + (u32)(pp_ld_u8(0x801543D4u) * 952) * 1u;
                if (pp_ld_s8(car + 239 * 1u) != 0)
                    {
                        for (i = 0; i < 6; i++)
                            {
                                pp_st_s8(_fp + 0 + (u32)i * 1u, pp_ld_s8(0x80152818u + (u32)(i * 952) * 1u + 238 * 1u));
                            }
                        keep = LD(g_circuit.race_index);
                        pp_call_v(0x800F45F8u, "ii", "circuit_code_pack", 2, pp_ai(_fp + 0), pp_ai(pp_ld_u32(car + 240 * 1u)));
                        ST(g_circuit.race_index, keep);
                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)(pp_ld_u8(0x801543D4u) * 19) * 4u)) + 8 * 1u) == 0)
                            {
                                if (LD(g_circuit.race_index) < pp_ld_s8(0x80154640u) - 1)
                                    {
                                        ST(g_results.circuit_code_ready, 1);
                                        circuit_code_build(0x80143EF0u);
                                    }
                            }
                    }
            }
        unl_recompute();
        for (i = 0; i < LD(g_num_humans); i++)
            {
                v = rom_memcmp(0x801426A0u + (u32)(i * 19) * 1u, 0x80150DD8u + (u32)(i * 19) * 1u, 19) != 0;
                if (!v)
                    v = rom_memcmp(0x801426F0u + (u32)(i * 13) * 1u, 0x80150E30u + (u32)(i * 13) * 1u, 13) != 0;
                if (!v)
                    v = rom_memcmp(0x80142750u + (u32)(i * 4) * 1u, 0x80150E88u + (u32)(i * 4) * 1u, 4) != 0;
                if (!v)
                    v = rom_memcmp(0x80142780u + (u32)(i * 8) * 1u, 0x80150EB8u + (u32)(i * 8) * 1u, 8) != 0;
                if (!v)
                    v = rom_memcmp(0x80142AD8u + (u32)(i * 9) * 1u, 0x80150ED8u + (u32)(i * 9) * 1u, 9) != 0;
                if (!v)
                    v = rom_memcmp(0x80142D78u + (u32)(i * 5) * 1u, 0x80150F00u + (u32)(i * 5) * 1u, 5) != 0;
                if (!v)
                    v = rom_memcmp(0x80142DC0u + (u32)(i * 6) * 1u, 0x80150F40u + (u32)(i * 6) * 1u, 6) != 0;
                ST(new_flag, i, flag, (s8)v);
                if (LD(new_flag, i, flag) != 0)
                    {
                        changed = 1;
                    }
                pp_st_u8(0x80143F18u + (u32)i * 1u, 0);
            }
        add = LD(hhigh) != 0 ? 6 : 0;
        ST(g_results.records_group, (s16)(add + LD(g_track_index)));
        if (LD(g_game_mode) == 0 || LD(g_game_mode) == 2 || LD(g_game_mode) == 3)
            {
                name_entry_init();
            }
        controller_and_player_input_clear();
        if (changed)
            {
                results_screen_mode_set(1);
            }
        else
            if (LD(g_results.circuit_code_ready) != 0)
                {
                    results_screen_mode_set(2);
                }
            else
                if (LD(g_game_mode) == 0 || LD(g_game_mode) == 3 || LD(g_game_mode) == 2)
                    {
                        results_screen_mode_set(3);
                    }
                else
                    {
                        results_boxes_free();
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
