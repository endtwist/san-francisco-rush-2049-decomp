/*
 * hw_subframe_process — MusyX hardware layer: produces one subframe for AI
 * buffer `index`.
 *
 * When the engine is running (snd_engine.initialized), counts down the subframes per
 * tick (hw.subframes_left, reloaded from hw.subframes_per_frame); on reaching 0 it runs the
 * sequencer (seqHandle) and the synth (synth_update). It then builds the
 * subframe into that AI buffer with hw_subframe_build. Always returns 1.
 *
 * ROM: 0x80013D70 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
void pp_seqHandle(void);
void pp_synth_update(void);
void pp_hw_subframe_build(u32 output, u16 samples);

s32 pp_hw_subframe_process(u16 index, u16 count);

/* hw_subframe_process @ 0x80013D70: hw.subframes_left counts the subframes to the next tick of the sequencer and the synth, hw.subframes_per_frame
 * reloads it; the subframe is built into AI ring buffer `index` (ai_buffers[index], an address word of the audio output buffer). */
s32 pp_hw_subframe_process(u16 index, u16 count)
{
    if (snd_engine.initialized != 0) {
        hw.subframes_left = hw.subframes_left - 1;
        if (hw.subframes_left == 0) {
            hw.subframes_left = hw.subframes_per_frame;
            pp_seqHandle();
            pp_synth_update();
        }
    }
    pp_hw_subframe_build(NAT_AT(ai_buffers, index).ptr, count);
    return 1;
}
