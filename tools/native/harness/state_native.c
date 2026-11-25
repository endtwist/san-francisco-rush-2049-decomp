/*
 * state_native.c -- the native state module of the differential harness (dc_iface.h) on the generated serializer.
 *
 * Link it with game/native/native_layout.c and game/native/native_ser.c:
 *
 *   diffcheck --state game/native/native_layout.c --state game/native/native_ser.c \
 *             --state tools/native/harness/state_native.c --tree TREE FUNCTION
 *
 * Import builds the native state (the global blocks of native/types.h) from the image of the case; export writes every mapped
 * byte back and leaves the others as they are, as the contract says. The words of the emulated stack are no state: a thunk that
 * gets a pointer into a caller's frame asks nat_ptr for a cell, and the cells go back into the scratch image on export.
 * dc_native_patch (the effect of a callee that the harness did not run) updates the native members directly.
 */
#include <stdlib.h>
#include <string.h>
#include "dc_iface.h"
#include "native/nat.h"
#include "native/nat_host.h"

const int dc_native_identity = 0;

void dc_native_import(const u8 *rdram, const u8 *scratch)
{
    nat_import(rdram);
    nat_scratch_import(scratch);
}

static void put_unhomed(u32 phys, u8 val, void *ud) { ((u8 *)ud)[phys] = val; }

void dc_native_export(u8 *rdram, u8 *scratch)
{
    nat_export(rdram);
    nat_each_unhomed(put_unhomed, rdram);       /* the bytes of an answered callee's effect that the model has no member for (padding) */
    nat_scratch_export(scratch);
}

/* The font lock (the text display lock) is a platform queue of the native game (nat_host.c), not a member of the model: the original's queue words are the
 * image's. When the case touches the count word of the original's queue (it is the one the font lock's take and give recorded), the export writes the count
 * of the platform queue there, so a function that leaves the lock taken (or takes it twice) differs from the recorded exit count. */
int dc_case_exit_word(u32 n64, u32 *val);
#define DC_FONT_LOCK_COUNT 0x801461D8u

void dc_native_export_final(u8 *rdram, u8 *scratch)
{
    u32 v;

    (void)scratch;
    if (dc_case_exit_word(DC_FONT_LOCK_COUNT, &v)) {
        u32 c = (u32)nat_text_lock()->validCount, a = DC_FONT_LOCK_COUNT & 0x1FFFFFFFu;

        rdram[a] = (u8)(c >> 24); rdram[a + 1] = (u8)(c >> 16); rdram[a + 2] = (u8)(c >> 8); rdram[a + 3] = (u8)c;
    }
}

void dc_native_patch(const u32 *phys, const u32 *val, int n) { nat_patch_words(phys, val, n); }
void *dc_native_ptr(u32 n64) { return n64 != 0 ? nat_map_host(n64) : NULL; }
void dc_native_poke_local(u32 n64, u32 val) { u32 *p = (u32 *)nat_foreign_host(n64); if (p) *p = val; }

/* ---- the heap objects of the touched state ------------------------------------------------------------------------------------------------
 * `dc-objects: NAME, ROOT.MEMBER, ...` in tools/native/dc_headers.tsv (diffcheck --objects): the pointer variables (NAME) and pointer members (ROOT.MEMBER)
 * of the global state that the function reads through typed pointers while the import left tokens or member pointers behind (a record type no global
 * block is made of: the loaders' arrays, heap blocks). When the recorded call touched the pointer's word, the object it names is made (nat_obj_at: the
 * record at the word's address, its typed pointers too). Not done for every pointer: a function that makes its objects itself (nat_voice.h) sees the
 * spans of the objects made here overlap its own. */
extern const DcPtrRoot dc_ptr_roots[] __attribute__((weak));
extern const unsigned dc_nptr_roots __attribute__((weak));

static int cmp_u32(const void *a, const void *b) { u32 x = *(const u32 *)a, y = *(const u32 *)b; return x < y ? -1 : x > y; }
static const u32 *g_touch; static u32 g_ntouch;
static int is_touched(u32 n64)
{
    u32 k = n64 & 0x1FFFFFFCu;
    return g_ntouch && bsearch(&k, g_touch, g_ntouch, sizeof k, cmp_u32) != NULL;
}
static int wanted(const char *list, const char *a, const char *b)
{
    size_t la = strlen(a), lb = b ? strlen(b) : 0;
    for (const char *p = list; *p;) {
        const char *e = strchr(p, ',');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        if (b ? (n == la + 1 + lb && !strncmp(p, a, la) && p[la] == '.' && !strncmp(p + la + 1, b, lb)) : (n == la && !strncmp(p, a, la))) return 1;
        if (!e) break;
        p = e + 1;
    }
    return 0;
}
static void make_object(void **slot, s32 sid)
{
    void *p = *slot;
    if (!p || p == NAT_PTR_NONE || nat_obj_n64(p)) return;
    *slot = nat_obj_at(sid, nat_map_n64(p));
}

void dc_native_prepare(const u32 *w, u32 n, const char *objects)
{
    u32 *t;
    if (!objects || !*objects) return;
    t = (u32 *)malloc((n ? n : 1) * sizeof *t);
    for (u32 i = 0; i < n; i++) t[i] = w[3 * i] & ~3u;
    qsort(t, n, sizeof *t, cmp_u32);
    g_touch = t; g_ntouch = n;
    if (&dc_ptr_roots[0] && &dc_nptr_roots)
        for (unsigned i = 0; i < dc_nptr_roots; i++)
            if (wanted(objects, dc_ptr_roots[i].name, NULL) && is_touched(dc_ptr_roots[i].n64)) make_object(dc_ptr_roots[i].slot, dc_ptr_roots[i].sid);
    for (unsigned ri = 0; ri < nat_nroots; ri++) {
        const NatRoot *r = &nat_roots[ri];
        const NatStruct *s;
        const NatMember *m;
        if (r->sid < 0) continue;
        s = &nat_structs[r->sid];
        m = &nat_members[s->first];
        for (u32 mi = 0; mi < s->nmem; mi++, m++) {
            if (m->kind != NAT_PTR || m->target < 0 || m->fn || !wanted(objects, r->name, m->name)) continue;
            for (u32 e = 0; e < r->count; e++)
                for (u32 k = 0; k < m->count; k++)
                    if (is_touched(r->n64_base + e * r->n64_stride + m->n64_off + k * m->es))
                        make_object((void **)((u8 *)r->ptr + (size_t)e * r->native_stride + m->native_off + (size_t)k * sizeof(void *)), m->target);
        }
    }
    g_touch = NULL; g_ntouch = 0;
    free(t);
}
