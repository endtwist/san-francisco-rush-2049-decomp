/*
 * ghost_slot_bind — loads or releases the ghost image bound to a menu item.
 *
 * h points to the menu object o (o+4 the note slot, o+36 and o+40 two
 * ghost image blocks). If o+40 is already set it either returns 1 (no
 * slot; with back set it first calls ghost_load_inflate) or releases the
 * old binding. Then it loads the slot's note with pak_note_load, takes
 * the slot's image (+72) as o+40 and returns 0 when none arrived or when
 * the block fails pak_block_verify (checked without and with delete).
 * With back set it calls ghost_load_inflate; with select set it calls
 * heap_block_resize(o+40, 88), relocates both blocks and stores the word
 * at *(o+36) into the slot's field +76 (one dereference: *(o->h36)).
 * Returns 1 on success.
 *
 * File-local copies: heap_find, heap_block_find and heap_free (the heap
 * routines), pak_note_image_free and ghost_entry_images_release (frees o+36, clears
 * the slot's field +76 and releases the slot image).
 *
 * ROM: 0x800CBF2C (276 bytes)  ghost_slot_bind
 * ROM: 0x80095F8C  heap_find
 * ROM: 0x80095EF4  heap_block_find
 * ROM: 0x80095FD8  heap_free
 * ROM: 0x800A25C0  pak_note_image_free
 * ROM: 0x800CBE8C  ghost_entry_images_release
 */
#include "pp_rt.h"

static u32 pp_heap_find(u32 arg0);
static u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag);
static void pp_heap_free(u32 address, s32 tag);
static void pp_pak_note_image_free(u32 h);
static void pp_ghost_entry_images_release(u32 h);
s32 pp_ghost_slot_bind(u32 h, s32 back, s32 select);

static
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

static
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

static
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

static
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

static
void pp_ghost_entry_images_release(u32 h)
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
                pp_ghost_entry_images_release(h);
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
                pp_call_v(0x800CBBD4u, "ii", "heap_block_resize", 2, pp_ai(pp_ld_u32(o + 40 /*Obj.h40*/)), pp_ai(88));
                pp_call_v(0x800CB9D0u, "i", "heap_block_relocate", 1, pp_ai(pp_ld_u32(o + 40 /*Obj.h40*/)));
                pp_call_v(0x800CB9D0u, "i", "heap_block_relocate", 1, pp_ai(pp_ld_u32(o + 36 /*Obj.h36*/)));
                pp_st_s32(pp_ld_u32(pp_ld_u32(o + 40 /*Obj.h40*/)) + 76 /*Slot.f76*/, pp_ld_s32(pp_ld_u32(o + 36 /*Obj.h36*/))  /* one dereference: *(o->h36) (ROM 0x800CC018..28) */);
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
