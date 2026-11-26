/*
 * dc_cov.c -- the path signature of one reference run (dc_main.c cov_record), linked only into a build whose source under test has clang coverage
 * counters (-fprofile-instr-generate: tools/native/dc.py, DC_COV_OUT; tools/native/targeted/seed_cases.py). Writes, for every instrumented function
 * (its name hash, the low 64 bits of the MD5 of its name), the counters that ran as a string of 0 / 1, in the order of the build.
 * The record layout is the profile runtime's __llvm_profile_data (LLVM 15 and later: the counter pointer is relative to the record).
 */
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint64_t name_ref, func_hash;
    intptr_t counters, bitmap, fn, values;
    uint32_t ncounters;
    uint16_t nvsites[2];
    uint32_t nbitmap;
} DcProfData;

const char *__llvm_profile_begin_data(void);
const char *__llvm_profile_end_data(void);

void dc_cov_write(FILE *f)
{
    for (const DcProfData *d = (const DcProfData *)__llvm_profile_begin_data(); (const char *)d < __llvm_profile_end_data(); d++) {
        const uint64_t *cn = (const uint64_t *)((const char *)d + d->counters);
        fprintf(f, "%016llx:", (unsigned long long)d->name_ref);
        for (uint32_t i = 0; i < d->ncounters; i++)
            fputc(cn[i] ? '1' : '0', f);
        fputc(';', f);
    }
}
