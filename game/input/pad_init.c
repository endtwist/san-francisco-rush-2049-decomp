/*
 * pad_init — starts the controller interface.
 *
 * Creates the message queue 0x80035458, registers it for the SI event, takes the pak lock, calls osContInit (status at
 * 0x80149440, bitpattern at 0x80111950), releases the lock and clears the rumble flag of the four pad records
 * (0x80156CF0, 16 bytes each). Holds the pak lock helpers shared with rumble_init_all; the lock is the message queue
 * 0x801497D0.
 *
 * ROM: 0x800E7710 (248 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_pak_queue_init(void);
static void pp_pak_lock(void);
static void pp_pak_unlock(void);
void pp_pad_init(void);

/* NOTE: static local pad_init.si_message at 0x80150F58 (data/linkaddrs.txt, verified in retail code) */

static
void pp_pak_queue_init(void)
{
    {
        if (!LD(siq_created))
            {
                ST(siq_created, 1);
                rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
                rom_osSendMesg(0x801497D0u, 0, 0);
            }
    }
}

static
void pp_pak_lock(void)
{
    PP_FRAME(_fp, 8);
    {
        pp_pak_queue_init();
        rom_osRecvMesg(0x801497D0u, _fp + 0, 1);
    }
}

static
void pp_pak_unlock(void)
{
    {
        rom_osSendMesg(0x801497D0u, 0, 0);
    }
}

void pp_pad_init(void)
{
    {
        s32 i;
        rom_osCreateMesgQueue(0x80035458u, 0x80150F18u, 8);
        pp_st_s16(0x80150F58u, 5);
        rom_osSetEventMesg(5, 0x80035458u, 0x80150F58u);
        pp_pak_lock();
        osContInit(0x80035458u, 0x80111950u, 0x80149440u);
        pp_pak_unlock();
        for (i = 0; i < 4; i++)
            {
                pp_st_u8(0x80156CF0u + (u32)i * 16u + 0 /*Rumble16.flag*/, 0);
            }
    }
}

PPRet pp_thunk_pad_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pad_init();
    return r;
}
const PPPortInfo pp_info_pad_init = { "pad_init", 0x800E7710u, "", 'v', 32, pp_thunk_pad_init, 'g' };
