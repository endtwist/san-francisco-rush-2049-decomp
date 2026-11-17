/*
 * car_sound_update — per-car sound update called once per car per frame.
 *
 * Runs only while the sound flag 0x8010FFC0 is set and the car's slot is marked
 * ready (0x8010FFC4, set by car_sounds_start), and only on every second call
 * per slot (the byte at 0x8010FFCC toggles). It always calls
 * car_engine_sound_update; the rest is for sound mode 2 cars (+1996).
 *
 * Wheel layer: the four wheels whose halfword at +1564 + 2*i is 0 contribute
 * their power value (+2040) weighted by the table at 0x8011F060, giving a level
 * (0.6 x the largest weighted value) and a style (at least 0.5). Sound 36 starts
 * when the level rises above 0 and stops when it falls back to 0; level and
 * style are posted to the handle only when they change. Then it runs
 * rf_car_surface_layers and car_impact_feedback, and starts a one-shot (a sound
 * from the table at 0x801115CD, id 26 and up) at most every 0.1 s while the
 * player's words at +4 and +56 overlap and bit 16 of the car word at +2004 is
 * clear. The halfword at +1628 drives looped sound 25: 1 starts it (becomes 2),
 * 3 frees it (becomes 0).
 *
 * ROM: 0x800E05F0 (1328 bytes)
 */
#include "pp_rt.h"

static void pp_layer_set(u32 state, f32 level, f32 style);
static void pp_layer_stop(u32 e, s32 mode);
void pp_car_sound_update(u32 model);

static
void pp_layer_set(u32 state, f32 level, f32 style)
{
    {
        if (level != pp_ld_f32(state + 4 /*LayerState.level*/))
            {
                pp_st_f32(state + 4 /*LayerState.level*/, level);
                pp_call_v(0x80091E5Cu, "if", "snd_volume_set", 2, pp_ai((u32)pp_ld_s32(state + 0 /*LayerState.handle*/)), pp_af(level));
            }
        if (style != pp_ld_f32(state + 8 /*LayerState.style*/))
            {
                pp_st_f32(state + 8 /*LayerState.style*/, style);
                pp_call_v(0x80091F34u, "if", "entity_hierarchy_update", 2, pp_ai((u32)pp_ld_s32(state + 0 /*LayerState.handle*/)), pp_af(style));
            }
    }
}

static
void pp_layer_stop(u32 e, s32 mode)
{
    {
        if (mode == 2)
            pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(e + 0 /*LayerState.handle*/)));
        else
            pp_call_v(0x800BF024u, "i", "voice_release", 1, pp_ai((u32)pp_ld_s32(e + 0 /*LayerState.handle*/)));
        pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(e));
    }
}

void pp_car_sound_update(u32 model)
{
    {
        s32 original_slot = pp_ld_s16(model + 1990 /*ModelView.index*/);
        s32 slot;
        u32 entry;
        f32 style;
        f32 level;
        f32 weighted;
        f32 value;
        s32 i;
        if (!pp_ld_s8(0x8010FFC0u))
            return;
        if (pp_ld_s8(0x8010FFCCu + (u32)original_slot * 1u))
            {
                pp_st_s8(0x8010FFCCu + (u32)original_slot * 1u, 0);
                return;
            }
        pp_st_s8(0x8010FFCCu + (u32)original_slot * 1u, 1);
        if (!pp_ld_s8(0x8010FFC4u + (u32)original_slot * 1u))
            return;
        pp_call_v(0x800E0050u, "i", "car_engine_sound_update", 1, pp_ai(model));
        slot = pp_ld_s16(model + 1990 /*ModelView.index*/);
        if (pp_ld_s8(model + 1996 * 1u) == 2)
            {
                style = 0.5f;
                level = value = 0.0f;
                for (i = 0; i < 4; i++)
                    {
                        if (pp_ld_u16(model + 1564 /*ModelView.contact*/ + (u32)i * 2u) == 0)
                            {
                                weighted = pp_ld_f32(model + 2040 /*ModelView.power*/ + (u32)i * 4u) * pp_ld_f32(0x8011F060u + (u32)i * 4u);
                                value = (weighted - pp_ld_f32(0x8011F060u + (u32)i * 4u) / 2.0f) + (f32)1;
                                style = style < value ? value : style;
                                value = weighted * 0.6f;
                                level = level < value ? value : level;
                            }
                    }
                entry = 0x80140640u + (u32)slot * 20u;
                if (pp_ld_s32(entry + 0 /*LayerState.handle*/) == -1 && level > 0.0f)
                    {
                        if (pp_ld_s8(model + 1996 * 1u) == 2)
                            {
                                pp_st_s32(entry + 0 /*LayerState.handle*/, (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai(36), pp_ai((u32)(s32)pp_ld_s16(model + 1990 /*ModelView.index*/)), pp_ai(2), pp_ai(2)));
                            }
                        else
                            {
                                pp_st_s32(entry + 0 /*LayerState.handle*/, (s32)pp_call_i(0x800AED64u, "iiffffiiii", "voice_play_3d", 10, pp_ai(model + 556 * 1u), pp_ai((u32)(s32)0x801141B0u), pp_af(4.0e2f), pp_af(0.0f), pp_af(1.0f), pp_af(0.0f), pp_ai(36), pp_ai((u32)slot), pp_ai(0), pp_ai(130)));
                            }
                    }
                if (pp_ld_s32(entry + 0 /*LayerState.handle*/) != -1)
                    {
                        if (level <= 0.0f)
                            {
                                pp_layer_stop(entry, pp_ld_s8(model + 1996 * 1u));
                            }
                        else
                            if (pp_ld_s8(model + 1996 * 1u) == 2)
                                {
                                    pp_layer_set(entry, level, style);
                                }
                            else
                                {
                                    u32 pos = model + 556 * 1u;
                                    if (style != pp_ld_f32(entry + 8 /*LayerState.style*/))
                                        pp_st_f32(entry + 8 /*LayerState.style*/, style);
                                    else
                                        style = -2.0f;
                                    pp_call_v(0x800BF2B8u, "iiiff", "voice_position_set", 5, pp_ai((u32)pp_ld_s32(entry + 0 /*LayerState.handle*/)), pp_ai(pos), pp_ai((u32)(s32)0x801141B0u), pp_af(level), pp_af(style));
                                }
                    }
            }
        if (pp_ld_s8(model + 1996 * 1u) != 2)
            return;
        pp_call_v(0x800DFBA0u, "i", "rf_car_surface_layers", 1, pp_ai(model));
        pp_call_v(0x800DEF68u, "i", "car_impact_feedback", 1, pp_ai(model));
        if (pp_ld_f32(0x8002EB90u) < pp_ld_f32(0x80110020u + (u32)original_slot * 4u))
            pp_st_f32(0x80110020u + (u32)original_slot * 4u, 0.0f);
        if (!(pp_ld_s32(model + 2004 * 1u) & 16) && (pp_ld_s32(0x8014A118u + (u32)(original_slot * 76 + 4) * 1u) & pp_ld_s32(0x8014A118u + (u32)(original_slot * 76 + 56) * 1u)) && pp_ld_f32(0x8002EB90u) - pp_ld_f32(0x80110020u + (u32)original_slot * 4u) > 0.1f)
            {
                pp_st_f32(0x80110020u + (u32)original_slot * 4u, pp_ld_f32(0x8002EB90u));
                pp_st_s32(0x801407E0u + (u32)original_slot * 4u, (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai((u32)(pp_ld_s8(0x801115CDu + (u32)(original_slot * 13 + pp_ld_u8(model + 8 * 1u)) * 1u) + 26)), pp_ai((u32)original_slot), pp_ai(1), pp_ai(4)));
            }
        if (pp_ld_s16(model + 1628 * 1u) == 1)
            {
                pp_st_s32(0x801407C0u + (u32)original_slot * 4u, (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai(25), pp_ai((u32)original_slot), pp_ai(2), pp_ai(1)));
                pp_st_s16(model + 1628 * 1u, 2);
            }
        else
            if (pp_ld_s16(model + 1628 * 1u) == 3)
                {
                    pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(0x801407C0u + (u32)original_slot * 4u)));
                    pp_st_s32(0x801407C0u + (u32)original_slot * 4u, -1);
                    pp_st_s16(model + 1628 * 1u, 0);
                }
    }
}

PPRet pp_thunk_car_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sound_update(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_sound_update = { "car_sound_update", 0x800E05F0u, "i", 'v', 32, pp_thunk_car_sound_update, 'g' };
