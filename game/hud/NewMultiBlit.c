/*
 * NewMultiBlit — creates a chain of blits from a table of descriptors.
 *
 * mblit points at nblits 36-byte descriptors (texture name, offset, width, height, crop, alpha, depth, animation function and id). For each
 * one it makes a blit with NewBlit at (ulx + offset), copies the alpha, depth, crop and size fields, and, when an animation function is
 * given, stores it and its id; a procedurally drawn blit (name -1) uses the function as its image, otherwise the function is called once
 * and the whole chain is removed if it returns 0. The blits are linked through +60; the first is returned.
 *
 * ROM: 0x800B37E8 (468 bytes)
 */
#include "pp_rt.h"

u32 pp_NewMultiBlit(s16 ulx, s16 uly, u32 mblit, s16 nblits);

u32 pp_NewMultiBlit(s16 ulx, s16 uly, u32 mblit, s16 nblits)
{
    {
        u32 rootblit;
        u32 lastblit;
        u32 curblit;
        s32 i;
        if (nblits <= 0)
            return 0;
        rootblit = 0;
        lastblit = 0;
        for (i = 0; i < nblits; i++)
            {
                curblit = pp_call_i(0x800B3704u, "iiii", "NewBlit", 4, pp_ai(pp_ld_u32(mblit + (u32)i * 36u + 0 /*MultiBlit.texname*/)), pp_ai((u32)(ulx + pp_ld_s16(mblit + (u32)i * 36u + 4 /*MultiBlit.dulx*/))), pp_ai((u32)(uly + pp_ld_s16(mblit + (u32)i * 36u + 6 /*MultiBlit.duly*/))), pp_ai(pp_ld_u32(mblit + (u32)i * 36u + 32 /*MultiBlit.animid*/) & 2147483648u));
                pp_st_u8(curblit + 24 /*Blit.Alpha*/, (u8)pp_ld_u32(mblit + (u32)i * 36u + 24 /*MultiBlit.alpha*/));
                pp_st_u16(curblit + 18 /*Blit.Z*/, (u16)pp_ld_u32(mblit + (u32)i * 36u + 20 /*MultiBlit.zdepth*/));
                pp_st_s16(curblit + 32 /*Blit.Left*/, pp_ld_s16(mblit + (u32)i * 36u + 16 /*MultiBlit.left*/));
                pp_st_s16(curblit + 28 /*Blit.Top*/, pp_ld_s16(mblit + (u32)i * 36u + 12 /*MultiBlit.top*/));
                pp_st_s16(curblit + 34 /*Blit.Right*/, pp_ld_s16(mblit + (u32)i * 36u + 18 /*MultiBlit.right*/));
                pp_st_s16(curblit + 30 /*Blit.Bot*/, pp_ld_s16(mblit + (u32)i * 36u + 14 /*MultiBlit.bot*/));
                if (pp_ld_s16(mblit + (u32)i * 36u + 8 /*MultiBlit.width*/) >= 0)
                    pp_st_s16(curblit + 20 /*Blit.Width*/, pp_ld_s16(mblit + (u32)i * 36u + 8 /*MultiBlit.width*/));
                if (pp_ld_s16(mblit + (u32)i * 36u + 10 /*MultiBlit.height*/) >= 0)
                    pp_st_s16(curblit + 22 /*Blit.Height*/, pp_ld_s16(mblit + (u32)i * 36u + 10 /*MultiBlit.height*/));
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(curblit));
                if (pp_ld_u32(mblit + (u32)i * 36u + 28 /*MultiBlit.animfunc*/))
                    {
                        pp_st_u32(curblit + 44 /*Blit.AnimID*/, pp_ld_u32(mblit + (u32)i * 36u + 32 /*MultiBlit.animid*/) & 2147483647u);
                        if (pp_ld_u32(mblit + (u32)i * 36u + 0 /*MultiBlit.texname*/) == (u32)-1)
                            {
                                pp_st_u32(curblit + 8 /*Blit.Info*/, pp_ld_u32(mblit + (u32)i * 36u + 28 /*MultiBlit.animfunc*/));
                                pp_st_u32(curblit + 4 /*Blit.Image*/, curblit);
                                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(curblit));
                            }
                        else
                            {
                                pp_st_u32(curblit + 40 /*Blit.AnimFunc*/, pp_ld_u32(mblit + (u32)i * 36u + 28 /*MultiBlit.animfunc*/));
                                if (!(s32)pp_call_i(pp_ld_u32(curblit + 40 /*Blit.AnimFunc*/), "i", "indirect", 1, pp_ai(curblit)))
                                    {
                                        pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(curblit));
                                        return rootblit;
                                    }
                            }
                    }
                if (i == 0)
                    rootblit = curblit;
                else
                    pp_st_u32(lastblit + 60 /*Blit.child*/, curblit);
                lastblit = curblit;
            }
        return rootblit;
    }
}

PPRet pp_thunk_NewMultiBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_NewMultiBlit((s16)a[0].v.i, (s16)a[1].v.i, a[2].v.i, (s16)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_NewMultiBlit = { "NewMultiBlit", 0x800B37E8u, "iiii", 'i', 32, pp_thunk_NewMultiBlit, 'g' };
