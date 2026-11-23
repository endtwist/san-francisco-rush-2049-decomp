/*
 * memcmp — compares two byte buffers.
 *
 * Compares `count` bytes of two buffers and returns the difference of the first
 * pair of bytes that differ (unsigned), or 0 when all match. A count that is negative as a
 * signed word is 2^32 - |count| bytes.
 *
 * ROM: 0x800A1910 (300 bytes)
 */
#include "native/types.h"

s32 libc_memcmp(const u8 *left, const u8 *right, s32 count);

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
