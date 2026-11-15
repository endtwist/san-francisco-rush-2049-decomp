/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_play_menu
 *   ROM addr : 0x800CC3C0   size: 332 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_play_menu.c (byte-matched; lock src/blob/sound_play_menu.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_play_menu.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_heap_or_default(u32 heap);
u32 pp_sound_play_menu(u32 heap, u32 size);

static /* heap_or_default @ 0x00000000: mechanically ported by port.py */
u32 pp_heap_or_default(u32 heap)
{
    {
        if ((heap != ((u32)(0))))
            {
                return heap;
            }
        return pp_ld_u32(0x801527C8u);
    }
}

/* sound_play_menu @ 0x800CC3C0: mechanically ported by port.py */
u32 pp_sound_play_menu(u32 heap, u32 size)
{
    {
        u32 n;
        u32 b;
        u32 total;
        u32 largest;
        u32 bs;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (total = (u32)(((u32)(0))));
        (largest = (u32)(((u32)(0))));
        (heap = (u32)(pp_heap_or_default(heap)));
        (size = (u32)((((size + ((u32)(31)))) & ((u32)((~31))))));
        for ((b = (u32)(pp_ld_u32((heap + 12 /*Heap.last*/)))); (b != ((u32)(0))); (b = (u32)(pp_ld_u32((b + 8 /*Block.prev*/)))))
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
                (n = (u32)(((u32)((((u32)(((u32)(((u32)(b))) + (u32)(bs) * 1u)) - (u32)(size) * 1u))))));
                (bs = (u32)(pp_ld_u32((b + 12 /*Block.size*/))));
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
                pp_st_u32((n + 12 /*Block.size*/), size);
                pp_st_u32((n + 16 /*Block.owner*/), ((u32)(0)));
                pp_st_s8((n + 20 /*Block.used*/), ((s8)(1)));
                pp_st_u8((n + 21 /*Block.tag*/), ((u8)(0)));
                pp_st_u8(((n + 22 /*Block.pad16*/) + (u32)(0) * 1u), ((u8)(0)));
                pp_st_u32((n + 0 /*Block.magic*/), 4275878552u);
                pp_st_u32((b + 4 /*Block.next*/), n);
                pp_st_u32((b + 12 /*Block.size*/), ((pp_ld_u32((b + 12 /*Block.size*/)) - size) - ((u32)(32))));
                (b = (u32)(n));
            }
        else
            {
                pp_st_u32((b + 16 /*Block.owner*/), ((u32)(0)));
                pp_st_s8((b + 20 /*Block.used*/), ((s8)(1)));
                pp_st_u8((b + 21 /*Block.tag*/), ((u8)(0)));
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return ((u32)(((u32)(((u32)(b))) + (u32)(32) * 1u)));
    }
}

PPRet pp_thunk_sound_play_menu(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sound_play_menu((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sound_play_menu = { "sound_play_menu", 0x800CC3C0u, "ii", 'i', 32, pp_thunk_sound_play_menu, 'g' };
