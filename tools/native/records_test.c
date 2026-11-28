/*
 * records_test.c -- the typed record codec and the page source of the game (game/native/records.c, page.c) with no serializer linked:
 * n64_ser_hooks stays NULL, as in the game.
 *
 *   - records over a heap payload (SndPriorityNode: child / next pointers) write their pointer words as the original's addresses of their targets
 *     (another record of the array, a root, NULL) and read them back as the same host pointers;
 *   - a word that names no place comes back as a token and writes the same word again;
 *   - a typed word that names a heap place with no record of the target type reads the record the arena's bytes hold there;
 *   - gfx_page_read over the payload gives the bytes records_encode gives, and over a root the root's bytes;
 */
#include "native/types.h"
#include "native/layout.h"
#include "native/heap.h"
#include "native/gbi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void pp_fault(const char *what, u32 addr) { fprintf(stderr, "FAULT %s 0x%08X\n", what, addr); abort(); }
/* the frame's output blocks and the loaders' resources: none in this test */
void gfx_frame_bytes(uint32_t phys, uint8_t *dst, uint32_t n) { (void)phys; (void)dst; (void)n; }
void gfx_resource_bytes(u32 phys, u8 *dst, u32 n) { (void)phys; (void)dst; (void)n; }

#define HEAP_ORIGIN 0x80300000u
#define HEAP_END 0x80340000u
#define NODE_STRIDE 12u

static int bad;
static void check(int ok, const char *what) { printf("  %-70s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) bad = 1; }
static u32 rd32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

static Heap *heap_make(u32 origin, u32 end)
{
    Heap *h = heap_create(origin, end);
    u32 first = heap_pos_of(h, heap_payload_align(heap_place(h, 0), 67, 31));
    Block *b = heap_block_create(h, first, NULL, NULL, heap_end_pos(h) - first - 32, 0, NULL, 0);

    h->magic = HEAP_MAGIC;
    h->next = NULL;
    h->first = h->last = b;
    heap_sync(h);
    return h;
}

int main(void)
{
    Heap *h = heap_make(HEAP_ORIGIN, HEAP_END);
    SndPriorityNode *nodes, back[3];
    u8 img[3 * NODE_STRIDE], page[3 * NODE_STRIDE];
    u32 origin, root_word;

    heap.default_heap = h;
    check(n64_ser_hooks == NULL, "no serializer linked: the hooks are NULL");
    nodes = heap_alloc_records(h, SID_SndPriorityNode, 3, NODE_STRIDE);
    origin = heap_payload_origin(nodes);
    check(n64_root_origin(&snd_priority_tree, &root_word), "a root has an origin");
    nodes[0].child = &nodes[1];
    nodes[0].next = &nodes[2];
    nodes[1].child = NULL;
    nodes[1].next = (SndPriorityNode *)token_of(0x7FFF0BADu);
    nodes[2].child = &nodes[0];
    nodes[2].next = NULL;
    records_encode(SID_SndPriorityNode, nodes, 3, NODE_STRIDE, origin, img);
    check(rd32(img + 0) == origin + NODE_STRIDE && rd32(img + 4) == origin + 2 * NODE_STRIDE, "pointer words are the original's addresses of the records");
    check(rd32(img + NODE_STRIDE) == 0 && rd32(img + NODE_STRIDE + 4) == 0x7FFF0BADu, "NULL is 0, a token writes its word");
    check(rd32(img + 2 * NODE_STRIDE) == origin, "a pointer back to the first record");
    memset(back, 0, sizeof back);
    records_decode(SID_SndPriorityNode, img, back, 3, NODE_STRIDE, origin);
    check(back[0].child == &nodes[1] && back[0].next == &nodes[2] && back[2].child == &nodes[0], "the words read back as the same host records");
    check(back[1].child == NULL && is_token(back[1].next) && token_word(back[1].next) == 0x7FFF0BADu, "a word that names no place is a token");
    gfx_page_read(origin & 0x1FFFFFFFu, page, sizeof page);
    check(memcmp(page, img, sizeof img) == 0, "gfx_page_read over the payload: the records' bytes");
    {
        u8 rootb[4];
        void *p = n64_place_of(NULL, root_word, -1);
        check(p == (void *)&snd_priority_tree, "an untyped word of a root is the root");
        snd_priority_tree.nodes = &nodes[1];
        gfx_page_read(root_word & 0x1FFFFFFFu, rootb, 4);
        check(rd32(rootb) == origin + NODE_STRIDE, "gfx_page_read over a root: its pointer word");
    }
    {   /* a typed word into the payload of another block with no record there: the record the arena bytes hold */
        u8 *bytes = heap_alloc_bytes(h, 64);
        u32 at = heap_payload_origin(bytes);
        SndPriorityNode *q;
        bytes[4] = (u8)(origin >> 24); bytes[5] = (u8)(origin >> 16); bytes[6] = (u8)(origin >> 8); bytes[7] = (u8)origin;
        q = n64_place_of(&layout_members[layout_structs[SID_SndPriorityNode].first], at, SID_SndPriorityNode);
        check(q != NULL && !is_token(q) && q->next == &nodes[0], "a heap place with no record: the record read from the arena bytes");
    }
    printf("%s\n", bad ? "FAIL" : "ok");
    return bad;
}
