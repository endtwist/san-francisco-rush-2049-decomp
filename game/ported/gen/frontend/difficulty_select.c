/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : difficulty_select
 *   ROM addr : 0x800D2A74   size: 412 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/difficulty_select.c (byte-matched; lock src/blob/difficulty_select.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/difficulty_select.c (see docs/058). */
#include "pp_rt.h"

s32 pp_difficulty_select(s32 mode, s32 path, s32 point, s32 sec);

/* difficulty_select @ 0x800D2A74: mechanically ported by port.py */
s32 pp_difficulty_select(s32 mode, s32 path, s32 point, s32 sec)
{
    {
        if ((mode == 0))
            {
                if ((((s32)(pp_ld_s16((((0x80151CE8u + (u32)(sec) * 80u) + 48 /*TrackRecord.first*/) + (u32)(path) * 2u)))) < point))
                    {
                        return (((((s32)(pp_ld_u16(((0x8012E5E8u + (u32)(path) * 8u) + 0 /*Count.total*/)))) - point) + ((s32)(pp_ld_s16((((0x80151CE8u + (u32)(sec) * 80u) + 48 /*TrackRecord.first*/) + (u32)(path) * 2u))))) - ((((sec >= ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/)))))) ? ((s32)(pp_ld_s16((((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/))) * 80u) + 48 /*TrackRecord.first*/) + (u32)(path) * 2u)))) : 0)));
                    }
                return (((s32)(pp_ld_s16((((0x80151CE8u + (u32)(sec) * 80u) + 48 /*TrackRecord.first*/) + (u32)(path) * 2u)))) - point);
            }
        if ((path < 0))
            {
                if ((((s32)(pp_ld_s16(((0x80151CE8u + (u32)(sec) * 80u) + 46 /*TrackRecord.total*/)))) < point))
                    {
                        return (((((s32)(pp_ld_u16((0x801407F0u + 0 /*Header.total*/)))) - point) + ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(sec) * 80u) + 46 /*TrackRecord.total*/))))) - ((((sec >= ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/)))))) ? ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*TrackRecord.anchor*/))) * 80u) + 46 /*TrackRecord.total*/)))) : 0)));
                    }
                return (((s32)(pp_ld_s16(((0x80151CE8u + (u32)(sec) * 80u) + 46 /*TrackRecord.total*/)))) - point);
            }
        if (((((s32)(pp_ld_s16((((0x80151CE8u + (u32)(sec) * 80u) + 56 /*TrackRecord.second*/) + (u32)(path) * 2u)))) >= 0) && (((s32)(pp_ld_s16((((0x80151CE8u + (u32)(sec) * 80u) + 56 /*TrackRecord.second*/) + (u32)(path) * 2u)))) >= point)))
            return (((s32)(pp_ld_s16((((0x80151CE8u + (u32)(sec) * 80u) + 56 /*TrackRecord.second*/) + (u32)(path) * 2u)))) - point);
        return ((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(path) * 16u) + 10 /*Descriptor.delta*/)))) + pp_difficulty_select(mode, ((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(path) * 16u) + 4 /*Descriptor.parent*/)))), ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*Header.nodes*/)) + (u32)(path) * 16u) + 6 /*Descriptor.end*/)))), sec)) - point);
    }
}

PPRet pp_thunk_difficulty_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_difficulty_select((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_difficulty_select = { "difficulty_select", 0x800D2A74u, "iiii", 'i', 32, pp_thunk_difficulty_select, 'g' };
