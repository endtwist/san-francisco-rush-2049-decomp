/*
 * nat_track_u6.h -- typed views of loaded track data that round 2 task U6 reads, and the thunk gathers for them.
 *
 * Like nat_track_b6.h: the model has no members for the loader-owned arrays below (scene_boxes is a u32 word that holds the N64
 * address of a loaded resource), so a converted function takes them as typed pointers and the registry thunk gathers them from
 * the state (explicit big-endian decode). Game code never uses the gather helpers; the native loaders hand the arrays out typed
 * at the switch.
 */
#ifndef NAT_TRACK_U6_H
#define NAT_TRACK_U6_H
#include <stdlib.h>
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_b6.h"

/* one road box of the chain at scene_boxes (104 bytes in the resource): origin +52, next index +68, minimum +80, maximum +92 */
typedef struct SceneBoxV SceneBoxV;
struct SceneBoxV {
    const char *name;          /* the box record's own bytes: the argument of the scene lookup by name */
    f32 origin[3];
    SceneBoxV *next;           /* NULL: end of the chain */
    f32 minimum[3];
    f32 maximum[3];
};

/* the chain starting at scene_boxes, as a linked list of at most `limit` boxes (a longer chain is cut: a cycle in the data) */
static inline SceneBoxV *nt_scene_boxes_gather(u32 limit)
{
    u32 base = scene_boxes;
    SceneBoxV *head = NULL, *tail = NULL;
    s32 idx = 0;
    u32 n;

    if (base == 0)
        return NULL;
    for (n = 0; n < limit && idx >= 0; n++) {
        u32 a = base + 104u * (u32)idx;
        SceneBoxV *b = (SceneBoxV *)calloc(1, sizeof *b);
        s32 k;

        b->name = (const char *)nat_map_host(a);
        for (k = 0; k < 3; k++) {
            b->origin[k] = nt_get_f32(a + 52 + 4u * (u32)k);
            b->minimum[k] = nt_get_f32(a + 80 + 4u * (u32)k);
            b->maximum[k] = nt_get_f32(a + 92 + 4u * (u32)k);
        }
        if (tail)
            tail->next = b;
        else
            head = b;
        tail = b;
        idx = nt_get_s16(a + 68);
    }
    return head;
}

static inline void nt_scene_boxes_free(SceneBoxV *b)
{
    while (b) {
        SceneBoxV *n = b->next;
        free(b);
        b = n;
    }
}

/* a road descriptor's point range as the vertices of the track's vertex array it covers: `count` vertices from vertex index `first`
 * (negative or past the array when the descriptor's points lie outside it) */
typedef struct VertexRangeV {
    u8 kind;                   /* descriptor type at +0 */
    s32 first;
    s32 count;
} VertexRangeV;

static inline s64 nt_ceil_div(s64 a, s64 b)    /* b > 0 */
{
    s64 q = a / b;
    return (a % b != 0 && a > 0) ? q + 1 : q;
}

/* the ranges of the `n` 16-byte descriptors at `branches` (kind +0, count +10, points +12) over the vertex array at `vbase` (6-byte
 * vertices): vertex i is in a range exactly when points <= vbase + 6 i < points + 6 count */
static inline VertexRangeV *nt_vertex_ranges_gather(u32 branches, s32 n, u32 vbase)
{
    VertexRangeV *r = (VertexRangeV *)calloc((size_t)(n > 0 ? n : 1), sizeof *r);
    s32 j;

    for (j = 0; j < n; j++) {
        u32 a = branches + 16u * (u32)j;
        u32 points = nt_word(a + 12);
        s64 count = nt_get_u16(a + 10);

        r[j].kind = nt_get_u8(a);
        r[j].first = (s32)nt_ceil_div((s64)points - (s64)vbase, 6);
        r[j].count = (s32)(nt_ceil_div((s64)points + 6 * count - (s64)vbase, 6) - r[j].first);
    }
    return r;
}

/* The 20 crossing-index slots of checkpoint i (s16 at N64 +0x22 .. +0x4A of the Checkpoint record) as the model holds them: slot 0 is `node`,
 * 1 `first_point_24_`, 2..4 `raw_26`, 5 `second_point`, 6..9 `raw_2E`, 10 `index`, 11..19 the cells of checkpoint_cells_tail. A slot
 * outside 0..19 or a checkpoint outside the 10 is a fault (the original wrote into the next record). */
static inline s16 *cp_slot(s32 i, s32 j)
{
    Checkpoint *c = &checkpoints[nat_idx(i, 10)];

    switch (nat_idx(j, 20)) {
    case 0: return &c->node;
    case 1: return &c->first_point_24_;
    case 2: case 3: case 4: return &c->first_point_alt[j - 2];
    case 5: return &c->second_point;
    case 6: case 7: case 8: case 9: return &c->second_point_rest[j - 6];
    case 10: return &c->index;
    default: return &checkpoint_cells_tail[i].cell[j - 11];
    }
}

#endif
