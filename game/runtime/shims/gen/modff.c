/*
 * modff — libm modff: splits a float into integer and fractional parts.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80002A64: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes. The
 * integer part is stored through the pointer argument and the fraction is returned.
 *
 * ROM: 0x80002A64  modff (libm)
 * Native: the integer part goes through a float pointer; the thunk writes it to the caller's word (nat_nb.h).
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_modff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 integer_part = 0.0f;
    r.f = nat_modff(a[0].v.f, &integer_part);
    nb_put_f32(a[1].v.i, integer_part);
    return r;
}
const PPPortInfo pp_info_modff = { "modff", 0x80002A64u, "fi", 'f', 32, pp_thunk_modff, 'g' };
