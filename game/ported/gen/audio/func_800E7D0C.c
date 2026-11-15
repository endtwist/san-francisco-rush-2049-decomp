/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E7D0C
 *   ROM addr : 0x800E7D0C   size: 196 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_heap/group.c (byte-matched; lock src/blob/groups/audio_heap/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E7D0C.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_audio_helper(u32 heap, u32 size, u32 owner, s32 tag);
static void pp_func_800E7B44(u32 heap, u16 count, u16 a);
static void pp_func_800E7D04(void);
void pp_func_800E7D0C(u16 count, u16 a);

/* NOTE: static local D_80116488 mapped to its address */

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

static /* func_800E7B44 @ 0x800E7B44: mechanically ported by port.py */
void pp_func_800E7B44(u32 heap, u16 count, u16 a)
{
    {
        if ((((s32)(a)) == 0))
            {
            }
        pp_st_u32((heap + 0 /*Heap.magic*/), 4275878552u);
        pp_st_u32((heap + 4 /*Heap.next*/), ((u32)(0)));
        pp_st_u32((heap + 8 /*Heap.first*/), ((u32)(((((((u32)(heap)) + ((u32)(67)))) & ((u32)((~31))))))));
        pp_st_u32((pp_ld_u32((heap + 8 /*Heap.first*/)) + 0 /*Block.magic*/), 4275878552u);
        pp_st_u32((pp_ld_u32((heap + 8 /*Heap.first*/)) + 4 /*Block.next*/), ((u32)(0)));
        pp_st_u32((pp_ld_u32((heap + 8 /*Heap.first*/)) + 8 /*Block.prev*/), ((u32)(0)));
        pp_st_u32((pp_ld_u32((heap + 8 /*Heap.first*/)) + 12 /*Block.size*/), ((pp_ld_u32((heap + 16 /*Heap.end*/)) - ((u32)(pp_ld_u32((heap + 8 /*Heap.first*/))))) - ((u32)(32))));
        pp_st_u32((pp_ld_u32((heap + 8 /*Heap.first*/)) + 16 /*Block.owner*/), ((u32)(0)));
        pp_st_s8((pp_ld_u32((heap + 8 /*Heap.first*/)) + 20 /*Block.used*/), ((s8)(0)));
        pp_st_u8((pp_ld_u32((heap + 8 /*Heap.first*/)) + 21 /*Block.tag*/), ((u8)(0)));
        pp_st_u8(((pp_ld_u32((heap + 8 /*Heap.first*/)) + 22 /*Block.pad16*/) + (u32)(0) * 1u), ((u8)(0)));
        pp_st_u32((heap + 12 /*Heap.last*/), pp_ld_u32((heap + 8 /*Heap.first*/)));
        pp_st_u32(((heap + 24 /*Heap.tbl*/) + 0 /*HandleTable.count*/), ((u32)(count)));
        pp_st_u16((heap + 20 /*Heap.maxHandles*/), a);
        pp_st_u32(((heap + 24 /*Heap.tbl*/) + 8 /*HandleTable.next*/), ((u32)(0)));
        if ((((s32)(count)) > 0))
            {
                pp_st_u32(((heap + 24 /*Heap.tbl*/) + 4 /*HandleTable.slots*/), ((u32)(pp_audio_helper(heap, ((u32)((((s32)(count)) * 4))), ((u32)(0)), 1))));
                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)(pp_ld_u32(((heap + 24 /*Heap.tbl*/) + 4 /*HandleTable.slots*/)))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)((((s32)(count)) * 4))))));
            }
        else
            {
                pp_st_u32(((heap + 24 /*Heap.tbl*/) + 4 /*HandleTable.slots*/), ((u32)(0)));
            }
    }
}

static /* func_800E7D04 @ 0x800E7D04: mechanically ported by port.py */
void pp_func_800E7D04(void)
{
    {
        u32 h;
        (h = (u32)(((u32)(((((((u32)(0x8017A640u)) + ((u32)(31)))) & ((u32)((~31)))))))));
        pp_st_u32(0x801527C8u, h);
        pp_st_u32((h + 16 /*Heap.end*/), (pp_ld_u32(0x80000318u) | 2147483648u));
        if ((pp_ld_u32((h + 16 /*Heap.end*/)) >= 2151677953u))
            {
                pp_st_s8(0x80156994u, ((s8)(1)));
            }
    }
}

/* func_800E7D0C @ 0x800E7D0C: mechanically ported by port.py */
void pp_func_800E7D0C(u16 count, u16 a)
{
    {
        if ((((s32)(pp_ld_s8(0x80116488u))) == 0))
            {
                pp_st_s8(0x80116488u, ((s8)(1)));
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(0x801527A0u)), pp_ai((u32)(1)));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(0)), pp_ai((u32)(0))));
            }
        pp_func_800E7D04();
        pp_func_800E7B44(pp_ld_u32(0x801527C8u), count, a);
    }
}

PPRet pp_thunk_func_800E7D0C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E7D0C((u16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E7D0C = { "func_800E7D0C", 0x800E7D0Cu, "ii", 'v', 32, pp_thunk_func_800E7D0C, 'g' };
