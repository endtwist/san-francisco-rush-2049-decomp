/*
 * profile_track_option_get — reads one per-track option from the +80 table.
 *
 * Arguments are a profile handle, an option selector and a mode (unused). The
 * selectors 21-24 and 26-31 read the signed bytes at profile data +80 through +89
 * in order; any other selector gives 0.
 *
 * ROM: 0x800B4B00 (148 bytes)
 */
#include "pp_rt.h"

s8 pp_profile_track_option_get(u32 owner, u8 selector, s32 mode);

s8 pp_profile_track_option_get(u32 owner, u8 selector, s32 mode)
{
    {
        u32 fields = pp_ld_u32(pp_ld_u32(pp_ld_u32(owner + 0 /*Owner.object*/) + 44 /*Object.resource*/) + 0 /*Resource.fields*/);
        switch ((s32)selector)
            {
                case 21:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 0 * 1u);
                case 22:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 1 * 1u);
                case 23:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 2 * 1u);
                case 24:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 3 * 1u);
                case 26:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 4 * 1u);
                case 27:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 5 * 1u);
                case 28:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 6 * 1u);
                case 29:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 7 * 1u);
                case 30:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 8 * 1u);
                case 31:
                    return pp_ld_s8(fields + 80 /*Fields.modeA*/ + 9 * 1u);
                default:
                    return 0;
            }
    }
}

PPRet pp_thunk_profile_track_option_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_profile_track_option_get(a[0].v.i, (u8)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_profile_track_option_get = { "profile_track_option_get", 0x800B4B00u, "iii", 'i', 8, pp_thunk_profile_track_option_get, 'g' };
