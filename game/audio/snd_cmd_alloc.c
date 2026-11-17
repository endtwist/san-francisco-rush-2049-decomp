/*
 * snd_cmd_alloc — takes a free command block from the sound command pool.
 *
 * The pool is 128 blocks of 24 bytes at 0x80142DD8; a block is free when its
 * byte +3 is 0. The first free block is marked busy (+3 = 1), its s16 +0 is set
 * to -1 (the marker that tells the sound thread a message is a command and not a
 * scheduler tick), and its address is returned. Returns 0 when all are busy.
 * The sound thread clears the busy byte once it has executed the command.
 *
 * ROM: 0x80091B00 (168 bytes)
 */
#include "pp_rt.h"

u32 pp_snd_cmd_alloc(void);

u32 pp_snd_cmd_alloc(void)
{
    {
        s32 i;
        for (i = 0; i < 128; i++)
            {
                if (pp_ld_s8(0x80142DD8u + (u32)i * 24u + 3 /*Slot18.f3*/) == 0)
                    {
                        pp_st_s8(0x80142DD8u + (u32)i * 24u + 3 /*Slot18.f3*/, 1);
                        pp_st_s16(0x80142DD8u + (u32)i * 24u + 0 /*Slot18.f0*/, -1);
                        return 0x80142DD8u + (u32)i * 24u;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_snd_cmd_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_snd_cmd_alloc();
    return r;
}
const PPPortInfo pp_info_snd_cmd_alloc = { "snd_cmd_alloc", 0x80091B00u, "", 'i', 32, pp_thunk_snd_cmd_alloc, 'g' };
