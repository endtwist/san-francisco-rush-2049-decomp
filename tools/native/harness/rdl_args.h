/*
 * rdl_args.h -- the registry side of the two variadic text routines (game/render/rdl_text.h): the caller's argument words -> the typed
 * argument list. Test infrastructure: game/render/render_adapters.c (the registry thunks of text_sprintf / text_printf) and the diffcheck
 * entry tools/native/harness/entries/pp_text_printf.c (through dc_text.h).
 */
#ifndef RDL_ARGS_H
#define RDL_ARGS_H
#include "runtime/pp_registry.h"
#include "render/rdl_text.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"
#include "n64_thunk.h"

#define RDL_STRING_VIEW 128 /* bytes of a "%s" string of the caller's frame that a thunk makes visible */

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
            out[i].v.p = x->v.i == 0 ? NULL : NT_IS_STACK(x->v.i) ? (const void *)n64_bytes_view(x->v.i, RDL_STRING_VIEW) : n64_ptr(x->v.i);
        }
        else { out[i].k = 'i'; out[i].v.i = (s32)x->v.i; }
    }
    out[n].k = 0;
}
#endif
