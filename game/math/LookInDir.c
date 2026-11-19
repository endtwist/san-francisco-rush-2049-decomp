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
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"

#undef LookInDir   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void LookInDir(const f32 *dir, f32 (*m)[3]);

/* Callees that are still ROM-address calls: vector_copy_scale (0x8008B474) and vec3_length (0x8008B3C8) take N64 addresses.
 * Until they are converted these two shims turn the pointers into addresses and keep the state the callee sees and the
 * rows of m in step (nat_alias_*). The converted callees take the pointers directly and the shims go. */
static void callee_vector_copy_scale(f32 *src, f32 *dst)
{
    u32 s = nat_map_n64(src);
    u32 d = nat_map_n64(dst);
    nat_alias_flush();
    vector_copy_scale(s, d);
    nat_alias_refresh();
}

static f32 callee_vec3_length(const f32 *v)
{
    u32 a = nat_map_n64(v);
    f32 len;
    nat_alias_flush();
    len = vec3_length(a);
    nat_alias_refresh();
    return len;
}

/* LookInDir @ 0x8008B4C4 */
void LookInDir(const f32 *dir, f32 (*m)[3])
{
    f32 len;
    f32 inv;
    m[2][0] = dir[0];
    m[2][1] = dir[1];
    m[2][2] = dir[2];
    callee_vector_copy_scale(m[2], m[2]);
    m[0][0] = dir[2];
    m[0][1] = 0.0f;
    m[0][2] = -dir[0];
    len = callee_vec3_length(m[0]);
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
    f32 dir[3], m[3][3];
    nat_words_get(a[0].v.i, dir, 3);
    nat_words_get(a[1].v.i, m, 9);
    nat_alias_add(m, 9, a[1].v.i);
    LookInDir(dir, m);
    nat_alias_end();
    return r;
}
const PPPortInfo pp_info_LookInDir = { "LookInDir", 0x8008B4C4u, "ii", 'v', 32, pp_thunk_LookInDir, 'g' };
