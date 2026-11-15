/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : leaderboard_update
 *   ROM addr : 0x800BF148   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_entity_helpers_a10/group.c (byte-matched; lock src/blob/groups/codex_entity_helpers_a10/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/leaderboard_update.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80091BA8(s32 h);
static void pp_func_800BF01C(u32 c);
s32 pp_leaderboard_update(s32 h);
static s32 pp_results_time_display(s32 h);

static /* func_80091BA8 @ 0x80091BA8: mechanically ported by port.py */
u32 pp_func_80091BA8(s32 h)
{
    {
        if ((h == (-1)))
            {
                return ((u32)(0));
            }
        if ((pp_ld_s32(((pp_ld_u32(0x80110244u) + (u32)((h & pp_ld_s32(0x80146104u))) * 68u) + 12 /*Entity.id*/)) != h))
            {
                return ((u32)(0));
            }
        return (pp_ld_u32(0x80110244u) + (u32)((h & pp_ld_s32(0x80146104u))) * 68u);
    }
}

static /* func_800BF01C @ 0x800BF01C: mechanically ported by port.py */
void pp_func_800BF01C(u32 c)
{
    {
        if (c)
            {
            }
        /* if (0) block dropped */
    }
}

/* leaderboard_update @ 0x800BF148: mechanically ported by port.py */
s32 pp_leaderboard_update(s32 h)
{
    {
        u32 e;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (e = (u32)(pp_func_80091BA8(h)));
        if ((e == ((u32)(0))))
            {
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                return 0;
            }
        pp_func_800BF01C(pp_ld_u32((e + 64 /*Entity.cam*/)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return pp_results_time_display(h);
    }
}

PPRet pp_thunk_leaderboard_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_leaderboard_update((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_leaderboard_update = { "leaderboard_update", 0x800BF148u, "i", 'i', 32, pp_thunk_leaderboard_update, 'g' };

static /* results_time_display @ 0x800BF0A4: mechanically ported by port.py */
s32 pp_results_time_display(s32 h)
{
    {
        s32 r;
        u32 e;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (e = (u32)(pp_func_80091BA8(h)));
        if ((e != ((u32)(0))))
            {
                if (((pp_ld_s32((e + 16 /*Entity.state*/)) == 1) || (pp_ld_s32((e + 16 /*Entity.state*/)) == 3)))
                    {
                        (r = (s32)(1));
                    }
                else
                    if ((pp_ld_s32((e + 16 /*Entity.state*/)) != 2))
                        {
                            (r = (s32)(0));
                        }
                    else
                        {
                            (r = (s32)(((s32)pp_call_i(0x800987E8u, "i", "entity_state_check", 1, pp_ai((u32)(pp_ld_s32((e + 60 /*Entity.link*/))))))));
                        }
            }
        else
            {
                (r = (s32)(0));
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return r;
    }
}
