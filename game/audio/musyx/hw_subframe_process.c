/*
 * hw_subframe_process — MusyX hardware layer: produces one subframe for AI
 * buffer `index`.
 *
 * When the engine is running (0x8002C630), counts down the subframes per
 * tick (0x800382A0, reloaded from 0x800382A4); on reaching 0 it runs the
 * sequencer (seqHandle) and the synth (synth_update). It then builds the
 * subframe into that AI buffer with hw_subframe_build(). Always returns 1.
 *
 * ROM: 0x80013D70 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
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

PPRet pp_thunk_hw_subframe_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hw_subframe_process((u16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_subframe_process = { "hw_subframe_process", 0x80013D70u, "ii", 'i', 32, pp_thunk_hw_subframe_process, 'g' };
