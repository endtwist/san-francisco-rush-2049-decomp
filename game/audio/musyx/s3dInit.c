/*
 * s3dInit — MusyX 3D sound: clears the emitter list (0x8004FD50) and the
 * listener list (0x8004FD54).
 *
 * ROM: 0x8001E0C0 (20 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_s3dInit(void);

void pp_s3dInit(void)
{
    {
        ST(s3d.emitter_list, 0);
        pp_st_u32(0x8004FD54u, 0);
    }
}

PPRet pp_thunk_s3dInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_s3dInit();
    return r;
}
const PPPortInfo pp_info_s3dInit = { "s3dInit", 0x8001E0C0u, "", 'v', 32, pp_thunk_s3dInit, 'g' };
