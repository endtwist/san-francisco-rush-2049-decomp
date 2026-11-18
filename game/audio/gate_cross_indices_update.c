/*
 * gate_cross_indices_update — locates checkpoint sections on the road graph.
 *
 * For every section of cp_hdr (80-byte records) it fills the 20 s16 index slots
 * at +46 with crossing indices: slot 0 from gate_road_cross_find, slots 1..4
 * from gate_route_cross_find(section, j - 1) and slots 5.. from
 * gate_node_cross_find(section, route). A negative mode fills all slots, mode 0
 * fills slot 0 and the route slots, and a positive mode fills only that slot.
 *
 * It then stores in +88 of each section the road length to the next section
 * (race_road_length of their slot-0 indices; the last section wraps to the
 * first). f32 0x80152800 becomes the sum of those lengths for the sections
 * before the header's last section (+4); f32 0x801543AC the sum from the first
 * section (+2) on. Nothing here concerns audio mixing.
 *
 * gate_node_cross_find (static copy) is described in its own file.
 *
 * ROM: 0x800BA7C4 (732 bytes)
 * ROM: 0x800BA46C (432 bytes)  gate_node_cross_find
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static s32 pp_gate_node_cross_find(s16 who, s16 route);
void pp_gate_cross_indices_update(s16 mode);

static s32 pp_gate_node_cross_find(s16 who, s16 route)
{
    PP_FRAME(_fp, 16);
    {
        s16 i;
        s16 prev;
        s16 side;
        s16 first;
        u32 r;
        first = 1;
        if (route >= LD(road_graph.branch_count))
            {
                return -1;
            }
        r = LD(road_graph.branches) + (u32)route * 16u * 1u;
        if (pp_ld_u8(r + 0 /*.type*/) == 2)
            {
                if (who == 0)
                    {
                        return 0;
                    }
                return -1;
            }
        pp_st_f32(_fp + 8 + 0 * 4u, pp_ld_f32(0x80151CE8u + (u32)who * 80u + 24 /*.dx*/));
        pp_st_f32(_fp + 8 + 1 * 4u, LD(checkpoints, who, normal[2]));
        for (i = 0; i < pp_ld_u16(r + 10 /*.num*/); i++)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, (f32)(s32)pp_ld_s16(pp_ld_u32(r + 12 /*.pts*/) + (u32)i * 6u + 0 /*.x*/) - pp_ld_f32(0x80151CE8u + (u32)who * 80u + 12 /*.x*/));
                pp_st_f32(_fp + 0 + 1 * 4u, (f32)(s32)pp_ld_s16(pp_ld_u32(r + 12 /*.pts*/) + (u32)i * 6u + 4 /*.z*/) - LD(checkpoints, who, pos[2]));
                if (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 0 + 1 * 4u) <= (f32)LD(checkpoints, who, radius2))
                    {
                        if (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 8 + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(_fp + 8 + 1 * 4u) < 0.0f)
                            {
                                side = -1;
                            }
                        else
                            {
                                side = 1;
                            }
                        if (first)
                            {
                                prev = side;
                                first = 0;
                            }
                        else
                            if (prev != side)
                                {
                                    return i;
                                }
                    }
            }
        return -1;
    }
}

void pp_gate_cross_indices_update(s16 mode)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        s32 j;
        s32 next;
        s32 done;
        s32 k;
        for (i = 0; i < LD(cp_hdr.count); i++)
            {
                pp_st_s16(_fp + 8 + 0 * 2u, pp_f2i_s16(pp_ld_f32(0x80151CE8u + (u32)i * 80u + 12 /*.x*/)));
                pp_st_s16(_fp + 8 + 1 * 2u, pp_f2i_s16(LD(checkpoints, i, pos[1])));
                pp_st_s16(_fp + 8 + 2 * 2u, pp_f2i_s16(LD(checkpoints, i, pos[2])));
                if (mode < 0)
                    {
                        for (j = 0; j < 20; j++)
                            {
                                if (j == 0)
                                    {
                                        pp_st_s16(0x80151CE8u + (u32)i * 80u + 46 /*.idx*/ + (u32)j * 2u, (s16)gate_road_cross_find((s16)i));
                                    }
                                else
                                    if (j >= 5)
                                        {
                                            pp_st_s16(0x80151CE8u + (u32)i * 80u + 46 /*.idx*/ + (u32)j * 2u, (s16)pp_gate_node_cross_find((s16)i, (s16)(j - 5)));
                                        }
                                    else
                                        {
                                            pp_st_s16(0x80151CE8u + (u32)i * 80u + 46 /*.idx*/ + (u32)j * 2u, (s16)gate_route_cross_find((s16)i, (s16)(j - 1)));
                                        }
                            }
                    }
                else
                    if (mode == 0)
                        {
                            pp_st_s16(0x80151CE8u + (u32)i * 80u + 46 /*.idx*/ + (u32)mode * 2u, (s16)gate_road_cross_find((s16)i));
                            for (j = 0; j < LD(road_graph.branch_count); j++)
                                {
                                    pp_st_s16(0x80151CE8u + (u32)i * 80u + 46 /*.idx*/ + (u32)(j + 5) * 2u, (s16)pp_gate_node_cross_find((s16)i, (s16)j));
                                }
                        }
                    else
                        {
                            pp_st_s16(0x80151CE8u + (u32)i * 80u + 46 /*.idx*/ + (u32)mode * 2u, (s16)gate_route_cross_find((s16)i, (s16)(mode - 1)));
                        }
            }
        ST(lap1_length, 0.0f);
        pp_st_f32(0x801543ACu, LD(lap1_length));
        done = 0;
        for (k = 0; k < LD(cp_hdr.count); k++)
            {
                if (k + 1 == LD(cp_hdr.count))
                    {
                        next = LD(cp_hdr.loop_checkpoint);
                    }
                else
                    {
                        next = k + 1;
                    }
                pp_st_f32(0x80151CE8u + (u32)k * 80u + 88 /*.len*/, rom_race_road_length((s32)pp_ld_s16(0x80151CE8u + (u32)k * 80u + 46 /*.idx*/ + 0 * 2u), (s32)pp_ld_s16(0x80151CE8u + (u32)next * 80u + 46 /*.idx*/ + 0 * 2u)));
                if (k > 0 && k == LD(cp_hdr.finish_checkpoint))
                    {
                        done = 1;
                    }
                if (!done)
                    {
                        ST(lap1_length, LD(lap1_length) + LD(checkpoints, k, seglen));
                    }
                if (k >= LD(cp_hdr.loop_checkpoint))
                    {
                        pp_st_f32(0x801543ACu, pp_ld_f32(0x801543ACu) + LD(checkpoints, k, seglen));
                    }
            }
    }
}

PPRet pp_thunk_gate_cross_indices_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gate_cross_indices_update((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_gate_cross_indices_update = { "gate_cross_indices_update", 0x800BA7C4u, "i", 'v', 32, pp_thunk_gate_cross_indices_update, 'g' };
