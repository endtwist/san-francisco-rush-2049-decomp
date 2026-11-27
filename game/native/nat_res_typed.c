/*
 * nat_res_typed.c -- the typed loader objects of an OBJS resource slot (nat_res_typed.h).
 */
#include <stdlib.h>
#include <string.h>
#include "native/nat_res_typed.h"
#include "native/nat_res.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_pak_image.h"
#include "native/nat_ghost.h"
#include "native/nat_gbi.h"

#define TYPED_SLOTS 64      /* the resource slot table */
#define TYPED_HOSTS 8
#define MODEL_N64 88u
#define TEX_N64 36u
#define PAL_N64 24u

typedef struct TypedSlot {
    NlRes *res;
    u8 *bytes;                      /* a byte resource (nat_res_bytes_attach): the decoded file, the home of the block's bytes */
    u32 base;                       /* the block's address the objects were made at */
    u32 size;                       /* bytes of the file */
    void *host[TYPED_HOSTS];        /* the registrations to undo */
    int nhost;
} TypedSlot;

static TypedSlot typed[TYPED_SLOTS];
static int hook_added;

/* The loader objects of a dropped slot are not freed at once: scene node records, scene arrays and the callers' typed pointers made from them (the textures a node points at) may still
 * hold host pointers into them until the game has replaced those nodes. The oldest of the last QUARANTINE dropped resources is freed when a new one is dropped. */
#define QUARANTINE 16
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

/* the same for the buffers of dropped byte resources: a sequence the sound code still plays holds pointers into the song it started */
static u8 *bytes_quarantine[QUARANTINE];
static int bytes_quarantine_head;

static void bytes_quarantine_put(u8 *bytes)
{
    if (bytes == NULL) {
        return;
    }
    free(bytes_quarantine[bytes_quarantine_head]);
    bytes_quarantine[bytes_quarantine_head] = bytes;
    bytes_quarantine_head = (bytes_quarantine_head + 1) % QUARANTINE;
}

static void reg(TypedSlot *t, u32 n64, u32 size, void *host, u32 host_size, u32 elem_n64, u32 elem_host, const char *what)
{
    if (host == NULL || size == 0 || n64 == 0 || t->nhost == TYPED_HOSTS) {
        return;
    }
    nat_foreign_add(n64, size, host, host_size, elem_n64, elem_host, what);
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

        for (i = 0; i < t->nhost; i++) {
            nat_foreign_remove(t->host[i]);
        }
        if (own_models) {
            model_tabs[slot].ptr = (NlModel *)nat_map_host(models);
        }
        if (own_textures) {
            texture_tabs[slot].first = (NlTexture *)nat_map_host(textures);
        }
        if (own_palettes) {
            palette_tabs[slot].pal = (NlPalette *)nat_map_host(palettes);
        }
    }
    if (t->bytes != NULL) {
        nat_foreign_remove(t->bytes);
    }
    quarantine_put(t->res);
    bytes_quarantine_put(t->bytes);
    memset(t, 0, sizeof *t);
}

/* the objects made at an address inside [addr, addr + size) go (the heap's free hook names a block by its address) */
static void forget_range(u32 addr, u32 size)
{
    int i;

    for (i = 0; i < TYPED_SLOTS; i++) {
        TypedSlot *t = &typed[i];

        if ((t->res != NULL || t->bytes != NULL) && t->base < addr + size && addr < t->base + t->size) {
            nat_res_typed_drop(i);
        }
    }
}

void nat_res_typed_forget(const void *block, u32 size)
{
    if (block != NULL) {
        forget_range(nat_map_n64(block), size);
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
    u32 base = block != NULL ? nat_map_n64(block) : 0;       /* the loader relocates the resource's words to the block's place in the original's memory */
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
    forget_range(base, cap);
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
    t->base = base;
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
    u32 base = block != NULL ? nat_map_n64(block) : 0;
    TypedSlot *t;
    u8 *bytes;
    int n;

    if (slot < 0 || slot >= TYPED_SLOTS) {
        return NULL;
    }
    nat_res_typed_drop(slot);
    forget_range(base, cap);
    if (block == NULL || !nat_res_is_bytes(res_id) || cap == 0) {
        return NULL;
    }
    bytes = (u8 *)malloc(cap);
    if (bytes == NULL) {
        return NULL;
    }
    n = nat_res_decode(res_id, method, bytes, cap);
    if (n <= 0) {
        free(bytes);
        return NULL;
    }
    t = &typed[slot];
    t->bytes = bytes;
    t->base = base;
    t->size = (u32)n;
    /* the file's bytes in their on-disk (big-endian) order: an address of the block reads and writes them here (a byte-holding entry), and a pointer into
     * the buffer maps back to its address */
    nat_foreign_add(base, (u32)n, bytes, (u32)n, 0, 0, "byte resource");
    if (!hook_added) {
        nat_heap_free_hook_add(forget_range);
        hook_added = 1;
    }
    return bytes;
}

const u8 *nat_res_bytes_adopt(int slot, u32 base, const u8 *bytes, u32 size)
{
    TypedSlot *t;
    u8 *copy;

    if (slot < 0 || slot >= TYPED_SLOTS || base == 0 || size == 0) {
        return NULL;
    }
    nat_res_typed_drop(slot);
    forget_range(base, size);
    copy = (u8 *)malloc(size);
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, bytes, size);
    t = &typed[slot];
    t->bytes = copy;
    t->base = base;
    t->size = size;
    nat_foreign_add(base, size, copy, size, 0, 0, "byte resource");
    if (!hook_added) {
        nat_heap_free_hook_add(forget_range);
        hook_added = 1;
    }
    return copy;
}

const u8 *nat_res_bytes(int slot)
{
    return slot >= 0 && slot < TYPED_SLOTS ? typed[slot].bytes : NULL;
}

/* ---- bytes of a heap payload that native code reads and writes in place (the dirty bitmap of a note image, the deflated stream of a ghost block)
 *
 * In the running game such bytes are the memory's own bytes (the residue: no member or record holds them). In a test state (no live memory view) they are a
 * byte run of their own at their position, made from the state's bytes the first time they are asked for; the export writes the run back
 * (nat_export_foreign) and the heap's release of the payload ends it. */
#define PAYLOAD_RUNS 32     /* runs alive at one time: the bitmaps of the 16 note images, the streams of the ghost blocks */

typedef struct PayloadRun {
    u32 at;                 /* the run's position in the heap (0: a free entry) */
    u32 bytes;
    u8 *data;
} PayloadRun;

static PayloadRun payload_runs[PAYLOAD_RUNS];
static int payload_hook_added;

/* the heap releases [addr, addr + size): the runs that start in it go with the payload */
static void payload_runs_forget(u32 addr, u32 size)
{
    int i;

    for (i = 0; i < PAYLOAD_RUNS; i++) {
        PayloadRun *r = &payload_runs[i];

        if (r->at != 0 && r->at >= addr && r->at - addr < size) {
            nat_foreign_remove(r->data);
            free(r->data);
            memset(r, 0, sizeof *r);
        }
    }
}

static u8 *payload_bytes_in_place(u32 at, u32 bytes, const char *what)
{
    u8 *data;
    int i;
    int free_run = -1;

    if (nat_is_attached() && (data = nat_residue(at, bytes)) != NULL) {
        return data;
    }
    for (i = 0; i < PAYLOAD_RUNS; i++) {
        if (payload_runs[i].at == at && payload_runs[i].bytes >= bytes && nat_foreign_host(at) == payload_runs[i].data) {
            return payload_runs[i].data;
        }
    }
    payload_runs_forget(at, 1);     /* a run of an earlier state, or a shorter one, at the same position */
    for (i = 0; i < PAYLOAD_RUNS && free_run < 0; i++) {
        if (payload_runs[i].at == 0) {
            free_run = i;
        }
    }
    if (free_run < 0) {
        pp_fault("payload bytes in place: too many runs", at);
    }
    data = (u8 *)malloc(bytes ? bytes : 1);
    if (bytes != 0) {
        NatWin w;

        memcpy(data, nat_win_open(&w, at, bytes), bytes);
        nat_win_close(&w);
    }
    payload_runs[free_run].at = at;
    payload_runs[free_run].bytes = bytes;
    payload_runs[free_run].data = data;
    nat_foreign_add(at, bytes, data, bytes, 0, 0, what);
    if (!payload_hook_added) {
        nat_heap_free_hook_add(payload_runs_forget);
        payload_hook_added = 1;
    }
    return data;
}

/* ---- the image of a Controller Pak note (nat_pak_image.h)
 *
 * The bytes of the image are the heap's: a record made over the payload holds its members, the rest of the payload is the memory's bytes. A range of the
 * image is read and written through that state at the payload's position (image_position: the one place the position is used). The dirty bitmap is
 * payload bytes the save code writes in place. */
static u32 image_position(const PakNote *note)
{
    if (note->image_handle == NULL || note->image_handle->payload == NULL) {
        pp_fault("pak note image: the note has no image", note->file);
    }
    return nat_map_n64(note->image_handle->payload);
}

u8 *pak_note_dirty_bitmap(PakNote *note)
{
    return payload_bytes_in_place(image_position(note) + note->length, NAT_AT(NAT_AT(paks, note->port).file_bitmap, note->file), "pak note dirty bitmap");
}

void pak_note_image_get(PakNote *note, u32 off, u8 *dst, u32 len)
{
    NatWin w;

    if (len != 0) {
        memcpy(dst, nat_win_open(&w, image_position(note) + off, len), len);
        nat_win_close(&w);
    }
}

void pak_note_image_put(PakNote *note, u32 off, const u8 *src, u32 len)
{
    NatWin w;

    if (len != 0) {
        memcpy(nat_win_open(&w, image_position(note) + off, len), src, len);
        nat_win_close(&w);
    }
}

/* a member of the record over the payload (a ProfileBlock: its native offsets are the file's), else of a record of the note's bytes that the state knows
 * at its position (the ghost block, a profile parsed from the image) */
u32 pak_note_image_offset(PakNote *note, const void *member)
{
    const u8 *base = (const u8 *)note->image_handle->payload;
    const u8 *m = (const u8 *)member;
    u32 off;

    if (base != NULL && m >= base && m < base + note->length) {
        return (u32)(m - base);
    }
    off = nat_map_n64(member) - image_position(note);
    if (off >= note->length) {
        pp_fault("pak note image: member outside the note's file bytes", off);
    }
    return off;
}

/* ---- the ghost block (nat_ghost.h): the 88-byte header record, then the deflated stream to the end of the heap block */
u8 *ghost_stream(GhostHeader *block)
{
    u32 size = nat_heap_block_size(block);

    if (size < GHOST_HEADER_BYTES) {
        pp_fault("ghost_stream: heap block shorter than a ghost header", size);
    }
    return payload_bytes_in_place(nat_map_n64(block) + GHOST_HEADER_BYTES, size - GHOST_HEADER_BYTES, "ghost stream");
}

/* ---- the bytes a display-list or RSP command word names (nat_gbi.h): a loaded display list, a vertex block, a palette, in place */
u8 *gfx_bytes_at(u32 word, u32 n)
{
    u8 *p;

    if (word == 0) {
        return NULL;
    }
    if (nat_is_attached() && (p = nat_residue(word, n)) != NULL) {
        return p;                       /* the memory's own bytes */
    }
    if ((p = (u8 *)nat_foreign_host(word)) != NULL) {
        return p;                       /* a byte run a loader registered (the image chunk, a display-list or vertex buffer) */
    }
    return payload_bytes_in_place(word, n, "gfx bytes");
}
