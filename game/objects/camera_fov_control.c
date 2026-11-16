/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_fov_control
 *   ROM addr : 0x800BF1C8   size: 240 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/camera_aspect_ratio/group.c (byte-matched; lock src/blob/groups/camera_aspect_ratio/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_fov_control.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_camera_track_entry(u32 cam, f32 f2C, s32 id, s32 s28);
void pp_camera_fov_control(u32 cam);

static /* camera_track_entry @ 0x00000000: mechanically ported by port.py */
s32 pp_camera_track_entry(u32 cam, f32 f2C, s32 id, s32 s28)
{
    {
        if ((((s32)(pp_ld_s8(0x8010FFC0u))) == 0))
            {
                return (-1);
            }
        if ((id == (-1)))
            {
                return (-1);
            }
        return ((s32)pp_call_i(0x800AED64u, "iiffffiiii", "camera_target_track", 10, pp_ai((u32)(((u32)((cam + 56 /*Camera.pos*/))))), pp_ai((u32)(((s32)(0x801141B0u)))), pp_af(f2C), pp_af(0x0.0p+0f), pp_af(0x1.0000000000000p+0f), pp_af(0x0.0p+0f), pp_ai((u32)(id)), pp_ai((u32)(0)), pp_ai((u32)(s28)), pp_ai((u32)(128))));
    }
}

/* camera_fov_control @ 0x800BF1C8: mechanically ported by port.py */
void pp_camera_fov_control(u32 cam)
{
    {
        u32 t;
        if (((((s32)(pp_ld_s8((cam + 100 /*Camera.state*/)))) != 2) && (((((s32)(pp_ld_s8((cam + 100 /*Camera.state*/)))) != 0) || (((s32)pp_call_i(0x800BF148u, "i", "leaderboard_update", 1, pp_ai((u32)(pp_ld_s32((cam + 96 /*Camera.handle*/)))))) == 0)))))
            {
                pp_call_v(0x800BF024u, "i", "results_screen_update", 1, pp_ai((u32)(pp_ld_s32((cam + 96 /*Camera.handle*/)))));
                (t = (u32)((0x80117530u + (u32)(pp_ld_s16((cam + 16 /*Camera.tbl*/))) * 48u)));
                if ((pp_ld_s32((t + 36 /*CamTbl.trackB*/)) != (-1)))
                    {
                        pp_st_s32((cam + 96 /*Camera.handle*/), pp_camera_track_entry(cam, pp_ld_f32((t + 44 /*CamTbl.f2C*/)), pp_ld_s32((t + 36 /*CamTbl.trackB*/)), pp_ld_s32((t + 40 /*CamTbl.s28*/))));
                    }
                else
                    {
                        pp_st_s32((cam + 96 /*Camera.handle*/), (-1));
                    }
                pp_st_s8((cam + 100 /*Camera.state*/), ((s8)(2)));
            }
    }
}

PPRet pp_thunk_camera_fov_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_fov_control((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_camera_fov_control = { "camera_fov_control", 0x800BF1C8u, "i", 'v', 32, pp_thunk_camera_fov_control, 'g' };
