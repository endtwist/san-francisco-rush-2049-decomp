/*
 * cam_view_follow — per-view camera: points a view at a car and sets its lag.
 *
 * When a matrix is given it applies car_matrix_frame_scale. The lag factor
 * 0x80152708[slot] is 0 when the car status (s16 at 0x8014A914 + 2056 * car) is
 * non-negative, otherwise 0.6 times the blend 0x80152720[slot]; it is then
 * scaled by 0.75, 0.6 or 0.5 for quality values 3, 4 and 5 (0x8002EB98). The
 * camera position (+132 of the 152-byte camera at 0x80150B70) moves toward its
 * target and the view direction (the vector to the car) is normalised into the
 * camera matrix at +96.
 *
 * ROM: 0x800E8D50 (448 bytes)
 */
#include "pp_rt.h"

void pp_cam_view_follow(u32 object, u32 carpos, u32 matrix, u32 res);

/* cam_view_follow @ 0x800E8D50 */
void pp_cam_view_follow(u32 object, u32 carpos, u32 matrix, u32 res)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        s32 slot = pp_ld_s8(object + 860 /*.slot*/);
        if (matrix)
            pp_call_v(0x800E8CB8u, "iii", "car_matrix_frame_scale", 3, pp_ai(object), pp_ai(carpos), pp_ai(matrix));
        if (pp_ld_s16(0x8014A914u + (u32)pp_ld_s8(object + 859 /*.car*/) * 2056u + 0 /*.status*/) >= 0)
            {
                pp_st_f32(0x80152708u + (u32)slot * 4u, 0.0f);
            }
        else
            {
                pp_st_f32(0x80152708u + (u32)slot * 4u, pp_ld_f32(0x80152720u + (u32)slot * 4u) * 0.6f);
                if (pp_ld_s32(0x8002EB98u) == 3)
                    pp_st_f32(0x80152708u + (u32)slot * 4u, pp_ld_f32(0x80152708u + (u32)slot * 4u) * 0.75f);
                else
                    if (pp_ld_s32(0x8002EB98u) == 4)
                        pp_st_f32(0x80152708u + (u32)slot * 4u, pp_ld_f32(0x80152708u + (u32)slot * 4u) * 0.6f);
                    else
                        if (pp_ld_s32(0x8002EB98u) == 5)
                            pp_st_f32(0x80152708u + (u32)slot * 4u, pp_ld_f32(0x80152708u + (u32)slot * 4u) * 0.5f);
            }
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(0x80150B70u + (u32)slot * 152u + 132 /*.position*/ + (u32)i * 4u, pp_ld_f32(0x80150B70u + (u32)slot * 152u + 132 /*.position*/ + (u32)i * 4u) * pp_ld_f32(0x80152708u + (u32)slot * 4u) + (pp_ld_f32(carpos + (u32)i * 4u) + pp_ld_f32(res + (u32)i * 4u)) * (1.0f - pp_ld_f32(0x80152708u + (u32)slot * 4u)));
                pp_st_f32(_fp + 0 + (u32)i * 4u, pp_ld_f32(carpos + (u32)i * 4u) - pp_ld_f32(0x80150B70u + (u32)slot * 152u + 132 /*.position*/ + (u32)i * 4u));
            }
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai(_fp + 0), pp_ai(0x80150B70u + (u32)slot * 152u + 96 /*.matrix*/));
    }
}

PPRet pp_thunk_cam_view_follow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_cam_view_follow(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_cam_view_follow = { "cam_view_follow", 0x800E8D50u, "iiii", 'v', 32, pp_thunk_cam_view_follow, 'g' };
