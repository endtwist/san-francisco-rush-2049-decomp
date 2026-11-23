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
 * pp_ovl_flag_b. The area and the bss are passed as blocks with their lengths; the name string and the unused ROM start word of the ROM call are dropped. Never called in the 22 sessions.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_game_load_overlay(void *area, u32 area_size, void *bss, u32 bss_size, s8 *loaded, u32 rom);
void pp_overlay_b_load(void);

/* overlay_b_load @ 0x800A1244: loads overlay B (area 0x8038A400..0x803BB380) once; its ROM pointer is the word at 0x8002B024. */
void pp_overlay_b_load(void)
{
    pp_game_load_overlay(nat_map_host(0x8038A400u), 0x803BB380u - 0x8038A400u, nat_map_host(0x80394F70u), 0x8039B440u - 0x80394F70u, &pp_ovl_flag_b,
                         gViewportOffsetXExtra[5].unk_4);
}

PPRet pp_thunk_overlay_b_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_overlay_b_load();
    return r;
}
const PPPortInfo pp_info_overlay_b_load = { "overlay_b_load", 0x800A1244u, "", 'v', 32, pp_thunk_overlay_b_load, 'g' };
