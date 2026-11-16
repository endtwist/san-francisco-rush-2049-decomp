/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A1A60
 *   ROM addr : 0x800A1A60   size: 340 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800A1A60.c (byte-matched; lock src/blob/func_800A1A60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A1A60.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_pak_enabled(u32 pak);
static void pp_pak_queue_init(void);
static void pp_pak_lock(void);
static void pp_pak_unlock(void);
s32 pp_func_800A1A60(u32 handle);

static /* pak_enabled @ 0x00000000: mechanically ported by port.py */
s32 pp_pak_enabled(u32 pak)
{
    {
        return ((s32)(pp_ld_s8((pak + 1 /*Pak772.enabled*/))));
    }
}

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

/* func_800A1A60 @ 0x800A1A60: mechanically ported by port.py */
s32 pp_func_800A1A60(u32 handle)
{
    PP_FRAME(_fp, 32);
    {
        u32 pak;
        u32 port;
        u32 file;
        s32 error;
        (port = (u32)(((u32)(pp_ld_u8((pp_ld_u32((handle + 0 /*Handle.object*/)) + 16 /*Object.port*/))))));
        (file = (u32)(((u32)(pp_ld_u8((pp_ld_u32((handle + 0 /*Handle.object*/)) + 17 /*Object.file*/))))));
        (pak = (u32)((0x80144030u + (u32)(port) * 772u)));
        if ((!pp_pak_enabled(pak)))
            return 0;
        pp_pak_lock();
        (error = (s32)(((s32)pp_call_i(0x8000A520u, "iii", "osPfsDeleteFile", 3, pp_ai((u32)((pak + 12 /*Pak772.pfs*/))), pp_ai((u32)(((s32)(file)))), pp_ai((u32)((_fp + 0)))))));
        if (error)
            {
            }
        pp_pak_unlock();
        if (error)
            return 0;
        if (((s32)pp_call_i(0x800A1910u, "iii", "func_800A1910", 3, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)(((((0x80144030u + (u32)(port) * 772u) + 132 /*Pak772.files*/) + (u32)(file) * 40u) + 8 /*PakFile40.state*/))))), pp_ai((u32)(32)))))
            return 0;
        return 1;
    }
}

PPRet pp_thunk_func_800A1A60(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A1A60((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A1A60 = { "func_800A1A60", 0x800A1A60u, "i", 'i', 32, pp_thunk_func_800A1A60, 'g' };
