/*
 * state_change_preprocess — releases the resources of the game state being left.
 *
 * Called before a state change. By the current game state bit it releases the
 * resources owned by one owner id: bit 0x4000 releases owner 57; bit 0x100 owner 56 and
 * also resets the race load slots; bit 0x80 owner 60; bit 0x20000000 owner 55, and
 * requests the resource slots 54, 58 and 59 when they are not loaded (resource_slot_clear);
 * bit 0x10000000 runs player_cleanup_slots. Only the first matching bit is handled.
 * The file keeps private copies of the slot lookup (0x80097694) and resource_slot_clear (0x800C9334).
 *
 * ROM: 0x800CA300 (180 bytes)
 */
#include "pp_rt.h"

static s32 pp_res_slot_find(s32 arg0, s8 arg1);
static void pp_resource_slot_clear(s32 id);
void pp_state_change_preprocess(void);

static /* res_slot_find @ 0x80097694 */
s32 pp_res_slot_find(s32 arg0, s8 arg1)
{
    {
        s32 i;
        for (i = 0; i < 64; i++)
            {
                if (pp_ld_u32(0x80156D38u + (u32)i * 20u + 12 /*ResSlot.p0C*/) != 0 && arg0 == pp_ld_u8(0x80156D38u + (u32)i * 20u + 6 /*ResSlot.type*/) && (arg1 < 0 || arg1 == pp_ld_s8(0x80156D38u + (u32)i * 20u + 5 /*ResSlot.f5*/)))
                    {
                        return i;
                    }
            }
        return -1;
    }
}

static /* resource_slot_clear @ 0x800C9334 */
void pp_resource_slot_clear(s32 id)
{
    {
        if (pp_res_slot_find(id, -1) < 0)
            {
                pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)(s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)id), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai(0))));
            }
    }
}

/* state_change_preprocess @ 0x800CA300 */
void pp_state_change_preprocess(void)
{
    {
        u32 state = pp_ld_u32(0x801174B4u);
        if (state & 16384)
            pp_call_v(0x800A4AC4u, "i", "res_release_by_owner", 1, pp_ai(57));
        else
            if (state & 256)
                {
                    pp_call_v(0x800A4AC4u, "i", "res_release_by_owner", 1, pp_ai(56));
                    pp_call_v(0x800A5BB8u, "", "race_load_slots_reset", 0);
                }
            else
                if (state & 128)
                    pp_call_v(0x800A4AC4u, "i", "res_release_by_owner", 1, pp_ai(60));
                else
                    if (state & 536870912)
                        {
                            pp_call_v(0x800A4AC4u, "i", "res_release_by_owner", 1, pp_ai(55));
                            pp_resource_slot_clear(54);
                            pp_resource_slot_clear(58);
                            pp_resource_slot_clear(59);
                        }
                    else
                        if (state & 268435456)
                            pp_call_v(0x800C90E0u, "", "player_cleanup_slots", 0);
    }
}

PPRet pp_thunk_state_change_preprocess(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_state_change_preprocess();
    return r;
}
const PPPortInfo pp_info_state_change_preprocess = { "state_change_preprocess", 0x800CA300u, "", 'v', 32, pp_thunk_state_change_preprocess, 'g' };
