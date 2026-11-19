/*
 * visual_part_show_set — shows or hides one part of a visual record.
 *
 * Shows or hides one part of a visual record (the s16 at +6 is its scene node).
 * With part < 0 it shows or hides the whole visual, as visual_show_set. Otherwise
 * it calls scene_node_show (mode 0) or scene_node_hide (mode 1) with the mask
 * 1 << part. Returns `show`.
 *
 * Native: the visual record is a sub-record of a CarData that the model holds only as members (the s16 at +6 is CarData's
 * unk_1A6_vj_unk_1A6 of the car it lies in), so the function takes the pointer to its scene-node handle, the one member it reads.
 *
 * ROM: 0x8008D8D8 (100 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef visual_part_show_set   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/types.h"
#include "native/nat.h"

static s32 visual_whole_show_set(s32 show, const s16 *object);
s32 visual_part_show_set(const s16 *object, s32 show, s32 part);

/* visual_show_set (renamed: rom_calls.h has the macro): show or hide the whole visual (ROM 0x8008B26C, 72 bytes). */
static s32 visual_whole_show_set(s32 show, const s16 *object)
{
    if (show)
        scene_node_show(*object, 0, 15);
    else
        scene_node_hide(*object, 1, 15);
    return show;
}

/* visual_part_show_set @ 0x8008D8D8 */
s32 visual_part_show_set(const s16 *object, s32 show, s32 part)
{
    if (part < 0)
        return visual_whole_show_set(show, object);
    if (show)
        scene_node_show(*object, 0, 1 << (part & 31));
    else
        scene_node_hide(*object, 1, 1 << (part & 31));
    return show;
}

PPRet pp_thunk_visual_part_show_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the visual record is a sub-record of a CarData (game_car); the function reads only its scene-node handle, the s16 at +6 */
    r.i = (u32)visual_part_show_set((const s16 *)nat_map_host(a[0].v.i + 6), (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_visual_part_show_set = { "visual_part_show_set", 0x8008D8D8u, "iii", 'i', 32, pp_thunk_visual_part_show_set, 'g' };
