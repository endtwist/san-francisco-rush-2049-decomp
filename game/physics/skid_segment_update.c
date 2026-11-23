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
 * effect_objs[]; the pool is handled as a NatPool), the camera position views[0].eye. skid_segment_start takes the colour as its four bytes (the
 * word of the game's colour tables, 0x8011AD8C or 0x80117438, which car_skids_update passes as a local rgba array: it calls it directly; skid_segment_update, the registry entry that
 * takes the table's address, reads the four bytes there and calls it). The original's private copy of skid_quad_init is the converted function (physics/skid_quad_init.c); the pool functions (nat_pool_alloc,
 * nat_pool_node_remove), prim_alloc, poly_record_set and poly_record_free are called directly: the four vertices are the twelve consecutive floats from quad,
 * the colour word a local, the handle the N64 address of the pool record the other skid code (audio/skid_marks_fade.c) still names it by.
 *
 * dc-direct: 0x800AF8C0=physics/skid_quad_init.c, 0x8008B474=math/vector_copy_scale.c
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/nat_thunk.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/ptr_placeholders.h"
#include "native/nat_host.h"
#include "render/poly_native.h"

void poly_record_free(s32 record);   /* render/poly_record_free.c */
void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/poly_record_set.c */
s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/prim_alloc.c */
void skid_quad_init(SkidMark *slot, s16 player, u32 wheel, const u8 *color);
void skid_segment_update(SkidMark *ns, s16 slot, u32 tire, u32 color);
void skid_segment_start(SkidMark *ns, s16 slot, u32 tire, const u8 rgba[4]);

_Static_assert(sizeof(SkidPool) == sizeof(NatPool) && offsetof(SkidPool, active) == offsetof(NatPool, active) && offsetof(SkidPool, free) == offsetof(NatPool, free) &&
               offsetof(SkidPool, doubly) == offsetof(NatPool, doubly), "SkidPool is not a NatPool");
_Static_assert(offsetof(SkidMark, left) == offsetof(SkidMark, quad) + 6 * sizeof(f32) && offsetof(SkidMark, right) == offsetof(SkidMark, left) + 3 * sizeof(f32),
               "the four vertices of a mark (quad, left, right) are not twelve consecutive floats");

/* skid_mark_alloc @ 0x800AFB30: an effect object of the skid pool with a display-list primitive; NULL when no primitive is free */
static EffectObj *skid_mark_alloc(const u8 rgba[4])
{
    s32 i;
    EffectObj *s;
    EffectObj *fars;
    f32 d;
    f32 dsq;
    f32 fardsq;
    u32 colour = ((u32)rgba[0] << 24) | ((u32)rgba[1] << 16) | ((u32)rgba[2] << 8) | rgba[3];
    s32 record;

    s = (EffectObj *)nat_pool_alloc((NatPool *)&skid_pool);
    if (s == NULL) {
        fardsq = -1.0f;
        fars = skid_pool.active;
        for (s = skid_pool.active; s->next; s = s->next) {
            for (dsq = 0.0f, i = 0; i < 3; i++) {
                d = s->pos[i] - views[0].eye[i];
                dsq = dsq + d * d;
            }
            if (dsq > fardsq) {
                fardsq = dsq;
                fars = s;
            }
        }
        s = fars;
        poly_record_free(poly_record_of((u32)s->handle));
        nat_pool_node_remove((NatPool *)&skid_pool, s);
        s = (EffectObj *)nat_pool_alloc((NatPool *)&skid_pool);
    }
    s->enabled = 0;
    s->bytes[0] = rgba[0];
    s->bytes[1] = rgba[1];
    s->bytes[2] = rgba[2];
    s->bytes[3] = 192;
    record = prim_alloc(4, (const Vec3 *)corner, effect_texture_ids[8], &colour, ((gstate & 256) ? 1 : 15) | 4608, 1);
    s->handle = record < 0 ? 0 : (s32)nat_map_n64(&POLY_RECORD(record));
    if (s->handle == 0) {
        nat_pool_node_remove((NatPool *)&skid_pool, s);
        return NULL;
    }
    return s;
}

/* skid_segment_update @ 0x800AFB38 with the colour as its four bytes (r, g, b and the word's fourth byte) */
void skid_segment_start(SkidMark *ns, s16 slot, u32 tire, const u8 rgba[4])
{
    EffectObj *s = skid_mark_alloc(rgba);

    if (s == NULL)
        return;
    ns->obj = s;
    ns->len_sq = 0.0f;
    skid_quad_init(ns, slot, tire, rgba);
    ns->start[0] = ns->pos[0];
    ns->start[1] = ns->pos[1];
    ns->start[2] = ns->pos[2];
    ns->quad[0] = ns->right[0];
    ns->quad[1] = ns->right[1];
    ns->quad[2] = ns->right[2];
    ns->quad[3] = ns->left[0];
    ns->quad[4] = ns->left[1];
    ns->quad[5] = ns->left[2];
    poly_record_set(poly_record_of((u32)s->handle), 4, (const Vec3 *)ns->quad, 0, NULL, 0, 0);
}

/* the registry entry of skid_segment_start (the thunk's address word): the colour is the address of the table colour (0x8011AD8C or 0x80117438), whose four bytes are read here */
void skid_segment_update(SkidMark *ns, s16 slot, u32 tire, u32 color)
{
    u8 rgba[4];

    rgba[0] = nt_rd8(color + 0);
    rgba[1] = nt_rd8(color + 1);
    rgba[2] = nt_rd8(color + 2);
    rgba[3] = nt_rd8(color + 3);
    skid_segment_start(ns, slot, tire, rgba);
}

PPRet pp_thunk_skid_segment_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    skid_segment_update((SkidMark *)nat_map_host(a[0].v.i), (s16)a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_skid_segment_update = { "skid_segment_update", 0x800AFB38u, "iiii", 'v', 32, pp_thunk_skid_segment_update, 'g' };
