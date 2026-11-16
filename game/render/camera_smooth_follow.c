/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_smooth_follow
 *   ROM addr : 0x800BD104   size: 452 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/camera_smooth_follow.c (byte-matched; lock src/blob/camera_smooth_follow.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_smooth_follow.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_smooth_follow(u32 commands, s32 x, s32 y, s32 right, s32 bottom);

/* camera_smooth_follow @ 0x800BD104: mechanically ported by port.py */
void pp_camera_smooth_follow(u32 commands, s32 x, s32 y, s32 right, s32 bottom)
{
    {
        s32 width = (s32)((-1));
        s32 height = (s32)((-1));
        s32 size;
        u8 opcode;
        for (; ; ({ u32 _o = commands; commands += 8u; _o; }))
            {
                (opcode = (u8)(((u8)((((pp_ld_u32((commands + 0 /*Command.first*/)) & 4278190080u)) >> 24)))));
                if (((((((((s32)(opcode)) & 192)) == 64) || (((((s32)(opcode)) & 192)) == 128)) || (((((s32)(opcode)) >= 9) && (((s32)(opcode)) < 64)))) || (((((s32)(opcode)) >= 192) && (((s32)(opcode)) < 214)))))
                    continue;
                if ((((s32)(opcode)) == 242))
                    {
                        if ((x >= 0))
                            {
                                (size = (s32)(((s32)((((((pp_ld_u32((commands + 4 /*Command.second*/)) & ((u32)(16773120)))) >> 12)) + ((u32)(4)))))));
                                if ((width < 0))
                                    (width = (s32)(size));
                                else
                                    while ((size < width))
                                        {
                                            (width = (s32)((s32)width >> (1)));
                                            (x = (s32)((s32)x >> (1)));
                                        }
                                pp_st_u32((commands + 0 /*Command.first*/), (((pp_ld_u32((commands + 0 /*Command.first*/)) & 4278194175u)) | ((u32)(((x << 12))))));
                            }
                        if ((y >= 0))
                            {
                                (size = (s32)(((s32)((((pp_ld_u32((commands + 4 /*Command.second*/)) & ((u32)(4095)))) + ((u32)(4)))))));
                                if ((height < 0))
                                    (height = (s32)(size));
                                else
                                    while ((size < height))
                                        {
                                            (height = (s32)((s32)height >> (1)));
                                            (y = (s32)((s32)y >> (1)));
                                        }
                                pp_st_u32((commands + 0 /*Command.first*/), (((pp_ld_u32((commands + 0 /*Command.first*/)) & 4294963200u)) | ((u32)(y))));
                            }
                        if ((right >= 0))
                            pp_st_u32((commands + 4 /*Command.second*/), (((pp_ld_u32((commands + 4 /*Command.second*/)) & 4278194175u)) | ((u32)(((right << 12))))));
                        if ((bottom >= 0))
                            pp_st_u32((commands + 4 /*Command.second*/), (((pp_ld_u32((commands + 4 /*Command.second*/)) & 4294963200u)) | ((u32)(bottom))));
                    }
                else
                    if ((((s32)(opcode)) == 223))
                        break;
            }
    }
}

PPRet pp_thunk_camera_smooth_follow(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_smooth_follow((u32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_camera_smooth_follow = { "camera_smooth_follow", 0x800BD104u, "iiiii", 'v', 32, pp_thunk_camera_smooth_follow, 'g' };
