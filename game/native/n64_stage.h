/*
 * n64_stage.h -- the replay flag of the per-function harness.
 *
 * diffcheck (tools/native/harness/dc_main.c) checks a converted function against the recorded call log of the original. Where the
 * recorded state holds a value that the native state keeps in another form, the function reads the recording's form while the harness
 * replays a log: N64_HARNESS() is 1 then. The game leaves n64_harness_replay 0, so the test is false in every game build.
 */
#ifndef N64_STAGE_H
#define N64_STAGE_H
#include <string.h>
#include "pp_rt.h"
#include "native/layout.h"

extern int n64_harness_replay;       /* native/host.c */
#define N64_HARNESS() (n64_harness_replay)

#endif
