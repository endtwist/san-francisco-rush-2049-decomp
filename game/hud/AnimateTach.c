/*
 * AnimateTach — blit callback of the rev meter.
 *
 * AnimID gives the player slot (bits 4..7) and the part (bits 0..3). Hidden when the slot is beyond the player count, the option 0x8015B25C is off, or
 * the car is flagged or finished. It picks the texture for two players (0x80120D9C) or three or more (0x80120DAC), places the blit at the player's
 * anchor (0x80115B68), and for part 1 crops its right edge to |engine value| * 1.35e-4 (at most 1) of its width, so the bar follows the revs.
 *
 * ROM: 0x800EF62C (712 bytes)
 * Native: the blit is a Blit record; the anchor table is tach_anchor[players - 1] (spec: 4 rows of 4 x / y pairs); the texture names are entries of the pool hud_text
 * (their addresses go to RenameBlit); the engine value is the revs member of the car record.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
void pp_RenameBlit(Blit *blit, u32 name, s32 preserve);

#define TEXT_TACH_2P 0x00 /* offsets in hud_text of the rev meter texture names for two players and for three or more */
#define TEXT_TACH_3P 0x10

s32 pp_AnimateTach(Blit *blt);

s32 pp_AnimateTach(Blit *blt)
{
    s32 slot;
    s32 kind;
    s32 hide;
    f32 amount;
    const HudAnchorRow *anchor;

    slot = (s32)((blt->anim_id & 240) >> 4);
    kind = (s32)(blt->anim_id & 15);
    if (slot >= nplayers) {
        if (slot >= num_humans)
            blt->anim_func = 0;
        if (blt->hide != 1) {
            blt->hide = 1;
            UpdateBlit(nat_map_n64(blt));
        }
        return 1;
    }
    hide = hud_8015B25C.tach_on == 0 || NAT_AT(cars, slot).autotrans != 0 || NAT_AT(game_car, cars[slot].slot_7C6).place_locked_EF == 1;
    if (hide != blt->hide) {
        blt->hide = (s8)hide;
        UpdateBlit(nat_map_n64(blt));
    }
    if (blt->hide)
        return 1;
    if (nplayers == 2)
        pp_RenameBlit(blt, nat_map_n64(&hud_text[TEXT_TACH_2P]), 0);
    else if (nplayers >= 3)
        pp_RenameBlit(blt, nat_map_n64(&hud_text[TEXT_TACH_3P]), 0);
    anchor = &NAT_AT(tach_anchor, nplayers - 1);
    blt->x = (s16)(anchor->x[nat_idx(slot, 4)] - pp_div_s32(blt->width, 2));
    blt->y = (s16)anchor->y[slot];
    if (kind == 0)
        blt->bot = (s16)(pp_div_s32(blt->height, 2) - 1);
    else if (kind == 1) {
        amount = ((f32)(s32)cars[slot].rpm * 1.35f) * 0.0001f;
        if (amount < 0.0f)
            amount = -amount;
        if (amount > 1.0f)
            amount = 1.0f;
        blt->right = (s16)pp_f2i_s32((f32)(blt->width - 1) * amount);
        blt->top = (s16)pp_div_s32(blt->height, 2);
        blt->bot = (s16)(blt->height - 1);
    }
    blt->alpha = 254;
    UpdateBlit(nat_map_n64(blt));
    return 1;
}

PPRet pp_thunk_AnimateTach(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateTach((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_AnimateTach = { "AnimateTach", 0x800EF62Cu, "i", 'i', 32, pp_thunk_AnimateTach, 'g' };
