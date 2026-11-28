/*
 * state_native.c -- the native state module of the differential harness (dc_iface.h) on the generated serializer.
 *
 * Link it with game/native/native_layout.c and game/native/native_ser.c:
 *
 *   diffcheck --state game/native/native_layout.c --state game/native/native_ser.c \
 *             --state tools/native/harness/state_native.c --tree TREE FUNCTION
 *
 * Import builds the native state (the global blocks of native/types.h) from the image of the case; export writes every mapped
 * byte back and leaves the others as they are, as the contract says. The words of the emulated stack are no state: a thunk that
 * gets a pointer into a caller's frame asks nat_ptr for a cell, and the cells go back into the scratch image on export.
 * dc_native_patch (the effect of a callee that the harness did not run) updates the native members directly.
 */
#include <stdlib.h>
#include <string.h>
#include "dc_iface.h"
#include "dc_font_block.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "native_ser_internal.h"   /* nat_ser_snap, nat_ser_import_roots, nat_ser_import_ptr_typed: the heap import */
#include "nat_thunk.h"
#include "native/nat_host.h"
#include "native/nat_heap.h"
#include "native/nat_queues.h"
#include "native/nat_res_typed.h"
#include "native/nat_bounds.h"
#include "native/nat_kernel_view.h"
#include "../../../game/audio/musyx/musyx_os.h"
#include "../../../game/boot/boot_vi.h"
#include "../../../game/boot/boot.h"
#include "../../../game/boot/boot_libultra.h"   /* OSTimer: the timer list sentinel (bl_timer_sentinel) */
#include "native/nat_gfx3d.h"         /* frame_dl, vtx_buffer: the frame outputs at their typed origins */
#include "dc_frame_words.h"
#include "native/nat_hw.h"             /* nat_hw_rsp_task: the RSP's copy of the task */
#include "native/nat_data_section.h"  /* nat_code_image_hook: the decoder's output places of a code image */
#include "runtime/pp_shadow.h"
#define DC_PI_REQUESTS_EXTRA 32u           /* PI requests past pi_request_count a call may append (dc-objects: pi_requests) */
#define DC_DEFAULT_HEAP_WORD 0x801527C8u   /* heap.default_heap: the word a case reads when it reads the default heap */
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

const int dc_native_identity = 0;

/* The effect of an answered callee (dc_native_patch) on bytes the native model holds in no member (padding the native code never reads or writes) has no
 * place in the native state: the words are kept and written over the image before the export, which then overwrites only the bytes some member holds. */
static u32 *g_pw, *g_pv; static unsigned g_np, g_cap;

/* ---- the sound command queue ------------------------------------------------------------------------------------------------------------
 * The queue the game posts its sound commands to (OSMesgQueue at 0x801427A8, 128 slots) is a host queue of the native code (NAT_Q_SND_CMD): the
 * words of the image hold what the original left in it, the host queue what the native code posted. The state module carries one into the other:
 * a call that touched the queue's words (message count 128) imports the waiting messages (valid count, index of the oldest, the slots in between,
 * each the command at its address) and exports them back over the same words. */
#define SNDQ_BASE 0x801427A8u
#define SNDQ_VALID (SNDQ_BASE + 8)
#define SNDQ_FIRST (SNDQ_BASE + 12)
#define SNDQ_COUNT (SNDQ_BASE + 16)
#define SNDQ_SLOTS (SNDQ_BASE + 20)

static u32 img_word(const u8 *rdram, u32 n64)
{
    const u8 *b = rdram + (n64 & 0x1FFFFFFFu);
    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
}

static void img_put(u8 *rdram, u32 n64, u32 v)
{
    u8 *b = rdram + (n64 & 0x1FFFFFFFu);
    b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v;
}

/* the queue's words from `rd`: the image of the case (import) or the native state (after a callee's recorded words were applied to it) */
typedef u32 (*SndqRead)(const void *ctx, u32 n64);
static u32 rd_image(const void *ctx, u32 n64) { return img_word((const u8 *)ctx, n64); }
static u32 rd_state(const void *ctx, u32 n64) { (void)ctx; return nat_peek_u32(n64); }

/* the host queue's slots as the import made them: a slot the native code posted to keeps its message after the sound thread took it (a receive moves `first`
 * on and leaves the slot as it is, in the original too), so the export writes every slot that changed, not only the waiting ones */
static OSMesg snd_slot_snap[128];

static void snd_queue_load(SndqRead rd, const void *ctx)
{
    OSMesgQueue *q = nat_queue(NAT_Q_SND_CMD);
    u32 valid = rd(ctx, SNDQ_VALID), first = rd(ctx, SNDQ_FIRST), slots = rd(ctx, SNDQ_SLOTS);

    nat_queue_create(NAT_Q_SND_CMD);
    if (rd(ctx, SNDQ_COUNT) != 128 || valid > 128 || first >= 128 || (slots & 0x1FFFFFFFu) + 128 * 4 > 0x800000u) return;
    for (u32 k = 0; k < valid; k++) {
        u32 i = (first + k) & 127;
        q->msg[i] = (OSMesg)nat_map_host(rd(ctx, slots + 4 * i));
    }
    q->validCount = (int32_t)valid;
    q->first = (int32_t)first;
}

static void snd_queue_import(const u8 *rdram)
{
    snd_queue_load(rd_image, rdram);
    memcpy(snd_slot_snap, nat_queue(NAT_Q_SND_CMD)->msg, sizeof snd_slot_snap);
}

static void snd_queue_export(u8 *rdram)
{
    OSMesgQueue *q = nat_queue(NAT_Q_SND_CMD);
    u32 slots = img_word(rdram, SNDQ_SLOTS);

    if (img_word(rdram, SNDQ_COUNT) != 128 || q->msgCount != 128 || q->validCount < 0 || q->validCount > 128 || q->first < 0 || q->first >= 128 ||
        (slots & 0x1FFFFFFFu) + 128 * 4 > 0x800000u) return;
    for (int32_t k = 0; k < q->validCount; k++) {
        u32 i = (u32)(q->first + k) & 127;
        img_put(rdram, slots + 4 * i, q->msg[i] ? nat_map_n64(q->msg[i]) : 0);
    }
    for (u32 i = 0; i < 128; i++)
        if (q->msg[i] != snd_slot_snap[i]) img_put(rdram, slots + 4 * i, q->msg[i] ? nat_map_n64(q->msg[i]) : 0);
    img_put(rdram, SNDQ_VALID, (u32)q->validCount);
    img_put(rdram, SNDQ_FIRST, (u32)q->first);
}

/* The words a callee's recorded effect was applied to (dc_native_patch). A byte of such a word that no member of the model holds lives only in the state's
 * snapshot of the image; the export lays the state's view of these words over the image, so that an answered callee's effect on an unmapped byte
 * reaches the exit image as it does in the original (where the callee stores the whole word). */
#define PATCHED_MAX 8192
static u32 patched[PATCHED_MAX];
static unsigned npatched;

/* ---- the host locks ------------------------------------------------------------------------------------------------------------------------
 * The input lock, the serial interface lock (Controller Pak, controllers, rumble), the sound command lock and the font mutex (0x801461D0, nat_text_lock) are host queues (nat_host.c), not members of the native state; the original kept
 * them as OSMesgQueue records in the image (validCount at +8, first at +0xC, msgCount at +0x10). Both sides must start from and end in the same lock state, so the
 * queue words of a case are mirrored: dc_native_prepare sets the host queue to the entry words the recorded call touched, and dc_native_export writes validCount and
 * first back to the image when the function changed them. A lock whose slot buffer is named (buf) mirrors its message slots the same way: the font mutex
 * (the text display lock, nat_text_lock) is the original's queue 0x801461D0 with its one slot at 0x801461FC (game_late_init: osCreateMesgQueue(0x801461D0,
 * 0x801461FC, 1)); a give writes the slot (message 0). The other locks' slot buffers are the original's as tools/playable/kernel_image.c places them. */
typedef struct { u32 n64; OSMesgQueue *(*get)(void); u32 buf; s32 valid, first; OSMesg slot[8]; int snap; struct OSThread *mt, *full; u32 at;
                 OSMesg *own_msg; s32 own_count; int shaped; OSMesg case_slots[8]; } DcLock;   /* at: the case's slot buffer; shaped: the case's capacity (own_*: the queue's) */
/* the audio task reply queue, which the menu code takes as a lock (sync_acquire_menu): a host queue that the game creates at start-up */
static OSMesgQueue *dc_audio_reply_queue(void)
{
    OSMesgQueue *q = nat_queue(NAT_Q_AUDIO_REPLY);

    if (q->msgCount == 0)
        nat_queue_create(NAT_Q_AUDIO_REPLY);
    return q;
}
/* the RCP scheduler's two message queues (the original's are embedded in its record sched at 0x8002E8E8: the interrupt queue at +0x40 with its
 * 8 slots at +0x58, the command queue at +0x78 with its slots at +0x90): platform objects natively, which the record points at
 * (bs_sched_objects); made here for a case, as osCreateScheduler made them at boot */
void bs_sched_objects(OSSched *sc);     /* boot/boot_sched.c */
static void dc_sched_made(void) { if (sched.interrupt_queue == NULL) bs_sched_objects(&sched); }
static OSMesgQueue *dc_sched_interrupt_queue(void) { dc_sched_made(); return sched.interrupt_queue; }
static OSMesgQueue *dc_sched_command_queue(void) { dc_sched_made(); return sched.command_queue; }
OSMesgQueue *boot_sim_queue(void);                                         /* boot_spine.c */
static OSMesgQueue *dc_si_access_queue(void) { return pfs_rom_queue_object(0); }
static void dc_locks_unshape(void);
/* the heap lock too: made at its first take natively (nat_host.c), at boot in the original; made here, its creation is no switch point of the call */
static DcLock dc_locks[] = { { 0x801497D0u, nat_si_queue, 0x801527E4u }, { 0x801497A8u, nat_input_lock, 0x80152730u }, { 0x80152750u, dc_audio_reply_queue, 0x8015276Cu },
                             { 0x80142728u, nat_snd_lock, 0x80142768u }, { 0x80152770u, nat_heap_lock, 0x801527A0u }, { 0x801461D0u, nat_text_lock, 0x801461FCu },
                             { 0x8002E928u, dc_sched_interrupt_queue, 0x8002E940u }, { 0x8002E960u, dc_sched_command_queue, 0x8002E978u },
                             { 0x8017A498u, boot_sim_queue, 0x8017A4B8u },     /* the simulation thread's client queue (boot_spine.c) */
                             { 0x80037C98u, dc_si_access_queue, 0x80037C90u } };   /* the SI access queue (boot_pfs_rom.c, __osSiAccessQueue) */
#define DC_NLOCKS (sizeof dc_locks / sizeof dc_locks[0])
static void dc_img_wr32(u8 *rdram, u32 n64, u32 v)
{
    u8 *p = rdram + (n64 & 0x1FFFFFFFu);
    p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}
/* ---- kernel objects of the original that are host objects natively ---------------------------------------------------------------------------
 * The resource loader's lock and request queues (nat_queues.c), the loader thread and the decompressor lock (boot_spine.c) are platform objects of the native
 * game; the original keeps them as OSMesgQueue / OSThread records in the image (tools/playable/kernel_image.c has the layouts). When a recorded call touches
 * the words of one, dc_native_prepare sets the host object to the entry words (a thread waiting in the image waits on its queue: a record in records-only mode,
 * which a message wakes without running it), and dc_native_export writes back what the native code changed: a queue's validCount, first and slots, a thread's
 * state, the lock's flag. */
#define DC_KQ_SLOTS 64
typedef struct { u32 n64, buf; int id; s32 valid, first; OSMesg slot[DC_KQ_SLOTS]; int snap; u32 at; OSMesg case_slots[DC_KQ_SLOTS]; } DcKQueue;   /* at: the case's slot buffer */
static DcKQueue dc_kq[] = { { 0x80035440u, 0x8002F180u, NAT_Q_LOADER_LOCK }, { 0x80156BB0u, 0x80156BD4u, NAT_Q_LOADER_REQUEST },
                           { 0x80035458u, 0x80150F18u, NAT_Q_SI_EVENT },       /* the SI event queue: bsp_pad_read waits on it for the controller read */
                           { 0x8002ECF8u, 0x8002ED10u, NAT_Q_FRAME_REQUEST },  /* the display thread's queue (60 slots): frame_submit_and_poll_inputs posts the display request */
                           { 0x8002ECC0u, 0x8002ECD8u, NAT_Q_FRAME_REPLY },    /* its replies (8): frame_submit_and_poll_inputs waits for the frame */
                           { 0x80153E68u, 0x80153EF0u, NAT_Q_DMA } };          /* the DMA list thread's completion queue: dma_list_next posts the request record */
#define DC_NKQ (sizeof dc_kq / sizeof dc_kq[0])
#define DC_LOADER_THREAD 0x80034690u           /* the loader thread (id 8): waits on the loader request queue */
#define DC_DECOMP_FLAG 0x8002B030u              /* bsp_lock_init's flag (u8) */
#define DC_DECOMP_QUEUE 0x8002F190u             /* the decompressor lock, its one slot at 0x8002F1A8 */
#define DC_DECOMP_SLOT 0x8002F1A8u
static int dc_kthread_snap, dc_decomp_snap, dc_decomp_made;
static uint16_t dc_kthread_state;
static s32 dc_decomp_valid;

static int entry_word(const u32 *w, u32 n, u32 n64, u32 *v)
{
    for (u32 k = 0; k < n; k++)
        if ((w[3 * k] & 0x1FFFFFFCu) == (n64 & 0x1FFFFFFCu)) { *v = w[3 * k + 1]; return 1; }
    return 0;
}
/* the message objects of the kernel's events: the s16 the SI event's message points at (pad_init.c si_message; the original's 0x80150F58, kernel_image.c) */
#define DC_SI_MESSAGE 0x80150F58u
/* the video manager's two event messages (nat_hw.c s_vi_event_message / s_counter_event_message: u16 records the manager's queue gets, the VI and COUNTER
 * events' messages) are the original's 0x800366D0 / 0x800366E8 (tools/playable/kernel_image.c K_VI_RETRACE_MSG / K_VI_COUNTER_MSG) */
#define DC_VI_RETRACE_MSG 0x800366D0u
#define DC_VI_COUNTER_MSG 0x800366E8u
static OSMesg vi_message_of_word(u32 v)
{
    NatViView vv;

    nat_hw_vi_view(&vv);
    if (v == DC_VI_RETRACE_MSG) return (OSMesg)(uintptr_t)vv.retrace_message;
    if (v == DC_VI_COUNTER_MSG) return (OSMesg)(uintptr_t)vv.counter_message;
    return NULL;
}
static u32 vi_word_of_message(OSMesg m)
{
    NatViView vv;

    nat_hw_vi_view(&vv);
    if (m != NULL && (const void *)m == vv.retrace_message) return DC_VI_RETRACE_MSG;
    if (m != NULL && (const void *)m == vv.counter_message) return DC_VI_COUNTER_MSG;
    return 0;
}
static OSMesg msg_of_word(u32 v)
{
    OSMesg vm;

    if (v == DC_SI_MESSAGE) return (OSMesg)pad_si_event_message();
    if ((vm = vi_message_of_word(v)) != NULL) return vm;
    return v >= 0x80000000u && v < 0x80800000u ? (OSMesg)nat_map_host(v) : (OSMesg)(uintptr_t)v;
}
/* a slot word of kernel queue q: the frame request queue holds the display requests of frame_submit_and_poll_inputs, the record in its stack frame
 * (a shadow stack address), which natively is the one record nat_frame_request */
static u32 dc_frame_request_word;   /* the stack address a slot of the frame request queue named at the call's entry: the word of nat_frame_request() */
/* a message of the frame request queue that names a record in RDRAM (a designed case's scheduler message, 0x807F2000): a NatFrameMsg of this pool with the
 * record's type (its first s16), whose word is the record's address both ways */
#define DC_FRAME_MSGS 16
static NatFrameMsg dc_frame_msg[DC_FRAME_MSGS]; static u32 dc_frame_msg_word[DC_FRAME_MSGS]; static int dc_nframe_msg;
static OSMesg kmsg_of_word(const OSMesgQueue *q, u32 v)
{
    if (q == nat_queue(NAT_Q_FRAME_REQUEST) && v >= 0x80000000u && v < 0x80800000u && !(v & 1u) && dc_nframe_msg < DC_FRAME_MSGS
        && !((const u8 *)nat_map_host(v) >= (const u8 *)&sched && (const u8 *)nat_map_host(v) < (const u8 *)(&sched + 1))) {   /* not the scheduler's messages (its record) */
        for (int i = 0; i < dc_nframe_msg; i++) if (dc_frame_msg_word[i] == v) return (OSMesg)&dc_frame_msg[i];
        dc_frame_msg[dc_nframe_msg].type = (s16)(nat_peek_u32(v & ~3u) >> ((v & 2u) ? 0 : 16));
        dc_frame_msg_word[dc_nframe_msg] = v;
        return (OSMesg)&dc_frame_msg[dc_nframe_msg++];
    }
    if (q == nat_queue(NAT_Q_FRAME_REQUEST) && v >= 0x80800000u && v < 0x80840000u) {
        NatFrameMsg *m = nat_frame_request();

        dc_frame_request_word = v;
        m->type = (s16)(*nat_cell(v & ~3u) >> 16);   /* the record's type as the case holds it (the s16 at the stack address: 2750 for a display request) */
        return (OSMesg)m;
    }
    return msg_of_word(v);
}
static u32 word_of_msg(OSMesg m)
{
    u32 vw;

    if (m == (OSMesg)pad_si_event_message()) return DC_SI_MESSAGE;
    if ((vw = vi_word_of_message(m)) != 0) return vw;
    if ((const NatFrameMsg *)m >= dc_frame_msg && (const NatFrameMsg *)m < dc_frame_msg + dc_nframe_msg) return dc_frame_msg_word[(const NatFrameMsg *)m - dc_frame_msg];
    if (m == (OSMesg)nat_frame_request() && dc_frame_request_word != 0 && !nat_foreign_origin(m, &vw)) return dc_frame_request_word;   /* not placed at a frame of the call (frame_request_below_) */
    return (uintptr_t)m <= 0xFFFFFFFFu ? (u32)(uintptr_t)m : nat_map_n64(m);
}

static void prepare_kernel(const u32 *w, u32 n)
{
    u32 v;
    /* the threads a case makes (audio_init's DMA and audio threads, hwInit's AI thread, bg_gfx_init's sound command thread) are records that no host thread
     * runs: what the original's other threads wrote while the call waited is the case's switch events, applied at the same switch points; a thread the
     * native kernel ran as well would write it twice (a scheduler client linked by the native audio thread, beside the recorded link) */
    nat_kernel_records_only(1);
    {   /* the thread the call ran on: __osRunningThread (0x8002C3E0) names its record, whose id is at +0x14; the native kernel's osGetThreadId(NULL) answers it
         * (pak_error_box submits frames only on the game thread, 7) */
        u32 t, id = 0;
        if (!(entry_word(w, n, 0x8002C3E0u, &t) && t >= 0x80000000u && t < 0x80800000u && entry_word(w, n, t + 0x14u, &id))) id = 0;
        nat_kernel_running_id((int32_t)id);
    }
    for (unsigned i = 0; i < DC_NKQ; i++) {
        DcKQueue *k = &dc_kq[i];
        OSMesgQueue *q = nat_queue((NatQueueId)k->id);
        int touched = 0;
        for (u32 o = 0; o < 0x18; o += 4) touched |= entry_word(w, n, k->n64 + o, &v);
        k->snap = 0;
        if (!touched) continue;
        {   /* a record of zeros (msgCount and msg 0) is a queue the original has not made yet: the call makes it (pad_init's SI event queue), export_made writes it */
            u32 count = 0, buf = 0;
            if (!entry_word(w, n, k->n64 + 0x10, &count) && !entry_word(w, n, k->n64 + 0x14, &buf)) count = 1;
            if (count == 0 && buf == 0) continue;
        }
        nat_queue_create((NatQueueId)k->id);
        /* a designed record whose capacity or slot buffer is not the game's (its msgCount / msg words): the queue holds that many messages, in a buffer of the
         * harness, and the slots are the record's buffer (nat_queue_create gives the queue its own back at the next case) */
        k->at = k->buf;
        if (entry_word(w, n, k->n64 + 0x14, &v) && v >= 0x80000000u && v < 0x80800000u) k->at = v;
        if (entry_word(w, n, k->n64 + 0x10, &v) && v != 0 && (s32)v != q->msgCount && v <= DC_KQ_SLOTS) { q->msg = k->case_slots; q->msgCount = (s32)v; }
        else if (entry_word(w, n, k->n64 + 0x10, &v) && (s32)v < 0) { q->msg = k->case_slots; q->msgCount = (s32)v; }   /* a negative capacity: the original's queue is
                                                                                                                       * always full (validCount >= msgCount), no slot is used */
        if (entry_word(w, n, k->n64 + 8, &v)) q->validCount = (s32)v;
        if (entry_word(w, n, k->n64 + 0xC, &v)) q->first = (s32)v;
        for (s32 m = 0; m < q->msgCount && m < DC_KQ_SLOTS; m++) {
            if (entry_word(w, n, k->at + 4u * (u32)m, &v)) q->msg[m] = kmsg_of_word(q, v);
            k->slot[m] = q->msg[m];
        }
        k->valid = q->validCount;
        k->first = q->first;
        k->snap = 1;
    }
    dc_kthread_snap = 0;
    if (entry_word(w, n, DC_LOADER_THREAD + 0x10, &v)) {
        OSThread *t = boot_spine_thread_object(BOOT_KT_LOADER);
        t->state = (uint16_t)(v >> 16);
        if (t->state == OS_STATE_WAITING) {
            nat_kernel_records_only(1);
            nat_kernel_park_record(t, nat_queue(NAT_Q_LOADER_REQUEST));
        }
        dc_kthread_state = t->state;
        dc_kthread_snap = 1;
    }
    dc_decomp_snap = 0;
    if (entry_word(w, n, DC_DECOMP_FLAG, &v) || entry_word(w, n, DC_DECOMP_QUEUE + 8, &v)) {
        u32 flag = 0, valid = 0, token = 0;
        entry_word(w, n, DC_DECOMP_FLAG, &flag);
        entry_word(w, n, DC_DECOMP_QUEUE + 8, &valid);
        entry_word(w, n, DC_DECOMP_SLOT, &token);
        dc_decomp_made = (int)(flag >> 24);
        dc_decomp_valid = (s32)valid;
        boot_spine_decomp_lock_restore(dc_decomp_made, dc_decomp_valid, msg_of_word(token));
        dc_decomp_snap = 1;
    }
}

static void export_kernel(u8 *rdram)
{
    for (unsigned i = 0; i < DC_NKQ; i++) {
        DcKQueue *k = &dc_kq[i];
        OSMesgQueue *q = nat_queue((NatQueueId)k->id);
        if (!k->snap) continue;
        if (q->validCount != k->valid) img_put(rdram, k->n64 + 8, (u32)q->validCount);
        if (q->first != k->first) img_put(rdram, k->n64 + 0xC, (u32)q->first);
        for (s32 m = 0; m < q->msgCount && m < DC_KQ_SLOTS; m++)
            if (q->msg[m] != k->slot[m]) img_put(rdram, k->at + 4u * (u32)m, word_of_msg(q->msg[m]));
    }
    if (dc_kthread_snap) {
        OSThread *t = boot_spine_thread_object(BOOT_KT_LOADER);
        if (t->state != dc_kthread_state) {
            u8 *b = rdram + ((DC_LOADER_THREAD + 0x10) & 0x1FFFFFFFu);
            b[0] = (u8)(t->state >> 8); b[1] = (u8)t->state;
        }
    }
    if (dc_decomp_snap) {
        OSMesgQueue *q = boot_spine_decomp_lock_object();
        if (boot_spine_decomp_lock_made() != dc_decomp_made) rdram[DC_DECOMP_FLAG & 0x1FFFFFFFu] = (u8)boot_spine_decomp_lock_made();
        if (boot_spine_decomp_lock_made() && q->validCount != dc_decomp_valid) img_put(rdram, DC_DECOMP_QUEUE + 8, (u32)q->validCount);
    }
}

/* ---- kernel objects the call makes ---------------------------------------------------------------------------------------------------------
 * A function that starts a subsystem (audio_init, sndInit's hwInit, bg_gfx_init, game_late_init, pak_system_init) makes message queues and threads and sets event messages;
 * natively these are host objects of the platform (nat_platform.c), in the original OSMesgQueue / OSThread records and the event table in the image. The
 * export writes the records of the objects made during the call in the original's layouts, as the reference stores them (game/core/os_shim.c
 * osCreateMesgQueue: the two thread lists at __osThreadTail, validCount, first, msgCount, msg; boot/boot_os.c k_create_thread of the reference: id,
 * priority, the active list, the context's pc, sp, ra, sr, rcp and fpcsr; the state; osSetEventMesg: the queue and message of the event), at the addresses
 * the original gives them (the table of tools/playable/kernel_image.c). A word another thread of the recording wrote later (a switch event: the started
 * thread parked, state 8) is left as the event put it. */
#define K_THREAD_TAIL 0x8002C3D0u
#define K_ACTIVEQUEUE 0x8002C3DCu
#define K_EVENT_TAB 0x80036710u
typedef struct { NatThreadId id; u32 n64, entry, sp; } DcKThread;    /* sp: the stack top the original passes (0: hw_ai_thread_stack + 1024) */
static const DcKThread dc_kthreads[] = {
    { NAT_T_DMA, 0x80035260u, 0x8008AC74u, 0x80033EA0u },          /* audio_init: dma_thread_main */
    { NAT_T_AUDIO, 0x800350B0u, 0x8008AA40u, 0x8002F660u },        /* audio_init: audio_thread_main */
    { NAT_T_AI, 0x80038040u, 0x80010A40u, 0 },                     /* hw_ai_init: hw_ai_thread, on the 1 KB block it allocates */
    { NAT_T_SND_CMD, 0x80034F00u, 0x800992ACu, 0x800339F0u },      /* bg_gfx_init: sound_cmd_thread */
    { NAT_T_PAK, 0x800349F0u, 0x8008A77Cu, 0x800329F0u },          /* pak_system_init: rumble_thread_main (c6757b7a game/save/pak_system_init.c:60) */
};
#define DC_NKTHREADS (sizeof dc_kthreads / sizeof dc_kthreads[0])
typedef struct { OSMesgQueue *(*get)(void); u32 n64, buf; } DcKQueueAt;
static OSMesgQueue *kq_audio_reply(void) { return nat_queue(NAT_Q_AUDIO_REPLY); }
static OSMesgQueue *kq_dma(void) { return nat_queue(NAT_Q_DMA); }
static OSMesgQueue *kq_audio_client(void) { return nat_queue(NAT_Q_AUDIO_CLIENT); }
static OSMesgQueue *kq_ai_event(void) { return nat_queue(NAT_Q_AI_EVENT); }
static OSMesgQueue *kq_snd_cmd(void) { return nat_queue(NAT_Q_SND_CMD); }
static OSMesgQueue *kq_hw_lock(void) { return &hw_lock_queue; }
static OSMesgQueue *kq_hw_dma(void) { return &hw_dma_queue; }
static OSMesgQueue *kq_decomp(void) { return boot_spine_decomp_lock_object(); }
static OSMesgQueue *kq_heap_lock(void) { return nat_host_lock_object(NAT_HL_HEAP); }
static OSMesgQueue *kq_snd_lock(void) { return nat_host_lock_object(NAT_HL_SND); }
static OSMesgQueue *kq_input_lock(void) { return nat_host_lock_object(NAT_HL_INPUT); }
static OSMesgQueue *kq_si_lock(void) { return nat_host_lock_object(NAT_HL_SI); }
static OSMesgQueue *kq_text_lock(void) { return nat_host_lock_object(NAT_HL_TEXT); }
static OSMesgQueue *kq_si_event(void) { return nat_queue(NAT_Q_SI_EVENT); }
static OSMesgQueue *kq_loader_lock(void) { return nat_queue(NAT_Q_LOADER_LOCK); }
static OSMesgQueue *kq_loader_request(void) { return nat_queue(NAT_Q_LOADER_REQUEST); }
static OSMesgQueue *kq_frame_request(void) { return nat_queue(NAT_Q_FRAME_REQUEST); }
static OSMesgQueue *kq_frame_reply(void) { return nat_queue(NAT_Q_FRAME_REPLY); }
static OSMesgQueue *kq_rumble(void) { return nat_queue(NAT_Q_RUMBLE); }
/* the video manager's queue (nat_hw.c s_vi_queue, 5 slots): osCreateViManager makes it and routes the VI and COUNTER events to it (osCreateScheduler runs
 * it for real); the original's __osViDevMgr event queue 0x800366A0, its slots 0x800366B8 (kernel_image.c K_VI_QUEUE) */
static OSMesgQueue *kq_si_access(void) { return pfs_rom_queue_object(0); }     /* osContInit: __osSiCreateAccessQueue's one-token queue */
static OSMesgQueue *kq_eeprom(void) { return pfs_rom_queue_object(1); }        /* osContInit: the eeprom timer queue */
static OSMesgQueue *kq_vi(void) { NatViView v; nat_hw_vi_view(&v); return (OSMesgQueue *)v.queue; }
OSMesgQueue *boot_sim_queue(void);                                         /* boot_spine.c */
static OSMesgQueue *kq_sim(void) { return boot_sim_queue(); }                 /* the simulation thread's client queue (kernel_image.c) */
/* the PI manager (nat_hw.c): its event queue and access queue are nat_hw's, the original's __osPiDmaQueue 0x80037A80 (slots 0x80037A98) and __osPiAccessQueue
 * 0x80037C78 (slots 0x80037C70, made by __osPiCreateAccessQueue 0x8000DBC0; 0x80037AB0 is inside __osContPifRam 0x80037AA0..0x80037ADF); the command queue is the caller's record (the boot's 0x8002EE08, 200 slots from 0x8002EE20), which the native boot does not make
 * (boot_spine.c: osCreatePiManager is dropped there), so the harness holds it for an osCreatePiManager case (dc_native_platform_block) */
#define DC_PI_CMD_QUEUE 0x8002EE08u
#define DC_PI_CMD_SLOTS 0x8002EE20u
static OSMesgQueue dc_pi_cmd_queue;
static OSMesg dc_pi_cmd_slots[256];
static OSMesgQueue *kq_pi_event(void) { NatPiView v; nat_hw_pi_view(&v); return (OSMesgQueue *)v.event_queue; }
static OSMesgQueue *kq_pi_access(void) { NatPiView v; nat_hw_pi_view(&v); return (OSMesgQueue *)v.access_queue; }
static OSMesgQueue *kq_pi_cmd(void) { return &dc_pi_cmd_queue; }
static const DcKQueueAt dc_kqueues[] = {
    { kq_audio_reply, 0x80152750u, 0x8015276Cu }, { kq_dma, 0x80153E68u, 0x80153EF0u }, { kq_audio_client, 0x80152788u, 0x801527A8u },
    { kq_ai_event, 0x800381F8u, 0x80038210u }, { kq_snd_cmd, 0x801427A8u, 0x80142B70u }, { kq_hw_lock, 0x80038368u, 0x80038380u },
    { kq_hw_dma, 0x800382B0u, 0x800382C8u }, { kq_decomp, 0x8002F190u, 0x8002F1A8u },
    { kq_heap_lock, 0x80152770u, 0x801527A0u }, { kq_snd_lock, 0x80142728u, 0x80142768u }, { kq_input_lock, 0x801497A8u, 0x80152730u },
    { kq_si_lock, 0x801497D0u, 0x801527E4u }, { kq_text_lock, 0x801461D0u, 0x801461FCu },
    { kq_si_event, 0x80035458u, 0x80150F18u }, { kq_loader_lock, 0x80035440u, 0x8002F180u }, { kq_loader_request, 0x80156BB0u, 0x80156BD4u },
    { kq_frame_request, 0x8002ECF8u, 0x8002ED10u }, { kq_frame_reply, 0x8002ECC0u, 0x8002ECD8u }, { kq_rumble, 0x80154378u, 0x8015439Cu },
    { dc_sched_interrupt_queue, 0x8002E928u, 0x8002E940u }, { dc_sched_command_queue, 0x8002E960u, 0x8002E978u },
    { kq_si_access, 0x80037C98u, 0x80037C90u }, { kq_eeprom, 0x80037B08u, 0x80037B20u }, { kq_vi, 0x800366A0u, 0x800366B8u },     /* tools/playable/kernel_image.c */
    { kq_sim, 0x8017A498u, 0x8017A4B8u },
    { boot_dma_queue, 0x80035410u, 0x8002F140u }, { boot_pi_queue, 0x80035428u, 0x8002F160u },   /* the main thread's two DMA completion queues (boot.h) */
    { kq_pi_event, 0x80037A80u, 0x80037A98u }, { kq_pi_access, 0x80037C78u, 0x80037C70u }, { kq_pi_cmd, DC_PI_CMD_QUEUE, DC_PI_CMD_SLOTS },
};
#define DC_NKQUEUES (sizeof dc_kqueues / sizeof dc_kqueues[0])
static OSMesgQueue *kq_host(u32 n64)
{
    for (unsigned i = 0; i < DC_NKQUEUES; i++) if (dc_kqueues[i].n64 == n64) return dc_kqueues[i].get();
    /* a queue the table does not know (a designed case's reply queue, 0x807F0800): the address map's pointer for the word, so the member exports
     * the word it imported and a stubbed send logs it (the native kernel cannot run a send to it: the cases stub it) */
    return n64 ? (OSMesgQueue *)nat_map_host(n64) : NULL;
}
static u32 sched_word(const u8 *rdram, u32 n64)
{
    const u8 *b = rdram + (n64 & 0x1FFFFFFFu);
    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
}
#define DC_SCHED_N64 0x8002E8E8u
/* The scheduler's object graph from a whole image (game/boot/test/oracle_boot.c: the ROM-vs-C oracle of the boot ports runs on emulator dumps, not on
 * recorded words): the client list (OSScClient records, on the original's thread stacks, each naming its thread's queue), the task queues and the
 * running tasks (OSScTask records and the queue each one replies to). The import leaves their pointer members as views of the image's bytes; here each
 * record is the model's object and each queue the platform queue the table above maps the original's address to (0: a queue the table does not know
 * stays NULL). */
static void prepare_locks_waiters(void);
/* The VI modes of an image whose base mode or mode in force is a record the game's tables do not hold (a designed case's OSViMode, 0x807F0B00): the import
 * leaves the base mode a view of the image's bytes and the mode in force nat_vi.foreign; here each is the model's OSViMode object at its word, so the native
 * code reads its members and the export gives the word back (game/boot/test/oracle_boot.c, like the scheduler's objects below) */
void dc_vi_objects_from_image(const u8 *rdram)
{
    u32 base = sched_word(rdram, 0x8002EBFCu), force = sched_word(rdram, 0x8002B014u);   /* gViewportStruct.mode, gViewportOffsetXExtra[3].word1 */
    if (base >= 0x80000000u && base < 0x80800000u && !(base >= 0x8002B1B0u && base < 0x8002B1B0u + sizeof vi_mode_table))
        gViewportStruct.mode = (OSViMode *)nat_obj_at(NAT_SID_OSViMode, base);
    if (gViewportOffsetXExtra[3].mode == &nat_vi.foreign && force >= 0x80000000u && force < 0x80800000u)
        gViewportOffsetXExtra[3].mode = (OSViMode *)nat_obj_at(NAT_SID_OSViMode, force);
}
/* Pointer globals whose word names a designed record of a case (the page 0x807F0000.. the oracle's cases build records in, zero in every dump): the import
 * leaves the pointer a view of the image's bytes; the record is the model's object of the pointer's type there (the oracle's cases: game/boot/test) */
static const struct { u32 at; s32 sid; } dc_designed_ptrs[] = {
    { 0x803B4278u, NAT_SID_CheatCode },        /* cheat_seq: the button sequence fe_menu_sequence matches */
};
void dc_designed_objects_from_image(const u8 *rdram)
{
    for (unsigned i = 0; i < sizeof dc_designed_ptrs / sizeof dc_designed_ptrs[0]; i++) {
        u32 w = sched_word(rdram, dc_designed_ptrs[i].at);
        void **slot = (void **)nat_map_host(dc_designed_ptrs[i].at);
        if (w >= 0x807F0000u && w < 0x807FC000u && slot != NULL && !nat_is_token(slot)) *slot = nat_obj_at(dc_designed_ptrs[i].sid, w);
    }
}
/* The timer list of an image (boot_libultra.c: host OSTimer records, the sentinel __osBaseTimer at 0x80037C30; the original's records are 32 bytes:
 * next, prev, interval (u64), value (u64), mq, msg): the list the sentinel's next words walk, and any other record a call names (an argument), are records of
 * this pool at their words; the export writes the fields the call changed, the sentinel's too (game/boot/test/oracle_boot.c) */
static void kput(u8 *rdram, u32 n64, u32 v);
static u32 dc_kptr(const void *p);
#define DC_BASE_TIMER_N64 0x80037C30u
#define DC_NTIMERS 16
static OSTimer dc_timer[DC_NTIMERS], dc_timer0[DC_NTIMERS + 1]; static u32 dc_timer_at[DC_NTIMERS]; static int dc_ntimer, dc_timers_made;
static OSTimer *timer_rec(const u8 *rdram, u32 n64);
static OSTimer *timer_ptr(const u8 *rdram, u32 w)
{
    if (w == DC_BASE_TIMER_N64) return (OSTimer *)bl_timer_sentinel();
    if (w >= 0x80000000u && w < 0x80800000u) return timer_rec(rdram, w);
    return w ? (OSTimer *)nat_map_host(w) : NULL;
}
static void timer_fill(const u8 *rdram, OSTimer *t, u32 n64)
{
    t->interval = (u64)sched_word(rdram, n64 + 8u) << 32 | sched_word(rdram, n64 + 12u);
    t->value = (u64)sched_word(rdram, n64 + 16u) << 32 | sched_word(rdram, n64 + 20u);
    t->mq = kq_host(sched_word(rdram, n64 + 24u));
    t->msg = sched_word(rdram, n64 + 28u);
    t->next = timer_ptr(rdram, sched_word(rdram, n64));
    t->prev = timer_ptr(rdram, sched_word(rdram, n64 + 4u));
}
static OSTimer *timer_rec(const u8 *rdram, u32 n64)
{
    for (int i = 0; i < dc_ntimer; i++) if (dc_timer_at[i] == n64) return &dc_timer[i];
    if (dc_ntimer == DC_NTIMERS) return (OSTimer *)nat_map_host(n64);
    int k = dc_ntimer++;
    dc_timer_at[k] = n64;
    memset(&dc_timer[k], 0, sizeof dc_timer[k]);
    timer_fill(rdram, &dc_timer[k], n64);    /* its links resolve (and make the records they name) after it is in the pool */
    return &dc_timer[k];
}
static u32 timer_word(const OSTimer *t)
{
    if (t == bl_timer_sentinel()) return DC_BASE_TIMER_N64;
    for (int i = 0; i < dc_ntimer; i++) if (t == &dc_timer[i]) return dc_timer_at[i];
    return dc_kptr(t);
}
/* the record of a timer word (a call's argument), made from the image */
void *dc_timer_object(const u8 *rdram, u32 n64) { return timer_ptr(rdram, n64); }
void dc_timers_from_image(const u8 *rdram)
{
    dc_ntimer = 0;
    timer_fill(rdram, (OSTimer *)bl_timer_sentinel(), DC_BASE_TIMER_N64);
    dc_timers_made = 1;
}
/* the snapshot the export compares with: after the image's records and the call's arguments are made */
void dc_timers_snap(void)
{
    if (!dc_timers_made) return;
    for (int i = 0; i < dc_ntimer; i++) dc_timer0[i] = dc_timer[i];
    dc_timer0[DC_NTIMERS] = *bl_timer_sentinel();
}
static void timer_export_one(u8 *rdram, const OSTimer *t, const OSTimer *t0, u32 n64)
{
    if (t->next != t0->next) kput(rdram, n64, timer_word(t->next));
    if (t->prev != t0->prev) kput(rdram, n64 + 4u, timer_word(t->prev));
    if (t->interval != t0->interval) { kput(rdram, n64 + 8u, (u32)(t->interval >> 32)); kput(rdram, n64 + 12u, (u32)t->interval); }
    if (t->value != t0->value) { kput(rdram, n64 + 16u, (u32)(t->value >> 32)); kput(rdram, n64 + 20u, (u32)t->value); }
    if (t->mq != t0->mq) kput(rdram, n64 + 24u, dc_kptr(t->mq));
    if (t->msg != t0->msg) kput(rdram, n64 + 28u, t->msg);
}
static void export_timers(u8 *rdram)
{
    if (!dc_timers_made) return;
    timer_export_one(rdram, bl_timer_sentinel(), &dc_timer0[DC_NTIMERS], DC_BASE_TIMER_N64);
    for (int i = 0; i < dc_ntimer; i++) timer_export_one(rdram, &dc_timer[i], &dc_timer0[i], dc_timer_at[i]);
}
/* one scheduler task of the image as the model's object (an argument of a scheduler function: the oracle's task arguments), its reply queue as below */
void *dc_sched_task_object(const u8 *rdram, u32 n64)
{
    OSScTask *o;
    if (n64 < 0x80000000u || n64 >= 0x80800000u) return n64 ? nat_map_host(n64) : NULL;
    o = (OSScTask *)nat_obj_at(NAT_SID_OSScTask, n64);
    o->reply_queue = kq_host(sched_word(rdram, n64 + 0x50u));
    return o;
}
void dc_sched_objects_from_image(const u8 *rdram)
{
    static const u32 TASK_LISTS[] = { 0x264u, 0x268u, 0x274u, 0x278u };   /* audio_head, gfx_head, rsp_task, rdp_task (the tails are list members) */
    OSScClient **link = &sched.client_list;
    u32 c = sched_word(rdram, DC_SCHED_N64 + 0x260u);
    for (int k = 0; c >= 0x80000000u && c < 0x80800000u && k < 16; k++) {
        OSScClient *o = (OSScClient *)nat_obj_at(NAT_SID_OSScClient, c);
        o->queue = kq_host(sched_word(rdram, c + 4u));
        *link = o;
        link = &o->next;
        c = sched_word(rdram, c);
    }
    *link = NULL;
    for (unsigned i = 0; i < sizeof TASK_LISTS / sizeof TASK_LISTS[0]; i++) {
        u32 t = sched_word(rdram, DC_SCHED_N64 + TASK_LISTS[i]);
        for (int k = 0; t >= 0x80000000u && t < 0x80800000u && k < 32; k++) {
            OSScTask *o = (OSScTask *)nat_obj_at(NAT_SID_OSScTask, t);
            o->reply_queue = kq_host(sched_word(rdram, t + 0x50u));
            t = sched_word(rdram, t);
        }
    }
    {   /* the list heads and tails as the objects just made */
        u32 a;
        a = sched_word(rdram, DC_SCHED_N64 + 0x264u); sched.audio_head = (OSScTask *)dc_sched_task_object(rdram, a);
        a = sched_word(rdram, DC_SCHED_N64 + 0x268u); sched.gfx_head = (OSScTask *)dc_sched_task_object(rdram, a);
        a = sched_word(rdram, DC_SCHED_N64 + 0x26Cu); sched.audio_tail = (OSScTask *)dc_sched_task_object(rdram, a);
        a = sched_word(rdram, DC_SCHED_N64 + 0x270u); sched.gfx_tail = (OSScTask *)dc_sched_task_object(rdram, a);
        a = sched_word(rdram, DC_SCHED_N64 + 0x274u); sched.rsp_task = (OSScTask *)dc_sched_task_object(rdram, a);
        a = sched_word(rdram, DC_SCHED_N64 + 0x278u); sched.rdp_task = (OSScTask *)dc_sched_task_object(rdram, a);
    }
    {   /* the command queue's messages are the tasks the game submitted (__scMainCmd appends each one it takes): the image's slot words (+0x90) as task objects */
        OSMesgQueue *q = dc_sched_command_queue();
        u32 slots = sched_word(rdram, DC_SCHED_N64 + 0x8Cu);        /* the queue's msg word (the slots at +0x90 in the game) */
        if (slots < 0x80000000u || slots >= 0x80800000u) slots = DC_SCHED_N64 + 0x90u;
        for (s32 m = 0; m < q->msgCount && m < 8; m++) {
            u32 v = sched_word(rdram, slots + 4u * (u32)m);
            if (v >= 0x80000000u && v < 0x80800000u) q->msg[m] = (OSMesg)dc_sched_task_object(rdram, v);
        }
    }
    dc_sched_made();
    /* the scheduler thread's record (sched + 0xB0) waiting on its interrupt queue in the image: the native record waits there too (records-only), so a call
     * that re-creates the queue (osCreateScheduler) empties its waiting list as the original's osCreateMesgQueue does, and the export writes that */
    if (sched_word(rdram, 0x8002E928u) == 0x8002E998u /* sched + 0xB0 */ && sched.interrupt_queue->mtqueue == NULL) nat_kernel_park_record(sched.thread, sched.interrupt_queue);
    prepare_locks_waiters();
}
static int dc_made_q0, dc_made_t0, dc_made_ready;
/* The sound command lock is made by bg_gfx_init while the game flag snd_lock_created is clear (the original's osCreateMesgQueue(0x80142728, 0x80142768, 1)
 * and its one send); the native getter nat_snd_lock makes it as well at a first take when nothing has made it yet. A case whose state has no lock (msgCount 0:
 * a variant whose seed never touched the lock words) has the getter make it during the call; the original wrote nothing there, so export_made writes the
 * lock's record only when the call made it as the original does, by setting snd_lock_created. */
static s8 dc_snd_lock_made0;
/* The video manager (nat_hw.c) and the timer list sentinel (boot_libultra.c bl_timer_sentinel) are platform objects natively; osCreateViManager (osCreateScheduler
 * runs it for real at boot) starts the manager and initialises the timer services. The original's records are tools/playable/kernel_image.c's: __osViDevMgr
 * 0x8002C330 (active, thread, cmd and event queue, the rest 0), the u16 event messages 0x800366D0 / 0x800366E8, the two __OSViContext records 0x8002C400 /
 * 0x8002C430, __osViCurr / __osViNext 0x8002C460 / 0x8002C464, viMgrMain's countdown 0x80036700 (u16), __osBaseTimer 0x80037C30 (next, prev, interval, value,
 * mq, msg). The export writes them when the call started the manager, or changed the sentinel, as the reference stores them. */
#define DC_VI_MGR 0x8002C330u
#define DC_VI_THREAD 0x800354F0u
#define DC_VI_QUEUE 0x800366A0u
#define DC_VI_CONTEXT 0x8002C400u
#define DC_VI_CURR 0x8002C460u
#define DC_VI_COUNTDOWN 0x80036700u
#define DC_BASE_TIMER 0x80037C30u
#define DC_VI_MGR_MAIN 0x80006BB0u          /* ROM: viMgrMain */
#define DC_VI_THREAD_STACK 0x800366A0u      /* the top of the manager thread's stack (the reference's sp - 16 is 0x80036690) */
#define DC_SCHED_THREAD 0x8002E998u         /* sched + 0xB0 */
#define DC_SC_MAIN 0x8000063Cu              /* ROM: __scMain */
#define DC_SCHED_STACK 0x800344E0u          /* the stack top boot_spine passes osCreateScheduler (the original's word) */
static int dc_vi_started0;
static u32 dc_kptr(const void *p);
static void pif_export(u8 *rdram);
static void vi_clock_export(u8 *rdram);
static void pfs_export(u8 *rdram);
static OSViMode dc_vi_custom0[2];          /* the custom VI modes of bv_mode_build (nat_vi.custom; the original's 0x8002EC00 / 0x8002EC50) */
#define K_VI_CUSTOM_MODE 0x8002EC00u
static OSMesgQueue *dc_ev_mq0[OS_NUM_EVENTS]; static OSMesg dc_ev_msg0[OS_NUM_EVENTS];

static int was_patched(u32 n64)
{
    u32 a = n64 & 0x1FFFFFFCu;
    for (unsigned i = 0; i < npatched; i++) if (patched[i] == a) return 1;
    return 0;
}
static void kput(u8 *rdram, u32 n64, u32 v) { if (!was_patched(n64)) img_put(rdram, n64, v); }
static void kput16(u8 *rdram, u32 n64, u16 v)
{
    if (was_patched(n64)) return;
    u8 *b = rdram + (n64 & 0x1FFFFFFFu);
    b[0] = (u8)(v >> 8); b[1] = (u8)v;
}
static u32 kq_addr(const OSMesgQueue *q, u32 *buf)
{
    for (unsigned i = 0; i < DC_NKQUEUES; i++) if (dc_kqueues[i].get() == q) { if (buf) *buf = dc_kqueues[i].buf; return dc_kqueues[i].n64; }
    return 0;
}
/* the address map of the platform queues (a member that points at one: OSScTask.reply_queue of the frame and audio task records): the original's
 * queue records of the table above, as the runner's kernel image places them (tools/playable/kernel_image.c) */
#define DC_RDP_SIZE 0x80084A50u     /* the RDP output size record a graphics task points at (kernel_image.c K_RDP_SIZE) */
static u32 dc_kqueue_n64(const void *p)
{
    u32 a = kq_addr((const OSMesgQueue *)p, NULL);
    if (a) return a;
    if (p == frame_task_rdp_size_object()) return DC_RDP_SIZE;
    return 0xFFFFFFFFu;
}
static u32 kmsg_word(OSMesg m)
{
    u32 a;
    if ((uintptr_t)m <= 0xFFFFFFFFu) return (u32)(uintptr_t)m;
    if ((a = kq_addr((const OSMesgQueue *)m, NULL)) != 0) return a;
    return word_of_msg(m);
}

/* ---- threads that wait in a recording (a switch event's waiter words, dc_main.c dc_native_wait) ---------------------------------------------------------
 * Another thread of the recording blocked while the call waited (the Controller Pak thread on the SI lock, the game thread on a frame queue): its record waits
 * on that queue in the native kernel (records-only mode), so the function's send wakes it as the original's did; the export writes the record's state when the
 * native kernel changed it after the event. The thread records are the original's of tools/playable/kernel_image.c. */
typedef struct { u32 n64; OSThread *(*get)(void); } DcKThreadAt;
static OSThread *kt_idle(void) { return boot_spine_thread_object(BOOT_KT_IDLE); }
static OSThread *kt_main(void) { return boot_spine_thread_object(BOOT_KT_MAIN); }
static OSThread *kt_loader(void) { return boot_spine_thread_object(BOOT_KT_LOADER); }
static OSThread *kt_sim(void) { return boot_spine_thread_object(BOOT_KT_SIM); }
static OSThread *kt_game(void) { return boot_spine_thread_object(BOOT_KT_GAME); }
static OSThread *kt_dma(void) { return nat_thread(NAT_T_DMA); }
static OSThread *kt_audio(void) { return nat_thread(NAT_T_AUDIO); }
static OSThread *kt_ai(void) { return nat_thread(NAT_T_AI); }
static OSThread *kt_snd_cmd(void) { return nat_thread(NAT_T_SND_CMD); }
static OSThread *kt_pak(void) { return nat_thread(NAT_T_PAK); }
static const DcKThreadAt dc_kthread_at[] = {
    { 0x80034BA0u, kt_idle }, { 0x80034D50u, kt_main }, { 0x80034690u, kt_loader }, { 0x80034840u, kt_sim }, { 0x800344E0u, kt_game },
    { 0x80035260u, kt_dma }, { 0x800350B0u, kt_audio }, { 0x80038040u, kt_ai }, { 0x80034F00u, kt_snd_cmd }, { 0x800349F0u, kt_pak },
};
#define DC_NKTHREAD_AT (sizeof dc_kthread_at / sizeof dc_kthread_at[0])
/* the priority of the thread the call runs on (osGetThreadPri(NULL): osCreateViManager raises the caller to the manager's priority first): its record's word,
 * and where the case does not hold __osRunningThread (0x8002C3E0), the priority word of the one thread record of the table the call read without its state
 * (the boot thread that starts the manager) */
static void prepare_running_priority(const u32 *w, u32 n)
{
    u32 t = 0, pri, v;
    unsigned found = 0;
    if (nat_kernel_running() == NULL) return;
    if (!(entry_word(w, n, 0x8002C3E0u, &t) && t >= 0x80000000u && t < 0x80800000u && entry_word(w, n, t + 4u, &pri))) {
        for (unsigned i = 0; i < DC_NKTHREAD_AT; i++)
            if (entry_word(w, n, dc_kthread_at[i].n64 + 4u, &v) && !entry_word(w, n, dc_kthread_at[i].n64 + 0x10u, &v)) { found++; t = dc_kthread_at[i].n64; }
        if (found != 1 || !entry_word(w, n, t + 4u, &pri)) return;
    }
    nat_kernel_running()->priority = (OSPri)pri;
}
static void lock_waiters_follow(const OSMesgQueue *q);
static struct { OSThread *t; u32 n64; u16 state; } dc_waited[16];
static int dc_nwaited;

void dc_native_wait(u32 thread_n64, u32 queue_n64, u32 state_word)
{
    OSThread *t = NULL;
    OSMesgQueue *q = NULL;
    for (unsigned i = 0; i < DC_NKTHREAD_AT; i++) if (dc_kthread_at[i].n64 == thread_n64) t = dc_kthread_at[i].get();
    for (unsigned i = 0; i < DC_NKQUEUES && queue_n64; i++) if (dc_kqueues[i].n64 == queue_n64) q = dc_kqueues[i].get();
    if (!t) return;
    if (t->state == 0) t->priority = (s32)nat_peek_u32(thread_n64 + 4);     /* a record this process never made: the recording's priority */
    if (q && q->msgCount) {
        nat_kernel_park_record(t, q);
        lock_waiters_follow(q);
    } else t->state = (u16)(state_word >> 16);
    for (int i = 0; i < dc_nwaited; i++) if (dc_waited[i].t == t) { dc_waited[i].state = t->state; return; }
    if (dc_nwaited < 16) { dc_waited[dc_nwaited].t = t; dc_waited[dc_nwaited].n64 = thread_n64; dc_waited[dc_nwaited].state = t->state; dc_nwaited++; }
}

/* the two custom VI modes (nat_vi.custom, OSViMode: 20 words; the original's 0x8002EC00 / 0x8002EC50): the words the case holds are the native buffers', so
 * a mode in force that a build made reads as the case has it (osViSetMode takes its control word) and the export writes what the call rebuilt */
static void vi_custom_prepare(const u32 *w, u32 n)
{
    for (u32 k = 0; k < 2; k++) {
        u32 *m = (u32 *)&nat_vi.custom[k], v;
        for (u32 i = 0; i < 20; i++)
            if (entry_word(w, n, K_VI_CUSTOM_MODE + 0x50u * k + 4u * i, &v)) m[i] = v;
    }
}
static void prepare_made(void)
{
    dc_nwaited = 0;
    OSThread *th[64];
    OSMesgQueue *qs[128];
    dc_made_t0 = nat_kernel_threads(th, 64);
    dc_made_q0 = nat_kernel_queues(qs, 128);
    for (OSEvent e = 0; e < OS_NUM_EVENTS; e++) nat_kernel_event(e, &dc_ev_mq0[e], &dc_ev_msg0[e]);
    memcpy(dc_vi_custom0, nat_vi.custom, sizeof dc_vi_custom0);
    dc_snd_lock_made0 = snd_lock_created;
    {
        NatViView v;

        nat_hw_vi_view(&v);
        dc_vi_started0 = v.started;
    }
    dc_made_ready = 1;
}

/* the word of a pointer to a platform object of the export: a queue of the table, the timer sentinel, a VI mode buffer, else the state's address */
static u32 dc_kptr(const void *p)
{
    u32 a;

    if (p == NULL) return 0;
    if ((a = kq_addr((const OSMesgQueue *)p, NULL)) != 0) return a;
    if (p == (const void *)bl_timer_sentinel()) return DC_BASE_TIMER;
    if (p == (const void *)&nat_vi.custom[0]) return K_VI_CUSTOM_MODE;
    if (p == (const void *)&nat_vi.custom[1]) return K_VI_CUSTOM_MODE + 0x50u;
    return nat_map_n64(p);
}
/* the original's address of a platform object (a queue of the table, a thread of the kernel image, the scheduler's thread record, the timer sentinel, a
 * VI mode buffer), 0 for any other pointer (game/boot/test/oracle_boot.c: a pointer argument of a stubbed call as the original's call log holds it) */
/* the original's slot buffer of the queue at n64 (a queue of the table), else 0 */
u32 dc_kqueue_buf(u32 n64)
{
    for (unsigned i = 0; i < DC_NKQUEUES; i++) if (dc_kqueues[i].n64 == n64) return dc_kqueues[i].buf;
    return 0;
}
u32 dc_platform_n64(const void *p)
{
    u32 a;

    if (p == NULL) return 0;
    if ((a = kq_addr((const OSMesgQueue *)p, NULL)) != 0) return a;
    if (p == (const void *)bl_timer_sentinel()) return DC_BASE_TIMER;
    if (p == (const void *)&nat_vi.custom[0]) return K_VI_CUSTOM_MODE;
    if (p == (const void *)&nat_vi.custom[1]) return K_VI_CUSTOM_MODE + 0x50u;
    for (unsigned i = 0; i < DC_NKTHREAD_AT; i++) if ((const void *)dc_kthread_at[i].get() == p) return dc_kthread_at[i].n64;
    for (unsigned i = 0; i < DC_NKTHREADS; i++) if ((const void *)nat_thread(dc_kthreads[i].id) == p) return dc_kthreads[i].n64;
    if (sched.thread != NULL && p == (const void *)sched.thread) return DC_SCHED_THREAD;
    return 0;
}

/* the two contexts and the current / pending context as the case's entry left them (vi_contexts_prepare): a call that changes them on a running manager
 * (osViBlack, osViSetMode, osViSetSpecialFeatures, osViSwapBuffer) has the export write the fields it changed */
typedef struct { u16 state, retrace_count; u32 framep, control; const OSViMode *modep; } DcViCtx;
static DcViCtx dc_vi_ctx0[2]; static const void *dc_vi_curr0, *dc_vi_next0; static int dc_vi_ctx_snapped;
static void vi_contexts_snap(void)
{
    NatViView v;
    OSMesgQueue *msgq;
    OSMesg msg;

    nat_hw_vi_view(&v);
    for (int k = 0; k < 2; k++)
        nat_hw_vi_context(v.context[k], &dc_vi_ctx0[k].state, &dc_vi_ctx0[k].retrace_count, &dc_vi_ctx0[k].framep, &dc_vi_ctx0[k].modep, &dc_vi_ctx0[k].control, &msgq, &msg);
    dc_vi_curr0 = v.curr;
    dc_vi_next0 = v.next;
    dc_vi_ctx_snapped = 1;
}
static void export_vi_contexts_changed(u8 *rdram, const NatViView *v)
{
    for (u32 k = 0; k < 2; k++) {
        DcViCtx c;
        u32 a = DC_VI_CONTEXT + 0x30u * k;
        OSMesgQueue *msgq;
        OSMesg msg;

        nat_hw_vi_context(v->context[k], &c.state, &c.retrace_count, &c.framep, &c.modep, &c.control, &msgq, &msg);
        if (c.state != dc_vi_ctx0[k].state) kput16(rdram, a + 0x00, c.state);
        if (c.retrace_count != dc_vi_ctx0[k].retrace_count) kput16(rdram, a + 0x02, c.retrace_count);
        if (c.framep != dc_vi_ctx0[k].framep) kput(rdram, a + 0x04, c.framep);
        if (c.modep != dc_vi_ctx0[k].modep) kput(rdram, a + 0x08, dc_kptr(c.modep));
        if (c.control != dc_vi_ctx0[k].control) kput(rdram, a + 0x0C, c.control);
    }
    if (v->curr != dc_vi_curr0) kput(rdram, DC_VI_CURR, DC_VI_CONTEXT + (v->curr == v->context[1] ? 0x30u : 0));
    if (v->next != dc_vi_next0) kput(rdram, DC_VI_CURR + 4, DC_VI_CONTEXT + (v->next == v->context[1] ? 0x30u : 0));
}
static void export_vi_manager(u8 *rdram)
{
    NatViView v;
    const OSTimer *t = bl_timer_sentinel();

    nat_hw_vi_view(&v);
    if (v.started && !dc_vi_started0) {
        kput(rdram, DC_VI_MGR + 0x00, 1);
        kput(rdram, DC_VI_MGR + 0x04, DC_VI_THREAD);
        kput(rdram, DC_VI_MGR + 0x08, DC_VI_QUEUE);
        kput(rdram, DC_VI_MGR + 0x0C, DC_VI_QUEUE);
        kput(rdram, DC_VI_MGR + 0x10, 0);
        kput(rdram, DC_VI_MGR + 0x14, 0);
        kput(rdram, DC_VI_MGR + 0x18, 0);
        kput(rdram, DC_VI_RETRACE_MSG, (u32)*(const u16 *)v.retrace_message << 16);     /* the u16, then a zero byte and pad */
        kput(rdram, DC_VI_RETRACE_MSG + 4, 0);
        kput(rdram, DC_VI_COUNTER_MSG, (u32)*(const u16 *)v.counter_message << 16);
        kput(rdram, DC_VI_COUNTER_MSG + 4, 0);
        for (u32 k = 0; k < 2; k++) {
            u16 state, retrace_count;
            u32 framep, control, a = DC_VI_CONTEXT + 0x30u * k;
            const OSViMode *modep;
            OSMesgQueue *msgq;
            OSMesg msg;

            nat_hw_vi_context(v.context[k], &state, &retrace_count, &framep, &modep, &control, &msgq, &msg);
            kput16(rdram, a + 0x00, state);
            kput16(rdram, a + 0x02, retrace_count);
            kput(rdram, a + 0x04, framep);
            kput(rdram, a + 0x08, dc_kptr(modep));
            kput(rdram, a + 0x0C, control);
            kput(rdram, a + 0x10, dc_kptr(msgq));
            kput(rdram, a + 0x14, kmsg_word(msg));
            for (u32 o = 0x18; o < 0x30; o += 4) kput(rdram, a + o, 0);
        }
        kput(rdram, DC_VI_CURR, DC_VI_CONTEXT + (v.curr == v.context[1] ? 0x30u : 0));
        kput(rdram, DC_VI_CURR + 4, DC_VI_CONTEXT + (v.next == v.context[1] ? 0x30u : 0));
        kput16(rdram, DC_VI_COUNTDOWN, v.retrace_countdown);
    } else if (dc_vi_ctx_snapped)
        export_vi_contexts_changed(rdram, &v);
    if (v.started && !dc_vi_started0 && t->next == t && t->prev == t) {     /* osCreateViManager initialises the timer services: the sentinel of the empty list
                                                                         * (a timer a call sets, osContInit's power-on wait, is a local of the native code: the recording's words) */
        kput(rdram, 0x8002C3F0u, DC_BASE_TIMER);   /* __osTimerList */
        kput(rdram, DC_BASE_TIMER + 0x00, dc_kptr(t->next));
        kput(rdram, DC_BASE_TIMER + 0x04, dc_kptr(t->prev));
        kput(rdram, DC_BASE_TIMER + 0x08, (u32)(t->interval >> 32));
        kput(rdram, DC_BASE_TIMER + 0x0C, (u32)t->interval);
        kput(rdram, DC_BASE_TIMER + 0x10, (u32)(t->value >> 32));
        kput(rdram, DC_BASE_TIMER + 0x14, (u32)t->value);
        kput(rdram, DC_BASE_TIMER + 0x18, dc_kptr(t->mq));
        kput(rdram, DC_BASE_TIMER + 0x1C, t->msg);
    }
}

/* The PI manager (nat_hw.c NatPiView): libultra's __osPiDevMgr 0x8002C380 (active, thread, cmd, event and access queue, dma 0x8000DCD0 osPiRawStartDma, edma
 * 0x8000DDA0 osEPiRawStartDma) and __osPiAccessQueueEnabled 0x8002C4A0. The case's entry words give the native manager its state (a second osCreatePiManager
 * returns at once; osPiStartDma serves a request only on a started manager); when the call started it, the export writes the manager record (the manager
 * thread 0x80037930 is never run natively: its record is not written) and the queues it made (export_made, the table above) */
#define DC_CREATE_PI_MANAGER 0x80008210u
#define DC_PI_MGR 0x8002C380u
#define DC_PI_THREAD 0x80037930u
#define DC_PI_ACCESS_ENABLED 0x8002C4A0u
#define DC_PI_RAW_START_DMA 0x8000DCD0u
#define DC_PI_E_RAW_START_DMA 0x8000DDA0u
static int dc_pi_started0, dc_pi_access_made0, dc_pi_access_restored;
static void pi_manager_prepare(const u32 *w, u32 n)
{
    NatPiView v;
    u32 x;
    int made_before;

    nat_hw_pi_view(&v);
    made_before = v.access_queue_made;
    nat_hw_pi_restore(entry_word(w, n, DC_PI_MGR, &x) ? x != 0 : v.started, entry_word(w, n, DC_PI_ACCESS_ENABLED, &x) ? x != 0 : v.access_queue_made);
    nat_hw_pi_view(&v);
    dc_pi_started0 = v.started;
    dc_pi_access_made0 = v.access_queue_made;
    /* an access queue the entry words say exists (__osPiAccessQueueEnabled) is made here, after prepare_made: it is the case's queue, not one the call made,
     * so export_made leaves its words as the case has them (a designed case's queue words need not be a queue's: the original's take and give of the lock
     * leave them as they were) */
    dc_pi_access_restored = v.access_queue_made && !made_before;
}
static void export_pi_manager(u8 *rdram)
{
    NatPiView v;

    nat_hw_pi_view(&v);
    if (v.access_queue_made && !dc_pi_access_made0) kput(rdram, DC_PI_ACCESS_ENABLED, 1);
    if (!v.started || dc_pi_started0) return;
    kput(rdram, DC_PI_MGR + 0x00, 1);
    kput(rdram, DC_PI_MGR + 0x04, DC_PI_THREAD);
    kput(rdram, DC_PI_MGR + 0x08, dc_kptr(v.cmd_queue));
    kput(rdram, DC_PI_MGR + 0x0C, dc_kptr(v.event_queue));
    kput(rdram, DC_PI_MGR + 0x10, dc_kptr(v.access_queue));
    kput(rdram, DC_PI_MGR + 0x14, DC_PI_RAW_START_DMA);
    kput(rdram, DC_PI_MGR + 0x18, DC_PI_E_RAW_START_DMA);
}

static void export_made(u8 *rdram)
{
    OSThread *th[64];
    OSMesgQueue *qs[128];
    int nt = nat_kernel_threads(th, 64), nq = nat_kernel_queues(qs, 128);
    u32 active = img_word(rdram, K_ACTIVEQUEUE);

    if (!dc_made_ready) return;          /* the round trip of the import (before the call is prepared) */
    for (int i = dc_made_q0; i < nq; i++) {
        const OSMesgQueue *q = qs[i];
        u32 buf, a = kq_addr(q, &buf);
        if (!a) continue;
        if (q == nat_host_lock_object(NAT_HL_SND) && !(dc_snd_lock_made0 == 0 && snd_lock_created != 0)) continue;     /* made by the getter, not by the call */
        if (q == kq_pi_access() && dc_pi_access_restored) continue;                                                   /* the case's own queue (pi_manager_prepare) */
        kput(rdram, a + 0x00, K_THREAD_TAIL);
        kput(rdram, a + 0x04, K_THREAD_TAIL);
        kput(rdram, a + 0x08, (u32)q->validCount);
        kput(rdram, a + 0x0C, (u32)q->first);
        kput(rdram, a + 0x10, (u32)q->msgCount);
        kput(rdram, a + 0x14, buf);
        for (int32_t m = 0; m < q->msgCount; m++) if (q->msg[m]) kput(rdram, buf + 4u * (u32)m, kmsg_word(q->msg[m]));     /* a slot a send wrote */
    }
    for (int i = dc_made_t0; i < nt; i++) {
        const OSThread *t = th[i];
        const DcKThread *k = NULL;
        DcKThread own;
        u32 a0 = 0;
        NatViView vv;
        for (unsigned j = 0; j < DC_NKTHREADS; j++) if (nat_thread(dc_kthreads[j].id) == t) k = &dc_kthreads[j];
        nat_hw_vi_view(&vv);
        if (!k && t == vv.thread) {             /* osCreateViManager: viMgrMain on __osViDevMgr, its stack below the manager's queue (kernel_image.c K_VI_THREAD) */
            own = (DcKThread){ 0, DC_VI_THREAD, DC_VI_MGR_MAIN, DC_VI_THREAD_STACK };
            k = &own;
            a0 = DC_VI_MGR;
        }
        if (!k && t == sched.thread) {          /* osCreateScheduler: __scMain on the scheduler record, the thread record embedded in it (+0xB0), on the boot stack */
            own = (DcKThread){ 0, DC_SCHED_THREAD, DC_SC_MAIN, DC_SCHED_STACK };
            k = &own;
            a0 = nat_map_n64(&sched);
        }
        if (!k) continue;
        u32 a = k->n64, sp = k->sp ? k->sp : heap_payload_origin(hw_ai_thread_stack) + 1024u;
        kput(rdram, a + 0x00, 0);
        kput(rdram, a + 0x04, (u32)t->priority);
        kput(rdram, a + 0x08, 0);
        kput(rdram, a + 0x0C, active);
        kput16(rdram, a + 0x10, t->state);
        kput16(rdram, a + 0x12, 0);
        kput(rdram, a + 0x14, (u32)t->id);
        kput(rdram, a + 0x18, 0);
        kput(rdram, a + 0x38, a0 >= 0x80000000u ? 0xFFFFFFFFu : 0); kput(rdram, a + 0x3C, a0);     /* a0: the argument (sign-extended), NULL for the threads of the table */
        kput(rdram, a + 0xF0, ((s32)sp >> 31) - (sp < 16u)); kput(rdram, a + 0xF4, sp - 16u);
        kput(rdram, a + 0x100, 0xFFFFFFFFu); kput(rdram, a + 0x104, 0x8000D298u);   /* ra: __osCleanupThread */
        kput(rdram, a + 0x118, 0xFF03u);
        kput(rdram, a + 0x11C, k->entry);
        kput(rdram, a + 0x128, 0x3Fu);
        kput(rdram, a + 0x12C, 0x01000800u);
        active = a;
    }
    kput(rdram, K_ACTIVEQUEUE, active);
    export_vi_manager(rdram);
    export_pi_manager(rdram);
    for (int i = 0; i < dc_nwaited; i++)      /* a waiting thread the call woke (or stopped): its state word, over the event's */
        if (dc_waited[i].t->state != dc_waited[i].state) {
            u8 *b = rdram + ((dc_waited[i].n64 + 0x10u) & 0x1FFFFFFFu);
            b[0] = (u8)(dc_waited[i].t->state >> 8); b[1] = (u8)dc_waited[i].t->state;
        }
    for (int k = 0; k < 2; k++) {               /* a custom VI mode the call built: OSViMode, 20 words */
        const OSViMode *m = &nat_vi.custom[k];
        if (!memcmp(m, &dc_vi_custom0[k], sizeof *m)) continue;
        const u32 w[20] = { m->type, m->ctrl, m->width, m->burst, m->v_sync, m->h_sync, m->leap, m->h_start, m->x_scale, m->v_current,
                            m->field[0].origin, m->field[0].y_scale, m->field[0].v_start, m->field[0].v_burst, m->field[0].v_intr,
                            m->field[1].origin, m->field[1].y_scale, m->field[1].v_start, m->field[1].v_burst, m->field[1].v_intr };
        for (int i = 0; i < 20; i++) kput(rdram, K_VI_CUSTOM_MODE + 0x50u * (u32)k + 4u * (u32)i, w[i]);
    }
    for (OSEvent e = 0; e < OS_NUM_EVENTS; e++) {
        OSMesgQueue *mq;
        OSMesg msg;
        nat_kernel_event(e, &mq, &msg);
        if (mq == dc_ev_mq0[e] && msg == dc_ev_msg0[e]) continue;
        kput(rdram, K_EVENT_TAB + 8u * e, mq ? kq_addr(mq, NULL) : 0);
        kput(rdram, K_EVENT_TAB + 8u * e + 4, kmsg_word(msg));
    }
}

/* The SI event queue is a host queue natively (nat_queue(NAT_Q_SI_EVENT)); the original's is the record at 0x80035458, and the Controller Pak's file system
 * record (OSPfs, paks[port] from byte 12: 0x8014403C for port 0) holds its address as the queue the pak library waits on (osPfsInitPak stores it). The host queue
 * is entered in the address map at that address (a pointer-only entry, one 24-byte record), so the import makes the word the host queue and the export makes
 * the host queue the word, as the game holds the pointer itself: the pak functions (track_process_main_port, ghost_note_create_port: osPfsFindFile,
 * pfs_ram_read) wait on the queue that pointer names. */
static void dc_heaps_import(const u8 *rdram);
static void dc_queue_addresses(void)
{
    static int done;
    if (done) return;
    done = 1;
    nat_foreign_add(0x80035458u, 24, nat_queue(NAT_Q_SI_EVENT), (u32)sizeof(OSMesgQueue), 24, (u32)sizeof(OSMesgQueue), "map");
}

static void dc_level_ctrl_import(const u8 *img);   /* below: the control words of the level objects */

/* ---- the frame outputs at their typed origins -------------------------------------------------------------------------------------------------
 * The game's display-list boundary gives the two frame blocks and the two vertex buffers fixed origins (native/nat_res_typed.c frame_outputs: the boot
 * segment's .bss places of the original, 0x800586D0 / 0x8006A090 for the blocks, 0x80161498 + 51200 * frame for the vertices), so gfx_address_of of a place in
 * them is that word and gfx_object_at of the word is the place. The import gives the case's words the same places: the blocks and buffers are entered in the
 * address map at those origins before the state is imported (so a cursor word, gfxp or gfx_frame.block, names its place in the block, not a token), as
 * element runs (the export does not copy their host bytes), and every word of them starts as the case's word, converted to its typed members
 * (dc_frame_words.h: the head's halfwords, bytes and matrix words, the commands, the vertices). This is the one place the frame outputs enter and leave the
 * state: the export writes each word the call changed, as its members make it, in the image's byte order (a word a callee's recorded effect wrote stays as
 * applied). */
#define DC_FRAME_BLOCK_A 0x800586D0u          /* nat_res_typed.c FRAME_BLOCK_ORIGIN_A */
#define DC_FRAME_BLOCK_B 0x8006A090u          /* FRAME_BLOCK_ORIGIN_B */
#define DC_VTX_BUFFER 0x80161498u             /* VTX_BUFFER_ORIGIN */
#define DC_FRAME_WORDS ((u32)sizeof(FrameDl) / 4u)
#define DC_VTX_WORDS (GFX3D_VTX_BYTES / 4u)
static const u32 dc_frame_origin[2] = { DC_FRAME_BLOCK_A, DC_FRAME_BLOCK_B };
static u32 dc_frame_entry[2][DC_FRAME_WORDS];
static u32 dc_vtx_entry[2][DC_VTX_WORDS];
static void dc_frame_outputs_import(const u8 *rdram)
{
    static int mapped;
    unsigned f, i;

    if (!mapped) {
        for (f = 0; f < 2; f++) {
            nat_foreign_add(dc_frame_origin[f], (u32)sizeof frame_dl[f], &frame_dl[f], (u32)sizeof frame_dl[f], 8, 8, "frame block");
            nat_foreign_add(DC_VTX_BUFFER + GFX3D_VTX_BYTES * f, GFX3D_VTX_BYTES, vtx_buffer[f], (u32)sizeof vtx_buffer[f], 16, (u32)sizeof(VtxRec), "vertex buffer");
        }
        mapped = 1;
    }
    for (f = 0; f < 2; f++) {
        for (i = 0; i < DC_FRAME_WORDS; i++) {
            dc_frame_entry[f][i] = img_word(rdram, dc_frame_origin[f] + 4 * i);
            dc_frame_word_set(&frame_dl[f], 4 * i, dc_frame_entry[f][i]);
        }
        for (i = 0; i < DC_VTX_WORDS; i++) {
            dc_vtx_entry[f][i] = img_word(rdram, DC_VTX_BUFFER + GFX3D_VTX_BYTES * f + 4 * i);
            dc_vtx_word_set(&vtx_buffer[f][i / 4], i % 4, dc_vtx_entry[f][i]);
        }
    }
}
static void dc_frame_outputs_export(u8 *rdram)
{
    unsigned f, i;

    for (f = 0; f < 2; f++) {
        for (i = 0; i < DC_FRAME_WORDS; i++) {
            u32 a = dc_frame_origin[f] + 4 * i;
            u32 w = dc_frame_word_get(&frame_dl[f], 4 * i);

            if (w != dc_frame_entry[f][i] && !was_patched(a)) img_put(rdram, a, w);
        }
        for (i = 0; i < DC_VTX_WORDS; i++) {
            u32 a = DC_VTX_BUFFER + GFX3D_VTX_BYTES * f + 4 * i;
            u32 w = dc_vtx_word_get(&vtx_buffer[f][i / 4], i % 4);

            if (w != dc_vtx_entry[f][i] && !was_patched(a)) img_put(rdram, a, w);
        }
    }
}

/* The RSP's copy of the task (nat_hw_rsp_task: osSpTaskLoad's record, the original's tmp_task at 0x80036790, sixteen words) is a platform object at a
 * fixed address: the import gives it the case's words, the export writes the words the call changed. */
#define DC_RSP_TASK 0x80036790u
#define DC_RSP_TASK_WORDS ((u32)sizeof(NatRspTask) / 4u)
static u32 dc_rsp_task_entry[DC_RSP_TASK_WORDS];
static void dc_rsp_task_import(const u8 *rdram)
{
    u32 *w = (u32 *)nat_hw_rsp_task();
    unsigned i;

    for (i = 0; i < DC_RSP_TASK_WORDS; i++)
        w[i] = dc_rsp_task_entry[i] = img_word(rdram, DC_RSP_TASK + 4 * i);
}
static void dc_rsp_task_export(u8 *rdram)
{
    const u32 *w = (const u32 *)nat_hw_rsp_task();
    unsigned i;

    for (i = 0; i < DC_RSP_TASK_WORDS; i++)
        if (w[i] != dc_rsp_task_entry[i] && !was_patched(DC_RSP_TASK + 4 * i)) img_put(rdram, DC_RSP_TASK + 4 * i, w[i]);
}

/* The decoder's output word of a code image (boot_spine.c inflate_rom_to: outptr, the overlay loads) is a place of the run nat_code_image_place makes for
 * the image; the original's word is the image's link address plus the offset. The run is entered in the address map at the image's range, pointer-only
 * (the image's bytes are no state), as the live view does (nat_live_view.c live_code_image): the export gives outptr back as that word. */
static void dc_code_image(const GcResEntry *image, void *places, u32 size) { nat_foreign_add(image->vram, size, places, size, 0, 0, "map"); }

/* the entry's .bss clear (nat_roots_clear_range): the image bytes of the range the roots do not hold are zero as well, in the copy the export writes over
 * (the attached state's residue, else the memory image) */
static void dc_bss_clear(u32 lo, u32 hi)
{
    u8 *img = nat_ser_attached ? nat_ser_snap : gc_rdram;
    if (lo >= hi || PHYS(hi) > RDRAM_MAX) return;
    nat_obj_free_range(lo, hi - lo);            /* the records the import made there (the scheduler's clients on the thread stacks) stop being state */
    if (img) memset(img + PHYS(lo), 0, hi - lo);
}
void dc_native_import(const u8 *rdram, const u8 *scratch)
{
    nat_bss_clear_hook = dc_bss_clear;
    static int rdp_size_mapped;
    if (!rdp_size_mapped) {      /* the RDP output size record of the graphics tasks (OSScTask.rdp_size): a platform object at 0x80084A50, both ways */
        nat_foreign_add(DC_RDP_SIZE, (u32)sizeof(OSScSize), (void *)frame_task_rdp_size_object(), (u32)sizeof(OSScSize), (u32)sizeof(OSScSize), (u32)sizeof(OSScSize), "rdp size");
        rdp_size_mapped = 1;
    }
    dc_queue_addresses();
    dc_vi_ctx_snapped = 0;
    dc_timers_made = 0;
    dc_nframe_msg = 0;
    dc_locks_unshape();
    npatched = 0;
    g_np = 0;
    dc_made_ready = 0;
    dc_frame_outputs_import(rdram);
    dc_rsp_task_import(rdram);
    if (nat_code_image_hook == NULL) nat_code_image_hook = dc_code_image;
    nat_import(rdram);
    dc_heaps_import(rdram);
    dc_level_ctrl_import(rdram);
    nat_scratch_import(scratch);
    snd_queue_import(rdram);
}

static void put_unhomed(u32 phys, u8 val, void *ud) { ((u8 *)ud)[phys] = val; }

/* The display request (nat_frame_request) that frame_submit_and_poll_inputs posts to the frame request queue: the original's record lies in that function's
 * stack frame (sp - 0x28 at its entry), and the queue slot a post fills holds that stack address. `frame_request_below_HEX` in the function's dc-objects list
 * names how far below the case's stack pointer at entry the record lies (28 for a call of frame_submit_and_poll_inputs itself, more for a caller whose ROM
 * frame lies between: C0 under pak_error_box's 0x98-byte frame, 80 under bsp_game_loop's 0x58, 30 under playgame_state_change's 8: the reference's
 * frames, PP_FRAME / PP_FRAME_ROM of c6757b7a); the export registers the record there, so a slot the call filled exports that address. */
static u32 g_frame_request_below;

static void frame_request_place(const char *objects)
{
    const char *p = objects ? strstr(objects, "frame_request_below_") : NULL;

    g_frame_request_below = p ? (u32)strtoul(p + strlen("frame_request_below_"), NULL, 16) : 0;
}

static void cont_pads_export(u8 *rdram, u8 *scratch);
void dc_native_export(u8 *rdram, u8 *scratch)
{
    cont_pads_export(rdram, scratch);
    if (g_frame_request_below) {
        NatFrameMsg *m = nat_frame_request();

        nat_foreign_remove(m);
        nat_foreign_add(pp_sp_n64() - g_frame_request_below, (u32)sizeof *m, m, (u32)sizeof *m, 0, 0, "display request (the original's record in frame_submit_and_poll_inputs's frame)");
    }
    for (unsigned i = 0; i < g_np; i++) {
        u32 p = g_pw[i] & 0x1FFFFFFFu;
        if (p + 4 <= 0x800000u) {                     /* RDRAM (the frame words above it are no state) */
            rdram[p] = (u8)(g_pv[i] >> 24); rdram[p + 1] = (u8)(g_pv[i] >> 16); rdram[p + 2] = (u8)(g_pv[i] >> 8); rdram[p + 3] = (u8)g_pv[i];
        }
    }
    if (nat_is_attached()) nat_residue_flush();  /* the stores through a residue view (resource bytes of the live view: dc_res_window) reach the words' holders */
    nat_export(rdram);
    nat_each_unhomed(put_unhomed, rdram);       /* the bytes of an answered callee's effect that the model has no member for (padding) */
    nat_export_foreign(rdram);                  /* the byte-holding foreign runs (a byte
                                                 * resource the call loaded, whose bytes the loader's sink left as unhomed bytes before the run became their home): after the
                                                 * unhomed bytes, which are older than the run's own stores */
    dc_frame_outputs_export(rdram);
    dc_rsp_task_export(rdram);
    nat_scratch_export(scratch);
    snd_queue_export(rdram);
    for (unsigned i = 0; i < npatched; i++) {
        u32 slots = img_word(rdram, SNDQ_SLOTS) & 0x1FFFFFFFu;

        /* the sound command queue is the host queue's: its export above holds what the native code posted after the callee's words were applied */
        if ((patched[i] >= (SNDQ_BASE & 0x1FFFFFFFu) && patched[i] < (SNDQ_BASE & 0x1FFFFFFFu) + 24) || (patched[i] >= slots && patched[i] < slots + 128 * 4)) continue;
        img_put(rdram, patched[i], nat_peek_u32(0x80000000u | patched[i]));
    }

    for (unsigned i = 0; i < DC_NLOCKS; i++) {
        DcLock *l = &dc_locks[i];
        OSMesgQueue *q;

        if (!l->snap) continue;
        q = l->get();
        if (q->validCount != l->valid) dc_img_wr32(rdram, l->n64 + 8, (u32)q->validCount);
        if (q->first != l->first) dc_img_wr32(rdram, l->n64 + 0xC, (u32)q->first);
        /* the waiting-thread lists, when the call changed them (osCreateMesgQueue of a queue a thread waited on: empty, the original's __osThreadTail) */
        {   /* an empty list is __osThreadTail; a queue in its zero state (a reset's .bss clear: no slots) holds 0 */
            u32 empty = q->msgCount == 0 && q->msg == NULL ? 0 : K_THREAD_TAIL;
            if (q->mtqueue != l->mt) dc_img_wr32(rdram, l->n64 + 0x0, q->mtqueue ? dc_platform_n64(q->mtqueue) : empty);
            if (q->fullqueue != l->full) dc_img_wr32(rdram, l->n64 + 0x4, q->fullqueue ? dc_platform_n64(q->fullqueue) : empty);
        }
        for (s32 m = 0; l->buf && m < q->msgCount && m < 8; m++)
            if (q->msg[m] != l->slot[m]) dc_img_wr32(rdram, l->at + 4u * (u32)m, word_of_msg(q->msg[m]));
    }
    export_kernel(rdram);
    export_timers(rdram);
    export_made(rdram);
    if (dc_made_ready) { pif_export(rdram); pfs_export(rdram); }
    if (dc_made_ready) vi_clock_export(rdram);
}

/* a word of an original queue record whose queue is a host queue natively (the table of export_made): an answered callee or another thread of the recording
 * (a switch event: the SI event the controller read waits for) posted to it or took from it, so the host queue follows: validCount, first, a slot (the sound
 * command queue has its own loader, snd_queue_load) */
extern OSMesgQueue *nat_switch_queue;      /* nat_platform.c */
/* __osContPifRam (0x80037AA0, 64 bytes) is the native PIF block of boot_libultra.c (s_pif, bl_pif_block): the controller packets are big-endian bytes in
 * both. The case's entry words are its bytes at the call (dc_native_prepare), a word another thread wrote (the SI DMA of the PIF's answer, a switch event)
 * goes into it, and the export writes the bytes the native code changed. */
#define DC_PIF_RAM 0x80037AA0u
static u8 dc_pif0[64];
static void pif_patch(u32 phys, u32 v)
{
    u32 a = DC_PIF_RAM & 0x1FFFFFFFu;
    if (phys < a || phys >= a + 64 || (phys & 3)) return;
    u8 *b = (u8 *)bl_pif_block() + (phys - a);
    b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v;
}
/* a read of PIF RAM: the PIF's answer is what the recording says the block held after it. A recording with SI answer events (zz_si_answers.patch) has the
 * block of every read; without them, mostly that is a switch event's words (the SI DMA completed while
 * the thread waited), applied at the wait; when the recorder kept the answer as words of the running callee itself (osContStartReadData after a query, the
 * first read of a session: the command packed, the SI DMA written and read inside the call, 0x80037AA4.. = 00000000 recorded), those words are the answer
 * here (only then: a call whose switch events bring PIF words, a Controller Pak access of many transactions, gets each answer at its wait). The block is the native one (bl_pif_block), so the words go into it as pif_patch puts event words. The PIF clears its status byte (byte 63, which
 * the pack sets to 1) at every run, as boot_os.c pif_run does: a word the recording does not hold as changed (0x80037ADC 0 -> 1 -> 0 inside the call). */
const u32 *dc_si_recorded_read(u32 *n, u32 lo, u32 hi);     /* dc_main.c */
static u32 si_block_n64(const u8 *block);
static int dc_si_read_keep(u8 *block)
{
    u32 n, b64, v;
    const u32 *w;
    if (dc_si_answer(block)) return 1;          /* the recorded block of this read (an SI answer event: the Controller Pak's pages, the controllers) */
    /* __osSiRawStartDma (OS_READ) itself under test: the PIF's answer is the block the call left, its exit words (the PIF RAM it copies is hardware state no word
     * of the case holds; the command block went to the PIF in an earlier call) */
    if (dc_case_running_function() == 0x8000E4B0u && (b64 = si_block_n64(block)) != 0) {
        for (u32 o = 0; o < 64; o += 4)
            if (dc_case_exit_word(b64 + o, &v)) { block[o] = (u8)(v >> 24); block[o + 1] = (u8)(v >> 16); block[o + 2] = (u8)(v >> 8); block[o + 3] = (u8)v; }
        return 1;
    }
    w = dc_real_callee_words(&n, DC_PIF_RAM & 0x1FFFFFFFu, (DC_PIF_RAM & 0x1FFFFFFFu) + 64);
    if (!w) w = dc_si_recorded_read(&n, DC_PIF_RAM & 0x1FFFFFFFu, (DC_PIF_RAM & 0x1FFFFFFFu) + 64);
    for (u32 i = 0; i < n; i++) pif_patch(w[2 * i], w[2 * i + 1]);
    block[63] = 0;
    return 1;
}
static void pif_prepare(const u32 *w, u32 n)
{
    u32 v;
    boot_os_si_read_hook = dc_si_read_keep;
    for (u32 o = 0; o < 64; o += 4) if (entry_word(w, n, DC_PIF_RAM + o, &v)) pif_patch((DC_PIF_RAM + o) & 0x1FFFFFFFu, v);
    memcpy(dc_pif0, bl_pif_block(), 64);
}
static void pif_export(u8 *rdram)
{
    const u8 *b = bl_pif_block();
    for (u32 o = 0; o < 64; o += 4)
        if (memcmp(b + o, dc_pif0 + o, 4)) kput(rdram, DC_PIF_RAM + o, (u32)b[o] << 24 | (u32)b[o + 1] << 16 | (u32)b[o + 2] << 8 | b[o + 3]);
}
/* osViClock (0x8002C368, the VI clock osInitialize sets by the TV standard) is the platform variable nat_vi_clock natively, outside the model: the case's
 * entry word sets it (osAiSetFrequency divides it by the requested rate), and the export writes it back when the call changed it */
#define DC_VI_CLOCK 0x8002C368u
static int32_t dc_vi_clock0;

/* The video manager's two contexts (libultra __OSViContext, 0x30 bytes each from DC_VI_CONTEXT: state u16, retrace count u16, frame buffer, mode, control,
 * queue, message) and the current / pending context words (__osViCurr, __osViNext): the fields the case holds are the native contexts' (osViGetCurrentFramebuffer
 * and osViGetNextFramebuffer read the frame buffers), the others keep the native values */
static void vi_contexts_snap(void);
static void vi_contexts_prepare(const u32 *w, u32 n)
{
    NatViView v;
    u32 c, x;

    nat_hw_vi_view(&v);
    if (entry_word(w, n, DC_VI_CURR, &c) && (c == DC_VI_CONTEXT || c == DC_VI_CONTEXT + 0x30u))
        nat_hw_vi_current_restore(c == DC_VI_CONTEXT + 0x30u);
    else if (entry_word(w, n, DC_VI_CURR + 4u, &c) && (c == DC_VI_CONTEXT || c == DC_VI_CONTEXT + 0x30u))
        nat_hw_vi_current_restore(c == DC_VI_CONTEXT);  /* only __osViNext read (osViSwapBuffer, osViSetMode, osViBlack): the current context is the other one */
    for (int k = 0; k < 2; k++) {
        u16 state, retrace_count;
        u32 framep, control, a = DC_VI_CONTEXT + 0x30u * (u32)k;
        const OSViMode *modep;
        OSMesgQueue *msgq;
        OSMesg msg;

        nat_hw_vi_context(v.context[k], &state, &retrace_count, &framep, &modep, &control, &msgq, &msg);
        if (entry_word(w, n, a, &x)) { state = (u16)(x >> 16); retrace_count = (u16)x; }
        if (entry_word(w, n, a + 4u, &x)) framep = x;
        if (entry_word(w, n, a + 8u, &x)) {     /* the mode: a custom mode buffer of bv_mode_build, or an element of the libultra mode table (vi_mode_table) */
            if (x == K_VI_CUSTOM_MODE || x == K_VI_CUSTOM_MODE + 0x50u) modep = &nat_vi.custom[(x - K_VI_CUSTOM_MODE) / 0x50u];
            else if (x != 0 && !nat_is_token(nat_map_host(x))) modep = (const OSViMode *)nat_map_host(x);
        }
        if (entry_word(w, n, a + 0xCu, &x)) control = x;
        nat_hw_vi_context_restore(k, state, retrace_count, framep, modep, control);
    }
    vi_contexts_snap();
}
/* osClockRate (0x8002C360, u64) is the platform variable nat_os_clock_rate natively, as osViClock: the case's entry words set it, the export writes the
 * words the call changed. osInitialize is the one writer (nat_hw.c: the rate * 3 / 4); when it ran, the export also writes the original's image of what it
 * set up that has no native object: __osFinalrom (0x800367D0) = 1 and the jump to __osExceptionPreamble (0x8000C990: lui k0, 0x8001; addiu k0, k0, -0x3670;
 * jr k0) at the four exception vectors 0x80000000 / 0x80 / 0x100 / 0x180, which nothing on the host executes */
#define DC_OS_CLOCK_RATE 0x8002C360u
#define DC_OS_FINALROM 0x800367D0u
static uint64_t dc_os_clock_rate0;
static void vi_clock_prepare(const u32 *w, u32 n)
{
    u32 v, hi = (u32)(nat_os_clock_rate >> 32), lo = (u32)nat_os_clock_rate;
    if (entry_word(w, n, DC_VI_CLOCK, &v)) nat_vi_clock = (int32_t)v;
    dc_vi_clock0 = nat_vi_clock;
    if (entry_word(w, n, DC_OS_CLOCK_RATE, &v)) hi = v;
    if (entry_word(w, n, DC_OS_CLOCK_RATE + 4u, &v)) lo = v;
    nat_os_clock_rate = (uint64_t)hi << 32 | lo;
    dc_os_clock_rate0 = nat_os_clock_rate;
}
static void vi_clock_export(u8 *rdram)
{
    static const u32 preamble_jump[3] = { 0x3C1A8001u, 0x275AC990u, 0x03400008u };
    if (nat_vi_clock != dc_vi_clock0) kput(rdram, DC_VI_CLOCK, (u32)nat_vi_clock);
    if (nat_os_clock_rate == dc_os_clock_rate0) return;
    if ((nat_os_clock_rate >> 32) != (dc_os_clock_rate0 >> 32)) kput(rdram, DC_OS_CLOCK_RATE, (u32)(nat_os_clock_rate >> 32));
    if ((u32)nat_os_clock_rate != (u32)dc_os_clock_rate0) kput(rdram, DC_OS_CLOCK_RATE + 4u, (u32)nat_os_clock_rate);
    kput(rdram, DC_OS_FINALROM, 1);
    for (u32 vec = 0; vec < 4; vec++)
        for (u32 i = 0; i < 3; i++) kput(rdram, 0x80000000u + 0x80u * vec + 4u * i, preamble_jump[i]);
}
/* The Controller Pak library's state (boot_pfs.c) is static native state of the library, the original's lies in the image: __osPfsPifRam (0x80037F60, the 64-byte
 * PIF block of the pak commands), __osMotorPifBuf (0x80037B30, one 64-byte block per channel), __osPfsLastChannel (0x8003C4C0, s32), the inode cache
 * __osPfsInodeCache (0x80037CB0, 128 big-endian halfwords) with its channel (0x8003C4D0, s32) and bank (0x8003C4D4, u8). As the controller block (pif_*): the
 * case's entry words are the state at the call, a word an answered callee or another thread wrote goes into it, and the export writes the words the native
 * code changed. */
struct PfsInode;
uint8_t *boot_pfs_pif_block(void);
uint8_t *boot_pfs_motor_block(int32_t channel);
int32_t *boot_pfs_last_channel(void);
struct PfsInode *boot_pfs_icache_inode(void);
int32_t *boot_pfs_icache_channel(void);
uint8_t *boot_pfs_icache_bank(void);
enum { PFS_BYTES, PFS_HALVES, PFS_WORD, PFS_TOPBYTE };
typedef struct { u32 n64, size; int kind; } DcPfsRange;
static const DcPfsRange dc_pfs_ranges[] = {
    { 0x80037F60u, 64, PFS_BYTES }, { 0x80037B30u, 64, PFS_BYTES }, { 0x80037B70u, 64, PFS_BYTES }, { 0x80037BB0u, 64, PFS_BYTES }, { 0x80037BF0u, 64, PFS_BYTES },
    { 0x8003C4C0u, 4, PFS_WORD }, { 0x80037CB0u, 256, PFS_HALVES }, { 0x8003C4D0u, 4, PFS_WORD }, { 0x8003C4D4u, 4, PFS_TOPBYTE },
};
#define DC_NPFS (sizeof dc_pfs_ranges / sizeof dc_pfs_ranges[0])
static void *pfs_host(unsigned i)
{
    switch (i) {
    case 0: return boot_pfs_pif_block();
    case 1: case 2: case 3: case 4: return boot_pfs_motor_block((int32_t)i - 1);
    case 5: return boot_pfs_last_channel();
    case 6: return boot_pfs_icache_inode();
    case 7: return boot_pfs_icache_channel();
    default: return boot_pfs_icache_bank();
    }
}
/* the original's address of a native PIF block (the controllers' block of boot_libultra.c, the Controller Pak's and the motors' of boot_pfs.c), 0 for any other */
static u32 si_block_n64(const u8 *block)
{
    if (block == bl_pif_block()) return DC_PIF_RAM;
    for (unsigned i = 0; i < 5; i++) if (block == (const u8 *)pfs_host(i)) return dc_pfs_ranges[i].n64;
    return 0;
}
static const u32 *dc_case_w;      /* the words of the case being imported (dc_native_complete) */
static u32 dc_case_n;
/* osContGetReadData's pads (OSContPad[4] at bsp_read_pads, 6 bytes each in the original: button u16, stick x, stick y, errno, a pad byte) in the caller's frame (bsp_read_pads
 * keeps them on its stack): the host records are made from the case's entry bytes there, the export writes the bytes of the records the call changed */
#define DC_CONT_GET_READ_DATA 0x80009854u
#define DC_PAD_BYTES 6u
#define DC_NPADS 256u                   /* as many as maxcont (a u8) can name: the loop runs to it */
static OSContPad dc_pads[DC_NPADS], dc_pads0[DC_NPADS];
static u32 dc_pads_n64;
static u8 frame_byte(u32 n64)
{
    u32 v = 0;
    (void)entry_word(dc_case_w, dc_case_n, n64 & ~3u, &v);
    return (u8)(v >> (24 - 8 * (n64 & 3u)));
}
static void *cont_pads_arg(u32 n64)
{
    for (u32 i = 0; i < DC_NPADS; i++) {
        u32 a = n64 + DC_PAD_BYTES * i;
        dc_pads[i].button = (u16)(frame_byte(a) << 8 | frame_byte(a + 1));
        dc_pads[i].stick_x = (s8)frame_byte(a + 2);
        dc_pads[i].stick_y = (s8)frame_byte(a + 3);
        dc_pads[i].errnum = frame_byte(a + 4);
    }
    memcpy(dc_pads0, dc_pads, sizeof dc_pads);
    dc_pads_n64 = n64;
    return dc_pads;
}
static void frame_put_byte(u8 *rdram, u8 *scratch, u32 n64, u8 v)
{
    u32 phys = n64 & 0x1FFFFFFFu;
    if (phys >= GC_RDRAM_SIZE + PP_SCRATCH_SIZE) return;
    *(phys < GC_RDRAM_SIZE ? rdram + phys : scratch + (phys - GC_RDRAM_SIZE)) = v;
}
static void cont_pads_export(u8 *rdram, u8 *scratch)
{
    if (!dc_pads_n64) return;
    for (u32 i = 0; i < DC_NPADS; i++) {
        u32 a = dc_pads_n64 + DC_PAD_BYTES * i;
        if (!memcmp(&dc_pads[i], &dc_pads0[i], sizeof dc_pads[i])) continue;
        frame_put_byte(rdram, scratch, a, (u8)(dc_pads[i].button >> 8));
        frame_put_byte(rdram, scratch, a + 1, (u8)dc_pads[i].button);
        frame_put_byte(rdram, scratch, a + 2, (u8)dc_pads[i].stick_x);
        frame_put_byte(rdram, scratch, a + 3, (u8)dc_pads[i].stick_y);
        frame_put_byte(rdram, scratch, a + 4, dc_pads[i].errnum);
    }
    dc_pads_n64 = 0;
}
/* a `void *` argument that names one of those blocks (__osSiRawStartDma's buffer): the native block, as the libraries pass it; osContGetReadData's pads */
void *dc_native_platform_block(u32 n64)
{
    if (dc_case_running_function() == DC_CONT_GET_READ_DATA && dc_case_w != NULL) return cont_pads_arg(n64);
    if ((n64 | 0x80000000u) == DC_PIF_RAM) return (void *)bl_pif_block();
    if (dc_case_running_function() == DC_CREATE_PI_MANAGER && (n64 | 0x80000000u) == DC_PI_CMD_QUEUE) return &dc_pi_cmd_queue;
    if (dc_case_running_function() == DC_CREATE_PI_MANAGER && (n64 | 0x80000000u) == DC_PI_CMD_SLOTS) return dc_pi_cmd_slots;
    for (unsigned i = 0; i < 5; i++) if ((n64 | 0x80000000u) == dc_pfs_ranges[i].n64) return pfs_host(i);
    return NULL;
}
/* word `off` of range i as the original holds it */
static u32 pfs_get(unsigned i, u32 off)
{
    const DcPfsRange *r = &dc_pfs_ranges[i];
    const u8 *h = (const u8 *)pfs_host(i);
    switch (r->kind) {
    case PFS_BYTES: return (u32)h[off] << 24 | (u32)h[off + 1] << 16 | (u32)h[off + 2] << 8 | h[off + 3];
    case PFS_HALVES: { const u16 *p = (const u16 *)h + off / 2; return (u32)p[0] << 16 | p[1]; }
    case PFS_WORD: return (u32)*(const int32_t *)h;
    default: return (u32)*h << 24;
    }
}
static void pfs_put(unsigned i, u32 off, u32 v)
{
    const DcPfsRange *r = &dc_pfs_ranges[i];
    u8 *h = (u8 *)pfs_host(i);
    switch (r->kind) {
    case PFS_BYTES: h[off] = (u8)(v >> 24); h[off + 1] = (u8)(v >> 16); h[off + 2] = (u8)(v >> 8); h[off + 3] = (u8)v; break;
    case PFS_HALVES: { u16 *p = (u16 *)h + off / 2; p[0] = (u16)(v >> 16); p[1] = (u16)v; break; }
    case PFS_WORD: *(int32_t *)h = (int32_t)v; break;
    default: *h = (u8)(v >> 24); break;
    }
}
static u32 dc_pfs0[DC_NPFS][64];
static void pfs_patch(u32 phys, u32 v)
{
    for (unsigned i = 0; i < DC_NPFS; i++) {
        u32 a = dc_pfs_ranges[i].n64 & 0x1FFFFFFFu;
        if (phys >= a && phys < a + dc_pfs_ranges[i].size && !(phys & 3)) pfs_put(i, phys - a, v);
    }
}
static void pfs_prepare(const u32 *w, u32 n)
{
    u32 v;
    for (unsigned i = 0; i < DC_NPFS; i++)
        for (u32 o = 0; o < dc_pfs_ranges[i].size; o += 4) {
            if (entry_word(w, n, dc_pfs_ranges[i].n64 + o, &v)) pfs_put(i, o, v);
            dc_pfs0[i][o / 4] = pfs_get(i, o);
        }
}
static void pfs_export(u8 *rdram)
{
    for (unsigned i = 0; i < DC_NPFS; i++)
        for (u32 o = 0; o < dc_pfs_ranges[i].size; o += 4)
            if (pfs_get(i, o) != dc_pfs0[i][o / 4]) kput(rdram, dc_pfs_ranges[i].n64 + o, pfs_get(i, o));
}
static void kqueue_patch(u32 phys, u32 v)
{
    for (unsigned i = 0; i < DC_NKQUEUES; i++) {
        const DcKQueueAt *k = &dc_kqueues[i];
        if (k->n64 == SNDQ_BASE) continue;
        OSMesgQueue *q = k->get();
        u32 a = k->n64 & 0x1FFFFFFFu, b = k->buf & 0x1FFFFFFFu;
        if (!q || q->msgCount <= 0) continue;
        if (phys == a + 8) q->validCount = (s32)v;
        else if (phys == a + 0xC && q == nat_switch_queue && q->validCount == 0 && (s32)v != q->first)
            q->validCount = ((s32)v - q->first + q->msgCount) % q->msgCount;     /* the queue the call waits on: what was posted the call takes (its receive moved first) */
        else if (phys == a + 0xC) q->first = (s32)v;
        else if (phys >= b && phys < b + 4u * (u32)q->msgCount && !((phys - b) & 3)) q->msg[(phys - b) / 4] = kmsg_of_word(q, v);
    }
}

static int dc_in_heap_arena(u32 phys);    /* below: the heaps of the case */
static void dc_heap_words_patched(void);
/* A patch that writes a bank's first-record word (another thread's resource load, a switch event of the case): the bank's records end with its count, as
 * dc_ptr_roots_bounds bounds the banks of the import. Without the bound the typed pointer's array ran over the whole resource block (a car model's OBHD
 * records over its display lists and vertices), and the level pointers the same patch brings in landed inside those records. */
static u32 dc_member_origin(const void *member);
static void dc_patched_bank_bounds(const u32 *phys, const u32 *val, int n)
{
    static const struct { const void *member; size_t bank_size; unsigned nbanks; u32 stride, max; } banks[] = {
        { &texture_tabs[0].first, sizeof texture_tabs[0], sizeof texture_tabs / sizeof texture_tabs[0], 36u, 8192u },
        { &palette_tabs[0].pal, sizeof palette_tabs[0], sizeof palette_tabs / sizeof palette_tabs[0], 24u, 8192u },
        { &model_tabs[0].ptr, sizeof model_tabs[0], sizeof model_tabs / sizeof model_tabs[0], 88u, 4096u },
    };

    for (unsigned b = 0; b < sizeof banks / sizeof banks[0]; b++)
        for (unsigned slot = 0; slot < banks[b].nbanks; slot++) {
            u32 at = dc_member_origin((const u8 *)banks[b].member + slot * banks[b].bank_size) & 0x1FFFFFFFu, first = 0, count = 0;
            int has_first = 0, has_count = 0;

            if (at == 0) continue;
            for (int i = 0; i < n; i++) {
                if ((phys[i] & 0x1FFFFFFFu) == at) { first = val[i]; has_first = 1; }
                if ((phys[i] & 0x1FFFFFFFu) == at + 4u) { count = val[i]; has_count = 1; }
            }
            if (!has_first || first == 0) continue;
            if (!has_count) count = nat_peek_u32(0x80000000u | (at + 4u));
            if (count != 0 && count <= banks[b].max) nat_ser_array_end_insert(first + count * banks[b].stride);
            nat_ser_array_end_insert(first);
        }
}

void dc_native_patch(const u32 *phys, const u32 *val, int n)
{
    int queue = 0;
    u32 slots;

    for (int i = 0; i < n; i++) { kqueue_patch(phys[i] & 0x1FFFFFFFu, val[i]); pif_patch(phys[i] & 0x1FFFFFFFu, val[i]); pfs_patch(phys[i] & 0x1FFFFFFFu, val[i]); }

    for (int i = 0; i < n; i++) {
        if (g_np == g_cap) {
            g_cap = g_cap ? g_cap * 2 : 1024;
            g_pw = (u32 *)realloc(g_pw, g_cap * sizeof *g_pw); g_pv = (u32 *)realloc(g_pv, g_cap * sizeof *g_pv);
        }
        g_pw[g_np] = phys[i]; g_pv[g_np] = val[i]; g_np++;
    }

    for (int i = 0; i < n; i++)
        if ((phys[i] & 0x1FFFFFFFu) < 0x800000u && npatched < PATCHED_MAX) patched[npatched++] = phys[i] & 0x1FFFFFFFu;
    dc_patched_bank_bounds(phys, val, n);
    nat_patch_words(phys, val, n);
    for (int i = 0; i < n; i++)
        if (dc_in_heap_arena(phys[i])) { dc_heap_words_patched(); break; }   /* a header word: the Block records of the places it names */
    slots = nat_peek_u32(SNDQ_SLOTS) & 0x1FFFFFFFu;
    for (int i = 0; i < n; i++)         /* a callee that posted to the sound command queue: the host queue follows the words */
        if ((phys[i] >= (SNDQ_BASE & 0x1FFFFFFFu) && phys[i] < (SNDQ_BASE & 0x1FFFFFFFu) + 24) || (phys[i] >= slots && phys[i] < slots + 128 * 4)) queue = 1;
    if (queue) snd_queue_load(rd_state, NULL);
}
void *dc_native_host(u32 n64) { return nat_map_host(n64); }   /* the host pointer of a record address (an answered callee that returns a pointer, dc-answer-ptr) */
void *dc_native_bytes(u32 n64) { return (void *)nat_bytes_view(n64, 0x100u); }   /* the byte view of the 256 bytes at a record address (dc-answer-bytes: a curve; the view claims its bytes, so it stays short of the state's members) */
void *dc_native_result_ptr(u32 n64) { return nat_map_host(n64); }
int dc_case_exit_word(u32 n64, u32 *val);

void *dc_native_ptr(u32 n64) { return n64 != 0 ? nat_map_host(n64) : NULL; }

u64 dc_native_answer_ptr(const char *type, u32 w)
{
    if (w == 0) return 0;
    if (w == 0xFFFFFFFFu) return (u64)(uintptr_t)NAT_PTR_NONE;
    for (s32 sid = 0; sid < (s32)nat_nstructs; sid++)
        if (!strcmp(nat_structs[sid].name, type))
            return (u64)(uintptr_t)(nat_structs[sid].heap_size ? nat_obj_at(sid, w) : nat_map_host(w));
    return w;
}
void dc_native_poke_local(u32 n64, u32 val) { u32 *p = (u32 *)nat_foreign_host(n64); if (p) *p = val; }

/* ---- the heap objects of the touched state ------------------------------------------------------------------------------------------------
 * `dc-objects: NAME, ROOT.MEMBER, ...` in tools/native/dc_headers.tsv (diffcheck --objects): the pointer variables (NAME) and pointer members (ROOT.MEMBER)
 * of the global state that the function reads through typed pointers while the import left tokens or member pointers behind (a record type no global
 * block is made of: the loaders' arrays, heap blocks). When the recorded call touched the pointer's word, the object it names is made (nat_obj_at: the
 * record at the word's address, its typed pointers too). Not done for every pointer: a function that makes its objects itself (nat_voice.h) sees the
 * spans of the objects made here overlap its own. */
extern const DcPtrRoot dc_ptr_roots[] __attribute__((weak));
extern const unsigned dc_nptr_roots __attribute__((weak));

/* the words of the typed pointer variables bound the record arrays the import guesses (native_ser.c array_bounds_build) */
static u32 dc_img_be32(const u8 *img, u32 n64) { const u8 *b = img + (n64 & 0x1FFFFFFFu); return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static u32 dc_member_origin(const void *member) { u32 w; return nat_root_origin(member, &w) ? w : 0; }
static void dc_ptr_roots_bounds(const u8 *img)
{
    /* the record arrays of the texture, palette and model banks (NlTexture, NlPalette, NlModel: texture_tabs / palette_tabs / model_tabs) end with the bank's
     * count of records, none runs over the first record of another bank (a bank whose count word is 0 or not in the case is bounded by the next bank's
     * records), and none runs over the font block text.bank names (the loader's font records, nat_font.c): a bank or a glyph page texture whose block header the case does not hold is bounded by them */
    for (unsigned slot = 0; slot < sizeof texture_tabs / sizeof texture_tabs[0]; slot++) {
        u32 at = dc_member_origin(&texture_tabs[slot].first), first, count;
        if (at == 0) continue;
        first = dc_img_be32(img, at);
        count = dc_img_be32(img, at + 4u);
        if (first != 0 && count != 0 && count <= 8192u) nat_ser_array_end_add(first + count * 36u);
        if (first != 0) nat_ser_array_end_add(first);      /* a bank's first record: the records of a bank before it do not run over it */
    }
    for (unsigned slot = 0; slot < sizeof palette_tabs / sizeof palette_tabs[0]; slot++) {     /* the palette banks: 24-byte records */
        u32 at = dc_member_origin(&palette_tabs[slot].pal), first, count;
        if (at == 0) continue;
        first = dc_img_be32(img, at);
        count = dc_img_be32(img, at + 4u);
        if (first != 0 && count != 0 && count <= 8192u) nat_ser_array_end_add(first + count * 24u);
        if (first != 0) nat_ser_array_end_add(first);      /* a bank's first record: the records of a bank before it do not run over it */
    }
    for (unsigned slot = 0; slot < sizeof model_tabs / sizeof model_tabs[0]; slot++) {     /* the model banks: 88-byte records */
        u32 at = dc_member_origin(&model_tabs[slot].ptr), first, count;
        if (at == 0) continue;
        first = dc_img_be32(img, at);
        count = dc_img_be32(img, at + 4u);
        if (first != 0 && count != 0 && count <= 4096u) nat_ser_array_end_add(first + count * 88u);
        if (first != 0) nat_ser_array_end_add(first);      /* a bank's first record: the records of a bank before it do not run over it */
    }
    {
        u32 at = dc_member_origin(&text.bank);
        if (at != 0) nat_ser_array_end_add(dc_img_be32(img, at));
    }
    {
        /* the loaded road block (road_tables_init: the header, then the segments, the collision grid, the polygons, the vertices, the moving collision
         * items and the index lists back to back) is loader bytes, no record array runs into it: a texture bank whose count word is not in the case ran its
         * guessed records over the grid of a battle arena, so the grid's halfwords were read from host-order words (race_frame_update, cov__ft_arenas_battle) */
        const void *road_places[] = { &chase_cam_target, &g_segs.table_addr, &g_grid_base, &g_polys, &g_verts, &movcoll_items, &g_vidx, &g_polylists };
        for (unsigned k = 0; k < sizeof road_places / sizeof road_places[0]; k++) {
            u32 at = dc_member_origin(road_places[k]);
            u32 w = at != 0 ? dc_img_be32(img, at) : 0;
            if (w >= 0x80000000u && w < 0x80800000u) nat_ser_array_end_add(w);
        }
    }
    {   /* the request array of the running DMA list (pi_list.requests, 12-byte PiRequest records) ends after the list's count of requests, and no record array
         * runs over a request's destination buffer (the sample cache lines the requests fill lie in the block after the request work area) */
        u32 at = dc_member_origin(&pi_list.requests), list = dc_member_origin(&pi_list.active);
        if (at != 0 && list != 0) {
            u32 first = dc_img_be32(img, at), count = dc_img_be32(img, list) & 0xFFFFu;
            if (first != 0) {
                nat_ser_array_end_add(first + count * 12u);
                for (u32 k = 0; k < count && k < 256u && (first & 0x1FFFFFFFu) + 12u * k + 12u <= RDRAM_MAX; k++) nat_ser_array_end_add(dc_img_be32(img, first + 12u * k + 8u));
            }
        }
    }
    if (&dc_ptr_roots[0] && &dc_nptr_roots)
        for (unsigned i = 0; i < dc_nptr_roots; i++)
            if ((dc_ptr_roots[i].n64 & 0x1FFFFFFFu) + 4u <= RDRAM_MAX) {
                const u8 *b = img + (dc_ptr_roots[i].n64 & 0x1FFFFFFFu);
                nat_ser_array_bound_add((u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3], dc_ptr_roots[i].sid);
            }
}
__attribute__((constructor)) static void dc_ptr_roots_bounds_hook(void) { nat_ser_bounds_hook = dc_ptr_roots_bounds; }
/* the loader's own records of a resource a call loads (res_slot_fixup -> nat_res_typed_attach: the model, texture and palette arrays a bank's pointer then
 * names) are in the address map, so the export writes the addresses of the resource's records the original's words hold (the text dc-pre did this only
 * for the screens that load a font; fe_car_setup loads a car's art the same way) */
__attribute__((constructor)) static void dc_res_typed_map_hooks(void)
{
    nat_res_typed_map_hook = nat_foreign_add;
    nat_res_typed_unmap_hook = nat_foreign_remove;
}

static int cmp_u32(const void *a, const void *b) { u32 x = *(const u32 *)a, y = *(const u32 *)b; return x < y ? -1 : x > y; }
static const u32 *g_touch; static u32 g_ntouch;
static int is_touched(u32 n64)
{
    u32 k = n64 & 0x1FFFFFFCu;
    return g_ntouch && bsearch(&k, g_touch, g_ntouch, sizeof k, cmp_u32) != NULL;
}
/* The language resource is a byte resource (nat_res_bytes_attach: res_load makes the decoded file the home of the heap block's bytes, wherever the heap
 * put the block: 0x8019D500 with the Expansion Pak, 0x8019CEE0 without). A case holds the block's bytes as image words, so the slot that lang_res_slot
 * names gets that home made from them (nat_res_bytes_adopt), from the block's address to the last word the case holds in the biggest language block
 * (12896 bytes), as the game had it when the call began. The block's address is the slot's data word when the case holds the block's first word (the
 * parse), else the address of lang_text.strs less the count word before it (text code reads the tables through lang_text). Without it the words of a
 * block that lies where the 8 MB layout has other global blocks (the 4 MB block: an untyped run at 0x8019D4E0, the start of lang_data) were split
 * between those blocks and the residue, and a string of the 4 MB block had no home at all. */
#define LANG_BLOCK_MAX 12896u
#define LANG_TEXT_STRS 0x8017A4E4u       /* lang_text.strs: the first table, one word after the block's address */
static int lang_strs_completed;      /* dc_lang_complete put lang_text.strs into the entry image */
static void lang_block_view(void)
{
    s32 slot = lang_res_slot;
    u32 base = 0, phys, end = 0;
    u8 *b;

    if (slot < 0 || slot >= 64) return;
    u32 data = res_slots[slot].data != NULL ? nat_map_n64(res_slots[slot].data) : 0u;   /* the slot's data word in the case */
    if (data >= 0x80000000u && is_touched(data)) base = data;
    else if (lang_text.strs != NULL && (is_touched(LANG_TEXT_STRS) || lang_strs_completed)) base = nat_map_n64(lang_text.strs) - 4u;
    phys = base & 0x1FFFFFFCu;
    if (base < 0x80000000u || (base & 3) || phys + LANG_BLOCK_MAX > 0x800000u) return;
    for (u32 i = 0; i < g_ntouch; i++)
        if (g_touch[i] >= phys && g_touch[i] < phys + LANG_BLOCK_MAX) end = g_touch[i] + 4 - phys;
    if (end == 0) return;
    b = (u8 *)malloc(end);
    if (!b) return;
    for (u32 o = 0; o < end; o += 4) {
        u32 v = nat_peek_u32(base + o);
        b[o] = (u8)(v >> 24); b[o + 1] = (u8)(v >> 16); b[o + 2] = (u8)(v >> 8); b[o + 3] = (u8)v;
    }
    (void)nat_res_bytes_adopt(slot, nat_map_host(base), b, end);
    free(b);
}
static int wanted(const char *list, const char *a, const char *b)
{
    size_t la = strlen(a), lb = b ? strlen(b) : 0;
    for (const char *p = list; *p;) {
        const char *e = strchr(p, ',');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        if (b ? (n == la + 1 + lb && !strncmp(p, a, la) && p[la] == '.' && !strncmp(p + la + 1, b, lb)) : (n == la && !strncmp(p, a, la))) return 1;
        if (!e) break;
        p = e + 1;
    }
    return 0;
}
static void make_object(void **slot, s32 sid)
{
    void *p = *slot;
    if (!p || p == NAT_PTR_NONE || nat_obj_n64(p)) return;
    *slot = nat_obj_at(sid, nat_map_n64(p));
}

/* ---- the heaps of the case (native/nat_heap.h). A heap the case names (heap.default_heap and the heaps chained to it; a Heap argument) is built from the
 * case's image as the game holds it: a Heap record over the header whose arena is the image's bytes [header, end) (nat_arena_add), a Block record per
 * header of the chain from the first block (nat_heap_block_new: registered over its header bytes), the handle tables the importer's records over their
 * payloads (nat_heap.c adopts them at its first lookup), every other record over a payload the importer's (nat_heap_adopt_record, nat_records_end_range).
 * The roots are imported again over the arenas, so a pointer word of a global block into a heap names the arena byte or the record there. A case holds
 * the words the original read: a chain ends at a next word the call never read (0), a prev word it never read stays NULL. The arena needs the header's
 * magic and end too, which a call that only walks the blocks (heap_alloc) never reads: the entry image gets them as the game had them (magic
 * NAT_HEAP_MAGIC, end the RAM size: 8 MB with the Expansion Pak, 4 MB without), as words no comparison sees change. The export writes the arenas, then
 * the records over them (native_ser.c nat_export). */
#define DC_HEAP_MAGIC 0xFEDCBA98u            /* the magic word of a heap header and a block header (nat_heap.h NAT_HEAP_MAGIC) */
#define DC_EXPANSION_PAK 0x80156994u         /* expansion_pak (s8): set by heap_system_init when RAM is above 4 MB */
#define DC_HEAPS_MAX 8
#define DC_DEFAULT_HEAP_ORIGIN 0x8017A640u   /* the default heap header: the first 32-byte boundary at or after the heap region start (heap_system_init.c) */
#define DC_HEAP_HEADER_BYTES 36u             /* a heap header: magic, next, first, last, end, handle limit, the first handle table (count, slots, next) */
#define DC_BLOCK_HEADER_BYTES 32u
static Heap *dc_heaps[DC_HEAPS_MAX];         /* the heaps built for the case */
static unsigned dc_nheaps;

static int dc_heap_word(u32 v) { return v >= 0x80000000u && v < 0x80800000u && !(v & 3u); }
static u32 dc_heap_end_word(int pak) { return pak ? 0x80800000u : 0x80400000u; }
static void dc_heap_complete(u8 *rdram, const u32 *w, u32 n)
{
    u32 at, v;

    if (!entry_word(w, n, DC_DEFAULT_HEAP_WORD, &v))       /* a call that does not read heap.default_heap: the heap is still there, at heap_system_init's constant */
        img_put(rdram, DC_DEFAULT_HEAP_WORD, DC_DEFAULT_HEAP_ORIGIN);
    at = img_word(rdram, DC_DEFAULT_HEAP_WORD);
    if (!dc_heap_word(at)) return;
    if (!entry_word(w, n, at, &v)) img_put(rdram, at, DC_HEAP_MAGIC);
    if (!entry_word(w, n, at + 16u, &v)) {
        int pak = 1;
        if (entry_word(w, n, DC_EXPANSION_PAK & ~3u, &v)) pak = ((v >> (8u * (3u - (DC_EXPANSION_PAK & 3u)))) & 0xFFu) != 0;
        img_put(rdram, at + 16u, dc_heap_end_word(pak));
    }
}

/* lang_text.strs of a call that reads its strings through lang_text.strings / .header only (the RECORDS pages fe_records_p7 .. p10: lang_label): the
 * native lang_table_block reads strs, the case holds neither it nor the language slot's data word. The game parses the block where res_load put it
 * (0x8019D500 with the Expansion Pak, 0x8019CEE0 without: expansion_pak when the case holds it, else the 8 MB layout the harness heaps assume) and
 * sets strs, its first table, one word after the block's address, together with the other tables: the entry image gets that word, as the game had it. */
#define LANG_TEXT_STRINGS 0x8017A4ECu
#define LANG_TEXT_HEADER 0x8017A4F0u
#define LANG_BLOCK_8MB 0x8019D500u
#define LANG_BLOCK_4MB 0x8019CEE0u
static void dc_lang_complete(u8 *rdram, const u32 *w, u32 n)
{
    u32 v;
    int pak = 1;

    lang_strs_completed = 0;
    if (entry_word(w, n, LANG_TEXT_STRS, &v) || img_word(rdram, LANG_TEXT_STRS) != 0) return;
    if (!entry_word(w, n, LANG_TEXT_STRINGS, &v) && !entry_word(w, n, LANG_TEXT_HEADER, &v)) return;
    if (entry_word(w, n, DC_EXPANSION_PAK & ~3u, &v)) pak = ((v >> (8u * (3u - (DC_EXPANSION_PAK & 3u)))) & 0xFFu) != 0;
    img_put(rdram, LANG_TEXT_STRS, (pak ? LANG_BLOCK_8MB : LANG_BLOCK_4MB) + 4u);
    lang_strs_completed = 1;
}

static Heap *dc_heap_of_origin(u32 at)
{
    for (unsigned i = 0; i < dc_nheaps; i++)
        if (dc_heaps[i]->origin == at) return dc_heaps[i];
    return NULL;
}
/* the Block records of the heap being built, by header address: every header a word of the case names (first, last, a next or prev word) gets one */
typedef struct { u32 at; Block *b; } DcBlockAt;
static DcBlockAt *dc_blocks;
static u32 dc_nblocks, dc_blocks_cap;
static Block *dc_block_at(const Heap *h, u32 at)
{
    for (u32 i = 0; i < dc_nblocks; i++)
        if (dc_blocks[i].at == at && dc_blocks[i].b->heap == h) return dc_blocks[i].b;
    return NULL;
}
static void *dc_heap_ptr(u32 v, s32 sid) { return v == 0 ? NULL : sid >= 0 ? nat_ser_import_ptr_typed(v, sid) : nat_map_host(v); }

/* A block's owner: the handle slot its word names. A slot of the heaps' handle tables is a member of their records; a slot that lies in no heap of the
 * case (a seed puts the slots in a scratch area, tools/native/targeted/u2_cases.py) is a HandleSlot record over a one-slot arena of its own, so the
 * header's owner word is its address as nat_heap.c writes it (heap_payload_origin of a heap place). */
static void *dc_block_owner(u32 v)
{
    void *p = dc_heap_ptr(v, -1);
    Heap *s;
    HandleSlot *slot;

    if (p == NULL || v < 0x80000000u || v >= 0x80800000u || (v & 3u)) return p;
    for (unsigned i = 0; i < dc_nheaps; i++)
        if (v >= dc_heaps[i]->origin && v < dc_heaps[i]->end)      /* a slot in a heap: a member of its tables' records, else the slot's own record (the heap's view) */
            return nat_is_token(p) || (nat_heap_is_place(p) && nat_heap_arena_place(p) == (u8 *)p) ? nat_obj_at(NAT_SID_HandleSlot, v) : p;
    if (nat_heap_is_place(p)) return p;
    slot = (HandleSlot *)nat_ser_import_ptr_typed(v, NAT_SID_HandleSlot);
    if (slot == NULL || nat_is_token(slot)) return p;
    s = calloc(1, sizeof *s);
    if (s == NULL || (s->arena = calloc(1, 4)) == NULL) pp_fault("dc_block_owner: out of host memory", v);
    s->origin = v;
    s->end = v + 4u;
    nat_arena_add(v, 4, s->arena, s);
    nat_heap_adopt(s);
    nat_heap_adopt_record(s, 0, NAT_SID_HandleSlot, 1, nat_structs[NAT_SID_HandleSlot].n64_size, slot);
    return slot;
}

/* the size word of the block header at `b`. A call that walks to a block's payload without reading its size (ghost_load_inflate, ghost_slot_bind: the note
 * image the pak load left in a block, named by its handle slot) leaves the word 0 in the case, while the native code bounds the payload by the block (ghost_stream);
 * the blocks of a heap are contiguous, so a header whose next word the case holds has the size of the gap to that header, as the game wrote it */
void dc_assume_entry_word(u32 n64, u32 v);   /* dc_main.c */
static u32 dc_block_size_word(const u8 *img, u32 b)
{
    u32 v, next;

    if (dc_case_w == NULL || entry_word(dc_case_w, dc_case_n, b + 12u, &v)) return img_word(img, b + 12u);
    if (!entry_word(dc_case_w, dc_case_n, b + 4u, &next) || next <= b + DC_BLOCK_HEADER_BYTES || (next & 3u)) return img_word(img, b + 12u);
    dc_assume_entry_word(b + 12u, next - b - DC_BLOCK_HEADER_BYTES);    /* the entry image holds it too: its export is no stray write */
    return next - b - DC_BLOCK_HEADER_BYTES;
}

/* the Block record of the header the image holds at `b` in heap h, made with the records its next and prev words name (NULL: 0, or no header of the
 * arena: the word is lost, which no recorded call shows) */
static Block *dc_block_get(Heap *h, const u8 *img, u32 b)
{
    Block *n;
    const u8 *hd;

    if (b == 0 || b < h->origin + DC_HEAP_HEADER_BYTES || b + DC_BLOCK_HEADER_BYTES > h->end || (b & 3u)) return NULL;
    if ((n = dc_block_at(h, b)) != NULL) return n;
    {   /* a Block record the heap code made at the header (a block an allocator split off while the call ran): that one, not a second record */
        void *o = nat_map_host(b);
        if (o != NULL && !nat_is_token(o) && !nat_heap_is_place(o) && nat_obj_n64(o) == b && ((Block *)o)->heap == h && h->origin + ((Block *)o)->pos == b)
            return (Block *)o;
    }
    hd = img + (b & 0x1FFFFFFFu);
    n = nat_heap_block_new(h, b - h->origin, NULL, NULL, dc_block_size_word(img, b), (s8)hd[20], NULL, (s8)hd[21]);
    n->lock = hd[22];
    n->magic = img_word(img, b);
    if (dc_nblocks == dc_blocks_cap) {
        dc_blocks_cap = dc_blocks_cap ? dc_blocks_cap * 2 : 256;
        dc_blocks = realloc(dc_blocks, dc_blocks_cap * sizeof *dc_blocks);
        if (dc_blocks == NULL) pp_fault("dc_block_get: out of host memory", b);
    }
    dc_blocks[dc_nblocks].at = b;
    dc_blocks[dc_nblocks++].b = n;
    n->next = dc_block_get(h, img, img_word(img, b + 4u));
    n->prev = dc_block_get(h, img, img_word(img, b + 8u));
    n->owner = dc_block_owner(img_word(img, b + 16u));
    return n;
}

/* The words an answered callee changed are patched into the state byte by byte (dc_native_patch): a next or prev word of a Block record, or the first or
 * last word of a heap, takes the untyped place the word names. A callee that split a block (an answered heap_alloc) wrote a new header there: after the
 * patch every such place of the case's heaps is the Block record of that header, made from the arena's bytes like the headers of the image. */
static Block *dc_block_of_word(Heap *h, Block *p)
{
    u32 at;

    if (p == NULL || nat_is_token(p) || !nat_heap_is_place(p) || nat_heap_arena_place(p) != (u8 *)p) return p;
    at = heap_payload_origin(p);
    for (Block *b = h->first; b != NULL && !nat_is_token(b) && !nat_heap_is_place(b); b = b->next)
        if (h->origin + b->pos == at) return b;
    for (Block *b = h->last; b != NULL && !nat_is_token(b) && !nat_heap_is_place(b); b = b->prev)
        if (h->origin + b->pos == at) return b;
    return dc_block_get(h, h->arena - (h->origin & 0x1FFFFFFFu), at);   /* the header the callee wrote, read from the arena */
}
/* nat_ser_block_hook (native_ser.c): a typed Block pointer of the import or of a patched word that names a header of a built heap is the heap's Block
 * record of that header (the one the heap walks), made from the arena's bytes when the heap has none yet; the serializer makes no Block object of its own
 * there (a second record of the header, with members read from the entry image, that the heap's chain did not name) */
extern void *(*nat_ser_block_hook)(u32 n64);
static void *dc_block_hook(u32 v)
{
    for (u32 i = 0; i < dc_nheaps; i++) {
        Heap *h = dc_heaps[i];
        if (v < h->origin + DC_HEAP_HEADER_BYTES || v + DC_BLOCK_HEADER_BYTES > h->end) continue;
        return dc_block_of_word(h, (Block *)nat_heap_place(h, v - h->origin));
    }
    return NULL;
}
static int dc_in_heap_arena(u32 phys)
{
    for (u32 i = 0; i < dc_nheaps; i++)
        if ((phys & 0x1FFFFFFFu) >= (dc_heaps[i]->origin & 0x1FFFFFFFu) && (phys & 0x1FFFFFFFu) < (dc_heaps[i]->end & 0x1FFFFFFFu)) return 1;
    return 0;
}
static void dc_heap_words_patched(void)
{
    for (u32 i = 0; i < dc_nheaps; i++) {
        Heap *h = dc_heaps[i];
        h->first = dc_block_of_word(h, h->first);
        h->last = dc_block_of_word(h, h->last);
        for (Block *b = h->first; b != NULL && !nat_is_token(b); b = b->next) {
            b->next = dc_block_of_word(h, b->next);
            b->prev = dc_block_of_word(h, b->prev);
        }
        for (Block *b = h->last; b != NULL && !nat_is_token(b); b = b->prev) {
            b->next = dc_block_of_word(h, b->next);
            b->prev = dc_block_of_word(h, b->prev);
        }
    }
}

/* the heap a call makes (heap_init: the case writes the header's magic, the entry image has none there): its arena is built all the same */
static u32 dc_heap_init_at;

/* the heap whose header the image holds at `at` (NULL: no heap there: no magic, or an end that bounds no arena) */
static Heap *dc_heap_build(const u8 *img, u32 at)
{
    Heap *h;
    u32 end;

    if (!dc_heap_word(at)) return NULL;
    if ((h = dc_heap_of_origin(at)) != NULL) return h;
    end = img_word(img, at + 16u);
    if ((img_word(img, at) != DC_HEAP_MAGIC && at != dc_heap_init_at) || end < at + DC_HEAP_HEADER_BYTES || end > 0x80800000u || dc_nheaps == DC_HEAPS_MAX) return NULL;
    h = calloc(1, sizeof *h);
    if (h == NULL || (h->arena = malloc(end - at)) == NULL) pp_fault("dc_heap_build: out of host memory", at);
    memcpy(h->arena, img + (at & 0x1FFFFFFFu), end - at);
    h->origin = at;
    h->end = end;
    h->magic = DC_HEAP_MAGIC;
    h->max_handles = (u16)(img_word(img, at + 20u) >> 16);
    h->tbl_count = (s32)img_word(img, at + 24u);
    dc_heaps[dc_nheaps++] = h;
    nat_arena_add(at, end - at, h->arena, h);
    nat_record_add(NAT_SID_Heap, at, h, 1, nat_structs[NAT_SID_Heap].n64_size);
    nat_heap_adopt(h);                                          /* a heap of the native heap: its arena bytes are places, a record over a payload its view */
    h->next = dc_heap_build(img, img_word(img, at + 4u));     /* the heaps chained to it first: an owner may name a slot of theirs */
    h->tbl_slots = (HandleSlotArray *)dc_heap_ptr(img_word(img, at + 28u), NAT_SID_HandleSlotArray);
    h->tbl_next = (HeapHandleTable *)dc_heap_ptr(img_word(img, at + 32u), NAT_SID_HeapHandleTable);
    h->first = dc_block_get(h, img, img_word(img, at + 8u));
    h->last = dc_block_get(h, img, img_word(img, at + 12u));
    return h;
}

static void dc_heaps_import(const u8 *rdram)
{
    Heap *h, *was;

    dc_nheaps = 0;
    dc_nblocks = 0;
    nat_ser_block_hook = dc_block_hook;
    dc_heap_init_at = 0;
    was = heap.default_heap;
    heap.default_heap = NULL;                    /* not the bytes the root import found at the word: nat_heap.c walks the chain while the heaps are built */
    h = dc_heap_build(rdram, img_word(rdram, DC_DEFAULT_HEAP_WORD));
    if (h == NULL) { heap.default_heap = was; return; }
    nat_ser_import_roots(rdram);                 /* the global blocks again, over the arenas */
    heap.default_heap = h;
}

/* +0x6C of a level object (LevelObject.ctrl, Target.data) is the record of the object's category that venue_object_node_activate stored there: a record
 * of that category's pool (venue_record: an AngleVec motion record of category 2, an AnimCtl of category 4, a VenueSlot, a TargetData; 0x18 bytes apart in
 * the category 2 pool). The layout types the member AnimCtl, so the import made an AnimCtl view at every word, and the views of neighbouring category 2
 * records overlap (each one ended the one before: the objects held ended views). A word that lies in a pool of the image (venue_pool_base,
 * venue_pool_count, venue_stride) is the record of that pool's type at that heap place, as venue_record makes it; one in the category 4 pool, outside
 * the pools or outside the heaps keeps what the import made. */
static Heap *dc_heap_holding(u32 v)
{
    Heap *in = NULL;
    for (u32 i = 0; i < dc_nheaps; i++)    /* the innermost heap that holds the byte */
        if (v >= dc_heaps[i]->origin + DC_HEAP_HEADER_BYTES && v < dc_heaps[i]->end && (in == NULL || dc_heaps[i]->end - dc_heaps[i]->origin < in->end - in->origin))
            in = dc_heaps[i];
    return in;
}
static void dc_level_ctrl_import(const u8 *img)
{
    static const s32 pool_sid[8] = { -1, -1, NAT_SID_AngleVec, -1, NAT_SID_AnimCtl, NAT_SID_VenueSlot, NAT_SID_TargetData, -1 };   /* venue_record_sid */
    u32 objs, bases, nexts, counts, strides, base[8], end[8];

    if (!nat_root_origin(&level_objects[0], &objs) || !nat_root_origin(&venue_pool_base, &bases) || !nat_root_origin(&venue_pool_next, &nexts) ||
        !nat_root_origin(&venue_pool_count[0], &counts) || !nat_root_origin(&venue_stride[0], &strides))
        return;
    for (u32 c = 0; c < 8; c++) {
        u32 nx = img_word(img, nexts + 4u * c);
        Heap *h;

        base[c] = img_word(img, bases + 4u * c);
        end[c] = base[c] + (u32)(u8)img[(counts + c) & 0x1FFFFFFFu] * (u32)img[(strides + c) & 0x1FFFFFFFu];
        /* the pool pointers are heap places (venue_record makes its records over them): not the AnimCtl view a control word made at the pool's first record */
        if (base[c] != 0 && (h = dc_heap_holding(base[c])) != NULL) venue_pool_base.p[c] = nat_heap_place(h, base[c] - h->origin);
        if (nx != 0 && (h = dc_heap_holding(nx)) != NULL) venue_pool_next.p[c] = nat_heap_place(h, nx - h->origin);
    }
    for (u32 i = 0; i < sizeof level_objects / sizeof level_objects[0]; i++) {
        u32 v = img_word(img, objs + i * 112u + 0x6Cu);
        Heap *h = v != 0 ? dc_heap_holding(v) : NULL;

        for (u32 c = 0; h != NULL && c < 8; c++) {
            if (c == 4 || v < base[c] || v >= end[c]) continue;
            level_objects[i].ctrl = (AnimCtl *)(pool_sid[c] >= 0 ? nat_heap_view(pool_sid[c], nat_heap_place(h, v - h->origin), 0) : nat_heap_place(h, v - h->origin));
            break;
        }
    }
}


/* the words of a heap a pre-statement seeded (dc_heap_seed.h: a case that holds no heap) become the heap, and the global blocks are imported again over it */
void dc_native_heaps_seeded(void)
{
    Heap *h;

    if (nat_ser_snap == NULL || dc_heap_of_origin(img_word(nat_ser_snap, DC_DEFAULT_HEAP_WORD)) != NULL) return;
    h = dc_heap_build(nat_ser_snap, img_word(nat_ser_snap, DC_DEFAULT_HEAP_WORD));
    if (h == NULL) return;
    nat_ser_import_roots(nat_ser_snap);
    heap.default_heap = h;
}

/* a block header a pre-statement seeded in the default heap (dc_heap_seed.h) becomes its Block record */
void dc_native_heap_block_seeded(u32 header)
{
    Heap *h = heap.default_heap;

    if (h != NULL && nat_ser_snap != NULL && dc_heap_of_origin(h->origin) == h) (void)dc_block_get(h, nat_ser_snap, header);
}

/* a Heap argument (dc_thunk.h dc_arg_struct): its header's magic and end as above when the case does not hold them, and the heap built from the image */
void dc_native_heap_arg(u32 at)
{
    u32 v;

    if (!dc_heap_word(at) || dc_heap_of_origin(at) != NULL) return;
    if (!dc_case_exit_word(at, &v)) dc_assume_word(at, DC_HEAP_MAGIC);
    else if (v == DC_HEAP_MAGIC && nat_ser_snap != NULL && img_word(nat_ser_snap, at) != DC_HEAP_MAGIC) dc_heap_init_at = at;   /* the call makes this heap */
    if (!dc_case_exit_word(at + 16u, &v)) {
        int pak = 1;
        if (dc_case_exit_word(DC_EXPANSION_PAK & ~3u, &v)) pak = ((v >> (8u * (3u - (DC_EXPANSION_PAK & 3u)))) & 0xFFu) != 0;
        dc_assume_word(at + 16u, dc_heap_end_word(pak));
    }
    if (nat_ser_snap != NULL) (void)dc_heap_build(nat_ser_snap, at);
}

void dc_heap_tables_make(Heap *h);   /* below */

/* the slot of a handle table of heap h at `at` (a handle: the game passes &slots->slot[i] of the table's record), else NULL */
static HandleSlot *dc_heap_slot_at(Heap *h, u32 at)
{
    for (HeapHandleTable *t = NULL;;) {
        HandleSlotArray *slots = t ? t->slots : h->tbl_slots;
        u32 count = (u32)(t ? t->count : h->tbl_count), base = slots != NULL && !nat_is_token(slots) ? nat_obj_n64(slots) : 0;
        u32 held = count < sizeof(HandleSlotArray) / sizeof(HandleSlot) ? count : (u32)(sizeof(HandleSlotArray) / sizeof(HandleSlot));
        if (base && at >= base && at < base + 4u * held && !((at - base) & 3u)) return &slots->slot[(at - base) / 4u];
        t = t ? t->next : h->tbl_next;
        if (t == NULL || nat_is_token(t)) return NULL;
    }
}

/* at lies in the slot array record of one of the heap's handle tables past the table's count (no slot of it: the original's lookup does not take it for a
 * handle) */
static int dc_heap_past_slots(Heap *h, u32 at)
{
    for (HeapHandleTable *t = NULL;;) {
        HandleSlotArray *slots = t ? t->slots : h->tbl_slots;
        u32 count = (u32)(t ? t->count : h->tbl_count), base = slots != NULL && !nat_is_token(slots) ? nat_obj_n64(slots) : 0;
        u32 held = (u32)(sizeof(HandleSlotArray) / sizeof(HandleSlot));
        if (base && at >= base + 4u * count && at < base + 4u * held) return 1;
        t = t ? t->next : h->tbl_next;
        if (t == NULL || nat_is_token(t)) return 0;
    }
}

/* a `void *` argument at the payload of a block of the case's heaps is that arena place (the game passes the place heap_alloc gave); one in the slot array
 * of a heap's handle table is that slot (a handle: heap_free of a handle, heap_block_find takes the payload its slot holds). The slot arrays live in the
 * payload of a block of the heap (the first block holds the header's table), so the slot test comes first. */
#define DC_OVERLAY_REGION 0x8038A400u    /* the payload of the overlay region block in the original (nat_heap.c OVERLAY_REGION_ORIGIN) */
void *dc_native_payload_arg(u32 at)
{
    for (unsigned i = 0; i < DC_NKQUEUES; i++)       /* the record of a platform queue (osPiStartDma's completion queue): the host queue, as the game passes it */
        if (dc_kqueues[i].n64 == at) return dc_kqueues[i].get();
    for (u32 i = 0; i < dc_nheaps; i++) {
        HandleSlot *s;
        if (at < dc_heaps[i]->origin || at >= dc_heaps[i]->end) continue;
        dc_heap_tables_make(dc_heaps[i]);
        if ((s = dc_heap_slot_at(dc_heaps[i], at)) != NULL) return s;
    }
    for (u32 i = 0; i < dc_nblocks; i++)
        if (dc_blocks[i].at + DC_BLOCK_HEADER_BYTES == at) return nat_heap_block_payload(dc_blocks[i].b);
    {   /* the payload of the overlay region block (the original's 0x8038A400, whose bytes the overlay's statics are): the place overlay_region() gives the
         * game's heap_alloc_at / heap_free of the region; an address of a case heap's arena that no member or object holds, or that lies in a handle slot
         * array past its slots: that arena byte */
        Heap *h = nat_heap_default();
        if (h != NULL && h->arena != NULL && at == DC_OVERLAY_REGION && at >= h->origin && at < h->end) return overlay_region();
        for (u32 i = 0; i < dc_nheaps; i++)
            if (dc_heaps[i]->arena != NULL && at >= dc_heaps[i]->origin && at < dc_heaps[i]->end && (nat_is_token(nat_map_host(at)) || dc_heap_past_slots(dc_heaps[i], at)))
                return nat_heap_place(dc_heaps[i], at - dc_heaps[i]->origin);
    }
    return NULL;
}

/* the font block of the current font is completed in the case's entry image (dc_font_block.h) */
void dc_native_complete(u8 *rdram, u8 *scratch, const u32 *w, u32 n) { (void)scratch; dc_case_w = w; dc_case_n = n; dc_font_block_complete(rdram, w, n); dc_heap_complete(rdram, w, n); dc_lang_complete(rdram, w, n); }

/* the queues a case gave its own capacity get theirs back (dc_native_import) */
static void dc_locks_unshape(void)
{
    for (unsigned i = 0; i < DC_NLOCKS; i++)
        if (dc_locks[i].shaped) { OSMesgQueue *q = dc_locks[i].get(); q->msg = dc_locks[i].own_msg; q->msgCount = dc_locks[i].own_count; dc_locks[i].shaped = 0; }
}
/* the locks' waiting-thread lists once the kernel's records wait where the case has them (prepare_kernel) */
static void prepare_locks_waiters(void)
{
    for (unsigned i = 0; i < DC_NLOCKS; i++)
        if (dc_locks[i].snap) { dc_locks[i].mt = dc_locks[i].get()->mtqueue; dc_locks[i].full = dc_locks[i].get()->fullqueue; }
}
/* a thread of a switch event waits on lock q (another thread's receive, the recording's wait word): its waiting-thread list is that thread's doing, not the
 * call's, so the export compares the lists with the list after the event */
static void lock_waiters_follow(const OSMesgQueue *q)
{
    for (unsigned i = 0; i < DC_NLOCKS; i++)
        if (dc_locks[i].snap && dc_locks[i].get() == q) { dc_locks[i].mt = q->mtqueue; dc_locks[i].full = q->fullqueue; }
}
static void prepare_locks(const u32 *w, u32 n)
{
    for (unsigned i = 0; i < DC_NLOCKS; i++) {
        DcLock *l = &dc_locks[i];
        OSMesgQueue *q;
        u32 count;

        l->snap = 0;
        if (entry_word(w, n, l->n64 + 0x10, &count) && count == 0) continue;     /* the case's image has no such queue yet (audio_init makes the audio reply queue) */
        q = l->get();
        /* the slot buffer is the record's msg word when the case holds one (a designed queue whose slots lie elsewhere), else the original's */
        l->at = l->buf;
        if (l->buf && entry_word(w, n, l->n64 + 0x14, &count) && count >= 0x80000000u && count < 0x80800000u) l->at = count;
        /* a designed record whose capacity is not the queue's (or a queue the game has not made yet, msgCount 0 natively): that many slots of the harness;
         * a negative capacity is kept too (the original's queue is always full then: a send fails, a receive of the held token still works) */
        if (l->buf && entry_word(w, n, l->n64 + 0x10, &count) && count != 0 && (s32)count != q->msgCount && (count <= 8 || (s32)count < 0)) {
            l->own_msg = q->msg; l->own_count = q->msgCount; l->shaped = 1;
            q->msg = l->case_slots; q->msgCount = (s32)count;
        }
        for (u32 k = 0; k < n; k++) {
            u32 a = w[3 * k] & 0x1FFFFFFCu, v = w[3 * k + 1];

            if (a == ((l->n64 + 8) & 0x1FFFFFFFu)) q->validCount = (s32)v;
            else if (a == ((l->n64 + 0xC) & 0x1FFFFFFFu)) q->first = (s32)v;
            else if (l->buf && a >= (l->at & 0x1FFFFFFFu) && a < (l->at & 0x1FFFFFFFu) + 4u * (u32)q->msgCount && a < (l->at & 0x1FFFFFFFu) + 32u)
                q->msg[(a - (l->at & 0x1FFFFFFFu)) / 4u] = msg_of_word(v);
        }
        l->valid = q->validCount;
        l->first = q->first;
        for (s32 m = 0; l->buf && m < q->msgCount && m < 8; m++)
            l->slot[m] = q->msg[m];
        l->snap = 1;
    }
}

/* ---- the heap's handle tables (native/nat_heap.h). In the game the slot arrays exist from heap_init on, so every handle is a pointer to a slot of one and
 * every record of one pointer made at a handle is that slot (native_ser.c, handle_slot_view). The import of a case makes heap objects only when a function
 * reaches them, and the global blocks import their pointers before that: a pointer to a handle is then a token. The heap header of the case and its tables
 * are made first, and the tokens of the global blocks that name a slot are read again as the slot (`dc-objects: heap_handles` of a function that works
 * on handles). */
static HandleSlotArray *dc_slot_array(HandleSlotArray *slots)
{
    if (slots != NULL && nat_obj_n64(slots) == 0) slots = (HandleSlotArray *)nat_obj_at(NAT_SID_HandleSlotArray, nat_map_n64(slots));   /* a token, or the bytes of a global block over the array */
    return slots;
}
static int dc_in_slot_array(u32 v)
{
    Heap *h = nat_heap_default();
    for (HeapHandleTable *t = NULL; h != NULL;) {
        HandleSlotArray *slots = t ? t->slots : h->tbl_slots;
        u32 count = (u32)(t ? t->count : h->tbl_count), base = slots ? nat_obj_n64(slots) : 0;
        if (base && v >= base && v < base + 4u * count) return 1;
        t = t ? t->next : h->tbl_next;
        if (t == NULL || nat_is_token(t)) break;
    }
    return 0;
}
/* the handle tables of heap h as records, and the owners its block headers imported before them read again as slots (a hand entry that takes a heap
 * calls it too: tools/native/harness/entries/heap_block_find.c) */
void dc_heap_tables_make(Heap *h)
{
    h->tbl_slots = dc_slot_array(h->tbl_slots);
    for (HeapHandleTable **t = &h->tbl_next; *t != NULL;) {
        if (nat_obj_n64(*t) == 0) *t = (HeapHandleTable *)nat_obj_at(NAT_SID_HeapHandleTable, nat_map_n64(*t));
        (*t)->slots = dc_slot_array((*t)->slots);
        t = &(*t)->next;
    }
    for (Block *b = h->first; b != NULL && !nat_is_token(b); b = b->next) {
        if (b->owner == NULL || nat_obj_n64(b->owner) != 0) continue;
        u32 v = nat_map_n64(b->owner);
        for (HeapHandleTable *t = NULL;;) {
            HandleSlotArray *slots = t ? t->slots : h->tbl_slots;
            u32 count = (u32)(t ? t->count : h->tbl_count), base = slots ? nat_obj_n64(slots) : 0;
            if (base && v >= base && v < base + 4u * count) { b->owner = nat_map_host(v); break; }
            t = t ? t->next : h->tbl_next;
            if (t == NULL || nat_is_token(t)) break;
        }
    }
}
static void dc_heap_handles_prepare(const u32 *w, u32 n)
{
    u32 at;
    Heap *h = NULL;
    if (entry_word(w, n, DC_DEFAULT_HEAP_WORD, &at) && at >= 0x80000000u && at < 0x80800000u)   /* the case reads the default heap */
        h = nat_heap_default();
    if (h != NULL)
        dc_heap_tables_make(h);
    /* a slot the case names without the heap header (the function reads the handle's word, not the tables): the slot is a record of its own */
    for (unsigned ri = 0; ri < nat_nroots; ri++) {
        const NatRoot *r = &nat_roots[ri];
        if (r->sid < 0) continue;
        const NatStruct *s = &nat_structs[r->sid];
        const NatMember *m = &nat_members[s->first];
        for (u32 mi = 0; mi < s->nmem; mi++, m++) {
            if (m->kind != NAT_PTR || m->fn) continue;
            for (u32 e = 0; e < r->count; e++)
                for (u32 k = 0; k < m->count; k++) {
                    void **slot = (void **)((u8 *)r->ptr + (size_t)e * r->native_stride + m->native_off + (size_t)k * sizeof(void *));
                    int handle_type = m->target == NAT_SID_HandleSlot || m->target == NAT_SID_GhostHandle || m->target == NAT_SID_GhostDataHandle || m->target == NAT_SID_ProfileData;
                    if (*slot == NULL || *slot == NAT_PTR_NONE || (!nat_is_token(*slot) && (!handle_type || nat_obj_n64(*slot)))) continue;   /* a handle the import put in a global block is made a slot too */
                    if (h != NULL && dc_in_slot_array(nat_map_n64(*slot))) *slot = nat_map_host(nat_map_n64(*slot));
                    else if (m->target == NAT_SID_HandleSlot || m->target == NAT_SID_GhostHandle || m->target == NAT_SID_GhostDataHandle || m->target == NAT_SID_ProfileData)
                        *slot = nat_obj_at(m->target, nat_map_n64(*slot));   /* the slot records of a handle (nat_ghost.h made them so before) */
                }
        }
    }
}

/* ---- the ghost slot table (`dc-objects: ghost_slot_base`). car_slot_base points at three slots of the table ghost_slots.slot_table (fe_car_screen sets
 * it: the table itself, or the venue's three slots with the expansion pak); the functions that walk car_slot_base[0..2] do not read the table's own
 * pointer, so the import leaves car_slot_base a pointer to the table's bytes (one slot made at it at most). The table is made a record, and
 * car_slot_base becomes the record's slot at that address. A case that does not read ghost_slots.slot_table either (fe_car_ghosts reads the slots
 * through car_slot_base only) names no table: the table is the payload of the heap block that holds the slots (the case reads the default heap),
 * else the record starts at the slots. */
static u32 dc_ghost_slot_table_of(const u32 *w, u32 n, u32 base)
{
    u32 at;
    const Heap *h;

    if (!entry_word(w, n, DC_DEFAULT_HEAP_WORD, &at) || at < 0x80000000u || at >= 0x80800000u || (h = nat_heap_default()) == NULL)
        return base;
    for (const Block *b = h->first; b != NULL && nat_obj_n64(b) != 0; b = b->next) {
        u32 payload = nat_map_n64(b) + 32u;
        if (base >= payload && (b->next == NULL || base < nat_map_n64(b->next)))
            return base - payload < 4u * 40u ? payload : base;
    }
    return base;
}

static void dc_ghost_slot_base_prepare(const u32 *w, u32 n)
{
    u32 table, base;
    GhostSlotTable *rec;
    if (car_slot_base == NULL) return;
    base = nat_map_n64(car_slot_base);
    if (ghost_slots.slot_table == NULL) {
        if (nat_obj_n64(car_slot_base) != 0) return;
        table = dc_ghost_slot_table_of(w, n, base);
        if ((base - table) % 4u != 0) return;
        rec = (GhostSlotTable *)nat_obj_at(NAT_SID_GhostSlotTable, table);
        car_slot_base = &rec->recs[(base - table) / 4u];
        return;
    }
    table = nat_map_n64(ghost_slots.slot_table);
    if (nat_obj_n64(ghost_slots.slot_table) == 0) ghost_slots.slot_table = (GhostSlotTable *)nat_obj_at(NAT_SID_GhostSlotTable, table);
    if (base >= table && base < table + 4u * 40u && (base - table) % 4u == 0)
        car_slot_base = &ghost_slots.slot_table->recs[(base - table) / 4u];
}

/* The sound node table (snd_sources): the original reaches a node by handle & snd_handle.index_mask and its tag word alone, it never reads the
 * capacity, so a case of a handle lookup holds the table word but not the capacity (snd_sources + 0x20); the native code takes the records below the capacity
 * as nodes (nat_snd.h snd_node_slot). Such a case gets the capacity the table's records give: the records of its heap block the import made (the block's
 * count when the case holds its header, else as many as the type's block holds), as a word of the entry image (dc_seed_word). */
#define DC_SND_CAPACITY_WORD 0x80110264u   /* snd_sources.capacity */
int dc_seed_word(u32 n64, u32 v);       /* dc_main.c: a word the recording does not hold, into the native state and the stray-check image */
static void snd_sources_capacity_prepare(void)
{
    if (is_touched(DC_SND_CAPACITY_WORD) || snd_sources.capacity != 0 || snd_sources.table == NULL || snd_sources.table == NAT_PTR_NONE) return;
    for (u32 i = 0; i < nat_ser_nobj; i++)
        if (nat_ser_obj[i].host == (void *)snd_sources.table && nat_ser_obj[i].sid == NAT_SID_SndNode && nat_ser_obj[i].count > 1) {
            (void)dc_seed_word(DC_SND_CAPACITY_WORD, nat_ser_obj[i].count);
            return;
        }
}

/* The data of a resource slot with a sub-type is a handle (res_load.c: the block is the payload its slot holds): a HandleSlot of the heap's tables. ResSlot.data
 * is untyped in the layout, so the import left the arena byte of the slot (or a token), whose big-endian words a native HandleSlot does not read (text_font_set
 * took the font block from those bytes). It becomes the slot record, an element of the tables' array (the tables are made first). */
static void dc_res_slot_handles(void)
{
    Heap *h = nat_heap_default();
    int made = 0;

    for (unsigned i = 0; h != NULL && i < sizeof res_slots / sizeof res_slots[0]; i++) {
        void *p = res_slots[i].data;

        if (res_slots[i].sub == 0 || p == NULL || p == NAT_PTR_NONE) continue;
        if (!nat_is_token(p) && !(nat_heap_is_place(p) && nat_heap_arena_place(p) == (u8 *)p)) continue;
        if (!made) { dc_heap_tables_make(h); made = 1; }
        res_slots[i].data = nat_obj_at(NAT_SID_HandleSlot, nat_map_n64(p));
    }
}

void dc_native_prepare(const u32 *w, u32 n, const char *objects)
{
    u32 *t;
    static int kq_hooked;
    if (!kq_hooked) { nat_foreign_hook_add(dc_kqueue_n64); kq_hooked = 1; }
    prepare_locks(w, n);
    prepare_kernel(w, n);
    prepare_running_priority(w, n);
    vi_custom_prepare(w, n);
    prepare_made();
    frame_request_place(objects);
    pif_prepare(w, n);
    vi_clock_prepare(w, n);
    vi_contexts_prepare(w, n);
    pi_manager_prepare(w, n);
    pfs_prepare(w, n);
    prepare_locks_waiters();
    if (objects && wanted(objects, "heap_handles", NULL)) dc_heap_handles_prepare(w, n);   /* `dc-objects: heap_handles`: the handle tables first */
    if (objects && wanted(objects, "ghost_slot_base", NULL)) dc_ghost_slot_base_prepare(w, n);
    t = (u32 *)malloc((n ? n : 1) * sizeof *t);
    for (u32 i = 0; i < n; i++) t[i] = w[3 * i] & ~3u;
    qsort(t, n, sizeof *t, cmp_u32);
    g_touch = t; g_ntouch = n;
    /* the voice records: an AudioVoiceBlock that hw_voices_alloc makes at the heap block it allocates (no global holds them), so the import leaves a token
     * behind hw.voice_slots / hw.voice_block (0x80038294 / 0x80038298); whenever the case touched those words the record is made, as a dc-objects entry would */
    if (is_touched(0x80038294u) || is_touched(0x80038298u)) {
        make_object((void **)&hw.voice_slots, NAT_SID_AudioVoiceBlock);
        make_object((void **)&hw.voice_block, NAT_SID_AudioVoiceBlock);
    }
    snd_sources_capacity_prepare();
    lang_block_view();
    dc_res_slot_handles();
    if (!objects || !*objects) { g_touch = NULL; g_ntouch = 0; free(t); return; }
    /* `dc-objects: pi_requests`: the PI request list is the PiRequest records of its heap block (hw_dma_init, MX_ALLOC_RECORDS); the case holds no header of the
     * block, so the records are the ones the frame can fill: the requests queued so far and as many again as a call appends (DC_PI_REQUESTS_EXTRA). Made
     * first: the records a typed pointer imports run to the next object, over the codebook and cache blocks after the list. */
    if (wanted(objects, "pi_requests", NULL) && is_touched(0x8003802Cu) && pi_requests != NULL && pi_requests != NAT_PTR_NONE && nat_obj_n64(pi_requests) == 0)
        pi_requests = (PiRequest *)nat_obj_records_at(NAT_SID_PiRequest, nat_map_n64(pi_requests), (u32)pi_request_count + DC_PI_REQUESTS_EXTRA, 12u);
    if (&dc_ptr_roots[0] && &dc_nptr_roots)
        for (unsigned i = 0; i < dc_nptr_roots; i++)
            if (wanted(objects, dc_ptr_roots[i].name, NULL) && is_touched(dc_ptr_roots[i].n64)) make_object(dc_ptr_roots[i].slot, dc_ptr_roots[i].sid);
    for (unsigned ri = 0; ri < nat_nroots; ri++) {
        const NatRoot *r = &nat_roots[ri];
        const NatStruct *s;
        const NatMember *m;
        if (r->sid < 0) continue;
        s = &nat_structs[r->sid];
        m = &nat_members[s->first];
        for (u32 mi = 0; mi < s->nmem; mi++, m++) {
            if (m->kind != NAT_PTR || m->target < 0 || m->fn || !wanted(objects, r->name, m->name)) continue;
            for (u32 e = 0; e < r->count; e++)
                for (u32 k = 0; k < m->count; k++)
                    if (is_touched(r->n64_base + e * r->n64_stride + m->n64_off + k * m->es))
                        make_object((void **)((u8 *)r->ptr + (size_t)e * r->native_stride + m->native_off + (size_t)k * sizeof(void *)), m->target);
        }
    }
    g_touch = NULL; g_ntouch = 0;
    free(t);
    /* `attach` in the list: the case runs on the live memory view (nat_attach), as the game does after the switch: bytes no member or object holds (the payload
     * of a resource block, a DMA destination) are the residue, which the export leaves in the image. Without it a store to such bytes goes nowhere. */
    if (wanted(objects, "attach", NULL)) nat_attach(gc_rdram, pp_scratch);
}
