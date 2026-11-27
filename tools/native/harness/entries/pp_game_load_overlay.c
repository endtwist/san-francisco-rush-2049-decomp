/*
 * pp_game_load_overlay -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the area and the bss as blocks with their lengths; the original took the range ends and two words it never used. The
 * registry arguments are: dst, name (unused), end, bss_end, rom_start (unused), bss_start, the address of the loaded flag, the ROM address of the data.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"

void pp_game_load_overlay(void *area, u32 area_size, void *bss, u32 bss_size, s8 *loaded, u32 rom);

static PPRet dc_thunk_pp_game_load_overlay(const PPArg *a)
{
    PPRet r;
    u32 dst = a[0].v.i, end = a[2].v.i, bss_end = a[3].v.i, bss_start = a[5].v.i;

    memset(&r, 0, sizeof r);
    pp_game_load_overlay(nat_map_host(dst), end - dst, nat_map_host(bss_start), bss_end - bss_start, (s8 *)nat_ptr(a[6].v.i), a[7].v.i);
    return r;
}
const PPPortInfo dc_info_pp_game_load_overlay = { "game_load_overlay", 0x800A11E4u, "iiiiiiii", 'v', 32, dc_thunk_pp_game_load_overlay, 'g' };
