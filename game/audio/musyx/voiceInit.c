/*
 * voiceInit — MusyX synth: initialises the voice manager.
 *
 * Builds the voice free list and the priority tables and clears the two
 * class counts (0x800504C2, 0x800504C3).
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x8001EE34 (104 bytes)  voiceInitPrioSort
 * ROM: 0x8001F7EC (120 bytes)  voice_free_list_init
 * ROM: 0x8001F864 (52 bytes)  voiceInit
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

static void pp_voiceInitPrioSort(void);
static void pp_voice_free_list_init(void);
void pp_voiceInit(void);

/* No priority level is used: every voice link inactive, no voice at any level, the list of used levels empty. */
static void pp_voiceInitPrioSort(void)
{
    u32 i;
    assert(snd_engine_8004FA18.voice_count <= MX_COUNT(arr_800504C8));
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++)
        arr_800504C8[i].active = 0;
    for (i = 0; i < MX_COUNT(voice_channel_head); i++)
        voice_channel_head[i].voice_index = 255;
    voice_group_list.head = 65535;
}

/* All voices on the free list, in order. */
static void pp_voice_free_list_init(void)
{
    u32 i;
    assert(snd_engine_8004FA18.voice_count >= 1 && snd_engine_8004FA18.voice_count <= MX_COUNT(voice_free_links));
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
        voice_free_links[i].previous = (u8)(i - 1);
        voice_free_links[i].next = (u8)(i + 1);
        voice_free_links[i].active = 1;
    }
    voice_free_links[0].previous = 255;
    voice_free_links[snd_engine_8004FA18.voice_count - 1].next = 255;
    voice_pool.free_head = 0;
    voice_pool.free_tail = (u8)(snd_engine_8004FA18.voice_count - 1);
}

void pp_voiceInit(void)
{
    pp_voice_free_list_init();
    pp_voiceInitPrioSort();
    voice_pool.external_in_use = 0;
    voice_pool.sequenced_in_use = 0;
}

PPRet pp_thunk_voiceInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceInit();
    return r;
}
const PPPortInfo pp_info_voiceInit = { "voiceInit", 0x8001F864u, "", 'v', 32, pp_thunk_voiceInit, 'g' };
