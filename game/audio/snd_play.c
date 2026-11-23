/*
 * snd_play — starts a sound effect and returns its handle.
 *
 * Under the command lock 0x80142728 it allocates a sound node (snd_node_alloc)
 * and a command block with opcode 2 (start sound), then fills in the node: index
 * (+52) and other (+56) are the two keys used to find a duplicate, mode is the
 * byte at +27 that snd_priority_calc uses as the base priority, state is 1,
 * and the byte at +25 is copied from the per-sound table at 0x8011F5CC[index].
 * The command carries `value` at +4; the sound thread uses it to decide what
 * happens if a sound with the same index and other is already playing: 0 starts
 * regardless, 1 stops the old one first, 2 drops the new request. Volume is 1.0
 * and the second and third parameters 0.0 and -2.0. The block is sent to the
 * queue 0x801427A8 and the node's handle (its +12 tag) is returned.
 * Static helper copies: snd_node_alloc (ROM 0x80092278), list_remove (ROM 0x8009211C)
 * and list_insert_before (ROM 0x80091FBC), as native/nat_sndnode.h.
 *
 * ROM: 0x80092360 (292 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_sndnode.h"
#include "rom_calls.h"
SndCmdSlot * pp_snd_cmd_alloc(void);

u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode)
{
    SndCmdSlot *object;
    SndNode *node;
    u32 result;
    nat_lock_take(NAT_LOCK_SOUND);
    object = pp_snd_cmd_alloc();
    object->kind = 2;
    object->value = value;
    node = snd_node_alloc();
    object->node = node;
    node->mode = 0;
    node->sound_index = index;
    node->owner_slot = other;
    node->base_priority = mode;
    node->state_s32 = 1;
    node->paused_u8 = 0;
    node->msg_count = 1;
    node->looped = (s8)NAT_AT(sound_looped_flags, index);
    object->f8 = 1.0f;
    object->f12 = 0.0f;
    object->f16 = -2.0f;
    result = node->tag;
    nat_lock_give(NAT_LOCK_SOUND);
    nat_snd_cmd_send(object);
    return result;
}

PPRet pp_thunk_snd_play(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_play(a[0].v.i, a[1].v.i, a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_snd_play = { "snd_play", 0x80092360u, "iiii", 'i', 32, pp_thunk_snd_play, 'g' };
