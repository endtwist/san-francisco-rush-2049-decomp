/*
 * nat_vsprintf.h -- the C library's vsprintf (ROM 0x80002CD0, the BSD formatter of the boot segment) and sprintf (0x80004990) on native
 * arguments, with its float helpers (nat_vsprintf.c). The digits of %e %f %g come from the ROM's own routines, never the host's printf.
 *
 *   nat_vsprintf(out, fmt, ap)   formats `fmt` into `out` (the buffer is as large as the text) and returns the length. The arguments are what
 *                                the format asks for: a 32-bit word per %c %d %i %o %u %x %b (a short for the h flag), a double per %e %f %g,
 *                                a const char * per %s (NULL prints "(null)"; a string is cut at 1023 characters), an int * per %n.
 *   nat_sprintf(out, fmt, ...)   the same on the variadic arguments.
 *   nat_format(out, fmt, args)   the formatter over an argument reader, for a caller whose arguments are not a C argument list.
 *
 * pp_vsprintf and NatVa are the argument area of the N64 stack (big-endian words; a "%s" word is the N64 address of the string): the registry
 * glue of runtime/shims and the text callers that have not moved to nat_sprintf yet.
 */
#ifndef NAT_VSPRINTF_H
#define NAT_VSPRINTF_H
#include <stdarg.h>
#include "pp_rt.h"

#define NAT_FORMAT_STR_MAX 1024u        /* a %s argument is read up to this many bytes, the terminator included */

typedef struct NatFormatArgs {
    void *ctx;
    u32 (*word)(void *ctx);                         /* the next 32-bit argument */
    f64 (*dbl)(void *ctx);                          /* the next double argument */
    const u8 *(*str)(void *ctx, u8 *buf);           /* the next string: NULL for a null string, else a pointer to its bytes (or `buf`, NAT_FORMAT_STR_MAX bytes, filled by the reader) */
    s32 *(*count)(void *ctx);                       /* the next int pointer (%n) */
} NatFormatArgs;

s32 nat_format(u8 *output, const u8 *fmt, const NatFormatArgs *args);
s32 nat_vsprintf(char *output, const char *fmt, va_list ap);
int nat_sprintf(char *dst, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

/* the helpers of the formatter, ROM functions of their own */
s32 nat_ecvt_internal(f64 number, s32 prec, s32 flags, u8 *signp, s32 fmtch, u8 *startp, u8 *endp);       /* 0x80003C3C: the digits of %e %f %g into [startp, endp) */
u8 *nat_round_helper(f64 value, s32 *exponent, u8 *start, u8 *end, u8 nextDigit, u8 *sign);               /* 0x80004674: decimal rounding of the digit string */

typedef struct NatVa {
    const u8 *bytes;
    u32 size;
    u32 pos;
} NatVa;

s32 pp_vsprintf(u8 *output, const u8 *fmt, NatVa *va);
#endif
