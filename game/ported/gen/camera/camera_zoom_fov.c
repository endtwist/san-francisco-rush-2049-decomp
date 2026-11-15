/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_zoom_fov
 *   ROM addr : 0x800BDEBC   size: 444 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_zoom_fov.c (byte-matched; lock src/blob/camera_zoom_fov.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_zoom_fov.c (see docs/058). */
#include "pp_rt.h"

static s8 pp_func_800BDEB0(void);
s16 pp_camera_zoom_fov(s16 width, u32 text);

static /* func_800BDEB0 @ 0x800BDEB0: mechanically ported by port.py */
s8 pp_func_800BDEB0(void)
{
    {
        return pp_ld_s8(0x80149B70u);
    }
}

/* camera_zoom_fov @ 0x800BDEBC: mechanically ported by port.py */
s16 pp_camera_zoom_fov(s16 width, u32 text)
{
    {
        u32 start;
        s16 lines;
        s32 step;
        u32 p;
        s16 ch;
        s16 w;
        s16 n;
        s16 gap;
        u32 space;
        s8 wide;
        (wide = (s8)(((s8)(((((s32)(pp_ld_u8(text))) == 255))))));
        if (wide)
            {
                (start = (u32)(((u32)(text) + (u32)(1) * 1u)));
                (step = (s32)(2));
            }
        else
            {
                (start = (u32)(text));
                (step = (s32)(1));
            }
        (gap = (s16)(((s16)(pp_func_800BDEB0()))));
        (w = (s16)(((s16)(0))));
        (n = (s16)(((s16)(0))));
        (lines = (s16)(((s16)(0))));
        (space = (u32)(((u32)(0))));
        for (; ; )
            {
                (p = (u32)(start));
                for (; ; )
                    {
                        if (wide)
                            {
                                (ch = (s16)(((s16)((((((s32)(pp_ld_u8((p + (u32)(0) * 1u)))) << 8)) | ((s32)(pp_ld_u8((p + (u32)(1) * 1u)))))))));
                            }
                        else
                            {
                                (ch = (s16)(((s16)(pp_ld_u8(p)))));
                            }
                        if (((((s32)(ch)) == 32) && (((s32)(w)) == 0)))
                            {
                                (start += (u32)(step) * 1u);
                                (p = (u32)(start));
                                continue;
                            }
                        if ((((s32)(ch)) == 0))
                            {
                                break;
                            }
                        if ((((s32)(ch)) == 13))
                            {
                                break;
                            }
                        if ((((s32)(ch)) == 10))
                            {
                                break;
                            }
                        (w = (s16)((s32)w + (s32)(((s32)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai((u32)(((u16)(ch)))))))));
                        if ((((s32)(ch)) != 32))
                            {
                                (w = (s16)((s32)w + (s32)(((s32)(gap)))));
                            }
                        else
                            if ((space != ((u32)(p) - (u32)(step) * 1u)))
                                {
                                    (space = (u32)(p));
                                }
                        (p += (u32)(step) * 1u);
                        if (((((s32)(width)) < ((s32)(w))) && (space != ((u32)(0)))))
                            {
                                (p = (u32)(space));
                                break;
                            }
                        (n++);
                    }
                if (start)
                    {
                    }
                (lines++);
                if (((((s32)(ch)) == 0) || (((s32)(lines)) == 32767)))
                    {
                        break;
                    }
                (start = (u32)(((u32)(step) * 1u + (u32)(p))));
                (n = (s16)(((s16)(0))));
                (w = (s16)(((s16)(0))));
                (space = (u32)(((u32)(0))));
            }
        return lines;
    }
}

PPRet pp_thunk_camera_zoom_fov(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_camera_zoom_fov((s16)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_camera_zoom_fov = { "camera_zoom_fov", 0x800BDEBCu, "ii", 'i', 16, pp_thunk_camera_zoom_fov, 'g' };
