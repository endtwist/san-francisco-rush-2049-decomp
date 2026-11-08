/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : check_mpath_save
 *   ROM addr : 0x800A13E8   size: 276 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/check_mpath_save.c (byte-matched; lock src/blob/check_mpath_save.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/check_mpath_save.c (see docs/058). */
#include "pp_rt.h"

static void pp_pak_queue_init(void);
static void pp_pak_lock(void);
static s32 pp_motor_init(u32 p, s32 i);
void pp_check_mpath_save(void);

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

static /* motor_init @ 0x00000000: mechanically ported by port.py */
s32 pp_motor_init(u32 p, s32 i)
{
    {
        if ((!pp_ld_s8((p + 6 /*Pak772.present*/))))
            return (-1);
        pp_st_u8((p + 125 /*Pak772.motorOn*/), ((u8)(0)));
        ((s32)pp_call_i(0x8000A194u, "iii", "osMotorStart", 3, pp_ai((u32)(0x80035458u)), pp_ai((u32)((p + 12 /*Pak772.pfs*/))), pp_ai((u32)(i))));
        if ((((s32)pp_call_i(0x80009F20u, "ii", "osMotorInit", 2, pp_ai((u32)((p + 12 /*Pak772.pfs*/))), pp_ai((u32)(0)))) == 0))
            {
                pp_st_u8((p + 124 /*Pak772.motorStopped*/), ((u8)(0)));
            }
    }
}

/* check_mpath_save @ 0x800A13E8: mechanically ported by port.py */
void pp_check_mpath_save(void)
{
    {
        s32 i;
        u32 p;
        pp_st_s8(0x8011EAE4u, ((s8)(0)));
        pp_pak_lock();
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                (p = (u32)((0x80144030u + (u32)(i) * 772u)));
                pp_motor_init(p, i);
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801497D0u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

PPRet pp_thunk_check_mpath_save(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_check_mpath_save();
    return r;
}
const PPPortInfo pp_info_check_mpath_save = { "check_mpath_save", 0x800A13E8u, "", 'v', 32, pp_thunk_check_mpath_save, 'g' };
