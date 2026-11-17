/*
 * skid_quad_init — starts the quad of a skid mark under one wheel.
 *
 * slot is the skid slot, player the car index, wheel the tire index and color
 * the RGB of the mark. It takes the slot position from the wheel position,
 * puts the left and right edge points 0.75 of the axle vector either side of
 * it (the axle runs from wheel|1 to wheel&2, corrected for wheel height) and
 * lifts both by a small constant (0x80123C08) to keep them off the road. The
 * effect object gets the current timer_sec, the colour with alpha 192, and its
 * display-list record is set from the quad.
 *
 * ROM: 0x800AF8C0 (452 bytes)
 */
#include "pp_rt.h"

void pp_skid_quad_init(u32 slot, s16 player, u32 wheel, u32 color);

/* skid_quad_init @ 0x800AF8C0 */
void pp_skid_quad_init(u32 slot, s16 player, u32 wheel, u32 color)
{
    PP_FRAME(_fp, 24);
    {
        u32 m = 0x8014A250u + (u32)player * 2056u;
        u32 obj = pp_ld_u32(slot + 0 /*.obj*/);
        s16 i;
        f32 up;
        f32 wid;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel | 1) * 12u + 0 * 4u) - pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel & 2) * 12u + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel | 1) * 12u + 1 * 4u) - pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel & 2) * 12u + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel | 1) * 12u + 2 * 4u) - pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + (wheel & 2) * 12u + 2 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + (pp_ld_f32(m + 1884 /*.wheelHeight*/ + (wheel | 1) * 4u) - pp_ld_f32(m + 1884 /*.wheelHeight*/ + (wheel & 2) * 4u)));
        pp_call_v(0x8008B474u, "ii", "vector_copy_scale", 2, pp_ai(_fp + 0), pp_ai(_fp + 12));
        for (i = 0; i < 3; i++)
            {
                wid = pp_ld_f32(_fp + 12 + (u32)i * 4u) * 0.75f;
                pp_st_f32(slot + 16 /*.pos*/ + (u32)i * 4u, pp_ld_f32(0x80152818u + (u32)player * 952u + 116 /*.wheelPos*/ + wheel * 12u + (u32)i * 4u));
                pp_st_f32(slot + 68 /*.left*/ + (u32)i * 4u, pp_ld_f32(slot + 16 /*.pos*/ + (u32)i * 4u) - wid);
                pp_st_f32(slot + 80 /*.right*/ + (u32)i * 4u, pp_ld_f32(slot + 16 /*.pos*/ + (u32)i * 4u) + wid);
            }
        up = pp_ld_f32(0x80123C08u);
        pp_st_f32(slot + 68 /*.left*/ + 1 * 4u, pp_ld_f32(slot + 68 /*.left*/ + 1 * 4u) + up);
        pp_st_f32(slot + 80 /*.right*/ + 1 * 4u, pp_ld_f32(slot + 80 /*.right*/ + 1 * 4u) + up);
        pp_st_f32(obj + 8 /*EffectObj.f8*/, pp_ld_f32(0x8002EB90u + 0 * 4u));
        pp_st_u8(obj + 28 /*EffectObj.color*/ + 0 * 1u, pp_ld_u8(color + 0 * 1u));
        pp_st_u8(obj + 28 /*EffectObj.color*/ + 1 * 1u, pp_ld_u8(color + 1 * 1u));
        pp_st_u8(obj + 28 /*EffectObj.color*/ + 2 * 1u, pp_ld_u8(color + 2 * 1u));
        pp_st_u8(obj + 28 /*EffectObj.color*/ + 3 * 1u, 192);
        pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai(pp_ld_u32(obj + 12 /*EffectObj.dl*/)), pp_ai(4), pp_ai(slot + 44 /*.quad*/), pp_ai(0), pp_ai(obj + 28 /*EffectObj.color*/), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_skid_quad_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_skid_quad_init(a[0].v.i, (s16)a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_skid_quad_init = { "skid_quad_init", 0x800AF8C0u, "iiii", 'v', 32, pp_thunk_skid_quad_init, 'g' };
