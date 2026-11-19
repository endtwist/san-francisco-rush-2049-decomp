/*
 * hud_odometer_anim — blit callback of one odometer digit.
 *
 * AnimID gives the player slot (bits 4..7) and the digit (bits 0..3). The distance of the player's race record (game_car[].odo) is divided by 0.6 when the
 * units flag options.metric is set. The blit hides when the slot is beyond the player count or the game mode is 5, otherwise it is placed from the table
 * odometer_pos and shows its digit.
 *
 * ROM: 0x80106D94 (1604 bytes)
 * Native: the blit is a Blit record; the anchor is odometer_pos[(players - 1) * 4 + slot]. The original read the distance before the hide test; here
 * it is read after it, since the early exit does not use it (the slot of a hidden blit may be past the six car records). A slot or player count outside
 * the tables is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

s32 pp_hud_odometer_anim(Blit *blt);

s32 pp_hud_odometer_anim(Blit *blt)
{
    s32 slot;
    s32 digit;
    s32 itenths;
    s32 hide;
    f32 dist;
    f32 frac;
    f32 tenths;
    s32 half;
    const SpeedoSlot *anchor;

    slot = (s32)((blt->anim_id & 240) >> 4);
    digit = (s32)(blt->anim_id & 15);
    frac = 0.0f;
    if (!(slot < nplayers) || game_mode == 5) {
        blt->anim_func = 0;
        if (blt->hide != 1) {
            blt->hide = 1;
            UpdateBlit(nat_map_n64(blt));
        }
        return 1;
    }
    dist = NAT_AT(game_car, slot).odo;
    if (options.metric) {
        dist = dist / 0.6f;
    }
    hide = hud_8015F734.odometer_on == 0 || NAT_AT(game_car, NAT_AT(cars, slot).slot_7C6).place_locked_EF == 1;
    if (hide != blt->hide) {
        blt->hide = (s8)hide;
        UpdateBlit(nat_map_n64(blt));
    }
    hide = blt->hide;
    if (hide) {
        return 1;
    }
    tenths = dist / 528.0f;
    itenths = pp_f2i_s32(tenths);
    if (itenths % 10 == 9) {
        frac = tenths - (f32)itenths;
    }
    anchor = &NAT_AT(odometer_pos, (nplayers - 1) * 4 + slot);
    half = blt->width / 2;
    switch (digit) {
    case 0:
        blt->x = (s16)(anchor->x - half * 2);
        blt->y = (s16)anchor->y;
        blt->left = 0;
        blt->top = (s16)((pp_f2i_s32(dist / 5.28e5f) % 10) * half);
        if (pp_f2i_s32(dist / 5.28e4f) % 10 == 9 && pp_f2i_s32(dist / 5.28e3f) % 10 == 9 && itenths % 10 == 9) {
            blt->top = pp_f2i_s16((f32)(s32)blt->top + frac * (f32)half);
        }
        break;
    case 1:
        blt->x = (s16)(anchor->x - half);
        blt->y = (s16)anchor->y;
        blt->left = 0;
        blt->top = (s16)((pp_f2i_s32(dist / 5.28e4f) % 10) * half);
        if (pp_f2i_s32(dist / 5.28e3f) % 10 == 9 && itenths % 10 == 9) {
            blt->top = pp_f2i_s16((f32)(s32)blt->top + frac * (f32)half);
        }
        break;
    case 2:
        blt->x = (s16)anchor->x;
        blt->y = (s16)anchor->y;
        blt->left = 0;
        blt->top = (s16)((pp_f2i_s32(dist / 5.28e3f) % 10) * half);
        if (itenths % 10 == 9) {
            blt->top = pp_f2i_s16((f32)(s32)blt->top + frac * (f32)half);
        }
        break;
    case 3:
        blt->x = (s16)(anchor->x + half);
        blt->y = (s16)anchor->y;
        blt->left = (s16)half;
        blt->top = pp_f2i_s16((f32)half * (((f32)(itenths % 10) + tenths) - (f32)itenths));
        break;
    }
    blt->right = (s16)(blt->left + blt->width / 2 - 1);
    blt->bot = (s16)(blt->top + blt->width / 2 - 1);
    UpdateBlit(nat_map_n64(blt));
    return 1;
}

PPRet pp_thunk_hud_odometer_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_odometer_anim((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hud_odometer_anim = { "hud_odometer_anim", 0x80106D94u, "i", 'i', 32, pp_thunk_hud_odometer_anim, 'g' };
