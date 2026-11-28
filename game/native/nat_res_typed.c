/*
 * nat_res_typed.c -- the typed loader objects of an OBJS resource slot (nat_res_typed.h).
 */
#include <stdlib.h>
#include <string.h>
#include "native/nat_res_typed.h"
#include "native/nat_res.h"
#include "native/nat_bounds.h"
#include "native/nat_heap.h"
#include "native/nat_gfx3d.h"
#include "native/nat_pak_image.h"
#include "native/nat_ghost.h"
#include "native/nat_gbi.h"
#include "native/nat_kernel_view.h"

#define TYPED_SLOTS 64      /* the resource slot table */
#define TYPED_HOSTS 8
#define MODEL_N64 88u
#define TEX_N64 36u
#define PAL_N64 24u

typedef struct TypedSlot {
    NlRes *res;
    u8 *bytes;                      /* a byte resource (nat_res_bytes_attach): the block's bytes */
    u8 *block;                /* the heap payload the objects were made from (its first byte) */
    u32 size;                       /* bytes of the file */
    void *host[TYPED_HOSTS];        /* the registrations to undo */
    int nhost;
} TypedSlot;

static TypedSlot typed[TYPED_SLOTS];
void (*nat_res_typed_map_hook)(u32 origin, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what);
void (*nat_res_typed_unmap_hook)(const void *host);
static int hook_added;

/* The loader objects of a dropped slot are not freed at once: scene node records, scene arrays and the callers' typed pointers made from them (the textures a node points at) may still
 * hold host pointers into them until the game has replaced those nodes. The oldest of the last QUARANTINE dropped resources is freed when a new one is dropped. */
#define QUARANTINE 128
static NlRes *quarantine[QUARANTINE];
static int quarantine_head;

static void quarantine_put(NlRes *res)
{
    if (res == NULL) {
        return;
    }
    nl_res_free(quarantine[quarantine_head]);
    quarantine[quarantine_head] = res;
    quarantine_head = (quarantine_head + 1) % QUARANTINE;
}

static void reg(TypedSlot *t, u32 n64, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what)
{
    if (host == NULL || size == 0 || n64 == 0 || t->nhost == TYPED_HOSTS) {
        return;
    }
    if (nat_res_typed_map_hook != NULL)
        nat_res_typed_map_hook(n64, size, host, host_size, elem_n64, elem_host, what);
    t->host[t->nhost++] = host;
}

void nat_res_typed_drop(int slot)
{
    TypedSlot *t;
    int i;

    if (slot < 0 || slot >= TYPED_SLOTS) {
        return;
    }
    t = &typed[slot];
    if (t->res != NULL) {
        /* the tables of the slot name the loader's arrays; until the slot is fixed up again they name the bytes of the block (the address words the original left there) */
        const NlObjs *o = nl_res_objs(t->res);
        u32 models = nl_res_n64(t->res, o->models);
        u32 textures = nl_res_n64(t->res, o->textures);
        u32 palettes = nl_res_n64(t->res, o->palettes);
        int own_models = model_tabs[slot].ptr == o->models;
        int own_textures = texture_tabs[slot].first == o->textures;
        int own_palettes = palette_tabs[slot].pal == o->palettes;

        u8 *block = t->block;
        u32 origin = block != NULL ? heap_payload_origin(block) : 0;

        for (i = 0; i < t->nhost; i++) {
            if (nat_res_typed_unmap_hook != NULL)
                nat_res_typed_unmap_hook(t->host[i]);
        }
        /* the place in the block's bytes each table word names (its chunk's offset in the block) */
        if (own_models) {
            model_tabs[slot].ptr = block != NULL ? (NlModel *)(block + (models - origin)) : NULL;
        }
        if (own_textures) {
            texture_tabs[slot].first = block != NULL ? (NlTexture *)(block + (textures - origin)) : NULL;
        }
        if (own_palettes) {
            palette_tabs[slot].pal = block != NULL ? (NlPalette *)(block + (palettes - origin)) : NULL;
        }
    }
    quarantine_put(t->res);
    memset(t, 0, sizeof *t);
}

/* the payload [place, place + size) of a heap block is freed or loaded again: the slots made from bytes inside it go (the heap's free hook) */
static int overlaps(const u8 *a, u32 an, const u8 *b, u32 bn)
{
    return (uintptr_t)a < (uintptr_t)b + bn && (uintptr_t)b < (uintptr_t)a + an;
}

static void forget_range(void *place, u32 size)
{
    int i;

    for (i = 0; i < TYPED_SLOTS; i++) {
        TypedSlot *t = &typed[i];

        if ((t->res != NULL || t->bytes != NULL) && t->block != NULL && overlaps(t->block, t->size, (const u8 *)place, size)) {
            nat_res_typed_drop(i);
        }
    }
}

void nat_res_typed_forget(const void *block, u32 size)
{
    if (block != NULL) {
        forget_range(nat_heap_arena_place(block), size);
    }
}

void nat_res_typed_reset(void)
{
    int i;

    for (i = 0; i < TYPED_SLOTS; i++) {
        nat_res_typed_drop(i);
    }
}

const NlObjs *nat_res_typed_attach(int slot, int res_id, int method, void *block, u32 cap, u32 flags, int mirror, int first)
{
    u32 base = block != NULL ? heap_payload_origin(block) : 0;   /* the loader relocates the resource's words to the original's address of the block */
    TypedSlot *t;
    NlLoadParams p;
    NlRes *res;
    const NlObjs *o;
    const char *err = NULL;
    unsigned char *file;
    int n;

    if (slot < 0 || slot >= TYPED_SLOTS) {
        return NULL;
    }
    nat_res_typed_drop(slot);
    if (block != NULL)
        forget_range(nat_heap_arena_place(block), cap);
    if (block == NULL || nl_format_of_id(res_id) != NL_FMT_OBJS || cap == 0) {
        return NULL;
    }
    file = (unsigned char *)malloc(cap);
    if (file == NULL) {
        return NULL;
    }
    n = nat_res_decode(res_id, method, file, cap);
    if (n <= 0) {
        free(file);
        return NULL;
    }
    p.base = base;
    p.flags = flags;
    p.mirror = mirror;
    p.first = first;
    res = nl_res_load(res_id, file, (size_t)n, &p, &err);
    free(file);
    if (res == NULL) {
        pp_fault("nat_res_typed_attach: the resource does not load", (u32)res_id);
    }
    o = nl_res_objs(res);
    t = &typed[slot];
    t->res = res;
    t->block = nat_heap_arena_place(block);
    t->size = (u32)n;
    reg(t, nl_res_n64(res, o->models), (u32)o->nmodels * MODEL_N64, o->models, (u32)o->nmodels * (u32)sizeof(NlModel), MODEL_N64, (u32)sizeof(NlModel), "map");
    reg(t, nl_res_n64(res, o->textures), (u32)o->ntextures * TEX_N64, o->textures, (u32)o->ntextures * (u32)sizeof(NlTexture), TEX_N64, (u32)sizeof(NlTexture), "map");
    reg(t, nl_res_n64(res, o->palettes), (u32)o->npalettes * PAL_N64, o->palettes, (u32)o->npalettes * (u32)sizeof(NlPalette), PAL_N64, (u32)sizeof(NlPalette), "map");
    /* the texels and colours: the bytes the game draws into (AnimateTrackMap rasterises the track into its texture) and the display lists load. NlTexture.image and
     * NlPalette.colors point into this chunk, so the chunk is the one home of these bytes: an address of the image chunk reads and writes the chunk (a
     * byte-holding entry, not "map"), the copy of the block holds them no longer */
    reg(t, nl_res_n64(res, o->imag), o->imag_size, o->imag, o->imag_size, 0, 0, "image chunk");
    reg(t, nl_res_n64(res, o->txld), o->txld_size, o->txld, o->txld_size, 0, 0, "map");
    reg(t, nl_res_n64(res, o->objs), o->objs_size, o->objs, o->objs_size, 0, 0, "map");
    if (!hook_added) {
        nat_heap_free_hook_add(forget_range);
        hook_added = 1;
    }
    return o;
}

int nat_res_is_bytes(int res_id)
{
    return (res_id >= NAT_RES_LANG_FIRST && res_id < NAT_RES_LANG_FIRST + NAT_RES_LANGS) || (res_id >= NAT_RES_SOUND_GROUPS && res_id <= NAT_RES_SAMPLE_RECORDS) || (res_id >= NAT_RES_SONG_FIRST && res_id < NAT_RES_SONG_FIRST + NAT_RES_SONGS);
}

const u8 *nat_res_bytes_attach(int slot, int res_id, int method, void *block, u32 cap)
{
    TypedSlot *t;

    (void)method;
    if (slot < 0 || slot >= TYPED_SLOTS) {
        return NULL;
    }
    nat_res_typed_drop(slot);
    if (block != NULL)
        forget_range(nat_heap_arena_place(block), cap);
    if (block == NULL || !nat_res_is_bytes(res_id) || cap == 0) {
        return NULL;
    }
    /* res_load decoded the file into the block: the payload's bytes in the arena are the file's bytes in their on-disk (big-endian) order, the one home
     * the sound code and the language parse read and write */
    t = &typed[slot];
    t->bytes = nat_heap_arena_place(block);
    t->block = t->bytes;
    t->size = cap;
    if (!hook_added) {
        nat_heap_free_hook_add(forget_range);
        hook_added = 1;
    }
    return t->bytes;
}

const u8 *nat_res_bytes_adopt(int slot, void *block, const u8 *bytes, u32 size)
{
    TypedSlot *t;
    u8 *place;

    if (slot < 0 || slot >= TYPED_SLOTS || block == NULL || size == 0) {
        return NULL;
    }
    nat_res_typed_drop(slot);
    place = nat_heap_arena_place(block);
    forget_range(place, size);
    nat_heap_write(place, bytes, size);
    t = &typed[slot];
    t->bytes = place;
    t->block = place;
    t->size = size;
    if (!hook_added) {
        nat_heap_free_hook_add(forget_range);
        hook_added = 1;
    }
    return place;
}

const u8 *nat_res_bytes(int slot)
{
    return slot >= 0 && slot < TYPED_SLOTS ? typed[slot].bytes : NULL;
}

/* ---- the image of a Controller Pak note (nat_pak_image.h)
 *
 * The bytes of the image are the payload of the note's image block: a record made over the payload holds its members, the rest is the arena's bytes. A range
 * of the image is read and written at the payload's place (nat_heap_read / nat_heap_write keep the records over it current). The dirty bitmap follows the
 * file bytes in the same payload; the save code writes it in place. */
static u8 *image_place(const PakNote *note)
{
    if (note->image_handle == NULL || note->image_handle->payload == NULL) {
        pp_fault("pak note image: the note has no image", note->file);
    }
    return nat_heap_arena_place(note->image_handle->payload);
}

u8 *pak_note_dirty_bitmap(PakNote *note)
{
    (void)NAT_AT(NAT_AT(paks, note->port).file_bitmap, note->file);   /* the bound checks of the bitmap's size table */
    return image_place(note) + note->length;
}

void pak_note_image_get(PakNote *note, u32 off, u8 *dst, u32 len)
{
    if (len != 0) {
        nat_heap_read(image_place(note) + off, dst, len);
    }
}

void pak_note_image_put(PakNote *note, u32 off, const u8 *src, u32 len)
{
    if (len != 0) {
        nat_heap_write(image_place(note) + off, src, len);
    }
}

/* a member of the record over the payload (a ProfileBlock: its native offsets are the file's), else of a record of the note's bytes that the heap holds
 * over the same payload (the ghost block, a profile parsed from the image): its place in the arena less the image's */
u32 pak_note_image_offset(PakNote *note, const void *member)
{
    const u8 *base = (const u8 *)note->image_handle->payload;
    const u8 *m = (const u8 *)member;
    u32 off;

    if (base != NULL && m >= base && m < base + note->length) {
        return (u32)(m - base);
    }
    off = (u32)(nat_heap_arena_place(member) - image_place(note));
    if (off >= note->length) {
        pp_fault("pak note image: member outside the note's file bytes", off);
    }
    return off;
}

/* ---- the ghost block (nat_ghost.h): the 88-byte header record, then the deflated stream to the end of the heap block (arena bytes after the record) */
u8 *ghost_stream(GhostHeader *block)
{
    u32 size = nat_heap_block_size(block);

    if (size < GHOST_HEADER_BYTES) {
        pp_fault("ghost_stream: heap block shorter than a ghost header", size);
    }
    return nat_heap_arena_place(block) + GHOST_HEADER_BYTES;
}

/* ---- the display-list boundary (nat_gbi.h): the address word of a place and the place a word names, from typed origins
 *
 * The words of a display list and of an RSP task are addresses of the original's memory (the microcode and the renderer resolve them), so the word of a place
 * is the original's address of that place: a heap place (an arena byte or a record over a payload: heap_payload_origin), a place of the layout table (a root
 * element or member: nat_root_origin), an object of a loaded resource (the loader's own map: nl_res_n64), the output blocks of the frame (the two frame blocks
 * and the two vertex buffers, at their places in the boot segment's .bss), the RDP output size record a graphics task names (its place in the .bss), a run a
 * lane still registers (nat_foreign_origin), or a token (the word itself). */
#define FRAME_BLOCK_ORIGIN_A 0x800586D0u    /* origin: the boot segment's .bss, the command block of frame task 0 */
#define FRAME_BLOCK_ORIGIN_B 0x8006A090u    /* origin: the boot segment's .bss, the command block of frame task 1 */
#define VTX_BUFFER_ORIGIN 0x80161498u       /* origin: the vertex buffers of the two frames (51200 bytes each), above the game's data */
#define RDP_SIZE_ORIGIN 0x80084A50u         /* origin: the boot segment's .bss, the RDP output size record of the graphics tasks (frame_task_submit.c) */

static const struct { const void *host; u32 size; u32 origin; } frame_outputs[4] = {
    { &frame_dl[0], (u32)sizeof frame_dl[0], FRAME_BLOCK_ORIGIN_A },
    { &frame_dl[1], (u32)sizeof frame_dl[1], FRAME_BLOCK_ORIGIN_B },
    { vtx_buffer[0], (u32)sizeof vtx_buffer[0], VTX_BUFFER_ORIGIN },
    { vtx_buffer[1], (u32)sizeof vtx_buffer[1], VTX_BUFFER_ORIGIN + GFX3D_VTX_BYTES },
};

/* the heap that holds p (an arena byte or a member of a record over a payload) */
static int heap_holds(const void *p)
{
    unsigned i;
    const Heap *h;
    const NatHeapRecord *r;

    for (i = 0; (h = nat_heap_nth(i)) != NULL; i++)
        if ((const u8 *)p >= h->arena && (const u8 *)p < h->arena + nat_heap_end_pos(h))
            return 1;
    for (i = 0; (r = nat_heap_record_nth(i)) != NULL; i++)
        if ((const u8 *)p >= (const u8 *)r->host && (const u8 *)p < (const u8 *)r->host + (size_t)(r->count ? r->count : 1) * nat_structs[r->sid].native_size)
            return 1;
    return 0;
}

int gfx_origin_of(const void *p, u32 *word)
{
    int i;

    if (p == NULL) {
        *word = 0;
        return 1;
    }
    if (nat_is_token(p)) {      /* a pointer whose word names no place of the state keeps the word (an unused model level's list word): the command carries it */
        *word = nat_token_word(p);
        return 1;
    }
    if (heap_holds(p)) {
        *word = heap_payload_origin(p);
        return 1;
    }
    if (nat_root_origin(p, word))
        return 1;
    for (i = 0; i < TYPED_SLOTS; i++)
        if (typed[i].res != NULL && (*word = nl_res_n64(typed[i].res, p)) != 0)
            return 1;
    /* a dropped slot's objects (quarantine): a pointer the game still holds into them is the address the original's word keeps, the place the
     * resource had (a blit's texture after the bank it came from was replaced) */
    for (i = 0; i < QUARANTINE; i++)
        if (quarantine[i] != NULL && (*word = nl_res_n64(quarantine[i], p)) != 0)
            return 1;
    for (i = 0; i < 4; i++) {
        const u8 *lo = (const u8 *)frame_outputs[i].host;

        if ((const u8 *)p >= lo && (const u8 *)p < lo + frame_outputs[i].size) {
            *word = frame_outputs[i].origin + (u32)((const u8 *)p - lo);
            return 1;
        }
    }
    if (p == frame_task_rdp_size_object()) {
        *word = RDP_SIZE_ORIGIN;
        return 1;
    }
    return nat_foreign_origin(p, word);
}

u32 gfx_address_of(const void *p)
{
    u32 word;

    if (!gfx_origin_of(p, &word))
        pp_fault("gfx_address_of: a place with no origin", 0);
    return word;
}

/* the plain byte objects of the loaded resources over [phys, phys + n) of the original's memory (a record array of a loader has its own layout: not written) */
void gfx_resource_bytes(u32 phys, u8 *dst, u32 n)
{
    int i, k;

    for (i = 0; i < TYPED_SLOTS; i++) {
        const NlAddrMap *m;

        if (typed[i].res == NULL)
            continue;
        m = nl_res_map(typed[i].res);
        for (k = 0; k < m->n; k++) {
            const NlMapEnt *e = &m->e[k];
            u32 lo = e->n64 & 0x1FFFFFFFu, size = e->size < e->host_size ? e->size : e->host_size;
            u32 a = phys > lo ? phys : lo, z = phys + n < lo + size ? phys + n : lo + size;

            if (e->elem_n64 != 0 || e->host == NULL || a >= z)
                continue;
            memcpy(dst + (a - phys), (const u8 *)e->host + (a - lo), z - a);
        }
    }
}

/* the active records over heap payloads (nat_heap.h views) that lie in [lo, lo + n) of the image: the game's records over a resource's bytes (a
 * venue's animation keys and placement scenes) hold what the game wrote there after the load */
static void heap_records_over(u8 *img, u32 size, u32 lo, u32 n)
{
    static u8 *tmp;
    static size_t tmp_size;
    const NatHeapRecord *r;
    unsigned i;

    for (i = 0; (r = nat_heap_record_nth(i)) != NULL; i++) {
        u32 rlo = (r->heap->origin + r->pos) & 0x1FFFFFFFu;
        u32 rn = r->count > 1 ? r->count * r->stride : (r->bytes ? r->bytes : nat_structs[r->sid].n64_size);

        if (!r->active || rlo < lo || rlo + rn > lo + n || rlo + rn > size)
            continue;
        if (rn > tmp_size) {
            tmp_size = rn;
            tmp = realloc(tmp, tmp_size);
            if (tmp == NULL) pp_fault("nat_res_typed_image: out of host memory", rn);
        }
        nat_heap_read(nat_heap_place(r->heap, r->pos), tmp, rn);
        memcpy(img + rlo, tmp, rn);
    }
}

/* a place a resource's record names outside the resources' objects (nl_outside_n64): its origin (a heap block, a frame block, a root) */
static u32 outside_word(const void *p)
{
    u32 word;

    return gfx_origin_of(p, &word) ? word : 0;
}

void nat_res_typed_image(u8 *img, u32 size)
{
    static u8 *buf;
    static size_t cap;
    int i;

    nl_outside_n64 = outside_word;

    for (i = 0; i < TYPED_SLOTS; i++) {
        const TypedSlot *t = &typed[i];
        size_t n = t->res != NULL ? nl_res_file_size(t->res) : 0;
        u32 at;

        if (n == 0 || t->block == NULL)
            continue;
        if (n > cap) {
            cap = n;
            buf = realloc(buf, cap);
            if (buf == NULL) pp_fault("nat_res_typed_image: out of host memory", (u32)n);
        }
        at = heap_payload_origin(t->block) & 0x1FFFFFFFu;
        if (nl_res_serialize(t->res, buf, n) != n || at >= size)
            continue;
        memcpy(img + at, buf, n < size - at ? n : size - at);
        heap_records_over(img, size, at, (u32)n);
    }
}

void *gfx_object_at(u32 word)
{
    unsigned k;
    int i;
    const Heap *h;
    void *p;

    if (word == 0)
        return NULL;
    for (k = 0; (h = nat_heap_nth(k)) != NULL; k++)
        if (word >= h->origin && word - h->origin < nat_heap_end_pos(h))
            return nat_heap_place((Heap *)h, word - h->origin);
    for (i = 0; i < TYPED_SLOTS; i++)
        if (typed[i].res != NULL && (p = nl_map_host(nl_res_map(typed[i].res), word)) != NULL)
            return p;
    for (i = 0; i < 4; i++)
        if (word >= frame_outputs[i].origin && word - frame_outputs[i].origin < frame_outputs[i].size)
            return (u8 *)frame_outputs[i].host + (word - frame_outputs[i].origin);
    if (word == RDP_SIZE_ORIGIN)
        return (void *)frame_task_rdp_size_object();
    if ((p = nat_root_place(word)) != NULL)
        return p;
    return nat_foreign_host(word);
}

/* the `n` bytes a command word names, in place: the place the word names (a display list, a vertex block or a palette is a byte run of the place) */
u8 *gfx_bytes_at(u32 word, u32 n)
{
    (void)n;
    return (u8 *)gfx_object_at(word);
}
