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
#include "state.h"
#include "rom_calls.h"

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
        rom_osRecvMesg(0x80142728u, 0, 1);
        node_hook_noop(arg0);
        if (pp_ld_s8(arg0 + 9 * 1u) != 0)
            {
                list_remove(0x80146188u, arg0);
                pp_st_s8(arg0 + 9 * 1u, 0);
            }
        list_insert_before(0x80146170u, arg0, pp_ld_u32(0x80146170u + 8 /*List.head*/));
        pp_st_s8(arg0 + 8 * 1u, 1);
        rom_osSendMesg(0x80142728u, 0, 0);
    }
}

void pp_snd_listeners_free(void)
{
    {
        s32 i;
        for (i = 0; i < LD(g_num_humans); i++)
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
