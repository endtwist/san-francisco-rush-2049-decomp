/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E681C
 *   ROM addr : 0x800E681C   size: 716 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/func_800E681C/group.c (byte-matched; lock src/blob/groups/func_800E681C/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E681C.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800E627C(u32 st, u32 in);
static void pp_func_800E6460(u32 st, u32 in);
void pp_func_800E681C(void);
static void pp_func_800E6AE8(u32 st, u32 in);

static /* func_800E627C @ 0x800E627C: mechanically ported by port.py */
void pp_func_800E627C(u32 st, u32 in)
{
    {
        f32 x;
        f32 q;
        f32 d;
        f32 prev;
        if ((((s32)(pp_ld_s8(0x8013FECBu))) != 0))
            {
                pp_st_f32((st + 1824 /*.steer*/), 0x0.0p+0f);
                return;
            }
        (x = (f32)(pp_ld_f32(((0x80140620u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 8u) + (u32)(0) * 4u))));
        (prev = (f32)(pp_ld_f32((st + 1824 /*.steer*/))));
        if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(2) * 4u)) == ((u32)(25))))
            {
                if ((x < pp_ld_f32(0x80124498u)))
                    {
                        f32 c = (f32)(pp_ld_f32(0x8012449Cu));
                        (x = (f32)((f32)x + (f32)(c)));
                    }
                else
                    if ((pp_ld_f32(0x801244A0u) < x))
                        {
                            (x = (f32)((f32)x - (f32)(pp_ld_f32(0x801244A0u))));
                        }
                    else
                        {
                            (x = (f32)(((f32)(0x0.0p+0))));
                        }
            }
        else
            {
                (x = (f32)((((((x >= 0x0.0p+0f) ? x : (-x))) * (((x >= 0x0.0p+0f) ? x : (-x)))) * x)));
            }
        (q = (f32)((x * 0x1.fc00000000000p+6f)));
        (x = (f32)((((f32)(pp_f2i_s32((((q < 0x0.0p+0f) ? (q - 0x1.0000000000000p-1f) : (q + 0x1.0000000000000p-1f)))))) / ((f32)(127)))));
        (d = (f32)((x - prev)));
        if ((pp_ld_f32(0x801244A4u) < d))
            {
                (prev = (f32)(x));
            }
        else
            if ((d < pp_ld_f32(0x801244A8u)))
                {
                    (prev = (f32)(x));
                }
        if (((((((s32)(pp_ld_s8(0x80151AD8u))) != 0) || (((s32)(pp_ld_s8(0x80140A04u))) != 0))) && ((((((s32)(pp_ld_s8(0x80151AD8u))) == 0) || (((s32)(pp_ld_s8(0x80140A04u))) == 0)) || (((s32)(pp_ld_s8(0x8013F1D9u))) != 0)))))
            {
                (prev = (f32)((-prev)));
            }
        pp_st_f32((st + 1824 /*.steer*/), prev);
    }
}

static /* func_800E6460 @ 0x800E6460: mechanically ported by port.py */
void pp_func_800E6460(u32 st, u32 in)
{
    {
        f32 q;
        if ((((s32)(pp_ld_s8(0x8013FECBu))) != 0))
            {
                pp_st_f32((st + 1836 /*.throttle*/), 0x0.0p+0f);
                pp_st_f32((st + 1832 /*.brake*/), 0x0.0p+0f);
                return;
            }
        if (((pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u)) == ((u32)(19))) || (pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u)) == ((u32)(25)))))
            {
                pp_st_f32((st + 1836 /*.throttle*/), pp_ld_f32(((0x80140620u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 8u) + (u32)(1) * 4u)));
                if ((pp_ld_f32((st + 1836 /*.throttle*/)) < 0x0.0p+0f))
                    {
                        pp_st_f32((st + 1836 /*.throttle*/), 0x0.0p+0f);
                    }
            }
        else
            if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u)) == ((u32)(21))))
                {
                    pp_st_f32((st + 1836 /*.throttle*/), (((f32)(((u32)(pp_ld_u8(((0x80156CF0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 16u) + 12 /*.throttle*/)))))) / 0x1.fe00000000000p+7f));
                }
            else
                if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u)) == ((u32)(22))))
                    {
                        pp_st_f32((st + 1836 /*.throttle*/), (((f32)(((u32)(pp_ld_u8(((0x80156CF0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 16u) + 13 /*.brake*/)))))) / 0x1.fe00000000000p+7f));
                    }
                else
                    if ((pp_ld_u32((0x8013FED0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(0) * 4u))))
                        {
                            pp_st_f32((st + 1836 /*.throttle*/), 0x1.0000000000000p+0f);
                        }
                    else
                        {
                            pp_st_f32((st + 1836 /*.throttle*/), 0x0.0p+0f);
                        }
        if ((pp_ld_u32((0x8013FED0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(5) * 4u))))
            {
                pp_st_f32((st + 1836 /*.throttle*/), 0x1.0000000000000p+0f);
            }
        if ((((s32)(pp_ld_s8(0x8013F2FCu))) != 0))
            {
                pp_st_f32((st + 1832 /*.brake*/), 0x0.0p+0f);
            }
        else
            if (((pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u)) == ((u32)(19))) || (pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u)) == ((u32)(25)))))
                {
                    pp_st_f32((st + 1832 /*.brake*/), (-pp_ld_f32(((0x80140620u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 8u) + (u32)(1) * 4u))));
                    if ((pp_ld_f32((st + 1832 /*.brake*/)) < pp_ld_f32(0x801244ACu)))
                        {
                            pp_st_f32((st + 1832 /*.brake*/), 0x0.0p+0f);
                        }
                }
            else
                if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u)) == ((u32)(21))))
                    {
                        pp_st_f32((st + 1832 /*.brake*/), (((f32)(((u32)(pp_ld_u8(((0x80156CF0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 16u) + 12 /*.throttle*/)))))) / 0x1.fe00000000000p+7f));
                    }
                else
                    if ((pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u)) == ((u32)(22))))
                        {
                            pp_st_f32((st + 1832 /*.brake*/), (((f32)(((u32)(pp_ld_u8(((0x80156CF0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 16u) + 13 /*.brake*/)))))) / 0x1.fe00000000000p+7f));
                        }
                    else
                        if ((pp_ld_u32((0x8013FED0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(1) * 4u))))
                            {
                                pp_st_f32((st + 1832 /*.brake*/), 0x1.0000000000000p+0f);
                            }
                        else
                            {
                                pp_st_f32((st + 1832 /*.brake*/), 0x0.0p+0f);
                            }
        if (((pp_ld_f32((st + 1836 /*.throttle*/)) * 0x1.e000000000000p+3f) < 0x0.0p+0f))
            {
                (q = (f32)(((pp_ld_f32((st + 1836 /*.throttle*/)) * 0x1.e000000000000p+3f) - 0x1.0000000000000p-1f)));
            }
        else
            {
                (q = (f32)(((pp_ld_f32((st + 1836 /*.throttle*/)) * 0x1.e000000000000p+3f) + 0x1.0000000000000p-1f)));
            }
        pp_st_f32((st + 1836 /*.throttle*/), (((f32)(pp_f2i_s32(q))) / ((f32)(15))));
        if (((pp_ld_f32((st + 1832 /*.brake*/)) * 0x1.e000000000000p+3f) < 0x0.0p+0f))
            {
                (q = (f32)(((pp_ld_f32((st + 1832 /*.brake*/)) * 0x1.e000000000000p+3f) - 0x1.0000000000000p-1f)));
            }
        else
            {
                (q = (f32)(((pp_ld_f32((st + 1832 /*.brake*/)) * 0x1.e000000000000p+3f) + 0x1.0000000000000p-1f)));
            }
        pp_st_f32((st + 1832 /*.brake*/), (((f32)(pp_f2i_s32(q))) / ((f32)(15))));
    }
}

/* func_800E681C @ 0x800E681C: mechanically ported by port.py */
void pp_func_800E681C(void)
{
    {
        u32 in;
        u32 st;
        s32 i;
        (in = (u32)(0x8014A118u));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); ((i++), ({ u32 _o = in; in += 76u; _o; })))
            {
                (st = (u32)((0x8014A250u + (u32)(pp_ld_u8((in + 0 /*.player*/))) * 2056u)));
                if (((pp_ld_s32(0x801170FCu) != 0) || ((pp_ld_s32(0x801174B4u) & 8))))
                    {
                        continue;
                    }
                pp_func_800E6460(st, in);
                pp_func_800E627C(st, in);
                pp_func_800E6AE8(st, in);
                if ((((pp_ld_s32(0x8014A110u) != 2) && (((s32)(pp_ld_s8(0x8013FECBu))) == 0)) && ((pp_ld_u32((0x8013FED0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(9) * 4u))))))
                    {
                        pp_st_s8((st + 1841 /*.button3C*/), ((s8)(1)));
                    }
                else
                    {
                        pp_st_s8((st + 1841 /*.button3C*/), ((s8)(0)));
                    }
                if ((((pp_ld_s32(0x8014A110u) != 6) && (((s32)(pp_ld_s8(0x8013FECBu))) == 0)) && ((pp_ld_u32((0x801403C0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(6) * 4u))))))
                    {
                        pp_st_s8((st + 1842 /*.button30*/), ((s8)(1)));
                        continue;
                    }
                else
                    {
                        pp_st_s8((st + 1842 /*.button30*/), ((s8)(0)));
                    }
            }
    }
}

PPRet pp_thunk_func_800E681C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E681C();
    return r;
}
const PPPortInfo pp_info_func_800E681C = { "func_800E681C", 0x800E681Cu, "", 'v', 32, pp_thunk_func_800E681C, 'g' };

static /* func_800E6AE8 @ 0x800E6AE8: mechanically ported by port.py */
void pp_func_800E6AE8(u32 st, u32 in)
{
    {
        s32 speed;
        if ((((s32)(pp_ld_s8((st + 1600 /*.autoGear*/)))) != 0))
            {
                return;
            }
        if (((((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((st + 1990 /*.car*/))) * 952u) + 857 /*.f359*/)))) > 0) || (((s32)(pp_ld_s8(0x8013FECBu))) != 0)))
            {
                return;
            }
        if ((pp_ld_u32((0x8013FED0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(5) * 4u))))
            {
                pp_st_s8((st + 1840 /*.gear*/), ((s8)((-1))));
                return;
            }
        if ((pp_ld_u32((0x801403C0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(4) * 4u))))
            {
                if ((((s32)(({ u32 _t1 = (st + 1840 /*.gear*/); s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o - 1); pp_st_s8(_t1, _n); _n; }))) <= 0))
                    {
                        pp_st_s8((st + 1840 /*.gear*/), ((s8)(1)));
                    }
                return;
            }
        if ((pp_ld_u32((0x801403C0u + (u32)(pp_ld_u8((in + 1 /*.pad*/))) * 4u)) & pp_ld_u32(((in + 24 /*.map*/) + (u32)(3) * 4u))))
            {
                ({ u32 _t2 = (st + 1840 /*.gear*/); pp_st_s8(_t2, (s8)((s32)pp_ld_s8(_t2) + (s32)(1))); });
                if ((((s32)(pp_ld_s8((st + 1840 /*.gear*/)))) >= 5))
                    {
                        pp_st_s8((st + 1840 /*.gear*/), ((s8)(4)));
                    }
                if ((((s32)(pp_ld_s8((st + 1840 /*.gear*/)))) != 0))
                    {
                        return;
                    }
            }
        else
            if ((((s32)(pp_ld_s8((st + 1840 /*.gear*/)))) >= 0))
                {
                    return;
                }
        (speed = (s32)((((s32)(pp_ld_s16(((0x80152818u + (u32)(pp_ld_s16((st + 1990 /*.car*/))) * 952u) + 248 /*.speed*/)))) >> 2)));
        if ((speed >= 111))
            {
                pp_st_s8((st + 1840 /*.gear*/), ((s8)(4)));
            }
        else
            if ((speed >= 81))
                {
                    pp_st_s8((st + 1840 /*.gear*/), ((s8)(3)));
                }
            else
                if ((speed >= 51))
                    {
                        pp_st_s8((st + 1840 /*.gear*/), ((s8)(2)));
                    }
                else
                    {
                        pp_st_s8((st + 1840 /*.gear*/), ((s8)(1)));
                    }
    }
}
