/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_queue_process
 *   ROM addr : 0x8008A77C   size: 676 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_rumble_thread/group.c (byte-matched; lock src/blob/groups/frontier_rumble_thread/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_queue_process.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_8008A6FC(void);
static void pp_func_8008A704(void);
static void pp_func_8008A774(void);
void pp_audio_queue_process(u32 arg);

static /* func_8008A6FC @ 0x8008A6FC: mechanically ported by port.py */
void pp_func_8008A6FC(void)
{
    {
        pp_st_s8(0x8011194Cu, ((s8)(1)));
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

static /* func_8008A704 @ 0x8008A704: mechanically ported by port.py */
void pp_func_8008A704(void)
{
    PP_FRAME(_fp, 8);
    {
        if ((!pp_ld_s8(0x8011194Cu)))
            {
                pp_func_8008A6FC();
            }
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
    }
}

static /* func_8008A774 @ 0x8008A774: mechanically ported by port.py */
void pp_func_8008A774(void)
{
    {
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

/* audio_queue_process @ 0x8008A77C: mechanically ported by port.py */
void pp_audio_queue_process(u32 arg)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        s32 retried;
        s32 level;
        u32 p;
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x80154378u)), pp_ai((u32)(0x8015439Cu)), pp_ai((u32)(1)));
        pp_call_v(0x800005D4u, "iii", "osScAddClient", 3, pp_ai((u32)(((u32)(0x8002E8E8u)))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(0x80154378u)));
        for (; ; )
            {
                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80154378u)), pp_ai((u32)((_fp + 8))), pp_ai((u32)(1))));
                pp_func_8008A704();
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        switch (((s32)(pp_ld_s8(((0x80144030u + (u32)(i) * 772u) + 6 /*.present*/)))))
                            {
                                case 0:
skip:
                                    continue;
                            }
                        (retried = (s32)(0));
                        if ((((s32)(({ u32 _t1 = ((0x80144030u + (u32)(i) * 772u) + 128 /*.phase*/); s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o + 1); pp_st_s16(_t1, _n); _n; }))) >= 10))
                            {
                                pp_st_s16(((0x80144030u + (u32)(i) * 772u) + 128 /*.phase*/), ((s16)(0)));
                            }
                        (level = (s32)(((s32)(pp_ld_s8(((0x80144030u + (u32)(i) * 772u) + 125 /*.request*/))))));
                        if ((level > 40))
                            {
                                (level = (s32)(40));
                            }
                        if ((level < ((s32)(pp_ld_s8(((0x80144030u + (u32)(i) * 772u) + 126 /*.level*/))))))
                            {
                                (level = (s32)((((s32)(pp_ld_s8(((0x80144030u + (u32)(i) * 772u) + 126 /*.level*/)))) - 1)));
                            }
                        pp_st_s8(((0x80144030u + (u32)(i) * 772u) + 126 /*.level*/), ((s8)(level)));
                        if ((((s32)(pp_ld_s8(0x8011EAE4u))) == 0))
                            goto off;
                        if ((level > 0))
                            goto check;
off:
                        if (pp_ld_s8(((0x80144030u + (u32)(i) * 772u) + 124 /*.motorOn*/)))
                            {
                                if ((!pp_ld_s8(0x8011EAE4u)))
                                    {
                                        ((s32)pp_call_i(0x8000A194u, "iii", "osMotorStart", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)(((u32)(((0x80144030u + (u32)(i) * 772u) + 12 /*.pfs*/))))), pp_ai((u32)(i))));
                                    }
                                while (1)
                                    {
                                        if ((((s32)pp_call_i(0x80009F20u, "ii", "osMotorInit", 2, pp_ai((u32)(((u32)(((0x80144030u + (u32)(i) * 772u) + 12 /*.pfs*/))))), pp_ai((u32)(0)))) == 0))
                                            {
                                                pp_st_s8(((0x80144030u + (u32)(i) * 772u) + 124 /*.motorOn*/), ((s8)(0)));
                                                break;
                                            }
                                        if (retried)
                                            break;
                                        if ((((s32)pp_call_i(0x8000A194u, "iii", "osMotorStart", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)(((u32)(((0x80144030u + (u32)(i) * 772u) + 12 /*.pfs*/))))), pp_ai((u32)(i)))) != 0))
                                            break;
                                        (retried = (s32)(1));
                                    }
                            }
                        goto skip;
check:
                        if ((level < 10))
                            goto check2;
on:
                        if ((!pp_ld_s8(((0x80144030u + (u32)(i) * 772u) + 124 /*.motorOn*/))))
                            {
                                while (1)
                                    {
                                        if ((((s32)pp_call_i(0x80009F20u, "ii", "osMotorInit", 2, pp_ai((u32)(((u32)(((0x80144030u + (u32)(i) * 772u) + 12 /*.pfs*/))))), pp_ai((u32)(1)))) == 0))
                                            {
                                                pp_st_s8(((0x80144030u + (u32)(i) * 772u) + 124 /*.motorOn*/), ((s8)(1)));
                                                break;
                                            }
                                        if (retried)
                                            break;
                                        if ((((s32)pp_call_i(0x8000A194u, "iii", "osMotorStart", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)(((u32)(((0x80144030u + (u32)(i) * 772u) + 12 /*.pfs*/))))), pp_ai((u32)(i)))) != 0))
                                            break;
                                        (retried = (s32)(1));
                                    }
                            }
                        goto skip;
check2:
                        if ((((s32)(pp_ld_u16((0x8011ECECu + (u32)(level) * 2u)))) & ((1 << ((((s32)(pp_ld_s16(((0x80144030u + (u32)(i) * 772u) + 128 /*.phase*/))))) & 31)))))
                            goto on;
                        goto off;
                    }
                pp_func_8008A774();
            }
    }
}

PPRet pp_thunk_audio_queue_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_queue_process((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_queue_process = { "audio_queue_process", 0x8008A77Cu, "i", 'v', 32, pp_thunk_audio_queue_process, 'g' };
