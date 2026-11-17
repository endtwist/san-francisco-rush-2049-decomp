/*
 * rumble_thread_main — Rumble Pak motor thread.
 *
 * Creates the message queue at 0x80154378 and registers it as a scheduler
 * client; then, once per scheduler message and under the pak lock, it
 * visits the four ports that have a Rumble Pak (record +6). Per port a
 * phase counter (+0x80) cycles 0..9, and the requested level (+125,
 * limited to 40) becomes the current level (+126), falling by at most one
 * per step. Rumble disabled (0x8011EAE4) or level 0 switches the motor
 * off; level 10 and above switches it on; levels 1..9 use the bit
 * pattern at 0x8011ECEC[level] indexed by the phase. Motor commands go
 * through __osMotorAccess, with one osMotorInit retry on failure.
 *
 * File-local helpers: pak_lock_init, pak_lock and pak_lock_release (the
 * lock described in pak_lock.c).
 *
 * ROM: 0x8008A77C (676 bytes)  rumble_thread_main
 * ROM: 0x8008A6FC  pak_lock_init
 * ROM: 0x8008A704  pak_lock
 * ROM: 0x8008A774  pak_lock_release
 */
#include "pp_rt.h"
#include "rom_calls.h"

static void pp_pak_lock_init(void);
static void pp_pak_lock(void);
static void pp_pak_lock_release(void);
void pp_rumble_thread_main(u32 arg);

static
void pp_pak_lock_init(void)
{
    {
        pp_st_s8(0x8011194Cu, 1);
        rom_osCreateMesgQueue(0x801497D0u, 0x801527E4u, 1);
        rom_osSendMesg(0x801497D0u, 0, 0);
    }
}

static
void pp_pak_lock(void)
{
    PP_FRAME(_fp, 8);
    {
        if (!pp_ld_s8(0x8011194Cu))
            {
                pp_pak_lock_init();
            }
        rom_osRecvMesg(0x801497D0u, _fp + 0, 1);
    }
}

static
void pp_pak_lock_release(void)
{
    {
        rom_osSendMesg(0x801497D0u, 0, 0);
    }
}

void pp_rumble_thread_main(u32 arg)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        s32 retried;
        s32 level;
        u32 p;
        rom_osCreateMesgQueue(0x80154378u, 0x8015439Cu, 1);
        osScAddClient(0x8002E8E8u, _fp + 0, 0x80154378u);
        for (; ; )
            {
                rom_osRecvMesg(0x80154378u, _fp + 8, 1);
                pp_pak_lock();
                for (i = 0; i < 4; i++)
                    {
                        switch ((s32)pp_ld_s8(0x80144030u + (u32)i * 772u + 6 /*.present*/))
                            {
                                case 0:
skip:
                                    continue;
                            }
                        retried = 0;
                        if (({ u32 _t1 = 0x80144030u + (u32)i * 772u + 128 /*.phase*/; s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o + 1); pp_st_s16(_t1, _n); _n; }) >= 10)
                            {
                                pp_st_s16(0x80144030u + (u32)i * 772u + 128 /*.phase*/, 0);
                            }
                        level = pp_ld_s8(0x80144030u + (u32)i * 772u + 125 /*.request*/);
                        if (level > 40)
                            {
                                level = 40;
                            }
                        if (level < pp_ld_s8(0x80144030u + (u32)i * 772u + 126 /*.level*/))
                            {
                                level = pp_ld_s8(0x80144030u + (u32)i * 772u + 126 /*.level*/) - 1;
                            }
                        pp_st_s8(0x80144030u + (u32)i * 772u + 126 /*.level*/, (s8)level);
                        if (pp_ld_s8(0x8011EAE4u) == 0)
                            goto off;
                        if (level > 0)
                            goto check;
off:
                        if (pp_ld_s8(0x80144030u + (u32)i * 772u + 124 /*.motorOn*/))
                            {
                                if (!pp_ld_s8(0x8011EAE4u))
                                    {
                                        osMotorInit(0x80035458u, 0x80144030u + (u32)i * 772u + 12 /*.pfs*/, i);
                                    }
                                while (1)
                                    {
                                        if (__osMotorAccess(0x80144030u + (u32)i * 772u + 12 /*.pfs*/, 0) == 0)
                                            {
                                                pp_st_s8(0x80144030u + (u32)i * 772u + 124 /*.motorOn*/, 0);
                                                break;
                                            }
                                        if (retried)
                                            break;
                                        if (osMotorInit(0x80035458u, 0x80144030u + (u32)i * 772u + 12 /*.pfs*/, i) != 0)
                                            break;
                                        retried = 1;
                                    }
                            }
                        goto skip;
check:
                        if (level < 10)
                            goto check2;
on:
                        if (!pp_ld_s8(0x80144030u + (u32)i * 772u + 124 /*.motorOn*/))
                            {
                                while (1)
                                    {
                                        if (__osMotorAccess(0x80144030u + (u32)i * 772u + 12 /*.pfs*/, 1) == 0)
                                            {
                                                pp_st_s8(0x80144030u + (u32)i * 772u + 124 /*.motorOn*/, 1);
                                                break;
                                            }
                                        if (retried)
                                            break;
                                        if (osMotorInit(0x80035458u, 0x80144030u + (u32)i * 772u + 12 /*.pfs*/, i) != 0)
                                            break;
                                        retried = 1;
                                    }
                            }
                        goto skip;
check2:
                        if (pp_ld_u16(0x8011ECECu + (u32)level * 2u) & (1 << (pp_ld_s16(0x80144030u + (u32)i * 772u + 128 /*.phase*/) & 31)))
                            goto on;
                        goto off;
                    }
                pp_pak_lock_release();
            }
    }
}

PPRet pp_thunk_rumble_thread_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_rumble_thread_main(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_rumble_thread_main = { "rumble_thread_main", 0x8008A77Cu, "i", 'v', 32, pp_thunk_rumble_thread_main, 'g' };
