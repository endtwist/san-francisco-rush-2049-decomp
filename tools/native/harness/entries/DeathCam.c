/*
 * DeathCam -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the position and the optional matrix are read from the addresses the original took.
 */
#include "../tools/native/harness/n64_thunk.h"
#include "native/types.h"
#include "native/layout.h"
#include "../tools/native/harness/n64_ser.h"

void DeathCam(const CarData *car, const f32 *pos, const f32 *uvs);

static PPRet dc_thunk_DeathCam(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 pos[3], uvs[9];
    u32 i;

    for (i = 0; i < 3; i++)
        pos[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; a[2].v.i != 0 && i < 9; i++)
        uvs[i] = nt_rdf(a[2].v.i + 4 * i);
    DeathCam((const CarData *)n64_ptr(a[0].v.i), pos, a[2].v.i != 0 ? uvs : NULL);
    return r;
}
const PPPortInfo dc_info_DeathCam = { "DeathCam", 0x800EA108u, "iii", 'v', 32, dc_thunk_DeathCam, 'g' };
