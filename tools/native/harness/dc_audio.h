/*
 * dc_audio.h -- audio heap blocks for the harness (dc-include: "dc_audio.h", dc-pre: dc_pi_requests_prepare(); dc_fx_tables_prepare(); ...).
 *
 * The PI request list of the sound engine is an array of small records in the
 * heap that the model has no object for: the record type is no heap record, so its bytes are residue. A function that reads or writes the elements through the
 * typed pointer member would see the pad bytes the words fall in, in the byte order of the image (a store of a word lands byte-swapped). dc_array_view
 * makes a host array of `count` records of struct id `sid`, decoded member by member from the words of the case (nat_members: width, offset, stride; a pointer
 * member through the address map), registers it as an array of the N64 element size (a "map" entry: a pointer to an element maps back to the address of its
 * record, and the words stay with the model's members), points the member at it, and after the call writes the members that changed back to their words
 * (dc_post_add, dc_thunk.h).
 */
#ifndef DC_AUDIO_H
#define DC_AUDIO_H
#include "../tools/native/harness/nat_ser.h"
#include <stdlib.h>
#include "nat_thunk.h"
#include "dc_thunk.h"

#define DC_PI_EXTRA 32u          /* entries past pi_request_count that the call may append */

#define DC_ARRAYS 16
typedef struct { s32 sid; u32 n64, count; u8 *host, *orig; } DcArr;
static DcArr dc_arr_[DC_ARRAYS];
static int dc_narr_;

static u32 dc_rd_(u32 a, u8 w)
{
    return w == 1 ? nt_rd8(a) : w == 2 ? nt_rd16(a) : nt_rd32(a);
}
static void dc_wr_(u32 a, u8 w, u32 v)
{
    if (w == 1) nt_wr8(a, (u8)v); else if (w == 2) nt_wr16(a, (u16)v); else nt_wr32(a, v);
}

static void dc_rec_decode_(s32 sid, u32 n64, u8 *h)
{
    const NatStruct *st = &nat_structs[sid];
    const NatMember *m = &nat_members[st->first];
    u32 i, k, b;

    for (i = 0; i < st->nmem; i++, m++) {
        u8 *d = h + m->native_off;

        if (m->kind == NAT_BYTES) {
            for (b = 0; b < m->count; b++) d[b] = nt_rd8(n64 + m->n64_off + b);
            continue;
        }
        for (k = 0; k < m->count; k++) {
            u32 a = n64 + m->n64_off + k * m->es;

            if (m->kind == NAT_PTR || m->kind == NAT_FN) {
                void *p = nat_map_host(nt_rd32(a));
                memcpy(d + k * sizeof p, &p, sizeof p);
            } else if (m->width == 8) {
                u64 v = (u64)nt_rd32(a) << 32 | nt_rd32(a + 4);
                memcpy(d + k * 8, &v, 8);
            } else {
                u32 v = dc_rd_(a, m->width);
                memcpy(d + k * m->width, &v, m->width);        /* little-endian host: the low bytes of v */
            }
        }
    }
}

static void dc_rec_encode_(s32 sid, u32 n64, const u8 *h, const u8 *o)
{
    const NatStruct *st = &nat_structs[sid];
    const NatMember *m = &nat_members[st->first];
    u32 i, k, b;

    for (i = 0; i < st->nmem; i++, m++) {
        const u8 *d = h + m->native_off, *od = o + m->native_off;

        if (m->kind == NAT_BYTES) {
            for (b = 0; b < m->count; b++) if (d[b] != od[b]) nt_wr8(n64 + m->n64_off + b, d[b]);
            continue;
        }
        for (k = 0; k < m->count; k++) {
            u32 a = n64 + m->n64_off + k * m->es;

            if (m->kind == NAT_PTR || m->kind == NAT_FN) {
                void *p, *q;
                memcpy(&p, d + k * sizeof p, sizeof p);
                memcpy(&q, od + k * sizeof q, sizeof q);
                if (p != q) nt_wr32(a, nat_map_n64(p));
            } else if (m->width == 8) {
                if (memcmp(d + k * 8, od + k * 8, 8)) {
                    u64 v;
                    memcpy(&v, d + k * 8, 8);
                    nt_wr32(a, (u32)(v >> 32));
                    nt_wr32(a + 4, (u32)v);
                }
            } else if (memcmp(d + k * m->width, od + k * m->width, m->width)) {
                u32 v = 0;
                memcpy(&v, d + k * m->width, m->width);
                dc_wr_(a, m->width, v);
            }
        }
    }
}

static void dc_arr_back_(void)
{
    int i;
    u32 e;

    for (i = 0; i < dc_narr_; i++) {
        const DcArr *r = &dc_arr_[i];
        const NatStruct *st = &nat_structs[r->sid];

        for (e = 0; e < r->count; e++)
            dc_rec_encode_(r->sid, r->n64 + e * st->n64_size, r->host + (size_t)e * st->native_size, r->orig + (size_t)e * st->native_size);
    }
}

/* a pointer to a member inside an element of a view (MX_ADDR(&record->frequency)): the address of that member's words. The "map" entry maps element starts only. */
static u32 dc_arr_hook_(const void *p)
{
    int i;

    for (i = 0; i < dc_narr_; i++) {
        const DcArr *r = &dc_arr_[i];
        const NatStruct *st = &nat_structs[r->sid];
        const u8 *b = (const u8 *)p;

        if (b >= r->host && b < r->host + (size_t)r->count * st->native_size) {
            size_t off = (size_t)(b - r->host), rem = off % st->native_size;
            u32 e = (u32)(off / st->native_size), j;
            const NatMember *m = &nat_members[st->first];

            for (j = 0; j < st->nmem; j++, m++) {
                size_t hs = m->kind == NAT_BYTES ? 1 : (m->kind == NAT_PTR || m->kind == NAT_FN) ? sizeof(void *) : m->width;
                size_t span = m->kind == NAT_BYTES ? m->count : hs * m->count;

                if (rem >= m->native_off && rem < m->native_off + span && (rem - m->native_off) % hs == 0)
                    return m->n64_off + (m->kind == NAT_BYTES ? (u32)(rem - m->native_off) : (u32)((rem - m->native_off) / hs) * m->es) + r->n64 + e * st->n64_size;
            }
        }
    }
    return 0xFFFFFFFFu;
}

static void dc_array_view(void **slot, s32 sid, u32 count)
{
    const NatStruct *st = &nat_structs[sid];
    DcArr *r;
    u32 e;

    if (*slot == NULL || *slot == NAT_PTR_NONE || count == 0)
        return;
    if (st->heap_size != 0 || dc_narr_ == DC_ARRAYS)
        pp_fault("dc_array_view: a heap record type, or too many arrays", (u32)sid);
    r = &dc_arr_[dc_narr_++];
    r->sid = sid;
    r->n64 = nat_map_n64(*slot);
    r->count = count;
    r->host = (u8 *)calloc(count, st->native_size);
    r->orig = (u8 *)calloc(count, st->native_size);
    for (e = 0; e < count; e++)
        dc_rec_decode_(sid, r->n64 + e * st->n64_size, r->host + (size_t)e * st->native_size);
    memcpy(r->orig, r->host, (size_t)count * st->native_size);
    nat_foreign_add(r->n64, count * st->n64_size, r->host, count * st->native_size, st->n64_size, st->native_size, "map");
    *slot = r->host;
    if (dc_narr_ == 1) {
        dc_post_add(dc_arr_back_);
        nat_foreign_hook_add(dc_arr_hook_);
    }
}

/* the PI request list: the PiRequest records of its heap block (hw_dma_init makes them, MX_ALLOC_RECORDS), pi_request_count entries and room for what the
 * call appends, so the dirty-line mark takes the original's address of the hint cursor (heap_payload_origin); the hint cursor is the record it names.
 * Records `dc-objects: pi_requests` made already (state_native.c) stay. */
static inline void dc_pi_requests_prepare(void)
{
    u32 base, at;

    if (pi_requests == NULL || pi_requests == NAT_PTR_NONE || nat_obj_n64(pi_requests) != 0)
        return;
    base = nat_map_n64(pi_requests);
    pi_requests = (PiRequest *)nat_obj_records_at(NAT_SID_PiRequest, base, (u32)pi_request_count + DC_PI_EXTRA, 12u);
    if (dcache_hint_counter != NULL && dcache_hint_counter != NAT_PTR_NONE && nat_obj_n64(dcache_hint_counter) == 0) {
        at = nat_map_n64(dcache_hint_counter);
        if (at >= base && (at - base) % 12u == 0 && (at - base) / 12u < (u32)pi_request_count + DC_PI_EXTRA)
            dcache_hint_counter = &pi_requests[(at - base) / 12u];
    }
}


/* The resource byte streams the sequence contexts point at (the two banks, the song, the track lists and event streams): the import maps a pointer to a word of
 * the image to the member or pad the word falls in, here a native word of the host's byte order that a byte read of the stream would see swapped; each becomes a
 * byte window of the case's image: 256 KB from the address as bytes (the resource's records are walked by offsets from its first byte), registered so a pointer
 * into it maps back to its address. Under `dc-objects: attach` (the live memory view) the window is the residue itself, so the stores of the call (the FX
 * parameter bytes, the sample directory's reference counts and data addresses) land in the image the case compares. */
#include "musyx_native.h"
static struct { u32 lo, size; u8 *buf; } dc_res_win[32];
static int dc_res_nwin;

static u32 dc_res_win_n64_(const void *p)
{
    for (int i = 0; i < dc_res_nwin; i++)
        if ((const u8 *)p >= dc_res_win[i].buf && (const u8 *)p < dc_res_win[i].buf + dc_res_win[i].size) return dc_res_win[i].lo + (u32)((const u8 *)p - dc_res_win[i].buf);
    return 0xFFFFFFFFu;
}

static const u8 *dc_res_window(u32 n64)
{
    u32 size = 0x40000, lo = n64 & ~3u;
    u8 *buf;
    if (n64 == 0) return NULL;
    if (nat_is_attached() && (buf = nat_residue(n64, size)) != NULL) return buf;      /* the live memory view: the residue bytes themselves, as far as a window reaches (the stores there reach the words' holders) */
    for (int i = 0; i < dc_res_nwin; i++)
        if (n64 >= dc_res_win[i].lo && n64 - dc_res_win[i].lo < dc_res_win[i].size) return dc_res_win[i].buf + (n64 - dc_res_win[i].lo);
    if ((lo & 0x1FFFFFFFu) + size > 0x800000u) size = 0x800000u - (lo & 0x1FFFFFFFu);
    buf = (u8 *)malloc(size);
    for (u32 o = 0; o < size; o += 4) {
        u32 v = nat_peek_u32(lo + o);
        buf[o] = (u8)(v >> 24); buf[o + 1] = (u8)(v >> 16); buf[o + 2] = (u8)(v >> 8); buf[o + 3] = (u8)v;
    }
    if (dc_res_nwin < 32) { dc_res_win[dc_res_nwin].lo = lo; dc_res_win[dc_res_nwin].size = size; dc_res_win[dc_res_nwin].buf = buf; dc_res_nwin++; }
    nat_foreign_hook_add(dc_res_win_n64_);
    return buf + (n64 - lo);
}

static void dc_res_ptr_(void **slot)
{
    void *p = *slot;

    if (p == NULL || p == NAT_PTR_NONE)
        return;
    *slot = (void *)dc_res_window(nat_map_n64(p));
}
static inline void dc_seq_resources_prepare(void)
{
    s32 c, i;

    for (c = 0; c < (s32)(sizeof seq_contexts / sizeof seq_contexts[0]); c++) {
        SequenceContext *x = &seq_contexts[c];

        dc_res_ptr_(&x->bank_a);
        dc_res_ptr_(&x->bank_b);
        dc_res_ptr_(&x->sequence_data);
        dc_res_ptr_(&x->tempo_track);
        dc_res_ptr_(&x->tempo_track_cursor);
        for (i = 0; i < 64; i++) {
            dc_res_ptr_(&x->list_start[i]);
            dc_res_ptr_(&x->list_cursor[i]);
            dc_res_ptr_(&x->track_events[i]);
            dc_res_ptr_(&x->track_pitch_stream[i]);
            dc_res_ptr_(&x->track_mod_stream[i]);
        }
    }
}

/* the effect descriptor tables of every group of the table and the record lists of every sample directory: resource bytes of the group data, which the
 * code reads and writes big-endian (musyx_native.h fx_desc_*, sdir_*). With `dc-objects: attach` the pointers become the residue itself (dc_res_window), so the
 * stores (the parameter byte, the reference counts, the data addresses) land in the image the case compares. */
static inline void dc_fx_tables_prepare(void)
{
    s32 i;

    for (i = 0; i < data_fx_registry.fx_count && i < (s32)(sizeof fx_group_table / sizeof fx_group_table[0]); i++)
        dc_res_ptr_((void **)&fx_group_table[i].descriptors);
}
static inline void dc_sample_dirs_prepare(void)
{
    s32 i;

    for (i = 0; i < data_sample_registry.sample_dir_count && i < (s32)(sizeof sample_dir_table / sizeof sample_dir_table[0]); i++)
        dc_res_ptr_((void **)&sample_dir_table[i].records);
}

/* the sound groups of the stack: each slot points at the resource record of its group, which the code reads byte by byte (big-endian) */
static inline void dc_group_slots_prepare(void)
{
    s32 i;

    for (i = 0; i < (s32)snd_group_stack.count && i < (s32)(sizeof snd_group_slots / sizeof snd_group_slots[0]); i++)
        dc_res_ptr_(&snd_group_slots[i].group);
}

#endif
