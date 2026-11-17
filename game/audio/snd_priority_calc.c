/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : snd_priority_calc
 *   ROM addr : 0x80098710   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/dot_record_score/group.c (byte-matched; lock src/blob/groups/dot_record_score/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/snd_priority_calc.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_clock_elapsed_scaled(f32 arg0, f32 arg1);
s32 pp_snd_priority_calc(u32 record);

static /* clock_elapsed_scaled @ 0x800986DC: mechanically ported by port.py */
f32 pp_clock_elapsed_scaled(f32 arg0, f32 arg1)
{
    {
        f32 var_f2;
        var_f2 = pp_ld_f32(0x80152748u);
        if (pp_ld_f32(0x80152748u) < arg0)
            {
                var_f2 = pp_ld_f32(0x80152748u) + 1.44e4f;
            }
        return (var_f2 - arg0) / arg1;
    }
}

/* snd_priority_calc @ 0x80098710: mechanically ported by port.py */
s32 pp_snd_priority_calc(u32 record)
{
    {
        s32 result;
        result = pp_ld_u8(record + 27 /*Record.value*/);
        result = pp_f2i_s32((f32)result + (1.0f - pp_ld_f32(record + 36 /*Record.scale*/)) * 8.0e1f);
        if (pp_ld_s8(record + 25 /*Record.flag*/))
            {
                result = result + 8;
            }
        else
            if (pp_ld_u8(record + 27 /*Record.value*/) && pp_ld_f32(record + 32 /*Record.start*/) >= 0.0f && pp_ld_s32(record + 16 /*Record.kind*/) == 2)
                {
                    result = (s32)((f32)result + pp_clock_elapsed_scaled(pp_ld_f32(record + 32 /*Record.start*/), 0.25f));
                }
        return result;
    }
}

PPRet pp_thunk_snd_priority_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_priority_calc(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_priority_calc = { "snd_priority_calc", 0x80098710u, "i", 'i', 32, pp_thunk_snd_priority_calc, 'g' };
