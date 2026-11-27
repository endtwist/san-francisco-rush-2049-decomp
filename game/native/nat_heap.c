/*
 * nat_heap.c -- the native heap (nat_heap.h): heap arenas, block headers by position, records over payloads, and the mirror of game/memory/heap_*.c.
 */
#include "native/nat_heap.h"
#include <stdlib.h>
#include <string.h>

#define HEAP_POISON_WORD 0x7FFF0BADu
#define OVERLAY_REGION_ORIGIN 0x8038A400u   /* the overlay region block's payload in the original */

/* the Heap header's bytes: magic, next heap, first block, last block, end, handle limit (u16), handle table {count, slot array, next table} */
enum { HH_MAGIC = 0, HH_NEXT = 4, HH_FIRST = 8, HH_LAST = 12, HH_END = 16, HH_MAX_HANDLES = 20, HH_TBL_COUNT = 24, HH_TBL_SLOTS = 28, HH_TBL_NEXT = 32 };
/* a Block header's bytes: magic, next, prev, payload size, owner (the handle slot), used, tag, lock */
enum { BH_MAGIC = 0, BH_NEXT = 4, BH_PREV = 8, BH_SIZE = 12, BH_OWNER = 16, BH_USED = 20, BH_TAG = 21, BH_LOCK = 22 };

/* ---------------------------------------------------------------------------------------------- arenas */
#define HEAPS_MAX 8
static Heap *heaps[HEAPS_MAX];
static unsigned nheaps;


static void records_end(Heap *h, u32 pos, u32 len);

Heap *nat_heap_nth(unsigned i) { return i < nheaps ? heaps[i] : NULL; }

Heap *nat_heap_create(u32 origin, u32 end_origin)
{
    Heap *h;

    if (end_origin <= origin) pp_fault("nat_heap_create: empty heap", origin);
    for (unsigned i = 0; i < nheaps; i++) {
        h = heaps[i];
        if (h->origin != origin) continue;
        /* the same heap made again (heap_system_init called once more): its records end, its bytes stay what the memory holds */
        records_end(h, 0, nat_heap_end_pos(h));
        if (end_origin != h->end) {
            u32 old = nat_heap_end_pos(h);
            nat_arena_remove(h->arena);
            h->arena = realloc(h->arena, end_origin - origin);
            if (h->arena == NULL) pp_fault("nat_heap_create: out of host memory for the arena", end_origin - origin);
            if (end_origin - origin > old) memset(h->arena + old, 0, end_origin - origin - old);
            h->end = end_origin;
            nat_arena_add(origin, end_origin - origin, h->arena, h);
        }
        h->first = h->last = NULL;
        return h;
    }
    if (nheaps == HEAPS_MAX) pp_fault("nat_heap_create: too many heaps", origin);
    h = calloc(1, sizeof *h);
    if (h == NULL) pp_fault("nat_heap_create: out of host memory", origin);
    h->origin = origin;
    h->end = end_origin;
    h->arena = calloc(1, end_origin - origin);
    if (h->arena == NULL) pp_fault("nat_heap_create: out of host memory for the arena", end_origin - origin);
    heaps[nheaps++] = h;
    nat_arena_add(origin, end_origin - origin, h->arena, h);        /* the address map and the export know the arena's bytes */
    nat_record_add(NAT_SID_Heap, origin, h, 1, nat_structs[NAT_SID_Heap].n64_size);   /* and the header record over its first bytes */
    return h;
}

u32 nat_heap_end_pos(const Heap *h) { return h->end - h->origin; }
u8 *nat_heap_place(Heap *h, u32 pos)
{
    if (pos > nat_heap_end_pos(h)) pp_fault("nat_heap_place: past the arena", pos);
    return h->arena + pos;
}
u32 nat_heap_block_pos(const Block *b) { return b->pos; }
Heap *nat_heap_of_block(const Block *b) { return b->heap; }
void *nat_heap_stale_place(const void *p) { return (void *)p; }

static void put32(u8 *d, u32 v) { d[0] = (u8)(v >> 24); d[1] = (u8)(v >> 16); d[2] = (u8)(v >> 8); d[3] = (u8)v; }
static void put16(u8 *d, u16 v) { d[0] = (u8)(v >> 8); d[1] = (u8)v; }

static int in_arena(const Heap *h, const void *p) { return (const u8 *)p >= h->arena && (const u8 *)p < h->arena + nat_heap_end_pos(h); }

/* ---------------------------------------------------------------------------------------------- records over payloads */
static NatHeapRecord *records;
static unsigned nrecords, records_cap;

const NatHeapRecord *nat_heap_record_nth(unsigned i) { return i < nrecords ? &records[i] : NULL; }

static u32 native_size_of(s32 sid) { return nat_structs[sid].native_size; }

/* an entry of the record list: `host` the importer's record (not registered or freed here), or NULL: a new zeroed record made and registered here */
static void *record_entry(Heap *h, u32 pos, s32 sid, u32 count, u32 stride, u32 bytes, void *imported)
{
    void *host = imported != NULL ? imported : calloc(count ? count : 1, native_size_of(sid));

    if (host == NULL) pp_fault("nat_heap: out of host memory for a record", pos);
    if (nrecords == records_cap) {
        records_cap = records_cap ? records_cap * 2 : 64;
        records = realloc(records, records_cap * sizeof *records);
        if (records == NULL) pp_fault("nat_heap: out of host memory for the record list", records_cap);
    }
    records[nrecords].heap = h;
    records[nrecords].pos = pos;
    records[nrecords].bytes = bytes;
    records[nrecords].sid = sid;
    records[nrecords].count = count;
    records[nrecords].stride = stride;
    records[nrecords].host = host;
    records[nrecords].owned = imported == NULL;
    nrecords++;
    if (imported == NULL) nat_record_add(sid, h->origin + pos, host, count, stride);
    return host;
}

static void *record_add(Heap *h, u32 pos, s32 sid, u32 count, u32 stride, u32 bytes) { return record_entry(h, pos, sid, count, stride, bytes, NULL); }

void nat_heap_adopt(Heap *h)
{
    for (unsigned i = 0; i < nheaps; i++) {
        if (heaps[i] == h) return;
        if (heaps[i]->origin == h->origin) {   /* an import replaces the heap of that origin */
            records_end(heaps[i], 0, nat_heap_end_pos(heaps[i]));
            heaps[i] = h;
            return;
        }
    }
    if (nheaps == HEAPS_MAX) pp_fault("nat_heap_adopt: too many heaps", h->origin);
    heaps[nheaps++] = h;
}

void nat_heap_adopt_record(Heap *h, u32 pos, s32 sid, u32 count, u32 stride, void *host)
{
    record_entry(h, pos, sid, count, stride, count * stride, host);   /* the importer's record: registered and freed by the serializer */
}

/* the record list entry whose host records hold p, and the original's offset of the member p names in it */
static NatHeapRecord *record_holding(const void *p, u32 *n64_off)
{
    for (unsigned i = 0; i < nrecords; i++) {
        NatHeapRecord *r = &records[i];
        u32 size = native_size_of(r->sid);
        const u8 *lo = r->host;
        if ((const u8 *)p < lo || (const u8 *)p >= lo + (size_t)(r->count ? r->count : 1) * size) continue;
        {
            size_t d = (size_t)((const u8 *)p - lo);
            u32 k = (u32)(d / size), rem = (u32)(d % size);
            const NatStruct *st = &nat_structs[r->sid];
            const NatMember *m = &nat_members[st->first];
            u32 off = ~0u;
            if (rem == 0) off = 0;
            for (u32 j = 0; j < st->nmem && off == ~0u; j++, m++) {
                u32 esz = (m->kind == NAT_PTR || m->kind == NAT_FN) ? (u32)sizeof(void *) : (m->kind == NAT_BYTES ? 1u : m->width);
                u32 span = m->kind == NAT_BYTES ? m->count : esz * m->count;
                if (rem >= m->native_off && rem < m->native_off + span) {
                    u32 e = rem - m->native_off;
                    if (m->kind == NAT_BYTES) off = m->n64_off + e;
                    else if (e % esz == 0) off = m->n64_off + (e / esz) * m->es;
                }
            }
            if (off == ~0u) pp_fault("nat_heap: pointer into the padding of a record over a payload", r->pos);
            *n64_off = k * r->stride + off;
            return r;
        }
    }
    return NULL;
}

/* write the records that overlap [pos, pos + len) of heap h back into the arena (a move or a byte read sees what they hold) */
static void records_flush(Heap *h, u32 pos, u32 len)
{
    for (unsigned i = 0; i < nrecords; i++) {
        NatHeapRecord *r = &records[i];
        if (r->heap != h || r->pos >= pos + len || r->pos + r->bytes <= pos) continue;
        nat_records_write(r->sid, r->host, r->count, r->stride, h->origin + r->pos, h->arena + r->pos);
    }
}

/* the records that start in [pos, pos + len) of heap h end */
static void records_end(Heap *h, u32 pos, u32 len)
{
    for (unsigned i = 0; i < nrecords;) {
        NatHeapRecord *r = &records[i];
        if (r->heap == h && r->pos >= pos && r->pos < pos + len) {
            if (r->owned) {
                nat_record_remove(r->host);
                free(r->host);
            }
            records[i] = records[--nrecords];
        } else {
            i++;
        }
    }
}

static u32 arena_word(const Heap *h, u32 pos) { const u8 *s = h->arena + pos; return (u32)s[0] << 24 | (u32)s[1] << 16 | (u32)s[2] << 8 | s[3]; }

/* A heap the import of an image made (heap.default_heap's chain: Heap.origin / arena, Block.pos / heap set by the importer) joins the arena list, and
 * its handle tables the record list: their places are what the header bytes in the arena name (slot array +28, next table +32; a table's slots +4,
 * next +8). */
static void adopt_imported(void)
{
    for (Heap *h = heap.default_heap; h != NULL; h = h->next) {
        unsigned i;
        for (i = 0; i < nheaps && heaps[i] != h; i++) {}
        if (i < nheaps) continue;
        nat_heap_adopt(h);
        if (h->tbl_slots != NULL && arena_word(h, HH_TBL_SLOTS) > h->origin)
            nat_heap_adopt_record(h, arena_word(h, HH_TBL_SLOTS) - h->origin, NAT_SID_HandleSlotArray, 1, nat_structs[NAT_SID_HandleSlotArray].n64_size, h->tbl_slots);
        {
            u32 at = arena_word(h, HH_TBL_NEXT);
            for (HeapHandleTable *t = h->tbl_next; t != NULL && at > h->origin && at - h->origin + 12 <= nat_heap_end_pos(h); t = t->next) {
                u32 tpos = at - h->origin, slots = arena_word(h, tpos + 4);
                nat_heap_adopt_record(h, tpos, NAT_SID_HeapHandleTable, 1, nat_structs[NAT_SID_HeapHandleTable].n64_size, t);
                if (t->slots != NULL && slots > h->origin)
                    nat_heap_adopt_record(h, slots - h->origin, NAT_SID_HandleSlotArray, 1, nat_structs[NAT_SID_HandleSlotArray].n64_size, t->slots);
                at = arena_word(h, tpos + 8);
            }
        }
    }
}

/* the heap and position of a place: an arena byte, or a member of a record over a payload (a handle slot among them) */
static Heap *place_of(const void *p, u32 *pos)
{
    u32 off;
    NatHeapRecord *r;

    adopt_imported();

    for (unsigned i = 0; i < nheaps; i++) {
        if (in_arena(heaps[i], p)) {
            *pos = (u32)((const u8 *)p - heaps[i]->arena);
            return heaps[i];
        }
    }
    r = record_holding(p, &off);
    if (r != NULL) {
        *pos = r->pos + off;
        return r->heap;
    }
    return NULL;
}

u32 nat_heap_pos_of(const Heap *h, const void *p)
{
    u32 pos;
    Heap *at = place_of(p, &pos);
    if (at != h) pp_fault("nat_heap_pos_of: not a place of this heap", 0);
    return pos;
}

u32 heap_payload_origin(const void *p)
{
    u32 pos;
    Heap *h = place_of(p, &pos);
    if (h == NULL) pp_fault("heap_payload_origin: not a heap payload", 0);
    return h->origin + pos;
}

/* the original's word for a pointer member of a header: 0 for none */
static u32 origin_word(const void *p) { return p != NULL ? heap_payload_origin(p) : 0; }

/* ---------------------------------------------------------------------------------------------- headers */
static u32 block_word(const Block *b) { return b != NULL ? b->heap->origin + b->pos : 0; }

void nat_heap_block_sync(Block *b)
{
    u8 *d = nat_heap_place(b->heap, b->pos);
    put32(d + BH_MAGIC, b->magic);
    put32(d + BH_NEXT, block_word(b->next));
    put32(d + BH_PREV, block_word(b->prev));
    put32(d + BH_SIZE, b->size);
    put32(d + BH_OWNER, origin_word(b->owner));
    d[BH_USED] = (u8)b->used;
    d[BH_TAG] = (u8)b->tag;
    d[BH_LOCK] = b->lock;
}

void nat_heap_sync(Heap *h)
{
    u8 *d = h->arena;
    put32(d + HH_MAGIC, h->magic);
    put32(d + HH_NEXT, h->next != NULL ? h->next->origin : 0);
    put32(d + HH_FIRST, block_word(h->first));
    put32(d + HH_LAST, block_word(h->last));
    put32(d + HH_END, h->end);
    put16(d + HH_MAX_HANDLES, h->max_handles);
    put32(d + HH_TBL_COUNT, (u32)h->tbl_count);
    put32(d + HH_TBL_SLOTS, origin_word(h->tbl_slots));
    put32(d + HH_TBL_NEXT, origin_word(h->tbl_next));
    for (Block *b = h->first; b != NULL; b = b->next) nat_heap_block_sync(b);
}

Block *nat_heap_block_new(Heap *h, u32 pos, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag)
{
    Block *n = calloc(1, sizeof *n);

    if (n == NULL) pp_fault("nat_heap_block_new: out of host memory", pos);
    if (pos + NAT_HEAP_HEADER_BYTES > nat_heap_end_pos(h)) pp_fault("nat_heap_block_new: header past the arena", pos);
    n->heap = h;
    n->pos = pos;
    n->next = next;
    n->prev = prev;
    n->size = size;
    n->owner = owner;
    n->used = (s8)used;
    n->tag = (s8)tag;
    n->lock = 0;
    n->magic = NAT_HEAP_MAGIC;
    nat_record_add(NAT_SID_Block, h->origin + pos, n, 1, NAT_HEAP_HEADER_BYTES);   /* the header record: the address map resolves its place to it */
    return n;
}

/* A dropped header stays readable for a while (heap_compact reads the magic of a block heap_free merged away: the original reads the header's bytes,
 * which the poison overwrote): its members are what its place holds, and the record is freed after enough later drops. */
#define DROPPED_KEEP 1024
static Block *dropped[DROPPED_KEEP];
static unsigned ndropped;

void nat_heap_block_drop(Block *b)
{
    const u8 *s = nat_heap_place(b->heap, b->pos);
    unsigned slot = ndropped++ % DROPPED_KEEP;

    nat_record_remove(b);

    b->magic = (u32)s[BH_MAGIC] << 24 | (u32)s[BH_MAGIC + 1] << 16 | (u32)s[BH_MAGIC + 2] << 8 | s[BH_MAGIC + 3];
    free(dropped[slot]);
    dropped[slot] = b;
}

void *nat_heap_block_payload(const Block *b) { return nat_heap_place(b->heap, b->pos + NAT_HEAP_HEADER_BYTES); }

Block *nat_heap_block_holding(Heap *h, const void *p)
{
    u32 pos = nat_heap_pos_of(h, p);
    for (Block *b = h->first; b != NULL; b = b->next)
        if (pos >= b->pos && (b->next == NULL ? pos < nat_heap_end_pos(h) : pos < b->next->pos)) return b;
    return NULL;
}

static void arena_poison(Heap *h, u32 pos, u32 size)
{
    u8 *d = nat_heap_place(h, pos);
    for (u32 i = 0; i < (size >> 2); i++) put32(d + 4 * i, HEAP_POISON_WORD);
    nat_roots_poison(h->origin + pos, size & ~3u, HEAP_POISON_WORD);   /* the statics of the model over the bytes (an overlay's) read the poison too */
}

/* ---------------------------------------------------------------------------------------------- release */
#define FREE_HOOKS_MAX 8
static void (*free_hooks[FREE_HOOKS_MAX])(void *payload, u32 size);
static unsigned nfree_hooks;

void nat_heap_free_hook_add(void (*fn)(void *payload, u32 size))
{
    unsigned i;

    for (i = 0; i < nfree_hooks; i++) {
        if (free_hooks[i] == fn) {
            return;
        }
    }
    if (nfree_hooks == FREE_HOOKS_MAX) {
        pp_fault("nat_heap_free_hook_add: table full", (u32)nfree_hooks);
    }
    free_hooks[nfree_hooks++] = fn;
}

static void release(Heap *h, u32 pos, u32 size)
{
    for (unsigned i = 0; i < nfree_hooks; i++) free_hooks[i](h->arena + pos, size);
    records_end(h, pos, size);
    nat_records_end_range(h->origin + pos, size);     /* the records the import of an image made over the bytes end too (the serializer's hook) */
}

void nat_heap_payload_release(const void *place, u32 size)
{
    u32 pos;
    Heap *h = place_of(place, &pos);
    if (h == NULL) pp_fault("nat_heap_payload_release: not a heap place", size);
    release(h, pos, size);
}

void nat_heap_block_release(const Block *b) { release(b->heap, b->pos + NAT_HEAP_HEADER_BYTES, b->size); }

/* memmove of the payload of one block over another (heap_compact, heap_block_relocate; sizes are multiples of 32): the records of the source are
 * written into its bytes first, the records of both ranges end, the bytes move */
void nat_heap_payload_move(void *dst, const void *src, u32 size)
{
    u32 to, from;
    Heap *h = place_of(dst, &to);

    if (h == NULL || place_of(src, &from) != h) pp_fault("nat_heap_payload_move: not two places of one heap", size);
    records_flush(h, from, size);
    release(h, from, size);
    release(h, to, size);
    memmove(h->arena + to, h->arena + from, size);
}

void nat_heap_bytes(u32 at, u8 *dst, u32 n)
{
    for (unsigned i = 0; i < nheaps; i++) {
        Heap *h = heaps[i];
        if (at >= h->origin && at - h->origin + n <= nat_heap_end_pos(h)) {
            records_flush(h, at - h->origin, n);
            memcpy(dst, h->arena + (at - h->origin), n);
            return;
        }
    }
    pp_fault("nat_heap_bytes: not bytes of a heap", at);
}

/* records that overlap [pos, pos + len) of heap h read their bytes again from the arena (a write of those bytes) */
static void records_reload(Heap *h, u32 pos, u32 len)
{
    for (unsigned i = 0; i < nrecords; i++) {
        NatHeapRecord *r = &records[i];
        if (r->heap != h || r->pos >= pos + len || r->pos + r->bytes <= pos) continue;
        nat_records_read(r->sid, h->arena + r->pos, r->host, r->count, r->stride, h->origin + r->pos);
    }
}

/* bytes a load puts at the original's addresses [at, at + n) (a data section, a cleared code section of an image the boot loads): the part a heap
 * holds goes into its arena, and the records over it read it */
void nat_heap_arena_fill(u32 at, const u8 *bytes, u32 n)
{
    for (unsigned i = 0; i < nheaps; i++) {
        Heap *h = heaps[i];
        u32 lo = at > h->origin ? at : h->origin, hi = at + n < h->end ? at + n : h->end;
        if (lo >= hi) continue;
        memcpy(h->arena + (lo - h->origin), bytes + (lo - at), hi - lo);
        records_reload(h, lo - h->origin, hi - lo);
    }
}

static Heap *place_checked(const void *p, u32 n, u32 *pos, const char *what)
{
    Heap *h = place_of(p, pos);
    if (h == NULL || *pos + n > nat_heap_end_pos(h)) pp_fault(what, n);
    return h;
}

u8 *nat_heap_arena_place(const void *p)
{
    u32 pos;
    Heap *h = place_checked(p, 0, &pos, "nat_heap_arena_place: not a heap place");
    return h->arena + pos;
}

void nat_heap_read(const void *place, u8 *dst, u32 n)
{
    u32 pos;
    Heap *h = place_checked(place, n, &pos, "nat_heap_read: not bytes of a heap");
    records_flush(h, pos, n);
    memcpy(dst, h->arena + pos, n);
}

void nat_heap_write(void *place, const u8 *src, u32 n)
{
    u32 pos;
    Heap *h = place_checked(place, n, &pos, "nat_heap_write: not bytes of a heap");
    records_flush(h, pos, n);
    memcpy(h->arena + pos, src, n);
    records_reload(h, pos, n);
}

/* ---------------------------------------------------------------------------------------------- lookups */
Heap *nat_heap_default(void) { return heap.default_heap; }

/* heap_find @ 0x80095F8C: the last heap on the chain whose [first block, end) holds the payload */
Heap *nat_heap_find(const void *payload)
{
    u32 pos;
    Heap *at = place_of(payload, &pos);
    Heap *found = NULL;
    for (Heap *h = nat_heap_default(); h != NULL; h = h->next)
        if (h == at && h->first != NULL && pos >= h->first->pos && pos < nat_heap_end_pos(h)) found = h;
    return found;
}

/* A payload pointer that points into the slot array of one of the heap's handle tables is a handle: that slot. */
HandleSlot *nat_heap_handle_of(const Heap *h, const void *payload)
{
    const HandleSlot *p = (const HandleSlot *)payload;
    u32 count = (u32)h->tbl_count;
    HandleSlotArray *slots = h->tbl_slots;
    const HeapHandleTable *next = h->tbl_next;

    while (slots != NULL) {
        u32 held = count < sizeof(HandleSlotArray) / sizeof(HandleSlot) ? count : (u32)(sizeof(HandleSlotArray) / sizeof(HandleSlot));   /* the slots the record holds */
        if (p >= &slots->slot[0] && p < &slots->slot[0] + held)
            return &slots->slot[p - &slots->slot[0]];
        if (next == NULL)
            break;
        count = (u32)next->count;
        slots = next->slots;
        next = next->next;
    }
    return NULL;
}

/* heap_block_find @ 0x80095EF4: the block of that tag that holds the payload; a handle (nat_heap_handle_of) stands for the payload its slot holds. */
Block *nat_heap_block_find(Heap *h, const void *payload, s32 tag)
{
    HandleSlot *handle = nat_heap_handle_of(h, payload);
    const void *place = handle != NULL ? handle->payload : payload;
    u32 pos;
    Block *b = h->first;

    if (place_of(place, &pos) != h) return NULL;
    while (b) {
        if (tag != b->tag || pos < b->pos || (b->next && pos >= b->next->pos)) b = b->next;
        else break;
    }
    return b;
}

/* ---------------------------------------------------------------------------------------------- typed records */
void *nat_heap_block_record(const Block *b, s32 sid, u32 bytes)
{
    u32 pos = b->pos + NAT_HEAP_HEADER_BYTES;
    memset(nat_heap_place(b->heap, pos), 0, bytes);
    return record_add(b->heap, pos, sid, 1, nat_structs[sid].n64_size, bytes);
}

/* the live record of type sid that starts at pos of h, else NULL; a record of another type there is written back and ends (the bytes are read anew) */
static void *record_at(Heap *h, u32 pos, s32 sid)
{
    for (unsigned i = 0; i < nrecords; i++) {
        NatHeapRecord *r = &records[i];
        if (r->heap != h || r->pos != pos) continue;
        if (r->sid == sid) return r->host;
        records_flush(h, pos, r->bytes);
        if (r->owned) {
            nat_record_remove(r->host);
            free(r->host);
        }
        records[i] = records[--nrecords];
        return NULL;
    }
    return NULL;
}

void *nat_heap_record_reuse(s32 sid, void *payload, u32 bytes)
{
    u32 pos;
    Heap *h = place_of(payload, &pos);
    void *host;

    if (h == NULL) pp_fault("nat_heap_record_reuse: not a heap place", bytes);
    host = record_at(h, pos, sid);
    if (host != NULL) return host;
    host = record_add(h, pos, sid, 1, nat_structs[sid].n64_size, bytes);
    nat_records_read(sid, h->arena + pos, host, 1, nat_structs[sid].n64_size, h->origin + pos);
    return host;
}

void *nat_heap_handle_record(HandleSlot *slot, s32 sid)
{
    if (slot->payload != NULL)
        slot->payload = nat_heap_record_reuse(sid, slot->payload, nat_structs[sid].n64_size);
    return slot->payload;
}

/* ---------------------------------------------------------------------------------------------- the allocator (mirror of game/memory) */
/* the first-fit step of heap_alloc / heap_init (heap_block_alloc @ 0x80097384): the block now in use; `owner` is the handle slot (NULL: none) */
static Block *block_alloc(Heap *heap, u32 size, void *owner, s32 tag)
{
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->first; b; b = b->next)
        if (!b->used && b->size >= size) break;
    if (!b) pp_fault("nat_heap: no free block large enough", size);
    if (b->size - size >= 64) {
        Block *n = nat_heap_block_new(heap, b->pos + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->used = 1;
    b->owner = owner;
    b->tag = (s8)tag;
    return b;
}

u32 nat_heap_alloc(Heap *h, u32 size)
{
    Heap *heap = h ? h : nat_heap_default();
    Block *b = block_alloc(heap, size, NULL, 0);
    nat_heap_sync(heap);
    return heap_payload_origin(nat_heap_block_payload(b));
}

/* heap_alloc_top @ 0x800CC3C0: the first free block that fits, searched from the end, carved from its high end */
u32 nat_heap_alloc_top(Heap *heap, u32 size)
{
    if (!heap) heap = nat_heap_default();
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->last; b; b = b->prev)
        if (!b->used && b->size >= size) break;
    if (!b) pp_fault("nat_heap: no free block large enough (top)", size);
    u32 bs = b->size;
    if (bs - size >= 64) {
        Block *n = nat_heap_block_new(heap, b->pos + bs - size, b->next, b, size, 1, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = bs - size - 32;
        b = n;
    } else {
        b->owner = NULL;
        b->used = 1;
        b->tag = 0;
    }
    nat_heap_sync(heap);
    return heap_payload_origin(nat_heap_block_payload(b));
}

/* heap_alloc_at @ 0x800A0FDC: a used block whose payload starts at `at` */
void *nat_heap_alloc_at(void *at, u32 size)
{
    Heap *heap = nat_heap_find(at);
    u32 pos = nat_heap_pos_of(heap, at);
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->first; b; b = b->next)
        if (pos >= b->pos && (!b->next || pos < b->next->pos)) break;
    if (pos != b->pos + 32) {
        u32 before = pos - b->pos - 32;
        u32 bsize = b->size;
        Block *bnext = b->next, *bprev = b->prev;
        if (before < 64) nat_heap_block_drop(b);         /* the new header overwrites part of the old one: the gap joins the block in front */
        Block *n = nat_heap_block_new(heap, pos - 32, bnext, NULL, bsize - before, 1, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        if (before >= 64) {
            n->prev = b;
            b->next = n;
            b->size = bsize - n->size - 32;
        } else {
            n->prev = bprev;
            bprev->next = n;
            bprev->size += before;
        }
        b = n;
    }
    if (b->size - size >= 64) {
        Block *n = nat_heap_block_new(heap, b->pos + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->owner = NULL;
    b->used = 1;
    b->tag = 0;
    nat_heap_sync(heap);
    return nat_heap_block_payload(b);
}

/* heap_free @ 0x80095FD8: poison the payload, free and merge with free neighbours (a header merged away is poisoned too) */
void nat_heap_free(void *payload, s32 tag)
{
    Heap *heap = nat_heap_find(payload);
    Block *block = heap ? nat_heap_block_find(heap, payload, tag) : NULL;
    if (!block) pp_fault("nat_heap_free: no such block", 0);
    nat_heap_block_release(block);
    arena_poison(heap, block->pos + 32, block->size);
    if (block->owner) ((HandleSlot *)block->owner)->payload = NULL;   /* the handle slot that held the payload */
    Block *next = block->next;
    if (next && !next->used) {
        block->next = next->next;
        if (block->next) block->next->prev = block; else heap->last = block;
        block->size += next->size + 32;
        arena_poison(heap, next->pos, 32);
        nat_heap_block_drop(next);
    }
    Block *prev = block->prev;
    block->owner = NULL;
    block->used = 0;
    block->tag = 0;
    block->lock = 0;
    if (prev && !prev->used) {
        prev->next = block->next;
        if (prev->next) prev->next->prev = prev; else heap->last = prev;
        prev->size += block->size + 32;
        arena_poison(heap, block->pos, 32);
        nat_heap_block_drop(block);
    }
    nat_heap_sync(heap);
}

/* heap_block_size @ 0x8009731C */
u32 nat_heap_block_size(const void *payload)
{
    Heap *h = nat_heap_find(payload);
    return nat_heap_block_find(h, payload, 0)->size;
}

/* ---- typed allocation (nat_heap.h) */
void *pp_heap_alloc(Heap *heap, u32 size);       /* memory/heap_alloc.c */
void *pp_heap_alloc_top(Heap *heap, u32 size);   /* memory/heap_alloc_top.c */

void *nat_heap_alloc_bytes(Heap *h, u32 size) { return pp_heap_alloc(h, size); }
void *nat_heap_alloc_top_bytes(Heap *h, u32 size) { return pp_heap_alloc_top(h, size); }

void *nat_heap_alloc_records(Heap *h, s32 sid, u32 count, u32 n64_stride)
{
    void *payload = pp_heap_alloc(h, count * n64_stride);
    u32 pos;
    Heap *at = place_of(payload, &pos);

    return record_add(at, pos, sid, count, n64_stride, count * n64_stride);
}

void *nat_heap_alloc_table(Heap *h, s32 sid, u32 size)
{
    u32 stride = nat_structs[sid].n64_size;
    void *payload = pp_heap_alloc(h, size);
    u32 pos;
    Heap *at = place_of(payload, &pos);
    u32 count = stride != 0 && size / stride != 0 ? size / stride : 1;

    return record_add(at, pos, sid, count, stride, size);
}

void *heap_payload_align(void *payload, u32 add, u32 mask)
{
    u32 at = heap_payload_origin(payload);
    return (u8 *)payload + (((at + add) & ~mask) - at);
}

void *overlay_region(void)
{
    Heap *h = nat_heap_default();
    return nat_heap_place(h, OVERLAY_REGION_ORIGIN - h->origin);
}

void nat_foreign_add_payload(void *payload, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what)
{
    nat_foreign_add(heap_payload_origin(payload), size, host, host_size, elem_n64, elem_host, what);
}
