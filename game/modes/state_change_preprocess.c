/*
 * state_change_preprocess — releases the resources of the game state being left.
 *
 * Called before a state change. By the current game state bit it releases the
 * resources owned by one owner id: bit 0x4000 releases owner 57; bit 0x100 owner 56 and
 * also resets the race load slots; bit 0x80 owner 60; bit 0x20000000 owner 55, and
 * requests the resource slots 54, 58 and 59 when they are not loaded (res_ensure_active);
 * bit 0x10000000 runs player_cleanup_slots. Only the first matching bit is handled.
 * The file keeps private copies of the slot lookup (0x80097694) and res_ensure_active (0x800C9334).
 *
 * ROM: 0x800CA300 (180 bytes)
 * dc-direct: 0x800A4AC4=memory/res_release_by_id.c, 0x800A5BB8=race/race_load_slots_reset.c, 0x800C90E0=race/player_cleanup_slots.c
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#undef player_cleanup_slots
void pp_res_slot_activate(s32 index);
void pp_res_release_by_id(s32 id);
void race_load_slots_reset(void);
void player_cleanup_slots(void);

static s32 pp_res_slot_find(s32 arg0, s8 arg1);
static void pp_res_ensure_active(s32 id);
void pp_state_change_preprocess(void);

static /* res_slot_find @ 0x80097694 */
s32 pp_res_slot_find(s32 arg0, s8 arg1)
{
    {
        s32 i;
        for (i = 0; i < 64; i++)
            {
                if (LD(arr_80156D38, i, p0C) != 0 && arg0 == LD(arr_80156D38, i, type) && (arg1 < 0 || arg1 == LD(arr_80156D38, i, sub)))
                    {
                        return i;
                    }
            }
        return -1;
    }
}

s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, u32 arena);   /* boot/boot_spine.c */

static /* res_ensure_active @ 0x800C9334 */
void pp_res_ensure_active(s32 id)
{
    {
        if (pp_res_slot_find(id, -1) < 0)
            {
                pp_res_slot_activate(bsp_resource_request((u32)id, 0, 0, 0, 0));
            }
    }
}

/* state_change_preprocess @ 0x800CA300 */
void pp_state_change_preprocess(void)
{
    {
        u32 state = LD(g_gstate);
        if (state & 16384)
            pp_res_release_by_id(57);
        else
            if (state & 256)
                {
                    pp_res_release_by_id(56);
                    race_load_slots_reset();
                }
            else
                if (state & 128)
                    pp_res_release_by_id(60);
                else
                    if (state & 536870912)
                        {
                            pp_res_release_by_id(55);
                            pp_res_ensure_active(54);
                            pp_res_ensure_active(58);
                            pp_res_ensure_active(59);
                        }
                    else
                        if (state & 268435456)
                            player_cleanup_slots();
    }
}

PPRet pp_thunk_state_change_preprocess(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_state_change_preprocess();
    return r;
}
const PPPortInfo pp_info_state_change_preprocess = { "state_change_preprocess", 0x800CA300u, "", 'v', 32, pp_thunk_state_change_preprocess, 'g' };
