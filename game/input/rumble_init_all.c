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

static void pp_pak_queue_init(void);
static void pp_pak_lock(void);
static s32 pp_motor_init(u32 p, s32 i);
void pp_rumble_init_all(void);

static
void pp_pak_queue_init(void)
{
    {
        if (!pp_ld_s8(0x8011194Cu))
            {
                pp_st_s8(0x8011194Cu, 1);
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x801497D0u), pp_ai(0x801527E4u), pp_ai(1));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
            }
    }
}

static
void pp_pak_lock(void)
{
    PP_FRAME(_fp, 8);
    {
        pp_pak_queue_init();
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801497D0u), pp_ai(_fp + 0), pp_ai(1));
    }
}

static
s32 pp_motor_init(u32 p, s32 i)
{
    {
        if (!pp_ld_s8(p + 6 /*Pak772.present*/))
            return -1;
        pp_st_u8(p + 125 /*Pak772.motorOn*/, 0);
        (s32)pp_call_i(0x8000A194u, "iii", "osMotorInit", 3, pp_ai(0x80035458u), pp_ai(p + 12 /*Pak772.pfs*/), pp_ai((u32)i));
        if ((s32)pp_call_i(0x80009F20u, "ii", "__osMotorAccess", 2, pp_ai(p + 12 /*Pak772.pfs*/), pp_ai(0)) == 0)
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
        pp_st_s8(0x8011EAE4u, 0);
        pp_pak_lock();
        for (i = 0; i < 4; i++)
            {
                p = 0x80144030u + (u32)i * 772u;
                pp_motor_init(p, i);
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801497D0u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_rumble_init_all(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_rumble_init_all();
    return r;
}
const PPPortInfo pp_info_rumble_init_all = { "rumble_init_all", 0x800A13E8u, "", 'v', 32, pp_thunk_rumble_init_all, 'g' };
