/*
 * venue_object_node_activate — initialises a world object node from its metadata
 * record.
 *
 * Looks up the node's 48-byte metadata record (table 0x80117530) and
 * assigns the node's state from its category (a per-category cursor that
 * advances by the category's entry size). A node with a texture index
 * gets its scene record id from the table at 0x801427C0. When metadata
 * flag 2 is set an animation record is taken from the effect free list,
 * given the metadata's animation data and linked at the head of the list
 * at 0x801391F0 (calling the metadata callback when flag 4 is set). With
 * flag 0x4000 it calls the metadata callback, or for a node with flag
 * bit 16 sets up a moving collision body from the node's transform. The
 * name is the original's; nothing here computes torque.
 *
 * ROM: 0x800AB7D8 (896 bytes)
 */
#include "pp_rt.h"

void pp_venue_object_node_activate(u32 node);
static void pp_sound_node_state_assign(u32 node, u32 metadata, s32 category);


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

PPRet pp_thunk_venue_object_node_activate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_venue_object_node_activate(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_venue_object_node_activate = { "venue_object_node_activate", 0x800AB7D8u, "i", 'v', 32, pp_thunk_venue_object_node_activate, 'g' };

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
