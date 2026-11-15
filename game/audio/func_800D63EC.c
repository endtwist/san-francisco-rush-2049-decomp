/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800D63EC
 *   ROM addr : 0x800D63EC   size: 324 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w11h/func_800D63EC/best.c:func_800D63EC (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800D63EC.c. */
#include "pp_rt.h"

u32 pp_func_800D63EC(u32 a, u32 b, u32 c, u32 d);

/* func_800D63EC @ 0x800D63EC: mechanically ported by port.py */
u32 pp_func_800D63EC(u32 a, u32 b, u32 c, u32 d)
{
    {
        u32 packet;
        u32 result;
        if ((!pp_ld_u32(0x8011025Cu)))
            return ((u32)((-1)));
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (packet = (u32)(((u32)(pp_ld_u32((0x80146170u + 8 /*List.head*/))))));
        pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(0x80146170u)), pp_ai((u32)((packet + 0 /*Packet.link*/))));
        pp_st_u8((packet + 8 /*Packet.type*/), ((u8)(0)));
        (result = (u32)(packet));
        pp_st_f32(((packet + 12 /*Packet.a*/) + 0 /*Vec3.x*/), pp_ld_f32((a + 0 /*Vec3.x*/)));
        pp_st_f32(((packet + 12 /*Packet.a*/) + 4 /*Vec3.y*/), pp_ld_f32((a + 4 /*Vec3.y*/)));
        pp_st_f32(((packet + 12 /*Packet.a*/) + 8 /*Vec3.z*/), pp_ld_f32((a + 8 /*Vec3.z*/)));
        pp_st_f32(((packet + 24 /*Packet.b*/) + 0 /*Vec3.x*/), pp_ld_f32((b + 0 /*Vec3.x*/)));
        pp_st_f32(((packet + 24 /*Packet.b*/) + 4 /*Vec3.y*/), pp_ld_f32((b + 4 /*Vec3.y*/)));
        pp_st_f32(((packet + 24 /*Packet.b*/) + 8 /*Vec3.z*/), pp_ld_f32((b + 8 /*Vec3.z*/)));
        pp_st_f32(((packet + 36 /*Packet.c*/) + 0 /*Vec3.x*/), pp_ld_f32((c + 0 /*Vec3.x*/)));
        pp_st_f32(((packet + 36 /*Packet.c*/) + 4 /*Vec3.y*/), pp_ld_f32((c + 4 /*Vec3.y*/)));
        pp_st_f32(((packet + 36 /*Packet.c*/) + 8 /*Vec3.z*/), pp_ld_f32((c + 8 /*Vec3.z*/)));
        pp_st_f32(((packet + 48 /*Packet.d*/) + 0 /*Vec3.x*/), pp_ld_f32((d + 0 /*Vec3.x*/)));
        pp_st_f32(((packet + 48 /*Packet.d*/) + 4 /*Vec3.y*/), pp_ld_f32((d + 4 /*Vec3.y*/)));
        pp_st_f32(((packet + 48 /*Packet.d*/) + 8 /*Vec3.z*/), pp_ld_f32((d + 8 /*Vec3.z*/)));
        pp_call_v(0x80091FBCu, "iii", "func_80091FBC", 3, pp_ai((u32)(0x80146188u)), pp_ai((u32)((packet + 0 /*Packet.link*/))), pp_ai((u32)(pp_ld_u32((0x80146188u + 8 /*List.head*/)))));
        pp_st_u8((packet + 9 /*Packet.ready*/), ((u8)(1)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return result;
    }
}

PPRet pp_thunk_func_800D63EC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800D63EC((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D63EC = { "func_800D63EC", 0x800D63ECu, "iiii", 'i', 32, pp_thunk_func_800D63EC, 'g' };
