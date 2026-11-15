/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : render_results_screen
 *   ROM addr : 0x800D7DC4   size: 196 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/ipa-groups/codex_result_rows_a118/group.c : render_results_screen (attempt, whole)
 *   oracle   : PASS 13/13 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_render_replay_ui(s8 row);
void pp_render_results_screen(void);

static /* render_replay_ui @ 0x800D7D40: mechanically ported by port.py */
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

/* render_results_screen @ 0x800D7DC4: mechanically ported by port.py */
void pp_render_results_screen(void)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_st_s8((0x8015418Cu + (u32)(i) * 1u), ((s8)(0)));
                pp_st_s8((0x8014A10Cu + (u32)(i) * 1u), ((s8)(0)));
                pp_render_replay_ui(((s8)(i)));
            }
        if ((pp_ld_s32(0x80113ED8u) != 0))
            {
                pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_s32(0x80113ED8u))));
                pp_st_s32(0x80113ED8u, 0);
            }
        pp_st_s8(0x80113ED4u, ((s8)(0)));
    }
}

PPRet pp_thunk_render_results_screen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_render_results_screen();
    return r;
}
const PPPortInfo pp_info_render_results_screen = { "render_results_screen", 0x800D7DC4u, "", 'v', 32, pp_thunk_render_results_screen, 'g' };
