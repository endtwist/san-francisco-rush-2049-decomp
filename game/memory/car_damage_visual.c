/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_damage_visual
 *   ROM addr : 0x800A51E0   size: 680 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_heap_release_a25/car_damage_visual.c (byte-matched; lock src/blob/groups/codex_heap_release_a25/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/car_damage_visual.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_800A51D8(u32 heap);
void pp_car_damage_visual(u32 hint);

static /* func_800A51D8 @ 0x800A51D8: mechanically ported by port.py */
u32 pp_func_800A51D8(u32 heap)
{
    {
        if (heap)
            return heap;
        return pp_ld_u32(0x801527C8u);
    }
}

/* car_damage_visual @ 0x800A51E0: mechanically ported by port.py */
void pp_car_damage_visual(u32 hint)
{
    {
        u32 heap;
        u32 block;
        u32 cursor;
        u32 after;
        u32 tail;
        u32 previous;
        u32 next;
        s32 adjacent;
        u32 size;
        u32 difference;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        heap = pp_func_800A51D8(hint);
        block = pp_ld_u32(heap + 8 /*Heap.first*/);
        while (block != 0)
            {
                if (pp_ld_s8(block + 20 /*Block.used*/) && !pp_ld_u8(block + 22 /*Block.lock*/) && !pp_ld_u32(block + 16 /*Block.ref*/) && !pp_ld_s8(block + 21 /*Block.tag*/))
                    {
                        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai(block + 32 * 1u), pp_ai(0));
                        block = pp_ld_u32(heap + 8 /*Heap.first*/);
                    }
                block = pp_ld_u32(block + 4 /*Block.next*/);
            }
        block = pp_ld_u32(heap + 8 /*Heap.first*/);
        while (block != 0)
            {
                after = pp_ld_u32(block + 4 /*Block.next*/);
                if (pp_ld_s8(block + 20 /*Block.used*/) && pp_ld_u32(block + 16 /*Block.ref*/) && !pp_ld_u8(block + 22 /*Block.lock*/))
                    {
                        cursor = pp_ld_u32(heap + 8 /*Heap.first*/);
                        adjacent = 0;
                        while (cursor != 0)
                            {
                                if (cursor == block)
                                    {
                                        cursor = 0;
                                        break;
                                    }
                                if (pp_ld_s8(cursor + 20 /*Block.used*/))
                                    {
                                        next = pp_ld_u32(cursor + 4 /*Block.next*/);
                                    }
                                else
                                    {
                                        if (pp_ld_u32(cursor + 12 /*Block.size*/) >= pp_ld_u32(block + 12 /*Block.size*/))
                                            break;
                                        next = pp_ld_u32(cursor + 4 /*Block.next*/);
                                        if (block == next)
                                            {
                                                adjacent = 1;
                                                break;
                                            }
                                    }
                                cursor = next;
                            }
                        if (cursor != 0)
                            {
                                pp_st_u32(cursor + 16 /*Block.ref*/, pp_ld_u32(block + 16 /*Block.ref*/));
                                pp_st_u32(pp_ld_u32(cursor + 16 /*Block.ref*/), cursor + 32 * 1u);
                                pp_st_s8(cursor + 20 /*Block.used*/, 1);
                                pp_st_s8(cursor + 21 /*Block.tag*/, pp_ld_s8(block + 21 /*Block.tag*/));
                                pp_st_u8(cursor + 22 /*Block.lock*/, pp_ld_u8(block + 22 /*Block.lock*/));
                                size = pp_ld_u32(block + 12 /*Block.size*/);
                                pp_st_u32(block + 16 /*Block.ref*/, 0);
                                pp_call_i(0x800A47C0u, "iii", "func_800A47C0", 3, pp_ai(cursor + 32 * 1u), pp_ai(block + 32 * 1u), pp_ai(pp_ld_u32(block + 12 /*Block.size*/)));
                                if (adjacent || pp_ld_u32(cursor + 12 /*Block.size*/) - size >= 64)
                                    {
                                        tail = cursor + size * 1u + 32 * 1u;
                                        if (adjacent)
                                            pp_st_u32(tail + 4 /*Block.next*/, after);
                                        else
                                            pp_st_u32(tail + 4 /*Block.next*/, pp_ld_u32(cursor + 4 /*Block.next*/));
                                        if (pp_ld_u32(tail + 4 /*Block.next*/) != 0)
                                            pp_st_u32(pp_ld_u32(tail + 4 /*Block.next*/) + 8 /*Block.prev*/, tail);
                                        else
                                            pp_st_u32(heap + 12 /*Heap.last*/, tail);
                                        pp_st_u32(tail + 8 /*Block.prev*/, cursor);
                                        if (adjacent)
                                            difference = 0;
                                        else
                                            difference = size + 32;
                                        pp_st_u32(tail + 12 /*Block.size*/, pp_ld_u32(cursor + 12 /*Block.size*/) - difference);
                                        pp_st_u32(tail + 16 /*Block.ref*/, 0);
                                        pp_st_s8(tail + 20 /*Block.used*/, (s8)adjacent);
                                        pp_st_s8(tail + 21 /*Block.tag*/, 0);
                                        pp_st_u8(tail + 22 /*Block.lock*/, 0);
                                        pp_st_u32(tail + 0 /*Block.magic*/, 4275878552u);
                                        pp_st_u32(cursor + 4 /*Block.next*/, tail);
                                        pp_st_u32(cursor + 12 /*Block.size*/, size);
                                        if (adjacent)
                                            block = tail;
                                    }
                                previous = pp_ld_u32(block + 8 /*Block.prev*/);
                                pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai(block + 32 * 1u), pp_ai(0));
                                if (pp_ld_u32(after + 0 /*Block.magic*/) != 4275878552u)
                                    {
                                        if (pp_ld_u32(block + 0 /*Block.magic*/) != 4275878552u)
                                            after = pp_ld_u32(previous + 4 /*Block.next*/);
                                        else
                                            after = pp_ld_u32(block + 4 /*Block.next*/);
                                    }
                            }
                    }
                block = after;
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_car_damage_visual(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_damage_visual(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_damage_visual = { "car_damage_visual", 0x800A51E0u, "i", 'v', 32, pp_thunk_car_damage_visual, 'g' };
