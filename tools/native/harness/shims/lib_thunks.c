/*
 * lib_thunks — registry thunks of the library and matrix routines whose end-state C is native and typed: bsearch (game/libc/bsearch.c) and the
 * 3x3 matrix routines of game/math (mat3_copy, mat3_scale, mat3_tilt_x, mat3_turn_z, euler_to_matrix, vec3_mul_mat3_signed).
 *
 * The registry hands over N64 addresses; the words they name are copied to local arrays, the typed routine runs on them and the words that changed
 * are written back. Glue the integrator deletes with the registry (the callers call the typed routines directly).
 *
 * ROM: 0x80092C58 bsearch, 0x8008D6B0 mat3_copy, 0x8008B32C mat3_scale, 0x800B5898 mat3_tilt_x, 0x800B5940 mat3_turn_z,
 *      0x8008D764 euler_to_matrix, 0x8008C544 vec3_mul_mat3_signed
 */
#include "pp_registry.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "nat_view.h"
#include "nat_thunk_buf.h"
#include "native/nat_search.h"

/* the typed routines */
const void *nat_bsearch(const void *key, const void *base, u32 n, u32 size, NatTableCompare compare);
s32 compare_names_15(const void *key, const void *element);
void mat3_copy(const f32 *src, f32 *dst);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void euler_to_matrix(f32 (*matrix)[3], const f32 *angle);
void vec3_mul_mat3_signed(const f32 *vec, f32 *out, const f32 *mat);

/* ---- bsearch: the comparison function arrives as a ROM code address, the key and the elements as N64 addresses (texts of loader data) */
extern s32 race_load_cmp_name(const u8 *a, const u8 *b);          /* race/race_load.c (0x8009508C) */

typedef s32 (*AddressCompare)(u32 key, u32 element);

/* 0x80095120 on the addresses of the two texts */
static s32 compare_names_15_at(u32 key, u32 element)
{
    return compare_names_15(key != 0 ? nat_ptr(key) : NULL, element != 0 ? nat_ptr(element) : NULL);
}
/* the comparator the bsearch shim calls with the two names' N64 addresses (the key, a texture directory entry), for race_load_cmp_name on the names */
static s32 race_load_cmp_name_at(u32 a, u32 b)
{
    return race_load_cmp_name(a != 0 ? (const u8 *)nat_ptr(a) : NULL, b != 0 ? (const u8 *)nat_ptr(b) : NULL);
}

static AddressCompare address_comparator(u32 rom)
{
    if (rom == 0x80095120u) return compare_names_15_at;
    if (rom == 0x8009508Cu) return race_load_cmp_name_at;
    pp_fault("bsearch: comparison function outside the known set", rom);
    return NULL;
}

/* the halving of nat_bsearch on addresses: the comparators here take addresses, so the steps are repeated for them */
u32 pp_bsearch(u32 key, u32 base, u32 n, u32 size, u32 compar)
{
    AddressCompare compare;
    u32 end;
    u32 mid;
    s32 result;

    if (n == 0 || size == 0)
        return 0;
    compare = address_comparator(compar);
    end = base + n * size;
    while (n != 0) {
        mid = base + (n / 2) * size;
        result = compare(key, mid);
        if (result < 0) {
            n = n / 2;
        } else if (result > 0) {
            base = mid + size;
            n = n / 2 - ((n & 1) ? 0u : 1u);
        } else {
            return mid;
        }
    }
    if (base < end && compare(key, base) == 0)
        return base;
    return 0;
}

PPRet pp_thunk_bsearch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = pp_bsearch(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_bsearch = { "bsearch", 0x80092C58u, "iiiii", 'i', 32, pp_thunk_bsearch, 'g' };

/* ---- the matrix routines */
PPRet pp_thunk_euler_to_matrix(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], m0[3][3], ang[3];
    nat_words_get(a[0].v.i, m, 9);
    nat_words_get(a[1].v.i, ang, 3);
    memcpy(m0, m, sizeof m0);
    euler_to_matrix(m, ang);
    nat_words_put(a[0].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_euler_to_matrix = { "euler_to_matrix", 0x8008D764u, "ii", 'v', 32, pp_thunk_euler_to_matrix, 'g' };

PPRet pp_thunk_mat3_copy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 src[9], dst[9];
    nat_f32_in(src, a[0].v.i, 9);
    nat_f32_in(dst, a[1].v.i, 9);
    mat3_copy(src, dst);
    nat_f32_out(dst, a[1].v.i, 9);
    return r;
}
const PPPortInfo pp_info_mat3_copy = { "mat3_copy", 0x8008D6B0u, "ii", 'v', 32, pp_thunk_mat3_copy, 'g' };

PPRet pp_thunk_mat3_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 src[3][3], dst[3][3], dst0[3][3];
    nat_words_get(a[0].v.i, src, 9);
    nat_words_get(a[1].v.i, dst, 9);
    memcpy(dst0, dst, sizeof dst0);
    mat3_scale((const f32 (*)[3])src, dst, a[2].v.f);
    nat_words_put(a[1].v.i, dst, dst0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_scale = { "mat3_scale", 0x8008B32Cu, "iif", 'v', 32, pp_thunk_mat3_scale, 'g' };

PPRet pp_thunk_mat3_tilt_x(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], m0[3][3];
    nat_words_get(a[1].v.i, m, 9);
    memcpy(m0, m, sizeof m0);
    mat3_tilt_x(a[0].v.f, m);
    nat_words_put(a[1].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_tilt_x = { "mat3_tilt_x", 0x800B5898u, "fi", 'v', 32, pp_thunk_mat3_tilt_x, 'g' };

PPRet pp_thunk_mat3_turn_z(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], m0[3][3];
    nat_words_get(a[1].v.i, m, 9);
    memcpy(m0, m, sizeof m0);
    mat3_turn_z(a[0].v.f, m);
    nat_words_put(a[1].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_turn_z = { "mat3_turn_z", 0x800B5940u, "fi", 'v', 32, pp_thunk_mat3_turn_z, 'g' };

PPRet pp_thunk_vec3_mul_mat3_signed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 a_vec = a[0].v.i, a_out = a[1].v.i, a_mat = a[2].v.i;
    f32 vec[3], out[3], mat[9];
    f32 *o = out;
    nat_f32_in(vec, a_vec, 3);
    nat_f32_in(mat, a_mat, 9);
    if (a_out == a_vec) o = vec; else nat_f32_in(out, a_out, 3);
    vec3_mul_mat3_signed(vec, o, mat);
    nat_f32_out(o, a_out, 3);
    return r;
}
const PPPortInfo pp_info_vec3_mul_mat3_signed = { "vec3_mul_mat3_signed", 0x8008C544u, "iii", 'v', 32, pp_thunk_vec3_mul_mat3_signed, 'g' };
