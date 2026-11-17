/*
 * ghost_entry_images_release — releases the image of a profile object.
 *
 * If the object's image pointer (+36) is set, takes the lock 0x80152770, frees the image and clears the pointer and field +76 of the object's slot; then frees the object's pak note image (+4) when it has one.
 *
 * ROM: 0x800CBE8C (160 bytes)
 */
#include "pp_rt.h"

static u32 pp_heap_find(u32 arg0);
static u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag);
static void pp_heap_free(u32 address, s32 tag);
static void pp_pak_note_image_free(u32 h);
void pp_ghost_entry_images_release(u32 h);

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

PPRet pp_thunk_ghost_entry_images_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ghost_entry_images_release(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_entry_images_release = { "ghost_entry_images_release", 0x800CBE8Cu, "i", 'v', 32, pp_thunk_ghost_entry_images_release, 'g' };
