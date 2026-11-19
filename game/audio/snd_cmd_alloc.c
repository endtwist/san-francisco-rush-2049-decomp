/*
 * snd_cmd_alloc — takes a free command block from the sound command pool.
 *
 * The pool is 128 blocks of 24 bytes at 0x80142DD8; a block is free when its
 * byte +3 is 0. The first free block is marked busy (+3 = 1), its s16 +0 is set
 * to -1 (the marker that tells the sound thread a message is a command and not a
 * scheduler tick), and its address is returned. Returns 0 when all are busy.
 * The sound thread clears the busy byte once it has executed the command.
 *
 * ROM: 0x80091B00 (168 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
/* length of a native array (declared in game/native/types.h) */
#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))

SndCmdSlot *pp_snd_cmd_alloc(void);

/* First free block of the command pool, marked busy; NULL when all 128 are busy. */
SndCmdSlot *pp_snd_cmd_alloc(void)
{
    s32 i;
    for (i = 0; i < MX_COUNT(arr_80142DD8); i++) {
        if (NAT_AT(arr_80142DD8, i).used == 0) {
            arr_80142DD8[i].used = 1;
            arr_80142DD8[i].id = -1;
            return &arr_80142DD8[i];
        }
    }
    return NULL;
}

PPRet pp_thunk_snd_cmd_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        SndCmdSlot *slot = pp_snd_cmd_alloc();
        r.i = slot ? nat_map_n64(slot) : 0;
    }
    return r;
}
const PPPortInfo pp_info_snd_cmd_alloc = { "snd_cmd_alloc", 0x80091B00u, "", 'i', 32, pp_thunk_snd_cmd_alloc, 'g' };
