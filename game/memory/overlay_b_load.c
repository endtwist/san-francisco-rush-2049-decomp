/*
 * overlay_b_load — loads overlay B.
 *
 * Calls game_load_overlay to place the overlay in its fixed load area, with its load-flag byte
 * pp_ovl_flag_b, its bss range and the compressed data's ROM address (gViewportOffsetXExtra[5].word1).
 * The file includes a private copy of game_load_overlay. The area and the bss are passed as blocks
 * with their lengths; the name string and the unused ROM start word of the original call are dropped.
 *
 * ROM: 0x800A1244 (136 bytes)
 */
#include "native/types.h"
#include "native/nat.h"

void pp_game_load_overlay(void *area, u32 area_size, void *bss, u32 bss_size, s8 *loaded, u32 rom);
void pp_overlay_b_load(void);

#define OVERLAY_BASE 0x8038A400u        /* origin: the overlay region of the game's memory, where both overlay images load */
#define OVERLAY_END 0x803BB380u         /* origin: the end of the overlay region */
#define OVERLAY_B_BSS 0x80394F70u       /* origin: the battle overlay's bss */
#define OVERLAY_B_BSS_END 0x8039B440u   /* origin: the end of that bss */

void pp_overlay_b_load(void)
{
    pp_game_load_overlay(nat_map_host(OVERLAY_BASE), OVERLAY_END - OVERLAY_BASE, nat_map_host(OVERLAY_B_BSS), OVERLAY_B_BSS_END - OVERLAY_B_BSS, &pp_ovl_flag_b,
                         gViewportOffsetXExtra[5].word1);
}
