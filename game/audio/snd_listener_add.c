/*
 * snd_listener_add — adds a 3D-sound listener and returns its node.
 *
 * Returns -1 if the word at 0x8011025C is zero. Otherwise, under the command
 * lock 0x80142728, it takes the first node of the free list 0x80146170, sets its
 * type (+8) to 0, copies the four 3-float vectors a, b, c, d into +12, +24, +36
 * and +48, links it before the head of the listener list 0x80146188, sets its
 * ready flag (+9) and returns the node.
 *
 * ROM: 0x800D63EC (324 bytes)
 * Native: the node is a heap_800C84FC_320 object (the model keeps the list head as an address word, so it is made with nat_obj_at) and the
 * function returns it; NULL is the handle -1. The four vectors are float triples (the thunk reads each one into a local, whatever model blocks
 * the caller's addresses fall in). An empty free list (the original stored through address 0) takes no node: the lock is released and the
 * result is NULL. The two list routines are still registry calls and take the header and the node as N64 addresses from the address map.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"

typedef heap_800C84FC_320 ListenerNode;

ListenerNode *pp_snd_listener_add(const f32 a[3], const f32 b[3], const f32 c[3], const f32 d[3]);

ListenerNode *pp_snd_listener_add(const f32 a[3], const f32 b[3], const f32 c[3], const f32 d[3])
{
    ListenerNode *node;
    if (snd_buffers.listener == 0)
        return NULL;
    nat_lock_take(NAT_LOCK_SOUND);
    if (snd_listener_free_list.head == 0) {
        nat_lock_give(NAT_LOCK_SOUND);
        return NULL;
    }
    node = (ListenerNode *)nat_obj_at(NAT_SID_heap_800C84FC_320, snd_listener_free_list.head);
    list_remove(nat_map_n64(&snd_listener_free_list), nat_map_n64(node));
    node->type = 0;
    node->a_x = a[0];
    node->a_y = a[1];
    node->a_z = a[2];
    node->b_x = b[0];
    node->b_y = b[1];
    node->b_z = b[2];
    node->c_x = c[0];
    node->c_y = c[1];
    node->c_z = c[2];
    node->d_x = d[0];
    node->d_y = d[1];
    node->d_z = d[2];
    list_insert_before(nat_map_n64(&snd_listener_list), nat_map_n64(node), snd_listener_list.head);
    node->ready = 1;
    nat_lock_give(NAT_LOCK_SOUND);
    return node;
}

PPRet pp_thunk_snd_listener_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 v[4][3];
    ListenerNode *node;
    int k, j;
    for (k = 0; k < 4; k++)
        for (j = 0; j < 3; j++)
            v[k][j] = nt_rdf(a[k].v.i + 4 * (u32)j);
    node = pp_snd_listener_add(v[0], v[1], v[2], v[3]);
    r.i = node ? nat_map_n64(node) : (u32)-1;
    return r;
}
const PPPortInfo pp_info_snd_listener_add = { "snd_listener_add", 0x800D63ECu, "iiii", 'i', 32, pp_thunk_snd_listener_add, 'g' };
