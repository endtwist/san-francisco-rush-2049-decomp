/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : track_preview_handler
 *   ROM addr : 0x800D08E4   size: 260 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/track_preview_handler.c (byte-matched; lock src/blob/track_preview_handler.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/track_preview_handler.c (see docs/058). */
#include "pp_rt.h"

void pp_track_preview_handler(u32 m, u32 tdes, f32 otw);

/* track_preview_handler @ 0x800D08E4: mechanically ported by port.py */
void pp_track_preview_handler(u32 m, u32 tdes, f32 otw)
{
    {
        pp_st_f32((tdes + 24 /*Tire.Zforce*/), ((((pp_ld_f32((m + 1468 /*Model.load*/)) * otw) / pp_ld_f32((m + 1480 /*Model.wheelbase*/)))) * 0x1.0000000000000p-1f));
        pp_st_f32((tdes + 28 /*Tire.Afmax*/), (((((f32)(3)) * pp_ld_f32((tdes + 16 /*Tire.Cfmax*/))) * pp_ld_f32((tdes + 24 /*Tire.Zforce*/))) / pp_ld_f32((tdes + 12 /*Tire.Cstiff*/))));
        pp_st_f32((tdes + 32 /*Tire.k1*/), (pp_ld_f32((tdes + 12 /*Tire.Cstiff*/)) / pp_ld_f32((tdes + 24 /*Tire.Zforce*/))));
        pp_st_f32((tdes + 36 /*Tire.k2*/), ((pp_ld_f32((tdes + 32 /*Tire.k1*/)) * pp_ld_f32((tdes + 32 /*Tire.k1*/))) / ((((f32)(3)) * pp_ld_f32((tdes + 16 /*Tire.Cfmax*/))))));
        pp_st_f32((tdes + 40 /*Tire.k3*/), (((pp_ld_f32((tdes + 32 /*Tire.k1*/)) * pp_ld_f32((tdes + 32 /*Tire.k1*/))) * pp_ld_f32((tdes + 32 /*Tire.k1*/))) / (((((f32)(27)) * pp_ld_f32((tdes + 16 /*Tire.Cfmax*/))) * pp_ld_f32((tdes + 16 /*Tire.Cfmax*/))))));
        pp_st_f32((tdes + 44 /*Tire.l2*/), (pp_ld_f32((tdes + 36 /*Tire.k2*/)) + pp_ld_f32((tdes + 36 /*Tire.k2*/))));
        pp_st_f32((tdes + 48 /*Tire.l3*/), (pp_ld_f32((tdes + 40 /*Tire.k3*/)) * ((f32)(3))));
        pp_st_f32((tdes + 52 /*Tire.m1*/), (0x1.0a3d700000000p+2f / pp_ld_f32((tdes + 16 /*Tire.Cfmax*/))));
        pp_st_f32((tdes + 56 /*Tire.m2*/), ((pp_ld_f32((tdes + 52 /*Tire.m1*/)) * pp_ld_f32((tdes + 52 /*Tire.m1*/))) * ((f32)(((0x1.0000000000000p+0 / 0x1.b333333333333p+1))))));
        pp_st_f32((tdes + 60 /*Tire.m3*/), (((pp_ld_f32((tdes + 52 /*Tire.m1*/)) * pp_ld_f32((tdes + 52 /*Tire.m1*/))) * pp_ld_f32((tdes + 52 /*Tire.m1*/))) * ((f32)(((0x1.0000000000000p+0 / 0x1.7266666666666p+5))))));
        pp_st_f32((tdes + 64 /*Tire.m4*/), ((f32)(((0x1.0000000000000p+0 / 0x1.cd5f99c38b04bp-15)))));
        pp_st_f32((tdes + 68 /*Tire.patchy*/), ((f32)(0)));
    }
}

PPRet pp_thunk_track_preview_handler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_preview_handler((u32)a[0].v.i, (u32)a[1].v.i, (f32)a[2].v.f);
    return r;
}
const PPPortInfo pp_info_track_preview_handler = { "track_preview_handler", 0x800D08E4u, "iif", 'v', 32, pp_thunk_track_preview_handler, 'g' };
