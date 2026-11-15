/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : physics_friction_apply
 *   ROM addr : 0x800B9D68   size: 504 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_path_graph_links/group.c (byte-matched; lock src/blob/groups/frontier_path_graph_links/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/physics_friction_apply.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_func_800B98D8(s32 node, s32 depth);
static void pp_func_800B9B64(s32 skip, s32 atStart, u32 outNode, u32 pos, u32 outIdx);
void pp_physics_friction_apply(void);
static s32 pp_physics_velocity_clamp(s32 node, s32 pos, u32 out, s32 depth);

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

static /* func_800B9B64 @ 0x800B9B64: mechanically ported by port.py */
void pp_func_800B9B64(s32 skip, s32 atStart, u32 outNode, u32 pos, u32 outIdx)
{
    {
        f32 best;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 d;
        s32 i;
        s32 j;
        (best = (f32)(pp_ld_f32(0x80123DF8u)));
        pp_st_s32(outNode, (-1));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16((0x801407F0u + 0 /*.numPoints*/))))); (i++))
            {
                (dx = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 0 /*.x*/)))) - ((s32)(pp_ld_s16((pos + 0 /*.x*/)))))))));
                (dy = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 2 /*.y*/)))) - ((s32)(pp_ld_s16((pos + 2 /*.y*/)))))))));
                (dz = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 4 /*.z*/)))) - ((s32)(pp_ld_s16((pos + 4 /*.z*/)))))))));
                (d = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                if ((d < best))
                    {
                        (best = (f32)(d));
                        pp_st_s32(outIdx, i);
                    }
            }
        for ((j = (s32)(0)); (j < ((s32)(pp_ld_u8((0x801407F0u + 8 /*.numNodes*/))))); (j++))
            {
                if ((j == skip))
                    {
                        continue;
                    }
                if ((((atStart && (j < skip)) && (((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 1 /*.next*/)))) == skip)) && (((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 2 /*.nextPos*/)))) == 0)))
                    {
                        continue;
                    }
                if (((((!atStart) && (j < skip)) && (((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 4 /*.prev*/)))) == skip)) && ((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 6 /*.prevPos*/)))) + 1) == ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(skip) * 16u) + 10 /*.numPoints*/)))))))
                    {
                        continue;
                    }
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 10 /*.numPoints*/))))); (i++))
                    {
                        (dx = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 12 /*.points*/)) + (u32)(i) * 6u) + 0 /*.x*/)))) - ((s32)(pp_ld_s16((pos + 0 /*.x*/)))))))));
                        (dy = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 12 /*.points*/)) + (u32)(i) * 6u) + 2 /*.y*/)))) - ((s32)(pp_ld_s16((pos + 2 /*.y*/)))))))));
                        (dz = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 12 /*.points*/)) + (u32)(i) * 6u) + 4 /*.z*/)))) - ((s32)(pp_ld_s16((pos + 4 /*.z*/)))))))));
                        (d = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                        if ((d < best))
                            {
                                pp_st_s32(outIdx, i);
                                pp_st_s32(outNode, j);
                                (best = (f32)(d));
                            }
                    }
            }
    }
}

/* physics_friction_apply @ 0x800B9D68: mechanically ported by port.py */
void pp_physics_friction_apply(void)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((0x801407F0u + 8 /*.numNodes*/))))); (i++))
            {
                if ((((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 0 /*.type*/)))) == 2))
                    {
                        pp_st_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 1 /*.next*/), ((s8)((-1))));
                        pp_st_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 2 /*.nextPos*/), ((u16)(0)));
                        pp_st_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 4 /*.prev*/), ((s8)((-1))));
                        pp_st_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 6 /*.prevPos*/), ((u16)(1)));
                    }
                else
                    {
                        pp_func_800B9B64(i, 1, (_fp + 4), pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 12 /*.points*/)), (_fp + 8));
                        pp_st_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 1 /*.next*/), ((s8)(pp_ld_s32((_fp + 4)))));
                        pp_st_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 2 /*.nextPos*/), ((u16)(pp_ld_s32((_fp + 8)))));
                        pp_func_800B9B64(i, 0, (_fp + 4), ((u32)((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 10 /*.numPoints*/)))) - 1)) * 6u + (u32)(pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 12 /*.points*/)))), (_fp + 8));
                        pp_st_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 4 /*.prev*/), ((s8)(pp_ld_s32((_fp + 4)))));
                        pp_st_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 6 /*.prevPos*/), ((u16)(pp_ld_s32((_fp + 8)))));
                    }
            }
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((0x801407F0u + 8 /*.numNodes*/))))); (i++))
            {
                if ((((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 0 /*.type*/)))) == 2))
                    {
                        pp_st_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 8 /*.section*/), ((s8)((-1))));
                    }
                else
                    if ((!pp_physics_velocity_clamp(i, 0, (_fp + 0), 0)))
                        {
                            pp_st_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 8 /*.section*/), ((s8)((-1))));
                        }
                    else
                        {
                            pp_st_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(i) * 16u) + 8 /*.section*/), ((s8)(pp_ld_s32((_fp + 0)))));
                        }
            }
    }
}

PPRet pp_thunk_physics_friction_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_physics_friction_apply();
    return r;
}
const PPPortInfo pp_info_physics_friction_apply = { "physics_friction_apply", 0x800B9D68u, "", 'v', 32, pp_thunk_physics_friction_apply, 'g' };

static /* physics_velocity_clamp @ 0x800B9A0C: mechanically ported by port.py */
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
