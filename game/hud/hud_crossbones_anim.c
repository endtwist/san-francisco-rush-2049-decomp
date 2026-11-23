/*
 * hud_crossbones_anim — blit callback of the crossbones marker.
 *
 * Hidden unless elimination_rule is nonzero, the blit's player index is below the player count and that player's car is not finished. When shown
 * it is centred horizontally on the player's anchor (crossbones_pos[(players - 1) * 4 + player]) and placed at its y, then UpdateBlit runs. The
 * blit is a Blit record (anim_id is the player index). A player index at or above the car table, or a player count outside 1..4, is a fault
 * (NAT_AT): the original read the words behind the tables.
 *
 * ROM: 0x80105DA8 (256 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "hud/blit_native.h"

s32 pp_hud_crossbones_anim(Blit *blit);

s32 pp_hud_crossbones_anim(Blit *blit)
{
    u32 player = blit->anim_id;
    const SpeedoSlot *anchor;

    if (elimination_rule == 0 || player >= (u32)nplayers || NAT_AT(game_car, NAT_AT(cars, player).slot).place_locked == 1) {
        if (blit->hide != 1) {
            blit->hide = 1;
            pp_UpdateBlit(blit);
        }
        return blit->hide;
    }
    anchor = &NAT_AT(crossbones_pos, (nplayers - 1) * 4 + (s32)player);
    blit->x = (s16)(anchor->x - blit->width / 2);
    blit->y = (s16)anchor->y;
    pp_UpdateBlit(blit);
    return 1;
}
