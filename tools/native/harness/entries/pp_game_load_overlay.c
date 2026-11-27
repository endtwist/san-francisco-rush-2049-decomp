/*
 * pp_game_load_overlay -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the area as a block with its length and the bss as the function that clears it (overlay_a_bss_clear for the range at
 * 0x803B9A50, overlay_b_bss_clear for 0x80394F70: native/nat.h); the original took the range ends and two words it never used. The
 * registry arguments are: dst, name (unused), end, bss_end, rom_start (unused), bss_start, the address of the loaded flag, the ROM address of the data.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "native/nat.h"

void pp_game_load_overlay(void *area, u32 area_size, void (*bss_clear)(void), s8 *loaded, u32 rom);

static PPRet dc_thunk_pp_game_load_overlay(const PPArg *a)
{
    PPRet r;
    u32 dst = a[0].v.i, end = a[2].v.i, bss_start = a[5].v.i;
    void (*bss_clear)(void) = bss_start == 0x803B9A50u ? overlay_a_bss_clear : bss_start == 0x80394F70u ? overlay_b_bss_clear : NULL;

    memset(&r, 0, sizeof r);
    if (bss_clear == NULL)
        pp_fault("game_load_overlay entry: a bss range of no overlay", bss_start);
    pp_game_load_overlay(nat_map_host(dst), end - dst, bss_clear, (s8 *)nat_ptr(a[6].v.i), a[7].v.i);
    return r;
}
const PPPortInfo dc_info_pp_game_load_overlay = { "game_load_overlay", 0x800A11E4u, "iiiiiiii", 'v', 32, dc_thunk_pp_game_load_overlay, 'g' };
