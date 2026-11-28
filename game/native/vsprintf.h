/*
 * vsprintf.h -- the C library's vsprintf (the BSD formatter of the boot segment) and sprintf on native
 * arguments, with its float helpers (vsprintf.c). The digits of %e %f %g come from the ROM's own routines, never the host's printf.
 *
 *   lib_vsprintf(out, fmt, ap)   formats `fmt` into `out` (the buffer is as large as the text) and returns the length. The arguments are what
 *                                the format asks for: a 32-bit word per %c %d %i %o %u %x %b (a short for the h flag), a double per %e %f %g,
 *                                a const char * per %s (NULL prints "(null)"; a string is cut at 1023 characters), an int * per %n.
 *   lib_sprintf(out, fmt, ...)   the same on the variadic arguments.
 *   lib_format(out, fmt, args)   the formatter over an argument reader, for a caller whose arguments are not a C argument list.
 *
 * pp_vsprintf and LibVa are the argument area of the N64 stack (big-endian words; a "%s" word is the N64 address of the string): the registry
 * glue of the registry thunks (tools/native/harness/shims) and the text callers that have not moved to lib_sprintf yet.
 */
#ifndef NATIVE_VSPRINTF_H
#define NATIVE_VSPRINTF_H
#include <stdarg.h>
#include "pp_rt.h"

#define LIB_FORMAT_STR_MAX 1024u        /* a %s argument is read up to this many bytes, the terminator included */

typedef struct LibFormatArgs {
    void *ctx;
    u32 (*word)(void *ctx);                         /* the next 32-bit argument */
    f64 (*dbl)(void *ctx);                          /* the next double argument */
    const u8 *(*str)(void *ctx, u8 *buf);           /* the next string: NULL for a null string, else a pointer to its bytes (or `buf`, LIB_FORMAT_STR_MAX bytes, filled by the reader) */
    s32 *(*count)(void *ctx);                       /* the next int pointer (%n) */
} LibFormatArgs;

s32 lib_format(u8 *output, const u8 *fmt, const LibFormatArgs *args);
s32 lib_vsprintf(char *output, const char *fmt, va_list ap);
int lib_sprintf(char *dst, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

/* the helpers of the formatter, ROM functions of their own */
s32 lib_ecvt_internal(f64 number, s32 prec, s32 flags, u8 *signp, s32 fmtch, u8 *startp, u8 *endp);       /*: the digits of %e %f %g into [startp, endp) */
u8 *lib_round_helper(f64 value, s32 *exponent, u8 *start, u8 *end, u8 nextDigit, u8 *sign);               /*: decimal rounding of the digit string */

typedef struct LibVa {
    const u8 *bytes;
    u32 size;
    u32 pos;
} LibVa;

s32 pp_vsprintf(u8 *output, const u8 *fmt, LibVa *va);
#endif
