/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : draw_sprites
 *   ROM addr : 0x8009539C   size: 24 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/draw_sprites.c (byte-matched; lock src/blob/draw_sprites.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/snd_priority_cmp.c (see docs/058). */
#include "pp_rt.h"

s32 pp_snd_priority_cmp(u32 arg0, u32 arg1);

/* draw_sprites @ 0x8009539C: mechanically ported by port.py */
s32 pp_snd_priority_cmp(u32 arg0, u32 arg1)
{
    {
        return pp_ld_s32(pp_ld_u32(arg0 + 8 * 1u) + 28 * 1u) - pp_ld_s32(pp_ld_u32(arg1 + 8 * 1u) + 28 * 1u);
    }
}

PPRet pp_thunk_snd_priority_cmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_priority_cmp(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_priority_cmp = { "snd_priority_cmp", 0x8009539Cu, "ii", 'i', 32, pp_thunk_snd_priority_cmp, 'g' };
