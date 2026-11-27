/*
 * guPerspective — libultra guPerspective: builds a perspective projection matrix (fixed-point Mtx).
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80008E50: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80008E50  guPerspective (libultra)
 * Native: nat_guOrtho / nat_guPerspective on a GuMtx (16 words) buffer; persp_norm is a u16 pointer (NULL allowed).
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_guPerspective(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 *orig, *m = nb_load_words(a[0].v.i, 16, &orig);
    u16 norm = 0;
    nat_guPerspective((GuMtx *)m, a[1].v.i != 0 ? &norm : NULL, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f);
    if (a[1].v.i != 0) {
        nb_put8(a[1].v.i, (u8)(norm >> 8));
        nb_put8(a[1].v.i + 1, (u8)norm);
    }
    nb_store_words(a[0].v.i, m, orig, 16);
    nb_free(m); free(orig);
    return r;
}
const PPPortInfo pp_info_guPerspective = { "guPerspective", 0x80008E50u, "iifffff", 'v', 32, pp_thunk_guPerspective, 'g' };
