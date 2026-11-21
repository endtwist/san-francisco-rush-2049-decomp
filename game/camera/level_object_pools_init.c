/*
 * level_object_pools_init — initialises the object and effect pools for a race.
 *
 * Sets up the 130-entry pool of 112-byte entries at 0x80143FC8 (memory at
 * 0x8014D280) with pool_init, copies the byte 0x80114650 to 0x80150DD0, clears
 * the camera list (camera_list_clear), the byte table 0x80150E28 and several
 * counters. In mode 6 with 0x80150DD0 clear it allocates 120 bytes from the heap,
 * calls func_803914A8 and sets up a 15-entry pool of 8-byte entries at
 * 0x80151AA8. pool_init fills a pool header (memory, count, entry size) and
 * builds its free list.
 *
 * Native: the pools are the header records level_obj_pool (memory: the 130 records level_objects) and obj_pool (memory: the heap block
 * unk_80151A70, 15 nodes of 8 bytes, each an ObjNode); pool_init is the helper below, one per header type, with
 * the game's own slot size as the value it stores (the size word of the header is game data, not sizeof). The counter group cleared at
 * the end is the words the race code keeps for the level (unk_80150B64, unk_80151408, arr_80151528, movcoll_body_slots, unk_80151688,
 * unk_801515F0, coins). The heap block of the small pool (heap_alloc: its result is an address word until the heap is typed) and the battle
 * counter reset (func_803914A8, a ROM-only overlay function) are registry calls; camera_list_clear is the native function, called directly.
 *
 * ROM: 0x800BB834 (380 bytes)  level_object_pools_init
 * ROM: none (C helper)  pool_init
 *
 * dc-direct: 0x800BB7F4=camera/camera_list_clear.c, 0x800B04D0=memory/pool_linked_list_init.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef level_object_pools_init   /* rom_calls.h: the registry call of this function */
#undef camera_list_clear         /* the converted function, called directly */
#undef pool_linked_list_init     /* folded into the helpers below (the same free list) */

void camera_list_clear(void);
void pp_level_object_pools_init(s32 arg0);

#define LEVEL_OBJECTS 130
#define LEVEL_OBJECT_SIZE 112      /* the game's record size, the value the header stores */
#define SMALL_POOL_NODES 15
#define SMALL_POOL_NODE_SIZE 8

/* pool_init for the level-object pool: header words, then the free list of pool_linked_list_init (no active slot, the free head is the
 * first record, record i points at record i + 1 and the last at none). */
static void level_pool_init(LevelObjPool *p, LevelObject *mem, s32 count, s32 size)
{
    s32 i;

    p->mem = mem;
    p->count = count;
    p->size = size;
    p->doubly = 0;
    p->active = NULL;
    p->free = mem;
    for (i = 0; i < count - 1; i++)
        mem[NAT_IDX(i, LEVEL_OBJECTS)].next = &mem[NAT_IDX(i + 1, LEVEL_OBJECTS)];
    mem[count - 1].next = NULL;
}

/* the same for the 15-node pool of the battle mode: the memory is a heap block of 8-byte nodes, each a heap record whose first word is the link
 * (the nodes are made at the block's addresses, the first node is the block) */
static void node_pool_init(ObjPool *p, ObjNode *mem, s32 count, s32 size)
{
    s32 i;
    ObjNode *node[SMALL_POOL_NODES];
    u32 base;

    p->mem = mem;
    p->count = count;
    p->size = size;
    p->doubly = 0;
    p->active = NULL;
    p->free = mem;
    if (mem == NULL)
        return;
    base = nat_map_n64(mem);
    node[0] = mem;
    for (i = 1; i < count; i++)
        node[NAT_IDX(i, SMALL_POOL_NODES)] = (ObjNode *)nat_obj_new(NAT_SID_ObjNode, base + (u32)i * 8u);
    for (i = 0; i < count - 1; i++)
        node[NAT_IDX(i, SMALL_POOL_NODES)]->link = node[NAT_IDX(i + 1, SMALL_POOL_NODES)];
    node[count - 1]->link = NULL;
}

/* level_object_pools_init @ 0x800BB834 */
void pp_level_object_pools_init(s32 arg0)
{
    s32 i;

    (void)arg0;
    level_pool_init(&level_obj_pool, level_objects, LEVEL_OBJECTS, LEVEL_OBJECT_SIZE);
    level_objects_no_hud = no_hud;
    camera_list_clear();
    unk_80150B64 = 0;
    for (i = 0; i < 8; i++)
        NAT_AT(venue_pool_count, i) = 0;
    unk_80151408 = 0;
    for (i = 0; i < 4; i++) {
        NAT_AT(arr_80151528, i).w_0[0] = 0;
        NAT_AT(arr_80151528, i).w_0[1] = 0;
        NAT_AT(arr_80151528, i).w_0[2] = 0;
        NAT_AT(arr_80151528, i).w_0[3] = 0;
        NAT_AT(arr_80151528, i).raw_10 = 0;
    }
    if (game_mode == 6) {
        if (level_objects_no_hud == 0) {
            u32 block;

            block = (u32)heap_alloc(0, 120);
            unk_80151A70 = (ObjNode *)nat_obj_new(NAT_SID_ObjNode, block);
        }
        venue_pool_count[5] = 16;
        pp_call_v(0x803914A8u, "", "func_803914A8", 0);
        node_pool_init(&obj_pool, unk_80151A70, SMALL_POOL_NODES, SMALL_POOL_NODE_SIZE);
    }
    movcoll_body_slots = 0;
    unk_80151688 = 0;
    unk_801515F0 = 0;
    coins.next_number = 0;
    coins.next_number_special = 0;
}

PPRet pp_thunk_level_object_pools_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_level_object_pools_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_level_object_pools_init = { "level_object_pools_init", 0x800BB834u, "i", 'v', 32, pp_thunk_level_object_pools_init, 'g' };
