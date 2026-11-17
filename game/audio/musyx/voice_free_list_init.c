/*
 * voice_free_list_init — MusyX synth: links all voices into the free list (4
 * bytes each from 0x80050440: previous, next, free flag; 0xFF ends), with
 * head 0x800504C0 and tail 0x800504C1.
 *
 * ROM: 0x8001F7EC (120 bytes)
 */
#include "pp_rt.h"

void pp_voice_free_list_init(void);

void pp_voice_free_list_init(void)
{
    {
        u32 i;
        for (i = 0; i < pp_ld_u8(0x8004FA18u); i++)
            {
                pp_st_u8(0x80050440u + i * 4u + 0 /*ChannelLink.previous*/, (u8)(i - 1));
                pp_st_u8(0x80050440u + i * 4u + 1 /*ChannelLink.next*/, (u8)(i + 1));
                pp_st_u16(0x80050440u + i * 4u + 2 /*ChannelLink.flags*/, 1);
            }
        pp_st_u8(0x80050440u + 0 * 4u + 0 /*ChannelLink.previous*/, 255);
        pp_st_u8(0x80050440u + (u32)(pp_ld_u8(0x8004FA18u) - 1) * 4u + 1 /*ChannelLink.next*/, 255);
        pp_st_u8(0x800504C0u, 0);
        pp_st_u8(0x800504C1u, (u8)(pp_ld_u8(0x8004FA18u) - 1));
    }
}

PPRet pp_thunk_voice_free_list_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_free_list_init();
    return r;
}
const PPPortInfo pp_info_voice_free_list_init = { "voice_free_list_init", 0x8001F7ECu, "", 'v', 32, pp_thunk_voice_free_list_init, 'g' };
