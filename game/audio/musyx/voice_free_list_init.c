/*
 * voice_free_list_init — MusyX synth: links all voices into the free list (4
 * bytes each from 0x80050440: previous, next, free flag; 0xFF ends), with
 * head 0x800504C0 and tail 0x800504C1.
 *
 * ROM: 0x8001F7EC (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

void pp_voice_free_list_init(void);

void pp_voice_free_list_init(void)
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

PPRet pp_thunk_voice_free_list_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_free_list_init();
    return r;
}
const PPPortInfo pp_info_voice_free_list_init = { "voice_free_list_init", 0x8001F7ECu, "", 'v', 32, pp_thunk_voice_free_list_init, 'g' };
