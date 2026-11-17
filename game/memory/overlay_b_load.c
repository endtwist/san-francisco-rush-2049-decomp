/*
 * overlay_b_load — loads overlay B.
 *
 * Calls game_load_overlay to place the overlay at 0x8038A400, with its
 * load-flag byte at 0x8011ED04, its bss range 0x80394F70..0x8039B440 and the
 * compressed data's ROM address read from 0x8002B024. The file includes a
 * private copy of game_load_overlay (0x800A11E4).
 *
 * ROM: 0x800A1244 (136 bytes)
 */
#include "pp_rt.h"

static void pp_game_load_overlay(u32 dst, u32 _a_name, u32 end, u32 bssEnd, u32 romStart, u32 bssStart, u32 loaded, u32 rom);
void pp_overlay_b_load(void);

/* NOTE: the string "Extra" has two copies in the image; the ROM code uses the one at 0x80123860 */

static /* game_load_overlay @ 0x800A11E4 */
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

/* overlay_b_load @ 0x800A1244 */
void pp_overlay_b_load(void)
{
    {
        pp_game_load_overlay(2151195648u, 0x80123860u, 2151396224u, 0x8039B440u, 0x00BE4C70u, 0x80394F70u, 0x8011ED04u, pp_ld_u32(0x8002B024u));
    }
}

PPRet pp_thunk_overlay_b_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_overlay_b_load();
    return r;
}
const PPPortInfo pp_info_overlay_b_load = { "overlay_b_load", 0x800A1244u, "", 'v', 32, pp_thunk_overlay_b_load, 'g' };
