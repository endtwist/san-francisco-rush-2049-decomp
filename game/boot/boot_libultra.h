/*
 * boot_libultra.h -- the controller (SI) and timer functions of boot_libultra.c on typed objects.
 *
 * The records are the libultra ones: OSContStatus (nat_platform.h) and OSContPad, one per controller; OSTimer with host pointers. The callers
 * (the controller thread of boot_spine.c, the pad and pak code) pass pointers to such records and OSMesgQueue objects (kport_queue_of for
 * a queue the game names by address, boot_pfs.h).
 *
 * ROM: none (C helper)
 */
#ifndef BOOT_LIBULTRA_H
#define BOOT_LIBULTRA_H

#include <stdint.h>
#include "boot_pfs.h"

typedef struct OSContPad {              /* osContGetReadData: one per controller (6 bytes in the game's records) */
    uint16_t button;
    int8_t stick_x;
    int8_t stick_y;
    uint8_t errnum;
} OSContPad;

typedef struct OSTimer {                /* the timer list of __osInsertTimer: a circular list with a sentinel node */
    struct OSTimer *next;
    struct OSTimer *prev;
    uint64_t interval;                  /* 0: a one-shot timer */
    uint64_t value;                     /* counts until it is due, relative to its predecessor in the list */
    OSMesgQueue *mq;                    /* the queue that gets `msg` when it is due (NULL: none) */
    uint32_t msg;
} OSTimer;

void bl_si_create_access(void);
void bl_si_get_access(void);
void bl_si_rel_access(void);
void bl_pack_request(uint32_t cmd);
void bl_pack_read(void);
void bl_cont_get_init(uint8_t *bitpattern, OSContStatus *status);
int32_t osContInit(OSMesgQueue *mq, uint8_t *bitpattern, OSContStatus *status);
int32_t osContStartQuery(OSMesgQueue *mq);
void osContGetQuery(OSContStatus *status);
int32_t osContStartReadData(OSMesgQueue *mq);
void osContGetReadData(OSContPad *pad);          /* the four pads (MAXCONTROLLERS records) */
void bl_set_timer_intr(uint64_t value);
uint64_t bl_insert_timer(OSTimer *t);
int32_t bl_set_timer(OSTimer *t, uint64_t countdown, uint64_t interval, OSMesgQueue *mq, uint32_t msg);
void bl_timer_interrupt(void);
void bl_timers_reset(void);                      /* __osTimerServicesInit: an empty list */

#endif
