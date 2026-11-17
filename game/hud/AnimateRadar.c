/*
 * AnimateRadar — blit callback of the radar.
 *
 * Hidden when its index is beyond the player count, in the debug state, or when fewer than two players share the screen (0x801543CA), when
 * the option 0x80156CE8 is off or the player's car is finished. When shown it is placed at the per-player anchor (0x80116028); with two or more
 * players it is renamed to the texture at 0x80120E34 with alpha 96. It records the blit's width and height in 0x8011617C and 0x80116180.
 *
 * ROM: 0x80108DA8 (408 bytes)
 */
#include "pp_rt.h"

s32 pp_AnimateRadar(u32 node);

s32 pp_AnimateRadar(u32 node)
{
    {
        s32 index;
        s32 hidden;
        index = pp_ld_s32(node + 44 /*MenuNode.index*/);
        if (index >= pp_ld_s16(0x80151AD0u) || (pp_ld_s32(0x801174B4u) & 8) || pp_ld_s16(0x801543CAu) < 2)
            {
                pp_st_s32(node + 40 /*MenuNode.word28*/, 0);
                if (pp_ld_s8(node + 26 /*MenuNode.hidden*/) != 1)
                    {
                        pp_st_s8(node + 26 /*MenuNode.hidden*/, 1);
                        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(node));
                    }
                return pp_ld_s8(node + 26 /*MenuNode.hidden*/);
            }
        hidden = pp_ld_s8(0x80156CE8u) == 0;
        if (hidden == 0)
            {
                hidden = pp_ld_s8(0x801528F0u + (u32)index * 952u + 23 /*.state*/) == 1;
            }
        if (hidden != pp_ld_s8(node + 26 /*MenuNode.hidden*/))
            {
                pp_st_s8(node + 26 /*MenuNode.hidden*/, (s8)hidden);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(node));
            }
        if (pp_ld_s8(node + 26 /*MenuNode.hidden*/) != 0)
            {
                return 1;
            }
        pp_st_s16(node + 14 /*MenuNode.x*/, (s16)pp_ld_s32(0x80116028u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)index * 8u + 0 /*.x*/));
        pp_st_s16(node + 16 /*MenuNode.y*/, (s16)pp_ld_s32(0x80116028u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)index * 8u + 4 /*.y*/));
        if (pp_ld_s16(0x80151AD0u) >= 2)
            {
                pp_call_v(0x800EF5B0u, "iii", "RenameBlit", 3, pp_ai(node), pp_ai(0x80120E34u), pp_ai(0));
                pp_st_s8(node + 24 /*MenuNode.alpha*/, 96);
            }
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(node));
        pp_st_s32(0x8011617Cu, pp_ld_s16(node + 20 /*MenuNode.w*/));
        pp_st_s32(0x80116180u, pp_ld_s16(node + 22 /*MenuNode.h*/));
        return 1;
    }
}

PPRet pp_thunk_AnimateRadar(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_AnimateRadar(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_AnimateRadar = { "AnimateRadar", 0x80108DA8u, "i", 'i', 32, pp_thunk_AnimateRadar, 'g' };
