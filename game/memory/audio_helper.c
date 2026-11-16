/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_helper
 *   ROM addr : 0x80097384   size: 228 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_heap/group.c (byte-matched; lock src/blob/groups/audio_heap/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_helper.c (see docs/058). */
#include "pp_rt.h"

u32 pp_audio_helper(u32 heap, u32 size, u32 owner, s32 tag);

/* audio_helper @ 0x80097384: mechanically ported by port.py */
u32 pp_audio_helper(u32 heap, u32 size, u32 owner, s32 tag)
{
    {
        u32 b;
        u32 n;
        u32 total = (u32)(((u32)(0)));
        u32 largest = (u32)(((u32)(0)));
        u32 bs;
        (size = (u32)((((size + ((u32)(31)))) & ((u32)((~31))))));
        for ((b = (u32)(pp_ld_u32((heap + 8 /*Heap.first*/)))); (b != ((u32)(0))); (b = (u32)(pp_ld_u32((b + 4 /*Block.next*/)))))
            {
                if ((((s32)(pp_ld_s8((b + 20 /*Block.used*/)))) == 0))
                    {
                        (bs = (u32)(pp_ld_u32((b + 12 /*Block.size*/))));
                        (total = (u32)((u32)total + (u32)(bs)));
                        if ((largest < bs))
                            {
                                (largest = (u32)(bs));
                            }
                        if ((bs >= size))
                            {
                                break;
                            }
                    }
            }
        (bs = (u32)(pp_ld_u32((b + 12 /*Block.size*/))));
        if (((bs - size) >= ((u32)(64))))
            {
                (n = (u32)(((u32)((((u32)(((u32)(((u32)(b))) + (u32)(size) * 1u)) + (u32)(32) * 1u))))));
                pp_st_u32((n + 4 /*Block.next*/), pp_ld_u32((b + 4 /*Block.next*/)));
                if ((pp_ld_u32((n + 4 /*Block.next*/)) != ((u32)(0))))
                    {
                        pp_st_u32((pp_ld_u32((n + 4 /*Block.next*/)) + 8 /*Block.prev*/), n);
                    }
                else
                    {
                        pp_st_u32((heap + 12 /*Heap.last*/), n);
                    }
                pp_st_u32((n + 8 /*Block.prev*/), b);
                pp_st_u32((n + 12 /*Block.size*/), ((pp_ld_u32((b + 12 /*Block.size*/)) - size) - ((u32)(32))));
                pp_st_u32((n + 16 /*Block.owner*/), ((u32)(0)));
                pp_st_s8((n + 20 /*Block.used*/), ((s8)(0)));
                pp_st_u8((n + 21 /*Block.tag*/), ((u8)(0)));
                pp_st_u8(((n + 22 /*Block.pad16*/) + (u32)(0) * 1u), ((u8)(0)));
                pp_st_u32((n + 0 /*Block.magic*/), 4275878552u);
                pp_st_u32((b + 4 /*Block.next*/), n);
                pp_st_u32((b + 12 /*Block.size*/), size);
            }
        pp_st_s8((b + 20 /*Block.used*/), ((s8)(1)));
        pp_st_u32((b + 16 /*Block.owner*/), owner);
        pp_st_u8((b + 21 /*Block.tag*/), ((u8)(tag)));
        return ((u32)(((u32)(((u32)(b))) + (u32)(32) * 1u)));
    }
}

PPRet pp_thunk_audio_helper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_audio_helper((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_audio_helper = { "audio_helper", 0x80097384u, "iiii", 'i', 32, pp_thunk_audio_helper, 'g' };
