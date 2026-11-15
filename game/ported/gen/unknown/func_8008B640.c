/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008B640
 *   ROM addr : 0x8008B640   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_8008B640/group.c (byte-matched; lock src/blob/groups/func_8008B640/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008B640.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_model_mat(s16 idx);
void pp_func_8008B640(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz);

static /* model_mat @ 0x00000000: mechanically ported by port.py */
u32 pp_model_mat(s16 idx)
{
    {
        return pp_ld_u32((((((u32)(0x8012E708u))) + (u32)(idx) * 68u) + 0 /*.m*/));
    }
}

/* func_8008B640 @ 0x8008B640: mechanically ported by port.py */
void pp_func_8008B640(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz)
{
    {
        u32 v;
        (v = (u32)(pp_model_mat(((s16)(idx)))));
        pp_st_f32((v + (u32)(9) * 4u), x);
        pp_st_f32((v + (u32)(10) * 4u), y);
        pp_st_f32((v + (u32)(11) * 4u), z);
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai((u32)(((u32)((v + (u32)(9) * 4u))))), pp_ai((u32)(((u32)(v)))));
        pp_st_f32((v + (u32)(9) * 4u), nx);
        pp_st_f32((v + (u32)(10) * 4u), ny);
        pp_st_f32((v + (u32)(11) * 4u), nz);
    }
}

PPRet pp_thunk_func_8008B640(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008B640((s32)a[0].v.i, (f32)a[1].v.f, (f32)a[2].v.f, (f32)a[3].v.f, (f32)a[4].v.f, (f32)a[5].v.f, (f32)a[6].v.f);
    return r;
}
const PPPortInfo pp_info_func_8008B640 = { "func_8008B640", 0x8008B640u, "iffffff", 'v', 32, pp_thunk_func_8008B640, 'g' };
