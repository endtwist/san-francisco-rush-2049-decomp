/*
 * font_size_set — selects a font under the text lock.
 *
 * Takes the font lock, calls text_font_set with sel, releases the lock and returns the previous font (nat_font_set_locked is that sequence).
 *
 * ROM: 0x800B42F0 (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"

s32 pp_font_size_set(s32 sel);

s32 pp_font_size_set(s32 sel)
{
    return nat_font_set_locked(sel);
}
