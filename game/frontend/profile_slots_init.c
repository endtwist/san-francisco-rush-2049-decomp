/*
 * profile_slots_init — sets up the four profile slots and the pak note tables.
 *
 * For each of four slots links the slot record (0x801391F8, 48 bytes) to its data pointer table and the profile body (0x8013A028 + 2064 * i), runs profile_init, names the slot with a numbered format string and sets the
 * profile name. Then initialises two list heads (0x8012E6D8, 0x80152020), sets 0x8013FECA to 1 or 3 by the expansion pak flag (0x80156994), allocates 44-byte records (3 or 36 of them) and their pointer
 * table (0x8012E6F8) and sets 0x80117424 and 0x80117428.
 *
 * ROM: 0x800CDEEC (768 bytes)
 * Native: a slot is profile_slots[i] (default_car[i].object points at it, its `next` word at profile_data_refs[i], whose `data` is profile_bodies[i]; the name is copied to byte 13 of the body);
 * the two list heads are ghost_refs_a and ghost_refs_b; the records are heap objects of the blocks the two heap_alloc calls return (the word at 0x8013FEC4, car_model_slots[1].data in the model, holds the first record, the slot table of ghost_slots
 * holds one pointer to each); profile_init is called on the profile reference, the slot names are formatted and copied by the host sprintf / strcpy on the name arrays, and the records
 * (made zeroed by the allocator) are cleared member by member.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_host.h"
u32 pp_heap_alloc(Heap *heap, u32 size);
void pp_profile_init(ProfileRef *h);
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);   /* audio/heap_block_use_count_adjust.c: the payload of the block */

void pp_profile_slots_init(void);

#define RECORD_SIZE 44u
#define SLOT_TABLE_SIZE 40

void pp_profile_slots_init(void)
{
    s32 i;
    s32 n;
    u32 block;
    GhostRecord *rec[SLOT_TABLE_SIZE];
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
        rec[NAT_IDX(i, SLOT_TABLE_SIZE)] = (GhostRecord *)nat_obj_new(NAT_SID_GhostRecord, block + (u32)i * RECORD_SIZE);
    car_model_slots[1].data = (CarModelBuf *)rec[0];   /* the word 0x8013FEC4: the model gives it to the car model slot table (slot -2, its data word); it holds the record array */
    pp_heap_block_use_count_adjust(rec[0], 0);
    for (i = 0; i < n; i++)
        memset(rec[NAT_IDX(i, SLOT_TABLE_SIZE)], 0, sizeof *rec[0]);
    block = (u32)pp_heap_alloc(NULL, (s32)((u32)n * 4u));
    table = (GhostSlotTable *)nat_obj_new(NAT_SID_GhostSlotTable, block);
    ghost_slots.slot_table = table;
    pp_heap_block_use_count_adjust(table, 0);
    for (i = 0; i < n; i++)
        table->recs[NAT_IDX(i, SLOT_TABLE_SIZE)] = rec[i];
    options_sync.synced = 0;
    profile_slots_inited = 1;
}

PPRet pp_thunk_profile_slots_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_slots_init();
    return r;
}
const PPPortInfo pp_info_profile_slots_init = { "profile_slots_init", 0x800CDEECu, "", 'v', 32, pp_thunk_profile_slots_init, 'g' };
