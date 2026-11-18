/*
 * camera_scene_trigger_update — object callback that triggers a camera scene from the road.
 *
 * When a car's wheel polygon carries the camera scene id, sets the scene's
 * trigger bit.
 *
 * ROM: 0x8010C2E4 (356 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

s32 pp_camera_scene_trigger_update(u32 cam, u32 player, s32 arg2, s32 arg3);

/* camera_scene_trigger_update @ 0x8010C2E4 */
s32 pp_camera_scene_trigger_update(u32 cam, u32 player, s32 arg2, s32 arg3)
{
    {
        s32 idx;
        u32 car;
        u32 ctl;
        u32 sc;
        s32 id;
        u16 f0;
        u16 f1;
        u16 f2;
        u16 f3;
        idx = pp_ld_s16(player);
        car = 0x8014A250u + (u32)idx * 2056u;
        if (pp_ld_s8(car + 1600 /*Car.b640*/) != 0 || pp_ld_s16(car + 1732 /*Car.s6C4*/) >= 0)
            {
                return 0;
            }
        if (cam == 0)
            {
                ;
            }
        ctl = pp_ld_u32(cam + 108 /*Camera.ctl*/);
        sc = LDR(heap_800B2DF8_1536, ctl, scene);
        id = LDR(heap_80097798_1194272, sc, id);
        id = id << 11;
        f0 = pp_ld_u16(LD(g_g_polys) + pp_ld_u16(car + 1440 /*Car.wheelPoly*/ + 0 * 2u) * 24u + 2 /*Poly24.flags*/);
        f1 = pp_ld_u16(LD(g_g_polys) + pp_ld_u16(car + 1440 /*Car.wheelPoly*/ + 1 * 2u) * 24u + 2 /*Poly24.flags*/);
        f2 = pp_ld_u16(LD(g_g_polys) + pp_ld_u16(car + 1440 /*Car.wheelPoly*/ + 2 * 2u) * 24u + 2 /*Poly24.flags*/);
        f3 = pp_ld_u16(LD(g_g_polys) + pp_ld_u16(car + 1440 /*Car.wheelPoly*/ + 3 * 2u) * 24u + 2 /*Poly24.flags*/);
        if (((f0 & 32) && (f0 & 63488) == id) || ((f1 & 32) && (f1 & 63488) == id) || ((f2 & 32) && (f2 & 63488) == id) || ((f3 & 32) && (f3 & 63488) == id))
            {
                if ((pp_ld_u32(sc + 16 /*CamScene.flags*/) >> 24) == 0 || (pp_ld_u32(sc + 16 /*CamScene.flags*/) & 16384))
                    {
                        pp_st_u32(sc + 16 /*CamScene.flags*/, pp_ld_u32(sc + 16 /*CamScene.flags*/) | 512);
                    }
                pp_st_u32(sc + 16 /*CamScene.flags*/, pp_ld_u32(sc + 16 /*CamScene.flags*/) | (u32)(1 << ((idx + 24) & 31)));
            }
        else
            {
                pp_st_u32(sc + 16 /*CamScene.flags*/, pp_ld_u32(sc + 16 /*CamScene.flags*/) & (u32)~(1 << ((idx + 24) & 31)));
            }
        return 0;
    }
}

PPRet pp_thunk_camera_scene_trigger_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_camera_scene_trigger_update(a[0].v.i, a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_camera_scene_trigger_update = { "camera_scene_trigger_update", 0x8010C2E4u, "iiii", 'i', 32, pp_thunk_camera_scene_trigger_update, 'g' };
