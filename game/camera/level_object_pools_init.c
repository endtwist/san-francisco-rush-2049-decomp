/*
 * level_object_pools_init — initialises the object and effect pools for a race.
 *
 * Sets up the 130-entry pool of 112-byte entries level_obj_pool (memory: level_objects) with pool_init, copies no_hud to level_objects_no_hud,
 * clears the camera list (camera_list_clear), venue_pool_count and several counters (level_state_word_a, level_state_word_b, bomb_slots,
 * movcoll_body_slots, plain_coin_count, gold_coin_count, coins). In mode 6 with level_objects_no_hud clear it allocates 120 bytes from the heap for
 * obj_pool_nodes, clears the pickup count (pick_tab.count) as the battle overlay does, and sets up the 15-entry pool of 8-byte entries obj_pool.
 * pool_init fills a pool header (memory, count, entry size) and builds its free list; there is one per header type, each storing the game's own slot
 * size (the size word of the header is game data, not sizeof).
 *
 * ROM: 0x800BB834 (380 bytes)  level_object_pools_init
 * ROM: none (C helper)  pool_init
 *
 */
#include "native/types.h"
#include "native/array_idx.h"
#include "native/array_bounds.h"
#include "native/heap.h"
#include "native/heap_alloc.h"
#include "native/table.h"

void camera_list_clear(void);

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
        mem[ARRAY_IDX(i, LEVEL_OBJECTS)].next = &mem[ARRAY_IDX(i + 1, LEVEL_OBJECTS)];
    mem[count - 1].next = NULL;
}

/* the same for the 15-node pool of the battle mode: the memory is a heap block of 8-byte nodes, each a heap record whose first word is the link
 * (the nodes are made at the block's addresses, the first node is the block) */
static void node_pool_init(ObjPool *p, ObjNode *mem, s32 count, s32 size)
{
    s32 i;
    ObjNode *node[SMALL_POOL_NODES];

    p->mem = mem;
    p->count = count;
    p->size = size;
    p->doubly = 0;
    p->active = NULL;
    p->free = mem;
    if (mem == NULL)
        return;
    node[0] = mem;
    for (i = 1; i < count; i++)
        node[ARRAY_IDX(i, SMALL_POOL_NODES)] = TABLE_RECORD(ObjNode, mem, i, 8u);   /* the records of the block (the original writes only the link word) */
    for (i = 0; i < count - 1; i++)
        node[ARRAY_IDX(i, SMALL_POOL_NODES)]->link = node[ARRAY_IDX(i + 1, SMALL_POOL_NODES)];
    node[count - 1]->link = NULL;
}

void pp_level_object_pools_init(s32 arg0)
{
    s32 i;

    (void)arg0;
    level_pool_init(&level_obj_pool, level_objects, LEVEL_OBJECTS, LEVEL_OBJECT_SIZE);
    level_objects_no_hud = no_hud;
    camera_list_clear();
    level_state_word_a = 0;
    for (i = 0; i < 8; i++)
        ARRAY_AT(venue_pool_count, i) = 0;
    level_state_word_b = 0;
    for (i = 0; i < 4; i++) {
        ARRAY_AT(bomb_slots, i).bomb[0] = NULL;
        ARRAY_AT(bomb_slots, i).bomb[1] = NULL;
        ARRAY_AT(bomb_slots, i).bomb[2] = NULL;
        ARRAY_AT(bomb_slots, i).bomb[3] = NULL;
        ARRAY_AT(bomb_slots, i).count = 0;
    }
    if (game_mode == 6) {
        if (level_objects_no_hud == 0) {
            obj_pool_nodes = (ObjNode *)heap_records_reuse(heap_alloc_payload(NULL, 120), SID_ObjNode, 15, 8);   /* heap_alloc(120): the node records that fill
                                                                                                                    * it, holding what the block holds (no clear) */
        }
        venue_pool_count[5] = 16;
        pick_tab.count = 0;   /* the battle overlay's counter clear: the pickup count */
        node_pool_init(&obj_pool, obj_pool_nodes, SMALL_POOL_NODES, SMALL_POOL_NODE_SIZE);
    }
    movcoll_body_slots = 0;
    plain_coin_count = 0;
    gold_coin_count = 0;
    coins.next_number = 0;
    coins.next_number_special = 0;
}
