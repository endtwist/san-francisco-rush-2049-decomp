/*
 * rdl_text.h -- the typed argument list of the two variadic text routines (rdl_text_sprintf.c, rdl_text_printf.c).
 *
 * The ROM routines read their arguments from the caller's argument slots, by the format string. The native signatures take
 * the arguments as a typed array instead: one RdlArg per conversion of the format (an integer or a pointer for "%s"), in order, ended by an
 * entry with k == 0 (no caller passes a floating point value).
 * Each text routine puts them where the C library's vsprintf finds them (one word per argument); a pointer goes in as the N64 address of its object until the switch.
 *
 * rdl_args_from_pp (thunk side) turns the caller's PPArgs into that array: it reads the format to know which word is a
 * "%s" pointer and which an integer, and makes native pointers for the strings.
 */
#ifndef RDL_TEXT_H
#define RDL_TEXT_H
#include "pp_rt.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

#define RDL_MAXARGS 14      /* conversions a call can take: every '%' and '*' of the format may consume one */

typedef struct RdlArg {
    char k;                 /* 'i' integer, 'p' pointer (a "%s" string); 0 ends the list */
    union { s32 i; const void *p; } v;
} RdlArg;

#define RDL_VA_WORDS (RDL_MAXARGS + 1)   /* one word per argument */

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

        if (cls[i] == 'p') { out[i].k = 'p'; out[i].v.p = x->v.i ? nat_ptr(x->v.i) : NULL; }
        else { out[i].k = 'i'; out[i].v.i = (s32)x->v.i; }
    }
    out[n].k = 0;
}
#endif
