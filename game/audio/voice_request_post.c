/*
 * voice_request_post — files a voice request node (kind 2 retires the entry).
 *
 * A node of kind 2 whose entry has flag byte 1 clear first moves every active
 * node for the same entry from the active list 0x80146160 to the free list
 * 0x80146138, clears the entry's flag byte 0 and handle, and puts itself on the
 * front of the free list. Any other node, and any kind-4 node, is put on the
 * front of the active list. The ROM takes the node in register s4 instead of
 * a0; list_remove and list_insert_before do the list work.
 *
 * Native: the request nodes link through next_link / prev_link (typed); the two lists are the active list (typed head and tail) and the free
 * list (head and tail address words of the model), both doubly linked and direct, so the list work is done here on the nodes.
 * voice_req_free_detach is the free list's removal the other request units use.
 *
 * ROM: 0x800953CC (212 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"

typedef heap_800A4CB8_1536 VoiceReq;

enum { LIST_FREE, LIST_ACTIVE };

/* The two request lists are doubly linked with direct elements (indirect clear, doubly set): the active list holds its head and tail as typed
 * pointers, the free list as the address words of the model. */
static void list_check(int which)
{
    u8 indirect = which == LIST_FREE ? voice_req_free_list.indirect : voice_req_active_list.indirect;
    u8 doubly = which == LIST_FREE ? voice_req_free_list.doubly : voice_req_active_list.doubly;

    if (indirect != 0 || doubly != 1)
        pp_fault("voice request list is not direct and doubly linked", ((u32)indirect << 8) | doubly);
}

static VoiceReq *list_head(int which)
{
    return which == LIST_FREE ? voice_req_node_at(voice_req_free_list.head) : voice_req_active_list.head;
}

static VoiceReq *list_tail(int which)
{
    return which == LIST_FREE ? voice_req_node_at(voice_req_free_list.tail) : voice_req_active_list.tail;
}

static void list_head_set(int which, VoiceReq *node)
{
    if (which == LIST_FREE)
        voice_req_free_list.head = node != NULL ? nat_map_n64(node) : 0;
    else
        voice_req_active_list.head = node;
}

static void list_tail_set(int which, VoiceReq *node)
{
    if (which == LIST_FREE)
        voice_req_free_list.tail = node != NULL ? nat_map_n64(node) : 0;
    else
        voice_req_active_list.tail = node;
}

static void list_count_add(int which, s32 delta)
{
    if (which == LIST_FREE)
        voice_req_free_list.count = voice_req_free_list.count + (u32)delta;
    else
        voice_req_active_list.count = voice_req_active_list.count + (u32)delta;
}

/* list_remove: unlinks `node` (NULL is ignored) and counts it out. */
static void list_remove_node(int which, VoiceReq *node)
{
    if (node == NULL)
        return;
    list_check(which);
    if (node->next_link != NULL)
        node->next_link->prev_link = node->prev_link;
    else
        list_tail_set(which, node->prev_link);
    if (node->prev_link != NULL)
        node->prev_link->next_link = node->next_link;
    else
        list_head_set(which, node->next_link);
    list_count_add(which, -1);
}

/* list_insert_before: links `node` into the list before `before` (NULL: at the tail) and counts it. */
static void list_insert_node_before(int which, VoiceReq *node, VoiceReq *before)
{
    if (node == NULL)
        return;
    list_check(which);
    if (before != NULL) {
        if (before->prev_link != NULL)
            before->prev_link->next_link = node;
        else
            list_head_set(which, node);
        node->prev_link = before->prev_link;
        before->prev_link = node;
    } else {
        VoiceReq *tail = list_tail(which);

        node->prev_link = tail;
        if (tail != NULL)
            tail->next_link = node;
        else
            list_head_set(which, node);
        list_tail_set(which, node);
    }
    node->next_link = before;
    list_count_add(which, 1);
}

/* Takes a node off the free list (the callers took it from the list's back). */
void voice_req_free_detach(VoiceReq *node)
{
    list_remove_node(LIST_FREE, node);
}

/* Puts a node on the front of the free list (voices_init builds the pool this way). */
void voice_req_free_insert(VoiceReq *node)
{
    list_insert_node_before(LIST_FREE, node, list_head(LIST_FREE));
}

/* A request that is done: off the active list, back on the front of the free list. */
void voice_req_release(VoiceReq *node)
{
    list_remove_node(LIST_ACTIVE, node);
    list_insert_node_before(LIST_FREE, node, list_head(LIST_FREE));
}

/* Posts a voice request: a request of kind 2 for a voice that is not held cancels the queued requests for the same voice (they go back to
 * the free list), clears the voice and goes to the free list itself; every other request is queued as active. */
void pp_voice_request_post(VoiceReq *req)
{
    if (req->kind == 2) {
        heap_800A4CB8_384 *voice = req->key_s32;
        if (voice->hold == 0) {
            VoiceReq *node = voice_req_active_list.tail;
            while (node != NULL) {
                heap_800A4CB8_384 *node_voice = node->key_s32;
                VoiceReq *previous = node->prev_link;
                if (voice == node_voice) {
                    list_remove_node(LIST_ACTIVE, node);
                    list_insert_node_before(LIST_FREE, node, list_head(LIST_FREE));
                    voice = req->key_s32;
                }
                node = previous;
            }
            voice->in_use = 0;
            voice->handle = 0;
            list_insert_node_before(LIST_FREE, req, list_head(LIST_FREE));
            return;
        }
    }
    list_insert_node_before(LIST_ACTIVE, req, list_head(LIST_ACTIVE));
}

PPRet pp_thunk_voice_request_post(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the request records are heap objects the state import has not made behind the list's tail: make the tail and the chain behind it */
    if (voice_req_active_list.tail != NULL && nat_obj_n64(voice_req_active_list.tail) == 0)
        voice_req_active_list.tail = (heap_800A4CB8_1536 *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, nat_map_n64(voice_req_active_list.tail));
    pp_voice_request_post((heap_800A4CB8_1536 *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_voice_request_post = { "voice_request_post", 0x800953CCu, "i", 'v', 32, pp_thunk_voice_request_post, 'o' };
