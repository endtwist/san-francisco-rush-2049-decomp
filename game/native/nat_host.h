/*
 * nat_host.h -- the native-pointer interface of the host / runtime callees that are not libultra.
 *
 * tools/native/callee_interfaces.tsv lists the callees of the converted units that the emulated runtime provided (pp_* helpers of
 * game/runtime, the boot loaders, the C library). Each takes native pointers here, never an N64 address:
 *
 *   the runtime's block copies                  nat_copy, nat_copy_block (memmove / memcpy on typed objects)
 *   the runtime's string copy                   nat_strcpy
 *   pp_rand_r, pp_irand                         nat_rand_r, nat_irand on a uint32_t seed
 *   pp_list_head_clear / _head_init / _list_init  nat_list_head_clear / nat_list_head_init / nat_list_init on a NatList record
 *   pp_pool_init (pool_header_init)             nat_pool_init / nat_pool_header_init, with nat_pool_alloc / nat_pool_node_remove: the
 *                                               pool allocation order is behaviour (ALLOC_ORDER): the free list starts ascending,
 *                                               alloc takes the head (first free), remove pushes on the head (LIFO)
 *   the locked heap free                        nat_heap_free_locked (heap_free_locked: the heap lock queue, then nat_heap_free)
 *   pp_heap_resolve_arg(_compact), pp_heap_or_default   nat_heap_resolve_arg(_compact), nat_heap_or_default (nat_heap_default)
 *   guOrthoF, guPerspectiveF, __sinf, __cosf    nat_guOrthoF / nat_guPerspectiveF, nat_sinf / nat_cosf (native/nat_lib.h)
 *   pp_mmio_note                                removed: game code never touches MMIO
 *   res_request                                 nat_res_request = nat_res_load (game/native/nat_res.h)
 *   inflate_decompress, inflate_ram             nat_inflate_decompress / nat_inflate_ram: a raw DEFLATE stream in a buffer
 *   lzss_decompress                             nat_lzss_decompress: the game's LZSS in a buffer
 *   sprintf, bzero                              nat_sprintf (the ROM vsprintf, native/nat_vsprintf.c), nat_bzero (memset 0)
 *
 * The lists and pools are typed records of their own (NatList, NatPool): a caller that owns a model record with the same member
 * order uses the record; a pool's slots are a typed array the caller owns (`size` is sizeof(slot), not the N64 stride).
 */
#ifndef NAT_HOST_H
#define NAT_HOST_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "native/nat_heap.h"
#include "native/nat_res.h"
#include "native/nat_platform.h"

/* ---- copies, strings */
static inline void *nat_copy(void *dst, const void *src, size_t n) { if (n) memmove(dst, src, n); return dst; }
static inline void *nat_copy_block(void *dst, const void *src, size_t n) { if (n) memmove(dst, src, n); return dst; }
static inline char *nat_strcpy(char *dst, const char *src) { return strcpy(dst, src); }
static inline void nat_bzero(void *p, size_t n) { if (n) memset(p, 0, n); }
int nat_sprintf(char *dst, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

/* ---- the game's generator step (rand_r, ROM) and the bounded helper over it (irand): the seed is a typed word, not an address */
int32_t nat_rand_r(uint32_t *seed);                       /* *seed = *seed * 1103515245 + 12345; returns bits 16..30 */
uint16_t nat_irand(uint32_t *seed, uint16_t max);         /* nat_rand_r(seed) % (max + 1) */

/* ---- lists: the header of a list of the game (flags, count, head, tail) */
typedef struct NatList {
    uint8_t indirect;       /* byte 0 */
    uint8_t doubly;         /* byte 1 */
    int32_t count;
    void *head;
    void *tail;
} NatList;
void nat_list_head_clear(NatList *l);                      /* count, head and tail to zero */
void nat_list_head_init(NatList *l, int8_t a, int8_t b);   /* the two flag bytes, then the clear */
void nat_list_init(NatList *l, int8_t indirect, int8_t doubly);

/* ---- pools: `count` slots of `size` bytes in a caller-owned array. A free slot's first pointer links the free list; an allocated
 * slot's first pointer is `prev` (the pool's active list is linked backwards from `active`, the newest), the second `next` when the
 * pool is doubly linked. size >= sizeof(void *), and >= 2 * sizeof(void *) for a doubly linked pool. */
typedef struct NatPoolNode { void *prev; void *next; } NatPoolNode;
typedef struct NatPool {
    uint8_t doubly;
    int32_t count;
    int32_t size;
    void *mem;              /* the slot array (NULL: an empty pool) */
    void *active;           /* newest allocated slot */
    void *free;             /* head of the free list */
} NatPool;
void nat_pool_init(NatPool *p, void *mem, int32_t count, int32_t size);                       /* singly linked */
void nat_pool_header_init(NatPool *p, void *mem, int32_t size, int32_t count, uint8_t doubly);
void *nat_pool_alloc(NatPool *p);                          /* the free head, now the newest active slot; NULL when exhausted */
void nat_pool_node_remove(NatPool *p, void *node);         /* unlink from the active list, push on the free list; NULL ignored */

/* ---- heap helpers */
static inline Heap *nat_heap_resolve_arg(Heap *h) { return h ? h : nat_heap_default(); }
static inline Heap *nat_heap_resolve_arg_compact(Heap *h) { return h ? h : nat_heap_default(); }
static inline Heap *nat_heap_or_default(Heap *h) { return h ? h : nat_heap_default(); }
void nat_heap_free_locked(void *payload);                  /* heap_free_locked: take the heap lock, nat_heap_free(payload, 0), give it back */
OSMesgQueue *nat_heap_lock(void);                          /* the heap lock queue (one token) */
OSMesgQueue *nat_heap_lock_storage(OSMesg **slots);        /* the heap lock queue and its one slot, for nat_heap_lock_create */
/* makes the queue again, with its one token (heap_system_init: osCreateMesgQueue, then the post of the token) */
static inline void nat_heap_lock_create(void)
{
    OSMesg *slots;
    OSMesgQueue *q = nat_heap_lock_storage(&slots);

    osCreateMesgQueue(q, slots, 1);
    osSendMesg(q, NULL, OS_MESG_NOBLOCK);
}
static inline void nat_heap_lock_take(void) { osRecvMesg(nat_heap_lock(), NULL, OS_MESG_BLOCK); }     /* the game's heap functions take the lock around their work ... */
static inline void nat_heap_lock_give(void) { osSendMesg(nat_heap_lock(), NULL, OS_MESG_NOBLOCK); }   /* ... and give it back */
/* the text display lock (the font mutex the text and HUD drawing hold around font selection and text calls): a one-token queue of its own */
OSMesgQueue *nat_text_lock(void);
static inline void nat_text_lock_take(void) { osRecvMesg(nat_text_lock(), NULL, OS_MESG_BLOCK); }
static inline void nat_text_lock_give(void) { osSendMesg(nat_text_lock(), NULL, OS_MESG_NOBLOCK); }

/* ---- libultra __sinf / __cosf (native/nat_libm.c): the names of earlier callers; the gu routines are nat_gu*, native/nat_lib.h */
float nat_rom_sinf(float x);
float nat_rom_cosf(float x);

/* ---- loaders */
#define nat_res_request nat_res_load
/* Raw DEFLATE (RFC 1951) in src[0..srclen) into dst[0..dstcap): the bytes written, or -1 when the stream is bad, ends early, or the
 * output does not fit. */
int32_t nat_inflate_decompress(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap);
int32_t nat_inflate_ram(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap);
/* The game's LZSS: flag bytes read LSB first, 1 = a literal byte, 0 = a pair (b1, b2): distance = ((b1 & 0xF0) << 4 | b2) & 0xFFF,
 * length = (b1 & 15) + 2; distance 0 with length nibble 0 ends the stream. The bytes written, or -1 on a bad pair / short input /
 * full output. */
int32_t nat_lzss_decompress(const uint8_t *src, size_t srclen, uint8_t *dst, size_t dstcap);
/* the sound command lock (the sound functions of game/audio; the command queue stays the registry queue until its consumer, the sound command thread, is converted) */
OSMesgQueue *nat_snd_lock(void);
int nat_snd_lock_is_free(void);                            /* the token is in the queue */
void nat_snd_lock_create(void);                            /* makes the queue again, with its one token */
#ifndef NAT_LOCKS_H     /* the same function as nat_locks.h's: whichever header comes first defines it */
static inline void nat_snd_lock_take(void) { osRecvMesg(nat_snd_lock(), NULL, OS_MESG_BLOCK); }
#endif
/* a host that steps the sound command thread itself (game/audio/audio_thread.c, the snapshot path) sets the hook: it runs after every give */
extern void (*nat_snd_lock_given_hook)(void);
static inline void nat_snd_lock_give(void)
{
    if (osSendMesg(nat_snd_lock(), NULL, OS_MESG_NOBLOCK) == 0 && nat_snd_lock_given_hook != NULL)
        nat_snd_lock_given_hook();
}
/* the controller state lock (pad_process, controller_poll, controller_input_state_clear take it around the pad words; input_init makes it once) */
OSMesgQueue *nat_input_lock(void);
void nat_input_lock_create(void);                          /* makes the queue again, with its one token */
static inline void nat_input_lock_take(void) { osRecvMesg(nat_input_lock(), NULL, OS_MESG_BLOCK); }
static inline void nat_input_lock_give(void) { osSendMesg(nat_input_lock(), NULL, OS_MESG_NOBLOCK); }
/* the serial interface queue of the Controller Pak, controller and rumble code: nat_si_queue_create makes it empty and the creator gives its one token (callers
 * do both while the game flag siq_created is clear and set the flag), take / give are the lock */
OSMesgQueue *nat_si_queue(void);
void nat_si_queue_create(void);
static inline void nat_si_lock_take(void) { osRecvMesg(nat_si_queue(), NULL, OS_MESG_BLOCK); }
static inline void nat_si_lock_give(void) { osSendMesg(nat_si_queue(), NULL, OS_MESG_NOBLOCK); }

#endif
