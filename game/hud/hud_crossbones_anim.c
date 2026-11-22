/*
 * hud_crossbones_anim — blit callback of the crossbones marker.
 *
 * Hidden unless elimination_rule (0x80142760) is nonzero, the blit's player index is below the player count and that player's car is not finished. When shown it is
 * centred horizontally on the player's anchor (crossbones_pos) and placed at its y, then UpdateBlit runs.
 *
 * ROM: 0x80105DA8 (256 bytes)
 * Native: the blit is a Blit record (anim_id is the player index); the anchor is crossbones_pos[(players - 1) * 4 + player]. UpdateBlit still takes the
 * N64 address of the blit (nat_map_n64) until it is called natively. A player index at or above the car table, or a player count outside 1..4,
 * is a fault (NAT_AT): the original read the words behind the tables.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "hud/blit_native.h"

s32 pp_hud_crossbones_anim(Blit *blit);

s32 pp_hud_crossbones_anim(Blit *blit)
{
    u32 player = blit->anim_id;
    const SpeedoSlot *anchor;

    if (elimination_rule == 0 || player >= (u32)nplayers || NAT_AT(game_car, NAT_AT(cars, player).slot_7C6).place_locked_EF == 1) {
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

PPRet pp_thunk_hud_crossbones_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_crossbones_anim((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hud_crossbones_anim = { "hud_crossbones_anim", 0x80105DA8u, "i", 'i', 32, pp_thunk_hud_crossbones_anim, 'g' };
