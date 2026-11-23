/*
 * LookInDir — builds an orthonormal basis from a direction.
 *
 * `dir` is the direction vector and `m` the 3x3 matrix to fill. Row 2 is the
 * normalised direction. Row 0 starts as (dir.z, 0, -dir.x), is normalised (or set to
 * the fixed vector at 0x801141C8 when it is shorter than 0.01, i.e. the direction
 * is vertical), row 1 is the cross product of row 2 and row 0, and row 0 is
 * recomputed as the cross product of rows 1 and 2.
 *
 * ROM: 0x8008B4C4 (380 bytes)
 *
 * `dir` may lie inside `m` (the direction a caller passes is a row of the matrix it fills): the function reads it after it has written row 2, as the ROM does, so the
 * pointers are used as given and never copied. The thunk hands both as one window of the state when they overlap.
 *
 * dc-direct: 0x8008B474=math/vector_copy_scale.c, 0x8008B3C8=math/vec3_length.c, 0x8008B424=math/vec3_inv_len.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"


void LookInDir(const f32 *dir, f32 (*m)[3]);

void pp_vector_copy_scale(const f32 *src, f32 *dst);
f32 pp_vec3_length(const f32 *v);

/* LookInDir @ 0x8008B4C4 */
void LookInDir(const f32 *dir, f32 (*m)[3])
{
    f32 len;
    f32 inv;
    m[2][0] = dir[0];
    m[2][1] = dir[1];
    m[2][2] = dir[2];
    pp_vector_copy_scale(m[2], m[2]);
    m[0][0] = dir[2];
    m[0][1] = 0.0f;
    m[0][2] = -dir[0];
    len = pp_vec3_length(m[0]);
    if (len <= 0.01f) {
        m[0][0] = math.default_dir[0];
        m[0][1] = math.default_dir[1];
        m[0][2] = math.default_dir[2];
    } else {
        inv = 1.0f / len;
        m[0][0] = m[0][0] * inv;
        m[0][1] = m[0][1] * inv;
        m[0][2] = m[0][2] * inv;
    }
    m[1][0] = m[2][1] * m[0][2] - m[2][2] * m[0][1];
    m[1][1] = m[2][2] * m[0][0] - m[2][0] * m[0][2];
    m[1][2] = m[2][0] * m[0][1] - m[2][1] * m[0][0];
    m[0][0] = m[1][1] * m[2][2] - m[1][2] * m[2][1];
    m[0][1] = m[1][2] * m[2][0] - m[1][0] * m[2][2];
    m[0][2] = m[1][0] * m[2][1] - m[1][1] * m[2][0];
}

PPRet pp_thunk_LookInDir(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 dir_n64 = a[0].v.i, m_n64 = a[1].v.i;
    f32 words[18];
    f32 dir[3];
    f32 (*m)[3];
    const f32 *d = dir;
    int overlap = dir_n64 < m_n64 + 36u && m_n64 < dir_n64 + 12u;

    if (overlap && ((dir_n64 | m_n64) & 3u) == 0) {
        /* the direction is part of the matrix (or overlaps it): the function reads it after it has written row 2, so both are one window of the state */
        u32 lo = dir_n64 < m_n64 ? dir_n64 : m_n64;
        u32 hi = dir_n64 + 12u > m_n64 + 36u ? dir_n64 + 12u : m_n64 + 36u;
        unsigned n = (hi - lo) / 4u;

        nat_words_get(lo, words, n);
        nat_alias_add(words, n, lo);
        d = words + (dir_n64 - lo) / 4u;
        m = (f32 (*)[3])(words + (m_n64 - lo) / 4u);
    } else {
        nat_words_get(dir_n64, dir, 3);
        nat_words_get(m_n64, words, 9);
        nat_alias_add(words, 9, m_n64);
        m = (f32 (*)[3])words;
    }
    LookInDir(d, m);
    nat_alias_end();
    return r;
}
const PPPortInfo pp_info_LookInDir = { "LookInDir", 0x8008B4C4u, "ii", 'v', 32, pp_thunk_LookInDir, 'g' };
