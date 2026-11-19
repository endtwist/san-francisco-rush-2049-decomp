/*
 * car_shadow_quad_update — per-frame update of the car's ground quad.
 *
 * Visual record callback (v = the car's slot record, op = 0 frees it: the polygon record of its handle is released). Otherwise the quad
 * is hidden (flag 0x8000 set) when the wheel air distances differ by more than 20, when the car's hidden byte is set, or in related
 * states. If it is shown, the four corners start at the car's tire positions lowered by the air distance (clamped at 0) plus a margin up
 * to 2, are stretched by a per-body-type scale table (arr_8011F914, 16 bytes per body type, type 13 when car flag 16 is set), and are
 * passed to poly_record_set. The shadow alpha is 255 minus the mean air distance times 8 (clamped to 20..255), at most 192. The car's
 * player bit in the record flags is cleared or set according to the car state bytes slot_35C and render_state.
 *
 * Native: the record is the CarSlot of the car (its handle is the polygon record, its index the car), the car and its model are
 * game_car[] and cars[]; the corners are a local array. poly_record_set still takes N64 addresses (the polygon record, the corner
 * array of the original's frame, the colour word): the corners are written to the cells of that frame for the call (nt_frame_base).
 *
 * ROM: 0x8008D120 (1424 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b5.h"
#include "render/car_native.h"
#include "rom_calls.h"

#undef car_shadow_quad_update /* rom_calls.h: the registry call macro of this function */

#define CAR_SHADOW_COLOUR 0x8011AD8Cu      /* the colour word of the shadow polygon: RGB constant, alpha in the last byte (car_shadow_alpha) */

void car_shadow_quad_update(CarSlot *v, s16 op);

void car_shadow_quad_update(CarSlot *v, s16 op)
{
    u32 fp = nt_frame_base(112);        /* where the original kept its locals: the corners at +48 */
    f32 wd[4];                          /* the wheel air distances, clamped at 0 */
    f32 quad[4][3];
    f32 d1;
    f32 offset;
    f32 fscale;
    f32 bscale;
    f32 len;
    s16 i;
    s16 whl;
    s32 body;
    s32 car;
    Car *m;
    CarData *gc;
    PolyRecord *poly;
    const arr_8011F914_t *scale;

    if (op == 0) {
        if (v->handle >= 0)
            poly_record_free(nat_map_n64(&poly_records[nat_idx(v->handle, 200)]));
        v->cb = 0;
        v->handle = -1;
        return;
    }
    car = (s32)nat_idx(v->index, 6);
    gc = &game_car[car];
    m = &cars[car];
    poly = &poly_records[nat_idx(v->handle, 200)];
    d1 = m->airdist_76C[3] - m->airdist_76C[1];
    offset = m->airdist_76C[2] - m->airdist_76C[0];
    fscale = m->airdist_76C[1] - m->airdist_76C[0];
    bscale = m->airdist_76C[3] - m->airdist_76C[2];
    if (fabsf(d1) > (f32)20 || fabsf(offset) > (f32)20 || fabsf(fscale) > (f32)20 || fabsf(bscale) > (f32)20 || gc->hidden != 0
        || m->respawn > -1 || (gc->flags_E8 & 8) || unk_801403DC.unk_3C != 0 || m->hide_car_7DF_) {
        poly->flags = (u16)(poly->flags | 32768);
        return;
    }
    for (d1 = (f32)(i = 0); i < 4; i++) {
        wd[i] = m->airdist_76C[i];
        d1 = d1 + wd[i];
        if (wd[i] < 0.0f)
            wd[i] = 0.0f;
    }
    d1 = d1 * 0.25f;
    for (i = 0; i < 4; i++) {
        f32 *tp[3];

        whl = (s16)(i < 2 ? (s32)i : 5 - i);
        car_tirepos(gc, whl, tp);
        offset = wd[whl] > 1.0e1f ? 2.0f : wd[whl] * 0.1f + 1.0f;
        quad[i][0] = *tp[0];
        quad[i][1] = (*tp[1] - wd[whl]) + offset;
        quad[i][2] = *tp[2];
    }
    if (gc->flags_E8 & 16)
        body = 13;
    else
        body = m->car_type;
    scale = &arr_8011F914[nat_idx(body, 28)];
    fscale = scale->unk_0;
    bscale = scale->unk_4;
    for (i = 0; i < 3; i++) {
        len = quad[0][i] - quad[1][i];
        quad[0][i] = quad[0][i] + len * fscale;
        quad[1][i] = quad[1][i] - len * fscale;
        len = quad[3][i] - quad[2][i];
        quad[3][i] = quad[3][i] + len * bscale;
        quad[2][i] = quad[2][i] - len * bscale;
    }
    fscale = scale->unk_8;
    bscale = scale->unk_C;
    for (i = 0; i < 3; i++) {
        len = quad[0][i] - quad[3][i];
        quad[0][i] = quad[0][i] + len * fscale;
        quad[3][i] = quad[3][i] - len * bscale;
        len = quad[1][i] - quad[2][i];
        quad[1][i] = quad[1][i] + len * fscale;
        quad[2][i] = quad[2][i] - len * bscale;
    }
    poly->flags = (u16)(poly->flags & 32767);
    car_shadow_alpha = pp_f2i_u8(255.0f - (d1 * 8.0f < 2.0e1f ? 2.0e1f : (d1 * 8.0f > 255.0f ? 255.0f : d1 * 8.0f)));
    if (car_shadow_alpha > 192)
        car_shadow_alpha = 192;
    i = gc->slot_35C;
    if (i >= 0 && (gc->render_state == 0 || gc->render_state == 1)) {
        i = (s16)~(1 << i);
        poly->flags = (u16)(i & poly->flags);
    } else {
        poly->flags = (u16)(poly->flags | 15);
    }
    nat_st_f32v(fp + 48, &quad[0][0], 12);
    poly_record_set(nat_map_n64(poly), 4, fp + 48, 0, CAR_SHADOW_COLOUR, 0, 0);
}

PPRet pp_thunk_car_shadow_quad_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_shadow_quad_update(car_slot_at(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_shadow_quad_update = { "car_shadow_quad_update", 0x8008D120u, "ii", 'v', 32, pp_thunk_car_shadow_quad_update, 'g' };
