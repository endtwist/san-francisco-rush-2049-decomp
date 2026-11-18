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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static s8 pp_controller_present(u8 port);
s32 pp_blit_controllers_present_update(u32 spr);

static s8 pp_controller_present(u8 port)
{
    {
        return LD(paks, port, rumble_pak);
    }
}

s32 pp_blit_controllers_present_update(u32 spr)
{
    {
        s32 i;
        s32 flag;
        flag = 1;
        for (i = 0; i < LD(g_num_humans); i++)
            {
                if (pp_controller_present(LD(players, i, port)) == 0)
                    {
                        flag = 0;
                    }
            }
        if (flag != LDR(rec7_40, spr, hide))
            {
                STR(rec7_40, spr, hide, (s8)flag);
                UpdateBlit(spr);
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
