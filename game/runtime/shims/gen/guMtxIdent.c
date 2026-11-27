/*
 * guMtxIdent — libultra guMtxIdent: sets a fixed-point Mtx to the identity.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x8000941C: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 * It builds the identity in floats and converts each entry to 16.16 fixed point (scaled by 65536) inline.
 *
 * ROM: 0x8000941C  guMtxIdent (libultra)
 * Native: nat_guOrtho / nat_guPerspective on a GuMtx (16 words) buffer; persp_norm is a u16 pointer (NULL allowed).
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_guMtxIdent(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 *orig, *m = nb_load_words(a[0].v.i, 16, &orig);
    nat_guMtxIdent((GuMtx *)m);
    nb_store_words(a[0].v.i, m, orig, 16);
    nb_free(m); free(orig);
    return r;
}
const PPPortInfo pp_info_guMtxIdent = { "guMtxIdent", 0x8000941Cu, "i", 'v', 32, pp_thunk_guMtxIdent, 'g' };
