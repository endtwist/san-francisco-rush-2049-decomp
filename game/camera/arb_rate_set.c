/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : arb_rate_set
 *   ROM addr : 0x800A5908   size: 312 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w3d/arb_rate_set/best.c:arb_rate_set (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/camera/arb_rate_set.c. */
#include "pp_rt.h"

void pp_arb_rate_set(s32 index, u32 first, u32 bounds, f32 horizontal, f32 vertical, f32 width, f32 height, f32 near_plane, f32 far_plane);

/* arb_rate_set @ 0x800A5908: mechanically ported by port.py */
void pp_arb_rate_set(s32 index, u32 first, u32 bounds, f32 horizontal, f32 vertical, f32 width, f32 height, f32 near_plane, f32 far_plane)
{
    {
        pp_st_u32(0x8017A510u + (u32)index * 72u + 0 /*Descriptor72.first*/, first);
        pp_st_u32(0x8017A510u + (u32)index * 72u + 4 /*Descriptor72.bounds*/, bounds);
        pp_st_f32(0x8017A510u + (u32)index * 72u + 56 /*Descriptor72.zoom*/, 2.5f);
        pp_st_f32(0x8017A510u + (u32)index * 72u + 60 /*Descriptor72.fog*/, 2.0e3f);
        pp_st_f32(0x80151AA0u, 2.0e3f);
        pp_st_s16(0x8011EA30u + 0 /*Viewport16.scale*/ + 0 * 2u, pp_f2i_s16(width * (f32)2));
        pp_st_s16(0x8011EA30u + 8 /*Viewport16.translate*/ + 0 * 2u, pp_f2i_s16(near_plane * (f32)2));
        pp_st_s16(0x8011EA30u + 0 /*Viewport16.scale*/ + 1 * 2u, pp_f2i_s16(height * (f32)2));
        pp_st_s16(0x8011EA30u + 8 /*Viewport16.translate*/ + 1 * 2u, pp_f2i_s16(far_plane * (f32)2));
        pp_call_i(0x800A5744u, "iffffff", "exhaust_smoke_effect", 7, pp_ai((u32)index), pp_af(horizontal), pp_af(vertical), pp_af(width), pp_af(height), pp_af(near_plane), pp_af(far_plane));
        pp_st_s16(0x8017A510u + (u32)index * 72u + 64 /*Descriptor72.range_start*/, 1000);
        pp_st_s16(0x8017A510u + (u32)index * 72u + 66 /*Descriptor72.range_end*/, 999);
        pp_st_u8(0x8017A510u + (u32)index * 72u + 68 /*Descriptor72.red*/, 0);
        pp_st_u8(0x8017A510u + (u32)index * 72u + 69 /*Descriptor72.green*/, 0);
        pp_st_u8(0x8017A510u + (u32)index * 72u + 70 /*Descriptor72.blue*/, 0);
        pp_st_u8(0x8017A510u + (u32)index * 72u + 71 /*Descriptor72.alpha*/, 255);
        pp_call_v(0x800A5560u, "i", "func_800A5560", 1, pp_ai((u16)(((pp_ld_u8(0x8017A510u + (u32)index * 72u + 68 /*Descriptor72.red*/) << 8) & 63488) | ((pp_ld_u8(0x8017A510u + (u32)index * 72u + 69 /*Descriptor72.green*/) << 3) & 1984) | ((pp_ld_u8(0x8017A510u + (u32)index * 72u + 70 /*Descriptor72.blue*/) >> 2) & 62) | (1 & 1))));
    }
}

PPRet pp_thunk_arb_rate_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_arb_rate_set((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f, a[8].v.f);
    return r;
}
const PPPortInfo pp_info_arb_rate_set = { "arb_rate_set", 0x800A5908u, "iiiffffff", 'v', 32, pp_thunk_arb_rate_set, 'g' };
