/*
 * sync_maxpath_to_checkpoint — loads the front-end overlay once.
 *
 * Does nothing when the loaded flag (pp_ovl_flag_a) is set. Otherwise reserves the overlay area in the heap at
 * its link address (heap_alloc_at), locks the block (heap_block_use_count_adjust), inflates the compressed image whose
 * ROM address is the first word of the overlay table (the loader's NlData.overlay_rom[0], gViewportOffsetXExtra[5].word0) into the
 * area, zeroes the overlay's bss and sets the flag. The original holds a private copy of game_load_overlay; this calls the shared one
 * (memory/game_load_overlay.c), the same body.
 *
 * The area starts at overlay_magic_0[8] (the overlay's link address) and is OVL_AREA_BYTES long; the bss starts at cir_trophy_xform, the
 * first record of the overlay's bss, and is OVL_A_BSS_BYTES long.
 *
 * ROM: 0x800A133C (136 bytes)  sync_maxpath_to_checkpoint
 * ROM: 0x800A11E4 (96 bytes)  game_load_overlay
 */
#include "native/types.h"

void pp_game_load_overlay(void *area, u32 area_size, void *bss, u32 bss_size, s8 *loaded, u32 rom);   /* memory/game_load_overlay.c */

#define OVL_AREA_BYTES 200576u     /* the overlay area: both overlay images load there */
#define OVL_A_BSS_BYTES 5072u      /* the front-end overlay's bss */

void sync_maxpath_to_checkpoint(void);

void sync_maxpath_to_checkpoint(void)
{
    pp_game_load_overlay(&overlay_magic_0[8], OVL_AREA_BYTES, cir_trophy_xform, OVL_A_BSS_BYTES, &pp_ovl_flag_a, gViewportOffsetXExtra[5].word0);
}
