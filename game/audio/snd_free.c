/*
 * snd_free — posts sound command 6 (free sound) for a sound handle.
 *
 * Under the command lock 0x80142728 it looks the handle up (snd_handle_lookup);
 * if it is live it allocates a command block with opcode 6 and the node at +4,
 * and increments the node's pending-command count (+26). After releasing the
 * lock the block is sent to the sound thread's queue 0x801427A8. A stale or -1
 * handle posts nothing.
 *
 * ROM: 0x80091C04 (160 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_snd.h"
#include "rom_calls.h"

#define NAT_COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))

void pp_snd_free(s32 h);

/* The live node of a handle, or NULL (the same lookup as snd_handle_lookup.c). */
static heap_800992AC_5440 *snd_node_find(s32 h)
{
    heap_800992AC_5440 *node;
    if (h == -1)
        return NULL;
    node = snd_node_slot((u32)(h & snd_handle.index_mask));
    if ((s32)node->tag != h)
        return NULL;
    return node;
}

/* First free block of the command pool, marked busy; NULL when all 128 are busy (the same as snd_cmd_alloc.c). */
static SndCmdSlot *snd_cmd_take(void)
{
    s32 i;
    for (i = 0; i < NAT_COUNT(arr_80142DD8); i++) {
        if (arr_80142DD8[i].used == 0) {
            arr_80142DD8[i].used = 1;
            arr_80142DD8[i].id = -1;
            return &arr_80142DD8[i];
        }
    }
    return NULL;
}

void pp_snd_free(s32 h)
{
    SndCmdSlot *m = NULL;
    heap_800992AC_5440 *node;
    rom_osRecvMesg(0x80142728u, 0, 1);
    node = snd_node_find(h);
    if (node != NULL) {
        m = snd_cmd_take();
        m->kind = 6;
        m->value = nat_map_n64(node);
        node->msg_count = (u8)(node->msg_count + 1);
    }
    rom_osSendMesg(0x80142728u, 0, 0);
    if (m != NULL)
        rom_osSendMesg(0x801427A8u, nat_map_n64(m), 0);
}

PPRet pp_thunk_snd_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_free((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_free = { "snd_free", 0x80091C04u, "i", 'v', 32, pp_thunk_snd_free, 'g' };
