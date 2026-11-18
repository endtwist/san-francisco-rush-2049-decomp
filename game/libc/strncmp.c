/*
 * strncmp — C library strncmp.
 *
 * Compares up to n bytes of two strings and returns the difference of the bytes
 * where it stopped (a mismatch, a terminator or the n-th byte). Returns 0 when n is 0.
 *
 * ROM: 0x800950AC (116 bytes)
 * Native: two byte pointers; the thunk copies the strings (at most n bytes) into buffers (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

s32 pp_strncmp(const u8 *s1, const u8 *s2, u32 n);

/* Difference of the bytes (unsigned) where the first n bytes of the strings first differ, a string ends or the n-th byte is reached. */
s32 pp_strncmp(const u8 *s1, const u8 *s2, u32 n)
{
    if (n == 0)
        return 0;
    while (n > 1 && *s1 != 0 && *s1 == *s2) {
        s1++;
        s2++;
        n--;
    }
    return (s32)*s1 - (s32)*s2;
}

PPRet pp_thunk_strncmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 n = a[2].v.i, l1 = nb_strlen(a[0].v.i) + 1, l2 = nb_strlen(a[1].v.i) + 1;
    u8 *s1 = nb_load(a[0].v.i, l1 < n ? l1 : n, NULL), *s2 = nb_load(a[1].v.i, l2 < n ? l2 : n, NULL);
    r.i = (u32)pp_strncmp(s1, s2, n);
    nb_free(s1); nb_free(s2);
    return r;
}
const PPPortInfo pp_info_strncmp = { "strncmp", 0x800950ACu, "iii", 'i', 32, pp_thunk_strncmp, 'g' };
