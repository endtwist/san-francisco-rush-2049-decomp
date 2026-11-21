/*
 * vsprintf — the C library formatting routine with its float helpers.
 *
 * The BSD vsprintf (buf, fmt, va_list) of the boot segment, whose decomp name is "fcvt",
 * together with the float conversion it uses: modf, __ecvt_internal (digit generation for %e, %f
 * and %g), __round_helper (decimal rounding) and a file-private exponent writer.
 *
 * ROM: 0x80002CD0  vsprintf
 * ROM: 0x800028A0  modf
 * ROM: 0x80003C3C  __ecvt_internal
 * ROM: 0x80004674  __round_helper
 *
 * Native: byte pointers for the output, the format, the digit buffer, the sign byte and the exponent. The arguments are what the caller laid out on
 * its stack (NatVa: the big-endian argument words, read in the order the format asks for, a double on an 8-byte boundary of the argument area as the
 * O32 ABI places it). The buffer, sign byte and padding blocks of the ROM's 392-byte frame are locals; the constants the ROM reads from its data
 * segment (the digit strings, "Inf", "NaN", "(null)", the two rounding constants) are compiled in: they are fixed text of the boot segment, not state.
 * A string argument is an N64 address word whose bytes are read through the address accessors (nb_get8) into a buffer of the call; the pointer of %n is mapped to a host pointer (nat_map_host).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include <math.h>

/* The arguments of a formatted call: `bytes` holds the argument area as the N64 stack has it (big-endian words), `pos` the byte offset of the next
 * argument (it starts at the offset of the area's first word within an 8-byte block, so doubles align as on the N64). */
typedef struct NatVa {
    const u8 *bytes;
    u32 size;
    u32 pos;
} NatVa;

f64 pp_modf(f64 input, f64 *ip);
s32 pp_vsprintf(u8 *output, const u8 *fmt, NatVa *va);
s32 pp___ecvt_internal(f64 number, s32 prec, s32 flags, u8 *signp, s32 fmtch, u8 *startp, u8 *endp);
u8 *pp___round_helper(f64 value, s32 *exponent, u8 *start, u8 *end, u8 nextDigit, u8 *sign);
static u8 *pp___write_exponent(u8 *output, s32 exponent, s32 format);
u8 *pp_memcpy(u8 *s1, const u8 *s2, u32 n);
u32 pp_strlen(const u8 *str);
const u8 *pp_memchr(const u8 *src, u32 c, s32 count);

#define FLAG_LONG 1u        /* l */
#define FLAG_LDBL 2u        /* L */
#define FLAG_SHORT 4u       /* h */
#define FLAG_ALT 8u         /* # */
#define FLAG_LEFT 16u       /* - */
#define FLAG_ZERO 32u       /* 0 */
#define FLAG_PREFIX 64u     /* 0x prefix */
#define DIGITS_MAX 348      /* 308 + 39 + 1: the largest conversion buffer */

static const u8 pad_blanks[17] = "                ";
static const u8 pad_zeros[17] = "0000000000000000";
static const u8 text_inf[] = "Inf";
static const u8 text_nan[] = "NaN";
static const u8 text_null[] = "(null)";
static const u8 digits_lower[] = "0123456789abcdef";
static const u8 digits_upper[] = "0123456789ABCDEF";
static const u8 text_bad_base[] = "bug in vsprintf: bad base";
#define ROUND_EPSILON 0.01      /* gPerspFov in the model: the constant the digit extraction adds before truncating */
#define G_SMALL 0.0001          /* gPerspAspect: below this a %g value takes the exponent form */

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

/* The unsigned integer a %o %u %b %x %X conversion takes: a long, a short (the low halfword) or an int. */
static u32 va_unsigned(NatVa *va, u32 flags)
{
    if (flags & FLAG_LONG)
        return va_word(va);
    if (flags & FLAG_SHORT)
        return (u32)(u16)va_word(va);
    return va_word(va);
}

/* The signed integer a %d %i %D conversion takes. */
static s32 va_signed(NatVa *va, u32 flags)
{
    if (flags & FLAG_LONG)
        return (s32)va_word(va);
    if (flags & FLAG_SHORT)
        return (s32)(s16)va_word(va);
    return (s32)va_word(va);
}

/* `n` bytes of the block (16 bytes of blanks or zeros), copied 16 at a time; nothing for n <= 0. */
static u8 *emit_pad(u8 *out, const u8 *block, s32 n)
{
    if (n > 0) {
        while (n > 16) {
            pp_memcpy(out, block, 16);
            out += 16;
            n -= 16;
        }
        pp_memcpy(out, block, (u32)n);
        out += n;
    }
    return out;
}

/* modf @ 0x800028A0: the integer part goes to *ip, the fractional part is returned, both with the sign of the input; |input| >= 2^52 is all integer. */
f64 pp_modf(f64 input, f64 *ip)
{
    f64 ax;
    f64 t;
    f64 x = input;
    ax = x > 0.0 ? x : -x;
    if (ax >= 4503599627370496.0) {
        *ip = x;
        return 0.0;
    } else {
        t = ax + 4503599627370496.0;
        t = t - 4503599627370496.0;
        if (ax < t)
            t = t - 1.0;
        if (!(t > 0.0))
            t = -t;
    }
    if (x - t == 1.0)
        t = t + 1.0;
    if (x >= 0.0) {
        *ip = t;
        return x - t;
    } else {
        *ip = -t;
        return x + t;
    }
}

#define STR_MAX 1024u

/* fcvt @ 0x80002CD0 (vsprintf): formats into `output` (NUL terminated) and returns the length of the output string. */
s32 pp_vsprintf(u8 *output, const u8 *fmt, NatVa *va)
{
    u8 digits[DIGITS_MAX];      /* the conversion buffer (the ROM's frame bytes 8..355) */
    u8 strbuf[STR_MAX];         /* the string of a %s conversion */
    u8 sign;                    /* the sign character to put before the number, or 0 */
    u8 float_sign;              /* __ecvt_internal's sign byte */
    u8 prefix[2];               /* "0x" */
    u8 *fp = output;
    const u8 *cp;
    const u8 *start;
    u8 *np;                     /* the digit being written, backwards from the end of the buffer */
    const u8 *xdigs = NULL;
    s32 ch;
    s32 n;
    u32 flags;
    s32 ret = 0;
    s32 width;
    s32 prec;
    f64 value;
    s32 fpprec;
    u32 ulong_arg;
    s32 base;
    s32 dprec;
    s32 fieldsz;
    s32 realsz;
    s32 size;
    for (;;) {
        for (start = fmt; (ch = *fmt) != 0 && ch != '%'; fmt++)
            ;
        if ((n = (s32)(fmt - start)) != 0) {
            pp_memcpy(fp, start, (u32)n);
            fp += n;
            ret = ret + n;
        }
        if (ch == 0)
            goto done;
        fmt++;
        flags = 0;
        dprec = 0;
        fpprec = 0;
        width = 0;
        prec = -1;
        sign = 0;
rflag:
        ch = *fmt++;
reswitch:
        switch (ch) {
        case ' ':
            if (!sign)
                sign = ' ';
            goto rflag;
        case '#':
            flags |= FLAG_ALT;
            goto rflag;
        case '*':
            if ((width = (s32)va_word(va)) >= 0)
                goto rflag;
            width = -width;
            /* fall through */
        case '-':
            flags |= FLAG_LEFT;
            goto rflag;
        case '+':
            sign = '+';
            goto rflag;
        case '.':
            if ((ch = *fmt++) == '*') {
                n = (s32)va_word(va);
                prec = n < 0 ? -1 : n;
                goto rflag;
            }
            n = 0;
            while ((u32)(ch - '0') <= 9) {
                n = 10 * n + ch - '0';
                ch = *fmt++;
            }
            prec = n < 0 ? -1 : n;
            goto reswitch;
        case '0':
            flags |= FLAG_ZERO;
            goto rflag;
        case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
            n = 0;
            do {
                n = 10 * n + ch - '0';
                ch = *fmt++;
            } while ((u32)(ch - '0') <= 9);
            width = n;
            goto reswitch;
        case 'L':
            flags |= FLAG_LDBL;
            goto rflag;
        case 'h':
            flags |= FLAG_SHORT;
            goto rflag;
        case 'l':
            flags |= FLAG_LONG;
            goto rflag;
        case 'c':
            digits[0] = (u8)va_word(va);
            cp = digits;
            size = 1;
            sign = 0;
            break;
        case 'D':
            flags |= FLAG_LONG;
            /* fall through */
        case 'd':
        case 'i':
            ulong_arg = (u32)va_signed(va, flags);
            if ((s32)ulong_arg < 0) {
                ulong_arg = -ulong_arg;
                sign = '-';
            }
            base = 1;
            goto number;
        case 'e': case 'E': case 'f': case 'g': case 'G':
            value = va_double(va);
            if (isinf(value)) {
                if (value < (f64)0)
                    sign = '-';
                cp = text_inf;
                size = 3;
                break;
            }
            if (isnan(value)) {
                cp = text_nan;
                size = 3;
                break;
            }
            if (prec > 39) {
                if ((ch != 'g' && ch != 'G') || (flags & FLAG_ALT))
                    fpprec = prec - 39;
                prec = 39;
            } else if (prec == -1)
                prec = 6;
            cp = digits;
            digits[0] = 0;
            size = pp___ecvt_internal(value, prec, (s32)flags, &float_sign, ch, digits, digits + DIGITS_MAX);
            if (float_sign)
                sign = '-';
            if (*cp == 0)
                cp++;
            break;
        case 'n': {
            s32 *count = (s32 *)nat_map_host(va_word(va));
            if (flags & FLAG_SHORT)
                *(s16 *)count = (s16)ret;
            else
                *count = ret;
            continue;
        }
        case 'O':
            flags |= FLAG_LONG;
            /* fall through */
        case 'o':
            ulong_arg = va_unsigned(va, flags);
            base = 0;
            goto nosign;
        case 'p':
            ulong_arg = va_word(va);
            base = 2;
            xdigs = digits_lower;
            flags |= FLAG_PREFIX;
            ch = 'x';
            goto nosign;
        case 's':
            {   /* the bytes of the string at the address, through the address accessors (a host pointer into the member that holds them reads a word's bytes in host order) */
                u32 sa = va_word(va);
                u32 si = 0;
                if (sa == 0) {
                    cp = text_null;
                } else {
                    while (si < STR_MAX - 1 && (strbuf[si] = nb_get8(sa + si)) != 0)
                        si++;
                    strbuf[si] = 0;
                    cp = strbuf;
                }
            }
            if (prec >= 0) {
                const u8 *p = pp_memchr(cp, 0, prec);
                if (p != NULL) {
                    size = (s32)(p - cp);
                    if (size > prec)
                        size = prec;
                } else
                    size = prec;
            } else
                size = (s32)pp_strlen(cp);
            sign = 0;
            break;
        case 'U':
            flags |= FLAG_LONG;
            /* fall through */
        case 'u':
            ulong_arg = va_unsigned(va, flags);
            base = 1;
            goto nosign;
        case 'B':
        case 'b':
            ulong_arg = va_unsigned(va, flags);
            base = 3;
            goto nosign;
        case 'X':
            xdigs = digits_upper;
            goto hex;
        case 'x':
            xdigs = digits_lower;
hex:
            ulong_arg = va_unsigned(va, flags);
            base = 2;
            if ((flags & FLAG_ALT) && ulong_arg != 0)
                flags |= FLAG_PREFIX;
nosign:
            sign = 0;
number:
            if ((dprec = prec) >= 0)
                flags &= ~FLAG_ZERO;
            np = digits + DIGITS_MAX;
            cp = np;
            if (ulong_arg != 0 || prec != 0) {
                switch (base) {
                case 0:
                    do {
                        *--np = (u8)((ulong_arg & 7) + '0');
                        ulong_arg = ulong_arg >> 3;
                    } while (ulong_arg);
                    if ((flags & FLAG_ALT) && *np != '0')
                        *--np = '0';
                    break;
                case 1:
                    while (ulong_arg >= 10) {
                        *--np = (u8)(ulong_arg % 10 + '0');
                        ulong_arg = ulong_arg / 10;
                    }
                    *--np = (u8)(ulong_arg + '0');
                    break;
                case 2:
                    do {
                        *--np = xdigs[ulong_arg & 15];
                        ulong_arg = ulong_arg >> 4;
                    } while (ulong_arg);
                    break;
                case 3:
                    do {
                        *--np = (u8)((ulong_arg & 1) + '0');
                        ulong_arg = ulong_arg >> 1;
                    } while (ulong_arg);
                    break;
                default:
                    cp = text_bad_base;
                    size = (s32)pp_strlen(cp);
                    goto skipsize;
                }
            }
            cp = np;
            size = (s32)(digits - cp) + DIGITS_MAX;
skipsize:
            break;
        default:
            if (ch == 0)
                goto done;
            cp = digits;
            digits[0] = (u8)ch;
            size = 1;
            sign = 0;
            break;
        }
        fieldsz = size + fpprec;
        if (sign)
            fieldsz++;
        else if (flags & FLAG_PREFIX)
            fieldsz = fieldsz + 2;
        realsz = dprec > fieldsz ? dprec : fieldsz;
        if ((flags & (FLAG_LEFT | FLAG_ZERO)) == 0)
            fp = emit_pad(fp, pad_blanks, width - realsz);
        if (sign) {
            pp_memcpy(fp, &sign, 1);
            fp += 1;
        } else if (flags & FLAG_PREFIX) {
            prefix[0] = '0';
            prefix[1] = (u8)ch;
            pp_memcpy(fp, prefix, 2);
            fp += 2;
        }
        if ((flags & (FLAG_LEFT | FLAG_ZERO)) == FLAG_ZERO)
            fp = emit_pad(fp, pad_zeros, width - realsz);
        fp = emit_pad(fp, pad_zeros, dprec - fieldsz);
        pp_memcpy(fp, cp, (u32)size);
        fp += size;
        fp = emit_pad(fp, pad_zeros, fpprec);
        if (flags & FLAG_LEFT)
            fp = emit_pad(fp, pad_blanks, width - realsz);
        ret = ret + (width > realsz ? width : realsz);
        *fp = 0;
    }
done:
    *fp = 0;
    return (s32)pp_strlen(output);
}

/* __ecvt_internal @ 0x80003C3C: the digits of `number` for %e %f %g into [startp, endp) (the first byte is left for a carry), `*signp` the sign; returns the length. */
s32 pp___ecvt_internal(f64 number, s32 prec, s32 flags, u8 *signp, s32 fmtch, u8 *startp, u8 *endp)
{
    u8 *p;
    u8 *t;
    f64 fract;
    f64 ipart;       /* the integer part being peeled digit by digit */
    f64 part;        /* the integer part of the digit just produced */
    s32 expo = 0;    /* the decimal exponent */
    s32 dotrim;
    s32 gformat = 0;
    dotrim = 0;
    if (number < (f64)0) {
        number = -number;
        *signp = '-';
    } else
        *signp = 0;
    fract = pp_modf(number, &ipart);
    t = ++startp;
    if (number >= 1.0) {
        for (p = endp - 1; ipart != 0.0; expo++) {
            part = pp_modf(ipart / (f64)10, &ipart);
            *p-- = (u8)('0' + pp_f2i_s32((part + ROUND_EPSILON) * (f64)10));
        }
    } else
        p = endp - 1;
    switch (fmtch) {
    case 'f':
        if (expo)
            for (; ++p < endp; *t++ = *p)
                ;
        else
            *t++ = '0';
        if (prec || (flags & (s32)FLAG_ALT))
            *t++ = '.';
        if (fract != 0.0) {
            if (prec)
                do {
                    fract = pp_modf(fract * (f64)10, &part);
                    *t++ = (u8)('0' + pp_f2i_s32(part));
                } while (--prec && fract != 0.0);
            if (fract != 0.0)
                startp = pp___round_helper(fract, NULL, startp, t - 1, 0, signp);
        }
        for (; prec--; *t++ = '0')
            ;
        break;
    case 'e':
    case 'E':
eformat:
        if (expo) {
            *t++ = *++p;
            if (prec || (flags & (s32)FLAG_ALT))
                *t++ = '.';
            for (; prec && ++p < endp; --prec)
                *t++ = *p;
            if (!prec && ++p < endp) {
                fract = (f64)0;
                startp = pp___round_helper((f64)0, &expo, startp, t - 1, *p, signp);
            }
            expo--;
        } else if (fract != 0.0) {
            for (expo = -1;; expo--) {
                fract = pp_modf(fract * (f64)10, &part);
                if (part != 0.0)
                    break;
            }
            *t++ = (u8)('0' + pp_f2i_s32(part));
            if (prec || (flags & (s32)FLAG_ALT))
                *t++ = '.';
        } else {
            *t++ = '0';
            if (prec || (flags & (s32)FLAG_ALT))
                *t++ = '.';
        }
        if (fract != 0.0) {
            if (prec)
                do {
                    fract = pp_modf(fract * (f64)10, &part);
                    *t++ = (u8)('0' + pp_f2i_s32(part));
                } while (--prec && fract != 0.0);
            if (fract != 0.0)
                startp = pp___round_helper(fract, &expo, startp, t - 1, 0, signp);
        }
        for (; prec--; *t++ = '0')
            ;
        if (gformat && !(flags & (s32)FLAG_ALT)) {
            while (t > startp && *--t == '0')
                ;
            if (*t == '.')
                --t;
            ++t;
        }
        t = pp___write_exponent(t, expo, fmtch);
        break;
    case 'g':
    case 'G':
        if (!prec)
            ++prec;
        if (expo > prec || (!expo && fract != 0.0 && fract < G_SMALL)) {
            --prec;
            fmtch = fmtch - 2;
            gformat = 1;
            goto eformat;
        }
        if (expo)
            for (; ++p < endp; *t++ = *p, --prec)
                ;
        else
            *t++ = '0';
        if (prec || (flags & (s32)FLAG_ALT)) {
            dotrim = 1;
            *t++ = '.';
        } else
            dotrim = 0;
        if (fract != 0.0) {
            if (prec) {
                do {
                    fract = pp_modf(fract * (f64)10, &part);
                    *t++ = (u8)('0' + pp_f2i_s32(part));
                } while (part == 0.0);
                while (--prec && fract != 0.0) {
                    fract = pp_modf(fract * (f64)10, &part);
                    *t++ = (u8)('0' + pp_f2i_s32(part));
                }
            }
            if (fract != 0.0)
                startp = pp___round_helper(fract, NULL, startp, t - 1, 0, signp);
        }
        if (flags & (s32)FLAG_ALT)
            for (; prec--; *t++ = '0')
                ;
        else if (dotrim) {
            while (t > startp && *--t == '0')
                ;
            if (*t != '.')
                ++t;
        }
    }
    return (s32)(t - startp);
}

/* __round_helper @ 0x80004674: rounds the digit string [start, end] up when the next digit (taken from `value` * 10, or `nextDigit` when value is 0) is above 4, carrying through nines (a new leading '1' goes at start - 1, or into *exponent when it is given); a negative number whose digits all round to zero loses its sign. Returns the (possibly moved) start. */
u8 *pp___round_helper(f64 value, s32 *exponent, u8 *start, u8 *end, u8 nextDigit, u8 *sign)
{
    f64 next;
    if (value != 0.0) {
        pp_modf(value * 1.0e1, &next);
    } else {
        next = (f64)(nextDigit - '0');
    }
    if (next > 4.0) {
        for (;; --end) {
            if (*end == '.')
                end--;
            *end = (u8)(*end + 1);
            if (*end <= '9')
                break;
            *end = '0';
            if (end == start) {
                if (exponent != NULL) {
                    *end = '1';
                    *exponent = *exponent + 1;
                } else {
                    *--end = '1';
                    --start;
                }
                break;
            }
        }
    } else if (*sign == '-') {
        for (;; --end) {
            if (*end == '.')
                end--;
            if (*end != '0')
                break;
            if (end == start)
                *sign = 0;
        }
    }
    return start;
}

/* __write_exponent @ 0x80004878: writes the exponent letter, its sign and at least two digits at `output`; returns the end. */
static u8 *pp___write_exponent(u8 *output, s32 exponent, s32 format)
{
    u8 buffer[308];
    u8 *digit;
    *output++ = (u8)format;
    if (exponent < 0) {
        exponent = -exponent;
        *output++ = '-';
    } else
        *output++ = '+';
    digit = buffer + 308;
    if (exponent > 9) {
        do {
            *--digit = (u8)(exponent % 10 + '0');
        } while ((exponent = exponent / 10) > 9);
        *--digit = (u8)(exponent + '0');
        for (; digit < buffer + 308; *output++ = *digit++)
            ;
    } else {
        *output++ = '0';
        *output++ = (u8)(exponent + '0');
    }
    return output;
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
    r.d = pp_modf(a[0].v.d, &integer_part);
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
    u8 *out = (u8 *)calloc(OUT_COPY_BYTES, 1);
    NatVa va = { args, VA_COPY_BYTES, phase };
    u32 n;
    r.i = (u32)pp_vsprintf(out, fmt, &va);
    n = pp_strlen(out) + 1;
    for (u32 i = 0; i < n; i++)
        nb_put8(a[0].v.i + i, out[i]);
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
    r.i = (u32)pp___ecvt_internal(a[0].v.d, (s32)a[1].v.i, (s32)a[2].v.i, &sign, (s32)a[4].v.i, window, window + n);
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
    s32 exponent = a[1].v.i != 0 ? (s32)nb_get_u32(a[1].v.i) : 0;
    u8 *start = pp___round_helper(a[0].v.d, a[1].v.i != 0 ? &exponent : NULL, window + 1, window + n - 1, (u8)a[4].v.i, &sign);
    r.i = from + (u32)(start - window);
    nb_store(from, window, orig, n);
    if (sign != sign_in)
        nb_put8(a[5].v.i, sign);
    if (a[1].v.i != 0)
        nb_put_u32(a[1].v.i, (u32)exponent);
    nb_free(window);
    free(orig);
    return r;
}
const PPPortInfo pp_info___round_helper = { "__round_helper", 0x80004674u, "diiiii", 'i', 32, pp_thunk___round_helper, 'g' };
