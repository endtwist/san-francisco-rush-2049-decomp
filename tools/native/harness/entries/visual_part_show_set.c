/*
 * visual_part_show_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original takes the visual record (CarData_x) and reads its scene-node handle, the s16 at +6 (c6757b7a game/runtime/records.h
 * rec_CarData_x.object); the native function takes the pointer to that handle. The entry hands it the halfword 6 bytes into the argument.
 */
#define VISUAL_OBJECT_OFFSET 6u         /* the scene-node handle inside a visual record */

s32 visual_part_show_set(const s16 *object, s32 show, s32 part);

static PPRet dc_thunk_visual_part_show_set(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    dc_begin();
    dc_want(a[0].v.i != 0 ? a[0].v.i + VISUAL_OBJECT_OFFSET : 0, 2, 1, 0, -1);
    dc_commit();
    r.i = (u32)visual_part_show_set((const s16 *)dc_get(0), (s32)a[1].v.i, (s32)a[2].v.i);
    dc_end();
    return r;
}
const PPPortInfo dc_info_visual_part_show_set = { "visual_part_show_set", 0x8008D8D8u, "iii", 'i', 32, dc_thunk_visual_part_show_set, 'g' };
