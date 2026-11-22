/* tools/render/rdl_live_check.h -- the dump validation of the frame builder (rdl_live_check.c) */
#ifndef RDL_LIVE_CHECK_H
#define RDL_LIVE_CHECK_H
#include <stdint.h>

/* Validation: rebuild the newest frame of a dump (big-endian 8 MB image) and compare the bytes written with the ROM's.
 * task < 0 = auto (newest complete task). verbose > 0 prints the first differences. Returns 0 when identical. */
typedef struct {
    int    task_idx;
    int    dl_cmds, dl_cmds_rom, dl_diff, dl_first_diff;
    int    dl2_cmds, dl2_cmds_rom, dl2_diff, dl2_first_diff;
    long   ref_bytes, ref_diff;   /* bytes referenced by the DL (matrices, viewports, lights, vtx in the pool) */
    int    task_diff;             /* OSTask words that differ (flags excluded: depends on the RSP queue depth) */
    long   stub_calls;
    int    fault;
    char   summary[512];
} RdlLiveReport;
int rdl_live_check(const uint8_t *dump, int task, int verbose, RdlLiveReport *rep);

#endif
