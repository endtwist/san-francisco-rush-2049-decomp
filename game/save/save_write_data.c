/* gamecore/wave2/ui/overrides/save_write_data.c — HAND decompilation (wave-2 ui).
 *   ROM addr : 0x800AF06C   size: 1200 bytes
 *   started from: nothing usable (game.c draft: 1 parameter, none of the ROM's callees;
 *                 work/ attempt: empty stub)
 *   what it is (historical name): spawn an effect record pair for car `*(s16 *)src`
 *     (attach = a1 != 0) or at the point src[0..2] (a1 == 0), with intensity a2 and an
 *     optional camera-track cue (a3 != 0). In the replay/demo state
 *     (0x80156994 == 0 and 0 <= 0x8014978C < 6) it delegates to func_80090308, which
 *     takes the car index from its caller's a0 home slot (ROM-callee map "sp+0").
 *   Written instruction by instruction from tools/port2/ui/mipsdis.py save_write_data.
 * validated by the oracle (gamecore/wave2/ui/test.sh). */
#include "pp_rt.h"

void pp_save_write_data(u32 src, s32 attach, f32 level, s32 cue);

#define FREELIST 0x801391F0u               /* singly linked list of active records */
#define CARS     0x80152818u               /* 0x3B8-byte car records */

void pp_save_write_data(u32 src, s32 attach, f32 level, s32 cue)
{
    u32 rec, slot;
    s32 v0;

    if (pp_ld_s8(0x80156994u) == 0) {
        s32 m = pp_ld_s8(0x8014978Cu);
        if (m >= 0 && m < 6) {
            pp_call_v(0x80090308u, "i", "func_80090308", 1, pp_ai((u32)(s32)pp_ld_s16(src)));
            return;
        }
    }
    if (attach != 0 && pp_ld_s16(0x8014A108u) < 4) {
        u32 saved = pp_ld_u32(0x8011B554u);
        s16 car = pp_ld_s16(src);
        u32 t0 = pp_call_i(0x80090284u, "", "func_80090284", 0);
        if (t0 != 0) {
            u32 v1 = 0x80154FD8u + (u32)(s32)car * 60u;
            u32 cr;
            s32 h, nh;
            pp_st_u32(t0 + 0x14, 0x80090B68u);
            pp_st_s16(t0 + 8, car);
            pp_st_f32(t0 + 0x10, pp_ld_f32(0x801543CCu));
            pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x8011418Cu), pp_ai(v1 + 4));
            cr = CARS + (u32)(s32)pp_ld_s16(t0 + 8) * 0x3B8u;   /* ROM reloads the index from 0x14a(sp) */
            cr = CARS + (u32)(s32)car * 0x3B8u;
            h = pp_ld_s32(v1);
            pp_st_f32(v1 + 0x28, pp_ld_f32(cr + 0x8));
            pp_st_f32(v1 + 0x2C, pp_ld_f32(cr + 0xC));
            pp_st_f32(v1 + 0x30, pp_ld_f32(cr + 0x10));
            if (h != -1)
                pp_call_v(0x80090088u, "iii", "entity_spawn_callback", 3, pp_ai((u32)(s32)(s16)h), pp_ai(0), pp_ai(0));
            nh = (s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai(pp_ld_u16(0x80142906u)), pp_ai(v1 + 4),
                                pp_ai((u32)-1), pp_ai(0x42000u));
            pp_st_s32(v1, nh);
            pp_st_u8(v1 + 0x34, 0xF0);
            pp_st_u8(v1 + 0x35, 0);
            pp_st_u32(0x8012E73Cu + (u32)nh * 68u, saved);
            pp_st_f32(v1 + 0x38, pp_ld_f32(0x80123C00u));
            pp_st_u32(t0, pp_ld_u32(FREELIST));
            pp_st_u32(FREELIST, t0);
        }
    }
    rec = pp_call_i(0x80090284u, "", "func_80090284", 0);
    if (rec == 0)
        return;
    slot = pp_ld_u32(0x8013C238u + (u32)(s32)pp_ld_s16(0x8013C094u) * 4u);
    pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(0x8011418Cu), pp_ai(slot));
    pp_st_u32(rec + 0x14, 0x800908A0u);
    pp_st_f32(rec + 0x10, pp_ld_f32(0x80123C04u));
    if (attach != 0) {
        u32 cr;
        pp_st_s16(rec + 8, pp_ld_s16(src));
        cr = CARS + (u32)(s32)pp_ld_s16(rec + 8) * 0x3B8u;
        pp_st_f32(slot + 0x24, pp_ld_f32(cr + 0x8));
        cr = CARS + (u32)(s32)pp_ld_s16(rec + 8) * 0x3B8u;
        pp_st_f32(slot + 0x28, pp_ld_f32(cr + 0xC));
        cr = CARS + (u32)(s32)pp_ld_s16(rec + 8) * 0x3B8u;
        pp_st_f32(slot + 0x2C, pp_ld_f32(cr + 0x10));
    } else {
        pp_st_s16(rec + 8, -1);
        pp_st_f32(slot + 0x24, pp_ld_f32(src + 0));
        pp_st_f32(slot + 0x28, pp_ld_f32(src + 4));
        pp_st_f32(slot + 0x2C, pp_ld_f32(src + 8));
    }
    pp_st_s16(rec + 4, 0);
    v0 = (s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai(pp_ld_u16(0x80142908u)), pp_ai(slot),
                        pp_ai((u32)-1), pp_ai(0x50000u));
    pp_st_s16(rec + 6, (s16)v0);
    pp_st_u32(rec, pp_ld_u32(FREELIST));
    pp_st_u32(FREELIST, rec);
    pp_st_f32(0x8012E70Cu + (u32)(s32)pp_ld_s16(rec + 6) * 68u, level);
    pp_st_s16(0x8013C094u, (s16)(pp_ld_s16(0x8013C094u) + 1));
    if (pp_ld_s16(0x8013C094u) >= 50)
        pp_st_s16(0x8013C094u, 0);
    if (cue == 0)
        return;
    {
        s32 kind;
        if (1.0f <= level) kind = 0x2D;
        else kind = (0.5f <= level) ? 0x45 : 0x2F;
        if (pp_ld_s8(0x8010FFC0u) == 0)
            return;
        if (kind == -1)
            return;
        pp_call_v(0x800AED64u, "iiffffiiii", "camera_target_track", 10, pp_ai(slot + 0x24), pp_ai(0x801141B0u),
                  pp_af(400.0f), pp_af(0.0f), pp_af(1.0f), pp_af(0.0f), pp_ai((u32)kind),
                  pp_ai((u32)(s32)pp_ld_s16(rec + 6)), pp_ai(0), pp_ai(0x80));
    }
}

PPRet pp_thunk_save_write_data(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_save_write_data((u32)a[0].v.i, (s32)a[1].v.i, (f32)a[2].v.f, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_save_write_data = { "save_write_data", 0x800AF06Cu, "iifi", 'v', 32, pp_thunk_save_write_data, 'o' };
