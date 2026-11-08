/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_build_view_matrix
 *   ROM addr : 0x800C085C   size: 612 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/camera_aspect_ratio/group.c (byte-matched; lock src/blob/groups/camera_aspect_ratio/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_build_view_matrix.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_build_view_matrix(s32 idx, u32 cam);

/* camera_build_view_matrix @ 0x800C085C: mechanically ported by port.py */
void pp_camera_build_view_matrix(s32 idx, u32 cam)
{
    {
        u32 ctl;
        u32 sc;
        s32 i;
        (ctl = (u32)(pp_ld_u32((cam + 108 /*Camera.ctl*/))));
        (sc = (u32)(pp_ld_u32((ctl + 0 /*CamCtl.scene*/))));
        if ((((pp_ld_s32((sc + 16 /*CamScene.flags*/)) & 1)) && (idx >= (((s32)(pp_ld_s16((sc + 20 /*CamScene.count*/)))) - 1))))
            {
                pp_st_u16((ctl + 14 /*CamCtl.mode*/), ((u16)(8)));
            }
        else
            {
                pp_st_u16((ctl + 14 /*CamCtl.mode*/), ((u16)(4)));
            }
        pp_st_s16((ctl + 12 /*CamCtl.idx*/), ((s16)(idx)));
        pp_st_f32((ctl + 4 /*CamCtl.t*/), 0x0.0p+0f);
        pp_st_f32((ctl + 16 /*CamCtl.f10*/), 0x0.0p+0f);
        pp_st_f32(((cam + 56 /*Camera.pos*/) + (u32)(0) * 4u), pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 0 /*CamKey.pos*/) + (u32)(0) * 4u)));
        pp_st_f32(((cam + 56 /*Camera.pos*/) + (u32)(1) * 4u), pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 0 /*CamKey.pos*/) + (u32)(1) * 4u)));
        pp_st_f32(((cam + 56 /*Camera.pos*/) + (u32)(2) * 4u), pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 0 /*CamKey.pos*/) + (u32)(2) * 4u)));
        pp_st_f32(((ctl + 24 /*CamCtl.look*/) + (u32)(0) * 4u), pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 0 /*CamKey.pos*/) + (u32)(0) * 4u)));
        pp_st_f32(((ctl + 24 /*CamCtl.look*/) + (u32)(1) * 4u), pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 0 /*CamKey.pos*/) + (u32)(1) * 4u)));
        pp_st_f32(((ctl + 24 /*CamCtl.look*/) + (u32)(2) * 4u), pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 0 /*CamKey.pos*/) + (u32)(2) * 4u)));
        if ((pp_ld_s32((sc + 16 /*CamScene.flags*/)) & 192))
            {
                ({ u32 _t1 = (sc + 16 /*CamScene.flags*/); pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) | (s32)(256))); });
                pp_st_u32((sc + 32 /*CamScene.cur*/), ctl);
            }
        if ((pp_ld_s32((sc + 16 /*CamScene.flags*/)) & 20480))
            {
                ({ u32 _t2 = (sc + 16 /*CamScene.flags*/); pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)(1024))); });
            }
        pp_call_v(0x800BFBE8u, "iii", "func_800BFBE8", 3, pp_ai((u32)(((u32)((cam + 20 /*Camera.m*/))))), pp_ai((u32)(((u32)(((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 36 /*CamKey.rot*/))))), pp_ai((u32)(1)));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((cam + 20 /*Camera.m*/))))), pp_ai((u32)(((u32)((ctl + 36 /*CamCtl.mat*/))))));
        pp_call_v(0x800C0828u, "i", "func_800C0828", 1, pp_ai((u32)(((u32)((ctl + 36 /*CamCtl.mat*/))))));
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                pp_st_f32((((cam + 20 /*Camera.m*/) + (u32)(0) * 12u) + (u32)(i) * 4u), (pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 24 /*CamKey.scale*/) + (u32)(0) * 4u)) * pp_ld_f32((((cam + 20 /*Camera.m*/) + (u32)(0) * 12u) + (u32)(i) * 4u))));
                pp_st_f32((((cam + 20 /*Camera.m*/) + (u32)(1) * 12u) + (u32)(i) * 4u), (pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 24 /*CamKey.scale*/) + (u32)(1) * 4u)) * pp_ld_f32((((cam + 20 /*Camera.m*/) + (u32)(1) * 12u) + (u32)(i) * 4u))));
                pp_st_f32((((cam + 20 /*Camera.m*/) + (u32)(2) * 12u) + (u32)(i) * 4u), (pp_ld_f32((((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(pp_ld_s16((ctl + 12 /*CamCtl.idx*/))) * 68u) + 24 /*CamKey.scale*/) + (u32)(2) * 4u)) * pp_ld_f32((((cam + 20 /*Camera.m*/) + (u32)(2) * 12u) + (u32)(i) * 4u))));
            }
    }
}

PPRet pp_thunk_camera_build_view_matrix(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_build_view_matrix((s32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_camera_build_view_matrix = { "camera_build_view_matrix", 0x800C085Cu, "ii", 'v', 32, pp_thunk_camera_build_view_matrix, 'g' };
