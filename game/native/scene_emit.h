/*
 * scene_emit.h -- the span of the main display list the per-view scene draws wrote in a frame.
 *
 * ui_frame_draw (frontend/ui_frame_draw.c) draws each view's scene with render_view; it records where the main display list cursor stood before the first
 * view's scene and after the latest one. The frame builder of the Mac bridge (render/rdl_live.c) reads the span after the draw step: the commands in it
 * are what the object identity of the renderer (rdl_emit_objmap) is made from. The builder clears the view count before the draw step.
 */
#ifndef NATIVE_SCENE_EMIT_H
#define NATIVE_SCENE_EMIT_H
#include "native/types.h"

extern GfxCmd *scene_emit_first;   /* gfxp before the first view's scene of the frame */
extern GfxCmd *scene_emit_last;    /* gfxp after the latest view's scene */
extern s32 scene_emit_views;       /* views whose scene was drawn since the builder cleared it */

#endif
