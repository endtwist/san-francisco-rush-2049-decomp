/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80092278
 *   ROM addr : 0x80092278   size: 232 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_camera_target_track/group.c (byte-matched; lock src/blob/groups/frontier_camera_target_track/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80092278.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80092278(void);
static void pp_func_8009211C(u32 list, u32 object);
static void pp_func_80091FBC(u32 list, u32 object, u32 before);

/* func_80092278 @ 0x80092278: mechanically ported by port.py */
u32 pp_func_80092278(void)
{
    {
        u32 node = (u32)(((u32)(pp_ld_u32((0x80143FF8u + 8 /*List.head*/)))));
        if ((node == ((u32)(0))))
            {
            }
        pp_st_u32((node + 12 /*Node68.tag*/), (((pp_ld_u32(0x80110254u) << ((pp_ld_u32(0x801460F8u)) & 31))) | ((pp_ld_u32((node + 12 /*Node68.tag*/)) & pp_ld_u32(0x80146104u)))));
        if ((pp_ld_u32(0x80110254u) >= ((((~pp_ld_u32(0x80146104u))) >> ((((pp_ld_u32(0x801460F8u) + ((u32)(1))))) & 31)))))
            pp_st_u32(0x80110254u, ((u32)(1)));
        else
            ({ u32 _t1 = 0x80110254u; u32 _o = pp_ld_u32(_t1); u32 _n = (u32)(_o + 1); pp_st_u32(_t1, _n); _o; });
        pp_st_u32((node + 64 /*Node68.p64*/), ((u32)(0)));
        pp_st_f32((node + 36 /*Node68.f36*/), 0x0.0p+0f);
        pp_st_f32((node + 40 /*Node68.f40*/), 0x0.0p+0f);
        pp_st_f32((node + 44 /*Node68.f44*/), 0x0.0p+0f);
        pp_st_f32((node + 32 /*Node68.f32*/), (-0x1.0000000000000p+0f));
        pp_st_f32((node + 48 /*Node68.f48*/), 0x1.0000000000000p+0f);
        pp_func_8009211C(0x80143FF8u, ((u32)(node)));
        pp_func_80091FBC(0x80144C50u, ((u32)(node)), pp_ld_u32((0x80144C50u + 8 /*List.head*/)));
        pp_st_u32((node + 8 /*Node68.list*/), 0x80144C50u);
        return node;
    }
}

PPRet pp_thunk_func_80092278(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80092278();
    return r;
}
const PPPortInfo pp_info_func_80092278 = { "func_80092278", 0x80092278u, "", 'i', 32, pp_thunk_func_80092278, 'g' };

static /* func_8009211C @ 0x8009211C: mechanically ported by port.py */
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

static /* func_80091FBC @ 0x80091FBC: mechanically ported by port.py */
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
