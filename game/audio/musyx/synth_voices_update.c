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
 * action runs: 1 seqStop, 2 seqPause, 3 pp_seqMute(id, 0, 0). It ends with
 * pp_hw_voices_update_done_noop().
 *
 * ROM: 0x8001A658 (2812 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_hwStart(u32 index);
void pp_hw_voice_hold_clear(s32 index);
void pp_hwSetPitch(s32 index, u16 rate);
void pp_hwSetVolume(s32 index, u32 volume, u32 pan, u32 span, u32 aux);
void pp_hw_voices_update_done_noop(void);
void pp_seqPause(u32 identifier);
void pp_seqStop(u32 identifier);
u32 pp_synth_portamento_apply(VoiceState *state, u32 target);
void pp_synthInitPortamento(VoiceState *state);
u32 pp_synth_key_to_pitch(VoiceState *state, u32 key);
s16 pp_sndSin(u16 phase);
void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value);
u16 pp_inpGetVolume(VoiceState *voice);
u16 pp_inpGetPanning(VoiceState *voice);
u16 pp_inpGetSurPanning(VoiceState *voice);
u16 pp_inpGetPitchBend(VoiceState *voice);
u16 pp_inpGetDoppler(VoiceState *voice);
u16 pp_inpGetModulation(VoiceState *voice);
u16 pp_inpGetPedal(VoiceState *voice);
u16 pp_inpGetPortamento(VoiceState *voice);
u16 pp_inpGetReverb(VoiceState *voice);
void pp_macHandle(VoiceState *v);
u8 pp_hwIsActive(s32 index);
void pp_seqMute(u32 identifier, u32 first, u32 second);

void pp_synth_voices_update(void);

#define CLAMP7F(x) ((s32)(x) < 0x7F0001 ? (s32)(x) : 0x7F0000)

/* one step of a low frequency oscillator: the phase advances by the tick, the value is the sine table at phase / period */
static u32 lfo_step(u32 *phase, u32 period)
{
    u32 ph = *phase + ticks_04BE90;
    u32 a0;
    *phase = ph;
    a0 = pp_div_u32(pp_rem_u32(ph, period) << 4, period >> 8) & 0xFFFF;
    return pp_sndSin(a0);
}

/* a ramp: *dst = target - (time >> 8) * rate, clamped to 0 .. 0x7F0000 (the upper test is unsigned) */
static void ramp(u32 *dst, u32 target, u32 rate, u32 time)
{
    s32 v = (s32)(target - (time >> 8) * rate);
    *dst = (u32)v;
    if (v < 0) {
        *dst = 0;
    } else {
        u32 c = *dst;
        *dst = c < 0x7F0001u ? c : 0x7F0000u;
    }
}

/* the update of one voice (the original's loop body; `return` is its jump to the next voice) */
static void voice_update(VoiceState *v, s32 index)
{
    u32 addr = nat_map_n64(v);
    u32 s0, a3, a1;
    s32 s1, vol;
    u32 k;
    if (v->command00 != 0) {
        pp_macHandle(v);
    } else if (pp_hwIsActive(index) == 0) {
        return;
    }
    if (v->activeBD != 0)
        return;
    /* the two LFOs */
    if (v->lfo_vj_period_16C != 0) {
        u32 r = lfo_step(&v->lfo_vj_phase, v->lfo_vj_period_16C);
        v->lfo170 = (s16)(u16)r;
    }
    if (v->lfo_1_period != 0) {
        u32 r = lfo_step(&v->lfo_1_phase, v->lfo_1_period);
        v->lfo17C = (s16)(u16)r;
    }
    /* the vibrato LFO */
    if (v->flags & 0x4000u) {
        u32 per = v->vibrato_period;
        u32 ph = v->vibrato_phase + ticks_04BE90;
        u32 a0;
        v->vibrato_phase = ph;
        ph = v->vibrato_phase;
        a0 = pp_div_u32(pp_rem_u32(ph, per) << 4, per >> 8) & 0xFFFF;
        v->vibrato_value = pp_sndSin(a0);
    }
    /* the two pitch sweeps: counter, step and accumulated offset */
    for (k = 0; k != 2; k++) {
        u8 c;
        if (v->sweepNumber48[k] == 0)
            continue;
        c = (u8)(v->sweepCountB0[k] - 1);
        v->sweepCountB0[k] = c;
        if (c == 0) {
            v->sweepCountB0[k] = v->sweepNumber48[k];
            v->words40[k] = 0;
        } else {
            v->words40[k] = v->words40[k] + v->sweepAddition7C[k];
        }
    }
    /* the sustain pedal sets 0x40000000 */
    if (v->channel != 0xFF && !(pp_inpGetPedal(v) < 0x1F81))
        v->flags |= 0x40000000u;
    else
        v->flags &= 0xBFFFFFFFu;
    s0 = v->flags;
    if (!(s0 & 0x1000u)) {
        if (v->channel != 0xFF) {
            if (pp_inpGetPortamento(v) < 0x1F81) {
                v->flags &= ~0x800u;
                pp_synth_porta_flag_set(v->channel, v->set, 0);
                s0 = v->flags;
            } else {
                s0 = v->flags;
                if (!(s0 & 0x800u)) {
                    pp_synthInitPortamento(v);
                    s0 = v->flags;
                }
                v->flags = s0 | 0x800u;
                s0 = v->flags;
            }
        }
        v->flags = s0 | 0x2000u;
        s0 = v->flags;
    }
    if (s0 & 0x20u) {
        v->flags = s0 & ~0x20u;
        v->flags |= 0x10u;
        pp_hwStart(index);
        s0 = v->flags;
    }
    if ((s0 & 0x80u) && !(s0 & 0x40000000u)) {
        v->flags = s0 & ~0x90u;
        pp_hw_voice_hold_clear(index);
    }
    /* the age counter */
    if (v->age28 != 0) {
        v->age28 = v->age28 - v->ageSpeed2C * ticks_04BE90;
        if ((s32)v->age28 < 0)
            v->age28 = 0;
    }
    /* the pan ramp */
    if (v->flags & 0x10000u) {
        ramp(&v->panning38, v->pan_target, v->panDelta3C, v->pan_ramp_time);
        v->pan_ramp_time = v->pan_ramp_time - ticks_04BE90;
        if (v->pan_ramp_time == 0) {
            v->flags &= 0xFFFEFFFFu;
            v->panning38 = v->pan_target;
        }
    }
    /* the pitch: the key and detune, the pitch wheel, the vibrato */
    s1 = (s32)((u32)v->key << 16) + (v->cents << 16) / 100;
    s0 = v->flags;
    {
        u32 pb = 0;
        int have = 1;
        if (s0 & 0x40010u) {
            if (v->channel == 0xFF) {
                have = 0;
            } else {
                pb = pp_inpGetPitchBend(v);
                v->pitch_bend = (u16)pb;
                s0 = v->flags;
            }
        } else {
            pb = v->pitch_bend;
        }
        if (have && pb != 0x2000u) {
            s32 d = (s32)(pb - 0x2000u);
            if (d >= 0)
                s1 += (s32)((v->bend_range_up * (u32)d) << 3);
            else
                s1 += (s32)((v->bend_range_down * (u32)d) << 3);
        }
    }
    if (s0 & 0x4000u) {
        u32 a1v = ((u32)v->vibrato_depth_keys << 8) + (u32)((v->vibrato_depth_cents << 8) / 100);
        u32 v1;
        if ((s0 & 0x8000u) && v->channel != 0xFF) {
            u32 m = pp_inpGetModulation(v);
            v1 = (u32)((s32)((u32)((s32)m >> 7) * v->vibrato_value) >> 7);
        } else {
            v1 = v->vibrato_value;
        }
        s1 += (s32)(a1v * v1) >> 4;
    }
    {
        u32 p = pp_synth_portamento_apply(v, s1);
        p = pp_synth_key_to_pitch(v, p);
        p = p + v->words40[0] + v->words40[1];
        if (v->channel != 0xFF)
            p = (pp_inpGetDoppler(v) * (p >> 16)) >> 13;
        else
            p = p >> 16;
        pp_hwSetPitch(index, p & 0xFFFF);
    }
    a3 = 0;
    /* the volume ramp */
    if (v->flags & 0x20000u) {
        ramp(&v->volume30, v->volume_target, (u32)v->volume_delta, v->volume_ramp_time);
        v->volume_ramp_time = v->volume_ramp_time - ticks_04BE90;
        if ((s32)v->volume_ramp_time <= 0) {
            v->flags &= 0xFFFDFFFFu;
            v->volume30 = v->volume_target;
        }
    }
    /* the volume chain: voice, fader group, master fader of music or effects, curve, channel volume */
    {
        ChannelState *g = &NAT_AT(synth_channels, v->groupBE);
        ChannelState *m = &NAT_AT(synth_channels, v->external4C ? 0x16 : 0x15);
        u32 v1, a0;
        vol = (s32)((u32)((s32)g->pauseVolume >> 16) * (u32)((s32)v->volume30 >> 7));
        vol = (s32)((u32)((s32)g->volume >> 16) * (u32)(vol >> 7));
        s1 = (s32)v->panning38;
        vol = (s32)((u32)((s32)m->volume >> 16) * (u32)(vol >> 7));
        v1 = v->volume_curve;
        if (v1 != 0xFF)
            vol = (s32)(NAT_AT(arr_8004F2B8, v1) * (u32)(vol >> 7));
        a0 = v->channel;
        a1 = a0;
        if (synth.mono == 0) {
            if (a0 == 0xFF) {
                a3 = 0;
            } else {
                vol = (s32)((u32)(pp_inpGetVolume(v) >> 7) * (u32)(vol >> 7));
                if (s1 != 0x800000) {
                    s32 pn = pp_inpGetPanning(v);
                    s1 = (s32)((u32)s1 + ((u32)((pn >> 7) - 0x40) << 16));
                    if (s1 < 0)
                        s1 = 0;
                    else
                        s1 = CLAMP7F(s1);
                }
                a3 = pp_inpGetSurPanning(v) << 9;
                a3 = (u32)CLAMP7F(a3);
            }
        } else {
            if (a0 != 0xFF)
                vol = (s32)((u32)(pp_inpGetVolume(v) >> 7) * (u32)(vol >> 7));
            s1 = 0x400000;
        }
        v1 = 0;
        if (a1 != 0xFF) {
            s32 x = pp_inpGetReverb(v);
            s32 y = (s32)((u32)(x >> 7) * (u32)vol) >> 7;
            y = CLAMP7F(y);
            y = (s32)((u32)(y >> 7) * v->depth99);
            y = CLAMP7F(y);
            y = (s32)(((u32)v->flag9A << 16) + (u32)y);
            v1 = (u32)CLAMP7F(y);
        }
        {
            u32 t6 = (u32)(vol >> 8);
            v->output_level = (u8)(t6 >> 8);
            v->output_level_lo = (u8)t6;
        }
        pp_hwSetVolume(index, vol, s1, a3, v1);
    }
}

/* synth_voices_update @ 0x8001A658 */
void pp_synth_voices_update(void)
{
    s32 index;
    u32 i;
    for (index = 0; index < snd_engine_8004FA18.voice_count; index++)
        voice_update(&NAT_AT(synth_voice_table, index), index);
    /* the fader groups: the fade of the volume, then the fade of the pause volume (and the action when a fade ends) */
    for (i = 0; i < 32; i++) {
        ChannelState *c = &synth_channels[i];
        u32 v1 = c->time;
        if (v1 != 0) {
            s32 v0 = (s32)(c->target - (u32)c->delta * (u32)((s32)v1 >> 8));
            u32 tick;
            c->volume = (u32)v0;
            tick = ticks_04BE90;
            if (v0 < 0) {
                c->volume = 0;
                v1 = c->time;
            }
            v1 = v1 - tick;
            c->time = v1;
            if (!((s32)v1 > 0)) {
                u32 act = c->seqMode;
                c->time = 0;
                c->volume = c->target;
                if (act == 1)
                    pp_seqStop(c->seqId);
                else if (act == 2)
                    pp_seqPause(c->seqId);
                else if (act == 3)
                    pp_seqMute(c->seqId, 0, 0);
            }
        }
        v1 = c->pauseTime;
        if (v1 != 0) {
            s32 v0 = (s32)(c->pauseTarget - c->pauseDelta * (u32)((s32)v1 >> 8));
            u32 tick;
            c->pauseVolume = (u32)v0;
            tick = ticks_04BE90;
            if (v0 < 0) {
                c->pauseVolume = 0;
                v1 = c->pauseTime;
            }
            v1 = v1 - tick;
            c->pauseTime = v1;
            if (!((s32)v1 > 0)) {
                c->pauseTime = 0;
                c->pauseVolume = c->pauseTarget;
            }
        }
    }
    pp_hw_voices_update_done_noop();
}

PPRet pp_thunk_synth_voices_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_voices_update();
    return r;
}
const PPPortInfo pp_info_synth_voices_update = { "synth_voices_update", 0x8001A658u, "", 'v', 32, pp_thunk_synth_voices_update, 'o' };
