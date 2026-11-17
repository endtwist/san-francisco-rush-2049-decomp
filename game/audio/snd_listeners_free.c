/*
 * snd_listeners_free — releases the 3D-sound listener of every player.
 *
 * For each of the num_humans (s16 0x8014A108) player records (76 bytes from
 * 0x8014A118) it returns the listener node stored at +68 to the free list and
 * sets +68 to -1. The helper object_activate (ROM 0x800D52D4) does the
 * release under the command lock 0x80142728.
 *
 * ROM: 0x800D5374 (328 bytes)
 */
#include "pp_rt.h"

static void pp_object_activate(u32 arg0);
void pp_snd_listeners_free(void);

/* Returns a listener node to the free list 0x80146170, unlinking it from the listener list 0x80146188 first if it is live (ROM 0x800D52D4). */
static
void pp_object_activate(u32 arg0)
{
    {
        if (arg0 == (u32)-1)
            {
                return;
            }
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        pp_call_v(0x800D52CCu, "i", "node_hook_noop", 1, pp_ai(arg0));
        if (pp_ld_s8(arg0 + 9 * 1u) != 0)
            {
                pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146188u), pp_ai(arg0));
                pp_st_s8(arg0 + 9 * 1u, 0);
            }
        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80146170u), pp_ai(arg0), pp_ai(pp_ld_u32(0x80146170u + 8 /*List.head*/)));
        pp_st_s8(arg0 + 8 * 1u, 1);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
    }
}

void pp_snd_listeners_free(void)
{
    {
        s32 i;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                pp_object_activate((u32)pp_ld_s32(0x8014A118u + (u32)i * 76u + 68 /*Entry.object*/));
                pp_st_s32(0x8014A118u + (u32)i * 76u + 68 /*Entry.object*/, -1);
            }
    }
}

PPRet pp_thunk_snd_listeners_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listeners_free();
    return r;
}
const PPPortInfo pp_info_snd_listeners_free = { "snd_listeners_free", 0x800D5374u, "", 'v', 32, pp_thunk_snd_listeners_free, 'g' };
