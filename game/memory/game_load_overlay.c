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
 * are not used (the original tested the address of its own frame slot for 0: never true). The heap claim, the lock, the inflate and
 * the bss clear are registry calls on N64 address values. Never called in the 22 sessions as itself (playgame_state_change has its
 * own copy).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_heap_block_use_count_adjust(u32 address, s32 decrement);
#undef heap_alloc_at
u32 heap_alloc_at(u32 addr, u32 size);

void pp_game_load_overlay(u32 dst, u32 name, u32 end, u32 bss_end, u32 rom_start, u32 bss_start, s8 *loaded, u32 rom);

/* game_load_overlay @ 0x800A11E4: once per overlay, claims [dst, end) in the heap, locks the block, inflates the image from `rom`,
 * clears [bss_start, bss_end) and sets the flag. */
void pp_game_load_overlay(u32 dst, u32 name, u32 end, u32 bss_end, u32 rom_start, u32 bss_start, s8 *loaded, u32 rom)
{
    u32 block;

    (void)name;
    (void)rom_start;
    if (*loaded != 0)
        return;
    block = heap_alloc_at(dst, (s32)(end - dst));
    pp_heap_block_use_count_adjust(block, 0);
    inflate_decompress(rom, dst, 1);
    rom_bzero(bss_start, (s32)(bss_end - bss_start));
    *loaded = 1;
}

PPRet pp_thunk_game_load_overlay(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_load_overlay(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, (s8 *)nat_ptr(a[6].v.i), a[7].v.i);
    return r;
}
const PPPortInfo pp_info_game_load_overlay = { "game_load_overlay", 0x800A11E4u, "iiiiiiii", 'v', 32, pp_thunk_game_load_overlay, 'g' };
