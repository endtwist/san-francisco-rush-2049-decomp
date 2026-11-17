/*
 * cam_path_follow — camera mode that follows a route point ahead of the car.
 *
 * With update == 0 it initialises the slot's route position (s16 0x801391E8 and
 * 0x80138668, track 0x80138878, timers 0x801392B8 and 0x80139308). Otherwise
 * it advances along the path points (path_section_next, 8-byte points at
 * 0x8012E5E8) by a distance that depends on elapsed time and car speed, raises
 * the target 10 units, subtracts the camera position and calls cam_view_follow
 * with the resulting vector. The blend 0x80152720[slot] is zeroed.
 *
 * ROM: 0x800E8F10 (804 bytes)
 */
#include "pp_rt.h"

void pp_cam_path_follow(s16 update, u32 object, u32 position, u32 matrix);

/* cam_path_follow @ 0x800E8F10 */
void pp_cam_path_follow(s16 update, u32 object, u32 position, u32 matrix)
{
    PP_FRAME(_fp, 24);
    {
        s8 slot = pp_ld_s8(object + 860 /*.slot*/);
        s32 next;
        s16 previous;
        s16 track;
        f32 amount;
        f32 length;
        if (!update)
            {
                pp_st_s16(0x80138668u + (u32)slot * 2u, pp_st_s16(0x801391E8u + (u32)slot * 2u, (s16)pp_f2i_s32(pp_ld_f32(position + 0 * 4u))));
                pp_st_s16(0x80138878u + (u32)slot * 2u, pp_ld_s16(object + 828 /*.track*/));
                pp_st_f32(0x801392B8u + (u32)slot * 4u, pp_ld_f32(0x801543CCu));
                pp_st_f32(0x80139308u + (u32)slot * 4u, 0.0f);
            }
        else
            {
                if (pp_ld_f32(0x801392B8u + (u32)slot * 4u) > pp_ld_f32(0x801543CCu))
                    pp_st_f32(0x801392B8u + (u32)slot * 4u, 0.0f);
                track = pp_ld_s16(0x80138878u + (u32)slot * 2u);
                amount = (pp_ld_f32(0x801543CCu) - pp_ld_f32(0x801392B8u + (u32)slot * 4u)) * (1.0e2f + (f32)(pp_ld_s16(object + 248 /*.speed*/) >> 2) * 1.4666667f) - pp_ld_f32(0x80139308u + (u32)slot * 4u);
                for (previous = pp_ld_s16(0x801391E8u + (u32)slot * 2u); ; )
                    {
                        next = (s16)pp_call_i(0x800B9338u, "ii", "path_section_next", 2, pp_ai((u32)previous), pp_ai((u32)track));
                        pp_st_f32(_fp + 12 + 0 * 4u, (f32)(pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)next * 8u + 0 /*.x*/) - pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)previous * 8u + 0 /*.x*/)));
                        pp_st_f32(_fp + 12 + 1 * 4u, (f32)(pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)next * 8u + 2 /*.y*/) - pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)previous * 8u + 2 /*.y*/)));
                        pp_st_f32(_fp + 12 + 2 * 4u, (f32)(pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)next * 8u + 4 /*.z*/) - pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)previous * 8u + 4 /*.z*/)));
                        length = sqrtf((pp_ld_f32(_fp + 12 + 0 * 4u) * pp_ld_f32(_fp + 12 + 0 * 4u) + pp_ld_f32(_fp + 12 + 1 * 4u) * pp_ld_f32(_fp + 12 + 1 * 4u)) + pp_ld_f32(_fp + 12 + 2 * 4u) * pp_ld_f32(_fp + 12 + 2 * 4u));
                        if (length <= amount)
                            {
                                pp_st_f32(0x80139308u + (u32)slot * 4u, pp_ld_f32(0x80139308u + (u32)slot * 4u) + length);
                                previous = (s16)next;
                                pp_st_s16(0x801391E8u + (u32)slot * 2u, (s16)next);
                                amount = amount - length;
                            }
                        else
                            {
                                pp_st_f32(_fp + 0 + 0 * 4u, (amount / length) * pp_ld_f32(_fp + 12 + 0 * 4u) + (f32)(s32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)previous * 8u + 0 /*.x*/));
                                pp_st_f32(_fp + 0 + 1 * 4u, (amount / length) * pp_ld_f32(_fp + 12 + 1 * 4u) + (f32)(s32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)previous * 8u + 2 /*.y*/));
                                pp_st_f32(_fp + 0 + 2 * 4u, (amount / length) * pp_ld_f32(_fp + 12 + 2 * 4u) + (f32)(s32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)track * 8u + 4 /*.points*/) + (u32)previous * 8u + 4 /*.z*/));
                                break;
                            }
                    }
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + 1.0e1f);
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) - pp_ld_f32(position + 0 * 4u));
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) - pp_ld_f32(position + 1 * 4u));
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) - pp_ld_f32(position + 2 * 4u));
                pp_st_f32(0x80152720u + (u32)slot * 4u, 0.0f);
                pp_call_v(0x800E8D50u, "iiii", "cam_view_follow", 4, pp_ai(object), pp_ai(position), pp_ai(matrix), pp_ai(_fp + 0));
            }
    }
}

PPRet pp_thunk_cam_path_follow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_cam_path_follow((s16)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_cam_path_follow = { "cam_path_follow", 0x800E8F10u, "iiii", 'v', 32, pp_thunk_cam_path_follow, 'g' };
