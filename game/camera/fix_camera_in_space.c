/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : fix_camera_in_space
 *   ROM addr : 0x800E9C70   size: 444 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_motion_norm_c24/group.c (byte-matched; lock src/blob/groups/codex_motion_norm_c24/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/fix_camera_in_space.c (see docs/058). */
#include "pp_rt.h"

void pp_fix_camera_in_space(s16 arg0, u32 arg1, u32 arg2, s32 arg3);
static f32 pp_vec3_length(u32 v);

/* fix_camera_in_space @ 0x800E9C70: mechanically ported by port.py */
void pp_fix_camera_in_space(s16 arg0, u32 arg1, u32 arg2, s32 arg3)
{
    PP_FRAME(_fp, 16);
    {
        f32 temp_f0;
        f32 temp_f2;
        s8 temp_v1;
        u32 temp_v0;
        temp_v1 = pp_ld_s8(arg1 + 860 * 1u);
        if (arg0 == 0)
            {
                pp_st_s8(0x8012E670u + (u32)temp_v1 * 1u, 0);
                temp_v0 = 0x8012E638u + (u32)temp_v1 * 12u;
                pp_st_f32(temp_v0 + 0 * 1u, pp_ld_f32(arg2 + 0 * 1u));
                pp_st_f32(temp_v0 + 4 * 1u, pp_ld_f32(arg2 + 4 * 1u));
                pp_st_f32(temp_v0 + 8 * 1u, pp_ld_f32(arg2 + 8 * 1u));
                return;
            }
        if (arg0 == 1)
            {
                pp_st_s8(0x8012E670u + (u32)temp_v1 * 1u, 1);
                temp_v0 = 0x8012E638u + (u32)temp_v1 * 12u;
                pp_st_f32(temp_v0 + 0 * 1u, pp_ld_f32(arg2 + 0 * 1u));
                pp_st_f32(temp_v0 + 4 * 1u, pp_ld_f32(arg2 + 4 * 1u));
                pp_st_f32(temp_v0 + 8 * 1u, pp_ld_f32(arg2 + 8 * 1u));
                return;
            }
        temp_v0 = 0x8012E638u + (u32)temp_v1 * 12u;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(temp_v0 + 0 * 1u) - pp_ld_f32(arg2 + 0 * 1u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(temp_v0 + 4 * 1u) - pp_ld_f32(arg2 + 4 * 1u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(temp_v0 + 8 * 1u) - pp_ld_f32(arg2 + 8 * 1u));
        pp_st_f32(0x80152720u + (u32)temp_v1 * 4u, 0.0f);
        if (pp_ld_s8(0x8012E670u + (u32)temp_v1 * 1u) != 0)
            {
                temp_f0 = pp_vec3_length(_fp + 0);
                if (temp_f0 != 0.0f)
                    {
                        temp_f2 = ((temp_f0 - 5.0e1f) * pp_ld_f32(0x801244D4u) + 2.0e1f) / temp_f0;
                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) * temp_f2);
                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) * temp_f2);
                        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) * temp_f2);
                    }
            }
        pp_call_v(0x800E8D50u, "iiii", "cam_view_follow", 4, pp_ai(arg1), pp_ai(arg2), pp_ai((u32)arg3), pp_ai(_fp + 0));
    }
}

PPRet pp_thunk_fix_camera_in_space(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_fix_camera_in_space((s16)a[0].v.i, a[1].v.i, a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_fix_camera_in_space = { "fix_camera_in_space", 0x800E9C70u, "iiii", 'v', 32, pp_thunk_fix_camera_in_space, 'g' };

static /* vec3_length @ 0x8008B3C8: mechanically ported by port.py */
f32 pp_vec3_length(u32 v)
{
    {
        return sqrtf((pp_ld_f32(v + 0 * 4u) * pp_ld_f32(v + 0 * 4u) + pp_ld_f32(v + 1 * 4u) * pp_ld_f32(v + 1 * 4u)) + pp_ld_f32(v + 2 * 4u) * pp_ld_f32(v + 2 * 4u));
    }
}
