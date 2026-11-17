/* game/objects/entity_physics_update.c — hand fix (wave-2 vehicle).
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
 *   validation: game/tests/oracle_vehicle/test.sh (the batch's cases; the overlay call runs
 *              as resident ROM code in the oracle, so a1 is compared through its effects).
 * Bar: behavioural identity with the ROM (game/tests/oracle_vehicle/test.sh oracle). */
#include "pp_rt.h"

void pp_entity_physics_update(u32 node, s16 update);

/* entity_physics_update @ 0x800908A0: mechanically ported by port.py */
void pp_entity_physics_update(u32 node, s16 update)
{
    {
        if (pp_ld_s32(0x801170FCu))
            return;
        if (!update || (pp_ld_s16(node + 8 /*Node.state*/) >= 0 && !pp_ld_s8(0x8014A250u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 2056u + 1600 /*Model2056.active*/)))
            {
                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)pp_ld_s16(node + 6 /*Node.id*/)), pp_ai(0), pp_ai(0));
                pp_st_s16(node + 6 /*Node.id*/, -1);
                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai(node), pp_ai(1));
                return;
            }
        if (pp_ld_s16(node + 8 /*Node.state*/) >= 0)
            {
                pp_st_f32(pp_ld_u32(0x8012E700u + (u32)pp_ld_s16(node + 6 /*Node.id*/) * 68u + 8 /*Object68.data*/) + 9 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 952u + 8 /*Car952.pos*/ + 0 * 4u));
                pp_st_f32(pp_ld_u32(0x8012E700u + (u32)pp_ld_s16(node + 6 /*Node.id*/) * 68u + 8 /*Object68.data*/) + 10 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 952u + 8 /*Car952.pos*/ + 1 * 4u));
                pp_st_f32(pp_ld_u32(0x8012E700u + (u32)pp_ld_s16(node + 6 /*Node.id*/) * 68u + 8 /*Object68.data*/) + 11 * 4u, pp_ld_f32(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 952u + 8 /*Car952.pos*/ + 2 * 4u));
            }
        pp_st_f32(node + 16 /*Node.value*/, pp_ld_f32(node + 16 /*Node.value*/) - pp_ld_f32(0x8002EB94u));
        if (pp_ld_s16(node + 8 /*Node.state*/) < 0 || pp_ld_f32(node + 16 /*Node.value*/) <= 0.0f)
            {
                pp_st_f32(node + 16 /*Node.value*/, pp_ld_f32(0x801239C8u));
                if (pp_ld_s16(node + 4 /*Node.count*/) == 30)
                    {
                        pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)pp_ld_s16(node + 6 /*Node.id*/)), pp_ai(0), pp_ai(0));
                        pp_st_s16(node + 6 /*Node.id*/, -1);
                        pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai(node), pp_ai(1));
                        return;
                    }
                pp_st_u16(0x8012E700u + (u32)pp_ld_s16(node + 6 /*Node.id*/) * 68u + 20 /*Object68.texture*/, pp_ld_u16(0x80142908u + (u32)pp_ld_s16(node + 4 /*Node.count*/) * 2u));
                pp_st_s16(node + 4 /*Node.count*/, (s16)(pp_ld_s16(node + 4 /*Node.count*/) + 1));
                if (pp_ld_s16(node + 8 /*Node.state*/) >= 0)
                    {
                        if (pp_ld_s16(0x8014A108u) < 4 && (pp_ld_s8(0x80156994u) || pp_ld_s8(0x8014978Cu) >= 6) && pp_ld_s16(node + 4 /*Node.count*/) == 4)
                            pp_call_v(0x8038A408u, "ii", "func_8038A408", 2, pp_ai(0x80152818u + (u32)pp_ld_s16(node + 8 /*Node.state*/) * 952u + 8 /*Car952.pos*/), pp_ai((u32)(s32)pp_ld_s16(node + 8 /*Node.state*/)));   /* ROM: a1 = (s16)node->state */
                        if (pp_ld_s16(node + 4 /*Node.count*/) == 3)
                            pp_call_v(0x80090308u, "i", "func_80090308", 1, pp_ai((u32)pp_ld_s16(node + 8 /*Node.state*/)));
                    }
            }
    }
}

PPRet pp_thunk_entity_physics_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_entity_physics_update(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_entity_physics_update = { "entity_physics_update", 0x800908A0u, "ii", 'v', 32, pp_thunk_entity_physics_update, 'o' };
