/*
 * snd_group_remove_fx — MusyX: unregisters an SFX group's FX table with
 * dataRemoveFX().
 *
 * ROM: 0x80015348 (36 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void snd_group_remove_fx(u16 id)
{
    dataRemoveFX(id);
}
