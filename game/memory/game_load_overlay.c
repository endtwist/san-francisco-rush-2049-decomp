/*
 * game_load_overlay — loads one overlay into its fixed RAM area, once.
 *
 * Arguments: the area (a block of the game's memory and its size), the bss range (a block and its size), the address of the loaded-flag byte and the ROM
 * address of the compressed data. If the flag is already set it returns. Otherwise it reserves the area in the heap with heap_alloc_at, locks that block
 * with heap_block_use_count_adjust, inflates the ROM data to it, zeroes the bss range and sets the flag.
 *
 * ROM: 0x800A11E4 (96 bytes)
 * Native: the loaded flag is a model byte (pp_ovl_flag_a / pp_ovl_flag_b), reached through a pointer. The ROM function took the area as [dst, end) and the
 * bss as [bss_start, bss_end), the area's name string and a ROM start word that the original never used (it tested the address of its own frame slot for 0: never
 * true); the interface holds the blocks as typed pointers and the two lengths the ranges stand for (pointers into different objects have no difference). The
 * heap claim, the lock and the inflate (bsp_inflate) are direct calls on the area; the bss clear goes through the game's memory view (the bss holds
 * model members). Never called in the 22 sessions as itself (playgame_state_change has its own copy).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);
void *heap_alloc_at(void *at, u32 size);
s32 bsp_inflate(u32 rom, void *dst, u32 alloc);   /* boot/boot_spine.c */
void pp_shim_bzero(u32 p, s32 n);               /* runtime/shims/shims.c */

void pp_game_load_overlay(void *area, u32 area_size, void *bss, u32 bss_size, s8 *loaded, u32 rom);

/* game_load_overlay @ 0x800A11E4: once per overlay, claims the area in the heap, locks the block, inflates the image from `rom`,
 * clears the bss and sets the flag. */
void pp_game_load_overlay(void *area, u32 area_size, void *bss, u32 bss_size, s8 *loaded, u32 rom)
{
    void *block;

    if (*loaded != 0)
        return;
    block = heap_alloc_at(area, (s32)area_size);
    pp_heap_block_use_count_adjust(block, 0);
    bsp_inflate(rom, area, 1);
    pp_shim_bzero(nat_map_n64(bss), (s32)bss_size);
    *loaded = 1;
}
