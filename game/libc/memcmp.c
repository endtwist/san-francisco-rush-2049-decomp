/*
 * memcmp — C library memcmp.
 *
 * Compares `count` bytes of two buffers and returns the difference of the first
 * pair of bytes that differ (unsigned), or 0 when all match.
 *
 * ROM: 0x800A1910 (300 bytes)
 * Native: two byte pointers; the thunk copies the bytes into buffers (nat_nb.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

s32 libc_memcmp(const u8 *left, const u8 *right, s32 count);

/* Difference (as unsigned bytes) of the first differing pair of the first `count` bytes, else 0. */
s32 libc_memcmp(const u8 *left, const u8 *right, s32 count)
{
    if (count != 0) {
        do {
            if (*left != *right)
                return (s32)*left - (s32)*right;
            left++;
            right++;
        } while (--count != 0);
    }
    return 0;
}

PPRet pp_thunk_memcmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s32 count = (s32)a[2].v.i;
    u32 n = count > 0 ? (u32)count : 0;
    u8 *left = nb_load(a[0].v.i, n, NULL), *right = nb_load(a[1].v.i, n, NULL);
    r.i = (u32)libc_memcmp(left, right, count);
    nb_free(left); nb_free(right);
    return r;
}
const PPPortInfo pp_info_memcmp = { "memcmp", 0x800A1910u, "iii", 'i', 32, pp_thunk_memcmp, 'g' };
