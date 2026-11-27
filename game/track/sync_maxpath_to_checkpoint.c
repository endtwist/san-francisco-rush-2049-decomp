/*
 * sync_maxpath_to_checkpoint — loads the front-end overlay once.
 *
 * Does nothing when the loaded flag (pp_ovl_flag_a) is set. Otherwise reserves the overlay area in the heap at
 * its link address (heap_alloc_at), locks the block (heap_block_use_count_adjust), inflates the compressed image whose
 * ROM address is the first word of the overlay table (the loader's NlData.overlay_rom[0], gViewportOffsetXExtra[5].word0) into the
 * area, zeroes the overlay's bss (overlay_a_bss_clear: the records of the bss) and sets the flag: the original's private copy of
 * game_load_overlay.
 *
 * The area is the overlay region block (overlay_region(): the heap place of the overlay's link address, where overlay_magic_0[8] lies in the original)
 * and is OVL_AREA_BYTES long; the globals of the model over it (overlay_magic_0) are no heap place, heap_alloc_at finds no heap for them.
 *
 * ROM: 0x800A133C (136 bytes)  sync_maxpath_to_checkpoint
 * ROM: 0x800A11E4 (96 bytes)  game_load_overlay
 */
#include "native/types.h"
#include "native/nat_heap.h"
void heap_block_use_count_adjust(void *payload, s32 decrement);
void *heap_alloc_at(void *at, u32 size);
s32 bsp_inflate(u32 rom, void *dst, u32 alloc);   /* boot/boot_spine.c: inflate_decompress under the lock */
void overlay_a_bss_clear(void);                   /* the front-end overlay's bss records zeroed (lane model) */

#define OVL_AREA_BYTES 200576u     /* the overlay area: both overlay images load there */

void sync_maxpath_to_checkpoint(void);

/* game_load_overlay of image A (the loaded flag is pp_ovl_flag_a) */
static void load_overlay_a(void)
{
    void *area = overlay_region();
    void *block;

    if (pp_ovl_flag_a != 0)
        return;
    block = heap_alloc_at(area, OVL_AREA_BYTES);
    heap_block_use_count_adjust(block, 0);
    bsp_inflate(gViewportOffsetXExtra[5].word0, area, 1);
    overlay_a_bss_clear();
    pp_ovl_flag_a = 1;
}

void sync_maxpath_to_checkpoint(void)
{
    load_overlay_a();
}
