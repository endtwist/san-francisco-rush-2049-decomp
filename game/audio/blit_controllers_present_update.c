/*
 * blit_controllers_present_update — updates a blit's flag byte from controller presence.
 *
 * The flag is 1 unless one of the num_humans player records at 0x8014A118
 * (stride 76, port number at +1) refers to a controller that is not present
 * (byte +6 of the 772-byte port record at 0x80144030). If the flag differs from
 * the byte at spr + 26 it is stored there and UpdateBlit(spr) is called. Always
 * returns 1. controller_present is the port lookup, inlined in the ROM.
 *
 * ROM: 0x80094FE8 (164 bytes)
 * ROM: none (C helper)  controller_present
 */
#include "pp_rt.h"

static s8 pp_controller_present(u8 port);
s32 pp_blit_controllers_present_update(u32 spr);

static s8 pp_controller_present(u8 port)
{
    {
        return pp_ld_s8(0x80144030u + port * 772u + 6 /*.present*/);
    }
}

s32 pp_blit_controllers_present_update(u32 spr)
{
    {
        s32 i;
        s32 flag;
        flag = 1;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                if (pp_controller_present(pp_ld_u8(0x8014A118u + (u32)i * 76u + 1 /*.port*/)) == 0)
                    {
                        flag = 0;
                    }
            }
        if (flag != pp_ld_s8(spr + 26 /*.unk1A*/))
            {
                pp_st_s8(spr + 26 /*.unk1A*/, (s8)flag);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(spr));
            }
        return 1;
    }
}

PPRet pp_thunk_blit_controllers_present_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_blit_controllers_present_update(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_blit_controllers_present_update = { "blit_controllers_present_update", 0x80094FE8u, "i", 'i', 32, pp_thunk_blit_controllers_present_update, 'g' };
