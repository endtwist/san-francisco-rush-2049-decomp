/*
 * AnimateTraffic — blit callback of the other-car markers.
 *
 * AnimID gives the viewing player (bits 8..11) and the tracked slot (bits 0..3). Hidden when the viewer is beyond the player count, in the debug state, with fewer
 * than two players, with the option 0x80156CE8 off, when the viewer's car is finished, when the slot has no car in the game, or when a non-viewer car is not
 * tracked (race_car_tracked). Otherwise it scales the marker from the blit width and places it for that viewer.
 *
 * ROM: 0x80108F40 (1320 bytes)
 * Native: the blit is a Blit record, the cars are cars[] / game_car[], the viewer anchor is radar_anchor[players - 1] (spec) and the radar size radar_w /
 * radar_h. mat3_mul_vec3 is still a registry call on addresses: the relative position and the result go through the frame slots of the unconverted port
 * (24-byte frame, vectors at offsets 12 and 0; audio/nat_frame.h), which disappear when it takes the locals.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"

static s32 pp_Hidden(Blit *blt, s32 hide);
s32 pp_AnimateTraffic(Blit *blt);

#define CAR_N64_SIZE 2056u        /* the N64 record of a car */
#define CAR_IN_GAME_OFFSET 0x7C8u

/* Is the slot's car in the game? The marker table names slots past the end of cars[] (the radar draws one marker per descriptor): the original reads the halfword at the
 * same offset of the memory that follows the array, and that memory is read as it is. */
static s32 slot_in_game(s16 slot)
{
    u32 a;

    if (slot >= 0 && slot < 6)
        return NAT_AT(cars, slot).in_game_7C8 != 0;
    a = nat_map_n64(&cars[0]) + (u32)(s32)slot * CAR_N64_SIZE + CAR_IN_GAME_OFFSET;
    return (s16)(nat_peek_u32(a & ~3u) >> ((a & 2u) ? 0 : 16)) != 0;
}

static s32 pp_Hidden(Blit *blt, s32 hide)
{
    if (hide != blt->hide) {
        blt->hide = (s8)hide;
        UpdateBlit(nat_map_n64(blt));
    }
    return blt->hide;
}

s32 pp_AnimateTraffic(Blit *blt)
{
    s32 view;
    s16 slot;
    s32 width;
    s32 height;
    f32 scale;
    u32 rel;
    u32 out;
    const CarData *gc;
    const CarData *view_car;
    const Car *m;
    const HudAnchorRow *anchor;

    view = (s32)((blt->anim_id >> 8) & 15);
    width = pp_f2i_s32((f32)(s32)blt->width * 0.125f);
    height = blt->height;
    if (view >= nplayers || (gstate & 8) || track_801527A4.nslots < 2) {
        blt->anim_func = 0;
        return pp_Hidden(blt, 1);
    }
    slot = (s16)(blt->anim_id & 15);
    if (pp_Hidden(blt, !unk_80156CBC.unk_2C || NAT_AT(game_car, view).place_locked_EF == 1))
        return 1;
    if (!slot_in_game(slot)) {
        blt->anim_func = 0;
        return pp_Hidden(blt, 1);
    }
    if (pp_Hidden(blt, slot != view && !rom_race_car_tracked(slot)))
        return 1;
    m = &NAT_AT(cars, slot);
    gc = &NAT_AT(game_car, slot);
    view_car = &game_car[view];
    rel = nat_map_n64(NAT_FRAME_SLOT(24, 12));
    out = nat_map_n64(NAT_FRAME_SLOT(24, 0));
    nat_st_f32(rel + 0, gc->pos[0] - view_car->pos[0]);
    nat_st_f32(rel + 4, gc->pos[1] - view_car->pos[1]);
    nat_st_f32(rel + 8, gc->pos[2] - view_car->pos[2]);
    mat3_mul_vec3(rel, out, nat_map_n64(&view_car->matrix[0]));
    blt->x = pp_f2i_s16((f32)radar_w * 0.5f);
    blt->y = 16;
    if (mirror_b.unk_0_0) {
        scale = 1.0f / 4.8e2f;
        blt->x = pp_cv_s16((f32)blt->x + (-nat_ld_f32(out + 0) * scale) * (f32)radar_w);
    } else {
        scale = 1.0f / 4.8e2f;
        blt->x = pp_cv_s16((f32)blt->x + (nat_ld_f32(out + 0) * scale) * (f32)radar_w);
    }
    blt->y = pp_cv_s16((f32)blt->y + (nat_ld_f32(out + 8) * -scale) * (f32)radar_h);
    if (pp_Hidden(blt, blt->x < width || blt->x > radar_w - width || blt->y < height || blt->y > radar_h - height))
        return 1;
    anchor = &NAT_AT(radar_anchor, nplayers - 1);
    blt->x = (s16)(blt->x + anchor->x[nat_idx(view, 4)]);
    blt->y = (s16)(blt->y + anchor->y[view]);
    if (m->kind == 2)
        stat_race_update(nat_map_n64(blt), (s32)m->slot_7C6, pp_f2i_s32((f32)(s32)blt->width * 0.125f), (s32)blt->height);
    else if (m->kind == 1)
        stat_race_update(nat_map_n64(blt), 5, pp_f2i_s32((f32)(s32)blt->width * 0.125f), (s32)blt->height);
    blt->x = (s16)(blt->x - pp_div_s32(width, 2));
    blt->y = (s16)(blt->y - pp_div_s32(height, 2));
    UpdateBlit(nat_map_n64(blt));
    return 1;
}

PPRet pp_thunk_AnimateTraffic(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateTraffic((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_AnimateTraffic = { "AnimateTraffic", 0x80108F40u, "i", 'i', 32, pp_thunk_AnimateTraffic, 'g' };
