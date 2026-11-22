/*
 * blit_hide_set — changes the state byte of a sprite slot and refreshes it.
 *
 * arg0 points at a HUD blit record, arg1 is the new value for its byte at +26. When the value differs it is
 * stored and UpdateBlit (0x80094EC8) copies the record into the sprite slot table; the (new) byte is returned.
 *
 * ROM: 0x80094F88 (60 bytes)
 * dc-direct: 0x80094EC8=hud/UpdateBlit.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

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
