/*
 * blit_hide_set — changes the hide byte of a HUD blit and refreshes its sprite slot.
 *
 * `blit` is a HUD blit record and `value` the new hide value. When the value differs it is stored and UpdateBlit copies the record
 * into the sprite slot table; the (new) value is returned.
 *
 * ROM: 0x80094F88 (60 bytes)
 * dc-direct: UpdateBlit=hud/UpdateBlit.c
 */
#include "native/types.h"

void pp_UpdateBlit(Blit *spr);

s8 pp_blit_hide_set(Blit *blit, s32 value);

s8 pp_blit_hide_set(Blit *blit, s32 value)
{
    if (value != blit->hide) {
        blit->hide = (s8)value;
        pp_UpdateBlit(blit);
    }
    return blit->hide;
}
