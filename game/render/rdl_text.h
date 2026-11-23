/*
 * rdl_text.h -- the typed argument list of the two variadic text routines (rdl_text_sprintf.c, rdl_text_printf.c).
 *
 * The ROM routines read their arguments from the caller's argument slots, by the format string. The native signatures take
 * the arguments as a typed array instead: one RdlArg per conversion of the format (an integer or a pointer for "%s"), in order, ended by an
 * entry with k == 0 (no caller passes a floating point value).
 * rdl_format hands the list to the library formatter (nat_format) through an argument reader: the n-th conversion takes the n-th entry (a
 * "%s" takes the string pointer itself, a conversion past the end of the list reads 0, as an empty slot of the caller's frame did).
 *
 * rdl_args_from_pp (thunk side) turns the caller's PPArgs into that array: it reads the format to know which word is a
 * "%s" pointer and which an integer, and makes native pointers for the strings (a byte view for a string in the caller's frame).
 */
#ifndef RDL_TEXT_H
#define RDL_TEXT_H
#include "pp_rt.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_vsprintf.h"

#define RDL_STRING_VIEW 128 /* bytes of a "%s" string of the caller's frame that a thunk makes visible */
#define RDL_MAXARGS 14      /* conversions a call can take: every '%' and '*' of the format may consume one */

typedef struct RdlArg {
    char k;                 /* 'i' integer, 'p' pointer (a "%s" string); 0 ends the list */
    union { s32 i; const void *p; } v;
} RdlArg;

#define RDL_VA_WORDS (RDL_MAXARGS + 1)   /* one word per argument */

/* ---- the typed argument reader of the formatter ---- */

#define RDL_VA_SLOTS 32u    /* argument slots of the caller's area (128 bytes of 4-byte words) */

typedef struct RdlReader {
    const RdlArg *args;     /* the list, ended by k == 0 */
    u32 count;              /* entries in it */
    u32 slot;               /* the next entry (a floating point conversion takes two, 8-byte aligned) */
} RdlReader;

static inline u32 rdl_reader_slot(RdlReader *r)
{
    u32 i = r->slot++;

    if (i >= RDL_VA_SLOTS)
        pp_fault("text format: more arguments than the caller laid out", i);
    return i < r->count && r->args[i].k == 'i' ? (u32)r->args[i].v.i : 0;
}

static inline u32 rdl_reader_word(void *ctx) { return rdl_reader_slot((RdlReader *)ctx); }

static inline f64 rdl_reader_double(void *ctx)
{
    RdlReader *r = (RdlReader *)ctx;
    u64 bits;
    f64 d;
    u32 hi, lo;

    r->slot = (r->slot + 1u) & ~1u;
    hi = rdl_reader_slot(r);
    lo = rdl_reader_slot(r);
    bits = (u64)hi << 32 | lo;
    memcpy(&d, &bits, sizeof d);
    return d;
}

/* the next "%s" string: NULL for an empty slot or a null pointer, else the string itself */
static inline const u8 *rdl_reader_string(void *ctx, u8 *buf)
{
    RdlReader *r = (RdlReader *)ctx;
    u32 i = r->slot;

    (void)buf;
    (void)rdl_reader_slot(r);
    return i < r->count && r->args[i].k == 'p' ? (const u8 *)r->args[i].v.p : NULL;
}

static inline s32 *rdl_reader_count(void *ctx)
{
    RdlReader *r = (RdlReader *)ctx;
    u32 i = r->slot;

    (void)rdl_reader_slot(r);
    return i < r->count && r->args[i].k == 'p' ? (s32 *)r->args[i].v.p : NULL;
}

/* formats `fmt` with the arguments into `out` (NUL terminated) and returns the length: the library vsprintf over the typed list */
static inline s32 rdl_format(u8 *out, const u8 *fmt, const RdlArg *args)
{
    RdlReader reader = { args, 0, 0 };
    NatFormatArgs reader_ops = { &reader, rdl_reader_word, rdl_reader_double, rdl_reader_string, rdl_reader_count };

    while (args[reader.count].k)
        reader.count++;
    return nat_format(out, fmt, &reader_ops);
}

/* class of the argument each conversion of a format takes: 'i' (also '*'), 'd' (floating point), 'p' ("%s"); returns the count (at most RDL_MAXARGS) */
static inline int rdl_format_classes(const u8 *fmt, char *cls)
{
    int n = 0;
    const u8 *p = fmt;

    for (; *p && n < RDL_MAXARGS; p++) {
        if (*p != '%')
            continue;
        p++;
        if (*p == '%')
            continue;
        while (*p && (*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0'))
            p++;
        if (*p == '*') { cls[n++] = 'i'; p++; }
        else while (*p >= '0' && *p <= '9') p++;
        if (*p == '.') {
            p++;
            if (*p == '*') { if (n < RDL_MAXARGS) cls[n++] = 'i'; p++; }
            else while (*p >= '0' && *p <= '9') p++;
        }
        while (*p == 'l' || *p == 'h' || *p == 'L') p++;
        if (!*p)
            break;
        if (n < RDL_MAXARGS)
            cls[n++] = (*p == 's') ? 'p' : (*p == 'f' || *p == 'e' || *p == 'g' || *p == 'E' || *p == 'G') ? 'd' : 'i';
    }
    return n;
}

/* PPArgs a[first ..] -> out[] (ended by k == 0); the format is the native view of the string. */
static inline void rdl_args_from_pp(const PPArg *a, int first, const u8 *fmt, RdlArg *out)
{
    char cls[RDL_MAXARGS + 2];
    int n = rdl_format_classes(fmt, cls);
    int i;

    for (i = 0; i < n; i++) {
        const PPArg *x = &a[first + i];

        if (cls[i] == 'p') {
            out[i].k = 'p';
            /* a string of the caller's frame is a run of word cells: its bytes are a view (the object pointer of a cell would give its first word, whose bytes
             * are not the string); any other string is the native object or member that holds it */
            out[i].v.p = x->v.i == 0 ? NULL : NT_IS_STACK(x->v.i) ? (const void *)nat_bytes_view(x->v.i, RDL_STRING_VIEW) : nat_ptr(x->v.i);
        }
        else { out[i].k = 'i'; out[i].v.i = (s32)x->v.i; }
    }
    out[n].k = 0;
}
#endif
