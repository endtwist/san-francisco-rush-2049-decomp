/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : prompt_box_mark_done
 *   ROM addr : 0x800DCCE0   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_control_settings_a4/group.c (byte-matched; lock src/blob/groups/codex_control_settings_a4/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/prompt_box_mark_done.c (see docs/058). */
#include "pp_rt.h"

void pp_prompt_box_mark_done(s32 arg1, s32 arg2);

/* prompt_box_mark_done @ 0x800DCCE0: mechanically ported by port.py */
void pp_prompt_box_mark_done(s32 arg1, s32 arg2)
{
    {
        u32 p;
        s32 v;
        p = 0x80153FD8u + (u32)(arg1 * 88) * 1u + (u32)(arg2 * 44) * 1u;
        v = pp_ld_s32(p + 32 * 1u);
        if ((v & 7) != 0)
            {
                pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)v));
                pp_st_u8(p, 1);
            }
    }
}

PPRet pp_thunk_prompt_box_mark_done(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_mark_done((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_mark_done = { "prompt_box_mark_done", 0x800DCCE0u, "ii", 'v', 32, pp_thunk_prompt_box_mark_done, 'g' };
