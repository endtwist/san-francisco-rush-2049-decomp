/*
 * results_flow_update — runs the post-race flow.
 *
 * Sends sound command 1, then, depending on the game mode (0x8014A110), snapshots the unlock arrays (memcpy), recomputes them and compares with the snapshot (memcmp) to find new unlocks, picks the results screen mode with
 * results_screen_mode_set, starts the name entry (name_entry_init), packs or builds the circuit code (circuit_code_pack, circuit_code_build), validates the network state and sets the race state. The mode-specific
 * branches differ per game mode.
 *
 * Native: the sound command is a SndCmdSlot (snd_cmd_alloc is called directly); the snapshot is old_unlock_*[4] (the model rows of the old_* blocks of unlocks.h, one row
 * per player in the same shape as unlock_*[4]) and the copy and the per-player comparison are memcpy / memcmp of those rows (called directly: dc-inline); the six places handed to
 * circuit_code_pack are a local array and its time is the finish time of the current player's car. The profile chain of players[].handle_48 is the ProfileOwner view of the profile code
 * (native/profile_types.h), which unl_recompute and circuit_code_build still take as built by their thunks: those two stay registry calls, as does every callee that is not converted
 * (results_stats_commit_by_mode, results_screen_mode_set). The converted callees that make registry calls of their own are replayed through the registry under the harness and are the
 * direct call in the end state (NAT_CALL). The current player byte indexes game_car and players (a byte past 5 / 3 is a fault); the human count indexes new_flag and new_aux.
 *
 * ROM: 0x800F5F90 (1348 bytes)
 *
 * dc-direct: 0x80091B00=audio/snd_cmd_alloc.c
 * dc-inline: 0x80007C68, 0x800A1910
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

SndCmdSlot *pp_snd_cmd_alloc(void);
void pp_sync_entry_register(s32 arg0, s32 arg1);
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);
void pp_circuit_code_pack(u8 *values, f32 time);
void pp_name_entry_init(void);
void (controller_and_player_input_clear)(void);
void pp_results_boxes_free(void);
void pp_results_flow_update(void);

_Static_assert(sizeof(UnlockTrackRow) == sizeof(unlock_tracks[0]), "snapshot row of the track unlocks");

/* the unlock rows of player i differ from the snapshot taken before unl_recompute */
static s32 unlocks_differ(s32 i)
{
    return memcmp(&old_unlock_tracks[i], &unlock_tracks[i], sizeof old_unlock_tracks[0]) != 0 ||
           memcmp(&old_unlock_cars[i], &unlock_cars[i], sizeof old_unlock_cars[0]) != 0 ||
           memcmp(&old_unlock_circuits[i], &unlock_circuits[i], sizeof old_unlock_circuits[0]) != 0 ||
           memcmp(&old_unlock_trans[i], &unlock_trans[i], sizeof old_unlock_trans[0]) != 0 ||
           memcmp(&old_unlock_engines[i], &unlock_engines[i], sizeof old_unlock_engines[0]) != 0 ||
           memcmp(&old_unlock_tires[i], &unlock_tires[i], sizeof old_unlock_tires[0]) != 0 ||
           memcmp(&old_unlock_frames[i], &unlock_frames[i], sizeof old_unlock_frames[0]) != 0;
}

void pp_results_flow_update(void)
{
    s32 changed = 0;
    SndCmdSlot *slot;
    s32 i;
    s32 add;

    ghost.compressed = NULL;
    rom_osRecvMesg(0x80142728u, 0, 1);
    slot = pp_snd_cmd_alloc();
    slot->kind = 1;
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(slot), 0);
    if (options.song < 13) {
        f32 blend;

        NAT_CALL(sync_entry_register(5, 1), (pp_sync_entry_register)(5, 1));
        blend = (f32)options.music_volume / 1.0e1f;
        NAT_CALL(snd_master_volume_queue(blend, unk_80124600, 1, 0), (pp_snd_master_volume_queue)(blend, unk_80124600, 1, 0));
    }
    memcpy(old_unlock_tracks, unlock_tracks, sizeof old_unlock_tracks);
    memcpy(old_unlock_cars, unlock_cars, sizeof old_unlock_cars);
    memcpy(old_unlock_circuits, unlock_circuits, sizeof old_unlock_circuits);
    memcpy(old_unlock_trans, unlock_trans, sizeof old_unlock_trans);
    memcpy(old_unlock_engines, unlock_engines, sizeof old_unlock_engines);
    memcpy(old_unlock_tires, unlock_tires, sizeof old_unlock_tires);
    memcpy(old_unlock_frames, unlock_frames, sizeof old_unlock_frames);
    results_stats_commit_by_mode();
    cur_80140B20 = 0;
    results.started = 1;
    results_80143CE8.circuit_code_ready = 0;
    if (game_mode == 3) {
        CarData *car = &NAT_AT(game_car, unk_801543D4);

        if (car->place_locked_EF != 0) {
            u8 places[6];
            s8 keep;
            f32 time = car->fintime;
            u32 time_bits;

            for (i = 0; i < 6; i++)
                places[i] = (u8)NAT_AT(game_car, i).place_EE;
            keep = circuit.race_index;
            memcpy(&time_bits, &time, sizeof time_bits);
            if (NAT_HARNESS())
                nat_stage_bytes(NAT_FRAME_ADDR(8, 0), places, 6);
            NAT_CALL(pp_call_v(0x800F45F8u, "ii", "circuit_code_pack", 2, pp_ai(NAT_FRAME_ADDR(8, 0)), pp_ai(time_bits)),
                     (pp_circuit_code_pack)(places, time));
            circuit.race_index = keep;
            if (NAT_AT(players, unk_801543D4).handle_48->object->note == NULL) {
                if (circuit.race_index < unk_80154640 - 1) {
                    results_80143CE8.circuit_code_ready = 1;
                    circuit_code_build(nat_map_n64(entry_name));
                }
            }
        }
    }
    unl_recompute();
    for (i = 0; i < num_humans; i++) {
        new_flag[NAT_IDX(i, 5)].flag = (s8)unlocks_differ(i);
        if (new_flag[i].flag != 0)
            changed = 1;
        new_aux[NAT_IDX(i, 4)].flag = 0;
    }
    add = hhigh != 0 ? 6 : 0;
    results_80142528.records_group = (s16)(add + track_index);
    if (game_mode == 0 || game_mode == 2 || game_mode == 3)
        NAT_CALL(name_entry_init(), (pp_name_entry_init)());
    NAT_CALL(controller_and_player_input_clear(), (controller_and_player_input_clear)());
    if (changed)
        results_screen_mode_set(1);
    else if (results_80143CE8.circuit_code_ready != 0)
        results_screen_mode_set(2);
    else if (game_mode == 0 || game_mode == 3 || game_mode == 2)
        results_screen_mode_set(3);
    else
        NAT_CALL(results_boxes_free(), (pp_results_boxes_free)());
}

PPRet pp_thunk_results_flow_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_flow_update();
    return r;
}
const PPPortInfo pp_info_results_flow_update = { "results_flow_update", 0x800F5F90u, "", 'v', 32, pp_thunk_results_flow_update, 'g' };
