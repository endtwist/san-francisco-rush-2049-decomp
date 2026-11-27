/*
 * scene_walk -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The walk reads the scene's model, texture and palette lists, the node records and the frame block through typed pointers, and the image holds the
 * words the original read only. The entry opens the scene state (nat_scene_open: host objects behind the pointers of the nodes, the frame block, the
 * lists sized by what the nodes name), takes the display-list cursor as the renderer's own word or as a cell of the caller's frame, and closes the
 * scene again (the frame block's changes go to the image) after the call.
 */
#include "../tools/native/harness/nat_ser.h"
#include "dc_render_glue.h"

s32 scene_walk(GfxCmd **gp, const ModelRec *parent, ModelRec *node, s32 view, s32 count, s32 more_in, s32 flags6, const NlPalette *pal);

static PPRet dc_thunk_scene_walk(const PPArg *a)
{
    PPRet r;
    NatScene scene;
    GfxCmd *local = NULL;
    GfxCmd **gp;
    NlPalette pal;
    ModelRec *parent = a[1].v.i != 0 ? (ModelRec *)nat_map_host(a[1].v.i) : NULL;
    ModelRec *node = (ModelRec *)nat_map_host(a[2].v.i);

    memset(&r, 0, sizeof r);
    nat_scene_open(&scene);
    gp = nat_scene_cursor(a[0].v.i, &local);
    if (a[7].v.i != 0)
        nat_glue_palette(&pal, a[7].v.i);
    r.i = (u32)scene_walk(gp, parent, node, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i, a[7].v.i != 0 ? &pal : NULL);
    nat_scene_cursor_close(a[0].v.i, &local);
    nat_scene_close(&scene);
    return r;
}
const PPPortInfo dc_info_scene_walk = { "scene_walk", 0x8009DD88u, "iiiiiiii", 'i', 32, dc_thunk_scene_walk, 'g' };
