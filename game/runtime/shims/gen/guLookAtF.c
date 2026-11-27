/*
 * guLookAtF — libultra guLookAtF: builds a look-at (viewing) matrix as floats.
 *
 * Registry thunk of the native routine (game/native/nat_lib.h), for the ROM routine at 0x80008EB0: the bytes and words the arguments name on the
 * RDRAM mirror are copied to host buffers, the native routine runs on them and the changed ones are written back. Glue the integrator deletes.
 *
 * ROM: 0x80008EB0  guLookAtF (libultra)
 * Native: nat_guLookAtF on a f32 mf[4][4] buffer; all 16 words are written back.
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
#include "native/nat_lib.h"

PPRet pp_thunk_guLookAtF(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 *mf = nb_load_f32(a[0].v.i, 16, NULL);
    nat_guLookAtF((f32 (*)[4])mf, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f, a[8].v.f, a[9].v.f);
    {
        u32 i;
        for (i = 0; i < 16; i++) nb_put_f32(a[0].v.i + 4 * i, mf[i]);
    }
    nb_free(mf);
    return r;
}
const PPPortInfo pp_info_guLookAtF = { "guLookAtF", 0x80008EB0u, "ifffffffff", 'v', 32, pp_thunk_guLookAtF, 'g' };
