/*
 * nat_platform.h -- the platform (libultra) calls the converted code makes, with native-pointer prototypes.
 *
 * tools/native/callee_interfaces.tsv lists every callee that took an N64 address and what it becomes; the `platform` rows are here.
 * The objects these functions take (OSMesgQueue, OSThread, OSPfs, ...) are platform state: declared with their libultra types,
 * outside the sim-state model (not hashed, not serialized). Game code passes `&object`, never an address word.
 *
 *   in game/core/os_shim.c today:  osCreateMesgQueue, osSendMesg, osJamMesg, osRecvMesg (OSMesgQueue *), osSetEventMesg, osViSetEvent
 *   inline here (no host effect):  osInvalDCache, osInvalICache, osWritebackDCache (cache ops vanish); osVirtualToPhysical is
 *                                  deliberately absent: native code has no physical addresses (a DMA is a loader call)
 *   declared here, provided by the platform layer at the switch (the host thread, controller and Controller Pak layers; the
 *   current host shims are the HLE ones of game/runtime/shims/shims.c on N64 addresses): the rest below
 */
#ifndef NAT_PLATFORM_H
#define NAT_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

struct OSThread; struct OSPfs; struct OSContStatus; struct OSPfsState; struct OSIoMesg;
struct OSMesgQueue;

static inline void osInvalDCache(void *p, int32_t n) { (void)p; (void)n; }
static inline void osInvalICache(void *p, int32_t n) { (void)p; (void)n; }
static inline void osWritebackDCache(void *p, int32_t n) { (void)p; (void)n; }

void osStartThread(struct OSThread *t);
void osStopThread(struct OSThread *t);
void osCreateThread(struct OSThread *t, int32_t id, void (*entry)(void *), void *arg, void *stack_top, int32_t pri);

int32_t osMotorInit(struct OSMesgQueue *mq, struct OSPfs *pfs, int32_t channel);
int32_t __osMotorAccess(struct OSPfs *pfs, int32_t flag);
int32_t osContInit(struct OSMesgQueue *mq, uint8_t *bitpattern, struct OSContStatus *status);
int32_t osPfsInitPak(struct OSMesgQueue *mq, struct OSPfs *pfs, int32_t channel);
int32_t osPfsFileState(struct OSPfs *pfs, int32_t file_no, struct OSPfsState *state);
int32_t osPfsFreeBlocks(struct OSPfs *pfs, int32_t *bytes_not_used);
int32_t osPfsDeleteFile(struct OSPfs *pfs, uint16_t company_code, uint32_t game_code, uint8_t *game_name, uint8_t *ext_name);
int32_t osPfsReadWriteFile(struct OSPfs *pfs, int32_t file_no, uint8_t flag, int32_t offset, int32_t nbytes, uint8_t *buffer);

#endif
