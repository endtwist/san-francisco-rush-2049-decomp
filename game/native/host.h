/*
 * host.h -- the native-pointer interface of the host / runtime callees that are not libultra.
 *
 * tools/native/callee_interfaces.tsv lists the callees of the converted units that the emulated runtime provided (pp_* helpers of
 * game/runtime, the boot loaders, the C library). Each takes native pointers here, never an N64 address:
 *
 *   the runtime's block copies                  host_copy, host_copy_block (memmove / memcpy on typed objects)
 *   the runtime's string copy                   lib_strcpy
 *   pp_rand_r, pp_irand                         lib_rand_r, lib_irand on a uint32_t seed
 *   pp_list_head_clear / _head_init / _list_init  host_list_head_clear / host_list_head_init / host_list_init on a HostList record
 *   pp_pool_init (pool_header_init)             host_pool_init / host_pool_header_init, with host_pool_alloc / host_pool_node_remove: the
 *                                               pool allocation order is behaviour (ALLOC_ORDER): the free list starts ascending,
 *                                               alloc takes the head (first free), remove pushes on the head (LIFO)
 *   the locked heap free                        heap_free_payload_locked (heap_free_locked: the heap lock queue, then heap_free_payload)
 *   pp_heap_resolve_arg(_compact), pp_heap_or_default   host_heap_resolve_arg(_compact), host_heap_or_default (heap_default)
 *   guOrthoF, guPerspectiveF, __sinf, __cosf    lib_guOrthoF / lib_guPerspectiveF, lib_sinf / lib_cosf (native/lib.h)
 *   pp_mmio_note                                removed: game code never touches MMIO
 *   res_request                                 host_res_request = loader_res_load (game/native/res.h)
 *   inflate_decompress, inflate_ram             host_inflate_decompress / host_inflate_ram: a raw DEFLATE stream in a buffer
 *   lzss_decompress                             host_lzss_decompress: the game's LZSS in a buffer
 *   sprintf, bzero                              lib_sprintf (the ROM vsprintf, native/vsprintf.c), lib_bzero (memset 0)
 *
 * The lists and pools are typed records of their own (HostList, HostPool): a caller that owns a model record with the same member
 * order uses the record; a pool's slots are a typed array the caller owns (`size` is sizeof(slot), not the N64 stride).
 */
#ifndef NATIVE_HOST_H
#define NATIVE_HOST_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "native/heap.h"
#include "native/res.h"
#include "native/platform.h"

/* ---- copies, strings */
static inline void *host_copy(void *dst, const void *src, size_t n) { if (n) memmove(dst, src, n); return dst; }
static inline void *host_copy_block(void *dst, const void *src, size_t n) { if (n) memmove(dst, src, n); return dst; }
static inline char *lib_strcpy(char *dst, const char *src) { return strcpy(dst, src); }
static inline void lib_bzero(void *p, size_t n) { if (n) memset(p, 0, n); }
int lib_sprintf(char *dst, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

/* ---- the game's generator step (rand_r, ROM) and the bounded helper over it (irand): the seed is a typed word, not an address */
int32_t lib_rand_r(uint32_t *seed);                       /* *seed = *seed * 1103515245 + 12345; returns bits 16..30 */
uint16_t lib_irand(uint32_t *seed, uint16_t max);         /* lib_rand_r(seed) % (max + 1) */

/* ---- lists: the header of a list of the game (flags, count, head, tail) */
typedef struct HostList {
    uint8_t indirect;       /* byte 0 */
    uint8_t doubly;         /* byte 1 */
    int32_t count;
    void *head;
    void *tail;
} HostList;
void host_list_head_clear(HostList *l);                      /* count, head and tail to zero */
void host_list_head_init(HostList *l, int8_t a, int8_t b);   /* the two flag bytes, then the clear */
void host_list_init(HostList *l, int8_t indirect, int8_t doubly);

/* ---- pools: `count` slots of `size` bytes in a caller-owned array. A free slot's first pointer links the free list; an allocated
 * slot's first pointer is `prev` (the pool's active list is linked backwards from `active`, the newest), the second `next` when the
 * pool is doubly linked. size >= sizeof(void *), and >= 2 * sizeof(void *) for a doubly linked pool. */
typedef struct HostPoolNode { void *prev; void *next; } HostPoolNode;
typedef struct HostPool {
    uint8_t doubly;
    int32_t count;
    int32_t size;
    void *mem;              /* the slot array (NULL: an empty pool) */
    void *active;           /* newest allocated slot */
    void *free;             /* head of the free list */
} HostPool;
void host_pool_init(HostPool *p, void *mem, int32_t count, int32_t size);                       /* singly linked */
void host_pool_header_init(HostPool *p, void *mem, int32_t size, int32_t count, uint8_t doubly);
void *host_pool_alloc(HostPool *p);                          /* the free head, now the newest active slot; NULL when exhausted */
void host_pool_node_remove(HostPool *p, void *node);         /* unlink from the active list, push on the free list; NULL ignored */

/* ---- heap helpers */
static inline Heap *host_heap_resolve_arg(Heap *h) { return h ? h : heap_default(); }
static inline Heap *host_heap_resolve_arg_compact(Heap *h) { return h ? h : heap_default(); }
static inline Heap *host_heap_or_default(Heap *h) { return h ? h : heap_default(); }
void heap_free_payload_locked(void *payload);                  /* heap_free_locked: take the heap lock, heap_free_payload(payload, 0), give it back */
OSMesgQueue *heap_mutex(void);                          /* the heap lock queue (one token) */
OSMesgQueue *heap_mutex_storage(OSMesg **slots);        /* the heap lock queue and its one slot, for heap_mutex_create */
/* makes the queue again, with its one token (heap_system_init: osCreateMesgQueue, then the post of the token) */
static inline void heap_mutex_create(void)
{
    OSMesg *slots;
    OSMesgQueue *q = heap_mutex_storage(&slots);

    osCreateMesgQueue(q, slots, 1);
    osSendMesg(q, NULL, OS_MESG_NOBLOCK);
}
static inline void heap_mutex_take(void) { osRecvMesg(heap_mutex(), NULL, OS_MESG_BLOCK); }     /* the game's heap functions take the lock around their work ... */
static inline void heap_mutex_give(void) { osSendMesg(heap_mutex(), NULL, OS_MESG_NOBLOCK); }   /* ... and give it back */
/* the text display lock (the font mutex the text and HUD drawing hold around font selection and text calls): a one-token queue of its own */
OSMesgQueue *text_mutex(void);
static inline void text_mutex_take(void) { osRecvMesg(text_mutex(), NULL, OS_MESG_BLOCK); }
static inline void text_mutex_give(void) { osSendMesg(text_mutex(), NULL, OS_MESG_NOBLOCK); }

/* ---- libultra __sinf / __cosf (native/libm.c): the names of earlier callers; the gu routines are gu*, native/lib.h */
float lib_rom_sinf(float x);
float lib_rom_cosf(float x);

/* ---- loaders */
#define host_res_request loader_res_load
/* Raw DEFLATE (RFC 1951) in src[0..srclen) into dst[0..dstcap): the bytes written, or -1 when the stream is bad, ends early, or the
 * output does not fit. */
int32_t host_inflate_decompress(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap);
int32_t host_inflate_ram(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap);
/* The game's LZSS: flag bytes read LSB first, 1 = a literal byte, 0 = a pair (b1, b2): distance = ((b1 & 0xF0) << 4 | b2) & 0xFFF,
 * length = (b1 & 15) + 2; distance 0 with length nibble 0 ends the stream. The bytes written, or -1 on a bad pair / short input /
 * full output. */
int32_t host_lzss_decompress(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap);
/* the sound command lock (the sound functions of game/audio; the command queue stays the registry queue until its consumer, the sound command thread, is converted) */
OSMesgQueue *snd_mutex(void);
int snd_mutex_is_free(void);                            /* the token is in the queue */
void snd_mutex_create(void);                            /* makes the queue again, with its one token */
#ifndef NATIVE_MUTEXES_H     /* the same function as mutexes.h's: whichever header comes first defines it */
static inline void snd_mutex_take(void) { osRecvMesg(snd_mutex(), NULL, OS_MESG_BLOCK); }
#endif
/* a host that steps the sound command thread itself (game/audio/audio_thread.c, the snapshot path) sets the hook: it runs after every give */
extern void (*snd_mutex_given_hook)(void);
static inline void snd_mutex_give(void)
{
    if (osSendMesg(snd_mutex(), NULL, OS_MESG_NOBLOCK) == 0 && snd_mutex_given_hook != NULL)
        snd_mutex_given_hook();
}
/* the controller state lock (pad_process, controller_poll, controller_input_state_clear take it around the pad words; input_init makes it once) */
OSMesgQueue *input_mutex(void);
void input_mutex_create(void);                          /* makes the queue again, with its one token */
static inline void input_mutex_take(void) { osRecvMesg(input_mutex(), NULL, OS_MESG_BLOCK); }
static inline void input_mutex_give(void) { osSendMesg(input_mutex(), NULL, OS_MESG_NOBLOCK); }
/* the serial interface queue of the Controller Pak, controller and rumble code: si_mutex_queue_create makes it empty and the creator gives its one token (callers
 * do both while the game flag siq_created is clear and set the flag), take / give are the lock */
OSMesgQueue *si_mutex_queue(void);
void si_mutex_queue_create(void);
static inline void si_mutex_take(void) { osRecvMesg(si_mutex_queue(), NULL, OS_MESG_BLOCK); }
static inline void si_mutex_give(void) { osSendMesg(si_mutex_queue(), NULL, OS_MESG_NOBLOCK); }

#endif
