/*
 * path_pos_advance — moves a track position forward along the road nodes.
 *
 * Takes a mode, a node (segment), a distance within it, the increment and two
 * output pointers. With mode 0 or a negative segment the increment is just
 * added. Mode non-zero then wraps the distance by the header total (0x801407F0)
 * adjusted by the anchor record, mode 0 by the per-node count total
 * (0x8012E5E8). Otherwise, if the distance stays below the node's length
 * (descriptor +10) it is kept in the same node, else the function recurses into
 * the node's parent (descriptor +4) with the remainder.
 *
 * ROM: 0x800D2928 (332 bytes)
 */
#include "pp_rt.h"

void pp_path_pos_advance(s32 mode, s32 segment, s32 distance, s32 increment, u32 out_segment, u32 out_distance);

/* lap_count_select @ 0x800D2928 */
void pp_path_pos_advance(s32 mode, s32 segment, s32 distance, s32 increment, u32 out_segment, u32 out_distance)
{
    {
        if (mode == 0 || segment < 0)
            {
                pp_st_s32(out_segment, segment);
                pp_st_s32(out_distance, distance + increment);
                if (mode)
                    {
                        while (pp_ld_s32(out_distance) >= pp_ld_u16(0x801407F0u + 0 /*Header.total*/))
                            pp_st_s32(out_distance, pp_ld_s32(out_distance) + pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*TrackRecord.anchor*/) * 80u + 46 /*TrackRecord.total*/) - pp_ld_u16(0x801407F0u + 0 /*Header.total*/));
                    }
                else
                    {
                        while (pp_ld_s32(out_distance) >= pp_ld_u16(0x8012E5E8u + (u32)segment * 8u + 0 /*Count.total*/))
                            pp_st_s32(out_distance, pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*TrackRecord.anchor*/) * 80u + 48 /*TrackRecord.first*/ + (u32)segment * 2u) + pp_ld_s32(out_distance) - pp_ld_u16(0x8012E5E8u + (u32)segment * 8u + 0 /*Count.total*/));
                    }
            }
        else
            if (distance + increment < pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*Header.nodes*/) + (u32)segment * 16u + 10 /*Descriptor.delta*/))
                {
                    pp_st_s32(out_segment, segment);
                    pp_st_s32(out_distance, distance + increment);
                }
            else
                {
                    pp_path_pos_advance(mode, pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*Header.nodes*/) + (u32)segment * 16u + 4 /*Descriptor.parent*/), pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*Header.nodes*/) + (u32)segment * 16u + 6 /*Descriptor.end*/), increment - pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*Header.nodes*/) + (u32)segment * 16u + 10 /*Descriptor.delta*/) + distance, out_segment, out_distance);
                }
    }
}

PPRet pp_thunk_path_pos_advance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_path_pos_advance((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, a[4].v.i, a[5].v.i);
    return r;
}
const PPPortInfo pp_info_path_pos_advance = { "path_pos_advance", 0x800D2928u, "iiiiii", 'v', 32, pp_thunk_path_pos_advance, 'g' };
