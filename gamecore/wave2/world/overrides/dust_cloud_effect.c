/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : dust_cloud_effect   ROM addr : 0x800EFEA8   size: 600 bytes
 *   source   : hand-decompiled from the ROM disassembly; all 7 candidates are stubs or
 *              different bodies (0/12). (Name is the decomp's guess: it is a HUD/menu item
 *              visibility + layout update for item `obj`; obj+0x2c low nibble = player
 *              slot, high nibble = 1: only with >=2 players, 2: only with <2 players.)
 * slot_state_setup takes its argument in s2 (ROM-callee map 800B4200 s2). Returns 1. */
#include "pp_rt.h"

#define APPLY(o) pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai(o))

s32 pp_dust_cloud_effect(u32 obj)
{
    u32 w = pp_ld_u32(obj + 0x2C);
    u32 kind = (w & 0xF0) >> 4;
    s32 idx = (s32)(w & 0xF);
    s32 n = pp_ld_s16(0x80151AD0u);
    s32 hide;
    if (kind == 1 && n >= 2) hide = 1;
    else if (kind == 2 && n < 2) hide = 1;
    else hide = !(idx < n);
    s32 cur = pp_ld_s8(obj + 0x1A);
    if (hide != cur) { pp_st_u8(obj + 0x1A, (u8)hide); APPLY(obj); cur = pp_ld_s8(obj + 0x1A); }
    if (cur != 0) { pp_st_u32(obj + 0x28, 0); return 1; }
    if (pp_ld_s8(0x8015F72Cu) == 0) hide = 1;
    else {
        s32 pl = pp_ld_s16(0x8014AA16u + (u32)idx * 0x808u);
        hide = pp_ld_s8(0x80152907u + (u32)pl * 0x3B8u) == 1;
    }
    if (hide != cur) { pp_st_u8(obj + 0x1A, (u8)hide); APPLY(obj); cur = pp_ld_s8(obj + 0x1A); }
    if (cur != 0) return 1;
    pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_v(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(pp_ld_s16(0x80151AD0u) == 1 ? 4 : 1));
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    s32 sh = (s32)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai(0x38));
    n = pp_ld_s16(0x80151AD0u);
    pp_st_u16(obj + 0xE, (u16)(pp_ld_u32(0x80115A68u + (u32)n * 32u + (u32)idx * 8u - 0x20) - (u32)sh * 2u - 2u));
    n = pp_ld_s16(0x80151AD0u);
    pp_st_u16(obj + 0x10, (u16)((u32)(n == 1) + pp_ld_u32(0x80115A68u + (u32)n * 32u + (u32)idx * 8u - 0x1C)));
    pp_st_u16(obj + 0x12, 100);
    pp_st_u8(obj + 0x18, pp_ld_u8(0x80116187u));
    APPLY(obj);
    return 1;
}

PPRet pp_thunk_dust_cloud_effect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_dust_cloud_effect(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dust_cloud_effect = { "dust_cloud_effect", 0x800EFEA8u, "i", 'i', 32, pp_thunk_dust_cloud_effect, 'o' };
