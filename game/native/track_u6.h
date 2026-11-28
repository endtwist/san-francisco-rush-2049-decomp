/*
 * track_u6.h -- the road box chain of the loaded venue (scene_boxes: the ModelNode records of the box resource, chained by `sibling`) as the
 * venue spawn code walks it, and the crossing-index slots of a checkpoint.
 */
#ifndef NATIVE_TRACK_U6_H
#define NATIVE_TRACK_U6_H
#include <stdlib.h>
#include "native/array_idx.h"
#include "native/types.h"

/* one road box of the chain at scene_boxes (a ModelNode record: name, origin `pos`, next box `sibling`, minimum, maximum) */
typedef struct SceneBoxV SceneBoxV;
struct SceneBoxV {
    const char *name;          /* the box record's own name bytes: the argument of the scene lookup by name */
    f32 origin[3];
    SceneBoxV *next;           /* NULL: end of the chain */
    f32 minimum[3];
    f32 maximum[3];
};

/* the chain starting at scene_boxes, as a linked list of at most `limit` boxes (a longer chain is cut: a cycle in the data) */
static inline SceneBoxV *nt_scene_boxes_gather(u32 limit)
{
    const ModelNode *boxes = scene_boxes;
    SceneBoxV *head = NULL, *tail = NULL;
    s32 idx = 0;
    u32 n;

    if (boxes == NULL)
        return NULL;
    for (n = 0; n < limit && idx >= 0; n++) {
        const ModelNode *m = &boxes[idx];
        SceneBoxV *b = (SceneBoxV *)calloc(1, sizeof *b);
        s32 k;

        b->name = (const char *)m->name;
        for (k = 0; k < 3; k++) {
            b->origin[k] = m->pos[k];
            b->minimum[k] = m->minimum[k];
            b->maximum[k] = m->maximum[k];
        }
        if (tail)
            tail->next = b;
        else
            head = b;
        tail = b;
        idx = m->sibling;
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

/* The 20 crossing-index slots of checkpoint i (s16 at N64 +0x22 .. +0x4A of the Checkpoint record) as the model holds them: slot 0 is `node`,
 * 1 `first_point`, 2..4 `raw_26`, 5 `second_point`, 6..9 `raw_2E`, 10 `index`, 11..19 the cells of checkpoint_cells_tail. A slot
 * outside 0..19 or a checkpoint outside the 10 is a fault (the original wrote into the next record). */
static inline s16 *cp_slot(s32 i, s32 j)
{
    Checkpoint *c = &checkpoints[array_idx(i, 10)];

    switch (array_idx(j, 20)) {
    case 0: return &c->node;
    case 1: return &c->first_point;
    case 2: case 3: case 4: return &c->first_point_alt[j - 2];
    case 5: return &c->second_point;
    case 6: case 7: case 8: case 9: return &c->second_point_rest[j - 6];
    case 10: return &c->index;
    default: return &checkpoint_cells_tail[i].cell[j - 11];
    }
}

#endif
