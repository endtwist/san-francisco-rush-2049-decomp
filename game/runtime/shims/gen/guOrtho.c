/*
 * guOrtho — libultra guOrtho: builds an orthographic projection matrix (fixed-point Mtx).
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80008BB4: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80008BB4  guOrtho (libultra)
 * Native: nat_guOrtho / nat_guPerspective on a GuMtx (16 words) buffer; persp_norm is a u16 pointer (NULL allowed).
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_guOrtho(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 *orig, *m = nb_load_words(a[0].v.i, 16, &orig);
    nat_guOrtho((GuMtx *)m, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f);
    nb_store_words(a[0].v.i, m, orig, 16);
    nb_free(m); free(orig);
    return r;
}
const PPPortInfo pp_info_guOrtho = { "guOrtho", 0x80008BB4u, "ifffffff", 'v', 32, pp_thunk_guOrtho, 'g' };
