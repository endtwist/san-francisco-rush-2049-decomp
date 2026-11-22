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
 *
 * Native: the car is a Car record (contact halfwords sviscode[0..2] and sviscode_3, the four wheel power values level_vj_level and
 * wheel_b..wheel_d), the wheel layer an element of arr_80140640. The layer helpers keep the original's mode tests.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "audio/snd_layer.h"
#include "rom_calls.h"
#undef car_impact_feedback   /* rom_calls.h: the registry call of this function */
void car_impact_feedback(Car *m);   /* input/car_impact_feedback.c */
void pp_snd_free(s32 h);
void pp_voice_release(s32 h);
void pp_snd_volume_set(s32 h, f32 opacity);
void pp_entity_hierarchy_update(s32 h, f32 value);
s32 pp_voice_play_3d(const f32 *pos, u32 a1, f32 volume, f32 a3, f32 x, f32 y, u32 index, u32 other, u32 value, u8 mode);
void pp_voice_position_set(s32 h, const f32 *p, s32 unused, f32 a, f32 b);
void pp_car_engine_sound_update(Car *vehicle);
void rf_car_surface_layers(Car *car);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);

void pp_car_sound_update(Car *model);

static u16 contact_of(const Car *model, s32 i)
{
    return i < 3 ? model->sviscode[i] : model->sviscode_3;
}

static f32 power_of(const Car *model, s32 i)
{
    switch (i) {
    case 0: return model->level_vj_level;
    case 1: return model->wheel_b;
    case 2: return model->wheel_c;
    default: return model->wheel_d;
    }
}

static void layer_set(arr_80140640_t *state, f32 level, f32 style)
{
    if (level != state->level) {
        state->level = level;
        pp_snd_volume_set(state->handle, level);
    }
    if (style != state->style) {
        state->style = style;
        pp_entity_hierarchy_update(state->handle, style);
    }
}

static void layer_stop(arr_80140640_t *e, s32 mode)
{
    if (mode == 2)
        pp_snd_free(e->handle);
    else
        pp_voice_release(e->handle);
    snd_layer_reset(snd_layer_wheel(e));
}

void pp_car_sound_update(Car *model)
{
    s32 original_slot = model->slot_7C6;
    s32 slot;
    arr_80140640_t *entry;
    f32 style;
    f32 level;
    f32 weighted;
    f32 value;
    s32 i;
    if (!sfx_enable.unk_0)
        return;
    if (NAT_AT(arr_8010FFCC, original_slot)) {
        NAT_AT(arr_8010FFCC, original_slot) = 0;
        return;
    }
    NAT_AT(arr_8010FFCC, original_slot) = 1;
    if (!NAT_AT(sfx_ready, original_slot))
        return;
    pp_car_engine_sound_update(model);
    slot = model->slot_7C6;
    if (model->kind == 2) {
        style = 0.5f;
        level = value = 0.0f;
        for (i = 0; i < 4; i++) {
            if (contact_of(model, i) == 0) {
                weighted = power_of(model, i) * NAT_AT(arr_8011F060, i);
                value = (weighted - NAT_AT(arr_8011F060, i) / 2.0f) + (f32)1;
                style = style < value ? value : style;
                value = weighted * 0.6f;
                level = level < value ? value : level;
            }
        }
        entry = &NAT_AT(arr_80140640, slot);
        if (entry->handle == -1 && level > 0.0f) {
            if (model->kind == 2)
                entry->handle = (s32)pp_snd_play(36, (s32)model->slot_7C6, 2, 2);
            else
                entry->handle = (s32)pp_voice_play_3d(model->RWR, 0, 4.0e2f, 0.0f, 1.0f, 0.0f, 36, slot, 0, 130);
        }
        if (entry->handle != -1) {
            if (level <= 0.0f) {
                layer_stop(entry, model->kind);
            } else if (model->kind == 2) {
                layer_set(entry, level, style);
            } else {
                if (style != entry->style)
                    entry->style = style;
                else
                    style = -2.0f;
                pp_voice_position_set(entry->handle, model->RWR, 0, level, style);
            }
        }
    }
    if (model->kind != 2)
        return;
    rf_car_surface_layers(model);
    car_impact_feedback(model);
    if (timer_sec < NAT_AT(arr_80110020, original_slot))
        NAT_AT(arr_80110020, original_slot) = 0.0f;
    if (!(model->flags & 16) && (NAT_AT(players, original_slot).edge & (u32)NAT_AT(players, original_slot).unk_38) &&
        timer_sec - NAT_AT(arr_80110020, original_slot) > 0.1f) {
        NAT_AT(arr_80110020, original_slot) = timer_sec;
        NAT_AT(arr_801407E0, original_slot) =
            (s32)pp_snd_play(NAT_AT(car_tex_index, 81 + original_slot * 13 + model->car_type) + 26, original_slot, 1, 4);
    }
    if (model->bog_state == 1) {
        NAT_AT(arr_801407C0, original_slot) = (s32)pp_snd_play(25, original_slot, 2, 1);
        model->bog_state = 2;
    } else if (model->bog_state == 3) {
        pp_snd_free(NAT_AT(arr_801407C0, original_slot));
        NAT_AT(arr_801407C0, original_slot) = -1;
        model->bog_state = 0;
    }
}

PPRet pp_thunk_car_sound_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sound_update((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_sound_update = { "car_sound_update", 0x800E05F0u, "i", 'v', 32, pp_thunk_car_sound_update, 'g' };
