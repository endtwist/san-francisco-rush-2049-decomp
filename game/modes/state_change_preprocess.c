/*
 * state_change_preprocess — releases the resources of the game state being left.
 *
 * Called before a state change. By the current game state bit it releases the
 * resources owned by one owner id: bit 0x4000 releases owner 57; bit 0x100 owner 56 and
 * also resets the race load slots; bit 0x80 owner 60; bit 0x20000000 owner 55, and
 * requests the resource slots 54, 58 and 59 when they are not loaded (pp_res_ensure_active);
 * bit 0x10000000 runs player_cleanup_slots. Only the first matching bit is handled.
 *
 * ROM: 0x800CA300 (180 bytes)
 */
#include "native/types.h"

void pp_res_ensure_active(s32 id);
void pp_res_release_by_id(s32 id);
void race_load_slots_reset(void);
void player_cleanup_slots(void);
void pp_state_change_preprocess(void);

void pp_state_change_preprocess(void)
{
    u32 state = gstate;

    if (state & 0x4000u) {
        pp_res_release_by_id(57);
    } else if (state & 0x100u) {
        pp_res_release_by_id(56);
        race_load_slots_reset();
    } else if (state & 0x80u) {
        pp_res_release_by_id(60);
    } else if (state & 0x20000000u) {
        pp_res_release_by_id(55);
        pp_res_ensure_active(54);
        pp_res_ensure_active(58);
        pp_res_ensure_active(59);
    } else if (state & 0x10000000u) {
        player_cleanup_slots();
    }
}
