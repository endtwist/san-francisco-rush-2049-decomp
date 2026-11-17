/*
 * dl_tri_winding_flip — display-list callback that reverses triangle winding.
 *
 * For a one-triangle command (0x05) it swaps the two low vertex-index bytes of
 * the first word; for the 0x06 and 0x07 commands it swaps them in both words.
 * Returns 2, the command length in words, as display_list_traverse expects.
 *
 * ROM: 0x8008AD6C (164 bytes)
 */
#include "pp_rt.h"

s32 pp_dl_tri_winding_flip(u32 command);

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
