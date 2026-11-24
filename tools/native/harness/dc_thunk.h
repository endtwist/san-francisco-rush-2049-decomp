/*
 * dc_thunk.h -- argument marshalling of the generated entries of the differential harness (tools/native/dc_thunk.py).
 *
 * The harness starts a function by its own C symbol. Its recorded arguments are N64 values (PPArg): an address is a word of the emulated image, the
 * native function takes native pointers. The generated entry converts each argument by the declared parameter type with these helpers and calls the
 * symbol; nothing here is used by the game code.
 *
 *   dc_arg_struct   a pointer to a record the model knows (struct id of native/types.h): the object of a heap record type (nat_obj_at), the member
 *                   or element of a global block (nat_ptr) otherwise
 *   dc_arg_scalar   a pointer to numbers (u8 ... s64, f32, f64): a pointer to the native member where one exists and the element is a word or
 *                   wider, else a host copy of `count` elements, read through the address accessors (a word of the caller's frame is a cell, any
 *                   other word the member or the image copy) and written back element by element when the function changed it (dc_end)
 *   dc_arg_ptrs     a pointer to pointers (an out parameter, a table of records): the same, the elements converted as pointers
 *   dc_arg_fn       a function pointer: the native function listed for the ROM code address (nat_callback_of)
 *   dc_ret_ptr      a returned pointer as the N64 address of the native object (nat_map_n64)
 */
#ifndef DC_THUNK_H
#define DC_THUNK_H
#include <stdlib.h>
#include <string.h>
#include "native/nat.h"
#include "native/nat_thunk.h"

#define DC_MIRRORS 32
typedef struct { u32 n64; u32 width, count; u8 kind; u8 *buf, *orig; s32 sid; } DcMirror;   /* kind: 0 numbers, 1 pointers */
static DcMirror dc_mir_[DC_MIRRORS];
static int dc_nmir_;

static void dc_begin(void)
{
    for (int i = 0; i < dc_nmir_; i++) { free(dc_mir_[i].buf); free(dc_mir_[i].orig); }
    dc_nmir_ = 0;
}

static u32 dc_phys_(u32 n64) { return n64 & 0x1FFFFFFFu; }

/* the pointer a word of the image stands for: struct id `sid` (-1: none known) */
static void *dc_ptr_in_(s32 sid, u32 w)
{
    if (w == 0) return NULL;
    if (w == 0xFFFFFFFFu) return NAT_PTR_NONE;
    if (dc_phys_(w) >= GC_RDRAM_SIZE) return nat_cell(w);                       /* a frame word: its cell */
    if (sid >= 0 && nat_structs[sid].heap_size) return nat_obj_at(sid, w);
    return nat_map_host(w);
}

static u32 dc_ret_ptr(const void *p)
{
    if (p == NULL) return 0;
    if (p == NAT_PTR_NONE) return 0xFFFFFFFFu;
    return nat_map_n64(p);
}

static void *dc_mirror_(u32 n64, u32 width, u32 count, u8 kind, s32 sid)
{
    u32 phys = dc_phys_(n64), end = phys >= GC_RDRAM_SIZE ? GC_RDRAM_SIZE + PP_SCRATCH_SIZE : GC_RDRAM_SIZE;
    u32 es = kind ? (u32)sizeof(void *) : width;
    DcMirror *m;
    u8 *b;

    if (phys + width > end) pp_fault("dc_thunk: pointer argument outside the image", n64);
    if (count > (end - phys) / width) count = (end - phys) / width;
    if (dc_nmir_ == DC_MIRRORS) pp_fault("dc_thunk: too many pointer arguments", n64);
    m = &dc_mir_[dc_nmir_++];
    m->n64 = n64; m->width = width; m->count = count; m->kind = kind; m->sid = sid;
    m->buf = (u8 *)calloc(count ? count : 1, es);
    m->orig = (u8 *)calloc(count ? count : 1, es);
    b = m->buf;
    for (u32 i = 0; i < count; i++) {
        u32 a = n64 + i * width;
        if (kind) {
            void *p = dc_ptr_in_(sid, nt_rd32(a));
            memcpy(b + i * es, &p, sizeof p);
        } else if (width == 8) {
            u64 v = (u64)nt_rd32(a) << 32 | nt_rd32(a + 4);
            memcpy(b + i * es, &v, 8);
        } else if (width == 4) {
            u32 v = nt_rd32(a); memcpy(b + i * es, &v, 4);
        } else if (width == 2) {
            u16 v = nt_rd16(a); memcpy(b + i * es, &v, 2);
        } else {
            b[i] = nt_rd8(a);
        }
    }
    memcpy(m->orig, m->buf, (size_t)count * es);
    return m->buf;
}

/* the host copies go back: an element the function changed is written to its words, an unchanged one is not touched */
static void dc_end(void)
{
    for (int k = 0; k < dc_nmir_; k++) {
        DcMirror *m = &dc_mir_[k];
        u32 es = m->kind ? (u32)sizeof(void *) : m->width;
        for (u32 i = 0; i < m->count; i++) {
            u32 a = m->n64 + i * m->width;
            const u8 *nb = m->buf + i * es, *ob = m->orig + i * es;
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
    dc_begin();
}

static void *dc_arg_struct(s32 sid, u32 n64)
{
    if (n64 == 0) return NULL;
    if (n64 == 0xFFFFFFFFu) return NAT_PTR_NONE;
    if (dc_phys_(n64) >= GC_RDRAM_SIZE) pp_fault("dc_thunk: a record in the caller's frame", n64);
    return dc_ptr_in_(sid, n64);
}

static void *dc_arg_scalar(u32 n64, u32 width, u32 count)
{
    if (n64 == 0) return NULL;
    if (n64 == 0xFFFFFFFFu) return NAT_PTR_NONE;
    if (dc_phys_(n64) < GC_RDRAM_SIZE && width >= 4) {
        void *p = nat_map_host(n64);
        if (!nat_is_token(p)) return p;
    }
    return dc_mirror_(n64, width, count, 0, -1);
}

static void *dc_arg_ptrs(u32 n64, s32 sid, u32 count)
{
    if (n64 == 0) return NULL;
    if (n64 == 0xFFFFFFFFu) return NAT_PTR_NONE;
    if (dc_phys_(n64) < GC_RDRAM_SIZE) {
        void *p = nat_map_host(n64);
        if (!nat_is_token(p)) return p;
    }
    return dc_mirror_(n64, 4, count, 1, sid);
}

static void *dc_arg_fn(u32 n64)
{
    return n64 ? (void *)nat_callback_of(n64) : NULL;
}

#endif
