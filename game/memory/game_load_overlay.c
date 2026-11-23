/*
 * game_load_overlay — loads one overlay into its fixed RAM area, once.
 *
 * Arguments: dst, a name string pointer, end, bssEnd, romStart (unused),
 * bssStart, the address of the loaded-flag byte and the ROM address of the
 * compressed data. If the flag is already set it returns. Otherwise it reserves
 * [dst, end) in the heap with heap_alloc_at, locks that block with
 * heap_block_use_count_adjust, inflates the ROM data to dst, zeroes [bssStart, bssEnd)
 * and sets the flag.
 *
 * ROM: 0x800A11E4 (96 bytes)
 * Native: the loaded flag is a model byte (pp_ovl_flag_a / pp_ovl_flag_b), reached through a pointer. The name string pointer and romStart
 * are not used (the original tested the address of its own frame slot for 0: never true). The heap claim, the lock, the inflate
 * (bsp_inflate) and the bss clear (pp_shim_bzero) are direct calls on N64 address values. Never called in the 22 sessions as itself (playgame_state_change has its
 * own copy).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);
void *heap_alloc_at(void *at, u32 size);
s32 bsp_inflate(u32 rom, void *dst, u32 alloc);   /* boot/boot_spine.c */
void pp_shim_bzero(u32 p, s32 n);               /* runtime/shims/shims.c */

void pp_game_load_overlay(u32 dst, u32 name, u32 end, u32 bss_end, u32 rom_start, u32 bss_start, s8 *loaded, u32 rom);

/* game_load_overlay @ 0x800A11E4: once per overlay, claims [dst, end) in the heap, locks the block, inflates the image from `rom`,
 * clears [bss_start, bss_end) and sets the flag. */
void pp_game_load_overlay(u32 dst, u32 name, u32 end, u32 bss_end, u32 rom_start, u32 bss_start, s8 *loaded, u32 rom)
{
    void *block;

    (void)name;
    (void)rom_start;
    if (*loaded != 0)
        return;
    block = heap_alloc_at(nat_map_host(dst), (s32)(end - dst));
    pp_heap_block_use_count_adjust(block, 0);
    bsp_inflate(rom, nat_map_host(dst), 1);
    pp_shim_bzero(bss_start, (s32)(bss_end - bss_start));
    *loaded = 1;
}
