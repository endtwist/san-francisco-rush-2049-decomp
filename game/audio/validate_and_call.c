/*
 * validate_and_call — strncmp of two strings up to 15 characters, with a
 * null check.
 *
 * Returns -1 if either pointer is 0; otherwise returns the result of the
 * libc strncmp (ROM 0x800950AC) on the two strings with a length of 15.
 *
 * ROM: 0x80095120 (52 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

s32 pp_validate_and_call(const char *a, const char *b);

/* strncmp over at most 15 characters; -1 when either string is missing. The strings are heap text outside the native model, so
 * the libc call (ROM 0x800950AC) still takes their addresses. */
s32 pp_validate_and_call(const char *a, const char *b)
{
    if (a == NULL || b == NULL)
        return -1;
    return rom_strncmp(nat_map_n64(a), nat_map_n64(b), 15);
}

PPRet pp_thunk_validate_and_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_validate_and_call(a[0].v.i ? (const char *)nat_ptr(a[0].v.i) : NULL, a[1].v.i ? (const char *)nat_ptr(a[1].v.i) : NULL);
    return r;
}
const PPPortInfo pp_info_validate_and_call = { "validate_and_call", 0x80095120u, "ii", 'i', 32, pp_thunk_validate_and_call, 'g' };
