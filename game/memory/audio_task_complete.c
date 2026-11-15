/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_task_complete
 *   ROM addr : 0x800974EC   size: 416 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_heap/group.c (byte-matched; lock src/blob/groups/audio_heap/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_task_complete.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80097468(u32 heap);
static u32 pp_audio_helper(u32 heap, u32 size, u32 owner, s32 tag);
u32 pp_audio_task_complete(u32 heap, u32 size);

static /* func_80097468 @ 0x80097468: mechanically ported by port.py */
u32 pp_func_80097468(u32 heap)
{
    {
        if ((heap != ((u32)(0))))
            {
                return heap;
            }
        return pp_ld_u32(0x801527C8u);
    }
}

static /* audio_helper @ 0x80097384: mechanically ported by port.py */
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

/* audio_task_complete @ 0x800974EC: mechanically ported by port.py */
u32 pp_audio_task_complete(u32 heap, u32 size)
{
    {
        u32 h;
        u32 slot;
        u32 t;
        u32 i;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(0)), pp_ai((u32)(1))));
        (h = (u32)(pp_func_80097468(heap)));
        (t = (u32)((h + 24 /*Heap.tbl*/)));
        if ((pp_ld_u32((t + 4 /*HandleTable.slots*/)) == ((u32)(0))))
            {
                pp_st_u32((t + 0 /*HandleTable.count*/), ((u32)(pp_ld_u16((h + 20 /*Heap.maxHandles*/)))));
                pp_st_u32((t + 4 /*HandleTable.slots*/), ((u32)(pp_audio_helper(h, ((u32)((((s32)(pp_ld_u16((h + 20 /*Heap.maxHandles*/)))) * 4))), ((u32)(0)), 1))));
                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(pp_ld_u32((t + 4 /*HandleTable.slots*/)))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)((((s32)(pp_ld_u16((h + 20 /*Heap.maxHandles*/)))) * 4))))));
                pp_st_u32((t + 8 /*HandleTable.next*/), ((u32)(0)));
            }
        (i = (u32)(((u32)(0))));
        for (; ; )
            {
                (slot = (u32)(pp_ld_u32((t + 4 /*HandleTable.slots*/))));
                for (; (i < pp_ld_u32((t + 0 /*HandleTable.count*/))); ((i++), ({ u32 _o = slot; slot += 4u; _o; })))
                    {
                        if ((pp_ld_u32(slot) == ((u32)(0))))
                            {
                                break;
                            }
                    }
                if ((i < pp_ld_u32((t + 0 /*HandleTable.count*/))))
                    {
                        break;
                    }
                (i = (u32)(((u32)(0))));
                if ((pp_ld_u32((t + 8 /*HandleTable.next*/)) == ((u32)(0))))
                    {
                        pp_st_u32((t + 8 /*HandleTable.next*/), ((u32)(pp_audio_helper(h, ((u32)(12)), ((u32)(0)), 1))));
                        pp_st_u32((pp_ld_u32((t + 8 /*HandleTable.next*/)) + 0 /*HandleTable.count*/), ((u32)(pp_ld_u16((h + 20 /*Heap.maxHandles*/)))));
                        pp_st_u32((pp_ld_u32((t + 8 /*HandleTable.next*/)) + 4 /*HandleTable.slots*/), ((u32)(pp_audio_helper(h, ((u32)((((s32)(pp_ld_u16((h + 20 /*Heap.maxHandles*/)))) * 4))), ((u32)(0)), 1))));
                        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(pp_ld_u32((pp_ld_u32((t + 8 /*HandleTable.next*/)) + 4 /*HandleTable.slots*/)))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)((((s32)(pp_ld_u16((h + 20 /*Heap.maxHandles*/)))) * 4))))));
                        pp_st_u32((pp_ld_u32((t + 8 /*HandleTable.next*/)) + 8 /*HandleTable.next*/), ((u32)(0)));
                    }
                (t = (u32)(pp_ld_u32((t + 8 /*HandleTable.next*/))));
            }
        pp_st_u32(slot, ((u32)(pp_audio_helper(h, size, ((u32)(slot)), 0))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
        return ((u32)(slot));
    }
}

PPRet pp_thunk_audio_task_complete(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_audio_task_complete((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_audio_task_complete = { "audio_task_complete", 0x800974ECu, "ii", 'i', 32, pp_thunk_audio_task_complete, 'g' };
