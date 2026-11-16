/* OVERRIDE of engine_rpm_calc (ROM 0x800AB70C, 68 bytes, subsystem physics) — hand-maintained.
 *   forked from: gen/physics/engine_rpm_calc.c (reference: gamecore/ported/overrides/engine_rpm_calc.c)
 *   generated-hash: 6da47fed9268
 *   reason: returns the v0 of 0x8008E26C (the text-object handle), like sign_extend_call (docs/127 sec. 5).
 *   ROM 0x800AB70C is addiu sp,-0x18 / sll t1,a2,16 / sra t6,t1,16 / sw a2,0x20(sp) / lw t2,0x28(sp) /
 *   sll a2,a3,16 / sll t8,t6,8 / sw ra / xori t9,t8,0xF00 / sra t7,a2,16 / move a2,t7 / jal 0x8008E26C with
 *   or a3,t9,t2 in the delay slot / lw ra / addiu sp,+0x18 / jr ra: nothing touches v0 after the jal. Its one
 *   caller, the car-select stat bars 0x8039E444 (jal at 0x8039E5FC, fe10_carfns2.c fe_car_stats), stores that
 *   v0 as the header object 0x803B25C8 and later writes the part matrix into that object's record
 *   (0x8012E708 + 68 h). The decomp names it engine_rpm_calc and types it void, so the generated port
 *   returned 0: the header became object 0 and the parts view's matrix went into record 0 (BAR_FGG1),
 *   which drew the long blue/green band on the car setup rows (docs/134 bug 2, docs/135). Fixed here:
 *   registry ret 'i', the handle returned.
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_engine_rpm_calc signature, pp_thunk_engine_rpm_calc and pp_info_engine_rpm_calc (origin 'o'). */
#include "pp_rt.h"

s32 pp_engine_rpm_calc(s32 arg0, s32 arg1, s16 arg2, s32 arg3, s32 arg4);

/* engine_rpm_calc @ 0x800AB70C: mechanically ported by port.py; returns the callee's v0 (see header) */
s32 pp_engine_rpm_calc(s32 arg0, s32 arg1, s16 arg2, s32 arg3, s32 arg4)
{
    {
        s16 x;
        (x = (s16)(((s16)(arg3))));
        return ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(arg0)), pp_ai((u32)(arg1)), pp_ai((u32)(((s32)(x)))), pp_ai((u32)((((((((s32)(arg2)) << 8)) ^ 3840)) | arg4)))));
    }
}

PPRet pp_thunk_engine_rpm_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_engine_rpm_calc((s32)a[0].v.i, (s32)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_engine_rpm_calc = { "engine_rpm_calc", 0x800AB70Cu, "iiiii", 'i', 32, pp_thunk_engine_rpm_calc, 'o' };
