/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CB9D0
 *   ROM addr : 0x800CB9D0   size: 516 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/func_800CB9D0.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CB9D0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800CB9D0(u32 addr);

/* func_800CB9D0 @ 0x800CB9D0: mechanically ported by port.py */
void pp_func_800CB9D0(u32 addr)
{
    PP_FRAME(_fp, 32);
    {
        u32 heap;
        u32 old;
        u32 after;
        u32 n;
        u32 b;
        u32 next;
        u32 used;
        s32 adjacent;
        u32 size;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (heap = (u32)(pp_call_i(0x80095F8Cu, "i", "func_80095F8C", 1, pp_ai((u32)(addr)))));
        (old = (u32)(pp_call_i(0x80095EF4u, "iii", "func_80095EF4", 3, pp_ai((u32)(heap)), pp_ai((u32)(addr)), pp_ai((u32)(0)))));
        (after = (u32)(pp_ld_u32((old + 4 /*Block.next*/))));
        (adjacent = (s32)(0));
        for ((b = (u32)(pp_ld_u32((heap + 8 /*Heap.first*/)))); (b != ((u32)(0))); (b = (u32)(next)))
            {
                if ((b == old))
                    {
                        (b = (u32)(((u32)(0))));
                        break;
                    }
                if ((((s32)(pp_ld_s8((b + 20 /*Block.used*/)))) != 0))
                    {
                        (next = (u32)(pp_ld_u32((b + 4 /*Block.next*/))));
                    }
                else
                    {
                        if ((pp_ld_u32((b + 12 /*Block.size*/)) >= pp_ld_u32((old + 12 /*Block.size*/))))
                            {
                                break;
                            }
                        (next = (u32)(pp_ld_u32((b + 4 /*Block.next*/))));
                        if ((old == next))
                            {
                                (adjacent = (s32)(1));
                                break;
                            }
                    }
            }
        if ((b == ((u32)(0))))
            {
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                return;
            }
        pp_st_u32((b + 16 /*Block.owner*/), pp_ld_u32((old + 16 /*Block.owner*/)));
        pp_st_u32(pp_ld_u32((b + 16 /*Block.owner*/)), ((u32)(((u32)(((u32)(b))) + (u32)(32) * 1u))));
        pp_st_s8((b + 20 /*Block.used*/), ((s8)(1)));
        pp_st_s8((b + 21 /*Block.tag*/), pp_ld_s8((old + 21 /*Block.tag*/)));
        pp_st_u8((b + 22 /*Block.count*/), pp_ld_u8((old + 22 /*Block.count*/)));
        (size = (u32)(pp_ld_u32((old + 12 /*Block.size*/))));
        pp_st_u32((old + 16 /*Block.owner*/), ((u32)(0)));
        pp_call_i(0x800A47C0u, "iii", "func_800A47C0", 3, pp_ai((u32)(((u32)(((u32)(((u32)(b))) + (u32)(32) * 1u))))), pp_ai((u32)(((u32)(((u32)(((u32)(old))) + (u32)(32) * 1u))))), pp_ai((u32)(pp_ld_u32((old + 12 /*Block.size*/)))));
        if ((adjacent || ((pp_ld_u32((b + 12 /*Block.size*/)) - size) >= ((u32)(64)))))
            {
                (n = (u32)(((u32)((((u32)(((u32)(((u32)(b))) + (u32)(size) * 1u)) + (u32)(32) * 1u))))));
                if (adjacent)
                    {
                        pp_st_u32((n + 4 /*Block.next*/), after);
                    }
                else
                    {
                        pp_st_u32((n + 4 /*Block.next*/), pp_ld_u32((b + 4 /*Block.next*/)));
                    }
                if ((pp_ld_u32((n + 4 /*Block.next*/)) != ((u32)(0))))
                    {
                        pp_st_u32((pp_ld_u32((n + 4 /*Block.next*/)) + 8 /*Block.prev*/), n);
                    }
                else
                    {
                        pp_st_u32((heap + 12 /*Heap.last*/), n);
                    }
                pp_st_u32((n + 8 /*Block.prev*/), b);
                if (adjacent)
                    {
                        (used = (u32)(((u32)(0))));
                    }
                else
                    {
                        (used = (u32)((size + ((u32)(32)))));
                    }
                pp_st_u32((n + 12 /*Block.size*/), (pp_ld_u32((b + 12 /*Block.size*/)) - used));
                pp_st_u32((n + 16 /*Block.owner*/), ((u32)(0)));
                pp_st_s8((n + 20 /*Block.used*/), ((s8)(adjacent)));
                pp_st_s8((n + 21 /*Block.tag*/), ((s8)(0)));
                pp_st_u8((n + 22 /*Block.count*/), ((u8)(0)));
                pp_st_u32((n + 0 /*Block.magic*/), 4275878552u);
                pp_st_u32((b + 4 /*Block.next*/), n);
                pp_st_u32((b + 12 /*Block.size*/), size);
                if (adjacent)
                    {
                        (old = (u32)(n));
                    }
            }
        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai((u32)(((u32)(((u32)(((u32)(old))) + (u32)(32) * 1u))))), pp_ai((u32)(0)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_func_800CB9D0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CB9D0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CB9D0 = { "func_800CB9D0", 0x800CB9D0u, "i", 'v', 32, pp_thunk_func_800CB9D0, 'g' };
