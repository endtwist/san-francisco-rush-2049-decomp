/* gamecore/frontend/fe10_trackframe.c — the per-frame functions of the SELECT
 * TRACK screen (front-end state 0x80, overlay image A), hand-ported 1:1 from
 * the ROM disassembly (tools/playable/mdis.py ADDR fn --dump
 * gamecore/frontend/fixtures/track.bin.gz), lane fe10 (docs/076). Every ROM
 * store and call is kept, in ROM order; every value is read from the mirror
 * (no ROM data compiled in; only code immediates appear as literals).
 * Registered for image A (origin 'A') through fe10_trackframe_entries[]
 * (gamecore/ported/hand/fe10_adapters.c; boot_overlay_install() routes it).
 * Several of these ROM functions use s0..s7 / fp / f20..f30 without saving
 * them (their callers reload what they need): no register effect survives a
 * call, so the ports have none either.
 *
 * Data (overlay .data/.bss, read from the mirror):
 *   0x803B6B14  21 0x40-byte row records R[k]: +4 / +0x544 object handles,
 *               +6 / +0x546 s16 text handles, +8 f32 highlight, +0xC / +0x54C
 *               transforms, +0x30..+0x38 position, +0x3C u8 alpha,
 *               +0x548 f32 second highlight, +0x570..+0x578 second position,
 *               +0x57C u8 second alpha; R+0xAC8 f32 spin, R+0xAF0..AF8 = the
 *               list origin 0x803B7604 (x, y, z), 0x803B75E0 its transform
 *   0x803B7714  s32 rows set up   0x803B7718 s32 snap (cleared here)
 *   0x803B771C  f32 scale  0x803B7720 row pitch  0x803B7724 x  0x803B7728 /
 *               0x803B772C top / bottom of the window  0x803B7730 z  0x803B7734
 *   0x803B7CD8  s32 vertex rows  0x803B7CE0 f32 colour phase
 *   0x803B7CE4  20 0x48-byte venue records V[k]: +0 handle, +4/8 x/y, +0xC
 *               angle, +0x10 scale, +0x14 blend scale, +0x18 transform,
 *               +0x3C..+0x44 position; V+0x558 handle of venue 6, V+0x594..
 *   0x803B8254 / 0x803BAC30  the two venue-name objects (transforms)
 *   0x803B8284  name sound handle  0x803B8288 / 0x803B828C venue sounds
 *   0x803B8290  f32 sky angle  0x803B8350 f32 venue spin  0x803B9A90 camera
 *   0x803BA1E0  colour light (rgb, +3 alpha, +8 ...), 0x803BA1FC its pointer
 *   0x803BA852 / 0x803BA856  s16 count / index of the 0x18-byte records 0x803BA918
 *   0x803BA85A  s16 cursor row  0x803BA85C / 0x803BA87C f32 follow speeds
 *   0x803BA898  s16 row count  0x803BA8B0 s16 row kind [row]
 *   0x803BAAE0  s8 venue models loaded  0x803BAAE8 + 16 k (+8 present, +0xC vertices)
 *   0x803BAB50  display list  0x803BABC8 / 0x803BABE8 (+4 k) venue vertex / colour
 *               sources, 0x803BABE0 / 0x803BAC00 their destinations
 *   0x803BAC78  s32 venue shown by the model  0x803BAC90 s32 venue (copy)
 *   0x803BACCC  f32 blend (0..1)
 * Globals: 0x8002EB94 f32 frame time, 0x8002EB70 s16 gfx tasks in flight,
 * 0x8014978C s8 venue, 0x8014A110 s32 game mode, 0x80146108 race options
 * (+0x1B mirror, +0x1C), 0x80154628 s8, 0x801543DA u8 [5 p], 0x80140BDC u8
 * language, 0x801427A0 s8 light venue, 0x80114658 3-byte light colours,
 * 0x8013F1D8 s8, 0x80152570 s8, 0x80140A04 s8, 0x80140BF0 0x20-byte sound
 * records.
 *
 * fe10-mutate targets: tf_frame,tf_rows,tf_snd_stop,tf_snd_release,tf_venue_load,tf_venue_anim,tf_venue_draw,tf_light ; funcs: tf_gfx_wait,fe_track_snd_stop,fe_track_snd_release,fe_track_light,fe_track_venue_load,fe_track_venue_anim,fe_track_venue_draw,fe_track_rows,fe_track_frame */
#include "ported/rt/pp_rt.h"
#include <math.h>
#include <string.h>

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai
#define F pp_ld_f32
#define SF pp_st_f32

#define DT     0x8002EB94u
#define VENUE  0x8014978Cu
#define MODE   0x8014A110u
#define OPT    0x80146108u
#define CURSOR 0x803BA85Au
#define KIND(r) (0x803BA8B0u + 2u * (u32)(s32)(r))
#define IDENT  0x8011418Cu

/* the gfx-task busy-wait (lh 0x8002EB70 / bnel spin): the host hands
 * hardware time on through the race-load hook (as fe10_track.c gfx_wait) */
extern void (*race_load_spin_hook)(void);
static void tf_gfx_wait(void)
{
    while (pp_ld_s16(0x8002EB70u) != 0) {
        if (!race_load_spin_hook) pp_fault("fe10: gfx task count != 0 and no host spin hook", 0x8038B3C8u);
        race_load_spin_hook();
    }
}
static u32 lang(void) { return (u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1); }
/* 0x8038ACB0 (row k offered in this mode / venue: v0; fe10_tracksetup.c
 * fe_track_row_ok (k), registered "i"): the ROM passes k in a1, a0 is not
 * an input (oracle IPA map "8038ACB0=a1") */
static u32 row_ok(s32 k) { return CI(0x8038ACB0u, "i", "fe_track_row_ok", 1, A((u32)k)); }

/* 0x8038AE50 (frame 0x18; s0 clobbered unsaved): the two venue sounds
 * 0x803B8288 / 0x803B828C stopped (0x800B358C) and cleared when set. */
void fe_track_snd_stop(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    if (pp_ld_u32(0x803B8288u) != 0) {
        CV(0x800B358Cu, "i", "sound_stop", 1, A(pp_ld_u32(0x803B8288u)));
        pp_st_u32(0x803B8288u, 0);
    }
    if (pp_ld_u32(0x803B828Cu) != 0) {
        CV(0x800B358Cu, "i", "sound_stop", 1, A(pp_ld_u32(0x803B828Cu)));
        pp_st_u32(0x803B828Cu, 0);
    }
}

/* 0x8038B388 (frame 0x18; s0 / s1 clobbered unsaved): 0x8038AE50, the name
 * object 0x803B8284 released (0x80090254 ((s16) h), = -1) when set, then
 * the gfx-task wait. */
void fe_track_snd_release(void)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    CV(0x8038AE50u, "", "fe_track_snd_stop", 0);
    s32 h = pp_ld_s32(0x803B8284u);
    if (h != -1) {
        CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)h));
        pp_st_u32(0x803B8284u, 0xFFFFFFFFu);
    }
    tf_gfx_wait();
}

/* 0x8038A634 (a0: snap; frame 0x20): the light venue s8 0x801427A0 follows
 * the venue while < 0x13; its colour (3 bytes 0x80114658 + 3 v) is copied
 * (a0 != 0) or eased by a tenth (signed division) into 0x803BA1E0 (also
 * kept at sp+0x1C); +3 = (s8 0x8013F1D8 * 192) / 3. With the venue sound
 * 0x803B828C: 0x803BA1FC = 0x803BA1E0, +4..+7 = 0, sound +0x12 = 0x7E00,
 * +0x18 = the alpha, +4 = 0x803BA1E8, 0x80094EC8 (sound). */
void fe_track_light(s32 a0)
{
    PP_FRAME_ROM(fp, 0x20);
    const u32 L = 0x803BA1E0u;
    s32 v1 = pp_ld_s8(0x801427A0u);
    if (v1 < 0x13) {
        pp_st_u8(0x801427A0u, (u8)pp_ld_s8(VENUE));
        v1 = pp_ld_s8(0x801427A0u);
    }
    u32 t = 0x80114658u + (u32)(v1 * 3);
    s32 r = pp_ld_u8(t), g = pp_ld_u8(t + 1), b = pp_ld_u8(t + 2);
    if (a0 != 0) {
        pp_st_u8(L, (u8)r);
        pp_st_u8(L + 1, (u8)g);
        pp_st_u8(L + 2, (u8)b);
    } else {
        s32 c0 = pp_ld_u8(L), c1 = pp_ld_u8(L + 1), c2 = pp_ld_u8(L + 2);
        pp_st_u8(L, (u8)(c0 + (r - c0) / 10));
        pp_st_u8(L + 1, (u8)(c1 + (g - c1) / 10));
        pp_st_u8(L + 2, (u8)(c2 + (b - c2) / 10));
    }
    pp_st_u8(fp + 0x1C, (u8)r);
    pp_st_u8(fp + 0x1D, (u8)g);
    pp_st_u8(fp + 0x1E, (u8)b);
    pp_st_u8(L + 3, (u8)((pp_ld_s8(0x8013F1D8u) * 192) / 3));
    u32 o = pp_ld_u32(0x803B828Cu);
    if (o != 0) {
        pp_st_u32(0x803BA1FCu, L);
        pp_st_u8(L + 4, 0);
        pp_st_u8(L + 5, 0);
        pp_st_u8(L + 6, 0);
        pp_st_u8(L + 7, 0);
        pp_st_u16(o + 0x12, 0x7E00);
        pp_st_u8(pp_ld_u32(0x803B828Cu) + 0x18, pp_ld_u8(L + 3));
        pp_st_u32(pp_ld_u32(0x803B828Cu) + 4, 0x803BA1E8u);
        CV(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, A(pp_ld_u32(0x803B828Cu)));
    }
}

/* 0x8038AEB0 (venue changed: load its sound / model; frame 0xB0, s0..s7 / fp
 * clobbered unsaved): sp+0x20 = 0x803B8328; 0x8038AE50; venue 0..18: its
 * sound 0x800B3704 (0x803B7788[v], 0xB0, 0x20) -> 0x803B8288 (+0x12 =
 * 0x7F00, 0x80094EC8), sound record 0x80140BF0[+0x34] +0x15 |= 1, and when
 * row 14 is offered (0x8038ACB0) the second sound 0x803B9260 -> 0x803B828C
 * (+0x12 = 0x7E00). Venue copy 0x803BAC90 0..5 (a track) with its model
 * (V+0x558 != -1): its colour / vertex arrays copied (0x80007C68: 0x803BABE8
 * [v] -> *0x803BAC00, 64 n + 64 bytes; 0x803BABC8 [v] -> *0x803BABE0, 40 n +
 * 56; n = 0x803B7CD8), in mode 3 with 0x801543DA[5 x 0x80154628] == 1 or
 * outside mode 3 with the option 0x80146124 a display list at 0x803BAB50
 * (pipe sync, sync, othermode, combine; n x (vertex load + 4 tri2); end),
 * then the name object 0x803B8254 (scale 2, angle 0x803B92D0, position
 * 0x803B832C); venue 6..17 without a name object: its name text
 * (0x80092E2C (0x803B7738[v], 0, language, 1) -> 0x8008E398 (.., 0x803BAC30,
 * -1, 0) -> 0x803B8284, scale 2, angle 0x803B92D4, position 0x803B832C).
 * 0x803BAC78 = the venue copy. */
void fe_track_venue_load(void)
{
    PP_FRAME_ROM(fp, 0xB0);
    pp_st_u32(fp + 0x20, pp_ld_u32(0x803B8328u));
    CV(0x8038AE50u, "", "fe_track_snd_stop", 0);
    s32 v = pp_ld_s8(VENUE);
    if (v >= 0 && v < 0x13) {
        u32 h = CI(0x800B3704u, "iii", "func_800B3704", 3, A(pp_ld_u32(0x803B7788u + 4u * (u32)v)), A(0xB0), A(0x20));
        pp_st_u32(0x803B8288u, h);
        pp_st_u16(h + 0x12, 0x7F00);
        CV(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, A(pp_ld_u32(0x803B8288u)));
        u32 e = 0x80140BF0u + ((u32)pp_ld_u16(pp_ld_u32(0x803B8288u) + 0x34) << 5);
        pp_st_u8(e + 0x15, (u8)(pp_ld_u8(e + 0x15) | 1));
        if (row_ok(0xE) == 1) {
            h = CI(0x800B3704u, "iii", "func_800B3704", 3, A(0x803B9260u), A(0xB0), A(0x20));
            pp_st_u32(0x803B828Cu, h);
            pp_st_u16(h + 0x12, 0x7E00);
            CV(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, A(pp_ld_u32(0x803B828Cu)));
        }
    }
    s32 vc = pp_ld_s32(0x803BAC90u);
    const u32 V = 0x803B7CE4u;
    if (vc >= 0 && vc < 6) {
        if (pp_ld_s32(V + 0x558) == -1) goto out;
        {
            u32 n = pp_ld_u32(0x803B7CD8u);
            u32 src = pp_ld_u32(0x803BABE8u + 4u * (u32)vc);
            CI(0x80007C68u, "iii", "memcpy", 3, A(pp_ld_u32(0x803BAC00u)), A(src), A(n * 64u + 0x40u));
            n = pp_ld_u32(0x803B7CD8u);
            src = pp_ld_u32(0x803BABC8u + 4u * pp_ld_u32(0x803BAC90u));
            CI(0x80007C68u, "iii", "memcpy", 3, A(pp_ld_u32(0x803BABE0u)), A(src), A(n * 5u * 8u + 0x38u));
        }
        s32 mode = pp_ld_s32(MODE);
        u32 v1 = pp_ld_u32(0x803BAB50u);
        int emit;
        if (mode == 3) emit = pp_ld_u8(0x801543DAu + (u32)(pp_ld_s8(0x80154628u) * 5)) == 1;
        else emit = pp_ld_s8(0x80146124u) != 0;
        if (emit) {
            pp_st_u32(v1 + 4, 0xFFFFFFFFu); pp_st_u32(v1, 0xD7000000u); v1 += 8;
            pp_st_u32(v1, 0xE7000000u); pp_st_u32(v1 + 4, 0); v1 += 8;
            pp_st_u32(v1 + 4, 0xC8112230u); pp_st_u32(v1, 0xE200001Cu); v1 += 8;
            pp_st_u32(v1 + 4, 0xFFFE7C38u); pp_st_u32(v1, 0xFCFFFFFFu); v1 += 8;
            s32 n = pp_ld_s32(0x803B7CD8u);
            for (s32 t1 = 0; t1 < n; ) {
                if (t1 + 1 == n) {
                    pp_st_u32(v1, 0x01004008u);
                    pp_st_u32(v1 + 4, pp_ld_u32(0x803BAC00u) + ((u32)(4 * t1) << 4)); v1 += 8;
                    pp_st_u32(v1, 0x01004010u);
                    pp_st_u32(v1 + 4, pp_ld_u32(0x803BAC00u)); v1 += 8;
                } else {
                    pp_st_u32(v1, 0x01008010u);
                    pp_st_u32(v1 + 4, pp_ld_u32(0x803BAC00u) + ((u32)(4 * t1) << 4)); v1 += 8;
                }
                pp_st_u32(v1, 0x06020A00u); pp_st_u32(v1 + 4, 0x0008000Au); v1 += 8;
                pp_st_u32(v1 + 4, 0x000E0608u); pp_st_u32(v1, 0x06000806u); v1 += 8;
                pp_st_u32(v1 + 4, 0x000C040Eu); pp_st_u32(v1, 0x06060E04u); v1 += 8;
                pp_st_u32(v1, 0x06040C02u); pp_st_u32(v1 + 4, 0x000A020Cu); v1 += 8;
                n = pp_ld_s32(0x803B7CD8u);
                t1++;
            }
            pp_st_u32(v1 + 4, 0xFFFFFFFFu); pp_st_u32(v1, 0xD7000002u); v1 += 8;
            pp_st_u32(v1, 0xDF000000u); pp_st_u32(v1 + 4, 0);
        }
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(0x803B8254u), pp_af(2.0f));
        CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(F(0x803B92D0u)), A(0x803B8254u));
        {
            u32 x = pp_ld_u32(0x803B832Cu), y = pp_ld_u32(0x803B8330u), z = pp_ld_u32(0x803B8334u);
            pp_st_u32(V + 0x594, x); pp_st_u32(V + 0x598, y); pp_st_u32(V + 0x59C, z);
        }
        vc = pp_ld_s32(0x803BAC90u);
    } else if (vc >= 6 && vc < 0x12) {
        if (pp_ld_s32(0x803B8284u) == -1) {
            u32 l = lang();
            u32 str = CI(0x80092E2Cu, "iiii", "string_copy_format", 4, A(pp_ld_u32(0x803B7738u + 4u * (u32)vc)), A(0), A(l), A(1));
            u32 h = CI(0x8008E398u, "iiii", "sign_extend_call", 4, A(str), A(0x803BAC30u), A(0xFFFFFFFFu), A(0));
            pp_st_u32(0x803B8284u, h);
            CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(0x803BAC30u), pp_af(2.0f));
            CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(F(0x803B92D4u)), A(0x803BAC30u));
            u32 x = pp_ld_u32(0x803B832Cu), y = pp_ld_u32(0x803B8330u), z = pp_ld_u32(0x803B8334u);
            pp_st_u32(0x803BAC54u, x); pp_st_u32(0x803BAC58u, y); pp_st_u32(0x803BAC5Cu, z);
            vc = pp_ld_s32(0x803BAC90u);
        }
    }
out:
    pp_st_u32(0x803BAC78u, (u32)vc);
}

/* 0x8038B3EC (venue model animation; frame 0x20, s0..s7 clobbered unsaved):
 * spin 0x803B8350 += frame time * 0x803B92D8 / 10 (modulo 0x803B92D8). While
 * the shown venue 0x803BAC78 differs from 0x803BAC90 the blend 0x803BACCC
 * falls by 4 x frame time; below 0 it is 0 and the new venue is loaded
 * (0x8038AE50, the name object released, the gfx wait, 0x8038AEB0); else
 * it rises to 1. Position V+0x594 = blend of the venue record's (+4, +8)
 * offset and 0x803B8344 ((origin 0x803B8338 + offset) x (1 - b) + 0x803B8344
 * x b) -> name object 0x803BAC30 +0x24.., scale (+0x10 x (1 - b) + b x +0x14)
 * on 0x803BAC30 and 0x803B8254 (0x8008B32C); mode 3 with 0x801543DA[5 x
 * 0x80154628] == 1, or a mode other than 3..6 with 0x80146124: both mirrored
 * (0x800FD754 (o, o, -1, 1, 1)); angles 0x8009EB10 (+0xC x (1 - b) + spin x
 * b) and 0x800B5898 (0x803B92DC x b + (1 - b) x 0x803B92E0) on both. */
void fe_track_venue_anim(void)
{
    PP_FRAME_ROM(fp, 0x20); (void)fp;
    const u32 S7 = 0x803BAC78u, S3 = 0x803BACCCu, S2 = 0x803BAC30u, S4 = 0x803B8254u;
    {
        f32 f2 = F(0x803B92D8u);
        f32 f0 = F(0x803B8350u) + (F(DT) * f2) / 10.0f;
        SF(0x803B8350u, f0);
        if (f2 < f0) SF(0x803B8350u, f0 - f2);
    }
    u32 a3 = pp_ld_u32(S7);
    const f32 f22 = 1.0f;
    f32 f20;
    if (pp_ld_u32(0x803BAC90u) != a3) {
        SF(S3, F(S3) - F(DT) * 4.0f);
        f20 = F(S3);
        if (f20 < 0.0f) {
            SF(S3, 0.0f);
            CV(0x8038AE50u, "", "fe_track_snd_stop", 0);
            s32 h = pp_ld_s32(0x803B8284u);
            if (h != -1) {
                CV(0x80090254u, "i", "sound_call_minimal", 1, A((u32)(s32)(s16)h));
                pp_st_u32(0x803B8284u, 0xFFFFFFFFu);
            }
            tf_gfx_wait();
            CV(0x8038AEB0u, "", "fe_track_venue_load", 0);
            f20 = F(S3);
            a3 = pp_ld_u32(S7);
        }
    } else {
        SF(S3, F(S3) + F(DT) * 4.0f);
        f20 = F(S3);
        if (f22 < f20) { SF(S3, f22); f20 = F(S3); }
    }
    const u32 S0 = 0x803B7CE4u;
    {
        f32 o0 = F(0x803B8338u), o1 = F(0x803B833Cu), o2 = F(0x803B8340u);
        SF(S0 + 0x594, o0);
        SF(S0 + 0x598, o1);
        u32 s1 = S0 + a3 * 0x48u;
        SF(S0 + 0x59C, o2);
        f32 f10 = F(s1 + 4), f6 = F(S0 + 0x594), f8 = F(S0 + 0x598), f4;
        f32 f0 = f22 - f20;
        f4 = f6 + f10; SF(S0 + 0x594, f4);
        f6 = F(s1 + 8); f4 = F(S0 + 0x594); f10 = f8 + f6; f8 = f4 * f0; f4 = F(S0 + 0x59C); SF(S0 + 0x598, f10);
        f6 = F(S0 + 0x598); f10 = f6 * f0; SF(S0 + 0x594, f8); f6 = F(S0 + 0x594); f8 = f4 * f0; SF(S0 + 0x598, f10);
        f10 = F(0x803B8344u); SF(S0 + 0x59C, f8); f4 = f10 * f20; f10 = F(S0 + 0x598); f8 = f6 + f4;
        f6 = F(0x803B8348u); f4 = f6 * f20; SF(S0 + 0x594, f8);
        f6 = F(S0 + 0x59C); f8 = f10 + f4; f10 = F(0x803B834Cu); f4 = f10 * f20; SF(S0 + 0x598, f8);
        f10 = F(S0 + 0x594); SF(S2 + 0x24, f10); f8 = f6 + f4; f6 = F(S0 + 0x598); SF(S0 + 0x59C, f8);
        f8 = F(s1 + 0x10); f4 = F(S0 + 0x59C); SF(S2 + 0x28, f6); f10 = f8 * f0; f6 = F(s1 + 0x14); SF(S2 + 0x2C, f4);
        f4 = f20 * f6; f8 = f10 + f4;
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(S2), pp_af(f8));
    }
    {
        u32 t7 = pp_ld_u32(S7);
        f20 = F(S3);
        u32 s1 = S0 + t7 * 0x48u;
        f32 f10 = f22 - f20;
        f32 sc = F(s1 + 0x10) * f10 + f20 * F(s1 + 0x14);
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(S4), pp_af(sc));
    }
    {
        s32 mode = pp_ld_s32(MODE);
        int mir;
        if (mode == 3 && pp_ld_u8(0x801543DAu + (u32)(pp_ld_s8(0x80154628u) * 5)) == 1) mir = 1;
        else if (mode == 3 || mode == 4 || mode == 6 || mode == 5) mir = 0;
        else mir = pp_ld_s8(0x80146124u) != 0;
        if (mir) {
            const f32 f20m = -1.0f;
            CV(0x800FD754u, "iifff", "func_800FD754", 5, A(S2), A(S2), pp_af(f20m), pp_af(f22), pp_af(f22));
            CV(0x800FD754u, "iifff", "func_800FD754", 5, A(S4), A(S4), pp_af(f20m), pp_af(f22), pp_af(f22));
        }
    }
    {
        u32 t9 = pp_ld_u32(S7);
        f20 = F(S3);
        f32 f4 = f22 - f20, f0 = F(0x803B8350u);
        f32 f6 = F(S0 + t9 * 0x48u + 0xC) * f4;
        f32 f10 = f0 * f20;
        CV(0x8009EB10u, "fi", "gfx_setup_fc", 2, pp_af(f6 + f10), A(S2));
    }
    f20 = F(S3);
    const f32 f24 = F(0x803B92DCu);
    {
        f32 f4 = f22 - f20, f8 = f24 * f20;
        const f32 f26 = F(0x803B92E0u);
        f32 f6 = f4 * f26;
        CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f8 + f6), A(S2));
    }
    {
        u32 t8 = pp_ld_u32(S7);
        f20 = F(S3);
        f32 f4 = f22 - f20, f0 = F(0x803B8350u);
        f32 f8 = F(S0 + t8 * 0x48u + 0xC) * f4;
        f32 f6 = f0 * f20;
        CV(0x8009EB10u, "fi", "gfx_setup_fc", 2, pp_af(f8 + f6), A(S4));
    }
    {
        f20 = F(S3);
        f32 f4 = f22 - f20, f10 = f24 * f20;
        f32 f8 = f4 * F(0x803B92E0u);
        CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f10 + f8), A(S4));
    }
}

/* 0x8038A820 (venue models; frame 0x60, s0..s7 / fp clobbered unsaved):
 * nothing until 0x803BAAE0. Per venue record V[k] (k 0..19) with a handle:
 * k < 0x13: transform +0x18 (identity 0x8011418C, scale +0x10, angle
 * 0x803B92C8 (0x800B5898), -angle +0xC (0x800B5940)), position = offset
 * 0x803B8388..90 + (+4, +8, z), the current venue scaled by 0x803B92CC. Rows
 * 0..5 (tracks) and 0x13 (heading, as 6) whose vertex block 0x803BAAE8 +
 * 16 t (+8) is present: per vertex row j < n (0x803B7CD8) a colour in the
 * word sp+0x4C: the phase row (n x 0x803B7CE0 -/+ j, mirrored by option
 * 0x80146123, truncated, wrapped into 0..n-1, x 2) dims the current venue's
 * colour (bits of venue + 1 / 0x803BAC78 + 1: 0xFF - a or 0xFF - 3a, a <=
 * 0x40), other tracks get 0x7F / 0x1F per bit of t + 1; the last row's
 * word = -1 first; every vertex pair from the third (bit 2 of the index) =
 * 0x000000FF; 4 (last row 8) vertices take bytes 2, 1, 0, 3 of the word at
 * +0xC. Byte 3 of the word is never written on most rows: it is whatever
 * the stack holds there (fe10_track.c stack_residue()); the port reads the
 * same shadow-stack slot. Then the phase 0x803B7CE0 += frame time / 5,
 * modulo 1. */
void fe_track_venue_draw(void)
{
    PP_FRAME_ROM(fp, 0x60);
    if (pp_ld_s8(0x803BAAE0u) == 0) return;
    const f32 f22 = F(0x803B92C8u), f20 = F(0x803B92CCu);
    const u32 s0 = fp + 0x4C;
    u32 s7 = 0x803B7CE4u;
    for (s32 v0 = 0; v0 < 0x14; v0++, s7 += 0x48) {
        if (pp_ld_s32(s7) == -1) continue;
        if (v0 < 0x13) {
            u32 s3 = s7 + 0x18;
            pp_st_u32(fp + 0x5C, (u32)v0);
            CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(s3), pp_af(F(s7 + 0x10)));
            CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f22), A(s3));
            CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(-F(s7 + 0xC)), A(s3));
            f32 f4 = F(0x803B8390u), f8 = F(s7 + 4);
            SF(s7 + 0x44, f4);
            f32 f6 = F(0x803B8388u);
            v0 = pp_ld_s32(fp + 0x5C);
            SF(s7 + 0x3C, f6 + f8);
            f6 = F(s7 + 8);
            f4 = F(0x803B838Cu);
            SF(s7 + 0x40, f4 + f6);
            if (v0 == pp_ld_s8(VENUE)) {
                pp_st_u32(fp + 0x5C, (u32)v0);
                CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(s3), A(s3), pp_af(f20));
                v0 = pp_ld_s32(fp + 0x5C);
                f32 a = F(s7 + 0x3C), b = F(s7 + 0x40);
                f32 a2 = a * f20;
                f32 c = F(s7 + 0x44);
                f32 b2 = b * f20;
                SF(s7 + 0x3C, a2);
                SF(s7 + 0x40, b2);
                SF(s7 + 0x44, c * f20);
            }
        }
        s32 t5 = v0 == 0x13 ? 6 : v0;
        if (v0 >= 6 && v0 != 0x13) { pp_st_u32(fp + 0x5C, (u32)v0); continue; }
        u32 s3 = 0x803BAAE8u + 16u * (u32)t5;
        pp_st_u32(fp + 0x5C, (u32)v0);
        if (pp_ld_u32(s3 + 8) == 0) continue;
        s32 a2 = pp_ld_s32(0x803B7CD8u);
        if (a2 <= 0) continue;
        s32 a3 = a2 - 1;
        for (s32 t0 = 0; t0 < a2; t0++) {
            f32 f0 = (f32)a2 * F(0x803B7CE0u);
            s32 t9 = pp_ld_s8(OPT + 0x1B);
            u32 v1 = pp_ld_u32(s3 + 0xC) + ((u32)(4 * t0) << 4);
            s32 t2 = pp_ld_s8(VENUE);
            s32 a0 = t9 == 0 ? pp_f2i_s32(f0 - (f32)t0) : pp_f2i_s32(f0 + (f32)t0);
            if (a0 < 0) a0 += a2;
            if (a3 < a0) a0 -= a2;
            a0 = a0 << 1;
            if (t5 != t2 && t5 < 6) {
                s32 v = t5 + 1;
                pp_st_u8(s0, (v & 1) ? 0x7F : 0x1F);
                pp_st_u8(s0 + 1, (v & 2) ? 0x7F : 0x1F);
                pp_st_u8(s0 + 2, (v & 4) ? 0x7F : 0x1F);
            } else {
                s32 v = t5 < 6 ? t2 + 1 : pp_ld_s32(0x803BAC78u) + 1;
                if (!(a0 < 0x40)) a0 = 0x40;
                pp_st_u8(s0, (u8)((v & 1) ? 0xFF - a0 : 0xFF - a0 * 3));
                pp_st_u8(s0 + 1, (u8)((v & 2) ? 0xFF - a0 : 0xFF - a0 * 3));
                pp_st_u8(s0 + 2, (u8)((v & 4) ? 0xFF - a0 : 0xFF - a0 * 3));
            }
            if (t0 == a3) pp_st_u32(s0, 0xFFFFFFFFu);
            s32 lim = t0 == a3 ? 8 : 4;
            s32 a1 = 0;
            do {
                if (a1 & 2) pp_st_u32(s0, 0xFFu);
                pp_st_u8(v1 + 0xC, pp_ld_u8(s0 + 2));
                a1++;
                pp_st_u8(v1 + 0xD, pp_ld_u8(s0 + 1));
                pp_st_u8(v1 + 0xE, pp_ld_u8(s0));
                pp_st_u8(v1 + 0xF, pp_ld_u8(s0 + 3));
                v1 += 16;
                a2 = pp_ld_s32(0x803B7CD8u);
                a3 = a2 - 1;
                lim = t0 == a3 ? 8 : 4;
            } while (a1 < lim);
        }
        v0 = pp_ld_s32(fp + 0x5C);
    }
    {
        const f32 one = 1.0f;
        SF(0x803B7CE0u, F(0x803B7CE0u) + F(DT) / 5.0f);
        f32 f0 = F(0x803B7CE0u);
        while (one < f0) {
            SF(0x803B7CE0u, f0 - one);
            f0 = F(0x803B7CE0u);
        }
    }
}

/* 0x8038BBB4 (row list animation; frame 0x78, s0..s7 / fp / f20..f30
 * clobbered unsaved): sp+0x53 = 1, sp+0x44 = 0x803B8398 (text style); only
 * while 0x803B7714. The list y follows the cursor (window 0x803B7728 ..
 * 0x803B772C, pitch 0x803B7720 x scale 0x803B771C); the list origin
 * 0x803B7604 (old value kept at sp+0x5C) = (0x803B7724 x z / 0x803B7730 -
 * 180 scale, y x 0x803B7734 / 0x803B7730, 0x803B7734), y following at speed
 * 0x803BA85C (60 / 10 x distance, clamped 180..540 x scale) unless snapping
 * (0x803B7718); spin R+0xAC8 += 0x803B92E4 x dt modulo; its transform
 * 0x803B75E0 (scale 0x803B92E8, angles R+0xAC8 / 0x803B92EC). Per row k
 * 0..20 (record R[k]): highlight +8 eases (0x803B92F4 / 0x803B92F8 x dt) to
 * 0x803B92F0 on the cursor row's kind, else to 0 (snap); +0x548 = the
 * highlight, 0 in mode 3 unless 0x80154628 == 0 and k == 0x14, and on kind 2
 * in mode 2; position (-155 scale + x, row y, z), y following at speed
 * 0x803BA87C unless snapping (a move clears sp+0x53), the second position
 * 50 scale to the right; transforms +0xC / +0x54C (scale, angle highlight -
 * 0x803B92EC), text styles 0x803B9284 / 94 and 0x803B929C / AC (lit when
 * highlight > 0x803B92EC) (0x800B24EC (s, sp+0x4A, 0, language, 1) ->
 * 0x8008D870 (+6 / +0x546, .., -1)); alpha +0x3C fades over 0x803B7720 x scale
 * at the window edges (0 outside; 0 when 0x8038ACB0 rejects the row), copied
 * to +0x57C and the style's alpha sp+0x47 (0x8008E06C); a rejected row is
 * hidden (0x8008AE8C), an offered one shown (0x8008B0D8) or hidden by its
 * alpha, and takes a row of the list. Speed 0x803BA87C = 0 when nothing
 * moved; 0x803B7718 = 0. */
void fe_track_rows(void)
{
    PP_FRAME_ROM(fp, 0x78);
    const u32 S5 = 0x803B771Cu, R = 0x803B6B14u;
    u32 t8 = pp_ld_u32(0x803B7714u);
    u32 t7 = pp_ld_u32(0x803B8398u);
    pp_st_u8(fp + 0x53, 1);
    pp_st_u32(fp + 0x44, t7);
    if (t8 == 0) return;
    f32 f20;
    {
        f32 f2 = (f32)(pp_ld_s16(0x803BA898u) - 1);
        f32 f14 = F(0x803B7728u), f4 = F(0x803B772Cu), f12 = F(0x803B7720u), f18 = F(S5);
        f32 f0 = f14 - f4;
        if (f0 < (f2 * f12) * f18) f20 = f14 - ((f32)pp_ld_s16(CURSOR) * f0) / f2;
        else f20 = f14 - ((f32)pp_ld_s16(CURSOR) * f12) * f18;
    }
    CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x5C), A(0x803B7604u), A(0xC));
    {
        f32 f2 = F(0x803B92E4u);
        SF(R + 0xAC8, F(R + 0xAC8) + f2 * F(DT));
        f32 f0 = F(R + 0xAC8);
        if (f2 < f0) SF(R + 0xAC8, f0 - f2);
    }
    f32 f18;
    {
        f32 f0 = F(0x803B7734u), f2 = F(0x803B7730u), f4 = F(0x803B7724u);
        f32 f8 = f4 * f0;
        f18 = F(S5);
        SF(R + 0xAF8, f0);
        f32 f4b = -180.0f * f18;
        f32 f6 = f20 * f0;
        SF(R + 0xAF0, f8 / f2 + f4b);
        SF(R + 0xAF4, f6 / f2);
    }
    if (pp_ld_u32(0x803B7718u) == 0) {
        f32 f22 = F(fp + 0x60), f16 = F(R + 0xAF4), f2 = F(0x803BA85Cu);
        f32 f14 = fabsf(f16 - f22);
        if (f2 < (f14 * 60.0f) / 10.0f) {
            f32 f12 = 540.0f * f18, f0 = 180.0f * f18;
            f2 = (f14 * 60.0f) / 10.0f;
            if (!(f2 < f12)) f2 = f12;
            if (!(f0 < f2)) f2 = f0;
        }
        if (f22 + f2 * F(DT) < f16) {
            SF(R + 0xAF4, f22 + f2 * F(DT));
            SF(0x803BA85Cu, f2);
        } else if (f16 < f22 - f2 * F(DT)) {
            SF(R + 0xAF4, f22 - f2 * F(DT));
            SF(0x803BA85Cu, f2);
        } else {
            SF(0x803BA85Cu, 180.0f * f18);
        }
    }
    CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(0x803B75E0u), pp_af(f18 * F(0x803B92E8u)));
    CV(0x800B5940u, "fi", "func_800B5940", 2, pp_af(F(R + 0xAC8)), A(0x803B75E0u));
    const f32 f28 = F(0x803B92ECu);
    CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(f28), A(0x803B75E0u));
    f32 f24 = (((f32)pp_ld_s16(CURSOR) * F(0x803B7720u)) * F(S5)) + f20;
    const f32 f26 = 0.0f, f30 = F(0x803B92F0u);
    u32 s0 = R, sfp = 0x803B6B44u, s3 = 0x803B6B20u, s4 = 0x803B7060u;
    for (s32 s1 = 0; s1 != 0x15; s1++, s0 += 0x40, sfp += 0x40, s3 += 0x40, s4 += 0x40) {
        if (s1 == pp_ld_s16(KIND(pp_ld_s16(CURSOR)))) {
            f32 g = F(s0 + 8);
            if (g < f30) { SF(s0 + 8, g + F(0x803B92F4u) * F(DT)); g = F(s0 + 8); }
            if (f30 < g) SF(s0 + 8, f30);
            if (pp_ld_u32(0x803B7718u) != 0) SF(s0 + 8, f30);
        } else {
            f32 g = F(s0 + 8);
            if (f26 < g) { SF(s0 + 8, g - F(0x803B92F8u) * F(DT)); g = F(s0 + 8); }
            if (g < f26) SF(s0 + 8, f26);
            if (pp_ld_u32(0x803B7718u) != 0) SF(s0 + 8, f26);
        }
        {
            s32 mode = pp_ld_s32(MODE);
            int zero;
            if (mode == 3) zero = pp_ld_s8(0x80154628u) != 0 || s1 != 0x14;
            else zero = mode == 2 && s1 == 2;
            if (zero) SF(s0 + 0x548, f26);
            else pp_st_u32(s0 + 0x548, pp_ld_u32(s0 + 8));
        }
        CI(0x80007C68u, "iii", "memcpy", 3, A(fp + 0x5C), A(sfp), A(0xC));
        const f32 f20b = F(0x803B7724u);
        f18 = F(S5);
        SF(s0 + 0x34, f24);
        SF(s0 + 0x30, -155.0f * f18 + f20b);
        pp_st_u32(s0 + 0x38, pp_ld_u32(0x803B7730u));
        if (pp_ld_u32(0x803B7718u) == 0) {
            f32 f22 = F(fp + 0x60), f2 = F(s0 + 0x34), f16 = F(0x803BA87Cu);
            f32 f14 = fabsf(f2 - f22);
            if (f16 < (f14 * 60.0f) / 10.0f) {
                f32 f12 = 540.0f * f18, f0 = 180.0f * f18;
                f16 = (f14 * 60.0f) / 10.0f;
                if (!(f16 < f12)) f16 = f12;
                if (!(f0 < f16)) f16 = f0;
            }
            if (f22 + f16 * F(DT) < f2) {
                pp_st_u8(fp + 0x53, 0);
                SF(s0 + 0x34, f22 + f16 * F(DT));
                SF(0x803BA87Cu, f16);
            } else {
                SF(0x803BA87Cu, f16);
                if (f2 < f22 - f16 * F(DT)) {
                    pp_st_u8(fp + 0x53, 0);
                    SF(s0 + 0x34, f22 - f16 * F(DT));
                    SF(0x803BA87Cu, f16);
                }
            }
        }
        {
            f32 y = F(s0 + 0x34), x = 50.0f * f18, z = F(s0 + 0x38);
            SF(s0 + 0x574, y);
            SF(s0 + 0x578, z);
            SF(s0 + 0x570, x + f20b);
            CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(s3), pp_af(f18));
        }
        CV(0x8008B32Cu, "iif", "func_8008B32C", 3, A(IDENT), A(s4), pp_af(F(S5)));
        CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(F(s0 + 8) - f28), A(s3));
        CV(0x800B5898u, "fi", "func_800B5898", 2, pp_af(F(s0 + 0x548) - f28), A(s4));
        {
            u32 str = f28 < F(s0 + 8) ? 0x803B9284u : 0x803B9294u;
            u32 l = lang();
            pp_st_u32(fp + 0x10, 1);
            u32 v = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(str), A(fp + 0x4A), A(0), A(l), A(1));
            CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 6)), A(v), A(0xFFFFFFFFu));
        }
        {
            u32 str = f28 < F(s0 + 0x548) ? 0x803B929Cu : 0x803B92ACu;
            u32 l = lang();
            pp_st_u32(fp + 0x10, 1);
            u32 v = CI(0x800B24ECu, "iiiii", "func_800B24EC", 5, A(str), A(fp + 0x4A), A(0), A(l), A(1));
            CV(0x8008D870u, "iii", "func_8008D870", 3, A((u32)(s32)pp_ld_s16(s0 + 0x546)), A(v), A(0xFFFFFFFFu));
        }
        {
            f32 f14 = F(0x803B7728u), f12 = F(0x803B7720u) * F(S5), f2 = F(s0 + 0x34);
            u8 al;
            if (f14 + f12 < f2) al = 0;
            else {
                f32 f0 = F(0x803B772Cu);
                if (f2 < f0 - f12) al = 0;
                else if (f14 < f2) al = pp_f2i_u8(255.0f - ((f2 - f14) * 255.0f) / f12);
                else if (f2 < f0) al = pp_f2i_u8(255.0f - ((f0 - f2) * 255.0f) / f12);
                else al = 0xFF;
            }
            pp_st_u8(s0 + 0x3C, al);
        }
        if (row_ok(s1) == 0) pp_st_u8(s0 + 0x3C, 0);
        {
            u8 v = pp_ld_u8(s0 + 0x3C);
            pp_st_u8(s0 + 0x57C, v);
            pp_st_u8(fp + 0x47, v);
        }
        CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)pp_ld_s16(s0 + 6)), A(fp + 0x44));
        CV(0x8008E06Cu, "ii", "func_8008E06C", 2, A((u32)(s32)pp_ld_s16(s0 + 0x546)), A(fp + 0x44));
        if (row_ok(s1) == 0) {
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 0x544)), A(0), A(0xF));
            continue;
        }
        if (pp_ld_u8(s0 + 0x3C) == 0) {
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
            CV(0x8008AE8Cu, "iii", "model_data_load", 3, A(pp_ld_u32(s0 + 0x544)), A(0), A(0xF));
        } else {
            CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s0 + 4)), A(0), A(0xF));
            CV(0x8008B0D8u, "iii", "model_transform_setup", 3, A(pp_ld_u32(s0 + 0x544)), A(0), A(0xF));
        }
        f24 = f24 - F(0x803B7720u) * F(S5);
    }
    if (pp_ld_s8(fp + 0x53) == 1) SF(0x803BA87Cu, f26);
    pp_st_u32(0x803B7718u, 0);
}

/* 0x8038C5EC (SELECT TRACK per-frame update, called every frame by
 * 0x8038E5DC; frame 0xB0, s0 / f20 clobbered unsaved): the row list
 * 0x8038BBB4; the row-kind table rebuilt: count 0x803BA898 = 0, every row
 * kind 0..20 that 0x8038ACB0 offers appended to 0x803BA8B0. Sky angle
 * 0x803B8290 turns (30 x dt): down by 0x803B92FC (modulo 0x803B9300) when
 * exactly one of s8 0x80152570 / 0x80140A04 is set, else up by 0x803B9308
 * (modulo 0x803B9304). The 0x18-byte records 0x803BA918 (count 0x803BA852):
 * slot +0x14 = (j - index 0x803BA856) mod count, a slot change moves +0x10
 * by 100 (down when it is the next slot's), +4 / +0x10 slide by (record
 * index: +0x10 - +4) / 10 x 30 dt, wrapped into +-50 count. The camera
 * 0x803B9A90 +4 eases a tenth x 30 dt toward 0x803B7A20[record byte 0] - 5;
 * the sky transform (sp+0x5C: 0x8008D6B0 identity, 0x80090E9C (angle),
 * 0x800FD754 (2, 1, 2.5)). */
void fe_track_frame(void)
{
    PP_FRAME_ROM(fp, 0xB0);
    CV(0x8038BBB4u, "", "fe_track_rows", 0);
    pp_st_u16(0x803BA898u, 0);
    for (s32 a2 = 0; a2 < 0x15; a2++) {
        if (row_ok(a2) != 0) {
            s32 c = pp_ld_s16(0x803BA898u);
            pp_st_s16(KIND(c), (s16)a2);
            pp_st_s16(0x803BA898u, (s16)(c + 1));
        }
    }
    f32 f18 = F(DT) * 30.0f;
    {
        s32 v0 = pp_ld_s8(0x80152570u);
        int dec = v0 != 0 ? pp_ld_s8(0x80140A04u) == 0 : pp_ld_s8(0x80140A04u) != 0;
        if (dec) {
            f32 f12 = F(0x803B8290u) - F(0x803B92FCu) * f18;
            SF(0x803B8290u, f12);
            if (f12 < 0.0f) SF(0x803B8290u, f12 + F(0x803B9300u));
        } else {
            f32 f0 = F(0x803B9304u);
            f32 f12 = F(0x803B8290u) + F(0x803B9308u) * f18;
            SF(0x803B8290u, f12);
            if (f0 <= f12) SF(0x803B8290u, f12 - f0);
        }
    }
    const u32 T = 0x803BA918u;
    u32 t3 = T + (u32)(pp_ld_s16(0x803BA856u) * 24);
    {
        s32 sub = pp_ld_s16(0x803BA856u);
        f32 f14 = ((F(t3 + 0x10) - F(t3 + 4)) / 10.0f) * f18;
        s32 n = pp_ld_s16(0x803BA852u);
        if (n > 0) {
            u32 end = T + (u32)(n * 24);
            s32 a3 = -sub;
            u32 v0 = T;
            do {
                s32 v1 = a3 < 0 ? a3 + n : a3;
                s32 a0 = pp_ld_s8(v0 + 0x14);
                if (v1 != a0) {
                    s32 a2 = v1 - 1 < 0 ? n - 1 : v1 - 1;
                    if (a2 == a0) SF(v0 + 0x10, F(v0 + 0x10) - 100.0f);
                    else SF(v0 + 0x10, F(v0 + 0x10) + 100.0f);
                    pp_st_u8(v0 + 0x14, (u8)v1);
                }
                if (!(f14 == 0.0f)) {
                    s32 w = n * 100;
                    SF(v0 + 4, F(v0 + 4) + f14);
                    f32 f2 = F(v0 + 4);
                    s32 h = w / 2;
                    if (f2 < (f32)(-h)) {
                        f32 f4 = F(v0 + 0x10), f0 = (f32)w;
                        SF(v0 + 4, f2 + f0);
                        SF(v0 + 0x10, f4 + f0);
                    } else if ((f32)h < f2) {
                        f32 f8 = F(v0 + 0x10), f0 = (f32)w;
                        SF(v0 + 4, f2 - f0);
                        SF(v0 + 0x10, f8 - f0);
                    }
                }
                v0 += 0x18;
                a3++;
            } while (v0 < end);
        }
    }
    {
        s32 t8 = pp_ld_s8(t3);
        f32 f4 = F(0x803B7A20u + (u32)(t8 * 4));
        const u32 V = 0x803B9A90u;
        f32 f0 = F(V + 4);
        SF(V + 4, f0 + (((f4 - 5.0f) - f0) / 10.0f) * f18);
        CV(0x8008D6B0u, "ii", "math_utility", 2, A(IDENT), A(fp + 0x5C));
    }
    CV(0x80090E9Cu, "fi", "func_80090E9C", 2, pp_af(F(0x803B8290u)), A(fp + 0x5C));
    pp_st_f32(fp + 0x10, 2.5f);
    CV(0x800FD754u, "iifff", "func_800FD754", 5, A(fp + 0x5C), A(fp + 0x5C), pp_af(2.0f), pp_af(1.0f), pp_af(2.5f));
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_frame(const PPArg *a) { RET0; (void)a; fe_track_frame(); return r; }
static PPRet t_rows(const PPArg *a) { RET0; (void)a; fe_track_rows(); return r; }
static PPRet t_snd_stop(const PPArg *a) { RET0; (void)a; fe_track_snd_stop(); return r; }
static PPRet t_snd_release(const PPArg *a) { RET0; (void)a; fe_track_snd_release(); return r; }
static PPRet t_venue_load(const PPArg *a) { RET0; (void)a; fe_track_venue_load(); return r; }
static PPRet t_venue_anim(const PPArg *a) { RET0; (void)a; fe_track_venue_anim(); return r; }
static PPRet t_venue_draw(const PPArg *a) { RET0; (void)a; fe_track_venue_draw(); return r; }
static PPRet t_light(const PPArg *a) { RET0; fe_track_light((s32)a[0].v.i); return r; }
static const PPPortInfo tf_8038C5EC = { "fe_track_frame", 0x8038C5ECu, "", 'v', 32, t_frame, 'A' };
static const PPPortInfo tf_8038BBB4 = { "fe_track_rows", 0x8038BBB4u, "", 'v', 32, t_rows, 'A' };
static const PPPortInfo tf_8038AE50 = { "fe_track_snd_stop", 0x8038AE50u, "", 'v', 32, t_snd_stop, 'A' };
static const PPPortInfo tf_8038B388 = { "fe_track_snd_release", 0x8038B388u, "", 'v', 32, t_snd_release, 'A' };
static const PPPortInfo tf_8038AEB0 = { "fe_track_venue_load", 0x8038AEB0u, "", 'v', 32, t_venue_load, 'A' };
static const PPPortInfo tf_8038B3EC = { "fe_track_venue_anim", 0x8038B3ECu, "", 'v', 32, t_venue_anim, 'A' };
static const PPPortInfo tf_8038A820 = { "fe_track_venue_draw", 0x8038A820u, "", 'v', 32, t_venue_draw, 'A' };
static const PPPortInfo tf_8038A634 = { "fe_track_light", 0x8038A634u, "i", 'v', 32, t_light, 'A' };
const PPPortInfo *const fe10_trackframe_entries[] = {
    &tf_8038C5EC, &tf_8038BBB4, &tf_8038AE50, &tf_8038B388, &tf_8038AEB0, &tf_8038B3EC, &tf_8038A820, &tf_8038A634, NULL
};
