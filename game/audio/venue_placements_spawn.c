/*
 * venue_placements_spawn — instantiates the placed objects of the current venue.
 * (The name is a leftover; it does not touch sound.)
 *
 * Returns at once if bit 8 of debug_flags (0x801174B4) is set while 0x80156994
 * is 0. Otherwise it walks the placement records at *0x801392D0 (36 bytes each,
 * count at 0x801392D4). A record with an action tag above 0 is skipped in game
 * mode 2 (0x8014A110) unless one of its resources has flag 0x1000000, and its
 * moving-collision tag is disabled with movcoll_disable_tag. Records chosen by
 * flag bits 4 and 8 (against the byte 0x80152570) spawn each resource that has
 * flag bit 1 as an object node with venue_object_spawn_node; with the byte
 * 0x80150DD0 set, movcoll_restore_tag(action) is called for the tag too.
 * Records with flag 2048 only disable their tag.
 *
 * With 0x80150DD0 clear it also allocates the per-category object arrays
 * (eight categories, counts at 0x80150E28) and the 64-byte moving-body table
 * from the heap, and resolves the keys at 0x801497C0 to nodes. In game mode 6
 * it clears the sixteen 136-byte slots of category 5. At the end it resets the
 * counter 0x80150F80, copies the category array bases to 0x80150E98 and runs
 * venue_object_node_activate on every node of the pool at 0x80143FC8; mode 6 then
 * calls func_8039133C.
 *
 * Static helpers:
 *  - venue_object_spawn_node: spawns one node from a placement resource. It
 *    matches the resource name against the 122-entry object table at
 *    0x80117530, skips names with the "_FW"/"_BW" suffix that do not fit the
 *    byte 0x80152570, takes a node from the pool, fills in its position,
 *    matrix, scene node and flags, and returns 1 (0 when no table entry
 *    matches).
 *  - venue_object_node_activate: activates a node: assigns its state, applies its
 *    texture, starts its animation record and calls its callback or sets up
 *    its moving collision body, as the table entry's flags say.
 *  - scene_node_flags_get: returns the flags word of a scene record.
 *
 * ROM: 0x800B2DF8 (1428 bytes)  venue_placements_spawn
 * ROM: 0x800ABCC8  venue_object_spawn_node
 * ROM: 0x800AB7D8  venue_object_node_activate
 * ROM: 0x800AC660  scene_node_flags_get
 */
#include "pp_rt.h"

static void pp_venue_object_node_activate(u32 node);
static void pp_sound_node_state_assign(u32 node, u32 metadata, s32 category);
static s32 pp_venue_object_spawn_node(u32 rec, s16 parent, u32 pos, u32 src, s8 index, s32 place, s32 other);
void pp_venue_placements_spawn(void);
static u32 pp_scene_node_flags_get(s16 id);

/* String constants: "GOLD" at 0x80121D48, "_FW" at 0x80121D44, "_BW" at 0x80121D40. */



static
void pp_venue_object_node_activate(u32 node)
{
    PP_FRAME(_fp, 16);
    {
        u32 metadata;
        s32 category;
        s32 resource;
        u16 value;
        u32 animation;
        metadata = 0x80117530u + (u32)pp_ld_s16(node + 16 /*Node.metadata*/) * 48u;
        category = pp_ld_s8(metadata + 22 /*Metadata48.category*/);
        pp_sound_node_state_assign(node, metadata, category);
        if (pp_ld_s16(node + 88 /*Node.texture*/) != -1)
            {
                resource = (s16)pp_ld_s32(node + 12 /*Node.handle*/);
                value = pp_ld_u16(0x801427C0u + (u32)pp_ld_s16(node + 88 /*Node.texture*/) * 2u);
                pp_st_u16(0x8012E700u + (u32)resource * 68u + 20 /*Ent.id*/, value);
            }
        if (pp_ld_u16(metadata + 18 /*Metadata48.flags*/) & 2)
            {
                animation = pp_call_i(0x80090284u, "", "effect_node_alloc", 0);
                if (animation)
                    {
                        pp_st_s16(animation + 4 /*Animation24.state*/, 0);
                        pp_st_u32(animation + 20 /*Animation24.data*/, pp_ld_u32(metadata + 12 /*Metadata48.animation*/));
                        pp_st_u32(animation + 12 /*Animation24.node*/, node);
                        pp_st_f32(animation + 16 /*Animation24.time*/, 0.0f);
                        pp_st_u32(animation + 0 /*Animation24.next*/, pp_ld_u32(0x801391F0u));
                        pp_st_u32(0x801391F0u, animation);
                        if ((pp_ld_u16(metadata + 18 /*Metadata48.flags*/) & 4) && pp_ld_u32(metadata + 8 /*Metadata48.callback*/))
                            pp_call_v(pp_ld_u32(metadata + 8 /*Metadata48.callback*/), "i", "indirect", 1, pp_ai(node));
                    }
            }
        if (pp_ld_u16(metadata + 18 /*Metadata48.flags*/) & 16384)
            {
                if ((pp_ld_u8(node + 4 /*Node.flags*/) & 16) == 0)
                    pp_call_v(pp_ld_u32(metadata + 8 /*Metadata48.callback*/), "i", "indirect", 1, pp_ai(node));
                else
                    {
                        pp_copy(_fp + 0, 0x80118DFCu, 12u);
                        pp_call_v(0x800AB750u, "iiii", "movcoll_body_set", 4, pp_ai((u32)(s32)pp_ld_s8(node + 101 /*Node.index*/)), pp_ai(_fp + 0), pp_ai(node + 68 /*Node.xform*/), pp_ai(node + 20 /*Node.matrix*/));
                    }
            }
    }
}

static
void pp_sound_node_state_assign(u32 node, u32 metadata, s32 category)
{
    {
        s32 index;
        s32 j;
        u32 matrix;
        u32 scene;
        u32 slot;
        if (!(pp_ld_u32(0x801174B4u) & 4194304))
            {
                if (pp_ld_u16(metadata + 18 /*Metadata48.flags*/) & 8)
                    {
                        pp_st_u32(node + 108 /*Node.state*/, pp_ld_u32(0x80150E98u + (u32)category * 4u));
                        if (!(pp_ld_u8(node + 4 /*Node.flags*/) & 16) && category == 4)
                            {
                                j = pp_ld_s8(node + 101 /*Node.index*/);
                                pp_st_u32(pp_ld_u32(node + 108 /*Node.state*/), pp_ld_u32(0x801392D0u) + (u32)j * 36u);
                                if (pp_ld_u32(0x801392D0u))
                                    {
                                    }
                                if (pp_ld_u32(pp_ld_u32(pp_ld_u32(node + 108 /*Node.state*/)) + 16 /*Scene36.flags*/) & 16)
                                    pp_st_u8(node + 4 /*Node.flags*/, (u8)(pp_ld_u8(node + 4 /*Node.flags*/) & ~8));
                            }
                        pp_st_u32(0x80150E98u + (u32)category * 4u, pp_ld_u32(0x80150E98u + (u32)category * 4u) + (u32)(s32)pp_ld_u8(0x80117510u + (u32)category * 1u) * 1u);
                    }
                else
                    if (category != 7)
                        {
                            pp_st_u32(node + 108 /*Node.state*/, pp_ld_u32(0x80118DDCu + (u32)category * 4u) + (u32)(pp_ld_u8(0x80117510u + (u32)category * 1u) * pp_ld_s8(metadata + 23 /*Metadata48.element*/)) * 1u);
                        }
                if (pp_ld_s16(metadata + 16 /*Metadata48.kind*/) == 4)
                    {
                        pp_st_s8(node + 101 /*Node.index*/, (s8)({ u32 _t2 = 0x80150F80u; s32 _o = pp_ld_s32(_t2); s32 _n = _o + 1; pp_st_s32(_t2, _n); _o; }));
                        matrix = pp_ld_u32(0x80150F38u) + (u32)pp_ld_s8(node + 101 /*Node.index*/) * 64u;
                        pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(matrix + 4 /*Matrix64.matrix*/));
                        for (index = 0; index < 3; index++)
                            {
                                pp_st_f32(matrix + 52 /*Matrix64.velocity*/ + (u32)index * 4u, 0.0f);
                                pp_st_f32(matrix + 40 /*Matrix64.position*/ + (u32)index * 4u, 0.0f);
                            }
                        index = pp_f2i_s32(pp_ld_f32(0x80117530u + (u32)pp_ld_s16(node + 16 /*Node.metadata*/) * 48u + 24 /*Metadata48.value*/));
                        pp_st_u32(matrix + 0 /*Matrix64.record*/, 0x80118C10u + (u32)(index * 32) * 1u);
                    }
            }
        else
            if ((pp_ld_u16(metadata + 18 /*Metadata48.flags*/) & 8) && pp_ld_s8(metadata + 22 /*Metadata48.category*/) == 5)
                {
                    slot = pp_ld_u32(0x80150E68u + 5 * 4u);
                    for (index = 0; index < 16; index++, ({ u32 _o = slot; slot += 136u; _o; }))
                        {
                            if (!pp_ld_s16(slot + 134 /*Slot136.active*/) && pp_ld_s32(slot + 0 /*Slot136.object*/ + 0 * 4u) == -1 && pp_ld_s32(slot + 0 /*Slot136.object*/ + 1 * 4u) == -1 && pp_ld_s32(slot + 0 /*Slot136.object*/ + 2 * 4u) == -1)
                                break;
                        }
                    pp_st_s16(slot + 134 /*Slot136.active*/, 1);
                    pp_st_u32(node + 108 /*Node.state*/, pp_ld_u32(0x80150E98u + (u32)category * 4u) + (u32)(pp_ld_u8(0x80117510u + (u32)category * 1u) * index) * 1u);
                }
    }
}

static
s32 pp_venue_object_spawn_node(u32 rec, s16 parent, u32 pos, u32 src, s8 index, s32 place, s32 other)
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
        if (src != 0)
            {
                flags = pp_ld_u32(rec + 64 /*Place.flags*/);
            }
        else
            {
                flags = 0;
            }
        for (i = 0; i < 122; i++)
            {
                md = 0x80117530u + (u32)i * 48u;
                if ((s32)pp_call_i(0x800950ACu, "iii", "strncmp", 3, pp_ai(rec + 0 /*Place.name*/), pp_ai(pp_ld_u32(md + 0 /*Metadata48.name*/)), pp_ai((u32)(s32)pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai(pp_ld_u32(md + 0 /*Metadata48.name*/))))) != 0)
                    {
                        continue;
                    }
                if ((pp_ld_u32(0x801174B4u) & 8) && !pp_ld_s8(0x80156994u))
                    {
                        return 1;
                    }
                if (pp_ld_s32(0x8014A110u) == 2 && pp_ld_s16(md + 16 /*Metadata48.kind*/) == 4 && other)
                    {
                        return 1;
                    }
                if (!pp_ld_s8(0x80156994u) && !(pp_ld_u16(md + 18 /*Metadata48.flags*/) & 32))
                    {
                        return 1;
                    }
                if (!(pp_ld_u16(md + 18 /*Metadata48.flags*/) & ~4))
                    {
                        return 1;
                    }
                team = -1;
                if (pp_call_i(0x800A464Cu, "ii", "strstr", 2, pp_ai(rec + 0 /*Place.name*/), pp_ai(0x80121D40u)) != 0)
                    {
                        team = 1;
                    }
                if (pp_call_i(0x800A464Cu, "ii", "strstr", 2, pp_ai(rec + 0 /*Place.name*/), pp_ai(0x80121D44u)) != 0)
                    {
                        team = 0;
                    }
                if ((pp_ld_s8(0x80152570u) && team == 0) || (!pp_ld_s8(0x80152570u) && team == 1))
                    {
                        return 1;
                    }
                node = pp_call_i(0x8008E3C0u, "i", "obj_pool_alloc", 1, pp_ai(0x80143FC8u));
                if (node == 0)
                    {
                        return 1;
                    }
                mflags = pp_ld_u16(md + 18 /*Metadata48.flags*/);
                if (mflags & 8)
                    {
                        ({ u32 _t1 = 0x80150E28u + (u32)pp_ld_s8(md + 22 /*Metadata48.category*/) * 1u; s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o + 1); pp_st_s8(_t1, _n); _o; });
                    }
                if (mflags & 32768)
                    {
                        pp_st_s32(0x80150F78u, pp_ld_s32(0x80150F78u) + 1);
                    }
                pp_st_s32(node + 8 /*Node.key*/, (s32)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(pp_ld_u32(md + 4 /*Metadata48.file*/)), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)));
                pp_st_s16(node + 16 /*Node.metadata*/, (s16)i);
                shape = pp_ld_s16(md + 20 /*Metadata48.f20*/);
                pp_st_s8(node + 92 /*Node.f92*/, -1);
                pp_st_s16(node + 80 /*Node.f80*/, shape);
                pp_st_s16(node + 88 /*Node.texture*/, shape);
                pp_st_s8(node + 101 /*Node.index*/, index);
                pp_st_s16(node + 90 /*Node.f90*/, 0);
                pp_st_s32(node + 96 /*Node.f96*/, -1);
                pp_st_f32(node + 104 /*Node.f104*/, 0.0f);
                if (mflags & 1024)
                    {
                        pp_st_u32(node + 108 /*Node.state*/, rec);
                    }
                if (mflags & 128)
                    {
                        flags = flags | 32768;
                    }
                if (pp_ld_u16(md + 18 /*Metadata48.flags*/) & 64)
                    {
                        flags = flags | 4194304;
                    }
                if (!(mflags & 4))
                    {
                        if (pp_ld_s8(md + 22 /*Metadata48.category*/) == 5)
                            {
                                pp_st_u8(node + 4 /*Node.flags*/, 0);
                            }
                        else
                            {
                                pp_st_u8(node + 4 /*Node.flags*/, 2);
                            }
                    }
                else
                    {
                        pp_st_u8(node + 4 /*Node.flags*/, 0);
                    }
                if (pp_ld_s8(md + 22 /*Metadata48.category*/) == 4 && src != 0)
                    {
                        pp_st_u8(node + 4 /*Node.flags*/, (u8)(pp_ld_u8(node + 4 /*Node.flags*/) | 16));
                    }
                if (pp_ld_s8(md + 22 /*Metadata48.category*/) == 6)
                    {
                        if (pp_call_i(0x800A464Cu, "ii", "strstr", 2, pp_ai(rec + 0 /*Place.name*/), pp_ai(0x80121D48u)) != 0)
                            {
                                pp_st_u8(node + 4 /*Node.flags*/, (u8)(pp_ld_u8(node + 4 /*Node.flags*/) | 64));
                                pp_st_s32(0x801515F0u, pp_ld_s32(0x801515F0u) + 1);
                            }
                        else
                            {
                                pp_st_s32(0x80151688u, pp_ld_s32(0x80151688u) + 1);
                            }
                    }
                if (place)
                    {
                        if (src != 0)
                            {
                                pp_st_f32(node + 56 /*Node.pos*/ + 0 * 4u, pp_ld_f32(rec + 52 /*Place.pos*/ + 0 * 4u));
                                pp_st_f32(node + 56 /*Node.pos*/ + 1 * 4u, pp_ld_f32(rec + 52 /*Place.pos*/ + 1 * 4u));
                                pp_st_f32(node + 56 /*Node.pos*/ + 2 * 4u, pp_ld_f32(rec + 52 /*Place.pos*/ + 2 * 4u));
                                pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(rec + 16 /*Place.matrix*/), pp_ai(node + 20 /*Node.matrix*/));
                            }
                        else
                            {
                                pp_st_f32(node + 56 /*Node.pos*/ + 0 * 4u, pp_ld_f32(pos + 0 * 4u));
                                pp_st_f32(node + 56 /*Node.pos*/ + 1 * 4u, pp_ld_f32(pos + 1 * 4u));
                                pp_st_f32(node + 56 /*Node.pos*/ + 2 * 4u, pp_ld_f32(pos + 2 * 4u));
                                pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(node + 20 /*Node.matrix*/));
                            }
                        if (mflags & 2048)
                            {
                                flags = flags | 262144;
                                res = -1;
                            }
                        else
                            if (parent == -2)
                                {
                                    res = (s32)pp_call_i(0x800AB53Cu, "i", "road_box_scene_find", 1, pp_ai(pos));
                                }
                            else
                                {
                                    res = parent;
                                }
                        if (pp_ld_s8(md + 22 /*Metadata48.category*/) == 6)
                            {
                                res = -1;
                                pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(node + 20 /*Node.matrix*/));
                                flags = flags | 335872;
                            }
                        if (pp_ld_s16(0x8014A108u) < 2 || !(mflags & 256))
                            {
                                pp_st_s32(node + 12 /*Node.handle*/, (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai((u32)pp_ld_s32(node + 8 /*Node.key*/)), pp_ai(node + 20 /*Node.matrix*/), pp_ai((u32)(s16)res), pp_ai((u32)(s32)flags)));
                            }
                        if ((mflags & 768) && res >= 0)
                            {
                                owner = pp_ld_u32(0x8012E700u + (u32)res * 68u + 8 /*Ent.owner*/);
                                pp_st_f32(node + 56 /*Node.pos*/ + 0 * 4u, pp_ld_f32(node + 56 /*Node.pos*/ + 0 * 4u) - pp_ld_f32(owner + 9 * 4u));
                                pp_st_f32(node + 56 /*Node.pos*/ + 1 * 4u, pp_ld_f32(node + 56 /*Node.pos*/ + 1 * 4u) - pp_ld_f32(owner + 10 * 4u));
                                pp_st_f32(node + 56 /*Node.pos*/ + 2 * 4u, pp_ld_f32(node + 56 /*Node.pos*/ + 2 * 4u) - pp_ld_f32(owner + 11 * 4u));
                            }
                        if (pp_ld_s8(md + 22 /*Metadata48.category*/) == 4 && pp_call_f(0x800ABB58u, "i", "model_record_f10_get", 1, pp_ai((u32)pp_ld_s32(node + 8 /*Node.key*/))) < 5.0e1f)
                            {
                                pp_st_s32(0x8012E700u + (u32)pp_ld_s32(node + 12 /*Node.handle*/) * 68u + 0 /*Ent.flags*/, (s32)(pp_scene_node_flags_get((s16)pp_ld_s32(node + 12 /*Node.handle*/)) | 32));
                            }
                        pp_call_v(0x800ABBD0u, "ii", "scene_node_world_pos", 2, pp_ai(node + 68 /*Node.xform*/), pp_ai((u32)pp_ld_s32(node + 12 /*Node.handle*/)));
                    }
                if (pp_ld_f32(md + 24 /*Metadata48.value*/) == -1.0f)
                    {
                        pp_st_f32(node + 84 /*Node.f84*/, pp_call_f(0x800ABB58u, "i", "model_record_f10_get", 1, pp_ai((u32)pp_ld_s32(node + 8 /*Node.key*/))));
                    }
                else
                    {
                        pp_st_f32(node + 84 /*Node.f84*/, pp_ld_f32(md + 24 /*Metadata48.value*/));
                    }
                if (pp_ld_s16(md + 16 /*Metadata48.kind*/) != 6)
                    {
                        pp_st_u8(node + 4 /*Node.flags*/, (u8)(pp_ld_u8(node + 4 /*Node.flags*/) | 8));
                    }
                if (src != 0)
                    {
                        pp_st_s32(node + 8 /*Node.key*/, pp_ld_s32(rec + 76 /*Place.key*/));
                    }
                else
                    if (pp_ld_s8(md + 22 /*Metadata48.category*/) == 4)
                        {
                            pp_st_s32(node + 8 /*Node.key*/, pp_ld_s32(pp_ld_u32(0x801392D0u) + (u32)index * 36u + 32 /*Scene36.key*/));
                        }
                if (pp_ld_u32(0x801174B4u) & 4194304)
                    {
                        if (pp_ld_s32(0x8014A110u) == 6)
                            {
                                pp_st_u32(pp_call_i(0x8008E3C0u, "i", "obj_pool_alloc", 1, pp_ai(0x80151AA8u)) + 1 * 4u, node);
                            }
                        pp_venue_object_node_activate(node);
                    }
                return 1;
            }
        return 0;
    }
}

void pp_venue_placements_spawn(void)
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
        if ((pp_ld_u32(0x801174B4u) & 8) && !pp_ld_s8(0x80156994u))
            {
                return;
            }
        if (pp_ld_s32(0x801392D4u))
            {
                pp_st_f32(_fp + 0 + 8 /*.z*/, pp_st_f32(_fp + 0 + 0 /*.x*/, pp_st_f32(_fp + 0 + 4 /*.y*/, 0.0f)));
                for (i = 0, offset = 0; i < pp_ld_s32(0x801392D4u); i++, offset = offset + 36)
                    {
                        if (pp_ld_s32(0x8014A110u) == 2 && pp_ld_s16(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 22 /*Scene36.action*/) > 0)
                            {
                                for (j = 0; j < pp_ld_s16(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 20 /*Scene36.count*/); j++)
                                    {
                                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 28 /*Scene36.resources*/) + (u32)j * 68u + 64 /*Resource68.flags*/) & 16777216)
                                            {
                                                goto process;
                                            }
                                    }
                                if (pp_ld_s16(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 22 /*Scene36.action*/) > 0)
                                    {
                                        pp_call_v(0x800B2CB4u, "i", "movcoll_disable_tag", 1, pp_ai((u32)pp_ld_s16(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 22 /*Scene36.action*/)));
                                    }
                                continue;
                            }
process:
                        if (((pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 16 /*Scene36.flags*/) & 4) && (pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 16 /*Scene36.flags*/) & 8)) || (pp_ld_s8(0x80152570u) && (pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 16 /*Scene36.flags*/) & 8)) || (!pp_ld_s8(0x80152570u) && (pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 16 /*Scene36.flags*/) & 4)))
                            {
                                enabled = (pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 16 /*Scene36.flags*/) & 32768) ? 0 : 1;
                                other = (pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 16 /*Scene36.flags*/) & 16) ? 0 : 1;
                                for (j = 0; j < pp_ld_s16(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 20 /*Scene36.count*/); j++)
                                    {
                                        if (pp_ld_s8(0x80150DD0u))
                                            {
                                                ({ u32 _t1 = pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 28 /*Scene36.resources*/) + (u32)j * 68u + 64 /*Resource68.flags*/; pp_st_u32(_t1, pp_ld_u32(_t1) & (u32)~4096); });
                                            }
                                        if (pp_ld_u32(pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 28 /*Scene36.resources*/) + (u32)j * 68u + 64 /*Resource68.flags*/) & 1)
                                            {
                                                pp_venue_object_spawn_node(pp_ld_u32(0x801392D0u) + (u32)offset * 1u, -1, _fp + 0 + 0 /*.x*/, 0, (s8)i, enabled, other);
                                            }
                                    }
                                if (pp_ld_s8(0x80150DD0u) && pp_ld_s16(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 22 /*Scene36.action*/) > 0)
                                    {
                                        pp_call_v(0x800B2D20u, "i", "movcoll_restore_tag", 1, pp_ai((u32)(s32)pp_ld_s16(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 22 /*Scene36.action*/)));
                                    }
                            }
                        else
                            if (pp_ld_u32(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 16 /*Scene36.flags*/) & 2048)
                                {
                                    pp_call_v(0x800B2CB4u, "i", "movcoll_disable_tag", 1, pp_ai((u32)pp_ld_s16(pp_ld_u32(0x801392D0u) + (u32)offset * 1u + 22 /*Scene36.action*/)));
                                }
                    }
            }
        if (!pp_ld_s8(0x80150DD0u))
            {
                for (i = 0; i < 8; i++)
                    {
                        if (pp_ld_s8(0x80150E28u + (u32)i * 1u))
                            {
                                pp_st_u32(0x80150E68u + (u32)i * 4u, pp_call_i(0x80097470u, "ii", "heap_alloc", 2, pp_ai(0), pp_ai((u32)(pp_ld_u8(0x80117510u + (u32)i * 1u) * pp_ld_s8(0x80150E28u + (u32)i * 1u)))));
                            }
                    }
                if (pp_ld_s32(0x80150F78u))
                    {
                        pp_st_u32(0x80150F38u, pp_call_i(0x80097470u, "ii", "heap_alloc", 2, pp_ai(0), pp_ai((u32)(pp_ld_s32(0x80150F78u) * 64))));
                    }
                for (i = 0; i < pp_ld_s32(0x801497ECu); i++)
                    {
                        key = pp_ld_u32(pp_ld_u32(0x801497C0u) + (u32)i * 4u);
                        node = pp_ld_u32(0x80143FC8u + 16 /*Pool.head*/);
                        while (node != 0)
                            {
                                if ((pp_ld_u8(node + 4 /*Node.flags*/) & 8) && (u32)pp_ld_s32(node + 8 /*Node.key*/) == key)
                                    {
                                        pp_st_u32(pp_ld_u32(0x801497C0u) + (u32)i * 4u, node);
                                        break;
                                    }
                                node = pp_ld_u32(node + 0 /*Node.next*/);
                            }
                        if (key == pp_ld_u32(pp_ld_u32(0x801497C0u) + (u32)i * 4u))
                            {
                                pp_st_u32(pp_ld_u32(0x801497C0u) + (u32)i * 4u, 0);
                            }
                    }
            }
        if (pp_ld_s32(0x8014A110u) == 6)
            {
                for (i = 0; i < 16; i++)
                    {
                        pp_st_s16(pp_ld_u32(0x80150E68u + 5 * 4u) + (u32)i * 136u + 134 /*Slot136.active*/, 0);
                        pp_st_s32(pp_ld_u32(0x80150E68u + 5 * 4u) + (u32)i * 136u + 0 /*Slot136.object*/ + 0 * 4u, -1);
                        pp_st_s32(pp_ld_u32(0x80150E68u + 5 * 4u) + (u32)i * 136u + 0 /*Slot136.object*/ + 1 * 4u, -1);
                        pp_st_s32(pp_ld_u32(0x80150E68u + 5 * 4u) + (u32)i * 136u + 0 /*Slot136.object*/ + 2 * 4u, -1);
                    }
            }
        pp_st_s32(0x80150F80u, 0);
        for (i = 0; i < 8; i++)
            {
                if (pp_ld_s8(0x80150E28u + (u32)i * 1u))
                    {
                        pp_st_u32(0x80150E98u + (u32)i * 4u, pp_ld_u32(0x80150E68u + (u32)i * 4u));
                    }
            }
        node = pp_ld_u32(0x80143FC8u + 16 /*Pool.head*/);
        while (node != 0)
            {
                pp_venue_object_node_activate(node);
                node = pp_ld_u32(node + 0 /*Node.next*/);
            }
        if (pp_ld_s32(0x8014A110u) == 6)
            {
                pp_call_v(0x8039133Cu, "i", "func_8039133C", 1, pp_ai((u32)(s32)pp_ld_s8(0x80150DD0u)));
            }
    }
}

PPRet pp_thunk_venue_placements_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_venue_placements_spawn();
    return r;
}
const PPPortInfo pp_info_venue_placements_spawn = { "venue_placements_spawn", 0x800B2DF8u, "", 'v', 32, pp_thunk_venue_placements_spawn, 'g' };

static
u32 pp_scene_node_flags_get(s16 id)
{
    {
        return (u32)pp_ld_s32(0x8012E700u + (u32)id * 68u + 0 /*Ent.flags*/);
    }
}
