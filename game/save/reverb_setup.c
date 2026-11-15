/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : reverb_setup
 *   ROM addr : 0x800B4B94   size: 528 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_reverb_setup/reverb.c (byte-matched; lock src/blob/groups/frontier_reverb_setup/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/reverb_setup.c (see docs/058). */
#include "pp_rt.h"

static s8 pp_func_800B4AE8(u32 owner, u8 selector);
static s8 pp_func_800B4AF0(u32 owner, u8 selector);
static s8 pp_func_800B4AF8(u32 owner, u8 selector);
static s8 pp_func_800B4B00(u32 owner, u8 selector, s32 mode);
s32 pp_reverb_setup(u32 owner, u8 selector);

static /* func_800B4AE8 @ 0x800B4AE8: mechanically ported by port.py */
s8 pp_func_800B4AE8(u32 owner, u8 selector)
{
    {
        u32 fields = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((owner + 0 /*Owner.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.fields*/)));
        switch (((s32)(selector)))
            {
                case 23:
                    return pp_ld_s8(((fields + 100 /*Fields.primary*/) + (u32)(0) * 1u));
                case 28:
                    return pp_ld_s8(((fields + 100 /*Fields.primary*/) + (u32)(1) * 1u));
                case 29:
                    return pp_ld_s8(((fields + 100 /*Fields.primary*/) + (u32)(2) * 1u));
                case 30:
                    return pp_ld_s8(((fields + 100 /*Fields.primary*/) + (u32)(3) * 1u));
                case 37:
                    return pp_ld_s8(((fields + 100 /*Fields.primary*/) + (u32)(4) * 1u));
                case 38:
                    return pp_ld_s8(((fields + 100 /*Fields.primary*/) + (u32)(5) * 1u));
                case 39:
                    return pp_ld_s8(((fields + 100 /*Fields.primary*/) + (u32)(6) * 1u));
                case 40:
                    return pp_ld_s8(((fields + 100 /*Fields.primary*/) + (u32)(7) * 1u));
                default:
                    return ((s8)(0));
            }
    }
}

static /* func_800B4AF0 @ 0x800B4AF0: mechanically ported by port.py */
s8 pp_func_800B4AF0(u32 owner, u8 selector)
{
    {
        u32 fields = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((owner + 0 /*Owner.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.fields*/)));
        switch (((s32)(selector)))
            {
                case 23:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(0) * 1u));
                case 28:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(1) * 1u));
                case 29:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(2) * 1u));
                case 30:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(3) * 1u));
                case 32:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(4) * 1u));
                case 33:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(5) * 1u));
                case 34:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(6) * 1u));
                case 35:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(7) * 1u));
                case 36:
                    return pp_ld_s8(((fields + 116 /*Fields.secondary*/) + (u32)(8) * 1u));
                default:
                    return ((s8)(0));
            }
    }
}

static /* func_800B4AF8 @ 0x800B4AF8: mechanically ported by port.py */
s8 pp_func_800B4AF8(u32 owner, u8 selector)
{
    {
        u32 fields = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((owner + 0 /*Owner.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.fields*/)));
        switch (((s32)(selector)))
            {
                case 23:
                    return pp_ld_s8(((fields + 136 /*Fields.fallback*/) + (u32)(0) * 1u));
                case 28:
                    return pp_ld_s8(((fields + 136 /*Fields.fallback*/) + (u32)(1) * 1u));
                case 29:
                    return pp_ld_s8(((fields + 136 /*Fields.fallback*/) + (u32)(2) * 1u));
                case 30:
                    return pp_ld_s8(((fields + 136 /*Fields.fallback*/) + (u32)(3) * 1u));
                default:
                    return ((s8)(0));
            }
    }
}

static /* func_800B4B00 @ 0x800B4B00: mechanically ported by port.py */
s8 pp_func_800B4B00(u32 owner, u8 selector, s32 mode)
{
    {
        u32 fields = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((owner + 0 /*Owner.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.fields*/)));
        switch (((s32)(selector)))
            {
                case 21:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(0) * 1u));
                case 22:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(1) * 1u));
                case 23:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(2) * 1u));
                case 24:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(3) * 1u));
                case 26:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(4) * 1u));
                case 27:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(5) * 1u));
                case 28:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(6) * 1u));
                case 29:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(7) * 1u));
                case 30:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(8) * 1u));
                case 31:
                    return pp_ld_s8(((fields + 80 /*Fields.modeA*/) + (u32)(9) * 1u));
                default:
                    return ((s8)(0));
            }
    }
}

/* reverb_setup @ 0x800B4B94: mechanically ported by port.py */
s32 pp_reverb_setup(u32 owner, u8 selector)
{
    {
        s32 mode;
        if ((((s32)(selector)) < 21))
            {
                return ((s32)(pp_ld_s8(((pp_ld_u32((pp_ld_u32((pp_ld_u32((owner + 0 /*Owner.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.fields*/)) + 32 /*Fields.normal*/) + (u32)(selector) * 1u))));
            }
        (mode = (s32)(((s32)(pp_ld_s8(0x8014978Cu)))));
        if (((mode >= 0) && (mode < 6)))
            {
                return ((s32)(pp_func_800B4B00(owner, selector, mode)));
            }
        if (((mode >= 19) && (mode < 25)))
            {
                return ((s32)(pp_func_800B4B00(owner, selector, mode)));
            }
        if (((mode >= 6) && (mode < 14)))
            {
                return ((s32)(pp_func_800B4AE8(owner, selector)));
            }
        if (((mode >= 14) && (mode < 18)))
            {
                return ((s32)(pp_func_800B4AF0(owner, selector)));
            }
        return ((s32)(pp_func_800B4AF8(owner, selector)));
    }
}

PPRet pp_thunk_reverb_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_reverb_setup((u32)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_reverb_setup = { "reverb_setup", 0x800B4B94u, "ii", 'i', 32, pp_thunk_reverb_setup, 'g' };
