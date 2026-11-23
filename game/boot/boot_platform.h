/*
 * boot_platform.h -- the typed platform calls the boot spine makes that game/native/nat_platform.h does not declare yet.
 *
 * Libultra's own signatures on the platform objects of nat_platform.h (OSThread, OSMesgQueue): the scheduler client list
 * (osScAddClient, boot_sched.c) and the controller query and read (osCont*, boot_libultra.c).
 */
#ifndef BOOT_PLATFORM_H
#define BOOT_PLATFORM_H

#include "native/nat_platform.h"
#include "native/types.h"
void osScAddClient(OSSched *sc, OSScClient *client, OSMesgQueue *queue);

#include "boot_libultra.h"

#endif
