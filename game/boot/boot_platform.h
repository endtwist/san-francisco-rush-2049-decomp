/*
 * boot_platform.h -- the typed platform calls the boot spine makes that game/native/nat_platform.h does not declare yet.
 *
 * Libultra's own signatures on the platform objects of nat_platform.h (OSThread, OSMesgQueue): the scheduler client list, the
 * controller query and read. The scheduler (osScAddClient) belongs to the kernel lane, the controller functions to the pak / SI lane;
 * until their definitions land, boot_platform_pending.c holds weak definitions that stop the program with the name of the missing
 * piece, so that the spine builds and links on the typed interface and the lane's strong definition replaces the weak one.
 */
#ifndef BOOT_PLATFORM_H
#define BOOT_PLATFORM_H

#include "native/nat_platform.h"
#include "native/types.h"

/* a scheduler client: the scheduler sends it a message on `msgQueue` at each retrace (libultra OSScClient) */
typedef struct OSScClient {
    struct OSScClient *next;
    OSMesgQueue *msgQueue;
} OSScClient;
void osScAddClient(OSSched *sc, OSScClient *client, OSMesgQueue *queue);

/* libultra OSContPad: one controller's state of a read: 16 buttons, signed stick, error bits */
#ifndef BOOT_OSCONTPAD_DEFINED
#define BOOT_OSCONTPAD_DEFINED
typedef struct OSContPad {
    uint16_t button;
    int8_t stick_x;
    int8_t stick_y;
    uint8_t errnum;
} OSContPad;
#endif
int32_t osContStartQuery(OSMesgQueue *mq);               /* the SI query of the four ports; completion on mq */
void osContGetQuery(OSContStatus *status);               /* the four ports' status of the last query */
int32_t osContStartReadData(OSMesgQueue *mq);            /* the SI read of the four pads; completion on mq; 0 started */
void osContGetReadData(OSContPad *pad);                  /* the four pads of the last read */

#endif
