/*
 * dc_links.h -- the diffcheck harness side of a native function that walks linked records (list_insert_before, pool_node_remove).
 *
 * The native functions take typed pointers: a list header or pool with real pointer members, and records whose first two members are
 * the link pointers (the N64 words at +0 and +4). The state those addresses name is not typed that way: the lists and pools of the game
 * live in heap blocks and in global arrays of many record types, and in the model their link words are plain u32 members. The thunk
 * therefore builds, for the call, a graph of link shadows: every record reachable through the link words from the roots the call names
 * is read into a LkNode whose two pointers point to other shadows, the native function runs on the shadows, and lk_store writes back
 * the link words that changed (nb_put_u32: a native member, a cell of the caller's frame). Nothing here is game logic and none of it
 * exists once the lists and pools are typed members of the native state.
 *
 * An object of an *indirect* list has no link words of its own: its first word points to a separate link record (LkObj.link), and the
 * link words of that record refer to objects.
 */
#ifndef DC_LINKS_H
#define DC_LINKS_H
#include <stdlib.h>
#include "native/nat_nb.h"
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

typedef struct LkNode { void *l[2]; } LkNode;           /* the link words at +0 / +4 as pointers to other nodes (objects) */
typedef struct LkObj { LkNode *link; } LkObj;           /* an object of an indirect list: its first word points to the link record */

typedef struct LkSlot {
    u32 n64;                    /* the record's N64 address */
    int is_obj;                 /* 1: an object of an indirect list (LkObj), 0: a link record (LkNode) */
    int valid;                  /* 0: the address is no RDRAM address; the shadow is zero and nothing is written back */
    void *orig[2];              /* the link pointers as loaded, to see which changed */
    union { LkNode node; LkObj obj; } u;
} LkSlot;

#define LK_MAX 16384
static LkSlot *lk_slots[LK_MAX];
static int lk_n;

static inline void *lk_ptr(const LkSlot *s) { return s->is_obj ? (void *)&s->u.obj : (void *)&s->u.node; }

/* the shadow of the record at N64 address a (NULL for 0); `ind`: the records the link words of the graph refer to are indirect objects */
static inline void *lk_load(u32 a, int ind, int is_obj)
{
    int i;
    LkSlot *s;
    if (a == 0) return NULL;
    for (i = 0; i < lk_n; i++)
        if (lk_slots[i]->n64 == a && lk_slots[i]->is_obj == is_obj) return lk_ptr(lk_slots[i]);
    if (lk_n == LK_MAX) pp_fault("dc_links: too many records", a);
    s = (LkSlot *)calloc(1, sizeof *s);
    s->n64 = a; s->is_obj = is_obj;
    lk_slots[lk_n++] = s;
    s->valid = (a & 3u) == 0 && (a & 0x1FFFFFFFu) < GC_RDRAM_SIZE;
    if (s->valid) {
        u32 w0 = nb_get_u32(a), w1 = is_obj ? 0 : nb_get_u32(a + 4);
        if (is_obj) {
            s->u.obj.link = (LkNode *)lk_load(w0, ind, 0);
        } else {
            s->u.node.l[0] = lk_load(w0, ind, ind);
            s->u.node.l[1] = lk_load(w1, ind, ind);
            s->orig[0] = s->u.node.l[0]; s->orig[1] = s->u.node.l[1];
        }
    }
    return lk_ptr(s);
}

/* the N64 address of the record a shadow stands for (0 for NULL) */
static inline u32 lk_n64(const void *p)
{
    int i;
    if (p == NULL) return 0;
    for (i = 0; i < lk_n; i++)
        if (lk_ptr(lk_slots[i]) == p) return lk_slots[i]->n64;
    pp_fault("dc_links: pointer to no record", 0);
    return 0;
}

/* write back the link words that changed */
static inline void lk_store(void)
{
    int i, k;
    for (i = 0; i < lk_n; i++) {
        LkSlot *s = lk_slots[i];
        if (s->is_obj || !s->valid) continue;
        for (k = 0; k < 2; k++)
            if (s->u.node.l[k] != s->orig[k]) nb_put_u32(s->n64 + 4u * (u32)k, lk_n64(s->u.node.l[k]));
    }
}

static inline void lk_free(void)
{
    int i;
    for (i = 0; i < lk_n; i++) free(lk_slots[i]);
    lk_n = 0;
}

#endif
