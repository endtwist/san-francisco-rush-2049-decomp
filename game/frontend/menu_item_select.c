/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_item_select
 *   ROM addr : 0x800CBBD4   size: 564 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/group.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/menu_item_select.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80095F8C(u32 arg0);
static u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag);
void pp_menu_item_select(u32 address, u32 desired);

static /* func_80095F8C @ 0x80095F8C: mechanically ported by port.py */
u32 pp_func_80095F8C(u32 arg0)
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

static /* func_80095EF4 @ 0x80095EF4: mechanically ported by port.py */
u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag)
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

/* menu_item_select @ 0x800CBBD4: mechanically ported by port.py */
void pp_menu_item_select(u32 address, u32 desired)
{
    {
        u32 heap;
        u32 block;
        u32 next;
        u32 moved;
        u32 size;
        u32 nsize;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        desired = (desired + 31) & ~31u;
        heap = pp_func_80095F8C(address);
        block = pp_func_80095EF4(heap, address, 0);
        size = pp_ld_u32(block + 12 /*MBlock.size*/);
        if (size >= desired)
            {
                next = pp_ld_u32(block + 4 /*MBlock.next*/);
                if (pp_ld_u32(block + 4 /*MBlock.next*/) == 0 || pp_ld_s8(next + 20 /*MBlock.used*/) != 0)
                    {
                        if (size - desired >= 64)
                            {
                                moved = block + desired * 1u + 32 * 1u;
                                pp_st_u32(moved + 4 /*MBlock.next*/, pp_ld_u32(block + 4 /*MBlock.next*/));
                                if (pp_ld_u32(moved + 4 /*MBlock.next*/) != 0)
                                    {
                                        pp_st_u32(pp_ld_u32(moved + 4 /*MBlock.next*/) + 8 /*MBlock.prev*/, moved);
                                    }
                                else
                                    {
                                        pp_st_u32(heap + 12 /*MHeap.tail*/, moved);
                                    }
                                pp_st_u32(moved + 8 /*MBlock.prev*/, block);
                                pp_st_u32(moved + 12 /*MBlock.size*/, pp_ld_u32(block + 12 /*MBlock.size*/) - desired - 32);
                                pp_st_u32(moved + 16 /*MBlock.owner*/, 0);
                                pp_st_s8(moved + 20 /*MBlock.used*/, 0);
                                pp_st_s8(moved + 21 /*MBlock.tag*/, 0);
                                pp_st_u8(moved + 22 /*MBlock.count*/, 0);
                                pp_st_u32(moved + 0 /*MBlock.magic*/, 4275878552u);
                                pp_st_u32(block + 4 /*MBlock.next*/, moved);
                                pp_st_u32(block + 12 /*MBlock.size*/, desired);
                            }
                    }
                else
                    {
                        if (size - desired >= 32)
                            {
                                moved = block + desired * 1u + 32 * 1u;
                                pp_st_u32(moved + 4 /*MBlock.next*/, pp_ld_u32(next + 4 /*MBlock.next*/));
                                if (pp_ld_u32(moved + 4 /*MBlock.next*/) != 0)
                                    {
                                        pp_st_u32(pp_ld_u32(moved + 4 /*MBlock.next*/) + 8 /*MBlock.prev*/, moved);
                                    }
                                else
                                    {
                                        pp_st_u32(heap + 12 /*MHeap.tail*/, moved);
                                    }
                                pp_st_u32(moved + 8 /*MBlock.prev*/, block);
                                pp_st_u32(moved + 12 /*MBlock.size*/, pp_ld_u32(block + 12 /*MBlock.size*/) - desired + pp_ld_u32(next + 12 /*MBlock.size*/));
                                pp_st_u32(moved + 16 /*MBlock.owner*/, 0);
                                pp_st_s8(moved + 20 /*MBlock.used*/, 0);
                                pp_st_s8(moved + 21 /*MBlock.tag*/, 0);
                                pp_st_u8(moved + 22 /*MBlock.count*/, 0);
                                pp_st_u32(moved + 0 /*MBlock.magic*/, 4275878552u);
                                pp_st_u32(block + 4 /*MBlock.next*/, moved);
                                pp_st_u32(block + 12 /*MBlock.size*/, desired);
                            }
                    }
            }
        else
            {
                next = pp_ld_u32(block + 4 /*MBlock.next*/);
                nsize = pp_ld_u32(next + 12 /*MBlock.size*/);
                if (nsize - desired + size < 32)
                    {
                        pp_st_u32(block + 4 /*MBlock.next*/, pp_ld_u32(next + 4 /*MBlock.next*/));
                        if (pp_ld_u32(block + 4 /*MBlock.next*/) != 0)
                            {
                                pp_st_u32(pp_ld_u32(block + 4 /*MBlock.next*/) + 8 /*MBlock.prev*/, block);
                            }
                        else
                            {
                                pp_st_u32(heap + 12 /*MHeap.tail*/, block);
                            }
                        desired = pp_ld_u32(block + 12 /*MBlock.size*/) + pp_ld_u32(next + 12 /*MBlock.size*/) + 32;
                    }
                else
                    {
                        moved = block + desired * 1u + 32 * 1u;
                        pp_st_u32(moved + 4 /*MBlock.next*/, pp_ld_u32(next + 4 /*MBlock.next*/));
                        if (pp_ld_u32(moved + 4 /*MBlock.next*/) != 0)
                            {
                                pp_st_u32(pp_ld_u32(moved + 4 /*MBlock.next*/) + 8 /*MBlock.prev*/, moved);
                            }
                        else
                            {
                                pp_st_u32(heap + 12 /*MHeap.tail*/, moved);
                            }
                        pp_st_u32(moved + 8 /*MBlock.prev*/, block);
                        pp_st_u32(moved + 12 /*MBlock.size*/, pp_ld_u32(block + 12 /*MBlock.size*/) + pp_ld_u32(next + 12 /*MBlock.size*/) - desired);
                        pp_st_u32(moved + 16 /*MBlock.owner*/, 0);
                        pp_st_s8(moved + 20 /*MBlock.used*/, 0);
                        pp_st_s8(moved + 21 /*MBlock.tag*/, 0);
                        pp_st_u8(moved + 22 /*MBlock.count*/, 0);
                        pp_st_u32(moved + 0 /*MBlock.magic*/, 4275878552u);
                        pp_st_u32(block + 4 /*MBlock.next*/, moved);
                    }
                pp_st_u32(block + 12 /*MBlock.size*/, desired);
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_menu_item_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_item_select(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_menu_item_select = { "menu_item_select", 0x800CBBD4u, "ii", 'v', 32, pp_thunk_menu_item_select, 'g' };
