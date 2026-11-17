/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : assign_default_paths
 *   ROM addr : 0x800A12CC   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/group.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/ai/assign_default_paths.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80095F8C(u32 arg0);
static u32 pp_func_80095EF4(u32 heap, u32 addr, s32 tag);
static void pp_audio_reverb_update(u32 address, s32 tag);
void pp_assign_default_paths(void);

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

static /* audio_reverb_update @ 0x80095FD8: mechanically ported by port.py */
void pp_audio_reverb_update(u32 address, s32 tag)
{
    {
        u32 heap;
        u32 block;
        u32 next;
        u32 prev;
        heap = pp_func_80095F8C(address);
        block = pp_func_80095EF4(heap, address, tag);
        pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai(block + 32 * 1u), pp_ai(pp_ld_u32(block + 8 /*Block.pad8*/ + 1 * 4u)));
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
                pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai(next), pp_ai(32));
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
                pp_call_v(0x80095EC0u, "ii", "func_80095EC0", 2, pp_ai(block), pp_ai(32));
            }
    }
}

/* assign_default_paths @ 0x800A12CC: mechanically ported by port.py */
void pp_assign_default_paths(void)
{
    {
        if (pp_ld_s8(0x8011ED00u))
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
                pp_audio_reverb_update(0x8038A400u, 0);
                (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                pp_st_s8(0x8011ED00u, 0);
            }
    }
}

PPRet pp_thunk_assign_default_paths(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_assign_default_paths();
    return r;
}
const PPPortInfo pp_info_assign_default_paths = { "assign_default_paths", 0x800A12CCu, "", 'v', 32, pp_thunk_assign_default_paths, 'g' };
