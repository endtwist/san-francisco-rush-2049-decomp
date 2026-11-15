/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : func_800CC040
 *   ROM addr : 0x800CC040   size: 896 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/menu_cc040_20261004/group.c : func_800CC040 (draft_c, whole)
 *   oracle   : UNTESTED 0/0 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static u32 pp_func_80095F8C(u32 arg0);
static u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag);
static void pp_audio_reverb_update(u32 address, s32 tag);
static u32 pp_audio_buffer_sync(u32 address);
static void pp_AdjustSteer(u32 h);
static void pp_menu_transition(u32 h);
static void pp_menu_back(u32 h);
static s32 pp_func_800CBF2C(u32 h, s32 back, s32 select);
static void pp_cart_free(u32 address);
static void pp_slot_forget(u32 node);
s32 pp_func_800CC040(s32 id, u32 owner, u32 self, s32 release);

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

static /* audio_buffer_sync @ 0x8009731C: mechanically ported by port.py */
u32 pp_audio_buffer_sync(u32 address)
{
    {
        u32 owner;
        u32 block;
        u32 result;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        (owner = (u32)(pp_func_80095F8C(address)));
        (block = (u32)(((u32)(pp_func_80095EF4(((u32)(owner)), address, 0)))));
        (result = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(block))) + (u32)((12)) * 1u)))))));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
        return result;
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

static /* menu_transition @ 0x800CBE8C: mechanically ported by port.py */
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

static /* menu_back @ 0x800CBE08: mechanically ported by port.py */
void pp_menu_back(u32 h)
{
    {
        u32 m = (u32)(pp_ld_u32(((u32)(pp_ld_u32((pp_ld_u32(h) + 40 /*Obj.h40*/))))));
        s32 n;
        if ((pp_ld_s32((m + 76 /*MenuData.buffer*/)) == 0))
            {
                pp_st_u32((pp_ld_u32(h) + 36 /*Obj.h36*/), ((u32)(((s32)pp_call_i(0x800974ECu, "ii", "audio_task_complete", 2, pp_ai((u32)((((u32)(0))))), pp_ai((u32)(pp_ld_s32((m + 64 /*MenuData.tag*/)))))))));
                pp_st_s32((m + 76 /*MenuData.buffer*/), pp_ld_s32(((u32)(pp_ld_u32((pp_ld_u32(h) + 36 /*Obj.h36*/))))));
                (n = (s32)(((s32)pp_call_i(0x8000697Cu, "iii", "inflate_entry_alt", 3, pp_ai((u32)(((u32)((m + 88 /*MenuData.data*/))))), pp_ai((u32)(pp_ld_s32((m + 60 /*MenuData.size*/)))), pp_ai((u32)(pp_ld_s32((m + 76 /*MenuData.buffer*/))))))));
                pp_st_s32((m + 84 /*MenuData.count*/), pp_div_s32(n, 3));
                ((s32)pp_call_i(0x800B466Cu, "ii", "format_string_parse", 2, pp_ai((u32)(pp_ld_s32((m + 76 /*MenuData.buffer*/)))), pp_ai((u32)(n))));
                pp_st_s8((m + 5 /*MenuData.loaded*/), ((s8)(1)));
            }
    }
}

static /* func_800CBF2C @ 0x800CBF2C: mechanically ported by port.py */
s32 pp_func_800CBF2C(u32 h, s32 back, s32 select)
{
    {
        u32 o = (u32)(pp_ld_u32(h));
        u32 data;
        if ((pp_ld_u32((o + 40 /*Obj.h40*/)) != ((u32)((((u32)(0)))))))
            {
                if ((pp_ld_u32((o + 4 /*Obj.slot*/)) == ((u32)((((u32)(0)))))))
                    {
                        if (back)
                            {
                                pp_menu_back(h);
                            }
                        return 1;
                    }
                pp_menu_transition(h);
            }
        pp_call_v(0x800A2990u, "iii", "drone_set_catchup", 3, pp_ai((u32)(((u32)(pp_ld_u32((o + 4 /*Obj.slot*/)))))), pp_ai((u32)(0)), pp_ai((u32)(pp_ld_s32(((((u32)(pp_ld_u32(pp_ld_u32((o + 4 /*Obj.slot*/)))))) + 64 /*Slot.catchup*/)))));
        (data = (u32)(pp_ld_u32(((((u32)(pp_ld_u32(pp_ld_u32((o + 4 /*Obj.slot*/)))))) + 72 /*Slot.data*/))));
        if ((data == ((u32)((((u32)(0)))))))
            {
                return 0;
            }
        pp_st_u32((o + 40 /*Obj.h40*/), data);
        pp_st_s32(((((u32)(pp_ld_u32(data)))) + 76 /*Slot.f76*/), 0);
        if ((((s32)pp_call_i(0x800C7110u, "iii", "draw_ui_element", 3, pp_ai((u32)(h)), pp_ai((u32)(0)), pp_ai((u32)(1)))) && (!((s32)pp_call_i(0x800C7110u, "iii", "draw_ui_element", 3, pp_ai((u32)(h)), pp_ai((u32)(1)), pp_ai((u32)(1)))))))
            {
                return 0;
            }
        if (back)
            {
                pp_menu_back(h);
            }
        if (select)
            {
                pp_call_v(0x800CBBD4u, "ii", "menu_item_select", 2, pp_ai((u32)(((u32)(pp_ld_u32((o + 40 /*Obj.h40*/)))))), pp_ai((u32)(88)));
                pp_call_v(0x800CB9D0u, "i", "func_800CB9D0", 1, pp_ai((u32)(((u32)(pp_ld_u32((o + 40 /*Obj.h40*/)))))));
                pp_call_v(0x800CB9D0u, "i", "func_800CB9D0", 1, pp_ai((u32)(((u32)(pp_ld_u32((o + 36 /*Obj.h36*/)))))));
                pp_st_s32(((((u32)(pp_ld_u32(pp_ld_u32((o + 40 /*Obj.h40*/)))))) + 76 /*Slot.f76*/), pp_ld_s32(((u32)(pp_ld_u32(pp_ld_u32((o + 36 /*Obj.h36*/)))))));
            }
        return 1;
    }
}

static /* cart_free @ 0x00000000: mechanically ported by port.py */
void pp_cart_free(u32 address)
{
    {
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        pp_audio_reverb_update(((u32)(address)), 0);
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

static /* slot_forget @ 0x00000000: mechanically ported by port.py */
void pp_slot_forget(u32 node)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                if ((pp_ld_u32((0x80152698u + (u32)(i) * 4u)) == node))
                    {
                        pp_st_u32((0x80152698u + (u32)(i) * 4u), ((u32)((((u32)(0))))));
                        break;
                    }
            }
    }
}

/* func_800CC040 @ 0x800CC040: mechanically ported by port.py */
s32 pp_func_800CC040(s32 id, u32 owner, u32 self, s32 release)
{
    PP_FRAME(_fp, 32);
    {
        u32 m;
        u32 node;
        u32 obj;
        u32 created;
        u32 size;
        u32 gone;
        (m = (u32)(pp_ld_u32(((u32)(pp_ld_u32((pp_ld_u32(self) + 40 /*Obj.h40*/)))))));
        if (release)
            {
                pp_call_v(0x800CB748u, "ii", "func_800CB748", 2, pp_ai((u32)(((u32)(m)))), pp_ai((u32)(((u32)((m + 88 /*MenuData.data*/))))));
                (gone = (u32)(pp_ld_u32((pp_ld_u32(self) + 40 /*Obj.h40*/))));
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                pp_audio_reverb_update(((u32)(gone)), 0);
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                pp_st_u32(self, ((u32)((((u32)(0))))));
                return 1;
            }
        for ((node = (u32)(pp_ld_u32((0x80152020u + 8 /*List.head*/)))); (node != ((u32)((((u32)(0)))))); (node = (u32)(pp_ld_u32((obj + 0 /*Obj.next*/)))))
            {
                (obj = (u32)(pp_ld_u32(node)));
                if (((((((id == ((s32)(pp_ld_u8(((((u32)(pp_ld_u32(pp_ld_u32((obj + 4 /*Obj.slot*/)))))) + 16 /*Slot.id*/))))) && (((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)((obj + 10 /*Obj.name*/))), pp_ai((u32)((m + 22 /*MenuData.name*/))))) == 0)) && (pp_ld_s32((m + 40 /*MenuData.key0*/)) == pp_ld_s32((obj + 24 /*Obj.key0*/)))) && (pp_ld_s32((m + 44 /*MenuData.key1*/)) == pp_ld_s32((obj + 28 /*Obj.key1*/)))) && (((s32)(pp_ld_s8((obj + 8 /*Obj.index*/)))) == ((s32)(pp_ld_s8((m + 6 /*MenuData.index*/)))))) && (((s32)(pp_ld_u8((obj + 9 /*Obj.variant*/)))) == ((s32)(pp_ld_u8((m + 7 /*MenuData.variant*/)))))))
                    {
                        pp_slot_forget(node);
                        if (pp_func_800CBF2C(node, 0, 0))
                            {
                                pp_call_v(0x800CB748u, "ii", "func_800CB748", 2, pp_ai((u32)(pp_ld_u32(pp_ld_u32((obj + 40 /*Obj.h40*/))))), pp_ai((u32)(((u32)(((((u32)(pp_ld_u32(pp_ld_u32((obj + 40 /*Obj.h40*/)))))) + 88 /*MenuData.data*/))))));
                                if ((pp_ld_u32((pp_ld_u32(node) + 4 /*Obj.slot*/)) != ((u32)((((u32)(0)))))))
                                    {
                                        pp_call_v(0x800A2680u, "i", "AdjustSpeed", 1, pp_ai((u32)(((u32)(pp_ld_u32((pp_ld_u32(node) + 4 /*Obj.slot*/)))))));
                                    }
                            }
                        break;
                    }
            }
        (obj = (u32)(pp_ld_u32(self)));
        (size = (u32)(((u32)(pp_audio_buffer_sync(((u32)(pp_ld_u32((obj + 40 /*Obj.h40*/)))))))));
        ((s32)pp_call_i(0x80004990u, "iiiii", "sprintf", 5, pp_ai((u32)((_fp + 0))), pp_ai((u32)(((u32)(0x801211E4u)))), pp_ai((u32)(((u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(owner)))) + (u32)((8)) * 1u))))))))) + (u32)(18) * 1u))), pp_ai((u32)((((s32)(pp_ld_s8((m + 6 /*MenuData.index*/)))) + 1))), pp_ai((u32)((((s32)(pp_ld_u8((m + 7 /*MenuData.variant*/)))) ? 0x801211ECu : 0x801211F0u)))));
        (created = (u32)(pp_call_i(0x800A2D4Cu, "iiiiii", "track_process_main", 6, pp_ai((u32)(id)), pp_ai((u32)((_fp + 0))), pp_ai((u32)(0x801211F4u)), pp_ai((u32)(size)), pp_ai((u32)(13636)), pp_ai((u32)(1314018629)))));
        if ((created == ((u32)((((u32)(0)))))))
            {
                return 0;
            }
        pp_st_u32((obj + 4 /*Obj.slot*/), created);
        pp_st_u32(((((u32)(pp_ld_u32(created)))) + 8 /*Slot.update*/), ((u32)(0x80094C28u)));
        pp_st_u32(((((u32)(pp_ld_u32(pp_ld_u32((obj + 4 /*Obj.slot*/)))))) + 12 /*Slot.render*/), ((u32)(0x800949D4u)));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(pp_ld_u32(pp_ld_u32(((((u32)(pp_ld_u32(created)))) + 72 /*Slot.data*/))))), pp_ai((u32)(((u32)(pp_ld_u32(pp_ld_u32((obj + 40 /*Obj.h40*/))))))), pp_ai((u32)(size)));
        pp_cart_free(pp_ld_u32((obj + 40 /*Obj.h40*/)));
        pp_st_u32((obj + 40 /*Obj.h40*/), pp_ld_u32(((((u32)(pp_ld_u32(created)))) + 72 /*Slot.data*/)));
        pp_call_v(0x800A2504u, "iii", "slot_state_lookup", 3, pp_ai((u32)(((u32)(created)))), pp_ai((u32)(pp_ld_u32(pp_ld_u32((obj + 40 /*Obj.h40*/))))), pp_ai((u32)(size)));
        ((s32)pp_call_i(0x800A2378u, "ii", "MaxPathZeroControls", 2, pp_ai((u32)(((u32)(created)))), pp_ai((u32)(0))));
        ((s32)pp_call_i(0x800A21A4u, "ii", "track_collision_setup", 2, pp_ai((u32)(id)), pp_ai((u32)(1))));
        pp_AdjustSteer(created);
        pp_st_u32((obj + 40 /*Obj.h40*/), ((u32)((((u32)(0))))));
        pp_st_u32((obj + 36 /*Obj.h36*/), ((u32)((((u32)(0))))));
        for ((node = (u32)(pp_ld_u32((0x80152020u + 8 /*List.head*/)))); (node != ((u32)((((u32)(0)))))); (node = (u32)(pp_ld_u32((pp_ld_u32(node) + 0 /*Obj.next*/)))))
            {
                if ((pp_ld_f32((obj + 32 /*Obj.order*/)) < pp_ld_f32((pp_ld_u32(node) + 32 /*Obj.order*/))))
                    {
                        break;
                    }
            }
        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80152020u)), pp_ai((u32)(self)), pp_ai((u32)(node)));
        return 1;
    }
}

PPRet pp_thunk_func_800CC040(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800CC040((s32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CC040 = { "func_800CC040", 0x800CC040u, "iiii", 'i', 32, pp_thunk_func_800CC040, 'g' };
