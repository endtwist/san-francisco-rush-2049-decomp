/*
 * snd_play — starts a sound effect and returns its handle.
 *
 * Under the sound command lock it allocates a sound node (snd_node_alloc) and a command block with opcode 2 (start sound), then fills in the
 * node: sound_index and owner_slot are the two keys used to find a duplicate, base_priority (the `mode` argument) is what snd_priority_calc uses
 * as the base priority, the state is 1, and looped is copied from sound_looped_flags[index] (snd_looped.h). The command carries `value`; the sound thread uses it
 * to decide what happens if a sound with the same index and owner is already playing: 0 starts regardless, 1 stops the old one first, 2 drops
 * the new request. Volume is 1.0 and the second and third parameters 0.0 and -2.0. The block is sent to the sound thread's queue and the
 * node's handle (its tag) is returned.
 *
 * ROM: 0x80092360 (292 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "audio/snd_looped.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_sndnode.h"
#include <string.h>
SndCmdSlot * pp_snd_cmd_alloc(void);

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
    node->looped = snd_looped_flag(index);
    object->f8 = 1.0f;
    object->f12 = 0.0f;
    object->f16 = -2.0f;
    result = node->tag;
    nat_lock_give(NAT_LOCK_SOUND);
    nat_snd_cmd_send(object);
    return result;
}
