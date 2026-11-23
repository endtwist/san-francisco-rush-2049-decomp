/*
 * race_hud_release — releases the records screen's blits and scene nodes.
 *
 * Takes no arguments. If the blit handle at 0x80154198 is set, it calls
 * pp_ui_boxes_release_all(1), removes that blit (RemoveBlit) and clears the handle.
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
void pp_ui_boxes_release_all(s32 arg0);
void RemoveBlit(Blit *blit);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void battle_hud_teardown(void);   /* battle overlay (battle/src/battle_core.c) */

void race_hud_release(void);

/* entry i of the table at 0x80154350 (the INSERT RUMBLE PAK prompt box of player i; the word after the four entries, 0x80154360, is cleared too) */
static RumbleBoxSlot *hud_slot(s32 i)
{
    return (i >= 0 && i < 4) ? &rumble_box[i] : NULL;
}

/* race_hud_release @ 0x800D58CC */
void race_hud_release(void)
{
    s32 i;
    if (race_hud.blit_main != 0) {
        pp_ui_boxes_release_all(1);
        RemoveBlit((Blit *)nat_map_host(race_hud.blit_main));
        race_hud.blit_main = 0;
        i = 0;
        if (nplayers > 0) {
            do {
                s16 node = hud_coin_icon[0].handle;
                RumbleBoxSlot *slot = hud_slot(i);
                if (slot != NULL) {
                    slot->box = NULL;
                }
                if (node != -1) {
                    scene_node_free(node, 0, 0);
                    hud_coin_icon[0].handle = -1;
                }
                if (hud_coin_icon[1].handle != -1) {
                    node = hud_coin_icon[1].handle;
                    scene_node_free(node, 0, 0);
                    hud_coin_icon[1].handle = -1;
                }
                i = i + 1;
            } while (i < nplayers);
        }
        rumble_box[4].box = NULL;
    }
    if (race_hud.blit_standard != 0) {
        RemoveBlit((Blit *)nat_map_host(race_hud.blit_standard));
        race_hud.blit_standard = 0;
    }
    if (game_mode == 6 || game_mode == 4) {
        battle_hud_teardown();
    }
}

PPRet pp_thunk_race_hud_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_hud_release();
    return r;
}
const PPPortInfo pp_info_race_hud_release = { "race_hud_release", 0x800D58CCu, "", 'v', 32, pp_thunk_race_hud_release, 'g' };
