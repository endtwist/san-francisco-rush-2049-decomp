/*
 * nat_data_section.c -- the initial values of the native state: a code image's data section (the boot segment's ipl3 sections at power-on,
 * the game code's and an overlay's data section when inflate_rom loads the image) decoded into the typed roots that lie in it.
 *
 * The section's bytes are the big-endian words the cartridge holds. The model's generated layout (native_layout.c: nat_roots, nat_structs,
 * nat_members) says which root element and which member each byte belongs to, with its width and kind; a scalar takes its value, a byte
 * member its bytes. A pointer word names a place in the loaded image: the root element or member that starts at that address (the layout
 * gives its native home), the function of a function member (nat_callbacks), NULL for 0 and NAT_PTR_NONE for 0xFFFFFFFF.
 */
#include "native/nat.h"
#include "native/nat_data_section.h"
#include "native/nat_heap.h"
#include "native/nat_overrun.h"
#include <stdlib.h>
#include <string.h>

#define KSEG_PHYS(a) ((a) & 0x1FFFFFFFu)

static inline int ptr_kind(u8 kind) { return kind == NAT_PTR || kind == NAT_FN; }
static inline size_t native_elem_size(const NatMember *m) { return ptr_kind(m->kind) ? sizeof(void *) : (m->kind == NAT_BYTES ? 1 : m->width); }
static inline u32 root_elem_size(const NatRoot *r) { return r->sid >= 0 ? nat_structs[r->sid].n64_size : r->width; }
static inline u32 be_word(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

/* roots are sorted by base: the highest end among roots [0, i] (a root that starts earlier can reach past a later one) */
static u32 *g_reach;
static void reach_init(void)
{
    if (g_reach) return;
    g_reach = malloc((nat_nroots ? nat_nroots : 1) * sizeof *g_reach);
    u32 hi = 0;
    for (unsigned i = 0; i < nat_nroots; i++) {
        const NatRoot *r = &nat_roots[i];
        u32 end = r->count ? KSEG_PHYS(r->n64_base) + (r->count - 1) * r->n64_stride + root_elem_size(r) : 0;
        if (end > hi) hi = end;
        g_reach[i] = hi;
    }
}
/* the first root whose base is above phys */
static unsigned roots_above(u32 phys)
{
    unsigned lo = 0, hi = nat_nroots;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (KSEG_PHYS(nat_roots[mid].n64_base) <= phys) lo = mid + 1; else hi = mid;
    }
    return lo;
}

/* the native home of the member element of record `st` that starts `off` bytes into it; offset 0 is the record itself */
static void *member_home(const NatStruct *st, u32 off, u8 *elem)
{
    if (off == 0) return elem;
    const NatMember *m = &nat_members[st->first];
    for (u32 i = 0; i < st->nmem; i++, m++) {
        if (m->kind == NAT_BYTES) { if (off == m->n64_off) return elem + m->native_off; continue; }
        if (off < m->n64_off || (off - m->n64_off) % m->es) continue;
        u32 k = (off - m->n64_off) / m->es;
        if (k >= m->count) continue;
        void *p = elem + m->native_off + (size_t)k * native_elem_size(m);
        return p == (void *)elem ? NULL : p;     /* a member at native offset 0 but N64 offset k: the record's own address names the record */
    }
    return NULL;
}

/* the native place a pointer word of the image names: the root element or member that starts at that address */
static void *place_of(u32 word)
{
    if (word == 0) return NULL;
    if (word == 0xFFFFFFFFu) return NAT_PTR_NONE;
    u32 phys = KSEG_PHYS(word);
    for (unsigned i = roots_above(phys); i-- > 0;) {
        if (g_reach[i] <= phys) break;
        const NatRoot *r = &nat_roots[i];
        u32 base = KSEG_PHYS(r->n64_base), idx = (phys - base) / r->n64_stride, off = (phys - base) - idx * r->n64_stride;
        if (idx >= r->count || off >= root_elem_size(r)) continue;
        u8 *elem = (u8 *)r->ptr + (size_t)idx * r->native_stride;
        void *p = r->sid < 0 ? (off == 0 ? elem : NULL) : member_home(&nat_structs[r->sid], off, elem);
        if (p) return p;
    }
    return NULL;
}

static u32 g_unplaced;          /* pointer words of the last section that name no place of the model (nat_data_section_unplaced) */
u32 nat_data_section_unplaced(void) { return g_unplaced; }

static void *pointer_value(u8 kind, int fn, u32 word)
{
    if ((fn & NAT_MEMBER_INDEX) && (word < NAT_INDEX_WORDS || word == 0xFFFFFFFFu))
        return (void *)(intptr_t)(s32)word;                    /* the index of an index union */
    if ((kind == NAT_FN || (fn & NAT_MEMBER_FN)) && word != 0) {
        NatAnyFn f = nat_callback_of(word);
        if (f) { void *p; memcpy(&p, &f, sizeof p); return p; }
    }
    void *p = place_of(word);
    if (p == NULL && (fn & NAT_MEMBER_VALUE)) return (void *)(uintptr_t)word;   /* a value / record union holding a value */
    if (p == NULL && word != 0) g_unplaced++;
    return p;
}

static void put_scalar(u8 width, const u8 *src, u8 *dst)
{
    switch (width) {
    case 1: *dst = *src; break;
    case 2: { u16 v = (u16)(src[0] << 8 | src[1]); memcpy(dst, &v, 2); break; }
    case 4: { u32 v = be_word(src); memcpy(dst, &v, 4); break; }
    default: { u64 v = (u64)be_word(src) << 32 | be_word(src + 4); memcpy(dst, &v, 8); break; }
    }
}

/* one value of `width` bytes at image address `at` that lies in the section [lo, hi) */
static void put_value(u8 kind, int fn, u8 width, u32 at, u32 lo, u32 hi, const u8 *bytes, u8 *dst)
{
    if (at < lo || at + width > hi) return;
    const u8 *src = bytes + (at - lo);
    if (ptr_kind(kind)) {
        void *p = pointer_value(kind, fn, be_word(src));
        memcpy(dst, &p, sizeof p);
    } else put_scalar(width, src, dst);
}

static void load_record(s32 sid, u32 at, u8 *elem, u32 lo, u32 hi, const u8 *bytes)
{
    const NatStruct *st = &nat_structs[sid];
    const NatMember *m = &nat_members[st->first];
    for (u32 i = 0; i < st->nmem; i++, m++) {
        u32 start = at + m->n64_off;
        u8 *home = elem + m->native_off;
        if (m->kind == NAT_BYTES) {
            u32 a = start > lo ? start : lo, b = start + m->count < hi ? start + m->count : hi;
            if (a < b) memcpy(home + (a - start), bytes + (a - lo), b - a);
            continue;
        }
        for (u32 k = 0; k < m->count; k++)
            put_value(m->kind, m->fn, m->width, start + k * m->es, lo, hi, bytes, home + (size_t)k * native_elem_size(m));
    }
}

/* power-on: the console memory holds zeros before the IPL3 copies the boot segment, so every root starts as zeros (NULL pointers) */
void nat_roots_power_on(void)
{
    for (unsigned i = 0; i < nat_nroots; i++) {
        const NatRoot *r = &nat_roots[i];
        memset(r->ptr, 0, (size_t)r->count * r->native_stride);
    }
}

/* the bytes [lo, hi) of the image into every root element and member that lies in them */
static void load_range(u32 lo, u32 hi, const u8 *bytes, u32 origin)   /* origin: the section's address in the original (its link address) */
{
    reach_init();
    g_unplaced = 0;
    if (hi <= lo) return;
    for (unsigned i = roots_above(hi - 1); i-- > 0;) {
        if (g_reach[i] <= lo) break;
        const NatRoot *r = &nat_roots[i];
        u32 base = KSEG_PHYS(r->n64_base), w = root_elem_size(r);
        u32 first = base >= lo ? 0 : (lo - base) / r->n64_stride;
        for (u32 e = first; e < r->count; e++) {
            u32 at = base + e * r->n64_stride;
            if (at >= hi) break;
            if (at + w <= lo) continue;
            u8 *elem = (u8 *)r->ptr + (size_t)e * r->native_stride;
            if (r->sid >= 0) load_record(r->sid, at, elem, lo, hi, bytes);
            else put_value(r->kind, 0, r->width, at, lo, hi, bytes, elem);
        }
    }
    nat_heap_arena_fill(origin, bytes, hi - lo);   /* the bytes of the range a heap holds (an overlay in the overlay region): its arena */
}

void (*nat_section_hook)(u32 vram, const u8 *bytes, u32 n);

void nat_load_data_section(const GcResEntry *section, const u8 *bytes, u32 n)
{
    u32 lo = KSEG_PHYS(section->vram);
    load_range(lo, lo + n, bytes, section->vram);
    nat_loose_bytes_load(section->vram, bytes, n);   /* what an index past a native array reads where the model has no member (nat_overrun.h) */
    if (nat_section_hook != NULL) nat_section_hook(section->vram, bytes, n);
}

/* a code section of a loaded image: the original zeroes its range before the code arrives (the code is not shipped), so the model's storage that
 * lies there (an overlay region's records, heap bytes) reads zeros */
void nat_clear_code_section(const GcResEntry *section)
{
    u8 *zeros = calloc(section->size ? section->size : 1, 1);
    u32 lo = KSEG_PHYS(section->vram);
    load_range(lo, lo + section->size, zeros, section->vram);
    free(zeros);
    nat_loose_bytes_load(section->vram, NULL, section->size);
    if (nat_section_hook != NULL) nat_section_hook(section->vram, NULL, section->size);
}

/* The decoder's output word of a code image (inflate_rom): the original leaves it at image->vram + offset, a place in the image's code bytes, which
 * the game does not hold. The place is a position in a byte run of the image's size (one per image, offset = size included), what the harness maps
 * to the image's range for export (nat_code_image_hook). */
void (*nat_code_image_hook)(const GcResEntry *image, void *places, u32 size);
#define CODE_IMAGES_MAX 8
static struct { const GcResEntry *image; u8 *places; } g_code_places[CODE_IMAGES_MAX];
void *nat_code_image_place(const GcResEntry *image, u32 offset)
{
    unsigned i;
    for (i = 0; i < CODE_IMAGES_MAX && g_code_places[i].image != NULL && g_code_places[i].image != image; i++) {}
    if (i == CODE_IMAGES_MAX) pp_fault("nat_code_image_place: more code images than the table holds", image->rom);
    if (g_code_places[i].image == NULL) {
        g_code_places[i].image = image;
        g_code_places[i].places = calloc(image->size + 1, 1);
        if (nat_code_image_hook != NULL) nat_code_image_hook(image, g_code_places[i].places, image->size + 1);
    }
    if (offset > image->size) pp_fault("nat_code_image_place: offset past the image", offset);
    return g_code_places[i].places + offset;
}
