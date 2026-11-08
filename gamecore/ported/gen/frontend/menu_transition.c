/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_transition
 *   ROM addr : 0x800CBE8C   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/menu_cc040_20261004/group.c (byte-matched; lock src/blob/groups/menu_cc040_20261004/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_transition.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80095F8C(u32 arg0);
static u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag);
static void pp_audio_reverb_update(u32 address, s32 tag);
static void pp_AdjustSteer(u32 h);
void pp_menu_transition(u32 h);

static /* func_80095F8C @ 0x80095F8C: mechanically ported by port.py */
u32 pp_func_80095F8C(u32 arg0)
{
    {
        s32 var_v0;
        s32 var_v1;
        (var_v0 = (s32)(pp_ld_s32(0x801527C8u)));
        (var_v1 = (s32)(0));
        if ((var_v0 != 0))
            {
                do
                    {
                        if ((((arg0 >= ((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_v0))) + (u32)((8)) * 1u))))))))) && ((arg0 < ((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_v0))) + (u32)((16)) * 1u)))))))))))
                            {
                                (var_v1 = (s32)(var_v0));
                            }
                        (var_v0 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_v0))) + (u32)((4)) * 1u)))))));
                    }
                while ((var_v0 != 0));
            }
        return ((u32)(var_v1));
    }
}

static /* func_80095EF4 @ 0x80095EF4: mechanically ported by port.py */
u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag)
{
    {
        u32 p;
        u32 b;
        (p = (u32)((heap + 24 /*Heap.pool*/)));
        while (1)
            {
                if (((p == ((u32)(0))) || (pp_ld_u32((p + 4 /*Pool.base*/)) == ((u32)(0)))))
                    break;
                if (((addr >= ((u32)(pp_ld_u32((p + 4 /*Pool.base*/))))) && (addr < ((u32)((((u32)(pp_ld_u32((p + 4 /*Pool.base*/))) + (u32)(pp_ld_s32((p + 0 /*Pool.count*/))) * 4u)))))))
                    {
                        (addr = (u32)(pp_ld_u32(((u32)(addr)))));
                        break;
                    }
                (p = (u32)(pp_ld_u32((p + 8 /*Pool.next*/))));
            }
        (b = (u32)(pp_ld_u32((heap + 8 /*Heap.blocks*/))));
        while ((b != ((u32)(0))))
            {
                if ((((tag != ((s32)(pp_ld_s8((b + 21 /*Block.tag*/))))) || (addr < ((u32)(b)))) || (((pp_ld_u32((b + 4 /*Block.next*/)) != ((u32)(0))) && (addr >= ((u32)(pp_ld_u32((b + 4 /*Block.next*/)))))))))
                    {
                        (b = (u32)(pp_ld_u32((b + 4 /*Block.next*/))));
                    }
                else
                    break;
            }
        return b;
    }
}

static /* audio_reverb_update @ 0x80095FD8: mechanically ported by port.py */
void pp_audio_reverb_update(u32 address, s32 tag)
{
    {
        u32 heap;
        u32 block;
        u32 next;
        u32 prev;
        (heap = (u32)(((u32)(pp_func_80095F8C(address)))));
        (block = (u32)(pp_func_80095EF4(heap, address, tag)));
        pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai((u32)(((u32)(((u32)(((u32)(block))) + (u32)(32) * 1u))))), pp_ai((u32)(pp_ld_u32(((block + 8 /*Block.pad8*/) + (u32)(1) * 4u)))));
        if (pp_ld_u32(((block + 8 /*Block.pad8*/) + (u32)(2) * 4u)))
            pp_st_u32(((u32)(pp_ld_u32(((block + 8 /*Block.pad8*/) + (u32)(2) * 4u)))), ((u32)(0)));
        (next = (u32)(pp_ld_u32((block + 4 /*Block.next*/))));
        if ((next && (((s32)(pp_ld_s8((next + 20 /*Block.pad14*/)))) == 0)))
            {
                pp_st_u32((block + 4 /*Block.next*/), pp_ld_u32((next + 4 /*Block.next*/)));
                if (pp_ld_u32((block + 4 /*Block.next*/)))
                    pp_st_u32(((pp_ld_u32((block + 4 /*Block.next*/)) + 8 /*Block.pad8*/) + (u32)(0) * 4u), ((u32)(block)));
                else
                    pp_st_u32(((heap + 12 /*Heap.padc*/) + (u32)(0) * 4u), ((u32)(block)));
                ({ u32 _t1 = ((block + 8 /*Block.pad8*/) + (u32)(1) * 4u); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) + (u32)((pp_ld_u32(((next + 8 /*Block.pad8*/) + (u32)(1) * 4u)) + ((u32)(32)))))); });
                pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai((u32)(((u32)(next)))), pp_ai((u32)(((u32)(32)))));
            }
        (prev = (u32)(((u32)(pp_ld_u32(((block + 8 /*Block.pad8*/) + (u32)(0) * 4u))))));
        pp_st_u32(((block + 8 /*Block.pad8*/) + (u32)(2) * 4u), ((u32)(0)));
        pp_st_s8((block + 20 /*Block.pad14*/), ((s8)(0)));
        pp_st_s8((block + 21 /*Block.tag*/), ((s8)(0)));
        pp_st_u8((block + 22 /*Block.counter*/), ((u8)(0)));
        if ((prev && (((s32)(pp_ld_s8((prev + 20 /*Block.pad14*/)))) == 0)))
            {
                pp_st_u32((prev + 4 /*Block.next*/), pp_ld_u32((block + 4 /*Block.next*/)));
                if (pp_ld_u32((prev + 4 /*Block.next*/)))
                    pp_st_u32(((pp_ld_u32((prev + 4 /*Block.next*/)) + 8 /*Block.pad8*/) + (u32)(0) * 4u), ((u32)(prev)));
                else
                    pp_st_u32(((heap + 12 /*Heap.padc*/) + (u32)(0) * 4u), ((u32)(prev)));
                ({ u32 _t2 = ((prev + 8 /*Block.pad8*/) + (u32)(1) * 4u); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) + (u32)((pp_ld_u32(((block + 8 /*Block.pad8*/) + (u32)(1) * 4u)) + ((u32)(32)))))); });
                pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai((u32)(((u32)(block)))), pp_ai((u32)(((u32)(32)))));
            }
    }
}

static /* AdjustSteer @ 0x800A25C0: mechanically ported by port.py */
void pp_AdjustSteer(u32 h)
{
    {
        u32 s = (u32)(pp_ld_u32(((u32)(h))));
        if ((pp_ld_u32((s + 72 /*Slot.data*/)) != ((u32)((((u32)(0)))))))
            {
                u32 data = (u32)(pp_ld_u32((s + 72 /*Slot.data*/)));
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                pp_audio_reverb_update(((u32)(data)), 0);
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                pp_st_u32((s + 72 /*Slot.data*/), ((u32)((((u32)(0))))));
                pp_st_u8(((((0x80144030u + (u32)(pp_ld_u8((s + 16 /*Slot.id*/))) * 772u) + 100 /*.seat*/) + (u32)(pp_ld_u8((s + 17 /*Slot.seat*/))) * 40u) + 34 /*.busy*/), ((u8)(0)));
            }
    }
}

/* menu_transition @ 0x800CBE8C: mechanically ported by port.py */
void pp_menu_transition(u32 h)
{
    {
        u32 o = (u32)(pp_ld_u32(h));
        if ((pp_ld_u32((o + 36 /*Obj.h36*/)) != ((u32)((((u32)(0)))))))
            {
                u32 old = (u32)(pp_ld_u32((o + 36 /*Obj.h36*/)));
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                pp_audio_reverb_update(((u32)(old)), 0);
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                pp_st_u32((o + 36 /*Obj.h36*/), ((u32)((((u32)(0))))));
                pp_st_s32(((((u32)(pp_ld_u32(pp_ld_u32((o + 40 /*Obj.h40*/)))))) + 76 /*Slot.f76*/), 0);
                if ((pp_ld_u32((o + 4 /*Obj.slot*/)) != ((u32)((((u32)(0)))))))
                    {
                        pp_AdjustSteer(pp_ld_u32((o + 4 /*Obj.slot*/)));
                        pp_st_u32((o + 40 /*Obj.h40*/), ((u32)((((u32)(0))))));
                    }
            }
    }
}

PPRet pp_thunk_menu_transition(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_transition((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_transition = { "menu_transition", 0x800CBE8Cu, "i", 'v', 32, pp_thunk_menu_transition, 'g' };
