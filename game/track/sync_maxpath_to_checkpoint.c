/*
 * sync_maxpath_to_checkpoint — loads the "Start" overlay once.
 *
 * Calls game_load_overlay with the overlay area 0x8038A400 to 0x803BB380, its
 * bss 0x803B9A50 to 0x803BAE20, the loaded flag at 0x8011ED00, the name string
 * at 0x80123850 and the compressed ROM address held at 0x8002B020. This file
 * holds a private copy of game_load_overlay (heap_alloc_at, heap_block_use_count_adjust,
 * inflate_decompress and bzero, as in game/memory).
 *
 * ROM: 0x800A133C (136 bytes)  sync_maxpath_to_checkpoint
 * ROM: 0x800A11E4 (96 bytes)  game_load_overlay
 */
#include "pp_rt.h"

static void pp_game_load_overlay(u32 dst, u32 _a_name, u32 end, u32 bssEnd, u32 romStart, u32 bssStart, u32 loaded, u32 rom);
void pp_sync_maxpath_to_checkpoint(void);

/* NOTE: string "Start": 2 copies in the image; the retail code of sync_maxpath_to_checkpoint addresses 0x80123850 */

static /* PrevMaxPath @ 0x800A11E4 */
void pp_game_load_overlay(u32 dst, u32 _a_name, u32 end, u32 bssEnd, u32 romStart, u32 bssStart, u32 loaded, u32 rom)
{
    PP_FRAME(_fp, 8);
    pp_st_u32(_fp + 0, _a_name);
    {
        u32 p;
        if (pp_ld_s8(loaded) != 0)
            {
                return;
            }
        if (_fp + 0 == 0)
            {
                return;
            }
        if (dst)
            {
            }
        if (bssEnd)
            {
            }
        if (bssEnd)
            {
            }
        if (bssStart)
            {
            }
        p = pp_call_i(0x800A0FDCu, "ii", "heap_alloc_at", 2, pp_ai(dst), pp_ai((u32)((s32)(end - dst) / 1)));
        pp_call_v(0x800962D4u, "ii", "heap_block_use_count_adjust", 2, pp_ai(p), pp_ai(0));
        pp_call_v(0x800026C0u, "iii", "inflate_decompress", 3, pp_ai(rom), pp_ai(dst), pp_ai(1));
        pp_call_v(0x80008590u, "ii", "bzero", 2, pp_ai(bssStart), pp_ai((u32)((s32)(bssEnd - bssStart) / 1)));
        pp_st_s8(loaded, 1);
    }
}

/* sync_maxpath_to_checkpoint @ 0x800A133C */
void pp_sync_maxpath_to_checkpoint(void)
{
    {
        pp_game_load_overlay(2151195648u, 0x80123850u, 2151396224u, 0x803BAE20u, 0x00BDA100u, 0x803B9A50u, 0x8011ED00u, pp_ld_u32(0x8002B020u));
    }
}

PPRet pp_thunk_sync_maxpath_to_checkpoint(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_maxpath_to_checkpoint();
    return r;
}
const PPPortInfo pp_info_sync_maxpath_to_checkpoint = { "sync_maxpath_to_checkpoint", 0x800A133Cu, "", 'v', 32, pp_thunk_sync_maxpath_to_checkpoint, 'g' };
