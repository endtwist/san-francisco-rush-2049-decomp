/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : matrix_scale_apply
 *   ROM addr : 0x8008D8D8   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/codex_visual_tire_module_20261002/visibility_wrappers.c (byte-matched; lock src/blob/groups/codex_visual_tire_module_20261002/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/visual_part_show_set.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_visual_show_set(s32 show, u32 v);
s32 pp_visual_part_show_set(u32 v, s32 show, s32 part);

static /* model_bounds_calc @ 0x8008B26C: mechanically ported by port.py */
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

/* matrix_scale_apply @ 0x8008D8D8: mechanically ported by port.py */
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
