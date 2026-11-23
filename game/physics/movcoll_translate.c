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
#include "movcoll_native.h"
#include "contact_native.h"

void movcoll_translate(s32 id, const f32 *off);

/* Rounds a coordinate (in units) to the nearest 1/32 and returns that count of 1/32 units. */
static s32 to_fixed(f32 coordinate)
{
    if (coordinate * 32.0f < 0.0f)
        return pp_f2i_s32(coordinate * 32.0f - 0.5f);
    return pp_f2i_s32(coordinate * 32.0f + 0.5f);
}

/* movcoll_translate @ 0x800C0294: the items are MovcollItem records (movcoll_item), the vertices CollVert records of the road's vertex table (coll_vert:
 * s16 x y z and the three 5-bit fractions packed in `frac`). */
void movcoll_translate(s32 id, const f32 *off)
{
    u32 i;

    for (i = 0; i < movcoll_item_count.unk_0_0; i++) {
        const MovcollItem *item = movcoll_item((s32)i);

        if (id == item->id) {
            CollVert *v = coll_vert(item->vertex);
            f32 p[3];
            s32 q[3];
            s32 k;

            p[0] = (f32)((v->pos[0] << 5) + ((v->frac & 31744) >> 10)) * 0.03125f;
            p[1] = (f32)((v->pos[1] << 5) + ((v->frac & 992) >> 5)) * 0.03125f;
            p[2] = (f32)((v->pos[2] << 5) + (v->frac & 31)) * 0.03125f;
            for (k = 0; k < 3; k++) {
                p[k] = p[k] + off[k];
                q[k] = to_fixed(p[k]);
            }
            v->pos[0] = (s16)(q[0] >> 5);
            v->pos[1] = (s16)(q[1] >> 5);
            v->pos[2] = (s16)(q[2] >> 5);
            v->frac = (u16)(((q[0] << 10) & 31744) | ((q[1] << 5) & 992) | (q[2] & 31));
        }
    }
}

PPRet pp_thunk_movcoll_translate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 off[3];
    u32 k;

    for (k = 0; k < 3; k++)
        off[k] = nt_rdf(a[1].v.i + 4 * k);
    movcoll_translate((s32)a[0].v.i, off);
    return r;
}
const PPPortInfo pp_info_movcoll_translate = { "movcoll_translate", 0x800C0294u, "ii", 'v', 32, pp_thunk_movcoll_translate, 'g' };
