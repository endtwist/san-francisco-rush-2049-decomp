/*
 * anim_object_start — moves a path-animated object and its collision.
 *
 * Uses the same path animation records as anim_path_reset (a private copy of
 * that function is held here): builds the object matrix from a key quaternion
 * (quat_to_mat3, mat3_transpose), moves and rotates the object's collision
 * (movcoll_translate, movcoll_rotate) and allocates effect nodes
 * (effect_node_alloc) for the per-type callbacks of the table at 0x80117530.
 *
 * ROM: 0x800C1604 (1020 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static void pp_anim_path_reset(s32 idx, u32 cam);
static void pp_scene_node_model_id_set(s32 slot, u16 v);
void pp_anim_object_start(u32 cam);

static /* camera_build_view_matrix @ 0x800C085C */
void pp_anim_path_reset(s32 idx, u32 cam)
{
    {
        u32 ctl;
        u32 sc;
        s32 i;
        ctl = pp_ld_u32(cam + 108 /*Camera.ctl*/);
        sc = LDR(heap_800B2DF8_1536, ctl, scene);
        if ((pp_ld_s32(sc + 16 /*CamScene.flags*/) & 1) && idx >= LDR(heap_80097798_1194272, sc, count) - 1)
            {
                STR(heap_800B2DF8_1536, ctl, mode, 8);
            }
        else
            {
                STR(heap_800B2DF8_1536, ctl, mode, 4);
            }
        STR(heap_800B2DF8_1536, ctl, idx, (s16)idx);
        STR(heap_800B2DF8_1536, ctl, t, 0.0f);
        pp_st_f32(ctl + 16 /*CamCtl.f10*/, 0.0f);
        pp_st_f32(cam + 56 /*Camera.pos*/ + 0 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 0 /*CamKey.pos*/ + 0 * 4u));
        pp_st_f32(cam + 56 /*Camera.pos*/ + 1 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 0 /*CamKey.pos*/ + 1 * 4u));
        pp_st_f32(cam + 56 /*Camera.pos*/ + 2 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 0 /*CamKey.pos*/ + 2 * 4u));
        pp_st_f32(ctl + 24 /*CamCtl.look*/ + 0 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 0 /*CamKey.pos*/ + 0 * 4u));
        pp_st_f32(ctl + 24 /*CamCtl.look*/ + 1 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 0 /*CamKey.pos*/ + 1 * 4u));
        pp_st_f32(ctl + 24 /*CamCtl.look*/ + 2 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 0 /*CamKey.pos*/ + 2 * 4u));
        if (pp_ld_s32(sc + 16 /*CamScene.flags*/) & 192)
            {
                pp_st_s32(sc + 16 /*CamScene.flags*/, pp_ld_s32(sc + 16 /*CamScene.flags*/) | 256);
                STR(heap_80097798_1194272, sc, current_ctl, ctl);
            }
        if (pp_ld_s32(sc + 16 /*CamScene.flags*/) & 20480)
            {
                pp_st_s32(sc + 16 /*CamScene.flags*/, pp_ld_s32(sc + 16 /*CamScene.flags*/) | 1024);
            }
        quat_to_mat3(cam + 20 /*Camera.m*/, LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 36 /*CamKey.rot*/, 1);
        mat3_copy(cam + 20 /*Camera.m*/, ctl + 36 /*CamCtl.mat*/);
        mat3_transpose(ctl + 36 /*CamCtl.mat*/);
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(cam + 20 /*Camera.m*/ + 0 * 12u + (u32)i * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 24 /*CamKey.scale*/ + 0 * 4u) * pp_ld_f32(cam + 20 /*Camera.m*/ + 0 * 12u + (u32)i * 4u));
                pp_st_f32(cam + 20 /*Camera.m*/ + 1 * 12u + (u32)i * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 24 /*CamKey.scale*/ + 1 * 4u) * pp_ld_f32(cam + 20 /*Camera.m*/ + 1 * 12u + (u32)i * 4u));
                pp_st_f32(cam + 20 /*Camera.m*/ + 2 * 12u + (u32)i * 4u, pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)LDR(heap_800B2DF8_1536, ctl, idx) * 68u + 24 /*CamKey.scale*/ + 2 * 4u) * pp_ld_f32(cam + 20 /*Camera.m*/ + 2 * 12u + (u32)i * 4u));
            }
    }
}

static /* scene_node_model_id_set @ 0x800C15FC */
void pp_scene_node_model_id_set(s32 slot, u16 v)
{
    {
        u32 base;
        u32 p;
        base = 0x8012E714u;
        p = base + (u32)(slot * 68) * 1u;
        pp_st_u16(p, v);
    }
}

/* anim_object_start @ 0x800C1604 */
void pp_anim_object_start(u32 cam)
{
    PP_FRAME(_fp, 112);
    {
        pp_st_u8(_fp + 44 + 0, 255);
        pp_st_u8(_fp + 44 + 1, 0);
        pp_st_u8(_fp + 44 + 2, 0);
        pp_st_u8(_fp + 44 + 3, 255);
        u32 tbl;
        u32 sc;
        u32 ctl;
        s32 i;
        f32 mx;
        u32 node;
        s32 unused1;
        s32 unused2;
        pp_st_s8(cam + 100 /*Camera.state*/, 2);
        tbl = 0x80117530u + (u32)pp_ld_s16(cam + 16 /*Camera.tbl*/) * 48u;
        ctl = pp_ld_u32(cam + 108 /*Camera.ctl*/);
        sc = pp_ld_u32(pp_ld_u32(cam + 108 /*Camera.ctl*/) + 0 /*CamCtl.scene*/);
        if (!(LDR(Car_x, cam, node_flags) & 1))
            {
                STR(heap_800B2DF8_1536, ctl, mode, 0);
                STR(heap_800B2DF8_1536, ctl, t, 0.0f);
                if (LD(g_game_mode) == 2 && LDR(heap_80097798_1194272, sc, id) > 0)
                    {
                        u32 s;
                        s32 j;
                        s = pp_ld_u32(pp_ld_u32(cam + 108 /*Camera.ctl*/) + 0 /*CamCtl.scene*/);
                        for (j = 0; j < LDR(heap_80097798_1194272, s, count); j++)
                            {
                                u32 k = LDR(heap_80097798_1194272, s, keys) + (u32)j * 68u;
                                if (pp_ld_s32(LDR(heap_80097798_1194272, s, keys) + (u32)j * 68u + 64 /*CamKey.flags*/) & 16777216)
                                    {
                                        pp_st_f32(cam + 56 /*Camera.pos*/ + 0 * 4u, pp_ld_f32(k + 0 /*CamKey.pos*/ + 0 * 4u));
                                        pp_st_f32(cam + 56 /*Camera.pos*/ + 1 * 4u, pp_ld_f32(k + 0 /*CamKey.pos*/ + 1 * 4u));
                                        pp_st_f32(cam + 56 /*Camera.pos*/ + 2 * 4u, pp_ld_f32(k + 0 /*CamKey.pos*/ + 2 * 4u));
                                        quat_to_mat3(cam + 20 /*Camera.m*/, k + 36 /*CamKey.rot*/, 1);
                                    }
                            }
                        if (pp_ld_s32(s + 16 /*CamScene.flags*/) & 32)
                            {
                                pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, s, keys) + 0 * 68u + 0 /*CamKey.pos*/ + 0 * 4u));
                                pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, s, keys) + 0 * 68u + 0 /*CamKey.pos*/ + 1 * 4u));
                                pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(LDR(heap_80097798_1194272, s, keys) + 0 * 68u + 0 /*CamKey.pos*/ + 2 * 4u));
                                quat_to_mat3(_fp + 72, LDR(heap_80097798_1194272, s, keys) + 0 * 68u + 36 /*CamKey.rot*/, 1);
                                mat3_transpose(_fp + 72);
                                pp_st_f32(_fp + 60 + 0 * 4u, pp_ld_f32(cam + 56 /*Camera.pos*/ + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u));
                                pp_st_f32(_fp + 60 + 1 * 4u, pp_ld_f32(cam + 56 /*Camera.pos*/ + 1 * 4u) - pp_ld_f32(_fp + 48 + 1 * 4u));
                                pp_st_f32(_fp + 60 + 2 * 4u, pp_ld_f32(cam + 56 /*Camera.pos*/ + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u));
                                movcoll_translate((s32)LDR(heap_80097798_1194272, s, id), _fp + 60);
                                movcoll_rotate((s32)LDR(heap_80097798_1194272, s, id), cam + 56 /*Camera.pos*/, _fp + 72, cam + 20 /*Camera.m*/);
                            }
                    }
                else
                    {
                        if (pp_ld_s32(sc + 16 /*CamScene.flags*/) & 32)
                            {
                                pp_st_u32(0x8013C300u + (u32)({ u32 _t1 = 0x8013F1DCu; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _o; }) * 4u, cam);
                            }
                        mx = 0.0f;
                        for (i = 0; i < LDR(heap_80097798_1194272, sc, count); i++)
                            {
                                if (mx < pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)i * 68u + 60 /*CamKey.f3C*/))
                                    {
                                        mx = pp_ld_f32(LDR(heap_80097798_1194272, sc, keys) + (u32)i * 68u + 60 /*CamKey.f3C*/);
                                    }
                            }
                        pp_st_f32(ctl + 20 /*CamCtl.f14*/, mx);
                        for (i = 0; i < LDR(heap_80097798_1194272, sc, count); i++)
                            {
                                if ((pp_ld_s32(LDR(heap_80097798_1194272, sc, keys) + (u32)i * 68u + 64 /*CamKey.flags*/) & 1) && !(pp_ld_s32(LDR(heap_80097798_1194272, sc, keys) + (u32)i * 68u + 64 /*CamKey.flags*/) & 4096))
                                    {
                                        pp_anim_path_reset(i, cam);
                                        ({ u32 _t2 = LDR(heap_80097798_1194272, sc, keys) + (u32)i * 68u + 64 /*CamKey.flags*/; pp_st_s32(_t2, pp_ld_s32(_t2) | 4096); });
                                        i = LDR(heap_80097798_1194272, sc, count);
                                    }
                            }
                        if (pp_ld_s16(tbl + 20 /*CamTbl.s14*/) == 361)
                            {
                                pp_st_s16(cam + 90 /*Camera.s5A*/, 4);
                            }
                        else
                            if (pp_ld_s16(tbl + 20 /*CamTbl.s14*/) == 365)
                                {
                                    pp_st_s16(cam + 90 /*Camera.s5A*/, 20);
                                }
                        if ((pp_ld_s32(sc + 16 /*CamScene.flags*/) & 64) && !(pp_ld_s32(sc + 16 /*CamScene.flags*/) & 16384))
                            {
                                pp_st_s32(sc + 16 /*CamScene.flags*/, pp_ld_s32(sc + 16 /*CamScene.flags*/) & ~1048576);
                                pp_st_s32(sc + 16 /*CamScene.flags*/, pp_ld_s32(sc + 16 /*CamScene.flags*/) | 2098176);
                                if (!(pp_ld_s32(sc + 16 /*CamScene.flags*/) & 32768))
                                    {
                                        pp_scene_node_model_id_set(pp_ld_s16(cam + 14 /*Camera.slot*/), pp_ld_u16(0x80142A7Au));
                                    }
                            }
                        node = effect_node_alloc();
                        if (node != 0)
                            {
                                pp_st_s16(node + 4 /*CamNode.s04*/, 0);
                                pp_st_s32(node + 20 /*CamNode.w14*/, pp_ld_s32(tbl + 12 /*CamTbl.w0C*/));
                                pp_st_u32(node + 12 /*CamNode.cam*/, cam);
                                if (pp_ld_s16(tbl + 20 /*CamTbl.s14*/) == 361)
                                    {
                                        pp_st_f32(node + 16 /*CamNode.f10*/, 0.25f);
                                    }
                                else
                                    if (pp_ld_s16(tbl + 20 /*CamTbl.s14*/) == 365)
                                        {
                                            pp_st_f32(node + 16 /*CamNode.f10*/, 0.0425f);
                                        }
                                pp_st_u32(node + 0 /*CamNode.next*/, LD(freelist));
                                ST(freelist, node);
                            }
                    }
                STR(Car_x, cam, node_flags, (u8)(LDR(Car_x, cam, node_flags) | 1));
            }
    }
}

PPRet pp_thunk_anim_object_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_object_start(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_anim_object_start = { "anim_object_start", 0x800C1604u, "i", 'v', 32, pp_thunk_anim_object_start, 'g' };
