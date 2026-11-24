/*
 * race_hud_release — releases the records screen's blits and scene nodes.
 *
 * Takes no arguments. If the main HUD blit (race_hud.blit_main) is set, it releases all UI boxes, removes that blit (RemoveBlit) and
 * clears the handle. For each player it clears the next rumble prompt box slot and frees the scene node of the first coin icon and
 * then that of the second, marking each id -1; the first coin icon's node is read again at every pass without moving on, so the
 * first pass frees it and the others find -1. Then it clears the fifth rumble box slot. The standard blit is removed the same way.
 * When the game mode is 4 or 6 it finally tears down the battle HUD overlay. The model has the first four rumble box slots only;
 * the table's players beyond them have nothing to clear.
 *
 * ROM: 0x800D58CC (312 bytes)
 */
#include "native/types.h"
void pp_ui_boxes_release_all(s32 arg0);
void RemoveBlit(Blit *blit);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void battle_hud_teardown(void);   /* battle overlay (battle/src/battle_core.c) */

void race_hud_release(void);

/* the INSERT RUMBLE PAK prompt box of player i */
static RumbleBoxSlot *hud_slot(s32 i)
{
    return (i >= 0 && i < 4) ? &rumble_box[i] : NULL;
}

void race_hud_release(void)
{
    s32 i;

    if (race_hud.blit_main != NULL) {
        pp_ui_boxes_release_all(1);
        RemoveBlit(race_hud.blit_main);
        race_hud.blit_main = NULL;
        for (i = 0; i < nplayers; i++) {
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
        }
        rumble_box[4].box = NULL;
    }
    if (race_hud.blit_standard != NULL) {
        RemoveBlit(race_hud.blit_standard);
        race_hud.blit_standard = NULL;
    }
    if (game_mode == 6 || game_mode == 4) {
        battle_hud_teardown();
    }
}
