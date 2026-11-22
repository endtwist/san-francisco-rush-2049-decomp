/*
 * strstr — C library strstr.
 *
 * Returns the first position in the string arg0 where the string arg1 occurs, or 0.
 * An empty arg1 matches at arg0; an empty arg0 matches only an empty arg1.
 *
 * ROM: 0x800A464C (128 bytes)
 */
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"

const char *pp_strstr(const char *haystack, const char *needle);

/* strstr @ 0x800A464C: the first occurrence of needle in haystack, else NULL; an empty haystack matches only an empty needle
 * (C library semantics, which the game's loop has). */
const char *pp_strstr(const char *haystack, const char *needle)
{
    return strstr(haystack, needle);
}

/* the strings of the harness: copied up to the terminating NUL (the game's loop does not read past it) */
static u32 view_cstr(char *dst, u32 n64, u32 max)
{
    u32 i;
    for (i = 0; i + 1 < max; i++) {
        dst[i] = (char)(nat_word_get((n64 + i) & ~3u) >> (24 - 8 * ((n64 + i) & 3)));
        if (dst[i] == 0)
            return i;
    }
    dst[i] = 0;
    return i;
}
