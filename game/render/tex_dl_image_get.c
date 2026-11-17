/* OVERRIDE of tex_dl_image_get (ROM 0x800BDA24, 132 bytes, subsystem unknown) — hand-maintained.
 *   forked from: gen/unknown/tex_dl_image_get.c
 *   generated-hash: 6fbf18339674
 *   reason: K&R `return;` on G_ENDDL (op 0xDF): the ROM returns the stale v0, which holds `op` (0x800BDA4C or v0,t8,zero), i.e. 0xDF; port.py emits return 0. Override returns op. Evidence: coverage/1 direct cases, REF v0=0xDF, port 0.
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_tex_dl_image_get signature, pp_thunk_tex_dl_image_get and pp_info_tex_dl_image_get (origin 'o'). */
#include "pp_rt.h"

u32 pp_tex_dl_image_get(u32 dl);

/* NOTE: tex_dl_image_get: K&R `return;` in non-void function -> returns 0 (N64 returns stale v0) */

/* tex_dl_image_get @ 0x800BDA24: mechanically ported by port.py */
u32 pp_tex_dl_image_get(u32 dl)
{
    {
        u8 op;
        for (; ; dl += 2 * 4u)
            {
                op = (u8)((pp_ld_u32(dl + 0 * 4u) & 4278190080u) >> 24);
                if ((op & 192) == 64 || (op & 192) == 128 || (op >= 9 && op < 64) || (op >= 192 && op < 214))
                    {
                        continue;
                    }
                else
                    if (op == 253)
                        {
                            return pp_ld_u32(dl + 1 * 4u);
                        }
                    else
                        if (op == 223)
                            {
                                return op;  /* OVERRIDE: ROM returns the stale v0 = op (0xDF) */
                            }
                        else
                            {
                                continue;
                            }
            }
    }
}

PPRet pp_thunk_tex_dl_image_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_tex_dl_image_get(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_tex_dl_image_get = { "tex_dl_image_get", 0x800BDA24u, "i", 'i', 32, pp_thunk_tex_dl_image_get, 'o' };
