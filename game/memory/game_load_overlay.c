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
 */
#include "pp_rt.h"

void pp_game_load_overlay(u32 dst, u32 _a_name, u32 end, u32 bssEnd, u32 romStart, u32 bssStart, u32 loaded, u32 rom);

/* game_load_overlay @ 0x800A11E4 */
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

PPRet pp_thunk_game_load_overlay(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_load_overlay(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i, a[6].v.i, a[7].v.i);
    return r;
}
const PPPortInfo pp_info_game_load_overlay = { "game_load_overlay", 0x800A11E4u, "iiiiiiii", 'v', 32, pp_thunk_game_load_overlay, 'g' };
