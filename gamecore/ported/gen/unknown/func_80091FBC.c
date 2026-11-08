/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80091FBC
 *   ROM addr : 0x80091FBC   size: 352 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80091FBC.c (byte-matched; lock src/blob/func_80091FBC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80091FBC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80091FBC(u32 list, u32 object, u32 before);

/* func_80091FBC @ 0x80091FBC: mechanically ported by port.py */
void pp_func_80091FBC(u32 list, u32 object, u32 before)
{
    {
        u32 node;
        u32 at;
        u32 current;
        u32 header;
        u32 next;
        if ((object == ((u32)(0))))
            return;
        if (pp_ld_u8((list + 0 /*List.indirect*/)))
            {
                (node = (u32)(pp_ld_u32((object + 0 /*Link.next*/))));
                if (before)
                    (at = (u32)(pp_ld_u32((before + 0 /*Link.next*/))));
                else
                    (at = (u32)(((u32)(0))));
            }
        else
            {
                (node = (u32)(object));
                (at = (u32)(before));
            }
        if (before)
            {
                if (pp_ld_u8((list + 1 /*List.doubly*/)))
                    {
                        if (pp_ld_u32((at + 4 /*Link.prev*/)))
                            {
                                if (pp_ld_u8((list + 0 /*List.indirect*/)))
                                    pp_st_u32((pp_ld_u32((pp_ld_u32((at + 4 /*Link.prev*/)) + 0 /*Link.next*/)) + 0 /*Link.next*/), object);
                                else
                                    pp_st_u32((pp_ld_u32((at + 4 /*Link.prev*/)) + 0 /*Link.next*/), object);
                            }
                        else
                            pp_st_u32((list + 8 /*List.head*/), object);
                        pp_st_u32((node + 4 /*Link.prev*/), pp_ld_u32((at + 4 /*Link.prev*/)));
                        pp_st_u32((at + 4 /*Link.prev*/), object);
                    }
                else
                    if ((before == pp_ld_u32((list + 8 /*List.head*/))))
                        pp_st_u32((list + 8 /*List.head*/), object);
                    else
                        if (pp_ld_u8((list + 0 /*List.indirect*/)))
                            {
                                (current = (u32)(pp_ld_u32((list + 8 /*List.head*/))));
                                while (current)
                                    {
                                        (header = (u32)(pp_ld_u32((current + 0 /*Link.next*/))));
                                        (next = (u32)(pp_ld_u32((header + 0 /*Link.next*/))));
                                        if ((before == next))
                                            {
                                                pp_st_u32((header + 0 /*Link.next*/), object);
                                                (next = (u32)(pp_ld_u32((pp_ld_u32((current + 0 /*Link.next*/)) + 0 /*Link.next*/))));
                                            }
                                        (current = (u32)(next));
                                    }
                            }
                        else
                            {
                                (current = (u32)(pp_ld_u32((list + 8 /*List.head*/))));
                                while (current)
                                    {
                                        (header = (u32)(pp_ld_u32((current + 0 /*Link.next*/))));
                                        if ((before == header))
                                            {
                                                pp_st_u32((current + 0 /*Link.next*/), object);
                                                (header = (u32)(object));
                                            }
                                        (current = (u32)(header));
                                    }
                            }
            }
        else
            {
                if (pp_ld_u8((list + 1 /*List.doubly*/)))
                    pp_st_u32((node + 4 /*Link.prev*/), pp_ld_u32((list + 12 /*List.tail*/)));
                if (pp_ld_u32((list + 12 /*List.tail*/)))
                    {
                        if (pp_ld_u8((list + 0 /*List.indirect*/)))
                            pp_st_u32((pp_ld_u32((pp_ld_u32((list + 12 /*List.tail*/)) + 0 /*Link.next*/)) + 0 /*Link.next*/), object);
                        else
                            pp_st_u32((pp_ld_u32((list + 12 /*List.tail*/)) + 0 /*Link.next*/), object);
                    }
                else
                    pp_st_u32((list + 8 /*List.head*/), object);
                pp_st_u32((list + 12 /*List.tail*/), object);
            }
        pp_st_u32((node + 0 /*Link.next*/), before);
        ({ u32 _t1 = (list + 4 /*List.count*/); u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o + 1); pp_st_u32(_t1, _n); _o; });
    }
}

PPRet pp_thunk_func_80091FBC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80091FBC((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_80091FBC = { "func_80091FBC", 0x80091FBCu, "iii", 'v', 32, pp_thunk_func_80091FBC, 'g' };
