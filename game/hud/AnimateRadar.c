/*
 * AnimateRadar — blit callback of the radar.
 *
 * Hidden when its index is beyond the player count, in the debug state, or when fewer than two players share the screen (0x801543CA), when
 * the option 0x80156CE8 is off or the player's car is finished. When shown it is placed at the per-player anchor (0x80116028); with two or more
 * players it is renamed to the texture at 0x80120E34 with alpha 96. It records the blit's width and height in 0x8011617C and 0x80116180.
 *
 * ROM: 0x80108DA8 (408 bytes)
 * Native: the blit is a Blit record; the anchor table is radar_anchor[players - 1] (spec: 4 rows of 4 x / y pairs); the texture name is the ROM string
 * address RenameBlit takes.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#include "hud/blit_native.h"
void pp_RenameBlit(Blit *blit, const u8 *name, s32 preserve);

#define TEXT_RADAR_TEXTURE 0x98 /* offset in hud_text of the radar texture name for two or more players */

s32 pp_AnimateRadar(Blit *node);

s32 pp_AnimateRadar(Blit *node)
{
    s32 index;
    s32 hidden;
    const HudAnchorRow *anchor;

    index = (s32)node->anim_id;
    if (index >= nplayers || (gstate & 8) || track_state_block.nslots < 2) {
        node->anim_func = NULL;
        if (node->hide != 1) {
            node->hide = 1;
            pp_UpdateBlit(node);
        }
        return node->hide;
    }
    hidden = scene_misc_state.radar_on == 0;
    if (hidden == 0)
        hidden = NAT_AT(game_car, index).place_locked == 1;
    if (hidden != node->hide) {
        node->hide = (s8)hidden;
        pp_UpdateBlit(node);
    }
    if (node->hide != 0)
        return 1;
    anchor = &NAT_AT(radar_anchor, nplayers - 1);
    node->x = (s16)anchor->x[nat_idx(index, 4)];
    node->y = (s16)anchor->y[index];
    if (nplayers >= 2) {
        pp_RenameBlit(node, &hud_text[TEXT_RADAR_TEXTURE], 0);
        node->alpha = 96;
    }
    pp_UpdateBlit(node);
    radar_w = node->width;
    radar_h = node->height;
    return 1;
}

PPRet pp_thunk_AnimateRadar(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateRadar((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_AnimateRadar = { "AnimateRadar", 0x80108DA8u, "i", 'i', 32, pp_thunk_AnimateRadar, 'g' };
