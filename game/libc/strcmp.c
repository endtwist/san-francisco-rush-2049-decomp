/*
 * strcmp — C library strcmp.
 *
 * Compares two strings byte by byte as unsigned values and returns the difference at
 * the first mismatch or at the terminator.
 *
 * ROM: 0x8008AD04 (68 bytes)
 * Native: two byte pointers; the thunk copies the strings into buffers (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

s32 pp_strcmp(const u8 *s1, const u8 *s2);

/* Difference of the bytes (unsigned) where the strings first differ or the first one ends. */
s32 pp_strcmp(const u8 *s1, const u8 *s2)
{
    while (*s1 != 0 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return (s32)*s1 - (s32)*s2;
}

PPRet pp_thunk_strcmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u8 *s1 = nb_load(a[0].v.i, nb_strlen(a[0].v.i) + 1, NULL), *s2 = nb_load(a[1].v.i, nb_strlen(a[1].v.i) + 1, NULL);
    r.i = (u32)pp_strcmp(s1, s2);
    nb_free(s1); nb_free(s2);
    return r;
}
const PPPortInfo pp_info_strcmp = { "strcmp", 0x8008AD04u, "ii", 'i', 32, pp_thunk_strcmp, 'g' };
