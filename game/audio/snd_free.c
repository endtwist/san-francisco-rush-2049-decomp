/*
 * snd_free — posts sound command 6 (free sound) for a sound handle.
 *
 * Under the sound command lock it looks the handle up (snd_handle_lookup);
 * if it is live it allocates a command block with opcode 6 and the node at +4,
 * and increments the node's pending-command count (+26). After releasing the
 * lock the block is sent to the sound thread's command queue. A stale or -1
 * handle posts nothing.
 *
 * ROM: 0x80091C04 (160 bytes)
 * Native: snd_handle_lookup and snd_cmd_alloc are called directly; the command names its node in its payload word (nat_sndcmd.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_sndcmd.h"

void pp_snd_free(s32 h);
heap_800992AC_5440 *pp_snd_handle_lookup(s32 h);   /* audio/snd_handle_lookup.c */
SndCmdSlot *pp_snd_cmd_alloc(void);                /* audio/snd_cmd_alloc.c */

void pp_snd_free(s32 h)
{
    SndCmdSlot *m = NULL;
    heap_800992AC_5440 *node;
    nat_lock_take(NAT_LOCK_SOUND);
    node = pp_snd_handle_lookup(h);
    if (node != NULL) {
        m = pp_snd_cmd_alloc();
        m->kind = 6;
        snd_cmd_set_node(m, node);
        node->msg_count = (u8)(node->msg_count + 1);
    }
    nat_lock_give(NAT_LOCK_SOUND);
    if (m != NULL)
        nat_snd_cmd_send(m);
}

PPRet pp_thunk_snd_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_free((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_free = { "snd_free", 0x80091C04u, "i", 'v', 32, pp_thunk_snd_free, 'g' };
