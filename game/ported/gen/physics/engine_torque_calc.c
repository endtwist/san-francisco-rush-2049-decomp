/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : engine_torque_calc
 *   ROM addr : 0x800AB7D8   size: 896 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_level_objects/group.c (byte-matched; lock src/blob/groups/frontier_level_objects/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/engine_torque_calc.c (see docs/058). */
#include "pp_rt.h"

void pp_engine_torque_calc(u32 node);
static void pp_func_800AB7D0(u32 node, u32 metadata, s32 category);

/* engine_torque_calc @ 0x800AB7D8: mechanically ported by port.py */
void pp_engine_torque_calc(u32 node)
{
    PP_FRAME(_fp, 16);
    {
        u32 metadata;
        s32 category;
        s32 resource;
        u16 value;
        u32 animation;
        (metadata = (u32)((0x80117530u + (u32)(pp_ld_s16((node + 16 /*Node.metadata*/))) * 48u)));
        (category = (s32)(((s32)(pp_ld_s8((metadata + 22 /*Metadata48.category*/))))));
        pp_func_800AB7D0(node, metadata, category);
        if ((((s32)(pp_ld_s16((node + 88 /*Node.texture*/)))) != (-1)))
            {
                (resource = (s32)(((s32)(((s16)(pp_ld_s32((node + 12 /*Node.handle*/))))))));
                (value = (u16)(pp_ld_u16((0x801427C0u + (u32)(pp_ld_s16((node + 88 /*Node.texture*/))) * 2u))));
                pp_st_u16(((0x8012E700u + (u32)(resource) * 68u) + 20 /*Ent.id*/), value);
            }
        if ((((s32)(pp_ld_u16((metadata + 18 /*Metadata48.flags*/)))) & 2))
            {
                (animation = (u32)(pp_call_i(0x80090284u, "", "func_80090284", 0)));
                if (animation)
                    {
                        pp_st_s16((animation + 4 /*Animation24.state*/), ((s16)(0)));
                        pp_st_u32((animation + 20 /*Animation24.data*/), pp_ld_u32((metadata + 12 /*Metadata48.animation*/)));
                        pp_st_u32((animation + 12 /*Animation24.node*/), node);
                        pp_st_f32((animation + 16 /*Animation24.time*/), 0x0.0p+0f);
                        pp_st_u32((animation + 0 /*Animation24.next*/), pp_ld_u32(0x801391F0u));
                        pp_st_u32(0x801391F0u, animation);
                        if ((((((s32)(pp_ld_u16((metadata + 18 /*Metadata48.flags*/)))) & 4)) && pp_ld_u32((metadata + 8 /*Metadata48.callback*/))))
                            pp_call_v((u32)(pp_ld_u32((metadata + 8 /*Metadata48.callback*/))), "i", "indirect", 1, pp_ai((u32)(node)));
                    }
            }
        if ((((s32)(pp_ld_u16((metadata + 18 /*Metadata48.flags*/)))) & 16384))
            {
                if ((((((s32)(pp_ld_u8((node + 4 /*Node.flags*/)))) & 16)) == 0))
                    pp_call_v((u32)(pp_ld_u32((metadata + 8 /*Metadata48.callback*/))), "i", "indirect", 1, pp_ai((u32)(node)));
                else
                    {
                        pp_copy((_fp + 0), 0x80118DFCu, 12u);
                        pp_call_v(0x800AB750u, "iiii", "func_800AB750", 4, pp_ai((u32)(((s32)(pp_ld_s8((node + 101 /*Node.index*/)))))), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((node + 68 /*Node.xform*/))))), pp_ai((u32)(((u32)((node + 20 /*Node.matrix*/))))));
                    }
            }
    }
}

PPRet pp_thunk_engine_torque_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_engine_torque_calc((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_engine_torque_calc = { "engine_torque_calc", 0x800AB7D8u, "i", 'v', 32, pp_thunk_engine_torque_calc, 'g' };

static /* func_800AB7D0 @ 0x800AB7D0: mechanically ported by port.py */
void pp_func_800AB7D0(u32 node, u32 metadata, s32 category)
{
    {
        s32 index;
        s32 j;
        u32 matrix;
        u32 scene;
        u32 slot;
        if ((!((pp_ld_u32(0x801174B4u) & ((u32)(4194304))))))
            {
                if ((((s32)(pp_ld_u16((metadata + 18 /*Metadata48.flags*/)))) & 8))
                    {
                        pp_st_u32((node + 108 /*Node.state*/), ((u32)(pp_ld_u32((0x80150E98u + (u32)(category) * 4u)))));
                        if (((!((((s32)(pp_ld_u8((node + 4 /*Node.flags*/)))) & 16))) && (category == 4)))
                            {
                                (j = (s32)(((s32)(pp_ld_s8((node + 101 /*Node.index*/))))));
                                pp_st_u32(((u32)(pp_ld_u32((node + 108 /*Node.state*/)))), (pp_ld_u32(0x801392D0u) + (u32)(j) * 36u));
                                if (pp_ld_u32(0x801392D0u))
                                    {
                                    }
                                if ((pp_ld_u32((pp_ld_u32(((u32)(pp_ld_u32((node + 108 /*Node.state*/))))) + 16 /*Scene36.flags*/)) & ((u32)(16))))
                                    ({ u32 _t1 = (node + 4 /*Node.flags*/); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) & (s32)((~8)))); });
                            }
                        pp_st_u32((0x80150E98u + (u32)(category) * 4u), ((u32)(pp_ld_u32((0x80150E98u + (u32)(category) * 4u))) + (u32)(((s32)(pp_ld_u8((0x80117510u + (u32)(category) * 1u))))) * 1u));
                    }
                else
                    if ((category != 7))
                        {
                            pp_st_u32((node + 108 /*Node.state*/), ((u32)(((u32)(pp_ld_u32((0x80118DDCu + (u32)(category) * 4u))) + (u32)((((s32)(pp_ld_u8((0x80117510u + (u32)(category) * 1u)))) * ((s32)(pp_ld_s8((metadata + 23 /*Metadata48.element*/)))))) * 1u))));
                        }
                if ((((s32)(pp_ld_s16((metadata + 16 /*Metadata48.kind*/)))) == 4))
                    {
                        pp_st_s8((node + 101 /*Node.index*/), ((s8)(({ u32 _t2 = 0x80150F80u; s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; }))));
                        (matrix = (u32)((pp_ld_u32(0x80150F38u) + (u32)(pp_ld_s8((node + 101 /*Node.index*/))) * 64u)));
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)((matrix + 4 /*Matrix64.matrix*/))))));
                        for ((index = (s32)(0)); (index < 3); (index++))
                            {
                                pp_st_f32(((matrix + 52 /*Matrix64.velocity*/) + (u32)(index) * 4u), 0x0.0p+0f);
                                pp_st_f32(((matrix + 40 /*Matrix64.position*/) + (u32)(index) * 4u), 0x0.0p+0f);
                            }
                        (index = (s32)(pp_f2i_s32(pp_ld_f32(((0x80117530u + (u32)(pp_ld_s16((node + 16 /*Node.metadata*/))) * 48u) + 24 /*Metadata48.value*/)))));
                        pp_st_u32((matrix + 0 /*Matrix64.record*/), ((u32)(0x80118C10u) + (u32)((index * 32)) * 1u));
                    }
            }
        else
            if ((((((s32)(pp_ld_u16((metadata + 18 /*Metadata48.flags*/)))) & 8)) && (((s32)(pp_ld_s8((metadata + 22 /*Metadata48.category*/)))) == 5)))
                {
                    (slot = (u32)(((u32)(pp_ld_u32((0x80150E68u + (u32)(5) * 4u))))));
                    for ((index = (s32)(0)); (index < 16); ((index++), ({ u32 _o = slot; slot += 136u; _o; })))
                        {
                            if (((((!pp_ld_s16((slot + 134 /*Slot136.active*/))) && (pp_ld_s32(((slot + 0 /*Slot136.object*/) + (u32)(0) * 4u)) == (-1))) && (pp_ld_s32(((slot + 0 /*Slot136.object*/) + (u32)(1) * 4u)) == (-1))) && (pp_ld_s32(((slot + 0 /*Slot136.object*/) + (u32)(2) * 4u)) == (-1))))
                                break;
                        }
                    pp_st_s16((slot + 134 /*Slot136.active*/), ((s16)(1)));
                    pp_st_u32((node + 108 /*Node.state*/), ((u32)(((u32)(pp_ld_u32((0x80150E98u + (u32)(category) * 4u))) + (u32)((((s32)(pp_ld_u8((0x80117510u + (u32)(category) * 1u)))) * index)) * 1u))));
                }
    }
}
