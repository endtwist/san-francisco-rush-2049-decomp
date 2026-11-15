/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_clip_planes
 *   ROM addr : 0x800BF2B8   size: 220 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/codex_entity_helpers_a10/group.c (byte-matched; lock src/blob/groups/codex_entity_helpers_a10/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_clip_planes.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80091BA8(s32 h);
static void pp_func_800BF01C(u32 c);
void pp_camera_clip_planes(s32 h, u32 p, s32 unused, f32 a, f32 b);

static /* func_80091BA8 @ 0x80091BA8: mechanically ported by port.py */
u32 pp_func_80091BA8(s32 h)
{
    {
        if ((h == (-1)))
            {
                return ((u32)(0));
            }
        if ((pp_ld_s32(((pp_ld_u32(0x80110244u) + (u32)((h & pp_ld_s32(0x80146104u))) * 68u) + 12 /*Entity.id*/)) != h))
            {
                return ((u32)(0));
            }
        return (pp_ld_u32(0x80110244u) + (u32)((h & pp_ld_s32(0x80146104u))) * 68u);
    }
}

static /* func_800BF01C @ 0x800BF01C: mechanically ported by port.py */
void pp_func_800BF01C(u32 c)
{
    {
        if (c)
            {
            }
        /* if (0) block dropped */
    }
}

/* camera_clip_planes @ 0x800BF2B8: mechanically ported by port.py */
void pp_camera_clip_planes(s32 h, u32 p, s32 unused, f32 a, f32 b)
{
    {
        u32 e;
        u32 c;
        f32 value;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (e = (u32)(pp_func_80091BA8(h)));
        if ((e != ((u32)(0))))
            {
                (c = (u32)(pp_ld_u32((e + 64 /*Entity.cam*/))));
                pp_func_800BF01C(c);
                pp_st_f32((c + 12 /*CamSlot.x*/), pp_ld_f32((p + (u32)(0) * 4u)));
                pp_st_f32((c + 16 /*CamSlot.y*/), pp_ld_f32((p + (u32)(1) * 4u)));
                pp_st_f32((c + 20 /*CamSlot.z*/), pp_ld_f32((p + (u32)(2) * 4u)));
                if ((a < 0x0.0p+0f))
                    {
                        pp_st_f32((c + 28 /*CamSlot.blend*/), 0x0.0p+0f);
                    }
                else
                    {
                        if ((a > 0x1.0000000000000p+0f))
                            (value = (f32)(0x1.0000000000000p+0f));
                        else
                            (value = (f32)(a));
                        pp_st_f32((c + 28 /*CamSlot.blend*/), value);
                    }
                pp_st_f32((c + 36 /*CamSlot.extra*/), b);
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_camera_clip_planes(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_clip_planes((s32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i, (f32)a[3].v.f, (f32)a[4].v.f);
    return r;
}
const PPPortInfo pp_info_camera_clip_planes = { "camera_clip_planes", 0x800BF2B8u, "iiiff", 'v', 32, pp_thunk_camera_clip_planes, 'g' };
