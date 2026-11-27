/*
 * nat_vsprintf.c -- the C library's vsprintf of the boot segment (BSD vsprintf) with its float helpers __ecvt_internal
 * (the digits of %e %f %g), __round_helper (decimal rounding) and the exponent writer, on native
 * arguments (native/nat_vsprintf.h).
 *
 * The output, the format, the digit buffer, the sign byte and the exponent are byte pointers; the buffer, sign byte and padding blocks of the
 * ROM's 392-byte frame are locals. The constants the ROM reads from its data segment (the digit strings, "Inf", "NaN", "(null)", the two
 * rounding constants) are compiled in: they are fixed text of the boot segment, not state. The arguments come from an argument reader
 * (NatFormatArgs): the next word, double, string or int pointer, in the order the format asks for them.
 *
 * ROM: 0x80002CD0 vsprintf
 * ROM: 0x80003C3C __ecvt_internal (nat_ecvt_internal: ecvt_internal)
 * ROM: 0x80004674 __round_helper (nat_round_helper: round_helper)
 */
#include "native/nat_lib.h"
#include "native/nat_vsprintf.h"

static u8 *write_exponent(u8 *output, s32 exponent, s32 format);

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

/* The unsigned integer a %o %u %b %x %X conversion takes: a long, a short (the low halfword) or an int. */
static u32 arg_unsigned(const NatFormatArgs *args, u32 flags)
{
    u32 w = args->word(args->ctx);

    if (flags & FLAG_LONG)
        return w;
    if (flags & FLAG_SHORT)
        return (u32)(u16)w;
    return w;
}

/* The signed integer a %d %i %D conversion takes. */
static s32 arg_signed(const NatFormatArgs *args, u32 flags)
{
    u32 w = args->word(args->ctx);

    if (flags & FLAG_LONG)
        return (s32)w;
    if (flags & FLAG_SHORT)
        return (s32)(s16)w;
    return (s32)w;
}

/* `n` bytes of the block (16 bytes of blanks or zeros), copied 16 at a time; nothing for n <= 0. */
static u8 *emit_pad(u8 *out, const u8 *block, s32 n)
{
    if (n > 0) {
        while (n > 16) {
            nat_memcpy(out, block, 16);
            out += 16;
            n -= 16;
        }
        nat_memcpy(out, block, (u32)n);
        out += n;
    }
    return out;
}

/* The digits of an integer conversion (%d %o %u %b %x %p), written backwards from the end of `digits`. Sets *dprec to the precision, drops the zero-pad
 * flag when a precision is given, sets *cp to the first digit and returns the length. */
static s32 number_digits(u8 digits[DIGITS_MAX], u32 *flags, s32 prec, s32 *dprec, u32 value, s32 base, const u8 *xdigs, const u8 **cp)
{
    u8 *np = digits + DIGITS_MAX;

    if ((*dprec = prec) >= 0)
        *flags &= ~FLAG_ZERO;
    *cp = np;
    if (value != 0 || prec != 0) {
        switch (base) {
        case 0:
            do {
                *--np = (u8)((value & 7) + '0');
                value = value >> 3;
            } while (value);
            if ((*flags & FLAG_ALT) && *np != '0')
                *--np = '0';
            break;
        case 1:
            while (value >= 10) {
                *--np = (u8)(value % 10 + '0');
                value = value / 10;
            }
            *--np = (u8)(value + '0');
            break;
        case 2:
            do {
                *--np = xdigs[value & 15];
                value = value >> 4;
            } while (value);
            break;
        case 3:
            do {
                *--np = (u8)((value & 1) + '0');
                value = value >> 1;
            } while (value);
            break;
        default:
            *cp = text_bad_base;
            return (s32)nat_strlen((const char *)*cp);
        }
    }
    *cp = np;
    return (s32)(digits - *cp) + DIGITS_MAX;
}

/* The conversion specification after a '%': the flags, width, precision and length modifiers, read up to the conversion character, which
 * is returned. *fmt is left after it. */
static s32 parse_spec(const u8 **fmt, const NatFormatArgs *args, u32 *flags, s32 *width, s32 *prec, u8 *sign)
{
    const u8 *p = *fmt;
    s32 ch = *p++;

    for (;;) {
        s32 n;

        switch (ch) {
        case ' ':
            if (!*sign)
                *sign = ' ';
            break;
        case '#':
            *flags |= FLAG_ALT;
            break;
        case '*':
            if ((*width = (s32)args->word(args->ctx)) >= 0)
                break;
            *width = -*width;
            *flags |= FLAG_LEFT;
            break;
        case '-':
            *flags |= FLAG_LEFT;
            break;
        case '+':
            *sign = '+';
            break;
        case '.':
            if ((ch = *p++) == '*') {
                n = (s32)args->word(args->ctx);
                *prec = n < 0 ? -1 : n;
                break;
            }
            n = 0;
            while ((u32)(ch - '0') <= 9) {
                n = 10 * n + ch - '0';
                ch = *p++;
            }
            *prec = n < 0 ? -1 : n;
            continue;
        case '0':
            *flags |= FLAG_ZERO;
            break;
        case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
            n = 0;
            do {
                n = 10 * n + ch - '0';
                ch = *p++;
            } while ((u32)(ch - '0') <= 9);
            *width = n;
            continue;
        case 'L':
            *flags |= FLAG_LDBL;
            break;
        case 'h':
            *flags |= FLAG_SHORT;
            break;
        case 'l':
            *flags |= FLAG_LONG;
            break;
        default:
            *fmt = p;
            return ch;
        }
        ch = *p++;
    }
}

/* ends the output string; returns its length */
static s32 finish(u8 *fp, const u8 *output)
{
    *fp = 0;
    return (s32)nat_strlen((const char *)output);
}

/* vsprintf: formats into `output` (NUL terminated) and returns the length of the output string. */
s32 nat_format(u8 *output, const u8 *fmt, const NatFormatArgs *args)
{
    u8 digits[DIGITS_MAX];      /* the conversion buffer */
    u8 strbuf[NAT_FORMAT_STR_MAX];         /* the string of a %s conversion */
    u8 sign;                    /* the sign character to put before the number, or 0 */
    u8 float_sign;              /* __ecvt_internal's sign byte */
    u8 prefix[2];               /* "0x" */
    u8 *fp = output;
    const u8 *cp;
    const u8 *start;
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
    s32 dprec;
    s32 fieldsz;
    s32 realsz;
    s32 size;

    for (;;) {
        for (start = fmt; (ch = *fmt) != 0 && ch != '%'; fmt++)
            ;
        if ((n = (s32)(fmt - start)) != 0) {
            nat_memcpy(fp, start, (u32)n);
            fp += n;
            ret = ret + n;
        }
        if (ch == 0)
            return finish(fp, output);
        fmt++;
        flags = 0;
        dprec = 0;
        fpprec = 0;
        width = 0;
        prec = -1;
        sign = 0;
        ch = parse_spec(&fmt, args, &flags, &width, &prec, &sign);
        switch (ch) {
        case 'c':
            digits[0] = (u8)args->word(args->ctx);
            cp = digits;
            size = 1;
            sign = 0;
            break;
        case 'D':
            flags |= FLAG_LONG;
            /* fall through */
        case 'd':
        case 'i':
            ulong_arg = (u32)arg_signed(args, flags);
            if ((s32)ulong_arg < 0) {
                ulong_arg = -ulong_arg;
                sign = '-';
            }
            size = number_digits(digits, &flags, prec, &dprec, ulong_arg, 1, xdigs, &cp);
            break;
        case 'e': case 'E': case 'f': case 'g': case 'G':
            value = args->dbl(args->ctx);
            if (nat_dbl_is_inf(value)) {
                if (value < (f64)0)
                    sign = '-';
                cp = text_inf;
                size = 3;
                break;
            }
            if (nat_dbl_is_nan(value)) {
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
            size = nat_ecvt_internal(value, prec, (s32)flags, &float_sign, ch, digits, digits + DIGITS_MAX);
            if (float_sign)
                sign = '-';
            if (*cp == 0)
                cp++;
            break;
        case 'n': {
            s32 *count = args->count(args->ctx);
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
            ulong_arg = arg_unsigned(args, flags);
            sign = 0;
            size = number_digits(digits, &flags, prec, &dprec, ulong_arg, 0, xdigs, &cp);
            break;
        case 'p':
            ulong_arg = args->word(args->ctx);
            xdigs = digits_lower;
            flags |= FLAG_PREFIX;
            ch = 'x';
            sign = 0;
            size = number_digits(digits, &flags, prec, &dprec, ulong_arg, 2, xdigs, &cp);
            break;
        case 's':
            {   /* the string argument, copied (at most 1023 bytes) so the conversion reads a stable text */
                const u8 *str = args->str(args->ctx, strbuf);
                if (str == NULL) {
                    cp = text_null;
                } else {
                    u32 si = 0;
                    if (str != strbuf) {
                        while (si < NAT_FORMAT_STR_MAX - 1 && (strbuf[si] = str[si]) != 0)
                            si++;
                        strbuf[si] = 0;
                    }
                    cp = strbuf;
                }
            }
            if (prec >= 0) {
                const u8 *p = (const u8 *)nat_memchr(cp, 0, prec);
                if (p != NULL) {
                    size = (s32)(p - cp);
                    if (size > prec)
                        size = prec;
                } else
                    size = prec;
            } else
                size = (s32)nat_strlen((const char *)cp);
            sign = 0;
            break;
        case 'U':
            flags |= FLAG_LONG;
            /* fall through */
        case 'u':
            ulong_arg = arg_unsigned(args, flags);
            sign = 0;
            size = number_digits(digits, &flags, prec, &dprec, ulong_arg, 1, xdigs, &cp);
            break;
        case 'B':
        case 'b':
            ulong_arg = arg_unsigned(args, flags);
            sign = 0;
            size = number_digits(digits, &flags, prec, &dprec, ulong_arg, 3, xdigs, &cp);
            break;
        case 'X':
        case 'x':
            xdigs = ch == 'X' ? digits_upper : digits_lower;
            ulong_arg = arg_unsigned(args, flags);
            if ((flags & FLAG_ALT) && ulong_arg != 0)
                flags |= FLAG_PREFIX;
            sign = 0;
            size = number_digits(digits, &flags, prec, &dprec, ulong_arg, 2, xdigs, &cp);
            break;
        default:
            if (ch == 0)
                return finish(fp, output);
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
            nat_memcpy(fp, &sign, 1);
            fp += 1;
        } else if (flags & FLAG_PREFIX) {
            prefix[0] = '0';
            prefix[1] = (u8)ch;
            nat_memcpy(fp, prefix, 2);
            fp += 2;
        }
        if ((flags & (FLAG_LEFT | FLAG_ZERO)) == FLAG_ZERO)
            fp = emit_pad(fp, pad_zeros, width - realsz);
        fp = emit_pad(fp, pad_zeros, dprec - fieldsz);
        nat_memcpy(fp, cp, (u32)size);
        fp += size;
        fp = emit_pad(fp, pad_zeros, fpprec);
        if (flags & FLAG_LEFT)
            fp = emit_pad(fp, pad_blanks, width - realsz);
        ret = ret + (width > realsz ? width : realsz);
        *fp = 0;
    }
}

/* __ecvt_internal: the digits of `number` for %e %f %g into [startp, endp) (the first byte is left for a carry), `*signp` the sign; returns the length. */
s32 nat_ecvt_internal(f64 number, s32 prec, s32 flags, u8 *signp, s32 fmtch, u8 *startp, u8 *endp)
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
    fract = nat_modf(number, &ipart);
    t = ++startp;
    if (number >= 1.0) {
        for (p = endp - 1; ipart != 0.0; expo++) {
            part = nat_modf(ipart / (f64)10, &ipart);
            *p-- = (u8)('0' + pp_f2i_s32((part + ROUND_EPSILON) * (f64)10));
        }
    } else
        p = endp - 1;
    if (fmtch == 'g' || fmtch == 'G') {
        if (!prec)
            ++prec;
        if (expo > prec || (!expo && fract != 0.0 && fract < G_SMALL)) {
            /* the exponent form: %g becomes %e (or %E) and drops trailing zeros */
            --prec;
            fmtch = fmtch - 2;
            gformat = 1;
        }
    }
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
                    fract = nat_modf(fract * (f64)10, &part);
                    *t++ = (u8)('0' + pp_f2i_s32(part));
                } while (--prec && fract != 0.0);
            if (fract != 0.0)
                startp = nat_round_helper(fract, NULL, startp, t - 1, 0, signp);
        }
        for (; prec--; *t++ = '0')
            ;
        break;
    case 'e':
    case 'E':
        if (expo) {
            *t++ = *++p;
            if (prec || (flags & (s32)FLAG_ALT))
                *t++ = '.';
            for (; prec && ++p < endp; --prec)
                *t++ = *p;
            if (!prec && ++p < endp) {
                fract = (f64)0;
                startp = nat_round_helper((f64)0, &expo, startp, t - 1, *p, signp);
            }
            expo--;
        } else if (fract != 0.0) {
            for (expo = -1;; expo--) {
                fract = nat_modf(fract * (f64)10, &part);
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
                    fract = nat_modf(fract * (f64)10, &part);
                    *t++ = (u8)('0' + pp_f2i_s32(part));
                } while (--prec && fract != 0.0);
            if (fract != 0.0)
                startp = nat_round_helper(fract, &expo, startp, t - 1, 0, signp);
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
        t = write_exponent(t, expo, fmtch);
        break;
    case 'g':
    case 'G':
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
                    fract = nat_modf(fract * (f64)10, &part);
                    *t++ = (u8)('0' + pp_f2i_s32(part));
                } while (part == 0.0);
                while (--prec && fract != 0.0) {
                    fract = nat_modf(fract * (f64)10, &part);
                    *t++ = (u8)('0' + pp_f2i_s32(part));
                }
            }
            if (fract != 0.0)
                startp = nat_round_helper(fract, NULL, startp, t - 1, 0, signp);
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
u8 *nat_round_helper(f64 value, s32 *exponent, u8 *start, u8 *end, u8 nextDigit, u8 *sign)
{
    f64 next;
    if (value != 0.0) {
        nat_modf(value * 1.0e1, &next);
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
static u8 *write_exponent(u8 *output, s32 exponent, s32 format)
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


/* ---- the native argument list */

static u32 va_next_word(void *ctx)
{
    return va_arg(*(va_list *)ctx, u32);
}

static f64 va_next_double(void *ctx)
{
    return va_arg(*(va_list *)ctx, f64);
}

static const u8 *va_next_string(void *ctx, u8 *buf)
{
    (void)buf;
    return (const u8 *)va_arg(*(va_list *)ctx, const char *);
}

static s32 *va_next_count(void *ctx)
{
    return va_arg(*(va_list *)ctx, s32 *);
}

s32 nat_vsprintf(char *output, const char *fmt, va_list ap)
{
    NatFormatArgs args;
    va_list copy;
    s32 n;

    va_copy(copy, ap);
    args.ctx = &copy;
    args.word = va_next_word;
    args.dbl = va_next_double;
    args.str = va_next_string;
    args.count = va_next_count;
    n = nat_format((u8 *)output, (const u8 *)fmt, &args);
    va_end(copy);
    return n;
}

int nat_sprintf(char *dst, const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = nat_vsprintf(dst, fmt, ap);
    va_end(ap);
    return n;
}
