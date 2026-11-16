/* gamecore/wave2/vehicle/overrides/entity_physics_update.c — hand fix (wave-2 vehicle).
 *   function : entity_physics_update   ROM addr 0x800908A0   size 712 bytes
 *   source   : the chosen generated candidate (gen/entity_physics_update.c:
 *              SFRush2049-decomp cloud/work/ipa-groups/codex_effect_spawner_a167/effects.c,
 *              attempt, not byte-matched; port.py 1.1 + tools/port2/vehicle passes) with ONE fix.
 *   fix      : the overlay call 0x8038A408 (image B, battle_scorch_place, hand port
 *              signature "ii") got one argument. The ROM: 0x80090A90 `lh a1, 8(a3)`
 *              (a1 = (s16)node->state, sign-extended), a1 unchanged up to 0x80090AE8
 *              `multu a1, t2`, a0 = 0x80152818 + a1*952 (+8 in the jal delay slot
 *              0x80090AFC), `jal 0x8038A408` at 0x80090AF8. So the second argument is
 *              the same (s16)node->state the address was computed from.
 *              Found by tools/port/regcheck.py (CALLSIG fewer args; docs/073 sec. 13).
 *   validation: gamecore/wave2/vehicle/test.sh (the batch's cases; the overlay call runs
 *              as resident ROM code in the oracle, so a1 is compared through its effects).
 * Bar: behavioural identity with the ROM (gamecore/wave2/vehicle/test.sh oracle). */
#include "pp_rt.h"

void pp_entity_physics_update(u32 node, s16 update);

/* entity_physics_update @ 0x800908A0: mechanically ported by port.py */
void pp_entity_physics_update(u32 node, s16 update)
{
    {
        if (pp_ld_s32(0x801170FCu))
            return;
        if (((!update) || (((((s32)(pp_ld_s16((node + 8 /*Node.state*/)))) >= 0) && (!pp_ld_s8(((0x8014A250u + (u32)(pp_ld_s16((node + 8 /*Node.state*/))) * 2056u) + 1600 /*Model2056.active*/)))))))
            {
                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(pp_ld_s16((node + 6 /*Node.id*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                pp_st_s16((node + 6 /*Node.id*/), ((s16)((-1))));
                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(node)), pp_ai((u32)(1)));
                return;
            }
        if ((((s32)(pp_ld_s16((node + 8 /*Node.state*/)))) >= 0))
            {
                pp_st_f32(((((u32)(pp_ld_u32(((0x8012E700u + (u32)(pp_ld_s16((node + 6 /*Node.id*/))) * 68u) + 8 /*Object68.data*/))))) + (u32)(9) * 4u), pp_ld_f32((((0x80152818u + (u32)(pp_ld_s16((node + 8 /*Node.state*/))) * 952u) + 8 /*Car952.pos*/) + (u32)(0) * 4u)));
                pp_st_f32(((((u32)(pp_ld_u32(((0x8012E700u + (u32)(pp_ld_s16((node + 6 /*Node.id*/))) * 68u) + 8 /*Object68.data*/))))) + (u32)(10) * 4u), pp_ld_f32((((0x80152818u + (u32)(pp_ld_s16((node + 8 /*Node.state*/))) * 952u) + 8 /*Car952.pos*/) + (u32)(1) * 4u)));
                pp_st_f32(((((u32)(pp_ld_u32(((0x8012E700u + (u32)(pp_ld_s16((node + 6 /*Node.id*/))) * 68u) + 8 /*Object68.data*/))))) + (u32)(11) * 4u), pp_ld_f32((((0x80152818u + (u32)(pp_ld_s16((node + 8 /*Node.state*/))) * 952u) + 8 /*Car952.pos*/) + (u32)(2) * 4u)));
            }
        ({ u32 _t1 = (node + 16 /*Node.value*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(pp_ld_f32(0x8002EB94u)))); });
        if (((((s32)(pp_ld_s16((node + 8 /*Node.state*/)))) < 0) || (pp_ld_f32((node + 16 /*Node.value*/)) <= 0x0.0p+0f)))
            {
                pp_st_f32((node + 16 /*Node.value*/), pp_ld_f32(0x801239C8u));
                if ((((s32)(pp_ld_s16((node + 4 /*Node.count*/)))) == 30))
                    {
                        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(pp_ld_s16((node + 6 /*Node.id*/)))), pp_ai((u32)(0)), pp_ai((u32)(0)));
                        pp_st_s16((node + 6 /*Node.id*/), ((s16)((-1))));
                        pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(node)), pp_ai((u32)(1)));
                        return;
                    }
                pp_st_u16(((0x8012E700u + (u32)(pp_ld_s16((node + 6 /*Node.id*/))) * 68u) + 20 /*Object68.texture*/), pp_ld_u16((0x80142908u + (u32)(pp_ld_s16((node + 4 /*Node.count*/))) * 2u)));
                ({ u32 _t2 = (node + 4 /*Node.count*/); s16 _o = pp_ld_s16(_t2); s16 _n = (s16)(_o + 1); pp_st_s16(_t2, _n); _o; });
                if ((((s32)(pp_ld_s16((node + 8 /*Node.state*/)))) >= 0))
                    {
                        if ((((((s32)(pp_ld_s16(0x8014A108u))) < 4) && ((((s32)(pp_ld_s8(0x80156994u))) || (((s32)(pp_ld_s8(0x8014978Cu))) >= 6)))) && (((s32)(pp_ld_s16((node + 4 /*Node.count*/)))) == 4)))
                            pp_call_v(0x8038A408u, "ii", "func_8038A408", 2, pp_ai((u32)(((0x80152818u + (u32)(pp_ld_s16((node + 8 /*Node.state*/))) * 952u) + 8 /*Car952.pos*/))), pp_ai((u32)(s32)pp_ld_s16((node + 8 /*Node.state*/))));   /* ROM: a1 = (s16)node->state */
                        if ((((s32)(pp_ld_s16((node + 4 /*Node.count*/)))) == 3))
                            pp_call_v(0x80090308u, "i", "func_80090308", 1, pp_ai((u32)(pp_ld_s16((node + 8 /*Node.state*/)))));
                    }
            }
    }
}

PPRet pp_thunk_entity_physics_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_physics_update((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_physics_update = { "entity_physics_update", 0x800908A0u, "ii", 'v', 32, pp_thunk_entity_physics_update, 'o' };
