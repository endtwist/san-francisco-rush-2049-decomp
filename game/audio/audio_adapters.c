/* gamecore/ported/hand/audio_adapters.c — hand ports on the audio thread's path (docs/063 sec. 7),
 * registered for dispatch by auto-discovery: hand_audio_register().
 *
 * These are the stubs the decompiled audio path hits first when it runs natively
 * (tools/audio/native: real menu dump, audio thread + AI thread + RSP stage), in reach order:
 *
 *   (func_8002C5E0, the D-cache line walk the engine hits first, is a MusyX port:
 *    gamecore/wave2/musyx/overrides/func_8002C5E0.c.)
 *   osAiSetNextBuffer 0x8000BE70  libultra: the RDRAM-visible part is ROM-exact (the
 *                  hdwrBugFlag byte 0x8002C3C0: set iff (vaddr + len) & 0x1FFF == 0, and the
 *                  -0x2000 start correction when it was set), osVirtualToPhysical through the
 *                  dispatcher; AI_DRAM_ADDR / AI_LEN go to host variables (class h: the host AI
 *                  is the mixer + CoreAudio output, docs/063 sec. 5). __osAiDeviceBusy
 *                  (AI_STATUS bit 31, FIFO full) is never true on the host: the AI thread only
 *                  queues a buffer on a "buffer done" event, when the 2-entry FIFO has room —
 *                  the busy path (-1) is not reachable from the game's single caller.
 *   osYieldThread  0x80010110  libultra: running thread -> RUNNABLE, enqueue, context switch.
 *                  The host runs each thread body to completion (docs/060 sec. 3, thread
 *                  policy), so the ROM's observable result after the yield returns — the
 *                  thread running again, run queue as before — is a no-op (class h).
 */
#include "pp_rt.h"
#include <string.h>

#define RET0 PPRet r; memset(&r, 0, sizeof r)

u32 gc_ai_dram_addr, gc_ai_len;   /* host AI registers (AI_DRAM_ADDR / AI_LEN) */

s32 audio_ai_set_next_buffer(u32 vaddr, u32 len)
{
    u32 a1 = vaddr;
    if (pp_ld_u8(0x8002C3C0u) != 0)
        a1 = vaddr - 0x2000;
    pp_st_u8(0x8002C3C0u, ((vaddr + len) & 0x1FFF) == 0 ? 1 : 0);
    gc_ai_dram_addr = pp_call_i(0x8000D5C0u, "i", "osVirtualToPhysical", 1, pp_ai(a1));
    gc_ai_len = len;
    return 0;
}

static PPRet h_ai_next(const PPArg *a) { RET0; r.i = (u32)audio_ai_set_next_buffer(a[0].v.i, a[1].v.i); return r; }
static PPRet h_yield(const PPArg *a) { RET0; (void)a; return r; }

static const PPPortInfo i_ai_next = { "osAiSetNextBuffer", 0x8000BE70u, "ii", 'i', 32, h_ai_next, 'h' };
static const PPPortInfo i_yield = { "osYieldThread", 0x80010110u, "", 'v', 32, h_yield, 'h' };

static const PPPortInfo *const audio_tab[] = { &i_ai_next, &i_yield, 0 };

const PPPortInfo *const *hand_audio_register(void)
{
    return audio_tab;
}
