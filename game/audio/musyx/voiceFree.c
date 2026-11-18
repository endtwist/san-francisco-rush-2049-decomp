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
#include "state.h"
#include "rom_calls.h"

void pp_voiceFree(u32 state);

void pp_voiceFree(u32 state)
{
    {
        u32 index;
        u32 link;
        voiceRemovePriority(state);
        index = pp_ld_u32(state + 96 /*VoiceState.identifier60*/) & 255;
        link = 0x80050440u + index * 4u;
        pp_st_u32(state + 0 /*VoiceState.command00*/, 0);
        pp_st_u8(state + 46 /*VoiceState.channel2E*/, 0);
        if (pp_ld_u16(link + 2 /*FreeLink.active*/) == 0)
            {
                pp_st_u16(link + 2 /*FreeLink.active*/, 1);
                if (LD(voice_pool.free_head) != 255)
                    {
                        pp_st_u8(link + 0 /*FreeLink.previous*/, LD(voice_pool.free_tail));
                        pp_st_u8(link + 1 /*FreeLink.next*/, 255);
                        ST(arr_80050440, LD(voice_pool.free_tail), next, (u8)index);
                    }
                else
                    {
                        ST(voice_pool.free_head, (u8)index);
                        pp_st_u8(link + 1 /*FreeLink.next*/, 255);
                        pp_st_u8(link + 0 /*FreeLink.previous*/, 255);
                    }
                ST(voice_pool.free_tail, (u8)index);
                if (pp_ld_u8(state + 76 /*VoiceState.external4C*/))
                    ST(voice_pool.external_in_use, (u8)(LD(voice_pool.external_in_use) - 1));
                else
                    ST(voice_pool.sequenced_in_use, (u8)(LD(voice_pool.sequenced_in_use) - 1));
            }
        pp_st_u32(state + 96 /*VoiceState.identifier60*/, 4294967295u);
    }
}

PPRet pp_thunk_voiceFree(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceFree(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voiceFree = { "voiceFree", 0x8001F6ECu, "i", 'v', 32, pp_thunk_voiceFree, 'g' };
