/*
 * snd_cmd_alloc — takes a free command block from the sound command pool.
 *
 * snd_cmd_pool holds 128 blocks; a block is free when its `used` flag is 0. The first free block is marked busy, its id is set to -1 (the
 * marker that tells the sound thread a message is a command and not a scheduler tick), and it is returned. Returns NULL when all are busy.
 * The sound thread clears the busy flag once it has executed the command.
 *
 * ROM: 0x80091B00 (168 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
/* length of a native array (declared in game/native/types.h) */
#define MX_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))

SndCmdSlot *pp_snd_cmd_alloc(void);

/* First free block of the command pool, marked busy; NULL when all 128 are busy. */
SndCmdSlot *pp_snd_cmd_alloc(void)
{
    s32 i;
    for (i = 0; i < MX_COUNT(snd_cmd_pool); i++) {
        if (NAT_AT(snd_cmd_pool, i).used == 0) {
            snd_cmd_pool[i].used = 1;
            snd_cmd_pool[i].id = -1;
            return &snd_cmd_pool[i];
        }
    }
    return NULL;
}
