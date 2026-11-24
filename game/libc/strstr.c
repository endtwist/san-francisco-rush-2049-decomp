/*
 * strstr — finds a substring.
 *
 * Returns the first position in `haystack` where `needle` occurs, or NULL. An empty needle
 * matches at the start of the haystack; an empty haystack matches only an empty needle (the C
 * library's semantics, which the original loop has).
 *
 * ROM: 0x800A464C (128 bytes)
 */
#include <string.h>
#include "native/types.h"

const char *pp_strstr(const char *haystack, const char *needle);

const char *pp_strstr(const char *haystack, const char *needle)
{
    return strstr(haystack, needle);
}
