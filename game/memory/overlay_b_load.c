/*
 * overlay_b_load — loads overlay B.
 *
 * Calls game_load_overlay to place the overlay at 0x8038A400, with its
 * load-flag byte at 0x8011ED04, its bss range 0x80394F70..0x8039B440 and the
 * compressed data's ROM address read from 0x8002B024. The file includes a
 * private copy of game_load_overlay (0x800A11E4).
 *
 * ROM: 0x800A1244 (136 bytes)
 * Native: the call goes straight to game_load_overlay (game_load_overlay.c, linked with this file); the flag byte is the model's
 * pp_ovl_flag_b. The string "Extra" is passed as the address the ROM code uses. Never called in the 22 sessions.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_game_load_overlay(u32 dst, u32 name, u32 end, u32 bss_end, u32 rom_start, u32 bss_start, s8 *loaded, u32 rom);
void pp_overlay_b_load(void);

/* NOTE: the string "Extra" has two copies in the image; the ROM code uses the one at 0x80123860 */

/* overlay_b_load @ 0x800A1244: loads overlay B (area 0x8038A400..0x803BB380) once; its ROM pointer is the word at 0x8002B024. */
void pp_overlay_b_load(void)
{
    pp_game_load_overlay(0x8038A400u, 0x80123860u, 0x803BB380u, 0x8039B440u, 0x00BE4C70u, 0x80394F70u, &pp_ovl_flag_b,
                         gViewportOffsetXExtra[5].unk_4);
}

PPRet pp_thunk_overlay_b_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_overlay_b_load();
    return r;
}
const PPPortInfo pp_info_overlay_b_load = { "overlay_b_load", 0x800A1244u, "", 'v', 32, pp_thunk_overlay_b_load, 'g' };
