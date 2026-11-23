/*
 * voice_play_3d — starts a positioned (3D) voice and returns its handle.
 *
 * Returns -1 if the voice-manager buffer is not set up or no voice entity is free. Otherwise, under the sound command lock: takes an entity
 * (voice_entity_alloc) and stores the position (3 floats at pos), the volume and two pan values clamped to 0..1; takes a command from the pool
 * (kind 2, carrying value) and a sound node (index, other, mode, the sound code from the table sound_looped_flags); links node and entity; the node's
 * tag is the handle returned and also stored in the entity. After unlocking, posts the command to the sound thread queue, then locks
 * again and inserts the entity into the active list if it was not already active. The a1 and a3 arguments are not used.
 * snd_node_alloc (takes a node from the free list, stamps a new generation into its handle, defaults its fields and moves it to
 * the wait list) and voice_entity_alloc are called directly.
 *
 * ROM: 0x800AED64 (636 bytes)
 * Native: the active entity list is the typed list voice_entity_active_list (head and tail are voice entities) and the entity is linked in with the
 * game's list routine (list_insert_before).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
#include "native/nat_sndnode.h"
#include "rom_calls.h"

s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
VoiceEntity *pp_voice_entity_alloc(void);   /* audio/voice_entity_alloc.c */
SndCmdSlot *pp_snd_cmd_alloc(void);         /* audio/snd_cmd_alloc.c */

s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode)
{
    VoiceEntity *cam;
    SndCmdSlot *object;
    SndNode *node;
    u32 result;

    (void)a1;
    (void)a3;
    if (snd_buffers.voice_manager == 0)
        return -1;
    nat_snd_lock_take();
    cam = pp_voice_entity_alloc();
    if (cam == NULL) {
        nat_snd_lock_give();
        return -1;
    }
    cam->x = pos[0];
    cam->y = pos[1];
    cam->z = pos[2];
    cam->volume = volume;
    cam->gain_near = x < 0.0f ? 0.0f : (1.0f < x ? 1.0f : x);
    cam->gain_far = y < 0.0f ? 0.0f : (1.0f < y ? 1.0f : y);
    cam->f36 = 1.0f;
    object = pp_snd_cmd_alloc();
    object->kind = 2;
    object->value = value;
    node = pp_snd_node_alloc();
    object->node = node;
    node->mode = 1;
    node->sound_index = index;
    node->owner_slot = other;
    node->base_priority = mode;
    node->state_s32 = 1;
    node->paused_u8 = 0;
    node->msg_count = 1;
    node->looped = (s8)NAT_AT(sound_looped_flags, index);
    object->f8 = 0.0f;
    object->f12 = 0.0f;
    object->f16 = -2.0f;
    node->camera = cam;
    result = cam->tag = node->tag;
    nat_snd_lock_give();
    nat_snd_cmd_send(object);
    nat_snd_lock_take();
    if (cam->active == 0) {
        pp_list_insert_before((NatList *)&voice_entity_active_list, cam, voice_entity_active_list.head);
        cam->queued = 1;
    }
    nat_snd_lock_give();
    return (s32)result;
}

PPRet pp_thunk_voice_play_3d(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        f32 pos[3];

        pos[0] = nt_rdf(a[0].v.i);
        pos[1] = nt_rdf(a[0].v.i + 4);
        pos[2] = nt_rdf(a[0].v.i + 8);
        r.i = (u32)pp_voice_play_3d(pos, a[1].v.i, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.i, a[7].v.i, a[8].v.i, (u8)a[9].v.i);
    }
    return r;
}
const PPPortInfo pp_info_voice_play_3d = { "voice_play_3d", 0x800AED64u, "iiffffiiii", 'i', 32, pp_thunk_voice_play_3d, 'g' };
