/*
 * snd_group_remove_fx — MusyX: unregisters an SFX group's FX table with
 * pp_dataRemoveFX().
 *
 * ROM: 0x80015348 (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s32 pp_dataRemoveFX(u16 id);

void pp_snd_group_remove_fx(u16 id);

void pp_snd_group_remove_fx(u16 id)
{
    pp_dataRemoveFX(id);
}

PPRet pp_thunk_snd_group_remove_fx(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_remove_fx((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_remove_fx = { "snd_group_remove_fx", 0x80015348u, "i", 'v', 32, pp_thunk_snd_group_remove_fx, 'g' };
