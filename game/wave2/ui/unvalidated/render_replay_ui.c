/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : render_replay_ui
 *   ROM addr : 0x800D7D40   size: 132 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_result_rows_a118/group.c : render_replay_ui (attempt, slice)
 *   oracle   : PASS 82/82 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_render_replay_ui(s8 row);

/* render_replay_ui @ 0x800D7D40: mechanically ported by port.py */
void pp_render_replay_ui(s8 row)
{
    {
        s32 i;
        u32 record = (u32)((0x80111998u + (u32)(row) * 1088u));
        for ((i = (s32)(0)); (i < 17); ((i++), ({ u32 _o = record; record += 64u; _o; })))
            {
                if ((pp_ld_s32((record + 4 /*Record.id*/)) != (-1)))
                    {
                        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(((s16)(pp_ld_s32((record + 4 /*Record.id*/)))))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                        pp_st_s32((record + 4 /*Record.id*/), (-1));
                    }
            }
        pp_st_s32((0x80154618u + (u32)(row) * 4u), 0);
    }
}

PPRet pp_thunk_render_replay_ui(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_render_replay_ui((s8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_render_replay_ui = { "render_replay_ui", 0x800D7D40u, "i", 'v', 32, pp_thunk_render_replay_ui, 'g' };
