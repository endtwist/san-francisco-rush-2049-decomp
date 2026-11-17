/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pak_file_active_set
 *   ROM addr : 0x800A3424   size: 228 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A3424.c (byte-matched; lock src/blob/func_800A3424.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/pak_file_active_set.c (see docs/058). */
#include "pp_rt.h"

void pp_pak_file_active_set(u32 handle, s32 active);

/* pak_file_active_set @ 0x800A3424: mechanically ported by port.py */
void pp_pak_file_active_set(u32 handle, s32 active)
{
    {
        s32 port;
        s32 i;
        if (handle != 0)
            {
                port = pp_ld_u8(pp_ld_u32(handle + 0 /*Handle.object*/) + 16 /*Object.port*/);
                if (active != pp_ld_s8(0x80144030u + (u32)port * 772u + 132 /*Pak772.files*/ + pp_ld_u8(pp_ld_u32(handle + 0 /*Handle.object*/) + 17 /*Object.file*/) * 40u + 0 /*PakFile40.active*/))
                    {
                        pp_st_s8(0x80144030u + (u32)port * 772u + 132 /*Pak772.files*/ + pp_ld_u8(pp_ld_u32(handle + 0 /*Handle.object*/) + 17 /*Object.file*/) * 40u + 0 /*PakFile40.active*/, (s8)active);
                        if (active)
                            {
                                pp_st_s8(0x80144030u + (u32)port * 772u + 10 /*Pak772.files_active*/, 1);
                            }
                        else
                            {
                                for (i = 0; i < 16; i++)
                                    {
                                        if (pp_ld_s8(0x80144030u + (u32)port * 772u + 132 /*Pak772.files*/ + (u32)i * 40u + 0 /*PakFile40.active*/))
                                            {
                                                break;
                                            }
                                    }
                                if (i >= 16)
                                    {
                                        pp_st_s8(0x80144030u + (u32)port * 772u + 10 /*Pak772.files_active*/, 0);
                                        if (pp_ld_s8(0x80144030u + (u32)port * 772u + 9 /*Pak772.retained*/) == 0)
                                            {
                                                pp_st_s8(0x80144030u + (u32)port * 772u + 1 /*Pak772.enabled*/, 0);
                                            }
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_pak_file_active_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_file_active_set(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_file_active_set = { "pak_file_active_set", 0x800A3424u, "ii", 'v', 32, pp_thunk_pak_file_active_set, 'g' };
