/*
 * skid_segment_start -- begins a new skid-mark segment for a wheel.
 *
 * Allocates an effect object from the skid pool (when the pool is full it frees the object farthest from the camera and takes its place), gives it a
 * 4-vertex display-list primitive in the mark colour (alpha 192), runs skid_quad_init on the slot, then seeds the segment: start = current position,
 * quad corners = right edge then left edge, and sets the record from the quad. Returns without effect if no primitive can be allocated.
 *
 * The mark is a SkidMark (skid_marks[]), its effect object an EffectObj of the pool skid_pool (typed active list, nodes effect_objs[]; the pool is
 * handled as a NatPool), the camera position views[0].eye. The colour is the four bytes r, g, b, a that car_skids_update passes as a local rgba
 * array; the four vertices are the twelve consecutive floats from quad.
 *
 * ROM: 0x800AFB38
 */
#include "native/ptr_placeholders.h"
#include "native/nat_host.h"
#include "render/poly_native.h"

void poly_record_free(s32 record);   /* render/poly_record_free.c */
void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/poly_record_set.c */
s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/prim_alloc.c */
void skid_quad_init(SkidMark *slot, s16 player, u32 wheel, const u8 *color);
void skid_segment_start(SkidMark *ns, s16 slot, u32 tire, const u8 rgba[4]);

_Static_assert(sizeof(SkidPool) == sizeof(NatPool) && offsetof(SkidPool, active) == offsetof(NatPool, active) && offsetof(SkidPool, free) == offsetof(NatPool, free) &&
               offsetof(SkidPool, doubly) == offsetof(NatPool, doubly), "SkidPool is not a NatPool");
_Static_assert(offsetof(SkidMark, left) == offsetof(SkidMark, quad) + 6 * sizeof(f32) && offsetof(SkidMark, right) == offsetof(SkidMark, left) + 3 * sizeof(f32),
               "the four vertices of a mark (quad, left, right) are not twelve consecutive floats");

/* skid_mark_alloc: an effect object of the skid pool with a display-list primitive; NULL when no primitive is free */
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
