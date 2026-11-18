/*
 * profile_option_get — reads one option value from a profile.
 *
 * Arguments are a profile handle and an option selector. Selectors below 21 are
 * general options, read from profile data +32 + selector. Selectors 21 and up are
 * per-track options, whose location depends on the track index at 0x8014978C:
 * indexes 0-5 and 19-24 read the 10-byte table at +80 (selectors 21-31, with
 * gaps), 6-13 the table at +100 (selectors 23, 28-30, 37-40), 14-17 the table at
 * +116 (selectors 23, 28-30, 32-36) and anything else the table at +136
 * (selectors 23, 28-30). An unknown selector gives 0.
 * The four table readers are private helpers, one per table.
 *
 * ROM: 0x800B4B94 (528 bytes)
 * ROM: 0x800B4B00 (148 bytes)  profile_track_option_get
 */
#include "pp_rt.h"
#include "state.h"

static s8 pp_profile_option_primary_get(u32 owner, u8 selector);
static s8 pp_profile_option_secondary_get(u32 owner, u8 selector);
static s8 pp_profile_option_fallback_get(u32 owner, u8 selector);
static s8 pp_profile_track_option_get(u32 owner, u8 selector, s32 mode);
s32 pp_profile_option_get(u32 owner, u8 selector);

static
s8 pp_profile_option_primary_get(u32 owner, u8 selector)
{
    {
        u32 fields = pp_ld_u32(pp_ld_u32(pp_ld_u32(owner + 0 /*Owner.object*/) + 44 /*Object.resource*/) + 0 /*Resource.fields*/);
        switch ((s32)selector)
            {
                case 23:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 0 * 1u);
                case 28:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 1 * 1u);
                case 29:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 2 * 1u);
                case 30:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 3 * 1u);
                case 37:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 4 * 1u);
                case 38:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 5 * 1u);
                case 39:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 6 * 1u);
                case 40:
                    return pp_ld_s8(fields + 100 /*Fields.primary*/ + 7 * 1u);
                default:
                    return 0;
            }
    }
}

static
s8 pp_profile_option_secondary_get(u32 owner, u8 selector)
{
    {
        u32 fields = pp_ld_u32(pp_ld_u32(pp_ld_u32(owner + 0 /*Owner.object*/) + 44 /*Object.resource*/) + 0 /*Resource.fields*/);
        switch ((s32)selector)
            {
                case 23:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 0 * 1u);
                case 28:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 1 * 1u);
                case 29:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 2 * 1u);
                case 30:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 3 * 1u);
                case 32:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 4 * 1u);
                case 33:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 5 * 1u);
                case 34:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 6 * 1u);
                case 35:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 7 * 1u);
                case 36:
                    return pp_ld_s8(fields + 116 /*Fields.secondary*/ + 8 * 1u);
                default:
                    return 0;
            }
    }
}

static
s8 pp_profile_option_fallback_get(u32 owner, u8 selector)
{
    {
        u32 fields = pp_ld_u32(pp_ld_u32(pp_ld_u32(owner + 0 /*Owner.object*/) + 44 /*Object.resource*/) + 0 /*Resource.fields*/);
        switch ((s32)selector)
            {
                case 23:
                    return pp_ld_s8(fields + 136 /*Fields.fallback*/ + 0 * 1u);
                case 28:
                    return pp_ld_s8(fields + 136 /*Fields.fallback*/ + 1 * 1u);
                case 29:
                    return pp_ld_s8(fields + 136 /*Fields.fallback*/ + 2 * 1u);
                case 30:
                    return pp_ld_s8(fields + 136 /*Fields.fallback*/ + 3 * 1u);
                default:
                    return 0;
            }
    }
}

static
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

s32 pp_profile_option_get(u32 owner, u8 selector)
{
    {
        s32 mode;
        if (selector < 21)
            {
                return pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(owner + 0 /*Owner.object*/) + 44 /*Object.resource*/) + 0 /*Resource.fields*/) + 32 /*Fields.normal*/ + selector * 1u);
            }
        mode = LD(g_track_index);
        if (mode >= 0 && mode < 6)
            {
                return pp_profile_track_option_get(owner, selector, mode);
            }
        if (mode >= 19 && mode < 25)
            {
                return pp_profile_track_option_get(owner, selector, mode);
            }
        if (mode >= 6 && mode < 14)
            {
                return pp_profile_option_primary_get(owner, selector);
            }
        if (mode >= 14 && mode < 18)
            {
                return pp_profile_option_secondary_get(owner, selector);
            }
        return pp_profile_option_fallback_get(owner, selector);
    }
}

PPRet pp_thunk_profile_option_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_profile_option_get(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_option_get = { "profile_option_get", 0x800B4B94u, "ii", 'i', 32, pp_thunk_profile_option_get, 'g' };
