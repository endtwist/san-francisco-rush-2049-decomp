/*
 * pak_file_active_set — marks a note's file entry active or inactive.
 *
 * handle -> object gives the port (+16) and file index (+17). If the
 * file entry's active byte (record +132 + file * 40) differs from
 * `active` it is updated. Activating sets the port's files-active byte
 * (+10). Deactivating scans the 16 file entries and, when none is left
 * active, clears files-active and, unless the retained byte (+9) is set,
 * the port's enabled byte (+1). A zero handle does nothing.
 *
 * ROM: 0x800A3424 (228 bytes)
 */
#include "pp_rt.h"

void pp_pak_file_active_set(u32 handle, s32 active);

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
