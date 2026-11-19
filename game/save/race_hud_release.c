/*
 * race_hud_release — releases the records screen's blits and scene nodes.
 *
 * Takes no arguments. If the blit handle at 0x80154198 is set, it calls
 * ui_boxes_release_all(1), removes that blit (RemoveBlit) and clears the handle.
 * For each player (count at 0x80151AD0) it clears the next entry of the table at
 * 0x80154350 and frees the scene node whose id is stored at 0x801541A8, and the
 * node at 0x801541DC, marking each id -1; then it clears 0x80154360. The blit at
 * 0x801541A0 is removed the same way. When the game mode (0x8014A110) is 4 or 6
 * it finally calls the overlay routine at 0x8039244C.
 *
 * ROM: 0x800D58CC (312 bytes)
 *
 * Native: the blit handles and the scene node ids are handles handed to the callees. The node id at 0x801541A8 is read again
 * at every pass without moving on (the port keeps its pointer still, as the ROM does), so the first pass frees it and the
 * others find -1. The model has members for the first two entries of the table at 0x80154350 only (the sessions never
 * ran with more players); entries 2 and 3 have no member and nothing to clear.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

#undef race_hud_release   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void race_hud_release(void);

/* entry i of the table at 0x80154350: the model keeps entry 0 in track_801527A4 and entry 1 in unk_80154188; NULL: no member */
static s32 *hud_slot(s32 i)
{
    switch (i) {
    case 0: return &track_801527A4.unk_0_s32;
    case 1: return &unk_80154188.unk_1CC;
    default: return NULL;
    }
}

/* race_hud_release @ 0x800D58CC */
void race_hud_release(void)
{
    s32 i;
    if (race_hud.blit_main != 0) {
        ui_boxes_release_all(1);
        RemoveBlit(race_hud.blit_main);
        race_hud.blit_main = 0;
        i = 0;
        if (nplayers > 0) {
            do {
                s16 node = track_801527A4.unk_0_s16;
                s32 *slot = hud_slot(i);
                if (slot != NULL) {
                    *slot = 0;
                }
                if (node != -1) {
                    scene_node_free(node, 0, 0);
                    track_801527A4.unk_0_s16 = -1;
                }
                if (coin_icons.icon1_handle != -1) {
                    node = coin_icons.icon1_handle;
                    scene_node_free(node, 0, 0);
                    coin_icons.icon1_handle = -1;
                }
                i = i + 1;
            } while (i < nplayers);
        }
        unk_80154188.unk_1D8 = 0;
    }
    if (race_hud.blit_standard != 0) {
        RemoveBlit(race_hud.blit_standard);
        race_hud.blit_standard = 0;
    }
    if (game_mode == 6 || game_mode == 4) {
        (void)pp_call_i(0x8039244Cu, "", "func_8039244c", 0);
    }
}

PPRet pp_thunk_race_hud_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_hud_release();
    return r;
}
const PPPortInfo pp_info_race_hud_release = { "race_hud_release", 0x800D58CCu, "", 'v', 32, pp_thunk_race_hud_release, 'g' };
