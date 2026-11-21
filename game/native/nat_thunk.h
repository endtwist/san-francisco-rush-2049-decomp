/*
 * nat_thunk.h -- helpers of the diffcheck thunks (pp_thunk_*) for arguments that point at bytes the native state keeps as wider
 * members. Not used by the converted functions themselves.
 *
 * nat_bytes_view(n64, len) gives a native `const u8 *` for `len` bytes at an N64 address: the bytes as the game reads them one by
 * one (big-endian order, whatever width the model's members have there), registered in the address map as a foreign byte run, so
 * nat_map_n64 of the pointer (or of a pointer into it) gives the N64 address back. The view is read-only: the bytes leave the
 * global blocks for the rest of the call, so nothing the function does to the view reaches the exported image.
 * In the end state such data is a native array (a loader's colour table, an NlRoad* array) and the function gets a pointer to it.
 */
#ifndef NAT_THUNK_H
#define NAT_THUNK_H
#include <stdlib.h>
#include "native/nat.h"

static inline const u8 *nat_bytes_view(u32 n64, u32 len)
{
    u8 *buf;
    u32 i;

    if (n64 == 0)
        return NULL;
    if (nat_is_attached() && (buf = nat_residue(n64, len)) != NULL)     /* the switch: the bytes are the residue, no copy */
        return buf;
    buf = (u8 *)malloc(len ? len : 1);
    for (i = 0; i < len; i++) {
        u32 a = n64 + i;
        u32 w = (a & 0x1FFFFFFFu) >= GC_RDRAM_SIZE ? *nat_cell(a & ~3u)       /* a word of the caller's emulated frame */
                                                    : nat_peek_u32(a & ~3u);
        buf[i] = (u8)(w >> (24 - 8 * (a & 3)));
    }
    nat_foreign_add(n64, len, buf, len, 0, 0, "thunk byte view");
    return buf;
}

/* ---- reading and writing through an N64 address, for pointer arguments the function only reads or writes through (a caller's
 * local, an out parameter, a vector): the thunk reads the value into a local, passes the local's address, and writes the result
 * back. A word of the caller's emulated frame is a cell (nat_cell), anything else the native state (nat_peek_u32 / nat_poke_u32).
 * Sub-word values sit in the word as the game reads them (big-endian: the halfword at +0 is the high half). */
#define NT_IS_STACK(a) (((a) & 0x1FFFFFFFu) >= GC_RDRAM_SIZE)
static inline u32 nt_rd32(u32 a) { return NT_IS_STACK(a) ? *nat_cell(a) : nat_peek_u32(a); }
static inline void nt_wr32(u32 a, u32 v) { if (NT_IS_STACK(a)) *nat_cell(a) = v; else nat_poke_u32(a, v); }
static inline u16 nt_rd16(u32 a) { return (u16)(nt_rd32(a & ~3u) >> (16 - 8 * (a & 2))); }
static inline u8 nt_rd8(u32 a) { return (u8)(nt_rd32(a & ~3u) >> (24 - 8 * (a & 3))); }
static inline void nt_wr16(u32 a, u16 v)
{
    u32 sh = 16 - 8 * (a & 2), w = nt_rd32(a & ~3u);
    nt_wr32(a & ~3u, (w & ~(0xFFFFu << sh)) | ((u32)v << sh));
}
static inline void nt_wr8(u32 a, u8 v)
{
    u32 sh = 24 - 8 * (a & 3), w = nt_rd32(a & ~3u);
    nt_wr32(a & ~3u, (w & ~(0xFFu << sh)) | ((u32)v << sh));
}
static inline f32 nt_rdf(u32 a) { u32 w = nt_rd32(a); f32 f; memcpy(&f, &w, 4); return f; }
static inline void nt_wrf(u32 a, f32 f) { u32 w; memcpy(&w, &f, 4); nt_wr32(a, w); }

#ifdef PROFILE_TYPES_H
/* The profile chain of profile_types.h for the slot at N64 address `slot`: the three records and the NlProfile parsed from the
 * 0x810 bytes the chain ends at (read from the image of the case). Read-only: nothing is written back. */
static inline const ProfileOwner *nat_profile_owner_view(u32 slot)
{
    ProfileOwner *ow = (ProfileOwner *)calloc(1, sizeof *ow);
    ProfileObject *ob = (ProfileObject *)calloc(1, sizeof *ob);
    ProfileResource *rs = (ProfileResource *)calloc(1, sizeof *rs);
    NlProfile *pf = (NlProfile *)calloc(1, sizeof *pf);
    u32 obj = slot ? nat_peek_u32(slot) : 0;           /* no slot (a player without a profile handle): no object; address 0 holds the exception vectors in the live memory */
    u32 handle = obj ? nat_peek_u32(obj + 44) : 0;
    u32 fields = handle ? nat_peek_u32(handle) : 0;
    u8 bytes[NL_PROFILE_SIZE];
    u32 i;

    for (i = 0; i < NL_PROFILE_SIZE; i += 4) {
        u32 w = fields ? nat_peek_u32(fields + i) : 0;
        bytes[i] = (u8)(w >> 24); bytes[i + 1] = (u8)(w >> 16); bytes[i + 2] = (u8)(w >> 8); bytes[i + 3] = (u8)w;
    }
    nl_profile_parse(pf, bytes, sizeof bytes);
    rs->fields = fields ? pf : NULL;
    rs->fields_n64 = fields;
    ob->resource = handle ? rs : NULL;
    ob->note_n64 = obj ? nat_peek_u32(obj + 8) : 0;
    ow->object = obj ? ob : NULL;
    return ow;
}

/* Writes the profile of a view back to the state: the words of the image that differ from the serialized profile are stored (a writer of the profile calls this
 * after the function; the reader views never need it). */
static inline void nat_profile_store(const ProfileOwner *owner)
{
    const ProfileResource *rs;
    u8 bytes[NL_PROFILE_SIZE];
    u32 i;

    if (owner == NULL || owner->object == NULL || owner->object->resource == NULL || owner->object->resource->fields == NULL)
        return;
    rs = owner->object->resource;
    nl_profile_serialize(rs->fields, bytes, sizeof bytes);
    for (i = 0; i < NL_PROFILE_SIZE; i += 4) {
        u32 w = (u32)bytes[i] << 24 | (u32)bytes[i + 1] << 16 | (u32)bytes[i + 2] << 8 | bytes[i + 3];

        if (w != nat_peek_u32(rs->fields_n64 + i))
            nat_poke_u32(rs->fields_n64 + i, w);
    }
}

/* The same chain from the object (the word the slot holds): ProfileObject -> resource -> NlProfile. NULL for object 0. A handle of 0
 * gives an object with no resource. */
static inline const ProfileObject *nat_profile_object_view(u32 obj)
{
    ProfileObject *ob;
    ProfileResource *rs;
    NlProfile *pf;
    u32 handle, fields, i;
    u8 bytes[NL_PROFILE_SIZE];

    if (obj == 0)
        return NULL;
    ob = (ProfileObject *)calloc(1, sizeof *ob);
    handle = nat_peek_u32(obj + 44);
    if (handle == 0)
        return ob;
    rs = (ProfileResource *)calloc(1, sizeof *rs);
    pf = (NlProfile *)calloc(1, sizeof *pf);
    fields = nat_peek_u32(handle);
    for (i = 0; i < NL_PROFILE_SIZE; i += 4) {
        u32 w = fields ? nat_peek_u32(fields + i) : 0;
        bytes[i] = (u8)(w >> 24); bytes[i + 1] = (u8)(w >> 16); bytes[i + 2] = (u8)(w >> 8); bytes[i + 3] = (u8)w;
    }
    nl_profile_parse(pf, bytes, sizeof bytes);
    rs->fields = fields ? pf : NULL;
    rs->fields_n64 = fields;
    ob->note_n64 = nat_peek_u32(obj + 8);
    ob->resource = rs;
    return ob;
}
#endif
#endif
