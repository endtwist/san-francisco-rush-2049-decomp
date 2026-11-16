/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008C074
 *   ROM addr : 0x8008C074   size: 1232 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_vertices_b88/group.c (byte-matched; lock src/blob/groups/codex_vertices_b88/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008C074.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008C074(u32 record, s32 count, u32 positions, u16 parameter, u32 color, u16 flags, s32 indexed);

/* func_8008C074 @ 0x8008C074: mechanically ported by port.py */
void pp_func_8008C074(u32 record, s32 count, u32 positions, u16 parameter, u32 color, u16 flags, s32 indexed)
{
    {
        u32 texture;
        s32 i;
        s32 corner;
        if ((!count))
            (count = (s32)(((s32)(pp_ld_s16((record + 0 /*Record88.count*/))))));
        else
            pp_st_s16((record + 0 /*Record88.count*/), ((s16)(count)));
        if (flags)
            pp_st_u16((record + 2 /*Record88.flags*/), flags);
        if (indexed)
            {
                pp_st_u16((record + 4 /*Record88.parameter*/), parameter);
                ({ u32 _t1 = (record + 2 /*Record88.flags*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) | (s32)(1024))); });
            }
        if ((((s32)(pp_ld_u16((record + 2 /*Record88.flags*/)))) & 1024))
            {
                (texture = (u32)((pp_ld_u32(((0x80151AE8u + (u32)((((s32)(pp_ld_u16((record + 4 /*Record88.parameter*/)))) >> 10)) * 8u) + 0 /*TextureList8.entries*/)) + (u32)((((s32)(pp_ld_u16((record + 4 /*Record88.parameter*/)))) & 1023)) * 36u)));
            }
        else
            (texture = (u32)(((u32)(0))));
        for ((i = (s32)(0)); (i < count); (i++))
            {
                if (texture)
                    {
                        (corner = (s32)(i));
                        if ((((s32)(pp_ld_s8(0x80140A04u))) && ((((s32)(pp_ld_u16((record + 2 /*Record88.flags*/)))) & 128))))
                            (corner = (s32)((i + 4)));
                        switch (corner)
                            {
                                case 0:
                                    if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(65536))))
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 5))));
                                    else
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 6)) - 16))));
                                if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(131072))))
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 5))));
                                else
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 6)) - 16))));
                                break;
                                case 1:
                                    if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(65536))))
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)(0)));
                                    else
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 5)) - 16))));
                                if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(131072))))
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 5))));
                                else
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 6)) - 16))));
                                break;
                                case 2:
                                    if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(65536))))
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)(0)));
                                    else
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 5)) - 16))));
                                if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(131072))))
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)(0)));
                                else
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 5)) - 16))));
                                break;
                                case 3:
                                    if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(65536))))
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 5))));
                                    else
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 6)) - 16))));
                                if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(131072))))
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)(0)));
                                else
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 5)) - 16))));
                                break;
                                case 4:
                                    if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(65536))))
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)(0)));
                                    else
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 5)) - 16))));
                                if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(131072))))
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 5))));
                                else
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 6)) - 16))));
                                break;
                                case 5:
                                    if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(65536))))
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 5))));
                                    else
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 6)) - 16))));
                                if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(131072))))
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 5))));
                                else
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 6)) - 16))));
                                break;
                                case 6:
                                    if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(65536))))
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 5))));
                                    else
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 6)) - 16))));
                                if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(131072))))
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)(0)));
                                else
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 5)) - 16))));
                                break;
                                case 7:
                                    if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(65536))))
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)(0)));
                                    else
                                        pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 12 /*Vertex20.s*/), ((s16)((((((s32)(pp_ld_u16((texture + 16 /*Texture36.width*/)))) << 5)) - 16))));
                                if ((pp_ld_u32((texture + 28 /*Texture36.flags*/)) & ((u32)(131072))))
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)(0)));
                                else
                                    pp_st_s16((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 14 /*Vertex20.t*/), ((s16)((((((s32)(pp_ld_u16((texture + 18 /*Texture36.height*/)))) << 5)) - 16))));
                                break;
                            }
                    }
                if (positions)
                    {
                        if ((((s32)(pp_ld_u16((record + 2 /*Record88.flags*/)))) & 16384))
                            {
                                pp_st_f32((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 0 /*Vertex20.x*/), pp_ld_f32(((positions + (u32)(i) * 12u) + 0 /*Vec3.x*/)));
                                pp_st_f32((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 4 /*Vertex20.y*/), pp_ld_f32(((positions + (u32)(i) * 12u) + 4 /*Vec3.y*/)));
                            }
                        else
                            {
                                pp_st_f32((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 0 /*Vertex20.x*/), (pp_ld_f32(((positions + (u32)(i) * 12u) + 0 /*Vec3.x*/)) * 0x1.0000000000000p+4f));
                                pp_st_f32((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 4 /*Vertex20.y*/), (pp_ld_f32(((positions + (u32)(i) * 12u) + 4 /*Vec3.y*/)) * 0x1.0000000000000p+4f));
                                pp_st_f32((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 8 /*Vertex20.z*/), (pp_ld_f32(((positions + (u32)(i) * 12u) + 8 /*Vec3.z*/)) * 0x1.0000000000000p+4f));
                            }
                    }
                if (color)
                    pp_st_u32((((record + 8 /*Record88.vertices*/) + (u32)(i) * 20u) + 16 /*Vertex20.color*/), pp_ld_u32(((u32)(color))));
            }
    }
}

PPRet pp_thunk_func_8008C074(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008C074((u32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (u16)a[3].v.i, (u32)a[4].v.i, (u16)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008C074 = { "func_8008C074", 0x8008C074u, "iiiiiii", 'v', 32, pp_thunk_func_8008C074, 'g' };
