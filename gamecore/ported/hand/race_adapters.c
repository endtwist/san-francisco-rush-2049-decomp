/* gamecore/ported/hand/race_adapters.c — PPArg adapters for the docs/066 race
 * hand ports (workstream "race"). Each is validated ROM-vs-C by
 * gamecore/race/test/oracle_hand.c (gamecore/race/test.sh) and registered
 * here for dispatch: hand_race_register() returns a NULL-terminated table of
 * PPPortInfo with origin 'h' and the generated port's addr/sig/ret, which the
 * gatefix owner's auto-discovery merges into pp_hand_table (this file does not
 * touch hand_adapters.c).
 *
 * Pointer arguments are N64 addresses into the mirror; o32 integer args
 * arrive as PPArg .v.i. */
#include "pp_rt.h"
#include "race/race.h"
#include <string.h>

/* The newer race hand ports are compiled into this unit (as sim_step.c is
 * into hand_adapters.c): race_adapters.mk, which adds HAND_SRCS, lists only
 * branch/replay/race_modes/respawn and is not in the race lane's owned
 * paths. If it ever lists these files, delete these includes. */
#include "race/race_frame.c"
#include "race/player_update.c"
#include "race/race_init.c"
#include "race/stunt_frame.c"
#include "race/drone_catchup.c"
#include "race/race_state.c"
#include "race/race_countdown.c"

s32 race_branch_remap(s32 node, s32 pos, u32 out_node, u32 out_pos, s32 stop_typed);
s32 race_branch_map(s32 node, s32 pos, u32 out_node, u32 out_pos, s32 stop_typed, s32 depth);
s32 race_replay_step(s32 player, u32 dt_out);
void race_route_progress(void);
void race_car_reset(s32 action, s32 index);
void race_respawn_place(u32 car);

void race_frame_players(void);
void race_frame_update(void);
void race_player_update(void);
void race_init(void);
void race_stunt_frame(void);
void race_drone_catchup(void);
void race_state_update(void);
void race_countdown(void);
void race_go_reset(void);
f32 race_time_limit(void);

#define RET0 PPRet r; memset(&r, 0, sizeof r)

static PPRet h_branch_remap(const PPArg *a)
{
    RET0; r.i = (u32)race_branch_remap((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, (s32)a[4].v.i); return r;
}
static PPRet h_branch_map(const PPArg *a)
{
    RET0; r.i = (u32)race_branch_map((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i); return r;
}
static PPRet h_replay_step(const PPArg *a) { RET0; r.i = (u32)race_replay_step((s32)a[0].v.i, a[1].v.i); return r; }
static PPRet h_route_progress(const PPArg *a) { RET0; (void)a; race_route_progress(); return r; }
static PPRet h_car_reset(const PPArg *a) { RET0; race_car_reset((s32)a[0].v.i, (s32)a[1].v.i); return r; }
static PPRet h_respawn_place(const PPArg *a) { RET0; race_respawn_place(a[0].v.i); return r; }

static PPRet h_frame_players(const PPArg *a) { RET0; (void)a; race_frame_players(); return r; }
static PPRet h_frame_update(const PPArg *a) { RET0; (void)a; race_frame_update(); return r; }
static PPRet h_player_update(const PPArg *a) { RET0; (void)a; race_player_update(); return r; }
static PPRet h_race_init(const PPArg *a) { RET0; (void)a; race_init(); return r; }
static PPRet h_stunt_frame(const PPArg *a) { RET0; (void)a; race_stunt_frame(); return r; }
static PPRet h_drone_catchup(const PPArg *a) { RET0; (void)a; race_drone_catchup(); return r; }
static PPRet h_race_state(const PPArg *a) { RET0; (void)a; race_state_update(); return r; }
static PPRet h_countdown(const PPArg *a) { RET0; (void)a; race_countdown(); return r; }
static PPRet h_go_reset(const PPArg *a) { RET0; (void)a; race_go_reset(); return r; }
static PPRet h_time_limit(const PPArg *a) { RET0; (void)a; r.f = race_time_limit(); return r; }
/* race.c race_rank_update (0x800D1AB0): the merge demoted the hand_adapters.c
 * built-in (host arrays list[8]/dist[8] overran on n > 8). race.c now keeps
 * both arrays in the ROM's 0x48-byte frame (PP_FRAME_ROM, slot-indexed dist
 * aliasing list as in the ROM): gamecore/ported -x cross-check 92/92 agree,
 * race oracle_race 4,000 states x 2 bases == ROM. Registered here (the
 * built-in entry stays in hand_adapters.c's demoted list). */
static PPRet h_rank_update(const PPArg *a) { RET0; (void)a; race_rank_update(); return r; }
/* race.c race_finish_place (0x800D1CE0): no generated port exists (production
 * had a loud stub here, STUBS.md "car_setup_confirm"); validated ROM-vs-C by
 * race/test/oracle_hand.c (720/720, docs/066 sec. 13) and through 0x800D24C8
 * by oracle_race. Frame arrays at the ROM's offsets (PP_FRAME_ROM). */
static PPRet h_finish_place(const PPArg *a) { RET0; race_finish_place((s32)a[0].v.i, a[1].v.f); return r; }

static const PPPortInfo hr_branch_remap = { "race_branch_remap", 0x800D3430u, "iiiii", 'i', 32, h_branch_remap, 'h' };
static const PPPortInfo hr_branch_map = { "race_branch_map", 0x800D2FA8u, "iiiiii", 'i', 32, h_branch_map, 'h' };
static const PPPortInfo hr_replay_step = { "race_replay_step", 0x800E5D64u, "ii", 'i', 32, h_replay_step, 'h' };
static const PPPortInfo hr_route_progress = { "race_route_progress", 0x800D169Cu, "", 'v', 32, h_route_progress, 'h' };
static const PPPortInfo hr_car_reset = { "race_car_reset", 0x800E543Cu, "ii", 'v', 32, h_car_reset, 'h' };
static const PPPortInfo hr_respawn_place = { "race_respawn_place", 0x800D3B28u, "i", 'v', 32, h_respawn_place, 'h' };

static const PPPortInfo hr_frame_players = { "race_frame_players", 0x800EC0DCu, "", 'v', 32, h_frame_players, 'h' };
static const PPPortInfo hr_frame_update = { "race_frame_update", 0x800FA9B4u, "", 'v', 32, h_frame_update, 'h' };
static const PPPortInfo hr_player_update = { "race_player_update", 0x800EB90Cu, "", 'v', 32, h_player_update, 'h' };
static const PPPortInfo hr_race_init = { "race_init", 0x800EC2F8u, "", 'v', 32, h_race_init, 'h' };
static const PPPortInfo hr_stunt_frame = { "race_stunt_frame", 0x800C2BE0u, "", 'v', 32, h_stunt_frame, 'h' };
static const PPPortInfo hr_drone_catchup = { "race_drone_catchup", 0x800F93A0u, "", 'v', 32, h_drone_catchup, 'h' };
static const PPPortInfo hr_race_state = { "race_state_update", 0x800FBF88u, "", 'v', 32, h_race_state, 'h' };
static const PPPortInfo hr_countdown = { "race_countdown", 0x800FBF2Cu, "", 'v', 32, h_countdown, 'h' };
static const PPPortInfo hr_go_reset = { "race_go_reset", 0x800FBE60u, "", 'v', 32, h_go_reset, 'h' };
static const PPPortInfo hr_time_limit = { "race_time_limit", 0x800FBED8u, "", 'f', 32, h_time_limit, 'h' };
static const PPPortInfo hr_rank_update = { "race_rank_update", 0x800D1AB0u, "", 'v', 32, h_rank_update, 'h' };
static const PPPortInfo hr_finish_place = { "race_finish_place", 0x800D1CE0u, "if", 'v', 32, h_finish_place, 'h' };

/* race_stunt_frame (0x800C2BE0): demoted by the merge (docs/071 sec. 1)
 * because 5 -x lines diverged; that was a harness gap, not a port bug
 * (docs/066 sec. 12): the ported oracle's fallback IPA file had no row for the
 * score callee 0x800C1B60 (t1 = player, a0 = code, a1) nor for 0x800C2004 (s1).
 * tools/port/data/argmaps.txt carries both rows since docs/073 sec. 3
 * (test/ipa_maps.txt regenerated): re-registered, -x cross-check 33/33. */
static const PPPortInfo *const race_hand_table[] = {
    &hr_branch_remap, &hr_branch_map, &hr_replay_step, &hr_route_progress, &hr_car_reset, &hr_respawn_place,
    &hr_frame_players, &hr_frame_update, &hr_player_update, &hr_race_init,
    &hr_stunt_frame, &hr_drone_catchup, &hr_race_state, &hr_countdown, &hr_go_reset, &hr_time_limit,
    &hr_rank_update, &hr_finish_place,
    0 };

const PPPortInfo *const *hand_race_register(void) { return race_hand_table; }
