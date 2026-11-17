/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : wheel_params_set
 *   ROM addr : 0x800A4B6C   size: 232 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/voices_shutdown.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/voices_shutdown.c (see docs/058). */
#include "pp_rt.h"

static void pp_heap_lock_take(void);
static void pp_heap_lock_release(void);
static void pp_heap_free_with_lock(u32 address);
void pp_voices_shutdown(void);

static /* heap_lock_take @ 0x80095CF4: mechanically ported by port.py */
void pp_heap_lock_take(void)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
    }
}

static /* heap_lock_release @ 0x80095CFC: mechanically ported by port.py */
void pp_heap_lock_release(void)
{
    {
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}

static /* heap_free_with_lock @ 0x800960CC: mechanically ported by port.py */
void pp_heap_free_with_lock(u32 address)
{
    {
        pp_heap_lock_take();
        pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(address), pp_ai(0));
        pp_heap_lock_release();
    }
}

/* wheel_params_set @ 0x800A4B6C: mechanically ported by port.py */
void pp_voices_shutdown(void)
{
    {
        pp_call_v(0x800958B8u, "", "voices_stop_all", 0);
        while (pp_ld_s8(0x8011028Cu) != 0)
            {
                pp_spin();   /* ROM: lb / bnel self on 0x8011028C, cleared by another thread (pp_spin_hook; docs/118) */
            }
        while (pp_ld_u32(0x80146160u + 8 /*List16.head*/) != 0)
            {
                pp_spin();   /* ROM: lw / bnel self on the list head, emptied by another thread (docs/118) */
            }
        pp_st_s8(0x80110284u, 0);
        pp_heap_free_with_lock(pp_ld_u32(0x80144C48u));
        pp_heap_free_with_lock(pp_ld_u32(0x80146100u));
    }
}

PPRet pp_thunk_voices_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_shutdown();
    return r;
}
const PPPortInfo pp_info_voices_shutdown = { "voices_shutdown", 0x800A4B6Cu, "", 'v', 32, pp_thunk_voices_shutdown, 'g' };
