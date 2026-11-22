/*
 * hw_ai_init — MusyX hardware layer: starts the audio interface driver.
 *
 * Creates the AI event queue (0x800381F8, 4 messages) and registers it for
 * OS_EVENT_AI, sets the DAC rate with pp_osAiSetFrequency(*frequency) and
 * writes the rate actually obtained both to 0x8003828C and back through
 * `frequency`. Then allocates a 1 KB stack through the allocation callback
 * (0x80038018) and creates and starts hw_ai_thread at priority 122.
 *
 * ROM: 0x80010C68 (212 bytes)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s32 pp_osAiSetFrequency(u32 frequency);

void pp_hw_ai_init(u32 *frequency);

void pp_hw_ai_init(u32 *frequency)
{
    unk_80038220 = 1;
    rom_osCreateMesgQueue(0x800381F8u, 0x80038210u, 4);
    rom_osSetEventMesg(6, 0x800381F8u, 0x80038220u);
    hw.ai_sample_rate = (u32)pp_osAiSetFrequency(*frequency);
    *frequency = hw.ai_sample_rate;
    /* the allocation hook (word 6 of the snd_set_hooks table 0x8011EAAC) has the one static target resource_alloc_init: musyx_hooks.h */
    unk_800381F0 = mx_alloc(1024, 128);
    osCreateThread(0x80038040u, 0, 0x80010A40u, 0, unk_800381F0 + 1024, 122);
    osStartThread(0x80038040u);
}

PPRet pp_thunk_hw_ai_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_ai_init((u32 *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hw_ai_init = { "hw_ai_init", 0x80010C68u, "i", 'v', 32, pp_thunk_hw_ai_init, 'g' };
