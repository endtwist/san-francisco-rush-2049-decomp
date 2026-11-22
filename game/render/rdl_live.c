/*
 * rdl_live — builds one frame's graphics task (begin, prep/draw, end) from the native frame functions.
 *
 * rdl_live_build() calls the frame functions in the order the two ROM threads do (gfx_frame_begin, view_records_update and ui_frame_draw, frame_task_submit)
 * and reports the main display list, the 2D/HUD list, the OSTask and the range emitted by the per-view scene calls (ui_frame_draw records that span in
 * nat_scene_emit.h). A fault in a native function (pp_fault: a bad pointer) aborts the build and is reported in the result.
 * The validation that compared the bytes written with a ROM dump (rdl_live_check) is tools/render/rdl_live_check.c: it needs a state loaded from a dump.
 *
 * ROM: none (C helper)
 */
#include "rdl_live.h"
#include "../runtime/pp_rt.h"   /* the runtime (also builds under game/Makefile: -I gamecore -I core) */

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_scene_emit.h"

extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

#define GFX2_CMDS    2400u         /* commands of one of the two 2D/HUD list buffers (19200 bytes)       */
#define DL_OFFSET    40128u        /* main DL = frame base + 0x9CC0 (matrix pool below)   */
#define TASK_OFFSET  16u           /* the OSTask starts this far into the frame record    */

void pp_gfx_frame_begin(void);
void pp_view_records_update(void);
void ui_frame_draw(s32 arg0);
void frame_task_submit(void);

static void collect_stubs(RdlLiveFrame *o)
{
    static u32 addr[256];
    static long cnt[256];
    static const char *lab[256];
    int n = pp_stub_frame_stats(addr, cnt, lab, 256);   /* this frame's window; totals stay cumulative */
    o->nstubs = 0;
    o->stub_calls = 0;
    for (int i = 0; i < n; i++) {
        o->stub_calls += cnt[i];
        if (o->nstubs < 16) { o->stub_addr[o->nstubs] = addr[i]; o->stub_count[o->nstubs] = cnt[i]; o->nstubs++; }
    }
}

/* the N64 address of a command of the display lists the frame builds (the lists are native command arrays) */
static uint32_t cmd_n64(const GfxCmd *c) { return c ? nat_map_n64(c) : 0; }

int rdl_live_build(unsigned steps, RdlLiveFrame *o)
{
    memset(o, 0, sizeof *o);
    pp_rt_init();
    o->idx = frameidx & 1;
    taskrec_t *record = &taskrec[NAT_IDX(o->idx, 2)];
    o->task = nat_map_n64(record) + TASK_OFFSET;
    pp_stub_frame_mark();   /* per-frame window only: never resets the process totals */

    scene_emit_views = 0;
    scene_emit_first = NULL;
    scene_emit_last = NULL;

    jmp_buf jb, *saved_jb = pp_fault_jmp;
    pp_fault_jmp = &jb;
    if (setjmp(jb) == 0) {
        if (steps & RDL_LIVE_BEGIN)
            pp_gfx_frame_begin();
        o->dl = record->commands + DL_OFFSET;
        o->dl2 = gfx2p ? nat_map_n64(&dl_buffers[(u32)NAT_IDX(ui_dl_index, 2) * GFX2_CMDS]) : 0;
        o->dl2_buf_end = o->dl2 ? o->dl2 + GFX2_CMDS * 8u : 0;
        if (steps & RDL_LIVE_DRAW) {
            pp_view_records_update();
            ui_frame_draw(0);
        }
        if (gfx2p)
            o->dl2_end = cmd_n64(gfx2p);
        if (steps & RDL_LIVE_END) {
            frame_task_submit();
            /* the OSTask's data pointer and size: the words at +48 and +52 of the task (frame_task_submit's task_word: data_size[3], data_size[4]) */
            o->dl_end = record->data_size[3] + record->data_size[4];
        } else {
            o->dl_end = cmd_n64(gfxp);
        }
    } else {
        pp_port_reset();
        o->fault = 1;
        snprintf(o->fault_msg, sizeof o->fault_msg, "%s", pp_fault_msg);
    }
    pp_fault_jmp = saved_jb;
    o->emit_a = cmd_n64(scene_emit_first);
    o->emit_b = cmd_n64(scene_emit_last);
    collect_stubs(o);
    return o->fault ? -1 : 0;
}
