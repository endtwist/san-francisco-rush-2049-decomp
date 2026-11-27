/*
 * guMtxF2L — libultra guMtxF2L: converts a float matrix to the fixed-point Mtx format.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x800091E0: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x800091E0  guMtxF2L (libultra)
 * Native: the float matrix is a float[4][4] and the fixed-point Mtx 16 words, both through the thunk's buffers (nat_nb.h).
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_guMtxF2L(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 *orig, *m = nb_load_words(a[1].v.i, 16, &orig);
    f32 *mf = nb_load_f32(a[0].v.i, 16, NULL);
    nat_guMtxF2L((const f32 (*)[4])mf, (GuMtx *)m);
    nb_store_words(a[1].v.i, m, orig, 16);
    nb_free(mf); nb_free(m); free(orig);
    return r;
}
const PPPortInfo pp_info_guMtxF2L = { "guMtxF2L", 0x800091E0u, "ii", 'v', 32, pp_thunk_guMtxF2L, 'g' };
