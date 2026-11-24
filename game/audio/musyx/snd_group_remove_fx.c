/*
 * snd_group_remove_fx — MusyX: unregisters an SFX group's FX table with
 * pp_dataRemoveFX().
 *
 * ROM: 0x80015348 (36 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_snd_group_remove_fx(u16 id)
{
    pp_dataRemoveFX(id);
}
