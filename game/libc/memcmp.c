/*
 * memcmp — C library memcmp.
 *
 * Compares `count` bytes of two buffers and returns the difference of the first
 * pair of bytes that differ (unsigned), or 0 when all match.
 *
 * ROM: 0x800A1910 (300 bytes)
 * Native: two byte pointers; the thunk copies the bytes into buffers (nat_nb.h), 256 at a time and no further than the first difference, as the ROM reads them
 * (a count that is negative as a signed word is 2^32 - |count| bytes there).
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
    u32 left = a[0].v.i, right = a[1].v.i;
    u32 remaining = a[2].v.i;   /* the ROM counts a signed word down to zero: a negative count is 2^32 - |count| bytes, and the loop never reads past the first difference */
    s32 diff = 0;

    while (remaining != 0 && diff == 0) {
        u32 n = remaining < 256u ? remaining : 256u;
        u8 *l = nb_load(left, n, NULL), *rt = nb_load(right, n, NULL);

        diff = libc_memcmp(l, rt, (s32)n);
        nb_free(l); nb_free(rt);
        left += n; right += n; remaining -= n;
    }
    r.i = (u32)diff;
    return r;
}
const PPPortInfo pp_info_memcmp = { "memcmp", 0x800A1910u, "iii", 'i', 32, pp_thunk_memcmp, 'g' };
