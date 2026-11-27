/*
 * nat_libc.c -- the C library routines of the boot segment on typed pointers (nat_lib.h): memcpy, memset, memchr, strlen, bcopy, bcmp and the
 * RSP status read. The ROM bodies are byte loops (the word and halfword phases of the assembly only change the order of the same stores), so
 * these are byte loops too: an overlapping memcpy repeats bytes exactly as the ROM's does.
 */
#include "native/nat_lib.h"

/* ROM: 0x80007C68 memcpy: one byte at a time, front to back; returns dst. */
void *nat_memcpy(void *dst, const void *src, u32 n)
{
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;

    while (n > 0) {
        *d = *s;
        d++;
        s++;
        n--;
        __asm__ volatile("" ::: "memory");      /* keep the loop a loop: a library memcpy would not repeat the bytes of an overlap */
    }
    return dst;
}

/* ROM: 0x80002790 memset: the low byte of c into n bytes; returns dst. */
void *nat_memset(void *dst, s32 c, u32 n)
{
    u8 *p = (u8 *)dst;

    while (n-- > 0)
        *p++ = (u8)c;
    return dst;
}

/* ROM: 0x80002730 memchr: the first of the `count` bytes at src that equals c (compared as an unsigned word), or NULL. The count is
 * unsigned: a negative word is a count of 2^32 minus its magnitude, and the search ends at the first match like any other. */
const void *nat_memchr(const void *src, u32 c, u32 count)
{
    const u8 *p = (const u8 *)src;

    while (count--) {
        if (*p == c)
            return p;
        p++;
    }
    return NULL;
}

/* ROM: 0x80007C40 strlen */
u32 nat_strlen(const char *s)
{
    const char *p = s;

    while (*p != 0)
        p++;
    return (u32)(p - s);
}

/* ROM: 0x8000D2B0 bcopy (src, dst, n) -> dst. The ROM copies forward when dst < src or dst >= src + n, else backward from the end, so every
 * overlap leaves what a memmove leaves. n < 0 makes the ROM's byte loop run until the address wraps (the game would crash): a fault. */
void *nat_bcopy(const void *src, void *dst, s32 n)
{
    const u8 *s = (const u8 *)src;
    u8 *d = (u8 *)dst;
    u32 i;

    if (n == 0 || src == dst)
        return dst;
    if (n < 0)
        pp_fault("bcopy: negative length (the ROM's byte loop runs off the end of memory)", (u32)n);   /* the fault names the length */
    if ((uintptr_t)d < (uintptr_t)s || !((uintptr_t)d < (uintptr_t)s + (uintptr_t)n)) {
        for (i = 0; i < (u32)n; i++)
            d[i] = s[i];
    } else {
        for (i = (u32)n; i-- > 0;)
            d[i] = s[i];
    }
    return dst;
}

/* ROM: 0x8000F8D0 bcmp: 0 when the first n bytes are equal (or n <= 0), else 1. */
s32 nat_bcmp(const void *a, const void *b, s32 n)
{
    const u8 *pa = (const u8 *)a;
    const u8 *pb = (const u8 *)b;
    s32 i;

    for (i = 0; i < n; i++) {
        if (pa[i] != pb[i])
            return 1;
    }
    return 0;
}

/* ROM: 0x8000D2A0 __osSpGetStatus (the inventory's "bzero_alt"): `lw v0, SP_STATUS_REG`. Its only caller is osSpTaskYielded, which the platform layer
 * replaces; the host has no RSP status register and reports SP_STATUS_HALT (1): halted, never YIELDED (0x100) or TASKDONE (0x80), because tasks
 * complete atomically. */
u32 __osSpGetStatus(void)
{
    return 1;
}

u32 nat_sp_status(void)
{
    return __osSpGetStatus();
}
