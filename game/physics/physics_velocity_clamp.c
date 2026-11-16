/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : physics_velocity_clamp
 *   ROM addr : 0x800B9A0C   size: 344 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_path_graph_links/group.c (byte-matched; lock src/blob/groups/frontier_path_graph_links/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/physics_velocity_clamp.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_func_800B98D8(s32 node, s32 depth);
s32 pp_physics_velocity_clamp(s32 node, s32 pos, u32 out, s32 depth);

static /* func_800B98D8 @ 0x800B98D8: mechanically ported by port.py */
s32 pp_func_800B98D8(s32 node, s32 depth)
{
    {
        s32 i;
        if (((node >= 0) && (((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 0 /*.type*/)))) != 0)))
            {
                if (((((((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 1 /*.next*/)))) >= 0) && (((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 1 /*.next*/))) * 16u) + 0 /*.type*/)))) == 0))) || (((((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 4 /*.prev*/)))) >= 0) && (((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 4 /*.prev*/))) * 16u) + 0 /*.type*/)))) == 0)))))
                    {
                        return 0;
                    }
            }
        pp_st_s32((0x80143A88u + (u32)(depth) * 4u), node);
        for ((i = (s32)(0)); (i < depth); (i++))
            {
                if ((node == pp_ld_s32((0x80143A88u + (u32)(i) * 4u))))
                    {
                        return 0;
                    }
            }
        return 1;
    }
}

/* physics_velocity_clamp @ 0x800B9A0C: mechanically ported by port.py */
s32 pp_physics_velocity_clamp(s32 node, s32 pos, u32 out, s32 depth)
{
    {
        s32 i;
        s16 best;
        if ((!pp_func_800B98D8(node, depth)))
            {
                return 0;
            }
        if ((node < 0))
            {
                for ((i = (s32)(1)); (i < ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 8 /*.count*/))))); (i++))
                    {
                        if ((pos < ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(i) * 80u) + 46 /*.start*/))))))
                            {
                                break;
                            }
                    }
                pp_st_s32(out, (i - 1));
                return 1;
            }
        (best = (s16)(((s16)((-1)))));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 8 /*.count*/))))); (i++))
            {
                if ((((((s32)(pp_ld_s16((((0x80151CE8u + (u32)(i) * 80u) + 56 /*.nodeStart*/) + (u32)(node) * 2u)))) >= 0) && (((((s32)(best)) < 0) || (((s32)(best)) < ((s32)(pp_ld_s16((((0x80151CE8u + (u32)(i) * 80u) + 56 /*.nodeStart*/) + (u32)(node) * 2u)))))))) && (pos >= ((s32)(pp_ld_s16((((0x80151CE8u + (u32)(i) * 80u) + 56 /*.nodeStart*/) + (u32)(node) * 2u)))))))
                    {
                        pp_st_s32(out, i);
                        (best = (s16)(pp_ld_s16((((0x80151CE8u + (u32)(i) * 80u) + 56 /*.nodeStart*/) + (u32)(node) * 2u))));
                    }
            }
        if ((((s32)(best)) >= 0))
            {
                return 1;
            }
        return pp_physics_velocity_clamp(((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 1 /*.next*/)))), ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 2 /*.nextPos*/)))), out, (depth + 1));
    }
}

PPRet pp_thunk_physics_velocity_clamp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_physics_velocity_clamp((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_physics_velocity_clamp = { "physics_velocity_clamp", 0x800B9A0Cu, "iiii", 'i', 32, pp_thunk_physics_velocity_clamp, 'g' };
