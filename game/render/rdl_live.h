/*
 * rdl_live — builds one frame's graphics task by running the game's own frame code.
 *
 * The ROM builds every frame's F3DEX2 task in four steps:
 *   begin  gfx_frame_begin  gfx thread on a VI event: main-DL header (segment 6,
 *                      static init DLs, z clear, colour clear, scissor/viewport
 *                      split per layout) + 2D/HUD list begin
 *   prep   view_records_update  game thread: per-view camera finalise (views blocks
 *                      the scene reads), HUD elements + text into the 2D list
 *   draw   ui_frame_draw  game thread, arg 0: lights, per-view scene
 *                      (render_view -> scene_walk -> scene_node_model_draw), RDP reset,
 *                      HUD sprite list input_buffer into the 2D list
 *   end    frame_task_submit  gfx thread on message 2750: text console text_cmd_queue_replay,
 *                      2D-list close ui_dl_end, G_DL(2D) + FULLSYNC + ENDDL,
 *                      OSTask fill at 0x80156BF0 + 128*idx, submit
 * All four (and their callees) are native functions of the production library; this
 * unit only sequences them, as the two ROM threads do, and reports the task. It needs
 * the runtime (pp_rt) at link time and is therefore NOT part of librender.a (which
 * stays runtime-free).
 *
 * ROM: none (C helper)
 */
#ifndef RDL_LIVE_H
#define RDL_LIVE_H
#include <stdint.h>
#include "rdl.h"

#define RDL_LIVE_BEGIN 1u
#define RDL_LIVE_DRAW  2u   /* prep view_records_update + draw ui_frame_draw(0) */
#define RDL_LIVE_END   4u
#define RDL_LIVE_ALL   7u

typedef struct {
    int      idx;            /* frame buffer index used (frameidx at begin)  */
    uint32_t task;           /* OSTask address (0x80156BF0 + 128*idx)          */
    uint32_t dl, dl_end;     /* main DL [dl, dl_end)                            */
    uint32_t dl2, dl2_end;   /* 2D/HUD list [dl2, dl2_end) (0 when none)        */
    uint32_t emit_a, emit_b; /* main-DL cursor before/after the per-view scene  */
    long     stub_calls;     /* loud-stub calls during this build               */
    int      nstubs;         /* distinct stub addresses                         */
    uint32_t stub_addr[16];
    long     stub_count[16];
    int      fault;          /* a port faulted (bad N64 pointer); build aborted */
    char     fault_msg[200];
    uint32_t dl2_buf_end;    /* end of the 2D/HUD list's buffer (dl2 + 19200), 0 none:
                                the HUD range for draw-time interpolation */
} RdlLiveFrame;

/* Run the selected steps (RDL_LIVE_*) on the native state. The scene step brackets
 * render_view (ui_frame_draw records the span, nat_scene_emit.h) so emit_a/emit_b give
 * the emission-identity range (rdl_emit_objmap). Returns 0 on success, -1 on fault. */
int rdl_live_build(unsigned steps, RdlLiveFrame *out);

/* The draw-driver object identity of the track scene, made from the typed native state: every model of the scene nodes (models[]) with the
 * display list of each of its levels (model_tabs[].ptr[i].level[k].dl). Entry k names "a G_DL into `stream` draws level `lod` of the model at
 * `record`" (the N64 address words the display lists carry). First record wins for a stream. Writes up to `cap` entries, returns the count;
 * the frame recording passes it as RdlParams.objmap. */
uint32_t rdl_live_track_objmap(RdlObjMapEntry *out, uint32_t cap);

#endif
