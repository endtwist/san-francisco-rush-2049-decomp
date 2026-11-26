/*
 * sound_emitter_schedule — steps every sound emitter (a short chain of sounds).
 *
 * Walks the emitter list starting at event_list.head. An emitter holds up to four sound ids (arg0..arg3, -1 = unused), played one after the
 * other; next_index is the index of the next one, link is the handle of the current sound, and data, func and type are passed to snd_play as
 * owner, value and mode.
 *
 * An emitter is released (its sound freed with snd_free, then event_free called on the emitter) when its stop flag (stop) is set or, before its
 * first sound has started, when its time window (start, delay, on the 14400.0 sound clock `clock`) has passed. Otherwise, when its current
 * sound is gone or has ended (state 2, no pending commands, voice no longer active, in which case snd_node_free frees the sound node), the next
 * id that is not -1 is started with snd_play and the emitter is stored as the owner of the new node. If no ids are left the emitter is released
 * through event_free.
 *
 * ROM: 0x800988D8 (380 bytes)
 */
#include "native/types.h"
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
s32 pp_voice_is_active(s32 id);
void pp_snd_free(s32 h);
void pp_snd_node_free(SndNode *effect);
void pp_event_free(EventNode *ev);
SndNode *pp_snd_handle_lookup(s32 h);

/* the sound id `k` of an emitter: the four ids, and the words behind them (data, func) that the original read for an index of 4 or 5 */
static s32 emitter_id(const EventNode *ev, u32 k)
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

/* True when the emitter is to be released: its stop flag is set or, before its first sound has started, its time window (on the 14400.0 clock,
 * which wraps) has passed. */
static int emitter_expired(const EventNode *ev)
{
    f32 deadline;

    if (ev->stop != 0)
        return 1;
    if (ev->link != -1)
        return 0;
    deadline = ev->start + ev->delay;
    if (clock < ev->start)
        deadline = deadline - 1.44e4f;
    return deadline < clock;
}

void pp_sound_emitter_schedule(void)
{
    EventNode *ev;
    EventNode *next;

    for (ev = event_list.head; ev != NULL; ev = next) {
        SndNode *node;
        s32 played;
        u8 index;

        next = ev->link_next;
        if (emitter_expired(ev)) {
            pp_snd_free(ev->link);
            pp_event_free(ev);
            continue;
        }
        node = pp_snd_handle_lookup(ev->link);
        if (node != NULL) {
            if (!(node->state_s32 == 2 && node->msg_count == 0 && pp_voice_is_active(node->voice_link) == 0))
                continue;
            pp_snd_node_free(node);
        }
        index = ev->next_index;
        if (emitter_id(ev, index) == -1) {
            do {
                index = (u8)(index + 1);
                ev->next_index = index;
            } while (index < 4 && emitter_id(ev, index) == -1);
        }
        if (index >= 4) {
            pp_event_free(ev);
        } else {
            ev->next_index = (u8)(index + 1);
            played = pp_snd_play(emitter_id(ev, index), ev->data, ev->func, ev->type);
            ev->link = played;
            node = pp_snd_handle_lookup(played);
            node->camera = (VoiceEntity *)ev;     /* the owner word of the node: here the emitter record */
        }
    }
}
