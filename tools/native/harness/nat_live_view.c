/*
 * nat_live_view.c -- the live memory view of the native state, for the test and export programs (oracles, diffcheck, the G-ram adapter):
 * the half of the serializer that makes the native state the game's memory addressed by N64 address. The game links none of it.
 *
 *   stack cells        a word of the emulated stack (the shadow stack above RDRAM) that a thunk reaches by its address: nat_cell, nat_ptr, the
 *                      pseudo addresses of locals (nat_local_slot) and of host pointers that are no object (the pointer aliases of nat_map_n64)
 *   live view          nat_attach: the image is the residue (bytes no member or object holds); nat_mem_* read and write an address through the
 *                      member, object or run that holds it, else the residue; nat_attach_enable routes the core's accessors (gc_mem_ops) here
 *
 * native_ser.c reaches this half through nat_ser_live (native_ser_internal.h), which nat_scratch_import and nat_attach set.
 */
#include "native/nat.h"
#include "native_ser_internal.h"
#include "native/nat_res.h"
#include "native/nat_res_typed.h"
#include "native/nat_data_section.h"
#include "native/nat_gfx3d.h"
#include "native/types.h"
#include "../../../game/core/test/rdram_mirror.h"   /* GcMemOps / gc_mem_ops: the accessors the live view serves */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "dc_vtx_origin.h"

#define SCRATCH_BASE RDRAM_MAX
#define SCRATCH_SIZE 0x40000u
#define NAT_MAX_CELLS 1024

static u8 *g_scr;
static u8 *g_scr0;   /* the scratch image as imported: nat_scratch_export writes the stack words a callee patched since */
static struct { u32 phys; u32 v; u32 shadow; } g_cell[NAT_MAX_CELLS];     /* live mode: v is a write-back copy of the word, shadow what the memory held when it was last synchronised */
static u32 g_ncell;

static int cell_n64(const void *p, u32 *n64);
static u32 nat_alias_n64(const void *p);
static u32 nat_alias_peek(const void *p);
static u8 stack_byte(u32 pa);
static void own_mark(u32 phys, u32 len);
static int own_range(u32 pa, u32 len);
static u32 raw_r32(u32 a);
static void raw_w32(u32 a, u32 v);
/* nat_patch_words: a word of the emulated stack, in the copy of the scratch image and in its cell */
static void stack_word_set(u32 pa, u32 v)
{
    if (g_scr && pa + 4 <= RDRAM_MAX + SCRATCH_SIZE) pb32(g_scr + (pa - RDRAM_MAX), v);
    for (u32 k = 0; k < g_ncell; k++) if (g_cell[k].phys == pa) g_cell[k].v = v;
}
static const NatSerLive g_live_ops = { nat_mem_r32, nat_mem_w32, cell_n64, nat_alias_n64, nat_alias_peek, stack_byte, own_mark, own_range, stack_word_set };

/* ------------------------------------------------------------------------------------------------- stack cells */
/* The emulated stack (the shadow stack above RDRAM, physical 0x800000 ..) is no game state in the native design: frame slots become
 * locals. A function that the harness calls with a pointer into a caller's frame gets a cell for the word instead; cells are read
 * from the scratch image at first use and written back by nat_scratch_export. */

void nat_scratch_import(const u8 *scratch)
{
    if (!g_scr) g_scr = malloc(SCRATCH_SIZE);
    if (!g_scr0) g_scr0 = malloc(SCRATCH_SIZE);
    memcpy(g_scr, scratch, SCRATCH_SIZE);
    memcpy(g_scr0, scratch, SCRATCH_SIZE);
    g_ncell = 0;
    if (!nat_ser_live) nat_ser_live = &g_live_ops;
}

static int cell_n64(const void *p, u32 *n64)
{
    for (u32 i = 0; i < g_ncell; i++)
        if ((const void *)&g_cell[i].v == p) { *n64 = 0x80000000u | g_cell[i].phys; return 1; }
    return 0;
}

/* live mode: a cell is a write-back copy of one word of the emulated stack or of a local that a pseudo address names. A store through the pointer is noticed
 * (v differs from shadow) and goes to the memory when the word is next touched through nat_cell or an address accessor; a load refreshes it first. */
static void cell_sync(u32 i)
{
    if (g_cell[i].v != g_cell[i].shadow) { raw_w32(0x80000000u | g_cell[i].phys, g_cell[i].v); g_cell[i].shadow = g_cell[i].v; }
}
static void cells_sync_word(u32 pa)
{
    u32 w = pa & ~3u;
    for (u32 k = 0; k < g_ncell; k++) if (g_cell[k].phys == w) cell_sync(k);
}
static void cells_refresh_word(u32 pa)
{
    u32 w = pa & ~3u;
    for (u32 k = 0; k < g_ncell; k++) if (g_cell[k].phys == w) g_cell[k].v = g_cell[k].shadow = raw_r32(0x80000000u | w);
}

u32 *nat_cell(u32 n64)
{
    u32 pa = PHYS(n64);
    if (pa < SCRATCH_BASE || pa + 4 > SCRATCH_BASE + SCRATCH_SIZE + (nat_ser_attached ? 0x10000u : 0u) || (pa & 3)) pp_fault("nat_cell: not a word of the stack", n64);
    for (u32 i = 0; i < g_ncell; i++)
        if (g_cell[i].phys == pa) {
            if (nat_ser_attached) { cell_sync(i); g_cell[i].v = g_cell[i].shadow = raw_r32(0x80000000u | pa); }
            return &g_cell[i].v;
        }
    if (g_ncell == NAT_MAX_CELLS) {
        if (!nat_ser_attached) pp_fault("nat_cell: table full", n64);
        for (u32 i = 0; i < g_ncell; i++) cell_sync(i);      /* the oldest cells go: a pointer to one is not held across calls */
        memmove(&g_cell[0], &g_cell[NAT_MAX_CELLS / 2], (NAT_MAX_CELLS / 2) * sizeof g_cell[0]);
        g_ncell = NAT_MAX_CELLS / 2;
    }
    g_cell[g_ncell].phys = pa;
    g_cell[g_ncell].v = g_cell[g_ncell].shadow = nat_ser_attached ? raw_r32(0x80000000u | pa) : g_scr ? be32(g_scr + (pa - SCRATCH_BASE)) : 0;
    return &g_cell[g_ncell++].v;
}

/* Live mode: a host pointer that is no object of the native state (a local of a converted function, a buffer) handed to a callee that takes an N64 address gets a
 * pseudo address; the 256 bytes behind it are registered as a "local" run, so the callee's accessors reach the host memory (words and halfwords as host values).
 * The 16 most recent aliases are kept. */
#define ALIAS_N 16
#define ALIAS_BYTES 0x100u
static struct { const u8 *host; u32 n64; } g_alias[ALIAS_N];
static u32 g_alias_next;
/* peek mode (nat_map_peek): an alias already made answers its address, any other pointer 0 */
static u32 nat_alias_peek(const void *p)
{
    for (u32 i = 0; i < ALIAS_N; i++)
        if (g_alias[i].host && (const u8 *)p >= g_alias[i].host && (const u8 *)p < g_alias[i].host + ALIAS_BYTES) return g_alias[i].n64 + (u32)((const u8 *)p - g_alias[i].host);
    nat_ser_peek_misses++;
    return 0;
}
static u32 nat_alias_n64(const void *p)
{
    for (u32 i = 0; i < ALIAS_N; i++)
        if (g_alias[i].host && (const u8 *)p >= g_alias[i].host && (const u8 *)p < g_alias[i].host + ALIAS_BYTES) return g_alias[i].n64 + (u32)((const u8 *)p - g_alias[i].host);
    for (int tries = 0; tries <= ALIAS_N; tries++) {
        u32 n64 = 0;
        int ok = 0;
        for (u32 k = 0; k < 16; k++) {
            u32 a = 0x80840000u + 0x100u * k;
            if (nat_foreign_find(PHYS(a)) == NULL) { n64 = a; ok = 1; break; }
        }
        if (ok) {
            u32 i = g_alias_next++ % ALIAS_N;
            if (g_alias[i].host) nat_foreign_remove(g_alias[i].host);
            g_alias[i].host = p; g_alias[i].n64 = n64;
            nat_foreign_add(n64, ALIAS_BYTES, (void *)p, ALIAS_BYTES, 0, 0, "local");
            return n64;
        }
        {   /* every slot is taken: the oldest alias goes */
            u32 i = g_alias_next % ALIAS_N;
            if (g_alias[i].host) { nat_foreign_remove(g_alias[i].host); g_alias[i].host = NULL; }
            g_alias_next++;
        }
    }
    pp_fault("nat_map_n64: no pseudo address left", (u32)(uintptr_t)p);
    return 0;
}

u32 nat_local_slot(u32 size)
{
    static u32 next;
    for (int pass = 0; pass <= ALIAS_N; pass++) {
        for (u32 k = 0; k < 16; k++) {
            u32 n = (next + k) & 15u, a = (nat_ser_attached ? 0x80840000u : 0x8083F000u) + 0x100u * n;     /* live: above the scratch, where no thread stack is */
            if (nat_foreign_find(PHYS(a)) == NULL && (size <= 0x100u || n == 0)) { next = n + 1; return a; }
        }
        {   /* every slot is taken: the oldest pointer alias (nat_alias_n64, same range) goes; a live local never does */
            u32 i = g_alias_next % ALIAS_N;
            if (g_alias[i].host) { nat_foreign_remove(g_alias[i].host); g_alias[i].host = NULL; }
            g_alias_next++;
        }
    }
    for (u32 i = 0; i < nat_foreign_nruns; i++) {      /* what holds the slots */
        const NatForeign *f = &nat_foreign_runs[i];
        if (PHYS(f->n64) >= PHYS(0x80840000u) && PHYS(f->n64) < PHYS(0x80841000u))
            fprintf(stderr, "pseudo slot 0x%08X size 0x%X %s host %p\n", f->n64, f->size, f->what ? f->what : "?", f->host);
    }
    pp_fault("nat_local_addr: no free pseudo address", size);
    return 0;
}

void *nat_ptr(u32 n64)
{
    u32 pa = PHYS(n64);
    if (pa >= SCRATCH_BASE) return nat_cell(n64);
    return nat_map_host(n64);
}

void nat_scratch_export(u8 *scratch)
{
    if (g_scr && g_scr0) {          /* stack words a callee changed (nat_patch_words) without a cell: the caller's frame sees them */
        for (u32 o = 0; o < SCRATCH_SIZE; o += 4)
            if (memcmp(g_scr + o, g_scr0 + o, 4)) memcpy(scratch + o, g_scr + o, 4);
    }
    for (u32 i = 0; i < g_ncell; i++) pb32(scratch + (g_cell[i].phys - SCRATCH_BASE), g_cell[i].v);
}

/* ------------------------------------------------------------------------------------------------- live memory view (the switch)
 * nat_attach makes the native state the game's memory. The image (gc_rdram) stays as the residue: the bytes no member or object of the model
 * holds (kernel objects, hardware words, heap payload bytes that are no record, display lists). An address is read from the member / object /
 * run that holds it, else from the residue; a store goes the same way. Code that still thinks in addresses (the hand ports of game/boot,
 * game/frontend, ...) goes through nat_mem_*; converted code uses the members directly. */
/* the residue views (nat_residue): the range and the bytes it was made with */
#define NAT_RESIDUE_VIEWS 64
static struct { u32 pa, len; u8 *made; } g_view[NAT_RESIDUE_VIEWS];
static u32 g_nview;
static u8 *g_own;                   /* one bit per word: the word may belong to a member or an object (a superset; never cleared) */
#define OWN_BYTES (RDRAM_MAX >> 5)
static void own_mark(u32 phys, u32 len)
{
    if (!g_own || !len) return;
    u32 w1 = (phys + len - 1) >> 2;
    for (u32 w = phys >> 2; w <= w1; w++) g_own[w >> 3] |= (u8)(1u << (w & 7));
}
static inline int own_word(u32 pa) { u32 w = pa >> 2; return (g_own[w >> 3] >> (w & 7)) & 1; }
static int own_range(u32 pa, u32 len)
{
    if (!len || !g_own) return 0;       /* the harness import keeps no ownership bits: the image holds the bytes (the members of a view go there before another view reads them) */
    u32 w1 = (pa + len - 1) >> 2;
    for (u32 w = pa >> 2; w <= w1; w++) if ((g_own[w >> 3] >> (w & 7)) & 1) return 1;
    return 0;
}

static const GcMemOps g_mem_ops = { nat_mem_r8, nat_mem_r16, nat_mem_r32, nat_mem_w8, nat_mem_w16, nat_mem_w32,
                                    nat_mem_read, nat_mem_write, nat_mem_zero, nat_mem_copy };
static void live_res_sink(const void *dst, const void *src, u32 n) { nat_mem_write(nat_map_n64(dst), src, n); }
static void live_bank(const void *block, u32 n) { nat_exclude_roots(nat_map_n64(block), n); }
/* the decoder's output places of a code image (nat_code_image_place) map to the image's range: pointer-only, the image's bytes stay the residue's */
static void live_code_image(const GcResEntry *image, void *places, u32 size) { nat_foreign_add(image->vram, size, places, size, 0, 0, "map"); }

/* The frame blocks (frame_dl) and the vertex buffers (vtx_buffer) are plain globals of the game; in the original they are fixed areas of the boot
 * segment's .bss: the command lists of the two frame tasks and the two vertex buffers above the game's data. Their bytes are registered at those
 * places, so the attached state's addresses reach them and an export writes them there. */
#define FRAME_LIST_A 0x800586D0u   /* the command list of frame task 0 */
#define FRAME_LIST_B 0x8006A090u   /* the command list of frame task 1 */
static void frame_blocks_place(void)
{
    static const u32 frame_list[2] = { FRAME_LIST_A, FRAME_LIST_B };
    for (u32 i = 0; i < 2; i++) {
        nat_foreign_remove(&frame_dl[i]);
        nat_foreign_add(frame_list[i], (u32)sizeof frame_dl[i], &frame_dl[i], (u32)sizeof frame_dl[i], 0, 0, "frame block");
        nat_foreign_remove(vtx_buffer[i]);
        nat_foreign_add(GFX3D_VTX_BASE + GFX3D_VTX_BYTES * i, GFX3D_VTX_BYTES, vtx_buffer[i], (u32)sizeof vtx_buffer[i], 0, 0, "vertex buffer");
    }
}
void nat_attach(u8 *rdram, u8 *scratch)
{
    nat_ser_init_tables();
    nat_ser_attached = 1;
    nat_ser_live = &g_live_ops;
    nat_res_offline_sink = live_res_sink;
    nat_res_typed_map_hook = nat_foreign_add;
    nat_res_typed_unmap_hook = nat_foreign_remove;
    nat_res_bank_hook = live_bank;
    nat_res_log_addr_of = nat_map_n64;
    nat_code_image_hook = live_code_image;
    frame_blocks_place();
    nat_ser_snap = rdram;
    for (u32 k = 0; k < g_nview; k++) free(g_view[k].made);
    g_nview = 0;
    g_scr = scratch;
    g_scr0 = NULL;
    g_ncell = 0;
    if (!g_own) g_own = calloc(OWN_BYTES + 1, 1);
    for (unsigned i = 0; i < nat_nroots; i++) {
        u32 lo = PHYS(nat_roots[i].n64_base), hi = PHYS(nat_roots_end(i));
        if (hi > lo) own_mark(lo, hi - lo);
    }
    /* the heap arenas and the objects the import made: their words are held as well (a store to an arena byte goes to the arena, which the export writes
     * over the residue; to the residue alone it would be lost) */
    nat_ser_each_arena(own_mark);
    for (u32 k = 0; k < nat_ser_nobj; k++)
        if (PHYS(nat_ser_obj[k].n64) < RDRAM_MAX) own_mark(PHYS(nat_ser_obj[k].n64), nat_ser_obj[k].size);
}
void nat_exclude_roots(u32 n64, u32 len)
{
    u32 lo = PHYS(n64), hi = lo + len;
    int changed = 0;

    nat_ser_init_tables();
    for (unsigned i = 0; i < nat_nroots; i++) {
        if (nat_roots_count_in_ram[i] && PHYS(nat_roots[i].n64_base) >= lo && PHYS(nat_roots_end(i)) <= hi) {
            nat_roots_count_in_ram[i] = 0;
            changed = 1;
        }
    }
    if (!changed) return;
    {
        u32 mx = 0;
        for (unsigned i = 0; i < nat_nroots; i++) {
            u32 e = nat_roots_end(i);
            if (e > mx) mx = e;
            nat_roots_end_prefix[i] = mx;
        }
    }
    if (g_own) {
        u32 w0 = lo >> 2, w1 = (hi - 1) >> 2;
        for (u32 w = w0; w <= w1; w++) g_own[w >> 3] &= (u8)~(1u << (w & 7));
        for (unsigned i = 0; i < nat_nroots; i++) {         /* the roots that reach into the range from outside, and the objects of it, still own their words */
            u32 rlo = PHYS(nat_roots[i].n64_base), rhi = PHYS(nat_roots_end(i));
            if (nat_roots_count_in_ram[i] && rhi > lo && rlo < hi) own_mark(rlo > lo ? rlo : lo, (rhi < hi ? rhi : hi) - (rlo > lo ? rlo : lo));
        }
        for (u32 k = 0; k < nat_ser_nobj; k++) {
            u32 olo = PHYS(nat_ser_obj[k].n64), ohi = olo + nat_ser_obj[k].size;
            if (ohi > lo && olo < hi) own_mark(olo > lo ? olo : lo, (ohi < hi ? ohi : hi) - (olo > lo ? olo : lo));
        }
    }
}
int nat_is_attached(void) { return nat_ser_attached; }
void nat_attach_enable(void) { gc_mem_ops = &g_mem_ops; }

/* The bytes [n64, n64 + len) as a host pointer into the residue (big-endian bytes, as the game reads them one by one): the zero-copy form of a byte view
 * of resource data. The words of the range that a member, object, run or heap arena holds are written into the residue first, so the view is current
 * when it is made. A store through the view to such a word reaches its holder when the views are flushed (nat_residue_flush: before the next view is
 * made, which refreshes its words from the holders, and before the export): each view keeps the bytes it was made with, and a held byte that differs
 * from them is written to the holder. */

void nat_residue_flush(void)
{
    for (u32 k = 0; k < g_nview; k++) {
        u32 pa = g_view[k].pa;
        for (u32 i = 0; i < g_view[k].len; i++) {
            u8 v = nat_ser_snap[pa + i];
            if (v == g_view[k].made[i] || !own_word(pa + i)) continue;
            nat_ser_patch_byte(pa + i, v);
            g_view[k].made[i] = v;
        }
    }
}

static void residue_view_add(u32 pa, u32 len)
{
    u32 k;
    for (k = 0; k < g_nview; k++)
        if (g_view[k].pa == pa && g_view[k].len == len) break;
    if (k == g_nview) {
        if (g_nview == NAT_RESIDUE_VIEWS) {          /* the oldest view goes (flushed above) */
            free(g_view[0].made);
            memmove(&g_view[0], &g_view[1], (NAT_RESIDUE_VIEWS - 1) * sizeof g_view[0]);
            g_nview--;
            k = g_nview;
        }
        g_view[k].pa = pa;
        g_view[k].len = len;
        g_view[k].made = malloc(len ? len : 1);
        g_nview++;
    }
    memcpy(g_view[k].made, nat_ser_snap + pa, len);
}

u8 *nat_residue(u32 n64, u32 len)
{
    u32 pa = PHYS(n64);
    if (!nat_ser_attached || n64 < 0x80000000u || pa >= RDRAM_MAX) return NULL;
    if (len > RDRAM_MAX - pa) len = RDRAM_MAX - pa;
    nat_residue_flush();
    {
        u32 w1 = (pa + (len ? len : 1) - 1) >> 2;
        for (u32 w = pa >> 2; w <= w1; w++)
            if ((g_own[w >> 3] >> (w & 7)) & 1) pb32(nat_ser_snap + (w << 2), nat_mem_r32(0x80000000u | (w << 2)));
    }
    residue_view_add(pa, len);
    return nat_ser_snap + pa;
}

/* the initial import: the roots take the values of the residue (the boot segment's data sections, as power-on put them) */
void nat_boot_import(void)
{
    nat_ser_init_tables();
    nat_reset();
    memset(&nat_stats, 0, sizeof nat_stats);
    nat_ser_import_roots(nat_ser_snap);
}

static u8 stack_byte(u32 pa)
{
    if (!nat_ser_attached || !g_scr || pa >= RDRAM_MAX + SCRATCH_SIZE) return 0;
    return g_scr[pa - RDRAM_MAX];
}
static void stack_put_byte(u32 pa, u8 v)
{
    if (!g_scr || pa >= RDRAM_MAX + SCRATCH_SIZE) pp_fault("bad address", 0x80000000u | pa);
    g_scr[pa - RDRAM_MAX] = v;
}
static inline u32 chk_addr(u32 a)
{
    u32 pa = PHYS(a);
    if (pa >= RDRAM_MAX + SCRATCH_SIZE + 0x10000u) pp_fault("bad address", a);     /* the 64 KB above the scratch hold the pseudo addresses of locals */
    return pa;
}

/* a registered foreign byte run that holds pa: a local of a converted function that a registry callee reaches by a pseudo address (nat_local_addr, nat_win_map).
 * A "local" is a host struct: an aligned word access reads / writes the host word (the game's value), as the harness's local writes do; every other run holds the
 * bytes in N64 order. */
static const NatForeign *fr_run(u32 pa)
{
    const NatForeign *f;
    if (!nat_foreign_nruns) return NULL;
    f = nat_foreign_find_data(pa);       /* a pointer-only ("map") entry holds no byte */
    return (f && !f->elem_n64 && f->host_size && pa - PHYS(f->n64) < f->host_size) ? f : NULL;
}
static int fr_host_word(const NatForeign *f, u32 pa) { return f->local && !(pa & 3) && !(PHYS(f->n64) & 3) && pa - PHYS(f->n64) + 4 <= f->host_size; }

static u8 raw_r8(u32 a)
{
    u32 pa = chk_addr(a);
    { const NatForeign *f = fr_run(pa); if (f) return ((const u8 *)f->host)[pa - PHYS(f->n64)]; }
    if (pa >= RDRAM_MAX) return stack_byte(pa);
    if (!own_word(pa)) return nat_ser_snap[pa];
    return nat_ser_peek_byte(pa);
}
static void raw_w8(u32 a, u8 v)
{
    u32 pa = chk_addr(a);
    { const NatForeign *f = fr_run(pa); if (f) { ((u8 *)f->host)[pa - PHYS(f->n64)] = v; if (pa >= RDRAM_MAX && pa < RDRAM_MAX + SCRATCH_SIZE) stack_put_byte(pa, v); return; } }     /* (a pseudo address above the scratch has only the run) */
    if (pa >= RDRAM_MAX) { stack_put_byte(pa, v); return; }
    if (!own_word(pa)) { nat_ser_snap[pa] = v; return; }
    nat_ser_patch_byte(pa, v);
}
/* a halfword of a "local" run is the host halfword (a struct member of the converted function), as its words are */
static int fr_host_half(const NatForeign *f, u32 pa) { return f->local && !(pa & 1) && !(PHYS(f->n64) & 1) && pa - PHYS(f->n64) + 2 <= f->host_size; }
static u16 raw_r16(u32 a)
{
    u32 pa = chk_addr(a);
    if (nat_foreign_nruns) { const NatForeign *f = fr_run(pa); if (f && fr_host_half(f, pa)) { u16 v; memcpy(&v, (const u8 *)f->host + (pa - PHYS(f->n64)), 2); return v; } }
    return (u16)(raw_r8(a) << 8 | raw_r8(a + 1));
}
static void raw_w16(u32 a, u16 v)
{
    u32 pa = chk_addr(a);
    if (nat_foreign_nruns) { const NatForeign *f = fr_run(pa); if (f && fr_host_half(f, pa)) { memcpy((u8 *)f->host + (pa - PHYS(f->n64)), &v, 2); return; } }
    raw_w8(a, (u8)(v >> 8)); raw_w8(a + 1, (u8)v);
}
u16 nat_mem_r16(u32 a)
{
    if (g_ncell) cells_sync_word(PHYS(a));
    return raw_r16(a);
}
void nat_mem_w16(u32 a, u16 v)
{
    if (g_ncell) cells_sync_word(PHYS(a));
    raw_w16(a, v);
    if (g_ncell) cells_refresh_word(PHYS(a));
}

/* a word read byte by byte, big-endian */
static u32 raw_r32_bytes(u32 a)
{
    return (u32)raw_r8(a) << 24 | (u32)raw_r8(a + 1) << 16 | (u32)raw_r8(a + 2) << 8 | raw_r8(a + 3);
}

static u32 raw_r32(u32 a)
{
    u32 pa = chk_addr(a);
    if (nat_foreign_nruns) {
        const NatForeign *f = fr_run(pa);
        if (f && fr_host_word(f, pa)) { u32 v; memcpy(&v, (const u8 *)f->host + (pa - PHYS(f->n64)), 4); return v; }
        if (f && f->local && !(pa & 1)) return (u32)raw_r16(a) << 16 | raw_r16(a + 2);   /* a struct smaller than a word, or its tail */
        if (f) return raw_r32_bytes(a);
    }
    if (!(pa & 3)) {
        if (pa >= RDRAM_MAX) {
            if (pa + 4 > RDRAM_MAX + SCRATCH_SIZE) pp_fault("bad address", a);
            return be32(g_scr + (pa - RDRAM_MAX));
        }
        if (!own_word(pa)) return be32(nat_ser_snap + pa);
        NatHome h;
        if (nat_ser_find_home(pa, &h) && h.start == pa && h.kind != NAT_BYTES && h.width == 4 && h.count == 1) {
            if (ptrlike(h.kind)) { void *p; memcpy(&p, h.host, sizeof p); return nat_ser_export_word(h.m, p); }
            u32 v; memcpy(&v, h.host, 4); return v;
        }
    }
    return raw_r32_bytes(a);
}

/* a word written byte by byte, big-endian */
static void raw_w32_bytes(u32 a, u32 v)
{
    raw_w8(a, (u8)(v >> 24)); raw_w8(a + 1, (u8)(v >> 16)); raw_w8(a + 2, (u8)(v >> 8)); raw_w8(a + 3, (u8)v);
}

static void raw_w32(u32 a, u32 v)
{
    u32 pa = chk_addr(a);
    if (nat_foreign_nruns) {
        const NatForeign *f = fr_run(pa);
        if (f && fr_host_word(f, pa)) { memcpy((u8 *)f->host + (pa - PHYS(f->n64)), &v, 4); return; }
        if (f && f->local && !(pa & 1)) { raw_w16(a, (u16)(v >> 16)); raw_w16(a + 2, (u16)v); return; }
        if (f) { raw_w32_bytes(a, v); return; }
    }
    if (!(pa & 3)) {
        if (pa >= RDRAM_MAX) {
            if (pa + 4 > RDRAM_MAX + SCRATCH_SIZE) pp_fault("bad address", a);
            pb32(g_scr + (pa - RDRAM_MAX), v);
            return;
        }
        if (!own_word(pa)) { pb32(nat_ser_snap + pa, v); return; }
        NatHome h;
        if (nat_ser_find_home(pa, &h) && h.start == pa && h.kind != NAT_BYTES && h.width == 4 && h.count == 1) {
            pb32(nat_ser_snap + pa, v);
            if (ptrlike(h.kind)) {
                void *q = (h.m && h.m->fn) ? nat_ser_import_word(h.m, v, 0) : (h.m && h.m->target >= 0) ? nat_ser_import_ptr_typed(v, h.m->target) : nat_map_host(v);
                memcpy(h.host, &q, sizeof q);
            } else memcpy(h.host, &v, 4);
            return;
        }
    }
    raw_w32_bytes(a, v);
}

/* the address accessors: a stack word or local that a cell holds is synchronised first (cells are write-back copies, nat_cell) */
u8 nat_mem_r8(u32 a)
{
    if (g_ncell) cells_sync_word(PHYS(a));
    return raw_r8(a);
}
void nat_mem_w8(u32 a, u8 v)
{
    if (g_ncell) cells_sync_word(PHYS(a));
    raw_w8(a, v);
    if (g_ncell) cells_refresh_word(PHYS(a));
}
u32 nat_mem_r32(u32 a)
{
    if (g_ncell) { cells_sync_word(PHYS(a)); if (a & 3) cells_sync_word(PHYS(a) + 4); }
    return raw_r32(a);
}
void nat_mem_w32(u32 a, u32 v)
{
    if (g_ncell) { cells_sync_word(PHYS(a)); if (a & 3) cells_sync_word(PHYS(a) + 4); }
    raw_w32(a, v);
    if (g_ncell) { cells_refresh_word(PHYS(a)); if (a & 3) cells_refresh_word(PHYS(a) + 4); }
}

/* The bytes from pa on that an untyped run of the model (a RAW root: u8 elements, stride 1) holds: raw_r8 / raw_r32 read every one of them from
 * the run's storage (an owned word) or from the image (a word the run does not own), as for any byte of a root, and nothing else is their home:
 * no object, no byte-holding foreign run, no other root reaches into them. Returns the run's storage at pa and sets *end (exclusive); NULL when
 * the home of pa is not such a run (the caller takes the byte path). */
static const u8 *raw_run_at(u32 pa, u32 *end)
{
    unsigned lo = 0, hi = nat_nroots, i, top;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (PHYS(nat_roots[mid].n64_base) <= pa) lo = mid + 1; else hi = mid;
    }
    top = lo;
    for (i = lo; i-- > 0;) {                               /* the walk of nat_ser_find_home: the last root (in base order) that holds pa */
        if (PHYS(nat_roots_end_prefix[i]) <= pa) return NULL;
        const NatRoot *r = &nat_roots[i];
        u32 base = PHYS(r->n64_base);
        u32 w = r->sid >= 0 ? nat_structs[r->sid].n64_size : r->width;
        u32 idx = (pa - base) / r->n64_stride, rem = (pa - base) - idx * r->n64_stride;
        if (idx < nat_roots_count_in_ram[i] && rem < w) break;
    }
    if (i == (unsigned)-1) return NULL;
    const NatRoot *r = &nat_roots[i];
    if (r->sid >= 0 || r->kind != NAT_U8 || r->width != 1 || r->n64_stride != 1 || r->native_stride != 1) return NULL;
    u32 base = PHYS(r->n64_base), e = base + nat_roots_count_in_ram[i];
    if (top < nat_nroots && PHYS(nat_roots[top].n64_base) < e) e = PHYS(nat_roots[top].n64_base);   /* a later root starts: its bytes are its own */
    for (unsigned j = i + 1; j < top; j++) {               /* a later root with an element after pa (its gap holds pa) */
        const NatRoot *q = &nat_roots[j];
        u32 qb = PHYS(q->n64_base), qw = q->sid >= 0 ? nat_structs[q->sid].n64_size : q->width;
        u32 k = (pa - qb) / q->n64_stride + 1;
        if (k < nat_roots_count_in_ram[j] && qb + k * q->n64_stride < e) e = qb + k * q->n64_stride;
        (void)qw;
    }
    {   /* an object */
        u32 olo = 0, ohi = nat_ser_nobj;
        while (olo < ohi) {
            u32 mid = (olo + ohi) / 2;
            if (PHYS(nat_ser_obj[mid].n64) + nat_ser_obj[mid].size <= pa) olo = mid + 1; else ohi = mid;
        }
        if (olo < nat_ser_nobj) {
            u32 os = PHYS(nat_ser_obj[olo].n64);
            if (os <= pa) return NULL;
            if (os < e) e = os;
        }
    }
    for (u32 k = 0; k < nat_foreign_ndata; k++) {                  /* a byte-holding foreign run */
        const NatForeign *f = &nat_foreign_runs[nat_foreign_data_idx[k]];
        u32 fs = PHYS(f->n64);
        if (fs <= pa && (pa - fs < f->size || fs == pa)) return NULL;
        if (fs > pa && fs < e) e = fs;
    }
    *end = e;
    return (const u8 *)r->ptr + (pa - base);
}

void nat_mem_read(u32 a, void *dst, u32 n)
{
    u32 pa = chk_addr(a);
    /* a range that no member, object or byte-holding foreign run owns is the residue itself (raw_r8 reads exactly these bytes there) */
    if (n && pa + n <= RDRAM_MAX && !own_range(pa, n) && (!nat_foreign_nruns || (nat_ser_attached && !nat_foreign_data_overlaps(pa, n)))) { memcpy(dst, nat_ser_snap + pa, n); return; }
    u32 i = 0;
    u8 *d = dst;
    for (; i < n && ((a + i) & 3); i++) d[i] = nat_mem_r8(a + i);
    int runs = nat_ser_attached && g_own && pa + n <= RDRAM_MAX && !nat_foreign_data_overlaps(pa, n);     /* words of an untyped run: as the word path reads them (raw_run_at), without a lookup per byte;
                                                                                       * not where a byte-holding foreign entry lies (raw_r8: its bytes are the entry's) */
    const u8 *run = NULL;
    u32 run_lo = 0, run_hi = 0;
    for (; i + 4 <= n; i += 4) {
        u32 q = pa + i;
        if (runs && !(run && q >= run_lo && q + 4 <= run_hi)) { run = raw_run_at(q, &run_hi); run_lo = q; }
        if (runs && run && q + 4 <= run_hi) { memcpy(d + i, own_word(q) ? run + (q - run_lo) : nat_ser_snap + q, 4); continue; }
        pb32(d + i, nat_mem_r32(a + i));       /* a word at a time: a pointer member gives the game's address */
    }
    for (; i < n; i++) d[i] = nat_mem_r8(a + i);
}
void nat_mem_write(u32 a, const void *src, u32 n)
{
    u32 pa = chk_addr(a);
    if (n && !nat_foreign_nruns && pa + n <= RDRAM_MAX && !own_range(pa, n)) { if ((const u8 *)src != nat_ser_snap + pa) memcpy(nat_ser_snap + pa, src, n); return; }
    u32 i = 0;
    const u8 *s = src;
    for (; i < n && ((a + i) & 3); i++) nat_mem_w8(a + i, s[i]);
    for (; i + 4 <= n; i += 4) nat_mem_w32(a + i, be32(s + i));
    for (; i < n; i++) nat_mem_w8(a + i, s[i]);
}
void nat_mem_zero(u32 a, u32 n)
{
    u32 pa = chk_addr(a);
    if (n && !nat_foreign_nruns && pa + n <= RDRAM_MAX && !own_range(pa, n)) { memset(nat_ser_snap + pa, 0, n); return; }
    u32 i = 0;
    for (; i < n && ((a + i) & 3); i++) nat_mem_w8(a + i, 0);
    for (; i + 4 <= n; i += 4) nat_mem_w32(a + i, 0);
    for (; i < n; i++) nat_mem_w8(a + i, 0);
}
void nat_mem_copy(u32 d, u32 s, u32 n)
{
    if (!n) return;
    u8 *tmp = malloc(n);
    nat_mem_read(s, tmp, n);
    nat_mem_write(d, tmp, n);
    free(tmp);
}

/* kept for the registry (pp_run_port): in live mode a cell is synchronised whenever its word is touched, so a call has nothing to flush */
u64 nat_cells_mark(void) { return 0; }
void nat_cells_flush(u64 mark) { (void)mark; }
