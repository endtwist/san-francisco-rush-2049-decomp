/*
 * vsprintf — registry thunks of the C library formatting routine and its float helpers (the native routines are in game/native/nat_vsprintf.c
 * and nat_libm.c), and the argument area of the N64 stack as an argument reader.
 *
 * ROM: 0x80002CD0  vsprintf
 * ROM: 0x800028A0  modf
 * ROM: 0x80003C3C  __ecvt_internal
 * ROM: 0x80004674  __round_helper
 *
 * The registry side hands over N64 addresses; the bytes and words they name are copied to host buffers, the native routine runs on them and
 * the changed bytes are written back. pp_vsprintf formats from NatVa, the argument area as the caller laid it out on its stack (the
 * big-endian argument words, read in the order the format asks for them, a double on an 8-byte boundary of the area as the O32 ABI places it; a
 * string argument is an N64 address word whose bytes are read through the address accessors, the pointer of %n is mapped to a host pointer).
 * Glue the integrator deletes with the registry.
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"
#include "native/nat_vsprintf.h"

/* The next 32-bit argument (the area is read as big-endian words). */
static u32 va_word(NatVa *va)
{
    const u8 *p;
    va->pos = (va->pos + 3u) & ~3u;
    va->pos += 4;
    if (va->pos > va->size)
        pp_fault("vsprintf: more arguments than the caller laid out", va->pos);
    p = va->bytes + va->pos - 4;
    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}

/* The next double argument (8-byte aligned in the area). */
static f64 va_double(NatVa *va)
{
    u64 bits;
    f64 d;
    u32 hi, lo;
    va->pos = (va->pos + 7u) & ~7u;
    hi = va_word(va);
    lo = va_word(va);
    bits = (u64)hi << 32 | lo;
    memcpy(&d, &bits, sizeof d);
    return d;
}

static u32 area_word(void *ctx) { return va_word((NatVa *)ctx); }
static f64 area_double(void *ctx) { return va_double((NatVa *)ctx); }

/* the bytes of the string at the address, through the address accessors (a host pointer into the member that holds them reads a word's bytes in host order) */
static const u8 *area_string(void *ctx, u8 *buf)
{
    u32 sa = va_word((NatVa *)ctx);
    u32 si = 0;
    if (sa == 0)
        return NULL;
    while (si < NAT_FORMAT_STR_MAX - 1 && (buf[si] = nb_get8(sa + si)) != 0)
        si++;
    buf[si] = 0;
    return buf;
}

/* the pointer of %n: a word of the caller's memory that the format stores a char, a halfword or a word into (the length modifier decides: the native
 * routine writes through a typed host pointer). Each %n gets a 4-byte host slot that starts as a known fill; the bytes it changed, read in host order, are
 * the value and the width, which the thunk stores into the image in big-endian order through the address accessors after the format ran. */
#define COUNT_SLOTS 8
static u8 count_slot[COUNT_SLOTS][4];
static u32 count_addr[COUNT_SLOTS];
static u32 count_used;

static s32 *area_count(void *ctx)
{
    u32 k = count_used < COUNT_SLOTS ? count_used : COUNT_SLOTS - 1u;

    count_used++;
    count_addr[k] = va_word((NatVa *)ctx);
    return (s32 *)count_slot[k];
}

s32 pp_vsprintf(u8 *output, const u8 *fmt, NatVa *va)
{
    NatFormatArgs args = { va, area_word, area_double, area_string, area_count };
    return nat_format(output, fmt, &args);
}

/* ---- thunks: the registry side hands over N64 addresses; the bytes and words they name are copied to host buffers and written back */

static void put_double(u32 a, f64 d)
{
    u64 bits;
    memcpy(&bits, &d, sizeof bits);
    nb_put_u32(a, (u32)(bits >> 32));
    nb_put_u32(a + 4, (u32)bits);
}

PPRet pp_thunk_modf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f64 integer_part = 0.0;
    r.d = nat_modf(a[0].v.d, &integer_part);
    if (a[1].v.i != 0)
        put_double(a[1].v.i, integer_part);
    return r;
}
const PPPortInfo pp_info_modf = { "modf", 0x800028A0u, "di", 'd', 32, pp_thunk_modf, 'g' };

/* The argument area is taken from the word before the first argument on: 128 bytes of the caller's frame, which the call reads as far as its format goes. */
#define VA_COPY_BYTES 128u
#define OUT_COPY_BYTES 4096u

PPRet pp_thunk_vsprintf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 phase = a[2].v.i & 7u;
    u8 *fmt = nb_load(a[1].v.i, nb_strlen(a[1].v.i) + 1, NULL);
    u8 *args = nb_load(a[2].v.i & ~7u, VA_COPY_BYTES, NULL);
    u8 *out = (u8 *)malloc(OUT_COPY_BYTES);
    u8 *probe = (u8 *)malloc(OUT_COPY_BYTES);
    NatVa va = { args, VA_COPY_BYTES, phase };
    NatVa va_probe = { args, VA_COPY_BYTES, phase };
    u32 n = 0;
    u8 count_a[COUNT_SLOTS][4];
    u32 stores = 0;

    /* the bytes the format wrote, an embedded NUL included (the result is only the length up to the first NUL), and the width of every %n store: the buffer
     * and the count slots are formatted into twice, filled with two different bytes, and every byte that differs from its fill was written */
    memset(out, 0xA5, OUT_COPY_BYTES);
    memset(probe, 0x5A, OUT_COPY_BYTES);
    memset(count_slot, 0xA5, sizeof count_slot);
    count_used = 0;
    r.i = (u32)pp_vsprintf(out, fmt, &va);
    stores = count_used < COUNT_SLOTS ? count_used : COUNT_SLOTS;
    memcpy(count_a, count_slot, sizeof count_a);
    memset(count_slot, 0x5A, sizeof count_slot);
    count_used = 0;
    pp_vsprintf(probe, fmt, &va_probe);
    for (u32 i = 0; i < OUT_COPY_BYTES; i++)
        if (out[i] != 0xA5 || probe[i] != 0x5A)
            n = i + 1;
    for (u32 i = 0; i < n; i++)
        nb_put8(a[0].v.i + i, out[i]);
    for (u32 k = 0; k < stores; k++) {
        u32 width = 0;

        for (u32 i = 0; i < 4; i++)
            if (count_a[k][i] != 0xA5 || count_slot[k][i] != 0x5A)
                width = i + 1;
        for (u32 i = 0; i < width; i++)                     /* the value in host order, stored big-endian: the high byte of the width first */
            nb_put8(count_addr[k] + (width - 1 - i), count_a[k][i]);
    }
    free(probe);
    free(out);
    nb_free(args);
    nb_free(fmt);
    return r;
}
const PPPortInfo pp_info_vsprintf = { "vsprintf", 0x80002CD0u, "iii", 'i', 32, pp_thunk_vsprintf, 'g' };

PPRet pp_thunk___ecvt_internal(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 n = a[6].v.i - a[5].v.i;
    u8 *orig;
    u8 *window = nb_load(a[5].v.i, n, &orig);
    u8 sign = nb_get8(a[3].v.i);
    u8 sign_in = sign;
    r.i = (u32)nat_ecvt_internal(a[0].v.d, (s32)a[1].v.i, (s32)a[2].v.i, &sign, (s32)a[4].v.i, window, window + n);
    nb_store(a[5].v.i, window, orig, n);
    if (sign != sign_in)
        nb_put8(a[3].v.i, sign);
    nb_free(window);
    free(orig);
    return r;
}
const PPPortInfo pp_info___ecvt_internal = { "__ecvt_internal", 0x80003C3Cu, "diiiiii", 'i', 32, pp_thunk___ecvt_internal, 'g' };

PPRet pp_thunk___round_helper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 from = a[2].v.i - 1u;                /* a carry out of the first digit is written one byte before it */
    u32 n = a[3].v.i - a[2].v.i + 2u;
    u8 *orig;
    u8 *window = nb_load(from, n, &orig);
    u8 sign = nb_get8(a[5].v.i);
    u8 sign_in = sign;
    s32 exponent = 0;
    u8 *start = nat_round_helper(a[0].v.d, a[1].v.i != 0 ? &exponent : NULL, window + 1, window + n - 1, (u8)a[4].v.i, &sign);

    /* the original reads and stores the exponent word only when the carry leaves the first digit: the word is read, and written back, only then (a pointer
     * the carry never reaches is passed on unread); the run is made again on the real word */
    if (a[1].v.i != 0 && exponent != 0) {
        memcpy(window, orig, n);
        sign = sign_in;
        exponent = (s32)nb_get_u32(a[1].v.i);
        start = nat_round_helper(a[0].v.d, &exponent, window + 1, window + n - 1, (u8)a[4].v.i, &sign);
        nb_put_u32(a[1].v.i, (u32)exponent);
    }
    r.i = from + (u32)(start - window);
    nb_store(from, window, orig, n);
    if (sign != sign_in)
        nb_put8(a[5].v.i, sign);
    nb_free(window);
    free(orig);
    return r;
}
const PPPortInfo pp_info___round_helper = { "__round_helper", 0x80004674u, "diiiii", 'i', 32, pp_thunk___round_helper, 'g' };
