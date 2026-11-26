/*
 * nat_host.c -- native-pointer versions of the host / runtime callees (see nat_host.h). References, one for one:
 *   lists   the list_head_clear / list_init / list_head_init helpers of game/audio/voices_init.c, hud/snd_listener_voice_pools_init.c,
 *           frontend/profile_slots_init.c
 *   pools   game/camera/level_object_pools_init.c (pool_init) -> game/memory/pool_header_init.c, pool_linked_list_init.c,
 *           objects/obj_pool_alloc.c, memory/pool_node_remove.c
 *   mem     game/inflate/deflate_mem.c (mem_free -> heap_free_locked)
 *   decompress  boot/boot_spine.c (lzss_decode ROM), boot/boot_inflate.c (the gzip inflate)
 */
#include "native/nat_host.h"
#include "native/nat_kernel_view.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
/* the game's deflate state model (native/types.h, the z_stream_s of the game's zlib) has the tag of the system zlib's stream */
#define z_stream_s sys_z_stream_s
#include <zlib.h>
#undef z_stream_s

/* ---- the generator */
int32_t nat_rand_r(uint32_t *seed)
{
    *seed = *seed * 1103515245u + 12345u;
    return (int32_t)((*seed >> 16) & 32767);
}

uint16_t nat_irand(uint32_t *seed, uint16_t max)
{
    return (uint16_t)((uint32_t)nat_rand_r(seed) % (uint32_t)(max + 1));
}

/* ---- lists */
void nat_list_head_clear(NatList *l)
{
    l->head = NULL;
    l->tail = NULL;
    l->count = 0;
}

void nat_list_head_init(NatList *l, int8_t a, int8_t b)
{
    l->indirect = (uint8_t)a;
    l->doubly = (uint8_t)b;
    nat_list_head_clear(l);
}

void nat_list_init(NatList *l, int8_t indirect, int8_t doubly)
{
    l->indirect = (uint8_t)indirect;
    l->doubly = (uint8_t)doubly;
    nat_list_head_clear(l);
}

/* ---- pools */
static void *slot(const NatPool *p, int32_t i) { return (char *)p->mem + (size_t)i * (size_t)p->size; }
static void **first_word(void *s) { return (void **)s; }

static void check_pool(const NatPool *p)
{
    size_t need = p->doubly ? sizeof(NatPoolNode) : sizeof(void *);
    if (p->mem && (size_t)p->size < need) {
        fprintf(stderr, "nat_pool: slot size %d is smaller than the %zu bytes of its links\n", p->size, need);
        abort();
    }
}

static void pool_linked_list_init(NatPool *p)       /* pool_linked_list_init: the free list runs through the slots in ascending order */
{
    p->active = NULL;
    p->free = p->mem;
    if (p->mem && p->count > 0) {
        int32_t i;
        for (i = 0; i < p->count - 1; i++) *first_word(slot(p, i)) = slot(p, i + 1);
        *first_word(slot(p, i)) = NULL;
    }
}

void nat_pool_header_init(NatPool *p, void *mem, int32_t size, int32_t count, uint8_t doubly)
{
    p->mem = mem;
    p->count = count;
    p->size = size;
    p->doubly = doubly;
    check_pool(p);
    pool_linked_list_init(p);
}

void nat_pool_init(NatPool *p, void *mem, int32_t count, int32_t size)
{
    nat_pool_header_init(p, mem, size, count, 0);
}

void *nat_pool_alloc(NatPool *p)
{
    NatPoolNode *n = (NatPoolNode *)p->free;
    if (n) {
        p->free = n->prev;
        n->prev = p->active;
        if (p->doubly) {
            n->next = NULL;
            if (p->active) ((NatPoolNode *)p->active)->next = n;
        }
        p->active = n;
    }
    return n;
}

void nat_pool_node_remove(NatPool *p, void *node)
{
    NatPoolNode *n = (NatPoolNode *)node;
    if (!n) return;
    if (p->doubly) {
        if (n->prev) ((NatPoolNode *)n->prev)->next = n->next;
        if (n->next) ((NatPoolNode *)n->next)->prev = n->prev;
        else p->active = n->prev;
    } else {
        NatPoolNode *cur = (NatPoolNode *)p->active, *prev = NULL;
        while (cur) {
            if (cur == n) {
                if (prev) prev->prev = n->prev;
                else p->active = n->prev;
                break;
            }
            prev = cur;
            cur = (NatPoolNode *)cur->prev;
        }
    }
    n->prev = p->free;
    p->free = n;
}

/* ---- heap */
static OSMesgQueue s_heap_lock;
static OSMesg s_heap_lock_msg[1];
static int s_heap_lock_ready;

OSMesgQueue *nat_heap_lock_storage(OSMesg **slots)
{
    *slots = s_heap_lock_msg;
    s_heap_lock_ready = 1;
    return &s_heap_lock;
}

OSMesgQueue *nat_heap_lock(void)
{
    if (!s_heap_lock_ready) {
        osCreateMesgQueue(&s_heap_lock, s_heap_lock_msg, 1);
        osSendMesg(&s_heap_lock, NULL, OS_MESG_NOBLOCK);
        s_heap_lock_ready = 1;
    }
    return &s_heap_lock;
}

static OSMesgQueue s_text_lock;
static OSMesg s_text_lock_msg[1];
static int s_text_lock_ready;

OSMesgQueue *nat_text_lock(void)
{
    if (!s_text_lock_ready) {
        osCreateMesgQueue(&s_text_lock, s_text_lock_msg, 1);
        osSendMesg(&s_text_lock, NULL, OS_MESG_NOBLOCK);
        s_text_lock_ready = 1;
    }
    return &s_text_lock;
}

void nat_heap_free_locked(void *payload)
{
    OSMesgQueue *q = nat_heap_lock();
    osRecvMesg(q, NULL, OS_MESG_BLOCK);
    nat_heap_free(payload, 0);
    osSendMesg(q, NULL, OS_MESG_NOBLOCK);
}

/* ---- decompressors */
int32_t nat_inflate_decompress(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap)
{
    z_stream z;
    int rc;
    memset(&z, 0, sizeof z);
    if (inflateInit2(&z, -15) != Z_OK) return -1;
    z.next_in = (Bytef *)src;
    z.avail_in = (uInt)srclen;
    z.next_out = dst;
    z.avail_out = (uInt)dstcap;
    rc = inflate(&z, Z_FINISH);
    inflateEnd(&z);
    if (rc != Z_STREAM_END) return -1;
    return (int32_t)z.total_out;
}

int32_t nat_inflate_ram(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap)
{
    return nat_inflate_decompress(src, srclen, dst, dstcap);
}

int32_t nat_lzss_decompress(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap)
{
    size_t in = 0, out = 0;
    unsigned flags = 0;
    int bits = 0;
    for (;;) {
        if (bits == 0) {
            if (in >= srclen) return -1;
            flags = src[in++];
            bits = 8;
        }
        if (flags & 1) {
            if (in >= srclen || out >= dstcap) return -1;
            dst[out++] = src[in++];
        } else {
            unsigned b1, b2, dist, len;
            if (in + 2 > srclen) return -1;
            b1 = src[in++];
            b2 = src[in++];
            dist = (((b1 & 0xF0u) << 4) + b2) & 0xFFFu;
            len = (b1 & 0xFu);
            if (dist == 0 && len == 0) return (int32_t)out;
            if (dist == 0 || dist > out || out + len + 2 > dstcap) return -1;
            for (unsigned k = 0; k < len + 2; k++, out++) dst[out] = dst[out - dist];
        }
        flags >>= 1;
        bits--;
    }
}

/* the harness hook of nat_stage.h (tools/native/harness/dc_main.c sets it; the game leaves it 0) */
void (*nat_stage_hook)(unsigned n64, unsigned words) = 0;
/* nat_stage.h NAT_HARNESS(): 1 while diffcheck replays a recorded call log (tools/native/harness/dc_main.c sets it); the game leaves it 0 */
int nat_harness_replay = 0;

/* the sound command lock (the one-token queue every sound call takes around its work on the sound lists and command pool) */
void (*nat_snd_lock_given_hook)(void) = 0;
static OSMesgQueue s_snd_lock;
static OSMesg s_snd_lock_msg[1];
static int s_snd_lock_ready;

void nat_snd_lock_create(void)
{
    osCreateMesgQueue(&s_snd_lock, s_snd_lock_msg, 1);
    osSendMesg(&s_snd_lock, NULL, OS_MESG_NOBLOCK);
    s_snd_lock_ready = 1;
}

int nat_snd_lock_is_free(void)
{
    return MQ_GET_COUNT(nat_snd_lock()) > 0;
}

OSMesgQueue *nat_snd_lock(void)
{
    if (!s_snd_lock_ready) {
        osCreateMesgQueue(&s_snd_lock, s_snd_lock_msg, 1);
        osSendMesg(&s_snd_lock, NULL, OS_MESG_NOBLOCK);
        s_snd_lock_ready = 1;
    }
    return &s_snd_lock;
}

/* the controller state lock: one token, made by input_init (the game flag mutex_made) and on first use */
static OSMesgQueue s_input_lock;
static OSMesg s_input_lock_msg[1];
static int s_input_lock_ready;

void nat_input_lock_create(void)
{
    osCreateMesgQueue(&s_input_lock, s_input_lock_msg, 1);
    osSendMesg(&s_input_lock, NULL, OS_MESG_NOBLOCK);
    s_input_lock_ready = 1;
}

OSMesgQueue *nat_input_lock(void)
{
    if (!s_input_lock_ready)
        nat_input_lock_create();
    return &s_input_lock;
}

/* the serial interface lock (Controller Pak, controllers and rumble share it): created with its token when the game's flag `siq_created` is
 * still clear, so a second call of nat_si_queue_create starts the queue over, as the original's osCreateMesgQueue did */
static OSMesgQueue s_si_queue;
static OSMesg s_si_queue_msg[1];

static int s_si_queue_ready;

OSMesgQueue *nat_si_queue(void)
{
    if (!s_si_queue_ready) {
        nat_si_queue_create();
        osSendMesg(&s_si_queue, NULL, OS_MESG_NOBLOCK);
    }
    return &s_si_queue;
}

/* the locks for a serializer (nat_kernel_view.h): the objects, made or not */
OSMesgQueue *nat_host_lock_object(int which)
{
    OSMesgQueue *const q[NAT_HL_COUNT] = { &s_heap_lock, &s_text_lock, &s_snd_lock, &s_input_lock, &s_si_queue };
    return which >= 0 && which < NAT_HL_COUNT ? q[which] : NULL;
}

/* osCreateMesgQueue of the lock: an empty queue of one slot; the caller then gives the one token (nat_si_lock_give), as the original's two calls did */
void nat_si_queue_create(void)
{
    s_si_queue_ready = 1;
    osCreateMesgQueue(&s_si_queue, s_si_queue_msg, 1);
}
