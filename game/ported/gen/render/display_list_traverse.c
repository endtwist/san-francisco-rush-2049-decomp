/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : display_list_traverse
 *   ROM addr : 0x800963E8   size: 468 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/display_list_traverse.c (byte-matched; lock src/blob/display_list_traverse.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/display_list_traverse.c (see docs/058). */
#include "pp_rt.h"

void pp_display_list_traverse(u32 dl, u32 match, u32 replace, s32 flags, u32 cb);

/* display_list_traverse @ 0x800963E8: mechanically ported by port.py */
void pp_display_list_traverse(u32 dl, u32 match, u32 replace, s32 flags, u32 cb)
{
    {
        u32 w0;
        u32 addr;
        while ((pp_ld_u32(dl) != 3741319168u))
            {
                if ((((pp_ld_u32(dl) & 4278190080u)) == 3724541952u))
                    {
                        (w0 = (u32)(pp_ld_u32(({ u32 _o = dl; dl += 4u; _o; }))));
                        (addr = (u32)(pp_ld_u32(dl)));
                        if ((addr & ((u32)(251658240))))
                            {
                                (addr = (u32)((u32)addr & (u32)(4043309055u)));
                            }
                        else
                            if ((!((addr & 4278190080u))))
                                {
                                    (addr = (u32)((u32)addr + (u32)(2147483648u)));
                                }
                        if ((((flags & 8)) && (addr == match)))
                            {
                                pp_st_u32(dl, replace);
                            }
                        ({ u32 _o = dl; dl += 4u; _o; });
                        if ((!((w0 & ((u32)(16711680))))))
                            {
                                if ((!((flags & 4))))
                                    {
                                        pp_display_list_traverse(((u32)(addr)), match, replace, flags, cb);
                                    }
                            }
                        else
                            {
                                (dl = (u32)(((u32)(addr))));
                            }
                    }
                else
                    if ((((pp_ld_u32(dl) & 4278190080u)) == 3774873600u))
                        {
                            (addr = (u32)(pp_ld_u32((dl + (u32)(1) * 4u))));
                            (dl += (u32)(2) * 4u);
                            if ((addr & ((u32)(251658240))))
                                {
                                    (addr = (u32)((u32)addr & (u32)(4043309055u)));
                                }
                            else
                                if ((!((addr & 4278190080u))))
                                    {
                                        (addr = (u32)((u32)addr + (u32)(2147483648u)));
                                    }
                            if ((((pp_ld_u32(dl) & 4278190080u)) == ((u32)(67108864))))
                                {
                                    (dl += (u32)(2) * 4u);
                                    if ((flags & 2))
                                        {
                                            (dl = (u32)(((u32)(addr))));
                                        }
                                    else
                                        if ((flags & 1))
                                            {
                                                pp_display_list_traverse(((u32)(addr)), match, replace, flags, cb);
                                            }
                                }
                            else
                                {
                                    (dl += (u32)(2) * 4u);
                                }
                        }
                    else
                        if ((cb != ((u32)(0))))
                            {
                                (dl += (u32)(((s32)pp_call_i((u32)(cb), "i", "indirect", 1, pp_ai((u32)(dl))))) * 4u);
                            }
                        else
                            {
                                (dl += (u32)(2) * 4u);
                            }
            }
    }
}

PPRet pp_thunk_display_list_traverse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_display_list_traverse((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_display_list_traverse = { "display_list_traverse", 0x800963E8u, "iiiii", 'v', 32, pp_thunk_display_list_traverse, 'g' };
