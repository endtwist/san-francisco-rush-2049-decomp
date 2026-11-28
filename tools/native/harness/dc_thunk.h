/*
 * dc_thunk.h -- argument marshalling of the generated entries of the differential harness (tools/native/dc_thunk.py).
 *
 * The harness starts a function by its own C symbol. Its recorded arguments are N64 values (PPArg): an address is a word of the emulated image, the
 * native function takes native pointers. The generated entry converts each argument by the declared parameter type with these helpers and calls the
 * symbol; nothing here is used by the game code.
 *
 *   dc_arg_struct   a pointer to a record the model knows (struct id of native/types.h): the object of a heap record type (nat_obj_at), the member
 *                   or element of a global block (nat_ptr) otherwise
 *   dc_want / dc_commit / dc_get   a pointer to numbers (u8 ... s64, f32, f64) or to pointers (an out parameter, a table of records): the native
 *                   member where one exists and the element is a word or wider, else a host copy of the words the recorded call touched from there
 *                   on, read through the address accessors (a word of the caller's frame is a cell, any other word the member or the image copy)
 *                   and written back element by element when the function changed it (dc_end)
 *   dc_arg_fn       a function pointer: the native function listed for the ROM code address (nat_callback_of)
 *   dc_ret_ptr      a returned pointer as the N64 address of the native object (nat_map_n64)
 */
#ifndef DC_THUNK_H
#define DC_THUNK_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "native/nat.h"
#include "native/nat_heap.h"       /* an argument that is an arena byte (dc_ptr_in_) */
#include "../tools/native/harness/nat_ser.h"
#include "runtime/pp_registry.h"   /* PPArg / PPRet / PPPortInfo: the entry records (they left pp_rt.h) */
#include "runtime/pp_shadow.h"     /* the shadow stacks (PP_SCRATCH_SIZE, pp_sp) */
#include "nat_thunk.h"
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

/* the span in bytes, from n64, that the recorded call touched within `limit` bytes (dc_main.c): the size of a host copy */
u32 dc_case_extent(u32 n64, u32 limit);
void dc_native_heap_arg(u32 n64);   /* dc_iface.h: the header words a Heap argument's arena needs */
void *dc_native_payload_arg(u32 n64);   /* dc_iface.h: the arena place of a block payload argument (NULL: none) */
void *dc_native_platform_block(u32 n64);   /* dc_iface.h: the native PIF block of a PIF block argument (NULL: none) */

#define DC_REQS 16
typedef struct { u32 n64, width, count, min; u8 kind; s32 sid; int mode; void *p; } DcReq;   /* mode: 0 NULL, 1 none (-1), 2 native pointer, 3 host copy */
typedef struct { u32 lo, hi; u32 width; u8 kind; u8 *buf, *orig; s32 sid; } DcWin;      /* [lo, hi): physical byte range; kind 0 numbers, 1 pointers */
static DcReq dc_req_[DC_REQS];
static DcWin dc_win_[DC_REQS];
static int dc_nreq_, dc_nwin_;

static u32 dc_phys_(u32 n64) { return n64 & 0x1FFFFFFFu; }

static void dc_free_(void)
{
    for (int i = 0; i < dc_nwin_; i++) { free(dc_win_[i].buf); free(dc_win_[i].orig); }
    dc_nwin_ = dc_nreq_ = 0;
}
/* work a dc-pre helper leaves for after the call (a host array it made over words of the image: the changed words go back, dc_end) */
#define DC_POSTS 8
static void (*dc_post_[DC_POSTS])(void);
static int dc_npost_;
static void dc_post_add(void (*fn)(void))
{
    if (dc_npost_ == DC_POSTS) pp_fault("dc_thunk: too many post steps", 0);
    dc_post_[dc_npost_++] = fn;
}
static void dc_begin(void) { dc_free_(); dc_npost_ = 0; }

/* the element of a global array of records of type sid that starts at w (a slot table: the record's first bytes are no member, so the address is no member
 * boundary of nat_map_host; the pointer names the element, as the game's own address lookups do), else NULL */
static void *dc_root_elem_(s32 sid, u32 w)
{
    u32 phys = dc_phys_(w);
    for (unsigned i = 0; i < nat_nroots; i++) {
        const NatRoot *r = &nat_roots[i];
        u32 base = dc_phys_(r->n64_base);
        if (r->sid == sid && r->n64_stride && phys >= base && (phys - base) % r->n64_stride == 0 && (phys - base) / r->n64_stride < r->count)
            return (u8 *)r->ptr + (size_t)((phys - base) / r->n64_stride) * r->native_stride;
    }
    return NULL;
}

/* the global block (root of the model) that covers physical address phys, or -1 */
static int dc_root_index_(u32 phys)
{
    for (unsigned i = 0; i < nat_nroots; i++) {
        const NatRoot *r = &nat_roots[i];
        u32 base = dc_phys_(r->n64_base);
        if (phys >= base && phys - base < r->count * r->n64_stride)
            return (int)i;
    }
    return -1;
}

/* the pointer a word of the image stands for: struct id `sid` (-1: none known) */
static void *dc_ptr_in_(s32 sid, u32 w)
{
    void *e;
    if (w == 0) return NULL;
    if (w == 0xFFFFFFFFu) return NAT_PTR_NONE;
    if (dc_phys_(w) >= GC_RDRAM_SIZE) return nat_cell(w);                       /* a frame word: its cell */
    if (sid >= 0 && (e = dc_root_elem_(sid, w)) != NULL) return e;
    if (sid >= 0 && nat_structs[sid].heap_size) return nat_obj_at(sid, w);
    {
        void *p = nat_map_host(w);

        /* a record of a type that only global blocks hold, at an address no block covers, bytes of a raw run included (a seed puts the profile handle in the heap): made as an object */
        if (sid >= 0 && (nat_is_token(p) || ((const u8 *)p >= nat_raw_store && (const u8 *)p < nat_raw_store + sizeof nat_raw_store)
                         || (nat_heap_is_place(p) && nat_heap_arena_place(p) == (u8 *)p))) return nat_obj_at(sid, w);   /* an arena byte too: the record there */
        return p;
    }
}

static u32 dc_ret_ptr(const void *p)
{
    if (p == NULL) return 0;
    if (p == NAT_PTR_NONE) return 0xFFFFFFFFu;
    return nat_map_n64(p);
}

/* A pointer argument that points at numbers (or at pointers): dc_want records it, dc_commit makes the host copies, dc_get gives the pointer.
 * A pointer to a native member (numbers of a word or wider, pointers) is used as it is. Any other pointer gets a host copy of the words the recorded call
 * touched from there on (at least `count` elements): one copy per run of overlapping arguments of the same element type, so two arguments that overlap
 * (an out vector that is also an input) see the same elements. */
/* 1 when the native pointer p holds the `count` elements at n64 one after the other, as the image has them (a member of a record is not an array of the
 * following members' type: the layout of the native record differs from the N64 one) */
static int dc_linear_(const void *p, u32 n64, u32 width, u32 count)
{
    const u8 *b = (const u8 *)p;
    for (u32 i = 0; i < count; i++) {
        u32 a = n64 + i * width;
        if (width == 4) { u32 v; memcpy(&v, b + 4 * i, 4); if (v != nt_rd32(a)) return 0; }
        else if (width == 2) { u16 v; memcpy(&v, b + 2 * i, 2); if (v != nt_rd16(a)) return 0; }
        else if (width == 1) { if (b[i] != nt_rd8(a)) return 0; }
        else { u64 v; memcpy(&v, b + 8 * i, 8); if (v != ((u64)nt_rd32(a) << 32 | nt_rd32(a + 4))) return 0; }
    }
    return 1;
}

static void dc_want(u32 n64, u32 width, u32 count, u8 kind, s32 sid)
{
    DcReq *q;
    u32 phys, end, ext;

    if (dc_nreq_ == DC_REQS) pp_fault("dc_thunk: too many pointer arguments", n64);
    q = &dc_req_[dc_nreq_++];
    q->n64 = n64; q->width = width; q->count = q->min = count ? count : 1; q->kind = kind; q->sid = sid; q->p = NULL;
    if (n64 == 0) { q->mode = 0; return; }
    if (n64 == 0xFFFFFFFFu) { q->mode = 1; return; }
    phys = dc_phys_(n64);
    end = phys >= GC_RDRAM_SIZE ? GC_RDRAM_SIZE + PP_SCRATCH_SIZE : GC_RDRAM_SIZE;
    /* a byte pointer is a pointer into resource data (a sound group, a song, a pool of records walked by offsets): the call may have touched words far from
     * the first one, so its copy reaches as far as the 256 KB window of dc_res_window (dc_audio.h); any other pointer 4 KB */
    ext = (dc_case_extent(n64, kind == 0 && width == 1 ? 0x40000u : 0x1000u) + width - 1) / width;
    if (ext > q->count) q->count = ext;
    if (phys + width > end) pp_fault("dc_thunk: pointer argument outside the image", n64);
    if (q->count > (end - phys) / width) q->count = (end - phys) / width;
    if (phys < GC_RDRAM_SIZE && (kind || width >= 4)) {
        void *p = nat_map_host(n64);
        if (!nat_is_token(p) && (kind || dc_linear_(p, n64, width, q->count))) { q->mode = 2; q->p = p; return; }
    }
    q->mode = 3;
}

/* a pointer into a host copy that the function (or a callee) stored in the state maps back to the N64 address of its element (nat_map_n64 asks the hook for
 * a pointer it does not know), so the export writes the address the original stored */
/* the bytes of a window that a pointer into it can name: a byte window stands for resource data, whose records the function addresses by offsets from the
 * first byte (a pointer it stores may point beyond the words the call touched): 256 KB, as the window of dc_res_window (dc_audio.h); any other window ends where its words end */
static u32 dc_reach_(const DcWin *w) { u32 n = w->hi - w->lo; return !w->kind && w->width == 1 && n < 0x40000u ? 0x40000u : n; }

static u32 dc_hook_(const void *p)
{
    for (int k = 0; k < dc_nwin_; k++) {
        const DcWin *w = &dc_win_[k];
        size_t es = w->kind ? sizeof(void *) : w->width, n = dc_reach_(w) / w->width;
        const u8 *b = (const u8 *)p;
        if (b >= w->buf && b < w->buf + n * es)
            return 0x80000000u | (w->lo + (u32)((size_t)(b - w->buf) / es) * w->width);
    }
    return 0xFFFFFFFFu;
}

static void dc_win_fill_(DcWin *w)
{
    u32 n = (w->hi - w->lo) / w->width, es = w->kind ? (u32)sizeof(void *) : w->width, base = 0x80000000u | w->lo;
    w->buf = (u8 *)calloc(dc_reach_(w) / w->width + 1, es);
    w->orig = (u8 *)calloc(n ? n : 1, es);
    for (u32 i = 0; i < n; i++) {
        u32 a = base + i * w->width;
        u8 *b = w->buf + (size_t)i * es;
        if (w->kind) {
            void *p = dc_ptr_in_(w->sid, nt_rd32(a));
            memcpy(b, &p, sizeof p);
        } else if (w->width == 8) {
            u64 v = (u64)nt_rd32(a) << 32 | nt_rd32(a + 4);
            memcpy(b, &v, 8);
        } else if (w->width == 4) {
            u32 v = nt_rd32(a); memcpy(b, &v, 4);
        } else if (w->width == 2) {
            u16 v = nt_rd16(a); memcpy(b, &v, 2);
        } else {
            b[0] = nt_rd8(a);
        }
    }
    memcpy(w->orig, w->buf, (size_t)n * es);
    /* a byte copy stands for the bytes at its address while the call runs: a command the function emits with its address (a palette's or an image's load,
     * gfx_address_of) names the original's address of the byte, as the address map does for the loaders' byte runs (nat_foreign_origin); dc_end removes it */
    if (!w->kind && w->width == 1) {
        /* a copy of the bytes of a global block (osContInit's bitpattern: one byte of the block `bitpattern`) stands for that block's bytes only: the
         * places past it are other blocks of the model (cont_status, which the call fills through its own pointer argument), not the copy's */
        int ri = dc_root_index_(w->lo);
        u32 run = n;

        if (ri >= 0) {
            u32 end = dc_phys_(nat_roots[ri].n64_base) + nat_roots[ri].count * nat_roots[ri].n64_stride;
            if (end - w->lo < run) run = end - w->lo;
        }
        nat_foreign_add(base, run, w->buf, run < n ? run : dc_reach_(w), 0, 0, "thunk");
    }
}

/* a pointer variable of the state whose address lies in a host copy points into the copy (dc_commit) */
static void dc_slot_to_window_(void **slot)
{
    u32 a;

    if (*slot == NULL || *slot == NAT_PTR_NONE)
        return;
    a = dc_phys_(nat_map_n64(*slot));
    for (int k = 0; k < dc_nwin_; k++) {
        const DcWin *w = &dc_win_[k];
        size_t es = w->kind ? sizeof(void *) : w->width;

        if (a >= w->lo && a < w->hi && (a - w->lo) % w->width == 0) {
            int ra = dc_root_index_(a);
            if (ra >= 0 && ra != dc_root_index_(w->lo))
                return;
            *slot = w->buf + (size_t)((a - w->lo) / w->width) * es;
            return;
        }
    }
}

static void dc_commit(void)
{
    /* the words the call touched after a pointer argument may belong to another argument of another element type (a frame holds locals of every
     * type side by side): a copy stops where such an argument starts */
    for (int i = 0; i < dc_nreq_; i++) {
        DcReq *q = &dc_req_[i];
        u32 lo, hi;
        if (q->mode != 3) continue;
        lo = dc_phys_(q->n64); hi = lo + q->count * q->width;
        for (int j = 0; j < dc_nreq_; j++) {
            DcReq *r = &dc_req_[j];
            u32 rl;
            if (j == i || r->mode != 3 || (r->kind == q->kind && r->width == q->width)) continue;
            rl = dc_phys_(r->n64);
            if (rl > lo && rl < hi) {
                u32 n = (rl - lo + q->width - 1) / q->width;
                q->count = n > q->min ? n : q->min;
                hi = lo + q->count * q->width;
            }
        }
    }
    for (int i = 0; i < dc_nreq_; i++) {
        DcReq *q = &dc_req_[i];
        u32 lo, hi;
        int k;
        if (q->mode != 3) continue;
        lo = dc_phys_(q->n64); hi = lo + q->count * q->width;
        for (k = 0; k < dc_nwin_; k++) {
            DcWin *w = &dc_win_[k];
            if (hi <= w->lo || lo >= w->hi) continue;
            if (w->kind != q->kind || w->width != q->width || (lo - w->lo) % q->width) pp_fault("dc_thunk: pointer arguments overlap with different element types", q->n64);
            if (lo < w->lo) w->lo = lo;
            if (hi > w->hi) w->hi = hi;
            break;
        }
        if (k == dc_nwin_) {
            DcWin *w = &dc_win_[dc_nwin_++];
            w->lo = lo; w->hi = hi; w->width = q->width; w->kind = q->kind; w->sid = q->sid; w->buf = w->orig = NULL;
        }
    }
    /* extending a window can make it reach another of the same kind: merge until none overlaps */
    for (int again = 1; again;) {
        again = 0;
        for (int a = 0; a < dc_nwin_ && !again; a++)
            for (int b = a + 1; b < dc_nwin_ && !again; b++) {
                DcWin *x = &dc_win_[a], *y = &dc_win_[b];
                if (y->hi <= x->lo || y->lo >= x->hi) continue;
                if (x->kind != y->kind || x->width != y->width || (y->lo - x->lo) % x->width) pp_fault("dc_thunk: pointer arguments overlap with different element types", 0x80000000u | x->lo);
                if (y->lo < x->lo) x->lo = y->lo;
                if (y->hi > x->hi) x->hi = y->hi;
                *y = dc_win_[--dc_nwin_];
                again = 1;
            }
    }
    for (int k = 0; k < dc_nwin_; k++) dc_win_fill_(&dc_win_[k]);
    nat_foreign_hook_add(dc_hook_);
    /* a pointer variable of the state that holds a token or a member for an address inside a host copy is the same object the argument is (the game keeps one object: a cached
     * image the function compares its argument with): the variable points into the copy. A byte copy reaches as far as the words the call touched (up to 256 KB),
     * so it can cover other global blocks too (the display list the call appends to, after a colour argument in the globals): a variable that points into a
     * global block other than the one the argument starts in points at that block's own object, not at the argument, and keeps it */
    for (unsigned r = 0; r < nat_nroots; r++) {
        const NatRoot *rt = &nat_roots[r];

        if (rt->sid >= 0) {
            /* the same for an untyped pointer member of a global record (a table entry that names resource bytes: sample_dir_table.records) */
            const NatStruct *st = &nat_structs[rt->sid];
            const NatMember *m = &nat_members[st->first];

            for (u32 mi = 0; mi < st->nmem; mi++, m++) {
                if (m->kind != NAT_PTR || m->target >= 0 || m->fn)
                    continue;
                for (u32 e = 0; e < rt->count; e++)
                    for (u32 k = 0; k < m->count; k++)
                        dc_slot_to_window_((void **)((u8 *)rt->ptr + (size_t)e * rt->native_stride + m->native_off + (size_t)k * sizeof(void *)));
            }
            continue;
        }
        if (rt->kind != NAT_PTR)
            continue;
        for (u32 e = 0; e < rt->count; e++)
            dc_slot_to_window_((void **)((u8 *)rt->ptr + (size_t)e * rt->native_stride));
    }
    if (getenv("DC_THUNK_TRACE")) {
        for (int i = 0; i < dc_nreq_; i++)
            fprintf(stderr, "dc_thunk: arg %d: 0x%08X width %u count %u kind %u mode %d\n", i, dc_req_[i].n64, dc_req_[i].width, dc_req_[i].count, dc_req_[i].kind, dc_req_[i].mode);
        for (int k = 0; k < dc_nwin_; k++)
            fprintf(stderr, "dc_thunk: copy 0x%08X..0x%08X width %u kind %u\n", 0x80000000u | dc_win_[k].lo, 0x80000000u | dc_win_[k].hi, dc_win_[k].width, dc_win_[k].kind);
    }
}

static void *dc_get(int i)
{
    DcReq *q = &dc_req_[i];
    u32 phys = dc_phys_(q->n64);
    switch (q->mode) {
    case 0: return NULL;
    case 1: return NAT_PTR_NONE;
    case 2: return q->p;
    }
    for (int k = 0; k < dc_nwin_; k++) {
        DcWin *w = &dc_win_[k];
        if (w->kind == q->kind && w->width == q->width && phys >= w->lo && phys < w->hi)
            return w->buf + (size_t)((phys - w->lo) / w->width) * (w->kind ? sizeof(void *) : w->width);
    }
    pp_fault("dc_thunk: no host copy for a pointer argument", q->n64);
    return NULL;
}

/* the host copies go back: an element the function changed is written to its words, an unchanged one is not touched */
static void dc_end(void)
{
    /* the byte runs of the call end first: the words a copy (or a post step) goes back to are the state's, not the copy's own bytes */
    for (int k = 0; k < dc_nwin_; k++)
        if (!dc_win_[k].kind && dc_win_[k].width == 1) nat_foreign_remove(dc_win_[k].buf);
    for (int i = 0; i < dc_npost_; i++) dc_post_[i]();
    dc_npost_ = 0;
    for (int k = 0; k < dc_nwin_; k++) {
        DcWin *m = &dc_win_[k];
        u32 es = m->kind ? (u32)sizeof(void *) : m->width, n = (m->hi - m->lo) / m->width;
        for (u32 i = 0; i < n; i++) {
            u32 a = 0x80000000u | (m->lo + i * m->width);
            const u8 *nb = m->buf + (size_t)i * es, *ob = m->orig + (size_t)i * es;
            if (!memcmp(nb, ob, es)) continue;
            if (m->kind) {
                void *p;
                memcpy(&p, nb, sizeof p);
                nt_wr32(a, dc_ret_ptr(p));
            } else if (m->width == 8) {
                u64 v; memcpy(&v, nb, 8);
                nt_wr32(a, (u32)(v >> 32)); nt_wr32(a + 4, (u32)v);
            } else if (m->width == 4) {
                u32 v; memcpy(&v, nb, 4); nt_wr32(a, v);
            } else if (m->width == 2) {
                u16 v; memcpy(&v, nb, 2); nt_wr16(a, v);
            } else {
                nt_wr8(a, nb[0]);
            }
        }
    }
    /* the copies stay until the next call (dc_begin): a pointer into one that the function stored in the state maps back to its N64 address when the
     * state is exported after the call (dc_hook_) */
}

static void *dc_arg_struct(s32 sid, u32 n64)
{
    if (n64 == 0) return NULL;
    if (n64 == 0xFFFFFFFFu) return NAT_PTR_NONE;
    /* a `void *` word below NAT_INDEX_WORDS is no address (no record lies in the first 64 KB, and an address is KSEG0): the small index of an id that holds a
     * record pointer or a row (NatIndexUnion: records_remove_owner's owner, as rank_ids holds it), passed as the integer itself */
    if (sid < 0 && n64 < NAT_INDEX_WORDS) return (void *)(uintptr_t)n64;
    if (sid < 0) {                                       /* a platform record of the libraries (a PIF block, osContGetReadData's pads in the caller's frame: dc_iface.h) */
        void *pb = dc_native_platform_block(n64);
        if (pb != NULL) return pb;
    }
    if (dc_phys_(n64) >= GC_RDRAM_SIZE && sid < 0) return NULL;       /* a `void *` of unknown record type: the function cannot read it, whatever number the case gives (an unused argument) */
    if (dc_phys_(n64) >= GC_RDRAM_SIZE + PP_SCRATCH_SIZE) return nat_map_host(n64);   /* a word that names no byte of the image or of the frame (a variant's wild pointer): an opaque token, as the reference gets the bare word */
    if (dc_phys_(n64) >= GC_RDRAM_SIZE) pp_fault("dc_thunk: a record in the caller's frame", n64);
    if (sid == NAT_SID_Heap) dc_native_heap_arg(n64);   /* a heap header: the words its arena needs (dc_iface.h) */
    if (sid < 0) {                                       /* the payload of a heap block whose header the case holds: the arena place (dc_iface.h) */
        void *pl = dc_native_payload_arg(n64);
        if (pl != NULL) return pl;
    }
    return dc_ptr_in_(sid, n64);
}

/* A pointer member of a record that the state import left as a token (the target is no member boundary of a global block and no heap object was made for it):
 * the member names the heap record of struct id `sid` at that address. A null, a none and a pointer that is already a native object stay as they are. */
static void dc_obj_member(void *member, s32 sid)
{
    void **m = (void **)member;
    u32 n64;
    if (*m == NULL || *m == NAT_PTR_NONE) return;
    n64 = nat_map_n64(*m);
    if (n64 == 0 || dc_phys_(n64) >= GC_RDRAM_SIZE) return;
    *m = nat_obj_at(sid, n64);
}

/* A pointer member that the state import left as a token although it names an element of a global array of records of type sid (a pool header's list heads: the
 * element's first bytes are the list links, no member boundary of nat_map_host): the member names the element, as the game's own address lookups do. Anything else
 * stays as it is. */
static void dc_root_member(void *member, s32 sid)
{
    void **m = (void **)member;
    void *e;
    if (*m == NULL || *m == NAT_PTR_NONE || !nat_is_token(*m)) return;
    e = dc_root_elem_(sid, nat_map_n64(*m));
    if (e != NULL) *m = e;
}

/* the same for a pointer member (at byte offset `off` of the native record) of the record that `rec` points to; a null or none `rec` is left alone */
static void dc_obj_member_in(void *rec, size_t off, s32 sid)
{
    if (rec == NULL || rec == NAT_PTR_NONE) return;
    dc_obj_member((u8 *)rec + off, sid);
}

/* A pointer member that the state import left empty although the case holds the pointer word: the member (byte offset `off` of the native record `rec`) is made
 * from the image word at `word_off` bytes into the record's N64 image, as the heap record of struct id `sid` */
static void dc_obj_member_word(void *rec, size_t off, u32 word_off, s32 sid)
{
    u32 w;
    if (rec == NULL || rec == NAT_PTR_NONE) return;
    w = nt_rd32(nat_map_n64(rec) + word_off);
    if (w == 0 || w == 0xFFFFFFFFu || dc_phys_(w) >= GC_RDRAM_SIZE) return;
    *(void **)((u8 *)rec + off) = nat_obj_at(sid, w);
}

static void *dc_arg_fn(u32 n64)
{
    return n64 ? (void *)nat_callback_of(n64) : NULL;
}

#endif
