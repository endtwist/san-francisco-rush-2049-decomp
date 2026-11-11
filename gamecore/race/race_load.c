/* gamecore/race/race_load.c — hand ports on the race-load path (snapfree lane,
 * docs/075): the code the ROM runs between the car-select confirm (request
 * 0x40000) and the first race frame, where the production build had a port
 * that cannot run under the threaded boot.
 *
 * 0x800A5BB8 (registry label "tire_compound_set"; it is the resource-slot
 * reset of every state change into a race / the front end): the generated port
 * `gamecore/wave2/vehicle/gen/tire_compound_set.c` translates the ROM's
 * busy-wait on the gfx task count (800A5C14..800A5C30: `lh t6,(v0); beqz;
 * lh t7; bnel t7,zero,self; lh t7`) as an empty C loop. On the N64 the game
 * thread spins there while the scheduler / RSP finish the in-flight task; on the
 * host the count only changes when another N64 thread runs, so the empty loop
 * never ends (the boot run hangs in the 0x40000 state change). Here the spin
 * hands hardware time on through race_load_spin_hook (the boot kernel's
 * boot_os_spin, set by the host that runs boot_run); every other statement is
 * the ROM's, in ROM order:
 *   osRecvMesg(0x80035440, sp+0x34, NOBLOCK) == -1 -> osRecvMesg(.., BLOCK)
 *   osSendMesg(0x80035440, 0, BLOCK)   (800A5C04: jal 0x800075E0 = osSendMesg)
 *   while (s16 0x8002EB70) spin
 *   0x80156990 = 0x80156CE0 = 0x801613AC = 0x80156BAC = 0x801613B4 = 0,
 *   s16 0x8015B254 = -1 (delay slot of the jal), 0x800A5A40(),
 *   f32 0x801613B8 = 1.0, s16 0x80140618 = 0, 0x801406B8 = 0x8011EA18
 *   (delay slot), 0x800A5488(),
 *   for each of the 64 resource slots 0x80156D38 + 20 i: data (+0xC) != 0 and
 *   s8 +2 == 0 -> 0x80096130(i),
 *   u8 0x80140BDC = 0; for i: data != 0 -> u8 0x80140BDC = i + 1,
 *   0x800A51E0(0), 0x800A5158().
 * Frame: 0x40 bytes (PP_FRAME_ROM), message slot at sp+0x34. */
#include "ported/rt/pp_rt.h"

void (*race_load_spin_hook)(void);
#define SPIN_NO_HOOK() pp_fault("race_load: gfx task count != 0 and no host spin hook (only the threaded boot can wait here)", 0x800A5BB8u)

static void spin_gfx_count(void)
{
    while (pp_ld_s16(0x8002EB70u) != 0) {
        if (!race_load_spin_hook)
            SPIN_NO_HOOK();
        race_load_spin_hook();
    }
}

/* 0x800A5BB8 */
void race_load_slots_reset(void)
{
    PP_FRAME_ROM(fp, 0x40);   /* frame */
    u32 msg = fp + 0x34;
    if ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80035440u), pp_ai(msg), pp_ai(0)) == -1)
        pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80035440u), pp_ai(msg), pp_ai(1));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80035440u), pp_ai(0), pp_ai(1));
    spin_gfx_count();
    pp_st_u32(0x80156990u, 0);
    pp_st_u32(0x80156CE0u, 0);
    pp_st_u32(0x801613ACu, 0);
    pp_st_u32(0x80156BACu, 0);
    pp_st_u32(0x801613B4u, 0);
    pp_st_s16(0x8015B254u, -1);
    pp_call_v(0x800A5A40u, "", "func_800A5A40", 0);
    pp_st_f32(0x801613B8u, 1.0f);
    pp_st_s16(0x80140618u, 0);
    pp_st_u32(0x801406B8u, 0x8011EA18u);
    pp_call_v(0x800A5488u, "", "func_800A5488", 0);
    for (s32 i = 0; i < 64; i++) {
        u32 s = 0x80156D38u + (u32)i * 20u;
        if (pp_ld_u32(s + 0xC) != 0 && pp_ld_s8(s + 2) == 0)
            pp_call_v(0x80096130u, "i", "func_80096130", 1, pp_ai((u32)i));
    }
    pp_st_u8(0x80140BDCu, 0);
    for (s32 i = 0; i < 64; i++)
        if (pp_ld_u32(0x80156D38u + (u32)i * 20u + 0xC) != 0) pp_st_u8(0x80140BDCu, (u8)(i + 1));
    pp_call_v(0x800A51E0u, "i", "car_damage_visual", 1, pp_ai(0));
    pp_call_v(0x800A5158u, "", "func_800A5158", 0);
}

/* ---- 0x800BB9B0 the venue (track / arena) loader --------------------------
 * (idx = venue index s8 0x8014978C: 0-5 tracks, 6-13 arenas, 14.. stunt /
 *  obstacle; async = load through the loader thread; quiet = skip the
 *  0x800BB140 start-up) -> 1 when the venue is resident and set up, 0 while a
 * requested resource is still loading (the caller 0x800FB2C8 retries next
 * frame). Progress lives in the record 0x80143A10 (s8 flags, slot words):
 *   +0x04/+0x08  resource idx+0x65 (venue world header block)   +0x05..07 seen
 *   +0x0C/+0x10  resource idx+0x78 (chunked file: WHDR/GDAT/GTLD)
 *   +0x0E        WHDR offsets relocated   +0x0F chunks looked up   +0x0D seen
 *   +0x14/+0x18  resource idx+0x8B -> data word 0x801526DC (+0x17 done)
 *   +0x1C/+0x20  resource idx+0x9E (s8 0x80152570 == 0) or idx+0xB1
 *                -> data word 0x80153F20 (+0x1F done)
 *   +0x24        the shared resources requested (synchronously, slot kind 0):
 *                unless state 0x100: 0x4C (mode 6 or an arena), then unless
 *                state 8 without the Expansion Pak (s8 0x80156994, docs/054;
 *                batch 9 called it "attract"): 0x44, then
 *                idx 0x12: 0x4E; tracks 0-5: pak ? 0x4E + (track + 0x52)
 *                : 0x4F; then 0x4D; always 0x3E; pak or venue >= 6:
 *                0x50 + 0x3D, else 0x51; 0x40; 2+ viewports: 0x42 (+0x41 when
 *                pak or venue >= 6); mode 6: 0x3F, mode 4: 0x43
 *   +0x25..27    set with +0x24      +0x00 the one-time set-up done
 * One-time set-up (first call that finds everything resident): 0x800BB834
 * ((s16) idx), 0x800BB69C(), s16 0x80149D90 = -1, the venue's table entry
 * 0x8011A924[idx] -> 0x800A473C(sp+0x34, entry), 0x80092C58(sp+0x30,
 * 0x80149818, *(*0x801497FC), 0x14, 0x8008AD48) -> 0x80149B80 = *v0,
 * 0x800AC3D8(0x80149B80, -1), 0x800AB638, 0x800B2BDC, 0x800B338C, unless
 * state 0x100 or quiet: 0x800BB140(0); 0x800B2928(!(state & 0x100)),
 * u8 0x80110680 = u8 0x80110681 = 0, 0x800BADE0, 0x800BAD58, tracks 0-5:
 * 0x800B9284; 0x800B0580, 0x800B9194, 0x800AF51C; the pak or an arena entry
 * (>= 0x8011A93C): the battle overlay's 0x8038A8CC.
 * Frame 0xA8 (ROM): sp+0x9C chunk iterator, sp+0x94 base, sp+0x34 / sp+0x30
 * out records, sp+0x20 the table entry pointer, sp+0x10 the 5th argument. */
#define VT 0x80143A10u
static u32 vt_req(s32 id, s32 async)
{
    return pp_call_i(0x80097798u, "iiiii", "resource_request", 5, pp_ai((u32)id), pp_ai(0), pp_ai((u32)async), pp_ai(0), pp_ai(0));
}
static void vt_req0(s32 id) { vt_req(id, 0); }
static void slot_touch(u32 s) { pp_call_v(0x80096288u, "iii", "func_80096288", 3, pp_ai(s), pp_ai(0), pp_ai(0)); }
static s32 slot_loaded(u32 s) { return pp_ld_s8(0x80156D39u + s * 20u); }
static u32 slot_data(u32 s) { return pp_ld_u32(0x80156D44u + s * 20u); }

/* 0x800BB9B0 */
s32 race_load_venue(s32 idx, s32 async, s32 quiet)
{
    PP_FRAME_ROM(sp, 0xA8);   /* frame */
    pp_st_u32(sp + 0xA8, (u32)idx);
    pp_st_u32(sp + 0xAC, (u32)async);   /* frame */
    pp_st_u32(sp + 0xB0, (u32)quiet);
    u32 s;
    if (pp_ld_s8(VT + 4) == 0) { pp_st_u32(VT + 8, vt_req(idx + 0x65, async)); pp_st_u8(VT + 4, 1); }
    s = pp_ld_u32(VT + 8); slot_touch(s);
    if (slot_loaded(s) == 0) return 0;
    pp_st_u8(VT + 5, 1); pp_st_u8(VT + 6, 1); pp_st_u8(VT + 7, 1);
    if (pp_ld_s8(VT + 0xC) == 0) { pp_st_u32(VT + 0x10, vt_req(idx + 0x78, async)); pp_st_u8(VT + 0xC, 1); }
    s = pp_ld_u32(VT + 0x10); slot_touch(s);
    if (slot_loaded(s) == 0) return 0;
    pp_st_u8(VT + 0xD, 1);
    if (pp_ld_s8(VT + 0xF) == 0) {
        s = pp_ld_u32(VT + 0x10); slot_touch(s);
        u32 base = slot_data(s);
        pp_st_u32(sp + 0x94, base);
        pp_call_v(0x80096C28u, "ii", "chunk_iter_init", 2, pp_ai(sp + 0x9C), pp_ai(base));
        u32 wh = pp_call_i(0x80096B5Cu, "iii", "chunk_find", 3, pp_ai(sp + 0x9C), pp_ai(0x57484452u), pp_ai(0));   /* 'WHDR' */
        pp_st_u32(0x801497FCu, wh);
        pp_st_u32(0x80149818u, wh + 4);
        base = pp_ld_u32(sp + 0x94);
        if (pp_ld_s8(VT + 0xE) == 0) {
            if ((s32)pp_ld_u32(wh) > 0) {
                s32 i = 0; u32 p = wh + 4;
                do {
                    pp_st_u32(p, pp_ld_u32(p) + base);
                    i++; p += 0x14;
                } while (i < (s32)pp_ld_u32(pp_ld_u32(0x801497FCu)));
            }
            pp_st_u8(VT + 0xE, 1);
        }
        pp_st_u32(0x80149770u, pp_call_i(0x80096B5Cu, "iii", "chunk_find", 3, pp_ai(sp + 0x9C), pp_ai(0x47444154u), pp_ai(0x80149790u)));   /* 'GDAT' */
        pp_st_u32(0x801497C0u, pp_call_i(0x80096B5Cu, "iii", "chunk_find", 3, pp_ai(sp + 0x9C), pp_ai(0x47544C44u), pp_ai(0x801497ECu)));   /* 'GTLD' */
        pp_st_u8(VT + 0xF, 1);
    }
    if (pp_ld_s8(VT + 0x14) == 0) { pp_st_u32(VT + 0x18, vt_req(idx + 0x8B, async)); pp_st_u8(VT + 0x14, 1); }
    s = pp_ld_u32(VT + 0x18); slot_touch(s);
    if (slot_loaded(s) == 0) return 0;
    pp_st_u8(VT + 0x15, 1); pp_st_u8(VT + 0x16, 1);
    if (pp_ld_s8(VT + 0x17) == 0) {
        s = pp_ld_u32(VT + 0x18); slot_touch(s);
        pp_st_u32(0x801526DCu, slot_data(s));
        pp_st_u8(VT + 0x17, 1);
    }
    if (pp_ld_s8(VT + 0x1C) == 0) {
        s32 b = pp_ld_s8(0x80152570u) ? 0xB1 : 0x9E;
        pp_st_u32(VT + 0x20, vt_req(b + idx, async)); pp_st_u8(VT + 0x1C, 1);
    }
    s = pp_ld_u32(VT + 0x20); slot_touch(s);
    if (slot_loaded(s) == 0) return 0;
    pp_st_u8(VT + 0x1D, 1); pp_st_u8(VT + 0x1E, 1);
    if (pp_ld_s8(VT + 0x1F) == 0) {
        s = pp_ld_u32(VT + 0x20); slot_touch(s);
        pp_st_u32(0x80153F20u, slot_data(s));
        pp_st_u8(VT + 0x1F, 1);
    }
    if (pp_ld_s8(VT + 0x24) == 0) {
        pp_st_u8(VT + 0x24, 1);
        u32 st = pp_ld_u32(0x801174B4u);
        if (!(st & 0x100u)) {
            if (pp_ld_s32(0x8014A110u) == 6 || (idx >= 6 && idx < 14)) { vt_req0(0x4C); st = pp_ld_u32(0x801174B4u); }
            if (!(st & 8u) || pp_ld_s8(0x80156994u) != 0) {
                vt_req0(0x44);
                if (idx == 0x12) {
                    vt_req0(0x4E);
                } else if (idx >= 0 && idx < 6) {
                    if (pp_ld_s8(0x80156994u) != 0) { vt_req0(0x4E); vt_req0(pp_ld_s8(0x8014978Cu) + 0x52); }
                    else vt_req0(0x4F);
                }
                vt_req0(0x4D);
            }
            vt_req0(0x3E);
            if (pp_ld_s8(0x80156994u) != 0 || pp_ld_s8(0x8014978Cu) >= 6) { vt_req0(0x50); vt_req0(0x3D); }
            else vt_req0(0x51);
            vt_req0(0x40);
            if (pp_ld_s16(0x80151AD0u) >= 2) {
                vt_req0(0x42);
                if (pp_ld_s8(0x80156994u) != 0 || pp_ld_s8(0x8014978Cu) >= 6) vt_req0(0x41);
            }
            s32 mode = pp_ld_s32(0x8014A110u);
            if (mode == 6) vt_req0(0x3F);
            else if (mode == 4) vt_req0(0x43);
        }
        pp_st_u8(VT + 0x25, 1); pp_st_u8(VT + 0x27, 1); pp_st_u8(VT + 0x26, 1);
    }
    if (pp_ld_s8(VT + 0) != 0) return 1;
    pp_st_u8(VT + 0, 1);
    pp_call_v(0x800BB834u, "i", "camera_lerp_position", 1, pp_ai((u32)(s32)(s16)pp_ld_s16(sp + 0xAA)));
    pp_call_v(0x800BB69Cu, "", "camera_reset", 0);
    u32 ent = 0x8011A924u + (u32)pp_ld_s32(sp + 0xA8) * 4u;
    pp_st_s16(0x80149D90u, -1);   /* 800BC0A4: lui 0x8015 + -0x6270 (load10: was 0x80159D90) */
    pp_st_u32(sp + 0x20, ent);
    pp_call_i(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai(sp + 0x34), pp_ai(pp_ld_u32(ent)));
    u32 r = pp_call_i(0x80092C58u, "iiiii", "entity_name_copy", 5, pp_ai(sp + 0x30), pp_ai(pp_ld_u32(0x80149818u)),
                      pp_ai(pp_ld_u32(pp_ld_u32(0x801497FCu))), pp_ai(0x14), pp_ai(0x8008AD48u));
    pp_st_u32(0x80149B80u, pp_ld_u32(r));
    pp_call_v(0x800AC3D8u, "ii", "differential_output", 2, pp_ai(pp_ld_u32(0x80149B80u)), pp_ai((u32)-1));
    pp_call_v(0x800AB638u, "", "func_800AB638", 0);
    pp_call_v(0x800B2BDCu, "", "func_800B2BDC", 0);
    pp_call_v(0x800B338Cu, "", "tire_sound_update", 0);
    u32 nomenu = pp_ld_u32(0x801174B4u) & 0x100u;
    if (nomenu == 0 && pp_ld_u32(sp + 0xB0) == 0) {
        pp_call_v(0x800BB140u, "i", "audio_interrupt_handler", 1, pp_ai(0));
        nomenu = pp_ld_u32(0x801174B4u) & 0x100u;
    }
    pp_call_v(0x800B2928u, "i", "sfx_position_3d", 1, pp_ai(nomenu == 0));
    pp_st_u8(0x80110680u, 0);
    pp_st_u8(0x80110681u, 0);
    pp_call_v(0x800BADE0u, "", "audio_dsp_process", 0);
    pp_call_v(0x800BAD58u, "", "audio_effect_remove", 0);
    s32 v = pp_ld_s8(0x8014978Cu);
    if (v >= 0 && v < 6) pp_call_v(0x800B9284u, "", "func_800B9284", 0);
    pp_call_v(0x800B0580u, "", "func_800B0580", 0);
    pp_call_v(0x800B9194u, "", "physics_collision_test", 0);
    pp_call_v(0x800AF51Cu, "", "camera_smooth_lerp", 0);
    if (pp_ld_s8(0x80156994u) != 0 || !(pp_ld_u32(sp + 0x20) < 0x8011A93Cu))
        pp_call_v(0x8038A8CCu, "", "battle_scorch_reset", 0);
    return 1;
}

/* ---- 0x800F6AB8 ghost-race set-up (mode 2) ---------------------------------
 * Runs only in game mode 2 (s32 0x8014A110). n = Expansion Pak (s8 0x80156994) ? 4 : 2
 * ghost slots. Once (s8 0x80114734): the slot pointer tables 0x801409F0[i] =
 * 0x80140A18 + 0x30 i and 0x80142500[i] = 0x80142530 + 0x58 i (i < n; the ROM's
 * 4-way unrolled loop stores the same words in the same order). Attract (s8
 * 0x80114650): s16 0x801543CA = s16 0x8014A108 = 1. Then, for every human
 * player i (s16 0x8014A108): the ghost record list 0x80152698[i] = 0x80140AF8 +
 * 4 i, *(0x80140AF8 + 4 i) = 0x80140B28 + 0x2C i, its +0x28 = 0x80142500 + 4 i;
 * the player's ghost header r = *(0x80142500 + 4 i): +5 = -1, +0x30 = the
 * venue's best-time word (u16 at +0xE0 of row (s8 0x80152570 ? 6 : 0) + track
 * (s8 0x8014978C) (rows of 0x60 bytes) in the player profile
 * **(*(0x8014A118 + 0x4C i + 0x48)) + 0x2C), +6 = track, +7 = mirror flag,
 * +0x16 <- 13 bytes of the profile name (profile + 0x14), +0x28 <- 8 bytes
 * (profile + 0xC), +9 = 0x800CDDE8(profile ptr), +0xA <- 12 bytes of the car
 * setup (+0x744 + 16 * car (u8 0x80153E88 + 8 i + 1)), +8 = that car, f32 +0x34
 * = f32 0x8002AFB8; unless attract: +0x54 = (s32)((f32)((f64)f32 0x80111754
 * [track] + 10.0) * f32 0x8002AFB4) and +0x4C = 0x80097470(0, 3 * that);
 * +0x50 = 0. Then the slots i in [humans, n): a saved ghost list entry
 * e = *0x80152698[i] (stop at the first NULL) is bound with 0x800CBF2C (IPA:
 * s1 = e, s0 = 1 back, s3 = 1 select); 0 -> the entry is dropped (0x80152698
 * [i..2] = [i+1..3]); else the ghost becomes car c = s32 sp+0xA8 (the running
 * car count, starting at the humans): its player record 0x8014A118 + 0x4C i
 * (cleared, +0x48 -> 0x801409F0 + 4 i, *that cleared 0x30 bytes, name copied
 * in at +0x14, +0 = +1 = i, +0x42 = header +9), the seven per-car option bytes
 * (tables 0x8011103C / 0x80111080 / 0x8011119C / 0x80111230 / 0x8011128C /
 * 0x8011157C / 0x801115C0 + 13 i, entry +0xD + car) <- header +0xA..0xE,
 * +0x12, +0x13, two f32 tables (0x801112DC / 0x801113E0 + 52 i, +0x34 + 4 car)
 * <- (f32)header +0x14 / +0x15 / 100 + 0.75, the car slot 0x80153E88 + 8 c
 * (+1 car, +0 header +6, +2/+3 header +0xF/+0x10, +5 c, +4 header +0x11, +6
 * 0xB0, +7 6), car 0x8014A250 + 0x808 c: +0x7CC = 2, f32 +0x718 = header f32
 * +0x34; the count +1 -> s16 0x801543CA. Finally s16 0x8014A108 = s16
 * 0x80153FD2 = the count. Frame 0xB8 (ROM); f20 / f22 hold 10.0 (f64) / 100.0,
 * 0.75. */
#define RL_LW(a) pp_ld_u32(a)
static void rl_memcpy(u32 d, u32 s, u32 n) { pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(d), pp_ai(s), pp_ai(n)); }
static void rl_memset(u32 d, u32 n) { pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(d), pp_ai(0), pp_ai(n)); }

/* 0x800F6AB8 */
void race_load_ghosts(void)
{
    PP_FRAME_ROM(sp, 0xB8);   /* frame */
    s32 n = pp_ld_s8(0x80156994u) ? 4 : 2;
    pp_st_u32(sp + 0xA0, (u32)n);
    if (pp_ld_s32(0x8014A110u) != 2) return;
    if (pp_ld_s8(0x80114734u) == 0) {
        for (s32 i = 0; i < n; i++) {
            pp_st_u32(0x801409F0u + 4u * (u32)i, 0x80140A18u + 0x30u * (u32)i);
            pp_st_u32(0x80142500u + 4u * (u32)i, 0x80142530u + 0x58u * (u32)i);
        }
        pp_st_u8(0x80114734u, 1);
    }
    s32 s5 = 0;
    if (pp_ld_s8(0x80114650u) != 0) { pp_st_s16(0x801543CAu, 1); pp_st_s16(0x8014A108u, 1); }
    s32 humans = pp_ld_s16(0x8014A108u);
    pp_st_u32(sp + 0xA8, (u32)humans);
    if (humans > 0) {
        u32 lst = 0x80152698u, s1 = 0x80142500u, s2 = 0x80140AF8u, s3 = 0x80140B28u, s4 = 0x8014A118u, s6 = 0x80153E88u;
        do {
            pp_st_u32(s2, s3);
            pp_st_u32(lst, s2);
            u32 s0 = RL_LW(s1);
            pp_st_u32(s3 + 0x28, s1);
            pp_st_u8(s0 + 5, 0xFF);
            s32 v0 = pp_ld_s8(0x80152570u) ? 6 : 0;
            u32 rows = RL_LW(RL_LW(RL_LW(RL_LW(s4 + 0x48)) + 0x2C));
            s32 trk = pp_ld_s8(0x8014978Cu);
            pp_st_u32(s0 + 0x30, pp_ld_u16(rows + (u32)v0 * 96u + (u32)trk * 96u + 0xE0));
            pp_st_u8(s0 + 6, (u8)pp_ld_s8(0x8014978Cu));
            pp_st_u8(s0 + 7, (u8)pp_ld_s8(0x80152570u));
            rl_memcpy(s0 + 0x16, RL_LW(RL_LW(s4 + 0x48)) + 0x14, 0xD);
            rl_memcpy(s0 + 0x28, RL_LW(RL_LW(s4 + 0x48)) + 0xC, 8);
            pp_st_u8(s0 + 9, (u8)pp_call_i(0x800CDDE8u, "i", "func_800CDDE8", 1, pp_ai(RL_LW(s4 + 0x48))));
            u32 prof = RL_LW(RL_LW(RL_LW(RL_LW(s4 + 0x48)) + 0x2C));
            rl_memcpy(s0 + 0xA, prof + (u32)pp_ld_u8(s6 + 1) * 16u + 0x744, 0xC);
            pp_st_u8(s0 + 8, pp_ld_u8(s6 + 1));
            pp_st_f32(s0 + 0x34, pp_ld_f32(0x8002AFB8u));
            if (pp_ld_s8(0x80114650u) == 0) {
                f32 f6 = pp_ld_f32(0x80111754u + (u32)pp_ld_s8(0x8014978Cu) * 4u);
                f32 f4 = (f32)((f64)f6 + 10.0);
                s32 t = pp_f2i_s32(f4 * pp_ld_f32(0x8002AFB4u));
                pp_st_u32(s0 + 0x54, (u32)t);
                pp_st_u32(s0 + 0x4C, pp_call_i(0x80097470u, "ii", "arena_alloc", 2, pp_ai(0), pp_ai((u32)(t * 3))));
            }
            pp_st_u32(s0 + 0x50, 0);
            s5++; lst += 4; s1 += 4; s2 += 4; s3 += 0x2C; s4 += 0x4C; s6 += 8;
        } while (s5 < pp_ld_s16(0x8014A108u));
    }
    if (s5 < n) {
        u32 lst = 0x80152698u + (u32)s5 * 4u;
        pp_st_u32(sp + 0x7C, lst);
        pp_st_u32(sp + 0x84, (u32)s5 * 4u);
        for (;;) {
            u32 e = RL_LW(RL_LW(sp + 0x7C));
            if (e == 0) break;
            if (pp_call_i(0x800CBF2Cu, "iii", "func_800CBF2C", 3, pp_ai(e), pp_ai(1), pp_ai(1)) == 0) {
                for (s32 v = s5; v < 3; v++) pp_st_u32(0x80152698u + 4u * (u32)v, RL_LW(0x80152698u + 4u * (u32)v + 4));
            } else {
                u32 ent = RL_LW(RL_LW(RL_LW(sp + 0x7C)));
                s32 c = (s32)pp_ld_u32(sp + 0xA8);
                pp_st_u32(RL_LW(RL_LW(ent + 0x28)) + 0x4C, RL_LW(RL_LW(ent + 0x24)));
                u32 s0 = RL_LW(RL_LW(ent + 0x28));
                u32 s4 = 0x8014A118u + 0x4Cu * (u32)s5;
                pp_st_u32(s0 + 0x50, 0);
                u32 s2 = pp_ld_u32(sp + 0x84) + 0x801409F0u;
                u32 k13 = 13u * (u32)s5, k52 = 52u * (u32)s5;
                u32 s1 = pp_ld_u8(s0 + 8);
                u32 s3 = 0x80153E88u + (u32)c * 8u, s6 = 0x8014A250u + (u32)c * 0x808u;
                rl_memset(s4, 0x4C);
                pp_st_u32(s4 + 0x48, s2);
                rl_memset(RL_LW(s2), 0x30);
                rl_memcpy(RL_LW(RL_LW(s4 + 0x48)) + 0x14, s0 + 0x16, 0xD);
                pp_st_u8(s4, (u8)s5); pp_st_u8(s4 + 1, (u8)s5);
                pp_st_u8(s4 + 0x42, pp_ld_u8(s0 + 9));
                pp_st_u8(0x8011103Cu + k13 + s1 + 0xD, (u8)pp_ld_s8(s0 + 0xA));
                pp_st_u8(0x80111080u + k13 + s1 + 0xD, (u8)pp_ld_s8(s0 + 0xB));
                pp_st_u8(0x8011119Cu + k13 + s1 + 0xD, (u8)pp_ld_s8(s0 + 0xC));
                pp_st_u8(0x80111230u + k13 + s1 + 0xD, (u8)pp_ld_s8(s0 + 0xD));
                pp_st_u8(0x8011128Cu + k13 + s1 + 0xD, (u8)pp_ld_s8(s0 + 0xE));
                pp_st_u8(0x8011157Cu + k13 + s1 + 0xD, (u8)pp_ld_s8(s0 + 0x12));
                pp_st_u8(0x801115C0u + k13 + s1 + 0xD, (u8)pp_ld_s8(s0 + 0x13));
                pp_st_f32(0x801112DCu + k52 + s1 * 4u + 0x34, (f32)pp_ld_s8(s0 + 0x14) / 100.0f + 0.75f);
                pp_st_f32(0x801113E0u + k52 + s1 * 4u + 0x34, (f32)pp_ld_s8(s0 + 0x15) / 100.0f + 0.75f);
                pp_st_u8(s3 + 1, (u8)s1);
                pp_st_u8(s3, (u8)pp_ld_s8(s0 + 6));
                pp_st_u8(s3 + 2, (u8)pp_ld_s8(s0 + 0xF));
                pp_st_u8(s3 + 3, (u8)pp_ld_s8(s0 + 0x10));
                pp_st_u8(s3 + 5, (u8)pp_ld_u32(sp + 0xA8));
                pp_st_u8(s3 + 4, (u8)pp_ld_s8(s0 + 0x11));
                pp_st_u8(s3 + 6, 0xB0);
                pp_st_u8(s3 + 7, 6);
                pp_st_u8(s6 + 0x7CC, 2);
                f32 f4 = pp_ld_f32(s0 + 0x34);
                u32 c1 = pp_ld_u32(sp + 0xA8) + 1;
                pp_st_u32(sp + 0xA8, c1);
                pp_st_f32(s6 + 0x718, f4);
                pp_st_u16(0x801543CAu, (u16)c1);
            }
            s5++;
            pp_st_u32(sp + 0x84, pp_ld_u32(sp + 0x84) + 4);
            pp_st_u32(sp + 0x7C, pp_ld_u32(sp + 0x7C) + 4);
            if (!(s5 < n)) break;
        }
    }
    u32 cnt = pp_ld_u32(sp + 0xA8);
    pp_st_u16(0x8014A108u, (u16)cnt);
    pp_st_u16(0x80153FD2u, (u16)cnt);
}

/* ---- the two bsearch comparators of the load path ---------------------------
 * 0x8009508C (registry "pointer_compare_thunk") and 0x8008AD48
 * ("pointer_offset_wrapper") are the comparators 0x80092C58 (bsearch) calls
 * for the texture directory (0x800B24EC: key name vs 36-byte directory entry)
 * and the venue world header (0x800BB9B0: 20-byte records, name at +4). The
 * ROM bodies are `jal 0x8008AD04` (strcmp) with the arguments unchanged /
 * both + 4, and return its v0 (nothing touches v0 after the jal). The
 * generated ports are typed void ('v'), so through the dispatch bsearch
 * always saw 0 = "equal" and returned the middle entry: on the race load the
 * MAP_LG lookup found a font glyph sheet and the minimap blit 0x80109468
 * cleared 4.6 KB of that font resource, then faulted. These return the
 * strcmp result. */
/* 0x8009508C */
s32 race_load_cmp_name(u32 a, u32 b)
{
    return (s32)pp_call_i(0x8008AD04u, "ii", "strcmp", 2, pp_ai(a), pp_ai(b));
}
/* 0x8008AD48 */
s32 race_load_cmp_name4(u32 a, u32 b)
{
    return (s32)pp_call_i(0x8008AD04u, "ii", "strcmp", 2, pp_ai(a + 4), pp_ai(b + 4));
}

/* ---- 0x80096130 resource slot release -------------------------------------
 * Called for every loaded slot by 0x800A5BB8 above and by the state change's
 * pre-process 0x800CA300 (wheel_setup_initial path) on the way into the race.
 * The wave-2 musyx override (gamecore/wave2/musyx/overrides/func_80096130.c)
 * has the same empty-C-loop translation of the ROM's gfx-task busy-wait
 * (80096164..80096188), which never ends on the host when a task is in flight
 * (seen on the SELECT TRACK -> 0x40000 transition). ROM order: slot s =
 * 0x80156D38 + 20 i; data = s+0xC; data == 0 -> return; spin while s16
 * 0x8002EB70; osRecvMesg(0x80152770, 0, BLOCK); heap free 0x80095FD8 (a1 =
 * data, a2 = 0; its a0 is not read); osSendMesg(0x80152770, 0, NOBLOCK); s+0xC
 * = 0; memset 8 bytes at 0x801161F4 + 8 i, 0x80151AE8 + 8 i, 0x80138670 + 8 i
 * (the slot's object / texture / palette directories). Frame 0x48 (ROM). */
/* 0x80096130 */
void race_load_slot_release(s32 i)
{
    PP_FRAME_ROM(sp, 0x48);   /* frame */
    pp_st_u32(sp + 0x48, (u32)i);
    u32 s = 0x80156D38u + (u32)i * 20u;
    u32 data = pp_ld_u32(s + 0xC);
    if (data == 0) return;
    spin_gfx_count();
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
    pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(data), pp_ai(0));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    pp_st_u32(s + 0xC, 0);
    u32 o = (u32)pp_ld_s32(sp + 0x48) * 8u;
    pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x801161F4u + o), pp_ai(0), pp_ai(8));
    pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80151AE8u + o), pp_ai(0), pp_ai(8));
    pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(0x80138670u + o), pp_ai(0), pp_ai(8));
}
