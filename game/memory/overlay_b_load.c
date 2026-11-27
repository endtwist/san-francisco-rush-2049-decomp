/*
 * overlay_b_load — loads overlay B.
 *
 * Calls game_load_overlay to place the overlay in its fixed load area, with its load-flag byte
 * pp_ovl_flag_b, its bss and the compressed data's ROM address (gViewportOffsetXExtra[5].word1). The
 * load area is the overlay region block (overlay_region) with its length; the bss range
 * [0x80394F70, 0x8039B440) is the battle overlay's state, which overlay_b_bss_clear zeroes; the name
 * string and the unused ROM start word of the original call are dropped.
 *
 * ROM: 0x800A1244 (136 bytes)
 */
#include "native/types.h"

void pp_game_load_overlay(void *area, u32 area_size, void (*bss_clear)(void), s8 *loaded, u32 rom);
void overlay_b_bss_clear(void);   /* native/native_layout.c: zeroes the battle overlay's bss state */
void pp_overlay_b_load(void);


void pp_overlay_b_load(void)
{
    pp_game_load_overlay(overlay_region, sizeof overlay_region, overlay_b_bss_clear, &pp_ovl_flag_b, gViewportOffsetXExtra[5].word1);
}
