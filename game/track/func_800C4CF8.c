/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C4CF8
 *   ROM addr : 0x800C4CF8   size: 624 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C4CF8.c (byte-matched; lock src/blob/func_800C4CF8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C4CF8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C4CF8(u32 state, s16 selector, s16 point);

/* func_800C4CF8 @ 0x800C4CF8: mechanically ported by port.py */
void pp_func_800C4CF8(u32 state, s16 selector, s16 point)
{
    {
        f32 x;
        f32 y;
        f32 z;
        f32 best;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 distance;
        u32 position;
        u32 scan;
        u32 region;
        s32 stop;
        s16 nextPoint;
        s32 i;
        (best = (f32)(pp_ld_f32(0x80123F88u)));
        if ((((s32)(selector)) >= 0))
            {
                (position = (u32)((pp_ld_u32(((pp_ld_u32(0x801407FCu) + (u32)(selector) * 16u) + 12 /*PositionEntry.points*/)) + (u32)(point) * 6u)));
                (x = (f32)(((f32)(pp_ld_s16((position + 0 /*Position.x*/))))));
                (y = (f32)(((f32)(pp_ld_s16((position + 2 /*Position.y*/))))));
                (z = (f32)(((f32)(pp_ld_s16((position + 4 /*Position.z*/))))));
            }
        else
            {
                (x = (f32)(((f32)(pp_ld_s16(((pp_ld_u32(0x801407F4u) + (u32)(point) * 6u) + 0 /*Position.x*/))))));
                (y = (f32)(((f32)(pp_ld_s16(((pp_ld_u32(0x801407F4u) + (u32)(point) * 6u) + 2 /*Position.y*/))))));
                (z = (f32)(((f32)(pp_ld_s16(((pp_ld_u32(0x801407F4u) + (u32)(point) * 6u) + 4 /*Position.z*/))))));
            }
        (region = (u32)(((0x80152818u + (u32)(pp_ld_s16((state + 1990 /*State.player*/))) * 952u) + 788 /*Player.region*/)));
        if ((((s32)(pp_ld_s16((state + 2020 /*State.previous*/)))) < ((s32)(pp_ld_s16((state + 2018 /*State.next*/))))))
            (stop = (s32)(((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(pp_ld_s16((region + 40 /*Region.path*/))) * 8u) + 0 /*CountEntry.count*/))))));
        else
            (stop = (s32)(((s32)(pp_ld_s16((((0x80151D18u + (u32)(pp_ld_s16((state + 2020 /*State.previous*/))) * 80u) + 0 /*Waypoint.index*/) + (u32)(pp_ld_s16((region + 40 /*Region.path*/))) * 2u))))));
        (i = (s32)(((s32)(pp_ld_s16((((0x80151D18u + (u32)(pp_ld_s16((state + 2018 /*State.next*/))) * 80u) + 0 /*Waypoint.index*/) + (u32)(pp_ld_s16((region + 40 /*Region.path*/))) * 2u))))));
        (point = (s16)(((s16)(0))));
        if ((i < stop))
            {
                (scan = (u32)((pp_ld_u32(((0x8012E5ECu + (u32)(pp_ld_s16((region + 40 /*Region.path*/))) * 8u) + 0 /*PointEntry.points*/)) + (u32)(i) * 8u)));
                do
                    {
                        (dx = (f32)((((f32)(pp_ld_s16((scan + 0 /*SearchPoint.x*/)))) - x)));
                        (dy = (f32)((((f32)(pp_ld_s16((scan + 2 /*SearchPoint.y*/)))) - y)));
                        (dz = (f32)((((f32)(pp_ld_s16((scan + 4 /*SearchPoint.z*/)))) - z)));
                        (distance = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                        if ((distance < best))
                            {
                                (best = (f32)(distance));
                                (point = (s16)(((s16)(i))));
                            }
                        (i++);
                        ({ u32 _o = scan; scan += 8u; _o; });
                    }
                while ((i < stop));
            }
        (i = (s32)(0));
        while ((i < ((s32)(pp_ld_s16((state + 1990 /*State.player*/))))))
            {
                (nextPoint = (s16)(((s16)pp_call_i(0x800B9338u, "ii", "func_800B9338", 2, pp_ai((u32)(point)), pp_ai((u32)(pp_ld_s16((region + 40 /*Region.path*/))))))));
                (i++);
                (point = (s16)(nextPoint));
            }
        pp_call_v(0x800C4C9Cu, "ii", "func_800C4C9C", 2, pp_ai((u32)(state)), pp_ai((u32)(point)));
    }
}

PPRet pp_thunk_func_800C4CF8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C4CF8((u32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C4CF8 = { "func_800C4CF8", 0x800C4CF8u, "iii", 'v', 32, pp_thunk_func_800C4CF8, 'g' };
