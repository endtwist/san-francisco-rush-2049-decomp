/*
 * sync_maxpath_to_checkpoint — loads the front-end overlay once.
 *
 * Does nothing when the loaded flag (pp_ovl_flag_a) is set. Otherwise reserves the overlay area [0x8038A400, 0x803BB380) in the heap at
 * its link address (heap_alloc_at), locks the block (heap_block_use_count_adjust), inflates the compressed image whose ROM address is
 * the first word of the overlay table (0x8002B020, the loader's NlData.overlay_rom[0]) into the area, zeroes the overlay's bss
 * [0x803B9A50, 0x803BAE20) and sets the flag. This file holds the private copy of game_load_overlay (the ROM routine at 0x800A11E4, the
 * same body as the copies in memory/overlay_b_load.c and modes/playgame_state_change.c).
 *
 * Native: the flag is the typed global; the area, the bss range and the heap calls are the overlay's: the heap claim, the lock, the inflate
 * (bsp_inflate) and the bss clear (pp_shim_bzero) are direct calls, as in memory/game_load_overlay.c. The area is a fixed link address of the
 * overlay's own data, so its address values stay until the overlay becomes linked-in modules (design_decisions.tsv, the overlay rows: no load, a state reset).
 *
 * ROM: 0x800A133C (136 bytes)  sync_maxpath_to_checkpoint
 * ROM: 0x800A11E4 (96 bytes)  game_load_overlay
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);
void *heap_alloc_at(void *at, u32 size);
s32 bsp_inflate(u32 rom, void *dst, u32 alloc);   /* boot/boot_spine.c: inflate_decompress under the lock */
void pp_shim_bzero(u32 p, s32 n);                 /* runtime/shims/shims.c */


#define OVL_A_START 0x8038A400u        /* link address of the front-end overlay (image A) */
#define OVL_A_END 0x803BB380u
#define OVL_A_BSS_START 0x803B9A50u
#define OVL_A_BSS_END 0x803BAE20u
#define OVL_ROM_TABLE 0x8002B020u      /* boot data: the ROM address of image A (image B follows at +4) */

void sync_maxpath_to_checkpoint(void);

/* PrevMaxPath @ 0x800A11E4: game_load_overlay of image A (the loaded flag is pp_ovl_flag_a) */
static void load_overlay_a(void)
{
    void *block;

    if (pp_ovl_flag_a != 0)
        return;
    block = heap_alloc_at(nat_map_host(OVL_A_START), (s32)(OVL_A_END - OVL_A_START));
    pp_heap_block_use_count_adjust(block, 0);
    bsp_inflate(nat_peek_u32(OVL_ROM_TABLE), nat_map_host(OVL_A_START), 1);
    pp_shim_bzero(OVL_A_BSS_START, (s32)(OVL_A_BSS_END - OVL_A_BSS_START));
    pp_ovl_flag_a = 1;
}

void sync_maxpath_to_checkpoint(void)
{
    load_overlay_a();
}

PPRet pp_thunk_sync_maxpath_to_checkpoint(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    sync_maxpath_to_checkpoint();
    return r;
}
const PPPortInfo pp_info_sync_maxpath_to_checkpoint = { "sync_maxpath_to_checkpoint", 0x800A133Cu, "", 'v', 32, pp_thunk_sync_maxpath_to_checkpoint, 'g' };
