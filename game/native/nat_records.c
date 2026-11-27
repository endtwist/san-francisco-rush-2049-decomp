/*
 * nat_records.c -- the typed state's own tables and codec (nat.h): what the game needs of the layout table while it plays, with no image and no address map.
 *
 *   root tables       the roots of native_layout.c by original address and by host address: nat_root_origin / nat_root_place
 *   foreign runs      host objects of the loaders and the thunks and the original's addresses of their bytes: nat_foreign_add / nat_foreign_origin / nat_foreign_host
 *   tokens            a pointer member whose word names no place of the state keeps the word (nat_token_of / nat_token_word)
 *   callbacks         the native function of a ROM code address and back (nat_callbacks.c is the table)
 *   record codec      records over heap arena bytes in the original's byte order: nat_records_read / nat_records_write. A pointer word resolves from
 *                     typed origins only: a record over a heap payload (nat_heap.c's record list), an arena byte (heap_payload_origin), a place of the
 *                     layout table (nat_root_origin / nat_root_place), a foreign run, the GPU boundary's named origins (gfx_origin_of / gfx_object_at)
 *   roots poison      heap_free's poison word into the statics of the model that lie over a freed payload (an overlay's)
 *   page source       gfx_page_read: the original's bytes of a range composed from the typed state (the HLE renderer's frame record)
 *
 * The test and export programs link the serializer (tools/native/harness/native_ser.c), which sets nat_ser_hooks: the registrations, the record codec and
 * the roots poison then go to it. In the game nat_ser_hooks is NULL.
 */
#include "native/nat.h"
#include "native/nat_heap.h"
#include "native/nat_gbi.h"
#include "native/nat_bridge.h"
#include "boot/boot_vi.h"
#include <stdlib.h>
#include <string.h>

#define PHYS(a) ((a) & 0x1FFFFFFFu)
#define KSEG0 0x80000000u   /* origin: the cached segment the original addresses its memory through */

const NatSerHooks *nat_ser_hooks;

static u32 rd32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void wr32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static int ptr_kind(u8 kind) { return kind == NAT_PTR || kind == NAT_FN; }
static size_t member_host_size(const NatMember *m) { return ptr_kind(m->kind) ? sizeof(void *) : (m->kind == NAT_BYTES ? 1 : m->width); }

/* ------------------------------------------------------------------------------------------------- function pointers (nat_callbacks.c) */
/* the harness answers a callback from the recording: the function pointer a member gets for the ROM address (given the native one), and the address of such a pointer */
static NatAnyFn (*callback_override)(u32 rom_addr, NatAnyFn real);
static u32 (*callback_addr_override)(NatAnyFn fn);
void nat_callbacks_override_set(NatAnyFn (*of)(u32 rom_addr, NatAnyFn real), u32 (*addr_of)(NatAnyFn fn))
{
    callback_override = of;
    callback_addr_override = addr_of;
}

NatAnyFn nat_callback_of(u32 rom_addr)
{
    NatAnyFn real = NULL;

    for (unsigned i = 0; i < nat_ncallbacks; i++)
        if (nat_callbacks[i].addr == rom_addr) { real = nat_callbacks[i].fn; break; }
    if (real && callback_override) {
        NatAnyFn o = callback_override(rom_addr, real);
        if (o) return o;
    }
    return real;
}

u32 nat_callback_addr(NatAnyFn fn)
{
    if (!fn) return 0;
    if (callback_addr_override) {
        u32 a = callback_addr_override(fn);
        if (a) return a;
    }
    for (unsigned i = 0; i < nat_ncallbacks; i++)
        if (nat_callbacks[i].fn == fn) return nat_callbacks[i].addr;
    return 0;
}

/* ------------------------------------------------------------------------------------------------- root tables */
static int roots_ready;
u32 *nat_roots_count_in_ram;       /* per root: the elements that lie inside the console memory */
u32 *nat_roots_by_host;            /* root indices sorted by host address */
u32 *nat_roots_end_prefix;         /* roots are sorted by original address: prefix maximum of the end address */

u32 nat_roots_end(unsigned i)
{
    const NatRoot *r = &nat_roots[i];
    u32 w = r->sid >= 0 ? nat_structs[r->sid].n64_size : r->width;
    return r->n64_base + (nat_roots_count_in_ram[i] ? (nat_roots_count_in_ram[i] - 1) * r->n64_stride + w : 0);
}

static int cmp_host(const void *a, const void *b)
{
    const char *pa = (const char *)nat_roots[*(const u32 *)a].ptr, *pb = (const char *)nat_roots[*(const u32 *)b].ptr;
    return pa < pb ? -1 : pa > pb;
}

void nat_roots_init(void)
{
    u32 mx = 0;

    if (roots_ready) return;
    roots_ready = 1;
    nat_roots_count_in_ram = calloc(nat_nroots, sizeof(u32));
    nat_roots_by_host = malloc(nat_nroots * sizeof(u32));
    nat_roots_end_prefix = malloc(nat_nroots * sizeof(u32));
    if (!nat_roots_count_in_ram || !nat_roots_by_host || !nat_roots_end_prefix) pp_fault("nat_roots_init: out of host memory", nat_nroots);
    for (unsigned i = 0; i < nat_nroots; i++) {
        const NatRoot *r = &nat_roots[i];
        u32 w = r->sid >= 0 ? nat_structs[r->sid].n64_size : r->width;
        u32 n = r->count;
        u32 base = PHYS(r->n64_base);
        while (n && base + (n - 1) * r->n64_stride + w > NAT_RDRAM_BYTES) n--;
        nat_roots_count_in_ram[i] = n;
        nat_roots_by_host[i] = i;
    }
    qsort(nat_roots_by_host, nat_nroots, sizeof(u32), cmp_host);
    for (unsigned i = 0; i < nat_nroots; i++) {
        u32 e = nat_roots_end(i);
        if (e > mx) mx = e;
        nat_roots_end_prefix[i] = mx;
    }
}

const void *nat_struct_place(const NatStruct *s, u32 rem, char *eh)
{
    const NatMember *m = &nat_members[s->first];

    if (rem == 0) return eh;
    for (u32 i = 0; i < s->nmem; i++, m++) {
        if (m->kind == NAT_BYTES) {   /* any byte of a byte member (a u8 * into a buffer or a string) */
            if (rem >= m->n64_off && rem - m->n64_off < m->count) return eh + m->native_off + (rem - m->n64_off);
            continue;
        }
        if (rem < m->n64_off) continue;
        u32 d = rem - m->n64_off;
        if (d % m->es) continue;
        u32 k = d / m->es;
        if (k >= m->count) continue;
        {   /* a member whose native home is the record's first byte (its original offset is not 0): the pointer to the record is the one that maps back */
            const void *p = eh + m->native_off + (size_t)k * member_host_size(m);
            return p == (const void *)eh ? NULL : p;
        }
    }
    return NULL;
}

u32 nat_struct_origin_off(const NatStruct *s, size_t rem)
{
    const NatMember *m = &nat_members[s->first];

    if (rem == 0) return 0;
    for (u32 j = 0; j < s->nmem; j++, m++) {
        size_t esz = member_host_size(m);
        size_t sz = m->kind == NAT_BYTES ? m->count : esz * m->count;
        if (rem >= m->native_off && rem < m->native_off + sz) {
            size_t d = rem - m->native_off;
            if (m->kind == NAT_BYTES) return m->n64_off + (u32)d;
            if (d % esz) return ~0u;
            return m->n64_off + (u32)(d / esz) * m->es;
        }
    }
    return ~0u;
}

const void *nat_root_elem_place(unsigned ri, u32 phys)
{
    const NatRoot *r = &nat_roots[ri];
    u32 base = PHYS(r->n64_base);
    if (phys < base) return NULL;
    u32 off = phys - base;
    u32 idx = off / r->n64_stride;
    u32 rem = off - idx * r->n64_stride;
    if (idx >= nat_roots_count_in_ram[ri]) return NULL;
    char *eh = (char *)r->ptr + (size_t)idx * r->native_stride;
    if (r->sid < 0) return rem == 0 ? eh : NULL;
    return nat_struct_place(&nat_structs[r->sid], rem, eh);
}

int nat_root_origin(const void *p, u32 *word)
{
    unsigned lo = 0, hi = nat_nroots;

    nat_roots_init();
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if ((const char *)nat_roots[nat_roots_by_host[mid]].ptr <= (const char *)p) lo = mid + 1; else hi = mid;
    }
    if (lo == 0) return 0;
    const NatRoot *r = &nat_roots[nat_roots_by_host[lo - 1]];
    size_t off = (size_t)((const char *)p - (const char *)r->ptr);
    size_t idx = off / r->native_stride, rem = off % r->native_stride;
    if (idx >= r->count) return 0;
    if (r->sid < 0) {
        if (rem != 0 && !(r->n64_stride == 1 && r->native_stride == 1)) return 0;
        *word = r->n64_base + (u32)idx * r->n64_stride;
        return 1;
    }
    u32 o = nat_struct_origin_off(&nat_structs[r->sid], rem);
    if (o == ~0u) return 0;
    *word = r->n64_base + (u32)idx * r->n64_stride + o;
    return 1;
}

void *nat_root_place(u32 word)
{
    unsigned lo = 0, hi = nat_nroots;

    nat_roots_init();
    if (word < KSEG0 || word >= KSEG0 + NAT_RDRAM_BYTES) return NULL;
    u32 phys = PHYS(word);
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (PHYS(nat_roots[mid].n64_base) <= phys) lo = mid + 1; else hi = mid;
    }
    for (unsigned i = lo; i-- > 0;) {
        if (PHYS(nat_roots_end_prefix[i]) <= phys) break;
        if (phys < PHYS(nat_roots_end(i))) {
            const void *q = nat_root_elem_place(i, phys);
            if (q) return (void *)q;
        }
    }
    return NULL;
}

/* the element of a root array of record type `sid` that starts at phys, else NULL */
static void *root_record_at(s32 sid, u32 phys)
{
    unsigned lo = 0, hi = nat_nroots;

    nat_roots_init();
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (PHYS(nat_roots[mid].n64_base) <= phys) lo = mid + 1; else hi = mid;
    }
    for (unsigned i = lo; i-- > 0;) {
        const NatRoot *r = &nat_roots[i];
        u32 base = PHYS(r->n64_base);
        if (r->sid == sid && phys >= base && r->n64_stride && (phys - base) % r->n64_stride == 0 && (phys - base) / r->n64_stride < nat_roots_count_in_ram[i])
            return (char *)r->ptr + (size_t)((phys - base) / r->n64_stride) * r->native_stride;
        if (base + 0x100000u < phys) break;       /* no array of the model is longer */
    }
    return NULL;
}

/* ------------------------------------------------------------------------------------------------- foreign runs */
NatForeign *nat_foreign_runs;
u32 nat_foreign_nruns;
static u32 runs_cap;
u32 *nat_foreign_data_idx;         /* the runs that hold bytes (every run but the pointer-only "map" ones), ascending */
u32 nat_foreign_ndata;
static u32 data_cap;

static void data_rebuild(void)
{
    if (data_cap < runs_cap) {
        data_cap = runs_cap;
        nat_foreign_data_idx = realloc(nat_foreign_data_idx, data_cap * sizeof *nat_foreign_data_idx);
    }
    nat_foreign_ndata = 0;
    for (u32 i = 0; i < nat_foreign_nruns; i++)
        if (!nat_foreign_runs[i].map) nat_foreign_data_idx[nat_foreign_ndata++] = i;
}

void nat_foreign_add(u32 n64, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what)
{
    NatForeign f = { n64, size, host, host_size, elem_n64, elem_host, what, 0, 0 };

    if (nat_foreign_nruns == runs_cap) {
        runs_cap = runs_cap ? runs_cap * 2 : 64;
        nat_foreign_runs = realloc(nat_foreign_runs, runs_cap * sizeof(NatForeign));
        if (!nat_foreign_runs) pp_fault("nat_foreign_add: out of host memory", runs_cap);
    }
    f.map = what != NULL && !strcmp(what, "map");
    f.local = what != NULL && !strcmp(what, "local");
    nat_foreign_runs[nat_foreign_nruns++] = f;
    data_rebuild();
}

void nat_foreign_remove(const void *host)
{
    for (u32 i = 0; i < nat_foreign_nruns; i++)
        if (nat_foreign_runs[i].host == host) {
            nat_foreign_runs[i] = nat_foreign_runs[--nat_foreign_nruns];
            data_rebuild();
            return;
        }
}

const NatForeign *nat_foreign_find_data(u32 phys)
{
    const NatForeign *best = NULL;
    for (u32 k = 0; k < nat_foreign_ndata; k++) {
        const NatForeign *f = &nat_foreign_runs[nat_foreign_data_idx[k]];
        u32 lo = PHYS(f->n64);
        if (phys >= lo && (phys - lo < f->size || (!f->size && phys == lo)) && (!best || f->size < best->size)) best = f;
    }
    return best;
}

int nat_foreign_data_overlaps(u32 phys, u32 len)
{
    for (u32 k = 0; k < nat_foreign_ndata; k++) {
        const NatForeign *f = &nat_foreign_runs[nat_foreign_data_idx[k]];
        u32 lo = PHYS(f->n64);
        if (phys < lo + (f->size ? f->size : 1) && lo < phys + len) return 1;
    }
    return 0;
}

const NatForeign *nat_foreign_find(u32 phys)
{
    const NatForeign *best = NULL;
    for (u32 i = 0; i < nat_foreign_nruns; i++) {
        const NatForeign *f = &nat_foreign_runs[i];
        u32 lo = PHYS(f->n64);
        if (phys >= lo && (phys - lo < f->size || (!f->size && phys == lo)) && (!best || f->size < best->size)) best = f;
    }
    return best;
}

int nat_foreign_origin(const void *p, u32 *word)
{
    const NatForeign *best = NULL;
    for (u32 i = 0; i < nat_foreign_nruns; i++) {
        const NatForeign *f = &nat_foreign_runs[i];
        const u8 *lo = f->host;
        if ((const u8 *)p >= lo && ((size_t)((const u8 *)p - lo) < f->host_size || (!f->host_size && (const u8 *)p == lo))) {
            size_t d = (size_t)((const u8 *)p - lo);
            if (f->elem_n64 && d % f->elem_host != 0) continue;
            if (!best || f->host_size < best->host_size) best = f;
        }
    }
    if (!best) return 0;
    size_t d = (size_t)((const u8 *)p - (const u8 *)best->host);
    *word = best->elem_n64 ? best->n64 + (u32)(d / best->elem_host) * best->elem_n64 : best->n64 + (u32)d;
    return 1;
}

void *nat_foreign_host(u32 n64)
{
    const NatForeign *f = nat_foreign_nruns ? nat_foreign_find(PHYS(n64)) : NULL;
    if (!f) return NULL;
    u32 d = PHYS(n64) - PHYS(f->n64);
    if (!f->elem_n64) return (u8 *)f->host + d;
    return d % f->elem_n64 == 0 ? (u8 *)f->host + (size_t)(d / f->elem_n64) * f->elem_host : NULL;
}

/* ------------------------------------------------------------------------------------------------- tokens */
#define MAX_TOKENS (1u << 20)
#define TOKEN_HASH_SIZE (1u << 21)
static u32 tokens[MAX_TOKENS];
static u32 ntokens;
static u32 *token_hash;            /* open addressing, entry = index + 1 */

const void *nat_token_of(u32 word)
{
    u32 h = (word * 2654435761u) >> 11;

    if (!token_hash) token_hash = calloc(TOKEN_HASH_SIZE, sizeof(u32));
    if (!token_hash) pp_fault("nat_token_of: out of host memory", word);
    for (;;) {
        h &= TOKEN_HASH_SIZE - 1;
        u32 e = token_hash[h];
        if (!e) break;
        if (tokens[e - 1] == word) return &tokens[e - 1];
        h++;
    }
    if (ntokens == MAX_TOKENS) pp_fault("nat_token_of: token table full", word);
    tokens[ntokens] = word;
    token_hash[h] = ++ntokens;
    return &tokens[ntokens - 1];
}

int nat_is_token(const void *p) { return (const u32 *)p >= tokens && (const u32 *)p < tokens + MAX_TOKENS; }
u32 nat_token_word(const void *p) { return *(const u32 *)p; }

void nat_tokens_reset(void)
{
    if (ntokens) {
        memset(token_hash, 0, TOKEN_HASH_SIZE * sizeof(u32));
        ntokens = 0;
    }
}

/* ------------------------------------------------------------------------------------------------- the VI mode buffers */
ViModeState nat_vi;                 /* the two VI mode buffers (boot/boot_vi.h) */

/* ------------------------------------------------------------------------------------------------- typed origins of a place */
/* the record over a heap payload whose host records hold p: the entry and the original's offset of the member p names (~0u: padding) */
static const NatHeapRecord *heap_record_holding(const void *p, u32 *off)
{
    const NatHeapRecord *r;

    for (unsigned i = 0; (r = nat_heap_record_nth(i)) != NULL; i++) {
        u32 size = nat_structs[r->sid].native_size;
        u32 count = r->count ? r->count : 1;
        const u8 *lo = r->host;
        if ((const u8 *)p < lo || (const u8 *)p >= lo + (size_t)count * size) continue;
        size_t d = (size_t)((const u8 *)p - lo);
        u32 k = (u32)(d / size);
        u32 o = nat_struct_origin_off(&nat_structs[r->sid], d - (size_t)k * size);
        *off = o == ~0u ? ~0u : k * r->stride + o;
        return r;
    }
    return NULL;
}

static int heap_arena_holds(const void *p)
{
    const Heap *h;
    for (unsigned i = 0; (h = nat_heap_nth(i)) != NULL; i++)
        if ((const u8 *)p >= h->arena && (const u8 *)p < h->arena + nat_heap_end_pos(h)) return 1;
    return 0;
}

/* the original's address of a place: a heap place, a place of the layout table, a foreign run, an output block of the frame (gfx_origin_of) */
static int place_origin(const void *p, u32 *word)
{
    u32 off;
    const NatHeapRecord *r;

    if (heap_arena_holds(p)) {
        *word = heap_payload_origin(p);
        return 1;
    }
    if ((r = heap_record_holding(p, &off)) != NULL) {
        if (off == ~0u) return 0;
        *word = r->heap->origin + r->pos + off;
        return 1;
    }
    return gfx_origin_of(p, word);
}

/* the heap that holds the original's address word, and the position there */
static Heap *heap_of_word(u32 word, u32 *pos)
{
    Heap *h;
    for (unsigned i = 0; (h = nat_heap_nth(i)) != NULL; i++)
        if (word >= h->origin && word - h->origin < nat_heap_end_pos(h)) {
            *pos = word - h->origin;
            return h;
        }
    return NULL;
}

/* the record over a payload of type sid (or any type: sid -1) whose element starts at pos of h */
static void *heap_record_at(const Heap *h, u32 pos, s32 sid)
{
    const NatHeapRecord *r;
    for (unsigned i = 0; (r = nat_heap_record_nth(i)) != NULL; i++) {
        u32 count = r->count ? r->count : 1, stride = r->stride ? r->stride : nat_structs[r->sid].n64_size;
        if (r->heap != h || pos < r->pos || (sid >= 0 && r->sid != sid)) continue;
        if (count == 1 ? pos == r->pos : ((pos - r->pos) % stride == 0 && (pos - r->pos) / stride < count))
            return (u8 *)r->host + (size_t)((pos - r->pos) / (count == 1 ? 1 : stride)) * nat_structs[r->sid].native_size;
    }
    return NULL;
}

/* the member of a record over a payload that starts at pos of h */
static void *heap_member_at(const Heap *h, u32 pos)
{
    const NatHeapRecord *r;
    for (unsigned i = 0; (r = nat_heap_record_nth(i)) != NULL; i++) {
        u32 count = r->count ? r->count : 1, stride = r->stride ? r->stride : nat_structs[r->sid].n64_size;
        u32 span = count > 1 ? count * stride : (r->bytes ? r->bytes : nat_structs[r->sid].n64_size);
        if (r->heap != h || pos < r->pos || pos - r->pos >= span) continue;
        {
            u32 k = count > 1 ? (pos - r->pos) / stride : 0;
            const void *q = nat_struct_place(&nat_structs[r->sid], pos - r->pos - k * stride, (char *)r->host + (size_t)k * nat_structs[r->sid].native_size);
            if (q) return (void *)q;
        }
    }
    return NULL;
}

/* the slot of a handle table's slot array that a record of one pointer (what a typed pointer to a handle names) at pos of h is */
static void *handle_slot_at(const Heap *h, u32 pos, s32 sid)
{
    const NatStruct *st = &nat_structs[sid];
    const NatHeapRecord *r;

    if (sid == NAT_SID_HandleSlotArray || st->n64_size != 4 || st->nmem != 1) return NULL;
    if (nat_members[st->first].kind != NAT_PTR || nat_members[st->first].n64_off != 0 || nat_members[st->first].fn) return NULL;
    for (unsigned i = 0; (r = nat_heap_record_nth(i)) != NULL; i++) {
        if (r->heap != h || r->sid != NAT_SID_HandleSlotArray || pos < r->pos || ((pos - r->pos) & 3u)) continue;
        if (pos - r->pos >= (r->bytes ? r->bytes : nat_structs[r->sid].n64_size)) continue;
        return (void **)r->host + (pos - r->pos) / 4u;
    }
    return NULL;
}

/* The level object pool holds one record type in the original; the venue code names its records as Target and the path-animation code as AnimObj
 * (one layout): a Target or AnimObj at a pool element is that element. */
static s32 pool_record_sid(s32 sid)
{
    return sid == NAT_SID_Target || sid == NAT_SID_AnimObj ? NAT_SID_LevelObject : sid;
}

/* ------------------------------------------------------------------------------------------------- the record codec */
/* Members whose word is no plain pointer: TexItem.output (0xDF: TEX_OUTPUT_NO_IMAGE) and Blit.user_word (the box of the first blit of a UiBox, or a timer). */
static const NatMember *member_named(s32 sid, const char *name)
{
    for (u32 j = 0; j < nat_structs[sid].nmem; j++)
        if (!strcmp(nat_members[nat_structs[sid].first + j].name, name)) return &nat_members[nat_structs[sid].first + j];
    return NULL;
}
static const NatMember *m_tex_output, *m_blit_user_word;
static void codec_init(void)
{
    static int ready;
    if (ready) return;
    ready = 1;
    m_tex_output = member_named(NAT_SID_TexItem, "output");
    m_blit_user_word = member_named(NAT_SID_Blit, "user_word");
}

/* the record type of the record that starts at host p (a record over a payload, an element of a root array of records), else -1 */
static s32 record_sid_at(const void *p)
{
    u32 off;
    const NatHeapRecord *r = heap_record_holding(p, &off);
    if (r != NULL) {
        size_t d = (size_t)((const u8 *)p - (const u8 *)r->host), ns = nat_structs[r->sid].native_size;
        return d % ns == 0 ? r->sid : -1;
    }
    {
        unsigned lo = 0, hi = nat_nroots;
        nat_roots_init();
        while (lo < hi) {
            unsigned mid = (lo + hi) / 2;
            if ((const char *)nat_roots[nat_roots_by_host[mid]].ptr <= (const char *)p) lo = mid + 1; else hi = mid;
        }
        if (lo) {
            const NatRoot *rt = &nat_roots[nat_roots_by_host[lo - 1]];
            size_t o = (size_t)((const char *)p - (const char *)rt->ptr);
            if (rt->sid >= 0 && o / rt->native_stride < rt->count && o % rt->native_stride == 0) return rt->sid;
        }
    }
    return -1;
}

u32 nat_word_of(const NatMember *m, const void *p)
{
    u32 word;

    if (m && (m->fn & NAT_MEMBER_INDEX) && ((uintptr_t)p < NAT_INDEX_WORDS || p == NAT_PTR_NONE))
        return (u32)(uintptr_t)p;                              /* the index of an index union */
    if (m && (m->fn & NAT_MEMBER_VALUE)) {                     /* a value / record union: a record's address, else the value word */
        u32 off, value;
        const NatHeapRecord *r = p != NULL ? heap_record_holding(p, &off) : NULL;
        if (r != NULL && off != ~0u) return r->heap->origin + r->pos + off;
        memcpy(&value, &p, sizeof value);
        return value;
    }
    if (p == NULL) return 0;
    if (p == NAT_PTR_NONE) return 0xFFFFFFFFu;
    if (p == TEX_OUTPUT_NO_IMAGE) return TEX_OUTPUT_NO_IMAGE_WORD;
    if (nat_is_token(p)) return nat_token_word(p);
    if (m && (m->fn & NAT_MEMBER_FN)) {
        NatAnyFn f;
        memcpy(&f, &p, sizeof f);
        if ((word = nat_callback_addr(f)) != 0) return word;
    }
    if (place_origin(p, &word)) return word;
    pp_fault("nat_word_of: a pointer with no origin", m ? (u32)(m - nat_members) : 0);
    return 0;
}

/* the place an original's address names, untyped: a member of a record over a payload, a foreign run, a place of the layout table, an arena byte,
 * the GPU boundary's named origins; a word that names none is a token */
static void *place_of_word(u32 v)
{
    u32 pos;
    Heap *h;
    void *p;

    if (v == 0) return NULL;
    if (v == 0xFFFFFFFFu) return NAT_PTR_NONE;
    h = (v >= KSEG0 && v < KSEG0 + NAT_RDRAM_BYTES) ? heap_of_word(v, &pos) : NULL;
    if (h && (p = heap_member_at(h, pos)) != NULL) return p;
    if (nat_foreign_nruns) {
        const NatForeign *f = nat_foreign_find(PHYS(v));
        if (f && f->map && !f->elem_n64) f = nat_foreign_find_data(PHYS(v));   /* a byte chunk behind a pointer-only entry: the run that holds the bytes */
        if (f) {
            u32 d = PHYS(v) - PHYS(f->n64);
            if (!f->elem_n64) return (u8 *)f->host + d;
            if (d % f->elem_n64 == 0) return (u8 *)f->host + (size_t)(d / f->elem_n64) * f->elem_host;
        }
    }
    if ((p = nat_root_place(v)) != NULL) return p;
    if (h) return nat_heap_place(h, pos);
    if ((p = gfx_object_at(v)) != NULL) return p;
    return (void *)nat_token_of(v);
}

void *nat_place_of(const NatMember *m, u32 v, s32 target)
{
    u32 pos;
    Heap *h;
    void *p;

    if (m && (m->fn & NAT_MEMBER_INDEX) && (v < NAT_INDEX_WORDS || v == 0xFFFFFFFFu))
        return (void *)(intptr_t)(s32)v;                       /* the index of an index union */
    if (m && (m->fn & NAT_MEMBER_VALUE)) {                     /* a value / record union: the record when the word names one of the target type */
        h = v >= KSEG0 && v < KSEG0 + NAT_RDRAM_BYTES ? heap_of_word(v, &pos) : NULL;
        p = h && m->target >= 0 ? heap_record_at(h, pos, m->target) : NULL;
        return p != NULL ? p : (void *)(uintptr_t)v;
    }
    if (m && m == m_tex_output && v == TEX_OUTPUT_NO_IMAGE_WORD) return (void *)TEX_OUTPUT_NO_IMAGE;
    if (m && (m->fn & NAT_MEMBER_FN) && v) {
        NatAnyFn f = nat_callback_of(v);
        if (f) { memcpy(&p, &f, sizeof p); return p; }
    }
    if (target >= 0 && v >= KSEG0 && v < KSEG0 + NAT_RDRAM_BYTES && !(v & 3u)) {
        if ((h = heap_of_word(v, &pos)) != NULL) {
            if ((p = handle_slot_at(h, pos, target)) != NULL) return p;
            if ((p = heap_record_at(h, pos, target)) != NULL) return p;
            /* a heap place with no record of the target type: the view of that type there (nat_heap_view, lane multiview) */
            return nat_heap_view(target, nat_heap_place(h, pos), 0);
        }
        if ((p = root_record_at(pool_record_sid(target), PHYS(v))) != NULL) return p;
    }
    return place_of_word(v);
}

static void scalar_in(u8 width, const u8 *s, u8 *d)
{
    switch (width) {
    case 1: *d = *s; break;
    case 2: { u16 v = (u16)(s[0] << 8 | s[1]); memcpy(d, &v, 2); break; }
    case 4: { u32 v = rd32(s); memcpy(d, &v, 4); break; }
    default: { u64 v = (u64)rd32(s) << 32 | rd32(s + 4); memcpy(d, &v, 8); break; }
    }
}

static void scalar_out(u8 width, const u8 *s, u8 *d)
{
    switch (width) {
    case 1: *d = *s; break;
    case 2: { u16 v; memcpy(&v, s, 2); d[0] = (u8)(v >> 8); d[1] = (u8)v; break; }
    case 4: { u32 v; memcpy(&v, s, 4); wr32(d, v); break; }
    default: { u64 v; memcpy(&v, s, 8); wr32(d, (u32)(v >> 32)); wr32(d + 4, (u32)v); break; }
    }
}

/* the elements of member m in the first `bytes` bytes of the record (0: all) */
static u32 elems_in(const NatMember *m, u32 bytes)
{
    if (bytes == 0 || m->kind == NAT_BYTES) return m->count;
    if (m->n64_off + m->width > bytes) return 0;
    u32 n = (bytes - m->n64_off - m->width) / m->es + 1;
    return n < m->count ? n : m->count;
}

/* Blit.user_word: the box when the union holds a UiBox record (or the token of a box word no record holds), else the timer */
static u32 blit_word_out(const u8 *host)
{
    void *p;
    s32 t;
    memcpy(&p, host, sizeof p);
    if (p != NULL && (nat_is_token(p) || record_sid_at(p) == NAT_SID_UiBox)) return nat_word_of(NULL, p);
    memcpy(&t, host, sizeof t);
    return (u32)t;
}

static void blit_word_in(u32 v, u8 *host)
{
    void *p = NULL;
    s32 t = (s32)v;
    if (v >= KSEG0 && v < KSEG0 + NAT_RDRAM_BYTES && !(v & 3u)) {
        p = nat_place_of(NULL, v, NAT_SID_UiBox);
        if (p != NULL && (nat_is_token(p) || record_sid_at(p) == NAT_SID_UiBox)) {
            memcpy(host, &p, sizeof p);
            return;
        }
    }
    memset(host, 0, sizeof p);
    memcpy(host, &t, sizeof t);
}

/* one record of struct sid from the original's bytes img; only the members whose bytes overlap [lo, hi) of the record (offsets) */
static void record_in(s32 sid, const u8 *img, u8 *host, u32 bytes, u32 lo, u32 hi)
{
    const NatStruct *st = &nat_structs[sid];
    const NatMember *m = &nat_members[st->first];

    for (u32 i = 0; i < st->nmem; i++, m++) {
        u32 cnt = elems_in(m, bytes);
        u32 span = m->kind == NAT_BYTES ? m->count : (cnt ? (cnt - 1) * m->es + m->width : 0);
        u8 *d = host + m->native_off;
        const u8 *s = img + m->n64_off;
        if (m->n64_off >= hi || m->n64_off + span <= lo) continue;
        if (m->kind == NAT_BYTES) { memcpy(d, s, m->count); continue; }
        if (ptr_kind(m->kind)) {
            for (u32 k = 0; k < cnt; k++, s += m->es) {
                void *p = nat_place_of(m, rd32(s), m->kind == NAT_PTR ? m->target : -1);
                memcpy(d + (size_t)k * sizeof(void *), &p, sizeof p);
            }
        } else if (cnt && m == m_blit_user_word) {
            blit_word_in(rd32(s), d);
        } else {
            for (u32 k = 0; k < cnt; k++, s += m->es) scalar_in(m->width, s, d + (size_t)k * m->width);
        }
    }
}

static void record_out(s32 sid, u8 *img, const u8 *host, u32 bytes)
{
    const NatStruct *st = &nat_structs[sid];
    const NatMember *m = &nat_members[st->first];

    for (u32 i = 0; i < st->nmem; i++, m++) {
        const u8 *s = host + m->native_off;
        u8 *d = img + m->n64_off;
        u32 cnt = elems_in(m, bytes);
        if (m->kind == NAT_BYTES) { memcpy(d, s, m->count); continue; }
        if (ptr_kind(m->kind)) {
            for (u32 k = 0; k < cnt; k++, d += m->es) {
                void *p;
                memcpy(&p, s + (size_t)k * sizeof(void *), sizeof p);
                wr32(d, nat_word_of(m, p));
            }
        } else if (cnt && m == m_blit_user_word) {
            wr32(d, blit_word_out(s));
        } else {
            for (u32 k = 0; k < cnt; k++, d += m->es) scalar_out(m->width, s + (size_t)k * m->width, d);
        }
    }
}

/* a single record holds the bytes given (the members past them are the next block's); an array holds its records whole */
static u32 record_bytes(u32 count, u32 stride) { return count <= 1 && stride ? stride : 0; }

void nat_records_read(s32 sid, const u8 *img, void *host, u32 count, u32 n64_stride, u32 n64)
{
    if (nat_ser_hooks && nat_ser_hooks->records_read) { nat_ser_hooks->records_read(sid, img, host, count, n64_stride, n64); return; }
    codec_init();
    for (u32 k = 0; k < (count ? count : 1u); k++)
        record_in(sid, img + (size_t)k * n64_stride, (u8 *)host + (size_t)k * nat_structs[sid].native_size, record_bytes(count, n64_stride), 0, ~0u);
}

void nat_records_write(s32 sid, const void *host, u32 count, u32 n64_stride, u32 n64, u8 *img)
{
    if (nat_ser_hooks && nat_ser_hooks->records_write) { nat_ser_hooks->records_write(sid, host, count, n64_stride, n64, img); return; }
    codec_init();
    for (u32 k = 0; k < (count ? count : 1u); k++)
        record_out(sid, img + (size_t)k * n64_stride, (const u8 *)host + (size_t)k * nat_structs[sid].native_size, record_bytes(count, n64_stride));
}

/* one root element in the original's bytes (n64_stride bytes, or the scalar's width) */
static void root_elem_out(const NatRoot *r, u32 e, u8 *tmp)
{
    const u8 *s = (const u8 *)r->ptr + (size_t)e * r->native_stride;
    if (r->sid >= 0) {
        record_out(r->sid, tmp, s, 0);
    } else if (r->kind == NAT_PTR || r->kind == NAT_FN) {
        void *q;
        memcpy(&q, s, sizeof q);
        wr32(tmp, nat_word_of(NULL, q));
    } else {
        scalar_out(r->width, s, tmp);
    }
}

/* a heap record over [a, a + 4) of the original's addresses */
static int heap_record_over(u32 a)
{
    const NatHeapRecord *r;
    for (unsigned i = 0; (r = nat_heap_record_nth(i)) != NULL; i++) {
        u32 lo = r->heap->origin + r->pos, n = r->bytes ? r->bytes : nat_structs[r->sid].n64_size;
        if (a + 4 > lo && a < lo + n) return 1;
    }
    return 0;
}

void nat_roots_poison(u32 n64, u32 len, u32 word)
{
    u32 lo = PHYS(n64) & ~3u, hi = PHYS(n64) + len;
    u8 *tmp = NULL;
    size_t tmp_size = 0;

    if (nat_ser_hooks && nat_ser_hooks->roots_poison) { nat_ser_hooks->roots_poison(n64, len, word); return; }
    nat_roots_init();
    codec_init();
    for (unsigned i = 0; i < nat_nroots; i++) {
        const NatRoot *r = &nat_roots[i];
        u32 base = PHYS(r->n64_base), end = PHYS(nat_roots_end(i));
        u32 w = r->sid >= 0 ? nat_structs[r->sid].n64_size : r->width;
        if (end <= lo || base >= hi || !r->n64_stride) continue;
        if (tmp_size < w + 8) { tmp_size = w + 8; tmp = realloc(tmp, tmp_size); }
        for (u32 e = (base >= lo ? 0 : (lo - base) / r->n64_stride); e < nat_roots_count_in_ram[i]; e++) {
            u32 eb = base + e * r->n64_stride, a, plo = ~0u, phi = 0;
            if (eb >= hi) break;
            if (eb + w <= lo) continue;
            root_elem_out(r, e, tmp);
            for (a = (eb > lo ? eb : lo) & ~3u; a < eb + w && a < hi; a += 4) {
                if (heap_record_over(KSEG0 | a) || nat_foreign_data_overlaps(a, 4)) continue;   /* a record of the payload: it ends with the release */
                for (u32 j = 0; j < 4; j++) {
                    if (a + j < eb || a + j >= eb + w) continue;
                    tmp[a + j - eb] = (u8)(word >> (24 - 8 * j));
                    if (a + j - eb < plo) plo = a + j - eb;
                    if (a + j - eb + 1 > phi) phi = a + j - eb + 1;
                }
            }
            if (plo == ~0u) continue;
            {
                u8 *d = (u8 *)r->ptr + (size_t)e * r->native_stride;
                if (r->sid >= 0) record_in(r->sid, tmp, d, 0, plo, phi);
                else if (r->kind == NAT_PTR || r->kind == NAT_FN) { void *q = place_of_word(rd32(tmp)); memcpy(d, &q, sizeof q); }
                else scalar_in(r->width, tmp, d);
            }
        }
    }
    free(tmp);
}

/* ------------------------------------------------------------------------------------------------- the page source */
static void overlay_bytes(u8 *dst, u32 phys, u32 n, const u8 *src, u32 src_phys, u32 src_n)
{
    u32 lo = phys > src_phys ? phys : src_phys, hi = phys + n < src_phys + src_n ? phys + n : src_phys + src_n;
    if (lo < hi) memcpy(dst + (lo - phys), src + (lo - src_phys), hi - lo);
}

void gfx_page_read(u32 phys, u8 *dst, u32 n)
{
    const Heap *h;
    const NatHeapRecord *r;
    u8 *tmp = NULL;
    size_t tmp_size = 0;

    phys = PHYS(phys);
    memset(dst, 0, n);
    nat_roots_init();
    codec_init();
    /* the heap arenas (the records over their payloads written into the bytes first) */
    for (unsigned i = 0; (h = nat_heap_nth(i)) != NULL; i++) {
        u32 hlo = PHYS(h->origin), hn = nat_heap_end_pos(h);
        u32 lo = phys > hlo ? phys : hlo, hi = phys + n < hlo + hn ? phys + n : hlo + hn;
        if (lo < hi) nat_heap_read(nat_heap_place((Heap *)h, lo - hlo), dst + (lo - phys), hi - lo);
    }
    /* the roots */
    for (unsigned i = 0; i < nat_nroots; i++) {
        const NatRoot *rt = &nat_roots[i];
        u32 base = PHYS(rt->n64_base), end = PHYS(nat_roots_end(i));
        u32 w = rt->sid >= 0 ? nat_structs[rt->sid].n64_size : rt->width;
        if (end <= phys || base >= phys + n || !rt->n64_stride) continue;
        if (tmp_size < w + 8) { tmp_size = w + 8; tmp = realloc(tmp, tmp_size); }
        for (u32 e = base >= phys ? 0 : (phys - base) / rt->n64_stride; e < nat_roots_count_in_ram[i]; e++) {
            u32 eb = base + e * rt->n64_stride;
            if (eb >= phys + n) break;
            if (eb + w <= phys) continue;
            memset(tmp, 0, w);
            root_elem_out(rt, e, tmp);
            overlay_bytes(dst, phys, n, tmp, eb, w);
        }
    }
    /* the records over payloads (they hold their bytes over a root of an overlay's statics) */
    for (unsigned i = 0; (r = nat_heap_record_nth(i)) != NULL; i++) {
        u32 rlo = PHYS(r->heap->origin + r->pos), rn = r->count > 1 ? r->count * r->stride : (r->bytes ? r->bytes : nat_structs[r->sid].n64_size);
        if (rlo >= phys + n || rlo + rn <= phys) continue;
        if (tmp_size < rn + 8) { tmp_size = rn + 8; tmp = realloc(tmp, tmp_size); }
        memset(tmp, 0, rn);
        nat_heap_read(nat_heap_place(r->heap, r->pos), tmp, rn);
        overlay_bytes(dst, phys, n, tmp, rlo, rn);
    }
    /* the plain byte runs of the loaders and the thunks */
    for (u32 k = 0; k < nat_foreign_ndata; k++) {
        const NatForeign *f = &nat_foreign_runs[nat_foreign_data_idx[k]];
        if (f->elem_n64 || !f->host_size) continue;
        overlay_bytes(dst, phys, n, f->host, PHYS(f->n64), f->size < f->host_size ? f->size : f->host_size);
    }
    gfx_resource_bytes(phys, dst, n);
    nat_bridge_frame_bytes(phys, dst, n);
    free(tmp);
}
