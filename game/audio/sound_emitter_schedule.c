/*
 * sound_emitter_schedule — steps every sound emitter (a short chain of sounds).
 *
 * Walks the emitter list whose head is at 0x80149868 (next pointer at +0).
 * An emitter holds up to four sound ids (words at +28, -1 = unused), played one
 * after the other; the byte at +24 is the index of the next one, the handle of
 * the current sound is at +56, and +44, +48 and +52 are passed to snd_play as
 * other, value and mode.
 *
 * An emitter is released (its sound freed with snd_free, then event_free
 * called on the emitter) when its stop byte (+14) is set or, before its first
 * sound has started, when its time window (start +16, length +20, on the
 * 14400.0 sound clock 0x80152748) has passed. Otherwise, when its current sound
 * is gone or has ended (state 2, no pending commands, voice no longer active, in
 * which case snd_node_free frees the sound node), the next id that is not
 * -1 is started with snd_play and the emitter is stored in the new node's +64.
 * If no ids are left the emitter is released through event_free.
 *
 * ROM: 0x800988D8 (380 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef snd_free
#undef snd_node_free
#undef event_free
#undef snd_handle_lookup
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
s32 pp_voice_is_active(s32 id);
void pp_snd_free(s32 h);
void pp_snd_node_free(heap_800992AC_5440 *effect);
void pp_event_free(heap_800992AC_384 *ev);
heap_800992AC_5440 *pp_snd_handle_lookup(s32 h);

void pp_sound_emitter_schedule(void);

/* the record at an N64 address word (the list head and the sound node address the registry hands back are words, not pointers, until the
 * switch) */
static heap_800992AC_384 *event_obj(u32 n64)
{
    return n64 ? (heap_800992AC_384 *)nat_obj_at(NAT_SID_heap_800992AC_384, n64) : NULL;
}

/* the sound id word `k` of an emitter: the four ids at +28, and the words behind them (data at +44, func at +48) that the original read for an
 * index of 4 or 5 */
static s32 emitter_id(const heap_800992AC_384 *ev, u32 k)
{
    switch (k) {
    case 0: return ev->arg0;
    case 1: return ev->arg1;
    case 2: return ev->arg2;
    case 3: return ev->arg3;
    case 4: return ev->data;
    case 5: return ev->func;
    }
    pp_fault("sound_emitter_schedule: emitter id index out of range", k);
    return 0;
}

/* sound_emitter_schedule @ 0x800988D8 (the window of an emitter is on the 14400.0 clock, which wraps) */
void pp_sound_emitter_schedule(void)
{
    heap_800992AC_384 *ev;
    heap_800992AC_384 *next;
    heap_800992AC_5440 *node;
    f32 f0;
    f32 f14;
    f32 f12;
    s32 handle;
    s32 played;
    u8 index;
    int release;
    int advance;
    ev = event_obj(event_list.head);
    if (ev == NULL)
        return;
    do {
        next = ev->link_next;
        release = 0;
        if (ev->flag14 == 0) {
            handle = ev->link;
            if (handle == -1) {
                f0 = ev->start;
                f14 = f0 + ev->delay;
                f12 = f14;
                if (clock < f0)
                    f12 = f14 - 1.44e4f;
                if (f12 < clock)
                    release = 1;
            }
        } else {
            release = 1;
        }
        if (release) {
            pp_snd_free(ev->link);
            pp_event_free(ev);
        } else {
            node = pp_snd_handle_lookup(handle);
            advance = 1;
            if (node != NULL) {
                advance = node->state_s32 == 2 && node->msg_count == 0 && pp_voice_is_active(node->voice_link) == 0;
                if (advance)
                    pp_snd_node_free(node);
            }
            if (advance) {
                index = ev->flag24;
                if (emitter_id(ev, index) == -1) {
                    do {
                        index = (u8)(index + 1);
                        ev->flag24 = index;
                    } while (index < 4 && emitter_id(ev, index) == -1);
                }
                if (index >= 4) {
                    pp_event_free(ev);
                } else {
                    ev->flag24 = (u8)(index + 1);
                    played = pp_snd_play(emitter_id(ev, index), ev->data, ev->func, ev->type);
                    ev->link = played;
                    node = pp_snd_handle_lookup(played);
                    node->camera = (heap_800C84FC_2816 *)ev;     /* the owner word of the node: here the emitter record */
                }
            }
        }
        ev = next;
    } while (next != NULL);
}

PPRet pp_thunk_sound_emitter_schedule(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_emitter_schedule();
    return r;
}
const PPPortInfo pp_info_sound_emitter_schedule = { "sound_emitter_schedule", 0x800988D8u, "", 'v', 32, pp_thunk_sound_emitter_schedule, 'g' };
