/*
 * snd_group_remove_fx — MusyX: unregisters an SFX group's FX table with
 * pp_dataRemoveFX().
 *
 * ROM: 0x80015348 (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
s32 pp_dataRemoveFX(u16 id);

void pp_snd_group_remove_fx(u16 id);

void pp_snd_group_remove_fx(u16 id)
{
    pp_dataRemoveFX(id);
}
