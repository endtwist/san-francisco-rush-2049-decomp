/*
 * res_load — reads a resource slot's data from the cartridge.
 *
 * The slot's resource type indexes the load-method table: 0 copies the data with a PI DMA, 1 uses
 * lzss_decompress, anything else uses inflate_decompress. The destination is the slot's data word,
 * or the word it points to when the slot's sub-type is non-zero. Afterwards the slot is marked
 * loaded and res_slot_fixup(slot, 1) parses and relocates the loaded data.
 *
 * The cartridge is not a native object: the data of resource `type` comes from the resource store
 * (nat_res_fill, nat_res.h: the extracted file, copied, LZSS-decoded or inflated by the table's
 * method) into the block the destination word names.
 *
 * ROM: 0x80097164 (344 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_view.h"
#include "native/nat_res.h"
#include "native/nat_font.h"
#include "native/nat_res_typed.h"
#include "native/nat.h"
#include "native/nat_stage.h"

void pp_res_load(s32 index);
void pp_res_slot_fixup(s32 slot, s32 first);

void pp_res_load(s32 index)
{
    ResSlot *slot = &NAT_AT(res_slots, index);
    u32 type = slot->type;
    s32 method = NAT_AT(res_type_load_method, type);
    (void)NAT_AT(res_rom_addr, type);                  /* the bound check of the source table the ROM indexes here */
    u32 destination = slot->sub != 0 ? nat_word_get(slot->p0C) : slot->p0C;
    {
        nat_res_typed_drop((int)index);                                                  /* the slot loads new bytes: its loader objects go, and those of any resource that stood on the block */
        nat_res_typed_forget(destination, nat_heap_block_size(nat_map_host(destination)));
    }
    (void)nat_res_fill((int)type, method, (unsigned char *)nat_map_host(destination), nat_heap_block_size(nat_map_host(destination)));
    if (type >= 38 && type < 54)
        nat_font_forget(destination, nat_heap_block_size(nat_map_host(destination)));     /* a font block holds new bytes: its metrics objects are made again */
    slot->f0 = 1;
    pp_res_slot_fixup(index, 1);
}
