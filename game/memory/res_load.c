/*
 * res_load — reads a resource slot's data from the cartridge.
 *
 * The slot's resource type indexes the load-method table: 0 copies the data with a PI DMA, 1 uses
 * lzss_decompress, anything else uses inflate_decompress. The destination is the slot's data word,
 * or the word it points to when the slot's sub-type is non-zero. Afterwards the slot is marked
 * loaded and res_slot_fixup(slot, 1) parses and relocates the loaded data.
 *
 * The cartridge is not a native object: the data of resource `type` comes from the resource store (the extracted files). A raw
 * resource is copied (nat_res_fill, nat_res.h); an LZSS or DEFLATE one goes through the decompressor entry points of the boot code
 * (bsp_lzss, bsp_inflate: the lock, the decoder's working variables as the ROM leaves them, the heap work area of the DEFLATE decoder). The MusyX data
 * (nat_res_is_bytes) then gets its native form: the decoded file as a byte buffer that is the home of the block's bytes (nat_res_bytes_attach).
 *
 * ROM: 0x80097164 (344 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_res.h"
#include "native/nat_font.h"
#include "native/nat_res_typed.h"
#include "native/nat.h"
#include "native/nat_heap.h"
#include "native/nat_stage.h"

void pp_res_load(s32 index);
void pp_res_slot_fixup(s32 slot, s32 first);
s32 bsp_lzss(u32 rom, void *dst);                  /* game/boot/boot_spine.c: the LZSS decoder of the boot code */
s32 bsp_inflate(u32 rom, void *dst, u32 alloc);    /* game/boot/boot_spine.c: the DEFLATE decoder of the boot code */

void pp_res_load(s32 index)
{
    ResSlot *slot = &NAT_AT(res_slots, index);
    u32 type = slot->type;
    s32 method = NAT_AT(res_type_load_method, type);
    (void)NAT_AT(res_rom_addr, type);                  /* the bound check of the source table the ROM indexes here */
    void *block = slot->sub != 0 ? ((HandleSlot *)slot->data)->payload : slot->data;   /* the block (through the handle when the slot has a sub-type) */
    {
        nat_res_typed_drop((int)index);                                                  /* the slot loads new bytes: its loader objects go, and those of any resource that stood on the block */
        nat_res_typed_forget(block, nat_heap_block_size(block));
    }
    {
        if (method == 0) {
            (void)nat_res_fill((int)type, method, (unsigned char *)block, nat_heap_block_size(block));
        } else {
            if (type >= 6 && type <= 8 && nat_res_bank_hook != NULL)
                nat_res_bank_hook(block, (u32)nat_res_decoded_size((int)type, method));   /* the MusyX banks: byte data of the sound code; the recorded session's members over their words leave the model */
            if (method == 1)
                (void)bsp_lzss((u32)NAT_AT(res_rom_addr, type), block);
            else
                (void)bsp_inflate((u32)NAT_AT(res_rom_addr, type), block, 1);
        }
        /* the block holds new bytes: the records and views over them end (and the free hooks run: a font's metrics, the road tables are made again) */
        nat_heap_payload_release(block, nat_heap_block_size(block));
        if (nat_res_is_bytes((int)type))
            (void)nat_res_bytes_attach((int)index, (int)type, method, block, nat_heap_block_size(block));   /* the MusyX data: the decoded file is the block's bytes */
    }
    slot->f0 = 1;
    pp_res_slot_fixup(index, 1);
}
