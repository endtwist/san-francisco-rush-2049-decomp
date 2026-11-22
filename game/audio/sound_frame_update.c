/*
 * sound_frame_update — per-frame update of the sound system.
 *
 * Runs on the sound command thread for every retrace message. When the s8 at
 * 0x8011023C is nonzero it calls sound_emitters_spatialize and sound_emitter_schedule,
 * then under the command lock 0x80142728 rebuilds the priority tree 0x80143F58:
 * every sound in the playing list 0x80144020 whose voice is no longer active is
 * released (snd_node_requeue_state3 if its byte +25 is set, snd_node_free
 * otherwise), and the rest are inserted with their snd_priority_calc result
 * stored at +28. The sounds of the waiting list 0x80144C50 are inserted
 * likewise, except that those with +25 clear lose 1.0 from their start time
 * (+32) each frame and are released once it is below -10.0. The tree is then
 * walked in order with snd_voice_rank_apply, and the stop and start commands
 * it queued (arrays 0x80143CF0 and 0x80143AE8) are sent to the queue
 * 0x801427A8. 0x80110278 holds the playing-list count; 0x8011027C and
 * 0x80110280 count the waiting sounds in state 1 and in other states. In every
 * case it finally calls voices_update under the lock.
 *
 * ROM: 0x80098FB8 (756 bytes)
 * Native: the sounds are heap records (heap_800992AC_5440) reached through the list head words of the model (nat_obj_at); the tree entries are
 * 12-byte records of the array behind snd_priority_tree.nodes (heap_800992AC_960). The rank counter the in-order walk increments is the word
 * of the frame the unconverted tree_walk takes by address (NAT_FRAME_SLOT): this function never reads it back. Everything else it does is
 * calls through the registry, in the original's order.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_locks.h"
#include "native/nat_bounds.h"
#include "nat_frame.h"
#include "rom_calls.h"
#undef snd_node_free         /* the native functions are called directly */
#undef snd_node_requeue_state3
#undef snd_priority_calc
#undef sound_emitters_spatialize
#undef sound_emitter_schedule
#undef voices_update
#undef tree_walk
s32 pp_voice_is_active(s32 id);
void pp_snd_node_free(heap_800992AC_5440 *effect);
void pp_snd_node_requeue_state3(heap_800992AC_5440 *n);   /* audio/snd_node_requeue_state3.c */
s32 pp_snd_priority_calc(heap_800992AC_5440 *record);
void pp_sound_emitters_spatialize(void);
void pp_sound_emitter_schedule(void);
void pp_voices_update(void);
typedef void (*TreeWalkFn)(heap_800992AC_960 *node, s32 index);
void pp_tree_walk(s32 arg0, heap_800992AC_960 *n, s32 *count, TreeWalkFn fn);
void pp_snd_voice_rank_apply(heap_800992AC_960 *v, s32 dist);

typedef heap_800992AC_5440 SndNode;

void pp_sound_frame_update(void);

static SndNode *node_at(u32 address)
{
    return address ? (SndNode *)nat_obj_at(NAT_SID_heap_800992AC_5440, address) : NULL;
}

/* posts the queued command block at `address` (0: no block) to the sound thread */
static void cmd_post(u32 address)
{
    nat_snd_cmd_send(address ? (const SndCmdSlot *)nat_map_host(address) : NULL);
}

/* Gives the sound its priority and files it in the priority tree: the next free 12-byte entry of the tree's array takes the sound. */
static void sound_tree_insert(SndNode *effect)
{
    heap_800992AC_960 *entry;

    effect->priority = pp_snd_priority_calc(effect);
    entry = (heap_800992AC_960 *)nat_obj_at(NAT_SID_heap_800992AC_960, snd_priority_tree.nodes + (u32)unk_80143F58.count * 12u);
    entry->sound = effect;
    tree_insert(nat_map_n64(&unk_80143F58), nat_map_n64(&snd_priority_tree_80143F60.root), nat_map_n64(entry));
}

/* One frame of the sound manager: rebuilds the priority tree from the playing and waiting sounds, ranks it (snd_voice_rank_apply queues the
 * stop and start commands), sends the queued commands and updates the voices. */
void pp_sound_frame_update(void)
{
    SndNode *effect;
    SndNode *next;
    s32 i;
    s32 rank;

    if (snd_manager.running) {
        pp_sound_emitters_spatialize();
        pp_sound_emitter_schedule();
        nat_snd_lock_take();
        snd_priority_tree_80143F60.root = 0;
        unk_80143F58.count = 0;
        snd_cmds.stop_count = 0;
        snd_cmds.start_count = 0;
        for (effect = node_at(snd_playing_list.head); effect != NULL; effect = next) {
            next = effect->next_node;
            if (!pp_voice_is_active(effect->voice_link)) {
                if (effect->looped)
                    pp_snd_node_requeue_state3(effect);
                else
                    pp_snd_node_free(effect);
            } else {
                sound_tree_insert(effect);
            }
        }
        snd_stats.playing_count = (s32)snd_playing_list.count;
        snd_stats.waiting_other_count = 0;
        snd_stats.waiting_state1_count = 0;
        for (effect = node_at(list2); effect != NULL; effect = next) {
            next = effect->next_node;
            if (!effect->looped) {
                effect->start = effect->start - 1.0f;
                if (effect->start < -1.0e1f) {
                    pp_snd_node_free(effect);
                    continue;
                }
            }
            if (effect->state_s32 == 1)
                snd_stats.waiting_state1_count = snd_stats.waiting_state1_count + 1;
            else
                snd_stats.waiting_other_count = snd_stats.waiting_other_count + 1;
            sound_tree_insert(effect);
        }
        rank = 0;
        pp_tree_walk(0, snd_priority_tree_80143F60.root != 0 ? (heap_800992AC_960 *)nat_obj_at(NAT_SID_heap_800992AC_960, snd_priority_tree_80143F60.root) : NULL, &rank, pp_snd_voice_rank_apply);
        nat_snd_lock_give();
        for (i = 0; i < snd_cmds.stop_count; i++)
            cmd_post(NAT_AT(arr_80143CF0, i));
        for (i = 0; i < snd_cmds.start_count; i++)
            cmd_post(NAT_AT(arr_80143AE8, i));
    }
    nat_snd_lock_take();
    pp_voices_update();
    nat_snd_lock_give();
}

PPRet pp_thunk_sound_frame_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_frame_update();
    return r;
}
const PPPortInfo pp_info_sound_frame_update = { "sound_frame_update", 0x80098FB8u, "", 'v', 32, pp_thunk_sound_frame_update, 'o' };
