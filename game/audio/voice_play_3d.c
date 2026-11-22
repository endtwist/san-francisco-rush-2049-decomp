/*
 * voice_play_3d — starts a positioned (3D) voice and returns its handle.
 *
 * Returns -1 if the voice-manager buffer is not set up or no voice entity is free. Otherwise, under the sound lock (0x80142728): takes an entity
 * (voice_entity_alloc) and stores the position (3 floats at pos), the volume and two pan values clamped to 0..1; takes a command from the pool
 * (kind 2, carrying value) and a sound node (index, other, mode, the sound code from the table arr_8011F5CC); links node and entity; the node's
 * tag is the handle returned and also stored in the entity. After unlocking, posts the command to the sound thread queue 0x801427A8, then locks
 * again and inserts the entity into the active list if it was not already active. The a1 and a3 arguments are not used.
 * Static helper copies: snd_node_alloc (ROM 0x80092278: takes a node from the free list, stamps a new generation into its handle, defaults its
 * fields and moves it to the wait list), list_remove (ROM 0x8009211C) and list_insert_before (ROM 0x80091FBC), the generic list routines.
 *
 * ROM: 0x800AED64 (636 bytes)
 * Native: the lists of this file (the node free list, the node wait list, the active entity list) are all initialised doubly linked and direct
 * (indirect 0, doubly 1: list_head_init / list_init in boot_gfx.c and snd_listener_voice_pools_init.c; nothing changes the flag bytes), so the list
 * helpers have the direct doubly-linked cases only and fault on a list with other flags. The head, tail and entity-prev words of the model are
 * address words: node_at / entity_at turn them into the heap objects (nat_obj_at) and back. The wait list's head is the word `list2`, the entity
 * list's count the member added to the model for it.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"

s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
#undef voice_entity_alloc   /* the native functions are called directly */
#undef snd_cmd_alloc
heap_800C84FC_2816 *pp_voice_entity_alloc(void);
SndCmdSlot *pp_snd_cmd_alloc(void);

typedef heap_800992AC_5440 SndNode;
typedef heap_800C84FC_2816 VoiceEntity;

enum { KIND_NODE, KIND_ENTITY };

/* the header words of a list of the model and the kind of its elements */
typedef struct ListRef {
    u8 *indirect;
    u8 *doubly;
    u32 *count;
    u32 *head;
    u32 *tail;
    int kind;
} ListRef;

static SndNode *node_at(u32 address)
{
    return address ? (SndNode *)nat_obj_at(NAT_SID_heap_800992AC_5440, address) : NULL;
}

static VoiceEntity *entity_at(u32 address)
{
    return address ? (VoiceEntity *)nat_obj_at(NAT_SID_heap_800C84FC_2816, address) : NULL;
}

static void *elem_at(int kind, u32 address)
{
    return kind == KIND_NODE ? (void *)node_at(address) : (void *)entity_at(address);
}

static void *link_next(int kind, void *o)
{
    return kind == KIND_NODE ? (void *)((SndNode *)o)->next_node : (void *)((VoiceEntity *)o)->next;
}

static void *link_prev(int kind, void *o)
{
    return kind == KIND_NODE ? (void *)((SndNode *)o)->prev_node : (void *)entity_at(((VoiceEntity *)o)->prev);
}

static void set_next(int kind, void *o, void *v)
{
    if (kind == KIND_NODE)
        ((SndNode *)o)->next_node = (SndNode *)v;
    else
        ((VoiceEntity *)o)->next = (VoiceEntity *)v;
}

static void set_prev(int kind, void *o, void *v)
{
    if (kind == KIND_NODE)
        ((SndNode *)o)->prev_node = (SndNode *)v;
    else
        ((VoiceEntity *)o)->prev = nat_map_n64(v);
}

static void list_check(const ListRef *l)
{
    if (*l->indirect != 0 || *l->doubly != 1)
        pp_fault("list is not direct and doubly linked", ((u32)*l->indirect << 8) | *l->doubly);
}

/* ll_remove: unlinks object from list (a null object is ignored) */
static void ll_remove(const ListRef *l, void *object)
{
    void *next, *prev;

    if (object == NULL)
        return;
    list_check(l);
    next = link_next(l->kind, object);
    prev = link_prev(l->kind, object);
    if (next)
        set_prev(l->kind, next, prev);
    else
        *l->tail = nat_map_n64(prev);
    if (prev)
        set_next(l->kind, prev, next);
    else
        *l->head = nat_map_n64(next);
    *l->count = *l->count - 1;
}

/* ll_insert_before: links object into list before `before` (null: at the tail) */
static void ll_insert_before(const ListRef *l, void *object, void *before)
{
    if (object == NULL)
        return;
    list_check(l);
    if (before) {
        void *prev = link_prev(l->kind, before);

        if (prev)
            set_next(l->kind, prev, object);
        else
            *l->head = nat_map_n64(object);
        set_prev(l->kind, object, prev);
        set_prev(l->kind, before, object);
    } else {
        void *tail = elem_at(l->kind, *l->tail);

        set_prev(l->kind, object, tail);
        if (tail)
            set_next(l->kind, tail, object);
        else
            *l->head = nat_map_n64(object);
        *l->tail = nat_map_n64(object);
    }
    set_next(l->kind, object, before);
    *l->count = *l->count + 1;
}

static ListRef free_list(void)
{
    ListRef l = { &snd_free_list.indirect, &snd_free_list.doubly, &snd_free_list.count, &snd_free_list.head, &snd_free_list.tail, KIND_NODE };
    return l;
}

static ListRef wait_list(void)
{
    ListRef l = { &snd_wait_list.indirect, &snd_wait_list.doubly, &snd_wait_list.count, &list2, &snd_wait_list.tail, KIND_NODE };
    return l;
}

static ListRef active_list(void)
{
    ListRef l = { &voice_entity_active_list.indirect, &voice_entity_active_list.doubly, &voice_entity_active_list.count,
                  &voice_entity_active_list.head, &voice_entity_active_list.tail, KIND_ENTITY };
    return l;
}

/* takes a node from the free list, stamps a new generation into its handle, defaults its fields and moves it to the wait list */
static SndNode *snd_node_alloc(void)
{
    ListRef free_l = free_list();
    ListRef wait_l = wait_list();
    SndNode *node = node_at(snd_free_list.head);

    node->tag = ((u32)snd_handle_80110254.source_serial << ((u32)snd_handle.serial_shift & 31)) | (node->tag & (u32)snd_handle.index_mask);
    if (snd_handle_80110254.source_serial >= (~(u32)snd_handle.index_mask >> (((u32)snd_handle.serial_shift + 1) & 31)))
        snd_handle_80110254.source_serial = 1;
    else
        snd_handle_80110254.source_serial = snd_handle_80110254.source_serial + 1;
    node->camera = NULL;
    node->pos_x = 0.0f;
    node->pos_y = 0.0f;
    node->pos_z = 0.0f;
    node->start = -1.0f;
    node->pos_w = 1.0f;
    ll_remove(&free_l, node);
    ll_insert_before(&wait_l, node, node_at(list2));
    node->owner_list = nat_map_n64(&snd_wait_list);
    return node;
}

s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode)
{
    VoiceEntity *cam;
    SndCmdSlot *object;
    SndNode *node;
    u32 result;
    ListRef active_l = active_list();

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
    cam->x_c = pos[0];
    cam->y_10 = pos[1];
    cam->z = pos[2];
    cam->volume = volume;
    cam->x_1c = x < 0.0f ? 0.0f : (1.0f < x ? 1.0f : x);
    cam->y_20 = y < 0.0f ? 0.0f : (1.0f < y ? 1.0f : y);
    cam->f36 = 1.0f;
    object = pp_snd_cmd_alloc();
    object->kind = 2;
    object->value = value;
    node = snd_node_alloc();
    object->node = node;
    node->mode = 1;
    node->unk_34 = index;
    node->unk_38 = other;
    node->unk_1b = mode;
    node->state_s32 = 1;
    node->unk_18_u8 = 0;
    node->msg_count = 1;
    node->looped = (s8)NAT_AT(arr_8011F5CC, index);
    object->f8 = 0.0f;
    object->f12 = 0.0f;
    object->f16 = -2.0f;
    node->camera = cam;
    result = cam->tag = node->tag;
    nat_snd_lock_give();
    nat_snd_cmd_send(object);
    nat_snd_lock_take();
    if (cam->active == 0) {
        ll_insert_before(&active_l, cam, entity_at(voice_entity_active_list.head));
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
