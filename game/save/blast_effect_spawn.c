/*
 * blast_effect_spawn — spawns an effect at a car or a point, optionally with a sound.
 *
 * Arguments are a source pointer, an attach flag, a level (intensity) and a cue
 * flag. With attach set, the source's first s16 is a car index and the effect
 * follows that car; otherwise the source holds an x, y, z position. If byte
 * 0x80156994 is 0 and the track index (0x8014978C) is 0-5 it only calls
 * car_explosion_spawn with the car index. Otherwise: with attach set and the s16
 * at 0x8014A108 below 4 it builds a follow node (effect_node_alloc, a scene node
 * under the car's entry at 0x80154FD8 + car * 60); it then allocates an effect
 * record, positions a node in the ring of 50 slots (index at 0x8013C094) at the
 * car or point, scales it by level and links the record into the list at
 * 0x801391F0. With the cue flag set and the sound byte at 0x8010FFC0 nonzero it
 * plays a 3D sound: cue 0x2D for level 1.0 or more, 0x45 for 0.5 or more,
 * otherwise 0x2F.
 *
 * ROM: 0x800AF06C (1200 bytes)
 */
#include "pp_rt.h"

void pp_blast_effect_spawn(u32 src, s32 attach, f32 level, s32 cue);

#define FREELIST 0x801391F0u               /* singly linked list of active records */
#define CARS     0x80152818u               /* 0x3B8-byte car records */

void pp_blast_effect_spawn(u32 src, s32 attach, f32 level, s32 cue)
{
    u32 rec, slot;
    s32 v0;

    if (pp_ld_s8(0x80156994u) == 0) {
        s32 m = pp_ld_s8(0x8014978Cu);
        if (m >= 0 && m < 6) {
            pp_call_v(0x80090308u, "i", "car_explosion_spawn", 1, pp_ai((u32)(s32)pp_ld_s16(src)));
            return;
        }
    }
    if (attach != 0 && pp_ld_s16(0x8014A108u) < 4) {
        u32 saved = pp_ld_u32(0x8011B554u);
        s16 car = pp_ld_s16(src);
        u32 t0 = pp_call_i(0x80090284u, "", "effect_node_alloc", 0);
        if (t0 != 0) {
            u32 v1 = 0x80154FD8u + (u32)(s32)car * 60u;
            u32 cr;
            s32 h, nh;
            pp_st_u32(t0 + 0x14, 0x80090B68u);
            pp_st_s16(t0 + 8, car);
            pp_st_f32(t0 + 0x10, pp_ld_f32(0x801543CCu));
            pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(v1 + 4));
            cr = CARS + (u32)(s32)pp_ld_s16(t0 + 8) * 0x3B8u;   /* ROM reloads the index from 0x14a(sp) */
            cr = CARS + (u32)(s32)car * 0x3B8u;
            h = pp_ld_s32(v1);
            pp_st_f32(v1 + 0x28, pp_ld_f32(cr + 0x8));
            pp_st_f32(v1 + 0x2C, pp_ld_f32(cr + 0xC));
            pp_st_f32(v1 + 0x30, pp_ld_f32(cr + 0x10));
            if (h != -1)
                pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)(s32)(s16)h), pp_ai(0), pp_ai(0));
            nh = (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(pp_ld_u16(0x80142906u)), pp_ai(v1 + 4),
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
    rec = pp_call_i(0x80090284u, "", "effect_node_alloc", 0);
    if (rec == 0)
        return;
    slot = pp_ld_u32(0x8013C238u + (u32)(s32)pp_ld_s16(0x8013C094u) * 4u);
    pp_call_v(0x8008D6B0u, "ii", "mat3_copy", 2, pp_ai(0x8011418Cu), pp_ai(slot));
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
    v0 = (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(pp_ld_u16(0x80142908u)), pp_ai(slot),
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
        else kind = 0.5f <= level ? 0x45 : 0x2F;
        if (pp_ld_s8(0x8010FFC0u) == 0)
            return;
        if (kind == -1)
            return;
        pp_call_v(0x800AED64u, "iiffffiiii", "voice_play_3d", 10, pp_ai(slot + 0x24), pp_ai(0x801141B0u),
                  pp_af(400.0f), pp_af(0.0f), pp_af(1.0f), pp_af(0.0f), pp_ai((u32)kind),
                  pp_ai((u32)(s32)pp_ld_s16(rec + 6)), pp_ai(0), pp_ai(0x80));
    }
}

PPRet pp_thunk_blast_effect_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_blast_effect_spawn(a[0].v.i, (s32)a[1].v.i, a[2].v.f, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_blast_effect_spawn = { "blast_effect_spawn", 0x800AF06Cu, "iifi", 'v', 32, pp_thunk_blast_effect_spawn, 'o' };
