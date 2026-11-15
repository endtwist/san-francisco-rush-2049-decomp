/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : physics_velocity_integrate_b
 *   ROM addr : 0x8008B964   size: 288 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/func_8008B640/group.c (byte-matched; lock src/blob/groups/func_8008B640/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/physics_velocity_integrate_b.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_model_bounds_calc(s32 flag, u32 obj);
static s32 pp_rand(void);
static f32 pp_Random(f32 max);
static u32 pp_model_mat(s16 idx);
static void pp_func_8008B640(s32 idx, f32 x, f32 y, f32 z, f32 nx, f32 ny, f32 nz);
static void pp_physics_velocity_integrate_a(u32 ipa_s1, s32 arg1, s32 ipa_s2, f32 ipa_f20, f32 ipa_f22, f32 ipa_f24, s16 arg0);
void pp_physics_velocity_integrate_b(u32 arg0, s16 arg1);

static /* model_bounds_calc @ 0x8008B26C: mechanically ported by port.py */
s32 pp_model_bounds_calc(s32 flag, u32 obj)
{
    {
        if (flag)
            {
                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s16((obj + 6 /*.model*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
            }
        else
            {
                pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16((obj + 6 /*.model*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
            }
        return flag;
    }
}

static /* rand @ 0x00000000: mechanically ported by port.py */
s32 pp_rand(void)
{
    {
        pp_st_s32(0x8011735Cu, ((pp_ld_s32(0x8011735Cu) * 1103515245) + 12345));
        return (((pp_ld_s32(0x8011735Cu) >> 16)) & 32767);
    }
}

static /* Random @ 0x00000000: mechanically ported by port.py */
f32 pp_Random(f32 max)
{
    {
        f32 rannum;
        (rannum = (f32)((((((f32)(((pp_rand() & 32767)))) * max)) / 0x1.0000000000000p+15f)));
        return rannum;
    }
}

static /* model_mat @ 0x00000000: mechanically ported by port.py */
u32 pp_model_mat(s16 idx)
{
    {
        return pp_ld_u32((((((u32)(0x8012E708u))) + (u32)(idx) * 68u) + 0 /*.m*/));
    }
}

static /* func_8008B640 @ 0x8008B640: mechanically ported by port.py */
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

static /* physics_velocity_integrate_a @ 0x8008B69C: mechanically ported by port.py */
void pp_physics_velocity_integrate_a(u32 ipa_s1, s32 arg1, s32 ipa_s2, f32 ipa_f20, f32 ipa_f22, f32 ipa_f24, s16 arg0)
{
    {
        u32 car;
        s16 t;
        u32 m;
        (car = (u32)((0x80152818u + (u32)(pp_ld_s16((ipa_s1 + 8 /*.player*/))) * 952u)));
        if (((((s32)(arg0)) != 0) && (!((pp_ld_s32(0x801174B4u) & 8)))))
            {
                if ((((s32)(pp_ld_s16((ipa_s1 + 4 /*.state*/)))) < 0))
                    {
                        if ((arg1 == 0))
                            {
                                goto reload;
                            }
                        pp_st_s16((ipa_s1 + 4 /*.state*/), ((s16)(0)));
                        pp_func_8008B640(((s32)(pp_ld_s16((ipa_s1 + 6 /*.model*/)))), pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((164)) * 1u))))), pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((168)) * 1u))))), pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((172)) * 1u))))), ipa_f20, ipa_f22, ipa_f24);
                        (t = (s16)(((s16)(pp_f2i_s32(pp_ld_f32(((0x8014A640u + (u32)(pp_ld_s16((ipa_s1 + 8 /*.player*/))) * 2056u) + 0 /*.v*/)))))));
                        if ((((s32)(t)) < 100))
                            {
                                (m = (u32)(pp_model_mat(pp_ld_s16((ipa_s1 + 6 /*.model*/)))));
                                pp_call_v(0x8008B32Cu, "iif", "func_8008B32C", 3, pp_ai((u32)(m)), pp_ai((u32)(m)), pp_af((((f32)(t)) / 0x1.9000000000000p+6f)));
                            }
                    }
                else
                    if ((arg1 != 0))
                        {
                            pp_func_8008B640(((s32)(pp_ld_s16((ipa_s1 + 6 /*.model*/)))), pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((164)) * 1u))))), pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((168)) * 1u))))), pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((172)) * 1u))))), ipa_f20, ipa_f22, ipa_f24);
                            (t = (s16)(((s16)(pp_f2i_s32(pp_ld_f32(((0x8014A640u + (u32)(pp_ld_s16((ipa_s1 + 8 /*.player*/))) * 2056u) + 0 /*.v*/)))))));
                            if ((((s32)(t)) < 100))
                                {
                                    (m = (u32)(pp_model_mat(pp_ld_s16((ipa_s1 + 6 /*.model*/)))));
                                    pp_call_v(0x8008B32Cu, "iif", "func_8008B32C", 3, pp_ai((u32)(m)), pp_ai((u32)(m)), pp_af((((f32)(t)) / 0x1.9000000000000p+6f)));
                                }
                            pp_st_s16((ipa_s1 + 4 /*.state*/), ((s16)((((s32)(pp_ld_s16((ipa_s1 + 4 /*.state*/)))) + 1))));
                            if ((((s32)(pp_ld_s16((ipa_s1 + 4 /*.state*/)))) >= 3))
                                {
                                    pp_st_s16((ipa_s1 + 4 /*.state*/), pp_f2i_s16((pp_Random(0x1.0000000000000p+2f) + 0x1.0000000000000p+1f)));
                                }
                        }
                    else
                        if ((((s32)(pp_ld_s16((ipa_s1 + 4 /*.state*/)))) >= 4))
                            {
                                pp_st_s16((ipa_s1 + 4 /*.state*/), ((s16)(3)));
                            }
                        else
                            {
                                pp_st_s16((ipa_s1 + 4 /*.state*/), ((s16)((((s32)(pp_ld_s16((ipa_s1 + 4 /*.state*/)))) - 1))));
                            }
                if ((((s32)(pp_ld_s16((ipa_s1 + 4 /*.state*/)))) >= 6))
                    {
                        pp_st_s16((ipa_s1 + 4 /*.state*/), ((s16)(5)));
                    }
                if ((pp_model_bounds_calc((((s32)(pp_ld_s16((ipa_s1 + 4 /*.state*/)))) >= 0), ipa_s1) != 0))
                    {
                        ((s32)pp_call_i(0x8008B000u, "iii", "func_8008B000", 3, pp_ai((u32)(((s32)(pp_ld_u16((0x801427C0u + (u32)(ipa_s2) * 2u)))))), pp_ai((u32)(((s16)(0)))), pp_ai((u32)(((s32)(pp_ld_u16((0x80161368u + (u32)(pp_ld_s16((ipa_s1 + 4 /*.state*/))) * 2u))))))));
                        return;
                    }
            }
reload:
        pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16((ipa_s1 + 6 /*.model*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
        pp_st_s16((ipa_s1 + 4 /*.state*/), ((s16)((-1))));
    }
}

/* physics_velocity_integrate_b @ 0x8008B964: mechanically ported by port.py */
void pp_physics_velocity_integrate_b(u32 arg0, s16 arg1)
{
    {
        u32 car;
        s16 lvl;
        s32 t;
        (car = (u32)((0x80152818u + (u32)(pp_ld_s16((arg0 + 8 /*.player*/))) * 952u)));
        (lvl = (s16)(((s16)(pp_f2i_s32(pp_ld_f32(((u32)((((u32)(((u32)(((((((u32)(0x8014A250u))) + (u32)(pp_ld_s16((arg0 + 8 /*.player*/))) * 2056u)))))) + (u32)((1008)) * 1u))))))))));
        (t = (s32)(((s32)(pp_ld_s8(((u32)((((u32)(((u32)(((((((u32)(0x8014A250u))) + (u32)(pp_ld_s16((arg0 + 8 /*.player*/))) * 2056u)))))) + (u32)((1601)) * 1u)))))))));
        pp_physics_velocity_integrate_a(arg0, ((((s32)(lvl)) >= 13) && (((t != 0) || (((pp_ld_s32(((u32)((((u32)(((u32)(car))) + (u32)((232)) * 1u))))) & 2048)) != 0)))), 194, 0x0.0p+0f, (pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((216)) * 1u))))) + (((t != 0) ? 0x1.0000000000000p+1f : pp_ld_f32(((u32)((((u32)(((u32)(((((((u32)(0x8014A250u))) + (u32)(pp_ld_s16((arg0 + 8 /*.player*/))) * 2056u)))))) + (u32)((1348)) * 1u)))))))), (pp_ld_f32(((u32)((((u32)(((u32)(car))) + (u32)((220)) * 1u))))) - 0x1.0000000000000p+1f), arg1);
    }
}

PPRet pp_thunk_physics_velocity_integrate_b(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_physics_velocity_integrate_b((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_physics_velocity_integrate_b = { "physics_velocity_integrate_b", 0x8008B964u, "ii", 'v', 32, pp_thunk_physics_velocity_integrate_b, 'g' };
