/*
 * profile_slots_init — sets up the four profile slots and the ghost record tables.
 *
 * For each of the four slots links the slot record (profile_slots) to its data reference (profile_data_refs) and the profile body (profile_bodies),
 * runs profile_init, names the slot with a numbered format string and sets the profile name. Then it initialises the two ghost list heads
 * (ghost_refs_a, ghost_refs_b), sets ghost_group_size by the expansion pak flag (1 or 3), allocates the ghost records (3 with the standard memory, 36
 * with the expansion pak) and their slot table (ghost_slots): the table record holds the n pointers of its block (nat_obj_new_bytes), the rest of
 * GhostSlotTable's 40 lies past the block, in the heap's next blocks.
 *
 * ROM: 0x800CDEEC (768 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"   /* nat_obj_new / nat_obj_new_bytes until the ghost tables are heap records (lane frontend) */
#include "native/nat_idx.h"
#include "native/nat_host.h"
u32 pp_heap_alloc(Heap *heap, u32 size);
void pp_profile_init(ProfileRef *h);
void heap_block_use_count_adjust(void *payload, s32 decrement);   /* audio/heap_block_use_count_adjust.c: the payload of the block */

#define RECORD_SIZE 44u
#define SLOT_TABLE_SIZE 40

void pp_profile_slots_init(void)
{
    s32 i;
    s32 n;
    u32 block;
    PakEntry *rec[SLOT_TABLE_SIZE];
    GhostSlotTable *table;

    for (i = 0; i < 4; i++) {
        ProfileSlot *slot = &profile_slots[i];

        default_car[i].object = slot;
        slot->next = &profile_data_refs[i];
        profile_data_refs[i].data = &profile_bodies[i];
        pp_profile_init((ProfileRef *)(&default_car[i]));
        nat_sprintf((char *)slot->name, (const char *)fmt_player_slot, i + 1);
        nat_strcpy((char *)&slot->next->data->head[13], (const char *)slot->name);
    }
    ghost_refs_a.indirect = 1;
    ghost_refs_a.doubly = 1;
    ghost_refs_a.first = NULL;
    ghost_refs_a.last = NULL;
    ghost_refs_a.count = 0;
    ghost_refs_b.indirect = 1;
    ghost_refs_b.doubly = 0;
    ghost_refs_b.first = NULL;
    ghost_refs_b.last = NULL;
    ghost_refs_b.count = 0;
    if (expansion_pak == 0) {
        ghost_group_size = 1;
    } else {
        ghost_group_size = 3;
    }
    n = (expansion_pak ? 12 : 1) * 3;
    block = (u32)pp_heap_alloc(NULL, (s32)((u32)n * RECORD_SIZE));
    for (i = 0; i < n; i++)
        rec[NAT_IDX(i, SLOT_TABLE_SIZE)] = (PakEntry *)nat_obj_new(NAT_SID_PakEntry, block + (u32)i * RECORD_SIZE);
    profile_slot_records = rec[0];   /* the record array (the word after the car ready flags) */
    heap_block_use_count_adjust(rec[0], 0);
    for (i = 0; i < n; i++)
        memset(rec[NAT_IDX(i, SLOT_TABLE_SIZE)], 0, sizeof *rec[0]);
    block = (u32)pp_heap_alloc(NULL, (s32)((u32)n * 4u));
    table = (GhostSlotTable *)nat_obj_new_bytes(NAT_SID_GhostSlotTable, block, (u32)n * 4u);   /* n record pointers: the table is the bytes allocated (3 without the expansion pak), recs[n..] lie past it */
    ghost_slots.slot_table = table;
    heap_block_use_count_adjust(table, 0);
    for (i = 0; i < n; i++)
        table->recs[NAT_IDX(i, SLOT_TABLE_SIZE)].entry = rec[i];
    options_sync.synced = 0;
    profile_slots_inited = 1;
}
