/*
 * render_view -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The view draw reads the scene's model, texture and palette lists, the node records and the frame block through typed pointers, and the image holds
 * the words the original read only. The entry opens the scene state (dc_render_glue.h n64_scene_open), takes the eye record by its address, runs the
 * function and closes the scene again (the frame block's and the lists' changes go to the image).
 */
#include "../tools/native/harness/n64_ser.h"
#include "dc_render_glue.h"

void render_view(s32 view, const View *eye);

static PPRet dc_thunk_render_view(const PPArg *a)
{
    PPRet r;
    N64Scene scene_state;
    const View *eye = (const View *)n64_map_host(a[1].v.i);

    memset(&r, 0, sizeof r);
    n64_scene_open(&scene_state);
    render_view((s32)a[0].v.i, eye);
    n64_scene_close(&scene_state);
    return r;
}
const PPPortInfo dc_info_render_view = { "render_view", 0x8009F058u, "ii", 'v', 32, dc_thunk_render_view, 'g' };
