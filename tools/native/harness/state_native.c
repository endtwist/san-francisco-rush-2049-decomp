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
#include "native/nat_thunk.h"
#include "native/nat_host.h"
#include "native/nat_queues.h"
#include "native/nat_bounds.h"
#include "native/nat_kernel_view.h"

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

static void snd_queue_import(const u8 *rdram) { snd_queue_load(rd_image, rdram); }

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
    img_put(rdram, SNDQ_VALID, (u32)q->validCount);
    img_put(rdram, SNDQ_FIRST, (u32)q->first);
}

/* The words a callee's recorded effect was applied to (dc_native_patch). A byte of such a word that no member of the model holds lives only in the state's
 * snapshot of the image; the export lays the state's view of these words over the image, so that an answered callee's effect on an unmapped byte
 * reaches the exit image as it does in the original (where the callee stores the whole word). */
#define PATCHED_MAX 8192
static u32 patched[PATCHED_MAX];
static unsigned npatched;

/* the words (physical addresses) an answered callee's recorded effect was applied to, for an export step that tells them from the words the native code wrote
 * (dc_g3.h dc_fb_export_) */
unsigned dc_native_patched_words(const u32 **words)
{
    *words = patched;
    return npatched;
}

/* a function's step after the native state is written back into the image (dc-pre statements set it: dc_g3.h dc_frame_blocks) */
void (*dc_export_hook)(u8 *rdram);

/* ---- the host locks ------------------------------------------------------------------------------------------------------------------------
 * The input lock and the serial interface lock (Controller Pak, controllers, rumble) are host queues (nat_host.c), not members of the native state; the original kept
 * them as OSMesgQueue records in the image (validCount at +8, first at +0xC, msgCount at +0x10). Both sides must start from and end in the same lock state, so the
 * queue words of a case are mirrored: dc_native_prepare sets the host queue to the entry words the recorded call touched, and dc_native_export writes validCount and
 * first back to the image when the function changed them. A lock whose slot buffer is named (buf) mirrors its message slots the same way: the font mutex
 * (the text display lock, nat_text_lock) is the original's queue 0x801461D0 with its one slot at 0x801461FC (game_late_init: osCreateMesgQueue(0x801461D0,
 * 0x801461FC, 1)); a give writes the slot (message 0). The other locks' slot buffers are the original's as tools/playable/kernel_image.c places them. */
typedef struct { u32 n64; OSMesgQueue *(*get)(void); u32 buf; s32 valid, first; OSMesg slot[8]; int snap, unmade; } DcLock;
/* the audio task reply queue, which the menu code takes as a lock (sync_acquire_menu): a host queue that the game creates at start-up */
static OSMesgQueue *dc_audio_reply_queue(void)
{
    OSMesgQueue *q = nat_queue(NAT_Q_AUDIO_REPLY);

    if (q->msgCount == 0)
        nat_queue_create(NAT_Q_AUDIO_REPLY);
    return q;
}
static DcLock dc_locks[] = { { 0x801497D0u, nat_si_queue, 0x801527E4u }, { 0x801497A8u, nat_input_lock, 0x80152730u }, { 0x80152750u, dc_audio_reply_queue, 0x8015276Cu },
                             { 0x80142728u, nat_snd_lock, 0x80142768u },
                             { 0x801461D0u, nat_text_lock, 0x801461FCu } };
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
typedef struct { u32 n64, buf; int id; s32 valid, first; OSMesg slot[8]; int snap; } DcKQueue;
static DcKQueue dc_kq[] = { { 0x80035440u, 0x8002F180u, NAT_Q_LOADER_LOCK }, { 0x80156BB0u, 0x80156BD4u, NAT_Q_LOADER_REQUEST },
                            { 0x80035458u, 0x80150F18u, NAT_Q_SI_EVENT } };   /* the controller queue pad_init makes (8 slots) */
/* The SI side of osContInit and the pad reads: the event table __osEventStateTab (0x80036710, a queue and a message per event) and __osContPifRam
 * (0x80037AA0, 64 bytes) are platform state natively (nat_platform.c osSetEventMesg, boot_libultra.c s_pif); dc_native_prepare takes a snapshot of both
 * and dc_native_export writes the entries and words the native code changed, in the original's layout (tools/playable/kernel_image.c): an event's queue
 * as the original's address of that queue, its message as the word the original stores (the SI event's message is the s16 at 0x80150F58). */
#define DC_EVENT_TAB 0x80036710u
#define DC_PIF_RAM 0x80037AA0u
#define DC_SI_MESSAGE 0x80150F58u
const void *pad_si_event_message(void) __attribute__((weak));          /* input/pad_init.c, when the code under test links it */
const uint8_t *bl_pif_block(void) __attribute__((weak));               /* boot/boot_libultra.c */
static OSMesgQueue *dc_ev_mq[OS_NUM_EVENTS];
static OSMesg dc_ev_msg[OS_NUM_EVENTS];
static uint8_t dc_pif[64];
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
static OSMesg msg_of_word(u32 v) { return v >= 0x80000000u && v < 0x80800000u ? (OSMesg)nat_map_host(v) : (OSMesg)(uintptr_t)v; }
static u32 word_of_msg(OSMesg m)
{
    if (m && pad_si_event_message && m == (OSMesg)pad_si_event_message()) return DC_SI_MESSAGE;
    return (uintptr_t)m <= 0xFFFFFFFFu ? (u32)(uintptr_t)m : nat_map_n64(m);
}

static void prepare_kernel(const u32 *w, u32 n)
{
    u32 v;
    for (unsigned i = 0; i < DC_NKQ; i++) {
        DcKQueue *k = &dc_kq[i];
        OSMesgQueue *q = nat_queue((NatQueueId)k->id);
        int touched = 0;
        for (u32 o = 0; o < 0x18; o += 4) touched |= entry_word(w, n, k->n64 + o, &v);
        k->snap = 0;
        if (!touched) continue;
        nat_queue_create((NatQueueId)k->id);
        if (entry_word(w, n, k->n64 + 8, &v)) q->validCount = (s32)v;
        if (entry_word(w, n, k->n64 + 0xC, &v)) q->first = (s32)v;
        for (s32 m = 0; m < q->msgCount && m < 8; m++) {
            if (entry_word(w, n, k->buf + 4u * (u32)m, &v)) q->msg[m] = msg_of_word(v);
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
    for (OSEvent e = 0; e < OS_NUM_EVENTS; e++) nat_kernel_event(e, &dc_ev_mq[e], &dc_ev_msg[e]);
    if (bl_pif_block) memcpy(dc_pif, bl_pif_block(), sizeof dc_pif);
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
        for (s32 m = 0; m < q->msgCount && m < 8; m++)
            if (q->msg[m] != k->slot[m]) img_put(rdram, k->buf + 4u * (u32)m, word_of_msg(q->msg[m]));
    }
    if (dc_kthread_snap) {
        OSThread *t = boot_spine_thread_object(BOOT_KT_LOADER);
        if (t->state != dc_kthread_state) {
            u8 *b = rdram + ((DC_LOADER_THREAD + 0x10) & 0x1FFFFFFFu);
            b[0] = (u8)(t->state >> 8); b[1] = (u8)t->state;
        }
    }
    for (OSEvent e = 0; e < OS_NUM_EVENTS; e++) {
        OSMesgQueue *mq;
        OSMesg msg;
        nat_kernel_event(e, &mq, &msg);
        if (mq == dc_ev_mq[e] && msg == dc_ev_msg[e]) continue;
        u32 qa = 0;
        for (unsigned i = 0; i < DC_NKQ && mq; i++) if (nat_queue((NatQueueId)dc_kq[i].id) == mq) qa = dc_kq[i].n64;
        for (unsigned i = 0; i < DC_NLOCKS && mq && !qa; i++) if (dc_locks[i].get() == mq) qa = dc_locks[i].n64;
        if (mq && !qa) qa = nat_map_n64(mq);
        img_put(rdram, DC_EVENT_TAB + 8u * (u32)e, qa);
        img_put(rdram, DC_EVENT_TAB + 8u * (u32)e + 4u, word_of_msg(msg));
    }
    if (bl_pif_block) {
        const uint8_t *pif = bl_pif_block();
        for (u32 o = 0; o < 64; o += 4)
            if (memcmp(pif + o, dc_pif + o, 4)) img_put(rdram, DC_PIF_RAM + o, (u32)pif[o] << 24 | (u32)pif[o + 1] << 16 | (u32)pif[o + 2] << 8 | pif[o + 3]);
    }
    if (dc_decomp_snap) {
        OSMesgQueue *q = boot_spine_decomp_lock_object();
        if (boot_spine_decomp_lock_made() != dc_decomp_made) rdram[DC_DECOMP_FLAG & 0x1FFFFFFFu] = (u8)boot_spine_decomp_lock_made();
        if (boot_spine_decomp_lock_made() && q->validCount != dc_decomp_valid) img_put(rdram, DC_DECOMP_QUEUE + 8, (u32)q->validCount);
    }
}

void dc_native_import(const u8 *rdram, const u8 *scratch)
{
    npatched = 0;
    g_np = 0;
    nat_import(rdram);
    nat_scratch_import(scratch);
    snd_queue_import(rdram);
}

static void put_unhomed(u32 phys, u8 val, void *ud) { ((u8 *)ud)[phys] = val; }

void dc_native_export(u8 *rdram, u8 *scratch)
{
    for (unsigned i = 0; i < g_np; i++) {
        u32 p = g_pw[i] & 0x1FFFFFFFu;
        if (p + 4 <= 0x800000u) {                     /* RDRAM (the frame words above it are no state) */
            rdram[p] = (u8)(g_pv[i] >> 24); rdram[p + 1] = (u8)(g_pv[i] >> 16); rdram[p + 2] = (u8)(g_pv[i] >> 8); rdram[p + 3] = (u8)g_pv[i];
        }
    }
    nat_export(rdram);
    nat_export_foreign(rdram);                  /* the byte-holding foreign runs (a block of the native heap the venue code registered: its display list, vertices) */
    nat_each_unhomed(put_unhomed, rdram);       /* the bytes of an answered callee's effect that the model has no member for (padding) */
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
        if (l->unmade && l->buf && q->msgCount > 0) {     /* made by the call (input_init: osCreateMesgQueue(0x801497A8, 0x80152730, 1)): the header as the original writes it */
            dc_img_wr32(rdram, l->n64 + 0x0, 0x8002C3D0u);  /* mtqueue, fullqueue: __osThreadTail, an empty thread list */
            dc_img_wr32(rdram, l->n64 + 0x4, 0x8002C3D0u);
            dc_img_wr32(rdram, l->n64 + 0x10, (u32)q->msgCount);
            dc_img_wr32(rdram, l->n64 + 0x14, l->buf);
        }
        for (s32 m = 0; l->buf && m < q->msgCount && m < 8; m++)
            if (q->msg[m] != l->slot[m]) dc_img_wr32(rdram, l->buf + 4u * (u32)m, word_of_msg(q->msg[m]));
    }
    export_kernel(rdram);
    if (dc_export_hook) dc_export_hook(rdram);
}

void dc_native_patch(const u32 *phys, const u32 *val, int n)
{
    int queue = 0;
    u32 slots;

    for (int i = 0; i < n; i++) {
        if (g_np == g_cap) {
            g_cap = g_cap ? g_cap * 2 : 1024;
            g_pw = (u32 *)realloc(g_pw, g_cap * sizeof *g_pw); g_pv = (u32 *)realloc(g_pv, g_cap * sizeof *g_pv);
        }
        g_pw[g_np] = phys[i]; g_pv[g_np] = val[i]; g_np++;
    }

    for (int i = 0; i < n; i++)
        if ((phys[i] & 0x1FFFFFFFu) < 0x800000u && npatched < PATCHED_MAX) patched[npatched++] = phys[i] & 0x1FFFFFFFu;
    nat_patch_words(phys, val, n);
    slots = nat_peek_u32(SNDQ_SLOTS) & 0x1FFFFFFFu;
    for (int i = 0; i < n; i++)         /* a callee that posted to the sound command queue: the host queue follows the words */
        if ((phys[i] >= (SNDQ_BASE & 0x1FFFFFFFu) && phys[i] < (SNDQ_BASE & 0x1FFFFFFFu) + 24) || (phys[i] >= slots && phys[i] < slots + 128 * 4)) queue = 1;
    if (queue) snd_queue_load(rd_state, NULL);
}
void *dc_native_host(u32 n64) { return nat_map_host(n64); }   /* the host pointer of a record address (an answered callee that returns a pointer, dc-answer-ptr) */
void *dc_native_bytes(u32 n64) { return (void *)nat_bytes_view(n64, 0x100u); }   /* the byte view of the 256 bytes at a record address (dc-answer-bytes: a curve; the view claims its bytes, so it stays short of the state's members) */
void *dc_native_result_ptr(u32 n64) { return nat_map_host(n64); }
/* The DMA list thread's completion queue is a platform queue of the native game (nat_queues.c), not a member of the model: the original's queue words are
 * the image's. dc_dma_queue_view makes the host queue as the DMA thread creates it; the final export puts the queued count into the word the recording
 * touched, so a function that posts to the queue (or leaves a message in it) compares like any other word. */
#define DC_DMA_QUEUE 0x80153E68u
static int g_dma_queue_viewed;

void dc_dma_queue_view(void)
{
    nat_queue_create(NAT_Q_DMA);
    g_dma_queue_viewed = 1;
}

/* The font lock (the text display lock) is one of the host locks above (dc_locks): its count, read index and slot are mirrored from the case's entry words. */
int dc_case_exit_word(u32 n64, u32 *val);

static void put_count(u8 *rdram, u32 n64, u32 c)
{
    u32 a = n64 & 0x1FFFFFFFu;

    rdram[a] = (u8)(c >> 24); rdram[a + 1] = (u8)(c >> 16); rdram[a + 2] = (u8)(c >> 8); rdram[a + 3] = (u8)c;
}

void dc_native_export_final(u8 *rdram, u8 *scratch)
{
    u32 v;

    (void)scratch;
    if (g_dma_queue_viewed && dc_case_exit_word(DC_DMA_QUEUE + 8, &v))
        put_count(rdram, DC_DMA_QUEUE + 8, (u32)nat_queue(NAT_Q_DMA)->validCount);
}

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

static int cmp_u32(const void *a, const void *b) { u32 x = *(const u32 *)a, y = *(const u32 *)b; return x < y ? -1 : x > y; }
static const u32 *g_touch; static u32 g_ntouch;
static int is_touched(u32 n64)
{
    u32 k = n64 & 0x1FFFFFFCu;
    return g_ntouch && bsearch(&k, g_touch, g_ntouch, sizeof k, cmp_u32) != NULL;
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

/* the font block of the current font is completed in the case's entry image (dc_font_block.h) */
void dc_native_complete(u8 *rdram, u8 *scratch, const u32 *w, u32 n) { (void)scratch; dc_font_block_complete(rdram, w, n); }

static void prepare_locks(const u32 *w, u32 n)
{
    for (unsigned i = 0; i < DC_NLOCKS; i++) {
        DcLock *l = &dc_locks[i];
        OSMesgQueue *q = l->get();

        l->unmade = 0;
        for (u32 k = 0; k < n; k++) {
            u32 a = w[3 * k] & 0x1FFFFFFCu, v = w[3 * k + 1];

            if (a == ((l->n64 + 8) & 0x1FFFFFFFu)) q->validCount = (s32)v;
            else if (a == ((l->n64 + 0xC) & 0x1FFFFFFFu)) q->first = (s32)v;
            else if (a == ((l->n64 + 0x10) & 0x1FFFFFFFu)) l->unmade = v == 0;     /* the queue is not made yet in the recorded state (msgCount 0) */
            else if (l->buf && a >= (l->buf & 0x1FFFFFFFu) && a < (l->buf & 0x1FFFFFFFu) + 4u * (u32)q->msgCount && a < (l->buf & 0x1FFFFFFFu) + 32u)
                q->msg[(a - (l->buf & 0x1FFFFFFFu)) / 4u] = msg_of_word(v);
        }
        l->valid = q->validCount;
        l->first = q->first;
        for (s32 m = 0; l->buf && m < q->msgCount && m < 8; m++)
            l->slot[m] = q->msg[m];
        l->snap = 1;
    }
}

void dc_native_prepare(const u32 *w, u32 n, const char *objects)
{
    u32 *t;
    prepare_locks(w, n);
    prepare_kernel(w, n);
    t = (u32 *)malloc((n ? n : 1) * sizeof *t);
    for (u32 i = 0; i < n; i++) t[i] = w[3 * i] & ~3u;
    qsort(t, n, sizeof *t, cmp_u32);
    g_touch = t; g_ntouch = n;
    if (!objects || !*objects) { g_touch = NULL; g_ntouch = 0; free(t); return; }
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
