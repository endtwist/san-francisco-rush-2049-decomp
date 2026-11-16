/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80098710
 *   ROM addr : 0x80098710   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/dot_record_score/group.c (byte-matched; lock src/blob/groups/dot_record_score/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80098710.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_func_800986DC(f32 arg0, f32 arg1);
s32 pp_func_80098710(u32 record);

static /* func_800986DC @ 0x800986DC: mechanically ported by port.py */
f32 pp_func_800986DC(f32 arg0, f32 arg1)
{
    {
        f32 var_f2;
        (var_f2 = (f32)(pp_ld_f32(0x80152748u)));
        if ((pp_ld_f32(0x80152748u) < arg0))
            {
                (var_f2 = (f32)((pp_ld_f32(0x80152748u) + 0x1.c200000000000p+13f)));
            }
        return (((var_f2 - arg0)) / arg1);
    }
}

/* func_80098710 @ 0x80098710: mechanically ported by port.py */
s32 pp_func_80098710(u32 record)
{
    {
        s32 result;
        (result = (s32)(((s32)(pp_ld_u8((record + 27 /*Record.value*/))))));
        (result = (s32)(pp_f2i_s32((((f32)(result)) + (((0x1.0000000000000p+0f - pp_ld_f32((record + 36 /*Record.scale*/)))) * 0x1.4000000000000p+6f)))));
        if (pp_ld_s8((record + 25 /*Record.flag*/)))
            {
                (result = (s32)((s32)result + (s32)(8)));
            }
        else
            if (((((s32)(pp_ld_u8((record + 27 /*Record.value*/)))) && (pp_ld_f32((record + 32 /*Record.start*/)) >= 0x0.0p+0f)) && (pp_ld_s32((record + 16 /*Record.kind*/)) == 2)))
                {
                    (result = (s32)((f32)result + (f32)(pp_func_800986DC(pp_ld_f32((record + 32 /*Record.start*/)), 0x1.0000000000000p-2f))));
                }
        return result;
    }
}

PPRet pp_thunk_func_80098710(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80098710((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80098710 = { "func_80098710", 0x80098710u, "i", 'i', 32, pp_thunk_func_80098710, 'g' };
