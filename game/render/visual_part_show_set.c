/*
 * visual_part_show_set — shows or hides one part of a visual record.
 *
 * Shows or hides one part of a visual record (the s16 at +6 is its scene node).
 * With part < 0 it shows or hides the whole visual, as visual_show_set. Otherwise
 * it calls scene_node_show (mode 0) or scene_node_hide (mode 1) with the mask
 * 1 << part. Returns `show`.
 *
 * ROM: 0x8008D8D8 (100 bytes)
 */
#include "pp_rt.h"

static s32 pp_visual_show_set(s32 show, u32 v);
s32 pp_visual_part_show_set(u32 v, s32 show, s32 part);

/* visual_show_set: show or hide the whole visual (ROM 0x8008B26C, 72 bytes). */
static
s32 pp_visual_show_set(s32 show, u32 v)
{
    {
        if (show)
            pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s16(v + 6 /*Visual.object*/)), pp_ai(0), pp_ai(15));
        else
            pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(v + 6 /*Visual.object*/)), pp_ai(1), pp_ai(15));
        return show;
    }
}

s32 pp_visual_part_show_set(u32 v, s32 show, s32 part)
{
    {
        if (part < 0)
            return pp_visual_show_set(show, v);
        if (show)
            pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s16(v + 6 /*Visual.object*/)), pp_ai(0), pp_ai((u32)(1 << (part & 31))));
        else
            pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s16(v + 6 /*Visual.object*/)), pp_ai(1), pp_ai((u32)(1 << (part & 31))));
        return show;
    }
}

PPRet pp_thunk_visual_part_show_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_visual_part_show_set(a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_visual_part_show_set = { "visual_part_show_set", 0x8008D8D8u, "iii", 'i', 32, pp_thunk_visual_part_show_set, 'g' };
