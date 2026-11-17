/*
 * init_camera_on_track — chooses a fixed camera point ahead of a car on the track.
 *
 * Advances along the path from the car, picks a fixed camera point (from the
 * table at 0x801108B0, or a random height) and calls the fixed-camera setup.
 *
 * ROM: 0x800EB690 (636 bytes)
 */
#include "pp_rt.h"

void pp_init_camera_on_track(u32 object);

/* world_object_destroy @ 0x800EB690 */
void pp_init_camera_on_track(u32 object)
{
    PP_FRAME(_fp, 64);
    {
        s16 advances = (s16)((pp_ld_s16(object + 248 /*Object.speed*/) >> 6) + 4);
        s16 index = pp_ld_s16(object + 824 /*Object.path_index*/);
        u32 entry;
        while (advances >= 0)
            {
                index = (s16)pp_call_i(0x800B9338u, "ii", "path_point_next", 2, pp_ai((u32)index), pp_ai(0));
                advances--;
            }
        pp_st_f32(_fp + 36 + 0 * 4u, (f32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)pp_ld_s16(object + 828 /*Object.track*/) * 8u + 4 /*Path8.points*/) + (u32)index * 8u + 0 /*Point8.x*/));
        pp_st_f32(_fp + 36 + 1 * 4u, (f32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)pp_ld_s16(object + 828 /*Object.track*/) * 8u + 4 /*Path8.points*/) + (u32)index * 8u + 2 /*Point8.y*/));
        pp_st_f32(_fp + 36 + 2 * 4u, (f32)pp_ld_s16(pp_ld_u32(0x8012E5E8u + (u32)pp_ld_s16(object + 828 /*Object.track*/) * 8u + 4 /*Path8.points*/) + (u32)index * 8u + 4 /*Point8.z*/));
        entry = pp_ld_u32(0x801108B0u + (u32)pp_ld_s8(0x8014978Cu) * 4u);
        if (entry != 0)
            {
                while (pp_ld_f32(entry + 4 /*Position16.position*/ + 1 * 4u) != pp_ld_f32(0x80124558u))
                    {
                        pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(entry + 4 /*Position16.position*/ + 0 * 4u) - pp_ld_f32(_fp + 36 + 0 * 4u));
                        pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(entry + 4 /*Position16.position*/ + 1 * 4u) - pp_ld_f32(_fp + 36 + 1 * 4u));
                        pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(entry + 4 /*Position16.position*/ + 2 * 4u) - pp_ld_f32(_fp + 36 + 2 * 4u));
                        if (!(2.0e2f < sqrtf(pp_ld_f32(_fp + 48 + 0 * 4u) * pp_ld_f32(_fp + 48 + 0 * 4u) + pp_ld_f32(_fp + 48 + 2 * 4u) * pp_ld_f32(_fp + 48 + 2 * 4u))))
                            {
                                if (pp_ld_s8(entry + 0 /*Position16.flag*/) != 0)
                                    pp_call_v(0x800E9C70u, "iiii", "fix_camera_in_space", 4, pp_ai(1), pp_ai(object), pp_ai(entry + 4 /*Position16.position*/), pp_ai(_fp + 0));
                                else
                                    pp_call_v(0x800E9C70u, "iiii", "fix_camera_in_space", 4, pp_ai(0), pp_ai(object), pp_ai(entry + 4 /*Position16.position*/), pp_ai(_fp + 0));
                                return;
                            }
                        ({ u32 _o = entry; entry += 16u; _o; });
                    }
            }
        pp_st_u32(0x8011735Cu, pp_ld_u32(0x8011735Cu) * 1103515245 + 12345);
        pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u));
        pp_st_f32(_fp + 48 + 1 * 4u, ((f32)(((s32)pp_ld_u32(0x8011735Cu) >> 16) & 32767) * 1.0e1f) / 32768.0f + (pp_ld_f32(_fp + 36 + 1 * 4u) + 1.0e1f));
        pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u));
        (s32)pp_call_i(0x800C69C0u, "ii", "pos_pull_toward_target_if_blocked", 2, pp_ai(_fp + 48), pp_ai(_fp + 36));
        pp_call_v(0x800E9C70u, "iiii", "fix_camera_in_space", 4, pp_ai(0), pp_ai(object), pp_ai(_fp + 48), pp_ai(_fp + 0));
    }
}

PPRet pp_thunk_init_camera_on_track(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_camera_on_track(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_init_camera_on_track = { "init_camera_on_track", 0x800EB690u, "i", 'v', 32, pp_thunk_init_camera_on_track, 'g' };
