/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009211C
 *   ROM addr : 0x8009211C   size: 348 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8009211C.c (byte-matched; lock src/blob/func_8009211C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009211C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8009211C(u32 list, u32 object);

/* func_8009211C @ 0x8009211C: mechanically ported by port.py */
void pp_func_8009211C(u32 list, u32 object)
{
    {
        u32 node;
        u32 current;
        u32 header;
        u32 next;
        if ((object == ((u32)(0))))
            return;
        if (pp_ld_u8((list + 0 /*List.indirect*/)))
            (node = (u32)(pp_ld_u32((object + 0 /*Link.next*/))));
        else
            (node = (u32)(object));
        if (pp_ld_u8((list + 1 /*List.doubly*/)))
            {
                if (pp_ld_u32((node + 0 /*Link.next*/)))
                    {
                        if (pp_ld_u8((list + 0 /*List.indirect*/)))
                            pp_st_u32((pp_ld_u32((pp_ld_u32((node + 0 /*Link.next*/)) + 0 /*Link.next*/)) + 4 /*Link.prev*/), pp_ld_u32((node + 4 /*Link.prev*/)));
                        else
                            pp_st_u32((pp_ld_u32((node + 0 /*Link.next*/)) + 4 /*Link.prev*/), pp_ld_u32((node + 4 /*Link.prev*/)));
                    }
                else
                    pp_st_u32((list + 12 /*List.tail*/), pp_ld_u32((node + 4 /*Link.prev*/)));
                if (pp_ld_u32((node + 4 /*Link.prev*/)))
                    {
                        if (pp_ld_u8((list + 0 /*List.indirect*/)))
                            pp_st_u32((pp_ld_u32((pp_ld_u32((node + 4 /*Link.prev*/)) + 0 /*Link.next*/)) + 0 /*Link.next*/), pp_ld_u32((node + 0 /*Link.next*/)));
                        else
                            pp_st_u32((pp_ld_u32((node + 4 /*Link.prev*/)) + 0 /*Link.next*/), pp_ld_u32((node + 0 /*Link.next*/)));
                    }
                else
                    pp_st_u32((list + 8 /*List.head*/), pp_ld_u32((node + 0 /*Link.next*/)));
            }
        else
            if ((object == pp_ld_u32((list + 8 /*List.head*/))))
                {
                    pp_st_u32((list + 8 /*List.head*/), pp_ld_u32((node + 0 /*Link.next*/)));
                    if ((pp_ld_u32((list + 8 /*List.head*/)) == ((u32)(0))))
                        pp_st_u32((list + 12 /*List.tail*/), ((u32)(0)));
                }
            else
                if (pp_ld_u8((list + 0 /*List.indirect*/)))
                    {
                        (current = (u32)(pp_ld_u32((list + 8 /*List.head*/))));
                        while (current)
                            {
                                (header = (u32)(pp_ld_u32((current + 0 /*Link.next*/))));
                                (next = (u32)(pp_ld_u32((header + 0 /*Link.next*/))));
                                if ((object == next))
                                    {
                                        pp_st_u32((header + 0 /*Link.next*/), pp_ld_u32((node + 0 /*Link.next*/)));
                                        if ((pp_ld_u32((node + 0 /*Link.next*/)) == ((u32)(0))))
                                            pp_st_u32((list + 12 /*List.tail*/), current);
                                        break;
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
                                if ((object == header))
                                    {
                                        pp_st_u32((current + 0 /*Link.next*/), pp_ld_u32((node + 0 /*Link.next*/)));
                                        if ((pp_ld_u32((node + 0 /*Link.next*/)) == ((u32)(0))))
                                            pp_st_u32((list + 12 /*List.tail*/), current);
                                        break;
                                    }
                                (current = (u32)(header));
                            }
                    }
        ({ u32 _t1 = (list + 4 /*List.count*/); u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o - 1); pp_st_u32(_t1, _n); _o; });
    }
}

PPRet pp_thunk_func_8009211C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009211C((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8009211C = { "func_8009211C", 0x8009211Cu, "ii", 'v', 32, pp_thunk_func_8009211C, 'g' };
