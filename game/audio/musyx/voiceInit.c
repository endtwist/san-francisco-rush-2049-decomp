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

static void pp_voiceInitPrioSort(void);
static void pp_voice_free_list_init(void);
void pp_voiceInit(void);

static void pp_voiceInitPrioSort(void)
{
    {
        u32 i;
        for (i = 0; i < pp_ld_u8(0x8004FA18u); i++)
            {
                pp_st_u16(0x800504C8u + i * 4u + 2 /*ChannelLink_8001EE9C.active*/, 0);
            }
        for (i = 0; i < 256; i++)
            {
                pp_st_u8(0x80050548u + i * 1u, 255);
            }
        pp_st_u16(0x80050A48u, 65535);
    }
}

static void pp_voice_free_list_init(void)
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

void pp_voiceInit(void)
{
    {
        pp_voice_free_list_init();
        pp_voiceInitPrioSort();
        pp_st_u8(0x800504C2u, 0);
        pp_st_u8(0x800504C3u, 0);
    }
}

PPRet pp_thunk_voiceInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceInit();
    return r;
}
const PPPortInfo pp_info_voiceInit = { "voiceInit", 0x8001F864u, "", 'v', 32, pp_thunk_voiceInit, 'g' };
