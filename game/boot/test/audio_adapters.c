/*
 * audio_adapters — host versions of osAiSetNextBuffer and osYieldThread.
 *
 * Two libultra calls the audio thread of the ROM reaches: the boot oracle (oracle_boot.c) runs them
 * against the ROM. The game itself calls the platform layer (game/native/nat_platform.c).
 *
 * audio_ai_set_next_buffer reproduces the visible effects of
 * osAiSetNextBuffer: byte (__osAiNeedsAlign) becomes 1 exactly when
 * (vaddr + len) & 0x1FFF == 0, and if it was already set on entry the start
 * address is moved back by 0x2000. The physical address (osVirtualToPhysical)
 * and the length are kept in gc_ai_dram_addr / gc_ai_len for the host mixer
 * instead of the AI registers. It always returns 0: the AI thread queues a
 * buffer only on a "buffer done" event, when the two-entry FIFO has room, so
 * the device-busy result (-1) cannot occur for the game's single caller.
 *
 * osYieldThread does nothing: the host runs each thread body to completion, so
 * after a yield the thread is running again with the run queue unchanged.
 *
 * Library: libultra osAiSetNextBuffer, osYieldThread
 * ROM: 0x8000BE70 (144 bytes)  osAiSetNextBuffer
 * ROM: 0x80010110 (80 bytes)  osYieldThread
 */
#include "state.h"
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

#define RET0 PPRet r; memset(&r, 0, sizeof r)

/* osVirtualToPhysical (ROM 0x8000D5C0) for the KSEG0 / KSEG1 buffers the audio thread hands over: the low 29 bits; any other
 * address goes to __osTLBLookup (TLB hardware), which the host has not: -1 */
static u32 ai_virtual_to_physical(u32 a)
{
    if (a >= 0x80000000u && a < 0xC0000000u) return a & 0x1FFFFFFFu;
    return 0xFFFFFFFFu;
}

u32 gc_ai_dram_addr, gc_ai_len;   /* host AI registers (AI_DRAM_ADDR / AI_LEN) */

/* __osAiNeedsAlign (the u8 at 0x8002C3C0) in the native state of the image (the oracle runs the C on it: nat_peek_u32 / nat_poke_u32) */
u32 nat_peek_u32(u32 n64);
void nat_poke_u32(u32 n64, u32 v);
#define AI_NEEDS_ALIGN 0x8002C3C0u
static u8 ai_needs_align(void) { return (u8)(nat_peek_u32(AI_NEEDS_ALIGN) >> 24); }
static void ai_needs_align_set(u8 v) { nat_poke_u32(AI_NEEDS_ALIGN, (nat_peek_u32(AI_NEEDS_ALIGN) & 0x00FFFFFFu) | (u32)v << 24); }

s32 audio_ai_set_next_buffer(u32 vaddr, u32 len)
{
    u32 a1 = vaddr;
    if (ai_needs_align() != 0)
        a1 = vaddr - 0x2000;
    ai_needs_align_set(((vaddr + len) & 0x1FFF) == 0 ? 1 : 0);
    gc_ai_dram_addr = ai_virtual_to_physical(a1);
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
