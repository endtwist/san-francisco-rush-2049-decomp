/*
 * voices_update — per-frame update of the sound voices.
 *
 * Moves voice entries between the lists at 0x80146138 and 0x80146160 and the
 * activity lists (list_remove, list_insert_before), starts voices
 * (snd_voice_start), checks and releases them (sndFXCheck, sndFXKeyOff) and
 * pushes volume, panning, surround panning and doppler to the sound driver
 * (snd_fx_volume, snd_fx_panning, snd_fx_surround_pan, snd_fx_doppler), after
 * voice_request_stop.
 *
 * ROM: 0x80097CA0 (2228 bytes)
 *
 * Native: the voice slots are heap_800A4CB8_384 records and the requests heap_800A4CB8_1536 nodes (nat_voice.h); the counts of released voices are
 * voice_release_history[5], the running total snd_voices_total. The original walks the requests newest first through their back links and reads the link
 * before it may move the node, as the loops here do. The synth calls (sndFXKeyOff, snd_fx_volume, sndFXCheck, snd_fx_panning, snd_fx_surround_pan,
 * snd_fx_doppler) and voice_request_stop are called directly (the key-off and volume calls repeat the handle in an extra register argument of the original,
 * which the converted functions do not take). The list calls and snd_voice_start stay registry calls with the addresses the address map gives the
 * records: the list routines take link-word shadows and snd_voice_start a differently typed view of the voice slot. The voice count (16 in every
 * session) is a boundary of the slot table: a perturbed count past the table would read the neighbouring block.
 *
 * dc-keep: 801460F4-801460F7   (the voice count)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"
#include "rom_calls.h"
void pp_snd_set_mono(u8 value);
s32 pp_snd_voice_start(rec57_t *voice, f32 volume, f32 pan);
#undef sndFXCheck                /* the converted synth and voice calls, called directly */
#undef snd_fx_panning
#undef snd_fx_surround_pan
#undef snd_fx_doppler
#undef voice_request_stop

void pp_voices_update(void);
s32 pp_sndFXKeyOff(u32 identifier);
s32 pp_snd_fx_volume(u32 identifier, u8 value);
u32 pp_sndFXCheck(u32 value);
s32 pp_snd_fx_panning(u32 identifier, u8 value);
s32 pp_snd_fx_surround_pan(u32 identifier, u8 value);
s32 pp_snd_fx_doppler(u32 identifier, u16 value);
void pp_voice_request_stop(s32 handle);

/* the list headers, as the list routines (registry calls) take them: the request queue and the request pool */
#define VOICE_REQ_ACTIVE nat_map_n64(&voice_req_active_list)
#define VOICE_REQ_FREE nat_map_n64(&voice_req_free_list)

/* The kinds of request: start the voice, stop it, set its parameters, set the mono flag. */
enum { REQ_START = 0, REQ_STOP = 2, REQ_PARAMS = 3, REQ_MONO = 4 };

/* A request that is done goes back to the pool. */
static void request_release(heap_800A4CB8_1536 *req)
{
    list_remove(VOICE_REQ_ACTIVE, nat_map_n64(req));
    list_insert_before(VOICE_REQ_FREE, nat_map_n64(req), voice_req_free_list.head);
}

/* The request could not be carried out now: count the attempt, hold back the other requests for the voice for this call, and give up on it after ten
 * attempts unless it is a start request. */
static void request_defer(heap_800A4CB8_1536 *req)
{
    req->busy = (u8)(req->busy + 1);
    if (req->key_s32 != NULL)
        req->key_s32->deferred = 1;
    if (req->busy >= 10 && req->kind != REQ_START)
        request_release(req);
}

/* A stop request: key the synth voice off (once) and free the slot when the synth no longer holds the voice. Returns 1 when the request is done, 0 when
 * it has to be tried again. */
static s32 voice_stop_run(heap_800A4CB8_384 *voice)
{
    s32 done = 1;

    if (voice->fx_handle == (u32)-1) {
        voice->in_use = 0;
        voice->handle = 0;
    } else if (voice->key_off_sent == 0 && pp_sndFXKeyOff(voice->fx_handle) != 0) {
        done = 0;
    } else {
        voice->key_off_sent = 1;
        if (pp_sndFXCheck(voice->fx_handle) != -1) {
            done = 0;
        } else {
            voice->in_use = 0;
            voice->handle = 0;
        }
    }
    if (done)
        voice_release_history[0] = voice_release_history[0] + 1;
    return done;
}

/* A parameter request: the volume, the pan, the surround pan and the doppler ratio of the synth voice, each set only when the request carries a value
 * (-2 means none). Returns 0 when the synth refused one of them (the request is tried again), else 1. */
static s32 voice_params_run(heap_800A4CB8_1536 *req, heap_800A4CB8_384 *voice)
{
    f32 f;

    f = req->value;
    if (f != -2.0f && voice->fx_handle != (u32)-1) {
        if (pp_snd_fx_volume(voice->fx_handle, pp_f2i_u8(f * 127.0f)) != 0)
            return 0;
    }
    f = req->stream;
    if (f != -2.0f && voice->fx_handle != (u32)-1) {
        if (pp_snd_fx_panning(voice->fx_handle, pp_f2i_u8(((f + 1.0f) * 0.5f) * 127.0f)) != 0)
            return 0;
    }
    f = req->priority;
    if (f != -2.0f && voice->fx_handle != (u32)-1) {
        if (pp_snd_fx_surround_pan(voice->fx_handle, pp_f2i_u8(((f + 1.0f) * 0.5f) * 127.0f)) != 0)
            return 0;
    }
    f = req->route;
    if (f != -2.0f && voice->fx_handle != (u32)-1) {
        f32 ratio = f * 8192.0f - 1.0f;

        if (pp_snd_fx_doppler(voice->fx_handle, pp_f2i_u16(ratio < 0.0f ? 0.0f : ratio)) != 0)
            return 0;
    }
    return 1;
}

/* One request of the queue (the node `req`): run it, then release it or defer it. */
static void request_run(heap_800A4CB8_1536 *req)
{
    heap_800A4CB8_384 *voice = req->key_s32;

    if (voice != NULL && voice->stopping != 0 && req->kind != REQ_STOP) {
        request_release(req);
        return;
    }
    if (voice != NULL && voice->deferred != 0)
        return;
    switch (req->kind) {
    case REQ_START:
        if (snd_voices_total > 0 && pp_snd_voice_start(voice, req->value, req->stream) != 0) {
            snd_voices_total = snd_voices_total - 1;
            request_release(req);
        } else {
            request_defer(req);
        }
        break;
    case REQ_STOP:
        if (voice_stop_run(voice))
            request_release(req);
        else
            request_defer(req);
        break;
    case REQ_PARAMS:
        if (voice_params_run(req, voice))
            request_release(req);
        else
            request_defer(req);
        break;
    case REQ_MONO:
        pp_snd_set_mono(pp_f2i_s32(req->value) & 255);
        request_release(req);
        break;
    default:
        request_release(req);
        break;
    }
}

/* voices_update @ 0x80097CA0 */
void pp_voices_update(void)
{
    heap_800A4CB8_1536 *req;
    heap_800A4CB8_1536 *previous;
    heap_800A4CB8_384 *voice;
    s32 count;
    s32 i;
    s32 marked;

    if (snd_manager.voices_running == 0)
        return;
    snd_voices_total = snd_voices_total + voice_release_history[4];
    voice_release_history[4] = voice_release_history[3];
    voice_release_history[3] = voice_release_history[2];
    voice_release_history[2] = voice_release_history[1];
    voice_release_history[1] = voice_release_history[0];
    voice_release_history[0] = 0;

    /* a staged stop is pending: stop the marked voices that are still running, up to a quarter of the voices */
    if (snd_voices_80110288.stop_pending != 0) {
        count = snd_voices_801460F4.count;
        marked = 0;
        for (i = 0; i < count; i++) {
            voice = voice_slot((u32)i);
            if (voice->in_use != 0 && voice->stop_marked != 0 && voice->stopping == 0) {
                marked++;
                if (marked == count / 4)
                    break;
                pp_voice_request_stop(voice->handle);
            }
        }
        if (i == count)
            snd_voices_80110288.stop_pending = 0;
    }

    /* voices the synth has finished: forget the requests that name them and free the slot */
    for (i = 0; (voice = voice_slot((u32)i)) != NULL; i++) {
        if (voice->in_use != 0 && voice->hold != 0 && pp_sndFXCheck(voice->fx_handle) == -1) {
            for (req = voice_req_active_list.tail; req != NULL; req = previous) {
                previous = req->prev_link;
                if (req->key_s32 == voice)
                    request_release(req);
            }
            voice_release_history[0] = voice_release_history[0] + 1;
            voice->handle = 0;
            voice->in_use = 0;
        }
    }

    /* the queue, newest request first */
    for (req = voice_req_active_list.tail; req != NULL; req = previous) {
        previous = req->prev_link;
        request_run(req);
    }
    for (req = voice_req_active_list.tail; req != NULL; req = req->prev_link) {
        if (req->key_s32 != NULL)
            req->key_s32->deferred = 0;
    }
}

PPRet pp_thunk_voices_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    voice_req_active_prepare();
    pp_voices_update();
    return r;
}
const PPPortInfo pp_info_voices_update = { "voices_update", 0x80097CA0u, "", 'v', 32, pp_thunk_voices_update, 'g' };
