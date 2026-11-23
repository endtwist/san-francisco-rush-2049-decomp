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
#include "native/types.h"
void scene_node_show(s32 node, s32 mode, u32 views);
void scene_node_hide(s32 node, s32 mode, u32 views);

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
