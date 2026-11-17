/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_scene_dir_get
 *   ROM addr : 0x800C1A00   size: 352 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C1A00.c (byte-matched; lock src/blob/func_800C1A00.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/camera_scene_dir_get.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_scene_dir_get(s32 id, u32 out);

/* camera_scene_dir_get @ 0x800C1A00: mechanically ported by port.py */
void pp_camera_scene_dir_get(s32 id, u32 out)
{
    {
        s32 i;
        u32 ctl;
        u32 sc;
        pp_st_f32(out + 0 * 4u, 0.0f);
        pp_st_f32(out + 1 * 4u, 0.0f);
        pp_st_f32(out + 2 * 4u, 0.0f);
        for (i = 0; i < pp_ld_s32(0x8013F1DCu); i++)
            {
                ctl = pp_ld_u32(pp_ld_u32(0x8013C300u + (u32)i * 4u) + 108 /*Camera.ctl*/);
                sc = pp_ld_u32(ctl + 0 /*CamCtl.scene*/);
                if (id == pp_ld_s16(sc + 22 /*CamScene.id*/))
                    {
                        if (pp_ld_u16(ctl + 14 /*CamCtl.mode*/) & 8)
                            {
                                pp_st_f32(out + 0 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 12 /*CamKey.dir*/ + 0 * 4u) * -pp_ld_f32(ctl + 16 /*CamCtl.f10*/));
                                pp_st_f32(out + 1 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 12 /*CamKey.dir*/ + 1 * 4u) * -pp_ld_f32(ctl + 16 /*CamCtl.f10*/));
                                pp_st_f32(out + 2 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 12 /*CamKey.dir*/ + 2 * 4u) * -pp_ld_f32(ctl + 16 /*CamCtl.f10*/));
                                return;
                            }
                        pp_st_f32(out + 0 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 12 /*CamKey.dir*/ + 0 * 4u) * pp_ld_f32(ctl + 16 /*CamCtl.f10*/));
                        pp_st_f32(out + 1 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 12 /*CamKey.dir*/ + 1 * 4u) * pp_ld_f32(ctl + 16 /*CamCtl.f10*/));
                        pp_st_f32(out + 2 * 4u, pp_ld_f32(pp_ld_u32(sc + 28 /*CamScene.keys*/) + (u32)pp_ld_s16(ctl + 12 /*CamCtl.idx*/) * 68u + 12 /*CamKey.dir*/ + 2 * 4u) * pp_ld_f32(ctl + 16 /*CamCtl.f10*/));
                        return;
                    }
            }
    }
}

PPRet pp_thunk_camera_scene_dir_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_scene_dir_get((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_camera_scene_dir_get = { "camera_scene_dir_get", 0x800C1A00u, "ii", 'v', 32, pp_thunk_camera_scene_dir_get, 'g' };
