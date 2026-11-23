/*
 * boot_platform_pending -- weak definitions of the platform calls the boot spine makes on the typed objects of nat_platform.h.
 *
 * The spine (boot_spine.c) starts its threads with osCreateThread / osStartThread / osSetThreadPri on static OSThread objects, adds
 * its scheduler clients with osScAddClient and reads the controllers with the osCont* calls. The definitions are the platform's
 * (game/native/nat_platform.c: threads; the scheduler of the kernel lane; the SI path of the pak lane). The emulated kernel
 * of boot_os.c has no object form for them, so a program that links the spine without nat_platform.c has only these weak
 * definitions: each stops the program and names what is missing. A strong definition anywhere in the program replaces it.
 *
 * ROM: none (C helper)
 */
#include "boot.h"
#include "boot_platform.h"

#define WEAK __attribute__((weak))

#define PENDING(what) gc_fatal("boot: %s needs the native platform (game/native/nat_platform.c) in the program; not linked", what)

WEAK void osCreateThread(OSThread *t, int32_t id, void (*entry)(void *), void *arg, void *stack_top, int32_t pri)
{
    (void)t; (void)id; (void)entry; (void)arg; (void)stack_top; (void)pri;
    PENDING("osCreateThread");
}

WEAK void osStartThread(OSThread *t)
{
    (void)t;
    PENDING("osStartThread");
}

WEAK void osSetThreadPri(OSThread *t, int32_t pri)
{
    (void)t; (void)pri;
    PENDING("osSetThreadPri");
}

WEAK void osScAddClient(OSSched *sc, OSScClient *client, OSMesgQueue *queue)
{
    (void)sc; (void)client; (void)queue;
    PENDING("osScAddClient");
}

WEAK int32_t osContStartQuery(OSMesgQueue *mq)
{
    (void)mq;
    PENDING("osContStartQuery");
    return -1;
}

WEAK void osContGetQuery(OSContStatus *status)
{
    (void)status;
    PENDING("osContGetQuery");
}

WEAK int32_t osContStartReadData(OSMesgQueue *mq)
{
    (void)mq;
    PENDING("osContStartReadData");
    return -1;
}

WEAK void osContGetReadData(OSContPad *pad)
{
    (void)pad;
    PENDING("osContGetReadData");
}
