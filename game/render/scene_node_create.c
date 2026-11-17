/*
 * scene_node_create — allocates and initialises a scene node and links it under a parent.
 *
 * Arguments: key/id, owner (matrix) pointer, parent node and the flags word.
 * Takes the first free record (id 0xFFFF) of the 68-byte table at 0x8012E700,
 * growing the live count at 0x80156990 (and the high-water mark at 0x801569A8)
 * when the table has no gap. The node gets the flags, a zero second word, the
 * owner, scale 1.0 twice, the id, child / sibling / +0x1A links of -1 and
 * its 36 bytes from +0x1C zeroed, then is linked as the last child of
 * parent (scene_node_link). Returns the new node's index.
 *
 * ROM: 0x8008E26C (300 bytes)
 */
#include "pp_rt.h"

s32 pp_scene_node_create(s32 a, u32 b, s16 parent, s32 d);

s32 pp_scene_node_create(s32 a, u32 b, s16 parent, s32 d)
{
    {
        u32 e;
        s32 i;
        s32 off;
        for (i = 0; i < pp_ld_s32(0x80156990u); i++)
            {
                if (pp_ld_u16(0x8012E700u + (u32)i * 68u + 20 /*Ent.id*/) == 65535)
                    {
                        break;
                    }
            }
        off = (s32)((u32)i * 68u);
        if (i == pp_ld_s32(0x80156990u))
            {
                pp_st_s32(0x80156990u, pp_ld_s32(0x80156990u) + 1);
            }
        if (pp_ld_s32(0x801569A8u) < pp_ld_s32(0x80156990u))
            {
                pp_st_s32(0x801569A8u, pp_ld_s32(0x80156990u));
            }
        e = 0x8012E700u + (u32)off * 1u;
        pp_st_s32(e + 0 /*Ent.w0*/, d);
        pp_st_s32(e + 4 /*Ent.w4*/, 0);
        pp_st_u32(e + 8 /*Ent.owner*/, b);
        pp_st_f32(e + 12 /*Ent.scaleA*/, 1.0f);
        pp_st_f32(e + 16 /*Ent.scaleB*/, 1.0f);
        pp_st_u16(e + 20 /*Ent.id*/, (u16)a);
        pp_st_s16(e + 22 /*Ent.link*/ + 0 * 2u, -1);
        pp_st_s16(e + 22 /*Ent.link*/ + 1 * 2u, -1);
        pp_st_s16(e + 22 /*Ent.link*/ + 2 * 2u, -1);
        pp_st_s32(e + 28 /*Ent.w28*/ + 0 * 4u, 0);
        pp_st_s32(e + 28 /*Ent.w28*/ + 1 * 4u, 0);
        pp_st_s32(e + 28 /*Ent.w28*/ + 2 * 4u, 0);
        pp_st_s32(e + 28 /*Ent.w28*/ + 3 * 4u, 0);
        pp_st_s32(e + 28 /*Ent.w28*/ + 4 * 4u, 0);
        pp_st_s32(e + 28 /*Ent.w28*/ + 5 * 4u, 0);
        pp_st_s32(e + 28 /*Ent.w28*/ + 6 * 4u, 0);
        pp_st_s32(e + 28 /*Ent.w28*/ + 7 * 4u, 0);
        pp_st_s32(e + 28 /*Ent.w28*/ + 8 * 4u, 0);
        pp_call_v(0x8008E19Cu, "ii", "scene_node_link", 2, pp_ai((u32)(s16)i), pp_ai((u32)parent));
        if (i < 0 || i >= pp_ld_s32(0x80156990u))
            {
                ;
            }
        return (s16)i;
    }
}

PPRet pp_thunk_scene_node_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_scene_node_create((s32)a[0].v.i, a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_create = { "scene_node_create", 0x8008E26Cu, "iiii", 'i', 32, pp_thunk_scene_node_create, 'g' };
