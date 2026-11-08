/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_process_input
 *   ROM addr : 0x800C1604   size: 1020 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/camera_aspect_ratio/group.c (byte-matched; lock src/blob/groups/camera_aspect_ratio/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_process_input.c (see docs/058). */
#include "pp_rt.h"

static void pp_camera_build_view_matrix(s32 idx, u32 cam);
static void pp_func_800C15FC(s32 slot, u16 v);
void pp_camera_process_input(u32 cam);

static /* camera_build_view_matrix @ 0x800C085C: mechanically ported by port.py */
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

static /* func_800C15FC @ 0x800C15FC: mechanically ported by port.py */
void pp_func_800C15FC(s32 slot, u16 v)
{
    {
        u32 base;
        u32 p;
        (base = (u32)(((u32)(0x8012E714u))));
        (p = (u32)(((u32)((((u32)(base) + (u32)((slot * 68)) * 1u))))));
        pp_st_u16(p, v);
    }
}

/* camera_process_input @ 0x800C1604: mechanically ported by port.py */
void pp_camera_process_input(u32 cam)
{
    PP_FRAME(_fp, 112);
    {
        pp_st_u8(((_fp + 44) + 0), ((u8)(255)));
        pp_st_u8(((_fp + 44) + 1), ((u8)(0)));
        pp_st_u8(((_fp + 44) + 2), ((u8)(0)));
        pp_st_u8(((_fp + 44) + 3), ((u8)(255)));
        u32 tbl;
        u32 sc;
        u32 ctl;
        s32 i;
        f32 mx;
        u32 node;
        s32 unused1;
        s32 unused2;
        pp_st_s8((cam + 100 /*Camera.state*/), ((s8)(2)));
        (tbl = (u32)((0x80117530u + (u32)(pp_ld_s16((cam + 16 /*Camera.tbl*/))) * 48u)));
        (ctl = (u32)(pp_ld_u32((cam + 108 /*Camera.ctl*/))));
        (sc = (u32)(pp_ld_u32((pp_ld_u32((cam + 108 /*Camera.ctl*/)) + 0 /*CamCtl.scene*/))));
        if ((!((((s32)(pp_ld_u8((cam + 4 /*Camera.flags*/)))) & 1))))
            {
                pp_st_u16((ctl + 14 /*CamCtl.mode*/), ((u16)(0)));
                pp_st_f32((ctl + 4 /*CamCtl.t*/), 0x0.0p+0f);
                if (((pp_ld_s32(0x8014A110u) == 2) && (((s32)(pp_ld_s16((sc + 22 /*CamScene.id*/)))) > 0)))
                    {
                        u32 s;
                        s32 j;
                        (s = (u32)(pp_ld_u32((pp_ld_u32((cam + 108 /*Camera.ctl*/)) + 0 /*CamCtl.scene*/))));
                        for ((j = (s32)(0)); (j < ((s32)(pp_ld_s16((s + 20 /*CamScene.count*/))))); (j++))
                            {
                                u32 k = (u32)((pp_ld_u32((s + 28 /*CamScene.keys*/)) + (u32)(j) * 68u));
                                if ((pp_ld_s32(((pp_ld_u32((s + 28 /*CamScene.keys*/)) + (u32)(j) * 68u) + 64 /*CamKey.flags*/)) & 16777216))
                                    {
                                        pp_st_f32(((cam + 56 /*Camera.pos*/) + (u32)(0) * 4u), pp_ld_f32(((k + 0 /*CamKey.pos*/) + (u32)(0) * 4u)));
                                        pp_st_f32(((cam + 56 /*Camera.pos*/) + (u32)(1) * 4u), pp_ld_f32(((k + 0 /*CamKey.pos*/) + (u32)(1) * 4u)));
                                        pp_st_f32(((cam + 56 /*Camera.pos*/) + (u32)(2) * 4u), pp_ld_f32(((k + 0 /*CamKey.pos*/) + (u32)(2) * 4u)));
                                        pp_call_v(0x800BFBE8u, "iii", "func_800BFBE8", 3, pp_ai((u32)(((u32)((cam + 20 /*Camera.m*/))))), pp_ai((u32)(((u32)((k + 36 /*CamKey.rot*/))))), pp_ai((u32)(1)));
                                    }
                            }
                        if ((pp_ld_s32((s + 16 /*CamScene.flags*/)) & 32))
                            {
                                pp_st_f32(((_fp + 48) + (u32)(0) * 4u), pp_ld_f32((((pp_ld_u32((s + 28 /*CamScene.keys*/)) + (u32)(0) * 68u) + 0 /*CamKey.pos*/) + (u32)(0) * 4u)));
                                pp_st_f32(((_fp + 48) + (u32)(1) * 4u), pp_ld_f32((((pp_ld_u32((s + 28 /*CamScene.keys*/)) + (u32)(0) * 68u) + 0 /*CamKey.pos*/) + (u32)(1) * 4u)));
                                pp_st_f32(((_fp + 48) + (u32)(2) * 4u), pp_ld_f32((((pp_ld_u32((s + 28 /*CamScene.keys*/)) + (u32)(0) * 68u) + 0 /*CamKey.pos*/) + (u32)(2) * 4u)));
                                pp_call_v(0x800BFBE8u, "iii", "func_800BFBE8", 3, pp_ai((u32)(((u32)((_fp + 72))))), pp_ai((u32)(((u32)(((pp_ld_u32((s + 28 /*CamScene.keys*/)) + (u32)(0) * 68u) + 36 /*CamKey.rot*/))))), pp_ai((u32)(1)));
                                pp_call_v(0x800C0828u, "i", "func_800C0828", 1, pp_ai((u32)(((u32)((_fp + 72))))));
                                pp_st_f32(((_fp + 60) + (u32)(0) * 4u), (pp_ld_f32(((cam + 56 /*Camera.pos*/) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 48) + (u32)(0) * 4u))));
                                pp_st_f32(((_fp + 60) + (u32)(1) * 4u), (pp_ld_f32(((cam + 56 /*Camera.pos*/) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 48) + (u32)(1) * 4u))));
                                pp_st_f32(((_fp + 60) + (u32)(2) * 4u), (pp_ld_f32(((cam + 56 /*Camera.pos*/) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 48) + (u32)(2) * 4u))));
                                pp_call_v(0x800C0294u, "ii", "func_800C0294", 2, pp_ai((u32)(((s32)(pp_ld_s16((s + 22 /*CamScene.id*/)))))), pp_ai((u32)((_fp + 60))));
                                pp_call_v(0x800BF838u, "iiii", "camera_first_person", 4, pp_ai((u32)(((s32)(pp_ld_s16((s + 22 /*CamScene.id*/)))))), pp_ai((u32)(((u32)((cam + 56 /*Camera.pos*/))))), pp_ai((u32)(((u32)((_fp + 72))))), pp_ai((u32)(((u32)((cam + 20 /*Camera.m*/))))));
                            }
                    }
                else
                    {
                        if ((pp_ld_s32((sc + 16 /*CamScene.flags*/)) & 32))
                            {
                                pp_st_u32((0x8013C300u + (u32)(({ u32 _t1 = 0x8013F1DCu; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; })) * 4u), cam);
                            }
                        (mx = (f32)(0x0.0p+0f));
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16((sc + 20 /*CamScene.count*/))))); (i++))
                            {
                                if ((mx < pp_ld_f32(((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(i) * 68u) + 60 /*CamKey.f3C*/))))
                                    {
                                        (mx = (f32)(pp_ld_f32(((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(i) * 68u) + 60 /*CamKey.f3C*/))));
                                    }
                            }
                        pp_st_f32((ctl + 20 /*CamCtl.f14*/), mx);
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16((sc + 20 /*CamScene.count*/))))); (i++))
                            {
                                if ((((pp_ld_s32(((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(i) * 68u) + 64 /*CamKey.flags*/)) & 1)) && (!((pp_ld_s32(((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(i) * 68u) + 64 /*CamKey.flags*/)) & 4096)))))
                                    {
                                        pp_camera_build_view_matrix(i, cam);
                                        ({ u32 _t2 = ((pp_ld_u32((sc + 28 /*CamScene.keys*/)) + (u32)(i) * 68u) + 64 /*CamKey.flags*/); pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)(4096))); });
                                        (i = (s32)(((s32)(pp_ld_s16((sc + 20 /*CamScene.count*/))))));
                                    }
                            }
                        if ((((s32)(pp_ld_s16((tbl + 20 /*CamTbl.s14*/)))) == 361))
                            {
                                pp_st_s16((cam + 90 /*Camera.s5A*/), ((s16)(4)));
                            }
                        else
                            if ((((s32)(pp_ld_s16((tbl + 20 /*CamTbl.s14*/)))) == 365))
                                {
                                    pp_st_s16((cam + 90 /*Camera.s5A*/), ((s16)(20)));
                                }
                        if ((((pp_ld_s32((sc + 16 /*CamScene.flags*/)) & 64)) && (!((pp_ld_s32((sc + 16 /*CamScene.flags*/)) & 16384)))))
                            {
                                ({ u32 _t3 = (sc + 16 /*CamScene.flags*/); pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) & (s32)((~1048576)))); });
                                ({ u32 _t4 = (sc + 16 /*CamScene.flags*/); pp_st_s32(_t4, (s32)((s32)pp_ld_s32(_t4) | (s32)(2098176))); });
                                if ((!((pp_ld_s32((sc + 16 /*CamScene.flags*/)) & 32768))))
                                    {
                                        pp_func_800C15FC(((s32)(pp_ld_s16((cam + 14 /*Camera.slot*/)))), pp_ld_u16(0x80142A7Au));
                                    }
                            }
                        (node = (u32)(pp_call_i(0x80090284u, "", "func_80090284", 0)));
                        if ((node != ((u32)((((u32)(0)))))))
                            {
                                pp_st_s16((node + 4 /*CamNode.s04*/), ((s16)(0)));
                                pp_st_s32((node + 20 /*CamNode.w14*/), pp_ld_s32((tbl + 12 /*CamTbl.w0C*/)));
                                pp_st_u32((node + 12 /*CamNode.cam*/), cam);
                                if ((((s32)(pp_ld_s16((tbl + 20 /*CamTbl.s14*/)))) == 361))
                                    {
                                        pp_st_f32((node + 16 /*CamNode.f10*/), 0x1.0000000000000p-2f);
                                    }
                                else
                                    if ((((s32)(pp_ld_s16((tbl + 20 /*CamTbl.s14*/)))) == 365))
                                        {
                                            pp_st_f32((node + 16 /*CamNode.f10*/), 0x1.5c28f60000000p-5f);
                                        }
                                pp_st_u32((node + 0 /*CamNode.next*/), pp_ld_u32(0x801391F0u));
                                pp_st_u32(0x801391F0u, node);
                            }
                    }
                ({ u32 _t5 = (cam + 4 /*Camera.flags*/); pp_st_u8(_t5, (u8)((s32)pp_ld_u8(_t5) | (s32)(1))); });
            }
    }
}

PPRet pp_thunk_camera_process_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_process_input((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_camera_process_input = { "camera_process_input", 0x800C1604u, "i", 'v', 32, pp_thunk_camera_process_input, 'g' };
