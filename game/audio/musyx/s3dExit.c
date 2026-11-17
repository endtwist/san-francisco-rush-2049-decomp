/*
 * s3dExit — MusyX 3D sound: empty hook, called when the engine shuts down.
 *
 * ROM: 0x8001E0D4 (12 bytes)
 */
#include "pp_rt.h"

void pp_s3dExit(void)
{
}

PPRet pp_thunk_s3dExit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_s3dExit();
    return r;
}
const PPPortInfo pp_info_s3dExit = { "s3dExit", 0x8001E0D4u, "", 'v', 32, pp_thunk_s3dExit, 'o' };
