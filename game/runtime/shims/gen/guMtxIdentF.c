/*
 * guMtxIdentF — libultra guMtxIdentF: sets a float 4x4 matrix to the identity.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80009394: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80009394  guMtxIdentF (libultra)
 * Native: a float[4][4] through the thunk's buffer (nat_nb.h).
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_guMtxIdentF(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 *orig, *mf = nb_load_f32(a[0].v.i, 16, &orig);
    nat_guMtxIdentF((f32 (*)[4])mf);
    nb_store_words(a[0].v.i, mf, orig, 16);
    nb_free(mf); free(orig);
    return r;
}
const PPPortInfo pp_info_guMtxIdentF = { "guMtxIdentF", 0x80009394u, "i", 'v', 32, pp_thunk_guMtxIdentF, 'g' };
