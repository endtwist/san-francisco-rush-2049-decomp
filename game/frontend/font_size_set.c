/*
 * font_size_set — selects a font under the text lock.
 *
 * Takes the font lock, calls text_font_set with sel, releases the lock and returns the previous font (font_set_guarded is that sequence).
 *
 * ROM: 0x800B42F0 (112 bytes)
 */
#include "native/mutexes.h"

s32 pp_font_size_set(s32 sel)
{
    return font_set_guarded(sel);
}
