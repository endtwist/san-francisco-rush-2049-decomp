/*
 * movcoll_translate — moves the vertices of the moving-collision items with an id.
 *
 * Takes an id and an offset vector. For every item in the moving-collision table
 * (word at 0x801525EC, 32-byte items, count at 0x8015267C) with that id, the
 * vertex in the vertex table (word at 0x8015201C, 8 bytes per vertex; s16 position
 * with 5-bit fractions in 1/32 units) is decoded, offset, rounded to nearest and
 * packed back.
 *
 * ROM: 0x800C0294 (568 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/loaders/nl_formats.h"
#include "rom_calls.h"
#undef movcoll_translate   /* rom_calls.h: the registry call of this function */

void movcoll_translate(s32 id, const f32 *off);

/* Rounds a coordinate (in units) to the nearest 1/32 and returns that count of 1/32 units. */
static s32 to_fixed(f32 coordinate)
{
    if (coordinate * 32.0f < 0.0f)
        return pp_f2i_s32(coordinate * 32.0f - 0.5f);
    return pp_f2i_s32(coordinate * 32.0f + 0.5f);
}

/* movcoll_translate @ 0x800C0294: the items are heap records behind a pointer word (made at their addresses, as movcoll_restore_tag does), the
 * vertices are road data (NlRoadVert, 8 bytes: s16 x y z, and the three 5-bit fractions packed in `frac`) behind `g_verts`. */
void movcoll_translate(s32 id, const f32 *off)
{
    NlRoadVert *verts = (NlRoadVert *)g_verts;
    u32 items = nat_map_n64(movcoll_items);
    u32 i;

    for (i = 0; i < movcoll_item_count.unk_0_0; i++) {
        const MovcollItem *item = (const MovcollItem *)nat_obj_at(NAT_SID_MovcollItem, items + i * 32u);

        if (id == item->id) {
            NlRoadVert *v = &verts[item->vertex];
            f32 p[3];
            s32 q[3];
            s32 k;

            p[0] = (f32)((v->x << 5) + ((v->frac & 31744) >> 10)) * 0.03125f;
            p[1] = (f32)((v->y << 5) + ((v->frac & 992) >> 5)) * 0.03125f;
            p[2] = (f32)((v->z << 5) + (v->frac & 31)) * 0.03125f;
            for (k = 0; k < 3; k++) {
                p[k] = p[k] + off[k];
                q[k] = to_fixed(p[k]);
            }
            v->x = (s16)(q[0] >> 5);
            v->y = (s16)(q[1] >> 5);
            v->z = (s16)(q[2] >> 5);
            v->frac = (u16)(((q[0] << 10) & 31744) | ((q[1] << 5) & 992) | (q[2] & 31));
        }
    }
}

PPRet pp_thunk_movcoll_translate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 off[3];
    void *orig_verts = g_verts;
    u32 verts_n64 = nat_map_n64(g_verts);
    u32 items = nat_map_n64(movcoll_items);
    u32 n = 0, i, k;
    NlRoadVert *gather, *saved;

    for (k = 0; k < 3; k++)
        off[k] = nt_rdf(a[1].v.i + 4 * k);
    for (i = 0; i < movcoll_item_count.unk_0_0; i++) {      /* the vertex range the matching items name */
        const MovcollItem *item = (const MovcollItem *)nat_obj_at(NAT_SID_MovcollItem, items + i * 32u);

        if ((s32)a[0].v.i == item->id && item->vertex >= n)
            n = (u32)item->vertex + 1;
    }
    gather = (NlRoadVert *)calloc(n ? n : 1, sizeof *gather);
    saved = (NlRoadVert *)calloc(n ? n : 1, sizeof *saved);
    for (i = 0; i < n; i++) {
        gather[i].x = (s16)nt_rd16(verts_n64 + 8 * i);
        gather[i].y = (s16)nt_rd16(verts_n64 + 8 * i + 2);
        gather[i].z = (s16)nt_rd16(verts_n64 + 8 * i + 4);
        gather[i].frac = nt_rd16(verts_n64 + 8 * i + 6);
    }
    memcpy(saved, gather, n * sizeof *saved);
    g_verts = (CollVert *)gather;
    movcoll_translate((s32)a[0].v.i, off);
    g_verts = orig_verts;
    for (i = 0; i < n; i++) {
        if (gather[i].x != saved[i].x) nt_wr16(verts_n64 + 8 * i, (u16)gather[i].x);
        if (gather[i].y != saved[i].y) nt_wr16(verts_n64 + 8 * i + 2, (u16)gather[i].y);
        if (gather[i].z != saved[i].z) nt_wr16(verts_n64 + 8 * i + 4, (u16)gather[i].z);
        if (gather[i].frac != saved[i].frac) nt_wr16(verts_n64 + 8 * i + 6, gather[i].frac);
    }
    free(gather);
    free(saved);
    return r;
}
const PPPortInfo pp_info_movcoll_translate = { "movcoll_translate", 0x800C0294u, "ii", 'v', 32, pp_thunk_movcoll_translate, 'g' };
