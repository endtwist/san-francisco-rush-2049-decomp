/*
 * blit_controllers_present_update — updates a blit's flag byte from controller presence.
 *
 * The flag is 1 unless one of the num_humans player records refers to a port whose controller is not present (the rumble-pak flag of the port's
 * record). If the flag differs from the blit's hide byte it is stored there and UpdateBlit is called. Always returns 1.
 *
 * ROM: 0x80094FE8 (164 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_UpdateBlit(Blit *spr);

s32 pp_blit_controllers_present_update(Blit *spr);

s32 pp_blit_controllers_present_update(Blit *spr)
{
    s32 i;
    s32 flag = 1;

    for (i = 0; i < num_humans; i++) {
        if (NAT_AT(paks, NAT_AT(players, i).port).rumble_pak == 0)
            flag = 0;
    }
    if (flag != spr->hide) {
        spr->hide = (s8)flag;
        pp_UpdateBlit(spr);
    }
    return 1;
}

PPRet pp_thunk_blit_controllers_present_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_blit_controllers_present_update((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_blit_controllers_present_update = { "blit_controllers_present_update", 0x80094FE8u, "i", 'i', 32, pp_thunk_blit_controllers_present_update, 'g' };
