/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : wheel_params_set
 *   ROM addr : 0x800A4B6C   size: 232 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/wheel_params_set.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/wheel_params_set.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_80095CF4(void);
static void pp_func_80095CFC(void);
static void pp_func_800960CC(u32 address);
void pp_wheel_params_set(void);

static /* func_80095CF4 @ 0x80095CF4: mechanically ported by port.py */
void pp_func_80095CF4(void)
{
    {
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
    }
}

static /* func_80095CFC @ 0x80095CFC: mechanically ported by port.py */
void pp_func_80095CFC(void)
{
    {
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

static /* func_800960CC @ 0x800960CC: mechanically ported by port.py */
void pp_func_800960CC(u32 address)
{
    {
        pp_func_80095CF4();
        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai((u32)(address)), pp_ai((u32)(0)));
        pp_func_80095CFC();
    }
}

/* wheel_params_set @ 0x800A4B6C: mechanically ported by port.py */
void pp_wheel_params_set(void)
{
    {
        pp_call_v(0x800958B8u, "", "func_800958B8", 0);
        while ((((s32)(pp_ld_s8(0x8011028Cu))) != 0))
            {
                pp_spin();   /* ROM: lb / bnel self on 0x8011028C, cleared by another thread (pp_spin_hook; docs/118) */
            }
        while ((pp_ld_u32((0x80146160u + 8 /*List16.head*/)) != ((u32)(0))))
            {
                pp_spin();   /* ROM: lw / bnel self on the list head, emptied by another thread (docs/118) */
            }
        pp_st_s8(0x80110284u, ((s8)(0)));
        pp_func_800960CC(pp_ld_u32(0x80144C48u));
        pp_func_800960CC(pp_ld_u32(0x80146100u));
    }
}

PPRet pp_thunk_wheel_params_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_wheel_params_set();
    return r;
}
const PPPortInfo pp_info_wheel_params_set = { "wheel_params_set", 0x800A4B6Cu, "", 'v', 32, pp_thunk_wheel_params_set, 'g' };
