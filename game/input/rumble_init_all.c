/*
 * rumble_init_all — initialises the rumble motors of all four controller paks.
 *
 * Clears 0x8011EAE4, takes the pak lock, then for each of the four pak records (0x80144030, 772 bytes each) that has a
 * pak present: clears its motor-on flag, calls osMotorInit and, when the motor accepts the stop command, clears
 * its motor-stopped flag. Releases the lock. Also holds the pak-queue helpers: the message queue at 0x801497D0 is
 * created on first use and works as the lock.
 *
 * ROM: 0x800A13E8 (276 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_pak_queue_init(void);
static void pp_pak_lock(void);
static s32 pp_motor_init(u32 p, s32 i);
void pp_rumble_init_all(void);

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
s32 pp_motor_init(u32 p, s32 i)
{
    {
        if (!pp_ld_s8(p + 6 /*Pak772.present*/))
            return -1;
        pp_st_u8(p + 125 /*Pak772.motorOn*/, 0);
        osMotorInit(0x80035458u, p + 12 /*Pak772.pfs*/, i);
        if (__osMotorAccess(p + 12 /*Pak772.pfs*/, 0) == 0)
            {
                pp_st_u8(p + 124 /*Pak772.motorStopped*/, 0);
            }
    }
}

void pp_rumble_init_all(void)
{
    {
        s32 i;
        u32 p;
        ST(g_rumble.enabled, 0);
        pp_pak_lock();
        for (i = 0; i < 4; i++)
            {
                p = 0x80144030u + (u32)i * 772u;
                pp_motor_init(p, i);
            }
        rom_osSendMesg(0x801497D0u, 0, 0);
    }
}

PPRet pp_thunk_rumble_init_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_rumble_init_all();
    return r;
}
const PPPortInfo pp_info_rumble_init_all = { "rumble_init_all", 0x800A13E8u, "", 'v', 32, pp_thunk_rumble_init_all, 'g' };
