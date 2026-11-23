/*
 * boot_gfx — start-up of the display-list machinery and audio command list.
 *
 * bg_gfx_init (ROM 0x800C8B8C; called voice_manager_start in the registry) sets up the
 * sound command lock (nat_snd_lock_create), the audio start-up (audio_init), the sound command thread (id 10,
 * entry sound_cmd_thread, priority 10) and the task and command pools. Its arguments are as every
 * caller passes them (game_late_init and the state change code): (32, 16, 16, 5, 64, 1.0, 200.0, 0)
 * or (8, 8, 0, 0, 0, 1.0, 200.0, 0); the first three are used as u8 and the last four go
 * on to snd_listener_voice_pools_init unchanged.
 *
 * Native: the voice limits, the command pool, the lock flag, the list headers and the counters are the model's members; the
 * pools are heap blocks made with the game's allocator and addressed as the model's records (SndNode for a source slot,
 * heap_800992AC_384 for an event slot: nat_obj_at); the thread is a platform handle started from its entry function (nat_queues.h).
 *
 * ROM: 0x800C8B8C  bg_gfx_init
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"
#include "native/nat_sndnode.h"
#include "boot.h"
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);
u32 pp_heap_alloc(Heap *heap, u32 size);
void pp_audio_init(u32 a0, u32 a1, u32 a2);
void pp_snd_listener_voice_pools_init(s32 numA, s32 numB, f32 arg2, f32 arg3, s32 arg4);
s32 pp_highest_set_bit(s32 arg0);
void voice_manager_shutdown(void);
void pp_sound_cmd_thread(void *arg);       /* audio/sound_cmd_thread.c */
void nat_snd_lock_create(void);   /* game/native/nat_host.c: the sound command lock (one token) */

#define SOURCE_SIZE 0x44u          /* a sound source slot (SndNode) */
#define EVENT_SIZE 0x3Cu           /* a sound event slot (heap_800992AC_384) */
#define EVENT_COUNT 6
#define SOURCE_PRIORITY_COMPARE 0x8009539Cu   /* the code address of the priority tree's comparison, stored as a callback id */

typedef SndNode SndSource;
typedef heap_800992AC_384 SndEventSlot;

/* the free list of event slots (header: indirect byte, doubly byte, count, head, tail words; the slots link through link_next / link_prev) is
 * direct and doubly linked (event_free_list_init): the slot goes in front of `before`, or at the tail when `before` is NULL */
static SndEventSlot *event_slot_at(u32 address)
{
    return address != 0 ? (SndEventSlot *)nat_obj_at(NAT_SID_heap_800992AC_384, address) : NULL;
}

static void event_free_insert_before(SndEventSlot *slot, SndEventSlot *before)
{
    if (before != NULL) {
        SndEventSlot *prev = event_slot_at(before->link_prev);
        if (prev != NULL)
            prev->link_next = slot;
        else
            event_free_list.head = nat_map_n64(slot);
        slot->link_prev = before->link_prev;
        before->link_prev = nat_map_n64(slot);
    } else {
        SndEventSlot *tail = event_slot_at(unk_80149814);
        slot->link_prev = unk_80149814;
        if (tail != NULL)
            tail->link_next = slot;
        else
            event_free_list.head = nat_map_n64(slot);
        unk_80149814 = nat_map_n64(slot);
    }
    slot->link_next = before;
    unk_8014980C = unk_8014980C + 1;
}

static SndSource *source_slot(u32 table, s32 index)
{
    return (SndSource *)nat_obj_at(NAT_SID_heap_800992AC_5440, table + (u32)index * SOURCE_SIZE);
}

static SndEventSlot *event_slot(u32 pool, s32 index)
{
    return (SndEventSlot *)nat_obj_at(NAT_SID_heap_800992AC_384, pool + (u32)index * EVENT_SIZE);
}

/* the four list headers the sound system starts empty (a header is the game's list record: indirect, doubly linked, count, head, tail);
 * the model holds each header as the pieces its accessors reached */
static void free_list_init(void)
{
    snd_free_list.doubly = 1;
    snd_free_list.indirect = 0;
    snd_free_list.head = 0;
    snd_free_list.tail = 0;
    snd_free_list.count = 0;
}

static void playing_list_init(void)
{
    snd_playing_list.doubly = 1;
    listblk = 0;
    snd_playing_list.head = 0;
    snd_playing_list.tail = 0;
    snd_playing_list.count = 0;
}

static void wait_list_init(void)
{
    snd_wait_list.doubly = 1;
    snd_wait_list.indirect = 0;
    list2 = 0;
    snd_wait_list.tail = 0;
    snd_wait_list.count = 0;
}

static void event_free_list_init(void)
{
    unk_80149809 = 1;
    unk_80149808 = 0;
    event_free_list.head = 0;
    unk_80149814 = 0;
    unk_8014980C = 0;
}

static void event_list_init(void)
{
    unk_80149861 = 1;
    unk_80149860 = 0;
    event_list.head = 0;
    unk_8014986C = 0;
    unk_80149864 = 0;
}

void bg_gfx_init(u32 a0, u32 a1, u32 a2, u32 a3, u32 s4, f32 f5, f32 f6, u32 s7)
{
    u32 n1 = a1 & 0xFF, n2 = a2 & 0xFF;
    s32 was_running = 0;
    if (snd_manager.running != 0) {
        was_running = 1;
        if ((u32)snd_manager_80146200.voice_limit == n1 && unk_80149410 == n2) return;
        voice_manager_shutdown();
    }
    snd_manager_80146200.voice_limit = (s32)n1;
    unk_80149410 = n2;
    for (s32 c = 0; c < 128; c++)
        arr_80142DD8[c].used = 0;
    if (unk_80110274 == 0) {
        unk_80110274 = 1;
        nat_snd_lock_create();
    }
    pp_audio_init(a0 & 0xFF, n1, n2);
    if (!was_running) {
        osCreateThread(nat_thread(NAT_T_SND_CMD), 10, pp_sound_cmd_thread, NULL, NULL, 10);
        osStartThread(nat_thread(NAT_T_SND_CMD));
    }
    s32 v1 = snd_manager_80146200.voice_limit;
    s32 v0 = v1 << 1;
    snd_sources.capacity = v0 < 0x40 ? v0 : 0x40;
    {
        s32 c = snd_sources.capacity, s = v1 + (s32)s4;
        snd_sources.capacity = s < c ? c : s;
    }
    u32 pool = pp_heap_alloc(NULL, (u32)snd_sources.capacity * SOURCE_SIZE);
    snd_sources.table = pool;
    pp_heap_block_use_count_adjust(nat_map_host(pool), 0);
    s32 n = snd_sources.capacity;
    free_list_init();
    playing_list_init();
    wait_list_init();
    u32 pool2 = pp_heap_alloc(NULL, (u32)n * 3 * 4);
    snd_priority_tree.nodes = pool2;
    pp_heap_block_use_count_adjust(nat_map_host(pool2), 0);
    unk_80143F58.cmp = SOURCE_PRIORITY_COMPARE;
    snd_priority_tree_80143F60.root = 0;
    unk_80143F58.count = 0;
    snd_cmds.stop_count = 0;
    snd_cmds.start_count = 0;
    s32 i = 0;
    s32 vcount = snd_sources.capacity;
    if (vcount > 0) {
        do {
            SndSource *source = source_slot(snd_sources.table, i);
            source->tag = (u32)i;
            snd_list_insert_before(snd_free_list.indirect, snd_free_list.doubly, &snd_free_list.count, &snd_free_list.head, &snd_free_list.tail,
                                   source, snd_node_at(snd_free_list.head));
            i++;
            source->owner_list = nat_map_n64(&snd_free_list);
            vcount = snd_sources.capacity;
        } while (i < vcount);
        i = 0;
    }
    s32 sh = pp_highest_set_bit(vcount);
    s32 lim = 1 << sh;
    snd_handle.serial_shift = sh;
    if (lim < snd_sources.capacity) {
        sh = sh + 1;
        lim = 1 << sh;
        snd_handle.serial_shift = sh;
    }
    snd_handle.index_mask = lim - 1;
    u32 pool3 = pp_heap_alloc(NULL, EVENT_COUNT * EVENT_SIZE);
    events.pool = pool3;
    pp_heap_block_use_count_adjust(nat_map_host(pool3), 0);
    event_free_list_init();
    event_list_init();
    for (; i != EVENT_COUNT; i++) {
        SndEventSlot *slot = event_slot(events.pool, i);
        slot->handle = (u32)i;
        slot->busy = 1;
        slot->active = 0;
        event_free_insert_before(slot, event_slot_at(event_free_list.head));
    }
    pp_snd_listener_voice_pools_init(a3, s4, f5, f6, s7);
    snd_manager.running = 1;
}
