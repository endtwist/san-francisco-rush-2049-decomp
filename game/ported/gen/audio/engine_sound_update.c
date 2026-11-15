/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : engine_sound_update
 *   ROM addr : 0x800B2DF8   size: 1428 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_level_objects/group.c (byte-matched; lock src/blob/groups/frontier_level_objects/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/engine_sound_update.c (see docs/058). */
#include "pp_rt.h"

static void pp_engine_torque_calc(u32 node);
static void pp_func_800AB7D0(u32 node, u32 metadata, s32 category);
static s32 pp_transmission_ratio_get(u32 rec, s16 parent, u32 pos, u32 src, s8 index, s32 place, s32 other);
void pp_engine_sound_update(void);
static u32 pp_func_800AC660(s16 id);

/* NOTE: string "GOLD" located in dump at 0x80121D48 */

/* NOTE: string "_FW" located in dump at 0x80121D44 */

/* NOTE: string "_BW" located in dump at 0x80121D40 */

static /* engine_torque_calc @ 0x800AB7D8: mechanically ported by port.py */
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

static /* transmission_ratio_get @ 0x800ABCC8: mechanically ported by port.py */
s32 pp_transmission_ratio_get(u32 rec, s16 parent, u32 pos, u32 src, s8 index, s32 place, s32 other)
{
    PP_FRAME(_fp, 32);
    {
        s32 i;
        s32 pad152;
        s32 pad148;
        s32 res;
        u32 owner;
        u32 node;
        u32 flags;
        s32 pad128;
        s32 pad124;
        s8 team;
        u32 md;
        u16 mflags;
        s16 shape;
        if ((src != ((u32)(0))))
            {
                (flags = (u32)(pp_ld_u32((rec + 64 /*Place.flags*/))));
            }
        else
            {
                (flags = (u32)(((u32)(0))));
            }
        for ((i = (s32)(0)); (i < 122); (i++))
            {
                (md = (u32)((0x80117530u + (u32)(i) * 48u)));
                if ((((s32)pp_call_i(0x800950ACu, "iii", "func_800950AC", 3, pp_ai((u32)(((u32)((rec + 0 /*Place.name*/))))), pp_ai((u32)(((u32)(pp_ld_u32((md + 0 /*Metadata48.name*/)))))), pp_ai((u32)(((u32)(((s32)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai((u32)(((u32)(pp_ld_u32((md + 0 /*Metadata48.name*/)))))))))))))) != 0))
                    {
                        continue;
                    }
                if ((((pp_ld_u32(0x801174B4u) & ((u32)(8)))) && (!pp_ld_s8(0x80156994u))))
                    {
                        return 1;
                    }
                if ((((pp_ld_s32(0x8014A110u) == 2) && (((s32)(pp_ld_s16((md + 16 /*Metadata48.kind*/)))) == 4)) && other))
                    {
                        return 1;
                    }
                if (((!pp_ld_s8(0x80156994u)) && (!((((s32)(pp_ld_u16((md + 18 /*Metadata48.flags*/)))) & 32)))))
                    {
                        return 1;
                    }
                if ((!((((s32)(pp_ld_u16((md + 18 /*Metadata48.flags*/)))) & (~4)))))
                    {
                        return 1;
                    }
                (team = (s8)(((s8)((-1)))));
                if ((pp_call_i(0x800A464Cu, "ii", "func_800A464C", 2, pp_ai((u32)((rec + 0 /*Place.name*/))), pp_ai((u32)(0x80121D40u))) != ((u32)(0))))
                    {
                        (team = (s8)(((s8)(1))));
                    }
                if ((pp_call_i(0x800A464Cu, "ii", "func_800A464C", 2, pp_ai((u32)((rec + 0 /*Place.name*/))), pp_ai((u32)(0x80121D44u))) != ((u32)(0))))
                    {
                        (team = (s8)(((s8)(0))));
                    }
                if ((((((s32)(pp_ld_s8(0x80152570u))) && (((s32)(team)) == 0))) || (((!pp_ld_s8(0x80152570u)) && (((s32)(team)) == 1)))))
                    {
                        return 1;
                    }
                (node = (u32)(((u32)(pp_call_i(0x8008E3C0u, "i", "func_8008E3C0", 1, pp_ai((u32)(0x80143FC8u)))))));
                if ((node == ((u32)(0))))
                    {
                        return 1;
                    }
                (mflags = (u16)(pp_ld_u16((md + 18 /*Metadata48.flags*/))));
                if ((((s32)(mflags)) & 8))
                    {
                        ({ u32 _t1 = (0x80150E28u + (u32)(pp_ld_s8((md + 22 /*Metadata48.category*/))) * 1u); s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o + 1); pp_st_s8(_t1, _n); _o; });
                    }
                if ((((s32)(mflags)) & 32768))
                    {
                        ({ u32 _t2 = 0x80150F78u; s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; });
                    }
                pp_st_s32((node + 8 /*Node.key*/), ((s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)(pp_ld_u32((md + 4 /*Metadata48.file*/)))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)(((((s32)(pp_ld_u8(0x80140BDCu))) - 1)))))), pp_ai((u32)(((s8)(1)))))));
                pp_st_s16((node + 16 /*Node.metadata*/), ((s16)(i)));
                (shape = (s16)(pp_ld_s16((md + 20 /*Metadata48.f20*/))));
                pp_st_s8((node + 92 /*Node.f92*/), ((s8)((-1))));
                pp_st_s16((node + 80 /*Node.f80*/), shape);
                pp_st_s16((node + 88 /*Node.texture*/), shape);
                pp_st_s8((node + 101 /*Node.index*/), index);
                pp_st_s16((node + 90 /*Node.f90*/), ((s16)(0)));
                pp_st_s32((node + 96 /*Node.f96*/), (-1));
                pp_st_f32((node + 104 /*Node.f104*/), 0x0.0p+0f);
                if ((((s32)(mflags)) & 1024))
                    {
                        pp_st_u32((node + 108 /*Node.state*/), ((u32)(rec)));
                    }
                if ((((s32)(mflags)) & 128))
                    {
                        (flags = (u32)((u32)flags | (u32)(((u32)(32768)))));
                    }
                if ((((s32)(pp_ld_u16((md + 18 /*Metadata48.flags*/)))) & 64))
                    {
                        (flags = (u32)((u32)flags | (u32)(((u32)(4194304)))));
                    }
                if ((!((((s32)(mflags)) & 4))))
                    {
                        if ((((s32)(pp_ld_s8((md + 22 /*Metadata48.category*/)))) == 5))
                            {
                                pp_st_u8((node + 4 /*Node.flags*/), ((u8)(0)));
                            }
                        else
                            {
                                pp_st_u8((node + 4 /*Node.flags*/), ((u8)(2)));
                            }
                    }
                else
                    {
                        pp_st_u8((node + 4 /*Node.flags*/), ((u8)(0)));
                    }
                if (((((s32)(pp_ld_s8((md + 22 /*Metadata48.category*/)))) == 4) && (src != ((u32)(0)))))
                    {
                        ({ u32 _t3 = (node + 4 /*Node.flags*/); pp_st_u8(_t3, (u8)((s32)pp_ld_u8(_t3) | (s32)(16))); });
                    }
                if ((((s32)(pp_ld_s8((md + 22 /*Metadata48.category*/)))) == 6))
                    {
                        if ((pp_call_i(0x800A464Cu, "ii", "func_800A464C", 2, pp_ai((u32)((rec + 0 /*Place.name*/))), pp_ai((u32)(0x80121D48u))) != ((u32)(0))))
                            {
                                ({ u32 _t4 = (node + 4 /*Node.flags*/); pp_st_u8(_t4, (u8)((s32)pp_ld_u8(_t4) | (s32)(64))); });
                                ({ u32 _t5 = 0x801515F0u; s32 _o = pp_ld_s32(_t5); s32 _n = (s32)(_o + 1); pp_st_s32(_t5, _n); _o; });
                            }
                        else
                            {
                                ({ u32 _t6 = 0x80151688u; s32 _o = pp_ld_s32(_t6); s32 _n = (s32)(_o + 1); pp_st_s32(_t6, _n); _o; });
                            }
                    }
                if (place)
                    {
                        if ((src != ((u32)(0))))
                            {
                                pp_st_f32(((node + 56 /*Node.pos*/) + (u32)(0) * 4u), pp_ld_f32(((rec + 52 /*Place.pos*/) + (u32)(0) * 4u)));
                                pp_st_f32(((node + 56 /*Node.pos*/) + (u32)(1) * 4u), pp_ld_f32(((rec + 52 /*Place.pos*/) + (u32)(1) * 4u)));
                                pp_st_f32(((node + 56 /*Node.pos*/) + (u32)(2) * 4u), pp_ld_f32(((rec + 52 /*Place.pos*/) + (u32)(2) * 4u)));
                                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((rec + 16 /*Place.matrix*/))))), pp_ai((u32)(((u32)((node + 20 /*Node.matrix*/))))));
                            }
                        else
                            {
                                pp_st_f32(((node + 56 /*Node.pos*/) + (u32)(0) * 4u), pp_ld_f32((pos + (u32)(0) * 4u)));
                                pp_st_f32(((node + 56 /*Node.pos*/) + (u32)(1) * 4u), pp_ld_f32((pos + (u32)(1) * 4u)));
                                pp_st_f32(((node + 56 /*Node.pos*/) + (u32)(2) * 4u), pp_ld_f32((pos + (u32)(2) * 4u)));
                                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)((node + 20 /*Node.matrix*/))))));
                            }
                        if ((((s32)(mflags)) & 2048))
                            {
                                (flags = (u32)((u32)flags | (u32)(((u32)(262144)))));
                                (res = (s32)((-1)));
                            }
                        else
                            if ((((s32)(parent)) == (-2)))
                                {
                                    (res = (s32)(((s32)pp_call_i(0x800AB53Cu, "i", "func_800AB53C", 1, pp_ai((u32)(pos))))));
                                }
                            else
                                {
                                    (res = (s32)(((s32)(parent))));
                                }
                        if ((((s32)(pp_ld_s8((md + 22 /*Metadata48.category*/)))) == 6))
                            {
                                (res = (s32)((-1)));
                                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)((node + 20 /*Node.matrix*/))))));
                                (flags = (u32)((u32)flags | (u32)(((u32)(335872)))));
                            }
                        if (((((s32)(pp_ld_s16(0x8014A108u))) < 2) || (!((((s32)(mflags)) & 256)))))
                            {
                                pp_st_s32((node + 12 /*Node.handle*/), ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(pp_ld_s32((node + 8 /*Node.key*/)))), pp_ai((u32)(((u32)((node + 20 /*Node.matrix*/))))), pp_ai((u32)(((s16)(res)))), pp_ai((u32)(((s32)(flags)))))));
                            }
                        if ((((((s32)(mflags)) & 768)) && (res >= 0)))
                            {
                                (owner = (u32)(pp_ld_u32(((0x8012E700u + (u32)(res) * 68u) + 8 /*Ent.owner*/))));
                                ({ u32 _t7 = ((node + 56 /*Node.pos*/) + (u32)(0) * 4u); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) - (f32)(pp_ld_f32((owner + (u32)(9) * 4u))))); });
                                ({ u32 _t8 = ((node + 56 /*Node.pos*/) + (u32)(1) * 4u); pp_st_f32(_t8, (f32)((f32)pp_ld_f32(_t8) - (f32)(pp_ld_f32((owner + (u32)(10) * 4u))))); });
                                ({ u32 _t9 = ((node + 56 /*Node.pos*/) + (u32)(2) * 4u); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) - (f32)(pp_ld_f32((owner + (u32)(11) * 4u))))); });
                            }
                        if (((((s32)(pp_ld_s8((md + 22 /*Metadata48.category*/)))) == 4) && (pp_call_f(0x800ABB58u, "i", "func_800ABB58", 1, pp_ai((u32)(pp_ld_s32((node + 8 /*Node.key*/))))) < 0x1.9000000000000p+5f)))
                            {
                                pp_st_s32(((0x8012E700u + (u32)(pp_ld_s32((node + 12 /*Node.handle*/))) * 68u) + 0 /*Ent.flags*/), ((s32)((pp_func_800AC660(((s16)(pp_ld_s32((node + 12 /*Node.handle*/))))) | ((u32)(32))))));
                            }
                        pp_call_v(0x800ABBD0u, "ii", "transmission_shift", 2, pp_ai((u32)(((u32)((node + 68 /*Node.xform*/))))), pp_ai((u32)(pp_ld_s32((node + 12 /*Node.handle*/)))));
                    }
                if ((pp_ld_f32((md + 24 /*Metadata48.value*/)) == (-0x1.0000000000000p+0f)))
                    {
                        pp_st_f32((node + 84 /*Node.f84*/), pp_call_f(0x800ABB58u, "i", "func_800ABB58", 1, pp_ai((u32)(pp_ld_s32((node + 8 /*Node.key*/))))));
                    }
                else
                    {
                        pp_st_f32((node + 84 /*Node.f84*/), pp_ld_f32((md + 24 /*Metadata48.value*/)));
                    }
                if ((((s32)(pp_ld_s16((md + 16 /*Metadata48.kind*/)))) != 6))
                    {
                        ({ u32 _t10 = (node + 4 /*Node.flags*/); pp_st_u8(_t10, (u8)((s32)pp_ld_u8(_t10) | (s32)(8))); });
                    }
                if ((src != ((u32)(0))))
                    {
                        pp_st_s32((node + 8 /*Node.key*/), pp_ld_s32((rec + 76 /*Place.key*/)));
                    }
                else
                    if ((((s32)(pp_ld_s8((md + 22 /*Metadata48.category*/)))) == 4))
                        {
                            pp_st_s32((node + 8 /*Node.key*/), pp_ld_s32(((pp_ld_u32(0x801392D0u) + (u32)(index) * 36u) + 32 /*Scene36.key*/)));
                        }
                if ((pp_ld_u32(0x801174B4u) & ((u32)(4194304))))
                    {
                        if ((pp_ld_s32(0x8014A110u) == 6))
                            {
                                pp_st_u32(((((u32)(pp_call_i(0x8008E3C0u, "i", "func_8008E3C0", 1, pp_ai((u32)(0x80151AA8u)))))) + (u32)(1) * 4u), node);
                            }
                        pp_engine_torque_calc(node);
                    }
                return 1;
            }
        return 0;
    }
}

/* engine_sound_update @ 0x800B2DF8: mechanically ported by port.py */
void pp_engine_sound_update(void)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        s32 j;
        s32 offset;
        s32 enabled;
        s32 other;
        u32 node;
        u32 key;
        u32 slot;
        if ((((pp_ld_u32(0x801174B4u) & ((u32)(8)))) && (!pp_ld_s8(0x80156994u))))
            {
                return;
            }
        if (pp_ld_s32(0x801392D4u))
            {
                pp_st_f32(((_fp + 0) + 8 /*.z*/), pp_st_f32(((_fp + 0) + 0 /*.x*/), pp_st_f32(((_fp + 0) + 4 /*.y*/), 0x0.0p+0f)));
                for (((i = (s32)(0)), (offset = (s32)(0))); (i < pp_ld_s32(0x801392D4u)); ((i++), (offset = (s32)((s32)offset + (s32)(36)))))
                    {
                        if (((pp_ld_s32(0x8014A110u) == 2) && (((s32)(pp_ld_s16(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 22 /*Scene36.action*/)))) > 0)))
                            {
                                for ((j = (s32)(0)); (j < ((s32)(pp_ld_s16(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 20 /*Scene36.count*/))))); (j++))
                                    {
                                        if ((pp_ld_u32(((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 28 /*Scene36.resources*/)) + (u32)(j) * 68u) + 64 /*Resource68.flags*/)) & ((u32)(16777216))))
                                            {
                                                goto process;
                                            }
                                    }
                                if ((((s32)(pp_ld_s16(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 22 /*Scene36.action*/)))) > 0))
                                    {
                                        pp_call_v(0x800B2CB4u, "i", "func_800B2CB4", 1, pp_ai((u32)(((u32)(pp_ld_s16(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 22 /*Scene36.action*/)))))));
                                    }
                                continue;
                            }
process:
                        if (((((((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 16 /*Scene36.flags*/)) & ((u32)(4)))) && ((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 16 /*Scene36.flags*/)) & ((u32)(8)))))) || ((((s32)(pp_ld_s8(0x80152570u))) && ((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 16 /*Scene36.flags*/)) & ((u32)(8))))))) || (((!pp_ld_s8(0x80152570u)) && ((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 16 /*Scene36.flags*/)) & ((u32)(4))))))))
                            {
                                (enabled = (s32)((((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 16 /*Scene36.flags*/)) & ((u32)(32768)))) ? 0 : 1)));
                                (other = (s32)((((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 16 /*Scene36.flags*/)) & ((u32)(16)))) ? 0 : 1)));
                                for ((j = (s32)(0)); (j < ((s32)(pp_ld_s16(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 20 /*Scene36.count*/))))); (j++))
                                    {
                                        if (pp_ld_s8(0x80150DD0u))
                                            {
                                                ({ u32 _t1 = ((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 28 /*Scene36.resources*/)) + (u32)(j) * 68u) + 64 /*Resource68.flags*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) & (u32)(((u32)((~4096)))))); });
                                            }
                                        if ((pp_ld_u32(((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 28 /*Scene36.resources*/)) + (u32)(j) * 68u) + 64 /*Resource68.flags*/)) & ((u32)(1))))
                                            {
                                                pp_transmission_ratio_get(((u32)((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))))), ((s16)((-1))), ((_fp + 0) + 0 /*.x*/), ((u32)(0)), ((s8)(i)), enabled, other);
                                            }
                                    }
                                if ((((s32)(pp_ld_s8(0x80150DD0u))) && (((s32)(pp_ld_s16(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 22 /*Scene36.action*/)))) > 0)))
                                    {
                                        pp_call_v(0x800B2D20u, "i", "listener_position_set", 1, pp_ai((u32)(((s32)(pp_ld_s16(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 22 /*Scene36.action*/)))))));
                                    }
                            }
                        else
                            if ((pp_ld_u32(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 16 /*Scene36.flags*/)) & ((u32)(2048))))
                                {
                                    pp_call_v(0x800B2CB4u, "i", "func_800B2CB4", 1, pp_ai((u32)(((u32)(pp_ld_s16(((((u32)((((u32)(((u32)(pp_ld_u32(0x801392D0u)))) + (u32)(offset) * 1u))))) + 22 /*Scene36.action*/)))))));
                                }
                    }
            }
        if ((!pp_ld_s8(0x80150DD0u)))
            {
                for ((i = (s32)(0)); (i < 8); (i++))
                    {
                        if (pp_ld_s8((0x80150E28u + (u32)(i) * 1u)))
                            {
                                pp_st_u32((0x80150E68u + (u32)(i) * 4u), ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)((((s32)(pp_ld_u8((0x80117510u + (u32)(i) * 1u)))) * ((s32)(pp_ld_s8((0x80150E28u + (u32)(i) * 1u)))))))))));
                            }
                    }
                if (pp_ld_s32(0x80150F78u))
                    {
                        pp_st_u32(0x80150F38u, ((u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)((pp_ld_s32(0x80150F78u) * 64)))))));
                    }
                for ((i = (s32)(0)); (i < pp_ld_s32(0x801497ECu)); (i++))
                    {
                        (key = (u32)(pp_ld_u32((pp_ld_u32(0x801497C0u) + (u32)(i) * 4u))));
                        (node = (u32)(pp_ld_u32((0x80143FC8u + 16 /*Pool.head*/))));
                        while ((node != ((u32)(0))))
                            {
                                if ((((((s32)(pp_ld_u8((node + 4 /*Node.flags*/)))) & 8)) && (((u32)(pp_ld_s32((node + 8 /*Node.key*/)))) == key)))
                                    {
                                        pp_st_u32((pp_ld_u32(0x801497C0u) + (u32)(i) * 4u), ((u32)(node)));
                                        break;
                                    }
                                (node = (u32)(pp_ld_u32((node + 0 /*Node.next*/))));
                            }
                        if ((key == pp_ld_u32((pp_ld_u32(0x801497C0u) + (u32)(i) * 4u))))
                            {
                                pp_st_u32((pp_ld_u32(0x801497C0u) + (u32)(i) * 4u), ((u32)(0)));
                            }
                    }
            }
        if ((pp_ld_s32(0x8014A110u) == 6))
            {
                for ((i = (s32)(0)); (i < 16); (i++))
                    {
                        pp_st_s16((((((u32)(pp_ld_u32((0x80150E68u + (u32)(5) * 4u))))) + (u32)(i) * 136u) + 134 /*Slot136.active*/), ((s16)(0)));
                        pp_st_s32(((((((u32)(pp_ld_u32((0x80150E68u + (u32)(5) * 4u))))) + (u32)(i) * 136u) + 0 /*Slot136.object*/) + (u32)(0) * 4u), (-1));
                        pp_st_s32(((((((u32)(pp_ld_u32((0x80150E68u + (u32)(5) * 4u))))) + (u32)(i) * 136u) + 0 /*Slot136.object*/) + (u32)(1) * 4u), (-1));
                        pp_st_s32(((((((u32)(pp_ld_u32((0x80150E68u + (u32)(5) * 4u))))) + (u32)(i) * 136u) + 0 /*Slot136.object*/) + (u32)(2) * 4u), (-1));
                    }
            }
        pp_st_s32(0x80150F80u, 0);
        for ((i = (s32)(0)); (i < 8); (i++))
            {
                if (pp_ld_s8((0x80150E28u + (u32)(i) * 1u)))
                    {
                        pp_st_u32((0x80150E98u + (u32)(i) * 4u), pp_ld_u32((0x80150E68u + (u32)(i) * 4u)));
                    }
            }
        (node = (u32)(pp_ld_u32((0x80143FC8u + 16 /*Pool.head*/))));
        while ((node != ((u32)(0))))
            {
                pp_engine_torque_calc(node);
                (node = (u32)(pp_ld_u32((node + 0 /*Node.next*/))));
            }
        if ((pp_ld_s32(0x8014A110u) == 6))
            {
                pp_call_v(0x8039133Cu, "i", "func_8039133C", 1, pp_ai((u32)(((s32)(pp_ld_s8(0x80150DD0u))))));
            }
    }
}

PPRet pp_thunk_engine_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_engine_sound_update();
    return r;
}
const PPPortInfo pp_info_engine_sound_update = { "engine_sound_update", 0x800B2DF8u, "", 'v', 32, pp_thunk_engine_sound_update, 'g' };

static /* func_800AC660 @ 0x800AC660: mechanically ported by port.py */
u32 pp_func_800AC660(s16 id)
{
    {
        return ((u32)(pp_ld_s32(((0x8012E700u + (u32)(id) * 68u) + 0 /*Ent.flags*/))));
    }
}
