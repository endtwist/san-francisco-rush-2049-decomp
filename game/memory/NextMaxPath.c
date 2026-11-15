/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : NextMaxPath
 *   ROM addr : 0x800A0FDC   size: 520 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/alloc_at.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/NextMaxPath.c (see docs/058). */
#include "pp_rt.h"

u32 pp_NextMaxPath(u32 addr, u32 size);

/* NextMaxPath @ 0x800A0FDC: mechanically ported by port.py */
u32 pp_NextMaxPath(u32 addr, u32 size)
{
    {
        u32 heap;
        u32 b;
        u32 n;
        u32 before;
        u32 prev;
        s32 unused1;
        s32 unused2;
        s32 unused3;
        s32 unused4;
        s32 unused5;
        u32 result;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (heap = (u32)(pp_call_i(0x80095F8Cu, "i", "func_80095F8C", 1, pp_ai((u32)(addr)))));
        (size = (u32)((((size + ((u32)(31)))) & ((u32)((~31))))));
        for ((b = (u32)(pp_ld_u32((heap + 8 /*Heap.first*/)))); (b != ((u32)(0))); (b = (u32)(pp_ld_u32((b + 4 /*Block.next*/)))))
            {
                if (((addr >= ((u32)(b))) && (((addr < ((u32)(pp_ld_u32((b + 4 /*Block.next*/))))) || (pp_ld_u32((b + 4 /*Block.next*/)) == ((u32)(0)))))))
                    {
                        if ((((((u32)(b)) + pp_ld_u32((b + 12 /*Block.size*/))) + ((u32)(32))) < (addr + size)))
                            {
                            }
                        break;
                    }
            }
        (result = (u32)(((u32)(((u32)(((u32)(b))) + (u32)(32) * 1u)))));
        if ((addr != ((u32)(result))))
            {
                (n = (u32)(((u32)(((addr - ((u32)(32))))))));
                pp_st_u32((n + 4 /*Block.next*/), pp_ld_u32((b + 4 /*Block.next*/)));
                if ((pp_ld_u32((n + 4 /*Block.next*/)) != ((u32)(0))))
                    {
                        pp_st_u32((pp_ld_u32((n + 4 /*Block.next*/)) + 8 /*Block.prev*/), n);
                    }
                else
                    {
                        pp_st_u32((heap + 12 /*Heap.last*/), n);
                    }
                pp_st_u32((n + 16 /*Block.owner*/), ((u32)(0)));
                pp_st_s8((n + 20 /*Block.used*/), ((s8)(1)));
                pp_st_u8((n + 21 /*Block.tag*/), ((u8)(0)));
                pp_st_u8(((n + 22 /*Block.pad16*/) + (u32)(0) * 1u), ((u8)(0)));
                pp_st_u32((n + 0 /*Block.magic*/), 4275878552u);
                (before = (u32)(((addr - ((u32)(b))) - ((u32)(32)))));
                pp_st_u32((n + 12 /*Block.size*/), (pp_ld_u32((b + 12 /*Block.size*/)) - before));
                if ((before >= ((u32)(64))))
                    {
                        pp_st_u32((n + 8 /*Block.prev*/), b);
                        pp_st_u32((b + 4 /*Block.next*/), n);
                        pp_st_u32((b + 12 /*Block.size*/), ((pp_ld_u32((b + 12 /*Block.size*/)) - pp_ld_u32((n + 12 /*Block.size*/))) - ((u32)(32))));
                    }
                else
                    {
                        (prev = (u32)(pp_ld_u32((b + 8 /*Block.prev*/))));
                        pp_st_u32((n + 8 /*Block.prev*/), prev);
                        pp_st_u32((pp_ld_u32((b + 8 /*Block.prev*/)) + 4 /*Block.next*/), n);
                        (prev = (u32)(pp_ld_u32((b + 8 /*Block.prev*/))));
                        pp_st_u32((prev + 12 /*Block.size*/), (((pp_ld_u32((prev + 12 /*Block.size*/)) + addr) - ((u32)(b))) - ((u32)(32))));
                    }
                (b = (u32)(n));
                (result = (u32)(((u32)(((u32)(((u32)(b))) + (u32)(32) * 1u)))));
            }
        if (((pp_ld_u32((b + 12 /*Block.size*/)) - size) >= ((u32)(64))))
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
        pp_st_u32((b + 16 /*Block.owner*/), ((u32)(0)));
        pp_st_s8((b + 20 /*Block.used*/), ((s8)(1)));
        pp_st_u8((b + 21 /*Block.tag*/), ((u8)(0)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return result;
    }
}

PPRet pp_thunk_NextMaxPath(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_NextMaxPath((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_NextMaxPath = { "NextMaxPath", 0x800A0FDCu, "ii", 'i', 32, pp_thunk_NextMaxPath, 'g' };
