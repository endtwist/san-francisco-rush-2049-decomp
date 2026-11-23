/*
 * sound_cmd_thread — main loop of the game-side sound command thread.
 *
 * Creates the message queue of the thread (NAT_Q_SND_CMD, 128 slots) and
 * registers it as a client of the scheduler (nat_sched_add_client). It
 * then loops forever, receiving one message at a time. A scheduler retrace
 * message (s16 type 1) runs the per-frame sound_frame_update. Anything else is
 * a command block from snd_cmd_alloc: the thread takes the sound command lock
 * (NAT_LOCK_SOUND), runs the handler for the opcode (u8 at +2; operands from +4),
 * clears the block's busy byte (+3) and gives the lock back.
 *
 * Opcodes (cur_song is 0x80110240; sound nodes: +0 next, +0x10 state, +0x18
 * paused, +0x1A pending-command count, +0x24/+0x28/+0x2C/+0x30 parameters,
 * +0x3C voice handle; new sounds wait in list 0x80144C50 and move to the
 * playing list 0x80144020 when their voice starts):
 *    0  start song +4, if none is playing and it differs: pp_music_start(song, s8 +8)
 *    1  stop the current song, if any
 *    2  start sound +0x14 (see snd_play for the duplicate handling in +4)
 *    3  start the voice of sound +4 and move it to the playing list
 *    4  update the parameters of sound +0x14 (values at +4..+0x10, -2.0 = keep)
 *    5  stop sound +4
 *    6  free sound +4
 *    7  stop everything and free both sound lists
 *    8  pause all sounds
 *    9  resume all sounds
 *   10  pp_snd_master_volume_set(+4, +8 * 1000.0, s8 +0xC, s8 +0xD)
 *   11  0x800954A8(s8 +4)
 *  >=12 nothing
 *
 * musyx_sound_cmd_handle runs the body for one received message, so a host
 * driver can handle messages one at a time without running the loop.
 *
 * ROM: 0x800992AC (2180 bytes)
 * dc-park: yes   (a thread main that never returns: a case ends at the first blocking osRecvMesg the recorded call log has no answer for)
 * Native: a command block is a SndCmdSlot of the command pool (the thread's message is a pointer to it; the scheduler's retrace message is a
 * NatSchedMsg whose first s16 is the kind, as the command's id is -1), a sound is a heap record (heap_800992AC_5440, SndNode) reached through the
 * command's node member or through the node address in its +4 word, the sound lists are the head words of the model (snd_playing_list.head, list2),
 * the event list a chain of heap_800992AC_384 records. The voice, music and sound-node callees are direct calls in the original's order; the lists are the
 * game's list_remove / list_insert_before as the direct-list helpers of nat_sndnode.h on the head and tail words of the model (the node's owner word names its list). The scheduler client record is a static of the thread function (it lives as long as the thread; the queue and the thread
 * are platform handles, nat_queues.h); the function never returns. Opcode 4 carries four floats in the words at +4, +8, +0xC and +0x10
 * (value, f8, f12, f16); the s8 operands of opcodes 0 and 11 are the top byte of the u32 at +8 / +4 (the game reads the big-endian word).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bits.h"
#include "native/nat_buf.h"
#include "native/nat_locks.h"
#include "native/nat_queues.h"
#include "native/nat_sndnode.h"
void pp_voice_request_stop(s32 handle);
s32 pp_voice_request_start(s32 resource, f32 value, f32 stream);
void pp_voice_request_doppler_set(s32 handle, f32 value);
void pp_voice_request_surround_pan_set(s32 handle, f32 value);
void pp_voice_request_volume_set(s32 handle, f32 value);
void pp_voices_stop_all(void);
void pp_music_stop(void);
void pp_snd_cmd_music_fade_handle(s32 value);
void pp_sound_frame_update(void);
void pp_voice_request_pan_set(s32 handle, f32 pan);
void pp_snd_master_volume_set(f32 value, u16 channel, s32 first, s32 second);
void pp_music_start(s32 arg0, s32 arg1);

#define LISTBLK    0x80144020u          /* the playing list's header (in the ROM the thread's frame pointer; head at +8) */
#define SND_WAIT_LIST_ADDRESS 0x80144C50u   /* the waiting list's header: a node's owner word names the list it is on */
#define SND_FREE_LIST_ADDRESS 0x80143FF8u   /* the free list's header */
#define UNCHANGED  (-2.0f)

void pp_snd_node_free(SndNode *effect);
void pp_snd_node_requeue_state3(SndNode *n);   /* audio/snd_node_requeue_state3.c */

static void dispatch(const SndCmdSlot *cmd);
void musyx_sound_cmd_handle(OSMesg msg);
void pp_sound_cmd_thread(void *arg);

static SndNode *node_at(u32 address)
{
    return snd_node_at(address);
}

/* unlinks the node from the sound list its owner word names (the playing, waiting or free list: all direct and doubly linked) */
static void owner_list_remove(SndNode *node)
{
    switch (node->owner_list) {
    case LISTBLK:
        snd_list_remove(listblk, snd_playing_list.doubly, &snd_playing_list.count, &snd_playing_list.head, &snd_playing_list.tail, node);
        break;
    case SND_WAIT_LIST_ADDRESS:
        snd_list_remove(snd_wait_list.indirect, snd_wait_list.doubly, &snd_wait_list.count, &list2, &snd_wait_list.tail, node);
        break;
    case SND_FREE_LIST_ADDRESS:
        snd_list_remove(snd_free_list.indirect, snd_free_list.doubly, &snd_free_list.count, &snd_free_list.head, &snd_free_list.tail, node);
        break;
    default:
        pp_fault("sound command: node owner is no sound list", node->owner_list);
    }
}

/* Receives the messages of the sound command queue for ever: a scheduler retrace message runs the frame update, a command block its handler. */
void pp_sound_cmd_thread(void *arg)
{
    static OSScClient client;   /* the thread's scheduler client record */
    OSMesg message = NULL;

    (void)arg;
    nat_queue_create(NAT_Q_SND_CMD);
    nat_sched_add_client(&client, nat_queue(NAT_Q_SND_CMD));
    for (;;) {
        osRecvMesg(nat_queue(NAT_Q_SND_CMD), &message, OS_MESG_BLOCK);
        musyx_sound_cmd_handle(message);
    }
}

/* The loop body for one received message: a retrace message (s16 type 1) runs the per-frame update, anything else is a command block that
 * runs under the command lock and is then released (busy byte cleared). The host driver in audio_thread.c (gc_sound_cmd_step) runs exactly
 * this per message. A NULL message (the command pool was exhausted when it was posted) has no command to run. */
void musyx_sound_cmd_handle(OSMesg msg)
{
    SndCmdSlot *cmd;

    if (msg == NULL)
        return;
    if (((const NatSchedMsg *)msg)->type == NAT_SCHED_MSG_RETRACE) {
        pp_sound_frame_update();
        return;
    }
    nat_lock_take(NAT_LOCK_SOUND);
    cmd = (SndCmdSlot *)msg;
    dispatch(cmd);
    cmd->used = 0;
    nat_lock_give(NAT_LOCK_SOUND);
}

/* ---- the command handlers (dispatch and the opcode bodies) ---- */
static void effect_setup(SndNode *node)
{
    pp_snd_node_free(node);
}

/* the two match loops of opcode 2: a node of the list starting at `node` other than `obj`, with the state test `want` (0: any nonzero state,
 * 1: state == 1) and equal keys +0x34 / +0x38 / +0x14 */
static SndNode *find_match(SndNode *node, const SndNode *obj, int want1)
{
    for (; node != NULL; node = node->next_node) {
        if (node != obj) {
            u32 st = node->state_u32;

            if ((want1 ? st == 1 : st != 0) && obj->unk_34 == node->unk_34 && obj->unk_38 == node->unk_38 && obj->unk_14 == node->unk_14)
                return node;
        }
    }
    return NULL;
}

/* opcode 2: starts the sound of the command (its keys decide how a sound that is already started with the same keys is treated) */
static void op_start_sound(const SndCmdSlot *cmd)
{
    SndNode *node = cmd->node;
    SndNode *match = NULL;
    u32 mode = cmd->value;
    f32 f0;

    node->msg_count = (u8)(node->msg_count - 1);
    if (node->state_u32 == 0) {
        effect_setup(node);
        return;
    }
    node->pos_x = cmd->f8;
    node->pos_y = cmd->f12;
    node->pos_z = 0.0f;
    node->pos_w = 1.0f;
    if (mode != 0) {
        match = node_at(snd_playing_list.head);
        if (match != NULL)
            match = find_match(match, node, 0);
        if (match == NULL) {
            match = node_at(list2);
            if (match != NULL)
                match = find_match(match, node, 1);
        }
        if (match != NULL) {
            u32 state = match->state_u32;

            if (state == 2 || state == 1) {
                if (mode == 2) {
                    effect_setup(node);
                    if (match->state_u32 == 1)
                        match->start = -1.0f;
                    return;
                }
                if (state == 2)
                    pp_voice_request_stop(match->voice_handle);
            }
            effect_setup(match);
        }
    }
    f0 = cmd->f16;
    if (f0 == UNCHANGED)
        node->pos_z = 0.0f;
    else
        node->pos_z = f0;
    node->state_u32 = 3;
}

/* opcode 3: starts the voice of the sound the command names and moves the sound to the playing list */
static void op_voice_start(const SndCmdSlot *cmd)
{
    SndNode *node = node_at(cmd->value);
    f32 f0;

    node->msg_count = (u8)(node->msg_count - 1);
    if (node->state_u32 == 0) {
        effect_setup(node);
        return;
    }
    node->voice_handle = pp_voice_request_start(node->unk_34, node->pos_x, node->pos_y);
    if (node->voice_handle == 0xFFFFFFFFu)
        return;
    owner_list_remove(node);
    snd_list_insert_before(listblk, snd_playing_list.doubly, &snd_playing_list.count, &snd_playing_list.head, &snd_playing_list.tail, node,
                           node_at(snd_playing_list.head));
    node->owner_list = LISTBLK;
    f0 = node->pos_z;
    if (!(0.0f == f0))
        pp_voice_request_surround_pan_set(node->voice_handle, f0);
    f0 = node->pos_w;
    if (!(1.0f == f0))
        pp_voice_request_doppler_set(node->voice_handle, f0);
    node->state_u32 = 2;
    node->start = clock;
}

/* opcode 4: updates the parameters of a sound (a value of -2.0 keeps the old one); a playing sound's voice gets them as requests */
static void op_update_sound(const SndCmdSlot *cmd)
{
    SndNode *node = cmd->node;
    u32 state;
    f32 f0;

    node->msg_count = (u8)(node->msg_count - 1);
    state = node->state_u32;
    if (state == 0) {
        effect_setup(node);
        return;
    }
    f0 = nat_bits_f32(cmd->value);
    if (!(UNCHANGED == f0)) {
        if (state == 2)
            pp_voice_request_volume_set(node->voice_handle, f0);
        node->pos_x = f0;
    }
    f0 = cmd->f8;
    if (!(UNCHANGED == f0)) {
        if (node->state_u32 == 2)
            pp_voice_request_pan_set(node->voice_handle, nat_f32_bits(f0));
        node->pos_y = f0;
    }
    f0 = cmd->f12;
    if (!(UNCHANGED == f0)) {
        if (node->state_u32 == 2)
            pp_voice_request_surround_pan_set(node->voice_handle, f0);
        node->pos_z = f0;
    }
    f0 = cmd->f16;
    if (UNCHANGED == f0)
        return;
    if (node->state_u32 == 2 && node->unk_18_s8 == 0)
        pp_voice_request_doppler_set(node->voice_handle, f0);
    node->pos_w = f0;
}

/* opcode 5: stops a sound (a looping one waits again, the others are released) */
static void op_stop_sound(const SndCmdSlot *cmd)
{
    SndNode *node = node_at(cmd->value);

    node->msg_count = (u8)(node->msg_count - 1);
    if (node->state_u32 == 0) {
        effect_setup(node);
        return;
    }
    pp_voice_request_stop(node->voice_handle);
    if (node->looped != 0)
        pp_snd_node_requeue_state3(node);
    else
        effect_setup(node);
}

/* opcode 6: releases a sound, stopping its voice first when it plays */
static void op_free_sound(const SndCmdSlot *cmd)
{
    SndNode *node = node_at(cmd->value);
    u32 state;

    node->msg_count = (u8)(node->msg_count - 1);
    state = node->state_u32;
    if (state == 0) {
        effect_setup(node);
        return;
    }
    if (state == 2)
        pp_voice_request_stop(node->voice_handle);
    effect_setup(node);
}

static void free_list(SndNode *node)
{
    while (node != NULL) {
        SndNode *next = node->next_node;

        effect_setup(node);
        node = next;
    }
}

/* opcode 7: flags every event, stops all voices and releases both sound lists */
static void op_stop_all(void)
{
    heap_800992AC_384 *event;

    for (event = event_list.head ? (heap_800992AC_384 *)nat_obj_at(NAT_SID_heap_800992AC_384, event_list.head) : NULL; event != NULL; event = event->link_next)
        event->flag14 = 1;
    pp_voices_stop_all();
    free_list(node_at(snd_playing_list.head));
    free_list(node_at(list2));
}

/* opcode 8: pauses every sound (a playing one silences its doppler request) */
static void op_pause_all(void)
{
    SndNode *node;
    SndNode *next;

    for (node = node_at(snd_playing_list.head); node != NULL; node = next) {
        u32 state = node->state_u32;

        next = node->next_node;
        if (state == 2)
            pp_voice_request_doppler_set(node->voice_handle, 0.0f);
        node->unk_18_u8 = 1;
    }
    for (node = node_at(list2); node != NULL; node = next) {
        next = node->next_node;
        node->unk_18_u8 = 1;
    }
}

/* opcode 9: resumes every sound (a playing one that was paused gets its doppler request back) */
static void op_resume_all(void)
{
    SndNode *node;
    SndNode *next;

    for (node = node_at(snd_playing_list.head); node != NULL; node = next) {
        s8 paused = node->unk_18_s8;

        next = node->next_node;
        if (paused != 0 && node->state_u32 == 2) {
            node->unk_18_u8 = 0;
            pp_voice_request_doppler_set(node->voice_handle, node->pos_w);
        }
    }
    for (node = node_at(list2); node != NULL; node = next) {
        next = node->next_node;
        node->unk_18_u8 = 0;
    }
}

/* one command (the body between the lock receive and the lock send) */
static void dispatch(const SndCmdSlot *cmd)
{
    switch (cmd->kind) {
    case 0:
        if (cur_song == cmd->value || (s32)cur_song >= 0)
            break;
        cur_song = cmd->value;
        pp_music_start(cmd->value, (s32)(s8)(cmd->arg08 >> 24));
        break;
    case 1:
        if ((s32)cur_song < 0)
            break;
        pp_music_stop();
        cur_song = 0xFFFFFFFFu;
        break;
    case 2:
        op_start_sound(cmd);
        break;
    case 3:
        op_voice_start(cmd);
        break;
    case 4:
        op_update_sound(cmd);
        break;
    case 5:
        op_stop_sound(cmd);
        break;
    case 6:
        op_free_sound(cmd);
        break;
    case 7:
        op_stop_all();
        break;
    case 8:
        op_pause_all();
        break;
    case 9:
        op_resume_all();
        break;
    case 10: {
        f32 ms = cmd->f8 * 1000.0f;

        pp_snd_master_volume_set(nat_bits_f32(cmd->value), pp_f2i_u32(ms), (s32)cmd->byte0C, (s32)cmd->byte0D);
        break;
    }
    case 11:
        pp_snd_cmd_music_fade_handle((s32)(s8)(cmd->value >> 24));
        break;
    default:
        break;
    }
}

PPRet pp_thunk_sound_cmd_thread(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* thunk-side glue (it goes with the switch to native state): the sound a command slot names is a heap record the image import does not make */
    for (u32 i = 0; i < 128; i++) {
        SndCmdSlot *slot = &arr_80142DD8[i];

        if (slot->node != NULL && nat_obj_n64(slot->node) == 0)
            slot->node = (SndNode *)nat_obj_at(NAT_SID_heap_800992AC_5440, nat_map_n64(slot->node));
    }
    pp_sound_cmd_thread(NULL);
    return r;
}
const PPPortInfo pp_info_sound_cmd_thread = { "sound_cmd_thread", 0x800992ACu, "i", 'v', 32, pp_thunk_sound_cmd_thread, 'o' };
