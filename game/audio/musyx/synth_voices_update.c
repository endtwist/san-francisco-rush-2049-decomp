/*
 * synth_voices_update — MusyX synth: the per-tick update of every voice.
 *
 * For each voice record (416 bytes from 0x8004BEB8, one per voice up to the
 * count at 0x8004FA18): runs the SoundMacro interpreter (macHandle) for a
 * live voice, or skips an idle one whose hardware voice has stopped; skips
 * voices marked busy (offset 0xBD). It advances the two LFOs and the vibrato
 * LFO through the sine table, steps the two pitch sweep counters, reads the
 * sustain pedal (setting flag 0x40000000) and portamento controllers, starts
 * the hardware voice for a pending start (flag 0x20) and clears the hold for
 * a pending release (0x80, unless the pedal holds it). Volume and pan ramps
 * (flags 0x20000 and 0x10000) and the age counter (offset 0x28) are stepped.
 * The pitch is the note plus detune, pitch wheel, vibrato, portamento,
 * converted with synth_key_to_pitch(), the two sweep offsets and the doppler
 * input, and goes to hwSetPitch(). The volume is the voice volume times its
 * fader group, the music or effects master fader (groups 21 and 22, by the
 * external flag at offset 0x4C), an optional curve byte and the channel
 * volume; pan, surround pan and reverb send come from the channel's
 * controllers (mono mode, 0x8004F2F8, forces pan centre and no surround) and
 * everything goes to hwSetVolume(). After the voices, the 32 fader groups
 * (40 bytes each from 0x8004F300) are stepped, and when a fade ends its
 * action runs: 1 seqStop, 2 seqPause, 3 seqMute(id, 0, 0). It ends with
 * hw_voices_update_done_noop().
 *
 * ROM: 0x8001A658 (2812 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

#define TICK()  pp_ld_u32(0x8004BE90u)
#define CLAMP7F(x) ((s32)(x) < 0x7F0001 ? (s32)(x) : 0x7F0000)

static u32 lfo(u32 ph_addr, u32 period)
{
    u32 ph = pp_ld_u32(ph_addr) + LD(ticks_04BE90);
    pp_st_u32(ph_addr, ph);
    ph = pp_ld_u32(ph_addr);
    u32 a0 = pp_div_u32(pp_rem_u32(ph, period) << 4, period >> 8) & 0xFFFF;
    return sndSin(a0);
}

/* ramp: dst = target - (time >> 8) * rate, clamped 0..0x7F0000 (unsigned upper test) */
static void ramp(u32 s2, u32 dst, u32 target, u32 rate, u32 time)
{
    s32 v = (s32)(pp_ld_u32(s2 + target) - (pp_ld_u32(s2 + time) >> 8) * pp_ld_u32(s2 + rate));
    pp_st_u32(s2 + dst, (u32)v);
    if (v < 0) {
        pp_st_u32(s2 + dst, 0);
    } else {
        u32 c = pp_ld_u32(s2 + dst);
        pp_st_u32(s2 + dst, c < 0x7F0001u ? c : 0x7F0000u);
    }
}

void pp_synth_voices_update(void)
{
    u32 s2 = 0x8004BEB8u;
    s32 s6 = 0;
    if (LD(snd_engine.voice_count) == 0)
        goto groups;
    do {
        u32 s0, a3, a1;
        s32 s1, vol;
        if (pp_ld_u32(s2) != 0) {
            macHandle(s2);
        } else if (hwIsActive(s6) == 0) {
            goto next;
        }
        if (pp_ld_u8(s2 + 0xBD) != 0)
            goto next;
        /* two LFOs */
        for (s32 k = 0; k < 0x18; k += 0xC) {
            u32 q = s2 + (u32)k;
            u32 per = pp_ld_u32(q + 0x16C);
            if (per != 0) {
                u32 v = lfo(q + 0x168, per);
                pp_st_u8(q + 0x170, (u8)(v >> 8));
                pp_st_u8(q + 0x171, (u8)v);
            }
        }
        /* vibrato LFO */
        if (pp_ld_u32(s2 + 0x24) & 0x4000u) {
            u32 per = pp_ld_u32(s2 + 0x70);
            u32 ph = pp_ld_u32(s2 + 0x6C) + LD(ticks_04BE90);
            pp_st_u32(s2 + 0x6C, ph);
            ph = pp_ld_u32(s2 + 0x6C);
            u32 a0 = pp_div_u32(pp_rem_u32(ph, per) << 4, per >> 8) & 0xFFFF;
            pp_st_u32(s2 + 0x74, sndSin(a0));
        }
        /* two step counters */
        for (u32 a0 = 0; a0 != 2; a0++) {
            if (pp_ld_u8(s2 + 0x48 + a0) == 0)
                continue;
            u8 c = (u8)(pp_ld_u8(s2 + 0xB0 + a0) - 1);
            pp_st_u8(s2 + 0xB0 + a0, c);
            if (c == 0) {
                pp_st_u8(s2 + 0xB0 + a0, pp_ld_u8(s2 + 0x48 + a0));
                pp_st_u32(s2 + 0x40 + 4 * a0, 0);
            } else {
                pp_st_u32(s2 + 0x40 + 4 * a0, pp_ld_u32(s2 + 0x40 + 4 * a0) + pp_ld_u32(s2 + 0x7C + 4 * a0));
            }
        }
        /* sustain pedal -> 0x40000000 */
        if (pp_ld_u8(s2 + 0x4A) != 0xFF &&
            !(inpGetPedal(s2) < 0x1F81))
            pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) | 0x40000000u);
        else
            pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) & 0xBFFFFFFFu);
        s0 = pp_ld_u32(s2 + 0x24);
        if (!(s0 & 0x1000u)) {
            if (pp_ld_u8(s2 + 0x4A) != 0xFF) {
                if (inpGetPortamento(s2) < 0x1F81) {
                    pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) & ~0x800u);
                    synth_porta_flag_set(pp_ld_u8(s2 + 0x4A), pp_ld_u8(s2 + 0x4B), 0);
                    s0 = pp_ld_u32(s2 + 0x24);
                } else {
                    s0 = pp_ld_u32(s2 + 0x24);
                    if (!(s0 & 0x800u)) {
                        synthInitPortamento(s2);
                        s0 = pp_ld_u32(s2 + 0x24);
                    }
                    pp_st_u32(s2 + 0x24, s0 | 0x800u);
                    s0 = pp_ld_u32(s2 + 0x24);
                }
            }
            pp_st_u32(s2 + 0x24, s0 | 0x2000u);
            s0 = pp_ld_u32(s2 + 0x24);
        }
        if (s0 & 0x20u) {
            pp_st_u32(s2 + 0x24, s0 & ~0x20u);
            pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) | 0x10u);
            hwStart(s6);
            s0 = pp_ld_u32(s2 + 0x24);
        }
        if ((s0 & 0x80u) && !(s0 & 0x40000000u)) {
            pp_st_u32(s2 + 0x24, s0 & ~0x90u);
            hw_voice_hold_clear(s6);
        }
        /* +0x28 timer */
        {
            u32 v0 = pp_ld_u32(s2 + 0x28);
            if (v0 != 0) {
                pp_st_u32(s2 + 0x28, v0 - pp_ld_u16(s2 + 0x2C) * LD(ticks_04BE90));
                if ((s32)pp_ld_u32(s2 + 0x28) < 0)
                    pp_st_u32(s2 + 0x28, 0);
            }
        }
        /* pan ramp */
        if (pp_ld_u32(s2 + 0x24) & 0x10000u) {
            ramp(s2, 0x38, 0xAC, 0x3C, 0xA8);
            pp_st_u32(s2 + 0xA8, pp_ld_u32(s2 + 0xA8) - LD(ticks_04BE90));
            if (pp_ld_u32(s2 + 0xA8) == 0) {
                pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) & 0xFFFEFFFFu);
                pp_st_u32(s2 + 0x38, pp_ld_u32(s2 + 0xAC));
            }
        }
        /* pitch */
        s1 = (s32)((u32)pp_ld_u16(s2 + 0x50) << 16) + (pp_ld_s8(s2 + 0xC0) << 16) / 100;
        s0 = pp_ld_u32(s2 + 0x24);
        {
            u32 pb;
            int have = 1;
            if (s0 & 0x40010u) {
                if (pp_ld_u8(s2 + 0x4A) == 0xFF) {
                    have = 0;
                } else {
                    pb = inpGetPitchBend(s2);
                    pp_st_u8(s2 + 0xB8, (u8)(pb >> 8));
                    pp_st_u8(s2 + 0xB9, (u8)pb);
                    s0 = pp_ld_u32(s2 + 0x24);
                }
            } else {
                pb = pp_ld_u16(s2 + 0xB8);
            }
            if (have && pb != 0x2000u) {
                s32 d = (s32)(pb - 0x2000u);
                if (d >= 0)
                    s1 += (s32)((pp_ld_u8(s2 + 0x6B) * (u32)d) << 3);
                else
                    s1 += (s32)((pp_ld_u8(s2 + 0x6A) * (u32)d) << 3);
            }
        }
        if (s0 & 0x4000u) {
            u32 a1v = ((u32)pp_ld_u8(s2 + 0x78) << 8) + (u32)((pp_ld_u8(s2 + 0x79) << 8) / 100);
            u32 v1;
            if ((s0 & 0x8000u) && pp_ld_u8(s2 + 0x4A) != 0xFF) {
                u32 m = inpGetModulation(s2);
                v1 = (u32)((s32)((u32)((s32)m >> 7) * pp_ld_u32(s2 + 0x74)) >> 7);
            } else {
                v1 = pp_ld_u32(s2 + 0x74);
            }
            s1 += (s32)(a1v * v1) >> 4;
        }
        {
            u32 p = synth_portamento_apply(s2, s1);
            p = synth_key_to_pitch(s2, p);
            p = p + pp_ld_u32(s2 + 0x40) + pp_ld_u32(s2 + 0x44);
            if (pp_ld_u8(s2 + 0x4A) != 0xFF)
                p = (inpGetDoppler(s2) * (p >> 16)) >> 13;
            else
                p = p >> 16;
            hwSetPitch(s6, p & 0xFFFF);
        }
        a3 = 0;
        /* volume ramp */
        if (pp_ld_u32(s2 + 0x24) & 0x20000u) {
            ramp(s2, 0x30, 0x88, 0x84, 0xB4);
            pp_st_u32(s2 + 0xB4, pp_ld_u32(s2 + 0xB4) - LD(ticks_04BE90));
            if ((s32)pp_ld_u32(s2 + 0xB4) <= 0) {
                pp_st_u32(s2 + 0x24, pp_ld_u32(s2 + 0x24) & 0xFFFDFFFFu);
                pp_st_u32(s2 + 0x30, pp_ld_u32(s2 + 0x88));
            }
        }
        /* volume chain */
        {
            u32 g = 0x8004F300u + pp_ld_u8(s2 + 0xBE) * 0x28u;
            u32 m = 0x8004F300u + (pp_ld_u8(s2 + 0x4C) ? 0x16u : 0x15u) * 0x28u;
            u32 v1, a0;
            vol = (s32)((u32)((s32)pp_ld_u32(g + 0x18) >> 16) * (u32)((s32)pp_ld_u32(s2 + 0x30) >> 7));
            vol = (s32)((u32)((s32)pp_ld_u32(g) >> 16) * (u32)(vol >> 7));
            s1 = (s32)pp_ld_u32(s2 + 0x38);
            vol = (s32)((u32)((s32)pp_ld_u32(m) >> 16) * (u32)(vol >> 7));
            v1 = pp_ld_u8(s2 + 0x2F);
            if (v1 != 0xFF)
                vol = (s32)(pp_ld_u8(0x8004F2B8u + v1) * (u32)(vol >> 7));
            a0 = pp_ld_u8(s2 + 0x4A);
            a1 = a0;
            if (LD(g_synth.mono) == 0) {
                if (a0 == 0xFF) {
                    a3 = 0;
                } else {
                    vol = (s32)((u32)(inpGetVolume(s2) >> 7) * (u32)(vol >> 7));
                    if (s1 != 0x800000) {
                        s32 pn = inpGetPanning(s2);
                        s1 = (s32)((u32)s1 + ((u32)((pn >> 7) - 0x40) << 16));
                        if (s1 < 0)
                            s1 = 0;
                        else
                            s1 = CLAMP7F(s1);
                    }
                    a3 = inpGetSurPanning(s2) << 9;
                    a3 = (u32)CLAMP7F(a3);
                }
            } else {
                if (a0 != 0xFF)
                    vol = (s32)((u32)(inpGetVolume(s2) >> 7) * (u32)(vol >> 7));
                s1 = 0x400000;
            }
            v1 = 0;
            if (a1 != 0xFF) {
                s32 x = inpGetReverb(s2);
                s32 y = (s32)((u32)(x >> 7) * (u32)vol) >> 7;
                y = CLAMP7F(y);
                y = (s32)((u32)(y >> 7) * pp_ld_u8(s2 + 0x99));
                y = CLAMP7F(y);
                y = (s32)(((u32)pp_ld_u8(s2 + 0x9A) << 16) + (u32)y);
                v1 = (u32)CLAMP7F(y);
            }
            {
                u32 t6 = (u32)(vol >> 8);
                pp_st_u8(s2 + 0xC2, (u8)(t6 >> 8));
                pp_st_u8(s2 + 0xC3, (u8)t6);
            }
            hwSetVolume(s6, vol, s1, a3, v1);
        }
    next:
        s6++;
        s2 += 0x1A0;
    } while (s6 < LD(snd_engine.voice_count));
groups:
    for (u32 s0 = 0x8004F300u; s0 != 0x8004F800u; s0 += 0x28) {
        u32 v1 = pp_ld_u32(s0 + 0xC);
        if (v1 != 0) {
            s32 v0 = (s32)(pp_ld_u32(s0 + 4) - pp_ld_u32(s0 + 8) * (u32)((s32)v1 >> 8));
            u32 tick;
            pp_st_u32(s0, (u32)v0);
            tick = LD(ticks_04BE90);
            if (v0 < 0) {
                pp_st_u32(s0, 0);
                v1 = pp_ld_u32(s0 + 0xC);
            }
            v1 = v1 - tick;
            pp_st_u32(s0 + 0xC, v1);
            if (!((s32)v1 > 0)) {
                u32 act = pp_ld_u8(s0 + 0x15);
                pp_st_u32(s0 + 0xC, 0);
                pp_st_u32(s0, pp_ld_u32(s0 + 4));
                if (act == 1)
                    seqStop(pp_ld_u32(s0 + 0x10));
                else if (act == 2)
                    seqPause(pp_ld_u32(s0 + 0x10));
                else if (act == 3)
                    seqMute(pp_ld_u32(s0 + 0x10), 0, 0);
            }
        }
        v1 = pp_ld_u32(s0 + 0x24);
        if (v1 != 0) {
            s32 v0 = (s32)(pp_ld_u32(s0 + 0x1C) - pp_ld_u32(s0 + 0x20) * (u32)((s32)v1 >> 8));
            u32 tick;
            pp_st_u32(s0 + 0x18, (u32)v0);
            tick = LD(ticks_04BE90);
            if (v0 < 0) {
                pp_st_u32(s0 + 0x18, 0);
                v1 = pp_ld_u32(s0 + 0x24);
            }
            v1 = v1 - tick;
            pp_st_u32(s0 + 0x24, v1);
            if (!((s32)v1 > 0)) {
                pp_st_u32(s0 + 0x24, 0);
                pp_st_u32(s0 + 0x18, pp_ld_u32(s0 + 0x1C));
            }
        }
    }
    hw_voices_update_done_noop();
}

PPRet pp_thunk_synth_voices_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_voices_update();
    return r;
}
const PPPortInfo pp_info_synth_voices_update = { "synth_voices_update", 0x8001A658u, "", 'v', 32, pp_thunk_synth_voices_update, 'o' };
