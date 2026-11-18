/*
 * nl_verify.h -- compare a native load with what the game's own loader left in RDRAM (tools only).
 */
#ifndef NL_VERIFY_H
#define NL_VERIFY_H

#include <stdint.h>
#include <stddef.h>

typedef struct NlVerifyIn {
    unsigned slot, id, f3, f5;
    uint32_t base;        /* where the game put the block */
    uint32_t size;        /* the heap block's size (>= the file size) */
    uint32_t flags;       /* the relocation mask */
    int mirror;
    int nhum, hhigh;
    const char *session;
} NlVerifyIn;

typedef struct NlVerifyOut {
    int ok;
    uint32_t file_size;
    char format[16];
    char detail[160];
    size_t typed, total, pointers;
    int dl_problems;
} NlVerifyOut;

void nl_verify_load(const NlVerifyIn *in, NlVerifyOut *out);

#endif
