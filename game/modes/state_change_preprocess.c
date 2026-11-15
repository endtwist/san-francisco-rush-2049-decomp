/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : state_change_preprocess
 *   ROM addr : 0x800CA300   size: 180 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/groups/codex_state_audio_a146/group.c (byte-matched; lock src/blob/groups/codex_state_audio_a146/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/state_change_preprocess.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_func_80097694(s32 arg0, s8 arg1);
static void pp_resource_slot_clear(s32 id);
void pp_state_change_preprocess(void);

static /* func_80097694 @ 0x80097694: mechanically ported by port.py */
s32 pp_func_80097694(s32 arg0, s8 arg1)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 64); (i++))
            {
                if (((((pp_ld_u32(((0x80156D38u + (u32)(i) * 20u) + 12 /*ResSlot.p0C*/)) != ((u32)(0)))) && ((arg0 == ((s32)(pp_ld_u8(((0x80156D38u + (u32)(i) * 20u) + 6 /*ResSlot.type*/))))))) && ((((((s32)(arg1)) < 0)) || ((((s32)(arg1)) == ((s32)(pp_ld_s8(((0x80156D38u + (u32)(i) * 20u) + 5 /*ResSlot.f5*/))))))))))
                    {
                        return i;
                    }
            }
        return (-1);
    }
}

static /* resource_slot_clear @ 0x800C9334: mechanically ported by port.py */
void pp_resource_slot_clear(s32 id)
{
    {
        if ((pp_func_80097694(id, ((s8)((-1)))) < 0))
            {
                pp_call_v(0x8009638Cu, "i", "display_list_alloc", 1, pp_ai((u32)(((s32)pp_call_i(0x80097798u, "iiiii", "audio_frame_sync", 5, pp_ai((u32)(id)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(0)), pp_ai((u32)(((u32)(0)))))))));
            }
    }
}

/* state_change_preprocess @ 0x800CA300: mechanically ported by port.py */
void pp_state_change_preprocess(void)
{
    {
        u32 state = (u32)(pp_ld_u32(0x801174B4u));
        if ((state & ((u32)(16384))))
            pp_call_v(0x800A4AC4u, "i", "wheel_setup_initial", 1, pp_ai((u32)(57)));
        else
            if ((state & ((u32)(256))))
                {
                    pp_call_v(0x800A4AC4u, "i", "wheel_setup_initial", 1, pp_ai((u32)(56)));
                    pp_call_v(0x800A5BB8u, "", "tire_compound_set", 0);
                }
            else
                if ((state & ((u32)(128))))
                    pp_call_v(0x800A4AC4u, "i", "wheel_setup_initial", 1, pp_ai((u32)(60)));
                else
                    if ((state & ((u32)(536870912))))
                        {
                            pp_call_v(0x800A4AC4u, "i", "wheel_setup_initial", 1, pp_ai((u32)(55)));
                            pp_resource_slot_clear(54);
                            pp_resource_slot_clear(58);
                            pp_resource_slot_clear(59);
                        }
                    else
                        if ((state & ((u32)(268435456))))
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
