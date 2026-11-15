/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_target_track
 *   ROM addr : 0x800AED64   size: 636 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_camera_target_track/group.c (byte-matched; lock src/blob/groups/frontier_camera_target_track/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_target_track.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80092278(void);
s32 pp_camera_target_track(u32 pos, f32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
static void pp_func_8009211C(u32 list, u32 object);
static void pp_func_80091FBC(u32 list, u32 object, u32 before);

static /* func_80092278 @ 0x80092278: mechanically ported by port.py */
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

/* camera_target_track @ 0x800AED64: mechanically ported by port.py */
s32 pp_camera_target_track(u32 pos, f32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode)
{
    PP_FRAME(_fp, 8);
    {
        u32 object;
        u32 cam;
        u32 result;
        if ((pp_ld_s32(0x80110260u) == 0))
            return (-1);
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (cam = (u32)(pp_call_i(0x800AED20u, "", "func_800AED20", 0)));
        if ((cam == ((u32)(0))))
            {
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                return (-1);
            }
        pp_st_f32(((cam + 12 /*Cam.pos*/) + (u32)(0) * 4u), pp_ld_f32((pos + (u32)(0) * 4u)));
        pp_st_f32(((cam + 12 /*Cam.pos*/) + (u32)(1) * 4u), pp_ld_f32((pos + (u32)(1) * 4u)));
        pp_st_f32(((cam + 12 /*Cam.pos*/) + (u32)(2) * 4u), pp_ld_f32((pos + (u32)(2) * 4u)));
        pp_st_f32((cam + 24 /*Cam.volume*/), volume);
        pp_st_f32((cam + 28 /*Cam.x*/), (((x < 0x0.0p+0f)) ? 0x0.0p+0f : ((((0x1.0000000000000p+0f < x)) ? 0x1.0000000000000p+0f : x))));
        pp_st_f32((cam + 32 /*Cam.y*/), (((y < 0x0.0p+0f)) ? 0x0.0p+0f : ((((0x1.0000000000000p+0f < y)) ? 0x1.0000000000000p+0f : y))));
        pp_st_f32((cam + 36 /*Cam.f36*/), 0x1.0000000000000p+0f);
        (object = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)));
        pp_st_u8((object + 2 /*Object24.kind*/), ((u8)(2)));
        pp_st_u32((object + 4 /*Object24.value*/), value);
        pp_st_u32((object + 20 /*Object24.node*/), pp_func_80092278());
        pp_st_s32((pp_ld_u32((object + 20 /*Object24.node*/)) + 20 /*Node68.p20*/), 1);
        pp_st_u32((pp_ld_u32((object + 20 /*Object24.node*/)) + 52 /*Node68.index*/), index);
        pp_st_u32((pp_ld_u32((object + 20 /*Object24.node*/)) + 56 /*Node68.value*/), other);
        pp_st_u8((pp_ld_u32((object + 20 /*Object24.node*/)) + 27 /*Node68.mode*/), mode);
        pp_st_s32((pp_ld_u32((object + 20 /*Object24.node*/)) + 16 /*Node68.state*/), 1);
        pp_st_u8((pp_ld_u32((object + 20 /*Object24.node*/)) + 24 /*Node68.flag*/), ((u8)(0)));
        pp_st_u8((pp_ld_u32((object + 20 /*Object24.node*/)) + 26 /*Node68.live*/), ((u8)(1)));
        pp_st_u8((pp_ld_u32((object + 20 /*Object24.node*/)) + 25 /*Node68.code*/), pp_ld_u8((0x8011F5CCu + (u32)(index) * 1u)));
        pp_st_f32((object + 8 /*Object24.f8*/), 0x0.0p+0f);
        pp_st_f32((object + 12 /*Object24.f12*/), 0x0.0p+0f);
        pp_st_f32((object + 16 /*Object24.f16*/), (-0x1.0000000000000p+1f));
        pp_st_u32((pp_ld_u32((object + 20 /*Object24.node*/)) + 64 /*Node68.p64*/), ((u32)(cam)));
        (result = (u32)(pp_st_u32((cam + 40 /*Cam.tag*/), pp_ld_u32((pp_ld_u32((object + 20 /*Object24.node*/)) + 12 /*Node68.tag*/)))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801427A8u)), pp_ai((u32)(((u32)(object)))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        if ((((s32)(pp_ld_s8((cam + 8 /*Cam.active*/)))) == 0))
            {
                pp_func_80091FBC(0x801461E8u, ((u32)(cam)), pp_ld_u32((0x801461E8u + 8 /*List.head*/)));
                pp_st_s8((cam + 9 /*Cam.queued*/), ((s8)(1)));
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return ((s32)(result));
    }
}

PPRet pp_thunk_camera_target_track(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_camera_target_track((u32)a[0].v.i, (f32)a[1].v.f, (f32)a[2].v.f, (f32)a[3].v.f, (f32)a[4].v.f, (f32)a[5].v.f, (u32)a[6].v.i, (u32)a[7].v.i, (u32)a[8].v.i, (u8)a[9].v.i);
    return r;
}
const PPPortInfo pp_info_camera_target_track = { "camera_target_track", 0x800AED64u, "ifffffiiii", 'i', 32, pp_thunk_camera_target_track, 'g' };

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
