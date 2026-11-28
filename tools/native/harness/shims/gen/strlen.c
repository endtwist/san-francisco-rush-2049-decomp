/*
 * strlen — C library strlen.
 *
 * Registry thunk of the native routine (game/native/lib.h), for the ROM routine at 0x80007C40: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80007C40  strlen (libc)
 * Native: a byte pointer; the thunk copies the string into a buffer (n64_nb.h).
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/layout.h"
#include "n64_nb.h"
#include "native/lib.h"

PPRet pp_thunk_strlen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u8 *str = nb_load(a[0].v.i, nb_strlen(a[0].v.i) + 1, NULL);
    r.i = lib_strlen((const char *)str);
    nb_free(str);
    return r;
}
const PPPortInfo pp_info_strlen = { "strlen", 0x80007C40u, "i", 'i', 32, pp_thunk_strlen, 'g' };
