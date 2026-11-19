/*
 * guMtxIdent — libultra guMtxIdent: sets a fixed-point Mtx to the identity.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x8000941C.
 * It builds the identity in floats and converts each entry to 16.16 fixed point (scaled by 65536) inline.
 *
 * ROM: 0x8000941C  guMtxIdent (libultra)
 * Native: the 64-byte frame of the original is a local float[4][4]; guMtxIdentF and guMtxF2L (units of this batch) are called directly; the Mtx is 16 words through the thunk's buffer (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

void pp_guMtxIdentF(f32 mf[4][4]);                    /* game/runtime/shims/gen/guMtxIdentF.c */
void pp_guMtxF2L(const f32 mf[4][4], u32 m[16]);       /* game/runtime/shims/gen/guMtxF2L.c */
void pp_guMtxIdent(u32 m[16]);

/* Sets the fixed-point Mtx m to the identity (a float identity converted by guMtxF2L). */
void pp_guMtxIdent(u32 m[16])
{
    f32 mf[4][4];
    pp_guMtxIdentF(mf);
    pp_guMtxF2L((const f32 (*)[4])mf, m);
}

PPRet pp_thunk_guMtxIdent(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 *orig, *m = nb_load_words(a[0].v.i, 16, &orig);
    pp_guMtxIdent(m);
    nb_store_words(a[0].v.i, m, orig, 16);
    nb_free(m); free(orig);
    return r;
}
const PPPortInfo pp_info_guMtxIdent = { "guMtxIdent", 0x8000941Cu, "i", 'v', 32, pp_thunk_guMtxIdent, 'g' };
