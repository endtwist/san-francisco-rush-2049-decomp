/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : dl_tri_winding_flip
 *   ROM addr : 0x8008AD6C   size: 164 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/tiny_A44/dl_tri_winding_flip.c:dl_tri_winding_flip (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/render/dl_tri_winding_flip.c. */
#include "pp_rt.h"

s32 pp_dl_tri_winding_flip(u32 command);

/* dl_tri_winding_flip @ 0x8008AD6C: mechanically ported by port.py */
s32 pp_dl_tri_winding_flip(u32 command)
{
    {
        u32 first = pp_ld_u32(command);
        u32 opcode = first & 4278190080u;
        if (opcode == 83886080)
            {
                pp_st_u32(command, (first & 4294901760u) | ((first & 65280) >> 8) | ((first & 255) << 8));
            }
        else
            if (opcode == 117440512 || opcode == 100663296)
                {
                    u32 second = pp_ld_u32(command + 1 * 4u);
                    pp_st_u32(command, (first & 4294901760u) | ((first & 65280) >> 8) | ((first & 255) << 8));
                    ({ u32 _o = command; command += 4u; _o; });
                    pp_st_u32(command, (second & 4294901760u) | ((second & 65280) >> 8) | ((second & 255) << 8));
                }
        return 2;
    }
}

PPRet pp_thunk_dl_tri_winding_flip(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dl_tri_winding_flip(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dl_tri_winding_flip = { "dl_tri_winding_flip", 0x8008AD6Cu, "i", 'i', 32, pp_thunk_dl_tri_winding_flip, 'g' };
