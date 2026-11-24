/*
 * scene_node_create_for_views -- thin wrapper that creates a scene node and returns its handle.
 *
 * Calls scene_node_create(arg0, arg1, (s16)arg3, ((arg2 << 8) ^ 0xF00) | arg4) and returns the result. The only caller is the car-select stat bar
 * code, which uses the returned handle as the bars' header object.
 *
 * ROM: 0x800AB70C
 */
#include "native/types.h"
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c */

s32 scene_node_create_for_views(s32 parent, Xform *model, s16 view, s32 mask, s32 flags);

s32 scene_node_create_for_views(s32 parent, Xform *model, s16 view, s32 mask, s32 flags)
{
    s16 mask16 = (s16)mask;

    return scene_node_create(parent, model, (s32)mask16, ((view << 8) ^ 3840) | flags);
}
