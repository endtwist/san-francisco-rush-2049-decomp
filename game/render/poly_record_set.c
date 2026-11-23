/*
 * poly_record_set — fills in an 88-byte polygon record.
 *
 * Stores `count` (kept if zero), `flags` (kept if zero) and, when `indexed`, the
 * texture index `parameter` with flag 0x400. For a textured record it looks the
 * texture up (the texture lists, parameter >> 10 and & 1023, 36-byte entries) and
 * sets each vertex's s, t to the corners of the texture, honouring the texture's
 * flip flags; vertices 4-7 of the corner table (the mirrored order) are used when
 * the mirror flag is nonzero and the record has flag 0x80. `positions` copies
 * x, y, z from a float triple array, times 16 (flag 0x4000: x and y copied as
 * they are, z untouched), and `color` copies one colour word into every vertex.
 * A record holds up to four 20-byte vertices from +8.
 *
 * ROM: 0x8008C074 (1232 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/ptr_placeholders.h"
#include "native/loaders/nl_objs.h"
#include "poly_native.h"
#include "thunk_words.h"

void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed);

/* The texture coordinate (s, t) of corner `corner` (0 to 3; the mirrored order 4 to 7 is 1, 0, 3, 2) of a texture of `width` x `height` texels, in
 * 10.5 fixed point: the far edge (size << 6, less a half texel) or the near one (size << 5, less a half texel, or 0 when flipped). */
static void texture_corner(const NlTexture *texture, s32 corner, s16 *s, s16 *t)
{
    s32 pattern = corner < 4 ? corner : ((corner & 3) ^ 1);
    s32 flip_s = (texture->flags & 65536) != 0;
    s32 flip_t = (texture->flags & 131072) != 0;
    s32 far_s = pattern == 0 || pattern == 3;    /* the corner on the high-s side */
    s32 far_t = pattern == 0 || pattern == 1;    /* the corner on the high-t side */

    if (far_s)
        *s = (s16)(flip_s ? texture->width << 5 : (texture->width << 6) - 16);
    else
        *s = (s16)(flip_s ? 0 : (texture->width << 5) - 16);
    if (far_t)
        *t = (s16)(flip_t ? texture->height << 5 : (texture->height << 6) - 16);
    else
        *t = (s16)(flip_t ? 0 : (texture->height << 5) - 16);
}

/* Fills polygon record `record`: the vertex count and flags (kept when 0), the texture parameter (when `indexed`), then for each of `count`
 * vertices its texture coordinates (a textured record), position (`positions`, times 16 unless flag 0x4000, which copies x and y and keeps z) and
 * colour (*color). At most four vertices fit the record. */
void poly_record_set(s32 record, s32 count, const Vec3 *positions, u16 parameter, const u32 *color, u16 flags, s32 indexed)
{
    const NlTexture *texture = NULL;
    s32 i;

    if (count == 0)
        count = POLY_RECORD(record).count;
    else
        POLY_RECORD(record).count = (s16)count;
    if (flags)
        POLY_RECORD(record).flags = flags;
    if (indexed) {
        POLY_RECORD(record).parameter = parameter;
        POLY_RECORD(record).flags |= 1024;
    }
    if (POLY_RECORD(record).flags & 1024) {
        const arr_80151AE8_t *list = &NAT_AT(arr_80151AE8, POLY_RECORD(record).parameter >> 10);

        texture = list->first + (POLY_RECORD(record).parameter & 1023);
    }
    for (i = 0; i < count; i++) {
        PolyVertex *vertex = poly_vertex(record, i);

        if (texture != NULL) {
            s32 corner = i;

            if (mirror_b.unk_0_0 && (POLY_RECORD(record).flags & 128))
                corner = i + 4;
            texture_corner(texture, corner, &vertex->s, &vertex->t);
        }
        if (positions != NULL) {
            if (POLY_RECORD(record).flags & 16384) {
                vertex->x = positions[i].f_0;
                vertex->y = positions[i].f_4;
            } else {
                vertex->x = positions[i].f_0 * 16.0f;
                vertex->y = positions[i].f_4 * 16.0f;
                vertex->z = positions[i].f_8 * 16.0f;
            }
        }
        if (color != NULL)
            vertex->color = *color;
    }
}

/* the thunk side of the texture list: the 36-byte texture records of a list as native records (the resource loader registers its own in the end state) */
static void texture_fill(void *host, const u8 *be)
{
    NlTexture *t = (NlTexture *)host;

    memcpy(t->name, be, 16);
    t->width = (u16)((be[16] << 8) | be[17]);
    t->height = (u16)((be[18] << 8) | be[19]);
    t->siz = be[20];
    t->fmt = be[21];
    t->palette = (s16)((be[22] << 8) | be[23]);
    t->image = NULL;
    t->flags = ((u32)be[28] << 24) | ((u32)be[29] << 16) | ((u32)be[30] << 8) | be[31];
    t->unk_20 = ((u32)be[32] << 24) | ((u32)be[33] << 16) | ((u32)be[34] << 8) | be[35];
}

static void texture_spill(u8 *be, const void *host)
{
    (void)be;
    (void)host;   /* the function does not change a texture record */
}

PPRet pp_thunk_poly_record_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s32 record = poly_record_of(a[0].v.i);
    s32 count = (s32)a[1].v.i != 0 ? (s32)a[1].v.i : POLY_RECORD(record).count;
    u16 flags_after = a[5].v.i != 0 ? (u16)a[5].v.i : POLY_RECORD(record).flags;
    u16 parameter_after = (s32)a[6].v.i != 0 ? (u16)a[3].v.i : POLY_RECORD(record).parameter;
    ThunkWords positions, color;
    ThunkArray textures;
    arr_80151AE8_t *first_list = NULL;
    NlTexture *first_saved = NULL;
    int have_textures = 0;
    const Vec3 *positions_in = NULL;
    const u32 *color_in = NULL;

    if ((s32)a[6].v.i != 0)
        flags_after |= 1024;
    if (flags_after & 1024) {
        arr_80151AE8_t *list = &NAT_AT(arr_80151AE8, parameter_after >> 10);
        u32 entries = (u32)(parameter_after & 1023) + 1;

        if (list->count > 0 && (u32)list->count > entries)
            entries = (u32)list->count;
        if (list->first != NULL) {
            first_saved = list->first;
            list->first = (NlTexture *)thunk_array_load(&textures, nat_map_n64(list->first), entries, 36, sizeof(NlTexture), texture_fill, texture_spill);
            first_list = list;
            have_textures = 1;
        }
    }
    if (a[2].v.i != 0 && count > 0 && count <= 16)
        positions_in = (const Vec3 *)thunk_words_load(&positions, a[2].v.i, (u32)(3 * count));
    if (a[4].v.i != 0)
        color_in = (const u32 *)thunk_words_load(&color, a[4].v.i, 1);
    poly_record_set(record, (s32)a[1].v.i, positions_in, (u16)a[3].v.i, color_in, (u16)a[5].v.i, (s32)a[6].v.i);
    if (have_textures) {
        thunk_array_store(&textures);
        first_list->first = first_saved;
    }
    return r;
}
const PPPortInfo pp_info_poly_record_set = { "poly_record_set", 0x8008C074u, "iiiiiii", 'v', 32, pp_thunk_poly_record_set, 'g' };
