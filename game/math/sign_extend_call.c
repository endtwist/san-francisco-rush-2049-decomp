/* OVERRIDE of sign_extend_call (ROM 0x8008E398, 40 bytes, subsystem game_loop) — hand-maintained.
 *   forked from: gen/game_loop/sign_extend_call.c
 *   generated-hash: e4f2c74eaab2
 *   reason: returns the v0 of 0x8008E26C: ROM 0x8008E398 is addiu sp,-0x18 / sll a2,a2,16 / sw ra / sra t6,a2,16 /
 *   jal 0x8008E26C with move a2,t6 in the delay slot / lw ra / addiu sp,+0x18 / jr ra; nothing touches v0 after
 *   the jal. Its
 *   callers store that v0: the main-menu row set-up (0x8038FFD8, boot_menu.c), the mode and players screens
 *   (boot_mode.c, boot_players.c) and the car-select set-up (fe10_carsetup.c) keep it as the row's text-object
 *   handle. The decomp types it void, so the generated port returned 0 and the boot layer ran its own
 *   substitute (boot_menu.c object_create_s16, docs/072 sec. 7, docs/126 sec. 2.4). Fixed here (docs/127 sec. 4):
 *   registry ret 'i', the substitute is gone, production runs this port.
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_sign_extend_call signature, pp_thunk_sign_extend_call and pp_info_sign_extend_call (origin 'o'). */
#include "pp_rt.h"

s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags);

/* sign_extend_call @ 0x8008E398: mechanically ported by port.py; returns the callee's v0 (see header) */
s32 pp_sign_extend_call(u32 value, u32 data, s32 index, u32 flags)
{
    {
        return ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(value)), pp_ai((u32)(data)), pp_ai((u32)(((s16)(index)))), pp_ai((u32)(flags))));
    }
}

PPRet pp_thunk_sign_extend_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sign_extend_call((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sign_extend_call = { "sign_extend_call", 0x8008E398u, "iiii", 'i', 32, pp_thunk_sign_extend_call, 'o' };
