/*
 * musyx_search.h -- the MusyX table search (sndBSearch, ROM 0x8001E864) on typed pointers.
 *
 * pp_sndBSearch searches `count` elements of `size` bytes from `base` for `key` with the comparison function `compare(key, element)`
 * (negative: search the lower part) and returns the matching element or NULL. The five comparators of the ROM (the sound data's tables
 * are searched by a 16-bit id) are the three functions below, which take the key as a pointer to its 16-bit id:
 *   snd_entry_id_compare   the id at byte 4 of an 8-byte curve, keymap or macro entry and of a 12-byte layer entry (CurveEntry layout)
 *   snd_sdir_compare       the identifier of a sample directory record (SampleRecord)
 *   snd_fx_compare         the key of an effect descriptor (FxDescriptor)
 */
#ifndef MUSYX_SEARCH_H
#define MUSYX_SEARCH_H
#include "native/types.h"

typedef s32 (*SndCompare)(const void *key, const void *element);

void *pp_sndBSearch(const void *key, const void *base, s32 count, s32 size, SndCompare compare);

s32 snd_entry_id_compare(const void *key, const void *element);
s32 snd_sdir_compare(const void *key, const void *element);
s32 snd_fx_compare(const void *key, const void *element);
#endif
