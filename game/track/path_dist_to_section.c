/*
 * path_dist_to_section — distance from a path point to the next section boundary.
 *
 * Takes a mode, a section (80-byte track record at 0x80151CE8), a path and a
 * point. Mode 0 measures along the path's own point list, to the section's
 * first point for that path (adding the path's total when the point is past
 * it). A negative path measures along the lap, to the section's total (adding
 * the header total when the point is past it). Otherwise it measures to the
 * section's second point for that path when it is set, or adds the node's
 * length (descriptor +10) and recurses into the node's next.
 *
 * ROM: 0x800D2A74 (412 bytes)
 */
#include "pp_rt.h"

s32 pp_path_dist_to_section(s32 mode, s32 path, s32 point, s32 sec);

/* difficulty_select @ 0x800D2A74 */
s32 pp_path_dist_to_section(s32 mode, s32 path, s32 point, s32 sec)
{
    {
        if (mode == 0)
            {
                if (pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 48 /*TrackRecord.first*/ + (u32)path * 2u) < point)
                    {
                        return pp_ld_u16(0x8012E5E8u + (u32)path * 8u + 0 /*Count.total*/) - point + pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 48 /*TrackRecord.first*/ + (u32)path * 2u) - (sec >= pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*TrackRecord.anchor*/) ? (s32)pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*TrackRecord.anchor*/) * 80u + 48 /*TrackRecord.first*/ + (u32)path * 2u) : 0);
                    }
                return pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 48 /*TrackRecord.first*/ + (u32)path * 2u) - point;
            }
        if (path < 0)
            {
                if (pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 46 /*TrackRecord.total*/) < point)
                    {
                        return pp_ld_u16(0x801407F0u + 0 /*Header.total*/) - point + pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 46 /*TrackRecord.total*/) - (sec >= pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*TrackRecord.anchor*/) ? (s32)pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*TrackRecord.anchor*/) * 80u + 46 /*TrackRecord.total*/) : 0);
                    }
                return pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 46 /*TrackRecord.total*/) - point;
            }
        if (pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 56 /*TrackRecord.second*/ + (u32)path * 2u) >= 0 && pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 56 /*TrackRecord.second*/ + (u32)path * 2u) >= point)
            return pp_ld_s16(0x80151CE8u + (u32)sec * 80u + 56 /*TrackRecord.second*/ + (u32)path * 2u) - point;
        return pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*Header.nodes*/) + (u32)path * 16u + 10 /*Descriptor.delta*/) + pp_path_dist_to_section(mode, pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*Header.nodes*/) + (u32)path * 16u + 4 /*Descriptor.parent*/), pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*Header.nodes*/) + (u32)path * 16u + 6 /*Descriptor.end*/), sec) - point;
    }
}

PPRet pp_thunk_path_dist_to_section(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_path_dist_to_section((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_path_dist_to_section = { "path_dist_to_section", 0x800D2A74u, "iiii", 'i', 32, pp_thunk_path_dist_to_section, 'g' };
