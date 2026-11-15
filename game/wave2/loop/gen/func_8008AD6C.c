/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_8008AD6C
 *   ROM addr : 0x8008AD6C   size: 164 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/tiny_A44/func_8008AD6C.c:func_8008AD6C (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_8008AD6C.c. */
#include "pp_rt.h"

s32 pp_func_8008AD6C(u32 command);

/* func_8008AD6C @ 0x8008AD6C: mechanically ported by port.py */
s32 pp_func_8008AD6C(u32 command)
{
    {
        u32 first = (u32)(pp_ld_u32(command));
        u32 opcode = (u32)((first & 4278190080u));
        if ((opcode == ((u32)(83886080))))
            {
                pp_st_u32(command, ((((first & 4294901760u)) | ((((first & ((u32)(65280)))) >> 8))) | ((((first & ((u32)(255)))) << 8))));
            }
        else
            if (((opcode == ((u32)(117440512))) || (opcode == ((u32)(100663296)))))
                {
                    u32 second = (u32)(pp_ld_u32((command + (u32)(1) * 4u)));
                    pp_st_u32(command, ((((first & 4294901760u)) | ((((first & ((u32)(65280)))) >> 8))) | ((((first & ((u32)(255)))) << 8))));
                    ({ u32 _o = command; command += 4u; _o; });
                    pp_st_u32(command, ((((second & 4294901760u)) | ((((second & ((u32)(65280)))) >> 8))) | ((((second & ((u32)(255)))) << 8))));
                }
        return 2;
    }
}

PPRet pp_thunk_func_8008AD6C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008AD6C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008AD6C = { "func_8008AD6C", 0x8008AD6Cu, "i", 'i', 32, pp_thunk_func_8008AD6C, 'g' };
