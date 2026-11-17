/* OVERRIDE of ghost_slot_bind (ROM 0x800CBF2C, 276 bytes, subsystem unknown) — hand-maintained.
 *   forked from: gen/unknown/ghost_slot_bind.c
 *   generated-hash: c359e99a8a16
 *   reason: the decomp source (menu_cc040 group) dereferences the source of the final copy once too often: the ROM stores *(o->h36) at (*(o->h40))+76 (0x800CC018 lw t9,36(s2); 0x800CC020 lw t6,0(t9); 0x800CC028 sw t6,76(t8)), port.py faithfully emitted **(o->h36). Evidence: docs/116, designed ghost_slot_bind lines (select set, slot path): FAIL 4 bytes at *(h40)+76 before the fix
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_ghost_slot_bind signature, pp_thunk_ghost_slot_bind and pp_info_ghost_slot_bind (origin 'o'). */
#include "pp_rt.h"

static u32 pp_heap_find(u32 arg0);
static u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag);
static void pp_heap_free(u32 address, s32 tag);
static void pp_pak_note_image_free(u32 h);
static void pp_menu_transition(u32 h);
s32 pp_ghost_slot_bind(u32 h, s32 back, s32 select);

static /* heap_find @ 0x80095F8C: mechanically ported by port.py */
u32 pp_heap_find(u32 arg0)
{
    {
        s32 var_v0;
        s32 var_v1;
        var_v0 = pp_ld_s32(0x801527C8u);
        var_v1 = 0;
        if (var_v0 != 0)
            {
                do
                    {
                        if (arg0 >= pp_ld_u32((u32)var_v0 + 8 * 1u) && arg0 < pp_ld_u32((u32)var_v0 + 16 * 1u))
                            {
                                var_v1 = var_v0;
                            }
                        var_v0 = pp_ld_s32((u32)var_v0 + 4 * 1u);
                    }
                while (var_v0 != 0);
            }
        return (u32)var_v1;
    }
}

static /* heap_block_find @ 0x80095EF4: mechanically ported by port.py */
u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag)
{
    {
        u32 p;
        u32 b;
        p = heap + 24 /*Heap.pool*/;
        while (1)
            {
                if (p == 0 || pp_ld_u32(p + 4 /*Pool.base*/) == 0)
                    break;
                if (addr >= pp_ld_u32(p + 4 /*Pool.base*/) && addr < pp_ld_u32(p + 4 /*Pool.base*/) + (u32)pp_ld_s32(p + 0 /*Pool.count*/) * 4u)
                    {
                        addr = pp_ld_u32(addr);
                        break;
                    }
                p = pp_ld_u32(p + 8 /*Pool.next*/);
            }
        b = pp_ld_u32(heap + 8 /*Heap.blocks*/);
        while (b != 0)
            {
                if (tag != pp_ld_s8(b + 21 /*Block.tag*/) || addr < b || (pp_ld_u32(b + 4 /*Block.next*/) != 0 && addr >= pp_ld_u32(b + 4 /*Block.next*/)))
                    {
                        b = pp_ld_u32(b + 4 /*Block.next*/);
                    }
                else
                    break;
            }
        return b;
    }
}

static /* audio_reverb_update @ 0x80095FD8: mechanically ported by port.py */
void pp_heap_free(u32 address, s32 tag)
{
    {
        u32 heap;
        u32 block;
        u32 next;
        u32 prev;
        heap = pp_heap_find(address);
        block = pp_heap_block_find(heap, address, tag);
        pp_call_v(0x80095EC0u, "ii", "heap_poison", 2, pp_ai(block + 32 * 1u), pp_ai(pp_ld_u32(block + 8 /*Block.pad8*/ + 1 * 4u)));
        if (pp_ld_u32(block + 8 /*Block.pad8*/ + 2 * 4u))
            pp_st_u32(pp_ld_u32(block + 8 /*Block.pad8*/ + 2 * 4u), 0);
        next = pp_ld_u32(block + 4 /*Block.next*/);
        if (next && pp_ld_s8(next + 20 /*Block.pad14*/) == 0)
            {
                pp_st_u32(block + 4 /*Block.next*/, pp_ld_u32(next + 4 /*Block.next*/));
                if (pp_ld_u32(block + 4 /*Block.next*/))
                    pp_st_u32(pp_ld_u32(block + 4 /*Block.next*/) + 8 /*Block.pad8*/ + 0 * 4u, block);
                else
                    pp_st_u32(heap + 12 /*Heap.padc*/ + 0 * 4u, block);
                pp_st_u32(block + 8 /*Block.pad8*/ + 1 * 4u, pp_ld_u32(block + 8 /*Block.pad8*/ + 1 * 4u) + (pp_ld_u32(next + 8 /*Block.pad8*/ + 1 * 4u) + 32));
                pp_call_v(0x80095EC0u, "ii", "heap_poison", 2, pp_ai(next), pp_ai(32));
            }
        prev = pp_ld_u32(block + 8 /*Block.pad8*/ + 0 * 4u);
        pp_st_u32(block + 8 /*Block.pad8*/ + 2 * 4u, 0);
        pp_st_s8(block + 20 /*Block.pad14*/, 0);
        pp_st_s8(block + 21 /*Block.tag*/, 0);
        pp_st_u8(block + 22 /*Block.counter*/, 0);
        if (prev && pp_ld_s8(prev + 20 /*Block.pad14*/) == 0)
            {
                pp_st_u32(prev + 4 /*Block.next*/, pp_ld_u32(block + 4 /*Block.next*/));
                if (pp_ld_u32(prev + 4 /*Block.next*/))
                    pp_st_u32(pp_ld_u32(prev + 4 /*Block.next*/) + 8 /*Block.pad8*/ + 0 * 4u, prev);
                else
                    pp_st_u32(heap + 12 /*Heap.padc*/ + 0 * 4u, prev);
                pp_st_u32(prev + 8 /*Block.pad8*/ + 1 * 4u, pp_ld_u32(prev + 8 /*Block.pad8*/ + 1 * 4u) + (pp_ld_u32(block + 8 /*Block.pad8*/ + 1 * 4u) + 32));
                pp_call_v(0x80095EC0u, "ii", "heap_poison", 2, pp_ai(block), pp_ai(32));
            }
    }
}

static /* AdjustSteer @ 0x800A25C0: mechanically ported by port.py */
void pp_pak_note_image_free(u32 h)
{
    {
        u32 s = pp_ld_u32(h);
        if (pp_ld_u32(s + 72 /*Slot.data*/) != 0)
            {
                u32 data = pp_ld_u32(s + 72 /*Slot.data*/);
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
                pp_heap_free(data, 0);
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                pp_st_u32(s + 72 /*Slot.data*/, 0);
                pp_st_u8(0x80144030u + pp_ld_u8(s + 16 /*Slot.id*/) * 772u + 100 /*.seat*/ + pp_ld_u8(s + 17 /*Slot.seat*/) * 40u + 34 /*.busy*/, 0);
            }
    }
}

static /* menu_transition @ 0x800CBE8C: mechanically ported by port.py */
void pp_menu_transition(u32 h)
{
    {
        u32 o = pp_ld_u32(h);
        if (pp_ld_u32(o + 36 /*Obj.h36*/) != 0)
            {
                u32 old = pp_ld_u32(o + 36 /*Obj.h36*/);
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
                pp_heap_free(old, 0);
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                pp_st_u32(o + 36 /*Obj.h36*/, 0);
                pp_st_s32(pp_ld_u32(pp_ld_u32(o + 40 /*Obj.h40*/)) + 76 /*Slot.f76*/, 0);
                if (pp_ld_u32(o + 4 /*Obj.slot*/) != 0)
                    {
                        pp_pak_note_image_free(pp_ld_u32(o + 4 /*Obj.slot*/));
                        pp_st_u32(o + 40 /*Obj.h40*/, 0);
                    }
            }
    }
}

/* ghost_slot_bind @ 0x800CBF2C: mechanically ported by port.py */
s32 pp_ghost_slot_bind(u32 h, s32 back, s32 select)
{
    {
        u32 o = pp_ld_u32(h);
        u32 data;
        if (pp_ld_u32(o + 40 /*Obj.h40*/) != 0)
            {
                if (pp_ld_u32(o + 4 /*Obj.slot*/) == 0)
                    {
                        if (back)
                            {
                                pp_call_v(0x800CBE08u, "i", "ghost_load_inflate", 1, pp_ai(h));
                            }
                        return 1;
                    }
                pp_menu_transition(h);
            }
        pp_call_v(0x800A2990u, "iii", "pak_note_load", 3, pp_ai(pp_ld_u32(o + 4 /*Obj.slot*/)), pp_ai(0), pp_ai((u32)pp_ld_s32(pp_ld_u32(pp_ld_u32(o + 4 /*Obj.slot*/)) + 64 /*Slot.catchup*/)));
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(o + 4 /*Obj.slot*/)) + 72 /*Slot.data*/);
        if (data == 0)
            {
                return 0;
            }
        pp_st_u32(o + 40 /*Obj.h40*/, data);
        pp_st_s32(pp_ld_u32(data) + 76 /*Slot.f76*/, 0);
        if ((s32)pp_call_i(0x800C7110u, "iii", "pak_block_verify", 3, pp_ai(h), pp_ai(0), pp_ai(1)) && !(s32)pp_call_i(0x800C7110u, "iii", "pak_block_verify", 3, pp_ai(h), pp_ai(1), pp_ai(1)))
            {
                return 0;
            }
        if (back)
            {
                pp_call_v(0x800CBE08u, "i", "ghost_load_inflate", 1, pp_ai(h));
            }
        if (select)
            {
                pp_call_v(0x800CBBD4u, "ii", "menu_item_select", 2, pp_ai(pp_ld_u32(o + 40 /*Obj.h40*/)), pp_ai(88));
                pp_call_v(0x800CB9D0u, "i", "heap_block_relocate", 1, pp_ai(pp_ld_u32(o + 40 /*Obj.h40*/)));
                pp_call_v(0x800CB9D0u, "i", "heap_block_relocate", 1, pp_ai(pp_ld_u32(o + 36 /*Obj.h36*/)));
                pp_st_s32(pp_ld_u32(pp_ld_u32(o + 40 /*Obj.h40*/)) + 76 /*Slot.f76*/, pp_ld_s32(pp_ld_u32(o + 36 /*Obj.h36*/))  /* fixed: *(o->h36), not **(o->h36) (0x800CC018..28) */);
            }
        return 1;
    }
}

PPRet pp_thunk_ghost_slot_bind(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_ghost_slot_bind(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_slot_bind = { "ghost_slot_bind", 0x800CBF2Cu, "iii", 'i', 32, pp_thunk_ghost_slot_bind, 'o' };
