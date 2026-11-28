/*
 * visual_show_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The second argument is the address of a visual record; the function reads the halfword at +6 of it, the node handle.
 */
#include "../tools/native/harness/n64_ser.h"
#include "../tools/native/harness/n64_thunk.h"

s32 pp_visual_show_set(s32 flag, const s16 *object);

static PPRet dc_thunk_pp_visual_show_set(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    r.i = (u32)pp_visual_show_set((s32)a[0].v.i, (const s16 *)n64_map_host(a[1].v.i + 6));
    return r;
}
const PPPortInfo dc_info_pp_visual_show_set = { "visual_show_set", 0x8008B26Cu, "ii", 'i', 32, dc_thunk_pp_visual_show_set, 'g' };
