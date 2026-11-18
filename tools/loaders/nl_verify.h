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

/* pieces for the second-stage checks (capture.c) */
struct NlRes;
uint8_t *nl_verify_file(int id, uint32_t *size, char *detail, size_t dn);
struct NlRes *nl_verify_native(const NlVerifyIn *in, uint32_t *fsize, char *detail, size_t dn);
/* ignore: pairs {offset, length} of bytes that are derived run-time state, not loaded data (nignore pairs) */
int nl_verify_block(const struct NlRes *r, uint32_t base, uint32_t fsize, int final, const uint32_t *ignore, int nignore,
                    char *detail, size_t dn);

#endif
