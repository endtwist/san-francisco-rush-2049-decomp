/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : results_screen_update
 *   ROM addr : 0x800BF024   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_entity_helpers_a10/group.c (byte-matched; lock src/blob/groups/codex_entity_helpers_a10/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/results_screen_update.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80091BA8(s32 h);
static void pp_func_800BF01C(u32 c);
static u32 pp_func_80091B00(void);
void pp_results_screen_update(s32 h);
static void pp_scheduler_recv(s32 h);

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

static /* func_80091B00 @ 0x80091B00: mechanically ported by port.py */
u32 pp_func_80091B00(void)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 128); (i++))
            {
                if ((((s32)(pp_ld_s8(((0x80142DD8u + (u32)(i) * 24u) + 3 /*Msg.used*/)))) == 0))
                    {
                        pp_st_s8(((0x80142DD8u + (u32)(i) * 24u) + 3 /*Msg.used*/), ((s8)(1)));
                        pp_st_s16(((0x80142DD8u + (u32)(i) * 24u) + 0 /*Msg.id*/), ((s16)((-1))));
                        return (0x80142DD8u + (u32)(i) * 24u);
                    }
            }
        return ((u32)(0));
    }
}

/* results_screen_update @ 0x800BF024: mechanically ported by port.py */
void pp_results_screen_update(s32 h)
{
    {
        u32 e;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (e = (u32)(pp_func_80091BA8(h)));
        if ((e == ((u32)(0))))
            {
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                return;
            }
        pp_func_800BF01C(pp_ld_u32((e + 64 /*Entity.cam*/)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        pp_scheduler_recv(h);
    }
}

PPRet pp_thunk_results_screen_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_screen_update((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_screen_update = { "results_screen_update", 0x800BF024u, "i", 'v', 32, pp_thunk_results_screen_update, 'g' };

static /* scheduler_recv @ 0x80091C04: mechanically ported by port.py */
void pp_scheduler_recv(s32 h)
{
    {
        u32 m = (u32)(((u32)(0)));
        u32 e;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (e = (u32)(pp_func_80091BA8(h)));
        if ((e != ((u32)(0))))
            {
                (m = (u32)(pp_func_80091B00()));
                pp_st_s8((m + 2 /*Msg.type*/), ((s8)(6)));
                pp_st_u32((m + 4 /*Msg.ent*/), e);
                ({ u32 _t1 = (e + 26 /*Entity.msgCount*/); u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o + 1); pp_st_u8(_t1, _n); _o; });
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        if ((m != ((u32)(0))))
            {
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(((u32)(m)))), pp_ai((u32)(0))));
            }
    }
}
