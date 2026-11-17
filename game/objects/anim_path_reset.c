/*
 * anim_path_reset — moves an animated path object to key idx.
 *
 * The object's animation record (+108) points at its path header. The record's
 * direction halfword (+14) becomes 8 (reverse) when the path is ping-pong and
 * idx is the last key, else 4. It stores the key index, zeroes time and speed,
 * and copies the key position to the object position and the record's previous
 * position. Path flag bits 0xC0 set bit 0x100 and make this record the current
 * one; bits 0x5000 set 0x400. The object matrix is rebuilt from the key
 * quaternion, a transposed copy is kept in the record, and the matrix rows are
 * scaled by the key scale.
 *
 * ROM: 0x800C085C (612 bytes)
 */
#include "pp_rt.h"

void pp_anim_path_reset(s32 idx, u32 cam);

/* camera_build_view_matrix @ 0x800C085C */
void pp_anim_path_reset(s32 idx, u32 cam)
{
    {
        u32 ctl;
        u32 sc;
        s32 i;
        ctl = pp_ld_u32(cam + 108 /*Camera.ctl*/);
        sc = pp_ld_u32(ctl + 0 /*CamCtl.scene*/);
        if ((pp_ld_s32(sc + 16 /*CamScene.flags*/) & 1) && idx >= pp_ld_s16(sc + 20 /*CamScene.count*/) - 1)
            {
                pp_st_u16(ctl + 14 /*CamCtl.mode*/, 8);
            }
        else
            {
                pp_st_u16(ctl + 14 /*CamCtl.mode*/, 4);
            }
        pp_st_s16(ctl + 12 /*CamCtl.idx*/, (s16)idx);
        pp_st_f32(ctl + 4 /*CamCtl.t*/, 0.0f);
        pp_st_f32(ctl + 16 /*CamCtl.f10*/, 0.0f);
        pp_st_f32(cam + 56 /*Camera.pos*/ + 0 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 0 /*CamKey.pos*/ + 0 * 4u));
        pp_st_f32(cam + 56 /*Camera.pos*/ + 1 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 0 /*CamKey.pos*/ + 1 * 4u));
        pp_st_f32(cam + 56 /*Camera.pos*/ + 2 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 0 /*CamKey.pos*/ + 2 * 4u));
        pp_st_f32(ctl + 24 /*CamCtl.look*/ + 0 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 0 /*CamKey.pos*/ + 0 * 4u));
        pp_st_f32(ctl + 24 /*CamCtl.look*/ + 1 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 0 /*CamKey.pos*/ + 1 * 4u));
        pp_st_f32(ctl + 24 /*CamCtl.look*/ + 2 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 0 /*CamKey.pos*/ + 2 * 4u));
        if (pp_ld_s32(sc + 16 /*CamScene.flags*/) & 192)
            {
                pp_st_s32(sc + 16 /*CamScene.flags*/, pp_ld_s32(sc + 16 /*CamScene.flags*/) | 256);
                pp_st_u32(sc + 32 /*CamScene.cur*/, ctl);
            }
        if (pp_ld_s32(sc + 16 /*CamScene.flags*/) & 20480)
            {
                pp_st_s32(sc + 16 /*CamScene.flags*/, pp_ld_s32(sc + 16 /*CamScene.flags*/) | 1024);
            }
        pp_call_v(0x800BFBE8u, "iii", "quat_to_mat3", 3, pp_ai(cam + 20 /*Camera.m*/), pp_ai(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 36 /*CamKey.rot*/), pp_ai(1));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(cam + 20 /*Camera.m*/), pp_ai(ctl + 36 /*CamCtl.mat*/));
        pp_call_v(0x800C0828u, "i", "mat3_transpose", 1, pp_ai(ctl + 36 /*CamCtl.mat*/));
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(cam + 20 /*Camera.m*/ + 0 * 12u + (u32)i * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 24 /*CamKey.scale*/ + 0 * 4u) * pp_ld_f32(cam + 20 /*Camera.m*/ + 0 * 12u + (u32)i * 4u));
                pp_st_f32(cam + 20 /*Camera.m*/ + 1 * 12u + (u32)i * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 24 /*CamKey.scale*/ + 1 * 4u) * pp_ld_f32(cam + 20 /*Camera.m*/ + 1 * 12u + (u32)i * 4u));
                pp_st_f32(cam + 20 /*Camera.m*/ + 2 * 12u + (u32)i * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 24 /*CamKey.scale*/ + 2 * 4u) * pp_ld_f32(cam + 20 /*Camera.m*/ + 2 * 12u + (u32)i * 4u));
            }
    }
}

PPRet pp_thunk_anim_path_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_anim_path_reset((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_anim_path_reset = { "anim_path_reset", 0x800C085Cu, "ii", 'v', 32, pp_thunk_anim_path_reset, 'g' };
