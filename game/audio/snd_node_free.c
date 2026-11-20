/*
 * snd_node_free — returns a sound-source entity to its free list.
 *
 * Masks the entity's word at +12 with the u32 at 0x80146104 and clears +16. If
 * the word at +20 is 1 and an owner entity is stored at +64, the owner is taken
 * off list 0x801461E8 if its byte +9 is set (and that byte cleared), pushed on
 * the front of list 0x801461B0 with byte +8 = 1, and +64 is cleared. If the
 * byte at +26 is 0, the entity is unlinked from the list recorded at +8 and
 * pushed on the front of list 0x80143FF8, which is recorded there.
 *
 * list_insert_before and list_remove (static copies) are the game's list
 * primitives: lists have an indirect flag (byte 0), a doubly-linked flag (byte
 * 1), a count (+4), a head (+8) and a tail (+12). Insert places an object
 * before a given one, or appends it when none is given.
 *
 * ROM: 0x80095800 (184 bytes)
 * ROM: 0x80091FBC (352 bytes)  list_insert_before
 * ROM: 0x8009211C (348 bytes)  list_remove
 * Native: the sound nodes and the voice entities are heap records linked through their first two words (typed pointers; the prev word of
 * an entity is an address word of the model). The lists this function touches (the voice entity free and active lists and the sound
 * playing, waiting and free lists; the list a node is on is the address in its +8) are all initialised direct and doubly linked (list_head_init in
 * boot_gfx.c, snd_listener_voice_pools_init.c; nothing changes the flag bytes), so the static list copies have the direct cases (doubly and
 * singly linked) and fault on an indirect list (an object whose first word points to a separate link record has no native form) or on an
 * owner address that is none of the three sound lists. The head, tail and
 * entity-prev words of the model are address words: node_at / entity_at turn them into the heap objects (nat_obj_at) and back. The waiting
 * list's head is the word `list2`; the playing list's flag byte at +0 is not a member of the model (it is read as direct).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

typedef heap_800992AC_5440 SndNode;
typedef heap_800C84FC_2816 VoiceEntity;

void pp_snd_node_free(SndNode *effect);

enum { KIND_NODE, KIND_ENTITY };

/* the header words of a list of the model and the kind of its elements; indirect is NULL where the model has no member for the flag */
typedef struct ListRef {
    const u8 *indirect;
    const u8 *doubly;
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
    if (l->indirect != NULL && *l->indirect != 0)
        pp_fault("list is indirect", *l->indirect);
}

/* list_remove (static copy): unlinks object from list (a null object is ignored); a singly-linked list is scanned from its head for the
 * predecessor, and the count is decremented also when the scan does not find the object */
static void list_remove_obj(const ListRef *l, void *object)
{
    void *next, *prev;

    if (object == NULL)
        return;
    list_check(l);
    if (*l->doubly) {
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
    } else if (object == elem_at(l->kind, *l->head)) {
        *l->head = nat_map_n64(link_next(l->kind, object));
        if (*l->head == 0)
            *l->tail = 0;
    } else {
        void *current;
        void *header;

        for (current = elem_at(l->kind, *l->head); current != NULL; current = header) {
            header = link_next(l->kind, current);
            if (object == header) {
                set_next(l->kind, current, link_next(l->kind, object));
                if (link_next(l->kind, object) == NULL)
                    *l->tail = nat_map_n64(current);
                break;
            }
        }
    }
    *l->count = *l->count - 1;
}

/* list_insert_before (static copy): links object into list before `before` (null: at the tail); the object's own next word is written last,
 * so the predecessor scan of a singly-linked list sees its previous link when it continues after the splice */
static void list_insert_obj(const ListRef *l, void *object, void *before)
{
    if (object == NULL)
        return;
    list_check(l);
    if (before) {
        if (*l->doubly) {
            void *prev = link_prev(l->kind, before);

            if (prev)
                set_next(l->kind, prev, object);
            else
                *l->head = nat_map_n64(object);
            set_prev(l->kind, object, prev);
            set_prev(l->kind, before, object);
        } else if (before == elem_at(l->kind, *l->head)) {
            *l->head = nat_map_n64(object);
        } else {
            void *current = elem_at(l->kind, *l->head);

            while (current != NULL) {
                void *header = link_next(l->kind, current);

                if (before == header) {
                    set_next(l->kind, current, object);
                    header = object;
                }
                current = header;
            }
        }
    } else {
        void *tail = elem_at(l->kind, *l->tail);

        if (*l->doubly)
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

static ListRef node_free_list(void)
{
    ListRef l = { &snd_free_list.indirect, &snd_free_list.doubly, &snd_free_list.count, &snd_free_list.head, &snd_free_list.tail, KIND_NODE };
    return l;
}

static ListRef node_wait_list(void)
{
    ListRef l = { &snd_wait_list.indirect, &snd_wait_list.doubly, &snd_wait_list.count, &list2, &snd_wait_list.tail, KIND_NODE };
    return l;
}

static ListRef node_playing_list(void)
{
    ListRef l = { NULL, &snd_playing_list.doubly, &snd_playing_list.count, &snd_playing_list.head, &snd_playing_list.tail, KIND_NODE };
    return l;
}

static ListRef entity_free_list(void)
{
    ListRef l = { &voice_entity_free_list.indirect, &voice_entity_free_list.doubly, &voice_entity_free_list.count,
                  &voice_entity_free_list.head, &voice_entity_free_list.tail, KIND_ENTITY };
    return l;
}

static ListRef entity_active_list(void)
{
    ListRef l = { &voice_entity_active_list.indirect, &voice_entity_active_list.doubly, &voice_entity_active_list.count,
                  &voice_entity_active_list.head, &voice_entity_active_list.tail, KIND_ENTITY };
    return l;
}

/* the sound list the address in a node's owner word names (the playing list 0x80144020, the waiting list 0x80144C50, the free list 0x80143FF8) */
static ListRef node_list_at(u32 address)
{
    switch (address) {
    case 0x80144020u:
        return node_playing_list();
    case 0x80144C50u:
        return node_wait_list();
    case 0x80143FF8u:
        return node_free_list();
    default:
        pp_fault("snd_node_free: node owner is no sound list", address);
        return node_free_list();
    }
}

/* Releases a sound node: clears its state, gives its voice entity back to the entity free list (when the node is a started voice, mode 1)
 * and, when no command for it is pending, moves it from its list to the node free list. */
void pp_snd_node_free(SndNode *effect)
{
    effect->tag = effect->tag & (u32)snd_handle.index_mask;
    effect->state_s32 = 0;
    if (effect->mode == 1) {
        VoiceEntity *owner = effect->camera;

        if (owner != NULL) {
            ListRef entity_active = entity_active_list();
            ListRef entity_free = entity_free_list();

            if (owner->queued) {
                list_remove_obj(&entity_active, owner);
                owner->queued = 0;
            }
            list_insert_obj(&entity_free, owner, entity_at(voice_entity_free_list.head));
            owner->active = 1;
            effect->camera = NULL;
        }
    }
    if (!effect->msg_count) {
        ListRef from = node_list_at(effect->owner_list);
        ListRef node_free = node_free_list();

        list_remove_obj(&from, effect);
        list_insert_obj(&node_free, effect, node_at(snd_free_list.head));
        effect->owner_list = 0x80143FF8u;
    }
}

PPRet pp_thunk_snd_node_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_node_free(node_at(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_snd_node_free = { "snd_node_free", 0x80095800u, "i", 'v', 32, pp_thunk_snd_node_free, 'g' };
