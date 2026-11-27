/*
 * overlay_b_load — loads overlay B.
 *
 * Calls game_load_overlay to place the overlay in its fixed load area, with its load-flag byte
 * pp_ovl_flag_b, its bss and the compressed data's ROM address (gViewportOffsetXExtra[5].word1). The
 * load area is the overlay region block (overlay_region()) with its length; the bss range
 * (origin: [0x80394F70, 0x8039B440)) is the battle overlay's state, which overlay_b_bss_clear zeroes; the name
 * string and the unused ROM start word of the original call are dropped.
 *
 * ROM: 0x800A1244 (136 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"

#define OVERLAY_REGION_BYTES 0x30F80u   /* the overlay region's length: both images load into it */

void pp_game_load_overlay(void *area, u32 area_size, void (*bss_clear)(void), s8 *loaded, u32 rom);
void pp_overlay_b_load(void);


void pp_overlay_b_load(void)
{
    pp_game_load_overlay(overlay_region(), OVERLAY_REGION_BYTES, overlay_b_bss_clear, &pp_ovl_flag_b, gViewportOffsetXExtra[5].word1);
}
