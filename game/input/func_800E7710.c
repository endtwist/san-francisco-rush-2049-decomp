/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E7710
 *   ROM addr : 0x800E7710   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E7710.c (byte-matched; lock src/blob/func_800E7710.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E7710.c (see docs/058). */
#include "pp_rt.h"

static void pp_pak_queue_init(void);
static void pp_pak_lock(void);
static void pp_pak_unlock(void);
void pp_func_800E7710(void);

/* NOTE: static local func_800E7710.si_message at 0x80150F58 (data/linkaddrs.txt, verified in retail code) */

static /* pak_queue_init @ 0x00000000: mechanically ported by port.py */
void pp_pak_queue_init(void)
{
    {
        if ((!pp_ld_s8(0x8011194Cu)))
            {
                pp_st_s8(0x8011194Cu, ((s8)(1)));
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(0x801527E4u)), pp_ai((u32)(1)));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
            }
    }
}

static /* pak_lock @ 0x00000000: mechanically ported by port.py */
void pp_pak_lock(void)
{
    PP_FRAME(_fp, 8);
    {
        pp_pak_queue_init();
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)((_fp + 0))), pp_ai((u32)(1))));
    }
}

static /* pak_unlock @ 0x00000000: mechanically ported by port.py */
void pp_pak_unlock(void)
{
    {
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

/* func_800E7710 @ 0x800E7710: mechanically ported by port.py */
void pp_func_800E7710(void)
{
    {
        s32 i;
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)(0x80150F18u)), pp_ai((u32)(8)));
        pp_st_s16(0x80150F58u, ((s16)(5)));
        pp_call_v(0x80006E10u, "iii", "osSetEventMesgAlt", 3, pp_ai((u32)(5)), pp_ai((u32)(0x80035458u)), pp_ai((u32)(((u32)(0x80150F58u)))));
        pp_pak_lock();
        ((s32)pp_call_i(0x80009450u, "iii", "__osContBuildPacket", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)(0x80111950u)), pp_ai((u32)(0x80149440u))));
        pp_pak_unlock();
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_st_u8(((0x80156CF0u + (u32)(i) * 16u) + 0 /*Rumble16.flag*/), ((u8)(0)));
            }
    }
}

PPRet pp_thunk_func_800E7710(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E7710();
    return r;
}
const PPPortInfo pp_info_func_800E7710 = { "func_800E7710", 0x800E7710u, "", 'v', 32, pp_thunk_func_800E7710, 'g' };
