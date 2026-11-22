/*
 * voiceFree — MusyX synth: returns a voice to the free pool.
 *
 * Removes it from its priority list, clears its macro pointer and priority,
 * and, if it is not already on the free list (head 0x800504C0, tail
 * 0x800504C1), appends it there and lowers the class count (external
 * 0x800504C2, otherwise 0x800504C3). The voice's identifier is set to
 * 0xFFFFFFFF.
 *
 * ROM: 0x8001F6EC (256 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_voiceRemovePriority(VoiceState *state);

void pp_voiceFree(VoiceState *state);

/* Returns the voice to the pool: off its priority list, no macro, and (unless already free) appended to the free list. */
void pp_voiceFree(VoiceState *state)
{
    u32 index;
    ChannelLink *link;
    pp_voiceRemovePriority(state);
    index = state->identifier & 255;
    MX_CHECK(index, voice_free_links);
    link = &voice_free_links[index];
    state->command00 = 0;
    state->channel2E = 0;
    if (link->active == 0) {
        link->active = 1;
        if (voice_pool.free_head != 255) {
            link->previous = voice_pool.free_tail;
            link->next = 255;
            MX_CHECK(voice_pool.free_tail, voice_free_links);
            voice_free_links[voice_pool.free_tail].next = (u8)index;
        } else {
            voice_pool.free_head = (u8)index;
            link->next = 255;
            link->previous = 255;
        }
        voice_pool.free_tail = (u8)index;
        if (state->external4C)
            voice_pool.external_in_use = (u8)(voice_pool.external_in_use - 1);
        else
            voice_pool.sequenced_in_use = (u8)(voice_pool.sequenced_in_use - 1);
    }
    state->identifier = 4294967295u;
}

PPRet pp_thunk_voiceFree(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceFree((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_voiceFree = { "voiceFree", 0x8001F6ECu, "i", 'v', 32, pp_thunk_voiceFree, 'g' };
