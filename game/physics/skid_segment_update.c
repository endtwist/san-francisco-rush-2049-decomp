/*
 * skid_segment_update — begins a new skid-mark segment for a wheel.
 *
 * Allocates an effect object from the pool at 0x80155220 (when the pool is
 * full it frees the object farthest from the camera and takes its place),
 * gives it a 4-vertex display-list primitive in the mark colour (alpha 192),
 * runs skid_quad_init on the slot, then seeds the segment: start = current
 * position, quad corners = right edge then left edge, and sets the record
 * from the quad. Returns without effect if no primitive can be allocated. The
 * static helpers skid_quad_init and skid_mark_alloc are local copies of that
 * code.
 *
 * ROM: 0x800AFB38 (540 bytes)
 *
 * Native: the mark is a SkidMark (skid_marks[]), its effect object an EffectObj of the pool skid_pool (typed active list, nodes
 * effect_objs[]), the camera position views[0].pos_24. The colour is the address of a three-byte colour of the game's data tables
 * (0x8011AD8C or 0x80117438: bytes outside the model's members, read with nt_rd8) that the display-list routines also take by address.
 * The original's private copy of skid_quad_init is the converted function (physics/skid_quad_init.c), called directly; the pool and
 * display-list routines obj_pool_alloc, pool_node_remove, poly_record_set and prim_alloc stay registry calls on addresses (the pool nodes
 * keep their +4 link word outside the model, the record is textured: the thunks give those calls the typed shadows and texture records); poly_record_free is called
 * directly on the record the handle names.
 *
 * dc-direct: 0x800AF8C0=physics/skid_quad_init.c, 0x8008B474=math/vector_copy_scale.c
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef skid_segment_update   /* rom_calls.h: the registry call of this function */
#include "native/nat_idx.h"
#include "native/nat_thunk.h"
#include "native/types.h"
#include "native/nat.h"
#include "render/poly_native.h"
#undef poly_record_free     /* the converted function, called directly */

void poly_record_free(s32 record);
void skid_quad_init(SkidMark *slot, s16 player, u32 wheel, const u8 *color);
void skid_segment_update(SkidMark *ns, s16 slot, u32 tire, u32 color);

/* skid_mark_alloc @ 0x800AFB30: an effect object of the skid pool with a display-list primitive; NULL when no primitive is free */
static EffectObj *skid_mark_alloc(u32 color)
{
    s32 i;
    EffectObj *s;
    EffectObj *fars;
    f32 d;
    f32 dsq;
    f32 fardsq;
    u32 node = obj_pool_alloc(0x80155220u);

    s = node ? (EffectObj *)nat_map_host(node) : NULL;
    if (s == NULL) {
        fardsq = -1.0f;
        fars = skid_pool.active;
        for (s = skid_pool.active; s->next; s = s->next) {
            for (dsq = 0.0f, i = 0; i < 3; i++) {
                d = s->pos[i] - views[0].pos_24[i];
                dsq = dsq + d * d;
            }
            if (dsq > fardsq) {
                fardsq = dsq;
                fars = s;
            }
        }
        s = fars;
        poly_record_free(poly_record_of((u32)s->handle));
        pool_node_remove(nat_map_n64(&skid_pool), nat_map_n64(s));
        node = obj_pool_alloc(0x80155220u);
        s = node ? (EffectObj *)nat_map_host(node) : NULL;
    }
    s->enabled = 0;
    s->bytes[0] = nt_rd8(color + 0);
    s->bytes[1] = nt_rd8(color + 1);
    s->bytes[2] = nt_rd8(color + 2);
    s->bytes[3] = 192;
    s->handle = (s32)prim_alloc(4, 0x8011AD90u, arr_80161368[8], color, ((gstate & 256) ? 1 : 15) | 4608, 1);
    if (s->handle == 0) {
        pool_node_remove(nat_map_n64(&skid_pool), nat_map_n64(s));
        return NULL;
    }
    return s;
}

/* skid_segment_update @ 0x800AFB38 */
void skid_segment_update(SkidMark *ns, s16 slot, u32 tire, u32 color)
{
    EffectObj *s = skid_mark_alloc(color);
    u8 rgb[3];

    if (s == NULL)
        return;
    ns->obj = s;
    ns->len_sq = 0.0f;
    rgb[0] = nt_rd8(color + 0);
    rgb[1] = nt_rd8(color + 1);
    rgb[2] = nt_rd8(color + 2);
    skid_quad_init(ns, slot, tire, rgb);
    ns->start[0] = ns->pos[0];
    ns->start[1] = ns->pos[1];
    ns->start[2] = ns->pos[2];
    ns->quad[0] = ns->right[0];
    ns->quad[1] = ns->right[1];
    ns->quad[2] = ns->right[2];
    ns->quad[3] = ns->left[0];
    ns->quad[4] = ns->left[1];
    ns->quad[5] = ns->left[2];
    poly_record_set((u32)s->handle, 4, nat_map_n64(ns->quad), 0, 0, 0, 0);
}

PPRet pp_thunk_skid_segment_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    skid_segment_update((SkidMark *)nat_map_host(a[0].v.i), (s16)a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_skid_segment_update = { "skid_segment_update", 0x800AFB38u, "iiii", 'v', 32, pp_thunk_skid_segment_update, 'g' };
