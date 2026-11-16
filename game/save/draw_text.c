/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : draw_text
 *   ROM addr : 0x800C734C   size: 556 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/draw_text.c (byte-matched; lock src/blob/draw_text.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/draw_text.c (see docs/058). */
#include "pp_rt.h"

void pp_draw_text(u32 entry);

/* draw_text @ 0x800C734C: mechanically ported by port.py */
void pp_draw_text(u32 entry)
{
    {
        u32 data;
        s32 i;
        s32 j;
        s32 k;
        s32 m;
        s32 l;
        u32 src;
        u32 times;
        u32 owners;
        if ((pp_ld_u32((pp_ld_u32((entry + 0 /*Entry.owner*/)) + 44 /*Owner.slot*/)) == ((u32)(0))))
            {
                return;
            }
        (data = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((entry + 0 /*Entry.owner*/)) + 44 /*Owner.slot*/)) + 0 /*SaveSlot.data*/))));
        for ((i = (s32)(0)); (i < 12); (i++))
            {
                for ((j = (s32)(0)); (j < 3); (j++))
                    {
                        (src = (u32)(((((data + 140 /*SaveData.tracks*/) + (u32)(i) * 96u) + 4 /*TrackTimes.times*/) + (u32)(j) * 20u)));
                        (l = (s32)(0));
                        (times = (u32)((((0x80150F88u + (u32)(i) * 96u) + 4 /*TrackTimes.times*/) + (u32)(j) * 20u)));
                        (owners = (u32)(((0x80151690u + (u32)(i) * 60u) + (u32)(j) * 20u)));
                        for ((k = (s32)(0)); (k < 5); (k++))
                            {
                                if ((0x0.0p+0f < pp_ld_f32((src + (u32)(l) * 4u))))
                                    {
                                        if (((0x0.0p+0f == pp_ld_f32((times + (u32)(k) * 4u))) || (pp_ld_f32((src + (u32)(l) * 4u)) < pp_ld_f32((times + (u32)(k) * 4u)))))
                                            {
                                                for ((m = (s32)(4)); (m > k); (m--))
                                                    {
                                                        pp_st_f32((times + (u32)(m) * 4u), pp_ld_f32((times + (u32)((m - 1)) * 4u)));
                                                        pp_st_u32((owners + (u32)(m) * 4u), pp_ld_u32((owners + (u32)((m - 1)) * 4u)));
                                                    }
                                                pp_st_f32((times + (u32)(k) * 4u), pp_ld_f32((src + (u32)(l) * 4u)));
                                                pp_st_u32((owners + (u32)(m) * 4u), entry);
                                                (l++);
                                            }
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_draw_text(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_draw_text((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_draw_text = { "draw_text", 0x800C734Cu, "i", 'v', 32, pp_thunk_draw_text, 'g' };
