/* OVERRIDE of func_800BDA24 (ROM 0x800BDA24, 132 bytes, subsystem unknown) — hand-maintained.
 *   forked from: gen/unknown/func_800BDA24.c
 *   generated-hash: 6fbf18339674
 *   reason: K&R `return;` on G_ENDDL (op 0xDF): the ROM returns the stale v0, which holds `op` (0x800BDA4C or v0,t8,zero), i.e. 0xDF; port.py emits return 0. Override returns op. Evidence: coverage/1 direct cases, REF v0=0xDF, port 0.
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_func_800BDA24 signature, pp_thunk_func_800BDA24 and pp_info_func_800BDA24 (origin 'o'). */
#include "pp_rt.h"

u32 pp_func_800BDA24(u32 dl);

/* NOTE: func_800BDA24: K&R `return;` in non-void function -> returns 0 (N64 returns stale v0) */

/* func_800BDA24 @ 0x800BDA24: mechanically ported by port.py */
u32 pp_func_800BDA24(u32 dl)
{
    {
        u8 op;
        for (; ; (dl += (u32)(2) * 4u))
            {
                (op = (u8)(((u8)((((pp_ld_u32((dl + (u32)(0) * 4u)) & 4278190080u)) >> 24)))));
                if (((((((((s32)(op)) & 192)) == 64) || (((((s32)(op)) & 192)) == 128)) || (((((s32)(op)) >= 9) && (((s32)(op)) < 64)))) || (((((s32)(op)) >= 192) && (((s32)(op)) < 214)))))
                    {
                        continue;
                    }
                else
                    if ((((s32)(op)) == 253))
                        {
                            return pp_ld_u32((dl + (u32)(1) * 4u));
                        }
                    else
                        if ((((s32)(op)) == 223))
                            {
                                return (u32)op;  /* OVERRIDE: ROM returns the stale v0 = op (0xDF) */
                            }
                        else
                            {
                                continue;
                            }
            }
    }
}

PPRet pp_thunk_func_800BDA24(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800BDA24((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BDA24 = { "func_800BDA24", 0x800BDA24u, "i", 'i', 32, pp_thunk_func_800BDA24, 'o' };
